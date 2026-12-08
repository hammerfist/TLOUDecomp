// Reconstruction of TU 372 (single function 0x2f5e30, 257 bytes).
// No source-path string is attributed to this TU.
//
// The three functions 0x2f5d20, 0x2f5e30 and 0x2f5f40 (TUs 371, 372, 373) are
// instruction-for-instruction identical except for the table address and the
// first expected size.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x002f5e30
// Checks the memory-map table g_14a58c0 (.data.rel.ro) against expected per-context
// totals and returns the table.  sub_0c7a6c0 is in memory-map.cpp and its own
// assert text names it 'ValidateContext'; sub_0c7a680 returns the size of the
// entry with the given id.  Original name of this function UNRESOLVED.
Unk_MemoryMapEntry *sub_02f5e30(void)
{
    Unk_MemoryMapEntry *map = g_14a58c0;
    Unk_AllocContext    ctx;   // the original uses one stack temporary per call

    ctx.field_00 = 2;
    sub_0c7a6c0(map, &ctx, 0x120000000ull, 0);
    ctx.field_00 = 3;
    sub_0c7a6c0(map, &ctx, 0x20000000, 0);
    ctx.field_00 = 4;
    sub_0c7a6c0(map, &ctx, 0x30000000, 0);
    ctx.field_00 = 5;
    sub_0c7a6c0(map, &ctx, sub_0c7a680(map, 2), 0);
    ctx.field_00 = 6;
    sub_0c7a6c0(map, &ctx, sub_0c7a680(map, 3), 0);
    ctx.field_00 = 7;
    sub_0c7a6c0(map, &ctx, sub_0c7a680(map, 7), 0);
    ctx.field_00 = 8;
    sub_0c7a6c0(map, &ctx, sub_0c7a680(map, 0xa), 0);
    return map;
}
