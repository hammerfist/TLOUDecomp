// job-mutex.cpp
//
// TU 1482, 18 functions, 0x00c6cd50 .. 0x00c6d557.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-mutex.cpp
//
// Two locks built on job counters (Unk_JobHandle, value at +0x20) so that a job
// waiting for them runs other jobs instead of blocking the worker
// (sub_0c6b160 = wait for counter):
//
//   Unk_JobMutex   { m_pCounter; held }            -- counter = number of
//                  contenders; lock increments and, if it was not 0, backs off
//                  and waits for 0.
//   Unk_JobRwLock  { m_pReadCounter; m_pWriteCounter; owner; spin word }
//                  -- the spin word at +0x20 is a tiny reader/writer spin lock
//                  (bit 63 exclusive, low bits shared) that protects the two
//                  counters; readers wait for the write counter to reach 0,
//                  writers take a ticket from the write counter and wait for
//                  the readers to drain.
//
// Names: 'Initialize' and 'ConvertReadToWriteLock' are assert function-name
// strings; 'm_pCounter', 'm_pReadCounter', 'm_pWriteCounter' are assert text.
// The class names are not in the image.  The three string-named functions are
// written as member functions (INFERRED: they are methods, 'm_' members); the
// unnamed ones stay free sub_ functions taking the object first.
//
// Reconstructed by recon-c from the disassembly.
#include "job-system.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/job-mutex.cpp";

// Counter helpers (inlined everywhere: lock xadd, then NotifyCounterUpdate).
// Return the value BEFORE the change.
static inline I64 CounterAdd(Unk_JobHandle* pCounter, I64 delta)
{
    const I64 old = (I64)__atomic_fetch_add(&pCounter->field_20, (U64)delta, __ATOMIC_SEQ_CST);
    sub_0c6a820(pCounter, old + delta);
    return old;
}

// The +0x20 spin word of Unk_JobRwLock.
static inline void ExclusiveAcquire(volatile I64* pWord)
{
    while (!__sync_bool_compare_and_swap(pWord, (I64)0, (I64)0x8000000000000000ull))
    {
    }
    __builtin_ia32_lfence();
}

static inline void ExclusiveRelease(volatile I64* pWord)
{
    __builtin_ia32_sfence();
    __sync_lock_test_and_set(pWord, (I64)0);              // xchg
}

static inline void SharedAcquire(volatile I64* pWord)
{
    for (;;)
    {
        const I64 expected = *pWord & 0x7fffffffffffffffll;
        // A compare-exchange that writes the observed value back (cmpxchg; cmove; cmp at
        // 0xc6d09a) [V].
        I64 seen = expected;
        __atomic_compare_exchange_n(pWord, &seen, expected + 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (seen == expected)
            break;
    }
    __builtin_ia32_lfence();
}

static inline void SharedRelease(volatile I64* pWord)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(pWord, (I64)1);                  // lock dec
}

// INFERRED: identity used for the owner field: the active job id, or the
// native thread handle tagged with bit 62 when not running inside a job.
static inline I64 GetLockOwnerId(void)
{
    I64 id = GetActiveJobId();
    if (id < 0)
    {
        Unk_Thread current = GetCurrent();
        id = (I64)((U64)sub_0c823a0(&current) | 0x4000000000000000ull);
    }
    return id;
}

// ===========================================================================
// Unk_JobMutex
// ===========================================================================

// @func 0x00c6cd50
// INFERRED: constructor.
void sub_0c6cd50(Unk_JobMutex* pMutex)
{
    pMutex->m_pCounter = NULL;
}

// @func 0x00c6cd60
// Name: assert function-name string 'Initialize' (line 0x18).
bool Unk_JobMutex::Initialize(const char* file, U32 line, const char* func)
{
    Unk_JobMutex* const pMutex = this;
    RECON_ASSERT(pMutex->m_pCounter == NULL, "m_pCounter == NULL", s_file, "Initialize", 0x18);

    Unk_JobHandle* const pCounter = sub_0c6a5e0(file, line, func, 0);
    pMutex->m_pCounter = pCounter;
    pMutex->field_08 = false;
    return pCounter != NULL;
}

// @func 0x00c6cde0
// INFERRED: Destroy -- releases the lock if held, frees the counter.
void sub_0c6cde0(Unk_JobMutex* pMutex)
{
    if (pMutex->m_pCounter != NULL)
    {
        if (pMutex->field_08)
        {
            CounterAdd(pMutex->m_pCounter, -1);
            pMutex->field_08 = false;
        }
        sub_0c6a740(pMutex->m_pCounter);
        pMutex->m_pCounter = NULL;
    }
}

// @func 0x00c6ce30
// INFERRED: Lock.  Returns false only when not initialised.
bool sub_0c6ce30(Unk_JobMutex* pMutex)
{
    if (pMutex->m_pCounter == NULL)
        return false;

    I64 previous = CounterAdd(pMutex->m_pCounter, 1);
    while (previous != 0)
    {
        CounterAdd(pMutex->m_pCounter, -1);
        sub_0c6b160(pMutex->m_pCounter, 0, 0);
        previous = CounterAdd(pMutex->m_pCounter, 1);
    }
    pMutex->field_08 = true;
    return true;
}

// @func 0x00c6cec0
// INFERRED: Unlock.
void sub_0c6cec0(Unk_JobMutex* pMutex)
{
    if (pMutex->m_pCounter != NULL && pMutex->field_08)
    {
        CounterAdd(pMutex->m_pCounter, -1);
        pMutex->field_08 = false;
    }
}

// ===========================================================================
// Unk_JobRwLock
// ===========================================================================

// @func 0x00c6cf00
// INFERRED: constructor.
void sub_0c6cf00(Unk_JobRwLock* pLock)
{
    pLock->m_pReadCounter = NULL;
    pLock->m_pWriteCounter = NULL;
    pLock->field_10 = -1;
    __atomic_store_n(&pLock->field_20, (I64)0, __ATOMIC_SEQ_CST);   // xchg
}

// @func 0x00c6cf20
// Name: assert function-name string 'Initialize' (lines 0x74 / 0x75).
// The write counter is tagged with line + 1.
void Unk_JobRwLock::Initialize(const char* file, U32 line, const char* func)
{
    Unk_JobRwLock* const pLock = this;
    RECON_ASSERT(pLock->m_pReadCounter == NULL, "m_pReadCounter == NULL", s_file, "Initialize", 0x74);
    RECON_ASSERT(pLock->m_pWriteCounter == NULL, "m_pWriteCounter == NULL", s_file, "Initialize", 0x75);

    pLock->m_pReadCounter = sub_0c6a5e0(file, line, func, 0);
    pLock->m_pWriteCounter = sub_0c6a5e0(file, line + 1, func, 0);
    pLock->field_10 = -1;
}

// @func 0x00c6cff0
// INFERRED: Destroy -- waits for each counter to reach 0 and frees it.
void sub_0c6cff0(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter != NULL)
    {
        sub_0c6b090(pLock->m_pReadCounter, 0, 0);
        pLock->m_pReadCounter = NULL;
    }
    if (pLock->m_pWriteCounter != NULL)
    {
        sub_0c6b090(pLock->m_pWriteCounter, 0, 0);
        pLock->m_pWriteCounter = NULL;
    }
    pLock->field_10 = -1;
}

// @func 0x00c6d040
// INFERRED: ReadLock.  Waits (running other jobs) until no writer holds or
// waits, then counts itself as a reader.
void sub_0c6d040(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return;

    for (;;)
    {
        sub_0c6b160(pLock->m_pWriteCounter, 0, 0);
        SharedAcquire(&pLock->field_20);
        if ((I64)pLock->m_pWriteCounter->field_20 == 0)
            break;
        SharedRelease(&pLock->field_20);
    }
    CounterAdd(pLock->m_pReadCounter, 1);
    SharedRelease(&pLock->field_20);
}

// @func 0x00c6d0f0
// INFERRED: ReadUnlock.
void sub_0c6d0f0(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter != NULL && pLock->m_pWriteCounter != NULL)
        CounterAdd(pLock->m_pReadCounter, -1);
}

// @func 0x00c6d120
// INFERRED: WriteLock.  Takes a ticket from the write counter, then waits for
// the readers to drain and for the write counter to equal the ticket.
void sub_0c6d120(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return;

    ExclusiveAcquire(&pLock->field_20);
    const I64 ticket = CounterAdd(pLock->m_pWriteCounter, 1) + 1;
    ExclusiveRelease(&pLock->field_20);

    sub_0c6b160(pLock->m_pReadCounter, 0, 0);
    sub_0c6b160(pLock->m_pWriteCounter, ticket, 0);
}

// @func 0x00c6d1b0
// INFERRED: WriteUnlock.
void sub_0c6d1b0(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return;

    ExclusiveAcquire(&pLock->field_20);
    CounterAdd(pLock->m_pWriteCounter, -1);
    pLock->field_10 = -1;
    ExclusiveRelease(&pLock->field_20);
}

// @func 0x00c6d220
// Name: assert function-name string 'ConvertReadToWriteLock' (line 0xe3).
// Records the new owner (job id or tagged thread handle) in field_10.
void Unk_JobRwLock::ConvertReadToWriteLock(void)
{
    Unk_JobRwLock* const pLock = this;
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return;

    ExclusiveAcquire(&pLock->field_20);
    RECON_ASSERT((I64)pLock->m_pReadCounter->field_20 > 0, "m_pReadCounter->GetValue() > 0",
                 s_file, "ConvertReadToWriteLock", 0xe3);
    const I64 ticket = CounterAdd(pLock->m_pWriteCounter, 1) + 1;
    CounterAdd(pLock->m_pReadCounter, -1);
    ExclusiveRelease(&pLock->field_20);

    sub_0c6b160(pLock->m_pReadCounter, 0, 0);
    sub_0c6b160(pLock->m_pWriteCounter, ticket, 0);

    ExclusiveAcquire(&pLock->field_20);
    pLock->field_10 = GetLockOwnerId();
    ExclusiveRelease(&pLock->field_20);
}

// @func 0x00c6d360
// INFERRED: ConvertWriteToReadLock -- write unlock followed by a read lock.
void sub_0c6d360(Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return;

    ExclusiveAcquire(&pLock->field_20);
    CounterAdd(pLock->m_pWriteCounter, -1);
    pLock->field_10 = -1;
    ExclusiveRelease(&pLock->field_20);

    for (;;)
    {
        sub_0c6b160(pLock->m_pWriteCounter, 0, 0);
        SharedAcquire(&pLock->field_20);
        if ((I64)pLock->m_pWriteCounter->field_20 == 0)
            break;
        SharedRelease(&pLock->field_20);
    }
    CounterAdd(pLock->m_pReadCounter, 1);
    SharedRelease(&pLock->field_20);
}

// @func 0x00c6d460
// INFERRED: IsWriteLocked -- write counter > 0 and no readers.
bool sub_0c6d460(const Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL)
        return false;
    if (pLock->m_pWriteCounter == NULL)
        return false;
    if ((I64)pLock->m_pWriteCounter->field_20 <= 0)
        return false;
    return pLock->m_pReadCounter->field_20 == 0;
}

// @func 0x00c6d490
// INFERRED: IsReadLocked.
bool sub_0c6d490(const Unk_JobRwLock* pLock)
{
    if (pLock->m_pReadCounter == NULL || pLock->m_pWriteCounter == NULL)
        return false;
    return (I64)pLock->m_pReadCounter->field_20 > 0;
}

// @func 0x00c6d4b0
// INFERRED: true when the caller is the recorded owner (see
// ConvertReadToWriteLock).  No NULL checks in the original.
bool sub_0c6d4b0(Unk_JobRwLock* pLock)
{
    SharedAcquire(&pLock->field_20);
    // Q14: the owner id is fetched before field_10 is read (0xc6d51e).
    const auto ownerId = GetLockOwnerId();
    const bool isOwner = pLock->field_10 == ownerId;
    SharedRelease(&pLock->field_20);
    return isOwner;
}

// @func 0x00c6d540
// INFERRED: number of readers (0 when not initialised).
I64 sub_0c6d540(const Unk_JobRwLock* pLock)
{
    I64 result = 0;
    if (pLock->m_pReadCounter != NULL && pLock->m_pWriteCounter != NULL)
        result = (I64)pLock->m_pReadCounter->field_20;
    return result;
}
