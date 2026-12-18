// condition-variable-ps4.cpp
//
// TU 1517, 8 functions, 0x00c81bc0 .. 0x00c81fe6.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/condition-variable-ps4.cpp'
// (0x119bac0) is the file argument of every assertion in this TU
// (tus.path_evidence = unique-cpp-path-string).
//
// What it is: thin wrappers over the scePthreadCond* kernel API, the sibling of
// mutex-ps4.cpp (TU 1516) and built the same way (descriptor with a 32-char
// name, 32-byte object with the native handle first, unsigned millisecond
// timeouts where 0xFFFFFFFF means "forever").
//
// Naming: `Wait`, `Signal`, `Broadcast`, `CreateConditionVariable`,
// `DestroyConditionVariable`, `timeoutMs`, `err` and the SCE_* names come from
// assertion strings.  INFERRED: that these are free functions (as for the
// mutex TU).  sub_0c81bc0 / sub_0c81c20 / sub_0c81c30 have no strings.
//
// Reconstructed by recon-c from the disassembly.
#include "condition-variable-ps4.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/condition-variable-ps4.cpp";

// @func 0x00c81bc0
// INFERRED role: copy `name` (truncated to 31 characters) into the descriptor,
// or clear the 32-byte name when `name` is NULL.  Same body as sub_0c81730
// (mutex-ps4.cpp) with the name at +0 instead of +4.
void sub_0c81bc0(Unk_CondVarDesc* pDesc, const char* name)
{
    if (name != NULL)
    {
        const I32 len = (I32)strlen(name);                 // only eax is used
        const I64 n = (len > 0x1f) ? 0x1f : (I64)len;     // cmp eax,0x1f ; cdqe ; cmovle
        strncpy(pDesc->field_00, name, (size_t)n);
        pDesc->field_00[n] = 0;
    }
    else
    {
        memset(pDesc->field_00, 0, 32);                    // one 32-byte vmovups
    }
}

// @func 0x00c81c20
// `mov rax, rdi ; ret`.  No callers.  UNRESOLVED: real signature (an accessor
// returning the native handle address would compile to this).
Unk_ConditionVariable* sub_0c81c20(Unk_ConditionVariable* pCv)
{
    return pCv;
}

// @func 0x00c81c30
// INFERRED role: true once the native handle is non-NULL.  No callers.
bool sub_0c81c30(const Unk_ConditionVariable* pCv)
{
    return pCv->field_00 != NULL;                          // cmp qword [rdi],0 ; setne
}

// @func 0x00c81c40
// Name: assert function-name string 'Wait'.
// `timeoutMs` is unsigned: only 0 is rejected (test ebx,ebx) and 0xFFFFFFFF
// selects the untimed wait.  The mutex goes through sub_0c81790 (mutex-ps4.cpp,
// returns its argument) before its address is handed to the kernel.
bool Wait(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex, U32 timeoutMs)
{
    RECON_ASSERTF(timeoutMs > 0, "timeoutMs > 0", s_file, "Wait", 0x55,
                  "Zero timeout is not allowed");

    Unk_Mutex* const pNative = sub_0c81790(pMutex);
    int err;
    if (timeoutMs != 0xffffffff)                           // cmp ebx,-1
        err = scePthreadCondTimedwait(&pCv->field_00, &pNative->field_00, timeoutMs * 0x3e8);
    else
        err = scePthreadCondWait(&pCv->field_00, &pNative->field_00);

    // cmp ebx,0x8002003c ; je ok ; test ebx,ebx ; je ok
    RECON_ASSERTF(err == SCE_OK || err == SCE_KERNEL_ERROR_ETIMEDOUT,
                  "err == SCE_OK || err == SCE_KERNEL_ERROR_ETIMEDOUT",
                  s_file, "Wait", 0x63, "err was 0x%08X", err);

    return err == SCE_OK;
}

// @func 0x00c81d50
// Name: assert function-name string 'Signal'.  pMutex is never read (see header).
void Signal(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex)
{
    (void)pMutex;
    const int err = scePthreadCondSignal(&pCv->field_00);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "Signal", 0x6d,
                  "err was 0x%08X", err);
}

// @func 0x00c81dd0
// Name: assert function-name string 'Broadcast'.  pMutex is never read.
void Broadcast(Unk_ConditionVariable* pCv, Unk_Mutex* pMutex)
{
    (void)pMutex;
    const int err = scePthreadCondBroadcast(&pCv->field_00);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "Broadcast", 0x75,
                  "err was 0x%08X", err);
}

// @func 0x00c81e50
// Name: assert function-name string 'CreateConditionVariable'.
void CreateConditionVariable(const Unk_CondVarDesc* pDesc, Unk_ConditionVariable* pCv)
{
    ScePthreadCondattr attr;                               // 8 bytes at rbp-0x28
    int err = scePthreadCondattrInit(&attr);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "CreateConditionVariable", 0x7f,
                  "err was 0x%08X", err);

    const char* name = NULL;
    if (pDesc->field_00[0] != 0)
        name = pDesc->field_00;
    err = scePthreadCondInit(&pCv->field_00, &attr, name);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "CreateConditionVariable", 0x83,
                  "err was 0x%08X", err);

    scePthreadCondattrDestroy(&attr);                      // result ignored
}

// @func 0x00c81f60
// Name: assert function-name string 'DestroyConditionVariable'.
void DestroyConditionVariable(Unk_ConditionVariable* pCv)
{
    const int err = scePthreadCondDestroy(&pCv->field_00);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "DestroyConditionVariable", 0x8e,
                  "err was 0x%08X", err);

    memset(pCv, 0, sizeof(Unk_ConditionVariable));         // one 32-byte vmovups
}
