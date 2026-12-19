// shared/src/ndlib/anim/anim-action.cpp (TU 1080, 0x9c7c30..0x9c9597, 29 functions).
// Reconstruction by o55-ndanim-3.  Path from the assert strings.
//
// AnimAction (unk/anim-layer.h): a request to play an animation or a state on one layer of an
// anim control (looked up by m_layerId), and the tracking of that request: Update copies the
// layer's status of the instance, CheckFinishCondition decides from m_finishCondition when
// the action is done (m_1c = 2).  Unk_AnimActionEx adds a follow-up fade into the transition's
// destination state once its phase reaches m_94.
//
// Names with image evidence (assert function names): AnimAction, Request, FadeToAnim, Update,
// CheckFinishCondition, GetTransitionDestInstance (inlined in many functions, lines 0x168
// non-const / 0x175 const), GetPhaseAnimNameId, GetAnimPhase, GetMayaMaxFrame, GetAnimFrame;
// m_layerId and INVALID_STRING_ID from 'm_layerId != INVALID_STRING_ID'.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_ACTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-action.cpp"

static_assert(sizeof(AnimAction) == 0x20, "size");
static_assert(offsetof(Unk_AnimActionEx, m_apRef) == 0x30, "layout");
static_assert(offsetof(Unk_AnimActionEx, m_94) == 0x94, "layout");
static_assert(offsetof(Unk_AnimActionEx, m_9c) == 0x9c, "layout");
static_assert(offsetof(Unk_AnimFadeParams, m_60) == 0x60, "layout");
static_assert(offsetof(Unk_AnimFadeParams, m_a0) == 0xa0, "layout");
static_assert(offsetof(Unk_AnimFadeParams, m_c8) == 0xc8, "layout");
static_assert(offsetof(Unk_AnimSimplePlayParams, m_apRef) == 0x20, "layout");
static_assert(offsetof(Unk_AnimSimplePlayParams, m_80) == 0x80, "layout");
static_assert(sizeof(Unk_AnimSimplePlayParams) == 0x90, "size");

// Layer of the default AnimAction() (also Unk_AnimActionEx) [V 0x9c7ec7].
enum { kAnimActionDefaultLayer = 0x7339d08c };

// @func 0x009c7c30 sym=_ZL11sub_09c7c30PcmPKcz
// @func 0x009c7cf0 sym=_ZL11sub_09c7cf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c7c30, sub_09c7cf0)

// @func 0x009c7e10 sym=_ZN10AnimActionC2Ej
AnimAction::AnimAction(uint32_t layerId)
    : m_layerId(layerId), m_instanceId(g_1156a40)
{
    RECON_ASSERT(m_layerId != 0, "m_layerId != INVALID_STRING_ID", ANIM_ACTION_FILE, "AnimAction", 0x11);
    Reset();
}

// @func 0x009c7e90
void AnimAction::Reset()
{
    m_00              = false;
    m_name            = 0;
    m_instanceId      = g_1156a40;
    m_status          = 1;
    m_prevStatus      = 1;
    m_14              = 0.0f;
    m_1c              = 0;
    m_finishCondition = 1;
}

// @func 0x009c7ec0 sym=_ZN10AnimActionC2Ev
// INFERRED: the constructor above with the constant layer (its assert folds away).
AnimAction::AnimAction()
    : m_layerId(kAnimActionDefaultLayer), m_instanceId(g_1156a40)
{
    RECON_ASSERT(m_layerId != 0, "m_layerId != INVALID_STRING_ID", ANIM_ACTION_FILE, "AnimAction", 0x11);
    Reset();
}

// @func 0x009c7f00
bool AnimAction::Request(void* pAnimControl, uint32_t name, uint32_t finishCondition,
                         const BoundFrame* pApRef, float f)
{
    Reset();
    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "Request", 0x2d);
    m_name            = name;
    m_finishCondition = finishCondition;
    m_instanceId      = sub_09cd8e0(pLayer, name, pApRef, f);
    uint8_t status = sub_09cdde0(pLayer, m_instanceId);
    m_status     = status;
    m_prevStatus = status;
    m_1c         = 1;
    return sub_09ccfd0(pLayer, name);
}

// @func 0x009c7ff0
// Fades the state layer to `name` with explicit parameters.
void AnimAction::sub_09c7ff0(void* pAnimControl, uint32_t name, const Unk_AnimFadeParams* pParams,
                             uint32_t finishCondition)
{
    Reset();
    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);
    if (!pLayer)
        return;
    sub_09ce110(pLayer, 2);
    m_00              = true;
    m_name            = name;
    m_finishCondition = finishCondition;
    m_instanceId      = sub_09cd0d0(pLayer, name, pParams);
    sub_09c80b0(pLayer);
}

// @func 0x009c80b0
// Status of the requested instance (4 and m_1c = 3 when the layer refused it).
void AnimAction::sub_09c80b0(Unk_AnimStateLayer* pLayer)
{
    uint8_t  status;
    uint32_t state;
    if (g_1156a40 == m_instanceId)
    {
        state  = 3;
        status = 4;
    }
    else
    {
        status = sub_09cdde0(pLayer, m_instanceId);
        state  = 1;
    }
    m_status     = status;
    m_prevStatus = status;
    m_1c         = state;
}

// @func 0x009c80f0
// Builds the fade parameters and calls sub_09c7ff0 (inlined).
void AnimAction::sub_09c80f0(void* pAnimControl, uint32_t name, float f0, const BoundFrame* pApRef, bool b2,
                             bool b3, float f1, float f2, uint32_t finishCondition, uint8_t c8,
                             uint8_t mode)
{
    Unk_AnimFadeParams params;
    params.m_a0   = f0;
    params.m_a4   = f1;
    params.m_a8   = f2;
    params.m_c8   = c8;
    params.m_mode = mode;
    params.m_c9_2 = b2;
    params.m_c9_3 = b3;
    if (pApRef)
    {
        params.m_apRef     = *pApRef;
        params.m_hasApRef  = 1;
    }
    else
    {
        params.m_hasApRef  = 0;
    }
    params.m_c9_9 = 0;
    sub_09c7ff0(pAnimControl, name, &params, finishCondition);
}

// @func 0x009c82d0
// Plays `name` on a simple layer; m_1c = 1 and status 0x10 when it started, else 3 and 4.
bool AnimAction::FadeToAnim(void* pAnimControl, uint32_t name, uint8_t a00, bool a15, bool a17,
                            float f04, float f08)
{
    Reset();
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "FadeToAnim", 0x74);
    m_name = name;
    Unk_AnimSimplePlayParams params;
    params.m_04 = f04;
    params.m_08 = f08;
    params.m_00 = a00;
    params.m_15 = a15;
    params.m_17 = a17;
    bool ok = sub_09e1050(pLayer, name, &params);
    m_1c = ok ? 1 : 3;
    uint8_t status = ok ? 0x10 : 4;
    m_status     = status;
    m_prevStatus = status;
    return ok;   // AL is saved by the caller at 0x16adf6.
}

// @func 0x009c8460
// Tracks an instance the caller already started on the state layer.
void AnimAction::sub_09c8460(void* pAnimControl, uint32_t name, uint32_t instanceId, uint32_t finishCondition)
{
    Reset();
    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);
    if (!pLayer)
        return;
    m_00              = true;
    m_name            = name;
    m_finishCondition = finishCondition;
    m_instanceId      = instanceId;
    sub_09c80b0(pLayer);
}

// @func 0x009c8510
void AnimAction::Update(void* pAnimControl)
{
    m_prevStatus = m_status;
    if (m_1c != 1)
        return;
    AnimLayer* pLayer = sub_09fa9e0(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "Update", 0xa4);
    if (pLayer->m_type == 1)
    {
        CheckFinishCondition(pAnimControl);
        return;
    }
    switch (m_status)
    {
    case 1:
        m_1c = 0;
        break;
    case 4:
        m_1c = 3;
        break;
    case 8:
    {
        uint8_t status = sub_09cdde0(static_cast<Unk_AnimStateLayer*>(pLayer), m_instanceId);
        m_status = status;
        if (status == 1 || status == 4)
            m_1c = 3;
        else if (status == 0x10)
            CheckFinishCondition(pAnimControl);
        break;
    }
    case 0x10:
        CheckFinishCondition(pAnimControl);
        break;
    }
}

// @func 0x009c8600
// Sets m_1c = 2 when the action is finished.  Simple layer: its instance is gone or at phase
// 1.  State layer, by m_finishCondition: 0 at once; 1 the layer reports done (sub_09cd870), or
// the current instance is at phase 1 and sub_09cd010(0x11e3b022) is false; 2 the destination
// instance is not current, or reached phase 1; 3 less than 6 frames left (or not current); 4
// its blend (min of +0x154/+0x148) reached 1; 5 phase (or the current instance's blend +0x148)
// reached 1.
void AnimAction::CheckFinishCondition(void* pAnimControl)
{
    AnimLayer* pLayer = sub_09fa9e0(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "CheckFinishCondition", 0xdf);
    if (pLayer->m_type == 1)
    {
        Unk_AnimSimpleInstance* pInst = sub_09b5ef0(static_cast<Unk_AnimSimpleLayer*>(pLayer));
        if (!pInst || sub_09e0140(pInst) >= 1.0f)
            m_1c = 2;
        return;
    }

    Unk_AnimStateLayer* pStateLayer = static_cast<Unk_AnimStateLayer*>(pLayer);
    Unk_AnimStateInstance* pDest = GetTransitionDestInstance(pAnimControl);
    Unk_AnimStateInstance* pCurrent = sub_09fbd50(pStateLayer);
    if (pCurrent)
        pCurrent->sub_09e2b40();   // result unused [V 0x9c8704]

    float value;
    switch (m_finishCondition)
    {
    case 0:
        break;
    case 1:
        if (sub_09cd870(pStateLayer))
            m_1c = 2;
        if (!pCurrent)
            return;
        if (pCurrent->sub_09e2e50() != 1.0f)
            return;
        if (sub_09cd010(pStateLayer, 0x11e3b022))
            return;
        break;
    case 2:
        if (!pDest || pDest != pCurrent)
            break;
        value = pDest->sub_09e2e50();
        if (value >= 1.0f)
            break;
        return;
    case 3:
    {
        if (!pDest)
            break;
        float maxFrame = sub_09b6c50(pDest);
        float frame = sub_09b6bb0(pDest);
        if (pDest != pCurrent)
            break;
        if (6.0f > maxFrame - frame)
            break;
        return;
    }
    case 4:
        if (!pDest)
            break;
        value = pDest->m_154 < pDest->m_148 ? pDest->m_154 : pDest->m_148;
        if (value >= 1.0f)
            break;
        return;
    case 5:
        if (!pDest)
            break;
        if (pDest == pCurrent)
            value = pDest->sub_09e2e50();
        else
            value = pCurrent->m_148;
        if (value >= 1.0f)
            break;
        return;
    default:
        RECON_ASSERTF(false, "false", ANIM_ACTION_FILE, "CheckFinishCondition", 0x151,
                      "Unknown finish condition '%d'", m_finishCondition);
        break;
    }
    m_1c = 2;
}

// @func 0x009c8890 sym=_ZN10AnimAction25GetTransitionDestInstanceEPv
Unk_AnimStateInstance* AnimAction::GetTransitionDestInstance(void* pAnimControl)
{
    if (m_status != 0x10)
        return NULL;
    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetTransitionDestInstance", 0x168);
    return sub_09cdfa0(pLayer, m_instanceId);
}

// @func 0x009c8910
// The fade into the instance started (status 0x10) during the last Update.
bool AnimAction::sub_09c8910() const
{
    return m_status == 0x10 && m_prevStatus != 0x10;
}

// @func 0x009c8930 sym=_ZNK10AnimAction25GetTransitionDestInstanceEPKv
const Unk_AnimStateInstance* AnimAction::GetTransitionDestInstance(const void* pAnimControl) const
{
    if (m_status != 0x10)
        return NULL;
    const Unk_AnimStateLayer* pLayer = sub_09fabc0(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetTransitionDestInstance", 0x175);
    return sub_09cde70(pLayer, m_instanceId);
}

// @func 0x009c89b0
uint32_t AnimAction::GetPhaseAnimNameId(const void* pAnimControl) const
{
    if (m_status != 0x10)
        return 0;
    const AnimLayer* pLayer = sub_09fab20(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetPhaseAnimNameId", 0x184);
    if (pLayer->m_type == 2)
    {
        if (const Unk_AnimStateInstance* pInst = GetTransitionDestInstance(pAnimControl))
            return sub_09b6a20(pInst);
    }
    else if (pLayer->m_type == 1)
    {
        // No NULL check on the instance [V 0x9c8aa9].
        const Unk_AnimSimpleInstance* pInst = sub_09b5ee0(static_cast<const Unk_AnimSimpleLayer*>(pLayer));
        return *(const uint32_t*)((const char*)pInst + 0x68);   // UNRESOLVED: instance +0x68 (anim name id [I])
    }
    return 0;
}

// @func 0x009c8ac0
float AnimAction::GetAnimPhase(const void* pAnimControl) const
{
    if (m_status == 8)
        return 0.0f;
    if (m_status != 0x10)
        return -1.0f;
    const AnimLayer* pLayer = sub_09fab20(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetAnimPhase", 0x1a3);
    // Q14: Leave the direct return last to match the branch order.
    if (pLayer->m_type != 1) {
        if (pLayer->m_type == 2)
        {
            if (const Unk_AnimStateInstance* pInst = GetTransitionDestInstance(pAnimControl))
                return pInst->sub_09e2e50();
        }
        return -1.0f;
    }
    return sub_09e0140(sub_09b5ee0(static_cast<const Unk_AnimSimpleLayer*>(pLayer)));
}

// @func 0x009c8c00
float AnimAction::GetMayaMaxFrame(const void* pAnimControl) const
{
    if (m_status == 8)
        return 0.0f;
    if (m_status != 0x10)
        return -1.0f;
    const AnimLayer* pLayer = sub_09fab20(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetMayaMaxFrame", 0x1c2);
    // Q14: Leave the direct return last to match the branch order.
    if (pLayer->m_type != 1) {
        if (pLayer->m_type == 2)
        {
            if (const Unk_AnimStateInstance* pInst = GetTransitionDestInstance(pAnimControl))
                return sub_09b6c50(pInst);
        }
        return -1.0f;
    }
    return (float)sub_09e01d0(sub_09b5ee0(static_cast<const Unk_AnimSimpleLayer*>(pLayer)));
}

// @func 0x009c8d40
float AnimAction::GetAnimFrame(const void* pAnimControl) const
{
    if (m_status == 8)
        return 0.0f;
    if (m_status != 0x10)
        return -1.0f;
    const AnimLayer* pLayer = sub_09fab20(pAnimControl, m_layerId);
    RECON_ASSERT(pLayer, "pLayer", ANIM_ACTION_FILE, "GetAnimFrame", 0x1e1);
    // Q14: Leave the direct return last to match the branch order.
    if (pLayer->m_type != 1) {
        if (pLayer->m_type == 2)
        {
            if (const Unk_AnimStateInstance* pInst = GetTransitionDestInstance(pAnimControl))
                return sub_09b6bb0(pInst);
        }
        return -1.0f;
    }
    return sub_09d0690(sub_09b5ee0(static_cast<const Unk_AnimSimpleLayer*>(pLayer)));
}

// @func 0x009c8e80
// Copies the bound frame of the playing instance (simple or current state instance).
bool AnimAction::sub_09c8e80(const void* pAnimControl, BoundFrame* pOut) const
{
    if (!pOut)
        return false;
    if (m_status != 0x10)
        return false;
    const AnimLayer* pLayer = sub_09fab20(pAnimControl, m_layerId);
    if (!pLayer)
        return false;
    if (pLayer->m_type == 2)
    {
        const Unk_AnimStateInstance* pInst = sub_09fbd30(static_cast<const Unk_AnimStateLayer*>(pLayer));
        if (!pInst)
            return false;
        *pOut = pInst->sub_09e2d40();
        return true;
    }
    if (pLayer->m_type == 1)
    {
        const Unk_AnimSimpleInstance* pInst = sub_09b5ee0(static_cast<const Unk_AnimSimpleLayer*>(pLayer));
        if (!pInst)
            return false;
        *pOut = sub_09d07a0(pInst);
        return true;
    }
    return false;
}

// @func 0x009c8f10
// Sets the bound frame of the playing instance.
bool AnimAction::sub_09c8f10(void* pAnimControl, const BoundFrame& frame)
{
    if (m_status != 0x10)
        return false;
    AnimLayer* pLayer = sub_09fa9e0(pAnimControl, m_layerId);
    if (!pLayer)
        return false;
    if (pLayer->m_type == 2)
    {
        Unk_AnimStateInstance* pInst = sub_09fbd50(static_cast<Unk_AnimStateLayer*>(pLayer));
        if (!pInst)
            return false;
        pInst->sub_09e2cc0(frame);
        return true;
    }
    if (pLayer->m_type == 1)
    {
        Unk_AnimSimpleInstance* pInst = sub_09b5ef0(static_cast<Unk_AnimSimpleLayer*>(pLayer));
        if (!pInst)
            return false;
        sub_09d0790(pInst, frame);
        return true;
    }
    return false;
}

// @func 0x009c8f90 sym=_ZN16Unk_AnimActionExC2Ev
Unk_AnimActionEx::Unk_AnimActionEx()
    : AnimAction(), m_pendingId(g_1156a40), m_apRef()
{
    Reset();
}

// @func 0x009c9080
void Unk_AnimActionEx::Reset()
{
    sub_09c9120();
    // UNRESOLVED: the temporary is built by sub_0a7b8e0 alone (no BoundFrame() call), with
    // rsi = 0 passed as well [V 0x9c90c8].
    alignas(16) uint8_t tmp[sizeof(BoundFrame)];
    sub_0a7b8e0((BoundFrame*)tmp);
    m_apRef = *(const BoundFrame*)tmp;
    m_pendingId = g_1156a40;
    AnimAction::Reset();
}

// @func 0x009c9120
void Unk_AnimActionEx::sub_09c9120()
{
    m_94 = 0.0f;
    m_98 = 0.0f;
    m_9c = 1;
    m_90 = true;
    m_91 = false;
    m_92 = false;
}

// @func 0x009c9150
void Unk_AnimActionEx::sub_09c9150(const Unk_AnimActionBlend* pBlend, const BoundFrame& apRef, bool b)
{
    sub_09c9120();
    m_apRef = apRef;
    sub_09c9210(pBlend);
    m_92 = b;
}

// @func 0x009c9210
void Unk_AnimActionEx::sub_09c9210(const Unk_AnimActionBlend* pBlend)
{
    sub_09c9120();
    if (!pBlend)
        return;
    m_94 = pBlend->m_00;
    m_98 = pBlend->m_04;
    m_9c = pBlend->m_08;
    m_90 = false;
    m_91 = true;
}

// @func 0x009c9270
// Adopts the follow-up instance once the layer has it, runs AnimAction::Update, then starts
// the follow-up fade (same state as the destination instance, from m_apRef) when the
// destination is current and its phase reached m_94.
void Unk_AnimActionEx::Update(void* pAnimControl)
{
    if (g_1156a40 != m_pendingId)
    {
        Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);   // no NULL check [V]
        if (sub_09cdfa0(pLayer, m_pendingId))
        {
            m_instanceId = m_pendingId;
            m_pendingId  = g_1156a40;
        }
    }

    AnimAction::Update(pAnimControl);

    if (m_90)
        return;
    if (m_status != 0x10)
        return;
    Unk_AnimStateInstance* pDest = GetTransitionDestInstance(pAnimControl);
    if (!pDest)
        return;
    float phase = pDest->sub_09e2e50();
    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_layerId);
    Unk_AnimStateInstance* pCurrent = sub_09fbd50(pLayer);   // called before the NULL test [V]
    if (!pLayer)
        return;
    if (pCurrent != pDest)
        return;
    if (!(phase >= m_94))
        return;

    float blend = m_98;
    if (m_92)
    {
        float remaining = 1.0f - pDest->sub_09e2e50();
        float t = sub_09b6c90(pDest) * remaining;
        blend = t < blend ? t : blend;
    }

    uint8_t c8 = m_9c;
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = blend;
    params.m_a8 = blend;
    params.m_c8 = c8;
    params.m_apRef = m_apRef;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    m_pendingId = sub_09cd0d0(pLayer, pDest->sub_09e2b40(), &params);
    m_90 = true;
    m_91 = false;
}

// @func 0x009c94e0
// Done: after the follow-up fade started (m_90) with a positive blend time, once the
// destination's blend (min of +0x154/+0x148) reached 1; otherwise when m_1c != 1.
bool Unk_AnimActionEx::sub_09c94e0(const void* pAnimControl) const
{
    if (m_90 && !(m_98 <= 0.0f) && m_status == 0x10)
    {
        if (const Unk_AnimStateInstance* pDest = GetTransitionDestInstance(pAnimControl))
        {
            float value = pDest->m_154 < pDest->m_148 ? pDest->m_154 : pDest->m_148;
            return !(1.0f > value);
        }
    }
    return m_1c != 1;
}
