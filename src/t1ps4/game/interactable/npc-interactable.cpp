// t1ps4/src/game/interactable/npc-interactable.cpp (TU 357, 0x2cce30..0x2cd3ab, 14 functions).
// Reconstruction by opus55-speech-1.  Path and Init from the assert strings.
//
// An NdInteractControl subclass (vtable 0x14a23a0, base unk/nd-interactable.h) for
// interacting with an NPC that carries an inventory item (pickup from a body): the item
// id (from the NPC configuration +0x94) and its count, and a "taken" flag.  Interacting
// gives the item to the player's inventory; the ragdoll variant copies the state of the
// source NPC's control (message 'RagdollInteractable::Init(): Source NPC has no
// InteractControl').
//
// Class name INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/nd-interactable.h"  // NdInteractControl

#define NPC_INTERACTABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/npc-interactable.cpp"

// player-inventory.cpp / game-inventory.cpp: item definitions by id [I].
void* sub_045a0d0(U32 itemId);
U32   sub_0089060(void* pItem);                 // default count [I]
U32   sub_008aa00(void* pItem, U32 arg);        // prompt id (not taken) [I]
U32   sub_008aa20(void* pItem, StringId32 def); // prompt id (taken) [I]

// The player's inventory (player +0x11c0); only the two slots used here.
class Unk_PlayerInventory
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual void v60(); virtual void v68(); virtual void v70(); virtual void v78();
    virtual void AddItem(U32 itemId, U32 count, bool a, U32 b, U32 c);   // +0x80 [I]
    virtual void v88(); virtual void v90(); virtual void v98(); virtual void va0();
    virtual void va8(); virtual void vb0(); virtual void vb8(); virtual void vc0();
    virtual void vc8(); virtual void vd0(); virtual void vd8(); virtual void ve0();
    virtual bool IsFull(U32 itemId);                                     // +0xe8 [I] blocks the pickup
};
struct Unk_PlayerView
{
    U8                   pad_00[0x11c0];
    Unk_PlayerInventory* m_pInventory;   // +0x11c0 [V]
};
Unk_PlayerView* sub_049c950(Process* p);   // player.cpp: checked downcast to the player [I]

// net-event-pickup.cpp: networked pickup request.
void sub_041d1a0(Process* pWho, StringId32 objUserId);
extern U8 g_15dee08[];   // net game state; byte +0x32 set in network games [I]

Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
void sub_0becb40(void** p, void* v);   // boxedvalue.cpp: store a pointer-sized word

// npc.h: Npc::GetConfiguration() (inlined; assert in npc.h line 0x304).
struct Unk_NpcConfiguration
{
    U8  pad_00[0x94];
    U32 m_itemId;   // +0x94 [V] item carried by the NPC
};
static inline const Unk_NpcConfiguration* Unk_NpcGetConfiguration(Process* pNpc)
{
    Unk_NpcConfiguration* pConfig = *(Unk_NpcConfiguration**)((U8*)pNpc + 0xf30);
    RECON_ASSERT(pConfig, "m_pConfiguration", ".\\game/ai/agent/npc.h", "GetConfiguration", 0x304);
    return *(Unk_NpcConfiguration**)((U8*)pNpc + 0xf30);
}

class Unk_NpcInteractControl : public NdInteractControl
{
public:
    virtual ~Unk_NpcInteractControl();
    virtual I32    vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id);
    virtual void   vf_10(Process* pObj, Process* pWho, bool a);
    virtual void   vf_20(Process* pObj);
    virtual void   vf_28(Process* pObj, Process* pWho, bool a, bool b);
    virtual __m128 vf_58(const void* a, const void* b);
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);
    virtual U32    vf_98(const void* a, Process* pWho);
    virtual U32    vf_a8(const void* a);

    U32  sub_02cce30(Process* pNpc);
    U32  sub_02ccf30(Process* pObj, Process* pSrcNpc);
    void sub_02ccff0();
    bool sub_02cd1a0(Process* pWho);

    U8  m_taken;       // +0x68 [V]
    U8  pad_69[3];
    U32 m_itemId;      // +0x6c [V]
    U32 m_itemCount;   // +0x70 [V]
    U32 pad_74;
};

// @func 0x002cce30
// Set up from the NPC's configuration (caller sub_00bded0).
U32 Unk_NpcInteractControl::sub_02cce30(Process* pNpc)
{
    m_taken = 0;
    m_itemCount = 0;
    m_itemId = Unk_NpcGetConfiguration(pNpc)->m_itemId;
    if (m_itemId != 0) {
        void* pItem = sub_045a0d0(m_itemId);
        m_itemCount = pItem ? sub_0089060(pItem) : 0;
    }
    Unk_SpawnInfo_14ed1f0 info(pNpc->field_30);
    NdInteractControl::vf_b0(pNpc, &info, 0x506a841a, true, true);
    sub_07af250(true, false);
    return 0;
}

// @func 0x002ccf30
// Init (string-evidence): copy the item state and the control of the source NPC (the
// ragdoll case; caller sub_0044fe0).
U32 Unk_NpcInteractControl::sub_02ccf30(Process* pObj, Process* pSrcNpc)
{
    // INFERRED: the source NPC embeds the same control at +0x43c0.
    const Unk_NpcInteractControl* pSrc = (const Unk_NpcInteractControl*)((U8*)pSrcNpc + 0x43c0);
    m_taken     = pSrc->m_taken;
    m_itemCount = pSrc->m_itemCount;
    m_itemId    = pSrc->m_itemId;

    typedef NdInteractControl* (*Unk_GetInteractControlFn)(Process*);
    NdInteractControl* pNpcInteractCtrl = (*(Unk_GetInteractControlFn**)pSrcNpc)[0x1e8 / 8](pSrcNpc);
    RECON_ASSERTF(pNpcInteractCtrl, "pNpcInteractCtrl", NPC_INTERACTABLE_FILE, "Init", 0x42,
                  "RagdollInteractable::Init(): Source NPC has no InteractControl");
    Init(pNpcInteractCtrl);
    sub_07af250(true, false);
    return 0;
}

// @func 0x002ccff0
void Unk_NpcInteractControl::sub_02ccff0()
{
    sub_07af250(false, false);
}

// @func 0x002cd000
U32 Unk_NpcInteractControl::vf_a8(const void* a)
{
    return m_itemCount;
}

// @func 0x002cd010
void Unk_NpcInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    vf_b8(a, b, d, true, false);
}

// @func 0x002cd030
// Interact: give the item to the player (or request it over the network).
void Unk_NpcInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    Unk_PlayerView* pPlayer = sub_049c950(pWho);
    if (pPlayer == NULL || pPlayer->m_pInventory->IsFull(m_itemId))
        return;
    if (g_15dee08[0x32]) {
        sub_041d1a0(pWho, pObj->field_a8);
        return;
    }
    Locator loc = ((BoundFrame*)((U8*)pObj + 0xd0))->GetLocatorWs();
    Unk_ProcessHandleRec* pObjRec = NULL;
    U32 objId = 0;
    if (pObj) {
        pObjRec = pObj->m_pHandle;
        objId   = pObj->field_8c;
    }
    Unk_ProcessHandleRec* pWhoRec = NULL;
    U64 whoId = 0;
    if (pWho) {
        pWhoRec = pWho->m_pHandle;
        whoId   = pWho->field_8c;
    }
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 0xc;   // locator [I]
    sub_0becb40((void**)&p0.m_value, &loc);
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    Unk_BoxedValue ret;
    sub_0a71ca0(&ret, pObjRec, objId, 0x4825a9f1, pWhoRec, (U32)whoId, &p0, &p1, &p2, &p3);
}

// @func 0x002cd1a0
// Can pWho take the item?  No callers found.
bool Unk_NpcInteractControl::sub_02cd1a0(Process* pWho)
{
    if (Unk_PlayerView* pPlayer = sub_049c950(pWho)) {
        if (!pPlayer->m_pInventory->IsFull(m_itemId))
            return true;
    }
    return false;
}

// @func 0x002cd1e0
void Unk_NpcInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002cd1f0
// Prompt id for the item.
U32 Unk_NpcInteractControl::vf_98(const void* a, Process* pWho)
{
    void* pItem = sub_045a0d0(m_itemId);
    if (pItem == NULL)
        return 0x9bdcabe0;
    if (m_taken)
        return sub_008aa20(pItem, 0x9bdcabe0);
    return sub_008aa00(pItem, 0);
}

// @func 0x002cd240
// Availability: 1 while untaken, enabled and the player has room, else -1.
I32 Unk_NpcInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    Process* pWho = Unk_ProcessFromHandle(pRec, id);
    if (m_taken || !sub_07ae640())
        return -1;
    Unk_PlayerView* pPlayer = sub_049c950(pWho);
    if (pPlayer == NULL)
        return -1;
    return pPlayer->m_pInventory->IsFull(m_itemId) ? -1 : 1;
}

// @func 0x002cd310
__m128 Unk_NpcInteractControl::vf_58(const void* a, const void* b)
{
    if (m_taken)
        return _mm_setr_ps(3.402823466e+38f, 1.0f, 0.0f, 0.0f);   // (FLT_MAX, 1, 0, 0)
    return vf_c8(a, b, 1);
}

// @func 0x002cd330
// Interaction done: mark taken and add the item to the player's inventory.
void Unk_NpcInteractControl::vf_10(Process* pObj, Process* pWho, bool a)
{
    m_taken = 1;
    Unk_PlayerView* pPlayer = sub_049c950(pWho);
    if (pPlayer && m_itemId)
        pPlayer->m_pInventory->AddItem(m_itemId, m_itemCount, true, 0, 0);
}

// @func 0x002cd380 sym=_ZN22Unk_NpcInteractControlD1Ev
Unk_NpcInteractControl::~Unk_NpcInteractControl()
{
}

// @func 0x002cd390 sym=_ZN22Unk_NpcInteractControlD0Ev
