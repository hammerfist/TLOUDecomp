// Reconstruction of TU 1261 (0xac9e10..0xacacb2, 6 functions): unit-sphere mesh builders.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1261.cpp (src/unsorted/AGENTS.md).
// Render evidence [V]: the only callers are post-shape-win.cpp (TU 1339; sub_0b907a0 builds its
// 10 x 10 post-effect sphere with sub_0ac9ff0 / sub_0aca010) and cubemap-set.cpp (TU 1259;
// sub_0ac6010 builds the 4-LOD probe sphere with sub_0aca400 / sub_0aca440).  Prototypes are the
// existing ones in unk/render.h.
//
// Two meshes:
//   * a latitude / longitude sphere (sub_0ac9ff0 sizes, sub_0aca010 geometry): two poles plus
//     (rings - 1) rings of `segments` vertices, 16-byte vertices, 16-bit indices.
//   * an octahedron sphere (sub_0aca400 sizes, sub_0aca440 geometry): 8 faces, each a
//     (2^(numLods-1) + 1)^2 grid of 12-byte vertices (only the triangle half is filled), refined
//     by normalised edge midpoints; one index list per LOD.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/render.h"     // Unk_Vec4f, sub_0ac9ff0, sub_0aca010, sub_0aca400, sub_0aca440
#include "unk/nd-tu-statics.h"

// @func 0x00ac9e10 sym=_ZL11sub_0ac9e10PcmPKcz
// @func 0x00ac9ed0 sym=_ZL11sub_0ac9ed0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac9e10, sub_0ac9ed0)

// @func 0x00ac9ff0
// [V] (rings - 1) * segments + 2 vertices; (rings - 1) * segments * 6 indices.
void sub_0ac9ff0(uint32_t rings, uint32_t segments, uint32_t* pNumVertices, uint32_t* pNumIndices)
{
    uint32_t n = (rings - 1) * segments;
    *pNumVertices = n + 2;
    *pNumIndices = n * 6;
}

// @func 0x00aca010
// [V] Vertex 0 = (0, 1, 0, 0) and vertex 1 = (0, -1, 0, 0) (rodata 0x116d660 / 0x116d670); note
// their w is 0 while every ring vertex gets w = 1 (kept as found).  Ring i (1 .. rings-1) is at
// theta = i * pi / rings, vertex j at phi = j * 2pi / segments:
// (sin(phi) sin(theta), cos(theta), cos(phi) sin(theta), 1).  Nothing is written when rings < 2.
// Indices: ring 1 is fanned to vertex 0, the last ring to vertex 1, and adjacent rings are joined
// by two triangles per segment; the last segment wraps to the ring's first vertex.
void sub_0aca010(uint32_t rings, uint32_t segments, Unk_Vec4f* pVertices, uint16_t* pIndices)
{
    pVertices[0].m[0] = 0.0f; pVertices[0].m[1] = 1.0f;  pVertices[0].m[2] = 0.0f; pVertices[0].m[3] = 0.0f;
    pVertices[1].m[0] = 0.0f; pVertices[1].m[1] = -1.0f; pVertices[1].m[2] = 0.0f; pVertices[1].m[3] = 0.0f;
    if (rings < 2)
        return;

    const float dTheta = 3.14159265f / (float)rings;
    const float dPhi = 6.28318531f / (float)segments;   // the image computes this only when segments != 0 [V]
    Unk_Vec4f* pOut = pVertices + 2;
    for (uint32_t i = 1; i != rings; ++i) {
        float theta = dTheta * (float)i;
        float s = sinf(theta);
        float c = cosf(theta);
        for (uint32_t j = 0; j != segments; ++j) {
            float phi = (float)j * dPhi;
            pOut->m[0] = sinf(phi) * s;
            pOut->m[1] = c;
            pOut->m[2] = cosf(phi) * s;
            pOut->m[3] = 1.0f;
            ++pOut;
        }
    }

    uint16_t base = 2;
    uint16_t* pIdx = pIndices;
    for (uint32_t r = 1; r != rings; ++r) {
        if (segments == 0)
            continue;
        for (uint32_t c = 0; c != segments; ++c) {
            uint16_t cur = (uint16_t)(base + c);
            uint16_t next = (c == segments - 1) ? base : (uint16_t)(base + c + 1);
            if (r == 1) {
                pIdx[0] = 0;
                pIdx[1] = cur;
                pIdx[2] = next;
                pIdx += 3;
            }
            if (r == rings - 1) {
                pIdx[0] = 1;
                pIdx[1] = next;
                pIdx[2] = cur;
                pIdx += 3;
            } else {
                pIdx[0] = (uint16_t)(next + segments);
                pIdx[1] = cur;
                pIdx[2] = (uint16_t)(cur + segments);
                pIdx[3] = (uint16_t)(next + segments);
                pIdx[4] = next;
                pIdx[5] = cur;
                pIdx += 6;
            }
        }
        base = (uint16_t)(base + segments);
    }
}

// Octahedron sphere helpers (file-local).  Grid vertex (row, col) of a face at faceBase.
static inline uint32_t OctVtx(uint32_t faceBase, uint32_t stride, uint32_t row, uint32_t col)
{
    return faceBase + row * stride + col;
}

// [V] pVerts[d] = normalise(pVerts[a] + pVerts[b]); a length <= 2^-63 (rodata 0x116d65c) leaves
// the sum unscaled.
static inline void OctMidpoint(float* pVerts, uint32_t d, uint32_t a, uint32_t b)
{
    float* pd = pVerts + d * 3;
    const float* pa = pVerts + a * 3;
    const float* pb = pVerts + b * 3;
    pd[0] = pa[0] + pb[0];
    pd[1] = pa[1] + pb[1];
    float z = pa[2] + pb[2];
    float x = pd[0];
    float y = pd[1];
    float len = sqrtf(x * x + y * y + z * z);
    float scale = (len <= 1.0842021724855044e-19f) ? 1.0f : 1.0f / len;
    pd[0] = x * scale;
    pd[1] = y * scale;
    pd[2] = z * scale;
}

// @func 0x00aca400
// [V] With k = 2^(numLods-1): pIndexCounts[lod] = 24 << (2 * lod) (8 faces * 3 * 4^lod) for
// lod = 0 .. numLods-1, and *pNumVerts = 8 * (k + 1)^2.
void sub_0aca400(uint32_t numLods, uint32_t* pIndexCounts, uint32_t* pNumVerts)
{
    uint32_t last = numLods - 1;
    uint32_t side = (1u << last) + 1;
    *pNumVerts = side * side * 8;
    for (uint32_t lod = 0; lod <= last; ++lod)
        pIndexCounts[lod] = 24u << (2 * lod);
}

// @func 0x00aca440
// [V] Octahedron sphere.  k = 2^(numLods-1), stride = k + 1, face f owns the vertices
// f * stride^2 .. (f + 1) * stride^2 - 1 (pVerts holds 3 floats per vertex).
//  1. Per face: corner (0, 0) = (0, 0, sign(bit 2 of f)), corner (k, 0) = (sign(bit 0), 0, 0),
//     corner (0, k) = (0, sign(bit 1), 0) with sign = {1, -1}[bit] (rodata 0x116d680).  Then for
//     step = k, k/2, .. 2 every small triangle's three edges get their normalised midpoint; the
//     three edge directions are addressed as (i, j), (j, i) and (k - i - j, i).
//  2. Per LOD (step = k >> lod), per face: row r, the triangle at column 0, then two triangles
//     per further column.  Faces with odd parity of f's three bits get the opposite winding
//     (each face's octant flips handedness).
void sub_0aca440(uint32_t numLods, uint16_t* const* ppIndices, float* pVerts)
{
    static const float kSign[2] = { 1.0f, -1.0f };
    const uint32_t last = numLods - 1;
    const uint32_t k = 1u << last;
    const uint32_t stride = k + 1;
    const uint32_t faceVerts = stride * stride;

    uint32_t faceBase = 0;
    for (uint32_t f = 0; f != 8; ++f) {
        float* p;
        p = pVerts + OctVtx(faceBase, stride, 0, 0) * 3;
        p[0] = 0.0f; p[1] = 0.0f; p[2] = kSign[(f >> 2) & 1];
        p = pVerts + OctVtx(faceBase, stride, k, 0) * 3;
        p[0] = kSign[f & 1]; p[1] = 0.0f; p[2] = 0.0f;
        p = pVerts + OctVtx(faceBase, stride, 0, k) * 3;
        p[0] = 0.0f; p[1] = kSign[(f >> 1) & 1]; p[2] = 0.0f;

        for (uint32_t step = k; step >= 2; step >>= 1) {
            const uint32_t half = step >> 1;
            const uint32_t lim = stride - step;
            for (uint32_t i = 0; i < lim; i += step) {
                for (uint32_t j = 0; j < lim - i; j += step) {
                    OctMidpoint(pVerts, OctVtx(faceBase, stride, i, j + half),
                                OctVtx(faceBase, stride, i, j), OctVtx(faceBase, stride, i, j + step));
                    OctMidpoint(pVerts, OctVtx(faceBase, stride, j + half, i),
                                OctVtx(faceBase, stride, j, i), OctVtx(faceBase, stride, j + step, i));
                    OctMidpoint(pVerts, OctVtx(faceBase, stride, k - i - j - half, i + half),
                                OctVtx(faceBase, stride, k - i - j, i),
                                OctVtx(faceBase, stride, k - i - j - step, i + step));
                }
            }
        }
        faceBase += faceVerts;
    }

    uint32_t steps[numLods];   // stack array [V 0xaca8b1]
    for (uint32_t lod = 0; lod <= last; ++lod)
        steps[lod] = k >> lod;

    for (uint32_t lod = 0; lod <= last; ++lod) {
        const uint32_t step = steps[lod];
        const uint32_t lim = stride - step;
        uint16_t* const pIdx = ppIndices[lod];
        uint32_t offset = 0;
        uint32_t fb = 0;
        for (uint32_t f = 0; f != 8; ++f) {
            uint16_t* pOut = pIdx + offset;
            const bool flip = ((f ^ (f >> 1) ^ (f >> 2)) & 1) != 0;
            uint32_t w = 0;
            for (uint32_t r = 0; r < lim; r += step) {
                const uint32_t cols = lim - r;
                uint16_t a = (uint16_t)OctVtx(fb, stride, r, 0);
                uint16_t b = (uint16_t)OctVtx(fb, stride, r, step);
                uint16_t e = (uint16_t)OctVtx(fb, stride, r + step, 0);
                pOut[w + 0] = a;
                pOut[w + 1] = flip ? b : e;
                pOut[w + 2] = flip ? e : b;
                w += 3;
                for (uint32_t c = 0; c + step < cols; c += step) {
                    uint16_t v0 = (uint16_t)OctVtx(fb, stride, r, c + step);
                    uint16_t v1 = (uint16_t)OctVtx(fb, stride, r, c + 2 * step);
                    uint16_t v2 = (uint16_t)OctVtx(fb, stride, r + step, c + step);
                    uint16_t v3 = (uint16_t)OctVtx(fb, stride, r + step, c);
                    if (flip) {
                        pOut[w + 0] = v0; pOut[w + 1] = v2; pOut[w + 2] = v3;
                        pOut[w + 3] = v0; pOut[w + 4] = v1; pOut[w + 5] = v2;
                    } else {
                        pOut[w + 0] = v0; pOut[w + 1] = v3; pOut[w + 2] = v2;
                        pOut[w + 3] = v0; pOut[w + 4] = v2; pOut[w + 5] = v1;
                    }
                    w += 6;
                }
            }
            offset += 3u << (2 * lod);
            fb += faceVerts;
        }
    }
}
