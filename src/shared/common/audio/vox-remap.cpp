// vox-remap.cpp -- TU 17, 0x2ec00..0x2f7ee, 14 functions.
// Original path (assert file string of OnSymbolImported, 0x2f415):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-remap.cpp
// Reconstructed by o55-caudio-1.
//
// Registry of "vox-remap" DC symbols, built like vox-action.cpp: a script observer (key
// 0x95065619) adds each imported symbol to the 16-entry hash table g_1567fa8 and removes it on
// unload; lookups try the character's own DC table first (vox.cpp, sub_001ec60).  A remap
// resolves to one of its entries through a fact query (fact-manager.cpp, sub_077d730).
// Table accesses take the spin lock g_1567840 (shared with vox-action.cpp).
// Names from strings: OnSymbolImported (assert function), bIsFull.  Everything else INFERRED.
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include <stdio.h>

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/facts.h"          // Unk_FactQuery, sub_077ee90, sub_077d730, g_1643645
#include "unk/hashtable.h"
#include "unk/memory.h"         // Unk_SpinLockAcquire / Release
#include "unk/msg.h"            // ScopedTempAllocator
#include "unk/script.h"         // sub_0bbdbf0, sub_0bba720, sub_0bba850
#include "unk/startup.h"        // sub_0c7d010

#define VOX_REMAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-remap.cpp"

// Script observer base (script-manager.cpp, TU 1372); same copy as vox-action.cpp (see there).
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The vox-remap observer: vtable vt_1474b78 (8 slots: 0x2f2a0, 0x2f2b0, 0x2f2c0, 0x17f00,
// 0x2f450, 0x17f10, 0x2f580, 0x17f20).  0x30 bytes.  Class name UNRESOLVED.
class Unk_VoxRemapObserver : public Unk_ScriptObserver
{
public:
    Unk_VoxRemapObserver() : Unk_ScriptObserver("", 0, "", 0x95065619) {}
    virtual ~Unk_VoxRemapObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
};

extern Unk_VoxRemapObserver* g_1567ff8;   // the registered observer

typedef Unk_HashTable<U32, Unk_VoxRemap*> Unk_VoxRemapHash;

static const int32_t kNumVoxRemaps = 16;   // [V] table size (block 0x2b0 at 0x2ec38)

// INFERRED: find a vox remap: the character's own DC table first, then this registry.
// Inlined into sub_002eec0 and sub_002f120; out of line as sub_002efd0.
static inline Unk_VoxRemap* Unk_FindVoxRemap(U32 characterId, U32 remapId)
{
    Unk_VoxCharacter* pChar = sub_001ec60(characterId);
    Unk_VoxRemap* pRemap = NULL;
    if (pChar && pChar->field_18)
        pRemap = (Unk_VoxRemap*)sub_0bbdbf0(pChar->field_18, remapId);
    if (pRemap == NULL && g_1567fa8.m_valid) {
        Unk_VoxRemapHash::Iter it = g_1567fa8.m_table.Find(remapId);
        pRemap = it.node != g_1567fa8.m_table.EndNode() ? it.node->value : NULL;
    }
    return pRemap;
}

// @func 0x0002ec00
// INFERRED: memory the vox-remap registry needs (table block + observer) = 0x2e0.
size_t sub_002ec00()
{
    return Unk_VoxRemapHash::AllocSize(kNumVoxRemaps) + sizeof(Unk_VoxRemapObserver);
}

// @func 0x0002ec10
// INFERRED: initialise the table (Init inlined) and register the observer.
void sub_002ec10()
{
    if (sub_0c7d010(0x2c) == 0) {
        g_1567fa8.m_valid = false;
        return;
    }
    g_1567fa8.m_table.Init(kNumVoxRemaps, "", 0, "");
    g_1567fa8.m_valid = true;
    g_1567ff8 = new Unk_VoxRemapObserver;
    sub_0bba720(g_1567ff8);
}

// @func 0x0002ee80
// INFERRED: unregister and delete the observer.
void sub_002ee80()
{
    sub_0bba850(g_1567ff8);
    delete g_1567ff8;
    g_1567ff8 = NULL;
}

// @func 0x0002eec0
// INFERRED: sub_002efd0 under the vox lock.
Unk_VoxRemap* sub_002eec0(U32 characterId, U32 remapId)
{
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxRemap* pRemap = Unk_FindVoxRemap(characterId, remapId);
    Unk_SpinLockRelease(&g_1567840);
    return pRemap;
}

// @func 0x0002efd0
Unk_VoxRemap* sub_002efd0(U32 characterId, U32 remapId)
{
    return Unk_FindVoxRemap(characterId, remapId);
}

// @func 0x0002f080
// INFERRED: sub_002f120 under the vox lock.
U32 sub_002f080(U32 a, U32 characterId, U32 remapId, void* pContext, Unk_VoxRemap** ppRemap)
{
    Unk_SpinLockAcquire(&g_1567840);
    U32 result = sub_002f120(a, characterId, remapId, pContext, ppRemap);
    Unk_SpinLockRelease(&g_1567840);
    return result;
}

// @func 0x0002f120
// INFERRED: resolve a remap: the fact query (first value from sub_0017b70, second the U32 a
// with type 3) picks one of the remap's entries; returns that entry's value, 0 when nothing
// matches, and remapId unchanged when the remap does not exist.  *ppRemap (optional) receives the remap.
U32 sub_002f120(U32 a, U32 characterId, U32 remapId, void* pContext, Unk_VoxRemap** ppRemap)
{
    Unk_VoxRemap* pRemap = Unk_FindVoxRemap(characterId, remapId);
    if (ppRemap)
        *ppRemap = pRemap;
    U32 result = remapId;   // [V 0x2f13c/0x2f271] no remap: the id itself is returned
    if (pRemap) {
        result = 0;          // [V 0x2f1f0]
        ScopedTempAllocator alloc("", 0, "");
        Unk_FactQuery query;
        sub_077ee90(&query);
        sub_0017b70(g_1565d90, &query.m_args[0], &pRemap, 1);
        *(U32*)&query.m_args[1].m_value = a;   // 32-bit store [V 0x2f223]
        query.m_args[1].m_type = 3;
        I32 index = sub_077d730(g_1643645, pRemap->m_numEntries, pRemap->field_10, pContext, &query,
                                NULL, 1);
        if (index != -1)
            result = pRemap->m_pEntries[index].m_value;
    }
    return result;
}

// @func 0x0002f290
// UNRESOLVED: an empty function (bare `ret`) with no caller or table reference.
void sub_002f290()
{
}

// @func 0x0002f2a0 sym=_ZN20Unk_VoxRemapObserverD2Ev
// @func 0x0002f2b0 sym=_ZN20Unk_VoxRemapObserverD0Ev
Unk_VoxRemapObserver::~Unk_VoxRemapObserver()
{
}

// @func 0x0002f2c0 sym=_ZN20Unk_VoxRemapObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// OnSymbolImported [N assert function name]: register an imported vox-remap symbol (e).
void Unk_VoxRemapObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                 Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)e; (void)arg;
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxRemap* pRemap = (Unk_VoxRemap*)pSymbol;
    if (pRemap->m_numEntries <= 0) {
        Unk_VoxStat(0x20)++;
    } else {
        bool bIsFull = g_1567fa8.m_table.m_pDeadList == NULL;
        if (bIsFull) {
            RECON_ASSERTF(!bIsFull, "!bIsFull", VOX_REMAP_FILE, "OnSymbolImported", 0x44,
                          "vox-remap hash table overflow -- ask a programmer to increase the allocated memory");
        } else {
            Unk_VoxRemapHash::Iter it = g_1567fa8.m_table.Find(pRemap->m_id);
            if (it.node != g_1567fa8.m_table.EndNode()) {
                // The name argument is the empty string in this build.
                printf("!!!!!!!!!!! loaded duplicate vox-remap '%s' !!!!!!!!!!!\n", "");
            } else {
                U32 count = ++Unk_VoxStat(0x1c);
                if (Unk_VoxStat(0x24) < count)
                    Unk_VoxStat(0x24) = count;
            }
            g_1567fa8.m_table.Insert(pRemap->m_id, pRemap, 0);
        }
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0002f450 sym=_ZN20Unk_VoxRemapObserver5vf_20EjjjPv21Unk_ScriptObserverArg
// INFERRED: a vox-remap symbol (id arg) is unloaded: drop the table entry.
void Unk_VoxRemapObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol,
                                 Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)arg;
    const Unk_VoxRemap* pSym = (const Unk_VoxRemap*)pSymbol;
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxRemapHash::Iter it = g_1567fa8.m_table.Find(pSym->m_id);
    if (it.node != g_1567fa8.m_table.EndNode()) {
        if (Unk_VoxStat(0x1c) != 0)
            Unk_VoxStat(0x1c)--;
        g_1567fa8.m_table.Erase(it);
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0002f580 sym=_ZN20Unk_VoxRemapObserver5vf_30Ej21Unk_ScriptObserverArglmm
// INFERRED: relocation: every table value inside [lo, hi) moves by delta.
void Unk_VoxRemapObserver::vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi)
{
    (void)a; (void)arg;
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxRemapHash& t = g_1567fa8.m_table;
    Unk_VoxRemapHash::Node** b = t.m_buckets;
    while (b != t.m_pBucketsEnd && *b == NULL)
        b++;
    Unk_VoxRemapHash::Node* end = t.m_buckets[(int32_t)t.m_numBuckets];
    for (Unk_VoxRemapHash::Node* n = *b; n != end;) {
        char* v = (char*)n->value;
        if (v < (char*)hi && v >= (char*)lo && v)
            n->value = (Unk_VoxRemap*)(v + delta);
        n = n->next;
        while (n == NULL)
            n = *++b;
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0002f670 sym=_ZN13Unk_HashTableIjP12Unk_VoxRemapE6InsertEjRKS1_i
template Unk_HashTable<U32, Unk_VoxRemap*>::Iter
Unk_HashTable<U32, Unk_VoxRemap*>::Insert(U32 key, Unk_VoxRemap* const& value, int mode);
