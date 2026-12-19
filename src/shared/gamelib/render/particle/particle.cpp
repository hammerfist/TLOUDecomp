// particle.cpp
//
// TU 914 (0x8c5050..0x8d08d6, 81 functions).  Reconstruction by render-41.
// Original path (assert file string 0x113d28b, unique to this TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/particle/particle.cpp
//
// The gamelib particle manager, a single object g_16970f0 (type Unk_ParticleMgr in
// unk/particle-ngen.h, render-41 section).  It owns the particle engine (+0x00) and the
// particle renderer (+0x08) of ndlib/render/particle, the module pool (+0x48, module-pool.cpp
// TU 913) and the handle table that turns particle references into script handles.  Its
// job entry points are registered under the names ParticleManagerUpdateGameJobEntryPoint and
// ParticleManagerUpdateRenderJobEntryPoint [N] by the static initialiser 0x8d06e0.
//
// Particle references are {slot pointer, generation} pairs (Unk_ParticleRef); the setters
// below take the manager's reader lock (+0x10), check that the manager is enabled (+0xf15)
// and that the slot still holds an instance of that generation, then write the instance.
//
// This file holds 74 of the 81 functions: all 55 from 0x8cd110 on except the static
// initialiser, and 20 of the 26 below it (SpawnGroup, KickRaycasts, UpdateRaycasts, the game
// job entry point and kick, the manager setup 0x8c5050, the def re-resolve 0x8c6110, the
// instance clock pass 0x8c7180, the root-data copy list 0x8c8170, the level reset 0x8cbd80,
// the field / slot / tracker passes).  Callers still missing are
// declared at the top with the signatures the code here shows (sub_08ca140, sub_08cc530).
//
// render-58 added five more (UpdateRenderEvents 0x8ca140, UpdateRegions 0x8cb3e0, the game
// update 0x8cc530, the manager initialisation 0x8c5200, UpdateBlocks 0x8c6630); the static
// initialiser 0x8d06e0 is render-1's.  render-58 moved the hash-table value types and typedefs
// above sub_08c5200, which initialises the tables.
//
// render-84 added UpdateEvents 0x8c8630 (the last one; all 81 functions are present).  It walks
// the engine's game event buffer (engine +0x60) and handles the event types 0 (sound + tracker),
// 1 (child group + owner event), 2 (tracked sound moves), 4 (collision: surface-dependent group
// + owner event) and 5 (child group bound like the instance); the event record is the
// file-local Unk_PartGameEvent (layout INFERRED from this one function).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>
#include <math.h>
#include <stdio.h>               // snprintf (UpdateEvents)

#include "unk/assert.h"           // RECON_ASSERT
#include "unk/hashtable.h"        // Unk_HashTable (the manager's three tables)
#include "unk/startup.h"          // Unk_JobHandle, Unk_JobDesc, Unk_AllocContext, sub_0c6acc0, sub_0c6ad30, g_1524a70
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/process-handle.h"   // Unk_ProcessHandle (the tables' process refs)
#include "unk/process.h"          // Unk_1524a70_18
#include "unk/game-object.h"      // Unk_ParticleRef, g_16970f0, sub_0927c10 and the setter prototypes
#include "unk/level.h"           // EntitySpawner, sub_07a0730, sub_0796fb0, Unk_GetPropStringId
#include "unk/ndlib-util.h"       // sub_09b1f00, GetCurrentFrameNumber, Unk_LevelSet, sub_0bef090
#include "../../../ndlib/memory/relocatable-heap.h"   // RelocatableHeapRecord (root-data records)
#include "unk/memory.h"           // Unk_SpinLockAcquire / Unk_SpinLockRelease (SpawnGroup)
#include "unk/camera.h"           // sub_074a020 (camera locator, sub_08c7180)
#include "unk/ndphys.h"           // the cast-job calls of KickRaycasts
#include "unk/ndlib-io.h"         // sub_0c6a740
#include "unk/script.h"           // sub_0bbdbf0
#include "unk/particle-ngen.h"    // Unk_ParticleMgr, Unk_PartEngine, SpawnEffect, sub_0b846d0, sub_0b84730
#include "unk/region.h"           // sub_07ff760, sub_07ffa00, g_1647396 (UpdateRegions)
#include "unk/render.h"
#include "unk/msg.h"              // ScopedTempAllocator (UpdateBlocks)
#include "unk/ndlib-fx.h"         // DynamicGameLight (UpdateRenderEvents)
#include "unk/joint-modifiers.h"   // UnkLoc_Transform           // UpdateRender, DrawSetup, DrawPass, sub_0b81a60, sub_0b82070, sub_0c6b160
#include "unk/job.h"            // Unk_JobNameRecord, sub_0002570 (static initialiser)
#include "unk/game-ai.h"          // g_1519620 surface names (UpdateEvents)
#include "unk/sfx-process.h"      // sub_0703250 (UpdateEvents)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/particle/particle.cpp";

// Same-TU functions defined above 0x8cd110 (not in this file yet).
void sub_08ca140(Unk_ParticleMgr* pMgr);   // 0x8ca140; only rdi is read [V abi]
void sub_08cc530(Unk_ParticleMgr* pMgr, Unk_JobHandle* pCounter, bool flag);   // game update; rdx 32-bit [V abi]
// Passes of the game update (sub_08cc530) that have no definition in this file yet.
void sub_08c8630(Unk_ParticleMgr* m);
// Defined below sub_08cc530 (its body is inlined there).
uint8_t* sub_08ccd90(Unk_ParticleMgr* m, Unk_JobHandle* pCounter);
// Defined below (SpawnGroup comes first in the image).  SpawnGroup takes the owner handle as
// two registers (rcx, r8d: Unk_ProcessHandle by value) [V abi 0x8c9b00].
bool SpawnFields(Unk_ParticleMgr* m, Unk_PartDef* pDef, uint16_t slot);
Unk_ParticleRef sub_08cd700(Unk_ParticleMgr* m, const BoundFrame* pFrame, StringId32 spawnerId,
                            const Unk_ProcessHandle* pOwner, Unk_MpGroupDef* pGroupDef,
                            const char* file, int line);
int32_t sub_08cd6a0(void);
bool sub_08cda60(Unk_ParticleMgr* m, Unk_ParticleRef ref, const EntitySpawner* pSpawner);
// Defined below (unlocked forms, inlined into sub_08cda60).
bool sub_08ce110(void* pMgr, const Unk_ParticleRef* pRef, uint32_t id, float f);
bool sub_08cedf0(void* pMgr, const Unk_ParticleRef* pRef, bool a, bool b);

static inline Unk_ParticleMgr* Mgr(void* p)
{
    return (Unk_ParticleMgr*)p;
}

// The UpdateRender input block of the current frame: frame parameters +0x130.  Its byte +0x09
// enables the particle draws; +0x1d8 and +0x1e0 are job counters.  [V] offsets; roles [I].
static inline uint8_t* FrameRenderInput()
{
    return *(uint8_t**)(sub_09b1f00() + 0x130);
}
static inline Unk_JobHandle* InputCounter(uint8_t* pInput, uint32_t off)
{
    return *(Unk_JobHandle**)(pInput + off);
}

// Reader side of the manager lock (+0x10): bit 63 is held by a writer.  [V]
static inline void AcquireRead(Unk_ParticleMgr* m)
{
    for (;;) {
        const int64_t cur = m->m_lock & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(&m->m_lock, cur, cur + 1) == cur)
            break;
    }
    _mm_lfence();
}
static inline void ReleaseRead(Unk_ParticleMgr* m)
{
    _mm_sfence();
    __sync_fetch_and_sub(&m->m_lock, (int64_t)1);
}

// The instance a reference designates, or NULL when the manager is disabled, the reference is
// empty or the slot holds another generation.  [V] (every setter below)
static inline Unk_ParticleInst* Resolve(const Unk_ParticleMgr* m, const Unk_ParticleRef* pRef)
{
    if (!m->m_enabled)
        return NULL;
    if (pRef->m_p == NULL)
        return NULL;
    if (pRef->m_gen == 0)
        return NULL;
    Unk_ParticleInst* pInst = *(Unk_ParticleInst**)pRef->m_p;
    if (pInst == NULL)
        return NULL;
    if (pInst->field_00 != pRef->m_gen)
        return NULL;
    return pInst;
}
static inline Unk_ParticleInstCtl* Ctl(Unk_ParticleInst* pInst)
{
    return (Unk_ParticleInstCtl*)pInst;
}

// Slot of a named effect parameter: {data index, type} found in the hash table at +0x20 of the
// instance's draw list.  Types seen: 1 float, 3 vector.  [V]
static inline const uint16_t* FindParam(Unk_ParticleInst* pInst, uint32_t id)
{
    uint8_t* pList = (uint8_t*)pInst->m_pList;
    if (pList == NULL)
        return NULL;
    return (const uint16_t*)sub_0bbdbf0(*(const Unk_DcHashTable**)(pList + 0x20), id);
}

// Elapsed time in microseconds of the render update, stored at +0xa4 of the stats block.
static inline void StoreRenderTime(Unk_ParticleMgr* m, uint64_t start, float scale)
{
    const uint64_t end = __rdtsc();
    *(float*)((uint8_t*)m->m_pStats + 0xa4) = Unk_TicksToSeconds(end - start) * scale;
}

// Argument block of the render job (0x20 bytes, allocated by sub_08cd2e0).  [V]
struct Unk_PartRenderJobArgs
{
    Unk_ParticleMgr*     m_pMgr;     // +0x00
    uint64_t             m_08;       // +0x08 0
    uint8_t              m_10;       // +0x10 0
    uint8_t              pad_11[7];
    Unk_PartRenderInput* m_pInput;   // +0x18 frame parameters +0x130
};

// ---------------------------------------------------------------------------

// Store to a manager field that has no name in Unk_ParticleMgr yet (only sub_08c5050).
template <typename T>
static inline T& MgrField(Unk_ParticleMgr* m, uint32_t offset)
{
    return *(T*)((uint8_t*)m + offset);
}

// Effect group as SpawnGroup and sub_08cd700 read it: the object sub_08c4200 returns
// (Unk_MpGroupDef, whose layout module-pool.cpp keeps).  It is also the instance's
// m_pList (Unk_PartDrawList: parameter table +0x20).  Offsets [V]; names INFERRED.
struct Unk_PartGroupView
{
    uint8_t                pad_00[0x08];
    uint32_t               m_nameId;     // +0x08
    uint32_t               m_moduleId;   // +0x0c
    uint32_t               m_numIds;     // +0x10
    uint32_t               m_flags;      // +0x14 bit 1: not while the game says so (vf_48); bit 2: probe
    uint32_t               m_numData;    // +0x18 per-instance data in floats (root-data record size)
    uint32_t               pad_1c;
    const Unk_DcHashTable* m_pParams;    // +0x20 parameter table; 0x8f5a723 gives the probe offset
    const float*           m_pData;      // +0x28 initial per-instance data
    void*                  m_pNext;      // +0x30
    const uint32_t*        m_pIds;       // +0x38 def names
    Unk_PartDef**          m_ppDefs;     // +0x40 defs, filled by SpawnGroup
};

// Byte / word / float of a particle def outside the named Unk_PartDef members.  [V] offsets.
template <typename T>
static inline T& DefField(Unk_PartDef* pDef, uint32_t offset)
{
    return *(T*)((uint8_t*)pDef + offset);
}

// The game-interface query at vtable +0x48: unk/level.h declares vf_48 as void, but SpawnGroup
// tests its bool result.  [V] 0x8c9baf.
static inline bool GameIfaceQuery48()
{
    Unk_GameIface* p = (Unk_GameIface*)g_1524a70.field_00;
    typedef bool (*Fn)(Unk_GameIface*);
    return ((Fn)(*(void***)p)[9])(p);
}

// @func 0x008c5050
// Constructor-style setup of the manager (no callers in the image; the static initialiser
// 0x8d06e0 also constructs the ModulePool).  The four hash tables (+0xd38, +0xd80, +0xdc8 and
// +0xf30) start empty and uninitialised, the seed is 0x3619 and the 0x6c-byte options block
// at +0xf78 gets its defaults.  [V]
void sub_08c5050(Unk_ParticleMgr* m)
{
    __sync_lock_test_and_set(&m->m_lock, (int64_t)0);
    sub_08c1dd0(m->m_modules);
    sub_0bef070((Unk_LevelSet*)m->m_levels);
    __sync_lock_test_and_set(&m->m_spawnLock, (int64_t)0);
    m->field_a70 = 0;
    m->m_pSlotUse = NULL;
    static const uint32_t kTables[4] = {0xd38, 0xd80, 0xdc8, 0xf30};
    for (int i = 0; i < 4; ++i) {
        MgrField<void*>(m, kTables[i] + 0x00) = NULL;      // buckets
        MgrField<void*>(m, kTables[i] + 0x08) = NULL;      // dead list
        MgrField<uint32_t>(m, kTables[i] + 0x3c) = 0;      // bucket count
        MgrField<bool>(m, kTables[i] + 0x40) = false;      // initialised
    }
    sub_0935bc0((Unk_CastJob*)m->m_castJob);
    MgrField<uint64_t>(m, 0xf00) = 0;
    MgrField<uint64_t>(m, 0xf08) = 0;   // includes m_levelStamp
    m->field_f10 = 0;
    m->m_seed = 0x3619;
    MgrField<uint32_t>(m, 0xff0) = 0;
    MgrField<uint64_t>(m, 0xff8) = 0;
    __builtin_memset(&m->field_f78, 0, 0x6c);
    MgrField<uint64_t>(m, 0xf19) = 0;
    MgrField<uint64_t>(m, 0xf14) = 0;   // m_initialized, m_enabled, field_f18 .. field_f1b
    m->field_f78 = true;
    m->field_f79 = true;
    m->field_f7a = true;
    MgrField<bool>(m, 0xf80) = true;
    MgrField<bool>(m, 0xf81) = true;
    MgrField<bool>(m, 0xf92) = true;
    m->field_f91 = true;
    MgrField<float>(m, 0xfa0) = 20.0f;
    MgrField<float>(m, 0xfac) = 10.0f;
    MgrField<float>(m, 0xfb0) = 0.0f;
    MgrField<float>(m, 0xfc0) = 1.0f;
    MgrField<bool>(m, 0xfbc) = true;
    MgrField<uint32_t>(m, 0xfc8) = 7;
    MgrField<uint32_t>(m, 0xf98) = 0xf;
    MgrField<float>(m, 0xfd8) = -0.0161114391f;   // 0xbc83fc23
}

// ---- the manager's hash tables (layouts from the Insert instantiations at the end) ----

// Value of the +0xdc8 table (0x20 bytes, 16-byte aligned: it sits at node +0x20).  The game
// fills it in sub_08c8630 with a process ref and the manager's m_trackerStamp.  [V]
struct __attribute__((aligned(16))) Unk_PartTracker
{
    Unk_ProcessHandle m_ref;     // +0x00
    U32             m_stamp;   // +0x10
};

// Value of the +0xd38 table (0x30 bytes at node +0x18).  sub_08cb3e0 stores a pointer, two
// empty process refs and a U64.  Meaning of the fields UNRESOLVED.  [V] layout.
struct Unk_PartTableD38Value
{
    void*           field_00;   // +0x00
    Unk_ProcessHandle field_08;   // +0x08
    Unk_ProcessHandle field_18;   // +0x18
    uint64_t        field_28;   // +0x28
};

typedef Unk_HashTable<U32, Unk_PartTableD38Value> Unk_PartTableD38;   // m_tableD38
typedef Unk_HashTable<uint64_t, Unk_ProcessHandle>   Unk_PartTableD80;   // m_tableD80
typedef Unk_HashTable<U32, Unk_PartTracker>        Unk_PartTrackerTable;   // m_trackers

// Environment record of the manager's table +0xd08 (0x400 records of 0x120 bytes): two words,
// a 0xd0-byte block cleared at setup and on release (sub_08c7950), and a constant-buffer pool
// at +0xe0.  [V] (sub_08c5200, sub_08c7950); file-local, roles INFERRED.
struct Unk_PartEnvRec
{
    uint16_t        field_00;   // +0x00
    uint16_t        field_02;   // +0x02
    uint8_t         pad_04[0xc];
    uint8_t         m_10[0xd0]; // +0x10
    Unk_CBufferPool m_pool;     // +0xe0
};

// @func 0x008c5200
// Manager initialisation (caller GameInitInternal [N]).  Context 0x24 throughout: builds the
// particle engine (0x28a0 bytes, aligned 0x80, settings = the options block +0xf78) and the
// renderer (0x1e0 bytes), runs their setup, marks the manager initialised, allocates the 64
// field records and the slot use counts, clears the masks +0xa80..+0xcff, builds the 0x400
// environment records (pools set up with sub_0b62040(.., 3, 8) under the pushed context), then
// under the same context initialises the tracker (0x100), +0xd38 (0x400) and +0xd80 (0x20)
// tables, the module pool and the root data (0x400 records, 0x38000 bytes).  Last it clears
// +0xe10..+0xe1f, allocates the two buffers of 20 ray-cast requests, the cast job's memory
// (+0xf00, size +0xf08) and the job counter +0x30.  [V]
void sub_08c5200(Unk_ParticleMgr* m)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x24;
    Unk_PartEngine* pEngine = (Unk_PartEngine*)sub_0c81270(0x28a0, &ctx, 0x80);
    sub_0b830e0(pEngine, (Unk_PartEngineSettings*)&m->field_f78);
    m->m_pEngine = pEngine;
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x24;
    Unk_ParticleRenderer* pRenderer = (Unk_ParticleRenderer*)sub_0c81270(0x1e0, &ctx2, 0x80);
    sub_0b7f780(pRenderer);
    m->m_pRenderer = pRenderer;
    sub_0b83150(m->m_pEngine);
    sub_0b7f800(m->m_pRenderer);
    m->m_initialized = true;
    m->m_numFields = 0;
    Unk_AllocContext ctx3;
    ctx3.field_00 = 0x24;
    m->m_pFields = (Unk_PartFieldRec*)sub_0c812c0(0x800, &ctx3, 0x10);
    Unk_AllocContext ctx4;
    ctx4.field_00 = 0x24;
    m->m_pSlotUse = (uint16_t*)sub_0c812c0(0x800, &ctx4, 0x10);
    memset(m->m_pSlotUse, 0, 0x800);
    memset(m->m_maskA80, 0, 0x280);   // m_maskA80 .. m_maskC80
    Unk_AllocContext ctx5;
    ctx5.field_00 = 0x24;
    m->m_pPools = (uint8_t*)new (&ctx5, 0x10u) Unk_PartEnvRec[0x400];

    Unk_AllocContext ctx6;
    ctx6.field_00 = 0x24;
    PushAllocator(&ctx6, "", 0, "");
    for (uint32_t i = 0; i < 0x400; ++i) {
        Unk_PartEnvRec* pRec = &((Unk_PartEnvRec*)m->m_pPools)[i];
        pRec->field_00 = 0;
        pRec->field_02 = 0;
        __builtin_memset(pRec->m_10, 0, sizeof(pRec->m_10));
        sub_0b62040(&pRec->m_pool, 3, 8);
    }
    PopAllocator();

    Unk_AllocContext ctx7;
    ctx7.field_00 = 0x24;
    PushAllocator(&ctx7, "", 0, "");
    ((Unk_PartTrackerTable*)m->m_trackers)->Init(0x100, "", 0, "");
    ((Unk_PartTableD38*)m->m_tableD38)->Init(0x400, "", 0, "");
    ((Unk_PartTableD80*)m->m_tableD80)->Init(0x20, "", 0, "");
    sub_08c1f70((ModulePool*)m->m_modules);
    sub_0b7ac20(m->m_rootData, 0x400, 0x38000);
    PopAllocator();

    m->m_trackerStamp = 0;
    m->field_e14 = 0;
    m->m_numRayCasts = 0;
    m->m_rayCastBuf = 0;
    for (int b = 0; b < 2; ++b) {
        Unk_AllocContext ctxR;
        ctxR.field_00 = 0x24;
        uint8_t* pCasts = (uint8_t*)sub_0c812c0(0x780, &ctxR, 0x10);
        for (uint32_t i = 0; i < 20; ++i) {   // two empty handles per request [V]
            uint8_t* p = pCasts + i * 0x60;
            *(uint64_t*)(p + 0x40) = 0;
            *(uint32_t*)(p + 0x48) = 0;
            *(uint64_t*)(p + 0x50) = 0;
            *(uint32_t*)(p + 0x58) = 0;
        }
        m->m_pRayCasts[b] = (Unk_PartRayCast*)pCasts;
    }
    const uint32_t size = sub_0935c40((Unk_CastJob*)m->m_castJob, 0x14, 1, 0);
    MgrField<uint32_t>(m, 0xf08) = size;
    Unk_AllocContext ctx8;
    ctx8.field_00 = 0x24;
    MgrField<void*>(m, 0xf00) = sub_0c812c0(size, &ctx8, 0x10);
    m->m_pCounter30 = sub_0c6a5e0("", 0, "", 1);
}

// @func 0x008c6110
// Re-resolves the definitions after the module pool changed (caller sub_08cc530): every
// engine block with an owner gets its def again from its name (+0x18), trail defs (+0x198 = 5)
// their child def (property 0xf19e22dc of +0x1a8, stored at +0x1b0); every field record its
// def; every live instance (mask +0xa80) its group, keeping the old group pointer at +0x38
// (moved into the pool's new block when it lay in the old one: pool +0x860 old base, +0x868
// new base, +0x870 size).  When the group changed, the instance's probe flag (0x80) and probe
// offset follow the new group and the group's def array is filled.  [V]
void sub_08c6110(Unk_ParticleMgr* m)
{
    Unk_PartBlockIter it(m->m_pEngine->m_pBlocks);
    for (Unk_PartBlock* pBlock = (it.m_pBegin != NULL) ? it.Begin() : NULL; pBlock != NULL;
         pBlock = it.Next()) {
        if (pBlock->field_0e == 0 && !(pBlock->field_08 & 1))
            continue;
        sub_0b7ae00(m->m_rootData, pBlock->m_slot);
        Unk_PartDef* pDef = (Unk_PartDef*)sub_08c4120(m->m_modules, *(const uint32_t*)((uint8_t*)pBlock + 0x18));
        pBlock->field_00 = (uint64_t)pDef;
        if (pDef == NULL || DefField<uint16_t>(pDef, 0x198) != 5)
            continue;
        const Unk_DcHashTable* pProps = DefField<const Unk_DcHashTable*>(pDef, 0x1a8);
        uint32_t id = 0;
        if (pProps != NULL) {
            const uint32_t* p = (const uint32_t*)sub_0bbdbf0(pProps, 0xf19e22dc);
            if (p != NULL)
                id = *p;
        }
        DefField<void*>(pDef, 0x1b0) = sub_08c4120(m->m_modules, id);
    }

    for (uint32_t i = 0; i < m->m_numFields; ++i)
        m->m_pFields[i].m_pDef = (Unk_PartDef*)sub_08c4120(m->m_modules, m->m_pFields[i].field_04);

    for (Unk_BitArrayIter bit((const Unk_BitArray1024*)m->m_maskA80); bit.Valid(); bit.Next()) {
        uint8_t* p = (uint8_t*)sub_0b7ae00(m->m_rootData, (uint32_t)bit.m_index);
        Unk_ParticleInst* pInst = (Unk_ParticleInst*)p;
        Unk_PartGroupView* pGroup =
            (Unk_PartGroupView*)sub_08c4200((const ModulePool*)m->m_modules, *(const uint32_t*)(p + 0x40));
        uint64_t old = (uint64_t)pInst->m_pList;
        const uint64_t size = MgrField<uint64_t>(m, 0x8b8);
        if (size != 0 && old >= MgrField<uint64_t>(m, 0x8a8) && old < MgrField<uint64_t>(m, 0x8a8) + size)
            old = old - MgrField<uint64_t>(m, 0x8a8) + MgrField<uint64_t>(m, 0x8b0);
        *(uint64_t*)(p + 0x38) = old;
        pInst->m_pList = (Unk_PartDrawList*)pGroup;
        if (pGroup == NULL || (uint64_t)pGroup == old)
            continue;
        const uint32_t probe = pGroup->m_flags << 5;
        pInst->m_flags = (uint16_t)((pInst->m_flags & 0xff7f) | (probe & 0x80));
        uint8_t ofs = 0;
        if ((int8_t)probe < 0) {
            const uint8_t* q = (const uint8_t*)sub_0bbdbf0(pGroup->m_pParams, 0x8f5a723);
            if (q != NULL)
                ofs = *q;
        }
        pInst->m_probeOfs = ofs;
        for (uint32_t i = 0; i < pGroup->m_numIds; ++i)
            pGroup->m_ppDefs[i] = (Unk_PartDef*)sub_08c4120(m->m_modules, pGroup->m_pIds[i]);
    }
}

// Rotation rows of quaternion q (w lanes cleared), the sequence inlined at 0x8c6b9f and
// 0x8c6c7a (as UnkP_QuatTerms / UnkP_QuatRows of the ndlib particle files, file-local there):
// off-diagonal sums a, differences b and diagonal d; rows (d.x, a.y, b.z), (b.x, d.y, a.z),
// (a.x, b.y, d.z).
static inline void QuatRows(__m128 q, __m128* pRows)
{
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9);
    const __m128 zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    const __m128 zero = _mm_setzero_ps();
    const __m128 a = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2)), zero, 8);
    const __m128 b = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2)), zero, 8);
    const __m128 d = _mm_blend_ps(
        _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12)), zero, 8);
    pRows[0] = _mm_blend_ps(_mm_blend_ps(a, d, 1), b, 4);
    pRows[1] = _mm_blend_ps(_mm_blend_ps(d, b, 1), a, 4);
    pRows[2] = _mm_blend_ps(_mm_blend_ps(b, a, 1), d, 4);
}

// Size of one particle of 'pDef' in 16-byte units (the formula of the ngen update jobs):
// 0x40 bytes with def flag bit 20, 0x40 for type 5 (+0x198), 0x10 for types 3 and 4, the
// flag-8 area ((+0x131 * 16 + 0x3f) & 0x1ff0), plus the def byte +0x48.  [V 0x8c6896]
static inline uint32_t ParticleUnits(const Unk_PartDef* pDef)
{
    const uint64_t flags = pDef->m_flags;
    const uint16_t type = DefField<uint16_t>(const_cast<Unk_PartDef*>(pDef), 0x198);
    uint64_t bytes = ((flags >> 14) & 0x40) + (uint64_t)(type == 5) * 0x40;
    const uint64_t extra =
        (flags & 8) ? (((uint32_t)DefField<uint8_t>(const_cast<Unk_PartDef*>(pDef), 0x131) << 4) + 0x3f) & 0x1ff0 : 0;
    bytes |= (uint16_t)(type - 3) < 2 ? 0x10 : 0;
    return (uint32_t)(((bytes + extra) >> 4) + pDef->field_48);
}

// Collision record of a particle (0x40 bytes, at (def +0x48 + 4 for type 5) units after the
// particle when the def has flag bit 20): +0x00 frame of the last cast (-1 none), +0x04 its
// request index, +0x08 / +0x10 / +0x20 / +0x28 / +0x30 / +0x38 exchanged with the request's
// +0x30 / +0x20 / +0x40 / +0x48 / +0x50 / +0x58.  [V] offsets; roles INFERRED.
static inline void CopyCastFields(uint8_t* pDst, uint32_t dst10, uint32_t dst08, uint32_t dst20, uint32_t dst28,
                                  uint32_t dst30, uint32_t dst38, const uint8_t* pSrc, uint32_t src10,
                                  uint32_t src08, uint32_t src20, uint32_t src28, uint32_t src30, uint32_t src38)
{
    _mm_storeu_ps((float*)(pDst + dst10), _mm_loadu_ps((const float*)(pSrc + src10)));
    *(uint64_t*)(pDst + dst08) = *(const uint64_t*)(pSrc + src08);
    *(uint32_t*)(pDst + dst28) = *(const uint32_t*)(pSrc + src28);
    *(uint64_t*)(pDst + dst20) = *(const uint64_t*)(pSrc + src20);
    *(uint32_t*)(pDst + dst38) = *(const uint32_t*)(pSrc + src38);
    *(uint64_t*)(pDst + dst30) = *(const uint64_t*)(pSrc + src30);
}

// @func 0x008c6630
// UpdateBlocks [N assert function name] (caller sub_08cc530, timed into stats +0x9c).  Clears
// the slot use counts and m_slotMask, swaps the ray-cast buffers and resets +0xe14 and the
// request count.  Every engine block with a def gets its root data; a block that is alive
// (+0x08 bit 0) or has particles counts its alive bit plus its particle count over the
// particle size in m_pSlotUse and sets its slot in m_slotMask (def flag 0x4000000 with +0xf1d
// empties it first).  Blocks of defs with flag 0x80000 (collision) are listed: 'init' when the
// def has flag 0x200000 or the block bit 0x2000, else 'update' (at most kMaxCollBlocks = 0x400
// each, asserted after the walk).  For every listed block, each particle with flag 0x100 takes
// the result of its last request from the previous buffer (clearing 0x100); while fewer than
// 20 requests are queued, a particle with flag 0x1000 whose last cast is older than
// ((+0xe14 + 19) / 20) clock steps (or never, or def flag 0x200000) queues a new request: its
// position and velocity through the locator rows chosen by the def byte +0x4c (1 parent
// space, 2 world locator, else identity), the velocity replaced by (0, -1, 0) when its squared
// length is below 1e-5, the filter words from def +0xf0 -> +0x30 (low word inverted).  +0xe14
// counts the particles with flag 0x1000 or in a 0x2000 block.  The collision record pointer is
// NULL for defs without flag bit 20, and is dereferenced anyway (original behaviour, kept).  [V]
void sub_08c6630(Unk_ParticleMgr* m)
{
    memset(m->m_pSlotUse, 0, 0x800);
    __builtin_memset(m->m_slotMask, 0, sizeof(m->m_slotMask));
    const uint8_t* pClock = (const uint8_t*)MgrField<void*>(m, 0x40);
    const uint32_t frame = *(const uint32_t*)(pClock + 0x10);
    const uint32_t step = *(const uint32_t*)(pClock + 0x1c);
    const uint64_t pending = (uint32_t)(m->field_e14 + 19);
    const uint32_t buf = m->m_rayCastBuf;
    m->m_rayCastBuf = buf ^ 1;
    MgrField<uint64_t>(m, 0xe14) = 0;   // field_e14 and m_numRayCasts
    const uint8_t* pResults = (const uint8_t*)m->m_pRayCasts[buf];
    uint8_t* pRequests = (uint8_t*)m->m_pRayCasts[buf ^ 1];

    ScopedTempAllocator tmp("", 0, "");
    Unk_PartBlock** pInit = (Unk_PartBlock**)sub_0c810b0(0x2000, 0x10);
    Unk_PartBlock** pUpdate = (Unk_PartBlock**)sub_0c810b0(0x2000, 0x10);
    uint64_t initSize = 0;
    uint64_t updateSize = 0;
    Unk_PartBlockIter it(m->m_pEngine->m_pBlocks);
    if (it.m_pBegin != it.m_pEnd && it.m_pBegin != NULL) {
        Unk_PartBlock* pBlock = it.Begin();
        while (pBlock != NULL) {
            Unk_PartBlock* pNext = it.Next();
            _mm_prefetch((const char*)pNext, _MM_HINT_T0);
            pBlock->m_pRootData = (Unk_PartRootData*)sub_0b7ae00(m->m_rootData, pBlock->m_slot);
            const Unk_PartDef* pDef = (const Unk_PartDef*)pBlock->field_00;
            if (pDef != NULL) {
                if ((pDef->m_flags & 0x4000000) && MgrField<bool>(m, 0xf1d)) {
                    pBlock->field_0e = 0;
                    pBlock->field_08 &= 0xfe;
                }
                const uint32_t word = *(const uint32_t*)&pBlock->field_08;
                if ((uint16_t)((word & 1) | pBlock->field_0e) != 0) {
                    m->m_pSlotUse[word >> 16] += word & 1;
                    m->m_pSlotUse[pBlock->m_slot] += (uint16_t)(pBlock->field_0e / (uint64_t)ParticleUnits(pDef));
                    m->m_slotMask[pBlock->m_slot >> 6] |= (uint64_t)1 << (pBlock->m_slot & 63);
                    const uint64_t flags = pDef->m_flags;
                    if (flags & 0x80000) {
                        if ((flags & 0x200000) || (*(const uint16_t*)&pBlock->field_08 & 0x2000))
                            pInit[initSize++] = pBlock;
                        else
                            pUpdate[updateSize++] = pBlock;
                    }
                }
            }
            pBlock = pNext;
        }
        RECON_ASSERT(initSize < 0x400, "initSize < kMaxCollBlocks", s_file, "UpdateBlocks", 0x19b);
        RECON_ASSERT(updateSize < 0x400, "updateSize < kMaxCollBlocks", s_file, "UpdateBlocks", 0x19c);
    }

    const uint32_t total = (uint32_t)updateSize + (uint32_t)initSize;
    if (total == 0)
        return;
    const uint32_t interval = (uint32_t)(pending / 20) * step;
    for (uint64_t i = 0; (uint32_t)i != total; ++i) {
        Unk_PartBlock* pBlock = i < initSize ? pInit[i] : pUpdate[i - initSize];
        const uint32_t word = *(const uint32_t*)&pBlock->field_08;
        const Unk_PartDef* pDef = (const Unk_PartDef*)pBlock->field_00;
        uint8_t* pInst = (uint8_t*)sub_0b7ae00(m->m_rootData, word >> 16);

        __m128 rows[4];
        const uint8_t space = DefField<uint8_t>(const_cast<Unk_PartDef*>(pDef), 0x4c);
        if (space == 1 || space == 2) {
            Locator loc;
            if (space == 1)
                loc = (pInst[5] & 8) ? *(const Locator*)(pInst + 0x110)
                                     : *((BoundFrame*)(pInst + 0x90))->GetParentSpace();
            else
                loc = (pInst[5] & 8) ? *(const Locator*)(pInst + 0x130)
                                     : ((BoundFrame*)(pInst + 0x90))->GetLocatorWs();
            QuatRows(loc.m_rot.m, rows);
            rows[3] = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
        } else {
            rows[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
            rows[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
            rows[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
            rows[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        }

        const uint32_t units = ParticleUnits(pDef);
        const uint16_t numSlots = pBlock->field_0e;
        if (numSlots == 0)
            continue;
        const uint32_t inBuild = word & 0x2000;
        uint8_t* pParticles = (uint8_t*)pBlock + 0x30;
        for (uint32_t j = 0; j < numSlots; j += units) {
            uint8_t* pPart = pParticles + (uint64_t)j * 16;
            uint16_t pflags = *(uint16_t*)(pPart + 4);
            uint8_t* pRec = NULL;
            if (pDef->m_flags & 0x100000)
                pRec = pPart + ((uint64_t)pDef->field_48 + (DefField<uint16_t>(const_cast<Unk_PartDef*>(pDef), 0x198) == 5 ? 4 : 0)) * 16;
            if (pflags & 0x100) {
                const uint8_t* pRes = pResults + (uint64_t)*(const uint16_t*)(pRec + 4) * 0x60;
                CopyCastFields(pRec, 0x10, 0x08, 0x20, 0x28, 0x30, 0x38, pRes, 0x20, 0x30, 0x40, 0x48, 0x50, 0x58);
                pflags = *(uint16_t*)(pPart + 4) & 0xfeff;
                *(uint16_t*)(pPart + 4) = pflags;
            }
            const uint32_t n = m->m_numRayCasts;
            if ((uint64_t)n <= 0x13 && (pflags & 0x1000) &&
                ((DefField<uint8_t>(const_cast<Unk_PartDef*>(pDef), 0x42) & 0x20) || *(const int32_t*)pRec == -1 ||
                 frame - *(const uint32_t*)pRec >= interval)) {
                const __m128 p = _mm_loadu_ps((const float*)(pPart + 0x10));
                const __m128 pos = _mm_add_ps(rows[3], _mm_add_ps(_mm_mul_ps(rows[2], UnkV_Splat2(p)),
                                                                  _mm_add_ps(_mm_mul_ps(rows[0], UnkV_Splat0(p)),
                                                                             _mm_mul_ps(rows[1], UnkV_Splat1(p)))));
                const __m128 v = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(),
                                                                  _mm_loadu_si128((const __m128i*)(pPart + 0x20)), 0x3f));
                const __m128 vel = _mm_add_ps(_mm_mul_ps(rows[2], UnkV_Splat2(v)),
                                              _mm_add_ps(_mm_mul_ps(rows[0], UnkV_Splat0(v)),
                                                         _mm_mul_ps(rows[1], UnkV_Splat1(v))));
                const __m128 sq = _mm_mul_ps(vel, vel);
                const __m128 dot = _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(sq), 1)),
                                              _mm_add_ps(sq, _mm_permute_ps(sq, 0x39)));
                const __m128 dir = 1e-5f > _mm_cvtss_f32(dot) ? _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f) : vel;
                uint8_t* pReq = pRequests + (uint64_t)n * 0x60;
                const uint64_t filter = *(const uint64_t*)(DefField<uint8_t*>(const_cast<Unk_PartDef*>(pDef), 0xf0) + 0x30);
                _mm_storeu_ps((float*)pReq, pos);
                _mm_storeu_ps((float*)(pReq + 0x10), dir);
                CopyCastFields(pReq, 0x20, 0x30, 0x40, 0x48, 0x50, 0x58, pRec, 0x10, 0x08, 0x20, 0x28, 0x30, 0x38);
                *(uint32_t*)(pReq + 0x38) = ~(uint32_t)filter;
                *(uint32_t*)(pReq + 0x3c) = (uint32_t)(filter >> 32);
                *(uint16_t*)(pRec + 4) = (uint16_t)m->m_numRayCasts;
                *(uint32_t*)pRec = frame;
                const uint32_t idx = m->m_numRayCasts;
                pflags = *(uint16_t*)(pPart + 4) | 0x100;
                *(uint16_t*)(pPart + 4) = pflags;
                m->m_numRayCasts = idx + 1;
            }
            m->field_e14 += ((pflags & 0x1000) | inBuild) != 0;
        }
    }
}

// @func 0x008c7000
// Per-frame field pass: refreshes each field record's root-data pointer and drops the records
// whose definition is gone, whose root data is flagged ended (+0x04 bits 0-1) or that have
// outlived the definition's lifetime (+0x190 seconds, when positive; ages are clock ticks of
// 1/300 s).  A dropped record is replaced by the last one.  The kept ones count one use of
// their slot and sum the definition byte +0x9f; the result goes to the engine (sub_0b849a0).
// Caller sub_08cc530.  [V]
void sub_08c7000(Unk_ParticleMgr* m)
{
    uint32_t total = 0;
    for (uint32_t i = 0; i < m->m_numFields; ++i) {
        Unk_PartFieldRec* pFields = m->m_pFields;
        Unk_PartRootDataHdr* pRoot = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, pFields[i].m_slot);
        pFields[i].m_pRootData = pRoot;
        const uint8_t* pDef = (const uint8_t*)pFields[i].m_pDef;
        const bool hasLifetime = pDef != NULL && *(const float*)(pDef + 0x190) > 0.0f;
        const uint32_t age = pRoot->field_18 - pRoot->field_14;
        if (pDef == NULL || (hasLifetime && (float)age / 300.0f > *(const float*)(pDef + 0x190)) ||
            (pRoot->field_04 & 3)) {
            --i;
            const uint32_t last = --m->m_numFields;
            Unk_PartFieldRec* pAll = m->m_pFields;
            pAll[i + 1].field_00 = pAll[last].field_00;
            pAll[i + 1].m_slot = pAll[last].m_slot;
            pAll[i + 1].field_04 = pAll[last].field_04;
            pAll[i + 1].m_seed = pAll[last].m_seed;
            pAll[i + 1].m_pDef = pAll[last].m_pDef;
            pAll[i + 1].m_pRootData = pAll[last].m_pRootData;
        } else {
            total += pDef[0x9f];
            m->m_pSlotUse[pFields[i].m_slot]++;
            m->m_slotMask[pFields[i].m_slot >> 6] |= (uint64_t)1 << (pFields[i].m_slot & 63);
        }
    }
    sub_0b849a0(m->m_pEngine, m->m_numFields, total, (Unk_PartGlobalField*)m->m_pFields);
}

// @func 0x008c7180
// Per-frame instance clock and frame pass (caller sub_08cc530).  Steps the root-data heap,
// then for every live slot (mask +0xa80):
//  - in use (m_slotMask): advances the instance time (+0x18) by its scaled step -- the time
//    scale (+0x20, 8.8) times +0x1e times the global scale +0xfc0, times the clock's step
//    (+0x1c), kept in 1/16 units with the remainder at +0x1c; the clock is the object at
//    +0x40 when the instance has flag 0x40 and +0xfbc is set, else the one at +0x38, and
//    nothing advances before the start time (+0x14).  Then it drops m_pLocList unless flag
//    0x1000 is set (clearing the flag); an unbound frame takes the camera's position (flag
//    0x200) or rotation (0x400) and gets flag 4.  Unless the instance is static (0x800
//    without 4) its previous / parent / world locators are refreshed and flag 0x800 set.
//  - not in use and not yet stamped (+0xb80): stamps it as sub_08c78f0 does.
// Finally every used instance gets flag 0x20.  [V]
void sub_08c7180(Unk_ParticleMgr* m)
{
    sub_0b7acb0(m->m_rootData);
    const Locator cam = sub_074a020(0);
    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_maskA80); it.Valid(); it.Next()) {
        const uint32_t slot = (uint32_t)it.m_index;
        const uint32_t word = slot >> 6;
        const uint64_t bit = (uint64_t)1 << (slot & 63);
        if (!(m->m_slotMask[word] & bit)) {
            if (!(m->m_maskB80[word] & bit)) {
                Unk_PartRootDataHdr* pRoot = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, slot);
                pRoot->field_48 = GetCurrentFrameNumber();
                m->m_maskC00[word] |= bit;
                m->m_maskB80[word] |= bit;
                m->field_f1e = true;
            }
            continue;
        }
        uint8_t* p = (uint8_t*)sub_0b7ae00(m->m_rootData, slot);
        Unk_ParticleInst* pInst = (Unk_ParticleInst*)p;
        const uint16_t flags = pInst->m_flags;
        const uint8_t* pClock = (const uint8_t*)((flags & 0x40) && MgrField<bool>(m, 0xfbc)
                                                     ? MgrField<void*>(m, 0x40)
                                                     : m->field_38);
        uint32_t acc = 0;
        if (*(const int32_t*)(pClock + 0x10) - *(const int32_t*)(p + 0x14) > 0) {
            const float scaled = (float)(int32_t)(*(const uint16_t*)(p + 0x20) * *(const uint16_t*)(p + 0x1e)) *
                                 MgrField<float>(m, 0xfc0);
            acc = (((uint32_t)(int64_t)scaled >> 8) * *(const uint32_t*)(pClock + 0x1c) >> 4) +
                  (*(const uint16_t*)(p + 0x1c) & 0xf);
        }
        *(uint16_t*)(p + 0x1c) = (uint16_t)acc;
        *(int32_t*)(p + 0x18) += (acc >> 4) & 0xfff;
        Ctl(pInst)->m_pLocList = (flags & 0x1000) ? Ctl(pInst)->m_pLocList : NULL;
        pInst->m_flags = flags & 0xefff;

        BoundFrame* pFrame = &pInst->m_frame;
        if (pFrame->IsValid()) {
            pInst->m_flags |= 4;
        } else {
            if (pInst->m_flags & 0x200) {
                const Unk_Vec4 pos = cam.m_pos;
                pFrame->sub_0a7c000(pos);
                pInst->m_flags |= 4;
            }
            if (pInst->m_flags & 0x400) {
                const Unk_Vec4 rot = cam.m_rot;
                pFrame->sub_0a7c0a0(rot);
                pInst->m_flags |= 4;
            }
        }
        if ((pInst->m_flags & 0x804) == 0x800)
            continue;
        Unk_ParticleInstCtl* c = Ctl(pInst);
        _mm_storeu_ps(c->m_prevPos, pFrame->m_loc.m_pos.m);
        _mm_storeu_ps(c->m_prevRot, pFrame->m_loc.m_rot.m);
        const Locator* pParent = pFrame->GetParentSpace();
        _mm_storeu_ps(c->m_parentPos, pParent->m_pos.m);
        _mm_storeu_ps(c->m_parentRot, pParent->m_rot.m);
        pInst->m_loc = pFrame->GetLocatorWs();
        pInst->m_flags |= 0x800;
    }
    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_slotMask); it.Valid(); it.Next()) {
        uint8_t* p = (uint8_t*)sub_0b7ae00(m->m_rootData, (uint32_t)it.m_index);
        p[4] |= 0x20;
    }
}

// @func 0x008c78f0
// Stamps a root-data record with the current frame and marks its slot in the masks +0xb80
// and +0xc00 (no callers in the image).
void sub_08c78f0(Unk_ParticleMgr* m, uint32_t slot)
{
    Unk_PartRootDataHdr* pRoot = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, slot);
    pRoot->field_48 = GetCurrentFrameNumber();
    const uint64_t bit = (uint64_t)1 << (slot & 63);
    m->m_maskC00[slot >> 6] |= bit;
    m->m_maskB80[slot >> 6] |= bit;
    m->field_f1e = true;
}

// @func 0x008c7950
// Per-frame slot pass (caller sub_08cc530).  Every slot in the mask +0xb80 whose root data
// was stamped (sub_08c78f0) too long ago -- the 64-bit value at +0x20 of the object at +0x30
// is not above minus the stamp -- is released: its environment slot is cleared, the slot
// moves to the free-later mask +0xc80 and leaves +0xa80 and +0xb80.  The walk re-reads the
// live mask word after each slot.  Then the U64 at +0x38 of every used slot's root data
// (m_slotMask) is reset.  [V]
void sub_08c7950(Unk_ParticleMgr* m)
{
    // Walk of m_maskB80 that re-reads the current word after each slot (bits up to the
    // current one are masked off).
    uint64_t slot = 0x400;
    for (uint32_t w = 0; w < 16; ++w) {
        if (m->m_maskB80[w] != 0) {
            const uint64_t low = m->m_maskB80[w] & (0 - m->m_maskB80[w]);
            slot = (((uint64_t)w << 6) | 63) - __builtin_clzll(low);
            break;
        }
    }
    while (slot < 0x400) {
        Unk_PartRootDataHdr* pRoot = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, (uint32_t)slot);
        const uint64_t word = slot >> 6;
        const uint64_t bit = (uint64_t)1 << (slot & 63);
        const int64_t limit = *(const int64_t*)((const uint8_t*)m->m_pCounter30 + 0x20);
        if (!(limit > -pRoot->field_48)) {
            m->m_maskB80[word] &= ~bit;
            sub_0b7add0(m->m_rootData, (uint32_t)slot);
            uint8_t* pEnv = *(uint8_t**)((uint8_t*)pRoot + 0x28);
            sub_0b62100((Unk_CBufferPool*)(pEnv + 0xe0));
            pEnv = *(uint8_t**)((uint8_t*)pRoot + 0x28);
            *(uint16_t*)(pEnv + 0) = 0;
            *(uint16_t*)(pEnv + 2) = 0;
            __builtin_memset(pEnv + 0x10, 0, 0xd0);
            m->m_maskC80[word] |= bit;
            m->m_maskA80[word] &= ~bit;
            m->field_f1e = true;
        }
        uint64_t rest = m->m_maskB80[word] & ~((bit - 1) | bit);
        uint64_t w = word;
        while (rest == 0 && ++w <= 15)
            rest = m->m_maskB80[w];
        if (rest == 0)
            break;
        slot = ((w << 6) | 63) - __builtin_clzll(rest & (0 - rest));
    }

    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_slotMask); it.Valid(); it.Next()) {
        uint8_t* pRoot = (uint8_t*)sub_0b7ae00(m->m_rootData, (uint32_t)it.m_index);
        *(uint64_t*)(pRoot + 0x38) = 0;
    }
}

// @func 0x008c7e90
// Frees the root data of every slot set in the mask +0xc80 (caller sub_08cc530).  The
// GetRootData and GetSize results are not used; the mask is not cleared here.  [V]
void sub_08c7e90(Unk_ParticleMgr* m)
{
    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_maskC80); it.Valid(); it.Next()) {
        const uint32_t slot = (uint32_t)it.m_index;
        sub_0b7ae00(m->m_rootData, slot);
        sub_0b7add0(m->m_rootData, slot);
        sub_0b7ad20(m->m_rootData, slot);
    }
}

// Root-data copy list built by sub_08c8170 (0x10 bytes, context 0x31): one 16-byte entry
// per live slot (mask +0xa80).  [V] layout; names INFERRED.
struct Unk_PartRootCopy
{
    uint32_t m_slot;    // +0x00
    uint32_t m_size;    // +0x04 the record's size (RelocatableHeapRecord::sub_0989c10)
    uint8_t* m_pData;   // +0x08
};
struct Unk_PartRootCopyHdr
{
    Unk_PartRootCopy* m_pEntries;   // +0x00 new[] of popcount(+0xa80) entries
    uint32_t          m_count;      // +0x08
    uint32_t          m_totalSize;  // +0x0c sizes rounded up to 16
};

// The object at manager +0x28 (returned by sub_08cd070): masks copied each frame by
// sub_08c8170.  [V] offsets.
struct Unk_PartFrameMasks
{
    uint8_t  pad_00[0x18];
    uint64_t m_live[16];    // +0x18 copy of +0xa80
    uint64_t m_used[16];    // +0x98 copy of m_slotMask
    uint64_t m_stamped[16]; // +0x118 copy of +0xc00
};

// @func 0x008c8170
// Lists the live root-data records (mask +0xa80) with their sizes for the frame copy, copies
// the masks +0xa80, +0xb00 and +0xc00 into the object at +0x28 and clears field_f1e.
// Caller sub_08cc530.  [V]
Unk_PartRootCopyHdr* sub_08c8170(Unk_ParticleMgr* m)
{
    const uint32_t numLive = ((const Unk_BitArray1024*)m->m_maskA80)->CountSetBits();
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    Unk_PartRootCopyHdr* pList = (Unk_PartRootCopyHdr*)sub_0c81190(sizeof(Unk_PartRootCopyHdr), &ctx);
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x31;
    Unk_PartRootCopy* pEntries =
        (Unk_PartRootCopy*)sub_0c811e0(((uint64_t)numLive << 4) & 0xffffffff0ull, &ctx2);
    pList->m_pEntries = pEntries;
    pList->m_count = 0;
    pList->m_totalSize = 0;
    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_maskA80); it.Valid(); it.Next()) {
        RelocatableHeapRecord* pRec = (RelocatableHeapRecord*)sub_0b7ad50(m->m_rootData, (uint32_t)it.m_index);
        uint8_t* pData = pRec->m_pMem;
        const uint32_t size = (uint32_t)pRec->sub_0989c10();
        const uint32_t n = pList->m_count++;
        pEntries[n].m_slot = (uint32_t)it.m_index;
        pEntries[n].m_size = size;
        pEntries[n].m_pData = pData;
        pList->m_totalSize += (size + 15) & ~15u;
    }
    Unk_PartFrameMasks* pMasks = (Unk_PartFrameMasks*)m->field_28;
    __builtin_memcpy(pMasks->m_live, m->m_maskA80, 0x80);
    __builtin_memcpy(((Unk_PartFrameMasks*)m->field_28)->m_used, m->m_slotMask, 0x80);
    __builtin_memcpy(((Unk_PartFrameMasks*)m->field_28)->m_stamped, m->m_maskC00, 0x80);
    if (m->field_f1e)
        m->field_f1e = false;
    return pList;
}

// ---- render-84: UpdateEvents (0x8c8630) ----

// Game event of the engine's game event buffer (engine +0x60), as UpdateEvents reads it.  Types
// 3 and 4 are 0x70 bytes, the others 0x30 (Next, particle-engine.h).  Only type 4 uses the
// fields from +0x40 on.  File-local (no other TU reads it here).  [V] offsets 0x8c8630.
// INFERRED: field names, roles and the 0x70-byte extent of type 4 (from Next's stride).
struct Unk_PartGameEvent
{
    uint16_t          m_type;     // +0x00 low 4 bits: type; bits 4-15 go into the tracker key
    uint16_t          m_inst;     // +0x02 root-data index of the emitting instance (GetRootData)
    uint32_t          m_defId;    // +0x04 def name (sub_08c4120); type 4: event parameter 5
    const Unk_Particle* m_pPart;  // +0x08 emitting particle or NULL; its word +0x08 is in the key
    Unk_Vec4          m_pos;      // +0x10 position in the instance's parent space
    Unk_Vec4          m_dir;      // +0x20 direction (types 1, 4, 5)
    Unk_Vec4          m_30;       // +0x30 type 4: second direction
    uint64_t          m_40;       // +0x40 type 4: low byte surface type (name table g_1519620),
                                  //       bits 8-47 flags (text of sub_08eb290)
    Unk_ProcessHandle m_hOther;   // +0x48 type 4: the process hit
    RigidBodyHandle   m_body;     // +0x58 type 4: the body hit
    uint8_t           pad_68[8];
};

// Byte / word / pointer of a particle instance (root data) outside the named members.  [V]
template <typename T>
static inline T& InstField(Unk_ParticleInst* pInst, uint32_t offset)
{
    return *(T*)((uint8_t*)pInst + offset);
}

// Tracker key of an event: instance index (bits 23-31), type word bits 4-15 (bits 16-27) and
// the particle's word +0x08 (bits 0-15, 0 without a particle).  [V 0x8c8821, 0x8c95a9]
static inline uint32_t TrackerKey(const Unk_PartGameEvent* ev, uint32_t partId)
{
    return ((uint32_t)ev->m_inst << 23) | partId | (((uint32_t)ev->m_type << 12) & 0xfff0000);
}

// Event::PushParam (.\ndlib/process/event.h, line 0xb8), inlined: a whole boxed value.
static inline void EvPush(Unk_Event* ev, const Unk_BoxedValue& v)
{
    RECON_ASSERT(ev->m_numParams < 0x40, "m_numParams < kMaxFixedParams", ".\\ndlib/process/event.h",
                 "PushParam", 0xb8);
    ev->m_params[ev->m_numParams] = v;
    ev->m_numParams++;
}
// The same for a 32-bit value: only the low value word and the type are stored.  [V 0x8c8e77]
static inline void EvPushU32(Unk_Event* ev, uint32_t value, uint32_t type)
{
    RECON_ASSERT(ev->m_numParams < 0x40, "m_numParams < kMaxFixedParams", ".\\ndlib/process/event.h",
                 "PushParam", 0xb8);
    Unk_BoxedValue* p = &ev->m_params[ev->m_numParams];
    *(uint32_t*)&p->m_value = value;
    p->m_type = type;
    ev->m_numParams++;
}

// Boxed pointer of the given type (sub_0becb40 stores the pointer).
static inline Unk_BoxedValue BoxPtr(void* ptr, uint32_t type)
{
    Unk_BoxedValue v;
    v.m_type = type;
    sub_0becb40((void**)&v, ptr);
    return v;
}
// Unused event parameter: value and type 0.
static inline Unk_BoxedValue BoxNone()
{
    Unk_BoxedValue v;
    v.m_value = 0;
    v.m_type = 0;
    return v;
}

// The game object's slot +0x418 (NdGameObject 0x7e5470): unk/game-object.h declares it as
// returning U32, but it returns a rigid body pointer (base +0x48 of +0x210 plus 0x120 * index,
// or slot +0x388) and is used as one here.  UNRESOLVED: correct the declaration.  [V 0x8c8aba]
static inline const RigidBody* ObjectBody(Process* p, uint32_t a)
{
    typedef const RigidBody* (*Fn)(Process*, uint32_t);
    return ((Fn)(*(void***)p)[0x418 / 8])(p, a);
}

// Defined below (SpawnGroup comes first in the image).
Unk_ParticleRef SpawnGroup(Unk_ParticleMgr* m, const BoundFrame* pFrame, StringId32 spawnerId,
                           Unk_ProcessHandleRec* rec, U32 pid, StringId32 effect, const char* file, int line);

// Effect id from the def's property table +0x1a8 (0 when absent).  [V]
static inline uint32_t DefPropId(Unk_PartDef* pDef, uint32_t key)
{
    const Unk_DcHashTable* pProps = DefField<const Unk_DcHashTable*>(pDef, 0x1a8);
    uint32_t id = 0;
    if (pProps != NULL) {
        const uint32_t* p = (const uint32_t*)sub_0bbdbf0(pProps, key);
        if (p != NULL)
            id = *p;
    }
    return id;
}

// @func 0x008c8630
// UpdateEvents [N assert function name 'UpdateEvents', "... in Game UpdateEvents()!"] (caller
// the game update sub_08cc530).  Walks the engine's game event buffer (engine +0x60, iterator
// sub_0b84a40 / Next) and, for every event whose def is loaded, places the event in the parent
// space of the emitting instance (root data +0x90) and handles it by type:
//   0  sound: when the debug filter shows the def, the def has flag 0x200 (+0x41 bit 1) and the
//      tracker table has a free node, spawns the sound +0x50 (or the spawner property
//      0x642c65b1 of the instance's spawner +0x0c) at the event position (sub_0703250 +
//      SpawnProcess), records the sound process in the tracker table under the event key with
//      m_trackerStamp, and sends it event 0x19fe6d8 with 1.0f.
//   1  spawn: for defs of kind 1 (+0x198) spawns the def's group 0xf19e22dc at the event locator
//      (sub_0b7eec0, unbound); then sends the instance owner (+0x60) event 0x591a621f with a new
//      BoundFrame (operator new, context 0xb) at the event position.
//   2  move sound: for defs with flag 0x200, refreshes the stamp of the event key's tracker and
//      sends its process event 0xf4e74c83 with the new position.
//   4  collision: for a finite position, formats "<surface> (<flags>)" (unused afterwards);
//      for defs of kind 2 spawns the group chosen by surface (snow 0x1b/0x1c/0x3f: 0xc9205dc3,
//      water 0x26: 0xd2313c20, else or when absent 0xf19e22dc), bound to the hit object's body
//      unless def +0x19c bit 0; then sends the instance owner event 0x103b61ee with a new
//      BoundFrame, both directions, the surface, the def id, the hit process and body.
//   5  spawn bound: spawns the group 0xf19e22dc at the event locator, bound like the instance.
//   3 and others assert.
// Names of the events and properties UNRESOLVED (hashes only).  [V]
void sub_08c8630(Unk_ParticleMgr* m)
{
    Unk_PartBlockRange range;
    sub_0b84a40(&range, m->m_pEngine->m_pBuffer60);
    char* pCur = range.m_pBegin;
    range.m_pCur = pCur;
    if (pCur == range.m_pEnd || pCur == NULL)
        return;
    Unk_PartTrackerTable* pTrackers = (Unk_PartTrackerTable*)m->m_trackers;
    do {
        const Unk_PartGameEvent* ev = (const Unk_PartGameEvent*)pCur;
        const uint32_t partId = ev->m_pPart != NULL ? ev->m_pPart->field_08 : 0;
        Unk_PartDef* pDef = (Unk_PartDef*)sub_08c4120(m->m_modules, ev->m_defId);
        if (pDef != NULL) {
            // The debug filter of UpdateRenderEvents (+0xf9c / +0xfa8); only type 0 uses it.
            bool visible = true;
            if (MgrField<bool>(m, 0xf9c)) {
                const uint32_t mode = MgrField<uint32_t>(m, 0xfa8);
                if (mode != 0) {
                    if (mode == 1)
                        visible = DefField<int32_t>(pDef, 0x40) >= 0;
                    else if (mode == 2)
                        visible = DefField<uint8_t>(pDef, 0x44) & 1;
                    else
                        visible = false;
                }
            }
            Unk_ParticleInst* pRoot = (Unk_ParticleInst*)sub_0b7ae00(m->m_rootData, ev->m_inst);
            const Locator* pSpace = pRoot->m_frame.GetParentSpace();
            const __m128 spacePos = pSpace->m_pos.m;
            const __m128 spaceRot = pSpace->m_rot.m;
            switch (ev->m_type & 0xf) {
            case 0: {
                if (!visible)
                    break;
                if (!(DefField<uint8_t>(pDef, 0x41) & 2))
                    break;
                if (pTrackers->m_pDeadList == NULL)
                    break;
                StringId32 soundId = DefField<uint32_t>(pDef, 0x50);
                const StringId32 spawnerId = InstField<uint32_t>(pRoot, 0xc);
                if (spawnerId != 0) {
                    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
                    if (pSpawner != NULL) {
                        const StringId32 id = Unk_GetPropStringId(pSpawner->m_pProps, 0x642c65b1);
                        if (id != 0)
                            soundId = id;
                    }
                }
                if (soundId == 0xfe04dfdc || soundId == 0)
                    break;
                const uint32_t key = TrackerKey(ev, partId);
                Unk_PartTracker tracker;
                tracker.m_ref.m_pRec = NULL;
                tracker.m_ref.m_id = 0;
                Unk_ProcessHandleRec* rec = NULL;
                const Unk_Vec4 pos(_mm_add_ps(UnkQ_Rotate(spaceRot, ev->m_pos.m), spacePos));
                alignas(16) uint8_t info[0x220];   // sound spawn info (sfx-process.cpp) [I size]
                sub_0703250(info, soundId, pos, 0);
                Process* pSound = sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
                U32 pid = 0;
                if (pSound != NULL) {
                    rec = pSound->m_pHandle;
                    pid = pSound->field_8c;
                }
                tracker.m_ref.m_pRec = rec;
                tracker.m_ref.m_id = pid;
                tracker.m_stamp = m->m_trackerStamp;
                pTrackers->Insert(key, tracker, 0);
                Unk_BoxedValue p0, p1 = BoxNone(), p2 = BoxNone(), p3 = BoxNone();
                const float one = 1.0f;
                __builtin_memcpy(&p0.m_value, &one, 4);
                p0.m_type = 6;
                Unk_BoxedValue ret;
                sub_0a71ca0(&ret, NULL, 0, 0x19fe6d8, rec, pid, &p0, &p1, &p2, &p3);
                break;
            }
            case 1: {
                const __m128 pos = _mm_add_ps(spacePos, UnkQ_Rotate(spaceRot, ev->m_pos.m));
                if (DefField<uint16_t>(pDef, 0x198) == 1) {
                    const Locator loc = sub_0b7eec0(pDef, pRoot, ev->m_pPart, Unk_Vec4(pos),
                                                    Unk_Vec4(UnkQ_Rotate(spaceRot, ev->m_dir.m)),
                                                    Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
                    const BoundFrame bf(loc, Unk_Binding());
                    SpawnGroup(m, &bf, 0, NULL, 0, DefPropId(pDef, 0xf19e22dc), NULL, 0);
                }
                Process* pOwner = Unk_ProcessFromHandle(InstField<Unk_ProcessHandleRec*>(pRoot, 0x60),
                                                        InstField<uint32_t>(pRoot, 0x68));
                if (pOwner == NULL)
                    break;
                Unk_AllocContext ctx;
                ctx.field_00 = 0xb;
                BoundFrame* pFrame = new (&ctx, 0x10)
                    BoundFrame(Locator(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), Unk_Binding());
                Unk_ProcessHandleRec* rec = pOwner->m_pHandle;
                const U32 pid = pOwner->field_8c;
                Unk_BoxedValue p0 = BoxPtr(pFrame, 0xd);
                Unk_BoxedValue p1 = BoxNone(), p2 = BoxNone(), p3 = BoxNone();
                Unk_BoxedValue ret;
                sub_0a71ca0(&ret, NULL, 0, 0x591a621f, rec, pid, &p0, &p1, &p2, &p3);
                break;
            }
            case 2: {
                if (!(DefField<uint8_t>(pDef, 0x41) & 2))
                    break;
                const uint32_t key = TrackerKey(ev, partId);
                Unk_PartTrackerTable::Iter it = pTrackers->Find(key);
                if (it.node == pTrackers->EndNode())
                    break;
                it.node->value.m_stamp = m->m_trackerStamp;
                Unk_Vec4 pos(_mm_add_ps(UnkQ_Rotate(spaceRot, ev->m_pos.m), spacePos));
                Unk_ProcessHandleRec* rec = it.node->value.m_ref.m_pRec;
                const U32 pid = it.node->value.m_ref.m_id;
                Unk_BoxedValue p0 = BoxPtr(&pos, 0xa);
                Unk_BoxedValue p1 = BoxNone(), p2 = BoxNone(), p3 = BoxNone();
                Unk_BoxedValue ret;
                sub_0a71ca0(&ret, NULL, 0, 0xf4e74c83, rec, pid, &p0, &p1, &p2, &p3);
                break;
            }
            case 4: {
                // A finite position (w taken as 1) only.  [V 0x8c96ab]
                const __m128 p = _mm_blend_ps(ev->m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
                const __m128 absMask = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));
                if (_mm_movemask_ps(_mm_cmplt_ps(_mm_and_ps(p, absMask), _mm_set1_ps(1e20f))) != 0xf)
                    break;
                const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
                if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(p, inf), inf)) != 0)
                    break;
                const char* surface = "invalid-data";
                Unk_Vec4 dir(UnkQ_Rotate(spaceRot, ev->m_dir.m));    // [rbp-0x490]
                Unk_Vec4 dir2(UnkQ_Rotate(spaceRot, ev->m_30.m));    // [rbp-0x4a0]
                uint64_t bits = ev->m_40;
                if ((uint8_t)bits <= 0x48)
                    surface = g_1519620[(uint8_t)bits];
                char flags[0x100];
                sub_08eb290(&bits, flags, 0x100);
                // The text is formatted and never read (a stripped debug print [I]).  [V 0x8c9876]
                char text[0x200];
                snprintf(text, 0x1ff, "%s (%s)", surface, flags[0] != 0 ? flags : "-");
                const __m128 pos = _mm_add_ps(UnkQ_Rotate(spaceRot, ev->m_pos.m), spacePos);
                if (DefField<uint16_t>(pDef, 0x198) == 2) {
                    const uint8_t type = (uint8_t)bits;
                    uint32_t id = 0;
                    if (type - 0x1b < 2u || type == 0x3f)
                        id = DefPropId(pDef, 0xc9205dc3);   // snow
                    else if (type == 0x26)
                        id = DefPropId(pDef, 0xd2313c20);   // water surface
                    if (id == 0)
                        id = DefPropId(pDef, 0xf19e22dc);
                    const RigidBody* pBody = NULL;
                    Process* pHit = Unk_ProcessFromHandle(ev->m_hOther.m_pRec, ev->m_hOther.m_id);
                    if (pHit != NULL && !(DefField<uint32_t>(pDef, 0x19c) & 1))
                        pBody = ObjectBody(pHit, 0);
                    // UNRESOLVED: the third vector is the event's raw +0x30, not the rotated copy
                    // used for the event below (as compiled).  [V 0x8c8b14]
                    const Locator loc = sub_0b7eec0(pDef, pRoot, ev->m_pPart, Unk_Vec4(pos), dir, ev->m_30);
                    const Unk_Binding binding(pBody);
                    const BoundFrame bf(loc, binding);
                    SpawnGroup(m, &bf, 0, NULL, 0, id, NULL, 0);
                }
                Process* pOwner = Unk_ProcessFromHandle(InstField<Unk_ProcessHandleRec*>(pRoot, 0x60),
                                                        InstField<uint32_t>(pRoot, 0x68));
                if (pOwner == NULL)
                    break;
                Unk_AllocContext ctx;
                ctx.field_00 = 0xb;
                BoundFrame* pFrame = new (&ctx, 0x10)
                    BoundFrame(Locator(pos, sub_0c6e230(dir, dir2, false).m), Unk_Binding());
                Unk_Event event;
                sub_00134e0(&event, 0x103b61ee, NULL, 0);
                EvPush(&event, BoxPtr(pFrame, 0xd));
                EvPush(&event, BoxPtr(&dir2, 0xb));
                EvPush(&event, BoxPtr(&dir, 0xb));
                EvPushU32(&event, (uint8_t)bits, 2);
                EvPushU32(&event, ev->m_defId, 3);
                Unk_ProcessHandle hit;
                hit.m_pRec = NULL;
                hit.m_id = 0;
                if (Process* pHit = Unk_ProcessFromHandle(ev->m_hOther.m_pRec, ev->m_hOther.m_id)) {
                    hit.m_pRec = pHit->m_pHandle;
                    hit.m_id = pHit->field_8c;
                }
                Unk_BoxedValue h;
                sub_0becb20(Unk_AsBoxed(&h), hit);
                EvPush(&event, h);
                const RigidBody* pHitBody = ev->m_body.ToBody() ? ev->m_body.ToBody() : NULL;
                EvPush(&event, BoxPtr((void*)pHitBody, 9));
                sub_0a72050(&event, pOwner, false);
                sub_0a72680(&event);
                break;
            }
            case 5: {
                const Locator loc = sub_0b7eec0(pDef, pRoot, ev->m_pPart,
                                                Unk_Vec4(_mm_add_ps(spacePos, UnkQ_Rotate(spaceRot, ev->m_pos.m))),
                                                Unk_Vec4(UnkQ_Rotate(spaceRot, ev->m_dir.m)),
                                                Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
                // Bound like the instance: the binding part of its frame.  [V 0x8c99da]
                const BoundFrame bf(loc, pRoot->m_frame);
                SpawnGroup(m, &bf, 0, NULL, 0, DefPropId(pDef, 0xf19e22dc), NULL, 0);
                break;
            }
            default:
                RECON_ASSERTF(false, NULL, s_file, "UpdateEvents", 0x418,
                              "Unhandled event type '%d' in Game UpdateEvents()!", ev->m_type & 0xf);
                break;
            }
        }
        // Next [N assert function name, particle-engine.h]: types 3 and 4 are 0x70 bytes.
        const uint32_t type = ev->m_type & 0xf;
        range.m_pCur = pCur = range.m_pCur + ((type - 3 < 2) ? 0x70 : 0x30);
        RECON_ASSERTF(pCur <= range.m_pEnd, "m_pCurrent <= m_pEnd", ".\\ndlib/render/particle/particle-engine.h",
                      "Next", 0x9d, "Error: Event traversal bug! current = %010llX, end = %010llX\n",
                      range.m_pCur, range.m_pEnd);
        pCur = range.m_pCur != range.m_pEnd ? range.m_pCur : NULL;
    } while (pCur != NULL);
}

// @func 0x008c9b00
// SpawnGroup [N assert function name]: under the spawn lock, creates an instance for the
// effect group 'effect' (sub_08cd700) and spawns every def of the group into it.  A def is
// skipped when its byte +0x180 has bit 2 and the setting sub_0aebb90 is on, bit 1 and
// sub_0aebba0 is on, or bit 0 and neither is on.  The first def spawned also sets the start
// time and time scale from its random ranges (+0x64/+0x68 seconds, +0x6c/+0x70 scale; seed
// +0x4a, else the manager's).  Defs with flag bit 0 become fields (SpawnFields); the others
// go to the engine (SpawnEffect).  When nothing spawned the record is freed and an empty
// reference returned.  An unknown group sets stats bit 0x20000 when +0xf7c is set and
// remembers the id at +0xfe0.  [V]
Unk_ParticleRef SpawnGroup(Unk_ParticleMgr* m, const BoundFrame* pFrame, StringId32 spawnerId,
                           Unk_ProcessHandleRec* rec, U32 pid, StringId32 effect, const char* file, int line)
{
    Unk_ParticleRef result;
    Unk_ProcessHandle owner;
    owner.m_pRec = rec;
    owner.m_id = pid;
    Unk_SpinLockAcquire(&m->m_spawnLock);
    if (!m->m_enabled) {
        Unk_SpinLockRelease(&m->m_spawnLock);
        return result;
    }
    Unk_PartGroupView* pGroup = (Unk_PartGroupView*)sub_08c4200((const ModulePool*)m->m_modules, effect);
    if (pGroup == NULL) {
        if (MgrField<int32_t>(m, 0xf7c) != 0) {
            *(uint32_t*)((uint8_t*)m->m_pStats + 0x20) |= 0x20000;
            if (MgrField<uint32_t>(m, 0xfe0) != effect)
                MgrField<uint32_t>(m, 0xfe0) = effect;
        }
        Unk_SpinLockRelease(&m->m_spawnLock);
        return result;
    }
    if (GameIfaceQuery48() && (pGroup->m_flags & 2)) {
        Unk_SpinLockRelease(&m->m_spawnLock);
        return result;
    }
    const Unk_ParticleRef ref =
        sub_08cd700(m, pFrame, spawnerId, &owner, (Unk_MpGroupDef*)pGroup, file, line);
    if (ref.m_p == NULL || ref.m_gen == 0) {
        Unk_SpinLockRelease(&m->m_spawnLock);
        return result;
    }

    const uint32_t slot = sub_0b7adb0(m->m_rootData, ref.m_p);
    Unk_ParticleInst* pInst = *(Unk_ParticleInst**)ref.m_p;
    RECON_ASSERTF(pInst != NULL && pInst->field_00 == ref.m_gen, "pRootData",
                  ".\\gamelib/render/particle/particle-handle.h", "GetRootData", 0x29,
                  "Invalid Particle Handle! id = %d", ref.m_gen);
    Unk_ParticleInstCtl* c = Ctl(pInst);
    uint16_t savedSeed = m->m_seed;
    const bool skip4 = sub_0aebb90(g_181a770);
    const bool skip2 = sub_0aebba0(g_181a770);

    bool spawned = false;
    if (pGroup->m_numIds != 0) {
        bool timed = false;
        uint16_t count = 0;
        for (uint32_t i = 0; i < pGroup->m_numIds; ++i) {
            Unk_PartDef* pDef = (Unk_PartDef*)sub_08c4120(m->m_modules, pGroup->m_pIds[i]);
            RECON_ASSERT(pDef != NULL, "edesc", s_file, "SpawnGroup", 0x8f5);
            pGroup->m_ppDefs[i] = pDef;
            DefField<uint32_t>(pDef, 0x38) = effect;
            const uint8_t skipBits = DefField<uint8_t>(pDef, 0x180);
            if ((skipBits & 4) && skip4)
                continue;
            if ((skipBits & 2) && skip2)
                continue;
            if (!(skip4 || skip2) && (skipBits & 1))
                continue;

            const uint64_t flags = pDef->m_flags;
            if (!timed) {
                if (flags & 0x2000000) {
                    const uint8_t* pClock = (const uint8_t*)m->field_38;
                    const int32_t now = *(const int32_t*)(pClock + 0x10) - *(const int32_t*)(pClock + 0x1c);
                    c->m_flags |= 0x40;
                    *(int32_t*)((uint8_t*)pInst + 0x14) = now;
                    *(int32_t*)((uint8_t*)pInst + 0x18) = now;
                }
                const uint16_t defSeed = DefField<uint16_t>(pDef, 0x4a);
                const uint16_t seed = defSeed != 0 ? defSeed : m->m_seed;
                const uint32_t r1 = seed * 0x6255u + 0x3619u;
                const uint16_t r2 = (uint16_t)(r1 * 0x6255u + 0x3619u);
                const float t0 = DefField<float>(pDef, 0x64);
                const float t = t0 + (float)seed * (1.0f / 65536.0f) * (DefField<float>(pDef, 0x68) - t0);
                const int32_t start = (int32_t)(int64_t)(t * 300.0f) + *(int32_t*)((uint8_t*)pInst + 0x14);
                *(int32_t*)((uint8_t*)pInst + 0x14) = start;
                const float s0 = DefField<float>(pDef, 0x6c);
                const float sc = s0 + (DefField<float>(pDef, 0x70) - s0) * ((float)(uint16_t)r1 * (1.0f / 65536.0f));
                *(uint16_t*)((uint8_t*)pInst + 0x1e) = (uint16_t)(int64_t)(sc * 256.0f);
                *(int32_t*)((uint8_t*)pInst + 0x18) = start;
                timed = true;
                m->m_seed = defSeed != 0 ? m->m_seed : r2;
            }
            if (!(flags & 0x800000))
                savedSeed = m->m_seed;
            else
                m->m_seed = savedSeed;

            if (flags & 1) {
                if (SpawnFields(m, pDef, (uint16_t)slot))
                    spawned = true;
                continue;
            }
            if (DefField<uint16_t>(pDef, 0x198) == 5) {
                const Unk_DcHashTable* pProps = DefField<const Unk_DcHashTable*>(pDef, 0x1a8);
                uint32_t id = 0;
                if (pProps != NULL) {
                    const uint32_t* p = (const uint32_t*)sub_0bbdbf0(pProps, 0xf19e22dc);
                    if (p != NULL)
                        id = *p;
                }
                DefField<void*>(pDef, 0x1b0) = sub_08c4120(m->m_modules, id);
                if (DefField<void*>(pDef, 0x1b0) == NULL)
                    *(uint32_t*)((uint8_t*)m->m_pStats + 0x20) |= 0x20000;
            }
            Unk_PartBlock* pBlock = SpawnEffect(m->m_pEngine, pDef, (uint16_t)slot, pInst, &m->m_seed);
            if (pBlock == NULL)
                continue;
            pBlock->field_14 = count;
            uint8_t* pe = (pBlock->field_08 & 1) ? (uint8_t*)pBlock + 0x30 + pBlock->field_0e * 16 : NULL;
            RECON_ASSERT(pe != NULL, "pe", s_file, "SpawnGroup", 0x932);
            *(uint16_t*)(pe + 8) = 0;
            ++count;
            m->m_pSlotUse[slot]++;
            m->m_slotMask[slot >> 6] |= (uint64_t)1 << (slot & 63);
            spawned = true;
        }
        if (spawned) {
            Unk_SpinLockRelease(&m->m_spawnLock);
            return ref;
        }
    }
    sub_0b7ad20(m->m_rootData, slot);
    m->m_maskA80[slot >> 6] &= ~((uint64_t)1 << (slot & 63));
    Unk_SpinLockRelease(&m->m_spawnLock);
    return result;
}

// Render event of the particle renderer's event buffer (renderer +0x118), as UpdateRenderEvents
// reads it.  Types 3 and 4 are 0x70 bytes, the others 0x30.  [V] offsets; names INFERRED.
struct Unk_PartRenderEvent
{
    uint16_t m_type;       // +0x00 low 4 bits: type (only 3, a light, is handled)
    uint16_t m_inst;       // +0x02 index into the renderer's instance table (+0x38)
    uint32_t m_defId;      // +0x04 def name (sub_08c4120)
    uint8_t  pad_08[8];
    Unk_Vec4 m_pos;        // +0x10 local position
    uint8_t  pad_20[0x10]; // +0x20 not read here
    Unk_Vec4 m_rot;        // +0x30 local rotation
    Unk_Vec4 m_color;      // +0x40 w > 0 required
    float    m_intensity;  // +0x50 -> DynamicGameLight::m_c4
    float    m_angle;      // +0x54 degrees -> m_f0
    float    m_inner;      // +0x58 degrees -> m_f4
    uint8_t  m_view;       // +0x5c bit index of the view mask (m_0c)
    uint8_t  pad_5d[3];
    float    m_size;       // +0x60 flare size, times half the display width
};

// @func 0x008ca140
// UpdateRenderEvents [N assert function name] (caller sub_08cd2e0).  For every event of the
// renderer's event buffer (renderer +0x118, iterator sub_0b84a40) whose def is loaded: the
// event's local locator is placed in the space chosen by the def byte +0x4c (1 parent space,
// 2 world locator of the instance -- the cached copies +0x110 / +0x130 once the instance has
// flag 0x800 -- else the origin).  Unless the debug filter +0xf9c / +0xfa8 hides the def
// (mode 1: def +0x40 negative, mode 2: def +0x44 bit 0 clear, other modes: all), an event with
// a positive colour w builds a DynamicGameLight on the stack (unless def flag 2) from the event
// and the def (+0x100 flags: 4 spot angles, 1 light data +0x104..+0x10c, 0x20 +0x114..+0x11c),
// tinted by the first view's +0x9f0 colour when def flag 0x40, and adds it to the light list of
// every view in its mask (sub_0a63240); then a def with an id at +0x50 adds a flare through
// slot 1 of *g_173f590.  Other event types assert.  [V]
void sub_08ca140(Unk_ParticleMgr* pMgr)
{
    Unk_ParticleMgr* m = pMgr;
    uint8_t* pRenderer = (uint8_t*)m->m_pRenderer;
    Unk_PartBlockRange range;
    sub_0b84a40(&range, *(const Unk_PartBlockBuffer**)(pRenderer + 0x118));
    char* pCur = range.m_pBegin;
    range.m_pCur = pCur;
    if (pCur == range.m_pEnd || pCur == NULL)
        return;
    do {
        const Unk_PartRenderEvent* ev = (const Unk_PartRenderEvent*)pCur;
        Unk_PartDef* pDef = (Unk_PartDef*)sub_08c4120(m->m_modules, ev->m_defId);
        if (pDef != NULL) {
            bool visible = true;
            if (MgrField<bool>(m, 0xf9c)) {
                const uint32_t mode = MgrField<uint32_t>(m, 0xfa8);
                if (mode != 0) {
                    if (mode == 1)
                        visible = DefField<int32_t>(pDef, 0x40) >= 0;
                    else if (mode == 2)
                        visible = DefField<uint8_t>(pDef, 0x44) & 1;
                    else
                        visible = false;
                }
            }
            if ((ev->m_type & 0xf) != 3) {
                RECON_ASSERTF(false, NULL, s_file, "UpdateRenderEvents", 0x48e,
                              "Unhandled event type '%d' in UpdateRenderEvents()!", ev->m_type & 0xf);
            } else {
                uint8_t* pInst = (*(uint8_t***)(pRenderer + 0x38))[ev->m_inst];
                const uint8_t space = DefField<uint8_t>(pDef, 0x4c);
                Locator base;
                if (pInst[5] & 8) {
                    if (space == 1)
                        base = *(const Locator*)(pInst + 0x110);
                    else if (space == 2)
                        base = *(const Locator*)(pInst + 0x130);
                    else
                        base = Locator(_mm_setzero_ps(), _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
                } else {
                    if (space == 1)
                        base = *((BoundFrame*)(pInst + 0x90))->GetParentSpace();
                    else if (space == 2)
                        base = ((BoundFrame*)(pInst + 0x90))->GetLocatorWs();
                    else
                        base = Locator(_mm_setzero_ps(), _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
                }
                const Locator local(ev->m_pos.m, ev->m_rot.m);
                const Locator world = UnkLoc_Transform(base, local);

                __m128 color = ev->m_color.m;
                if (visible &&
                    _mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), _mm_permute_ps(color, 0xff))) == 0xf) {
                    const uint16_t defFlags = DefField<uint16_t>(pDef, 0x100);
                    if (!(defFlags & 2)) {
                        DynamicGameLight light;
                        if (DefField<uint8_t>(pDef, 0x100) & 0x40) {
                            const uint8_t* pView = *(const uint8_t**)((const uint8_t*)m->m_pSources[0] + 0x10);
                            const float r = *(const float*)(pView + 0x9f0);
                            const float g = *(const float*)(pView + 0x9f4);
                            const float b = *(const float*)(pView + 0x9f8);
                            // (r, g, b, g) times +0x9fc; lane 3 is then replaced by 0.  [V]
                            __m128 tint = _mm_mul_ps(_mm_set_ps(g, b, g, r), _mm_set1_ps(*(const float*)(pView + 0x9fc)));
                            tint = _mm_blend_ps(tint, _mm_setzero_ps(), 8);
                            color = _mm_mul_ps(color, tint);
                        }
                        light.m_0c = 1 << ev->m_view;
                        light.m_frame = BoundFrame(world, Unk_Binding());
                        light.m_c4 = ev->m_intensity;
                        _mm_storeu_ps(light.m_c8, color);   // m_c8[0..2] and m_d4
                        light.m_10d = DefField<uint8_t>(pDef, 0x102);
                        light.m_132 = 1;
                        const uint64_t flags = DefField<uint64_t>(pDef, 0x100);
                        uint16_t flags16 = (uint16_t)flags;
                        if (flags & 4) {
                            light.m_10e = (flags >> 4) & 1;
                            light.m_00 = 1;
                            light.m_f0 = 0.0174532924f * ev->m_angle;
                            light.m_f4 = 0.0174532924f * ev->m_inner;
                        }
                        if (flags & 1) {
                            light.m_114 = (uint32_t)(flags >> 32);
                            const uint64_t data = DefField<uint64_t>(pDef, 0x108);
                            light.m_10f = (uint8_t)data;
                            light.m_110 = (uint32_t)(data >> 32);
                            float nonGlow;
                            __builtin_memcpy(&nonGlow, &light.m_110, 4);
                            RECON_ASSERT(nonGlow < 100.0f, "edesc->m_lightData.m_nonGlow < 100.0f", s_file,
                                         "UpdateRenderEvents", 0x468);
                            flags16 = DefField<uint16_t>(pDef, 0x100);
                        }
                        if (flags16 & 0x20) {
                            // A two-entry table of zeros indexed by the def word +0x120.  [V]
                            uint64_t zeros[2] = {0, 0};
                            uint8_t* pL = (uint8_t*)&light;
                            *(uint32_t*)(pL + 0x100) = DefField<uint32_t>(pDef, 0x114);
                            const uint64_t v = DefField<uint64_t>(pDef, 0x118);
                            *(uint32_t*)(pL + 0x104) = (uint32_t)v;
                            *(uint32_t*)(pL + 0x108) = (uint32_t)(v >> 32);
                            *(uint64_t*)(pL + 0x128) = zeros[DefField<uint16_t>(pDef, 0x120)];
                        }
                        for (uint32_t i = 0; i < m->m_numViews; ++i) {
                            if (!((uint32_t)light.m_0c & (1u << (i & 31))))
                                continue;
                            Unk_RenderViewCtx* pView = (Unk_RenderViewCtx*)m->m_pSources[i];
                            const Unk_0a65ea0Obj* pList = sub_0abb420(pView);
                            sub_0a63240((Unk_RuntimeLightList*)pList, (uint8_t*)&light, 0,
                                        (Unk_RenderViewCtx*)m->m_pSources[i]);
                        }
                    }
                    if (DefField<uint32_t>(pDef, 0x50) != 0) {
                        float size = (float)(uint64_t)g_179f820.field_08 * 0.5f * ev->m_size;
                        size = 1.0f > size ? 1.0f : size;
                        size = size < 32.0f ? size : 32.0f;
                        const Unk_Vec4 pos = world.m_pos;
                        const Unk_Vec4 col = ev->m_color;
                        ((Unk_173f590Flare*)g_173f590)->vf_08(&pos, &col, DefField<uint32_t>(pDef, 0x50), 3, 0, size);
                    }
                }
            }
        }
        // Next [N assert function name, particle-engine.h]: types 3 and 4 are 0x70 bytes.
        const uint32_t type = ev->m_type & 0xf;
        range.m_pCur = pCur = range.m_pCur + ((type - 3 < 2) ? 0x70 : 0x30);
        RECON_ASSERTF(pCur <= range.m_pEnd, "m_pCurrent <= m_pEnd", ".\\ndlib/render/particle/particle-engine.h",
                      "Next", 0x9d, "Error: Event traversal bug! current = %010llX, end = %010llX\n",
                      range.m_pCur, range.m_pEnd);
        pCur = range.m_pCur != range.m_pEnd ? range.m_pCur : NULL;
    } while (pCur != NULL);
}

// @func 0x008ca820
// Tracker sweep (caller sub_08cc530): when the int at field_38 +0x1c is positive, every entry
// whose stamp differs from m_trackerStamp gets the event 0x2fb8b210 (name UNRESOLVED); when
// that answers a valid, non-zero byte, it also gets 0xc799f880 (kMsgDie in
// ss-track-group.cpp, INFERRED there).  The entry is then erased.  [V]
void sub_08ca820(Unk_ParticleMgr* m)
{
    if (*(const int32_t*)((const uint8_t*)m->field_38 + 0x1c) <= 0)
        return;
    Unk_PartTrackerTable* pTable = (Unk_PartTrackerTable*)m->m_trackers;
    Unk_PartTrackerTable::Iter it = pTable->Begin();
    while (it.node != pTable->EndNode()) {
        Unk_PartTrackerTable::Iter next = it;
        Unk_PartTrackerTable::Advance(next);
        if (it.node->value.m_stamp != m->m_trackerStamp) {
            Unk_BoxedValue p0 = {0, 0, 0}, p1 = {0, 0, 0}, p2 = {0, 0, 0}, p3 = {0, 0, 0};
            Unk_BoxedValue ret;
            sub_0a71ca0(&ret, NULL, 0, 0x2fb8b210, it.node->value.m_ref.m_pRec, it.node->value.m_ref.m_id,
                        &p0, &p1, &p2, &p3);
            if (ret.m_type != 0 && (uint8_t)ret.m_value != 0) {
                Unk_BoxedValue q0 = {0, 0, 0}, q1 = {0, 0, 0}, q2 = {0, 0, 0}, q3 = {0, 0, 0};
                Unk_BoxedValue ret2;
                sub_0a71ca0(&ret2, NULL, 0, 0xc799f880, it.node->value.m_ref.m_pRec,
                            it.node->value.m_ref.m_id, &q0, &q1, &q2, &q3);
            }
            pTable->Erase(it);
        }
        it = next;
    }
}

// IsHuge on a vector [N assert text]: some lane at or above 1e20, or a NaN/infinite lane.
// 'lanes' masks the lanes taken into account (all four for a point with w = 1, xyz for a
// vector).  [V] masks 0x113d0d0 / 0x113d100 and 0x113d0f0 / 0x113d110.
static inline bool IsHuge(__m128 v, __m128i absMask, __m128i expMask)
{
    const __m128 a = _mm_and_ps(v, _mm_castsi128_ps(absMask));
    if (_mm_movemask_ps(_mm_cmplt_ps(a, _mm_set1_ps(1e20f))) != 0xf)
        return true;
    const __m128 e = _mm_and_ps(v, _mm_castsi128_ps(expMask));
    return _mm_movemask_ps(_mm_cmpeq_ps(e, _mm_castsi128_ps(_mm_set1_epi32(0x7f800000)))) != 0;
}
static inline bool IsHugePoint(__m128 p)
{
    const __m128 p1 = _mm_blend_ps(p, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);   // w = 1
    return IsHuge(p1, _mm_set1_epi32(0x7fffffff), _mm_set1_epi32(0x7f800000));
}
static inline bool IsHugeVector(__m128 v)
{
    return IsHuge(v, _mm_set_epi32(0, 0x7fffffff, 0x7fffffff, 0x7fffffff),
                  _mm_set_epi32(0, 0x7f800000, 0x7f800000, 0x7f800000));
}

// Result part of a ray-cast request (Unk_PartRayCast, 0x60 bytes) as UpdateRaycasts writes it.
// [V] offsets; names INFERRED.
struct Unk_PartRayResult
{
    __m128          m_pos;       // +0x00
    __m128          m_vel;       // +0x10
    __m128          m_plane;     // +0x20 hit plane: normal xyz, w = normal . point
    uint64_t        m_surface;   // +0x30 hit surface bits (sub_0936970)
    uint32_t        m_mask;      // +0x38 (KickRaycasts filter)
    uint32_t        m_layers;    // +0x3c
    Unk_ProcessHandle m_hitProc; // +0x40 handle of the hit process (its m_pHandle and id)
    RigidBodyHandle m_hBody;     // +0x50 (12 bytes stored)
};

// Unit normal (rsqrt with one Newton step) of v's xyz, (0, 0, 1, 0) when the squared length
// is not above 1e-30.  [V] constants 0x113d030..0x113d060.
static inline __m128 SafeNormal(__m128 v, __m128 lenSq)
{
    __m128 r = _mm_rsqrt_ps(lenSq);
    const __m128 e = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), lenSq), _mm_set1_ps(-1.0f));
    r = _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), _mm_sub_ps(_mm_setzero_ps(), e)));
    return _mm_blendv_ps(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f), _mm_mul_ps(v, r),
                         _mm_cmplt_ps(_mm_set1_ps(1e-30f), lenSq));
}
// x + y + z of v, in lane 0.
static inline __m128 Sum3(__m128 v)
{
    return _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)),
                      _mm_add_ps(v, _mm_permute_ps(v, 0x39)));
}

// @func 0x008caa90
// UpdateRaycasts [N assert function name] (caller sub_08cc530): when rays were kicked (+0xe14)
// and the cast job is valid, waits for it and stores each request's result: on a hit the
// plane (from the hit triangle when there is one, else from the hit point and normal), the
// surface bits, the hit process's handle and the hit body; on a miss, when the old plane
// faces the velocity (dot < 0) the result is reset to the plane y = 175 facing up and nothing
// hit.  The job is closed in every case.  [V]
void sub_08caa90(Unk_ParticleMgr* m)
{
    Unk_CastJob* pJob = (Unk_CastJob*)m->m_castJob;
    if (m->field_e14 != 0 && sub_0935fa0(pJob)) {
        sub_0927f80(pJob);
        for (uint32_t i = 0; i < m->m_numRayCasts; ++i) {
            Unk_PartRayResult* r = (Unk_PartRayResult*)&m->m_pRayCasts[m->m_rayCastBuf][i];
            if (!sub_0936800(pJob, (int32_t)i, 0)) {
                const __m128 d = Sum3(_mm_mul_ps(r->m_plane, r->m_vel));
                if (_mm_movemask_ps(_mm_cmplt_ps(_mm_permute_ps(d, 0), _mm_setzero_ps())) == 0xf) {
                    r->m_plane = _mm_set_ps(-175.0f, 0.0f, 1.0f, 0.0f);
                    r->m_surface = 0;
                    r->m_hitProc.m_pRec = NULL;
                    r->m_hitProc.m_id = 0;
                    r->m_hBody.m_pBody = NULL;
                    r->m_hBody.m_id = 0;
                }
                continue;
            }
            Unk_Vec4 tri[3];
            __m128 n;
            if (sub_0936af0(pJob, (int32_t)i, 0, tri)) {
                const __m128 e1 = _mm_sub_ps(tri[1].m, tri[0].m);
                const __m128 e2 = _mm_sub_ps(tri[2].m, tri[0].m);
                const __m128 c = _mm_sub_ps(_mm_mul_ps(e1, _mm_permute_ps(e2, 9)),
                                            _mm_mul_ps(_mm_permute_ps(e1, 9), e2));
                const __m128 cross = _mm_permute_ps(c, 9);
                const __m128 lenSq = _mm_permute_ps(Sum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)), 0);
                n = SafeNormal(cross, lenSq);
                r->m_plane = _mm_insert_ps(n, Sum3(_mm_mul_ps(tri[0].m, n)), 0x30);
                RECON_ASSERT(!IsHugeVector(n), "!IsHuge(norm.GetVec4())", s_file, "UpdateRaycasts", 0x4d5);
            } else {
                const Unk_Vec4 point = sub_0936a50(pJob, (int32_t)i, 0);
                const Unk_Vec4 normal = sub_0936ab0(pJob, (int32_t)i, 0);
                const __m128 lenSq = _mm_permute_ps(Sum3(_mm_mul_ps(normal.m, normal.m)), 0);
                n = SafeNormal(normal.m, lenSq);
                r->m_plane = _mm_insert_ps(n, Sum3(_mm_mul_ps(n, point.m)), 0x30);
                RECON_ASSERT(!IsHugeVector(n), "!IsHuge(norm.GetVec4())", s_file, "UpdateRaycasts", 0x4dc);
            }
            r->m_surface = sub_0936970(pJob, (int32_t)i, 0);
            const Unk_ProbeHitObject hit = sub_0936bc0(pJob, (int32_t)i, 0);
            Process* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid);
            r->m_hitProc.m_pRec = p != NULL ? p->m_pHandle : NULL;
            r->m_hitProc.m_id = p != NULL ? p->field_8c : 0;
            Unk_HkRigidBody* pHk = sub_0936b60(pJob, (int32_t)i, 0);
            RigidBodyHandle h;
            sub_0a6dec0(&h, pHk != NULL ? sub_0904fa0(pHk) : NULL);
            r->m_hBody.m_id = h.m_id;
            r->m_hBody.m_pBody = h.m_pBody;
        }
    }
    sub_0935fc0(pJob);
}

// @func 0x008caf90
// KickRaycasts [N assert function name] (caller sub_08cc530): opens the manager's cast job
// for the m_numRayCasts requests of the current buffer and kicks it.  A request whose
// position or velocity is huge or not finite is cleared first.  The probe goes from the
// position along vel * 5 for 'castTime' seconds; that direction is used as is when longer
// than 1, scaled to length 1 when shorter, and (0, -1, 0) when zero.  The filter's ignore
// argument is an empty process handle.  [V]
void sub_08caf90(Unk_ParticleMgr* m)
{
    uint32_t n = (m->field_e14 + 19) / 20;
    if (n <= 20)
        n = 20;
    const float castTime = (float)(int32_t)((float)(int32_t)n * 5.0f) / 300.0f;
    uint32_t castBits;
    __builtin_memcpy(&castBits, &castTime, 4);
    RECON_ASSERT((castBits & 0x7f800000) != 0x7f800000, "IsFinite(castTime)", s_file, "KickRaycasts", 0x50e);

    Unk_CastJob* pJob = (Unk_CastJob*)m->m_castJob;
    sub_0935c70(pJob, m->m_numRayCasts, 1, 0, 0xf, MgrField<void*>(m, 0xf00),
                MgrField<int32_t>(m, 0xf08));
    const __m128 time4 = _mm_set1_ps(castTime);
    for (uint32_t i = 0; i < m->m_numRayCasts; ++i) {
        Unk_PartRayCast* ct = &m->m_pRayCasts[m->m_rayCastBuf][i];
        if (IsHugePoint(ct->m_pos) || IsHugeVector(ct->m_vel)) {
            ct->m_pos = _mm_setzero_ps();
            ct->m_vel = _mm_setzero_ps();
        }
        RECON_ASSERTF(!IsHugePoint(ct->m_pos), "!IsHuge(ct.pos.GetVec4())", s_file, "KickRaycasts",
                      0x51d, "Particle Ray Cast QNan Error!");
        RECON_ASSERTF(!IsHugeVector(ct->m_vel), "!IsHuge(ct.vel.GetVec4())", s_file, "KickRaycasts",
                      0x51e, "Particle Ray Cast QNan Error!");

        const __m128 v = _mm_mul_ps(ct->m_vel, _mm_set1_ps(5.0f));
        // Length (rsqrt with one Newton step; zero below FLT_MIN).
        const __m128 sq = _mm_mul_ps(v, v);
        __m128 lenSq = _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(sq), 1)),
                                  _mm_add_ps(sq, _mm_permute_ps(sq, 0x39)));   // lane 0: x2 + y2 + z2
        lenSq = _mm_permute_ps(lenSq, 0);
        __m128 r = _mm_rsqrt_ps(lenSq);
        const __m128 e = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), lenSq), _mm_set1_ps(-1.0f));
        r = _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), _mm_sub_ps(_mm_setzero_ps(), e)));
        const __m128 len = _mm_and_ps(_mm_mul_ps(lenSq, r),
                                      _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq));
        __m128 dir;
        if (_mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(1.0f), len)) == 0xf) {
            dir = v;
        } else if (_mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), len)) == 0xf) {
            __m128 q = _mm_rcp_ps(len);
            const __m128 f = _mm_add_ps(_mm_mul_ps(len, q), _mm_set1_ps(-1.0f));
            q = _mm_add_ps(q, _mm_mul_ps(q, _mm_sub_ps(_mm_setzero_ps(), f)));
            dir = _mm_mul_ps(v, q);
        } else {
            dir = _mm_set_ps(0.0f, 0.0f, -1.0f, 0.0f);
        }
        const Unk_Vec4 to(_mm_add_ps(_mm_mul_ps(dir, time4), ct->m_pos));
        sub_0935fd0(pJob, (int32_t)i, (const Unk_Vec4*)&ct->m_pos, &to);
        const Unk_ProcessHandle none = {NULL, 0};
        sub_0936310(pJob, (int32_t)i, ct->m_mask, ct->m_layers, &none);
    }
    sub_0935e50(pJob, "", 0, "", 0);
}

// Empties one of the manager's tables: the dead list again holds every node in order and the
// buckets are cleared.  The original also walks every element first without effect (the
// erase loop of an inlined clear whose body compiled away); that walk is not reproduced.
// [V] 0x8cc19b..0x8cc265 (and the two copies after it).
template <typename Key, typename Value>
static inline void ClearTable(Unk_HashTable<Key, Value>* t)
{
    t->m_pDeadList = t->m_pNodes;
    t->RelinkPool();
    memset(t->m_buckets, 0, (size_t)(int64_t)(int32_t)t->m_numBuckets * 8);
}

// The +0xd38 entry as sub_08cb3e0 uses it: field_00 is the entity spawner of the region tag,
// field_08 the particle reference spawned for it (Unk_ParticleRef layout, not a process
// handle), field_18 the spawned process and field_28 the frame the tag was last seen.  [V]
static inline Unk_ParticleRef* RegionRef(Unk_PartTableD38Value* v)
{
    return (Unk_ParticleRef*)&v->field_08;
}
// The +0xd80 table's value as sub_08cb3e0 stores it: a level handle (sub_07a6610), keyed by the
// Level pointer.  [V]
static inline Unk_LevelHandle* LevelOf(Unk_ProcessHandle* v)
{
    return (Unk_LevelHandle*)v;
}

// @func 0x008cb3e0
// UpdateRegions [N assert function name]: spawns effects and processes for the region tags
// 0x1cf04f9e (caller sub_08cc530).  Skipped while +0xfb7 is set.  First drops the +0xd80
// entries whose level is gone (any drop forces a full refresh).  Unless +0xf20 and +0xfb8
// are both set and nothing was dropped, the tags are collected -- all of them when +0xfb8 is
// set, else those near the position (+0x230) of each game view within 0.1 -- and every tag
// value (+0x08, a spawner id) gets a +0xd38 entry stamped with the current frame (a new entry
// also records its spawner's level in +0xd80; stats +0xb0 / bit 0x4000 when the spawner is
// missing, bit 0x8000 when the table is full).  Then every +0xd38 entry:
//  - seen this frame: with a spawner that may spawn (sub_0796030) and is not excluded by the
//    0x40000 / 0x20000 flags and the render options, either spawns the effect of property
//    0xe57536b9 (process type 0xd1f7df3d, unless +0xfd1) once, marking the instance with
//    fRegionSpawned (0x10), or spawns the spawner's process once.  An unknown effect counts
//    stats +0xb4 / bit 0x10000 and, when +0xf88, sets the spawner's flag 8.
//  - not seen: kills its process, or flags its effect instance for kill (flag 1); once both are
//    gone the entry is erased.
// A refresh clears every entry's cached spawner first.  [V]
void sub_08cb3e0(Unk_ParticleMgr* m)
{
    if (MgrField<bool>(m, 0xfb7))
        return;

    Unk_PartTableD80* pLevels = (Unk_PartTableD80*)m->m_tableD80;
    bool dropped = false;
    for (Unk_PartTableD80::Iter it = pLevels->Begin(); it.node != pLevels->EndNode();) {
        if (sub_07a6630(LevelOf(&it.node->value)) != NULL) {
            Unk_PartTableD80::Advance(it);
            continue;
        }
        Unk_PartTableD80::Iter next = it;
        Unk_PartTableD80::Advance(next);
        pLevels->Erase(it);
        dropped = true;
        it = next;
    }

    const bool all = MgrField<bool>(m, 0xfb8);
    if (MgrField<bool>(m, 0xf20) && !dropped && all)
        return;
    MgrField<bool>(m, 0xf20) = all;

    const Unk_ParamEntry* tags[0x400];
    int64_t numTags;
    if (all) {
        numTags = sub_07ffa00(g_1647396, tags, 0x400, 0x1cf04f9e);
    } else {
        numTags = 0;
        for (uint32_t i = 0; i < m->m_numGameViews; ++i) {
            const uint8_t* pView = *(uint8_t* const*)((const uint8_t*)m->m_pGameViews[i] + 8);
            numTags += sub_07ff760(g_1647396, &tags[numTags], 0x400 - (int)numTags,
                                   (const Unk_Vec4*)(pView + 0x230), 0x89335b6e, 0x1cf04f9e, 0.1f);
        }
    }
    const int64_t frame = GetCurrentFrameNumber();

    Unk_PartTableD38* pTable = (Unk_PartTableD38*)m->m_tableD38;
    for (uint32_t i = 0; (uint64_t)i < (uint64_t)numTags; ++i) {
        const StringId32 id = *(const uint32_t*)((const uint8_t*)tags[i] + 8);
        Unk_PartTableD38::Iter found = pTable->Find(id);
        if (found.node != pTable->EndNode()) {
            found.node->value.field_28 = frame;
            continue;
        }
        EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, id);
        Unk_PartTableD38Value v;
        v.field_00 = pSpawner;
        v.field_08.m_pRec = NULL;
        v.field_08.m_id = 0;
        v.field_18.m_pRec = NULL;
        v.field_18.m_id = 0;
        v.field_28 = frame;
        if (pTable->m_pDeadList == NULL) {
            m->m_pStats->field_20 |= 0x8000;
            continue;
        }
        pTable->Insert(id, v, 0);
        if (pSpawner == NULL) {
            ++*(uint32_t*)((uint8_t*)m->m_pStats + 0xb0);
            m->m_pStats->field_20 |= 0x4000;
            continue;
        }
        Level* pLevel = pSpawner->m_pLevel;
        Unk_LevelHandle h;
        sub_07a6610(&h, pLevel);
        pLevels->Insert((uint64_t)pLevel, *(const Unk_ProcessHandle*)&h, 0);
    }

    for (Unk_PartTableD38::Iter it = pTable->Begin(); it.node != pTable->EndNode();) {
        Unk_PartTableD38Value* pVal = &it.node->value;
        EntitySpawner* pSpawner = dropped ? NULL : (EntitySpawner*)pVal->field_00;
        pVal->field_00 = pSpawner;

        if (pVal->field_28 != (uint64_t)frame) {
            // The tag is gone: kill what it spawned, erase the entry when nothing is left.
            if (pVal->field_18.m_pRec != NULL) {
                Process* p = Unk_ProcessFromHandle(pVal->field_18.m_pRec, pVal->field_18.m_id);
                if (p != NULL) {
                    sub_0a7f5b0(p);
                    Unk_PartTableD38::Advance(it);
                    continue;
                }
            } else {
                Unk_ParticleRef* pRef = RegionRef(pVal);
                Unk_ParticleInst* pInst = NULL;
                if (pRef->m_p != NULL && pRef->m_gen != 0) {
                    pInst = *(Unk_ParticleInst**)pRef->m_p;
                    if (pInst != NULL && pInst->field_00 != pRef->m_gen)
                        pInst = NULL;
                }
                if (pInst != NULL) {
                    RECON_ASSERT(pInst->m_flags & 0x10, "rd.m_flags & fRegionSpawned", s_file, "UpdateRegions",
                                 0x612);
                    pInst->m_flags |= 1;
                    Unk_PartTableD38::Advance(it);
                    continue;
                }
            }
            Unk_PartTableD38::Iter next = it;
            Unk_PartTableD38::Advance(next);
            pTable->Erase(it);
            it = next;
            continue;
        }

        if (pSpawner == NULL) {
            pSpawner = sub_07a0730(g_1524a70.field_48, it.node->key);
            pVal->field_00 = pSpawner;
            if (pSpawner == NULL) {
                ++*(uint32_t*)((uint8_t*)m->m_pStats + 0xb0);
                m->m_pStats->field_20 |= 0x4000;
                Unk_PartTableD38::Advance(it);
                continue;
            }
            Level* pLevel = pSpawner->m_pLevel;
            Unk_LevelHandle h;
            sub_07a6610(&h, pLevel);
            pLevels->Insert((uint64_t)pLevel, *(const Unk_ProcessHandle*)&h, 0);
        }
        if (!sub_0796030(pSpawner)) {
            Unk_PartTableD38::Advance(it);
            continue;
        }
        const uint32_t flags = pSpawner->m_flags & 0xffffff;   // read as a 24-bit field [V]
        if ((flags & 0x40000) && sub_0aebb90(g_181a770)) {
            Unk_PartTableD38::Advance(it);
            continue;
        }
        if (((pSpawner->m_flags & 0xffffff) & 0x20000) && sub_0aebba0((const Unk_RenderOptions*)g_181a770)) {
            Unk_PartTableD38::Advance(it);
            continue;
        }

        if (!MgrField<bool>(m, 0xfd1) && pSpawner->m_processType == 0xd1f7df3d) {
            const StringId32 effect = Unk_GetPropStringId(pSpawner->m_pProps, 0xe57536b9u);
            if (sub_08c4200((const ModulePool*)m->m_modules, effect) == NULL) {
                ++*(uint32_t*)((uint8_t*)m->m_pStats + 0xb4);
                m->m_pStats->field_20 |= 0x10000;
                if (MgrField<bool>(m, 0xf88))
                    pSpawner->m_flags |= 8;
                Unk_PartTableD38::Advance(it);
                continue;
            }
            Unk_ParticleRef ref = *RegionRef(pVal);
            Unk_ParticleInst* pInst = NULL;
            if (ref.m_p != NULL && ref.m_gen != 0) {
                pInst = *(Unk_ParticleInst**)ref.m_p;
                if (pInst != NULL && pInst->field_00 != ref.m_gen)
                    pInst = NULL;
            }
            if (pInst != NULL) {
                RECON_ASSERT(pInst->m_flags & 0x10, "rd.m_flags & fRegionSpawned", s_file, "UpdateRegions", 0x5e1);
            } else {
                const Locator loc = sub_0795d20(pSpawner);
                const Unk_Binding binding = sub_07962e0(pSpawner);
                BoundFrame bf(loc, binding);
                ref = SpawnGroup(m, &bf, it.node->key, NULL, 0, effect, NULL, 0);
                if (ref.m_p != NULL && ref.m_gen != 0) {
                    Unk_ParticleInst* pNew = *(Unk_ParticleInst**)ref.m_p;
                    if (pNew != NULL && pNew->field_00 == ref.m_gen)
                        pNew->m_flags |= 0x10;
                }
            }
            *RegionRef(pVal) = ref;
        } else {
            Process* p = Unk_ProcessFromHandle(pVal->field_18.m_pRec, pVal->field_18.m_id);
            if (p == NULL)
                p = sub_0796530(pSpawner, NULL, NULL, 0, 0, 0xffffffffu);
            pVal->field_18.m_pRec = p != NULL ? p->m_pHandle : NULL;
            pVal->field_18.m_id = p != NULL ? p->field_8c : 0;
        }
        Unk_PartTableD38::Advance(it);
    }
}

// @func 0x008cbd80
// Level reset of the manager (caller sub_08cc530): empties the engine's block buffers, clears
// the slot use counts and m_slotMask, stamps every live slot not yet stamped (as
// sub_08c78f0), sends event 0xc3564d6e (name UNRESOLVED; vox-process.cpp handles the same id)
// to every tracked process and empties the tracker table, kills the process of every +0xd38
// entry's second handle (sub_0a7f5c0) and empties that table and +0xd80, drops all field
// records, and when field_f1c is set raises f19 and bumps the stamps +0xf0e / m_levelStamp.
// field_f10 becomes 3.  [V]
void sub_08cbd80(Unk_ParticleMgr* m)
{
    sub_0b83500(m->m_pEngine);
    memset(m->m_pSlotUse, 0, 0x800);
    __builtin_memset(m->m_slotMask, 0, sizeof(m->m_slotMask));
    for (Unk_BitArrayIter it((const Unk_BitArray1024*)m->m_maskA80); it.Valid(); it.Next()) {
        const uint32_t slot = (uint32_t)it.m_index;
        const uint32_t word = slot >> 6;
        const uint64_t bit = (uint64_t)1 << (slot & 63);
        if (m->m_maskB80[word] & bit)
            continue;
        Unk_PartRootDataHdr* pRoot = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, slot);
        pRoot->field_48 = GetCurrentFrameNumber();
        m->m_maskC00[word] |= bit;
        m->m_maskB80[word] |= bit;
        m->field_f1e = true;
    }

    Unk_PartTrackerTable* pTrackers = (Unk_PartTrackerTable*)m->m_trackers;
    for (Unk_PartTrackerTable::Iter it = pTrackers->Begin(); it.node != pTrackers->EndNode();
         Unk_PartTrackerTable::Advance(it)) {
        Unk_BoxedValue p0 = {0, 0, 0}, p1 = {0, 0, 0}, p2 = {0, 0, 0}, p3 = {0, 0, 0};
        Unk_BoxedValue ret;
        sub_0a71ca0(&ret, NULL, 0, 0xc3564d6e, it.node->value.m_ref.m_pRec, it.node->value.m_ref.m_id,
                    &p0, &p1, &p2, &p3);
    }
    ClearTable(pTrackers);

    Unk_PartTableD38* pD38 = (Unk_PartTableD38*)m->m_tableD38;
    for (Unk_PartTableD38::Iter it = pD38->Begin(); it.node != pD38->EndNode(); Unk_PartTableD38::Advance(it)) {
        if (it.node->value.field_18.m_pRec != NULL)
            sub_0a7f5c0(it.node->value.field_18.m_pRec, it.node->value.field_18.m_id);
    }
    ClearTable(pD38);
    ClearTable((Unk_PartTableD80*)m->m_tableD80);

    memset(m->m_pFields, 0, 0x800);
    m->m_numFields = 0;
    if (m->field_f1c) {
        MgrField<uint8_t>(m, 0xf19) = 1;
        m->pad_f0e++;
        m->m_levelStamp++;
    }
    m->field_f10 = 3;
}

// @func 0x008cc500
// Empty (no callers in the image).
void sub_08cc500(void)
{
}

// Argument block of the game update job (0x20 bytes, allocated by sub_08ccf40).  [V]
struct Unk_PartGameJobArgs
{
    Unk_ParticleMgr* m_pMgr;       // +0x00
    Unk_JobHandle*   m_pCounter;   // +0x08 the manager's m_pGameJob
    bool             m_flag;       // +0x10 sub_08ccf40 argument 4
    uint8_t          pad_11[7];
    uint64_t         m_18;         // +0x18 0
};

// @func 0x008cc510
// Game job entry point (name [N]: the job-name record built by 0x8d06e0).
void ParticleManagerUpdateGameJobEntryPoint(uint64_t arg)
{
    const Unk_PartGameJobArgs* pArgs = (const Unk_PartGameJobArgs*)arg;
    sub_08cc530(pArgs->m_pMgr, pArgs->m_pCounter, pArgs->m_flag);
}

// Elapsed microseconds since 'start', stored at 'offset' of the manager's stats block
// (+0x90 whole update, +0x94 sub_08cb3e0, +0x98 sub_08c7180, +0x9c sub_08c6630, +0xa0 engine
// frame start).  [V] offsets; roles [I].
static inline void StoreGameTime(Unk_ParticleMgr* m, uint32_t offset, uint64_t start)
{
    const uint64_t end = __rdtsc();
    *(float*)((uint8_t*)m->m_pStats + offset) = Unk_TicksToSeconds(end - start) * 1000000.0f;
}

// @func 0x008cc530
// The game update (job ParticleManagerUpdateGameJobEntryPoint).  Under the writer side of the
// manager lock: points +0x38 / +0x40 at the two clocks of the frame-timing block, derives the
// enable bytes +0xf15..+0xf17 from the options +0xf78..+0xf7a (and 'flag'), builds the frame's
// input block (sub_08ccd90, inlined) into +0x28 and makes its stats block current (the old
// one's +0x20 flags go to +0xff0), clears the masks +0xc00 / +0xc80, then runs the passes:
// slot release, module pool update (when +0xf16), level-set change (+0xf19, bumps +0xf0e),
// level reset (sub_08cbd80, when +0xf1b or disabled), input flags, sub_08caa90 and the def
// re-resolve.  When the frame runs (input +0x08) it also runs the timed passes sub_08cb3e0,
// sub_08c7180 and sub_08c6630, the field and tracker passes and, when the frame step (+0xa8)
// is not zero, stamps the trackers and counts field_f10 down (sub_07a2e10 per step).  Last the
// root-data copy list and the engine's frame start (sub_0b84500), all timed.  [V]
void sub_08cc530(Unk_ParticleMgr* m, Unk_JobHandle* pCounter, bool flag)
{
    while (__sync_val_compare_and_swap(&m->m_lock, (int64_t)0, (int64_t)0x8000000000000000ull) != 0) {
    }
    _mm_lfence();
    const uint64_t start = __rdtsc();
    uint8_t* pTime = (uint8_t*)g_1524a70.field_18;
    m->field_38 = pTime + 0x90;
    MgrField<void*>(m, 0x40) = pTime + 0x120;
    const uint32_t stamp = *(const uint32_t*)(pTime + 0x130);
    const float step = *(const float*)(pTime + 0xa8);
    m->m_enabled = m->field_f78;
    MgrField<bool>(m, 0xf16) = m->field_f78 && m->field_f79;
    MgrField<bool>(m, 0xf17) = m->field_f78 && m->field_f7a && flag;

    Unk_PartFrameParams* pFrame = (Unk_PartFrameParams*)sub_08ccd90(m, pCounter);
    m->field_28 = (uint64_t)pFrame;
    MgrField<uint32_t>(m, 0xff0) = m->m_pStats != NULL ? m->m_pStats->field_20 : 0;
    m->m_pStats = pFrame->m_pStats;
    __builtin_memset(m->m_maskC00, 0, sizeof(m->m_maskC00));
    __builtin_memset(m->m_maskC80, 0, sizeof(m->m_maskC80));
    sub_08c7950(m);
    if (MgrField<bool>(m, 0xf16) &&
        sub_08c35a0(m->m_modules, m->m_pGameViews, m->m_numGameViews, m->m_pCounter30, m->field_fcd))
        m->field_f18 = true;
    if (sub_0bef0f0((Unk_LevelSet*)m->m_levels)) {
        MgrField<uint8_t>(m, 0xf19) = 1;
        m->pad_f0e++;
    }
    if (m->field_f1b || !m->m_enabled)
        sub_08cbd80(m);

    uint8_t* pIn = (uint8_t*)m->field_28;
    pIn[0x08] = MgrField<bool>(m, 0xf16) ? !m->field_f1b : false;
    pIn[0x09] = MgrField<uint8_t>(m, 0xf17);
    pIn[0x0a] = MgrField<uint8_t>(m, 0xf1a);
    pIn[0x0b] = MgrField<uint8_t>(m, 0xf19);
    pIn[0x0c] = m->field_f18;
    *(uint16_t*)(pIn + 0x0e) = m->pad_f0e;
    sub_08caa90(m);
    if (m->field_f18)
        sub_08c6110(m);
    m->field_f1c = false;
    MgrField<uint32_t>(m, 0xf18) = 0;   // field_f18 .. field_f1b

    if (((Unk_PartFrameParams*)m->field_28)->field_08) {
        uint64_t t = __rdtsc();
        sub_08cb3e0(m);
        StoreGameTime(m, 0x94, t);
        sub_08c8630(m);
        t = __rdtsc();
        sub_08c7180(m);
        StoreGameTime(m, 0x98, t);
        t = __rdtsc();
        sub_08c6630(m);
        StoreGameTime(m, 0x9c, t);
        sub_08c7000(m);
        sub_08ca820(m);
        if (step != 0.0f) {
            m->m_trackerStamp = stamp;
            if (m->field_f10 != 0) {
                sub_07a2e10(g_1524a70.field_48);
                m->field_f10--;
            }
        }
        sub_08caf90(m);
    }
    Unk_PartRootCopyHdr* pCopies = sub_08c8170(m);
    sub_08c7e90(m);
    const uint64_t t = __rdtsc();
    sub_0b84500(m->m_pEngine, (Unk_PartFrameParams*)m->field_28, (Unk_PartRootCopyList*)pCopies,
                m->m_numGameViews, m->m_pGameViews);
    StoreGameTime(m, 0xa0, t);
    StoreGameTime(m, 0x90, start);
    _mm_sfence();
    __sync_lock_test_and_set(&m->m_lock, (int64_t)0);
}

// @func 0x008ccd90
// Builds the UpdateRender input block of a frame (0x200 bytes, aligned 0x80, context 0x31):
// +0x00 frame number, +0x10 the manager's level set, +0x1c0 a cleared 0x100-byte stats block
// (first word stored with xchg before and after the clear), +0x1c8 a copy of the 0x6c-byte
// options block at +0xf78, +0x1d8 'pCounter', +0x1e0 a new job counter.  No callers in the
// image.  [V]
uint8_t* sub_08ccd90(Unk_ParticleMgr* m, Unk_JobHandle* pCounter)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    uint8_t* pInput = (uint8_t*)sub_0c81270(0x200, &ctx, 0x80);
    __builtin_memset(pInput, 0, 0x200);
    *(int64_t*)pInput = GetCurrentFrameNumber();
    *(Unk_JobHandle**)(pInput + 0x1d8) = pCounter;
    *(Unk_JobHandle**)(pInput + 0x1e0) = sub_0c6a5e0("", 0, "", 1);
    *(uint8_t**)(pInput + 0x10) = m->m_levels;
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x31;
    uint8_t* pStats = (uint8_t*)sub_0c81270(0x100, &ctx2, 0x80);
    __sync_lock_test_and_set((int64_t*)pStats, (int64_t)0);
    *(uint8_t**)(pInput + 0x1c0) = pStats;
    __builtin_memset(pStats, 0, 0x100);
    __sync_lock_test_and_set(*(int64_t**)(pInput + 0x1c0), (int64_t)0);
    Unk_AllocContext ctx3;
    ctx3.field_00 = 0x31;
    uint8_t* pOptions = (uint8_t*)sub_0c81190(0x6c, &ctx3);
    __builtin_memcpy(pOptions, &m->field_f78, 0x6c);
    *(uint8_t**)(pInput + 0x1c8) = pOptions;
    return pInput;
}

// @func 0x008ccf40
// Kicks the game update job (caller GameFramePreRenderUpdate [N]): stores the views (0x10
// bytes apart), creates the job counter +0x20 and kicks ParticleManagerUpdateGameJobEntryPoint
// with the engine's counter and 1 - frame as job arguments.  [V]
void sub_08ccf40(Unk_ParticleMgr* m, int32_t numViews, uint8_t* pViews, bool flag)
{
    m->m_numGameViews = numViews;
    m->m_pGameViews[0] = numViews > 0 ? pViews : NULL;
    m->m_pGameViews[1] = numViews > 1 ? pViews + 0x10 : NULL;
    m->m_pGameJob = sub_0c6a5e0("", 0, "", 1);

    Unk_AllocContext ctx;
    ctx.field_00 = 0x31;
    Unk_PartGameJobArgs* pArgs = (Unk_PartGameJobArgs*)sub_0c81190(sizeof(Unk_PartGameJobArgs), &ctx);
    pArgs->m_pMgr = m;
    pArgs->m_flag = flag;
    pArgs->m_pCounter = m->m_pGameJob;
    pArgs->m_18 = 0;

    Unk_JobDesc desc;
    desc.field_00 = ParticleManagerUpdateGameJobEntryPoint;
    desc.field_08 = (uint64_t)pArgs;
    for (int i = 0; i < 5; ++i)
        desc.field_10[i] = 0;
    desc.field_38 = 0x10;   // overwritten below; both stores are in the image [V]
    desc.field_10[0] = (uint64_t)m->m_pGameJob;
    desc.field_10[1] = (uint64_t)m->m_pEngine->m_pCounter;
    desc.field_10[3] = (uint64_t)(1 - GetCurrentFrameNumber());
    desc.field_38 = 0x11;
    sub_0c6ad30(&desc, 1, NULL, "", 0, "", 3, 0x3f);
}

// @func 0x008cd070
// Waits for the game update job and forgets its counter, waits for the engine's current
// frame, returns +0x28 (caller sub_000ef90).
uint64_t sub_08cd070(Unk_ParticleMgr* m)
{
    if (m->m_pGameJob != NULL)
        sub_0c6b160(m->m_pGameJob, 0, 0);
    m->m_pGameJob = NULL;
    const int64_t frame = GetCurrentFrameNumber();
    if (sub_0b84730(m->m_pEngine, frame))
        sub_0b846d0(m->m_pEngine, frame);
    return m->field_28;
}

// @func 0x008cd0c0
// Waits for the game update job (caller GameFramePreRenderUpdate [N]).
void sub_08cd0c0(Unk_ParticleMgr* m)
{
    if (m->m_pGameJob != NULL)
        sub_0c6b160(m->m_pGameJob, 0, 0);
}

// @func 0x008cd0e0
// Waits for engine frame 'frame' when sub_0b84730 says so (no callers in the image).
void sub_08cd0e0(Unk_ParticleMgr* m, int64_t frame)
{
    if (sub_0b84730(m->m_pEngine, frame))
        sub_0b846d0(m->m_pEngine, frame);
}

// @func 0x008cd110
// Render job entry point (name [N]: the job-name record built by 0x8d06e0).  Runs UpdateRender
// on the views stored by sub_08cd2e0 and records its run time.
void ParticleManagerUpdateRenderJobEntryPoint(uint64_t arg)
{
    const Unk_PartRenderJobArgs* pArgs = (const Unk_PartRenderJobArgs*)arg;
    Unk_ParticleMgr* m = pArgs->m_pMgr;
    // Q14: Read the render job input before sampling the start time.
    auto* input = pArgs->m_pInput;
    const uint64_t start = __rdtsc();
    UpdateRender(m->m_pRenderer, input, m->m_numViews, m->m_pSources);
    StoreRenderTime(m, start, 1000000.0f);
}

// @func 0x008cd200
// The same update run directly (no callers in the image).
void sub_08cd200(Unk_ParticleMgr* m, Unk_PartRenderInput* pInput)
{
    const uint64_t start = __rdtsc();
    UpdateRender(m->m_pRenderer, pInput, m->m_numViews, m->m_pSources);
    StoreRenderTime(m, start, 1000000.0f);
}

// @func 0x008cd2e0
// Called by the main draw (render-mgr.cpp sub_0a96dc0): stores the views (0x38 bytes apart)
// and kicks the render job, which waits on the input block's counter +0x1e0.
void sub_08cd2e0(uint8_t* pParticleMgr, uint32_t numViews, Unk_RenderViewCtx* pViews)
{
    Unk_ParticleMgr* m = Mgr(pParticleMgr);
    uint8_t* pInput = FrameRenderInput();
    sub_08ca140(m);
    m->m_numViews = numViews;
    m->m_pSources[0] = (int32_t)numViews > 0 ? (Unk_EnvSource*)pViews : NULL;
    m->m_pSources[1] = (int32_t)numViews > 1 ? (Unk_EnvSource*)((uint8_t*)pViews + 0x38) : NULL;

    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    Unk_PartRenderJobArgs* pArgs = (Unk_PartRenderJobArgs*)sub_0c81190(sizeof(Unk_PartRenderJobArgs), &ctx);
    pArgs->m_pMgr = m;
    pArgs->m_10 = 0;
    pArgs->m_08 = 0;
    pArgs->m_pInput = (Unk_PartRenderInput*)pInput;

    Unk_JobDesc desc;
    desc.field_00 = ParticleManagerUpdateRenderJobEntryPoint;
    desc.field_08 = (uint64_t)pArgs;
    memset(desc.field_10, 0, 0x30);   // +0x10..+0x40, field_38 included (two 32-byte stores)
    desc.field_38 = 0x10;
    desc.field_10[0] = (uint64_t)InputCounter(pInput, 0x1e0);
    sub_0c6ad30(&desc, 1, NULL, "", 0, "", 3, 0x3f);
}

// @func 0x008cd3f0
// Called by the main draw before the particle passes: waits for the input block's counter
// +0x1e0 and the engine's current frame, then DrawSetup when the input enables drawing.
void sub_08cd3f0(uint8_t* pParticleMgr, int32_t view0)
{
    Unk_ParticleMgr* m = Mgr(pParticleMgr);
    uint8_t* pInput = FrameRenderInput();
    sub_0c6b160(InputCounter(pInput, 0x1e0), 0, 0);
    const int64_t frame = GetCurrentFrameNumber();
    if (sub_0b84730(m->m_pEngine, frame))
        sub_0b846d0(m->m_pEngine, frame);
    if (pInput[9])
        DrawSetup(m->m_pRenderer, view0);
}

// @func 0x008cd470
// One particle pass (six callers in render-mgr.cpp / scene-rendering.cpp).  The seventh
// argument is passed through on the stack.
void sub_08cd470(uint8_t* pMgr, Unk_GfxContext* pCtx, uint32_t a, void* b, void* c, uint32_t d,
                 uint32_t e)
{
    if (FrameRenderInput()[9])
        DrawPass(Mgr(pMgr)->m_pRenderer, pCtx, a, (Unk_PartDrawOut*)b, c, d, e);
}

// @func 0x008cd4e0
// Adds the particle draw items (caller sub_0ab33a0).
void sub_08cd4e0(uint8_t* pParticleMgr, Unk_DrawItemTable* pItems, uint32_t view, uint32_t pass, void* a4)
{
    // The render input block stays in r9, the sixth argument [V 0x8cd502, 0x8cd52e].
    const uint8_t* pInput = FrameRenderInput();
    if (pInput[9])
        sub_0b81a60(Mgr(pParticleMgr)->m_pRenderer, pItems, view, pass, (Unk_PartBuildBuffer*)a4, pInput);
}

// @func 0x008cd550
// End of the render frame (caller sub_0a97640): frees the renderer's job counters, waits for
// the input block's two counters and releases one count of +0x30.
void sub_08cd550(uint8_t* pMgr)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    uint8_t* pInput = FrameRenderInput();
    sub_0b82070(m->m_pRenderer);
    // Two loads of the counter values whose results are unused [V 0xa8d576, 0xa8d581].
    (void)*(volatile uint64_t*)&InputCounter(pInput, 0x1d8)->field_20;
    (void)*(volatile uint64_t*)&InputCounter(pInput, 0x1e0)->field_20;
    sub_0c6a740(InputCounter(pInput, 0x1d8));
    sub_0c6a740(InputCounter(pInput, 0x1e0));
    *(uint16_t*)m->field_f95 = 0;   // one word store over +0xf95 / +0xf96 [V]
    Unk_JobHandle* pCounter = m->m_pCounter30;
    const int64_t value = (int64_t)__sync_fetch_and_add(&pCounter->field_20, (uint64_t)-1) - 1;
    sub_0c6a820(pCounter, value);
}

// @func 0x008cd5c0
// Waits for the game update job and for the engine's current frame (no callers in the image).
void sub_08cd5c0(Unk_ParticleMgr* m)
{
    if (m->m_pGameJob != NULL)
        sub_0c6b160(m->m_pGameJob, 0, 0);
    const int64_t frame = GetCurrentFrameNumber();
    if (sub_0b84730(m->m_pEngine, frame))
        sub_0b846d0(m->m_pEngine, frame);
}

// @func 0x008cd610
// Ten callers, among them the script native kill-all-particles [N].
void sub_08cd610(void* pMgr, bool b)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    m->field_f1b = true;
    if (b)
        m->field_f1c = true;
}

// @func 0x008cd630
// Shutdown (caller GameCloseInternal [N]): engine buffers, renderer, then the 0x400 constant
// buffer pools at +0xe0 of each 0x120-byte record and the record array.  The pools are
// released before the NULL test of the array.  [V]
void sub_08cd630(void* pMgr)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    if (!m->m_initialized)
        return;
    sub_0b83350(m->m_pEngine);
    sub_0b7fb50(m->m_pRenderer);
    // Q14: start at the first pool offset and check for the end after each release.
    uint64_t off = 0xe0;
    do {
        sub_0b621d0((Unk_CBufferPool*)(m->m_pPools + off));
        off += 0x120;
    } while (off != 0x480e0);
    if (m->m_pPools != NULL)
        sub_0c81070(m->m_pPools);
}

// Counter of sub_08cd6a0 (guard 0x16970e0, value 0x16970d0), set with xchg on first use.
struct Unk_PartIdCounter
{
    volatile int32_t m_value;
    Unk_PartIdCounter() { __sync_lock_test_and_set(&m_value, 0); }
};

// @func 0x008cd6a0
// Next non-zero id (no direct callers in the image).
int32_t sub_08cd6a0(void)
{
    static Unk_PartIdCounter s_next;
    int32_t id = __sync_fetch_and_add(&s_next.m_value, 1);
    if (id == 0)
        id = __sync_fetch_and_add(&s_next.m_value, 1);
    return id;
}

// Inline forms of the entity-db property reads (key lookup, then the typed read with a
// default); as Unk_GetPropStringId in unk/level.h.  INFERRED helpers.
static inline Unk_Vec4 GetPropVec(const Unk_EntityDbTable* pTable, StringId32 key, const Unk_Vec4& def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079ec10(v, &def) : def;
}
static inline float GetPropFloat(const Unk_EntityDbTable* pTable, StringId32 key, float def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079ebe0(v, &def) : def;
}
static inline bool GetPropBool(const Unk_EntityDbTable* pTable, StringId32 key, bool def)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079eb50(v, &def) : def;
}

// @func 0x008cd700
// Creates the instance record of a group (caller SpawnGroup): allocates a root-data record
// sized for the group's data (failure: stats bit 0x20000, empty reference), takes a new
// non-zero id (the counter of sub_08cd6a0), fills the instance (magic 0xb007da7a at +0x08,
// frame, owner +0x60, spawner id +0x0c, group +0x30, colour / alpha / +0x70 all 1, time
// scale 1.0, probe offset from the group's parameter 0x8f5a723), clears its environment slot
// (m_pPools + slot * 0x120), copies the group's initial data to +0x150, applies the spawner's
// properties (sub_08cda60) and notes file/line in the debug table +0xff8 when present.  [V]
Unk_ParticleRef sub_08cd700(Unk_ParticleMgr* m, const BoundFrame* pFrame, StringId32 spawnerId,
                            const Unk_ProcessHandle* pOwner, Unk_MpGroupDef* pGroupDef,
                            const char* file, int line)
{
    const Unk_PartGroupView* pGroup = (const Unk_PartGroupView*)pGroupDef;
    Unk_ParticleRef ref;
    const int32_t slot = sub_0b7acc0(m->m_rootData, pGroup->m_numData);
    if (slot == -1) {
        *(uint32_t*)((uint8_t*)m->m_pStats + 0x20) |= 0x20000;
        return ref;
    }
    void** pRecord = sub_0b7ad50(m->m_rootData, (uint32_t)slot);
    const int32_t id = sub_08cd6a0();
    const uint64_t bit = (uint64_t)1 << (slot & 63);
    m->m_maskA80[(uint32_t)slot >> 6] |= bit;
    const uint8_t* pClock = (const uint8_t*)m->field_38;
    const int32_t now = *(const int32_t*)(pClock + 0x10) - *(const int32_t*)(pClock + 0x1c);
    const uint16_t instFlags = (uint16_t)(((pGroup->m_flags & 4) << 5) | 0x2004);
    const uint8_t* pProbe = NULL;
    if (pGroup->m_flags & 4)
        pProbe = (const uint8_t*)sub_0bbdbf0(pGroup->m_pParams, 0x8f5a723);

    Unk_ParticleInst* pInst = (Unk_ParticleInst*)*pRecord;
    uint8_t* p = (uint8_t*)pInst;
    *(uint32_t*)(p + 0x08) = 0xb007da7a;
    pInst->field_00 = (uint32_t)id;
    pInst->m_frame = *pFrame;
    pInst->m_flags = instFlags;
    *(uint16_t*)(p + 0x06) = *(const uint16_t*)((const uint8_t*)pRecord + 0x20);
    *(int32_t*)(p + 0x14) = now;
    *(int32_t*)(p + 0x18) = now;
    *(uint16_t*)(p + 0x1c) = 0;
    *(uint16_t*)(p + 0x20) = 0x100;
    *(uint16_t*)(p + 0x1e) = 0x100;
    pInst->m_pList = (Unk_PartDrawList*)pGroupDef;
    *(uint64_t*)(p + 0x38) = 0;
    *(uint32_t*)(p + 0x40) = pGroup->m_nameId;
    *(uint32_t*)(p + 0x0c) = spawnerId;
    *(uint32_t*)(p + 0x68) = pOwner->m_id;
    *(Unk_ProcessHandleRec**)(p + 0x60) = pOwner->m_pRec;
    *(uint8_t*)(p + 0x22) = 0;
    pInst->m_probeOfs = pProbe != NULL ? *pProbe : 0;
    *(uint64_t*)(p + 0x88) = 0;
    *(uint64_t*)(p + 0x48) = ~0ull;

    uint8_t* pEnv = m->m_pPools + (uint32_t)slot * 0x120;
    pInst->m_pEnv = (Unk_PartEnv*)pEnv;
    *(uint16_t*)(pEnv + 0) = 0;
    *(uint16_t*)(pEnv + 2) = (uint16_t)slot;
    __builtin_memset(pEnv + 0x10, 0, 0xd0);
    sub_0b62100((Unk_CBufferPool*)((uint8_t*)pInst->m_pEnv + 0xe0));
    const __m128 one = _mm_set1_ps(1.0f);
    _mm_storeu_ps((float*)(p + 0x50), one);
    _mm_storeu_ps((float*)(p + 0x70), one);
    *(float*)(p + 0x80) = 1.0f;
    *(float*)(p + 0x84) = 1.0f;
    *(uint32_t*)(p + 0x10) = 0;
    __builtin_memset(p + 0xf0, 0, 0x60);
    memcpy(pInst->m_data, pGroup->m_pData, (size_t)pGroup->m_numData * 4);

    m->m_pSlotUse[slot] = 0;
    m->m_slotMask[(uint32_t)slot >> 6] &= ~bit;
    m->field_f1e = true;
    ref.m_p = pRecord;
    ref.m_gen = (uint32_t)id;
    if (spawnerId != 0) {
        const EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
        if (pSpawner != NULL)
            sub_08cda60(m, ref, pSpawner);
    }
    uint8_t* pDebug = MgrField<uint8_t*>(m, 0xff8);
    if (pDebug != NULL) {
        *(const char**)(pDebug + (uint32_t)slot * 16) = file;
        *(int32_t*)(pDebug + (uint32_t)slot * 16 + 8) = line;
    }
    return ref;
}

// @func 0x008cda60
// Applies an entity spawner's properties to a new instance (caller sub_08cd700): colour
// (0x71e73c6c, default 1), +0x70 (0x5c11f709, default 1), +0x7c (0x32cd6528, default the
// float 0x603f8bb3 or 1 in all lanes), flags 0x200 / 0x400 (bools 0x392f5b59 / 0xae00db4d,
// through sub_08cedf0, inlined), alpha (0xe13adc9f, default 1), +0x10 (string id 0xfe1e116f),
// then every float effect parameter whose id is also a spawner property (default -1, through
// sub_08ce110, inlined).  No lock is taken.  The property strings are UNRESOLVED.  [V]
bool sub_08cda60(Unk_ParticleMgr* m, Unk_ParticleRef ref, const EntitySpawner* pSpawner)
{
    if (!m->m_enabled)
        return false;
    if (ref.m_p == NULL || ref.m_gen == 0)
        return false;
    Unk_ParticleInst* pInst = *(Unk_ParticleInst**)ref.m_p;
    if (pInst == NULL || pInst->field_00 != ref.m_gen)
        return false;
    Unk_ParticleInstCtl* c = Ctl(pInst);
    const Unk_EntityDbTable* pProps = pSpawner->m_pProps;

    const Unk_Vec4 kOne(_mm_set1_ps(1.0f));
    const Unk_Vec4 color = GetPropVec(pProps, 0x71e73c6cu, kOne);
    const Unk_Vec4 v70 = GetPropVec(pProps, 0x5c11f709u, kOne);
    const float f = GetPropFloat(pProps, 0x603f8bb3u, 1.0f);
    const Unk_Vec4 v7c = GetPropVec(pProps, 0x32cd6528u, Unk_Vec4(_mm_set1_ps(f)));
    const bool a = GetPropBool(pProps, 0x392f5b59u, false);
    const bool b = GetPropBool(pProps, 0xae00db4du, false);
    sub_08cedf0(m, &ref, a, b);
    c->m_flags |= 8;
    c->m_alpha = GetPropFloat(pProps, 0xe13adc9fu, 1.0f);
    _mm_store_ss(&c->m_color[0], color.m);
    c->m_color[1] = _mm_cvtss_f32(_mm_shuffle_ps(color.m, color.m, 0x55));
    c->m_color[2] = _mm_cvtss_f32(_mm_shuffle_ps(color.m, color.m, 0xaa));
    _mm_store_ss(&c->field_70[0], v70.m);
    c->field_70[1] = _mm_cvtss_f32(_mm_shuffle_ps(v70.m, v70.m, 0x55));
    c->field_70[2] = _mm_cvtss_f32(_mm_shuffle_ps(v70.m, v70.m, 0xaa));
    _mm_store_ss(&c->field_7c[0], v7c.m);
    c->field_7c[1] = _mm_cvtss_f32(_mm_shuffle_ps(v7c.m, v7c.m, 0x55));
    c->field_7c[2] = _mm_cvtss_f32(_mm_shuffle_ps(v7c.m, v7c.m, 0xaa));
    c->field_10 = Unk_GetPropStringId(pProps, 0xfe1e116fu);

    // The parameter table of the draw list (+0x20): +0x00 count, +0x08 the ids.  No NULL test
    // of the draw list here.  [V]
    const uint8_t* pTable = *(const uint8_t* const*)((const uint8_t*)pInst->m_pList + 0x20);
    const uint32_t n = *(const uint32_t*)pTable;
    for (uint32_t i = 0; i != n; ++i) {
        const uint32_t id = (*(const uint32_t* const*)(pTable + 8))[i];
        if (id == 0)
            continue;
        const Unk_EntityDbValue* v = sub_079ea80(pProps, id);
        if (v == NULL)
            continue;
        float def = -1.0f;
        sub_08ce110(m, &ref, id, sub_079ebe0(v, &def));
    }
    return true;
}

// @func 0x008cde20
// SpawnFields [N assert function name] (caller SpawnGroup): adds a field record for root-data
// slot 'slot' (at most 64), marks the slot in use and advances the spawn seed unless the
// definition brings its own (+0x4a).
bool SpawnFields(Unk_ParticleMgr* m, Unk_PartDef* pDef, uint16_t slot)
{
    const uint32_t n = m->m_numFields;
    if (n > 0x3f)
        return false;
    m->m_numFields = n + 1;
    Unk_PartFieldRec* pFields = m->m_pFields;
    const uint8_t* pRaw = (const uint8_t*)pDef;
    pFields[n].field_00 = 0;
    pFields[n].m_slot = slot;
    pFields[n].field_04 = pDef->field_20;
    pFields[n].m_pDef = pDef;
    pFields[n].m_pRootData = (Unk_PartRootDataHdr*)sub_0b7ae00(m->m_rootData, slot);
    RECON_ASSERT(pFields[n].m_pRootData->m_size <= 0x400,
                 "field.m_pRootData->m_size <= ParticleRootData::kMaxSize", s_file, "SpawnFields", 0x977);
    uint16_t seed = *(const uint16_t*)(pRaw + 0x4a);
    if (seed == 0)
        seed = m->m_seed;
    pFields[n].m_seed = seed;
    m->m_pSlotUse[slot] = 1;
    // Q14: the word index is shifted as 64 bits (shr r15, 6).
    m->m_slotMask[(uint64_t)slot >> 6] |= (uint64_t)1 << (slot & 63);
    uint16_t next = m->m_seed;
    if (*(const uint16_t*)(pRaw + 0x4a) == 0)
        next = (uint16_t)(next * 0x6255 + 0x3619);
    m->m_seed = next;
    return true;
}

// @func 0x008cdf50
// Spawns an effect through the engine.  Definitions of kind 5 (+0x198) first look up their
// module: the id is the value of key 0xf19e22dc in the definition's table +0x1a8 (0 when
// absent); a missing module sets bit 0x20000 of the stats flags.  UNRESOLVED: the role of
// kind 5 and of the key.
Unk_PartBlock* sub_08cdf50(Unk_ParticleMgr* m, Unk_PartDef* pDef, uint16_t slot, Unk_ParticleInst* pInst)
{
    uint8_t* pRaw = (uint8_t*)pDef;
    if (*(uint16_t*)(pRaw + 0x198) == 5) {
        uint32_t id = 0;
        const Unk_DcHashTable* pTable = *(const Unk_DcHashTable**)(pRaw + 0x1a8);
        if (pTable != NULL) {
            const uint32_t* pValue = (const uint32_t*)sub_0bbdbf0(pTable, 0xf19e22dcu);
            if (pValue != NULL)
                id = *pValue;
        }
        void* pModule = sub_08c4120(m->m_modules, id);
        *(void**)(pRaw + 0x1b0) = pModule;
        if (pModule == NULL)
            m->m_pStats->field_20 |= 0x20000;
    }
    return SpawnEffect(m->m_pEngine, pDef, slot, pInst, &m->m_seed);
}

// @func 0x008cdff0
// True unless the reference designates a live instance whose root-data slot use (+0xd00) is
// non-zero.  UNRESOLVED: the slot pointer is passed to GetIndex as a root-data record.
bool sub_08cdff0(void* pMgr, const Unk_ParticleRef* pRef)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = true;
    if (Resolve(m, pRef) != NULL) {
        const uint32_t index = sub_0b7adb0(m->m_rootData, pRef->m_p);
        if (index != 0xffffffffu)
            result = m->m_pSlotUse[index] == 0;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008ce0a0
// Kill: sets instance flag 1, or 2 when b.
void sub_08ce0a0(void* pMgr, const Unk_ParticleRef* pRef, bool b)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL)
        Ctl(pInst)->m_flags |= (uint16_t)(b + 1);
    ReleaseRead(m);
}

// @func 0x008ce110
// sub_08ce1a0 without the lock (no callers in the image).
bool sub_08ce110(void* pMgr, const Unk_ParticleRef* pRef, uint32_t id, float f)
{
    Unk_ParticleInst* pInst = Resolve(Mgr(pMgr), pRef);
    if (pInst == NULL)
        return false;
    const uint16_t* pParam = FindParam(pInst, id);
    if (pParam == NULL || pParam[1] != 1)
        return false;
    pInst->m_data[pParam[0]] = f;
    return true;
}

// @func 0x008ce1a0
// Sets the float effect parameter 'id'.
bool sub_08ce1a0(void* pMgr, const Unk_ParticleRef* pRef, U32 id, float f)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        const uint16_t* pParam = FindParam(pInst, id);
        if (pParam != NULL && pParam[1] == 1) {
            pInst->m_data[pParam[0]] = f;
            result = true;
        }
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008ce270
// Sets the vector effect parameter 'id' (x, y, z).
bool sub_08ce270(void* pMgr, const Unk_ParticleRef* pRef, U32 id, const Unk_Vec4* pVec)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        const uint16_t* pParam = FindParam(pInst, id);
        if (pParam != NULL && pParam[1] == 3) {
            const __m128 v = _mm_loadu_ps((const float*)pVec);
            float* pDst = &pInst->m_data[pParam[0]];
            _mm_store_ss(&pDst[0], v);
            pDst[1] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
            pDst[2] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
            result = true;
        }
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008ce360
// Applies a list of effect parameters (seven callers, among them UpdateContinuousFire [N]):
// 'count' records, or up to a type-0 record when count is -1.  Each record goes through
// sub_08ce270 (type 1) or sub_08ce1a0 (type 2, inlined in the image); every one is applied
// and the result is true only if all succeeded.  A type-0 record ends the list early; an
// unknown type ends it with false.  False when the reference is dead or pParams is NULL.
// The setters take the reader lock again while this function holds it.  [V]
bool sub_08ce360(void* pMgr, const Unk_ParticleRef* pRef, const Unk_PartEffectParam* pParams, int32_t count)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL && pParams != NULL) {
        bool ok = true;
        bool done = false;
        for (int64_t i = 0; !done && (i < count || (count == -1 && pParams[i].m_type != 0)); ++i) {
            switch (pParams[i].m_type) {
            case 1:
                ok &= sub_08ce270(pMgr, pRef, pParams[i].m_id, &pParams[i].m_vec);
                break;
            case 2:
                ok &= sub_08ce1a0(pMgr, pRef, pParams[i].m_id, pParams[i].m_value);
                break;
            case 0:
                done = true;
                break;
            default:
                ok = false;
                done = true;
                break;
            }
        }
        result = ok;
    }
    ReleaseRead(m);
    return result;
}

// Parameter set read by sub_08ce710: count +0x00, 8-byte entries +0x08, float data +0x10.
// Entry types (jump table 0x113d260): 0 float, 1 vector, 2 random float in [d0, d1],
// 3 random vector in [d0, d1] x [d2, d3] x [d4, d5].  [V] layout; names INFERRED.
struct Unk_PartParamSetEntry
{
    uint32_t m_id;      // +0x00 effect parameter id
    uint16_t m_type;    // +0x04
    uint16_t m_index;   // +0x06 first float in the data
};
struct Unk_PartParamSet
{
    uint32_t                     m_count;     // +0x00
    uint32_t                     pad_04;
    const Unk_PartParamSetEntry* m_pEntries;  // +0x08
    const float*                 m_pData;     // +0x10
};

// Writes one effect parameter under the reader lock: false when the reference no longer
// resolves, the group has no parameter 'id' or the parameter has another type.  [V] (the
// four inlined copies in sub_08ce710)
static inline bool WriteParam(Unk_ParticleMgr* m, const Unk_ParticleRef* pRef, uint32_t id,
                              uint16_t type, const float* v)
{
    AcquireRead(m);
    bool ok = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL && pInst->m_pList != NULL) {
        const uint16_t* pSlot = FindParam(pInst, id);
        if (pSlot != NULL && pSlot[1] == type) {
            for (int i = 0; i < (type == 3 ? 3 : 1); ++i)
                pInst->m_data[pSlot[0] + i] = v[i];
            ok = true;
        }
    }
    ReleaseRead(m);
    return ok;
}

// @func 0x008ce710
// Applies a parameter set to an instance (no callers in the image): each entry writes a float
// or vector effect parameter, the random kinds drawing from the manager's seed (one step per
// component, drawn before the write is tried).  Returns false when the reference does not
// resolve at the start, the set is NULL, or any write fails; unknown entry types are skipped.
// The outer reader lock is held throughout; every write takes it again.  [V]
bool sub_08ce710(void* pMgr, const Unk_ParticleRef* pRef, const Unk_PartParamSet* pSet)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool ok = false;
    if (Resolve(m, pRef) != NULL && pSet != NULL) {
        ok = true;
        for (uint32_t i = 0; i < pSet->m_count; ++i) {
            const Unk_PartParamSetEntry& e = pSet->m_pEntries[i];
            const float* d = pSet->m_pData + e.m_index;
            float v[3];
            bool wrote;
            switch (e.m_type) {
            case 0:
                wrote = WriteParam(m, pRef, e.m_id, 1, d);
                break;
            case 1:
                wrote = WriteParam(m, pRef, e.m_id, 3, d);
                break;
            case 2: {
                const uint16_t seed = m->m_seed;
                const float r = (d[1] - d[0]) * ((float)seed * (1.0f / 65536.0f));
                m->m_seed = (uint16_t)(seed * 0x6255 + 0x3619);
                v[0] = r + d[0];
                wrote = WriteParam(m, pRef, e.m_id, 1, v);
                break;
            }
            case 3: {
                const uint16_t s0 = m->m_seed;
                const uint16_t s1 = (uint16_t)(s0 * 0x6255 + 0x3619);
                const uint16_t s2 = (uint16_t)(s1 * 0x6255 + 0x3619);
                v[0] = (d[1] - d[0]) * ((float)s0 * (1.0f / 65536.0f)) + d[0];
                v[1] = (d[3] - d[2]) * ((float)s1 * (1.0f / 65536.0f)) + d[2];
                v[2] = ((float)s2 * (1.0f / 65536.0f)) * (d[5] - d[4]) + d[4];
                m->m_seed = (uint16_t)(s2 * 0x6255 + 0x3619);
                wrote = WriteParam(m, pRef, e.m_id, 3, v);
                break;
            }
            default:
                continue;
            }
            ok = ok && wrote;
        }
    }
    ReleaseRead(m);
    return ok;
}

// @func 0x008ced70
// Writes instance byte +0x22 (callers SpawnSingleBloodMaskEffect, FireEffect [N]).
bool sub_08ced70(void* pMgr, const Unk_ParticleRef* pRef, uint8_t value)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Ctl(pInst)->field_22 = value;
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cedf0
// sub_08cee40 without the lock (no callers in the image).
bool sub_08cedf0(void* pMgr, const Unk_ParticleRef* pRef, bool a, bool b)
{
    Unk_ParticleInst* pInst = Resolve(Mgr(pMgr), pRef);
    if (pInst == NULL)
        return false;
    Ctl(pInst)->m_flags |= (uint16_t)((b << 10) | (a << 9));
    return true;
}

// @func 0x008cee40
// Sets instance flags 0x200 (a) and 0x400 (b); never clears them.
bool sub_08cee40(void* pMgr, const Unk_ParticleRef* pRef, bool a, bool b)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Ctl(pInst)->m_flags |= (uint16_t)((b << 10) | (a << 9));
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// Bookkeeping after an instance's bound frame (+0x90) changed: flag 0x4 set and 0x800 cleared
// (set again at the end), the new position / rotation kept at +0xf0, the parent space copied
// to +0x110 and the world locator to m_loc (+0x130).  [V] (sub_08ceed0, sub_08cf040,
// sub_08cf1b0 inline the same sequence)
static inline void FrameMoved(Unk_ParticleInst* pInst, __m128 pos, __m128 rot)
{
    Unk_ParticleInstCtl* c = Ctl(pInst);
    c->m_flags = (uint16_t)((c->m_flags & 0xf7fb) | 4);
    _mm_storeu_ps(c->m_prevPos, pos);
    _mm_storeu_ps(c->m_prevRot, rot);
    const Locator* pParent = pInst->m_frame.GetParentSpace();
    _mm_storeu_ps(c->m_parentPos, pParent->m_pos.m);
    _mm_storeu_ps(c->m_parentRot, pParent->m_rot.m);
    pInst->m_loc = pInst->m_frame.GetLocatorWs();
    c->m_flags |= 0x800;
}

// @func 0x008ceed0
// Moves an instance to a new position (x, y, z compared); true also when unchanged.
bool sub_08ceed0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pPos)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        result = true;
        const __m128 pos = _mm_loadu_ps((const float*)pPos);
        if ((_mm_movemask_ps(_mm_cmpeq_ps(pos, pInst->m_frame.m_loc.m_pos.m)) & 7) != 7) {
            pInst->m_frame.m_loc.m_pos.m = pos;
            FrameMoved(pInst, pos, pInst->m_frame.m_loc.m_rot.m);
        }
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf040
// Moves an instance to a new locator (position x, y, z and all four rotation lanes
// compared); true also when unchanged.  Eleven callers.
bool sub_08cf040(void* pMgr, const Unk_ParticleRef* pRef, Unk_Vec4 pos, Unk_Vec4 rot)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        const __m128 p = pos.m;
        const __m128 r = rot.m;
        if ((_mm_movemask_ps(_mm_cmpeq_ps(p, pInst->m_frame.m_loc.m_pos.m)) & 7) != 7 ||
            _mm_movemask_ps(_mm_cmpeq_ps(r, pInst->m_frame.m_loc.m_rot.m)) != 0xf) {
            pInst->m_frame.m_loc.m_pos.m = p;
            pInst->m_frame.m_loc.m_rot.m = r;
            FrameMoved(pInst, p, r);
        }
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf1b0
// Replaces an instance's bound frame when the binding or the locator differs (position
// x, y, z, all four rotation lanes); true also when unchanged.
bool sub_08cf1b0(void* pMgr, const Unk_ParticleRef* pRef, const BoundFrame* pFrame)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        result = true;
        if (!(pInst->m_frame == *pFrame) ||
            (_mm_movemask_ps(_mm_cmpeq_ps(pInst->m_frame.m_loc.m_pos.m, pFrame->m_loc.m_pos.m)) & 7) != 7 ||
            _mm_movemask_ps(_mm_cmpeq_ps(pInst->m_frame.m_loc.m_rot.m, pFrame->m_loc.m_rot.m)) != 0xf) {
            pInst->m_frame = *pFrame;
            FrameMoved(pInst, pInst->m_frame.m_loc.m_pos.m, pInst->m_frame.m_loc.m_rot.m);
        }
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf360
// Sets the three floats +0x7c to one value (no callers in the image).
bool sub_08cf360(void* pMgr, const Unk_ParticleRef* pRef, const float* pValue)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Unk_ParticleInstCtl* c = Ctl(pInst);
        c->m_flags |= 8;
        const float v = *pValue;
        c->field_7c[0] = v;
        c->field_7c[1] = v;
        c->field_7c[2] = v;
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf3f0
// Sets the three floats +0x7c from a vector (no callers in the image).
bool sub_08cf3f0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pValue)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Unk_ParticleInstCtl* c = Ctl(pInst);
        c->m_flags |= 8;
        const __m128 v = _mm_loadu_ps((const float*)pValue);
        _mm_store_ss(&c->field_7c[0], v);
        c->field_7c[1] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
        c->field_7c[2] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf490
// Sets the colour (x, y, z of the vector); script native set-effect-color-vec [N].
bool sub_08cf490(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pColor)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Unk_ParticleInstCtl* c = Ctl(pInst);
        c->m_flags |= 8;
        const __m128 v = _mm_loadu_ps((const float*)pColor);
        _mm_store_ss(&c->m_color[0], v);
        c->m_color[1] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
        c->m_color[2] = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf520
// Sets the alpha; script native set-effect-alpha [N].
bool sub_08cf520(void* pMgr, const Unk_ParticleRef* pRef, float alpha)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Unk_ParticleInstCtl* c = Ctl(pInst);
        c->m_flags |= 8;
        c->m_alpha = alpha;
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cf5a0
// Sets the time scale (8.8 fixed point, truncated); script native set-effect-time-scale [N].
bool sub_08cf5a0(void* pMgr, const Unk_ParticleRef* pRef, float timeScale)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Ctl(pInst)->m_timeScale = (uint16_t)(int32_t)(timeScale * 256.0f);
        result = true;
    }
    ReleaseRead(m);
    return result;
}

// ndjob::IsRenderFrameJob() [N assert text]: the current job's query byte +0x38 has bit 7.
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// @func 0x008cf620
// Applies a named float list to an instance (caller FireEffect [N]): alpha (0xe13adc9f),
// colour (0x90cfc551, 0xcb1b754a, 0xdcde1e21), +0x70 (0xdac8363d, 0xde092b8a, 0xd34a0d53)
// and +0x7c (0xfd41ef19, 0xf980f2ae, 0xf4c3d477), each 1 when absent; then every effect
// parameter of the group's table whose id is in the list, when it is a float parameter (type
// 1).  Each parameter write takes the reader lock again and re-resolves the reference.
// Returns false when the reference does not resolve.  The ids' strings are UNRESOLVED.  [V]
bool sub_08cf620(void* pMgr, const Unk_ParticleRef* pRef, const void* pList)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst == NULL) {
        ReleaseRead(m);
        return false;
    }
    static const uint32_t kIds[10] = {0xe13adc9f, 0x90cfc551, 0xcb1b754a, 0xdcde1e21, 0xdac8363d,
                                      0xde092b8a, 0xd34a0d53, 0xfd41ef19, 0xf980f2ae, 0xf4c3d477};
    const void* pEntries[10];
    for (int i = 0; i < 10; ++i)
        pEntries[i] = sub_0a0c330(pList, kIds[i]);
    float v[10];
    for (int i = 0; i < 10; ++i)
        v[i] = pEntries[i] != NULL ? sub_09d4630(pEntries[i]) : 1.0f;

    Unk_ParticleInstCtl* c = Ctl(pInst);
    c->m_flags |= 8;
    c->m_alpha = v[0];
    c->m_color[0] = v[1];
    c->m_color[1] = v[2];
    c->m_color[2] = v[3];
    c->field_70[0] = v[4];
    c->field_70[1] = v[5];
    c->field_70[2] = v[6];
    c->field_7c[0] = v[7];
    c->field_7c[1] = v[8];
    c->field_7c[2] = v[9];

    // The parameter table: count +0x00, ids +0x08.  [V]
    const uint8_t* pTable = *(const uint8_t* const*)((const uint8_t*)pInst->m_pList + 0x20);
    const uint32_t count = *(const uint32_t*)pTable;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t id = (*(const uint32_t* const*)(pTable + 8))[i];
        if (id == 0)
            continue;
        const void* pEntry = sub_0a0c330(pList, id);
        if (pEntry == NULL)
            continue;
        const float f = sub_09d4630(pEntry);
        AcquireRead(m);
        Unk_ParticleInst* pCur = Resolve(m, pRef);
        if (pCur != NULL && pCur->m_pList != NULL) {
            const uint16_t* pSlot = FindParam(pCur, id);
            if (pSlot != NULL && pSlot[1] == 1)
                pCur->m_data[pSlot[0]] = f;
        }
        ReleaseRead(m);
    }
    ReleaseRead(m);
    return true;
}

// @func 0x008cfa30
// Attaches the world locator of a bound frame to an instance (caller sub_08c1490): appends it
// to the instance's locator list (created on first use), counts one more use of the
// instance's root-data slot and marks the slot.  False when the list is full (32); the list
// is still attached then.  [V]
bool sub_08cfa30(void* pMgr, const Unk_ParticleRef* pRef, BoundFrame* pFrame)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    AcquireRead(m);
    bool result = false;
    Unk_ParticleInst* pInst = Resolve(m, pRef);
    if (pInst != NULL) {
        Unk_ParticleInstCtl* c = Ctl(pInst);
        const uint32_t index = sub_0b7adb0(m->m_rootData, pRef->m_p);
        Unk_PartLocList* pList = c->m_pLocList;
        if (pList == NULL || !(c->m_flags & 0x1000)) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x31;
            pList = (Unk_PartLocList*)sub_0c81190(sizeof(Unk_PartLocList), &ctx);
            __builtin_memset((void*)pList, 0, sizeof(Unk_PartLocList));
        }
        const uint64_t n = pList->m_count;
        if (n <= 0x1f) {
            pList->m_count = n + 1;
            pList->m_locs[n] = pFrame->GetLocatorWs();
            m->m_pSlotUse[index]++;
            m->m_slotMask[index >> 6] |= (uint64_t)1 << (index & 63);
            result = true;
        }
        c->m_pLocList = pList;
        c->m_flags |= 0x1000;
    }
    ReleaseRead(m);
    return result;
}

// @func 0x008cfbb0
// SetRuntimeLight [N assert function name], point-light overload (no callers in the image).
// Only kind 0 is handled.  The record handed to the renderer: position, a zero direction,
// colour times intensity, radius, cosine -1 and a range of 1e-4.
void sub_08cfbb0(void* pMgr, const int32_t* pKind, const Unk_RtPointLight* pLight)
{
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "SetRuntimeLight", 0xbcb);
    if (*pKind != 0)
        return;
    Unk_EnvXform rec;
    rec.m_row[0] = _mm_loadu_ps(pLight->m_pos);
    rec.m_row[1] = _mm_setzero_ps();
    rec.m_row[2] = _mm_mul_ps(_mm_set1_ps(pLight->m_intensity), _mm_loadu_ps(pLight->m_color));
    rec.m_t[0] = pLight->m_radius;
    rec.m_t[1] = -1.0f;
    rec.m_t[2] = 0.0001f;
    sub_0b810f0(Mgr(pMgr)->m_pRenderer, &rec);
}

// @func 0x008cfc70
// SetRuntimeLight [N assert function name], spot-light overload (caller AddGameRuntimeLights
// [N]).  The cone is stored as cos(angle0 / 2) and max(cos(angle1 / 2) - cos(angle0 / 2), 1e-4).
void sub_08cfc70(void* pMgr, const int32_t* pKind, const Unk_RtSpotLight* pLight)
{
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "SetRuntimeLight", 0xbde);
    if (*pKind != 0)
        return;
    Unk_EnvXform rec;
    rec.m_row[0] = _mm_loadu_ps(pLight->m_pos);
    rec.m_row[1] = _mm_loadu_ps(pLight->m_dir);
    rec.m_row[2] = _mm_mul_ps(_mm_set1_ps(pLight->m_intensity), _mm_loadu_ps(pLight->m_color));
    rec.m_t[0] = pLight->m_radius;
    const float cos0 = cosf(0.5f * pLight->m_angle0);
    const float cos1 = cosf(0.5f * pLight->m_angle1);
    const float range = _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(cos1 - cos0), _mm_set_ss(0.0001f)));   // vmaxss [V]
    rec.m_t[1] = cos0;
    rec.m_t[2] = range;
    sub_0b810f0(Mgr(pMgr)->m_pRenderer, &rec);
}

// @func 0x008cfd80
// Adds a level to the manager's level set (callers sub_0011070, sub_079a260).
void sub_08cfd80(void* pMgr, void* pLevel, bool primary)
{
    if (pLevel != NULL)
        sub_0bef090((Unk_LevelSet*)Mgr(pMgr)->m_levels, pLevel, primary);
}

// @func 0x008cfda0
void sub_08cfda0(void* pMgr)
{
    Mgr(pMgr)->m_seed = 0x3619;
}

// @func 0x008cfdb0
// No callers in the image.
bool sub_08cfdb0(Unk_ParticleMgr* m, uint32_t skip)
{
    return sub_0b80eb0(m->m_pRenderer, skip);
}

// @func 0x008cfdc0
// No callers in the image.
float sub_08cfdc0(Unk_ParticleMgr* m, bool skip)
{
    return sub_0b80eb0(m->m_pRenderer, skip) ? 1.0f : 0.0f;
}

// @func 0x008cfdf0
// Caller GameConfig [N].
void sub_08cfdf0(void* pMgr, bool b)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    m->field_f78 = b;
    if (b) {
        m->field_f1b = true;
        m->field_f1c = true;
    }
}

// @func 0x008cfe10
// No callers in the image.
bool sub_08cfe10(const Unk_ParticleMgr* m)
{
    return m->field_f78;
}

// @func 0x008cfe20
bool sub_08cfe20(const void* pMgr)
{
    return ((const Unk_ParticleMgr*)pMgr)->field_f91;
}

// @func 0x008cfe30
// Caller level-mgr.cpp: waits for the game job and for the previous frame of the engine (the
// clock's frame counter, g_1524a70.field_18 +0x28, minus one), then runs the module pool
// update; success sets +0xf18.
void sub_08cfe30(void* pMgr)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    if (!m->m_initialized)
        return;
    int64_t frame = *(const int64_t*)((const uint8_t*)g_1524a70.field_18 + 0x28);
    if (m->m_pGameJob != NULL)
        sub_0c6b160(m->m_pGameJob, 0, 0);
    if (frame > 0) {
        --frame;
        if (sub_0b84730(m->m_pEngine, frame))
            sub_0b846d0(m->m_pEngine, frame);
    }
    if (sub_08c35a0(m->m_modules, NULL, 0, m->m_pCounter30, m->field_fcd))
        m->field_f18 = true;
}

// Waits for the game update job and for the engine's current frame (the body of sub_08cd5c0,
// inlined by the spawn functions).  [V]
static inline void WaitForEngine(Unk_ParticleMgr* m)
{
    if (m->m_pGameJob != NULL)
        sub_0c6b160(m->m_pGameJob, 0, 0);
    const int64_t frame = GetCurrentFrameNumber();
    if (sub_0b84730(m->m_pEngine, frame))
        sub_0b846d0(m->m_pEngine, frame);
}

// @func 0x008cfeb0
// Spawns the effect named by property 0xe57536b9 of the entity spawner 'spawnerId' at the
// spawner's bound frame; {NULL, 0} when there is no such spawner.  The first argument after
// the manager is the spawner id: it is the lookup key of sub_07a0730 and becomes SpawnGroup's
// spawner argument, the effect comes from the property.  [V]
Unk_ParticleRef sub_08cfeb0(void* pMgr, StringId32 spawnerId, Unk_ProcessHandleRec* rec, U32 pid,
                            const char* file, int line)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    if (pSpawner == NULL)
        return Unk_ParticleRef();
    // Q14: Unk_GetPropStringId written out, so that the default's slot precedes the frame's.
    union { StringId32 m_id; U64 m_raw; } def;
    def.m_id = 0;
    const Unk_EntityDbValue* pValue = sub_079ea80(pSpawner->m_pProps, 0xe57536b9u);
    const StringId32 effect = pValue ? sub_079eba0(pValue, &def.m_id) : 0;
    BoundFrame frame = sub_0796fb0(pSpawner);
    WaitForEngine(m);
    return SpawnGroup(m, &frame, spawnerId, rec, pid, effect, file, line);
}

// IsFinite(bf) [N assert text]: no lane of the world position (x, y, z) or rotation has an
// all-ones exponent.  [V]
static inline bool IsFinite(const Locator& loc)
{
    const __m128 kExp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 pos = _mm_permute_ps(loc.m_pos.m, 0xa4);
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(pos, kExp), kExp)) != 0)
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(loc.m_rot.m, kExp), kExp)) == 0;
}

// @func 0x008cffe0
// Spawn [N assert function name]: spawns an effect at a bound frame (55 callers).  When the
// owner handle resolves to a live process, the spawner returned by its vf_138 supplies the
// spawner id (+0x28).
Unk_ParticleRef sub_08cffe0(void* pMgr, const BoundFrame* pFrame, StringId32 effect, Unk_ProcessHandleRec* rec, U32 pid,
                            const char* file, int line)
{
    Unk_ParticleMgr* m = Mgr(pMgr);
    const Locator loc = const_cast<BoundFrame*>(pFrame)->GetLocatorWs();
    RECON_ASSERTF(IsFinite(loc), "IsFinite(bf)", s_file, "Spawn", 0xc6a,
                  "Someone called me with a bad bound frame. This is not a particle bug, please call the next guy up in the call stack!");
    WaitForEngine(m);
    StringId32 spawnerId = 0;
    Process* pOwner = Unk_ProcessFromHandle(rec, pid);
    if (pOwner != NULL) {
        const EntitySpawner* pSpawner = (const EntitySpawner*)pOwner->vf_138();
        if (pSpawner != NULL)
            spawnerId = pSpawner->m_nameId;
    }
    return SpawnGroup(m, pFrame, spawnerId, rec, pid, effect, file, line);
}

// @func 0x008d01a0
// The options block at +0xf78 of g_16970f0, read through the GOT (caller sub_08c35a0).
uint8_t* sub_08d01a0(void)
{
    return g_16970f0 + 0xf78;
}

// @func 0x008d01b0
// Empty (caller sub_0a95470).
void sub_08d01b0(uint8_t* pParticleMgr, Unk_WindowContext* pWin)
{
}

// @func 0x008d01c0
// Empty (caller sub_0a8ecb0, three arguments).
void sub_08d01c0(uint8_t* pMgr, void* a, void* b)
{
}

// @func 0x008d01d0
// Destructor of g_16970f0, registered with __cxa_atexit by 0x8d06e0: only the cast job at
// +0xe30 has one.
void sub_08d01d0(void* pMgr)
{
    sub_0927c10((Unk_CastJob*)Mgr(pMgr)->m_castJob);
}

// The manager's storage [V 0x8d071b: lea of 0x16970f0]; every other TU declares it as
// 'extern U8 g_16970f0[]', so it stays a byte array here and the static initialiser below
// constructs it in place (render-1).
U8 g_16970f0[sizeof(Unk_ParticleMgr)] __attribute__((aligned(16)));

// Job-name records of the two update jobs [V 0x8d06e7 / 0x8d0701].
Unk_JobNameRecord g_16970a0;
Unk_JobNameRecord g_16970b8;

// @func 0x008d06e0 sym=_GLOBAL__sub_I_particle.cpp
// Static initialiser (init_array entry 0x15550f0), render-1: registers the two job names,
// constructs the manager in place (the inlined body is the same store sequence as sub_08c5050,
// which is called here instead) and registers its destructor sub_08d01d0 with __cxa_atexit.
// INFERRED: the original defines g_16970f0 as an object with a constructor.
static struct Unk_ParticleMgrInit
{
    Unk_ParticleMgrInit()
    {
        sub_0002570(&g_16970a0, "ParticleManagerUpdateGameJobEntryPoint", ParticleManagerUpdateGameJobEntryPoint);
        sub_0002570(&g_16970b8, "ParticleManagerUpdateRenderJobEntryPoint", ParticleManagerUpdateRenderJobEntryPoint);
        sub_08c5050((Unk_ParticleMgr*)g_16970f0);
        __cxa_atexit(sub_08d01d0, g_16970f0, g_1520448);
    }
} s_particleMgrInit;

// @func 0x008d01e0 sym=_ZN13Unk_HashTableIj15Unk_PartTrackerE6InsertEjRKS0_i
// m_trackers Insert (caller sub_08c8630; hashtable.h line 0x1b4).
template Unk_HashTable<U32, Unk_PartTracker>::Iter
Unk_HashTable<U32, Unk_PartTracker>::Insert(U32 key, const Unk_PartTracker& value, int mode);

// @func 0x008d0380 sym=_ZN13Unk_HashTableIj21Unk_PartTableD38ValueE6InsertEjRKS0_i
// m_tableD38 Insert (caller sub_08cb3e0).
template Unk_HashTable<U32, Unk_PartTableD38Value>::Iter
Unk_HashTable<U32, Unk_PartTableD38Value>::Insert(U32 key, const Unk_PartTableD38Value& value, int mode);

// @func 0x008d0530 sym=_ZN13Unk_HashTableIm17Unk_ProcessHandleE6InsertEmRKS0_i
// m_tableD80 Insert (caller sub_08cb3e0, twice).
template Unk_HashTable<uint64_t, Unk_ProcessHandle>::Iter
Unk_HashTable<uint64_t, Unk_ProcessHandle>::Insert(uint64_t key, const Unk_ProcessHandle& value, int mode);
