// file-system-ps4.cpp
//
// TU 1184, 14 functions, 0x00a59c60 .. 0x00a5a4c0.  Reconstructed by a recon-io
// helper.  Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/file-system-ps4.cpp
//
// What it is: the PS4 half of the engine file-system object (Unk_FileSystem,
// g_1743038; the FIOS2 half is file-system-fios2.cpp, TU 1171).
//  * Init (0xa59e90, function name from its asserts) allocates FIOS2's work
//    buffers from memory-map id 0x3c through a temporary AllocatorHeap, starts
//    the statically linked FIOS2 (sub_0ca0430, trace string sceFiosInitialize),
//    and registers I/O filters (sub_0ca5930, trace string sceFiosIOFilterAdd):
//    three RAM caches for "<root>/sound1", "<root>/animstream14" and
//    "<root>/texturedict1" (only when the game-interface byte +0x2e3d is set;
//    memory from id 0x8c) and one PSARC dearchiver (work buffer from the heap).
//    Memory id 0x8d is allocated into +0x318/+0x320 (PrefetchAsync scratch).
//  * 0xa5a400 terminates FIOS2 (sceFiosTerminate) when initialised.
//  * 0xa5a480 is called by TU 1171 after errors / op release: once per run, while
//    sub_09b32f0() holds and two .bss flags are clear, it calls the hook stored
//    by Init at +0x08.
//  * 0xa59e40 routes a vprintf-style call to message channel 0xc.
//  * eight trivial functions (constant returns), probably virtual members of a
//    platform interface; no callers recorded.
//
// FIOS2 itself is SDK library code: declared in unk/sce-fios2.h, not
// reconstructed.  Its parameter template (0x98 bytes at .rodata 0x1164100) is
// copied byte for byte below.
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"           // g_1524a70, PushAllocator/PopAllocator, sub_0c7d010, sub_09b32f0, g_1715210, g_17152a0
#include "unk/corelib-memory.h"    // sub_0c7d050, sub_0c813a0
#include "unk/msg.h"               // sub_0c845c0
#include "unk/sce-fios2.h"
#include "unk/ndlib-io.h"
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap, sub_0c810b0

// @func 0x00a59c60 sym=_ZL11sub_0a59c60PcmPKcz
// @func 0x00a59d20 sym=_ZL11sub_0a59d20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a59c60, sub_0a59d20)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/file-system-ps4.cpp";

// FIOS2 parameter template (.rodata 0x1164100, 0x98 bytes).  INFERRED: the
// library's default-parameter initializer, materialised by the compiler.
static const uint8_t s_fiosParamsTemplate[0x98] = {
    0x30, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x00
    0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,   // +0x08
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00,   // +0x10
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x18
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x20
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x28
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x30
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x38
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x40
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x48
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x50
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x58
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x60
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x68
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x70
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x78
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x80
    0x04, 0x01, 0x00, 0x00, 0xbc, 0x02, 0x00, 0x00,   // +0x88
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // +0x90
};
// Patched over params +0x88 (.rodata 0x1163fe0).  INFERRED: thread settings.
static const uint32_t s_fiosParams88[4] = { 0x2bb, 0x2bb, 0x30, 0x30 };

// .data of this TU: FIOS2 filter contexts (the library asks for them to be
// static).  Initial images as in the eboot.
Unk_FiosRamCacheContext g_1525a70 = { 0x48, 0, 0x10000, NULL, NULL, 0, {} };   // sound1 cache
// UNRESOLVED: a fifth 0x48-byte context-shaped record with no reference.
Unk_FiosRamCacheContext g_1525ab8 = { 0x48, 0, 0x10000, NULL, NULL, 0, {} };
Unk_FiosRamCacheContext g_1525b00 = { 0x48, 0, 0x10000, NULL, NULL, 0, {} };   // animstream14 cache
Unk_FiosRamCacheContext g_1525b48 = { 0x48, 0, 0x10000, NULL, NULL, 0, {} };   // texturedict1 cache
Unk_FiosPsarcContext    g_1525b90 = { 0x38, 0, NULL, 0, {} };                  // PSARC dearchiver

// .bss: RAM-cache memory after the sound cache (id 0x8c block + 0x1f80800).
uint8_t *g_1757b18;

// Byte flag and root path inside the game-interface object (g_1524a70.field_00).
// INFERRED offsets only; the class is opaque here (unk/level.h).
static inline const uint8_t *GameIfaceBytes()
{
    return reinterpret_cast<const uint8_t *>(g_1524a70.field_00);
}

// @func 0x00a59e40
// vprintf-style output to message channel 0xc; -1 when the channel has no
// output object.  No callers recorded (INFERRED: a callback).
int sub_0a59e40(const char *fmt, va_list args)
{
    Unk_MsgOutput *out = sub_0c845c0(0xc);
    if (out == NULL)
        return -1;
    out->vtbl->slot_30(out, fmt, args, NULL);
    return 0;
}

// @func 0x00a59e90
// Init (assert function name).  Arguments a1..a5 are not read on this platform
// (the caller 0x7a5190 passes two flags and three values from its config);
// `hook` is stored at +0x08.  Runs once (+0x01).
void sub_0a59e90(Unk_FileSystem *self, bool a1, bool a2, uint32_t a3, uint32_t a4, uint64_t a5,
                 Unk_FsHookFn hook)
{
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    if (Unk_FsInitFlag(self))
        return;
    Unk_FsHook(self) = hook;

    // FIOS2 work buffers from memory-map id 0x3c (context 5).
    uint64_t heapSize = sub_0c7d010(0x3c);
    Unk_AllocContext heapCtx;
    heapCtx.field_00 = 5;
    void *heapMem = sub_0c813a0(heapSize, &heapCtx, sub_0c7d050(0x3c));
    void *opStorage, *fhStorage, *dhStorage, *chunkStorage, *psarcWork;   // INFERRED roles
    {
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(heapMem, heapSize);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        opStorage    = sub_0c810b0(0x80000, 0x10);
        fhStorage    = sub_0c810b0(0x8000, 0x10);
        dhStorage    = sub_0c810b0(0x8000, 0x10);
        chunkStorage = sub_0c810b0(0x80000, 0x80);
        psarcWork    = sub_0c810b0(0x40000, 0x80);
        PopAllocator();
    }

    // RAM-cache memory (id 0x8c, context 7) and the PrefetchAsync scratch (id 0x8d).
    uint64_t ramSize = sub_0c7d010(0x8c);
    Unk_AllocContext ramCtx;
    ramCtx.field_00 = 7;
    uint8_t *ramMem = (uint8_t *)sub_0c813a0(ramSize, &ramCtx, sub_0c7d050(0x8c));
    self->field_318 = (int64_t)sub_0c7d010(0x8d);
    Unk_AllocContext scratchCtx;
    scratchCtx.field_00 = 7;
    self->field_320 = sub_0c813a0((uint64_t)self->field_318, &scratchCtx, sub_0c7d050(0x8d));

    Unk_FiosParams params;
    memcpy(&params, s_fiosParamsTemplate, sizeof(params));
    params.field_00 = 0x1000130;
    params.field_30.ptr = opStorage;
    params.field_30.length = 0x80000;
    params.field_40.ptr = fhStorage;
    params.field_40.length = 0x8000;
    params.field_50.ptr = dhStorage;
    params.field_50.length = 0x8000;
    params.field_60.ptr = chunkStorage;
    params.field_60.length = 0x80000;
    params.field_19 = 2;
    params.field_04 = 0;
    memcpy(params.field_88, s_fiosParams88, sizeof(params.field_88));
    int err = sub_0ca0430(&params);
    RECON_ASSERT(err == 0, "err == SCE_FIOS_OK", s_file, "Init", 0x7b);

    int64_t ramCacheMemLeft = (int64_t)ramSize - 0x8f82000;
    RECON_ASSERT(ramCacheMemLeft >= 0, "ramCacheMemLeft >= 0", s_file, "Init", 0x8f);
    g_1757b18 = ramMem + 0x1f80800;

    int filterIndex = 0;
    if (GameIfaceBytes()[0x2e3d]) {
        char path[0x100];
        snprintf(path, 0xff, "%s/sound1", (const char *)(GameIfaceBytes() + 0x1998));
        g_1525a70.field_00 = 0x48;
        g_1525a70.field_08 = 0x1f80800;
        g_1525a70.field_10 = 0x80000;
        g_1525a70.field_18 = ramMem;
        g_1525a70.field_20 = path;   // a stack buffer, as in the image
        g_1525a70.field_28 = 0;
        err = sub_0ca5930(0, sub_0cb8dc0, &g_1525a70);
        RECON_ASSERT(err == 0, "err == SCE_FIOS_OK", s_file, "Init", 0xa5);

        snprintf(path, 0xff, "%s/animstream14", (const char *)(GameIfaceBytes() + 0x1998));
        g_1525b00.field_00 = 0x48;
        g_1525b00.field_08 = 0x200080000ull;
        g_1525b00.field_10 = 0x80000;
        g_1525b00.field_18 = ramMem + 0x3f81000;
        g_1525b00.field_20 = path;
        g_1525b00.field_28 = 0;
        err = sub_0ca5930(1, sub_0cb8dc0, &g_1525b00);
        RECON_ASSERT(err == 0, "err == SCE_FIOS_OK", s_file, "Init", 0xbb);

        snprintf(path, 0xff, "%s/texturedict1", (const char *)(GameIfaceBytes() + 0x1998));
        g_1525b48.field_00 = 0x48;
        g_1525b48.field_08 = 0x300080000ull;
        g_1525b48.field_10 = 0x100000;
        g_1525b48.field_18 = ramMem + 0x5f81800;
        g_1525b48.field_20 = path;
        g_1525b48.field_28 = 0;
        err = sub_0ca5930(2, sub_0cb8dc0, &g_1525b48);
        RECON_ASSERT(err == 0, "err == SCE_FIOS_OK", s_file, "Init", 0xc6);
        filterIndex = 3;
    }

    g_1525b90.field_00 = 0x38;
    g_1525b90.field_08 = 0x4000000;
    g_1525b90.field_18 = 1;
    g_1525b90.field_10 = psarcWork;
    err = sub_0ca5930(filterIndex, sub_0cae560, &g_1525b90);
    RECON_ASSERT(err == 0, "err == SCE_FIOS_OK", s_file, "Init", 0xcf);

    Unk_FsInitFlag(self) = 1;
}

// @func 0x00a5a3f0
bool sub_0a5a3f0(void)
{
    return true;
}

// @func 0x00a5a400
// Shuts FIOS2 down (trace string sceFiosTerminate) if Init ran.
void sub_0a5a400(Unk_FileSystem *self)
{
    if (Unk_FsInitFlag(self)) {
        Unk_FsInitFlag(self) = 0;
        sub_0ca0a00();
    }
}

// @func 0x00a5a410
// Empty.  Called with &g_1743038 by sub_000dd60 and GameCloseInternal.
void sub_0a5a410(Unk_FileSystem *self)
{
    (void)self;
}

// @func 0x00a5a420
bool sub_0a5a420(void)
{
    return true;
}

// @func 0x00a5a430
bool sub_0a5a430(void)
{
    return false;
}

// @func 0x00a5a440
bool sub_0a5a440(void)
{
    return true;
}

// @func 0x00a5a450
bool sub_0a5a450(void)
{
    return true;
}

// @func 0x00a5a460
bool sub_0a5a460(void)
{
    return true;
}

// @func 0x00a5a470
bool sub_0a5a470(void)
{
    return false;
}

// @func 0x00a5a480
// Called by TU 1171 (pHandle is not read here).  Once: when sub_09b32f0() is true
// and neither g_1715210 nor g_17152a0 is set, sets g_17152a0 and calls the hook
// at +0x08 (tail call, no arguments).
void Unk_FileSystem::sub_0a5a480(const int32_t *pHandle)
{
    (void)pHandle;
    if (sub_09b32f0() && !g_1715210 && !g_17152a0) {
        g_17152a0 = 1;
        Unk_FsHook(this)();
    }
}
