// Reconstruction of TU 5 (0x10730..0x10e43).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-main-ps4.cpp
//
// Status: decompiled / asm-reviewed (not compiled; no compiler in the project).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <x86intrin.h>

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-main-ps4.cpp";

// @func 0x00010730
// No caller and no data reference to this function was found in the image
// (xrefs and relocation tables both empty), so its original name and the way
// it is reached are UNRESOLVED.  Behaviour: reads a 32-bit figure from the
// allocators of contexts 5 and 6, compares each with the memory-map sizes of
// ids 0xc and 0xe, then unregisters both contexts.
void sub_0010730(void)
{
    char             text[128];   // [rbp-0xc0]; INFERRED size: next local starts at rbp-0x40
    Unk_AllocContext ctx;

    ctx.field_00 = 5;
    Unk_Allocator *a5 = sub_0c7d170(&ctx);
    uint32_t used5 = a5->vtbl->slot_98(a5);          // r12d

    ctx.field_00 = 6;
    Unk_Allocator *a6 = sub_0c7d170(&ctx);
    uint32_t used6 = a6->vtbl->slot_98(a6);          // r14d

    if ((uint64_t)used5 < sub_0c7d010(0xc) && (uint64_t)used6 < sub_0c7d010(0xe)) {
        if (sub_000ddb0()) {
            sprintf(text, "MEM USAGE - G(%u K), IO(%u K) - '%s'",
                    used5 >> 10, used6 >> 10, g_156a488->field_2f58);
            sub_09af240("christian_gyrling@naughtydog.com", text, "");
        }
    } else {
        // The allocation results are discarded.
        if (sub_0c7d010(0xc) != 0) {
            uint64_t size = sub_0c7d010(0xc);
            ctx.field_00 = 5;
            sub_0c812c0(size, &ctx, 4);
        }
        if (sub_0c7d010(0xe) != 0) {
            uint64_t size = sub_0c7d010(0xe);
            ctx.field_00 = 6;
            sub_0c812c0(size, &ctx, 4);
        }
    }

    ctx.field_00 = 5;
    RegisterAllocator(&ctx, 0);
    ctx.field_00 = 6;
    RegisterAllocator(&ctx, 0);
    // NOTE: the original uses a separate stack temporary for every context
    // value (rbp-0x28, -0x30, -0x38, -0x40, -0xc8, -0xd0); one variable is
    // reused here because no temporary is read after its call returns.
}

// @func 0x000108b0
// Empty function (single 'ret').  Its address is handed to sub_0c6fc70 by
// SystemInit as the random-number hook (Unk_RandomHook), so it takes the seed
// argument and ignores it.
void sub_00108b0(uint32_t)
{
}

// @func 0x000108c0
// Name evidence: the function-name argument of both asserts below is the
// string 'SystemConfig'; main prints 'SystemConfig() returned failure!' when
// this function returns > 0.  Parameter name 'aArgv' is from the assert text.
int SystemConfig(int aArgc, char **aArgv)
{
    g_1b76710[0] = 0;
    g_16018a0[0] = 0;

    if (aArgc > 1) {
        int i = 1;
        do {
            const char *arg = aArgv[i];
            if (strcasecmp(arg, "realuser") == 0) {
                ++i;
                if (i >= aArgc) {
                    sub_0c84610(6);
                    sub_0c84a70("No real user specified\n");
                    exit(1);
                }
                const char *value = aArgv[i];
                if (!(strlen(value) < 0x20)) {   // kMaxRealUserNameLength == 0x20 (constant in the compare)
                    RECON_ASSERT_FAIL("strlen(aArgv[i]) < kMaxRealUserNameLength", kThisFile,
                                      "SystemConfig", "", 0x189);
                    value = aArgv[i];            // reloaded after the trap
                }
                strcpy(g_1b76710, value);
            } else if (strcasecmp(arg, "redisuser") == 0) {
                ++i;
                if (i >= aArgc) {
                    sub_0c84610(6);
                    sub_0c84a70("No redis user specified\n");
                    exit(1);
                }
                const char *value = aArgv[i];
                if (!(strlen(value) < 0x40)) {
                    RECON_ASSERT_FAIL("strlen(aArgv[i]) < 64", kThisFile, "SystemConfig", "", 0x195);
                    value = aArgv[i];            // reloaded after the trap
                }
                strcpy(g_16018a0, value);
            }
            ++i;
        } while (i < aArgc);
    }
    return 0;
}

// @func 0x00010a60
// Name evidence: main prints 'SystemInit() returned failure!' when this
// function returns > 0 (second step, after SystemConfig).  Always returns 0.
int SystemInit(int argc, char **argv)
{
    sub_0c82020();
    sub_0041340();
    sub_09b3220();
    sub_0c86aa0(&sub_083a600);
    sub_0c86ab0(&sub_083a780);
    RegisterSysModuleConfig("single-player", &g_15181c0);

    Unk_MemoryMapEntry *mapA = sub_02f5e30();   // r12  -> g_14a58c0
    Unk_MemoryMapEntry *mapB = sub_02f5d20();   // [rbp-0xb0] -> g_151a4f0
    Unk_MemoryMapEntry *mapC = sub_02f5f40();   // rbx  -> g_14a6b80
    int neoMode = sceKernelIsNeoMode();         // r15d

    bool highresCapture = false;                // cl
    for (int64_t i = 0; i < (int64_t)argc; ++i) {
        if (strcmp(argv[i], "highres-capture") == 0) {
            highresCapture = true;
            break;
        }
    }

    bool flag;                                  // al, passed zero-extended in r8d
    if (neoMode != 0) {
        SetMemoryMap(mapB);
        size_t directMemory = sceKernelGetDirectMemorySize();
        if (directMemory == 0x140000000ull)
            flag = false;
        else
            flag = (directMemory != 0x120000000ull);
    } else {
        SetMemoryMap(highresCapture ? mapC : mapA);
        size_t directMemory = sceKernelGetDirectMemorySize();
        flag = (directMemory != 0x120000000ull);
    }

    sub_0c7ff10(argc, argv, "single-player", 0, (uint32_t)flag);
    InitializeThreadAllocStack();
    g_19734d0 = 0;
    sub_0671be0();
    sub_0c86a70();
    g_17151f8 = __rdtsc();
    sub_0c6fc70(&sub_00108b0);
    InitializeNetwork();
    sub_0c6f8e0(0x22bf865);
    sub_0008420(argc, argv);

    Unk_AllocContext ctx;
    ctx.field_00 = 5;                           // [rbp-0x98]
    PushAllocator(&ctx, "", 0, "");             // both strings are the same "" literal (0x108a88e)
    sub_00098e0();

    uint64_t   tempSize = sub_0c7d010(0x14);    // rbx, full 64 bits kept
    ctx.field_00 = 5;                           // [rbp-0xa0]
    void *tempMem = sub_0c812c0(tempSize, &ctx, 0x400);
    InitializeScopedTempAllocSystem(tempMem, tempSize, 0x20);

    bool noRedis = false;
    for (int64_t i = 0; i < (int64_t)argc; ++i) {
        if (strcmp(argv[i], "noredis") == 0) {
            noRedis = true;
            break;
        }
    }
    if (noRedis) {
        g_153d930.field_15 = 1;
    } else if (g_153d930.field_15 == 0) {
        sub_0671e00();                          // empty function in this build
    }

    uint64_t jobSize = (uint32_t)sub_0c7d010(0x13);   // mov ebx, eax: truncated to 32 bits
    ctx.field_00 = 7;                           // [rbp-0x30]
    void *jobMem = sub_0c812c0(jobSize, &ctx, 0x80);

    Unk_c695e0_params params;                   // [rbp-0x90], 0x58 bytes
    params.field_00 = jobMem;
    params.field_08 = jobSize;
    params.field_10 = 0;
    // 32 bytes copied from rodata 0x108a740:
    params.field_18 = 0x300000;
    params.field_20 = 0x800;
    params.field_28 = 0x400;
    params.field_30 = 6;
    // 32 bytes copied from rodata 0x108a720:
    params.field_38 = 0x80;
    params.field_40 = 0x20;
    params.field_48 = 0x10000;
    params.field_50 = 0x80000;
    sub_0c695e0(&params);

    sub_0c84570();                              // empty function in this build
    return 0;
}

// @func 0x00010d40
// Called by _start (0x6d1e10) as main(argc, argv, 0); the third argument is
// never read.  The six stage names come from the failure messages below.
int main(int argc, char **argv)
{
    // The store to g_1524a70.field_c8 precedes the printf call in the original.
    int buildNumber = g_108e120;                // rodata constant, 2863488 in this image
    g_1524a70.field_c8 = buildNumber;
    // INFERRED: the two literals are most likely __DATE__ and __TIME__.
    printf("===> build %d (%s @ %s)\n", buildNumber, "Sep 30 2020", "12:26:54");

    InitExceptionHandler();

    if (SystemConfig(argc, argv) > 0) {
        puts("SystemConfig() returned failure!");
        return 1;
    }
    if (SystemInit(argc, argv) > 0) {
        puts("SystemInit() returned failure!");
        return 1;
    }
    if (GameConfig(argc, argv) > 0) {
        puts("GameConfig() returned failure!");
        return 1;
    }
    if (GameInit() > 0) {
        sub_0c84610(6);
        sub_0c84a70("GameInit() failed to initialize!\n");
        return 1;
    }
    if (GameLoop() > 0) {
        sub_0c84610(6);
        sub_0c84a70("GameLoop() returned failure!\n");
        // falls through: GameClose still runs
    }
    if (GameClose() > 0) {
        sub_0c84610(6);
        sub_0c84a70("GameClose() returned failure!\n");
        return 1;
    }
    sub_0c82070();                              // empty function in this build
    return 0;
}
