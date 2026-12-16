// shared/src/gamelib/player/nd-player-collision.cpp (TU 830, 0x7f5030..0x7fddf5, 80 functions;
// 80 reconstructed).  Reconstruction by o55-gply-15.  Path from the TU's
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
    if (reinterpret_cast<const uint8_t&>(m_43c) != 0) {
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

// Reconstruction by player8.
#include "unk/player-tu0830-extra.h"

#include <math.h>
#include <stdio.h>
extern const char* g_1519620[0x49];
void sub_08eb290(const uint64_t*,char*,uint32_t);

namespace {
using Collision = Unk_NdPlayerCollision;
using Vec = Unk_Vec4;

static NdLocatableObject* Owner(const Collision* c)
{
    return static_cast<NdLocatableObject*>(Unk_ProcessFromHandle(c->m_hOwner.m_pRec,c->m_hOwner.m_id));
}
static __m128 UnitOr(__m128 v, __m128 fallback)
{
    auto length = UnkV_Dot3(v,v);
    return length[0]>1.e-30f ? _mm_mul_ps(v,UnkV_RsqrtNR(length)):fallback;
}
static __m128 Project(__m128 delta,__m128 normal)
{
    return _mm_sub_ps(delta,_mm_mul_ps(normal,UnkV_Dot3(delta,normal)));
}
// Result passed to DoMoveProbe (vtable +0xe8). Only fields read by
// DoMove are named. The base declaration does not describe this ABI.
using MoveHit = Unk_ProbeResult;
static_assert(sizeof(MoveHit)==0x50,"probe result");
static float Probe(Collision* c, Vec& pos, Vec& delta, MoveHit& hit,
                   Unk_ProbeFilter28& filter, Vec& corrected, int pass)
{
    using Fn = float(*)(Collision*,Vec&,Vec&,MoveHit&,Unk_ProbeFilter28&,Vec&,int);
    return (*reinterpret_cast<Fn**>(c))[0xe8/8](c,pos,delta,hit,filter,corrected,pass);
}
}

#include "unk/memory.h"
void sub_092a2f0(Unk_CastJob*,uint32_t,const Unk_Vec4*,const Unk_Vec4*,float,const Unk_ProbeFilter28*,uint32_t,int32_t);
namespace {
struct MovementLock {
    int64_t* word;
    explicit MovementLock(Collision* c) : word(reinterpret_cast<int64_t*>(&c->m_440)) { Unk_SpinLockAcquire(word); }
    ~MovementLock() { Unk_SpinLockRelease(word); }
};
static Unk_ProcessHandle Handle(void* rec, uint32_t id)
{
    return {static_cast<Unk_ProcessHandleRec*>(rec),id,0};
}
static void QuerySurface(Collision* c,Unk_ProcessHandle h,bool checkAccess)
{
    c->m_168 = true;
    if (!h.m_pRec || !h.m_id) return;
    auto p = h.m_pRec->m_pProcess;
    if (!p || p->field_8c!=h.m_id) return;
    if (checkAccess) {
        p = Unk_OwnerUnchecked(h);
        h = Handle(p->m_pHandle,p->field_8c);
    }
    Unk_BoxedValue answer = {}, args[4] = {};
    sub_0a71ca0(&answer,nullptr,0,0x3bef83d8,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
    if (answer.m_type) c->m_168 = uint8_t(answer.m_value);
}
}

#include "unk/ndlib-util.h"
extern float g_15206f4;

extern bool g_1647390;
void sub_092a240(Unk_CastJob*,const Unk_Vec4*,const Unk_Vec4*,float,const Unk_ProbeFilter28*,uint32_t,int32_t);
Unk_Binding sub_07e5570(NdGameObject*);
namespace {
static void TraceParent(NdLocatableObject* owner)
{
    if (!g_1647390) return;
    auto p = owner->m_boundFrame.m_loc.m_pos.m;
    sub_0c84610(2);
    sub_0c84640("Parent Space = %f %f %f\\n",Unk_X(p),Unk_Y(p),Unk_Z(p));
}
static void SetFormerBody(Collision* c,RigidBody* body,const char* func,int line)
{
    sub_0a6dec0(&c->m_110,body);
    c->m_154 = c->m_150;
    c->m_158 = c->m_15c;
    RECON_ASSERT(IsFiniteF(c->m_154),"IsFinite(m_blendFromFormerAttachedObject)",ND_PLAYER_COLLISION_FILE,func,line);
    RECON_ASSERT(IsFiniteF(c->m_158),"IsFinite(m_blendFromFormerAttachedObjectSpeed)",ND_PLAYER_COLLISION_FILE,func,line+1);
}
}

// @func 0x0007f5c80
void MoveAtCurrentVelocity(Unk_NdPlayerCollision* self)
{
    self->m_162 = false;
    RECON_ASSERT(IsFiniteV(Unk_Length(self->m_velocity.m)),"IsFinite(Length(m_velocity))",
                 ND_PLAYER_COLLISION_FILE,"MoveAtCurrentVelocity",0x9f);
    auto delta = _mm_mul_ps(self->m_velocity.m,_mm_set1_ps(GetProcessDeltaTime()));
    self->sub_07f5e70(Vec(delta),Vec(_mm_setr_ps(0,0,0,1)));
}

// @func 0x0007f5fb0
void SwimMoveAtCurrentVelocity(Unk_NdPlayerCollision* self)
{
    self->m_162 = false;
    RECON_ASSERT(IsFiniteV(Unk_Length(self->m_velocity.m)),"IsFinite(Length(m_velocity))",
                 ND_PLAYER_COLLISION_FILE,"SwimMoveAtCurrentVelocity",0xa8);
    RECON_ASSERT(UnkV_Dot3(self->m_velocity.m,self->m_velocity.m)[0]<1.e14f,
                 "LengthSqr(m_velocity) < Sqr(1e7f)",ND_PLAYER_COLLISION_FILE,"SwimMoveAtCurrentVelocity",0xa9);
    auto start = self->sub_07f5b40();
    Vec delta = _mm_mul_ps(self->m_velocity.m,_mm_set1_ps(GetProcessDeltaTime()));
    Unk_ProbeFilter28 filter = {0x1000fa};
    self->vf_30(&filter,start);
    auto move = sub_07f6360(self,start,delta,filter,true,false);
    Vec pos = _mm_add_ps(start.m,move.m);
    self->sub_07f5580(pos,self->sub_07f5a90());
}

// @func 0x0007f6360
Unk_Vec4 sub_07f6360(Unk_NdPlayerCollision* c, const Unk_Vec4& start, const Unk_Vec4& delta, Unk_ProbeFilter28& filter, bool preserveLength, bool keepFilter)
{
    // DoMove. Probe once at rest to resolve overlap, then slide along
    // successive contact planes, suppressing motion back along the input.
    c->m_438 = 0;
    c->m_h1b0 = {};
    c->m_h130 = {};
    c->m_h190 = {};
    Vec remaining = delta;
    auto offset = _mm_setr_ps(0,c->vf_78(0),0,0);
    auto right = UnkQ_Rotate(c->sub_07f5a90().m,_mm_setr_ps(1,0,0,0));
    offset = _mm_add_ps(offset,_mm_mul_ps(right,_mm_set1_ps(c->vf_80())));
    auto forward = UnkQ_Rotate(c->sub_07f5a90().m,_mm_setr_ps(0,0,1,0));
    offset = _mm_add_ps(offset,_mm_mul_ps(forward,_mm_set1_ps(c->vf_88())));
    Vec pos = _mm_add_ps(start.m,offset);
    MoveHit hit = {};
    hit.m_t = -1;
    Vec zero = _mm_setzero_ps(), corrected;
    if (Probe(c,pos,zero,hit,filter,corrected,-1)>=0) {
        pos = corrected;
        if (Unk_Length(delta.m)[0]==0) return _mm_sub_ps(_mm_sub_ps(pos.m,start.m),offset);
    }
    Unk_ProbeFilter28 local = filter;
    auto axis = _mm_setr_ps(1,0,0,0);
    auto direction = UnitOr(delta.m,axis);
    if (!keepFilter) c->vf_f0(&local);
    for (int pass=0; pass<5; ++pass) {
        float fraction = Probe(c,pos,remaining,hit,local,corrected,pass);
        // rcx and r8 also carry pos and delta here. The declared vf_d8
        // and its player override consume only the process handle.
        auto target = Handle(hit.m_hRec,hit.m_hPid);
        if (!c->vf_d8(target)) { remaining = delta; fraction = -1; }
        if (fraction<0)
            return _mm_sub_ps(_mm_sub_ps(_mm_add_ps(pos.m,remaining.m),offset),start.m);
        if (hit.m_surface&0x200000) QuerySurface(c,target,true);
        c->m_162 = true;
        c->m_h190 = target;
        auto n = hit.m_normal.m;
        _mm_storeu_ps(reinterpret_cast<float*>(c->pad_50),n);
        pos.m = _mm_add_ps(pos.m,_mm_mul_ps(remaining.m,_mm_set1_ps(fraction)));
        auto rest = _mm_mul_ps(remaining.m,_mm_set1_ps(1-fraction));
        float limit = c->vf_b8();
        bool special = (hit.m_surface&0x400000)!=0;
        bool forceGround = (hit.m_surface&0x1000)!=0;
        if (forceGround || (!special && fabsf(n[1])>limit)) {
            c->m_groundPos = hit.m_point;
            c->m_groundNormal = hit.m_normal;
            RECON_ASSERT(IsFinite3(hit.m_normal.m),"IsFinite(m_groundNormal)",ND_PLAYER_COLLISION_FILE,"DoMove",0x519);
        }
        if (special && n[1]>limit) c->m_h1b0 = c->m_h190;
        bool wall = fabsf(n[1])<limit;
        if (wall && UnkV_Dot3(_mm_sub_ps(_mm_setzero_ps(),n),rest)[0]>=0 && n[1]>0)
            wall = c->vf_d0()*c->vf_b8()>n[1];
        auto slide = Project(rest,n);
        if (!forceGround && (special || wall) && (rest[1]>0 || preserveLength)) {
            if (slide[1]>0) {
                if (n[1]>0) {
                    auto flat = _mm_blend_ps(n,_mm_setzero_ps(),2);
                    n = _mm_mul_ps(flat,UnkV_RsqrtNR(UnkV_Dot3(flat,flat)));
                }
                slide = Project(rest,n);
            }
        } else if (preserveLength) {
            auto side = _mm_setr_ps(slide[2],0,-slide[0],0);
            slide = _mm_mul_ps(Unk_Length(rest),UnitOr(slide,UnitOr(side,axis)));
        }
        if (c->vf_78(0)>Unk_Length(_mm_sub_ps(corrected.m,pos.m))[0]) pos = corrected;
        if (UnkV_Dot3(direction,slide)[0]<0) slide = Project(slide,direction);
        remaining = slide;
        if (Unk_Length(slide)[0]<.0001f) break;
    }
    return _mm_sub_ps(_mm_sub_ps(pos.m,start.m),offset);
}

// @func 0x0007f7130
void sub_07f7130(Unk_NdPlayerCollision* c)
{
    MovementLock guard(c);
    c->m_162 = false;
    if (_mm_movemask_ps(_mm_cmpeq_ps(c->m_velocity.m,_mm_setzero_ps()))!=15) {
        Vec delta = _mm_mul_ps(c->m_velocity.m,_mm_set1_ps(GetProcessDeltaTime()));
        sub_07f75e0(c,delta,Vec(_mm_setr_ps(0,0,0,1)));
    }
    bool standing = sub_07f7850(c,c->sub_07f5b40());
    sub_07f79d0(c,c->sub_07f5b40(),standing);
}

// @func 0x0007f75e0
void sub_07f75e0(Unk_NdPlayerCollision* self, const Unk_Vec4& delta, const Unk_Vec4& rot)
{
    self->m_162 = false;
    Vec pos = _mm_add_ps(self->sub_07f5b40().m,delta.m);
    Vec rotation = UnkQ_Mul(self->sub_07f5a90().m,rot.m);
    self->sub_07f5580(pos,rotation);
}

// @func 0x0007f7850
bool sub_07f7850(Unk_NdPlayerCollision* c, const Unk_Vec4& pos)
{
    c->m_169 = false;
    if (c->m_43c) {
        sub_07f9a70(c,pos);
        return true;
    }
    sub_07f9d80(c,pos);
    return false;
}

// @func 0x0007f79d0
void sub_07f79d0(Unk_NdPlayerCollision* c, const Unk_Vec4& pos, bool standing)
{
    auto owner = Owner(c);
    c->m_h1a0 = {};
    c->m_169 = false;
    c->m_43c = standing ? StandingGroundCheckGather(c) : FallingGroundCheckGather(c);
    if (!sub_0a7f180(owner,0x9aa003f4) && !c->m_43c && standing && c->vf_50() && !(c->m_170&0x400000)) {
        Vec delta = _mm_mul_ps(c->vf_a8().m,_mm_set1_ps(-.25f*owner->vf_1a0()));
        auto savedNormal = _mm_loadu_ps(reinterpret_cast<float*>(c->pad_50));
        auto savedHit = c->m_h190;
        auto savedTime = c->m_17c;
        float savedValue = c->m_178;
        bool savedContact = c->m_162;
        Unk_ProbeFilter28 filter = {0x1000fa};
        c->vf_30(&filter,pos);
        auto move = sub_07f6360(c,pos,delta,filter,false,true);
        _mm_storeu_ps(reinterpret_cast<float*>(c->pad_50),savedNormal);
        c->m_h190 = savedHit;
        c->m_17c = savedTime;
        c->m_178 = savedValue;
        c->m_162 = savedContact;
        float limit = c->vf_c8();
        if (Unk_Length(move.m)[0]<limit*Owner(c)->vf_1a0()) c->m_43c = true;
    }
    if (!c->m_167) c->m_43c = true;
    if (g_1524a70.field_18->field_90.m_deltaTime!=0) c->m_167 = true;
}

// @func 0x0007f7d70
void sub_07f7d70(Unk_NdPlayerCollision* c)
{
    MovementLock guard(c);
    c->m_162 = false;
    {
        Vec delta = _mm_mul_ps(c->m_velocity.m,_mm_set1_ps(GetProcessDeltaTime()));
        sub_07f75e0(c,delta,Vec(_mm_setr_ps(0,0,0,1)));
    }
    bool standing = sub_07f7850(c,c->sub_07f5b40());
    sub_07f79d0(c,c->sub_07f5b40(),standing);
}

// @func 0x0007f8270
void Unk_NdPlayerCollision::sub_07f8270(const Unk_Vec4& delta, const Unk_Vec4& rot)
{
    m_162 = false;
    sub_07f57c0(sub_07f9220(this,delta,true,false));
    sub_07f5900(Vec(UnkQ_Mul(sub_07f5a90().m,rot.m)));
}

// @func 0x0007f8630
void Unk_NdPlayerCollision::sub_07f8630(const Unk_Vec4& delta, const Unk_Vec4& rot)
{
    m_162 = false;
    sub_07f57c0(sub_07f9220(this,delta,false,false));
    sub_07f5900(Vec(UnkQ_Mul(sub_07f5a90().m,rot.m)));
}

// @func 0x0007f89f0
void Unk_NdPlayerCollision::sub_07f89f0(const Unk_Vec4& delta, const Unk_Vec4& rot)
{
    m_162 = false;
    sub_07f57c0(sub_07f9220(this,delta,true,true));
    sub_07f5900(Vec(UnkQ_Mul(sub_07f5a90().m,rot.m)));
}

// @func 0x0007f8d60
Unk_Vec4 Unk_NdPlayerCollision::sub_07f8d60(const Unk_Vec4& delta)
{
    MovementLock guard(this);
    auto binding = Owner(this)->sub_07cdf80();
    auto extra = _mm_setzero_ps();
    if (!binding.IsValid()) extra = _mm_blend_ps(sub_07faff0().m_pos.m,_mm_setr_ps(0,0,0,1),8);
    auto start = sub_07f5b40();
    Vec from = _mm_add_ps(start.m,extra);
    bool standing = sub_07f7850(this,from);
    Unk_ProbeFilter28 filter = {0x1000fa};
    vf_30(&filter,start);
    auto movement = sub_07f6360(this,from,delta,filter,false,false);
    sub_07f79d0(this,from,standing);
    return _mm_add_ps(start.m,_mm_add_ps(extra,movement.m));
}

// @func 0x0007f9220
Unk_Vec4 sub_07f9220(Unk_NdPlayerCollision* c, const Unk_Vec4& delta, bool finish, bool special)
{
    MovementLock guard(c);
    auto start = c->sub_07f5b40();
    c->vf_58();
    bool standing = sub_07f7850(c,c->sub_07f5b40());
    Unk_ProbeFilter28 filter = {0x1000fa};
    c->vf_30(&filter,start);
    auto move = sub_07f6360(c,start,delta,filter,true,false);
    Vec pos = _mm_add_ps(start.m,move.m);
    auto correction = sub_07fc360(c,pos,move,filter,special);
    move.m = _mm_add_ps(move.m,correction.delta.m);
    sub_07f79d0(c,c->sub_07f5b40(),standing);
    if (finish) c->vf_60();
    return _mm_add_ps(start.m,move.m);
}

// @func 0x0007f9a70
void sub_07f9a70(Unk_NdPlayerCollision* c, const Unk_Vec4& pos)
{
    Unk_CastProbe90 probes[3] = {};
    auto up = c->vf_a8();
    float scale = Owner(c)->vf_1a0();
    float radius = scale*.15f;
    float slope = c->vf_b8();
    float height = c->vf_78(0);
    float extra = height/slope-height;
    for (auto& probe : probes) {
        float offset = scale*.2f+radius;
        probe.m_start = _mm_add_ps(pos.m,_mm_mul_ps(up.m,_mm_set1_ps(offset)));
        probe.m_dir = _mm_mul_ps(up.m,_mm_set1_ps(-(extra+offset-radius)));
        probe.m_radius = radius;
        probe.field_30 = -1;
        radius *= .5f;
    }
    c->pad_165[0] = 0;
    Unk_ProbeFilter28 filter = {0x10001a};
    sub_0929d40("",0,"");
    sub_092a4f0(reinterpret_cast<Unk_CastJob*>(c->m_job290),probes,3,&filter,0x800,7);
}

// @func 0x0007f9d80
void sub_07f9d80(Unk_NdPlayerCollision* c, const Unk_Vec4& pos)
{
    float scale = Owner(c)->vf_1a0();
    auto up = c->vf_a8();
    Vec begin = _mm_add_ps(pos.m,_mm_mul_ps(_mm_mul_ps(up.m,_mm_set1_ps(.4f)),_mm_set1_ps(scale)));
    Vec dir = _mm_mul_ps(_mm_mul_ps(up.m,_mm_set1_ps(-.4f)),_mm_set1_ps(scale));
    sub_0929d40("",0,"");
    Unk_ProbeFilter28 filter = {0x10001a};
    sub_092a2f0(reinterpret_cast<Unk_CastJob*>(c->m_job360),16,&begin,&dir,scale*.15f,&filter,0x800,7);
}

// @func 0x0007f9f00
bool StandingGroundCheckGather(Unk_NdPlayerCollision* c)
{
    auto job = reinterpret_cast<Unk_CastJob*>(c->m_job290);
    c->pad_165[0] = 0;
    RECON_ASSERT(sub_0937210(job) && (c->m_job290[0x46]&0x20),"m_standingGroundSphereCastJob.IsKicked()",
                 ND_PLAYER_COLLISION_FILE,"StandingGroundCheckGather",0x3e9);
    sub_0927f80(job);
    if (!sub_0937810(job,0,0)) return false;
    auto point = sub_0937e10(job,0,0);
    auto normal = Collision::sub_07fcd00(job,0,0);
    auto up = c->vf_a8();
    bool grounded = false, regular = false;
    for (int i=0; i<3; ++i) {
        if (!sub_0937810(job,i,0)) continue;
        auto surface = sub_0937ba0(job,i,0);
        auto target = [&]() {
            auto hit = sub_0937b40(job,i,0);
            return Handle(hit.m_rec,hit.m_pid);
        };
        if (surface&0x1000) {
            c->pad_165[0] = 1;
            c->m_h1a0 = target();
            grounded = true;
        }
        if (surface&0x200000) QuerySurface(c,target(),false);
        c->m_170 = surface;
        auto p = sub_0937e10(job,i,0);
        auto n = Collision::sub_07fcd00(job,i,0);
        RECON_ASSERT(IsFinite3(n.m),"IsFinite(currentNormal)",ND_PLAYER_COLLISION_FILE,"StandingGroundCheckGather",0x413);
        float dot = UnkV_Dot3(up.m,n.m)[0];
        if (!(surface&0x400000)) {
            regular = true;
            if (dot>.707f) {
                c->m_h1a0 = target();
                grounded = true;
            }
        }
        if (dot>UnkV_Dot3(up.m,normal.m)[0]) { normal = n; point = p; }
    }
    if (regular && !grounded) c->m_169 = true;
    c->m_groundPos = point;
    c->m_groundNormal = normal;
    RECON_ASSERT(IsFinite3(point.m),"IsFinite(m_groundPos)",ND_PLAYER_COLLISION_FILE,"StandingGroundCheckGather",0x42d);
    RECON_ASSERT(IsFinite3(normal.m),"IsFinite(m_groundNormal)",ND_PLAYER_COLLISION_FILE,"StandingGroundCheckGather",0x42e);
    sub_0937230(job);
    return grounded;
}

// @func 0x0007fa630
bool FallingGroundCheckGather(Unk_NdPlayerCollision* c)
{
    Owner(c)->vf_1a0();
    auto up = c->vf_a8();
    auto job = reinterpret_cast<Unk_CastJob*>(c->m_job360);
    RECON_ASSERT(sub_0937210(job) && (c->m_job360[0x46]&0x20),"m_fallingGroundSphereCastJob.IsKicked()",
                 ND_PLAYER_COLLISION_FILE,"FallingGroundCheckGather",0x450);
    Unk_951Hit hit = {};
    hit.fraction = -1;
    if (sub_092a3a0(job,&hit)<0) {
        c->m_170 = 0;
        return false;
    }
    c->m_170 = hit.surface;
    auto handle = Handle(hit.record,hit.pid);
    if (hit.surface&0x200000) QuerySurface(c,handle,true);
    if (hit.surface&0x1000) {
        auto p = Unk_ProcessFromHandle(handle.m_pRec,handle.m_id);
        c->m_h1a0 = p ? Handle(p->m_pHandle,p->field_8c):Unk_ProcessHandle{};
        c->pad_165[0] = 1;
        return true;
    }
    c->pad_165[0] = 0;
    if (UnkV_Dot3(hit.normal.m,up.m)[0]<=.707f || (hit.surface&0x400000)) return false;
    c->m_h1a0 = handle;
    c->m_groundPos = hit.point;
    c->m_groundNormal = hit.normal;
    return true;
}

// @func 0x0007faa10
Locator sub_07faa10(Unk_NdPlayerCollision* c, const Locator& loc, float blend)
{
    // Vtable +0xf8. The base header's unresolved void vf_f8() omits
    // the hidden Locator return pointer, input locator and xmm0 weight.
    float t = blend/.75f;
    t = t<0 ? 0:t>1 ? 1:t;
    auto velocity = c->m_b0.m;
    if (c->m_160)
        velocity = _mm_mul_ps(velocity,_mm_set1_ps(expf(-.69314718f*GetProcessDeltaTime()/g_15206f4)));
    float dt = GetProcessDeltaTime();
    auto body = c->m_110.ToBody();
    Vec identity = _mm_setr_ps(0,0,0,1);
    Vec rotation = identity;
    __m128 translation;
    if (body) {
        auto& old = body->m_locPrev;
        auto& now = body->m_loc;
        auto local = UnkQ_InvRotate(old.m_rot.m,_mm_sub_ps(loc.m_pos.m,old.m_pos.m));
        auto world = _mm_add_ps(UnkQ_Rotate(now.m_rot.m,local),now.m_pos.m);
        translation = _mm_sub_ps(world,loc.m_pos.m);
        auto q = UnkQ_Mul(UnkQ_Conj(old.m_rot.m),now.m_rot.m);
        rotation = _mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q)));
    } else translation = _mm_mul_ps(velocity,_mm_set1_ps(dt));
    auto base = _mm_mul_ps(velocity,_mm_set1_ps(GetProcessDeltaTime()));
    auto pos = _mm_add_ps(base,_mm_mul_ps(_mm_set1_ps(t),_mm_sub_ps(translation,base)));
    auto rot = sub_0cd19b0(identity,rotation,Vec(_mm_set1_ps(t)));
    return sub_07fae60(c,Locator(_mm_blend_ps(pos,_mm_setzero_ps(),8),rot.m));
}

// @func 0x0007fae60
Locator sub_07fae60(Unk_NdPlayerCollision* c, const Locator& movement)
{
    float y = movement.m_pos.m[1];
    if (y<0) {
        float yVel = c->m_b0.m[1]-GetProcessDeltaTime()*10;
        float allowed = yVel*GetProcessDeltaTime();
        float factor = (y<allowed ? allowed:y)*UnkV_RecipNR(_mm_set1_ps(y))[0];
        c->m_150 = factor<0 ? 0 : factor>1 ? 1:factor;
    } else c->m_150 = 1;
    Vec weight = _mm_set1_ps(c->m_150);
    auto pos = _mm_blend_ps(_mm_mul_ps(movement.m_pos.m,weight.m),_mm_setzero_ps(),8);
    auto rot = sub_0cd19b0(Vec(_mm_setr_ps(0,0,0,1)),movement.m_rot,weight);
    return Locator(pos,rot.m);
}

// @func 0x0007faff0
Locator Unk_NdPlayerCollision::sub_07faff0() const
{
    // The existing const declaration hides a write to +0x150 by the
    // downward-motion clamp. Preserve the observed side effect.
    auto c = const_cast<Collision*>(this);
    auto& frame = Owner(c)->m_boundFrame;
    if (frame.IsValid()) return sub_07fae60(c,frame.sub_0a7c430());
    float t = sub_07fb2e0();
    auto loc = frame.GetLocatorWs();
    using Motion = Locator(*)(Collision*,const Locator&,float);
    return (*reinterpret_cast<Motion**>(c))[0xf8/8](c,loc,t);
}

// @func 0x0007fb580
void Unk_NdPlayerCollision::vf_40()
{
    if (m_16a) return;
    auto owner = Owner(this);
    float distance = vf_18() ? 1.5f:.6f;
    if (!sub_0a7f280(owner) && owner->vf_b0().m_value<60) distance = 10;
    TraceParent(owner);
    auto ignore = Unk_ProcessFromHandle(m_h140.m_pRec,m_h140.m_id);
    Unk_ProbeFilter28 filter = {0x10001a};
    if (ignore) {
        filter.field_10 = ignore->m_pHandle;
        filter.field_18 = ignore->field_8c;
    }
    Vec start = _mm_add_ps(sub_07f5b40().m,_mm_setr_ps(0,.5f,0,.5f));
    Vec dir = _mm_setr_ps(0,-.25f-distance,0,0);
    sub_0929d40("",0,"");
    sub_092a240(reinterpret_cast<Unk_CastJob*>(m_job1c0),&start,&dir,.5f,&filter,0x800,7);
}

// @func 0x0007fb910
void Unk_NdPlayerCollision::vf_48()
{
    // GatherUpdateOnExternal
    if (m_16a) { m_16a = false; return; }
    auto job = reinterpret_cast<Unk_CastJob*>(m_job1c0);
    if (!sub_0937210(job) || !(m_job1c0[0x46]&0x20)) vf_40();
    auto owner = Owner(this);
    vf_18();
    if (!sub_0a7f280(owner)) owner->vf_b0();
    TraceParent(owner);
    Unk_951Hit hit = {};
    hit.fraction = -1;
    RECON_ASSERT(sub_0937210(job) && (m_job1c0[0x46]&0x20),"m_onExternalSphereCastJob.IsKicked()",
                 ND_PLAYER_COLLISION_FILE,"GatherUpdateOnExternal",0x262);
    float t = sub_092a3a0(job,&hit);
    auto h = Handle(hit.record,hit.pid);
    if (Unk_ProcessFromHandle(h.m_pRec,h.m_id)!=sub_07fbf60()) m_161 = false;
    if (hit.surface&0x200000) return;
    auto obj = static_cast<NdGameObject*>(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
    if (obj && !uint8_t(obj->vf_588())) {
        vf_20(owner);
        return;
    }
    // +0x38 holds the raw body pointer here, not a handle table slot.
    auto body = hit.body.m_pBody;
    if (!body && m_43c) {
        vf_20(owner);
    } else if (body && owner->sub_07cdf80().m_handle.ToBody()!=body) {
        Unk_Binding binding(body);
        owner->vf_1b0(reinterpret_cast<U64>(&binding));
    }
    if (t<0) return;
    SetFormerBody(this,body,"GatherUpdateOnExternal",0x29b);
    if (obj) {
        auto notify = [&](uint32_t event) {
            Unk_BoxedValue answer = {}, args[4] = {};
            sub_0a71ca0(&answer,nullptr,0,event,obj->m_pHandle,obj->field_8c,args,args+1,args+2,args+3);
        };
        notify(0x52c71c60);
        if (!m_161) {
            notify(0xf4b3dd96);
            m_161 = true;
        }
    }
}

// @func 0x0007fc010
void SetHangingOnObject(Unk_NdPlayerCollision* c, RigidBody* body)
{
    auto owner = Owner(c);
    Unk_Binding binding(body ? body:c->m_180.ToBody());
    owner->vf_1b0(reinterpret_cast<U64>(&binding));
    if (body) SetFormerBody(c,body,"SetHangingOnObject",0x2b7);
}

// @func 0x0007fc1e0
void FullyDettachFromHangingObject(Unk_NdPlayerCollision* c)
{
    auto owner = static_cast<NdGameObject*>(Owner(c));
    auto binding = sub_07e5570(owner);
    owner->vf_1b0(reinterpret_cast<U64>(&binding));
    SetFormerBody(c,nullptr,"FullyDettachFromHangingObject",0x2c3);
}

// @func 0x0007fc360
Unk_PlayerGroundMove sub_07fc360(Unk_NdPlayerCollision* c, const Unk_Vec4& pos, const Unk_Vec4& move, const Unk_ProbeFilter28& filter, bool special)
{
    auto owner = Owner(c);
    float scale = owner->vf_1a0();
    float slope = c->vf_b8();
    float radius = c->vf_78(0);
    float speed = c->vf_c0();
    float dt = GetProcessDeltaTime();
    float drop = scale*4.9f*(dt*dt)-dt*(speed<0 ? speed:0)+move.m[1];
    if (drop<0) drop = 0;
    float limit = scale*(radius/slope-radius);
    if (!special) {
        auto flat = _mm_blend_ps(move.m,_mm_setzero_ps(),10);
        limit = sqrtf(1-slope*slope)/slope*Unk_Length(flat)[0];
        if (limit<drop) limit = drop;
    }
    Vec down = _mm_setr_ps(0,-limit,0,0);
    auto& frame = owner->m_boundFrame;
    auto offset = _mm_setr_ps(0,radius,0,0);
    auto right = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(1,0,0,0));
    offset = _mm_add_ps(offset,_mm_mul_ps(right,_mm_set1_ps(c->vf_80())));
    auto forward = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    offset = _mm_add_ps(offset,_mm_mul_ps(forward,_mm_set1_ps(c->vf_88())));
    Vec start = _mm_add_ps(pos.m,offset);
    bool touched = false;
    for (int pass=0; pass<5; ++pass) {
        alignas(16) uint8_t storage[0xd0];
        auto job = reinterpret_cast<Unk_CastJob*>(storage);
        sub_0936f00(job);
        auto bytes = sub_0936f90(job,1,1,2);
        float t = -1;
        Vec point = start, normal = _mm_setzero_ps();
        uint64_t flags = 0;
        {
            ScopedTempAllocator temp("",0,"");
            sub_0936fc0(job,1,1,2,1,sub_0c810b0(bytes,16),bytes);
            sub_0937270(job,0,&start,&down,1.f);
            sub_09372b0(job,0,radius);
            sub_09375a0(job,0,&filter);
            sub_09370e0(job,"",0,"",0);
            sub_0927f80(job);
            if (sub_09377f0(job,0)) {
                normal = sub_0937ab0(job,0,0);
                t = sub_0937970(job,0,0).m[0];
                flags = sub_0937ba0(job,0,0);
                point = sub_0937e10(job,0,0);
                sub_0937b40(job,0,0);
            }
        }
        sub_0927c10(job);
        if (t<0) {
            float left = drop-(fabsf(limit)-Unk_Length(down.m)[0]);
            auto dir = UnitOr(down.m,_mm_setzero_ps());
            start.m = _mm_add_ps(start.m,_mm_mul_ps(dir,_mm_set1_ps(left>0 ? left:0)));
            break;
        }
        touched = true;
        start.m = _mm_add_ps(start.m,_mm_mul_ps(down.m,_mm_set1_ps(t)));
        down.m = _mm_mul_ps(down.m,_mm_set1_ps(1-t));
        if (down.m[1]>=0) break;
        if ((!(flags&0x400000) && normal.m[1]>slope) || (flags&0x1000)) {
            c->m_groundPos = point;
            c->m_groundNormal = normal;
            break;
        }
        float y = -Unk_Length(down.m)[0];
        down = Project(_mm_setr_ps(0,y,0,0),normal.m);
        if (down.m[1]<y) down.m[1] = y;
        if (Unk_Length(down.m)[0]<.0001f) break;
    }
    return {Vec(_mm_sub_ps(_mm_sub_ps(start.m,pos.m),offset)),touched};
}

// @func 0x0007fce40
Unk_Vec4 sub_07fce40(Unk_NdPlayerCollision* c, const Unk_Vec4* from, const Unk_Vec4* to, bool preserveLength, bool keepFilter, Process* ignore, bool callbacks)
{
    MovementLock guard(c);
    if (callbacks) c->vf_58();
    bool standing = sub_07f7850(c,*from);
    c->m_h120 = ignore ? Handle(ignore->m_pHandle,ignore->field_8c):Unk_ProcessHandle{};
    Vec delta = _mm_sub_ps(to->m,from->m);
    Unk_ProbeFilter28 filter = {0x1000fa};
    c->vf_30(&filter,*from);
    auto move = sub_07f6360(c,*from,delta,filter,preserveLength,keepFilter);
    Vec pos = _mm_add_ps(from->m,move.m);
    auto correction = sub_07fc360(c,pos,move,filter,false);
    move.m = _mm_add_ps(move.m,correction.delta.m);
    sub_07f79d0(c,*from,standing);
    c->m_h120 = {};
    if (callbacks) c->vf_60();
    return _mm_add_ps(from->m,move.m);
}

// @func 0x0007fd1a0
Unk_Vec4 sub_07fd1a0(Unk_NdPlayerCollision* c, const Unk_Vec4* from, const Unk_Vec4* to, bool keepFilter, Process* ignore)
{
    MovementLock guard(c);
    bool standing = sub_07f7850(c,*from);
    c->m_h120 = ignore ? Handle(ignore->m_pHandle,ignore->field_8c):Unk_ProcessHandle{};
    Vec delta = _mm_sub_ps(to->m,from->m);
    Unk_ProbeFilter28 filter = {0x1000fa};
    c->vf_30(&filter,*from);
    auto move = sub_07f6360(c,*from,delta,filter,false,keepFilter);
    c->m_h120 = {};
    sub_07f79d0(c,*from,standing);
    return _mm_add_ps(from->m,move.m);
}

// @func 0x0007fd5f0
void sub_07fd5f0(Unk_NdPlayerCollision* c)
{
    if (c->m_158==0) return;
    auto owner = Owner(c);
    if (owner->sub_07cdf20()) {
        auto& frame = owner->m_boundFrame;
        auto delta = _mm_blend_ps(frame.sub_0a7c430().m_pos.m,_mm_setr_ps(0,0,0,1),8);
        Vec pos = _mm_sub_ps(frame.GetLocatorWs().m_pos.m,delta);
        owner->sub_07cde20(pos);
        sub_0a6dec0(&c->m_110,owner->sub_07cdf20());
    }
    owner->vf_1a8(0);
}

// @func 0x0007fd780
void Unk_NdPlayerCollision::vf_98()
{
    if (GetProcessDeltaTime()>0) {
        auto owner = Owner(this);
        auto& frame = owner->m_boundFrame;
        Vec identity = _mm_setr_ps(0,0,0,1);
        auto velocity = [&](const Locator& movement) {
            auto delta = _mm_blend_ps(movement.m_pos.m,identity.m,8);
            return _mm_mul_ps(delta,UnkV_RecipNR(_mm_set1_ps(GetProcessDeltaTime())));
        };
        if (owner->sub_07cdf20()) {
            m_b0 = velocity(frame.sub_0a7c430());
            m_c0 = frame.sub_0a7c430().m_rot;
            m_d0 = identity;
        } else {
            m_154 = sub_07fb2e0();
            using Motion = Locator(*)(Collision*,const Locator&,float);
            Locator loc = m_10;
            auto move = (*reinterpret_cast<Motion**>(this))[0xf8/8](this,loc,m_154);
            m_b0 = velocity(move);
            m_c0 = move.m_rot;
            m_d0 = move.m_rot;
        }
        m_10 = frame.GetLocatorWs();
    }
    sub_0a6dec0(&m_180,nullptr);
}

// @func 0x0007fdcf0
int sub_07fdcf0(const Unk_NdPlayerCollision* c, char* out, int size)
{
    uint64_t surface = c->m_170;
    unsigned index = uint8_t(surface);
    const char* name = index<=0x48 ? g_1519620[index]:"invalid-data";
    char flags[256];
    sub_08eb290(&surface,flags,sizeof(flags));
    return snprintf(out,size-1,"%s (%s)",name,flags[0] ? flags:"");
}
