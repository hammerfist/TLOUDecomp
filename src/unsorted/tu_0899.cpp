// Reconstruction of TU 899 (0x899d50..0x899ec3, 2 functions) by o55-weap-1.
// No source-path string; the TU sits between gamelib/gameplay/nav/nav-path-find-job.cpp
// (TU 898) and nav/nav-mesh-mgr.cpp (TU 900).  Module: gamelib/gameplay/nav (tu_modules.csv,
// neighbour interpolation, medium).
//
// Two "local offset to world point" helpers over records whose layouts are otherwise unknown
// (file-local overlays):
//   * sub_0899d50: offset (+0x10) rotated by and added to the world locator of the bound frame at
//     +0x20 (21 callers);
//   * sub_0899de0: unless the record's type (+0x08) is 0xac710201, the offset is first pushed
//     along its own direction by `scale` and moved by `add`; then it goes through the locator at
//     +0x60.
// Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_Dot3, UnkV_NormalizeOr
#include "unk/bound-frame.h"   // BoundFrame, Locator, UnkQ_Rotate

struct Unk_0899d50_Rec
{
    uint8_t  pad_00[0x10];
    Unk_Vec4 m_offset;          // +0x10 [V]
    // +0x20 BoundFrame [V 0x899d65]
};

struct Unk_0899de0_Rec
{
    uint8_t  pad_00[8];
    uint32_t m_type;            // +0x08 [V]
    uint8_t  pad_0c[4];
    Unk_Vec4 m_offset;          // +0x10 [V]
    uint8_t  pad_20[0x40];
    Locator  m_loc;             // +0x60 [V]
};

// @func 0x00899d50
Unk_Vec4 sub_0899d50(const Unk_0899d50_Rec* p)
{
    Locator loc = ((BoundFrame*)((uint8_t*)p + 0x20))->GetLocatorWs();
    return _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p->m_offset.m), loc.m_pos.m);
}

// @func 0x00899de0
Unk_Vec4 sub_0899de0(const Unk_0899de0_Rec* p, const Unk_Vec4& scale, const Unk_Vec4& add)
{
    __m128 pos = p->m_loc.m_pos.m;
    __m128 rot = p->m_loc.m_rot.m;
    __m128 v = p->m_offset.m;
    if (p->m_type != 0xac710201)
    {
        // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
        __m128 dir = UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), _mm_setzero_ps());
        v = _mm_add_ps(_mm_add_ps(v, _mm_mul_ps(dir, scale.m)), add.m);
    }
    return _mm_add_ps(pos, UnkQ_Rotate(rot, v));
}
