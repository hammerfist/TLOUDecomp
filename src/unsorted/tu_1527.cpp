// Reconstruction of TU 1527 (0xc86a70..0xc86a98, 1 function).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <x86intrin.h>

#include "unk/startup.h"

// @func 0x00c86a70
// Records the TSC frequency and the current TSC value.  Called once by
// SystemInit.  Original name UNRESOLVED.
void sub_0c86a70(void)
{
    g_153d958 = sceKernelGetTscFrequency();
    g_1b76778 = __rdtsc();
}
