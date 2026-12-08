// Partial reconstruction of TU 1523 (0xc843d0..0xc85291, 38 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/util/msg.cpp
// Only the three functions used by the startup path are here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <stdarg.h>

#include "unk/startup.h"

// @func 0x00c84570
// Empty function (single 'ret').  Last call made by SystemInit.
// Original name UNRESOLVED.
void sub_0c84570(void)
{
}

// @func 0x00c84610
// Selects the calling thread's current message channel (482 callers; the
// startup path always passes 6 immediately before sub_0c84a70).
// 'mov edi, edi; jmp sub_0c86ca0': the 32-bit argument is zero-extended.
// Original name UNRESOLVED.
void sub_0c84610(uint32_t channel)
{
    sub_0c86ca0((uint64_t)channel);          // tail call
}

// @func 0x00c84a70
// printf-style message output with the fixed prefix "ERROR: " (264 callers).
// Writes to the output object bound to the calling thread's current channel.
// Original name UNRESOLVED.
void sub_0c84a70(const char *fmt, ...)
{
    uint32_t channel = (uint32_t)sub_0c86c80();
    if (g_1b766f8)
        channel = g_1b766f8(channel);

    Unk_MsgOutput *out = g_1b76620[channel];  // no range check
    if (out) {
        va_list args;
        va_start(args, fmt);
        out->vtbl->slot_48(out, 1);
        out->vtbl->slot_30(out, fmt, args, "ERROR: ");   // rdx = address of the va_list
        out->vtbl->slot_48(out, 0);
        // (no va_end code is emitted)
    }
}
