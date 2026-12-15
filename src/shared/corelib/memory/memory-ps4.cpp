// Reconstruction of TU 1512 (0xc7f820..0xc80512, 11 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-ps4.cpp
//
// Contents: the sys-module (PRX) configuration registry and stack
// (Register / AddPersistent / Push / Pop / SwitchSysModuleConfig), the memory
// system initialiser 'Init' (0xc7ff10, called by SystemInit) and its shutdown
// counterpart (0xc80490, called by GameClose).
//
// RegisterSysModuleConfig was written by the startup pilot (recon-a); the rest
// by recon-e.

#include <stdio.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/corelib-memory.h"

// .bss counters owned by the sys-module registry and stacks.
uint32_t g_numSysModuleConfigs;           // 0x1aa9f70
uint32_t g_sysModuleStackSize;           // 0x1aaa020
uint32_t g_persistentSysModuleStackSize; // 0x1aaa024

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-ps4.cpp";

// Lookup by name among the registered configurations (body of sub_0c7f9d0,
// inlined into its callers).
static inline Unk_SysModuleConfigEntry *FindSysModuleConfig(const char *name)
{
    uint32_t n = g_numSysModuleConfigs;
    if (!name)
        return NULL;
    for (uint64_t i = 0; i < n; ++i) {
        if (strcmp(g_1aa9d90[i].field_00, name) == 0)
            return &g_1aa9d90[i];
    }
    return NULL;
}

static inline const Unk_SysModuleListEntry *ModuleList(const Unk_SysModuleConfigEntry *config)
{
    return (const Unk_SysModuleListEntry *)config->field_20;
}

static inline bool ListContains(const Unk_SysModuleListEntry *list, uint32_t id)
{
    if (!list)
        return false;
    for (; list->field_00 != 0; ++list) {
        if (list->field_00 == id)
            return true;
    }
    return false;
}

// @func 0x00c7f820
// Name evidence: the function-name argument of the assert is the string
// 'RegisterSysModuleConfig'; 'g_numSysModuleConfigs' and 'kMaxSysModuleConfigs'
// (10, the constant in the compare) are from the assert text.
// SystemInit calls it as ("single-player", &g_15181c0).
void RegisterSysModuleConfig(const char *name, void *config)
{
    if (!(g_numSysModuleConfigs < 0xa)) {
        RECON_ASSERT_FAIL("g_numSysModuleConfigs < kMaxSysModuleConfigs", kThisFile,
                          "RegisterSysModuleConfig", "", 0x1e);
    }

    Unk_SysModuleConfigEntry entry;          // [rbp-0x48], 0x30 bytes
    strcpy(entry.field_00, name);            // no length check
    entry.field_20 = config;
    // entry.field_28 is left uninitialised and is copied as-is.

    uint32_t index = g_numSysModuleConfigs;
    g_numSysModuleConfigs = index + 1;
    g_1aa9d90[index] = entry;                // 0x30-byte copy (two overlapping 32-byte moves)
}

// @func 0x00c7f8c0
// Name evidence: assert function-name string 'AddPersistentSysModuleConfig';
// 'g_persistentSysModuleStackSize' (limit 5) and 'pNewConfig' are from the
// assert texts.  Appends (config, flag) to the persistent stack; a missing
// configuration asserts and stores NULL.  Meaning of the flag UNRESOLVED.
void AddPersistentSysModuleConfig(const char *name, bool flag)
{
    RECON_ASSERT(g_persistentSysModuleStackSize < 5, "g_persistentSysModuleStackSize < 5",
                 kThisFile, "AddPersistentSysModuleConfig", 0x78);
    Unk_SysModuleConfigEntry *pNewConfig = FindSysModuleConfig(name);
    if (!pNewConfig) {
        RECON_ASSERT_FAIL("pNewConfig", kThisFile, "AddPersistentSysModuleConfig", "", 0x7d);
        pNewConfig = NULL;
    }
    uint32_t n = g_persistentSysModuleStackSize;
    g_1aa9f80[n].field_00 = pNewConfig;
    g_persistentSysModuleStackSize = n + 1;
    g_1aa9f80[n].field_08 = flag;
}

// @func 0x00c7f9d0
// Registered configuration with the given name (strcmp), or NULL; NULL name
// gives NULL.  Inlined into the functions around it.
Unk_SysModuleConfigEntry *sub_0c7f9d0(const char *name)
{
    return FindSysModuleConfig(name);
}

// @func 0x00c7fa30
// Name evidence: assert function-name string 'PushSysModuleConfig';
// 'g_sysModuleStackSize' (limit 5) and 'pNewConfig' are from the assert
// texts.  Switches the loaded PRX set from the current top configuration to
// the named one, pushes it, and publishes its field_28 as the dynamic-PRX
// memory figure (g_1aaa028.field_10).
void PushSysModuleConfig(const char *name)
{
    RECON_ASSERT(g_sysModuleStackSize < 5, "g_sysModuleStackSize < 5", kThisFile,
                 "PushSysModuleConfig", 0xa7);
    Unk_SysModuleConfigEntry *pNewConfig = FindSysModuleConfig(name);
    if (!pNewConfig) {
        RECON_ASSERT_FAIL("pNewConfig", kThisFile, "PushSysModuleConfig", "", 0xac);
        pNewConfig = NULL;
    }

    puts("---------------------------------------------------");
    printf("Pushing sys module configuration '%s'\n", pNewConfig->field_00);
    puts("---------------------------------------------------");

    Unk_SysModuleConfigEntry *pOld = NULL;
    if (g_sysModuleStackSize != 0)
        pOld = g_1aa9fd0[g_sysModuleStackSize - 1].field_00;
    SwitchSysModuleConfig(pOld, pNewConfig);

    uint32_t n = g_sysModuleStackSize;
    g_sysModuleStackSize = n + 1;
    g_1aa9fd0[n].field_00 = pNewConfig;
    g_1aa9fd0[n].field_08 = 0;
    g_1aaa028.field_10 = (uint32_t)pNewConfig->field_28;
}

// @func 0x00c7fb90
// Name evidence: assert function-name string 'SwitchSysModuleConfig'
// ('res == 0' at lines 0x34, 0x4e, 0x6e).
//  * pOld and no pNew: unload every module of pOld (no message, line 0x34),
//    and stop.
//  * pOld and pNew: unload ("Unloading PRX") the modules of pOld that pNew
//    does not list (line 0x4e).
//  * then load ("Loading PRX") the modules of pNew that pOld does not list
//    (line 0x6e).  pNew is not NULL-checked on this path.
void SwitchSysModuleConfig(const Unk_SysModuleConfigEntry *pOld, const Unk_SysModuleConfigEntry *pNew)
{
    if (pOld) {
        const Unk_SysModuleListEntry *oldList = ModuleList(pOld);
        if (!pNew) {
            if (oldList) {
                for (const Unk_SysModuleListEntry *e = oldList; e->field_00 != 0; ++e) {
                    int res = sceSysmoduleUnloadModule((uint16_t)e->field_00);
                    RECON_ASSERT(res == 0, "res == 0", kThisFile, "SwitchSysModuleConfig", 0x34);
                }
            }
            return;
        }
        if (oldList) {
            for (const Unk_SysModuleListEntry *e = oldList; e->field_00 != 0; ++e) {
                if (ListContains(ModuleList(pNew), e->field_00))
                    continue;
                printf("Unloading PRX '%s'\n", e->field_08);
                int res = sceSysmoduleUnloadModule((uint16_t)e->field_00);
                RECON_ASSERT(res == 0, "res == 0", kThisFile, "SwitchSysModuleConfig", 0x4e);
            }
        }
    }

    const Unk_SysModuleListEntry *newList = ModuleList(pNew);
    if (!newList)
        return;
    for (const Unk_SysModuleListEntry *e = newList; e->field_00 != 0; ++e) {
        if (pOld && ListContains(ModuleList(pOld), e->field_00))
            continue;
        printf("Loading PRX '%s'\n", e->field_08);
        int res = sceSysmoduleLoadModule((uint16_t)e->field_00);
        RECON_ASSERT(res == 0, "res == 0", kThisFile, "SwitchSysModuleConfig", 0x6e);
    }
}

// @func 0x00c7fe20
// Name evidence: assert function-name string 'PopSysModuleConfig'
// ('g_sysModuleStackSize > 0', line 0xc8).  Pops the top configuration and
// switches back to the one below it (or to none), printing the same
// "Pushing ..." banner as PushSysModuleConfig.
void PopSysModuleConfig(void)
{
    uint32_t n = g_sysModuleStackSize;
    if (n == 0) {
        RECON_ASSERT_FAIL("g_sysModuleStackSize > 0", kThisFile, "PopSysModuleConfig", "", 0xc8);
        n = g_sysModuleStackSize;                    // reloaded after the trap
    }
    uint32_t top = n - 1;
    g_sysModuleStackSize = top;
    Unk_SysModuleConfigEntry *pOld = g_1aa9fd0[top].field_00;
    uint32_t dynamicPrxSize = 0;
    if (top != 0) {
        Unk_SysModuleConfigEntry *pNew = g_1aa9fd0[n - 2].field_00;
        puts("---------------------------------------------------");
        printf("Pushing sys module configuration '%s'\n", pNew->field_00);
        puts("---------------------------------------------------");
        SwitchSysModuleConfig(pOld, pNew);
        if (pNew)
            dynamicPrxSize = (uint32_t)pNew->field_28;
    } else {
        SwitchSysModuleConfig(pOld, NULL);
    }
    g_1aaa028.field_10 = dynamicPrxSize;
}

// @func 0x00c7ff00
// Returns 0 (identity UNRESOLVED; 1 caller).
int sub_0c7ff00(void)
{
    return 0;
}

// @func 0x00c7ff10
// Name evidence: assert function-name string 'Init' ('success', line 0x1aa).
// The memory system initialiser called by SystemInit as
// (argc, argv, "single-player", 0, flag).  Steps:
//  1. create the thread-local slots (sub_0c7cc00); read the memory-map sizes
//     of ids 2, 3, 7 and 0xa;
//  2. clear g_1aaa028, the allocator table and the AllocStack pool, and
//     point the pool at g_1ae6380[0x100];
//  3. command line: 'memtest' sets g_1ae6141; 'nodebugmem' disables the debug
//     area; 'emuletestkit' disables it too and, when 'flag' is set, reserves a
//     256 MiB 'Game Dummy' area and takes 256 MiB off the available memory;
//  4. g_1ae6140 = flag; OS size = (flag ? 512 MiB : 256 MiB) - dummy share;
//     push the named sys-module configuration and print the memory figures;
//  5. create the 'Game Garlic' (id 3), 'Game Direct Onion' (id 2), 'Game
//     Flexible Onion' (id 7) and, when allowed and flag is set, 'Game Debug'
//     (id 0xa) areas;
//  6. with 'memtest': test four areas, print the time taken, assert success.
// a3 (ecx) is not read.  The meaning of 'flag' is UNRESOLVED (startup passes
// a value derived from the direct-memory size).
void sub_0c7ff10(int argc, char **argv, const char *name, uint32_t a3, uint32_t flag)
{
    sub_0c7cc00();
    uint64_t sizeDirectOnion   = sub_0c7d010(2);
    uint64_t sizeGarlic        = sub_0c7d010(3);
    uint64_t sizeFlexibleOnion = sub_0c7d010(7);
    uint64_t sizeDebug         = sub_0c7d010(0xa);

    memset(&g_1aaa028, 0, sizeof(g_1aaa028));
    memset(g_1ae6150, 0, 0x218);
    __atomic_store_n(&g_1b5e380.field_00, (int64_t)0, __ATOMIC_SEQ_CST);
    g_1b5e380.field_20[0] = 0;
    g_1b5e380.field_20[1] = 0;
    g_1b5e380.field_20[2] = 0;
    g_1b5e380.field_20[3] = 0;
    g_1b5e380.field_40 = g_1ae6380;
    g_1b5e380.field_48 = 0x100;

    bool allowDebug = true;
    bool emulateTestKit = false;
    for (int i = argc; i != 0; --i, ++argv) {
        const char *arg = *argv;
        if (strcmp(arg, "memtest") == 0) {
            g_1ae6141 = 1;
        } else if (strcmp(arg, "nodebugmem") == 0) {
            allowDebug = false;
            emulateTestKit = false;
        } else if (strcmp(arg, "emuletestkit") == 0) {
            allowDebug = false;
            emulateTestKit = true;
        }
    }

    g_1ae6140 = (uint8_t)flag;
    uint32_t dummyShare = 0;
    if (emulateTestKit && (uint8_t)flag == 1) {
        sub_0c7b920(&g_1ad20d0, 0x10000000, 0, "Game Dummy");
        sub_0c7bcc0(&g_1ad20d0);
        g_1aaa028.field_04 += 0xf0000000;
        dummyShare = g_1aaa028.field_00;
    }
    g_1aaa028.field_18 = (g_1ae6140 ? 0x20000000u : 0x10000000u) - dummyShare;

    PushSysModuleConfig(name);
    printf("Observed OS Size is                                  %6d MB\n", g_1aaa028.field_18 >> 20);
    printf("Observed Total User Memory is                        %6d MB\n", g_1aaa028.field_00 >> 20);
    printf("Observed Available User Memory is                    %6d MB\n", g_1aaa028.field_04 >> 20);
    const float kToKiB = 1.0f / 1024.0f;                 // float constant at 0x119abb8
    printf("Observed Code And Data Size is                       %6.3f MB\n",
           (double)((float)g_1aaa028.field_08 * kToKiB * kToKiB));
    printf("Observed Mem Used By Persistent PRXs is              %6.3f MB\n",
           (double)((float)g_1aaa028.field_0c * kToKiB * kToKiB));
    printf("Observed Mem Used By Dynamic PRXs is                 %6.3f MB\n",
           (double)((float)g_1aaa028.field_10 * kToKiB * kToKiB));

    sub_0c7b920(&g_1ab2070, sizeGarlic, 1, "Game Garlic");
    sub_0c7bcc0(&g_1ab2070);
    sub_0c7b920(&g_1aaa058, sizeDirectOnion, 0, "Game Direct Onion");
    sub_0c7bcc0(&g_1aaa058);
    sub_0c7b920(&g_1aba088, sizeFlexibleOnion, 2, "Game Flexible Onion");
    sub_0c7bcc0(&g_1aba088);
    if (sizeDebug != 0 && allowDebug && g_1ae6140) {
        sub_0c7b920(&g_1ac20a0, sizeDebug, 0, "Game Debug");
        sub_0c7bcc0(&g_1ac20a0);
    }

    if (sub_0c7cc40()) {
        uint64_t start = __rdtsc();
        puts("Verifying DRAM, Global mem...");
        // sub_0c7bfc0 = size in MiB; sub_0c771e0 counts 16-byte units.
        bool okGlobal = sub_0c771e0(sub_0c7ba60(&g_1aaa058),
                                    (sub_0c7bfc0(&g_1aaa058) << 16) & 0xfff0000);
        puts("Verifying DRAM, IO mem...");
        bool okIo = sub_0c771e0(sub_0c7ba60(&g_1ab2070), (sub_0c7bfc0(&g_1ab2070) << 16) & 0xfff0000);
        puts("Verifying DRAM, Debug mem...");
        bool okDebug = sub_0c771e0(sub_0c7ba60(&g_1ac20a0), (sub_0c7bfc0(&g_1ac20a0) << 16) & 0xfff0000);
        puts("Verifying DRAM, Debug IO mem...");
        bool okDebugIo = sub_0c771e0(sub_0c7ba60(&g_1aca0b8), (sub_0c7bfc0(&g_1aca0b8) << 16) & 0xfff0000);

        uint64_t elapsed = __rdtsc() - start;
        uint64_t freq = g_153d958;
        uint64_t whole = elapsed / freq;
        uint64_t rest = elapsed - whole * freq;
        float seconds = (float)whole + (float)rest / (float)freq;
        printf("DRAM memtest took %0.2f seconds to complete\n", (double)seconds);

        bool success = okGlobal && okIo && okDebug && okDebugIo;
        RECON_ASSERT(success, "success", kThisFile, "Init", 0x1aa);
    }
}

// @func 0x00c80480
// Returns 0 (identity UNRESOLVED; 0 callers).
int sub_0c80480(void)
{
    return 0;
}

// @func 0x00c80490
// Memory system shutdown (called by GameClose): pops every sys-module
// configuration, releases the seven memory areas and destroys the
// thread-local slots (sub_0c7cc20, tail call).
void sub_0c80490(void)
{
    while (g_sysModuleStackSize != 0)
        PopSysModuleConfig();
    sub_0c7ba40(&g_1ada0e8);
    sub_0c7ba40(&g_1ad20d0);
    sub_0c7ba40(&g_1aaa058);
    sub_0c7ba40(&g_1ab2070);
    sub_0c7ba40(&g_1ac20a0);
    sub_0c7ba40(&g_1aca0b8);
    sub_0c7ba40(&g_1aba088);
    sub_0c7cc20();
}

// @func 0x00c80510
// Returns 0 (identity UNRESOLVED; 0 callers).
int sub_0c80510(void)
{
    return 0;
}
