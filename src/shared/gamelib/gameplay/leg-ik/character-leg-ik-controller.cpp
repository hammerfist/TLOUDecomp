// shared/src/gamelib/gameplay/leg-ik/character-leg-ik-controller.cpp (TU 824, 0x7eef50..0x7f1197,
// 58 functions; partial, see "Not reconstructed").  Reconstruction by o55-glp-1.  Path from the TU's
// source-path string (database evidence unique-cpp-path-string; the assert file string in 0x7ef8f0).
//
// The character leg IK controller, Unk_14e36d0 (unk/leg-ik.h; vtable vt_14e36d0, 42 slots,
// 0x1480 bytes).  It embeds one object of each ILegIk solver variant (+0x10 .. +0x1f0), the two
// leg chains (+0xdc0) and two arm chains (+0x1318) they solve, and the leg raycaster (+0xf10).
// m_pCurrent (+0xdb0) is the active solver; slots 10..15 and 19 switch it (m_mode +0x1314) and set
// the blend rate m_e54 (1 / time, 100 when the time is 0).
//
// Not reconstructed (claims released; UNRESOLVED):
// * 0x7ef1c0 (slot 2), 0x7ef350, 0x7f0020, 0x7f0120, 0x7f0220, 0x7f0320, 0x7f0420, 0x7f0520
//   (slots 10..15), 0x7ef8f0 (slot 4, Update) and 0x7f0f60 (slot 8): they call ILegIk slot 4
//   (+0x20) with the character in rsi, and slots 6 / 7 (+0x30 / +0x38) with the character (and
//   the controller), but unk/leg-ik.h declares vf_20(), vf_30() and vf_38() without parameters
//   (vf_20 is defined that way in leg-ik.cpp, globe-hand-ik.cpp and scripted-move-leg-ik.cpp).
//   0x7ef1c0 also needs the solver classes (direct calls 0x95f530, 0x965f50, 0x966620).
// * 0x7eef80 (constructor), 0x7f1080 / 0x7f1100 (destructors), 0x7ef3a0 (slot 3, relocate): they
//   need the embedded solver and raycaster classes, which are file-local in their TUs or not
//   reconstructed (TUs 825, 826, 827, 983, 985).
// * (0x7f05e0, 0x7f05f0, slots 29 / 30, were added by o55-glp-2 with the TU 825-827 classes.)
// * 0x7f0720 (slot 34, 1578 bytes): joint-locator blending over both arm chains; left for later.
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
    __m128 dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d))));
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
