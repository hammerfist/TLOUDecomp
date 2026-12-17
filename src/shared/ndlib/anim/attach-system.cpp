// shared/src/ndlib/anim/attach-system.cpp (TU 1118, 0xa04b70..0xa05e31, 34 functions; 33 here).
// Reconstruction by o55-ndanim-6.  Path from the assert strings (SetPointOffset, SetJoint,
// FindPointIndexById, GetPointSpec, GetLocator, GetAttachPosition, GetDebugName pass this file name).
//
// The attach system (Unk_AttachSystem, unk/anim-layer.h): a fixed array of 0x30-byte attach
// point specs, each an offset locator relative to a joint of the owner's Unk_AnimData.  Points
// are added one at a time (sub_0a05200) or from a DC set (map 0x2a05a814, keyed by set id).
// Lookups by id go through FindPointIndexById, inlined in the "by id" wrappers.
//
// Names with image evidence: SetPointOffset, SetJoint, FindPointIndexById, GetPointSpec,
// GetLocator, GetAttachPosition, GetDebugName (__FUNCTION__ of their asserts); field names from
// the assert expressions.  Everything else is a placeholder.
//
// Left out: 0xa05e30 (a lone `ret` with no references; role UNRESOLVED).
// 0xa04b70 / 0xa04c30 are the TU's copies of the static helpers.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/bound-frame.h"      // Locator, UnkQ_*
#include "unk/anim-layer.h"       // Unk_AttachSystem, Unk_AnimData
#include "unk/gamelib-script.h"   // sub_0a053b0, sub_09f6a80
#include "unk/script.h"           // LookupPointerOrDefault, sub_0bc4820
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/startup.h"          // sub_0c84610, sub_0c84a70

#define ATTACH_SYSTEM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/attach-system.cpp"

static_assert(sizeof(Unk_AttachPointSpec) == 0x30, "layout");
static_assert(sizeof(Unk_AttachSystem) == 0x18, "layout");
static_assert(offsetof(Unk_DcAttachPointDef, m_offset) == 0x10, "layout");

// @func 0x00a04b70 sym=_ZL11sub_0a04b70PcmPKcz
// @func 0x00a04c30 sym=_ZL11sub_0a04c30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a04b70, sub_0a04c30)

// File-local: array allocation through sub_0c810b0(size, align) as a new-expression (the
// constructor loop follows the call in 0xa04e30).  Only this TU uses it in this form.
struct Unk_AttachArrayTag { uint32_t m_align; };
inline void* operator new[](size_t size, Unk_AttachArrayTag tag) { return sub_0c810b0(size, tag.m_align); }

// DC map holding the attach point sets, looked up by name id.  [V 0xa04ec2]
enum { kAttachPointSetMapId = 0x2a05a814 };

static inline uint32_t NumTotalJoints(const Unk_AnimData* pAnimData)
{
    // m_pAnimData->m_jointCache.GetNumTotalJoints(): u16 at +0xc of the object the first word of
    // Unk_AnimData +0x28 points to.  [V 0xa05211]
    return *(const uint16_t*)((const char*)pAnimData->m_28.m_00 + 0xc);
}

static inline const Locator& JointLocator(const Unk_AnimData* pAnimData, int32_t jointIndex)
{
    return *sub_09f6a80((void*)&pAnimData->m_28, jointIndex);
}

static inline Locator MakeNormalizedLocator(__m128 pos, __m128 rot)
{
    return Locator(pos, _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot))));
}

static const Unk_DcAttachPointSet* LookupSet(uint32_t setId)
{
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(kAttachPointSetMapId, NULL);
    return (const Unk_DcAttachPointSet*)sub_0bc4820(pMap, setId);
}

// Appends every point of the set whose joint exists (no capacity check; callers check).
static inline void AddSetPoints(Unk_AttachSystem* pSys, const Unk_DcAttachPointSet* pSet)
{
    for (int64_t i = 0; i < pSet->m_count; ++i) {
        const Unk_DcAttachPointDef& def = pSet->m_pPoints[i];
        int32_t jointIndex = 0;
        if (def.m_jointId != 0) {
            int16_t j = pSys->m_pAnimData->FindJointIndex(def.m_jointId);
            if (j == -1)
                continue;
            jointIndex = j;
        }
        pSys->m_pPoints[pSys->m_pointCount++] = Unk_AttachPointSpec(def.m_id, jointIndex, def.m_offset);
    }
}

// @func 0x00a04d50 sym=_ZN19Unk_AttachPointSpecC2Ev
Unk_AttachPointSpec::Unk_AttachPointSpec()
{
    m_id = 0;
    m_jointIndex = 0;
    m_28 = 0;
}

// @func 0x00a04d60 sym=_ZN19Unk_AttachPointSpecC2Eji
Unk_AttachPointSpec::Unk_AttachPointSpec(uint32_t id, int32_t jointIndex)
{
    m_offset = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    m_id = id;
    m_jointIndex = jointIndex;
    m_28 = 0;
}

// @func 0x00a04d90 sym=_ZN19Unk_AttachPointSpecC2EjiRK7Locator
Unk_AttachPointSpec::Unk_AttachPointSpec(uint32_t id, int32_t jointIndex, const Locator& offset)
{
    m_offset = offset;
    m_id = id;
    m_jointIndex = jointIndex;
    m_28 = 0;
}

// @func 0x00a04db0 sym=_ZN19Unk_AttachPointSpecC2Ej
Unk_AttachPointSpec::Unk_AttachPointSpec(uint32_t id)
{
    m_offset = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    m_id = id;
    m_jointIndex = kInvalidJointIndex;
    m_28 = 0;
}

// @func 0x00a04de0 sym=_ZN19Unk_AttachPointSpecC2EjRK7Locator
Unk_AttachPointSpec::Unk_AttachPointSpec(uint32_t id, const Locator& offset)
{
    m_offset = offset;
    m_id = id;
    m_jointIndex = kInvalidJointIndex;
    m_28 = 0;
}

// @func 0x00a04e10
void sub_0a04e10(Unk_AttachSystem* pSys)
{
    pSys->m_allocCount = 0;
    pSys->m_pointCount = 0;
    pSys->m_pPoints = NULL;
    pSys->m_pAnimData = NULL;
}

// @func 0x00a04e30
void sub_0a04e30(Unk_AttachSystem* pSys, uint32_t count)
{
    pSys->m_allocCount = count;
    Unk_AttachArrayTag tag = { 0x10 };
    pSys->m_pPoints = new (tag) Unk_AttachPointSpec[count];
}

// @func 0x00a04ea0
bool sub_0a04ea0(Unk_AttachSystem* pSys, uint32_t setId, uint32_t extra)
{
    if (pSys->m_pAnimData == NULL)
        return false;
    const Unk_DcAttachPointSet* pSet = LookupSet(setId);
    if (pSet == NULL)
        return false;
    sub_0a04e30(pSys, pSet->m_count + extra);   // inlined
    AddSetPoints(pSys, pSet);
    return true;
}

// @func 0x00a05000
bool sub_0a05000(Unk_AttachSystem* pSys, uint32_t setId)
{
    if (pSys->m_pAnimData == NULL)
        return false;
    const Unk_DcAttachPointSet* pSet = LookupSet(setId);
    if (pSet == NULL)
        return false;
    if ((uint32_t)pSet->m_count > pSys->m_allocCount - pSys->m_pointCount)
        return false;
    AddSetPoints(pSys, pSet);
    return true;
}

// @func 0x00a05120
void sub_0a05120(Unk_AttachSystem* pSys, const Unk_AttachSystem* pOther)
{
    pSys->m_allocCount = pOther->m_allocCount;
    pSys->m_pPoints = NULL;
    if (pSys->m_allocCount != 0) {
        Unk_AttachArrayTag tag = { 0x10 };
        pSys->m_pPoints = new (tag) Unk_AttachPointSpec[pSys->m_allocCount];
        memcpy(pSys->m_pPoints, pOther->m_pPoints, pSys->m_allocCount * sizeof(Unk_AttachPointSpec));
    }
    pSys->m_pointCount = pOther->m_pointCount;
    pSys->m_pAnimData = NULL;
}

// @func 0x00a051c0
void sub_0a051c0(Unk_AttachSystem* pSys, Unk_AnimData* pAnimData)
{
    pSys->m_pAnimData = pAnimData;
}

// @func 0x00a051d0
void sub_0a051d0(Unk_AttachSystem* pSys)
{
    pSys->m_pointCount = 0;
}

// @func 0x00a051e0
void sub_0a051e0(Unk_AttachSystem* pSys, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)pSys->m_pPoints;
    if (q < (char*)hi && q >= (char*)lo && q)
        pSys->m_pPoints = (Unk_AttachPointSpec*)(q + delta);
}

// @func 0x00a05200
void sub_0a05200(Unk_AttachSystem* pSys, const Unk_AttachPointSpec* pSpec)
{
    if (pSpec->m_jointIndex == kInvalidJointIndex
        || (pSys->m_pAnimData && pSpec->m_jointIndex < (int32_t)NumTotalJoints(pSys->m_pAnimData))) {
        if (pSys->m_pointCount < pSys->m_allocCount) {
            pSys->m_pPoints[pSys->m_pointCount++] = *pSpec;
        } else {
            sub_0c84610(6);
            sub_0c84a70("Out of attach points\n");
        }
    }
}

// @func 0x00a05280
void SetPointOffset(Unk_AttachSystem* pSys, Unk_AttachIndex index, const Locator& offset)
{
    RECON_ASSERT(index.GetValue() < pSys->m_allocCount, "attachPointIndex.GetValue() < m_allocCount",
                 ATTACH_SYSTEM_FILE, "SetPointOffset", 0xce);
    pSys->m_pPoints[index.GetValue()].m_offset = offset;
}

// @func 0x00a05300
void SetJoint(Unk_AttachSystem* pSys, Unk_AttachIndex index, int32_t jointIndex)
{
    RECON_ASSERT(index.GetValue() < pSys->m_allocCount, "attachPointIndex.GetValue() < m_allocCount",
                 ATTACH_SYSTEM_FILE, "SetJoint", 0xd5);
    pSys->m_pPoints[index.GetValue()].m_jointIndex = jointIndex;
}

// @func 0x00a05370
bool sub_0a05370(const Unk_AttachSystem* pSys, uint8_t* pOut, int32_t jointIndex)
{
    bool found = false;
    for (uint32_t i = 0; i < pSys->m_pointCount; ++i) {
        if (pSys->m_pPoints[i].m_jointIndex == jointIndex) {
            *pOut = (uint8_t)i;
            found = true;
            break;
        }
    }
    return found;
}

// Declared in unk/gamelib-script.h as (void*, void*, StringId32); pOut receives a u8 index.
// @func 0x00a053b0
bool sub_0a053b0(void* p, void* pOut, StringId32 id)
{
    const Unk_AttachSystem* pSys = (const Unk_AttachSystem*)p;
    bool found = false;
    for (uint32_t i = 0; i < pSys->m_pointCount; ++i) {
        if (pSys->m_pPoints[i].m_id == id) {
            *(uint8_t*)pOut = (uint8_t)i;
            found = true;
            break;
        }
    }
    return found;
}

// @func 0x00a053f0
uint8_t FindPointIndexById(const Unk_AttachSystem* pSys, uint32_t id)
{
    for (uint32_t i = 0; i < pSys->m_pointCount; ++i) {
        if (pSys->m_pPoints[i].m_id == id)
            return (uint8_t)i;
    }
    // The %s argument is "" here (INFERRED: a debug id-to-string helper compiled out).
    RECON_ASSERTF(false, "success", ATTACH_SYSTEM_FILE, "FindPointIndexById", 0x100,
                  "Couldn't find attach id \"%s\"!", "");
    return 0xff;
}

// @func 0x00a05490
const Unk_AttachPointSpec* GetPointSpec(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    RECON_ASSERT(index.GetValue() < pSys->m_allocCount, "attachPointIndex.GetValue() < m_allocCount",
                 ATTACH_SYSTEM_FILE, "GetPointSpec", 0x107);
    return &pSys->m_pPoints[index.GetValue()];
}

// @func 0x00a054f0
bool sub_0a054f0(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    return index.GetValue() < pSys->m_pointCount;
}

// @func 0x00a05500
int32_t sub_0a05500(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    if (index.GetValue() < pSys->m_allocCount)
        return pSys->m_pPoints[index.GetValue()].m_jointIndex;
    return 0;
}

// Index out of range: the root joint's locator (asserting that there is anim data).
// @func 0x00a05520
Locator GetLocator(void* pAttachSystem, Unk_AttachIndex index)
{
    const Unk_AttachSystem* pSys = (const Unk_AttachSystem*)pAttachSystem;
    if (index.GetValue() < pSys->m_allocCount) {
        const Unk_AttachPointSpec& spec = pSys->m_pPoints[index.GetValue()];
        RECON_ASSERT(spec.m_jointIndex == kInvalidJointIndex
                         || (pSys->m_pAnimData && spec.m_jointIndex < (int32_t)NumTotalJoints(pSys->m_pAnimData)),
                     "spec.m_jointIndex == kInvalidJointIndex || (m_pAnimData && (spec.m_jointIndex < m_pAnimData->m_jointCache.GetNumTotalJoints()))",
                     ATTACH_SYSTEM_FILE, "GetLocator", 0x127);
        if (pSys->m_pAnimData == NULL)
            return spec.m_offset;
        const Locator& joint = JointLocator(pSys->m_pAnimData,
                                            spec.m_jointIndex != kInvalidJointIndex ? spec.m_jointIndex : 0);
        __m128 pos = _mm_add_ps(UnkQ_Rotate(joint.m_rot.m, spec.m_offset.m_pos.m), joint.m_pos.m);
        __m128 rot = UnkQ_Mul(joint.m_rot.m, spec.m_offset.m_rot.m);
        return MakeNormalizedLocator(pos, rot);
    }
    RECON_ASSERT(pSys->m_pAnimData, "m_pAnimData", ATTACH_SYSTEM_FILE, "GetLocator", 0x136);
    const Locator& root = JointLocator(pSys->m_pAnimData, 0);
    return MakeNormalizedLocator(root.m_pos.m, root.m_rot.m);
}

// @func 0x00a05770
Unk_Vec4 GetAttachPosition(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    if (index.GetValue() < pSys->m_allocCount) {
        const Unk_AttachPointSpec& spec = pSys->m_pPoints[index.GetValue()];
        RECON_ASSERT(spec.m_jointIndex == kInvalidJointIndex
                         || (pSys->m_pAnimData && spec.m_jointIndex < (int32_t)NumTotalJoints(pSys->m_pAnimData)),
                     "spec.m_jointIndex == kInvalidJointIndex || (m_pAnimData && (spec.m_jointIndex < m_pAnimData->m_jointCache.GetNumTotalJoints()))",
                     ATTACH_SYSTEM_FILE, "GetAttachPosition", 0x14b);
        if (pSys->m_pAnimData == NULL)
            return spec.m_offset.m_pos;
        const Locator& joint = JointLocator(pSys->m_pAnimData,
                                            spec.m_jointIndex != kInvalidJointIndex ? spec.m_jointIndex : 0);
        return Unk_Vec4(_mm_add_ps(UnkQ_Rotate(joint.m_rot.m, spec.m_offset.m_pos.m), joint.m_pos.m));
    }
    RECON_ASSERT(pSys->m_pAnimData, "m_pAnimData", ATTACH_SYSTEM_FILE, "GetAttachPosition", 0x15a);
    return JointLocator(pSys->m_pAnimData, 0).m_pos;
}

// @func 0x00a058f0
Locator sub_0a058f0(const Unk_AttachSystem* pSys, uint32_t id)
{
    return GetLocator((void*)pSys, FindPointIndexById(pSys, id));
}

// @func 0x00a059b0
Unk_Vec4 sub_0a059b0(const Unk_AttachSystem* pSys, uint32_t id)
{
    return GetAttachPosition(pSys, FindPointIndexById(pSys, id));
}

// Stores locWs relative to the root joint (identity without anim data); the joint becomes 0,
// or kInvalidJointIndex without anim data.
// @func 0x00a05a70
void sub_0a05a70(Unk_AttachSystem* pSys, Unk_AttachIndex index, const Locator& locWs)
{
    if (index.GetValue() >= pSys->m_pointCount)
        return;
    Locator parent;
    bool noAnimData;
    if (pSys->m_pAnimData) {
        parent = JointLocator(pSys->m_pAnimData, 0);
        noAnimData = pSys->m_pAnimData == NULL;   // reloaded after the call [V 0xa05aab]
    } else {
        parent = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        noAnimData = true;
    }
    Unk_AttachPointSpec& spec = pSys->m_pPoints[index.GetValue()];
    spec.m_offset.m_pos = UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(locWs.m_pos.m, parent.m_pos.m));
    spec.m_offset.m_rot = UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), locWs.m_rot.m);
    spec.m_jointIndex = noAnimData ? kInvalidJointIndex : 0;
}

// @func 0x00a05bc0
void sub_0a05bc0(Unk_AttachSystem* pSys, uint32_t id, const Locator& locWs)
{
    sub_0a05a70(pSys, FindPointIndexById(pSys, id), locWs);
}

// @func 0x00a05da0
uint32_t sub_0a05da0(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    if (index.GetValue() < pSys->m_pointCount)
        return pSys->m_pPoints[index.GetValue()].m_28;
    return 0;
}

// @func 0x00a05dc0
void sub_0a05dc0(Unk_AttachSystem* pSys, Unk_AttachIndex index, uint32_t value)
{
    if (index.GetValue() < pSys->m_pointCount)
        pSys->m_pPoints[index.GetValue()].m_28 = value;
}

// @func 0x00a05de0
const char* GetDebugName(const Unk_AttachSystem* pSys, Unk_AttachIndex index)
{
    RECON_ASSERT(index.GetValue() < pSys->m_pointCount, "attachPointIndex.GetValue() < m_pointCount",
                 ATTACH_SYSTEM_FILE, "GetDebugName", 0x1a2);
    return "";
}
// Signature unresolved. The entire body is a single ret.

// @func 0x00a05e30
void sub_0a05e30() {}
