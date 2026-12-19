// semaphore-ps4.cpp
//
// TU 1519, 7 functions, 0x00c82d10 .. 0x00c82fd7.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/semaphore-ps4.cpp'
// (0x119bdf6) is the file argument of every assertion in this TU and the only
// .cpp path it references (tus.path_evidence = unique-cpp-path-string).
//
// What it is: thin wrappers over the sceKernel*Sema kernel API.
//
// Status: written from the disassembly and re-read against it instruction by
// instruction (verification = asm-reviewed).  Nothing here has been compiled.
//
// Naming: `Wait`, `TryWait`, `Post`, `CreateSemaphore`, `DestroySemaphore`,
// `timeoutMs`, `err` and the SCE_* names come from assertion strings; the
// imported functions are nid-hash verified.  INFERRED: free functions (same
// caveat as mutex-ps4.cpp).
#include "semaphore-ps4.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/semaphore-ps4.cpp";

// @func 0x00c82d10
// `mov rax, rdi ; ret`.  No callers, no pointer slots.
// UNRESOLVED: real signature (same shape as sub_0c81790 in mutex-ps4.cpp).
Unk_Semaphore* sub_0c82d10(Unk_Semaphore* pSemaphore)
{
    return pSemaphore;
}

// @func 0x00c82d20
// INFERRED role: true once the native handle is non-NULL.  No callers.
bool sub_0c82d20(const Unk_Semaphore* pSemaphore)
{
    return pSemaphore->field_00 != NULL;             // cmp qword [rdi],0 ; setne
}

// @func 0x00c82d30
// Name: assert function-name string 'Wait' (0x119be51).
// `timeoutMs` is unsigned for the same reason as in Lock() (mutex-ps4.cpp).
// Unlike Lock(), the 0xFFFFFFFF test comes first here, and the message still
// says "TryLock" (the text is identical to the one in mutex-ps4.cpp).
bool Wait(Unk_Semaphore* pSemaphore, U32 timeoutMs)
{
    int err;
    // Q14: the timed branch is written first (`!=`); this gives the original's block order.
    if (timeoutMs != 0xffffffff)                     // cmp ebx,-1
    {
        RECON_ASSERTF(timeoutMs > 0, "timeoutMs > 0", s_file, "Wait", 0x28,
                      "Zero timeout is not allowed - Use TryLock instead.");

        SceKernelUseconds usec = timeoutMs * 0x3e8;  // imul eax,ebx,0x3e8 ; stored at rbp-0x1c
        err = sceKernelWaitSema(pSemaphore->field_00, 1, &usec);
    }
    else
    {
        err = sceKernelWaitSema(pSemaphore->field_00, 1, NULL);
    }

    // lea eax,[rbx+0x7ffdfff5] ; cmp eax,0x31 ; bt 0x2000000000801,rax ; then test ebx,ebx
    RECON_ASSERTF(err == SCE_OK || err == SCE_KERNEL_ERROR_EINVAL ||
                  err == SCE_KERNEL_ERROR_EDEADLK || err == SCE_KERNEL_ERROR_ETIMEDOUT,
                  "err == SCE_OK || err == SCE_KERNEL_ERROR_EINVAL || err == SCE_KERNEL_ERROR_EDEADLK || err == SCE_KERNEL_ERROR_ETIMEDOUT",
                  s_file, "Wait", 0x39, "err was 0x%08X", err);

    return err == SCE_OK;
}

// @func 0x00c82e60
// Name: assert function-name string 'TryWait' (0x119bf2e).
bool TryWait(Unk_Semaphore* pSemaphore)
{
    const int err = sceKernelPollSema(pSemaphore->field_00, 1);

    // cmp ebx,0x80020010 ; cmp ebx,0x80020016 ; test ebx,ebx
    RECON_ASSERT(err == SCE_OK || err == SCE_KERNEL_ERROR_EBUSY || err == SCE_KERNEL_ERROR_EINVAL,
                 "err == SCE_OK || err == SCE_KERNEL_ERROR_EBUSY || err == SCE_KERNEL_ERROR_EINVAL",
                 s_file, "TryWait", 0x43);

    return err == SCE_OK;
}

// @func 0x00c82ed0
// Name: assert function-name string 'Post' (0x119bf44).  No value is returned.
void Post(Unk_Semaphore* pSemaphore)
{
    const int err = sceKernelSignalSema(pSemaphore->field_00, 1);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "Post", 0x4e);
}

// @func 0x00c82f20
// Name: assert function-name string 'CreateSemaphore' (0x119bf49).
void CreateSemaphore(const Unk_SemaphoreDesc* pDesc, Unk_Semaphore* pSemaphore)
{
    // rdi = pSemaphore, rsi = pDesc + 8, edx = 1, ecx = [pDesc], r8d = [pDesc+4], r9 = 0
    // UNRESOLVED: SDK name of attribute value 1.
    const int err = sceKernelCreateSema(&pSemaphore->field_00, pDesc->field_08, 1,
                                        pDesc->field_00, pDesc->field_04, NULL);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "CreateSemaphore", 0x57);
}

// @func 0x00c82f80
// Name: assert function-name string 'DestroySemaphore' (0x119bf59).
void DestroySemaphore(Unk_Semaphore* pSemaphore)
{
    const int err = sceKernelDeleteSema(pSemaphore->field_00);
    RECON_ASSERT(err == SCE_OK, "err == SCE_OK", s_file, "DestroySemaphore", 0x62);

    memset(pSemaphore, 0, sizeof(Unk_Semaphore));    // one 32-byte vmovups
}
