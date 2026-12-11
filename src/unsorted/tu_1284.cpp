// Reconstruction of TU 1284 (0xaef510..0xaef733, 6 functions): a small polymorphic object.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// between TU 1283 and TU 1285 (both without a path); db/curated/tu_modules.csv gives
// ndlib/render.  The file name stays tu_1284.cpp (src/unsorted/AGENTS.md).
//
// The class Unk_14f05d0 (unk/render.h) has a three-slot vtable at 0x14f05d0 (slots 0xaef710,
// 0xaef720, 0xaef730, no RTTI) and one int at +0x08.  Its constructor is called by sub_03082c0 and
// sub_031a6d0; what the object is for is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"   // Unk_14f05d0

// @func 0x00aef510 sym=_ZL11sub_0aef510PcmPKcz
// @func 0x00aef5d0 sym=_ZL11sub_0aef5d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aef510, sub_0aef5d0)

// @func 0x00aef6f0 sym=_ZN11Unk_14f05d0C2Ev
Unk_14f05d0::Unk_14f05d0() : m_08(-1)
{
}

// @func 0x00aef710 sym=_ZN11Unk_14f05d05vf_00Ev
bool Unk_14f05d0::vf_00()
{
    return m_08 != 0;
}

// @func 0x00aef720 sym=_ZN11Unk_14f05d05vf_08Ev
// Returns 0 [V]; the return type is UNRESOLVED (int or bool).
int32_t Unk_14f05d0::vf_08()
{
    return 0;
}

// @func 0x00aef730 sym=_ZN11Unk_14f05d05vf_10Ev
// Returns 0 [V]; the return type is UNRESOLVED (int or bool).
int32_t Unk_14f05d0::vf_10()
{
    return 0;
}
