// Reconstruction of TU 1448 (0xc3f520..0xc3fef5, 7 functions): 3-D gradient noise for the
// particle engine (permutation and gradient tables, the noise function, a fractal sum and a
// vector variant).
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string.  It sits between TU 1447 (the BakeFields job,
// no path) and ndlib/render/particle/ngen/particle-preupdate.cpp (TU 1449);
// db/curated/tu_modules.csv gives ndlib/render/particle/ngen (neighbour interpolation).  The
// file name stays tu_1448.cpp (src/unsorted/AGENTS.md).
//
// The tables live in the particle engine (particle-engine.cpp passes its +0x80 and +0x880
// blocks): 512 ints (a random permutation of 0..511) and 512 unit vectors (0x10 bytes each,
// w = 0).  The noise reads the permutation as P[k] = perm[256 + k % 256] (signed C remainder,
// so negative coordinates index below 256) [V 0xc3f9b5..0xc3f9ee].  The corner weight is
// w(t) = 2|t|^3 - 3t^2 + 1 [V rodata 0x119320c / 0x1193210].  The random numbers come from the
// LCG x * 0x19660d + 0x3c6ef35f, whose state g_1aa06f0 persists.  Roles INFERRED from the
// arithmetic; all names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"

// @func 0x00c3f520 sym=_ZL11sub_0c3f520PcmPKcz
// @func 0x00c3f5e0 sym=_ZL11sub_0c3f5e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3f520, sub_0c3f5e0)

static bool     g_1aa04d0;          // tables built [V and al, 1]
static uint8_t  g_1aa04e0[0x200];   // permutation values already used
static int32_t* g_1aa06e0;          // permutation (512 ints)
static float*   g_1aa06e8;          // gradients (512 x 4 floats)
static uint32_t g_1aa06f0;          // LCG state

static inline uint32_t T1448_Next(uint32_t x)
{
    return x * 0x19660du + 0x3c6ef35fu;
}

// A random number in [-1, 1): u * 2^-32, doubled and offset in double precision [V 0xc3f840..].
static inline float T1448_Signed(uint32_t u)
{
    const double d = (double)((float)u * 2.3283064365386963e-10f);
    return (float)(d + d + -1.0);
}

// @func 0x00c3f700
// Builds the tables once: a permutation of 0..511 (values drawn until unused), then 512 random
// unit vectors (rejecting lengths above 1 and zero).  Caller sub_0b83150 (particle engine).
void sub_0c3f700(void* p80, void* p880)
{
    if (g_1aa04d0)
        return;
    int32_t* perm = (int32_t*)p80;
    float* grads = (float*)p880;
    uint32_t seed = g_1aa06f0;
    g_1aa04d0 = true;
    memset(g_1aa04e0, 0, sizeof(g_1aa04e0));
    for (int i = 0; i < 0x200; ++i)
    {
        seed = T1448_Next(seed);
        const uint32_t v = seed & 0x1ff;
        perm[i] = (int32_t)v;
        if (g_1aa04e0[v] != 0)
            --i;
        else
            g_1aa04e0[v] = 1;
    }
    g_1aa06f0 = seed;
    for (int i = 0; i < 0x200; ++i)
    {
        const uint32_t a = T1448_Next(seed);
        const uint32_t b = T1448_Next(a);
        seed = T1448_Next(b);
        const float x = T1448_Signed(a);
        const float y = T1448_Signed(b);
        const float z = T1448_Signed(seed);
        const float len2 = x * x + y * y + z * z;
        if (len2 > 1.0f || len2 == 0.0f)
        {
            --i;
            continue;
        }
        const float r = _mm_cvtss_f32(UnkV_RsqrtNR(_mm_set1_ps(len2)));
        float* g = grads + i * 4;
        g[0] = x * r;
        g[1] = y * r;
        g[2] = z * r;
        g[3] = 0.0f;
    }
    g_1aa06f0 = seed;
}

// @func 0x00c3f950
// Remembers the two tables for the noise functions.  Caller sub_0b83150.
void sub_0c3f950(void* p80, void* p880)
{
    g_1aa06e0 = (int32_t*)p80;
    g_1aa06e8 = (float*)p880;
}

static inline float T1448_Weight(float t)
{
    const float a = __builtin_fabsf(t);
    return a * (a * ((a + a) + -3.0f)) + 1.0f;
}

static inline int32_t T1448_Perm(const int32_t* perm, int32_t k)
{
    return perm[0x100 + k % 0x100];
}

// @func 0x00c3f960
// Gradient noise at (x, y, z): the sum over the 8 lattice corners of
// w(dx) w(dy) w(dz) dot(gradient, (dx, dy, dz)), gradient index P[P[P[z] + y] + x].  The
// corners go x + 1 then x, y + 1 then y, and z + 1 before z in each pair [V].
float sub_0c3f960(float x, float y, float z)
{
    const int32_t* perm = g_1aa06e0;
    const float* grads = g_1aa06e8;
    const int32_t ix = (int32_t)__builtin_floorf(x);
    const int32_t iy = (int32_t)__builtin_floorf(y);
    const int32_t iz = (int32_t)__builtin_floorf(z);

    const float fz1 = z - (float)(iz + 1);
    const int32_t pz1 = T1448_Perm(perm, iz + 1) + iy;
    const float wz1 = T1448_Weight(fz1);
    const float fz0 = z - (float)iz;
    const int32_t pz0 = T1448_Perm(perm, iz) + iy;
    const float wz0 = T1448_Weight(fz0);

    float sum = 0.0f;
    for (int32_t i = 1; i >= 0; --i)
    {
        const int32_t cx = ix + i;
        const float fx = x - (float)cx;
        const float wx = T1448_Weight(fx);
        for (int32_t j = 1; j >= 0; --j)
        {
            const float fy = y - (float)(iy + j);
            const float wxy = T1448_Weight(fy) * wx;
            const float* g1 = grads + T1448_Perm(perm, T1448_Perm(perm, pz1 + j) + cx) * 4;
            const float* g0 = grads + T1448_Perm(perm, T1448_Perm(perm, pz0 + j) + cx) * 4;
            sum = sum + (wxy * wz1) * (fz1 * g1[2] + (fx * g1[0] + fy * g1[1]));
            sum = sum + (wxy * wz0) * (fz0 * g0[2] + (fx * g0[0] + fy * g0[1]));
        }
    }
    return sum;
}

// @func 0x00c3fc00
// Fractal sum of `octaves` noise layers: amplitude 1, halved per layer, coordinates doubled
// per layer [V rodata 0x1193214 / 0x1193218].  No caller.
float sub_0c3fc00(int32_t octaves, float x, float y, float z)
{
    float sum = 0.0f;
    if (octaves == 0)
        return sum;
    float amp = 1.0f;
    do
    {
        const float v = sub_0c3f960(x, y, z);
        sum = sum + amp * v;
        amp = amp * 0.5f;
        x = x + x;
        z = z + z;
        y = y + y;
    } while (--octaves != 0);
    return sum;
}

// Three 4-lane vectors (x, y, z of four points), returned through sret [V mov rax, rdi].
struct Unk_T1448Vec3x4
{
    __m128 m_x;
    __m128 m_y;
    __m128 m_z;
};

// @func 0x00c3fca0
// Vector fractal noise for four points (lanes of x, y, z): for each point, `octaves` layers of
// (noise(p), noise(p + (0, 0, 51.73)), noise(p + (0, 0, 119.68))) [V rodata 0x1193220 /
// 0x1193224] with amplitude 1 halved per layer; returned transposed (x, y, z of the four
// results).  The per-point accumulator's w lane receives the second noise again
// [V vinsertps 0x30 0xc3fe23]; it is not returned.  Caller sub_0c5af60.
Unk_T1448Vec3x4 sub_0c3fca0(int32_t octaves, __m128 px, __m128 py, __m128 pz)
{
    float xs[4], ys[4], zs[4];
    _mm_storeu_ps(xs, px);
    _mm_storeu_ps(ys, py);
    _mm_storeu_ps(zs, pz);
    __m128 acc[4];
    if (octaves <= 0)
    {
        acc[0] = acc[1] = acc[2] = acc[3] = _mm_setzero_ps();
    }
    else
    {
        for (int k = 0; k < 4; ++k)
        {
            float amp = 1.0f;
            float x = xs[k];
            float y = ys[k];
            float z = zs[k];
            __m128 a = _mm_setzero_ps();
            for (int32_t n = octaves; n > 0; --n)
            {
                const float v0 = sub_0c3f960(x, y, z + 0.0f) * amp;
                const float v1 = sub_0c3f960(x, y, 51.72999954223633f + z) * amp;
                const float v2 = amp * sub_0c3f960(x, y, 119.68000030517578f + z);
                x = x + x;
                y = y + y;
                z = z + z;
                amp = amp * 0.5f;
                a = _mm_add_ps(a, _mm_setr_ps(v0, v1, v2, v1));
            }
            xs[k] = x;
            ys[k] = y;
            zs[k] = z;
            acc[k] = a;
        }
    }
    __m128 r0 = acc[0], r1 = acc[1], r2 = acc[2], r3 = acc[3];
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
    Unk_T1448Vec3x4 out;
    out.m_x = r0;
    out.m_y = r1;
    out.m_z = r2;
    return out;
}
