// mutex-ps4.h
//
// Declarations needed by src/shared/corelib/system/platform/mutex-ps4.cpp (TU 1516).
// Named after the .cpp per docs/WORKFLOW.md.  The image does reference an
// original header './corelib/system/platform/mutex.h' (tu_paths), which is
// where these declarations most likely lived; its contents are not recoverable
// from TU 1516 alone, so nothing here claims to be that header.
#ifndef RECON_CORELIB_SYSTEM_PLATFORM_MUTEX_PS4_H
#define RECON_CORELIB_SYSTEM_PLATFORM_MUTEX_PS4_H

#include "sce-kernel-pilot.h"

// Creation parameters read by CreateMutex.  Type name UNRESOLVED.  36 bytes used.
struct Unk_MutexDesc
{
    U32  field_00;       // +0x00  INFERRED: mutex kind selector (1, 2, anything else)
    char field_04[32];   // +0x04  INFERRED: name, NUL-terminated, "" = unnamed
};

// The mutex object.  Type name UNRESOLVED.  32 bytes (DestroyMutex clears 32).
// Its address is passed unchanged to the scePthreadMutex* functions, so the
// native handle is the first member.
struct Unk_Mutex
{
    ScePthreadMutex field_00;     // +0x00
    U64             pad_08[3];    // +0x08  only ever zeroed in TU 1516
};

void       sub_0c81730(Unk_MutexDesc* pDesc, const char* name);   // 0xc81730  INFERRED: set the descriptor name
Unk_Mutex* sub_0c81790(Unk_Mutex* pMutex);                        // 0xc81790  returns its argument
bool       sub_0c817a0(const Unk_Mutex* pMutex);                  // 0xc817a0  INFERRED: "is created"
bool       Lock(Unk_Mutex* pMutex, U32 timeoutMs);                // 0xc817b0
bool       TryLock(Unk_Mutex* pMutex);                            // 0xc818d0
void       Unlock(Unk_Mutex* pMutex);                             // 0xc81960
void       CreateMutex(const Unk_MutexDesc* pDesc, Unk_Mutex* pMutex);   // 0xc819e0
void       DestroyMutex(Unk_Mutex* pMutex);                       // 0xc81b30

#endif // RECON_CORELIB_SYSTEM_PLATFORM_MUTEX_PS4_H
