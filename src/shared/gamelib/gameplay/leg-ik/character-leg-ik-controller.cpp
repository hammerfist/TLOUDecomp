// shared/src/gamelib/gameplay/leg-ik/character-leg-ik-controller.cpp (TU 824, 0x7eef50..0x7f1197,
// 58 functions).  Initial reconstruction by o55-glp-1.  Path from the TU's
// source-path string (database evidence unique-cpp-path-string; the assert file string in 0x7ef8f0).
//
// The character leg IK controller, Unk_14e36d0 (unk/leg-ik.h; vtable vt_14e36d0, 42 slots,
// 0x1480 bytes).  It embeds one object of each ILegIk solver variant (+0x10 .. +0x1f0), the two
// leg chains (+0xdc0) and two arm chains (+0x1318) they solve, and the leg raycaster (+0xf10).
// m_pCurrent (+0xdb0) is the active solver; slots 10..15 and 19 switch it (m_mode +0x1314) and set
// the blend rate m_e54 (1 / time, 100 when the time is 0).
//
// The additional 15 functions below use private solver entry points via
// unk/player-ik-controller.h. The caller passes more arguments to some slots
// than the empty base implementations consume. Construction and destruction
// of the embedded byte-array solvers occur in the controller body, while the
// typed chain members follow normal C++ member lifetime ordering.
//
// Names with image evidence: Update (assert function string of 0x7ef8f0), m_pCharacter (assert
// expression).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"        // GetProcessDeltaTime
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"    // Locator, BoundFrame::GetLocatorWs
#include "unk/game-object.h"    // Character
#include "unk/gamelib-script.h" // sub_07dea90, sub_07e00e0, sub_09f75e0
#include "unk/anim-layer.h"     // sub_0a17d80, sub_0a180d0
#include "unk/leg-ik.h"         // Unk_14e36d0, ILegIk

// Inlined helpers of this file.  The clamps compile to vmaxss / vminss with the value first.
static inline float Max0(float x) { return x > 0.0f ? x : 0.0f; }
static inline float Min1(float x) { return x < 1.0f ? x : 1.0f; }
static inline float Limit01(float x) { return Min1(Max0(x)); }
// (1 - t) * a + t * b; the multiply by a == 1 folds away.
static inline float Lerp(float a, float b, float t) { return (1.0f - t) * a + t * b; }

// Rate for a blend time: 1 / time, or 100 when the time is 0.
static inline float RateFromTime(float time)
{
    return time == 0.0f ? 100.0f : 1.0f / time;
}

// Third column of the rotation matrix of quaternion q (its local z axis), in all lanes:
// (2(xz + wy), 2(yz - wx), 1 - 2(x^2 + y^2)).  The w lane is 2(yz - wx).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q);
    __m128 z = UnkV_Splat2(q);
    __m128 y = UnkV_Splat1(q);
    __m128 w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x007eef50
// Factory: allocates and constructs the controller (0x1480 bytes).
Unk_14e36d0* sub_07eef50()
{
    return new Unk_14e36d0;
}

// @func 0x007ef1a0
void Unk_14e36d0::sub_07ef1a0()
{
    m_1311 = false;
}

// @func 0x007ef1b0
float Unk_14e36d0::sub_07ef1b0()
{
    return m_e68;
}

// @func 0x007ef390
void Unk_14e36d0::sub_07ef390(bool flag)
{
    m_1310 = flag;
}

// @func 0x007ef510
// Reset of the per-frame state.  (0, 1, 0, 0) is the constant 0x1122120.
void Unk_14e36d0::sub_07ef510()
{
    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m_e68 = 1.0f;
    m_e70 = false;
    m_e71 = false;
    m_e5c = 0.0f;
    m_e88 = 0.0f;
    m_e84 = false;
    m_e9c = false;
    m_ea0 = up;
    m_eb0 = up;
    m_ec0 = _mm_setzero_ps();
    m_ed0 = false;
    m_ee0 = up;
    m_ef0 = up;
    m_f00 = _mm_setzero_ps();
    m_e74 = 0.0f;
    m_e78 = 0.0f;
    m_e58 = false;
    m_e5a = false;
    m_e59 = false;
    m_13c0[0].m_40 = 0.0f;
    m_13c0[0].m_4c = false;
    m_13c0[1].m_40 = 0.0f;
    m_13c0[1].m_4c = false;
}

// @func 0x007ef5e0
void Unk_14e36d0::sub_07ef5e0()
{
    m_legs[0].vf_70();
    m_legs[1].vf_70();
    sub_0a17d80(&m_arms[0]);
    sub_0a17d80(&m_arms[1]);
}

// @func 0x007ef630
void Unk_14e36d0::sub_07ef630()
{
    if (!m_e50 && m_pCurrent == NULL)
    {
        m_legs[0].vf_28();
        m_legs[1].vf_28();
        m_arms[0].vf_28();
        m_arms[1].vf_28();
        return;
    }
    sub_0a180d0(&m_arms[0], false);
    sub_0a180d0(&m_arms[1], false);
    sub_0a180d0(&m_legs[0], false);
    sub_0a180d0(&m_legs[1], false);
    void* p28 = (char*)sub_07dea90(m_pCharacter) + 0x28;
    Locator loc = m_pCharacter->m_boundFrame.GetLocatorWs();
    sub_09f75e0(p28, &loc);
}

// @func 0x007ef710
bool Unk_14e36d0::sub_07ef710() const
{
    return !m_e50 && m_pCurrent == NULL;
}

// @func 0x007ef730
bool Unk_14e36d0::sub_07ef730()
{
    return m_e58;
}

// @func 0x007ef740
void Unk_14e36d0::sub_07ef740(bool b)
{
    m_e58 = b;
}

// @func 0x007ef750
void Unk_14e36d0::sub_07ef750(bool b)
{
    m_e59 = b;
}

// @func 0x007ef760
void Unk_14e36d0::sub_07ef760(bool b)
{
    m_e5a = b;
}

// @func 0x007ef770
bool Unk_14e36d0::sub_07ef770() const
{
    return m_e59;
}

// @func 0x007ef780
bool Unk_14e36d0::sub_07ef780() const
{
    return m_e5a;
}

// @func 0x007ef790
// True when `a` lies behind `b` along the character's forward (local z) axis: both are measured
// from the character's world position.  The locator is fetched twice, as compiled.
bool Unk_14e36d0::sub_07ef790(const Unk_Vec4& a, const Unk_Vec4& b)
{
    Locator loc = m_pCharacter->m_boundFrame.GetLocatorWs();
    __m128 pos = loc.m_pos.m;
    loc = m_pCharacter->m_boundFrame.GetLocatorWs();
    __m128 fwd = QuatAxisZ(loc.m_rot.m);
    __m128 da = UnkV_Dot3(_mm_sub_ps(a.m, pos), fwd);
    __m128 db = UnkV_Dot3(_mm_sub_ps(b.m, pos), fwd);
    return UnkV_AllTrue(_mm_cmplt_ps(da, db));
}

// @func 0x007ef8b0
void Unk_14e36d0::sub_07ef8b0()
{
    if (m_pCurrent)
        m_pCurrent->vf_58();
}

// @func 0x007ef8d0
bool Unk_14e36d0::sub_07ef8d0()
{
    return m_e50 && m_pCurrent != NULL;
}

// @func 0x007eff20
void Unk_14e36d0::sub_07eff20(float time)
{
    m_e54 = RateFromTime(time);
}

// @func 0x007eff60
// Mode 0.
void Unk_14e36d0::sub_07eff60(float time)
{
    m_mode = 0;
    m_e54 = RateFromTime(time);
    m_e50 = false;
}

// @func 0x007effa0
int32_t Unk_14e36d0::sub_07effa0()
{
    return m_mode;
}

// @func 0x007effb0
Unk_LegRaycaster* Unk_14e36d0::sub_07effb0()
{
    return (Unk_LegRaycaster*)m_raycaster;
}

// @func 0x007effc0
const Unk_LegRaycaster* Unk_14e36d0::sub_07effc0() const
{
    return (const Unk_LegRaycaster*)m_raycaster;
}

// @func 0x007effd0
// Jump table 0x11222d4: modes 4 and 5 both go to slot 13; other values do nothing.
void Unk_14e36d0::sub_07effd0(int32_t mode, float time)
{
    switch (mode)
    {
    case 0: sub_07eff60(time); break;
    case 1: sub_07f0020(time); break;
    case 2: sub_07f0120(time); break;
    case 3: sub_07f0220(time); break;
    case 4:
    case 5: sub_07f0320(time); break;
    }
}

// @func 0x007f0100
void Unk_14e36d0::sub_07f0100()
{
    m_db8 = false;
}

// @func 0x007f0110
void Unk_14e36d0::sub_07f0110()
{
    m_db8 = true;
}

// @func 0x007f05e0
// Added by o55-glp-2: forwards to the TU 826 solver (its slot 15 override value).
void Unk_14e36d0::sub_07f05e0(float value)
{
    m_ik0e0.sub_07f1850(value);
}

// @func 0x007f05f0
// Added by o55-glp-2: the heights recorded by the TU 826 solver.
Unk_LegIkHeightsResult Unk_14e36d0::sub_07f05f0()
{
    return m_ik0e0.sub_07f18b0(m_pCharacter);
}

// @func 0x007f0620
float Unk_14e36d0::sub_07f0620()
{
    return m_e60;
}

// @func 0x007f0630
void Unk_14e36d0::sub_07f0630(float time)
{
    m_1464 = 1.0f;
    m_1468 = RateFromTime(time);
}

// @func 0x007f0670
void Unk_14e36d0::sub_07f0670(float target, float time)
{
    m_1464 = target;
    m_1468 = RateFromTime(time);
}

// @func 0x007f06b0
void Unk_14e36d0::sub_07f06b0()
{
}

// @func 0x007f06c0
void Unk_14e36d0::sub_07f06c0()
{
}

// @func 0x007f06d0
// 1 up to 0.1, then falls linearly to 0 at 0.2.
float sub_07f06d0(float x)
{
    if (x <= 0.1f)
        return 1.0f;
    float t = Limit01((x - 0.1f) / 0.1f);
    return Limit01(Lerp(1.0f, 0.0f, t));
}

// @func 0x007f0d50
// Moves m_1460 toward m_1464 by at most m_1468 per second.
void Unk_14e36d0::sub_07f0d50()
{
    float target = m_1464;
    float rate = m_1468;
    float step = Max0(GetProcessDeltaTime() * rate);
    float cur = m_1460;
    float diff = target - cur;
    float move;
    if (diff < 0.0f)
        move = diff > -step ? diff : -step;
    else
        move = diff < step ? diff : step;
    m_1460 = cur + move;
}

// @func 0x007f0dd0
// 1 up to a distance of 0.15 between a and b, falling linearly to 0 at 0.2.  `this` is unused.
float Unk_14e36d0::sub_07f0dd0(const Unk_Vec4& a, const Unk_Vec4& b) const
{
    __m128 d = _mm_sub_ps(b.m, a.m);
    __m128 dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3P(_mm_mul_ps(d, d)))); // Q14: swapped-pair add order
    float t = Limit01((_mm_cvtss_f32(dist) - 0.15f) / 0.05f);
    return Limit01(Lerp(1.0f, 0.0f, t));
}

// @func 0x007f0e70
void Unk_14e36d0::sub_07f0e70()
{
    m_13c0[1].m_4c = false;
    m_13c0[0].m_4c = false;
}

// @func 0x007f0e80
// Records whether the character has each of the two joints (inlined sub_07f0ef0).
void Unk_14e36d0::sub_07f0e80(StringId32 joint0, StringId32 joint1)
{
    sub_07f0ef0(0, sub_07e00e0(m_pCharacter, joint0));
    sub_07f0ef0(1, sub_07e00e0(m_pCharacter, joint1));
}

// @func 0x007f0ef0
void Unk_14e36d0::sub_07f0ef0(uint32_t index, int32_t joint)
{
    Unk_LegIkCtrlRec50& rec = m_13c0[index];
    if (joint >= 0 && rec.m_4c)
        return;
    if (joint >= 0)
        rec.m_4c = true;
    else
        rec.m_4c = false;
}

// @func 0x007f0f20
void Unk_14e36d0::sub_07f0f20(float time)
{
    m_1464 = 0.0f;
    m_1468 = RateFromTime(time);
}

// @func 0x007f1010
// The active solver's ground hit; without one, a result with m_hit false (m_pos not written).
Unk_IkGroundHit Unk_14e36d0::sub_07f1010()
{
    if (m_pCurrent)
        return m_pCurrent->vf_90();
    Unk_IkGroundHit r;
    r.m_hit = false;
    return r;
}

// @func 0x007f1050
// Without an active solver: the same as ILegIk::vf_98 (both hits cleared, [0] takes [1]'s position).
void Unk_14e36d0::sub_07f1050(Unk_IkGroundHit* pHits)
{
    if (m_pCurrent)
    {
        m_pCurrent->vf_98(pHits);
        return;
    }
    pHits[1].m_hit = false;
    pHits[0].m_pos = pHits[1].m_pos;
    pHits[0].m_hit = false;
}

// @func 0x007f1180
int32_t Unk_14e36d0::sub_07f1180()
{
    return m_146c;
}

// @func 0x007f1190
int32_t Unk_14e36d0::sub_07f1190()
{
    return m_1470;
}

// Reconstruction by player8.
#include "unk/player-ik-controller.h"

using namespace PlayerIkDetail;

// @func 0x0007eef80 sym=_ZN11Unk_14e36d0C2Ev
Unk_14e36d0::Unk_14e36d0()
{
    m_ik0e0.m_40 = 0;
    m_ik0e0.m_44 = false;
    m_ik0e0.m_45 = false;
    at<void**>(m_ik140,0) = vt_14e8ea0+2;
    at<void**>(m_ik170,0) = vt_14e9140+2;
    at<void**>(m_ik1c0,0) = vt_14e91f8+2;
    new(m_ik1f0) Unk_14e9008;
    m_e7c = m_e80 = m_e94 = m_rootVelocity = 0;
    m_ec0 = m_f00 = _mm_setzero_ps();
    sub_07bb040(reinterpret_cast<Unk_LegRaycaster*>(m_raycaster));
    for (auto& arm : m_13c0) {
        arm.m_00 = arm.m_20 = _mm_setzero_ps();
        arm.m_10 = arm.m_30 = _mm_setr_ps(0,0,0,1);
        arm.m_40 = 0;
        arm.m_44 = 0;
        arm.m_48 = 100;
        arm.m_4c = false;
    }
    m_pCurrent = nullptr;
    m_db8 = true;
    m_e50 = m_e59 = m_e5a = false;
    m_e60 = m_1460 = m_1464 = 0;
    m_1468 = 5;
    m_1311 = true;
    m_146c = 0;
    m_1470 = 0;
}

// @func 0x0007ef1c0
void Unk_14e36d0::sub_07ef1c0(Character* pCharacter, bool flag)
{
    m_legs[0].Init(pCharacter,0,true);
    m_legs[1].Init(pCharacter,1,true);
    m_arms[0].Init(pCharacter,0,false,false);
    m_arms[1].Init(pCharacter,1,false,false);
    m_ik010.InitLegIk(pCharacter,m_legs);
    m_ik0a0.InitLegIk(pCharacter,m_legs);
    m_ik0e0.InitLegIk(pCharacter,m_legs);
    sub_095f530(m_ik140,pCharacter,m_legs,m_arms);
    sub_0965f50(m_ik170,pCharacter,m_legs,m_arms);
    sub_0966620(m_ik1c0,pCharacter,m_legs,m_arms);
    solver(m_ik1f0)->InitLegIk(pCharacter,m_legs);
    auto* rays = reinterpret_cast<Unk_LegRaycaster*>(m_raycaster);
    setRayCharacter(rays,pCharacter);
    m_1310 = flag;
    sub_07bb1f0(rays);
    m_pCharacter = pCharacter;
    m_mode = 0;
    m_e6c = 0;
    sub_07ef350(this);
    sub_07ef510();
}

// @func 0x0007ef350
void sub_07ef350(Unk_14e36d0* self)
{
    if (!self->m_pCurrent) {
        self->m_pCurrent = solver(self->m_ik1f0);
        slot<void>(self->m_pCurrent,0x20,self->m_pCharacter);
        self->m_e50 = false;
    }
}

// @func 0x0007ef3a0
void Unk_14e36d0::sub_07ef3a0(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    fix(m_pCurrent,delta,lo,hi);
    fix(m_pCharacter,delta,lo,hi);
    for (auto& leg : m_legs) leg.vf_18(delta,lo,hi);
    for (auto& arm : m_arms) arm.vf_18(delta,lo,hi);
    m_ik010.Relocate(delta,lo,hi);
    m_ik0a0.Relocate(delta,lo,hi);
    m_ik0e0.Relocate(delta,lo,hi);
    sub_095f560(m_ik140,delta,lo,hi);
    sub_0965f80(m_ik170,delta,lo,hi);
    sub_0966650(m_ik1c0,delta,lo,hi);
    solver(m_ik1f0)->Relocate(delta,lo,hi);
}

// @func 0x0007ef8f0
void Unk_14e36d0::sub_07ef8f0(void* pArg)
{
    if (!g_15206d1) return;
    ++m_e6c;
    auto velocity = slot<Unk_Vec4>(m_pCharacter,0x660);
    bool active = slot<bool>(m_pCharacter,0x880) || slot<bool>(m_pCharacter,0x888);
    bool fade = active && magnitude(velocity.m)>.2f;
    m_e68 = approach(m_e68,fade ? 0.f : 1.f,Max0(GetProcessDeltaTime()*(fade ? 1.f : 5.f)));

    auto& frame = m_pCharacter->m_boundFrame;
    Locator loc = frame.GetLocatorWs();
    RECON_ASSERT(finiteVec(loc.m_pos.m,7) && finiteVec(loc.m_rot.m,15),
                 "IsFinite(m_pCharacter->GetBoundFrame())","c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/character-leg-ik-controller.cpp","Update",0xff);
    auto delta = static_cast<Unk_Vec4*>(pArg)->m;
    RECON_ASSERT(finiteVec(delta,7),"IsFinite(deltaTransform)","c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/character-leg-ik-controller.cpp","Update",0x100);
    float dy = delta[1];
    m_e78 += dy;
    m_e74 += dy;
    m_e88 += dy;
    m_e8c += dy;

    Unk_Vec4 left, right;
    if (!m_pCurrent || !slot<bool>(m_pCurrent,0x88,&left,&right)) {
        left = *sub_0a17480(&m_legs[0],m_legs[0].m_joints[3]);
        right = *sub_0a17480(&m_legs[1],m_legs[1].m_joints[3]);
    }
    m_e58 = sub_07ef790(left,right);
    auto foot = [&](const Unk_Vec4& pos) {
        auto* ref = frame.GetParentSpace();
        return UnkQ_InvRotate(ref->m_rot.m,_mm_sub_ps(pos.m,ref->m_pos.m));
    };
    Unk_Vec4 foot0 = foot(left);
    Unk_Vec4 foot1 = foot(right);
    auto* rays = reinterpret_cast<Unk_LegRaycaster*>(m_raycaster);
    sub_07bb580(rays);
    sub_07bb8b0(rays,m_1310 && g_15206d0);
    sub_07bb740(rays,&foot0,&foot1);
    if (m_e6c<=1) {
        sub_07bc360(rays,m_pCharacter,false);
        return;
    }

    if (m_pCurrent) {
        if (m_e50) {
            m_pCurrent->sub_095ffd0(m_e54);
        } else {
            m_pCurrent->sub_0960030(m_e54);
            if (scale(this)==0) {
                sub_07ef510();
                if (m_pCurrent) {
                    slot<void>(m_pCurrent,0x38,m_pCharacter);
                    m_pCurrent = nullptr;
                }
                m_e59 = true;
                m_e5a = true;
            }
        }
    }
    if (!IsRagdollPhysicalized(m_pCharacter) && m_pCurrent)
        m_pCurrent->vf_28(reinterpret_cast<U8*>(m_pCharacter),this,m_db8);
    else m_e60 = 0;
    m_146c = m_raycaster[0x200] ? at<I32>(rays,0x278) : 0;
    m_1470 = m_raycaster[0x280] ? at<I32>(rays,0x2f8) : 0;
    sub_07bc360(rays,m_pCharacter,false);
    if (m_pCurrent) sub_07f06c0();
}

// change() for the mode switches below: a solver is always current there, and the original
// calls it without the NULL test of change() [V 0x7f00a1].
static inline void changeSet(Unk_14e36d0* self, ILegIk* next) {
    float blend = scale(self);
    slot<void>(self->m_pCurrent,0x38,self->m_pCharacter);
    self->m_pCurrent = next;
    // Q14: vtable taken into a local first (0x7f0120 loads it before m_pCharacter).
    void** vt = *(void***)next;
    ((void(*)(void*,void*))vt[4])(next,self->m_pCharacter);
    self->m_pCurrent->sub_095ffc0(blend);
}

// @func 0x0007f0020
void Unk_14e36d0::sub_07f0020(float time)
{
    m_mode = 1;
    m_e54 = RateFromTime(time);
    sub_07ef350(this);
    ILegIk* next = &m_ik010;
    if (m_pCurrent != next) changeSet(this,next);
    m_e50 = true;
}

// @func 0x0007f0120
void Unk_14e36d0::sub_07f0120(float time)
{
    m_mode = 2;
    m_e54 = RateFromTime(time);
    sub_07ef350(this);
    sub_07f0110();
    ILegIk* next = g_1524a48[12] ? solver(m_ik1f0) : &m_ik0a0;
    if (m_pCurrent != next) changeSet(this,next);
    // Q14: two statements keep the original store order (+0xe59 first).
    m_e59 = true;
    m_e5a = true;
    m_e50 = true;
}

// @func 0x0007f0220
void Unk_14e36d0::sub_07f0220(float time)
{
    m_mode = 3;
    m_e54 = RateFromTime(time);
    sub_07ef350(this);
    sub_07f0110();
    ILegIk* next = &m_ik0e0;
    if (m_pCurrent != next) changeSet(this,next);
    // Q14: two statements keep the original store order (+0xe59 first).
    m_e59 = true;
    m_e5a = true;
    m_e50 = true;
}

// @func 0x0007f0320
void Unk_14e36d0::sub_07f0320(float time)
{
    m_mode = 4;
    m_e54 = RateFromTime(time);
    sub_07ef350(this);
    sub_07f0110();
    ILegIk* next = solver(m_ik140);
    if (m_pCurrent != next) changeSet(this,next);
    // Q14: two statements keep the original store order (+0xe59 first).
    m_e59 = true;
    m_e5a = true;
    m_e50 = true;
}

// @func 0x0007f0420
void Unk_14e36d0::sub_07f0420(float time)
{
    m_mode = 4;
    m_e54 = RateFromTime(time);
    sub_07ef350(this);
    sub_07f0110();
    // This variant compares against the scripted solver but selects the move solver.  The
    // switch is written out: the original takes the move solver's address only after the old
    // solver is stopped (0x7f04c8).
    if (m_pCurrent != solver(m_ik140)) {
        float blend = scale(this);
        slot<void>(m_pCurrent,0x38,m_pCharacter);
        m_pCurrent = solver(m_ik170);
        slot<void>(m_pCurrent,0x20,m_pCharacter);
        m_pCurrent->sub_095ffc0(blend);
    }
    // Q14: two statements keep the original store order (+0xe59 first).
    m_e59 = true;
    m_e5a = true;
    m_e50 = true;
}

// @func 0x0007f0520
void Unk_14e36d0::sub_07f0520(float time)
{
    m_mode = 4;
    m_e54 = RateFromTime(time);
    ILegIk* next = solver(m_ik1c0);
    if (m_pCurrent != next) change(this,next);
    m_e50 = true;
}

// @func 0x0007f0720
void Unk_14e36d0::sub_07f0720(void* pArg)
{
    sub_07f0d50();
    auto* joints = sub_09f88d0(sub_07dcc00(m_pCharacter));
    auto armJoint = [&](int index) {
        auto& arm = m_arms[index];
        return *reinterpret_cast<const Locator*>(sub_0a17480(&arm,arm.m_joints[3]));
    };
    for (int i=0; i<2; ++i) {
        auto& record = m_13c0[i];
        auto& leg = m_legs[i];
        Locator hand = armJoint(i);
        Locator anchor = *reinterpret_cast<const Locator*>(sub_0a17480(&leg,leg.m_joints[1]));
        auto offset = _mm_sub_ps(hand.m_pos.m,anchor.m_pos.m);
        record.m_00 = UnkQ_InvRotate(anchor.m_rot.m,offset);
        record.m_10 = UnkQ_Mul(UnkQ_Conj(anchor.m_rot.m),hand.m_rot.m);
        Locator other = armJoint(1-i);
        record.m_20 = UnkQ_InvRotate(other.m_rot.m,_mm_sub_ps(hand.m_pos.m,other.m_pos.m));
        record.m_30 = UnkQ_Mul(UnkQ_Conj(other.m_rot.m),hand.m_rot.m);

        int joint = at<int>(pArg,4);
        if (at<U8>(pArg,0)==i) {
            record.m_44 = 1;
        } else if (joint<0) {
            record.m_44 = 0;
        } else {
            auto* loc = sub_09f6a80(joints,joint);
            auto local = at<Unk_Vec4>(pArg,0x10).m;
            Unk_Vec4 target = _mm_add_ps(loc->m_pos.m,UnkQ_Rotate(loc->m_rot.m,local));
            float weight = sub_07f0dd0(hand.m_pos,target);
            record.m_44 = approach(record.m_44,weight,Max0(GetProcessDeltaTime()*10));
        }

        // Distance to the closest point on this leg segment.
        auto end = sub_0a17480(&leg,leg.m_joints[2])->m;
        auto segment = _mm_sub_ps(end,anchor.m_pos.m);
        float squared = _mm_cvtss_f32(UnkV_Dot3(segment,segment));
        if (squared>=FLT_EPSILON) {
            float t = Limit01(_mm_cvtss_f32(UnkV_Dot3(offset,segment))/squared);
            offset = _mm_sub_ps(offset,_mm_mul_ps(segment,_mm_set1_ps(t)));
        }
        record.m_48 = magnitude(offset);
    }
}

// @func 0x0007f0f60
void Unk_14e36d0::sub_07f0f60()
{
    if (IsRagdollPhysicalized(m_pCharacter) || !m_pCurrent) return;
    ScopedTempAllocator temp("",0,"");
    for (auto& leg : m_legs) leg.vf_70();
    slot<void>(m_pCurrent,0x30,m_pCharacter,this);
    for (auto& leg : m_legs) leg.vf_28();
}

// @func 0x0007f1080 sym=_ZN11Unk_14e36d0D2Ev
// @func 0x0007f1100 sym=_ZN11Unk_14e36d0D0Ev
Unk_14e36d0::~Unk_14e36d0()
{
    at<ICollCastJob>(m_raycaster,0x110).ICollCastJob::~ICollCastJob();
    at<ICollCastJob>(m_raycaster,0x40).ICollCastJob::~ICollCastJob();
    sub_0964c60(reinterpret_cast<Unk_14e9008*>(m_ik1f0));
}
