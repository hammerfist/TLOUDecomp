// Reconstruction of TU 1522 (0xc84100..0xc843c5, 9 functions).
// No source-path string is attributed to this TU (it sits just before msg.cpp,
// TU 1523). File name UNRESOLVED.
//
// Content: the base class of the message-output objects used by msg.cpp
// (Unk_MsgOutput in unk/startup.h) and ANSI colour escape tables.
//
// Base vtable vt_14f4f00 (address point 0x14f4f10, no references in code:
// abstract, its constructor is always inlined away):
//   +0x00 sub_0c843b0  destructor (empty)          +0x08 sub_0c843c0  deleting destructor
//   +0x10 sub_0bef890  (empty, shared from TU 1391) +0x18 __cxa_pure_virtual
//   +0x20 __cxa_pure_virtual  (write a C string; called by every slot below)
//   +0x28 sub_0c84160  printf-style                 +0x30 sub_0c84240  vprintf with prefix
//   +0x38 sub_0c84150  (empty)                      +0x40 sub_0c842e0  set RGB colour
//   +0x48 sub_0c84380  set palette colour
// The same five functions fill slots +0x28..+0x48 of the derived vtables
// 0x14f2820, 0x14f28b8 (TU 1391 region) and 0x14f5040, 0x14f50d8 (msg-mem.cpp).
// Slot +0x30 and +0x48 match the Unk_MsgOutput_vtbl declaration used by msg.cpp.

#include <stdarg.h>
#include <stdio.h>

#include "unk/startup.h"

// ANSI SGR strings. Table 0x14f4cc0: index 0 = reset, 1..7 = foreground 31..37.
// Table 0x14f4d00: [background][foreground], row 0 = no background, rows 1..7
// = background 41..47; column 0 = no foreground.
static const char *const kFgColor[8] = {
    "\x1b[m", "\x1b[0;31m", "\x1b[0;32m", "\x1b[0;33m",
    "\x1b[0;34m", "\x1b[0;35m", "\x1b[0;36m", "\x1b[0;37m",
};
static const char *const kFgBgColor[8][8] = {
    { "\x1b[m", "\x1b[0;31m", "\x1b[0;32m", "\x1b[0;33m", "\x1b[0;34m", "\x1b[0;35m", "\x1b[0;36m", "\x1b[0;37m" },
    { "\x1b[0;41m", "\x1b[0;31;41m", "\x1b[0;32;41m", "\x1b[0;33;41m", "\x1b[0;34;41m", "\x1b[0;35;41m", "\x1b[0;36;41m", "\x1b[0;37;41m" },
    { "\x1b[0;42m", "\x1b[0;31;42m", "\x1b[0;32;42m", "\x1b[0;33;42m", "\x1b[0;34;42m", "\x1b[0;35;42m", "\x1b[0;36;42m", "\x1b[0;37;42m" },
    { "\x1b[0;43m", "\x1b[0;31;43m", "\x1b[0;32;43m", "\x1b[0;33;43m", "\x1b[0;34;43m", "\x1b[0;35;43m", "\x1b[0;36;43m", "\x1b[0;37;43m" },
    { "\x1b[0;44m", "\x1b[0;31;44m", "\x1b[0;32;44m", "\x1b[0;33;44m", "\x1b[0;34;44m", "\x1b[0;35;44m", "\x1b[0;36;44m", "\x1b[0;37;44m" },
    { "\x1b[0;45m", "\x1b[0;31;45m", "\x1b[0;32;45m", "\x1b[0;33;45m", "\x1b[0;34;45m", "\x1b[0;35;45m", "\x1b[0;36;45m", "\x1b[0;37;45m" },
    { "\x1b[0;46m", "\x1b[0;31;46m", "\x1b[0;32;46m", "\x1b[0;33;46m", "\x1b[0;34;46m", "\x1b[0;35;46m", "\x1b[0;36;46m", "\x1b[0;37;46m" },
    { "\x1b[0;47m", "\x1b[0;31;47m", "\x1b[0;32;47m", "\x1b[0;33;47m", "\x1b[0;34;47m", "\x1b[0;35;47m", "\x1b[0;36;47m", "\x1b[0;37;47m" },
};

typedef void (*Unk_MsgWriteFn)(Unk_MsgOutput *self, const char *text);

// Pure virtual slot +0x20 of vt_14f4f00: writes a NUL-terminated string.
static inline void MsgWrite(Unk_MsgOutput *self, const char *text)
{
    ((Unk_MsgWriteFn)self->vtbl->slot_00[4])(self, text);
}

// @func 0x00c84100
// Foreground escape string for colour index 0..7, reset string otherwise.
// No callers. Original name UNRESOLVED.
const char *sub_0c84100(uint32_t color)
{
    if (color < 8)
        return kFgColor[color];
    return "\x1b[m";
}

// @func 0x00c84120
// Escape string for (foreground, background) 0..7 each; reset string when
// either is out of range. Original name UNRESOLVED.
const char *sub_0c84120(uint32_t fg, uint32_t bg)
{
    if ((fg | bg) < 8)
        return kFgBgColor[bg][fg];
    return "\x1b[m";
}

// @func 0x00c84150
// Empty virtual, slot +0x38 of vt_14f4f00. Signature UNRESOLVED.
void sub_0c84150(Unk_MsgOutput *self)
{
    (void)self;
}

// @func 0x00c84160
// Slot +0x28: formats into a 0xc00-byte stack buffer (forced NUL at the end)
// and writes it with slot +0x20.
void sub_0c84160(Unk_MsgOutput *self, const char *fmt, ...)
{
    char buf[0xc00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    buf[sizeof(buf) - 1] = 0;
    MsgWrite(self, buf);
}

// @func 0x00c84240
// Slot +0x30 (Unk_MsgOutput_vtbl::slot_30): prefix (if non-empty) then the
// formatted text into a 0xc00-byte buffer; the format step is skipped when
// the prefix already filled the buffer or snprintf failed.
void sub_0c84240(Unk_MsgOutput *self, const char *fmt, va_list args, const char *prefix)
{
    char buf[0xc00];
    int n = 0;
    if (prefix && prefix[0]) {
        n = snprintf(buf, sizeof(buf), "%s", prefix);
        if (n < 0 || (unsigned)n > sizeof(buf) - 1)
            goto done;
    }
    vsnprintf(buf + n, sizeof(buf) - n, fmt, args);
done:
    buf[sizeof(buf) - 1] = 0;
    MsgWrite(self, buf);
}

static inline int ColorByte(float c)
{
    c = c > 0.0f ? c : 0.0f;   // vmaxss
    c = c < 1.0f ? c : 1.0f;   // vminss
    return (uint8_t)(int)(c * 255.0f);
}

// @func 0x00c842e0
// Slot +0x40: writes "\x1b[x%02X%02X%02Xm" for an RGB float triple clamped to
// [0,1]. INFERRED: the escape is an engine-specific 24-bit colour sequence
// understood by the debug console, not a standard ANSI code.
// Float note: the clamps are maxss/minss, so a NaN component becomes 0.
void sub_0c842e0(Unk_MsgOutput *self, const float *rgb)
{
    char buf[0x20];
    sprintf(buf, "\x1b[x%02X%02X%02Xm", ColorByte(rgb[0]), ColorByte(rgb[1]), ColorByte(rgb[2]));
    MsgWrite(self, buf);
}

// @func 0x00c84380
// Slot +0x48 (Unk_MsgOutput_vtbl::slot_48): writes the foreground escape for
// palette index 0..7 (tail call through slot +0x20).
void sub_0c84380(Unk_MsgOutput *self, uint32_t color)
{
    // Q14: the slot is called directly (not through MsgWrite) so the vtable
    // load precedes the inlined table lookup, as in the original.
    ((Unk_MsgWriteFn)self->vtbl->slot_00[4])(self, sub_0c84100(color));
}

// @func 0x00c843b0
// Destructor of vt_14f4f00 (slot 0, D1): empty.
void sub_0c843b0(Unk_MsgOutput *self)
{
    (void)self;
}

// @func 0x00c843c0
// D0 deleting destructor of vt_14f4f00: empty body, then operator delete.
void sub_0c843c0(Unk_MsgOutput *self)
{
    ::operator delete(self);   // 0x0c81050 (operator delete, inferred in corelib-pilot.md)
}
