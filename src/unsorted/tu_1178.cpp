// TU 1178 (0xa4e610..0xa4eb76, 9 functions): host-file helpers on raw libkernel
// file calls (copy with optional time-stamp check, recursive directory
// creation, delete, exists).
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// No function name is evidenced.  The messages "Copying '%s' -> '%s'\n" and
// "Skipping '%s' -> '%s'\n" are this TU's own.
//
// Error-code constants 0x0cf10000 / 0x8cf10000 are returned as compiled; their
// meaning is UNRESOLVED (0x8cf10000 also appears in TU 1171's ErrFromFios table).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"
#include "unk/sce-kernel-io.h"

// @func 0x00a4e610 sym=_ZL11sub_0a4e610PcmPKcz
// @func 0x00a4e6d0 sym=_ZL11sub_0a4e6d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4e610, sub_0a4e6d0)

// @func 0x00a4e7f0
// Copies the host file `src` to `dst` through sceKernelOpen/Read/Write, creating
// dst's directory first (sub_0a4ea40).  chunkSize > 0 is the read size, else
// min(file size, 0x40000); `buffer` must hold one chunk.  With keepTime, an
// existing dst whose mtime seconds equal src's is skipped ("Skipping"), and the
// copy's time stamps are set from src at the end.
//
// Quirks kept as compiled:
//  * with keepTime, a dst that does not exist makes sceKernelStat fail and the
//    function returns that error without copying;
//  * an open result is treated as an error when it is non-zero, so the copy loop
//    only runs when the destination descriptor is 0 (the loop then writes to
//    descriptor 0, the compiler having folded the variable); in the usual case
//    (descriptor > 0) the file is created/truncated, closed, and the descriptor
//    value is returned;
//  * the utimes array's tv_usec fields are never written (stack contents).
// The destination directory search starts at the second-to-last character and
// assumes a '/' is present.
int sub_0a4e7f0(const char *dst, const char *src, int chunkSize, void *buffer, bool keepTime)
{
    char dir[0x400];
    Unk_KernelStat srcStat;

    int ret = sceKernelStat(src, &srcStat);
    if (ret != 0)
        return ret;

    int dstErr = 0;
    if (keepTime) {
        Unk_KernelStat dstStat;   // block-scoped: its slot is reused for the utimes array [V]
        dstErr = sceKernelStat(dst, &dstStat);
        if (dstErr < 0)
            return dstErr;
        if (dstErr == 0 && srcStat.mtime.tv_sec == dstStat.mtime.tv_sec) {
            printf("Skipping '%s' -> '%s'\n", src, dst);
            return 0;
        }
    }

    printf("Copying '%s' -> '%s'\n", src, dst);
    strcpy(dir, dst);
    char *p = dir;
    while (p[1] != 0)   // last character, found by a loop (no strlen call) [V 0xa4e8b0]
        p++;
    while (*--p != '/')
        ;
    *p = 0;
    ret = sub_0a4ea40(dir);
    if (ret > 0)
        return ret;

    int fdIn = sceKernelOpen(src, 0, 0x16d);   // INFERRED: O_RDONLY, mode 0555
    int fdOut = 0;
    ret = fdIn;
    if (dstErr == 0) {
        fdOut = sceKernelOpen(dst, 0x601, 0x1ff);   // INFERRED: O_WRONLY|O_CREAT|O_TRUNC, 0777
        ret = fdOut;
        if (fdOut == 0) {
            int remaining = (int)srcStat.size;
            int chunk = remaining > 0x40000 ? 0x40000 : remaining;
            if (chunkSize > 0)
                chunk = chunkSize;
            ret = 0;
            while (remaining != 0) {
                uint32_t n = (uint32_t)(remaining < chunk ? remaining : chunk);
                int64_t got = sceKernelRead(fdIn, buffer, n);
                if (got != (int64_t)n) {
                    ret = (int)got;
                    break;
                }
                int64_t put = sceKernelWrite(fdOut, buffer, n);
                remaining -= (int)n;
                if (put != (int64_t)n)
                    break;
            }
        }
    }

    if (fdIn != 0)
        sceKernelClose(fdIn);
    if (fdOut != 0) {
        sceKernelClose(fdOut);
        if (keepTime) {
            Unk_KernelTimeval times[2];   // tv_usec left unset, as in the image
            times[0].tv_sec = srcStat.mtime.tv_sec;
            times[1].tv_sec = srcStat.mtime.tv_sec;
            sceKernelUtimes(dst, times);
        }
    }
    return ret;
}

// @func 0x00a4ea40
// Creates directory `dir` and, recursively, its parents through the engine file
// system (g_1743038).  Returns 0 when it exists, a positive error from a parent,
// or the result of the final create.  Same backward '/' search as above.
int sub_0a4ea40(const char *dir)
{
    if (g_1743038.sub_0a48010(dir))
        return 0;
    if (strchr(dir, '/') != NULL) {
        char parent[0x400];
        strcpy(parent, dir);
        char *p = parent;
        while (p[1] != 0)
            p++;
        while (*--p != '/')
            ;
        *p = 0;
        int ret = sub_0a4ea40(parent);
        if (ret > 0)
            return ret;
    }
    return g_1743038.sub_0a485b0(dir);
}

// @func 0x00a4eae0
// Returns 0 (stub).  Caller: the script native dc:scan-particle-directories.
int sub_0a4eae0(void)
{
    return 0;
}

// @func 0x00a4eaf0
// Returns 0 (stub).  No callers recorded.
int sub_0a4eaf0(void)
{
    return 0;
}

// @func 0x00a4eb00
// Deletes the host file `path` (libc remove): 0 on success; on failure 0x8cf10000
// for errno 2 (ENOENT), the errno value when it is positive, else 0x0cf10000.
int sub_0a4eb00(const char *path)
{
    if (remove(path) == 0)
        return 0;
    if (*__error() <= 0)
        return 0x0cf10000;
    int err = *__error();
    return err == 2 ? (int)0x8cf10000 : err;
}

// @func 0x00a4eb40
// True when `path` can be opened for reading with fopen.  No callers recorded.
bool sub_0a4eb40(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return false;
    fclose(f);
    return true;
}

// @func 0x00a4eb70
// Returns 0x0cf10000 (stub).  No callers recorded.
int sub_0a4eb70(void)
{
    return 0x0cf10000;
}
