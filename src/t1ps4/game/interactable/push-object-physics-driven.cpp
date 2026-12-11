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
// Not reconstructed (left out, see the report): the large functions (OverridePhysicalProperty,
// UpdateMagnetRotate, InitializeBuoyancy, InitializeCollisionShapes, UpdatePlayerCollisionShape,
// ...), the composite-body helpers 0x2e16d0 / 0x2e1720 / 0x2e2170 (callees undeclared), the empty
// functions 0x2e9220 / 0x2e94a0 and the listener D0 0x2e94b0 (class and signatures unknown).
//
// Names: none added (OverridePhysicalProperty etc. are DB names of functions not done here).
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"        // sub_0927c10
#include "unk/game-interactable.h"  // PushObject
#include "unk/ndphys.h"             // Unk_CompositeBodyData, sub_091e340
#include "unk/state-script.h"       // g_1642b90, sub_0776d40
#include "unk/game-ai.h"            // sub_0104ae0
#include "unk/simd-vec.h"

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

// @func 0x002e2270
// No callers; rdi unread (the points come in rsi..r8 [V]): a member [I].  Cubic Bezier
// (1, 3, 3, 1 weights) of the second floats of four points at t.
float PushObject::sub_02e2270(float t, const float* p0, const float* p1, const float* p2, const float* p3)
{
    const float s = 1.0f - t;
    const float s2 = s * s;
    const float t2 = t * t;
    return s * s2 * p0[1] + s2 * 3.0f * t * p1[1] + t2 * (s * 3.0f) * p2[1] + t2 * t * p3[1];
}

// @func 0x002e22d0
// No callers; rdi unread (the array comes in rsi [V]): a member [I].  The same with the four
// points in one array of (x, y) pairs.
float PushObject::sub_02e22d0(float t, const float* p)
{
    const float s = 1.0f - t;
    const float s2 = s * s;
    const float t2 = t * t;
    return s * s2 * p[1] + s2 * 3.0f * t * p[3] + t2 * (s * 3.0f) * p[5] + t2 * t * p[7];
}

// @func 0x002e40f0
// No callers; this unused [V: rsi not read].  Cross product c x (a - b) through yzx shuffles.
Unk_Vec4 PushObject::sub_02e40f0(const Unk_Vec4* pA, const Unk_Vec4* pB, const Unk_Vec4* pC)
{
    const __m128 d = _mm_sub_ps(pA->m, pB->m);
    const __m128 c = pC->m;
    const __m128 t = _mm_sub_ps(_mm_mul_ps(c, _mm_permute_ps(d, 9)), _mm_mul_ps(d, _mm_permute_ps(c, 9)));
    return Unk_Vec4(_mm_permute_ps(t, 9));
}

// @func 0x002e4510
// +0x4c4 = random value in the range [1]..[2] of record +0x5b0.
void PushObject::sub_02e4510()
{
    const float* p = sub_02de460();
    field_4c4 = sub_0104ae0(p[1], p[2]);
}

// @func 0x002e66f0
// With flag 0x10000: clear +0x6fc..+0x727 and flags 0x10000 | 0x20000.  Then sub_02dd900.
void PushObject::sub_02e66f0()
{
    if (m_flags & 0x10000) {
        field_700 = _mm_setzero_ps();
        field_710 = _mm_setzero_ps();
        field_6fc = 0;
        field_720 = 0;
        m_flags &= ~0x30000u;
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
