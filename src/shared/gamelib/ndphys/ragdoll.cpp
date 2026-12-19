// Ragdoll integration (TU 962). Offset views are inferred from the game code.
// Physics library operations are external calls.
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"
#include "unk/process.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/msg.h"

#define RAGDOLL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/ragdoll.cpp"

using Skel962 = Unk_JointedBodySkel;
using Body962 = Unk_HkRigidBody;
using Rag962 = Unk_14e87b8;

template<class T> static inline T& Field962(void* p, ptrdiff_t offset)
{
    return *(T*)((U8*)p + offset);
}
template<class T> static inline const T& Field962(const void* p, ptrdiff_t offset)
{
    return *(const T*)((const U8*)p + offset);
}
template<class T> static inline T Slot962(void* p, U32 offset)
{
    return Field962<T>(Field962<void*>(p, 0), offset);
}

static inline Body962* Entity962(const Skel962* skel, U32 index)
{
    return Field962<Body962**>(skel, 0x10)[index];
}
// Same lookup with a signed index: the callers that sign-extend the index (movsxd) use this one.
static inline Body962* EntityS962(const Skel962* skel, I32 index)
{
    return Field962<Body962**>(skel, 0x10)[index];
}
static inline U16 Pack962(float value)
{
    return U32(_mm_cvtsi128_si32(_mm_castps_si128(_mm_set_ss(value)))) >> 16;
}
static inline float Unpack962(U16 value)
{
    return _mm_cvtss_f32(_mm_castsi128_ps(_mm_cvtsi32_si128(U32(value) << 16)));
}

static inline __m128 Cross962(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_shuffle_ps(a,a,0xc9), _mm_shuffle_ps(b,b,0xd2)),
                      _mm_mul_ps(_mm_shuffle_ps(a,a,0xd2), _mm_shuffle_ps(b,b,0xc9)));
}
static inline __m128 Product962(__m128 a, __m128 b)
{
    auto xyz = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(b,b,0xff), a),
                          _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a,a,0xff), b), Cross962(a,b)));
    return _mm_blend_ps(xyz, _mm_sub_ps(_mm_mul_ps(a,b), _mm_dp_ps(a,b,0x7f)), 8);
}
static inline __m128 Rotate962(__m128 q, __m128 v)
{
    auto w = _mm_shuffle_ps(q,q,0xff);
    auto scale = _mm_sub_ps(_mm_mul_ps(w,w), g_1c06690[16]);
    auto r = _mm_add_ps(_mm_mul_ps(q,_mm_dp_ps(q,v,0x7f)), _mm_mul_ps(v,scale));
    r = _mm_add_ps(r, _mm_mul_ps(w,Cross962(q,v)));
    return _mm_add_ps(r,r);
}

// @func 0x0093b930
void sub_093b930() {}

// @func 0x0093b940
void sub_093b940(Skel962* skel, float scale, float multiplier, float offset)
{
    U32 n = skel->m_numBodies;
    for (U32 i = 0; i < n; ++i) {
        auto body = EntityS962(skel, i);
        auto& value = Field962<U16>(body, 0x216);
        value = Pack962(Unpack962(value) * multiplier + offset);
        if (Field962<U8>(body, 0x15c) == 4) continue;
        auto motion = (U8*)body + 0x150;
        __m128 matrix[3];
        Slot962<void(*)(void*, __m128*)>(motion, 0x30)(motion, matrix);
        auto factor = _mm_set1_ps(scale);
        sub_0e1ebc0(matrix, &factor);
        sub_0f6b600(body, matrix);
    }
}

// @func 0x0093ba30
void sub_093ba30(Skel962* skel, const __m128* transform, U32 upDampingMul)
{
    U32 n = skel->m_numBodies;
    RECON_ASSERT(upDampingMul < 32, "upDampingMul < 32", RAGDOLL_FILE, "RagdollSetParentTransform", 0xc7);
    RECON_ASSERT(!(uintptr_t(transform) & 15), "((uintptr_t)pTransform & 0xf) == 0",
                 RAGDOLL_FILE, "RagdollSetParentTransform", 0xc8);
    auto packed = uintptr_t(transform) | (upDampingMul >> 1);
    for (U32 i = 0; i < n; ++i) {
        auto body = EntityS962(skel, i);
        if ((Field962<U8>(body, 0x15c) | 1) != 5)
            Field962<uintptr_t>(body, 0x278) = packed;
    }
}

// @func 0x0093bb10
void sub_093bb10(Skel962* skel, float value)
{
    // Q14: Cache the body array before iterating with a signed index.
    auto bodies = Field962<Body962**>(skel, 0x10);
    for (U32 i = 0, n = skel->m_numBodies; i < n; ++i)
        Field962<U16>(bodies[I32(i)], 0x214) = Pack962(value);
}

// @func 0x0093bb50
void sub_093bb50(Skel962* skel, float value)
{
    // Q14: Cache the body array before iterating with a signed index.
    auto bodies = Field962<Body962**>(skel, 0x10);
    for (U32 i = 0, n = skel->m_numBodies; i < n; ++i)
        Field962<U16>(bodies[I32(i)], 0x282) = Pack962(value);
}

// @func 0x0093bb90
float sub_093bb90(void* constraint)
{
    auto data = Field962<void*>(constraint, 0x18);
    auto force = [&](U32 offset) { return Field962<float>(Field962<void*>(data, offset), 0x14); };
    switch (Slot962<I32(*)(void*)>(data, 0x60)(data)) {
    case 2: return force(0xd0);
    case 7: return force(0x100);
    case 50: {
        float a = force(0xf0), b = force(0x120);
        return a > b ? a : b;
    }
    default: return 0.f;
    }
}

// @func 0x0093bc00
void sub_093bc00() {}

// @func 0x0093bc10
void sub_093bc10(const __m128* mapping, const __m128* parent, __m128* out)
{
    auto q = parent[1];
    out[0] = _mm_add_ps(parent[0], Rotate962(q, mapping[1]));
    out[1] = Product962(q, mapping[2]);
    out[2] = _mm_mul_ps(g_1c06690[2], mapping[3]);
}

// @func 0x0093bd00
I32 sub_093bd00(const void* mapper)
{
    I32 last = -1;
    auto mappings = Field962<const U8*>(mapper, 0x10);
    for (I32 i = 0; i < Field962<I32>(mapper, 0x18); ++i) {
        I32 joint = Field962<I16>(mappings + i * 0x40, 0);
        if (joint > last) last = joint;
    }
    auto chains = Field962<const U8*>(mapper, 0x20);
    for (I32 i = 0; i < Field962<I32>(mapper, 0x28); ++i) {
        auto chain = chains + i * 0x70;
        if (Field962<I16>(chain, 0) > last) last = Field962<I16>(chain, 0);
        if (Field962<I16>(chain, 2) > last) last = Field962<I16>(chain, 2);
    }
    return last;
}

#include "unk/script.h"

using Pose962 = Unk_HkQsTransform;

void sub_093d080(Unk_RagdollMapping*, const Unk_JointedBodySkelB*, Pose962*, const void*);

// @func 0x0093db90
void sub_093db90(void* cache, const Unk_JointedBodySkelB* rig, Pose962* out,
                 void* mapper, NdGameObject* owner, bool)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_RagdollMapping mapping;
    mapping.CreateFromJointCache(owner, (const Unk_JointCacheView*)cache);
    sub_093d080(&mapping, rig, out, mapper);
}

// @func 0x0093dc10
void sub_093dc10(const Unk_JointParams* params, const Unk_RsxSkel* skel, const U64* valid, const Locator& loc,
                 const Unk_JointedBodySkelB* rig, Pose962* out, const void* mapper, NdGameObject* owner,
                 const U64* simulated, void*, const float* scale)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_RagdollMapping mapping;
    mapping.CreateFromJointParams(owner, params, skel, valid, simulated, *scale, loc);
    sub_093d080(&mapping, rig, out, mapper);
}

// @func 0x0093dcb0
void sub_093dcb0() {}

static inline __m128 Rsqrt962(__m128 x)
{
    auto r = _mm_rsqrt_ps(x);
    auto step = _mm_sub_ps(_mm_set1_ps(3.f), _mm_mul_ps(r, _mm_mul_ps(x,r)));
    return _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(.5f)), step);
}

static inline bool InWorld962(const void* body)
{
    return Field962<void*>(body, 0x10) != nullptr;
}

// @func 0x0093dcc0
I32 AddRagdollToWorld(Skel962* skel, Unk_HkWorld* world, U8* complete, bool mode)
{
    if (sub_0e15780(skel)) return 1;
    for (U32 i = 0, n = skel->m_numBodies; i < n; ++i) {
        auto body = EntityS962(skel, i);
        auto q = Field962<__m128>(body, 0x1e0);
        auto quat = _mm_mul_ps(q, Rsqrt962(_mm_dp_ps(q, q, 0xff)));
        sub_0f6b500(body, &quat);
        RECON_ASSERT(sub_0e22920(&quat), "quat.isOk()", RAGDOLL_FILE, "AddRagdollToWorld", 0x2f0);
        auto pos = Field962<__m128>(body, 0x1a0);
        RECON_ASSERT(!(_mm_movemask_ps(_mm_cmpunord_ps(pos, pos)) & 7), "pBody->getPosition().isOk3()",
                     RAGDOLL_FILE, "AddRagdollToWorld", 0x2f1);
    }
    sub_0f74b30(world, Field962<Body962**>(skel, 0x10), skel->m_numBodies, mode);
    *complete = true;
    for (I32 i = 0; i < Field962<I32>(skel, 0x28); ++i) {
        auto constraint = Field962<void**>(skel, 0x20)[i];
        if (!constraint) continue;
        auto a = Field962<void*>(constraint, 0x28);
        auto b = Field962<void*>(constraint, 0x30);
        if ((a && !InWorld962(a)) || (b && !InWorld962(b)))
            *complete = false;
        else sub_0f752f0(world, constraint);
    }
    for (I32 i = 0, n = skel->m_numBodies; i < n; ++i) {
        auto body = EntityS962(skel, i);
        if (InWorld962(body)) sub_0f73d00(world, body, 1, 0);
    }
    return 0;
}

// @func 0x0093e310
float sub_093e310(void* constraint)
{
    auto data = Field962<void*>(constraint, 0x18);
    switch (Slot962<I32(*)(void*)>(data, 0x60)(data)) {
    case 2: return Field962<float>(data, 0xf0);
    case 7: return Field962<float>(data, 0x13c);
    default: return 1.f;
    }
}

// @func 0x0093e350
float sub_093e350(void* constraint)
{
    auto data = Field962<void*>(constraint, 0x18);
    switch (Slot962<I32(*)(void*)>(data, 0x60)(data)) {
    case 2: return Field962<float>(data, 0xe0);
    case 7: return Field962<float>(data, 0x128);
    default: return 0.f;
    }
}

// @func 0x0093e5f0
bool sub_093e5f0(void* constraint)
{
    void *x, *y, *z;
    sub_0fdeb00(Field962<void*>(constraint, 0x18), &x, &y, &z);
    return x || y || z;
}

// @func 0x0093e630
void CreateRagdollMotors(Skel962* skel)
{
    struct Name { uintptr_t text; uintptr_t unused; };   // stride 16 [V 0x93e682]
    // Q14: unsigned counter, sign-extended where it indexes [V 0x93e64f, 0x93e664].
    for (U32 i = 0, n = skel->field_40->m_count; i < n; ++i) {
        I32 index = skel->field_30[(I32)i];
        if (index <= 0 || index > Field962<I32>(skel, 0x28)) continue;
        auto names = Field962<Name*>(skel->field_40, 0x28);
        StringToStringId((const char*)(names[(I32)i].text & ~uintptr_t(1)), true);
        auto constraint = Field962<void**>(skel, 0x20)[index - 1];
        if (constraint)
            RECON_ASSERT(sub_093e5f0(constraint), "ConstraintHasMotor(pConstraint)",
                         RAGDOLL_FILE, "CreateRagdollMotors", 0x3f4);
    }
}

#include <stdio.h>
using Def962 = Unk_RagdollBodyDef;

void sub_0940830(Rag962*);
void sub_09458e0(Rag962*, float);
void sub_0945db0(Rag962*);

// @func 0x009401e0
bool sub_09401e0(const Rag962* self, U32 index)
{
    if (!index || !g_1520ac4) return false;
    auto states = Field962<void*>(self, 0x128);
    // Q14: Preserve the first index at pointer width before adding the second range offset.
    const U64 first = index;
    auto entries = Field962<U32*>(states, 0x10);
    return (entries[first] | entries[index + Field962<U32>(states, 8)]) != 0;
}

// @func 0x009406c0
void sub_09406c0(Rag962* self, Unk_CompositeBodyData* other)
{
    if (!other) return;
    sub_08e3df0();
    auto& count = Field962<U32>(self, 0x250);
    auto bodies = &Field962<Body962*>(self, 0x150);
    for (U32 i = 0; i < other->m_numBodies; ++i) {
        auto body = other->m_pBodies + i;
        if (!body || !body->m_pHkBody) continue;
        auto entity = body->m_pHkBody;
        bool found = false;
        for (U32 k = 0; k < count; ++k)
            if (bodies[k] == entity) { found = true; break; }
        if (found) continue;
        RECON_ASSERT(count < 32, "m_numIgnoreOtherBodies < kMaxIgnoreBodies",
                     RAGDOLL_FILE, "DisregardCollisionsWith", 0x638);
        bodies[count++] = entity;
        sub_08e3df0();
        sub_0e26c80(entity);
        sub_08e40f0();
    }
    sub_08e40f0();
}

// @func 0x009407f0
void sub_09407f0(Rag962* self, NdGameObject* owner)
{
    if (owner)
        if (auto other = Field962<Unk_CompositeBodyData*>(owner, 0x210))
            sub_09406c0(self, other);
}

// @func 0x00940810
void sub_0940810(Rag962* self, bool enabled)
{
    auto& flag = Field962<bool>(self, 0x277);
    if (flag == enabled) return;
    flag = enabled;
    sub_0940830(self);
}

// Uninitialised storage for a handle that 0xa6dec0 fills: the caller never clears it first.
// INFERRED form (as in phys-fx.cpp).
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};

// @func 0x00940a60
void sub_0940a60(Rag962* self, const RigidBody* body)
{
    auto& handle = Field962<RigidBodyHandle>(self, 0x258);
    if (handle.ToBody() == body) return;
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, body);
    // Q14: one 12-byte copy instead of two member stores; the id is stored first [V 0x940a93].
    memcpy(&handle, &h, 12);
    sub_0940830(self);
}

static inline void SetConstraint962(void* constraint, float value)
{
    auto data = Field962<void*>(constraint, 0x18);
    switch (Slot962<I32(*)(void*)>(data, 0x60)(data)) {
    case 2: Field962<float>(data, 0xf0) = value; break;
    case 7:
        Field962<float>(data, 0x13c) = value;
        Field962<float>(data, 0x150) = value;
        Field962<float>(data, 0x164) = value;
        break;
    }
}

// @func 0x00940ec0
void sub_0940ec0(Def962* def, Body962* entity, void* constraint)
{
    Field962<Body962*>(def, 0x20) = entity;
    Field962<void*>(def, 0x28) = constraint;
    if (!constraint) return;
    Field962<float>(def, 0x3c) = sub_093e310(constraint);
    // The constraint is read again from the definition [V 0x940f18].
    void* again = Field962<void*>(def, 0x28);
    float value = g_1520a18[3];
    SetConstraint962(again, value);
}

// @func 0x00941b90
void Unk_14e87b8::vf_40()
{
    if (Field962<U32>(this, 0x7c) != 3) {
        sub_08d7700(this);
        return;
    }
    bool water = g_1a999a0[0x34e0] && g_1a999a0[0x38dc] && g_1a999a0[0x38dd]
                 && !Field962<U8>(g_1524a70.field_00, 0x2ea8);
    if (g_16982c0.field_5a0 > 0 && (!sub_08d5aa0(this) || water)) vf_d8();
    sub_08d7790(this);
}

// @func 0x00941c40
void sub_0941c40(Def962* def)
{
    if (Field962<float>(def, 0x10) > 0) return;
    Field962<float>(def, 0x10) = .001f;
    auto constraint = Field962<void*>(def, 0x28);
    float force = constraint ? sub_093bb90(constraint) : 0.f;
    Field962<float>(def, 0x18) = 0;
    if (force == 0) Field962<U8>(def, 0x44) &= ~1;
    if (g_15208f4 && constraint) sub_0f5e390(constraint, 3);
    if (g_16e1efc) {
        sub_08e4320();
        char text[128];
        sprintf(text, "%d PHYS", Field962<I32>(def, 0x30));
        auto pos = Field962<__m128>(Field962<Body962*>(def, 0x20), 0x1a0);
        sub_08e22c0(&pos);
        sub_08e43c0();
    }
}

// @func 0x00941d60
void sub_0941d60(Def962* def, float duration)
{
    if (!(Field962<U8>(def, 0x44) & 1) || Field962<float>(def, 0x14) > 0) return;
    Field962<float>(def, 0x14) = .001f;
    // Q14: the default is read first and then replaced, for the select form [V 0x941d83..0x941d8c].
    float value = g_1520a18[0];
    if (!(duration <= 0)) value = duration;
    Field962<float>(def, 0x1c) = value;
}

// @func 0x00941da0
void sub_0941da0(Def962* def)
{
    Field962<U8>(def, 0x44) &= ~1;
    Field962<float>(def, 0x1c) = 0;
    if (Field962<float>(def, 0x14) == 0) Field962<float>(def, 0x14) = .001f;
}

// @func 0x00942790
void sub_0942790(Rag962* self)
{
    auto body = Field962<RigidBodyHandle>(self, 0x258).ToBody();
    auto platform = body && sub_0a6c2b0(body) ? Field962<Body962*>(body, 0x40) : nullptr;
    auto& controller = Field962<void*>(self, 0x288);
    if (controller) sub_0e14d30(controller, platform);
    else {
        auto p = tls_m018->m_pHeap->BlockAlloc(0x78);
        sub_0e148b0(p, self->field_50, platform);
        controller = p;
    }
    sub_0945db0(self);
}

// @func 0x00942830
void Unk_14e87b8::vf_98()
{
    auto& controller = Field962<void*>(this, 0x288);
    if (controller) {
        auto p = controller;
        sub_0e14c40(p);
        tls_m018->m_pHeap->BlockFree(p, 0x78);
        controller = nullptr;
    }
    for (U32 i = 0, n = sub_08d2850(this); i < n; ++i)
        Field962<__m128>(field_c8 + i, 0x20) = _mm_setzero_ps();
    sub_08d7600(this);
}

// @func 0x009429d0
void sub_09429d0(Rag962* self, U32 id, float blend)
{
    auto& current = Field962<U32>(self, 0x27c);
    if (current == id) return;
    auto& settings = Field962<void*>(self, 0x280);
    // Q14: Clearing the settings resets both fields even without a lookup.
    if (id) {
        settings = LookupPointerOrDefault(id, nullptr);
        if (settings) current = id;
    } else {
        settings = nullptr;
        current = 0;
    }
    sub_09458e0(self, blend);
}

// @func 0x00942a50
void sub_0942a50(Rag962* self)
{
    if (self->field_50) Field962<bool>(self, 0x276) = true;
}

// @func 0x00942a60
void sub_0942a60(Rag962* self, float duration)
{
    if (duration <= 0) duration = g_1520a18[0];
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        sub_0941d60(self->field_c8 + i, duration);
}

// @func 0x00942b00
bool sub_0942b00(Rag962* self)
{
    if (!Field962<U8>(self, 0x26f)) return false;
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        if (Field962<float>(self->field_c8 + i, 0x1c) > 0) return true;
    return false;
}

// @func 0x00942c20
void sub_0942c20(Rag962* self, I32 joint)
{
    if (joint < 0) joint = 0;
    auto skel = (Skel962*)self->field_50;
    I32 index = skel->field_30[joint];
    if (index >= 0 && Field962<float>(self->field_c8 + index, 0x10) > 0) return;
    for (I32 i = joint + 1, n = skel->field_40->m_count; i < n; ++i) {
        auto rig = ((Skel962*)self->field_50)->field_40;
        if (Field962<I16*>(rig, 0x18)[i] == joint) sub_0942c20(self, i);
    }
    if (index >= 0) {
        sub_0941c40(self->field_c8 + index);
        sub_0941d60(self->field_c8 + index, 0.f);
    }
}

// @func 0x00942b70
void Unk_14e87b8::vf_d8()
{
    if (!field_f8) return;
    for (U32 i = 0, n = sub_08d2850(this); i < n; ++i) {
        sub_08f4010((Unk_FloatCtrl*)(field_f8 + i));
        if (field_f8[i].field_170 > 1.f && Field962<float>(field_c8 + i, 0x10) == 0)
            sub_0942c20(this, i);
    }
}

// @func 0x009443e0
void sub_09443e0(Rag962* self, I32 body)
{
    auto skel = (Skel962*)self->field_50;
    // Q14: Resolve the signed body index before looking up its joint.
    I32 index = -1;
    for (I32 i = 0; i < Field962<I32>(skel, 0x38); ++i) {
        if (skel->field_30[i] == body) {
            index = i;
            break;
        }
    }
    if (index >= 0)
        sub_0942c20(self, Field962<I16*>(skel->field_40, 0x18)[index]);
}

// @func 0x00945580
void sub_0945580(Rag962* self)
{
    auto& active = Field962<bool>(self, 0x26f);
    if (!active) return;
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        sub_0941da0(self->field_c8 + i);
    active = false;
}

// @func 0x009455f0
void sub_09455f0(Rag962* self, U32 index, bool enabled)
{
    auto& flags = Field962<U8>(self->field_c8 + index, 0x44);
    if (bool(flags & 2) == enabled) return;
    flags = (flags & ~2) | (enabled << 1);
    if (Field962<Body962*>(self->field_c8 + index, 0x20)) {
        sub_08e3df0();
        sub_0f6acc0(Field962<Body962*>(self->field_c8 + index, 0x20), enabled ? 4 : 1, 1, 0);
        sub_08e40f0();
    }
}

// @func 0x00945680
void sub_0945680(Rag962* self, U32 index, U32 value)
{
    auto& old = Field962<U32>(self->field_c8 + index, 0x40);
    if (old == value) return;
    old = value;
    if (self->field_50) Field962<bool>(self, 0xaf) = true;
}

// @func 0x00945850
bool Unk_14e87b8::vf_a8()
{
    return g_15208f4;
}

// @func 0x00945860
bool sub_0945860(const Rag962* self)
{
    return self->field_f8 && self->field_f8->field_170 > 0;
}

// @func 0x00945890
void sub_0945890(Rag962* self)
{
    if (!self->field_f8) return;
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        Field962<bool>(self->field_f8 + i, 0x184) = false;
}

// @func 0x00945d50
void sub_0945d50(Rag962* self)
{
    auto& id = Field962<U32>(self, 0x27c);
    if (!id) return;
    auto& settings = Field962<void*>(self, 0x280);
    settings = LookupPointerOrDefault(id, nullptr);
    if (!settings) {
        id = 0;
        return;
    }
    if (Field962<void*>(settings, 0x18))
        Field962<U8>(self, 0xb7) = 0;
    sub_09458e0(self, .2f);
}

// @func 0x009460e0
void Unk_14e87b8::vf_80() {}

// @func 0x009460f0
void Unk_14e87b8::vf_78() {}

// @func 0x00946100
void sub_0946100(void* self)
{
    sub_0f6e300(self);
}

// @func 0x00946110
void sub_0946110(void* self)
{
    sub_0f6e300(self);
    tls_m018->m_pHeap->BlockFree(self, Field962<U16>(self, 8));
}

// @func 0x0093f780 sym=_ZN11Unk_14e87b8C2Ev
Unk_14e87b8::Unk_14e87b8()
{
    // The jointed-body constructor installs its base vptr.
    auto table = Field962<void*>(this, 0);
    sub_08d2080(this);
    Field962<void*>(this, 0) = table;
    __builtin_memset((U8*)this + 0x250, 0, 0x14);
}

// @func 0x0093f850 sym=_ZN11Unk_14e87b8D0Ev
// @func 0x0093f7c0 sym=_ZN11Unk_14e87b8D2Ev
Unk_14e87b8::~Unk_14e87b8()
{
    if (field_c8) ::operator delete(field_c8);
    if (auto p = Field962<void*>(this, 0xf0)) ::operator delete[](p);
    if (auto p = Field962<void*>(this, 0xc0)) ::operator delete[](p);
    if (auto probes = Field962<Unk_JointedBodyPenetration*>(this, 0x128)) {
        ((ICollCastJob*)probes->m_castJob)->ICollCastJob::~ICollCastJob();
        ::operator delete(probes);
    }
    if (field_f8) ::operator delete(field_f8);
}

// @func 0x0093fd50
void sub_093fd50(Def962* def, U32 index, U32 joint, float value)
{
    // Q14: Clear the independent vector and scalar fields around the joint metadata.
    Field962<U32>(def, 0x10) = 0;
    Field962<U32>(def, 0x14) = 0;
    Field962<U32>(def, 0x30) = index;
    def->m_jointId = joint;
    __builtin_memset(def, 0, 0x10);
    Field962<float>(def, 0x3c) = 1.f;
    Field962<float>(def, 0x38) = value;
    auto& flags = Field962<U8>(def, 0x44);
    flags = (flags & ~7) | 1;
    Field962<U32>(def, 0x40) = 0;
    __builtin_memset((U8*)def + 0x18, 0, 0x10);
    Field962<U64>(def, 0x28) = 0;
}

static inline void* Allocate962(size_t size)
{
    auto p = sub_0c810b0(size, 16);
    __builtin_memset(p, 0, size);
    return p;
}

// @func 0x0093fda0
void sub_093fda0(Rag962* self, const void* skel)
{
    auto desc = Field962<Unk_RsxSkel*>(skel, 0x28);
    U32 poseCount = Field962<U16>(desc, 0xc);
    U32 weights = Field962<U16>(desc, 0x10);
    Field962<U32>(self, 0x148) = desc->m_hierarchyId;
    Field962<void*>(self, 0x130) = Allocate962(desc->field_18 * 16);
    Field962<void*>(self, 0x138) = Allocate962(poseCount * 48);
    Field962<void*>(self, 0x140) = weights ? Allocate962(weights * 4) : nullptr;
    Field962<U32>(self, 0x148) = desc->m_hierarchyId;
}

// @func 0x0093fe80
void Unk_14e87b8::vf_18()
{
    auto& n = Field962<U32>(this, 0x250);
    auto bodies = &Field962<Unk_HkReferencedObject*>(this, 0x150);
    for (U32 i = 0; i < n; ++i) bodies[i]->sub_0e26d90();
    __builtin_memset(bodies, 0, 0x100);
    n = 0;
    sub_08d2a10(this);
}

// @func 0x0093ff20
I32 sub_093ff20(Rag962* self, U32 jointId)
{
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        if (self->field_c8[i].m_jointId == jointId) return i;
    return -1;
}

static inline Process* Owner962(Rag962* self)
{
    auto& h = Field962<Unk_ProcessHandle>(self, 0x30);
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

static inline void* Skeleton962(void* anim)
{
    auto skel = Field962<void*>(anim, 0x98);
    return skel ? skel : Field962<void*>(anim, 0x18);
}

// @func 0x0093ff70
void Unk_14e87b8::vf_20(Rag962* other)
{
    TakeOver(this, other);
    auto desc = Field962<Unk_RsxSkel*>(Skeleton962(sub_07dea90(Owner962(this))), 0x28);
    auto src = other->vf_28();
    RECON_ASSERT(src, "pOtherRagdoll", RAGDOLL_FILE, "TakeOver", 0x5b6);
    Field962<U8>(this, 0x268) = Field962<U8>(src, 0x268);
    Field962<U8>(this, 0x26f) = Field962<U8>(src, 0x26f);
    Field962<U8>(this, 0x274) = Field962<U8>(src, 0x274);
    Field962<void*>(this, 0x288) = Field962<void*>(src, 0x288);
    Field962<U8>(src, 0x274) = 0;
    Field962<void*>(src, 0x288) = nullptr;
    Field962<U32>(this, 0x27c) = Field962<U32>(src, 0x27c);
    auto copy = [&](U32 offset, size_t size) {
        __builtin_memcpy(Field962<void*>(this, offset), Field962<void*>(src, offset), size);
    };
    copy(0xc0, sub_08d2850(this) * 2ull);
    copy(0x130, desc->field_18 * 16);
    copy(0x138, Field962<U16>(desc, 0xc) * 48);
    if (auto n = Field962<U16>(desc, 0x10)) copy(0x140, n * 4);
    copy(0xc8, sub_08d2850(this) * sizeof(Def962));
    if (src->field_f8 && field_f8)
        copy(0xf8, sub_08d2850(this) * sizeof(Unk_RagdollBodyState));
    using Probes = Unk_JointedBodyPenetration;
    Field962<Probes*>(this, 0x128)->TakeOver(Field962<Probes*>(src, 0x128));
    Field962<U32>(this, 0x260) = Field962<U32>(src, 0x260);
    Field962<void*>(this, 0x258) = Field962<void*>(src, 0x258);
}

#include "unk/joint-modifiers.h"

// @func 0x00940210
void sub_0940210(Rag962* self, const U32* ids, U32 count)
{
    auto control = sub_07dcc00(Owner962(self));
    auto& mapper = Field962<void*>(self, 0x20);
    auto apply = [&](const U8* entry, U32 offset) {
        I32 body = self->m_pSkel->field_30[Field962<I16>(entry, 0)];
        if (body < 0) return;
        auto id = sub_09fb8e0(control, Field962<I16>(entry, offset));
        for (U32 j = 0; j < count; ++j) {
            if (id == ids[j]) {
                auto flags = Field962<U8*>(self, 0xc0);
                flags[body * 2] = 2;
                flags[body * 2 + 1] = 0;
            }
        }
    };
    for (I32 i = 0; i < Field962<I32>(mapper, 0x18); ++i)
        apply(Field962<U8*>(mapper, 0x10) + i * 0x40, 2);
    for (I32 i = 0; i < Field962<I32>(mapper, 0x28); ++i)
        apply(Field962<U8*>(mapper, 0x20) + i * 0x70, 4);
}

// @func 0x00940460
void sub_0940460(Rag962* self, const U32* ids, U32 count)
{
    auto rig = self->m_pSkel->field_40;
    for (I32 i = 0, n = rig->m_count; i < n; ++i) {
        auto body = self->m_pSkel->field_30[i];
        if (body < 0) continue;
        auto name = Field962<uintptr_t*>(rig, 0x28)[2 * i] & ~uintptr_t(1);
        auto id = StringToStringId((const char*)name, true);
        for (U32 j = 0; j < count; ++j)
            if (ids[j] == id) Field962<U8*>(self, 0xf0)[body] = 0;
    }
}

// @func 0x00940550
void sub_0940550(Rag962* self, Body962* entity)
{
    if (!entity) return;
    auto& count = Field962<U32>(self, 0x250);
    auto bodies = &Field962<Body962*>(self, 0x150);
    for (U32 i = 0; i < count; ++i)
        if (bodies[i] == entity) return;
    RECON_ASSERT(count < 32, "m_numIgnoreOtherBodies < kMaxIgnoreBodies",
                 RAGDOLL_FILE, "DisregardCollisionsWith", 0x638);
    bodies[count++] = entity;
    sub_08e3df0();
    sub_0e26c80(entity);
    sub_08e40f0();
}

// @func 0x00940600
void sub_0940600(Rag962* self, const RigidBody* body)
{
    if (body) sub_0940550(self, Field962<Body962*>(body, 0x40));
}

// @func 0x00940f60
void sub_0940f60(Rag962* self, bool enabled)
{
    auto& flag = Field962<bool>(self, 0x268);
    if (flag == enabled) return;
    flag = enabled;
    if (enabled || !self->field_50) return;
    auto owner = Owner962(self);
    Slot962<const char*(*)(Process*)>(owner, 0x30)(owner);
    sub_0a74fc0();
    for (U32 i = 0, n = sub_08d2850(self); i < n; ++i)
        sub_0941c40(self->field_c8 + i);
    if (Field962<bool>(self, 0x274)) sub_0942790(self);
    if (!g_1520a10) sub_0941da0(self->field_c8);
    if (g_1520ac4)
        Field962<Unk_JointedBodyPenetration*>(self, 0x128)->sub_097b240();
}

// @func 0x00942650
void Unk_14e87b8::vf_90(void* context)
{
    PhysicalizeInternal(this, context);
    for (U32 i = 0; i < sub_08d2850(this); ++i) {
        auto body = Field962<Body962*>(field_c8 + i, 0x20);
        if (Field962<U8>(field_c8 + i, 0x44) & 2) sub_0f6acc0(body, 4, 1, 0);
        if (auto layer = Field962<U32>(field_c8 + i, 0x40))
            sub_08e9800(body, layer, false);
    }
    if (Field962<bool>(this, 0x274) && !Field962<bool>(this, 0x268)) sub_0942790(this);
    Field962<bool>(this, 0x276) = false;
}

// @func 0x009428c0
void sub_09428c0(Rag962* self, bool enabled)
{
    if (self->field_275 == enabled) return;
    self->field_275 = enabled;
    if (enabled) {
        if (g_16bc969) sub_0a30870((Unk_1568970*)g_1524a70.field_20, 1);
        sub_09429d0(self, 0, .2f);
        if (!self->field_278) {
            sub_0940a60(self, nullptr);
            self->field_278 = true;
        }
        Field962<bool>(self, 0xb3) = true;
    }
    if (self->field_50)
        sub_093bb10((Skel962*)self->field_50, Field962<float>(self, 0x124));
}

// @func 0x00944680
void sub_0944680(Rag962* self, U32 index, void*, Body962* entity)
{
    if (!Field962<U8>(self, 0x268)) return;
    auto state = Field962<U8*>(self, 0xc0) + index * 2;
    if (state[0]) {
        state[1] = 0;
        return;
    }
    U32 kind = Field962<U32>(entity, 0x18) & 3;
    if (kind == 1 || kind == 2) {
        auto& handle = kind == 1 ? Field962<Unk_ProcessHandle>(sub_0904fa0(entity), 0x88)
                                 : Field962<Unk_ProcessHandle>(sub_08da690(entity), 0x30);
        auto other = sub_07ba100(Unk_ProcessFromHandle(handle.m_pRec, handle.m_id));
        if (other && Field962<U8>(other, 0x3ff) != 1) return;
    }
    sub_0940f60(self, false);
}

// @func 0x009456b0
void Unk_14e87b8::vf_88(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    sub_08d8740(this, delta, lo, hi);
    auto fix = [&](void* obj, U32 offset) {
        auto& p = Field962<uintptr_t>(obj, offset);
        if (p && p >= lo && p < hi) p += delta;
    };
    fix(this, 0xc0);
    fix(this, 0xf8);
    if (auto probes = Field962<void*>(this, 0x128)) {
        fix(probes, 0x10);
        fix(probes, 0x18);
        fix(probes, 0x20);
        fix(probes, 0x100);
    }
    fix(this, 0x128);
    fix(this, 0xc8);
    fix(this, 0xf0);
    fix(this, 0x130);
    fix(this, 0x138);
    fix(this, 0x140);
}

static inline __m128 Unit962(__m128 q)
{
    return _mm_mul_ps(q, Rsqrt962(_mm_dp_ps(q, q, 0xff)));
}

static inline __m128 Inverse962(__m128 q)
{
    return _mm_xor_ps(q, _mm_setr_ps(-0.f, -0.f, -0.f, 0.f));
}

// @func 0x0093e390
void LimitOverallVelocity(Skel962* skel)
{
    U32 n = skel->m_numBodies;
    RECON_ASSERT(n < 33, "numBodies < 33", RAGDOLL_FILE, "LimitOverallVelocity", 0x3ba);
    __m128 velocities[32];
    auto sum = _mm_setzero_ps();
    for (U32 i = 0; i < n; ++i) {
        velocities[i] = Field962<__m128>(Entity962(skel, i), 0x230);
        sum = _mm_add_ps(sum, velocities[i]);
    }
    auto count = _mm_set1_ps(float(n));
    auto reciprocal = _mm_rcp_ps(count);
    reciprocal = _mm_add_ps(reciprocal, _mm_mul_ps(reciprocal,
                    _mm_sub_ps(_mm_set1_ps(1.f), _mm_mul_ps(count, reciprocal))));
    auto average = _mm_mul_ps(sum, reciprocal);
    auto gravity = Field962<__m128>(g_16982c0.m_pWorld, 0x20);
    auto lenSq = _mm_dp_ps(gravity, gravity, 0x7f);
    auto direction = _mm_and_ps(_mm_cmpgt_ps(lenSq, _mm_set1_ps(1.e-30f)),
                                _mm_mul_ps(gravity, Rsqrt962(lenSq)));
    auto speed = _mm_cvtss_f32(_mm_dp_ps(average, direction, 0x71));
    float magnitude = __builtin_fabsf(speed);
    if (!(magnitude > g_1520a0c)) return;
    auto correction = _mm_mul_ps(direction, _mm_set1_ps((magnitude - g_1520a0c) * (speed < 0 ? -1.f : 1.f)));
    for (U32 i = 0; i < n; ++i) {
        auto body = Entity962(skel, i);
        auto v = _mm_sub_ps(velocities[i], correction);
        sub_0f69180(body);
        auto motion = (U8*)body + 0x150;
        Slot962<void(*)(void*, const __m128*)>(motion, 0x88)(motion, &v);
    }
}

// @func 0x0093e920
void sub_093e920(Skel962* skel, const Pose962* pose)
{
    U32 n = skel->field_40->m_count;
    auto local = (Pose962*)__builtin_alloca(n * sizeof(Pose962) + 16);
    local[0] = pose[0];
    for (U32 i = 1; i < n; ++i) {
        I32 p = Field962<I16*>(skel->field_40, 0x18)[i];
        local[i].m_rotation = Unit962(Product962(Inverse962(pose[p].m_rotation), pose[i].m_rotation));
    }
    sub_0e14690(skel, local);
}

// @func 0x0093e730
void sub_093e730(Skel962* skel, void* cache, void* mapper, NdGameObject* owner, bool)
{
    U32 n = skel->field_40->m_count;
    for (U32 i = 0; i < n; ++i) {
        I32 index = skel->field_30[i];
        if (index <= 0 || index > Field962<I32>(skel, 0x28)) continue;
        auto constraint = Field962<void**>(skel, 0x20)[index - 1];
        if (!constraint) continue;
        auto data = Field962<void*>(constraint, 0x18);
        I32 kind = Slot962<I32(*)(void*)>(data, 0x60)(data);
        if (kind != 7 && kind != 2) continue;
        auto motor = Field962<void*>(data, kind == 7 ? 0x100 : 0xd0);
        Field962<bool>(data, 0xc2) = motor && Field962<float>(motor, 0x14) > 0;
        Field962<bool>(data, kind == 7 ? 0x122 : 0xda) = Field962<float>(data, kind == 7 ? 0x128 : 0xe0) > 0;
        if (auto internal = Field962<void*>(constraint, 0x60))
            if (auto runtime = Field962<void*>(internal, 0x30))
                __builtin_memset(runtime, 0, kind == 7 ? 48 : 16);
    }
    auto pose = (Pose962*)__builtin_alloca(n * sizeof(Pose962) + 16);
    sub_093db90(cache, skel->field_40, pose, mapper, owner, false);
    sub_093e920(skel, pose);
}

// @func 0x0093ea50
Unk_HkShape* sub_093ea50(const Unk_HkShape* shape, float scale)
{
    using Ref = Unk_HkReferencedObject;
    auto f = _mm_set1_ps(scale);
    auto radius = [&]() { return scale * Field962<float>(shape, 0x18); };
    switch (shape->m_type) {
    case 0: {
        auto copy = (Unk_HkShape*)Ref::operator new(0x28);
        sub_0f45f30(copy, radius());
        return copy;
    }
    case 3: {
        auto extent = _mm_mul_ps(f, Field962<__m128>(shape, 0x20));
        auto copy = (Unk_HkShape*)Ref::operator new(0x30);
        sub_0f3e7f0(copy, &extent, radius());
        return copy;
    }
    case 4: {
        auto a = _mm_mul_ps(f, Field962<__m128>(shape, 0x20));
        auto b = _mm_mul_ps(f, Field962<__m128>(shape, 0x30));
        auto copy = (Unk_HkShape*)Ref::operator new(0x40);
        sub_0f3edd0((Unk_971Capsule*)copy, &a, &b, radius());
        return copy;
    }
    case 10: {
        auto child = sub_093ea50(Field962<Unk_HkShape*>(shape, 0x28), scale);
        auto offset = _mm_mul_ps(f, Field962<__m128>(shape, 0x40));
        auto copy = (Unk_HkShape*)Ref::operator new(0x50);
        sub_0f3e770(copy, 10, child, 0, Field962<float>(child, 0x18));
        Field962<const U8*>(copy, 0) = vt_01504fc0 + 0x10;
        Field962<__m128>(copy, 0x40) = _mm_blend_ps(offset, _mm_setzero_ps(), 8);
        Field962<U32>(copy, 0x30) = 0;
        return copy;
    }
    default:
        RECON_ASSERTF(false, "0", RAGDOLL_FILE, "CloneShape", 0x47a,
                     "Ragdoll scaling for '%s' shape type is not supported", sub_0f398e0(shape->m_type));
        return nullptr;
    }
}

// @func 0x00940830
void sub_0940830(Rag962* self)
{
    if (!self->field_50) return;
    auto body = Field962<RigidBodyHandle>(self, 0x258).ToBody();
    const __m128* transform = nullptr;
    U32 damping = 0;
    if (body && Field962<bool>(self, 0x277)) {
        auto owner = sub_0a6c2d0(body);
        Unk_BoxedValue result, args[4] = {};
        sub_0a71ca0(&result, nullptr, 0, 0xdd1aa255,
                     owner ? Field962<Unk_ProcessHandleRec*>(owner, 0x78) : nullptr, owner ? owner->field_8c : 0,
                     args, args + 1, args + 2, args + 3);
        if (result.m_type && U8(result.m_value)) damping = g_1520a6c;
        auto entity = Field962<Body962*>(body, 0x40);
        if (entity && InWorld962(entity)) transform = &Field962<__m128>(entity, 0x1b0);
    }
    sub_093ba30((Skel962*)self->field_50, transform, damping);
}

// @func 0x0093dee0
void RagdollSetPoseAndVelocitiesSingleBody(Body962* body, const Pose962* start, const Pose962* end,
                                          const __m128* parentVelocity, float dt, float rate, __m128 maxSpeed)
{
    Pose962 a = {start->m_translation, Unit962(start->m_rotation), _mm_set1_ps(1.f)};
    Pose962 b = {end->m_translation, Unit962(end->m_rotation), end->m_scale};
    RECON_ASSERT(sub_0e214a0(&a), "rbTransformA.isOk()", RAGDOLL_FILE,
                 "RagdollSetPoseAndVelocitiesSingleBody", 0x32d);
    RECON_ASSERT(sub_0e214a0(&b), "rbTransformB.isOk()", RAGDOLL_FILE,
                 "RagdollSetPoseAndVelocitiesSingleBody", 0x32e);
    auto linear = _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(b.m_translation, a.m_translation));
    auto delta = Unit962(Product962(b.m_rotation, Inverse962(a.m_rotation)));
    auto lenSq = _mm_dp_ps(delta, delta, 0x7f);
    auto angular = _mm_setzero_ps();
    if (_mm_cvtss_f32(lenSq) > _mm_cvtss_f32(g_1c06690[32])) {
        float w = _mm_cvtss_f32(_mm_shuffle_ps(delta,delta,0xff));
        float angle = __builtin_fabsf(w) >= 1.f ? 0.f : __builtin_acosf(__builtin_fabsf(w));
        auto axis = _mm_mul_ps(delta, Rsqrt962(lenSq));
        if (w < 0.f) axis = _mm_xor_ps(axis, _mm_set1_ps(-0.f));
        angular = _mm_mul_ps(axis, _mm_set1_ps(2.f * angle * rate));
    }
    auto relative = _mm_sub_ps(linear, *parentVelocity);
    auto speedSq = _mm_dp_ps(relative, relative, 0x7f);
    auto speed = _mm_andnot_ps(_mm_cmple_ps(speedSq, _mm_setzero_ps()), _mm_mul_ps(speedSq, Rsqrt962(speedSq)));
    auto reciprocal = _mm_rcp_ps(speed);
    reciprocal = _mm_mul_ps(reciprocal, _mm_sub_ps(_mm_set1_ps(2.f), _mm_mul_ps(speed, reciprocal)));
    auto scale = _mm_mul_ps(_mm_min_ps(speed, maxSpeed), reciprocal);
    scale = _mm_blendv_ps(_mm_set1_ps(1.f), scale, _mm_cmpgt_ps(speed, _mm_set1_ps(.0001f)));
    linear = _mm_add_ps(*parentVelocity, _mm_mul_ps(relative, scale));
    auto position = _mm_sub_ps(b.m_translation, _mm_mul_ps(_mm_set1_ps(dt), linear));
    auto motion = (U8*)body + 0x150;
    using SetVector = void(*)(void*, const __m128*);
    Slot962<SetVector>(motion, 0x68)(motion, &position);
    Slot962<SetVector>(motion, 0x70)(motion, &a.m_rotation);
    sub_0f69180(body);
    Slot962<SetVector>(motion, 0x88)(motion, &linear);
    sub_0f69180(body);
    Slot962<SetVector>(motion, 0x90)(motion, &angular);
}

// @func 0x00943db0
void sub_0943db0(Rag962* self, bool enabled)
{
    auto& active = Field962<bool>(self, 0x274);
    if (active == enabled) return;
    active = enabled;
    if (!self->field_50) return;
    if (enabled) {
        if (!Field962<U8>(self, 0x268)) sub_0942790(self);
    } else if (auto controller = Field962<void*>(self, 0x288)) {
        sub_0e14c40(controller);
        tls_m018->m_pHeap->BlockFree(controller, 0x78);
        Field962<void*>(self, 0x288) = nullptr;
    }
}

static inline __m128 Reciprocal962(__m128 x)
{
    auto r = _mm_rcp_ps(x);
    return _mm_mul_ps(r, _mm_sub_ps(_mm_set1_ps(2.f), _mm_mul_ps(x,r)));
}

static inline Pose962 Relative962(const Pose962& parent, const Pose962& child)
{
    __m128 inversePosition;
    sub_0e24cf0(&inversePosition, &parent.m_rotation, &parent.m_translation);
    auto q = Inverse962(parent.m_rotation);
    auto s = _mm_blend_ps(Reciprocal962(parent.m_scale), _mm_setzero_ps(), 8);
    Pose962 local;
    local.m_translation = _mm_sub_ps(Rotate962(q, child.m_translation), inversePosition);
    local.m_rotation = Product962(q, child.m_rotation);
    local.m_scale = _mm_mul_ps(s, child.m_scale);
    return local;
}

// @func 0x00943ee0
void sub_0943ee0(Rag962* self)
{
    auto body = Field962<RigidBodyHandle>(self, 0x258).ToBody();
    auto platform = body && sub_0a6c2b0(body) ? Field962<Body962*>(body, 0x40) : nullptr;
    auto& controller = Field962<void*>(self, 0x288);
    if (Field962<U8>(self, 0x276)) {
        sub_0e14d30(controller, platform);
        return;
    }
    auto& rig = ((Skel962*)self->field_50)->field_40;
    U32 n = rig->m_count;
    auto local = (Pose962*)__builtin_alloca(n * sizeof(Pose962) + 16);
    auto& pose = Field962<Pose962*>(self, 0x40);
    local[0] = pose[0];
    for (U32 i = 1; i < n; ++i) {
        I32 p = Field962<I16*>(rig, 0x18)[i];
        local[i] = Relative962(pose[p], pose[i]);
    }
    auto settings = Field962<void*>(self, 0x280);
    auto config = settings ? Field962<void*>(settings, 0x20) : nullptr;
    auto defaults = config ? Field962<void*>(config, 0) : nullptr;
    auto params = Field962<U8*>(controller, 0);
    __builtin_memcpy(params, defaults ? defaults : g_1520a18 + 5, 0x3c);
    if (config) {
        for (U32 i = 0; i < Field962<U32>(config, 0x10); ++i) {
            auto record = Field962<U8*>(config, 8) + 24 * i;
            if (auto overrideData = Field962<void*>(record, 0x10))
                __builtin_memcpy(params + (i + 1) * 0x3c, overrideData, 0x3c);
        }
    }
    sub_0e14d80(controller, local, g_1550120, platform, nullptr, g_16982c0.field_5a0);
}

// @func 0x00944250
void Unk_14e87b8::vf_50()
{
    if (!g_1520ac4 || Field962<U32>(this, 0x7c) != 3 || !(g_16982c0.field_5a0 > 0) ||
        sub_08d5aa0(this) || (Field962<U32>(this, 0x120) >= 150 && !g_16e4371))
        return;
    RECON_ASSERT(((Skel962*)field_50)->field_40->m_count <= 64,
                 "m_pRagdoll->getNumBones() <= 64", RAGDOLL_FILE, "PostHavokStep", 0xac7);
    Pose962 pose[64];
    sub_08e4320();
    sub_0e156c0(field_50, pose);
    sub_08e43c0();
    Locator loc;
    loc.m_pos.m = _mm_setzero_ps();
    loc.m_rot.m = _mm_set_ps(1,0,0,0);
    auto probes = Field962<Unk_JointedBodyPenetration*>(this, 0x128);
    probes->sub_097b3d0(pose, loc, (const Unk_PenetrationOwner*)Owner962(this));
}

static inline bool SameGroup962(Rag962* self, Body962* entity)
{
    U32 data = Field962<U32>(entity, 0x18);
    return (data & 3) == 2 && ((data >> 2) & 0x3ff) == Field962<U32>(self, 0xa4)
        && ((data >> 12) & 0x3f) == Field962<U8>(self, 0xa8);
}

static inline bool Ignore962(Rag962* self, Body962* other)
{
    for (U32 i = 0; i < Field962<U32>(self, 0x250); ++i)
        if (Field962<Body962*>(self, 0x150 + i * 8) == other) return true;
    return false;
}

static inline NdGameObject* ContactOwner962(RigidBody* body)
{
    auto& h = Field962<Unk_ProcessHandle>(body, 0x88);
    auto p = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    return p ? Slot962<NdGameObject*(*)(Process*)>(p, 0x438)(p) : nullptr;
}

// @func 0x00944430
void Unk_14e87b8::vf_58(Body962* entity, Body962* other, const Unk_ContactCallbackInfo& info)
{
    if (field_275 && !SameGroup962(this, other)) {
        if (Ignore962(this, other)) return;
        auto point = Field962<void*>(info.m_pEvent, 0x20);
        auto index = GetBodyIndex(this, entity);
        if (Field962<float>(point, 0x1c) < 0)
            sub_0944680(this, index, nullptr, other);
        if (auto body = sub_0904fa0(other)) {
            if (auto obj = ContactOwner962(body)) {
                if (auto platform = sub_07e54d0(obj)) sub_0940a60(this, platform);
            } else sub_0940a60(this, nullptr);
        }
        field_278 = false;
        Field962<bool>(this, 0x269) = true;
        auto names = Field962<uintptr_t*>(Field962<void*>(this, 0x10), 0x28);
        StringToStringId((const char*)(names[index * 2] & ~uintptr_t(1)), true);
    }
    sub_08d8560(this, entity, other, info);
}

// @func 0x00944790
void Unk_14e87b8::vf_60(Body962* entity, Body962* other, const Unk_ContactCallbackInfo& info)
{
    if (SameGroup962(this, other) || Ignore962(this, other)) return;
    for (U32 i = 0; ; ++i) {
        auto manifold = Field962<U8*>(info.m_pEvent, 0x18);
        auto points = manifold + 0x10;
        if (i >= U32((Field962<U8*>(manifold, 0) - points) / 0x30)) break;
        auto normal = Field962<__m128>(points + i * 0x30, 0x10);
        if (info.m_isB) normal = Inverse962(normal);
        float distance = _mm_cvtss_f32(_mm_shuffle_ps(normal,normal,0xff));
        if (!(distance < 0)) continue;
        sub_0944680(this, GetBodyIndex(this, entity), nullptr, other);
        __m128 direction = normal;
        sub_0e24c70(&direction, &g_1512ea8.m_ws.m_qTrans.m_rotation, &direction);
        direction = _mm_mul_ps(direction, Rsqrt962(_mm_dp_ps(direction,direction,0x7f)));
        auto correction = _mm_mul_ps(direction, _mm_set1_ps(-distance));
        auto& accumulated = Field962<__m128>(this, 0x100);
        auto dot = _mm_dp_ps(accumulated, correction, 0x7f);
        dot = _mm_min_ps(_mm_max_ps(dot, _mm_setzero_ps()), _mm_set1_ps(1.f));
        accumulated = _mm_add_ps(accumulated, _mm_sub_ps(correction, _mm_mul_ps(accumulated, dot)));
        auto& depth = Field962<float>(this, 0x110);
        if (depth < -distance) depth = -distance;
        ++Field962<U32>(this, 0x114);
        if (auto body = sub_0904fa0(other))
            if (auto obj = ContactOwner962(body)) {
                U32 id = Field962<U32>(obj, 0x30);
                if (id == 0xdc984a89) Field962<bool>(this, 0x26b) = true;
                if (id == 0xdfddf753) Field962<bool>(this, 0x26a) = true;
            }
    }
    sub_08d85c0(this, entity, other, info);
}

#include "unk/ndlib-fx.h"

// @func 0x0093f870
void Unk_14e87b8::vf_10(Process* owner, const Skel962* skel, void* forward, void* reverse, U32 compositeIndex,
                        float f0, float f1, bool a6, U32 a7, void*, bool a9, bool a10, void* a11, I32, I32)
{
    bool buoyant = a9 || a10;
    Init(this, (NdGameObject*)owner, (Skel962*)skel, forward, reverse, compositeIndex, f0, f1,
         a6, a7, nullptr, buoyant, a10, a11, false, false);
    Field962<bool>(this, 0x268) = true;
    Field962<bool>(this, 0x269) = false;
    Field962<bool>(this, 0xb3) = true;
    Field962<__m128>(this, 0x100) = _mm_setzero_ps();
    Field962<float>(this, 0x118) = g_16e1ef0;
    Field962<float>(this, 0x11c) = 0;
    Field962<float>(this, 0x124) = g_1520a18[4];
    Field962<U32>(this, 0x120) = 0;
    Field962<U8>(this, 0xae) = 0;
    __builtin_memset((U8*)this + 0x26a, 0, 4);
    Field962<bool>(this, 0x26e) = a10;
    Field962<bool>(this, 0x26f) = true;
    Field962<bool>(this, 0x274) = true;
    Field962<bool>(this, 0x270) = false;
    Field962<bool>(this, 0x271) = true;
    Field962<bool>(this, 0x272) = false;
    Field962<bool>(this, 0x273) = false;
    field_275 = false;
    Field962<bool>(this, 0x276) = false;
    Field962<bool>(this, 0x277) = true;
    field_278 = true;
    Field962<bool>(this, 0x279) = false;
    Field962<U32>(this, 0x27c) = 0;
    Field962<void*>(this, 0x280) = nullptr;
    Field962<void*>(this, 0xd0) = nullptr;
    Field962<__m128>(this, 0xe0) = _mm_setzero_ps();
    field_c8 = new Def962[sub_08d2850(this)];
    for (U32 i = 0; i < sub_08d2850(this); ++i) {
        auto names = Field962<uintptr_t*>(Field962<void*>(this, 0x10), 0x28);
        auto id = StringToStringId((const char*)(names[i * 2] & ~uintptr_t(1)), true);
        sub_093fd50(field_c8 + i, i, id, Field962<float>(this, 0xa0));
    }
    Field962<void*>(this, 0x288) = nullptr;
    auto& mask = Field962<U8*>(this, 0xf0);
    mask = new U8[sub_08d2850(this)];
    __builtin_memset(mask, 1, sub_08d2850(this));
    auto& states = Field962<U16*>(this, 0xc0);
    states = new U16[sub_08d2850(this)];
    __builtin_memset(states, 0, sub_08d2850(this) * 2ull);
    auto ignore = (U8*)this + 0x150;
    __builtin_memset(ignore, 0, 0x100);
    auto probes = (Unk_JointedBodyPenetration*)::operator new(0x110);
    __builtin_memset(probes, 0, 0x110);
    sub_0935bc0((Unk_CastJob*)probes->m_castJob);
    Field962<Unk_JointedBodyPenetration*>(this, 0x128) = probes;
    probes->sub_097b170(Field962<Unk_HkaSkeleton*>(this, 0x10), ignore);
    sub_093fda0(this, Skeleton962(sub_07dea90(owner)));
    if (buoyant) {
        U32 n = sub_08d2850(this);
        auto storage = (U8*)::operator new[](16 + n * sizeof(Unk_RagdollBodyState));
        Field962<U64>(storage, 8) = n;
        auto states = (Unk_RagdollBodyState*)(storage + 16);
        for (U32 i = 0; i < n; ++i) sub_08f3b40((Unk_FloatCtrl*)(states + i));
        field_f8 = states;
    } else field_f8 = nullptr;
}

struct MotorSettings962 {
    float values[15];
};
struct MotorGroup962 {
    U32* ids;
    U32 count;
    MotorSettings962* settings;
};
struct MotorConfig962 {
    MotorSettings962* defaults;
    MotorGroup962* groups;
    U32 count;
};

template<class T>
struct Array962 {
    T* data;
    I32 size;
    U32 capacity;
    void reserve(I32 n)
    {
        I32 old = capacity & 0x3fffffff;
        if (n > old)
            sub_0e1bfd0(&g_1c06680, this, n > 2 * old ? n : 2 * old, sizeof(T));
    }
};

// @func 0x00945db0
void sub_0945db0(Rag962* self)
{
    auto& controller = Field962<void*>(self, 0x288);
    if (!controller) return;
    auto settings = Field962<void*>(self, 0x280);
    auto config = settings ? Field962<MotorConfig962*>(settings, 0x20) : nullptr;
    auto& params = Field962<Array962<MotorSettings962>>(controller, 0);
    I32 count = config ? config->count + 1 : 1;
    params.reserve(count);
    for (I32 i = params.size; i < count; ++i)
        params.data[i] = {{.17f, 0, 1, 10000, 1, 10000, .6f, .05f, 1.4f, 1.8f, .1f, .3f, .3f, .03f, .1f}};
    params.size = count;
    if (!config || !config->count) {
        Field962<Array962<I32>>(controller, 0x10).size = 0;
        return;
    }
    sub_07dea90(Owner962(self));
    U32 n = sub_08d2850(self);
    auto& ids = Field962<Array962<I32>>(controller, 0x10);
    ids.reserve(n);
    ids.size = n;
    for (U32 i = 0; i < n; ++i) {
        auto id = sub_08d5b20(self, i);
        I32 group = 0;
        for (U32 j = 0; j < config->count && !group; ++j) {
            auto& g = config->groups[j];
            for (U32 k = 0; k < g.count; ++k)
                if (g.ids[k] == id) {
                    group = g.settings ? I32(j + 1) : -1;
                    break;
                }
        }
        Field962<Array962<I32>>(controller, 0x10).data[i] = group;
    }
}

// @func 0x009458e0
void sub_09458e0(Rag962* self, float blend)
{
    if (self->field_50) sub_08e3df0();
    auto& split = Field962<bool>(self, 0x279);
    split = false;
    U32 n = sub_08d2850(self);
    auto& settings = Field962<void*>(self, 0x280);
    if (settings) {
        sub_08da860(self, Field962<void*>(settings, 0x18), blend);
        sub_0943db0(self, Field962<void*>(settings, 0x20) != nullptr);
        auto& count = Field962<U32>(settings, 8);
        auto indices = (I16*)__builtin_alloca(count * 2ull + 16);
        auto anim = sub_07dea90(Owner962(self));
        for (U32 i = 0; i < count; ++i) {
            indices[i] = sub_09c78a0(anim, Field962<U32*>(settings, 0)[i]);
            if (indices[i] < 0)
                sub_0bedd70("Joint %s from ragdoll control settings %s not found in the skeleton", "", "");
        }
        for (U32 i = 0; i < n; ++i) {
            I16 joint = sub_08d5cb0(self, i);
            U32 k = 0;
            while (k < count && indices[k] != joint) ++k;
            sub_09455f0(self, i, k < count);
            auto& flags = Field962<U8>(self->field_c8 + i, 0x44);
            flags = (flags & ~4) | (Field962<U8>(settings, 0x28) << 2);
        }
        if (Field962<U8>(self, 0xb9)) {
            auto skel = self->m_pSkel;
            for (U32 i = 0; i < n; ++i) {
                if (!(Field962<U8>(self->field_c8 + i, 0x44) & 2)) continue;
                I32 joint = -1;
                for (I32 j = 0; j < Field962<I32>(skel, 0x38); ++j)
                    if (skel->field_30[j] == I32(i)) { joint = j; break; }
                I32 parent = Field962<I16*>(skel->field_40, 0x18)[joint];
                if (parent >= 0 && !(Field962<U8>(self->field_c8 + skel->field_30[parent], 0x44) & 2)) {
                    split = true;
                    break;
                }
            }
        }
    } else {
        sub_08da860(self, nullptr, blend);
        sub_0943db0(self, true);
        for (U32 i = 0; i < n; ++i) {
            sub_09455f0(self, i, false);
            Field962<U8>(self->field_c8 + i, 0x44) &= ~4;
        }
    }
    if (self->field_50) sub_08e40f0();
    if (Field962<U8>(self, 0x274)) sub_0945db0(self);
    if (Field962<U8>(self, 0xb9)) {
        auto p = Field962<Unk_ProcessHandleRec*>(self, 0x30)->m_pProcess;
        auto owner = Unk_ProcessFromHandle(Field962<Unk_ProcessHandleRec*>(self, 0x30), p->field_8c);
        Field962<Unk_CompositeBodyData*>(owner, 0x210)->field_00_lo |= 0x20;
    }
}

// @func 0x0093ecb0
Body962* sub_093ecb0(const Body962* src, float scale)
{
    using Ref = Unk_HkReferencedObject;
    alignas(16) U8 info[0xe0];
    sub_0f6bb90(info);
    sub_0f6a7b0(src, info);
    auto& shape = Field962<Unk_HkShape*>(info, 8);
    shape = sub_093ea50(shape, scale);
    auto body = (Body962*)Ref::operator new(0x2d0);
    sub_0f6a120(body, info);
    ((Ref*)shape)->sub_0e26d90();
    if ((Field962<U8>(src, 0x15c) | 1) == 5) {
        __builtin_memcpy((U8*)body + 0x150, (const U8*)src + 0x150, 0x140);
        if (Field962<void*>(src, 0x278)) {
            auto motion = Ref::operator new(0x140);
            sub_0f6d380(motion);
            Field962<void*>(motion, 0x128) = nullptr;
            Field962<const U8*>(motion, 0) = vt_014e88a8 + 16;
            Field962<void*>(body, 0x278) = motion;
            U16 size = Field962<U16>(motion, 8);
            __builtin_memcpy(motion, Field962<void*>(src, 0x278), 0x140);
            Field962<U16>(motion, 8) = size;
            Field962<U16>(motion, 0xa) = 1;
        }
        Field962<void*>(body, 0x30) = (U8*)body + 0x170;
    }
    auto& dest = Field962<Array962<__m128>>(body, 0xb8);
    auto& props = Field962<Array962<__m128>>(src, 0xb8);
    dest.reserve(props.size);
    for (I32 i = 0; i < props.size; ++i) dest.data[i] = props.data[i];
    dest.size = props.size;
    sub_0e1ddf0((U8*)body + 0xb0, (const char*)(Field962<uintptr_t>(src, 0xb0) & ~uintptr_t(1)));
    Field962<U64>(body, 0x18) = Field962<U64>(src, 0x18);
    return body;
}

template<class T>
struct Temporary962 : Array962<T> {
    T* storage;
    I32 bytes;

    explicit Temporary962(I32 count)
    {
        bytes = (count * sizeof(T) + 127) & ~127;
        auto router = tls_m018;
        auto& next = Field962<U8*>(router, 0x18);
        if (!count) storage = nullptr;
        else if (bytes > Field962<I32>(router, 0x10) || next + bytes > Field962<U8*>(router, 0x20))
            storage = (T*)sub_0e25270(router, bytes);
        else {
            storage = (T*)next;
            next += bytes;
        }
        this->data = storage;
        this->size = 0;
        this->capacity = U32(count) | 0x80000000;
        this->reserve(count);
        this->size = count;
    }

    ~Temporary962()
    {
        auto router = tls_m018;
        auto& next = Field962<U8*>(router, 0x18);
        if (storage == this->data) this->size = 0;
        if (bytes <= Field962<I32>(router, 0x10) && (U8*)storage + bytes == next &&
            storage != Field962<void*>(router, 0x28))
            next = (U8*)storage;
        else sub_0e25650(router, storage, bytes);
        this->size = 0;
        if (I32(this->capacity) >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680, this->data, this->capacity * sizeof(T));
    }
};

// @func 0x0093f1a0
Skel962* sub_093f1a0(const Skel962* src, U32 mode, float scale)
{
    I32 n = src->m_numBodies;
    I32 count = Field962<I32>(src, 0x28);
    Temporary962<Body962*> bodies(n);
    Temporary962<void*> constraints(count);
    bool scaled = __builtin_fabsf(scale - 1.f) > .0001f;
    for (I32 i = 0; i < n; ++i) {
        auto body = Entity962(src, i);
        bodies.data[i] = scaled ? sub_093ecb0(body, scale) : Slot962<Body962*(*)(Body962*)>(body, 0x40)(body);
    }
    auto remap = [&](Body962* entity) {
        I32 index = -1;
        for (I32 j = 0; j < I32(src->m_numBodies); ++j)
            if (Entity962(src, j) == entity) { index = j; break; }
        return bodies.data[index];
    };
    for (I32 i = 0; i < count; ++i) {
        auto c = Field962<void**>(src, 0x20)[i];
        if (!c) {
            constraints.data[i] = nullptr;
            continue;
        }
        auto first = remap(Field962<Body962*>(c, 0x28));
        auto b = Field962<Body962*>(c, 0x30);
        auto second = b ? remap(b) : nullptr;
        constraints.data[i] = sub_0f5e410(c, first, second, mode);
        if (scaled) {
            auto data = Field962<void*>(constraints.data[i], 0x18);
            auto factor = _mm_set1_ps(scale);
            auto p = _mm_mul_ps(factor, *sub_0f642a0(data));
            sub_0f64420(data, &p, 0);
            auto q = _mm_mul_ps(factor, *sub_0f64360(data));
            sub_0f64420(data, &q, 1);
        }
    }
    using Ref = Unk_HkReferencedObject;
    auto copy = (Skel962*)Ref::operator new(0x48);
    sub_0e15240(copy, &bodies, &constraints, src->field_40, &src->field_30);
    for (I32 i = 0; i < n; ++i) ((Ref*)bodies.data[i])->sub_0e26d90();
    for (I32 i = 0; i < count; ++i)
        if (auto c = (Ref*)constraints.data[i]) c->sub_0e26d90();
    return copy;
}

static inline Pose962 Compose962(const Pose962& a, const Pose962& b)
{
    return {a.m_translation + Rotate962(a.m_rotation, b.m_translation),
            Product962(a.m_rotation, b.m_rotation), a.m_scale * b.m_scale};
}

static inline void Normalize962(Pose962& p)
{
    float epsilon = _mm_cvtss_f32(g_1c06690[31]);
    if (!(__builtin_fabsf(_mm_cvtss_f32(g_1c06690[2])) >= epsilon)) {
        p = {_mm_setzero_ps(), g_1c06690[29], g_1c06690[2]};
        return;
    }
    auto inv = Reciprocal962(g_1c06690[2]);
    p.m_translation *= inv;
    p.m_scale *= inv;
    p.m_rotation = _mm_cvtss_f32(_mm_dp_ps(p.m_rotation, p.m_rotation, 0xf1)) >= epsilon
        ? Unit962(p.m_rotation) : g_1c06690[29];
    if (_mm_cvtss_f32(_mm_dp_ps(p.m_scale, p.m_scale, 0x71)) < epsilon)
        p.m_scale = g_1c06690[2];
}

// @func 0x0093d080
void sub_093d080(Unk_RagdollMapping* mapping, const Unk_JointedBodySkelB* rig, Pose962* out, const void* mapper)
{
    auto& world = g_16982c0.m_ws.m_qTrans;
    Pose962 ws = {world.m_translation, world.m_rotation, g_1c06690[2]};
    auto bind = Field962<Pose962*>(rig, 0x38);
    auto parents = Field962<U16*>(rig, 0x18);
    auto root = [&]() {
        auto loc = mapping->GetMappedLocWs(0);
        out[0] = Relative962(ws, {loc.m_pos.m, loc.m_rot.m, bind[0].m_scale});
    };
    for (I32 i = 0; i < Field962<I32>(mapper, 0x18); ++i) {
        auto entry = Field962<U8*>(mapper, 0x10) + 0x40 * i;
        I16 src = Field962<I16>(entry, 0), dst = Field962<I16>(entry, 2);
        if (src >= 0) {
            auto loc = mapping->GetMappedLocWs(src);
            Pose962 base = {loc.m_pos.m, loc.m_rot.m, g_1c06690[2]};
            out[dst] = Relative962(ws, Compose962(base, Field962<Pose962>(entry, 0x10)));
        } else if (dst > 0) {
            auto p = parents[dst];
            out[dst] = Compose962(out[p], Relative962(bind[p], bind[dst]));
            out[dst].m_scale = bind[dst].m_scale;
        } else if (!dst) {
            root();
        }
    }
    for (I32 i = 0; i < Field962<I32>(mapper, 0x38); ++i) {
        U16 dst = Field962<U16*>(mapper, 0x30)[i];
        if (dst == 0xffff) continue;
        if (!dst) root();
        else {
            out[dst] = Compose962(out[parents[dst]], bind[dst]);
            out[dst].m_scale = bind[dst].m_scale;
        }
    }
    for (U32 i = 0; i < rig->m_count; ++i) Normalize962(out[i]);
}

extern float g_16e1ef4, g_15209fc, g_1520a00;
void sub_0f6a610(Body962*, I32);

// @func 0x00940ac0
void Unk_14e87b8::vf_b0()
{
    auto skel = sub_093f1a0(m_pSkel, 1, Field962<float>(this, 0x88));
    field_50 = skel;
    RECON_ASSERT(skel, "m_pRagdoll", RAGDOLL_FILE, "CreateRagdoll", 0x697);
    auto owner = (NdGameObject*)Owner962(this);
    RECON_ASSERT(owner, "pOwner", RAGDOLL_FILE, "CreateRagdoll", 0x69b);
    CreateRagdollMotors(skel);
    sub_093e730(skel, (U8*)sub_07dea90((Process*)owner) + 0x28,
                Field962<void*>(this, 0x18), owner, Field962<bool>(this, 0xae));
    for (U32 i = 0, n = sub_08d2850(this); i < n; ++i) {
        auto body = EntityS962(skel, i);
        auto constraint = i ? Field962<void**>(skel, 0x20)[i-1] : nullptr;
        if (constraint) sub_0f6a610(body, 0);
        sub_0940ec0(field_c8 + i, body, constraint);
        if (field_f8) {
            auto def = (const Unk_BuoyancyDef*)sub_0bc4d50(0xd72163bc, 0x713ad6ae, nullptr);
            auto ctrl = (Unk_FloatCtrl*)field_f8 + i;
            if (Field962<bool>(this, 0x26e)) {
                sub_08f3be0(ctrl, body, def, g_16e1ef4, 0.f);
                ctrl->field_180 = Field962<U32>(g_1524a70.field_18, 0x38);
            } else {
                sub_08f3be0(ctrl, body, def, g_15209fc, g_1520a00);
            }
        }
    }
    Field962<U32>(this, 0x254) = Field962<U32>(sub_0a74fc0(), 0x10);
    Slot962<void(*)(NdGameObject*)>(owner, 0x30)(owner);
    Field962<U32>(this, 0x11c) = 0;
    if (field_278) {
        auto body = owner->sub_07cdf20();
        auto& handle = Field962<RigidBodyHandle>(this, 0x258);
        if (body && handle.ToBody() != body) {
            sub_0a6dec0(&handle, body);
            sub_0940830(this);
        }
    }
    if (!Field962<bool>(this, 0x268)) {
        Field962<bool>(this, 0x268) = true;
        sub_0940f60(this, false);
    }
    Field962<float>(this, 0x124) = g_1520a18[4];
    if (field_275) sub_093bb10(skel, g_1520a18[4]);
}

static inline __m128 ParentVelocity962(Rag962* self, __m128 position)
{
    auto body = Field962<RigidBodyHandle>(self, 0x258).ToBody();
    auto entity = body ? Field962<Body962*>(body, 0x40) : nullptr;
    if (!entity || !Field962<void*>(entity, 0x10)) return _mm_setzero_ps();
    Pose962 a = {Field962<__m128>(entity, 0x1b0), Field962<__m128>(entity, 0x1d0), g_1c06690[2]};
    Pose962 b = {Field962<__m128>(entity, 0x1c0), Field962<__m128>(entity, 0x1e0), g_1c06690[2]};
    auto local = Rotate962(Inverse962(a.m_rotation), position - a.m_translation) * Reciprocal962(a.m_scale);
    auto next = Rotate962(b.m_rotation, local * b.m_scale) + b.m_translation;
    return (next - position) * _mm_set1_ps(Field962<float>(&g_16982c0, 0x59c));
}

// @func 0x00941140
void Unk_14e87b8::vf_c0()
{
    auto skel = (Skel962*)field_50;
    RECON_ASSERT(skel, "m_pRagdoll", RAGDOLL_FILE, "InitRagdollPose", 0x6e7);
    auto joints = Field962<Pose962*>(this, 0x40);
    auto prev = Field962<Pose962*>(this, 0x48);
    for (U32 i = 0; i < skel->field_40->m_count; ++i) {
        Normalize962(joints[i]);
        Normalize962(joints[i]);
        RECON_ASSERT(sub_0e214a0(joints + i), "m_pHavokJoints[ii].isOk()", RAGDOLL_FILE, "InitRagdollPose", 0x6ed);
    }
    __builtin_memcpy(prev, joints, sub_08d26c0(this) * sizeof(Pose962));
    auto& dt = Field962<float>(&g_16982c0, 0x5a0);
    float rate = dt != 0.f ? Field962<float>(&g_16982c0, 0x59c) : 0.f;
    for (U32 i = 0; i < skel->field_40->m_count; ++i) {
        I32 index = skel->field_30[i];
        if (index < 0) continue;
        auto body = EntityS962(skel, index);
        if (!body) continue;
        auto vel = ParentVelocity962(this, joints[i].m_translation);
        RECON_ASSERT(!(_mm_movemask_ps(_mm_cmpunord_ps(vel, vel)) & 7), "parentVel.isOk3()", RAGDOLL_FILE, "InitRagdollPose", 0x70e);
        RagdollSetPoseAndVelocitiesSingleBody(body, prev + i, joints + i, &vel, dt, rate,
                                              _mm_set1_ps(Field962<float>(this, 0xa0)));
    }
}

// @func 0x00941720
void Unk_14e87b8::PostAnimBlending()
{
    if (!Field962<bool>(this, 0x279) || !field_50 || !field_26d) return;
    auto cache = (Unk_AnimDataSub28*)((U8*)sub_07dea90(Owner962(this)) + 0x28);
    auto root = Field962<BoundFrame>(Owner962(this), 0xd0).GetLocatorWs();
    for (U32 i = 0, n = sub_08d2850(this); i < n; ++i) {
        if (Field962<U8>(sub_08d4bb0(this, i), 0x15c) != 4) continue;
        I32 bone = -1;
        for (I32 j = 0; j < Field962<I32>(m_pSkel, 0x38); ++j) {
            if (m_pSkel->field_30[j] == I32(i)) { bone = j; break; }
        }
        I32 parent = Field962<I16*>(m_pSkel->field_40, 0x18)[bone];
        if (parent < 0 || Field962<U8>(sub_08d4bb0(this, m_pSkel->field_30[parent]), 0x15c) == 4) continue;
        I32 joint = sub_08d5cb0(this, i);
        RECON_ASSERT(joint >= 0, "joint >= 0", RAGDOLL_FILE, "PostAnimBlending", 0x734);
        Locator loc;
        loc.m_pos.m = _mm_setzero_ps();
        loc.m_rot.m = _mm_set_ps(1, 0, 0, 0);
        auto compose = [&](const __m128& q, const __m128& pos) {
            loc.m_pos.m = Rotate962(q, loc.m_pos.m) + pos;
            loc.m_rot.m = Product962(q, loc.m_rot.m);
        };
        for (I32 j = joint; j >= 0; j = sub_09f6e20(cache, j)) {
            auto& x = Field962<Unk_AnimJointSqt*>(this, 0x138)[j];
            compose(x.m_rot.m, x.m_trans.m);
        }
        compose(root.m_rot.m, root.m_pos.m);
        Unk_AnimJointSqt result;
        sub_09dd2d0(cache, &result, joint, &loc, &root);
        sub_09f7160(cache, joint, (Unk_AnimJointXform*)&result);
    }
}

static inline void Blend962(Pose962& value, const Pose962& start, __m128 weight)
{
    value.m_scale = start.m_scale + (value.m_scale - start.m_scale) * weight;
    value.m_translation = start.m_translation + (value.m_translation - start.m_translation) * weight;
    __m128 flip = _mm_cmplt_ps(_mm_dp_ps(start.m_rotation, value.m_rotation, 0xff), _mm_setzero_ps());
    auto signedWeight = _mm_blendv_ps(weight, _mm_setzero_ps() - weight, flip);
    value.m_rotation = Unit962(start.m_rotation * (g_1c06690[2] - weight) + value.m_rotation * signedWeight);
}

// @func 0x00944aa0
void Unk_14e87b8::vf_b8()
{
    auto root = Field962<BoundFrame>(Owner962(this), 0xd0).GetLocatorWs();
    auto& world = g_16982c0.m_ws.m_qTrans;
    auto local = Relative962({world.m_translation, world.m_rotation, g_1c06690[2]},
                             {root.m_pos.m, root.m_rot.m, g_1c06690[2]});
    for (U32 i = 0, n = sub_08d2850(this); i < n; ++i) {
        float amount = (Field962<float>(field_c8 + i, 0x10) + 0.015f) * 30.f;
        auto start = Relative962(local, Field962<Pose962*>(this, 0x48)[i]);
        Blend962(Field962<Pose962*>(this, 0x40)[i], start, _mm_set1_ps(__builtin_fminf(1.f, __builtin_fmaxf(0.f, amount))));
    }
}

extern Locator g_16e1f10;
void sub_0e0dcc0(void*, const void*);
void sub_0e0dd70(void*, const Pose962*, const Pose962*, Pose962*, I32);

// @func 0x00944f10
void sub_0944f10(Rag962* self, const Locator* source, U32 count)
{
    auto skel = (Skel962*)self->field_50;
    if (!skel) return;
    auto root = g_16e1f10;
    ScopedTempAllocator temp(RAGDOLL_FILE, 0, RAGDOLL_FILE);
    I32 n = skel->field_40->m_count;
    auto model = new Pose962[n];
    auto local = new Pose962[n];
    auto input = new Pose962[count];
    for (U32 i = 0; i < count; ++i)
        input[i] = {source[i].m_pos.m, source[i].m_rot.m, g_1c06690[2]};
    auto rig = Field962<void*>(self, 0x10);
    auto bind = Field962<Pose962*>(rig, 0x38);
    auto parents = Field962<I16*>(rig, 0x18);
    Pose962 identity = {_mm_setzero_ps(), g_1c06690[29], g_1c06690[2]};
    for (I32 i = 0; i < n; ++i)
        model[i] = Compose962(parents[i] < 0 ? identity : model[parents[i]], bind[i]);
    auto mapper = Unk_HkReferencedObject::operator new(0x90);
    sub_0e0dcc0(mapper, Field962<void*>(self, 0x18));
    sub_0e0dd70(mapper, input, bind, model, 2);
    ((Unk_HkReferencedObject*)mapper)->sub_0e26d90();
    for (I32 i = n - 1; i >= 0; --i)
        local[i] = Relative962(parents[i] < 0 ? identity : model[parents[i]], model[i]);
    auto world = new Locator[n];
    for (I32 i = 0; i < n; ++i) {
        auto& p = parents[i] < 0 ? root : world[parents[i]];
        world[i].m_pos.m = p.m_pos.m + Rotate962(p.m_rot.m, local[i].m_translation);
        world[i].m_rot.m = Product962(p.m_rot.m, local[i].m_rotation);
    }
    sub_0e14690(skel, local);
    Field962<bool>(self, 0x270) = true;
}

struct MatrixRows962 { __m128 rows[3]; };

static inline Unk_Mat44 Expand962(const MatrixRows962& src)
{
    auto x = src.rows[0], y = src.rows[1], z = src.rows[2], w = _mm_set_ps(1, 0, 0, 0);
    _MM_TRANSPOSE4_PS(x, y, z, w);
    Unk_Mat44 m;
    m.row[0].m = x;
    m.row[1].m = y;
    m.row[2].m = z;
    m.row[3].m = w;
    return m;
}

static inline __m128 Transform962(const Unk_Mat44& m, __m128 v)
{
    return m.row[0].m * _mm_shuffle_ps(v,v,0) + m.row[1].m * _mm_shuffle_ps(v,v,0x55)
         + m.row[2].m * _mm_shuffle_ps(v,v,0xaa) + m.row[3].m * _mm_shuffle_ps(v,v,0xff);
}

static inline Unk_Mat44 Model962(const MatrixRows962& src, const MatrixRows962& ref, const Unk_Mat44& root)
{
    auto a = Expand962(src), b = Expand962(ref);
    auto x = Cross962(b.row[1].m, b.row[2].m), y = Cross962(b.row[2].m, b.row[0].m);
    auto z = Cross962(b.row[0].m, b.row[1].m), t = _mm_setzero_ps();
    auto inv = Reciprocal962(_mm_dp_ps(b.row[2].m, z, 0x7f));
    _MM_TRANSPOSE4_PS(x, y, z, t);
    Unk_Mat44 m;
    m.row[0].m = x * inv;
    m.row[1].m = y * inv;
    m.row[2].m = z * inv;
    m.row[3].m = _mm_set_ps(1,0,0,0);
    m.row[3].m = Transform962(m, _mm_blend_ps(_mm_setzero_ps() - b.row[3].m, m.row[3].m, 8));
    for (auto& r : m.row) r.m = Transform962(root, Transform962(a, r.m));
    return m;
}

// @func 0x0093bef0
void sub_093bef0(const MatrixRows962* src, const MatrixRows962* ref, const Unk_Mat44* root,
                 const Unk_JointedBodySkelB* rig, Pose962* out, const void* mapper)
{
    auto& world = g_16982c0.m_ws.m_qTrans;
    Pose962 ws = {world.m_translation, world.m_rotation, g_1c06690[2]};
    auto bind = Field962<Pose962*>(rig, 0x38);
    auto parents = Field962<U16*>(rig, 0x18);
    auto fromMatrix = [](Unk_Mat44 m, __m128 scale) {
        for (I32 i = 0; i < 3; ++i) m.row[i].m = _mm_blend_ps(m.row[i].m, _mm_setzero_ps(), 8);
        m.row[3].m = _mm_blend_ps(m.row[3].m, _mm_set1_ps(1), 8);
        Unk_Vec4 q;
        sub_0cd1060(&q, m);
        return Pose962{m.row[3].m, q.m, scale};
    };
    for (I32 i = 0; i < Field962<I32>(mapper, 0x18); ++i) {
        auto entry = Field962<U8*>(mapper, 0x10) + 0x40 * i;
        I16 j = Field962<I16>(entry, 0), dst = Field962<I16>(entry, 2);
        if (j >= 0) {
            auto base = fromMatrix(Model962(src[j], ref[j], *root), g_1c06690[2]);
            out[dst] = Relative962(ws, Compose962(base, Field962<Pose962>(entry, 0x10)));
        } else if (dst > 0) {
            auto p = parents[dst];
            out[dst] = Compose962(out[p], Relative962(bind[p], bind[dst]));
            out[dst].m_scale = bind[dst].m_scale;
        } else if (!dst) {
            out[0] = Relative962(ws, fromMatrix(*root, bind[0].m_scale));
        }
        out[dst].m_rotation = Unit962(out[dst].m_rotation);
    }
    for (I32 i = 0; i < Field962<I32>(mapper, 0x38); ++i) {
        U16 dst = Field962<U16*>(mapper, 0x30)[i];
        if (dst == 0xffff) continue;
        if (!dst) out[0] = Relative962(ws, fromMatrix(*root, bind[0].m_scale));
        else {
            out[dst] = Compose962(out[parents[dst]], bind[dst]);
            out[dst].m_scale = bind[dst].m_scale;
        }
    }
    for (U32 i = 0; i < rig->m_count; ++i) {
        Normalize962(out[i]);
        Normalize962(out[i]);
        RECON_ASSERT(sub_0e214a0(out + i), "pHavokJoints[ii].isOk()", RAGDOLL_FILE, "MapToRagdoll", 0x1c8);
    }
}

extern bool g_16e1eff, g_16e1f01;
extern float g_16e1f04;

static inline float Length962(__m128 v)
{
    auto sq = _mm_dp_ps(v, v, 0x7f);
    return _mm_cvtss_f32(sq) <= 0.f ? 0.f : _mm_cvtss_f32(sq * Rsqrt962(sq));
}

// @func 0x00941dd0
void sub_0941dd0(Def962* def, const Pose962* start, const Pose962* end, float dt, float rate,
                 bool hasParent, bool adjust, const Locator* motion, const __m128* angular, bool skip)
{
    auto& time = Field962<float>(def, 0x10);
    auto& flags = Field962<U8>(def, 0x44);
    auto& body = Field962<Body962*>(def, 0x20);
    auto& joint = Field962<void*>(def, 0x28);
    auto& velocity = Field962<__m128>(def, 0);
    auto compute = [&]() {
        if (!hasParent) return _mm_setzero_ps();
        auto pos = Field962<__m128>(body, 0x1a0);
        return (Rotate962(motion->m_rot.m, pos) + motion->m_pos.m - pos) * _mm_set1_ps(rate);
    };
    if (!(time > 0)) {
        if (flags & 2) return;
        if (g_16e1eff) {
            auto a = start->m_translation, b = end->m_translation;
            sub_08e22c0(&a);
            sub_08e22c0(&b);
        }
        velocity = compute();
        RECON_ASSERT(!(_mm_movemask_ps(_mm_cmpunord_ps(velocity, velocity)) & 7), "m_parentVel.isOk3()", RAGDOLL_FILE, "Update", 0x85e);
        auto& limit = Field962<float>(def, 0x38);
        auto v = velocity;
        RagdollSetPoseAndVelocitiesSingleBody(body, start, end, &v, dt, rate, _mm_set1_ps(limit));
        limit += limit;
        if (joint && Field962<I32>(def, 0x30)) {
            __m128 a, b;
            sub_0f5ee50(joint, &a, &b);
            if (Length962(b - a) < .07f) {
                __m128 local;
                sub_0e24a20(&local, Field962<__m128*>(Field962<void*>(joint, 0x30), 0x30), &a);
                sub_0f64420(Field962<void*>(joint, 0x18), &local, 1);
            } else {
                RECON_ASSERT(!g_16e1f01, "!g_ragdollAssertOnCorruptJoints", RAGDOLL_FILE, "Update", 0x876);
            }
        }
        return;
    }
    if (joint && !skip) {
        auto& remaining = Field962<float>(def, 0x1c);
        if (remaining > 0) {
            float t = dt >= remaining ? 1.f : dt / remaining;
            remaining = dt >= remaining ? 0.f : remaining - dt;
            float force = sub_093bb90(joint);
            float target = force * (1.f - t) + t * Field962<float>(def, 0x18);
            if (force > 0.f) {
                auto data = Field962<void*>(joint, 0x18);
                I32 type = Slot962<I32(*)(void*)>(data, 0x60)(data);
                if (type == 2 || type == 7) {
                    auto motors = &Field962<void*>(data, type == 2 ? 0xd0 : 0x100);
                    float value = target / force * Field962<float>(motors[0], 0x14);
                    for (I32 i = 0; i < (type == 2 ? 1 : 3); ++i) {
                        Field962<float>(motors[i], 0x10) = -value;
                        Field962<float>(motors[i], 0x14) = value;
                    }
                }
            }
            if (target <= 0.f) flags &= ~1;
        }
        auto& blend = Field962<float>(def, 0x14);
        float elapsed = flags & 4 ? time : blend;
        float value = Field962<float>(def, 0x3c);
        if (elapsed < g_1520a18[2]) {
            float t = __builtin_fminf(1, __builtin_fmaxf(0, elapsed / g_1520a18[2]));
            value = (1.f - t) * g_1520a18[3] + t * value;
        }
        SetConstraint962(joint, value);
        if (blend > 0) {
            if (!(flags & 1)) {
                auto data = Field962<void*>(joint, 0x18);
                I32 type = Slot962<I32(*)(void*)>(data, 0x60)(data);
                if (type == 2 || type == 7) Field962<U8>(data, 0xc2) = 0;
                sub_0f6a610(body, 1);
            }
            blend += dt;
        }
    }
    if (body && time == .001f && g_1520a18[1] > Field962<float>(body, 0x88))
        Field962<float>(body, 0x88) = g_1520a18[1];
    auto next = compute();
    if (hasParent && adjust && !(flags & 2)) {
        auto set = [&](U32 slot, const __m128* v) {
            sub_0f69180(body);
            void* p = (U8*)body + 0x150;
            Slot962<void(*)(void*, const __m128*)>(p, slot)(p, v);
        };
        auto delta = next - velocity;
        float magnitude = Length962(delta) * rate;
        float excess = magnitude - g_16e1f04;
        if (excess > 0) {
            auto linear = Field962<__m128>(body, 0x230) + delta * _mm_set1_ps(excess / magnitude);
            set(0x88, &linear);
        }
        auto spin = Field962<__m128>(body, 0x240) + *angular;
        set(0x90, &spin);
        set(0x90, angular);
    }
    velocity = next;
    time += dt;
}

extern bool g_16e1f02, g_16bc968;
extern float g_15208f0, g_16e1f08;
void sub_0e24a50(__m128*, const Pose962*, const __m128*);

static void Penetration962(Rag962* self, Skel962* skel)
{
    auto probes = Field962<Unk_JointedBodyPenetration*>(self, 0x128);
    probes->sub_097b720();
    bool hit = false;
    for (U32 j = 1; j < sub_08d26c0(self); ++j) {
        I32 index = skel->field_30[j];
        if (index < 0) continue;
        auto entity = EntityS962(skel, index);
        if (!entity) continue;
        U32 layer = 0;
        for (U32 i = 0; i < skel->m_numBodies; ++i) {
            if (EntityS962(skel, i) == entity) {
                layer = Field962<U32>(self->field_c8 + i, 0x40);
                break;
            }
        }
        if (!layer) layer = Field962<U32>(self, 0x84);
        auto states = Field962<U32*>(probes, 0x10);
        U32 current = states[j];
        if (states[j + Field962<U32>(probes, 8)] - 1 < 2) layer = 13;
        if ((Field962<U32>(entity, 0x4c) & 63) != layer) {
            sub_08e9800(entity, layer, true);
            auto i = GetBodyIndex(self, entity);
            U16 id = Field962<U16>(Field962<void*>(self, 0x58), i * 0x60 + 0x54);
            Field962<U32>(Field962<void*>(g_16cdb20, 0), id * 0x60 + 0x54) = Field962<U32>(entity, 0x4c);
        }
        if (current - 1 <= 1) {
            probes->ApplyImpulse(j, entity, false);
            hit = true;
        }
    }
    if (hit) ++Field962<U32>(self, 0x120);
}

static void CheckControl962(Rag962* self, Skel962* skel, Pose962* prev, U32 count)
{
    Pose962 offset = {_mm_setzero_ps(), g_1c06690[29], g_1c06690[2]};
    if (g_16e1f02) {
        auto body = EntityS962(skel, 0);
        offset = Relative962(prev[0], {Field962<__m128>(body, 0x1a0), Field962<__m128>(body, 0x1e0), g_1c06690[2]});
    }
    for (U32 i = 0; i < count; ++i) {
        if (Field962<U8*>(self, 0xf0)[i]) continue;
        auto body = EntityS962(skel, i);
        __m128 transformed;
        sub_0e24a50(&transformed, &offset, &prev[i].m_translation);
        auto diff = Field962<__m128>(body, 0x1a0) - prev[i].m_translation;
        float d2 = _mm_cvtss_f32(_mm_dp_ps(diff, diff, 0x71));
        if (d2 > g_15208f0 * g_15208f0) {
            sub_0942a60(self, g_1520a18[0]);
            sub_0943db0(self, false);
            if (g_16bc968) {
                sub_08d5b20(self, i);
                char s[256];
                sprintf(s, "Dist %.3f at %s", double(d2), "");
            }
            break;
        }
    }
}

static void UpdatePose962(Rag962* self, NdGameObject* owner, Pose962* pose, Skel962* skel, U32 n)
{
    auto anim = sub_07dea90((Process*)owner);
    auto rig = Field962<Unk_JointedBodySkelB*>(self, 0x10);
    auto mapper = Field962<void*>(self, 0x18);
    if (self->field_26d) {
        auto desc = Field962<Unk_RsxSkel*>(Skeleton962(anim), 0x28);
        auto joints = Field962<Unk_JointParams*>(self, 0x138);
        auto root = Field962<BoundFrame>(owner, 0xd0).GetLocatorWs();
        auto simulated = Field962<U64*>(Field962<void*>(owner, 0x210), 0x98);
        auto& scale = Field962<float>(self, 0x88);
        scale = Field962<float>(joints, 0);
        sub_093dc10(joints, desc, Field962<U64*>(self, 0x130), root, rig, pose, mapper, owner, simulated, nullptr, &scale);
    } else {
        auto ref = sub_09f6910((Unk_AnimDataSub28*)((U8*)anim + 0x28));
        auto root = Field962<Unk_Mat44>(anim, 0xb0);
        sub_093bef0(Field962<MatrixRows962*>(anim, 0x108), (const MatrixRows962*)ref, &root, rig, pose, mapper);
    }
    CopyToRagdollKeyframedOnly(pose, skel);
    if (!Field962<bool>(self, 0x276)) return;
    for (U32 i = 0; i < n; ++i) {
        auto body = EntityS962(skel, i);
        auto p = pose[i];
        p.m_rotation = Unit962(p.m_rotation);
        RECON_ASSERT(sub_0e214a0(&p), "rbTransform.isOk()", RAGDOLL_FILE, "RagdollRebootSingleBody", 0x394);
        auto motion = (U8*)body + 0x150;
        Slot962<void(*)(void*, const __m128*, const __m128*)>(motion, 0x78)(motion, &p.m_translation, &p.m_rotation);
        sub_0f69180(body);
        Slot962<void(*)(void*, const __m128*)>(motion, 0x88)(motion, &g_1c06690[1]);
        sub_0f69180(body);
        Slot962<void(*)(void*, const __m128*)>(motion, 0x90)(motion, &g_1c06690[1]);
    }
}

// @func 0x00942d30
void Unk_14e87b8::vf_48()
{
    U32 n = sub_08d2850(this);
    auto& mode = Field962<U32>(this, 0x7c);
    auto& dt = g_16982c0.field_5a0;
    auto& rate = Field962<float>(&g_16982c0, 0x59c);
    auto& current = Field962<Pose962*>(this, 0x40);
    auto& prev = Field962<Pose962*>(this, 0x48);
    if (mode == 3 && dt > 0) {
        auto owner = (NdGameObject*)Owner962(this);
        auto skel = (Skel962*)field_50;
        auto& handle = Field962<RigidBodyHandle>(this, 0x258);
        if (field_278) {
            auto body = owner->sub_07cdf80().m_handle.ToBody();
            if (handle.ToBody() != body) {
                sub_0a6dec0(&handle, body);
                sub_0940830(this);
            }
        }
        bool asleep = sub_08d5aa0(this);
        if (!asleep && g_1520ac4) Penetration962(this, skel);
        auto& controlled = Field962<bool>(this, 0x274);
        auto& motors = Field962<bool>(this, 0x26f);
        auto& skip = Field962<bool>(this, 0x270);
        if (!Field962<bool>(this, 0x268) && controlled && field_275)
            CheckControl962(this, skel, prev, n);
        if (motors || controlled) UpdatePose962(this, owner, current, skel, n);
        RECON_ASSERT(dt > 1.1920929e-7f, "g_havok.m_dt > HK_REAL_EPSILON", RAGDOLL_FILE, "FrameSyncEnd", 0xa2e);
        auto parent = handle.ToBody();
        auto& lastParent = Field962<RigidBody*>(this, 0xd0);
        auto& lastSpin = Field962<__m128>(this, 0xe0);
        bool adjust = false;
        Locator delta = {};
        auto spin = _mm_setzero_ps(), correction = _mm_setzero_ps();
        if (parent && sub_0a6c2b0(parent)) {
            adjust = Field962<bool>(this, 0x271) && parent == lastParent && !controlled;
            auto& a = Field962<Locator>(parent, 0);
            auto& b = Field962<Locator>(parent, 0x20);
            auto inv = Inverse962(b.m_rot.m);
            delta.m_pos.m = a.m_pos.m + Rotate962(a.m_rot.m, Rotate962(inv, _mm_setzero_ps() - b.m_pos.m));
            auto q = delta.m_rot.m = Product962(a.m_rot.m, inv);
            auto sq = _mm_dp_ps(q, q, 0x7f);
            float len = _mm_cvtss_f32(sq) >= 1.17549435e-38f ? _mm_cvtss_f32(sq * Rsqrt962(sq)) : 0.f;
            float angle = 2.f * __builtin_atan2f(len, _mm_cvtss_f32(_mm_shuffle_ps(q,q,0xff)));
            auto axis = _mm_cvtss_f32(sq) > 1.e-30f ? q * Rsqrt962(sq) : _mm_set_ss(1);
            spin = axis * _mm_set1_ps(angle * rate);
            auto change = spin - lastSpin;
            float speed = Length962(change) * rate;
            float excess = speed - g_16e1f08;
            if (excess > 0.f) correction = change * _mm_set1_ps(excess / speed);
        } else {
            parent = nullptr;
        }
        motors = false;
        for (U32 i = 0; i < n; ++i) {
            sub_0941dd0(field_c8 + i, prev + i, current + i, dt, rate, parent != nullptr, adjust,
                        &delta, &correction, skip);
            motors = motors || (Field962<U8>(field_c8 + i, 0x44) & 1);
        }
        lastParent = parent;
        lastSpin = spin;
        if (motors || controlled) {
            if (!skip) {
                sub_093e920(skel, current);
                if (!Field962<bool>(this, 0x268) && controlled) sub_0943ee0(this);
            }
            skip = false;
        }
        if (!asleep) {
            if (field_f8) {
                for (U32 i = 0; i < n; ++i)
                    if (Field962<float>(field_f8 + i, 0x170) > 1.f && Field962<float>(field_c8 + i, 0x10) == 0.f)
                        sub_0942c20(this, i);
            }
            LimitOverallVelocity(skel);
        }
    }
    if ((mode & ~1u) == 2) {
        auto states = Field962<U8*>(this, 0xc0);
        for (U32 i = 0; i < n; ++i)
            if (states[i*2] && states[i*2] <= states[i*2+1]++) states[i*2] = 0;
        ++Field962<U32>(this, 0x11c);
    }
    auto& count = Field962<U32>(this, 0x250);
    auto ignored = &Field962<Unk_HkReferencedObject*>(this, 0x150);
    for (U32 i = 0; i < count;) {
        if (Field962<I16>(ignored[i], 0xa) > 1) { ++i; continue; }
        ignored[i]->sub_0e26d90();
        ignored[i] = ignored[--count];
        ignored[count] = nullptr;
    }
    if (Field962<bool>(this, 0xaf) && field_50) {
        for (U32 i = 0; i < n; ++i) {
            U32 layer = Field962<U32>(field_c8 + i, 0x40);
            if (!layer) layer = Field962<U32>(this, 0x84);
            sub_08e9800(Field962<Body962*>(field_c8 + i, 0x20), layer, false);
        }
        Field962<bool>(this, 0xaf) = false;
    }
    Field962<bool>(this, 0x269) = false;
    Field962<__m128>(this, 0x100) = _mm_setzero_ps();
    Field962<U64>(this, 0x110) = 0;
    field_26d = Field962<bool>(this, 0x26c);
    Field962<bool>(this, 0x276) = false;
    FrameSyncEnd(this);
    auto tmp = current;
    current = prev;
    prev = tmp;
}
