// t1ps4/src/game/ai/knowledge/influence.cpp (TU 253, 0x21f000..0x220335, 44 functions).
// Reconstruction by o55-gai-7.  Path from the assert in AiInfluenceVision::Update
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/influence.cpp').
//
// Influences: per-stimulus state kept by the NPC knowledge.  Each class holds a copy of its
// stimulus (vision, "inferred", noise; the stimulus types live in TU 255) at +0x20 and an
// acquisition value that rises towards 1 while the stimulus is perceived and falls back to 0.
// The base class (vtable 0x14961d0) has empty defaults and four pure slots; the three derived
// classes (vtables 0x1496248, 0x14962c0, 0x1496338) are constructed inline by knowledge.cpp.
// Layouts and slot roles: unk/game-ai.h.
//
// Names with image evidence: AiInfluenceVision and its Update (assert text and function name).
// The other classes and every slot keep placeholders.  The base-class defaults at the end of
// the TU (0x220290..0x2202d0) and the stimulus accessors (0x2202e0..0x220330) are inline
// virtuals the compiler emitted last; they are defined here in address order.
//
// UNRESOLVED: what the knowledge does with an influence (knowledge.cpp 0x21db70 / 0x21dca0 /
// 0x21dc00); the meaning of the vision-test kinds (stimulus +0x54) and of the second, unused
// argument (1 / 2) of the vision test 0x21f150; the roles of the noise settings words
// (+0x7c..+0x88 of the influence).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate
#include "unk/process.h"         // Process, Unk_ProcessFromHandle(NoMark), GetContextProcess
#include "unk/game-object.h"     // Character, sub_0866810
#include "unk/game-player.h"     // sub_0473060
#include "unk/gamelib-script.h"  // sub_0bebb00
#include "unk/startup.h"         // g_156a480
#include "unk/job.h"             // sub_0c84c70
#include "unk/game-ai.h"         // influences, stimuli, Unk_AiEntity, GetCombatParams, g_156feb0

#define INFLUENCE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/influence.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Process of a handle without the access hooks (liveness test only, inlined).
static inline Process* Unk_HandleProcessNoHooks(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return NULL;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != h.m_id)
        return NULL;
    return p;
}

// Frame time step: float +0x60 of g_156a480's target (not declared in unk/startup.h). [V]
static inline float Unk_FrameDt()
{
    return *(const float*)((const U8*)g_156a480 + 0x60);
}

// Clamp to [0, 1] as compiled: (0 <= x ? x : 0), then 1 when !(x <= 1).
static inline float Unk_Saturate(float x)
{
    float r = 0.0f <= x ? x : 0.0f;
    return x <= 1.0f ? r : 1.0f;
}

// Stimulus copies (every field but the vtable).
static inline void Unk_CopyVision(Unk_AiVisionStimulus* d, const Unk_AiVisionStimulus* s)
{
    d->field_08 = s->field_08;
    d->field_0c = s->field_0c;
    d->field_10 = s->field_10;
    d->field_20 = s->field_20;
    d->field_30 = s->field_30;
    d->field_40 = s->field_40;
    d->pad_44 = s->pad_44;
    d->field_48 = s->field_48;
    d->field_4c = s->field_4c;
    d->field_4d = s->field_4d;
    d->field_4e = s->field_4e;
    d->pad_4f = s->pad_4f;
    d->field_50 = s->field_50;
    d->field_54 = s->field_54;
    d->field_58 = s->field_58;
}

static inline void Unk_CopyInferred(Unk_AiInferredStimulus* d, const Unk_AiInferredStimulus* s)
{
    d->field_08 = s->field_08;
    d->field_0c = s->field_0c;
    d->field_10 = s->field_10;
    d->field_20 = s->field_20;
    d->field_24 = s->field_24;
    d->field_28 = s->field_28;
    d->field_2c = s->field_2c;
    d->field_30 = s->field_30;
    d->field_40 = s->field_40;
    d->field_50 = s->field_50;
    d->field_54 = s->field_54;
    d->field_58 = s->field_58;
    d->field_5c = s->field_5c;
    d->field_60 = s->field_60;
    d->field_70 = s->field_70;
    d->field_80 = s->field_80;
}

static inline void Unk_CopyNoise(Unk_AiNoiseEvent* d, const Unk_AiNoiseEvent* s)
{
    d->field_08 = s->field_08;
    d->field_0c = s->field_0c;
    d->field_10 = s->field_10;
    d->field_20 = s->field_20;
    d->field_30 = s->field_30;
    d->field_40 = s->field_40;
    d->field_50 = s->field_50;
    d->field_54 = s->field_54;
    d->field_58 = s->field_58;
    d->field_5c[0] = s->field_5c[0];
    d->field_5c[1] = s->field_5c[1];
    d->field_5c[2] = s->field_5c[2];
    d->field_5c[3] = s->field_5c[3];
    d->field_6c = s->field_6c;
    d->field_6d = s->field_6d;
}

// Noise settings words +0x60..+0x68 of the event, read as floats.
static inline float Unk_NoiseSetting(const Unk_AiNoiseEvent& e, int i)
{
    return *(const float*)&e.field_5c[i];
}

// @func 0x0021f000
void Unk_AiInfluence::vf_00()
{
}

// @func 0x0021f010
void Unk_AiInfluence::vf_08()
{
}

// @func 0x0021f020
void Unk_AiInfluence::Update(Character* pNpc)
{
}

// @func 0x0021f030
// Reset: no acquisition, a default stimulus, state 0.
void AiInfluenceVision::vf_00()
{
    field_80 = 0.0f;
    field_84 = 0.0f;
    field_88 = 0.0f;
    Unk_AiVisionStimulus stim;
    Unk_CopyVision(&m_stim, &stim);
    m_stim.field_58 = 0;
}

static void sub_021f150(Unk_AiVisionTest* pTest, Character* pNpc, const Unk_AiVisionStimulus* pStim,
                        I32 which);

// Kinds of the two tests from the stimulus (both -1 while vf_ce0 of the NPC is true), then the
// two tests.  Inlined in AiInfluenceVision::Update.
static inline void Unk_RunVisionTests(Character* pNpc, const Unk_AiVisionStimulus* pStim,
                                      Unk_AiVisionTest* pTests)
{
    const I32 kind = pStim->field_54;
    pTests[0].m_kind = 0;
    pTests[0].m_value = 0.0f;
    pTests[1].m_kind = 0;
    pTests[1].m_value = 0.0f;
    I32 kind0 = -1;
    I32 kind1 = -1;
    if (!UNK_VCALL(bool, pNpc, 0xce0)(pNpc)) {
        switch (kind) {
        case 2:
            kind0 = 1;
            kind1 = 1;
            break;
        case 1:
            kind0 = 1;
            kind1 = -1;
            break;
        case 0:
        default:
            break;
        }
    }
    pTests[0].m_kind = kind0;
    pTests[1].m_kind = kind1;
    sub_021f150(&pTests[0], pNpc, pStim, 1);
    sub_021f150(&pTests[1], pNpc, pStim, 2);
}

// @func 0x0021f0a0
void sub_021f0a0(Character* pNpc, const Unk_AiVisionStimulus* pStim, Unk_AiVisionTests* pOut)
{
    Unk_RunVisionTests(pNpc, pStim, pOut->m_tests);
}

// @func 0x0021f150
// One vision test: value from the settings curve at the distance to the seen position (or its
// constant), blended for stimuli with +0x50 == 1 by the distance (minus 1.5, over 5) between the
// NPC's target entity and the seen position when the source is that target; 100 for +0x50 == 0.
// Then a floor (settings +0x60) for a near-still player source and a factor (+0x64) for sources
// of type g_156feb0 with flag bit 1 at +0x494.  100000 without settings.  `which` is unused.
static void sub_021f150(Unk_AiVisionTest* pTest, Character* pNpc, const Unk_AiVisionStimulus* pStim,
                        I32 which)
{
    const Unk_AiVisionSettings* pSettings = NULL;
    void* pF18 = *(void**)((U8*)pNpc + 0xf18);
    if (pF18)
        pSettings = sub_01a43a0(pF18);
    // The stimulus is read before the settings are tested (0x21f18b).
    const bool full = pStim->field_50 == 1.0f;
    const Unk_AiVisionCurve* pCurve =
        pSettings ? (full ? &pSettings->field_38 : &pSettings->field_48) : NULL;
    if (!pSettings) {
        pTest->m_value = 100000.0f;
        return;
    }

    const Unk_Vec4 eye = UNK_VCALL(Unk_Vec4, pNpc, 0x7f0)(pNpc);
    const __m128 toSeen = _mm_sub_ps(pStim->field_10.m, eye.m);
    const float mode = pStim->field_50;
    float targetDist = 1000.0f;
    if (sub_009c740(pNpc)) {
        Unk_AiEntity* pTarget = sub_009c740(pNpc);
        Process* pSource = UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
        if (pSource) {
            pSource = UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
            Process* pTargetProc = Unk_ProcessFromHandle(pTarget->field_38.m_pRec, pTarget->field_38.m_id);
            if (pSource == pTargetProc) {
                const Unk_Vec4 targetPos = sub_020cc60(pTarget);
                const Unk_Vec4 p = sub_020b6c0(pTarget, targetPos);
                const Locator* pSpace = pNpc->m_boundFrame.GetParentSpace();
                __m128 seenWs = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, pStim->field_10.m), pSpace->m_pos.m);
                __m128 d = _mm_sub_ps(p.m, seenWs);
                float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) + -1.5f;
                targetDist = 0.0f > dist ? 0.0f : dist;
            }
        }
    }

    float value;
    if (pCurve->m_pCurve)
        value = sub_0866810(pCurve->m_pCurve, _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(toSeen, toSeen))));
    else
        value = pCurve->m_value;
    if (mode == 1.0f) {
        float t = targetDist / 5.0f;
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        value = (1.0f - t) * 0.01f + t * value;
    } else {
        value = mode == 0.0f ? 100.0f : value;
    }
    pTest->m_value = value;

    if (pStim->field_4d && UNK_VCALL(Process*, pStim, 0x08)((void*)pStim)) {
        Process* pSource = UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
        if (sub_0bebb00(*(void**)((U8*)pSource + 0x38), 0xa5a63e9b)) {
            U8* pPlayer = (U8*)UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
            if (sub_0473060(pPlayer + 0x2528)) {
                __m128 v = ((const Unk_Vec4*)(pPlayer + 0x230))->m;
                if (2.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, v)))) {
                    float floor = pSettings->field_60;
                    pTest->m_value = floor > pTest->m_value ? floor : pTest->m_value;
                }
            }
        }
    }
    if (UNK_VCALL(Process*, pStim, 0x08)((void*)pStim)) {
        Process* pSource = UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
        if (Unk_TypeRecordIsA(*(void**)((U8*)pSource + 0x38), g_156feb0)) {
            U8* p = (U8*)UNK_VCALL(Process*, pStim, 0x08)((void*)pStim);
            if (p[0x494] & 2)
                pTest->m_value = pSettings->field_64 * pTest->m_value;
        }
    }
}

// @func 0x0021f610
// Update: each test moves its acquisition (+0x84 / +0x88) by +-dt/value towards 1 (kind > 0) or
// 0, then the state (stimulus +0x58): 2 once the second is full, back to 1 / 0 when it drops to
// 0; 1 while the first is full.
void AiInfluenceVision::Update(Character* pNpc)
{
    sub_0228800(&m_stim);
    const float dt = Unk_FrameDt();
    Unk_AiVisionTest tests[2];
    Unk_RunVisionTests(pNpc, &m_stim, tests);

    float a0;
    if (tests[0].m_kind > 0)
        a0 = 0.0f >= tests[0].m_value ? 1.0f : Unk_Saturate(field_84 + 1.0f / tests[0].m_value * dt);
    else
        a0 = 0.0f >= tests[0].m_value ? 0.0f : Unk_Saturate(field_84 + -1.0f / tests[0].m_value * dt);
    field_84 = a0;
    float a1;
    if (tests[1].m_kind > 0)
        a1 = 0.0f >= tests[1].m_value ? 1.0f : Unk_Saturate(field_88 + 1.0f / tests[1].m_value * dt);
    else
        a1 = 0.0f >= tests[1].m_value ? 0.0f : Unk_Saturate(field_88 + -1.0f / tests[1].m_value * dt);
    field_88 = a1;

    switch (m_stim.field_58) {
    case 0:
    case 1:
        if (a1 == 1.0f)
            m_stim.field_58 = 2;
        else
            m_stim.field_58 = a0 == 1.0f ? 1 : 0;
        break;
    case 2:
        if (a1 == 0.0f)
            m_stim.field_58 = a0 == 1.0f ? 1 : 0;
        break;
    default:
        RECON_ASSERT(false, "!\"AiInfluenceVision::Update(): invalid acquired visibility!\"",
                     INFLUENCE_FILE, "Update", 0x11c);
        break;
    }
}

// @func 0x0021f8e0
// With `flag` and a stimulus of kind 0: resolve hObj (access hooks only) and answer false;
// otherwise true in state 2.
bool AiInfluenceVision::vf_40(Unk_ProcessHandle hObj, bool flag)
{
    if (flag && m_stim.field_54 == 0) {
        Unk_ProcessFromHandleNoMark(hObj.m_pRec, hObj.m_id);
        return false;
    }
    return m_stim.field_58 == 2;
}

// @func 0x0021f970
bool Unk_AiInfluence::vf_40(Unk_ProcessHandle hObj, bool flag)
{
    return true;
}

// @func 0x0021f980
// Stimuli flagged +0x4e lose their acquisition once the entity was last seen 0x97 frames ago.
void AiInfluenceVision::vf_50(const Unk_AiEntity* pEntity)
{
    if (!m_stim.field_4e)
        return;
    const Unk_AiFrame stamp = sub_020b3c0(pEntity, -1);
    if (sub_020c9f0(pEntity, stamp).m_value >= 0x97) {
        field_80 = 0.0f;
        field_84 = 0.0f;
        field_88 = 0.0f;
    }
}

// @func 0x0021f9f0
// Expired: the seen object is gone, or state 0 with no acquisition and a kind-0 stimulus.
bool AiInfluenceVision::vf_48() const
{
    if (!Unk_HandleProcessNoHooks(m_stim.field_30))
        return true;
    if (m_stim.field_58 != 0)
        return false;
    if (field_80 > 0.0f)
        return false;
    if (field_84 > 0.0f)
        return false;
    if (field_88 > 0.0f)
        return false;
    return m_stim.field_54 == 0;
}

// @func 0x0021fa60
bool AiInfluenceVision::vf_28(const Unk_AiStimulus* pStim) const
{
    const Unk_AiVisionStimulus* p = sub_0228390(pStim);
    if (!p)
        return false;
    return m_stim.field_30.m_pRec == p->field_30.m_pRec && m_stim.field_30.m_id == p->field_30.m_id;
}

// @func 0x0021faa0
void AiInfluenceVision::vf_38(void* pKnowledge)
{
    sub_021db70(pKnowledge, this);
}

// @func 0x0021fab0
// Copy the stimulus, keeping the state.
void AiInfluenceVision::vf_30(const Unk_AiStimulus* pStim)
{
    const Unk_AiVisionStimulus* p = sub_0228390(pStim);
    const U32 state = m_stim.field_58;
    Unk_CopyVision(&m_stim, p);
    m_stim.field_58 = state;
}

// @func 0x0021fb10
void AiInfluenceVision::vf_58()
{
}

// @func 0x0021fb20
void AiInfluenceVision::vf_60(void* p, U32 channel, I32 index)
{
}

// @func 0x0021fb30
void Unk_AiInfluenceInferred::vf_00()
{
    field_b0 = 0.0f;
    Unk_AiInferredStimulus stim;
    Unk_CopyInferred(&m_stim, &stim);
}

// @func 0x0021fbf0
// Toggles the acquisition between 0 and 1 every update.
void Unk_AiInfluenceInferred::Update(Character* pNpc)
{
    field_b0 = field_b0 == 0.0f ? 1.0f : 0.0f;
}

// @func 0x0021fc20
bool Unk_AiInfluenceInferred::vf_48() const
{
    if (!Unk_HandleProcessNoHooks(m_stim.field_10) && m_stim.field_20 != 7)
        return true;
    return field_b0 == 0.0f;
}

// @func 0x0021fc60
bool Unk_AiInfluenceInferred::vf_28(const Unk_AiStimulus* pStim) const
{
    const Unk_AiInferredStimulus* p = sub_0228860(pStim);
    if (!p)
        return false;
    if (m_stim.field_10.m_pRec != p->field_10.m_pRec || m_stim.field_10.m_id != p->field_10.m_id)
        return false;
    return m_stim.field_70.m_pRec == p->field_70.m_pRec && m_stim.field_70.m_id == p->field_70.m_id;
}

// @func 0x0021fcc0
void Unk_AiInfluenceInferred::vf_38(void* pKnowledge)
{
    sub_021dca0(pKnowledge, this);
}

// @func 0x0021fcd0
void Unk_AiInfluenceInferred::vf_30(const Unk_AiStimulus* pStim)
{
    const Unk_AiInferredStimulus* p = sub_0228860(pStim);
    Unk_CopyInferred(&m_stim, p);
    field_b0 = 0.0f;
}

// @func 0x0021fd80
void Unk_AiInfluenceInferred::vf_58()
{
}

// @func 0x0021fd90
// Debug line.  The id text is the string of sub_01062e0(kind), which the release build prints
// as "" (the call stays, its result is unused).
void Unk_AiInfluenceInferred::vf_60(void* p, U32 channel, I32 index)
{
    const char* pSeenName = "<none>";
    Process* pSeen = Unk_ProcessFromHandle(m_stim.field_10.m_pRec, m_stim.field_10.m_id);
    if (pSeen)
        pSeenName = pSeen->vf_30();
    const double acq = field_b0;
    sub_01062e0(m_stim.field_20);
    sub_0c84c70(channel, "%i: Inferred: Acq=%.2f SeenObj=%s Id=%s\n", index, acq, pSeenName, "");
}

// @func 0x0021fe70
void Unk_AiInfluenceNoise::vf_00()
{
    field_a0 = 0.0f;
    field_94.m_value = (I32)0xc0000000;
    field_98 = (I32)0xc0000000;
    field_9c = (I32)0xc0000000;
    field_a4 = -1;
    field_a8 = -1;
    field_ac = 0;
}

// @func 0x0021feb0
bool Unk_AiInfluenceNoise::vf_28(const Unk_AiStimulus* pStim) const
{
    const Unk_AiNoiseEvent* p = sub_0228b00(pStim);
    if (!p)
        return false;
    if (m_stim.field_30.m_pRec != p->field_30.m_pRec || m_stim.field_30.m_id != p->field_30.m_id)
        return false;
    return m_stim.field_58 == p->field_58;
}

// @func 0x0021ff00
bool Unk_AiInfluenceNoise::vf_40(Unk_ProcessHandle hObj, bool flag)
{
    return field_a0 >= 1.0f;
}

// @func 0x0021ff20
bool Unk_AiInfluenceNoise::vf_48() const
{
    if (0.0f >= field_a0)
        return true;
    if (!m_stim.field_6d)
        return false;
    return Unk_HandleProcessNoHooks(m_stim.field_30) == NULL;
}

// @func 0x0021ff60
void Unk_AiInfluenceNoise::vf_38(void* pKnowledge)
{
    sub_021dc00(pKnowledge, this);
}

// @func 0x0021ff70
// Copy the noise and stamp the frame; with +0xac set, refresh +0x9c from the context process
// clock once the noise's own frame (slot +0x40) is 0x96 frames past it.
void Unk_AiInfluenceNoise::vf_30(const Unk_AiStimulus* pStim)
{
    const Unk_AiNoiseEvent* p = sub_0228b00(pStim);
    Unk_CopyNoise(&m_stim, p);
    field_94 = sub_020ae90();
    if (field_ac != 0) {
        const Unk_AiFrame f = UNK_VCALL(Unk_AiFrame, &m_stim, 0x40)(&m_stim);
        if (f.m_value - field_9c >= 0x96) {
            field_9c = *(const I32*)(*(const U8* const*)((const U8*)GetContextProcess() + 0xb0) + 0x10);
            field_ac = 0;
        }
    }
}

// @func 0x00220040
// Acquisition (+0xa0): while a newer copy than the last step exists it rises by dt / time, the
// time blended by the NPC's distance to the noise (5..10) between the settings +0x80 and +0x84
// (0.01 for NPCs whose combat params set +0x17); 300 frames after the last copy it falls by
// dt / (+0x88).  Reset to 0 when the copy is in the past and the noise word +0x7c is <= 1.
void Unk_AiInfluenceNoise::Update(Character* pNpc)
{
    const I32 copyFrame = field_94.m_value;
    const I32 stepFrame = field_98;
    const I32 now = g_156a480->field_58;
    const float dt = Unk_FrameDt();
    float time;
    if (Unk_NoiseSetting(m_stim, 2) > 0.0f) {
        const Locator loc = pNpc->m_boundFrame.GetLocatorWs();
        __m128 d = _mm_sub_ps(m_stim.field_10.m, loc.m_pos.m);
        float t = (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) + -5.0f) / 5.0f;
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        time = t * Unk_NoiseSetting(m_stim, 1) + (1.0f - t) * Unk_NoiseSetting(m_stim, 2);
    } else {
        time = Unk_NoiseSetting(m_stim, 1);
    }
    if (GetCombatParams(pNpc)->field_17)
        time = 0.01f;

    I32 last = copyFrame;
    if (copyFrame > stepFrame) {
        field_a0 = 0.0f >= time ? 1.0f : Unk_Saturate(1.0f / time * dt + field_a0);
        field_98 = now;
        last = field_94.m_value;
    } else if (field_94.m_value + 300 < now) {
        const float fall = Unk_NoiseSetting(m_stim, 3);
        field_a0 = 0.0f >= fall ? 0.0f : Unk_Saturate(-1.0f / fall * dt + field_a0);
        field_98 = now;
        last = field_94.m_value;
    }
    if (now > last && m_stim.field_5c[0] <= 1)
        field_a0 = 0.0f;
}

// @func 0x00220270
void Unk_AiInfluenceNoise::vf_58()
{
}

// @func 0x00220280
void Unk_AiInfluenceNoise::vf_60(void* p, U32 channel, I32 index)
{
}

// @func 0x00220290
bool Unk_AiInfluence::vf_28(const Unk_AiStimulus* pStim) const
{
    return false;
}

// @func 0x002202a0
void Unk_AiInfluence::vf_30(const Unk_AiStimulus* pStim)
{
}

// @func 0x002202b0
void Unk_AiInfluence::vf_50(const Unk_AiEntity* pEntity)
{
}

// @func 0x002202c0
void Unk_AiInfluence::vf_58()
{
}

// @func 0x002202d0
void Unk_AiInfluence::vf_60(void* p, U32 channel, I32 index)
{
}

// @func 0x002202e0
void* AiInfluenceVision::vf_18()
{
    return &m_stim;
}

// @func 0x002202f0
const void* AiInfluenceVision::vf_20() const
{
    return &m_stim;
}

// @func 0x00220300
void* Unk_AiInfluenceInferred::vf_18()
{
    return &m_stim;
}

// @func 0x00220310
const void* Unk_AiInfluenceInferred::vf_20() const
{
    return &m_stim;
}

// @func 0x00220320
void* Unk_AiInfluenceNoise::vf_18()
{
    return &m_stim;
}

// @func 0x00220330
const void* Unk_AiInfluenceNoise::vf_20() const
{
    return &m_stim;
}
