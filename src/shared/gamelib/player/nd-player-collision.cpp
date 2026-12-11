// shared/src/gamelib/player/nd-player-collision.cpp (TU 830, 0x7f5030..0x7fddf5, 80 functions;
// partial: see "Not reconstructed").  Reconstruction by o55-gply-15.  Path from the TU's
// source-path string (database evidence unique-cpp-path-string; the assert file strings below).
//
// The gamelib player collision base, Unk_NdPlayerCollision (unk/gamelib-player.h; vtable
// 0x14e3ac0, 32 slots, sizeof 0x450).  The player embeds the t1ps4 subclass Unk_14b8110 at
// +0x1e30 (t1ps4 player/player-collision.cpp, TU 473).  The class name is a placeholder (no type
// record); Init, GetGroundPos and GetGroundNormalRaw are assert function names [N].
//
// Free functions: sub_07f9950, sub_07f9960 and sub_07f8210 / sub_07f8990 are declared in
// unk/gamelib-player.h as free functions taking the object (the prototypes their callers in
// other TUs use); they are members in the original (`this` in rdi) [I], kept as declared.
//
// 50 of 80 functions here.  Not reconstructed (never claimed or released; UNRESOLVED), mostly the
// large move / ground-check bodies: 0x7f5c80 MoveAtCurrentVelocity, 0x7f5fb0 SwimMoveAtCurrentVelocity,
// 0x7f6360, 0x7f7130, 0x7f75e0, 0x7f7850, 0x7f79d0, 0x7f7d70, 0x7f8270, 0x7f8630, 0x7f89f0,
// 0x7f8d60, 0x7f9220, 0x7f9a70, 0x7f9d80, 0x7f9f00 StandingGroundCheckGather, 0x7fa630
// FallingGroundCheckGather, 0x7faa10 (slot +0xf8), 0x7fae60, 0x7faff0, 0x7fb580 (slot +0x40),
// 0x7fb910 GatherUpdateOnExternal (slot +0x48), 0x7fc010 SetHangingOnObject, 0x7fc1e0
// FullyDettachFromHangingObject, 0x7fc360, 0x7fce40, 0x7fd1a0, 0x7fd5f0, 0x7fd780 (slot +0x98);
// 0x7fdcf0 (debug text of +0x170) needs sub_08eb290 (TU 928, path-less, not declared) and the
// t1ps4 name table g_1519620.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/assert.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, GetProcessDeltaTime, sub_0a72150, g_176fe00
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"      // RigidBodyHandle, Locator, Unk_Binding, BoundFrame
#include "unk/game-object.h"      // NdLocatableObject, sub_0927c10, sub_0927f80, sub_0a6c2d0
#include "unk/ndphys.h"           // Unk_ProbeFilter28
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[])
#include "unk/gamelib-script.h"   // sub_07e05f0
#include "unk/startup.h"          // g_1524a70, sub_0c84610
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/gamelib-player.h"   // Unk_NdPlayerCollision

#define ND_PLAYER_COLLISION_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/player/nd-player-collision.cpp"

// Lanes x, y, z are finite (w ignored): vpermilps 0xa4, and with the exponent mask, cmpeqps,
// movmskps == 0.
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// All four lanes finite (no lane shuffle): IsFinite of a splatted scalar.
static inline bool IsFiniteV(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, inf), inf)) == 0;
}

// Length (splatted): x * rsqrt(x) with one Newton step, 0 below FLT_MIN.
static inline __m128 Unk_Length(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v));
}

static inline double Unk_X(__m128 v) { return _mm_cvtss_f32(v); }
static inline double Unk_Y(__m128 v) { return _mm_cvtss_f32(_mm_movehdup_ps(v)); }
static inline double Unk_Z(__m128 v) { return _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))); }

static inline bool IsFiniteF(float f)
{
    union { float f; uint32_t u; } bits;
    bits.f = f;
    return (bits.u & 0x7f800000) != 0x7f800000;
}

// The owner process without the NULL / id checks of Unk_ProcessFromHandle (0x7fb488).
static inline Process* Unk_OwnerUnchecked(const Unk_ProcessHandle& h)
{
    Process* p = h.m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// @func 0x007f5030
// Slot +0x10, Init [N 'Init' with 'IsFinite(m_blendFromFormerAttachedObjectSpeed)', line 0x41]:
// reset the state for the owner; m_158 = speed, m_160 = b.  pOwner's bound frame is read without
// a NULL check.
void Unk_NdPlayerCollision::vf_10(Process* pOwner, float speed, bool b)
{
    const __m128 identity = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_velocity = _mm_setzero_ps();
    m_groundPos = _mm_setzero_ps();
    m_groundNormal = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pOwner != NULL) {
        pRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    }
    m_hOwner.m_pRec = pRec;
    m_hOwner.m_id = id;
    m_43c = true;
    m_b0 = _mm_setzero_ps();
    m_c0 = identity;
    m_d0 = identity;
    m_e0 = _mm_setzero_ps();
    m_f0 = _mm_setzero_ps();
    m_160 = b;
    m_70 = _mm_setzero_ps();
    m_90 = _mm_setzero_ps();
    m_a0 = _mm_setzero_ps();
    m_80 = identity;
    m_15c = 0.1f;
    m_167 = false;
    m_16a = false;
    m_168 = false;
    m_163 = true;
    m_164 = true;
    m_161 = false;
    m_150 = 1.0f;
    m_154 = 1.0f;
    m_158 = speed;
    RECON_ASSERT(IsFiniteF(m_158), "IsFinite(m_blendFromFormerAttachedObjectSpeed)",
                 ND_PLAYER_COLLISION_FILE, "Init", 0x41);
    m_10 = static_cast<NdLocatableObject*>(pOwner)->m_boundFrame.GetLocatorWs();
    m_169 = false;
    m_170 = 0;
    m_178 = 0.0f;
    m_17c = 0;
    __atomic_store_n(&m_440, (uint64_t)0, __ATOMIC_SEQ_CST);
    m_430 = NULL;
    m_438 = 0;
}

// @func 0x007f51d0 sym=_ZN21Unk_NdPlayerCollisionD2Ev
// Destructor: free the record array, then the three cast jobs (members in reverse order).
Unk_NdPlayerCollision::~Unk_NdPlayerCollision()
{
    if (m_430 != NULL) {
        sub_0c81070(m_430);
        m_430 = NULL;
    }
    sub_0927c10((Unk_CastJob*)m_job360);
    sub_0927c10((Unk_CastJob*)m_job290);
    sub_0927c10((Unk_CastJob*)m_job1c0);
}

// @func 0x007f5230 sym=_ZN21Unk_NdPlayerCollisionD0Ev

// @func 0x007f52a0
// m_velocity = delta / dt when dt > 1e-4 (asserts lines 0x5c, 0x5d), else 0.
void SetVelocityFromDelta(Unk_NdPlayerCollision* self, const Unk_Vec4& delta)
{
    if (GetProcessDeltaTime() > 0.0001f) {
        const __m128 dt = _mm_set1_ps(GetProcessDeltaTime());
        self->m_velocity = _mm_mul_ps(UnkV_RecipNR(dt), delta.m);
        RECON_ASSERT(IsFinite3(self->m_velocity.m) && IsFiniteV(Unk_Length(self->m_velocity.m)),
                     "IsFinite(m_velocity) && IsFinite(Length(m_velocity))", ND_PLAYER_COLLISION_FILE,
                     "SetVelocityFromDelta", 0x5c);
        RECON_ASSERT(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(self->m_velocity.m, self->m_velocity.m))) < 1e14f,
                     "LengthSqr(m_velocity) < Sqr(1e7f)", ND_PLAYER_COLLISION_FILE,
                     "SetVelocityFromDelta", 0x5d);
    } else {
        self->m_velocity = _mm_setzero_ps();
    }
}

// @func 0x007f5430
// m_velocity = vel (asserts lines 0x68, 0x69).
void SetVelocity(Unk_NdPlayerCollision* self, const Unk_Vec4& vel)
{
    self->m_velocity = vel;
    RECON_ASSERT(IsFinite3(self->m_velocity.m) && IsFiniteV(Unk_Length(self->m_velocity.m)),
                 "IsFinite(m_velocity) && IsFinite(Length(m_velocity))", ND_PLAYER_COLLISION_FILE,
                 "SetVelocity", 0x68);
    RECON_ASSERT(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(self->m_velocity.m, self->m_velocity.m))) < 1e14f,
                 "LengthSqr(m_velocity) < Sqr(1e7f)", ND_PLAYER_COLLISION_FILE, "SetVelocity", 0x69);
}

// @func 0x007f5580
// Five callers.  Place the owner so that its m_a0 offset (rotated by its current world rotation)
// plus m_90 lands on pos, then set its rotation to rot normalised ((0, 0, 0, 1) when degenerate).
// The owner is not NULL-checked.
void Unk_NdPlayerCollision::sub_07f5580(const Unk_Vec4& pos, const Unk_Vec4& rot)
{
    NdLocatableObject* pOwner =
        static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id));
    const Unk_Vec4 newPos(_mm_sub_ps(_mm_sub_ps(pos.m, m_90.m),
                                     UnkQ_Rotate(pOwner->m_boundFrame.GetLocatorWs().m_rot.m, m_a0.m)));
    pOwner->sub_07cde20(newPos);
    pOwner = static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id));
    const __m128 q = rot.m;
    const Unk_Vec4 newRot(UnkV_NormalizeOr(q, UnkV_Dot4(q, q), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    pOwner->sub_07cded0(newRot);
}

// @func 0x007f57c0
// No callers.  The position half of sub_07f5580.
void Unk_NdPlayerCollision::sub_07f57c0(const Unk_Vec4& pos)
{
    NdLocatableObject* pOwner =
        static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id));
    const Unk_Vec4 newPos(_mm_sub_ps(_mm_sub_ps(pos.m, m_90.m),
                                     UnkQ_Rotate(pOwner->m_boundFrame.GetLocatorWs().m_rot.m, m_a0.m)));
    pOwner->sub_07cde20(newPos);
}

// @func 0x007f5900
// No callers.  The rotation half of sub_07f5580.
void Unk_NdPlayerCollision::sub_07f5900(const Unk_Vec4& rot)
{
    NdLocatableObject* pOwner =
        static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id));
    const __m128 q = rot.m;
    const Unk_Vec4 newRot(UnkV_NormalizeOr(q, UnkV_Dot4(q, q), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    pOwner->sub_07cded0(newRot);
}

// @func 0x007f5a10
void Unk_NdPlayerCollision::sub_07f5a10(RigidBodyHandle h)
{
    m_180.m_pBody = h.m_pBody;
    m_180.m_id = h.m_id;
}

// @func 0x007f5a20
// No callers.  sub_07f5580(pos, rotation from dir with y cleared about the up axis).
void Unk_NdPlayerCollision::sub_07f5a20(const Unk_Vec4& pos, const Unk_Vec4& dir)
{
    const Unk_Vec4 flat(_mm_blend_ps(_mm_setzero_ps(), dir.m, 0xd));
    const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    const Unk_Vec4 rot = sub_0c6e230(flat, up, true);
    sub_07f5580(pos, rot);
}

// @func 0x007f5a90
// No callers.  World rotation of the owner's bound frame (owner not NULL-checked).
Unk_Vec4 Unk_NdPlayerCollision::sub_07f5a90() const
{
    Process* p = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    return static_cast<NdLocatableObject*>(p)->m_boundFrame.GetLocatorWs().m_rot;
}

// @func 0x007f5b40
// No callers.  The inverse of sub_07f57c0: owner position + m_90 + m_a0 rotated by the owner's
// rotation (two GetLocatorWs calls; owner not NULL-checked).
Unk_Vec4 Unk_NdPlayerCollision::sub_07f5b40() const
{
    BoundFrame& frame =
        static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id))->m_boundFrame;
    const __m128 base = _mm_add_ps(frame.GetLocatorWs().m_pos.m, m_90.m);
    return _mm_add_ps(base, UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, m_a0.m));
}

// @func 0x007f5e70
// No callers.  sub_07f5580(sub_07f8d60(delta), owner rotation * rot).
void Unk_NdPlayerCollision::sub_07f5e70(const Unk_Vec4& delta, const Unk_Vec4& rot)
{
    m_162 = false;
    const Unk_Vec4 pos = sub_07f8d60(delta);
    Process* p = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    const Locator loc = static_cast<NdLocatableObject*>(p)->m_boundFrame.GetLocatorWs();
    const Unk_Vec4 newRot(UnkQ_Mul(loc.m_rot.m, rot.m));
    sub_07f5580(pos, newRot);
}

// @func 0x007f8200
// No callers; empty.
void Unk_NdPlayerCollision::sub_07f8200()
{
}

// @func 0x007f8210
// Move by m_velocity * dt with no rotation (identity quaternion).
void sub_07f8210(Unk_NdPlayerCollision* self)
{
    self->m_162 = false;
    const __m128 vel = self->m_velocity.m;
    const float dt = GetProcessDeltaTime();
    const Unk_Vec4 delta(_mm_mul_ps(_mm_set1_ps(dt), vel));
    const Unk_Vec4 rot(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    self->sub_07f8270(delta, rot);
}

// @func 0x007f85d0
// No callers.  As sub_07f8210 with sub_07f8630.
void Unk_NdPlayerCollision::sub_07f85d0()
{
    m_162 = false;
    const __m128 vel = m_velocity.m;
    const float dt = GetProcessDeltaTime();
    const Unk_Vec4 delta(_mm_mul_ps(_mm_set1_ps(dt), vel));
    const Unk_Vec4 rot(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    sub_07f8630(delta, rot);
}

// @func 0x007f8990
// As sub_07f8210 with sub_07f89f0.
void sub_07f8990(Unk_NdPlayerCollision* self)
{
    self->m_162 = false;
    const __m128 vel = self->m_velocity.m;
    const float dt = GetProcessDeltaTime();
    const Unk_Vec4 delta(_mm_mul_ps(_mm_set1_ps(dt), vel));
    const Unk_Vec4 rot(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    self->sub_07f89f0(delta, rot);
}

// @func 0x007f98c0
// m_groundPos while m_43c is set (asserted finite, line 0x122), else fallback.  No callers.
Unk_Vec4 Unk_NdPlayerCollision::GetGroundPos(const Unk_Vec4& fallback) const
{
    if (m_43c) {
        RECON_ASSERT(IsFinite3(m_groundPos.m), "IsFinite(m_groundPos)", ND_PLAYER_COLLISION_FILE,
                     "GetGroundPos", 0x122);
        return m_groundPos;
    }
    return fallback;
}

// @func 0x007f9950
bool sub_07f9950(const Unk_NdPlayerCollision* self)
{
    return self->m_43c;
}

// @func 0x007f9960
// GetGroundNormalRaw (inlined) while m_43c is set, else (0, 1, 0, 0).
Unk_Vec4 sub_07f9960(const void* pCollision)
{
    const Unk_NdPlayerCollision* self = (const Unk_NdPlayerCollision*)pCollision;
    if (self->m_43c)
        return self->GetGroundNormalRaw();
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x007f99f0
// m_groundNormal, asserted finite (line 0x133).  No direct callers (inlined into 0x7f9960).
Unk_Vec4 Unk_NdPlayerCollision::GetGroundNormalRaw() const
{
    RECON_ASSERT(IsFinite3(m_groundNormal.m), "IsFinite(m_groundNormal)", ND_PLAYER_COLLISION_FILE,
                 "GetGroundNormalRaw", 0x133);
    return m_groundNormal;
}

// @func 0x007f9ef0
float Unk_NdPlayerCollision::vf_c8() const
{
    return 0.16f;
}

// @func 0x007fb2e0
// No callers.
float Unk_NdPlayerCollision::sub_07fb2e0() const
{
    const float v = m_154;
    const float r = v - GetProcessDeltaTime() / m_158;
    return 0.0f > r ? 0.0f : r;
}

// @func 0x007fb320
// 11 callers.  While the owner exists: position m_b0 * clock dt (w = 0), rotation the slerp from
// identity to m_d0 (b) or m_c0 by m_154.  Otherwise (0, identity).
Locator Unk_NdPlayerCollision::sub_07fb320(bool b) const
{
    if (Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id) != NULL) {
        const Unk_Vec4 target = b ? m_d0 : m_c0;
        const __m128 dt = _mm_set1_ps(g_1524a70.field_18->field_90.m_deltaTime);
        const __m128 pos = _mm_blend_ps(_mm_mul_ps(dt, m_b0.m), _mm_setzero_ps(), 8);
        const Unk_Vec4 identity(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        const Unk_Vec4 t(_mm_set1_ps(m_154));
        const Unk_Vec4 rot = sub_0cd19b0(identity, target, t);
        return Locator(pos, rot.m);
    }
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x007fb470
// Caller 0x4ad2c0.  m_178, cleared once the owner's clock is more than 60 ticks past m_17c.
float Unk_NdPlayerCollision::sub_07fb470()
{
    Process* p = Unk_OwnerUnchecked(m_hOwner);
    if (p->field_b0->m_frame - m_17c > 60) {
        m_178 = 0.0f;
        return 0.0f;
    }
    return m_178;
}

// @func 0x007fb500
// Slot +0x20: pass a binding to the body of m_180 to pObj's slot +0x1b0.
// UNRESOLVED: NdLocatableObject::vf_1b0 is declared with a U64 argument (unk/game-object.h);
// 0x7cdf50 reads it as a binding pointer (+0x08 handle).  Proposed: const Unk_Binding&.
void Unk_NdPlayerCollision::vf_20(NdLocatableObject* pObj)
{
    pObj->vf_1b0((U64)&static_cast<const Unk_Binding&>(Unk_Binding(m_180.ToBody())));
}

// @func 0x007fb550
// Slot +0x38: slot +0x40, wait for the +0x1c0 job, slot +0x48.
void Unk_NdPlayerCollision::vf_38()
{
    vf_40();
    sub_0927f80((Unk_CastJob*)m_job1c0);
    vf_48();
}

// @func 0x007fbf60
// Caller: one.  The process owning the rigid body the owner is bound to, or NULL (owner not
// NULL-checked before sub_07cdf20).
Process* Unk_NdPlayerCollision::sub_07fbf60() const
{
    Process* p = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    RigidBody* pBody = static_cast<NdLocatableObject*>(p)->sub_07cdf20();
    if (pBody != NULL)
        return sub_0a6c2d0(pBody);
    return NULL;
}

// @func 0x007fccc0
// Slot +0x30: probe filter with layers 0x10001a, ignoring vf_e0(pos).
void Unk_NdPlayerCollision::vf_30(Unk_ProbeFilter28* pFilter, const Unk_Vec4& pos)
{
    const Unk_ProcessHandle h = vf_e0(pos);
    pFilter->m_layers = 0x10001a;
    pFilter->field_08 = 0;
    pFilter->field_10 = h.m_pRec;
    pFilter->field_18 = h.m_id;
    pFilter->field_20 = 0;
}

// @func 0x007fcd00
// No callers; `this` not passed.  Normal of the triangle of hit (i, j) of job, normalised; the
// job's hit normal when the triangle is degenerate or not available.
Unk_Vec4 Unk_NdPlayerCollision::sub_07fcd00(Unk_CastJob* job, int32_t i, int32_t j)
{
    Unk_Vec4 verts[3];
    if (sub_0937d70(job, i, j, verts)) {
        const __m128 a = _mm_sub_ps(verts[1].m, verts[0].m);
        const __m128 b = _mm_sub_ps(verts[2].m, verts[1].m);
        const __m128 cross = _mm_permute_ps(
            _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
        const Unk_Vec4 fallback = sub_0937ab0(job, i, j);
        return UnkV_NormalizeOr(cross, UnkV_Dot3(cross, cross), fallback.m);
    }
    return sub_0937ab0(job, i, j);
}

// @func 0x007fce20
// No callers.
void Unk_NdPlayerCollision::sub_07fce20(uint64_t v)
{
    if (m_170 != v)
        m_170 = v;
}

// @func 0x007fd490
// Slot +0xe0: m_h120 (pos not read).
Unk_ProcessHandle Unk_NdPlayerCollision::vf_e0(const Unk_Vec4& pos) const
{
    Unk_ProcessHandle h;
    h.m_pRec = m_h120.m_pRec;
    h.m_id = m_h120.m_id;
    return h;
}

// @func 0x007fd4a0
// Slot +0xf0: set layer bits 0xe0 and ignore the owner process.
void Unk_NdPlayerCollision::vf_f0(Unk_ProbeFilter28* pFilter)
{
    pFilter->m_layers |= 0xe0;
    Process* p = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p != NULL) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    pFilter->field_10 = pRec;
    pFilter->field_18 = id;
}

// @func 0x007fd560
// Slot +0xd8: post event 0x4dca7d1c (no sender, no parameters) to hTarget on the bucket queue.
bool Unk_NdPlayerCollision::vf_d8(Unk_ProcessHandle hTarget)
{
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p0.m_value = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    sub_0a72150(NULL, 0, &g_176fe00, 0x4dca7d1c, hTarget.m_pRec, hTarget.m_id, &p0, &p1, &p2, &p3);
    return true;
}

// @func 0x007fd740
// Caller 0x54ca70.
bool Unk_NdPlayerCollision::sub_07fd740() const
{
    return m_168 && !g_1647394;
}

// @func 0x007fd760
// No callers.
void Unk_NdPlayerCollision::sub_07fd760()
{
    m_168 = false;
}

// @func 0x007fd770
// No callers; `this` not read.
bool Unk_NdPlayerCollision::sub_07fd770() const
{
    return g_1647394;
}

// @func 0x007fda00
// Slot +0xa0: track the owner's centre of mass (m_e0) and its velocity (m_f0); print both when
// g_1647392 is set.
void Unk_NdPlayerCollision::vf_a0()
{
    const float dt = GetProcessDeltaTime();
    Process* p = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    const Unk_Vec4 com = sub_095d030(sub_07e05f0(p));
    m_f0 = _mm_mul_ps(_mm_sub_ps(com.m, m_e0.m), UnkV_RecipNR(_mm_set1_ps(dt)));
    m_e0 = com;
    if (g_1647392) {
        sub_0c84610(2);
        sub_0c84640("Player CoM position: (%0.4f, %0.4f, %0.4f)\n", Unk_X(m_e0.m), Unk_Y(m_e0.m),
                    Unk_Z(m_e0.m));
        sub_0c84610(2);
        sub_0c84640("Player CoM velocity: (%0.4f, %0.4f, %0.4f)\n", Unk_X(m_f0.m), Unk_Y(m_f0.m),
                    Unk_Z(m_f0.m));
    }
}

// @func 0x007fdb70
// Slot +0xb0.
void Unk_NdPlayerCollision::vf_b0(float* pA, float* pB) const
{
    *pA = 0.3f;
    *pB = 0.7f;
}

// @func 0x007fdb80
// Slot +0xb8.
float Unk_NdPlayerCollision::vf_b8() const
{
    return 0.7f;
}

// @func 0x007fdb90
// Slot +0xc0.
float Unk_NdPlayerCollision::vf_c0() const
{
    return 0.0f;
}

// @func 0x007fdba0
// No callers.  Append a record (a twice, int last) when the array exists and has room.
// INFERRED: parameter order of the floats (only their registers are known).
void Unk_NdPlayerCollision::sub_07fdba0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c,
                                        const Unk_Vec4& d, int i, float f0, float f1,
                                        const Unk_Vec4& e, const Unk_Vec4& f)
{
    if (m_430 == NULL || (uint64_t)(int64_t)m_438 > 15)
        return;
    const Unk_Vec4 e2 = e;   // INFERRED: e and f are read before the record is written [V 0x7fdbc8]
    const Unk_Vec4 f2 = f;
    Unk_NdPlayerCollisionRec& r = m_430[m_438++];
    r.m_00 = a;
    r.m_10 = a;
    r.m_20 = b;
    r.m_30 = f0;
    r.m_34 = f1;
    r.m_40 = c;
    r.m_50 = d;
    r.m_60 = e2;
    r.m_70 = f2;
    r.m_80 = i;
}

// @func 0x007fdc40
// No callers.  Append a record when the array exists and has room.
// INFERRED: parameter order of the floats (only their registers are known).
void Unk_NdPlayerCollision::sub_07fdc40(const Unk_Vec4& v0, const Unk_Vec4& v1, const Unk_Vec4& v2,
                                        float f0, float f1, const Unk_Vec4& v3, const Unk_Vec4& v4,
                                        int i, const Unk_Vec4& v5, const Unk_Vec4& v6)
{
    if (m_430 == NULL || (uint64_t)(int64_t)m_438 > 15)
        return;
    Unk_NdPlayerCollisionRec& r = m_430[m_438++];
    r.m_00 = v0;
    r.m_10 = v1;
    r.m_20 = v2;
    r.m_30 = f0;
    r.m_34 = f1;
    r.m_40 = v3;
    r.m_50 = v4;
    r.m_60 = v5;
    r.m_70 = v6;
    r.m_80 = i;
}

// @func 0x007fdd90
// No callers; empty.
void Unk_NdPlayerCollision::sub_07fdd90()
{
}

// @func 0x007fdda0
// Called from 0x3d00; empty.  UNRESOLVED role.
void Unk_NdPlayerCollision::sub_07fdda0()
{
}

// @func 0x007fddb0
// Slot +0x18.
bool Unk_NdPlayerCollision::vf_18()
{
    return false;
}

// @func 0x007fddc0
// Slot +0x70.
float Unk_NdPlayerCollision::vf_70() const
{
    return 1.8f;
}

// @func 0x007fddd0
// Slot +0x78 (a not read).
float Unk_NdPlayerCollision::vf_78(int a) const
{
    return 0.5f;
}

// @func 0x007fdde0
// Slot +0x80.
float Unk_NdPlayerCollision::vf_80() const
{
    return 0.0f;
}

// @func 0x007fddf0
// Slot +0x88.
float Unk_NdPlayerCollision::vf_88() const
{
    return 0.0f;
}
