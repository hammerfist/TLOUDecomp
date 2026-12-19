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
// Init (sub_0c695e0), shutdown (sub_0c6a0f0) and the Unk_JobSystem
// constructor (0xc6b750) were added later by recon-mem.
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
#include "../memory/allocator-heap.h"   // AllocatorHeap (the init function's local allocator)

#include <stdio.h>
#include <string.h>

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-system.cpp";

// Value from the assert text 'HasJobLocalStorage(kAtomicLockCountJlsID)'.
static const U64 kAtomicLockCountJlsID = 0x23aab14d23aab14dull;

Unk_JobSystem*     g_1aa4780;   // .bss 0x1aa4780
Unk_JobNameRecord* g_1aa4758;   // .bss 0x1aa4758  INFERRED owner: this TU (between 1479's and 1480's .bss)
// .bss 0x1aa4788, set while the large fibers are first started.  TU-owned: read
// directly as a one-bit flag (movzx; and 1 [V 0xc6a054]).
static bool        g_1aa4788;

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
static inline I64 FindJlsPair(const Unk_JlsSlot* pSlot, U64 id)
{
    for (I64 i = 0; i < 3; ++i)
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
    const I64 i = FindJlsPair(pSlot, id);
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
    const I64 i = FindJlsPair(pSlot, id);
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
    const I64 i = FindJlsPair(pSlot, id);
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

// ---------------------------------------------------------------------------
// Inlined constructors of the platform types (their original header bodies are
// not recoverable; the assert texts below are the image's).  Each checks the
// alignment of `this`, then clears the object.
// ---------------------------------------------------------------------------
static const char s_mutexH[]  = ".\\corelib/system/platform/mutex.h";
static const char s_condVarH[] = ".\\corelib/system/platform/condition-variable.h";
static const char s_threadH[] = ".\\corelib/system/platform/thread.h";

static inline void ConstructMutex(Unk_Mutex* pMutex)
{
    RECON_ASSERT(((uintptr_t)pMutex & 0xf) == 0, "IsPointerAligned(this, kAlign16)", s_mutexH, "Mutex", 0x47);
    memset(pMutex, 0, sizeof(*pMutex));
}

static inline void ConstructConditionVariable(Unk_ConditionVariable* pCv)
{
    RECON_ASSERT(((uintptr_t)pCv & 0xf) == 0, "IsPointerAligned(this, kAlign16)", s_condVarH,
                 "ConditionVariable", 0x31);
    memset(pCv, 0, sizeof(*pCv));
}

static inline void ConstructThread(Unk_Thread* pThread)
{
    RECON_ASSERT(((uintptr_t)pThread & 0xf) == 0, "IsPointerAligned(this, kAlign16)", s_threadH, "Thread", 0x88);
    pThread->field_00 = 0;
    pThread->field_08 = 0;
    pThread->pad_0c = 0;
}

static inline void ConstructFiber(Unk_Fiber* pFiber)
{
    RECON_ASSERT(((uintptr_t)pFiber & 0xf) == 0, "IsPointerAligned(this, kAlign16)", s_threadH, "Fiber", 0xd1);
    pFiber->field_00 = NULL;
    pFiber->field_08 = 0;
}

static inline void ConstructFiberContext(Unk_FiberContext* pContext)
{
    RECON_ASSERT(((uintptr_t)pContext & 0x7f) == 0, "IsPointerAligned(this, kAlign128)", s_threadH,
                 "FiberContext", 0xc3);
    memset(pContext, 0, sizeof(*pContext));
}

// INFERRED: same copy-and-terminate as sub_0c81730 (mutex descriptor name),
// inlined for the thread attributes.
static inline void SetThreadAttrName(Unk_ThreadAttr* pAttr, const char* name)
{
    if (name != NULL)
    {
        const I32 len = (I32)strlen(name);
        const I64 n = (len <= 0x1f) ? (I64)len : 0x1f;
        strncpy(pAttr->field_14, name, (size_t)n);
        pAttr->field_14[n] = 0;
    }
    else
    {
        memset(pAttr->field_14, 0, sizeof(pAttr->field_14));
    }
}

// Pool "constructors" (spin lock word released with xchg, no items yet) and
// "Init(items, capacity)" helpers, inlined in the original.
static inline void ConstructSpinLock(Unk_SpinLock* pLock)
{
    __atomic_store_n(&pLock->m_word, (int64_t)0, __ATOMIC_SEQ_CST);
    pLock->field_10 = 0;
}

static inline void InitCounterPool(Unk_JobCounterPool* pPool, Unk_JobHandle* pItems, U64 bytes)
{
    __atomic_store_n(&pPool->field_000.m_word, (int64_t)0, __ATOMIC_SEQ_CST);
    memset(pPool->field_020, 0, sizeof(pPool->field_020));
    pPool->field_120 = pItems;
    pPool->field_128 = (I32)bytes / (I32)sizeof(Unk_JobHandle);
}

static inline void InitArrayPool(Unk_JobArrayPool* pPool, Unk_JobArray* pItems, U64 bytes)
{
    __atomic_store_n(&pPool->field_00.m_word, (int64_t)0, __ATOMIC_SEQ_CST);
    memset(pPool->field_20, 0, sizeof(pPool->field_20));
    pPool->field_a0 = pItems;
    pPool->field_a8 = (I32)bytes / (I32)sizeof(Unk_JobArray);
}

// Index of the lowest set bit at a position > `index`, or numWords * 64.
// Inlined in the original (andn + blsi/lzcnt).
static inline U64 FindNextSetBit(const U64* bits, U64 index, U32 numWords)
{
    U64 w = index >> 6;
    const U64 bit = 1ull << (index & 63);
    U64 word = bits[w] & ~(bit | (bit - 1));
    while ((word & (0 - word)) == 0)
    {
        if (++w >= numWords)
            return (U64)numWords << 6;
        word = bits[w];
    }
    return ((w << 6) | 63) - (U64)__builtin_clzll(word & (0 - word));
}

// Index of the lowest set bit, or numWords * 64.  Inlined (unrolled) in the
// original for the 16-word array pool; the 32-word counter pool calls the
// out-of-line sub_095c600 instead.
static inline U64 FindFirstSetBit(const U64* bits, U32 numWords)
{
    for (U64 w = 0; w < numWords; ++w)
    {
        if (bits[w] != 0)
            return ((w << 6) | 63) - (U64)__builtin_clzll(bits[w] & (0 - bits[w]));
    }
    return (U64)numWords << 6;
}

// Free every allocated counter (debug fields cleared), then every bit.
static inline void ResetCounterPool(Unk_JobCounterPool* pPool)
{
    for (U64 i = sub_095c600(pPool->field_020); i < 0x800; i = FindNextSetBit(pPool->field_020, i, 32))
    {
        Unk_JobHandle* const pCounter = &pPool->field_120[i];
        pCounter->field_00 = NULL;
        pCounter->field_08 = 0;
        pCounter->field_10 = NULL;
        pCounter->field_18 = 0;
    }
    memset(pPool->field_020, 0, sizeof(pPool->field_020));
}

// Free every allocated job array (ring indices cleared), then every bit.
static inline void ResetArrayPool(Unk_JobArrayPool* pPool)
{
    for (U64 i = FindFirstSetBit(pPool->field_20, 16); i < 0x400; i = FindNextSetBit(pPool->field_20, i, 16))
    {
        Unk_JobArray* const pArray = &pPool->field_a0[i];
        pArray->field_00 = 0;
        pArray->field_04 = 0;
        pArray->field_08 = 0;
    }
    memset(pPool->field_20, 0, sizeof(pPool->field_20));
}

// INFERRED: reset of one worker's data before its thread starts.
static inline void ResetWorker(Unk_JobWorker* pWorker)
{
    memset(&pWorker->field_00, 0, sizeof(pWorker->field_00));
    pWorker->field_40 = 0;
    pWorker->field_48 = 0xffffffff;
    pWorker->field_50 = 0;
    pWorker->field_58 = 0;
    pWorker->field_60 = 0xff;
    pWorker->field_68 = 0;
    pWorker->field_80 = -1;
    pWorker->field_88 = -1;
    pWorker->field_90 = 0;
    memset(pWorker->field_98, 0, sizeof(pWorker->field_98));
}

// Placement form used to run the Unk_JobSystem constructor on the memory from
// sub_0c81090 (no <new> in this freestanding build).
inline void* operator new(size_t, void* p) throw() { return p; }

// @func 0x00c695e0
// INFERRED role: job system Init (sole caller SystemInit).  Everything is
// carved from the parameter block's memory (p->field_00 / field_08) through a
// local AllocatorHeap pushed as the current allocator; `remaining` tracks what
// is left (each allocation plus its alignment slack) and becomes the bigmalloc
// heap for job declarations.  Then creates the fibers (large first; each is
// started once with g_1aa4788 set so it returns to its creator immediately) and
// one thread per worker ('NdJobWorkerThread %d', stack 0x8000, priority 0x2ff,
// affinity 1 << i, joinable).  Always returns 0.
// Parameter roles (from the uses here): field_20 counters, field_28 job arrays,
// field_30 workers, field_38 / field_48 small fibers / stack size,
// field_40 / field_50 large fibers / stack size; field_10 and field_18 are not read.
int sub_0c695e0(Unk_c695e0_params* p)
{
    AllocatorHeap heap(NULL);
    heap.sub_0c7ec20(p->field_00, p->field_08);
    // INFERRED: the heap is pushed through the Unk_Allocator view of startup.h.
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");

    U64 remaining = p->field_08;
    Unk_JobSystem* const pNew = (Unk_JobSystem*)sub_0c81090(sizeof(Unk_JobSystem), 0x80);
    g_1aa4780 = new (pNew) Unk_JobSystem();
    remaining -= sizeof(Unk_JobSystem) + 0x80;

    const U64 now = __builtin_ia32_rdtsc();
    for (U32 i = 0; i < 6; ++i)
        g_1aa4780->field_0a80[i] = now;
    g_1aa4780->field_0000 = *p;
    g_1aa4780->field_0058 = 0;
    g_1aa4780->field_0100 = 0;
    g_1aa4780->field_4dd8 = 0;
    g_1aa4780->field_4ed0 = NULL;
    sub_0c89b80();

    if (p->field_20 != 0)
    {
        const U64 bytes = p->field_20 * sizeof(Unk_JobHandle);
        Unk_JobHandle* const pItems = (Unk_JobHandle*)sub_0c810b0(bytes, 0x80);
        memset(pItems, 0, bytes);
        InitCounterPool(&g_1aa4780->field_0ae0, pItems, bytes);
        remaining -= bytes + 0x80;
    }

    if (p->field_28 != 0)
    {
        const U64 bytes = p->field_28 * sizeof(Unk_JobArray);
        Unk_JobArray* const pItems = (Unk_JobArray*)sub_0c810b0(bytes, 0x80);
        memset(pItems, 0, bytes);
        InitArrayPool(&g_1aa4780->field_0c30, pItems, bytes);
        remaining -= bytes + 0x80;
    }

    // INFERRED: `new Fiber[n]` in the original (overflow-checked size, element
    // constructor loop); written as allocation plus loop.
    if (p->field_40 != 0)
    {
        const U64 n = p->field_40;
        Unk_Fiber* const pFibers = (Unk_Fiber*)sub_0c810b0(n * sizeof(Unk_Fiber), 0x80);
        for (U64 i = 0; i < n; ++i)
            ConstructFiber(&pFibers[i]);
        remaining -= n * sizeof(Unk_Fiber) + 0x80;
        g_1aa4780->field_4dc8 = pFibers;
    }

    if (p->field_38 != 0)
    {
        const U64 n = p->field_38;
        Unk_Fiber* const pFibers = (Unk_Fiber*)sub_0c810b0(n * sizeof(Unk_Fiber), 0x80);
        for (U64 i = 0; i < n; ++i)
            ConstructFiber(&pFibers[i]);
        remaining -= n * sizeof(Unk_Fiber) + 0x80;
        g_1aa4780->field_4dc0 = pFibers;
    }

    void* const pWaitItems = sub_0c810b0(0x2000, 0x80);
    memset(pWaitItems, 0, 0x2000);
    Unk_JobWaitContextPool* const pWaitPool = &g_1aa4780->field_4e90;
    __atomic_store_n(&pWaitPool->field_00.m_word, (int64_t)0, __ATOMIC_SEQ_CST);
    pWaitPool->field_20[0] = 0;
    pWaitPool->field_28 = pWaitItems;
    pWaitPool->field_30 = 0x40;
    remaining -= 0x2000 + 0x80;

    void* const pBuffer = sub_0c810b0(0x8000, 0x80);
    memset(pBuffer, 0, 0x8000);
    g_1aa4780->field_4ed8 = pBuffer;
    remaining -= 0x8000 + 0x80;

    Unk_JobQueue* const pQueues = (Unk_JobQueue*)sub_0c810b0(8 * sizeof(Unk_JobQueue), 0x80);
    memset(pQueues, 0, 8 * sizeof(Unk_JobQueue));
    g_1aa4780->field_4f10 = pQueues;
    remaining -= 8 * sizeof(Unk_JobQueue) + 0x80;

    for (U32 q = 0; q < 8; ++q)
    {
        void* const pQueueBuffer = sub_0c810b0(0x8000, 0x80);
        memset(pQueueBuffer, 0, 0x8000);
        g_1aa4780->field_4f10[q].field_2070 = pQueueBuffer;
        remaining -= 0x8000 + 0x80;
    }

    // INFERRED: `new FiberContext[ctxBytes / sizeof(FiberContext)]` in the original.
    const U64 ctxBytes = (p->field_38 + p->field_40) * sizeof(Unk_FiberContext);
    const U64 numContexts = ctxBytes / sizeof(Unk_FiberContext);
    Unk_FiberContext* const pContexts =
        (Unk_FiberContext*)sub_0c810b0(numContexts * sizeof(Unk_FiberContext), 0x80);
    for (U64 i = 0; i < numContexts; ++i)
        ConstructFiberContext(&pContexts[i]);
    g_1aa4780->field_4db0 = pContexts;
    remaining -= ctxBytes + 0x80;

    const U64 stackBytes = p->field_38 * p->field_48 + p->field_40 * p->field_50;
    U8* const pStacks = (U8*)sub_0c810b0(stackBytes, 0x4000);
    memset(pStacks, 0, stackBytes);
    g_1aa4780->field_4db8 = pStacks;
    remaining -= stackBytes + 0x4000;

    sub_0c778d0(&g_1aa4780->field_0ce0, sub_0c810b0(remaining, 0x80), (U32)remaining);

    for (U64 i = 0; i < p->field_40; ++i)
    {
        Unk_JobSystem* const pJs = g_1aa4780;
        Unk_Fiber fiber = CreateFiber(&pJs->field_4db0[pJs->field_4dd8], sub_0c6a050,
                                      pJs->field_4db8 + p->field_50 * i, p->field_50, 0);
        g_1aa4788 = true;
        StartFiberExecution(&fiber);
        g_1aa4788 = false;
        g_1aa4780->field_4dc8[g_1aa4780->field_4dd8] = fiber;
        g_1aa4780->field_4dd8++;
    }

    for (U64 i = 0; i < p->field_38; ++i)
    {
        Unk_JobSystem* const pJs = g_1aa4780;
        Unk_Fiber fiber = CreateFiber(&pJs->field_4db0[pJs->field_4dd8 + pJs->field_4dd0], sub_0c6a050,
                                      pJs->field_4db8 + p->field_50 * p->field_40 + p->field_48 * i,
                                      p->field_48, 0);
        g_1aa4788 = true;
        StartFiberExecution(&fiber);
        g_1aa4788 = false;
        g_1aa4780->field_4dc0[g_1aa4780->field_4dd0] = fiber;
        g_1aa4780->field_4dd0++;
    }

    g_1aa4780->field_0100 = p->field_30;
    __atomic_exchange_n(&g_1aa4780->field_4f50, (I64)p->field_30, __ATOMIC_SEQ_CST);

    for (U64 i = 0; i < p->field_30; ++i)
    {
        ResetWorker(&g_1aa4780->field_0180[i]);

        char name[0x20] = {};
        snprintf(name, sizeof(name), "NdJobWorkerThread %d", (int)i);

        Unk_ThreadAttr attr;
        attr.field_00 = 0x8000;
        attr.field_08 = 0x2ff;
        attr.m_cpuAffinity = 0xffffffff;
        attr.field_10 = 1;
        SetThreadAttrName(&attr, name);
        attr.m_cpuAffinity = 1u << i;
        g_1aa4780->field_00a0[i] = CreateThread(&attr, sub_0c6a0a0, (void*)i);
    }

    PopAllocator();
    return 0;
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

// @func 0x00c6a0f0
// INFERRED role: job system Shutdown (sole caller GameClose).  Flags shutdown,
// joins the workers (count from the init parameters), frees field_0ab8 with the
// allocation source / context 8 recorded first, clears the thread handles,
// releases every fiber, frees every allocated counter and job array, destroys
// the worker-index TLS slot and forgets the job system.
// UNRESOLVED: the Unk_JobSystem object, its pools, buffers and mutexes are
// neither destroyed nor freed here.
void sub_0c6a0f0(void)
{
    g_1aa4780->field_0058 = 1;
    for (U64 i = 0; i < g_1aa4780->field_0000.field_30; ++i)
        Join(&g_1aa4780->field_00a0[i]);

    if (g_1aa4780->field_0ab8 != NULL)
    {
        // INFERRED: an array delete with a recorded source ("", 0, "") in
        // allocator context 8; the NULL test is the delete-expression's.
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext context;
        context.field_00 = 8;
        sub_0c7e290(&context);
        void* const p = g_1aa4780->field_0ab8;
        if (p != NULL)
            sub_0c81070(p);
    }

    for (U64 i = 0; i < g_1aa4780->field_0100; ++i)
        sub_0c82720(&g_1aa4780->field_00a0[i]);

    for (U64 i = 0; i < g_1aa4780->field_4dd8; ++i)
        ReleaseFiber(&g_1aa4780->field_4dc8[i]);
    for (U64 i = 0; i < g_1aa4780->field_4dd0; ++i)
        ReleaseFiber(&g_1aa4780->field_4dc0[i]);

    ResetCounterPool(&g_1aa4780->field_0ae0);
    ResetArrayPool(&g_1aa4780->field_0c30);

    sub_0c89bb0();
    g_1aa4780 = NULL;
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

// @func 0x00c6b750
// INFERRED role: Unk_JobSystem constructor (only call: sub_0c695e0, on the
// 0x80-aligned 0x4f80-byte block).  First the members in declaration order
// (inlined platform constructors with their alignment asserts, pool
// constructors, the bigmalloc heap constructor sub_0c77780), then the body:
// power-save mutex and condition variable, clearing, and the six kind-2
// "jobSysLock" mutexes.  Parameter defaults: 6 workers, small / large fiber
// stacks 0x4000 / 0x10000 (16-byte rodata constant 0x1197080), all else 0.
// INFERRED: the member initialisation is written as explicit calls because the
// member types are plain structs shared with other TUs.  The order of the
// clearing stores in the body is UNRESOLVED (the compiler moved them around the
// memset calls).
Unk_JobSystem::Unk_JobSystem()
{
    memset(&field_0000, 0, sizeof(field_0000));
    field_0000.field_30 = 6;
    field_0000.field_48 = 0x4000;
    field_0000.field_50 = 0x10000;

    ConstructMutex(&field_0060);
    ConstructConditionVariable(&field_0080);
    for (U32 i = 0; i < 6; ++i)
        ConstructThread(&field_00a0[i]);
    ConstructMutex(&field_0ac0);

    ConstructSpinLock(&field_0ae0.field_000);
    memset(field_0ae0.field_020, 0, sizeof(field_0ae0.field_020));
    field_0ae0.field_120 = NULL;
    ConstructMutex(&field_0c10);

    ConstructSpinLock(&field_0c30.field_00);
    memset(field_0c30.field_20, 0, sizeof(field_0c30.field_20));
    field_0c30.field_a0 = NULL;
    sub_0c77780(&field_0ce0);
    ConstructMutex(&field_0d50);
    memset(field_4d70, 0, sizeof(field_4d70));
    ConstructMutex(&field_4d90);
    memset(field_4de0, 0, sizeof(field_4de0));
    ConstructMutex(&field_4e70);

    ConstructSpinLock(&field_4e90.field_00);
    field_4e90.field_20[0] = 0;
    field_4e90.field_28 = NULL;
    ConstructMutex(&field_4ef0);
    ConstructMutex(&field_4f30);

    field_0058 = 0;
    field_0059 = false;

    Unk_MutexDesc powerSaveDesc;
    powerSaveDesc.field_00 = 0;
    sub_0c81730(&powerSaveDesc, "JobSysPowerSave");
    CreateMutex(&powerSaveDesc, &field_0060);

    Unk_CondVarDesc cvDesc;
    sub_0c81bc0(&cvDesc, NULL);
    CreateConditionVariable(&cvDesc, &field_0080);

    memset(field_00a0, 0, sizeof(field_00a0));
    field_0100 = 0;
    // One memset over the workers, the unused 0x780 block, the timestamps and
    // field_0ab8 (0x180 .. 0xac0), and one over the JLS slots and their bits.
    memset(field_0180, 0, offsetof(Unk_JobSystem, field_0ac0) - offsetof(Unk_JobSystem, field_0180));
    memset(field_0d70, 0, offsetof(Unk_JobSystem, field_4d90) - offsetof(Unk_JobSystem, field_0d70));
    field_4db0 = NULL;
    field_4db8 = NULL;
    field_4dc0 = NULL;
    field_4dc8 = NULL;
    field_4dd0 = 0;
    field_4dd8 = 0;
    memset(field_4de0, 0, sizeof(field_4de0));
    field_4ed0 = NULL;
    field_4ed8 = NULL;
    field_4ee0 = 0;
    field_4f10 = NULL;
    __atomic_store_n(&field_4f20, (I64)0x1001, __ATOMIC_SEQ_CST);

    Unk_MutexDesc lockDesc;
    lockDesc.field_00 = 2;
    sub_0c81730(&lockDesc, "jobSysLock");
    CreateMutex(&lockDesc, &field_4d90);
    CreateMutex(&lockDesc, &field_0c10);
    CreateMutex(&lockDesc, &field_0d50);
    CreateMutex(&lockDesc, &field_4ef0);
    CreateMutex(&lockDesc, &field_4f30);
    CreateMutex(&lockDesc, &field_4e70);
}

// @func 0x00c6be90
// INFERRED: number of set bits of a 32-qword bit array (out-of-line template
// instance used for the counter pool).
U32 sub_0c6be90(const U64* bits)
{
    return CountSetBits(bits, 32);
}
