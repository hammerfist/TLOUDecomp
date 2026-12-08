// semaphore-ps4.h
//
// Declarations needed by src/shared/corelib/system/platform/semaphore-ps4.cpp (TU 1519).
// Named after the .cpp per docs/WORKFLOW.md; the existence and name of an
// original header are NOT evidenced.
#ifndef RECON_CORELIB_SYSTEM_PLATFORM_SEMAPHORE_PS4_H
#define RECON_CORELIB_SYSTEM_PLATFORM_SEMAPHORE_PS4_H

#include "sce-kernel-pilot.h"

// Creation parameters read by CreateSemaphore.  Type name UNRESOLVED.
struct Unk_SemaphoreDesc
{
    I32  field_00;       // +0x00  INFERRED: initial count (4th argument of sceKernelCreateSema)
    I32  field_04;       // +0x04  INFERRED: maximum count (5th argument)
    char field_08[32];   // +0x08  INFERRED: name.  UNRESOLVED: array length (32 assumed by
                         //        analogy with Unk_MutexDesc; TU 1519 only takes its address)
};

// The semaphore object.  Type name UNRESOLVED.  32 bytes (DestroySemaphore clears 32).
struct Unk_Semaphore
{
    SceKernelSema field_00;      // +0x00  native handle, loaded as 64 bits
    U64           pad_08[3];     // +0x08  only ever zeroed in TU 1519
};

Unk_Semaphore* sub_0c82d10(Unk_Semaphore* pSemaphore);                 // 0xc82d10  returns its argument
bool           sub_0c82d20(const Unk_Semaphore* pSemaphore);           // 0xc82d20  INFERRED: "is created"
bool           Wait(Unk_Semaphore* pSemaphore, U32 timeoutMs);         // 0xc82d30
bool           TryWait(Unk_Semaphore* pSemaphore);                     // 0xc82e60
void           Post(Unk_Semaphore* pSemaphore);                        // 0xc82ed0
void           CreateSemaphore(const Unk_SemaphoreDesc* pDesc, Unk_Semaphore* pSemaphore);  // 0xc82f20
void           DestroySemaphore(Unk_Semaphore* pSemaphore);            // 0xc82f80

#endif // RECON_CORELIB_SYSTEM_PLATFORM_SEMAPHORE_PS4_H
