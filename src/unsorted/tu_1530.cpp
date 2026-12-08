// Partial reconstruction of TU 1530 (0xc86c30..0xc86d6a, 8 functions).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00c86c80
// Reads the thread-local slot tls_m098 through sub_0c82380 (thread-ps4.cpp,
// which simply returns its argument).  sub_0c84a70 uses the low 32 bits as the
// current message channel.  Original name UNRESOLVED.
uint64_t sub_0c86c80(void)
{
    return sub_0c82380(tls_m098);          // tail call
}

// @func 0x00c86ca0
// Writes the thread-local slot tls_m098 through sub_0c82390 (thread-ps4.cpp,
// '*slot = value').  Original name UNRESOLVED.
void sub_0c86ca0(uint64_t value)
{
    sub_0c82390(&tls_m098, value);         // tail call
}
