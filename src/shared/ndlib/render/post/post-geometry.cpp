// Reconstruction of shared/src/ndlib/render/post/post-geometry.cpp (TU 1340,
// 0xb91730..0xb93cee, 12 functions; the per-TU helpers, FindEdge and the plane helper are
// reconstructed here) by render-1.  Path from the TU's unique __FILE__ string (asserts in
// FindEdge, CreateSphere and AddGeometry).
//
// Convex volumes for post effects: vertex, edge and polygon lists (each limited to 1024 entries,
// assert text in CreateSphere), a hard-coded cube (0xb91fa0) and spheres (CreateSphere), turned
// into GPU buffers.  An edge is packed into 32 bits: vertex 0 in bits 0-10, vertex 1 in bits 11-21.
//
// Not reconstructed (claims released): 0xb919d0 (polygon builder), 0xb91e30 (buffer creation),
// 0xb91fa0 (cube), 0xb933c0 (init), 0xb93730 and 0xb93b70.  The buffer code needs the
// Unk_Buffer / Unk_RwBuffer classes, which are local to ngen/buffers.cpp so far.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"

static const char s_postGeometryFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/post/post-geometry.cpp";

// @func 0x00b91730 sym=_ZL11sub_0b91730PcmPKcz
// @func 0x00b917f0 sym=_ZL11sub_0b917f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b91730, sub_0b917f0)

// @func 0x00b91910
// Name: FindEdge [string-evidence: assert function name with this TU's file, line 0x28].
// Index of the edge (v0, v1) in the packed edge list; bit 11 is set when the edge is stored as
// (v1, v0).  Asserts "bFound" and returns 0 when it is not in the list.
uint32_t FindEdge(uint32_t v0, uint32_t v1, const uint32_t* pEdges, uint32_t numEdges)
{
    for (uint64_t i = 0; i < numEdges; i++) {
        uint32_t e = pEdges[i];
        uint32_t a = e & 0x7ff;
        uint32_t b = (e >> 11) & 0x7ff;
        int32_t dir = 0;
        if (a == v0 && b == v1)
            dir = 1;
        else if (b == v0 && a == v1)
            dir = -1;
        if (dir != 0)
            return (uint32_t)i | ((dir == -1) ? 0x800u : 0u);
    }
    RECON_ASSERT(false, "bFound", s_postGeometryFile, "FindEdge", 0x28);
    return 0;
}

// @func 0x00b921b0
// Distance from the origin of the plane through vertices i0, i1, i2 of a packed float3 array:
// |dot(n, v0)| with n the normalised cross product (v1 - v0) x (v2 - v0); n is not normalised
// when its length is at most 2^-63 (constant 0x1182e24).  No references (dead code).
float sub_0b921b0(const float* pVerts, int32_t i0, int32_t i1, int32_t i2)
{
    const float* p0 = pVerts + (int64_t)i0 * 3;
    const float* p1 = pVerts + (int64_t)i1 * 3;
    const float* p2 = pVerts + (int64_t)i2 * 3;
    float e1x = p1[0] - p0[0], e1y = p1[1] - p0[1], e1z = p1[2] - p0[2];
    float e2x = p2[0] - p0[0], e2y = p2[1] - p0[1], e2z = p2[2] - p0[2];
    float nx = e1y * e2z - e1z * e2y;
    float ny = e1z * e2x - e1x * e2z;
    float nz = e1x * e2y - e1y * e2x;
    float len = sqrtf(nz * nz + (nx * nx + ny * ny));
    float inv = (1.0842022e-19f >= len) ? 1.0f : 1.0f / len;
    __m128 n = _mm_setr_ps(nx * inv, ny * inv, nz * inv, 0.0f);
    __m128 p = _mm_setr_ps(p0[0], p0[1], p0[2], 0.0f);
    return _mm_cvtss_f32(UnkV_Abs(UnkV_HSum3(_mm_mul_ps(p, n))));
}
