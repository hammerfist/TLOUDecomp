// game-inventory.cpp: the item store of an inventory (Unk_InvStore, unk/game-player.h).
//
// Original path: t1ps4/src/game/game-inventory.cpp.  TU 92, 0x88ca0..0x8aa39, 37 functions.
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/
// game-inventory.cpp' (Init 0x88e1c, FillHudInventoryState 0x8a189).
// Reconstructed by opus-night.
//
// The store holds the owner process handle (+0x00/+0x08), the DC id of the item table (+0x10,
// Unk_InvItemTable: 0x58-byte Unk_InvItem entries), 56 item ids (+0x14), 56 U16 counts (+0xf4)
// and 56 U16 totals (+0x164).  Slot i of the counts belongs to table entry i.  kMaxInventoryItems is
// 0x38 [N assert 'pArray->m_count < kMaxInventoryItems'].
//
// The capacity of a slot (0x890a0) is (m_1c + buff "<id>-capacity") * (m_24 + buff "<id>-parts"),
// both buffs read from the network buff manager g_151dbf8 for the owner process (sub_0be8610
// builds the buff id from the item id and the suffix).
//
// Callers mostly use these through the player inventory (player-inventory.cpp, TU 464) and the
// AI inventory controller of TU 187 (vtable 0x1492aa0).

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/memory.h"          // sub_0c6f700 (random float)
#include "unk/script.h"          // LookupPointer, sub_0be8610
#include "unk/game-ai.h"         // sub_06bf030, sub_0089f40, sub_008aa00
#include "unk/game-player.h"     // Unk_InvStore, Unk_InvItem, the TU 92 prototypes
#include "unk/game-net.h"        // g_151dbf8, Unk_NetHandleOf, sub_0459fc0, sub_0459fe0, g_15ffd10
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/movie.h"           // sub_0841560
#include "unk/player-inventory-extra.h"   // FillHudInventoryState

#define GAME_INVENTORY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/game-inventory.cpp"

// The item table of the store (DC lookup of m_tableId).
static inline const Unk_InvItemTable* Inv_Table(const Unk_InvStore* self)
{
    return (const Unk_InvItemTable*)LookupPointer(self->m_tableId);
}

// Handle of the owner process, NULL handle when it is gone (inlined access-hook idiom).
static inline Unk_ProcessHandle Inv_Owner(const Unk_InvStore* self)
{
    // The id is loaded only after the record test [V 0x896ee].
    return Unk_NetHandleOf(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&self->m_pOwnerRec));
}

// @func 0x0088ca0 sym=_ZN12Unk_InvStoreC2Ev
Unk_InvStore::Unk_InvStore()
{
    m_pOwnerRec = NULL;
    m_ownerId = 0;
    m_tableId = 0;
    memset(m_ids, 0, sizeof(m_ids));
    memset(m_counts, 0, sizeof(m_counts));
}

// Init: counts and totals from the save blocks (0x70 bytes each, NULL = zero), item ids from
// the table returned by sub_0459fc0 (the tableId argument is stored but not used for that).
// @func 0x0088d00
void sub_0088d00(Unk_InvStore* self, uint32_t tableId, const void* pSave, const void* pSave2, Character* pPlayer)
{
    self->m_tableId = tableId;
    memset(self->m_ids, 0, sizeof(self->m_ids));
    memset(self->m_counts, 0, sizeof(self->m_counts));
    if (pSave)
        memcpy(self->m_counts, pSave, sizeof(self->m_counts));
    if (pSave2)
        memcpy(self->m_164, pSave2, sizeof(self->m_164));

    const Unk_InvItemTable* pArray = (const Unk_InvItemTable*)sub_0459fc0();
    RECON_ASSERTF(pArray->m_count < 0x38, "pArray->m_count < kMaxInventoryItems", GAME_INVENTORY_FILE,
                  "Init", 0x26, "Too many items in inventory.");
    for (int64_t i = 0; i < pArray->m_count; ++i) {
        if (i <= 0x37)
            self->m_ids[i] = pArray->m_pItems[i].m_id;
    }

    Unk_ProcessHandle h = Unk_NetHandleOf(pPlayer);
    self->m_pOwnerRec = h.m_pRec;
    self->m_ownerId = h.m_id;
}

// @func 0x0088ea0
int32_t sub_0088ea0(const Unk_InvStore* self, uint32_t id)
{
    for (int64_t i = 0; i < 0x38; ++i) {
        if (self->m_ids[i] == id)
            return (int32_t)i;
    }
    return -1;
}

// @func 0x0088ed0
const Unk_InvItem* sub_0088ed0(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    // Q14: Resolve the item from the matching index in the inventory table.
    const auto* items = pTable->m_pItems;
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (items[i].m_id == id)
            return &pTable->m_pItems[i];
    }
    return NULL;
}

// Add: count -1 rolls a random amount.  The count is clamped to the capacity; the amount really
// added is also added to the total m_164 and returned.
// @func 0x0088f30
int32_t sub_0088f30(Unk_InvStore* self, uint32_t id, int32_t count)
{
    const Unk_InvItem* pItem = sub_0088ed0(self, id);
    if (pItem == NULL)
        return 0;
    if (count == -1)
        count = sub_0089060(pItem);

    int32_t slot = sub_0088ea0(self, id);
    int32_t added;
    int64_t index;
    if (slot != -1) {
        index = slot;
        uint16_t old = self->m_counts[index];
        int32_t want = count + old;
        int32_t cap = sub_00890a0(self, slot, pItem);
        uint16_t value = (uint16_t)(want < cap ? want : cap);
        self->m_counts[index] = value;
        added = value - old;
    } else {
        added = 0;
        index = -1;
    }
    // Original bug kept: an id without a slot adds 0 to m_164[-1] (the last count, +0x162).
    self->m_164[index] += added;
    return added;
}

static inline int32_t Inv_RollAmount(Unk_InvAmountRange r)
{
    float base = (float)r.m_base;
    float range = (float)r.m_range;
    return (int32_t)(sub_0c6f700() * range + base);
}

// @func 0x0089060
int32_t sub_0089060(const Unk_InvItem* pItem)
{
    return Inv_RollAmount(pItem->m_amount);
}

// Capacity of a slot; pItem NULL takes the table entry of the slot (0 when out of range).
// @func 0x00890a0
int32_t sub_00890a0(const Unk_InvStore* self, uint32_t slot, const Unk_InvItem* pItem)
{
    if (pItem == NULL) {
        const Unk_InvItemTable* pTable = Inv_Table(self);
        if (pTable == NULL || (uint32_t)pTable->m_count <= slot)
            return 0;
        pItem = &pTable->m_pItems[slot];
    }
    int32_t capBase = pItem->m_1c;
    uint32_t capId = sub_0be8610(pItem->m_id, "-capacity", true);
    int32_t cap = g_151dbf8.sub_038d710(capId, Inv_Owner(self), 0, NULL) + capBase;
    int32_t partsBase = pItem->m_24;
    uint32_t partsId = sub_0be8610(pItem->m_id, "-parts", true);
    int32_t parts = g_151dbf8.sub_038d710(partsId, Inv_Owner(self), 0, NULL);
    return (parts + partsBase) * cap;
}

// Add count (-1: a random amount per entry) to every entry of the given kind (Unk_InvItem::m_kind),
// clamped to the capacity; *ppOut receives the last entry changed.  Always returns 0.
// @func 0x00892a0
int32_t sub_00892a0(Unk_InvStore* self, uint32_t category, int32_t count, const Unk_InvItem** ppOut)
{
    if (ppOut)
        *ppOut = NULL;
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        const Unk_InvItem* pItem = &pTable->m_pItems[i];
        if (pItem->m_kind == category) {
            int32_t amount = count == -1 ? sub_0089060(pItem) : count;
            int32_t want = self->m_counts[i] + amount;
            int32_t cap = sub_00890a0(self, (uint32_t)i, pItem);
            self->m_counts[i] = (uint16_t)(want < cap ? want : cap);
            if (ppOut)
                *ppOut = pItem;
        }
    }
    return 0;
}

// @func 0x0089490
int32_t sub_0089490(Unk_InvStore* self, uint32_t id, int32_t count, int32_t* pRemoved)
{
    if (pRemoved)
        *pRemoved = 0;
    int32_t slot = sub_0088ea0(self, id);
    if (slot == -1)
        return -1;
    uint16_t old = self->m_counts[slot];
    uint16_t value = old >= count ? (uint16_t)(old - count) : 0;
    self->m_counts[slot] = value;
    if (pRemoved)
        *pRemoved = old - value;
    return value;
}

// @func 0x0089500
void sub_0089500(Unk_InvStore* self, uint32_t id, uint16_t count)
{
    int32_t slot = sub_0088ea0(self, id);
    if (slot != -1)
        self->m_counts[slot] = count;
}

// Count of an id; 0x5db3ac42 always reports 0x14.
// @func 0x0089540
int32_t sub_0089540(const Unk_InvStore* self, uint32_t id)
{
    if (id == 0x5db3ac42)
        return 0x14;
    int32_t slot = sub_0088ea0(self, id);
    if (slot == -1)
        return 0;
    return self->m_counts[slot];
}

// The slot is zero-extended [V 0x89580 mov eax, esi].
// @func 0x0089580
uint32_t sub_0089580(const Unk_InvStore* self, int32_t slot)
{
    return self->m_counts[(uint32_t)slot];
}

// @func 0x0089590
uint32_t sub_0089590(const Unk_InvStore* self, int32_t slot)
{
    return self->m_ids[(uint32_t)slot];
}

// True when adding one pack (the "-parts" amount) would exceed the capacity; true as well for
// an unknown id.
// @func 0x00895a0
bool sub_00895a0(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItem* pItem = sub_0088ed0(self, id);
    if (pItem == NULL)
        return true;
    int32_t slot = sub_0088ea0(self, id);
    if (slot == -1)
        return true;
    uint16_t cur = self->m_counts[slot];
    int32_t want = sub_0089660(self, id) + cur;
    return (uint32_t)sub_00890a0(self, (uint32_t)slot, pItem) < (uint32_t)want;
}

// Pack size of an id: m_24 + buff "<id>-parts"; 0 for an unknown id.
// @func 0x0089660
int32_t sub_0089660(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItem* pItem = sub_0088ed0(self, id);
    if (pItem == NULL)
        return 0;
    int32_t base = pItem->m_24;
    uint32_t partsId = sub_0be8610(id, "-parts", true);
    return g_151dbf8.sub_038d710(partsId, Inv_Owner(self), 0, NULL) + base;
}

// True when every held id of the given kind is at its capacity.
// @func 0x00897a0
bool sub_00897a0(const Unk_InvStore* self, uint32_t kind)
{
    // Q14: Stop on the first insufficient count and return the accumulated availability result.
    bool result = true;
    for (int64_t i = 0; i < 0x38; ++i) {
        uint32_t id = self->m_ids[i];
        if (id == 0)
            continue;
        const Unk_InvItem* pItem = sub_0088ed0(self, id);
        if (pItem == NULL || pItem->m_kind != kind)
            continue;
        if (self->m_counts[i] < (uint32_t)sub_00890a0(self, (uint32_t)i, pItem)) {
            result = false;
            break;
        }
    }
    return result;
}

// @func 0x0089850
bool sub_0089850(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItem* pItem = sub_0088ed0(self, id);
    if (pItem == NULL)
        return false;
    int32_t slot = sub_0088ea0(self, id);
    if (slot == -1)
        return false;
    return self->m_counts[slot] <= pItem->m_20;
}

// First kind-2 entry with a nonzero count (its id), else 0.
// @func 0x00898f0
int32_t sub_00898f0(const Unk_InvStore* self)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (pTable->m_pItems[i].m_kind == 2 && self->m_counts[i] != 0)
            return pTable->m_pItems[i].m_id;
    }
    return 0;
}

// Next kind-2 entry after id, wrapping around (counts are not tested); id itself when none.
// @func 0x0089950
uint32_t sub_0089950(const Unk_InvStore* self, uint32_t id)
{
    int32_t slot = sub_0088ea0(self, id);
    int32_t start = slot != -1 ? slot : 0;
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int32_t i = start + 1; i < pTable->m_count; ++i) {
        if (pTable->m_pItems[i].m_kind == 2)
            return pTable->m_pItems[i].m_id;
    }
    for (int32_t i = 0; i < start; ++i) {
        if (pTable->m_pItems[i].m_kind == 2)
            return pTable->m_pItems[i].m_id;
    }
    return id;
}

// Previous kind-2 entry before id, wrapping around; id itself when none.
// @func 0x0089a10
uint32_t sub_0089a10(const Unk_InvStore* self, uint32_t id)
{
    int32_t slot = sub_0088ea0(self, id);
    int32_t start = slot != -1 ? slot : 0;
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int32_t i = start - 1; i >= 0; --i) {
        if (pTable->m_pItems[i].m_kind == 2)
            return pTable->m_pItems[i].m_id;
    }
    for (int32_t i = pTable->m_count - 1; i > start; --i) {
        if (pTable->m_pItems[i].m_kind == 2)
            return pTable->m_pItems[i].m_id;
    }
    return id;
}

// Save block: the counts, then the totals (0x70 bytes each).
// @func 0x0089ad0
void sub_0089ad0(const Unk_InvStore* self, void* pSave)
{
    memcpy(pSave, self->m_counts, sizeof(self->m_counts));
    memcpy((uint8_t*)pSave + sizeof(self->m_counts), self->m_164, sizeof(self->m_164));
}

// Empty; no callers or references.  UNRESOLVED: its arguments (it is shared by thousands of
// identical one-byte functions).
// @func 0x0089b50
void sub_0089b50()
{
}

// @func 0x0089b60
const uint16_t* sub_0089b60(const Unk_InvStore* self)
{
    return self->m_counts;
}

// @func 0x0089b70
const Unk_InvItem* sub_0089b70(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (pTable->m_pItems[i].m_14 == id)
            return &pTable->m_pItems[i];
    }
    return NULL;
}

// Same body as 0x88ed0 (a second copy in the image).
// @func 0x0089bd0
const Unk_InvItem* sub_0089bd0(const Unk_InvStore* self, uint32_t id)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    // Q14: Resolve the item from the matching index in the inventory table.
    const auto* items = pTable->m_pItems;
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (items[i].m_id == id)
            return &pTable->m_pItems[i];
    }
    return NULL;
}

// @func 0x0089c30
int32_t sub_0089c30(const Unk_InvStore* self)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    int32_t n = 0;
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (self->m_counts[i] != 0)
            ++n;
    }
    return n;
}

// @func 0x0089d40
int32_t sub_0089d40(const Unk_InvStore* self, uint32_t id)
{
    int32_t slot = sub_0088ea0(self, id);
    if (slot >= 0)
        return sub_00890a0(self, (uint32_t)slot, NULL);
    return 0;
}

// Move as much as fits of every held entry into pDst (its capacity); writes the {id, amount}
// moved to pOut, at most maxOut pairs, and returns the number written.
// @func 0x0089d70
uint32_t sub_0089d70(Unk_InvStore* self, Unk_InvStore* pDst, Unk_InvTransfer* pOut, uint32_t maxOut)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    uint32_t n = 0;
    for (int64_t i = 0; n < maxOut && i < pTable->m_count; ++i) {
        int32_t have = self->m_counts[i];
        if (have == 0)
            continue;
        const Unk_InvItem* pItems = pTable->m_pItems;
        int32_t room = sub_00890a0(pDst, (uint32_t)i, &pItems[i]) - pDst->m_counts[i];
        int32_t amount = have <= room ? have : room;
        if (amount <= 0)
            continue;
        self->m_counts[i] -= amount;
        pDst->m_counts[i] += amount;
        uint32_t k = n++;
        pOut[k].m_id = pItems[i].m_id;
        pOut[k].m_amount = amount;
    }
    return n;
}

// True when pOther still has room in a slot that self holds something in.
// @func 0x0089eb0
bool sub_0089eb0(const Unk_InvStore* self, const Unk_InvStore* pOther)
{
    const Unk_InvItemTable* pTable = Inv_Table(self);
    for (int64_t i = 0; i < pTable->m_count; ++i) {
        if (self->m_counts[i] == 0)
            continue;
        if (pOther->m_counts[i] < (uint32_t)sub_00890a0(pOther, (uint32_t)i, &pTable->m_pItems[i]))
            return true;
    }
    return false;
}

// Context of the weapon-list visit of 0x89f40 [V 0x89fa0..0x89fa8].
struct Unk_InvTotalCtx
{
    int32_t*    m_pTotal;   // +0x00
    const U32*  m_pId;      // +0x08
    const void* m_pOwner;   // +0x10 object with a virtual at +0x428
    const void* m_18;       // +0x18 UNRESOLVED: never written here; the context takes 0x20 bytes
                            // of the frame [V 0x89f9c]
};
// File-local views: the weapon-list entry (pointer to a definition with the item id at +0x70) and
// the record returned by the owner's virtual +0x428 [V 0x89fd4, 0x89ff2, 0x89ff8].
struct Unk_InvTotalWeaponDef
{
    uint8_t  pad_00[0x70];
    uint32_t m_itemId;      // +0x70
};
struct Unk_InvTotalWeaponRec
{
    uint32_t pad_00;
    int32_t  m_amount;      // +0x04
    uint8_t  pad_08[0x20];
    bool     m_28;          // +0x28
};
typedef const Unk_InvTotalWeaponRec* (*Unk_InvTotalWeaponFn)(const void* pOwner, uint32_t id);

// @func 0x0089fc0
static bool sub_0089fc0(U32 id, void* pEntry, void* pCtx)
{
    const Unk_InvTotalWeaponDef* pDef = *(const Unk_InvTotalWeaponDef* const*)pEntry;
    Unk_InvTotalCtx* ctx = (Unk_InvTotalCtx*)pCtx;
    if (pDef && pDef->m_itemId == *ctx->m_pId) {
        int32_t* pTotal = ctx->m_pTotal;
        const Unk_InvTotalWeaponRec* pRec =
            Unk_NetVSlot<Unk_InvTotalWeaponFn>(ctx->m_pOwner, 0x428)(ctx->m_pOwner, id);
        if (pRec && pRec->m_28)
            *pTotal += pRec->m_amount;
    }
    return true;
}

// Amount of itemId held, plus the amounts reported by pOwnerInv for every weapon definition of
// that item (when pOwnerInv is not NULL).
// @func 0x0089f40
U32 sub_0089f40(const void* pInv, StringId32 itemId, const void* pOwnerInv)
{
    // UNRESOLVED: the type of the second word; the id is copied to an 8-byte slot [V 0x89f4d].
    struct { StringId32 value; U32 unk; } id;
    id.value = itemId;
    int32_t total = sub_0089540((const Unk_InvStore*)pInv, id.value);
    if (pOwnerInv) {
        Unk_InvTotalCtx ctx;
        ctx.m_pTotal = &total;
        ctx.m_pId = &id.value;
        ctx.m_pOwner = pOwnerInv;
        sub_06bf030(sub_0089fc0, &ctx);
    }
    return total;
}

// File-local view of HudInventoryState [N 'HudInventoryState::kMaxRecipes'] at the offsets this
// function touches; field roles [I].  +0xd8c is written by the caller (0x461d11).
struct Unk_HudInvStateView
{
    int32_t  m_selected;     // +0x000 recipe whose ingredient highlights animate
    uint8_t  pad_004[0x48];
    int8_t   m_4c[8];        // +0x04c per recipe: packs held, 1/0 or -1 by recipe kind
    int8_t   m_54[8];        // +0x054 per recipe: low byte of the other store's count
    int8_t   m_5c[8];        // +0x05c per recipe: capacity in packs
    int8_t   m_64[8];        // +0x064 per recipe: status (nonzero sets m_db2)
    uint8_t  m_6c[8];        // +0x06c per craftable: table slot
    int8_t   m_74[8];        // +0x074 per craftable: count low byte (read per ingredient below)
    uint8_t  m_7c[8];        // +0x07c per craftable: other store's count low byte
    uint8_t  pad_084[0xa48 - 0x84];
    float    m_a48[0xd2];    // +0xa48 per ingredient: highlight, moved towards 0 or 1
    int8_t   m_d90;          // +0xd90 bit mask of the recipes to fill
    uint8_t  m_d91;          // +0xd91
    uint8_t  m_d92;          // +0xd92 number of craftables
    uint8_t  pad_d93[5];
    int32_t  m_d98;          // +0xd98 count of 0xeb88bb5e
    int32_t  m_d9c;          // +0xd9c count of 0xdcfb0bb2
    uint16_t m_da0;          // +0xda0 count of 0xf46242eb / 0x5f727cb7
    uint8_t  pad_da2[0x10];
    uint8_t  m_db2;          // +0xdb2 some recipe has a nonzero status
};
// The ingredient list at DC 0x8bd8c48 [V 0x8a053]: 8-byte entries, id first.
struct Unk_HudIngredientEntry
{
    uint32_t m_id;
    uint32_t pad_04;
};
struct Unk_HudIngredientTable
{
    uint32_t                      m_count;
    uint32_t                      pad_04;
    const Unk_HudIngredientEntry* m_pItems;
};

// Moves *pValue towards target by at most rate * frame time.
static inline void Unk_HudSeek(float* pValue, float target, float rate)
{
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    float cur = *pValue;
    float diff = target - cur;
    float delta;
    if (diff < 0.0f)
        delta = diff > -step ? diff : -step;
    else
        delta = diff < step ? diff : step;
    *pValue = cur + delta;
}

// Fills the HUD inventory state from the store.  a3 == 0 marks kind-2 recipes as available;
// a4 / a5 are the states of kind-1 / kind-3 recipes (0, 1 or 2) [I roles].  pUnused (r9) is not
// read.  pOtherStore is a second store whose counts are shown next to the store's.
// @func 0x008a010
void FillHudInventoryState(Unk_InvStore* self, U8* pState, I32 a3, I32 a4, I32 a5, void* pUnused,
                           void* pOtherStore)
{
    (void)pUnused;
    Unk_HudInvStateView* hud = (Unk_HudInvStateView*)pState;
    const Unk_InvStore* pOther = (const Unk_InvStore*)pOtherStore;

    hud->m_d91 = 0;
    hud->m_d92 = 0;
    hud->m_db2 = 0;
    const Unk_InvItemTable* pTable = Inv_Table(self);
    const Unk_HudIngredientTable* pIngredients = (const Unk_HudIngredientTable*)LookupPointer(0x8bd8c48);
    const Unk_InvRecipeTable* pRecipes = (const Unk_InvRecipeTable*)sub_0459fe0();
    if (pTable == NULL || pIngredients == NULL || pRecipes == NULL)
        return;

    uint32_t craftableIndex = 0;
    for (uint32_t i = 0; i < (uint32_t)pTable->m_count; ++i) {
        const Unk_InvItem* pItem = &pTable->m_pItems[i];
        switch (pItem->m_kind) {
        case 2:
            for (uint32_t j = 0; j < pRecipes->m_count; ++j) {
                if (pRecipes->m_pItems[j].m_id == pItem->m_id) {
                    hud->m_5c[j] = (int8_t)sub_00890a0(self, i, pItem);
                    int32_t count = self->m_counts[i];
                    int32_t parts = sub_0089660(self, pItem->m_id);
                    hud->m_5c[j] = (int8_t)(hud->m_5c[j] / parts);
                    hud->m_4c[j] = (int8_t)((count + parts - 1) / parts);
                    hud->m_54[j] = pOther ? (int8_t)pOther->m_counts[i] : 0;
                    break;
                }
            }
            break;
        case 3: {
            RECON_ASSERT(craftableIndex < 8, "craftableIndex < HudInventoryState::kMaxRecipes",
                         GAME_INVENTORY_FILE, "FillHudInventoryState", 0x217);
            uint32_t k = craftableIndex++;
            hud->m_6c[k] = (uint8_t)i;
            hud->m_74[k] = (int8_t)self->m_counts[i];
            hud->m_7c[k] = pOther ? (uint8_t)pOther->m_counts[i] : 0;
            break;
        }
        case 5:
            // The ids compare as signed values [V jg at 0x8a129].
            switch ((int32_t)pItem->m_id) {
            case (int32_t)0xeb88bb5e:
                hud->m_d98 = self->m_counts[i];
                break;
            case (int32_t)0xdcfb0bb2:
                hud->m_d9c = self->m_counts[i];
                break;
            case (int32_t)0xf46242eb:
            case (int32_t)0x5f727cb7:
                hud->m_da0 = self->m_counts[i];
                break;
            }
            break;
        }
    }
    hud->m_d91 = 0;
    hud->m_d92 = (uint8_t)craftableIndex;

    bool kind2Ready = a3 == 0;
    for (uint32_t j = 0; j < pRecipes->m_count; ++j) {
        int32_t selected = hud->m_selected;
        if (hud->m_d90 & (1 << j)) {
            const Unk_InvRecipe* pRecipe = &pRecipes->m_pItems[j];
            int8_t status;
            if (pRecipe->m_kind == 2) {
                hud->m_4c[j] = -1;
                status = kind2Ready;
            } else if (pRecipe->m_kind == 0) {
                status = (int8_t)(hud->m_5c[j] - hud->m_4c[j]);
            } else {
                hud->m_5c[j] = 1;
                int32_t mode = 0;
                if (pRecipe->m_kind == 1)
                    mode = a4;
                else if (pRecipe->m_kind == 3)
                    mode = a5;
                switch (mode) {
                case 2:
                    hud->m_4c[j] = 1;
                    status = 0;
                    break;
                case 1:
                    hud->m_4c[j] = 0;
                    status = 1;
                    break;
                case 0:
                    hud->m_4c[j] = 0;
                    status = 0;
                    break;
                default:
                    status = 0;
                    break;
                }
            }

            for (uint32_t k = 0; k < pIngredients->m_count; ++k) {
                uint32_t ingredientId = pIngredients->m_pItems[k].m_id;
                bool found;
                if (ingredientId == 0xad62aa44 && pRecipe->m_kind == 2) {
                    hud->m_74[k] = (int8_t)(kind2Ready << 2);
                    found = true;
                } else {
                    found = false;
                    const Unk_InvIngredientList* pList = pRecipe->m_pIngredients;
                    for (uint32_t m = 0; m < pList->m_count; ++m) {
                        if (pList->m_pItems[m].m_id == ingredientId) {
                            int8_t packs = (int8_t)((uint32_t)hud->m_74[k] / (uint32_t)pList->m_pItems[m].m_count);
                            if (status > packs)
                                status = packs;
                            found = true;
                            break;
                        }
                    }
                }
                if (selected == (int32_t)j)
                    Unk_HudSeek(&hud->m_a48[k], found ? 1.0f : 0.0f, found ? 8.0f : 12.0f);
            }
            hud->m_64[j] = status;
            if (status)
                hud->m_db2 = 1;
        } else {
            hud->m_5c[j] = 0;
            hud->m_4c[j] = 0;
            hud->m_64[j] = 0;
            if (selected == (int32_t)j) {
                for (uint32_t k = 0; k < pIngredients->m_count; ++k)
                    Unk_HudSeek(&hud->m_a48[k], 0.0f, 12.0f);
            }
        }
    }

    if (hud->m_db2) {
        if (g_15198f8.sub_0073190()) {
            sub_0841560((Unk_NdMessageManager*)g_15ffd10, 0x93adae21);
            g_15198f8.m_24 = GetContextProcess()->field_b0->m_frame;
        }
    } else {
        g_15198f8.m_24 = GetContextProcess()->field_b0->m_frame;
    }
}

// @func 0x008a890
int32_t sub_008a890(const Unk_InvStore* self, int32_t slot)
{
    if ((uint32_t)slot > 0x37)
        return -1;
    return self->m_164[slot];
}

// @func 0x008a8b0
void sub_008a8b0(Unk_InvStore* self)
{
    memset(self->m_counts, 0, sizeof(self->m_counts));
}

// Copy; returns nothing [V rax is not set].
// @func 0x008a8e0
void sub_008a8e0(Unk_InvStore* self, const Unk_InvStore* pOther)
{
    self->m_ownerId = pOther->m_ownerId;
    self->m_pOwnerRec = pOther->m_pOwnerRec;
    self->m_tableId = pOther->m_tableId;
    for (int i = 0; i < 0x38; ++i)
        self->m_ids[i] = pOther->m_ids[i];
    memcpy(self->m_counts, pOther->m_counts, sizeof(self->m_counts));
    memcpy(self->m_164, pOther->m_164, sizeof(self->m_164));
}

// Id of an item: m_08 when nonzero, else m_id; def when that is 0.
// @func 0x008aa00
U32 sub_008aa00(const void* p, U32 def)
{
    const Unk_InvItem* pItem = (const Unk_InvItem*)p;
    const uint32_t* pId = pItem->m_08 != 0 ? &pItem->m_08 : &pItem->m_id;
    return *pId != 0 ? *pId : def;
}

// @func 0x008aa20
uint32_t sub_008aa20(const Unk_InvItem* pItem, uint32_t def)
{
    const uint32_t* pId = pItem->m_0c != 0 ? &pItem->m_0c : &def;
    return *pId;
}
