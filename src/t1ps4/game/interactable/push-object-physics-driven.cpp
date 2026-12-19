// t1ps4/src/game/interactable/push-object-physics-driven.cpp (TU 365, 0x2e1220..0x2e95cb, 73
// functions).  Reconstruction by o55-gint-4 (partial: small helpers, the destructor and the inline
// virtuals emitted with the vtable).  Path from the assert strings of the TU.
//
// PushObject (unk/game-interactable.h): the physics-driven half of the push object -- root body
// (joint 0x19d64d2a) of the composite body NdGameObject +0x210, collision shapes, buoyancy and
// magnet rotation.  The PushObject vtable (0x14a3ab0) is emitted here: the destructor and the
// inline slots +0x1e8, +0x3f0, +0x480, +0x548, +0x550, +0x588 follow the TU's last functions in
// vtable order [V 0x2e94c0..0x2e95cb].
//
// Additional physics integration functions reconstructed below.
#include "unk/assert.h"

#define PUSH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object-physics-driven.cpp"
#include <stddef.h>
#include <math.h>
#include "unk/mat33.h"
#include <stdint.h>

#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"        // sub_0927c10
#include "unk/game-interactable.h"  // PushObject
#include "unk/ndphys.h"             // Unk_CompositeBodyData, sub_091e340
#include "unk/state-script.h"       // g_1642b90, sub_0776d40
#include "unk/game-ai.h"            // sub_0104ae0
#include "unk/simd-vec.h"
#include "unk/script.h"
#include "unk/nav.h"
#include "unk/game-player.h"       // g_15f5110

// Root joint of a push object [V 0x2e123e, 0x2e12b9, 0x2e1740].
static const StringId32 kRootJoint = 0x19d64d2a;

// @func 0x002e1220
// Body bound to the root joint; without one, a script error when warn is set and the first body.
// NULL without a composite body.
RigidBody* PushObject::sub_02e1220(bool warn)
{
    Unk_CompositeBodyData* pBody = (Unk_CompositeBodyData*)field_210;
    if (!pBody)
        return NULL;
    const U32 index = sub_091e340(pBody, kRootJoint);
    if (index != 0xffffffffu)
        return pBody->m_pBodies[index].AsBody();
    if (warn)
        sub_0776d40(&g_1642b90, "Push Object %s has no rigid body bound to root joint! This won't work!\n",
                    vf_30());
    return pBody->m_pBodies->AsBody();
}

// The root-joint lookup as the callers in this file inline it: the first body is chosen by a
// pointer select (lea/add/cmove), not by 0x2e1220's branches.  INFERRED: a separate inline
// accessor in the original; the same result as RootBody365(this).
static inline RigidBody* RootBody365(PushObject* p)
{
    Unk_CompositeBodyData* pBody = (Unk_CompositeBodyData*)p->field_210;
    if (!pBody)
        return NULL;
    const U32 index = sub_091e340(pBody, kRootJoint);
    Unk_RigidBodyData* pData = pBody->m_pBodies;
    if (index == 0xffffffffu)
        return pData->AsBody();
    return pData[index].AsBody();
}

// @func 0x002e12a0
Locator PushObject::sub_02e12a0()
{
    Unk_CompositeBodyData* pBody = (Unk_CompositeBodyData*)field_210;
    if (pBody && sub_091e340(pBody, kRootJoint) != 0xffffffffu)
        return sub_02dad80(kRootJoint);
    return m_boundFrame.GetLocatorWs();
}

// @func 0x002e1300
void* PushObject::sub_02e1300()
{
    return field_6e8;
}

template<class T> static inline T& Field(void* base, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(base) + offset);
}
template<class T> static inline const T& Field(const void* base, U32 offset)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(base) + offset);
}
static inline Unk_HkRigidBody* Entity(RigidBody* body)
{
    return Field<Unk_HkRigidBody*>(body, 0x40);
}

struct Unk_365Property {
    U32 field_00;
    float m_mass;
    const __m128* inertia[3];
    float field_20;
    U32 damping[2];
};

// @func 0x002e1310
void PushObject::OverridePhysicalProperty()
{
    auto* body = RootBody365(this);
    auto* pDef = static_cast<const Unk_365Property*>(sub_02de470());
    if (!pDef)
        return;
    sub_08e3df0();
    auto* hk = Entity(body);
    RECON_ASSERT(pDef->m_mass > 0.f, "pDef->m_mass > 0.f", PUSH_FILE, "OverridePhysicalProperty", 0x5b);
    float mass = pDef->m_mass;
    __m128 inertia[3], previous[3];
    for (U32 i = 0; i < 3; ++i)
        inertia[i] = _mm_blend_ps(*pDef->inertia[i], _mm_setzero_ps(), 8);
    float value = pDef->field_20;
    U32 linear = pDef->damping[0], angular = pDef->damping[1];
    void* motion = &Field<U8>(hk, 0x150);
    typedef void (*ReadInertiaFn)(void*, __m128*);
    (*static_cast<ReadInertiaFn**>(motion))[0x50 / 8](motion, previous);
    if ((Field<U8>(hk, 0x15c) | 1) != 5) {
        sub_0f6b5b0(hk, _mm_set_ss(1.f / mass));
        sub_0f6b620(hk, inertia);
    }
    sub_0f6b5d0(hk, value);
    Field<U16>(hk, 0x214) = linear >> 16;
    Field<U16>(hk, 0x216) = angular >> 16;
    if (const auto* settings = sub_02da720()) {
        float speed = Field<float>(settings, 0x3c);
        if (speed > 0.f)
            sub_0e34c00(&Field<U8>(hk, 0x21a), &speed);
        float spin = Field<float>(settings, 0x44);
        if (spin > 0.f) {
            spin *= 0.01745329238474369f;
            sub_0e34c00(&Field<U8>(hk, 0x21b), &spin);
        }
    }
    sub_08e40f0();
}

// @func 0x002e1500
void PushObject::sub_02e1500()
{
    if (!g_15f5110[0x262] || (m_flags & 0x40000000))
        return;
    auto* hk = Entity(RootBody365(this));
    __m128 pos = Field<__m128>(hk, 0x1f0);
    Field<__m128>(this, 0xcf0) = pos;
    if (!(m_flags & 0x10000000))
        pos += _mm_setr_ps(0.f, Field<float>(this, 0xc4c), 0.f, Field<float>(this, 0xc4c));
    __m128 center = _mm_blend_ps(pos, _mm_setzero_ps(), 8);
    sub_0f6b270(hk, &center);
    m_flags |= 0x40000000;
}

// @func 0x002e15b0
void PushObject::sub_02e15b0()
{
    if (!g_15f5110[0x262] || !(m_flags & 0x40000000))
        return;
    sub_08e3df0();
    auto* body = RootBody365(this);
    if (!(m_flags & 0x10000000)) {
        __m128 center = _mm_blend_ps(Field<__m128>(this, 0xcf0), _mm_setzero_ps(), 8);
        sub_0f6b270(Entity(body), &center);
    }
    sub_08e40f0();
}

static inline void ResetComposite365(Unk_CompositeBodyData* body)
{
    sub_091c500(body, 2);
    sub_091dd60(body, 3);
    sub_0921890(body, 0.f);
}

// @func 0x002e1650
void PushObject::sub_02e1650(bool enable)
{
    auto* body = (Unk_CompositeBodyData*)field_210;
    const bool netGame = g_15dee08[0x32] != 0;
    if (enable) {
        if (netGame || Field<U32>(body, 0x50) == 2)
            sub_091c500(body, 3);
    } else {
        const bool localGame = !netGame;
        if (body && !localGame)
            ResetComposite365(body);
    }
}

// @func 0x002e16d0
void PushObject::sub_02e16d0()
{
    if (field_210)
        ResetComposite365((Unk_CompositeBodyData*)field_210);
}

// @func 0x002e1720
void PushObject::sub_02e1720()
{
    if (!(m_flags & 0x80000000)) {
        if (auto* body = RootBody365(this)) {
            sub_090ab60(body);
            m_flags |= 0x80000000;
        }
    }
}

static inline float Length365(__m128 v)
{
    __m128 sq = v * v;
    __m128 d = _mm_set1_ps(sq[2] + (sq[0] + sq[1]));
    __m128 r = _mm_rsqrt_ps(d);
    r += (r * _mm_set1_ps(.5f)) * (_mm_setzero_ps() - (r * r * d + _mm_set1_ps(-1.f)));
    return _mm_and_ps(d * r, _mm_cmple_ps(_mm_set1_ps(__FLT_MIN__), d))[0];
}

static inline __m128 Cross365(__m128 a, __m128 b)
{
    return _mm_permute_ps(a * _mm_permute_ps(b, 9) - _mm_permute_ps(a, 9) * b, 9);
}

// @func 0x002e1780
void PushObject::sub_02e1780(const void* curve, float duration, float amount)
{
    if ((field_4a8 != 0 && field_4a8 != 1) || !(duration > 0.f))
        return;

    Unk_Vec4 start = m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,2,0,2);
    Unk_Vec4 end = m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,-2,0,-2);
    Unk_ProbeResult hit = {};
    hit.m_t = -1.f;
    Unk_ProbeFilter28 filter = {0x10001a, 0, Field<void*>(this, 0x78), field_8c, 0, 0};
    sub_0923d00("", 0, "");
    Unk_Vec4 ray = end.m - start.m;
    if (_SimpleProbe(&start, &ray, &hit, &filter, 0.f, false, 0, 0.f) < 0.f)
        return;

    __m128 normal = hit.m_normal.m;
    __m128 across = Cross365(_mm_setr_ps(0,1,0,0), normal);
    float slope = Length365(across);
    if (slope < .1f) {
        sub_0776d40(&g_1642b90, "Push Object %s start-slide but slope is not steep enough! This won't work!\n",
                    vf_30());
        return;
    }
    __m128 slide = Cross365(across / _mm_set1_ps(slope), normal);
    Field<__m128>(this, 0x6d0) = slide[1] > 0.f ? -slide : slide;
    m_flags |= 0x40;
    __builtin_memcpy(&Field<U8>(this, 0x690), curve, 32);
    field_6b0 = duration;
    Field<float>(this, 0x6b4) = amount;
    Field<U32>(this, 0x6b8) = Field<U32>(field_b0, 0x10);
    m_flags |= 0x80;

    auto* hk = Entity(RootBody365(this));
    if (auto* def = sub_02da720()) {
        if (Field<float>(def, 0x3c) > 0.f) {
            float maxSpeed = 10000.f;
            sub_0e34c00(&Field<U8>(hk, 0x21a), &maxSpeed);
        }
    }
}

// @func 0x002e1b10
void PushObject::sub_02e1b10()
{
    if (field_4a8 != 2)
        return;
    // Q14: the two flags are cleared on either side of the other stores, as the original's load and store show.
    m_flags &= ~0x40u;
    field_4a8 = 0;
    field_6b0 = -1.f;
    Field<float>(this, 0x6b4) = -1.f;
    Field<float>(this, 0x6b8) = -2.f;
    m_flags &= ~0x80u;
    Field<__m128>(this, 0x6d0) = _mm_setzero_ps();
    auto* hk = Entity(RootBody365(this));
    if (auto* def = sub_02da720()) {
        if (Field<float>(def, 0x3c) > 0.f) {
            float speed = Field<float>(def, 0x3c);
            sub_0e34c00(&Field<U8>(hk, 0x21a), &speed);
        }
    }
}

// @func 0x002e1be0
void PushObject::sub_02e1be0()
{
    auto* body = RootBody365(this);
    if (!body)
        return;

    __m128 q = m_boundFrame.GetLocatorWs().m_rot.m;
    float tilt = -(q[0] * q[0] + q[2] * q[2]);
    if (tilt + tilt + 1.f > .999f || !(field_6b0 > 0.f))
        return;

    Unk_ScriptValue args[3] = {};
    args[0].m_float = float(I32(Field<U32>(field_b0, 0x10) - Field<U32>(this, 0x6b8))) / 300.f;
    args[1].m_float = field_6b0;
    args[2].m_float = Field<float>(this, 0x6b4);
    float amount = EvalEx(&Field<Unk_ScriptLambda>(this, 0x690), 3, args).m_float;
    __m128 impulse = _mm_set1_ps(sub_0a6ca20(body)) * Field<__m128>(this, 0x6d0) * _mm_set1_ps(amount);
    sub_090bda0(body, impulse, _mm_setzero_ps());
    Field<U32>(this, 0x6bc) = Field<U32>(field_b0, 0x10);
    field_4c4 -= GetProcessDeltaTime();
    if (field_4c4 < 0.f) {
        auto* def = sub_02da720();
        sub_02e1e10(Field<float>(def, 0x60), Field<float>(def, 0x64));
        field_4c4 = .06f;
    }
    Field<float>(this, 0x6c0) -= GetProcessDeltaTime();
}

// @func 0x002e1e10
void PushObject::sub_02e1e10(float low, float high)
{
    auto* body = RootBody365(this);
    Unk_Vec4 corners[4];
    sub_02e3b40(corners, NULL);
    float mass = sub_0a6ca20(body);
    float magnitude = sub_0104ae0(low, high) * mass;
    float amount = fabsf((sub_0104b10() > 0.5f ? 1.f : -1.f) * magnitude);
    int index = int(sub_0104b10() * 4.f);
    index = index < 0 ? 0 : (index > 3 ? 3 : index);
    Unk_Vec4 impulse = _mm_setr_ps(0.f, amount, 0.f, amount);
    sub_090c2c0(body, &corners[index], &impulse);
}

// @func 0x002e2170
float PushObject::sub_02e2170()
{
    return sub_0f6d530(&Field<U8>(Entity(RootBody365(this)), 0x150));
}

// @func 0x002e21c0
Unk_Vec4 PushObject::sub_02e21c0()
{
    auto* body = RootBody365(this);
    __m128 center = Field<__m128>(Entity(body), 0x1f0);
    return UnkQ_Rotate(body->m_loc.m_rot.m, center) + body->m_loc.m_pos.m;
}

// @func 0x002e2270
// No callers; rdi unread (the points come in rsi..r8 [V]): a member [I].  Cubic Bezier
// (1, 3, 3, 1 weights) of the second floats of four points at t.
float PushObject::sub_02e2270(float t, const float* p0, const float* p1, const float* p2, const float* p3)
{
    const float s = 1.0f - t;
    const float s2 = s * s;
    const float s3 = s * s2;
    const float b1 = s2 * 3.0f * t;
    const float b2 = s * 3.0f;
    const float t2 = t * t;
    return s3 * p0[1] + b1 * p1[1] + t2 * b2 * p2[1] + t2 * t * p3[1];
}

// @func 0x002e22d0
// No callers; rdi unread (the array comes in rsi [V]): a member [I].  The same with the four
// points in one array of (x, y) pairs.
float PushObject::sub_02e22d0(float t, const float* p)
{
    const float s = 1.0f - t;
    const float s2 = s * s;
    const float a = s * s2 * p[1];
    const float b = s2 * 3.0f * t * p[3];
    const float c = s * 3.0f * (t * t) * p[5];
    return a + b + c + t * t * t * p[7];
}

template<class Fn> static inline Fn Slot365(void* p, U32 offset)
{
    return (*static_cast<Fn**>(p))[offset / sizeof(void*)];
}

static inline void Identity365(Unk_HkTransform& transform)
{
    __m128 q = _mm_setr_ps(0.f, 0.f, 0.f, 1.f);
    transform.m_translation = _mm_setzero_ps();
    sub_0e20300(transform.m_col, &q);
}

static inline __m128 Inertia365(const Unk_Mat33& tensor, __m128 v)
{
    float out[3];
    for (U32 i = 0; i < 3; ++i)
        out[i] = v[0] * tensor.m[i][0] + v[1] * tensor.m[i][1] + v[2] * tensor.m[i][2];
    return _mm_setr_ps(out[0], out[1], out[2], out[1]);
}

// @func 0x002e2330
float PushObject::sub_02e2330(I32 mode, bool reverse, float t)
{
    auto* curves = sub_02de450();
    if (mode == 1)
        return sub_02e22d0(t, Field<const float*>(curves, 8));
    if (mode == 2) {
        if (reverse)
            return sub_02e22d0(t, Field<const float*>(curves, 0x10));
        return sub_02e22d0(t, Field<const float*>(curves, 0x18));
    }
    return 0.f;
}

// @func 0x002e23e0
float PushObject::sub_02e23e0(bool reverse, I32 mode, float t)
{
    auto* body = RootBody365(this);
    auto* curves = sub_02de450();
    auto* def = sub_02da720();
    U32 offset;
    if (mode == 4) {
        offset = 0x38;
    } else if (mode == 2 && !reverse) {
        offset = 0x30;
    } else {
        t = Length365(sub_0909ab0(body).m) / Field<float>(def, 0x40);
        offset = reverse ? 0x28 : 0x20;
    }
    t = _mm_min_ss(_mm_max_ss(_mm_set_ss(t), _mm_setzero_ps()), _mm_set_ss(1.f))[0];
    return sub_02e22d0(t, Field<const float*>(curves, offset));
}

static inline __m128 Unit365(__m128 v)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
}

// @func 0x002e2ad0
void PushObject::sub_02e2ad0(const Unk_Vec4* direction, float amount, float scale, I32 mode)
{
    auto* body = RootBody365(this);
    if (field_210)
        sub_091e340((Unk_CompositeBodyData*)field_210, kRootJoint);
    Unk_HkTransform transform;
    Identity365(transform);
    Unk_HkAabb box;
    GetOriginalMainBodyShapeAabb(&transform, &box);
    float mass = sub_0a6ca20(body);
    Unk_Vec4 velocity = sub_0909b20(body);
    auto* def = sub_02da720();
    if (mode == 3 && Length365(velocity.m) > Field<float>(sub_02de490(), 0x30))
        return;

    constexpr float radians = .01745329238474369f;
    float high = cosf(radians * Field<float>(def, 0x74));
    float low = cosf(radians * Field<float>(def, 0x78));
    __m128 up = UnkQ_Rotate(m_boundFrame.GetLocatorWs().m_rot.m, _mm_setr_ps(0,1,0,0));
    __m128 dir = direction->m;
    __m128 unit = Unit365(dir);
    float dot = UnkV_Dot3(Unit365(up), unit)[0];
    if (dot < low || dot > high)
        return;

    float angle = Field<float>(def, 0x30);
    if (fabsf(angle) > 1.f) {
        float a = angle * radians;
        dir = _mm_set1_ps(cosf(a)) * unit + _mm_set1_ps(sinf(a)) * _mm_setr_ps(0,1,0,1);
    }
    Unk_Vec4 impulse = _mm_set1_ps(mass) * dir * _mm_set1_ps(amount) * _mm_set1_ps(scale);
    if (!mode) {
        sub_090bda0(body, impulse, _mm_setzero_ps());
        return;
    }

    Locator loc;
    __m128 offset;
    if (mode == 1) {
        Process* source = Unk_ProcessFromHandle(Field<Unk_ProcessHandleRec*>(this, 0x680), Field<U32>(this, 0x688));
        if (!source || source->field_30 != 0xa5a63e9b)
            return;
        BoundFrame frame = sub_02db0f0(Field<BoundFrame>(source, 0xd0).GetLocatorWs().m_pos);
        offset = *Field<const __m128*>(def, 0x28);
        loc = frame.GetLocatorWs();
    } else if (mode == 2 || mode == 3) {
        loc = sub_02e12a0();
        offset = mode == 2 ? *Field<const __m128*>(def, 0x28)
                           : *Field<const __m128*>(sub_02de490(), 0x18);
    } else {
        return;
    }
    Unk_Vec4 point = UnkQ_Rotate(loc.m_rot.m, offset) + loc.m_pos.m;
    sub_090c2c0(body, &point, &impulse);
}

// @func 0x002e3180
void PushObject::sub_02e3180(const Unk_Vec4* a, const Unk_Vec4* b, float scale)
{
    __m128 dot = _mm_min_ss(_mm_max_ss(UnkV_Dot3(a->m, b->m), _mm_set_ss(-1.f)), _mm_set_ss(1.f));
    float magnitude = acosf(fabsf(dot[0])) * Field<float>(g_15f5110, 0x274);
    if (magnitude > 0.f) {
        float sign = dot[0] > 0.f ? 1.f : -1.f;
        sub_02e3270(Cross365(a->m, b->m)[1] > 0.f ? sign : -sign, magnitude, scale);
    }
}

// @func 0x002e3270
void PushObject::sub_02e3270(float direction, float magnitude, float scale)
{
    auto* body = RootBody365(this);
    __m128 angular = sub_0909ab0(body).m;
    float limit = Field<float>(sub_02da720(), 0x40);
    if (limit > 0.f && Length365(angular) > limit)
        return;
    bool positive = direction > 0.f;
    Unk_Vec4 size;
    sub_02e3d70(&size);
    float amount = fabsf(sub_0a6ca20(body) * magnitude) * scale;
    if (!positive)
        amount = -amount;
    sub_090bda0(body, _mm_setzero_ps(), _mm_setr_ps(0.f, amount, 0.f, amount));
}

// @func 0x002e34a0
void PushObject::sub_02e34a0(bool damp, bool clamp)
{
    auto* body = RootBody365(this);
    __m128 angular = sub_0909ab0(body).m;
    if (damp) {
        angular = _mm_blend_ps(angular, _mm_setzero_ps(), 5);
        auto tensor = sub_0a6c8e0(body);
        __m128 delta = (_mm_setzero_ps() - angular) * _mm_set1_ps(0.2f);
        sub_090bda0(body, _mm_setzero_ps(), Inertia365(tensor, delta));
    }
    if (clamp) {
        float limit = Field<float>(sub_02da720(), 0x40);
        if (fabsf(angular[1]) > limit) {
            float delta = (angular[1] > 0.f ? limit : -limit) - angular[1];
            auto tensor = sub_0a6c8e0(body);
            sub_090bda0(body, _mm_setzero_ps(), Inertia365(tensor, _mm_setr_ps(0, delta, 0, 0)));
        }
    }
}

// @func 0x002e3800
void PushObject::sub_02e3800()
{
    if (field_4a8 != 1)
        return;
    auto* body = RootBody365(this);
    float mass = sub_0a6ca20(body);
    __m128 linear = _mm_blend_ps(sub_0909b20(body).m, _mm_setzero_ps(), 2);
    __m128 impulse = _mm_set1_ps(mass) * (_mm_setzero_ps() - linear);
    __m128 angular = _mm_blend_ps(sub_0909ab0(body).m, _mm_setzero_ps(), 5);
    auto tensor = sub_0a6c8e0(body);
    sub_090bda0(body, impulse, Inertia365(tensor, _mm_setzero_ps() - angular));
}

// @func 0x002e3950
void PushObject::GetOriginalMainBodyShapeAabb(const Unk_HkTransform* transform, Unk_HkAabb* box)
{
    auto* hk = Entity(RootBody365(this));
    sub_08e4320();
    auto* mainShape = Field<Unk_HkShape*>(this, 0xcd8);
    if (!mainShape) {
        mainShape = Field<Unk_HkShape*>(hk, 0x20);
        if (mainShape->m_type == 8 && field_ce0 == 1) {
            mainShape = Field<Unk_HkShape*>(this, 0xc58);
            RECON_ASSERT(mainShape, "mainShape", PUSH_FILE, "GetOriginalMainBodyShapeAabb", 0x289);
        }
    }
    typedef void (*Bounds)(Unk_HkShape*, const Unk_HkTransform*, float, Unk_HkAabb*);
    Slot365<Bounds>(mainShape, 0x28)(mainShape, transform, 0.f, box);
    sub_08e43c0();
}

static inline Unk_HkAabb LocalBox365(PushObject* object)
{
    Unk_HkAabb box;
    Unk_HkTransform transform;
    Identity365(transform);
    object->GetOriginalMainBodyShapeAabb(&transform, &box);
    return box;
}

static inline __m128 Half365()
{
    __m128 r = _mm_rcp_ps(_mm_set1_ps(2.f));
    return r + r * (_mm_setzero_ps() - (r + r + _mm_set1_ps(-1.f)));
}

// @func 0x002e3a20
void PushObject::sub_02e3a20(Locator* center, Unk_Vec4* size)
{
    auto* body = sub_02e1220(false);
    Unk_HkAabb box;
    Unk_HkTransform transform;
    Identity365(transform);
    GetOriginalMainBodyShapeAabb(&transform, &box);
    __m128 mid = (box.m_min + box.m_max) * _mm_set1_ps(0.5f);
    center->m_pos.m = UnkQ_Rotate(body->m_loc.m_rot.m, mid) + body->m_loc.m_pos.m;
    center->m_rot = body->m_loc.m_rot;
    size->m = box.m_max - box.m_min;
}

static inline void HorizontalAxes365(__m128 q, __m128 size, __m128& x, __m128& z)
{
    __m128 a = _mm_setr_ps(-(q[1]*q[1] + q[2]*q[2]), q[0]*q[1] + q[3]*q[2],
                           q[0]*q[2] - q[3]*q[1], q[0]*q[1] + q[3]*q[2]);
    __m128 b = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], q[1]*q[2] - q[3]*q[0],
                           -(q[0]*q[0] + q[1]*q[1]), q[1]*q[2] - q[3]*q[0]);
    x = _mm_set1_ps(size[0]) * (a + a + _mm_setr_ps(1,0,0,0)) * Half365();
    z = _mm_set1_ps(size[2]) * (b + b + _mm_setr_ps(0,0,1,0)) * Half365();
}

// @func 0x002e3b40
void PushObject::sub_02e3b40(Unk_Vec4* corners, Unk_Vec4* center)
{
    Locator loc;
    Unk_Vec4 size;
    sub_02e3a20(&loc, &size);
    __m128 x, z;
    HorizontalAxes365(loc.m_rot.m, size.m, x, z);
    __m128 p = loc.m_pos.m;
    corners[0].m = (p + x) + z;
    corners[1].m = (p + x) - z;
    corners[2].m = (p - x) - z;
    corners[3].m = (p - x) + z;
    if (center)
        center->m = p;
}

// @func 0x002e3d70
void PushObject::sub_02e3d70(Unk_Vec4* size)
{
    if (field_210)
        sub_091e340((Unk_CompositeBodyData*)field_210, kRootJoint);
    Unk_HkAabb box;
    Unk_HkTransform transform;
    Identity365(transform);
    GetOriginalMainBodyShapeAabb(&transform, &box);
    size->m = box.m_max - box.m_min;
}

// @func 0x002e3df0
void PushObject::sub_02e3df0(Unk_Vec4* edges, Unk_Vec4* center)
{
    Locator loc;
    Unk_Vec4 size;
    sub_02e3a20(&loc, &size);
    __m128 x, z;
    HorizontalAxes365(loc.m_rot.m, size.m, x, z);
    __m128 p = loc.m_pos.m;
    edges[0].m = p + z;
    edges[1].m = p + x;
    edges[2].m = p - z;
    edges[3].m = p - x;
    if (center)
        center->m = p;
}

// @func 0x002e4010
void PushObject::sub_02e4010(Unk_Vec4* offsets)
{
    Unk_Vec4 size;
    sub_02e3d70(&size);
    __m128 x = _mm_setr_ps(size.m[0],0,0,0) * Half365();
    __m128 z = _mm_setr_ps(0,0,size.m[2],0) * Half365();
    offsets[0].m = z;
    offsets[1].m = x;
    offsets[2].m = _mm_setzero_ps() - z;
    offsets[3].m = _mm_setzero_ps() - x;
}

// @func 0x002e40f0
// No callers; this unused [V: rsi not read].  Cross product c x (a - b) through yzx shuffles.
Unk_Vec4 PushObject::sub_02e40f0(const Unk_Vec4* pA, const Unk_Vec4* pB, const Unk_Vec4* pC)
{
    const __m128 d = _mm_sub_ps(pA->m, pB->m);
    const __m128 c = pC->m;
    const __m128 n = _mm_mul_ps(d, _mm_permute_ps(c, 9));
    const __m128 t = _mm_sub_ps(_mm_mul_ps(c, _mm_permute_ps(d, 9)), n);
    return Unk_Vec4(_mm_permute_ps(t, 9));
}

// @func 0x002e4130
Unk_Vec4 PushObject::sub_02e4130()
{
    if (!RootBody365(this))
        return _mm_setzero_ps();
    return sub_0909b20(RootBody365(this));
}

// @func 0x002e41d0
Unk_Vec4 PushObject::sub_02e41d0()
{
    if (!RootBody365(this))
        return _mm_setzero_ps();
    return sub_0909ab0(RootBody365(this));
}

// @func 0x002e4270
void PushObject::sub_02e4270(const Unk_Vec4* direction, float amount, bool skipProbe)
{
    if (!skipProbe) {
        Unk_Vec4 start = sub_02e12a0().m_pos;
        __m128 end = start.m + direction->m * _mm_set1_ps(1.2f);
        Unk_ProbeResult hit = {};
        hit.m_t = -1.f;
        Unk_ProbeFilter28 filter = {0xe0, 0, Field<void*>(this, 0x78), field_8c, 0, 0};
        sub_0923d00("", 0, "");
        Unk_Vec4 ray = end - start.m;
        if (_SimpleProbe(&start, &ray, &hit, &filter, .8f, false, 0, 0.f) >= 0.f)
            return;
    }
    sub_02e2ad0(direction, amount, GetProcessDeltaTime(), 0);
}

// @func 0x002e43f0
void PushObject::sub_02e43f0()
{
    auto* root = RootBody365(this);
    auto* composite = (Unk_CompositeBodyData*)field_210;
    for (U32 i = 0; i < composite->m_numBodies; ++i) {
        auto* body = composite->m_pBodies[i].AsBody();
        if (!body || body == root)
            continue;
        const float* p = sub_02de460();
        float value = sub_0104ae0(p[5], p[6]);
        value *= sub_0a6ca20(body);
        float amount = fabsf(value * (sub_0104b10() > 0.5f ? 1.f : -1.f));
        sub_090bda0(body, _mm_setzero_ps(), _mm_setr_ps(amount, 0.f, amount, 0.f));
    }
}

// @func 0x002e4510
// +0x4c4 = random value in the range [1]..[2] of record +0x5b0.
void PushObject::sub_02e4510()
{
    const float* p = sub_02de460();
    field_4c4 = sub_0104ae0(p[1], p[2]);
}

// @func 0x002e4af0
void PushObject::sub_02e4af0()
{
    if (I32(field_550) < 0)
        return;
    if (field_550 == 0) {
        if (field_210) {
            sub_091c500((Unk_CompositeBodyData*)field_210, 3);
            sub_02e1650(false);
        }
        if (!(m_flags & 0x200))
            sub_02da730(true);
        if (Field<void*>(this, 0x278) && !(m_flags & 0x200))
            sub_02d6690();
    }
    --field_550;
}

// @func 0x002e4ba0
void PushObject::sub_02e4ba0()
{
    if (!(field_5a0 >= 0.f)) {
        field_5a0 = -1.f;
        field_5a4 = -1.f;
        field_560.m_pos.m = _mm_setzero_ps();
        field_580.m_pos.m = _mm_setzero_ps();
        field_560.m_rot.m = _mm_setr_ps(0,0,0,1);
        field_580.m_rot.m = _mm_setr_ps(0,0,0,1);
        return;
    }
    __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 remaining = field_560.m_pos.m - pos;
    if (UnkV_Dot3(field_560.m_pos.m - field_580.m_pos.m, remaining)[0] > 0.f) {
        Unk_Vec4 dir = Unit365(remaining);
        sub_02e2ad0(&dir, field_5a4, GetProcessDeltaTime(), 0);
    }
    field_5a0 -= GetProcessDeltaTime();
}

static inline float Angle365(__m128 a, __m128 b)
{
    __m128 dot = UnkV_Dot3(a, b);
    return acosf(_mm_max_ss(_mm_min_ss(dot, _mm_set_ss(1.f)), _mm_set_ss(-1.f))[0]);
}

// @func 0x002e4e20
void PushObject::UpdateMagnetRotate(const void* settings, const Unk_Vec4* point, const Unk_Vec4* normal, float dt)
{
    if (IsPlatformAligned(normal, Field<float>(settings, 0x20))) {
        auto* body = RootBody365(this);
        __m128 yaw = _mm_blend_ps(sub_0909ab0(body).m, _mm_setzero_ps(), 5);
        auto tensor = sub_0a6c8e0(body);
        sub_090bda0(body, _mm_setzero_ps(), Inertia365(tensor, _mm_setzero_ps() - yaw));
    } else {
        Unk_Vec4 corners[4];
        sub_02e3b40(corners, NULL);
        __m128 plane = normal->m + point->m;
        float min = __FLT_MAX__;
        int nearest = -1;
        for (int i = 0; i < 4; ++i) {
            float d = UnkV_Dot3(plane - corners[i].m, normal->m)[0];
            if (d < min) {
                nearest = i;
                min = d;
            }
        }
        __m128 pivot = corners[nearest].m;
        float max = -1.f;
        int opposite = -1;
        for (int i = 0; i < 4; ++i) {
            __m128 v = corners[i].m - pivot;
            float d = UnkV_Dot3(v, v)[0];
            if (d > max) {
                max = d;
                opposite = i;
            }
        }
        int a = -1, b = -1;
        for (int i = 0; i < 4; ++i) {
            if (i != nearest && i != opposite) {
                if (a == -1)
                    a = i;
                else
                    b = i;
            }
        }
        RECON_ASSERT(a >= 0 && a < 4, "adjacentCornerIdx0 >= 0 && adjacentCornerIdx0 < numCorners", PUSH_FILE, "UpdateMagnetRotate", 0x585);
        RECON_ASSERT(b >= 0 && b < 4, "adjacentCornerIdx1 >= 0 && adjacentCornerIdx1 < numCorners", PUSH_FILE, "UpdateMagnetRotate", 0x586);

        __m128 edge0 = corners[a].m - pivot, edge1 = corners[b].m - pivot;
        __m128 dir0 = Unit365(edge0), dir1 = Unit365(edge1);
        __m128 tangent = Cross365(_mm_setr_ps(0,1,0,1), normal->m);
        bool ordered = UnkV_Dot3(dir0, tangent)[0] > UnkV_Dot3(dir1, tangent)[0];
        float length0 = Length365(ordered ? edge0 : edge1);
        float length1 = Length365(ordered ? edge1 : edge0);
        const float halfPi = 1.57079637f;
        float angle0 = Angle365(ordered ? dir0 : dir1, normal->m) - halfPi;
        float angle1 = Angle365(ordered ? dir1 : dir0, normal->m) - halfPi;
        float total = length1 + length0;
        float direction;
        if (length0 * halfPi / total > angle0)
            direction = -1.f;
        else if (length1 * halfPi / total > angle1)
            direction = 1.f;
        else
            direction = angle1 > angle0 ? -1.f : 1.f;
        sub_02e3270(direction, Field<float>(settings, 8), dt);
        Field<float>(this, 0x720) += dt;
        if (!(Field<float>(this, 0x720) > 3.f))
            return;
    }
    field_6fc = 2;
    field_720 = 0;
}

// @func 0x002e5c10
bool PushObject::sub_02e5c10(const Unk_Vec4* target, const Unk_Vec4* normal, Locator* out)
{
    sub_02e12a0();
    Unk_Vec4 center, edges[4];
    sub_02e3df0(edges, &center);
    int index = -1;
    float best = -2.f;
    for (int i = 0; i < 4; ++i) {
        float dot = UnkV_Dot3(Unit365(edges[i].m - center.m), normal->m)[0];
        if (dot > best) {
            best = dot;
            index = i;
        }
    }
    if (index < 0)
        return false;

    __m128 edge = edges[index].m - center.m;
    __m128 direction = Unit365(edge);
    __m128 offset = -normal->m * _mm_set1_ps(Length365(edge));
    __m128 position = _mm_blend_ps(target->m, m_boundFrame.GetLocatorWs().m_pos.m, 2);
    Locator root = sub_02e12a0();
    float dot = UnkV_Dot3(direction, normal->m)[0];
    __m128 rotation = _mm_setr_ps(0,0,0,1);
    if (dot < .999999f) {
        __m128 axis = Cross365(direction, normal->m);
        float length = Length365(axis);
        if (length > 1e-5f) {
            float c = .5f + .5f * dot;
            float s = .5f - .5f * dot;
            float w = c <= 0.f ? 0.f : __builtin_sqrtf(c);
            float scale = (s <= 0.f ? 0.f : __builtin_sqrtf(s)) / length;
            rotation = _mm_blend_ps(axis * _mm_set1_ps(scale), _mm_set1_ps(w), 8);
        } else if (dot < 0.f) {
            rotation = _mm_setr_ps(0,1,0,0);
        }
    }
    out->m_pos.m = position + offset;
    out->m_rot.m = UnkQ_Mul(root.m_rot.m, rotation);
    return true;
}

// @func 0x002e63c0
void PushObject::sub_02e63c0()
{
    sub_02e16d0();
    m_flags |= 0x400000;
    sub_07cdd90(sub_090b000(RootBody365(this)));
    Field<U32>(this, 0x790) = Field<U32>(Field<void*>(this, 0xb0), 0x10);
    field_6fc = 4;
}

// @func 0x002e66f0
// With flag 0x10000: clear +0x6fc..+0x727 and flags 0x10000 | 0x20000.  Then sub_02dd900.
void PushObject::sub_02e66f0()
{
    if (m_flags & 0x10000) {
        // Q14: the two flags are cleared on either side of the other stores, as the original's load and store show.
        field_700 = _mm_setzero_ps();
        field_710 = _mm_setzero_ps();
        m_flags &= ~0x10000u;
        field_6fc = 0;
        field_720 = 0;
        m_flags &= ~0x20000u;
        field_724 = 0;
    }
    sub_02dd900();
}

// @func 0x002e70b0
// Flag 0x40 set: state 0 becomes 2 (flag cleared) once +0x6b0 > 0.  Clear: in state 2,
// sub_02e1be0.
void PushObject::sub_02e70b0()
{
    if (m_flags & 0x40) {
        if (field_4a8 == 0 && field_6b0 > 0.0f) {
            field_4a8 = 2;
            m_flags &= ~0x40u;
        }
    } else if (field_4a8 == 2) {
        sub_02e1be0();
    }
}

// @func 0x002e7100
void PushObject::sub_02e7100()
{
    float& time = Field<float>(this, 0x6c0);
    if (!(time >= 0.f)) {
        time = -1.f;
        return;
    }
    field_4c4 -= GetProcessDeltaTime();
    if (field_4c4 < 0.f) {
        const auto* def = sub_02da720();
        sub_02e1e10(Field<float>(def, 0x68), Field<float>(def, 0x6c));
        field_4c4 = 0.06f;
    }
    time -= GetProcessDeltaTime();
}

// @func 0x002e7190
void PushObject::InitializeBuoyancy(void* params)
{
    Field<float>(this, 0xd00) = 0.f;
    if (!(m_flags & 0x200))
        return;
    if (auto* body = RootBody365(this)) {
        field_6e8 = new Unk_FloatCtrl;
        typedef float (*ReadFloat)(void*, U32, const float*);
        typedef U32 (*ReadId)(void*, U32, const U32*);
        const float defaultBuoyancy = 1.5f;
        float buoyancy = Slot365<ReadFloat>(params, 0x18)(params, 0x45cc43e2, &defaultBuoyancy);
        const U32 defaultId = 0xd72163bc;
        U32 id = Slot365<ReadId>(params, 0x20)(params, 0x79b8583c, &defaultId);
        auto& def = Field<const Unk_BuoyancyDef*>(this, 0x6f0);
        def = static_cast<const Unk_BuoyancyDef*>(sub_0bc4d50(id, 0x713ad6ae, NULL));
        auto* pHavokBody = Entity(body);
        RECON_ASSERT(pHavokBody, "pHavokBody", PUSH_FILE, "InitializeBuoyancy", 0x78d);
        void* motion = &Field<U8>(pHavokBody, 0x150);
        __m128 inertia[3];
        Slot365<void (*)(void*, __m128*)>(motion, 0x30)(motion, inertia);
        sub_08f3be0(static_cast<Unk_FloatCtrl*>(field_6e8), pHavokBody, def, buoyancy, 0.f);
        static_cast<Unk_FloatCtrl*>(field_6e8)->field_178 = 0.f;
        Field<float>(this, 0x6e4) = buoyancy;
    }
    sub_02da730(false);
}

// @func 0x002e7310
void PushObject::sub_02e7310()
{
    if (!(m_flags & 0x200))
        return;
    auto* ctrl = static_cast<Unk_FloatCtrl*>(field_6e8);
    sub_08f4010(ctrl);
    float value = ctrl->field_144;
    if (value > 0.f && Field<float>(this, 0xd00) == 0.f) {
        // Q14: copy only the 32-bit object ID into the first of four distinct slots.
        Unk_BoxedValue param0, param1, param2, param3;
        const U32 objectId = Field<U32>(this, 0xa8);
        param0.m_type = 3;
        __builtin_memcpy(&param0.m_value, &objectId, sizeof(U32));
        param1.m_type = 0;
        param1.m_value = 0;
        param2.m_type = 0;
        param2.m_value = 0;
        param3.m_type = 0;
        param3.m_value = 0;
        sub_0777390(&g_1642b90, 0x16382af1, &param0, &param1, &param2, &param3);
    }
    Field<float>(this, 0xd00) = value;
}

static inline Unk_HkShape* AllocateShape365(U16 size)
{
    auto* p = static_cast<Unk_HkShape*>(tls_m018->m_pHeap->BlockAlloc(size));
    Field<U16>(p, 8) = size;
    return p;
}
static inline void ReleaseShape365(Unk_HkShape* p)
{
    reinterpret_cast<Unk_HkReferencedObject*>(p)->sub_0e26d90();
}
static inline Unk_HkShape* Shape365(RigidBody* body)
{
    return Field<Unk_HkShape*>(Entity(body), 0x20);
}
static inline Unk_HkShape* Child365(Unk_HkShape* shape, int index)
{
    return Field<Unk_HkShape*>(Field<void*>(shape, 0x28), index * 0x20);
}
static inline Unk_Vec4 CornerPoint365(PushObject* object, const Unk_Vec4* pos, __m128& direction)
{
    Unk_Vec4 corners[4];
    object->sub_02e3b40(corners, NULL);
    float closest = __FLT_MAX__;
    int index = -1;
    __m128 center = _mm_setzero_ps();
    for (int i = 0; i < 4; ++i) {
        center += corners[i].m;
        float d = Length365(pos->m - corners[i].m);
        if (d < closest) {
            closest = d;
            index = i;
        }
    }
    __m128 four = _mm_set1_ps(4.f);
    __m128 r = _mm_rcp_ps(four);
    r += r * (_mm_setzero_ps() - (four * r + _mm_set1_ps(-1.f)));
    center *= r;
    __m128 offset = corners[index].m - center;
    __m128 sq = offset * offset;
    __m128 d = _mm_set1_ps(sq[2] + (sq[0] + sq[1]));
    r = _mm_rsqrt_ps(d);
    r += (r * _mm_set1_ps(0.5f)) * (_mm_setzero_ps() - (d * (r * r) + _mm_set1_ps(-1.f)));
    direction = _mm_and_ps(offset * r, _mm_cmplt_ps(_mm_set1_ps(1.e-30f), d));
    return corners[index].m + direction * four;
}

// @func 0x002e73e0
void PushObject::sub_02e73e0(void*, const Unk_Vec4* pos, const Unk_Vec4* dir, float force, float scale)
{
    auto* body = RootBody365(this);
    if (!body || !(m_flags & 0x200))
        return;
    auto& previous = Field<U32>(this, 0xd04);
    if (I32(Field<U32>(Field<void*>(this, 0xb0), 0x10) - previous) < 301)
        return;
    const auto* def = sub_02da720();
    float mass = sub_02e2170();
    __m128 outward;
    Unk_Vec4 point = CornerPoint365(this, pos, outward);
    float amount = mass * force * Field<float>(def, 0x7c) * scale;
    if (amount > 0.f) {
        Unk_Vec4 impulse = _mm_set1_ps(amount) * dir->m;
        sub_090c2c0(body, &point, &impulse);
    }
    Unk_Vec4 reaction = (_mm_setzero_ps() - outward) * _mm_set1_ps(amount);
    sub_090c2c0(body, &point, &reaction);
    previous = Field<U32>(Field<void*>(this, 0xb0), 0x10);
}

// @func 0x002e7a00
void PushObject::sub_02e7a00(const Unk_Vec4* pos, const Unk_Vec4* dir, float force, float scale)
{
    auto* body = RootBody365(this);
    if (!body || !(m_flags & 0x200))
        return;
    sub_02da720();
    float mass = sub_02e2170();
    __m128 outward;
    Unk_Vec4 point = CornerPoint365(this, pos, outward);
    Unk_Vec4 impulse = _mm_set1_ps(mass) * dir->m * _mm_set1_ps(force) * _mm_set1_ps(scale);
    sub_090c2c0(body, &point, &impulse);
}

// @func 0x002e7f90
void PushObject::InitializeCollisionShapes()
{
    field_ce0 = 0;
    Field<Unk_HkShape*>(this, 0xcd8) = NULL;
    m_flags &= 0xc3ffffff;
    const auto* def = sub_02da720();
    if (!def || !def->field_c8)
        return;

    RigidBody* body = RootBody365(this);
    auto* oldShape = Shape365(body);
    RECON_ASSERT(oldShape, "oldShape", PUSH_FILE, "InitializeCollisionShapes", 0x82f);
    auto** originals = &Field<Unk_HkShape*>(this, 0xc58);
    if (oldShape->m_type == 8) {
        typedef U32 (*NumChildren)(Unk_HkShape*);
        for (U32 i = 0; i < Slot365<NumChildren>(oldShape, 0xb8)(oldShape); ++i)
            originals[field_ce0++] = Child365(oldShape, i);
        RECON_ASSERT(field_ce0 <= 16, "m_numOriginalMainBodyShapes <= kMaxNumOriginalCollisionShapes",
                     PUSH_FILE, "InitializeCollisionShapes", 0x837);
        Field<Unk_HkShape*>(this, 0xcd8) = oldShape;
    } else {
        originals[0] = oldShape;
        field_ce0 = 1;
    }
    sub_08e3df0();
    sub_0e26c80(oldShape);
    Unk_HkShape* shapes[20];
    for (I32 i = 0; i < field_ce0; ++i)
        shapes[i] = originals[i];
    U64 data = reinterpret_cast<U64>(sub_0909750(body)) | 0x20002200;
    if (field_210)
        sub_091e340((Unk_CompositeBodyData*)field_210, kRootJoint);
    Unk_HkTransform transform;
    Identity365(transform);
    Unk_HkAabb box;
    GetOriginalMainBodyShapeAabb(&transform, &box);
    __m128 size = box.m_max - box.m_min;
    __m128 half = _mm_rcp_ps(_mm_set1_ps(2.f));
    half += half * (_mm_setzero_ps() - (half + half + _mm_set1_ps(-1.f)));
    __m128 z = _mm_setr_ps(0.f, 0.f, size[2], 0.f) * half;
    __m128 x = _mm_setr_ps(size[0], 0.f, 0.f, 0.f) * half;
    __m128 offsets[4] = {z, x, -z, -x};
    float radius = Field<float>(def, 0xcc);
    RECON_ASSERT(radius > 0.f, "capsuleRadius > 0.f", PUSH_FILE, "InitializeCollisionShapes", 0x852);
    for (I32 i = 0; i < 4; ++i) {
        __m128 axis = offsets[i] + offsets[i] * _mm_set1_ps(radius);
        __m128 shift = _mm_setr_ps(0.f, Field<float>(def, 0xd0), 0.f, 0.f);
        __m128 a = axis + _mm_setr_ps(0.f, radius, 0.f, 0.f) + shift;
        __m128 b = axis + _mm_setr_ps(0.f, 2.f - radius, 0.f, 0.f) + shift;
        auto* shape = AllocateShape365(0x40);
        sub_0f3edd0(reinterpret_cast<Unk_971Capsule*>(shape), &a, &b, radius);
        shapes[field_ce0 + i] = shape;
        shape->m_userData = data;
    }
    U32 layer = Field<U32>(Entity(body), 0x4c) & 0x3f;
    RECON_ASSERT(field_ce0 > 0, "m_numOriginalMainBodyShapes > 0", PUSH_FILE, "InitializeCollisionShapes", 0x866);
    auto* list = AllocateShape365(0x80);
    sub_0f3c9e0(list, shapes, field_ce0 + 4, 1);
    for (I32 i = 0; i < 4; ++i)
        ReleaseShape365(shapes[field_ce0 + i]);
    for (I32 i = 0; i < field_ce0; ++i)
        sub_0f3d790(list, i, layer);
    for (I32 i = 0; i < 4; ++i)
        sub_0f3d790(list, field_ce0 + i, 0x17);
    sub_0909c80(body, list);
    ReleaseShape365(list);
    list = Shape365(body);
    for (I32 i = 0; i < 4; ++i)
        sub_0f3d0d0(list, field_ce0 + i);
    m_flags |= 0x4000000;
    sub_08e40f0();
}

// @func 0x002e85d0
// Flag 0x8000000 set once: settings +0xc8, flag 0x4000000 and +0xce0 > 0.
void PushObject::sub_02e85d0()
{
    const Unk_PushObjectDef* pDef = sub_02da720();
    if (!pDef || !pDef->field_c8)
        return;
    const U32 flags = m_flags;
    if ((flags & 0x4000000) && !(flags & 0x8000000) && field_ce0 > 0)
        m_flags = flags | 0x8000000;
}

// @func 0x002e8620
I32 PushObject::sub_02e8620(NdGameObject* object, Unk_HkShape* list, const Locator* loc)
{
    float closest = __FLT_MAX__;
    I32 index = -1;
    for (I32 i = 0; i < 4; ++i) {
        auto* shape = Child365(list, field_ce0 + i);
        sub_08e4320();
        Unk_HkTransform transform;
        Identity365(transform);
        Unk_HkAabb box;
        typedef void (*Bounds)(Unk_HkShape*, const Unk_HkTransform*, float, Unk_HkAabb*);
        Slot365<Bounds>(shape, 0x28)(shape, &transform, 0.f, &box);
        sub_08e43c0();
        __m128 center = (box.m_min + box.m_max) * _mm_set1_ps(0.5f);
        __m128 ws = UnkQ_Rotate(loc->m_rot.m, center) + loc->m_pos.m;
        __m128 delta = object->m_boundFrame.GetLocatorWs().m_pos.m - ws;
        __m128 sq = delta * delta;
        float d = sq[2] + (sq[0] + sq[1]);
        if (d < closest) {
            closest = d;
            index = i;
        }
    }
    return index;
}

// @func 0x002e87d0
void PushObject::ChangeCollisionShapesOnGrab(I32 index)
{
    const auto* def = sub_02da720();
    if (!def || !def->field_c8 || !(m_flags & 0x4000000) || field_ce0 <= 0)
        return;
    sub_08e3df0();
    auto* shape = Shape365(RootBody365(this));
    RECON_ASSERT(shape->m_type == 8, "pShape->getType() == HK_SHAPE_LIST",
                 PUSH_FILE, "ChangeCollisionShapesOnGrab", 0x8bf);
    if (index != -1 && shape) {
        sub_0f3d100(shape, field_ce0 + index);
        m_flags = (m_flags & 0xd7ffffff) | 0x20000000;
    }
    sub_08e40f0();
}

// @func 0x002e88e0
void PushObject::sub_02e88e0()
{
    const auto* def = sub_02da720();
    if (!def || !def->field_c8 || (m_flags & 0x24000000) != 0x24000000 || field_ce0 <= 0)
        return;
    sub_08e3df0();
    if (auto* body = RootBody365(this)) {
        auto* shape = Shape365(body);
        for (I32 i = 0; i < 4; ++i)
            sub_0f3d0d0(shape, field_ce0 + i);
        m_flags &= ~0x20000000;
    }
    sub_08e40f0();
}

// @func 0x002e9230
void PushObject::vf_608(U64 composite)
{
    if (field_260) {
        Unk_NavMeshHandle handle;
        sub_08990b0(&handle, NULL);
        Field<Unk_NavMeshHandle>(field_260, 0x10) = handle;
    }
    auto* data = reinterpret_cast<Unk_CompositeBodyData*>(composite);
    U32 count = data->m_numBodies;
    if (!count || !sub_08e4250())
        return;

    Unk_Vec4 min = _mm_set1_ps(__FLT_MAX__);
    Unk_Vec4 max = _mm_set1_ps(-__FLT_MAX__);
    auto* root = RootBody365(this);
    Locator loc = m_boundFrame.GetLocatorWs();
    for (U32 i = 0; i < count; ++i) {
        auto* body = data->m_pBodies[i].AsBody();
        if (body != root) {
            sub_0907730(body, &min, &max, &loc);
            continue;
        }
        // The extra collision capsules are excluded from the navigation bounds.
        Unk_HkTransform transform;
        transform.m_translation = UnkQ_InvRotate(loc.m_rot.m, body->m_loc.m_pos.m - loc.m_pos.m);
        __m128 q = UnkQ_Mul(UnkQ_Conj(loc.m_rot.m), body->m_loc.m_rot.m);
        sub_0e20300(transform.m_col, &q);
        Unk_HkAabb box;
        GetOriginalMainBodyShapeAabb(&transform, &box);
        min.m = _mm_min_ps(min.m, box.m_min);
        max.m = _mm_max_ps(max.m, box.m_max);
    }
    vf_600((U64)&loc, (U64)&min, (U64)&max);
}

// @func 0x002e9510 sym=_ZN10PushObjectD0Ev

// @func 0x002e94c0 sym=_ZN10PushObjectD1Ev
// The cast jobs +0xa00 and +0x7b0, then the interact control (+0x4c8, inline destructor).
// The original then tail-calls NdDrawableObject's D1 (NdSimpleObject's destructor inlined)
// [V 0x2e9504]; UNRESOLVED whether the build's base call resolves the same way (the declared
// ~NdSimpleObject is out of line).
PushObject::~PushObject()
{
    sub_0927c10((Unk_CastJob*)m_jobA00);
    sub_0927c10((Unk_CastJob*)m_job7b0);
}

// Inline virtuals (unk/game-interactable.h), emitted here with the vtable.
// @func 0x002e9570 sym=_ZN10PushObject6vf_1e8Ev
// @func 0x002e9580 sym=_ZN10PushObject6vf_3f0Ev
// @func 0x002e9590 sym=_ZN10PushObject6vf_480Em
// @func 0x002e95a0 sym=_ZN10PushObject6vf_548Ev
// @func 0x002e95b0 sym=_ZN10PushObject6vf_550Ev
// @func 0x002e95c0 sym=_ZN10PushObject6vf_588Ev
