// TU 965 (0x948a80..0x948b55, 8 functions), source path unknown (near the ndphys code).
// Reconstruction by claude-opus.
//
// Four forwarders to sub_08e4250 (argument list UNRESOLVED: they only tail-jump), the
// in-place constructor of a 0x70-byte record and two accessors of its +0x10 field.
// Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U8..U64

inline void* operator new(size_t, void* p) noexcept { return p; }

void sub_08e4250(void* p);

struct Unk_0f15140 { Unk_0f15140(); U8 m_data[0x38]; };   // constructor 0xf15140

struct Unk_Rec_948ac0
{
    Unk_Rec_948ac0(void* a, void* b)
        : m_a(a), m_index(-1), m_b(b), field_18(NULL), field_20(0), field_24(0), field_28(0),
          field_29(0x7f), field_2a(0xff), field_2c(0)
    {
        field_68 = -1.0f;
        field_29 = 0xdc;
        field_21 = 8;
        field_22 = 0;
    }

    void*       m_a;        // +0x00
    I32         m_index;    // +0x08
    U32         pad_0c;
    void*       m_b;        // +0x10
    void*       field_18;   // +0x18
    U8          field_20;   // +0x20
    U8          field_21;   // +0x21
    U16         field_22;   // +0x22
    U32         field_24;   // +0x24
    U8          field_28;   // +0x28
    U8          field_29;   // +0x29
    U8          field_2a;   // +0x2a
    U8          pad_2b;
    U32         field_2c;   // +0x2c
    Unk_0f15140 m_30;       // +0x30
    float       field_68;   // +0x68
    U32         pad_6c;
};

// @func 0x00948a80
void sub_0948a80(void* p) { sub_08e4250(p); }

// @func 0x00948a90
void sub_0948a90(void* p) { sub_08e4250(p); }

// @func 0x00948aa0
void sub_0948aa0(void* p) { sub_08e4250(p); }

// @func 0x00948ab0
void sub_0948ab0(void* p) { sub_08e4250(p); }

// @func 0x00948ac0
// The image checks pMem for NULL (placement new of the original toolchain).
// UNRESOLVED: +0x29/+0x2a are initialised with one 16-bit store (a bitfield group?).
Unk_Rec_948ac0* sub_0948ac0(void* pMem, void* a, void* b)
{
    if (!pMem)
        return NULL;
    return new (pMem) Unk_Rec_948ac0(a, b);
}

// @func 0x00948b30
void* sub_0948b30(const Unk_Rec_948ac0* p) { return p->m_b; }

// @func 0x00948b40
U32 sub_0948b40() { return 0; }

// @func 0x00948b50
void sub_0948b50(Unk_Rec_948ac0* p, void* b) { p->m_b = b; }
