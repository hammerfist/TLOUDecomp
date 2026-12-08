// Partial reconstruction of TU 1530 (0xc86c30..0xc86d6a, 8 functions).
// No source-path string is attributed to this TU.
//
// Status: compiles (tlou.py build); see the DB for per-function status.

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

// The remaining functions follow one pattern for two thread-local slots
// (tls_m098, tls_m090): create stores the result of sub_0c82060 (returns 0),
// destroy passes the slot to sub_0c82080 (empty), get/set go through
// sub_0c82380 / sub_0c82390. INFERRED: an inlined thread-local-storage wrapper
// of thread-ps4.cpp whose key functions are no-ops on this platform.

// @func 0x00c86c30
// Create for tls_m098. Original name UNRESOLVED.
void sub_0c86c30(void)
{
    tls_m098 = sub_0c82060();
}

// @func 0x00c86c60
// Destroy for tls_m098. Original name UNRESOLVED.
void sub_0c86c60(void)
{
    sub_0c82080(tls_m098);               // tail call
}

// @func 0x00c86cd0
// Create for tls_m090. Original name UNRESOLVED.
void sub_0c86cd0(void)
{
    tls_m090 = sub_0c82060();
}

// @func 0x00c86d00
// Destroy for tls_m090. Original name UNRESOLVED.
void sub_0c86d00(void)
{
    sub_0c82080(tls_m090);               // tail call
}

// @func 0x00c86d20
// Get for tls_m090. Original name UNRESOLVED.
uint64_t sub_0c86d20(void)
{
    return sub_0c82380(tls_m090);        // tail call
}

// @func 0x00c86d40
// Set for tls_m090. Original name UNRESOLVED.
void sub_0c86d40(uint64_t value)
{
    sub_0c82390(&tls_m090, value);       // tail call
}
