// t1ps4/src/game/nav/nav-game-util.cpp (TU 391, 0x374d10..0x376187, 13 functions).
// Reconstruction by o55-gmisc-1.  Path from the assert file string of
// NavMeshMgrPopulateSelectionMenu (0x3757ad).
//
// Game-side nav helpers: random points of an AI zone (or of a camera-facing sector) that have a
// nav mesh nearby, the nearest reachable action pack of a type, and the nav debug menus (display
// options, mesh selection list sorted with the bigsort.h QuickSort instance 0x375db0).
//
// Names: NavMeshMgrPopulateSelectionMenu (assert function name).  Everything else is sub_.
// Original bug kept: the selection-list comparator 0x375910 reads the first mesh's name for both
// operands, so the sort compares every name with itself.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"       // Process
#include "unk/bound-frame.h"   // BoundFrame, Locator, UnkQ_Rotate / UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/nav.h"           // Unk_FindNavMeshParams, g_1520860, action packs, g_167b408
#include "unk/region.h"        // Unk_Zone, sub_0860320 / sub_0860410 / sub_0860500 / sub_0860940
#include "unk/game-ai.h"       // sub_0104ae0, sub_0104b10
#include "unk/camera.h"        // g_172db10
#include "unk/level.h"         // Unk_DMenu / Unk_DMenuItem and the menu item constructors, sub_0be8910
#include "unk/startup.h"       // PushAllocator, PopAllocator
#include "unk/msg.h"           // ScopedTempAllocator

#define NAV_GAME_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/nav/nav-game-util.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Default search parameters of 0x374d10 / 0x374f10 (stores [V 0x374d3a..0x374d5b]).
static inline void InitFindParams(Unk_FindNavMeshParams& params)
{
    params.m_pos = _mm_setzero_ps();
    params.m_radius = 0.5f;
    params.m_yThreshold = 2.0f;
    params.m_bindSpawnerId = g_1133080;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
}

// Random point of the zone: random direction, distance sqrt(rand(0, r^2)) in XZ, height
// rand(-h/2, h/2) around the zone frame's world position.
// UNRESOLVED: the original leaves lane 3 of the height vector undefined (it holds the height,
// [V 0x374e70]); written here as 0.
static inline __m128 RandomZonePoint(Unk_Zone* pZone, __m128 halfHeight, __m128 negHalfHeight)
{
    float angle = sub_0104b10() * 6.2831855f;
    float s = sinf(angle);
    float c = cosf(angle);
    __m128 dir = _mm_setr_ps(s, 0.0f, c, 0.0f);
    float r = sub_0860940(pZone);
    __m128 dist = _mm_set_ss(sqrtf(sub_0104ae0(0.0f, r * r)));
    float y = sub_0104ae0(_mm_cvtss_f32(negHalfHeight), _mm_cvtss_f32(halfHeight));
    Locator loc = sub_0860320(pZone).GetLocatorWs();
    __m128 pos = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(dist), dir), loc.m_pos.m);
    return _mm_add_ps(_mm_setr_ps(0.0f, y, 0.0f, 0.0f), pos);
}

// @func 0x00374d10
// Up to `count` random points of the zone; returns the nearest nav-mesh position of the first one
// that has a mesh within 0.5 and that the zone accepts (sub_0860500).  pParentSpace is not read.
bool sub_0374d10(Unk_Vec4* pOut, Unk_Zone* pZone, const Locator* pParentSpace, int32_t count)
{
    (void)pParentSpace;
    Unk_FindNavMeshParams params;
    InitFindParams(params);
    float height = sub_0860410(pZone);
    if (count <= 0)
        return false;
    __m128 halfHeight = _mm_set_ss(height * 0.5f);
    __m128 negHalfHeight = _mm_xor_ps(halfHeight, _mm_set1_ps(-0.0f));
    for (int32_t i = count; i > 0; --i) {
        Unk_Vec4 candidate = RandomZonePoint(pZone, halfHeight, negHalfHeight);
        params.m_pos = candidate;
        sub_089a6e0(g_1520860, &params);
        bool inZone = sub_0860500(pZone, &candidate, NULL, 0.5f);
        if (params.m_pPoly && inZone) {
            *pOut = params.m_nearestPos;
            return true;
        }
    }
    return false;
}

// @func 0x00374f10
// Same search as 0x374d10; returns the poly found.
bool sub_0374f10(Unk_NavPoly** ppOut, Unk_Zone* pZone, const Locator* pParentSpace, int32_t count)
{
    (void)pParentSpace;
    Unk_FindNavMeshParams params;
    InitFindParams(params);
    float height = sub_0860410(pZone);
    if (count <= 0)
        return false;
    __m128 halfHeight = _mm_set_ss(height * 0.5f);
    __m128 negHalfHeight = _mm_xor_ps(halfHeight, _mm_set1_ps(-0.0f));
    for (int32_t i = count; i > 0; --i) {
        Unk_Vec4 candidate = RandomZonePoint(pZone, halfHeight, negHalfHeight);
        params.m_pos = candidate;
        sub_089a6e0(g_1520860, &params);
        if (sub_0860500(pZone, &candidate, NULL, 0.5f) && params.m_pPoly) {
            *ppOut = params.m_pPoly;
            return true;
        }
    }
    return false;
}

// @func 0x00375100
// Up to `count` random points in a 36-degree sector starting at the heading of the screen-0
// camera vector (g_172db10 +0x260), minR..maxR from *pCenter in the space pSpace; returns, in
// pSpace, the nearest nav-mesh position of the first point with a mesh within 0.5 (y 40).
bool sub_0375100(Unk_Vec4* pOut, const Unk_Vec4* pCenter, const Locator* pSpace, int32_t count,
                 float minR, float maxR)
{
    Unk_FindNavMeshParams params;
    params.m_pos = _mm_setzero_ps();
    params.m_radius = 0.5f;
    params.field_1c = 0;
    params.m_pPoly = NULL;
    params.m_pMesh = NULL;
    params.m_bindSpawnerId = g_1133080;
    params.m_yThreshold = 40.0f;
    if (count <= 0)
        return false;
    float minSq = minR * minR;
    float maxSq = maxR * maxR;
    for (int32_t i = count; i > 0; --i) {
        // INFERRED: member of Unk_CameraFinalView at +0x260 (same access as flashlight.cpp).
        __m128 cam = *(const __m128*)((const U8*)&g_172db10[0] + 0x260);
        float deg = fmodf(atan2f(_mm_cvtss_f32(cam),
                                 _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(cam), 1))))
                              * 57.29578f,
                          360.0f);
        if (deg < -180.0f)
            deg += 360.0f;
        else if (deg > 180.0f)
            deg += -360.0f;
        float base = deg * 0.017453292f;
        float angle = sub_0104b10() * 0.62831855f + base;
        float s = sinf(angle);
        float c = cosf(angle);
        __m128 dir = _mm_setr_ps(s, 0.0f, c, 0.0f);
        float dist = sqrtf(sub_0104ae0(minSq, maxSq));
        __m128 local = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dist), dir), pCenter->m);
        params.m_pos = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, local), pSpace->m_pos.m);
        sub_089a6e0(g_1520860, &params);
        if (params.m_pPoly) {
            *pOut = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(params.m_nearestPos.m, pSpace->m_pos.m));
            return true;
        }
    }
    return false;
}

// @func 0x00375380
// Empty.  UNRESOLVED: role (no callers, no references).
void sub_0375380()
{
}

// @func 0x00375390
// Fills the nav debug display menu: one bool item per option of g_167b408, a separator, the
// action-pack options, g_167b120 +3 and g_15207a0 +0x20.
void sub_0375390(Unk_DMenu* pMenu)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Polys", &g_167b408[0]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Polys (no trans)", &g_167b408[1]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Bounding Box", &g_167b408[3]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Poly Ids", &g_167b408[2]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Link Ids", &g_167b408[7]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Poly Flags", &g_167b408[8]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Connectivity", &g_167b408[9]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Grid", &g_167b408[4]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display NavMesh Stats", &g_167b408[0x12]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Height Map", &g_167b408[0xa]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Nav Path Nodes", &g_167b408[0x13]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Cover APs", &g_167b408[0xc]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Cover AP Feature Details", (bool*)&g_167b120[3]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Cinematic APs", &g_167b408[0xd]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Turret APs", &g_167b408[0xe]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Perch APs", &g_167b408[0xf]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Traversal APs", &g_167b408[0x10]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "  DEBUG Fix Taps To Collision", (bool*)&g_15207a0[0x20]);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29830(it, "Display Traversal APs Detail", &g_167b408[0x11]);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00375710
// Item callback of one mesh of the selection menu: on message 4 toggles the selection of the mesh
// (item data = its name id); returns whether it is selected.  Roles of the manager calls [I].
bool sub_0375710(Unk_DMenuItem* pItem, I32 msg)
{
    uint32_t nameId = sub_0be8910((uint32_t)pItem->m_data);
    if (msg == 4)
        sub_089aff0(g_1520860, nameId);
    return sub_089b030(g_1520860, nameId);
}

// @func 0x00375760
// "Deselect All" callback: message 4 clears the selection (sub_089b0c0).
bool sub_0375760(Unk_DMenuItem* pItem, I32 msg)
{
    (void)pItem;
    if (msg == 4)
        sub_089b0c0(g_1520860);
    return true;
}

int sub_0375910(const Unk_NavMesh* a, const Unk_NavMesh* b);
typedef int (*Unk_NavMeshCompareFn)(const Unk_NavMesh* a, const Unk_NavMesh* b);
void sub_0375db0(Unk_NavMesh** arr, uint32_t n, Unk_NavMeshCompareFn cmp, int32_t* istack,
                        uint32_t bufferSize);

// @func 0x00375780
// Rebuilds the mesh selection menu: "Deselect All" and one bool item per registered mesh (at
// most 0x400), sorted by sub_0375910 when there are two or more.
void NavMeshMgrPopulateSelectionMenu(Unk_DMenu* pMenu)
{
    RECON_ASSERT(pMenu, "pMenu", NAV_GAME_UTIL_FILE, "NavMeshMgrPopulateSelectionMenu", 0x152);
    {
        Unk_AllocContext ctx = { 8 };
        PushAllocator(&ctx, "", 0, "");
    }
    sub_0a2da80(pMenu);
    Unk_NavMesh* apMeshes[0x400];
    uint32_t numMeshes = sub_089b320(g_1520860, apMeshes, 0x400);
    if (numMeshes >= 2) {
        ScopedTempAllocator temp("", 0, "");
        // INFERRED: stack element type (only the byte size n * 8 is visible).
        int32_t* pStack = (int32_t*)new uint64_t[numMeshes];
        sub_0375db0(apMeshes, numMeshes, sub_0375910, pStack, numMeshes * 8);
    }
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a2c830(it, "Deselect All", sub_0375760, 0, 0);
    sub_0a2dcc0(pMenu, it);
    for (uint32_t i = 0; i < numMeshes; ++i) {
        const Unk_NavMesh* pMesh = apMeshes[i];
        it = (Unk_DMenuItem*)operator new(0xa0);
        sub_0a29930(it, pMesh->m_name, sub_0375710, pMesh->m_nameId, 0);
        sub_0a2dcc0(pMenu, it);
    }
    PopAllocator();
}

// @func 0x00375910
// Comparator of the selection list by mesh name (strcmp; NULL meshes give NULL names).
// Original bug kept: the second name is read from `a`, not from `b`.
int sub_0375910(const Unk_NavMesh* a, const Unk_NavMesh* b)
{
    return strcmp(a ? a->m_name : NULL, b ? a->m_name : NULL);
}

// @func 0x00375940
// Submenu callback: message 0 (INFERRED: open) refills the submenu with the mesh list.
bool sub_0375940(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 0 && pItem->m_pSubMenu)
        NavMeshMgrPopulateSelectionMenu(pItem->m_pSubMenu);
    return true;
}

// @func 0x00375960
// Calls the nav character slots +0x9e0(0) and +0x9d8(0) of pNavChar and discards both results
// (slot roles: unk/nav.h Unk_089faf0 field_1e0 / field_50).  The first argument is not read.
// UNRESOLVED: role and the first argument's type (no callers, no references).
void sub_0375960(void* pUnused, void* pNavChar)
{
    (void)pUnused;
    UNK_VCALL(float, pNavChar, 0x9e0, I32)(pNavChar, 0);
    Unk_Vec4 v = UNK_VCALL(Unk_Vec4, pNavChar, 0x9d8, I32)(pNavChar, 0);
    (void)v;   // Q14: the result held in a named local lets the slot load fold into the call
}

// @func 0x003759a0
// Nearest action pack of `type` (closest by the distance from sub_0878740 to *pPos in mesh space)
// among those reachable around *pPos, widening the search radius 2, 4, 6, 8, 10.  With
// checkReserved, packs that are disabled or reserved by another process are skipped; otherwise
// a pack must accept pProcess (vf_a0).  Without a mesh at *pPos the action-pack manager answers.
Unk_ActionPack* sub_03759a0(Process* pProcess, uint32_t type, const Unk_Vec4* pPos, bool checkReserved)
{
    Unk_ActionPack* pResult = NULL;
    Unk_NavMesh* pMesh = sub_089a690(g_1520860, *pPos, g_1133080);
    if (!pMesh) {
        sub_0896f20(&g_167b580, &pResult, type, pPos, pProcess);
        return pResult;
    }
    __m128 localPos = UnkQ_InvRotate(pMesh->m_locator.m_rot.m, _mm_sub_ps(pPos->m, pMesh->m_locator.m_pos.m));
    Unk_NavMeshHandle hMesh;
    sub_08990b0(&hMesh, pMesh);
    Unk_ApSearchParams params;
    params.m_pos = localPos;
    params.m_radius = 2.0f;
    params.m_yThreshold = 2.0f;
    params.field_18 = 1000.0f;
    params.m_hMesh = hMesh;
    params.field_28.m_index = 0;
    params.field_28.m_iPoly = 0;
    params.field_28.m_unique = 0;
    params.field_34 = 0;
    params.field_38 = 0xffffffff;
    params.field_3c = 1;
    params.field_40 = 0;
    params.field_44 = 0xffbbbbbb;
    params.m_offsetY = 0.0f;
    params.field_30 = g_1133080;
    params.m_typeMask = 1u << type;
    Unk_Vec4 zero = _mm_setzero_ps();
    Unk_ActionPack* apPacks[100];
    do {
        uint32_t n = sub_0885ef0(apPacks, 100, &params);
        if (n) {
            __m128 best = _mm_set1_ps(3.4028235e38f);
            Unk_ActionPack* pBest = NULL;
            if (checkReserved) {
                for (uint32_t i = 0; i < n; ++i) {
                    Unk_ActionPack* pAp = apPacks[i];
                    if (pAp->m_disabled)
                        continue;
                    if (!pAp->vf_b0(pProcess) && pAp->vf_a8())
                        continue;
                    __m128 d = _mm_sub_ps(sub_0878740(pAp, zero).m, localPos);
                    __m128 dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d))));
                    if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
                        best = dist;
                        pBest = pAp;
                    }
                }
            } else {
                for (uint32_t i = 0; i < n; ++i) {
                    Unk_ActionPack* pAp = apPacks[i];
                    if (!pAp->vf_a0(pProcess))
                        continue;
                    __m128 d = _mm_sub_ps(sub_0878740(pAp, zero).m, localPos);
                    __m128 dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d))));
                    if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
                        best = dist;
                        pBest = pAp;
                    }
                }
            }
            if (pBest) {
                pResult = pBest;
                return pResult;
            }
        }
        params.m_radius += 2.0f;
    } while (params.m_radius < 11.0f);
    return pResult;
}

// @func 0x00375db0
// QuickSort from '../../shared/src\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize',
// line 0x4f), the instance for Unk_NavMesh* elements; same algorithm as 0xa596d0 in
// package-mgr.cpp (Numerical Recipes `sort`, 0-based, insertion sort below 7 elements).
void sub_0375db0(Unk_NavMesh** arr, uint32_t n, Unk_NavMeshCompareFn cmp, int32_t* istack,
                        uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    Unk_NavMesh* t;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                Unk_NavMesh* a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(arr[i], a) <= 0)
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
            const int32_t k = (l + ir) >> 1;
            t = arr[k]; arr[k] = arr[l + 1]; arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l + 1], arr[ir]) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l], arr[l + 1]) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            Unk_NavMesh* a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(arr[i], a) < 0);
                do
                    --j;
                while (j >= i && cmp(arr[j], a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize",
                         "../../shared/src\\corelib/util/bigsort.h", "QuickSort", 0x4f);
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
