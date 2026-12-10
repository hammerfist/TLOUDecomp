// shared/src/ndlib/render/ndgi/frame-submission.cpp (TU 1315, 0xb49c70..0xb4a91d, 7 functions).
// Reconstruction by o55-rnd-5.  Path from the assert file string (0xb4a1f3).
//
// The GPU submission thread ("Frame Submission" [string]): render code queues requests
// (sub_0b49e50, a four-slot FIFO under a mutex and a condition variable); the thread pops
// them, waits for the frame three behind, and submits either a flip (Gnm submit-and-flip) or
// a list of command buffers, one at a time with an optional completion wait (with a 2 s
// timeout message), or batched by queue.
//
// Names with image evidence: PerformSubmissionThread (function string of the assert at
// 0xb4a1fa), 'status == SCE_GNM_OK' (assert text).  Everything else is a placeholder.
// Gnm calls go through the driver thunks and Gnmx library code declared in unk/sce-gnm.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"         // InitializeThreadAllocStack, sub_0c84610, sub_0c84a70, g_153d958
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/corelib-memory.h"  // operator new[](size_t, uint32_t)
#include "unk/level.h"           // g_181a770
#include "unk/render.h"          // Unk_SubmitRequest, Unk_SubmitEntry, Unk_FrameParams
#include "unk/sce-gnm.h"
#include "../../../corelib/system/platform/thread-ps4.h"
#include "../../../corelib/system/platform/condition-variable-ps4.h"

#define FRAME_SUBMISSION_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/frame-submission.cpp"

// Globals of this TU (bss).  Accessed through their address (`lea` then load), hence not static.
Unk_SubmitRequest*    g_1a39250[4];   // 0x1a39250 request FIFO [V]
int64_t               g_1a39270;      // 0x1a39270 number of queued requests [V]
Unk_Thread            g_1a39280;      // 0x1a39280 submission thread [V]
Unk_Mutex             g_1a39290;      // 0x1a39290 FIFO mutex [V]
Unk_ConditionVariable g_1a392b0;      // 0x1a392b0 FIFO condition [V]

bool sub_0b4a780(Unk_GnmRing* pRing, uint32_t vqueueId, uint32_t* pReadOffset,
                 uint32_t count, void* const* ppAddrs, const uint32_t* pSizes);

// @func 0x00b49c70 sym=_ZL11sub_0b49c70PcmPKcz
// @func 0x00b49d30 sym=_ZL11sub_0b49d30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b49c70, sub_0b49d30)

// @func 0x00b49e50
// Queue a request for the submission thread and wake it.  No bound check (original).
void sub_0b49e50(Unk_SubmitRequest* pRequest)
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
    strcpy(attr.field_14, "Frame Submission");   // inlined in the original; -ffreestanding keeps the call here
    g_1a39280 = CreateThread(&attr, PerformSubmissionThread, NULL);
}

// Take the oldest request, NULL when none is queued (inlined twice, INFERRED as a helper).
static inline Unk_SubmitRequest* Unk_PopRequest()
{
    if (g_1a39270 <= 0)
        return NULL;
    Unk_SubmitRequest* const pRequest = g_1a39250[0];
    --g_1a39270;
    for (int64_t i = 0; i < g_1a39270; ++i)
        g_1a39250[i] = g_1a39250[i + 1];
    return pRequest;
}

// Seconds in a TSC interval.
static inline float Unk_TscToSeconds(uint64_t elapsed)
{
    const uint64_t freq = g_153d958;
    const uint64_t secs = elapsed / freq;
    return (float)secs + (float)(elapsed - secs * freq) / (float)freq;
}

// @func 0x00b49f60
static void* PerformSubmissionThread(void* /*arg*/)
{
    InitializeThreadAllocStack();
    for (;;) {
        Lock(&g_1a39290, 0xffffffff);
        Unk_SubmitRequest* pRequest = Unk_PopRequest();
        while (!pRequest) {
            Wait(&g_1a392b0, &g_1a39290, 0xffffffff);
            pRequest = Unk_PopRequest();
        }
        Unlock(&g_1a39290);

        // Keep at most three frames in flight.
        const int64_t frame = pRequest->m_08->m_000;
        if (frame >= 3) {
            while (!sub_09b2060(frame - 3))
                sub_0c823f0(1);
        }

        if (pRequest->m_00) {
            int32_t status = sub_0e08e50(1, &pRequest->m_28, &pRequest->m_38, &pRequest->m_30,
                                         &pRequest->m_3c, pRequest->m_48, pRequest->m_50,
                                         pRequest->m_40, pRequest->m_58);
            RECON_ASSERT(status == 0, "status == SCE_GNM_OK", FRAME_SUBMISSION_FILE,
                         "PerformSubmissionThread", 0x21e);
            sub_0abb870();
            pRequest->m_08->m_9d0 = __builtin_ia32_rdtsc();
            continue;
        }

        const int64_t count = pRequest->m_10;
        Unk_SubmitEntry* const pEntries = pRequest->m_18;
        if (!pRequest->m_01) {
            // One submit per entry.
            Unk_FrameParams* const pFrame = pRequest->m_08;
            for (int64_t i = 0; i < count; ++i) {
                Unk_SubmitEntry* const pEntry = &pEntries[i];
                pEntry->m_28 = __builtin_ia32_rdtsc();
                int32_t status;
                if (pEntry->m_00) {
                    void* addr = pEntry->m_08;
                    uint32_t size = pEntry->m_18;
                    status = sub_0dd0420(pEntry->m_00, 1, &addr, &size);
                } else {
                    status = sub_0e08e30(1, &pEntry->m_08, &pEntry->m_18, &pEntry->m_10, &pEntry->m_1c);
                }
                if (status != 0)
                    sub_0b4f020(pEntry->m_08, pEntry->m_18);

                if (g_181a770[0x34]) {
                    // Wait for the entry's label to reach this frame.
                    const int64_t frameNumber = pFrame->m_000;
                    uint64_t start = __builtin_ia32_rdtsc();
                    while (*pEntry->m_20 != frameNumber) {
                        const bool waited = sub_09b33b0();
                        const uint64_t now = __builtin_ia32_rdtsc();
                        if (waited) {
                            start = now;
                            continue;
                        }
                        if (Unk_TscToSeconds(now - start) > 2.0f) {
                            sub_0c84610(6);
                            sub_0c84a70("Context '%s' did not complete in %.2f sec.\n", pEntry->m_30, 2.0);
                            sub_0b4f020(pEntry->m_08, pEntry->m_18);
                            RECON_TRAP();
                            break;
                        }
                        _mm_pause();
                    }
                }
            }
            continue;
        }

        // Batched: consecutive entries of one queue (or of no queue) go in one submit.
        ScopedTempAllocator alloc("", 0, "");
        void** const ppDcbAddrs = new (16) void*[count];
        void** const ppCcbAddrs = new (16) void*[count];
        uint32_t* const pDcbSizes = new (16) uint32_t[count];
        uint32_t* const pCcbSizes = new (16) uint32_t[count];
        const char** const ppNames = new (4) const char*[count];
        if (count > 0) {
            int n = 0;
            bool onQueue = false;
            Unk_GnmQueue* pQueue = NULL;
            for (int64_t i = 0; i < count; ++i) {
                Unk_SubmitEntry* const pEntry = &pEntries[i];
                pEntry->m_28 = __builtin_ia32_rdtsc();
                Unk_GnmQueue* const pEntryQueue = pEntry->m_00;
                if (!onQueue) {
                    if (pEntryQueue) {
                        // Graphics run ends: submit it.
                        if (n > 0) {
                            sub_0e08e30(n, ppDcbAddrs, pDcbSizes, ppCcbAddrs, pCcbSizes);
                            n = 0;
                        }
                        onQueue = true;
                        pQueue = pEntryQueue;
                    }
                } else if (!pEntryQueue) {
                    // Queue run ends, graphics run starts.
                    if (n > 0) {
                        sub_0b4a780(&pQueue->m_18, pQueue->m_08, pQueue->m_10, n, ppDcbAddrs, pDcbSizes);
                        n = 0;
                    }
                    onQueue = false;
                    pQueue = NULL;
                } else if (pEntryQueue != pQueue) {
                    // Another queue.
                    if (n > 0) {
                        sub_0b4a780(&pQueue->m_18, pQueue->m_08, pQueue->m_10, n, ppDcbAddrs, pDcbSizes);
                        n = 0;
                    }
                    pQueue = pEntryQueue;
                }
                ppDcbAddrs[n] = pEntry->m_08;
                pDcbSizes[n] = pEntry->m_18;
                ppCcbAddrs[n] = pEntry->m_10;
                pCcbSizes[n] = pEntry->m_1c;
                ppNames[n] = pEntry->m_30;
                ++n;
            }
            if (n > 0) {
                if (onQueue)
                    sub_0dd0420(pQueue, n, ppDcbAddrs, pDcbSizes);
                else
                    sub_0e08e30(n, ppDcbAddrs, pDcbSizes, ppCcbAddrs, pCcbSizes);
            }
        }
    }
    return NULL;
}

// @func 0x00b4a740
void sub_0b4a740()
{
    Join(&g_1a39280);
    sub_0c82720(&g_1a39280);
    DestroyConditionVariable(&g_1a392b0);
    DestroyMutex(&g_1a39290);
}

// @func 0x00b4a780
// Put `count` command buffers on a queue ring as indirect-buffer packets, padding to the end
// and wrapping when fewer than four dwords are left, and ring the doorbell whenever it has to
// wait for the GPU read offset.  Always returns true.
bool sub_0b4a780(Unk_GnmRing* pRing, uint32_t vqueueId, uint32_t* pReadOffset,
                 uint32_t count, void* const* ppAddrs, const uint32_t* pSizes)
{
    uint32_t kicked = (uint32_t)(((uintptr_t)pRing->m_10 - (uintptr_t)pRing->m_08) >> 2);
    for (uint32_t i = 0; i != count; ++i) {
        const uint32_t left = (uint32_t)(((uintptr_t)pRing->m_08 - (uintptr_t)pRing->m_10) >> 2);
        if (left <= 3) {
            // Wait until the GPU has read past the write offset, then pad and wrap.
            while ((int64_t)*pReadOffset > pRing->m_10 - pRing->m_00) {
                const int64_t offset = pRing->m_10 - pRing->m_00;
                if (kicked != offset) {
                    kicked = (uint32_t)offset;
                    sub_0e08f50(vqueueId, kicked);
                }
            }
            sub_0e0ce20(pRing, left);
            pRing->m_10 = pRing->m_00;
            pRing->m_08 = pRing->m_00 + pRing->m_38;
        }
        // Wait while the ring is full (the read offset is one past the write offset).
        uint32_t next = (uint32_t)(((uintptr_t)pRing->m_10 - (uintptr_t)pRing->m_00) >> 2) + 1;
        if (next >= pRing->m_08 - pRing->m_00)
            next = 0;
        while (*pReadOffset == next) {
            const int64_t offset = pRing->m_10 - pRing->m_00;
            if (kicked != offset) {
                kicked = (uint32_t)offset;
                sub_0e08f50(vqueueId, kicked);
            }
        }
        sub_0e0cab0(pRing, ppAddrs[i], pSizes[i] >> 2);
        if (pRing->m_10 == pRing->m_08) {
            pRing->m_10 = pRing->m_00;
            pRing->m_08 = pRing->m_00 + pRing->m_38;
        }
    }
    const int64_t offset = pRing->m_10 - pRing->m_00;
    if (kicked != offset)
        sub_0e08f50(vqueueId, (uint32_t)offset);
    return true;
}
