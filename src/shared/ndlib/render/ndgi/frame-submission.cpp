// shared/src/ndlib/render/ndgi/frame-submission.cpp (TU 1315, 0xb49c70..0xb4a91d, 7 functions).
// Reconstruction by render-1.  Path from the assert file string (unique-cpp-path-string).
//
// The "Frame Submission" [string] thread.  Render code queues Unk_FrameSubmitRequest records
// with sub_0b49e50 (a 4-slot array under a mutex and condition variable); the thread pops
// them in order and, per request:
//   * waits until frame (m_frameNumber - 3) is released (sub_09b2060), sleeping 1 ms;
//   * m_flip:  one sceGnmSubmitAndFlipCommandBuffers, assert 'status == SCE_GNM_OK', then
//              the submit-done keep-alive hook and a timestamp in the frame record;
//   * m_batch: consecutive entries for the same target are gathered into arrays and sent
//              in one call: sceGnmSubmitCommandBuffers for the graphics ring, the local ring
//              writer sub_0b4a780 (or the SDK queue submit 0xdd0420 for the last group) for
//              a queue;
//   * else:    one submit per entry; with the debug flag g_181a770[+0x34] set, spin until the
//              entry's label reaches the frame number and report a context that takes more
//              than 2 seconds ("Context '%s' did not complete in %.2f sec.").
//
// Names with image evidence: PerformSubmissionThread (function-name string), status ==
// SCE_GNM_OK (assert text), the thread name.  Everything else is a placeholder; types are in
// unk/render.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // InitializeThreadAllocStack, sub_0c84610, sub_0c84a70, g_153d958
#include "unk/msg.h"       // ScopedTempAllocator
#include "unk/level.h"     // g_181a770
#include "unk/ndlib-util.h"   // sub_0c810b0
#include "unk/render.h"
#include "../../../corelib/system/platform/thread-ps4.h"
#include "../../../corelib/system/platform/condition-variable-ps4.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/frame-submission.cpp";

// Request queue (.bss).  Only this TU touches these (xrefs), but every access is lea-form,
// which reproduces only with extern declarations (src/AGENTS.md); not defined here.
extern Unk_FrameSubmitRequest* g_1a39250[4];   // 0x1a39250 pending requests, FIFO
extern int64_t                 g_1a39270;      // 0x1a39270 number of pending requests
extern Unk_Thread              g_1a39280;      // 0x1a39280 the submission thread
extern Unk_Mutex               g_1a39290;      // 0x1a39290
extern Unk_ConditionVariable   g_1a392b0;      // 0x1a392b0 signalled on push

// Overflow-checked array size (mul; cmovo -1), as a new-expression would compute it.
// INFERRED: the original is likely an aligned array new through 0xc810b0.
static inline size_t Unk_ArrayBytes(uint64_t count, size_t elemSize)
{
    size_t bytes;
    if (__builtin_mul_overflow(count, elemSize, &bytes))
        bytes = (size_t)-1;
    return bytes;
}

static inline uint64_t Unk_Rdtsc()
{
    return __builtin_ia32_rdtsc();
}

// @func 0x00b49c70 sym=_ZL11sub_0b49c70PcmPKcz
// @func 0x00b49d30 sym=_ZL11sub_0b49d30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b49c70, sub_0b49d30)

// @func 0x00b49e50
// Queue a request and wake the thread.  No capacity check: a fifth pending request
// overruns the 4-slot array (original behaviour).
void sub_0b49e50(Unk_FrameSubmitRequest* pRequest)
{
    Lock(&g_1a39290, 0xffffffff);
    g_1a39250[g_1a39270++] = pRequest;
    Signal(&g_1a392b0, &g_1a39290);
    Unlock(&g_1a39290);
}

static void* PerformSubmissionThread(void* arg);

// @func 0x00b49eb0
void sub_0b49eb0()
{
    Unk_MutexDesc mutexDesc;
    mutexDesc.field_00 = 0;
    sub_0c81730(&mutexDesc, NULL);
    CreateMutex(&mutexDesc, &g_1a39290);

    Unk_CondVarDesc cvDesc;
    sub_0c81bc0(&cvDesc, NULL);
    CreateConditionVariable(&cvDesc, &g_1a392b0);

    Unk_ThreadAttr attr;
    attr.field_00 = 0x10000;
    attr.field_08 = 699;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 1;
    strcpy(attr.field_14, "Frame Submission");
    g_1a39280 = CreateThread(&attr, PerformSubmissionThread, NULL);
}

// @func 0x00b4a780
// Write `count` indirect-buffer calls into a queue's ring and kick the GPU.  Before wrapping
// (fewer than 4 dwords left) it waits for the read offset to come back to or below the write
// offset, pads to the end and restarts at the base; before each write it waits while the ring
// is full (read offset == write offset + 1).  While waiting it rings the doorbell for any
// offset not yet kicked.
static bool sub_0b4a780(Unk_GpuRing* pRing, uint32_t vqueueId, const volatile uint32_t* pReadOffset,
                        uint32_t count, void** ppAddrs, uint32_t* pSizes)
{
    // Original quirk: the "last kicked" offset starts as (write - end), not (write - base),
    // so the first comparison always differs.
    uint32_t kicked = (uint32_t)(pRing->m_pCur - pRing->m_pEnd);
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t remaining = (uint32_t)(pRing->m_pEnd - pRing->m_pCur);
        if (remaining <= 3) {
            for (;;) {
                ptrdiff_t cur = pRing->m_pCur - pRing->m_pBase;
                if (!(*pReadOffset > cur))
                    break;
                if (kicked != cur) {
                    sub_0e08f50(vqueueId, (uint32_t)cur);
                    kicked = (uint32_t)cur;
                }
            }
            sub_0e0ce20(pRing, remaining);
            pRing->m_pCur = pRing->m_pBase;
            pRing->m_pEnd = pRing->m_pBase + pRing->m_sizeInDwords;
        }

        uint32_t next = (uint32_t)(pRing->m_pCur - pRing->m_pBase) + 1;
        if (next >= pRing->m_pEnd - pRing->m_pBase)
            next = 0;
        while (*pReadOffset == next) {
            ptrdiff_t cur = pRing->m_pCur - pRing->m_pBase;
            if (kicked != cur) {
                sub_0e08f50(vqueueId, (uint32_t)cur);
                kicked = (uint32_t)cur;
            }
        }

        sub_0e0cab0(pRing, ppAddrs[i], pSizes[i] / 4);
        if (pRing->m_pCur == pRing->m_pEnd) {
            pRing->m_pCur = pRing->m_pBase;
            pRing->m_pEnd = pRing->m_pBase + pRing->m_sizeInDwords;
        }
    }

    ptrdiff_t cur = pRing->m_pCur - pRing->m_pBase;
    if (kicked != cur)
        sub_0e08f50(vqueueId, (uint32_t)cur);
    return true;
}

// @func 0x00b49f60
// Name: PerformSubmissionThread [string-evidence: function-name string at 0xb4a1fa].
// Thread entry; never returns.
static void* PerformSubmissionThread(void* /*arg*/)
{
    InitializeThreadAllocStack();
    for (;;) {
        Lock(&g_1a39290, 0xffffffff);
        Unk_FrameSubmitRequest* pRequest;
        for (;;) {
            if (g_1a39270 > 0) {
                pRequest = g_1a39250[0];
                --g_1a39270;
                for (int64_t i = 0; i < g_1a39270; ++i)
                    g_1a39250[i] = g_1a39250[i + 1];
                if (pRequest)
                    break;
            }
            Wait(&g_1a392b0, &g_1a39290, 0xffffffff);
        }
        Unlock(&g_1a39290);

        const int64_t frameNumber = pRequest->m_pFrame->m_frameNumber;
        if (frameNumber >= 3) {
            while (!sub_09b2060(frameNumber - 3))
                sub_0c823f0(1);
        }

        if (pRequest->m_flip) {
            int status = sub_0e08e50(1, &pRequest->m_dcbAddr, &pRequest->m_dcbSize,
                                     &pRequest->m_ccbAddr, &pRequest->m_ccbSize,
                                     pRequest->m_videoOutHandle, pRequest->m_displayBufferIndex,
                                     pRequest->m_flipMode, pRequest->m_flipArg);
            RECON_ASSERT(status == 0, "status == SCE_GNM_OK", s_file, "PerformSubmissionThread", 0x21e);
            sub_0abb870();
            pRequest->m_pFrame->m_flipTsc = Unk_Rdtsc();
            continue;
        }

        const int64_t numEntries = pRequest->m_numEntries;
        Unk_FrameSubmitEntry* const pEntries = pRequest->m_pEntries;

        if (!pRequest->m_batch) {
            Unk_FrameSubmitFrame* const pFrame = pRequest->m_pFrame;
            for (int64_t i = 0; i < numEntries; ++i) {
                Unk_FrameSubmitEntry& entry = pEntries[i];
                entry.m_submitTsc = Unk_Rdtsc();
                int status;
                if (entry.m_pQueue) {
                    void* addr = entry.m_dcbAddr;
                    uint32_t size = entry.m_dcbSize;
                    status = sub_0dd0420(entry.m_pQueue, 1, &addr, &size);
                } else {
                    status = sub_0e08e30(1, &entry.m_dcbAddr, &entry.m_dcbSize, &entry.m_ccbAddr,
                                         &entry.m_ccbSize);
                }
                if (status != 0)
                    sub_0b4f020(entry.m_dcbAddr, entry.m_dcbSize);

                if (g_181a770[0x34]) {
                    const int64_t expected = pFrame->m_frameNumber;
                    uint64_t start = Unk_Rdtsc();
                    while (*entry.m_pLabel != (uint64_t)expected) {
                        const bool busy = sub_09b33b0();
                        const uint64_t now = Unk_Rdtsc();
                        if (busy) {
                            start = now;   // time spent in sub_09b33b0's wait does not count
                            continue;
                        }
                        const uint64_t elapsed = now - start;
                        const uint64_t freq = g_153d958;
                        const uint64_t secs = elapsed / freq;
                        const float seconds = (float)secs + (float)(elapsed - secs * freq) / (float)freq;
                        if (seconds > 2.0f) {
                            sub_0c84610(6);
                            sub_0c84a70("Context '%s' did not complete in %.2f sec.\n", entry.m_pName, 2.0);
                            sub_0b4f020(entry.m_dcbAddr, entry.m_dcbSize);
                            RECON_TRAP();
                            break;
                        }
                        __builtin_ia32_pause();
                    }
                }
            }
            continue;
        }

        ScopedTempAllocator tempAlloc("", 0, "");
        void**       ppDcbAddrs = (void**)sub_0c810b0(Unk_ArrayBytes(numEntries, 8), 16);
        void**       ppCcbAddrs = (void**)sub_0c810b0(Unk_ArrayBytes(numEntries, 8), 16);
        uint32_t*    pDcbSizes  = (uint32_t*)sub_0c810b0(Unk_ArrayBytes(numEntries, 4), 16);
        uint32_t*    pCcbSizes  = (uint32_t*)sub_0c810b0(Unk_ArrayBytes(numEntries, 4), 16);
        // Filled but never read in this function (original behaviour).
        const char** ppNames    = (const char**)sub_0c810b0(Unk_ArrayBytes(numEntries, 8), 4);

        int pending = 0;
        bool toQueue = false;
        Unk_GpuQueue* pTarget = NULL;
        for (int64_t i = 0; i < numEntries; ++i) {
            Unk_FrameSubmitEntry& entry = pEntries[i];
            entry.m_submitTsc = Unk_Rdtsc();
            Unk_GpuQueue* const pQueue = entry.m_pQueue;
            if (!toQueue) {
                if (pQueue) {
                    if (pending > 0) {
                        sub_0e08e30(pending, ppDcbAddrs, pDcbSizes, ppCcbAddrs, pCcbSizes);
                        pending = 0;
                    }
                    toQueue = true;
                    pTarget = pQueue;
                }
            } else if (!pQueue) {
                if (pending > 0) {
                    sub_0b4a780(&pTarget->m_ring, pTarget->m_vqueueId, pTarget->m_pReadOffset, pending,
                                ppDcbAddrs, pDcbSizes);
                    pending = 0;
                }
                toQueue = false;
                pTarget = NULL;
            } else if (pQueue != pTarget) {
                if (pending > 0) {
                    sub_0b4a780(&pTarget->m_ring, pTarget->m_vqueueId, pTarget->m_pReadOffset, pending,
                                ppDcbAddrs, pDcbSizes);
                    pending = 0;
                }
                pTarget = pQueue;
            }
            ppDcbAddrs[pending] = entry.m_dcbAddr;
            pDcbSizes[pending]  = entry.m_dcbSize;
            ppCcbAddrs[pending] = entry.m_ccbAddr;
            pCcbSizes[pending]  = entry.m_ccbSize;
            ppNames[pending]    = entry.m_pName;
            ++pending;
        }
        if (pending > 0) {
            // The last group for a queue goes through the SDK submit (0xdd0420), the earlier
            // ones through sub_0b4a780 (original behaviour).
            if (!toQueue)
                sub_0e08e30(pending, ppDcbAddrs, pDcbSizes, ppCcbAddrs, pCcbSizes);
            else
                sub_0dd0420(pTarget, pending, ppDcbAddrs, pDcbSizes);
        }
    }
    return NULL;
}

// @func 0x00b4a740
// The thread loops forever and nothing here tells it to stop, so Join waits for it to be
// killed elsewhere (original behaviour; UNRESOLVED whether this is ever called).
void sub_0b4a740()
{
    Join(&g_1a39280);
    sub_0c82720(&g_1a39280);
    DestroyConditionVariable(&g_1a392b0);
    DestroyMutex(&g_1a39290);
}
