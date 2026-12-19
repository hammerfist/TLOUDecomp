// shared/src/ndlib/anim/anim-mgr.cpp (TU 1116, 0x9fe6a0..0xa043fc, 36 functions; 30 here).
// Reconstruction by o55-ndanim-9.  Path from the assert strings (ChangeBucket, BucketBegin).
//
// The animation manager (Unk_AnimMgr, unk/anim-layer.h; global g_172ad80): the pool of 0x300
// Unk_AnimData slots and sixteen slot bitmaps (state bits and kNumBuckets update buckets),
// updated under the spin lock at +0x2a30, and the slot iterator sub_09ffcc0 used by the
// game-object shape queries and the overlay observer.
//
// o55-ndanim-25 added 10: sub_09fe880 (owner callbacks), sub_09ff600, the three
// AsyncObjectUpdate_* jobs, sub_0a01970 (job declarations of a slot), sub_0a01ab0,
// AnimateDisabledObjectJob, sub_0a03170 and the static initialiser sub_0a042f0 (job-name
// registration; names [N] from the job-name records it builds).
//
// Slot allocation and update paths reconstructed by pending5.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/corelib-memory.h"   // sub_0c814f0
#include "unk/startup.h"          // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/anim-layer.h"
#include "unk/process.h"         // Unk_ProcessFromHandle, g_1769a10, sub_0a7e220 / sub_0a7e280 (o55-ndanim-25)
#include "unk/game-object.h"     // NdGameObject, sub_07dbfd0
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6a740, sub_0c6a820

#define ANIM_MGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-mgr.cpp"

static_assert(sizeof(Unk_AnimData) == 0x200, "layout");
static_assert(offsetof(Unk_AnimMgr, m_pSlots) == 0x2000, "layout");
static_assert(offsetof(Unk_AnimMgr, m_2a08) == 0x2a08, "layout");
static_assert(offsetof(Unk_AnimMgr, m_lock) == 0x2a30, "layout");
static_assert(offsetof(Unk_AnimMgr, m_pCmdFn) == 0x2a50, "layout");

// 0xc814f0 is operator new[] (memory-map id overload); the project defines it as the free
// function sub_0c814f0, so the new-expression of sub_09feb80 goes through this file-local tag
// overload (same call).  Memory-map id 0x36 [V 0x9feb92].
enum Unk_AnimMgrMemId { kAnimMgrMemId = 0x36 };
inline void* operator new[](size_t bytes, Unk_AnimMgrMemId id)
{
    return sub_0c814f0(bytes, id);
}

// Slot index of an anim data of the pool.
static inline uint64_t AnimMgr_SlotIndex(const Unk_AnimMgr* pMgr, const Unk_AnimData* pAnim)
{
    return (uint64_t)(pAnim - pMgr->m_pSlots);
}

// o55-ndanim-25.  Job-counter decrement as inlined at the end of every job (lock xadd -1, then
// the counter-changed notification with the new value).
static inline void AnimMgr_JobDone(Unk_JobHandle* pCounter)
{
    const int64_t old = (int64_t)__atomic_fetch_add(&pCounter->field_20, (uint64_t)-1, __ATOMIC_SEQ_CST);
    sub_0c6a820(pCounter, old - 1);
}

// 3x4 skinning matrix (0x30 bytes) as the identity fills write it [V 0xa00630, 0xa01d50].
// File-local, INFERRED type.
// The stores are unaligned (vmovups), so the rows are written with _mm_storeu_ps.
struct Unk_AnimMgrBoneMat
{
    float m_row[3][4];
};
static inline void AnimMgr_SetIdentity(Unk_AnimMgrBoneMat* pMats, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++) {
        _mm_storeu_ps(pMats[i].m_row[0], _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
        _mm_storeu_ps(pMats[i].m_row[1], _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        _mm_storeu_ps(pMats[i].m_row[2], _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    }
}

// @func 0x009fe6a0 sym=_ZL11sub_09fe6a0PcmPKcz
// @func 0x009fe760 sym=_ZL11sub_09fe760PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09fe6a0, sub_09fe760)

// o55-ndanim-25.  Owner callback `kind` of a slot: resolves the owning process (handle at +0xa0 /
// +0xa8, with the access hooks) under the process critical section; when it is a game object
// whose process flag 4 is clear: kinds 8 / 0x10 / 0x20 / 0x4000 run the object's vf_340 / vf_348
// / vf_350 / vf_358 as the context process (g_17697a0[1] = g_17697a0[0] first); kind 0x40 copies
// the object's world locator (BoundFrame at +0xd0) into the slot.  Other kinds do nothing.
// @func 0x009fe880
void sub_09fe880(int32_t kind, Unk_AnimData* pAnim)
{
    sub_0a769c0(&g_1769a10, "", 0, "");
    // Q14: +0xa0/+0xa8 read as one Unk_ProcessHandle (id loaded after the record test, NULL
    // materialised at each exit [V 0x9fe8a5-0x9fe8d3]); the header still splits the pair.
    Process* pProcess = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pAnim->m_hOwnerRec);
    NdGameObject* pObj = sub_07dbfd0(pProcess);
    if (pObj && !(pObj->m_flags & 4)) {
        switch (kind) {
        case 8:
            sub_0a7e220(pObj, "", 0, "");
            g_17697a0[1] = g_17697a0[0];
            pObj->vf_340();
            sub_0a7e280("", 0, "");
            break;
        case 0x10:
            sub_0a7e220(pObj, "", 0, "");
            g_17697a0[1] = g_17697a0[0];
            pObj->vf_348();
            sub_0a7e280("", 0, "");
            break;
        case 0x20:
            sub_0a7e220(pObj, "", 0, "");
            g_17697a0[1] = g_17697a0[0];
            pObj->vf_350();
            sub_0a7e280("", 0, "");
            break;
        case 0x40: {
            const Locator loc = pObj->m_boundFrame.GetLocatorWs();
            pAnim->SetLocator(loc);
            break;
        }
        case 0x4000:
            sub_0a7e220(pObj, "", 0, "");
            g_17697a0[1] = g_17697a0[0];
            pObj->vf_358();
            sub_0a7e280("", 0, "");
            break;
        }
    }
    DisableCriticalSections(&g_1769a10, "", 0, "");
}

// @func 0x009feab0
void sub_09feab0(Unk_AnimMgr* pMgr)
{
    memset(pMgr->m_bits, 0, sizeof(pMgr->m_bits));
    pMgr->m_pSlots = NULL;
    for (int i = 0; i < 32; i++) {
        for (int j = 0; j < 5; j++) {
            pMgr->m_2008[i][j].m_00 = 0;
            pMgr->m_2008[i][j].m_08 = 0;
        }
    }
    pMgr->m_2a1c = -1;
    pMgr->m_2a20 = NULL;
    // Lock construction: xchg 0, clear +0x10, then a second xchg 0 [V 0x9feb1d..0x9feb31].
    __sync_lock_test_and_set(&pMgr->m_lock.m_word, (int64_t)0);
    pMgr->m_lock.field_10 = 0;
    __sync_lock_test_and_set(&pMgr->m_lock.m_word, (int64_t)0);
    sub_09feb60(pMgr);
    memset(pMgr->m_bits, 0, sizeof(pMgr->m_bits));
}

// @func 0x009feb60
void sub_09feb60(Unk_AnimMgr* pMgr)
{
    for (int i = 0; i < 5; i++)
        pMgr->m_2a08[i] = 0;
}

// @func 0x009feb80
void sub_09feb80(Unk_AnimMgr* pMgr)
{
    pMgr->m_pSlots = new (kAnimMgrMemId) Unk_AnimData[0x300];
    pMgr->m_pCmdFn = NdCustomAnimPlugin_ProcessCommand;
}

// @func 0x009febf0
void sub_09febf0(Unk_AnimMgr* pMgr)
{
}

// @func 0x009fec00
void sub_09fec00(Unk_AnimMgr* pMgr, Unk_AnimMgrCmdFn fn)
{
    pMgr->m_pCmdFn = fn;
}

// Free a slot: every state and bucket bit cleared, the free bit (bitmap 2) set.
// @func 0x009ff1a0
void sub_09ff1a0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim)
{
    if (!pAnim)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    uint64_t w = index >> 6;
    uint64_t bit = 1ull << (index & 63);
    pMgr->m_bits[3][w] &= ~bit;
    pMgr->m_bits[4][w] &= ~bit;
    pMgr->m_bits[5][w] &= ~bit;
    pMgr->m_bits[6][w] &= ~bit;
    pMgr->m_bits[0][w] &= ~bit;
    pMgr->m_bits[1][w] &= ~bit;
    pMgr->m_bits[7][w] &= ~bit;
    for (int b = 0; b < kNumBuckets; b++)
        pMgr->m_bits[8 + b][w] &= ~bit;
    pMgr->m_bits[2][w] |= bit;
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x009ff2d0
void sub_09ff2d0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, bool set)
{
    if (!pAnim)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    if (set) {
        pAnim->m_flags |= 0x200;
        pMgr->m_bits[5][index >> 6] |= 1ull << (index & 63);
    } else {
        pAnim->m_flags &= ~0x200;
        pMgr->m_bits[5][index >> 6] &= ~(1ull << (index & 63));
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x009ff3b0
void sub_09ff3b0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, void* p)
{
    if (!pAnim)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    pAnim->m_160 = (uint64_t)p;
    if (p) {
        pAnim->m_flags |= 0x400;
        pMgr->m_bits[3][index >> 6] |= 1ull << (index & 63);
    } else {
        pAnim->m_flags &= ~0x400;
        pMgr->m_bits[3][index >> 6] &= ~(1ull << (index & 63));
    }
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x009ff4a0
void sub_09ff4a0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim)
{
    if (!pAnim)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    pMgr->m_bits[4][index >> 6] |= 1ull << (index & 63);
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// @func 0x009ff540
void sub_09ff540(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, bool set)
{
    if (!pAnim)
        return;
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    uint64_t bit = 1ull << (index & 63);
    if (set)
        pMgr->m_bits[6][index >> 6] |= bit;
    else
        pMgr->m_bits[6][index >> 6] &= ~bit;
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// o55-ndanim-25.  Clears bitmap 6 (every slot) under the lock.  No callers.
// @func 0x009ff600
void sub_09ff600(Unk_AnimMgr* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_lock.m_word);
    for (int i = 63; i >= 0; i--)   // INFERRED order: the stores run from the last word down
        pMgr->m_bits[6][i] = 0;
    Unk_SpinLockRelease(&pMgr->m_lock.m_word);
}

// Moves the slot to bucket newBucket (no lock).
// @func 0x009ff710
void ChangeBucket(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, uint32_t newBucket)
{
    RECON_ASSERT(newBucket < kNumBuckets, "newBucket < kNumBuckets", ANIM_MGR_FILE, "ChangeBucket", 0x15a);
    if (!pAnim)
        return;
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    uint64_t w = index >> 6;
    uint64_t bit = 1ull << (index & 63);
    for (int b = 0; b < kNumBuckets; b++)
        pMgr->m_bits[8 + b][w] &= ~bit;
    pMgr->m_bits[8 + newBucket][w] |= bit;
}

// @func 0x009ff7f0
uint32_t sub_09ff7f0(const Unk_AnimMgr* pMgr, const Unk_AnimData* pAnim)
{
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    uint64_t w = index >> 6;
    uint64_t bit = 1ull << (index & 63);
    for (uint32_t b = 0; b < kNumBuckets; b++) {
        if (pMgr->m_bits[8 + b][w] & bit)
            return b;
    }
    return kNumBuckets;
}

// Calls fn for every slot set in the mask (slot index < 0x300) whose free bit (bitmap 2) is
// clear.  The next set bit is found before the current slot is processed, and that slot is
// prefetched (two cache lines; one for the first slot).
// @func 0x009ffcc0
void sub_09ffcc0(Unk_AnimMgr* pMgr, const Unk_AnimSlotMask* pMask, Unk_AnimDataFn fn, void* pData)
{
    uint32_t w = 0;
    uint64_t word;
    for (;;) {
        word = pMask->m_words[w];
        if (word)
            break;
        if (++w >= 64)
            return;
    }
    uint64_t lowest = word & -word;
    uint64_t cur = ((uint64_t)w << 6 | 63) - _lzcnt_u64(lowest);
    if (cur > 0x2ff)
        return;
    _mm_prefetch((const char*)pMgr->m_pSlots + (cur << 9), _MM_HINT_T0);
    uint64_t rest = word ^ lowest;

    do {
        uint64_t next;
        if (!rest) {
            for (;;) {
                if (++w > 63)
                    break;
                rest = pMask->m_words[w];
                if (rest)
                    break;
            }
        }
        if (rest) {
            lowest = rest & -rest;
            rest ^= lowest;
            next = ((uint64_t)w << 6 | 63) - _lzcnt_u64(lowest);
            if (next <= 0x2ff) {
                _mm_prefetch((const char*)pMgr->m_pSlots + (next << 9), _MM_HINT_T0);
                _mm_prefetch((const char*)pMgr->m_pSlots + (next << 9) + 0x80, _MM_HINT_T0);
            }
        } else {
            next = 0x1000;   // past the 4096 mask bits
        }
        if (!((pMgr->m_bits[2][cur >> 6] >> (cur & 63)) & 1))
            fn(&pMgr->m_pSlots[cur], pData);
        cur = next;
    } while (cur < 0x300);
}

// Owner callbacks of kinds 8 and 0x40 for the flags set on the slot.
// @func 0x00a00390
void sub_0a00390(Unk_AnimData* pAnim)
{
    if (pAnim->m_flags & 8)
        sub_09fe880(8, pAnim);
    if (pAnim->m_flags & 0x40)
        sub_09fe880(0x40, pAnim);
}

// o55-ndanim-25.  Job of one slot's animation step: the anim control's step (sub_09fae40 /
// sub_09fae60 with m_dt * pAnim->m_08) unless m_14 is set, then (m_14 re-read) the owner callbacks
// 8 / 0x40 (sub_0a00390, inlined); the counter is decremented in every case.
// @func 0x00a003d0
void AsyncObjectUpdate_AnimStep_Job(uint64_t arg)
{
    Unk_AnimMgrJobParams* pParams = (Unk_AnimMgrJobParams*)arg;
    if (!pParams->m_14) {
        void* pAnimControl = pParams->m_pAnimControl;
        Unk_AnimData* pAnim = pParams->m_pAnim;
        if (pAnimControl) {
            const float dt = pParams->m_dt * pAnim->m_08;
            sub_09fae40(pAnimControl, dt);
            sub_09fae60(pAnimControl, dt);
            if (pParams->m_14)
                goto done;
        }
        sub_0a00390(pAnim);
    }
done:
    if (pParams->m_pCounter)
        AnimMgr_JobDone(pParams->m_pCounter);
}

// Job of one slot's anim blend: sub_0a032d0 (mode 0), a second pass with +0x0a set when the slot
// has flag 0x800; then, unless m_14, the owner callbacks 0x10 / 0x40 with flag 0x2000 set around
// them.
// @func 0x00a00480
void AsyncObjectUpdate_AnimBlend_Job(uint64_t arg)
{
    Unk_AnimMgrJobParams* pParams = (Unk_AnimMgrJobParams*)arg;
    Unk_AnimData* pAnim = pParams->m_pAnim;
    Unk_AnimMgrBlendArgs args;
    args.m_04 = 0;
    args.m_08 = g_1524d10[0x2d];
    args.m_09 = pParams->m_14;
    args.m_0a = 0;
    args.m_10 = pParams->m_18;
    args.m_pAnim = pAnim;
    sub_0a032d0(&args);
    if (pAnim->m_flags & 0x800) {
        args.m_04 = 0;
        args.m_08 = g_1524d10[0x2d];
        args.m_09 = pParams->m_14;
        args.m_0a = 1;
        args.m_10 = pParams->m_18;
        args.m_pAnim = pAnim;
        sub_0a032d0(&args);
    }
    if (!pParams->m_14) {
        pAnim->m_flags |= 0x2000;
        if (pAnim->m_flags & 0x10)
            sub_09fe880(0x10, pAnim);
        if (pAnim->m_flags & 0x40)
            sub_09fe880(0x40, pAnim);
        pAnim->m_flags &= ~0x2000;
    }
    if (pParams->m_pCounter)
        AnimMgr_JobDone(pParams->m_pCounter);
}

// Job of one slot's joint blend: sub_0a032d0 (mode 1), owner callback 0x20 (unless m_14) and 0x4000
// (flag 0x4000, even with m_14); then, when g_1524d10 byte +0x2e is set, the slot has skinning
// matrices (+0x108), flag 0x200 is clear and it has joints, every matrix is reset to the identity.
// Ends with sub_0c6a740 on the counter (not the decrement of the other jobs).
// @func 0x00a00570
void AsyncObjectUpdate_JointBlend_Job(uint64_t arg)
{
    Unk_AnimMgrJobParams* pParams = (Unk_AnimMgrJobParams*)arg;
    Unk_AnimData* pAnim = pParams->m_pAnim;
    const auto m14 = pParams->m_14;
    const auto m18 = pParams->m_18;
    Unk_AnimMgrBlendArgs args;
    args.m_04 = 1;
    args.m_08 = g_1524d10[0x2d];
    args.m_09 = m14;
    args.m_0a = 0;
    args.m_10 = m18;
    args.m_pAnim = pAnim;
    sub_0a032d0(&args);
    if (!pParams->m_14 && (pAnim->m_flags & 0x20))
        sub_09fe880(0x20, pAnim);
    if (pAnim->m_flags & 0x4000)
        sub_09fe880(0x4000, pAnim);
    if (g_1524d10[0x2e] && pAnim->m_f8.m_10 && !(pAnim->m_flags & 0x200)) {
        const uint32_t numJoints = pAnim->GetNumJoints();
        if (numJoints)
            AnimMgr_SetIdentity((Unk_AnimMgrBoneMat*)pAnim->m_f8.m_10, numJoints);
    }
    if (pParams->m_pCounter)
        sub_0c6a740(pParams->m_pCounter);
}

// o55-ndanim-25.  Slot callback (sub_09ffcc0) used by AsyncUpdate: takes one parameter block and
// one declaration from each of the three job cursors; the parameter block gets the slot's anim
// control and a new counter (initial value 3; m_dt, m_14, m_18 are not written here).  Step
// declarations have no counter; blend (+0x28 = 2) and joint blend (+0x28 = 1) declarations carry
// the counter at +0x18.  +0x38 is pAnim->m_178 * 16 in all three.
// @func 0x00a01970
void sub_0a01970(Unk_AnimData* pAnim, void* pData)
{
    Unk_AnimMgrJobCursor* pCursor = (Unk_AnimMgrJobCursor*)pData;
    Unk_JobDesc* pStep = pCursor->m_pStep++;
    Unk_JobDesc* pBlend = pCursor->m_pBlend++;
    Unk_JobDesc* pJoint = pCursor->m_pJoint++;
    Unk_AnimMgrJobParams* pParams = pCursor->m_pParams;
    pParams->m_pAnim = pAnim;
    pParams->m_pAnimControl = pAnim->m_10;
    pCursor->m_pParams = pParams + 1;
    Unk_JobHandle* pCounter = sub_0c6a5e0("", 0, "", 3);
    pParams->m_pCounter = pCounter;

    pStep->field_00 = AsyncObjectUpdate_AnimStep_Job;
    pStep->field_08 = (uint64_t)pParams;
    pStep->field_10[0] = 0;
    pStep->field_10[1] = 0;
    pStep->field_10[2] = 0;
    pStep->field_10[3] = 0;
    pStep->field_10[4] = 0;
    pStep->field_38 = (uint64_t)pAnim->m_178 << 4;

    pBlend->field_00 = AsyncObjectUpdate_AnimBlend_Job;
    pBlend->field_08 = (uint64_t)pParams;
    pBlend->field_10[0] = 0;
    pBlend->field_10[1] = (uint64_t)pCounter;
    pBlend->field_10[2] = 0;
    pBlend->field_10[3] = 2;
    pBlend->field_10[4] = 0;
    pBlend->field_38 = (uint64_t)pAnim->m_178 << 4;

    pJoint->field_00 = AsyncObjectUpdate_JointBlend_Job;
    pJoint->field_08 = (uint64_t)pParams;
    pJoint->field_10[0] = 0;
    pJoint->field_10[1] = (uint64_t)pCounter;
    pJoint->field_10[2] = 0;
    pJoint->field_10[3] = 1;
    pJoint->field_10[4] = 0;
    pJoint->field_38 = (uint64_t)pAnim->m_178 << 4;
}

// @func 0x00a01aa0
void sub_0a01aa0(Unk_AnimMgr* pMgr, int32_t v)
{
    pMgr->m_2a1c = v;
}

// o55-ndanim-25.  For every entry of column `column` (count m_2a08[column]): resolves the process
// handle {m_00, m_08} with the access hooks and, for a live process whose flag 4 is clear, calls
// its vtable slot +0xa8 with (a, column) as the context process (g_17697a0[1] = g_17697a0[0]).
// Process::vf_a8 is declared without parameters in unk/process.h (the base slot 0x18000 is
// empty); the call passes esi = a, edx = column [V 0xa01ba2..0xa01bb8], so it goes through the
// slot with that prototype instead of changing the shared declaration.
// @func 0x00a01ab0
void sub_0a01ab0(Unk_AnimMgr* pMgr, uint32_t a, uint32_t column)
{
    typedef void (*Unk_ProcessSlotA8Fn)(Process* p, uint32_t a, uint32_t column);
    for (uint32_t i = 0; i < pMgr->m_2a08[column]; i++) {
        Unk_AnimMgrEntry* pEntry = &pMgr->m_2008[i][column];
        Process* pProcess = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)pEntry->m_00, pEntry->m_08);
        if (pProcess && !(pProcess->m_flags & 4)) {
            sub_0a7e220(pProcess, "", 0, "");
            g_17697a0[1] = g_17697a0[0];
            ((Unk_ProcessSlotA8Fn)(*(void***)pProcess)[0xa8 / 8])(pProcess, a, column);
            sub_0a7e280("", 0, "");
        }
    }
}

// o55-ndanim-25.  Argument block of AnimateDisabledObjectJob [V 0xa01c01..0xa01c23]: the slots to
// process and an index shared by the workers.  File-local (only this TU builds it); INFERRED type.
struct Unk_AnimDisabledJob
{
    Unk_AnimData**   m_ppAnims;   // +0x00 [V]
    uint32_t         m_count;     // +0x08 [V]
    uint32_t         pad_0c;
    volatile int64_t m_next;      // +0x10 [V] lock xadd 1 per item
};
typedef void (*Unk_AnimDisabledFn)(Unk_AnimData* pAnim, Unk_AnimDisabledJob* pJob);

// Processes slots of the shared list until the index passes the count.  A slot with a callback
// at +0x160 gets it called (after touching its owning process through the access hooks; the
// result is unused); otherwise it gets a fresh identity skinning-matrix array (one 0x30-byte
// matrix per joint of the +0x28 record, allocator context 0x31, 16-byte aligned), the previous
// array moving from +0x108 to +0x110, and +0x130 / +0x138 cleared.
// @func 0x00a01bf0
void AnimateDisabledObjectJob(uint64_t arg)
{
    Unk_AnimDisabledJob* pJob = (Unk_AnimDisabledJob*)arg;
    for (int64_t i = __atomic_fetch_add(&pJob->m_next, (int64_t)1, __ATOMIC_SEQ_CST); i < (int64_t)pJob->m_count;
         i = __atomic_fetch_add(&pJob->m_next, (int64_t)1, __ATOMIC_SEQ_CST)) {
        Unk_AnimData* pAnim = pJob->m_ppAnims[i];
        if (pAnim->m_160) {
            Unk_ProcessFromHandle((Unk_ProcessHandleRec*)pAnim->m_hOwnerRec, pAnim->m_hOwnerId);
            ((Unk_AnimDisabledFn)pAnim->m_160)(pAnim, pJob);
        } else {
            // INFERRED: u16 joint count at +0xc of the record at m_28.m_00 [V 0xa01cce].
            const uint16_t numJoints = *(const uint16_t*)((const char*)pAnim->m_28.m_00 + 0xc);
            Unk_AllocContext ctx;
            ctx.field_00 = 0x31;
            Unk_AnimMgrBoneMat* pNextFrameSkinningBoneMats =
                (Unk_AnimMgrBoneMat*)operator new[]((size_t)numJoints * sizeof(Unk_AnimMgrBoneMat), &ctx, 0x10);
            RECON_ASSERT(pNextFrameSkinningBoneMats, "pNextFrameSkinningBoneMats", ANIM_MGR_FILE,
                         "AnimateDisabledObjectJob", 0x5e9);
            AnimMgr_SetIdentity(pNextFrameSkinningBoneMats, numJoints);
            pAnim->m_f8.m_18 = pAnim->m_f8.m_10;
            pAnim->m_f8.m_10 = (uint64_t)pNextFrameSkinningBoneMats;
            pAnim->m_128.m_08 = 0;
            pAnim->m_138 = 0;
        }
    }
}

// sub_0a01ab0 under the default allocator context (id 0) when column `column` has entries.
// @func 0x00a03100
void sub_0a03100(Unk_AnimMgr* pMgr, uint32_t a, uint32_t column)
{
    if (pMgr->m_2a08[column]) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0;
        PushAllocator(&ctx, "", 0, "");
        sub_0a01ab0(pMgr, a, column);
        PopAllocator();
    }
}

// @func 0x00a03160
void sub_0a03160(Unk_AnimMgr* pMgr, void* p)
{
    pMgr->m_2a20 = p;
}

// o55-ndanim-25.  True when g_1524d10 byte +0x84 is set, the slot has bitmap-1 bit set, its bucket
// (sub_09ff7f0, inlined) equals m_2a1c and it is not m_2a20.  No callers.
// @func 0x00a03170
bool sub_0a03170(const Unk_AnimMgr* pMgr, const Unk_AnimData* pAnim)
{
    // Q14: Check the animation setting as a separate flag in the null guard.
    const int disabled = !g_1524d10[0x84];
    if (!pAnim || disabled)
        return false;
    const uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    if (!((pMgr->m_bits[1][index >> 6] >> (index & 63)) & 1))
        return false;
    if ((int32_t)sub_09ff7f0(pMgr, pAnim) != pMgr->m_2a1c)
        return false;
    return pMgr->m_2a20 != pAnim;
}

// Stores p at +0x98 unless it equals the slot's skeleton info (+0x18); flag 0x800 and bitmap 7
// follow p != NULL.  No lock.
// @func 0x00a03260
void sub_0a03260(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, const void* p)
{
    if (!pAnim || (const void*)pAnim->m_pSkelInfo == p)
        return;
    uint64_t index = AnimMgr_SlotIndex(pMgr, pAnim);
    pAnim->m_98 = (uint64_t)p;
    if (p) {
        pAnim->m_flags |= 0x800;
        pMgr->m_bits[7][index >> 6] |= 1ull << (index & 63);
    } else {
        pAnim->m_flags &= ~0x800;
        pMgr->m_bits[7][index >> 6] &= ~(1ull << (index & 63));
    }
}

// o55-ndanim-25.  Job-name records of the four jobs (bss 0x172d800 .. 0x172d848).
static Unk_JobNameRecord g_172d800;
static Unk_JobNameRecord g_172d818;
static Unk_JobNameRecord g_172d830;
static Unk_JobNameRecord g_172d848;

// Static initialiser of the TU: constructs the manager g_172ad80 (sub_09feab0, inlined) and
// registers the four job entry points under their names.
// @func 0x00a042f0
void sub_0a042f0(void)
{
    sub_09feab0((Unk_AnimMgr*)g_172ad80);
    sub_0002570(&g_172d800, "AsyncObjectUpdate_AnimStep_Job", AsyncObjectUpdate_AnimStep_Job);
    sub_0002570(&g_172d818, "AsyncObjectUpdate_AnimBlend_Job", AsyncObjectUpdate_AnimBlend_Job);
    sub_0002570(&g_172d830, "AsyncObjectUpdate_JointBlend_Job", AsyncObjectUpdate_JointBlend_Job);
    sub_0002570(&g_172d848, "AnimateDisabledObjectJob", AnimateDisabledObjectJob);
}
#include "unk/msg.h"

uint32_t sub_0c6f800();
using Mgr=Unk_AnimMgr;
using Params=Unk_AnimMgrJobParams;


// @func 0x009fec10
Unk_AnimData* AllocateAnimData(Mgr* p,uint32_t capacity,void* owner)
{
    Unk_SpinLockAcquire(&p->m_lock.m_word);
    uint64_t index=~0ull;
    for(unsigned w=0;w<64;w++) {
        uint64_t available=~(p->m_bits[0][w]|p->m_bits[1][w]|p->m_bits[2][w]);
        if(available) {
            index=w*64+__builtin_ctzll(available);
            break;
        }
    }
    RECON_ASSERT(index<0x300,"unusedIndex < kMaxAnimData",ANIM_MGR_FILE,"AllocateAnimData",0xbd);
    auto slot=p->m_pSlots+index;
    slot->Reset();
    slot->m_hOwnerRec=owner?*(void**)((char*)owner+0x78):nullptr;
    slot->m_hOwnerId=owner?*(uint32_t*)((char*)owner+0x8c):0;
    uint64_t bit=1ull<<(index&63);
    unsigned word=index>>6;
    p->m_bits[0][word]|=bit;
    for(int k=3;k<=7;k++)p->m_bits[k][word]&=~bit;
    p->m_bits[11][word]|=bit;
    slot->m_f8.m_00=capacity;
    if(capacity)slot->m_f8.m_p=new uint32_t[capacity];
    Unk_SpinLockRelease(&p->m_lock.m_word);
    return slot;
}

template<class Fn>
static void VisitSlots(Mgr* p,const uint64_t* mask,Fn fn)
{
    for(unsigned w=0;w<12;++w) {
        for(uint64_t bits=mask[w];bits;bits&=bits-1) {
            unsigned bit=__builtin_ctzll(bits);
            if(!(p->m_bits[2][w]&(1ull<<bit)))fn(p->m_pSlots+w*64+bit);
        }
    }
}


// @func 0x009ff8a0
void sub_09ff8a0(void* mgr)
{
    auto p=(Mgr*)mgr;
    for(unsigned i=0;i<64;i++) {
        p->m_bits[1][i]|=p->m_bits[0][i];
        p->m_bits[0][i]=p->m_bits[2][i]=0;
    }
    if(sub_09d76e0()) {
        VisitSlots(p,p->m_bits[1],[](Unk_AnimData* a){ if(a->m_10)sub_09fb6a0(a->m_10); });
        sub_09ba500();
    }
    sub_09dc3c0();
}


// @func 0x009ffe30
void sub_09ffe30(void* mgr,uint32_t bucket)
{
    auto p=(Mgr*)mgr;
    RECON_ASSERT(bucket<8,"bucket < kNumBuckets",ANIM_MGR_FILE,"BucketBegin",0x1c5);
    for(unsigned i=0;i<64;i++) {
        auto bits=p->m_bits[0][i]&p->m_bits[bucket+8][i];
        p->m_bits[0][i]^=bits;
        p->m_bits[1][i]|=bits;
    }
}

namespace {
struct UpdateMasks {
    Unk_AnimSlotMask active,disabled;
    unsigned count=0,disabledCount=0;
    UpdateMasks(Mgr* p,unsigned bucket)
    {
        for(unsigned i=0;i<64;i++) {
            auto bits=p->m_bits[8+bucket][i]&~p->m_bits[0][i]&~p->m_bits[4][i];
            active.m_words[i]=bits&~p->m_bits[3][i];
            disabled.m_words[i]=bits&p->m_bits[3][i];
            count+=__builtin_popcountll(active.m_words[i]);
            disabledCount+=__builtin_popcountll(disabled.m_words[i]);
        }
    }
    Params* AllocateParams(Mgr* p,bool paused,float dt)
    {
        auto args=(Params*)operator new[](sizeof(Params)*count,128u);
        for(unsigned i=0;i<count;++i) {
            args[i].m_dt=dt;
            args[i].m_14=paused;
            args[i].m_18=(void*)p->m_pCmdFn;
        }
        return args;
    }
    void CollectDisabled(Mgr* p,Unk_AnimDisabledJob& job)
    {
        job.m_ppAnims=new Unk_AnimData*[0x300];
        job.m_count=0;
        __atomic_exchange_n(&job.m_next,0,__ATOMIC_SEQ_CST);
        VisitSlots(p,disabled.m_words,[&](Unk_AnimData* a){job.m_ppAnims[job.m_count++]=a;});
    }
};

static void RunCallbacks(Mgr* p,uint32_t bucket,unsigned column)
{
    Unk_AllocContext ctx={};
    PushAllocator(&ctx,"",0,"");
    sub_0a01ab0(p,bucket,column);
    PopAllocator();
}
}


// @func 0x00a00660
void sub_0a00660(void* mgr,uint32_t bucket,bool paused)
{
    auto p=(Mgr*)mgr;
    *(uint32_t*)(g_1524d10+0xf0)=sub_0c6f800();
    float dt=sub_09dc4c0();
    RECON_ASSERT(bucket<8,"bucket < kNumBuckets",ANIM_MGR_FILE,"AsyncUpdate",0x333);
    UpdateMasks slots(p,bucket);
    if(!(slots.count|slots.disabledCount))return;
    ScopedTempAllocator temp("",0,"");
    Unk_JobHandle* gate[2];
    Unk_JobHandle* done[3];
    for(auto& h:gate)h=sub_0c6a5e0("",0,"",1);
    for(auto& h:done)h=sub_0c6a5e0("",0,"",slots.count!=0);
    Unk_JobDesc* pass[3]={};
    if(slots.count) {
        for(auto& d:pass)d=(Unk_JobDesc*)operator new[](sizeof(Unk_JobDesc)*slots.count,64u);
        Unk_AnimMgrJobCursor cursor={pass[0],pass[1],pass[2],0,slots.AllocateParams(p,paused,dt)};
        sub_09ffcc0(p,&slots.active,sub_0a01970,&cursor);
    }
    ((Mgr*)g_172ad80)->m_2a1c=bucket;
    if(p->m_2a08[1])sub_0a01ab0(p,bucket,1);
    if(slots.count) {
        auto groups=(Unk_SpawnerJobData*)operator new[](sizeof(Unk_SpawnerJobData)*3,64u);
        auto jobs=(Unk_JobDesc*)operator new[](sizeof(Unk_JobDesc)*3,64u);
        for(int i=0;i<3;i++) {
            groups[i]={pass[i],slots.count,16};
            // The original zeroes +0x10..+0x3f of each descriptor (vmovups ymm0 at 0xa0144b..0xa014a3)
            // before setting the fields; the scheduler reads all of them.
            jobs[i]={};
            jobs[i].field_00=SpawnerJob;
            jobs[i].field_08=(uint64_t)&groups[i];
            jobs[i].field_10[0]=(uint64_t)done[i];
            if(i) {
                jobs[i].field_10[1]=(uint64_t)gate[i-1];
                jobs[i].field_10[3]=0;
            }
        }
        sub_0c6ad30(jobs,3,nullptr,"",0,"",3,0x3f);
    }
    unsigned workers=sub_0c6b2f0();
    if(workers>slots.disabledCount)workers=slots.disabledCount;
    auto disabledDone=sub_0c6a5e0("",0,"",workers);
    Unk_AnimDisabledJob disabled;
    if(slots.disabledCount) {
        slots.CollectDisabled(p,disabled);
        auto jobs=(Unk_JobDesc*)(((uintptr_t)__builtin_alloca(64*workers+64)+63)&~uintptr_t(63));
        auto array=sub_0c6aa30(workers,3,0x3f);
        for(unsigned i=0;i<workers;i++) {
            jobs[i]={};                         // +0x10..+0x3f zeroed first (0xa01700..0xa01730)
            jobs[i].field_00=AnimateDisabledObjectJob;
            jobs[i].field_08=(uint64_t)&disabled;
            jobs[i].field_10[0]=(uint64_t)disabledDone;
        }
        sub_0c6abd0(array,jobs,workers);
        sub_0c6ab40(array);
    }
    for(unsigned i=0;i<3;i++) {
        if(p->m_2a08[i+2]&&!paused) {
            sub_0c6b160(done[i],0,0);
            RunCallbacks(p,bucket,i+2);
        }
        if(i<2)AnimMgr_JobDone(gate[i]);
    }
    for(auto h:done)sub_0c6b160(h,0,0);
    sub_0c6b160(disabledDone,0,0);
    ((Mgr*)g_172ad80)->m_2a1c=-1;
    for(auto h:done)sub_0c6a740(h);
    for(auto h:gate)sub_0c6a740(h);
    sub_0c6a740(disabledDone);
    memset(p->m_2a08,0,sizeof(p->m_2a08));
}


// @func 0x00a01dc0
void sub_0a01dc0(void* mgr,uint32_t bucket,bool paused)
{
    auto p=(Mgr*)mgr;
    *(uint32_t*)(g_1524d10+0xf0)=sub_0c6f800();
    float dt=sub_09dc4c0();
    RECON_ASSERT(bucket<8,"bucket < kNumBuckets",ANIM_MGR_FILE,"SyncUpdate",0x42a);
    UpdateMasks slots(p,bucket);
    if(!(slots.count|slots.disabledCount))return;
    ScopedTempAllocator temp("",0,"");
    auto args=slots.AllocateParams(p,paused,dt);
    ((Mgr*)g_172ad80)->m_2a1c=bucket;
    if(p->m_2a08[1])sub_0a01ab0(p,bucket,1);
    for(unsigned i=0;i<3;i++) {
        auto cursor=args;
        VisitSlots(p,slots.active.m_words,[&](Unk_AnimData* slot) {
            if(i==0) {
                cursor->m_pAnim=slot;
                cursor->m_pAnimControl=slot->m_10;
                cursor->m_pCounter=nullptr;
                AsyncObjectUpdate_AnimStep_Job((uint64_t)cursor);
            } else if(i==1)AsyncObjectUpdate_AnimBlend_Job((uint64_t)cursor);
            else AsyncObjectUpdate_JointBlend_Job((uint64_t)cursor);
            ++cursor;
        });
        if(p->m_2a08[i+2]&&!paused)RunCallbacks(p,bucket,i+2);
    }
    if(slots.disabledCount) {
        Unk_AnimDisabledJob disabled;
        slots.CollectDisabled(p,disabled);
        AnimateDisabledObjectJob((uint64_t)&disabled);
    }
    ((Mgr*)g_172ad80)->m_2a1c=-1;
    memset(p->m_2a08,0,sizeof(p->m_2a08));
}

void sub_09fb140(void*,void*,void*,uint32_t);
namespace {
struct AnimOutput {
    uint64_t type;
    const Unk_Mat44* root;
    void* data;
    uint16_t first,count;
};

struct ObjectCommands {
    Unk_AnimCmdList list;
    uint64_t extra;

    uint32_t* cmd(uint16_t code,unsigned n=1)
    {
        unsigned index=list.m_numWords;
        AnimCmdHeader(list.m_pWords,index,code,n);
        list.m_numWords+=n;
        return list.m_pWords+index+1;
    }

    void samples(const void* skel,unsigned section,uint16_t opcode)
    {
        cmd(2);
        unsigned count=sub_09bb0d0((const Unk_RsxSkel*)skel,section);
        for(unsigned i=0;i<count;i++) {
            auto words=cmd(3,3);
            words[0]=i;
            list.m_maxInstance=0;
            cmd(opcode,2)[0]=0;
            cmd(4);
            words[1]=list.m_maxInstance+1;
            list.m_maxInstance=0;
        }
        extra=0;
        cmd(5);
    }

    void plugins(Unk_AnimData* a)
    {
        struct Plugin { uint32_t id,pad; const void* data; unsigned size; uint8_t flags; };
        auto context=a->m_180;
        if(context) {
            float scale=_mm_cvtss_f32(sub_09f6c50(&a->m_28,0)->m_scale.m);
            auto words=cmd(0x14,4);
            memcpy(words,&context,8);
            memcpy(words+2,&scale,4);
        }
        for(auto plugin=(Plugin*)a->m_148.m_p;plugin->id;++plugin) {
            if(!(plugin->flags&1))continue;
            if(plugin->flags&2)cmd(0x12);
            auto words=cmd(0x16,4+plugin->size/4);
            words[0]=plugin->id;
            memcpy(words+1,&context,8);
            if(plugin->size>=4)memcpy(words+3,plugin->data,plugin->size&~3u);
        }
        if(context) {
            auto words=cmd(0x15,4);
            memcpy(words,&context,8);
            memcpy(words+2,g_1524d10+0xfc,4);
        }
    }

    void custom(unsigned id,void* data,Unk_Mat44* matrix)
    {
        auto words=cmd(0x16,10);
        words[0]=id;
        memset(words+1,0,8);
        memcpy(words+5,&data,8);
        memcpy(words+7,&matrix,8);
    }

    void output(const AnimOutput* outputs,unsigned n)
    {
        auto words=cmd(0x17,26);
        memcpy(words,outputs,sizeof(AnimOutput)*n);
        words[24]=n;
    }
};

static uint16_t SkelCount(const void* skel,int offset)
{
    return *(const uint16_t*)((const char*)skel+offset);
}

static void CreateAnimCmdsForObject(ObjectCommands& c,Unk_AnimData* a,unsigned pass,bool second,
                                    bool retarget,unsigned state,unsigned flags)
{
    RECON_ASSERT(a->m_10,"pAnimData->m_pAnimControl",ANIM_MGR_FILE,"CreateAnimCmdsForObject",0x4fa);
    if(second&&!retarget)return;
    bool source=retarget&&!second&&!pass;
    auto info=source?(const Unk_AnimSkelInfo*)a->m_98:a->m_pSkelInfo;
    auto skel=info->m_28;
    auto bindings=*(void***)((char*)info->m_30+0x50);
    auto& cache=a->m_28;
    auto weights=(float*)cache.m_18;
    if(g_1524d10[0xd3])memset(weights,0,4*SkelCount(cache.m_00,0x20));
    unsigned mask=*(uint32_t*)(g_1524d10+0xdc);
    if(mask)for(unsigned j=0;j<32&&j<SkelCount(cache.m_00,0x20);j++)
        if(mask&(1u<<j))weights[j]=0;

    void* next=nullptr;
    if(flags&4) {
        Unk_AllocContext ctx={};
        ctx.field_00=0x31;
        next=operator new[](SkelCount(cache.m_00,12)*48,&ctx,16);
        RECON_ASSERT(next,"pNextFrameSkinningBoneMats",ANIM_MGR_FILE,"CreateAnimCmdsForObject",0x516);
        a->m_f8.m_18=a->m_f8.m_10;
    }
    const void* header[]={info,bindings?bindings[0]:nullptr,bindings?bindings[2]:nullptr,
        bindings?bindings[1]:nullptr,cache.m_08,cache.m_10,cache.m_18,cache.m_20,a};
    memcpy(c.cmd(0,19),header,sizeof(header));
    unsigned sections=((uint8_t*)skel)[0x12];
    for(unsigned section=0;section<sections;section++) {
        unsigned n=0;
        AnimOutput outputs[3]={};
        if(flags&2)outputs[n++]={4,nullptr,cache.m_08,0,SkelCount(skel,14)};
        if(flags&4) {
            sub_09ff2d0((Mgr*)g_172ad80,a,false);
            a->m_f8.m_10=(uintptr_t)next;
            a->m_128.m_08=0;
            a->m_138=0;
            outputs[n++]={2,nullptr,next,0,SkelCount(skel,12)};
        }
        c.cmd(1);
        if(second) {
            c.samples(skel,section,13);
            uint64_t data[]={a->m_98,(uintptr_t)a->m_pSkelInfo,a->m_148.m_08};
            memcpy(c.cmd(0x1d,7),data,sizeof(data));
            a->m_148.m_08=0;
        } else if(state==1) {
            c.cmd(2);
            sub_09fb140(a->m_10,&c.list,(void*)info,section);
            c.cmd(5);
            if(flags&2)a->m_flags&=~0x80;
            else a->m_flags|=0x80;
        } else if(state==2) {
            c.samples(skel,section,11);
            void* data[]={cache.m_08,cache.m_20};
            memcpy(c.cmd(16,5),data,sizeof(data));
        }
        c.cmd(17);
        if(source) {
            unsigned count=SkelCount(skel,14);
            Unk_AllocContext ctx={};
            ctx.field_00=11;
            void* temp=operator new[](count*48,&ctx);
            a->m_148.m_08=(uintptr_t)memset(temp,0xef,count*48);
            c.cmd(19);
            AnimOutput out={4,nullptr,temp,0,(uint16_t)count};
            c.output(&out,1);
        } else {
            if(!pass&&!section&&a->m_148.m_p)c.plugins(a);
            c.cmd(18);
            c.cmd(19);
            if(flags&1)c.custom(0x248b1aae,cache.m_10,&a->m_xform);
            if((flags&4)&&!(a->m_flags&1))c.custom(0x514c0761,a->m_pBound,&a->m_xform);
            c.output(outputs,n);
        }
        c.cmd(6);
    }
    c.cmd(7);
}
}


// @func 0x00a032d0
void sub_0a032d0(Unk_AnimMgrBlendArgs* args)
{
    auto a=args->m_pAnim;
    bool retarget=a->m_98&&a->m_98!=(uintptr_t)a->m_pSkelInfo;
    uint8_t state=a->GetStateA(args->m_04);
    uint8_t flags=a->GetStateB(args->m_04);
    if(!state||(args->m_09&&!(flags&4)))return;
    if(retarget&&!args->m_0a&&!args->m_04)flags=2;
    if(args->m_08||(a->m_flags&2)) {
        if(args->m_0a)return;
        if(a->m_28.m_08)state=2;
    }
    ScopedTempAllocator temp("",0,"");
    ObjectCommands cmds={{(uint32_t*)operator new[](0x8000,128u),0x2000,0,0},0};
    if(a->m_160) {
        ((void(*)(Unk_AnimData*,Unk_AnimMgrBlendArgs*))a->m_160)(a,args);
    } else if(a->m_10) {
        CreateAnimCmdsForObject(cmds,a,args->m_04,args->m_0a,retarget,state,flags);
    } else {
        Unk_AllocContext ctx={};
        ctx.field_00=0x31;
        auto count=SkelCount(a->m_28.m_00,12);
        auto next=(Unk_AnimMgrBoneMat*)operator new[](count*48,&ctx,16);
        RECON_ASSERT(next,"pNextFrameSkinningBoneMats",ANIM_MGR_FILE,"AnimateObject",0x633);
        AnimMgr_SetIdentity(next,count);
        a->m_f8.m_18=a->m_f8.m_10;
        a->m_f8.m_10=(uintptr_t)next;
        a->m_128.m_08=0;
        a->m_138=0;
    }
    RECON_ASSERT(cmds.list.m_numWords<0x8000,"animCmdList.GetNumWordsUsed() < kAnimCmdMemSize",
                 ANIM_MGR_FILE,"AnimateObject",0x646);
    ProcessAnimCmdList(&cmds.list,(Unk_AnimMgrCmdFn)args->m_10,(void*)(uintptr_t)args->m_09);
}
