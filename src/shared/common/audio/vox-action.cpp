// vox-action.cpp -- TU 13, 0x1c5b0..0x1cfee, 13 functions.
// Original path (assert file string of OnSymbolImported, 0x1cc06):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-action.cpp
// Reconstructed by o55-caudio-1.
//
// Registry of "vox-action" DC symbols: a script observer (key 0x2831860f) adds each imported
// symbol to the hash table g_1518480 (keyed by symbol id) and removes it on unload; lookups
// try the character's own DC table first (vox.cpp, sub_001ec60) and fall back to this
// table.  All table accesses are under the spin lock g_1567840 (shared with vox-remap.cpp).
// Names from strings: OnSymbolImported (assert function), bIsFull.  Everything else INFERRED.
// The hash table template is unk/hashtable.h; its Init and Insert are emitted out of line
// here (0x1c6c0, 0x1ce70).
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include <stdio.h>

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/hashtable.h"
#include "unk/memory.h"         // Unk_SpinLockAcquire / Release
#include "unk/script.h"         // sub_0bbdbf0, sub_0bba720, sub_0bba850
#include "unk/startup.h"        // g_1524a70, sub_0c7d010
#include "unk/state-script.h"   // g_1642b90, sub_0775d40, sub_0772dc0

#define VOX_ACTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox-action.cpp"

// Script observer base (script-manager.cpp, TU 1372).  Same class as the copies in
// script-manager.cpp / id-group.cpp; the constructor and the empty destructor are inlined
// here.  Parameter types from this TU's overrides: the fourth argument of vf_10 / vf_20 (r8)
// is the DC symbol, vf_30's three integers are (delta, lo, hi).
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

// The vox-action observer: vtable vt_14746c8 (8 slots: 0x1ca30, 0x1ca40, 0x1ca50, 0x17f00,
// 0x1cc40, 0x17f10, 0x1cd80, 0x17f20; 0x17f00/10/20 are the default empty slots emitted in
// dialog-manager.cpp).  0x30 bytes.  Class name UNRESOLVED.
class Unk_VoxActionObserver : public Unk_ScriptObserver
{
public:
    Unk_VoxActionObserver() : Unk_ScriptObserver("", 0, "", 0x2831860f) {}
    virtual ~Unk_VoxActionObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
};

extern Unk_VoxActionObserver* g_15666c0;   // the registered observer

typedef Unk_HashTable<U32, Unk_VoxAction*> Unk_VoxActionHash;

// @func 0x0001c5b0
// INFERRED: memory the vox-action registry needs (table block + observer); the table grows
// to 0x2000 entries when the game interface's byte +0x2e78 is set.
size_t sub_001c5b0()
{
    if (((const U8*)g_1524a70.field_00)[0x2e78])
        g_1518480.m_numNodes = 0x2000;
    return Unk_VoxActionHash::AllocSize(g_1518480.m_numNodes) + sizeof(Unk_VoxActionObserver);
}

// @func 0x0001c620
// INFERRED: initialise the table and register the observer.  sub_0c7d010(0x2c) failing
// (UNRESOLVED role) leaves the registry invalid.
void sub_001c620()
{
    if (sub_0c7d010(0x2c) == 0) {
        g_1518480.m_valid = false;
        return;
    }
    g_1518480.m_table.Init(g_1518480.m_numNodes, "", 0, "");
    g_1518480.m_valid = true;
    g_15666c0 = new Unk_VoxActionObserver;
    sub_0bba720(g_15666c0);
}

// @func 0x0001c6c0 sym=_ZN13Unk_HashTableIjP13Unk_VoxActionE4InitEiPKcjS4_
template void Unk_HashTable<U32, Unk_VoxAction*>::Init(int32_t, const char*, uint32_t, const char*);

// @func 0x0001c800
// INFERRED: unregister and delete the observer.
void sub_001c800()
{
    sub_0bba850(g_15666c0);
    delete g_15666c0;
    g_15666c0 = NULL;
}

// INFERRED: find a vox action: the character's own DC table first, then this registry.
// Inlined into sub_001c8f0 (0x1c90e); out of line as sub_001c840.
static inline Unk_VoxAction* Unk_FindVoxAction(U32 characterId, U32 actionId)
{
    Unk_VoxCharacter* pChar = sub_001ec60(characterId);
    Unk_VoxAction* pAction = NULL;
    if (pChar && pChar->field_10)
        pAction = (Unk_VoxAction*)sub_0bbdbf0(pChar->field_10, actionId);
    if (pAction == NULL && g_1518480.m_valid) {
        Unk_VoxActionHash::Iter it = g_1518480.m_table.Find(actionId);
        pAction = it.node != g_1518480.m_table.EndNode() ? it.node->value : NULL;
    }
    return pAction;
}

// @func 0x0001c840
Unk_VoxAction* sub_001c840(U32 characterId, U32 actionId)
{
    return Unk_FindVoxAction(characterId, actionId);
}

// @func 0x0001c8f0
// INFERRED: the entry of a vox action for an event id, else its first entry with event id 0;
// NULL when that entry has no definition.  pAction == NULL looks the action up.
Unk_VoxActionEntry* sub_001c8f0(U32 characterId, U32 actionId, U32 eventId, Unk_VoxAction* pAction)
{
    if (pAction == NULL)
        pAction = Unk_FindVoxAction(characterId, actionId);
    if (pAction == NULL)
        return NULL;
    I64 n = pAction->m_numEntries;
    if (n <= 0)
        return NULL;
    I32 fallback = -1;
    for (I64 i = 0; i < n; i++) {
        U32 id = pAction->m_pEntries[i].m_eventId;
        if (fallback == -1 && id == 0)
            fallback = (I32)i;
        if (id == eventId)
            return pAction->m_pEntries[i].m_pDef ? &pAction->m_pEntries[i] : NULL;
    }
    if (fallback == -1)
        return NULL;
    return pAction->m_pEntries[fallback].m_pDef ? &pAction->m_pEntries[fallback] : NULL;
}

// @func 0x0001ca20
// UNRESOLVED: an empty function (bare `ret`) with no caller or table reference.
void sub_001ca20()
{
}

// @func 0x0001ca30 sym=_ZN21Unk_VoxActionObserverD2Ev
// @func 0x0001ca40 sym=_ZN21Unk_VoxActionObserverD0Ev
Unk_VoxActionObserver::~Unk_VoxActionObserver()
{
}

// @func 0x0001ca50 sym=_ZN21Unk_VoxActionObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// OnSymbolImported [N assert function name]: register an imported vox-action symbol (e).
void Unk_VoxActionObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)e; (void)arg;
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxAction* pAction = (Unk_VoxAction*)pSymbol;
    if (pAction->m_numEntries <= 0) {
        Unk_VoxStat(0x2c)++;
    } else {
        bool bIsFull = g_1518480.m_table.m_pDeadList == NULL;
        if (bIsFull) {
            RECON_ASSERTF(!bIsFull, "!bIsFull", VOX_ACTION_FILE, "OnSymbolImported", 0x42,
                          "vox-action hash table overflow -- ask a programmer to increase the allocated memory");
        } else {
            I32 n = pAction->m_numEntries;
            for (I32 i = 0; i < n; i++) {
                if (Unk_SsTrackGroupDef* pDef = pAction->m_pEntries[i].m_pDef)
                    sub_0772dc0(pDef, "initial", "vox-action-event");
            }
            Unk_VoxActionHash::Iter it = g_1518480.m_table.Find(pAction->m_id);
            if (it.node != g_1518480.m_table.EndNode()) {
                // The name argument is the empty string in this build.
                printf("!!!!!!!!!!! loaded duplicate vox-action '%s' !!!!!!!!!!!\n", "");
            } else {
                U32 count = ++Unk_VoxStat(0x28);
                if (Unk_VoxStat(0x30) < count)
                    Unk_VoxStat(0x30) = count;
            }
            g_1518480.m_table.Insert(pAction->m_id, pAction, 0);
        }
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0001cc40 sym=_ZN21Unk_VoxActionObserver5vf_20EjjjPv21Unk_ScriptObserverArg
// INFERRED: a vox-action symbol (id arg) is unloaded: notify the state-script manager and drop
// the table entry.
void Unk_VoxActionObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)arg;
    const Unk_VoxAction* pSym = (const Unk_VoxAction*)pSymbol;
    Unk_SpinLockAcquire(&g_1567840);
    // NOTE: the original loads the symbol id into esi for this call [V 0x1cc9c] (so a NULL symbol
    // faults before the call); the callee as reconstructed ignores esi.  The id is probably a
    // second parameter of sub_0775d40 (owner recon-ss); the volatile read keeps the load order.
    (void)*(const volatile U32*)&pSym->m_id;
    sub_0775d40(&g_1642b90);
    Unk_VoxActionHash::Iter it = g_1518480.m_table.Find(pSym->m_id);
    if (it.node != g_1518480.m_table.EndNode()) {
        if (Unk_VoxStat(0x28) != 0)
            Unk_VoxStat(0x28)--;
        g_1518480.m_table.Erase(it);
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0001cd80 sym=_ZN21Unk_VoxActionObserver5vf_30Ej21Unk_ScriptObserverArglmm
// INFERRED: relocation: every table value inside [lo, hi) moves by delta.
void Unk_VoxActionObserver::vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi)
{
    (void)a; (void)arg;
    Unk_SpinLockAcquire(&g_1567840);
    Unk_VoxActionHash& t = g_1518480.m_table;
    Unk_VoxActionHash::Node** b = t.m_buckets;
    while (b != t.m_pBucketsEnd && *b == NULL)
        b++;
    Unk_VoxActionHash::Node* end = t.m_buckets[(int32_t)t.m_numBuckets];
    for (Unk_VoxActionHash::Node* n = *b; n != end;) {
        char* v = (char*)n->value;
        if (v < (char*)hi && v >= (char*)lo && v)
            n->value = (Unk_VoxAction*)(v + delta);
        n = n->next;
        while (n == NULL)
            n = *++b;
    }
    Unk_SpinLockRelease(&g_1567840);
}

// @func 0x0001ce70 sym=_ZN13Unk_HashTableIjP13Unk_VoxActionE6InsertEjRKS1_i
template Unk_HashTable<U32, Unk_VoxAction*>::Iter
Unk_HashTable<U32, Unk_VoxAction*>::Insert(U32 key, Unk_VoxAction* const& value, int mode);
