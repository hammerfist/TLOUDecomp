// shared/src/gamelib/gameplay/leg-ik/leg-ik.cpp (TU 984, 0x95ff60..0x960ff5, 16 functions).
// Reconstruction by o55-gik-1.  Path from the assert strings ('IsFinite(leftLeg)', 'DoLegIk').
//
// ILegIk, the base of the leg IK solvers (MoveLegIk, ScriptedLegIk, ScriptedMoveLegIk,
// GlobeHandIk).  Vtable vt_14e8f58 (address point 0x14e8f68), 20 slots; declarations and the
// slot map are in unk/leg-ik.h.  The object holds the two leg joint chains (+0x08, +0x10) and a
// blend factor (+0x18).
//
// DoLegIk lets the root adjustment (slot 12) move the chains, then solves each leg with the foot
// IK solver (footik.cpp, SolveLegIk) and re-applies the ankle rotation the solve changed: the
// ankle gets before * conj(after), normalised, through sub_0a186c0.
//
// Names with image evidence: DoLegIk, AdjustRootPositionFromLegs_Simple (assert function
// strings); ILegIk / InitLegIk (assert messages of the derived classes).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/leg-ik.h"
#include "unk/leg-ik-spring.h"
#include "unk/process.h"    // GetProcessDeltaTime
#include "unk/simd-vec.h"   // sub_0c6e5d0
#include "unk/bound-frame.h" // UnkQ_Conj, UnkQ_Mul

#define LEG_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/leg-ik.cpp"

// Lanes x, y, z are finite (w ignored).
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// q * rsqrt(|q|^2), one Newton step, no zero guard.
static inline __m128 NormalizeQuat(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// @func 0x0095ff60
// Name: InitLegIk [string-evidence: derived classes' assert 'This variant of ILegIk::InitLegIk()'].
// The right chain follows the left one 0x48 bytes later.
void ILegIk::InitLegIk(void* a, Unk_LegIkChain* pChains)
{
    m_pLeft = pChains;
    m_pRight = pChains + 1;
}

// @func 0x0095ff70
void ILegIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pLeft;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pLeft = (Unk_LegIkChain*)(q + delta);
    q = (char*)m_pRight;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pRight = (Unk_LegIkChain*)(q + delta);
}

// @func 0x0095ffb0
void ILegIk::vf_20()
{
    m_blend = 0.0f;
}

// @func 0x0095ffc0
void ILegIk::sub_095ffc0(float blend)
{
    m_blend = blend;
}

// @func 0x0095ffd0
// Moves m_blend toward 1 by at most rate * dt.
void ILegIk::sub_095ffd0(float rate)
{
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    const float cur = m_blend;
    const float diff = 1.0f - cur;
    float d;
    if (0.0f > diff) {
        const float lim = -step;
        d = diff > lim ? diff : lim;
    } else {
        d = diff < step ? diff : step;
    }
    m_blend = cur + d;
}

// @func 0x00960030
// Moves m_blend toward 0 by at most rate * dt.
void ILegIk::sub_0960030(float rate)
{
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    const float cur = m_blend;
    const float diff = 0.0f - cur;
    float d;
    if (0.0f > diff) {
        const float lim = -step;
        d = diff > lim ? diff : lim;
    } else {
        d = diff < step ? diff : step;
    }
    m_blend = cur + d;
}

// @func 0x00960090
float ILegIk::vf_48(Unk_LegIkScaleSource* pSource)
{
    return m_blend * pSource->vf_148();
}

// @func 0x009600c0
void ILegIk::vf_50(Unk_LegIkRequest* pReq)
{
    pReq->m_50 = _mm_setr_ps(0.0f, 3.14159274f, -3.14159274f, 3.14159274f);
}

// @func 0x009600d0
void ILegIk::vf_58()
{
}

// @func 0x009600e0
void ILegIk::AdjustRootPositionFromLegs(void* pObject, Unk_LegIkState* pState,
                                        const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg)
{
    auto* controller = reinterpret_cast<Unk_14e36d0*>(pState);
    if (!controller->m_1311)
        return;

    RECON_ASSERT(IsFinite3(leftLeg.m), "IsFinite(leftLeg)", LEG_IK_FILE, "AdjustRootPositionFromLegs", 0x52);
    RECON_ASSERT(IsFinite3(rightLeg.m), "IsFinite(rightLeg)", LEG_IK_FILE, "AdjustRootPositionFromLegs", 0x53);
    auto* frame = reinterpret_cast<BoundFrame*>(static_cast<U8*>(pObject) + 0xd0);
    const float baseY = frame->GetLocatorWs().m_pos.m[1];
    RECON_ASSERT(__builtin_isfinite(baseY), "IsFinite(baseY)", LEG_IK_FILE, "AdjustRootPositionFromLegs", 0x56);
    const auto root = sub_0a17480(m_pLeft, m_pLeft->m_joints[0])[0];
    RECON_ASSERT(IsFinite3(root.m), "IsFinite(realRootPoint)", LEG_IK_FILE, "AdjustRootPositionFromLegs", 0x58);
    const auto left = sub_0a17480(m_pLeft, m_pLeft->m_joints[3])[0];
    const float a = leftLeg.m[1] - left.m[1];
    const auto right = sub_0a17480(m_pRight, m_pRight->m_joints[3])[0];
    const float b = rightLeg.m[1] - right.m[1];
    const float goal = root.m[1] + vf_78(a < b ? a : b);
    const float relative = root.m[1] - baseY;
    controller->m_e5c = relative;
    if (pState->m_e84) {
        // Shift both spring samples with the animated root before estimating the target velocity.
        float change = relative - pState->m_rootOffset;
        pState->m_e88 += change;
        pState->m_e8c += change;
        pState->m_rootOffset = relative;
        float speed = 0.f;
        if (GetProcessDeltaTime() > 0.0001f)
            speed = (goal - pState->m_e8c) / GetProcessDeltaTime();
        Unk_RootSpring(pState->m_e90, pState->m_e94, speed, GetProcessDeltaTime(), g_1520aac);
        pState->m_e88 += pState->m_e90 * GetProcessDeltaTime();
        Unk_RootSpring(pState->m_e88, pState->m_rootVelocity, goal, GetProcessDeltaTime(), g_1520ab0);
    } else {
        pState->m_rootOffset = relative;
        pState->m_e90 = 0.f;
        pState->m_e88 = goal;
        pState->m_rootVelocity = 0.f;
        pState->m_e94 = 0.f;
        pState->m_e84 = true;
    }
    pState->m_e8c = goal;
    float delta = pState->m_e88 - root.m[1];
    RECON_ASSERT(__builtin_fabsf(delta) < 1e6f, "Abs(newRootDelta) < 1e6f", LEG_IK_FILE, "AdjustRootPositionFromLegs", 0xb3);
    controller->m_e60 = delta;

    // The shared declaration uses const refs. Both incoming goal buffers are writable in the
    // image (stores at 0x96068f / 0x960698 and at the two stretch corrections below).
    auto& leftGoal = const_cast<Unk_Vec4&>(leftLeg);
    auto& rightGoal = const_cast<Unk_Vec4&>(rightLeg);
    float low = rightLeg.m[1] < leftLeg.m[1] ? rightLeg.m[1] : leftLeg.m[1];
    float high = rightLeg.m[1] > leftLeg.m[1] ? rightLeg.m[1] : leftLeg.m[1];
    float fromLow = pState->m_e88 - low;
    float fromHigh = pState->m_e88 - high;
    float limit = -vf_40();
    float adjust = (limit > fromHigh ? limit : fromHigh) - fromHigh;
    auto& higher = leftLeg.m[1] < rightLeg.m[1] ? rightGoal : leftGoal;
    higher.m -= _mm_setr_ps(0.f, adjust, 0.f, adjust);

    float lo = low + fromLow - root.m[1], hi = high + fromHigh - root.m[1];
    vf_80(&lo, &hi);
    float offset = delta * vf_48(reinterpret_cast<Unk_LegIkScaleSource*>(pState));
    offset = offset > lo ? offset : lo;
    offset = offset < hi ? offset : hi;
    Unk_Vec4 move(_mm_setr_ps(0.f, offset, 0.f, offset));
    sub_0a195a0(m_pLeft, move, true);
    sub_0a195a0(m_pRight, move, true);

    const auto newRoot = sub_0a17480(m_pLeft, m_pLeft->m_joints[0])[0];
    auto limitStretch = [&](Unk_Vec4& goalPos, const Unk_Vec4& ankle) {
        __m128 before = root.m - ankle.m;
        __m128 after = newRoot.m - goalPos.m;
        if (UnkV_SafeSqrt(UnkV_Dot3(before, before))[0] < UnkV_SafeSqrt(UnkV_Dot3(after, after))[0])
            goalPos.m[1] = newRoot.m[1] - before[1];
    };
    limitStretch(leftGoal, left);
    limitStretch(rightGoal, right);
}

// @func 0x00960920
// Name: AdjustRootPositionFromLegs_Simple [string-evidence: assert function string].
// The root offset is the smaller of the two legs' (goal y - ankle y); it is filtered by an
// implicit spring (stiffness g_1520ab0, exp(-x) approximated by 1 / (1 + x + 0.48 x^2 +
// 0.235 x^3)), limited to [-0.5, 0.5] and applied to both chains.
void ILegIk::AdjustRootPositionFromLegs_Simple(void* pObject, Unk_LegIkState* pState,
                                               const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg)
{
    RECON_ASSERT(IsFinite3(leftLeg.m), "IsFinite(leftLeg)", LEG_IK_FILE, "AdjustRootPositionFromLegs_Simple", 0xf3);
    RECON_ASSERT(IsFinite3(rightLeg.m), "IsFinite(rightLeg)", LEG_IK_FILE, "AdjustRootPositionFromLegs_Simple", 0xf4);

    const Unk_Vec4 root = sub_0a17480(m_pLeft, m_pLeft->m_joints[0])[0];
    const Unk_Vec4* pLeftAnkle = sub_0a17480(m_pLeft, m_pLeft->m_joints[3]);
    const float leftY = leftLeg.m[1];
    const float leftAnkleY = pLeftAnkle->m[1];
    const Unk_Vec4* pRightAnkle = sub_0a17480(m_pRight, m_pRight->m_joints[3]);
    const float a = leftY - leftAnkleY;
    const float b = rightLeg.m[1] - pRightAnkle->m[1];
    const float target = a < b ? a : b;

    if (!pState->m_e84) {
        pState->m_e90 = 0.0f;
        pState->m_e8c = root.m[1];
        pState->m_e88 = root.m[1];
        pState->m_rootVelocity = 0.0f;
        pState->m_e94 = 0.0f;
        pState->m_e84 = true;
        pState->m_rootOffset = 0.0f;
    }

    const float dt = GetProcessDeltaTime();
    const float k = g_1520ab0;
    const float x = dt * k;
    const float inv = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    const float vel = pState->m_rootVelocity;
    const float diff = pState->m_rootOffset - target;
    const float t = dt * (vel + k * diff);
    float offset = target + inv * (diff + t);
    pState->m_rootVelocity = inv * (vel - k * t);
    offset = offset <= 0.5f ? (offset > -0.5f ? offset : -0.5f) : 0.5f;

    const Unk_Vec4 move(_mm_setr_ps(0.0f, offset, 0.0f, offset));
    sub_0a195a0(m_pLeft, move, true);
    sub_0a195a0(m_pRight, move, true);
    pState->m_rootOffset = offset;
}

// @func 0x00960ba0
// Name: DoLegIk [string-evidence: assert function string].
void ILegIk::DoLegIk(void* pObject, Unk_LegIkState* pState, const Unk_Vec4& leftLeg, const Unk_Vec4& rightLeg)
{
    RECON_ASSERT(IsFinite3(leftLeg.m), "IsFinite(leftLeg)", LEG_IK_FILE, "DoLegIk", 0x11a);
    RECON_ASSERT(IsFinite3(rightLeg.m), "IsFinite(rightLeg)", LEG_IK_FILE, "DoLegIk", 0x11b);

    AdjustRootPositionFromLegs(pObject, pState, leftLeg, rightLeg);

    Unk_LegIkRequest left;
    sub_09efc60(&left);
    Unk_LegIkRequest right;
    sub_09efc60(&right);

    left.m_pChain = m_pLeft;
    left.m_target = leftLeg;
    vf_50(&left);
    {
        const Unk_Vec4 before = sub_0a17480(m_pLeft, m_pLeft->m_joints[3])[1];
        SolveLegIk(&left);
        const __m128 after = sub_0a17480(m_pLeft, m_pLeft->m_joints[3])[1].m;
        const Unk_Vec4 qLeftAnkleDeltaRot(NormalizeQuat(UnkQ_Mul(before.m, UnkQ_Conj(after))));
        RECON_ASSERT(sub_0c6e5d0(qLeftAnkleDeltaRot), "IsNormal(qLeftAnkleDeltaRot)", LEG_IK_FILE, "DoLegIk", 0x139);
        sub_0a186c0(m_pLeft, m_pLeft->m_joints[3], qLeftAnkleDeltaRot, true);
    }

    right.m_pChain = m_pRight;
    right.m_target = rightLeg;
    vf_50(&right);
    {
        const Unk_Vec4 before = sub_0a17480(m_pRight, m_pRight->m_joints[3])[1];
        SolveLegIk(&right);
        const __m128 after = sub_0a17480(m_pRight, m_pRight->m_joints[3])[1].m;
        const Unk_Vec4 qRightAnkleDeltaRot(NormalizeQuat(UnkQ_Mul(before.m, UnkQ_Conj(after))));
        RECON_ASSERT(sub_0c6e5d0(qRightAnkleDeltaRot), "IsNormal(qRightAnkleDeltaRot)", LEG_IK_FILE, "DoLegIk", 0x14d);
        sub_0a186c0(m_pRight, m_pRight->m_joints[3], qRightAnkleDeltaRot, true);
    }
}

// @func 0x00960fb0
// Returns a result with only the flag (+0x10) cleared.
Unk_IkGroundHit ILegIk::vf_90()
{
    Unk_IkGroundHit r;
    r.m_hit = false;
    return r;
}

// @func 0x00960fc0
void ILegIk::vf_98(Unk_IkGroundHit* pHits)
{
    pHits[1].m_hit = false;
    pHits[0].m_pos = pHits[1].m_pos;
    pHits[0].m_hit = false;
}

// The destructor is inline in unk/leg-ik.h (empty); both variants are emitted here with the
// vtable.
// @func 0x00960fe0 sym=_ZN6ILegIkD1Ev
// @func 0x00960ff0 sym=_ZN6ILegIkD0Ev
