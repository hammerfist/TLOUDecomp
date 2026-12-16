// Reconstruction of TU 1471 (0xc64630..0xc64891, 9 functions) by o55-weap-1.
// No source-path string; module ndlib (tu_modules.csv, neighbour interpolation).  The ndlib per-TU
// helper pair, a function returning a 32-byte pair of vectors, and six empty functions.  None has
// a recorded caller or table reference: roles and parameters UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"

// File-local overlays.  [V 0xc64810]  The halves are vector values: the second is held in a
// register across the branch and the first is the branch's result, not reloaded.
struct Unk_c64810_Pair
{
    Unk_Vec4 m_a;   // +0x00
    Unk_Vec4 m_b;   // +0x10
};
struct Unk_c64810_Obj
{
    uint8_t  pad_000[0x239];
    bool     field_239;     // +0x239 [V] selects the override below
    uint8_t  pad_23a[0x35b0 - 0x23a];
    Unk_Vec4 field_35b0;    // +0x35b0 [V]
};

// @func 0x00c64630 sym=_ZL11sub_0c64630PcmPKcz
// @func 0x00c646f0 sym=_ZL11sub_0c646f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c64630, sub_0c646f0)

// @func 0x00c64810
// When the flag is set, overwrites pIn->m_a with the object's vector first; returns a copy of *pIn.
Unk_c64810_Pair sub_0c64810(const Unk_c64810_Obj* pObj, Unk_c64810_Pair* pIn)
{
    Unk_Vec4 b = pIn->m_b;
    if (pObj->field_239)
        pIn->m_a = pObj->field_35b0;
    Unk_c64810_Pair r;
    r.m_a = pIn->m_a;
    r.m_b = b;
    return r;
}

// @func 0x00c64840
void sub_0c64840() {}

// @func 0x00c64850
void sub_0c64850() {}

// @func 0x00c64860
void sub_0c64860() {}

// @func 0x00c64870
void sub_0c64870() {}

// @func 0x00c64880
void sub_0c64880() {}

// @func 0x00c64890
void sub_0c64890() {}
