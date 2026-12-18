// thread-ps4.cpp
//
// TU 1518, 34 functions, 0x00c81ff0 .. 0x00c82d03.
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/thread-ps4.cpp
//
// Threads (scePthread*), thread-local-slot helpers, sleeping and fibers
// (sceFiber*).  sub_0c82020 and sub_0c82070 were reconstructed by recon-a
// (startup pilot); the rest by recon-c.
//
// Naming: Join, GetCurrent, CreateThread, ThreadGetAffinity, ThreadSetAffinity,
// StartFiberExecution, StopFiberExecution, GetCurrentFiber, SwitchToFiber,
// CreateFiber, ReleaseFiber, RenameFiber are assert function-name strings;
// 'Thread::SleepMs' is a curated (inferred) name kept as sub_0c823f0 here to stay
// identical with the declarations other agents use.  Everything else keeps its
// sub_ name; roles are INFERRED in the comments.
//
// Thread-local caches of GetCurrent: tls_m0a8 (native handle) and tls_m0a0
// (flags), declared in unk/startup.h.
#include "unk/startup.h"
#include "thread-ps4.h"

#include <stdio.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/thread-ps4.cpp";

// @func 0x00c81ff0
// `mov rax, rdi ; ret`.  No callers.  UNRESOLVED: identity and types.
U64 sub_0c81ff0(U64 value)
{
    return value;
}

// @func 0x00c82000
// `mov rax, rdi ; ret`.  No callers.  UNRESOLVED: identity and types.
U64 sub_0c82000(U64 value)
{
    return value;
}

// @func 0x00c82010
// `mov rax, rdi ; ret`.  One caller (sub_0c89380, job-scheduling.cpp).
// UNRESOLVED: identity and types.
U64 sub_0c82010(U64 value)
{
    return value;
}

// @func 0x00c82020
// First call made by SystemInit: zeroes two thread-local 8-byte slots of the
// calling (main) thread.  Original name UNRESOLVED.
// recon-c: these are the two caches written by GetCurrent (native handle,
// flags), so this resets the main thread's cached identity.
void sub_0c82020(void)
{
    tls_m0a8 = 0;
    tls_m0a0 = 0;
}

// @func 0x00c82060
// `xor eax, eax ; ret`.  INFERRED role: create a thread-local slot and return
// its key.  Every caller (sub_0c89b80, sub_0c89e40, ...) stores the result into
// a `__thread` variable, and the matching set/get helpers below ignore the key,
// so on this platform the "key" is the variable itself and creation returns 0.
U64 sub_0c82060(void)
{
    return 0;
}

// @func 0x00c82070
// Empty function (single 'ret').  Last call made by main on the success path.
// Original name UNRESOLVED.
void sub_0c82070(void)
{
}

// @func 0x00c82080
// Single 'ret'.  INFERRED role: destroy a thread-local slot (tail-called by the
// eight slot "destroy" helpers in TUs 1530-1535 with the stored key).
void sub_0c82080(U64 key)
{
    (void)key;
}

// @func 0x00c82090
// `cmp qword [rdi],0 ; setne al`.  INFERRED role: thread handle is valid.
// Called after CreateThread by 46 functions.
bool sub_0c82090(const Unk_Thread* pThread)
{
    return pThread->field_00 != NULL;
}

// @func 0x00c820a0
// Name: assert function-name string 'Join'.
void Join(Unk_Thread* pThread)
{
    RECON_ASSERTF((pThread->field_08 & 1) != 0, "joinable", s_file, "Join", 0x7d,
                  "Attempted to join a non-joinable thread!");

    const ScePthread nativeThread = pThread->field_00;
    RECON_ASSERT(nativeThread != NULL, "nativeThread", s_file, "Join", 0x80);

    void* pValue = NULL;                                   // [rbp-0x18]
    const int err = scePthreadJoin(nativeThread, &pValue);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "Join", 0x83);
}

// @func 0x00c821a0
// scePthreadEqual(a, b) != 0.  No callers.  INFERRED: operator==.
bool sub_0c821a0(const Unk_Thread* a, const Unk_Thread* b)
{
    return scePthreadEqual(a->field_00, b->field_00) != 0;
}

// @func 0x00c821c0
// scePthreadEqual(a, b) == 0.  No callers.  INFERRED: operator!=.
bool sub_0c821c0(const Unk_Thread* a, const Unk_Thread* b)
{
    return scePthreadEqual(a->field_00, b->field_00) == 0;
}

// @func 0x00c821e0
// Name: assert function-name string 'GetCurrent'.
// Returns a handle for the calling thread.  The first call on a thread asks the
// kernel for its attributes and caches (handle, flags) in two TLS slots.
// UNRESOLVED: flags bit 0 is set when the detach state is NON-zero, i.e. it
// marks a DETACHED thread as joinable (CreateThread uses bit 0 = joinable and
// detach state = !bit0).  The code is reproduced as compiled; whether the
// original intended this cannot be decided from the image.
Unk_Thread GetCurrent(void)
{
    ScePthread self = (ScePthread)tls_m0a8;
    U32 flags;
    if (self != NULL)
    {
        flags = (U32)tls_m0a0;                             // dword load of the qword slot
    }
    else
    {
        self = scePthreadSelf();

        ScePthreadAttr attr;                               // [rbp-0x28]
        int err = scePthreadAttrInit(&attr);
        RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "GetCurrent", 0xa6);

        err = scePthreadAttrGet(self, &attr);
        RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "GetCurrent", 0xa9);

        int detachState = 0;                               // [rbp-0x2c]
        err = scePthreadAttrGetdetachstate(&attr, &detachState);
        RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "GetCurrent", 0xad);

        err = scePthreadAttrDestroy(&attr);
        RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "GetCurrent", 0xb0);

        flags = (detachState != 0) ? 1u : 0u;
        tls_m0a8 = (uint64_t)self;
        tls_m0a0 = flags;
    }

    Unk_Thread result = {};                                // 16-byte clear, then the two fields
    result.field_00 = self;
    result.field_08 = flags;
    return result;
}

// @func 0x00c82380
// `mov rax, rdi ; ret`.  INFERRED role: read a thread-local slot (the value of
// the `__thread` variable is passed in; tail-called by the slot "get" helpers).
uint64_t sub_0c82380(uint64_t value)
{
    return value;
}

// @func 0x00c82390
// `mov [rdi], rsi ; ret`.  INFERRED role: write a thread-local slot.
void sub_0c82390(uint64_t* slot, uint64_t value)
{
    *slot = value;
}

// @func 0x00c823a0
// `mov rax, [rdi] ; ret`.  300 callers, all of them call GetCurrent first and
// pass the returned handle.  INFERRED role: native handle getter.
ScePthread sub_0c823a0(const Unk_Thread* pThread)
{
    return pThread->field_00;
}

// @func 0x00c823b0
// Tail call of scePthreadSetprio(native, prio).  Two callers (job power-save
// switch, sub_083d1a0).  INFERRED role: set thread priority.
int sub_0c823b0(const Unk_Thread* pThread, int prio)
{
    return scePthreadSetprio(pThread->field_00, prio);
}

// @func 0x00c823c0
// Stores the argument in a stack slot and passes the slot's ADDRESS to
// scePthreadExit (noreturn, followed by ud2).  48 callers, the job workers pass
// 0.  INFERRED role: exit the calling thread.
void sub_0c823c0(void* value)
{
    void* slot = value;                                    // [rbp-8]
    scePthreadExit(&slot);
}

// @func 0x00c823e0
// sceKernelUsleep(seconds * 1000000) as a tail call.  INFERRED: sleep seconds.
int sub_0c823e0(U32 seconds)
{
    return sceKernelUsleep(seconds * 0xf4240);
}

// @func 0x00c823f0
// sceKernelUsleep(ms * 1000) as a tail call.  Curated name 'Thread::SleepMs'
// (inferred, 631 callers).  Return type: the callee's int is passed through by
// the tail call; every declaration in the tree uses void, kept here.
void sub_0c823f0(uint32_t ms)
{
    sceKernelUsleep(ms * 0x3e8);
}

// @func 0x00c82400
// 5-byte thunk: jmp scePthreadYield.  INFERRED role: yield.
int sub_0c82400(void)
{
    return scePthreadYield();
}

// @func 0x00c82410
// Name: assert function-name string 'CreateThread'.
// Every kernel result is asserted except scePthreadSetprio's.
// UNRESOLVED: SDK names of policy 3 and inherit-sched 0.
Unk_Thread CreateThread(const Unk_ThreadAttr* pAttr, Unk_ThreadEntry entry, void* arg)
{
    ScePthreadAttr attr;                                   // [rbp-0x38]
    int err = scePthreadAttrInit(&attr);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0xec);

    // mov eax,[rbx+0x10] ; andn esi, eax, 1
    err = scePthreadAttrSetdetachstate(&attr, (int)(~pAttr->field_10 & 1));
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0xf1);

    err = scePthreadAttrSetstacksize(&attr, pAttr->field_00);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0xf5);

    err = scePthreadAttrSetinheritsched(&attr, 0);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0xf9);

    err = scePthreadAttrSetschedpolicy(&attr, 3);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0xfd);

    SceKernelSchedParam param;                             // [rbp-0x40]
    param.sched_priority = pAttr->field_08;
    err = scePthreadAttrSetschedparam(&attr, &param);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0x102);

    RECON_ASSERT(pAttr->m_cpuAffinity > 0, "pAttr->m_cpuAffinity > 0", s_file, "CreateThread", 0x105);

    // mov ecx,eax ; and ecx,0x3f ; cmp eax,0x3f ; cmovbe ecx,eax
    // INFERRED: 0x3f is ndjob::kAffinityMask_AllReal (see ThreadSetAffinity).
    const U32 affinity = pAttr->m_cpuAffinity;
    err = scePthreadAttrSetaffinity(&attr, (affinity > 0x3f) ? (affinity & 0x3f) : affinity);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0x109);

    ScePthread thread;                                     // [rbp-0x48]
    err = scePthreadCreate(&thread, &attr, entry, arg, pAttr->field_14);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0x115);

    err = scePthreadAttrDestroy(&attr);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateThread", 0x118);

    scePthreadSetprio(thread, pAttr->field_08);            // result ignored

    Unk_Thread result = {};
    result.field_00 = thread;
    result.field_08 = pAttr->field_10;                     // whole flags word copied
    return result;
}

// @func 0x00c82720
// Stores 0 to the qword at +0 and the dword at +8.  16 callers (the job system
// calls it for every worker after joining).  INFERRED role: reset a Thread
// handle (constructor or destructor body).
void sub_0c82720(Unk_Thread* pThread)
{
    pThread->field_00 = NULL;
    pThread->field_08 = 0;
}

// @func 0x00c82730
// Name: assert function-name string 'ThreadGetAffinity'.  No callers.
SceKernelCpumask ThreadGetAffinity(const Unk_Thread* pThread)
{
    SceKernelCpumask mask;                                 // [rbp-8], not initialised
    const int ret = scePthreadGetaffinity(pThread->field_00, &mask);
    RECON_ASSERT(ret == SCE_OK, "ret == SCE_OK", s_file, "ThreadGetAffinity", 0x142);
    return mask;
}

// @func 0x00c82790
// Name: assert function-name string 'ThreadSetAffinity'.  No callers.
// 'ndjob::kAffinityMask_AllReal' is tested as `test bl, 0x3f`, so its value is 0x3f
// (six cores).
void ThreadSetAffinity(const Unk_Thread* pThread, SceKernelCpumask affinityMask)
{
    RECON_ASSERT((affinityMask & 0x3f) != 0, "affinityMask & ndjob::kAffinityMask_AllReal",
                 s_file, "ThreadSetAffinity", 0x149);
    const int ret = scePthreadSetaffinity(pThread->field_00, affinityMask);
    RECON_ASSERT(ret == SCE_OK, "ret == SCE_OK", s_file, "ThreadSetAffinity", 0x14d);
}

// @func 0x00c82820
// `cmp qword [rdi],0 ; setne al`.  No callers.  Placed among the fiber
// functions, hence INFERRED: fiber handle valid.
bool sub_0c82820(const Unk_Fiber* pFiber)
{
    return pFiber->field_00 != NULL;
}

// @func 0x00c82830
// Compares the first qwords for equality.  No callers.  INFERRED: Fiber ==.
bool sub_0c82830(const Unk_Fiber* a, const Unk_Fiber* b)
{
    return a->field_00 == b->field_00;
}

// @func 0x00c82840
// Compares the first qwords for inequality.  No callers.  INFERRED: Fiber !=.
bool sub_0c82840(const Unk_Fiber* a, const Unk_Fiber* b)
{
    return a->field_00 != b->field_00;
}

// @func 0x00c82850
// Name: assert function-name string 'StartFiberExecution'.
// Runs the fiber on the calling thread (sceFiberRun) until it returns control.
void StartFiberExecution(const Unk_Fiber* pFiber)
{
    SceFiber* pNativeFiberContext = pFiber->field_00;
    U64 argOnReturn = 0;                                   // [rbp-8]
    const int retval = sceFiberRun(pNativeFiberContext, 0, &argOnReturn);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "StartFiberExecution", 0x188);
}

// @func 0x00c828b0
// Name: assert function-name string 'StopFiberExecution'.
// Returns from the current fiber to the thread that ran it.
void StopFiberExecution(void)
{
    U64 argOnRun = 0;                                      // [rbp-8]
    const int retval = sceFiberReturnToThread(0, &argOnRun);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "StopFiberExecution", 0x192);
}

// @func 0x00c82910
// Name: assert function-name string 'GetCurrentFiber'.
Unk_Fiber GetCurrentFiber(void)
{
    SceFiber* pNativeFiberContext = NULL;                  // [rbp-8]
    const int retval = sceFiberGetSelf(&pNativeFiberContext);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "GetCurrentFiber", 0x19a);
    RECON_ASSERT(pNativeFiberContext != NULL, "pNativeFiberContext", s_file, "GetCurrentFiber", 0x19b);

    Unk_Fiber result;
    result.field_00 = pNativeFiberContext;
    result.field_08 = 0;                                   // xor edx, edx
    return result;
}

// @func 0x00c829b0
// Name: assert function-name string 'SwitchToFiber'.
void SwitchToFiber(const Unk_Fiber* pFiber)
{
    SceFiber* const pNativeFiberContext = pFiber->field_00;
    RECON_ASSERT(pNativeFiberContext != NULL, "pNativeFiberContext", s_file, "SwitchToFiber", 0x1a9);

    U64 argOnRun = 0;                                      // [rbp-0x10]
    const int retval = sceFiberSwitch(pNativeFiberContext, 0, &argOnRun);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "SwitchToFiber", 0x1ae);
}

// @func 0x00c82a50
// Name: assert function-name string 'CreateFiber'.
// The fiber is named "NdJob Fiber (<stack KiB> KiB)" (31 characters at most);
// build version argument 0x4000000.
Unk_Fiber CreateFiber(Unk_FiberContext* pContext, SceFiberEntry entry, void* pStackMem,
                      U64 stackSize, U64 arg)
{
    RECON_ASSERT(pStackMem != NULL, "pStackMem", s_file, "CreateFiber", 0x1b5);

    SceFiberOptParam optParam;                             // [rbp-0xa8]
    int retval = sceFiberOptParamInitialize(&optParam);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "CreateFiber", 0x1b9);

    char name[32];                                         // [rbp-0xd0]
    snprintf(name, 0x1f, "NdJob Fiber (%u KiB)", (U32)(stackSize >> 10));   // shr rcx,0xa (full 64-bit passed)
    name[31] = 0;

    retval = _sceFiberInitializeImpl((SceFiber*)pContext, name, entry, arg, pStackMem, stackSize,
                                     &optParam, 0x4000000);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "CreateFiber", 0x1c1);

    Unk_Fiber result;
    result.field_00 = (SceFiber*)pContext;
    result.field_08 = 0;                                   // xor edx, edx
    return result;
}

// @func 0x00c82ba0
// Name: assert function-name string 'ReleaseFiber'.
void ReleaseFiber(const Unk_Fiber* pFiber)
{
    const int retval = sceFiberFinalize(pFiber->field_00);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "ReleaseFiber", 0x1d0);
}

// @func 0x00c82bf0
// Name: assert function-name string 'RenameFiber'.  No callers.
// New name = `name` cut so that "<name> (<stack KiB> KiB)" fits 31 characters.
void RenameFiber(const Unk_Fiber* pFiber, const char* name)
{
    SceFiber* const pNative = pFiber->field_00;

    SceFiberInfo info;                                     // [rbp-0xa0]
    info.size = 0x80;
    int retval = sceFiberGetInfo(pNative, &info);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "RenameFiber", 0x1db);

    char suffix[32];                                       // [rbp-0xc0]
    snprintf(suffix, 0x20, " (%u KiB)", (U32)(info.sizeContext >> 10));

    char newName[32];                                      // [rbp-0xe0]
    // The precision goes to the varargs as the full 64-bit size_t difference (sub rcx, rax).
    snprintf(newName, 0x20, "%.*s%s", 0x1f - strlen(suffix), name, suffix);

    retval = sceFiberRename(pNative, newName);
    RECON_ASSERT(retval == SCE_OK, "retval == SCE_OK", s_file, "RenameFiber", 0x1e6);
}
