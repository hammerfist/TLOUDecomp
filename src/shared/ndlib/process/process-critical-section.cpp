// process-critical-section.cpp
//
// TU 1215, 23 functions, 0x00a75ff0 .. 0x00a76c8d.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-critical-section.cpp
//
// What it is: the process critical section, a job read/write lock (m_lock,
// corelib/job/job-mutex.cpp) taken in read mode while a process runs and
// converted to write mode on request.  The global instance is g_1769a10.  Write
// ownership is tracked per job: the owner's job id (+0x28) and a job-local
// write counter (JLS key 0x411b938d0ff75ba6, kJobWriteCounterJlsId).  Write
// conversion only happens while m_lockWriteCount (+0x60) is non-zero.
// The "IdleProcess" (g_1769bb0.field_1b8) never takes the lock.  Around lock
// operations the code calls Process slot +0x30 on the processes involved and
// discards the result (reproduced as calls; role UNRESOLVED).
//
// Names from strings: ExitRead, DecrementJobLocalWriteCount,
// IncrementJobLocalWriteCount, DisableCriticalSections (assert function names),
// m_lock, m_lockWriteCount, kJobWriteCounterJlsId (assert expressions).  The
// class name is from the path [I].  Everything else is INFERRED.
// UNRESOLVED: the original passes (file, line, func) to ConvertReadToWriteLock;
// job-system.h declares it without arguments, so it is called without them.
#include <stddef.h>
#include <stdint.h>

#include "../../../shared/corelib/job/job-system.h"
#include "unk/nd-tu-statics.h"
#include "unk/process.h"

// job-mutex.cpp (TU 1482).
void sub_0c6cf00(Unk_JobRwLock* pLock);   // constructor
void sub_0c6cff0(Unk_JobRwLock* pLock);   // Destroy
void sub_0c6d040(Unk_JobRwLock* pLock);   // ReadLock
void sub_0c6d0f0(Unk_JobRwLock* pLock);   // ReadUnlock
void sub_0c6d1b0(Unk_JobRwLock* pLock);   // WriteUnlock
void sub_0c6d360(Unk_JobRwLock* pLock);   // ConvertWriteToReadLock
bool sub_0c6d4b0(Unk_JobRwLock* pLock);   // IsCurrentWriteLockOwner [N: assert expr]

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-critical-section.cpp";

static const U64 kJobWriteCounterJlsId = 0x411b938d0ff75ba6ULL;

struct ProcessCriticalSection
{
    volatile I64  field_00;          // +0x00 [V] cleared with xchg (lock word idiom)
    U64           pad_08;
    U64           field_10;          // +0x10 [V] cleared by the static initialiser
    U64           pad_18;
    U64           field_20;          // +0x20 [V] cleared by Init
    I64           m_ownerJobId;      // +0x28 [V] job holding the write lock, -1 none
    Unk_JobRwLock m_lock;            // +0x30 [N 'm_lock.IsCurrentWriteLockOwner()']
    U64           pad_58;
    volatile I64  m_lockWriteCount;  // +0x60 [N 'm_lockWriteCount.Get() > 0']

    void ExitRead(Process* p);
};
ProcessCriticalSection g_1769a10;

// Byte +0x24 of a process handle record: when clear, the process gets an extra
// slot +0x30 call before leaving the read lock.  Role UNRESOLVED.
static inline bool Unk_HandleFlag24(const Process* p)
{
    return ((const U8*)p->m_pHandle)[0x24] != 0;
}

// @func 0x00a75ff0 sym=_ZL11sub_0a75ff0PcmPKcz
// @func 0x00a760b0 sym=_ZL11sub_0a760b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a75ff0, sub_0a760b0)

// @func 0x00a761d0
// INFERRED: Init.
void sub_0a761d0(ProcessCriticalSection* cs)
{
    cs->field_20 = 0;
    __sync_lock_test_and_set(&cs->field_00, (I64)0);
    cs->m_lock.Initialize("", 0, "");
    __sync_lock_test_and_set(&cs->m_lockWriteCount, (I64)0);
    cs->m_ownerJobId = -1;
}

// @func 0x00a76210
// INFERRED: Shutdown.
void sub_0a76210(ProcessCriticalSection* cs)
{
    sub_0c6cff0(&cs->m_lock);
}

// @func 0x00a76220
// Empty (role UNRESOLVED).
void sub_0a76220(ProcessCriticalSection* cs)
{
}

// @func 0x00a76390
// Name: assert function name (lines 0x13e..0x146).  Returns the new job-local write
// count, -1 outside a job.
I64 DecrementJobLocalWriteCount()
{
    if (GetActiveJobId() <= 0)
        return -1;
    RECON_ASSERT(sub_0c68ce0(kJobWriteCounterJlsId), "ndjob::HasJobLocalStorage(kJobWriteCounterJlsId)",
                 s_file, "DecrementJobLocalWriteCount", 0x13e);
    U64 savedValue = (U64)-1;
    bool retval = sub_0c68f80(kJobWriteCounterJlsId, &savedValue);
    RECON_ASSERT(retval, "retval", s_file, "DecrementJobLocalWriteCount", 0x142);
    RECON_ASSERT(savedValue > 0, "savedValue > 0", s_file, "DecrementJobLocalWriteCount", 0x143);
    retval = sub_0c69030(kJobWriteCounterJlsId, savedValue - 1);
    RECON_ASSERT(retval, "retval", s_file, "DecrementJobLocalWriteCount", 0x146);
    return savedValue - 1;
}

// @func 0x00a767b0
// Name: assert function name (lines 0x129..0x131).  Returns the new count, -1
// outside a job.
I64 IncrementJobLocalWriteCount()
{
    if (GetActiveJobId() <= 0)
        return -1;
    if (!sub_0c68ce0(kJobWriteCounterJlsId)) {
        bool retval = AllocateJobLocalStorage(kJobWriteCounterJlsId);
        RECON_ASSERT(retval, "retval", s_file, "IncrementJobLocalWriteCount", 0x129);
    }
    U64 savedValue = (U64)-1;
    bool retval = sub_0c68f80(kJobWriteCounterJlsId, &savedValue);
    RECON_ASSERT(retval, "retval", s_file, "IncrementJobLocalWriteCount", 0x12e);
    retval = sub_0c69030(kJobWriteCounterJlsId, savedValue + 1);
    RECON_ASSERT(retval, "retval", s_file, "IncrementJobLocalWriteCount", 0x131);
    return savedValue + 1;
}

// @func 0x00a764f0
// Name: assert function name 'ExitRead' (line 0x79).  Inlined into several callers.
void ProcessCriticalSection::ExitRead(Process* p)
{
    if (p == NULL || g_1769bb0.field_1b8 == p)
        return;
    if (!Unk_HandleFlag24(p))
        p->vf_30();
    RECON_ASSERT(!sub_0c6d4b0(&m_lock), "!m_lock.IsCurrentWriteLockOwner()", s_file, "ExitRead", 0x79);
    sub_0c6d0f0(&m_lock);
}

// @func 0x00a76230
// INFERRED: switch the lock from the context process to `p`.  When `p` is the idle
// process the context process leaves its read (or write) section; otherwise `p`
// enters read mode when there is no context process.  (file, line, func) unused.
void sub_0a76230(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func)
{
    Process* ctx = GetContextProcess();
    Process* idle = g_1769bb0.field_1b8;
    const bool noCtx = ctx == NULL || ctx == idle;
    if (idle != p) {
        if (noCtx) {
            p->vf_30();
            sub_0c6d040(&cs->m_lock);
        } else {
            ctx->vf_30();
        }
        p->vf_30();
        return;
    }
    if (noCtx)
        return;
    if (sub_0c6d4b0(&cs->m_lock)) {
        if (DecrementJobLocalWriteCount() != 0)
            return;
        ctx->vf_30();
        cs->m_ownerJobId = -1;
        sub_0c6d360(&cs->m_lock);
        return;
    }
    ctx->vf_30();
    cs->ExitRead(ctx);
}

// @func 0x00a764e0
// INFERRED: forget the write owner.
void sub_0a764e0(ProcessCriticalSection* cs)
{
    cs->m_ownerJobId = -1;
}

// @func 0x00a76580
// INFERRED: may `p` convert to write mode now (not idle, not already the owner,
// writes enabled).
bool sub_0a76580(ProcessCriticalSection* cs, Process* p)
{
    if (p == NULL || g_1769bb0.field_1b8 == p)
        return false;
    if (cs->m_ownerJobId == GetActiveJobId())
        return false;
    return cs->m_lockWriteCount != 0;
}

// @func 0x00a765c0
// INFERRED: like sub_0a76230, but only a slot +0x30 call while this job owns the
// write lock.
void sub_0a765c0(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func)
{
    if (sub_0c6d4b0(&cs->m_lock)) {
        if (p)
            p->vf_30();
        return;
    }
    sub_0a76230(cs, p, file, line, func);
}

// @func 0x00a76640
// INFERRED: ExitRead unless this job owns the write lock.
void sub_0a76640(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func)
{
    if (sub_0c6d4b0(&cs->m_lock)) {
        if (p)
            p->vf_30();
        return;
    }
    cs->ExitRead(p);
}

// Shared body of the write conversions (inlined in the image).
static inline bool Unk_ConvertToWrite(ProcessCriticalSection* cs, Process* p)
{
    if (cs->m_ownerJobId == GetActiveJobId())
        return false;
    if (cs->m_lockWriteCount == 0)
        return false;
    p->vf_30();
    cs->m_lock.ConvertReadToWriteLock();
    cs->m_ownerJobId = GetActiveJobId();
    IncrementJobLocalWriteCount();
    p->vf_30();
    return true;
}

// @func 0x00a766f0
// INFERRED: convert `p`'s read lock to a write lock unless `p` is `pOther`, NULL or
// the idle process.
void sub_0a766f0(ProcessCriticalSection* cs, Process* p, Process* pOther, const char* file, int line,
                 const char* func)
{
    if (p == pOther || p == NULL || g_1769bb0.field_1b8 == p)
        return;
    Unk_ConvertToWrite(cs, p);
}

// @func 0x00a767a0
// INFERRED: set the write owner.
void sub_0a767a0(ProcessCriticalSection* cs, I64 jobId)
{
    cs->m_ownerJobId = jobId;
}

// @func 0x00a768d0
// INFERRED: convert to write mode; true when converted.
bool sub_0a768d0(ProcessCriticalSection* cs, Process* p, const char* file, int line, const char* func)
{
    if (p == NULL || g_1769bb0.field_1b8 == p)
        return false;
    return Unk_ConvertToWrite(cs, p);
}

// @func 0x00a76970
// INFERRED: leave write mode (back to read mode when the job-local count drops to 0).
void sub_0a76970(ProcessCriticalSection* cs)
{
    Process* ctx = GetContextProcess();
    const I64 n = DecrementJobLocalWriteCount();
    ctx->vf_30();
    if (n == 0)
        sub_0c6d360(&cs->m_lock);
    cs->m_ownerJobId = -1;
    ctx->vf_30();
}

// @func 0x00a769c0
// INFERRED: enable write conversions (counted); returns the new count.
I64 sub_0a769c0(ProcessCriticalSection* cs, const char* file, int line, const char* func)
{
    __sync_fetch_and_add(&cs->m_lockWriteCount, 1);
    return cs->m_lockWriteCount;
}

// @func 0x00a769d0
// Name: assert function name 'DisableCriticalSections' (line 0x103, message
// 'Lock critical section write underflow!').  Releases a write lock this job owns.
I64 DisableCriticalSections(ProcessCriticalSection* cs, const char* file, int line, const char* func)
{
    RECON_ASSERTF(cs->m_lockWriteCount > 0, "m_lockWriteCount.Get() > 0", s_file, "DisableCriticalSections",
                  0x103, "Lock critical section write underflow!");
    __sync_fetch_and_sub(&cs->m_lockWriteCount, 1);
    if (sub_0c6d4b0(&cs->m_lock)) {
        cs->m_ownerJobId = -1;
        sub_0c6d1b0(&cs->m_lock);
    }
    return cs->m_lockWriteCount;
}

// Scoped write lock on g_1769a10 (constructors 0xa76a80 / 0xa76b30, destructor
// 0xa76c10).  Name UNRESOLVED.
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;   // +0x00 [V]
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);
    Unk_ScopedProcessWriteLock(Unk_ProcessHandleRec* pRec, U32 id, const char* file, int line, const char* func);
    ~Unk_ScopedProcessWriteLock();
};

// @func 0x00a76a80 sym=_ZN26Unk_ScopedProcessWriteLockC2EPKciS1_
// INFERRED: take the write lock for the context process (74 callers).
Unk_ScopedProcessWriteLock::Unk_ScopedProcessWriteLock(const char* file, int line, const char* func)
{
    Process* ctx = GetContextProcess();
    bool r = false;
    if (ctx && g_1769bb0.field_1b8 != ctx)
        r = Unk_ConvertToWrite(&g_1769a10, ctx);
    m_locked = r;
}

// @func 0x00a76b30 sym=_ZN26Unk_ScopedProcessWriteLockC2EP20Unk_ProcessHandleRecjPKciS3_
// INFERRED: same, skipped when the context process is the given handle (the
// caller is already inside that process).
Unk_ScopedProcessWriteLock::Unk_ScopedProcessWriteLock(Unk_ProcessHandleRec* pRec, U32 id, const char* file,
                                                       int line, const char* func)
{
    Process* ctx = GetContextProcess();
    Unk_ProcessHandleRec* ctxRec = NULL;
    U32 ctxId = 0;
    if (ctx) {
        ctxRec = ctx->m_pHandle;
        ctxId = ctx->field_8c;
    }
    if (ctxRec == pRec && ctxId == id) {
        m_locked = false;
        return;
    }
    bool r = false;
    if (ctx && g_1769bb0.field_1b8 != ctx)
        r = Unk_ConvertToWrite(&g_1769a10, ctx);
    m_locked = r;
}

// @func 0x00a76c10 sym=_ZN26Unk_ScopedProcessWriteLockD2Ev
// INFERRED: leave write mode when the constructor took it (75 callers).
Unk_ScopedProcessWriteLock::~Unk_ScopedProcessWriteLock()
{
    if (!m_locked)
        return;
    Process* ctx = GetContextProcess();
    const I64 n = DecrementJobLocalWriteCount();
    ctx->vf_30();
    if (n == 0)
        sub_0c6d360(&g_1769a10.m_lock);
    g_1769a10.m_ownerJobId = -1;
    ctx->vf_30();
}

// @func 0x00a76c70
// Static initialiser of the TU: constructs g_1769a10's lock word and job lock.
// Written as a function, see processlist.cpp sub_0a6e9f0.
void sub_0a76c70(void)
{
    __sync_lock_test_and_set(&g_1769a10.field_00, (I64)0);
    g_1769a10.field_10 = 0;
    sub_0c6cf00(&g_1769a10.m_lock);
}
