// shared/src/ndlib/anim/anim-table.cpp (TU 1091, 0x9d6eb0..0x9d870e, 38 functions; 16 here).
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
// Not reconstructed here: LoginArtGroup 0x9d73a0, PushRemap 0x9d7a90, PushVariation 0x9d7ce0
// (not in this claim); the Unk_AnimTable object functions 0x9d79c0, 0x9d7a00, 0x9d7bc0,
// 0x9d7e70, 0x9d7f40, 0x9d7fd0, 0x9d80b0, 0x9d80c0, 0x9d80e0, 0x9d8120, 0x9d81d0, 0x9d8270,
// 0x9d8300, 0x9d83e0, 0x9d8440, 0x9d84c0, 0x9d84e0, 0x9d8630 (the object's layout, remap entries
// of 0x20 bytes up to +0x218, is not established well enough in this batch); and 0x9d86f0,
// the dynamic static initialiser of g_1724d08 (vtable vt_14eaed0, NULL links), folded into
// constant initialisation by clang as in skel-table.cpp.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"   // StringToStringId
#include "unk/ndlib-io.h"     // sub_0a5c8c0
#include "unk/startup.h"      // g_1524a70
#include "unk/ndphys.h"       // Unk_RetargetEntry
#include "unk/anim-layer.h"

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
Unk_AnimTableListener g_1724d08;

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
    pList->m_ids[pList->m_count++] = pEntry->m_srcId;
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
        int64_t numEntries = pGroup->m_numEntries;
        for (int64_t j = 0; j != numEntries; j++) {   // count-down loop: runs until the counter is 0
            Unk_9f99e0_Entry** ppItem = pGroup->m_pEntries[j].m_ppItem;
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
        int64_t numEntries = pGroup->m_numEntries;
        for (int64_t j = 0; j != numEntries; j++) {   // count-down loop: runs until the counter is 0
            Unk_9f99e0_Entry** ppItem = pGroup->m_pEntries[j].m_ppItem;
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
