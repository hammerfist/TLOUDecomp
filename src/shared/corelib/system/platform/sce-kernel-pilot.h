// sce-kernel-pilot.h
//
// Provisional declarations of the libkernel imports used by mutex-ps4.cpp and
// semaphore-ps4.cpp.  NOT an original header: the game was built against the
// platform SDK headers, which are not part of this repository.
//
// Import names are `nid-hash` evidence (see `tlou.py sql` on imports/nid_names):
//
//   plt 0x1086430  tn3VlD0hG60  scePthreadMutexUnlock
//   plt 0x1087500  2Of0f+3mhhE  scePthreadMutexDestroy
//   plt 0x1087510  cmo1RIYva9o  scePthreadMutexInit
//   plt 0x1087520  9UK1vLZQft4  scePthreadMutexLock
//   plt 0x1087530  IafI2PxcPnQ  scePthreadMutexTimedlock
//   plt 0x1087540  upoVrzMHFeE  scePthreadMutexTrylock
//   plt 0x1087550  smWEktiyyG0  scePthreadMutexattrDestroy
//   plt 0x1087560  F8bUHwAG284  scePthreadMutexattrInit
//   plt 0x1087570  1FGvU0i9saQ  scePthreadMutexattrSetprotocol
//   plt 0x1087580  iMp8QpE+XO4  scePthreadMutexattrSettype
//   plt 0x10877d0  188x57JYp0g  sceKernelCreateSema
//   plt 0x10877e0  R1Jvn8bSCW8  sceKernelDeleteSema
//   plt 0x10877f0  12wOHk8ywb0  sceKernelPollSema
//   plt 0x1087800  4czppHBiriw  sceKernelSignalSema
//   plt 0x1087810  Zxa0VhQVTsk  sceKernelWaitSema
//
// The prototypes are INFERRED: argument count and width are what the call sites
// in TU 1516 / TU 1519 set up; the parameter types are the conventional ones for
// these functions and have not been checked against an SDK.
#ifndef RECON_CORELIB_SYSTEM_PLATFORM_SCE_KERNEL_PILOT_H
#define RECON_CORELIB_SYSTEM_PLATFORM_SCE_KERNEL_PILOT_H

#include "../../corelib-pilot-externs.h"

extern "C" {

// Opaque, pointer-sized handles (the callers reserve 8 bytes for each).
typedef struct Unk_ScePthreadMutexOpaque*     ScePthreadMutex;
typedef struct Unk_ScePthreadMutexattrOpaque* ScePthreadMutexattr;
typedef struct Unk_SceKernelSemaOpaque*       SceKernelSema;
typedef U32                                   SceKernelUseconds;

int scePthreadMutexInit(ScePthreadMutex* pMutex, const ScePthreadMutexattr* pAttr, const char* name);
int scePthreadMutexDestroy(ScePthreadMutex* pMutex);
int scePthreadMutexLock(ScePthreadMutex* pMutex);
int scePthreadMutexTimedlock(ScePthreadMutex* pMutex, SceKernelUseconds usec);
int scePthreadMutexTrylock(ScePthreadMutex* pMutex);
int scePthreadMutexUnlock(ScePthreadMutex* pMutex);
int scePthreadMutexattrInit(ScePthreadMutexattr* pAttr);
int scePthreadMutexattrDestroy(ScePthreadMutexattr* pAttr);
int scePthreadMutexattrSettype(ScePthreadMutexattr* pAttr, int type);
int scePthreadMutexattrSetprotocol(ScePthreadMutexattr* pAttr, int protocol);

int sceKernelCreateSema(SceKernelSema* pSema, const char* name, U32 attr, int initCount,
                        int maxCount, const void* pOptParam);
int sceKernelDeleteSema(SceKernelSema sema);
int sceKernelPollSema(SceKernelSema sema, int needCount);
int sceKernelSignalSema(SceKernelSema sema, int signalCount);
int sceKernelWaitSema(SceKernelSema sema, int needCount, SceKernelUseconds* pTimeout);

} // extern "C"

// ---------------------------------------------------------------------------
// Added by recon-c for condition-variable-ps4.cpp (TU 1517) and thread-ps4.cpp
// (TU 1518).  Names are nid-hash verified (plt addresses below); prototypes are
// INFERRED from the call sites (argument registers and widths) and the
// conventional SDK shapes.
//
//   0x1087170 sceKernelUsleep            0x1087590..0x1087600 scePthreadCond*/Condattr*
//   0x10876a0..0x10877c0 scePthread*     0x1087610..0x1087690 (_)sceFiber*
// ---------------------------------------------------------------------------
extern "C" {

typedef struct Unk_ScePthreadOpaque*         ScePthread;
typedef struct Unk_ScePthreadAttrOpaque*     ScePthreadAttr;
typedef struct Unk_ScePthreadCondOpaque*     ScePthreadCond;
typedef struct Unk_ScePthreadCondattrOpaque* ScePthreadCondattr;
typedef U64                                  SceKernelCpumask;
typedef struct { int sched_priority; }       SceKernelSchedParam;   // 4 bytes at the call site
typedef void* (*ScePthreadEntry)(void* arg);

int  sceKernelUsleep(SceKernelUseconds usec);

int  scePthreadCondInit(ScePthreadCond* pCond, const ScePthreadCondattr* pAttr, const char* name);
int  scePthreadCondDestroy(ScePthreadCond* pCond);
int  scePthreadCondWait(ScePthreadCond* pCond, ScePthreadMutex* pMutex);
int  scePthreadCondTimedwait(ScePthreadCond* pCond, ScePthreadMutex* pMutex, SceKernelUseconds usec);
int  scePthreadCondSignal(ScePthreadCond* pCond);
int  scePthreadCondBroadcast(ScePthreadCond* pCond);
int  scePthreadCondattrInit(ScePthreadCondattr* pAttr);
int  scePthreadCondattrDestroy(ScePthreadCondattr* pAttr);

int  scePthreadAttrInit(ScePthreadAttr* pAttr);
int  scePthreadAttrDestroy(ScePthreadAttr* pAttr);
int  scePthreadAttrGet(ScePthread thread, ScePthreadAttr* pAttr);
int  scePthreadAttrGetdetachstate(const ScePthreadAttr* pAttr, int* pState);
int  scePthreadAttrSetdetachstate(ScePthreadAttr* pAttr, int state);
int  scePthreadAttrSetstacksize(ScePthreadAttr* pAttr, size_t size);
int  scePthreadAttrSetinheritsched(ScePthreadAttr* pAttr, int inherit);
int  scePthreadAttrSetschedpolicy(ScePthreadAttr* pAttr, int policy);
int  scePthreadAttrSetschedparam(ScePthreadAttr* pAttr, const SceKernelSchedParam* pParam);
int  scePthreadAttrSetaffinity(ScePthreadAttr* pAttr, SceKernelCpumask mask);
int  scePthreadCreate(ScePthread* pThread, const ScePthreadAttr* pAttr, ScePthreadEntry entry,
                      void* arg, const char* name);
int  scePthreadJoin(ScePthread thread, void** pValue);
int  scePthreadEqual(ScePthread a, ScePthread b);
ScePthread scePthreadSelf(void);
int  scePthreadSetprio(ScePthread thread, int prio);
int  scePthreadGetaffinity(ScePthread thread, SceKernelCpumask* pMask);
int  scePthreadSetaffinity(ScePthread thread, SceKernelCpumask mask);
void scePthreadExit(void* value) __attribute__((noreturn));
int  scePthreadYield(void);

// SceFiber: opaque storage written by the library; callers here keep it at the
// start of a 0x280-byte, 128-aligned block ('FiberContext' in thread.h).
struct SceFiber;
typedef void (*SceFiberEntry)(U64 argOnInitialize, U64 argOnRun);
struct SceFiberOptParam { U8 data[0x80]; };          // 0x80 bytes reserved by CreateFiber (INFERRED size)
struct SceFiberInfo                                  // size field 0x80 set by RenameFiber
{
    U64           size;              // +0x00
    SceFiberEntry entry;             // +0x08
    U64           argOnInitialize;   // +0x10
    void*         addrContext;       // +0x18
    U64           sizeContext;       // +0x20  read by RenameFiber
    char          name[32];          // +0x28
    U64           sizeContextMargin; // +0x48
    U8            pad_50[0x30];
};

int _sceFiberInitializeImpl(SceFiber* fiber, const char* name, SceFiberEntry entry,
                            U64 argOnInitialize, void* addrContext, U64 sizeContext,
                            const SceFiberOptParam* optParam, U32 buildVersion);
int sceFiberOptParamInitialize(SceFiberOptParam* optParam);
int sceFiberFinalize(SceFiber* fiber);
int sceFiberRun(SceFiber* fiber, U64 argOnRunTo, U64* argOnReturn);
int sceFiberSwitch(SceFiber* fiber, U64 argOnRunTo, U64* argOnRun);
int sceFiberGetSelf(SceFiber** fiber);
int sceFiberReturnToThread(U64 argOnReturn, U64* argOnRun);
int sceFiberGetInfo(SceFiber* fiber, SceFiberInfo* info);
int sceFiberRename(SceFiber* fiber, const char* name);

} // extern "C"

// Error codes.  The NAMES are string-evidence (they are spelled in the assert
// expressions of both TUs).  The VALUES are what the code compares against:
// the range/bit-mask tests at 0xc8183a (mask 0x2000000000801 over err-0x8002000B)
// and 0xc818de (mask 0x821) select exactly these constants, and 0xc82e75 /
// 0xc82e7d compare against 0x80020010 / 0x80020016 directly.
// INFERRED: which value belongs to which name (0x80020000 + BSD errno:
// EDEADLK 11, EBUSY 16, EINVAL 22, ETIMEDOUT 60).
#define SCE_OK                         0
#define SCE_KERNEL_ERROR_EDEADLK       ((int)0x8002000B)
#define SCE_KERNEL_ERROR_EBUSY         ((int)0x80020010)
#define SCE_KERNEL_ERROR_EINVAL        ((int)0x80020016)
#define SCE_KERNEL_ERROR_ETIMEDOUT     ((int)0x8002003C)

#endif // RECON_CORELIB_SYSTEM_PLATFORM_SCE_KERNEL_PILOT_H
