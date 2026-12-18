// fg-draw-mgr.cpp
// Original path: shared/src/ndlib/render/fg-draw-mgr.cpp (TU 1254)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
//   fg-draw-mgr.cpp' in the asserts of AllocateInstance, FreeInstance, FrameBegin, ...
// Address range 0x0ac06f0 - 0x0ac417e, 30 functions, all reconstructed here.
// Reconstructed by render-1; render-49 added 0xac2490 PrepareInstanceForRendering and 0xac3b80
// (per-anim-data joint / matrix setup, file-local overlays of Unk_AnimData +0x108..+0x127, the
// instance and its sub_0afb770 block).  Still open: none (UNRESOLVED points are marked in place;
// unk/foreground.h still says "not reconstructed" for both, owner render-1).
//
// The foreground draw manager (g_17a8d00, Unk_FgDrawMgr in unk/foreground.h) hands out
// foreground render instances from the Unk_Foreground table, tracks which anim data drives
// which instance (the u32 list at Unk_AnimData +0xf8) and recycles freed instances three
// frames later (after the GPU is done with them).  It also runs the per-anim-data prepare
// pass, inline or as up to six jobs.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/corelib-memory.h"   // operator new[](size, Unk_AllocContext*, align)
#include "unk/startup.h"          // g_1524a70, Unk_JobDesc, sub_0c6af50
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-util.h"       // GetCurrentFrameNumber, sub_09b1e60
#include "unk/anim-layer.h"       // Unk_AnimData, Unk_AnimMgr, Unk_AnimSlotMask, sub_09ffcc0
#include "unk/camera.h"           // sub_0748060
#include "unk/foreground.h"       // Unk_FgDrawMgr
#include "unk/render.h"           // sub_0aa82a0, Unk_RenderCamera (render-49)
#include "unk/game-object.h"      // sub_09f6ee0 (render-49)
#include "unk/msg.h"              // sub_0c84640 PrintToActiveMsgOutput (render-49)
#include "../../corelib/job/job-system.h"   // SpawnerJob, Unk_SpawnerJobData

#define FGDM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/fg-draw-mgr.cpp"

static_assert(offsetof(Unk_FgDrawMgr, m_lock) == 0x4f0, "m_lock");
static_assert(offsetof(Unk_FgDrawMgr, m_allocated) == 0x580, "m_allocated");
static_assert(offsetof(Unk_FgDrawMgr, m_freed) == 0x980, "m_freed");
static_assert(offsetof(Unk_FgDrawMgr, m_1980) == 0x1980, "m_1980");
static_assert(sizeof(Unk_FgPrepareJobParams) == 0x20, "Unk_FgPrepareJobParams");

// File-local view of Unk_AnimData::m_f8 (+0xf8), which only this TU reads this way.  Names from
// the assert 'pAnimData->m_numDrivenInstances < pAnimData->m_maxNumDrivenInstances'.
struct Fgdm_DrivenInstances
{
    uint32_t  m_maxNumDrivenInstances;  // +0xf8 [V]
    uint32_t  m_numDrivenInstances;     // +0xfc [V]
    uint32_t* m_pDrivenInstances;       // +0x100 [V] instance indices
};

static inline Fgdm_DrivenInstances* Fgdm_Driven(Unk_AnimData* pAnimData)
{
    return (Fgdm_DrivenInstances*)&pAnimData->m_f8;
}

static inline Unk_AnimMgr* Fgdm_AnimMgr()
{
    return (Unk_AnimMgr*)g_172ad80;
}

// Frame timing block +0x60 (time scale [I]); the instance is paused when it is <= 0.
static inline bool Fgdm_Paused()
{
    return *(const float*)((const char*)g_1524a70.field_18 + 0x60) <= 0.0f;
}

// Lowest set bit of an 8192-bit map, ~0 when none.
static inline uint64_t Fgdm_FirstSet(const uint64_t* pBits)
{
    for (uint32_t w = 0; w <= 0x7f; ++w) {
        const uint64_t word = pBits[w];
        if (word)
            return ((uint64_t)w << 6 | 63) - _lzcnt_u64(word & -word);
    }
    return ~0ull;
}

// Lowest set bit above i, ~0 when none.
static inline uint64_t Fgdm_NextSet(const uint64_t* pBits, uint64_t i)
{
    const uint64_t bit = 1ull << (i & 63);
    const uint64_t rest = pBits[i >> 6] & ~((bit - 1) | bit);
    if (rest)
        return (i | 63) - _lzcnt_u64(rest & -rest);
    for (uint64_t w = ((i & ~63ull) >> 6) + 1; w <= 0x7f; ++w) {
        const uint64_t word = pBits[w];
        if (word)
            return (w << 6 | 63) - _lzcnt_u64(word & -word);
    }
    return ~0ull;
}

static inline void Fgdm_Prefetch(const void* p)
{
    _mm_prefetch((const char*)p, _MM_HINT_T0);
}

// Anim slots of a bucket that are allocated (bits0 clear) and not excluded (bitmap 4).
static inline void Fgdm_BucketMask(Unk_AnimSlotMask* pMask, const Unk_AnimMgr* pMgr, int32_t bucket)
{
    for (int i = 0; i < 64; i++)
        pMask->m_words[i] = ~pMgr->m_bits[0][i] & pMgr->m_bits[8 + bucket][i];
    for (int i = 0; i < 64; i++)
        pMask->m_words[i] = ~pMgr->m_bits[4][i] & pMask->m_words[i];
}

// @func 0x00ac06f0 sym=_ZL11sub_0ac06f0PcmPKcz
// @func 0x00ac07b0 sym=_ZL11sub_0ac07b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac06f0, sub_0ac07b0)

// Destructor (registered with __cxa_atexit by the static initializer): only the instance pool
// has a destructor.
// @func 0x00ac08d0 sym=_ZN13Unk_FgDrawMgrD2Ev
Unk_FgDrawMgr::~Unk_FgDrawMgr()
{
}

// @func 0x00ac08e0 sym=_ZN13Unk_FgDrawMgrC2Ev
Unk_FgDrawMgr::Unk_FgDrawMgr()
    : m_allocated(), m_freed(), m_1980(false)
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
}

// Called from GameInitInternal.
// @func 0x00ac0920
void Unk_FgDrawMgr::Init(U32 maxInstances)
{
    Unk_Foreground::Init(maxInstances);
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
}

// @func 0x00ac0940
Unk_FgInstance* Unk_FgDrawMgr::AllocateInstance(Unk_AnimData* pAnimData)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT(pAnimData, "pAnimData", FGDM_FILE, "AllocateInstance", 0x3a);
    Fgdm_DrivenInstances* pDriven = Fgdm_Driven(pAnimData);
    RECON_ASSERTF(pDriven->m_numDrivenInstances < pDriven->m_maxNumDrivenInstances,
                  "pAnimData->m_numDrivenInstances < pAnimData->m_maxNumDrivenInstances",
                  FGDM_FILE, "AllocateInstance", 0x45, "Requested %i, Max %i\n",
                  pDriven->m_numDrivenInstances, pDriven->m_maxNumDrivenInstances);

    // Taken = in use | allocated this frame | freed in any of the last four frames.
    uint64_t taken[0x80];
    memset(taken, 0, sizeof(taken));
    const uint64_t* pUsed = (const uint64_t*)m_head.m_table;
    for (uint64_t i = 0; i < 0x80; ++i)
        taken[i] = pUsed[i] | m_allocated[i];
    for (int f = 0; f < 4; ++f)
        for (uint64_t i = 0; i < 0x80; ++i)
            taken[i] |= m_freed[f][i];

    uint64_t unusedIndex = ~0ull;
    for (uint64_t w = 0; w < 0x80; ++w) {
        const uint64_t clear = ~taken[w] & (taken[w] + 1);   // lowest clear bit
        if (clear) {
            unusedIndex = (w << 6 | 63) - _lzcnt_u64(clear);
            break;
        }
    }

    Unk_FgInstance* pInst;
    if ((uint32_t)unusedIndex < m_maxInstances) {
        const uint32_t index = (uint32_t)unusedIndex;
        pInst = &m_head.m_pInstances[index];
        m_allocated[index >> 6] |= 1ull << (index & 63);
        RECON_ASSERT(index < 0x0000FFFF, "unusedIndex < 0x0000FFFF", FGDM_FILE,
                     "AllocateInstance", 0x65);
        pDriven->m_pDrivenInstances[pDriven->m_numDrivenInstances++] = index;
    } else {
        RECON_ASSERTF(false, "unusedIndex < m_maxInstances", FGDM_FILE, "AllocateInstance", 0x5b,
                      "Too many foreground instances (max is %d)", m_maxInstances);
        pInst = NULL;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
    return pInst;
}

// Inlined body of DetachInstanceFromAnimData (also emitted out of line below).
static inline void Fgdm_Detach(Unk_FgDrawMgr* self, const Unk_FgInstance* pInst,
                               Unk_AnimData* pAnimData)
{
    Fgdm_DrivenInstances* pDriven = Fgdm_Driven(pAnimData);
    const uint32_t oldNumDrivenInstance = pDriven->m_numDrivenInstances;
    const uint32_t index = (uint32_t)(pInst - self->m_head.m_pInstances);
    for (uint32_t i = 0; i < oldNumDrivenInstance; ++i) {
        if (pDriven->m_pDrivenInstances[i] == index) {
            pDriven->m_numDrivenInstances = oldNumDrivenInstance - 1;
            pDriven->m_pDrivenInstances[i] =
                pDriven->m_pDrivenInstances[pDriven->m_numDrivenInstances];
            break;
        }
    }
    RECON_ASSERT(pDriven->m_numDrivenInstances == oldNumDrivenInstance - 1,
                 "pAnimData->m_numDrivenInstances == oldNumDrivenInstance - 1", FGDM_FILE,
                 "DetachInstanceFromAnimData", 0xa3);
}

// Free an instance: clear its allocated / in-use bits and mark it freed in this frame; it is
// released by FrameBegin three frames later.  Detaches it from pAnimData unless keepAttached.
// @func 0x00ac0cb0
void Unk_FgDrawMgr::FreeInstance(Unk_FgInstance* pInst, Unk_AnimData* pAnimData, bool keepAttached)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    if (pInst) {
        RECON_ASSERT(pAnimData, "pAnimData", FGDM_FILE, "FreeInstance", 0x72);
        const uint32_t index = (uint32_t)(pInst - m_head.m_pInstances);
        const uint32_t w = index >> 6;
        const uint64_t bit = 1ull << (index & 63);
        m_allocated[w] &= ~bit;
        ((uint64_t*)m_head.m_table)[w] &= ~bit;
        m_freed[GetCurrentFrameNumber() & 3][w] |= bit;
        if (pAnimData && !keepAttached)
            Fgdm_Detach(this, pInst, pAnimData);
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00ac0e80
void Unk_FgDrawMgr::DetachInstanceFromAnimData(Unk_FgInstance* pInst, Unk_AnimData* pAnimData)
{
    if (!pInst || !pAnimData)
        return;
    Fgdm_Detach(this, pInst, pAnimData);
}

// @func 0x00ac0f30
void Unk_FgDrawMgr::AttachInstanceToAnimData(Unk_FgInstance* pInst, Unk_AnimData* pAnimData)
{
    if (!pInst || !pAnimData)
        return;
    Fgdm_DrivenInstances* pDriven = Fgdm_Driven(pAnimData);
    RECON_ASSERTF(pDriven->m_numDrivenInstances < pDriven->m_maxNumDrivenInstances,
                  "pAnimData->m_numDrivenInstances < pAnimData->m_maxNumDrivenInstances",
                  FGDM_FILE, "AttachInstanceToAnimData", 0x89, "Requested %i, Max %i\n",
                  pDriven->m_numDrivenInstances, pDriven->m_maxNumDrivenInstances);
    pDriven->m_pDrivenInstances[pDriven->m_numDrivenInstances++] =
        (uint32_t)(pInst - m_head.m_pInstances);
}

// Is the instance driven by pAnimData?  No callers.
// @func 0x00ac1010
bool Unk_FgDrawMgr::sub_0ac1010(const Unk_FgInstance* pInst, Unk_AnimData* pAnimData)
{
    if (!pInst || !pAnimData)
        return false;
    Fgdm_DrivenInstances* pDriven = Fgdm_Driven(pAnimData);
    const uint32_t index = (uint32_t)(pInst - m_head.m_pInstances);
    // Q14: Use a 32-bit loop index to match the driven-instance count.
    for (uint32_t i = 0; i < pDriven->m_numDrivenInstances; ++i)
        if (pDriven->m_pDrivenInstances[i] == index)
            return true;
    return false;
}

// Find the driven instance whose member at +0x1a0 is p; optionally return the instance.
// Caller: sub_0692460.
// @func 0x00ac1060
bool Unk_FgDrawMgr::sub_0ac1060(const void* p, Unk_AnimData* pAnimData, Unk_FgInstance** ppOut)
{
    if (!p || !pAnimData)
        return false;
    Fgdm_DrivenInstances* pDriven = Fgdm_Driven(pAnimData);
    for (uint32_t i = 0; i < pDriven->m_numDrivenInstances; ++i) {
        Unk_FgInstance* pInst = &m_head.m_pInstances[pDriven->m_pDrivenInstances[i]];
        if ((const char*)pInst + 0x1a0 == (const char*)p) {
            if (ppOut)
                *ppOut = pInst;
            return true;
        }
    }
    return false;
}

// @func 0x00ac10d0
// Thunk (jmp) to sub_0afb120; no callers.
void sub_0ac10d0(Unk_FgInstance* pInst)
{
    sub_0afb120(pInst);
}

// Called from GameLoopUpdate.  Merges this frame's allocations into the in-use map and
// releases the instances freed three frames ago (their GPU work is done).
// @func 0x00ac10e0
void Unk_FgDrawMgr::FrameBegin()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    uint64_t* pUsed = (uint64_t*)m_head.m_table;
    for (uint64_t i = 0; i < 0x80; ++i)
        pUsed[i] |= m_allocated[i];
    memset(m_allocated, 0, sizeof(m_allocated));

    const int64_t frame = GetCurrentFrameNumber();
    const int64_t frameToFreeInstancesFor = frame - 3;
    if (frameToFreeInstancesFor >= 0) {
        RECON_ASSERT(*(const uint64_t*)((const char*)sub_09b1e60(frameToFreeInstancesFor) + 0x9d8),
                     "GetRenderFrameParams(frameToFreeInstancesFor)->m_gfxEopTick", FGDM_FILE,
                     "FrameBegin", 0xe0);
        uint64_t* pBits = m_freed[frameToFreeInstancesFor & 3];
        uint64_t i = Fgdm_FirstSet(pBits);
        if (i < m_maxInstances) {
            Fgdm_Prefetch(&m_head.m_pInstances[(uint32_t)i]);
            while ((uint32_t)i < m_maxInstances) {
                const uint32_t cur = (uint32_t)i;
                i = Fgdm_NextSet(pBits, cur);
                if (i < m_maxInstances) {
                    Fgdm_Prefetch(&m_head.m_pInstances[i]);
                    Fgdm_Prefetch((const char*)&m_head.m_pInstances[i] + 0x80);
                }
                sub_0afb120(&m_head.m_pInstances[cur]);
            }
        }
        memset(pBits, 0, 0x400);
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// Merge this frame's allocations into the in-use map (no lock).  Caller: PreProcessUpdate.
// @func 0x00ac1360
void Unk_FgDrawMgr::sub_0ac1360()
{
    uint64_t* pUsed = (uint64_t*)m_head.m_table;
    for (uint64_t i = 0; i < 0x80; ++i)
        pUsed[i] |= m_allocated[i];
    memset(m_allocated, 0, sizeof(m_allocated));
}

// Call funcPtr for every instance whose bit is set in pBits (index < m_maxInstances).
// @func 0x00ac13b0
void Unk_FgDrawMgr::ForAllInstances(const uint64_t* pBits, Unk_FgInstanceFn funcPtr, void* pData)
{
    RECON_ASSERT(funcPtr, "funcPtr", FGDM_FILE, "ForAllInstances", 0x2b3);
    uint64_t i = Fgdm_FirstSet(pBits);
    if (i >= m_maxInstances)
        return;
    Fgdm_Prefetch(&m_head.m_pInstances[(uint32_t)i]);
    while ((uint32_t)i < m_maxInstances) {
        const uint32_t cur = (uint32_t)i;
        i = Fgdm_NextSet(pBits, cur);
        if (i < m_maxInstances) {
            Fgdm_Prefetch(&m_head.m_pInstances[i]);
            Fgdm_Prefetch((const char*)&m_head.m_pInstances[i] + 0x80);
        }
        funcPtr(&m_head.m_pInstances[cur], pData);
    }
}

// Caller: sub_00075e0.
// @func 0x00ac1570
void Unk_FgDrawMgr::sub_0ac1570(int32_t bucket)
{
    sub_0ac1580(bucket, 0);
}

// Prepare pass over the anim data of one bucket: inline through sub_09ffcc0, or (g_1525ff0)
// split into up to six PrepareFgJob jobs run with SpawnerJob.
// @func 0x00ac1580
void Unk_FgDrawMgr::sub_0ac1580(int32_t bucket, uint32_t arg)
{
    Unk_FgPrepareCtx ctx;
    ctx.m_pInstances = m_head.m_pInstances;
    ctx.m_arg = arg;
    ctx.m_paused = Fgdm_Paused();
    ctx.m_force = m_1980;
    Unk_AnimMgr* pMgr = Fgdm_AnimMgr();

    if (g_1525ff0) {
        Unk_AnimSlotMask mask;
        Fgdm_BucketMask(&mask, pMgr, bucket);
        int64_t numBits = 0;
        for (uint64_t i = 0; i < 0x40; ++i)
            numBits += __builtin_popcountll(mask.m_words[i]);
        const int32_t count = (int32_t)numBits;

        Unk_AllocContext listCtx;
        listCtx.field_00 = 0xb;
        Unk_AnimData** ppAnims = new (&listCtx, 0x40) Unk_AnimData*[count];
        sub_0ac1fa0(pMgr, bucket, ppAnims);

        Unk_AllocContext jobCtx;
        jobCtx.field_00 = 0xb;
        Unk_JobDesc* pJobs = new (&jobCtx, 0x40) Unk_JobDesc[6];
        if (count == 0)
            return;

        Unk_FgPrepareJobParams params[6];
        const float perJob = (float)count / 6.0f;
        float acc = 0.0f;
        uint32_t start = 0;
        int32_t numJobs = 0;
        for (uint32_t j = 0; j < 6; ++j) {
            acc = perJob + acc;
            const uint32_t split = (uint32_t)(int32_t)floorf(acc);
            params[j].m_ppAnims = ppAnims;
            params[j].m_ctx = ctx;
            params[j].m_start = start;
            const uint32_t end = (j == 5) ? (uint32_t)count : split;
            params[j].m_end = end;
            if (end != start) {
                Unk_JobDesc* pJob = &pJobs[numJobs++];
                pJob->field_00 = PrepareFgJob;
                pJob->field_08 = (uint64_t)&params[j];
                for (int k = 0; k < 5; ++k)
                    pJob->field_10[k] = 0;
                pJob->field_38 = 0;
            }
            start = split;
        }
        Unk_SpawnerJobData data;
        data.field_00 = pJobs;
        data.field_08 = (int64_t)numJobs;
        data.m_jobsPerBatch = 6;
        sub_0c6af50(SpawnerJob, &data, 0, "", 0, "");
    } else {
        Unk_AnimSlotMask mask;
        Fgdm_BucketMask(&mask, pMgr, bucket);
        sub_09ffcc0(pMgr, &mask, sub_0ac2410, &ctx);
    }
}

// Caller: sub_00075e0.
// @func 0x00ac1f10
void Unk_FgDrawMgr::sub_0ac1f10(int32_t bucket)
{
    sub_0ac1580(bucket, 1);
}

// Job entry: prepare the anim data [m_start, m_end) of the list.
// @func 0x00ac1f20
void PrepareFgJob(uint64_t arg)
{
    Unk_FgPrepareJobParams* pParams = (Unk_FgPrepareJobParams*)arg;
    for (uint32_t i = pParams->m_start; i < pParams->m_end; ++i)
        PrepareInstanceForRendering(pParams->m_ppAnims[i], pParams->m_ctx.m_pInstances,
                                    pParams->m_ctx.m_arg, pParams->m_ctx.m_paused,
                                    pParams->m_ctx.m_force);
}

// List the anim data of a bucket (same mask as sub_0ac1580, slots below 0x300) into ppOut.
// @func 0x00ac1fa0
void sub_0ac1fa0(void* pAnimMgr, int32_t bucket, Unk_AnimData** ppOut)
{
    Unk_AnimMgr* pMgr = (Unk_AnimMgr*)pAnimMgr;
    Unk_AnimSlotMask mask;
    Fgdm_BucketMask(&mask, pMgr, bucket);

    uint32_t w = 0;
    uint64_t word;
    for (;;) {
        word = mask.m_words[w];
        if (word)
            break;
        if (++w >= 64)
            return;
    }
    uint64_t lowest = word & -word;
    uint64_t cur = ((uint64_t)w << 6 | 63) - _lzcnt_u64(lowest);
    if (cur > 0x2ff)
        return;
    uint64_t rest = word ^ lowest;
    uint64_t n = 0;
    for (;;) {
        if (!rest) {
            do {
                if (++w >= 64) {
                    ppOut[n] = &pMgr->m_pSlots[cur];
                    return;
                }
                rest = mask.m_words[w];
            } while (!rest);
        }
        lowest = rest & -rest;
        rest ^= lowest;
        const uint64_t next = ((uint64_t)w << 6 | 63) - _lzcnt_u64(lowest);
        ppOut[n++] = &pMgr->m_pSlots[cur];
        cur = next;
        if (cur >= 0x300)
            return;
    }
}

// sub_09ffcc0 callback of sub_0ac1580's inline pass.
// @func 0x00ac2410
void sub_0ac2410(Unk_AnimData* pAnim, void* pCtx)
{
    const Unk_FgPrepareCtx* pPrep = (const Unk_FgPrepareCtx*)pCtx;
    PrepareInstanceForRendering(pAnim, pPrep->m_pInstances, pPrep->m_arg, pPrep->m_paused,
                                pPrep->m_force);
}

// Prepare one anim data now (arg 1).  No callers.
// @func 0x00ac2450
void Unk_FgDrawMgr::sub_0ac2450(Unk_AnimData* pAnim)
{
    PrepareInstanceForRendering(pAnim, m_head.m_pInstances, 1, Fgdm_Paused(), m_1980);
}

// ---------------------------------------------------------------------------------------------
// Per-anim-data matrix and skinning setup (render-49: PrepareInstanceForRendering, sub_0ac3b80).
// ---------------------------------------------------------------------------------------------

// File-local view of Unk_AnimData +0x108..+0x127 (the header keeps these as the anonymous blocks
// m_f8 / m_118).  Roles INFERRED from the uses below.
struct Fgdm_AnimMatrices
{
    const void* m_108;   // +0x108 [V] joint matrices (0x30 bytes each), the current pose [I]
    const void* m_110;   // +0x110 [V] non-NULL: previous-frame data is kept [I]
    void*       m_118;   // +0x118 [V] joint matrices handed to the instances
    struct Block {       // 0x140 bytes [V 0xac259a]; INFERRED: two per-arg slots (callers pass 0 / 1)
        Unk_Mat44 m_00;      // +0x00 object matrix
        Unk_Mat44 m_40[2];   // +0x40 object x world-to-view of camera [arg]
        Unk_Mat44 m_c0[2];   // +0xc0 previous m_40[arg] x inverse of the new one
    }* m_120;            // +0x120 [V]
};

static inline Fgdm_AnimMatrices* Fgdm_Matrices(Unk_AnimData* pAnim)
{
    return (Fgdm_AnimMatrices*)((char*)pAnim + 0x108);
}

// Row-vector product a x b, each row ((x*b0 + y*b1) + z*b2) + w*b3 [V 0xac3c51..0xac3d6f].
static inline Unk_Mat44 Fgdm_Mul(const Unk_Mat44& a, const Unk_Mat44& b)
{
    Unk_Mat44 r;
    for (int i = 0; i < 4; ++i) {
        const __m128 v = a.row[i].m;
        __m128 s = _mm_add_ps(_mm_mul_ps(b.row[0].m, UnkV_Splat0(v)), _mm_mul_ps(UnkV_Splat1(v), b.row[1].m));
        s = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), b.row[2].m), s);
        r.row[i].m = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), b.row[3].m), s);
    }
    return r;
}

static inline Unk_Mat44 Fgdm_Identity()
{
    Unk_Mat44 m;
    m.row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    m.row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m.row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m.row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    return m;
}

// Joint count of the anim data's joint cache (u16 at +0x0c of m_28.m_00) [V 0xac3ee3, 0xac2528].
static inline uint32_t Fgdm_NumJoints(const Unk_AnimData* pAnim)
{
    return *(const uint16_t*)((const char*)pAnim->m_28.m_00 + 0xc);
}

// A 3x4 joint matrix (rows x, y, z; translation in w) as copied from m_108 [V 0xac2a76].
struct Fgdm_Bone
{
    Unk_Vec4 m_row[3];
};

// File-local view of the instance fields this TU reads (the instance is a byte array in
// unk/foreground.h; fg-instance.cpp has its own overlay).  Roles INFERRED.
struct Fgdm_InstView
{
    uint8_t   pad_000[0x199];
    uint8_t   m_199;             // +0x199 bit 0x20: driven by the anim data's matrices [V 0xac2501]
    uint8_t   pad_19a[2];
    uint32_t  m_19c;             // +0x19c [V] passed to sub_0afca80
    uint8_t   pad_1a0[0xe8];
    uint8_t*  m_288;             // +0x288 [V] u32 at +0x50: joint id count
    uint8_t   pad_290[0x140];
    uint32_t* m_3d0;             // +0x3d0 [V] joint ids (count from m_288)
    uint32_t* m_3d8;             // +0x3d8 [V] skeleton joint index per id, ~0 when absent
    uint32_t  m_3e0;             // +0x3e0 [V] entries of m_3d8
    uint32_t  m_3e4;             // +0x3e4 [V] skeleton +0x50 the map was built for
};
static_assert(offsetof(Fgdm_InstView, m_3e4) == 0x3e4, "Fgdm_InstView");

// File-local view of the sub_0afb770 block (Unk_FgInstanceParams, only +0xc0 declared).
struct Fgdm_InstParams
{
    uint8_t    pad_00[0x10];
    Unk_Mat44  m_10;             // +0x10 [V] object transform (Unk_AnimData::m_xform)
    Unk_Mat44  m_50;             // +0x50 [V] joint m_90's transform (valid when m_df)
    Unk_Vec4   m_90;             // +0x90 [V] bound min
    Unk_Vec4   m_a0;             // +0xa0 [V] bound max
    Unk_Vec4   m_b0;             // +0xb0 [V] bound sphere
    uint8_t    pad_c0[0xc];
    int32_t    m_cc;             // +0xcc [V] Unk_AnimData::m_90
    uint8_t    pad_d0[0xf];
    uint8_t    m_df;             // +0xdf [V]
    uint8_t    pad_e0[0x38];
    const void* m_118;           // +0x118 [V] joint matrices (Unk_AnimData +0x118) or NULL
    const void* m_120;           // +0x120 [V] Unk_AnimData +0x120 block +0xc0, or NULL
    uint8_t    pad_128[0x30];
    uint64_t   m_158;            // +0x158 [V] Unk_AnimData +0x130
    uint32_t   m_160;            // +0x160 [V] Unk_AnimData +0x138
};
static_assert(offsetof(Fgdm_InstParams, m_160) == 0x160, "Fgdm_InstParams");

static inline Fgdm_InstParams* Fgdm_Params(Unk_FgInstance* pInst)
{
    return (Fgdm_InstParams*)sub_0afb770(pInst);
}

// Float channel table at Unk_AnimData +0x88 (debug print only).  Roles INFERRED.
struct Fgdm_ChannelEntry         // 0x18 bytes
{
    const char* m_00;            // +0x00 name
    uint32_t    m_08;            // +0x08 kind: 0 "BlendShape", 1 "WrinkleMap"
    uint32_t    pad_0c;
    uint32_t    m_10;            // +0x10 channel index
    uint32_t    pad_14;
};
struct Fgdm_Channels
{
    uint32_t          m_00;      // +0x00 entry count
    uint32_t          pad_04;
    Fgdm_ChannelEntry* m_08;     // +0x08 entries
};

// (v.xyz, 0) (vpblendw with zero, mask 0x3f) [V 0xac2697].
static inline __m128 Fgdm_Vector3(__m128 v)
{
    return _mm_blend_ps(_mm_setzero_ps(), v, 7);
}

// pXforms->m_00 from the object transform: rows 0..2 with w 0, row 3 with w 1 [V 0xac268b].
static inline void Fgdm_SetObjectMatrix(Fgdm_AnimMatrices::Block* pXforms, const Unk_AnimData* pAnim)
{
    pXforms->m_00.row[0] = Unk_Vec4(Fgdm_Vector3(pAnim->m_xform.row[0].m));
    pXforms->m_00.row[1] = Unk_Vec4(Fgdm_Vector3(pAnim->m_xform.row[1].m));
    pXforms->m_00.row[2] = Unk_Vec4(Fgdm_Vector3(pAnim->m_xform.row[2].m));
    pXforms->m_00.row[3] = Unk_Vec4(_mm_blend_ps(pAnim->m_xform.row[3].m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8));
}

// Identity 3x4 joint matrix [V 0xac2a20 constants 0x116c9c8 / 0x116c9e0 / 0x116c9f0].
static inline void Fgdm_SetIdentityBone(Fgdm_Bone* pBone)
{
    pBone->m_row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    pBone->m_row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pBone->m_row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
}

// @func 0x00ac2490
// render-49.  Only when bit 2 of the anim data's state byte B[arg] is set.  When one of the driven
// instances has bit 0x20 at +0x199, the joint matrices and the 0x140-byte matrix block are
// re-allocated (context 0x31, never freed here): copied from the previous frame's when there is
// previous data, not forced and (paused or g_181a770 +0x6e8), else rebuilt from m_108 and m_xform
// (keeping the old per-camera matrices).  Then every driven instance gets its joint matrices
// (remapped through the instance's joint ids when it has them), transform, bounds, the transform
// of joint m_90, the float-channel weights and two values from +0x130 / +0x138.  With g_1524d10
// byte 0 set the float channels are printed.
void PrepareInstanceForRendering(Unk_AnimData* pAnim, Unk_FgInstance* pInstances, uint32_t arg,
                                 bool paused, bool force)
{
    if (!(pAnim->GetStateB(arg) & 4))
        return;

    const uint32_t numDriven = Fgdm_Driven(pAnim)->m_numDrivenInstances;
    const uint32_t* pDriven = Fgdm_Driven(pAnim)->m_pDrivenInstances;
    bool anyDriven = false;
    for (uint32_t i = 0; i < numDriven; ++i) {
        if (((const Fgdm_InstView*)&pInstances[pDriven[i]])->m_199 & 0x20) {
            anyDriven = true;
            break;
        }
    }

    Fgdm_AnimMatrices* pMats = Fgdm_Matrices(pAnim);
    if (anyDriven) {
        const size_t boneBytes = (size_t)Fgdm_NumJoints(pAnim) * 0x30;
        Unk_AllocContext ctx = { 0x31 };
        void* pBoneData = operator new[](boneBytes, &ctx, 16u);
        RECON_ASSERT(pBoneData, "pBoneData", FGDM_FILE, "PrepareInstanceForRendering", 0x122);
        Unk_AllocContext ctx2 = { 0x31 };
        Fgdm_AnimMatrices::Block* pXforms = (Fgdm_AnimMatrices::Block*)operator new(0x140, &ctx2, 16u);
        RECON_ASSERT(pXforms, "pXforms", FGDM_FILE, "PrepareInstanceForRendering", 0x124);

        if (pMats->m_110 != NULL && !force) {
            if ((g_181a770[0x6e8] || paused) && pMats->m_118 != NULL) {
                memcpy(pBoneData, pMats->m_118, boneBytes);
                memcpy((void*)pXforms, pMats->m_120, 0x140);
            } else {
                // Rebuilt, keeping the previous per-camera matrices.
                memcpy(pBoneData, pMats->m_108, boneBytes);
                Fgdm_SetObjectMatrix(pXforms, pAnim);
                if (pMats->m_120 != NULL) {
                    for (int i = 0; i < 2; ++i) {
                        pXforms->m_40[i] = pMats->m_120->m_40[i];
                        pXforms->m_c0[i] = pMats->m_120->m_c0[i];
                    }
                }
            }
        } else {
            // Original behaviour: m_40 / m_c0 of the new block are left uninitialised here
            // (sub_0ac3b80 writes them for the anim data it handles).
            memcpy(pBoneData, pMats->m_108, boneBytes);
            Fgdm_SetObjectMatrix(pXforms, pAnim);
        }
        pMats->m_118 = pBoneData;
        pMats->m_120 = pXforms;
        if (pAnim->m_128.m_p != NULL)
            pMats->m_118 = pAnim->m_128.m_p;
    }
    pAnim->m_flags &= (uint16_t)~0x1000;   // byte +0x01 &= 0xef [V 0xac288d]

    for (uint32_t i = 0; i < numDriven; ++i) {
        Unk_FgInstance* pInst = &pInstances[pDriven[i]];
        Fgdm_InstView* pView = (Fgdm_InstView*)pInst;
        if (!(pView->m_199 & 0x20)) {
            Fgdm_Params(pInst)->m_118 = NULL;
            sub_0afca80(pInst, pView->m_19c);
            Fgdm_Params(pInst)->m_120 = NULL;
        } else {
            const void* pBones = pMats->m_118;
            Fgdm_Params(pInst)->m_118 = pBones;
            const void* pPrevToCur = pMats->m_120->m_c0;
            sub_0afca80(pInst, pView->m_19c);
            Fgdm_Params(pInst)->m_120 = pPrevToCur;
        }

        if (pView->m_3d0 != NULL) {
            const uint32_t numIds = pView->m_288 ? *(const uint32_t*)(pView->m_288 + 0x50) : 0;
            const uint32_t numJoints = pAnim->m_pSkelInfo->m_numJoints;
            Unk_AllocContext ctx = { 0x31 };
            Fgdm_Bone* pBones = (Fgdm_Bone*)operator new[]((size_t)numIds * sizeof(Fgdm_Bone), &ctx, 16u);
            const uint32_t skelKey = *(const uint32_t*)((const char*)pAnim->m_pSkelInfo + 0x50);
            bool rebuild = false;
            if (pView->m_3e4 != skelKey) {
                pView->m_3e4 = skelKey;
                if (pView->m_3d8 == NULL) {
                    rebuild = true;
                } else if (pView->m_3e0 != numJoints) {
                    // Original: the map size is compared with the skeleton joint count but set to
                    // the id count below.
                    sub_0c7cfe0("", 0, "");
                    Unk_AllocContext ctxFree = { 8 };
                    sub_0c7e290(&ctxFree);
                    if (pView->m_3d8)
                        sub_0c81070(pView->m_3d8);
                    pView->m_3d8 = NULL;
                    rebuild = true;
                }
            }
            if (rebuild) {
                Unk_AllocContext ctxMap = { 8 };
                pView->m_3d8 = (uint32_t*)operator new[]((size_t)numIds * 4, &ctxMap, 16u);
                pView->m_3e0 = numIds;
                for (uint32_t j = 0; j < numIds; ++j) {
                    const uint32_t id = pView->m_3d0[j];
                    uint32_t k;
                    for (k = 0; k < numJoints; ++k) {
                        if (*(const uint32_t*)((const char*)pAnim->m_58 + (size_t)k * 0x10) == id)
                            break;
                    }
                    if (k < numJoints) {
                        pView->m_3d8[j] = k;
                        pBones[j] = ((const Fgdm_Bone*)pMats->m_108)[k];
                    } else {
                        pView->m_3d8[j] = ~0u;
                        Fgdm_SetIdentityBone(&pBones[j]);
                    }
                }
            } else {
                for (uint32_t j = 0; j < numIds; ++j) {
                    const uint32_t k = pView->m_3d8[j];
                    if (k < numJoints)
                        pBones[j] = ((const Fgdm_Bone*)pMats->m_108)[k];
                    else
                        Fgdm_SetIdentityBone(&pBones[j]);
                }
            }
            sub_0301260(pInst, pBones, numIds, 0);
        } else {
            sub_0301260(pInst, pMats->m_108, pAnim->m_pSkelInfo->m_numJoints, 0);
        }

        Fgdm_Params(pInst)->m_10 = pAnim->m_xform;
        const Unk_Vec4 sphere = pAnim->m_pBound->m_sphere;
        Fgdm_Params(pInst)->m_b0 = sphere;
        const Unk_AnimBoundInfo* pBound = pAnim->m_pBound;
        Fgdm_InstParams* pParams = Fgdm_Params(pInst);
        pParams->m_90 = pBound->m_min;
        pParams->m_a0 = pBound->m_max;
        const int32_t jointIndex = pAnim->m_90;
        Fgdm_Params(pInst)->m_cc = jointIndex;
        if (pAnim->m_90 != -1 && pAnim->m_90 < (int32_t)Fgdm_NumJoints(pAnim)) {
            Unk_Mat44 m = Fgdm_Identity();
            sub_09f6ee0(&pAnim->m_28, &m, pAnim->m_90);
            const __m128 r0 = Fgdm_Vector3(m.row[0].m);
            const __m128 r1 = Fgdm_Vector3(m.row[1].m);
            const __m128 r2 = Fgdm_Vector3(m.row[2].m);
            const __m128 r3 = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), m.row[3].m, 7);
            Fgdm_InstParams* p = Fgdm_Params(pInst);
            p->m_50.row[0] = Unk_Vec4(r0);
            p->m_50.row[1] = Unk_Vec4(r1);
            p->m_50.row[2] = Unk_Vec4(r2);
            p->m_50.row[3] = Unk_Vec4(r3);
            Fgdm_Params(pInst)->m_df = 1;
        } else {
            Fgdm_Params(pInst)->m_df = 0;
        }
        if (pAnim->m_88 != NULL)
            sub_0afbcb0(pInst, g_1524d10[1] == 0, pAnim->m_88, &pAnim->m_28);
        const uint64_t v130 = pAnim->m_128.m_08;
        const uint32_t v138 = pAnim->m_138;
        Fgdm_Params(pInst)->m_158 = v130;
        Fgdm_Params(pInst)->m_160 = v138;
    }

    if (g_1524d10[0]) {
        const uint32_t numChannels = *(const uint16_t*)((const char*)pAnim->m_28.m_00 + 0x10);
        const uint32_t numEntries = pAnim->m_88 ? ((const Fgdm_Channels*)pAnim->m_88)->m_00 : 0;
        for (uint32_t i = 0; i < numChannels; ++i) {
            const Fgdm_ChannelEntry* pEntry = NULL;
            if (numEntries != 0) {
                const Fgdm_ChannelEntry* p = ((const Fgdm_Channels*)pAnim->m_88)->m_08;
                for (uint32_t k = 0; k < numEntries; ++k, ++p) {
                    if (p->m_10 == i) {
                        pEntry = p;
                        break;
                    }
                }
            }
            const char* kind = "Unnamed Channel";
            if (pEntry != NULL) {
                if (pEntry->m_08 == 0)
                    kind = "BlendShape";
                else if (pEntry->m_08 == 1)
                    kind = "WrinkleMap";
            }
            sub_0c84610(2);
            const double value = sub_09f6b30(&pAnim->m_28, (int32_t)i);
            const char* name = pEntry ? pEntry->m_00 : "<>";
            sub_09f6ba0(&pAnim->m_28, (int32_t)i);   // result unused; the id argument is "" [V 0xac3023]
            sub_0c84640("Float Channel %2d: %.3f %s %s(id: %s)\n", i, value, kind, name, "");
        }
    }
}

// @func 0x00ac30d0
// UNRESOLVED: empty function (single ret), no callers; arguments unknown.
void sub_0ac30d0(void)
{
}

// For every queried anim slot: sub_09ff540(mgr, anim, true).  No callers; reads no argument.
// @func 0x00ac30e0
void sub_0ac30e0(void)
{
    Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    sub_09ffcc0(Fgdm_AnimMgr(), &mask, sub_0ac3490, NULL);
}

// @func 0x00ac3490
void sub_0ac3490(Unk_AnimData* pAnim, void* pData)
{
    (void)pData;
    sub_09ff540(Fgdm_AnimMgr(), pAnim, true);
}

// Call funcPtr for every instance in use (m_table without m_allocated) that was not freed in
// any of the last four frames.
// @func 0x00ac34b0
void Unk_FgDrawMgr::ForAllUsedInstances(Unk_FgInstanceFn funcPtr, void* pData)
{
    RECON_ASSERT(funcPtr, "funcPtr", FGDM_FILE, "ForAllUsedInstances", 0x282);
    uint64_t bits[0x80];
    memset(bits, 0, sizeof(bits));
    const uint64_t* pUsed = (const uint64_t*)m_head.m_table;
    for (uint64_t i = 0; i < 0x80; ++i)
        bits[i] = ~m_allocated[i] & pUsed[i];

    uint64_t i = Fgdm_FirstSet(bits);
    if (i >= m_maxInstances)
        return;
    Fgdm_Prefetch(&m_head.m_pInstances[(uint32_t)i]);
    while ((uint32_t)i < m_maxInstances) {
        const uint32_t cur = (uint32_t)i;
        i = Fgdm_NextSet(bits, cur);
        if (i < m_maxInstances) {
            Fgdm_Prefetch(&m_head.m_pInstances[i]);
            Fgdm_Prefetch((const char*)&m_head.m_pInstances[i] + 0x80);
        }
        const uint32_t w = cur >> 6;
        const uint64_t bit = 1ull << (cur & 63);
        if (!(bit & (m_freed[1][w] | m_freed[0][w] | m_freed[2][w] | m_freed[3][w])))
            funcPtr(&m_head.m_pInstances[cur], pData);
    }
}

// Second per-anim-data pass (sub_0ac3b80 over the queried slots).  m_force is set when the
// screen-0 camera manager has one of the flags at +0x112..+0x114, or by m_1980, which is
// cleared afterwards.  Caller: GameFramePreRenderUpdate.
// @func 0x00ac3710
void Unk_FgDrawMgr::sub_0ac3710(uint32_t arg)
{
    const uint8_t* pCam = (const uint8_t*)sub_0748060(0);
    const bool camForce = pCam[0x113] || pCam[0x114] || pCam[0x112];
    Unk_FgPrepareCtx ctx;
    ctx.m_pInstances = m_head.m_pInstances;
    ctx.m_arg = arg;
    ctx.m_paused = Fgdm_Paused();
    ctx.m_force = camForce ? true : m_1980;
    Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    sub_09ffcc0(Fgdm_AnimMgr(), &mask, sub_0ac3b80, &ctx);
    m_1980 = false;
}

// sub_09ffcc0 callback of sub_0ac3710 (render-49).  Only for anim data driving at least one
// instance with bit 0x20 of byte +0x199 set: updates the object x view matrix of camera
// pCtx->m_arg and the matrix from the new one back to the previous one (identity, with the joint
// data copied instead, when forced or when there is no previous-frame data).  Then, when the
// g_1524d10 byte +0x1b is set, sub_09f6ee0 is run for every joint with an identity matrix.
// @func 0x00ac3b80
void sub_0ac3b80(Unk_AnimData* pAnim, void* pCtx)
{
    const Unk_FgPrepareCtx* pPrep = (const Unk_FgPrepareCtx*)pCtx;
    const uint32_t arg = pPrep->m_arg;
    const Unk_FgInstance* pInstances = pPrep->m_pInstances;
    const bool force = pPrep->m_force;
    const uint32_t numDriven = Fgdm_Driven(pAnim)->m_numDrivenInstances;
    const uint32_t* pDriven = Fgdm_Driven(pAnim)->m_pDrivenInstances;
    const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(arg);

    bool found = false;
    for (uint32_t i = 0; i < numDriven; ++i) {
        if (pInstances[pDriven[i]].m_bytes[0x199] & 0x20) {
            found = true;
            break;
        }
    }
    if (!found)
        return;

    Fgdm_AnimMatrices* pMats = Fgdm_Matrices(pAnim);
    Fgdm_AnimMatrices::Block* pBlock = pMats->m_120;
    if (!force && pMats->m_110 != NULL) {
        const Unk_Mat44 prev = pBlock->m_40[arg];
        const Unk_Mat44 cur = Fgdm_Mul(pBlock->m_00, pCam->m_040);
        const Unk_Mat44 inv = sub_0cd0c90(cur);
        pBlock->m_c0[arg] = Fgdm_Mul(prev, inv);
        pBlock->m_40[arg] = cur;
    } else {
        memcpy(pMats->m_118, pMats->m_108, (size_t)Fgdm_NumJoints(pAnim) * 0x30);
        pBlock->m_c0[arg] = Fgdm_Identity();
        pBlock->m_40[arg] = Fgdm_Mul(pBlock->m_00, pCam->m_040);
    }

    if (g_1524d10[0x1b] && pMats->m_118 != NULL) {
        const uint32_t numJoints = Fgdm_NumJoints(pAnim);
        for (uint32_t i = 0; i < numJoints; ++i) {
            Unk_Mat44 m = Fgdm_Identity();
            sub_09f6ee0(&pAnim->m_28, &m, i);
        }
    }
}

Unk_FgDrawMgr g_17a8d00;

// Job-name registry node of PrepareFgJob (0x18 bytes of .bss).
Unk_JobNameRecord g_17aa700;

namespace {
struct Fgdm_RegisterJobName
{
    Fgdm_RegisterJobName() { sub_0002570(&g_17aa700, "PrepareFgJob", PrepareFgJob); }
};
}

// @func 0x00ac4110 sym=_GLOBAL__sub_I_fg_draw_mgr.cpp
// Static initializer (init_array slot 0x15553f8): constructs g_17a8d00 (destructor registered
// with __cxa_atexit), then registers PrepareFgJob's name.
static Fgdm_RegisterJobName s_registerPrepareFgJob;
