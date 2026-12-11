// Reconstruction of TU 1268 (0xad35a0..0xad3802, 3 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1267 (ndlib/render/view-frustum.cpp) and TU 1269 (path unknown); tu_modules.csv labels
// it ndlib/render by neighbour interpolation, so the file lives in src/unsorted/.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"            // Unk_AllocContext
#include "unk/corelib-memory.h"     // operator new[](size, context)
#include "unk/render.h"

// @func 0x00ad35a0 sym=_ZL11sub_0ad35a0PcmPKcz
// @func 0x00ad3660 sym=_ZL11sub_0ad3660PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ad35a0, sub_0ad3660)

// @func 0x00ad3780
// [V] *pp = 13 entries (0x68 bytes, context 0x32), each with m_00 = 1.  Called by BeginFrame.
void sub_0ad3780(void** pp)
{
    Unk_AllocContext ctx = { 0x32 };
    *pp = new (&ctx) Unk_180cb98Entry[13];
}
