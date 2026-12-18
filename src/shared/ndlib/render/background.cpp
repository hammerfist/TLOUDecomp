// shared/src/ndlib/render/background.cpp (TU 1234, 0xa9a9e0..0xa9cdc5, 45 functions).
// Reconstruction by render-10.  Path from the assert file string at 0x116a9fc
// (unique-cpp-path-string).
//
// The background of a level (Unk_Background, unk/render.h): its initialiser and login steps,
// the geometry wrappers around Unk_BgGeometry (bg-geometry.cpp), the cubemap set, the
// game -> render frame copy, visibility, the render transform and the draw submission.  The
// background manager (g_179fe00) queues adds and removes under a spin lock and publishes them
// to the renderer under its writer lock (UpdateBackgroundsForRendering).  BgGeometryPrimitiveProxy
// exposes the geometry's mesh instances (bounds, names, ray tests) through a 16-slot vtable.
//
// Inline header code seen here: GetMeshInstance (ndlib/render/ngen/geo-group.h line 0x8d),
// GetSubMeshInstance (ndlib/render/ngen/mesh.h line 0x4d1), the IsRenderFrameJob flag selection
// of background.h, the unk/memory.h spin lock, and a writer lock on the manager's +0x190 word.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>                 // _FSin
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_c6acc0_out, sub_0c6acc0
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release (Thread::SleepMs)
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // g_179fe00, sub_0a693f0
#include "unk/ndlib-io.h"         // Unk_Package::sub_0a5c5d0
#include "unk/camera.h"           // g_181a770

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/background.cpp";

// @func 0x00a9a9e0 sym=_ZL11sub_0a9a9e0PcmPKcz
// @func 0x00a9aaa0 sym=_ZL11sub_0a9aaa0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a9a9e0, sub_0a9aaa0)

// ---------------------------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------------------------

// ndjob::IsRenderFrameJob() [N assert text].
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// INFERRED: background.h accessor: the render copy of the flags inside a render-frame job,
// the game copy otherwise [V 0xa9b8a4..0xa9b8c0].  Written through IsRenderFrameJob(): the
// original selects with two cmovs (sign test, then the call result) [V 0xa9b9a2..0xa9b9be].
static inline const Unk_BgFlags* GetFlags(const Unk_Background* pBg)
{
    return IsRenderFrameJob() ? &pBg->m_120 : &pBg->m_11c;
}

static inline uint16_t FlagBits(const Unk_BgFlags* pFlags)
{
    return *(const uint16_t*)pFlags;
}

// Writer side of the manager's reader/writer word (+0x190): spin until 0 -> top bit, no pause
// [V 0xa9b5d0]; released like the spin lock (sfence; xchg 0).
static inline void WriteLock(volatile int64_t* p)
{
    while (!__sync_bool_compare_and_swap(p, (int64_t)0, (int64_t)0x8000000000000000ULL)) {
    }
    __builtin_ia32_lfence();
}
static inline void WriteUnlock(volatile int64_t* p)
{
    Unk_SpinLockRelease(p);
}

// World position -> background space: v = p - pos, then rotation by the conjugate of rot
// (v + 2 * (w * c + c x q) with c = v x q) [V 0xa9b0f9..0xa9b16a, same sequence at 0xa9c8df
// and 0xa9ca65].  INFERRED: an inline Locator untransform.
static inline __m128 ToBackgroundSpace(__m128 p, const Unk_Background* pBg)
{
    __m128 q = UnkR_Load(pBg->m_0c0);
    __m128 v = _mm_sub_ps(p, UnkR_Load(pBg->m_0b0));
    __m128 t = _mm_sub_ps(_mm_mul_ps(v, _mm_permute_ps(q, 9)), _mm_mul_ps(q, _mm_permute_ps(v, 9)));
    __m128 c = _mm_permute_ps(t, 9);
    __m128 u = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(q, t), 9), _mm_mul_ps(q, _mm_permute_ps(c, 9)));
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), c), _mm_permute_ps(u, 9));
    r = _mm_add_ps(r, r);
    return _mm_add_ps(v, r);
}

// GetMeshInstance (inline, ndlib/render/ngen/geo-group.h) [N function string].
static inline const Unk_NgenMesh* GetMeshInstance(const Unk_GeoMeshInstGroup* g, int32_t iMeshInstance)
{
    RECON_ASSERTF(iMeshInstance < g->m_08, "iMeshInstance < m_numMeshInstances",
                  ".\\ndlib/render/ngen/geo-group.h", "GetMeshInstance", 0x8d,
                  "Requesting mesh instance %d, but only %d instances in geo group!", iMeshInstance,
                  g->m_08);
    return g->m_10[iMeshInstance];
}

// Unk_NgenMesh members this TU touches but unk/render.h does not declare (inside its padding):
// +0x10 rows passed to sub_0b75930, +0x150 m_numSubMeshInstances [N assert], +0x158 sub-mesh
// instances (0x390 bytes each).  +0xc8 is read as a byte (bit 3) although the header declares
// m_c8 as a pointer [V 0xa9bb34].  UNRESOLVED: the real member types.
static inline const uint8_t* MeshBytes(const Unk_NgenMesh* m) { return (const uint8_t*)m; }
static inline int32_t NumSubMeshInstances(const Unk_NgenMesh* m)
{
    return *(const int32_t*)(MeshBytes(m) + 0x150);
}

// GetSubMeshInstance (inline, ndlib/render/ngen/mesh.h) [N function string].
static inline const uint8_t* GetSubMeshInstance(const Unk_NgenMesh* m, int32_t iSubMesh)
{
    RECON_ASSERT(iSubMesh < NumSubMeshInstances(m), "iSubMesh < m_numSubMeshInstances",
                 ".\\ndlib/render/ngen/mesh.h", "GetSubMeshInstance", 0x4d1);
    return *(const uint8_t* const*)(MeshBytes(m) + 0x158) + (int64_t)iSubMesh * 0x390;
}

// ---------------------------------------------------------------------------------------------
// Unk_Background
// ---------------------------------------------------------------------------------------------

// @func 0x00a9abc0
// Initialiser (called by AllocateBackground and sub_0aa00e0): identity transforms, identity
// rotations, cleared pointers and flags, slot 0xfacebeef.
void sub_0a9abc0(Unk_Background* pBg)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 ident = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    UnkR_Store(pBg->m_090, zero);
    UnkR_Store(pBg->m_0a0, ident);
    UnkR_Store(pBg->m_0b0, zero);
    UnkR_Store(pBg->m_0c0, ident);
    const Unk_BgFlags noFlags = {};
    pBg->m_11c = noFlags;
    pBg->m_120 = noFlags;
    pBg->m_150 = 0;
    pBg->m_0d0 = NULL;
    pBg->m_0d8 = NULL;
    pBg->m_0e0 = NULL;
    pBg->m_pBgGeometry = NULL;
    pBg->m_0f8 = NULL;
    pBg->m_100 = 0;
    pBg->m_108 = NULL;
    pBg->m_110 = NULL;
    for (int i = 0; i < 2; ++i) {
        Unk_Vec4f* rows = i == 0 ? pBg->m_000 : pBg->m_040;
        UnkR_Store(rows[0], _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
        UnkR_Store(rows[1], _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        UnkR_Store(rows[2], _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        UnkR_Store(rows[3], ident);
    }
    pBg->m_080 = true;
    pBg->m_118 = 0xfacebeef;
    pBg->m_130 = 0;
    pBg->m_128 = 0;
    pBg->m_148 = 0;
}

// @func 0x00a9acb0
// Allocates (0x68 bytes, alignment 0x10) and initialises the Unk_BgGeometry.
void sub_0a9acb0(Unk_Background* pBg)
{
    Unk_BgGeometry* pGeo = (Unk_BgGeometry*)sub_0c81090(0x68, 0x10);
    sub_0b03090(pGeo);
    pBg->m_pBgGeometry = pGeo;
}

// @func 0x00a9ace0
// Login setup (LoginStep): id, name, material table, level and the flags from the level's
// flag word.
void sub_0a9ace0(Unk_Background* pBg, uint32_t id, const char* name, void* pMatTable, void* pLevel,
                 const uint32_t* pFlags)
{
    pBg->m_100 = id;
    pBg->m_108 = name;
    pBg->m_0d0 = pMatTable;
    pBg->m_11c.m_b1 = 0;
    pBg->m_110 = pLevel;
    pBg->m_11c.m_b7 = (*pFlags & 1) ? true : strstr(name, "-wide") != NULL;
    pBg->m_11c.m_b8 = (*pFlags >> 5) & 1;
    pBg->m_11c.m_b4 = (*pFlags >> 6) & 1;
    pBg->m_11c.m_b5 = (*pFlags & 0x80) != 0;   // masked test: 16-bit load [V 0xa9ad86]
}

// @func 0x00a9adb0
void CreateGeometry(Unk_Background* pBg, Unk_GeometryDesc* pSource, Unk_GeoBuildArgs* pArgs,
                    const char* name, uint8_t* pPackage)
{
    RECON_ASSERT(pBg->m_pBgGeometry, "m_pBgGeometry", s_file, "CreateGeometry", 0x51);
    sub_0b030d0(pBg->m_pBgGeometry, pSource, pArgs, name, pPackage);
}

// @func 0x00a9ae40
void LoginInstances(Unk_Background* pBg)
{
    RECON_ASSERT(pBg->m_pBgGeometry, "m_pBgGeometry", s_file, "LoginInstances", 0x57);
    sub_0b03860(pBg->m_pBgGeometry, pBg);
}

// @func 0x00a9aea0
bool HasCreatedGeometry(Unk_Background* pBg)
{
    RECON_ASSERT(pBg->m_pBgGeometry, "m_pBgGeometry", s_file, "HasCreatedGeometry", 0x5d);
    return sub_0b03820(pBg->m_pBgGeometry);
}

// @func 0x00a9af00
// Frees the TEMP pages of the geometry's level package, if any (Login).
void sub_0a9af00(Unk_Background* pBg)
{
    Unk_Package* pPkg = (Unk_Package*)pBg->m_pBgGeometry->m_58;
    if (pPkg != NULL)
        pPkg->sub_0a5c5d0();
}

// @func 0x00a9af20
// Creates the cubemap set once (0x60b0 bytes, alignment 0x10).  INFERRED: an inline constructor
// of Unk_CubemapSet: count 0, every entry's constant buffer NULL, +0x6008 = 1.0f, +0x6010..+0x6087
// and +0x6098..+0x60af cleared (+0x6088..+0x6097 untouched) [V 0xa9af42..0xa9afa2].
void sub_0a9af20(Unk_Background* pBg)
{
    if (pBg->m_0e0 != NULL)
        return;
    Unk_CubemapSet* pSet = (Unk_CubemapSet*)sub_0c81090(0x60b0, 0x10);
    pSet->m_numCubemaps = 0;
    for (int i = 0; i < 0x400; ++i)
        pSet->m_entries[i].m_cb = NULL;
    // unk/render.h declares m_6008 as uint32_t; the store is the bit pattern of 1.0f.
    *(float*)&pSet->m_6008 = 1.0f;
    memset((uint8_t*)pSet + 0x6098, 0, 0x18);   // +0x60a8 lies beyond the declared struct
    memset((uint8_t*)pSet + 0x6010, 0, 0x6088 - 0x6010);
    pBg->m_0e0 = pSet;
}

// @func 0x00a9afc0
// Shuts the cubemap set down and deletes it (LogoutResItem).
void sub_0a9afc0(Unk_Background* pBg)
{
    if (pBg->m_0e0 != NULL) {
        sub_0ac6830(pBg->m_0e0);
        delete pBg->m_0e0;
        pBg->m_0e0 = NULL;
    }
}

// @func 0x00a9b000
// Copies the game-frame flags and locator to the render frame (also inlined in
// UpdateBackgroundsForRendering; this out-of-line copy has no caller).
void sub_0a9b000(Unk_Background* pBg)
{
    pBg->m_120 = pBg->m_11c;
    pBg->m_0b0 = pBg->m_090;
    pBg->m_0c0 = pBg->m_0a0;
}

// @func 0x00a9b030
// Render-frame visibility of the background (BeginFrame).  The probe position comes from
// sub_0adc2b0 (vis-probe.cpp), which receives the second argument twice; the third argument is
// not read [V 0xa9b09b].  Debug switches of g_1526120: +0x71 / +0x75 freeze the result
// (flags m_b11..m_b13), +0x77 / +0xad force it to 0.
void SetupVisibility(Unk_Background* pBg, void* pA, void* pUnused, const void* pC)
{
    (void)pUnused;
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "SetupVisibility", 0x8b);
    Unk_VisProbeParams params;
    sub_0adc2b0(&params, pA, pA, pC);
    const bool freeze = g_1526120[0x71] || g_1526120[0x75];
    const bool saveFrozen = freeze && !pBg->m_120.m_b11;
    if (!freeze && pBg->m_120.m_b11)
        pBg->m_120.m_b11 = 0;
    // INFERRED: the first 16 bytes of the parameter block are the probe position.
    Unk_Vec4f local;
    UnkR_Store(local, ToBackgroundSpace(UnkR_Load(*(const Unk_Vec4f*)params.m_00), pBg));
    bool result;
    if (g_1526120[0xad] || g_1526120[0x77])
        result = false;
    else if (pBg->m_120.m_b11)
        result = pBg->m_120.m_b12;
    else
        result = !sub_0ae1b00(pBg->m_0f8, &local);
    pBg->m_120.m_b9 = result;
    pBg->m_120.m_b10 = 1;
    if (saveFrozen) {
        pBg->m_120.m_b11 = 1;
        pBg->m_120.m_b12 = result;
        pBg->m_120.m_b13 = 1;
    }
}

// ---------------------------------------------------------------------------------------------
// Background manager
// ---------------------------------------------------------------------------------------------

// @func 0x00a9b1f0
// Queues an add.  When the background has a light table, an array of as many U32 as its five
// 24-bit counts add up to is allocated with new[] (NULL when the sum is 0).
void AddBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg)
{
    Unk_SpinLockAcquire(&pMgr->m_630);
    RECON_ASSERT(pMgr->m_numPendingBackgrounds < 0x30, "m_numPendingBackgrounds < kMaxBackgrounds",
                 s_file, "AddBackground", 0xb9);
    uint32_t* pArray = NULL;
    Unk_BgLightTable* pTable = pBg->m_0d8;
    if (pTable != NULL) {
        uint32_t count = pTable->m_10 + pTable->m_14 + pTable->m_18 + pTable->m_1c + pTable->m_20;
        if (count != 0)
            pArray = new uint32_t[count];
    }
    Unk_BgPending& e = pMgr->m_pending[pMgr->m_numPendingBackgrounds];
    e.m_bg = pBg;
    e.m_08 = pArray;
    e.m_add = true;
    ++pMgr->m_numPendingBackgrounds;
    Unk_SpinLockRelease(&pMgr->m_630);
}

// @func 0x00a9b330
// Queues a removal, then calls sub_0a693f0 (dynamic-light-game-interface.cpp) under the lock.
void RemoveBackground(Unk_BackgroundMgr* pMgr, Unk_Background* pBg)
{
    Unk_SpinLockAcquire(&pMgr->m_630);
    RECON_ASSERT(pMgr->m_numPendingBackgrounds < 0x30, "m_numPendingBackgrounds < kMaxBackgrounds",
                 s_file, "RemoveBackground", 0xc8);
    Unk_BgPending& e = pMgr->m_pending[pMgr->m_numPendingBackgrounds];
    e.m_bg = pBg;
    e.m_08 = NULL;
    e.m_add = false;
    ++pMgr->m_numPendingBackgrounds;
    sub_0a693f0();
    Unk_SpinLockRelease(&pMgr->m_630);
}

// @func 0x00a9b420
// Copies the published list of pSrc into pDst and clears pDst's queue (BeginFrame).  Both
// managers are held with the writer lock and the spin lock (source first).
void sub_0a9b420(Unk_BackgroundMgr* pDst, Unk_BackgroundMgr* pSrc)
{
    WriteLock(&pSrc->m_190);
    Unk_SpinLockAcquire(&pSrc->m_630);
    WriteLock(&pDst->m_190);
    Unk_SpinLockAcquire(&pDst->m_630);
    pDst->m_numBackgrounds = pSrc->m_numBackgrounds;
    pDst->m_numPendingBackgrounds = 0;
    memcpy(pDst->m_bgs, pSrc->m_bgs, sizeof(pDst->m_bgs));
    memset(pDst->m_pending, 0, sizeof(pDst->m_pending));
    Unk_SpinLockRelease(&pDst->m_630);
    WriteUnlock(&pDst->m_190);
    Unk_SpinLockRelease(&pSrc->m_630);
    WriteUnlock(&pSrc->m_190);
}

// @func 0x00a9b5a0
// Applies the queued adds and removes (lights registered with / removed from the light object at
// g_179fe00 + 0x650), compacts the list, renumbers the slots (+0x118) and copies every
// background's game-frame state to the render frame.
void UpdateBackgroundsForRendering(Unk_BackgroundMgr* pMgr)
{
    WriteLock(&pMgr->m_190);
    Unk_SpinLockAcquire(&pMgr->m_630);
    for (uint32_t i = 0; i < pMgr->m_numPendingBackgrounds; ++i) {
        Unk_BgPending& e = pMgr->m_pending[i];
        Unk_Background* pBackground = e.m_bg;
        const bool add = e.m_add;
        e.m_bg = NULL;
        RECON_ASSERT(pBackground, "pBackground", s_file, "UpdateBackgroundsForRendering", 0xf0);
        if (add) {
            pMgr->m_bgs[pMgr->m_numBackgrounds] = pBackground;
            pMgr->m_bgs[pMgr->m_numBackgrounds]->m_118 = pMgr->m_numBackgrounds;
            if (pBackground->m_0d8 != NULL) {
                uint32_t value = 0x2a;   // UNRESOLVED: role of the last argument
                sub_0a60830(g_179fe00 + 0x650, pBackground, pBackground->m_0d8, 0, e.m_08, &value);
            }
            ++pMgr->m_numBackgrounds;
        } else {
            for (uint32_t j = 0; j < pMgr->m_numBackgrounds; ++j)
                if (pMgr->m_bgs[j] == pBackground)
                    pMgr->m_bgs[j] = NULL;
            if (pBackground->m_0d8 != NULL)
                sub_0a60c20(g_179fe00 + 0x650, pBackground->m_0d8);
        }
    }
    pMgr->m_numPendingBackgrounds = 0;

    int32_t n = 0;
    for (uint32_t i = 0; i < pMgr->m_numBackgrounds; ++i) {
        Unk_Background* pBg = pMgr->m_bgs[i];
        if (pBg == NULL)
            continue;
        if (i != (uint32_t)n) {
            pMgr->m_bgs[n] = pBg;
            pBg->m_118 = n;
        }
        ++n;
    }
    pMgr->m_numBackgrounds = n;
    Unk_SpinLockRelease(&pMgr->m_630);

    for (uint32_t i = 0; i < pMgr->m_numBackgrounds; ++i)
        sub_0a9b000(pMgr->m_bgs[i]);   // inlined in the original
    WriteUnlock(&pMgr->m_190);
}

// ---------------------------------------------------------------------------------------------
// Unk_Background queries and render-frame work
// ---------------------------------------------------------------------------------------------

// @func 0x00a9b870
// Four callers (incl. CreateLightListBasingOnLightTable).  False unless m_b1 is set and m_b2 is
// clear; then true when the selected visibility bit is clear (m_b10 when mode != 0 and render
// options mode is neither 4 nor 5, m_b9 otherwise), else m_b3.  The flags are re-selected
// (GetFlags) for every test, as in the image.
bool sub_0a9b870(const Unk_Background* pBg, int32_t mode)
{
    const bool mode45 = sub_0aebba0((const Unk_RenderOptions*)g_181a770);
    if (!GetFlags(pBg)->m_b1)
        return false;
    if (GetFlags(pBg)->m_b2)
        return false;
    // Q14: condition written as the original selects it; the 16-bit cast keeps the test 16-bit.
    const uint16_t mask = (mode45 || mode == 0) ? 0x200 : 0x400;
    if ((uint16_t)(FlagBits(GetFlags(pBg)) & mask) == 0)
        return true;
    return GetFlags(pBg)->m_b3;
}

// @func 0x00a9b960
bool sub_0a9b960(const Unk_Background* pBg)
{
    const Unk_GeoMeshGroup* g = pBg->m_pBgGeometry->m_08;
    return g != NULL ? g->m_00 > 0 : false;
}

// @func 0x00a9b980
// Mesh instance count of the geometry when the background is drawable (m_b1 set, m_b2 clear).
int32_t sub_0a9b980(const Unk_Background* pBg)
{
    int32_t count = 0;
    if (!GetFlags(pBg)->m_b2 && GetFlags(pBg)->m_b1 && pBg->m_pBgGeometry != NULL)
        count = sub_0b04100(pBg->m_pBgGeometry);
    return count;
}

// @func 0x00a9ba10
void sub_0a9ba10(Unk_Background* pBg)
{
    sub_0b03740(pBg->m_pBgGeometry, pBg->m_148);
}

// @func 0x00a9ba30
void sub_0a9ba30(Unk_Background* pBg)
{
    sub_0b03df0(pBg->m_pBgGeometry);
}

// ---------------------------------------------------------------------------------------------
// BgGeometryPrimitiveProxy
// ---------------------------------------------------------------------------------------------

// @func 0x00a9ba40 sym=_ZN24BgGeometryPrimitiveProxyC2EP14Unk_Background
BgGeometryPrimitiveProxy::BgGeometryPrimitiveProxy(Unk_Background* pBg)
    : m_pBgGeometry(pBg->m_pBgGeometry)
{
    RECON_ASSERT(m_pBgGeometry, "m_pBgGeometry", s_file, "BgGeometryPrimitiveProxy", 0x15c);
}

// @func 0x00a9baa0
int32_t BgGeometryPrimitiveProxy::sub_0a9baa0() const
{
    return m_pBgGeometry->m_10->m_08;
}

// @func 0x00a9bab0
bool BgGeometryPrimitiveProxy::sub_0a9bab0(int32_t iMesh) const
{
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    return (MeshBytes(m)[0xc8] & 8) != 0;
}

// @func 0x00a9bb50
const char* BgGeometryPrimitiveProxy::sub_0a9bb50() const
{
    return m_pBgGeometry->m_38;
}

// @func 0x00a9bb60
// Name of a sub-mesh instance: the object at +0x320 of the instance holds it at +0x08.
const char* BgGeometryPrimitiveProxy::sub_0a9bb60(int32_t iMesh, int32_t iSub) const
{
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    // Q14: GetSubMeshInstance supplies the bounds assert; the field address is formed as
    // (array + 0x320) + iSub * 0x390, the association the original's addressing shows.
    (void)GetSubMeshInstance(m, iSub);
    const uint8_t* subs = *(const uint8_t* const*)(MeshBytes(m) + 0x158);
    const uint8_t* p = *(const uint8_t* const*)(subs + 0x320 + (int64_t)iSub * 0x390);
    return p != NULL ? *(const char* const*)(p + 8) : "<unknown>";
}

// @func 0x00a9bc60
// 1 unless the g_181a770 +0x3dc switch is set (then the real sub-mesh count).
int32_t BgGeometryPrimitiveProxy::sub_0a9bc60(int32_t iMesh) const
{
    if (!g_181a770[0x3dc])
        return 1;
    return NumSubMeshInstances(GetMeshInstance(m_pBgGeometry->m_10, iMesh));
}

// @func 0x00a9bd10
Unk_BgAabb BgGeometryPrimitiveProxy::sub_0a9bd10(int32_t iMesh) const
{
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    Unk_BgXformBox box = sub_0b76520(m);
    return sub_0c73f30(&box);
}

// @func 0x00a9bdd0
Unk_BgXformBox BgGeometryPrimitiveProxy::sub_0a9bdd0(int32_t iMesh) const
{
    return sub_0b76520(GetMeshInstance(m_pBgGeometry->m_10, iMesh));
}

// Sphere around a box: centre (min + max) / 2, radius the largest half extent [V 0xa9bf1a].
static inline Unk_BgSphere SphereOfBox(const Unk_BgAabb& a)
{
    const __m128 half = _mm_set1_ps(0.5f);
    __m128 mn = UnkR_Load(a.m_min);
    __m128 mx = UnkR_Load(a.m_max);
    __m128 ext = _mm_mul_ps(_mm_sub_ps(mx, mn), half);
    __m128 centre = _mm_mul_ps(_mm_add_ps(mx, mn), half);
    __m128 r = _mm_max_ps(_mm_max_ps(_mm_permute_ps(ext, 0), _mm_permute_ps(ext, 0x55)),
                          _mm_permute_ps(ext, 0xaa));
    Unk_BgSphere s;
    UnkR_Store(s.m_v, _mm_blend_ps(centre, r, 8));
    return s;
}

// @func 0x00a9be70
Unk_BgSphere BgGeometryPrimitiveProxy::sub_0a9be70(int32_t iMesh) const
{
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    Unk_BgXformBox box = sub_0b76520(m);
    Unk_BgAabb a = sub_0c73f30(&box);
    return SphereOfBox(a);
}

// @func 0x00a9bf80
// Per sub-mesh box when iSub >= 0 and the g_181a770 +0x3dc switch is set, else slot +0x38.
Unk_BgAabb BgGeometryPrimitiveProxy::sub_0a9bf80(int32_t iMesh, int32_t iSub) const
{
    if (iSub < 0 || !g_181a770[0x3dc])
        return sub_0a9bd10(iMesh);
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    const uint8_t* sm = GetSubMeshInstance(m, iSub);
    Unk_BgXformBox box = sub_0b75930(sm, (const Unk_Vec4f*)(MeshBytes(m) + 0x10));
    return sub_0c73f30(&box);
}

// @func 0x00a9c0c0
Unk_BgXformBox BgGeometryPrimitiveProxy::sub_0a9c0c0(int32_t iMesh, int32_t iSub) const
{
    // Q14: Combine the submesh setting with the negative-index fallback.
    const int useMesh = !g_181a770[0x3dc];
    if (iSub < 0 || useMesh)
        return sub_0a9bdd0(iMesh);
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    const uint8_t* sm = GetSubMeshInstance(m, iSub);
    return sub_0b75930(sm, (const Unk_Vec4f*)(MeshBytes(m) + 0x10));
}

// @func 0x00a9c1f0
Unk_BgSphere BgGeometryPrimitiveProxy::sub_0a9c1f0(int32_t iMesh, int32_t iSub) const
{
    if (iSub < 0 || !g_181a770[0x3dc])
        return sub_0a9be70(iMesh);
    const Unk_NgenMesh* m = GetMeshInstance(m_pBgGeometry->m_10, iMesh);
    const uint8_t* sm = GetSubMeshInstance(m, iSub);
    Unk_BgXformBox box = sub_0b75930(sm, (const Unk_Vec4f*)(MeshBytes(m) + 0x10));
    Unk_BgAabb a = sub_0c73f30(&box);
    return SphereOfBox(a);
}

// @func 0x00a9c380
// Segment test against the box of slot +0x50; the entry parameter is stored when requested.
// UNRESOLVED: whether the original returns the hit flag (it is left in eax) or nothing.
bool BgGeometryPrimitiveProxy::sub_0a9c380(int32_t iMesh, int32_t iSub, const Unk_BgRay* pRay,
                                           Unk_Vec4f* pEnter) const
{
    Unk_BgAabb box = sub_0a9bf80(iMesh, iSub);
    Unk_Vec4f start = pRay->m_00;
    Unk_Vec4f end;
    UnkR_Store(end, _mm_add_ps(UnkR_Load(start),
                               _mm_mul_ps(UnkR_Load(pRay->m_10), UnkR_Load(pRay->m_20))));
    Unk_Vec4f tEnter, tExit;
    const bool hit = sub_0c6dbb0(&box, &start, &end, &tEnter, &tExit);
    if (pEnter != NULL && hit)
        *pEnter = tEnter;
    return hit;
}

// @func 0x00a9c410
// Point inside the box of slot +0x50 (x, y, z; inclusive).
bool BgGeometryPrimitiveProxy::sub_0a9c410(int32_t iMesh, int32_t iSub, const Unk_Vec4f* pPos) const
{
    Unk_BgAabb box = sub_0a9bf80(iMesh, iSub);
    __m128 p = UnkR_Load(*pPos);
    if ((_mm_movemask_ps(_mm_cmple_ps(UnkR_Load(box.m_min), p)) & 7) != 7)
        return false;
    return (_mm_movemask_ps(_mm_cmple_ps(p, UnkR_Load(box.m_max))) & 7) == 7;
}

// @func 0x00a9c480
// Debug: for the instance / sub-mesh selected by g_181a770 +0x3bc / +0x3c0 (negative = any)
// while +0x3b7 is set, fetches slot +0x58 and, with +0x3b8, slot +0x50.  The results are not
// used (debug drawing compiled out); the virtual calls remain [V 0xa9c4d9, 0xa9c4f8].
void BgGeometryPrimitiveProxy::sub_0a9c480(int32_t iMesh, int32_t iSub) const
{
    if (!g_181a770[0x3b7])
        return;
    const int32_t selMesh = *(const int32_t*)(g_181a770 + 0x3bc);
    if (selMesh >= 0 && selMesh != iMesh)
        return;
    const int32_t selSub = *(const int32_t*)(g_181a770 + 0x3c0);
    if (selSub >= 0 && selSub != iSub)
        return;
    Unk_BgXformBox box = sub_0a9c0c0(iMesh, iSub);
    (void)box;
    if (g_181a770[0x3b8]) {
        Unk_BgAabb a = sub_0a9bf80(iMesh, iSub);
        (void)a;
    }
}

// ---------------------------------------------------------------------------------------------
// Render-frame transform, constants and draws
// ---------------------------------------------------------------------------------------------

// @func 0x00a9c510
// Builds the render transform (SceneRenderingUpdateBgJob): from the render-frame locator
// (quaternion m_0c0, position m_0b0), or with m_b6 a rotation of angleDeg degrees about Y at
// *pPos raised by height.  m_080 records whether the rows changed since the last call.
void UpdateTransform(Unk_Background* pBg, const Unk_Vec4f* pPos, float angleDeg, float height)
{
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "UpdateTransform", 0x204);
    const __m128 zero = _mm_setzero_ps();
    const __m128 unitW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __m128 row0, row1, row2, row3;
    if (!pBg->m_120.m_b6) {
        // Quaternion -> rotation rows [V 0xa9c58a..0xa9c626].
        __m128 q = UnkR_Load(pBg->m_0c0);
        __m128 q2 = _mm_add_ps(q, q);
        __m128 qyzx = _mm_permute_ps(q, 9);
        __m128 qzxy = _mm_permute_ps(q, 0x12);
        __m128 sq = _mm_mul_ps(q, q2);
        __m128 w2 = _mm_permute_ps(q2, 0xff);
        __m128 d = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
        __m128 a = _mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, w2));
        __m128 b = _mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, w2));
        d = _mm_blend_ps(d, zero, 8);
        a = _mm_blend_ps(a, zero, 8);
        b = _mm_blend_ps(b, zero, 8);
        row0 = _mm_blend_ps(_mm_blend_ps(a, d, 1), b, 4);
        row1 = _mm_blend_ps(_mm_blend_ps(d, b, 1), a, 4);
        row2 = _mm_blend_ps(_mm_blend_ps(b, a, 1), d, 4);
        row3 = _mm_blend_ps(UnkR_Load(pBg->m_0b0), unitW, 8);
    } else {
        const float rad = angleDeg * 0.0174532924f;
        const float c = _FSin(rad, 1);   // cosf
        const float s = _FSin(rad, 0);   // sinf
        row0 = _mm_setr_ps(c, 0.0f, -s, 0.0f);
        row1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        row2 = _mm_setr_ps(s, 0.0f, c, 0.0f);
        row3 = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(height), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                          UnkR_Load(*pPos));
        row3 = _mm_blend_ps(row3, unitW, 8);
    }
    UnkR_Store(pBg->m_000[0], row0);
    UnkR_Store(pBg->m_000[1], row1);
    UnkR_Store(pBg->m_000[2], row2);
    UnkR_Store(pBg->m_000[3], row3);
    pBg->m_080 = memcmp(pBg->m_040, pBg->m_000, sizeof(pBg->m_040)) != 0;
    UnkR_Store(pBg->m_040[0], row0);
    UnkR_Store(pBg->m_040[1], row1);
    UnkR_Store(pBg->m_040[2], row2);
    UnkR_Store(pBg->m_040[3], row3);
}

// @func 0x00a9c740
// Per-job constant update of the instance range [start, end) (SceneRenderingUpdateConstantsJob).
void sub_0a9c740(Unk_Background* pBg, uint32_t start, uint32_t end)
{
    if (g_1a75a11)
        return;
    if (g_1a7b050)
        sub_0b55a80(pBg->m_pBgGeometry->m_10, start, end);
    if (pBg->m_080)
        UpdateRootTransform(pBg->m_pBgGeometry->m_10, pBg->m_000, start, end);
    if (pBg->m_pBgGeometry->m_28 != 0)
        sub_0b55b60(pBg->m_pBgGeometry->m_10, start, end);
}

// @func 0x00a9c7e0
void sub_0a9c7e0(Unk_Background* pBg, Unk_NgenMeshPageTable* table, void* a2, void* a3)
{
    sub_0b04110(pBg->m_pBgGeometry, table, a2, a3);
}

// @func 0x00a9c7f0
// Submits the geometry when the render-frame flags have m_b1 set and m_b2 clear.
void AddDrawables(Unk_Background* pBg, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                  int32_t a7, void* a8, void* a9)
{
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "AddDrawables", 0x238);
    if ((FlagBits(&pBg->m_120) & 6) == 2 && pBg->m_pBgGeometry != NULL)
        sub_0b03f50(pBg->m_pBgGeometry, a1, a2, a3, a4, a5, a6, a7, a8, a9);
}

// @func 0x00a9c8d0
// No caller: true when there is no visibility data or when any region contains the position.
bool sub_0a9c8d0(const Unk_Background* pBg, const Unk_Vec4f* pPos)
{
    Unk_Vec4f local;
    UnkR_Store(local, ToBackgroundSpace(UnkR_Load(*pPos), pBg));
    const Unk_VisInfo* pVis = pBg->m_0f8;
    if (pVis == NULL)
        return true;
    bool inside = false;
    for (uint32_t i = 0; i < pVis->m_04; ++i)
        if (sub_0ae1a50(&pVis->m_08[i], &local))
            inside = true;
    return inside;
}

// Position kept while g_1526120 +0x71 freezes the visibility (function-static, .bss 0x178c840,
// guard 0x178c850).  INFERRED: a vector type with an empty user-provided constructor (the guard
// is taken and released with nothing in between).  File-local type.
struct Unk_BgDebugPos {
    Unk_BgDebugPos() {}
    Unk_Vec4f m_v;
};

// Record of the per-region arrays at Unk_VisRegion +0x30 (count) / +0x38 (16-byte records,
// count at +0x00) [V 0xa9cbb6..0xa9cbd7]; unk/render.h covers these offsets with padding.
static inline uint32_t RegionRecCount(const Unk_VisRegion* r)
{
    return *(const uint32_t*)((const uint8_t*)r + 0x30);
}
static inline const uint8_t* RegionRecs(const Unk_VisRegion* r)
{
    return *(const uint8_t* const*)((const uint8_t*)r + 0x38);
}

// @func 0x00a9c9b0
// Debug: probes the regions that contain the (possibly frozen) position.  The third argument is
// not read.  Switches of g_1526120: +0x71 freeze the position, +0xa9 skip regions without data,
// +0xaa skip regions not containing the position, +0xab skip the record walk, +0xac no probe.
// cell == -1 probes every best region, otherwise only region `cell`.
void DebugDrawVisCell(Unk_Background* pBg, const Unk_Vec4f* pPos, void* pUnused, int32_t cell)
{
    (void)pUnused;
    RECON_ASSERT(IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "DebugDrawVisCell", 0x268);
    static Unk_BgDebugPos s_pos;
    __m128 pos;
    if (g_1526120[0x71]) {
        pos = UnkR_Load(s_pos.m_v);
    } else {
        pos = UnkR_Load(*pPos);
        UnkR_Store(s_pos.m_v, pos);
    }
    Unk_Vec4f local;
    UnkR_Store(local, ToBackgroundSpace(pos, pBg));

    const Unk_VisInfo* pVis = pBg->m_0f8;
    if (pVis == NULL || pVis->m_04 == 0)
        return;
    uint32_t best = 0;
    for (uint32_t i = 0; i < pVis->m_04; ++i) {
        const Unk_VisRegion* r = &pVis->m_08[i];
        if (sub_0ae1a50(r, &local) && best <= r->m_04)
            best = r->m_04;
    }
    for (uint32_t i = 0; i < pVis->m_04; ++i) {
        const Unk_VisRegion* r = &pVis->m_08[i];
        if (r->m_10 == NULL && g_1526120[0xa9])
            continue;
        const bool inside = sub_0ae1a50(r, &local);
        if (!inside && g_1526120[0xaa])
            continue;
        if (!g_1526120[0xab]) {
            const uint32_t nRecs = RegionRecCount(r);
            const uint8_t* recs = RegionRecs(r);
            for (uint64_t k = 0; k < nRecs; ++k) {
                const uint32_t n = *(const uint32_t*)(recs + k * 16);
                for (uint32_t j = 0; j < n; ++j) {
                    // UNRESOLVED: empty in the image (debug drawing compiled out); only the loop
                    // counting survives [V 0xa9cbd0..0xa9cc14].
                }
            }
        }
        if (g_1526120[0xac] || !inside)
            continue;
        if (cell != -1 && i != (uint32_t)cell)
            continue;
        if (best != r->m_04 || r->m_10 == NULL)
            continue;
        // UNRESOLVED: two 12-byte locals (+0x34 / +0x28 of the frame) passed uninitialised.
        uint32_t probeA[3];
        uint32_t probeB[3];
        sub_0ae1c10(r, &local, (Unk_VisProbe*)probeA, probeB);
    }
}

// @func 0x00a9cdb0 sym=_ZN24BgGeometryPrimitiveProxyD2Ev
// @func 0x00a9cdc0 sym=_ZN24BgGeometryPrimitiveProxyD0Ev
BgGeometryPrimitiveProxy::~BgGeometryPrimitiveProxy()
{
}
