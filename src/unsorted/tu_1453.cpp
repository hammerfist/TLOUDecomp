// Reconstruction of TU 1453 (0xc48840..0xc4937a, 10 functions): the particle Sort job (a
// byte-wise radix sort of the 32-byte draw items of one view).
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string; its only string is the job name
// 'SortJobEntryPoint' [string-evidence 0x1193cb9, registered by the static initialiser].  It
// sits between ndlib/render/particle/ngen/particle-copy-for-render.cpp (TU 1452) and
// particle-cull.cpp (TU 1454); db/curated/tu_modules.csv gives ndlib/render/particle/ngen
// (neighbour interpolation).  The file name stays tu_1453.cpp (src/unsorted/AGENTS.md).
//
// The job (built per view by SetupJob::Run4) holds GlobalParams and the view's sort input.
// With GlobalParams +0x320 set the items are sorted in descending order of 12 of their key
// bytes (least significant pass first: 4, 5, 6, 7, 13, 9, 8, 0, 1, 2, 3, 12) by a counting
// sort per byte; bytes 10 and 11 are counted but never sorted [V 0xc48c60..0xc48f3c].  Then
// the items are counted by key byte 12 and the exclusive suffix sums written (sub_0c48f70).
// Field roles are INFERRED from the arithmetic; layouts are by offset [V].
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/job.h"            // Unk_JobNameRecord, sub_0002570
#include "unk/startup.h"        // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h" // sub_0c811e0, operator new[]
#include "unk/memory.h"         // Unk_SpinLockAcquire / Release
#include "unk/particle-ngen.h"  // Unk_SortJob, GlobalParams, Unk_ParticleJobStats, Unk_TicksToSeconds

// @func 0x00c48840 sym=_ZL11sub_0c48840PcmPKcz
// @func 0x00c48900 sym=_ZL11sub_0c48900PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c48840, sub_0c48900)

// A draw item (0x20 bytes [V shl 5]); bytes 0..13 are the sort key.
struct Unk_T1453Item
{
    uint8_t m_key[0x20];
};

// The buffer description the sort input points to at +0x08 [V 0xc48a57..0xc48a62].
struct Unk_T1453Buffer
{
    Unk_T1453Item* m_pItems;   // +0x00
    uint64_t       pad_08;
    uint64_t       m_size;     // +0x10 bytes
};

// The per-view sort input [V]: the buffer, and two 22-entry counter tables filled by
// sub_0c48f70.
struct Unk_T1453Input
{
    uint64_t         pad_00;
    Unk_T1453Buffer* m_pBuffer;      // +0x08
    uint32_t*        m_pOffsets;     // +0x10 22 exclusive suffix sums
    uint32_t*        m_pCounts;      // +0x18 22 counts by key byte 12
};

// View of Unk_SortJob's 0x38 bytes [V]; only this TU lays them out.
struct Unk_T1453Job
{
    GlobalParams*   m_gparams;    // +0x00
    Unk_T1453Input* m_pInput;     // +0x08
    Unk_T1453Item*  m_pItems;     // +0x10 input items
    Unk_T1453Item*  m_pSorted;    // +0x18 the temporary array, then the result
    uint64_t        m_count;      // +0x20
    uint64_t        m_startTicks; // +0x28
    uint32_t*       m_pHist;      // +0x30 257 rows of 14 counters (0x3838 bytes)
};

static inline bool T1453_SortEnabled(const GlobalParams* p)
{
    return *(const uint32_t*)((const uint8_t*)p + 0x320) != 0;
}

// @func 0x00c48a20 sym=_ZN11Unk_SortJobC2EP12GlobalParamsPv
Unk_SortJob::Unk_SortJob(GlobalParams* pGParams, void* pParams)
{
    Unk_T1453Job* j = (Unk_T1453Job*)m_data;
    j->m_gparams = pGParams;
    j->m_pInput = (Unk_T1453Input*)pParams;
    j->m_pSorted = NULL;
}

// @func 0x00c48a30
// Start of a run: the start time, the items and their count, a cleared histogram (allocator
// context 0x32) and, when sorting is on, the temporary array.  No caller (inlined in the entry
// point).
void sub_0c48a30(Unk_T1453Job* j)
{
    j->m_startTicks = __rdtsc();
    const Unk_T1453Buffer* pBuf = j->m_pInput->m_pBuffer;
    j->m_pItems = pBuf->m_pItems;
    j->m_count = pBuf->m_size >> 5;
    Unk_AllocContext context = { 0x32 };
    j->m_pHist = (uint32_t*)sub_0c811e0(0x3838, &context);
    memset(j->m_pHist, 0, 0x3838);
    if (T1453_SortEnabled(j->m_gparams))
        j->m_pSorted = new Unk_T1453Item[j->m_count];
}

// One counting-sort pass on key byte k, from pSrc to pDst; the positions come from row
// (byte + 1) of the histogram and are post-incremented.
static inline void T1453_Pass(uint32_t* pHist, const Unk_T1453Item* pSrc, Unk_T1453Item* pDst,
                              uint64_t count, uint32_t k)
{
    for (uint64_t i = 0; i < count; ++i)
    {
        const uint32_t pos = pHist[(pSrc[i].m_key[k] + 1) * 14 + k]++;
        pDst[pos] = pSrc[i];
    }
}

// @func 0x00c48f60
// Empty [V]; no caller.  Arguments UNRESOLVED.
void sub_0c48f60(void)
{
}

// @func 0x00c48f70
// Counts the result items by key byte 12 into the input's counts (22 entries, cleared with the
// offsets first) and writes offsets[i] = sum of counts[i + 1 ..] [V].  Tail of sub_0c48ac0.
void sub_0c48f70(Unk_T1453Job* j)
{
    memset(j->m_pInput->m_pOffsets, 0, 0x58);
    memset(j->m_pInput->m_pCounts, 0, 0x58);
    const uint64_t count = j->m_count;
    if (count != 0)
    {
        const Unk_T1453Item* pItems = j->m_pSorted;
        uint32_t* pCounts = j->m_pInput->m_pCounts;
        uint64_t i = 0;
        uint32_t next = 1;
        do
        {
            pCounts[pItems[i].m_key[0xc]]++;
            i = next++;
        } while (i < count);
    }
    j->m_pInput->m_pOffsets[21] = 0;
    uint32_t* pOffsets = j->m_pInput->m_pOffsets;
    const uint32_t* pCounts = j->m_pInput->m_pCounts;
    uint32_t sum = pCounts[21] + pOffsets[21];
    for (int i = 20; i > 0; --i)
    {
        pOffsets[i] = sum;
        sum += pCounts[i];
    }
    pOffsets[0] = sum;
}

// @func 0x00c48ac0
// The sort.  Without GlobalParams +0x320 the result is the input itself.
void sub_0c48ac0(Unk_T1453Job* j)
{
    if (!T1453_SortEnabled(j->m_gparams))
    {
        j->m_pSorted = j->m_pItems;
        sub_0c48f70(j);
        return;
    }
    uint32_t* pHist = j->m_pHist;
    // Count every key byte 0..13 (the loop counter is 32-bit [V test ecx]).
    for (uint32_t n = (uint32_t)j->m_count, i = 0; n != 0; --n, ++i)
        for (uint32_t k = 0; k < 14; ++k)
            pHist[j->m_pItems[i].m_key[k] * 14 + k]++;
    // Row 256 is zero; every row becomes the sum of itself and the rows above it.
    memset(pHist + 256 * 14, 0, 14 * 4);
    uint32_t acc[14] = { 0 };
    for (int r = 255; r >= 0; --r)
        for (uint32_t k = 0; k < 14; ++k)
            pHist[r * 14 + k] = acc[k] += pHist[r * 14 + k];

    const uint64_t count = j->m_count;
    Unk_T1453Item* a = j->m_pItems;
    if (count != 0)
    {
        Unk_T1453Item* b = j->m_pSorted;
        T1453_Pass(pHist, a, b, count, 4);
        T1453_Pass(pHist, b, a, count, 5);
        T1453_Pass(pHist, a, b, count, 6);
        T1453_Pass(pHist, b, a, count, 7);
        T1453_Pass(pHist, a, b, count, 0xd);
        T1453_Pass(pHist, b, a, count, 9);
        T1453_Pass(pHist, a, b, count, 8);
        T1453_Pass(pHist, b, a, count, 0);
        T1453_Pass(pHist, a, b, count, 1);
        T1453_Pass(pHist, b, a, count, 2);
        T1453_Pass(pHist, a, b, count, 3);
        T1453_Pass(pHist, b, a, count, 0xc);
    }
    j->m_pSorted = a;
    sub_0c48f70(j);
}

// Run statistics: count +0x5c and add the run time in microseconds to +0x88 (+0x5c is padding
// in the shared Unk_ParticleJobStats, so both are written by offset) [V 0xc49151, 0xc49168].
static inline void T1453_Stats(Unk_T1453Job* j)
{
    const float seconds = Unk_TicksToSeconds((uint32_t)(__rdtsc() - j->m_startTicks));
    Unk_ParticleJobStats* pStats = j->m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    uint8_t* s = (uint8_t*)pStats;
    (*(uint32_t*)(s + 0x5c))++;
    *(float*)(s + 0x88) = seconds * 1000000.0f + *(float*)(s + 0x88);
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c49080
// The run statistics as a function; no caller (inlined in the entry point).
void sub_0c49080(Unk_T1453Job* j)
{
    T1453_Stats(j);
}

// @func 0x00c49190
// Job entry point: the argument is the Unk_SortJob.
void SortJobEntryPoint(uint64_t arg)
{
    Unk_T1453Job* j = (Unk_T1453Job*)((Unk_SortJob*)arg)->m_data;
    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    sub_0c48a30(j);
    sub_0c48ac0(j);
    T1453_Stats(j);
    PopAllocator();
}

// Job-name record of the entry point [V 0x1aa0740].
Unk_JobNameRecord g_1aa0740;

// @func 0x00c49360 sym=_GLOBAL__sub_I_tu_1453.cpp
// Static initialiser (init_array entry 0x1555638): registers the entry point by name.
static struct Unk_T1453Init
{
    Unk_T1453Init() { sub_0002570(&g_1aa0740, "SortJobEntryPoint", SortJobEntryPoint); }
} s_init1453;
