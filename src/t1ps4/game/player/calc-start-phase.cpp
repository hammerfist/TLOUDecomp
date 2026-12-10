// t1ps4/src/game/player/calc-start-phase.cpp (TU 499, 0x4d0a20..0x4d1ad5, 11 functions).
// Reconstruction by o55-gply-1.  Path from the assert __FILE__ string in GetStartPhase.
//
// Start phase of an animation (or of an anim state tree) for the player: the phase at which
// the two foot channels of the animation best match the player's current foot positions.
//   * GetStartPhase (0x4d0a20): samples the translation of both foot channels over a sample
//     range into two arrays of at most kMaxNumSamples (250) entries and hands them to
//     sub_04d0cd0.
//   * sub_04d0cd0: for each sample i, the segment (i-1 .. i) is projected onto the player's
//     feet (t from the change of the two distances, clamped to [0, 1]); the sample with the
//     smallest sum of squared distances gives the phase, clamped to [phaseLo, phaseHi].
//   * sub_04d1110 (script natives calc-start-phase / -max-frames / -range): one animation by
//     name, from the player's anim control.
//   * sub_04d1390 (script native calc-start-phase-max-frames-tree): an anim state snapshot;
//     the samples are collected by walking the snapshot node tree (sub_04d19c0) with a
//     visitor object (vtable 0x14bb300, 5 slots) that samples leaf animations and lerps
//     blend nodes.
// Both script entry points wrap the result with fmodf(phase, 1).
//
// Foot channel ids 0x2195b1f1 (first argument of GetStartPhase: 'pChanLeft' [N]) and
// 0x14643f16; attach points 0x63470530 / 0x56b68bd7 of the player give the foot positions,
// brought into the player's frame (inverse rotation by the player's locator).  The string
// ids are not resolved.
//
// Names with evidence: GetStartPhase (string-evidence, __FUNCTION__ in its asserts),
// kMaxNumSamples, lastSample, pChanLeft/pChanRight, m_numSamples (assert texts).  Other
// names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, BoundFrame, UnkQ_InvRotate
#include "unk/script.h"        // EvalEx, Unk_ScriptValue
#include "unk/startup.h"       // sub_0c84610, sub_0c84a70 (msg.cpp)
#include "unk/game-object.h"   // Character, sub_07dcc00
#include "unk/gamelib-script.h"   // sub_07e05f0, sub_0a053b0
#include "unk/game-ai.h"       // GetPlayer
#include "unk/anim-layer.h"

#define CALC_START_PHASE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/calc-start-phase.cpp"

enum { kMaxNumSamples = 250 };   // [N] assert 'lastSample < kMaxNumSamples', value [V 0x4d0a91]

// Sample range [m_start, m_end), passed by value in one register (start low, end high).
// [V 0x4d0aed..0x4d0b56]  File-local.
struct Unk_SampleRange
{
    int32_t m_start;
    int32_t m_end;
};

// Result of the snapshot tree walk: one translation per sample.  0xfb0 bytes [V 0x4d1a8d copy
// of 0xfa0 bytes from +0x10].  File-local.
struct Unk_FootSamples
{
    bool   m_valid;                      // +0x00 [V]
    Unk_Vec4 m_samples[kMaxNumSamples];  // +0x10 [V] (copies: m_valid, then one memcpy of the array [V 0x4d1a99])

    Unk_FootSamples() : m_valid(false) {}
};

// Tree-walk visitor (vtable 0x14bb300, address point 0x14bb310, 5 slots; no RTTI).  Built on
// the stack by sub_04d1390 only.  Same shape as Unk_14eb068 in anim-layer.h.  File-local.
class Unk_14bb300
{
public:
    Unk_14bb300(uint32_t channelId, Unk_SampleRange range, const Unk_AnimStateDesc* pDesc)
        : m_count(0), m_channelId(channelId), m_range(range), m_pDesc(pDesc) {}

    virtual ~Unk_14bb300();                                                        // 0x4d1700 / D0 0x4d1710
    virtual Unk_FootSamples vf_10() const;                                         // 0x4d1720
    virtual bool vf_18(Unk_AnimSnapshotNode* pNode, Unk_FootSamples* pOut);        // 0x4d1730
    virtual Unk_FootSamples vf_20(const Unk_FootSamples& a, const Unk_FootSamples& b,
                                  const Unk_AnimSnapshotNodeBlend* pNode, bool flip); // 0x4d17e0

    int32_t                  m_count;       // +0x08 [V] nodes visited (incremented by sub_04d19c0)
    uint32_t                 m_channelId;   // +0x0c [V] foot channel
    Unk_SampleRange          m_range;       // +0x10 [V]
    const Unk_AnimStateDesc* m_pDesc;       // +0x18 [V] first argument of the blend lambda
};

float           sub_04d0cd0(const Unk_Vec4* pLeft, const Unk_Vec4* pRight, int32_t numSamples,
                            Unk_SampleRange range, __m128 leftPos, __m128 rightPos,
                            float phaseLo, float phaseHi);
Unk_FootSamples sub_04d19c0(Unk_14bb300* pVisitor, Unk_AnimStateSnapshot* pSnap, uint32_t nodeIndex);

// Length of a vector (w ignored), 0 below FLT_MIN squared.
static inline float Unk_Length3(__m128 d)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// @func 0x004d0a20
float GetStartPhase(const Unk_AnimChannel* pChanLeft, const Unk_AnimChannel* pChanRight,
                    Unk_Vec4 leftPos, Unk_Vec4 rightPos, float phaseLo, float phaseHi,
                    int32_t maxSamples)
{
    Unk_Vec4 left[kMaxNumSamples];
    Unk_Vec4 right[kMaxNumSamples];

    int32_t numSamples  = pChanLeft->m_numSamples;
    float   fNumSamples = (float)numSamples;
    int32_t firstSample = (int32_t)(fNumSamples * phaseLo);
    int32_t lastSample  = (int32_t)(fNumSamples * phaseHi) + 1;
    if (numSamples <= lastSample)
        lastSample = numSamples;
    if (lastSample > maxSamples)
        lastSample = maxSamples;

    RECON_ASSERT(lastSample < kMaxNumSamples, "lastSample < kMaxNumSamples", CALC_START_PHASE_FILE,
                 "GetStartPhase", 0xa9);
    RECON_ASSERT(pChanLeft->m_numSamples == pChanRight->m_numSamples,
                 "pChanLeft->m_numSamples == pChanRight->m_numSamples", CALC_START_PHASE_FILE,
                 "GetStartPhase", 0xaa);

    Unk_SampleRange range;
    range.m_start = firstSample;
    range.m_end   = lastSample;
    float maxPhase = (float)lastSample / fNumSamples;

    for (int32_t i = firstSample; i < lastSample; i++) {
        Unk_AnimJointXform xf;
        sub_09f27d0((void*)pChanLeft, (uint16_t)i, &xf);
        left[i] = xf.m_trans;
    }
    for (int32_t i = firstSample; i < lastSample; i++) {
        Unk_AnimJointXform xf;
        sub_09f27d0((void*)pChanRight, (uint16_t)i, &xf);
        right[i] = xf.m_trans;
    }

    return sub_04d0cd0(left, right, pChanLeft->m_numSamples, range, leftPos.m, rightPos.m,
                       phaseLo, maxPhase);
}

// @func 0x004d0cd0
// Best phase for the sampled foot positions.  The "previous" sample of the first sample in
// the range is numSamples - 1 (not start - 1), and sample 0 pairs with phase 1 and the
// previous index numSamples - 2: both as in the machine code.
float sub_04d0cd0(const Unk_Vec4* pLeft, const Unk_Vec4* pRight, int32_t numSamples,
                  Unk_SampleRange range, __m128 leftPos, __m128 rightPos,
                  float phaseLo, float phaseHi)
{
    float  dist[kMaxNumSamples];
    __m128 t[kMaxNumSamples];
    float  result = 0.0f;

    int32_t prev = numSamples - 1;
    for (int32_t i = range.m_start; i < range.m_end; i++) {
        __m128 a1 = pLeft[i].m;
        __m128 a0 = pLeft[prev].m;
        __m128 b0 = pRight[prev].m;
        __m128 b1 = pRight[i].m;

        float lenA1 = Unk_Length3(_mm_sub_ps(a1, leftPos));
        float lenA0 = Unk_Length3(_mm_sub_ps(a0, leftPos));
        float lenB0 = Unk_Length3(_mm_sub_ps(b0, rightPos));
        float lenB1 = Unk_Length3(_mm_sub_ps(b1, rightPos));

        float dA = lenA1 - lenA0;
        float dB = lenB1 - lenB0;
        float s  = -(lenA0 * dA + lenB0 * dB) / (dA * dA + dB * dB);
        float c  = (0.0f <= s) ? s : 0.0f;
        s        = (s <= 1.0f) ? c : 1.0f;

        __m128 tv = _mm_set1_ps(s);
        t[i] = tv;

        __m128 r = _mm_sub_ps(rightPos, _mm_add_ps(b0, _mm_mul_ps(_mm_sub_ps(b1, b0), tv)));
        __m128 l = _mm_sub_ps(leftPos, _mm_add_ps(a0, _mm_mul_ps(_mm_sub_ps(a1, a0), tv)));
        float lenR = Unk_Length3(r);
        float lenL = Unk_Length3(l);
        dist[i] = lenL * lenL + lenR * lenR;

        prev = i;
    }

    float fLast = (float)(numSamples - 1);
    float best  = 10000.0f;
    for (int32_t i = range.m_start; i < range.m_end; i++) {
        if (dist[i] < best) {
            float   phase   = 1.0f;
            int32_t prevIdx = numSamples - 2;
            if (i != 0) {
                phase   = (float)i / fLast;
                prevIdx = i - 1;
            }
            float tt = _mm_cvtss_f32(t[i]);
            result   = phase * tt + ((float)prevIdx / fLast) * (1.0f - tt);
            best     = dist[i];
        }
    }

    result = (result > phaseLo) ? result : phaseLo;
    return (result < phaseHi) ? result : phaseHi;
}

// @func 0x004d1100
// UNRESOLVED: returns 0; no callers and no table references found, arguments unknown.
int32_t sub_04d1100()
{
    return 0;
}

// @func 0x004d1110
// Start phase of the animation animId of player playerIndex.  maxFrames < 0: the clip's
// frame count; else maxFrames converted to samples (/ clip +0x2c / 30).
float sub_04d1110(int32_t playerIndex, uint32_t animId, int32_t maxFrames, float phaseLo, float phaseHi)
{
    Character* pPlayer = GetPlayer(playerIndex);
    Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00(pPlayer), animId);
    if (!pAnim)
        return phaseLo;

    const Unk_AnimChannel* pChanLeft = (const Unk_AnimChannel*)sub_09f2960(pAnim, 0x2195b1f1);
    const Unk_AnimChannel* pChanRight = (const Unk_AnimChannel*)sub_09f2960(pAnim, 0x14643f16);
    if (!pChanLeft || !pChanRight) {
        sub_0c84610(6);
        sub_0c84a70("Animation %s missing left and right foot channels!  Please correct!\n", "");
        return phaseLo;
    }

    Unk_AttachIndex index(0xff);
    sub_0a053b0(sub_07e05f0(pPlayer), &index, 0x63470530);
    Locator footA = GetLocator(sub_07e05f0(pPlayer), index);
    sub_0a053b0(sub_07e05f0(pPlayer), &index, 0x56b68bd7);
    Locator footB = GetLocator(sub_07e05f0(pPlayer), index);
    Locator loc = pPlayer->m_boundFrame.GetLocatorWs();

    Unk_Vec4 leftPos  = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(footA.m_pos.m, loc.m_pos.m));
    Unk_Vec4 rightPos = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(footB.m_pos.m, loc.m_pos.m));

    int32_t maxSamples;
    if (maxFrames < 0)
        maxSamples = pAnim->field_28->field_22;
    else
        maxSamples = (int32_t)((float)maxFrames * (1.0f / pAnim->field_28->field_2c) / 30.0f);

    return fmodf(GetStartPhase(pChanLeft, pChanRight, leftPos, rightPos, phaseLo, phaseHi, maxSamples),
                 1.0f);
}

// @func 0x004d1390
// Start phase of an anim state snapshot of player playerIndex: the foot channels are taken
// from the tree walk (the two channels are swapped when sub_09cf400 reports true).
float sub_04d1390(int32_t playerIndex, Unk_AnimStateSnapshot* pSnap, const Unk_AnimStateDesc* pDesc,
                  int32_t maxFrames, float phaseLo, float phaseHi)
{
    Character* pPlayer = GetPlayer(playerIndex);
    Unk_9f99e0_Entry* pAnim = sub_09d7100(pSnap->m_animKey.m_a, pSnap->m_animKey.m_b,
                                          pSnap->m_animKey.m_name, true);
    const Unk_AnimChannel* pChan = (const Unk_AnimChannel*)sub_09f2960(pAnim, 0x2195b1f1);
    if (!pChan)
        return phaseLo;

    float fNumSamples = (float)pChan->m_numSamples;
    Unk_SampleRange range;
    range.m_start = (int32_t)(fNumSamples * phaseLo);
    int32_t lastSample = (int32_t)(fNumSamples * phaseHi) + 1;
    if (pChan->m_numSamples <= lastSample)
        lastSample = pChan->m_numSamples;
    if (lastSample > maxFrames)
        lastSample = maxFrames;
    range.m_end = lastSample;

    // Description handed to sub_09cf400: the caller's first 0x18 bytes, then three constant
    // words (+0x18 0x240, +0x1c 0xa0, +0x20 0x360) [V 0x4d1430..0x4d1476]; +0x24.. not written.
    Unk_AnimStateDesc desc;
    desc.m_00   = pDesc->m_00;
    desc.pad_08 = pDesc->pad_08;
    desc.m_10   = pDesc->m_10;
    uint32_t* pWords = (uint32_t*)desc.pad_18;
    pWords[0] = 0x240;
    pWords[1] = 0xa0;
    pWords[2] = 0x360;
    bool swap = pSnap->sub_09cf400(&desc);

    Unk_14bb300 visitorB(swap ? 0x2195b1f1 : 0x14643f16, range, pDesc);
    Unk_FootSamples samplesB = sub_04d19c0(&visitorB, pSnap, pSnap->m_rootIndex);
    Unk_14bb300 visitorA(swap ? 0x14643f16 : 0x2195b1f1, range, pDesc);
    Unk_FootSamples samplesA = sub_04d19c0(&visitorA, pSnap, pSnap->m_rootIndex);

    if (!samplesB.m_valid || !samplesA.m_valid) {
        sub_0c84610(6);
        sub_0c84a70("State %s missing left and right foot channels!  Please correct!\n", pSnap->m_00);
        return phaseLo;
    }

    Unk_AttachIndex index(0xff);
    sub_0a053b0(sub_07e05f0(pPlayer), &index, 0x63470530);
    Locator footA = GetLocator(sub_07e05f0(pPlayer), index);
    sub_0a053b0(sub_07e05f0(pPlayer), &index, 0x56b68bd7);
    Locator footB = GetLocator(sub_07e05f0(pPlayer), index);
    Locator loc = pPlayer->m_boundFrame.GetLocatorWs();

    __m128 leftPos  = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(footA.m_pos.m, loc.m_pos.m));
    __m128 rightPos = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(footB.m_pos.m, loc.m_pos.m));

    return fmodf(sub_04d0cd0(samplesA.m_samples, samplesB.m_samples, pChan->m_numSamples, range,
                             leftPos, rightPos, phaseLo, phaseHi),
                 1.0f);
}

// Empty; the deleting destructor tail-calls operator delete.
// @func 0x004d1700 sym=_ZN11Unk_14bb300D2Ev
// @func 0x004d1710 sym=_ZN11Unk_14bb300D0Ev
Unk_14bb300::~Unk_14bb300()
{
}

// @func 0x004d1720
// Default value: no samples.
Unk_FootSamples Unk_14bb300::vf_10() const
{
    return Unk_FootSamples();
}

// @func 0x004d1730
// Leaf node: samples the visitor's channel of the node's animation over the range.  Always
// returns true; pOut->m_valid tells whether the channel was found.
bool Unk_14bb300::vf_18(Unk_AnimSnapshotNode* pNode, Unk_FootSamples* pOut)
{
    pOut->m_valid = false;
    Unk_9d96f0_Node* pAnimNode = (Unk_9d96f0_Node*)sub_09d96f0(pNode);
    if (pAnimNode && pAnimNode->m_pAnim) {
        const Unk_AnimChannel* pChan = (const Unk_AnimChannel*)sub_09f2960(pAnimNode->m_pAnim, m_channelId);
        if (pChan) {
            Unk_SampleRange range = m_range;
            for (int32_t i = range.m_start; i < range.m_end; i++) {
                Unk_AnimJointXform xf;
                sub_09f27d0((void*)pChan, (uint16_t)i, &xf);
                pOut->m_samples[i] = xf.m_trans;
            }
            pOut->m_valid = true;
        }
    }
    return true;
}

// @func 0x004d17e0
// Blend node: a when either input is empty or the node has flag 0x04; otherwise the blend
// value (lambda, script id 0xcdfc7f1b, args: desc, 0, flip; or the node's constant) selects
// a (<= 0), b (>= 1) or the per-sample lerp.
Unk_FootSamples Unk_14bb300::vf_20(const Unk_FootSamples& a, const Unk_FootSamples& b,
                                   const Unk_AnimSnapshotNodeBlend* pNode, bool flip)
{
    Unk_FootSamples out;   // built in the return slot [V 0x4d18f1]
    if (a.m_valid && b.m_valid && !(pNode->m_flags & 4)) {
        float blend;
        const Unk_ScriptLambda* pLambda = pNode->m_pBlendLambda;
        if (pLambda) {
            Unk_ScriptValue argv[3];
            argv[0].m_ptr = (void*)m_pDesc;
            argv[1].m_u64 = 0;
            argv[1].m_i32 = 0;   // INFERRED member: a 64-bit then a 32-bit zero store [V 0x4d1832]
            argv[2].m_u64 = flip;
            uint32_t id = ((const uint32_t*)pLambda)[6];
            if (id == 0 || id == 0xcdfc7f1b) {
                blend = EvalEx(pLambda, 3, argv).m_float;
            } else {
                // Inlined ScriptManager::Eval (script-manager.h line 0x22c).
                RECON_ASSERTF(false, "false", "../../shared/src\\ndlib/script/script-manager.h", "Eval", 0x22c,
                              "Script ID mismatch ( desired: '%s' / actual: '%s' )", "", "");
                blend = 0.0f;
            }
        } else {
            blend = pNode->m_blend;
        }

        if (0.0f >= blend) {
            out = a;
        } else if (blend >= 1.0f) {
            out = b;
        } else {
            __m128 bv = _mm_set1_ps(blend);
            for (int32_t i = m_range.m_start; i < m_range.m_end; i++)
                out.m_samples[i] = _mm_add_ps(a.m_samples[i].m,
                                              _mm_mul_ps(bv, _mm_sub_ps(b.m_samples[i].m, a.m_samples[i].m)));
            out.m_valid = true;
        }
    } else {
        out = a;
    }
    return out;
}

// @func 0x004d19c0
// Walks the snapshot node tree from nodeIndex: blend nodes recurse into both children (only
// the first with flag 0x04) and combine them with slot 0x20; other nodes go to slot 0x18,
// falling back to slot 0x10 when it returns false.
Unk_FootSamples sub_04d19c0(Unk_14bb300* pVisitor, Unk_AnimStateSnapshot* pSnap, uint32_t nodeIndex)
{
    Unk_AnimSnapshotNode* pNode = pSnap->GetNodeByIndex(nodeIndex);
    pVisitor->m_count++;
    Unk_AnimSnapshotNodeBlend* pBlend = sub_09c9b40(pNode);
    if (pBlend) {
        if (pBlend->m_flags & 4)
            return sub_04d19c0(pVisitor, pSnap, pBlend->m_childA);
        Unk_FootSamples a = sub_04d19c0(pVisitor, pSnap, pBlend->m_childA);
        Unk_FootSamples b = sub_04d19c0(pVisitor, pSnap, pBlend->m_childB);
        return pVisitor->vf_20(a, b, pBlend, pSnap->m_flip);
    }
    Unk_FootSamples leaf;
    if (pVisitor->vf_18(pNode, &leaf))
        return leaf;
    return pVisitor->vf_10();
}
