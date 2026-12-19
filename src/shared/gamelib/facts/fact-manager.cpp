// shared/src/gamelib/facts/fact-manager.cpp (TU 767)
// Address range 0x77bba0..0x77f479, 33 functions.
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// facts/fact-manager.cpp' (unique-cpp-path-string).
// Reconstructed by o55-gcut-1.
//
// The fact manager: StringId -> BoxedValue dictionaries ("facts") and rules made of criteria on
// them, used by the dialogue system to pick lines (callers: PlayDialogRecursive 0x15be0, the vox
// remap 0x2f120, the fact natives 0x77b3f0..).  Names with evidence: FactManager::Init,
// FactManager::ShutDown, AddToFactValue, ResolveFact, PrintKeySpecToString, GetDictionary,
// FactDictionary, s_priv, m_initialized, m_numFactions (assert and message text).
//
// Dictionaries:
//   0x27e5a0d9  the global dictionary s_priv.m_globalDict (0x40 static nodes)
//   0xa871d8f1  the dictionary of the running state script (SsInstance +0x58)
//   faction ids one dictionary per faction name (0x24 nodes each, built by Init from the
//               faction table g_1645f10 and memory-map entry 0x35)
//   other ids   the dictionary of the process with that user id (NdGameObject slot +0x208, or
//               the SsInstance of an SsProcess)
// A dictionary id that is neither of these is first looked up as a fact whose (string id) value
// names the dictionary ("indirect" ids, 0x77c8f0).  0x4d95edb1 is accepted as a dictionary id
// without being special-cased anywhere else (UNRESOLVED role).
// Query values (Unk_FactQuery): fact 0xdedbd9a3 is the first value, 0xb01c028e the second (when
// non-zero).  Rule matching (0x77d730) keeps the matching rules with the most criteria and picks
// one at random by weight.
//
// String ids are printed as "" in this build (the id-to-name lookup is compiled out), which is why
// the printers pass "" for every name.

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"        // U8..U64, StringId32, Process, Unk_BoxedValue, g_1769bb0, sub_0a7a3d0
#include "unk/ndlib-util.h"     // BoxedValue accessors, sub_0bedc00
#include "unk/startup.h"        // g_1524a70, sub_0c7d010, PushAllocator, PopAllocator, sub_0c84610
#include "unk/corelib-memory.h" // sub_0c811e0
#include "unk/memory.h"         // sub_0c6f700
#include "unk/msg.h"            // ScopedTempAllocator, sub_0c84640, sub_0c84120
#include "unk/level.h"          // sub_0c81270
#include "unk/game-object.h"    // NdGameObject, NdLocatableObject, sub_07dbfd0, sub_07cd6c0, g_1645f10
#include "unk/state-script.h"   // SsContext, SsInstance, SsProcess, sub_0761c10, sub_07624b0, sub_0761d60, sub_0764630
#include "unk/simd-vec.h"       // UnkV_Dot3, UnkV_SafeSqrt, sub_0c73930, sub_0c73a30
#include "unk/facts.h"
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap

#define FACT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/facts/fact-manager.cpp"

// Special dictionary ids [V].
static const StringId32 kDictScript = 0xa871d8f1u;   // the running state script
static const StringId32 kDictGlobal = 0x27e5a0d9u;   // s_priv.m_globalDict
static const StringId32 kDictOther  = 0x4d95edb1u;   // UNRESOLVED

// The TU's private state (0x650 bytes at 0x1642f50) [N 's_priv'].
struct FactManagerPriv
{
    FactEntry        m_globalNodes[0x40];   // +0x000 [V] storage of m_globalDict
    FactDictionary   m_globalDict;          // +0x600 [V]
    FactDictionary** m_factionDicts;        // +0x618 [V] one per faction index (shared by equal ids)
    StringId32*      m_factionIds;          // +0x620 [V] second name id of each faction (0 = none)
    U32              m_numFactions;         // +0x628 [N 's_priv.m_numFactions']
    U32              field_62c;             // +0x62c [V] cleared by Init
    U32              field_630;             // +0x630 [V] printed as 'copied dict node high water'
    U32              field_634;             // +0x634 [V] cleared by Init
    U32              field_638;             // +0x638 [V] printed as 'single-frame mem high water'
    U32              field_63c;
    I64              field_640;             // +0x640 [V] set to -1 by Init
    U8               m_initialized;         // +0x648 [N 's_priv.m_initialized']
};
static FactManagerPriv s_priv;

// The frame counter at g_1524a70.field_18 + 0x58 (same read as ss-manager.cpp / smoke-bomb-list.cpp).
static inline I32 Unk_FactFrame() { return *(const I32*)((const U8*)g_1524a70.field_18 + 0x58); }

// Bytes left between p and end (0 when p is at or past end): the 'sub; cmovbe' idiom of the printers.
static inline size_t Unk_Rem(const char* p, const char* end) { return end > p ? (size_t)(end - p) : 0; }

// Index of a faction dictionary id in s_priv.m_factionIds, or -1 (the inline copy of 0x77c270;
// 'GetFactionIndexFromDictId' per the message at 0x1117de3 [N, INFERRED to be this helper]).
static inline I32 Unk_FactionIndex(StringId32 dictId)
{
    U32 n = s_priv.m_numFactions;
    if (dictId != 0 && n != 0) {
        for (U64 i = 0; i < n; ++i) {
            if (s_priv.m_factionIds[i] == dictId)
                return (I32)i;
        }
    }
    return -1;
}

// Q14: the same search with the count tested only by the loop (the inline copies in
// sub_077c8f0 and sub_077c990 test the zero-extended count, test rax,rax [V 0x77c92a]).
static inline I32 Unk_FactionIndexL(StringId32 dictId)
{
    U32 n = s_priv.m_numFactions;
    if (dictId != 0) {
        for (U64 i = 0; i < n; ++i) {
            if (s_priv.m_factionIds[i] == dictId)
                return (I32)i;
        }
    }
    return -1;
}

FactDictionary* sub_077c210(void* pMgr, Process* p);
Unk_BoxedValue* sub_077c8b0(const Unk_FactQuery* pQuery, StringId32 factId);
FactDictionary* sub_077c8f0(void* pMgr, StringId32 dictId, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery);
NdLocatableObject* sub_077c990(void* pMgr, StringId32 id, const FactDictionary* pLocal,
                               const Unk_FactQuery* pQuery);
Unk_BoxedValue* sub_077ca50(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery);
Unk_BoxedValue* sub_077ce60(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery);
bool sub_077d060(void* pMgr, Unk_FactRule* pRule, const FactDictionary* pLocal,
                 const Unk_FactQuery* pQuery, Unk_FactMatchResult* pResult);
int  sub_077d950(char* buf, I64 size, const Unk_BoxedValue* v);
int  sub_077de90(const FactEntry* a, const FactEntry* b);
int  sub_077dea0(void* pMgr, char* buf, I64 size, const Unk_FactKey* pKey);
int  sub_077e050(void* pMgr, char* buf, I64 size, const Unk_FactFloatCriterion* c);
int  sub_077e180(void* pMgr, char* buf, I64 size, const Unk_FactIntCriterion* c);
int  sub_077e240(void* pMgr, char* buf, I64 size, const Unk_FactExistsCriterion* c);
typedef int (*Unk_FactEntryCompareFn)(const FactEntry* a, const FactEntry* b);
void sub_077eec0(FactEntry* arr, U32 n, Unk_FactEntryCompareFn cmp, I32* istack, U32 bufferSize);

// @func 0x0077bba0
// FactManager::Init [N assert text, line 0x48]: set up s_priv, then build one dictionary per
// distinct faction id inside the memory-map region 0x35 (context 5), 0x24 nodes each.
void sub_077bba0()
{
    RECON_ASSERTF(!s_priv.m_initialized, "!s_priv.m_initialized", FACT_FILE, "Init", 0x48,
                  "FactManager::Init() called more than once!");
    s_priv.m_initialized = true;
    s_priv.m_globalDict.m_entries = s_priv.m_globalNodes;
    s_priv.m_globalDict.m_capacity = 0x40;
    s_priv.m_globalDict.m_count = 0;
    s_priv.field_62c = 0;
    s_priv.field_630 = 0;
    s_priv.field_634 = 0;
    s_priv.field_638 = 0;
    s_priv.field_640 = -1;
    s_priv.m_factionDicts = NULL;
    s_priv.m_numFactions = 0;

    U64 size = sub_0c7d010(0x35);
    if (!size)
        return;
    Unk_AllocContext ctx = { 5 };
    void* pMemory = sub_0c811e0(size, &ctx);
    RECON_ASSERTF(pMemory, "pMemory", FACT_FILE, "Init", 0x5b,
                  "FactManager::Init(): Something is wrong with the memory map.");
    AllocatorHeap heap;
    heap.sub_0c7ec20(pMemory, size);
    PushAllocator((Unk_Allocator*)&heap, "", 0, "");

    U64 numFactions = g_1645f10.m_count;
    if (numFactions && size > numFactions * 4) {
        s_priv.m_factionIds = new StringId32[numFactions];
        U32 numUnique = 0;
        for (U64 i = 0; (U32)i != (U32)numFactions; ++i) {
            StringId32 id = g_1645f10.sub_07ce760((U8)i);
            if (id == 0) {
                s_priv.m_factionIds[i] = 0;
                continue;
            }
            bool seen = false;
            for (I64 j = 0; j < (I64)i; ++j) {
                if (s_priv.m_factionIds[j] == id) {
                    seen = true;
                    break;
                }
            }
            if (!seen)
                ++numUnique;
            s_priv.m_factionIds[i] = id;
        }
        if (numUnique) {
            U32 numNodes = numUnique * 0x24;
            U64 need = (U64)numNodes * sizeof(FactEntry) + numFactions * 12 +
                       (((U64)numUnique * sizeof(FactDictionary) + 15) & 0x3ffffffff0ull);
            if (size < need) {
                sub_0bedc00("FactManager: unable to init faction fact dictionaries -- please adjust memory map!\n");
            } else {
                s_priv.m_numFactions = (U32)numFactions;
                s_priv.m_factionDicts = new FactDictionary*[numFactions];
                FactEntry* nodes = new FactEntry[numNodes];
                I32 numUsed = 0;
                for (U64 i = 0; (U32)i != (U32)numFactions; ++i) {
                    StringId32 id = g_1645f10.sub_07ce760((U8)i);
                    if (id == 0) {
                        s_priv.m_factionDicts[i] = NULL;
                        continue;
                    }
                    FactDictionary* pDict = NULL;
                    for (I64 j = 0; j < (I64)i; ++j) {
                        if (s_priv.m_factionIds[j] == id) {
                            pDict = s_priv.m_factionDicts[j];
                            break;
                        }
                    }
                    if (!pDict) {
                        FactEntry* pNodes = nodes + numUsed * 0x24;
                        pDict = new FactDictionary;
                        ++numUsed;
                        pDict->m_entries = pNodes;
                        pDict->m_capacity = 0x24;
                        pDict->m_count = 0;
                    }
                    s_priv.m_factionDicts[i] = pDict;
                }
            }
        }
    }
    PopAllocator();
}

// @func 0x0077bf70
// FactManager::ShutDown [N assert text, line 0xc4]: only clears the initialised flag.
void sub_077bf70()
{
    RECON_ASSERTF(s_priv.m_initialized, "s_priv.m_initialized", FACT_FILE, "ShutDown", 0xc4,
                  "FactManager::ShutDown() called on an uninitialized FactManager!");
    s_priv.m_initialized = false;
}

// @func 0x0077bff0
// Prints the two high-water marks when pMgr->field_02 is set (message channel 2).  The text says
// 'DialogManager' (as in the image).
void sub_077bff0(FactManager* pMgr)
{
    if (!pMgr->field_02)
        return;
    sub_0c84610(2);
    sub_0c84640("DialogManager: copied dict node high water = %u\n", s_priv.field_630);
    sub_0c84610(2);
    sub_0c84640("               single-frame mem high water = %u B\n", s_priv.field_638);
}

// @func 0x0077c040
// FactManager constructor (also inlined into the static initialiser).
void sub_077c040(FactManager* pMgr)
{
    pMgr->field_00 = 0;
    pMgr->field_01 = 0;
    pMgr->field_02 = 0;
}

// @func 0x0077c050
// Allocates an empty dictionary with room for `capacity` facts (at least one).
FactDictionary* sub_077c050(void* pMgr, U32 capacity)
{
    U64 cap = capacity ? capacity : 1;
    FactEntry* entries = new FactEntry[cap];
    FactDictionary* pDict = new FactDictionary;
    pDict->m_entries = entries;
    pDict->m_capacity = cap;
    pDict->m_count = 0;
    return pDict;
}

// @func 0x0077c0f0
// Allocates a copy of pOther (may be NULL) with `extra` more nodes; inlined map-array.h Copy
// ('m_capacity >= other.m_count', line 0xaa).
FactDictionary* sub_077c0f0(void* pMgr, const FactDictionary* pOther, U32 extra)
{
    U32 capacity = extra;
    if (pOther)
        capacity += (U32)pOther->m_count;
    U64 cap = capacity ? capacity : 1;
    FactEntry* entries = new FactEntry[cap];
    FactDictionary* pDict = new FactDictionary;
    pDict->m_entries = entries;
    pDict->m_capacity = cap;
    pDict->m_count = 0;
    if (pDict != pOther && pOther) {
        RECON_ASSERT(pDict->m_capacity >= pOther->m_count, "m_capacity >= other.m_count",
                     ".\\corelib/containers/map-array.h", "Copy", 0xaa);
        U64 n = pOther->m_count < pDict->m_capacity ? pOther->m_count : pDict->m_capacity;
        pDict->m_count = n;
        memcpy(pDict->m_entries, pOther->m_entries, n * sizeof(FactEntry));
    }
    return pDict;
}

// @func 0x0077c210
// Dictionary of a process: NdGameObject slot +0x208, else the SsInstance of an SsProcess
// (its slot 0), else NULL.
FactDictionary* sub_077c210(void* pMgr, Process* p)
{
    NdGameObject* pObj = sub_07dbfd0(p);
    Process* pSs = sub_0764630(p);
    if (pObj)
        return (FactDictionary*)pObj->vf_208();
    if (pSs) {
        SsInstance* pInst = &((SsProcess*)pSs)->m_inst;   // virtual call in the image [V 0x77c25c]
        return (FactDictionary*)pInst->vf_00();
    }
    return NULL;
}

// @func 0x0077c270
// Out-of-line copy of Unk_FactionIndex (pMgr unused).
I32 sub_077c270(void* pMgr, StringId32 dictId)
{
    return Unk_FactionIndex(dictId);
}

// @func 0x0077c2b0
// True for the special dictionary ids and for faction ids.
bool sub_077c2b0(void* pMgr, StringId32 dictId)
{
    if (dictId == kDictScript || dictId == kDictGlobal || dictId == kDictOther)
        return true;
    return Unk_FactionIndex(dictId) != -1;
}

// @func 0x0077c310
// GetDictionary [N __FUNCTION__]: dictionary of an id (see the file header); NULL before Init.
FactDictionary* GetDictionary(void* pMgr, StringId32 dictId)
{
    if (!s_priv.m_initialized)
        return NULL;
    if (dictId == kDictGlobal)
        return &s_priv.m_globalDict;
    if (dictId == kDictScript) {
        SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
        if (!pInst)
            return NULL;
        return (FactDictionary*)pInst->m_pWatches;
    }
    I32 iFaction = Unk_FactionIndex(dictId);
    if (iFaction >= 0) {
        RECON_ASSERT((U32)iFaction < s_priv.m_numFactions, "iFaction < s_priv.m_numFactions", FACT_FILE,
                     "GetDictionary", 0x15b);
        FactDictionary* pFacts = s_priv.m_factionDicts[iFaction];
        if (pFacts)
            return pFacts;
        RECON_ASSERTF(pFacts, "pFacts", FACT_FILE, "GetDictionary", 0x15e,
                      "FactManager: If GetFactionIndexFromDictId() returns a valid dict id, then we must have a FactDictionary for it!");
        return NULL;
    }
    Process* p = sub_0a7a3d0(&g_1769bb0, dictId);
    if (!p)
        return NULL;
    return sub_077c210(pMgr, p);
}

// @func 0x0077c4c0
// Value of a fact in one dictionary (NULL when absent or empty).
Unk_BoxedValue* sub_077c4c0(void* pMgr, StringId32 factId, const FactDictionary* pDict)
{
    return pDict->Find(factId);
}

// @func 0x0077c530
// AddToFactValue [N assert text, line 0x199]: adds delta to a numeric fact of pDict (I32: plus
// (I32)delta; U32: clamped at 0; F32) and stores it back with map-array Set.  An absent fact is
// ignored, an empty value (type 0) too; other types assert.
void sub_077c530(void* pMgr, StringId32 factId, FactDictionary* pDict, float delta)
{
    FactEntry* e = pDict->FindEntry(factId);
    if (!e)
        return;
    Unk_BoxedValue* v = &e->m_value;
    switch (v->m_type) {
    case 0:
        break;
    case 2: {
        I32 value = sub_0becf70(Unk_AsBoxed(v), 0);
        Unk_BoxedValue tmp;
        tmp.m_type = 2;
        *(I32*)&tmp.m_value = (I32)delta + value;
        FactEntry entry(factId, tmp);
        sub_0007480(pDict, &entry);
        break;
    }
    case 3: {
        U32 value = sub_0becfa0(Unk_AsBoxed(v), 0);
        Unk_BoxedValue tmp;
        tmp.m_type = 3;
        I64 sum = (I64)delta + (I64)value;
        *(U32*)&tmp.m_value = (U32)(sum > 0 ? sum : 0);
        FactEntry entry(factId, tmp);
        sub_0007480(pDict, &entry);
        break;
    }
    case 6: {
        float value = sub_0bed080(Unk_AsBoxed(v), 0.0f) + delta;
        Unk_BoxedValue tmp;
        tmp.m_type = 6;
        *(float*)&tmp.m_value = value;
        FactEntry entry(factId, tmp);
        sub_0007480(pDict, &entry);
        break;
    }
    default:
        RECON_ASSERTF(false, "false", FACT_FILE, "AddToFactValue", 0x199,
                      "FactManager::AddToFactValue() called on a non-numeric type");
        break;
    }
}

// @func 0x0077c6c0
// Looks a fact up along the chain: query values, pLocal, the running state script's dictionary
// (when a state-script context is active), then the global dictionary.
Unk_BoxedValue* sub_077c6c0(void* pMgr, StringId32 factId, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery)
{
    Unk_BoxedValue* v = NULL;
    if (pQuery)
        v = sub_077c8b0(pQuery, factId);
    if (pLocal && !v)
        v = pLocal->Find(factId);
    if (v)
        return v;
    if (sub_0761d60()) {
        SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
        if (pInst) {
            const FactDictionary* pScript = (const FactDictionary*)pInst->m_pWatches;
            if (pScript) {
                v = pScript->Find(factId);
                if (v)
                    return v;
            }
        }
    }
    return s_priv.m_globalDict.Find(factId);
}

// @func 0x0077c8b0
// Query values: fact 0xdedbd9a3 is the first value, 0xb01c028e the second when its value is
// non-zero.
Unk_BoxedValue* sub_077c8b0(const Unk_FactQuery* pQuery, StringId32 factId)
{
    Unk_BoxedValue* v = NULL;
    switch (factId) {
    case 0xdedbd9a3u:
        v = (Unk_BoxedValue*)&pQuery->m_args[0];
        break;
    case 0xb01c028eu: {
        Unk_BoxedValue* p = (Unk_BoxedValue*)&pQuery->m_args[1];
        if (sub_0bed100(Unk_AsBoxed(p), 0))
            v = p;
        break;
    }
    }
    return v;
}

// @func 0x0077c8f0
// Dictionary of an id, following one indirection: an id that is not special and not a faction is
// looked up as a fact, and when its value is a string id (type 2 or 3) naming an existing
// dictionary, that dictionary is used.  0 gives NULL.
FactDictionary* sub_077c8f0(void* pMgr, StringId32 dictId, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery)
{
    switch (dictId) {
    case 0:
        return NULL;
    case kDictScript:
    case kDictGlobal:
    case kDictOther:
        break;
    default:
        if (Unk_FactionIndexL(dictId) == -1) {
            Unk_BoxedValue* v = sub_077c6c0(pMgr, dictId, pLocal, pQuery);
            if (v && (v->m_type | 1) == 3) {
                StringId32 other = *(const U32*)&v->m_value;
                if (GetDictionary(pMgr, other))
                    dictId = other;
            }
        }
        break;
    }
    return GetDictionary(pMgr, dictId);
}

// @func 0x0077c990
// Locatable object of an id, with the same indirection as 0x77c8f0 (the fact's string id is a
// process user id); falls back to the id itself.  0 gives NULL.
NdLocatableObject* sub_077c990(void* pMgr, StringId32 id, const FactDictionary* pLocal,
                               const Unk_FactQuery* pQuery)
{
    switch (id) {
    case 0:
        return NULL;
    case kDictScript:
    case kDictGlobal:
    case kDictOther:
        break;
    default:
        if (Unk_FactionIndexL(id) == -1) {
            Unk_BoxedValue* v = sub_077c6c0(pMgr, id, pLocal, pQuery);
            if (v && (v->m_type | 1) == 3) {
                NdLocatableObject* pObj =
                    sub_07cd6c0(sub_0a7a3d0(&g_1769bb0, *(const U32*)&v->m_value));
                if (pObj)
                    return pObj;
            }
        }
        break;
    }
    return sub_07cd6c0(sub_0a7a3d0(&g_1769bb0, id));
}

// @func 0x0077ca50
// Key op 2 ('region'): the dictionary of m_dictId gives the dictionary to compare with (its fact
// m_factId, else m_factId itself).  Four facts (region levels, INFERRED) are compared from the
// deepest up; at the first difference the other dictionary's value one level above is returned.
// &s_none (string id 0) when all agree or that value is missing.
Unk_BoxedValue* sub_077ca50(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery)
{
    static Unk_BoxedValue s_none = { 0, 0, 3 };   // guarded static: value 0, type 3 [V 0x77ca8c]
    FactDictionary* pDictA = sub_077c8f0(pMgr, pKey->m_dictId, pLocal, pQuery);
    if (!pDictA)
        return NULL;
    StringId32 otherId = pKey->m_factId;
    Unk_BoxedValue* v = pDictA->Find(otherId);
    if (v) {
        otherId = (StringId32)sub_0bed100(Unk_AsBoxed(v), 0);
        if (!otherId)
            otherId = pKey->m_factId;
    }
    FactDictionary* pDictB = sub_077c8f0(pMgr, otherId, pLocal, pQuery);
    if (!pDictB)
        return NULL;
    // INFERRED: the image copies these four ids from read-only data under a guard (0x16435d0),
    // i.e. a function-local static initialised from string ids; written as constants here.
    static const StringId32 s_levelIds[4] = { 0xcc2cd4bcu, 0xb03dbac2u, 0x0d255d11u, 0x09e440a6u };
    Unk_BoxedValue* valuesB[4];
    I32 idsA[4];
    I32 idsB[4];
    for (U64 i = 0; i < 4; ++i) {
        Unk_BoxedValue* a = pDictA->Find(s_levelIds[i]);
        Unk_BoxedValue* b = pDictB->Find(s_levelIds[i]);
        valuesB[i] = b;
        idsA[i] = a ? sub_0bed100(Unk_AsBoxed(a), 0) : 0;
        idsB[i] = b ? sub_0bed100(Unk_AsBoxed(b), 0) : 0;
    }
    for (int i = 3; i > 0; --i) {
        if (idsA[i] != idsB[i])
            return valuesB[i - 1] ? valuesB[i - 1] : &s_none;
    }
    return &s_none;
}

// @func 0x0077ce60
// Key op 3 ('distance'): distance between the objects named by m_dictId and by the first
// object's fact m_factId (else m_factId itself), as a single-frame F32 BoxedValue (context 0xb).
Unk_BoxedValue* sub_077ce60(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery)
{
    NdLocatableObject* pA = sub_077c990(pMgr, pKey->m_dictId, pLocal, pQuery);
    if (!pA)
        return NULL;
    StringId32 otherId = pKey->m_factId;
    NdGameObject* pObj = sub_07dbfd0(pA);
    if (pObj) {
        FactDictionary* pDict = sub_077c210(pMgr, pObj);
        if (pDict) {
            Unk_BoxedValue* v = pDict->Find(pKey->m_factId);
            if (v) {
                otherId = (StringId32)sub_0bed100(Unk_AsBoxed(v), 0);
                if (!otherId)
                    otherId = pKey->m_factId;
            }
        }
    }
    NdLocatableObject* pB = sub_077c990(pMgr, otherId, pLocal, pQuery);
    if (!pB)
        return NULL;
    __m128 posA = pA->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 posB = pB->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 d = _mm_sub_ps(posB, posA);
    __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    Unk_AllocContext ctx = { 0xb };
    Unk_BoxedValue* pResult = (Unk_BoxedValue*)sub_0c81270(0x10, &ctx, 4);
    pResult->m_type = 6;
    *(float*)&pResult->m_value = _mm_cvtss_f32(dist);
    return pResult;
}

// @func 0x0077d060
// Evaluates one rule: float criteria (range test), int criteria (equality), existence criteria,
// each against its negate flag.  The first failure is written to pResult (optional) and false
// returned.  The inclusive-bound flags are folded into the bounds once (m_prepared).
bool sub_077d060(void* pMgr, Unk_FactRule* pRule, const FactDictionary* pLocal,
                 const Unk_FactQuery* pQuery, Unk_FactMatchResult* pResult)
{
    if (!pRule->m_prepared) {
        for (Unk_FactFloatCriterion* c = pRule->m_floatCrit, *e = c + pRule->m_numFloat; c != e; ++c) {
            if (c->m_flags & 1)
                c->m_min = sub_0c73a30(c->m_min);
            if (c->m_flags & 2)
                c->m_max = sub_0c73930(c->m_max);
            c->m_flags = 0;
        }
        pRule->m_prepared = true;
    }
    for (Unk_FactFloatCriterion* c = pRule->m_floatCrit, *e = c + pRule->m_numFloat; c != e; ++c) {
        Unk_BoxedValue* v = sub_077d3a0(pMgr, &c->m_key, pLocal, pQuery, true);
        if (!v) {
            if (pResult) {
                pResult->m_failKind = 2;
                pResult->m_critType = 0;
                pResult->m_index = (I32)(c - pRule->m_floatCrit);
            }
            return false;
        }
        float f = sub_0bed080(Unk_AsBoxed(v), 0.0f);
        I32 inRange = (c->m_min < f && f < c->m_max);
        if (inRange == c->m_negate) {
            if (pResult) {
                pResult->m_failKind = 1;
                pResult->m_critType = 0;
                pResult->m_index = (I32)(c - pRule->m_floatCrit);
                pResult->m_value = *v;
            }
            return false;
        }
    }
    for (Unk_FactIntCriterion* c = pRule->m_intCrit, *e = c + pRule->m_numInt; c != e; ++c) {
        Unk_BoxedValue* v = sub_077d3a0(pMgr, &c->m_key, pLocal, pQuery, true);
        if (!v) {
            if (pResult) {
                pResult->m_failKind = 2;
                pResult->m_critType = 1;
                pResult->m_index = (I32)(c - pRule->m_intCrit);
            }
            return false;
        }
        if (v->m_type - 1 > 4) {   // only types 1..5 (bool, I32, U32, I64, U64)
            if (pResult) {
                pResult->m_failKind = 3;
                pResult->m_critType = 1;
                pResult->m_index = (I32)(c - pRule->m_intCrit);
            }
            return false;
        }
        I32 equal = (c->m_value == sub_0becf70(Unk_AsBoxed(v), 0));
        if (equal == c->m_negate) {
            if (pResult) {
                pResult->m_failKind = 1;
                pResult->m_critType = 1;
                pResult->m_index = (I32)(c - pRule->m_intCrit);
                pResult->m_value = *v;
            }
            return false;
        }
    }
    for (Unk_FactExistsCriterion* c = pRule->m_existsCrit, *e = c + pRule->m_numExists; c != e; ++c) {
        I32 exists = (sub_077d3a0(pMgr, &c->m_key, pLocal, pQuery, false) != NULL);
        if (exists == c->m_negate) {
            if (pResult) {
                pResult->m_failKind = 2;
                pResult->m_critType = 2;
                pResult->m_index = (I32)(c - pRule->m_existsCrit);
            }
            return false;
        }
    }
    if (pResult) {
        pResult->m_failKind = 0;
        pResult->m_critType = 3;
        pResult->m_index = -1;
    }
    return true;
}

// @func 0x0077d3a0
// ResolveFact [N assert function name]: the value of a criterion key.  Ops 2 and 3 are handled
// by 0x77ca50 / 0x77ce60.  Op 1 ('seconds-since') turns the stored frame into seconds since then
// (frames / 300, single-frame BoxedValue; 0xc0000000 when the fact is missing).  With bDefault a
// missing fact reads as I32 0.
Unk_BoxedValue* sub_077d3a0(void* pMgr, const Unk_FactKey* pKey, const FactDictionary* pLocal,
                            const Unk_FactQuery* pQuery, bool bDefault)
{
    if (pKey->m_op == 3)
        return sub_077ce60(pMgr, pKey, pLocal, pQuery);
    if (pKey->m_op == 2)
        return sub_077ca50(pMgr, pKey, pLocal, pQuery);

    Unk_BoxedValue* v;
    if (pKey->m_dictId == 0) {
        v = sub_077c6c0(pMgr, pKey->m_factId, pLocal, pQuery);
    } else {
        FactDictionary* pDict = sub_077c8f0(pMgr, pKey->m_dictId, pLocal, pQuery);
        v = pDict ? pDict->Find(pKey->m_factId) : NULL;
    }

    if (pKey->m_op != 0 && (v || bDefault)) {
        switch (pKey->m_op) {
        case 1: {
            I32 now = Unk_FactFrame();
            I32 then = (I32)0xc0000000;
            if (v)
                then = sub_0becf70(Unk_AsBoxed(v), 0);
            Unk_AllocContext ctx = { 0xb };
            Unk_BoxedValue* pResult = (Unk_BoxedValue*)sub_0c81270(0x10, &ctx, 0x10);
            pResult->m_type = 6;
            *(float*)&pResult->m_value = (float)(now - then) / 300.0f;
            if (pResult)
                return pResult;
            RECON_ASSERTF(false, "false", FACT_FILE, "ResolveFact", 0x22c,
                          "FactManager::ResolveFact(): Out of single-frame memory!");
            return v;
        }
        case 2:
        case 3:
            RECON_ASSERTF(false, "false", FACT_FILE, "ResolveFact", 0x236,
                          "Programmer error -- region key-op should have been handled above.");
            return v;
        default:
            RECON_ASSERTF(false, "false", FACT_FILE, "ResolveFact", 0x239,
                          "Unrecognized key-op in criteria.");
            return v;
        }
    }
    if (v)
        return v;
    if (!bDefault)
        return NULL;
    static Unk_BoxedValue s_zero = { 0, 0, 2 };   // guarded static: I32 0 [V 0x77d552]
    return &s_zero;
}

// @func 0x0077d730
// Picks one of `count` rules (NULL entries skipped): the matching rules with the largest number
// of criteria; among several, with bRandom, a weighted random pick (m_weight), else the first.
// Returns the rule index or -1.  pContext is the local FactDictionary, p6 an optional
// Unk_FactMatchResult per rule.
I32 sub_077d730(void* pFactMgr, U32 count, void** pList, void* pContext, Unk_FactQuery* pQuery,
                void* p6, bool a7)
{
    Unk_FactRule** ppRules = (Unk_FactRule**)pList;
    const FactDictionary* pLocal = (const FactDictionary*)pContext;
    Unk_FactMatchResult* pResults = (Unk_FactMatchResult*)p6;
    ScopedTempAllocator alloc("", 0, "");
    I32* matches = new I32[count];
    I32 best = -1;
    if (count) {
        I32 numMatches = 0;
        for (U32 i = 0; i != count; ++i) {
            if (ppRules[i] &&
                sub_077d060(pFactMgr, ppRules[i], pLocal, pQuery, pResults ? &pResults[i] : NULL))
                matches[numMatches++] = (I32)i;
        }
        if (numMatches) {
            if (numMatches != 1) {
                I32 maxSpec = (I32)0x80000000;
                for (I32 i = 0; i < numMatches; ++i) {
                    const Unk_FactRule* r = ppRules[matches[i]];
                    I32 spec = r->m_numFloat + r->m_numInt + r->m_numExists + r->field_2c;
                    if (spec < maxSpec)
                        spec = maxSpec;
                    maxSpec = spec;
                }
                I32 numBest = 0;
                float total = 0.0f;
                for (I32 i = 0; i < numMatches; ++i) {
                    I32 idx = matches[i];
                    const Unk_FactRule* r = ppRules[idx];
                    I32 spec = r->m_numFloat + r->m_numInt + r->m_numExists + r->field_2c;
                    if (spec == maxSpec) {
                        matches[numBest++] = idx;
                        total += r->m_weight;
                    }
                }
                if (numBest >= 2 && a7) {
                    float pick = total * sub_0c6f700();
                    float sum = 0.0f;
                    for (I32 i = 0; i < numBest; ++i) {
                        I32 idx = matches[i];
                        sum += ppRules[idx]->m_weight;
                        if (sum >= pick)
                            return idx;   // INFERRED: `alloc` is released by its destructor
                    }
                }
            }
            best = matches[0];
        }
    }
    return best;
}

// @func 0x0077d950
// BoxedValue as text: string ids (types 2, 3) as "'" + name ("" in this build), bool as #t / #f,
// everything else as %g of its F32 value.  Returns the length.
int sub_077d950(char* buf, I64 size, const Unk_BoxedValue* v)
{
    int n;
    if (v->m_type - 2 < 2)
        n = snprintf(buf, (size_t)(size > 0 ? size : 0), "'%s", "");
    else if (v->m_type == 1)
        n = snprintf(buf, (size_t)(size > 0 ? size : 0), "%s", *(const U8*)&v->m_value ? "#t" : "#f");
    else
        n = snprintf(buf, (size_t)(size > 0 ? size : 0), "%g",
                     (double)sub_0bed080(Unk_AsBoxed(v), 3.40282347e+38f));
    char* p = buf + n;
    return (int)(p - buf);
}

// @func 0x0077da00
// Dumps a dictionary into buf: optional title line ("<prefix>--- <title> ----..."), one
// "<prefix>'<name> = <value>" line per fact (at most 128 copied; sorted with a comparator that
// always returns 0), an optional 'last-played-time' line (pLastPlayed holds a frame number) and a
// closing line of 52 dashes.  Returns the length.  ORIGINAL BUG kept: more than 128 facts are
// still counted and sorted/printed past the 128-entry local array.
int sub_077da00(void* pMgr, char* buf, I64 size, const FactDictionary* pDict,
                const Unk_BoxedValue* pLastPlayed, const char* prefix, const char* title)
{
    static char s_dashes[0x65];   // 0x16435e0
    const char* pfx = prefix ? prefix : "";
    buf[0] = 0;
    char* p = buf;
    if (!pDict)
        return 0;
    char* end = buf + size;
    FactEntry entries[128];
    U64 n = 0;
    for (U64 i = 0; i < pDict->m_count; ++i) {
        if (n <= 0x7f) {
            entries[n] = pDict->m_entries[i];
        }
        ++n;
    }
    if ((U32)n >= 2) {
        ScopedTempAllocator alloc("", 0, "");
        U32 bytes = (U32)n * 0x18;
        I32* istack = (I32*)new U8[bytes];
        sub_077eec0(entries, (U32)n, sub_077de90, istack, bytes);
    }
    if (title) {
        size_t len = strlen(title);
        U32 numDashes = (U32)(0x2f - len);
        if (numDashes >= 100)
            numDashes = 100;
        memset(s_dashes, '-', numDashes);
        s_dashes[numDashes] = 0;
        int k = snprintf(buf, size < 0 ? 0 : (size_t)size, "%s--- %s %s\n", pfx, title, s_dashes);
        p = buf + k;
    }
    char fmt[64];
    sprintf(fmt, "%%s'%%-%us = ", 0u);   // name column width 0 (names are "" in this build)
    for (I32 i = 0; i < (I32)n; ++i) {
        int k = snprintf(p, Unk_Rem(p, end), fmt, pfx, "");
        char* q = p + k;
        q += sub_077d950(q, (I64)Unk_Rem(q, end), &entries[i].m_value);
        k = snprintf(q, Unk_Rem(q, end), "\n");
        p = q + k;
    }
    if (pLastPlayed) {
        I32 now = Unk_FactFrame();
        float secs = (float)(now - sub_0becf70(Unk_AsBoxed(pLastPlayed), 0)) / 300.0f;
        int k = snprintf(p, Unk_Rem(p, end), fmt, pfx, "last-played-time");
        char* q = p + k;
        k = snprintf(q, Unk_Rem(q, end), "%g sec ago\n", (double)secs);
        p = q + k;
    }
    if (title) {
        size_t rem = Unk_Rem(p, end);
        memset(s_dashes, '-', 52);
        s_dashes[52] = 0;
        p += snprintf(p, rem, "%s%s", pfx, s_dashes);
    }
    return (int)(p - buf);
}

// @func 0x0077de90
// Comparator handed to the QuickSort of 0x77da00: always equal (the name comparison is compiled
// out, INFERRED).
int sub_077de90(const FactEntry* a, const FactEntry* b)
{
    return 0;
}

// @func 0x0077dea0
// PrintKeySpecToString [N assert function name, line 0x485]: "'<fact>" or "('<dict> '<fact>)",
// wrapped in "(<op> ...)" for ops 1..3.
int sub_077dea0(void* pMgr, char* buf, I64 size, const Unk_FactKey* pKey)
{
    static const char* const s_opNames[3] = { "seconds-since", "region", "distance" };   // 0x14db980
    if (pKey->m_op == 0) {
        if (pKey->m_dictId)
            return snprintf(buf, size, "('%s '%s)", "", "");
        return snprintf(buf, size, "'%s", "");
    }
    buf[0] = 0;
    char* end = buf + size;
    const char* opName;
    switch (pKey->m_op) {   // Q14: default label first gives the original range test (cmp 3; jae)
    default:
        RECON_ASSERTF(false, "false", FACT_FILE, "PrintKeySpecToString", 0x485,
                      "unrecognized key op %d", pKey->m_op);
        opName = "?";
        break;
    case 1:
    case 2:
    case 3:
        opName = s_opNames[pKey->m_op - 1];
        break;
    }
    I64 n = snprintf(buf, (size_t)(size > 0 ? size : 0), "(%s ", opName);
    char* p = buf + n;
    size_t rem = n < size ? (size_t)(end - p) : 0;
    int k;
    if (pKey->m_dictId)
        k = snprintf(p, rem, "('%s '%s)", "", "");
    else
        k = snprintf(p, rem, "'%s", "");
    p += k;
    k = snprintf(p, Unk_Rem(p, end), ")");
    return (int)(p + k - buf);
}

// @func 0x0077e050
// A float criterion as text: "(<min> <op> <key> <op> <max>)", a bound left out when it is beyond
// +-0.9 * FLT_MAX.
int sub_077e050(void* pMgr, char* buf, I64 size, const Unk_FactFloatCriterion* c)
{
    static const char* const s_minOps[4] = { "<", "<=", "<", "<=" };   // 0x14db9a0 (bit 0)
    static const char* const s_maxOps[4] = { "<", "<", "<=", "<=" };   // 0x14db9c0 (bit 1)
    buf[0] = 0;
    const char* minOp;
    const char* maxOp;
    I64 flags = (I32)c->m_flags;
    if ((U64)flags <= 3) {
        minOp = s_minOps[flags];
        maxOp = s_maxOps[flags];
    } else {
        minOp = "?";
        maxOp = "?";
    }
    char* end = buf + size;
    I64 n;
    if (c->m_min > -0x1.ccccccp+127f)   // -0.9 * FLT_MAX (0xff666665)
        n = snprintf(buf, (size_t)(size > 0 ? size : 0), "(%g %s ", (double)c->m_min, minOp);
    else
        n = snprintf(buf, (size_t)(size > 0 ? size : 0), "(");
    char* p = buf + n;
    p += sub_077dea0(pMgr, p, n < size ? end - p : 0, &c->m_key);
    size_t rem = Unk_Rem(p, end);
    int k;
    if (0x1.ccccccp+127f > c->m_max)   // 0.9 * FLT_MAX (0x7f666665)
        k = snprintf(p, rem, " %s %g)", maxOp, (double)c->m_max);
    else
        k = snprintf(p, rem, ")");
    return (int)(p + k - buf);
}

// @func 0x0077e180
// An int criterion as text: "(<key> is|is-not '<value name>)".
int sub_077e180(void* pMgr, char* buf, I64 size, const Unk_FactIntCriterion* c)
{
    buf[0] = 0;
    char* end = buf + size;
    const char* op = c->m_negate ? "is-not" : "is";
    I64 n = snprintf(buf, (size_t)(size > 0 ? size : 0), "(");
    char* p = buf + n;
    p += sub_077dea0(pMgr, p, n < size ? end - p : 0, &c->m_key);
    int k = snprintf(p, Unk_Rem(p, end), " %s '%s)", op, "");
    return (int)(p + k - buf);
}

// @func 0x0077e240
// An existence criterion as text: "(<key> exists|does-not-exist)".
int sub_077e240(void* pMgr, char* buf, I64 size, const Unk_FactExistsCriterion* c)
{
    buf[0] = 0;
    char* end = buf + size;
    const char* op = c->m_negate ? "does-not-exist" : "exists";
    I64 n = snprintf(buf, (size_t)(size > 0 ? size : 0), "(");
    char* p = buf + n;
    p += sub_077dea0(pMgr, p, n < size ? end - p : 0, &c->m_key);
    int k = snprintf(p, Unk_Rem(p, end), " %s)", op);
    return (int)(p + k - buf);
}

// Text of a failed criterion's reason (inlined twice into 0x77e300).
static inline char* Unk_PrintFailure(char* p, char* end, const Unk_FactMatchResult* pResult)
{
    switch (pResult->m_failKind) {
    case 1: {
        char* q = p + snprintf(p, Unk_Rem(p, end), "*FAILED(value=");
        q += sub_077d950(q, (I64)Unk_Rem(q, end), &pResult->m_value);
        p = q + snprintf(q, Unk_Rem(q, end), ")*");
        break;
    }
    case 3:
        p += snprintf(p, Unk_Rem(p, end), "*FAILED(wrong_data_type)*");
        break;
    case 2:
        p += snprintf(p, Unk_Rem(p, end), "*FAILED(fact_not_found)*");
        break;
    }
    return p;
}

// @func 0x0077e300
// A rule as text: "[ <crit> <crit> ... ]" with existence, int and float criteria in that order.
// With options: the failing criterion (pResult) gets its reason appended and can be coloured;
// field_0c prints only that criterion; field_0d puts each criterion on its own line indented by
// m_indent + 2 (at most 16) spaces.  Returns the length.
int sub_077e300(void* pMgr, char* buf, I64 size, const Unk_FactRule* pRule,
                const Unk_FactPrintOptions* pOpts)
{
    buf[0] = 0;
    const Unk_FactMatchResult* pResult;
    bool showAll;
    U32 indent;
    bool newlines;
    bool color;
    if (pOpts) {
        pResult = pOpts->m_pResult;
        showAll = !pResult || !pOpts->field_0c;
        indent = pOpts->m_indent + 2;
        newlines = pOpts->field_0d;
        color = pOpts->field_0e;
    } else {
        showAll = true;
        indent = 2;
        newlines = false;
        pResult = NULL;
        color = false;
    }
    char* end = buf + size;
    const char* colorOn = sub_0c84120(1, 0);
    const char* colorOff = sub_0c84120(0, 0);
    char indentBuf[17];
    memcpy(indentBuf, "                ", 16);
    indentBuf[16] = 0;
    indentBuf[indent <= 16 ? indent : 16] = 0;
    char* p = buf + snprintf(buf, (size_t)(size > 0 ? size : 0), "[");
    I32 numPrinted = 0;

    for (I32 i = 0; i < pRule->m_numExists; ++i) {
        bool failed = pResult && pResult->m_critType == 2 && (U32)i == (U32)pResult->m_index;
        if (!(showAll || failed))
            continue;
        bool plain = !failed || !color;
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOn);
        if (newlines && numPrinted)
            p += snprintf(p, Unk_Rem(p, end), "\n%s", indentBuf);
        else
            p += snprintf(p, Unk_Rem(p, end), " ");
        p += sub_077e240(pMgr, p, (I64)Unk_Rem(p, end), &pRule->m_existsCrit[i]);
        if (failed)
            p += snprintf(p, Unk_Rem(p, end), "*FAILED*");
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOff);
        ++numPrinted;
    }
    for (I32 i = 0; i < pRule->m_numInt; ++i) {
        bool failed = pResult && pResult->m_critType == 1 && (U32)i == (U32)pResult->m_index;
        if (!(showAll || failed))
            continue;
        bool plain = !failed || !color;
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOn);
        if (newlines && numPrinted)
            p += snprintf(p, Unk_Rem(p, end), "\n%s", indentBuf);
        else
            p += snprintf(p, Unk_Rem(p, end), " ");
        p += sub_077e180(pMgr, p, (I64)Unk_Rem(p, end), &pRule->m_intCrit[i]);
        if (failed)
            p = Unk_PrintFailure(p, end, pResult);
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOff);
        ++numPrinted;
    }
    for (I32 i = 0; i < pRule->m_numFloat; ++i) {
        bool failed = pResult && pResult->m_critType == 0 && (U32)i == (U32)pResult->m_index;
        if (!(showAll || failed))
            continue;
        bool plain = !failed || !color;
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOn);
        if (newlines && numPrinted)
            p += snprintf(p, Unk_Rem(p, end), "\n%s", indentBuf);
        else
            p += snprintf(p, Unk_Rem(p, end), " ");
        p += sub_077e050(pMgr, p, (I64)Unk_Rem(p, end), &pRule->m_floatCrit[i]);
        if (failed)
            p = Unk_PrintFailure(p, end, pResult);
        if (!plain)
            p += snprintf(p, Unk_Rem(p, end), colorOff);
        ++numPrinted;
    }
    int k = snprintf(p, Unk_Rem(p, end), " ]");
    return (int)(p + k - buf);
}

// @func 0x0077ee80
// UNRESOLVED: an empty function (bare `ret`) with no caller or table reference.
void sub_077ee80()
{
}

// @func 0x0077ee90
// Unk_FactQuery constructor: first value empty, second a string id 0 (type 3).
void sub_077ee90(Unk_FactQuery* pQuery)
{
    pQuery->m_args[0].m_type = 0;
    pQuery->m_args[0].m_value = 0;
    pQuery->m_args[1].m_value = 0;
    pQuery->m_args[1].m_type = 0;
    *(U32*)&pQuery->m_args[1].m_value = 0;
    pQuery->m_args[1].m_type = 3;
}

static inline void Unk_SwapEntries(FactEntry& a, FactEntry& b)
{
    FactEntry t(a);
    a = b;
    b = t;
}

// @func 0x0077eec0
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line 0x4f), the
// instance for FactEntry elements; same algorithm as 0xa596d0 (package-mgr.cpp) and 0xc86420
// (Numerical Recipes `sort`, insertion sort below 7 elements).  The comparator gets pointers to
// the elements; swaps copy-construct the temporary.
void sub_077eec0(FactEntry* arr, U32 n, Unk_FactEntryCompareFn cmp, I32* istack, U32 bufferSize)
{
    I32 ir = (I32)n - 1;
    I32 jstack = 0; // Q14: declared before l, matching the zeroing order
    I32 l = 0;
    FactEntry a;
    for (;;) {
        if (ir - l < 7) {
            for (I32 j = l + 1; j <= ir; ++j) {
                a = arr[j];
                I32 i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const I32 k = (l + ir) >> 1;
            Unk_SwapEntries(arr[k], arr[l + 1]);
            if (cmp(&arr[l], &arr[ir]) > 0)
                Unk_SwapEntries(arr[l], arr[ir]);
            if (cmp(&arr[l + 1], &arr[ir]) > 0)
                Unk_SwapEntries(arr[l + 1], arr[ir]);
            if (cmp(&arr[l], &arr[l + 1]) > 0)
                Unk_SwapEntries(arr[l], arr[l + 1]);
            I32 i = l + 1;
            I32 j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                Unk_SwapEntries(arr[i], arr[j]);
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (I32)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// @func 0x0077f450 sym=_GLOBAL__sub_I_fact_manager.cpp
// Static initialiser: s_priv is zero-filled (0x650 bytes) and the FactManager object g_1643645 is
// constructed (0x77c040 inlined).
uint8_t g_1643645[3];
static void Unk_FactManagerStaticInit()
{
    memset(&s_priv, 0, sizeof(s_priv));
    sub_077c040((FactManager*)g_1643645);
}
static struct Unk_Init767 { Unk_Init767() { Unk_FactManagerStaticInit(); } } s_init767;
