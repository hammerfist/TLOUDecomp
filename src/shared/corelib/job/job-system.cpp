// job-system.cpp
//
// TU 1480, 48 functions, 0x00c689f0 .. 0x00c6bfbd.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-system.cpp
//
// The fiber-based job system: one Unk_JobSystem (g_1aa4780) with six worker
// threads (one per core, affinity 1 << i), each running a scheduler loop on a
// fiber (TU 1533/1534 hold the scheduler itself).  This TU owns:
//   - the counter pool (job counters = Unk_JobHandle, value at +0x20) and the
//     job-array pool, both fixed pools protected by a spin lock;
//   - job arrays: ring buffers of 64-byte job declarations allocated from a
//     bigmalloc heap embedded in the job system, committed to the scheduler;
//   - RunJobs / WaitForCounter, which runs other jobs while waiting when the
//     caller is a worker and sleeps 1 ms otherwise;
//   - job-local storage (JLS): 256 slots of three (id, value) pairs, one slot
//     per running job, used by Increment/Decrement/GetLockCount;
//   - power-save switching (worker priorities 0x2bd / 0x2ff), statistics and
//     debug queries.
//
// NOT reconstructed here (left named/unanalyzed in the database, see notes):
//   sub_0c695e0 (init, 2658 bytes), sub_0c6a0f0 (shutdown, 1073 bytes),
//   sub_0c6b750 (constructor, 1856 bytes).
//
// Names: IncrementLockCount, GetActiveJobId, AllocateJobLocalStorage,
// DecrementLockCount, GetLockCount are assert function-name strings;
// 'kAtomicLockCountJlsID', 'HasJobLocalStorage', 'retval', 'savedValue' are
// assert text.  Lock-name strings passed to sub_0c89c50 ('RegisterJobArray',
// 'NotifyCounterUpdate', 'ForEachJobDeclInEachJobArray', ...) are quoted in
// comments only: they name the caller's purpose, not necessarily the function.
//
// Reconstructed by recon-c from the disassembly.
#include "job-system.h"

#include <stdio.h>

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-system.cpp";

// Value from the assert text 'HasJobLocalStorage(kAtomicLockCountJlsID)'.
static const U64 kAtomicLockCountJlsID = 0x23aab14d23aab14dull;

Unk_JobSystem*     g_1aa4780;   // .bss 0x1aa4780
Unk_JobNameRecord* g_1aa4758;   // .bss 0x1aa4758  INFERRED owner: this TU (between 1479's and 1480's .bss)
bool               g_1aa4788;   // .bss 0x1aa4788

// Index of the lowest clear bit of a multi-word bit array, or numWords * 64
// when every bit is set.  Inlined in the original (andn + lzcnt per word).
static inline U64 FindFirstClearBit(const U64* bits, U32 numWords)
{
    for (U64 i = 0; i < numWords; ++i)
    {
        const U64 lowestClear = ~bits[i] & (bits[i] + 1);
        if (lowestClear != 0)
            return ((i << 6) | 63) - (U64)__builtin_clzll(lowestClear);
    }
    return (U64)numWords << 6;
}

// Pair index of `id` in a JLS slot, or -1.
static inline int FindJlsPair(const Unk_JlsSlot* pSlot, U64 id)
{
    for (int i = 0; i < 3; ++i)
    {
        if (pSlot->field_00[i].field_00 == id)
            return i;
    }
    return -1;
}

// Unknown 0x18-byte object initialised by sub_0c689f0 (no callers in the
// image except through a pointer; type UNRESOLVED).
struct Unk_c689f0 {
    U8  field_00;
    U64 field_08;
    U32 field_10;
};

// @func 0x00c689f0
// INFERRED: constructor of a small object {false, -1, 0}.
void sub_0c689f0(void* p)
{
    Unk_c689f0* const pObj = (Unk_c689f0*)p;
    pObj->field_00 = 0;
    pObj->field_08 = (U64)-1;
    pObj->field_10 = 0;
}

// @func 0x00c68a10
// Empty function (single ret).  Called by sub_0c89c70 before unlocking.
void sub_0c68a10(void)
{
}

// @func 0x00c68a20
// Name: assert function-name string 'IncrementLockCount'.
// Only inside a job (active id > 0): counts nested locks in job-local storage.
// savedValue starts at -1: when the get fails (assert) the stored value is 0.
void IncrementLockCount(void)
{
    if (GetActiveJobId() > 0)
    {
        bool retval = sub_0c68ce0(kAtomicLockCountJlsID) || AllocateJobLocalStorage(kAtomicLockCountJlsID);
        RECON_ASSERT(retval, "retval", s_file, "IncrementLockCount", 0xfb);

        U64 savedValue = (U64)-1;
        retval = sub_0c68f80(kAtomicLockCountJlsID, &savedValue);
        RECON_ASSERT(retval, "retval", s_file, "IncrementLockCount", 0x100);

        retval = sub_0c69030(kAtomicLockCountJlsID, savedValue + 1);
        RECON_ASSERT(retval, "retval", s_file, "IncrementLockCount", 0x103);
    }
}

// @func 0x00c68c90
// Name: function-name string 'GetActiveJobId' (curated).  Id of the job
// running on the calling worker, -1 when not on a worker.
I64 GetActiveJobId(void)
{
    const U64 worker = sub_0c69540();
    if (worker < 6)
        return g_1aa4780->field_0180[worker].field_50;
    return -1;
}

// @func 0x00c68ce0
// INFERRED name HasJobLocalStorage (assert text in DecrementLockCount inlines
// exactly this body).  No NULL check of g_1aa4780.
bool sub_0c68ce0(U64 id)
{
    if (id == 0)
        return false;
    const U64 worker = sub_0c89bd0();
    if (worker > 5)
        return false;

    Unk_JobSystem* const pJs = g_1aa4780;
    const I64 slot = pJs->field_0180[worker].field_80;
    if (slot < 0)
        return false;

    const Unk_JlsSlot* const pSlot = &pJs->field_0d70[slot];
    const int i = FindJlsPair(pSlot, id);
    if (i < 0)
        return false;
    return (pSlot->field_30 & (1u << i)) != 0;
}

// @func 0x00c68d70
// Name: assert function-name string 'AllocateJobLocalStorage'.
// Gives the running job a JLS slot on first use (global bit array under the
// JLS lock), then claims a free pair for `id`.  The value is not initialised.
bool AllocateJobLocalStorage(U64 id)
{
    const U64 worker = sub_0c89bd0();
    if (worker > 5)
        return false;

    I64 slot = g_1aa4780->field_0180[worker].field_80;
    if (slot < 0)
    {
        sub_0c89d10("");
        Unk_JobSystem* const pJs = g_1aa4780;
        const U64 index = FindFirstClearBit(pJs->field_4d70, 4);
        if (index >= 0x100)
        {
            sub_0c89d30();
            RECON_ASSERTF(false, NULL, s_file, "AllocateJobLocalStorage", 0x468,
                          "Unable to allocate job local storage; not enough instances");
            return false;
        }
        pJs->field_4d70[index >> 6] |= 1ull << (index & 63);
        pJs->field_0180[worker].field_80 = (I64)index;
        sub_0c89d30();
        slot = (I64)index;
    }

    Unk_JlsSlot* const pSlot = &g_1aa4780->field_0d70[slot];
    for (U32 i = 0; i < 3; ++i)
    {
        if ((pSlot->field_30 & (1ull << i)) == 0)
        {
            pSlot->field_00[i].field_00 = id;
            pSlot->field_30 |= 1ull << i;
            return true;
        }
    }
    RECON_ASSERTF(false, NULL, s_file, "AllocateJobLocalStorage", 0x487,
                  "Unable to allocate job local storage; too many entries used for this job");
    return false;
}

// @func 0x00c68f80
// INFERRED: GetJobLocalStorage(id, &value).
bool sub_0c68f80(U64 id, U64* pValue)
{
    if (id == 0)
        return false;
    const U64 worker = sub_0c89bd0();
    if (worker > 5)
        return false;

    Unk_JobSystem* const pJs = g_1aa4780;
    const I64 slot = pJs->field_0180[worker].field_80;
    if (slot < 0)
        return false;

    const Unk_JlsSlot* const pSlot = &pJs->field_0d70[slot];
    const int i = FindJlsPair(pSlot, id);
    if (i < 0)
        return false;
    if ((pSlot->field_30 & (1u << i)) == 0)
        return false;
    *pValue = pSlot->field_00[i].field_08;
    return true;
}

// @func 0x00c69030
// INFERRED: SetJobLocalStorage(id, value).  Fails only without a worker or a
// slot; an id that was never allocated is silently ignored (returns true).
bool sub_0c69030(U64 id, U64 value)
{
    if (id == 0)
        return false;
    const U64 worker = sub_0c89bd0();
    if (worker > 5)
        return false;

    Unk_JobSystem* const pJs = g_1aa4780;
    const I64 slot = pJs->field_0180[worker].field_80;
    if (slot < 0)
        return false;

    Unk_JlsSlot* const pSlot = &pJs->field_0d70[slot];
    const int i = FindJlsPair(pSlot, id);
    if (i >= 0 && (pSlot->field_30 & (1u << i)) != 0)
    {
        pSlot->field_00[i].field_00 = id;
        pSlot->field_00[i].field_08 = value;
    }
    return true;
}

// @func 0x00c690f0
// Name: assert function-name string 'DecrementLockCount'.
// UNRESOLVED: after the HasJobLocalStorage assert the original evaluates
// GetActiveJobId() once more and discards it (kept as a call).
void DecrementLockCount(void)
{
    if (GetActiveJobId() > 0)
    {
        RECON_ASSERT(sub_0c68ce0(kAtomicLockCountJlsID), "HasJobLocalStorage(kAtomicLockCountJlsID)",
                     s_file, "DecrementLockCount", 0x10d);
        GetActiveJobId();

        U64 savedValue = (U64)-1;
        bool retval = sub_0c68f80(kAtomicLockCountJlsID, &savedValue);
        RECON_ASSERT(retval, "retval", s_file, "DecrementLockCount", 0x112);
        RECON_ASSERT(savedValue > 0, "savedValue > 0", s_file, "DecrementLockCount", 0x113);

        retval = sub_0c69030(kAtomicLockCountJlsID, savedValue - 1);
        RECON_ASSERT(retval, "retval", s_file, "DecrementLockCount", 0x116);
    }
}

// @func 0x00c693b0
// Name: assert function-name string 'GetLockCount'.  0 outside a job or when
// the job never locked; -1 after a failed get (assert).
U64 GetLockCount(void)
{
    if (GetActiveJobId() > 0 && sub_0c68ce0(kAtomicLockCountJlsID))
    {
        U64 savedValue = (U64)-1;
        const bool retval = sub_0c68f80(kAtomicLockCountJlsID, &savedValue);
        RECON_ASSERT(retval, "retval", s_file, "GetLockCount", 0x124);
        return savedValue;
    }
    return 0;
}

// @func 0x00c69540
// INFERRED: worker index of the calling thread, 6 (= worker count) when the
// caller is not a worker or the job system does not exist.
U64 sub_0c69540(void)
{
    return sub_0c69570() ? sub_0c89bd0() : 6;
}

// @func 0x00c69570
// INFERRED: the calling thread is a job worker.
bool sub_0c69570(void)
{
    return g_1aa4780 != NULL && sub_0c89bd0() < 6;
}

// @func 0x00c695a0
// INFERRED: find the registry node (name, entry point) of a job entry point;
// used by job-trace.cpp to print job names.
Unk_JobNameRecord* sub_0c695a0(void (*fn)(uint64_t))
{
    for (Unk_JobNameRecord* pRec = g_1aa4758; pRec != NULL; pRec = pRec->field_10)
    {
        if (pRec->field_08 == fn)
            return pRec;
    }
    return NULL;
}

// @func 0x00c6a050
// INFERRED: entry point of every job fiber (passed to CreateFiber by the init
// function).  During init (g_1aa4788 set) a new fiber returns to its creator
// immediately; later it releases the worker-start lock, runs the scheduler
// loop and finally exits the thread.
// UNRESOLVED: the discarded sub_0c89bd0() call.
void sub_0c6a050(U64 argOnInit, U64 argOnRun)
{
    (void)argOnInit;
    (void)argOnRun;
    if (g_1aa4788)
        StopFiberExecution();
    sub_0c89bd0();
    Unlock(&g_1aa4780->field_4e70);
    sub_0c87c10();
    StopFiberExecution();
    sub_0c823c0(NULL);
}

// @func 0x00c6a0a0
// INFERRED: worker thread entry (CreateThread argument = worker index).
// UNRESOLVED: the discarded sub_0c89bd0() call.
void* sub_0c6a0a0(void* arg)
{
    sub_0c89c10((U64)arg);
    InitializeThreadAllocStack();
    Lock(&g_1aa4780->field_4e70, 0xffffffff);
    sub_0c89bd0();
    StartFiberExecution(sub_0c87b00(0));
    sub_0c7dc10();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x00c6a530
// INFERRED: set power-save mode -- worker priority 0x2bd when on, 0x2ff when
// off, then wake whoever waits on the power-save condition variable.
void sub_0c6a530(bool on)
{
    Unk_JobSystem* pJs = g_1aa4780;
    if (pJs->field_0059 == on)
        return;

    pJs->field_0059 = on;
    const U64 numWorkers = pJs->field_0100;
    for (U64 i = 0; i < numWorkers; ++i)
    {
        sub_0c823b0(&g_1aa4780->field_00a0[i], on ? 0x2bd : 0x2ff);
    }

    Lock(&g_1aa4780->field_0060, 0xffffffff);
    Broadcast(&g_1aa4780->field_0080, &g_1aa4780->field_0060);
    Unlock(&g_1aa4780->field_0060);
}

// @func 0x00c6a5d0
// INFERRED: power-save mode getter.
bool sub_0c6a5d0(void)
{
    return g_1aa4780->field_0059;
}

// @func 0x00c6a5e0
// INFERRED: AllocateCounter(file, line, func, initialValue).  NULL when the
// pool is exhausted.  The debug fields are written after the pool lock is
// released; the value with an atomic exchange.
Unk_JobHandle* sub_0c6a5e0(const char* file, U32 line, const char* func, I64 initialValue)
{
    sub_0c89cd0("");

    Unk_JobCounterPool* const pPool = &g_1aa4780->field_0ae0;
    Unk_SpinLockAcquire(&pPool->field_000.m_word);

    const U64 index = FindFirstClearBit(pPool->field_020, 32);
    if (index < pPool->field_128)
        pPool->field_020[index >> 6] |= 1ull << (index & 63);

    Unk_JobHandle* pCounter = NULL;
    if (index < pPool->field_128)
    {
        pCounter = &pPool->field_120[index];
        pCounter->field_00 = NULL;
        pCounter->field_08 = 0;
        pCounter->field_10 = NULL;
        pCounter->field_18 = 0;
    }
    Unk_SpinLockRelease(&pPool->field_000.m_word);

    if (pCounter != NULL)
    {
        pCounter->field_00 = file;
        pCounter->field_08 = line;
        pCounter->field_10 = func;
        pCounter->field_18 = __builtin_ia32_rdtsc();
        __atomic_exchange_n(&pCounter->field_20, (U64)initialValue, __ATOMIC_SEQ_CST);
    }

    sub_0c89cf0();
    return pCounter;
}

// @func 0x00c6a740
// INFERRED: FreeCounter.
void sub_0c6a740(Unk_JobHandle* pCounter)
{
    sub_0c89cd0("");

    Unk_JobCounterPool* const pPool = &g_1aa4780->field_0ae0;
    Unk_JobHandle* const pItems = pPool->field_120;
    Unk_SpinLockAcquire(&pPool->field_000.m_word);

    pCounter->field_00 = NULL;
    pCounter->field_08 = 0;
    pCounter->field_10 = NULL;
    pCounter->field_18 = 0;
    const I64 index = pCounter - pItems;
    pPool->field_020[(U64)index >> 6] &= ~(1ull << (index & 63));

    Unk_SpinLockRelease(&pPool->field_000.m_word);
    sub_0c89cf0();
}

// @func 0x00c6a810
// Empty function (single ret).  No callers.
void sub_0c6a810(void)
{
}

// @func 0x00c6a820
// INFERRED: notify the scheduler that a counter changed (lock name string
// 'NotifyCounterUpdate').
void sub_0c6a820(Unk_JobHandle* pCounter, I64 newValue)
{
    sub_0c89c50("NotifyCounterUpdate");
    sub_0c875f0(pCounter, newValue);
    sub_0c89c70();
}

// @func 0x00c6a850
// INFERRED: allocate a job array for `count` declarations with all fields
// given.  No callers in the image.  UNRESOLVED: meaning of a1..a3.
Unk_JobArray* sub_0c6a850(U64 count, U64 a1, U64 a2, U32 a3, U32 priority, U64 affinity)
{
    Unk_JobArray* const pArray = sub_0c6a910(&g_1aa4780->field_0c30);
    if (pArray != NULL)
    {
        const I32 bytes = (I32)(count << 6);
        Unk_JobDesc* const pDecls = (Unk_JobDesc*)sub_0c77cd0(&g_1aa4780->field_0ce0, bytes, 0x80, 0);
        pArray->field_10 = pDecls;
        pArray->field_18 = bytes >> 6;
        pArray->field_08 = 0;
        pArray->field_04 = 0;
        pArray->field_00 = 0;
        pArray->field_40 = pDecls;
        pArray->field_20 = a1;
        pArray->field_28 = a2;
        pArray->field_30 = a3;
        pArray->field_4c = priority;
        pArray->field_38 = affinity;
    }
    return pArray;
}

// @func 0x00c6a910
// INFERRED: allocate and reset one job array from the pool (NULL if full).
// The free-bit search is the out-of-line sub_0b1f270.
Unk_JobArray* sub_0c6a910(Unk_JobArrayPool* pPool)
{
    Unk_SpinLockAcquire(&pPool->field_00.m_word);

    const U64 index = sub_0b1f270(pPool->field_20);
    if (index < pPool->field_a8)
        pPool->field_20[index >> 6] |= 1ull << (index & 63);

    Unk_JobArray* pArray = NULL;
    if (index < pPool->field_a8)
    {
        pArray = &pPool->field_a0[index];
        pArray->field_00 = 0;
        pArray->field_04 = 0;
        pArray->field_08 = 0;
        pArray->field_10 = NULL;
        pArray->field_18 = 0;
        pArray->field_20 = 0;
        pArray->field_28 = 0;
        pArray->field_30 = 0;
        pArray->field_38 = 0xff;
        pArray->field_40 = NULL;
        pArray->field_48 = 1;
        pArray->field_4c = 3;
        pArray->field_50 = 0;
        pArray->field_58 = 0;
    }

    Unk_SpinLockRelease(&pPool->field_00.m_word);
    return pArray;
}

// @func 0x00c6aa30
// INFERRED: allocate a job array (the form used by RunJobs and SpawnerJob).
Unk_JobArray* sub_0c6aa30(U64 count, U32 priority, U64 affinity)
{
    Unk_JobArray* const pArray = sub_0c6a910(&g_1aa4780->field_0c30);
    if (pArray != NULL)
    {
        const I32 bytes = (I32)(count << 6);
        Unk_JobDesc* const pDecls = (Unk_JobDesc*)sub_0c77cd0(&g_1aa4780->field_0ce0, bytes, 0x80, 0);
        pArray->field_10 = pDecls;
        pArray->field_18 = bytes >> 6;
        pArray->field_08 = 0;
        pArray->field_04 = 0;
        pArray->field_00 = 0;
        pArray->field_40 = pDecls;
        pArray->field_20 = 0;
        pArray->field_28 = 0;
        pArray->field_30 = 0;
        pArray->field_4c = priority;
        pArray->field_38 = affinity;
    }
    return pArray;
}

// @func 0x00c6aad0
// INFERRED: register a job array with the scheduler (lock name 'RegisterJobArray').
bool sub_0c6aad0(Unk_JobArray* pArray, bool a1)
{
    sub_0c89c50("RegisterJobArray");
    const bool result = sub_0c87310(pArray, a1);
    sub_0c89c70();
    return result;
}

// @func 0x00c6ab10
// INFERRED: unregister a job array (lock name 'UnregisterJobArray').
bool sub_0c6ab10(Unk_JobArray* pArray)
{
    sub_0c89c50("UnregisterJobArray");
    const bool result = sub_0c87430(pArray);
    sub_0c89c70();
    return result;
}

// @func 0x00c6ab40
// INFERRED: commit a filled job array: stamp it (closed, rdtsc, worker index)
// and register it; an empty array is released instead.
void sub_0c6ab40(Unk_JobArray* pArray)
{
    if (pArray->field_08 != 0)
    {
        pArray->field_48 = 0;
        pArray->field_50 = __builtin_ia32_rdtsc();
        pArray->field_58 = (U8)sub_0c89bd0();
        sub_0c6aad0(pArray, true);
    }
    else
    {
        sub_0c87500(pArray);
    }
}

// @func 0x00c6aba0
// INFERRED: cancel a job array (lock name 'CancelJobArray').
void sub_0c6aba0(Unk_JobArray* pArray)
{
    sub_0c89c50("CancelJobArray");
    sub_0c87500(pArray);
    sub_0c89c70();
}

// @func 0x00c6abd0
// INFERRED: append declarations to a job array; returns how many fit.  A
// declaration whose flag bits 6..7 (+0x38) are clear inherits those of the job
// running on the calling worker.
U64 sub_0c6abd0(Unk_JobArray* pArray, Unk_JobDesc* pDecls, U64 count)
{
    U64 inherited = 0;
    const U64 worker = sub_0c69540();
    if (worker < 6)
        inherited = (g_1aa4780->field_0180[worker].field_00.field_38 >> 4) & 0xc;

    U64 added = 0;
    for (; added < count; ++added)
    {
        Unk_JobDesc* const pDecl = &pDecls[added];
        const U64 flags = pDecl->field_38;
        if (((flags >> 4) & 0xc) == 0)
            pDecl->field_38 = (flags & 0xf) | (((flags >> 4) | inherited) << 4);

        if (pArray->field_08 >= pArray->field_18)
            break;
        pArray->field_08++;
        const I32 slot = pArray->field_04;
        pArray->field_04 = (slot + 1 == pArray->field_18) ? 0 : slot + 1;
        pArray->field_10[slot] = *pDecl;
    }
    return added;
}

// @func 0x00c6acc0
// INFERRED: copy the declaration of the job running on the calling worker;
// false when not on a worker.  memory.cpp tests the sign of byte +0x38.
bool sub_0c6acc0(Unk_c6acc0_out* out)
{
    const U64 worker = sub_0c69540();
    if (worker < 6)
    {
        memcpy(out, &g_1aa4780->field_0180[worker].field_00, sizeof(Unk_JobDesc));
        return true;
    }
    return false;
}

// @func 0x00c6ad30
// INFERRED: RunJobs(decls, count, &counter, file, line, func, priority,
// affinity).  When a counter is requested it starts at `count` and is stored
// in every declaration (+0x10).
void sub_0c6ad30(Unk_JobDesc* descs, uint64_t count, Unk_JobHandle** outHandle,
                 const char* a3, uint32_t a4, const char* a5, uint32_t a6, uint64_t a7)
{
    Unk_JobArray* const pArray = sub_0c6aa30(count, a6, a7);
    if (outHandle != NULL)
    {
        Unk_JobHandle* const pCounter = sub_0c6a5e0(a3, a4, a5, (I64)count);
        for (U64 i = 0; i < count; ++i)
            descs[i].field_10[0] = (uint64_t)pCounter;
        *outHandle = pCounter;
    }
    sub_0c6abd0(pArray, descs, count);
    sub_0c6ab40(pArray);
}

// @func 0x00c6af50
// INFERRED: RunJobAndWait(fn, arg, flags, file, line, func): one job with
// default priority 3 / all workers, wait for it, free its counter.
void sub_0c6af50(void (*fn)(uint64_t), void* arg, uint64_t a2,
                 const char* a3, uint32_t a4, const char* a5)
{
    Unk_JobDesc decl;
    decl.field_00 = fn;
    decl.field_08 = (uint64_t)arg;
    decl.field_10[0] = 0;
    decl.field_10[1] = 0;
    decl.field_10[2] = 0;
    decl.field_10[3] = 0;
    decl.field_10[4] = 0;
    decl.field_38 = a2 << 4;

    Unk_JobHandle* pCounter = NULL;
    sub_0c6ad30(&decl, 1, &pCounter, a3, a4, a5, 3, 0x3f);
    sub_0c6b090(pCounter, 0, 0);
}

// @func 0x00c6b090
// INFERRED: WaitForCounterAndFree.
void sub_0c6b090(Unk_JobHandle* handle, int64_t a1, uint32_t a2)
{
    sub_0c6b160(handle, a1, a2);
    sub_0c6a740(handle);
}

// @func 0x00c6b160
// INFERRED: WaitForCounter(counter, value, mode); mode 0: until equal, 1:
// until <= value (sub_0c875d0).  Workers run other jobs meanwhile, other
// threads sleep 1 ms per poll.  Every 1000 polls a warning is printed.
void sub_0c6b160(Unk_JobHandle* pCounter, I64 value, U32 mode)
{
    const bool isWorker = sub_0c69570();
    I64 countdown = 1000;
    while (!sub_0c875d0((I64)pCounter->field_20, value, mode))
    {
        if (countdown > 1)
        {
            --countdown;
        }
        else
        {
            puts("A really long job has been encountered. Is it deadlocked?");
            countdown = 1000;
        }

        if (isWorker)
            sub_0c89380(pCounter, value, mode);
        else
            sub_0c823f0(1);
    }
}

// @func 0x00c6b260
// INFERRED: run pending jobs once (no counter to wait for).
void sub_0c6b260(void)
{
    sub_0c89380(NULL, 0, 0);
}

// @func 0x00c6b270
// INFERRED: copy up to `max` worker-thread handles; returns the number copied.
U64 sub_0c6b270(Unk_Thread* out, U64 max)
{
    U64 n = 0;
    if (out != NULL)
    {
        const U64 numWorkers = g_1aa4780->field_0100;
        for (; n < numWorkers && n < max; ++n)
            out[n] = g_1aa4780->field_00a0[n];
    }
    return n;
}

// @func 0x00c6b2f0
// INFERRED: number of workers.
U64 sub_0c6b2f0(void)
{
    return g_1aa4780->field_0100;
}

// @func 0x00c6b310
// INFERRED: copy worker `worker`'s current declaration; true if it runs a job.
bool sub_0c6b310(U64 worker, Unk_JobDesc* out)
{
    Unk_JobWorker* const pWorker = &g_1aa4780->field_0180[worker];
    *out = pWorker->field_00;
    return pWorker->field_50 != 0;
}

// @func 0x00c6b350
// INFERRED name from its lock string 'ForEachJobDeclInEachJobArray': calls
// `fn` on every queued declaration of every queued array of the 8 priority
// queues, stopping at the first false.  Always returns true.
bool sub_0c6b350(bool (*fn)(Unk_JobDesc*, void*), void* userData)
{
    sub_0c89c50("ForEachJobDeclInEachJobArray");
    for (I64 q = 0; q < 8; ++q)
    {
        for (U64 a = 0; a < g_1aa4780->field_4f10[q].field_0000; ++a)
        {
            Unk_JobArray* const pArray = g_1aa4780->field_4f10[q].field_0038[a];
            for (I32 j = 0; j < pArray->field_08; ++j)
            {
                if (!fn(&pArray->field_10[(pArray->field_00 + j) % pArray->field_18], userData))
                    goto done;
            }
        }
    }
done:
    sub_0c89c70();
    return true;
}

// @func 0x00c6b440
// INFERRED: worker field +0x48 of the calling worker, 0xffffffff otherwise.
U32 sub_0c6b440(void)
{
    const U64 worker = sub_0c69540();
    if (worker < 6)
        return g_1aa4780->field_0180[worker].field_48;
    return 0xffffffff;
}

// @func 0x00c6b490
// INFERRED: priority of a job array.
U32 sub_0c6b490(const Unk_JobArray* pArray)
{
    return pArray->field_4c;
}

// @func 0x00c6b4a0
// INFERRED: job-system instance getter.
Unk_JobSystem* sub_0c6b4a0(void)
{
    return g_1aa4780;
}

static inline U32 CountSetBits(const U64* bits, U32 numWords)
{
    U32 n = 0;
    for (U32 i = 0; i < numWords; ++i)
        n += (U32)__builtin_popcountll(bits[i]);
    return n;
}

// @func 0x00c6b4b0
// INFERRED: print pool usage on message channel 2.
void sub_0c6b4b0(void)
{
    sub_0c84610(2);
    sub_0c84640("=========================[ Job System Data]=========================\n");

    sub_0c84610(2);
    Unk_JobSystem* const pJs = g_1aa4780;
    sub_0c84640("   Counters:     %d / %d\n", sub_0c6be90(pJs->field_0ae0.field_020),
                pJs->field_0ae0.field_128);

    sub_0c84610(2);
    sub_0c84640("   Job Array:    %d / %d\n", CountSetBits(g_1aa4780->field_0c30.field_20, 16),
                g_1aa4780->field_0c30.field_a8);

    sub_0c84610(2);
    sub_0c84640("   Wait Context: %d / %d\n", CountSetBits(g_1aa4780->field_4e90.field_20, 1),
                g_1aa4780->field_4e90.field_30);

    sub_0c84610(2);
    sub_0c84640("====================================================================\n");
}

// @func 0x00c6b620
// INFERRED name from its lock string 'Debug_AreAllJobsDoneExceptForGameLoop':
// true when exactly one worker runs a job, field_4ee0 == 1, and that still
// holds after 1 ms with every worker's timestamp older than the first check.
bool sub_0c6b620(void)
{
    sub_0c89c50("Debug_AreAllJobsDoneExceptForGameLoop");
    const U64 now = __builtin_ia32_rdtsc();

    bool result = false;
    Unk_JobSystem* pJs = g_1aa4780;
    U64 numWorkers = pJs->field_0100;
    if (numWorkers != 0)
    {
        U64 busy = 0;
        for (U64 i = 0; i < numWorkers; ++i)
        {
            if (pJs->field_0180[i].field_50 != 0)
                ++busy;
        }
        if (busy == 1 && pJs->field_4ee0 == 1)
        {
            sub_0c89c70();
            sub_0c823f0(1);
            sub_0c89c50("Debug_AreAllJobsDoneExceptForGameLoop");

            pJs = g_1aa4780;
            numWorkers = pJs->field_0100;
            if (numWorkers != 0)
            {
                busy = 0;
                U64 latest = 0;
                for (U64 i = 0; i < numWorkers; ++i)
                {
                    const U64 stamp = pJs->field_0a80[i];
                    if (pJs->field_0180[i].field_50 != 0)
                        ++busy;
                    if (stamp > latest)
                        latest = stamp;
                }
                if (busy == 1)
                    result = (pJs->field_4ee0 == 1) && (latest < now);
            }
        }
    }
    sub_0c89c70();
    return result;
}

// @func 0x00c6be90
// INFERRED: number of set bits of a 32-qword bit array (out-of-line template
// instance used for the counter pool).
U32 sub_0c6be90(const U64* bits)
{
    return CountSetBits(bits, 32);
}
