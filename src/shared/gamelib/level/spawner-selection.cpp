// spawner-selection.cpp
//
// TU 782, 8 functions, 0x7a6ad0 .. 0x7a714f.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/spawner-selection.cpp
//
// Debug-menu support for selecting entity spawners by name: a submenu listing every
// spawner of every loaded level (built on activation into a 0x42008-byte info block
// 'SelectSpawneresByNameInfo' [N] of up to kMaxSpawners = 0x400 entries), whose
// items toggle the spawner's name id in the level manager's StringIdSelection
// (Unk_LevelMgr::m_selectedSpawners, +0xd0), and a "clear" item.  Also resolves
// spawner references and copies the selection out as spawner pointers.
// Names from strings: UpdateSelectSpawnerByNameMenu, WalkUpdateSelectSpawnerByNameMenu
// (assert function names; the second is inlined into the first).
#include "unk/level.h"
#include "unk/memory.h"   // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/msg.h"      // ScopedTempAllocator
#include <stdio.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/spawner-selection.cpp";

// Info block ('s_pInfo', 'SelectSpawneresByNameInfo::kMaxSpawners' [N]).
struct SelectSpawneresByNameInfo
{
    enum { kMaxSpawners = 0x400 };
    struct Entry
    {
        char           m_text[0x100];   // +0x00 [V] "%s (%s)"
        EntitySpawner* m_pSpawner;      // +0x100 [V]
    };
    U32   m_count;                      // +0x00 [V]
    U32   pad_04;
    Entry m_entries[kMaxSpawners];      // +0x08 [V] total 0x42008 bytes
};
static SelectSpawneresByNameInfo* s_pInfo;   // 0x16443c8 [N 's_pInfo']

// INFERRED: Memory::IsDebugMemoryAvailable() [N assert text] is a constant false in
// this build; the assertion fires unconditionally (0x7a6cd1).
static inline bool Memory_IsDebugMemoryAvailable() { return false; }

static bool sub_07a70b0(Unk_DMenuItem* pItem, I32 msg);
static bool sub_07a7020(Unk_DMenuItem* pItem, I32 msg);
static bool sub_07a7080(Unk_DMenuItem* pItem, I32 msg);

// @func 0x007a6ad0
// Resolves a spawner reference: under the reference's spin lock, read the id when the
// reference is of type 1; then look the spawner up in all levels (0x7a0730).
EntitySpawner* sub_07a6ad0(Unk_SpawnerRef* pRef)
{
    Unk_SpinLockAcquire(&pRef->m_lock);
    if (pRef->m_type != 1) {
        Unk_SpinLockRelease(&pRef->m_lock);
        return NULL;
    }
    StringId32 id = *pRef->m_pId;
    Unk_SpinLockRelease(&pRef->m_lock);
    if (id == 0)
        return NULL;
    return sub_07a0730(Unk_GetLevelMgr(), id);
}

// @func 0x007a6b60
// Copies the selected ids out of a selection into temporary memory and returns the
// spawners that still exist (at most max).
U32 sub_07a6b60(StringIdSelection* pSel, EntitySpawner** pOut, U32 max)
{
    ScopedTempAllocator temp("", 0, "");
    StringId32* ids = (StringId32*)operator new[]((size_t)max * sizeof(StringId32));
    U32 n = 0;
    for (U32 left = pSel->sub_0beae30(ids, max); left != 0; --left, ++ids) {
        EntitySpawner* p = sub_07a0730(Unk_GetLevelMgr(), *ids);
        if (p != NULL)
            pOut[n++] = p;
    }
    return n;
}

// @func 0x007a6c00
// Builds the "select spawner by name" submenu item: a menu filled immediately and a
// submenu item that refreshes it on activation (0x7a7020).
Unk_DMenuItem* sub_07a6c00(const char* name, const char* subMenuName)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)operator new(sizeof(Unk_DMenu));
    sub_0a2d900(pMenu, subMenuName, 0, 0);
    sub_07a6c70(pMenu);
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(sizeof(Unk_DMenuItem));
    sub_0a2cdc0(pItem, name, pMenu, sub_07a7020, 0);
    return pItem;
}

// @func 0x007a6c70
// UpdateSelectSpawnerByNameMenu [N]: rebuilds the submenu in debug memory (allocator
// context 10).  The info block is allocated once (context 8, 16-aligned).
void sub_07a6c70(Unk_DMenu* pSubMenu)
{
    RECON_ASSERT(pSubMenu != NULL, "pSubMenu", s_file, "UpdateSelectSpawnerByNameMenu", 0x91);
    RECON_ASSERT(Memory_IsDebugMemoryAvailable(), "Memory::IsDebugMemoryAvailable()", s_file,
                 "UpdateSelectSpawnerByNameMenu", 0x92);

    {
        Unk_AllocContext debugCtx;
        debugCtx.field_00 = 10;
        PushAllocator(&debugCtx, "", 0, "");
    }
    sub_0a2da80(pSubMenu);

    if (s_pInfo == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 8;
        s_pInfo = (SelectSpawneresByNameInfo*)sub_0c81270(sizeof(SelectSpawneresByNameInfo), &ctx, 0x10);
    }
    s_pInfo->m_count = 0;

    // WalkUpdateSelectSpawnerByNameMenu (inlined): one entry per named spawner.
    Unk_LevelMgr* pMgr = Unk_GetLevelMgr();
    for (Level** ppLevel = pMgr->m_ppLevels; ppLevel != pMgr->m_ppLevels + pMgr->m_numLevels; ++ppLevel) {
        Level* pLevel = *ppLevel;
        if (pLevel->m_pSpawners == NULL)
            continue;
        for (EntitySpawner** ppSpawner = pLevel->m_pSpawners->m_ppSpawners;
             ppSpawner != pLevel->m_pSpawners->m_ppSpawners + pLevel->m_pSpawners->m_count; ++ppSpawner) {
            EntitySpawner* pSpawner = *ppSpawner;
            SelectSpawneresByNameInfo* pInfo = s_pInfo;
            RECON_ASSERT(pInfo != NULL, "pInfo", s_file, "WalkUpdateSelectSpawnerByNameMenu", 0x48);
            U32 n = pInfo->m_count;
            if (n < SelectSpawneresByNameInfo::kMaxSpawners - 1) {
                if (pSpawner != NULL && pSpawner->m_name != NULL) {
                    pInfo->m_count = n + 1;
                    char name[0x80];
                    strncpy(name, pSpawner->m_name, 0x7f);
                    name[0x7f] = 0;
                    pInfo->m_entries[n].m_pSpawner = pSpawner;
                    snprintf(pInfo->m_entries[n].m_text, 0xff, "%s (%s)", name[0] ? name : "unknown",
                             "unknown schema");
                    pInfo->m_entries[n].m_text[0xff] = 0;
                }
            } else if (n < SelectSpawneresByNameInfo::kMaxSpawners) {
                pInfo->m_count = n + 1;
                // m_pSpawner of this entry is left as it was [V].
                strcpy(pInfo->m_entries[n].m_text, "@ WARNING - unable to display all spawners @");
            }
        }
    }

    if (s_pInfo->m_count != 0) {
        RECON_ASSERT(s_pInfo->m_count <= SelectSpawneresByNameInfo::kMaxSpawners,
                     "s_pInfo->m_count <= SelectSpawneresByNameInfo::kMaxSpawners", s_file,
                     "UpdateSelectSpawnerByNameMenu", 0xb1);
        for (U32 i = 0; i < s_pInfo->m_count; ++i) {
            SelectSpawneresByNameInfo::Entry* e = &s_pInfo->m_entries[i];
            if (e->m_pSpawner == NULL)
                continue;
            Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(sizeof(Unk_DMenuItem));
            sub_0a29930(pItem, e->m_text, sub_07a70b0, sub_0be8930(e->m_pSpawner->m_nameId), 0);
            sub_0a2db80(pSubMenu, pItem);
        }
    }
    PopAllocator();
}

// @func 0x007a7020
// Submenu item callback: refresh the list when activated (message 4).
static bool sub_07a7020(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4 && pItem->m_pSubMenu != NULL)
        sub_07a6c70(pItem->m_pSubMenu);
    return true;
}

// @func 0x007a7040
// "Clear selection" item.
Unk_DMenuItem* sub_07a7040(const char* name)
{
    Unk_DMenuItem* pItem = (Unk_DMenuItem*)operator new(sizeof(Unk_DMenuItem));
    sub_0a2c830(pItem, name, sub_07a7080, 0, 0);
    return pItem;
}

// @func 0x007a7080
static bool sub_07a7080(Unk_DMenuItem* pItem, I32 msg)
{
    (void)pItem;
    if (msg == 4)
        Unk_GetLevelMgr()->m_selectedSpawners.sub_0beadc0();
    return true;
}

// @func 0x007a70b0
// Per-spawner item: shows whether the spawner is selected; activation toggles it.  A
// spawner that no longer exists is removed from the selection.
static bool sub_07a70b0(Unk_DMenuItem* pItem, I32 msg)
{
    StringIdSelection* pSel = &Unk_GetLevelMgr()->m_selectedSpawners;
    StringId32 id = sub_0be8910((U64)pItem->m_data);
    EntitySpawner* pSpawner = sub_07a0730(Unk_GetLevelMgr(), id);
    bool selected = pSpawner ? pSel->sub_0bead10(pSpawner->m_nameId) : false;
    bool result = selected;
    if (msg == 4) {
        if (pSpawner == NULL) {
            pSel->sub_0beac50(id);
            result = false;
        } else {
            result = !selected;
            if (selected) {
                pSel->sub_0beac50(id);
            } else {
                pSel->sub_0beab90(id);
                Unk_GetLevelMgr()->field_85264 = 1;
            }
        }
    }
    return result;
}
