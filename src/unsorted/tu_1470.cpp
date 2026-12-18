// Reconstruction of TU 1470 (0xc62a20..0xc64621, 33 functions) by render-102: 33 of 33.
//
// Path UNRESOLVED: no source-path string.  The TU sits between the particle code (TU 1469) and
// corelib (TU 1474), but its content is WATER mesh code, not particle code [N strings]: it prints the
// parameter blocks "GridParams" (gridSize, dispScale, dispFoam*, fade range, bounding box) and
// "GerstnerParams" (amplitude, frequency, angle, amplitude modulation of four waves), evaluates the
// sum of the four Gerstner waves with its frame, packs the water vertex (0x20 bytes) and culls
// bounding boxes against plane sets.  The only outside callers are TU 1461 (water debug text and
// observer, 0xc53600) and the generators of TU 1463 (three pack / unpack helpers); everything
// else has no caller and no pointer is known, so these look like out-of-line copies of functions
// that were inlined, or CPU versions of code that runs elsewhere (INFERRED).
//
// Type and field names quoted in those strings are used here; everything else is a placeholder.
// The types are file-local: no other TU is known to use them.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_Dot4
#include "unk/render.h"     // Unk_Vec4f, sub_0c63920, sub_0c63970, sub_0c63ac0

// @func 0x00c62a20 sym=_ZL11sub_0c62a20PcmPKcz
// @func 0x00c62ae0 sym=_ZL11sub_0c62ae0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c62a20, sub_0c62ae0)

// ---------------------------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------------------------
struct Unk_T1470Float3 { float x, y, z; };

// Plane set (0x70 bytes as an array element, 0xc62f1e): planes are (normal, distance), points with
// n.p + d < 0 are outside.  [V]; the six-plane capacity follows from the element size.
struct Unk_T1470PlaneSet
{
    uint32_t m_count;        // +0x00
    uint32_t pad_04[3];
    float    m_planes[6][4]; // +0x10
};
static_assert(sizeof(Unk_T1470PlaneSet) == 0x70, "plane set stride");

struct Unk_T1470PlaneSets
{
    bool              m_enable;  // +0x00 [V] role [I]
    uint8_t           pad_01[3];
    uint32_t          m_count;   // +0x04
    uint8_t           pad_08[8];
    Unk_T1470PlaneSet m_sets[1]; // +0x10 m_count elements, capacity UNRESOLVED
};

// Printed by sub_0c642e0.  [V] offsets, [N] names.
struct GridParams
{
    bool     enable;        // +0x00
    uint8_t  pad_01[3];
    int32_t  side;          // +0x04
    float    gridSizeX;     // +0x08
    float    gridSizeZ;     // +0x0c
    float    dispScale;     // +0x10
    float    dispFoamMin;   // +0x14
    float    dispFoamMax;   // +0x18
    float    dispFoamBias;  // +0x1c
    bool     useFade;       // +0x20
    uint8_t  pad_21[3];
    float    fadeStart;     // +0x24
    float    fadeEnd;       // +0x28
    uint32_t pad_2c;
    float    bboxMin[4];    // +0x30 "bbox min"
    float    bboxMax[4];    // +0x40 "bbox max"
    float    offset[4];     // +0x50
};
static_assert(offsetof(GridParams, offset) == 0x50, "GridParams layout");

// Printed by sub_0c64490 (enable to angle, useAmpMod to ampBias); four waves.  [V] offsets, [N]
// names.  The unnamed fields are read by sub_0c63090 / sub_0c63400 only.
struct GerstnerParams
{
    bool    enable;          // +0x00
    uint8_t pad_01[3];
    float   amplitude[4];    // +0x04
    float   frequency[4];    // +0x14 multiplied by the time
    float   angle[4];        // +0x24
    float   m_34[4];         // +0x34 weight in the last output of sub_0c63400
    uint8_t pad_44[0x10];
    float   m_54[4];         // +0x54 phase per unit of the first coordinate
    float   m_64[4];         // +0x64 phase per unit of the second coordinate
    float   m_74[4];         // +0x74 amplitude along the first coordinate [I]
    float   m_84[4];         // +0x84 amplitude along the second coordinate [I]
    uint8_t pad_94[0x18];
    uint8_t useAmpMod[4];    // +0xac
    float   ampFrequency[4]; // +0xb0
    float   ampOffset[4];    // +0xc0
    float   ampBias[4];      // +0xd0 used as the amplitude of the modulation
};
static_assert(offsetof(GerstnerParams, m_54) == 0x54 && offsetof(GerstnerParams, useAmpMod) == 0xac &&
              sizeof(GerstnerParams) == 0xe0, "GerstnerParams layout");

// Per-frame products written by sub_0c63090, read by sub_0c63400.  [V]
struct Unk_T1470WaveConsts
{
    float m_00[4];   // amplitude * modulation
    float m_10[4];   // frequency * time
    float m_20[4];   // m_74 * m_54
    float m_30[4];   // amplitude * m_54
    float m_40[4];   // m_84 * m_54
    float m_50[4];   // m_74 * m_64
    float m_60[4];   // amplitude * m_64
    float m_70[4];   // m_84 * m_64
};
static_assert(sizeof(Unk_T1470WaveConsts) == 0x80, "wave constants size");

// Packed water vertex (0x20 bytes).  [V]
struct Unk_T1470Vertex
{
    uint32_t m_normal;    // +0x00 11:11:10
    uint32_t m_tangent;   // +0x04 11:11:10, normal x (0, 0, 1)
    uint8_t  m_color[4];  // +0x08
    uint32_t m_0c[2];     // +0x0c two dwords copied as they are (texture coordinates [I])
    uint32_t m_pos[3];    // +0x14 float position, copied as dwords
};
static_assert(sizeof(Unk_T1470Vertex) == 0x20, "vertex size");

// ---------------------------------------------------------------------------------------------
// Helpers (inlined in the image)
// ---------------------------------------------------------------------------------------------
// The eight corners (w = 1) of the box a..b.
static inline void Tu1470_Corners(__m128 a, __m128 b, __m128* pOut)
{
    const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 ax = _mm_permute_ps(a, 0x24);                                  // . . z x
    const __m128 bx = _mm_permute_ps(b, 0x24);
    const __m128 az = _mm_moveldup_ps(a);                                       // . . z z
    const __m128 bz = _mm_moveldup_ps(b);
    const __m128 ay = _mm_permute_ps(_mm_blend_ps(a, one, 0xc), 0xd4);          // . . y 1
    const __m128 by = _mm_permute_ps(_mm_blend_ps(b, one, 0xc), 0xd4);
    const __m128 aa = _mm_unpackhi_ps(ax, az);                                  // . . ax az
    const __m128 ab = _mm_unpackhi_ps(ax, bz);                                  // . . ax bz
    const __m128 ba = _mm_unpackhi_ps(bx, az);
    const __m128 bb = _mm_unpackhi_ps(bx, bz);
    pOut[0] = _mm_unpackhi_ps(aa, ay);
    pOut[1] = _mm_unpackhi_ps(ab, ay);
    pOut[2] = _mm_unpackhi_ps(aa, by);
    pOut[3] = _mm_unpackhi_ps(ab, by);
    pOut[4] = _mm_unpackhi_ps(ba, ay);
    pOut[5] = _mm_unpackhi_ps(bb, ay);
    pOut[6] = _mm_unpackhi_ps(ba, by);
    pOut[7] = _mm_unpackhi_ps(bb, by);
}

static inline __m128 Tu1470_Max8(const __m128* d)
{
    return _mm_max_ps(_mm_max_ps(_mm_max_ps(d[0], d[1]), _mm_max_ps(d[2], d[3])),
                      _mm_max_ps(_mm_max_ps(d[4], d[5]), _mm_max_ps(d[6], d[7])));
}

static inline __m128 Tu1470_Min8(const __m128* d)
{
    return _mm_min_ps(_mm_min_ps(_mm_min_ps(d[0], d[1]), _mm_min_ps(d[2], d[3])),
                      _mm_min_ps(_mm_min_ps(d[4], d[5]), _mm_min_ps(d[6], d[7])));
}

// 1 / len, or 1 for lengths up to 2^-63.
static inline float Tu1470_RecipLen(float len)
{
    return 1.08420217e-19f >= len ? 1.0f : 1.0f / len;
}

static inline float Tu1470_Clamp(float v, float hi, float lo)
{
    v = v < hi ? v : hi;
    return v > lo ? v : lo;
}

// Signed normalised 11:11:10 packing.
static inline uint32_t Tu1470_Pack(float x, float y, float z)
{
    const uint32_t ix = (uint32_t)(int32_t)Tu1470_Clamp((x * 2047.0f + -1.0f) * 0.5f, 1023.0f, -1024.0f);
    const uint32_t iy = (uint32_t)(int32_t)Tu1470_Clamp((y * 2047.0f + -1.0f) * 0.5f, 1023.0f, -1024.0f);
    const uint32_t iz = (uint32_t)(int32_t)Tu1470_Clamp((z * 1023.0f + -1.0f) * 0.5f, 511.0f, -512.0f);
    return (ix & 0x7ff) | ((iy << 11) & 0x3ff800) | (iz << 22);
}

// v (already scaled by 255) to a byte, clamped.
static inline uint8_t Tu1470_Byte(float v)
{
    if (v > 255.0f)
        return 0xff;
    if (0.0f > v)
        return 0;
    return (uint8_t)(int32_t)v;
}

// Float bits to a half: truncated mantissa, small values to 0, the exponent wraps (no infinity).
static inline uint16_t Tu1470_Half(uint32_t bits)
{
    const uint32_t exponent = bits >> 23;   // with the sign in bit 8
    if ((exponent & 0xf0) < 0x70)
        return 0;
    // Q14: sign term first (operand order only; keeps the original's instruction sequence).
    return (uint16_t)(((bits >> 16) & 0x8000) | ((bits >> 13) & 0x3ff) | (((exponent << 10) + 0x4000) & 0x7c00));
}

// ---------------------------------------------------------------------------------------------
// Box and point tests
// ---------------------------------------------------------------------------------------------
// @func 0x00c62c00
// Box against a plane set: 0 when all corners are outside one plane, 1 when all corners are inside
// every plane, -1 otherwise.
int32_t sub_0c62c00(const Unk_T1470PlaneSet* pSet, const float* pMin, const float* pMax)
{
    __m128 lowest = _mm_set1_ps(1.0e9f);
    const uint64_t count = pSet->m_count;
    if (count != 0) {
        __m128 corners[8];
        Tu1470_Corners(_mm_loadu_ps(pMin), _mm_loadu_ps(pMax), corners);
        for (uint64_t i = 0; i < count; ++i) {
            const __m128 plane = _mm_loadu_ps(pSet->m_planes[i]);
            __m128 d[8];
            for (int k = 0; k < 8; ++k)
                d[k] = UnkV_Dot4(plane, corners[k]);
            if (_mm_movemask_ps(Tu1470_Max8(d)) != 0)
                return 0;
            lowest = _mm_min_ps(lowest, Tu1470_Min8(d));
        }
    }
    return _mm_movemask_ps(lowest) == 0 ? 1 : -1;
}

// @func 0x00c62e10
// The same test for one point (w taken from the argument).  -1 is not reachable for ordinary
// values: a negative distance has already returned 0.
int32_t sub_0c62e10(const Unk_T1470PlaneSet* pSet, const float* pPoint)
{
    __m128 lowest = _mm_set1_ps(1.0e9f);
    const uint64_t count = pSet->m_count;
    if (count != 0) {
        const __m128 point = _mm_loadu_ps(pPoint);
        for (uint64_t i = 0; i < count; ++i) {
            const __m128 d = UnkV_Dot4(point, _mm_loadu_ps(pSet->m_planes[i]));
            if (_mm_movemask_ps(d) != 0)
                return 0;
            lowest = _mm_min_ps(lowest, d);
        }
    }
    return _mm_movemask_ps(lowest) == 0 ? 1 : -1;
}

// @func 0x00c62e80
// True when the box is not outside at least one of the plane sets (an empty set counts as a hit).
bool sub_0c62e80(const Unk_T1470PlaneSets* pSets, const float* pMin, const float* pMax)
{
    const uint32_t numSets = pSets->m_count;
    if (!pSets->m_enable || numSets == 0)
        return false;
    __m128 corners[8];
    Tu1470_Corners(_mm_loadu_ps(pMin), _mm_loadu_ps(pMax), corners);
    for (uint32_t s = 0; s < numSets; ++s) {
        const Unk_T1470PlaneSet* pSet = &pSets->m_sets[s];
        const uint64_t count = pSet->m_count;
        uint64_t i = 0;
        for (; i < count; ++i) {
            const __m128 plane = _mm_loadu_ps(pSet->m_planes[i]);
            __m128 d[8];
            for (int k = 0; k < 8; ++k)
                d[k] = UnkV_Dot4(plane, corners[k]);
            if (_mm_movemask_ps(Tu1470_Max8(d)) != 0)
                break;
        }
        if (i >= count)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
// Gerstner waves
// ---------------------------------------------------------------------------------------------
// @func 0x00c63090
// Products of the wave parameters that do not depend on the position.  The modulation factor of a
// wave is cos(time * ampFrequency) * ampBias + ampOffset (the printed names "bias" and "offset" are
// used this way round), 1 without useAmpMod; only m_00 gets it.
void sub_0c63090(const GerstnerParams* pParams, Unk_T1470WaveConsts* pOut, float time)
{
    float mod[4];
    for (int i = 0; i < 4; ++i)
        mod[i] = pParams->useAmpMod[i]
                     ? cosf(time * pParams->ampFrequency[i]) * pParams->ampBias[i] + pParams->ampOffset[i]
                     : 1.0f;
    for (int i = 0; i < 4; ++i)
        pOut->m_00[i] = mod[i] * pParams->amplitude[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_10[i] = time * pParams->frequency[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_20[i] = pParams->m_74[i] * pParams->m_54[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_30[i] = pParams->amplitude[i] * pParams->m_54[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_40[i] = pParams->m_84[i] * pParams->m_54[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_50[i] = pParams->m_74[i] * pParams->m_64[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_60[i] = pParams->amplitude[i] * pParams->m_64[i];
    for (int i = 0; i < 4; ++i)
        pOut->m_70[i] = pParams->m_84[i] * pParams->m_64[i];
}

static inline float Tu1470_Sum4(const float* a, const float* b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

// @func 0x00c63400
// The four waves at (u, v): displacement, the two unit tangents (derivatives along u and v), their
// cross product (normal), and the weighted sum of (cos + 1) / 2 clamped to 0..1.  'scale' scales the
// whole displacement.
void sub_0c63400(const Unk_T1470WaveConsts* pConsts, const GerstnerParams* pParams, Unk_T1470Float3* pDisp,
                 Unk_T1470Float3* pNormal, Unk_T1470Float3* pTangentU, Unk_T1470Float3* pTangentV, float* pWeight,
                 float u, float v, float scale)
{
    float phase[4];
    for (int i = 0; i < 4; ++i)
        phase[i] = u * pParams->m_54[i] + v * pParams->m_64[i] - pConsts->m_10[i];
    float s[4], c[4];
    for (int i = 0; i < 4; ++i) {
        s[i] = sinf(phase[i]);
        c[i] = cosf(phase[i]);
    }

    const float dx = Tu1470_Sum4(s, pParams->m_74) * -scale;
    const float dy = Tu1470_Sum4(c, pConsts->m_00) * scale;
    const float dz = Tu1470_Sum4(s, pParams->m_84) * -scale;
    float ux = 1.0f - scale * Tu1470_Sum4(c, pConsts->m_20);
    float uy = Tu1470_Sum4(s, pConsts->m_30) * -scale;
    float uz = Tu1470_Sum4(c, pConsts->m_40) * -scale;
    float vx = Tu1470_Sum4(c, pConsts->m_50) * -scale;
    float vy = Tu1470_Sum4(s, pConsts->m_60) * -scale;
    float vz = 1.0f - Tu1470_Sum4(c, pConsts->m_70) * scale;

    pDisp->x = dx;
    pDisp->y = dy;
    pDisp->z = dz;
    const float ku = Tu1470_RecipLen(sqrtf(ux * ux + uy * uy + uz * uz));
    pTangentU->x = ux * ku;
    pTangentU->y = uy * ku;
    pTangentU->z = uz * ku;
    const float kv = Tu1470_RecipLen(sqrtf(vx * vx + vy * vy + vz * vz));
    vx *= kv;
    vy *= kv;
    vz *= kv;
    pTangentV->x = vx;
    pTangentV->y = vy;
    pTangentV->z = vz;
    ux = pTangentU->x;   // reloaded from memory in the image
    uy = pTangentU->y;
    uz = pTangentU->z;
    pNormal->x = vy * uz - vz * uy;
    pNormal->y = vz * ux - vx * uz;
    pNormal->z = vx * uy - vy * ux;

    float weight = (float)((c[0] * 0.5 + 0.5) * pParams->m_34[0] + (c[1] * 0.5 + 0.5) * pParams->m_34[1] +
                           (c[2] * 0.5 + 0.5) * pParams->m_34[2] + (c[3] * 0.5 + 0.5) * pParams->m_34[3]);
    *pWeight = weight;
    if (0.0f > weight)
        weight = 0.0f;
    else if (weight > 1.0f)
        weight = 1.0f;
    *pWeight = weight;
}

// Empty; their arguments are UNRESOLVED (no callers).
// @func 0x00c638e0
void sub_0c638e0() {}
// @func 0x00c638f0
void sub_0c638f0() {}
// @func 0x00c63900
void sub_0c63900() {}
// @func 0x00c63910
void sub_0c63910() {}

// ---------------------------------------------------------------------------------------------
// Packing and unpacking
// ---------------------------------------------------------------------------------------------
// @func 0x00c63920
// Unit normal from x and z in 16:16 signed fractions; y = sqrt(1 - z*z - x*x), not clamped.
void sub_0c63920(uint32_t packed, float* pX, float* pY, float* pZ)
{
    *pX = (float)(int16_t)packed * 3.05175781e-05f;   // 1 / 32768
    const float z = (float)((int32_t)packed >> 16) * 3.05175781e-05f;
    *pZ = z;
    const float x = *pX;
    *pY = sqrtf(1.0f - (z * z + x * x));
}

// @func 0x00c63970
// Negative values are not clamped (the low byte of the integer is returned).
uint8_t sub_0c63970(float x)
{
    const float v = x * 255.0f;
    return (uint8_t)(int32_t)(255.0f < v ? 255.0f : v);
}

// @func 0x00c63990
uint16_t sub_0c63990(uint32_t bits)
{
    return Tu1470_Half(bits);
}

// @func 0x00c639e0
// Three floats (read as bits) to three halves.
void sub_0c639e0(const uint32_t* pBits, uint16_t* pOut)
{
    pOut[0] = Tu1470_Half(pBits[0]);
    pOut[1] = Tu1470_Half(pBits[1]);
    pOut[2] = Tu1470_Half(pBits[2]);
}

// @func 0x00c63ac0
// The same from a vector, loaded at once.
void sub_0c63ac0(const Unk_Vec4f* pV, uint16_t* pOut)
{
    const __m128i v = _mm_loadu_si128((const __m128i*)pV);
    pOut[0] = Tu1470_Half((uint32_t)_mm_cvtsi128_si32(v));
    pOut[1] = Tu1470_Half((uint32_t)_mm_extract_epi32(v, 1));
    pOut[2] = Tu1470_Half((uint32_t)_mm_extract_epi32(v, 2));
}

// @func 0x00c63ba0
uint32_t sub_0c63ba0(float x, float y, float z)
{
    return Tu1470_Pack(x, y, z);
}

// @func 0x00c63c30
// The same with the three floats in one structure, passed by value (xmm0 x and y, xmm1 z).
uint32_t sub_0c63c30(Unk_T1470Float3 v)
{
    return Tu1470_Pack(v.x, v.y, v.z);
}

// Signed fields of the first two 11-bit components, over 1024.
static inline float Tu1470_UnpackX(uint32_t packed) { return (float)((int32_t)(packed << 21) >> 21) * 0.0009765625f; }
static inline float Tu1470_UnpackY(uint32_t packed) { return (float)((int32_t)(packed << 10) >> 21) * 0.0009765625f; }

// @func 0x00c63cd0
// Unpacks x and y only; z is set to 0, and the rounding of the packer is not undone.
void sub_0c63cd0(uint32_t packed, float* pX, float* pY, float* pZ)
{
    *pX = Tu1470_UnpackX(packed);
    *pY = Tu1470_UnpackY(packed);
    *pZ = 0.0f;
}

// Sign extension of the 11-bit and 10-bit fields, indexed by the sign bit.  [V] .data
uint32_t g_153d8c8[2] = { 0, 0xfffff800 };
uint32_t g_153d8d0[2] = { 0, 0xfffffc00 };

// @func 0x00c63d10
// Unpacks all three components (over 1023 and 511); w = 1.
Unk_Vec4 sub_0c63d10(uint32_t packed)
{
    const uint32_t x = packed & 0x7ff;
    const uint32_t y = (packed >> 11) & 0x7ff;
    const uint32_t z = packed >> 22;
    return Unk_Vec4(_mm_setr_ps((float)(int32_t)(x | g_153d8c8[x >> 10]) / 1023.0f,
                                (float)(int32_t)(y | g_153d8c8[y >> 10]) / 1023.0f,
                                (float)(int32_t)(z | g_153d8d0[packed >> 31]) / 511.0f, 1.0f));
}

// @func 0x00c63d90
uint8_t sub_0c63d90(const float* pV)
{
    return Tu1470_Byte(*pV * 255.0f);
}

// @func 0x00c63dc0
// Inverse of sub_0c63d90.  The argument may have been a byte (INFERRED): the code converts all 32 bits.
float sub_0c63dc0(int32_t v)
{
    return (float)v / 255.0f;
}

// ---------------------------------------------------------------------------------------------
// Water vertex
// ---------------------------------------------------------------------------------------------
static inline Unk_T1470Float3 Tu1470_Normalize(float x, float y, float z)
{
    const float k = Tu1470_RecipLen(sqrtf(x * x + y * y + z * z));
    const Unk_T1470Float3 r = { x * k, y * k, z * k };
    return r;
}

// @func 0x00c63dd0
// Packs a vertex.  The tangent is the unit vector of normal x (0, 0, 1); the third, fourth and
// seventh arguments are not read (UNRESOLVED, typed as pointers).  The first two colour channels are
// mapped from -1..1 to 0..1, the other two are stored as they are.
void sub_0c63dd0(const uint32_t* pPos, const Unk_T1470Float3* pNormal, const void* /*unread*/, const void* /*unread*/,
                 const float* pColor, const uint32_t* pTexCoord, const void* /*unread*/, Unk_T1470Vertex* pOut)
{
    pOut->m_pos[2] = pPos[2];
    pOut->m_pos[0] = pPos[0];
    pOut->m_pos[1] = pPos[1];

    const float nx = pNormal->x;
    const float ny = pNormal->y;
    const float nz = pNormal->z;
    const Unk_T1470Float3 n = Tu1470_Normalize(nx, ny, nz);
    pOut->m_normal = Tu1470_Pack(n.x, n.y, n.z);
    const Unk_T1470Float3 t = Tu1470_Normalize(ny - nz * 0.0f, nz * 0.0f - nx, nx * 0.0f - ny * 0.0f);
    pOut->m_tangent = Tu1470_Pack(t.x, t.y, t.z);

    const __m128 color = _mm_loadu_ps(pColor);
    pOut->m_color[0] = Tu1470_Byte((color[0] * 0.5f + 0.5f) * 255.0f);
    pOut->m_color[1] = Tu1470_Byte((color[1] * 0.5f + 0.5f) * 255.0f);
    pOut->m_color[2] = Tu1470_Byte(color[2] * 255.0f);
    pOut->m_color[3] = Tu1470_Byte(color[3] * 255.0f);
    pOut->m_0c[0] = pTexCoord[0];
    pOut->m_0c[1] = pTexCoord[1];
}

// @func 0x00c64060
// Position, normal and colour only; the colour is stored without the mapping of sub_0c63dd0.
void sub_0c64060(const uint32_t* pPos, const Unk_T1470Float3* pNormal, const float* pColor, Unk_T1470Vertex* pOut)
{
    pOut->m_pos[2] = pPos[2];
    pOut->m_pos[0] = pPos[0];
    pOut->m_pos[1] = pPos[1];
    const Unk_T1470Float3 n = Tu1470_Normalize(pNormal->x, pNormal->y, pNormal->z);
    pOut->m_normal = Tu1470_Pack(n.x, n.y, n.z);

    const __m128 color = _mm_loadu_ps(pColor);
    pOut->m_color[0] = Tu1470_Byte(color[0] * 255.0f);
    pOut->m_color[1] = Tu1470_Byte(color[1] * 255.0f);
    pOut->m_color[2] = Tu1470_Byte(color[2] * 255.0f);
    pOut->m_color[3] = Tu1470_Byte(color[3] * 255.0f);
}

// @func 0x00c64200
// Unpacks position, normal (x and y as in sub_0c63cd0, z = 0) and colour.
void sub_0c64200(const Unk_T1470Vertex* pVertex, uint32_t* pPos, Unk_T1470Float3* pNormal, float* pColor)
{
    pPos[2] = pVertex->m_pos[2];
    pPos[0] = pVertex->m_pos[0];
    pPos[1] = pVertex->m_pos[1];
    const uint32_t packed = pVertex->m_normal;
    pNormal->x = Tu1470_UnpackX(packed);
    pNormal->y = Tu1470_UnpackY(packed);
    pNormal->z = 0.0f;
    const uint8_t* c = pVertex->m_color;
    _mm_storeu_ps(pColor, _mm_setr_ps(c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, c[3] / 255.0f));
}

// Empty; their arguments are UNRESOLVED (no callers).
// @func 0x00c642a0
void sub_0c642a0() {}
// @func 0x00c642b0
void sub_0c642b0() {}
// @func 0x00c642c0
void sub_0c642c0() {}
// @func 0x00c642d0
void sub_0c642d0() {}

// ---------------------------------------------------------------------------------------------
// Debug output
// ---------------------------------------------------------------------------------------------
// @func 0x00c642e0
// INFERRED: the second argument.  The first printf has a %d whose register (esi) is not set in the
// function, so it is either a forwarded argument or a missing one in the original.
void sub_0c642e0(const GridParams* p, int32_t index)
{
    printf("GridParams: %d\n", index);
    printf("        enable: %s\n", p->enable ? "yes" : "no");
    printf("          side: %d\n", p->side);
    printf("     gridSizeX: %f\n", p->gridSizeX);
    printf("     gridSizeZ: %f\n", p->gridSizeZ);
    printf("     dispScale: %f\n", p->dispScale);
    printf("   dispFoamMin: %f\n", p->dispFoamMin);
    printf("   dispFoamMax: %f\n", p->dispFoamMax);
    printf("  dispFoamBias: %f\n", p->dispFoamBias);
    printf("       useFade: %s\n", p->useFade ? "yes" : "no");
    printf("     fadeStart: %f\n", p->fadeStart);
    printf("       fadeEnd: %f\n", p->fadeEnd);
    printf("      bbox min: %5.3f %5.3f %5.3f\n", p->bboxMin[0], p->bboxMin[1], p->bboxMin[2]);
    printf("      bbox max: %5.3f %5.3f %5.3f\n", p->bboxMax[0], p->bboxMax[1], p->bboxMax[2]);
    printf("        offset: %5.3f %5.3f %5.3f\n", p->offset[0], p->offset[1], p->offset[2]);
}

// @func 0x00c64490
void sub_0c64490(const GerstnerParams* p)
{
    puts("GerstnerParams");
    printf("        enable: %s\n", p->enable ? "yes" : "no");
    printf("     amplitude: %5.3f %5.3f %5.3f %5.3f\n", p->amplitude[0], p->amplitude[1], p->amplitude[2],
           p->amplitude[3]);
    printf("     frequency: %5.3f %5.3f %5.3f %5.3f\n", p->frequency[0], p->frequency[1], p->frequency[2],
           p->frequency[3]);
    printf("         angle: %5.3f %5.3f %5.3f %5.3f\n", p->angle[0], p->angle[1], p->angle[2], p->angle[3]);
    printf("     useAmpMod: %d %d %d %d\n", p->useAmpMod[0], p->useAmpMod[1], p->useAmpMod[2], p->useAmpMod[3]);
    printf("  ampFrequency: %5.3f %5.3f %5.3f %5.3f\n", p->ampFrequency[0], p->ampFrequency[1], p->ampFrequency[2],
           p->ampFrequency[3]);
    printf("     ampOffset: %5.3f %5.3f %5.3f %5.3f\n", p->ampOffset[0], p->ampOffset[1], p->ampOffset[2],
           p->ampOffset[3]);
    printf("       ampBias: %5.3f %5.3f %5.3f %5.3f\n", p->ampBias[0], p->ampBias[1], p->ampBias[2], p->ampBias[3]);
}

// @func 0x00c64610
// Returns 0; type and arguments UNRESOLVED (no callers).
int32_t sub_0c64610()
{
    return 0;
}

// @func 0x00c64620
void sub_0c64620() {}
