// job-trace.cpp
//
// TU 1481, 8 functions, 0x00c6bfc0 .. 0x00c6cd42.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-trace.cpp
//
// Per-worker ring buffers of job-system events (g_1aa4790[6], 0x30-byte
// entries stamped with rdtsc) and the functions that print them: a time
// window per worker (sub_0c6c030) or the newest N events of all workers merged
// by timestamp (sub_0c6c750).  The writers live in the scheduler TUs.
//
// Names: 'PrintTraceElement' is an assert function-name string; everything else
// keeps its sub_ name.
//
// Reconstructed by recon-c from the disassembly.
#include "job-system.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-trace.cpp";

static Unk_JobTraceBuffer g_1aa4790[6];   // .bss 0x1aa4790

// Oldest entry of a buffer (NULL when empty).
static inline Unk_JobTraceEntry* TraceFirst(Unk_JobTraceBuffer* pBuf)
{
    if (pBuf->field_10 == 0)
        return NULL;
    return (pBuf->field_10 < pBuf->field_08) ? pBuf->field_00 : &pBuf->field_00[pBuf->field_18];
}

// Next newer entry, NULL after the newest.
static inline Unk_JobTraceEntry* TraceNext(Unk_JobTraceBuffer* pBuf, Unk_JobTraceEntry* pEntry)
{
    const U64 index = (U64)(pEntry - pBuf->field_00);
    const U64 next = index + 1;
    if (pBuf->field_10 == pBuf->field_08)
    {
        const U64 newest = ((pBuf->field_18 != 0) ? pBuf->field_18 : pBuf->field_10) - 1;
        if (newest == index)
            return NULL;
        return (next < pBuf->field_10) ? &pBuf->field_00[next] : &pBuf->field_00[next - pBuf->field_10];
    }
    if (next >= pBuf->field_10)
        return NULL;
    return &pBuf->field_00[next];
}

// Next older entry, NULL before the oldest.
static inline Unk_JobTraceEntry* TracePrev(Unk_JobTraceBuffer* pBuf, Unk_JobTraceEntry* pEntry)
{
    const I64 index = pEntry - pBuf->field_00;
    if (pBuf->field_10 == pBuf->field_08)
    {
        if (pBuf->field_18 == (U64)index)
            return NULL;
        return (index >= 1) ? &pBuf->field_00[index - 1] : &pBuf->field_00[index - 1 + (I64)pBuf->field_10];
    }
    return (index >= 1) ? &pBuf->field_00[index - 1] : NULL;
}

// @func 0x00c6bfc0
// INFERRED: give worker `thread`'s buffer its storage (bytes / 0x30 entries).
void sub_0c6bfc0(U64 thread, void* mem, U64 bytes)
{
    Unk_JobTraceBuffer* const pBuf = &g_1aa4790[thread];
    pBuf->field_00 = (Unk_JobTraceEntry*)mem;
    pBuf->field_08 = bytes / sizeof(Unk_JobTraceEntry);
    pBuf->field_10 = 0;
    pBuf->field_18 = 0;
}

// @func 0x00c6c000
// Empty function (single ret).  No callers.
void sub_0c6c000(void)
{
}

// @func 0x00c6c010
// INFERRED: buffer of worker `thread`, NULL when it has no storage.
Unk_JobTraceBuffer* sub_0c6c010(U64 thread)
{
    Unk_JobTraceBuffer* pResult = NULL;
    if (g_1aa4790[thread].field_00 != NULL)
        pResult = &g_1aa4790[thread];
    return pResult;
}

// @func 0x00c6c030
// INFERRED: print, per worker, the events with tsStart <= ts < tsEnd (channel 1).
void sub_0c6c030(U64 tsStart, U64 tsEnd)
{
    for (U64 thread = 0; thread < 6; ++thread)
    {
        Unk_JobTraceBuffer* const pBuf = sub_0c6c010(thread);
        if (pBuf == NULL)
            continue;

        Unk_SpinLockAcquire(&pBuf->field_20.m_word);
        Unk_JobTraceEntry* pEntry = TraceFirst(pBuf);
        while (pEntry != NULL && pEntry->field_00 < tsStart)
            pEntry = TraceNext(pBuf, pEntry);
        while (pEntry != NULL && pEntry->field_00 < tsEnd)
        {
            PrintTraceElement(thread, pEntry, 1);
            pEntry = TraceNext(pBuf, pEntry);
        }
        Unk_SpinLockRelease(&pBuf->field_20.m_word);
    }
}

// @func 0x00c6c2c0
// Name: assert function-name string 'PrintTraceElement' (line 0xc6).
// One line per event on `channel`: "(tsc) - Thread [n]: ...".  Job names come
// from the job-name registry (sub_0c695a0); a NULL entry point is a barrier.
void PrintTraceElement(U64 thread, const Unk_JobTraceEntry* pEntry, U32 channel)
{
    const int threadIndex = (int)thread;
    switch (pEntry->field_08)
    {
    case 0:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Begin job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 1:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Commit job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 2:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Cancel job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 3:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Adding %llu job(s) to job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_20, pEntry->field_10);
        break;
    case 4:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Pulled job %u from job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_28, pEntry->field_10);
        break;
    case 5:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Registered job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 6:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Unregistered job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 7:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Free job array [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 8:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Adding job array to wait list [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 9:
        sub_0c84c70(channel,
                    "(0x%016llX) - Thread [%d]: Moving job array from wait list to active list [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 10:
    {
        const Unk_JobHandle* const pCounter = (const Unk_JobHandle*)pEntry->field_10;
        const char* file;
        if (pCounter->field_00 != NULL)
        {
            char shortFile[0x80];                          // [rbp-0xb0]
            file = sub_0c86b50(pCounter->field_00, shortFile, 0x80);
        }
        else
        {
            file = "<null>";
        }
        sub_0c84c70(channel,
                    "(0x%016llX) - Thread [%d]: Allocate counter [0x%010llX] with initial value %lld from %s:%d\n",
                    pEntry->field_00, threadIndex, pCounter, pEntry->field_18, file,
                    (int)((const Unk_JobHandle*)pEntry->field_10)->field_08);
        break;
    }
    case 11:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Free counter [0x%010llX]\n",
                    pEntry->field_00, threadIndex, pEntry->field_10);
        break;
    case 12:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Increment counter [0x%010llX] to %lld\n",
                    pEntry->field_00, threadIndex, pEntry->field_10, pEntry->field_18);
        break;
    case 13:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Decrement counter [0x%010llX] to %lld\n",
                    pEntry->field_00, threadIndex, pEntry->field_10, pEntry->field_18);
        break;
    case 14:
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Externally set counter [0x%010llX] to %lld\n",
                    pEntry->field_00, threadIndex, pEntry->field_10, pEntry->field_18);
        break;
    case 15:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Starting job %u \"%s\"\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>");
        break;
    }
    case 16:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Completed job %u \"%s\"\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>");
        break;
    }
    case 17:
    {
        const U32* const pCtr = (const U32*)&pEntry->field_10;   // four 32-bit counters at +0x10
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Perf Data ctr0: %d ctr1: %d ctr2: %d ctr3: %d\n",
                    pEntry->field_00, threadIndex, pCtr[0], pCtr[1], pCtr[2], pCtr[3]);
        break;
    }
    case 18:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel,
                    "(0x%016llX) - Thread [%d]: Sleep job %u \"%s\" waiting for counter [0x%010llX] to be %lld\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>",
                    pEntry->field_18, pEntry->field_20);
        break;
    }
    case 19:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Switching fiber size for job %u \"%s\" to %s\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>",
                    (pEntry->field_2c & 1) ? "large" : "small");
        break;
    }
    case 20:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Suspending fiber job %u \"%s\"\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>");
        break;
    }
    case 21:
    {
        const U32 job = pEntry->field_28;
        const Unk_JobNameRecord* const pRec = sub_0c695a0((void (*)(uint64_t))pEntry->field_10);
        sub_0c84c70(channel, "(0x%016llX) - Thread [%d]: Resuming fiber job %u \"%s\"\n",
                    pEntry->field_00, threadIndex, job, pRec ? pRec->field_00 : "<<<BARRIER>>>");
        break;
    }
    default:
        RECON_ASSERTF(false, NULL, s_file, "PrintTraceElement", 0xc6, "Unhandled job trace event.");
        break;
    }
}

// @func 0x00c6c6d0
// INFERRED: force-release the lock of every buffer with storage (no sfence;
// presumably for crash handlers).
void sub_0c6c6d0(void)
{
    for (U32 i = 0; i < 6; ++i)
    {
        if (g_1aa4790[i].field_00 != NULL)
            __atomic_store_n(&g_1aa4790[i].field_20.m_word, (I64)0, __ATOMIC_SEQ_CST);
    }
}

// @func 0x00c6c750
// INFERRED: print the newest `maxCount` events of all workers, merged by
// timestamp and printed oldest first.  All buffers are locked for the whole
// walk.
// UNRESOLVED: the newest-entry index is (writeIndex ? writeIndex - 1 : count),
// one past the end when a full buffer's write index has wrapped to 0 -- that is
// what the code does (lea/cmove order), reproduced as compiled.
void sub_0c6c750(U64 maxCount, U32 channel)
{
    for (U64 i = 0; i < 6; ++i)
    {
        Unk_JobTraceBuffer* const pBuf = sub_0c6c010(i);
        if (pBuf != NULL)
            Unk_SpinLockAcquire(&pBuf->field_20.m_word);
    }

    Unk_JobTraceEntry* pCurrent[6];                        // [rbp-0x60]
    for (U32 i = 0; i < 6; ++i)
    {
        Unk_JobTraceBuffer* const pBuf = &g_1aa4790[i];
        pCurrent[i] = NULL;
        if (pBuf->field_00 != NULL && pBuf->field_10 != 0)
            pCurrent[i] = &pBuf->field_00[(pBuf->field_18 != 0) ? pBuf->field_18 - 1 : pBuf->field_10];
    }

    Unk_JobTraceEntry* pEntries[maxCount];                 // VLA
    U8 threads[maxCount];                                  // VLA

    U64 n = 0;
    while (n < maxCount)
    {
        U64 newestTs = 0;
        U64 newest = 0;
        for (U32 i = 0; i < 6; ++i)
        {
            if (pCurrent[i] != NULL && pCurrent[i]->field_00 > newestTs)
            {
                newestTs = pCurrent[i]->field_00;
                newest = i;
            }
        }
        if (newestTs == 0)
            break;

        pEntries[n] = pCurrent[newest];
        threads[n] = (U8)newest;
        ++n;
        pCurrent[newest] = TracePrev(sub_0c6c010(newest), pCurrent[newest]);
    }

    for (; n != 0; --n)
        PrintTraceElement(threads[n - 1], pEntries[n - 1], channel);

    for (U32 i = 0; i < 6; ++i)
    {
        if (g_1aa4790[i].field_00 != NULL)
            Unk_SpinLockRelease(&g_1aa4790[i].field_20.m_word);
    }
}

// @func 0x00c6cc00
// INFERRED: reset all six buffers (lock re-initialised, storage forgotten).
// The count (+0x10) is not cleared -- as in the original.
void sub_0c6cc00(void)
{
    for (U32 i = 0; i < 6; ++i)
    {
        Unk_JobTraceBuffer* const pBuf = &g_1aa4790[i];
        __atomic_store_n(&pBuf->field_20.m_word, (I64)0, __ATOMIC_SEQ_CST);
        pBuf->field_20.field_10 = 0;
        pBuf->field_18 = 0;
        pBuf->field_00 = NULL;
        pBuf->field_08 = 0;
        __atomic_store_n(&pBuf->field_20.m_word, (I64)0, __ATOMIC_SEQ_CST);
    }
}
