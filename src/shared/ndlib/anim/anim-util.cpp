// shared/src/ndlib/anim/anim-util.cpp (TU 1100, 0x9e3ed0..0x9e5e1c, 29 functions; 27 here).
// Reconstruction by o55-ndanim-9.  Path from the assert strings of
// ComputePhaseToTravelDistance ('distance < 1000.0f').
//
// Anim utilities: the blended align locator of a state layer (sub_09e42e0 / sub_09e4350 with
// the blender class Unk_14eb130), a second blender class Unk_14eb0f8 for a named channel,
// horizontal travel between two phases of the align channel, rebinding instance frames to
// world space, anim-track lookups, and a joint rotation update.  Types in unk/anim-layer.h.
//
// o55-ndanim-25 added the phase searches ComputePhaseToTravelDistance 0x9e40b0,
// ComputePhaseToMatchDistance 0x9e4600, sub_09e48f0 and GetPhaseForAlignPosition 0x9e50c0.
// Still not reconstructed: sub_09e4bd0 (1259 bytes, rotated ap-ref BoundFrame; acosf / _FSin) and
// Unk_14eb130::vf_18 0x9e5880 (1294 bytes).
#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"      // UnkV_*, sub_0cd19b0
#include "unk/bound-frame.h"   // Locator, BoundFrame, Unk_Binding, UnkQ_Mul
#include "unk/gamelib-anim.h"  // sub_09fa7c0
#include "unk/anim-layer.h"
#include <math.h>              // fabsf (o55-ndanim-25)

#define ANIM_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-util.cpp"

static_assert(sizeof(Unk_AnimLocatorSample) == 0x30, "layout");
static_assert(sizeof(Unk_AnimTrack) == 0x20, "layout");
static_assert(offsetof(Unk_14eb0f8, m_loc) == 0x10, "layout");

// The anim name of a DC state record (+0x20; the record is the copy source of the snapshot's
// first 0x70 bytes, whose +0x20 is m_animName) [V 0x9e550f].
static inline uint32_t AnimUtil_RecordAnimName(const Unk_AnimTreeKeyRecord* pRec)
{
    return *(const uint32_t*)((const char*)pRec + 0x20);
}

// File-local overlay (only this TU touches it): the second argument of sub_09e5280, an int at
// +0x10 compared with the int at the first argument [V 0x9e52b6].
struct Unk_9e5280_Arg
{
    uint8_t pad_00[0x10];
    int32_t m_10;
};

// @func 0x009e3ed0 sym=_ZL11sub_09e3ed0PcmPKcz
// @func 0x009e3f90 sym=_ZL11sub_09e3f90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e3ed0, sub_09e3f90)

// o55-ndanim-25.  Phase reached from `phase` after travelling `distance` along the align
// channel 0x76655cc5, stepping with sub_09dc150 until the distance is used up (<= 1e-4) or stops
// changing (< 1e-5).  Each step is limited to at most phase + clip+0x24 * clip+0x1c * endFrames
// (only when clampToEnd; name INFERRED) and to at least phase + frameStep * clip+0x24 minus the
// wraps so far; a result >= 1 wraps by -1 and counts a wrap.  Returns the phase plus the wraps.
// @func 0x009e40b0
float ComputePhaseToTravelDistance(const Unk_9f99e0_Entry* pAnim, bool clampToEnd, float phase, float distance,
                                   float frameStep, float endFrames)
{
    RECON_ASSERT(distance < 1000.0f, "distance < 1000.0f", ANIM_UTIL_FILE, "ComputePhaseToTravelDistance", 0x1c);
    float wraps = 0.0f;
    float result = phase;
    if (pAnim) {
        const Unk_9f99e0_Clip* pClip = pAnim->field_28;
        const float span = frameStep * pClip->field_24;
        const void* pChannel = sub_09f2960(pAnim, 0x76655cc5);
        const float limit = phase + span;
        if (clampToEnd) {
            while (distance > 1e-4f) {
                const float prev = distance;
                float p = sub_09dc150(pChannel, &distance, result);
                const float end = pClip->field_24 * pClip->field_1c * endFrames + phase;
                p = p < end ? p : end;
                const float lo = limit - wraps;
                p = p > lo ? p : lo;
                result = p;
                if (p >= 1.0f) {
                    result = p - 1.0f;
                    wraps += 1.0f;
                }
                if (fabsf(distance - prev) < 1e-5f)
                    break;
            }
        } else {
            while (distance > 1e-4f) {
                const float prev = distance;
                float p = sub_09dc150(pChannel, &distance, result);
                const float lo = limit - wraps;
                p = p > lo ? p : lo;
                result = p;
                if (p >= 1.0f) {
                    result = p - 1.0f;
                    wraps += 1.0f;
                }
                if (fabsf(distance - prev) < 1e-5f)
                    break;
            }
        }
    }
    return result + wraps;
}

// Blended align locator of the state layer `layerId` (Unk_14eb130 over every instance).
// @func 0x009e42e0
void sub_09e42e0(const void* pAnimControl, uint32_t layerId, Locator* pOut)
{
    Unk_14eb130 blender;
    const Unk_AnimStateLayer* pLayer = sub_09fabc0(pAnimControl, layerId);
    Unk_AnimLocatorSample init;
    Unk_AnimLocatorSample result = sub_09e4350(&blender, pLayer, init);
    *pOut = result.m_loc;
}

// Tracks from the last to the first; inside a track the instances from the last to the first,
// each sampled (vf_18) and blended into the track value (vf_20) with weights 1 for the first
// instance and (min(m_154, m_148), m_148, m_154) for the others; the track value is blended into
// the result with weights 1 for the first track and the track's three values otherwise.
// @func 0x009e4350
Unk_AnimLocatorSample sub_09e4350(const Unk_14eb130* pBlender, const Unk_AnimStateLayer* pLayer,
                                  const Unk_AnimLocatorSample& init)
{
    if (!pLayer)
        return init;

    Unk_AnimLocatorSample result = init;
    uint32_t numTracks = pLayer->m_numTracks;
    for (uint64_t i = 0; (uint32_t)i != numTracks; i++) {
        const Unk_AnimStateInstanceTrack* pTrack = pLayer->m_ppTracks[numTracks - 1 - (uint32_t)i];
        if (!pTrack)
            continue;

        Unk_AnimLocatorSample trackResult = result;
        uint32_t numInstances = pTrack->m_numInstances;
        if (numInstances) {
            int32_t first = 0;
            for (int32_t j = numInstances - 1; j != -1; j--, first--) {
                Unk_AnimStateInstance* pInst = pTrack->sub_09b7380(j);
                if (!pInst)
                    continue;
                Unk_AnimLocatorSample sample;
                if (!pBlender->vf_18(pInst, &sample))
                    continue;
                float f0 = 1.0f;
                float f1 = 1.0f;
                float f2 = 1.0f;
                if (first) {
                    f1 = pInst->m_148;
                    f2 = pInst->m_154;
                    f0 = f2 < f1 ? f2 : f1;
                }
                trackResult = pBlender->vf_20(trackResult, sample, f0, f1, f2);
            }
        }

        float f0 = 1.0f;
        float f1 = 1.0f;
        float f2 = 1.0f;
        if (i) {
            f0 = pTrack->sub_09b7760();
            f1 = pTrack->sub_09b7790();
            f2 = pTrack->sub_09b77c0();
        }
        result = pBlender->vf_20(result, trackResult, f0, f1, f2);
    }
    return result;
}

// @func 0x009e45f0 sym=_ZN11Unk_14eb130D1Ev
// @func 0x009e5850 sym=_ZN11Unk_14eb130D0Ev
Unk_14eb130::~Unk_14eb130()
{
}

// o55-ndanim-25.  Horizontal (x, z) length of channel channelId (0: the align channel
// 0xeb87513f) at a phase, through sub_09f3640.
static inline float AnimUtil_ChannelXZLength(uint32_t skelId, Unk_AnimChannelRequest* pReq,
                                            Unk_AnimJointSqt* pSqt, float phase)
{
    pReq->m_phase = phase;
    sub_09f3640(skelId, pReq, pSqt);
    const __m128 d = _mm_mul_ps(pSqt->m_trans.m, pSqt->m_trans.m);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d))));
}

// Phase in [minPhase, phase] at which the channel's horizontal distance is closest to
// targetDistance: steps back from phase by frameStep * clip+0x24 and interpolates inside the step
// that brackets the target.  Same algorithm as ComputePhaseToMatchDistanceCached (TU 1090), which
// tail-calls this one when the range is not cached.
// @func 0x009e4600
float ComputePhaseToMatchDistance(const Unk_9f99e0_Entry* pAnim, uint32_t channelId, float targetDistance,
                                  float frameStep, float minPhase, float phase)
{
    RECON_ASSERT(targetDistance < 1000.0f, "targetDistance < 1000.0f", ANIM_UTIL_FILE,
                 "ComputePhaseToMatchDistance", 0x8a);
    if (!pAnim)
        return minPhase;

    Unk_AnimChannelRequest req;
    // UNRESOLVED: req.field_00 is not written (as in the other callers).
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId ? channelId : 0xeb87513f;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 0;
    Unk_AnimJointSqt sqt;
    const uint32_t skelId = pAnim->m_skelId;
    float prevDist = AnimUtil_ChannelXZLength(skelId, &req, &sqt, phase);

    const float phaseStep = frameStep * pAnim->field_28->field_24;
    float curPhase = phase - phaseStep;
    float bestPhase = minPhase;
    if (curPhase >= minPhase) {
        float bestDiff = 3.4028234663852886e+38f;
        float prevPhase = phase;
        do {
            const float dist = AnimUtil_ChannelXZLength(skelId, &req, &sqt, curPhase);
            const float lo = prevDist < dist ? prevDist : dist;
            const float hi = prevDist > dist ? prevDist : dist;
            float clamped = lo <= targetDistance ? targetDistance : lo;
            clamped = targetDistance <= hi ? clamped : hi;
            const float diff = fabsf(clamped - targetDistance);
            if (bestDiff >= diff) {
                float t = (clamped - prevDist) / (dist - prevDist);
                t = t > 0.0f ? t : 0.0f;
                t = t < 1.0f ? t : 1.0f;
                bestPhase = curPhase * t + (1.0f - t) * prevPhase;
                bestDiff = diff;
            }
            if (curPhase == minPhase)
                break;
            prevPhase = curPhase;
            const float next = curPhase - phaseStep;
            curPhase = minPhase > next ? minPhase : next;
            prevDist = dist;
        } while (curPhase >= minPhase);
    }
    return bestPhase;
}

// First phase from startPhase, stepping forward by frameStep * clip+0x24 (capped at endPhase),
// at which the channel's horizontal distance equals (exact compare) the one at endPhase;
// endPhase when none does or when endPhase <= startPhase; startPhase without an anim.  No callers.
// @func 0x009e48f0
float sub_09e48f0(const Unk_9f99e0_Entry* pAnim, uint32_t channelId, float frameStep, float startPhase,
                  float endPhase)
{
    if (!pAnim)
        return startPhase;

    Unk_AnimChannelRequest req;
    // UNRESOLVED: req.field_00 is not written (as in the other callers).
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId ? channelId : 0xeb87513f;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 0;
    Unk_AnimJointSqt sqt;
    const uint32_t skelId = pAnim->m_skelId;
    const float endDist = AnimUtil_ChannelXZLength(skelId, &req, &sqt, endPhase);
    if (!(endPhase > startPhase))
        return endPhase;

    const float phaseStep = frameStep * pAnim->field_28->field_24;
    float curPhase = startPhase;
    do {
        if (AnimUtil_ChannelXZLength(skelId, &req, &sqt, curPhase) == endDist)
            return curPhase;
        const float next = curPhase + phaseStep;
        curPhase = endPhase < next ? endPhase : next;
    } while (endPhase > curPhase);
    return endPhase;
}

// Horizontal (x, z) distance between the align channel (0xeb87513f) positions at two phases.
// @func 0x009e4ad0
float sub_09e4ad0(const Unk_9f99e0_Entry* pAnim, float phase0, float phase1)
{
    if (!pAnim)
        return 0.0f;

    Unk_AnimChannelRequest req;
    // UNRESOLVED: req.field_00 is not written (as in the other callers).
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = 0xeb87513f;
    req.m_phase = phase0;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 0;
    Unk_AnimJointSqt sqt;
    uint32_t skelId = pAnim->m_skelId;
    sub_09f3640(skelId, &req, &sqt);
    __m128 p0 = sqt.m_trans.m;
    req.m_phase = phase1;
    sub_09f3640(skelId, &req, &sqt);

    __m128 d = _mm_sub_ps(sqt.m_trans.m, p0);
    d = _mm_mul_ps(d, d);
    __m128 sq = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
    return _mm_cvtss_f32(UnkV_SafeSqrt(sq));
}

// o55-ndanim-25.  Phase in [0, maxPhase], stepping by frameStep * clip+0x24, at which the align
// channel (0xeb87513f, sub_09dc800 relative to the frame's world locator) comes closest to *pPos
// (3D distance); 0 when maxPhase < 0.  The first closest sample wins.
// @func 0x009e50c0
float GetPhaseForAlignPosition(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Unk_Vec4* pPos,
                               BoundFrame* pApRef, float maxPhase, float frameStep)
{
    RECON_ASSERT(pAnim != NULL, "pAnim != NULL", ANIM_UTIL_FILE, "GetPhaseForAlignPosition", 0x12d);
    float bestPhase = 0.0f;
    if (maxPhase >= 0.0f) {
        float bestDist = 3.4028234663852886e+38f;
        float phase = 0.0f;
        do {
            const Locator apRef = pApRef->GetLocatorWs();
            Locator loc;
            sub_09dc800(skelId, pAnim, &apRef, 0xeb87513f, &loc, false, phase);
            const __m128 d = _mm_sub_ps(loc.m_pos.m, pPos->m);
            const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            if (dist < bestDist)
                bestPhase = phase;
            bestDist = dist < bestDist ? dist : bestDist;
            phase += frameStep * pAnim->field_28->field_24;
        } while (maxPhase >= phase);
    }
    return bestPhase;
}

// (pCur->m_10 - *pStart) / 300 / duration, at most 1; 0 when the difference is not positive;
// -1 without an anim, without pCur, or when the duration is not positive.  No callers.
// @func 0x009e5280
float sub_09e5280(const Unk_9f99e0_Entry* pAnim, const int32_t* pStart, const Unk_9e5280_Arg* pCur)
{
    float r = -1.0f;
    if (pAnim) {
        if (!pCur)
            return -1.0f;
        float duration = sub_09dc500(pAnim);
        r = -1.0f;
        if (!(0.0f >= duration)) {
            int32_t diff = pCur->m_10 - *pStart;
            r = 0.0f;
            if (diff > 0) {
                float v = (float)diff / 300.0f / duration;
                r = 1.0f < v ? 1.0f : v;
            }
        }
    }
    return r;
}

// Joint `index` of the joint cache with its rotation post-multiplied by *pRot.  No callers.
// @func 0x009e5300
void sub_09e5300(Unk_AnimDataSub28* pJointCache, uint32_t index, const Unk_Vec4* pRot)
{
    __m128 q = pRot->m;
    Unk_AnimJointXform xf = *sub_09f6c50(pJointCache, index);
    xf.m_rot = UnkQ_Mul(xf.m_rot.m, q);
    sub_09f7160(pJointCache, index, &xf);
}

// Visitor of sub_09e5450: the instance frame rebound to world space (identity binding).
// @func 0x009e53c0
bool sub_09e53c0(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    if (pInst) {
        BoundFrame frame(pInst->sub_09e2d40());
        Locator locWs = frame.GetLocatorWs();
        Unk_Binding binding;
        BoundFrame frameWs(locWs, binding);
        pInst->sub_09e2cc0(frameWs);
    }
    return true;
}

// @func 0x009e5450
void sub_09e5450(Unk_AnimStateLayer* pLayer)
{
    sub_09fe4c0(pLayer, sub_09e53c0, NULL);
}

// @func 0x009e5460
float sub_09e5460()
{
    return 0.0f;
}

// True when the current instance's anim (snapshot m_animKey.m_name) differs from the overlay
// remap of its state's anim name.  No callers.
// @func 0x009e5470
bool sub_09e5470(const Unk_AnimStateLayer* pLayer, const Unk_AnimOverlays* pOverlays)
{
    if (!sub_09fbd30(pLayer))
        return false;
    uint32_t cur = ((const Unk_AnimStateSnapshot*)sub_09fbd30(pLayer)->m_snapshot)->m_animKey.m_name;
    return cur != pOverlays->sub_09eea90(sub_09fbd70(pLayer)->m_animName);
}

// m_10 of the anim track refreshed for the tree record `key`.  No callers.
// @func 0x009e54d0
void* sub_09e54d0(void* pAnimControl, uint32_t key)
{
    const Unk_AnimTreeKeyRecord* pRec =
        sub_09b4c20((const Unk_AnimTreeKeySource*)sub_09fa7c0(pAnimControl), key);
    Unk_AnimTrack track;
    if (pRec)
        track.Set(AnimUtil_RecordAnimName(pRec));
    return sub_09f9790(pAnimControl, track).m_10;
}

// Same with a caller-provided track (or a local one) and a cached record (*ppRec, replaced
// when its key differs).  No callers.
// @func 0x009e5560
Unk_AnimTrack sub_09e5560(void* pAnimControl, uint32_t key, Unk_AnimTrack* pTrack,
                          const Unk_AnimTreeKeyRecord** ppRec)
{
    const Unk_AnimTreeKeyRecord* pRec;
    if (!ppRec || !(pRec = *ppRec) || pRec->m_key != key) {
        pRec = sub_09b4c20((const Unk_AnimTreeKeySource*)sub_09fa7c0(pAnimControl), key);
        if (ppRec)
            *ppRec = pRec;
    }
    Unk_AnimTrack local;
    if (!pTrack)
        pTrack = &local;
    if (pRec)
        pTrack->Set(AnimUtil_RecordAnimName(pRec));
    return sub_09f9790(pAnimControl, *pTrack);
}

// @func 0x009e5630 sym=_ZN11Unk_14eb0f8C1EjRK7Locator
Unk_14eb0f8::Unk_14eb0f8(uint32_t channelId, const Locator& loc)
    : m_channelId(channelId), m_loc(loc)
{
}

// @func 0x009e5660
Locator Unk_14eb0f8::vf_10() const
{
    return m_loc;
}

// Channel m_channelId of the instance; the translation is transformed by the snapshot matrix
// when the snapshot flag bit 33 is set.
// @func 0x009e5680
bool Unk_14eb0f8::vf_18(const Unk_AnimStateInstance* pInst, Locator* pOut) const
{
    if (!pInst || !pOut)
        return false;
    Unk_AnimJointSqt sqt;
    if (!sub_09b6a50(pInst, &m_channelId, 1, &sqt, false, NULL, false))
        return false;

    __m128 t = sqt.m_trans.m;
    const Unk_AnimStateSnapshot* pSnap = (const Unk_AnimStateSnapshot*)pInst->m_snapshot;
    if (pSnap->m_flags & (1ull << 33)) {
        Unk_Mat44 m = pSnap->sub_09d00e0();
        const __m128 zero = _mm_setzero_ps();
        __m128 v = _mm_blend_ps(zero, t, 7);
        t = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m),
                                  _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m.row[0].m),
                                             _mm_mul_ps(UnkV_Splat1(v), m.row[1].m))),
                       zero);
    }
    pOut->m_pos = t;
    pOut->m_rot = sqt.m_rot;
    return true;
}

// Linear position and slerped rotation; the weight is f2 for the channels 0x76655cc5 and
// 0xeb87513f (align), f1 otherwise.
// @func 0x009e5770
Locator Unk_14eb0f8::vf_20(const Locator& a, const Locator& b, float f0, float f1, float f2) const
{
    float w = (m_channelId == 0x76655cc5 || m_channelId == 0xeb87513f) ? f2 : f1;
    __m128 t = _mm_set1_ps(w);
    Locator r;
    r.m_pos = _mm_add_ps(a.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(b.m_pos.m, a.m_pos.m)));
    Unk_Vec4 rotA(a.m_rot);
    Unk_Vec4 rotB(b.m_rot);
    Unk_Vec4 vt(t);
    r.m_rot = sub_0cd19b0(rotA, rotB, vt);
    return r;
}

// @func 0x009e5830 sym=_ZN11Unk_14eb0f8D1Ev
// @func 0x009e5840 sym=_ZN11Unk_14eb0f8D0Ev
Unk_14eb0f8::~Unk_14eb0f8()
{
}

// @func 0x009e5860
Unk_AnimLocatorSample Unk_14eb130::vf_10() const
{
    return Unk_AnimLocatorSample();
}

// b when a.m_20 is set, else position lerp and rotation slerp from a to b by f2; the flag
// is always b's.
// @func 0x009e5d90
Unk_AnimLocatorSample Unk_14eb130::vf_20(const Unk_AnimLocatorSample& a, const Unk_AnimLocatorSample& b,
                                        float f0, float f1, float f2) const
{
    __m128 pos = b.m_loc.m_pos.m;
    __m128 rot = b.m_loc.m_rot.m;
    if (!a.m_20) {
        __m128 t = _mm_set1_ps(f2);
        Unk_Vec4 rotA(a.m_loc.m_rot);
        Unk_Vec4 rotB(rot);
        Unk_Vec4 vt(t);
        pos = _mm_add_ps(a.m_loc.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(pos, a.m_loc.m_pos.m)));
        rot = sub_0cd19b0(rotA, rotB, vt).m;
    }
    Unk_AnimLocatorSample r;
    r.m_loc.m_pos = pos;
    r.m_loc.m_rot = rot;
    r.m_20 = b.m_20;
    return r;
}
uint32_t sub_09e2d50(const Unk_AnimStateInstance*);
float sub_1085fb0(float,int,int);
namespace {
Locator compose1100(const Locator& a,const Locator& b)
{
    return Locator(a.m_pos.m+UnkQ_Rotate(a.m_rot.m,b.m_pos.m),UnkQ_Mul(a.m_rot.m,b.m_rot.m));
}
Locator relative1100(const Locator& a,const Locator& b)
{
    return Locator(UnkQ_InvRotate(a.m_rot.m,b.m_pos.m-a.m_pos.m),UnkQ_Mul(UnkQ_Conj(a.m_rot.m),b.m_rot.m));
}
}

// @func 0x009e4bd0
bool sub_09e4bd0(uint32_t,const Unk_9f99e0_Entry*,const Locator* start,BoundFrame* ref,
                    const Locator* entry,Locator* out,BoundFrame* newRef)
{
    auto origin=ref->GetLocatorWs().m_pos.m;
    auto direction=[origin](const Locator& loc) {
        auto d=_mm_blend_ps(loc.m_pos.m-origin,_mm_setzero_ps(),2);
        auto sq=UnkV_Dot3(d,d);
        return sq[0]>1e-30f ? d*UnkV_RsqrtNR(sq) : _mm_set_ps(0,1,0,0);
    };
    auto from=direction(*entry), to=direction(*start);
    float dot=UnkV_Dot3(from,to)[0];
    float angle=acosf(dot>1 ? 1 : (dot>-1 ? dot : -1));
    if (__builtin_signbit(from[2]*to[0]-from[0]*to[2])) angle=-angle;
    BoundFrame rotated(*ref);
    auto half=angle*0.5f;
    float s=sub_1085fb0(half,0,0);
    auto q=_mm_set_ps(sub_1085fb0(half,1,0),0,s,0);
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    rotated.sub_0a7c0a0(UnkQ_Mul(rotated.GetLocatorWs().m_rot.m,q));
    if (newRef) *newRef=rotated;
    if (out) *out=compose1100(rotated.m_loc,relative1100(ref->m_loc,*entry));
    return true;
}

// @func 0x009e5880
bool Unk_14eb130::vf_18(const Unk_AnimStateInstance* p,Unk_AnimLocatorSample* out) const
{
    if (!(((const uint8_t*)p)[0xf8]&8)) return false;
    auto sample=vf_10();
    auto d0=p->sub_09b6d40(0x76655cc5);
    auto d1=p->sub_09b6d40(sub_09e2d50(p));
    uint32_t ids[]={0x76655cc5,sub_09e2d50(p)};
    Unk_AnimJointSqt result[2];
    const_cast<Unk_AnimStateInstance*>(p)->sub_09b6a50(ids,2,(Unk_AnimEvalResult*)result,false,nullptr,false);
    Locator a(result[0].m_trans.m,result[0].m_rot.m);
    Locator b(result[1].m_trans.m,result[1].m_rot.m);
    Locator identity(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
    auto previousA=compose1100(a,relative1100(d0,identity));
    auto previousB=compose1100(b,relative1100(d1,identity));
    sample.m_loc=relative1100(compose1100(previousA,previousB),compose1100(a,b));
    sample.m_20=(p->m_174&1)!=0;
    *out=sample;
    return true;
}
