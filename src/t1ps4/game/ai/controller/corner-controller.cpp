// t1ps4/src/game/ai/controller/corner-controller.cpp (TU 201, 0x1956b0..0x197205, 23 functions;
// 17 reconstructed here).  Reconstruction by o55-gctl-1.  Path from the assert strings of
// 0x195b40 ('ResolveCornerEntryDef', file corner-controller.cpp).
//
// The NPC corner controller (class Unk_CornerController in unk/ai-controller.h, name INFERRED
// from the file name; vtable vt_1494850, 0xd0 bytes).  It plays one action (+0x20) per corner
// entry definition and keeps the entry's anim set (+0xc0).
//
// Not reconstructed (claims released, see the report): 0x195b40 (ResolveCornerEntryDef
// [string-evidence], 1221 bytes), 0x196010, 0x196120 (1489 bytes), 0x196960, 0x196b00 and
// 0x196d60 (slot +0xa0): anim-entry selection over the tu_0812.cpp request records and inlined
// quaternion code.
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // sub_0107320, g_15761d0
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/nav.h"              // Unk_ActionPack
#include "unk/process.h"
#include "unk/script.h"           // LookupPointerOrDefault, sub_0bc4820

// @func 0x001956b0
// Slot +0x10: the base Init, then forget the anim set.
void Unk_CornerController::Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl)
{
    Unk_AnimActionController::Init(pNavChar, pNavControl);
    m_pAnimSet = NULL;
}

// @func 0x001956d0
// Slot +0x20: reset the action and forget the anim set.
void Unk_CornerController::CtrlVf20()
{
    m_action20.Reset();
    m_pAnimSet = NULL;
}

// @func 0x00195700
// Slot +0x40 (per-frame update [I]): update the action; while it runs past the anim set's
// phase threshold (field_40), notify the character (mode 3) and reset the action.
void Unk_CornerController::UpdateStatus()
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (!pChar)
        return;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    if (!pAc)
        return;
    m_action20.Update(pAc);
    if (m_action20.m_1c == 1 && m_pAnimSet && m_pAnimSet->field_40) {
        const float threshold = *m_pAnimSet->field_40;
        if (m_action20.GetAnimPhase(pAc) >= threshold) {
            Unk_NavCharAnimNotify notify;
            sub_0874e10(&notify, m_action20.m_instanceId);
            notify.field_08 = 0.0f;
            notify.m_mode = 3;
            sub_0872a20(pChar, &notify, "", 0, "");
            m_action20.Reset();
        }
    }
}

// @func 0x00195800
// Slot +0x60: the action is running (m_1c == 1).
bool Unk_CornerController::CtrlVf60() const
{
    return m_action20.m_1c == 1;
}

// @func 0x00195810
// Slot +0x68: slot +0x60.
bool Unk_CornerController::CtrlVf68() const
{
    return CtrlVf60();
}

// @func 0x00195820
// While the action runs (slot +0x60), request state 0x0f17aea1 on it (exit [I]) and notify the
// character (mode 3).
void Unk_CornerController::sub_0195820()
{
    if (!CtrlVf60())
        return;
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    m_action20.Request(pAc, 0x0f17aea1, 0, NULL, -1.0f);
    Unk_NavCharAnimNotify notify;
    sub_0874e10(&notify, m_action20.m_instanceId);
    notify.field_08 = 0.0f;
    notify.m_mode = 3;
    sub_0872a20(pChar, &notify, "", 0, "");
}

// @func 0x001958e0
// Value of the character's DC map (slot +0xa78, field_3c) for one of four keys: kind 0 / 2 give
// 0x6c5e0af1 (0x1f4aedcb with b), kind 1 / 3 give 0x1f3c033b (0xc295183e with b); 0 for any
// other kind or without the map.
const void* Unk_CornerController::sub_01958e0(U32 kind, bool b)
{
    const void* pResult = NULL;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(Unk_NavCharVfA78(GetCharacter())->field_3c, NULL);
    if (pMap) {
        switch (kind) {
        case 0:
        case 2:
            pResult = (const void*)sub_0bc4820(pMap, b ? 0x1f4aedcb : 0x6c5e0af1);
            break;
        case 1:
        case 3:
            pResult = (const void*)sub_0bc4820(pMap, b ? 0xc295183e : 0x1f3c033b);
            break;
        }
    }
    return pResult;
}

// @func 0x00195970
// Fill *pOut with the character's movement description: frame, skeleton id, anim / nav
// control, the A78 record's two floats with 3 / 75 / 45, and slots +0x660 / sub_0867170 /
// sub_08671d0.  Nothing without pOut or a character.
void Unk_CornerController::sub_0195970(Unk_NavCharMoveRecord* pOut)
{
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_NavCharMoveRecord rec;
    if (!pOut || !pChar)
        return;
    rec.field_b0 = Unk_NavCharSkeletonId(pChar);
    rec.m_frame = Unk_NavCharLocatable(pChar)->m_boundFrame;
    rec.field_e0 = sub_0867170(pChar);
    const Unk_NavCharA78* pA78 = Unk_NavCharVfA78(pChar);
    rec.field_88[0] = 3.0f;
    rec.field_88[1] = pA78->field_14;
    rec.field_88[2] = pA78->field_18;
    rec.field_88[3] = 75.0f;
    rec.field_88[4] = 45.0f;
    rec.field_a0 = sub_07dcc00(Unk_NavCharProcess(pChar));
    rec.field_a8 = sub_08693c0(pChar);
    rec.field_80 = sub_08671d0(pChar);
    rec.field_c0 = Unk_NavCharVf660(pChar);
    *pOut = rec;
}

// @func 0x00195af0
// Slot +0xa8: the pack's frame.
BoundFrame Unk_CornerController::vf_a8(const Unk_ActionPack* pAp) const
{
    return pAp->m_frame;
}

// @func 0x00195b10
// The pack's frame (no `this`: rsi is the pack).  UNRESOLVED: no callers or table references;
// whether it is a static member.
BoundFrame sub_0195b10(const Unk_ActionPack* pAp)
{
    return pAp->m_frame;
}

// @func 0x00195b30
// Empty.  UNRESOLVED: no callers or table references; membership and parameters unknown.
void sub_0195b30()
{
}

// Entry of a definition: request the corner anim `name` on the action at the definition's
// ap reference (blend 0.6 / 0.4, finish condition 1), keep its anim set and set the
// follow-up blend at the pack's frame.  Body of slots +0x90 / +0x98 (identical but for the
// name and the copies of the two constants), so inlined into both. [V]
static inline __attribute__((always_inline)) void Unk_CornerEnter(Unk_CornerController* pCtrl, const Unk_ActionPack* pAp,
                                   const Unk_CornerEntryDef* pDef, U32 name)
{
    Unk_NavCharacter* pChar = pCtrl->GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    const U32 animId = pDef->m_animId;
    if (g_15761d0[0x25b]) {
        // Debug branch: both results unused (draw code compiled out [I]). [V 0x196742]
        Unk_NavCharLocatable(pChar)->m_boundFrame.GetParentSpace();
        Locator loc = ((BoundFrame*)&pDef->m_apRef)->GetLocatorWs();
        (void)loc;
    }
    if (!sub_09f99e0(pAc, animId))
        return;
    sub_0107320(Unk_NavCharProcess(pChar), animId, 0, 0, false);
    pCtrl->m_action20.sub_09c80f0(pAc, name, &pDef->m_apRef, false, false, pDef->field_b0, 0.6f, 0.4f, 1, 2, 0);
    pCtrl->m_pAnimSet = pDef->m_pAnimSet;
    const Unk_AnimActionBlend* pBlend = pDef->m_pAnimSet->m_pBlend;
    BoundFrame frame = pCtrl->vf_a8(pAp);
    pCtrl->m_action20.sub_09c9150(pBlend, frame, false);
}

// @func 0x00196700
// Slot +0x90: enter with name 0x5cb55c8c.
void Unk_CornerController::vf_90(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef)
{
    Unk_CornerEnter(this, pAp, pDef, 0x5cb55c8c);
}

// @func 0x00196830
// Slot +0x98: enter with name 0xd8a7e747.
void Unk_CornerController::vf_98(const Unk_ActionPack* pAp, const Unk_CornerEntryDef* pDef)
{
    Unk_CornerEnter(this, pAp, pDef, 0xd8a7e747);
}

// @func 0x001971a0
// Returns 2.0.  UNRESOLVED: no callers or table references; membership unknown.
float sub_01971a0()
{
    return 2.0f;
}

// @func 0x001971b0
// Factory: a new controller (0xd0 bytes).
Unk_CornerController* sub_01971b0()
{
    return new Unk_CornerController;
}

// @func 0x00197200 sym=_ZN20Unk_CornerControllerD0Ev
// @func 0x001971f0 sym=_ZN20Unk_CornerControllerD2Ev
// Destructor: nothing of its own (D0 0x197200 frees the object).
Unk_CornerController::~Unk_CornerController()
{
}
