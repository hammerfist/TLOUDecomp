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
// Update reconstructed by phys8 [V 0x925bc0..0x92684f]. Gain roles inferred.
#include <math.h>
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

namespace {
// [V] Settings offsets directly from the gain and limit loads at 0x925f7c..0x9266d6.
struct Unk_942Gains {
    float field_00, damping;
    float relative, relativeLimit;
    float reference, referenceLimit;
    float velocity, position;
    float linearLimit, angularLimit;
    float snap, snapLimit, field_30, snapDistance;
};

inline __m128 Cross942(__m128 a, __m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}

inline __m128 Angular942(__m128 target, __m128 from, __m128 inv)
{
    __m128 delta = UnkQ_Mul(target,UnkQ_Conj(from));
    __m128 n = UnkV_Dot3(delta,delta);
    float angle = atan2f(_mm_cvtss_f32(UnkV_SafeSqrt(n)),_mm_cvtss_f32(UnkV_Splat3(delta)));
    angle += angle;
    if (angle > 3.14159274f) angle -= 6.28318548f;
    __m128 axis = UnkV_NormalizeOr(delta,n,_mm_setr_ps(1,0,0,0));
    return axis*_mm_set1_ps(angle)*inv;
}

// [V 0x9260ae] The limit applies to the part *not* passed through by the gain.
inline __m128 Accelerate942(__m128 change, __m128 gain, float limit)
{
    __m128 one = _mm_set1_ps(1);
    __m128 residual = one-gain;
    __m128 v = residual*change;
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(v,v));
    __m128 scale = _mm_cvtss_f32(len) > limit ? _mm_set1_ps(limit)*UnkV_RecipNR(len) : one;
    return change*(one-residual*scale);
}

inline __m128 Correct942(__m128 value, __m128 goal, __m128 gain, float limit,
                         __m128 snap, const Unk_942Gains& s, __m128 inv)
{
    __m128 correction = (goal-value)*gain;
    __m128 n = UnkV_Dot3(correction,correction);
    if (_mm_cvtss_f32(n) > limit*limit) correction *= _mm_set1_ps(limit)*UnkV_RsqrtNR(n);
    value += correction;
    if (_mm_cvtss_f32(snap) != 0) {
        __m128 extra = snap*(goal-value);
        n = UnkV_Dot3(extra,extra);
        __m128 cap = _mm_set1_ps(s.snapLimit);
        if (UnkV_AllTrue(_mm_cmplt_ps(cap*cap,n))) {
            __m128 range = snap*(_mm_set1_ps(s.snapDistance)*inv);
            if (UnkV_AllTrue(_mm_cmplt_ps(n,range*range))) extra *= cap*UnkV_RsqrtNR(n);
            else extra *= cap*range*UnkV_RecipNR(n);
        }
        value += extra;
    }
    return value;
}

inline __m128 Read942(Unk_HkRigidBody* body, size_t offset)
{
    __m128 v;
    memcpy(&v,(const uint8_t*)body+offset,sizeof(v));
    return v;
}

inline void Set942(Unk_HkRigidBody* body, size_t slot, __m128 value)
{
    using Setter = void (*)(void*,const __m128*);
    void* motion = (uint8_t*)body+0x150;
    sub_0f69180(body);
    (*static_cast<Setter**>(motion))[slot/8](motion,&value);
}
}

// @func 0x00925bc0
void sub_0925bc0(Unk_CompositeKeyframeController* self)
{
    float dt = g_16982c0.field_5a0;
    if (dt == 0) return;
    __m128 inv = _mm_set1_ps(g_16982c0.field_59c);
    __m128 pos = _mm_setzero_ps(), v = pos, w = pos;
    if (auto ref = self->field_28.ToBody()) {
        pos = sub_0a6cc10(ref).m;
        v = sub_0a6c600(ref).m;
        w = sub_0a6c6e0(ref).m;
    }
    __m128 dw = w-self->field_60;
    if (self->field_24) {
        for (U32 i = 0; i < self->m_numBodies; ++i) {
            __m128* state = self->m_pBodies[i].field_40;
            state[0] = self->m_pTargets[i].m_pos.m;
            state[1] = self->m_pTargets[i].m_rot.m;
            state[2] = state[3] = _mm_setzero_ps();
        }
        self->field_24 = false;
    }
    __m128 scale = _mm_set1_ps(dt/0.033f);
    __m128 one = _mm_set1_ps(1);
    for (U32 i = 0; i < self->m_numBodies; ++i) {
        auto& e = self->m_pBodies[i];
        auto& body = self->m_pBody->m_pBodies[e.m_bodyIndex];
        auto hk = body.m_pHkBody;
        __m128 p = self->m_pTargets[i].m_pos.m, q = self->m_pTargets[i].m_rot.m;
        __m128 linear = (p-e.field_40[0])*inv;
        __m128 angular = Angular942(q,e.field_40[1],inv);
        if (sub_0909540(&body) == 3) {
            auto& s = *static_cast<const Unk_942Gains*>(e.m_pSettings);
            __m128 relative = _mm_min_ps(one,scale*_mm_set1_ps(s.relative));
            __m128 reference = _mm_min_ps(one,scale*_mm_set1_ps(s.reference));
            __m128 velocity = _mm_min_ps(one,scale*_mm_set1_ps(s.velocity));
            __m128 position = _mm_min_ps(one,scale*_mm_set1_ps(s.position));
            __m128 snap = _mm_min_ps(one,scale*_mm_set1_ps(s.snap));
            __m128 keep = one-_mm_set1_ps(s.damping);
            __m128 rot = Read942(hk,0x1e0), omega = Read942(hk,0x240);
            __m128 rel = linear-v-Cross942(w,p-pos);
            __m128 old = e.field_40[2]-self->field_50-Cross942(self->field_60,e.field_40[0]-self->field_40);
            __m128 dv = (linear-rel)-(e.field_40[2]-old);
            __m128 speed = keep*Read942(hk,0x230)+Accelerate942(rel-old,relative,s.relativeLimit);
            speed += Accelerate942(dv,reference,s.referenceLimit);
            speed += (linear-speed)*velocity;
            speed = Correct942(speed,(p-hk->field_1c0)*inv,position,s.linearLimit,snap,s,inv);
            __m128 goal = Angular942(q,rot,inv);
            __m128 spin = keep*omega+((angular-w)-(e.field_40[3]-self->field_60))*relative;
            spin += dw*reference;
            spin += (angular-spin)*velocity;
            spin = Correct942(spin,goal,position,s.angularLimit,snap,s,inv);
            Set942(hk,0x88,speed);
            Set942(hk,0x90,spin);
        }
        __m128* state = self->m_pBodies[i].field_40;
        state[0] = p;
        state[1] = q;
        state[2] = linear;
        state[3] = angular;
    }
    self->field_40 = pos;
    self->field_50 = v;
    self->field_60 = w;
}
