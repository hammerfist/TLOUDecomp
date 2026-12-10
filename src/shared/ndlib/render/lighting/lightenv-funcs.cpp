// shared/src/ndlib/render/lighting/lightenv-funcs.cpp (TU 1440, 0xc26080..0xc27b68,
// 11 functions; 9 reconstructed here).  Reconstruction by o55-rnd-2.  Path from the assert
// strings (unique-cpp-path-string).
//
// Light environment helpers: blending a light into a one-entry accumulator (sub_0c26260),
// packing a point / spot light into three vectors (sub_0c26ac0 / sub_0c26b00), picking the
// strongest light reaching a sphere (sub_0c26b40, which inlines both packers), flag clears on
// a light-env state, and a forwarding wrapper of BlendLightProbe.
//
// Not reconstructed in this batch (claims released): sub_0c26360 (1887 bytes, powf) and
// BlendLightProbe (0xc26ef0, 3192 bytes).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

// @func 0x00c26080 sym=_ZL11sub_0c26080PcmPKcz
// @func 0x00c26140 sym=_ZL11sub_0c26140PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c26080, sub_0c26140)

// @func 0x00c26260
// pLight[0].w is the light's weight; lights with weight <= 0 (or NaN) are ignored.  The first
// light is stored; later ones are blended into entry 0 with t = w / (W + w), W the weight so
// far (stored in m_b[0].w).
void sub_0c26260(const Unk_Vec4f* pLight, Unk_LightBlend* pBlend)
{
    const __m128 a = UnkR_Load(pLight[0]);
    if (!(_mm_cvtss_f32(_mm_permute_ps(a, 0xe7)) > 0.0f))
        return;

    const __m128 b = UnkR_Load(pLight[1]);
    if (pBlend->m_count < 1) {
        pBlend->m_a[pBlend->m_count] = pLight[1];
        pBlend->m_b[pBlend->m_count] = pLight[0];
        pBlend->m_count++;
        return;
    }

    const __m128 zero = _mm_setzero_ps();
    const __m128 a0   = UnkR_Load(pBlend->m_a[0]);
    const __m128 b0   = UnkR_Load(pBlend->m_b[0]);
    const __m128 wOld = UnkV_Splat3(b0);
    // (1/W + 0) * W as in the image (the + 0 is not folded).
    const __m128 norm = _mm_mul_ps(_mm_add_ps(UnkV_RecipNR(wOld), zero), wOld);
    const __m128 w    = _mm_mul_ps(UnkV_Splat3(a), UnkV_RecipNR(norm));
    const __m128 wSum = _mm_add_ps(wOld, w);
    const __m128 t    = _mm_mul_ps(w, UnkV_RecipNR(wSum));
    UnkR_Store(pBlend->m_a[0], _mm_add_ps(a0, _mm_mul_ps(_mm_sub_ps(b, a0), t)));
    const __m128 bNew = _mm_add_ps(b0, _mm_mul_ps(_mm_sub_ps(UnkR_Load(pLight[0]), b0), t));
    UnkR_Store(pBlend->m_b[0], _mm_blend_ps(bNew, wSum, 8));
}

// @func 0x00c26ac0
void sub_0c26ac0(Unk_PackedLight* pOut, const Unk_PointLightRec* pLight)
{
    const __m128 c = UnkR_Load(pLight->m_color);
    const __m128 scaled = _mm_mul_ps(c, UnkV_Splat3(c));
    UnkR_Store(pOut->m_00, scaled);
    UnkR_Store(pOut->m_00, _mm_blend_ps(scaled, UnkR_Load(pLight->m_pos), 8));
    UnkR_Store(pOut->m_10, _mm_blend_ps(_mm_setzero_ps(), UnkR_Load(pLight->m_pos), 7));
    UnkR_Store(pOut->m_20, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x00c26b00
void sub_0c26b00(Unk_PackedLight* pOut, const Unk_SpotLightRec* pLight)
{
    const __m128 c = UnkR_Load(pLight->m_color);
    const __m128 scaled = _mm_mul_ps(c, UnkV_Splat3(c));
    UnkR_Store(pOut->m_00, scaled);
    UnkR_Store(pOut->m_00, _mm_blend_ps(scaled, UnkR_Load(pLight->m_pos), 8));
    UnkR_Store(pOut->m_10, _mm_blend_ps(_mm_set1_ps(pLight->m_28), UnkR_Load(pLight->m_pos), 7));
    pOut->m_20 = pLight->m_30;
}

// Intensity of a light at the sphere: the intensity divided by the falloff terms selected by
// m_flags (bit 1: d^2, bit 0: d), d = distance to the sphere surface, applied only when d > 1.
static inline __m128 UnkLight_Reach(const Unk_Vec4f* pSphere, const Unk_Vec4f& color, const Unk_Vec4f& pos,
                                    uint32_t flags)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 one  = _mm_set1_ps(1.0f);
    const __m128 s    = UnkR_Load(*pSphere);
    const __m128 c    = UnkR_Load(color);
    const __m128 d    = _mm_sub_ps(s, UnkR_Load(pos));
    const __m128 gap  = _mm_sub_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), UnkV_Splat3(s));
    const __m128 dist = UnkV_AllTrue(_mm_cmplt_ps(gap, zero)) ? zero : gap;
    __m128 v = c;
    if (UnkV_AllTrue(_mm_cmplt_ps(one, dist))) {
        const __m128 f2 = (flags & 2) ? _mm_mul_ps(dist, dist) : one;
        const __m128 f1 = (flags & 1) ? dist : one;
        v = _mm_blend_ps(c, _mm_mul_ps(UnkV_Splat3(c), UnkV_RecipNR(_mm_mul_ps(f2, f1))), 8);
    }
    return v;
}

// @func 0x00c26b40
// Packs the strongest light (point lights first, then spot lights) whose attenuated
// intensity lies strictly between best and limit; best rises as lights are found.
void sub_0c26b40(const Unk_Vec4f* pSphere, const Unk_LightLists* pLists, Unk_PackedLight* pOut,
                 float best, float limit)
{
    const uint64_t numPoint = pLists->m_numPoint;
    const Unk_PointLightRec* pPoint = pLists->m_point;
    for (uint64_t i = 0; i < numPoint; ++i) {
        const Unk_PointLightRec& light = pPoint[i];
        const float v = _mm_cvtss_f32(_mm_permute_ps(
            UnkLight_Reach(pSphere, light.m_color, light.m_pos, light.m_flags), 0xe7));
        if (limit > v && v > best) {
            sub_0c26ac0(pOut, &light);
            best = v;
        }
    }
    const uint64_t numSpot = pLists->m_numSpot;
    const Unk_SpotLightRec* pSpot = pLists->m_spot;
    for (uint64_t i = 0; i < numSpot; ++i) {
        const Unk_SpotLightRec& light = pSpot[i];
        const float v = _mm_cvtss_f32(_mm_permute_ps(
            UnkLight_Reach(pSphere, light.m_color, light.m_pos, light.m_flags), 0xe7));
        if (limit > v && v > best) {
            sub_0c26b00(pOut, &light);
            best = v;
        }
    }
}

// @func 0x00c26e40
void sub_0c26e40(Unk_LightEnvState* p)
{
    p->m_30 &= 0xc3ffffff;
}

// @func 0x00c26e50
// Clears flag bits 26-29; when bit 24 or 25 was set, resets the four vectors at +0x680
// (+0x690 from pSrc[1], +0x6b0 = (-1, 0, 0, 0)).  The second and third arguments are not read.
void sub_0c26e50(Unk_LightEnvState* p, const void* pUnused1, const void* pUnused2, const Unk_Vec4f* pSrc)
{
    (void)pUnused1;
    (void)pUnused2;
    const uint32_t flags = p->m_30;
    p->m_30 = flags & 0xc3ffffff;
    if (flags & 0x3000000) {
        UnkR_Store(p->m_680, _mm_setzero_ps());
        UnkR_Store(p->m_6a0, _mm_setzero_ps());
        p->m_690 = pSrc[1];
        UnkR_Store(p->m_6b0, _mm_setr_ps(-1.0f, 0.0f, 0.0f, 0.0f));
    }
}

// @func 0x00c26ea0
// Forwards to BlendLightProbe with the position widened to a vector (w = y).  `unused` is
// not read.  INFERRED: parameter order (the float could sit anywhere in the list).
void sub_0c26ea0(void* a, uint32_t c, void* d, void* e, uint32_t g, const Unk_Vec4f& pos, float f,
                 uint32_t unused, void* h, void* b)
{
    (void)unused;
    Unk_Vec4f p;
    UnkR_Store(p, UnkR_Load3(pos.m));
    BlendLightProbe(a, b, &p, c, d, e, f, g, h);
}
