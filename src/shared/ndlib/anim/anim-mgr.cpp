// shared/src/ndlib/anim/anim-mgr.cpp (TU 1116, 0x9fe6a0..0xa043fc, 36 functions; 20 here).
// Reconstruction by o55-ndanim-9.  Path from the assert strings (ChangeBucket, BucketBegin).
//
// The animation manager (Unk_AnimMgr, unk/anim-layer.h; global g_172ad80): the pool of 0x300
// Unk_AnimData slots and sixteen slot bitmaps (state bits and kNumBuckets update buckets),
// updated under the spin lock at +0x2a30, and the slot iterator sub_09ffcc0 used by the
// game-object shape queries and the overlay observer.
//
// Not reconstructed (left out, claims released): sub_09fe880 (552 bytes, per-slot owner
// callbacks through the NdGameObject vtable under the process access checks), AllocateAnimData
// 0x9fec10, sub_09ff600, sub_09ff8a0, BucketBegin 0x9ffe30, the async job entry points
// 0xa003d0 / 0xa00480 / 0xa00570, AsyncUpdate 0xa00660, sub_0a01970, sub_0a01ab0,
// AnimateDisabledObjectJob 0xa01bf0, SyncUpdate 0xa01dc0, sub_0a03170, sub_0a032d0, sub_0a042f0.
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

// @func 0x009fe6a0 sym=_ZL11sub_09fe6a0PcmPKcz
// @func 0x009fe760 sym=_ZL11sub_09fe760PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09fe6a0, sub_09fe760)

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

// @func 0x00a01aa0
void sub_0a01aa0(Unk_AnimMgr* pMgr, int32_t v)
{
    pMgr->m_2a1c = v;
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
