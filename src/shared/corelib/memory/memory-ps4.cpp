// Partial reconstruction of TU 1512.
// Original path (string in the image, used as __FILE__ by the assert below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-ps4.cpp
// Only RegisterSysModuleConfig is here; the large initialiser at 0xc7ff10
// (1385 bytes), also called by SystemInit, is not reconstructed.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <string.h>

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-ps4.cpp";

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
