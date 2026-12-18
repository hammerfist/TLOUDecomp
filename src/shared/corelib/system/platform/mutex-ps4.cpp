// mutex-ps4.cpp
//
// TU 1516, 8 functions, 0x00c81730 .. 0x00c81bb6.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/mutex-ps4.cpp'
// (0x119b908) is the file argument of every assertion in this TU and the only
// .cpp path it references (tus.path_evidence = unique-cpp-path-string).
//
// What it is: thin wrappers over the scePthreadMutex* kernel API.
//
// Status: written from the disassembly and re-read against it instruction by
// instruction (verification = asm-reviewed).  Nothing here has been compiled.
//
// Naming: `Lock`, `TryLock`, `Unlock`, `CreateMutex`, `DestroyMutex`,
// `timeoutMs`, `err` and the SCE_* names come from assertion strings; the
// imported functions are nid-hash verified.  INFERRED: that the five named
// functions are free functions (the strings would read the same for members;
// every one takes the object address in rdi except CreateMutex, where it is the
// second argument).
#include "mutex-ps4.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/mutex-ps4.cpp";

// @func 0x00c81730
// INFERRED role: copy `name` (truncated to 31 characters) into the descriptor,
// or clear the 32-byte name field when `name` is NULL.  Original name unknown.
// Every caller of CreateMutex also calls this one first.
void sub_0c81730(Unk_MutexDesc* pDesc, const char* name)
{
    if (name != NULL)
    {
        const I32 len = (I32)strlen(name);           // only eax is used
        const I64 n = (len > 0x1f) ? 0x1f : (I64)len;   // cmp eax,0x1f ; cdqe ; cmovle rbx,rax
        strncpy(pDesc->field_04, name, (size_t)n);
        pDesc->field_04[n] = 0;
    }
    else
    {
        memset(pDesc->field_04, 0, 32);              // one 32-byte vmovups at +4
    }
}

// @func 0x00c81790
// `mov rax, rdi ; ret`.  One caller (sub_0c81c40, condition-variable-ps4.cpp).
// UNRESOLVED: real signature; an accessor returning the native handle address
// of an object whose handle is the first member would compile to this.
Unk_Mutex* sub_0c81790(Unk_Mutex* pMutex)
{
    return pMutex;
}

// @func 0x00c817a0
// INFERRED role: true once the native handle is non-NULL.
bool sub_0c817a0(const Unk_Mutex* pMutex)
{
    return pMutex->field_00 != NULL;                 // cmp qword [rdi],0 ; setne
}

// @func 0x00c817b0
// Name: assert function-name string 'Lock' (0x119b95f).
// `timeoutMs` is unsigned: the asserted text is 'timeoutMs > 0' but the code
// only rejects 0 (test ebx,ebx ; jne), and 0xFFFFFFFF selects the untimed lock.
bool Lock(Unk_Mutex* pMutex, U32 timeoutMs)
{
    RECON_ASSERTF(timeoutMs > 0, "timeoutMs > 0", s_file, "Lock", 0x38,
                  "Zero timeout is not allowed - Use TryLock instead.");

    int err;
    if (timeoutMs != 0xffffffff)                     // cmp ebx,-1
        err = scePthreadMutexTimedlock(&pMutex->field_00, timeoutMs * 0x3e8);
    else
        err = scePthreadMutexLock(&pMutex->field_00);

    // lea eax,[rbx+0x7ffdfff5] ; cmp eax,0x31 ; bt 0x2000000000801,rax ; then test ebx,ebx
    RECON_ASSERTF(err == SCE_OK || err == SCE_KERNEL_ERROR_EINVAL ||
                  err == SCE_KERNEL_ERROR_EDEADLK || err == SCE_KERNEL_ERROR_ETIMEDOUT,
                  "err == SCE_OK || err == SCE_KERNEL_ERROR_EINVAL || err == SCE_KERNEL_ERROR_EDEADLK || err == SCE_KERNEL_ERROR_ETIMEDOUT",
                  s_file, "Lock", 0x45, "err was 0x%08X", err);

    return err == SCE_OK;
}

// @func 0x00c818d0
// Name: assert function-name string 'TryLock' (0x119ba5f).
bool TryLock(Unk_Mutex* pMutex)
{
    const int err = scePthreadMutexTrylock(&pMutex->field_00);

    // lea eax,[rbx+0x7ffdfff5] ; cmp eax,0xb ; bt 0x821,eax ; then test ebx,ebx
    RECON_ASSERTF(err == SCE_OK || err == SCE_KERNEL_ERROR_EBUSY ||
                  err == SCE_KERNEL_ERROR_EINVAL || err == SCE_KERNEL_ERROR_EDEADLK,
                  "err == SCE_OK || err == SCE_KERNEL_ERROR_EBUSY || err == SCE_KERNEL_ERROR_EINVAL || err == SCE_KERNEL_ERROR_EDEADLK",
                  s_file, "TryLock", 0x4e, "err was 0x%08X", err);

    return err == SCE_OK;
}

// @func 0x00c81960
// Name: assert function-name string 'Unlock' (0x119ba75).
// No value is returned (eax is left as whatever the last callee produced).
void Unlock(Unk_Mutex* pMutex)
{
    const int err = scePthreadMutexUnlock(&pMutex->field_00);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "Unlock", 0x58,
                  "err was 0x%08X", err);
}

// @func 0x00c819e0
// Name: assert function-name string 'CreateMutex' (0x119ba7c).
void CreateMutex(const Unk_MutexDesc* pDesc, Unk_Mutex* pMutex)
{
    ScePthreadMutexattr attr;                        // 8 bytes at rbp-0x28
    scePthreadMutexattrInit(&attr);                  // result ignored

    // mov ebx,2 ; ecx = (kind == 2) + 3 ; cmp eax,1 ; cmovne ebx,ecx
    // UNRESOLVED: SDK names of the values 2 / 3 / 4.
    const U32 kind = pDesc->field_00;
    const int type = (kind == 1) ? 2 : ((kind == 2) ? 4 : 3);
    scePthreadMutexattrSettype(&attr, type);         // result ignored

    // cmp ebx,4 ; setne al ; movzx esi,al ; add esi,esi
    // UNRESOLVED: SDK names of the protocol values 0 / 2.
    scePthreadMutexattrSetprotocol(&attr, (type != 4) ? 2 : 0);   // result ignored

    const char* name = NULL;
    if (pDesc->field_04[0] != 0)
        name = pDesc->field_04;
    int err = scePthreadMutexInit(&pMutex->field_00, &attr, name);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "CreateMutex", 0x70,
                  "err was 0x%08X", err);

    err = scePthreadMutexattrDestroy(&attr);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "CreateMutex", 0x73,
                  "err was 0x%08X", err);
}

// @func 0x00c81b30
// Name: assert function-name string 'DestroyMutex' (0x119ba88).
void DestroyMutex(Unk_Mutex* pMutex)
{
    const int err = scePthreadMutexDestroy(&pMutex->field_00);
    RECON_ASSERTF(err == SCE_OK, "err == SCE_OK", s_file, "DestroyMutex", 0x7c,
                  "err was 0x%08X", err);

    memset(pMutex, 0, sizeof(Unk_Mutex));            // one 32-byte vmovups
}
