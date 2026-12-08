// thread-ps4.h
//
// Declarations for src/shared/corelib/system/platform/thread-ps4.cpp (TU 1518).
// NOT an original header: the image references '.\corelib/system/platform/thread.h'
// (assert file string of the inlined Thread / Fiber / FiberContext constructors in
// job-system.cpp); its contents are not recoverable.
//
// Prototypes repeated in unk/startup.h and unk/memory.h (sub_0c82380,
// sub_0c82390, sub_0c823f0) are kept identical to those.
#ifndef RECON_CORELIB_SYSTEM_PLATFORM_THREAD_PS4_H
#define RECON_CORELIB_SYSTEM_PLATFORM_THREAD_PS4_H

#include "sce-kernel-pilot.h"

// Thread handle.  Name 'Thread' is the function string of the inlined
// constructor's alignment assert (thread.h line 0x88, 'IsPointerAligned(this,
// kAlign16)').  16 bytes, returned by value in rdx:rax.
struct alignas(16) Unk_Thread
{
    ScePthread field_00;   // +0x00  native thread ('nativeThread' in Join's assert)
    U32        field_08;   // +0x08  flags: bit 0 = joinable ('joinable' in Join's assert)
    U32        pad_0c;     // +0x0c  zeroed by every producer
};

// Thread creation attributes.  'pAttr->m_cpuAffinity' is assert text in
// CreateThread; the other member names are UNRESOLVED.  52 bytes used.
struct Unk_ThreadAttr
{
    U64  field_00;       // +0x00  stack size
    I32  field_08;       // +0x08  priority (sched param and scePthreadSetprio)
    U32  m_cpuAffinity;  // +0x0c  CPU mask; values above 0x3f are masked with 0x3f
    U32  field_10;       // +0x10  flags: bit 0 = joinable (detach state = !bit0)
    char field_14[32];   // +0x14  thread name
};

// Fiber handle.  Name 'Fiber' from the inlined constructor's alignment assert
// (thread.h line 0xd1).  16 bytes, returned by value in rdx:rax.
struct alignas(16) Unk_Fiber
{
    SceFiber* field_00;  // +0x00  'pNativeFiberContext' in the asserts
    U64       field_08;  // +0x08  always 0 when produced by this TU
};

// Storage handed to CreateFiber.  Name 'FiberContext' from the inlined
// constructor's alignment assert (thread.h line 0xc3, kAlign128).  0x280 bytes
// (job-system.cpp clears and strides them by 0x280).
struct alignas(128) Unk_FiberContext
{
    U8 field_000[0x280];
};

typedef void* (*Unk_ThreadEntry)(void* arg);

U64        sub_0c81ff0(U64 value);                         // 0xc81ff0  returns its argument
U64        sub_0c82000(U64 value);                         // 0xc82000  returns its argument
U64        sub_0c82010(U64 value);                         // 0xc82010  returns its argument
void       sub_0c82020(void);                              // 0xc82020  (recon-a)
U64        sub_0c82060(void);                              // 0xc82060  INFERRED: create TLS slot, returns 0
void       sub_0c82070(void);                              // 0xc82070  (recon-a)
void       sub_0c82080(U64 key);                           // 0xc82080  INFERRED: destroy TLS slot (no-op)
bool       sub_0c82090(const Unk_Thread* pThread);         // 0xc82090  INFERRED: thread handle valid
void       Join(Unk_Thread* pThread);                      // 0xc820a0
bool       sub_0c821a0(const Unk_Thread* a, const Unk_Thread* b); // 0xc821a0  scePthreadEqual != 0
bool       sub_0c821c0(const Unk_Thread* a, const Unk_Thread* b); // 0xc821c0  scePthreadEqual == 0
Unk_Thread GetCurrent(void);                               // 0xc821e0
uint64_t   sub_0c82380(uint64_t value);                    // 0xc82380  INFERRED: TLS get (returns its argument)
void       sub_0c82390(uint64_t* slot, uint64_t value);    // 0xc82390  INFERRED: TLS set
ScePthread sub_0c823a0(const Unk_Thread* pThread);         // 0xc823a0  native handle getter
int        sub_0c823b0(const Unk_Thread* pThread, int prio); // 0xc823b0  scePthreadSetprio
void       sub_0c823c0(void* value);                       // 0xc823c0  INFERRED: exit current thread
                                                           // (not declared noreturn: callers emit code after the call)
int        sub_0c823e0(U32 seconds);                       // 0xc823e0  INFERRED: sleep seconds
void       sub_0c823f0(uint32_t ms);                       // 0xc823f0  'Thread::SleepMs' (curated, inferred)
int        sub_0c82400(void);                              // 0xc82400  scePthreadYield thunk
Unk_Thread CreateThread(const Unk_ThreadAttr* pAttr, Unk_ThreadEntry entry, void* arg); // 0xc82410
void       sub_0c82720(Unk_Thread* pThread);               // 0xc82720  INFERRED: clear handle
SceKernelCpumask ThreadGetAffinity(const Unk_Thread* pThread);               // 0xc82730
void       ThreadSetAffinity(const Unk_Thread* pThread, SceKernelCpumask affinityMask); // 0xc82790
bool       sub_0c82820(const Unk_Fiber* pFiber);           // 0xc82820  INFERRED: fiber handle valid
bool       sub_0c82830(const Unk_Fiber* a, const Unk_Fiber* b); // 0xc82830  ==
bool       sub_0c82840(const Unk_Fiber* a, const Unk_Fiber* b); // 0xc82840  !=
void       StartFiberExecution(const Unk_Fiber* pFiber);   // 0xc82850
void       StopFiberExecution(void);                       // 0xc828b0
Unk_Fiber  GetCurrentFiber(void);                          // 0xc82910
void       SwitchToFiber(const Unk_Fiber* pFiber);         // 0xc829b0
Unk_Fiber  CreateFiber(Unk_FiberContext* pContext, SceFiberEntry entry, void* pStackMem,
                       U64 stackSize, U64 arg);            // 0xc82a50
void       ReleaseFiber(const Unk_Fiber* pFiber);          // 0xc82ba0
void       RenameFiber(const Unk_Fiber* pFiber, const char* name); // 0xc82bf0

#endif // RECON_CORELIB_SYSTEM_PLATFORM_THREAD_PS4_H
