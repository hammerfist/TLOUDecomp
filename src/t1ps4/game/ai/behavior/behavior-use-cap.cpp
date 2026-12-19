// t1ps4/src/game/ai/behavior/behavior-use-cap.cpp (TU 155, 0x128380..0x1295a9, 54 functions).
// Reconstruction by o55-gbeh-5.  Path from the assert file string in Using's update ('pConfig',
// function 'Eval'); class and state names from the type record "BehaviorUseCap" (parent
// "BehaviorFsm") and the six state records.
//
// BehaviorUseCap (vtable 0x1483540, 0x100 bytes, type id 0x4cda7455): the NPC uses a cinematic
// action pack (CAP) through the controller at npc +0x610 -> +8 -> +0x30.
//   start : reserves the pack (slot +0xb8).  A pack whose sub_008fec0 record has no DC entry but a
//           sub_008ff90 entry is played at once (controller slot +0x110) and the behaviour completes.
//           Record kind 1 waits to play in place (WaitingToPlayInPlace), kind 0 looks at the pack and
//           moves to it (MovingTo), or waits for the NPC (WaitingForNotBusy), or plays at once.
//   sub_0128900 starts the pack's animations (time = pack +0xbc seconds * 300) and enters Using.
//   Using : plays the next weighted animation whenever the controller allows it, until the time is
//           up (unless pack flag +0xc8 bit 2) or pack flag bit 3; then Exit (complete once idle).
//   Event 0x693a259d stops it (field_f4).
// The class declarations are in unk/behavior-params.h (four AI skills build this behaviour).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"      // NdGameObject, sub_07dbfd0
#include "unk/ndlib-util.h"       // Unk_TypeRecord
#include "unk/gamelib-script.h"   // sub_0898520, sub_0898540
#include "unk/nav.h"              // Unk_ActionPack, sub_08789f0
#include "unk/nd-interactable.h"  // NdInteractControl
#include "unk/ai-controller.h"    // Unk_NavCharacter, sub_086a760
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/behavior-params.h"  // BehaviorUseCap

#define BEHAVIOR_USE_CAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-use-cap.cpp"
#define NPC_H_FILE ".\\game/ai/agent/npc.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorUseCapTypeId = 0x4cda7455;

// A dword set to 0 by the static initialiser [V 0x129486]; not read in this TU (role UNRESOLVED).
struct Unk_1578028
{
    I32 field_00;
    Unk_1578028() : field_00(0) {}
};
static Unk_1578028 g_1578028;

extern Unk_TypeRecord   g_1578030;   // BehaviorUseCap type record
extern Unk_FsmStateDesc g_15780c0;   // "WaitingForNotBusy"
extern Unk_FsmStateDesc g_15780d8;   // "WaitingToPlayInPlace"
extern Unk_FsmStateDesc g_15780f0;   // "MovingTo"
extern Unk_FsmStateDesc g_1578108;   // "WaitingForMultiCapSynchronousPlay"
extern Unk_FsmStateDesc g_1578120;   // "Using"
extern Unk_FsmStateDesc g_1578138;   // "Exit"

// NPC members used here (the Npc layout lives with npc.cpp, TU 105). [V]
static inline U32& Unk_NpcF18Value(Unk_Npc* pNpc)   // npc (+0xf18)->+0x840
{
    return *(U32*)(*(U8**)((U8*)pNpc + 0xf18) + 0x840);
}
// The controller that plays the pack's animations: npc +0x610 -> +8 -> +0x30 [V]; slots +0x60
// (busy), +0xf8 (play a weighted entry), +0x100 (sub_0090310's value), +0x108 (may play the next
// one), +0x110 (play a sub_008ff90 entry) [I roles].
static inline void* Unk_NpcCapCtrl(Unk_Npc* pNpc)
{
    return *(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 0x30);
}
// npc.h inline GetConfiguration [N assert 'm_pConfiguration', npc.h line 0x303]: npc +0xf30.
static inline U8* Unk_NpcGetConfiguration(Unk_Npc* pNpc)
{
    U8* const& pConfig = *(U8* const*)((U8*)pNpc + 0xf30);
    RECON_ASSERT(pConfig, "m_pConfiguration", NPC_H_FILE, "GetConfiguration", 0x303);
    return pConfig;
}
// npc slot +0x850: the action pack the NPC is at [I].
static inline Unk_ActionPack* Unk_NpcCurrentAp(Unk_Npc* pNpc)
{
    typedef Unk_ActionPack* (*Fn)(Unk_Npc*);
    return Unk_VirtualSlot<Fn>(pNpc, 0x850)(pNpc);
}
// npc slot +0xa78: asserted as 'pConfig' in Using's update [N] (a configuration record [I]).
static inline void* Unk_NpcConfigA78(Unk_Npc* pNpc)
{
    typedef void* (*Fn)(Unk_Npc*);
    return Unk_VirtualSlot<Fn>(pNpc, 0xa78)(pNpc);
}
static inline bool Unk_NpcBusy9b0(Unk_Npc* pNpc)   // npc slot +0x9b0 with 0 [V]
{
    typedef bool (*Fn)(Unk_Npc*, int);
    return Unk_VirtualSlot<Fn>(pNpc, 0x9b0)(pNpc, 0);
}
// Cinematic pack members beyond Unk_ActionPack (the subclass is not declared) [V].
static inline float Unk_ApUseTime(const Unk_ActionPack* pAp) { return *(const float*)((const U8*)pAp + 0xbc); }
static inline U8 Unk_ApFlagsC8(const Unk_ActionPack* pAp) { return *((const U8*)pAp + 0xc8); }

// @func 0x00128380 sym=_ZN14BehaviorUseCap6ParamsC2EPK14Unk_ActionPackj
// Callers sub_0246680, sub_02616b0, sub_0269b80, sub_026e3b0.
BehaviorUseCap::Params::Params(const Unk_ActionPack* pAp, U32 arg)
    : m_typeId(kBehaviorUseCapTypeId), m_hAp(pAp), field_08(arg)
{
}

// @func 0x001283b0 sym=_ZN14BehaviorUseCap6ParamsC2EP7Unk_NpcPK8Unk_Vec4fj
// The pack is sub_00909e0's (near *pPos within radius).  No callers.
BehaviorUseCap::Params::Params(Unk_Npc* pNpc, const Unk_Vec4* pPos, float radius, U32 arg)
    : m_typeId(kBehaviorUseCapTypeId), m_hAp(NULL), field_08(arg)
{
    m_hAp = Unk_ApHandle(sub_00909e0(Unk_NpcAsCharacter(pNpc), pPos, radius));
}

// @func 0x00128420 sym=_ZN14BehaviorUseCap11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorUseCap::$TypeFactory).
void* BehaviorUseCap::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x100);
    new (pMem) BehaviorUseCap(pParams);
    return pMem;
}

// @func 0x00128460 sym=_ZN14BehaviorUseCapC2EPKv
// The parameters are optional (BehaviorPunOptional); field_f8 is not initialised.
BehaviorUseCap::BehaviorUseCap(const void* pRawParams)
    : BehaviorFsm(kBehaviorUseCapTypeId), m_params(NULL, 0), field_f0(0), field_f4(0)
{
    if (const Params* pParams = BehaviorPunOptional<Params>(pRawParams, m_typeId))
        m_params = *pParams;
}

// @func 0x00128580
// Look at the pack: the position its process's interact control gives for it (slot +0x80), as a
// look/aim mode "at point" with the given priority; without a game object, reset that priority
// and sub_086a760.  Caller vf_50.
void sub_0128580(Unk_Npc* pNpc, Unk_ActionPack* pAp, U32 priority)
{
    if (NdGameObject* pObj = sub_07dbfd0(sub_08789f0(pAp))) {
        Locator loc = pAp->m_frame.GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        NdInteractControl* pCtrl = (NdInteractControl*)pObj->vf_1e8();
        pos = pCtrl->vf_80(pObj, &pos);
        Unk_LookAimAtPoint mode(pos, false);
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, priority, -1.0f);
        return;
    }
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", priority);
    sub_086a760((Unk_NavCharacter*)(void*)pNpc);
}

// @func 0x00128680
// Start (see the file header).  Fails 0x95659d4b without a pack or npc slot 0xa78, 0xece6d666
// when the pack cannot be reserved, 0x5d884db for an unknown record kind and 0xe1b20e17 when the
// pack has neither record.
void BehaviorUseCap::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    field_f0 = 0;
    field_f4 = 0;
    U32& saved = Unk_NpcF18Value(pNpc);
    field_f8 = saved;
    saved = 0;
    Unk_ActionPack* pAp = sub_01288d0();
    void* pConfig = Unk_NpcConfigA78(pNpc);
    if (pAp == NULL || pConfig == NULL) {
        sub_010dd90(0x95659d4b);
        return;
    }
    if (!pAp->vf_b8(Unk_NpcAsProcess(pNpc))) {
        sub_010dd90(0xece6d666);
        return;
    }
    const Unk_CapAnimDef* pDef = sub_008fec0(pAp, Unk_NpcAsCharacter(pNpc));
    const Unk_CapAnimSimple* pSimple = sub_008ff90(pAp, Unk_NpcAsCharacter(pNpc));
    if (pDef == NULL) {
        if (pSimple == NULL) {
            sub_010dd90(0xe1b20e17);
            return;
        }
        void* pCtrl = Unk_NpcCapCtrl(pNpc);
        typedef void (*FnPlaySimple)(void*, Unk_ActionPack*, const Unk_CapAnimSimple*);
        Unk_VirtualSlot<FnPlaySimple>(pCtrl, 0x110)(pCtrl, pAp, pSimple);
        sub_010dae0();
        return;
    }
    if (pDef->field_08 == 1) {
        sub_01289f0();   // WaitingToPlayInPlace
        return;
    }
    if (pDef->field_08 != 0) {
        sub_010dd90(0x5d884db);
        return;
    }
    typedef U32 (*FnModeType)(Unk_LookAimMode*);
    Unk_LookAimMode* pMode = m_params.m_lookAim.Get();
    if (Unk_VirtualSlot<FnModeType>(pMode, 0x28)(pMode) == 0x1bfdf56c)
        sub_0128580(pNpc, pAp, 1);
    else
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", m_params.m_lookAim.Get(), 1, -1.0f);
    if (Unk_NpcCurrentAp(pNpc) != pAp) {
        Unk_NavMoveParams params;
        params.m_00 = 0.0f;
        params.m_04 = m_params.field_08;
        params.m_08 = 0;
        params.m_0c = 0;
        params.m_10 = 0;
        for (int i = 0; i < 5; i++)
            params.m_18[i] = 0;
        MoveToActionPack(Unk_NpcAsCharacter(pNpc), pAp, &params);
        sub_01289d0();   // MovingTo
        return;
    }
    if (Unk_NpcBusy9b0(pNpc)) {
        sub_01288e0();   // WaitingForNotBusy
        return;
    }
    sub_0128900(pNpc);
}

// @func 0x001288d0
Unk_ActionPack* BehaviorUseCap::sub_01288d0()
{
    return (Unk_ActionPack*)sub_0898540(&m_params.m_hAp);
}

// @func 0x001288e0
// No callers (inlined elsewhere).
bool BehaviorUseCap::sub_01288e0()
{
    return m_fsm.SetupNextState(&g_15780c0, NULL, 0);
}

// @func 0x00128900
// Start playing: fail (0x19844f7a) without a pack; use time from the pack; play a weighted entry
// (controller slot +0xf8, true) and enter Using, or complete when there is none.  npc slot 0xa78
// is called and its result unused.
void BehaviorUseCap::sub_0128900(Unk_Npc* pNpc)
{
    Unk_ActionPack* pAp = sub_01288d0();
    if (pAp == NULL) {
        sub_010dd90(0x19844f7a);
        return;
    }
    const float useTime = Unk_ApUseTime(pAp);
    void* pCtrl = Unk_NpcCapCtrl(pNpc);   // read before field_f0 is stored [V 0x12892d]
    field_f0 = (I32)(useTime * 300.0f);
    Unk_NpcConfigA78(pNpc);
    const Unk_CapWeightedAnim* pAnim = sub_00901d0(pAp, Unk_NpcAsCharacter(pNpc));
    if (pAnim == NULL) {
        sub_010dae0();
        return;
    }
    typedef void (*FnPlay)(void*, const Unk_CapWeightedAnim*, bool);
    Unk_VirtualSlot<FnPlay>(pCtrl, 0xf8)(pCtrl, pAnim, true);
    sub_0128b40();   // Using
}

// @func 0x001289d0
// No callers (inlined elsewhere).
bool BehaviorUseCap::sub_01289d0()
{
    return m_fsm.SetupNextState(&g_15780f0, NULL, 0);
}

// @func 0x001289f0
// No callers (inlined elsewhere).
bool BehaviorUseCap::sub_01289f0()
{
    return m_fsm.SetupNextState(&g_15780d8, NULL, 0);
}

// @func 0x00128a10
// Stop: clear the pack handle, sub_0869fc0(-1) when the NPC is at a cinematic pack, release the
// pack (slot +0xc0, given the NPC) - after the handle was cleared, so the lookup finds none
// (original behaviour, kept) - reset look/aim priority 1, restore npc (+0xf18)->+0x840, base stop.
void BehaviorUseCap::vf_58(Unk_Npc* pNpc)
{
    m_params.m_hAp = Unk_ApHandle(NULL);
    Unk_ActionPack* pCur = Unk_NpcCurrentAp(pNpc);
    if (pCur && pCur->m_type == Unk_ActionPack::kCinematicActionPack)
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
    if (Unk_ActionPack* pAp = sub_01288d0()) {
        // unk/nav.h declares slot +0xc0 without arguments; this call passes the NPC.
        typedef void (*FnRelease)(Unk_ActionPack*, Unk_Npc*);
        Unk_VirtualSlot<FnRelease>(pAp, 0xc0)(pAp, pNpc);
    }
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 1);
    U32* pSaved = &Unk_NpcF18Value(pNpc);
    *pSaved = field_f8;
    BehaviorFsm::vf_58(pNpc);
}

// @func 0x00128ad0
// Update: complete without a controller or a pack (and still run the state), apply a pending
// state switch, update the current state.
void BehaviorUseCap::vf_60(Unk_Npc* pNpc)
{
    Unk_ActionPack* pAp = sub_01288d0();
    if (Unk_NpcCapCtrl(pNpc) == NULL || pAp == NULL)
        sub_010dae0();
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x00128b30
// Event 0x693a259d: stop (field_f4).
void BehaviorUseCap::vf_30(Unk_BehaviorRunner* pNpc, void* pRawEvent)
{
    Unk_Event* pEvent = (Unk_Event*)pRawEvent;
    if (pEvent->m_message == 0x693a259d)
        field_f4 = 1;
}

// @func 0x00128b40
// Caller sub_0128900 (inlined there).
bool BehaviorUseCap::sub_0128b40()
{
    return m_fsm.SetupNextState(&g_1578120, NULL, 0);
}

// @func 0x00128b60
void BehaviorUseCap::vf_48()
{
}

// @func 0x00128b70 sym=_ZN14BehaviorUseCap17WaitingForNotBusy12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::WaitingForNotBusy::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::WaitingForNotBusy::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new WaitingForNotBusy(pDesc);
}

// @func 0x00128bb0 sym=_ZN14BehaviorUseCap20WaitingToPlayInPlace12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::WaitingToPlayInPlace::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::WaitingToPlayInPlace::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new WaitingToPlayInPlace(pDesc);
}

// @func 0x00128bf0 sym=_ZN14BehaviorUseCap8MovingTo12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::MovingTo::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::MovingTo::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new MovingTo(pDesc);
}

// @func 0x00128c30 sym=_ZN14BehaviorUseCap33WaitingForMultiCapSynchronousPlay12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::WaitingForMultiCapSynchronousPlay::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::WaitingForMultiCapSynchronousPlay::StateFactory(const Unk_FsmStateDesc* pDesc,
                                                                                     void* pMem)
{
    return new WaitingForMultiCapSynchronousPlay(pDesc);
}

// @func 0x00128c70
// No callers (inlined elsewhere).
bool BehaviorUseCap::sub_0128c70()
{
    return m_fsm.SetupNextState(&g_1578108, NULL, 0);
}

// @func 0x00128c90 sym=_ZN14BehaviorUseCap5Using12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::Using::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::Using::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Using(pDesc);
}

// @func 0x00128cd0 sym=_ZN14BehaviorUseCap4Exit12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorUseCap::Exit::$StateFactory).
Unk_BehaviorFsmState* BehaviorUseCap::Exit::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Exit(pDesc);
}

// @func 0x00128d10
// No callers (inlined elsewhere).
bool BehaviorUseCap::sub_0128d10()
{
    return m_fsm.SetupNextState(&g_1578138, NULL, 0);
}

// @func 0x00128d30 sym=_ZN14BehaviorUseCapD2Ev
// @func 0x00128d80 sym=_ZN14BehaviorUseCapD0Ev
BehaviorUseCap::~BehaviorUseCap()
{
}

// @func 0x00128dd0
U32 BehaviorUseCap::vf_80()
{
    return 0xa0;
}

// @func 0x00128de0 sym=_ZN14BehaviorUseCap17WaitingForNotBusyD2Ev
// @func 0x00128df0 sym=_ZN14BehaviorUseCap17WaitingForNotBusyD0Ev
BehaviorUseCap::WaitingForNotBusy::~WaitingForNotBusy()
{
}

// @func 0x00128e00
void BehaviorUseCap::WaitingForNotBusy::OnEnter()
{
}

// @func 0x00128e10
// Fail (0x19844f7a) without a pack; start playing once the NPC is not busy (slot 0x9b0), unless
// stopped.
bool BehaviorUseCap::WaitingForNotBusy::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (pSelf->sub_01288d0() == NULL) {
        pSelf->sub_010dd90(0x19844f7a);
        return true;
    }
    if (!pSelf->field_f4 && !Unk_NpcBusy9b0(pNpc))
        pSelf->sub_0128900(pNpc);
    return true;
}

// @func 0x00128e70 sym=_ZN14BehaviorUseCap20WaitingToPlayInPlaceD2Ev
// @func 0x00128e80 sym=_ZN14BehaviorUseCap20WaitingToPlayInPlaceD0Ev
BehaviorUseCap::WaitingToPlayInPlace::~WaitingToPlayInPlace()
{
}

// @func 0x00128e90
void BehaviorUseCap::WaitingToPlayInPlace::OnEnter()
{
}

// @func 0x00128ea0
// Fail (0x19844f7a) without a pack; at move state 3 (unless stopped) MoveToActionPack and MovingTo.
bool BehaviorUseCap::WaitingToPlayInPlace::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01288d0();
    if (pAp == NULL) {
        pSelf->sub_010dd90(0x19844f7a);
        return true;
    }
    if (!pSelf->field_f4 && sub_086b7c0(Unk_NpcAsCharacter(pNpc)) == 3) {
        Unk_NavMoveParams params;
        U32 useArg = pSelf->m_params.field_08;   // Q14: read before the block is built [V 0x128ee2]
        params.m_00 = 0.0f;
        params.m_04 = useArg;
        params.m_08 = 0;
        params.m_0c = 0;
        params.m_10 = 0;
        for (int i = 0; i < 5; i++)
            params.m_18[i] = 0;
        MoveToActionPack(Unk_NpcAsCharacter(pNpc), pAp, &params);
        pSelf->sub_01289d0();   // MovingTo
    }
    return true;
}

// @func 0x00128f50 sym=_ZN14BehaviorUseCap8MovingToD2Ev
// @func 0x00128f60 sym=_ZN14BehaviorUseCap8MovingToD0Ev
BehaviorUseCap::MovingTo::~MovingTo()
{
}

// @func 0x00128f70
void BehaviorUseCap::MovingTo::OnEnter()
{
    field_1c = Unk_NpcAsProcess(Self()->m_pNpc)->field_b0->m_frame;
}

// @func 0x00128f90
// Nothing once stopped; at move state 3: WaitingForMultiCapSynchronousPlay when pack slot +0xf8
// says so, else clear configuration bit 2 and start playing; move state 4 fails (0x176a358d).
bool BehaviorUseCap::MovingTo::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01288d0();
    if (pSelf->field_f4)
        return true;
    if (sub_086b7c0(Unk_NpcAsCharacter(pNpc)) == 3) {
        typedef bool (*FnMulti)(Unk_ActionPack*);
        if (Unk_VirtualSlot<FnMulti>(pAp, 0xf8)(pAp)) {
            pSelf->sub_0128c70();   // WaitingForMultiCapSynchronousPlay
            return true;
        }
        *Unk_NpcGetConfiguration(pNpc) &= ~4;
        pSelf->sub_0128900(pNpc);
        return true;
    }
    if (sub_086b7c0(Unk_NpcAsCharacter(pNpc)) == 4) {
        pSelf->sub_010dd90(0x176a358d);
        return false;
    }
    return true;
}

// @func 0x00129080 sym=_ZN14BehaviorUseCap33WaitingForMultiCapSynchronousPlayD2Ev
// @func 0x00129090 sym=_ZN14BehaviorUseCap33WaitingForMultiCapSynchronousPlayD0Ev
BehaviorUseCap::WaitingForMultiCapSynchronousPlay::~WaitingForMultiCapSynchronousPlay()
{
}

// @func 0x001290a0
// Enter: give the controller sub_0090310's value (slot +0x100), then pack slot +0x108 (the NPC).
void BehaviorUseCap::WaitingForMultiCapSynchronousPlay::OnEnter()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01288d0();
    U32 value = sub_0090310(pAp, Unk_NpcAsCharacter(pNpc));
    void* pCtrl = Unk_NpcCapCtrl(pNpc);
    typedef void (*FnSet)(void*, U32);
    Unk_VirtualSlot<FnSet>(pCtrl, 0x100)(pCtrl, value);
    typedef void (*FnJoin)(Unk_ActionPack*, Unk_Npc*);
    Unk_VirtualSlot<FnJoin>(pAp, 0x108)(pAp, pNpc);
}

// @func 0x00129100
// Exit: the pack lookup only (result unused).
void BehaviorUseCap::WaitingForMultiCapSynchronousPlay::OnExit()
{
    Self()->sub_01288d0();
}

// @func 0x00129120
// Unless stopped, once pack slot +0x110 is true: clear configuration bit 2 and start playing.
bool BehaviorUseCap::WaitingForMultiCapSynchronousPlay::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01288d0();
    typedef bool (*FnReady)(Unk_ActionPack*);
    if (!pSelf->field_f4 && Unk_VirtualSlot<FnReady>(pAp, 0x110)(pAp)) {
        *Unk_NpcGetConfiguration(pNpc) &= ~4;
        pSelf->sub_0128900(pNpc);
    }
    return true;
}

// @func 0x001291c0 sym=_ZN14BehaviorUseCap5UsingD2Ev
// @func 0x001291d0 sym=_ZN14BehaviorUseCap5UsingD0Ev
BehaviorUseCap::Using::~Using()
{
}

// @func 0x001291e0
void BehaviorUseCap::Using::OnEnter()
{
}

// @func 0x001291f0
// Exit: slot +0x90 of the interact control of the pack's process, with that process.
void BehaviorUseCap::Using::OnExit()
{
    Unk_ActionPack* pAp = Self()->sub_01288d0();
    if (pAp == NULL)
        return;
    NdGameObject* pObj = sub_07dbfd0(sub_08789f0(pAp));
    if (pObj == NULL)
        return;
    NdInteractControl* pCtrl = (NdInteractControl*)pObj->vf_1e8();
    if (pCtrl == NULL)
        return;
    // unk/nd-interactable.h declares slot +0x90 without arguments; this call passes the object.
    typedef void (*Fn90)(NdInteractControl*, NdGameObject*);
    Unk_VirtualSlot<Fn90>(pCtrl, 0x90)(pCtrl, pObj);
}

// @func 0x00129260
// [N assert function 'Eval', expression 'pConfig', line 0x215.]  Fails (0x45bc380c) without a pack
// or with a disabled one; once stopped, sub_0869fc0(-1).  Exit when the use time has passed since
// the state started (unless pack flag +0xc8 bit 2) or, when the controller may play (slot +0x108),
// on pack flag bit 3; otherwise plays the next weighted entry (slot +0xf8, false; not checked
// for NULL).  sub_00900f0's result is unused.
bool BehaviorUseCap::Using::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01288d0();
    if (pAp == NULL || pAp->m_disabled) {
        pSelf->sub_010dd90(0x45bc380c);
        return false;
    }
    if (pSelf->field_f4) {
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
        return true;
    }
    void* pCtrl = Unk_NpcCapCtrl(pNpc);
    typedef bool (*FnReady)(void*);
    bool ready = Unk_VirtualSlot<FnReady>(pCtrl, 0x108)(pCtrl);
    sub_00900f0(pAp, Unk_NpcAsCharacter(pNpc));
    I32 useTime = pSelf->field_f0;
    if ((useTime > 0 && Unk_NpcAsProcess(Self()->m_pNpc)->field_b0->m_frame - m_startTime > useTime &&
         !(Unk_ApFlagsC8(pAp) & 4)) ||
        (ready && (Unk_ApFlagsC8(pAp) & 8))) {
        pSelf->sub_0128d10();   // Exit
        return true;
    }
    if (!ready)
        return true;
    void* pConfig = Unk_NpcConfigA78(pNpc);
    RECON_ASSERT(pConfig, "pConfig", BEHAVIOR_USE_CAP_FILE, "Eval", 0x215);
    typedef void (*FnPlay)(void*, const Unk_CapWeightedAnim*, bool);
    Unk_VirtualSlot<FnPlay>(pCtrl, 0xf8)(pCtrl, sub_00901d0(pAp, Unk_NpcAsCharacter(pNpc)), false);
    return true;
}

// @func 0x00129400 sym=_ZN14BehaviorUseCap4ExitD2Ev
// @func 0x00129410 sym=_ZN14BehaviorUseCap4ExitD0Ev
BehaviorUseCap::Exit::~Exit()
{
}

// @func 0x00129420
void BehaviorUseCap::Exit::OnEnter()
{
}

// @func 0x00129430
// Complete once the controller is no longer busy (slot +0x60).
bool BehaviorUseCap::Exit::vf_30()
{
    BehaviorUseCap* pSelf = Self();
    void* pCtrl = Unk_NpcCapCtrl(pSelf->m_pNpc);
    typedef bool (*FnBusy)(void*);
    if (!Unk_VirtualSlot<FnBusy>(pCtrl, 0x60)(pCtrl))
        pSelf->sub_010dae0();
    return true;
}

Unk_FsmStateDesc g_15780c0;
Unk_FsmStateDesc g_15780d8;
Unk_FsmStateDesc g_15780f0;
Unk_FsmStateDesc g_1578108;
Unk_FsmStateDesc g_1578120;
Unk_FsmStateDesc g_1578138;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorUseCap", true);
    sub_0beb8e0(&g_1578030, (void*)"BehaviorUseCap", id, (Unk_TypeCreateFn)BehaviorUseCap::TypeFactory, 0x100,
                StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1578030, g_1520448);
    sub_00e9700(&g_15780c0, BehaviorUseCap::WaitingForNotBusy::StateFactory, "WaitingForNotBusy", 3);
    sub_00e9700(&g_15780d8, BehaviorUseCap::WaitingToPlayInPlace::StateFactory, "WaitingToPlayInPlace", 3);
    sub_00e9700(&g_15780f0, BehaviorUseCap::MovingTo::StateFactory, "MovingTo", 3);
    sub_00e9700(&g_1578108, BehaviorUseCap::WaitingForMultiCapSynchronousPlay::StateFactory,
                "WaitingForMultiCapSynchronousPlay", 3);
    sub_00e9700(&g_1578120, BehaviorUseCap::Using::StateFactory, "Using", 3);
    sub_00e9700(&g_1578138, BehaviorUseCap::Exit::StateFactory, "Exit", 3);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00129470 sym=_GLOBAL__sub_I_behavior_use_cap.cpp
// Static initialiser: g_1578028, the BehaviorUseCap type record (parent "BehaviorFsm") and the
// six state records (priority 3).
struct Unk_Init155 { Unk_Init155() { RegisterTypes(); } } s_init155;
}  // namespace
