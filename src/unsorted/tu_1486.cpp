// TU 1486 (0xc6ecd0..0xc6efac, 4 functions): scalar curve helpers.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (verified from the constant tables): Gauss-Legendre quadrature of a
// callback, a smoothstep ramp, a cosine ramp and a smoothstep "window".
// Function names are UNRESOLVED.  Constant pool 0x119802c..0x1198130.

#include <math.h>
#include <stdint.h>

typedef float (*Unk_QuadratureFn)(void *ctx, float x);

// 0x1198060: start index of each rule in the node/weight tables (8 entries).
static const uint32_t kRuleStart[8] = {0, 1, 3, 5, 8, 11, 16, 24};
// 0x1198080: non-negative Gauss-Legendre nodes for 2, 3, 4, 5, 6, 10 and 15 points.
static const float kNodes[24] = {
    0.577350259f,                                                    // 2-point
    0.0f, 0.774596691f,                                              // 3-point
    0.339981049f, 0.861136317f,                                      // 4-point
    0.0f, 0.538469315f, 0.906179845f,                                // 5-point
    0.238619193f, 0.661209404f, 0.932469487f,                        // 6-point
    0.148874342f, 0.433395386f, 0.679409564f, 0.865063369f, 0.973906517f, // 10-point
    0.0f, 0.201194093f, 0.39415136f, 0.570972145f, 0.724417746f, 0.84820658f,
    0.937273383f, 0.987992525f,                                      // 15-point
};
// 0x11980e0: the matching weights.
static const float kWeights[24] = {
    1.0f,
    0.888888896f, 0.555555582f,
    0.652145147f, 0.347854853f,
    0.568888903f, 0.478628665f, 0.236926883f,
    0.467913926f, 0.360761583f, 0.171324492f,
    0.29552424f, 0.269266725f, 0.219086364f, 0.149451345f, 0.0666713417f,
    0.202578247f, 0.198431492f, 0.186160997f, 0.166269213f, 0.139570683f,
    0.10715922f, 0.0703660473f, 0.0307532419f,
};

// @func 0x00c6ecd0
// Integral of fn over [a, b] with Gauss-Legendre rule `rule` (0..6 = 2, 3, 4, 5, 6,
// 10, 15 points).  Nodes 1, 5 and 16 are the centre node (0) and are evaluated once
// (bit mask 0x10022); every other node is evaluated at mid +/- half * node.
// UNRESOLVED: rule is not range-checked (rule 7 would read past the table).
float sub_0c6ecd0(Unk_QuadratureFn fn, void *ctx, uint32_t rule, float a, float b)
{
    float half = (b - a) * 0.5f;
    uint32_t i = kRuleStart[rule];
    uint32_t end = kRuleStart[rule + 1];
    float sum = 0.0f;
    if (i < end) {
        float mid = (a + b) * 0.5f;
        for (; i != end; ++i) {
            float w = kWeights[i];
            float v;
            if ((0x10022ull >> i) & 1) {
                v = fn(ctx, mid);
            } else {
                float dx = half * kNodes[i];
                float hi = fn(ctx, dx + mid);
                v = fn(ctx, mid - dx) + hi;
            }
            sum = sum + w * v;
        }
    }
    return sum * half;
}

static inline float Clamp01(float t)
{
    t = 0.0f > t ? 0.0f : t;
    return 1.0f < t ? 1.0f : t;
}

static inline float SmoothStep(float x, float lo, float hi)
{
    if (lo > x)
        return 0.0f;
    if (x > hi)
        return 1.0f;
    float t = Clamp01((x - lo) / (hi - lo));
    float t2 = t * t;
    return t2 * 3.0f + t * t2 * -2.0f;
}

// @func 0x00c6ee00
// Smoothstep: 0 below lo, 1 above hi, else 3t^2 - 2t^3 of the clamped fraction.
float sub_0c6ee00(float x, float lo, float hi)
{
    return SmoothStep(x, lo, hi);
}

// @func 0x00c6ee60
// Cosine ramp: 0 below lo, 1 above hi, else clamp((cos(pi t) - 1) * -0.5, 0, 1),
// followed by v + (1 - v) * 0 exactly as the image computes it (a lerp with a constant
// zero weight that the compiler could not fold; it only matters for NaN/inf).
float sub_0c6ee60(float x, float lo, float hi)
{
    if (lo > x)
        return 0.0f;
    if (x > hi)
        return 1.0f;
    float t = (x - lo) / (hi - lo);
    t = 0.0f > t ? 0.0f : t;
    t = 1.0f < t ? 1.0f : t;
    float v = (cosf(t * 3.14159274f) + -1.0f) * -0.5f;
    v = v > 0.0f ? v : 0.0f;
    v = v < 1.0f ? v : 1.0f;
    return v + (1.0f - v) * 0.0f;
}

// @func 0x00c6eef0
// Window: smoothstep rising over [a, a + width] minus smoothstep rising over
// [b - width, b]; 1 between the ramps, 0 outside [a, b].
float sub_0c6eef0(float x, float a, float b, float width)
{
    float rise = SmoothStep(x, a, a + width);
    float fall = SmoothStep(x, b - width, b);
    return rise - fall;
}
