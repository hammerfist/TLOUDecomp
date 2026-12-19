// t1ps4/src/game/ai/behavior/behavior-give.cpp (TU 145, 0x1170e0..0x1184f7, 32 functions;
// 32 reconstructed here).  Reconstruction by o55-gbeh-2 and pending3.  Path from the assert file string
// (ShouldFollow, GiveItem, CreateItem); class and state names from the type record
// "BehaviorGive" (registered with parent "Behavior"; the vtable and layout are BehaviorFsm's)
// and the state records "Follow" and "Stand".
//
// BehaviorGive (vtable 0x1482708, 0xd8 bytes, type id 0x158cbc6b): an NPC gives the player an
// item.  On start it follows the player (Follow: a child BehaviorFollow) while ShouldFollow holds
// (NPC flag +0xcd8 bit 7, follow settings from vf_38, EvaluateFollowPosition result 6),
// otherwise stands (Stand).  The item process handle is +0xb0; GiveItem kills that process,
// notifies the pick-up controller and the player's +0x11c0 object.  Event 0xc10c134c asks
// whether a process is the item: the response is field_a8 (type 3).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/script.h"        // LookupPointer
#include "unk/ndlib-util.h"    // BoxedValue::GetPointer, Unk_TypeRecord
#include "unk/game-ai.h"
#include "unk/behavior.h"

#define BEHAVIOR_GIVE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-give.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorGiveTypeId = 0x158cbc6b;

static inline bool Unk_HandleValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

class BehaviorGive : public BehaviorFsm
{
public:
    struct Params   // 0x18 bytes
    {
        Unk_BehaviorId m_typeId;   // +0x00 [V][N]
        Unk_BehaviorId field_04;   // +0x04 [V] item pickup id (key of the sub_02c07f0 list) [I]
        U32 field_08;     // +0x08 [V] passed to the player's +0x11c0 object
        U32 field_0c;     // +0x0c [V] 1..3 selects a call in the update
        U8  field_10 : 1; // +0x10 bit 0 [V] never follow
        U8  pad_10 : 7;   // the copy stops here: 9 bytes from +0x08 [V 0x117225]

        Params();
    };

    class Follow : public Unk_BehaviorFsmState
    {
    public:
        Follow(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Follow();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorGive* Self() const { return (BehaviorGive*)m_pSelf; }
    };

    class Stand : public Unk_BehaviorFsmState
    {
    public:
        Stand(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Stand();
        virtual void OnEnter();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorGive* Self() const { return (BehaviorGive*)m_pSelf; }
    };

    BehaviorGive(const void* pRawParams);
    virtual ~BehaviorGive();
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);
    virtual bool vf_38(Unk_Npc* pNpc, void* pOut);
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);   // 0x117610

    static void* TypeFactory(void* pParams, void* pMem);
    bool CreateItem(Unk_Npc*, const Unk_ItemPickupEntry*);
    void sub_0117c40(Unk_Npc*);
    void sub_0117cf0(Unk_Npc*, U32, U32);
    bool ShouldFollow(Unk_Npc* pNpc);
    bool GoFollow();
    bool GoStand();
    void GiveItem(Unk_Npc* pNpc);
    const Unk_ItemPickupEntry* sub_0117a40();

    U8                m_bCreatedItem : 1;   // +0xa0 bit 0 [V][N 'm_bCreatedItem']
    U8                m_bGiven : 1;         //        bit 1 [V] set by GiveItem [I name]
    U8                field_a0_2 : 1;       //        bit 2 [V] cleared on start
    U8                field_a0_3 : 1;       //        bit 3 [V] set by the update
    U8                pad_a0 : 4;
    U8                pad_a1[3];
    U32               field_a4;             // +0xa4 [V] passed to the player's +0x11c0 object
    U32               field_a8;             // +0xa8 [V] event 0xc10c134c response
    U32               pad_ac;
    Unk_ProcessHandle m_hItem;              // +0xb0 [V] the created item process [I]
    Params            m_params;             // +0xc0 [V]
};   // 0xd8 [V]

extern Unk_TypeRecord   g_1577570;   // BehaviorGive type record
extern Unk_FsmStateDesc g_1577600;   // "Stand"
extern Unk_FsmStateDesc g_1577618;   // "Follow"

// 0x1577568 / 0x157756c: two dwords set by the static initialiser (0, 0x4e753073); +4 is the
// item id asked of the NPC's inventory (slot 0x2d0 object, slot 0x78) [V]; roles [I].
struct Unk_1577568
{
    U32 m_value;
    Unk_1577568(U32 value) : m_value(value) {}
};
static Unk_1577568 g_1577568(0);
static Unk_1577568 g_157756c(0x4e753073);

// @func 0x001170e0 sym=_ZN12BehaviorGive6ParamsC2Ev
// 12 callers (script functions and AI skills).
BehaviorGive::Params::Params() : m_typeId(kBehaviorGiveTypeId), field_04(0), field_08(0), field_0c(0), field_10(0)
{
}

// @func 0x00117100 sym=_ZN12BehaviorGive11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorGive::$TypeFactory).
void* BehaviorGive::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0xd8);
    new (pMem) BehaviorGive(pParams);
    return pMem;
}

// @func 0x00117140 sym=_ZN12BehaviorGiveC2EPKv
BehaviorGive::BehaviorGive(const void* pRawParams) : BehaviorFsm(kBehaviorGiveTypeId), m_hItem{NULL, 0}
{
    const Params* pParams = BehaviorPunRequired<Params>(pRawParams, m_typeId);
    if (pParams)
        m_params = *pParams;
}

// @func 0x00117280
// Start: clear the progress flags and the item, enter Follow or Stand, then the base start.
void BehaviorGive::vf_50(Unk_Npc* pNpc)
{
    m_bCreatedItem = 0;
    m_bGiven = 0;
    field_a0_2 = 0;
    field_a0_3 = 0;
    field_a8 = 0;
    field_a4 = 0;
    m_hItem.m_pRec = NULL;
    m_hItem.m_id = 0;
    // Q14: Schedule Follow and Stand in separate branches.
    if (ShouldFollow(pNpc))
        m_fsm.SetupNextState(&g_1577618, NULL, 0);
    else
        m_fsm.SetupNextState(&g_1577600, NULL, 0);
    BehaviorFsm::vf_50(pNpc);
}

// @func 0x00117300
// [N assert function 'ShouldFollow'].  Not when params bit 0 is set or NPC +0xcd8 bit 7 is
// clear; otherwise asks vf_38 for the follow settings and follows while the evaluation is 6.
bool BehaviorGive::ShouldFollow(Unk_Npc* pNpc)
{
    if (m_params.field_10)
        return false;
    if (!(*(const U16*)((const U8*)pNpc + 0xcd8) & 0x80))   // npc +0xcd8 [V]
        return false;
    Unk_FollowSettings settings;
    if (!vf_38(pNpc, &settings))
        return false;
    RECON_ASSERT(Unk_HandleValid(settings.m_hLeader), "settings.m_hLeader.HandleValid()", BEHAVIOR_GIVE_FILE,
                 "ShouldFollow", 0xdc);
    RECON_ASSERT(settings.m_pDcSettings, "settings.m_pDcSettings", BEHAVIOR_GIVE_FILE, "ShouldFollow", 0xdd);
    Unk_FollowEval eval;
    EvaluateFollowPosition(Unk_NpcAsCharacter(pNpc), &settings, (U8*)pNpc + 0x2bb0, &eval);
    return eval.m_result == 6;
}

// @func 0x00117430
// No callers (inlined elsewhere).
bool BehaviorGive::GoFollow()
{
    return m_fsm.SetupNextState(&g_1577618, NULL, 0);
}

// @func 0x00117450
// No callers (inlined elsewhere).
bool BehaviorGive::GoStand()
{
    return m_fsm.SetupNextState(&g_1577600, NULL, 0);
}

// @func 0x00117470
// Stop: base stop, destroy the child; an item created but not given is given now.
void BehaviorGive::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
    DestroyChildBehavior(pNpc);
    if (m_bCreatedItem && !m_bGiven)
        GiveItem(pNpc);
}

// @func 0x001174c0
// [N assert function 'GiveItem'].  Asserts m_bCreatedItem; kills the item process and calls slot
// 0x98 of the NPC's pick-up controller; tells the player's +0x11c0 object (slot 0x80) about
// field_a4 / params +8 when both are set; marks the item given.
void BehaviorGive::GiveItem(Unk_Npc* pNpc)
{
    RECON_ASSERT(m_bCreatedItem, "m_bCreatedItem", BEHAVIOR_GIVE_FILE, "GiveItem", 0x133);
    if (m_bCreatedItem) {
        U8* pCtrls = *(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8);
        void* pPickUp = *(void**)(pCtrls + 0x98);   // npc +0x610 -> +8 -> +0x98 [V]
        if (Process* pItem = Unk_ProcessFromHandle(m_hItem))
            sub_0a7f5b0(pItem);
        if (pPickUp) {
            typedef void (*FnSlot98)(void*);
            Unk_VirtualSlot<FnSlot98>(pPickUp, 0x98)(pPickUp);
        }
    }
    if (Character* pPlayer = GetPlayer(0)) {
        void* pObj = *(void**)((U8*)pPlayer + 0x11c0);   // player +0x11c0 [V]
        if (pObj && field_a4 && m_params.field_08) {
            typedef void (*FnSlot80)(void*, U32, U32, U64, U64, U64);
            Unk_VirtualSlot<FnSlot80>(pObj, 0x80)(pObj, field_a4, m_params.field_08, 0, 0, 0);
        }
    }
    m_bGiven = 1;
}

// World position of an object; the Locator is a scoped local, so both calls below share one
// stack slot as in the original.
static inline __m128 Unk_PosWs(NdLocatableObject* p)
{
    Locator loc = p->m_boundFrame.GetLocatorWs();
    return loc.m_pos.m;
}

// @func 0x00117970
// a and b are both given and closer than 3 m.  No callers or references.
bool sub_0117970(NdLocatableObject* pA, NdLocatableObject* pB)
{
    if (pB == NULL)
        return false;
    __m128 posB = Unk_PosWs(pB);
    __m128 d = _mm_sub_ps(Unk_PosWs(pA), posB);
    return 3.0f > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));   // Q14: swapped-pair add order
}

// @func 0x00117a40
// The item pickup list entry whose id is params +4, or NULL.  No callers or references.
const Unk_ItemPickupEntry* BehaviorGive::sub_0117a40()
{
    const Unk_ItemPickupList* pList = sub_02c07f0();
    if (pList == NULL || pList->m_count == 0)
        return NULL;
    for (U32 i = 0; i < pList->m_count; i++) {
        if (pList->m_entries[i].m_id == m_params.field_04)
            return &pList->m_entries[i];
    }
    return NULL;
}

#include "unk/facts.h"
Process* sub_07d3b70(void*);
StringId32 GetDcEnumNameId(StringId32, int);
void sub_01b6540(void*,Character*);
void sub_01b6560(void*,Character*);
void sub_01b65b0(void*,Character*);
class ConversationHandle;
extern ConversationHandle g_16207d0;
extern U8 g_1565d90[];
void sub_0016fc0(void*, U32, const FactDictionary*, const ConversationHandle*, void*);

static void* GiveController(Unk_Npc* n)
{
    typedef void* (*Fn)(Unk_Npc*);
    return Unk_VirtualSlot<Fn>(n, 0x2d0)(n);
}

static void* GiveContext(Unk_Npc* n)
{
    auto p = *(void***)((U8*)n + 0xf78);
    return p ? *p : NULL;
}

bool sub_0118050(Character*);

// @func 0x00117610
void BehaviorGive::vf_60(Unk_Npc* n)
{
    if (!GiveController(n))
        return sub_010dd90(0x1eff3f2f);
    if (!m_params.field_04)
        return sub_010dd90(0x73418d8);
    if (!GetPlayer(0))
        return sub_010dd90(0xd53fe50c);
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState)
        ((Unk_BehaviorFsmState*)m_fsm.m_pState)->vf_30();
    if (m_bCreatedItem) {
        if (!m_bGiven && !sub_0118050((Character*)n)) {
            GiveItem(n);
            sub_010dae0();
        }
        return;
    }
    auto player = GetPlayer(0);
    if ((!m_fsm.m_pState || ((Unk_BehaviorFsmState*)m_fsm.m_pState)->m_pDesc != &g_1577600)
        && !sub_0117970((NdLocatableObject*)n, player))
        return;
    const auto item = sub_0117a40();
    if (!item)
        return sub_010dd90(0xd5f9974e);
    if (!CreateItem(n, item))
        return sub_010dd90(0x956e5f0b);
    if (auto context = GiveContext(n)) {
        switch (m_params.field_0c) {
        case 1: sub_01b6560(context, (Character*)n); break;
        case 2: sub_01b65b0(context, (Character*)n); break;
        case 3: sub_01b6540(context, (Character*)n); break;
        }
    }
    sub_0117c40(n);
    sub_0117cf0(n, item->field_0c, item->field_10);
}

// @func 0x00117ab0
bool BehaviorGive::CreateItem(Unk_Npc* n, const Unk_ItemPickupEntry* item)
{
    RECON_ASSERT(item, "pDcItemPickup", BEHAVIOR_GIVE_FILE, "CreateItem", 0x10d);
    if (!item)
        return false;
    struct Spawn {
        Locator first, second;
        Unk_ProcessHandle owner;
        U32 id, field_54, field_58, field_5c;
        U8 flags[8];
        Unk_ProcessHandle other;
    };
    Spawn spawn = {};
    spawn.first = spawn.second = Locator(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    spawn.flags[5] = 0xff;
    spawn.id = item->field_08;
    spawn.flags[0] = 1;
    auto owner = (Process*)n;
    spawn.owner.m_pRec = owner ? owner->m_pHandle : NULL;
    spawn.owner.m_id = owner ? owner->field_8c : 0;
    spawn.field_58 = 0xe446a2ce;
    spawn.field_5c = 0x19d64d2a;
    auto created = sub_07d3b70(&spawn);
    if (!created)
        return false;
    GetDcEnumNameId(0x67f6b010, item->field_0c);
    field_a8 = item->field_08;
    field_a4 = item->field_10;
    m_hItem.m_pRec = created->m_pHandle;
    m_hItem.m_id = created->field_8c;
    m_bCreatedItem = 1;
    U8* controllers = *(U8**)(*(U8**)((U8*)n + 0x610) + 8);
    if (void* pickup = *(void**)(controllers + 0x98)) {
        typedef void (*Fn)(void*, Process*);
        Unk_VirtualSlot<Fn>(pickup, 0xc8)(pickup, created);
    }
    return true;
}

// @func 0x00117c40
void BehaviorGive::sub_0117c40(Unk_Npc* n)
{
    auto controller = GiveController(n);
    if (!controller)
        return;
    auto player = GetPlayer(0);
    if (!player)
        return;
    typedef Locator (*GetLoc)(Character*);
    auto point = Unk_VirtualSlot<GetLoc>(player, 0x7f0)(player).m_pos;
    struct Options {
        U8 pad[0x18];
        U32 mode;
        U8 flags[4];
        Unk_Vec4 limits;
        float duration;
        U32 pad_34;
        void* other;
    };
    Options options = {};
    options.mode = 8;
    options.limits = _mm_setr_ps(-1, 0, -1, -1);
    options.duration = -1;
    typedef void (*Fn)(void*, U32, const Unk_Vec4*, const Options*);
    Unk_VirtualSlot<Fn>(controller, 0x38)(controller, g_157756c.m_value, &point, &options);
    field_a0_3 = 1;
}

// @func 0x00117cf0
void BehaviorGive::sub_0117cf0(Unk_Npc* n, U32 kind, U32 id)
{
    auto player = GetPlayer(0);
    if (!player)
        return;
    FactEntry entries[16];
    FactDictionary dict = {entries, 16, 0};
    auto add = [&](U32 key, U32 value, U32 type) {
        Unk_BoxedValue v = {value, 0, type};
        FactEntry entry(key, v);
        sub_0007480(&dict, &entry);
    };
    add(0xb01c028e, *(U32*)((U8*)n + 0xa8), 3);
    add(0x794b37d3, *(U32*)((U8*)player + 0xa8), 3);
    add(0x25666a68, GetDcEnumNameId(0x67f6b010, kind), 3);
    add(0xa0fa8b7e, id, 3);
    if (auto context = GiveContext(n))
        add(0xec7b17e5, *(U32*)((U8*)context + 0x24) != 0xc0000000, 1);
    sub_0016fc0(g_1565d90, 0xa9ee0471, &dict, &g_16207d0, NULL);
    I32 frames = 1500;
    Unk_Vec4 color(_mm_set1_ps(1));
    sub_0037890(n, "Have some supplies.", &frames, &color);
    field_a0_2 = 1;
}

// @func 0x00118050
// The NPC's slot 0x2d0 object (inventory [I]) holds item g_157756c.m_value (slot 0x78 != -1).
// One caller (in this TU's update).
bool sub_0118050(Character* pNpc)
{
    typedef void* (*FnSlot2d0)(Character*);
    void* pInv = Unk_VirtualSlot<FnSlot2d0>(pNpc, 0x2d0)(pNpc);
    if (pInv == NULL)
        return false;
    typedef I32 (*FnSlot78)(void*, U32);
    return Unk_VirtualSlot<FnSlot78>(pInv, 0x78)(pInv, g_157756c.m_value) != -1;
}

// @func 0x00118080
// Event 0xc10c134c with param 0 == the item process: respond field_a8 as a string id (type 3).
void BehaviorGive::vf_30(Unk_BehaviorRunner* pNpc, void* pRawEvent)
{
    Unk_Event* pEvent = (Unk_Event*)pRawEvent;
    if (pEvent->m_message != 0xc10c134c)
        return;
    const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
    void* p = Unk_AsBoxed(p0)->GetPointer();
    if (p == Unk_ProcessFromHandle(m_hItem)) {
        *(U32*)&pEvent->m_response.m_value = field_a8;
        pEvent->m_response.m_type = 3;
    }
}

// @func 0x00118160
// Follow settings: the child's, else the player handle (sub_04aac00(0)) and the DC record
// 0x298ea3e.  True when the leader handle is valid and the record exists.
bool BehaviorGive::vf_38(Unk_Npc* pNpc, void* pOut)
{
    Unk_FollowSettings* pSettings = (Unk_FollowSettings*)pOut;
    if (!Behavior::vf_38(pNpc, pOut)) {
        Unk_ProcessHandle hPlayer = sub_04aac00(0);   // only the record and the id are stored [V]
        pSettings->m_hLeader.m_pRec = hPlayer.m_pRec;
        pSettings->m_hLeader.m_id = hPlayer.m_id;
        pSettings->m_pDcSettings = LookupPointer(0x298ea3e);
    }
    const Unk_ProcessHandle& h = pSettings->m_hLeader;
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess &&
           ((h.m_pRec->m_pProcess->field_8c == h.m_id) & (pSettings->m_pDcSettings != NULL));
}

// @func 0x001181d0 sym=_ZN12BehaviorGive6Follow12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorGive::Follow::$StateFactory).
Unk_BehaviorFsmState* BehaviorGive::Follow::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Follow(pDesc);
}

// @func 0x00118210 sym=_ZN12BehaviorGive5Stand12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorGive::Stand::$StateFactory).
Unk_BehaviorFsmState* BehaviorGive::Stand::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Stand(pDesc);
}

// @func 0x00118250 sym=_ZN12BehaviorGiveD2Ev
// @func 0x00118280 sym=_ZN12BehaviorGiveD0Ev
BehaviorGive::~BehaviorGive()
{
}

// @func 0x001182c0 sym=_ZN12BehaviorGive6FollowD2Ev
// @func 0x001182d0 sym=_ZN12BehaviorGive6FollowD0Ev
BehaviorGive::Follow::~Follow()
{
}

// @func 0x001182e0
// Enter: replace the child with a new BehaviorFollow (default parameters).
void BehaviorGive::Follow::OnEnter()
{
    BehaviorGive* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->sub_010df00(pNpc);
    BehaviorFollow::Params params;
    BehaviorFollow* pFollow = new BehaviorFollow(&params);
    pSelf->ChangeChildBehavior(pNpc, pFollow);
}

// @func 0x00118350
void BehaviorGive::Follow::OnExit()
{
    BehaviorGive* pSelf = Self();
    pSelf->DestroyChildBehavior(pSelf->m_pNpc);
}

// @func 0x00118360
// Stand once the child is gone or completed; fail (0xcd61a278) when it failed.
bool BehaviorGive::Follow::vf_30()
{
    BehaviorGive* pSelf = Self();
    Behavior* pChild = pSelf->m_pChildBehavior;
    // Q14: Let a missing or completed child take the same state transition.
    if (pChild && pChild->m_status != Behavior::kStatusCompleted) {
        if (pChild->m_status == Behavior::kStatusFailed)
            pSelf->sub_010dd90(0xcd61a278);
    } else {
        pSelf->m_fsm.SetupNextState(&g_1577600, NULL, 0);
    }
    return true;
}

// @func 0x001183b0 sym=_ZN12BehaviorGive5StandD2Ev
// @func 0x001183c0 sym=_ZN12BehaviorGive5StandD0Ev
BehaviorGive::Stand::~Stand()
{
}

// @func 0x001183d0
void BehaviorGive::Stand::OnEnter()
{
    sub_0869fc0(Unk_NpcAsCharacter(Self()->m_pNpc), 1.0f);
}

// @func 0x001183f0
// Follow again when ShouldFollow holds.
bool BehaviorGive::Stand::vf_30()
{
    BehaviorGive* pSelf = Self();
    if (pSelf->ShouldFollow(pSelf->m_pNpc))
        pSelf->m_fsm.SetupNextState(&g_1577618, NULL, 0);
    return true;
}

Unk_FsmStateDesc g_1577600;
Unk_FsmStateDesc g_1577618;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorGive", true);
    sub_0beb8e0(&g_1577570, (void*)"BehaviorGive", id, (Unk_TypeCreateFn)BehaviorGive::TypeFactory, 0xd8,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577570, g_1520448);
    sub_00e9700(&g_1577618, BehaviorGive::Follow::StateFactory, "Follow", 3);
    sub_00e9700(&g_1577600, BehaviorGive::Stand::StateFactory, "Stand", 3);
}

// @func 0x00118430 sym=_GLOBAL__sub_I_behavior_give.cpp
// Static initialiser: g_1577568, the BehaviorGive type record (parent "Behavior") and the two
// state records (priority 3).
static struct Unk_Init145 { Unk_Init145() { RegisterTypes(); } } s_init145;
