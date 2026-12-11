// shared/src/ndlib/render/render-camera.cpp (TU 1240, 0xaa80c0..0xaae10e, 41 functions; 38 here).
// Reconstruction by render-11.  Path from the assert strings of SetupCamera (unique-cpp-path-string).
//
// The render camera (Unk_RenderCamera, unk/render.h, 0x290 bytes): basis vectors right / up /
// forward and position at +0x200..+0x230, aspect (+0x240), 1 / tan(fov / 2) or, for an
// orthographic camera (+0x270), 1 / half width (+0x244), near / far (+0x248 / +0x24c), a plane
// offset (+0x254) that every clip plane builder adds to the plane w, and a sub-rectangle
// (+0x278..+0x284, -1 / -1 / 1 / 1 by default) that adds up to four extra clip planes.  The
// update (sub_0aa8850, not reconstructed) derives the matrices at +0x000 (camera to world),
// +0x040 (world to camera), +0x080 (projection) and +0x0c0 (world to clip) from them.
//
// Globals: g_179daa0[2] (current cameras, accessors sub_0aa82a0 / sub_0aa82c0), g_179dfc0[2]
// (the previous frame's, sub_0aa82e0; sub_0aa8300 shifts current to previous), g_179e560 (one
// more camera, used by sub_0aac1a0).  Their constructor is the static initialiser 0xaadf70.
//
// Not reconstructed (released): sub_0aa8850 (3980 bytes, update: matrices, projection with the
// inlined render-camera.h helpers CreatePerspectiveProjectionZoom[InfiniteFar], g_181a770 and
// g_179f820 settings), sub_0aab570 (2965 bytes), sub_0aac1a0 (4149 bytes).
//
// Names with image evidence: SetupCamera (assert function name, already in the database),
// Unk_RenderCamera::IsValid (assert 'm_finalCamera.IsValid()' in camera-final.cpp's Set
// at 0xa252fb, which calls 0xaaafd0).  Everything else keeps placeholders.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-io.h"   // g_179f820 (display width / height at +0x08 / +0x0c)
#include "unk/render.h"

#define RENDER_CAMERA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/render-camera.cpp"

// @func 0x00aa80c0 sym=_ZL11sub_0aa80c0PcmPKcz
// @func 0x00aa8180 sym=_ZL11sub_0aa8180PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aa80c0, sub_0aa8180)

// ---------------------------------------------------------------------------------------------
// File-local vector helpers.  Each reproduces an inlined sequence of the image.
// ---------------------------------------------------------------------------------------------

// (v.xyz, 1) (vblendps with (0, 0, 0, 1), mask 8).
static inline __m128 RC_Point(__m128 v)
{
    return _mm_blend_ps(v, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
}

// (v.xyz, 0) (vpblendw with zero, mask 0x3f).
static inline __m128 RC_Vector(__m128 v)
{
    return _mm_blend_ps(_mm_setzero_ps(), v, 7);
}

// a x b as yzx(a * yzx(b) - yzx(a) * b), without clearing w (unlike UnkR_Cross) [V 0xaab2f2].
static inline __m128 RC_Cross(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    return _mm_permute_ps(t, 9);
}

// Adds the camera's plane offset to the plane's w when it is non-zero [V 0xaa984a].
static inline void RC_ApplyPlaneOffset(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, __m128 plane)
{
    UnkR_Store(*pPlane, plane);
    if (pCam->m_254 != 0.0f)
        UnkR_Store(*pPlane, _mm_add_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, pCam->m_254), plane));
}

// Transform of a point by the world-to-clip matrix at +0x0c0 (x, y, z splatted) [V 0xaac110].
static inline __m128 RC_ToClip(const Unk_RenderCamera* pCam, __m128 x, __m128 y, __m128 z)
{
    __m128 h = _mm_add_ps(_mm_mul_ps(x, pCam->m_0c0.row[0].m), _mm_mul_ps(y, pCam->m_0c0.row[1].m));
    h = _mm_add_ps(_mm_mul_ps(z, pCam->m_0c0.row[2].m), h);
    return _mm_add_ps(h, pCam->m_0c0.row[3].m);
}

// Three-float normalise in place; lengths up to 2^-63 are left unscaled [V 0xaadae6].
static inline void RC_Normalize3(float* v)
{
    float len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    float inv = (1.08420217e-19f >= len) ? 1.0f : 1.0f / len;
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
}

// One plane of the side-plane builder: kept when no cull direction is given or when the normal
// faces against it (sign of dot(normal, dir) set) [V 0xaa9f02].
static inline void RC_EmitSidePlane(Unk_Vec4f* pPlanes, uint32_t& n, __m128 normal, __m128 w,
                                    const Unk_Vec4f* pCullDir)
{
    if (pCullDir == NULL || _mm_movemask_ps(UnkV_Dot3(normal, UnkR_Load(*pCullDir))) != 0) {
        UnkR_Store(pPlanes[n], _mm_blend_ps(normal, w, 8));
        n++;
    }
}

// Rows a, b, c (w 0) and t (w 1) of an affine matrix to its inverse: transposed cofactors
// (b x c, c x a, a x b) over det = c . (a x b), translation -t through them, w column (0,0,0,1)
// [V 0xaad345..0xaad437; same sequence in sub_0aa8850 at 0xaa88e4].
static inline void RC_AffineInverse(Unk_Mat44* pOut, __m128 a, __m128 b, __m128 c, __m128 t)
{
    __m128 zero = _mm_setzero_ps();
    __m128 n0 = RC_Cross(b, c);
    __m128 n1 = RC_Cross(c, a);
    __m128 n2 = RC_Cross(a, b);
    __m128 negT = _mm_sub_ps(zero, t);
    __m128 rdet = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(c, n2)), zero, 8);
    __m128 lo = _mm_unpacklo_ps(n0, n1);
    __m128 hi = _mm_unpackhi_ps(n0, n1);
    __m128 r0 = _mm_shuffle_ps(lo, n2, 0x04);
    __m128 r1 = _mm_shuffle_ps(lo, n2, 0x1e);
    __m128 r2 = _mm_shuffle_ps(hi, n2, 0x24);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), r0), _mm_mul_ps(UnkV_Splat1(negT), r1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), r2), tr);
    pOut->row[0] = Unk_Vec4(_mm_mul_ps(r0, rdet));
    pOut->row[1] = Unk_Vec4(_mm_mul_ps(r1, rdet));
    pOut->row[2] = Unk_Vec4(_mm_mul_ps(r2, rdet));
    pOut->row[3] = Unk_Vec4(_mm_add_ps(_mm_mul_ps(tr, rdet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
}

// The five planes (four sides through the camera, near) used by the visibility tests.
static inline void RC_ViewPlanes(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes)
{
    Unk_Vec4f origin;
    UnkR_Store(origin, _mm_setzero_ps());
    sub_0aa9ea0(pCam, pPlanes, &origin, NULL);
    sub_0aa9900(pCam, &pPlanes[4], 0.0f);   // inlined in the image
}

// ---------------------------------------------------------------------------------------------
// Globals and their static initialiser.
// ---------------------------------------------------------------------------------------------

// @func 0x00aadf70 sym=_GLOBAL__sub_I_render_camera.cpp
// (static initialiser: the Unk_RenderCamera constructor on the five objects below.)
Unk_RenderCamera g_179daa0[2];   // current cameras [V 0xaa82a9]
Unk_RenderCamera g_179dfc0[2];   // previous frame's cameras [V 0xaa82e9]
Unk_RenderCamera g_179e560;      // used by sub_0aac1a0 (not reconstructed) [V 0xaac1e0]

// @func 0x00aa82a0
void* sub_0aa82a0(uint32_t index)
{
    return &g_179daa0[index];
}

// @func 0x00aa82c0
// Same body as sub_0aa82a0 (one caller, sub_0a96dc0).  Why there are two is UNRESOLVED.
Unk_RenderCamera* sub_0aa82c0(uint32_t index)
{
    return &g_179daa0[index];
}

// @func 0x00aa82e0
Unk_RenderCamera* sub_0aa82e0(uint32_t index)
{
    return &g_179dfc0[index];
}

// @func 0x00aa8300
// Keeps the current camera as the previous one and installs a new one (caller PostProcessUpdate).
// The copy skips +0x258..+0x25f and +0x288..+0x28f (member-wise copy) [V].
void sub_0aa8300(uint32_t index, const Unk_RenderCamera* pCam)
{
    g_179dfc0[index] = g_179daa0[index];
    g_179daa0[index] = *pCam;
}

// ---------------------------------------------------------------------------------------------
// Clip planes.  A plane is (normal.xyz, w) with dot(p, plane) >= 0 inside.
// ---------------------------------------------------------------------------------------------

// @func 0x00aa97e0
// Far plane at dist (the camera's far distance when 0); false when that is not positive.
bool sub_0aa97e0(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, float dist)
{
    __m128 pos = UnkR_Load(pCam->m_230);
    if (dist == 0.0f)
        dist = pCam->m_24c;
    if (!(dist > 0.0f))
        return false;
    __m128 dir = UnkR_Load(pCam->m_220);
    __m128 back = _mm_sub_ps(_mm_setzero_ps(), dir);
    __m128 w = _mm_add_ps(_mm_set1_ps(dist), UnkV_Dot3(pos, dir));
    RC_ApplyPlaneOffset(pCam, pPlane, _mm_blend_ps(back, w, 8));
    return true;
}

// @func 0x00aa9870
// sub_0aa97e0 relative to *pOrigin.  No caller found (argument order INFERRED).
bool sub_0aa9870(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, const Unk_Vec4f* pOrigin, float dist)
{
    __m128 pos = _mm_sub_ps(UnkR_Load(pCam->m_230), UnkR_Load(*pOrigin));
    if (dist == 0.0f)
        dist = pCam->m_24c;
    if (!(dist > 0.0f))
        return false;
    __m128 dir = UnkR_Load(pCam->m_220);
    __m128 back = _mm_sub_ps(_mm_setzero_ps(), dir);
    __m128 w = _mm_add_ps(_mm_set1_ps(dist), UnkV_Dot3(pos, dir));
    RC_ApplyPlaneOffset(pCam, pPlane, _mm_blend_ps(back, w, 8));
    return true;
}

// @func 0x00aa9900
// Near plane at dist (the camera's near distance when 0).
void sub_0aa9900(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, float dist)
{
    __m128 dir = UnkR_Load(pCam->m_220);
    __m128 pos = UnkR_Load(pCam->m_230);
    if (dist == 0.0f)
        dist = pCam->m_248;
    __m128 w = _mm_sub_ps(_mm_set1_ps(-dist), UnkV_Dot3(pos, dir));
    RC_ApplyPlaneOffset(pCam, pPlane, _mm_blend_ps(dir, w, 8));
}

// @func 0x00aa9980
// sub_0aa9900 relative to *pOrigin.  No caller found (argument order INFERRED).
void sub_0aa9980(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, const Unk_Vec4f* pOrigin, float dist)
{
    __m128 pos = _mm_sub_ps(UnkR_Load(pCam->m_230), UnkR_Load(*pOrigin));
    __m128 dir = UnkR_Load(pCam->m_220);
    if (dist == 0.0f)
        dist = pCam->m_248;
    __m128 w = _mm_sub_ps(_mm_set1_ps(-dist), UnkV_Dot3(pos, dir));
    RC_ApplyPlaneOffset(pCam, pPlane, _mm_blend_ps(dir, w, 8));
}

// @func 0x00aa9a10
// Up to four planes through the camera position and the edges of the sub-rectangle
// (+0x278 left, +0x280 right, +0x27c bottom, +0x284 top, in [-1, 1]); an edge at the border
// adds no plane.  Returns the count.  Roles of the four fields INFERRED.
uint32_t sub_0aa9a10(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes)
{
    uint32_t n = 0;
    const Unk_Mat44& m = pCam->m_000;
    if (pCam->m_278 > -1.0f) {
        __m128 s = _mm_mul_ps(_mm_set1_ps(pCam->m_278), m.row[0].m);
        __m128 f = _mm_mul_ps(_mm_set1_ps(pCam->m_244), m.row[2].m);
        __m128 o = RC_Point(UnkR_Load(pCam->m_230));
        __m128 a = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_sub_ps(s, m.row[1].m), f));
        __m128 b = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_add_ps(s, m.row[1].m), f));
        UnkR_Store(pPlanes[n++], UnkR_MakePlane(o, a, b));
    }
    if (1.0f > pCam->m_280) {
        __m128 s = _mm_mul_ps(_mm_set1_ps(pCam->m_280), m.row[0].m);
        __m128 f = _mm_mul_ps(_mm_set1_ps(pCam->m_244), m.row[2].m);
        __m128 o = RC_Point(UnkR_Load(pCam->m_230));
        __m128 a = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_add_ps(s, m.row[1].m), f));
        __m128 b = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_sub_ps(s, m.row[1].m), f));
        UnkR_Store(pPlanes[n++], UnkR_MakePlane(o, a, b));
    }
    if (pCam->m_27c > -1.0f) {
        __m128 s = _mm_mul_ps(_mm_set1_ps(pCam->m_27c), m.row[1].m);
        __m128 f = _mm_mul_ps(_mm_set1_ps(pCam->m_244), m.row[2].m);
        __m128 o = RC_Point(UnkR_Load(pCam->m_230));
        __m128 a = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_add_ps(m.row[0].m, s), f));
        __m128 b = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_sub_ps(s, m.row[0].m), f));
        UnkR_Store(pPlanes[n++], UnkR_MakePlane(o, a, b));
    }
    if (1.0f > pCam->m_284) {
        __m128 s = _mm_mul_ps(_mm_set1_ps(pCam->m_284), m.row[1].m);
        __m128 f = _mm_mul_ps(_mm_set1_ps(pCam->m_244), m.row[2].m);
        __m128 o = RC_Point(UnkR_Load(pCam->m_230));
        __m128 a = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_sub_ps(s, m.row[0].m), f));
        __m128 b = _mm_add_ps(m.row[3].m, _mm_add_ps(_mm_add_ps(m.row[0].m, s), f));
        UnkR_Store(pPlanes[n++], UnkR_MakePlane(o, a, b));
    }
    return n;
}

// @func 0x00aa9e70
uint32_t sub_0aa9e70(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes, const void* p)
{
    Unk_Vec4f origin;
    UnkR_Store(origin, _mm_setzero_ps());
    return sub_0aa9ea0(pCam, pPlanes, &origin, (const Unk_Vec4f*)p);
}

// @func 0x00aa9ea0
// The four side planes relative to *pOrigin, in the order left, right, top, bottom [I].  With
// pCullDir only planes whose normal faces against it are written (packed).  Returns the count.
uint32_t sub_0aa9ea0(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlanes, const Unk_Vec4f* pOrigin,
                     const Unk_Vec4f* pCullDir)
{
    __m128 pos = _mm_sub_ps(UnkR_Load(pCam->m_230), UnkR_Load(*pOrigin));
    __m128 zero = _mm_setzero_ps();
    uint32_t n = 0;
    if (pCam->m_270) {
        // Orthographic: planes at 1 / m_244 along right and m_240 / m_244 along up.
        __m128 right = UnkR_Load(pCam->m_200);
        __m128 up = UnkR_Load(pCam->m_210);
        __m128 left = _mm_sub_ps(zero, right);
        __m128 down = _mm_sub_ps(zero, up);
        __m128 wx = _mm_set1_ps(1.0f / pCam->m_244);
        RC_EmitSidePlane(pPlanes, n, left, _mm_sub_ps(wx, UnkV_Dot3(pos, left)), pCullDir);
        RC_EmitSidePlane(pPlanes, n, right, _mm_sub_ps(wx, UnkV_Dot3(pos, right)), pCullDir);
        __m128 wy = _mm_set1_ps(pCam->m_240 / pCam->m_244);
        RC_EmitSidePlane(pPlanes, n, up, _mm_sub_ps(wy, UnkV_Dot3(pos, up)), pCullDir);
        RC_EmitSidePlane(pPlanes, n, down, _mm_sub_ps(wy, UnkV_Dot3(pos, down)), pCullDir);
    } else {
        // Perspective: normals of the side planes through the camera position.
        float a = pCam->m_244;
        float b = pCam->m_240;
        float ia = 1.0f / sqrtf(a * a + 1.0f);
        float ib = 1.0f / sqrtf(a * a + b * b);
        __m128 fwd = UnkR_Load(pCam->m_220);
        __m128 x = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(a), UnkR_Load(pCam->m_200)), _mm_set1_ps(ia));
        __m128 fx = _mm_mul_ps(fwd, _mm_set1_ps(ia));
        __m128 fy = _mm_mul_ps(_mm_mul_ps(fwd, _mm_set1_ps(b)), _mm_set1_ps(ib));
        __m128 y = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(a), UnkR_Load(pCam->m_210)), _mm_set1_ps(ib));
        __m128 n0 = _mm_sub_ps(fx, x);
        __m128 n1 = _mm_add_ps(fx, x);
        __m128 n2 = _mm_add_ps(fy, y);
        __m128 n3 = _mm_sub_ps(fy, y);
        RC_EmitSidePlane(pPlanes, n, n0, _mm_sub_ps(zero, UnkV_Dot3(pos, n0)), pCullDir);
        RC_EmitSidePlane(pPlanes, n, n1, _mm_sub_ps(zero, UnkV_Dot3(pos, n1)), pCullDir);
        RC_EmitSidePlane(pPlanes, n, n2, _mm_sub_ps(zero, UnkV_Dot3(pos, n2)), pCullDir);
        RC_EmitSidePlane(pPlanes, n, n3, _mm_sub_ps(zero, UnkV_Dot3(pos, n3)), pCullDir);
    }
    if (pCam->m_254 != 0.0f && n != 0) {
        __m128 offset = _mm_setr_ps(0.0f, 0.0f, 0.0f, pCam->m_254);
        for (uint32_t i = 0; i < n; ++i)
            UnkR_Store(pPlanes[i], _mm_add_ps(offset, UnkR_Load(pPlanes[i])));
    }
    return n;
}

// ---------------------------------------------------------------------------------------------
// Frustum corners: near (0..3) then far (4..7), each right-down, left-down, right-up, left-up [I].
// A non-zero plane offset moves the apex back along the view direction by
// offset * sqrt(m_244^2 + 1) and the distances by the same amount.
// ---------------------------------------------------------------------------------------------

// @func 0x00aaa4a0
// sub_0aaa6a0 relative to *pOrigin.  Argument order of the floats vs. pOrigin INFERRED.
void sub_0aaa4a0(const Unk_RenderCamera* pCam, Unk_Vec4f* pCorners, const Unk_Vec4f* pOrigin,
                 float nearDist, float farDist)
{
    __m128 pos = _mm_sub_ps(UnkR_Load(pCam->m_230), UnkR_Load(*pOrigin));
    float offset = pCam->m_254;
    float back;
    if (offset != 0.0f) {
        back = offset * sqrtf(pCam->m_244 * pCam->m_244 + 1.0f);
        pos = _mm_sub_ps(RC_Point(pos), _mm_mul_ps(RC_Vector(UnkR_Load(pCam->m_220)), _mm_set1_ps(back)));
    } else {
        back = 0.0f;
    }
    if (nearDist == 0.0f)
        nearDist = pCam->m_248;
    float nearD = (offset != 0.0f) ? nearDist + (back - offset) : nearDist;
    float b = pCam->m_240;
    float a = pCam->m_244;
    bool ortho = pCam->m_270 != 0;
    __m128 fwd = RC_Vector(UnkR_Load(pCam->m_220));
    __m128 hx, hy;
    if (ortho) {
        hx = _mm_set1_ps(1.0f / a);
        hy = _mm_set1_ps(b / a);
    } else {
        hx = _mm_set1_ps(nearD / a);
        hy = _mm_mul_ps(_mm_set1_ps(b), hx);
    }
    __m128 origin = RC_Point(pos);
    __m128 nearOff = _mm_mul_ps(fwd, _mm_set1_ps(nearD));
    if (farDist == 0.0f) {
        farDist = pCam->m_24c;
        if (!(farDist > 0.0f))
            farDist = 1000.0f;
    }
    __m128 nc = _mm_add_ps(origin, nearOff);
    float farD = (offset != 0.0f) ? farDist + (back + offset) : farDist;
    __m128 fc = _mm_add_ps(origin, _mm_mul_ps(fwd, _mm_set1_ps(farD)));
    __m128 fx, fy;
    if (ortho) {
        fy = _mm_set1_ps(b / a);
        fx = _mm_set1_ps(1.0f / a);
    } else {
        fx = _mm_set1_ps(farD / a);
        fy = _mm_mul_ps(_mm_set1_ps(b), fx);
    }
    __m128 right = RC_Vector(UnkR_Load(pCam->m_200));
    __m128 up = RC_Vector(UnkR_Load(pCam->m_210));
    __m128 rx = _mm_mul_ps(hx, right);
    __m128 uy = _mm_mul_ps(hy, up);
    __m128 fuy = _mm_mul_ps(fy, up);
    UnkR_Store(pCorners[0], _mm_sub_ps(_mm_add_ps(nc, rx), uy));
    UnkR_Store(pCorners[1], _mm_sub_ps(_mm_sub_ps(nc, rx), uy));
    UnkR_Store(pCorners[2], _mm_add_ps(_mm_add_ps(nc, rx), uy));
    UnkR_Store(pCorners[3], _mm_add_ps(_mm_sub_ps(nc, rx), uy));
    __m128 frx = _mm_mul_ps(fx, right);
    UnkR_Store(pCorners[4], _mm_sub_ps(_mm_add_ps(fc, frx), fuy));
    UnkR_Store(pCorners[5], _mm_sub_ps(_mm_sub_ps(fc, frx), fuy));
    UnkR_Store(pCorners[6], _mm_add_ps(_mm_add_ps(fc, frx), fuy));
    UnkR_Store(pCorners[7], _mm_add_ps(_mm_sub_ps(fc, frx), fuy));
}

// @func 0x00aaa6a0
// Distances 0 mean the camera's near / far (far 1000 when the camera has none).
void sub_0aaa6a0(const Unk_RenderCamera* pCam, Unk_Vec4f* pCorners, float nearDist, float farDist)
{
    __m128 pos = UnkR_Load(pCam->m_230);
    float offset = pCam->m_254;
    float back;
    if (offset != 0.0f) {
        back = offset * sqrtf(pCam->m_244 * pCam->m_244 + 1.0f);
        pos = _mm_sub_ps(RC_Point(pos), _mm_mul_ps(RC_Vector(UnkR_Load(pCam->m_220)), _mm_set1_ps(back)));
    } else {
        back = 0.0f;
    }
    if (nearDist == 0.0f)
        nearDist = pCam->m_248;
    float nearD = (offset != 0.0f) ? (back - offset) + nearDist : nearDist;
    float b = pCam->m_240;
    float a = pCam->m_244;
    bool ortho = pCam->m_270 != 0;
    __m128 fwd = RC_Vector(UnkR_Load(pCam->m_220));
    __m128 hx, hy;
    if (ortho) {
        hx = _mm_set1_ps(1.0f / a);
        hy = _mm_set1_ps(b / a);
    } else {
        hx = _mm_set1_ps(nearD / a);
        hy = _mm_mul_ps(_mm_set1_ps(b), hx);
    }
    __m128 origin = RC_Point(pos);
    __m128 nearOff = _mm_mul_ps(fwd, _mm_set1_ps(nearD));
    if (farDist == 0.0f) {
        farDist = pCam->m_24c;
        if (!(farDist > 0.0f))
            farDist = 1000.0f;
    }
    __m128 nc = _mm_add_ps(origin, nearOff);
    float farD = (offset != 0.0f) ? (offset + back) + farDist : farDist;
    __m128 fc = _mm_add_ps(origin, _mm_mul_ps(fwd, _mm_set1_ps(farD)));
    __m128 fx, fy;
    if (ortho) {
        fy = _mm_set1_ps(b / a);
        fx = _mm_set1_ps(1.0f / a);
    } else {
        fx = _mm_set1_ps(farD / a);
        fy = _mm_mul_ps(_mm_set1_ps(b), fx);
    }
    __m128 right = RC_Vector(UnkR_Load(pCam->m_200));
    __m128 up = RC_Vector(UnkR_Load(pCam->m_210));
    __m128 rx = _mm_mul_ps(hx, right);
    __m128 uy = _mm_mul_ps(hy, up);
    __m128 fuy = _mm_mul_ps(fy, up);
    UnkR_Store(pCorners[0], _mm_sub_ps(_mm_add_ps(nc, rx), uy));
    UnkR_Store(pCorners[1], _mm_sub_ps(_mm_sub_ps(nc, rx), uy));
    UnkR_Store(pCorners[2], _mm_add_ps(_mm_add_ps(nc, rx), uy));
    UnkR_Store(pCorners[3], _mm_add_ps(_mm_sub_ps(nc, rx), uy));
    __m128 frx = _mm_mul_ps(fx, right);
    UnkR_Store(pCorners[4], _mm_sub_ps(_mm_add_ps(fc, frx), fuy));
    UnkR_Store(pCorners[5], _mm_sub_ps(_mm_sub_ps(fc, frx), fuy));
    UnkR_Store(pCorners[6], _mm_add_ps(_mm_add_ps(fc, frx), fuy));
    UnkR_Store(pCorners[7], _mm_add_ps(_mm_sub_ps(fc, frx), fuy));
}

// ---------------------------------------------------------------------------------------------
// Visibility tests against the side planes and the near plane (no far plane).
// ---------------------------------------------------------------------------------------------

// @func 0x00aaa8a0
// Sphere (centre xyz, radius w) at least partly inside.  28 callers.
bool sub_0aaa8a0(const Unk_RenderCamera* pCam, const Unk_Vec4f* pSphere)
{
    Unk_Vec4f planes[5];
    RC_ViewPlanes(pCam, planes);
    __m128 s = UnkR_Load(*pSphere);
    __m128 p = RC_Point(s);
    __m128 r = UnkV_Splat3(s);
    for (uint32_t i = 0; i < 5; ++i) {
        if (_mm_movemask_ps(_mm_add_ps(r, UnkV_Dot4(p, UnkR_Load(planes[i])))) != 0)
            return false;
    }
    return true;
}

// @func 0x00aaaa40
// Smallest signed distance of a point to the five planes (positive inside).
float sub_0aaaa40(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint)
{
    Unk_Vec4f planes[5];
    RC_ViewPlanes(pCam, planes);
    __m128 p = RC_Point(UnkR_Load(*pPoint));
    float d = 3.40282347e+38f;
    for (uint32_t i = 0; i < 5; ++i) {
        float t = _mm_cvtss_f32(UnkV_Dot4(p, UnkR_Load(planes[i])));
        d = (t < d) ? t : d;
    }
    return d;
}

// @func 0x00aaab90
// Segment a-b not entirely behind any of the five planes.
bool sub_0aaab90(const Unk_RenderCamera* pCam, const Unk_Vec4f* pA, const Unk_Vec4f* pB)
{
    Unk_Vec4f planes[5];
    RC_ViewPlanes(pCam, planes);
    __m128 a = RC_Point(UnkR_Load(*pA));
    __m128 b = RC_Point(UnkR_Load(*pB));
    for (uint32_t i = 0; i < 5; ++i) {
        __m128 plane = UnkR_Load(planes[i]);
        if (_mm_movemask_ps(UnkV_Dot4(a, plane)) != 0 && _mm_movemask_ps(UnkV_Dot4(b, plane)) != 0)
            return false;
    }
    return true;
}

// @func 0x00aaae10
// Point inside the five planes.
bool sub_0aaae10(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint)
{
    Unk_Vec4f planes[5];
    RC_ViewPlanes(pCam, planes);
    __m128 p = RC_Point(UnkR_Load(*pPoint));
    bool inside = true;
    for (uint32_t i = 0; i < 5 && inside; ++i) {
        if (_mm_movemask_ps(UnkV_Dot4(p, UnkR_Load(planes[i]))) != 0)
            inside = false;
    }
    return inside;
}

// @func 0x00aaaf30
// Angle in degrees between the view direction and the direction to *pPoint, splatted.
Unk_Vec4 sub_0aaaf30(const Unk_RenderCamera* pCam, const Unk_Vec4f* pPoint)
{
    __m128 d = UnkR_Normalize(_mm_sub_ps(UnkR_Load(*pPoint), UnkR_Load(pCam->m_230)));
    float c = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, UnkR_Load(pCam->m_220))));
    return Unk_Vec4(_mm_set1_ps(acosf(c) * 57.2957795f));
}

// Lane test of IsValid: the splatted lane equals itself (not NaN) [V 0xaab032].
static inline bool RC_LaneIsNumber(__m128 lane)
{
    return _mm_movemask_ps(_mm_cmpeq_ps(lane, lane)) == 0xf;
}

// @func 0x00aaafd0
// No NaN in the scalars +0x240..+0x250 and in xyz of position, direction, up and right.
bool Unk_RenderCamera::IsValid() const
{
    if (m_240 != m_240)
        return false;
    if (m_244 != m_244)
        return false;
    if (m_248 != m_248)
        return false;
    if (m_24c != m_24c)
        return false;
    if (m_250 != m_250)
        return false;
    __m128 v = UnkR_Load(m_230);
    if (!RC_LaneIsNumber(UnkV_Splat0(v)) || !RC_LaneIsNumber(UnkV_Splat1(v)) || !RC_LaneIsNumber(UnkV_Splat2(v)))
        return false;
    v = UnkR_Load(m_220);
    if (!RC_LaneIsNumber(UnkV_Splat0(v)) || !RC_LaneIsNumber(UnkV_Splat1(v)) || !RC_LaneIsNumber(UnkV_Splat2(v)))
        return false;
    v = UnkR_Load(m_210);
    if (!RC_LaneIsNumber(UnkV_Splat0(v)) || !RC_LaneIsNumber(UnkV_Splat1(v)) || !RC_LaneIsNumber(UnkV_Splat2(v)))
        return false;
    v = UnkR_Load(m_200);
    if (!RC_LaneIsNumber(UnkV_Splat0(v)) || !RC_LaneIsNumber(UnkV_Splat1(v)))
        return false;
    return RC_LaneIsNumber(UnkV_Splat2(v));
}

// ---------------------------------------------------------------------------------------------
// Set-up.
// ---------------------------------------------------------------------------------------------

// @func 0x00aab190
// Camera at *pPos looking along *pDir (normalised); the up reference is +y, or +z when the
// direction is within ~8 degrees of vertical (|dir.y| > 0.99).  fov in radians.
void SetupCamera(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, bool ortho,
                 float nearDist, float farDist, float fov, float aspect)
{
    RECON_ASSERT(fov > 0.0f, "fFov > 0", RENDER_CAMERA_FILE, "SetupCamera", 0x1f8);
    pCam->m_248 = nearDist;
    pCam->m_24c = farDist;
    pCam->m_244 = 1.0f / tanf(fov * 0.5f);
    pCam->m_240 = aspect;
    UnkR_Store(pCam->m_230, UnkR_Load(*pPos));
    __m128 dir = UnkR_Normalize(UnkR_Load(*pDir));
    UnkR_Store(pCam->m_220, dir);
    __m128 up;
    if (fabsf(_mm_cvtss_f32(_mm_movehdup_ps(dir))) > 0.99f)
        up = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    else
        up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 right = RC_Cross(up, dir);
    UnkR_Store(pCam->m_210, UnkR_Normalize(RC_Cross(dir, right)));
    UnkR_Store(pCam->m_200, UnkR_Normalize(right));
    pCam->m_270 = ortho;
}

// @func 0x00aab3f0
// SetupCamera with an explicit up vector and m_244 / m_240 given directly (callers: runtime
// lights, player aiming).  Same prototype as the declaration by o55-ndfx-2.
void sub_0aab3f0(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, const Unk_Vec4f* pUp,
                 bool flag, float nearDist, float farDist, float a, float b)
{
    pCam->m_248 = nearDist;
    pCam->m_24c = farDist;
    pCam->m_244 = a;
    pCam->m_240 = b;
    UnkR_Store(pCam->m_230, UnkR_Load(*pPos));
    __m128 dir = UnkR_Normalize(UnkR_Load(*pDir));
    UnkR_Store(pCam->m_220, dir);
    __m128 right = RC_Cross(UnkR_Load(*pUp), dir);
    UnkR_Store(pCam->m_210, UnkR_Normalize(RC_Cross(dir, right)));
    UnkR_Store(pCam->m_200, UnkR_Normalize(right));
    pCam->m_270 = flag;
}

// ---------------------------------------------------------------------------------------------
// Projection to the screen.
// ---------------------------------------------------------------------------------------------

// @func 0x00aac110
// Clip-space x / y divided by |w| (no behind-camera test).
void sub_0aac110(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint)
{
    __m128 p = UnkR_Load(*pPoint);
    __m128 h = RC_ToClip(pCam, UnkV_Splat0(p), UnkV_Splat1(p), UnkV_Splat2(p));
    __m128 rw = UnkV_RecipNR(UnkV_Splat0(UnkV_Abs(_mm_permute_ps(h, 0xe7))));
    *pX = _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat0(h), rw));
    *pY = _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat1(h), rw));
}

// Clip position to display pixels (y down); false when clip z < 0 [V 0xaad680].
static inline bool RC_ClipToPixels(__m128 h, float* pX, float* pY)
{
    if (0.0f > _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(h), 1))))
        return false;
    __m128 rw = UnkV_RecipNR(UnkV_Splat3(h));
    *pX = (float)g_179f820.field_08 * 0.5f * (_mm_cvtss_f32(h) * _mm_cvtss_f32(rw) + 1.0f);
    *pY = (float)g_179f820.field_0c * 0.5f * (1.0f - _mm_cvtss_f32(_mm_movehdup_ps(h)) * _mm_cvtss_f32(_mm_movehdup_ps(rw)));
    return true;
}

// @func 0x00aad640
// World point to display pixels.  29 callers.
bool sub_0aad640(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint)
{
    __m128 p = UnkR_Load(*pPoint);
    return RC_ClipToPixels(RC_ToClip(pCam, UnkV_Splat0(p), UnkV_Splat1(p), UnkV_Splat2(p)), pX, pY);
}

// @func 0x00aad730
// sub_0aad640 with the point as three floats.  No caller found.
bool sub_0aad730(const Unk_RenderCamera* pCam, float* pX, float* pY, float x, float y, float z)
{
    return RC_ClipToPixels(RC_ToClip(pCam, _mm_set1_ps(x), _mm_set1_ps(y), _mm_set1_ps(z)), pX, pY);
}

// @func 0x00aad820
// World point to the 1280 x 720 virtual screen (y down); false when clip z < 0.
bool sub_0aad820(const Unk_RenderCamera* pCam, float* pX, float* pY, const Unk_Vec4f* pPoint)
{
    __m128 p = UnkR_Load(*pPoint);
    __m128 h = RC_ToClip(pCam, UnkV_Splat0(p), UnkV_Splat1(p), UnkV_Splat2(p));
    if (0.0f > _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(h), 1))))
        return false;
    __m128 rw = UnkV_RecipNR(UnkV_Splat3(h));
    *pX = (_mm_cvtss_f32(h) * _mm_cvtss_f32(rw) + 1.0f) * 640.0f;
    *pY = (1.0f - _mm_cvtss_f32(_mm_movehdup_ps(h)) * _mm_cvtss_f32(_mm_movehdup_ps(rw))) * 360.0f;
    return true;
}

// @func 0x00aad8f0
// Same body as sub_0aad730 (separate copy in the image; no caller found).
bool sub_0aad8f0(const Unk_RenderCamera* pCam, float* pX, float* pY, float x, float y, float z)
{
    return RC_ClipToPixels(RC_ToClip(pCam, _mm_set1_ps(x), _mm_set1_ps(y), _mm_set1_ps(z)), pX, pY);
}

// ---------------------------------------------------------------------------------------------
// Screen to world.
// ---------------------------------------------------------------------------------------------

// Normalised device x / y (from [-1, 1]) to the view ray: origin = camera position, direction
// forward + x / P00 * right - y / P11 * up, normalised [V 0xaada17..0xaadb44].
static inline void RC_NdcToRay(const Unk_RenderCamera* pCam, float* pOrigin, float* pDir, float nx, float ny)
{
    nx = nx * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[0].m[0])));
    ny = ny * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[1].m[1])));
    const float* r0 = (const float*)&pCam->m_000.row[0];
    const float* r1 = (const float*)&pCam->m_000.row[1];
    const float* r2 = (const float*)&pCam->m_000.row[2];
    const float* r3 = (const float*)&pCam->m_000.row[3];
    pDir[0] = r2[0] + (r0[0] * nx - r1[0] * ny);
    pDir[1] = r2[1] + (r0[1] * nx - r1[1] * ny);
    pDir[2] = r2[2] + (r0[2] * nx - r1[2] * ny);
    pOrigin[0] = r3[0];
    pOrigin[1] = r3[1];
    pOrigin[2] = r3[2];
    RC_Normalize3(pDir);
}

// @func 0x00aad9e0
// Display pixel (sx, sy) to a world ray.  No caller found.
void sub_0aad9e0(const Unk_RenderCamera* pCam, float* pOrigin, float* pDir, float sx, float sy)
{
    float nx = (sx + sx) / (float)g_179f820.field_08 + -1.0f;
    float ny = (sy + sy) / (float)g_179f820.field_0c + -1.0f;
    RC_NdcToRay(pCam, pOrigin, pDir, nx, ny);
}

// @func 0x00aadb50
// sub_0aad9e0 for the 1280 x 720 virtual screen (caller sub_0299220).
void sub_0aadb50(const Unk_RenderCamera* pCam, float* pOrigin, float* pDir, float sx, float sy)
{
    float nx = (sx + sx) / 1280.0f + -1.0f;
    float ny = (sy + sy) / 720.0f + -1.0f;
    RC_NdcToRay(pCam, pOrigin, pDir, nx, ny);
}

// @func 0x00aadcb0
// Direction x * right + y * up + forward (normalised) and the point one unit along it from the
// camera.  No caller found.
void sub_0aadcb0(const Unk_RenderCamera* pCam, float* pPoint, float* pDir, float x, float y)
{
    const float* r0 = (const float*)&pCam->m_000.row[0];
    const float* r1 = (const float*)&pCam->m_000.row[1];
    const float* r2 = (const float*)&pCam->m_000.row[2];
    pDir[0] = r2[0] + (x * r0[0] + y * r1[0]);
    pDir[1] = r2[1] + (x * r0[1] + y * r1[1]);
    pDir[2] = r2[2] + (x * r0[2] + y * r1[2]);
    RC_Normalize3(pDir);
    pPoint[0] = pDir[0] + pCam->m_230.m[0];
    pPoint[1] = pDir[1] + pCam->m_230.m[1];
    pPoint[2] = pDir[2] + pCam->m_230.m[2];
}

// @func 0x00aadd90
// World point (three floats) to camera space through the matrix at +0x040.  No caller found.
void sub_0aadd90(const Unk_RenderCamera* pCam, const float* pIn, float* pOut)
{
    const float* r0 = (const float*)&pCam->m_040.row[0];
    const float* r1 = (const float*)&pCam->m_040.row[1];
    const float* r2 = (const float*)&pCam->m_040.row[2];
    const float* r3 = (const float*)&pCam->m_040.row[3];
    pOut[0] = r3[0] + ((pIn[0] * r0[0] + pIn[1] * r1[0]) + pIn[2] * r2[0]);
    pOut[1] = r3[1] + ((pIn[0] * r0[1] + pIn[1] * r1[1]) + pIn[2] * r2[1]);
    pOut[2] = r3[2] + ((pIn[0] * r0[2] + pIn[1] * r1[2]) + pIn[2] * r2[2]);
}

// @func 0x00aade40
// Display pixel to view-plane slopes x / P00 and -y / P11.  No caller found.
void sub_0aade40(const Unk_RenderCamera* pCam, float* pX, float* pY, float sx, float sy)
{
    *pX = ((sx + sx) / (float)g_179f820.field_08 + -1.0f)
        * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[0].m[0])));
    *pY = -(((sy + sy) / (float)g_179f820.field_0c + -1.0f)
            * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[1].m[1]))));
}

// @func 0x00aadee0
// sub_0aade40 for the 1280 x 720 virtual screen.  No caller found.
void sub_0aadee0(const Unk_RenderCamera* pCam, float* pX, float* pY, float sx, float sy)
{
    *pX = ((sx + sx) / 1280.0f + -1.0f) * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[0].m[0])));
    *pY = -(((sy + sy) / 720.0f + -1.0f) * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(pCam->m_080.row[1].m[1]))));
}

// ---------------------------------------------------------------------------------------------
// Special cameras.
// ---------------------------------------------------------------------------------------------

// @func 0x00aad1e0
// Orthographic camera framing a sphere (centre xyz, radius w) from 3 radii back along *pDir,
// near / far = radius * nearScale / farScale; writes its view matrix and the inverse, updates
// it and enables the extra planes.  False (camera half set) when the radius is below 0.001.
// No caller found (virtual or unused: UNRESOLVED).
bool sub_0aad1e0(Unk_RenderCamera* pCam, const Unk_Vec4f* pDir, const Unk_Vec4f* pUp, const Unk_Vec4f* pSphere,
                 Unk_Mat44* pView, Unk_Mat44* pInvView, float nearScale, float farScale)
{
    __m128 dir = UnkR_Load(*pDir);
    __m128 s = UnkR_Load(*pSphere);
    __m128 pos = _mm_sub_ps(s, _mm_mul_ps(UnkV_Splat3(s), _mm_mul_ps(dir, _mm_set1_ps(3.0f))));
    float radius = _mm_cvtss_f32(UnkV_Splat3(s));
    UnkR_Store(pCam->m_230, pos);
    UnkR_Store(pCam->m_220, dir);
    __m128 up = UnkR_Load(*pUp);
    UnkR_Store(pCam->m_210, up);
    __m128 right = UnkR_Normalize(RC_Cross(up, dir));
    UnkR_Store(pCam->m_200, right);
    pCam->m_248 = radius * nearScale;
    pCam->m_24c = radius * farScale;
    if (0.001f > radius)
        return false;
    pCam->m_270 = 1;
    pCam->m_274 = 0;
    pCam->m_240 = 1.0f;
    pCam->m_244 = 1.0f / radius;
    __m128 a = RC_Vector(right);
    __m128 b = RC_Vector(up);
    __m128 c = RC_Vector(dir);
    __m128 t = RC_Point(pos);
    pView->row[0] = Unk_Vec4(a);
    pView->row[1] = Unk_Vec4(b);
    pView->row[2] = Unk_Vec4(c);
    pView->row[3] = Unk_Vec4(t);
    RC_AffineInverse(pInvView, a, b, c, t);
    sub_0aa8850(pCam);
    pCam->m_274 = 1;
    return true;
}

// Face bases of sub_0aad460: indices into its axis table for -right, up and forward
// (rodata 0x116bdb0).
static const int32_t s_cubeFaceAxes[6][3] = {
    { 2, 1, 0 },
    { 5, 1, 3 },
    { 3, 5, 1 },
    { 3, 2, 4 },
    { 3, 1, 2 },
    { 0, 1, 5 },
};

// @func 0x00aad460
// 90-degree camera for one cube-map face at *pPos, then updated (caller sub_0a8ecb0).
void sub_0aad460(Unk_RenderCamera* pCam, int32_t face, const Unk_Vec4f* pPos, float nearDist, float farDist)
{
    pCam->m_240 = 1.0f;
    pCam->m_244 = 1.0f;
    pCam->m_248 = nearDist;
    pCam->m_24c = farDist;
    pCam->m_270 = 0;
    pCam->m_274 = 0;
    // Function-local static, built under a guard (0x179e4f0, guard 0x179e550) [V].
    static const Unk_Vec4 s_axes[6] = {
        Unk_Vec4(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(-1.0f, 0.0f, 0.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f)),
        Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f)),
    };
    const int32_t* axes = s_cubeFaceAxes[face];
    UnkR_Store(pCam->m_230, UnkR_Load(*pPos));
    UnkR_Store(pCam->m_200, _mm_sub_ps(_mm_setzero_ps(), s_axes[axes[0]].m));
    UnkR_Store(pCam->m_210, s_axes[axes[1]].m);
    UnkR_Store(pCam->m_220, s_axes[axes[2]].m);
    sub_0aa8850(pCam);
}

// @func 0x00aad5b0
// Default camera: identity basis at the origin, aspect height / width of the display,
// m_244 1.3032253 (1 / tan(37.5 deg), a 75-degree field of view), near 0.1, no far,
// m_270 set.  Called by camera-final.cpp's Init.
void sub_0aad5b0(Unk_RenderCamera* pCam)
{
    UnkR_Store(pCam->m_200, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    UnkR_Store(pCam->m_210, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(pCam->m_220, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    UnkR_Store(pCam->m_230, _mm_setzero_ps());
    pCam->m_240 = (float)g_179f820.field_0c / (float)g_179f820.field_08;
    pCam->m_244 = 1.30322528f;   // 0x3fa6d016
    pCam->m_248 = 0.1f;
    pCam->m_24c = 0.0f;
    pCam->m_270 = 1;
}
