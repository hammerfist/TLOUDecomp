// Partial reconstruction of TU 1518 (0xc81ff0..0xc82d03, 34 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/thread-ps4.cpp
// Only the two functions called directly by SystemInit / main are here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00c82020
// First call made by SystemInit: zeroes two thread-local 8-byte slots of the
// calling (main) thread.  Original name UNRESOLVED.
void sub_0c82020(void)
{
    tls_m0a8 = 0;
    tls_m0a0 = 0;
}

// @func 0x00c82070
// Empty function (single 'ret').  Last call made by main on the success path.
// Original name UNRESOLVED.
void sub_0c82070(void)
{
}
