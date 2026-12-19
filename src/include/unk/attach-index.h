// unk/attach-index.h: attach-point index (ndlib/anim) and its "no slot" constant.
// NOT an original header.  Unk_AttachIndex was declared in anim-layer.h; it moved here so that
// headers using g_115ae20 need not include anim-layer.h.
#pragma once

#include <stdint.h>

struct Unk_AttachIndex
{
    uint8_t m_value;

    Unk_AttachIndex(uint8_t v) : m_value(v) {}
    uint8_t GetValue() const { return m_value; }
    operator uint8_t() const { return m_value; }
};

// .rodata 0xff "no attach slot".  A const object of this class, not a const byte: the original
// re-reads it after calls and stores instead of folding it [V 0x812f37, 0x489100].
extern const Unk_AttachIndex g_115ae20;
