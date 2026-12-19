// level.cpp
//
// TU 773, 80 functions, 0x797790 .. 0x79ea75.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level.cpp
//
// Level [N: assert function 'Level', 'Level::GetDependentNode', 'Level::kMaxLevelNameLength']
// is one loaded level, actor or cutscene sequence.  It owns the packages it requested,
// sound banks, the background (render geometry), nav meshes, feature databases,
// regions, the spawner group, a cover action-pack pool and a list of "dependent"
// processes that die with it.  The level manager (level-mgr.cpp) drives it through
// its status (+0x30); InternalUpdate advances the loading state machine.
//
// Level members beyond those in unk/level.h are reached through the file-local
// overlay LevelRaw (offsets [V] from the accesses quoted at each member); the class
// in the shared header is not touched by this file.
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
inline void* operator new(size_t, void* p) { return p; }   // placement new (no <new> in this toolchain setup)
#include <x86intrin.h>
#include "unk/level.h"
#include "unk/memory.h"     // Unk_SpinLock, Unk_SpinLockAcquire / Release, sub_0c823f0
#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/ndlib-io.h"   // Unk_FileSystem, Unk_Prefetcher, PrefetchFile
#include "unk/nav.h"        // Unk_NavMeshArray, Unk_FindNavMeshParams, sub_08859a0
#include "unk/simd-vec.h"   // UnkV_RecipNR
#include "unk/spline.h"     // g_1643670, sub_0782430, sub_07823c0 (catmull-rom-manager.cpp)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level.cpp";

// ---------------------------------------------------------------------------
// File-local types
// ---------------------------------------------------------------------------
struct Unk_Package;          // package-mgr.cpp: +0x20 status (0xb loaded), +0x24 flags,
                             // +0x3c generation id, +0x40 name, +0xc0 material table id [V]
struct Unk_PackageRef        // {package, generation} (a package handle)  [V]
{
    Unk_Package* m_pPackage;
    U32          m_id;
    U32          pad_0c;
};
static inline Unk_Package* PkgGet(const Unk_PackageRef& r)
{
    if (r.m_pPackage == NULL)
        return NULL;
    return *(const U32*)((const U8*)r.m_pPackage + 0x3c) == r.m_id ? r.m_pPackage : NULL;
}
static inline void PkgSet(Unk_PackageRef& r, Unk_Package* p)
{
    r.m_pPackage = p;
    r.m_id = *(const U32*)((const U8*)p + 0x3c);
}

// Dependent-process node ('Link' asserts '!m_pNext', '!m_ppPrev' in gamelib/level/level.h) [N].
struct Unk_DependentNode
{
    Unk_ProcessHandleRec* m_hProcess;   // +0x00 [V]
    U32                   m_pid;        // +0x08 [V]
    U32                   pad_0c;
    Unk_DependentNode*    m_pNext;      // +0x10 [N]
    Unk_DependentNode**   m_ppPrev;     // +0x18 [N]
};

// Nav-mesh pointer list: Unk_NavMeshArray (unk/nav.h).

// Cover action-pack pool (0x100 bytes; 'AllocateCoverActionPack' message) [V].
struct Unk_CoverPool
{
    U32          m_capacity;    // +0x00
    U32          m_elemSize;    // +0x04 0x180
    U8*          m_pUsed;       // +0x08 one bit per element
    U8*          m_pData;       // +0x10
    U32          m_numUsed;     // +0x18
    U8           pad_1c[0x80 - 0x1c];
    U32          m_numFailures; // +0x80
    U8           pad_84[0x90 - 0x84];
    Unk_SpinLock m_lock;        // +0x90
    U8           pad_b0[0x100 - 0xb0];
};

// Region data (+0x1a0): +0 hash grid, then a NULL-terminated array of entries whose
// +0x08 is an id and +0x10 a region (gamelib/region/region.cpp) [V].
struct Unk_Region;
struct Unk_RegionEntry
{
    U8          pad_00[8];
    U32         m_id;          // +0x08
    U32         pad_0c;
    Unk_Region* m_pRegion;     // +0x10
    U64         field_18;      // +0x18 compared by 0x799d90
};
struct Unk_RegionGrid          // gamelib/region/region.h 'GetHashedEntity' [N]
{
    Unk_Vec4    m_min;         // +0x00
    Unk_Vec4    m_cellSize;    // +0x10
    I32         m_size[3];     // +0x20 [N 'm_size[0] * m_size[1] * m_size[2]']
    U32         pad_2c;
    // Bucket pointers stored inline from +0x30, one per cell plus the out-of-grid bucket at
    // index m_size[0]*m_size[1]*m_size[2] [V 0x799ffb: mov r9, [grid + index*8 + 0x30]].
    struct Bucket { struct { U32 m_id; U32 pad; void* m_pValue; }* m_pEntries; I32 m_count; }* m_pBuckets[1];  // +0x30
};
struct Unk_LevelRegions
{
    Unk_RegionGrid*  m_pGrid;        // +0x00
    Unk_RegionEntry* m_entries[1];   // +0x08 NULL-terminated
};

struct Unk_Background;         // ndlib/render/background.h: +0x90 locator, +0xd8 light table,
                               // +0xe0, +0xf0 bg geometry, +0x11c / +0x120 flags [V]
struct Unk_CutsceneSequence    // cutscene-util.cpp  [V]
{
    U8   pad_00[0x10];
    I32  m_count;              // +0x10 [N 'm_cutscenes.m_count']
    U32  pad_14;
    struct { const char* m_name; U8 pad[0x10]; }* m_cutscenes;   // +0x18 stride 0x18
    I32  field_20;             // +0x20 prefetch requested when non-zero
};

// Overlay of Level (0x480 bytes).  Members marked [N] carry names from asserts.
struct LevelRaw
{
    U16               m_type;               // +0x000 [V] 2 = actor ("actor" in the error text); bit 3 of
                                            //        the low byte = regions logged in (0x799ce0)
    // +0x002 [V].  Single flags are set and cleared as bits [V 0x798fee: two separate stores].
    union {
        U8            m_flags;
        struct {
            U8        m_constructed     : 1;   // 0x01
            U8        m_spawningAllowed : 1;   // 0x02
            U8        m_wantLoad04      : 1;   // 0x04
            U8        m_wantLoad08      : 1;   // 0x08
            U8        m_physicsAdded    : 1;   // 0x10
            U8        m_wantLoad20      : 1;   // 0x20
            U8        m_unloadRequested : 1;   // 0x40
            U8        m_cutsceneLevel   : 1;   // 0x80 [N assert text]
        };
    };
    U8                field_03;
    I32               m_cornerDb;           // +0x004 [V] corner registration cursor (feature db index)
    U32               m_cornerIndex;        // +0x008 [V] corner index within that db
    U32               pad_0c;
    void*             m_pCornerMem;         // +0x010 [V] spare action-pack memory (0x180 bytes)
    U64               field_18;
    Unk_Vec4          m_origin;             // +0x020 [V] (level.h m_origin)
    I32               m_state;              // +0x030 [V] status 0..0xd
    char              m_name[0x40];         // +0x034
    StringId32        m_nameId;             // +0x074 [N 'm_nameId']
    I32               m_numPackages;        // +0x078 [N 'm_numPackages > 0']
    U32               pad_7c;
    Unk_PackageRef    m_packages[5];        // +0x080
    U8                m_packageFlags[8];    // +0x0d0 [V] one byte per requested package
    I32               m_numSoundBanks;      // +0x0d8 [V]
    I32               m_bgDataCount;        // +0x0dc [V] entries of the background-data block
    void**            m_hBackgroundData;    // +0x0e0 [N 'm_pBackgroundData'] handle; *h = sound bank slots
    LevelDef*         m_pDef;               // +0x0e8 [V]
    Unk_SpinLock      m_dependentLock;      // +0x0f0 [V]
    Unk_DependentNode* m_pDependents;       // +0x110 [V]
    U32               field_118;            // +0x118 [V] constructor argument 3
    U32               m_uniqueId;           // +0x11c [V]
    U32               m_loadFrame;          // +0x120 [V] frame of Load
    U32               m_unloadFrame;        // +0x124 [V] frame of the unload request
    U32               field_128;
    I32               m_loadedFrame;        // +0x12c [V] frame the level became loaded
    U64               m_bits130[4];         // +0x130 [V] in-flight masks (0x79a550)
    U64               m_bits150[4];         // +0x150 [V]
    I32               m_loginStep;          // +0x170 [V] LoginStep state
    U32               pad_174;
    void*             m_pMaterialTable;     // +0x178 [V] material-table.cpp (LoginMaterialTable) [I]
    struct { U32 m_count; U8 pad[0x14]; void** m_pItems; }* field_180;   // +0x180 [V] textures (+0x38)
    void*             field_188;            // +0x188 [V] sub_0afad40 / sub_0afad80 object
    void*             field_190;            // +0x190 [V] camera-manager registration
    Unk_EntitySpawnerGroup* m_pSpawners;    // +0x198
    Unk_LevelRegions* m_pRegions;           // +0x1a0 [V]
    U64               field_1a8;            // +0x1a8 [V] sub_07ff2b0 result
    Unk_Background*   m_pBackground;        // +0x1b0 [N 'm_pBackground']
    U64               field_1b8;
    U64               m_pendingSpawners[32];   // +0x1c0 [V] 2048-bit mask for the spawner group Update
    Unk_NavMeshArray* m_pNavMeshArray;      // +0x2c0 [N]
    I32               m_numFeatureDbs;      // +0x2c8 [V] ('Out of featuredb slots')
    U32               pad_2cc;
    void*             m_featureDbs[8];      // +0x2d0 [V]
    I32               m_maxCovers;          // +0x310 [V] 0 = 0x400
    U32               pad_314;
    Unk_CoverPool*    m_pCoverPool;         // +0x318 [V]
    U64               field_320;
    I32               field_328;            // +0x328 [V] -1
    I32               field_32c;            // +0x32c [V] -1
    U32               field_330;
    U32               pad_334;
    U64               field_338;            // +0x338 [V] tested by 0x79a550
    void            (*m_pOnLoaded)(Level*); // +0x340 [V] WantLoadInfo::field_10, called when loaded
    Unk_CutsceneSequence* m_pCutsceneSequence;   // +0x348 [N]
    Unk_PackageRef    m_cutscenePackages[8];     // +0x350 [V] 'kMaxCutscenePackages' [N]
    U32               m_numCutscenePackages;     // +0x3d0
    I32               m_prefetchId;              // +0x3d4 [V] -1 none
    StringId32        m_prefetchNameId;          // +0x3d8
    char              m_prefetchPath[0x80];      // +0x3dc
    U32               pad_45c;
    U32               field_460;
    U32               field_464;            // +0x464 [V] flags: 0x1 / 0x200 wide, 0x4, 0x200 at byte +0x465
    U32               field_468;            // +0x468 [V]
    U8                pad_46c[0x480 - 0x46c];
};
static inline LevelRaw* R(Level* p) { return (LevelRaw*)p; }
static inline const LevelRaw* R(const Level* p) { return (const LevelRaw*)p; }

// ---------------------------------------------------------------------------
// Callees (provisional declarations; owners in other TUs)
// ---------------------------------------------------------------------------
struct Unk_ScopedProcessWriteLock      // process-critical-section.cpp (TU 1215)
{
    bool m_locked;
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);   // 0xa76a80
    ~Unk_ScopedProcessWriteLock();                                              // 0xa76c10
};
// level-mgr.cpp (TU 776)
void**  AllocBackgroundData(Unk_LevelMgr* pMgr, I32 count);
void    FreeBackgroundData(Unk_LevelMgr* pMgr, void** h);
void    sub_079f650(Unk_LevelMgr* pMgr, Level* pLevel);
Level*  sub_079f6c0(const Unk_LevelMgr* pMgr, StringId32 id);
void    sub_07a33f0(Unk_LevelMgr* pMgr, Level* pLevel);
void    sub_07a3590(Unk_LevelMgr* pMgr, Level* pLevel);
// package-mgr.cpp / package.cpp
struct Unk_PackageMgr;
// RequestPackage, ReloadPackage, sub_0a577b0, sub_0a58310, sub_0a57fd0: unk/ndlib-io.h D.8.
// The Level is the package owner (Unk_PackageOwner is opaque; INFERRED relationship).
static inline const Unk_PackageOwner* AsOwner(Level* pLevel) { return (const Unk_PackageOwner*)pLevel; }
void         sub_0a5c5d0(Unk_Package* pPkg);
void*        sub_0a5c560(void* pPkg, U32 type);
void*        sub_0a5c9e0(void* pTable, U32 type, StringId32 id);
// audio arm.cpp
extern U8    g_1622210[];
struct Unk_1622210;
bool sub_07077d0(Unk_1622210*);
void*        sub_0723d50(void* pArm, const char* bank);
void         sub_0723d70(void* pArm, void* bank) __asm__("_Z11sub_0723d70P11Unk_1622210m");
struct Info729 { void* memory; void* handle; U32 size,loaded,references,status; char name[128]; };   // +0x1c status [V]
void sub_0723da0(Unk_1622210*, Info729*, U64);
I32 sub_0724880(Unk_1622210*, void**, U32*);
void         sub_0707190(void* pArm, char* out, U32 size, const char* name, U32 a, U32 b, U32 c) __asm__("_Z11sub_0707190P11Unk_1622210PciPKcjS3_Pi");
// script / particles / LUTs
void*        sub_0bbb760(StringId32 moduleId);
void         sub_0bbddb0(bool flag);
extern U8    g_1697138[];
void         sub_08c2fd0(void* pPool, StringId32 module);
extern void* g_1961b70;
void         RequestLoadLut(void* pMgr, const char* name);
void         RequestUnloadLut(void* pMgr, const char* name);
extern U8    g_16970f0[];
void         sub_08cfd80(void* p, Level* pLevel, U32 a);
// physics, cutscenes, camera
bool         sub_0935300(Level* pLevel, bool add);
void*        sub_0755370(StringId32 id);
void*        sub_0748060(U32 a);
void*        GetPtr(U32 a);
void         sub_07493d0(void* pMgr, void* p, Level* pLevel);
void         sub_0749650(void* pMgr, void* p);
// nav meshes / feature dbs
void         sub_088f050(Unk_NavMesh* pMesh, Level* pLevel);
void         sub_088fbd0(Unk_NavMesh* pMesh, Level* pLevel);
void         sub_08841e0(Unk_NavMesh* pMesh);
struct Unk_Corner;
Unk_Corner*  GetCorner(void* pFeatureDb, I32 index);
struct Unk_ActionPack;
Unk_ActionPack* sub_08a7b30(Level* pLevel, const Unk_Corner* pCorner, void* pMem);
void         sub_0877690(void* pRegParams);
Process*     sub_0a76fa0(const Unk_Vec4* pPos, void* pLevel, const char* pMessage, float timeout);
// regions, splines, water, misc
void         sub_07ff230(void* pRegions, Level* pLevel);
U64          sub_07ff2b0(Level* pLevel);
void         sub_07ff270(void* pRegions, Level* pLevel);
void         sub_0805550(Unk_Region* pRegion, U32 kind) __asm__("_Z11sub_0805550P17Unk_RegionControlj");
bool         sub_08052d0(Unk_Region* pRegion) __asm__("_Z11sub_08052d0P17Unk_RegionControl");
void*        sub_0805390(Unk_Region* pRegion, Unk_RegionEntry* pEntry) __asm__("_Z11sub_0805390P17Unk_RegionControlP10Unk_Region");
// g_167b580, LogoutLevel (action-pack-mgr.cpp): unk/nav.h.
extern U8    g_1a999a0[];
void         sub_0c17750(void* pMgr, Level* pLevel);   // water-mgr.cpp: frees the water units of a level
void         sub_0c17a80(void* pMgr, void* p);
extern U8    g_161f5d8[];
void         sub_06e80e0(void* p, Level* pLevel);
void         sub_06e73d0(void* pDb, void* p);
void         sub_08f7580(Level* pLevel, void* p);
void         sub_08f8030(void* p, void* pPkgName);
void         sub_09cb9a0(void* p, void* pPkgName) __asm__("_Z11sub_09cb9a0P11Unk_MeshResPKc");
void         sub_09cbd50(void* p, void* pPkgName) __asm__("_Z11sub_09cbd50P16Unk_CollisionResPKc");
void         sub_09f46a0(void* p, void* pPkgName);
I32          sub_09d1a50(StringId32 id);
I32          sub_09cbea0(StringId32 id);
void         sub_09cbf10(StringId32 id);
I32          sub_09f4390(StringId32 id);

extern U8    g_1820740[];
void         sub_0b06470(void* pMgr, void* pTexture, I32 frame);
// render (background.cpp, material-table.cpp, bg-geometry.cpp)
extern U8    g_179fe00[];
struct Unk_BackgroundMgr;
void         AddBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg);
void         RemoveBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg);
void         sub_0a9abc0(void* pMem);
void         sub_0a9acb0(void* pBg);
void         sub_0a9ace0(Unk_Background* pBg, StringId32 id, const char* name, void* pMatTable, Level* pLevel,
                         U32* pFlags);
bool         sub_0a9b960(Unk_Background* pBg);
void         LoginInstances(Unk_Background* pBg);
void         sub_0a9ba10(Unk_Background* pBg);
void         sub_0a9ba30(Unk_Background* pBg);
void         sub_0a9af00(Unk_Background* pBg);
void         sub_0a9afc0(Unk_Background* pBg);
bool         HasCreatedGeometry(Unk_Background* pBg);
void         sub_0aa47f0(Unk_Background* pBg);
void         sub_0aa4810(Unk_Background* pBg);
void         sub_0ac6f60(void* p, void* q);
bool         sub_0b03820(void* pGeo);
void         sub_0b03f00(void* pGeo);
bool         sub_0afad40(void* p);
void         sub_0afad80(void* p);
bool         sub_0afdd50(void* pMatTable, const char* name);
void         sub_0afdd60(void* pMatTable);
void         sub_0aff100(void* pMatTable);
bool         sub_0afefb0(void* pMatTable);
void         sub_0afefc0(void* pMatTable);
void         LoginMaterialTable(void* pMatTable, U32 id);
extern U8    g_169800a;
void         sub_0986f20(void* pScope, void* pPkg, const char* file, int line, const char* func);  // allocator-levelmem.cpp
void         sub_0986fb0(void* pScope);
void         sub_0a7f5c0(Unk_ProcessHandleRec* pRec, U32 id);   // process.cpp
// memory
void*        sub_0c81090(size_t size, U32 align);
void*        sub_0c81130(size_t size, U32 align);
// globals of this TU and its debug switches
extern U8    g_1520668;
extern U8    g_1644388;
extern U8    g_1644389;
extern U8    g_164438a;

// g_1524a70 members used here (offsets [V]; types not reconstructed).
static inline U32 FrameNumber() { return *(const U32*)((const U8*)g_1524a70.field_18 + 0x178); }
static inline Unk_PackageMgr* PackageMgr() { return *(Unk_PackageMgr* const*)((const U8*)&g_1524a70 + 0x38); }
static inline Unk_Prefetcher* Prefetcher() { return *(Unk_Prefetcher* const*)((const U8*)&g_1524a70 + 0x30); }
// Game interface slots beyond those declared in unk/level.h (+0xd8 loaded, +0xe0 unloaded,
// +0xe8 logged in) [V slots; roles I].
static inline void GameIfaceLevelCall(U32 slot, Level* p)
{
    Unk_GameIface* g = Unk_GetGameIface();
    typedef void (*Fn)(Unk_GameIface*, Level*);
    ((Fn)(*(void***)g)[slot / 8])(g, p);
}

// ndjob::IsGameFrameJob() / IsRenderFrameJob() (job query bits 0x40 / 0x80 of +0x38) [N].
static inline bool IsGameFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && (info.m_flags & 0x40);
}
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}
// Background::GetMutableFlags (ndlib/render/background.h) [N]
static inline U16* BgMutableFlags(Unk_Background* pBg)
{
    RECON_ASSERT(!IsRenderFrameJob(), "!ndjob::IsRenderFrameJob()", ".\\ndlib/render/background.h",
                 "GetMutableFlags", 0xb5);
    return (U16*)((U8*)pBg + 0x11c);
}
// Background::SetPos [N]
static inline void BgSetPos(Unk_Background* pBg, const Unk_Vec4& pos)
{
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", ".\\ndlib/render/background.h", "SetPos", 0x78);
    *(Unk_Vec4*)((U8*)pBg + 0x90) = pos;
}

static const char kNavArrayMsg[] = "Level %s has bad data for navMeshArray: ptr=%010llX, size=%d, allocSize=%d\n";
static inline void CheckNavMeshArray(const LevelRaw* r, const char* func, int line)
{
    RECON_ASSERTF(r->m_pNavMeshArray->m_size < 0x96,
                  "U32F(m_pNavMeshArray->Size()) < U32F(kMaxNavMeshesPerLevel)", s_file, func, line,
                  kNavArrayMsg, r->m_name, (unsigned long long)(uintptr_t)r->m_pNavMeshArray->m_pData,
                  r->m_pNavMeshArray->m_size, r->m_pNavMeshArray->m_allocSize);
}

// Shared spin-lock idiom of the dependent-node pool and of the per-level list.
static Unk_SpinLock g_16442f0;               // 0x16442f0 node pool lock
static Unk_DependentNode* g_1644360;         // 0x1644360 free node list ('s_dependentProcessNodeHead' [N])
static volatile I32 g_1644370;               // 0x1644370 unique id counter (guard 0x1644380)

static inline U32 NextUniqueId()
{
    static bool s_init = (g_1644370 = 1, true);   // guarded (0x1644380)
    (void)s_init;
    return (U32)__sync_fetch_and_add(&g_1644370, 1);
}

// Process of a dependent node with the access hooks (Unk_ProcessFromHandle).
static inline Process* NodeProcess(const Unk_DependentNode* n)
{
    return Unk_ProcessFromHandle((const Unk_ProcessHandle&)*n);
}
static inline void LinkNode(Unk_DependentNode* n, Unk_DependentNode** ppHead)
{
    if (*ppHead != NULL)
        (*ppHead)->m_ppPrev = &n->m_pNext;
    n->m_pNext = *ppHead;
    n->m_ppPrev = ppHead;
    *ppHead = n;
}
static inline void UnlinkNode(Unk_DependentNode* n)
{
    if (n->m_ppPrev != NULL)
        *n->m_ppPrev = n->m_pNext;
    if (n->m_pNext != NULL)
        n->m_pNext->m_ppPrev = n->m_ppPrev;
    n->m_pNext = NULL;
    n->m_ppPrev = NULL;
}

void sub_079dcc0(Unk_DependentNode* pNode);
Unk_DependentNode* sub_079e0b0();
void sub_079a260(Level* pLevel);
bool sub_07996d0(float timeLimit, Level* pLevel);
I32  sub_079d5d0(Level* pLevel, bool birth, bool kill, I32 max, U32 kind);
bool sub_079d7c0(const U64* pBits);
void sub_079d900(Level* pLevel, U32 kind);
void sub_0798d10(Level* pLevel);
bool sub_0798e40(float timeLimit, Level* pLevel);
bool sub_079cec0(Level* pLevel);
void sub_079cdd0(Level* pLevel);
void sub_079df80(Level* pLevel, Process* pProcess);
void sub_079db60(Level* pLevel);
void sub_079a650(char* buf, const char* fmt, ...);
I32  sub_07985f0(float timeLimit, Level* pLevel, bool birth, bool kill, I32 max);
void KillDependentProcesses(Level* pLevel, U32 kind);
void LogoutNavMesh(Level* pLevel, Unk_NavMesh* pMesh);
void InternalUpdate(float timeLimit, Level* pLevel);

// ===========================================================================

// @func 0x00797790
// Level constructor [N: assert function 'Level'] ('nameLen < kMaxLevelNameLength').
// Written as a free function: unk/level.h declares no constructor (header fix needed).
void sub_0797790(Level* pLevel, const char* pName, U32 arg)
{
    LevelRaw* r = R(pLevel);
    *(U64*)r = 0;
    r->m_cornerIndex = 0;
    r->m_pCornerMem = NULL;
    r->m_origin = Unk_Vec4(_mm_setzero_ps());
    r->m_state = 0;
    r->m_numPackages = 0;
    for (int i = 0; i < 5; ++i) {
        r->m_packages[i].m_pPackage = NULL;
        r->m_packages[i].m_id = 0;
    }
    r->m_numSoundBanks = 0;
    r->m_bgDataCount = 0;
    r->m_hBackgroundData = NULL;
    r->m_pDef = NULL;
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    r->m_dependentLock.field_10 = 0;
    r->m_pDependents = NULL;
    r->field_118 = arg;
    r->m_maxCovers = 0;
    // LoginStep and its padding (+0x170..+0x177) are untouched here.
    memset(&r->m_loadFrame, 0, 0x170 - 0x120);
    memset(&r->m_pMaterialTable, 0, 0x1bc - 0x178);
    memset(r->m_pendingSpawners, 0, 0x2cc - 0x1c0);      // +0x1c0 .. +0x2cc
    r->m_pCoverPool = NULL;
    r->field_320 = 0;
    r->field_328 = -1;
    r->field_32c = -1;
    r->field_330 = 0;
    r->field_338 = 0;
    // The constructor skips m_pOnLoaded at +0x340.
    r->m_pCutsceneSequence = NULL;
    for (int i = 0; i < 8; ++i) {
        r->m_cutscenePackages[i].m_pPackage = NULL;
        r->m_cutscenePackages[i].m_id = 0;
    }
    r->m_numCutscenePackages = 0;
    r->field_460 = 0;
    r->field_464 = 0;

    RECON_ASSERT(strlen(pName) < 0x40, "nameLen < kMaxLevelNameLength", s_file, "Level", 0x8b);
    strncpy(r->m_name, pName, 0x3f);
    r->m_name[0x3f] = '\0';
    r->m_nameId = StringToStringId(r->m_name, true);
    r->m_uniqueId = NextUniqueId();
    r->m_flags |= 1;
}

// @func 0x00797ab0
// Invalidates the level (clears constructed flag, unique id and status).
void sub_0797ab0(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    r->m_flags &= ~1;
    r->m_uniqueId = 0;
    r->m_state = 0;
}

// @func 0x00797ad0
// Load [N: assert function 'Load']: copies the want-load flags, allocates the
// background-data block, requests the packages, sound banks, script modules,
// particle modules (missing ones are skipped) and LUT tables, status 1.
void sub_0797ad0(Level* pLevel, LevelDef* pDef, const WantLoadInfo* pInfo)
{
    LevelRaw* r = R(pLevel);
    U8 f = r->m_flags & ~0x40;
    r->m_flags = f;
    r->m_type = *(const U16*)&pInfo->m_kind | 1;
    r->m_pDef = pDef;
    r->m_pOnLoaded = (void (*)(Level*))pInfo->field_10;
    f = (f & 0x93) | ((pInfo->m_flags & 2) << 2) | ((pInfo->m_flags & 1) << 2) | ((pInfo->m_flags & 4) << 3);
    r->m_flags = f;
    memset(r->m_pendingSpawners, 0xff, sizeof(r->m_pendingSpawners));
    r->m_hBackgroundData = AllocBackgroundData(Unk_GetLevelMgr(), 0x100);
    RECON_ASSERT(r->m_hBackgroundData != NULL, "m_pBackgroundData", s_file, "Load", 0xab);

    for (I64 i = 0; i < r->m_pDef->m_numPackages; ++i) {
        Unk_Package* pPkg = RequestPackage(PackageMgr(), r->m_pDef->m_packages[i], AsOwner(pLevel));
        if (pPkg != NULL) {
            r->m_packageFlags[r->m_numPackages] = 0;
            PkgSet(r->m_packages[r->m_numPackages++], pPkg);
        }
    }
    if (r->m_pDef->m_soundBanks != NULL && sub_07077d0((Unk_1622210*)g_1622210)) {
        for (I64 i = 0; i < r->m_pDef->m_numSoundBanks; ++i) {
            if (r->m_numSoundBanks < 0x100) {
                void* bank = sub_0723d50(g_1622210, r->m_pDef->m_soundBanks[i]);
                if (bank != NULL) {
                    ((void**)*r->m_hBackgroundData)[r->m_numSoundBanks++] = bank;
                    r->m_bgDataCount = r->m_numSoundBanks;
                }
            }
        }
    }
    sub_07a4c60(r->m_pDef);
    for (I64 i = 0; i < r->m_pDef->m_numParticleModules; ++i) {
        StringId32 id = r->m_pDef->m_particleModules[i];
        if (id == 0 || sub_0bbb760(id) != NULL) {
            sub_08c2fd0(g_1697138, id);
        } else {
            sub_0c84610(6);
            sub_0c84a70("Particle module '%s' requested by level '%s' does not exist -- SKIPPING IT so we "
                        "don't hang.\n", "", r->m_name);
            r->m_pDef->m_particleModules[i] = 0;
        }
    }
    for (I64 i = 0; i < r->m_pDef->m_numLutTables; ++i)
        RequestLoadLut(g_1961b70, r->m_pDef->m_lutTables[i]);
    r->m_loadFrame = FrameNumber();
    if (r->m_state != 1)
        r->m_state = 1;
}

// @func 0x00797dd0
// GoStatus [N: assert function 'GoStatus']: status change with its side effects:
// entering 7/8 from elsewhere finishes loading (0x79a260); 0 unregisters; 7 clears
// background flag 0x2 and removes the physics; 8 sets flag 0x2 when the spawners are
// ready and adds the physics; 0xd prints the load error.
void sub_0797dd0(Level* pLevel, I32 state)
{
    LevelRaw* r = R(pLevel);
    I32 old = r->m_state;
    if (old == state)
        return;
    r->m_state = state;
    if ((U32)(state - 7) < 2 && (U32)(old - 7) >= 2)
        sub_079a260(pLevel);
    if (state < 8) {
        if (state == 0) {
            sub_079f650(Unk_GetLevelMgr(), pLevel);
            r->m_flags &= ~0x40;
        } else if (state == 7) {
            if (r->m_pBackground != NULL) {
                RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "GoStatus", 0x448);
                *(U8*)BgMutableFlags(r->m_pBackground) &= ~2;
            }
            if (r->m_flags & 0x10) {
                sub_0935300(pLevel, false);
                r->m_flags &= ~0x10;
            }
        }
    } else if (state == 8) {
        if (r->m_pBackground != NULL) {
            RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "GoStatus", 0x434);
            bool visible = true;
            if (*((const U8*)Unk_GetLevelMgr() + 0x85269)) {
                if (r->m_state == 8)
                    visible = r->m_pSpawners ? sub_095cfa0(r->m_pSpawners) : true;
                else
                    visible = false;
            }
            U16* pFlags = BgMutableFlags(r->m_pBackground);
            *pFlags = (*pFlags & 0xfffd) + (U16)visible * 2;
        }
        if ((r->m_flags & 0x10) == 0 && sub_0935300(pLevel, true))
            r->m_flags |= 0x10;
    } else if (state == 0xd && g_1520668) {
        const char* what = (r->m_flags & 0x80) ? "cutscene sequence" : (r->m_type == 2 ? "actor" : "level");
        char buf[0x100];
        sub_079a650(buf, "!!! Error loading %s '%s' !!!\n", what, r->m_name);
        sub_0c84610(6);
        sub_0c84a70(buf);
        sub_0c84610(3);
        sub_0c84640(buf);
    }
}

// @func 0x007980d0
// LoadActor [N: assert function 'LoadActor']: type 2; a cutscene sequence registered
// under the name id requests its cutscene packages (at most 8) and prefetches its
// audio file; otherwise the package of the same name is requested.  Status 1.
void sub_07980d0(Level* pLevel, bool flag)
{
    LevelRaw* r = R(pLevel);
    r->m_type = 2;
    r->m_flags = (r->m_flags & 0xb7) | ((U8)flag << 3);
    r->m_hBackgroundData = AllocBackgroundData(Unk_GetLevelMgr(), 0x100);
    RECON_ASSERT(r->m_hBackgroundData != NULL, "m_pBackgroundData", s_file, "LoadActor", 0x103);

    Unk_CutsceneSequence* pSeq = (Unk_CutsceneSequence*)sub_0755370(r->m_nameId);
    if (pSeq == NULL) {
        Unk_Package* pPkg = RequestPackage(PackageMgr(), r->m_name, AsOwner(pLevel));
        if (pPkg != NULL)
            PkgSet(r->m_packages[r->m_numPackages++], pPkg);
    } else {
        r->m_flags |= 0x80;
        r->m_pCutsceneSequence = pSeq;
        RECON_ASSERTF(pSeq->m_count < 8, "m_pCutsceneSequence->m_cutscenes.m_count < kMaxCutscenePackages", s_file,
                      "LoadActor", 0x10f,
                      "Cutscene Sequence %s has more cutscenes than we have room for! Tell Dylan!", r->m_name);
        r->m_numCutscenePackages = r->m_pCutsceneSequence->m_count;
        for (U32 i = 0; i < r->m_numCutscenePackages; ++i) {
            Unk_Package* pPkg = RequestPackage(PackageMgr(), r->m_pCutsceneSequence->m_cutscenes[i].m_name, AsOwner(pLevel));
            PkgSet(r->m_cutscenePackages[i], pPkg);   // not NULL-checked, as compiled
        }
        r->m_prefetchId = -1;
        r->m_prefetchNameId = 0;
        if (sub_07077d0((Unk_1622210*)g_1622210) && r->m_pCutsceneSequence->field_20 != 0) {
            char id[0x80];
            char path[0x400];
            snprintf(id, 0x80, "%X");   // argument dropped in the image [V]
            sub_0707190(g_1622210, path, 0x400, id, 4, 0, 0);
            I32 h = PrefetchFile(Prefetcher(), path, 5, 0, false);
            if (h > 0) {
                r->m_prefetchId = h;
                r->m_prefetchNameId = StringToStringId(path, true);
                strlcpy(r->m_prefetchPath, path, 0x80);
            }
        }
    }
    r->m_loadFrame = FrameNumber();
    if (r->m_state != 1)
        r->m_state = 1;
}

// @func 0x00798390
// Reloads a loaded level in place: unspawns and kills everything, logs out the
// in-game data, re-reads the level .txt (allocator context 8), gets a new unique id,
// reloads the first (or second, when the second is valid) package under the level
// allocator and waits for login and the script modules; a missing actor pack drops
// the status back to 6.
void sub_0798390(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    sub_07985f0(100.0f, pLevel, false, true, 0);
    KillDependentProcesses(pLevel, 7);
    sub_0798d10(pLevel);
    sub_07a4cf0(r->m_pDef);
    LevelDef* pDef = r->m_pDef;
    new (pDef) LevelDef(pDef->m_pName);
    Unk_AllocContext ctx = { 8 };
    LoadTxtFile(pDef, (Unk_Allocator*)sub_0c7d170(&ctx));
    r->m_pDef = pDef;
    r->m_uniqueId = NextUniqueId();
    sub_07a4c60(r->m_pDef);

    U32 k = PkgGet(r->m_packages[1]) != NULL ? 1 : 0;
    if (PkgGet(r->m_packages[k]) == NULL)
        return;
    if (r->m_type != 2) {
        r->m_cornerDb = 0;
        r->m_cornerIndex = 0;
        r->m_pCornerMem = NULL;
    }
    ReloadPackage(PackageMgr(), PkgGet(r->m_packages[k]));   // rsi still holds the package [V 0x798490]
    Unk_Package* pPkg = sub_0a577b0(PackageMgr(), r->m_pDef->m_packages[k]);
    PkgSet(r->m_packages[k], pPkg);
    U8 levelMem[0x70];
    sub_0986f20(levelMem, pPkg, "", 0, "");
    while (!sub_0798e40(1.0f, pLevel))
        sub_0bbddb0(1);
    sub_0986fb0(levelMem);
    while (!sub_07a4d30(r->m_pDef))
        sub_0bbddb0(1);
    for (I64 i = 0; i < r->m_pDef->m_numActors; ++i) {
        if (sub_0a58310(PackageMgr(), r->m_pDef->m_actorNames[i]) != 0xb && r->m_state > 6)
            r->m_state = 6;
    }
}

// @func 0x007985f0
// Spawner update within a time budget: nothing within 0x33 frames of becoming
// loaded; regions first (0x79d5d0), then the spawner group Update over the pending
// mask after clearing the bits at and above the spawner count.  With `kill`, every
// spawned process is reset (0x79d900, kind 7) at the end.  Returns the work done.
I32 sub_07985f0(float timeLimit, Level* pLevel, bool birth, bool kill, I32 max)
{
    LevelRaw* r = R(pLevel);
    bool doBirth = birth ? r->m_state == 8 : false;
    bool doKill = kill ? true : r->m_state != 8;
    I32 done = 0;
    if ((I32)(FrameNumber() - r->m_loadedFrame) >= 0x33) {
        done = sub_079d5d0(pLevel, doBirth, doKill, max, 0);
        if (done < max && r->m_pSpawners != NULL && !sub_079d7c0(r->m_pendingSpawners)) {
            // clear the bits of non-existing spawners (vectorised in the image)
            I64 n = r->m_pSpawners->m_count;
            U32 first = (U32)(n >> 6) < 0x1f ? (U32)(n >> 6) : 0x1f;
            for (U32 w = first; w < 0x20; ++w) {
                I64 lo = n - (I64)w * 64;
                I64 hi = 0x7ff - (I64)w * 64;
                U32 from = lo <= 0 ? 0 : (lo > 0x3e ? 0x3f : (U32)lo);
                U32 to = hi <= 0 ? 0 : (hi > 0x3e ? 0x3f : (U32)hi);
                U64 mask = (~0ull >> (0x3f - to)) & (~0ull << from);
                r->m_pendingSpawners[w] &= ~mask;
            }
            bool spawn = doBirth ? (r->m_flags & 2) != 0 : false;
            done += sub_095c1b0(timeLimit, r->m_pSpawners, spawn, doKill, r->m_pendingSpawners, max - done);
        }
    }
    if (doKill)
        sub_079d900(pLevel, 7);
    return done;
}

// @func 0x00798960
// KillDependentProcesses [N]: under the process write lock and the list lock,
// unlinks every dependent node (returning it to the pool) and collects the live
// processes whose slot +0xe8 accepts `kind`; then kills those trees.
void KillDependentProcesses(Level* pLevel, U32 kind)
{
    LevelRaw* r = R(pLevel);
    I32 n = 0;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
        for (Unk_DependentNode* p = r->m_pDependents; p != NULL; p = p->m_pNext)
            ++n;
        Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    }
    if (n == 0)
        return;

    ScopedTempAllocator temp("", 0, "");
    I32 capacity = n * 2;
    struct Victim { Unk_ProcessHandleRec* m_hProcess; U32 m_pid; U32 pad; };
    Victim* victims = new Victim[capacity];
    for (I32 i = 0; i < capacity; ++i) {
        victims[i].m_hProcess = NULL;
        victims[i].m_pid = 0;
    }
    I32 numVictims = 0;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
        for (Unk_DependentNode* p = r->m_pDependents; p != NULL;) {
            Unk_DependentNode* pNext = p->m_pNext;
            Process* pProc = NodeProcess(p);
            if (pProc != NULL && pProc->vf_e8(kind) && numVictims < capacity) {
                victims[numVictims].m_pid = p->m_pid;
                victims[numVictims].m_hProcess = p->m_hProcess;
                ++numVictims;
            }
            UnlinkNode(p);
            sub_079dcc0(p);
            p = pNext;
        }
        Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    }
    RECON_ASSERT(numVictims <= capacity, "numVictims <= victimCapacity", s_file, "KillDependentProcesses", 0xcdb);
    for (I32 i = 0; i < numVictims; ++i) {
        Process* pProc = Unk_ProcessFromHandle(victims[i].m_hProcess, victims[i].m_pid);
        if (pProc != NULL && pProc->vf_e8(kind))
            sub_0a7f5b0(pProc);
    }
}

// @func 0x00798d10
// LogoutInGameData [N: assert function 'LogoutInGameData']: kills the region
// processes, logs out every nav mesh (last first), the level from g_167b580 and the
// spawner hook; the cover pool pointer is dropped.
void sub_0798d10(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (r->m_pRegions != NULL) {
        for (I64 i = 0; r->m_pRegions->m_entries[i] != NULL; ++i) {
            Unk_Region* pRegion = r->m_pRegions->m_entries[i]->m_pRegion;
            if (pRegion != NULL)
                sub_0a7f5c0(*(Unk_ProcessHandleRec**)((U8*)pRegion + 0x10), *(U32*)((U8*)pRegion + 0x18));
        }
    }
    if (r->m_pNavMeshArray != NULL) {
        for (I32 i = (I32)(r->m_pNavMeshArray->m_size - 1); i >= 0; --i) {
            Unk_NavMesh* pMesh = r->m_pNavMeshArray->m_pData[(U32)i];
            RECON_ASSERTF(pMesh != NULL, "pMesh", s_file, "LogoutInGameData", 0xaa6,
                          "Huh. I guess it's possible to have NULL nav meshes in the array...");
            sub_08841e0(pMesh);
        }
    }
    LogoutLevel(&g_167b580, pLevel);
    sub_0797750((EntitySpawner*)pLevel);   // spawner hook +0x28 with the level as argument [V]
    r->m_pCoverPool = NULL;
}

static inline Unk_CoverPool* NewCoverPool(I32 capacity)
{
    Unk_CoverPool* pPool = (Unk_CoverPool*)operator new(0x100);
    pPool->m_capacity = 0;
    pPool->m_elemSize = 0;
    pPool->m_pUsed = NULL;
    pPool->m_pData = NULL;
    pPool->m_numUsed = 0;
    Unk_SpinLockRelease(&pPool->m_lock.m_word);
    pPool->m_lock.field_10 = 0;
    U32 bitBytes = ((capacity + 7u) >> 3) + 0xf & 0x3ffffff0;
    U8* pMem = (U8*)sub_0c81130(capacity * 0x180 + bitBytes, 0x10);
    if (pMem != NULL) {
        pPool->m_pUsed = pMem;
        pPool->m_pData = pMem + bitBytes;
        pPool->m_capacity = capacity;
        pPool->m_elemSize = 0x180;
        pPool->m_numUsed = 0;
        memset(pMem, 0, bitBytes);
    }
    pPool->m_numFailures = 0;
    Unk_SpinLockRelease(&pPool->m_lock.m_word);
    return pPool;
}

// @func 0x00798e40
// Login of the in-game data: creates the cover pool (capacity +0x310, default
// 0x400) when there are spawners, registers the hand-placed corners (time-sliced,
// false while unfinished), initialises the spawners, updates the spline manager and
// tells the game interface (slot +0xe8).
bool sub_0798e40(float timeLimit, Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (r->m_pSpawners != NULL && r->m_pSpawners->m_count != 0) {
        I32 capacity = r->m_maxCovers != 0 ? r->m_maxCovers : 0x400;
        if (capacity > 0 && r->m_pCoverPool == NULL)
            r->m_pCoverPool = NewCoverPool(capacity);
    }
    if (r->m_pNavMeshArray != NULL && !sub_07996d0(timeLimit, pLevel))
        return false;
    if (r->m_pSpawners != NULL)
        sub_095c110(r->m_pSpawners, (U64)pLevel);
    sub_0782430(&g_1643670);
    GameIfaceLevelCall(0xe8, pLevel);
    return true;
}

// @func 0x00798fb0
// Requests the unload (flag 0x40) unless the level is in error status 0xd.
void sub_0798fb0(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (r->m_state != 0xd && (r->m_flags & 0x40) == 0)
        r->m_flags |= 0x40;
}

// @func 0x00798fd0
// Starts unloading: clears flags 0x2 / 0x4, records the frame, tells the level
// manager and the game interface (slot +0xe0), status 9.
void sub_0798fd0(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    r->m_spawningAllowed = 0;
    r->m_unloadFrame = FrameNumber();
    r->field_468 = 0;
    r->m_wantLoad04 = 0;
    sub_07a3590(Unk_GetLevelMgr(), pLevel);
    GameIfaceLevelCall(0xe0, pLevel);
    if (r->m_state != 9)
        r->m_state = 9;
}

// @func 0x00799040
// LoginNavMesh [N]: registers the mesh and appends it to the nav-mesh list
// (created with 0x96 slots).
void LoginNavMesh(Level* pLevel, Unk_NavMesh* pMesh)
{
    LevelRaw* r = R(pLevel);
    sub_088f050(pMesh, pLevel);
    if (r->m_pNavMeshArray == NULL) {
        Unk_NavMeshArray* a = (Unk_NavMeshArray*)sub_0c81090(0x10, 0x10);
        a->m_size = 0;
        a->m_allocSize = 0x96;
        a->m_pData = NULL;
        a->m_pData = new Unk_NavMesh*[0x96];
        r->m_pNavMeshArray = a;
        RECON_ASSERT(r->m_pNavMeshArray != NULL, "m_pNavMeshArray", s_file, "LoginNavMesh", 0x1ba);
    }
    CheckNavMeshArray(r, "LoginNavMesh", 0x1bd);
    Unk_NavMeshArray* a = r->m_pNavMeshArray;
    RECON_ASSERTF(a->m_size < a->m_allocSize, "m_size < m_allocSize", ".\\corelib/containers/list-array.h",
                  "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", a->m_size,
                  a->m_allocSize);
    a->m_pData[a->m_size] = pMesh;
    a->m_size++;
}

// @func 0x007991f0
// LogoutNavMesh [N]: unregisters the mesh and removes it from the list; the list
// pointer is dropped when it becomes empty (the array is not freed).
void LogoutNavMesh(Level* pLevel, Unk_NavMesh* pMesh)
{
    LevelRaw* r = R(pLevel);
    RECON_ASSERT(*(const StringId32*)((const U8*)pMesh + 0x30) == r->m_nameId, "pMesh->GetLevelId() == m_nameId",
                 s_file, "LogoutNavMesh", 0x1c6);
    RECON_ASSERT(r->m_pNavMeshArray != NULL, "m_pNavMeshArray", s_file, "LogoutNavMesh", 0x1c7);
    CheckNavMeshArray(r, "LogoutNavMesh", 0x1ca);
    sub_088fbd0(pMesh, pLevel);
    for (I32 i = (I32)(r->m_pNavMeshArray->m_size - 1); i >= 0; --i) {
        if (r->m_pNavMeshArray->m_pData[(U32)i] == pMesh) {
            Unk_NavMeshArray* a = r->m_pNavMeshArray;
            Unk_NavMesh** p = &a->m_pData[(U32)i];
            for (Unk_NavMesh** pEnd = &a->m_pData[a->m_size]; p + 1 != pEnd; ++p)
                p[0] = p[1];
            a->m_size--;
        }
    }
    if (r->m_pNavMeshArray->m_size == 0)
        r->m_pNavMeshArray = NULL;
}

// Search parameters: Unk_FindNavMeshParams (unk/nav.h).

// @func 0x00799390
// FindNavMeshWs [N: assert function 'FindNavMeshWs']: search this level's nav meshes.
void sub_0799390(Level* pLevel, Unk_FindNavMeshParams* pParams)
{
    LevelRaw* r = R(pLevel);
    if (r->m_pNavMeshArray == NULL)
        return;
    CheckNavMeshArray(r, "FindNavMeshWs", 0x1e0);
    sub_08859a0(r->m_pNavMeshArray, pParams);
}

// @func 0x00799450
// FindNavMeshWs at a point (radius 0.5, y threshold 2.0) restricted to a level id;
// returns the mesh found or NULL.
Unk_NavMesh* sub_0799450(Level* pLevel, const Unk_Vec4* pPos, StringId32 levelId)
{
    LevelRaw* r = R(pLevel);
    Unk_FindNavMeshParams params;
    params.m_radius = 0.5f;
    params.m_yThreshold = 2.0f;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
    params.m_pos = *pPos;
    params.m_bindSpawnerId = levelId;
    if (r->m_pNavMeshArray != NULL) {
        CheckNavMeshArray(r, "FindNavMeshWs", 0x1e0);
        sub_08859a0(r->m_pNavMeshArray, &params);
    }
    return params.m_pMesh;
}

// @func 0x00799530
// Adds a feature database (at most 8); otherwise "Out of featuredb slots".
void sub_0799530(Level* pLevel, void* pFeatureDb)
{
    LevelRaw* r = R(pLevel);
    if (pFeatureDb != NULL && r->m_numFeatureDbs < 8) {
        r->m_featureDbs[r->m_numFeatureDbs++] = pFeatureDb;
        return;
    }
    sub_0c84610(6);
    sub_0c84a70("Out of featuredb slots\n");
}

// @func 0x00799580
// Remove matching feature databases by swapping in the last live slot.
void sub_0799580(Level* pLevel, void* pFeatureDb)
{
    LevelRaw* r = R(pLevel);
    for (I64 i = r->m_numFeatureDbs; i > 0; --i) {
        if (r->m_featureDbs[i - 1] == pFeatureDb) {
            // Q14: Index from the array at +0x2d0, one pointer past the count at +0x2c8.
            const I64 last = --r->m_numFeatureDbs;
            r->m_featureDbs[i - 1] = r->m_featureDbs[last];
        }
    }
}

// @func 0x007995d0
// Registers corner `index` of a feature db as an action pack (memory `pMem`, or a new
// 0x180 block).  Returns the memory when it was not consumed (registration failed;
// a "too tight" error is shown for hand-placed corners), else NULL.
void* sub_07995d0(void* pMem, void* pFeatureDb, Level* pLevel, I32 index)
{
    const Unk_Corner* pCorner = GetCorner(pFeatureDb, index);
    if (pMem == NULL)
        pMem = operator new[](0x180);
    Unk_ActionPack* pAp = sub_08a7b30(pLevel, pCorner, pMem);
    if (pAp == NULL)
        return pMem;
    // 0x40 bytes: sub_0877690 clears up to +0x40 (32-byte store at +0x20), and the original
    // frame holds it at rbp-0x70..-0x30.  A 0x30-byte local let that store zero the saved
    // registers above it.
    struct { Level* m_pLevel; U32 field_08; U8 pad[8]; float field_14; U8 pad2[8]; U64 a; U64 b; U8 pad3[0x10]; } reg;
    sub_0877690(&reg);
    reg.field_08 = 0;
    reg.field_14 = 1.0f;
    reg.a = ((U64*)pAp)[2];
    reg.b = ((U64*)pAp)[3];
    reg.m_pLevel = pLevel;
    typedef bool (*RegFn)(Unk_ActionPack*, void*);
    if (((RegFn)(*(void***)pAp)[0x58 / 8])(pAp, &reg))
        return NULL;
    typedef void (*DtorFn)(Unk_ActionPack*);
    ((DtorFn)(*(void***)pAp)[0])(pAp);
    const float* c = (const float*)pCorner;
    if (((const U64*)pCorner)[6] & 1) {
        Unk_Vec4 pos(_mm_setr_ps(c[0], c[1], c[2], c[2]));
        sub_0a76fa0(&pos, pLevel,
                    "hand placed corner feature unable to register to nav mesh; it's probably too tight!", 0.0f);
    }
    return pMem;
}

// @func 0x007996d0
// Registers the corners of every feature db, resuming at (m_cornerDb, m_cornerIndex)
// and stopping when `timeLimit` seconds have passed (false: not finished).
bool sub_07996d0(float timeLimit, Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    U64 start = __rdtsc();
    while (r->m_cornerDb < r->m_numFeatureDbs) {
        void* pDb = r->m_featureDbs[r->m_cornerDb];
        while (r->m_cornerIndex < *(const U32*)((const U8*)pDb + 0x18)) {
            U64 d = __rdtsc() - start;
            U64 q = d / g_153d958;
            if (timeLimit < (float)q + (float)(d - q * g_153d958) / (float)g_153d958)
                return false;
            r->m_pCornerMem = sub_07995d0(r->m_pCornerMem, pDb, pLevel, r->m_cornerIndex);
            r->m_cornerIndex++;
        }
        r->m_cornerDb++;
        r->m_cornerIndex = 0;
    }
    return true;
}

// @func 0x00799930
// Creates the cover action-pack pool with `capacity` slots (none for 0).
void sub_0799930(Level* pLevel, I32 capacity)
{
    if (capacity != 0)
        R(pLevel)->m_pCoverPool = NewCoverPool(capacity);
}

void* sub_0799a70(Unk_CoverPool* pPool);

// @func 0x00799a00
// AllocateCoverActionPack [N: message text]: one pool slot or NULL (with a message).
void* sub_0799a00(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (r->m_pCoverPool == NULL)
        return NULL;
    void* p = sub_0799a70(r->m_pCoverPool);
    if (p == NULL) {
        sub_0c84610(6);
        sub_0c84a70("ERROR: AllocateCoverActionPack failed!  Level %s has used %d of %d covers and %d allocation "
                    "failures\n", r->m_name, r->m_pCoverPool->m_numUsed, r->m_pCoverPool->m_capacity,
                    r->m_pCoverPool->m_numFailures);
    }
    return p;
}

// @func 0x00799a70
// Pool allocation: first clear bit; counts a failure when the pool is full.
void* sub_0799a70(Unk_CoverPool* pPool)
{
    Unk_SpinLockAcquire(&pPool->m_lock.m_word);
    void* p = NULL;
    U32 numBytes = (pPool->m_capacity + 7) >> 3;
    for (U32 i = 0; i < numBytes; ++i) {
        U8 b = pPool->m_pUsed[i];
        if (b == 0xff)
            continue;
        U32 bit = 0;
        while ((b >> bit) & 1)
            ++bit;
        U32 index = bit + i * 8;
        if (index < pPool->m_capacity) {
            pPool->m_pUsed[i] = (U8)(1u << bit) | b;
            pPool->m_numUsed++;
            p = pPool->m_pData + index * pPool->m_elemSize;
        }
        break;
    }
    if (p == NULL)
        pPool->m_numFailures++;
    Unk_SpinLockRelease(&pPool->m_lock.m_word);
    return p;
}

// @func 0x00799b60
// Returns a cover slot to the pool (the index arithmetic uses the low 32 bits of the pointer).
void sub_0799b60(Level* pLevel, const void* p)
{
    Unk_CoverPool* pPool = R(pLevel)->m_pCoverPool;
    if (pPool == NULL)
        return;
    Unk_SpinLockAcquire(&pPool->m_lock.m_word);
    U64 index = (U64)(U32)((I32)(intptr_t)p - (I32)(intptr_t)pPool->m_pData) / pPool->m_elemSize;
    if ((U32)index < pPool->m_capacity) {
        U8 bit = (U8)index & 7;
        pPool->m_pUsed[index >> 3] &= (U8)((-2 << bit) | (0xfffffffeu >> (32 - bit)));
        pPool->m_numUsed--;
    }
    Unk_SpinLockRelease(&pPool->m_lock.m_word);
}

// @func 0x00799c20
// Cover pool statistics {capacity, used, failures}.
void sub_0799c20(const Level* pLevel, U32* pOut)
{
    pOut[2] = 0;
    pOut[0] = 0;
    pOut[1] = 0;
    const Unk_CoverPool* pPool = R(pLevel)->m_pCoverPool;
    if (pPool != NULL) {
        pOut[0] = pPool->m_capacity;
        pOut[1] = pPool->m_numUsed;
        pOut[2] = pPool->m_numFailures;
    }
}

// @func 0x00799c50
// Prints a 256-bit mask as hex (high word first) into buf.
void sub_0799c50(const U64* pBits, char* buf, U64 size)
{
    char* p = buf;
    char* end = buf + (size - 0x10);
    for (I64 i = 3; p < end && i >= 0; --i) {
        sprintf(p, "%016llx", (unsigned long long)pBits[i]);
        p += 0x10;
    }
    buf[size - 1] = '\0';
}

// @func 0x00799ce0
// Logs in the region data: stores it and its extra value, sets type bit 3.
void sub_0799ce0(Level* pLevel, Unk_LevelRegions* pRegions)
{
    LevelRaw* r = R(pLevel);
    sub_07ff230(pRegions, pLevel);
    r->m_pRegions = pRegions;
    r->field_1a8 = sub_07ff2b0(pLevel);
    *(U8*)&r->m_type |= 8;
}

// @func 0x00799d20
// Logs out the region data.
void sub_0799d20(Level* pLevel, Unk_LevelRegions* pRegions)
{
    LevelRaw* r = R(pLevel);
    sub_07ff270(pRegions, pLevel);
    r->m_pRegions = NULL;
    r->field_1a8 = 0;
    *(U8*)&r->m_type &= ~8;
}

// @func 0x00799d50
// Region entry by id.
Unk_RegionEntry* sub_0799d50(const Level* pLevel, U32 id)
{
    const Unk_LevelRegions* pRegions = R(pLevel)->m_pRegions;
    if (pRegions != NULL)
        for (I64 i = 0; pRegions->m_entries[i] != NULL; ++i)
            if (pRegions->m_entries[i]->m_id == id)
                return pRegions->m_entries[i];
    return NULL;
}

// @func 0x00799d90
// Region entry by id and +0x18 value.
Unk_RegionEntry* sub_0799d90(const Level* pLevel, U32 id, U64 key)
{
    const Unk_LevelRegions* pRegions = R(pLevel)->m_pRegions;
    if (pRegions != NULL)
        for (I64 i = 0; pRegions->m_entries[i] != NULL; ++i)
            if (pRegions->m_entries[i]->m_id == id && pRegions->m_entries[i]->field_18 == key)
                return pRegions->m_entries[i];
    return NULL;
}

// @func 0x00799dd0
// GetHashedEntity [N: region.h]: the value stored under `id` in the region grid cell
// containing the world position (moved into level space); an empty static entry
// (0x1644310) when absent.
const void* sub_0799dd0(const Level* pLevel, const Unk_Vec4* pPosWs, U32 id)
{
    static const U64 s_empty[2] = { 0, 0 };   // 0x1644310 (guard 0x1644320)
    const LevelRaw* r = R(pLevel);
    if (r->m_pRegions == NULL || r->m_pRegions->m_pGrid == NULL)
        return s_empty;
    const Unk_RegionGrid* g = r->m_pRegions->m_pGrid;
    Locator space;
    const Unk_LevelFrame* f = (const Unk_LevelFrame*)r->m_pBackground;
    if (f == NULL) {
        space.m_pos = r->m_origin;
        space.m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        Unk_c6acc0_out info;
        bool ok = sub_0c6acc0(&info);
        space = (ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90;
    }
    __m128 local = UnkQ_InvRotate(space.m_rot.m, _mm_sub_ps(pPosWs->m, space.m_pos.m));
    // Scaled by the Newton-refined reciprocal of the cell size (rcpps at 0x799f0f), not a
    // division: a position on the grid's far edge then lands inside the last cell.
    __m128 cell = _mm_mul_ps(UnkV_RecipNR(g->m_cellSize.m), _mm_sub_ps(local, g->m_min.m));
    float c[4];
    _mm_storeu_ps(c, cell);
    float fi;
    if (c[0] < 1.0f && c[1] < 1.0f && c[2] < 1.0f && c[0] >= 0.0f && c[1] >= 0.0f && c[2] >= 0.0f) {
        float x = floorf(c[0] * (float)g->m_size[0]);
        float y = floorf(c[1] * (float)g->m_size[1]);
        float z = floorf(c[2] * (float)g->m_size[2]);
        // Summed in the original's order (0x799f7d..0x799fa3).
        fi = ((float)g->m_size[2] * ((float)g->m_size[1] * x) + (float)g->m_size[2] * y) + z;
    } else {
        fi = (float)g->m_size[2] * ((float)g->m_size[0] * (float)g->m_size[1]);
    }
    I32 index = (I32)fi;
    RECON_ASSERT(index >= 0 && index <= g->m_size[2] * g->m_size[0] * g->m_size[1],
                 "index >= 0 && index <= m_size[0] * m_size[1] * m_size[2]", ".\\gamelib/region/region.h",
                 "GetHashedEntity", 0x100);
    const Unk_RegionGrid::Bucket* b = g->m_pBuckets[index];
    I32 lo = 0;
    for (I32 n = b->m_count; n > 0;) {
        I32 half = n / 2;
        if (b->m_pEntries[lo + half].m_id < id) {
            lo += half + 1;
            n -= half + 1;
        } else {
            n = half;
        }
    }
    // The original reads entries[lo] before comparing with the end (0x79a055), so a miss past the
    // last entry reads one element beyond the bucket; kept as in the original.
    auto* end = b->m_pEntries + b->m_count;
    auto* hit = b->m_pEntries[lo].m_id == id ? &b->m_pEntries[lo] : end;
    if (hit == end)
        return s_empty;
    return hit->m_pValue;
}

// @func 0x0079a090
// Loaded (status 8) with every spawner ready.
bool sub_079a090(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if (r->m_state != 8)
        return false;
    return r->m_pSpawners ? sub_095cfa0(r->m_pSpawners) : true;
}

// @func 0x0079a0c0
// Debug line for the level list (switch g_1644388): "name loaded-flag marks" and,
// with g_164438a, the spawner counts.  Marks: "o" hidden background, "v" background
// with +0xf8 set, else " " (0x111ab17 / 0x111ab1b / 0x111ab19).
void sub_079a0c0(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if (!g_1644388 || (r->m_flags & 8) || r->m_type == 2)
        return;
    const char* mark2 = " ";
    bool hidden = false;
    if (r->m_pBackground != NULL) {
        Unk_c6acc0_out info;
        bool ok = sub_0c6acc0(&info);
        const U8* flags = (const U8*)r->m_pBackground + ((ok && info.field_38 < 0) ? 0x120 : 0x11c);
        hidden = (flags[1] & 2) != 0;
        if (r->m_pBackground != NULL)
            mark2 = *(const void* const*)((const U8*)r->m_pBackground + 0xf8) ? "v" : " ";
    }
    bool loaded = hidden ? false : r->m_state == 8;
    const char* mark1 = hidden ? "o" : " ";
    if (!g_164438a || r->m_pSpawners == NULL) {
        sub_0c84610(2);
        sub_0c84640("%s %i%s%s", r->m_name, loaded, mark1, mark2);
    } else {
        I32 total, ready;
        sub_095cf00(r->m_pSpawners, &total, &ready);
        sub_0c84610(2);
        sub_0c84640("%s %i%s%s(%u/%u)", r->m_name, loaded, mark1, mark2, ready, total);
    }
    sub_0c84610(2);
    sub_0c84640("\n");
}

// @func 0x0079a260
// Finished loading: moves the background data into a block of the exact size,
// records the frame, sets flag 0x2 for non-actors, calls the on-loaded callback,
// tells the level manager and the game interface (slot +0xd8), registers particles
// (flag 0x200 of +0x464) and marks every package with flag 0x10.
void sub_079a260(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    void** hOld = r->m_hBackgroundData;
    void** hNew = AllocBackgroundData(Unk_GetLevelMgr(), r->m_bgDataCount);
    r->m_hBackgroundData = hNew;
    for (I64 i = 0; i < r->m_bgDataCount; ++i)
        ((void**)*hNew)[i] = ((void**)*hOld)[i];
    FreeBackgroundData(Unk_GetLevelMgr(), hOld);
    r->m_loadedFrame = FrameNumber();
    r->m_flags = ((r->m_flags & 0xfd) | ((r->m_type == 2) << 1)) ^ 2;
    if (r->m_pOnLoaded != NULL)
        r->m_pOnLoaded(pLevel);
    sub_07a33f0(Unk_GetLevelMgr(), pLevel);
    GameIfaceLevelCall(0xd8, pLevel);
    if (((const U8*)&r->field_464)[1] & 2)
        sub_08cfd80(g_16970f0, pLevel, 0);
    for (U32 i = 0; i < (U32)r->m_numPackages; ++i) {
        Unk_Package* pPkg = PkgGet(r->m_packages[i]);
        if (pPkg != NULL)
            *((U8*)pPkg + 0x24) |= 0x10;
    }
}

// @func 0x0079a400
// FinishedLoadingLevelSoundBanks [N]: every bank out of the loading states 3/4 and,
// for a cutscene sequence, its audio file on disk; or a bank reported by the audio
// system query (sub_0724880).
bool FinishedLoadingLevelSoundBanks(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    bool done = true;
    if (sub_07077d0((Unk_1622210*)g_1622210)) {
        for (I64 i = 0; i < r->m_numSoundBanks; ++i) {
            RECON_ASSERT(r->m_hBackgroundData != NULL, "m_pBackgroundData", s_file, "FinishedLoadingLevelSoundBanks",
                         0x3c3);
            Info729 st;
            if (((void**)*r->m_hBackgroundData)[i] != NULL && (sub_0723da0((Unk_1622210*)g_1622210, &st, ((U64*)*r->m_hBackgroundData)[i]), (U32)(st.status - 3) < 2)) {
                done = false;
                break;
            }
        }
        if (done && (r->m_flags & 0x80) && r->m_prefetchNameId != 0)
            done = g_1524a70.field_28->sub_0a498d0(r->m_prefetchPath, 0);
    }
    void* pBusy = NULL;
    U32 tmp;
    sub_0724880((Unk_1622210*)g_1622210, &pBusy, &tmp);
    return pBusy != NULL || done;
}

// Number of set bits of a 256-bit mask.
static inline U64 CountBits(const U64* pBits)
{
    U64 n = 0;
    for (U64 i = 0; i < 4; ++i)
        n += _mm_popcnt_u64(pBits[i]);
    return n;
}

// @func 0x0079a550
// Has anything in flight (masks at +0x130 / +0x150, +0x338, +0x178), then the audio
// system state; false when idle.
bool sub_079a550(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if (CountBits(r->m_bits150) == 0 && CountBits(r->m_bits130) == 0 && r->field_338 == 0 &&
        r->m_pMaterialTable == NULL)
        return false;
    return sub_07077d0((Unk_1622210*)g_1622210);
}

// @func 0x0079a5e0
// Status after the packages: 6 while actor packs are pending, else the loaded
// status (7, or 8 with flag 0x4).
I32 sub_079a5e0(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if (r->m_type != 2 && r->m_pDef->m_numActors != 0)
        return 6;
    return r->m_type == 2 ? 7 : ((r->m_flags >> 2) & 1) + 7;
}

// @func 0x0079a620
// Loaded status: 7, or 8 for a non-actor with flag 0x4.
I32 sub_079a620(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    return r->m_type != 2 ? ((r->m_flags >> 2) & 1) + 7 : 7;
}

// @func 0x0079a640
// Status is a loaded status (7 or 8).
bool sub_079a640(const Level* pLevel, I32 state)
{
    (void)pLevel;
    return (U32)(state - 7) < 2;
}

// @func 0x0079a650
// vsnprintf into a 0x60-byte buffer.
void sub_079a650(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x60, fmt, ap);
    va_end(ap);
}

// @func 0x0079b720
// LoginStep [N: assert function 'LoginStep']: background position and LUT, camera
// registration, background geometry / material table login (one step per call),
// background instances, then the in-game data and AddBackground.  True when done.
bool sub_079b720(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    I32 next = 2;
    switch (r->m_loginStep) {
    case 0:
        if (r->m_pBackground != NULL) {
            BgSetPos(r->m_pBackground, r->m_origin);
            if (r->m_pDef->m_numLutTables > 0)
                *(StringId32*)((U8*)r->m_pBackground + 0x148) = StringToStringId(r->m_pDef->m_lutTables[0], true);
        }
        if (r->field_190 != NULL) {
            sub_07493d0(sub_0748060(0), r->field_190, pLevel);
            r->m_loginStep++;
            return false;
        }
        next = r->m_loginStep + 2;
        r->m_loginStep++;
        // fall through
    case 1:
        if (r->m_pMaterialTable == NULL) {
            r->m_loginStep = next;
            (void)__rdtsc();
            if (!sub_079cec0(pLevel))
                return false;
        } else {
            (void)__rdtsc();
            if (r->m_pBackground != NULL && !sub_0b03820(*(void**)((U8*)r->m_pBackground + 0xf0)))
                return false;
            if (r->field_188 != NULL && !sub_0afad40(r->field_188))
                return false;
            if (!sub_0afdd50(r->m_pMaterialTable, r->m_name))
                return false;
            RECON_ASSERT(r->m_numPackages > 0, "m_numPackages > 0", s_file, "LoginStep", 0x947);
            Unk_Package* pPkg = r->m_packages[0].m_pPackage;
            if (*(const U32*)((const U8*)pPkg + 0x3c) != r->m_packages[0].m_id)
                pPkg = NULL;
            LoginMaterialTable(r->m_pMaterialTable, *(const U32*)((const U8*)pPkg + 0xc0));
        }
        break;
    case 2:
        (void)__rdtsc();
        if (!sub_079cec0(pLevel))
            return false;
        break;
    case 3:
        r->m_loginStep = 4;
        if (r->m_pMaterialTable != NULL)
            return false;
        // fall through
    case 4:
        next = 5;
        if ((r->m_flags & 0x20) == 0 && r->m_pBackground != NULL) {
            if (sub_0a9b960(r->m_pBackground)) {
                LoginInstances(r->m_pBackground);
                RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "LoginStep", 0x98f);
                *(U8*)BgMutableFlags(r->m_pBackground) &= ~1;
                break;
            }
            next = r->m_loginStep + 1;
        }
        r->m_loginStep = next;
        // fall through
    case 5:
        if (r->m_pBackground != NULL)
            sub_0aa47f0(r->m_pBackground);
        if (r->m_type == 2)
            return true;
        break;
    case 6:
        if (r->m_type == 2) {
            if (*(void**)((U8*)r->m_pBackground + 0xd8) == NULL)
                return true;
            RECON_ASSERT_FAIL("!m_pBackground->GetLightTable()", s_file, "LoginStep", "", 0x9d9);
            return true;
        }
        if (!sub_0798e40(1.0f / 30.0f, pLevel))   // 0x3d088889 [I]
            return false;
        if (r->m_pBackground == NULL)
            return true;
        RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "LoginStep", 0x9cd);
        sub_0a9ace0(r->m_pBackground, r->m_nameId, r->m_name, r->m_pMaterialTable, pLevel, &r->field_464);
        AddBackground(reinterpret_cast<Unk_BackgroundMgr*>(g_179fe00), r->m_pBackground);
        g_169800a = 1;
        return true;
    default:
        return false;
    }
    r->m_loginStep++;
    return false;
}

// @func 0x0079bb70
// Status is 7 or 8 (loaded).
bool sub_079bb70(const Level* pLevel)
{
    return (U32)(R(pLevel)->m_state - 7) < 2;
}

// @func 0x0079bb80
// Logout of the level contents: kills dependents; for levels also unspawns, releases
// script modules and LUTs, removes the background and the level's water nodes (back
// to the free list); for actors warns about skeletons / meshes / occluders still in
// use and clears package flag 0x10.
void sub_079bb80(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    KillDependentProcesses(pLevel, 7);
    if (r->m_type != 2) {
        sub_07985f0(100.0f, pLevel, false, true, 0);
        sub_07a4cf0(r->m_pDef);
        for (I64 i = 0; i < r->m_pDef->m_numLutTables; ++i)
            RequestUnloadLut(g_1961b70, r->m_pDef->m_lutTables[i]);
        if (r->m_pBackground != NULL)
            RemoveBackground(reinterpret_cast<Unk_BackgroundMgr*>(g_179fe00), r->m_pBackground);
        sub_0c17750(g_1a999a0, pLevel);   // tail call [V 0x79bd74]
        return;
    }
    for (U32 i = 0; i < (U32)r->m_numPackages; ++i) {
        Unk_Package* pPkg = PkgGet(r->m_packages[i]);
        const char* name = (const char*)pPkg + 0x40;
        StringId32 id = StringToStringId(name, true);
        if (sub_09d1a50(id) != 0) {
            sub_0c84610(6);
            sub_0c84a70("Package %s logged out while a skeleton contained within is still in use!\n", name);
        }
        if (sub_09cbea0(id) != 0) {
            sub_0c84610(6);
            sub_0c84a70("Package %s logged out while a mesh contained within is still in use!\n", name);
            sub_09cbf10(id);
        }
        if (sub_09f4390(id) != 0) {
            sub_0c84610(6);
            sub_0c84a70("Package %s logged out while a ambient occluder contained within is still in use!\n", name);
        }
    }
    const U64 numPackages = (U64)(I64)r->m_numPackages;
    for (U32 i = 0; i < numPackages; ++i) {
        Unk_Package* pPkg = PkgGet(r->m_packages[i]);
        if (pPkg != NULL)
            *((U8*)pPkg + 0x24) &= ~0x10;
    }
}

// @func 0x0079bd80
// Releases what Load requested: sound banks, camera registration, material table,
// +0x188 object, background, in-game data (levels), packages and cutscene packages.
void sub_079bd80(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (sub_07077d0((Unk_1622210*)g_1622210)) {
        for (I64 i = 0; i < r->m_bgDataCount; ++i) {
            void** slots = (void**)*r->m_hBackgroundData;
            if (slots[i] != NULL) {
                sub_0723d70(g_1622210, slots[i]);
                ((void**)*r->m_hBackgroundData)[i] = NULL;
            }
        }
    }
    if (r->field_190 != NULL) {
        void* pCam = GetPtr(0);
        if (pCam != NULL)
            sub_0749650(pCam, r->field_190);
    }
    if (r->m_pMaterialTable != NULL) {
        sub_0afdd60(r->m_pMaterialTable);
        sub_0aff100(r->m_pMaterialTable);
    }
    if (r->field_188 != NULL)
        sub_0afad80(r->field_188);
    if (r->m_pBackground != NULL) {
        sub_0aa4810(r->m_pBackground);
        if (r->m_pBackground != NULL)
            sub_0a9ba30(r->m_pBackground);
    }
    if (r->m_type != 2)
        sub_0798d10(pLevel);
    for (I64 i = 0; i < r->m_numPackages; ++i)
        sub_0a57fd0(PackageMgr(), PkgGet(r->m_packages[i]));
    if (r->m_flags & 0x80) {
        for (U32 i = 0; i < r->m_numCutscenePackages; ++i) {
            Unk_Package* pPkg = PkgGet(r->m_cutscenePackages[i]);
            if (pPkg != NULL)
                sub_0a57fd0(PackageMgr(), pPkg);
        }
    }
}

// @func 0x0079bf40
// Runs InternalUpdate until the status stops changing; with g_1644389 prints the
// number of dependent nodes first.
void sub_079bf40(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    if (g_1644389) {
        sub_0c84610(2);
        I32 n = 0;
        {
            Unk_ScopedProcessWriteLock lock("", 0, "");
            Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
            for (Unk_DependentNode* p = r->m_pDependents; p != NULL; p = p->m_pNext)
                ++n;
            Unk_SpinLockRelease(&r->m_dependentLock.m_word);
        }
        sub_0c84640("Level %s: dependentNodeCount = %d\n", r->m_name, n);
    }
    I32 state;
    do {
        state = r->m_state;
        InternalUpdate(0.003f, pLevel);   // 0x3b449ba6
    } while (state != r->m_state);
}

// @func 0x0079c050
// Number of dependent nodes.
I32 sub_079c050(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    I32 n = 0;
    for (Unk_DependentNode* p = r->m_pDependents; p != NULL; p = p->m_pNext)
        ++n;
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    return n;
}

// @func 0x0079c100
// Collision item of a geometry package entry: "mesh.collision" for "geo", else
// "mesh.collision.<name>", looked up in the package (type 0x82336813) and checked by
// name.
const char* const* sub_079c100(void* pPkgItem, const char* const* pName)
{
    const char* name = *pName;
    char buf[0x108];
    const char* item = "mesh.collision";
    if (strcmp(name, "geo") != 0) {
        item = buf;
        sprintf(buf, "mesh.collision.%s", name);
    }
    StringId32 id = StringToStringId(item, false);
    const char* const* p =
        (const char* const*)sub_0a5c9e0(*(void**)(*(U8**)((U8*)pPkgItem + 0x30) + 0x10), 0x82336813, id);
    if (p != NULL && strcmp(*p, item) != 0)
        p = NULL;
    return p;
}

// @func 0x0079cdd0
// AllocateBackground [N]: creates the background object (0x160 bytes) for a level
// (not a cutscene sequence) at the level origin.
void sub_079cdd0(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    RECON_ASSERT((r->m_flags & 0x80) == 0, "!m_cutsceneLevel", s_file, "AllocateBackground", 0xd9e);
    if (r->m_pBackground == NULL) {
        void* pMem = sub_0c81090(0x160, 0x10);
        sub_0a9abc0(pMem);
        r->m_pBackground = (Unk_Background*)pMem;
        sub_0a9acb0(pMem);
        BgSetPos(r->m_pBackground, r->m_origin);
    }
}

// @func 0x0079cec0
// Login [N: assert function 'Login']: once the background geometry exists, clears the
// mesh-instance bits 0..1 for "-wide" levels (or flag 0x1 of +0x464), copies flag 0x4
// of +0x464 into background flags 0x40 / 0x8 unless flag 0x20, then logs in the
// packages and the background.
bool sub_079cec0(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    (void)__rdtsc();
    const char* wide = strstr(r->m_name, "-wide");
    U32 flags464 = r->field_464;
    if (flags464 & 0x200)
        r->m_flags |= 0x20;
    if (r->m_pBackground != NULL) {
        if (!HasCreatedGeometry(r->m_pBackground))
            return false;
        void* pGeo = *(void**)((U8*)r->m_pBackground + 0xf0);
        if (pGeo != NULL && ((flags464 & 1) || wide != NULL)) {
            U8* pGroup = *(U8**)((U8*)pGeo + 0x10);
            I32 n = *(I32*)(pGroup + 8);
            for (I32 i = 0; i < n; ++i) {
                RECON_ASSERTF(i < *(I32*)(pGroup + 8), "iMeshInstance < m_numMeshInstances",
                              ".\\ndlib/render/ngen/geo-group.h", "GetMeshInstance", 0x8d,
                              "Requesting mesh instance %d, but only %d instances in geo group!", i,
                              *(I32*)(pGroup + 8));
                U8* pInst = (*(U8***)(pGroup + 0x10))[i];
                if (pInst != NULL)
                    pInst[200] &= 0xfc;
                pGroup = *(U8**)((U8*)pGeo + 0x10);
                n = *(I32*)(pGroup + 8);
            }
        }
        if ((r->m_flags & 0x20) == 0) {
            RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "Login", 0xa25);
            U32 bit = (flags464 >> 2) & 1;
            U16* pFlags = BgMutableFlags(r->m_pBackground);
            *pFlags = (*pFlags & 0xffbf) | (U16)(bit << 6);
            pFlags = BgMutableFlags(r->m_pBackground);
            *pFlags = (*pFlags & 0xfff7) | (U16)(bit << 3);
            sub_0a9ba10(r->m_pBackground);
        }
        sub_0b03f00(pGeo);
    }
    if (r->field_188 != NULL && !sub_0afad40(r->field_188))
        return false;
    (void)__rdtsc();
    (void)__rdtsc();
    for (U32 i = 0; i < (U32)r->m_numPackages; ++i) {
        Unk_Package* pPkg = PkgGet(r->m_packages[i]);
        if (pPkg != NULL)
            sub_0a5c5d0(pPkg);
    }
    if (r->m_pBackground == NULL) {
        if (r->field_188 != NULL && *(Unk_Package**)((U8*)r->field_188 + 0x20) != NULL)
            sub_0a5c5d0(*(Unk_Package**)((U8*)r->field_188 + 0x20));
    } else {
        sub_0a9af00(r->m_pBackground);
    }
    return true;
}

// @func 0x0079d200
// LogoutResItem [N]: per resource-item type logout (types 4..0x3b); false for types
// it does not handle.  Nothing is done for cutscene sequences.
bool LogoutResItem(Level* pLevel, I32 type, void* pPkg, void** pItem)
{
    LevelRaw* r = R(pLevel);
    if (r->m_flags & 0x80)
        return false;
    U8* pPkgName = (U8*)pPkg + 0x40;
    switch (type) {
    case 4:
    case 0x1e:
    case 0x2e:
    case 0x3a:
        break;
    case 5:
    case 6: {
        sub_09cb9a0(pItem, pPkgName);
        void** pGeo = (void**)sub_0a5c560(pPkg, 0x9d7ce4fe);
        if (pGeo != NULL) {
            const char* name = (const char*)*pItem;
            char buf[0x100];
            const char* item = "mesh.collision";
            if (strcmp(name, "geo") != 0) {
                item = buf;
                sprintf(buf, "mesh.collision.%s", name);
            }
            StringId32 id = StringToStringId(item, false);
            const char* const* pColl =
                (const char* const*)sub_0a5c9e0(*(void**)((U8*)pGeo[6] + 0x10), 0x82336813, id);
            if (pColl != NULL && strcmp(*pColl, item) == 0) {
                sub_08f8030((void*)pColl, *pGeo);
                sub_09cbd50((void*)pColl, pPkgName);
            }
        }
        break;
    }
    case 8:
        sub_08f8030(pItem, pPkgName);
        sub_09cbd50(pItem, pPkgName);
        break;
    case 0xc:
        sub_095c160((Unk_EntitySpawnerGroup*)(pItem + 4));
        break;
    case 0xe:
        sub_07ff270(pItem + 4, pLevel);
        r->m_pRegions = NULL;
        r->field_1a8 = 0;
        *(U8*)&r->m_type &= ~8;
        break;
    case 0x11: {
        I32 n = *(I32*)(pItem + 4);
        for (void** p = pItem + 5; n != 0; p += 0xb, --n)
            sub_07823c0(&g_1643670, (const Unk_CatmullRomData*)p);
        break;
    }
    case 0x14:
        if (r->m_pMaterialTable != NULL)
            sub_0aff100(r->m_pMaterialTable);
        break;
    case 0x1b: {
        sub_079cdd0(pLevel);
        U8* pBg = (U8*)r->m_pBackground;
        *(U32*)(pBg + 0x128) = 0;
        *(U64*)(pBg + 0x130) = 0;
        break;
    }
    case 0x22:
        LogoutNavMesh(pLevel, (Unk_NavMesh*)pItem);
        break;
    case 0x24:
        sub_06e80e0(pItem + 4, pLevel);
        sub_06e73d0(g_161f5d8, pItem + 4);
        break;
    case 0x25:
        sub_0c17a80(g_1a999a0, pItem + 4);
        break;
    case 0x2c:
        sub_08f7580(pLevel, pItem + 4);
        break;
    case 0x37:
        sub_09f46a0(pItem + 4, pPkgName);
        break;
    case 0x3b:
        RECON_ASSERT(r->m_pBackground != NULL, "m_pBackground", s_file, "LogoutResItem", 0xb1f);
        sub_0ac6f60(*(void**)((U8*)r->m_pBackground + 0xe0), pItem + 4);
        sub_0a9afc0(r->m_pBackground);
        break;
    default:
        return false;
    }
    return true;
}

// @func 0x0079d520
// Spawner of this level by id (binary search of the group, entity-spawner-group.cpp, tail call).
EntitySpawner* sub_079d520(const Level* pLevel, StringId32 id)
{
    const Unk_EntitySpawnerGroup* g = R(pLevel)->m_pSpawners;
    if (g == NULL)
        return NULL;
    return sub_095c9e0(g, id);
}

// @func 0x0079d540
// Background object whose name (+8 -> +0xe) has the given id; *ppGeo gets the
// background geometry (NULL when not found or without a background).
void* sub_079d540(const Level* pLevel, StringId32 id, void** ppGeo)
{
    const LevelRaw* r = R(pLevel);
    if (r->m_pBackground != NULL) {
        void** pGeo = *(void***)((U8*)r->m_pBackground + 0xf0);
        *ppGeo = pGeo;
        U8* pData = (U8*)*pGeo;
        I64 n = *(I32*)(pData + 0x28);
        for (I64 i = 0; i < n; ++i) {
            U8* pObj = (*(U8***)(pData + 0x30))[i];
            if (StringToStringId(*(const char**)(pObj + 8) + 0xe, true) == id)
                return pObj;
        }
    }
    *ppGeo = NULL;
    return NULL;
}

// @func 0x0079d5d0
// Region update: with `birth`, activates the enabled regions that want to
// (counting the ones that produced something), up to `max` when max > 0; else, with
// `kill`, resets every region (kind).  Returns the count.  (max < 0 with kill and no
// birth returns 0 at once.)
I32 sub_079d5d0(Level* pLevel, bool birth, bool kill, I32 max, U32 kind)
{
    LevelRaw* r = R(pLevel);
    I32 n = 0;
    if (r->m_pRegions == NULL || r->m_pRegions->m_entries[0] == NULL)
        return 0;
    for (I64 i = 0; r->m_pRegions->m_entries[i] != NULL; ++i) {
        Unk_RegionEntry* e = r->m_pRegions->m_entries[i];
        if (birth) {
            if (max > 0 && max < n)
                return n;
            Unk_Region* pRegion = e->m_pRegion;
            if (pRegion != NULL && (*(U8*)pRegion & 1) && sub_08052d0(pRegion))
                n += sub_0805390(pRegion, e) != NULL ? 1 : 0;
        } else {
            if (max > 0 && max < 0)
                return 0;
            if (e->m_pRegion != NULL && kill)
                sub_0805550(e->m_pRegion, kind);
        }
    }
    return n;
}

// @func 0x0079d7a0
// Frames since the level became loaded.
I32* sub_079d7a0(I32* pOut, const Level* pLevel)
{
    *pOut = (I32)(FrameNumber() - R(pLevel)->m_loadedFrame);
    return pOut;
}

// @func 0x0079d7c0
// The 2048-bit mask is all zero.
bool sub_079d7c0(const U64* pBits)
{
    I32 n = 0;
    for (int i = 0; i < 32; ++i)
        n += pBits[i] == 0;
    return n == 0x20;
}

// @func 0x0079d900
// Resets the spawned content: kills dependents, resets the spawners (kind) and marks
// them all pending, disables and resets the regions, resets the background rotation
// and position.
void sub_079d900(Level* pLevel, U32 kind)
{
    LevelRaw* r = R(pLevel);
    KillDependentProcesses(pLevel, kind);
    if (r->m_pSpawners != NULL) {
        sub_095c8d0(r->m_pSpawners, kind);
        memset(r->m_pendingSpawners, 0xff, sizeof(r->m_pendingSpawners));
    }
    if (r->m_pRegions != NULL) {
        for (I64 i = 0; r->m_pRegions->m_entries[i] != NULL; ++i) {
            Unk_Region* pRegion = r->m_pRegions->m_entries[i]->m_pRegion;
            if (pRegion != NULL) {
                ((U8*)pRegion)[3] &= ~0x40;
                sub_0805550(pRegion, kind);
            }
        }
    }
    if (r->m_pBackground != NULL) {
        RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", ".\\ndlib/render/background.h", "SetRot", 0x7e);
        *(Unk_Vec4*)((U8*)r->m_pBackground + 0xa0) = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        BgSetPos(r->m_pBackground, r->m_origin);
    }
    if (r->m_pRegions != NULL) {
        for (I64 i = 0; r->m_pRegions->m_entries[i] != NULL; ++i)
            if (r->m_pRegions->m_entries[i]->m_pRegion != NULL)
                sub_0805550(r->m_pRegions->m_entries[i]->m_pRegion, kind);
    }
}

// @func 0x0079dac0
// SetLocator [N: background.h]: background locator from a bound frame (+0xd0 of the
// argument); false without a background.
bool SetLocator(Level* pLevel, void* pObj)
{
    Unk_Background* pBg = R(pLevel)->m_pBackground;
    if (pBg == NULL)
        return false;
    Locator loc = ((BoundFrame*)((U8*)pObj + 0xd0))->GetLocatorWs();
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", ".\\ndlib/render/background.h", "SetLocator", 0x72);
    *(Locator*)((U8*)pBg + 0x90) = loc;
    return true;
}

// @func 0x0079db60
// Returns the nodes of dead processes to the pool.
void sub_079db60(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    for (Unk_DependentNode* p = r->m_pDependents; p != NULL;) {
        Unk_DependentNode* pNext = p->m_pNext;
        if (NodeProcess(p) == NULL) {
            UnlinkNode(p);
            sub_079dcc0(p);
        }
        p = pNext;
    }
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
}

// @func 0x0079dcc0
// Link [N: level.h]: returns a node to the free list.
void sub_079dcc0(Unk_DependentNode* pNode)
{
    Unk_SpinLockAcquire(&g_16442f0.m_word);
    RECON_ASSERT(pNode->m_pNext == NULL, "!m_pNext", ".\\gamelib/level/level.h", "Link", 0xa0);
    RECON_ASSERT(pNode->m_ppPrev == NULL, "!m_ppPrev", ".\\gamelib/level/level.h", "Link", 0xa1);
    LinkNode(pNode, &g_1644360);
    Unk_SpinLockRelease(&g_16442f0.m_word);
}

// @func 0x0079dde0
// Makes a process dependent on this level (it dies with it): unless it is dying or
// already attached here, purges dead nodes and links a node; process m_pLevel = this.
void sub_079dde0(Level* pLevel, Process* pProcess)
{
    LevelRaw* r = R(pLevel);
    if ((pProcess->m_flags & 4) || pProcess->m_pLevel == pLevel)
        return;
    sub_079df80(pLevel, pProcess);
    sub_079db60(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    Unk_DependentNode* n = sub_079e0b0();
    n->m_hProcess = pProcess ? pProcess->m_pHandle : NULL;
    n->m_pid = pProcess ? pProcess->field_8c : 0;
    RECON_ASSERT(n->m_pNext == NULL, "!m_pNext", ".\\gamelib/level/level.h", "Link", 0xa0);
    RECON_ASSERT(n->m_ppPrev == NULL, "!m_ppPrev", ".\\gamelib/level/level.h", "Link", 0xa1);
    if (r->m_pDependents != NULL)
        r->m_pDependents->m_ppPrev = &n->m_pNext;
    n->m_pNext = r->m_pDependents;
    n->m_ppPrev = &r->m_pDependents;
    r->m_pDependents = n;
    pProcess->m_pLevel = pLevel;
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
}

// @func 0x0079df80
// Detaches a process from this level: unlinks its node (matched by pid), notifies it
// (slot +0xe0) and clears its m_pLevel.
void sub_079df80(Level* pLevel, Process* pProcess)
{
    LevelRaw* r = R(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    Unk_DependentNode* p = r->m_pDependents;
    for (; p != NULL; p = p->m_pNext) {
        U32 pid = 0;
        if (p->m_hProcess != NULL && p->m_pid != 0 && p->m_hProcess->m_pProcess != NULL &&
            p->m_hProcess->m_pProcess->field_8c == p->m_pid)
            pid = p->m_pid;
        if (pid == pProcess->field_8c)
            break;
    }
    if (p == NULL) {
        Unk_SpinLockRelease(&r->m_dependentLock.m_word);
        return;
    }
    UnlinkNode(p);
    sub_079dcc0(p);
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    pProcess->vf_e0();
    pProcess->m_pLevel = NULL;
}

// @func 0x0079e0b0
// GetDependentNode [N: 'Level::GetDependentNode out of dependent nodes'].
Unk_DependentNode* sub_079e0b0()
{
    Unk_SpinLockAcquire(&g_16442f0.m_word);
    Unk_DependentNode* n = g_1644360;
    if (n == NULL) {
        RECON_ASSERTF(g_1644360 != NULL, "s_dependentProcessNodeHead", s_file, "GetDependentNode", 0xdd8,
                      "Level::GetDependentNode out of dependent nodes\nToo many dependent processes, increase "
                      "kDependentProcessNodeCount!");
        n = g_1644360;
    }
    if (n != NULL)
        UnlinkNode(n);
    Unk_SpinLockRelease(&g_16442f0.m_word);
    return n;
}

// @func 0x0079e1c0
// The process is a dependent of this level.
bool sub_079e1c0(Level* pLevel, const Process* pProcess)
{
    LevelRaw* r = R(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    bool found = false;
    for (Unk_DependentNode* p = r->m_pDependents; p != NULL; p = p->m_pNext) {
        if (NodeProcess(p) == pProcess) {
            found = true;
            break;
        }
    }
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
    return found;
}

// @func 0x0079e320
// Detaches every dependent process (slot +0xe0, m_pLevel = NULL) and frees the nodes.
void sub_079e320(Level* pLevel)
{
    LevelRaw* r = R(pLevel);
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_SpinLockAcquire(&r->m_dependentLock.m_word);
    for (Unk_DependentNode* p = r->m_pDependents; p != NULL;) {
        Process* pProc = NodeProcess(p);
        if (pProc != NULL) {
            pProc->vf_e0();
            pProc->m_pLevel = NULL;
        }
        Unk_DependentNode* pNext = p->m_pNext;
        UnlinkNode(p);
        sub_079dcc0(p);
        p = pNext;
    }
    Unk_SpinLockRelease(&r->m_dependentLock.m_word);
}

// @func 0x0079e4a0
// Marks a spawner of this level as pending.
void sub_079e4a0(Level* pLevel, const EntitySpawner* pSpawner)
{
    LevelRaw* r = R(pLevel);
    const Unk_EntitySpawnerGroup* g = r->m_pSpawners;
    if (g == NULL)
        return;
    const U64 count = (U64)(I64)g->m_count;
    for (U32 i = 0; i < count; ++i) {
        if (g->m_ppSpawners[i] == pSpawner) {
            const U64 bit = i;
            r->m_pendingSpawners[bit >> 6] |= 1ull << (bit & 63);
            return;
        }
    }
}

// @func 0x0079e4f0
// Marks every spawner as pending.
void sub_079e4f0(Level* pLevel)
{
    memset(R(pLevel)->m_pendingSpawners, 0xff, sizeof(R(pLevel)->m_pendingSpawners));
}

// @func 0x0079e510
void sub_079e510()
{
}

// @func 0x0079e520
// Number of load items: from the def (packages + actors + sound banks) when set,
// else the counts already requested.
I32 sub_079e520(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    const LevelDef* d = r->m_pDef;
    // Q14: operand order of the sums as the original adds them.
    if (d == NULL)
        return r->m_numPackages + r->m_numSoundBanks;
    return d->m_numActors + d->m_numPackages + d->m_numSoundBanks;
}

// @func 0x0079e560
// Number of loaded items: those of the loaded actor levels, packages with status 0xb
// and sound banks out of the loading states (all of them without audio).
I32 sub_079e560(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    I32 n = 0;
    if (r->m_pDef != NULL) {
        for (I64 i = 0; i < r->m_pDef->m_numActors; ++i) {
            const Level* pActor =
                sub_079f6c0(Unk_GetLevelMgr(), StringToStringId(r->m_pDef->m_actorNames[i], true));
            if (pActor != NULL && (U32)(R(pActor)->m_state - 7) < 2)
                n += sub_079e560(pActor);
        }
    }
    for (I64 i = 0; i < r->m_numPackages; ++i) {
        const Unk_Package* pPkg = PkgGet(r->m_packages[i]);
        if (pPkg != NULL)
            n += *(const I32*)((const U8*)pPkg + 0x20) == 0xb;
    }
    if (!sub_07077d0((Unk_1622210*)g_1622210)) {
        n += r->m_numSoundBanks;
    } else {
        for (I64 i = 0; i < r->m_numSoundBanks; ++i) {
            if (r->m_hBackgroundData != NULL && ((void**)*r->m_hBackgroundData)[i] != NULL) {
                Info729 st;
                sub_0723da0((Unk_1622210*)g_1622210, &st, ((U64*)*r->m_hBackgroundData)[i]);
                n += (U32)(st.status - 3) > 1;
            }
        }
    }
    return n;
}

// @func 0x0079e6e0
// Status is a loading status (1..6).
bool sub_079e6e0(const Level* pLevel)
{
    return (U32)(R(pLevel)->m_state - 1) < 6;
}

// @func 0x0079e6f0
// Keeps the level's textures resident (texture manager, frame + 5) while loaded.
void sub_079e6f0(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if ((U32)(r->m_state - 7) < 2 && r->field_180 != NULL) {
        I32 frame = *(const I32*)sub_09b1f00();
        for (U64 i = 0; i < r->field_180->m_count; ++i)
            sub_0b06470(g_1820740, *(void**)((U8*)r->field_180->m_pItems[i] + 0x38), frame + 5);
    }
}

// @func 0x0079e780
// Material-table query (sub_0afefb0) while loaded; false otherwise.
bool sub_079e780(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if ((U32)(r->m_state - 7) < 2 && r->m_pMaterialTable != NULL)
        return sub_0afefb0(r->m_pMaterialTable);
    return false;
}

// @func 0x0079e7b0
// Passes the material table of a loaded level to sub_0afefc0 (empty).
void sub_079e7b0(const Level* pLevel)
{
    const LevelRaw* r = R(pLevel);
    if ((U32)(r->m_state - 7) < 2 && r->m_pMaterialTable != NULL)
        sub_0afefc0(r->m_pMaterialTable);
}

// @func 0x0079e7d0
// Prints the number of free dependent nodes.
void sub_079e7d0()
{
    Unk_SpinLockAcquire(&g_16442f0.m_word);
    I32 n = 0;
    for (Unk_DependentNode* p = g_1644360; p != NULL; p = p->m_pNext)
        ++n;
    sub_0c84610(2);
    sub_0c84640("Total Free dependent process nodes = %d\n", n);
    Unk_SpinLockRelease(&g_16442f0.m_word);
}

// @func 0x0079e870
// Creates the dependent-node pool (count nodes, linked in order).
void sub_079e870(I32 count)
{
    Unk_SpinLockAcquire(&g_16442f0.m_word);
    if (count < 1) {
        g_1644360 = NULL;
    } else {
        g_1644360 = new Unk_DependentNode[count];
        for (I32 i = 0; i < count; ++i) {
            g_1644360[i].m_hProcess = NULL;
            g_1644360[i].m_pid = 0;
        }
        for (I64 i = 0; i != count; ++i) {
            g_1644360[i].m_pNext = i < count - 1 ? &g_1644360[i + 1] : NULL;
            if (i > 0)
                g_1644360[i].m_ppPrev = &g_1644360[i - 1].m_pNext;
        }
        g_1644360[0].m_ppPrev = &g_1644360;
    }
    Unk_SpinLockRelease(&g_16442f0.m_word);
}

// @func 0x0079e9c0
// Frees the dependent-node pool (the head pointer is left as it is).
void sub_079e9c0()
{
    Unk_SpinLockAcquire(&g_16442f0.m_word);
    if (g_1644360 != NULL)
        delete[] g_1644360;
    Unk_SpinLockRelease(&g_16442f0.m_word);
}

// @func 0x0079ea40
// Name of a level status (a switch: 0x14db9e0 is its compiler lookup table, 15 entries).
const char* sub_079ea40(U32 state)
{
    switch (state) {
    case 0:  return "Empty";
    case 1:  return "Loading";
    case 2:  return "WaitingForLevelSoundBanks";
    case 3:  return "DoingLogin";
    case 4:  return "LoadSoundBanks";
    case 5:  return "WaitForSoundBanks";
    case 6:  return "WaitForActors";
    case 7:  return "Loaded";
    case 8:  return "LoadedDisplay";
    case 9:  return "Unloading";
    case 10: return "UnloadingWaiting";
    case 11: return "Unloaded";
    case 12: return "StalledByReplay";
    case 13: return "Error";
    case 14: return "Invalid";
    }
    return "unknown status";
}

// @func 0x0079ea60
// Static initialiser of the node pool lock g_16442f0 (pointer slot 0x1554f30).
void sub_079ea60()
{
    // Lock constructor: the word is cleared with xchg, without the release fence.
    __sync_lock_test_and_set(&g_16442f0.m_word, (int64_t)0);
    g_16442f0.field_10 = 0;
}


#include "unk/ndlib-water.h"
struct Unk_MaterialTable;
struct Unk_MaterialTableCopy;
struct Unk_HavokProtoCollection;
struct Unk_HavokBackgroundData;
struct Unk_CollisionRes;
struct Unk_MeshRes;
struct Unk_T1292Geometry;
struct Unk_GeometryDesc;
struct Unk_GeoBuildArgs;
struct Unk_FeatureDb;
struct Unk_FeatureDbMgr;
struct Unk_CubemapSet;
struct Unk_CubemapSetData;
struct Unk_GfxDevice;
struct Unk_MeshAoInfo;
void sub_0afdd20(Unk_MaterialTableCopy*,const Unk_MaterialTableCopy*);
void sub_0afdd40(Unk_MaterialTable*,void*);
void sub_0afeeb0(Unk_MaterialTable*,const Unk_MaterialTableCopy*);
void LoginMesh(Unk_MeshRes*,void*,const char*);
void LoginCollision(Unk_CollisionRes*,const char*);
bool sub_08f7820(Unk_HavokProtoCollection*,U32,const char*);
void HavokLoginLevel(Level*,Unk_HavokBackgroundData*);
void sub_0afab80(Unk_T1292Geometry*);
void sub_0afabb0(Unk_T1292Geometry*,Unk_GeometryDesc*,Unk_GeoBuildArgs*,const char*,U8*);
void CreateGeometry(Unk_Background*,Unk_GeometryDesc*,Unk_GeoBuildArgs*,const char*,U8*);
void sub_06e7300(Unk_FeatureDbMgr*,Level*,Unk_FeatureDb*);
void* sub_0b3a610();
void sub_09f43f0(Unk_GfxDevice*,Unk_MeshAoInfo*,const char*);
void sub_0a9af20(Unk_Background*);
void sub_0ac6890(Unk_CubemapSet*,Unk_GfxDevice*,Unk_CubemapSetData*);
extern U8 g_14f56b8[];
void makeProxy773(void*,Unk_Background*) __asm__("_ZN24BgGeometryPrimitiveProxyC2EP14Unk_Background");
template<class T> static T& at773(void* p,int n) {return *(T*)((U8*)p+n);}
static void count773(Unk_Package* pkg) {
    if (pkg->field_030) ++at773<U16>(pkg->field_030,4);
}
static U32 reverse773(U32 bits) {
    U32 result=0;
    for (int i=0;i<32;++i) {
        result=(result<<1)|(bits&1);
        bits>>=1;
    }
    return result;
}

// @func 0x0079c1a0
bool LoginResItem(Level* level,I32 type,void* package,void** item) {
    auto r=R(level);
    if (r->m_flags&0x80) return false;
    auto pkg=(Unk_Package*)package;
    auto name=pkg->field_040;
    void* data=item+4;
    auto tag=at773<U32>(item,0x18);
    switch (type) {
    case 1:
        if (!r->field_180) at773<void*>(r,0x180)=sub_0c81090(32,16);
        sub_0afdd20((Unk_MaterialTableCopy*)r->field_180,(Unk_MaterialTableCopy*)data);
        break;
    case 4: sub_079cdd0(level); break;
    case 6: {
        RECON_ASSERT(r->field_188,"m_pFgGeometry",s_file,"LoginResItem",0x7e2);
        LoginMesh((Unk_MeshRes*)item,r->field_188,name);
        auto art=pkg->sub_0a5c560(0x9d7ce4fe);
        if (art) {
            char query[256];
            auto mesh=(const char*)*item;
            if (strcmp(mesh,"geo")==0) snprintf(query,sizeof(query),"mesh.collision");
            else snprintf(query,sizeof(query),"mesh.collision.%s",mesh);
            auto table=at773<void*>(art,0x30);
            auto collision=sub_0a5c9e0(at773<void*>(table,16),0x82336813,StringToStringId(query,false));
            if (collision && !strcmp(at773<char*>(collision,0),query)) {
                sub_08f7820((Unk_HavokProtoCollection*)collision,at773<U32>(item,40),(const char*)art->field_00);
                LoginCollision((Unk_CollisionRes*)collision,name);
            }
        }
        count773(pkg);
        break;
    }
    case 8:
        if (at773<U32>(data,0)>=0x1007) {
            sub_08f7820((Unk_HavokProtoCollection*)item,at773<U32>(item,0x60),name);
            LoginCollision((Unk_CollisionRes*)item,name);
        }
        count773(pkg);
        break;
    case 12: r->m_pSpawners=(Unk_EntitySpawnerGroup*)data; break;
    case 14:
        sub_07ff230(data,level);
        r->m_pRegions=(Unk_LevelRegions*)data;
        r->field_1a8=sub_07ff2b0(level);
        r->m_type|=8;
        break;
    case 17:
        for (U32 i=0;i<at773<U32>(data,0);++i) {
            auto spline=(U8*)data+8+i*0x58;
            auto& bits=at773<U32>(spline,0x14);
            bits=reverse773(bits);
            sub_0782330(&g_1643670,(const Unk_CatmullRomData*)spline,level);
        }
        break;
    case 19:
        sub_079cdd0(level);
        at773<void*>(r->m_pBackground,0xd8)=data;
        break;
    case 20: case 21: {
        if (!r->m_pMaterialTable) {
            auto p=sub_0c81090(0x30,16);
            at773<U8>(p,0)=0;
            at773<U16>(p,2)=0;
            memset((U8*)p+8,0,24);
            r->m_pMaterialTable=p;
        }
        auto t=(Unk_MaterialTable*)r->m_pMaterialTable;
        if (type==20) sub_0afdd40(t,data);
        else sub_0afeeb0(t,(Unk_MaterialTableCopy*)data);
        break;
    }
    case 22: case 23:
        sub_0c84610(6);
        sub_0c84a70("ERROR: Found %s with unsupported %s. Name = %s\n",r->m_type==2?"actor":"level",
                    type==22?"sphere tree node":"PM format version 1",r->m_name);
        if (type==23) RECON_ASSERT(false,"0",s_file,"LoginResItem",0x77b);
        break;
    case 24: case 25: case 50:
        RECON_ASSERTF(false,"false",s_file,"LoginResItem",type==24?0x780:type==25?0x7a2:0x7a8,
                      "%s",type==24?"JSON loading no longer supported":"JSON loading is no longer supported");
        break;
    case 26: {
        auto geo=(Unk_GeometryDesc*)data;
        auto args=(Unk_GeoBuildArgs*)r->m_pMaterialTable;
        if (r->m_type==2) {
            RECON_ASSERT(at773<U32>(data,4)&1,"pGeo->IsForeground()",s_file,"LoginResItem",0x78a);
            auto fg=(Unk_T1292Geometry*)sub_0c81090(64,16);
            sub_0afab80(fg);
            r->field_188=fg;
            sub_0afabb0(fg,geo,args,r->m_name,(U8*)pkg);
        } else {
            RECON_ASSERT(!(at773<U32>(data,4)&1),"!pGeo->IsForeground()",s_file,"LoginResItem",0x790);
            sub_079cdd0(level);
            static U8 fallback[48];
            if (!args) {
                at773<U16>(fallback,2)=0;
                at773<void*>(fallback,16)=nullptr;
                args=(Unk_GeoBuildArgs*)fallback;
            }
            CreateGeometry(r->m_pBackground,geo,args,r->m_name,(U8*)pkg);
        }
        break;
    }
    case 31: r->field_190=data; break;
    case 32: {
        auto p=(float*)data;
        r->m_origin.m=_mm_setr_ps(p[0],p[1],p[2],p[1]);
        if (r->m_pBackground) BgSetPos(r->m_pBackground,r->m_origin);
        break;
    }
    case 33:
        sub_079cdd0(level);
        if (at773<U32>(data,0)==9 && at773<U32>(data,20))
            at773<void*>(r->m_pBackground,0xf8)=data;
        break;
    case 34: LoginNavMesh(level,(Unk_NavMesh*)item); break;
    case 36: sub_06e7300((Unk_FeatureDbMgr*)g_161f5d8,level,(Unk_FeatureDb*)data); break;
    case 37: g_waterMgr.sub_0c184d0((Unk_WaterPack*)data,(Unk_WaterLevelRes*)level); break;
    case 39:
        switch (tag) {
        case 0x832e8c69: r->field_32c=*(I32*)data; break;
        case 0xbb5ee805: r->field_328=*(I32*)data; break;
        case 0xc8a23241: at773<I32>(r,0x330)=*(I32*)data; break;
        case 0xd9cde4e3: r->m_maxCovers=*(I32*)data; break;
        default: return false;
        }
        break;
    case 40:
        if (tag!=0x7c920de0) return false;
        at773<U32>(r,0x460)=*(U32*)data;
        break;
    case 41:
        if (tag!=0xe1cd992d) return false;
        at773<void*>(r,0x320)=data;
        break;
    case 44: HavokLoginLevel(level,(Unk_HavokBackgroundData*)data); break;
    case 46: r->field_464=*(U32*)data; break;
    case 47: case 48: case 60: case 61: {
        auto dest=(U8*)r+(type==47 || type==60?0x130:0x150);
        if (type<60) memset(dest,0,32);
        memcpy(dest,data,type<60?8:32);
        break;
    }
    case 49: r->field_338=(U64)data; break;
    case 55: sub_09f43f0((Unk_GfxDevice*)sub_0b3a610(),(Unk_MeshAoInfo*)data,name); break;
    case 58: r->field_464=*(U32*)data; at773<U32>(r,0x1b8)=at773<U32>(data,4); break;
    case 59:
        RECON_ASSERT(r->m_pBackground,"m_pBackground",s_file,"LoginResItem",0x8e6);
        sub_0a9af20(r->m_pBackground);
        sub_0ac6890(at773<Unk_CubemapSet*>(r->m_pBackground,0xe0),(Unk_GfxDevice*)sub_0b3a610(),(Unk_CubemapSetData*)data);
        break;
    case 63: {
        sub_079cdd0(level);
        RECON_ASSERT(r->m_pBackground,"m_pBackground",s_file,"LoginResItem",0x8f1);
        auto proxy=::operator new(16);
        makeProxy773(proxy,r->m_pBackground);
        at773<void*>(data,8)=proxy;
        at773<void*>(data,0)=g_14f56b8+16;
        RECON_ASSERT(at773<void*>(data,0x40) && at773<void*>(data,0x30),"pKdTree->GetRootNode()",s_file,"LoginResItem",0x8f9);
        at773<void*>(r->m_pBackground,0x150)=data;
        break;
    }
    case 13: case 27: case 28: case 29: case 30: case 35: break;
    default: return false;
    }
    return true;
}
struct Unk_ScopedLevelMemAlloc {
    Unk_ScopedLevelMemAlloc(Unk_Package*,const char*,int,const char*);
    ~Unk_ScopedLevelMemAlloc();
    alignas(16) U8 storage[0x80];
};
struct Unk_LutTableMgr;
class ModulePool {public: bool sub_08c2f90(U32) const;};
bool sub_0b22480(Unk_LutTableMgr*,const char*);
bool sub_0b225d0(Unk_LutTableMgr*,const char*);
void* sub_0935750(U32);
bool sub_09b2010(I64);
I64 GetCurrentFrameNumber();
extern const char* g_1519620[];
extern void* g_1644c70;
static int readyState773(LevelRaw* r) {
    return r->m_type==2?7:7+((r->m_flags>>2)&1);
}
static int nextState773(LevelRaw* r) {
    return r->m_type!=2 && r->m_pDef->m_numActors?6:readyState773(r);
}
static void unload773(Level* level) {
    auto r=R(level);
    r->m_flags&=~2;
    r->m_unloadFrame=FrameNumber();
    r->field_468=0;
    r->m_flags&=~4;
    sub_07a3590(Unk_GetLevelMgr(),level);
    auto game=g_1524a70.field_00;
    (*(void(***)(void*,Level*))game)[0xe0/8](game,level);
    r->m_state=9;
}
static bool actors773(LevelDef* def) {
    auto hook=g_1644c70;
    if (hook) (*(void(***)(void*))hook)[3](hook);
    for (int i=0;i<def->m_numActors;++i) {
        auto id=def->m_actorIds[i];
        if (hook) (*(void(***)(void*,U32*))hook)[4](hook,&id);
        auto actor=sub_07a3290(Unk_GetLevelMgr(),id);
        if (!actor || U32(R(actor)->m_state)>13 || !(0x2180u>>R(actor)->m_state&1)) return false;
    }
    return !hook || (*(bool(***)(void*))hook)[5](hook);
}
static void bank773(LevelRaw* r,const char* name) {
    auto bank=sub_0723d50(g_1622210,name);
    if (bank) ((void**)*r->m_hBackgroundData)[r->m_bgDataCount++]=bank;
}
static void loadBanks773(Level* level) {
    auto r=R(level);
    if (at773<U8>(g_1524a70.field_00,0x2f98) && (r->m_bits150[0]&(1ull<<50))) r->m_bits150[0]|=2;
    if (!sub_079a550(level)) return;
    if (auto table=(U8*)r->field_338)
        for (I32 i=0;i<*(I32*)table && r->m_bgDataCount<256;++i)
            bank773(r,at773<const char*>(table,8+i*8));
    for (int pass=0;pass<2;++pass) {
        auto bits=pass?r->m_bits130:r->m_bits150;
        for (int i=0;i<73 && r->m_bgDataCount<256;++i) {
            if (!(bits[i>>6]>>(i&63)&1)) continue;
            char name[256];
            snprintf(name,sizeof(name),pass?"pat-%s":"pat-%s-floor",g_1519620[i]);
            bank773(r,name);
        }
    }
    auto materials=r->m_pMaterialTable;
    if (materials) for (int i=0;i<at773<U16>(materials,2) && r->m_bgDataCount<256;++i) {
        auto mat=at773<void*>(at773<void*>(materials,8),40*i);
        auto info=sub_0935750(at773<U32>(mat,0x68));
        if (!info) continue;
        auto name=at773<const char*>(info,16);
        bank773(r,name?name:at773<const char*>(info,24));
    }
}
static bool banksReady773(LevelRaw* r) {
    auto arm=(Unk_1622210*)g_1622210;
    if (!sub_07077d0(arm)) return true;
    for (I32 i=r->m_numSoundBanks;i<r->m_bgDataCount;++i) {
        auto ticket=((U64*)*r->m_hBackgroundData)[i];
        if (!ticket) continue;
        Info729 status;
        sub_0723da0(arm,&status,ticket);
        if (status.status-3<2) {
            void* busy=nullptr;
            U32 size;
            sub_0724880(arm,&busy,&size);
            return busy!=nullptr;
        }
    }
    return true;
}
static void packages773(Level* level) {
    auto r=R(level);
    auto def=r->m_pDef;
    bool ready=true,error=false;
    for (I32 i=0;i<r->m_numPackages;++i) {
        auto p=PkgGet(r->m_packages[i]);
        if (p && p->m_status) {
            if (p->m_status!=11) ready=false;
        } else if (def && i<def->m_numPackages && !strncmp(def->m_packages[i],"texturedict1",12)) {
            r->m_packageFlags[i]=1;
        } else {
            sub_0c84610(6);
            sub_0c84a70("Level '%s' could not load package '%s'!\n",r->m_name,p?p->field_040:"unknown");
            ready=false;
            error=true;
        }
    }
    if (!error && (r->m_flags&0x80)) {
        auto seq=r->m_pCutsceneSequence;
        RECON_ASSERT(seq,"m_pCutsceneSequence",s_file,"InternalUpdate",0x48d);
        for (U32 i=0;i<r->m_numCutscenePackages;++i) {
            auto pkg=PkgGet(r->m_cutscenePackages[i]);
            if (pkg && pkg->m_status==11) continue;
            ready=false;
            if (pkg && pkg->m_status) continue;
            auto name=seq->m_cutscenes[i].m_name;
            sub_0c84610(3);
            sub_0c84640("!!! Error loading cutscene '%s' !!!\n",name);
            sub_0c84610(6);
            sub_0c84a70("!!! Error loading cutscene '%s' !!!\n",name);
            error=true;
        }
    }
    bool complete=ready;
    if (!error && def) {
        complete=sub_07a4d30(def) && ready;
        if (complete) {
            for (int i=0;i<def->m_numParticleModules;++i) {
                auto id=def->m_particleModules[i];
                if (id && !((ModulePool*)(g_16970f0+0x48))->sub_08c2f90(id)) {
                    complete=false;
                    break;
                }
            }
            for (int i=0;i<def->m_numLutTables;++i) {
                auto lut=def->m_lutTables[i];
                auto mgr=(Unk_LutTableMgr*)g_1961b70;
                if (!sub_0b22480(mgr,lut) && !sub_0b225d0(mgr,lut)) {
                    complete=false;
                    break;
                }
            }
        }
    }
    if (!complete) {
        if (ready) sub_0797dd0(level,13);
        return;
    }
    for (int i=0;i<r->m_numPackages;++i) if (r->m_packageFlags[i]) {
        --r->m_numPackages;
        for (int j=i;j<r->m_numPackages;++j) {
            r->m_packageFlags[j]=r->m_packageFlags[j+1];
            r->m_packages[j]=r->m_packages[j+1];
        }
    }
    r->m_loginStep=0;
    at773<U32>(r,0x128)=FrameNumber();
    at773<float>(r,0x45c)=0;
    sub_0797dd0(level,FinishedLoadingLevelSoundBanks(level)?3:2);
}
static float elapsed773(U64 start) {
    auto delta=__rdtsc()-start;
    return float(delta/g_153d958)+float(delta%g_153d958)/float(g_153d958);
}

// @func 0x0079a6f0
void InternalUpdate(float timeLimit,Level* level) {
    auto r=R(level);
    switch (r->m_state) {
    case 0: case 13:
        if (r->m_hBackgroundData) {
            FreeBackgroundData(Unk_GetLevelMgr(),r->m_hBackgroundData);
            r->m_hBackgroundData=nullptr;
        }
        break;
    case 1: packages773(level); break;
    case 2:
        if (FinishedLoadingLevelSoundBanks(level)) r->m_state=3;
        break;
    case 3: {
        U64 start=__rdtsc();
        Unk_ScopedLevelMemAlloc alloc(PkgGet(r->m_packages[0]),"",0,"");
        do {
            if (sub_079b720(level)) {
                at773<float>(r,0x45c)+=elapsed773(start);
                if (r->m_pDef) sub_07a4d80(r->m_pDef,2,true);
                sub_0797dd0(level,sub_079a550(level)?4:nextState773(r));
                break;
            }
        } while (timeLimit>elapsed773(start));
        at773<float>(r,0x45c)+=elapsed773(start);
        break;
    }
    case 4: loadBanks773(level); r->m_state=5; break;
    case 5:
        if (!banksReady773(r)) break;
        if (r->m_flags&0x40) unload773(level);
        else sub_0797dd0(level,nextState773(r));
        break;
    case 6:
        if (r->m_flags&0x40) unload773(level);
        else if (actors773(r->m_pDef)) sub_0797dd0(level,readyState773(r));
        break;
    case 7: case 8:
        sub_079a0c0(level);
        if (r->m_flags&0x40) unload773(level);
        else if (r->m_state==7 && (r->m_flags&4)) sub_0797dd0(level,8);
        else if (r->m_state==8 && !(r->m_flags&4)) sub_0797dd0(level,7);
        break;
    case 9:
        sub_079bb80(level);
        at773<I64>(r,0x470)=GetCurrentFrameNumber()+1;
        r->m_state=10;
        break;
    case 10: {
        auto frame=at773<I64>(r,0x470);
        if (sub_09b2010(frame) && at773<I64>(g_1524a70.field_18,40)>frame+2) {
            sub_079bd80(level);
            r->m_state=11;
        }
        break;
    }
    case 11:
        r->m_state=0;
        sub_079f650(Unk_GetLevelMgr(),level);
        r->m_flags&=~0x40;
        break;
    case 12: sub_0797dd0(level,readyState773(r)); break;
    default: RECON_ASSERTF(false,"false",s_file,"InternalUpdate",0x64b,"Unknown level status %d!",r->m_state);
    }
}
