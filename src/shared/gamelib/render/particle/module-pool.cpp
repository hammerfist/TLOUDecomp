// shared/src/gamelib/render/particle/module-pool.cpp (TU 913, 0x8c1cd0..0x8c504e, 36 functions;
// all reconstructed here).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/
// particle/module-pool.cpp' (OnSymbolImported 0x8c43b9, OnModuleImported 0x8c4872).
// Reconstruction by o55-glib-1; 0x8c1f70, 0x8c3280, 0x8c35a0 by render-86.
//
// The particle module pool: a block of the particle heap (allocator context 0x23) split into up to
// 32 module slots ('mp.m_numModules <= kMaxNumModules' [N]).  Script modules of particle data are
// loaded into a free slot; four script observers then index the imported symbols:
//   A (key 0x4fec6221, 'OnSymbolImported' [N]): effect descriptors (magic 0xde5c, version 0x14),
//     chained per slot and inserted into the multi-table m_effects (+0x98);
//   B (key 0x77589471): a second symbol kind, chained per slot, multi-table +0xe0; it stamps the
//     effects it lists with its own name;
//   C (key 0x5010ab11): table +0x128;
//   D (key 0, 'OnModuleImported' [N], slot +0x28): closes the slot when a module finishes loading.
// The pool object is a member of the particle manager (particle.cpp, TU 914; its constructor
// 0x8c1dd0 is called from 0x8c5050 and 0x8d06e0).
//
// Layout: FILE-LOCAL overlay.  Only this TU and particle.cpp (TU 914, not reconstructed) touch
// it; move it to a unk/ header when TU 914 is reconstructed.  The script observer base is the
// same per-file copy as in gesture-util.cpp / ai-process.cpp (see unk/script.h).
//
// Out-of-line header code in this TU: Unk_HashTable::Insert for three value types (0x8c49f0,
// 0x8c4b70, 0x8c4ed0) and the multi-table Insert for two (0x8c4cf0, 0x8c4de0).
//
// Per frame 0x8c35a0 collects the wanted modules (references + region tags), schedules the others
// for unload in table +0x050, unloads the expired ones (0x8c3280), merges free slots and requests
// at most one missing module.  0x8c1f70 sets the pool up.
// All names other than the [N] ones are placeholders; roles INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/hashtable.h"
#include "unk/script.h"          // Unk_ScriptModuleInfo, sub_0bbb760
#include "unk/level.h"           // sub_0bbdd90, sub_0bbe3d0 (ScriptManager::RemoveModule)
#include "unk/startup.h"         // Unk_AllocContext, sub_0c7d170, sub_0c84610
#include "unk/corelib-memory.h"  // sub_0c7ec20
#include "unk/msg.h"             // sub_0c84640 (PrintToActiveMsgOutput), ScopedTempAllocator
#include "unk/ndlib-util.h"      // GetCurrentFrameNumber
#include "unk/region.h"          // sub_07ff760, g_1647396
#include "unk/memory.h"          // HeapArena
#include "unk/render.h"          // sub_0b82420
#include "unk/particle-ngen.h"   // sub_0b7b480
#include "unk/game-object.h"     // g_16970f0, sub_08cd610
#include "../../../corelib/memory/allocator-heap.h"   // AllocatorHeap

#define MODULE_POOL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/particle/module-pool.cpp"

// ---------------------------------------------------------------------------
// Script observer base (script-manager.cpp, TU 1372); the same copy as gesture-util.cpp's.
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;   // allocator context of the module (0x23 = particle heap) [V 0x8c4486]
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// ---------------------------------------------------------------------------
// Hash tables of the pool.  The pool constructor clears buckets, dead list, bucket count and
// the initialized flag of each table [V 0x8c1df0..0x8c1e8b]; Unk_HashTable has no constructor,
// so the pool's tables use this wrapper (INFERRED).
// ---------------------------------------------------------------------------
template <typename Key, typename Value>
struct Unk_PoolTable : public Unk_HashTable<Key, Value>
{
    typedef Unk_HashTable<Key, Value> Base;
    typedef typename Base::Node Node;
    typedef typename Base::Iter Iter;

    Unk_PoolTable()
    {
        this->m_buckets = NULL;
        this->m_pDeadList = NULL;
        this->m_numBuckets = 0;
        this->m_initialized = false;
    }
    // Clear (inlined in 0x8c2dc0): an element walk with an empty body (trivial destructors),
    // relink the node pool, empty the buckets.  INFERRED helper.
    void Clear()
    {
        for (Iter it = this->Begin(); it.node != this->EndNode(); Base::Advance(it)) {
        }
        this->RelinkPool();
        memset(this->m_buckets, 0, (size_t)(int64_t)(int32_t)this->m_numBuckets * 8);
    }
};

// Multi-table: Insert never looks the key up, every insertion adds a node at the head of its
// bucket (0x8c4cf0, 0x8c4de0: same assert text as Unk_HashTable::Insert, line 0x1b4; the mode
// argument is passed (0) but not read).  INFERRED: a duplicate-key variant of the hash table.
template <typename Key, typename Value>
struct Unk_PoolMultiTable : public Unk_PoolTable<Key, Value>
{
    typedef typename Unk_PoolTable<Key, Value>::Node Node;
    typedef typename Unk_PoolTable<Key, Value>::Iter Iter;

    Iter Insert(Key key, const Value& value, int mode)
    {
        (void)mode;
        Node** b = this->BucketFor(key);
        RECON_ASSERTF(this->m_pDeadList != NULL, "m_pDeadList != NULL", UNK_HASHTABLE_H_FILE,
                      "Insert", 0x1b4, "Hash table overflow");
        Node* node = this->m_pDeadList;
        this->m_pDeadList = node->next;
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
        Iter r = { b, node };
        return r;
    }
};

// ---------------------------------------------------------------------------
// Imported symbol data (DC structures; names from the asserts where given)
// ---------------------------------------------------------------------------
// Effect descriptor (observer A).  'desc->m_magic == DC::kEffectDescMagic',
// 'desc->m_version == DC::kParticleDefVersion' [N].
struct Unk_ParticleEffectDesc
{
    uint8_t                 pad_00[0x08];
    uint64_t*               m_08;          // +0x08 [V 0x8c445f] draw record (sub_0b82420)
    uint16_t                m_magic;       // +0x10 [V][N] 0xde5c
    uint16_t                m_version;     // +0x12 [V][N] 0x14
    uint8_t                 pad_14[0x14];
    Unk_ParticleEffectDesc* m_pNext;       // +0x28 [V 0x8c44a6] next descriptor of the slot
    uint64_t                m_30;          // +0x30 [V 0x8c4463] cleared
    uint32_t                m_38;          // +0x38 [V 0x8c465e] name of the B symbol listing it
    uint32_t                m_moduleId;    // +0x3c [V 0x8c4456, 0x8c419e]
    uint8_t                 pad_40[0x20];
    float                   m_60;          // +0x60 [V 0x8c4425]
    uint8_t                 pad_64[0x12c];
    float                   m_190;         // +0x190 [V 0x8c441b]
    uint8_t                 pad_194[4];
    uint16_t                m_198;         // +0x198 [V 0x8c446f]
    uint8_t                 pad_19a[0x16];
    uint64_t                m_1b0;         // +0x1b0 [V 0x8c447b] cleared when m_198 == 5
};

// Symbol of observer B (type 0x77589471).
struct Unk_ParticleSymbolB
{
    uint8_t              pad_00[0x0c];
    uint32_t             m_moduleId;   // +0x0c [V 0x8c4690, 0x8c427e]
    uint32_t             m_count;      // +0x10 [V 0x8c45bb] entries of m_pIds
    uint8_t              pad_14[0x1c];
    Unk_ParticleSymbolB* m_pNext;      // +0x30 [V 0x8c4566] next symbol of the slot
    const uint32_t*      m_pIds;       // +0x38 [V 0x8c45d0] effect names
};

// Symbol of observer C (type 0x5010ab11): only stored.  [V 0x8c46c4]
struct Unk_ParticleSymbolC;

// Module slot (0x30 bytes, 33 of them at pool+0x208).  [V 0x8c3fd0, 0x8c46e0]
struct Unk_ModulePoolSlot
{
    uint32_t                m_moduleId;     // +0x00 -1 = free
    uint32_t                pad_04;
    Unk_ParticleEffectDesc* m_pEffects;     // +0x08 first effect descriptor
    Unk_ParticleSymbolB*    m_pSymbolsB;    // +0x10 first B symbol
    int32_t                 m_numEffects;   // +0x18
    int32_t                 m_numSymbolsB;  // +0x1c
    uint8_t*                m_pStart;       // +0x20 memory range of the slot
    uint8_t*                m_pEnd;         // +0x28
};

// Reference-counted module (value of table +0x08).  [V 0x8c2fd0, 0x8c3070, 0x8c4b0f]
struct Unk_ModuleRef
{
    uint32_t m_moduleId;   // +0x00
    int32_t  m_refCount;   // +0x04
};

class ModulePool;

class Unk_ModulePoolObserverA : public Unk_ScriptObserver
{
public:
    Unk_ModulePoolObserverA(ModulePool* pPool);
    virtual ~Unk_ModulePoolObserverA();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);   // 'OnSymbolImported' [N]
    ModulePool* m_pPool;   // +0x30
};
class Unk_ModulePoolObserverB : public Unk_ScriptObserver
{
public:
    Unk_ModulePoolObserverB(ModulePool* pPool);
    virtual ~Unk_ModulePoolObserverB();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};
class Unk_ModulePoolObserverC : public Unk_ScriptObserver
{
public:
    Unk_ModulePoolObserverC(ModulePool* pPool);
    virtual ~Unk_ModulePoolObserverC();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    ModulePool* m_pPool;   // +0x30
};
class Unk_ModulePoolObserverD : public Unk_ScriptObserver
{
public:
    Unk_ModulePoolObserverD(ModulePool* pPool);
    virtual ~Unk_ModulePoolObserverD();
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);   // 'OnModuleImported' [N]
    ModulePool* m_pPool;   // +0x30
};

// The pool (0x960 bytes).  Class name from the message 'ModulePool size = %u / %d' (0x8c35a0)
// and the file name [N]; members [V] by offset, roles INFERRED.
class ModulePool
{
public:
    ModulePool();
    void sub_08c2dc0();
    void sub_08c2ed0(bool print);
    bool sub_08c2f90(uint32_t moduleId) const;
    void sub_08c2fd0(uint32_t moduleId);
    void sub_08c3070(uint32_t moduleId);
    bool sub_08c3120(uint32_t moduleId) const;
    bool sub_08c3190(uint32_t moduleId);
    bool sub_08c3fd0();
    Unk_ParticleEffectDesc* sub_08c4120(uint32_t name) const;
    Unk_ParticleSymbolB*    sub_08c4200(uint32_t name) const;
    Unk_ParticleSymbolC*    sub_08c42e0(uint32_t name) const;

    uint32_t                                          m_000;         // +0x000 [V 0x8c493e] cleared
    Unk_PoolTable<uint32_t, Unk_ModuleRef>            m_moduleRefs;  // +0x008
    Unk_PoolTable<uint32_t, void*>                    m_050;         // +0x050 keyed by module id; only
                                                                     //   looked up here (value type UNRESOLVED)
    Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*> m_effects; // +0x098
    Unk_PoolMultiTable<uint32_t, Unk_ParticleSymbolB*> m_symbolsB;   // +0x0e0
    Unk_PoolTable<uint32_t, Unk_ParticleSymbolC*>     m_symbolsC;    // +0x128
    Unk_PoolTable<uint32_t, int64_t>                  m_170;         // +0x170 one of +0x170 / +0x1b8 holds
    Unk_PoolTable<uint32_t, int64_t>                  m_1b8;         // +0x1b8   frame numbers (0x8c3d70); types INFERRED
    uint32_t                                          m_200;         // +0x200 [V 0x8c2eab]
    uint32_t                                          pad_204;
    Unk_ModulePoolSlot                                m_slots[33];   // +0x208
    uint32_t                                          m_numModules;  // +0x838 [N 'mp.m_numModules']
    uint8_t                                           pad_83c[0x14];
    Unk_ParticleEffectDesc*                           m_pLastEffect;   // +0x850 [V 0x8c448d]
    Unk_ParticleSymbolB*                              m_pLastSymbolB;  // +0x858 [V 0x8c454f]
    uint8_t                                           pad_860[0x18];
    int32_t                                           m_curSlot;     // +0x878 slot being loaded, -1 none
    uint32_t                                          pad_87c;
    Unk_ModulePoolObserverA                           m_observerA;   // +0x880
    Unk_ModulePoolObserverB                           m_observerB;   // +0x8b8
    Unk_ModulePoolObserverC                           m_observerC;   // +0x8f0
    Unk_ModulePoolObserverD                           m_observerD;   // +0x928
};

// ---------------------------------------------------------------------------

// ---- render-86: helpers of sub_08c1f70, sub_08c3280 and sub_08c35a0 (INFERRED) ----
enum { kMpNumSymbolsB = 900 };   // nodes of m_symbolsB; printed as the 'ModulePool size' limit [V]

// Members the layouts above leave as padding, by byte offset.
template <typename T>
static inline T& MpAt(void* p, uint32_t off) { return *(T*)((uint8_t*)p + off); }
// Key of an effect in m_effects [V 0x8c32b0] and of a B symbol in m_symbolsB [V 0x8c3460].
static inline uint32_t MpEffectName(Unk_ParticleEffectDesc* d) { return MpAt<uint32_t>(d, 0x20); }
static inline uint32_t MpSymbolBName(Unk_ParticleSymbolB* s) { return MpAt<uint32_t>(s, 0x08); }

// Table +0x050 maps a module id to the frame number at which the module became unwanted: its
// entries are inserted through 0x8c4b70 (int64 values) [V 0x8c3d70].
typedef Unk_PoolTable<uint32_t, int64_t> MpFrameTable;
static inline MpFrameTable& MpUnloadTable(ModulePool* p) { return (MpFrameTable&)p->m_050; }

// Slot index of a loaded module, m_numModules when none.
static inline uint32_t MpFindSlot(const ModulePool* p, uint32_t moduleId)
{
    uint32_t i;
    for (i = 0; i < p->m_numModules; ++i)
        if (p->m_slots[i].m_moduleId == moduleId)
            break;
    return i;
}

// @func 0x008c1cd0 sym=_ZN23Unk_ModulePoolObserverAC2EP10ModulePool
Unk_ModulePoolObserverA::Unk_ModulePoolObserverA(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x4fec6221), m_pPool(pPool)
{
}

// @func 0x008c1d10 sym=_ZN23Unk_ModulePoolObserverBC2EP10ModulePool
Unk_ModulePoolObserverB::Unk_ModulePoolObserverB(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x77589471), m_pPool(pPool)
{
}

// @func 0x008c1d50 sym=_ZN23Unk_ModulePoolObserverCC2EP10ModulePool
Unk_ModulePoolObserverC::Unk_ModulePoolObserverC(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0x5010ab11), m_pPool(pPool)
{
}

// @func 0x008c1d90 sym=_ZN23Unk_ModulePoolObserverDC2EP10ModulePool
Unk_ModulePoolObserverD::Unk_ModulePoolObserverD(ModulePool* pPool)
    : Unk_ScriptObserver("", 0, "", 0), m_pPool(pPool)
{
}

// @func 0x008c1dd0
ModulePool::ModulePool()
    : m_observerA(this), m_observerB(this), m_observerC(this), m_observerD(this)
{
}

// @func 0x008c1f70
// INFERRED: initialisation (caller 0x8c5200, particle.cpp).  Allocates the tables, opens the whole
// block of the particle heap as one free slot (and allows SetHeapCurrent on its arena), registers
// the observers, loads the base module 0x25795a01 once and removes it again, then resets the
// references.  Not touched: the tables +0x170 and +0x1b8, the counts of slot 0, m_pLastSymbolB.
void sub_08c1f70(ModulePool* p)
{
    p->m_moduleRefs.Init(0x20, "", 0, "");
    p->m_050.Init(0x20, "", 0, "");
    p->m_effects.Init(0xb00, "", 0, "");
    p->m_symbolsB.Init(kMpNumSymbolsB, "", 0, "");
    p->m_symbolsC.Init(0x20, "", 0, "");
    p->m_000 = 0;

    Unk_AllocContext heapCtx = { 0x23 };
    HeapArena* pArena = ((AllocatorHeap*)sub_0c7d170(&heapCtx))->sub_0c7ebb0();
    pArena->field_18 |= 2;   // 'IsExternalModificationAllowed()' [N heaparena.h]
    uint8_t* const pStart = pArena->field_10;
    MpAt<uint8_t*>(p, 0x840) = pStart;
    uint8_t* const pEnd = pStart + pArena->field_18_size;
    MpAt<uint8_t*>(p, 0x848) = pEnd;
    p->m_numModules = 0;
    Unk_ModulePoolSlot& slot = p->m_slots[0];
    slot.m_moduleId = 0xffffffffu;
    slot.m_pEffects = NULL;
    slot.m_pSymbolsB = NULL;
    slot.m_pStart = pStart;
    slot.m_pEnd = pEnd;
    p->m_pLastEffect = NULL;

    sub_0bba720(&p->m_observerA);
    sub_0bba720(&p->m_observerB);
    sub_0bba720(&p->m_observerC);
    sub_0bba720(&p->m_observerD);
    p->m_curSlot = (int32_t)p->m_numModules;

    Unk_AllocContext ctx = { 0x23 };
    sub_0bbdc50(0x25795a01, &ctx);
    sub_0bbe3d0(0x25795a01, false);
    sub_0bc1770();
    p->sub_08c2dc0();   // inlined [V 0x8c2ccd..0x8c2dac]
}

// @func 0x008c2dc0
// Reset the module reference table to the single entry 0x25795a01 (count 1).
void ModulePool::sub_08c2dc0()
{
    m_moduleRefs.Clear();
    Unk_ModuleRef ref;
    ref.m_moduleId = 0x25795a01;
    ref.m_refCount = 1;
    m_moduleRefs.Insert(0x25795a01, ref, 0);
    m_200 = 0;
}

// @func 0x008c2ed0
// Debug listing of the slots.  The name argument is the literal "" for a used slot (the image
// passes the empty string; a name lookup is not compiled in).
void ModulePool::sub_08c2ed0(bool print)
{
    if (!print)
        return;
    sub_0c84610(2);
    sub_0c84640("%sModules loaded:\n", "");
    for (uint32_t i = 0; i < m_numModules + 1; ++i) {
        const Unk_ModulePoolSlot& slot = m_slots[i];
        sub_0c84640("%sName: %40s Start: %010llX End: %010llX Size: %8X\n", "",
                    slot.m_moduleId == 0xffffffffu ? "<<< Empty >>>" : "", slot.m_pStart,
                    slot.m_pEnd, slot.m_pEnd - slot.m_pStart);
    }
}

// @func 0x008c2f90
// A slot holds the module.
bool ModulePool::sub_08c2f90(uint32_t moduleId) const
{
    uint32_t i;
    for (i = 0; i < m_numModules; ++i)
        if (m_slots[i].m_moduleId == moduleId)
            break;
    return i != m_numModules;
}

// @func 0x008c2fd0
// Add a reference to a module: count up when known, otherwise insert it with count 1 if the
// script manager knows the module.
void ModulePool::sub_08c2fd0(uint32_t moduleId)
{
    Unk_PoolTable<uint32_t, Unk_ModuleRef>::Iter it = m_moduleRefs.Find(moduleId);
    if (it.node != m_moduleRefs.EndNode()) {
        ++it.node->value.m_refCount;
    } else if (sub_0bbb760(moduleId)) {
        Unk_ModuleRef ref;
        ref.m_moduleId = moduleId;
        ref.m_refCount = 1;
        m_moduleRefs.Insert(moduleId, ref, 0);
    }
}

// @func 0x008c3070
// Drop a reference; the entry is erased when the count reaches zero.
void ModulePool::sub_08c3070(uint32_t moduleId)
{
    Unk_PoolTable<uint32_t, Unk_ModuleRef>::Iter it = m_moduleRefs.Find(moduleId);
    if (it.node != m_moduleRefs.EndNode()) {
        if (--it.node->value.m_refCount == 0)
            m_moduleRefs.Erase(it);
    }
}

// @func 0x008c3120
// The module is referenced.
bool ModulePool::sub_08c3120(uint32_t moduleId) const
{
    return m_moduleRefs.Find(moduleId).node != m_moduleRefs.EndNode();
}

// @func 0x008c3190
// Pick the first free slot that holds the module file plus 0x80 bytes, bind the particle heap
// (context 0x23) to the slot's memory and request the module into it.
bool ModulePool::sub_08c3190(uint32_t moduleId)
{
    Unk_ScriptModuleInfo* pInfo = sub_0bbb760(moduleId);
    if (!pInfo)
        return false;
    uint64_t size = pInfo->m_fileSize;
    m_curSlot = -1;
    for (uint32_t i = 0; i < m_numModules + 1; ++i) {
        if (m_slots[i].m_moduleId == 0xffffffffu &&
            size + 0x80 <= (uint64_t)(m_slots[i].m_pEnd - m_slots[i].m_pStart)) {
            m_curSlot = i;
            break;
        }
    }
    if (m_curSlot < 0)
        return false;
    Unk_ModulePoolSlot& slot = m_slots[m_curSlot];
    uint64_t slotSize = slot.m_pEnd - slot.m_pStart;
    Unk_AllocContext ctx = { 0x23 };
    sub_0c7ec20(sub_0c7d170(&ctx), slot.m_pStart, slotSize);
    Unk_AllocContext loadCtx = { 0x23 };
    sub_0bbdd90(moduleId, &loadCtx);
    return true;
}

// Next node with the same key in a multi-table, or the end node.  INFERRED helper (same walk as
// Unk_NextSameKey below; here the image has no NULL test of the start node).
template <typename Table>
static inline typename Table::Node* MpNextSameKey(const Table& table, typename Table::Node* n,
                                                  uint32_t key)
{
    for (n = n->next; n; n = n->next)
        if (n->key == key)
            return n;
    return table.EndNode();
}

// @func 0x008c3280
// INFERRED: unload the symbols of a slot and free the slot (its memory range is kept).  Of the
// entries with the name of an effect, the one of this module leaves m_effects; the first
// remaining effect of that name takes over the B-symbol name +0x38.  The draw record of every
// effect is freed.
void sub_08c3280(ModulePool* p, Unk_ModulePoolSlot* pSlot)
{
    typedef Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*> EffectTable;
    typedef Unk_PoolMultiTable<uint32_t, Unk_ParticleSymbolB*>    SymbolBTable;

    for (Unk_ParticleEffectDesc* d = pSlot->m_pEffects; d; d = d->m_pNext) {
        EffectTable::Iter it = p->m_effects.Find(MpEffectName(d));
        while (it.node != p->m_effects.EndNode()) {
            if (it.node->value->m_moduleId == pSlot->m_moduleId) {
                p->m_effects.Erase(it);
                EffectTable::Iter other = p->m_effects.Find(MpEffectName(d));
                if (other.node != p->m_effects.EndNode())
                    other.node->value->m_38 = d->m_38;
                break;
            }
            it.node = MpNextSameKey(p->m_effects, it.node, MpEffectName(d));
        }
        sub_0b82460(d->m_08);
        d->m_08 = NULL;
    }
    for (Unk_ParticleSymbolB* s = pSlot->m_pSymbolsB; s; s = s->m_pNext) {
        SymbolBTable::Iter it = p->m_symbolsB.Find(MpSymbolBName(s));
        while (it.node != p->m_symbolsB.EndNode()) {
            if (it.node->value->m_moduleId == pSlot->m_moduleId) {
                p->m_symbolsB.Erase(it);
                break;
            }
            it.node = MpNextSameKey(p->m_symbolsB, it.node, MpSymbolBName(s));
        }
    }
    pSlot->m_moduleId = 0xffffffffu;
    pSlot->m_pEffects = NULL;
    pSlot->m_pSymbolsB = NULL;
    pSlot->m_numEffects = 0;
    pSlot->m_numSymbolsB = 0;
}

// @func 0x008c35a0
// INFERRED: per-frame update (callers 0x8cc530, 0x8cfe30; prototype of unk/particle-ngen.h).
// a = array of b pointers to game views; the position is at +0x230 of the object at view +0x08.
// Wanted modules = the referenced ones plus the tags 0xedcb503e of the regions of kind 0x89335b6e
// within 0.1 of each position.  Wanted modules leave table +0x050 (module id -> frame it became
// unwanted); loaded unwanted ones enter it with the current frame number; entries whose stamp
// passes the test against the counter are unloaded.  Unless a load is pending (m_000 == 1) or
// noLoad is set, free slots are merged and the first wanted module that is not loaded and can be
// requested is requested.  Returns whether a module entered table +0x050.
bool sub_08c35a0(void* pModules, void* a, uint32_t b, Unk_JobHandle* pCounter, bool noLoad)
{
    typedef Unk_PoolTable<uint32_t, uint32_t>      WantedTable;
    typedef Unk_PoolTable<uint32_t, Unk_ModuleRef> RefTable;

    ModulePool* const p = (ModulePool*)pModules;
    const uint8_t* const pDebug = sub_08d01a0();
    ScopedTempAllocator tempAlloc("", 0, "");
    if (pDebug[0x5d]) {
        int32_t numFree = 0;
        for (Unk_HashTable<uint32_t, Unk_ParticleSymbolB*>::Node* n = p->m_symbolsB.m_pDeadList; n;
             n = n->next)
            ++numFree;
        sub_0c84610(2);
        sub_0c84640("ModulePool size = %u / %d\n", p->m_symbolsB.m_numNodes - numFree, kMpNumSymbolsB);
    }

    WantedTable wanted;
    wanted.Init(0x20, "", 0, "");
    for (RefTable::Iter it = p->m_moduleRefs.Begin(); it.node != p->m_moduleRefs.EndNode();
         RefTable::Advance(it))
        wanted.Insert(it.node->value.m_moduleId, it.node->value.m_moduleId, 0);

    const uint8_t* const* const ppViews = (const uint8_t* const*)a;
    for (uint32_t i = 0; i != b; ++i) {
        const Unk_ParamEntry* tags[0x20];
        const uint8_t* const pObject = *(const uint8_t* const*)(ppViews[i] + 0x08);
        int n = sub_07ff760(g_1647396, tags, 0x20, (const Unk_Vec4*)(pObject + 0x230), 0x89335b6e,
                            0xedcb503e, 0.1f);
        for (const Unk_ParamEntry** ppTag = tags; n != 0; --n, ++ppTag) {
            const uint32_t id = (*ppTag)->m_value.sid;
            wanted.Insert(id, id, 0);
        }
    }

    // Wanted modules are no longer scheduled for unload.
    MpFrameTable& unload = MpUnloadTable(p);
    for (MpFrameTable::Iter it = unload.Begin(); it.node != unload.EndNode();) {
        if (wanted.Find(it.node->key).node == wanted.EndNode()) {
            MpFrameTable::Advance(it);
            continue;
        }
        MpFrameTable::Iter next = it;
        MpFrameTable::Advance(next);
        unload.Erase(it);
        it = next;
    }

    bool changed = false;
    for (uint32_t i = 0; i < p->m_numModules; ++i) {
        const Unk_ModulePoolSlot& slot = p->m_slots[i];
        if (slot.m_moduleId == 0xffffffffu)
            continue;
        if (wanted.Find(slot.m_moduleId).node != wanted.EndNode())
            continue;
        if (unload.Find(slot.m_moduleId).node != unload.EndNode())
            continue;
        const uint32_t id = slot.m_moduleId;
        unload.Insert(id, GetCurrentFrameNumber(), 0);
        changed = true;
    }

    for (MpFrameTable::Iter it = unload.Begin(); it.node != unload.EndNode();) {
        // UNRESOLVED: signed test 'counter value > -stamp' [V 0x8c3e27..0x8c3e34]; the stamp is a
        // frame number, so the counter is expected to run negative, and why is not visible here.
        if ((int64_t)pCounter->field_20 > -it.node->value) {
            MpFrameTable::Advance(it);
            continue;
        }
        const uint32_t slot = MpFindSlot(p, it.node->key);
        if (slot != p->m_numModules)
            sub_08c3280(p, &p->m_slots[slot]);
        MpFrameTable::Iter next = it;
        MpFrameTable::Advance(next);
        unload.Erase(it);
        it = next;
    }

    // Cleared here only; role UNRESOLVED.
    MpAt<uint64_t>(p, 0x860) = 0;
    MpAt<uint64_t>(p, 0x868) = 0;
    MpAt<uint64_t>(p, 0x870) = 0;

    if (p->m_000 != 1 && !noLoad) {
        p->sub_08c3fd0();
        for (WantedTable::Iter it = wanted.Begin(); it.node != wanted.EndNode();
             WantedTable::Advance(it)) {
            const uint32_t id = it.node->value;
            if (MpFindSlot(p, id) == p->m_numModules && p->sub_08c3190(id)) {
                p->m_000 = 1;
                break;
            }
        }
    }
    return changed;
}

// @func 0x008c3fd0
// Merge the first run of adjacent free slots into one and close the gap.  Always true.
bool ModulePool::sub_08c3fd0()
{
    uint32_t i;
    for (i = 0; i < m_numModules; ++i)
        if (m_slots[i].m_moduleId == 0xffffffffu && m_slots[i + 1].m_moduleId == 0xffffffffu)
            break;
    if (i == m_numModules)
        return true;
    uint32_t dst = i + 1;
    if (m_slots[dst].m_moduleId != 0xffffffffu)
        return true;
    uint32_t src = i + 2;
    while (src < m_numModules + 1 && m_slots[src].m_moduleId == 0xffffffffu)
        ++src;
    Unk_ModulePoolSlot& slot = m_slots[i];
    slot.m_pEffects = NULL;
    slot.m_pSymbolsB = NULL;
    slot.m_numEffects = 0;
    slot.m_numSymbolsB = 0;
    slot.m_pEnd = m_slots[src - 1].m_pEnd;
    uint32_t removed = src - i - 1;
    for (; dst <= m_numModules - removed; ++dst, ++src)
        m_slots[dst] = m_slots[src];
    m_numModules -= removed;
    return true;
}

// @func 0x008c4120
// Effect descriptor by name, NULL when unknown or when its module is in table +0x50.
Unk_ParticleEffectDesc* ModulePool::sub_08c4120(uint32_t name) const
{
    Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*>::Iter it = m_effects.Find(name);
    if (it.node == m_effects.EndNode())
        return NULL;
    Unk_ParticleEffectDesc* pDesc = it.node->value;
    if (!pDesc)
        return NULL;
    if (m_050.Find(pDesc->m_moduleId).node != m_050.EndNode())
        return NULL;
    return pDesc;
}

// @func 0x008c4200
// Same for the B symbols.
Unk_ParticleSymbolB* ModulePool::sub_08c4200(uint32_t name) const
{
    Unk_PoolMultiTable<uint32_t, Unk_ParticleSymbolB*>::Iter it = m_symbolsB.Find(name);
    if (it.node == m_symbolsB.EndNode())
        return NULL;
    Unk_ParticleSymbolB* pSym = it.node->value;
    if (!pSym)
        return NULL;
    if (m_050.Find(pSym->m_moduleId).node != m_050.EndNode())
        return NULL;
    return pSym;
}

// @func 0x008c42e0
// C symbol by name, NULL when unknown.
Unk_ParticleSymbolC* ModulePool::sub_08c42e0(uint32_t name) const
{
    Unk_PoolTable<uint32_t, Unk_ParticleSymbolC*>::Iter it = m_symbolsC.Find(name);
    if (it.node == m_symbolsC.EndNode())
        return NULL;
    return it.node->value;
}

// @func 0x008c4350
// OnSymbolImported [N]: check and prepare an imported effect descriptor (d), chain it into the
// slot being loaded and index it by name (b).  Symbols not imported into the particle heap
// only set the particle manager's flag.
void Unk_ModulePoolObserverA::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                    Unk_ScriptObserverArg arg)
{
    Unk_ParticleEffectDesc* desc = (Unk_ParticleEffectDesc*)d;
    ModulePool* pPool = m_pPool;
    RECON_ASSERTF(desc->m_version == 0x14, "desc->m_version == DC::kParticleDefVersion",
                  MODULE_POOL_FILE, "OnSymbolImported", 0x32b,
                  "You are running with the wrong particle data. Executable Version %d, Data Version %d",
                  0x14, desc->m_version);
    RECON_ASSERT(desc->m_magic == 0xde5c, "desc->m_magic == DC::kEffectDescMagic", MODULE_POOL_FILE,
                 "OnSymbolImported", 0x32c);
    if (desc->m_190 <= 0.0f) {
        float t = sub_0b7b480(desc, desc->m_60);
        if (t != 0.0f) {
            const float kMin = 0.0033333334f;   // [V mem_ro 0x113cc04]
            desc->m_190 = kMin > t ? kMin : t;
        }
    }
    desc->m_moduleId = a;
    desc->m_08 = sub_0b82420();
    desc->m_30 = 0;
    if (desc->m_198 == 5)
        desc->m_1b0 = 0;
    if (arg.m_value == 0x23) {
        Unk_ParticleEffectDesc* pLast = pPool->m_pLastEffect;
        if (pLast) {
            pLast->m_pNext = desc;
            ++pPool->m_slots[pPool->m_curSlot].m_numEffects;
        } else {
            Unk_ModulePoolSlot& slot = pPool->m_slots[pPool->m_curSlot];
            slot.m_moduleId = a;
            slot.m_pEffects = desc;
            slot.m_numEffects = 1;
        }
        pPool->m_pLastEffect = desc;
        pPool->m_effects.Insert(b, desc, 0);
    } else {
        sub_08cd610(g_16970f0, false);
    }
}

// Next node with the same key in a multi-table, or the end node.  INFERRED helper (inlined in
// 0x8c4520).
template <typename Table>
static inline typename Table::Node* Unk_NextSameKey(const Table& table, typename Table::Node* n,
                                                     uint32_t key)
{
    if (n) {
        for (n = n->next; n; n = n->next)
            if (n->key == key)
                return n;
    }
    return table.EndNode();
}

// @func 0x008c4520
// B symbol (d) imported: chain it into the slot being loaded, index it by name (b) and stamp
// every effect it lists with that name; always record the module (a) in the symbol.
void Unk_ModulePoolObserverB::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                    Unk_ScriptObserverArg arg)
{
    Unk_ParticleSymbolB* sym = (Unk_ParticleSymbolB*)d;
    if (arg.m_value == 0x23) {
        ModulePool* pPool = m_pPool;
        Unk_ParticleSymbolB* pLast = pPool->m_pLastSymbolB;
        if (pLast) {
            pLast->m_pNext = sym;
            ++pPool->m_slots[pPool->m_curSlot].m_numSymbolsB;
        } else {
            Unk_ModulePoolSlot& slot = pPool->m_slots[pPool->m_curSlot];
            slot.m_moduleId = a;
            slot.m_pSymbolsB = sym;
            slot.m_numSymbolsB = 1;
        }
        pPool->m_pLastSymbolB = sym;
        pPool->m_symbolsB.Insert(b, sym, 0);
        for (uint32_t i = 0; i < sym->m_count; ++i) {
            uint32_t id = sym->m_pIds[i];
            typedef Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*> EffectTable;
            EffectTable::Node* n = pPool->m_effects.Find(id).node;
            while (n != pPool->m_effects.EndNode()) {
                n->value->m_38 = b;
                n = Unk_NextSameKey(pPool->m_effects, n, id);
            }
        }
    }
    sym->m_moduleId = a;
}

// @func 0x008c46b0
// C symbol (d) imported: index it by name (b).
void Unk_ModulePoolObserverC::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                    Unk_ScriptObserverArg arg)
{
    m_pPool->m_symbolsC.Insert(b, (Unk_ParticleSymbolC*)d, 0);
}

// @func 0x008c46e0
// OnModuleImported [N]: a module finished loading into the slot.  The particle heap's current
// pointer (16-aligned) becomes the slot's end; the rest of the old range becomes a new free
// slot unless the next slot already starts there.  Then the script manager drops its copy of
// the module (RemoveModule).
void Unk_ModulePoolObserverD::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    if (arg.m_value != 0x23)
        return;
    ModulePool* pPool = m_pPool;
    pPool->m_pLastEffect = NULL;
    pPool->m_pLastSymbolB = NULL;
    Unk_AllocContext ctx = { 0x23 };
    HeapArena* pArena = ((AllocatorHeap*)sub_0c7d170(&ctx))->sub_0c7ebb0();
    U8* const newCurrent = (U8*)(((uintptr_t)pArena->m_pTop + 15) & ~(uintptr_t)15);
    // Inlined HeapArena::SetHeapCurrent (heaparena.h lines 0xab, 0xac).
    RECON_ASSERTF((pArena->field_18 & 2) != 0, "IsExternalModificationAllowed()",
                  ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xab,
                  "You may not call SetHeapCurrent() on a HeapArena that has not been flagged to "
                  "allow external modification!");
    RECON_ASSERT(pArena->field_10 <= newCurrent && newCurrent <= pArena->field_08 &&
                     pArena->field_08 <= pArena->field_10 + pArena->field_18_size,
                 "m_pMemory <= newCurrent && newCurrent <= m_pStack && m_pStack <= m_pMemory + m_info.m_size",
                 ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xac);
    pArena->m_pTop = newCurrent;

    Unk_ModulePoolSlot& cur = pPool->m_slots[pPool->m_curSlot];
    uint8_t* oldEnd = cur.m_pEnd;
    cur.m_moduleId = a;
    cur.m_pEnd = newCurrent;
    int32_t idx = pPool->m_curSlot;
    if (idx == (int32_t)pPool->m_numModules ||
        pPool->m_slots[idx].m_pEnd != pPool->m_slots[idx + 1].m_pStart) {
        ++pPool->m_numModules;
        RECON_ASSERT(pPool->m_numModules <= 32, "mp.m_numModules <= kMaxNumModules", MODULE_POOL_FILE,
                     "OnModuleImported", 0x3cf);
        for (uint32_t i = pPool->m_numModules; i > (uint32_t)(pPool->m_curSlot + 1); --i)
            pPool->m_slots[i] = pPool->m_slots[i - 1];
        Unk_ModulePoolSlot& gap = pPool->m_slots[idx + 1];
        gap.m_moduleId = 0xffffffffu;
        gap.m_pEffects = NULL;
        gap.m_pSymbolsB = NULL;
        gap.m_numEffects = 0;
        gap.m_numSymbolsB = 0;
        gap.m_pStart = pPool->m_slots[idx].m_pEnd;
        gap.m_pEnd = oldEnd;
    }
    pPool->m_000 = 0;
    pPool->m_curSlot = -1;
    sub_0bbe3d0(a, false);
}

// @func 0x008c4970 sym=_ZN23Unk_ModulePoolObserverAD2Ev
// @func 0x008c4980 sym=_ZN23Unk_ModulePoolObserverAD0Ev
Unk_ModulePoolObserverA::~Unk_ModulePoolObserverA()
{
}

// @func 0x008c4990 sym=_ZN23Unk_ModulePoolObserverBD2Ev
// @func 0x008c49a0 sym=_ZN23Unk_ModulePoolObserverBD0Ev
Unk_ModulePoolObserverB::~Unk_ModulePoolObserverB()
{
}

// @func 0x008c49b0 sym=_ZN23Unk_ModulePoolObserverCD2Ev
// @func 0x008c49c0 sym=_ZN23Unk_ModulePoolObserverCD0Ev
Unk_ModulePoolObserverC::~Unk_ModulePoolObserverC()
{
}

// @func 0x008c49d0 sym=_ZN23Unk_ModulePoolObserverDD2Ev
// @func 0x008c49e0 sym=_ZN23Unk_ModulePoolObserverDD0Ev
Unk_ModulePoolObserverD::~Unk_ModulePoolObserverD()
{
}

// Out-of-line hash-table code (corelib/containers/hashtable.h, see unk/hashtable.h).

// @func 0x008c49f0 sym=_ZN13Unk_HashTableIj13Unk_ModuleRefE6InsertEjRKS0_i
template Unk_HashTable<uint32_t, Unk_ModuleRef>::Iter
Unk_HashTable<uint32_t, Unk_ModuleRef>::Insert(uint32_t key, const Unk_ModuleRef& value, int mode);

// @func 0x008c4b70 sym=_ZN13Unk_HashTableIjlE6InsertEjRKli
template Unk_HashTable<uint32_t, int64_t>::Iter
Unk_HashTable<uint32_t, int64_t>::Insert(uint32_t key, const int64_t& value, int mode);

// @func 0x008c4cf0 sym=_ZN18Unk_PoolMultiTableIjP22Unk_ParticleEffectDescE6InsertEjRKS1_i
template Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*>::Iter
Unk_PoolMultiTable<uint32_t, Unk_ParticleEffectDesc*>::Insert(uint32_t key,
                                                              Unk_ParticleEffectDesc* const& value,
                                                              int mode);

// @func 0x008c4de0 sym=_ZN18Unk_PoolMultiTableIjP19Unk_ParticleSymbolBE6InsertEjRKS1_i
template Unk_PoolMultiTable<uint32_t, Unk_ParticleSymbolB*>::Iter
Unk_PoolMultiTable<uint32_t, Unk_ParticleSymbolB*>::Insert(uint32_t key,
                                                           Unk_ParticleSymbolB* const& value,
                                                           int mode);

// @func 0x008c4ed0 sym=_ZN13Unk_HashTableIjP19Unk_ParticleSymbolCE6InsertEjRKS1_i
template Unk_HashTable<uint32_t, Unk_ParticleSymbolC*>::Iter
Unk_HashTable<uint32_t, Unk_ParticleSymbolC*>::Insert(uint32_t key, Unk_ParticleSymbolC* const& value,
                                                       int mode);
