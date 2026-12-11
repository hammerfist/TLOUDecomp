// Reconstruction of TU 1438 (0xc22ea0..0xc23690, 3 functions) by render-44.
// No source-path string: besides the two per-TU helper copies the TU has one function with no
// strings.  It sits between TU 1437 (src/unsorted/tu_1437.cpp, path unknown) and
// ndlib/render/lighting/foreground-light-env.cpp (TU 1439); tu_modules.csv labels it
// ndlib/render/lighting (low confidence).  Its only function is called by sub_0b24d30 and
// BatchLightProbeQueries in lighting/lightenv-mgr.cpp.
//
// sub_0c23080 evaluates light probe queries: for each query position it samples the SH of the
// probe trees (sub_0c26ea0), and when a sample was found splits the dominant direction light off
// the SH (the same arithmetic as sub_0c23c80 in foreground-light-env.cpp, with the colour scaled
// by 0.75 and the band-0 correction's w forced to 0).
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

// @func 0x00c22ea0 sym=_ZL11sub_0c22ea0PcmPKcz
// @func 0x00c22f60 sym=_ZL11sub_0c22f60PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c22ea0, sub_0c22f60)

// Order-2 SH irradiance of nine colour vectors in direction n.  File-local copy of the same
// helper in foreground-light-env.cpp (both TUs inline it; its own constants at 0x1190890..
// 0x11908e0).  Original quirk kept: the c[7] term uses z * z where the usual formula has x * z
// [V 0xc232ac, 0xc2330b].
static inline __m128 Unk_ShIrradiance1438(const __m128 c[9], __m128 n)
{
    const __m128 nn = _mm_mul_ps(n, n);
    const __m128 nx = UnkV_Splat0(n);
    const __m128 ny = UnkV_Splat1(n);
    const __m128 nz = UnkV_Splat2(n);
    const __m128 xy = _mm_mul_ps(nx, ny);
    const __m128 yz = _mm_mul_ps(ny, nz);
    const __m128 x2my2 = UnkV_Splat0(_mm_sub_ss(nn, _mm_movehdup_ps(nn)));
    const __m128 z2 = UnkV_Splat2(nn);

    __m128 t = _mm_mul_ps(x2my2, _mm_mul_ps(c[8], _mm_set1_ps(0.429042995f)));
    t = _mm_add_ps(_mm_mul_ps(z2, _mm_mul_ps(c[6], _mm_set1_ps(0.743125021f))), t);
    t = _mm_add_ps(_mm_mul_ps(c[0], _mm_set1_ps(0.886227012f)), t);
    t = _mm_add_ps(_mm_mul_ps(c[6], _mm_set1_ps(-0.247707993f)), t);
    __m128 u = _mm_add_ps(_mm_mul_ps(xy, c[4]), _mm_mul_ps(z2, c[7]));
    u = _mm_add_ps(_mm_mul_ps(yz, c[5]), u);
    u = _mm_mul_ps(u, _mm_set1_ps(0.858085990f));
    __m128 v = _mm_add_ps(_mm_mul_ps(ny, c[1]), _mm_mul_ps(nx, c[3]));
    v = _mm_add_ps(_mm_mul_ps(nz, c[2]), v);
    v = _mm_mul_ps(v, _mm_set1_ps(1.02332795f));
    return _mm_add_ps(v, _mm_add_ps(u, t));
}

// @func 0x00c23080
// Per query: result = (pRow1, pRow2, pRow0) by default; when sub_0c26ea0 found samples, m_10 =
// the normalised band-1 direction, m_00 = 0.75 * irradiance in that direction, m_20 = band 0
// minus the light's band-0 projection (w 0).  The other eight corrected bands are written back
// to the local SH and not used afterwards (as in the image).
void sub_0c23080(uint64_t numQueries, Unk_LightProbeQuery* pQueries, Unk_LightProbeResult* pResults,
                 uint32_t numProbeTrees, Unk_ProbeTree* pProbeTrees, const Unk_Vec4f* pRow0,
                 const Unk_Vec4f* pRow1, const Unk_Vec4f* pRow2, float scale)
{
    for (; numQueries != 0; --numQueries, ++pQueries, ++pResults) {
        Unk_Vec4f sh[9];
        uint32_t  numSamples = 0;
        float     weight = 0.0f;
        Unk_Vec4f pos;
        UnkR_Store(pos, _mm_setr_ps(pQueries->m_pos[0], pQueries->m_pos[1], pQueries->m_pos[2], 1.0f));
        sub_0c26ea0(sh, numProbeTrees, pProbeTrees, NULL, 0, pos, scale, 1, &numSamples, &weight);

        pResults->m_20 = *pRow0;
        pResults->m_00 = *pRow1;
        pResults->m_10 = *pRow2;
        if (numSamples == 0)
            continue;

        __m128 c[9];
        for (int k = 0; k < 9; ++k)
            c[k] = UnkR_Load(sh[k]);
        const __m128 s1 = _mm_add_ps(UnkV_Splat2(c[1]), _mm_add_ps(UnkV_Splat0(c[1]), UnkV_Splat1(c[1])));
        const __m128 s2 = _mm_add_ps(UnkV_Splat2(c[2]), _mm_add_ps(UnkV_Splat0(c[2]), UnkV_Splat1(c[2])));
        const __m128 s3 = _mm_add_ps(UnkV_Splat2(c[3]), _mm_add_ps(UnkV_Splat0(c[3]), UnkV_Splat1(c[3])));
        const __m128 v = _mm_setr_ps(_mm_cvtss_f32(s3), _mm_cvtss_f32(s1), _mm_cvtss_f32(s2), 0.0f);
        const __m128 dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
        UnkR_Store(pResults->m_10, dir);

        const __m128 colour = _mm_mul_ps(Unk_ShIrradiance1438(c, dir), _mm_set1_ps(0.75f));
        UnkR_Store(pResults->m_00, colour);

        const float* d = reinterpret_cast<const float*>(&dir);
        const float dx = d[0], dy = d[1], dz = d[2];
        const __m128 dd = _mm_mul_ps(dir, dir);
        const float* sq = reinterpret_cast<const float*>(&dd);
        float y[9];
        y[0] = 0.282094985f;
        y[1] = 0.488602996f * dy;
        y[2] = 0.488602996f * dz;
        y[3] = 0.488602996f * dx;
        y[4] = (1.09254801f * dx) * dy;
        y[5] = (1.09254801f * dy) * dz;
        y[6] = 0.315391988f * (dz * (dz + dz) - sq[0] - sq[1]);
        y[7] = dx * (1.09254801f * dz);
        y[8] = (sq[0] - sq[1]) * 0.546274006f;

        const float* lc = reinterpret_cast<const float*>(&colour);
        __m128 delta[9];
        for (int k = 0; k < 9; ++k)
            delta[k] = _mm_setr_ps(lc[0] * y[k], lc[1] * y[k], lc[2] * y[k], 1.0f);
        delta[0] = _mm_blend_ps(_mm_setzero_ps(), delta[0], 7);
        for (int k = 0; k < 9; ++k)
            UnkR_Store(sh[k], _mm_sub_ps(c[k], delta[k]));
        pResults->m_20 = sh[0];
    }
}
