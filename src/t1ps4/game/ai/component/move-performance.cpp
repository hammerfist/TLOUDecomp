// t1ps4/src/game/ai/component/move-performance.cpp (TU 226, 0x1cb550..0x1d02b1, 22 functions).
// Reconstruction by o55-gaic-3.  Path from the assert strings ('m_pCachedPerformanceInfo ==
// NULL', 'm_numUsedTableEntries < kMaxMpTableEntries', 'pPerformance->m_pDcDef->m_wallContact').
//
// Move performances of an NPC: animations played while moving (the object lives at +0x1520 of
// its owner, constructed by 0x16fac0 / 0x1710a0).  Up to kMaxMpTableEntries (4) DC tables are
// registered by key (AddTable / sub_01cc140 / sub_01cc1d0 / sub_01cc100); each table is held
// through a cached script-symbol pointer (Unk_ScriptPointer, unk/state-script.h) and lists
// 0x28-byte entries (Unk_MpTableEntry).  AllocateCache allocates per-entry cached records
// (0x70 bytes, Unk_MpCachedInfo) that sub_01cb6c0 fills from the owner's anim set through
// sub_01cb820; the anim-set id is kept at +0x170 so that sub_01cbe50 refills after a change.
// sub_01ccaa0 evaluates every entry into 0x140-byte performance records (Unk_MpPerformance) and
// sub_01d00a0 picks one of the valid records at random.
//
// Names with image evidence: AllocateCache, AddTable, KickContactRayCasts,
// CheckContactPerformanceContact (assert function names); m_pCachedPerformanceInfo,
// m_numUsedTableEntries, kMaxMpTableEntries, m_pDcDef, m_wallContact (assert expressions).
// Class names are placeholders; Unk_MovePerformance is INFERRED from the file name.
//
// LocomotionController uses this overlay through the MovePerformance ABI.
// Additional member reconstructions by pending2.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"    // NdGameObject, sub_07dcc00
#include "unk/bound-frame.h"    // BoundFrame, Locator, UnkQ_Rotate / UnkQ_Mul
#include "unk/simd-vec.h"
#include "unk/state-script.h"   // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/anim-layer.h"     // sub_09f99e0, sub_09dc5f0
#include "unk/memory.h"         // sub_0c6f800
#include "unk/startup.h"        // Unk_AllocContext
#include "unk/corelib-memory.h" // operator new[](size_t, const Unk_AllocContext*)
#include "unk/nav.h"            // g_15207a0 (debug options block)

#define MOVE_PERFORMANCE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/move-performance.cpp"

// One entry of a move-performance DC table (0x28 bytes, stride [V 0x1cb790]).
struct Unk_MpWallContact;
struct Unk_MpTableEntry
{
    U32   m_animId;      // +0x00 [V] sub_09f99e0 key (0x1cb860)
    U32   m_typeMask;    // +0x04 [V] bit (1 << type) tested by sub_01ccaa0
    U8    pad_08[8];
    Unk_MpWallContact* m_wallContact; // +0x10
    U8 pad_18[8];
    U8    m_flags;       // +0x20 [V] bit 1 tested by sub_01cb820
    U8    pad_21[7];
};

// The DC table (resolved through the script pointer).  [V]
struct Unk_MpTable
{
    U8                m_pad_00[8];
    Unk_MpTableEntry* m_entries;   // +0x08 [V]
    U32               m_count;     // +0x10 [V]
};

// Cached record of one table entry (0x70 bytes; written by sub_01cb820).  [V offsets]
struct Unk_MpCachedInfo
{
    U32      m_00;    // +0x00 [V] matched against the id by sub_01cbed0
    U32      m_04;    // +0x04 [V] same; the value kMpInvalidId marks an unused record
    U8       pad_08[8];
    Unk_Vec4 m_10;    // +0x10 [V]
    Unk_Vec4 m_20;    // +0x20 [V]
    Unk_Vec4 m_30;    // +0x30 [V]
    Unk_Vec4 m_40;    // +0x40 [V]
    Unk_Vec4 m_50;    // +0x50 [V]
    float    m_60;    // +0x60 [V] -1 or a value; >= 0 selects it in sub_01ccaa0
    float    m_64;    // +0x64 [V]
    bool     m_68;    // +0x68 [V]
    U8       pad_69[3];
    float    m_6c;    // +0x6c [V]
};

// Wall-contact part of a performance definition.  Only the members read here.  [V 0x1ccc79]
struct Unk_MpWallContact
{
    U8           pad_00[8];
    const float* m_08;   // +0x08 [V] passed as the third argument of sub_01cf730 [I type]
    float        m_phase;
    U32          pad_14;
    const void*  m_18;   // +0x18 [V] fourth argument of sub_01cf730
};

// Performance definition (DC).  [V]
struct Unk_MpDcDef
{
    U8                 pad_00[0x10];
    Unk_MpWallContact* m_wallContact;   // +0x10 [V][N 'pPerformance->m_pDcDef->m_wallContact']
};

// One evaluated performance (0x140 bytes: sub_01d00a0 allocates count * 0x140 and constructs
// the two BoundFrames of each).  [V offsets]
struct Unk_MpPerformance
{
    Unk_MpCachedInfo   m_info;     // +0x00 [V] same 0x70-byte layout (copied member by member)
    BoundFrame         m_frame0;   // +0x70 [V]
    BoundFrame         m_frame1;   // +0xd0 [V]
    U64                m_130;      // +0x130 [V] copied only
    const Unk_MpDcDef* m_pDcDef;   // +0x138 [V][N 'pPerformance->m_pDcDef']
};

// A registered table: key + cached script pointer to the table (0x20 bytes).  [V]
struct Unk_MpTableRef
{
    StringId32        m_key;     // +0x00 [V]
    U32               pad_04;
    Unk_ScriptPointer m_table;   // +0x08 [V]

    // Inlined into the constructor; the key is left unset.  [V 0x1cb56e]
    Unk_MpTableRef()
    {
        m_table.m_ptr = NULL;
        m_table.m_loadCount = -1;
        m_table.m_id = 0;
        m_table.m_pInfo = NULL;
    }
};

// The script pointer is stored member by member in the order ptr, id, info, load count
// (AddTable 0x1cc0b2, sub_01cc140 0x1cc199).  INFERRED helper.
static inline void Unk_MpCopyPointer(Unk_ScriptPointer* pDst, const Unk_ScriptPointer* pSrc)
{
    pDst->m_ptr = pSrc->m_ptr;
    pDst->m_id = pSrc->m_id;
    pDst->m_pInfo = pSrc->m_pInfo;
    pDst->m_loadCount = pSrc->m_loadCount;
}

// The id kept at +0x170: the first word of the record reached through the anim control's
// +0x48 pointer (0 when there is none).  [V 0x1cb7e8]  Role INFERRED (anim set of the owner).
static inline U32 Unk_MpAnimSetId(NdGameObject* pObj)
{
    void* pAnimControl = sub_07dcc00(pObj);
    const U32* p = **(const U32***)((U8*)pAnimControl + 0x48);
    return p ? *p : 0;
}

// Slot +0x2c0 (NdGameObject::vf_2c0 = 0x7e1a60, GetSkeletonId) with a NULL argument.
static inline U32 Unk_MpSkeletonId(NdGameObject* pObj)
{
    return pObj->vf_2c0(NULL);
}

// Not a constant expression, so the function-local static below is initialised under a guard
// as in the image (0x1cbeee).  INFERRED helper.
static inline StringId32 Unk_MpSid(U32 v) { return v; }

static const U32 kMaxMpTableEntries = 4;   // [N] assert text; value from 'cmp 4' (0x1cbffb)

class Unk_MovePerformance
{
public:
    Unk_MovePerformance();

    virtual void vf_00();   // +0x00 0x1d02b0 (empty); vtable 0x14951c8, one slot

    bool AllocateCache(U32 count);
    void sub_01cb6c0(NdGameObject* pObj);
    bool sub_01cb820(NdGameObject* pObj, const Unk_MpTableEntry* pEntry, Unk_MpCachedInfo* pOut);
    void sub_01cbe50(NdGameObject* pObj);
    void sub_01cbea0(I64 delta, uintptr_t lo, uintptr_t hi);
    bool sub_01cbed0(StringId32 id, Unk_MpCachedInfo* pOut);
    void sub_01cbfd0();
    bool AddTable(NdGameObject* pObj, StringId32 key, StringId32 tableId);
    StringId32 sub_01cc100(StringId32 key);
    bool sub_01cc140(NdGameObject* pObj, StringId32 key);
    bool sub_01cc1d0(NdGameObject* pObj, StringId32 key);
    bool sub_01cc790(Locator* pOut, NdGameObject* pObj, U32 animId, const Unk_MpWallContact* pEntry,
                     const Locator* pRef);
    U32  sub_01cca10();
    U32  sub_01ccaa0(NdGameObject* pObj, const void* a2, const void* a3, I32 type, U32 maxCount,
                     Unk_MpPerformance* pOut);
    void KickContactRayCasts(NdGameObject*, const Unk_Vec4&);
    bool sub_01cce30(NdGameObject* pObj, const Unk_MpTableEntry* pEntry, const void* a3,
                     Unk_MpPerformance* pPerf, I32 a5);
    bool sub_01cda40(NdGameObject* pObj, const void* a2, const void* a3, Unk_MpPerformance* pPerf,
                     I32 a5);
    bool CheckContactPerformanceContact(NdGameObject* pObj, Unk_MpPerformance* pPerformance,
                                        const void* a3);
    bool sub_01cf730(NdGameObject* pObj, Unk_MpPerformance* pPerf, const float* a3, const void* a4,
                     I32 a5);
    bool sub_01d00a0(NdGameObject* pObj, const void* a2, const void* a3, I32 type,
                     Unk_MpPerformance* pOut);

    Unk_MpTableRef    m_tables[kMaxMpTableEntries];   // +0x08 [V]
    U32               m_numUsedTableEntries;          // +0x88 [V][N]
    U32               pad_8c;
    U8                m_castJob[0xd0];                // +0x90 [V] ray-cast job (ctor sub_0935bc0)
    U32               m_castAnimIds[4];
    U32               m_animSetId;                    // +0x170 [V] see Unk_MpAnimSetId [I name]
    U32               m_cacheCount;                   // +0x174 [V] records allocated [I name]
    U32               m_cacheUsed;                    // +0x178 [V] records filled [I name]
    U32               pad_17c;
    Unk_MpCachedInfo* m_pCachedPerformanceInfo;       // +0x180 [V][N]
    bool              m_cacheValid;                   // +0x188 [V] set when filled [I name]
};

// @func 0x001cb550
// Constructor.  Callers 0x16fac0, 0x1710a0.
Unk_MovePerformance::Unk_MovePerformance()
{
    m_numUsedTableEntries = 0;
    sub_0935bc0((Unk_CastJob*)m_castJob);
    m_animSetId = 0;
    m_cacheCount = 0;
    m_cacheUsed = 0;
    m_pCachedPerformanceInfo = NULL;
    m_cacheValid = false;
}

// @func 0x001cb630
// AllocateCache (string-evidence).  The records are cleared, not constructed.
bool Unk_MovePerformance::AllocateCache(U32 count)
{
    RECON_ASSERT(m_pCachedPerformanceInfo == NULL, "m_pCachedPerformanceInfo == NULL",
                 MOVE_PERFORMANCE_FILE, "AllocateCache", 0x4a);
    m_pCachedPerformanceInfo = (Unk_MpCachedInfo*)operator new[](count * sizeof(Unk_MpCachedInfo));
    memset(m_pCachedPerformanceInfo, 0, count * sizeof(Unk_MpCachedInfo));
    m_cacheCount = count;
    m_cacheValid = false;
    return true;
}

// @func 0x001cb6c0
// Refill the cached records from every entry of every registered table, then remember the
// anim-set id.  Called by AddTable, sub_01cc140 and sub_01cbe50.
void Unk_MovePerformance::sub_01cb6c0(NdGameObject* pObj)
{
    if (m_pCachedPerformanceInfo == NULL || m_cacheCount == 0)
        return;
    memset(m_pCachedPerformanceInfo, 0, m_cacheCount * sizeof(Unk_MpCachedInfo));
    U32 used = 0;
    for (U32 i = 0; i < m_numUsedTableEntries && used < m_cacheCount; i++) {
        const Unk_MpTable* pTable = (const Unk_MpTable*)Unk_ScriptPointerGet(&m_tables[i].m_table);
        if (pTable == NULL)
            continue;
        for (U32 j = 0; j < pTable->m_count && used < m_cacheCount; j++)
            used += sub_01cb820(pObj, &pTable->m_entries[j], &m_pCachedPerformanceInfo[used]);
    }
    m_cacheValid = true;
    m_cacheUsed = used;
    m_animSetId = Unk_MpAnimSetId(pObj);
}

// @func 0x001cbe50
// Refill when the object's anim-set id changed.  Caller 0x17ae90 (tail).
void Unk_MovePerformance::sub_01cbe50(NdGameObject* pObj)
{
    if (pObj != NULL && Unk_MpAnimSetId(pObj) != m_animSetId)
        sub_01cb6c0(pObj);
}

// @func 0x001cbea0
// Relocate the cache pointer when it lies in [lo, hi).  No references in the image.
void Unk_MovePerformance::sub_01cbea0(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)m_pCachedPerformanceInfo;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pCachedPerformanceInfo = (Unk_MpCachedInfo*)(p + delta);
}

// @func 0x001cbed0
// Copy out the cached record whose +0x04 or +0x00 word is `id`, skipping records whose
// +0x04 word is 0x63d128db.  Callers 0x16fac0, 0x173dd0.
bool Unk_MovePerformance::sub_01cbed0(StringId32 id, Unk_MpCachedInfo* pOut)
{
    if (m_pCachedPerformanceInfo == NULL)
        return false;
    // Retain the full 32-bit static at 0x157dfc0 (loaded by the loop at 0x1cbf30).
    static StringId32 kMpInvalidId __attribute__((used)) = Unk_MpSid(0x63d128db);
    for (U32 i = 0; i < m_cacheCount; i++) {
        const Unk_MpCachedInfo& info = m_pCachedPerformanceInfo[i];
        if (info.m_04 == kMpInvalidId)
            continue;
        if (info.m_04 == id || info.m_00 == id) {
            pOut->m_00 = info.m_00;
            pOut->m_04 = info.m_04;
            pOut->m_10 = info.m_10;
            pOut->m_20 = info.m_20;
            pOut->m_30 = info.m_30;
            pOut->m_40 = info.m_40;
            pOut->m_50 = info.m_50;
            // Last vector store includes the padding between m_68 and m_6c.
            __builtin_memmove((U8*)pOut + 0x60, (const U8*)&info + 0x60, 16);
            return true;
        }
    }
    return false;
}

// @func 0x001cbfd0
// Empty (`ret`); no references in the image.  Signature UNRESOLVED.
void Unk_MovePerformance::sub_01cbfd0()
{
}

// @func 0x001cbfe0
// AddTable (string-evidence): register the DC table `tableId` under `key`.  The assert is
// followed by the same test (line 0x117).  Fails when the symbol does not resolve.
bool Unk_MovePerformance::AddTable(NdGameObject* pObj, StringId32 key, StringId32 tableId)
{
    RECON_ASSERT(m_numUsedTableEntries < kMaxMpTableEntries, "m_numUsedTableEntries < kMaxMpTableEntries",
                 MOVE_PERFORMANCE_FILE, "AddTable", 0x117);
    if (m_numUsedTableEntries >= kMaxMpTableEntries)
        return false;
    Unk_ScriptPointer table;
    table.m_ptr = NULL;
    table.m_loadCount = -1;
    table.m_id = tableId;
    table.m_pInfo = NULL;
    sub_002e8f0(&table);
    if (Unk_ScriptPointerGet(&table) == NULL)
        return false;
    Unk_MpTableRef& ref = m_tables[m_numUsedTableEntries++];
    ref.m_key = key;
    Unk_MpCopyPointer(&ref.m_table, &table);
    sub_01cb6c0(pObj);
    return true;
}

// @func 0x001cc100
// Script symbol id of the table registered under `key` (0 if none).  Caller 0x16fac0.
StringId32 Unk_MovePerformance::sub_01cc100(StringId32 key)
{
    for (U32 i = 0; i < m_numUsedTableEntries; i++) {
        if (m_tables[i].m_key == key)
            return m_tables[i].m_table.m_id;
    }
    return 0;
}

// @func 0x001cc140
// Remove the table registered under `key` (the last entry moves into its slot) and refill.
// Caller 0x16fac0.
bool Unk_MovePerformance::sub_01cc140(NdGameObject* pObj, StringId32 key)
{
    for (U32 i = 0; i < m_numUsedTableEntries; i++) {
        if (m_tables[i].m_key == key) {
            m_numUsedTableEntries--;
            if (i < m_numUsedTableEntries) {
                Unk_MpTableRef& last = m_tables[m_numUsedTableEntries];
                m_tables[i].m_key = last.m_key;
                Unk_MpCopyPointer(&m_tables[i].m_table, &last.m_table);
            }
            sub_01cb6c0(pObj);
            return true;
        }
    }
    return false;
}

// @func 0x001cc1d0
// A table is registered under `key`.  The object argument is not used.
bool Unk_MovePerformance::sub_01cc1d0(NdGameObject* pObj, StringId32 key)
{
    for (U32 i = 0; i < m_numUsedTableEntries; i++) {
        if (m_tables[i].m_key == key)
            return true;
    }
    return false;
}

// @func 0x001cc790
// Locator of the entry's anim at its phase: the 0x4f72228e channel expressed through the
// 0x76655cc5 channel, then through *pRef.  `this` is not used; no references in the image.
bool Unk_MovePerformance::sub_01cc790(Locator* pOut, NdGameObject* pObj, U32 animId,
                                      const Unk_MpWallContact* pEntry, const Locator* pRef)
{
    void* pAnimControl = sub_07dcc00(pObj);
    if (pAnimControl == NULL)
        return false;
    const Unk_9f99e0_Entry* pAnim = sub_09f99e0(pAnimControl, animId);
    if (pAnim == NULL)
        return false;
    U32 skelId = Unk_MpSkeletonId(pObj);
    if (skelId == 0)
        return false;
    Locator locA;
    if (!sub_09dc5f0(skelId, pAnim, 0x4f72228e, &locA, false, false, 0, pEntry->m_phase))
        return false;
    Locator locB;
    if (!sub_09dc5f0(skelId, pAnim, 0x76655cc5, &locB, false, false, 0, pEntry->m_phase))
        return false;
    __m128 q = locB.m_rot.m;
    __m128 pos = _mm_add_ps(UnkQ_Rotate(q, locA.m_pos.m), locB.m_pos.m);
    __m128 rot = UnkQ_Mul(q, locA.m_rot.m);
    __m128 r = pRef->m_rot.m;
    pOut->m_pos.m = _mm_add_ps(UnkQ_Rotate(r, pos), pRef->m_pos.m);
    pOut->m_rot.m = UnkQ_Mul(r, rot);
    return true;
}

// @func 0x001cca10
// Number of entries over all registered tables (inlined into sub_01d00a0).
U32 Unk_MovePerformance::sub_01cca10()
{
    U32 total = 0;
    for (U32 i = 0; i < m_numUsedTableEntries; i++) {
        if (const Unk_MpTable* pTable = (const Unk_MpTable*)Unk_ScriptPointerGet(&m_tables[i].m_table))
            total += pTable->m_count;
    }
    return total;
}

// @func 0x001ccaa0
// Evaluate the entries (of type `type` when type <= 2) into pOut[] until maxCount records
// pass; returns the number written.  Off when the debug byte g_15207a0 +0x62 is set.
// Callers 0x16fac0, sub_01d00a0.
U32 Unk_MovePerformance::sub_01ccaa0(NdGameObject* pObj, const void* a2, const void* a3, I32 type,
                                     U32 maxCount, Unk_MpPerformance* pOut)
{
    U32 n = 0;
    if (g_15207a0[0x62] != 0)
        return 0;
    if (pObj == NULL || pOut == NULL)
        return 0;
    for (U32 i = 0; i < m_numUsedTableEntries; i++) {
        const Unk_MpTable* pTable = (const Unk_MpTable*)Unk_ScriptPointerGet(&m_tables[i].m_table);
        if (pTable == NULL)
            continue;
        for (U32 j = 0; n < maxCount && j < pTable->m_count; j++) {
            const Unk_MpTableEntry* pEntry = &pTable->m_entries[j];
            if (type <= 2 && !(pEntry->m_typeMask & (1 << type)))
                continue;
            Unk_MpPerformance* pPerf = &pOut[n];
            if (!sub_01cce30(pObj, pEntry, a3, pPerf, 0))
                continue;
            if (a2 != NULL && !sub_01cda40(pObj, a2, a3, pPerf, 0))
                continue;
            const float* p3 = pPerf->m_info.m_60 >= 0.0f ? &pPerf->m_info.m_60 : NULL;
            const void* p4 = NULL;
            if (pPerf->m_pDcDef->m_wallContact != NULL) {
                if (!CheckContactPerformanceContact(pObj, pPerf, NULL))
                    continue;
                p3 = pPerf->m_pDcDef->m_wallContact->m_08;
                p4 = pPerf->m_pDcDef->m_wallContact->m_18;
            }
            n += sub_01cf730(pObj, pPerf, p3, p4, 0);
        }
    }
    return n;
}

// @func 0x001d00a0
// Evaluate every entry into a temporary array (allocator context 0xb, never freed here) and
// copy one passing record, chosen with sub_0c6f800() % count, to *pOut.  Caller 0x184d60.
bool Unk_MovePerformance::sub_01d00a0(NdGameObject* pObj, const void* a2, const void* a3, I32 type,
                                      Unk_MpPerformance* pOut)
{
    if (pObj == NULL || pOut == NULL)
        return false;
    U32 total = sub_01cca10();
    if (total == 0)
        return false;
    Unk_AllocContext ctx = { 0xb };
    Unk_MpPerformance* pAll = new (&ctx) Unk_MpPerformance[total];
    if (pAll == NULL)
        return false;
    U32 n = sub_01ccaa0(pObj, a2, a3, type, total, pAll);
    if (n == 0)
        return false;
    I32 index = sub_0c6f800() % n;
    *pOut = pAll[index];
    return true;
}

// @func 0x001d02b0
// vf_00: empty (the only slot of vtable 0x14951c8).
void Unk_MovePerformance::vf_00()
{
}

#include "unk/ai-anim-controllers.h"
#include "unk/ndphys.h"
using namespace Unk_Ctrl;
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
static float mpLength(__m128 v) { return sqrtf(dot(v,v)); }
static float mpAngle(__m128 a,__m128 b) {
    return acosf(__builtin_fminf(1,__builtin_fmaxf(-1,dot(a,b))));
}


// @func 0x001cb820
bool Unk_MovePerformance::sub_01cb820(NdGameObject* p,const Unk_MpTableEntry* entry,Unk_MpCachedInfo* out)
{
    U32 skel=Unk_MpSkeletonId(p);
    auto* clip=sub_09f99e0(anim(p),entry->m_animId);
    if (!out || !clip) return false;
    g_1721c50.TryCacheAnim(clip,0x76655cc5,0,1);
    g_1721c50.TryCacheAnim(clip,0xeb87513f,0,1);
    float step=at<float>(at<void*>((void*)clip,0x28),0x24);
    Locator start,prev,end;
    for (U32 i=1;i<=5;i++) {
        if (!ReadCachedChannel(&g_1721c50,skel,clip,0x76655cc5,&start,i*step)) return false;
        if (mpLength(start.m_pos.m)>1e-5f) break;
    }
    if (!ReadCachedChannel(&g_1721c50,skel,clip,0x76655cc5,&prev,1-3*step) ||
        !ReadCachedChannel(&g_1721c50,skel,clip,0x76655cc5,&end,1)) return false;
    auto zero=_mm_setzero_ps(),a=unit(start.m_pos.m,zero),b=unit(end.m_pos.m-prev.m_pos.m,zero);
    float dist=0;
    if (entry->m_flags&2) dist=mpLength(zero-end.m_pos.m)*.5f;
    else if (dot(a,b)<.9f) {
        auto dir=unit(end.m_pos.m,zero);
        float angle=mpAngle(b,dir);
        float den=sinf(3.14159265f-angle-mpAngle(a,dir));
        if (fabsf(den)>.001f) dist=mpLength(end.m_pos.m)*sinf(angle)/den;
    }
    out->m_00=entry->m_animId;
    out->m_04=at<U32>((void*)clip,0x18);
    out->m_10=end.m_pos;
    out->m_20=prev.m_rot;
    out->m_30=dist>0?a:_mm_setr_ps(0,0,1,0);
    out->m_40=b;
    out->m_50=a*_mm_set1_ps(dist);
    out->m_6c=sub_09dc500(clip);
    auto* settings=at<float*>((void*)entry,8);
    if (settings) {
        memcpy(&out->m_60,settings,12);
        out->m_64=__builtin_fminf(out->m_64,(1-out->m_60)*__builtin_fmaxf(0,sub_09dc500(clip)-.4f));
    } else {
        out->m_60=out->m_64=-1;
        out->m_68=true;
    }
    return true;
}


// @func 0x001cc210
void Unk_MovePerformance::KickContactRayCasts(NdGameObject* p,const Unk_Vec4& direction)
{
    U32 n=0;
    Unk_Vec4 from[4],to[4];
    for (U32 i=0;i<m_numUsedTableEntries && n<4;i++) {
        auto* table=(const Unk_MpTable*)Unk_ScriptPointerGet(&m_tables[i].m_table);
        if (!table) continue;
        for (U32 j=0;j<table->m_count && n<4;j++) {
            auto& e=table->m_entries[j];
            if (!e.m_wallContact) continue;
            Locator ref(at<Unk_Vec4>(p,0x110).m,sub_0c6e230(direction,_mm_setr_ps(0,1,0,0),true).m);
            Locator loc;
            if (!sub_01cc790(&loc,p,e.m_animId,e.m_wallContact,&ref)) continue;
            auto delta=axisZ(loc.m_rot.m)*_mm_set1_ps(at<float>(e.m_wallContact,0));
            from[n]=loc.m_pos.m+delta;
            to[n]=loc.m_pos.m-delta;
            m_castAnimIds[n++]=e.m_animId;
        }
    }
    if (!n) return;
    auto* job=(Unk_CastJob*)m_castJob;
    sub_0935c70(job,n,1,32,6,nullptr,0);
    for (U32 i=0;i<n;++i) sub_0935fd0(job,i,&from[i],&to[i]);
    U64 empty[2]={};
    sub_0936160(job,0x10001a,0,empty);
    sub_0935e50(job,MOVE_PERFORMANCE_FILE,0x1c8,"KickContactRayCasts",n);
}


// @func 0x001cef90
bool Unk_MovePerformance::CheckContactPerformanceContact(NdGameObject* p,Unk_MpPerformance* perf,const void*)
{
    RECON_ASSERT(p,"pNavChar",MOVE_PERFORMANCE_FILE,"CheckContactPerformanceContact",0x444);
    RECON_ASSERT(perf,"pPerformance",MOVE_PERFORMANCE_FILE,"CheckContactPerformanceContact",0x445);
    RECON_ASSERT(perf->m_pDcDef,"pPerformance->m_pDcDef",MOVE_PERFORMANCE_FILE,"CheckContactPerformanceContact",0x446);
    RECON_ASSERT(perf->m_pDcDef->m_wallContact,"pPerformance->m_pDcDef->m_wallContact",MOVE_PERFORMANCE_FILE,"CheckContactPerformanceContact",0x447);
    auto* job=(Unk_CastJob*)m_castJob;
    ((ICollCastJob*)job)->sub_0927f80();
    if (!sub_0935fa0(job)) return false;
    struct Close { Unk_CastJob* job; ~Close() { sub_0935fc0(job); } } close{job};
    auto* nav=sub_08693c0((Unk_NavCharacter*)p);
    if (!nav || !sub_08990d0((Unk_NavMeshHandle*)nav)) return false;
    U32 id=perf->m_info.m_04;
    Locator pose;
    auto& frame=perf->m_frame0.m_loc;
    if (!sub_01cc790(&pose,p,id,perf->m_pDcDef->m_wallContact,&frame)) return false;
    U32 count=at<U32>(job,0x50),i=0;
    while (i<count && m_castAnimIds[i]!=id) ++i;
    if (i==count || !sub_0936800(job,i,0)) return false;
    auto normal=sub_0936ab0(job,i,0);
    auto point=sub_0936a50(job,i,0);
    if (-dot(normal.m,axisZ(pose.m_rot.m))<cosf(.26179939f)) return false;
    auto wall=sub_0c6e230(normal,_mm_setr_ps(0,1,0,0),true);
    auto local=UnkQ_InvRotate(pose.m_rot.m,frame.m_pos.m-pose.m_pos.m);
    auto turn=UnkQ_Mul(UnkQ_Conj(pose.m_rot.m),frame.m_rot.m);
    Locator adjusted(point.m+UnkQ_Rotate(wall.m,local),UnkQ_Mul(wall.m,turn));
    perf->m_frame1=BoundFrame(adjusted,Unk_Binding());
    return true;
}

static float mpClamp(float x) { return x<0?0:x>1?1:x; }

// @func 0x001cf730
bool Unk_MovePerformance::sub_01cf730(NdGameObject* p,Unk_MpPerformance* perf,const float* a,const void* b,I32)
{
    auto* nav=sub_08693c0((Unk_NavCharacter*)p);
    if (!nav) return false;
    auto* ac=anim(p);
    if (!ac) return false;
    auto* mesh=sub_08990d0((Unk_NavMeshHandle*)nav);
    if (!mesh) return false;
    auto* clip=sub_09f99e0(ac,perf->m_info.m_04);
    if (!clip) return false;
    auto* layer=(Unk_AnimStateLayer*)sub_09fade0(ac);
    auto* state=layer?sub_09fbd30(layer):nullptr;
    Unk_Mat44 mat;
    if (state && (at<U8>((void*)state,0xfc)&2))
        mat=at<Unk_AnimStateSnapshot>((void*)state,0x90).sub_09d00e0();
    else {
        mat.row[0]=_mm_set_ss(1);
        mat.row[1]=_mm_setr_ps(0,1,0,0);
        mat.row[2]=_mm_setr_ps(0,0,1,0);
        mat.row[3]=_mm_setr_ps(0,0,0,1);
    }
    U32 skel=Unk_MpSkeletonId(p);
    auto* info=at<void*>((void*)clip,0x28);
    float step=at<float>(info,0x24),duration=at<float>(info,0x28)*at<float>(info,0x2c);
    bool edge=at<U8>((void*)perf->m_pDcDef,0x20)&2;
    Locator base(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    Unk_Vec4 prev=at<Unk_Vec4>(p,0x110);
    for (float t=0;t<=1;t+=step) {
        const float* alt=(const float*)b;
        bool swap=alt && t>=alt[0];
        auto& first=(swap?perf->m_frame1:perf->m_frame0).m_loc;
        auto& second=(swap?perf->m_frame0:perf->m_frame1).m_loc;
        auto* blend=swap?alt:a;
        bool interpolate=blend && blend[0]>=0;
        float w=0;
        if (interpolate) {
            float end=mpClamp(blend[0]+blend[1]/duration);
            w=sub_09dbeb0(((const U8*)blend)[8],mpClamp((t-blend[0])/(end-blend[0])));
            sub_0cd19b0(first.m_rot,second.m_rot,_mm_set1_ps(w));
        }
        Locator loc;
        if (!sub_09d6770(skel,clip,&base,0xeb87513f,false,&loc,t)) return false;
        auto v=loc.m_pos.m;
        auto offset=UnkV_Splat0(v)*mat.row[0].m+UnkV_Splat1(v)*mat.row[1].m+UnkV_Splat2(v)*mat.row[2].m;
        Unk_Vec4 next=first.m_pos.m+UnkQ_Rotate(first.m_rot.m,offset);
        if (interpolate) {
            auto target=second.m_pos.m+UnkQ_Rotate(second.m_rot.m,offset);
            next=next.m+(target-next.m)*_mm_set1_ps(w);
            sub_0cd19b0(UnkQ_Mul(first.m_rot.m,loc.m_rot.m),UnkQ_Mul(second.m_rot.m,loc.m_rot.m),_mm_set1_ps(w));
        }
        if (!edge) {
            if (!nav->sub_089f670(prev,next)) return false;
        } else {
            Unk_NavMeshMove move{};
            move.m_start=prev.m-mesh->m_50.m;
            move.m_move=next.m-prev.m;
            sub_089d1b0(mesh,&move);
            if (move.m_hit) {
                if (!move.m_pPoly || !(at<U8>((void*)move.m_pPoly,0x61)&0x20)) return false;
            } else if (!nav->sub_089f6c0(prev,next) || !nav->sub_089e140(prev,next)) return false;
        }
        prev=next;
    }
    return true;
}
Unk_Vec4 sub_0c700f0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
void* sub_04d6c80();
float sub_0870f40(Process*,bool);


// @func 0x001cce30
bool Unk_MovePerformance::sub_01cce30(NdGameObject* p,const Unk_MpTableEntry* entry,const void* direction,Unk_MpPerformance* perf,I32)
{
    if (!p || !entry || !perf) return false;
    Unk_MpCachedInfo info;
    if (m_cacheValid) {
        if (!m_pCachedPerformanceInfo || !sub_01cbed0(entry->m_animId,&info)) return false;
    } else if (!sub_01cb820(p,entry,&info)) return false;
    perf->m_info=info;
    perf->m_pDcDef=(const Unk_MpDcDef*)entry;
    auto& frame=at<BoundFrame>(p,0xd0);
    perf->m_frame0=frame;
    at<float>(perf,0x130)=1;
    auto dir=((const Unk_Vec4*)direction)->m;
    auto up=_mm_setr_ps(0,1,0,0);
    auto facing=sub_0c6e230(dir,up,true);
    auto& loc=perf->m_frame0.m_loc;
    loc.m_rot=facing;
    if (entry->m_flags&2) {
        auto handle=sub_04aac00(0);
        auto* player=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(&handle,0),at<U32>(&handle,8));
        if (!player) return false;
        auto* snap=at<ProcessSnapshot*>(player,0x80);
        if (!snap || !sub_0a73a90(snap) || !Unk_TypeRecordIsA(at<void*>(snap,8),sub_04d6c80())) return false;
        auto* clip=sub_09f99e0(anim(p),info.m_04);
        Locator sample;
        if (!clip || !sub_09dc5f0(Unk_MpSkeletonId(p),clip,0x31db248,&sample,false,false,0,.5f)) return false;
        auto* space=frame.GetParentSpace();
        auto& target=at<BoundFrame>(snap,0x60);
        auto pos=UnkQ_InvRotate(space->m_rot.m,target.GetLocatorWs().m_pos.m-space->m_pos.m);
        auto delta=pos-frame.m_loc.m_pos.m;
        auto side=dir*_mm_set1_ps(dot(dir,delta))-delta;
        auto offset=sub_0c700f0(side,_mm_setzero_ps(),_mm_set1_ps(.35f)).m;
        auto right=axisX(frame.m_loc.m_rot.m);
        if ((dot(_mm_blend_ps(right,_mm_setzero_ps(),2),delta)<0)!=(sample.m_pos.m[0]<0)) return false;
        auto rot=sub_0c6e230(info.m_30,up,true).m;
        auto diff=UnkQ_Mul(frame.m_loc.m_rot.m,UnkQ_Conj(UnkQ_Mul(facing.m,rot)));
        auto start=pos+offset-UnkQ_Rotate(diff,info.m_50.m);
        auto turn=UnkQ_Mul(diff,rot);
        auto end=start+UnkQ_Rotate(turn,info.m_10.m);
        auto future=sub_0c700f0(at<Unk_Vec4>(snap,0xf0).m*_mm_set1_ps(info.m_6c),
                                _mm_setzero_ps(),_mm_set1_ps(mpLength(pos-end)));
        auto predicted=UnkQ_InvRotate(space->m_rot.m,target.GetLocatorWs().m_pos.m+future.m-space->m_pos.m);
        if (sub_0870f40((Process*)p,true)>mpLength(end-predicted) ||
            mpLength(frame.m_loc.m_pos.m-start)>at<float>((void*)entry,0x1c)) return false;
        loc.m_pos=start;
        loc.m_rot=turn;
        if (info.m_6c>0) {
            float ratio=mpLength(at<Unk_Vec4>(p,0x230).m)/(mpLength(info.m_10.m)/info.m_6c);
            at<float>(perf,0x130)=__builtin_fmaxf(.5f,mpClamp(ratio));
        }
    }
    perf->m_frame1=perf->m_frame0;
    return true;
}

static __m128 mpCorrection(__m128 a,__m128 b,float limit)
{
    auto z=_mm_setr_ps(0,0,1,0);
    a=unit(a,z);
    b=unit(b,z);
    float d=dot(a,b);
    if (d>=.999999f) return _mm_setr_ps(0,0,0,1);
    auto axis=_mm_setr_ps(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0);
    axis=unit(axis,_mm_setr_ps(0,1,0,0));
    float angle=__builtin_fminf(mpAngle(a,b),limit)*.5f;
    return _mm_blend_ps(axis*_mm_set1_ps(sinf(angle)),_mm_set1_ps(cosf(angle)),8);
}


// @func 0x001cda40
bool Unk_MovePerformance::sub_01cda40(NdGameObject* p,const void* a,const void* b,Unk_MpPerformance* perf,I32)
{
    auto* path=(const Unk_PathWaypoints*)a;
    if (!path) return false;
    RECON_ASSERT((U32)path->m_count<=64,"m_count >= 0 && m_count <= kMaxCount","../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    U32 n=path->m_count;
    if (n>64 || n<2 || !perf) return false;
    auto* layer=(Unk_AnimStateLayer*)sub_09fade0(anim(p));
    auto* state=layer?sub_09fbd30(layer):nullptr;
    auto pivot=perf->m_info.m_50.m;
    auto end=perf->m_info.m_10.m;
    if (state && (at<U8>((void*)state,0xfc)&2)) {
        auto mat=at<Unk_AnimStateSnapshot>((void*)state,0x90).sub_09d00e0();
        auto transform=[&](__m128 v){ return mat.row[0].m*UnkV_Splat0(v)+mat.row[1].m*UnkV_Splat1(v)+mat.row[2].m*UnkV_Splat2(v); };
        pivot=transform(pivot);
        end=transform(end)+mat.row[3].m;
    }
    auto& loc=perf->m_frame0.m_loc;
    auto pos=loc.m_pos.m,rot=loc.m_rot.m;
    auto initial=pos+UnkQ_Rotate(rot,end);
    float distance=0;
    I32 index=-1;
    auto nearPoint=path->sub_0897ef0(initial,&distance,&index);
    auto center=pos+UnkQ_Rotate(rot,pivot);
    float limit=at<float>((void*)perf->m_pDcDef,0x18)*.017453293f;
    auto q1=mpCorrection(initial-center,nearPoint.m-center,limit);
    auto turn=UnkQ_Mul(q1,rot);
    auto start=center+UnkQ_Rotate(q1,pos-center);
    auto tangent=path->m_points[index+1].m-path->m_points[index].m;
    auto along=unit(_mm_blend_ps(tangent,_mm_setzero_ps(),10),_mm_setr_ps(0,0,1,0));
    auto heading=UnkQ_Rotate(turn,perf->m_info.m_40.m);
    auto q2=mpCorrection(heading,along,limit);
    auto adjusted=start+UnkQ_Rotate(turn,end);
    auto origin=adjusted+UnkQ_Rotate(q2,start-adjusted);
    auto finalRot=UnkQ_Mul(q2,turn);
    auto result=origin+UnkQ_Rotate(finalRot,end);
    float remaining=mpLength(result-path->m_points[n-1].m);
    float margin=at<float>(sub_086a4d0((Character*)p),0x54);
    auto* ctrl=slot<void*>(at<void*>(p,0x610),0x38);
    if (slot<float>(ctrl,0x1d0)>margin+remaining) return false;
    auto shift=origin+UnkQ_Rotate(finalRot,pivot)-center;
    auto forward=_mm_blend_ps(axisZ(rot),_mm_setzero_ps(),2);
    auto closest=path->sub_0897ef0(result,&distance,nullptr);
    if (fabsf(dot(forward,shift))>.17f) return false;
    if (dot(UnkQ_Rotate(q2,heading),along)<.8f) return false;
    if (dot(UnkQ_Rotate(turn,perf->m_info.m_30.m),((const Unk_Vec4*)b)->m)<.9f) return false;
    auto err=_mm_blend_ps(closest.m-result,_mm_setzero_ps(),2);
    float tolerance=at<float>((void*)perf->m_pDcDef,0x1c);
    if (dot(err,err)>tolerance*tolerance) return false;
    perf->m_frame1=perf->m_frame0;
    perf->m_frame1.m_loc=Locator(origin,finalRot);
    return true;
}
