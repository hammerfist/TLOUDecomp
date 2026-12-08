// Reconstruction of TU 46 (0x41340..0x413b1, 1 function).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00041340
// First game-specific call made by SystemInit: registers nine product-config
// objects that sit 0x1d0 bytes apart in .data.  Original name UNRESOLVED.
void sub_0041340(void)
{
    RegisterProductConfig(&g_1518570);
    RegisterProductConfig(&g_1518740);
    RegisterProductConfig(&g_1518910);
    RegisterProductConfig(&g_1518ae0);
    RegisterProductConfig(&g_1518cb0);
    RegisterProductConfig(&g_1518e80);
    RegisterProductConfig(&g_1519050);
    RegisterProductConfig(&g_1519220);
    RegisterProductConfig(&g_15193f0);   // tail call
}
