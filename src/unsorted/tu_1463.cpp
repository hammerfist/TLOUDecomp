// Reconstruction of TU 1463 (0xc539e0..0xc57a76, 15 functions): CPU particle vertex generation
// helpers and their per-emitter setup.
// Reconstruction by render-54 (10 functions) and render-59 (the five generators): 15 of 15.
//
// Path UNRESOLVED.  The TU has no path string (no strings at all outside the helper pair).  It
// sits between TU 1462 (no path) and ndlib/render/particle/particle-node-state.cpp (TU 1464);
// db/curated/tu_modules.csv gives ndlib/render/particle (neighbour interpolation).  The file name
// stays tu_1463.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]: sub_0c53dd0 copies values of one emitter-like object (file-local
// overlay Unk_T1463Emitter below) into about 40 file globals (0x1aa2580..0x1aa2d48): two points
// relative to the vector at +0xfc, two direction vectors and their cross product, scale and
// bias pairs, a grid-snapped position and a 97-entry curve table.  The five large functions
// (0xc54200, 0xc54ea0, 0xc55930, 0xc563e0, 0xc56f90, 2.7-3 KB each, reached only through tables)
// call it first, evaluate the curve (sub_0c53ce0, cubic Bezier), pack vertices (sub_0c63ac0 and
// sub_0c63970 of TU 1470, sub_0c53bf0 / sub_0c53c30 here) and account the output with
// sub_0c54da0.  Roles of all fields and globals are INFERRED from the arithmetic.
//
// The five generators (render-59) are one body in four forms (Tu1463_Emit below): for each
// particle record (0x40 bytes) and each of g_1aa2c70 segments they draw a time from a
// Park-Miller style generator (multiplier g_153d888, modulus g_153d88c), evaluate the curve at
// two times, jitter both points by m_108, fade by the distance from g_1aa2b90, bend and limit
// the segment, and write a quad of four packed vertices (sub_0c53c30, inlined).  Two template
// switches are visible in the code [V]: kWorld (0xc54200, 0xc563e0) passes the points through
// the three matrices at +0x1a0, +0x1e0 and +0x120 and limits their distance to g_1aa2c9c;
// kDrift (0xc55930, 0xc563e0, 0xc56f90) adds m_250 * g_1aa2be0 to the second point and loads
// the record pointer before the output pointer.  0xc55930 and 0xc56f90 are identical apart
// from their constant-pool copies (separate instantiations; what tells them apart is
// UNRESOLVED).  The template itself is INFERRED from the four code shapes.
//
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"   // Unk_Vec4f, UnkR_*, sub_0c0ee20, TU 1470 helpers (render-54)
#include "unk/ndphys.h"   // g_1a999a0

// @func 0x00c539e0 sym=_ZL11sub_0c539e0PcmPKcz
// @func 0x00c53aa0 sym=_ZL11sub_0c53aa0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c539e0, sub_0c53aa0)

// File-local overlay (no other TU is known to touch these offsets): the object passed to
// sub_0c53dd0 and sub_0c54da0.  Only the offsets read or written here are declared.
struct Unk_T1463Emitter
{
    uint8_t   pad_000[0x18];
    uint32_t  m_18;          // +0x018 particle record count (render-59)
    uint8_t   pad_01c[0x8c - 0x1c];
    float     m_8c;          // +0x08c
    uint8_t   pad_090[4];
    float     m_94;          // +0x094
    float     m_98;          // +0x098
    float     m_9c;          // +0x09c scale of m_4d4 (g_1aa2c50)
    float     m_a0;          // +0x0a0 scale of the cross product (g_1aa2c60)
    uint8_t   pad_0a4[8];
    float     m_ac;          // +0x0ac
    float     m_b0;          // +0x0b0 grid cell of the snapped position
    float     m_b4;          // +0x0b4
    float     m_b8;          // +0x0b8 time scale of the generators (render-59)
    uint8_t   pad_0bc[0x24];
    uint32_t  m_e0;          // +0x0e0
    float     m_e4;          // +0x0e4
    float     m_e8;          // +0x0e8
    float     m_ec;          // +0x0ec segment length factor (render-59)
    int32_t   m_f0;          // +0x0f0 flag: when 0, m_f4 is used
    float     m_f4;          // +0x0f4
    uint8_t   pad_0f8[4];
    float     m_fc[3];       // +0x0fc origin subtracted from m_4b0 / m_4bc
    float     m_108;         // +0x108 jitter amount (render-59)
    uint8_t   pad_10c[0x14];
    Unk_Vec4f m_120[4];      // +0x120 matrix rows (kWorld, third transform) (render-59)
    uint8_t   pad_160[0x40];
    Unk_Vec4f m_1a0[4];      // +0x1a0 matrix rows (kWorld, second point) (render-59)
    Unk_Vec4f m_1e0[4];      // +0x1e0 matrix rows (kWorld, first point) (render-59)
    uint8_t   pad_220[0x28];
    float     m_248;         // +0x248 bend range start (render-59)
    float     m_24c;         // +0x24c bend range end (render-59)
    float     m_250;         // +0x250 drift factor of g_1aa2be0 (kDrift) (render-59)
    uint8_t   pad_254[0x4b0 - 0x254];
    float     m_4b0[3];      // +0x4b0
    float     m_4bc[3];      // +0x4bc
    float     m_4c8[3];      // +0x4c8
    float     m_4d4[3];      // +0x4d4
    uint8_t   pad_4e0[0xc];
    uint32_t  m_4ec;         // +0x4ec
    Unk_Vec4f m_4f0[97];     // +0x4f0 curve control points (0x610 bytes) [V 0xc541e0]
    uint8_t   pad_b00[0x48];
    void*     m_b48;         // +0xb48 output vertex buffer when m_b70 == 0 (render-59)
    void*     m_b50;         // +0xb50 output vertex buffer when m_b70 != 0
    uint32_t  m_b58;         // +0xb58 output buffer size in bytes
    uint8_t   pad_b5c[0x14];
    int32_t   m_b70;         // +0xb70 buffer selector
    uint8_t   pad_b74[0x1c];
    void*     m_b90;         // +0xb90 particle records when m_bb8 == 0
    void*     m_b98;         // +0xb98 particle records when m_bb8 != 0
    uint8_t   pad_ba0[0x18];
    int32_t   m_bb8;         // +0xbb8 record selector
    uint8_t   pad_bbc[0xca0 - 0xbbc];
    uint32_t  m_ca0;         // +0xca0 counter (sub_0c54da0)
    uint8_t   pad_ca4[4];
    uint32_t  m_ca8;         // +0xca8 counter, 4 per unit of m_ca0
};

// Packed vertex returned in rax by sub_0c53c30 [V 0xc53c9d].
struct Unk_T1463PackedVert
{
    uint16_t m_xyz[3];   // +0x0 halves (sub_0c63ac0)
    uint8_t  m_6;        // +0x6 sub_0c63970(a)
    uint8_t  m_7;        // +0x7 sign bit and 7-bit magnitude (as sub_0c53bf0)
};

// File globals written by sub_0c53dd0 (.bss).  Accessed with lea + store, i.e. external linkage.
// The globals marked (render-59) are written by the generators only.
Unk_Vec4f g_1aa2580[97];   // curve control points, copied from the emitter +0x4f0
Unk_Vec4f g_1aa2b90;       // m_4b0 - m_fc, w 1
Unk_Vec4f g_1aa2ba0;       // m_4d4, w 0
Unk_Vec4f g_1aa2bb0;       // m_4c8, w 0
Unk_Vec4f g_1aa2bc0;       // m_4bc - m_fc, w 1
float     g_1aa2bd0[3];    // xyz of g_1aa2b90
Unk_Vec4f g_1aa2be0;       // g_1aa2bc0 - g_1aa2b90
Unk_Vec4f g_1aa2bf0;       // same as g_1aa2b90
Unk_Vec4f g_1aa2c00;       // xyz of g_1aa2b90; lane 3 holds y (vpermilps 0x64) [V 0xc53e73]
Unk_Vec4f g_1aa2c10;       // quad corner 0 relative to g_1aa2bf0 (render-59)
Unk_Vec4f g_1aa2c20;       // quad corner 1
Unk_Vec4f g_1aa2c30;       // quad corner 2
Unk_Vec4f g_1aa2c40;       // quad corner 3
Unk_Vec4f g_1aa2c50;       // m_4d4 * m_9c
Unk_Vec4f g_1aa2c60;       // cross(m_4d4, m_4c8) * m_a0
uint32_t  g_1aa2c70;       // m_4ec
uint32_t  g_1aa2c74;       // (uint32_t)m_ac
float     g_1aa2c94;       // scale and bias of sub_0c53cb0(m_e8, 0.75 * m_e8)
float     g_1aa2c98;
float     g_1aa2c9c;       // m_e4
float     g_1aa2ca0;       // m_e4 * 4 / 5
float     g_1aa2ca4;       // (float)m_e0
float     g_1aa2ca8;       // 1 / m_ac
float     g_1aa2cac;       // m_b0
Unk_Vec4f g_1aa2cb0;       // snapped position, w 1
float     g_1aa2cc0;       // its x, y, z
float     g_1aa2cc4;
float     g_1aa2cc8;
Unk_Vec4f g_1aa2cd0;       // record +0x10: curve offset of the first point (render-59)
Unk_Vec4f g_1aa2ce0;       // record +0x20: curve offset of the second point
float     g_1aa2cf0[3];    // record +0x00 xyz (only written)
uint32_t  g_1aa2d00;       // (uint32_t)m_b0
// The two dynamically initialised globals (static initialiser 0xc57a40 stores d60 first).
static float     g_1aa2d60 = (float)g_118f330;          // segment count as float
float     g_1aa2d04 = (float)(g_153d88c - 1);    // also rewritten by sub_0c53dd0
float     g_1aa2d08;       // m_8c * m_98
float     g_1aa2d0c;       // (m_8c - m_94) * m_98
float     g_1aa2d10;       // m_b0 * m_b4
Unk_Vec4f g_1aa2d20;       // max(m_9c, m_a0) in x, y, z; w 0
uint64_t  g_1aa2d30;       // cleared (8-byte store)
uint8_t   g_1aa2d38;       // cleared per record, never read here (render-59)
uint8_t   g_1aa2d39;
float     g_1aa2d3c;
float     g_1aa2d40;
float     g_1aa2d44;
float     g_1aa2d48;
float     g_1aa2d4c;       // texture coordinate of corners 0 and 3 (render-59)
float     g_1aa2d50;       // texture coordinate of corners 1 and 2

// @func 0x00c53bc0
// Half to float: exponent 0 (zero and denormals) gives a signed zero; no infinity / NaN case.
float sub_0c53bc0(uint16_t h)
{
    // Q14: Test the half exponent separately from the sign and rebased magnitude.
    const uint32_t exponent = h & 0x7c00;
    uint32_t magnitude = (((uint32_t)h << 13) & 0x0fffe000u) + 0x38000000u;
    const uint32_t sign = ((uint32_t)h << 16) & 0x80000000u;
    uint32_t bits = sign | (exponent ? magnitude : 0);
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

// @func 0x00c53bf0
// 0x80 when sign > 0, or-ed with v * 127 truncated to 7 bits (0x7f above 127).
uint8_t sub_0c53bf0(float sign, float v)
{
    const float    s = v * 127.0f;
    const uint32_t q = s > 127.0f ? 0x7f : ((uint32_t)s & 0x7f);
    return (uint8_t)(sign > 0.0f ? (q | 0x80) : q);
}

// @func 0x00c53c30
Unk_T1463PackedVert sub_0c53c30(const Unk_Vec4f* pPos, float a, float sign, float v)
{
    Unk_T1463PackedVert out;
    sub_0c63ac0(pPos, out.m_xyz);
    out.m_6 = sub_0c63970(a);
    const float    s = v * 127.0f;
    const uint32_t q = s > 127.0f ? 0x7f : ((uint32_t)s & 0x7f);
    out.m_7 = (uint8_t)(sign > 0.0f ? (q | 0x80) : q);
    return out;
}

// @func 0x00c53cb0
void sub_0c53cb0(float* pScale, float* pBias, float a, float b)
{
    const float scale = 1.0f / (b - a);
    *pScale = scale;
    *pBias  = -(scale * a);
}

// @func 0x00c53ce0
// Cubic Bezier through the curve table: segment (uint32_t)t % g_118f330 uses entries 3n..3n+3,
// the parameter is the fractional part of t.  For n = 32 (g_118f330 = 0x21) entries 96..99 are
// read: the last three lie past the 97-entry table, in g_1aa2b90.. (original behaviour).
Unk_Vec4 sub_0c53ce0(float t)
{
    const uint32_t n  = (uint32_t)t % g_118f330;
    const __m128   p0 = UnkR_Load(g_1aa2580[n * 3 + 0]);
    const __m128   p1 = UnkR_Load(g_1aa2580[n * 3 + 1]);
    const __m128   p2 = UnkR_Load(g_1aa2580[n * 3 + 2]);
    const __m128   p3 = UnkR_Load(g_1aa2580[n * 3 + 3]);
    const float    f  = sub_0c0ee20(t);
    const float    s  = 1.0f - f;
    const float    ff = f * f;
    const float    ss = s * s;
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(s * ss), p0), _mm_mul_ps(_mm_set1_ps(f * 3.0f * ss), p1));
    r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(s * (ff * 3.0f)), p2), r);
    r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(f * ff), p3), r);
    return Unk_Vec4(r);
}

// @func 0x00c53dd0
void sub_0c53dd0(Unk_T1463Emitter* p)
{
    const __m128 origin = _mm_setr_ps(p->m_fc[0], p->m_fc[1], p->m_fc[2], 0.0f);
    const __m128 a  = _mm_sub_ps(_mm_setr_ps(p->m_4b0[0], p->m_4b0[1], p->m_4b0[2], 1.0f), origin);
    const __m128 b  = _mm_sub_ps(_mm_setr_ps(p->m_4bc[0], p->m_4bc[1], p->m_4bc[2], 1.0f), origin);
    UnkR_Store(g_1aa2bf0, a);
    UnkR_Store(g_1aa2b90, a);
    UnkR_Store(g_1aa2c00, _mm_permute_ps(a, 0x64));
    UnkR_Store(g_1aa2bc0, b);

    const __m128 d = _mm_setr_ps(p->m_4d4[0], p->m_4d4[1], p->m_4d4[2], 0.0f);
    UnkR_Store(g_1aa2ba0, d);
    const __m128 e = _mm_setr_ps(p->m_4c8[0], p->m_4c8[1], p->m_4c8[2], 0.0f);
    g_1aa2bd0[0] = _mm_cvtss_f32(a);
    g_1aa2bd0[1] = _mm_cvtss_f32(_mm_permute_ps(a, 0x55));
    g_1aa2bd0[2] = _mm_cvtss_f32(_mm_permute_ps(a, 0xaa));
    UnkR_Store(g_1aa2be0, _mm_sub_ps(b, a));
    UnkR_Store(g_1aa2bb0, e);
    UnkR_Store(g_1aa2c50, _mm_mul_ps(d, _mm_set1_ps(p->m_9c)));
    UnkR_Store(g_1aa2c60, _mm_mul_ps(_mm_set1_ps(p->m_a0), UnkR_Cross(d, e)));

    g_1aa2c70 = p->m_4ec;
    g_1aa2c74 = (uint32_t)p->m_ac;
    g_1aa2c9c = p->m_e4;
    g_1aa2ca0 = p->m_e4 * 4.0f / 5.0f;
    sub_0c53cb0(&g_1aa2c94, &g_1aa2c98, p->m_e8, p->m_e8 * 0.75f);   // inlined in the image
    g_1aa2cac = p->m_b0;
    g_1aa2d00 = (uint32_t)p->m_b0;
    g_1aa2ca4 = (float)p->m_e0;
    // INFERRED: one reset of a generator state (16807, 0x7ffffffe); the compiler folded
    // (float)(g_153d88c - 1) to 2^31 (0x4f000000) [V 0xc5405c].  The static initialiser
    // computes the same expression.
    g_153d888 = 0x41a7;
    g_153d88c = 0x7ffffffe;
    g_1aa2d04 = (float)(g_153d88c - 1);
    g_1aa2ca8 = 1.0f / p->m_ac;
    g_1aa2d08 = p->m_8c * p->m_98;
    g_1aa2d0c = (p->m_8c - p->m_94) * p->m_98;
    g_1aa2d10 = p->m_b0 * p->m_b4;
    g_1aa2d40 = 1.0f;
    g_1aa2d44 = 1.0f;
    g_1aa2d48 = 1.0f;
    g_1aa2d3c = 1.0f;
    UnkR_Store(g_1aa2d20, _mm_max_ps(_mm_setr_ps(p->m_9c, p->m_9c, p->m_9c, 0.0f),
                                     _mm_setr_ps(p->m_a0, p->m_a0, p->m_a0, 0.0f)));
    // Both were set to 1 just above; the stores are repeated (original behaviour).
    if (p->m_f0 != 0) {
        g_1aa2d3c = 1.0f;
        g_1aa2d48 = 1.0f;
    } else {
        g_1aa2d3c = p->m_f4;
        g_1aa2d48 = p->m_f4;
    }

    // Position snapped down to the grid of m_b0.
    const float cell = p->m_b0;
    g_1aa2d30 = 0;
    const float x = __builtin_floorf(g_1aa2bd0[0] / cell) * cell;
    const float y = __builtin_floorf(g_1aa2bd0[1] / cell) * cell;
    const float z = __builtin_floorf(g_1aa2bd0[2] / cell) * cell;
    UnkR_Store(g_1aa2cb0, _mm_setr_ps(x, y, z, 1.0f));
    g_1aa2cc0 = x;
    g_1aa2cc4 = y;
    g_1aa2cc8 = z;

    for (uint32_t i = 0; i < 97; i++)
        g_1aa2580[i] = p->m_4f0[i];
}

// Four-float value with a user-provided (non-constexpr) constructor: sub_0c54da0's function
// statics are initialised at run time under guards [V 0xc54dd8].  INFERRED type.
struct Unk_T1463Vec4
{
    float m[4];
    Unk_T1463Vec4(float x, float y, float z, float w) { m[0] = x; m[1] = y; m[2] = z; m[3] = w; }
};

// @func 0x00c54da0
// Adds n to the emitter's counters.  UNRESOLVED: the second argument (rsi) is never read.  When
// the byte g_1a999a0 +0x1e2 is set, four function statics are initialised and never used
// (presumably debug drawing compiled out; their use is UNRESOLVED).
void sub_0c54da0(Unk_T1463Emitter* p, uint64_t unused, uint32_t n)
{
    (void)unused;
    p->m_ca0 += n;
    p->m_ca8 += n * 4;
    if (g_1a999a0[0x1e2] != 0) {
        static Unk_T1463Vec4 s_a(0.0f, 0.0f, 0.0f, 0.0f);    // 0x1aa2d70, guard 0x1aa2d80
        static Unk_T1463Vec4 s_b(0.0f, 0.05f, 0.0f, 0.05f);  // 0x1aa2d90, guard 0x1aa2da0
        static Unk_T1463Vec4 s_c(0.0f, 0.0f, 0.0f, 0.0f);    // 0x1aa2db0, guard 0x1aa2dc0
        static Unk_T1463Vec4 s_d(0.0f, 0.05f, 0.0f, 0.05f);  // 0x1aa2dd0, guard 0x1aa2de0
        (void)s_a;
        (void)s_b;
        (void)s_c;
        (void)s_d;
    }
}

// ---------------------------------------------------------------------------
// The five vertex generators (render-59).
// ---------------------------------------------------------------------------

// Particle record read by the generators, 0x40 bytes [V stride: shl 6, 0xc542fe].  File-local.
struct Unk_T1463Particle
{
    Unk_Vec4f m_00;      // +0x00 xyz copied to g_1aa2cf0
    Unk_Vec4f m_10;      // +0x10 copied to g_1aa2cd0
    Unk_Vec4f m_20;      // +0x20 copied to g_1aa2ce0
    uint32_t  m_30;      // +0x30 seed base
    uint32_t  m_34;      // +0x34 texture-coordinate base (modulo g_1aa2c74)
    uint8_t   pad_38[8];
};

// v.x * m[0] + v.y * m[1], then v.z * m[2] + that, then + m[3] [V 0xc54787..0xc547bf].
static inline __m128 Tu1463_Xform(const Unk_Vec4f* m, __m128 v)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), UnkR_Load(m[0])),
                          _mm_mul_ps(UnkV_Splat1(v), UnkR_Load(m[1])));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), UnkR_Load(m[2])), r);
    return _mm_add_ps(r, UnkR_Load(m[3]));
}

// Length of d (masked to 0 below FLT_MIN) in lane 0 and d / |d| with w = 0 [V 0xc54828..0xc5487e].
static inline __m128 Tu1463_Dir(__m128 d, __m128* pLen)
{
    const __m128 n = UnkV_Dot3(d, d);
    const __m128 r = UnkV_RsqrtNR(n);
    *pLen = _mm_and_ps(_mm_mul_ps(n, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n));
    return _mm_blend_ps(_mm_mul_ps(d, r), _mm_setzero_ps(), 8);
}

// d / |d| with w = 0, no zero-length guard.
static inline __m128 Tu1463_Normalize(__m128 d)
{
    return _mm_blend_ps(_mm_mul_ps(d, UnkV_RsqrtNR(UnkV_Dot3(d, d))), _mm_setzero_ps(), 8);
}

// The generator body.  INFERRED: one template with the two switches described in the file
// header; kInstance only tells apart the two identical instantiations 0xc55930 / 0xc56f90.
// always_inline keeps one copy of the body in each marked function, as in the image.
template <bool kWorld, bool kDrift, int kInstance>
static inline __attribute__((always_inline)) void Tu1463_Emit(Unk_T1463Emitter* p)
{
    sub_0c53dd0(p);
    Unk_T1463PackedVert*     pOut;
    const Unk_T1463Particle* pRecs;
    if (kDrift) {
        pRecs = (const Unk_T1463Particle*)(p->m_bb8 != 0 ? p->m_b98 : p->m_b90);
        pOut  = (Unk_T1463PackedVert*)(p->m_b70 != 0 ? p->m_b50 : p->m_b48);
    } else {
        pOut  = (Unk_T1463PackedVert*)(p->m_b70 != 0 ? p->m_b50 : p->m_b48);
        pRecs = (const Unk_T1463Particle*)(p->m_bb8 != 0 ? p->m_b98 : p->m_b90);
    }
    const uint32_t maxVerts = ((p->m_b58 >> 3) + 3) & ~3u;   // 8-byte vertices, whole quads
    const __m128   one  = _mm_set1_ps(1.0f);
    const __m128   zero = _mm_setzero_ps();

    uint32_t written = 0;
    uint32_t quads   = 0;
    for (uint32_t i = 0; i < p->m_18; i++) {
        const Unk_T1463Particle* rec = &pRecs[i];
        g_1aa2cd0 = rec->m_10;
        g_1aa2ce0 = rec->m_20;
        g_1aa2cf0[0] = rec->m_00.m[0];
        g_1aa2cf0[1] = rec->m_00.m[1];
        g_1aa2cf0[2] = rec->m_00.m[2];
        const uint32_t seedBase = rec->m_30;
        const uint32_t uvBase   = rec->m_34;
        g_1aa2d38 = 0;
        g_1aa2d39 = 0;
        if (written + g_1aa2c70 * 4 >= maxVerts)
            break;

        uint32_t j;
        for (j = 0; j < g_1aa2c70; j++) {
            // Time along the curve: a generator value from the record seed and the segment.
            const uint32_t uv   = (uvBase + j) % g_1aa2c74;
            const uint32_t k    = (uint32_t)(((float)j + 1.0f) * 133.0f);
            const uint32_t seed = ((k + seedBase) * g_153d888) % g_153d88c;
            const float    t    = 27.3729f * p->m_b8 * g_1aa2d60 * ((float)seed / g_1aa2d04);

            // First point: curve at t + g_1aa2d08, scaled, offset; then a jitter of three more
            // generator steps (each value / g_1aa2d04 - 0.5) times m_108.
            __m128 posA = _mm_add_ps(_mm_mul_ps(sub_0c53ce0(t + g_1aa2d08).m, _mm_set1_ps(g_1aa2d10)),
                                     UnkR_Load(g_1aa2cd0));
            const uint32_t a  = g_153d888;
            const uint32_t m  = g_153d88c;
            const uint32_t r1 = (seed * a) % m;
            const uint32_t r2 = (r1 * a) % m;
            const uint32_t r3 = (r2 * a) % m;
            const float    d  = g_1aa2d04;
            const __m128 jitter = _mm_mul_ps(_mm_set1_ps(p->m_108),
                                             _mm_setr_ps((float)r1 / d - 0.5f, (float)r2 / d - 0.5f,
                                                         (float)r3 / d - 0.5f, 0.0f));
            posA = _mm_add_ps(posA, jitter);

            // Second point: curve at t + g_1aa2d0c.
            __m128 posB = _mm_add_ps(_mm_mul_ps(sub_0c53ce0(t + g_1aa2d0c).m, _mm_set1_ps(g_1aa2d10)),
                                     UnkR_Load(g_1aa2ce0));
            posB = _mm_add_ps(posB, jitter);
            if (kDrift)
                posB = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(p->m_250), UnkR_Load(g_1aa2be0)), posB);

            // Fade by the distance of the first point from g_1aa2b90.
            const __m128 da = _mm_sub_ps(posA, UnkR_Load(g_1aa2b90));
            const float  dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(da, da)));
            const __m128 f01 = _mm_max_ps(_mm_min_ps(_mm_set1_ps(dist * g_1aa2c94 + g_1aa2c98), one), zero);
            const float  fade = _mm_cvtss_f32(f01) * g_1aa2ca4;

            __m128 e;
            if (kWorld) {
                // Both points through their matrices; the second at most g_1aa2c9c from the
                // first; the result through the matrix at +0x120.
                const __m128 wB = Tu1463_Xform(p->m_1a0, posB);
                const __m128 wA = Tu1463_Xform(p->m_1e0, posA);
                __m128 len;
                const __m128 dir = Tu1463_Dir(_mm_sub_ps(wB, wA), &len);
                len = UnkV_Splat0(_mm_min_ss(len, _mm_load_ss(&g_1aa2c9c)));
                const __m128 q = Tu1463_Xform(p->m_120, _mm_add_ps(wA, _mm_mul_ps(dir, len)));
                e = _mm_sub_ps(q, posA);
            } else {
                e = _mm_sub_ps(posB, posA);
            }

            // Segment end: at least m_a0 long, times m_ec.
            __m128 len;
            const __m128 dir = Tu1463_Dir(e, &len);
            len = _mm_mul_ss(_mm_max_ss(len, _mm_load_ss(&p->m_a0)), _mm_load_ss(&p->m_ec));
            const __m128 p2 = _mm_add_ps(posA, _mm_mul_ps(dir, UnkV_Splat0(len)));
            const __m128 dir2 = Tu1463_Normalize(_mm_sub_ps(p2, posA));

            // Bend towards posA + g_1aa2c60 by the fade and by how far |dir2 . g_1aa2bb0| lies in
            // m_248..m_24c.
            const __m128 axis = UnkR_Load(g_1aa2bb0);
            const __m128 base = _mm_add_ps(posA, UnkR_Load(g_1aa2c60));
            const float  adot = _mm_cvtss_f32(UnkV_Abs(UnkV_HSum3(_mm_mul_ps(axis, dir2))));
            const float  ratio = (adot - p->m_248) / (p->m_24c - p->m_248);
            const __m128 vfade = _mm_set1_ps(fade);
            const __m128 p3 = _mm_add_ps(base, _mm_mul_ps(vfade, _mm_sub_ps(p2, base)));
            const __m128 kb = UnkV_Splat0(_mm_max_ps(_mm_min_ps(_mm_set1_ps(ratio), one), zero));
            const __m128 p4 = _mm_add_ps(p3, _mm_mul_ps(kb, _mm_sub_ps(base, p3)));

            // Width: normalised (p4 - posA) x g_1aa2bb0 times m_9c, faded from g_1aa2c50.
            const __m128 side = Tu1463_Normalize(UnkR_Cross(_mm_sub_ps(p4, posA), axis));
            const __m128 w0 = UnkR_Load(g_1aa2c50);
            const __m128 off = _mm_add_ps(w0, _mm_mul_ps(vfade, _mm_sub_ps(_mm_mul_ps(_mm_set1_ps(p->m_9c), side), w0)));

            const __m128 origin = UnkR_Load(g_1aa2bf0);
            UnkR_Store(g_1aa2c10, _mm_sub_ps(posA, origin));
            UnkR_Store(g_1aa2c40, _mm_sub_ps(p4, origin));
            UnkR_Store(g_1aa2c20, _mm_sub_ps(_mm_add_ps(posA, off), origin));
            UnkR_Store(g_1aa2c30, _mm_sub_ps(_mm_add_ps(p4, off), origin));
            g_1aa2d4c = (float)uv * g_1aa2ca8;
            g_1aa2d50 = g_1aa2ca8 + g_1aa2d4c;
            const float alpha = p->m_f0 != 0 ? 1.0f - fade : p->m_f4;
            g_1aa2d44 = alpha;
            g_1aa2d40 = alpha;

            // INFERRED: the sign arguments are constants folded by inlining (bit 7 set for
            // corners 0 and 1, clear for 2 and 3 [V 0xc54bca, 0xc54c8e]); their values are
            // UNRESOLVED (any positive / non-positive value gives the same code).
            pOut[0] = sub_0c53c30(&g_1aa2c10, g_1aa2d4c, 1.0f, g_1aa2d3c);
            pOut[1] = sub_0c53c30(&g_1aa2c20, g_1aa2d50, 1.0f, g_1aa2d48);
            pOut[2] = sub_0c53c30(&g_1aa2c30, g_1aa2d50, -1.0f, g_1aa2d44);
            pOut[3] = sub_0c53c30(&g_1aa2c40, g_1aa2d4c, -1.0f, g_1aa2d40);
            pOut += 4;
            written += 4;
        }
        quads += j;
    }
    // UNRESOLVED: rsi is not set for this call (sub_0c54da0 never reads it); 0 here.
    if (written != 0)
        sub_0c54da0(p, 0, quads);
}

// @func 0x00c54200
// kWorld form.  No direct callers (reached through a table).
void sub_0c54200(Unk_T1463Emitter* p)
{
    Tu1463_Emit<true, false, 0>(p);
}

// @func 0x00c54ea0
// Plain form.  No direct callers.
void sub_0c54ea0(Unk_T1463Emitter* p)
{
    Tu1463_Emit<false, false, 0>(p);
}

// @func 0x00c55930
// kDrift form.  No direct callers.
void sub_0c55930(Unk_T1463Emitter* p)
{
    Tu1463_Emit<false, true, 0>(p);
}

// @func 0x00c563e0
// kWorld + kDrift form.  No direct callers.
void sub_0c563e0(Unk_T1463Emitter* p)
{
    Tu1463_Emit<true, true, 0>(p);
}

// @func 0x00c56f90
// kDrift form, identical code to sub_0c55930 (own constant pool).  No direct callers.
void sub_0c56f90(Unk_T1463Emitter* p)
{
    Tu1463_Emit<false, true, 1>(p);
}

// @func 0x00c57a40 sym=_GLOBAL__sub_I_tu_1463.cpp
// Static initialiser (.init_array slot 0x1555660): g_1aa2d60 = (float)g_118f330, then
// g_1aa2d04 = (float)(g_153d88c - 1) (definitions above).
