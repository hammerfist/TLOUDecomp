// shared/src/gamelib/ndphys/composite-keyframe-controller.cpp (TU 942, 0x924ea0..0x926851, 16 functions).
// Reconstruction by o55-gphys-3.  Path from the assert file string.
//
// Keyframe controller of a composite body: a set of its bodies (SetupBody) follow joints of the
// owner's animation.  Each controlled body keeps its joint index, its locator in joint space and
// a settings record ('Ragdoll keyframe control settings', looked up by id); per frame the target
// locators are built from the joint locators (0x925a60) and the controller (0x925bc0) drives the
// bodies relative to a reference body.
//
// Names with image evidence: SetupBody (assert function name, lead record), m_numBodies,
// m_maxNumBodies, jointIndex (assert expressions).  The class name is UNRESOLVED
// (Unk_CompositeKeyframeController, unk/ndphys.h).
//
// Left out:
//   0x925bc0 (3216 bytes): the controller update.  Dense inline vector math (quaternion
//            error through atan2f, gain clamps, reciprocal / rsqrt refinements) on the Havok
//            motion of each body, written back through two virtual slots of the motion
//            (+0x150 object, slots +0x88 / +0x90); not reconstructed in this batch.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"      // RigidBody, RigidBodyHandle, Locator, UnkQ_*
#include "unk/gamelib-script.h"   // sub_07dea90
#include "unk/msg.h"              // ScopedTempAllocator
#include "unk/ndlib-util.h"       // sub_0c810b0, sub_0bedd70
#include "unk/ndphys.h"
#include "unk/script.h"           // LookupPointerOrDefault

typedef uint32_t U32;
typedef int32_t  I32;
typedef int64_t  I64;
typedef uint64_t U64;

#define CKC_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/composite-keyframe-controller.cpp"

// RigidBodyHandle(pBody) assigned to dst: a handle constructor writing into uninitialised stack and
// a 12-byte assignment (as in havok-world-space.cpp).  INFERRED form.
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};
static inline void Unk_AssignHandle(RigidBodyHandle& dst, const RigidBody* pBody)
{
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, pBody);
    dst.m_id = h.m_id;
    dst.m_pBody = h.m_pBody;
}

// In-range pointer fix-up (src/AGENTS.md idiom).
template <typename T>
static inline void Unk_Relocate(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// Sorted joint-id -> settings map built on the scoped temp allocator by sub_09253d0.  INFERRED:
// a fixed-capacity sorted-map template of the original headers (lower-bound binary search,
// insertion by shifting, 64-bit size and capacity).  File-local: no other TU touches it.
struct Unk_JointSettingEntry
{
    U32         m_key;
    const void* m_value;

    Unk_JointSettingEntry() : m_value(NULL) {}
};

struct Unk_JointSettingMap
{
    Unk_JointSettingEntry* m_pData;
    U64                    m_size;
    U64                    m_capacity;

    I32 LowerBound(U32 key) const
    {
        I32 lo = 0;
        I32 count = (I32)m_size;
        while (count > 0) {
            I32 half = count / 2;
            I32 mid = lo + half;
            if (m_pData[mid].m_key < key) {
                lo = mid + 1;
                count = count - 1 - half;
            } else {
                count = half;
            }
        }
        return lo;
    }
    I64 Find(U32 key) const
    {
        I64 i = LowerBound(key);
        if ((U64)i < m_size && m_pData[i].m_key == key)
            return i;
        return m_size;
    }
    void Insert(U32 key, const void* value)
    {
        I32 lo = LowerBound(key);
        I64 i = lo;
        if ((U64)i < m_size && m_pData[i].m_key == key)
            return;
        if (m_size >= m_capacity)
            return;
        for (I64 j = (I32)m_size; j > i; j--) {
            m_pData[j].m_key = m_pData[j - 1].m_key;
            m_pData[j].m_value = m_pData[j - 1].m_value;
        }
        m_pData[i].m_key = key;
        m_pData[i].m_value = value;
        m_size++;
    }
};

// Samples the reference body (sub_09250c0), inlined into three functions.
static inline void Unk_SampleRefBody(Unk_CompositeKeyframeController* c)
{
    if (RigidBody* pRef = c->field_28.ToBody()) {
        c->field_40 = sub_0a6cc10(pRef).m;
        c->field_50 = sub_0a6c600(pRef).m;
        c->field_60 = sub_0a6c6e0(pRef).m;
    } else {
        c->field_40 = _mm_setzero_ps();
        c->field_50 = _mm_setzero_ps();
        c->field_60 = _mm_setzero_ps();
    }
}

// @func 0x00924ea0
// Init [I] (tail-called from 0x922c50): room for maxNumBodies bodies and targets (16-byte
// aligned arrays), no settings, state reset pending, reference vectors zero.
void Unk_CompositeKeyframeController::sub_0924ea0(Unk_CompositeBodyData* pBody, U32 maxNumBodies)
{
    m_pBody = pBody;
    m_maxNumBodies = maxNumBodies;
    m_pBodies = (Unk_KeyframeBody*)sub_0c810b0((U64)maxNumBodies * sizeof(Unk_KeyframeBody), 16);
    m_pTargets = (Locator*)sub_0c810b0((U64)maxNumBodies * sizeof(Locator), 16);
    m_numBodies = 0;
    field_20 = 0;
    field_24 = true;
    field_40 = _mm_setzero_ps();
    field_50 = _mm_setzero_ps();
    field_60 = _mm_setzero_ps();
}

// @func 0x00924f10
// Copy [I] (called from 0x91ca50): same capacity, the used bodies and targets, settings id, flag
// and reference vectors of pOther (not the reference body handle).
void Unk_CompositeKeyframeController::sub_0924f10(Unk_CompositeBodyData* pBody,
                                                  const Unk_CompositeKeyframeController* pOther)
{
    m_pBody = pBody;
    m_maxNumBodies = pOther->m_maxNumBodies;
    m_numBodies = pOther->m_numBodies;
    m_pBodies = (Unk_KeyframeBody*)sub_0c810b0((U64)m_maxNumBodies * sizeof(Unk_KeyframeBody), 16);
    memcpy(m_pBodies, pOther->m_pBodies, (U64)m_numBodies * sizeof(Unk_KeyframeBody));
    m_pTargets = (Locator*)sub_0c810b0((U64)m_maxNumBodies * sizeof(Locator), 16);
    memcpy(m_pTargets, pOther->m_pTargets, (U64)m_numBodies * sizeof(Locator));
    field_20 = pOther->field_20;
    field_24 = pOther->field_24;
    field_40 = pOther->field_40;
    field_50 = pOther->field_50;
    field_60 = pOther->field_60;
}

// @func 0x00924fb0
// Relocate [I] (called from 0x920aa0): the two arrays and the composite body pointer.
void Unk_CompositeKeyframeController::sub_0924fb0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Relocate(m_pBodies, delta, lo, hi);
    Unk_Relocate(m_pTargets, delta, lo, hi);
    Unk_Relocate(m_pBody, delta, lo, hi);
}

// @func 0x00925000
// Set the reference body [I]: when it changes, takes a handle to it and samples it.
void Unk_CompositeKeyframeController::sub_0925000(RigidBody* pBody)
{
    if (field_28.ToBody() == pBody)
        return;
    Unk_AssignHandle(field_28, pBody);
    Unk_SampleRefBody(this);
}

// @func 0x009250c0
// Sample the reference body [I]: its three vectors, zero without a body.
void Unk_CompositeKeyframeController::sub_09250c0()
{
    Unk_SampleRefBody(this);
}

// @func 0x00925140
// Name: SetupBody [string-evidence: assert function name].  Finds or appends the entry of body
// bodyIndex, records its joint index, its locator relative to the body (sub_0908190 of the
// identity) with the position moved by sub_0a6cc90 of that locator, and its settings, and
// requests a state reset.
void Unk_CompositeKeyframeController::SetupBody(U32 bodyIndex, const void* pSettings)
{
    U32 i;
    for (i = 0; i < m_numBodies; i++) {
        if (m_pBodies[i].m_bodyIndex == bodyIndex)
            break;
    }
    if (i == m_numBodies) {
        RECON_ASSERT(m_numBodies < m_maxNumBodies, "m_numBodies < m_maxNumBodies", CKC_FILE, "SetupBody", 0x4f);
        m_numBodies++;
    }

    m_pBodies[i].m_bodyIndex = bodyIndex;
    RigidBody* pBody = m_pBody->m_pBodies[bodyIndex].AsBody();
    I32 jointIndex = sub_0907c10(pBody);
    RECON_ASSERT(jointIndex >= 0, "jointIndex >= 0", CKC_FILE, "SetupBody", 0x56);
    m_pBodies[i].m_jointIndex = jointIndex;

    Locator loc = sub_0908190(pBody, Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    loc.m_pos = _mm_add_ps(sub_0a6cc90(pBody, loc).m, loc.m_pos.m);
    Unk_KeyframeBody& e = m_pBodies[i];
    e.field_10 = loc.m_pos.m;
    e.field_20 = loc.m_rot.m;
    e.m_pSettings = pSettings;
    field_24 = true;
}

// @func 0x009252b0
// Entry of body bodyIndex, NULL if none [I].
Unk_KeyframeBody* Unk_CompositeKeyframeController::sub_09252b0(U32 bodyIndex)
{
    for (U32 i = 0; i < m_numBodies; i++) {
        if (m_pBodies[i].m_bodyIndex == bodyIndex)
            return &m_pBodies[i];
    }
    return NULL;
}

// @func 0x009252f0
// Set the settings by id [I] (called from SetQualityType and 0x8faca0): on a change to a
// non-zero id, applies the settings record found under it; when there is none, clears and
// prints an error.  The id-to-text conversion of the message is "" in this build.
void Unk_CompositeKeyframeController::sub_09252f0(U32 settingsId)
{
    if (field_20 == settingsId)
        return;
    field_20 = settingsId;
    if (settingsId == 0)
        return;
    const Unk_KeyframeControlSettings* pSettings =
        (const Unk_KeyframeControlSettings*)LookupPointerOrDefault(settingsId, NULL);
    if (pSettings) {
        sub_09253d0(pSettings);
        return;
    }
    sub_09259d0();
    sub_0bedd70("Ragdoll keyframe control settings %s not found", "");
}

// @func 0x00925360
// Re-apply the current settings [I]: as sub_09252f0 without the change test.
void Unk_CompositeKeyframeController::sub_0925360()
{
    if (field_20 == 0)
        return;
    const Unk_KeyframeControlSettings* pSettings =
        (const Unk_KeyframeControlSettings*)LookupPointerOrDefault(field_20, NULL);
    if (pSettings) {
        sub_09253d0(pSettings);
        return;
    }
    sub_09259d0();
    sub_0bedd70("Ragdoll keyframe control settings %s not found", "");
}

// @func 0x009253c0
// Apply a settings record directly (no id) [I].
void Unk_CompositeKeyframeController::sub_09253c0(const Unk_KeyframeControlSettings* pSettings)
{
    field_20 = 0;
    sub_09253d0(pSettings);
}

// @func 0x009253d0
// Apply a settings record [I]: maps every joint id of its groups to the group's settings (first
// group wins; sorted map on the scoped temp allocator), then sets up every body with a positive
// sub_0a6ca20 (inverse mass [I]) whose joint id has settings (or the record's default).
void Unk_CompositeKeyframeController::sub_09253d0(const Unk_KeyframeControlSettings* pSettings)
{
    U32 total = 0;
    for (U32 g = 0; g < pSettings->m_numGroups; g++)
        total += pSettings->m_pGroups[g].m_numJoints;

    ScopedTempAllocator alloc("", 0, "");
    Unk_JointSettingMap map;
    map.m_pData = new Unk_JointSettingEntry[total];
    map.m_size = 0;
    map.m_capacity = total;
    for (U32 g = 0; g < pSettings->m_numGroups; g++) {
        const Unk_KeyframeJointGroup& group = pSettings->m_pGroups[g];
        for (U32 j = 0; j < group.m_numJoints; j++)
            map.Insert(group.m_pJoints[j], group.m_pSettings);
    }

    m_numBodies = 0;
    for (U32 i = 0; i < m_pBody->m_numBodies; i++) {
        if (sub_0a6ca20(m_pBody->m_pBodies[i].AsBody()) > 0.0f) {
            U32 jointId = sub_0907c70(m_pBody->m_pBodies[i].AsBody());
            const void* pBodySettings = pSettings->m_pDefault;
            I64 it = map.Find(jointId);
            if ((U64)it != map.m_size)
                pBodySettings = map.m_pData[it].m_value;
            if (pBodySettings)
                SetupBody(i, pBodySettings);
        }
    }
}

// @func 0x009259d0
// Clear [I]: no settings, no bodies.
void Unk_CompositeKeyframeController::sub_09259d0()
{
    field_20 = 0;
    m_numBodies = 0;
}

// @func 0x009259e0
// Sample the reference body and request a state reset [I].
void Unk_CompositeKeyframeController::sub_09259e0()
{
    Unk_SampleRefBody(this);
    field_24 = true;
}

// @func 0x00925a60
// Target locators [I] (called from 0x91e840): unless g_havok.field_5a0 is 0, each controlled
// body's target is its joint's world locator (owner's skeleton data +0x38) times the body's
// joint-space locator; then the composite body registers for the end of the frame sync.
void Unk_CompositeKeyframeController::sub_0925a60()
{
    if (g_16982c0.field_5a0 == 0.0f)
        return;
    // INFERRED: the composite body's owner is the game object (Process) of sub_07dea90.
    const Unk_ObjSkelData* pSkel = (const Unk_ObjSkelData*)sub_07dea90((Process*)m_pBody->m_pOwner);
    const Locator* pJoints = pSkel->field_38;
    for (U32 i = 0; i < m_numBodies; i++) {
        const Unk_KeyframeBody& e = m_pBodies[i];
        const Locator& joint = pJoints[(U32)e.m_jointIndex];
        __m128 pos = _mm_add_ps(UnkQ_Rotate(joint.m_rot.m, e.field_10), joint.m_pos.m);
        __m128 rot = UnkQ_Mul(joint.m_rot.m, e.field_20);
        m_pTargets[i].m_pos = pos;
        m_pTargets[i].m_rot = rot;
    }
    RegisterForFrameSyncEnd(m_pBody);
}

// @func 0x00926850
// Empty function (a single ret) at the end of the TU; no callers or references known.
// UNRESOLVED: class and parameters.
void sub_0926850()
{
}
