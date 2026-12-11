// Reconstruction of TU 1462 (0xc537a0..0xc539e0, 3 functions) by render-44.
// No source-path string (only the two per-TU helper copies have strings).  It sits between
// TU 1461 (water-mgr debug output and WaterMgr::MaterialDescObserver [N strings]) and TU 1463;
// tu_modules.csv labels it ndlib/render/particle by neighbour interpolation, but the only caller
// is ndlib/water/water-mgr.cpp (sub_0c17510).
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00c537a0 sym=_ZL11sub_0c537a0PcmPKcz
// @func 0x00c53860 sym=_ZL11sub_0c53860PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c537a0, sub_0c53860)

// @func 0x00c53980
// INFERRED: initialiser of a 0xc0-byte record (id, value, unit scales).  Stores in image order.
void sub_0c53980(Unk_Obj53980* p, uint32_t id, float f)
{
    p->m_00 = id;
    p->m_08 = f;
    p->m_80 = (Unk_Vec4f){{1.0f, 1.0f, 1.0f, 1.0f}};
    p->m_90 = 1.0f;
    p->m_94 = 1.0f;
    p->m_a0 = (Unk_Vec4f){{0.0f, 0.0f, 0.0f, 0.0f}};
    p->m_b4 = 1.0f;
    p->m_b8 = 0;
    p->m_bc = 0;
    p->m_b0 = false;
}
