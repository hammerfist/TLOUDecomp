// shared/src/ndlib/anim/anim-util.cpp (TU 1100, 0x9e3ed0..0x9e5e1c, 29 functions; 23 here).
// Reconstruction by o55-ndanim-9.  Path from the assert strings of
// ComputePhaseToTravelDistance ('distance < 1000.0f').
//
// Anim utilities: the blended align locator of a state layer (sub_09e42e0 / sub_09e4350 with
// the blender class Unk_14eb130), a second blender class Unk_14eb0f8 for a named channel,
// horizontal travel between two phases of the align channel, rebinding instance frames to
// world space, anim-track lookups, and a joint rotation update.  Types in unk/anim-layer.h.
//
// Not reconstructed (left out, claims released): ComputePhaseToTravelDistance 0x9e40b0,
// ComputePhaseToMatchDistance 0x9e4600, sub_09e48f0, sub_09e4bd0, GetPhaseForAlignPosition
// 0x9e50c0 (phase searches over the align channel), and Unk_14eb130::vf_18 0x9e5880 (1294 bytes).
#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"      // UnkV_*, sub_0cd19b0
#include "unk/bound-frame.h"   // Locator, BoundFrame, Unk_Binding, UnkQ_Mul
#include "unk/gamelib-anim.h"  // sub_09fa7c0
#include "unk/anim-layer.h"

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
