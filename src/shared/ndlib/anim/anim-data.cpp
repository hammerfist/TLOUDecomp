// shared/src/ndlib/anim/anim-data.cpp (TU 1079, 0x9c6f10..0x9c7c21, 19 functions).
// Reconstruction by o55-ndanim-1.  Path from the assert strings.
//
// One animation data slot (Unk_AnimData, 0x200 bytes, unk/anim-layer.h): constructor,
// reset, initialisation from a skeleton description, state bytes, relocation, and the
// scaled object transform (+0xb0) set from a matrix or a locator.  StartUp fills the
// identity bone-matrix table g_1716430.
//
// Names with image evidence: StartUp (assert function name); the assert texts name the
// global g_pIdentityBoneMats and the locals bytesNeeded / bytesAvail.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // Locator
#include "unk/startup.h"          // sub_0c7d010, sub_0c812c0, Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/anim-layer.h"       // Unk_AnimData

#define ANIM_DATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-data.cpp"

static_assert(offsetof(Unk_AnimData, m_28) == 0x28, "layout");
static_assert(offsetof(Unk_AnimData, m_scale) == 0x60, "layout");
static_assert(offsetof(Unk_AnimData, m_xform) == 0xb0, "layout");
static_assert(offsetof(Unk_AnimData, m_pBound) == 0xf0, "layout");
static_assert(offsetof(Unk_AnimData, m_148) == 0x148, "layout");
static_assert(offsetof(Unk_AnimData, m_180) == 0x180, "layout");
static_assert(sizeof(Unk_AnimData) == 0x200, "size");

// @func 0x009c6f10 sym=_ZL11sub_09c6f10PcmPKcz
// @func 0x009c6fd0 sym=_ZL11sub_09c6fd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c6f10, sub_09c6fd0)

// 3x4 bone matrix (three rows), 0x30 bytes.  INFERRED type.
struct Unk_BoneMat34
{
    Unk_Vec4 row[3];
};

// Identity bone matrices; the assert text calls it g_pIdentityBoneMats.
extern Unk_BoneMat34* g_1716430;

// Row r of a scale/transform product: r.z*b2 + (r.x*b0 + r.y*b1) (the w lane of r is
// not used).  Operation order as inlined in 0x9c7490 / 0x9c7910 / 0x9c7a90.
static inline __m128 AnimData_MulRow(__m128 r, const Unk_Mat44& b)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(b.row[0].m, UnkV_Splat0(r)),
                           _mm_mul_ps(b.row[1].m, UnkV_Splat1(r)));
    return _mm_add_ps(_mm_mul_ps(b.row[2].m, UnkV_Splat2(r)), xy);
}

// diag(s.x, s.y, s.z, s.w) * b, the last row adding b's translation row.
static inline void AnimData_ScaleMul(Unk_Mat44& out, __m128 s, const Unk_Mat44& b)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 s0 = _mm_blend_ps(zero, s, 1);
    __m128 s1 = _mm_blend_ps(zero, s, 2);
    __m128 s2 = _mm_blend_ps(zero, s, 4);
    __m128 s3 = _mm_blend_ps(zero, s, 8);
    __m128 r0 = AnimData_MulRow(s0, b);
    __m128 r1 = AnimData_MulRow(s1, b);
    __m128 r2 = AnimData_MulRow(s2, b);
    __m128 r3 = _mm_add_ps(AnimData_MulRow(s3, b), b.row[3].m);
    out.row[0].m = r0;
    out.row[1].m = r1;
    out.row[2].m = r2;
    out.row[3].m = r3;
}

// @func 0x009c70f0
// Allocates 225 3x4 matrices from memory-map context 5 and sets each to identity.
void StartUp()
{
    const uint64_t bytesNeeded = 225 * sizeof(Unk_BoneMat34);
    const uint64_t bytesAvail = sub_0c7d010(0x37);
    RECON_ASSERT(bytesNeeded <= bytesAvail, "bytesNeeded <= bytesAvail", ANIM_DATA_FILE, "StartUp", 0x21);

    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    g_1716430 = (Unk_BoneMat34*)sub_0c812c0(bytesNeeded, &ctx, 0x10);
    RECON_ASSERT(g_1716430, "g_pIdentityBoneMats", ANIM_DATA_FILE, "StartUp", 0x23);

    for (int i = 0; i < 225; i++) {
        g_1716430[i].row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        g_1716430[i].row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        g_1716430[i].row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    }
}

// @func 0x009c71f0
// Members first (+0x28 cleared by sub_09f64e0, owner handle zeroed), then Reset inline.
Unk_AnimData::Unk_AnimData()
    : m_hOwnerRec(NULL), m_hOwnerId(0)
{
    Reset();
}

// @func 0x009c7350
void Unk_AnimData::Reset()
{
    m_flags = 0x78;
    __builtin_memset(&m_state, 0, sizeof(m_state));
    m_08 = 1.0f;
    m_10 = NULL;
    m_scale = 1.0f;
    m_80 = -1;
    m_90 = -1;
    m_pBound = NULL;
    m_28 = Unk_AnimDataSub28();
    SetMode(2);
    m_xform.row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    m_xform.row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m_xform.row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m_xform.row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __builtin_memset(&m_f8, 0, sizeof(m_f8));
    __builtin_memset(&m_128, 0, sizeof(m_128));
    m_138 = 0;
    m_13c = 1.0f;
    m_160 = 0;
    m_pJointLimits = NULL;
    m_178 = 0;
    __builtin_memset(&m_118, 0, sizeof(m_118));
    __builtin_memset(&m_148, 0, sizeof(m_148));
}

// @func 0x009c7490
// Takes the skeleton pointers from pInfo, initialises +0x28, allocates the bound record
// (empty box, sphere at the transform's translation) and sets m_xform = scale * xform.
void Unk_AnimData::Init(const Unk_AnimSkelInfo* pInfo, const Unk_Mat44* pXform, uint32_t mode)
{
    m_50 = pInfo->m_30;
    m_20 = pInfo->m_28;
    sub_09f6500(&m_28, m_20, pXform, mode);
    m_88 = pInfo->m_40;
    m_58 = pInfo->m_38;
    m_scale = 1.0f;
    m_pSkelInfo = pInfo;
    m_98 = 0;

    Unk_AnimBoundInfo* pBound = (Unk_AnimBoundInfo*)sub_0c81090(sizeof(Unk_AnimBoundInfo), 0x10);
    pBound->m_min.m = _mm_set1_ps(3.40282347e+38f);
    pBound->m_max.m = _mm_set1_ps(-3.40282347e+38f);
    m_pBound = pBound;
    m_pBound->m_sphere.m = _mm_blend_ps(_mm_setzero_ps(), pXform->row[3].m, 7);

    m_140 = 0xffff;
    m_142 = 0xffff;
    m_168 = 0xfffe;

    const float s = m_scale;
    AnimData_ScaleMul(m_xform, _mm_setr_ps(s, s, s, 1.0f), *pXform);
}

// @func 0x009c7650
// Writes the mode and the four state bytes for it; unknown modes behave as mode 2.
void Unk_AnimData::SetMode(uint32_t mode)
{
    switch (mode) {
    case 0:
        m_mode = 0;
        SetStateA(0, 0);
        SetStateB(0, 0);
        SetStateA(1, 2);
        SetStateB(1, 5);
        break;
    case 1:
        m_mode = 1;
        SetStateA(0, 0);
        SetStateB(0, 2);
        SetStateA(1, 2);
        SetStateB(1, 5);
        break;
    case 3:
        m_mode = 3;
        SetStateA(0, 1);
        SetStateB(0, 3);
        SetStateA(1, 2);
        SetStateB(1, 5);
        break;
    case 2:
        m_mode = 2;
        SetStateA(0, 1);
        SetStateB(0, 5);
        SetStateA(1, 0);
        SetStateB(1, 0);
        break;
    default:
        // INFERRED: same code as case 2 (one block in the image, but the jump table has
        // a separate entry for 2, so the source has four cases plus a default).
        m_mode = 2;
        SetStateA(0, 1);
        SetStateB(0, 5);
        SetStateA(1, 0);
        SetStateB(1, 0);
        break;
    }
}

// @func 0x009c7750
void Unk_AnimData::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q;

    q = (char*)m_10;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_10 = q + delta;

    sub_09f6920(&m_28, delta, lo, hi);

    q = (char*)m_pBound;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pBound = (Unk_AnimBoundInfo*)(q + delta);

    q = (char*)m_f8.m_p;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_f8.m_p = q + delta;

    q = (char*)m_148.m_p;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_148.m_p = q + delta;

    if (m_pJointLimits) {
        sub_0a12350(m_pJointLimits, delta, lo, hi);
        q = (char*)m_pJointLimits;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_pJointLimits = q + delta;
    }

    q = (char*)m_180;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_180 = q + delta;
}

// @func 0x009c7860
void Unk_AnimData::SetStateA(uint32_t i, uint32_t v)
{
    if (m_state.m_a[i] != v)
        m_state.m_a[i] = (uint8_t)v;
}

// @func 0x009c7870
void Unk_AnimData::SetStateB(uint32_t i, uint32_t v)
{
    if (m_state.m_b[i] != v)
        m_state.m_b[i] = (uint8_t)v;
}

// @func 0x009c7880
uint32_t Unk_AnimData::GetStateA(uint32_t i) const
{
    return m_state.m_a[i];
}

// @func 0x009c7890
uint32_t Unk_AnimData::GetStateB(uint32_t i) const
{
    return m_state.m_b[i];
}

// @func 0x009c78a0
// Index of the joint with this id in the skeleton's id table, or -1.
int16_t Unk_AnimData::FindJointIndex(uint32_t jointId) const
{
    return sub_09de540(m_pSkelInfo->m_38, m_pSkelInfo->m_numJoints, jointId);
}

// @func 0x009c78c0
uint32_t Unk_AnimData::GetNumJoints() const
{
    return m_pSkelInfo->m_numJoints;
}

// @func 0x009c78d0
void Unk_AnimData::SetTransform(const Unk_Mat44& m)
{
    m_xform = m;
}

// @func 0x009c7910
// m_xform = diag(scale, scale, scale, 1) * matrix(loc.m_rot, loc.m_pos).
void Unk_AnimData::SetLocator(const Locator& loc)
{
    // Rotation rows from the quaternion (x, y, z, w); lane shuffles 9 = (y,z,x,x),
    // 0x12 = (z,x,y,x).
    const __m128 q = loc.m_rot.m;
    const __m128 zero = _mm_setzero_ps();
    __m128 q2 = _mm_add_ps(q, q);
    __m128 qyzx = _mm_permute_ps(q, 0x09);
    __m128 qzxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 sum = _mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, w2));
    __m128 dif = _mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, w2));
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 0x09)),
                             _mm_permute_ps(sq, 0x12));
    sum = _mm_blend_ps(sum, zero, 8);
    dif = _mm_blend_ps(dif, zero, 8);
    diag = _mm_blend_ps(diag, zero, 8);

    Unk_Mat44 m;
    m.row[0].m = _mm_blend_ps(_mm_blend_ps(sum, diag, 1), dif, 4);
    m.row[1].m = _mm_blend_ps(_mm_blend_ps(diag, dif, 1), sum, 4);
    m.row[2].m = _mm_blend_ps(_mm_blend_ps(dif, sum, 1), diag, 4);
    m.row[3].m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), loc.m_pos.m, 7);

    __m128 s = _mm_blend_ps(_mm_set1_ps(m_scale), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    AnimData_ScaleMul(m_xform, s, m);
}

// @func 0x009c7a90
// Inverse of SetLocator: removes the scale and splits the matrix into position and
// rotation quaternion (sub_0cd1060).
Locator Unk_AnimData::GetLocator() const
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 w1 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __m128 s = _mm_blend_ps(_mm_set1_ps(1.0f / m_scale), w1, 8);

    Unk_Mat44 m;
    AnimData_ScaleMul(m, s, m_xform);
    m.row[0].m = _mm_blend_ps(m.row[0].m, zero, 8);
    m.row[1].m = _mm_blend_ps(m.row[1].m, zero, 8);
    m.row[2].m = _mm_blend_ps(m.row[2].m, zero, 8);
    m.row[3].m = _mm_blend_ps(m.row[3].m, w1, 8);

    Unk_Vec4 rot;
    sub_0cd1060(&rot, m);
    Locator loc;
    loc.m_rot = rot;
    loc.m_pos = m.row[3];
    return loc;
}

// 0x68-byte record cleared by 0x9c7bf0.  No callers or references found; the record
// type is UNRESOLVED.
struct Unk_AnimData68
{
    uint8_t  m_00;
    bool     m_01;
    bool     m_02;
    uint8_t  pad_03;
    uint32_t m_04;
    uint16_t m_08;
    uint8_t  pad_0a[0x5e];

    void Clear();
};

// @func 0x009c7bf0
// Clears the record and sets bytes +1 and +2.
void Unk_AnimData68::Clear()
{
    __builtin_memset(this, 0, sizeof(*this));
    // Q14: Initialize the adjacent boolean flags together after clearing the record.
    __builtin_memset(reinterpret_cast<uint8_t*>(this) + offsetof(Unk_AnimData68, m_01), 1,
                     sizeof(m_01) + sizeof(m_02));
    m_08 = 0;
    m_04 = 0;
}

// @func 0x009c7c20
// Empty function (no callers or references).  UNRESOLVED role.
void sub_09c7c20()
{
}
