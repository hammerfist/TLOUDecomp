// shared/src/ndlib/render/render-camera.cpp (TU 1240, 0xaa80c0..0xaae10e, 41 functions; all 41 here).
// Reconstruction by render-11.  Path from the assert strings of SetupCamera (unique-cpp-path-string).
//
// The render camera (Unk_RenderCamera, unk/render.h, 0x290 bytes): basis vectors right / up /
// forward and position at +0x200..+0x230, aspect (+0x240), 1 / tan(fov / 2) or, for an
// orthographic camera (+0x270), 1 / half width (+0x244), near / far (+0x248 / +0x24c), a plane
// offset (+0x254) that every clip plane builder adds to the plane w, and a sub-rectangle
// (+0x278..+0x284, -1 / -1 / 1 / 1 by default) that adds up to four extra clip planes.  The
// update (sub_0aa8850) derives the matrices at +0x000 (camera to world),
// +0x040 (world to camera), +0x080 (projection) and +0x0c0 (world to clip) from them.
//
// Globals: g_179daa0[2] (current cameras, accessors sub_0aa82a0 / sub_0aa82c0), g_179dfc0[2]
// (the previous frame's, sub_0aa82e0; sub_0aa8300 shifts current to previous), g_179e560 (one
// more camera, used by sub_0aac1a0).  Their constructor is the static initialiser 0xaadf70.
//
// sub_0aa8850 (update: matrices, projections with the inlined render-camera.h helpers
// CreatePerspectiveProjectionZoom[InfiniteFar], jitter from g_181a770 / g_179f820) added by
// render-27.  sub_0aab570 (mirrored camera: basis reflected about a plane, off-axis projection
// fitted to four points) added by render-49.
// sub_0aac1a0 (orthographic camera fitted around a light direction: basis from the direction,
// frustum corners of one or two cameras boxed in light space, optional depth smoothing through
// the statics s_179e4e0 / s_179e4e4, projection z column and its inverse returned) added by
// render-48; all lane shuffles were checked against the asm [V 0xaad02f..0xaad1b2].
// All 41 functions of the TU are reconstructed here; nothing is left open.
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
#include "unk/ndlib-util.h"   // sub_09b1f00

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
// Q14: UnkR_Normalize with the swapped-pair sum order (UnkV_Dot3P) that these callers show
// [V 0xaaaf59, 0xaab287, 0xaab444].
static inline __m128 RC_NormalizeP(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3P(v, v)));
}

static inline __m128 RC_Cross(__m128 a, __m128 b)
{
    __m128 as = _mm_permute_ps(a, 9);
    __m128 bs = _mm_permute_ps(b, 9);
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, bs), _mm_mul_ps(as, b));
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
static Unk_RenderCamera g_179daa0[2];   // current cameras [V 0xaa82a9]
static Unk_RenderCamera g_179dfc0[2];   // previous frame's cameras [V 0xaa82e9]
Unk_RenderCamera g_179e560;      // saved source camera of sub_0aac1a0 [V 0xaac1e0]

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Initaadf70
{
    Unk_Initaadf70() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;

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
    auto copyCamera = [](Unk_RenderCamera& dst, const Unk_RenderCamera& src) {
        if (&dst == &src)
            return;
        // The layout represents both alignment gaps as explicit byte
        // arrays, so an implicit assignment would also overwrite them.
        __builtin_memcpy(&dst, &src, 0x258);
        __builtin_memcpy((uint8_t*)&dst + 0x260, (const uint8_t*)&src + 0x260, 0x28);
    };
    copyCamera(g_179dfc0[index], g_179daa0[index]);
    copyCamera(g_179daa0[index], *pCam);
}

// ---------------------------------------------------------------------------------------------
// Update (render-27).
// ---------------------------------------------------------------------------------------------

// Matrices in pad_100 (+0x100..+0x1ff) written by sub_0aa8850 [V 0xaa9617..0xaa97ca]
// (proposal: declare them in Unk_RenderCamera as m_100 / m_140 / m_180 / m_1c0).
static inline Unk_Mat44* RC_Mat(Unk_RenderCamera* pCam, uint32_t offset)
{
    return (Unk_Mat44*)((uint8_t*)pCam + offset);
}

// v * M (row vector times the four rows).
static inline __m128 RC_MulRow(__m128 v, __m128 m0, __m128 m1, __m128 m2, __m128 m3)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m0), _mm_mul_ps(UnkV_Splat1(v), m1));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m2), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m3), r);
}

static inline void RC_MulMat(Unk_Mat44* pOut, const __m128* a, const __m128* b)
{
    for (int i = 0; i < 4; ++i)
        pOut->row[i] = Unk_Vec4(RC_MulRow(a[i], b[0], b[1], b[2], b[3]));
}

// render-camera.h CreatePerspectiveProjectionZoomInfiniteFar (inlined) [N assert function name]:
// m_260 = (x scale, y scale, x offset, y offset).
static inline void RC_PerspectiveInfinite(__m128* m, float zoom, float aspect, float n, __m128 s)
{
    RECON_ASSERT(zoom > 0.0f, "zoom > 0.0f", ".\\ndlib/render/render-camera.h",
                 "CreatePerspectiveProjectionZoomInfiniteFar", 0x19e);
    const float* sv = (const float*)&s;
    m[0] = _mm_setr_ps(-(zoom * sv[0]), 0.0f, 0.0f, 0.0f);
    m[1] = _mm_setr_ps(0.0f, zoom / aspect * sv[1], 0.0f, 0.0f);
    m[2] = _mm_setr_ps(-sv[2], sv[3], 1.0f, 1.0f);
    m[3] = _mm_setr_ps(0.0f, 0.0f, -n, 0.0f);
}

// render-camera.h CreatePerspectiveProjectionZoom (inlined) [N assert function name].
static inline void RC_Perspective(__m128* m, float zoom, float aspect, float n, float f, __m128 s)
{
    RECON_ASSERT(f > n && zoom > 0.0f, "f > n && zoom > 0.0f", ".\\ndlib/render/render-camera.h",
                 "CreatePerspectiveProjectionZoom", 0x18b);
    const float* sv = (const float*)&s;
    const float depth = f - n;
    m[0] = _mm_setr_ps(-(zoom * sv[0]), 0.0f, 0.0f, 0.0f);
    m[1] = _mm_setr_ps(0.0f, zoom / aspect * sv[1], 0.0f, 0.0f);
    m[2] = _mm_setr_ps(-sv[2], sv[3], f / depth, 1.0f);
    m[3] = _mm_setr_ps(0.0f, 0.0f, -(f * n) / depth, 0.0f);
}

// @func 0x00aa8850
// Update (render-camera.cpp): unless the camera is frozen (m_274), derive from the basis and
// position (+0x200..+0x230) and the projection parameters:
//   m_000 camera to world, m_040 world to camera (affine inverse),
//   m_080 projection (orthographic, perspective or, without far distance, infinite perspective;
//         jittered when m_271 is set), m_0c0 = m_040 * m_080,
//   +0x100 = m_040 * the infinite-far projection, +0x140 that projection,
//   +0x180 camera to world relative to the frame's render camera position (sub_09b1f00() +0xd8,
//         a camera, position +0x230), +0x1c0 = inverse of +0x180 * m_080.
// The jitter (TAA sub-pixel offset [I]) comes from g_181a770 +0x6ac / +0x6b0 and the display
// values of g_179f820 (+0x58 refresh-like scale over 30, +0x04 flips it); m_272 negates it.
void sub_0aa8850(Unk_RenderCamera* pCam)
{
    if (pCam->m_274)
        return;
    __m128 origin = _mm_setzero_ps();
    if (sub_09b1f00() != NULL && *(void**)(sub_09b1f00() + 0xd8) != NULL)
        origin = UnkR_Load((*(Unk_RenderCamera**)(sub_09b1f00() + 0xd8))->m_230);
    const __m128 w1 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 a = RC_Vector(UnkR_Load(pCam->m_200));
    const __m128 b = RC_Vector(UnkR_Load(pCam->m_210));
    const __m128 c = RC_Vector(UnkR_Load(pCam->m_220));
    const __m128 t = _mm_blend_ps(w1, UnkR_Load(pCam->m_230), 7);
    origin = _mm_blend_ps(origin, w1, 8);
    pCam->m_000.row[0] = Unk_Vec4(a);
    pCam->m_000.row[1] = Unk_Vec4(b);
    pCam->m_000.row[2] = Unk_Vec4(c);
    pCam->m_000.row[3] = Unk_Vec4(t);
    const __m128 rel = _mm_blend_ps(_mm_sub_ps(t, origin), w1, 8);
    Unk_Mat44* pRelToWorld = RC_Mat(pCam, 0x180);
    pRelToWorld->row[0] = Unk_Vec4(a);
    pRelToWorld->row[1] = Unk_Vec4(b);
    pRelToWorld->row[2] = Unk_Vec4(c);
    pRelToWorld->row[3] = Unk_Vec4(rel);
    RC_AffineInverse(&pCam->m_040, a, b, c, t);
    Unk_Mat44 relInv;
    RC_AffineInverse(&relInv, a, b, c, rel);

    __m128 proj[4];
    __m128 inf[4];
    if (pCam->m_270) {
        const float zoom = pCam->m_244;
        const float n = pCam->m_248;
        const float f = pCam->m_24c;
        const float y = zoom / pCam->m_240;
        float scale;
        float bias;
        if (f > n) {
            scale = 1.0f / (f - n);
            bias = 0.5f - (f * scale + n * scale) * 0.5f;
        } else {
            scale = 1.0f;
            bias = 0.0f;
        }
        proj[0] = _mm_setr_ps(-zoom, 0.0f, 0.0f, 0.0f);
        proj[1] = _mm_setr_ps(0.0f, y, 0.0f, 0.0f);
        proj[2] = _mm_setr_ps(0.0f, 0.0f, scale, 0.0f);
        proj[3] = _mm_setr_ps(0.0f, 0.0f, bias, 1.0f);
        for (int i = 0; i < 4; ++i)
            inf[i] = proj[i];
    } else {
        RC_PerspectiveInfinite(inf, pCam->m_244, pCam->m_240, pCam->m_248, UnkR_Load(pCam->m_260));
        if (pCam->m_24c > 0.0f)
            RC_Perspective(proj, pCam->m_244, pCam->m_240, pCam->m_248, pCam->m_24c, UnkR_Load(pCam->m_260));
        else
            for (int i = 0; i < 4; ++i)
                proj[i] = inf[i];
        if (pCam->m_271) {
            const float* pDisplay = (const float*)((const uint8_t*)&g_179f820 + 0x58);   // [V 0xaa9118]
            const float scale = *pDisplay == 0.0f ? 0.76f : *pDisplay / 30.0f * 0.76f;
            const float sign = ((const uint8_t*)&g_179f820)[4] ? -1.0f : 1.0f;            // [V 0xaa913f]
            const float jx = *(const float*)(g_181a770 + 0x6ac) * 0.065f / scale;
            const float jy = *(const float*)(g_181a770 + 0x6b0) * jx / pCam->m_244;
            float dx = jx * sign;
            float dz = jy * sign;
            if (pCam->m_272) {
                dx = -dx;
                dz = -dz;
            }
            // proj = T * proj * U: T adds dz * row 0 to row 3, U adds w * dx to x.
            const __m128 pre[4] = {
                _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_setr_ps(dz, 0.0f, 0.0f, 1.0f),
            };
            const __m128 post[4] = {
                _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_setr_ps(dx, 0.0f, 0.0f, 1.0f),
            };
            __m128 q[4];
            for (int i = 0; i < 4; ++i)
                q[i] = RC_MulRow(pre[i], proj[0], proj[1], proj[2], proj[3]);
            for (int i = 0; i < 4; ++i)
                proj[i] = RC_MulRow(q[i], post[0], post[1], post[2], post[3]);
            for (int i = 0; i < 4; ++i)
                q[i] = RC_MulRow(pre[i], inf[0], inf[1], inf[2], inf[3]);
            for (int i = 0; i < 4; ++i)
                inf[i] = RC_MulRow(q[i], post[0], post[1], post[2], post[3]);
        }
    }
    for (int i = 0; i < 4; ++i)
        pCam->m_080.row[i] = Unk_Vec4(proj[i]);

    __m128 view[4];
    for (int i = 0; i < 4; ++i)
        view[i] = pCam->m_040.row[i].m;
    RC_MulMat(&pCam->m_0c0, view, proj);
    RC_MulMat(RC_Mat(pCam, 0x100), view, inf);
    Unk_Mat44* pInf = RC_Mat(pCam, 0x140);
    for (int i = 0; i < 4; ++i)
        pInf->row[i] = Unk_Vec4(inf[i]);
    __m128 relView[4];
    for (int i = 0; i < 4; ++i)
        relView[i] = relInv.row[i].m;
    __m128 stored[4];
    for (int i = 0; i < 4; ++i)
        stored[i] = pCam->m_080.row[i].m;
    RC_MulMat(RC_Mat(pCam, 0x1c0), relView, stored);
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
    // Q14: swapped-pair sum order
    __m128 w = _mm_add_ps(_mm_set1_ps(dist), UnkV_Dot3P(pos, dir));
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
    // Q14: swapped-pair sum order
    __m128 w = _mm_add_ps(_mm_set1_ps(dist), UnkV_Dot3P(pos, dir));
    RC_ApplyPlaneOffset(pCam, pPlane, _mm_blend_ps(back, w, 8));
    return true;
}

// @func 0x00aa9900
// Near plane at dist (the camera's near distance when 0).
void sub_0aa9900(const Unk_RenderCamera* pCam, Unk_Vec4f* pPlane, float dist)
{
    // Q14: Load position before direction to preserve the operand order of the dot product.
    __m128 pos = UnkR_Load(pCam->m_230);
    __m128 dir = UnkR_Load(pCam->m_220);
    if (dist == 0.0f)
        dist = pCam->m_248;
    // Q14: swapped-pair sum order
    __m128 w = _mm_sub_ps(_mm_set1_ps(-dist), UnkV_Dot3P(pos, dir));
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
    // Q14: swapped-pair sum order
    __m128 w = _mm_sub_ps(_mm_set1_ps(-dist), UnkV_Dot3P(pos, dir));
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
    Unk_Vec4f planes[6];   // INFERRED: six slots (frame size); only five are filled and tested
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
    Unk_Vec4f planes[6];   // INFERRED: six slots (frame size); only five are filled and tested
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
    Unk_Vec4f planes[6];   // INFERRED: six slots (frame size); only five are filled and tested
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
    Unk_Vec4f planes[6];   // INFERRED: six slots (frame size); only five are filled and tested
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
    __m128 d = RC_NormalizeP(_mm_sub_ps(UnkR_Load(*pPoint), UnkR_Load(pCam->m_230)));
    float c = _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, UnkR_Load(pCam->m_220))));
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
    __m128 dir = RC_NormalizeP(UnkR_Load(*pDir));
    UnkR_Store(pCam->m_220, dir);
    __m128 up;
    // |dir.y| with the sign mask built in a register (mov eax,0x7fffffff; vmovd) [V 0xaab242].
    const __m128 absMask = _mm_castsi128_ps(_mm_cvtsi32_si128(0x7fffffff));
    if (_mm_cvtss_f32(_mm_and_ps(_mm_movehdup_ps(dir), absMask)) > 0.99f)
        up = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    else
        up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 right = RC_Cross(up, dir);
    UnkR_Store(pCam->m_210, RC_NormalizeP(RC_Cross(dir, right)));
    UnkR_Store(pCam->m_200, RC_NormalizeP(right));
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
    __m128 dir = RC_NormalizeP(UnkR_Load(*pDir));
    UnkR_Store(pCam->m_220, dir);
    __m128 right = RC_Cross(UnkR_Load(*pUp), dir);
    UnkR_Store(pCam->m_210, RC_NormalizeP(RC_Cross(dir, right)));
    UnkR_Store(pCam->m_200, RC_NormalizeP(right));
    pCam->m_270 = flag;
}

// ---------------------------------------------------------------------------------------------
// Mirrored camera (render-49).
// ---------------------------------------------------------------------------------------------

// p - plane * 2 dot(plane, p): reflection about a plane (dot over four lanes for a point, three for a
// vector) [V 0xaab59f, 0xaab5db].
static inline __m128 RC_ReflectPoint(__m128 plane, __m128 p)
{
    __m128 d = UnkV_Dot4(plane, p);
    return _mm_sub_ps(p, _mm_mul_ps(plane, _mm_add_ps(d, d)));
}
static inline __m128 RC_ReflectVector(__m128 plane, __m128 v)
{
    __m128 d = UnkV_Dot3(plane, v);
    return _mm_sub_ps(v, _mm_mul_ps(plane, _mm_add_ps(d, d)));
}

// @func 0x00aab570
// Sets pCam up as the mirror image of a camera (position, direction, right, up) about pPlane: near
// 0.2, far farDist, m_244 zoom, aspect 1, perspective.  Without fit the camera is left for the
// update (m_274 cleared).  With fit it is frozen (m_274 set) and its matrices are built here:
//   m_000 / m_040 as sub_0aa8850 does, m_080 the perspective (infinite when farDist <= 0) projection
//   whose z terms are scaled by 0.998046875 (infinite: 0.998046458) when m_275 is set,
//   m_0c0 = m_040 * m_080; then the four points pCorners are projected, their x / y bounds
//   (clamped to [-1, 1], x negated) become the sub-rectangle m_278..m_284 and the projection is
//   replaced by the off-axis one fitted to that rectangle (rows 0..2; row 3 kept), m_0c0 is
//   recomputed, +0x100 = m_040 * the infinite projection, +0x140 that projection, and
//   +0x1c0 = (identity rows, the frame's render camera position) * m_0c0.  The caller passes
//   fit = (mode | 4) == 0xc (0xa8ee13).
void sub_0aab570(Unk_RenderCamera* pCam, const Unk_Vec4f* pPos, const Unk_Vec4f* pDir, const Unk_Vec4f* pRight,
                 const Unk_Vec4f* pUp, const Unk_Vec4f* pPlane, float farDist, float zoom, bool fit,
                 const Unk_Vec4f* pCorners)
{
    const __m128 w1 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 plane = UnkR_Load(*pPlane);
    UnkR_Store(pCam->m_230, RC_ReflectPoint(plane, _mm_blend_ps(UnkR_Load(*pPos), w1, 8)));
    UnkR_Store(pCam->m_220, RC_ReflectVector(plane, RC_Vector(UnkR_Load(*pDir))));
    UnkR_Store(pCam->m_200, RC_ReflectVector(plane, RC_Vector(UnkR_Load(*pRight))));
    UnkR_Store(pCam->m_210, RC_ReflectVector(plane, RC_Vector(UnkR_Load(*pUp))));
    pCam->m_248 = 0.2f;
    pCam->m_24c = farDist;
    pCam->m_244 = zoom;
    pCam->m_240 = 1.0f;
    pCam->m_270 = 0;
    if (!fit) {
        pCam->m_274 = 0;
        return;
    }
    pCam->m_274 = 1;

    // Camera to world and its inverse.
    const __m128 a = RC_Vector(UnkR_Load(pCam->m_200));
    const __m128 b = RC_Vector(UnkR_Load(pCam->m_210));
    const __m128 c = RC_Vector(UnkR_Load(pCam->m_220));
    const __m128 t = _mm_blend_ps(UnkR_Load(pCam->m_230), w1, 8);
    pCam->m_000.row[0] = Unk_Vec4(a);
    pCam->m_000.row[1] = Unk_Vec4(b);
    pCam->m_000.row[2] = Unk_Vec4(c);
    pCam->m_000.row[3] = Unk_Vec4(t);
    RC_AffineInverse(&pCam->m_040, a, b, c, t);

    // Projections (render-camera.h helpers, inlined; here with the m_275 z scale).
    const float kInf = pCam->m_275 ? 0.998046458f : 1.0f;
    RECON_ASSERT(zoom > 0.0f, "zoom > 0.0f", ".\\ndlib/render/render-camera.h",
                 "CreatePerspectiveProjectionZoomInfiniteFar", 0x19e);
    __m128 s = UnkR_Load(pCam->m_260);
    const float* sv = (const float*)&s;
    __m128 inf[4];
    inf[0] = _mm_setr_ps(-(sv[0] * zoom), 0.0f, 0.0f, 0.0f);
    inf[1] = _mm_setr_ps(0.0f, sv[1] * zoom, 0.0f, 0.0f);   // zoom / aspect with aspect 1.0
    inf[2] = _mm_setr_ps(-sv[2], sv[3], kInf, 1.0f);
    inf[3] = _mm_setr_ps(0.0f, 0.0f, kInf * -0.2f, 0.0f);   // -near * k
    __m128 proj[4];
    if (pCam->m_24c > 0.0f) {
        const float n = pCam->m_248;
        const float aspect = pCam->m_240;
        const float z = pCam->m_244;
        const float f = pCam->m_24c;
        const float k = pCam->m_275 ? 0.998046875f : 1.0f;
        RECON_ASSERT(f > n && z > 0.0f, "f > n && zoom > 0.0f", ".\\ndlib/render/render-camera.h",
                     "CreatePerspectiveProjectionZoom", 0x18b);
        s = UnkR_Load(pCam->m_260);
        const float depth = f - n;
        proj[0] = _mm_setr_ps(-(z * sv[0]), 0.0f, 0.0f, 0.0f);
        proj[1] = _mm_setr_ps(0.0f, z / aspect * sv[1], 0.0f, 0.0f);
        proj[2] = _mm_setr_ps(-sv[2], sv[3], f / depth * k, 1.0f);
        proj[3] = _mm_setr_ps(0.0f, 0.0f, -(f * n) / depth * k, 0.0f);
    } else {
        for (int i = 0; i < 4; ++i)
            proj[i] = inf[i];
    }
    for (int i = 0; i < 4; ++i)
        pCam->m_080.row[i] = Unk_Vec4(proj[i]);

    __m128 view[4];
    for (int i = 0; i < 4; ++i)
        view[i] = pCam->m_040.row[i].m;
    RC_MulMat(&pCam->m_0c0, view, proj);

    // Screen bounds of the four points (x / y over |w|).
    float minX = 1.0f, maxX = -1.0f, minY = 1.0f, maxY = -1.0f;
    for (int i = 0; i < 4; ++i) {
        __m128 p = UnkR_Load(pCorners[i]);
        __m128 h = RC_ToClip(pCam, UnkV_Splat0(p), UnkV_Splat1(p), UnkV_Splat2(p));
        __m128 rw = UnkV_RecipNR(UnkV_Splat0(UnkV_Abs(_mm_permute_ps(h, 0xe7))));
        const float x = _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat0(h), rw));
        const float y = _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat1(h), rw));
        minX = minX < x ? minX : x;
        maxX = maxX > x ? maxX : x;
        minY = minY < y ? minY : y;
        maxY = maxY > y ? maxY : y;
    }
    pCam->m_278 = -1.0f > -maxX ? -1.0f : -maxX;
    pCam->m_280 = 1.0f < -minX ? 1.0f : -minX;
    pCam->m_27c = -1.0f > minY ? -1.0f : minY;
    pCam->m_284 = 1.0f < maxY ? 1.0f : maxY;

    // Off-axis projection fitted to the rectangle.
    const float top = pCam->m_284 / pCam->m_244;
    const float bottom = pCam->m_27c / pCam->m_244;
    const float right = pCam->m_280 / pCam->m_244;
    const float left = pCam->m_278 / pCam->m_244;
    const float sx = 2.0f / (left - right);
    const float sy = 2.0f / (top - bottom);
    const float ox = (right + left) / (right - left);
    const float oy = (top + bottom) / (bottom - top);
    const float* p0 = (const float*)&proj[0];
    const float* p1 = (const float*)&proj[1];
    const float* p2 = (const float*)&proj[2];
    proj[0] = _mm_setr_ps(sx, p0[1], p0[2], p0[3]);
    proj[1] = _mm_setr_ps(p1[0], sy, p1[2], p1[3]);
    proj[2] = _mm_setr_ps(ox, oy, p2[2], p2[3]);
    for (int i = 0; i < 3; ++i)
        pCam->m_080.row[i] = Unk_Vec4(proj[i]);
    RC_MulMat(&pCam->m_0c0, view, proj);
    RC_MulMat(RC_Mat(pCam, 0x100), view, inf);
    Unk_Mat44* pInf = RC_Mat(pCam, 0x140);
    for (int i = 0; i < 4; ++i)
        pInf->row[i] = Unk_Vec4(inf[i]);

    // +0x1c0: the clip matrix translated by the frame's render camera position.
    __m128 origin = w1;
    if (sub_09b1f00() != NULL && *(void**)(sub_09b1f00() + 0xd8) != NULL)
        origin = _mm_blend_ps(UnkR_Load((*(Unk_RenderCamera**)(sub_09b1f00() + 0xd8))->m_230), w1, 8);
    const __m128 rows[4] = {
        _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
        _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), origin,
    };
    __m128 clip[4];
    for (int i = 0; i < 4; ++i)
        clip[i] = pCam->m_0c0.row[i].m;
    RC_MulMat(RC_Mat(pCam, 0x1c0), rows, clip);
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

// ---------------------------------------------------------------------------------------------
// Orthographic camera fitted around a light direction (render-48).
// ---------------------------------------------------------------------------------------------

// p.x r0 + p.y r1, then + p.z r2, then + r3 [V 0xaac912..0xaac955].
static inline __m128 RC_XformPoint(__m128 p, const Unk_Mat44* pM)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(pM->row[0].m, UnkV_Splat0(p)), _mm_mul_ps(pM->row[1].m, UnkV_Splat1(p)));
    t = _mm_add_ps(_mm_mul_ps(pM->row[2].m, UnkV_Splat2(p)), t);
    return _mm_add_ps(pM->row[3].m, t);
}

// Row v times the matrix: ((x m0 + y m1) + z m2) + w m3 [V 0xaace89..0xaacec0, 0xaad060..0xaad0a9].
static inline __m128 RC_RowTimes(__m128 v, __m128 m0, __m128 m1, __m128 m2, __m128 m3)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m0), _mm_mul_ps(UnkV_Splat1(v), m1));
    t = _mm_add_ps(t, _mm_mul_ps(UnkV_Splat2(v), m2));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m3), t);
}

// v / |v| with the Newton-refined reciprocal square root [V 0xaac4cd..0xaac513].
static inline __m128 RC_NormalizeNR(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// Smoothed light-space depth range (centre z, half depth without the 2.0 pad) kept across calls
// by sub_0aac1a0 when asked to; zero-initialised .bss between g_179dfc0 and g_179e560
// [V 0xaacd81, 0xaace0f].  File scope or function-local: UNRESOLVED.
static float s_179e4e0;
static float s_179e4e4;

// @func 0x00aac1a0
// Orthographic camera looking along *pDir that encloses the frustum of pSrcCam (and of pCam2 when
// given) between nearDist and farDist.  Callers 0xb9b630 / 0xc0f680 (not reconstructed; the same
// pair calls shadow-frustum.cpp's sub_0b99860, which takes this function's outputs) [V].
//   - g_1526120[0x6b] set: pSrcCam is replaced by the saved g_179e560, else pSrcCam is saved there
//     (INFERRED: a debug "freeze camera" flag).
//   - near = nearDist, or 0.01 when 0; far = farDist unless it is not beyond near (then near + 0.1);
//     both are stored in pOut.
//   - With pCam2 the up / direction axes of the two cameras are averaged.  *pPrevUp (optional)
//     takes the up axis, or the direction axis when !useUp or when up is within ~2.6 degrees of
//     *pDir, whenever it moved by more than acos(0.996) [V 0xaac56c..0xaac5f3].
//   - Basis: direction *pDir; up = the x axis (or *pPrevUp when given and g_181a770 +0x3a4 is set)
//     made orthogonal to it; right = up x dir.  pLight gets the basis as rows (light to world),
//     pInvLight its inverse.
//   - The 8 corners (world space, copied to pCorners when given) are taken to light space; their
//     box gives the centre and the half extents (times `scale`).  With smoothZ the depth range is
//     kept from the previous call while it still covers the new one (ratio in (0.8, 1.2)), else
//     re-fitted with 1.2 x the half depth; the half depth gets 2.0 of padding either way.
//   - Returns false (pOut partly written) when a half extent is below 0.001.  Otherwise pOut
//     becomes an orthographic camera (m_270 = 1, m_240 = 1, basis m_200..m_220, position the box
//     centre) whose m_0c0 = view x projection, with x mirrored, x / y scaled by 1 / max(half x,
//     half y) and z mapped by the column *pDepthCol = (0, 0, sz, oz); *pDepthInv = (1 / sz, -oz / sz,
//     0, 0) undoes it and *pHalfDepth = the half depth.  Returns true.
// Roles of the outputs [I]; the computation is as in the image [V].  Parameter order within the
// float arguments and between them and the integer ones is not visible in the ABI (UNRESOLVED);
// the integer order is: rdi, rsi, rdx, ecx, r8, r9, then stack +0x10..+0x40.
bool sub_0aac1a0(Unk_RenderCamera* pOut, const Unk_Vec4f* pDir, const Unk_RenderCamera* pSrcCam,
                 bool smoothZ, float* pHalfDepth, Unk_Mat44* pLight, float nearDist, float farDist,
                 float scale, Unk_Mat44* pInvLight, Unk_Vec4f* pDepthCol, Unk_Vec4f* pDepthInv,
                 Unk_Vec4f* pCorners, const Unk_RenderCamera* pCam2, Unk_Vec4f* pPrevUp, bool useUp)
{
    if (g_1526120[0x6b])
        pSrcCam = &g_179e560;
    else
        g_179e560 = *pSrcCam;

    const float nearD = (nearDist == 0.0f) ? 0.01f : nearDist;
    const float farD = !(farDist <= nearD) ? farDist : nearD + 0.1f;
    pOut->m_248 = nearD;
    pOut->m_24c = farD;

    Unk_Vec4f up = pSrcCam->m_210;
    Unk_Vec4f fwd = pSrcCam->m_220;
    if (pCam2) {
        UnkR_Store(up, RC_NormalizeNR(_mm_add_ps(UnkR_Load(up), UnkR_Load(pCam2->m_210))));
        UnkR_Store(fwd, RC_NormalizeNR(_mm_add_ps(UnkR_Load(fwd), UnkR_Load(pCam2->m_220))));
    }
    __m128 dir = UnkR_Load(*pDir);
    const Unk_Vec4f* pRef = useUp ? &up : &fwd;
    if (fabsf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(UnkR_Load(up), dir)))) > 0.999f)
        pRef = &fwd;
    if (pPrevUp) {
        const __m128 zero = _mm_setzero_ps();
        const __m128 ref = UnkR_Load(*pRef);
        const __m128 d = UnkV_HSum3(_mm_mul_ps(_mm_blend_ps(ref, zero, 8), _mm_blend_ps(zero, UnkR_Load(*pPrevUp), 7)));
        if (0.996f > _mm_cvtss_f32(d)) {
            UnkR_Store(*pPrevUp, ref);
            dir = UnkR_Load(*pDir);
        }
    }

    // Basis around the direction.
    __m128 hint = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    UnkR_Store(pOut->m_220, dir);
    if (pPrevUp && *(const int32_t*)(g_181a770 + 0x3a4) != 0)
        hint = UnkR_Load(*pPrevUp);
    const __m128 upAxis = RC_NormalizeNR(_mm_sub_ps(hint, _mm_mul_ps(dir, UnkV_Dot3(hint, dir))));
    UnkR_Store(pOut->m_210, upAxis);
    const __m128 right = RC_NormalizeNR(RC_Cross(upAxis, dir));
    UnkR_Store(pOut->m_200, right);
    const __m128 zero = _mm_setzero_ps();
    const __m128 r3 = _mm_blend_ps(right, zero, 8);
    const __m128 u3 = _mm_blend_ps(upAxis, zero, 8);
    const __m128 f3 = _mm_blend_ps(dir, zero, 8);
    pLight->row[0] = Unk_Vec4(r3);
    pLight->row[1] = Unk_Vec4(u3);
    pLight->row[2] = Unk_Vec4(f3);
    pLight->row[3] = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    RC_AffineInverse(pInvLight, r3, u3, f3, zero);

    // Light-space box of the frustum corners.
    Unk_Vec4f corners[8];
    sub_0addb40(corners, pSrcCam, nearD, farD);
    if (pCorners) {
        for (uint32_t i = 0; i < 8; ++i)
            pCorners[i] = corners[i];
    }
    for (uint32_t i = 0; i < 8; ++i)
        UnkR_Store(corners[i], RC_XformPoint(UnkR_Load(corners[i]), pInvLight));
    __m128 mn = _mm_min_ps(UnkR_Load(corners[0]), UnkR_Load(corners[1]));
    __m128 mx = _mm_max_ps(UnkR_Load(corners[0]), UnkR_Load(corners[1]));
    for (uint32_t i = 2; i < 8; ++i) {
        mn = _mm_min_ps(mn, UnkR_Load(corners[i]));
        mx = _mm_max_ps(mx, UnkR_Load(corners[i]));
    }
    if (pCam2) {
        Unk_Vec4f other[8];
        sub_0addb40(other, pCam2, nearD, farD);
        for (uint32_t i = 0; i < 8; ++i)
            UnkR_Store(other[i], RC_XformPoint(UnkR_Load(other[i]), pInvLight));
        __m128 mx2 = _mm_max_ps(UnkR_Load(other[0]), UnkR_Load(other[1]));
        __m128 mn2 = _mm_min_ps(UnkR_Load(other[0]), UnkR_Load(other[1]));
        for (uint32_t i = 2; i < 8; ++i) {
            mx2 = _mm_max_ps(mx2, UnkR_Load(other[i]));
            mn2 = _mm_min_ps(mn2, UnkR_Load(other[i]));
        }
        mx = _mm_max_ps(mx, mx2);
        mn = _mm_min_ps(mn, mn2);
    }
    const __m128 half = _mm_set1_ps(0.5f);
    __m128 center = _mm_mul_ps(_mm_add_ps(mx, mn), half);
    __m128 ext = _mm_mul_ps(_mm_set1_ps(scale), _mm_mul_ps(_mm_sub_ps(mx, mn), half));

    if (smoothZ) {
        float c[4], e[4];
        _mm_storeu_ps(c, center);
        _mm_storeu_ps(e, ext);
        const float cz = c[2];
        const float hz = e[2];
        const float keptZ = s_179e4e0;
        const float keptH = s_179e4e4;
        bool keep = false;
        if (cz - hz > keptZ - keptH) {
            const float ratio = hz / ((0.0f < keptH) ? keptH : 1.0f);
            keep = 1.2f > ratio && keptZ + keptH > cz + hz && ratio > 0.8f;
        }
        float newHz;
        if (keep) {
            c[2] = keptZ;
            newHz = keptH + 2.0f;
        } else {
            const float h = hz * 1.2f;
            s_179e4e0 = cz;
            newHz = h + 2.0f;
            s_179e4e4 = h;
        }
        e[2] = newHz;
        center = _mm_loadu_ps(c);
        ext = _mm_loadu_ps(e);
    }

    float e[4];
    _mm_storeu_ps(e, ext);
    const float hx = e[0], hy = e[1], hz = e[2];
    if (0.001f > hz || 0.001f > hx || 0.001f > hy)
        return false;

    pOut->m_270 = 1;
    pOut->m_240 = 1.0f;
    const __m128 pos = RC_RowTimes(_mm_blend_ps(center, zero, 8), pLight->row[0].m, pLight->row[1].m,
                                   pLight->row[2].m, pLight->row[3].m);
    const __m128 posW = _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    UnkR_Store(pOut->m_230, pos);
    Unk_Mat44 view;
    RC_AffineInverse(&view, _mm_blend_ps(zero, UnkR_Load(pOut->m_200), 7),
                     _mm_blend_ps(zero, UnkR_Load(pOut->m_210), 7),
                     _mm_blend_ps(zero, UnkR_Load(pOut->m_220), 7), posW);

    // Orthographic projection (x mirrored).
    const float sxy = 1.0f / ((hy > hx) ? hy : hx);
    float sz = 1.0f;
    float oz = 0.0f;
    if (hz > -hz) {
        sz = 1.0f / (hz + hz);
        oz = 0.5f - (hz * sz + sz * -hz) * 0.5f;
    }
    const __m128 p0 = _mm_setr_ps(-sxy, 0.0f, 0.0f, 0.0f);
    const __m128 p1 = _mm_setr_ps(0.0f, sxy, 0.0f, 0.0f);
    const __m128 p2 = _mm_setr_ps(0.0f, 0.0f, sz, 0.0f);
    const __m128 p3 = _mm_setr_ps(0.0f, 0.0f, oz, 1.0f);
    for (uint32_t i = 0; i < 4; ++i)
        pOut->m_0c0.row[i] = Unk_Vec4(RC_RowTimes(view.row[i].m, p0, p1, p2, p3));
    UnkR_Store(*pDepthCol, _mm_setr_ps(0.0f, 0.0f, sz, oz));
    const __m128 rz = UnkV_RecipNR(_mm_set1_ps(sz));
    const float invSz = _mm_cvtss_f32(rz);
    UnkR_Store(*pDepthInv, _mm_setr_ps(invSz, _mm_cvtss_f32(_mm_mul_ps(_mm_sub_ps(zero, _mm_set1_ps(oz)), rz)), 0.0f, 0.0f));
    *pHalfDepth = hz;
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
    // Q14: Fetch the projection before either output is written.
    const auto projection = pCam->m_080;
    *pX = ((sx + sx) / (float)g_179f820.field_08 + -1.0f)
        * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(projection.row[0].m[0])));
    *pY = -(((sy + sy) / (float)g_179f820.field_0c + -1.0f)
            * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(projection.row[1].m[1]))));
}

// @func 0x00aadee0
// sub_0aade40 for the 1280 x 720 virtual screen.  No caller found.
void sub_0aadee0(const Unk_RenderCamera* pCam, float* pX, float* pY, float sx, float sy)
{
    // Q14: Fetch the projection before either output is written.
    const auto projection = pCam->m_080;
    *pX = ((sx + sx) / 1280.0f + -1.0f) * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(projection.row[0].m[0])));
    *pY = -(((sy + sy) / 720.0f + -1.0f) * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(projection.row[1].m[1]))));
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
