// Reconstruction of TU 1363 (0xbb13e0..0xbb63ad, 11 functions): a recursive vector-shape renderer.
// Reconstruction by render-46, render-1 and render-63.
//
// Path UNRESOLVED.  The TU has no .cpp path string; its only path string is the inlined header
// .\ndlib/render/post/dynamic-stream-mgr.h (asserts in GetPointerAligned, SetPointer and
// GetIndexByPointerAndAlignedSize).  It sits right after ndlib/render/util/exr-image.cpp (TU 1362)
// and before TU 1364 (no path); db/curated/tu_modules.csv gives ndlib/render/util (neighbour
// interpolation, medium).  The file name stays tu_1363.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]: sub_0bb3850 is the handler of HudDrawQueue item 0x303f (Draw, 0xaf10df)
// and calls itself for child nodes.  The curve functions sub_0bb2bc0 (quadratic) and sub_0bb2df0
// (cubic) emit their strokes through the immediate-mode calls of TU 1359 (sub_0ba9c10 ..
// sub_0ba9c90), which are empty (one `ret`) in this build, so they compute and draw nothing
// visible.
//
// sub_0bb3080 (line) and sub_0bb3470 (quad) do draw: they write 0x1c-byte vertices into the window
// context's dynamic stream and issue the draw through ndgi.
//
// Reconstructed: 11 of 11 (sub_0bb2220 by render-1; sub_0bb1600, sub_0bb5830 and sub_0bb3850 by
// render-63).
//   * sub_0bb1600: circle outline, n points from (1, 0) stepped by 2 pi / n, two closed strips.
//   * sub_0bb5830: filled circle, a primitive-7 draw of centre, n points and centre again, then the
//     outer edge strip (point - normal).
//   * sub_0bb3850: the walker.  Nodes carry a 32-bit type hash at [node - 4]; each node blends
//     its keys by parameter weights and draws one shape, or (hash 0x9990c714) recurses with
//     rows = scale x rotation x translation x rows.  Node layouts are file-local overlays.
//     Original quirk kept: the arc node's end-angle sum starts at 1.0 instead of 0.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"    // RECON_ASSERT
#include "unk/render.h"    // Unk_WindowContext, Unk_DynamicStream, g_179fb98, g_1a7c208, render-46 section
#include "unk/ndlib-io.h"  // g_179f820
#include "unk/ndlib-gui.h" // sub_0bb3850 declaration
#include "unk/nd-tu-statics.h"

// @func 0x00bb13e0 sym=_ZL11sub_0bb13e0PcmPKcz
// @func 0x00bb14a0 sym=_ZL11sub_0bb14a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb13e0, sub_0bb14a0)

// @func 0x00bb15c0
// Transforms the point (x, y, 0, 1) by the four rows of pRows and keeps x and y.  No callers (an
// out-of-line copy of an inline helper [I]).  The 0 * row 2 product is kept [V 0xbb15dc].
void sub_0bb15c0(Unk_HudVec2* pPoint, const Unk_Vec4f* pRows)
{
    const float x = pPoint->x;
    const float y = pPoint->y;
    float r[2];
    for (int i = 0; i < 2; i++)
        r[i] = (0.0f * pRows[2].m[i] + (x * pRows[0].m[i] + y * pRows[1].m[i])) + pRows[3].m[i];
    pPoint->x = r[0];
    pPoint->y = r[1];
}

// Normal of a curve tangent: d / |d| when |d| > 2^-63 (0x1187548), times halfWidth, turned to
// (-y, x) [V 0xbb2cb9..0xbb2ce9].
static inline Unk_HudVec2 Vs_Normal(Unk_HudVec2 d, float halfWidth, float eps, float one)
{
    const float len = sqrtf(d.x * d.x + d.y * d.y);
    if (len > eps) {
        const float inv = one / len;
        d.x = d.x * inv;
        d.y = d.y * inv;
    }
    Unk_HudVec2 n;
    n.x = -(d.y * halfWidth);
    n.y = d.x * halfWidth;
    return n;
}

// Two triangle strips (primitive 9) along the curve: points to points + normal and points to
// points - normal; the inner edge uses pColor, the outer edge pColor's rgb with alpha 0.
static inline void Vs_StrokeStrips(const Unk_HudVec2* pts, const Unk_HudVec2* nrm, uint32_t n,
                            const Unk_Vec4f* pColor)
{
    Unk_Vec4f edge;
    edge.m[0] = pColor->m[0];
    edge.m[1] = pColor->m[1];
    edge.m[2] = pColor->m[2];
    edge.m[3] = 0.0f;
    sub_0ba9c10(9);
    for (uint32_t i = 0; i <= n; i++) {
        sub_0ba9c30(pColor);
        sub_0ba9c90(&pts[i]);
        sub_0ba9c30(&edge);
        Unk_HudVec2 v;
        v.x = pts[i].x + nrm[i].x;
        v.y = pts[i].y + nrm[i].y;
        sub_0ba9c90(&v);
    }
    sub_0ba9c20();
    sub_0ba9c10(9);
    for (uint32_t i = 0; i <= n; i++) {
        sub_0ba9c30(pColor);
        sub_0ba9c90(&pts[i]);
        sub_0ba9c30(&edge);
        Unk_HudVec2 v;
        v.x = pts[i].x - nrm[i].x;
        v.y = pts[i].y - nrm[i].y;
        sub_0ba9c90(&v);
    }
    sub_0ba9c20();
}

// @func 0x00bb2bc0
// Quadratic Bezier stroke p0, p1, p2 with n segments (n + 1 points, stack arrays) and half width w.
void sub_0bb2bc0(const Unk_HudVec2* p0, const Unk_HudVec2* p1, const Unk_HudVec2* p2,
                 const Unk_Vec4f* pColor, uint32_t n, float w)
{
    Unk_HudVec2 pts[n + 1];
    Unk_HudVec2 nrm[n + 1];
    Unk_HudVec2 a, b;
    a.x = (p0->x - (p1->x + p1->x)) + p2->x;
    a.y = (p0->y - (p1->y + p1->y)) + p2->y;
    b.x = (p1->x - p0->x) + (p1->x - p0->x);
    b.y = (p1->y - p0->y) + (p1->y - p0->y);
    const float fn = (float)n;
    for (uint32_t i = 0; i <= n; i++) {
        const float t = (float)i / fn;
        const float t2 = t + t;
        pts[i].x = p0->x + (b.x * t + t * (a.x * t));
        pts[i].y = p0->y + (b.y * t + t * (a.y * t));
        Unk_HudVec2 d;
        d.x = b.x + a.x * t2;
        d.y = b.y + a.y * t2;
        nrm[i] = Vs_Normal(d, w, 1.0842021724855044e-19f, 1.0f);
    }
    Vs_StrokeStrips(pts, nrm, n, pColor);
}

// @func 0x00bb2df0
// Cubic Bezier stroke p0..p3, same scheme as sub_0bb2bc0.
void sub_0bb2df0(const Unk_HudVec2* p0, const Unk_HudVec2* p1, const Unk_HudVec2* p2,
                 const Unk_HudVec2* p3, const Unk_Vec4f* pColor, uint32_t n, float w)
{
    Unk_HudVec2 pts[n + 1];
    Unk_HudVec2 nrm[n + 1];
    Unk_HudVec2 a, b, c;
    a.x = ((p1->x - p2->x) * 3.0f - p0->x) + p3->x;
    a.y = ((p1->y - p2->y) * 3.0f - p0->y) + p3->y;
    b.x = (p2->x + (p0->x - (p1->x + p1->x))) * 3.0f;
    b.y = (p2->y + (p0->y - (p1->y + p1->y))) * 3.0f;
    c.x = (p1->x - p0->x) * 3.0f;
    c.y = (p1->y - p0->y) * 3.0f;
    const float fn = (float)n;
    for (uint32_t i = 0; i <= n; i++) {
        const float t = (float)i / fn;
        pts[i].x = p0->x + (c.x * t + (t * (b.x * t) + t * (t * (a.x * t))));
        pts[i].y = p0->y + (c.y * t + (t * (b.y * t) + t * (t * (a.y * t))));
        const float t2 = t + t;
        const float t3 = t * (t * 3.0f);
        Unk_HudVec2 d;
        d.x = c.x + (b.x * t2 + a.x * t3);
        d.y = c.y + (b.y * t2 + a.y * t3);
        nrm[i] = Vs_Normal(d, w, 1.0842021724855044e-19f, 1.0f);
    }
    Vs_StrokeStrips(pts, nrm, n, pColor);
}

// ---------------------------------------------------------------------------------------------
// GPU path: vertices of 0x1c bytes written into the window context's dynamic stream (m_10).
// ---------------------------------------------------------------------------------------------
static const char s_streamFile[] = ".\\ndlib/render/post/dynamic-stream-mgr.h";

// Vertex of the stream draws [V 0xbb36e9..0xbb3721]: clip-space position and colour.
struct Unk_T1363Vertex
{
    float     m_pos[3];   // +0x00 x, y, 0
    Unk_Vec4f m_color;    // +0x0c
};
static_assert(sizeof(Unk_T1363Vertex) == 0x1c, "vertex size");

// Inline accessors of ndlib/render/post/dynamic-stream-mgr.h [N assert texts and functions].
// The alignment here is the vertex size 0x1c, so the rounding is a remainder, not a mask.
static inline uint8_t* Vs_GetPointerAligned(Unk_DynamicStream* s, uint64_t align)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "GetPointerAligned", 0x71);
    const uint64_t used = (uint64_t)(s->m_pCurrent - s->m_pBufferStart) + (align - 1);
    return s->m_pBufferStart + (used - used % align);
}
static inline void Vs_SetPointer(Unk_DynamicStream* s, uint8_t* p)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "SetPointer", 0x92);
    s->m_pCurrent = p;
    RECON_ASSERT(s->m_pCurrent - s->m_pBufferStart <= (int64_t)s->m_bufferSize,
                 "m_pCurrent - m_pBufferStart <= m_bufferSize", s_streamFile, "SetPointer", 0x94);
}
static inline int64_t Vs_GetIndexByPointerAndAlignedSize(Unk_DynamicStream* s, const void* p, int64_t size)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile,
                 "GetIndexByPointerAndAlignedSize", 0x99);
    return ((const uint8_t*)p - s->m_pBufferStart) / size;
}

// Render states and shaders shared by the stream draws [V 0xbb34a9..0xbb3511]: depth-stencil
// m_1a0[0], blend m_130[0], shader-library entry 7 (vertex, pixel), then the primitive type.
static inline void Vs_SetStates(Unk_GfxContext* pCtx, uint32_t primType)
{
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[0], NULL, NULL, 0xff);
    sub_0b4c540(pCtx, ((void* const*)sub_0bb8ef0(&g_1a7c208, 7))[0]);
    sub_0b4c580(pCtx, ((void* const*)sub_0bb8ef0(&g_1a7c208, 7))[1]);
    sub_0b2f710(pCtx, primType);
}

// Reserves count vertices in the stream; returns them and their byte offset (index * 0x1c).
static inline Unk_T1363Vertex* Vs_Reserve(Unk_DynamicStream* s, uint32_t count, uint32_t* pOffset)
{
    uint8_t* p = Vs_GetPointerAligned(s, sizeof(Unk_T1363Vertex));
    Vs_SetPointer(s, p + count * sizeof(Unk_T1363Vertex));
    *pOffset = (uint32_t)Vs_GetIndexByPointerAndAlignedSize(s, p, sizeof(Unk_T1363Vertex)) *
               (uint32_t)sizeof(Unk_T1363Vertex);
    return (Unk_T1363Vertex*)p;
}

// HUD position (1280x720 pixel centres, offset -0.75) to clip space with the display size and
// offset of g_179f820 (+0x08 / +0x0c size, floats +0x10 / +0x14) [V 0xbb36bd..0xbb371c].
static inline float Vs_ScreenOffsetX() { return *(const float*)(g_179f820.pad_10 + 0); }
static inline float Vs_ScreenOffsetY() { return *(const float*)(g_179f820.pad_10 + 4); }
static inline void Vs_ToClip(Unk_T1363Vertex* v, const Unk_HudVec2* p)
{
    const float sx = 2.0f / (float)g_179f820.field_08;
    const float sy = (Vs_ScreenOffsetX() + Vs_ScreenOffsetX()) / (float)g_179f820.field_0c;
    const float oy = Vs_ScreenOffsetY() + Vs_ScreenOffsetY();
    v->m_pos[0] = (-0.75f + p->x) * sx + -1.0f;
    v->m_pos[1] = (1.0f - (-0.75f + p->y) * sy) - oy;
    v->m_pos[2] = 0.0f;
}

// Draws the reserved vertices: vertex layout m_1d0[12], stride 0x1c [V 0xbb3808..0xbb3843].
static inline void Vs_Draw(Unk_WindowContext* pWin, Unk_GfxContext* pCtx, uint32_t offset, uint32_t count)
{
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[12], 0, pWin->m_10->m_08, sizeof(Unk_T1363Vertex), 0, offset,
                0xffffffff);
    sub_0b302f0(pCtx, count, 0);
}

// Closed ring of n points on a circle of radius r around pCenter, shared by sub_0bb1600 and
// sub_0bb5830 [V 0xbb1617..0xbb1839, 0xbb5847..0xbb5a69]: the same per-point code as
// sub_0bb2220, but the step is 2 pi / n (0x1187524 / 0x118758c), the unit vector starts at (1, 0)
// and only n points are made (no closing point).  pts receives the transformed points, nrm the
// normals (d.y * w, -d.x * w) of the transformed, normalised tangent.
static inline void Vs_RingPoints(const Unk_Vec4f* pRows, const Unk_HudVec2* pCenter, uint32_t n,
                                 float r, float w, Unk_HudVec2* pts, Unk_HudVec2* nrm)
{
    const float step = 6.2831855f / (float)n;
    const float sStep = _FSin(step, 0);
    const float cStep = _FSin(step, 1);
    float vx = 1.0f;
    float vy = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        Unk_HudVec2 p;
        p.x = r * vx + pCenter->x;
        p.y = r * vy + pCenter->y;
        const float dx = vy;
        const float dy = -vx;
        float P[4], d[4];
        for (int k = 0; k < 4; k++) {
            P[k] = (pRows[2].m[k] * 0.0f + (p.x * pRows[0].m[k] + p.y * pRows[1].m[k])) + pRows[3].m[k];
            d[k] = 0.0f * pRows[2].m[k] + (dx * pRows[0].m[k] + dy * pRows[1].m[k]);
        }
        const float sum = (d[0] * d[0] + d[1] * d[1]) + (d[2] * d[2] + d[3] * d[3]);
        const float y0 = 1.0f / sqrtf(sum);   // INFERRED: vrsqrtps estimate
        const float inv = y0 + (y0 * 0.5f) * (0.0f - (y0 * y0 * sum + -1.0f));
        pts[i].x = P[0];
        pts[i].y = P[1];
        nrm[i].x = (d[1] * inv) * w;
        nrm[i].y = (0.0f - d[0] * inv) * w;
        const float nx = vx * cStep - vy * sStep;
        const float ny = vx * sStep + vy * cStep;
        vx = nx;
        vy = ny;
    }
}

// One closed edge strip of the ring (primitive set by the caller): 2n + 2 vertices, point i
// (pColor) and point i + sign * normal i (pColor's rgb, alpha 0), then point 0 again to close
// it [V 0xbb1b20..0xbb1d37].  With n == 0 the closing pair reads pts[0] / nrm[0] of zero-length
// stack arrays (original behaviour, no guard).
static inline void Vs_RingStrip(Unk_WindowContext* pWin, Unk_GfxContext* pCtx, const Unk_HudVec2* pts,
                                const Unk_HudVec2* nrm, uint32_t n, const Unk_Vec4f* pColor, float sign)
{
    const float cr = pColor->m[0];
    const float cg = pColor->m[1];
    const float cb = pColor->m[2];
    uint32_t offset;
    Unk_T1363Vertex* v = Vs_Reserve(pWin->m_10, 2 * n + 2, &offset);
    for (uint32_t i = 0; i <= n; i++) {
        const uint32_t j = (i < n) ? i : 0;
        Unk_T1363Vertex* a = &v[2 * i];
        a->m_color = *pColor;
        Vs_ToClip(a, &pts[j]);
        Unk_T1363Vertex* b = &v[2 * i + 1];
        b->m_color.m[0] = cr;
        b->m_color.m[1] = cg;
        b->m_color.m[2] = cb;
        b->m_color.m[3] = 0.0f;
        Unk_HudVec2 q;
        if (sign > 0.0f) {
            q.x = pts[j].x + nrm[j].x;
            q.y = pts[j].y + nrm[j].y;
        } else {
            q.x = pts[j].x - nrm[j].x;
            q.y = pts[j].y - nrm[j].y;
        }
        Vs_ToClip(b, &q);
    }
    Vs_Draw(pWin, pCtx, offset, 2 * n + 2);
}

// @func 0x00bb1600
// Circle outline: n points on a circle of radius r around pCenter (Vs_RingPoints), transformed
// by the rows pRows, stroked with half width w as two closed strips (primitive 9, states set
// once): point / point + normal, then point / point - normal, the outer vertices with alpha 0.
// Same scheme as the arc sub_0bb2220 with the full turn and a closing pair instead of an extra
// point [V].  Callers: sub_0bb3850.
void sub_0bb1600(Unk_WindowContext* pWin, const Unk_Vec4f* pRows, const Unk_HudVec2* pCenter,
                 const Unk_Vec4f* pColor, uint32_t n, float r, float w)
{
    Unk_HudVec2 pts[n];
    Unk_HudVec2 nrm[n];
    Vs_RingPoints(pRows, pCenter, n, r, w, pts, nrm);

    Unk_GfxContext* pCtx = pWin->m_08;
    Vs_SetStates(pCtx, 9);
    Vs_RingStrip(pWin, pCtx, pts, nrm, n, pColor, 1.0f);
    Vs_RingStrip(pWin, pCtx, pts, nrm, n, pColor, -1.0f);
}

// @func 0x00bb2220
// Arc outline (render-1): n segments from angle a0 to a1 on a circle of radius r around pCenter,
// transformed by the rows pRows, stroked with half width w.  The arc point starts at
// (sin a0, -cos a0) and is turned by the step angle each segment (sin / cos of (a1 - a0) / n,
// the vaddsubps rotation).  Each point p = r * v + centre is transformed as
// (p.x, p.y, 0, 1) x rows; the tangent (v.y, -v.x, 0, 0) goes through the same rows, is
// normalised over all four lanes (rsqrt plus a Newton step) and turned into the normal
// (d.y * w, -d.x * w).  Two strips of 2n + 2 vertices follow (primitive 9, the states set once):
// point / point + normal, then point / point - normal; the outer vertices have alpha 0 [V].
// Callers: sub_0bb3850.
void sub_0bb2220(Unk_WindowContext* pWin, const Unk_Vec4f* pRows, const Unk_HudVec2* pCenter,
                 const Unk_Vec4f* pColor, uint32_t n, float r, float a0, float a1, float w)
{
    const float step = (a1 - a0) / (float)n;
    const float sStep = _FSin(step, 0);
    const float cStep = _FSin(step, 1);
    const uint32_t count = n + 1;
    Unk_HudVec2 pts[count];
    Unk_HudVec2 nrm[count];
    const float cr = pColor->m[0];
    const float cg = pColor->m[1];
    const float cb = pColor->m[2];
    float vx = _FSin(a0, 0);
    float vy = -_FSin(a0, 1);
    for (uint32_t i = 0; i < count; i++) {
        Unk_HudVec2 p;
        p.x = r * vx + pCenter->x;
        p.y = r * vy + pCenter->y;
        const float dx = vy;
        const float dy = -vx;
        float P[4], d[4];
        for (int k = 0; k < 4; k++) {
            P[k] = (pRows[2].m[k] * 0.0f + (p.x * pRows[0].m[k] + p.y * pRows[1].m[k])) + pRows[3].m[k];
            d[k] = 0.0f * pRows[2].m[k] + (dx * pRows[0].m[k] + dy * pRows[1].m[k]);
        }
        const float sum = (d[0] * d[0] + d[1] * d[1]) + (d[2] * d[2] + d[3] * d[3]);
        const float y0 = 1.0f / sqrtf(sum);   // INFERRED: vrsqrtps estimate
        const float inv = y0 + (y0 * 0.5f) * (0.0f - (y0 * y0 * sum + -1.0f));
        pts[i].x = P[0];
        pts[i].y = P[1];
        nrm[i].x = (d[1] * inv) * w;
        nrm[i].y = (0.0f - d[0] * inv) * w;
        const float nx = vx * cStep - vy * sStep;
        const float ny = vx * sStep + vy * cStep;
        vx = nx;
        vy = ny;
    }

    Unk_GfxContext* pCtx = pWin->m_08;
    Vs_SetStates(pCtx, 9);
    for (int side = 0; side < 2; side++) {
        uint32_t offset;
        Unk_T1363Vertex* v = Vs_Reserve(pWin->m_10, 2 * n + 2, &offset);
        for (uint32_t i = 0; i < count; i++) {
            Unk_T1363Vertex* a = &v[2 * i];
            a->m_color = *pColor;
            Vs_ToClip(a, &pts[i]);
            Unk_T1363Vertex* b = &v[2 * i + 1];
            b->m_color.m[0] = cr;
            b->m_color.m[1] = cg;
            b->m_color.m[2] = cb;
            b->m_color.m[3] = 0.0f;
            Unk_HudVec2 q;
            if (side == 0) {
                q.x = pts[i].x + nrm[i].x;
                q.y = pts[i].y + nrm[i].y;
            } else {
                q.x = pts[i].x - nrm[i].x;
                q.y = pts[i].y - nrm[i].y;
            }
            Vs_ToClip(b, &q);
        }
        Vs_Draw(pWin, pCtx, offset, 2 * n + 2);
    }
}

// @func 0x00bb3080
// Line from a to b, half width w: six vertices (strip, primitive 9) a + n, b + n, a, b, a - n,
// b - n with n the normal (a.y - b.y, b.x - a.x) scaled to w; the outer four have alpha 0.
// No length test: a zero-length line divides by zero [V 0xbb3303].
void sub_0bb3080(Unk_WindowContext* pWin, const Unk_HudVec2* a, const Unk_HudVec2* b,
                 const Unk_Vec4f* pColor, float w)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    Vs_SetStates(pCtx, 9);
    uint32_t offset;
    Unk_T1363Vertex* v = Vs_Reserve(pWin->m_10, 6, &offset);
    Unk_HudVec2 n;
    n.x = a->y - b->y;
    n.y = b->x - a->x;
    const float s = w / sqrtf(n.x * n.x + n.y * n.y);
    n.x = n.x * s;
    n.y = n.y * s;
    Unk_HudVec2 pts[6];
    pts[0].x = a->x + n.x;  pts[0].y = a->y + n.y;
    pts[1].x = n.x + b->x;  pts[1].y = n.y + b->y;
    pts[2] = *a;
    pts[3] = *b;
    pts[4].x = a->x - n.x;  pts[4].y = a->y - n.y;
    pts[5].x = b->x - n.x;  pts[5].y = b->y - n.y;
    for (uint32_t i = 0; i < 6; i++) {
        Vs_ToClip(&v[i], &pts[i]);
        v[i].m_color.m[0] = pColor->m[0];
        v[i].m_color.m[1] = pColor->m[1];
        v[i].m_color.m[2] = pColor->m[2];
        v[i].m_color.m[3] = (i == 2 || i == 3) ? pColor->m[3] : 0.0f;   // [V (i | 5) == 5 test]
    }
    Vs_Draw(pWin, pCtx, offset, 6);
}

// @func 0x00bb3470
// Quad p0..p3 (four vertices, primitive 8) in one colour.
void sub_0bb3470(Unk_WindowContext* pWin, const Unk_HudVec2* p0, const Unk_HudVec2* p1,
                 const Unk_HudVec2* p2, const Unk_HudVec2* p3, const Unk_Vec4f* pColor)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    Vs_SetStates(pCtx, 8);
    uint32_t offset;
    Unk_T1363Vertex* v = Vs_Reserve(pWin->m_10, 4, &offset);
    const Unk_HudVec2* pts[4] = { p0, p1, p2, p3 };
    for (uint32_t i = 0; i < 4; i++) {
        v[i].m_color = *pColor;
        Vs_ToClip(&v[i], pts[i]);
    }
    Vs_Draw(pWin, pCtx, offset, 4);
}

// @func 0x00bb5830
// Filled circle: the ring of sub_0bb1600 (Vs_RingPoints), then
//   1. primitive 7 (states set here): n + 2 vertices in pColor, the transformed centre, the n
//      ring points, and the centre again as the last vertex [V 0xbb5e57..0xbb5edd: it reuses the
//      centre's clip coordinates, not point 0];
//   2. primitive 9 (only the primitive type is set again): the outer edge strip, point / point -
//      normal with alpha 0 on the outer vertices, closed with point 0 (as sub_0bb1600's second
//      strip).
// The centre goes through the rows as (x, y, 0, 1) [V 0xbb5a6f..0xbb5c8b].  Callers: sub_0bb3850.
void sub_0bb5830(Unk_WindowContext* pWin, const Unk_Vec4f* pRows, const Unk_HudVec2* pCenter,
                 const Unk_Vec4f* pColor, uint32_t n, float r, float w)
{
    Unk_HudVec2 pts[n];
    Unk_HudVec2 nrm[n];
    Vs_RingPoints(pRows, pCenter, n, r, w, pts, nrm);

    Unk_HudVec2 c;
    c.x = ((pCenter->x * pRows[0].m[0] + pCenter->y * pRows[1].m[0]) + 0.0f * pRows[2].m[0]) + pRows[3].m[0];
    c.y = ((pCenter->x * pRows[0].m[1] + pCenter->y * pRows[1].m[1]) + 0.0f * pRows[2].m[1]) + pRows[3].m[1];

    Unk_GfxContext* pCtx = pWin->m_08;
    Vs_SetStates(pCtx, 7);
    uint32_t offset;
    Unk_T1363Vertex* v = Vs_Reserve(pWin->m_10, n + 2, &offset);
    v[0].m_color = *pColor;
    Vs_ToClip(&v[0], &c);
    for (uint32_t i = 0; i < n; i++) {
        v[i + 1].m_color = *pColor;
        Vs_ToClip(&v[i + 1], &pts[i]);
    }
    v[n + 1].m_color = *pColor;
    Vs_ToClip(&v[n + 1], &c);
    Vs_Draw(pWin, pCtx, offset, n + 2);

    sub_0b2f710(pCtx, 9);
    Vs_RingStrip(pWin, pCtx, pts, nrm, n, pColor, -1.0f);
}

// ---------------------------------------------------------------------------------------------
// sub_0bb3850: the recursive node walker (HudDrawQueue item 0x303f).  File-local overlays: no
// other TU reads these node layouts.  Every node is reached through a pointer that sits 4 bytes
// past a 32-bit type hash ([node - 4], compared at 0xbb38ef); a node holds a base value, a key
// count and a key array.  A key is {parameter index, lo, hi, value of the same shape}.
// ---------------------------------------------------------------------------------------------
struct Unk_T1363NodeList                 // the walker's second argument [V 0xbb38ab, 0xbb38e0]
{
    uint32_t              m_count;       // +0x00
    uint32_t              pad_04;
    const uint8_t* const* m_ppNodes;     // +0x08 node pointers (type hash at [node - 4])
};

struct Unk_T1363KeyHdr
{
    int32_t m_param;                     // +0x00 index into the parameter floats (movsxd)
    float   m_lo;                        // +0x04
    float   m_hi;                        // +0x08
};

// Circle (0xfe9af389 filled, 0xee7604ed outline): key stride 0x20 [V 0xbb3bcc, 0xbb439d].
struct Unk_T1363Circle { float m_width; uint32_t m_color; Unk_HudVec2 m_center; float m_radius; };
struct Unk_T1363CircleKey { Unk_T1363KeyHdr h; Unk_T1363Circle v; };
struct Unk_T1363CircleNode
{
    Unk_T1363Circle           v;         // +0x00
    uint32_t                  m_n;       // +0x14 segments
    uint32_t                  m_count;   // +0x18
    const Unk_T1363CircleKey* m_pKeys;   // +0x20
};
// Arc (0x9026612c): angles in degrees, key stride 0x28 [V 0xbb4205].
struct Unk_T1363Arc { float m_width; uint32_t m_color; Unk_HudVec2 m_center; float m_radius; float m_a0; float m_a1; };
struct Unk_T1363ArcKey { Unk_T1363KeyHdr h; Unk_T1363Arc v; };
struct Unk_T1363ArcNode
{
    Unk_T1363Arc           v;            // +0x00
    uint32_t               m_n;          // +0x1c
    uint32_t               m_count;      // +0x20
    const Unk_T1363ArcKey* m_pKeys;      // +0x28
};
// Quadratic curve (0x6942d96e): key stride 0x2c [V 0xbb4040].
struct Unk_T1363Curve3 { float m_width; uint32_t m_color; Unk_HudVec2 m_p[3]; };
struct Unk_T1363Curve3Key { Unk_T1363KeyHdr h; Unk_T1363Curve3 v; };
struct Unk_T1363Curve3Node
{
    Unk_T1363Curve3           v;         // +0x00
    uint32_t                  m_n;       // +0x20
    uint32_t                  pad_24;
    uint32_t                  m_count;   // +0x28
    const Unk_T1363Curve3Key* m_pKeys;   // +0x30
};
// Line (0xed3d0e3c): key stride 0x24 [V 0xbb455c].
struct Unk_T1363Line { float m_width; uint32_t m_color; Unk_HudVec2 m_p[2]; };
struct Unk_T1363LineKey { Unk_T1363KeyHdr h; Unk_T1363Line v; };
struct Unk_T1363LineNode
{
    Unk_T1363Line           v;           // +0x00
    uint32_t                m_count;     // +0x18
    const Unk_T1363LineKey* m_pKeys;     // +0x20
};
// Cubic curve (0x1a49949c) and quad (0xee3053ec, m_width and m_n unused): key stride 0x34
// [V 0xbb4775, 0xbb3dfb].
struct Unk_T1363Curve4 { float m_width; uint32_t m_color; Unk_HudVec2 m_p[4]; };
struct Unk_T1363Curve4Key { Unk_T1363KeyHdr h; Unk_T1363Curve4 v; };
struct Unk_T1363Curve4Node
{
    Unk_T1363Curve4           v;         // +0x00
    uint32_t                  m_n;       // +0x28 (cubic only)
    uint32_t                  pad_2c;
    uint32_t                  m_count;   // +0x30
    const Unk_T1363Curve4Key* m_pKeys;   // +0x38
};
// Group (0x9990c714): a 2D transform for its children, key stride 0x2c [V 0xbb3a54].
struct Unk_T1363GroupKey
{
    Unk_T1363KeyHdr h;
    float    m_scale;                    // +0x0c multiplies the walker's float argument
    uint32_t m_color;                    // +0x10
    float    m_tx, m_ty;                 // +0x14
    float    m_sx, m_sy;                 // +0x1c
    float    m_angle;                    // +0x24 degrees
    float    m_offset;                   // +0x28 weight of the walker's vector argument d
};
struct Unk_T1363GroupNode
{
    float                    m_scale;    // +0x00
    uint32_t                 m_color;    // +0x04
    const Unk_T1363NodeList* m_pChildren;// +0x08 node skipped when NULL [V 0xbb3923]
    float                    m_tx, m_ty; // +0x10
    float                    m_sx, m_sy; // +0x18
    float                    m_angle;    // +0x20
    uint32_t                 pad_24;
    uint32_t                 m_count;    // +0x28
    uint32_t                 pad_2c;
    const Unk_T1363GroupKey* m_pKeys;    // +0x30
    float                    m_offset;   // +0x38
};
static_assert(sizeof(Unk_T1363CircleKey) == 0x20 && offsetof(Unk_T1363CircleNode, m_pKeys) == 0x20, "circle");
static_assert(sizeof(Unk_T1363ArcKey) == 0x28 && offsetof(Unk_T1363ArcNode, m_pKeys) == 0x28, "arc");
static_assert(sizeof(Unk_T1363Curve3Key) == 0x2c && offsetof(Unk_T1363Curve3Node, m_pKeys) == 0x30, "curve3");
static_assert(sizeof(Unk_T1363LineKey) == 0x24 && offsetof(Unk_T1363LineNode, m_pKeys) == 0x20, "line");
static_assert(sizeof(Unk_T1363Curve4Key) == 0x34 && offsetof(Unk_T1363Curve4Node, m_pKeys) == 0x38, "curve4");
static_assert(sizeof(Unk_T1363GroupKey) == 0x2c && offsetof(Unk_T1363GroupNode, m_offset) == 0x38, "group");

// Key weight [V 0xbb3970..0xbb39af]: (param - lo) / (hi - lo) saturated, then w + (1 - w) * 0
// saturated again (the second step is a no-op for finite w; kept).  max / min keep the
// maxss / minss operand order (a NaN becomes 0, then stays 0).
static inline float Vs_KeyWeight(const float* pParams, const Unk_T1363KeyHdr* k)
{
    float w = (pParams[k->m_param] - k->m_lo) / (k->m_hi - k->m_lo);
    w = (w > 0.0f) ? w : 0.0f;
    w = (w < 1.0f) ? w : 1.0f;
    w = w + (1.0f - w) * 0.0f;
    w = (w > 0.0f) ? w : 0.0f;
    w = (w < 1.0f) ? w : 1.0f;
    return w;
}

// acc += w * rgba(c), bytes 0..3 = r, g, b, a, times 1/255 (0x1187580) [V 0xbb39da..0xbb3a4d].
static inline void Vs_AddColor(Unk_Vec4f* acc, uint32_t c, float w)
{
    const float u[4] = { (float)(c & 0xff) * (1.0f / 255.0f), (float)((c >> 8) & 0xff) * (1.0f / 255.0f),
                         (float)((c >> 16) & 0xff) * (1.0f / 255.0f), (float)(c >> 24) * (1.0f / 255.0f) };
    for (int k = 0; k < 4; k++)
        acc->m[k] += w * u[k];
}

// The colour sum is divided by the weight sum with vrcpps plus one Newton step (-1.0 at
// 0x1187630) [V 0xbb3c11..0xbb3c3d].
static inline void Vs_ScaleColorRcp(Unk_Vec4f* acc, float sum)
{
    const float y0 = 1.0f / sum;   // INFERRED: vrcpps estimate
    const float y = y0 + y0 * (0.0f - (sum * y0 + -1.0f));
    for (int k = 0; k < 4; k++)
        acc->m[k] *= y;
}

static inline Unk_HudVec2 Vs_Scaled(const Unk_HudVec2& p, float s)
{
    Unk_HudVec2 r;
    r.x = p.x * s;
    r.y = p.y * s;
    return r;
}

static inline void Vs_AddScaled(Unk_HudVec2* acc, const Unk_HudVec2& p, float w)
{
    acc->x += w * p.x;
    acc->y += w * p.y;
}

static inline Unk_Vec4f Vs_MulColor(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    Unk_Vec4f r;
    for (int k = 0; k < 4; k++)
        r.m[k] = a.m[k] * b.m[k];
    return r;
}

// out = a x b for row matrices whose rows 0..2 are directions and row 3 a point:
// out[i] = a[i].z * b[2] + (a[i].x * b[0] + a[i].y * b[1]), plus b[3] for i == 3 [V 0xbb5571..0xbb578f].
static inline void Vs_AffineMul(Unk_Vec4f* out, const Unk_Vec4f* a, const Unk_Vec4f* b)
{
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 4; k++) {
            float v = a[i].m[2] * b[2].m[k] + (a[i].m[0] * b[0].m[k] + a[i].m[1] * b[1].m[k]);
            if (i == 3)
                v = b[3].m[k] + v;
            out[i].m[k] = v;
        }
}

// Common tail of every blend: a weight sum below 1 adds (1 - sum) times the node's base value;
// above 1 the sums are normalised (a NaN sum does neither) [V 0xbb3bd9..0xbb3bef].
enum { VS_BLEND_BASE, VS_BLEND_NORMALISE, VS_BLEND_KEEP };
static inline int Vs_BlendMode(float sum)
{
    if (1.0f > sum)
        return VS_BLEND_BASE;
    if (sum > 1.0f)
        return VS_BLEND_NORMALISE;
    return VS_BLEND_KEEP;
}

// @func 0x00bb3850
// Walks a node list (HudDrawQueue item 0x303f: pWin, item +0x18 list, +0x20 parameter floats,
// +0x40 rows, +0x84 colour, +0xa0 vector, +0x80 width scale; hud-draw-queue.cpp).  For each node
// the keys are blended by the weights of their parameters (Vs_KeyWeight), the colour is
// multiplied by the colour argument and widths by the float argument, then the node is drawn:
//   0xfe9af389 filled circle (sub_0bb5830), 0xee7604ed circle outline (sub_0bb1600),
//   0x9026612c arc (sub_0bb2220), 0x6942d96e quadratic (sub_0bb2bc0), 0xed3d0e3c line
//   (sub_0bb3080), 0x1a49949c cubic (sub_0bb2df0), 0xee3053ec quad (sub_0bb3470),
//   0x9990c714 group: recurses into its children with rows = scale x rotation x translation x
//   rows; unknown hashes are skipped.
// Curve, line and quad points go through the rows here (sub_0bb15c0, inlined in the original);
// circle and arc centres are passed untransformed (their drawers transform).  sub_0ba9d30 /
// sub_0ba9df0 (empty in this build) bracket the walk.  Callers: Draw (0xaf10df), itself.
void sub_0bb3850(Unk_WindowContext* pWin, void* p, const void* a, const void* b, const void* c,
                 const void* d, float f)
{
    const Unk_T1363NodeList* pList = (const Unk_T1363NodeList*)p;
    const float* pParams = (const float*)a;
    const Unk_Vec4f* pRows = (const Unk_Vec4f*)b;
    const Unk_Vec4f cMul = *(const Unk_Vec4f*)c;
    const Unk_Vec4f* pVec = (const Unk_Vec4f*)d;

    sub_0ba9d30(0xa74);
    sub_0ba9d30(0x183c);
    for (uint32_t i = 0; i < pList->m_count; i++) {
        const uint8_t* pNode = pList->m_ppNodes[i];
        const uint32_t type = *(const uint32_t*)(pNode - 4);
        switch (type) {
        case 0xfe9af389:     // filled circle
        case 0xee7604ed: {   // circle outline
            const Unk_T1363CircleNode* n = (const Unk_T1363CircleNode*)pNode;
            float sum = 0.0f, width = 0.0f, radius = 0.0f;
            Unk_HudVec2 ctr = { 0.0f, 0.0f };
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363CircleKey* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    Vs_AddScaled(&ctr, key->v.m_center, w);
                    Vs_AddColor(&col, key->v.m_color, w);
                    width += w * key->v.m_width;
                    radius += w * key->v.m_radius;
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                Vs_AddScaled(&ctr, n->v.m_center, r);
                Vs_AddColor(&col, n->v.m_color, r);
                width += r * n->v.m_width;
                radius += r * n->v.m_radius;
                break;
            }
            case VS_BLEND_NORMALISE:
                ctr = Vs_Scaled(ctr, 1.0f / sum);
                Vs_ScaleColorRcp(&col, sum);
                width = width / sum;
                radius = radius / sum;
                break;
            }
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            if (type == 0xfe9af389)
                sub_0bb5830(pWin, pRows, &ctr, &color, n->m_n, radius, width * f);
            else
                sub_0bb1600(pWin, pRows, &ctr, &color, n->m_n, radius, width * f);
            break;
        }
        case 0x9026612c: {   // arc
            const Unk_T1363ArcNode* n = (const Unk_T1363ArcNode*)pNode;
            float sum = 0.0f, width = 0.0f, radius = 0.0f, a0 = 0.0f;
            float a1 = 1.0f;   // [V 0xbb4119, 0xbb4d26]: this sum starts at 1.0, not 0 (original)
            Unk_HudVec2 ctr = { 0.0f, 0.0f };
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363ArcKey* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    Vs_AddScaled(&ctr, key->v.m_center, w);
                    Vs_AddColor(&col, key->v.m_color, w);
                    a1 += w * key->v.m_a1;
                    a0 += w * key->v.m_a0;
                    width += w * key->v.m_width;
                    radius += w * key->v.m_radius;
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                Vs_AddScaled(&ctr, n->v.m_center, r);
                Vs_AddColor(&col, n->v.m_color, r);
                a1 += r * n->v.m_a1;
                a0 += r * n->v.m_a0;
                width += r * n->v.m_width;
                radius += r * n->v.m_radius;
                break;
            }
            case VS_BLEND_NORMALISE:
                ctr = Vs_Scaled(ctr, 1.0f / sum);
                a1 = a1 / sum;
                a0 = a0 / sum;
                width = width / sum;
                radius = radius / sum;
                Vs_ScaleColorRcp(&col, sum);
                break;
            }
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            sub_0bb2220(pWin, pRows, &ctr, &color, n->m_n, radius, (a0 * 3.1415927f) / 180.0f,
                        (a1 * 3.1415927f) / 180.0f, width * f);
            break;
        }
        case 0x6942d96e: {   // quadratic curve
            const Unk_T1363Curve3Node* n = (const Unk_T1363Curve3Node*)pNode;
            float sum = 0.0f, width = 0.0f;
            Unk_HudVec2 pt[3] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } };
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363Curve3Key* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    for (int j = 0; j < 3; j++)
                        Vs_AddScaled(&pt[j], key->v.m_p[j], w);
                    Vs_AddColor(&col, key->v.m_color, w);
                    width += w * key->v.m_width;
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                for (int j = 0; j < 3; j++)
                    Vs_AddScaled(&pt[j], n->v.m_p[j], r);
                Vs_AddColor(&col, n->v.m_color, r);
                width += r * n->v.m_width;
                break;
            }
            case VS_BLEND_NORMALISE: {
                const float inv = 1.0f / sum;
                width = width / sum;
                for (int j = 0; j < 3; j++)
                    pt[j] = Vs_Scaled(pt[j], inv);
                Vs_ScaleColorRcp(&col, sum);
                break;
            }
            }
            for (int j = 0; j < 3; j++)
                sub_0bb15c0(&pt[j], pRows);
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            sub_0bb2bc0(&pt[0], &pt[1], &pt[2], &color, n->m_n, width * f);
            break;
        }
        case 0xed3d0e3c: {   // line
            const Unk_T1363LineNode* n = (const Unk_T1363LineNode*)pNode;
            float sum = 0.0f, width = 0.0f;
            Unk_HudVec2 pt[2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363LineKey* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    for (int j = 0; j < 2; j++)
                        Vs_AddScaled(&pt[j], key->v.m_p[j], w);
                    Vs_AddColor(&col, key->v.m_color, w);
                    width += w * key->v.m_width;
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                for (int j = 0; j < 2; j++)
                    Vs_AddScaled(&pt[j], n->v.m_p[j], r);
                Vs_AddColor(&col, n->v.m_color, r);
                width += r * n->v.m_width;
                break;
            }
            case VS_BLEND_NORMALISE: {
                const float inv = 1.0f / sum;
                width = width / sum;
                for (int j = 0; j < 2; j++)
                    pt[j] = Vs_Scaled(pt[j], inv);
                Vs_ScaleColorRcp(&col, sum);
                break;
            }
            }
            for (int j = 0; j < 2; j++)
                sub_0bb15c0(&pt[j], pRows);
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            sub_0bb3080(pWin, &pt[0], &pt[1], &color, width * f);
            break;
        }
        case 0x1a49949c:     // cubic curve
        case 0xee3053ec: {   // quad (the width is neither blended nor used)
            const Unk_T1363Curve4Node* n = (const Unk_T1363Curve4Node*)pNode;
            const bool cubic = (type == 0x1a49949c);
            float sum = 0.0f, width = 0.0f;
            Unk_HudVec2 pt[4] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } };
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363Curve4Key* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    for (int j = 0; j < 4; j++)
                        Vs_AddScaled(&pt[j], key->v.m_p[j], w);
                    Vs_AddColor(&col, key->v.m_color, w);
                    if (cubic)
                        width += w * key->v.m_width;
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                for (int j = 0; j < 4; j++)
                    Vs_AddScaled(&pt[j], n->v.m_p[j], r);
                Vs_AddColor(&col, n->v.m_color, r);
                if (cubic)
                    width += r * n->v.m_width;
                break;
            }
            case VS_BLEND_NORMALISE: {
                const float inv = 1.0f / sum;
                if (cubic)
                    width = width / sum;
                for (int j = 0; j < 4; j++)
                    pt[j] = Vs_Scaled(pt[j], inv);
                Vs_ScaleColorRcp(&col, sum);
                break;
            }
            }
            for (int j = 0; j < 4; j++)
                sub_0bb15c0(&pt[j], pRows);
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            if (cubic)
                sub_0bb2df0(&pt[0], &pt[1], &pt[2], &pt[3], &color, n->m_n, width * f);
            else
                sub_0bb3470(pWin, &pt[0], &pt[1], &pt[2], &pt[3], &color);
            break;
        }
        case 0x9990c714: {   // group
            const Unk_T1363GroupNode* n = (const Unk_T1363GroupNode*)pNode;
            if (n->m_pChildren == NULL)
                break;
            float sum = 0.0f, scale = 0.0f, angle = 0.0f, offset = 0.0f;
            float tx = 0.0f, ty = 0.0f, sx = 0.0f, sy = 0.0f;
            Unk_Vec4f col = { { 0.0f, 0.0f, 0.0f, 0.0f } };
            for (uint32_t k = 0; k < n->m_count; k++) {
                const Unk_T1363GroupKey* key = &n->m_pKeys[k];
                const float w = Vs_KeyWeight(pParams, &key->h);
                if (w > 0.0f) {
                    sum += w;
                    sx += w * key->m_sx;
                    sy += w * key->m_sy;
                    tx += w * key->m_tx;
                    ty += w * key->m_ty;
                    angle += w * key->m_angle;
                    scale += w * key->m_scale;
                    offset += w * key->m_offset;
                    Vs_AddColor(&col, key->m_color, w);
                }
            }
            switch (Vs_BlendMode(sum)) {
            case VS_BLEND_BASE: {
                const float r = 1.0f - sum;
                scale += r * n->m_scale;
                sx += r * n->m_sx;
                sy += r * n->m_sy;
                tx += r * n->m_tx;
                ty += r * n->m_ty;
                angle += r * n->m_angle;
                offset += r * n->m_offset;
                Vs_AddColor(&col, n->m_color, r);
                break;
            }
            case VS_BLEND_NORMALISE: {
                offset = offset / sum;
                scale = scale / sum;
                const float inv = 1.0f / sum;
                angle = angle / sum;
                sx = sx * inv;
                sy = sy * inv;
                tx = tx * inv;
                ty = ty * inv;
                Vs_ScaleColorRcp(&col, sum);
                break;
            }
            }
            const float rad = (angle * 3.1415927f) / 180.0f;
            const float cs = _FSin(rad, 1);
            const float sn = _FSin(rad, 0);
            // scale, rotation and translation rows [V 0xbb54a9..0xbb5639]; the translation is
            // (tx, ty, 0) + offset * d, w = 1.
            const Unk_Vec4f S[4] = { { { sx, 0.0f, 0.0f, 0.0f } }, { { 0.0f, sy, 0.0f, 0.0f } },
                                     { { 0.0f, 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f, 1.0f } } };
            const Unk_Vec4f R[4] = { { { cs, sn, 0.0f, 0.0f } }, { { -sn, cs, 0.0f, 0.0f } },
                                     { { 0.0f, 0.0f, 1.0f, 0.0f } }, { { 0.0f, 0.0f, 0.0f, 1.0f } } };
            const Unk_Vec4f T[4] = { { { 1.0f, 0.0f, 0.0f, 0.0f } }, { { 0.0f, 1.0f, 0.0f, 0.0f } },
                                     { { 0.0f, 0.0f, 1.0f, 0.0f } },
                                     { { tx + offset * pVec->m[0], ty + offset * pVec->m[1],
                                         0.0f + offset * pVec->m[2], 1.0f } } };
            Unk_Vec4f M[4], N[4], F[4];
            Vs_AffineMul(M, S, R);
            Vs_AffineMul(N, M, T);
            Vs_AffineMul(F, N, pRows);
            const Unk_Vec4f color = Vs_MulColor(col, cMul);
            sub_0bb3850(pWin, (void*)n->m_pChildren, a, F, &color, d, scale * f);
            break;
        }
        default:
            break;
        }
    }
    sub_0ba9df0(pWin);
}
