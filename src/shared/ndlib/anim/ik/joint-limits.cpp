// shared/src/ndlib/anim/ik/joint-limits.cpp (TU 1131, 0xa12050..0xa16169, 24 functions).
// Reconstruction by o55-ndanim-8.  Path from the assert strings ('...anim/ik/joint-limits.cpp').
//
// Joint limits of a character: a DC symbol (Unk_ScriptPointer) names an array of 0x48-byte
// constraint definitions; Init builds one 0x90-byte entry per definition through the three
// SetupJointConstraint* builders [N].  ApplyJointLimit [N] clamps one joint of a chain against an
// entry's limit data (entry +0x10).  A joint->limit map (two int16 arrays, used by the jacobian IK
// in jacobian-ik.cpp) applies the limits of a whole chain.  The twist helpers return twice the
// atan2 of the z/w parts of a quaternion product a * conj(b).
//
// Names with image evidence: ApplyJointLimit, SetupJointConstraintAnim,
// SetupJointConstraintConePoints, SetupJointConstraintEllipticalCone (assert function names).
// Other names are placeholders; roles are INFERRED.
//
// Not reconstructed (see the report): SetupJointConstraintAnim (6565 bytes),
// SetupJointConstraintConePoints (1774), SetupJointConstraintEllipticalCone (501),
// sub_0a14900 (2377), sub_0a15250 (641, AnimateJoints-based pose evaluation) and
// ApplyJointLimit (2185).  They are declared below because Init and the map walk call them.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/state-script.h"     // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/ndlib-io.h"         // sub_00fad40
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[])
#include "unk/anim-layer.h"       // sub_0a12350 declaration

// @func 0x00a12050 sym=_ZL11sub_0a12050PcmPKcz
// @func 0x00a12110 sym=_ZL11sub_0a12110PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a12050, sub_0a12110)

// ---- file-local layouts (only this TU touches them so far; jacobian-ik.cpp, TU 1129, will
// share Unk_JointLimitMap when it is reconstructed) ----

// Limit data of one joint, 0x80 bytes (the chain-side array 0xa19910 uses a 0x80 stride).
struct Unk_JointLimitData
{
    uint8_t pad_00[0x40];
    void*   m_ptrs[5];   // +0x40 [V 0xa12374..0xa123f4] relocated pointers (+0x48 read by ApplyJointLimit)
    int32_t m_type;      // +0x68 [V 0xa15810] 0 = no limit
    float   m_6c;        // +0x6c [V 0xa15844]
    uint8_t pad_70[0x10];
};

// One limit entry, 0x90 bytes; the constructor (0xa12230) zeroes it.
struct Unk_JointLimitEntry
{
    Unk_JointLimitEntry();

    uint8_t            pad_00[0x10];
    Unk_JointLimitData m_data;   // +0x10 [V 0xa15765]
};

// One 0x48-byte constraint definition of the DC array (data +0x08; count at data +0x00).
struct Unk_JointLimitDef;
struct Unk_JointLimitDefs
{
    int32_t            m_count;   // +0x00 [V 0xa124f6]
    uint32_t           pad_04;
    Unk_JointLimitDef* m_pDefs;   // +0x08 [V 0xa125db]
};

struct Unk_JointChain;

class Unk_JointLimits
{
public:
    Unk_JointLimits();                                    // 0xa12320
    bool Init(Process* pOwner, StringId32 defsName);      // 0xa12440

    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x00 [V 0xa1246a] owner +0x78 (handle record)
    uint32_t              m_ownerId;     // +0x08 [V 0xa1246d] owner +0x8c (unique id)
    uint32_t              pad_0c;
    Unk_ScriptPointer     m_defs;        // +0x10 [V 0xa12492] DC symbol of the definitions
    Unk_JointLimitEntry*  m_pEntries;    // +0x28 [V 0xa12582]
    int32_t               m_numEntries;  // +0x30 [V 0xa12524]
};

// Joint -> limit-entry map: m_joints[i] is a chain joint, m_limits[i] its entry (< 0 = none).
struct Unk_JointLimitMap
{
    int16_t* m_joints;   // +0x00 [V 0xa15725]
    int16_t* m_limits;   // +0x08 [V 0xa15705]
    int32_t  m_count;    // +0x10 [V 0xa12277]
};

// Defined in this TU, not reconstructed.  The third ApplyJointLimit argument is never read
// (the in-TU callers leave rdx undefined, 0xa19910 passes 0); its type is UNRESOLVED.
void ApplyJointLimit(Unk_JointChain* pJoints, Unk_JointLimitData* ikData, int unused, int joint,
                     void* pScratch);
bool SetupJointConstraintAnim(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                              Unk_JointLimitDef* pDef);
bool SetupJointConstraintConePoints(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                                    Unk_JointLimitDef* pDef);
bool SetupJointConstraintEllipticalCone(Unk_JointLimits* pLimits, Unk_JointLimitEntry* pEntry,
                                        Unk_JointLimitDef* pDef);

// @func 0x00a12230
Unk_JointLimitEntry::Unk_JointLimitEntry()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x00a12250
// Unk_JointLimitMap constructor (inlined form: both arrays NULL, count 0).
void sub_0a12250(Unk_JointLimitMap* pMap)
{
    pMap->m_joints = NULL;
    pMap->m_limits = NULL;
    pMap->m_count = 0;
}

// @func 0x00a12260
void sub_0a12260(Unk_JointLimitMap* pMap, int count)
{
    pMap->m_count = count;
    pMap->m_joints = new int16_t[count];
    pMap->m_limits = new int16_t[count];
}

// @func 0x00a122a0
void sub_0a122a0(Unk_JointLimitMap* pMap)
{
    if (pMap->m_joints)
        sub_0c81070(pMap->m_joints);
    if (pMap->m_limits)
        sub_0c81070(pMap->m_limits);
    pMap->m_joints = NULL;
    pMap->m_limits = NULL;
    pMap->m_count = 0;
}

// @func 0x00a122e0
void sub_0a122e0(Unk_JointLimitMap* pMap, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)pMap->m_joints;
    if (q < (char*)hi && q >= (char*)lo && q)
        pMap->m_joints = (int16_t*)(q + delta);
    q = (char*)pMap->m_limits;
    if (q < (char*)hi && q >= (char*)lo && q)
        pMap->m_limits = (int16_t*)(q + delta);
}

// @func 0x00a12320
Unk_JointLimits::Unk_JointLimits()
{
    m_pOwnerRec = NULL;
    m_ownerId = 0;
    m_defs.m_ptr = NULL;
    m_defs.m_loadCount = -1;
    m_defs.m_id = 0;
    m_defs.m_pInfo = NULL;
    m_pEntries = NULL;
}

// @func 0x00a12350
// Relocates the five pointers of every entry, then the entry array itself.
void sub_0a12350(void* pJointLimits, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointLimits* self = (Unk_JointLimits*)pJointLimits;
    for (int64_t i = 0; i < self->m_numEntries; i++) {
        for (int k = 0; k < 5; k++) {
            char* q = (char*)self->m_pEntries[i].m_data.m_ptrs[k];
            if (q < (char*)hi && q >= (char*)lo && q)
                self->m_pEntries[i].m_data.m_ptrs[k] = q + delta;
        }
    }
    char* q = (char*)self->m_pEntries;
    if (q < (char*)hi && q >= (char*)lo && q)
        self->m_pEntries = (Unk_JointLimitEntry*)(q + delta);
}

// @func 0x00a12440
// Records the owner's handle, looks the definitions up (when a name is given), allocates one
// entry per definition and lets the first matching builder set it up.  Returns false when the
// symbol is missing or empty.  The previous entry array is freed at the end.
bool Unk_JointLimits::Init(Process* pOwner, StringId32 defsName)
{
    m_pOwnerRec = pOwner ? pOwner->m_pHandle : NULL;
    m_ownerId = pOwner ? pOwner->field_8c : 0;
    if (defsName != 0) {
        Unk_ScriptPointer p;
        p.m_ptr = NULL;
        p.m_loadCount = -1;
        p.m_id = defsName;
        p.m_pInfo = NULL;
        sub_002e8f0(&p);
        m_defs = p;
    }
    if (Unk_ScriptPointerGet(&m_defs) == NULL)
        return false;
    if (((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_count == 0)
        return false;

    Unk_JointLimitEntry* pOld = m_pEntries;
    int32_t n = ((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_count;
    m_numEntries = n;
    m_pEntries = new Unk_JointLimitEntry[n];
    memset(m_pEntries, 0, sizeof(Unk_JointLimitEntry) * n);
    for (int64_t i = 0; i < m_numEntries; i++) {
        Unk_JointLimitEntry* pEntry = &m_pEntries[i];
        Unk_JointLimitDef* pDef =
            (Unk_JointLimitDef*)((uint8_t*)((Unk_JointLimitDefs*)sub_00fad40(&m_defs))->m_pDefs + i * 0x48);
        if (!SetupJointConstraintAnim(this, pEntry, pDef) &&
            !SetupJointConstraintConePoints(this, pEntry, pDef))
            SetupJointConstraintEllipticalCone(this, pEntry, pDef);
    }
    if (pOld)
        sub_0c81070(pOld);
    return true;
}

// ---- twist angle helpers ----

// 2 * atan2(r.z, r.w) of r = a * conj(b), the product written out as in the original
// (accumulated from zero, w term first).
static inline __m128 JointLimits_Conj(__m128 b)
{
    return _mm_xor_ps(b, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
}
static inline float JointLimits_Twist(__m128 a, __m128 bc, __m128 zero)
{
    __m128 nb = _mm_sub_ps(_mm_setzero_ps(), bc);
    __m128 s1 = _mm_shuffle_ps(bc, nb, 0x1b);
    __m128 s2 = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(nb, bc, 9)), 1));
    __m128 s3 = _mm_permute_ps(_mm_blend_ps(nb, bc, 0xa), 0xb1);
    __m128 r = _mm_add_ps(_mm_mul_ps(bc, UnkV_Splat3(a)), zero);
    r = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat0(a), s1));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(a), s2), r);
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(a), s3), r);
    float t = atan2f(_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(r), 1))),
                     _mm_cvtss_f32(_mm_permute_ps(r, 0xe7)));
    return t + t;
}
// fmodf into (-2pi, 2pi), then into [-pi, pi].
static inline float JointLimits_Wrap(float a)
{
    a = fmodf(a, 6.28318548f);
    if (-3.14159274f > a)
        a += 6.28318548f;
    else if (a > 3.14159274f)
        a += -6.28318548f;
    return a;
}

// @func 0x00a154e0
// Twist of a and of b relative to `ref`, wrapped; returns their midpoint and half spread.
void sub_0a154e0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& ref, float* pMid,
                 float* pHalfRange)
{
    __m128 rc = JointLimits_Conj(_mm_loadu_ps((const float*)&ref));
    float ta = JointLimits_Twist(_mm_loadu_ps((const float*)&a), rc, _mm_setzero_ps());
    float tb = JointLimits_Twist(_mm_loadu_ps((const float*)&b), rc, _mm_setzero_ps());
    ta = JointLimits_Wrap(ta);
    tb = JointLimits_Wrap(tb);
    float hi = ta > tb ? ta : tb;
    float lo = tb < ta ? tb : ta;
    *pMid = (hi + lo) * 0.5f;
    *pHalfRange = (hi - lo) * 0.5f;
}

// @func 0x00a156b0
// UNRESOLVED: returns 0; no caller or table reference, so the owner and parameters are unknown.
int32_t sub_0a156b0()
{
    return 0;
}

// @func 0x00a156c0
// Number of entries (no caller in the image).
int32_t sub_0a156c0(const Unk_JointLimits* self)
{
    return self->m_numEntries;
}

// @func 0x00a156d0
// Entry `index` (no caller in the image).
Unk_JointLimitEntry* sub_0a156d0(Unk_JointLimits* self, int index)
{
    return &self->m_pEntries[index];
}

// @func 0x00a156e0
// Applies the limit of every mapped joint of the chain.
void sub_0a156e0(Unk_JointLimits* self, Unk_JointChain* pChain, const Unk_JointLimitMap* pMap)
{
    for (int64_t i = 0; i < pMap->m_count; i++) {
        int64_t limit = pMap->m_limits[i];
        if (limit >= 0) {
            int unused;   // UNRESOLVED: never read by ApplyJointLimit; the original leaves rdx undefined
            ApplyJointLimit(pChain, &self->m_pEntries[limit].m_data, unused, pMap->m_joints[i], NULL);
        }
    }
}

// @func 0x00a15750
// Applies entry `index` to `joint` of the chain (no caller in the image).
void sub_0a15750(Unk_JointLimits* self, Unk_JointChain* pChain, int joint, int index)
{
    int unused;   // UNRESOLVED: see sub_0a156e0
    ApplyJointLimit(pChain, &self->m_pEntries[index].m_data, unused, joint, NULL);
}

// @func 0x00a16010
// Twist of a relative to b minus `offset`, wrapped into (-pi, pi] (no caller in the image).
float sub_0a16010(const Unk_Vec4& a, const Unk_Vec4& b, float offset)
{
    __m128 bc = JointLimits_Conj(_mm_loadu_ps((const float*)&b));
    float t = JointLimits_Twist(_mm_loadu_ps((const float*)&a), bc, _mm_setzero_ps()) - offset;
    t = t <= -3.14159274f ? t + 6.28318548f : t;
    t = 3.14159274f < t ? t + -6.28318548f : t;
    return t;
}

// @func 0x00a160e0
// Twist of a relative to b (no caller in the image).
float sub_0a160e0(const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 bc = JointLimits_Conj(_mm_loadu_ps((const float*)&b));
    return JointLimits_Twist(_mm_loadu_ps((const float*)&a), bc, _mm_setzero_ps());
}
