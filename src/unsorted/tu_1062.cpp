// Partial reconstruction of TU 1062 (0x9b3040..0x9b33ee, 7 functions).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x009b3220
// Resets a block of global flags; third call made by SystemInit.  The stores
// are listed in the order the original performs them.  Original name
// UNRESOLVED.
void sub_09b3220(void)
{
    g_17151f8 = 0;
    g_1715200 = 0;
    g_1715208 = 0;
    g_1524a60 = 1;
    g_1715210 = 0;
    g_1715211 = 0;
    g_1715212 = 0;
    g_17152a0 = 0;
    g_17152a1 = 0;
    g_17152a2 = 0;
    g_17152a3 = 0;
    g_1715220 = 0;
    g_17152a4 = 1;
    g_17152a5 = 1;
    g_17152a6 = 0;
    g_17152a7 = 0;
    g_17152a8 = 0;
    g_17152a9 = 0;
}

// @func 0x009b32f0
// Returns the byte g_1715211 (cleared by sub_09b3220).  GameLoop returns
// immediately when it is non-zero.  Original name UNRESOLVED.
bool sub_09b32f0(void)
{
    return g_1715211;
}

#include "unk/nd-tu-statics.h"
// @func 0x009b3040 sym=_ZL11sub_09b3040PcmPKcz
// @func 0x009b3100 sym=_ZL11sub_09b3100PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b3040, sub_09b3100)

#include <x86intrin.h>

// @func 0x009b32e0
void sub_09b32e0() { g_1715211=1; }

// @func 0x009b3300
float sub_09b3300() {
    uint64_t ticks=__rdtsc()-g_17151f8;
    return float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
}

// @func 0x009b33b0
bool sub_09b33b0() {
    if (!g_17152a2) return false;
    g_17152a3=1;
    while (g_17152a2) sub_0c823f0(1);
    g_17152a3=0;
    return true;
}
