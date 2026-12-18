// TU 827 (path unknown), 0x7f19f0..0x7f34e5, 10 functions.  Reconstruction by o55-glp-2.
// No source-path or assert string; sits between TU 826 and gamelib/player/movesequencer.cpp
// (TU 828), and its vtable vt_14e3990 is the one the controller constructor stores at +0xa0
// (0x7eefbf); module gamelib (leg IK), the exact path stays unknown.
//
// Unk_14e3990 (unk/leg-ik.h), the ILegIk solver the solvers of TUs 825 / 826 and
// ScriptedMoveLegIk derive from.  Slot 5 (0x7f31f0) projects both ankles onto the plane under
// the character (TU 986's sub_0965490), lets 0x7f1ce0 place each foot on its raycast ground hit,
// and runs DoLegIk.  0x7f1ce0 filters the foot height with an implicit spring (controller
// +0xe70.., 0x7f1a00 / 0x7f1b70), raises the foot by the ankle height, and blends from the
// input toward the placed foot by weights from the character's parameters (Character slot
// +0x690).  0x7f2370 filters the ground normal (spring on controller +0xea0.. / +0xee0..) and
// stores the ankle target axis (m_20 / m_30) that DoLegIk (0x7f2df0) rotates each ankle to.
//
// Character slots +0x680, +0x690, +0x7d8 and +0x888 are declared in unk/game-object.h with
// placeholder signatures that do not fit their use here (a raycaster pointer, 0x18- and 0x20-byte
// sret results, a bool), so they are called through UNK_VSLOT with the signatures this code
// shows.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/process.h"        // GetProcessDeltaTime
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"    // Locator, BoundFrame::GetLocatorWs, UnkQ_Mul, UnkQ_Conj
#include "unk/game-object.h"    // Character (m_boundFrame +0xd0)
#include "unk/anim-layer.h"     // sub_0a17480, sub_0a178a0, sub_0a186c0, sub_0a197e0
#include "unk/ndphys.h"         // sub_0924c90
#include "unk/leg-ik.h"

// Virtual slot at byte offset `off` of obj's vtable (as in gesture-util.cpp).
#define UNK_VSLOT(T, obj, off) ((T)((*(void* const* const*)(obj))[(off) / 8]))

// Character slot +0x690 result (0x18 bytes, Character's own 0x7bf7d0 fills it from a static);
// only the first five floats are read here.  File-local: no other reconstructed TU reads it.
struct Unk_LegIkCharParams
{
    float m_00;     // cap of the foot lift
    float m_04;     // lift range start of the normal weight
    float m_08;     // lift range end of the normal weight
    float m_0c;     // lift range start of the foot weight
    float m_10;     // lift range end of the foot weight
    float m_14;
};
typedef Unk_LegIkCharParams (*Unk_CharParamsFn)(Character* pChar);   // +0x690
typedef Locator (*Unk_CharLocatorFn)(Character* pChar);               // +0x7d8
typedef Unk_LegRaycaster* (*Unk_CharRaycasterFn)(Character* pChar);  // +0x680
typedef bool (*Unk_CharBoolFn)(Character* pChar);                     // +0x888

// ---- inlined helpers (each sequence as in the image) ----------------------------------------

static inline float Max0(float x) { return x > 0.0f ? x : 0.0f; }
static inline float Min1(float x) { return x < 1.0f ? x : 1.0f; }
static inline float Limit01(float x) { return Min1(Max0(x)); }
// (1 - t) * a + t * b; the multiply by a == 1 folds away.
static inline float Lerp(float a, float b, float t) { return (1.0f - t) * a + t * b; }

// v with its y lane replaced by y (vmovsldup + vblendps 0xd).  The vector is read and written
// with unaligned accesses in the original.
static inline __m128 WithY(__m128 v, float y) { return _mm_blend_ps(_mm_set1_ps(y), v, 0xd); }
static inline void SetY(Unk_Vec4* p, float y)
{
    _mm_storeu_ps((float*)p, WithY(_mm_loadu_ps((const float*)p), y));
}

// Third column of the rotation matrix of q (its local z axis): (2(xz + wy), 2(yz - wx),
// 1 - 2(x^2 + y^2)); the w lane is 2(yz - wx).  Same sequence as character-leg-ik-controller.cpp.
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

// Shortest-arc rotation taking the unit direction `from` to `to` (same sequence as armik.cpp's
// ArmIk_ShortestArc): identity when they are (nearly) equal, (0, 1, 0, 0) when the cross product
// vanishes and they point apart.
static inline __m128 ShortestArc(__m128 from, __m128 to)
{
    __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            float h = dot * 0.5f;
            float cw2 = h + 0.5f;
            float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v),
                                                  _mm_castps_pd(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), 2));
            __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    return q;
}

// @func 0x007f19f0
void Unk_14e3990::vf_20()
{
    ILegIk::vf_20();
}

// @func 0x007f1a00
// Left foot height filter.  The first call only records the height.  Afterwards the filtered
// height m_e74 jumps to the new one when that is closer to y (on y's side), is kept within 0.3
// of both the new height and y, and follows the new height through an implicit spring
// (stiffness g_1520ab4, exp(-x) approximated by 1 / (1 + x + 0.48 x^2 + 0.235 x^3)).  The foot
// gets the filtered height.  Roles INFERRED.
void Unk_14e3990::sub_07f1a00(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4* pFoot, float y)
{
    if (!pCtrl->m_e70) {
        pCtrl->m_e70 = true;
        pCtrl->m_e74 = pFoot->m[1];
        pCtrl->m_e7c = 0.0f;
        return;
    }
    const float target = pFoot->m[1];
    float cur = pCtrl->m_e74;
    const float d = target - y;
    const float e = cur - y;
    if (d > 0.0f) {
        if (e > d) {
            cur = target;
            pCtrl->m_e74 = target;
        }
    } else if (d > e) {
        cur = target;
        pCtrl->m_e74 = target;
    }
    // Q14: finish the lower limit before computing either upper bound.
    const float lo0 = target - 0.3f;
    const float lo1 = y - 0.3f;
    const float lo = lo0 < lo1 ? lo0 : lo1;
    const float hi0 = target + 0.3f;
    const float hi1 = y + 0.3f;
    const float hi = hi0 > hi1 ? hi0 : hi1;
    cur = cur > lo ? cur : lo;
    pCtrl->m_e74 = cur < hi ? cur : hi;

    const float dt = GetProcessDeltaTime();
    const float k = g_1520ab4;
    const float x = dt * k;
    const float inv = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float vel = pCtrl->m_e7c;
    const float diff = pCtrl->m_e74 - target;
    const float t = dt * (vel + k * diff);
    pCtrl->m_e7c = inv * (vel - k * t);
    const float h = target + inv * (diff + t);
    pCtrl->m_e74 = h;
    SetY(pFoot, h);
}

// @func 0x007f1b70
// Right foot: 0x7f1a00 on m_e71 / m_e78 / m_e80 (no caller; inlined in 0x7f1ce0).
void Unk_14e3990::sub_07f1b70(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4* pFoot, float y)
{
    if (!pCtrl->m_e71) {
        pCtrl->m_e71 = true;
        pCtrl->m_e78 = pFoot->m[1];
        pCtrl->m_e80 = 0.0f;
        return;
    }
    const float target = pFoot->m[1];
    float cur = pCtrl->m_e78;
    const float d = target - y;
    const float e = cur - y;
    if (d > 0.0f) {
        if (e > d) {
            cur = target;
            pCtrl->m_e78 = target;
        }
    } else if (d > e) {
        cur = target;
        pCtrl->m_e78 = target;
    }
    // Q14: finish the lower limit before computing either upper bound.
    const float lo0 = target - 0.3f;
    const float lo1 = y - 0.3f;
    const float lo = lo0 < lo1 ? lo0 : lo1;
    const float hi0 = target + 0.3f;
    const float hi1 = y + 0.3f;
    const float hi = hi0 > hi1 ? hi0 : hi1;
    cur = cur > lo ? cur : lo;
    pCtrl->m_e78 = cur < hi ? cur : hi;

    const float dt = GetProcessDeltaTime();
    const float k = g_1520ab4;
    const float x = dt * k;
    const float inv = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float vel = pCtrl->m_e80;
    const float diff = pCtrl->m_e78 - target;
    const float t = dt * (vel + k * diff);
    pCtrl->m_e80 = inv * (vel - k * t);
    const float h = target + inv * (diff + t);
    pCtrl->m_e78 = h;
    SetY(pFoot, h);
}

// @func 0x007f1ce0
// Places foot `leg` (0 left, 1 right): ground normal from the raycaster's hit record (its frame's
// z axis, or straight up when its dot with up is 0.3 or less), ground height under
// the ankle on that plane plus the per-foot offset (and -0.035 while sub_07bc7e0 holds),
// filtered (0x7f1a00 / 0x7f1b70) and raised by the ankle height.  *pHitFlag receives the hit
// record's flag (+2); without it only the normal filter runs and the input is returned.  The
// result moves from `foot` toward the placed foot by vf_48 times a weight that falls from 1 to 0
// over the parameter range m_0c..m_10 of the lift (1 when Character slot +0x888 is true).
// `unused` (1 from 0x7f11d0, 0 from 0x7f31f0) is not read.  Roles INFERRED.
Unk_Vec4 Unk_14e3990::sub_07f1ce0(Character* pCharacter, Unk_14e36d0* pCtrl, Unk_Vec4 plane, U32 leg,
                                  float y, Unk_Vec4 foot, bool* pHitFlag, int32_t unused)
{
    const Unk_LegIkCharParams params = UNK_VSLOT(Unk_CharParamsFn, pCharacter, 0x690)(pCharacter);
    Unk_LegIkChain* const* ppChains = &m_pLeft;
    const float scale = sub_0a178a0(ppChains[leg]);
    Unk_Mat44 jointInv;
    sub_0a197e0(ppChains[leg], ppChains[leg]->m_joints[3], &jointInv);
    const float ankleHeight = scale * jointInv.row[3].m[1];
    const Unk_Vec4 ankle = *sub_0a17480(ppChains[leg], ppChains[leg]->m_joints[3]);
    const float liftCap = params.m_00;
    UNK_VSLOT(Unk_CharLocatorFn, pCharacter, 0x7d8)(pCharacter);   // result not used
    Unk_LegRaycaster* pCharRaycaster = UNK_VSLOT(Unk_CharRaycasterFn, pCharacter, 0x680)(pCharacter);
    const float bias = sub_07bc7e0(pCharRaycaster) ? -0.035f : 0.0f;
    const __m128 input = foot.m;

    const U8* pHit = sub_07bb780((Unk_LegRaycaster*)pCtrl->m_raycaster, leg, -1.0f);
    BoundFrame* pGround = (BoundFrame*)(pHit + 0x10);
    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 normal(QuatAxisZ(pGround->GetLocatorWs().m_rot.m));
    if (0.3f >= _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(normal.m, up))))
        normal = Unk_Vec4(up);

    Unk_Vec4 hit;
    sub_0924c90(pGround->GetLocatorWs().m_pos, normal, ankle,
                Unk_Vec4(_mm_sub_ps(ankle.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f))), NULL, &hit);
    const float groundY = hit.m[1] + g_16e3274[leg] + bias;
    Unk_Vec4 placed(WithY(input, groundY));

    *pHitFlag = pHit[2];
    if (!pHit[2]) {
        sub_07f2370(pCharacter, pCtrl, normal, leg, plane, 0.0f);
        return foot;
    }

    const float aboveY = ankle.m[1] - y;
    const float lift0 = aboveY - ankleHeight;
    const float lift = liftCap < lift0 ? liftCap : lift0;
    if (leg == 0)
        sub_07f1a00(pCharacter, pCtrl, &placed, y);
    else
        sub_07f1b70(pCharacter, pCtrl, &placed, y);
    const float raise = ankleHeight > aboveY ? ankleHeight : aboveY;
    placed = Unk_Vec4(_mm_add_ps(_mm_setr_ps(0.0f, raise, 0.0f, raise), placed.m));

    const float normalWeight = Lerp(1.0f, 0.0f, Limit01((lift - params.m_04) / (params.m_08 - params.m_04)));
    float footWeight = 1.0f;
    sub_07f2370(pCharacter, pCtrl, normal, leg, plane,
                vf_48((Unk_LegIkScaleSource*)pCtrl) * normalWeight);
    const float c0 = params.m_0c;
    const float c1 = params.m_10;
    if (!UNK_VSLOT(Unk_CharBoolFn, pCharacter, 0x888)(pCharacter))
        footWeight = Lerp(1.0f, 0.0f, Limit01((lift - c0) / (c1 - c0)));
    const float w = vf_48((Unk_LegIkScaleSource*)pCtrl) * footWeight;
    const __m128 from = foot.m;
    return Unk_Vec4(_mm_add_ps(from, _mm_mul_ps(_mm_sub_ps(placed.m, from), _mm_set1_ps(w))));
}

// @func 0x007f2370
// Ground normal filter of foot `leg` and its ankle target axis.  `normal` is first limited to
// 45 degrees from `ref` (0x7f2c90, inlined).  The first call records it; later calls move the
// filtered normal (controller m_eb0 / m_ef0, velocity m_ec0 / m_f00) toward it through an
// implicit spring (stiffness g_1520ab8) and renormalise it.  The rotation from `ref` to the
// filtered normal (both as sub_0c6e230 frames about +z; slerp by t) is applied to the frame of the
// ankle's current z axis (negated for the left foot), giving m_20 / m_30.  The final joint read
// (sub_0a17480 of the ankle) has its result unused, as compiled.  Roles INFERRED.
void Unk_14e3990::sub_07f2370(void* pUnused, Unk_14e36d0* pCtrl, Unk_Vec4 normal, U32 leg,
                              const Unk_Vec4& ref, float t)
{
    normal = sub_07f2c90(normal, ref);
    const Unk_Vec4 axisZ(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    if (leg != 0) {
        const Unk_Vec4 ankleAxis(QuatAxisZ(sub_0a17480(m_pRight, m_pRight->m_joints[3])[1].m));
        if (!pCtrl->m_ed0) {
            pCtrl->m_ee0 = normal;
            pCtrl->m_ef0 = normal;
            pCtrl->m_ed0 = true;
        } else {
            const float dt = GetProcessDeltaTime();
            const float k = g_1520ab8;
            const float x = dt * k;
            const float inv = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
            const __m128 kv = _mm_set1_ps(k);
            const __m128 dtv = _mm_set1_ps(dt);
            const __m128 vel = pCtrl->m_f00.m;
            const __m128 diff = _mm_sub_ps(pCtrl->m_ef0.m, normal.m);
            const __m128 s = _mm_mul_ps(dtv, _mm_add_ps(vel, _mm_mul_ps(diff, kv)));
            const __m128 invv = _mm_set1_ps(inv);
            pCtrl->m_f00 = Unk_Vec4(_mm_mul_ps(_mm_sub_ps(vel, _mm_mul_ps(kv, s)), invv));
            pCtrl->m_ef0 = Unk_Vec4(_mm_add_ps(_mm_mul_ps(_mm_add_ps(diff, s), invv), normal.m));
            const __m128 f = pCtrl->m_ef0.m;
            pCtrl->m_ef0 = Unk_Vec4(UnkV_NormalizeOr(f, UnkV_Dot3(f, f), normal.m));
        }
        const Unk_Vec4 q0 = sub_0c6e230(ref, axisZ, true);
        Unk_Vec4 q1 = sub_0c6e230(pCtrl->m_ef0, axisZ, true);
        q1 = sub_0cd19b0(q0, q1, Unk_Vec4(_mm_set1_ps(t)));
        const Unk_Vec4 q2 = sub_0c6e230(ankleAxis, axisZ, true);
        m_30 = Unk_Vec4(QuatAxisZ(UnkQ_Mul(q2.m, UnkQ_Mul(UnkQ_Conj(q0.m), q1.m))));
        sub_0a17480(m_pRight, m_pRight->m_joints[3]);
    } else {
        const Unk_Vec4 ankleAxis(_mm_sub_ps(_mm_setzero_ps(),
                                            QuatAxisZ(sub_0a17480(m_pLeft, m_pLeft->m_joints[3])[1].m)));
        if (!pCtrl->m_e9c) {
            pCtrl->m_ea0 = normal;
            pCtrl->m_eb0 = normal;
            pCtrl->m_e9c = true;
        } else {
            const float dt = GetProcessDeltaTime();
            const float k = g_1520ab8;
            const float x = dt * k;
            const float inv = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
            const __m128 kv = _mm_set1_ps(k);
            const __m128 dtv = _mm_set1_ps(dt);
            const __m128 vel = pCtrl->m_ec0.m;
            const __m128 diff = _mm_sub_ps(pCtrl->m_eb0.m, normal.m);
            const __m128 s = _mm_mul_ps(dtv, _mm_add_ps(vel, _mm_mul_ps(diff, kv)));
            const __m128 invv = _mm_set1_ps(inv);
            pCtrl->m_ec0 = Unk_Vec4(_mm_mul_ps(_mm_sub_ps(vel, _mm_mul_ps(kv, s)), invv));
            pCtrl->m_eb0 = Unk_Vec4(_mm_add_ps(_mm_mul_ps(_mm_add_ps(diff, s), invv), normal.m));
            const __m128 f = pCtrl->m_eb0.m;
            pCtrl->m_eb0 = Unk_Vec4(UnkV_NormalizeOr(f, UnkV_Dot3(f, f), normal.m));
        }
        const Unk_Vec4 q0 = sub_0c6e230(ref, axisZ, true);
        Unk_Vec4 q1 = sub_0c6e230(pCtrl->m_eb0, axisZ, true);
        q1 = sub_0cd19b0(q0, q1, Unk_Vec4(_mm_set1_ps(t)));
        const Unk_Vec4 q2 = sub_0c6e230(ankleAxis, axisZ, true);
        m_20 = Unk_Vec4(QuatAxisZ(UnkQ_Mul(q2.m, UnkQ_Mul(UnkQ_Conj(q0.m), q1.m))));
        sub_0a17480(m_pLeft, m_pLeft->m_joints[3]);
    }
}

// @func 0x007f2c90
// `a` turned toward `b` so that it stays within 45 degrees of it: when the angle between them is
// over 45 degrees, the slerp from b toward a by 45 / angle is returned (normalised; a when the
// result is degenerate), else a.  No caller (inlined in 0x7f2370).  Role INFERRED.
Unk_Vec4 Unk_14e3990::sub_07f2c90(const Unk_Vec4& a, const Unk_Vec4& b)
{
    float c = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(a.m, b.m)));
    c = c > -1.0f ? c : -1.0f;
    c = c < 1.0f ? c : 1.0f;
    const float angle = acosf(c);
    const float deg = angle * 57.2957795f;
    Unk_Vec4 r = a;
    if (deg > 45.0f) {
        const float u = (deg - 45.0f) / deg;
        const float s = sinf(angle);
        const __m128 wb = _mm_mul_ps(_mm_set1_ps(sinf((1.0f - u) * angle) / s), b.m);
        const __m128 v = _mm_add_ps(_mm_mul_ps(a.m, _mm_set1_ps(sinf(angle * u) / s)), wb);
        r = Unk_Vec4(UnkV_NormalizeOr(v, UnkV_Dot3(v, v), a.m));
    }
    return r;
}

// @func 0x007f2df0
// Base DoLegIk, then each ankle is rotated by the shortest arc from its current z axis
// (negated for the left foot) to the target axis m_20 / m_30.
void Unk_14e3990::DoLegIk(void* pObject, Unk_LegIkState* pState, const Unk_Vec4& leftLeg,
                          const Unk_Vec4& rightLeg)
{
    // The original passes copies (by-value parameters in the original signature [I]).
    ILegIk::DoLegIk(pObject, pState, Unk_Vec4(leftLeg), Unk_Vec4(rightLeg));
    const __m128 axisL = _mm_sub_ps(_mm_setzero_ps(),
                                    QuatAxisZ(sub_0a17480(m_pLeft, m_pLeft->m_joints[3])[1].m));
    const __m128 axisR = QuatAxisZ(sub_0a17480(m_pRight, m_pRight->m_joints[3])[1].m);
    sub_0a186c0(m_pLeft, m_pLeft->m_joints[3], Unk_Vec4(ShortestArc(axisL, m_20.m)), true);
    sub_0a186c0(m_pRight, m_pRight->m_joints[3], Unk_Vec4(ShortestArc(axisR, m_30.m)), true);
}

// @func 0x007f31f0
// Both feet are placed (0x7f1ce0) at the heights where straight-down rays from the ankles meet
// the plane under the character, once the raycaster has ground hits for both; the hit flags go
// to the controller (sub_07ef750 / sub_07ef760), then DoLegIk runs (virtual).  pArg is the
// controller; `flag` is not read.
void Unk_14e3990::vf_28(U8* pCharacter, void* pArg, bool flag)
{
    Character* pChar = (Character*)pCharacter;
    Unk_14e36d0* pCtrl = (Unk_14e36d0*)pArg;
    const Locator loc = pChar->m_boundFrame.GetLocatorWs();
    const Unk_Vec4 plane = sub_0965490(pChar);
    const __m128 pos1 = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const Unk_Vec4 planePt(_mm_sub_ps(loc.m_pos.m, _mm_mul_ps(plane.m, UnkV_Dot4(plane.m, pos1))));

    Unk_LegRaycaster* pRaycaster = (Unk_LegRaycaster*)pCtrl->m_raycaster;
    const U8 hit0 = sub_07bb780(pRaycaster, 0, -1.0f)[0];
    const U8* pHit1 = sub_07bb780(pRaycaster, 1, -1.0f);
    if (!hit0 || !pHit1[0])
        return;

    const Unk_Vec4 ankleL = *sub_0a17480(m_pLeft, m_pLeft->m_joints[3]);
    const Unk_Vec4 ankleR = *sub_0a17480(m_pRight, m_pRight->m_joints[3]);
    const __m128 down = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);

    Unk_Vec4 hitL;
    sub_0924c90(planePt, Unk_Vec4(plane), ankleL, Unk_Vec4(_mm_sub_ps(ankleL.m, down)), NULL, &hitL);
    const Unk_Vec4 resL = sub_07f1ce0(pChar, pCtrl, plane, 0, hitL.m[1], ankleL, &m_1c, 0);
    pCtrl->sub_07ef750(m_1c);

    Unk_Vec4 hitR;
    sub_0924c90(planePt, Unk_Vec4(plane), ankleR, Unk_Vec4(_mm_sub_ps(ankleR.m, down)), NULL, &hitR);
    const Unk_Vec4 resR = sub_07f1ce0(pChar, pCtrl, plane, 1, hitR.m[1], ankleR, &m_1d, 0);
    pCtrl->sub_07ef760(m_1d);

    DoLegIk(pCharacter, (Unk_LegIkState*)pCtrl, Unk_Vec4(resL), Unk_Vec4(resR));
}

// Implicit destructor pair of Unk_14e3990.
// @func 0x007f34d0 sym=_ZN11Unk_14e3990D1Ev
// @func 0x007f34e0 sym=_ZN11Unk_14e3990D0Ev
