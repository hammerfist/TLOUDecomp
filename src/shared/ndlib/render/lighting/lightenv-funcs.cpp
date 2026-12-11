// shared/src/ndlib/render/lighting/lightenv-funcs.cpp (TU 1440, 0xc26080..0xc27b68,
// 11 functions; all reconstructed here).  Reconstruction by o55-rnd-2.  Path from the assert
// strings (unique-cpp-path-string).
//
// Light environment helpers: blending a light into a one-entry accumulator (sub_0c26260),
// packing a point / spot light into three vectors (sub_0c26ac0 / sub_0c26b00), picking the
// strongest light reaching a sphere (sub_0c26b40, which inlines both packers), flag clears on
// a light-env state, and a forwarding wrapper of BlendLightProbe.
//
// sub_0c26360 (light accumulation for a sphere, powf cone term) and BlendLightProbe (probe
// interpolation into nine RGB coefficients) were added by render-34.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>
#include <math.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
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

// Fields of the shared records not declared in unk/render.h (render-34; proposal: add them to
// Unk_LightLists / Unk_SpotLightRec).  Only this TU uses those types.
// Unk_LightLists +0x50: count of 0x20-byte weighted lights (two vectors, as sub_0c26260 takes
// them) [V 0xc26979]; +0x58: the array [V 0xc26985].
static inline uint32_t LightListsNumWeighted(const Unk_LightLists* p)
{
    return *(const uint32_t*)((const uint8_t*)p + 0x50);
}
static inline const Unk_Vec4f* LightListsWeighted(const Unk_LightLists* p)
{
    return *(const Unk_Vec4f* const*)((const uint8_t*)p + 0x58);
}
// Unk_SpotLightRec +0x20 / +0x24: scale and bias of the cone term [V 0xc267c4, 0xc267ad] [I].
static inline float SpotConeScale(const Unk_SpotLightRec& r) { return *(const float*)((const uint8_t*)&r + 0x20); }
static inline float SpotConeBias(const Unk_SpotLightRec& r)  { return *(const float*)((const uint8_t*)&r + 0x24); }

static inline __m128 UnkLight_Normalize3(__m128 v)
{
    return _mm_blend_ps(_mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v))), _mm_setzero_ps(), 8);
}

// @func 0x00c26360
// Accumulates the lights of pLists that reach the sphere pSphere (xyz centre, w radius) into
// pBlend with sub_0c26260 (inlined): point lights with the falloff of sub_0c26b40, spot lights
// with that falloff times clamp(scale * cos + bias, 0, 1) * powf(cos, direction.w), cos taken
// between the spot direction and the direction to the sphere point nearest the spot axis; then
// the weighted lights at +0x58 as they are.  The direction stored is (sphere - light position)
// divided by the distance.  Caller sub_0c23c80.
void sub_0c26360(const Unk_LightLists* pLists, const Unk_Vec4f* pSphere, Unk_LightBlend* pBlend)
{
    for (uint64_t i = 0; i < pLists->m_numPoint; i++) {
        const Unk_PointLightRec& light = pLists->m_point[i];
        const __m128 d   = _mm_sub_ps(UnkR_Load(*pSphere), UnkR_Load(light.m_pos));
        const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        Unk_Vec4f rec[2];
        UnkR_Store(rec[0], UnkLight_Reach(pSphere, light.m_color, light.m_pos, light.m_flags));
        UnkR_Store(rec[1], _mm_mul_ps(d, UnkV_RecipNR(len)));
        sub_0c26260(rec, pBlend);
    }

    for (uint64_t i = 0; i < pLists->m_numSpot; i++) {
        const Unk_SpotLightRec& light = pLists->m_spot[i];
        const __m128 s   = UnkR_Load(*pSphere);
        const __m128 pos = UnkR_Load(light.m_pos);
        const __m128 d   = _mm_sub_ps(s, pos);
        const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        const __m128 v   = UnkLight_Reach(pSphere, light.m_color, light.m_pos, light.m_flags);
        const __m128 dir = UnkR_Load(light.m_30);
        // Sphere point nearest the spot axis, and the direction to it from the light.
        const __m128 onAxis = _mm_add_ps(pos, _mm_mul_ps(dir, UnkV_Dot3(d, dir)));
        const __m128 toAxis = UnkLight_Normalize3(_mm_sub_ps(onAxis, s));
        const __m128 pt     = _mm_add_ps(s, _mm_mul_ps(UnkV_Splat3(s), toAxis));
        const __m128 toPt   = UnkLight_Normalize3(_mm_sub_ps(pt, pos));
        const __m128 cosA   = UnkV_HSum3(_mm_mul_ps(dir, toPt));
        __m128 cone = _mm_add_ps(_mm_set1_ps(SpotConeBias(light)),
                                 _mm_mul_ps(_mm_set1_ps(SpotConeScale(light)), UnkV_Splat0(cosA)));
        cone = _mm_max_ps(_mm_min_ps(cone, _mm_set1_ps(1.0f)), _mm_setzero_ps());
        const float p = powf(_mm_cvtss_f32(cosA), _mm_cvtss_f32(_mm_permute_ps(dir, 0xe7)));
        const __m128 w = _mm_mul_ps(_mm_mul_ps(UnkV_Splat3(v), cone), _mm_set1_ps(p));
        Unk_Vec4f rec[2];
        UnkR_Store(rec[0], _mm_blend_ps(v, w, 8));
        UnkR_Store(rec[1], _mm_mul_ps(UnkV_RecipNR(len), d));
        sub_0c26260(rec, pBlend);
    }

    const Unk_Vec4f* pWeighted = LightListsWeighted(pLists);
    for (uint64_t i = 0; i < LightListsNumWeighted(pLists); i++)
        sub_0c26260(&pWeighted[2 * i], pBlend);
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

// Records read by BlendLightProbe (file-local; roles [I]).
// Per-background weight table entry, 16 bytes [V stride 0xc27037].
struct Unk_ProbeTreeWeight
{
    uint32_t m_key;             // +0x00 compared with Unk_ProbeTree::m_4c [V 0xc27030]
    float    m_weight;          // +0x04 [V 0xc2705b]
    uint8_t  pad_08[8];
};
// Positions of one probe set: 16 probes of three floats, 0xc0 bytes, copied as a whole
// [V 0xc273ba..0xc2748a] (Unk_ProbeTree::m_30).
struct Unk_ProbeSetPositions
{
    float m[16][3];
};
// One probe of Unk_ProbeTree::m_38, 0x20 bytes [V stride 0xc2793a]: a float scale, 27 signed
// bytes (nine RGB coefficients, divided by 127 and scaled) and a visibility byte (/ 255).
struct Unk_ProbeCoeffs
{
    float   m_scale;            // +0x00 [V 0xc2776c]
    int8_t  m_c[27];            // +0x04 [V 0xc2771a..0xc27723]
    uint8_t m_visibility;       // +0x1f [V 0xc276fa]
};

static const char kLightEnvFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/lightenv-funcs.cpp";

// Result when the total weight is below 0.01 [V 0x1190d60..0x1190de0].
static const Unk_Vec4f kDefaultProbe[9] = {
    { { 0.6530722975730896f, 0.6867027878761292f, 0.7984523773193359f, 1.0f } },
    { { 0.055024147033691406f, 0.05906596779823303f, 0.06920844316482544f, 1.0f } },
    { { 0.14582261443138123f, 0.1361672282218933f, 0.1452418714761734f, 1.0f } },
    { { 0.013679079711437225f, 0.01155405305325985f, 0.01163589395582676f, 1.0f } },
    { { -0.009048421867191792f, -0.008706483989953995f, -0.009381083771586418f, 1.0f } },
    { { 0.22271490097045898f, 0.2148512601852417f, 0.2377951741218567f, 1.0f } },
    { { -0.0931890606880188f, -0.10668817907571793f, -0.13918159902095795f, 1.0f } },
    { { -0.02693956345319748f, -0.026713082566857338f, -0.03365246206521988f, 1.0f } },
    { { -0.16241422295570374f, -0.17147035896778107f, -0.2020643651485443f, 1.0f } },
};

// @func 0x00c26ef0
// [N assert function name 0x1190ecf]  Blends the light probes near pPos into nine RGB coefficient
// vectors (a, 9 x 16 bytes, w = 0) and a visibility (b, float).  c probe trees at d
// (Unk_ProbeTree); e is a table of g weights keyed by Unk_ProbeTree::m_4c (1.0 when absent);
// f is the blend radius; h (uint32_t) receives the number of probes used.  For each tree the
// position is taken into the tree's frame (m_loc[0] origin, m_loc[1] quaternion), the bounding
// spheres (m_28, one per set of 16 probes) within f are collected (at most 256), and each
// probe of those sets within f adds weight ((f - d) / (f + 0.01))^2 * tree weight.  The sets
// are copied to two stack buffers alternately, the next one while the current one is read.
// The sums are divided by the total weight (100 when it is below 0.01, and then replaced by
// the default probe with visibility 1).  Roles of a, b, e, g and h [I].
void BlendLightProbe(void* a, void* b, const Unk_Vec4f* pPos, uint32_t c, void* d, void* e, float f,
                     uint32_t g, void* h)
{
    Unk_Vec4f* const pOut = (Unk_Vec4f*)a;
    float* const pVisibility = (float*)b;
    const Unk_ProbeTree* const pTrees = (const Unk_ProbeTree*)d;
    const Unk_ProbeTreeWeight* const pWeights = (const Unk_ProbeTreeWeight*)e;
    uint32_t* const pNumProbes = (uint32_t*)h;

    __m128 acc[7];
    for (int i = 0; i < 7; i++)
        acc[i] = _mm_setzero_ps();
    float totalWeight = 0.0f;
    float totalVisibility = 0.0f;
    *pNumProbes = 0;
    const __m128 radius    = _mm_set1_ps(f);
    const __m128 invRadius = _mm_set1_ps(1.0f / (f + 0.01f));

    for (uint32_t iTree = 0; iTree < c; iTree++) {
        const Unk_ProbeTree& tree = pTrees[iTree];
        float treeWeight = 1.0f;
        for (uint64_t k = 0; k < g; k++) {
            if (pWeights[k].m_key == tree.m_4c) {
                treeWeight = pWeights[k].m_weight;
                break;
            }
        }
        RECON_ASSERT(tree.m_48 == 0x10, "lightEnvProbeTreeInfo.m_numProbesPerBoundingSphere == kProbeSetSize",
                     kLightEnvFile, "BlendLightProbe", 0x10d);

        // Position in the tree's frame [V 0xc2716b..0xc271d5].
        const __m128 q  = UnkR_Load(tree.m_loc[1]);
        const __m128 v  = _mm_sub_ps(UnkR_Load(*pPos), UnkR_Load(tree.m_loc[0]));
        const __m128 t  = _mm_sub_ps(_mm_mul_ps(v, _mm_permute_ps(q, 9)), _mm_mul_ps(q, _mm_permute_ps(v, 9)));
        const __m128 c1 = _mm_permute_ps(t, 9);
        const __m128 u  = _mm_permute_ps(_mm_sub_ps(_mm_permute_ps(_mm_mul_ps(q, t), 9),
                                                    _mm_mul_ps(q, _mm_permute_ps(c1, 9))), 9);
        __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c1), u);
        r = _mm_add_ps(r, r);
        const __m128 local = _mm_blend_ps(_mm_add_ps(v, r), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);

        // Hit buffer of 256 set indices, 16-byte aligned alloca (not released per tree)
        // [V 0xc2717b, 0xc271d9..0xc271ee].
        uint16_t* const pHits = (uint16_t*)(((uintptr_t)__builtin_alloca(0x20f) + 15) & ~(uintptr_t)15);
        uint16_t* pHit = pHits;
        const uint32_t numSets = (tree.m_44 + 15) >> 4;
        const Unk_Vec4f* const pSpheres = (const Unk_Vec4f*)tree.m_28;
        for (uint32_t i = 0; i < numSets; i++) {
            const __m128 sphere = UnkR_Load(pSpheres[i]);
            const __m128 dd = _mm_sub_ps(sphere, local);
            const __m128 reach = _mm_add_ps(UnkV_Splat3(sphere), radius);
            if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_SafeSqrt(UnkV_Dot3(dd, dd)), reach)))
                *pHit++ = (uint16_t)i;
        }
        const uint32_t numSetsFound = (uint32_t)(pHit - pHits);
        RECON_ASSERT(numSetsFound < 0x100, "numSetsFound < kHitBufferSize", kLightEnvFile, "BlendLightProbe",
                     0x146);
        if (numSetsFound == 0)
            continue;

        const Unk_ProbeSetPositions* const pSetPositions = (const Unk_ProbeSetPositions*)tree.m_30;
        const uint8_t* const pSetCoeffs = (const uint8_t*)tree.m_38;
        Unk_ProbeCoeffs coeffs0[16];
        Unk_ProbeCoeffs coeffs1[16];
        Unk_ProbeSetPositions positions0;
        Unk_ProbeSetPositions positions1;
        Unk_ProbeCoeffs* pCoeffBuf[2] = { coeffs0, coeffs1 };
        Unk_ProbeSetPositions* pPosBuf[2] = { &positions0, &positions1 };
        memcpy(coeffs0, pSetCoeffs + (uint64_t)pHits[0] * 0x200, 0x200);
        positions0 = pSetPositions[pHits[0]];
        for (uint32_t k = 0; k < numSetsFound; k++) {
            if (k < numSetsFound - 1) {
                const uint32_t next = pHits[k + 1];
                memcpy(pCoeffBuf[(k + 1) & 1], pSetCoeffs + (uint64_t)next * 0x200, 0x200);
                *pPosBuf[(k + 1) & 1] = pSetPositions[next];
            }
            const uint32_t first = (uint32_t)pHits[k] << 4;
            const uint32_t count = (first + 16 <= tree.m_44) ? 16 : tree.m_44 - first;
            const Unk_ProbeCoeffs* pProbe = pCoeffBuf[k & 1];
            const float* pP = pPosBuf[k & 1]->m[0];
            for (uint64_t j = 0; j < count; j++, pProbe++, pP += 3) {
                const __m128 diff = _mm_sub_ps(_mm_setr_ps(pP[0], pP[1], pP[2], 1.0f), local);
                const __m128 tt = _mm_mul_ps(invRadius, _mm_sub_ps(radius, UnkV_SafeSqrt(UnkV_Dot3(diff, diff))));
                const float t0 = _mm_cvtss_f32(tt);
                if (!(t0 > 0.0f))
                    continue;
                const float w = t0 * t0 * treeWeight;
                const float visibility = (float)pProbe->m_visibility / 255.0f;
                totalWeight += w;
                *pNumProbes += (w > 0.0f) ? 1 : 0;
                totalVisibility += w * visibility;
                const __m128 wv     = _mm_set1_ps(w);
                const __m128 scale  = _mm_set1_ps(pProbe->m_scale);
                const __m128 inv127 = UnkV_RecipNR(_mm_set1_ps(127.0f));
                const int8_t* pc = pProbe->m_c;
                for (int i = 0; i < 6; i++) {
                    const __m128 cv = _mm_setr_ps((float)pc[4 * i], (float)pc[4 * i + 1], (float)pc[4 * i + 2],
                                                  (float)pc[4 * i + 3]);
                    acc[i] = _mm_add_ps(acc[i], _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(wv, cv), scale), inv127));
                }
                const __m128 cv = _mm_setr_ps((float)pc[24], (float)pc[25], (float)pc[26], 0.0f);
                acc[6] = _mm_add_ps(acc[6], _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(wv, cv), scale), inv127));
            }
        }
    }

    const float inv = (totalWeight < 0.01f) ? 100.0f : 1.0f / totalWeight;
    *pVisibility = totalVisibility * inv;
    float coef[28];
    for (int i = 0; i < 7; i++)
        _mm_storeu_ps(&coef[4 * i], _mm_mul_ps(_mm_set1_ps(inv), acc[i]));
    for (int i = 0; i < 9; i++)
        UnkR_Store(pOut[i], _mm_setr_ps(coef[3 * i], coef[3 * i + 1], coef[3 * i + 2], 0.0f));
    if (totalWeight < 0.01f) {
        for (int i = 0; i < 9; i++)
            pOut[i] = kDefaultProbe[i];
        *pVisibility = 1.0f;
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
