// One-word objects set by a translation unit's static initialiser.  NOT an original header.
// Scope: any TU (first users are in t1ps4/game).  Provisional; the original type is UNRESOLVED.
//
// Many _GLOBAL__sub_I_* functions start by storing one or more consecutive words directly, one `mov` per
// word: a single 0, or 0, 150, 300, 300 [V 0x112906, 0x10acd6, 0x2d9d56].  Each word is therefore a separate
// internal object with its own constructor: one array or struct would be stored as a single vector, and an
// external object would be addressed through a register.  Most have no reader in their TU.
#pragma once

struct Unk_StaticWord
{
    unsigned int m_value;

    Unk_StaticWord(unsigned int value) : m_value(value) {}
    operator unsigned int() const { return m_value; }
};

// The same for an 8-byte word [V 0x444d8c, 0x6a1ec6].
struct Unk_StaticWord64
{
    unsigned long m_value;

    Unk_StaticWord64(unsigned long value) : m_value(value) {}
    operator unsigned long() const { return m_value; }
};
