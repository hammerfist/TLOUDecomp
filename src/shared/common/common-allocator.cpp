// Partial reconstruction of TU 2 (0x7e90..0xb6f4, 41 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-allocator.cpp
// Only the one small function called directly by SystemInit is here; the large
// initialiser at 0x8420 (3712 bytes) is not reconstructed.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x000098e0
// Two instructions: 'lea rdi, [g_15650f0]; jmp sub_0c7e4c0'.  The callee's
// assert text names it 'MakeThreadSafe'.
void sub_00098e0(void)
{
    MakeThreadSafe(&g_15650f0);   // tail call
}
