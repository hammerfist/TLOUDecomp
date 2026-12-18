// t1ps4/src/game/ai/behavior/behavior-scavenge.cpp (TU 152, 0x121ff0..0x123085, 40 functions).
// Reconstruction by o55-gbeh-5.  Path from the assert file string in BehaviorScavengeParams
// ('pNpc'); the parameter class name from that assert's function name; class and state names
// from the type record "BehaviorScavenge" (parent "BehaviorFsm") and the state records
// "MovingTo", "Using", "ExitCap" and "Exit".
//
// BehaviorScavenge (vtable 0x1482fa8, 0x120 bytes, type id 0xfcd4efb1): the NPC goes to a
// cinematic action pack (Unk_ActionPack::kCinematicActionPack), plays the pack's weighted
// animations through the controller at npc +0x610 -> +8 -> +0x30 for a time, then leaves.
//   start    : fail 0x2b563ae9 without a pack; looks at the pack (look/aim mode type 0x1bfdf56c)
//              or uses the parameter mode; MovingTo, or Using when the NPC is already at the pack.
//   MovingTo : MoveToActionPack; Using when the move state is 3, fail 0x176a358d when it is 4.
//   Using    : plays sub_00901d0's animations until the time is up (or, for the special time
//              g_1577ca0.m_noTime, until sub_0748160 reports the NPC's point), then ExitCap.
//   ExitCap  : kills the process found by the spawner's user id; Exit once npc slot 0x9b0 is false.
//   Exit     : complete once the controller is idle (slot 0x60).
// The class declarations are in unk/behavior-params.h (sub_0261960 builds this behaviour).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"      // NdGameObject, sub_07dbfd0
#include "unk/level.h"            // EntitySpawner, Unk_GetPropStringId
#include "unk/ndlib-util.h"       // Unk_TypeRecord
#include "unk/gamelib-script.h"   // sub_0898520, sub_0898540
#include "unk/nav.h"              // Unk_ActionPack, g_167b580, sub_08789d0, sub_08789f0, sub_0899d50
#include "unk/nd-interactable.h"  // NdInteractControl
#include "unk/camera.h"           // sub_0748160
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/behavior-params.h"  // BehaviorScavengeParams, BehaviorScavenge

#define BEHAVIOR_SCAVENGE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-scavenge.cpp"
#define NPC_H_FILE ".\\game/ai/agent/npc.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorScavengeTypeId = 0xfcd4efb1;
static const StringId32 kSpawnerUserIdKey = 0x3b5e6df3;   // spawner property read for field_08 [V]

// Two dwords set by the static initialiser (0 and 0xc0000000) [V 0x122f96]; only +4 is read: a
// use time meaning "until sub_0748160 reports the point" [I role].
struct Unk_1577ca0
{
    I32 field_00;
    I32 m_noTime;
    Unk_1577ca0() : field_00(0), m_noTime((I32)0xc0000000) {}
};
Unk_1577ca0 g_1577ca0;

extern Unk_TypeRecord   g_1577ca8;   // BehaviorScavenge type record
extern Unk_FsmStateDesc g_1577d38;   // "MovingTo"
extern Unk_FsmStateDesc g_1577d50;   // "Using"
extern Unk_FsmStateDesc g_1577d68;   // "ExitCap"
extern Unk_FsmStateDesc g_1577d80;   // "Exit"

// NPC members used here (the Npc layout lives with npc.cpp, TU 105). [V]
static inline U32& Unk_NpcF18Value(Unk_Npc* pNpc)   // npc (+0xf18)->+0x840
{
    return *(U32*)(*(U8**)((U8*)pNpc + 0xf18) + 0x840);
}
static inline U8 Unk_NpcFlags494(Unk_Npc* pNpc) { return *((U8*)pNpc + 0x494); }   // npc +0x494
// The controller that plays the pack's animations: npc +0x610 -> +8 -> +0x30 [V]; slots +0x60
// (busy), +0xf8 (play an animation entry), +0x108 (may play the next one) [I roles].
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
// Cinematic pack +0xbc: use time in seconds (multiplied by 300) [V 0x122690]; the subclass is not declared.
static inline float Unk_ApUseTime(const Unk_ActionPack* pAp) { return *(const float*)((const U8*)pAp + 0xbc); }

// The default sits in an 8-byte slot of the original frames [V rbp-0x20 at 0x12203a].
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_SpawnerUserIdDefault
{
    StringId32 m_value;
};

// The default is stored before the property table is read [V 0x12203a].
static inline StringId32 Unk_SpawnerUserId(const EntitySpawner* pSpawner)
{
    Unk_SpawnerUserIdDefault def;
    def.m_value = 0;
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, kSpawnerUserIdKey);
    return v ? sub_079eba0(v, &def.m_value) : 0;
}

// @func 0x00121ff0 sym=_ZN22BehaviorScavengeParamsC2EPK14Unk_ActionPackj
// No callers (inlined into the behaviour's constructor with pAp NULL).  field_08 only with a pack.
BehaviorScavengeParams::BehaviorScavengeParams(const Unk_ActionPack* pAp, U32 arg)
    : m_typeId(kBehaviorScavengeTypeId), m_hAp(pAp), field_0c(arg), field_50(0)
{
    if (pAp) {
        if (EntitySpawner* pSpawner = sub_08789d0(pAp))
            field_08 = Unk_SpawnerUserId(pSpawner);
    }
}

// @func 0x00122080 sym=_ZN22BehaviorScavengeParamsC2EP7Unk_NpcRK8Unk_Vec4jf
// [N 'BehaviorScavengeParams'].  Picks the nearest cinematic pack within radius of pos (at most
// 0x80 candidates).  NPC flag +0x494 bit 1 selects the special use time.  Caller sub_0261960.
BehaviorScavengeParams::BehaviorScavengeParams(Unk_Npc* pNpc, const Unk_Vec4& pos, U32 arg, float radius)
    : m_typeId(kBehaviorScavengeTypeId), m_hAp(NULL), field_0c(arg), field_50(0)
{
    RECON_ASSERT(pNpc, "pNpc", BEHAVIOR_SCAVENGE_FILE, "BehaviorScavengeParams", 0x26);
    if (Unk_NpcFlags494(pNpc) & 2)
        field_50 = g_1577ca0.m_noTime;
    Unk_ActionPack* aps[0x80];
    // The image passes the full type in ecx (see unk/nav.h): the cast is only for the declared U8.
    U32 count = ((Unk_ActionPackMgrShared*)(void*)&g_167b580)
                    ->FindInRadius(aps, 0x80, (U8)Unk_ActionPack::kCinematicActionPack, pos, radius);
    Unk_ActionPack* pBest = NULL;
    if (count != 0) {
        float bestDist = 3.4028235e38f;
        for (U32 i = 0; i < count; i++) {
            if (aps[i] && aps[i]->m_type == Unk_ActionPack::kCinematicActionPack) {
                Unk_Vec4 apPos = sub_0899d50(aps[i]);
                __m128 d = _mm_sub_ps(pos.m, apPos.m);
                float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
                if (bestDist > dist) {
                    pBest = aps[i];
                    bestDist = dist;
                }
            }
        }
        if (pBest) {
            if (EntitySpawner* pSpawner = sub_08789d0(pBest))
                field_08 = Unk_SpawnerUserId(pSpawner);
        }
    }
    m_hAp = Unk_ApHandle(pBest);
}

// @func 0x001222c0 sym=_ZN16BehaviorScavenge11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorScavenge::$TypeFactory).
void* BehaviorScavenge::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x120);
    new (pMem) BehaviorScavenge(pParams);
    return pMem;
}

// @func 0x00122300 sym=_ZN16BehaviorScavengeC2EPKv
// The parameters are optional (BehaviorPunOptional); field_119 and field_11c are not initialised.
BehaviorScavenge::BehaviorScavenge(const void* pRawParams)
    : BehaviorFsm(kBehaviorScavengeTypeId), m_params(NULL, 0), field_100(0), field_118(false)
{
    m_hObj.m_pRec = NULL;
    m_hObj.m_id = 0;
    if (const BehaviorScavengeParams* pParams = BehaviorPunOptional<BehaviorScavengeParams>(pRawParams, m_typeId))
        m_params = *pParams;
}

// @func 0x00122450
// Look at the pack: its world position, or the position its process's interact control gives
// for it (slot +0x80); look/aim mode "at point", given priority.  Caller vf_50.
void sub_0122450(Unk_Npc* pNpc, Unk_ActionPack* pAp, U32 priority)
{
    Locator loc = pAp->m_frame.GetLocatorWs();
    Unk_Vec4 pos = loc.m_pos;
    if (NdGameObject* pObj = sub_07dbfd0(sub_08789f0(pAp))) {
        NdInteractControl* pCtrl = (NdInteractControl*)pObj->vf_1e8();
        pos = pCtrl->vf_80(pObj, &pos);
    }
    Unk_LookAimAtPoint mode(pos, false);
    sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, priority, -1.0f);
}

// @func 0x00122510
// Start (see the file header).  The spawner property is re-read only when field_08 is already
// set; the process with that user id is remembered in m_hObj.  npc (+0xf18)->+0x840 is saved and
// cleared for the duration.
void BehaviorScavenge::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    Unk_ActionPack* pAp = sub_01226f0();
    if (pAp == NULL) {
        sub_010dd90(0x2b563ae9);
        return;
    }
    field_100 = m_params.field_50;
    field_118 = false;
    field_119 = false;
    field_11c = Unk_NpcF18Value(pNpc);
    m_hObj.m_pRec = NULL;
    m_hObj.m_id = 0;
    EntitySpawner* pSpawner = sub_08789d0(pAp);
    if (pSpawner && m_params.field_08)
        m_params.field_08 = Unk_SpawnerUserId(pSpawner);
    if (Process* pObj = sub_0a7a3d0(&g_1769bb0, m_params.field_08)) {
        // both words are read before either store [V 0x1225dc]
        Unk_ProcessHandleRec* pRec = pObj->m_pHandle;
        U32 id = pObj->field_8c;
        m_hObj.m_pRec = pRec;
        m_hObj.m_id = id;
    }
    Unk_NpcF18Value(pNpc) = 0;
    typedef U32 (*FnModeType)(Unk_LookAimMode*);
    Unk_LookAimMode* pMode = m_params.m_lookAim.Get();
    if (Unk_VirtualSlot<FnModeType>(pMode, 0x28)(pMode) == 0x1bfdf56c)
        sub_0122450(pNpc, pAp, 1);
    else
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", m_params.m_lookAim.Get(), 1, -1.0f);
    if (field_100 <= 0 && field_100 != g_1577ca0.m_noTime)
        field_100 = (I32)(Unk_ApUseTime(pAp) * 300.0f);
    if (Unk_NpcCurrentAp(pNpc) == pAp)
        sub_0122700();   // Using
    else
        sub_0122720();   // MovingTo
}

// @func 0x001226f0
Unk_ActionPack* BehaviorScavenge::sub_01226f0()
{
    return (Unk_ActionPack*)sub_0898540(&m_params.m_hAp);
}

// @func 0x00122700
// No callers (inlined elsewhere).
bool BehaviorScavenge::sub_0122700()
{
    return m_fsm.SetupNextState(&g_1577d50, NULL, 0);
}

// @func 0x00122720
// No callers (inlined elsewhere).
bool BehaviorScavenge::sub_0122720()
{
    return m_fsm.SetupNextState(&g_1577d38, NULL, 0);
}

// @func 0x00122740
// Stop: clear the pack handle, sub_0869fc0(-1) when the NPC is at a cinematic pack, reset look/aim
// priority 1, restore npc (+0xf18)->+0x840, then the base stop.
void BehaviorScavenge::vf_58(Unk_Npc* pNpc)
{
    m_params.m_hAp = Unk_ApHandle(NULL);
    Unk_ActionPack* pCur = Unk_NpcCurrentAp(pNpc);
    if (pCur && pCur->m_type == Unk_ActionPack::kCinematicActionPack)
        sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 1);
    U32* pSaved = &Unk_NpcF18Value(pNpc);
    *pSaved = field_11c;
    BehaviorFsm::vf_58(pNpc);
}

// @func 0x001227e0
// Update: apply a pending state switch, then update the current state.
void BehaviorScavenge::vf_60(Unk_Npc* pNpc)
{
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x00122810
// Events 0x693a259d (field_118) and 0xd6da24a7 (field_119).
void BehaviorScavenge::vf_30(Unk_BehaviorRunner* pNpc, void* pRawEvent)
{
    Unk_Event* pEvent = (Unk_Event*)pRawEvent;
    switch (pEvent->m_message) {
    case 0x693a259d:
        field_118 = true;
        break;
    case 0xd6da24a7:
        field_119 = true;
        break;
    }
}

// @func 0x00122830
void BehaviorScavenge::vf_48()
{
}

// @func 0x00122840 sym=_ZN16BehaviorScavenge8MovingTo12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorScavenge::MovingTo::$StateFactory).
Unk_BehaviorFsmState* BehaviorScavenge::MovingTo::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new MovingTo(pDesc);
}

// @func 0x00122880 sym=_ZN16BehaviorScavenge5Using12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorScavenge::Using::$StateFactory).
Unk_BehaviorFsmState* BehaviorScavenge::Using::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Using(pDesc);
}

// @func 0x001228c0 sym=_ZN16BehaviorScavenge7ExitCap12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorScavenge::ExitCap::$StateFactory).
Unk_BehaviorFsmState* BehaviorScavenge::ExitCap::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new ExitCap(pDesc);
}

// @func 0x00122900
// No callers (inlined elsewhere).
bool BehaviorScavenge::sub_0122900()
{
    return m_fsm.SetupNextState(&g_1577d68, NULL, 0);
}

// @func 0x00122920 sym=_ZN16BehaviorScavenge4Exit12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorScavenge::Exit::$StateFactory).
Unk_BehaviorFsmState* BehaviorScavenge::Exit::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Exit(pDesc);
}

// @func 0x00122960
// No callers (inlined elsewhere).
bool BehaviorScavenge::sub_0122960()
{
    return m_fsm.SetupNextState(&g_1577d80, NULL, 0);
}

// @func 0x00122980 sym=_ZN16BehaviorScavengeD2Ev
// @func 0x001229d0 sym=_ZN16BehaviorScavengeD0Ev
BehaviorScavenge::~BehaviorScavenge()
{
}

// @func 0x00122a20
U32 BehaviorScavenge::vf_80()
{
    return 0xa0;
}

// @func 0x00122a30 sym=_ZN16BehaviorScavenge8MovingToD2Ev
// @func 0x00122a40 sym=_ZN16BehaviorScavenge8MovingToD0Ev
BehaviorScavenge::MovingTo::~MovingTo()
{
}

// @func 0x00122a50
// Enter: MoveToActionPack to the pack (m_04 = params field_0c, everything else zero).
void BehaviorScavenge::MovingTo::OnEnter()
{
    BehaviorScavenge* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01226f0();
    const U32 moveArg = pSelf->m_params.field_0c;   // Q14: read before the stores [V 0x122a72]
    Unk_NavMoveParams params;
    params.m_00 = 0.0f;
    params.m_04 = moveArg;
    params.m_08 = 0;
    params.m_0c = 0;
    params.m_10 = 0;
    for (int i = 0; i < 5; i++)
        params.m_18[i] = 0;
    MoveToActionPack(Unk_NpcAsCharacter(pNpc), pAp, &params);
}

// @func 0x00122ab0
// Update: nothing once field_118 is set; move state 3 clears configuration bit 2 and goes to
// Using; move state 4 fails (0x176a358d).  The pack lookup's result is unused.
bool BehaviorScavenge::MovingTo::vf_30()
{
    BehaviorScavenge* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->sub_01226f0();
    if (pSelf->field_118)
        return true;
    if (sub_086b7c0(Unk_NpcAsCharacter(pNpc)) == 3) {
        *Unk_NpcGetConfiguration(pNpc) &= ~4;
        pSelf->m_fsm.SetupNextState(&g_1577d50, NULL, 0);
        return true;
    }
    if (sub_086b7c0(Unk_NpcAsCharacter(pNpc)) == 4) {
        Self()->sub_010dd90(0x176a358d);
        return false;
    }
    return true;
}

// @func 0x00122b80 sym=_ZN16BehaviorScavenge5UsingD2Ev
// @func 0x00122b90 sym=_ZN16BehaviorScavenge5UsingD0Ev
BehaviorScavenge::Using::~Using()
{
}

// @func 0x00122ba0
// Enter: fail (0x19844f7a) without a pack; play one of the pack's animations (slot +0xf8, true),
// or go to ExitCap when it has none.
void BehaviorScavenge::Using::OnEnter()
{
    BehaviorScavenge* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01226f0();
    if (pAp == NULL) {
        pSelf->sub_010dd90(0x19844f7a);
        return;
    }
    void* pCtrl = Unk_NpcCapCtrl(pNpc);
    if (const Unk_CapWeightedAnim* pAnim = sub_00901d0(pAp, Unk_NpcAsCharacter(pNpc))) {
        typedef void (*FnPlay)(void*, const Unk_CapWeightedAnim*, bool);
        Unk_VirtualSlot<FnPlay>(pCtrl, 0xf8)(pCtrl, pAnim, true);
        return;
    }
    pSelf->m_fsm.SetupNextState(&g_1577d68, NULL, 0);
}

// @func 0x00122c40
// Exit: slot +0x90 of the interact control of the pack's process, with that process.
void BehaviorScavenge::Using::OnExit()
{
    Unk_ActionPack* pAp = Self()->sub_01226f0();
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

// @func 0x00122cb0
// Update: a NULL pack fails (0x2b563ae9) and is then dereferenced anyway (original behaviour, kept);
// a disabled pack fails (0x45bc380c).  Stops (ExitCap) on field_118, on field_119 or when the use
// time has elapsed since the state started; for the special time g_1577ca0.m_noTime it stops when
// sub_0748160 accepts npc slot 0x9a0's point.  Otherwise, when the controller allows it (slot
// +0x108), plays the next animation (slot +0xf8, false), or goes to ExitCap without one.
bool BehaviorScavenge::Using::vf_30()
{
    BehaviorScavenge* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_ActionPack* pAp = pSelf->sub_01226f0();
    if (pAp == NULL)
        pSelf->sub_010dd90(0x2b563ae9);
    if (pAp->m_disabled) {
        Self()->sub_010dd90(0x45bc380c);
        return false;
    }
    if (pSelf->field_118)
        goto exitCap;
    {
        void* pCtrl = Unk_NpcCapCtrl(pNpc);
        if (pSelf->field_100 == g_1577ca0.m_noTime) {
            typedef Unk_Vec4 (*FnPoint)(Unk_Npc*);
            Unk_Vec4 pos = Unk_VirtualSlot<FnPoint>(pNpc, 0x9a0)(pNpc);
            if (sub_0748160(0, &pos, 0.0f))
                goto exitCap;
        } else if (pSelf->field_119 ||
                   Unk_NpcAsProcess(Self()->m_pNpc)->field_b0->m_frame - m_startTime >= pSelf->field_100) {
            goto exitCap;
        }
        typedef bool (*FnReady)(void*);
        if (!Unk_VirtualSlot<FnReady>(pCtrl, 0x108)(pCtrl))
            return true;
        if (const Unk_CapWeightedAnim* pAnim = sub_00901d0(pAp, Unk_NpcAsCharacter(pNpc))) {
            typedef void (*FnPlay)(void*, const Unk_CapWeightedAnim*, bool);
            Unk_VirtualSlot<FnPlay>(pCtrl, 0xf8)(pCtrl, pAnim, false);
            return true;
        }
        pSelf->m_fsm.SetupNextState(&g_1577d68, NULL, 0);
        return true;
    }
exitCap:
    pSelf->m_fsm.SetupNextState(&g_1577d68, NULL, 0);
    return true;
}

// @func 0x00122e10 sym=_ZN16BehaviorScavenge7ExitCapD2Ev
// @func 0x00122e20 sym=_ZN16BehaviorScavenge7ExitCapD0Ev
BehaviorScavenge::ExitCap::~ExitCap()
{
}

// @func 0x00122e30
// Enter: kill the process remembered on start (m_hObj), then sub_0869fc0(-1).
void BehaviorScavenge::ExitCap::OnEnter()
{
    BehaviorScavenge* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (Process* pObj = Unk_ProcessFromHandle(pSelf->m_hObj))
        sub_0a7f5b0(pObj);
    sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
}

// @func 0x00122ed0
// Exit once npc slot 0x9b0 (with 0) is false.
bool BehaviorScavenge::ExitCap::vf_30()
{
    BehaviorScavenge* pSelf = Self();
    typedef bool (*FnBusy)(Unk_Npc*, int);
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (!Unk_VirtualSlot<FnBusy>(pNpc, 0x9b0)(pNpc, 0))
        pSelf->m_fsm.SetupNextState(&g_1577d80, NULL, 0);
    return true;
}

// @func 0x00122f10 sym=_ZN16BehaviorScavenge4ExitD2Ev
// @func 0x00122f20 sym=_ZN16BehaviorScavenge4ExitD0Ev
BehaviorScavenge::Exit::~Exit()
{
}

// @func 0x00122f30
void BehaviorScavenge::Exit::OnEnter()
{
}

// @func 0x00122f40
// Complete once the controller is no longer busy (slot +0x60).
bool BehaviorScavenge::Exit::vf_30()
{
    BehaviorScavenge* pSelf = Self();
    void* pCtrl = Unk_NpcCapCtrl(pSelf->m_pNpc);
    typedef bool (*FnBusy)(void*);
    if (!Unk_VirtualSlot<FnBusy>(pCtrl, 0x60)(pCtrl))
        pSelf->sub_010dae0();
    return true;
}

Unk_FsmStateDesc g_1577d38;
Unk_FsmStateDesc g_1577d50;
Unk_FsmStateDesc g_1577d68;
Unk_FsmStateDesc g_1577d80;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorScavenge", true);
    sub_0beb8e0(&g_1577ca8, (void*)"BehaviorScavenge", id, (Unk_TypeCreateFn)BehaviorScavenge::TypeFactory, 0x120,
                StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577ca8, g_1520448);
    sub_00e9700(&g_1577d38, BehaviorScavenge::MovingTo::StateFactory, "MovingTo", 3);
    sub_00e9700(&g_1577d50, BehaviorScavenge::Using::StateFactory, "Using", 3);
    sub_00e9700(&g_1577d68, BehaviorScavenge::ExitCap::StateFactory, "ExitCap", 3);
    sub_00e9700(&g_1577d80, BehaviorScavenge::Exit::StateFactory, "Exit", 3);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00122f80 sym=_GLOBAL__sub_I_behavior_scavenge.cpp
// Static initialiser: g_1577ca0, the BehaviorScavenge type record (parent "BehaviorFsm") and the
// four state records (priority 3).
struct Unk_Init152 { Unk_Init152() { RegisterTypes(); } } s_init152;
}  // namespace
