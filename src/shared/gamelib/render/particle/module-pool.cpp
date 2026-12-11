// module-pool.cpp
//
// TU 913 (0x8c1cd0..0x8c504e, 36 functions).  Reconstruction by render-48.
// Original path (assert file string of OnSymbolImported / OnModuleImported):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/particle/module-pool.cpp
//
// The particle module pool (g_16970f0 + 0x48; class name from the debug text "ModulePool size"
// [N]).  Particle DC modules are loaded into slots of one heap (allocation context 0x23): the
// slot table m_modules (kMaxNumModules = 32 [N assert text], plus one) splits the heap into
// loaded and free ranges.  Four script observers register what a loaded module defines:
//   key 0x4fec6221  particle defs        -> m_defs   (multimap by name, OnSymbolImported [N])
//   key 0x77589471  def groups [I]       -> m_groups (multimap by name)
//   key 0x5010ab11  other symbols        -> m_symbols
//   key 0           module loaded        -> closes the slot (OnModuleImported [N])
// Each frame sub_08c35a0 collects the wanted modules (references + region tags near the
// focus objects), schedules unwanted ones for unload, unloads the expired ones, compacts the
// free slots and requests at most one missing module.
// Names from strings: ModulePool, OnSymbolImported, OnModuleImported, m_numModules,
// kMaxNumModules, desc->m_version, desc->m_magic, DC::kParticleDefVersion (20),
// DC::kEffectDescMagic (0xde5c).  Everything else INFERRED; symbol-type keys are string ids
// whose strings are UNRESOLVED.
// The hash tables are unk/hashtable.h; their Insert is emitted out of line here five times
// (0x8c49f0, 0x8c4b70, 0x8c4ed0, and the multimap form 0x8c4cf0, 0x8c4de0).
// Not reconstructed: none.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/hashtable.h"
#include "unk/level.h"          // sub_0bbdd90, sub_0bbe3d0 (RemoveModule)
#include "unk/msg.h"            // sub_0c84640, ScopedTempAllocator
#include "unk/ndlib-util.h"     // GetCurrentFrameNumber
#include "unk/particle-ngen.h"  // Unk_PartSystemDef, sub_0b7b480
#include "unk/region.h"         // g_1647396, sub_07ff760, Unk_ParamEntry
#include "unk/render.h"         // module-pool declarations, g_16970f0, sub_0b82420 / sub_0b82460
#include "unk/script.h"         // sub_0bba720, sub_0bbb760, sub_0bbdc50, sub_0bc1770
#include "unk/startup.h"        // sub_0c84610, sub_0c7d170, Unk_AllocContext
#include "../../../corelib/memory/allocator-heap.h"   // AllocatorHeap, HeapArena

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/particle/module-pool.cpp";

enum
{
    kMaxNumModules      = 32,           // [N assert text] (slot array has one more entry)
    kParticleDefVersion = 0x14,         // DC::kParticleDefVersion [N]
    kEffectDescMagic    = 0xde5c,       // DC::kEffectDescMagic [N]
    kMpAllocContext     = 0x23,         // allocation context of the particle module heap [V]
    kMpNumDefs          = 0xb00,        // m_defs nodes [V 0x8c2697]
    kMpNumGroups        = 900,          // m_groups nodes, printed as the "ModulePool size" limit [V]
};
static const uint32_t kMpFreeSlot    = 0xffffffffu;   // m_id of a free slot [V]
static const uint32_t kMpBaseModule  = 0x25795a01u;   // module referenced at reset [V]; string UNRESOLVED
static const uint32_t kMpRegionKind  = 0x89335b6eu;   // sub_07ff760 region kind [V]; string UNRESOLVED
static const uint32_t kMpRegionTag   = 0xedcb503eu;   // sub_07ff760 tag key [V]; string UNRESOLVED

// ---------------------------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------------------------

// Script observer base (script-manager.cpp, TU 1372).  Per-file copy as in vox-action.cpp and
// the other observer users (unk/script.h).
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
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// Fields of a particle def (DC symbol type 0x4fec6221) that this TU touches.  Same object as
// Unk_PartSystemDef (unk/particle-ngen.h: +0x60 is its field_60); file-local view because
// that struct belongs to another area (proposal: merge these fields into it).
struct Unk_MpPartDef
{
    uint8_t            pad_00[0x08];
    uint64_t*          m_pDrawRec;      // +0x08 sub_0b82420 record, freed at unload [V]
    uint16_t           m_magic;         // +0x10 'desc->m_magic' [N]
    uint16_t           m_version;       // +0x12 'desc->m_version' [N]
    uint8_t            pad_14[0x0c];
    uint32_t           m_nameId;        // +0x20 key in m_defs [V 0x8c32b0]
    uint32_t           pad_24;
    Unk_PartSystemDef* m_pNext;         // +0x28 next def of the same module [V]
    uint64_t           m_30;            // +0x30 cleared on import [V]
    uint32_t           m_groupId;       // +0x38 name of the group listing it [V 0x8c465e]
    uint32_t           m_moduleId;      // +0x3c [V]
    uint8_t            pad_40[0x20];
    float              m_60;            // +0x60 (Unk_PartSystemDef::field_60)
    uint8_t            pad_64[0x12c];
    float              m_190;           // +0x190 [V]; role UNRESOLVED
    uint32_t           pad_194;
    uint16_t           m_198;           // +0x198 [V]; 5 clears m_1b0
    uint8_t            pad_19a[0x16];
    uint64_t           m_1b0;           // +0x1b0 [V]
};
static inline Unk_MpPartDef* MpDef(Unk_PartSystemDef* p) { return (Unk_MpPartDef*)p; }

// DC symbol of type 0x77589471: a list of particle def names [I].  Name UNRESOLVED.
struct Unk_MpGroupDef
{
    uint8_t          pad_00[0x08];
    uint32_t         m_nameId;          // +0x08 key in m_groups [V 0x8c3460]
    uint32_t         m_moduleId;        // +0x0c [V]
    uint32_t         m_numIds;          // +0x10 [V]
    uint8_t          pad_14[0x1c];
    Unk_MpGroupDef*  m_pNext;           // +0x30 next group of the same module [V]
    const uint32_t*  m_pIds;            // +0x38 def names [V]
};

// Arguments of the per-frame update (types INFERRED from the accesses).
struct Unk_MpFocus
{
    uint8_t        pad_00[0x08];
    const uint8_t* m_pObject;           // +0x08; position Unk_Vec4 at +0x230 [V 0x8c3a75]
};

// Reference count of a module (value of m_refs; key = the same id).
struct Unk_MpModuleRef
{
    uint32_t m_id;                      // node +0x14 [V]
    int32_t  m_refCount;                // node +0x18 [V]
};

// One slot of the module heap (0x30 bytes [V stride]).
struct Unk_MpModule
{
    uint32_t           m_id;            // +0x00 module id, kMpFreeSlot when free [V]
    uint32_t           pad_04;
    Unk_PartSystemDef* m_pFirstDef;     // +0x08 [V]
    Unk_MpGroupDef*    m_pFirstGroup;   // +0x10 [V]
    uint32_t           m_numDefs;       // +0x18 [V]
    uint32_t           m_numGroups;     // +0x1c [V]
    uint8_t*           m_pStart;        // +0x20 [V]
    uint8_t*           m_pEnd;          // +0x28 [V]
};

struct Unk_MpSymbol;   // value of m_symbols (type 0x5010ab11), opaque here

// Hash table with the constructor this TU inlines (buckets, dead list, bucket count and the
// initialized flag zeroed [V 0x8c1dd0]).  INFERRED: unk/hashtable.h has no constructor.
template <typename Key, typename Value>
struct Unk_MpTable : public Unk_HashTable<Key, Value>
{
    Unk_MpTable()
    {
        this->m_buckets = NULL;
        this->m_pDeadList = NULL;
        this->m_numBuckets = 0;
        this->m_initialized = false;
    }
};

class Unk_MpDefObserver;
class Unk_MpGroupObserver;
class Unk_MpSymbolObserver;
class Unk_MpModuleObserver;

// The four observers (0x38 bytes; +0x30 is the owning pool).  vtables 0x14e71b0, 0x14e7200,
// 0x14e7250, 0x14e72a0 (8 slots each; the slots they do not override are the defaults
// 0x2de60 / 0x2de70 (vox.cpp) and 0x17f00 / 0x17f10 / 0x17f20 / 0x56680).
class Unk_MpDefObserver : public Unk_ScriptObserver
{
public:
    explicit Unk_MpDefObserver(ModulePool* pPool);
    virtual ~Unk_MpDefObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};
class Unk_MpGroupObserver : public Unk_ScriptObserver
{
public:
    explicit Unk_MpGroupObserver(ModulePool* pPool);
    virtual ~Unk_MpGroupObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};
class Unk_MpSymbolObserver : public Unk_ScriptObserver
{
public:
    explicit Unk_MpSymbolObserver(ModulePool* pPool);
    virtual ~Unk_MpSymbolObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};
class Unk_MpModuleObserver : public Unk_ScriptObserver
{
public:
    explicit Unk_MpModuleObserver(ModulePool* pPool);
    virtual ~Unk_MpModuleObserver();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};

typedef Unk_MpTable<uint32_t, Unk_MpModuleRef>    Unk_MpRefTable;
typedef Unk_MpTable<uint32_t, int64_t>            Unk_MpUnloadTable;
typedef Unk_MpTable<uint32_t, Unk_PartSystemDef*> Unk_MpDefTable;
typedef Unk_MpTable<uint32_t, Unk_MpGroupDef*>    Unk_MpGroupTable;
typedef Unk_MpTable<uint32_t, Unk_MpSymbol*>      Unk_MpSymbolTable;

// The pool (at least 0x960 bytes).  File-local layout: see unk/render.h.
struct ModulePool
{
    ModulePool();

    int32_t               m_loadPending;   // +0x000 1 after a load request, 0 when it arrived [V]
    uint32_t              pad_004;
    Unk_MpRefTable        m_refs;          // +0x008 module id -> references (0x20 nodes) [V]
    Unk_MpUnloadTable     m_unload;        // +0x050 module id -> frame it became unwanted (0x20) [V]
    Unk_MpDefTable        m_defs;          // +0x098 def name -> def, multimap (0xb00) [V]
    Unk_MpGroupTable      m_groups;        // +0x0e0 group name -> group, multimap (900) [V]
    Unk_MpSymbolTable     m_symbols;       // +0x128 name -> symbol 0x5010ab11 (0x20) [V]
    Unk_MpTable<uint32_t, void*> m_170;    // +0x170 constructed only; UNRESOLVED
    Unk_MpTable<uint32_t, void*> m_1b8;    // +0x1b8 constructed only; UNRESOLVED
    uint32_t              m_200;           // +0x200 cleared by sub_08c2dc0 [V]
    uint32_t              pad_204;
    Unk_MpModule          m_modules[kMaxNumModules + 1];   // +0x208 [V]
    uint32_t              m_numModules;    // +0x838 'm_numModules' [N]; slots 0..m_numModules in use
    uint32_t              pad_83c;
    uint8_t*              m_pHeapStart;    // +0x840 [V]
    uint8_t*              m_pHeapEnd;      // +0x848 [V]
    Unk_PartSystemDef*    m_pLastDef;      // +0x850 last def of the loading module [V]
    Unk_MpGroupDef*       m_pLastGroup;    // +0x858 [V]
    uint64_t              m_860[3];        // +0x860 cleared by sub_08c35a0 only; UNRESOLVED
    int32_t               m_curSlot;       // +0x878 slot of the loading module, -1 none [V]
    uint32_t              pad_87c;
    Unk_MpDefObserver     m_defObserver;     // +0x880
    Unk_MpGroupObserver   m_groupObserver;   // +0x8b8
    Unk_MpSymbolObserver  m_symbolObserver;  // +0x8f0
    Unk_MpModuleObserver  m_moduleObserver;  // +0x928
};

void sub_08c1f70(ModulePool* p);
void sub_08c3280(ModulePool* p, Unk_MpModule* pModule);
bool sub_08c3190(ModulePool* p, uint32_t moduleId);
bool sub_08c3fd0(ModulePool* p);

// ---------------------------------------------------------------------------------------------
// Helpers (INFERRED)
// ---------------------------------------------------------------------------------------------

// Multimap insert: the out-of-line Insert of the def and group tables does not look for an
// existing key (same as texture-dictionary-manager.cpp 0xac9aa0); 'mode' is not read.
template <typename Value>
typename Unk_HashTable<uint32_t, Value>::Iter
Unk_MpInsertMulti(Unk_HashTable<uint32_t, Value>* t, uint32_t key, const Value& value, int mode)
{
    typedef typename Unk_HashTable<uint32_t, Value>::Node Node;
    (void)mode;
    Node** b = t->BucketFor(key);
    RECON_ASSERTF(t->m_pDeadList != NULL, "m_pDeadList != NULL", UNK_HASHTABLE_H_FILE,
                  "Insert", 0x1b4, "Hash table overflow");
    Node* node = t->m_pDeadList;
    t->m_pDeadList = node->next;
    node->key = key;
    node->value = value;
    node->prev = NULL;
    if (*b) {
        node->next = *b;
        (*b)->prev = node;
        *b = node;
    } else {
        *b = node;
        node->next = NULL;
    }
    typename Unk_HashTable<uint32_t, Value>::Iter r = { b, node };
    return r;
}

// Next node with the same key in the bucket chain, else the end sentinel (multimap walk).
template <typename Key, typename Value>
static inline typename Unk_HashTable<Key, Value>::Node*
Unk_MpNextSameKey(const Unk_HashTable<Key, Value>& t, typename Unk_HashTable<Key, Value>::Node* n, Key key)
{
    for (n = n->next; n; n = n->next)
        if (n->key == key)
            return n;
    return t.EndNode();
}

// Clear: walk every element (nothing to destroy), relink the node pool, empty the buckets.
template <typename Key, typename Value>
static inline void Unk_MpClear(Unk_HashTable<Key, Value>& t)
{
    typename Unk_HashTable<Key, Value>::Iter it = t.Begin();
    while (it.node != t.EndNode())
        Unk_HashTable<Key, Value>::Advance(it);
    const int64_t numBuckets = (int32_t)t.m_numBuckets;
    t.RelinkPool();
    memset(t.m_buckets, 0, (size_t)numBuckets * 8);
}

// HeapArena::SetHeapCurrent (heaparena.h lines 0xab / 0xac), inlined; same text as the copy
// in allocator-heap.cpp.
static inline void Unk_MpSetHeapCurrent(HeapArena* a, uint8_t* newCurrent)
{
    RECON_ASSERTF((a->field_18 & 2) != 0, "IsExternalModificationAllowed()",
                  ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xab,
                  "You may not call SetHeapCurrent() on a HeapArena that has not been flagged "
                  "to allow external modification!");
    RECON_ASSERT(a->field_10 <= newCurrent && newCurrent <= a->field_08 &&
                     a->field_08 <= a->field_10 + a->field_18_size,
                 "m_pMemory <= newCurrent && newCurrent <= m_pStack && m_pStack <= m_pMemory + m_info.m_size",
                 ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xac);
    a->m_pTop = newCurrent;
}

static inline AllocatorHeap* Unk_MpHeap()
{
    Unk_AllocContext ctx = { kMpAllocContext };
    return (AllocatorHeap*)sub_0c7d170(&ctx);
}

// Slot index of a loaded module, m_numModules when none.
static inline uint32_t Unk_MpFindSlot(const ModulePool* p, uint32_t moduleId)
{
    uint32_t i;
    for (i = 0; i < p->m_numModules; i++)
        if (p->m_modules[i].m_id == moduleId)
            break;
    return i;
}

// ---------------------------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------------------------

// @func 0x008c1cd0
// Observer constructors (out of line; the pool constructor inlines them).
Unk_MpDefObserver::Unk_MpDefObserver(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x4fec6221), m_pPool(pPool) {}

// @func 0x008c1d10
Unk_MpGroupObserver::Unk_MpGroupObserver(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x77589471), m_pPool(pPool) {}

// @func 0x008c1d50
Unk_MpSymbolObserver::Unk_MpSymbolObserver(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x5010ab11), m_pPool(pPool) {}

// @func 0x008c1d90
// Key 0: notified for every module.
Unk_MpModuleObserver::Unk_MpModuleObserver(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0), m_pPool(pPool) {}

// @func 0x008c1dd0
// Constructor (callers 0x8c5050, 0x8d06e0 in particle.cpp): empty tables, observers bound to
// the pool.  Nothing else is written.
ModulePool::ModulePool()
    : m_defObserver(this), m_groupObserver(this), m_symbolObserver(this), m_moduleObserver(this)
{
}

// @func 0x008c1f70
// INFERRED: initialisation.  Allocates the tables, opens the whole heap of context 0x23 as one
// free slot (and allows SetHeapCurrent on it), registers the observers, loads and releases
// the base module once, then resets the references.
void sub_08c1f70(ModulePool* p)
{
    p->m_refs.Init(0x20, "", 0, "");
    p->m_unload.Init(0x20, "", 0, "");
    p->m_defs.Init(kMpNumDefs, "", 0, "");
    p->m_groups.Init(kMpNumGroups, "", 0, "");
    p->m_symbols.Init(0x20, "", 0, "");
    p->m_loadPending = 0;

    HeapArena* arena = Unk_MpHeap()->sub_0c7ebb0();
    arena->field_18 |= 2;   // IsExternalModificationAllowed
    p->m_pHeapStart = arena->field_10;
    p->m_pHeapEnd = arena->field_10 + arena->field_18_size;
    p->m_numModules = 0;
    p->m_modules[0].m_id = kMpFreeSlot;
    p->m_modules[0].m_pFirstDef = NULL;
    p->m_modules[0].m_pFirstGroup = NULL;
    p->m_modules[0].m_pStart = p->m_pHeapStart;
    p->m_modules[0].m_pEnd = p->m_pHeapEnd;
    p->m_pLastDef = NULL;

    sub_0bba720(&p->m_defObserver);
    sub_0bba720(&p->m_groupObserver);
    sub_0bba720(&p->m_symbolObserver);
    sub_0bba720(&p->m_moduleObserver);
    p->m_curSlot = (int32_t)p->m_numModules;

    Unk_AllocContext ctx = { kMpAllocContext };
    sub_0bbdc50(kMpBaseModule, &ctx);
    sub_0bbe3d0(kMpBaseModule, false);
    sub_0bc1770();
    sub_08c2dc0(p);
}

// @func 0x008c2dc0
// INFERRED: reset the references to the base module only.
void sub_08c2dc0(ModulePool* p)
{
    Unk_MpClear(p->m_refs);
    Unk_MpModuleRef ref = { kMpBaseModule, 1 };
    p->m_refs.Insert(kMpBaseModule, ref, 0);
    p->m_200 = 0;
}

// @func 0x008c2ed0
// Debug print of the slots (slot m_numModules, the last free range, included).  The name
// column is the empty literal in this build (UNRESOLVED: probably a string-id lookup compiled
// out); the indent argument is the same literal.
void sub_08c2ed0(const ModulePool* p, bool print)
{
    if (!print)
        return;
    sub_0c84610(2);
    sub_0c84640("%sModules loaded:\n", "");
    for (uint32_t i = 0; i < p->m_numModules + 1; i++) {
        const Unk_MpModule& m = p->m_modules[i];
        sub_0c84640("%sName: %40s Start: %010llX End: %010llX Size: %8X\n", "",
                    m.m_id == kMpFreeSlot ? "<<< Empty >>>" : "", m.m_pStart, m.m_pEnd,
                    m.m_pEnd - m.m_pStart);
    }
}

// @func 0x008c2f90
// Module occupies a slot (callers: script 'part-module-loaded?', level.cpp InternalUpdate).
bool sub_08c2f90(const ModulePool* p, uint32_t moduleId)
{
    return Unk_MpFindSlot(p, moduleId) != p->m_numModules;
}

// @func 0x008c2fd0
// Add a reference to a module; a new entry only for a module the script manager knows.
void sub_08c2fd0(ModulePool* p, uint32_t moduleId)
{
    Unk_MpRefTable::Iter it = p->m_refs.Find(moduleId);
    if (it.node != p->m_refs.EndNode()) {
        it.node->value.m_refCount++;
        return;
    }
    if (sub_0bbb760(moduleId) != NULL) {
        Unk_MpModuleRef ref = { moduleId, 1 };
        p->m_refs.Insert(moduleId, ref, 0);
    }
}

// @func 0x008c3070
// Drop a reference; the entry goes away at zero.
void sub_08c3070(ModulePool* p, uint32_t moduleId)
{
    Unk_MpRefTable::Iter it = p->m_refs.Find(moduleId);
    if (it.node != p->m_refs.EndNode() && --it.node->value.m_refCount == 0)
        p->m_refs.Erase(it);
}

// @func 0x008c3120
// Module has a reference entry.  No caller or table reference.
bool sub_08c3120(const ModulePool* p, uint32_t moduleId)
{
    return p->m_refs.Find(moduleId).node != p->m_refs.EndNode();
}

// @func 0x008c3190
// INFERRED: start loading a module: the first free slot with room for the file plus 0x80
// bytes becomes the current slot, the heap allocator is bound to that range and the module is
// requested.
bool sub_08c3190(ModulePool* p, uint32_t moduleId)
{
    Unk_ScriptModuleInfo* info = sub_0bbb760(moduleId);
    if (info == NULL)
        return false;
    const uint64_t need = info->m_fileSize + 0x80;
    p->m_curSlot = -1;
    for (uint32_t i = 0; i < p->m_numModules + 1; i++) {
        const Unk_MpModule& m = p->m_modules[i];
        if (m.m_id == kMpFreeSlot && need <= (uint64_t)(m.m_pEnd - m.m_pStart)) {
            p->m_curSlot = (int32_t)i;
            break;
        }
    }
    if (p->m_curSlot < 0)
        return false;
    Unk_MpModule& m = p->m_modules[p->m_curSlot];
    const uint64_t size = (uint64_t)(m.m_pEnd - m.m_pStart);
    Unk_MpHeap()->sub_0c7ec20(m.m_pStart, size);
    Unk_AllocContext ctx = { kMpAllocContext };
    sub_0bbdd90(moduleId, &ctx);
    return true;
}

// @func 0x008c3280
// INFERRED: unload the defs and groups of a slot and free it.  Each def leaves m_defs (the
// entry of this module among those with its name); the remaining def of that name takes over
// its group id.  The draw record of each def is freed.
void sub_08c3280(ModulePool* p, Unk_MpModule* pModule)
{
    for (Unk_PartSystemDef* d = pModule->m_pFirstDef; d; d = MpDef(d)->m_pNext) {
        Unk_MpPartDef* def = MpDef(d);
        const uint32_t name = def->m_nameId;
        Unk_MpDefTable::Iter it = p->m_defs.Find(name);
        while (it.node != p->m_defs.EndNode()) {
            if (MpDef(it.node->value)->m_moduleId == pModule->m_id) {
                p->m_defs.Erase(it);
                Unk_MpDefTable::Iter other = p->m_defs.Find(def->m_nameId);
                if (other.node != p->m_defs.EndNode())
                    MpDef(other.node->value)->m_groupId = def->m_groupId;
                break;
            }
            it.node = Unk_MpNextSameKey<uint32_t, Unk_PartSystemDef*>(p->m_defs, it.node, name);
        }
        sub_0b82460(def->m_pDrawRec);
        def->m_pDrawRec = NULL;
    }
    for (Unk_MpGroupDef* g = pModule->m_pFirstGroup; g; g = g->m_pNext) {
        const uint32_t name = g->m_nameId;
        Unk_MpGroupTable::Iter it = p->m_groups.Find(name);
        while (it.node != p->m_groups.EndNode()) {
            if (it.node->value->m_moduleId == pModule->m_id) {
                p->m_groups.Erase(it);
                break;
            }
            it.node = Unk_MpNextSameKey<uint32_t, Unk_MpGroupDef*>(p->m_groups, it.node, name);
        }
    }
    pModule->m_id = kMpFreeSlot;
    pModule->m_pFirstDef = NULL;
    pModule->m_pFirstGroup = NULL;
    pModule->m_numDefs = 0;
    pModule->m_numGroups = 0;
}

// @func 0x008c35a0
// INFERRED: per-frame update (callers 0x8cc530, 0x8cfe30; prototype as declared by render-41 in
// unk/particle-ngen.h: a = focus objects, b = their count, pCounter = a job counter).  Wanted modules = referenced ones
// plus the region tags (kind kMpRegionKind, tag kMpRegionTag, radius 0.1) at each focus
// object.  Wanted modules leave the unload table; loaded unwanted ones enter it with the
// current frame number; entries whose stamp passes the test against the counter are unloaded.
// Unless a load is pending or noLoad is set, free slots are merged and the first wanted
// module that is not loaded is requested.  Returns whether a module entered the unload table.
bool sub_08c35a0(void* pModules, void* a, uint32_t b, Unk_JobHandle* pCounter, bool noLoad)
{
    ModulePool* p = (ModulePool*)pModules;
    Unk_MpFocus* const* ppFocus = (Unk_MpFocus* const*)a;
    const uint8_t* pDebug = sub_08d01a0();
    ScopedTempAllocator tempAlloc("", 0, "");
    if (pDebug[0x5d]) {
        uint32_t numFree = 0;
        for (Unk_MpGroupTable::Node* n = p->m_groups.m_pDeadList; n; n = n->next)
            numFree++;
        sub_0c84610(2);
        sub_0c84640("ModulePool size = %u / %d\n", p->m_groups.m_numNodes - numFree, kMpNumGroups);
    }

    Unk_MpTable<uint32_t, uint32_t> wanted;
    wanted.Init(0x20, "", 0, "");
    for (Unk_MpRefTable::Iter it = p->m_refs.Begin(); it.node != p->m_refs.EndNode();
         Unk_MpRefTable::Advance(it))
        wanted.Insert(it.node->value.m_id, it.node->value.m_id, 0);

    for (uint32_t i = 0; i < b; i++) {
        const Unk_ParamEntry* tags[0x20];
        const Unk_Vec4* pPos = (const Unk_Vec4*)(ppFocus[i]->m_pObject + 0x230);
        int n = sub_07ff760(g_1647396, tags, 0x20, pPos, kMpRegionKind, kMpRegionTag, 0.1f);
        for (int j = 0; j < n; j++) {
            uint32_t id = tags[j]->m_value.sid;
            wanted.Insert(id, id, 0);
        }
    }

    // Wanted modules are no longer scheduled for unload.
    for (Unk_MpUnloadTable::Iter it = p->m_unload.Begin(); it.node != p->m_unload.EndNode();) {
        Unk_MpUnloadTable::Iter next = it;
        Unk_MpUnloadTable::Advance(next);
        if (wanted.Find(it.node->key).node != wanted.EndNode())
            p->m_unload.Erase(it);
        it = next;
    }

    bool changed = false;
    for (uint32_t i = 0; i < p->m_numModules; i++) {
        const uint32_t id = p->m_modules[i].m_id;
        if (id == kMpFreeSlot)
            continue;
        if (wanted.Find(id).node != wanted.EndNode())
            continue;
        if (p->m_unload.Find(id).node != p->m_unload.EndNode())
            continue;
        p->m_unload.Insert(id, GetCurrentFrameNumber(), 0);
        changed = true;
    }

    for (Unk_MpUnloadTable::Iter it = p->m_unload.Begin(); it.node != p->m_unload.EndNode();) {
        // UNRESOLVED: the test is (signed) counter value <= -stamp [V 0x8c3e27..0x8c3e34]; the
        // stamp is a frame number, so the meaning of this comparison is unclear.
        if ((int64_t)pCounter->field_20 > -it.node->value) {
            Unk_MpUnloadTable::Advance(it);
            continue;
        }
        const uint32_t slot = Unk_MpFindSlot(p, it.node->key);
        if (slot != p->m_numModules)
            sub_08c3280(p, &p->m_modules[slot]);
        Unk_MpUnloadTable::Iter next = it;
        Unk_MpUnloadTable::Advance(next);
        p->m_unload.Erase(it);
        it = next;
    }

    p->m_860[0] = 0;
    p->m_860[1] = 0;
    p->m_860[2] = 0;

    if (p->m_loadPending != 1 && !noLoad) {
        sub_08c3fd0(p);
        for (Unk_MpTable<uint32_t, uint32_t>::Iter it = wanted.Begin(); it.node != wanted.EndNode();
             Unk_MpTable<uint32_t, uint32_t>::Advance(it)) {
            const uint32_t id = it.node->value;
            if (Unk_MpFindSlot(p, id) == p->m_numModules && sub_08c3190(p, id)) {
                p->m_loadPending = 1;
                break;
            }
        }
    }
    return changed;
}

// @func 0x008c3fd0
// INFERRED: merge the first run of adjacent free slots into one and close the gap in the slot
// array.  Always returns true.
bool sub_08c3fd0(ModulePool* p)
{
    const uint32_t n = p->m_numModules;
    uint32_t i;
    for (i = 0; i < n; i++)
        if (p->m_modules[i].m_id == kMpFreeSlot && p->m_modules[i + 1].m_id == kMpFreeSlot)
            break;
    if (i == n || p->m_modules[i + 1].m_id != kMpFreeSlot)
        return true;
    uint32_t j = i + 2;
    while (j < n + 1 && p->m_modules[j].m_id == kMpFreeSlot)
        j++;
    const uint32_t removed = j - i - 1;
    Unk_MpModule& m = p->m_modules[i];
    m.m_pFirstDef = NULL;
    m.m_pFirstGroup = NULL;
    m.m_numDefs = 0;
    m.m_numGroups = 0;
    m.m_pEnd = p->m_modules[j - 1].m_pEnd;
    for (uint32_t dst = i + 1, src = j; dst <= p->m_numModules - removed; dst++, src++)
        p->m_modules[dst] = p->m_modules[src];
    p->m_numModules -= removed;
    return true;
}

// @func 0x008c4120
// Def by name (first entry of that name), NULL when absent or when its module is scheduled
// for unload.
void* sub_08c4120(void* pModules, uint32_t nameId)
{
    const ModulePool* p = (const ModulePool*)pModules;
    Unk_MpDefTable::Iter it = p->m_defs.Find(nameId);
    if (it.node == p->m_defs.EndNode())
        return NULL;
    Unk_PartSystemDef* d = it.node->value;
    if (d == NULL)
        return NULL;
    if (p->m_unload.Find(MpDef(d)->m_moduleId).node != p->m_unload.EndNode())
        return NULL;
    return d;
}

// @func 0x008c4200
// Same for the groups.
Unk_MpGroupDef* sub_08c4200(const ModulePool* p, uint32_t nameId)
{
    Unk_MpGroupTable::Iter it = p->m_groups.Find(nameId);
    if (it.node == p->m_groups.EndNode())
        return NULL;
    Unk_MpGroupDef* g = it.node->value;
    if (g == NULL)
        return NULL;
    if (p->m_unload.Find(g->m_moduleId).node != p->m_unload.EndNode())
        return NULL;
    return g;
}

// @func 0x008c42e0
// Symbol of type 0x5010ab11 by name, NULL when absent.  No caller found.
void* sub_08c42e0(const ModulePool* p, uint32_t nameId)
{
    Unk_MpSymbolTable::Iter it = p->m_symbols.Find(nameId);
    return it.node != p->m_symbols.EndNode() ? (void*)it.node->value : NULL;
}

// @func 0x008c4350 sym=_ZN17Unk_MpDefObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// OnSymbolImported [N assert function name]: a particle def (pSymbol) of module a, named b,
// was imported.  Checks the data version and magic, fixes m_190 when it is not positive,
// stamps the module id and a new draw record, then (heap context 0x23 only) chains the def
// into the current slot and adds it to m_defs.  From another context the particle manager is
// flagged (sub_08cd610) and the def is not registered.
void Unk_MpDefObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                              Unk_ScriptObserverArg arg)
{
    (void)key; (void)e;
    ModulePool* p = m_pPool;
    Unk_PartSystemDef* d = (Unk_PartSystemDef*)pSymbol;
    Unk_MpPartDef* desc = MpDef(d);
    RECON_ASSERTF(desc->m_version == kParticleDefVersion, "desc->m_version == DC::kParticleDefVersion",
                  kFile, "OnSymbolImported", 0x32b,
                  "You are running with the wrong particle data. Executable Version %d, Data Version %d",
                  kParticleDefVersion, desc->m_version);
    RECON_ASSERT(desc->m_magic == kEffectDescMagic, "desc->m_magic == DC::kEffectDescMagic", kFile,
                 "OnSymbolImported", 0x32c);
    if (desc->m_190 <= 0.0f) {
        float v = _mm_cvtss_f32(sub_0b7b480(d, desc->m_60));
        if (v != 0.0f)
            desc->m_190 = v < 0.0033333334f ? 0.0033333334f : v;   // vmaxss (k, v)
    }
    desc->m_moduleId = a;
    desc->m_pDrawRec = sub_0b82420();
    desc->m_30 = 0;
    if (desc->m_198 == 5)
        desc->m_1b0 = 0;
    if (arg.m_value != kMpAllocContext) {
        sub_08cd610(g_16970f0, false);
        return;
    }
    Unk_MpModule& m = p->m_modules[p->m_curSlot];
    if (p->m_pLastDef) {
        MpDef(p->m_pLastDef)->m_pNext = d;
        m.m_numDefs++;
    } else {
        m.m_id = a;
        m.m_pFirstDef = d;
        m.m_numDefs = 1;
    }
    p->m_pLastDef = d;
    Unk_MpInsertMulti<Unk_PartSystemDef*>(&p->m_defs, b, d, 0);
}

// @func 0x008c4520 sym=_ZN19Unk_MpGroupObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// INFERRED: a group (pSymbol) of module a, named b, was imported: chained into the current
// slot and added to m_groups (heap context 0x23 only); every def it lists gets group id b.
// The module id is stored in either case.
void Unk_MpGroupObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                Unk_ScriptObserverArg arg)
{
    (void)key; (void)e;
    Unk_MpGroupDef* g = (Unk_MpGroupDef*)pSymbol;
    if (arg.m_value == kMpAllocContext) {
        ModulePool* p = m_pPool;
        Unk_MpModule& m = p->m_modules[p->m_curSlot];
        if (p->m_pLastGroup) {
            p->m_pLastGroup->m_pNext = g;
            m.m_numGroups++;
        } else {
            m.m_id = a;
            m.m_pFirstGroup = g;
            m.m_numGroups = 1;
        }
        p->m_pLastGroup = g;
        Unk_MpInsertMulti<Unk_MpGroupDef*>(&p->m_groups, b, g, 0);
        for (uint32_t i = 0; i < g->m_numIds; i++) {
            const uint32_t id = g->m_pIds[i];
            for (Unk_MpDefTable::Node* n = p->m_defs.Find(id).node; n != p->m_defs.EndNode();
                 n = Unk_MpNextSameKey<uint32_t, Unk_PartSystemDef*>(p->m_defs, n, id))
                MpDef(n->value)->m_groupId = b;
        }
    }
    g->m_moduleId = a;
}

// @func 0x008c46b0 sym=_ZN20Unk_MpSymbolObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// INFERRED: a symbol of type 0x5010ab11 named b was imported: stored in m_symbols.
void Unk_MpSymbolObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                 Unk_ScriptObserverArg arg)
{
    (void)a; (void)key; (void)e; (void)arg;
    Unk_MpSymbol* s = (Unk_MpSymbol*)pSymbol;
    m_pPool->m_symbols.Insert(b, s, 0);
}

// @func 0x008c46e0 sym=_ZN20Unk_MpModuleObserver5vf_28Ej21Unk_ScriptObserverArg
// OnModuleImported [N assert function name]: module a finished loading in heap context 0x23.
// The heap top (aligned to 16) ends the current slot; the rest of its range becomes a new free
// slot after it unless the next slot already starts there.  Then the pool accepts the next
// load and the script manager's request for the module is dropped (RemoveModule).
void Unk_MpModuleObserver::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    if (arg.m_value != kMpAllocContext)
        return;
    ModulePool* p = m_pPool;
    p->m_pLastDef = NULL;
    p->m_pLastGroup = NULL;
    HeapArena* arena = Unk_MpHeap()->sub_0c7ebb0();
    uint8_t* top = (uint8_t*)(((uintptr_t)arena->m_pTop + 15) & ~(uintptr_t)15);
    Unk_MpSetHeapCurrent(arena, top);

    uint8_t* oldEnd = p->m_modules[p->m_curSlot].m_pEnd;
    p->m_modules[p->m_curSlot].m_id = a;
    p->m_modules[p->m_curSlot].m_pEnd = top;
    const int32_t cur = p->m_curSlot;
    if ((uint32_t)cur == p->m_numModules || p->m_modules[cur].m_pEnd != p->m_modules[cur + 1].m_pStart) {
        ++p->m_numModules;
        RECON_ASSERT(p->m_numModules <= kMaxNumModules, "mp.m_numModules <= kMaxNumModules", kFile,
                     "OnModuleImported", 0x3cf);
        for (uint32_t k = p->m_numModules; k > (uint32_t)(p->m_curSlot + 1); --k)
            p->m_modules[k] = p->m_modules[k - 1];
        Unk_MpModule& f = p->m_modules[cur + 1];
        f.m_id = kMpFreeSlot;
        f.m_pFirstDef = NULL;
        f.m_pFirstGroup = NULL;
        f.m_numDefs = 0;
        f.m_numGroups = 0;
        f.m_pStart = p->m_modules[cur].m_pEnd;
        f.m_pEnd = oldEnd;
    }
    p->m_loadPending = 0;
    p->m_curSlot = -1;
    sub_0bbe3d0(a, false);
}

// @func 0x008c4970 sym=_ZN17Unk_MpDefObserverD2Ev
// @func 0x008c4980 sym=_ZN17Unk_MpDefObserverD0Ev
Unk_MpDefObserver::~Unk_MpDefObserver()
{
}

// @func 0x008c4990 sym=_ZN19Unk_MpGroupObserverD2Ev
// @func 0x008c49a0 sym=_ZN19Unk_MpGroupObserverD0Ev
Unk_MpGroupObserver::~Unk_MpGroupObserver()
{
}

// @func 0x008c49b0 sym=_ZN20Unk_MpSymbolObserverD2Ev
// @func 0x008c49c0 sym=_ZN20Unk_MpSymbolObserverD0Ev
Unk_MpSymbolObserver::~Unk_MpSymbolObserver()
{
}

// @func 0x008c49d0 sym=_ZN20Unk_MpModuleObserverD2Ev
// @func 0x008c49e0 sym=_ZN20Unk_MpModuleObserverD0Ev
Unk_MpModuleObserver::~Unk_MpModuleObserver()
{
}

// @func 0x008c49f0 sym=_ZN13Unk_HashTableIj15Unk_MpModuleRefE6InsertEjRKS0_i
template Unk_HashTable<uint32_t, Unk_MpModuleRef>::Iter
Unk_HashTable<uint32_t, Unk_MpModuleRef>::Insert(uint32_t key, const Unk_MpModuleRef& value, int mode);

// @func 0x008c4b70 sym=_ZN13Unk_HashTableIjlE6InsertEjRKli
template Unk_HashTable<uint32_t, int64_t>::Iter
Unk_HashTable<uint32_t, int64_t>::Insert(uint32_t key, const int64_t& value, int mode);

// @func 0x008c4cf0 sym=_Z17Unk_MpInsertMultiIP17Unk_PartSystemDefEN13Unk_HashTableIjT_E4IterEPS4_jRKS3_i
template Unk_HashTable<uint32_t, Unk_PartSystemDef*>::Iter
Unk_MpInsertMulti<Unk_PartSystemDef*>(Unk_HashTable<uint32_t, Unk_PartSystemDef*>* t, uint32_t key,
                                      Unk_PartSystemDef* const& value, int mode);

// @func 0x008c4de0 sym=_Z17Unk_MpInsertMultiIP14Unk_MpGroupDefEN13Unk_HashTableIjT_E4IterEPS4_jRKS3_i
template Unk_HashTable<uint32_t, Unk_MpGroupDef*>::Iter
Unk_MpInsertMulti<Unk_MpGroupDef*>(Unk_HashTable<uint32_t, Unk_MpGroupDef*>* t, uint32_t key,
                                   Unk_MpGroupDef* const& value, int mode);

// @func 0x008c4ed0 sym=_ZN13Unk_HashTableIjP12Unk_MpSymbolE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, Unk_MpSymbol*>::Iter
Unk_HashTable<uint32_t, Unk_MpSymbol*>::Insert(uint32_t key, Unk_MpSymbol* const& value, int mode);
