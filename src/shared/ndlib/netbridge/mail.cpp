// Partial reconstruction of TU 1053.
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/netbridge/mail.cpp
// Only the one function called from common-main-ps4.cpp is here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <string.h>

#include "unk/startup.h"

// @func 0x009af240
// Called by sub_0010730 as (recipient address, formatted text, "").
// INFERRED: a 'send mail (to, subject, body)' helper; the three callees are in
// the same TU and are not reconstructed.  Original name UNRESOLVED.
// UNRESOLVED: return type (ends in a tail jump to sub_09af050, so whatever that
// returns is passed through); width of the zero arguments (xor edx,edx /
// xor ecx,ecx).
void sub_09af240(const char *a0, const char *a1, const char *a2)
{
    sub_09ade50(a0, a1, 0, 0);
    sub_09ae6e0(a2, (uint32_t)strlen(a2), 0);
    sub_09af050();   // tail call
}
