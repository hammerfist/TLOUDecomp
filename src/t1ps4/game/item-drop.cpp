// t1ps4/src/game/item-drop.cpp (TU 57, 0x4cc40..0x4e4e7, 22 functions).
// Reconstruction by o55-gphy-1.  Path from the assert file string of RestrictAmmoCount (0x4cdf3).
//
// Item drops: picking an entry of a weighted drop list (entries the player cannot use get no
// weight; weights are drawn against a shuffled sequence of 0, 0.1, .. 1), the amount of ammo an
// ammo drop table yields (RestrictAmmoCount: none once the player holds the per-difficulty
// maximum), queries of the item-pickup DC list (item-pickup.cpp) by kind / item / amount, and a
// helper that kills every process whose entity spawner carries a given drop-group tag.
//
// Names: RestrictAmmoCount (DB, assert __FUNCTION__).  Everything else is sub_ / INFERRED.  The
// three visitor callbacks (0x4cc40, 0x4d570, 0x4d660) take a pointer to a block of pointers to the
// caller's locals (a lambda-like closure); they are written as static functions with explicit
// context structs.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // Process, Unk_ProcessFromHandle(NoMark), sub_0a7a750, sub_0a7f5b0
#include "unk/memory.h"        // sub_0c6f700
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/level.h"         // EntitySpawner, sub_079ea80, sub_079eba0
#include "unk/gamelib-tasks.h" // sub_0834370, sub_0835930, Unk_TaskNode
#include "unk/game-net.h"      // Unk_ScopedProcessWriteLock
#include "unk/game-interactable.h"   // g_15198f8 (difficulty)
#include "unk/game-object.h"   // Character
#include "unk/game-ai.h"       // GetPlayer, sub_04aac00, g_15dee08, sub_02c07f0, sub_06bf030, ...

void* operator new[](unsigned long size);

#define ITEM_DROP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/item-drop.cpp"

// ---------------------------------------------------------------------------
// Local views (offsets [V], roles [I]).
// ---------------------------------------------------------------------------

// Weapon definition (process-weapon-base.cpp) as read here.
struct Unk_WeaponDef
{
    U8          pad_00[0x70];
    StringId32  m_itemId;        // +0x70 [V 0x4cc4d] item id
    U32         pad_74;
    const I32*  m_maxAmmo;       // +0x78 [V 0x4cdbe] per-difficulty maximum held (< 0: unset)
    const void* m_ammoDropTable; // +0x80 [V 0x4cc63] passed to RollAmmoDropTable
};
// Entry of the weapon-definition list visited by sub_06bf030.
struct Unk_WeaponDefEntry
{
    const Unk_WeaponDef* m_pDef;   // +0x00 [V]
};

// Drop list: 0x10-byte entries [V shl 4 at 0x4d94a].
struct Unk_ItemDropEntry
{
    StringId32 m_itemId;   // +0x00 [V] 0xf114b39d is special-cased (no item [I])
    float      m_weight;   // +0x04 [V]
    I32        m_max;      // +0x08 [V] < 0: no limit (0x4d94e); held amount >= m_max blocks the drop
    bool       field_0c;   // +0x0c [V] 0x4daf0 skips flagged entries, 0x4dea0 keeps only them
    U8         pad_0d[3];
};
struct Unk_ItemDropList
{
    Unk_ItemDropEntry* m_entries;   // +0x00 [V]
    I32                m_count;     // +0x08 [V] (sign-extended by 0x4daf0 / 0x4dea0, unsigned loops)
};

// Player members (Character, t1ps4 player): +0x11c0 an object whose slot +0x1a8 returns the
// inventory read by sub_0089f40; +0x1088 an object with lookups by item id at slots +0x420 and
// +0x428 returning a record whose byte +0x28 is tested.  Types UNRESOLVED.
static inline void* Unk_Player11c0(const Process* p) { return *(void* const*)((const U8*)p + 0x11c0); }
static inline void* Unk_Player1088(const Process* p) { return *(void* const*)((const U8*)p + 0x1088); }
static inline const void* Unk_Call1a8(void* pObj)
{
    typedef const void* (*Fn)(void*);
    return ((Fn)(*(void***)pObj)[0x1a8 / 8])(pObj);
}
static inline const U8* Unk_Call420(void* pObj, StringId32 id)
{
    typedef const U8* (*Fn)(void*, StringId32);
    return ((Fn)(*(void***)pObj)[0x420 / 8])(pObj, id);
}
static inline const U8* Unk_Call428(void* pObj, StringId32 id)
{
    typedef const U8* (*Fn)(void*, StringId32);
    return ((Fn)(*(void***)pObj)[0x428 / 8])(pObj, id);
}

// Max / min in the operand order the image uses (vmaxss / vminss).
static inline float Unk_Max(float a, float b) { return a > b ? a : b; }
static inline float Unk_Min(float a, float b) { return a < b ? a : b; }

// ---------------------------------------------------------------------------

struct Unk_FindWeaponCtx
{
    const StringId32*          m_pItemId;
    const Unk_WeaponDefEntry** m_ppResult;
    const bool*                m_pNeedDropTable;
};

// @func 0x0004cc40
// Visitor: stop at the weapon definition of the item (with an ammo drop table when required).
static bool sub_004cc40(U32 id, void* pEntry, void* pCtx)
{
    const Unk_WeaponDefEntry* e = (const Unk_WeaponDefEntry*)pEntry;
    const Unk_FindWeaponCtx* c = (const Unk_FindWeaponCtx*)pCtx;
    const Unk_WeaponDef* def = e->m_pDef;
    if (def == NULL || def->m_itemId != *c->m_pItemId)
        return true;
    const Unk_WeaponDefEntry** ppResult = c->m_ppResult;
    if (*c->m_pNeedDropTable && def->m_ammoDropTable == NULL)
        return true;
    *ppResult = e;
    return false;
}

// @func 0x0004cc80
// The weapon-definition entry of an item (with an ammo drop table when needDropTable), or NULL.
const Unk_WeaponDefEntry* sub_004cc80(StringId32 itemId, bool needDropTable)
{
    const Unk_WeaponDefEntry* result = NULL;
    Unk_FindWeaponCtx ctx = { &itemId, &result, &needDropTable };
    sub_06bf030(sub_004cc40, &ctx);
    return result;
}

// @func 0x0004ccd0
// First non-negative entry of table at or below index, else -1 (inlined in RestrictAmmoCount).
I32 sub_004ccd0(const I32* table, I32 index)
{
    for (I32 i = index; i >= 0; i--) {
        if (table[i] >= 0)
            return table[i];
    }
    return -1;
}

// @func 0x0004cd00
// Returns count, or 0 when the player already holds the maximum of this ammo for the current
// difficulty.  Not applied in network games.
I32 RestrictAmmoCount(I32 count, StringId32 itemId, Unk_ProcessHandleRec* pRec, U32 id)
{
    if (count < 0 || itemId == 0 || pRec == NULL || id == 0 || pRec->m_pProcess == NULL ||
        pRec->m_pProcess->field_8c != id || g_15dee08[0x32])
        return count;
    const Unk_WeaponDefEntry* e = sub_004cc80(itemId, true);
    if (e == NULL || e->m_pDef == NULL || e->m_pDef->m_maxAmmo == NULL)
        return count;
    const I32* maxTable = e->m_pDef->m_maxAmmo;
    I32 difficulty = g_15198f8.sub_00727f0();
    RECON_ASSERT(0 <= difficulty && difficulty < 6,   // 6 = DC::kDifficultySettingCount [V cmp 6]
                 "0 <= currentDifficulty && currentDifficulty < DC::kDifficultySettingCount",
                 ITEM_DROP_FILE, "RestrictAmmoCount", 0xb7);
    I32 maxHeld = sub_004ccd0(maxTable, difficulty);
    if (maxHeld < 0)
        return count;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    // Original: no NULL test of the process before the +0x11c0 read (crash if it died).
    Process* pPlayer = Unk_ProcessFromHandleNoMark(pRec, id);
    if (void* a = Unk_Player11c0(pPlayer)) {
        if (void* inv = Unk_Player1088(pPlayer)) {
            if (sub_0089f40(Unk_Call1a8(a), itemId, inv) >= (U32)maxHeld && count > 0)
                count = 0;
        }
    }
    return count;
}

struct Unk_KillGroupCtx
{
    const StringId32*  m_pGroupId;
    Unk_ProcessHandle* m_handles;   // 64 entries
    U32*               m_pCount;
};

// Handle slot with the zeroing constructor the image runs on all 64 entries [V 0x4cf48..].
struct Unk_HandleSlot
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;
    Unk_HandleSlot() : m_pRec(NULL), m_id(0) {}
};

bool sub_004d570(Process* p, void* pCtx);

// @func 0x0004cf10
// Kills every process of the root tree whose entity spawner has drop group (property
// 0xa8866a1f) groupId; 0xe0692bd3 matches any group.  At most 64.
void sub_004cf10(StringId32 groupId)
{
    if (groupId == 0)
        return;
    Unk_HandleSlot handles[64];
    U32 count = 0;
    Unk_KillGroupCtx ctx = { &groupId, (Unk_ProcessHandle*)handles, &count };
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, (Unk_ProcessWalkFn)sub_004d570, &ctx);
    for (U32 i = 0; i < count; i++) {
        if (Process* p = Unk_ProcessFromHandle(handles[i].m_pRec, handles[i].m_id))
            sub_0a7f5b0(p);
    }
}

// @func 0x0004d570
// Process walk callback of 0x4cf10: collect the handle when the spawner's group matches.
bool sub_004d570(Process* p, void* pCtx)
{
    const Unk_KillGroupCtx* c = (const Unk_KillGroupCtx*)pCtx;
    const StringId32* pGroupId = c->m_pGroupId;
    Unk_ProcessHandle* handles = c->m_handles;
    U32* pCount = c->m_pCount;
    if (EntitySpawner* sp = (EntitySpawner*)p->vf_138()) {
        // UNRESOLVED: the type of the second word; the default id sits in an 8-byte slot [V 0x4d59b].
        struct { StringId32 id; U32 unk; } def;
        def.id = 0;
        if (const Unk_EntityDbValue* v = sub_079ea80(sp->m_pProps, 0xa8866a1f)) {
            StringId32 group = sub_079eba0(v, &def.id);
            if (group != 0 && (*pGroupId == 0xe0692bd3 || *pGroupId == group)) {
                U32 n = *pCount;
                if (n <= 0x3f) {
                    handles[n] = Unk_ProcessHandle{p->m_pHandle, p->field_8c};
                    (*pCount)++;
                }
            }
        }
    }
    return true;
}

// @func 0x0004d610
// The first non-zero word +0xdc of the task-graph nodes, else 0.
U32 sub_004d610()
{
    for (Unk_TaskNode* n = sub_0834370(&g_164a780_obj); n; n = sub_0835930(&g_164a780_obj, n)) {
        U32 v = *(const U32*)((const U8*)n + 0xdc);   // [V] role UNRESOLVED
        if (v)
            return v;
    }
    return 0;
}

struct Unk_HasItemCtx
{
    const StringId32* m_pItemId;
    void*             m_pInv;     // player +0x1088
    bool*             m_pFound;
    void*             m_18;       // UNRESOLVED: never written here; the context takes 0x20 bytes of
                                  // the frame [V 0x4d6bf]
};

// @func 0x0004d660
// Visitor: the item's weapon definition, then the inventory record (slot +0x420) of its list id;
// stop when that record's byte +0x28 is set.
static bool sub_004d660(U32 id, void* pEntry, void* pCtx)
{
    const Unk_WeaponDefEntry* e = (const Unk_WeaponDefEntry*)pEntry;
    const Unk_HasItemCtx* c = (const Unk_HasItemCtx*)pCtx;
    if (e->m_pDef == NULL || e->m_pDef->m_itemId != *c->m_pItemId)
        return true;
    bool* pFound = c->m_pFound;
    const U8* r = Unk_Call420(c->m_pInv, id);
    if (r == NULL || !r[0x28])
        return true;
    *pFound = true;
    return false;
}

// @func 0x0004d6b0
// The inventory pInv (player +0x1088) has the weapon of itemId [I].
bool sub_004d6b0(void* pInv, StringId32 itemId)
{
    // UNRESOLVED: the type of the second word; the id is copied to an 8-byte slot [V 0x4d6bc].
    struct { StringId32 value; U32 unk; } id;
    id.value = itemId;
    bool found = false;
    Unk_HasItemCtx ctx;
    ctx.m_pItemId = &id.value;
    ctx.m_pInv = pInv;
    ctx.m_pFound = &found;
    sub_06bf030(sub_004d660, &ctx);
    return found;
}

// Player in slot `index` (validated handle), marked as accessed; the inventory test of 0x4d6b0.
static inline __attribute__((always_inline)) bool Unk_PlayerHasItem(I32 index, StringId32 itemId)
{
    Unk_ProcessHandle h = sub_04aac00(index);
    if (h.m_pRec == NULL || h.m_id == 0 || h.m_pRec->m_pProcess == NULL || h.m_pRec->m_pProcess->field_8c != h.m_id)
        return false;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Process* p = h.m_pRec->m_pProcess;   // [V] not re-validated after the lock
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    void* inv = Unk_Player1088(p);
    return inv && sub_004d6b0(inv, itemId);
}

// @func 0x0004d6f0
// Either player (slot 0, then 1) has the weapon of itemId.
bool sub_004d6f0(StringId32 itemId)
{
    if (Unk_PlayerHasItem(0, itemId))
        return true;
    return Unk_PlayerHasItem(1, itemId);
}

// @func 0x0004d8e0
// True when the player has a weapon for some limited entry and holds less than its maximum of
// every such entry checked so far; false as soon as one is full.
bool sub_004d8e0(const Unk_ItemDropList* pList, Process* pPlayer)
{
    if (pPlayer == NULL)
        return false;
    void* a = Unk_Player11c0(pPlayer);
    if (a == NULL)
        return false;
    const void* held = Unk_Call1a8(a);
    void* inv = Unk_Player1088(pPlayer);
    if (inv == NULL)
        return false;
    bool any = false;
    for (U32 i = 0; i < (U32)pList->m_count; i++) {
        const Unk_ItemDropEntry* e = &pList->m_entries[i];
        if (e->m_max < 0)
            continue;
        if (!sub_004d6f0(e->m_itemId))
            continue;
        any = true;
        if (sub_0089f40(held, e->m_itemId, inv) >= (U32)e->m_max)
            return false;
    }
    return any;
}

float sub_004d9c0();
static I32   s_shuffleIndex;        // 0x156a0b0 [V]
static float s_shuffleValues[11];   // 0x156a0c0 [V]

// @func 0x0004d9c0 sym=_Z11sub_004d9c0v
// Next value of a shuffled sequence of 0, 0.1, .. 1; reshuffled (random keys, bubble sort)
// every 11 calls.  Inlined in 0x4daf0 and 0x4dea0 (always_inline reproduces that [V]).
__attribute__((always_inline)) float sub_004d9c0()
{
    if (s_shuffleIndex == 0) {
        float keys[11];
        for (I32 i = 0; i < 11; i++) {
            s_shuffleValues[i] = Unk_Min(Unk_Max((float)i / 10.0f, 0.0f), 1.0f);
            keys[i] = sub_0c6f700();
        }
        for (I32 i = 0; i < 11; i++) {
            for (I32 j = 0; j < 10 - i; j++) {
                if (keys[j + 1] > keys[j]) {
                    // Q14: upper element written first, as in the original store order.
                    float k = keys[j];
                    float kNext = keys[j + 1];
                    keys[j + 1] = k;
                    keys[j] = kNext;
                    float v = s_shuffleValues[j];
                    float vNext = s_shuffleValues[j + 1];
                    s_shuffleValues[j + 1] = v;
                    s_shuffleValues[j] = vNext;
                }
            }
        }
    }
    float v = s_shuffleValues[s_shuffleIndex];
    s_shuffleIndex = (s_shuffleIndex + 1) % 11;
    return v;
}

// @func 0x0004daf0
// Weighted pick among the unflagged entries.  Entries the players cannot use lose their weight;
// with shareSpecial the weight of 0xf114b39d entries is shared among the usable ones, otherwise
// it is scaled down by the lost fraction.  NULL when the picked weight is (nearly) 0.
const Unk_ItemDropEntry* sub_004daf0(const Unk_ItemDropList* pList, bool shareSpecial)
{
    const Unk_ItemDropEntry* result = NULL;
    ScopedTempAllocator alloc("", 0, "");
    I32 n = pList->m_count;
    if (n > 0) {
        float* w = new float[n];
        for (U32 i = 0; i < (U32)n; i++)
            w[i] = pList->m_entries[i].field_0c ? 0.0f : pList->m_entries[i].m_weight;

        float total = 0.0f;
        float lost = 0.0f;
        I32 usable = 0;
        for (U32 i = 0; i < (U32)pList->m_count; i++) {
            const Unk_ItemDropEntry* e = &pList->m_entries[i];
            if (e->m_itemId == 0xf114b39d || e->field_0c)
                continue;
            total += w[i];
            if (sub_004d6f0(e->m_itemId)) {
                usable++;
            } else {
                lost += w[i];
                w[i] = 0.0f;
            }
        }

        if (shareSpecial) {
            float special = 0.0f;
            for (U32 i = 0; i < (U32)pList->m_count; i++) {
                if (pList->m_entries[i].m_itemId == 0xf114b39d) {
                    special += w[i];
                    w[i] = 0.0f;
                }
            }
            if (usable > 0 && special > 0.0f) {
                float share = special / (float)usable;
                for (U32 i = 0; i < (U32)pList->m_count; i++) {
                    const Unk_ItemDropEntry* e = &pList->m_entries[i];
                    if (e->m_itemId != 0xf114b39d && !e->field_0c && sub_004d6f0(e->m_itemId))
                        w[i] += share;
                }
            }
        } else if (total > 1e-6f) {
            float scale = 1.0f - lost / total;
            for (U32 i = 0; i < (U32)pList->m_count; i++) {
                if (pList->m_entries[i].m_itemId == 0xf114b39d)
                    w[i] *= scale;
            }
        }

        I32 last = pList->m_count - 1;
        I32 index = sub_0104b50(0, last, w, sub_004d9c0());
        if (!(1e-6f > w[index]))
            result = &pList->m_entries[index];
    }
    return result;
}

// @func 0x0004dea0
// Weighted pick among the flagged entries only (weights normalised).  NULL when the picked weight
// is (nearly) 0.
const Unk_ItemDropEntry* sub_004dea0(const Unk_ItemDropList* pList)
{
    const Unk_ItemDropEntry* result = NULL;
    ScopedTempAllocator alloc("", 0, "");
    I32 n = pList->m_count;
    if (n > 0) {
        float* w = new float[n];
        float total = 0.0f;
        for (U32 i = 0; i < (U32)n; i++) {
            float x;
            if (pList->m_entries[i].field_0c) {
                x = pList->m_entries[i].m_weight;
                total += x;
            } else {
                x = 0.0f;
            }
            w[i] = x;
        }
        for (U32 i = 0; i < (U32)n; i++) {
            if (pList->m_entries[i].field_0c)
                w[i] /= total;
        }
        I32 index = sub_0104b50(0, n - 1, w, sub_004d9c0());
        if (!(1e-6f > w[index]))
            result = &pList->m_entries[index];
    }
    return result;
}

// Player 0's handle, or none in network games [V 0x4e0de..0x4e0fc].
static inline Unk_ProcessHandle Unk_DropPlayerHandle()
{
    // Q14: record and id kept as separate locals so the NULL/0 defaults live in rax/ecx.
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (!g_15dee08[0x32]) {
        const Unk_ProcessHandle player = sub_04aac00(0);
        pRec = player.m_pRec;
        id = player.m_id;
    }
    Unk_ProcessHandle h;
    h.m_pRec = pRec;
    h.m_id = id;
    return h;
}

// @func 0x0004e0d0
// Amount rolled from an ammo drop table, restricted for player 0.
I32 sub_004e0d0(const void* pDropTable, StringId32 itemId)
{
    I32 count = RollAmmoDropTable(pDropTable, itemId);
    Unk_ProcessHandle h = Unk_DropPlayerHandle();
    return RestrictAmmoCount(count, itemId, h.m_pRec, h.m_id);
}

// @func 0x0004e110
// Amount of ammo itemId to drop (its weapon's drop table), or -1 without one.
I32 sub_004e110(StringId32 itemId)
{
    const Unk_WeaponDefEntry* e = sub_004cc80(itemId, true);
    if (e == NULL)
        return -1;
    I32 count = RollAmmoDropTable(e->m_pDef->m_ammoDropTable, itemId);
    Unk_ProcessHandle h = Unk_DropPlayerHandle();
    return RestrictAmmoCount(count, itemId, h.m_pRec, h.m_id);
}

// @func 0x0004e1b0
// Maximum amount of an item-pickup entry (+0x18, or the minimum +0x14 when negative).
I32 sub_004e1b0(const Unk_ItemPickupEntry* e)
{
    // Q14: both fields read up front so the select folds the +0x14 load into a cmov.
    const I32 minAmount = e->field_14;
    const I32 maxAmount = e->field_18;
    return maxAmount < 0 ? minAmount : maxAmount;
}

// @func 0x0004e1c0
// The kind-1 pickup entry of item id for an amount: the one with the largest maximum among those
// whose minimum is at most amount.  For (0xc2402c3e, 1) an entry with exactly 1, preferring one
// over a previous pick whose maximum is not positive.
const Unk_ItemPickupEntry* sub_004e1c0(StringId32 id, I32 amount)
{
    const Unk_ItemPickupEntry* best = NULL;
    if (amount <= 0)
        return NULL;
    const Unk_ItemPickupList* list = sub_02c07f0();
    if (list == NULL || list->m_count == 0)
        return NULL;
    const Unk_ItemPickupEntry* e = list->m_entries;
    if (id == 0xc2402c3e && amount == 1) {
        for (U64 i = 0; i < list->m_count; i++, e++) {
            if (e->field_0c == 1 && e->field_10 == 0xc2402c3e && e->field_14 <= 1 && sub_004e1b0(e) == 1 &&
                (best == NULL || sub_004e1b0(best) <= 0))
                best = e;
        }
    } else {
        for (U64 i = 0; i < list->m_count; i++, e++) {
            if (e->field_0c == 1 && e->field_10 == id && e->field_14 <= amount &&
                (best == NULL || sub_004e1b0(e) > sub_004e1b0(best)))
                best = e;
        }
    }
    return best;
}

// @func 0x0004e2d0
// The kind-2 pickup entry of item id, or NULL.
const Unk_ItemPickupEntry* sub_004e2d0(StringId32 id)
{
    const Unk_ItemPickupList* list = sub_02c07f0();
    if (list == NULL || list->m_count == 0)
        return NULL;
    for (U32 i = 0; i < list->m_count; i++) {
        if (list->m_entries[i].field_0c == 2 && list->m_entries[i].field_10 == id)
            return &list->m_entries[i];
    }
    return NULL;
}

// @func 0x0004e330
// The kind-0 pickup entry of item id with the smallest minimum not above amount.
const Unk_ItemPickupEntry* sub_004e330(StringId32 id, I32 amount)
{
    const Unk_ItemPickupEntry* best = NULL;
    if (amount <= 0)
        return NULL;
    const Unk_ItemPickupList* list = sub_02c07f0();
    if (list == NULL || list->m_count == 0)
        return NULL;
    const Unk_ItemPickupEntry* e = list->m_entries;
    for (U64 i = 0; i < list->m_count; i++, e++) {
        if (e->field_0c == 0 && e->field_10 == id && e->field_14 <= amount &&
            (best == NULL || e->field_14 < best->field_14))
            best = e;
    }
    return best;
}

// @func 0x0004e3b0
// The kind-4 pickup entry of item id with the smallest minimum not above amount.
const Unk_ItemPickupEntry* sub_004e3b0(StringId32 id, I32 amount)
{
    const Unk_ItemPickupEntry* best = NULL;
    if (amount <= 0)
        return NULL;
    const Unk_ItemPickupList* list = sub_02c07f0();
    if (list == NULL || list->m_count == 0)
        return NULL;
    const Unk_ItemPickupEntry* e = list->m_entries;
    for (U64 i = 0; i < list->m_count; i++, e++) {
        if (e->field_0c == 4 && e->field_10 == id && e->field_14 <= amount &&
            (best == NULL || e->field_14 < best->field_14))
            best = e;
    }
    return best;
}

// @func 0x0004e430
// Whether item id may drop: always in network games; never for id 0, nor for 0xfc346332 while
// sub_049e590(player); with a == 0 always; otherwise only when the player's inventory record
// (slot +0x428) exists with byte +0x28 clear, then *pOut = true unless id is 0xd065a364.
bool sub_004e430(U32 a, StringId32 id, bool* pOut)
{
    if (id == 0)
        return false;
    if (g_15dee08[0x32])
        return true;
    Character* pPlayer = GetPlayer(0);
    if (pPlayer && sub_049e590((Process*)pPlayer) && id == 0xfc346332)   // [V] called before the id test
        return false;
    if (a == 0)
        return true;
    if (pPlayer == NULL)
        return false;
    void* inv = Unk_Player1088((const Process*)pPlayer);
    if (inv == NULL)
        return false;
    const U8* r = Unk_Call428(inv, id);
    if (r == NULL || r[0x28])
        return false;
    if (id != 0xd065a364 && pOut)
        *pOut = true;
    return true;
}
