// Reconstruction of TU 1342 (0xb95340..0xb95db7, 10 functions): builders of the viewport
// constant block (Unk_ViewportConsts) from a render camera, and two default constant objects
// (g_1a79ad0, g_1a79d60).
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// between ndlib/render/post/post-geometry.cpp (TU 1340) and
// ndlib/render/shading/parameter-lookup.cpp (TU 1343); db/curated/tu_modules.csv gives
// ndlib/render (neighbour interpolation).  The file name stays tu_1342.cpp
// (src/unsorted/AGENTS.md).
//
// Layouts are by offset [V]; the roles of the matrices (camera +0x000..+0x100, +0x1c0) and of
// the derived projection terms are INFERRED from the arithmetic.  Reciprocals are vrcpps with
// one Newton step [V 0xb95923, 0xb959a0..0xb95a5e] (UnkV_RecipNR).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"        // Unk_ViewportConsts, Unk_RenderCamera, sub_0aa8850, g_1a79ad0, g_1a79d60

// @func 0x00b95340 sym=_ZL11sub_0b95340PcmPKcz
// @func 0x00b95400 sym=_ZL11sub_0b95400PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b95340, sub_0b95400)

static inline __m128 T1342_Load(const uint8_t* p, uint32_t off)
{
    return _mm_loadu_ps((const float*)(p + off));
}

static inline void T1342_Store(uint8_t* p, uint32_t off, __m128 v)
{
    _mm_storeu_ps((float*)(p + off), v);
}

static inline float T1342_F(const uint8_t* p, uint32_t off)
{
    return *(const float*)(p + off);
}

// Store the transpose of the 4x4 matrix at pSrc to pDst + off [V unpcklps / unpcklpd groups].
static inline void T1342_StoreTransposed(uint8_t* pDst, uint32_t off, const uint8_t* pSrc)
{
    __m128 r0 = T1342_Load(pSrc, 0x00);
    __m128 r1 = T1342_Load(pSrc, 0x10);
    __m128 r2 = T1342_Load(pSrc, 0x20);
    __m128 r3 = T1342_Load(pSrc, 0x30);
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
    T1342_Store(pDst, off + 0x00, r0);
    T1342_Store(pDst, off + 0x10, r1);
    T1342_Store(pDst, off + 0x20, r2);
    T1342_Store(pDst, off + 0x30, r3);
}

static inline void T1342_StoreIdentity(uint8_t* pDst, uint32_t off)
{
    T1342_Store(pDst, off + 0x00, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    T1342_Store(pDst, off + 0x10, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    T1342_Store(pDst, off + 0x20, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    T1342_Store(pDst, off + 0x30, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00b95520
// Constructor of a 0x290-byte pass-constants block: +0xd0 the 8 floats
// (0.01, 3.8, 0, 125, 0, 150, 300, 0) [V rodata 0x1183120], +0x100..+0x15f cleared.  Callers
// RenderScreenSpaceSubsurfaceScattering, sub_0a8ecb0, sub_0a95470.
void sub_0b95520(void* pConsts)
{
    uint8_t* p = (uint8_t*)pConsts;
    float* d = (float*)(p + 0xd0);
    d[0] = 0.009999999776482582f;
    d[1] = 3.799999952316284f;
    d[2] = 0.0f;
    d[3] = 125.0f;
    d[4] = 0.0f;
    d[5] = 150.0f;
    d[6] = 300.0f;
    d[7] = 0.0f;
    memset(p + 0x100, 0, 0x60);
}

// @func 0x00b95550
// Depth-range terms into a float pair: r = -1 / (b - a), then (r, 1 - r * a) [V]; the same as
// sub_0b95bf0 without the vector.  No caller.
void sub_0b95550(float* pOut, float a, float b)
{
    const float r = -1.0f / (b - a);
    pOut[0] = r;
    pOut[1] = 1.0f - r * a;
}

// @func 0x00b95580
// Fills the viewport constants from the camera, after updating it with sub_0aa8850 (so the
// camera is written through the const pointer of the shared prototype).  a: optional 4x4
// matrix (identity when NULL); b: optional object whose +0x28 points to a block with a 4x4
// matrix at +0x40 (identity when NULL).  Callers: scene-view.cpp, render-mgr.cpp and the
// shadow passes.
void sub_0b95580(Unk_ViewportConsts* pConsts, const Unk_RenderCamera* pCamera, const void* a, const void* b)
{
    sub_0aa8850((Unk_RenderCamera*)pCamera);
    uint8_t* p = (uint8_t*)pConsts;
    const uint8_t* c = (const uint8_t*)pCamera;

    // +0x40: the camera matrix +0x000 as it is; +0x00: the same matrix transposed.
    T1342_Store(p, 0x40, T1342_Load(c, 0x00));
    T1342_Store(p, 0x50, T1342_Load(c, 0x10));
    T1342_Store(p, 0x60, T1342_Load(c, 0x20));
    T1342_Store(p, 0x70, T1342_Load(c, 0x30));
    T1342_StoreTransposed(p, 0x00, c + 0x00);
    T1342_StoreTransposed(p, 0x80, c + 0x40);
    T1342_StoreTransposed(p, 0xc0, c + 0x80);
    T1342_StoreTransposed(p, 0x100, c + 0xc0);
    if (a)
        T1342_StoreTransposed(p, 0x140, (const uint8_t*)a);
    else
        T1342_StoreIdentity(p, 0x140);
    T1342_StoreTransposed(p, 0x180, c + 0x100);
    // +0x350: a copy of +0xa0 (column 2 of the camera matrix +0x040) [V xmm8 0xb95829].
    T1342_Store(p, 0x350, T1342_Load(p, 0xa0));
    if (b)
        T1342_StoreTransposed(p, 0x1c0, *(const uint8_t* const*)((const uint8_t*)b + 0x28) + 0x40);
    else
        T1342_StoreIdentity(p, 0x1c0);
    T1342_StoreTransposed(p, 0x200, c + 0x1c0);

    // +0x240: the position (camera +0x230, w = 1); with the byte +0x271 set it is moved back
    // along the camera +0x200 axis by (1 / proj[0][0]) * proj[3][0].
    __m128 pos = _mm_blend_ps(T1342_Load(c, 0x230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    if (c[0x271] != 0)
    {
        const float s = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(T1342_F(c, 0x80)))) * T1342_F(c, 0xb0);
        const __m128 axis = _mm_blend_ps(T1342_Load(c, 0x200), _mm_setzero_ps(), 8);
        pos = _mm_sub_ps(pos, _mm_mul_ps(_mm_set1_ps(s), axis));
    }
    T1342_Store(p, 0x240, pos);

    // +0x280..+0x29c: projection terms (camera +0x80 is the projection matrix; pr(r, c) is
    // row r, column c).
    const float p00 = T1342_F(c, 0x80);
    const float p11 = T1342_F(c, 0x94);
    const float p20 = T1342_F(c, 0xa0);
    const float p22 = T1342_F(c, 0xa8);
    const float p30 = T1342_F(c, 0xb0);
    const float p32 = T1342_F(c, 0xb8);
    const float inv00 = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(p00)));
    const float inv32 = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(p32)));
    const float inv11 = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(p11)));
    *(float*)(p + 0x280) = p22;
    *(float*)(p + 0x284) = p32;
    *(float*)(p + 0x288) = (0.0f - p30) * inv32;
    *(float*)(p + 0x28c) = 0.0f - (p20 - p22 * p30 * inv32);
    *(float*)(p + 0x290) = inv00;
    *(float*)(p + 0x294) = inv11;
    *(uint32_t*)(p + 0x298) = 0;
    *(uint32_t*)(p + 0x29c) = 0;

    // +0x2a0..+0x2c0: for column j of the camera matrix +0x000,
    // (m[0][j] / proj[0][0], m[1][j] / proj[1][1], m[2][j], m[3][j]).
    for (uint32_t j = 0; j < 3; ++j)
    {
        float* o = (float*)(p + 0x2a0 + j * 0x10);
        o[0] = T1342_F(c, 0x00 + j * 4) * inv00;
        o[1] = T1342_F(c, 0x10 + j * 4) * inv11;
        o[2] = T1342_F(c, 0x20 + j * 4);
        o[3] = T1342_F(c, 0x30 + j * 4);
    }
    // +0x2d0: camera +0x260.
    T1342_Store(p, 0x2d0, T1342_Load(c, 0x260));
}

// @func 0x00b95b50
// Size terms from (width, height) [V]: +0x250 (1/w, 1/h, -1/w, 1/h); +0x260 / +0x264 the
// size as integers; +0x268 (w + 63) / 64; +0x26c w * h * 8; +0x270 (0, 0, 1/w, 1/h).  The
// conversions are 64-bit truncations stored as 32 bits (vcvttss2si rax), i.e. to uint32_t.
void sub_0b95b50(Unk_ViewportConsts* pConsts, const float* pSize)
{
    uint8_t* p = (uint8_t*)pConsts;
    const float w = pSize[0];
    const float h = pSize[1];
    const float rh = 1.0f / h;
    const float rw = 1.0f / w;
    const uint32_t iw = (uint32_t)w;
    const uint32_t ih = (uint32_t)h;
    float* v = (float*)(p + 0x250);
    v[0] = rw;
    v[1] = rh;
    v[2] = -rw;
    v[3] = rh;
    *(uint32_t*)(p + 0x260) = iw;
    *(uint32_t*)(p + 0x264) = ih;
    *(uint32_t*)(p + 0x268) = (iw + 0x3f) >> 6;
    *(uint32_t*)(p + 0x26c) = (uint32_t)(w * h * 8.0f);
    float* u = (float*)(p + 0x270);
    u[0] = 0.0f;
    u[1] = 0.0f;
    u[2] = rw;
    u[3] = rh;
}

// @func 0x00b95bf0
// +0x360 = (r, 1 - r * a, 0, 0) with r = -1 / (b - a) [V].  Caller BeginFrame.
void sub_0b95bf0(Unk_ViewportConsts* pConsts, float a, float b)
{
    const float r = -1.0f / (b - a);
    float* v = (float*)((uint8_t*)pConsts + 0x360);
    v[0] = r;
    v[1] = 1.0f - r * a;
    v[2] = 0.0f;
    v[3] = 0.0f;
}

// @func 0x00b95c40
// Constructor of a 0x90-byte block: all zero except +0x70 = (1, 1, 0, 0) [V].  No caller.
// Type UNRESOLVED.
void sub_0b95c40(uint8_t* p)
{
    memset(p, 0, 0x70);
    float* v = (float*)(p + 0x70);
    v[0] = 1.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    v[3] = 0.0f;
    memset(p + 0x80, 0, 0x10);
}

// @func 0x00b95c80
// Constructor of a 0x330-byte shader-parameter block (the type of g_1a79d60): cleared, then
// six vectors at +0x2a0..+0x2f0 [V; the sixth comes from the stack].  No caller.
void sub_0b95c80(Unk_NgenMeshBlock330* p, const Unk_Vec16* a, const Unk_Vec16* b, const Unk_Vec16* c,
                 const Unk_Vec16* d, const Unk_Vec16* e, const Unk_Vec16* f)
{
    memset(p, 0, 0x330);
    p->m_2a0[0] = *a;
    p->m_2a0[1] = *b;
    p->m_2a0[2] = *c;
    p->m_2a0[3] = *d;
    p->m_2a0[4] = *e;
    p->m_2a0[5] = *f;
}

// The two default objects [V 0xb95d26, 0xb95d35]; render.h declares them.  Sizes: 0x290
// (the sub_0b95520 block, INFERRED from render.h) and 0x330.
uint8_t g_1a79ad0[0x290] __attribute__((aligned(16)));
Unk_NgenMeshBlock330 g_1a79d60;

// @func 0x00b95d20 sym=_GLOBAL__sub_I_tu_1342.cpp
// Static initialiser (init_array entry 0x1555510): sub_0b95520 inlined on g_1a79ad0, then the
// default 0x330 block g_1a79d60: cleared, +0x2c0 (1, 1, 1, 1), +0x2d0 (1, 0, 0.5, 0.5),
// +0x2e0 (1, 1, 1, 0), +0x2f0 zero [V rodata 0x1183160].
static struct Unk_T1342Init
{
    Unk_T1342Init()
    {
        sub_0b95520(g_1a79ad0);
        uint8_t* q = (uint8_t*)&g_1a79d60;
        memset(q, 0, 0x330);
        const float k[16] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.5f, 0.5f,
                              1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        memcpy(q + 0x2c0, k, sizeof(k));
    }
} s_init1342;
