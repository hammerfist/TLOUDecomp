// level-mgr.cpp
//
// TU 776, 54 functions, 0x79eea0 .. 0x7a36fe.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level-mgr.cpp
//
// The level manager (one object, pointer g_1524a70.field_48) owns:
//  * the level definition table: m_pLevelDefs [N] (LevelDef records, 0x80 bytes,
//    filled from "<root>/<prefix>pak<N>.txt" by LoadLevelDefs) and a pointer array
//    sorted by name id (binary search sub_079f7c0 / sub_079f820, GetLevelDef adds
//    definitions for levels missing from the text file);
//  * a pool of Level objects (0x480 bytes) with a 512-bit used mask; a Level is a
//    "level" (kind 1) or an "actor" pack (kind 2) and sits in the loaded-level or
//    loaded-actor list (ListArray [N] at +0x48 / +0x58) once it has been started;
//  * the load requests: every frame the want-load registry (load-registry.cpp) is
//    compared with the pool (sub_07a0cb0) into todo lists (unload / wait unload /
//    load / load actor / change display, printed by sub_07a1e60), which sub_07a17e0
//    executes; one Level at a time is "the loading level" (+0x85150) and gets the
//    per-frame streaming budget (sub_07a24a0);
//  * per-level background data blocks (AllocBackgroundData / FreeBackgroundData).
//
// Offsets this file needs beyond unk/level.h's Unk_LevelMgr / Level are accessed
// through the raw helpers below; the layout is listed in the report for level.h.
#include <stdio.h>
#include <stdlib.h>
#include <x86intrin.h>
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"
#include "unk/memory.h"
#include "unk/state-script.h"
#include "../../corelib/memory/allocator-heap.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level-mgr.cpp";

// Placement new (the toolchain setup has no <new>); used for constructor calls on
// memory the code manages itself.
inline void* operator new(size_t, void* p) throw() { return p; }

// ---------------------------------------------------------------------------
// Types used only here.
// ---------------------------------------------------------------------------

// ListArray [N: '.\corelib/containers/list-array.h', 'ListArray: m_size(%u) met or
// exceeded m_allocSize(%u)', 'm_size < m_allocSize', 'PushBack'].
template <class T>
struct ListArray
{
    U32 m_size;        // +0x00 [N]
    U32 m_allocSize;   // +0x04 [N]
    T*  m_pData;       // +0x08

    void PushBack(const T& v)
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", ".\\corelib/containers/list-array.h",
                      "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size,
                      m_allocSize);
        m_pData[m_size] = v;
        m_size++;
    }
};

// Want-load entry with the pool slot of a matching Level (-1: none).  0x20 bytes.
struct Unk_LevelWant
{
    WantLoadInfo m_info;   // +0x00
    I16          m_slot;   // +0x18 [V] Level +0x118 of the loaded level, -1
    U8           pad_1a[6];
};

// Todo record: the level (NULL for loads) and the want entry.  0x20 bytes.
struct Unk_LevelTodoRec
{
    Level*       m_pLevel;   // +0x00
    WantLoadInfo m_info;     // +0x08
};

// Todo lists (labels from the dump sub_07a1e60).
struct Unk_LevelTodo
{
    ListArray<Level*>           m_unload;          // +0x00 'unload: '
    ListArray<Level*>           m_waitUnload;      // +0x10 'wait unload: '
    ListArray<Unk_LevelTodoRec> m_load;            // +0x20 'load: ' (levels)
    ListArray<Unk_LevelTodoRec> m_loadActors;      // +0x30 'load: ' (actors)
    ListArray<Unk_LevelTodoRec> m_changeDisplay;   // +0x40 'change display: '
};

// Init configuration.  The two first counts are m_maxBackgroundLevelCount and
// m_maxForegroundLevelCount [N: assert text] in an UNRESOLVED order.
struct Unk_LevelMgrConfig
{
    I32 field_00;                // +0x00 capacity of the loaded-level list
    I32 field_04;                // +0x04 capacity of the loaded-actor list
    I32 field_08;                // +0x08 capacity of list +0x68
    I32 m_levelDefAllocCount;    // +0x0c [N member assert]
    I32 m_maxLevelDefCount;      // +0x10 [N member assert]
    I32 field_14;                // +0x14 passed to sub_079e870
};

// Want-list adder handed to the optional hook g_1644c70 (vtable 0x14dba68).
struct Unk_LevelWantAdder
{
    virtual void vf_00(const char* const* pName, StringId32 id);
    Unk_LevelWant* m_pArray;   // +0x08
    U32            m_count;    // +0x10
};
// Optional hook object (bss 0x1644c70), slots from the calls in sub_07a0cb0.  [V]
struct Unk_LevelWantHook
{
    virtual void vf_00();                                            // before the scan
    virtual void vf_08(const char** pName, StringId32* pId);         // may rename an actor pack
    virtual void vf_10(Unk_LevelWantAdder* pAdder);                  // may add actor packs
};

// ---------------------------------------------------------------------------
// External functions and data (provisional declarations).
// ---------------------------------------------------------------------------
// level.cpp (TU 773)
void        sub_0797790(Level* p, const char* name, U32 index);   // Level::Level [N 'Level'] (placement on a pool slot)
void        sub_0797ab0(Level* p);                     // ~Level [I] (array delete)
void        sub_0797ad0(Level* p, const LevelDef* pDef, const WantLoadInfo* pInfo);   // start loading a level
void        sub_07980d0(Level* p, bool b);             // start loading an actor pack
void        sub_0798390(Level* p);                     // reload
I32         sub_07985f0(Level* p, float budget, bool a, bool b, I32 maxSpawns);   // spawner update, count
void        sub_0798fb0(Level* p);                     // request unload
void*       sub_0799d50(Level* p, StringId32 id);
bool        sub_079a090(Level* p);
void        sub_079bf40(Level* p, float budget);       // per-frame update with a time budget
void        sub_079d900(Level* p, U32 a);
void        sub_079e4f0(Level* p);
bool        sub_079e6e0(Level* p);
void        sub_079e6f0(Level* p);
bool        sub_079e780(Level* p);
void        sub_079e7b0(Level* p);
void        sub_079e7d0();
void        sub_079e870(I32 a);
void        sub_079e9c0();
const char* sub_079ea40(I32 state);                    // state name
// load-registry.cpp (TU 771), object g_1524a70+0x40.
struct Unk_LoadRegistry;
bool sub_0793160(Unk_LoadRegistry* r);
bool sub_0793260(Unk_LoadRegistry* r, bool b);
void sub_0793b40(Unk_LoadRegistry* r, ListArray<WantLoadInfo>* pOut, bool actors, bool levels, bool a, bool b);
void AddActorWantLoad(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);
// game-loading.cpp (TU 770)
void sub_0791730();
// package-mgr.cpp (TU 1183), object g_1524a70+0x38.
struct Unk_Package;
Unk_Package* sub_0a57760(Unk_PackageMgr* m, StringId32 id);
Unk_Package* sub_0a57a50(Unk_PackageMgr* m, I32 index, bool b);
// ReleaseLoadedVramPages, sub_0b048a0: unk/ndlib-io.h.
void Tick(Unk_PackageMgr* m, float dt);
// memory-new-malloc-ps4.cpp: operator new[] (memory-map id overload)
void* sub_0c814f0(size_t bytes, uint32_t id);
// script-manager.cpp (TU 1372): one loader pass
void sub_0bbddb0(bool flag);
// others
const char* sub_09cb6b0(StringId32 id);        // mesh-table.cpp: name of an id
// sub_0b048a0 (texture-mgr.cpp): unk/ndlib-io.h.
void sub_0b06470(void* pTexMgr, U64 a, I32 frame);
void sub_0b07070(void* pTexMgr, I32 a);
void sub_08cfe30(void* p);
void sub_0b212d0(void* p);
void sub_0735570();
void sub_0a79cd0(Unk_ProcessMgr* m);           // process-mgr.cpp: locked CleanupDeadList
void sub_0bcbaa0(float* addr, const float* defaultValue);   // settings.cpp: register default (float)
extern U8  g_1820740[];
extern U8  g_16970f0[];
extern void* g_1961b70;
extern U8  g_164438b;     // print the todo lists
extern U8  g_164438c;
extern U8  g_1644389;
// g_1757af1 (bool, declared in unk/ndlib-io.h D.8): print the level manager state
extern U8  g_17573f8;     // set while sub_07a0610 waits
extern U8  g_1526191;
extern U8  g_1526195;
extern Unk_LevelWantHook* g_1644c70;

// ---------------------------------------------------------------------------
// Raw access helpers.  [V offsets]
// ---------------------------------------------------------------------------
template <class T> static inline T& MF(const Unk_LevelMgr* p, U32 off) { return *(T*)((U8*)p + off); }
template <class T> static inline T& LF(const Level* p, U32 off)        { return *(T*)((U8*)p + off); }
template <class T> static inline T  GF(U32 off) { return *(const T*)((const U8*)&g_1524a70 + off); }

static inline ListArray<Level*>& LevelList(const Unk_LevelMgr* p) { return MF<ListArray<Level*> >(p, 0x48); }
static inline ListArray<Level*>& ActorList(const Unk_LevelMgr* p) { return MF<ListArray<Level*> >(p, 0x58); }
static inline ListArray<Level*>& List68(const Unk_LevelMgr* p)    { return MF<ListArray<Level*> >(p, 0x68); }
static inline I32&      NumSlots(const Unk_LevelMgr* p)     { return MF<I32>(p, 0x78); }
static inline LevelDef*& LevelDefs(const Unk_LevelMgr* p)   { return MF<LevelDef*>(p, 0xa8); }   // m_pLevelDefs [N]
static inline U32&      DefAllocCount(const Unk_LevelMgr* p) { return MF<U32>(p, 0xb8); }    // m_levelDefAllocCount [N]
static inline U32&      MaxDefCount(const Unk_LevelMgr* p)   { return MF<U32>(p, 0xbc); }    // m_maxLevelDefCount [N]
static inline Level*&   ReloadLevel(const Unk_LevelMgr* p)   { return MF<Level*>(p, 0xc0); }
static inline Level*&   LoadingLevel(const Unk_LevelMgr* p)  { return MF<Level*>(p, 0x85150); }
static inline AllocatorHeap* DefHeap(const Unk_LevelMgr* p)  { return (AllocatorHeap*)((U8*)p + 0x85160); }

static inline U16  Kind(const Level* l)    { return LF<U16>(l, 0x0); }    // 1 level, 2 actor pack [I]
static inline U8&  Flags2(const Level* l)  { return LF<U8>(l, 0x2); }     // bit0 in use, bit2 displayed [I], bit6 unloading [I]
static inline I32  State(const Level* l)   { return l->m_state; }
static inline U16  Slot(const Level* l)    { return LF<U16>(l, 0x118); }

static inline Unk_LoadRegistry* Registry()  { return GF<Unk_LoadRegistry*>(0x40); }
static inline Unk_PackageMgr*   PackageMgr(){ return GF<Unk_PackageMgr*>(0x38); }
static inline U8* FrameBlock()              { return GF<U8*>(0x18); }
static inline I32 FrameNumber()             { return *(I32*)(FrameBlock() + 0x130); }
static inline const U8* GameObj()           { return (const U8*)Unk_GetGameIface(); }

static inline float ElapsedSeconds(U64 start)
{
    U64 d = __rdtsc() - start;
    U64 q = d / g_153d958;
    return (float)q + (float)(d - q * g_153d958) / (float)g_153d958;
}
static inline float Remaining(float budget, U64 start)
{
    float r = budget - ElapsedSeconds(start);
    return r > 0.0f ? r : 0.0f;
}

// Pool iteration over the 512-bit used mask (slots >= 0x200 end the walk).
static inline I32 NextUsed(const Unk_LevelMgr* p, I32 after)
{
    for (I32 i = after + 1; i < 0x200; ++i)
        if ((p->m_used[i >> 6] >> (i & 63)) & 1)
            return i;
    return -1;
}
static inline Level* PoolAt(const Unk_LevelMgr* p, I32 i) { return (Level*)((U8*)p->m_pPool + (U64)i * 0x480); }

// Pointer walk to the end: the inlined copies count the zero-extended byte size down to 0
// [V 0x7a02ac].
static inline Level* FindIn(const ListArray<Level*>& list, StringId32 id)
{
    Level* const* pEnd = list.m_pData + list.m_size;
    for (Level* const* pIt = list.m_pData; pIt != pEnd; ++pIt)
        if ((*pIt)->m_nameId == id)
            return *pIt;
    return NULL;
}

// AddUniqueElementToArray [N assert function, line 0x2ff]: append unless the id is
// present; new entries get slot -1.
static inline void AddUniqueElementToArray(Unk_LevelWant* pArray, U32& num, U32 maxNum, const WantLoadInfo& info)
{
    for (U32 i = 0; i < num; ++i)
        if (pArray[i].m_info.m_id == info.m_id)
            return;
    if (num != 0)
        RECON_ASSERT(num < maxNum, "numElements < maxNumElements", s_file, "AddUniqueElementToArray", 0x2ff);
    pArray[num].m_info = info;
    pArray[num].m_slot = -1;
    num++;
}

static inline LevelDef* FindDef(const Unk_LevelMgr* p, StringId32 id)
{
    I32 lo = 0, hi = p->m_numDefs - 1;
    while (lo <= hi) {
        I32 mid = (lo + hi) / 2;
        LevelDef* d = p->m_ppDefs[mid];
        if (d->m_nameId < id)
            lo = mid + 1;
        else if (d->m_nameId > id)
            hi = mid - 1;
        else
            return d;
    }
    return NULL;
}

// ---------------------------------------------------------------------------

// @func 0x0079eea0
// Init [assert function 'Init'; method of the level manager]: settings defaults,
// the level-def storage in a heap over memory-map block 0x46, then the Level pool and
// the three level lists in a heap over block 0x47 (+0x90 is overwritten by the
// second block, as compiled).
void sub_079eea0(Unk_LevelMgr* p, const Unk_LevelMgrConfig* pConfig)
{
    RECON_ASSERT(pConfig->field_04 + pConfig->field_00 <= 0x200,
                 "kMaxLevelSlots >= config.m_maxBackgroundLevelCount + config.m_maxForegroundLevelCount", s_file,
                 "Init", 0x65);
    MF<U8>(p, 0x8526a) = 0;
    memset((U8*)p + 0x28, 0, 0x20);
    memset((U8*)p + 0x08, 0, 0x20);
    memset((U8*)p + 0x80910, 0, 0x20);   // m_aBackgroundDataBits [N]
    LoadingLevel(p) = NULL;
    MF<U8>(p, 0x85269) = 0;
    U8 def0 = 0;
    sub_0bcb980(&MF<U8>(p, 0x85269), &def0);
    U8 def1 = 1;
    sub_0bcb980(&MF<U8>(p, 0x85260), &def1);
    U8 def2 = 1;
    sub_0bcb980(&MF<U8>(p, 0x85261), &def2);
    U8 def3 = 1;
    sub_0bcb980(&MF<U8>(p, 0x85262), &def3);
    float budget = 0.003f;   // 0x3b449ba6
    sub_0bcbaa0(&MF<float>(p, 0x85158), &budget);
    MF<float>(p, 0x85158) = 0.003f;
    MF<U8>(p, 0x85263) = 1;
    MF<U8>(p, 0x85264) = 0;
    MF<U8>(p, 0x85265) = 0;
    MF<U8>(p, 0x85266) = 1;
    MF<U8>(p, 0x85267) = 1;
    MF<U32>(p, 0x100) = 0;
    ReloadLevel(p) = NULL;
    MF<void*>(p, 0x90) = NULL;
    MF<void*>(p, 0x98) = NULL;

    {
        uint32_t size = (uint32_t)sub_0c7d010(0x46);
        Unk_AllocContext ctx = { 5 };
        void* mem = sub_0c811e0(size, &ctx);
        MF<void*>(p, 0x90) = mem;
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        DefAllocCount(p) = pConfig->m_levelDefAllocCount;
        MaxDefCount(p) = pConfig->m_maxLevelDefCount;
        LevelDefs(p) = (LevelDef*)sub_0c810b0((size_t)pConfig->m_levelDefAllocCount * 0x80, 8);
        p->m_ppDefs = (LevelDef**)sub_0c810b0((size_t)pConfig->m_maxLevelDefCount * 8, 8);
        PopAllocator();
    }
    {
        uint32_t size = (uint32_t)sub_0c7d010(0x47);
        void* mem = sub_0c814f0(size, 0x47);
        MF<void*>(p, 0x90) = mem;
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        I32 n = pConfig->field_00 + pConfig->field_04;
        NumSlots(p) = n;
        // new Level[n] (array cookie: count at -8; Level's inline constructor zeroes
        // its members), then the whole pool is cleared again.
        U8* raw = (U8*)operator new[]((U64)(I64)n * 0x480 + 0x10);
        *(U64*)(raw + 8) = (U64)(I64)n;
        p->m_pPool = (Level*)(raw + 0x10);
        memset(p->m_pPool, 0, (size_t)NumSlots(p) * 0x480);

        ListArray<Level*>& levels = LevelList(p);
        levels.m_size = 0;
        levels.m_allocSize = pConfig->field_00;
        levels.m_pData = pConfig->field_00 ? (Level**)operator new[]((size_t)(I32)(pConfig->field_00 << 3)) : NULL;
        ListArray<Level*>& actors = ActorList(p);
        actors.m_size = 0;
        actors.m_allocSize = pConfig->field_04;
        actors.m_pData = pConfig->field_04 ? (Level**)operator new[]((size_t)(I32)(pConfig->field_04 << 3)) : NULL;
        ListArray<Level*>& list68 = List68(p);
        list68.m_size = 0;
        list68.m_allocSize = pConfig->field_08;
        list68.m_pData = pConfig->field_08 ? (Level**)operator new[]((size_t)(I32)(pConfig->field_08 << 3)) : NULL;
        PopAllocator();
    }
    sub_079e870(pConfig->field_14);
}

// @func 0x0079f420
// Shutdown: frees the selection storage (+0x98), the level-cpp state, the lists, the
// pool (Level destructors in reverse order) and the memory block (+0x90).
void sub_079f420(Unk_LevelMgr* p)
{
    if (MF<void*>(p, 0x98) != NULL) {
        p->m_selectedSpawners.sub_0beaab0();
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx = { 8 };
        sub_0c7e290(&ctx);
        if (MF<void*>(p, 0x98) != NULL)
            operator delete[](MF<void*>(p, 0x98));
        MF<void*>(p, 0x98) = NULL;
    }
    sub_079e9c0();
    ListArray<Level*>* lists[3] = { &LevelList(p), &ActorList(p), &List68(p) };
    for (int i = 0; i < 3; ++i) {
        if (lists[i]->m_pData != NULL) {
            operator delete[](lists[i]->m_pData);
            lists[i]->m_pData = NULL;
        }
        lists[i]->m_size = 0;
        lists[i]->m_allocSize = 0;
    }
    if (p->m_pPool != NULL) {
        U8* raw = (U8*)p->m_pPool - 0x10;
        U64 n = *(U64*)(raw + 8);
        for (U64 i = n; i != 0; --i)
            sub_0797ab0(PoolAt(p, (I32)(i - 1)));
        operator delete[](raw);
    }
    if (MF<void*>(p, 0x90) != NULL)
        operator delete[](MF<void*>(p, 0x90));
}

// @func 0x0079f550
// Takes the first free pool slot and constructs a Level there; NULL when the slot is
// beyond the configured count.  Bug kept: with all 512 bits set the index is -1, which
// passes the signed check and sets a bit outside the mask.
Level* sub_079f550(Unk_LevelMgr* p, const char* name)
{
    U64 idx = (U64)-1;
    for (int w = 0; w < 8; ++w) {
        U64 freeBit = ~p->m_used[w] & (p->m_used[w] + 1);
        if (freeBit != 0) {
            idx = (U64)(w * 64 + 63) - __builtin_clzll(freeBit);
            break;
        }
    }
    if ((I32)idx >= NumSlots(p))
        return NULL;
    p->m_used[idx >> 6] |= 1ull << (idx & 63);
    Level* l = PoolAt(p, (I32)idx);
    sub_0797790(l, name, idx);
    return l;
}

// @func 0x0079f650
// Returns a Level's pool slot.
void sub_079f650(Unk_LevelMgr* p, Level* l)
{
    U32 slot = LF<U32>(l, 0x118);
    if (slot < 0x200) {
        p->m_used[slot >> 6] &= ~(1ull << (slot & 63));
        Flags2(l) &= ~1;
        l->m_uniqueId = 0;
        l->m_state = 0;
    }
}

// @func 0x0079f680
Level* sub_079f680(const Unk_LevelMgr* pMgr, StringId32 id)
{
    return FindIn(LevelList(pMgr), id);
}

// @func 0x0079f6c0
// Loaded actor pack by name id.
Level* sub_079f6c0(const Unk_LevelMgr* p, StringId32 id)
{
    return FindIn(ActorList(p), id);
}

// @func 0x0079f700
// Loaded actor pack by the name of an id from the mesh table.
Level* sub_079f700(const Unk_LevelMgr* p, StringId32 id)
{
    const char* name = sub_09cb6b0(id);
    if (name == NULL)
        return NULL;
    return FindIn(ActorList(p), StringToStringId(name, false));
}

// @func 0x0079f760
// Loaded level, else loaded actor pack, by name id.
Level* sub_079f760(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(LevelList(p), id);
    if (l != NULL)
        return l;
    return FindIn(ActorList(p), id);
}

// @func 0x0079f7c0
// Level definition by name id (same code as 0x79f820).
const LevelDef* sub_079f7c0(const Unk_LevelMgr* p, StringId32 id)
{
    return FindDef(p, id);
}

// @func 0x0079f820
const Unk_LevelDefEntry* sub_079f820(const Unk_LevelMgr* pMgr, StringId32 id)
{
    return FindDef(pMgr, id);
}

static int sub_079fad0(const void* a, const void* b);

// @func 0x0079f880
// GetLevelDef [N].  Looks the definition up (a failed one returns NULL); a level
// missing from the table gets a new definition (unless the game object's byte
// +0x2e3d is set).  The text file is read the first time.
LevelDef* GetLevelDef(Unk_LevelMgr* p, const char* name, StringId32 id)
{
    if (name == NULL)
        return NULL;
    if (id == 0)
        id = StringToStringId(name, false);
    LevelDef* pDef = FindDef(p, id);
    if (pDef != NULL) {
        if (pDef->m_flags & 2)
            return NULL;
    } else {
        if (GameObj()[0x2e3d] != 0)
            return NULL;
        PushAllocator((Unk_Allocator*)DefHeap(p), "", 0, "");
        pDef = (LevelDef*)sub_0c81090(0x80, 0x10);
        const char* cached = Unk_GetNameCache()->Cache(name);
        new (pDef) LevelDef(cached);
        PopAllocator();
        if (pDef == NULL) {
            RECON_ASSERTF(false, "pDef", s_file, "GetLevelDef", 0x15f,
                          "Ran out of memory trying to allocate a level not in levels.txt");
            return NULL;
        }
        U32 n = (U32)p->m_numDefs;
        p->m_numDefs = (I32)(n + 1);
        p->m_ppDefs[n] = pDef;
        RECON_ASSERTF(n + 1 < MaxDefCount(p), "m_nLevelsDefs < m_maxLevelDefCount", s_file, "GetLevelDef", 0x167,
                      "Level cache sorted list, increase m_maxLevelDefCount (increasing this won't use up much "
                      "memory, as it's just an array of pointers)");
        qsort(p->m_ppDefs, (U32)p->m_numDefs, sizeof(LevelDef*), sub_079fad0);
    }
    if (pDef->m_flags & 1)
        return pDef;
    new (pDef) LevelDef(pDef->m_pName);
    bool ok = LoadTxtFile(pDef, (Unk_Allocator*)DefHeap(p));
    if (!ok)
        pDef->m_flags |= 2;
    return ok ? pDef : NULL;
}

// @func 0x0079fad0
// qsort comparison of definitions by name id.
static int sub_079fad0(const void* a, const void* b)
{
    U32 ia = (*(const LevelDef* const*)a)->m_nameId;
    U32 ib = (*(const LevelDef* const*)b)->m_nameId;
    if (ia > ib)
        return 1;
    return ia == ib ? 0 : -1;
}

// @func 0x0079faf0
// CacheFilenames [N].  With the game object's byte +0x2e3d set, interns every line of
// "<data root>/<file>" in the name cache.
void CacheFilenames(Unk_LevelMgr* p, const char* file)
{
    (void)p;
    if (GameObj()[0x2e3d] == 0)
        return;
    char path[0x108];
    sprintf(path, "%s/%s", (const char*)GameObj() + 0x1998, file);
    int32_t fh = 0;
    g_1524a70.field_28->sub_0a489b0(path, &fh, 0, false);
    if (fh == 0)
        return;
    Unk_FileStat st;
    g_1524a70.field_28->sub_0a48b00(fh, &st);
    ScopedTempAllocator temp("", 0, "");
    char* pText = (char*)sub_0c810b0(st.field_00 + 1, 0x10);
    int64_t read;
    g_1524a70.field_28->sub_0a48c00(fh, pText, st.field_00, &read, 0, false);
    pText[read] = '\0';
    g_1524a70.field_28->sub_0a48ab0(fh);
    if (pText != NULL && *pText != '\0') {
        const char* line = pText;
        for (;;) {
            char word[0x88];
            sscanf(line, "%s", word);
            // IsFull(): no free node left (cache +0x10)
            RECON_ASSERTF(*(void* const*)((const U8*)Unk_GetNameCache() + 0x10) != NULL,
                          "!g_ndConfig.m_pNameCache->IsFull()", s_file, "CacheFilenames", 0x1ab,
                          "Name cache full! Increase config.m_nameCacheSize to at least wc -l banks.txt paks.txt");
            Unk_GetNameCache()->Cache(word);
            const char* nl = strchr(line + 1, '\n');
            if (nl == NULL || *nl == '\0' || nl[1] == '\0')
                break;
            line = nl + 1;
        }
    }
}

// @func 0x0079fce0
// LoadLevelDefs [N].  Points the sorted array at the definition storage, gives the
// definition heap a block (memory-map 0x49, name "LevelMgr Txt File Ptrs") and reads
// "<data root>/<prefix>pak<N>.txt": each "level-name" line starts a definition whose
// following lines ReadTxtFile parses.
void LoadLevelDefs(Unk_LevelMgr* p)
{
    RECON_ASSERT(p->m_numDefs == 0, "m_nLevelsDefs == 0", s_file, "LoadLevelDefs", 0x1ba);
    RECON_ASSERT(LevelDefs(p) != NULL, "m_pLevelDefs != NULL", s_file, "LoadLevelDefs", 0x1bb);
    void* mem = operator new[](sub_0c7d010(0x49));
    for (I64 i = 0; i < (I32)DefAllocCount(p); ++i)
        p->m_ppDefs[i] = &LevelDefs(p)[i];
    DefHeap(p)->sub_0c7ec20(mem, sub_0c7d010(0x49));
    MF<const char*>(p, 0x851a8) = "LevelMgr Txt File Ptrs";   // heap +0x48 name [I]

    char path[0x108];
    sprintf(path, "%s/%spak%d.txt", (const char*)GameObj() + 0x1998, (const char*)GameObj() + 0x2e22, GF<U32>(0xb8));
    int32_t fh = 0;
    g_1524a70.field_28->sub_0a489b0(path, &fh, 0, false);
    if (fh == 0)
        return;
    Unk_FileStat st;
    g_1524a70.field_28->sub_0a48b00(fh, &st);
    Unk_AllocContext ctx = { 0xb };
    char* pText = (char*)sub_0c812c0(st.field_00 + 1, &ctx, 0x10);
    int64_t read;
    g_1524a70.field_28->sub_0a48c00(fh, pText, st.field_00, &read, 0, false);
    pText[read] = '\0';
    g_1524a70.field_28->sub_0a48ab0(fh);
    if (pText != NULL && *pText != '\0') {
        const char* line = pText;
        do {
            if (strncmp(line, "level-name", 10) == 0) {
                char name[0x88];
                sscanf(line, "level-name %s", name);
                U32 n = (U32)p->m_numDefs;
                p->m_numDefs = (I32)(n + 1);
                LevelDef* pDef = &LevelDefs(p)[n];
                new (pDef) LevelDef(Unk_GetNameCache()->Cache(name));
                RECON_ASSERTF((U32)p->m_numDefs < DefAllocCount(p), "m_nLevelsDefs < m_levelDefAllocCount", s_file,
                              "LoadLevelDefs", 0x1e3,
                              "Level cache is full (with release levels), increase m_levelDefAllocCount");
                const char* nl = strchr(line + 1, '\n');
                if (nl != NULL && *nl == '\0')
                    break;
                PushAllocator((Unk_Allocator*)DefHeap(p), "", 0, "");
                const char* next = nl ? nl + 1 : NULL;
                int used = ReadTxtFile(pDef, next, (U32)((int)(intptr_t)pText - (int)(intptr_t)next + (int)read),
                                       NULL);
                PopAllocator();
                line = next + used;
                if (line == NULL)
                    break;
            } else {
                line = strchr(line + 1, '\n');
                if (line == NULL || *line == '\0')
                    break;
                line++;
            }
        } while (*line != '\0');
    }
    qsort(p->m_ppDefs, (U32)p->m_numDefs, sizeof(LevelDef*), sub_079fad0);
}

// @func 0x007a0120
// First non-NULL sub_0799d50(level, id) over list +0x68.
void* sub_07a0120(const Unk_LevelMgr* p, StringId32 id)
{
    const ListArray<Level*>& list = List68(p);
    // Q14: Advance through the level pointers and recheck the end after each call.
    for (auto* level = list.m_pData; level != list.m_pData + list.m_size; ++level) {
        void* r = sub_0799d50(*level, id);
        if (r != NULL)
            return r;
    }
    return NULL;
}

// @func 0x007a0180
// LoadLevel [N assert function]: needs a definition, takes a pool slot and starts
// loading it.
Level* sub_07a0180(Unk_LevelMgr* p, const char* name, const WantLoadInfo* pInfo)
{
    LevelDef* pDef = GetLevelDef(p, name, 0);
    if (pDef == NULL) {
        sub_0c84610(6);
        sub_0c84a70("Level '%s' has no level definition!\n", name);
        return NULL;
    }
    Level* l = sub_079f550(p, name);
    RECON_ASSERTF(l != NULL, "pLevel", s_file, "LoadLevel", 0x219,
                  "Ran out of slots in LevelMgr trying to load level '%s'", name);
    sub_0797ad0(l, pDef, pInfo);
    return l;
}

// @func 0x007a0260
// Actor pack loaded (sub_079bb70).
bool sub_07a0260(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(ActorList(p), id);
    return l != NULL ? sub_079bb70(l) : false;
}

// @func 0x007a02a0
void sub_07a02a0(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(ActorList(p), id);
    if (l != NULL)
        sub_079e6f0(l);
}

// @func 0x007a02d0
void sub_07a02d0(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(LevelList(p), id);
    if (l != NULL)
        sub_079e6f0(l);
}

// @func 0x007a0300
bool sub_07a0300(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(ActorList(p), id);
    return l != NULL ? sub_079e780(l) : false;
}

// @func 0x007a0340
void sub_07a0340(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(ActorList(p), id);
    if (l != NULL)
        sub_079e7b0(l);
}

// @func 0x007a0370
bool sub_07a0370(const Unk_LevelMgr* pMgr, StringId32 id)
{
    Level* l = FindIn(LevelList(pMgr), id);
    return l != NULL ? sub_079bb70(l) : false;
}

// @func 0x007a03b0
bool sub_07a03b0(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(LevelList(p), id);
    if (l == NULL || !sub_079bb70(l))
        return false;
    return sub_079a090(l);
}

// @func 0x007a0420
bool sub_07a0420(Unk_LevelMgr* p)
{
    (void)p;
    return sub_0793160(Registry());
}

// @func 0x007a0430
bool sub_07a0430(Unk_LevelMgr* p, bool b)
{
    (void)p;
    return sub_0793260(Registry(), b);
}

// @func 0x007a0450
// Level in state 8.
bool sub_07a0450(const Unk_LevelMgr* p, StringId32 id)
{
    Level* l = FindIn(LevelList(p), id);
    return l != NULL ? l->m_state == 8 : false;
}

// @func 0x007a0490
// Sets the level to reload (+0xc0): the loaded level of that name, else the level of
// the package with that name id (package +0x28).
bool sub_07a0490(Unk_LevelMgr* p, const char* name)
{
    StringId32 id = StringToStringId(name, false);
    Level* l = FindIn(LevelList(p), id);
    if (l == NULL) {
        Unk_Package* pkg = sub_0a57760(PackageMgr(), id);
        l = pkg ? *(Level**)((U8*)pkg + 0x28) : NULL;
    }
    ReloadLevel(p) = l;
    return l != NULL;
}

// @func 0x007a0510
// LoadActor [N assert function]: takes a pool slot and starts loading an actor pack.
Level* sub_07a0510(Unk_LevelMgr* p, const char* name, bool b)
{
    Level* l = sub_079f550(p, name);
    RECON_ASSERTF(l != NULL, "pActor", s_file, "LoadActor", 0x283,
                  "Ran out of slots in LevelMgr trying to load actor '%s'", name);
    sub_07980d0(l, b);
    return l;
}

void sub_07a0610(Unk_LevelMgr* p, bool quick);

// @func 0x007a05b0
// Adds an actor want-load (flag bit 1 = b) and loads synchronously.
void sub_07a05b0(Unk_LevelMgr* p, const char* name, bool b)
{
    Unk_LoadRegistry* r = Registry();
    WantLoadInfo info(name);
    info.m_flags = (U8)((b << 1) | (info.m_flags & 0xfd));
    AddActorWantLoad(r, &info);
    sub_07a0610(p, false);
}

void sub_07a17e0(Unk_LevelMgr* p, bool apply);
void sub_07a24a0(Unk_LevelMgr* p);

// @func 0x007a0610
// Applies the want-loads and pumps the loading level until none is left (or
// sub_09b32f0 asks to stop); unless `quick`, other systems are ticked too.
void sub_07a0610(Unk_LevelMgr* p, bool quick)
{
    sub_07a17e0(p, true);
    g_17573f8 = 1;
    do {
        if (sub_09b32f0()) {
            g_17573f8 = 0;
            return;
        }
        sub_07a24a0(p);
        if (!quick) {
            sub_0791730();
            sub_0bbddb0(0);
            sub_08cfe30(g_16970f0);
            sub_0b212d0(g_1961b70);
            sub_0b07070(g_1820740, 0);
            sub_0735570();
        }
        sub_0c823f0(1);
        (*(U64*)(FrameBlock() + 0x30))++;
    } while (LoadingLevel(p) != NULL);
    g_17573f8 = 0;
}

// @func 0x007a0720
void sub_07a0720()
{
}

// @func 0x007a0730
// Spawner by id: two special ids name the context process's spawner (virtual
// slot +0x138) and the active state-script instance's spawner; otherwise the
// loaded levels are searched.
EntitySpawner* sub_07a0730(const Unk_LevelMgr* pMgr, StringId32 id)
{
    if (id == 0)
        return NULL;
    if (id == 0xffdb4a90u) {
        if (GetContextProcess() != NULL)
            return (EntitySpawner*)GetContextProcess()->vf_138();
    } else if (id == 0xffb75566u) {
        SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
        if (pInst != NULL)
            return pInst->m_pSpawner;
    } else {
        const ListArray<Level*>& list = LevelList(pMgr);
        for (U32 i = 0; i < list.m_size; ++i) {
            EntitySpawner* s = sub_079d520(list.m_pData[i], id);
            if (s != NULL)
                return s;
        }
    }
    return NULL;
}

// @func 0x007a0810
// First pool level in `state` whose kind matches `kindMask` (and, with needFlag, has
// Level bit 0x40000).
Level* sub_07a0810(const Unk_LevelMgr* p, I32 state, U16 kindMask, bool needFlag)
{
    for (I32 i = NextUsed(p, -1); i >= 0; i = NextUsed(p, i)) {
        Level* l = PoolAt(p, i);
        if ((Kind(l) & kindMask) && l->m_state == state && (!needFlag || (LF<U32>(l, 0) & 0x40000)))
            return l;
    }
    return NULL;
}

// @func 0x007a0a60
// Spawner pass over the loaded levels within a time budget (1000 s when +0x85262 is
// off) and a spawn count.
void sub_07a0a60(Unk_LevelMgr* p, float budget, bool a, bool b, I32 maxSpawns)
{
    if (MF<U8>(p, 0x85262) == 0)
        budget = 1000.0f;
    U64 start = __rdtsc();
    const ListArray<Level*>& list = LevelList(p);
    I32 n = 0;
    for (U32 i = 0; i < list.m_size; ++i) {
        Level* l = list.m_pData[i];
        if (!sub_079bb70(l))
            continue;
        n += sub_07985f0(l, Remaining(budget, start), a, b, maxSpawns - n);
        if (n >= maxSpawns)
            return;
        if (ElapsedSeconds(start) >= budget)
            return;
    }
}

// @func 0x007a3620
// Adder slot 0: adds an actor pack want (by name and id) unless present.
void Unk_LevelWantAdder::vf_00(const char* const* pName, StringId32 id)
{
    WantLoadInfo info(*pName, id);
    AddUniqueElementToArray(m_pArray, m_count, 0x800, info);
}

// @func 0x007a0cb0
// Builds the todo lists: the level wants (with the actor packs their definitions
// name, which the hook may rename) and the actor wants are made unique and matched
// with the pool; unmatched pool levels are to be unloaded, displayed state changes
// are collected, and when nothing waits for an unload the unmatched wants are loads.
void sub_07a0cb0(Unk_LevelMgr* p, Unk_LevelTodo* pTodo, const ListArray<WantLoadInfo>* pLevelWants,
                 const ListArray<WantLoadInfo>* pActorWants)
{
    Unk_LevelWant actors[0x800];
    Unk_LevelWant levels[0x200];
    for (int i = 0; i < 0x800; ++i)
        new (&actors[i].m_info) WantLoadInfo();
    for (int i = 0; i < 0x200; ++i)
        new (&levels[i].m_info) WantLoadInfo();
    if (g_1644c70 != NULL)
        g_1644c70->vf_00();

    U32 numActors = 0;
    U32 numLevels = 0;
    for (U32 w = 0; w < pLevelWants->m_size; ++w) {
        const WantLoadInfo& want = pLevelWants->m_pData[w];
        LevelDef* pDef = GetLevelDef(p, want.m_name, want.m_id);
        if (pDef == NULL)
            continue;
        for (I64 a = 0; a < pDef->m_numActors; ++a) {
            const char* name = pDef->m_actorNames[a];
            StringId32 id = pDef->m_actorIds[a];
            if (g_1644c70 != NULL)
                g_1644c70->vf_08(&name, &id);
            WantLoadInfo info(name, id);
            AddUniqueElementToArray(actors, numActors, 0x800, info);
        }
        AddUniqueElementToArray(levels, numLevels, 0x200, want);
    }
    for (U32 w = 0; w < pActorWants->m_size; ++w)
        AddUniqueElementToArray(actors, numActors, 0x800, pActorWants->m_pData[w]);
    if (g_1644c70 != NULL) {
        Unk_LevelWantAdder adder;
        adder.m_pArray = actors;
        adder.m_count = numActors;
        g_1644c70->vf_10(&adder);
        numActors = adder.m_count;
    }

    for (I32 i = NextUsed(p, -1); i >= 0; i = NextUsed(p, i)) {
        Level* l = PoolAt(p, i);
        if ((Kind(l) & 3) == 0)
            continue;
        Unk_LevelWant* arr = levels;
        U32 num = numLevels;
        if (Kind(l) == 2) {
            arr = actors;
            num = numActors;
        }
        bool found = false;
        for (U32 k = 0; k < num; ++k) {
            if (arr[k].m_info.m_id == l->m_nameId) {
                arr[k].m_slot = (I16)Slot(l);
                found = true;
                break;
            }
        }
        if (found || l->m_state == 0xd)
            continue;
        pTodo->m_waitUnload.PushBack(l);
        if ((LF<U16>(l, 2) & 0x40) == 0)
            pTodo->m_unload.PushBack(l);
    }

    for (U32 k = 0; k < numLevels; ++k) {
        if (levels[k].m_slot < 0)
            continue;
        Level* l = PoolAt(p, levels[k].m_slot);
        if (((Flags2(l) >> 2) ^ levels[k].m_info.m_flags) & 1) {
            Unk_LevelTodoRec rec = { l, levels[k].m_info };
            pTodo->m_changeDisplay.PushBack(rec);
        }
    }
    if (pTodo->m_waitUnload.m_size == 0) {
        for (U32 k = 0; k < numLevels; ++k) {
            if (levels[k].m_slot < 0) {
                Unk_LevelTodoRec rec = { NULL, levels[k].m_info };
                pTodo->m_load.PushBack(rec);
            }
        }
        for (U32 k = 0; k < numActors; ++k) {
            if (actors[k].m_slot < 0) {
                Unk_LevelTodoRec rec = { NULL, actors[k].m_info };
                pTodo->m_loadActors.PushBack(rec);
            }
        }
    }
}

void sub_07a1e60(const Unk_LevelTodo* pTodo, Unk_MsgOutput* pOut);

// Substring test as compiled: positions 0 .. len-keyLen-1 only (the last possible
// position is never tested).
static inline bool ContainsAsCompiled(const char* s, const char* key, int keyLen)
{
    int len = (int)strlen(s);
    if (len <= keyLen)
        return false;
    for (I64 i = 0; i < len - keyLen; ++i)
        if (memcmp(s + i, key, keyLen) == 0)
            return true;
    return false;
}

// @func 0x007a17e0
// Reads the level and actor want-loads, builds the todo lists and, with `apply`,
// unloads, loads levels (LoadLevel) and actor packs (LoadActor).  Display flags are
// copied from the wants.  +0x100 keeps the largest pool population seen.
void sub_07a17e0(Unk_LevelMgr* p, bool apply)
{
    ScopedTempAllocator temp("", 0, "");
    ListArray<WantLoadInfo> levelWants = { 0, 0x200, (WantLoadInfo*)operator new[](0x3000) };
    sub_0793b40(Registry(), &levelWants, false, true, true, true);
    ListArray<WantLoadInfo> actorWants = { 0, 0x200, (WantLoadInfo*)operator new[](0x3000) };
    sub_0793b40(Registry(), &actorWants, true, false, true, true);
    MF<U8>(p, 0x8526a) = 0;

    U32 used = 0;
    for (int w = 0; w < 8; ++w)
        used += (U32)__builtin_popcountll(p->m_used[w]);
    Unk_LevelTodo todo;
    memset(&todo, 0, sizeof(todo));
    todo.m_unload.m_allocSize = used;
    todo.m_waitUnload.m_allocSize = used;
    if (used != 0) {
        todo.m_unload.m_pData = (Level**)operator new[]((size_t)(I32)(used * 8));
        todo.m_waitUnload.m_pData = (Level**)operator new[]((size_t)(I32)(used * 8));
    }
    todo.m_load.m_allocSize = 0x200;
    todo.m_load.m_pData = (Unk_LevelTodoRec*)operator new[](0x4000);
    todo.m_loadActors.m_allocSize = 0x200;
    todo.m_loadActors.m_pData = (Unk_LevelTodoRec*)operator new[](0x4000);
    todo.m_changeDisplay.m_allocSize = used;
    if (used != 0)
        todo.m_changeDisplay.m_pData = (Unk_LevelTodoRec*)operator new[]((size_t)(I32)(used * 0x20));

    sub_07a0cb0(p, &todo, &levelWants, &actorWants);
    bool skipDisplay = false;
    if (g_164438b) {
        sub_07a1e60(&todo, sub_0c845c0(2));
        if (todo.m_unload.m_size == 0 && todo.m_load.m_size == 0 && todo.m_loadActors.m_size == 0 &&
            todo.m_changeDisplay.m_size == 0)
            skipDisplay = true;
        else
            sub_07a1e60(&todo, sub_0c845c0(0xe));
    }
    if (!skipDisplay) {
        for (U32 i = 0; i < todo.m_changeDisplay.m_size; ++i) {
            Unk_LevelTodoRec& r = todo.m_changeDisplay.m_pData[i];
            Flags2(r.m_pLevel) = (U8)((Flags2(r.m_pLevel) & 0xfb) | ((r.m_info.m_flags & 1) << 2));
        }
    }
    if (apply) {
        for (U32 i = 0; i < todo.m_unload.m_size; ++i)
            sub_0798fb0(todo.m_unload.m_pData[i]);
        if (todo.m_waitUnload.m_size == 0) {
            U32 numLoads = todo.m_load.m_size;
            if (g_164438c && (todo.m_loadActors.m_size != 0 || numLoads != 0)) {
                // Debug scan of the first 0x15e packages; its result is not used (as compiled).
                for (I32 k = 0; k != 0x15e; ++k) {
                    U8* pkg = (U8*)sub_0a57a50(PackageMgr(), k, true);
                    if (pkg == NULL || (pkg[0x24] & 4))
                        continue;
                    U32 pkgId = *(U32*)(pkg + 0xc0);
                    if (pkgId == 0xd006e7b5u || pkgId == 0x4240ef2eu)
                        continue;
                    const char* pkgName = (const char*)pkg + 0x40;
                    if (ContainsAsCompiled(pkgName, "-ingame", 7) ||
                        ContainsAsCompiled(pkgName, "texturedict", 0xb) ||
                        ContainsAsCompiled(pkgName, "debugrendering", 0xe))
                        continue;
                    for (U32 w = 0; w < levelWants.m_size; ++w)
                        if (levelWants.m_pData[w].m_id == pkgId)
                            break;
                }
            }
            for (U32 i = 0; i < numLoads; ++i)
                sub_07a0180(p, todo.m_load.m_pData[i].m_info.m_name, &todo.m_load.m_pData[i].m_info);
            for (U32 i = 0; i < todo.m_loadActors.m_size; ++i) {
                const char* name = todo.m_loadActors.m_pData[i].m_info.m_name;
                Level* l = sub_079f550(p, name);
                RECON_ASSERTF(l != NULL, "pActor", s_file, "LoadActor", 0x283,
                              "Ran out of slots in LevelMgr trying to load actor '%s'", name);
                sub_07980d0(l, false);
            }
        }
        if (MF<U32>(p, 0x100) < used)
            MF<U32>(p, 0x100) = used;
    }
}

// @func 0x007a1e60
// Prints the todo lists to an output (slot +0x20 puts, +0x28 printf).
void sub_07a1e60(const Unk_LevelTodo* pTodo, Unk_MsgOutput* pOut)
{
    typedef void (*PutsFn)(Unk_MsgOutput*, const char*);
    typedef void (*PrintfFn)(Unk_MsgOutput*, const char*, ...);
    PutsFn puts_ = (PutsFn)pOut->vtbl->slot_20[0];
    PrintfFn printf_ = (PrintfFn)pOut->vtbl->slot_20[1];
    puts_(pOut, "-------------[ Level Manager Todo Lists ]--------------\n");
    puts_(pOut, "change display: ");
    for (U32 i = 0; i < pTodo->m_changeDisplay.m_size; ++i)
        printf_(pOut, "%s ", pTodo->m_changeDisplay.m_pData[i].m_info.m_name);
    puts_(pOut, "\n");   // 0x111bf80 [I newline]
    puts_(pOut, "unload: ");
    for (U32 i = 0; i < pTodo->m_unload.m_size; ++i)
        printf_(pOut, "%s ", pTodo->m_unload.m_pData[i]->m_name);
    puts_(pOut, "\n");
    puts_(pOut, "wait unload: ");
    for (U32 i = 0; i < pTodo->m_waitUnload.m_size; ++i)
        printf_(pOut, "%s ", pTodo->m_waitUnload.m_pData[i]->m_name);
    puts_(pOut, "\n");
    puts_(pOut, "load: ");
    for (U32 i = 0; i < pTodo->m_load.m_size; ++i)
        printf_(pOut, "%s ", pTodo->m_load.m_pData[i].m_info.m_name);
    for (U32 i = 0; i < pTodo->m_loadActors.m_size; ++i)
        printf_(pOut, "%s ", pTodo->m_loadActors.m_pData[i].m_info.m_name);
    puts_(pOut, "\n");
}

// @func 0x007a2060
// Copies the display flag of each level want onto the loaded level of that name.
void sub_07a2060(Unk_LevelMgr* p)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_LevelWant wants[0x200];
    for (int i = 0; i < 0x200; ++i)
        new (&wants[i].m_info) WantLoadInfo();
    ListArray<WantLoadInfo> list = { 0, 0x40, (WantLoadInfo*)operator new[](0x600) };
    U32 n = 0;
    sub_0793b40(Registry(), &list, false, true, true, true);
    for (U32 i = 0; i < list.m_size; ++i)
        AddUniqueElementToArray(wants, n, 0x200, list.m_pData[i]);
    for (I32 i = NextUsed(p, -1); i >= 0; i = NextUsed(p, i)) {
        Level* l = PoolAt(p, i);
        if (Kind(l) == 2 || (Kind(l) & 1) == 0)
            continue;
        if ((I32)n < 1) {
            sub_079bb70(l);
            continue;
        }
        if (!sub_079bb70(l) || (LF<U32>(l, 0) & 1) == 0)
            continue;
        for (I64 k = 0; k < (I32)n; ++k) {
            if (wants[k].m_info.m_id == l->m_nameId) {
                Flags2(l) = (U8)((Flags2(l) & 0xfb) | ((wants[k].m_info.m_flags & 1) << 2));
                break;
            }
        }
    }
}

// The loading level: picked in priority order (state 9, 10 of any kind; state 1
// levels with bit 0x40000, then other state 1 levels, then state 1 actor packs;
// state 6 levels), updated with the budget +0x85158 while it stays loaded.
static inline void PumpLoadingLevel(Unk_LevelMgr* p)
{
    for (;;) {
        Level* l = LoadingLevel(p);
        if (l == NULL || !sub_079e6e0(l) || l->m_state == 0xd || l->m_state == 6) {
            l = sub_07a0810(p, 9, 3, false);
            if (l == NULL)
                l = sub_07a0810(p, 10, 3, false);
            if (l == NULL)
                l = sub_07a0810(p, 1, 1, true);
            if (l == NULL)
                l = sub_07a0810(p, 1, 1, false);
            if (l == NULL)
                l = sub_07a0810(p, 1, 2, false);
            if (l == NULL)
                l = sub_07a0810(p, 6, 1, false);
            LoadingLevel(p) = l;
        }
        if (l == NULL)
            break;
        sub_079bf40(l, MF<float>(p, 0x85158));
        if (LoadingLevel(p) == NULL || !sub_079bb70(LoadingLevel(p)))
            break;
    }
    void* pages[0x20];   // 0x100-byte stack buffer of VRAM page pointers
    U32 n = sub_0b048a0(pages, 0x20);
    ReleaseLoadedVramPages(PackageMgr(), pages, n);
    Tick(PackageMgr(), 0.00075f);   // 0x3a449ba6
}

// @func 0x007a24a0
void sub_07a24a0(Unk_LevelMgr* p)
{
    PumpLoadingLevel(p);
}

// @func 0x007a2610
// Frame update of the load state: a pending reload is started and ends the frame;
// otherwise the state can be printed, the want-loads are applied (unless held by
// `hold` or the two global flags, overridden by +0x8526a) and the loading level is
// pumped.
void sub_07a2610(Unk_LevelMgr* p, bool hold)
{
    (void)__rdtsc();
    if (ReloadLevel(p) != NULL) {
        sub_0798390(ReloadLevel(p));
        ReloadLevel(p) = NULL;
        MF<U8>(p, 0xc8) = 1;
        return;
    }
    if (g_1757af1) {
        sub_0c84610(2);
        sub_0c84640("-------------[ Level Manager ]--------------\n");
        sub_0c84610(2);
        sub_0c84640("Loading Level: %s\n", LoadingLevel(p) ? LoadingLevel(p)->m_name : "None");
        sub_0c84610(2);
        sub_0c84640("Reload Level:  %s\n", ReloadLevel(p) ? ReloadLevel(p)->m_name : "None");
        sub_0c84610(2);
        sub_0c84640("Want Load Queue: \n");
        for (I64 i = 0; i < NumSlots(p); ++i) {
            Level* l = PoolAt(p, (I32)i);
            U32 state = (U32)l->m_state;
            if (state < 0xb && ((0x602u >> state) & 1)) {
                sub_0c84610(2);
                sub_0c84640("%2d: %s (%s)\n", (int)i, l->m_name, sub_079ea40((I32)state));
            }
        }
    }
    if (g_1644389)
        sub_079e7d0();
    bool apply = true;
    if (MF<U8>(p, 0x8526a) == 0)
        apply = !hold && (g_1526191 == 0 && g_1526195 == 0);
    sub_07a17e0(p, apply);
    (void)__rdtsc();
    PumpLoadingLevel(p);
}

// @func 0x007a27d0
// Update [assert function 'Update'] of the loaded levels and actor packs within a time
// budget: optional spawner pass (deadline +0x8515c vs the frame number), level updates,
// and list +0x68 rebuilt from the levels of kind bits 8 in state 8.  Skipped once after
// a reload (+0xc8).
void sub_07a27d0(Unk_LevelMgr* p, float budget, bool spawn)
{
    U64 start = __rdtsc();
    if (MF<U8>(p, 0xc8) != 0) {
        MF<U8>(p, 0xc8) = 0;
        return;
    }
    if (spawn) {
        sub_0a79cd0(&g_1769bb0);
        bool late = false;
        U8 on = MF<U8>(p, 0x85260);
        if (on != 0 && MF<U8>(p, 0x85261) != 0)
            late = MF<I32>(p, 0x8515c) < FrameNumber();
        sub_07a0a60(p, Remaining(budget, start), late, on == 0, 0x40);
    }
    ListArray<Level*>& list68 = List68(p);
    list68.m_size = 0;
    const ListArray<Level*>& levels = LevelList(p);
    for (U32 i = 0; i < levels.m_size; ++i) {
        Level* l = levels.m_pData[i];
        RECON_ASSERTF(l != NULL && sub_079bb70(l), "pLevel && pLevel->IsLoaded()", s_file, "Update", 0x58a,
                      "Level %s isn't loaded when it should be", l->m_name);
        sub_079bf40(l, Remaining(budget, start));
        if ((Kind(l) & 0xc) == 8 && l->m_state == 8)
            list68.PushBack(l);
    }
    const ListArray<Level*>& actors = ActorList(p);
    for (U32 i = 0; i < actors.m_size; ++i) {
        Level* l = actors.m_pData[i];
        RECON_ASSERTF(l != NULL && sub_079bb70(l), "pLevel && pLevel->IsLoaded()", s_file, "Update", 0x597,
                      "Actor %s isn't loaded when it should be", l->m_name);
        sub_079bf40(l, Remaining(budget, start));
    }
}

// @func 0x007a2cb0
// World locator of a spawner by id; identity with a message when not found.
Locator sub_07a2cb0(const Unk_LevelMgr* p, StringId32 id)
{
    (void)p;
    EntitySpawner* s = sub_07a0730(Unk_GetLevelMgr(), id);
    if (s == NULL) {
        sub_0c84610(6);
        sub_0c84a70("GetEntitySpawnerLocation() - Can't find spawner \"%s\"\n", "");
        return Locator(_mm_setzero_ps(), _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
    }
    return sub_0795d20(s);
}

// @func 0x007a2d20
// sub_079d900 on every loaded level; deadline +0x8515c = frame + *pFrames.
void sub_07a2d20(Unk_LevelMgr* p, U32 a, const I32* pFrames)
{
    const ListArray<Level*>& levels = LevelList(p);
    for (U32 i = 0; i < levels.m_size; ++i)
        sub_079d900(levels.m_pData[i], a);
    MF<I32>(p, 0x8515c) = *pFrames + FrameNumber();
}

// @func 0x007a2da0
// Same with a deadline of 30 frames.
void sub_07a2da0(Unk_LevelMgr* p, U32 a)
{
    const ListArray<Level*>& levels = LevelList(p);
    // Q14: Advance through the level pointers and recheck the end after each call.
    for (auto* level = levels.m_pData; level != levels.m_pData + levels.m_size; ++level)
        sub_079d900(*level, a);
    MF<I32>(p, 0x8515c) = FrameNumber() + 0x1e;
}

// @func 0x007a2e10
void sub_07a2e10(Unk_LevelMgr* p)
{
    const ListArray<Level*>& levels = LevelList(p);
    // Q14: Advance through the level pointers and recheck the end after each call.
    for (auto* level = levels.m_pData; level != levels.m_pData + levels.m_size; ++level)
        sub_079e4f0(*level);
}

// @func 0x007a2e60
void sub_07a2e60()
{
}

// First clear bit of a 4-word mask, -1 when full.
static inline U64 FirstClear256(const U64* bits)
{
    for (int w = 0; w < 4; ++w) {
        U64 b = ~bits[w] & (bits[w] + 1);
        if (b != 0)
            return (U64)(w * 64 + 63) - __builtin_clzll(b);
    }
    return (U64)-1;
}

// @func 0x007a2e70
// AllocBackgroundData [N].  Up to 8 units come from the 256 mini blocks (0x48 bytes,
// +0x80930), larger requests from the 256 blocks of 0x808 bytes (+0x110); each block
// starts with a pointer to its data.  The asserts do not stop the bit write.
void* AllocBackgroundData(Unk_LevelMgr* p, I32 size)
{
    if (size == 0)
        return NULL;
    if (size < 9) {
        U64 idx = FirstClear256(&MF<U64>(p, 0x85130));
        RECON_ASSERT(idx < 0x100, "firstFreeData < LevelMgr::kMaxLevelMiniBackgroundData", s_file,
                     "AllocBackgroundData", 0x607);
        U8* block = (U8*)p + 0x80930 + idx * 0x48;
        *(U8**)block = block + 8;
        (&MF<U64>(p, 0x85130))[idx >> 6] |= 1ull << (idx & 63);
        return block;
    }
    U64 idx = FirstClear256(&MF<U64>(p, 0x80910));
    RECON_ASSERT(idx < 0x100, "firstFreeData < LevelMgr::kMaxLevelBackgroundData", s_file, "AllocBackgroundData",
                 0x5fd);
    U8* block = (U8*)p + 0x110 + idx * 0x808;
    *(U8**)block = block + 8;
    (&MF<U64>(p, 0x80910))[idx >> 6] |= 1ull << (idx & 63);
    return block;
}

// @func 0x007a3060
// FreeBackgroundData [N].
void FreeBackgroundData(Unk_LevelMgr* p, void* pData)
{
    if (pData == NULL)
        return;
    U8* d = (U8*)pData;
    if (d < (U8*)p + 0x80930) {
        I32 index = (I32)((d - ((U8*)p + 0x110)) / 0x808);
        RECON_ASSERT(index >= 0, "index >= 0", s_file, "FreeBackgroundData", 0x61a);
        RECON_ASSERT(index < 0x100, "index < LevelMgr::kMaxLevelBackgroundData", s_file, "FreeBackgroundData", 0x61b);
        U64* bits = &MF<U64>(p, 0x80910);
        RECON_ASSERT((bits[(U64)(I64)index >> 6] >> (index & 63)) & 1, "m_aBackgroundDataBits.IsBitSet(index)", s_file,
                     "FreeBackgroundData", 0x61c);
        bits[(U64)(I64)index >> 6] &= ~(1ull << (index & 63));
    } else {
        I32 index = (I32)((d - ((U8*)p + 0x80930)) / 0x48);
        RECON_ASSERT(index >= 0, "index >= 0", s_file, "FreeBackgroundData", 0x622);
        RECON_ASSERT(index < 0x100, "index < LevelMgr::kMaxLevelMiniBackgroundData", s_file, "FreeBackgroundData",
                     0x623);
        U64* bits = &MF<U64>(p, 0x85130);
        RECON_ASSERT((bits[(U64)(I64)index >> 6] >> (index & 63)) & 1, "m_aMiniBackgroundDataBits.IsBitSet(index)",
                     s_file, "FreeBackgroundData", 0x624);
        bits[(U64)(I64)index >> 6] &= ~(1ull << (index & 63));
    }
}

// @func 0x007a3290
Level* sub_07a3290(const Unk_LevelMgr* pMgr, StringId32 id)
{
    for (I32 i = NextUsed(pMgr, -1); i >= 0; i = NextUsed(pMgr, i)) {
        Level* l = PoolAt(pMgr, i);
        if (l->m_nameId == id)
            return l;
    }
    return NULL;
}

// @func 0x007a33f0
// Adds a started level to the actor list (kind 2) or the level list.
void sub_07a33f0(Unk_LevelMgr* p, Level* l)
{
    if (Kind(l) == 2)
        ActorList(p).PushBack(l);
    else
        LevelList(p).PushBack(l);
}

// @func 0x007a3530
// Removes a level from a list (order kept).
void sub_07a3530(Unk_LevelMgr* p, ListArray<Level*>* pList, Level* l)
{
    (void)p;
    U32 n = pList->m_size;
    Level** data = pList->m_pData;
    U32 i = 0;
    while (i < n && data[i] != l)
        ++i;
    if (i == n)
        return;
    for (; i + 1 < n; ++i)
        data[i] = data[i + 1];
    pList->m_size = n - 1;
}

// @func 0x007a3590
// Removes a level from the actor list (kind 2) or the level list.
void sub_07a3590(Unk_LevelMgr* p, Level* l)
{
    ListArray<Level*>* pList = Kind(l) == 2 ? &ActorList(p) : &LevelList(p);
    U32 n = pList->m_size;
    Level** data = pList->m_pData;
    U32 i = 0;
    while (i < n && data[i] != l)
        ++i;
    if (i == n)
        return;
    for (; i + 1 < n; ++i)
        data[i] = data[i + 1];
    pList->m_size = n - 1;
}

// @func 0x007a3600
// Name of the loading level, NULL when none.
const char* sub_07a3600(const Unk_LevelMgr* p)
{
    return LoadingLevel(p) ? LoadingLevel(p)->m_name : NULL;
}
