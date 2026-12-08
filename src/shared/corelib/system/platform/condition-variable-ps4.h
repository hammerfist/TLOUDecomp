// condition-variable-ps4.h
//
// Declarations for src/shared/corelib/system/platform/condition-variable-ps4.cpp
// (TU 1517).  NOT an original header: the image references
// '.\corelib/system/platform/condition-variable.h' (assert file string used by the
// inlined constructor in job-system.cpp), whose contents are not recoverable.
#ifndef RECON_CORELIB_SYSTEM_PLATFORM_CONDITION_VARIABLE_PS4_H
#define RECON_CORELIB_SYSTEM_PLATFORM_CONDITION_VARIABLE_PS4_H

#include "mutex-ps4.h"

// Creation parameters read by CreateConditionVariable.  Type name UNRESOLVED.
// 32 bytes: sub_0c81bc0 clears exactly 32 bytes when no name is given.
struct Unk_CondVarDesc
{
    char field_00[32];   // +0x00  INFERRED: name, NUL-terminated, "" = unnamed
};

// The condition-variable object.  Type name 'ConditionVariable' is the
// function string of the inlined constructor's alignment assert (job-system.cpp,
// condition-variable.h line 0x31).  32 bytes (DestroyConditionVariable clears
// 32 bytes), 16-aligned (assert 'IsPointerAligned(this, kAlign16)').
struct alignas(16) Unk_ConditionVariable
{
    ScePthreadCond field_00;   // +0x00  native handle
    U64            pad_08[3];  // +0x08  only ever zeroed
};

void        sub_0c81bc0(Unk_CondVarDesc* pDesc, const char* name);    // 0xc81bc0  INFERRED: set the descriptor name
Unk_ConditionVariable* sub_0c81c20(Unk_ConditionVariable* pCv);       // 0xc81c20  returns its argument
bool        sub_0c81c30(const Unk_ConditionVariable* pCv);            // 0xc81c30  INFERRED: "is created"
bool        Wait(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex, U32 timeoutMs);   // 0xc81c40
// Signal / Broadcast: every caller inspected (0xb49e94, 0xc6a5b3, 0xc873ff) loads
// the associated mutex into rsi, but the callees never read it.  INFERRED: a
// second, unused mutex parameter.
void        Signal(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex);    // 0xc81d50
void        Broadcast(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex); // 0xc81dd0
void        CreateConditionVariable(const Unk_CondVarDesc* pDesc, Unk_ConditionVariable* pCv); // 0xc81e50
void        DestroyConditionVariable(Unk_ConditionVariable* pCv);     // 0xc81f60

#endif // RECON_CORELIB_SYSTEM_PLATFORM_CONDITION_VARIABLE_PS4_H
