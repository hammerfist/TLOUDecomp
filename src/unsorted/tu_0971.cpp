// TU 971, 0x0953430..0x095379d, two functions. No source path string.
// Rope queries inferred from TU 808 callers and adjacent rope2-edge-detection.cpp.
#include "unk/ndphys.h"
#include "unk/feature.h"
#include "unk/simd-vec.h"

struct Unk_971Capsule {
    uint8_t pad_00[0x20];
    __m128 a, b;
};
// @func 0x00953430
float sub_0953430(const Unk_Rope2* rope, const Unk_Vec4* from, const Unk_Vec4* to,
                  uint32_t* index, float scale)
{
    Unk_971Ray ray;
    ray.filter = 0;
    ray.field_28 = ray.field_30 = 0;
    ray.from = from->m;
    ray.to = to->m;
    Unk_971Hit hit;
    hit.fraction = 1.0f;
    hit.field_14 = -1;
    hit.level = 0;
    hit.keys[0] = -1;
    float fraction = -1.0f;
    for (uint32_t i = 1; i < rope->count; ++i) {
        const __m128 a = rope->positions[i-1];
        const __m128 delta = _mm_sub_ps(a, from->m);
        const float distance = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
        const __m128 b = rope->positions[i];
        Unk_971Capsule capsule;
        sub_0f3edd0(&capsule, &a, &b, distance * scale + rope->radius);
        // Keep both the shortened ray and the previous hit for the next segment.
        if (sub_0f3ef60(&capsule, &ray, &hit)) {
            ray.to = _mm_add_ps(ray.from, _mm_mul_ps(_mm_sub_ps(ray.to, ray.from),
                                                    _mm_set1_ps(hit.fraction)));
            const __m128 da = _mm_sub_ps(capsule.a, ray.to);
            const __m128 db = _mm_sub_ps(capsule.b, ray.to);
            const float aa = _mm_cvtss_f32(_mm_dp_ps(da, da, 0x7f));
            const float bb = _mm_cvtss_f32(_mm_dp_ps(db, db, 0x7f));
            *index = aa >= bb ? i : i - 1;
            fraction = fraction >= 0.0f ? fraction * hit.fraction : hit.fraction;
        }
    }
    return fraction;
}

// @func 0x00953670
Unk_Vec4 sub_0953670(const Unk_Rope2* rope, const Unk_FeatureSeg* query, float* distance)
{
    Unk_Vec4 closest(_mm_setzero_ps());
    float best = __FLT_MAX__;
    // The original unsigned bound assumes at least one point.
    for (uint32_t i = 0; i < rope->count - 1; ++i) {
        Unk_FeatureSeg segment;
        __builtin_memcpy(&segment.m_p0, &rope->positions[i], 12);
        __builtin_memcpy(&segment.m_p1, &rope->positions[i+1], 12);
        Unk_SegSegResult result;
        sub_08dc430(&result, query, &segment);
        if (best > result.m_dist) {
            best = result.m_dist;
            const __m128 a = rope->positions[i];
            const __m128 d = _mm_sub_ps(rope->positions[i+1], a);
            closest.m = _mm_add_ps(a, _mm_mul_ps(_mm_set1_ps(result.field_04), d));
        }
    }
    *distance = best;
    return closest;
}
