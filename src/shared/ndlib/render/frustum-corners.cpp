// shared/src/ndlib/render/frustum-corners.cpp (TU 1273, 0xadd950..0xae03f5, 12 functions;
// 5 reconstructed here).  Reconstruction by o55-rnd-1.  Path from the assert strings
// (unique-cpp-path-string).
//
// sub_0addb40 computes the 8 world-space corners of a camera frustum between two distances
// (clip-space corners (+-w, +-w, z(w), w) through the inverse of the camera matrix at +0xc0);
// sub_0ade240 intersects a line with a plane.
//
// Not reconstructed in this batch (claims released, left for a later pass): sub_0addd00,
// sub_0ade080, sub_0ade2c0, sub_0aded00, sub_0adef80, sub_0adf0b0, CreateOutlinePolygon.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

// @func 0x00add950 sym=_ZL11sub_0add950PcmPKcz
// @func 0x00adda10 sym=_ZL11sub_0adda10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0add950, sub_0adda10)

// @func 0x00addb30
// Empty in the image (a single ret); no callers.
void sub_0addb30()
{
}

// @func 0x00addb40
// Negative distances select the camera's own near (+0x248) / far (+0x24c).
void sub_0addb40(Unk_Vec4f* pCorners, const Unk_RenderCamera* pCam, float nearDist, float farDist)
{
    if (farDist < 0.0f)
        farDist = pCam->m_24c;
    if (nearDist < 0.0f)
        nearDist = pCam->m_248;

    const float zNear = nearDist * pCam->m_080.row[2].m[2] + pCam->m_080.row[3].m[2];
    const float zFar  = farDist * pCam->m_080.row[2].m[2] + pCam->m_080.row[3].m[2];

    Unk_Vec4 corners[8];
    corners[0] = _mm_setr_ps( nearDist,  nearDist, zNear, nearDist);
    corners[1] = _mm_setr_ps(-nearDist,  nearDist, zNear, nearDist);
    corners[2] = _mm_setr_ps( nearDist, -nearDist, zNear, nearDist);
    corners[3] = _mm_setr_ps(-nearDist, -nearDist, zNear, nearDist);
    corners[4] = _mm_setr_ps( farDist,   farDist,  zFar,  farDist);
    corners[5] = _mm_setr_ps(-farDist,   farDist,  zFar,  farDist);
    corners[6] = _mm_setr_ps( farDist,  -farDist,  zFar,  farDist);
    corners[7] = _mm_setr_ps(-farDist,  -farDist,  zFar,  farDist);

    Unk_Mat44 inv = sub_0cd0c90(pCam->m_0c0);
    for (uint32_t i = 0; i < 8; ++i) {
        __m128 c = corners[i].m;
        __m128 p = _mm_add_ps(_mm_mul_ps(inv.row[0].m, UnkV_Splat0(c)), _mm_mul_ps(UnkV_Splat1(c), inv.row[1].m));
        p = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(c), inv.row[2].m), p);
        p = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(c), inv.row[3].m), p);
        UnkR_Store(pCorners[i], _mm_mul_ps(p, UnkV_RecipNR(UnkV_Splat3(p))));
    }
}

// @func 0x00ade240
// Point where the line through `point` along `dir` meets `plane`:
// point - dir * (dot4(plane, point) / dot3(plane, dir)).  No callers (inlined elsewhere).
Unk_Vec4 sub_0ade240(Unk_Vec4 plane, Unk_Vec4 point, Unk_Vec4 dir)
{
    __m128 num = UnkV_Dot4(plane.m, point.m);
    __m128 den = UnkV_Dot3(plane.m, dir.m);
    return _mm_sub_ps(point.m, _mm_mul_ps(dir.m, _mm_mul_ps(num, UnkV_RecipNR(den))));
}
