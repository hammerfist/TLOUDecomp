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
    // One context object per call: each has its own stack slot, written just before the call.
    Unk_AllocContext ctx2 = {2};
    sub_0c7a6c0(map, &ctx2, 0x120000000ull, 0);
    Unk_AllocContext ctx3 = {3};
    sub_0c7a6c0(map, &ctx3, 0x20000000, 0);
    Unk_AllocContext ctx4 = {4};
    sub_0c7a6c0(map, &ctx4, 0x30000000, 0);
    Unk_AllocContext ctx5 = {5};
    sub_0c7a6c0(map, &ctx5, sub_0c7a680(map, 2), 0);
    Unk_AllocContext ctx6 = {6};
    sub_0c7a6c0(map, &ctx6, sub_0c7a680(map, 3), 0);
    Unk_AllocContext ctx7 = {7};
    sub_0c7a6c0(map, &ctx7, sub_0c7a680(map, 7), 0);
    Unk_AllocContext ctx8 = {8};
    sub_0c7a6c0(map, &ctx8, sub_0c7a680(map, 0xa), 0);
    return map;
}
