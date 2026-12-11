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
// The class is a file-local overlay: no reconstructed TU touches it yet (the owners 0x16fac0,
// 0x1710a0, 0x173dd0, 0x17ae50, 0x17ae90, 0x184d60 are not reconstructed).  Proposal: move it
// into unk/game-ai.h with the owner (that header would then need unk/state-script.h).
//
// Not reconstructed (too large for this batch; declared as members only):
//   0x1cb820 (1573 B, fills one cached record from the anim's align channels),
//   0x1cc210 KickContactRayCasts (1401 B), 0x1cce30 (3088 B), 0x1cda40 (5451 B),
//   0x1cef90 CheckContactPerformanceContact (1944 B), 0x1cf730 (2407 B).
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
struct Unk_MpTableEntry
{
    U32   m_animId;      // +0x00 [V] sub_09f99e0 key (0x1cb860)
    U32   m_typeMask;    // +0x04 [V] bit (1 << type) tested by sub_01ccaa0
    U8    pad_08[8];
    float m_phase;       // +0x10 [V] phase passed to sub_09dc5f0 (sub_01cc790)
    U8    pad_14[0x0c];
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
    U8           pad_10[8];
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

// Slot +0x2c0 (NdGameObject::vf_2c0 = 0x7e1a60, GetSkeletonId) with a NULL argument; the
// result is used although game-object.h declares the slot void (same as ai-controller.h).
static inline U32 Unk_MpSkeletonId(NdGameObject* pObj)
{
    typedef U32 (*Fn)(NdGameObject*, void*);
    return ((Fn)(*(void***)pObj)[0x2c0 / 8])(pObj, NULL);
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
    bool sub_01cb820(NdGameObject* pObj, const Unk_MpTableEntry* pEntry, Unk_MpCachedInfo* pOut);   // not reconstructed
    void sub_01cbe50(NdGameObject* pObj);
    void sub_01cbea0(I64 delta, uintptr_t lo, uintptr_t hi);
    bool sub_01cbed0(StringId32 id, Unk_MpCachedInfo* pOut);
    void sub_01cbfd0();
    bool AddTable(NdGameObject* pObj, StringId32 key, StringId32 tableId);
    StringId32 sub_01cc100(StringId32 key);
    bool sub_01cc140(NdGameObject* pObj, StringId32 key);
    bool sub_01cc1d0(NdGameObject* pObj, StringId32 key);
    bool sub_01cc790(Locator* pOut, NdGameObject* pObj, U32 animId, const Unk_MpTableEntry* pEntry,
                     const Locator* pRef);
    U32  sub_01cca10();
    U32  sub_01ccaa0(NdGameObject* pObj, const void* a2, const void* a3, I32 type, U32 maxCount,
                     Unk_MpPerformance* pOut);
    // Not reconstructed; argument roles UNRESOLVED.  [V abi, call sites in sub_01ccaa0]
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
    U8                pad_160[0x10];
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
    // The image keeps the 32-bit value in the static (0x157dfc0); modern clang and 3.8.1 shrink it
    // to a one-byte flag.  UNRESOLVED: what kept the original from doing the same.
    static StringId32 kMpInvalidId = Unk_MpSid(0x63d128db);
    for (U32 i = 0; i < m_cacheCount; i++) {
        const Unk_MpCachedInfo& info = m_pCachedPerformanceInfo[i];
        if (info.m_04 == kMpInvalidId)
            continue;
        if (info.m_04 == id || info.m_00 == id) {
            *pOut = info;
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
                                      const Unk_MpTableEntry* pEntry, const Locator* pRef)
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
