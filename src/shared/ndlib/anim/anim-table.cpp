// shared/src/ndlib/anim/anim-table.cpp (TU 1091, 0x9d6eb0..0x9d870e, 38 functions; 37 here).
// Reconstruction by o55-ndanim-7.  Path from the assert strings.
//
// The art-group table: logged-in art groups per skeleton id (g_1721d00, count g_1724d00),
// anim lookup by skeleton and name (falling back to skeletons retargeted onto it, skel-table.cpp
// sub_09d4340), by index, per-skeleton anim enumeration, logout with listener notification, and
// a validation pass over the anim versions.  Types in unk/anim-layer.h.
//
// Names with image evidence: LookupAnimByIndex (0x9d72c0), ValidateAnimTable (0x9d78e0)
// (assert function names); m_versionNumber (assert texts).
//
// LoginArtGroup 0x9d73a0, PushRemap 0x9d7a90, PushVariation 0x9d7ce0 and the Unk_AnimTable object
// functions 0x9d79c0..0x9d8630 (the table at anim control +0x58: 15 remap entries of 0x20 bytes
// plus a 16th slot, the instance-variation set, the skeleton) added by o55-ndanim-23; names
// PushRemap / PushVariation / LoginArtGroup, m_numUsedRemapEntries, m_pInstanceVariations from
// their assert texts.
//
// Not reconstructed: 0x9d86f0, the dynamic static initialiser of g_1724d08 (vtable vt_14eaed0,
// NULL links), folded into constant initialisation by clang as in skel-table.cpp.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"   // StringToStringId
#include "unk/ndlib-io.h"     // sub_0a5c8c0
#include "unk/startup.h"      // g_1524a70
#include "unk/ndphys.h"       // Unk_RetargetEntry
#include "unk/anim-layer.h"
#include "unk/script.h"       // LookupPointerOrDefault
#include "unk/memory.h"       // sub_0c6f800
#include "unk/msg.h"          // sub_0c84640

#define ANIM_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-table.cpp"

static const uint32_t kAnimMagic = 0x4d494e41;   // 'ANIM'

static_assert(sizeof(Unk_AnimTableEntry) == 0x18, "size");
static_assert(sizeof(Unk_AnimArtGroupEntry) == 0x10, "size");

// @func 0x009d6eb0 sym=_ZL11sub_09d6eb0PcmPKcz
// @func 0x009d6f70 sym=_ZL11sub_09d6f70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d6eb0, sub_09d6f70)

Unk_AnimTableEntry    g_1721d00[512];
uint32_t              g_1724d00;
uint32_t              g_1724d04;
static Unk_AnimTableListener g_1724d08;   // file-static: direct rip-relative access [V 0x9d86fb, 0x9d785c]

// Frame counter [I] at g_1524a70.field_18 +0x28 (inside that block's padding in unk/process.h).
static inline uint64_t AnimTable_FrameCounter()
{
    return *(const uint64_t*)((const char*)g_1524a70.field_18 + 0x28);
}

// Anim of this skeleton by name: last entry of the skeleton whose art group holds the item.
static inline Unk_9f99e0_Entry* AnimTable_Lookup(uint32_t skelId, uint32_t name)
{
    for (int i = g_1724d00 - 1; i >= 0; i--) {
        if (g_1721d00[i].m_skelId == skelId) {
            Unk_9f99e0_Entry* pAnim = (Unk_9f99e0_Entry*)sub_0a5c8c0(g_1721d00[i].m_pGroup, name);
            if (pAnim && pAnim->m_skelId == skelId)
                return pAnim;
        }
    }
    return NULL;
}

// Skeleton ids collected by sub_09d7280 (0x44 bytes on the stack of sub_09d7100).
struct Unk_AnimRetargetSources
{
    int32_t  m_count;
    uint32_t m_ids[16];
};

// @func 0x009d7090
void sub_09d7090()
{
    g_1724d08.m_pNext = &g_1724d08;
    g_1724d08.m_pPrev = &g_1724d08;
}

// @func 0x009d70b0
void sub_09d70b0(Unk_AnimTableListener* pListener)
{
    pListener->m_pNext = pListener;   // INFERRED: overwritten at once; kept as compiled
    pListener->m_pNext = g_1724d08.m_pNext;
    pListener->m_pPrev = &g_1724d08;
    pListener->m_pNext->m_pPrev = pListener;
    pListener->m_pPrev->m_pNext = pListener;
}

// @func 0x009d70e0
void sub_09d70e0(Unk_AnimTableListener* pListener)
{
    Unk_AnimTableListener* pNext = pListener->m_pNext;
    pNext->m_pPrev = pListener->m_pPrev;
    pListener->m_pPrev->m_pNext = pNext;
    pListener->m_pNext = NULL;
    pListener->m_pPrev = NULL;
}

// @func 0x009d7280 sym=_ZL11sub_09d7280jjP17Unk_RetargetEntryPv
// sub_09d4340 callback: collects the source skeleton of each retarget onto skelId (record word
// +0x00 clear, entry not disabled), at most 16.
static void sub_09d7280(uint32_t skelId, uint32_t arg, Unk_RetargetEntry* pEntry, void* pCtx)
{
    Unk_AnimRetargetSources* pList = (Unk_AnimRetargetSources*)pCtx;
    if (skelId == 0 || arg == 0)
        return;
    if (pEntry->m_dstId != skelId)
        return;
    if (pEntry->field_22 != 0)
        return;
    if (pEntry->m_pRec->m_00 != 0)
        return;
    if (pList->m_count > 15)
        return;
    // The count is stored before the source id is read [V 0x9d72a8].
    int32_t index = pList->m_count;
    pList->m_count = index + 1;
    pList->m_ids[index] = pEntry->m_srcId;
}

// @func 0x009d7100
// Anim by skeleton and name; when missing and allowRetarget, the first logged-in skeleton
// retargeted onto this one that has it.
Unk_9f99e0_Entry* sub_09d7100(uint32_t skelId, uint32_t arg, uint32_t name, bool allowRetarget)
{
    Unk_9f99e0_Entry* pAnim = AnimTable_Lookup(skelId, name);
    if (pAnim || !allowRetarget)
        return pAnim;

    Unk_AnimRetargetSources list = {};
    sub_09d4340(skelId, arg, sub_09d7280, &list);
    for (int64_t i = 0; i < list.m_count; i++) {
        if (sub_09d13b0(list.m_ids[i])) {
            pAnim = AnimTable_Lookup(list.m_ids[i], name);
            if (pAnim)
                return pAnim;
        }
    }
    return NULL;
}

// @func 0x009d72c0
// LookupAnimByIndex (assert function name).
Unk_9f99e0_Entry* sub_09d72c0(uint32_t skelId, uint32_t index)
{
    for (int i = g_1724d00 - 1; i >= 0; i--) {
        if (g_1721d00[i].m_skelId == skelId) {
            Unk_9f99e0_Entry* pAnim = (Unk_9f99e0_Entry*)sub_0a5c960(g_1721d00[i].m_pGroup, index);
            if (pAnim && pAnim->m_skelId == skelId) {
                RECON_ASSERT(pAnim->m_versionNumber < 1000, "pAnim->m_versionNumber < 1000",
                             ANIM_TABLE_FILE, "LookupAnimByIndex", 0xcb);
                return pAnim;
            }
        }
    }
    return NULL;
}

// @func 0x009d73a0
// LoginArtGroup (assert function name): adds (skeleton, group) unless already there, tells the
// listeners (slot +0x08), counts the group's 'ANIM' items of the skeleton (slot +0x00 per item),
// stores the count, takes the frame stamp and tells the listeners again (slot +0x10).
void LoginArtGroup(Unk_AnimArtGroup* pGroup, uint32_t skelId)
{
    for (uint32_t i = 0; i < g_1724d00; i++) {
        if (g_1721d00[i].m_skelId == skelId && g_1721d00[i].m_pGroup == pGroup)
            return;
    }

    RECON_ASSERT(g_1724d00 < 512, "m_numEntries < kMaxNumEntries", ANIM_TABLE_FILE,
                 "LoginArtGroup", 0xe4);
    if (g_1724d00 >= 511) {
        sub_0c84610(6);
        sub_0c84a70("No more room in master anim table!!!!! Talk to a programmer, certain animations may not play!\n");
        return;
    }

    for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
        p->vf_08(pGroup, skelId);

    Unk_AnimTableEntry& entry = g_1721d00[g_1724d00++];
    entry.m_skelId = skelId;
    entry.m_pGroup = pGroup;
    entry.m_10 = 0;
    g_1724d04++;

    int32_t numAnims = 0;
    const Unk_AnimArtGroupEntry* pEnd = pGroup->m_pEntries + pGroup->m_numEntries;
    for (const Unk_AnimArtGroupEntry* pIt = pGroup->m_pEntries; pIt != pEnd; pIt++) {
        if (!pIt->m_ppItem)
            continue;
        Unk_9f99e0_Entry* pAnim = *pIt->m_ppItem;
        if (pAnim->m_pHeader[0] == kAnimMagic && pAnim->m_skelId == skelId) {
            for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
                p->vf_00(pAnim);
            numAnims++;
        }
    }
    entry.m_10 = numAnims;

    g_1524cd0 = AnimTable_FrameCounter();

    for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
        p->vf_10(pGroup, skelId, numAnims);
}

// @func 0x009d75e0
void sub_09d75e0()
{
    g_1524cd0 = AnimTable_FrameCounter();
}

// @func 0x009d7600
int32_t sub_09d7600(uint32_t skelId)
{
    int32_t total = 0;
    for (int i = g_1724d00 - 1; i >= 0; i--) {
        if (g_1721d00[i].m_skelId == skelId)
            total += g_1721d00[i].m_10;
    }
    return total;
}

// @func 0x009d7640
// Name id of the index-th anim item ('ANIM' header) of the skeleton, counting over its art
// groups from the last entry; 0 when there are fewer.
uint32_t sub_09d7640(uint32_t skelId, int32_t index)
{
    int32_t n = 0;
    for (int i = g_1724d00 - 1; i >= 0; i--) {
        if (g_1721d00[i].m_skelId != skelId)
            continue;
        const Unk_AnimArtGroup* pGroup = g_1721d00[i].m_pGroup;
        const Unk_AnimArtGroupEntry* pEntry = pGroup->m_pEntries;
        const Unk_AnimArtGroupEntry* pEnd = pEntry + pGroup->m_numEntries;
        for (; pEntry != pEnd; pEntry++) {   // byte count-down loop: runs until the counter is 0
            Unk_9f99e0_Entry** ppItem = pEntry->m_ppItem;
            if (!ppItem)
                continue;
            Unk_9f99e0_Entry* pItem = *ppItem;
            if (pItem->m_pHeader[0] == kAnimMagic && pItem->m_skelId == skelId) {
                if (n == index)
                    return StringToStringId(pItem->field_00, true);
                n++;
            }
        }
    }
    return 0;
}

// @func 0x009d76e0
bool sub_09d76e0()
{
    return g_1524cd0 == AnimTable_FrameCounter() - 1;
}

// @func 0x009d7700
// Logs an art group out: listeners (slot +0x18), every entry of the group replaced by the last
// one, frame stamp and generation, listeners again (slot +0x20).
void sub_09d7700(Unk_AnimArtGroup* pGroup)
{
    for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
        p->vf_18(pGroup);

    for (int i = 0; (uint32_t)i < g_1724d00; i++) {
        if (g_1721d00[i].m_pGroup != pGroup)
            continue;
        g_1724d00--;
        const Unk_AnimTableEntry& last = g_1721d00[g_1724d00];
        g_1721d00[i].m_skelId = last.m_skelId;
        g_1721d00[i].m_10 = last.m_10;
        g_1721d00[i].m_pGroup = last.m_pGroup;
        i--;
    }

    g_1524cd0 = AnimTable_FrameCounter();
    g_1724d04++;

    for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
        p->vf_20(pGroup);
}

// @func 0x009d77e0
// Empty.  Parameters as passed by nd-game-object.cpp (0x7e1fc0 caller).
void sub_09d77e0(uint32_t skelId, bool b)
{
}

// @func 0x009d77f0
// Tells the listeners (slot +0x28) about every entry of the skeleton; returns how many.  The
// two rdtsc reads (a profiling scope [I]) have unused results.
uint32_t sub_09d77f0(uint32_t skelId, void* pArg)
{
    uint32_t count = 0;
    if (skelId == 0 || !pArg)
        return 0;
    __builtin_ia32_rdtsc();
    for (uint32_t i = 0; i < g_1724d00; i++) {
        if (g_1721d00[i].m_skelId != skelId)
            continue;
        for (Unk_AnimTableListener* p = g_1724d08.m_pNext; p != &g_1724d08; p = p->m_pNext)
            p->vf_28(skelId, g_1721d00[i].m_pGroup, pArg);
        count++;
    }
    __builtin_ia32_rdtsc();
    return count;
}

// @func 0x009d78e0
void ValidateAnimTable()
{
    for (int i = g_1724d00 - 1; i >= 0; i--) {
        const Unk_AnimArtGroup* pGroup = g_1721d00[i].m_pGroup;
        const Unk_AnimArtGroupEntry* pEntry = pGroup->m_pEntries;
        const Unk_AnimArtGroupEntry* pEnd = pEntry + pGroup->m_numEntries;
        for (; pEntry != pEnd; pEntry++) {   // byte count-down loop: runs until the counter is 0
            Unk_9f99e0_Entry** ppItem = pEntry->m_ppItem;
            if (!ppItem)
                continue;
            Unk_9f99e0_Entry* pArtItemAnim = *ppItem;
            if (pArtItemAnim->m_pHeader[0] == kAnimMagic) {
                RECON_ASSERT(pArtItemAnim->m_versionNumber < 1000,
                             "pArtItemAnim->m_versionNumber < 1000", ANIM_TABLE_FILE,
                             "ValidateAnimTable", 0x267);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// The anim table object (Unk_AnimTable, unk/anim-layer.h; o55-ndanim-23).  Up to 15 remap
// entries, newest first, each a sorted name table (remap record by id, or one item of an
// instance variation group); entry 15 is a separate slot (sub_09d8440 / sub_09d84c0).  Lookups
// fall back to the table's own skeleton.
// ---------------------------------------------------------------------------

// Skeleton of a remap record: by its skeleton name, else the table's skeleton.  sub_09d13b0's
// result is read through the same offsets (+0x50, +0x28) as an Unk_ArtSkel.  INFERRED type.
static inline const Unk_ArtSkel* AnimTable_RemapSkel(const Unk_AnimTable* pTable, const Unk_AnimRemapTable* pRemap)
{
    if (pRemap->m_skelName)
        return sub_09d14d0(pRemap->m_skelName);
    return (const Unk_ArtSkel*)sub_09d13b0(pTable->m_skelId);
}

// Entry copy, field by field (the original copies the fields, not the 32 bytes as one block
// [V 0x9d7b50]).
static inline void AnimTable_CopyEntry(Unk_AnimRemapEntry* pDst, const Unk_AnimRemapEntry* pSrc)
{
    pDst->m_type = pSrc->m_type;
    pDst->m_name = pSrc->m_name;
    pDst->m_pTable = pSrc->m_pTable;
    pDst->m_id = pSrc->m_id;
    pDst->m_skelId = pSrc->m_skelId;
    pDst->m_hierarchyId = pSrc->m_hierarchyId;
    pDst->m_group = pSrc->m_group;
    pDst->m_item = pSrc->m_item;
}

// The build is freestanding (memset is not a builtin there); the original inlines these
// clears as 32-byte stores, so they are written as __builtin_memset.
static inline void AnimTable_ClearEntry(Unk_AnimRemapEntry* pEntry)
{
    __builtin_memset(pEntry, 0, sizeof(Unk_AnimRemapEntry));
}

static inline void AnimTable_ClearEntries(Unk_AnimTable* pTable)
{
    __builtin_memset(pTable->m_entries, 0, sizeof(pTable->m_entries));
}

// Makes room at entry 0 (entries move up by one; the count is raised).
static inline void AnimTable_InsertFront(Unk_AnimTable* pTable)
{
    for (int32_t i = pTable->m_numUsedRemapEntries++; i > 0; i--)
        AnimTable_CopyEntry(&pTable->m_entries[i], &pTable->m_entries[i - 1]);
}

static inline const Unk_AnimSortedEntry* AnimTable_Search(const Unk_AnimRemapTable* pRemap, uint32_t name)
{
    return sub_09dbfd0((const Unk_AnimSortedTable*)pRemap, name);
}

// @func 0x009d79c0
void sub_09d79c0(Unk_AnimTable* pTable)
{
    // One clear of the entries and m_variationSet (0x204 bytes, a libc memset call [V 0x9d79d0]).
    memset(pTable, 0, offsetof(Unk_AnimTable, pad_204));
    pTable->m_pInstanceVariations = NULL;
    pTable->m_numUsedRemapEntries = 0;
    pTable->m_skelId = 0;
    pTable->m_hierarchyId = 0;
}

// @func 0x009d7a00
void sub_09d7a00(Unk_AnimTable* pTable, uint32_t skelId, uint32_t hierarchyId)
{
    pTable->m_skelId = skelId;
    pTable->m_hierarchyId = hierarchyId;
    AnimTable_ClearEntries(pTable);
}

// @func 0x009d7a90
// PushRemap (assert function name): the remap record `id` as a new entry 0 named `name`.
void PushRemap(Unk_AnimTable* pTable, uint32_t name, uint32_t id)
{
    RECON_ASSERT(pTable->m_numUsedRemapEntries < 15, "m_numUsedRemapEntries < kMaxNumRemapEntries",
                 ANIM_TABLE_FILE, "PushRemap", 0x29d);
    if (pTable->m_numUsedRemapEntries >= 15)
        return;
    const Unk_AnimRemapTable* pRemap = (const Unk_AnimRemapTable*)LookupPointerOrDefault(id, NULL);
    if (!pRemap)
        return;
    const Unk_ArtSkel* pSkel = AnimTable_RemapSkel(pTable, pRemap);
    if (!pSkel)
        return;

    AnimTable_InsertFront(pTable);
    Unk_AnimRemapEntry& e = pTable->m_entries[0];
    e.m_type = 0;
    e.m_name = name;
    e.m_id = id;
    e.m_skelId = pSkel->field_50;
    e.m_hierarchyId = pSkel->m_pRsxSkel->m_hierarchyId;
    e.m_pTable = pRemap;
    e.m_group = 0;
    e.m_item = 0;
}

// @func 0x009d7bc0
// Looks the variation set up and pushes one item of every non-empty group, named
// "inst-var-[group-item]": the group's current index (chosen at random the first time) modulo
// its size; the index then advances.
void sub_09d7bc0(Unk_AnimTable* pTable, uint32_t variationSet)
{
    pTable->m_variationSet = variationSet;
    pTable->m_pInstanceVariations = (Unk_AnimVariationSet*)LookupPointerOrDefault(variationSet, NULL);
    if (!pTable->m_pInstanceVariations)
        return;
    for (uint32_t i = 0; i < (uint32_t)pTable->m_pInstanceVariations->m_numGroups; i++) {
        Unk_AnimVariationGroup* pGroup = &pTable->m_pInstanceVariations->m_pGroups[i];
        if (pGroup->m_count <= 0)
            continue;
        if (pGroup->m_cur == -1)
            pGroup->m_cur = sub_0c6f800() % (uint32_t)pGroup->m_count;
        uint32_t item = pGroup->m_cur % pGroup->m_count;
        if (&pGroup->m_pItems[item]) {
            char name[128];
            sprintf(name, "inst-var-[%d-%u]", i, item);
            PushVariation(pTable, StringToStringId(name, true), i, item);
        }
        pGroup->m_cur++;
    }
}

// @func 0x009d7ce0
// PushVariation (assert function name): item `item` of variation group `group` as a new entry 0.
void PushVariation(Unk_AnimTable* pTable, uint32_t name, uint32_t group, uint32_t item)
{
    RECON_ASSERT(pTable->m_numUsedRemapEntries < 15, "m_numUsedRemapEntries < kMaxNumRemapEntries",
                 ANIM_TABLE_FILE, "PushVariation", 0x2ee);
    RECON_ASSERT(pTable->m_pInstanceVariations, "m_pInstanceVariations", ANIM_TABLE_FILE,
                 "PushVariation", 0x2ef);
    if (pTable->m_numUsedRemapEntries >= 15)
        return;
    const Unk_AnimRemapTable* pRemap = &pTable->m_pInstanceVariations->m_pGroups[group].m_pItems[item];
    if (!pRemap)
        return;
    const Unk_ArtSkel* pSkel = AnimTable_RemapSkel(pTable, pRemap);
    if (!pSkel)
        return;

    AnimTable_InsertFront(pTable);
    Unk_AnimRemapEntry& e = pTable->m_entries[0];
    e.m_type = 1;
    e.m_name = name;
    e.m_id = 0;
    e.m_skelId = pSkel->field_50;
    e.m_hierarchyId = pSkel->m_pRsxSkel->m_hierarchyId;
    e.m_pTable = pRemap;
    e.m_group = (uint16_t)group;
    e.m_item = (uint16_t)item;
}

// @func 0x009d7e70
// Removes the entry named `name`: it is cleared, then each empty entry takes its successor's
// contents (one pass), and the count drops by one.
void sub_09d7e70(Unk_AnimTable* pTable, uint32_t name)
{
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        if (pTable->m_entries[i].m_name != name)
            continue;
        AnimTable_ClearEntry(&pTable->m_entries[i]);
        for (uint32_t j = 0; j < pTable->m_numUsedRemapEntries - 1; j++) {
            if (pTable->m_entries[j].m_name == 0) {
                AnimTable_CopyEntry(&pTable->m_entries[j], &pTable->m_entries[j + 1]);
                AnimTable_ClearEntry(&pTable->m_entries[j + 1]);
            }
        }
        pTable->m_numUsedRemapEntries--;
        return;
    }
}

// @func 0x009d7f40
void sub_09d7f40(Unk_AnimTable* pTable)
{
    pTable->m_numUsedRemapEntries = 0;
    AnimTable_ClearEntries(pTable);
}

// @func 0x009d7fd0
// Points the existing entry named `name` at the remap record `id`; false when the table is
// empty, the record or its skeleton is missing, or no entry has the name.
bool sub_09d7fd0(Unk_AnimTable* pTable, uint32_t name, uint32_t id)
{
    if (pTable->m_numUsedRemapEntries == 0)
        return false;
    const Unk_AnimRemapTable* pRemap = (const Unk_AnimRemapTable*)LookupPointerOrDefault(id, NULL);
    if (!pRemap)
        return false;
    const Unk_ArtSkel* pSkel = AnimTable_RemapSkel(pTable, pRemap);
    if (!pSkel)
        return false;
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        Unk_AnimRemapEntry& e = pTable->m_entries[i];
        if (e.m_name != name)
            continue;
        e.m_type = 0;
        e.m_name = name;
        e.m_id = id;
        e.m_skelId = pSkel->field_50;
        e.m_hierarchyId = pSkel->m_pRsxSkel->m_hierarchyId;
        e.m_pTable = pRemap;
        e.m_group = 0;
        e.m_item = 0;
        return true;
    }
    return false;
}

// @func 0x009d80b0
// Relocate: nothing to adjust (a single ret).
void sub_09d80b0(Unk_AnimTable* pTable, int64_t delta, uintptr_t lo, uintptr_t hi)
{
}

// @func 0x009d80c0
const Unk_AnimRemapTable* sub_09d80c0(const Unk_AnimTable* pTable, uint32_t index)
{
    if (index < pTable->m_numUsedRemapEntries)
        return pTable->m_entries[index].m_pTable;
    return NULL;
}

// @func 0x009d80e0
uint32_t sub_09d80e0(const Unk_AnimTable* pTable, uint32_t name)
{
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        if (pTable->m_entries[i].m_name == name)
            return pTable->m_entries[i].m_id;
    }
    return 0;
}

// @func 0x009d8120
// Anim by name through the remaps: the key of sub_09d81d0 (inlined, defined below), looked up
// with retargeting allowed.
const void* sub_09d8120(const Unk_AnimTable* pTable, uint32_t name)
{
    Unk_AnimStateSnapshot::Unk_AnimTableKey key = sub_09d81d0(pTable, name);
    return sub_09d7100(key.m_a, key.m_b, key.m_name, true);
}

// @func 0x009d81d0
// The (name, skeleton, hierarchy) key sub_09d8120 would look up.
Unk_AnimStateSnapshot::Unk_AnimTableKey sub_09d81d0(const Unk_AnimTable* pTable, uint32_t name)
{
    Unk_AnimStateSnapshot::Unk_AnimTableKey key;
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        const Unk_AnimRemapEntry& e = pTable->m_entries[i];
        if (!e.m_pTable)
            continue;
        const Unk_AnimSortedEntry* pMap = AnimTable_Search(e.m_pTable, name);
        if (pMap) {
            key.m_name = pMap->m_04;
            key.m_a = e.m_skelId;
            key.m_b = e.m_hierarchyId;
            return key;
        }
    }
    key.m_name = name;
    key.m_a = pTable->m_skelId;
    key.m_b = pTable->m_hierarchyId;
    return key;
}

// @func 0x009d8270
// Anim by name on the table's skeleton, no remap.
const void* sub_09d8270(const Unk_AnimTable* pTable, uint32_t name)
{
    return AnimTable_Lookup(pTable->m_skelId, name);
}

// @func 0x009d8300
// Anim by index on the table's skeleton (LookupAnimByIndex, inlined).
const void* sub_09d8300(const Unk_AnimTable* pTable, uint32_t index)
{
    return sub_09d72c0(pTable->m_skelId, index);
}

// @func 0x009d83e0
// Walks the remaps until one maps the name, then returns "" whether found or not (in this
// build the name text is not available [I]).
const char* sub_09d83e0(const Unk_AnimTable* pTable, uint32_t name)
{
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        const Unk_AnimRemapEntry& e = pTable->m_entries[i];
        if (e.m_pTable && AnimTable_Search(e.m_pTable, name))
            break;
    }
    return "";
}

// @func 0x009d8440
// Entry 15: the remap record `id` under the fixed name 0x44e7b74.  False when the record is missing.
bool sub_09d8440(Unk_AnimTable* pTable, uint32_t id)
{
    const Unk_AnimRemapTable* pRemap = (const Unk_AnimRemapTable*)LookupPointerOrDefault(id, NULL);
    if (!pRemap)
        return false;
    Unk_AnimRemapEntry& e = pTable->m_entries[15];
    e.m_type = 0;
    e.m_name = 0x44e7b74;
    e.m_id = id;
    e.m_skelId = 0;
    e.m_hierarchyId = 0;
    e.m_pTable = pRemap;
    e.m_group = 0;
    e.m_item = 0;
    return true;
}

// @func 0x009d84c0
// Name mapped by entry 15's table, or 0 (the table pointer is not NULL-checked).
uint32_t sub_09d84c0(const Unk_AnimTable* pTable, uint32_t name)
{
    const Unk_AnimSortedEntry* pMap = AnimTable_Search(pTable->m_entries[15].m_pTable, name);
    if (pMap)
        return pMap->m_04;
    return 0;
}

// @func 0x009d84e0
// Re-resolves every table pointer by id (after a reload [I]): the variation set, remap entries
// by record id, variation entries by group and item (an entry whose indices are out of range is
// removed), and entry 15.  Declared with a void* parameter in unk/anim-layer.h.
void sub_09d84e0(void* pAnimTable)
{
    Unk_AnimTable* pTable = (Unk_AnimTable*)pAnimTable;
    pTable->m_pInstanceVariations = (Unk_AnimVariationSet*)LookupPointerOrDefault(pTable->m_variationSet, NULL);
    int32_t count = pTable->m_numUsedRemapEntries;
    for (int32_t i = 0; i < count; i++) {
        Unk_AnimRemapEntry& e = pTable->m_entries[i];
        if (e.m_type == 0) {
            e.m_pTable = (const Unk_AnimRemapTable*)LookupPointerOrDefault(e.m_id, NULL);
            continue;
        }
        const Unk_AnimVariationSet* pSet = pTable->m_pInstanceVariations;
        if (e.m_group < pSet->m_numGroups && e.m_item < pSet->m_pGroups[e.m_group].m_count) {
            e.m_pTable = &pSet->m_pGroups[e.m_group].m_pItems[e.m_item];
            continue;
        }
        for (uint32_t j = i; j < (uint32_t)(count - 1); j++)
            AnimTable_CopyEntry(&pTable->m_entries[j], &pTable->m_entries[j + 1]);
        i--;
        count--;
    }
    pTable->m_entries[15].m_pTable = (const Unk_AnimRemapTable*)LookupPointerOrDefault(pTable->m_entries[15].m_id, NULL);
    pTable->m_numUsedRemapEntries = count;
}

// @func 0x009d8630
// Debug print of the entries.  The name of a remap entry prints as "" in this build [I].
void sub_09d8630(const Unk_AnimTable* pTable)
{
    sub_0c84610(2);
    sub_0c84640("Num Remap Entries: %u\n", pTable->m_numUsedRemapEntries);
    for (uint32_t i = 0; i < pTable->m_numUsedRemapEntries; i++) {
        if (pTable->m_entries[i].m_type == 1) {
            sub_0c84610(2);
            sub_0c84640("%u: Instance Variation %u\n", i, pTable->m_entries[i].m_group);
        } else {
            sub_0c84610(2);
            sub_0c84640("%u: %s\n", i, "");
        }
    }
}
// Explicit form of the listener sentinel's dynamic initialiser.
inline void* operator new(size_t,void* p) noexcept { return p; }

// @func 0x009d86f0
void sub_09d86f0() { new (&g_1724d08) Unk_AnimTableListener(); }
