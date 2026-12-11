// Reconstruction of TU 1281 (0xaed850..0xaedae5, 5 functions): constructor of the render debug
// options block (type of g_1526120) and one clear routine.
// Reconstruction by render-45.
//
// Path UNRESOLVED: the TU has no path string (only the per-TU helper pair's assert format).  It
// sits between tu_1280.cpp (material surfer probe) and tu_1282.cpp, after
// ndlib/render/dev/render-options.cpp (TU 1279); db/curated/tu_modules.csv gives ndlib/render
// (neighbour interpolation, low).  The file name stays tu_1281.cpp (src/unsorted/AGENTS.md).
// Render-debug evidence: common-drawscript.cpp constructs the 0xc0-byte object with 0xaeda30 and
// copies g_1526120 into it [V 0xf869..0xf8be]; g_1526120 holds the material-debug options read by
// tu_1280.cpp and tu_1283.cpp.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/render.h"   // Unk_1526120 (render-45 section)
#include "unk/nd-tu-statics.h"

// @func 0x00aed850 sym=_ZL11sub_0aed850PcmPKcz
// @func 0x00aed910 sym=_ZL11sub_0aed910PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aed850, sub_0aed910)

// @func 0x00aeda30 sym=_ZN11Unk_1526120C1Ev
// @func 0x00aeda70 sym=_ZN11Unk_1526120C2Ev
// The two bodies are identical [V code hash bcc2d4a1...]; 0xaeda30 is the one common-drawscript.cpp
// calls after allocating 0xc0 bytes (complete-object constructor [I]).
Unk_1526120::Unk_1526120()
{
    memset(this, 0, sizeof(*this));   // six 32-byte stores [V]
    m_94 = 1;                         // one 16-bit store of 0x101 [V]
    m_95 = 1;
}

// @func 0x00aedab0
// Clears four byte ranges of an object: [0x00,0x14), [0x15,0x29), [0x2c,0x35) and [0x38,0x4e);
// bytes 0x14, 0x29..0x2b and 0x35..0x37 are left alone [V].  No callers or references found.
// UNRESOLVED: the object type (the odd offsets suggest byte arrays).
void sub_0aedab0(uint8_t* p)
{
    memset(p + 0x00, 0, 0x14);
    memset(p + 0x15, 0, 0x14);
    memset(p + 0x2c, 0, 0x09);
    memset(p + 0x38, 0, 0x16);
}
