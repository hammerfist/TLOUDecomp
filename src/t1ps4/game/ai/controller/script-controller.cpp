// t1ps4/src/game/ai/controller/script-controller.cpp (TU 199, 0x194700..0x1951a6, 38 functions;
// 38 reconstructed here).  Reconstruction by o55-gctl-3 and pending2.  Path from the assert strings of
// GetNpcScriptInfo (0x194830) and HookGetPluggableStateId (0x194930).
//
// The NPC script controllers: state-script animate objects (gamelib SsAnimate /
// Unk_SsAnimateSimple) that are also NPC controllers (the Unk_AnimActionController secondary base).
// Three classes, all names INFERRED from the file name (unk/ai-controller.h):
//   Unk_ScriptLayerController  vt_1494428, 0xd0 bytes: Unk_SsAnimateSimple + controller at +0xb0;
//   Unk_ScriptControllerBase   vt_1494508, abstract (+0x80 pure): SsAnimate + controller at +0x168;
//   Unk_ScriptController       vt_1494658, 0x190 bytes: the concrete one on the "base" layer.
// The overriders of controller slots +0x40 / +0x60 get new primary slots; their secondary
// slots are thunks (0x194780, 0x1947b0, 0x194a80, 0x194ac0) that the compiler emits.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // sub_09f9d20, sub_09f5120, sub_09fa7a0
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // sub_00ac290, sub_00bf0c0
#include "unk/game-object.h"      // Character, sub_0870fc0
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/process.h"
#include "unk/script.h"           // sub_0be8610
#include "unk/state-script.h"

#define SCRIPT_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/script-controller.cpp"

// Npc +0xad0: an object whose slot +0x98 takes the request's field_58 (a gesture id [I]).
// [V 0x194c16]
static inline void Unk_NpcAd0Vf98(Process* pNpc, U32 value)
{
    void* pObj = *(void**)((U8*)pNpc + 0xad0);
    typedef void (*Fn)(void*, U32);
    ((Fn)(*(void***)pObj)[0x98 / 8])(pObj, value);
}

// Constructor: the simple animate, then its init (sub_0770a60) on `layer`.
// @func 0x00194700
Unk_ScriptLayerController::Unk_ScriptLayerController(Process* pOwner, StringId32 layer, bool additive)
{
    sub_0770a60(pOwner, layer, additive);
    m_started = false;
}

// Controller slot +0x40: sample whether the action has started.
// @func 0x00194770
// @func 0x00194780 sym=_ZThn176_N25Unk_ScriptLayerController12UpdateStatusEv
void Unk_ScriptLayerController::UpdateStatus()
{
    m_started = m_action.m_flags.m_bStarted;
}

// Controller slot +0x60: started and flag bit 7 of the animate clear.
// @func 0x00194790
// @func 0x001947b0 sym=_ZThn176_NK25Unk_ScriptLayerController8CtrlVf60Ev
bool Unk_ScriptLayerController::CtrlVf60() const
{
    return m_started && (m_flags & 0x80) == 0;
}

// Constructor (no callers; inlined into Unk_ScriptController's).
// @func 0x001947d0
Unk_ScriptControllerBase::Unk_ScriptControllerBase(Process* pOwner, StringId32 layer)
    : SsAnimate(pOwner, layer), m_180(false), m_181(false)
{
}

// The owner.  No callers or references: role UNRESOLVED.
// @func 0x00194820
Process& Unk_ScriptControllerBase::sub_0194820()
{
    return *GetOwner();
}

// The playback record of the owner's anim control (+0x130 of the sub_09f9630 block); only
// valid on the "base" layer.
// @func 0x00194830
Unk_SsAnimatePlayback& Unk_ScriptControllerBase::GetNpcScriptInfo()
{
    void* pAnimControl = sub_07dcc00(GetOwner());
    RECON_ASSERT(pAnimControl, "pAnimControl", SCRIPT_CONTROLLER_FILE, "GetNpcScriptInfo", 0x4e);
    void* pInfo = sub_09f9630(pAnimControl);
    RECON_ASSERT(pInfo, "pInfo", SCRIPT_CONTROLLER_FILE, "GetNpcScriptInfo", 0x50);
    RECON_ASSERT(sub_075d7d0() == 0x7339d08c, "false", SCRIPT_CONTROLLER_FILE, "GetNpcScriptInfo", 0x5a);
    return *(Unk_SsAnimatePlayback*)((U8*)pInfo + 0x130);
}

// Slot +0x38.
// @func 0x00194920
Unk_SsAnimatePlayback* Unk_ScriptControllerBase::vf_38()
{
    return &GetNpcScriptInfo();
}

// Slot +0x48: the pluggable state of a request.  A script-lambda request (flag 0x400000) keeps
// its id; otherwise one of eight states by looping, field_3c (1 or 4) and whether the request
// has an apReference (sub_075d1d0, or flag bit 5); "-gesture" appended when field_58 is set.
// @func 0x00194930
StringId32 Unk_ScriptControllerBase::HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping)
{
    RECON_ASSERT(sub_075d7d0() == 0x7339d08c, "false", SCRIPT_CONTROLLER_FILE, "HookGetPluggableStateId", 0x6f);
    BoundFrame apRef;
    bool hasApRef = sub_075d1d0(&req, &apRef, GetOwner(), NULL);
    if (req.m_flags & 0x400000)
        return req.m_animId;
    const U32 kind = req.field_3c;   // read before the flag test [V 0x1949b7]
    hasApRef = hasApRef || (req.m_flags & 0x20);
    StringId32 id;
    if (looping) {
        if (kind == 4 || kind == 1)
            id = hasApRef ? 0x92105fc2 : 0x3d93e866;
        else
            id = hasApRef ? 0x4fc83b90 : 0xefbd0734;
    } else {
        if (kind == 4 || kind == 1)
            id = hasApRef ? 0xd92da6b0 : 0xc028d73f;
        else
            id = hasApRef ? 0xc16536ee : 0x75354064;
    }
    if (req.field_58 != 0)
        id = sub_0be8610(id, "-gesture", true);
    return id;
}

// Slot +0x40: no look-at script info.
// @func 0x00194a50
const void* Unk_ScriptControllerBase::vf_40(bool b)
{
    return NULL;
}

// Controller slot +0x40: sample the animate's slot +0x10.
// @func 0x00194a60
// @func 0x00194a80 sym=_ZThn360_N24Unk_ScriptControllerBase12UpdateStatusEv
void Unk_ScriptControllerBase::UpdateStatus()
{
    m_181 = vf_10();
}

// Controller slot +0x60: the value UpdateStatus sampled.
// @func 0x00194ab0
// @func 0x00194ac0 sym=_ZThn360_NK24Unk_ScriptControllerBase8CtrlVf60Ev
bool Unk_ScriptControllerBase::CtrlVf60() const
{
    return m_181;
}

// Constructor: the script controller of the "base" layer.
// @func 0x00194ad0
Unk_ScriptController::Unk_ScriptController(Process* pOwner)
    : Unk_ScriptControllerBase(pOwner, 0x7339d08c)
{
}

// Slot +0x18: remember flag bit 6 of the request, touch the anim control (sub_09fa7a0, result
// unused), then the base request.
// @func 0x00194b20
I32 Unk_ScriptController::RequestStartAnimation(const Unk_SsAnimateParams& params,
                                                Unk_ProcessHandleRec* pWaitRec, U32 waitPid)
{
    Process* pOwner = GetOwner();
    m_180 = (params.m_flags >> 6) & 1;
    sub_09fa7a0(sub_07dcc00(pOwner));
    return SsAnimate::RequestStartAnimation(params, pWaitRec, waitPid);
}

// Slot +0x58 (enter script state).
// @func 0x00194b80
void Unk_ScriptController::vf_58()
{
    sub_08726f0((Unk_NavCharacter*)(void*)GetOwner());
}

// Slot +0x68: the base fade; on success hand the gesture id (field_58) to the npc's +0xad0
// object (or sub_00ac290 without one) and fade in the simple layer 0x1c72996e.
// @func 0x00194ba0
bool Unk_ScriptController::HookFadeToState(const Unk_SsAnimateRequest& req, StringId32 stateId, bool additive,
                                           const BoundFrame* pApRef, U32* pFadeHandle)
{
    Process* pOwner = GetOwner();
    void* pAnimControl = sub_07dcc00(pOwner);
    bool ok = SsAnimate::HookFadeToState(req, stateId, additive, pApRef, pFadeHandle);
    if (ok) {
        if (*(void**)((U8*)pOwner + 0xad0)) {
            if (req.field_58 != 0)
                Unk_NpcAd0Vf98(pOwner, req.field_58);
            else
                sub_00ac290((Character*)(void*)pOwner);
        }
    }
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(pAnimControl, 0x1c72996e);
    if (ok && pLayer)
        sub_09f5120(pLayer, 0.0f, req.m_fadeIn, 1);
    return ok;
}

// Slot +0x60 (exit script state).
// @func 0x00194c80
void Unk_ScriptController::vf_60()
{
    if (m_request.field_58 != 0)
        sub_00ac290((Character*)(void*)GetOwner());
    sub_0872780((Unk_NavCharacter*)(void*)GetOwner());
}

// Slot +0x20.
// @func 0x00194fc0
void Unk_ScriptController::vf_20()
{
    Process* pOwner = GetOwner();
    sub_0869130((Unk_NavCharacter*)(void*)pOwner);
    sub_00bf0c0((Character*)(void*)pOwner);
}

// Slot +0x80.
// @func 0x00194ff0
bool Unk_ScriptController::vf_80()
{
    return sub_0870fc0(GetOwner());
}

// Slot +0x10: the layer is busy (sub_075daa0) or a request is pending.
// @func 0x00195010
bool Unk_ScriptController::vf_10()
{
    return sub_075daa0() || m_request.m_pending;
}

// Empty destructors and the inline slots, emitted with the vtables in the original (after the
// other functions).  INFERRED: the destructors are written out of line so that stock clang keeps a
// separate complete-object destructor (a jump to the base one) instead of an alias.

// @func 0x00195040 sym=_ZN25Unk_ScriptLayerControllerD1Ev
// @func 0x00195050 sym=_ZN25Unk_ScriptLayerControllerD0Ev
// @func 0x00195070 sym=_ZThn176_N25Unk_ScriptLayerControllerD1Ev
// @func 0x00195080 sym=_ZThn176_N25Unk_ScriptLayerControllerD0Ev
Unk_ScriptLayerController::~Unk_ScriptLayerController()
{
}

// @func 0x001950b0 sym=_ZN24Unk_ScriptControllerBaseD1Ev
// @func 0x001950c0 sym=_ZN24Unk_ScriptControllerBaseD0Ev
// @func 0x001950f0 sym=_ZThn360_N24Unk_ScriptControllerBaseD1Ev
// @func 0x00195100 sym=_ZThn360_N24Unk_ScriptControllerBaseD0Ev
Unk_ScriptControllerBase::~Unk_ScriptControllerBase()
{
}

// @func 0x001950e0 sym=_ZNK24Unk_ScriptControllerBase5vf_90Ev
// (inline in the class: !m_180)

// @func 0x00195130 sym=_ZN20Unk_ScriptControllerD1Ev
// @func 0x00195140 sym=_ZN20Unk_ScriptControllerD0Ev
// @func 0x00195170 sym=_ZThn360_N20Unk_ScriptControllerD1Ev
// @func 0x00195180 sym=_ZThn360_N20Unk_ScriptControllerD0Ev
Unk_ScriptController::~Unk_ScriptController()
{
}

// @func 0x00195160 sym=_ZN20Unk_ScriptController5vf_78Ev
// (inline in the class: returns 1)


#include "unk/ai-anim-controllers.h"

bool sub_009a790(Unk_NavCharacter*,float);

// @func 0x00194cc0
bool Unk_ScriptController::vf_70()
{
    using namespace Unk_Ctrl;
    auto owner=(Unk_NavCharacter*)GetOwner();
    auto state=at<void*>(at<void*>(owner,0x610),8);
    if (slot<bool>(at<void*>(state,0x18),0x60) || slot<bool>(owner,0x6c0)) return true;

    auto params=m_request;
    auto layer=(Unk_AnimStateLayer*)sub_075d840();
    auto instance=layer?sub_09fbd50(layer):nullptr;
    Unk_NavCharAnimNotify notify;
    if (instance) {
        sub_0874e20(&notify,at<U32>(instance,0x164));
        notify.field_0c=instance->sub_09e2b40();
    }
    switch (params.field_34) {
    case 4: case 5: case 18: case 19: case 20: case 21:
        sub_009a790(owner,params.m_fadeOut);
        break;
    case 0: case 10: break;
    case 2:
        notify.m_mode=at<U32>(owner,0x668);
        break;
    default:
        if (layer && (!instance || at<I32>(instance,0xf8)<0)) {
            if (sub_08682a0(owner)!=sub_086a2e0(owner))
                sub_086a250(owner,sub_086a2e0(owner),~0u);
            sub_09ce110(layer,2);
            float fadeOut=sub_075d400(&params);
            Unk_AnimFadeParams fade;
            fade.m_a0=0;
            fade.m_a4=params.m_fadeOut;
            fade.m_a8=fadeOut;
            fade.m_c8=params.field_20;
            fade.m_hasApRef=0;
            fade.m_c9_9=0;
            sub_09cd0d0(layer,0x5d2424dc,&fade);
        }
    }
    // Expand 0x872a20 here. The shared declaration discards the result,
    // but this caller forwards AL on both the null and tail-call paths.
    auto ctrl=slot<void*>(at<void*>(owner,0x610),0x30);
    return ctrl && slot<bool>(ctrl,0x1b8,&notify,"",0u,"");
}
