// Partial reconstruction of TU 1490 (contains 0xc6f8e0 and 0xc6fc70).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00c6f8e0
// Fills the five-word state g_1aa4910 from a seed with the recurrence
// x' = x * 0x1c8e815 - 1 (32-bit wrap-around).  The hook g_153d918 is called
// first and its result is ignored.  SystemInit calls this with 0x22bf865.
// Original name UNRESOLVED.
void sub_0c6f8e0(uint32_t seed)
{
    g_153d918();

    uint32_t x = seed * 0x1c8e815u - 1;
    g_1aa4910[0] = x;
    x = x * 0x1c8e815u - 1;
    g_1aa4910[1] = x;
    x = x * 0x1c8e815u - 1;
    g_1aa4910[2] = x;
    x = x * 0x1c8e815u - 1;
    g_1aa4910[3] = x;
    x = x * 0x1c8e815u - 1;
    g_1aa4910[4] = x;
}

// @func 0x00c6fc70
// Stores the hook called by sub_0c6f8e0.  Original name UNRESOLVED.
void sub_0c6fc70(Unk_VoidFn fn)
{
    g_153d918 = fn;
}
