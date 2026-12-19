// t1ps4/src/game/interactable/item-pickup.cpp (TU 355, 0x2c0760..0x2c1ac5, 25 functions).
// Reconstruction by o55-gint-1.  Path from the assert strings ('m_pInteractCtrl' in Init,
// 'pData' in SpawnFromSaveNoLock, 'pSelf' in GetHudAmmoCount).
//
// ItemPickup (type record g_158b760, vtable 0x14a1138, 0x520 bytes, parent ProcessPickup; class
// declarations in unk/game-interactable.h): a pickup whose item comes from the DC list of item
// pickups (LookupPointer 0x95dc9038 in network games, else 0x8700224c; entries keyed by the
// spawn key 0xb9458182).  The amount is the spawn key 0x7ae5b88d or a random value in the
// entry's range, scaled by the difficulty setting for entry kinds 0/1.  In single-player games
// the pickup keeps a per-level save record (serial-save-data.cpp).
//
// Added by gp2: availability, restore and interaction. 0x2c1840 (GetHudAmmoCount) reconstructed by o55-gint-3 after
// NdInteractControl::vf_a8 got its argument.
//
// Names with image evidence: ItemPickup, ItemPickup::Active (type / state records), Init,
// GetHudAmmoCount (assert function names), m_pInteractCtrl (assert expression).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/script.h"             // LookupPointer
#include "unk/memory.h"             // sub_0c6f800
#include "unk/level.h"              // Level, sub_079f680
#include "unk/startup.h"            // g_1524a70
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // ProcessPickup, ItemPickup
#include "unk/game-ai.h"            // Unk_ItemPickupList, g_15dee08
#include "unk/save.h"               // g_16107e8, sub_06d1160 ...

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define ITEM_PICKUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/item-pickup.cpp"

Unk_TypeRecord  g_158b760;   // type record "ItemPickup"
Unk_StateRecord g_158b7f0;   // ItemPickup "Active", priority 6

// Save data handed in the spawn info (+0x28) when the pickup is restored (file-local view: only
// the members read by Init) [V 0x2c09b4..0x2c0c68].
struct Unk_ItemPickupSpawnSave
{
    U8  pad_00[0x14];
    U32 m_itemId;     // +0x14 -> m_itemId
    U32 field_18;     // +0x18 -> field_500
    U32 m_levelId;    // +0x1c level name id (sub_079f680)
    I32 m_amount;     // +0x20 -> m_amount
    U8  field_24;     // +0x24 -> field_50d
    U8  field_25;     // +0x25 -> field_50e
    U8  field_26;     // +0x26 passed to sub_02c0d10 as (field_26 == 0)
};

// Per-level save record written by sub_02c0d10 (0x40 bytes passed) [V 0x2c0d62..0x2c0dcb].
struct Unk_ItemPickupSaveRecord
{
    Locator m_loc;        // +0x00 locator (world)
    U32     m_itemId;     // +0x20
    U32     field_24;     // +0x24 vf_260()
    U32     field_28;     // +0x28 field_500
    U32     m_defId;      // +0x2c interact control m_defId
    I32     m_amount;     // +0x30
    U8      field_34;     // +0x34 field_50d
    U8      pad_35[0xb];
};

// Typed calls of spawn-info getter slots +0x08 / +0x10 / +0x20.
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

static inline bool Unk_IsItemPickup(const Process* p)
{
    return Unk_TypeRecordIsA(p->field_38, &g_158b760);
}

// @func 0x002c0760 sym=_ZL18ItemPickup_FactoryPvS_
// Name: DB 'ItemPickup::$TypeFactory' [string-evidence: type record].
static void* ItemPickup_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ItemPickup));
    return new (b) ItemPickup;
}

// @func 0x002c07f0
const Unk_ItemPickupList* sub_02c07f0()
{
    return (const Unk_ItemPickupList*)LookupPointer(g_15dee08[0x32] ? 0x95dc9038 : 0x8700224c);
}

// @func 0x002c0810
ItemPickup* sub_02c0810(Process* p)
{
    if (p && Unk_IsItemPickup(p))
        return (ItemPickup*)p;
    return NULL;
}

// @func 0x002c0850
const ItemPickup* sub_02c0850(const Process* p)
{
    if (p && Unk_IsItemPickup(p))
        return (const ItemPickup*)p;
    return NULL;
}

// @func 0x002c0890
ItemPickup::ItemPickup()
{
    field_500 = 0;
}

// @func 0x002c0940 sym=_ZN10ItemPickupD0Ev

// @func 0x002c0900 sym=_ZN10ItemPickupD1Ev
ItemPickup::~ItemPickup()
{
}

// Entry of the DC list with the pickup's m_itemId (inline find).
static inline const Unk_ItemPickupEntry* Unk_FindItemPickupEntry(const ItemPickup* p)
{
    const Unk_ItemPickupList* pList = sub_02c07f0();
    if (pList) {
        for (U32 i = 0; i < pList->m_count; i++) {
            if (pList->m_entries[i].m_id == p->m_itemId)
                return &pList->m_entries[i];
        }
    }
    return NULL;
}

// @func 0x002c0980
// Name: Init [string-evidence: assert function name].
I32 ItemPickup::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    I32 result = ProcessPickup::vf_60(pInfo);
    if (result > 0)
        return result;
    m_flags |= 0x2000000;

    const Unk_ItemPickupSpawnSave* pSave = (const Unk_ItemPickupSpawnSave*)pInfo->field_28;
    if (pSave) {
        m_itemId = pSave->m_itemId;
        field_500 = pSave->field_18;
        m_amount = pSave->m_amount;
        field_50d = pSave->field_24;
        field_50e = pSave->field_25;
    } else {
        const U32 defId = 0;
        m_itemId = Unk_InfoGetU32(pInfo, 0xb9458182, &defId);
        const I32 defAmount = -1;
        m_amount = Unk_InfoGetI32(pInfo, 0x7ae5b88d, &defAmount);
        const I32 def50d = 0;
        field_50d = Unk_InfoGetI32(pInfo, 0xa488ec77, &def50d) != 0;
        const bool def50e = false;
        field_50e = Unk_InfoGetBool(pInfo, 0x7d7dfda0, &def50e);
    }

    const Unk_ItemPickupEntry* pEntry = Unk_FindItemPickupEntry(this);
    if (!pEntry) {
        const Unk_ItemPickupList* pList = sub_02c07f0();
        if (!pList)
            return 0xcf10002;
        const StringId32 nameId = ((Unk_SpawnInfo_14ed1f0*)pInfo)->sub_0a6ecf0();
        U32 i = 0;
        for (;;) {
            if (i >= pList->m_count)
                return 0xcf10002;
            if (pList->m_entries[i].field_08 == nameId)
                break;
            i++;
        }
        pEntry = &pList->m_entries[i];
        m_itemId = pEntry->m_id;
    }

    RECON_ASSERT(m_pInteractCtrl, "m_pInteractCtrl", ITEM_PICKUP_FILE, "Init", 0x67);
    if (pEntry->field_0c == 1)
        m_pInteractCtrl->sub_07ae5f0(0x506a841a);
    field_420 = pEntry->field_04;

    if (m_amount < 0) {
        const I32 lo = pEntry->field_14;
        const I32 hi = pEntry->field_18;
        if (hi > lo)
            m_amount = sub_0c6f800() % (U32)(hi + 1 - lo) + lo;
        else
            m_amount = lo;
    }
    if (pEntry->field_0c <= 1 && g_15198f8.sub_00727f0() >= 5) {
        const float amount = (float)m_amount;
        const __m128 scaled = _mm_set_ss(amount * *(const float*)(g_15198f8.sub_0072830() + 0x7c));
        m_amount = (I32)_mm_cvtss_f32(_mm_ceil_ss(scaled, scaled));   // ceilf (vroundss 0xa)
    }
    if (g_15198f8.sub_00727f0() <= 3) {
        const U32 shimmerId = pEntry->field_28;
        sub_07ddf80(this, 1.0f);
        sub_07dde20(this, shimmerId, true);
    }

    result = 0;
    if (pSave) {
        Level* pLevel = sub_079f680(g_1524a70.field_48, pSave->m_levelId);
        if (pLevel) {
            sub_0a7f3f0(this, pLevel);
            sub_02c0d10(pSave->field_26 == 0);
        }
    }
    return result;
}

// @func 0x002c0c90
const Unk_ItemPickupEntry* ItemPickup::sub_02c0c90() const
{
    // Q14: Use this loop form to match the index and address calculation.
    const Unk_ItemPickupList* pList = sub_02c07f0();
    if (pList) {
        auto entry = pList->m_entries;
        for (U32 i = 0; i < pList->m_count; ++i, ++entry) {
            if (entry->m_id == m_itemId)
                return entry;
        }
    }
    return NULL;
}

// @func 0x002c0d10
// INFERRED: writes the pickup's per-level save record (single-player games only).
bool ItemPickup::sub_02c0d10(bool b)
{
    if (g_15dee08[0x32])
        return false;
    Level* pLevel = (Level*)m_pLevel;
    if (!pLevel)
        return false;
    if (!pLevel->m_nameId)
        return false;
    Unk_ItemPickupSaveRecord rec;
    rec.m_loc = m_boundFrame.GetLocatorWs();
    rec.m_itemId = m_itemId;
    rec.field_24 = vf_260();
    rec.field_28 = field_500;
    rec.m_defId = ((NdInteractControl*)vf_1e8())->m_defId;
    rec.m_amount = m_amount;
    rec.field_34 = field_50d;
    if (b)
        sub_06d1160(&g_16107e8, field_a8, field_30, pLevel->m_nameId, &rec, sizeof(rec));
    else
        sub_06d11c0(&g_16107e8, field_a8, field_30, pLevel->m_nameId, &rec, sizeof(rec));
    return true;
}

// @func 0x002c0e00
// OnKillProcess: drops the per-level save record first.
void ItemPickup::vf_158()
{
    if (!g_15dee08[0x32]) {
        Level* pLevel = (Level*)m_pLevel;
        if (pLevel && pLevel->m_nameId)
            sub_06d1bf0(&g_16107e8, field_a8, field_30, pLevel->m_nameId);
    }
    ProcessPickup::vf_158();
}

// @func 0x002c0e50
bool ItemPickup::sub_02c0e50()
{
    if (g_15dee08[0x32])
        return false;
    Level* pLevel = (Level*)m_pLevel;
    if (!pLevel)
        return false;
    if (!pLevel->m_nameId)
        return false;
    return sub_06d1bf0(&g_16107e8, field_a8, field_30, pLevel->m_nameId);
}

// @func 0x002c1840
// Name: GetHudAmmoCount [string-evidence: assert function name].  The pickup's amount, or the
// base value (0) while the pickup is in state 0x8eb432dc / 0xaaa290e1.
U32 Unk_ItemPickupInteractControl::vf_a8(const void* a)
{
    ItemPickup* pSelf = sub_02c0810((Process*)a);
    RECON_ASSERT(pSelf, "pSelf", ITEM_PICKUP_FILE, "GetHudAmmoCount", 0x186);
    if (sub_02d8fe0(pSelf))
        return Unk_PickupInteractControl::vf_a8(a);
    return pSelf->m_amount;
}

// @func 0x002c18f0
Unk_ProcessStateObj* ItemPickup::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002c1920
void ItemPickup::vf_58()
{
    sub_0a802a0(this, &g_158b7f0);
}

// @func 0x002c1940 sym=_ZN29Unk_ItemPickupInteractControlD0Ev

// @func 0x002c1930 sym=_ZN29Unk_ItemPickupInteractControlD1Ev
Unk_ItemPickupInteractControl::~Unk_ItemPickupInteractControl()
{
}

// @func 0x002c1960
Unk_PickupInteractControl* ItemPickup::vf_6a0()
{
    return new Unk_ItemPickupInteractControl;
}

// @func 0x002c19b0 sym=_ZN10ItemPickup6ActiveD0Ev

// @func 0x002c19a0 sym=_ZN10ItemPickup6ActiveD1Ev
ItemPickup::Active::~Active()
{
}

// @func 0x002c19d0
void ItemPickup::Active::Update()
{
    NdDrawableObject::Active::Update();
    ItemPickup* pSelf = (ItemPickup*)m_pOwner;
    ((NdInteractControl*)pSelf->vf_1e8())->vf_20(m_pOwner);
}

// @func 0x002c1a10 sym=_GLOBAL__sub_I_item_pickup.cpp
// Static initialiser: type "ItemPickup" (parent ProcessPickup, 0x10000), state "Active" (6).
static struct Unk_158b758 { U32 m_value; Unk_158b758() : m_value(0) {} } s_158b758;   // UNRESOLVED
static void RegisterTypes()
{
    static const char kName[] = "ItemPickup";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_158b760, (void*)kName, id, ItemPickup_Factory, 0x10000,
                StringToStringId("ProcessPickup", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_158b760, g_1520448);
    sub_001b9a0(&g_158b7f0, kName, "Active", ItemPickup::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init355 { Unk_Init355() { RegisterTypes(); } } s_init355;

#include "unk/interaction-fields.h"
#include "unk/facts.h"
#include "unk/common-audio.h"
#include "unk/sfx-process.h"
#include <string.h>

extern U8 g_15f5110[];
bool sub_037cd90();
Process* sub_067b840(Process*);
void sub_0436630(Process*,void*);
void sub_06c3a20(NdGameObject*,Process*,U32,U32,U32);
void sub_068d8b0(NdGameObject*);

namespace {
using namespace Unk_Interaction;
inline void* npcInventory(Process* who)
{
    Character* npc=sub_0095ba0(who);
    return npc ? ptr(ptr(ptr(npc,0x610),8),0xb0) : nullptr;
}
inline void* specialEntry(Process* player)
{
    void* entry=slot<void*>(ptr(player,0x1088),0x420,0xfc346332u);
    return entry && at<U8>(entry,0x28) ? entry : nullptr;
}
inline Process* specialOwner(Process* player,void* entry)
{
    return sub_067b840(slot<Process*>(ptr(player,0x1088),0x108,at<U32>(entry,0x2c)));
}
}

// @func 0x002c0ea0
bool ItemPickup::vf_698(Process* who)
{
    using namespace Unk_Interaction;
    auto* e=Unk_FindItemPickupEntry(this);
    if (!e) return false;
    switch (e->field_0c) {
    case 1:
        if (g_15f5110[0x39] && !sub_037cd90()) return true;
        // fall through
    case 0: case 2: case 4:
        if (auto* p=sub_049c950(who)) return !slot<bool>(ptr(p,0x11c0),0xe8,e->field_10);
        if (auto* inventory=npcInventory(who)) return !slot<bool>(inventory,0xd8,e->field_10);
        return false;
    case 3:
        if (auto* p=sub_049c950(who)) return slot<float>(ptr(p,0x3e8),0x108)<1;
        return false;
    case 5:
        if (auto* p=sub_049c950(who)) return !slot<bool>(ptr(p,0x11c0),0x180,e->field_10);
        return false;
    case 7: return true;
    case 8:
        if (auto* p=sub_049c950(who)) {
            if (void* entry=specialEntry(p)) {
                if (auto* owner=specialOwner(p,entry)) return at<I32>(owner,0x9b0)<=0;
                return !at<U32>(entry,0x24);
            }
        }
        return false;
    default: return false;
    }
}

// @func 0x002c1090
void sub_02c1090(StringId32 levelId,const U8* pData)
{
    RECON_ASSERT(pData,"pData",ITEM_PICKUP_FILE,"SpawnFromSaveNoLock",0x10a);
    Unk_ItemPickupSaveRecord rec;
    memcpy(&rec,pData,64);
    Unk_ItemPickupSpawnSave save;
    memset(&save,0,13);
    *(U32*)(save.pad_00+0x10)=rec.m_defId;
    save.m_itemId=rec.m_itemId;
    save.field_18=rec.field_28;
    save.m_levelId=levelId;
    save.m_amount=rec.m_amount;
    save.field_24=rec.field_34;
    save.field_25=0;
    save.field_26=1;
    Unk_SpawnInfo_14ed1f0 info(0x5904944a,g_1769bb0.field_f8,&rec.m_loc,&save);
    info.field_60=rec.field_24;
    sub_0a80bb0(&info,nullptr);
}

// @func 0x002c11b0
void Unk_ItemPickupInteractControl::vf_10(Process* obj,Process* who,const Unk_InteractAnimArgs* pArgs)
{
    using namespace Unk_Interaction;
    ItemPickup* self=sub_02c0810(obj);
    RECON_ASSERT(self,"pSelf",ITEM_PICKUP_FILE,"OnInteract",0x121);
    if (auto* e=Unk_FindItemPickupEntry(self)) {
        U32 sound=0x950df019, id=e->field_10;
        switch (e->field_0c) {
        case 0: case 1: case 2: case 4:
            if (auto* p=sub_049c950(who)) {
                void* inv=ptr(p,0x11c0);
                auto add=at<void(*)(void*,U32,I32,bool,bool,U8)>(ptr(inv,0),0x80);
                I32 amount=self->m_amount*slot<I32>(inv,0xc0,id);
                add(inv,id,amount,true,false,self->field_50d);
            } else if (void* inv=npcInventory(who)) slot<void>(inv,0x90,id,self->m_amount);
            if (e->field_0c==1) sound=0xfdba10e0;
            break;
        case 3:
            if (auto* p=sub_049c950(who)) {
                void* health=ptr(p,0x3e8);
                auto set=at<void(*)(void*,I32)>(ptr(health,0),0x50);
                I32 sum=slot<I32>(health,0xb0)+self->m_amount;
                I32 max=slot<I32>(health,0xb8);
                set(health,sum>max ? max : sum);
                if (g_15dee08[0x32]) sub_0436630(p,nullptr);
            }
            break;
        case 5:
            if (auto* p=sub_049c950(who)) slot<void>(ptr(p,0x11c0),0x178,id,0);
            break;
        case 7:
            if (auto* p=sub_049c950(who)) {
                U8 level=slot<U8>(ptr(p,0x11c0),0x1d8,id);
                slot<void>(ptr(p,0x11c0),0x1c8,id,(signed char)(level+1));
            }
            break;
        case 8:
            if (auto* p=sub_049c950(who)) {
                if (void* entry=specialEntry(p)) {
                    if (auto* owner=specialOwner(p,entry)) at<I32>(owner,0x9b0)=10;
                    else at<I32>(entry,0x24)=10;
                }
            }
            break;
        }
        if (!vf_e8()) sub_06c3a20((NdGameObject*)self,who,e->field_1c,e->field_20,e->field_24);
        if (who) {
            FactEntry entries[16];
            FactDictionary facts={entries,16,0};
            auto insert=[&](U32 key,U32 value) {
                Unk_BoxedValue v;
                v.m_type=3;
                *(U32*)&v.m_value=value;
                FactEntry entry(key,v);
                sub_0007480(&facts,&entry);
            };
            insert(0x1d50437f,id);
            insert(0xb1df4a73,at<U32>(self,0xa8));
            insert(0xb01c028e,at<U32>(who,0xa8));
            sub_0016fc0(g_1565d90,sound,&facts,&g_16207d0,nullptr);
        }
        if (self->m_itemId==0x62375c4c || self->m_itemId==0xdb3f69d) sub_068d8b0(self);
    }
    Unk_PickupInteractControl::vf_10(obj,who,pArgs);
}
