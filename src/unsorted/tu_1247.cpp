// Reconstruction of TU 1247 (0xab14e0..0xab16d6, 3 functions).
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// between ndlib/render/scene-view.cpp (TU 1246) and ndlib/render/scene-rendering.cpp (TU 1248);
// db/curated/tu_modules.csv gives ndlib/render.  The file name stays tu_1247.cpp
// (src/unsorted/AGENTS.md).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"

// @func 0x00ab14e0 sym=_ZL11sub_0ab14e0PcmPKcz
// @func 0x00ab15a0 sym=_ZL11sub_0ab15a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab14e0, sub_0ab15a0)

// @func 0x00ab16c0
// Initialises a record [V]: +0x00..+0x0f zero, the 16-bit +0x10 zero, the dword +0x14 = 10.
// No caller; the record type is UNRESOLVED (+0x12 is not written).
void sub_0ab16c0(uint8_t* p)
{
    *(uint64_t*)(p + 0x00) = 0;
    *(uint64_t*)(p + 0x08) = 0;
    *(uint16_t*)(p + 0x10) = 0;
    *(uint32_t*)(p + 0x14) = 10;
}
