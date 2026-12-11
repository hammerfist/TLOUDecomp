// Provisional declarations for the libkernel file-I/O imports used by the
// ndlib/io helpers (TU 1178).  Project-written; no Sony headers.
//
// Import names are NID-hash verified (nid_names table: sceKernelOpen
// 1G3lF1Gg1k8, sceKernelRead Cg4srZ6TKbU, sceKernelWrite 4wSze92BhLI,
// sceKernelClose UK2Tl2DWUns, sceKernelStat eV9wAD2riIA, sceKernelUtimes
// 0Cq8ipKr9n0, __error 9BcDykPmo1I).  Prototypes are INFERRED from register
// usage at the call sites in TU 1178 (0xa4e7f0, 0xa4eb00); struct names are
// placeholders (Unk_*).
#pragma once

#include <stddef.h>
#include <stdint.h>

struct Unk_KernelTimespec {
    int64_t tv_sec;    // +0x00
    int64_t tv_nsec;   // +0x08
};

// 0x78-byte stat buffer (TU 1178 reserves 0x78 bytes per buffer).  Only the
// fields TU 1178 reads are named; their offsets match a FreeBSD-9 struct stat.
struct Unk_KernelStat {
    uint8_t            pad_00[0x28];
    Unk_KernelTimespec mtime;       // +0x28 [V] compared / copied by 0xa4e7f0
    uint8_t            pad_38[0x10];
    int64_t            size;        // +0x48 [V] read as 32 bits by 0xa4e7f0
    uint8_t            pad_50[0x28];
};

// Element of the two-entry array passed to sceKernelUtimes (16 bytes each).
struct Unk_KernelTimeval {
    int64_t tv_sec;    // +0x00
    int64_t tv_usec;   // +0x08
};

extern "C" {
int     sceKernelOpen(const char *path, int flags, int mode);
int64_t sceKernelRead(int fd, void *buf, size_t size);
int64_t sceKernelWrite(int fd, const void *buf, size_t size);
int     sceKernelClose(int fd);
int     sceKernelStat(const char *path, Unk_KernelStat *st);
int     sceKernelUtimes(const char *path, const Unk_KernelTimeval *times);
int    *__error(void);
}

// libkernel event-queue imports used by trophymanager.cpp (TU 23).  Appended by o55-gmisc-2.
// Names nid-hash verified (nid_names: sceKernelCreateEqueue D0OdFMjp46I, sceKernelDeleteEqueue
// jpFjmgAC5AE, sceKernelAddUserEvent 4R6-OvI2cEA, sceKernelTriggerUserEvent F6e0kwo4cnk).
// Prototypes INFERRED from the call sites (queue handle: a qword [V 0x30d12]).
typedef void *Unk_KernelEqueue;
extern "C" {
int sceKernelCreateEqueue(Unk_KernelEqueue *eq, const char *name);
int sceKernelDeleteEqueue(Unk_KernelEqueue eq);
int sceKernelAddUserEvent(Unk_KernelEqueue eq, int id);
int sceKernelTriggerUserEvent(Unk_KernelEqueue eq, int id, void *udata);
}

// libkernel module queries used by ndgi-orbis.cpp (TU 1311, IsGpuDebuggerPrxLoaded), appended by
// render-1.  Names from the import stubs; prototypes INFERRED from the call site [V 0xb286c6,
// 0xb28764].  Only m_size (set to 0x160 before the call) and m_name (+0x08) are used.
struct Unk_KernelModuleInfo {
    size_t  m_size;          // +0x000
    char    m_name[256];     // +0x008
    uint8_t pad_108[0x58];
};
extern "C" {
int     sceKernelGetModuleList(int32_t *handles, size_t num, size_t *count);
int     sceKernelGetModuleInfo(int32_t handle, Unk_KernelModuleInfo *info);
}
