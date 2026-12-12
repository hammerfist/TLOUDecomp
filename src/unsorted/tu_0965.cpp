// TU 965 (0x948a80..0x948b55, 8 functions), source path unknown (near the ndphys code).
// Reconstruction by claude-opus.
//
// Four forwarders to sub_08e4250 (TU 919: world exists, no arguments), the
// in-place constructor of a 0x70-byte record and two accessors of its +0x10 field.
// Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/ndphys.h"   // Unk_Rec_948ac0 shared with TU 950
#include "unk/process.h"   // U8..U64

inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x00948a80
bool sub_0948a80() { return sub_08e4250(); }

// @func 0x00948a90
bool sub_0948a90() { return sub_08e4250(); }

// @func 0x00948aa0
bool sub_0948aa0() { return sub_08e4250(); }

// @func 0x00948ab0
bool sub_0948ab0() { return sub_08e4250(); }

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
