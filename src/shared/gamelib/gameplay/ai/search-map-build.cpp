// Original: shared/src/gamelib/gameplay/ai/search-map-build.cpp (TU 869)
// Address range 0x85d120..0x85ffd8, 22 functions.
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// gameplay/ai/search-map-build.cpp' (unique-cpp-path-string); function names from the assert
// texts (BuildSearchMap, FindLinkedNavMesh, TraverseAllLinkedNavMesh[Internal],
// BuildNavmeshBasicLinkInfo, CalculateNavMeshsLevelInfo2, TryMergeNavMeshToLevels, ...).
// Reconstructed by o55-gmix-1.
//
// Building the search map of a nav mesh: collect the mesh and every mesh reachable through nav
// links and traversal action packs (breadth first, at most 16 meshes, 8 steps), compute their
// world boxes, sort them by the box centre height (QuickSort from corelib/util/bigsort.h), merge
// them into at most kMaxNumSearchMapLevels levels by height overlap and links, then set the
// levels up (search-map-level.cpp) and add the tap portals (search-map-portal.cpp).
// Types: unk/search-map.h (Unk_SearchMapBuildInfo, Unk_SearchMapLinkInfo, Unk_SearchMapMergeInfo).

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/nav.h"
#include "unk/search-map.h"
#include "unk/startup.h"         // sub_0c6b090
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/gamelib-script.h"  // sub_0898520 / sub_0898540 (action pack handles)
#include "unk/bound-frame.h"     // UnkQ_Rotate

#define SEARCH_MAP_BUILD_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-build.cpp"
#define NAV_MESH_H_FILE ".\\gamelib/gameplay/nav/nav-mesh.h"
#define BIGSORT_H_FILE ".\\corelib/util/bigsort.h"

typedef Unk_SearchMapBuildInfo Info;

// Handle of a mesh (sub_08990b0 into a temporary, then copied).
static inline Unk_NavMeshHandle MakeHandle(const Unk_NavMesh* pMesh)
{
    Unk_NavMeshHandle h;
    sub_08990b0(&h, pMesh);
    return h;
}
// INFERRED: handle equality compares the whole 8-byte id (one qword compare [V 0x85d184]).
static inline bool SameHandle(const Unk_NavMeshHandle& a, const Unk_NavMeshHandle& b)
{
    return *(const uint64_t*)&a == *(const uint64_t*)&b;
}
static inline uint32_t MakeApHandle(const Unk_ActionPack* pAp)
{
    uint32_t h;
    sub_0898520(&h, pAp);
    return h;
}
static inline float LaneY(__m128 v) { return _mm_cvtss_f32(_mm_movehdup_ps(v)); }

// nav-mesh.h inlines [N function names and lines in the assert texts].
static inline const Unk_NavMesh::Unk_NavMeshLink& GetLink(const Unk_NavMesh* pMesh, uint64_t i)
{
    RECON_ASSERT(i < pMesh->m_linkCount, "i < m_linkCount", NAV_MESH_H_FILE, "GetLink", 0x125);
    return pMesh->m_links[i];
}
static inline const Unk_NavPoly& GetPoly(const Unk_NavMesh* pMesh, uint64_t i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H_FILE, "GetPoly", 0x124);
    return pMesh->m_pPolys[i];
}

// Type name of an action pack: the table 0x14e4510 indexed by m_type - kCoverActionPack, "???"
// outside it [V 0x85f0d8].  INFERRED: the same strings as the switch of Unk_ActionPack::vf_30
// (the table is relocated data; only the comparison with "???" matters here).
static inline const char* ActionPackTypeName(uint32_t type)
{
    switch (type) {
    case Unk_ActionPack::kCoverActionPack:       return "kCoverActionPack";
    case Unk_ActionPack::kTraversalActionPack:   return "kTraversalActionPack";
    case Unk_ActionPack::kCinematicActionPack:   return "kCinematicActionPack";
    case Unk_ActionPack::kTurretActionPack:      return "kTurretActionPack";
    case Unk_ActionPack::kPerchActionPack:       return "kPerchActionPack";
    case Unk_ActionPack::kInvestigateActionPack: return "kInvestigateActionPack";
    case Unk_ActionPack::kExitActionPack:        return "kExitActionPack";
    default:                                     return "???";
    }
}

// search-map.h inline [N 'GetActionPackLink', line 0xc6].
inline const Unk_ActionPack* Unk_SearchMapLinkInfo::GetActionPackLink(int32_t index) const
{
    RECON_ASSERT(index >= 0 && index < m_numActionPackLinks, "index >= 0 && index < m_numActionPackLinks",
                 SEARCH_MAP_H_FILE, "GetActionPackLink", 0xc6);
    return (const Unk_ActionPack*)sub_0898540((void*)&m_hAps[index]);
}

// Forward declarations of the TU-local functions (defined below in address order).
bool sub_085db70(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh);
void sub_085dcb0(const Unk_NavMesh* pNavMesh, Info* arrNavMeshInfos, int32_t* pNumInfos, int32_t iMaxNumNavMeshs);
void sub_085e730(const Unk_NavMesh* const* arrNavMeshs, int32_t numNavMeshs, int32_t depth, int32_t maxDepth,
                 Info* arrNavMeshInfos, int32_t* pNumInfos, int32_t iMaxNumNavMeshs);
void sub_085ef00(Info* pInfo);
int32_t sub_085e6c0(const Unk_NavMesh* pNavMesh, const Info* arrNavMeshInfos, int32_t numInfos);
void sub_085fc00(Info** arr, uint32_t n, int32_t (*cmp)(const Info*, const Info*), int32_t* istack,
                 uint32_t bufferSize);

// @func 0x0085d120
// Empty (no callers); arguments UNRESOLVED.
void sub_085d120()
{
}

// @func 0x0085d130
// Records the traversal action pack pAp leading to pMesh unless the pair is already recorded.
void Unk_SearchMapLinkInfo::AddActionPackLinkInfo(const Unk_NavMesh* pMesh, const Unk_ActionPack* pAp)
{
    if (m_numActionPackLinks >= kMaxNumTaps || pMesh == NULL || pAp == NULL)
        return;
    for (uint32_t i = 0; i < (uint32_t)m_numActionPackLinks; ++i) {
        if (SameHandle(m_apDestMeshes[i], MakeHandle(pMesh)) && MakeApHandle(pAp) == m_hAps[i])
            return;
    }
    // The element addresses are taken before the handle calls [V 0x85d1c7, 0x85d1cc].
    Unk_NavMeshHandle* pDstMesh = &m_apDestMeshes[m_numActionPackLinks];
    *pDstMesh = MakeHandle(pMesh);
    uint32_t* pDstAp = &m_hAps[m_numActionPackLinks];
    *pDstAp = MakeApHandle(pAp);
    ++m_numActionPackLinks;
    RECON_ASSERT(m_numActionPackLinks <= kMaxNumTaps, "m_numActionPackLinks <= kMaxNumTaps",
                 SEARCH_MAP_BUILD_FILE, "AddActionPackLinkInfo", 0x48);
}

// @func 0x0085d230
// Records nav link iLink leading to pMesh unless the pair is already recorded.
void Unk_SearchMapLinkInfo::AddNavLinkInfo(const Unk_NavMesh* pMesh, int32_t iLink)
{
    if (pMesh == NULL || m_numNavLinks >= kMaxNumNavLink)
        return;
    for (uint32_t i = 0; i < (uint32_t)m_numNavLinks; ++i) {
        if (SameHandle(m_navLinkDestMeshes[i], MakeHandle(pMesh)) && m_navLinkIndices[i] == iLink)
            return;
    }
    // The element address is taken before the handle call [V 0x85d2ce].
    Unk_NavMeshHandle* pDstMesh = &m_navLinkDestMeshes[m_numNavLinks];
    *pDstMesh = MakeHandle(pMesh);
    m_navLinkIndices[m_numNavLinks] = (int16_t)iLink;
    ++m_numNavLinks;
    RECON_ASSERT(m_numNavLinks <= kMaxNumNavLink, "m_numNavLinks <= kMaxNumNavLink", SEARCH_MAP_BUILD_FILE,
                 "AddNavLinkInfo", 0x5d);
}

// @func 0x0085d340
// Clears the level id and box of every info (pMap unused).
void sub_085d340(Unk_SearchMap* /*pMap*/, Info* arrNavMeshInfos, int32_t iNumNavMeshs)
{
    for (int32_t i = 0; i < iNumNavMeshs; ++i) {
        arrNavMeshInfos[i].m_basicInfo.m_levelId = -1;
        arrNavMeshInfos[i].m_basicInfo.m_20 = _mm_setzero_ps();
        arrNavMeshInfos[i].m_basicInfo.m_30 = _mm_setzero_ps();
    }
}

// @func 0x0085d370
// World box of every info: the mesh box corners (centre -/+ half extents) through the mesh
// locator (pMap unused).
void sub_085d370(Unk_SearchMap* /*pMap*/, Info* arrNavMeshInfos, uint32_t iNumNavMeshs)
{
    for (uint32_t i = 0; i < iNumNavMeshs; ++i) {
        const Unk_NavMesh* pMesh = sub_08990d0(&arrNavMeshInfos[i].m_basicInfo.m_hMesh);
        const __m128 c = pMesh->m_50.m;
        const __m128 e = pMesh->m_60.m;
        const __m128 q = pMesh->m_locator.m_rot.m;
        const __m128 t = pMesh->m_locator.m_pos.m;
        arrNavMeshInfos[i].m_basicInfo.m_20 = _mm_add_ps(t, UnkQ_Rotate(q, _mm_sub_ps(c, e)));
        arrNavMeshInfos[i].m_basicInfo.m_30 = _mm_add_ps(t, UnkQ_Rotate(q, _mm_add_ps(c, e)));
    }
}

// @func 0x0085d480
// Sort order: below (-1) / above (1) when the y ranges do not overlap, else by the box centre
// height (0 within 0.01).
int32_t sub_085d480(const Info* a, const Info* b)
{
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat1(a->m_basicInfo.m_30.m), UnkV_Splat1(b->m_basicInfo.m_20.m))))
        return -1;
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat1(b->m_basicInfo.m_30.m), UnkV_Splat1(a->m_basicInfo.m_20.m))))
        return 1;
    const __m128 half = UnkV_RecipNR(_mm_set1_ps(2.0f));
    const __m128 ca = _mm_add_ps(a->m_basicInfo.m_20.m, a->m_basicInfo.m_30.m);
    const __m128 cb = _mm_add_ps(b->m_basicInfo.m_20.m, b->m_basicInfo.m_30.m);
    const float d = _mm_cvtss_f32(_mm_sub_ps(_mm_mul_ps(UnkV_Splat1(ca), half), _mm_mul_ps(UnkV_Splat1(cb), half)));
    if (fabsf(d) < 0.01f)
        return 0;
    if (d < 0.0f)
        return -1;
    return d > 0.0f ? 1 : 0;
}

// @func 0x0085d560
// Builds the levels of the search map around pNavMesh.  Without bForce nothing is done when the
// mesh is already part of the map.
bool BuildSearchMap(Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh, bool bForce)
{
    if (pNavMesh == NULL) {
        RECON_ASSERT_FAIL("pNavMesh != NULL", SEARCH_MAP_BUILD_FILE, "BuildSearchMap", "", 0xa2);
        return false;
    }
    if (pNavMesh->m_pSearchMapGrid == NULL)
        return false;
    sub_085b410(pMap);
    if (!bForce && sub_085db70(pMap, pNavMesh))
        return false;
    pMap->m_numLevels = 0;
    Info arrNavMeshInfos[kMaxNumSearchMapNavMeshs];
    int32_t numInfos = 0;
    sub_085dcb0(pNavMesh, arrNavMeshInfos, &numInfos, kMaxNumSearchMapNavMeshs);
    pMap->field_04 = 0;
    pMap->field_44 = 0;
    pMap->field_45 = 0;
    CalculateNavMeshsLevelInfo2(pMap, arrNavMeshInfos, numInfos);
    RECON_ASSERT(sub_085db70(pMap, pNavMesh), "FindLinkedNavMesh(pNavMesh)", SEARCH_MAP_BUILD_FILE,
                 "BuildSearchMap", 0xc0);
    for (int32_t i = 0; i < pMap->m_numLevels; ++i)
        sub_085c5b0(pMap, i)->sub_084de60();
    pMap->field_48e0 = sub_085cc40(pMap);
    if (pMap->field_48e8 != NULL)
        sub_0c6b090(pMap->field_48e8, 0, 0);
    if (pMap->field_48f0 != NULL)
        sub_0c6b090(pMap->field_48f0, 0, 0);
    if (pMap->field_48f8 != NULL)
        sub_0c6b090(pMap->field_48f8, 0, 0);
    pMap->field_08 = 0;
    pMap->field_48e8 = NULL;
    pMap->field_48f0 = NULL;
    pMap->field_48f8 = NULL;
    pMap->field_4900[0] = false;
    pMap->field_4900[1] = false;
    pMap->field_4900[2] = false;
    sub_085b410(pMap);
    RECON_ASSERT(sub_085db70(pMap, pNavMesh), "FindLinkedNavMesh(pNavMesh)", SEARCH_MAP_BUILD_FILE,
                 "BuildSearchMap", 0xf5);
    return true;
}

// @func 0x0085db70
// 'FindLinkedNavMesh' [N]: pNavMesh is one of the linked meshes of a level of the map.
bool sub_085db70(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh)
{
    if (pNavMesh == NULL)
        return false;
    for (int64_t iLevel = 0; iLevel < pMap->m_numLevels; ++iLevel) {
        const Unk_SearchMapLevel& level = pMap->m_levels[iLevel];
        RECON_ASSERT((uint32_t)level.m_numLinkedNavMeshs <= (uint32_t)kMaxNumNavMeshsInLevel,
                     "m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                     SEARCH_MAP_BUILD_FILE, "FindLinkedNavMesh", 0x100);
        RECON_ASSERT(level.m_levelId >= 0, "m_iLevelId >= 0", SEARCH_MAP_BUILD_FILE, "FindLinkedNavMesh", 0x101);
        for (int64_t i = 0; i < level.m_numLinkedNavMeshs; ++i) {
            if (sub_08990d0(&level.m_entries[i].m_hMesh) == pNavMesh)
                return true;
        }
    }
    return false;
}

// @func 0x0085dcb0
// 'TraverseAllLinkedNavMesh' [N]: fills arrNavMeshInfos starting with pNavMesh.
void sub_085dcb0(const Unk_NavMesh* pNavMesh, Info* arrNavMeshInfos, int32_t* pNumInfos, int32_t iMaxNumNavMeshs)
{
    const Unk_NavMesh* arrStart[1];
    arrStart[0] = pNavMesh;
    *pNumInfos = 0;
    sub_085e730(arrStart, 1, 0, 8, arrNavMeshInfos, pNumInfos, iMaxNumNavMeshs);
    if (*pNumInfos > 0) {
        RECON_ASSERT(sub_08990d0(&arrNavMeshInfos[0].m_basicInfo.m_hMesh) == pNavMesh,
                     "arrNavMeshInfos[0].m_basicInfo.m_hNavMesh.ToNavMesh() == pNavMesh",
                     SEARCH_MAP_BUILD_FILE, "TraverseAllLinkedNavMesh", 0x165);
    }
}

// @func 0x0085dd40
void CalculateNavMeshsLevelInfo2(Unk_SearchMap* pMap, Info* arrNavMeshInfos, int32_t iNumNavMeshs)
{
    RECON_ASSERT(arrNavMeshInfos != NULL, "arrNavMeshInfos != NULL", SEARCH_MAP_BUILD_FILE,
                 "CalculateNavMeshsLevelInfo2", 0x224);
    RECON_ASSERT(iNumNavMeshs <= kMaxNumSearchMapNavMeshs, "iNumNavMeshs <= kMaxNumSearchMapNavMeshs",
                 SEARCH_MAP_BUILD_FILE, "CalculateNavMeshsLevelInfo2", 0x225);
    sub_085d340(pMap, arrNavMeshInfos, iNumNavMeshs);
    sub_085d370(pMap, arrNavMeshInfos, iNumNavMeshs);

    Info* arrRemaining[kMaxNumSearchMapNavMeshs];
    for (int32_t i = 0; i < kMaxNumSearchMapNavMeshs; ++i)
        arrRemaining[i] = NULL;
    for (uint32_t i = 0; i < (uint32_t)iNumNavMeshs; ++i)
        arrRemaining[i] = &arrNavMeshInfos[i];
    if ((uint32_t)iNumNavMeshs >= 2) {
        ScopedTempAllocator alloc("", 0, "");
        const uint64_t bufferSize = (uint64_t)(uint32_t)iNumNavMeshs * 8;
        int32_t* istack = (int32_t*)operator new[](bufferSize);
        sub_085fc00(arrRemaining, iNumNavMeshs, sub_085d480, istack, (uint32_t)bufferSize);
    }

    Unk_SearchMapMergeInfo mergeInfo;
    mergeInfo.m_levels[0].m_numEntries = 0;
    mergeInfo.m_levels[1].m_numEntries = 0;
    mergeInfo.m_levels[2].m_numEntries = 0;
    mergeInfo.m_numLevels = 0;
    for (int32_t numRemainingInfos = iNumNavMeshs; numRemainingInfos > 0; --numRemainingInfos) {
        int32_t usedInfoIndex = -1;
        TryMergeNavMeshToLevels(pMap, &mergeInfo, arrRemaining, numRemainingInfos, &usedInfoIndex);
        RECON_ASSERT(usedInfoIndex >= 0 && usedInfoIndex < numRemainingInfos,
                     "usedInfoIndex >= 0 && usedInfoIndex < numRemainingInfos", SEARCH_MAP_BUILD_FILE,
                     "CalculateNavMeshsLevelInfo2", 0x23b);
        for (uint32_t i = usedInfoIndex; i < (uint32_t)(numRemainingInfos - 1); ++i)
            arrRemaining[i] = arrRemaining[i + 1];
    }

    RECON_ASSERT(pMap->m_numLevels == 0, "m_iNumNavMeshsLevels == 0", SEARCH_MAP_BUILD_FILE,
                 "CalculateNavMeshsLevelInfo2", 0x244);
    for (uint32_t i = 0; i < (uint32_t)mergeInfo.m_numLevels; ++i) {
        pMap->m_levels[pMap->m_numLevels].SetupLevelWithNavMeshs(
            pMap->m_numLevels, (const Unk_SearchMapNavMeshInfo* const*)mergeInfo.m_levels[i].m_entries,
            mergeInfo.m_levels[i].m_numEntries);
        ++pMap->m_numLevels;
        RECON_ASSERT(pMap->m_numLevels <= kMaxNumSearchMapLevels,
                     "m_iNumNavMeshsLevels <= kMaxNumSearchMapLevels && \"more than 4 levels? need figure out how to fit search-map\"",
                     SEARCH_MAP_BUILD_FILE, "CalculateNavMeshsLevelInfo2", 0x24e);
    }
    sub_0971790(pMap, mergeInfo);
}

// @func 0x0085e510
// 'FindLinkedNavMesh' [N]: pNavMesh is one of the linked meshes of the level.
bool sub_085e510(const Unk_SearchMapLevel* pLevel, const Unk_NavMesh* pNavMesh)
{
    RECON_ASSERT(pNavMesh != NULL, "pNavMesh != NULL", SEARCH_MAP_BUILD_FILE, "FindLinkedNavMesh", 0xff);
    RECON_ASSERT((uint32_t)pLevel->m_numLinkedNavMeshs <= (uint32_t)kMaxNumNavMeshsInLevel,
                 "m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_BUILD_FILE, "FindLinkedNavMesh", 0x100);
    RECON_ASSERT(pLevel->m_levelId >= 0, "m_iLevelId >= 0", SEARCH_MAP_BUILD_FILE, "FindLinkedNavMesh", 0x101);
    for (int64_t i = 0; i < pLevel->m_numLinkedNavMeshs; ++i) {
        if (sub_08990d0(&pLevel->m_entries[i].m_hMesh) == pNavMesh)
            return true;
    }
    return false;
}

// @func 0x0085e620
// pNavMesh is in the array.
bool sub_085e620(const Unk_NavMesh* pNavMesh, const Unk_NavMesh* const* arrNavMeshs, int32_t numNavMeshs)
{
    for (int32_t i = 0; i < numNavMeshs; ++i) {
        if (arrNavMeshs[i] == pNavMesh)
            return true;
    }
    return false;
}

// @func 0x0085e650
// pNavMesh has an info.
bool sub_085e650(const Unk_NavMesh* pNavMesh, const Info* arrNavMeshInfos, int32_t numInfos)
{
    return sub_085e6c0(pNavMesh, arrNavMeshInfos, numInfos) != -1;
}

// @func 0x0085e6c0
// Index of the info of pNavMesh, -1 if none.
int32_t sub_085e6c0(const Unk_NavMesh* pNavMesh, const Info* arrNavMeshInfos, int32_t numInfos)
{
    const Unk_NavMeshHandle h = MakeHandle(pNavMesh);
    for (int64_t i = 0; i < numInfos; ++i) {
        if (SameHandle(arrNavMeshInfos[i].m_basicInfo.m_hMesh, h))
            return (int32_t)i;
    }
    return -1;
}

// @func 0x0085e730
// 'TraverseAllLinkedNavMeshInternal' [N]: adds an info for each mesh of the array, collects the
// meshes they link to (nav links of meshes with a search grid, traversal action packs) that are
// not known yet, and recurses on those one step deeper.
void sub_085e730(const Unk_NavMesh* const* arrNavMeshs, int32_t numNavMeshs, int32_t depth, int32_t maxDepth,
                 Info* arrNavMeshInfos, int32_t* pNumInfos, int32_t iMaxNumNavMeshs)
{
    if (*pNumInfos >= iMaxNumNavMeshs || numNavMeshs <= 0 || depth >= maxDepth)
        return;
    const Unk_NavMesh* arrNextNavMeshs[kMaxNumSearchMapNavMeshs];
    int32_t numNextNavMeshs = 0;
    for (int32_t i = 0; i < numNavMeshs; ++i) {
        const Unk_NavMesh* pNavMesh = arrNavMeshs[i];
        Info& info = arrNavMeshInfos[*pNumInfos];
        info.m_basicInfo.m_hMesh = MakeHandle(pNavMesh);
        sub_085ef00(&info);
        ++*pNumInfos;
        for (uint32_t j = 0; numNextNavMeshs < kMaxNumSearchMapNavMeshs && j < (uint32_t)info.m_linkInfo.m_numNavLinks; ++j) {
            const Unk_NavMesh* pLinkMesh = info.m_linkInfo.GetNavLinkDestMesh(j);
            if (pLinkMesh == NULL || pLinkMesh->m_pSearchMapGrid == NULL)
                continue;
            RECON_ASSERT(pLinkMesh != pNavMesh, "pLinkMesh != pNavMesh", SEARCH_MAP_BUILD_FILE,
                         "TraverseAllLinkedNavMeshInternal", 0x1d7);
            if (!sub_085e620(pLinkMesh, arrNavMeshs, numNavMeshs) &&
                !sub_085e620(pLinkMesh, arrNextNavMeshs, numNextNavMeshs) &&
                !sub_085e650(pLinkMesh, arrNavMeshInfos, *pNumInfos))
                arrNextNavMeshs[numNextNavMeshs++] = pLinkMesh;
        }
        for (uint32_t j = 0; numNextNavMeshs < kMaxNumSearchMapNavMeshs && j < (uint32_t)info.m_linkInfo.m_numActionPackLinks; ++j) {
            const Unk_NavMesh* pApMesh = info.m_linkInfo.GetActionPackDestMesh(j);
            const Unk_ActionPack* pAp = info.m_linkInfo.GetActionPackLink(j);
            if (pApMesh == NULL || pAp == NULL)
                continue;
            RECON_ASSERT(pAp->m_type == Unk_ActionPack::kTraversalActionPack,
                         "pAp->GetType() == ActionPack::kTraversalActionPack", SEARCH_MAP_BUILD_FILE,
                         "TraverseAllLinkedNavMeshInternal", 0x1f3);
            if (!sub_085e620(pApMesh, arrNavMeshs, numNavMeshs) &&
                !sub_085e620(pApMesh, arrNextNavMeshs, numNextNavMeshs) &&
                !sub_085e650(pApMesh, arrNavMeshInfos, *pNumInfos))
                arrNextNavMeshs[numNextNavMeshs++] = pApMesh;
        }
        RECON_ASSERT(iMaxNumNavMeshs <= kMaxNumSearchMapNavMeshs, "iMaxNumNavMeshs <= kMaxNumSearchMapNavMeshs",
                     SEARCH_MAP_BUILD_FILE, "TraverseAllLinkedNavMeshInternal", 0x206);
        if (*pNumInfos >= iMaxNumNavMeshs)
            break;
    }
    if (*pNumInfos >= iMaxNumNavMeshs)
        return;
    RECON_ASSERT(numNextNavMeshs <= kMaxNumSearchMapNavMeshs, "numNextNavMeshs <= kMaxNumSearchMapNavMeshs",
                 SEARCH_MAP_BUILD_FILE, "TraverseAllLinkedNavMeshInternal", 0x20d);
    if (numNextNavMeshs > 0)
        sub_085e730(arrNextNavMeshs, numNextNavMeshs, depth + 1, maxDepth, arrNavMeshInfos, pNumInfos,
                    iMaxNumNavMeshs);
}

// @func 0x0085ef00
// 'BuildNavmeshBasicLinkInfo' [N]: the nav links of the mesh to meshes with a search grid (at
// most 8), then the traversal action packs registered on its polys that lead to another mesh
// with a search grid (at most 8 more are looked for).
void sub_085ef00(Info* pInfo)
{
    const Unk_NavMesh* pNavMesh = sub_08990d0(&pInfo->m_basicInfo.m_hMesh);
    RECON_ASSERT(pNavMesh != NULL, "pNavMesh != NULL", SEARCH_MAP_BUILD_FILE, "BuildNavmeshBasicLinkInfo", 0x16d);
    const uint64_t numLinks = pNavMesh->m_linkCount;
    for (uint64_t i = 0; i < numLinks; ++i) {
        Unk_NavMeshHandle hLink = GetLink(pNavMesh, i).m_hMesh;
        const Unk_NavMesh* pLinkMesh = sub_08990d0(&hLink);
        if (pLinkMesh == NULL || pLinkMesh->m_pSearchMapGrid == NULL)
            continue;
        RECON_ASSERT(pLinkMesh != pNavMesh, "pLinkMesh != pNavMesh", SEARCH_MAP_BUILD_FILE,
                     "BuildNavmeshBasicLinkInfo", 0x178);
        pInfo->m_linkInfo.AddNavLinkInfo(pLinkMesh, (int32_t)i);
        if (pInfo->m_linkInfo.m_numNavLinks >= kMaxNumNavLink)
            break;
    }
    const uint64_t numPolys = pNavMesh->m_numPolys;
    for (uint64_t i = 0; i < numPolys; ++i) {
        const Unk_NavPoly& poly = GetPoly(pNavMesh, i);
        const Unk_ActionPack* pAp = poly.m_pRegisteredAps;
        // UNRESOLVED: why the list is skipped when its first pack has an unknown type.
        if (pAp == NULL || strcmp(ActionPackTypeName(pAp->m_type), "???") == 0)
            continue;
        for (; pAp != NULL; pAp = pAp->m_pNextRegistered) {
            if (pAp->m_type != Unk_ActionPack::kTraversalActionPack)
                continue;
            const Unk_NavPoly* pPoly = ((const TraversalActionPack*)pAp)->sub_0891ae0();
            if (pPoly == NULL || pPoly == &poly)
                continue;
            Unk_NavMeshHandle hMesh;
            hMesh.m_id = pPoly->m_meshId;
            const Unk_NavMesh* pLinkMesh = sub_08990d0(&hMesh);
            RECON_ASSERT(pLinkMesh != NULL, "pLinkMesh != NULL", SEARCH_MAP_BUILD_FILE,
                         "BuildNavmeshBasicLinkInfo", 0x198);
            if (pLinkMesh == pNavMesh || pLinkMesh->m_pSearchMapGrid == NULL)
                continue;
            pInfo->m_linkInfo.AddActionPackLinkInfo(pLinkMesh, pAp);
            if (pInfo->m_linkInfo.m_numActionPackLinks >= 8)
                break;
        }
        if (pInfo->m_linkInfo.m_numActionPackLinks >= 8)
            break;
    }
}

// @func 0x0085f1f0
// Puts one of the infos into a level: first into a level holding a mesh it merges well with
// (NavMeshInfoGoodMergedInSameLevel), else into a level none of whose meshes it conflicts with
// (NavMeshInfoNoMergedInSameLevel), else the first info into a new level (or the top level when
// all are used).  *pUsedInfoIndex receives the index of the info placed.
void TryMergeNavMeshToLevels(Unk_SearchMap* pMap, Unk_SearchMapMergeInfo* pMergeInfo, Info* const* arrInfos,
                             int32_t numInfos, int32_t* pUsedInfoIndex)
{
    RECON_ASSERT(numInfos > 0, "numInfos > 0", SEARCH_MAP_BUILD_FILE, "TryMergeNavMeshToLevels", 0x258);
    Unk_SearchMapMergeInfo& mergeInfo = *pMergeInfo;
    for (uint32_t iLevel = 0; iLevel < (uint32_t)mergeInfo.m_numLevels; ++iLevel) {
        Unk_SearchMapMergeInfo::Level& singleLevel = mergeInfo.m_levels[iLevel];
        for (uint32_t iInfo = 0; iInfo < (uint32_t)numInfos; ++iInfo) {
            Info* pInfo = arrInfos[iInfo];
            for (uint32_t i = 0; i < (uint32_t)singleLevel.m_numEntries; ++i) {
                if (NavMeshInfoGoodMergedInSameLevel(pMap, (const Info*)singleLevel.m_entries[i], pInfo)) {
                    singleLevel.m_entries[singleLevel.m_numEntries++] = pInfo;
                    RECON_ASSERT(singleLevel.m_numEntries <= kMaxNumNavMeshsInLevel,
                                 "singleLevel.m_numInfos <= kMaxNumNavMeshsInLevel", SEARCH_MAP_BUILD_FILE,
                                 "TryMergeNavMeshToLevels", 0x266);
                    *pUsedInfoIndex = iInfo;
                    return;
                }
            }
        }
    }
    for (uint32_t iInfo = 0; iInfo < (uint32_t)numInfos; ++iInfo) {
        Info* pInfo = arrInfos[iInfo];
        for (uint32_t iLevel = 0; iLevel < (uint32_t)mergeInfo.m_numLevels; ++iLevel) {
            Unk_SearchMapMergeInfo::Level& singleLevel = mergeInfo.m_levels[iLevel];
            bool conflict = false;
            for (uint32_t i = 0; i < (uint32_t)singleLevel.m_numEntries; ++i) {
                if (NavMeshInfoNoMergedInSameLevel(pMap, (const Info*)singleLevel.m_entries[i], pInfo)) {
                    conflict = true;
                    break;
                }
            }
            if (!conflict) {
                singleLevel.m_entries[singleLevel.m_numEntries++] = pInfo;
                RECON_ASSERT(singleLevel.m_numEntries <= kMaxNumNavMeshsInLevel,
                             "singleLevel.m_numInfos <= kMaxNumNavMeshsInLevel", SEARCH_MAP_BUILD_FILE,
                             "TryMergeNavMeshToLevels", 0x27a);
                *pUsedInfoIndex = iInfo;
                return;
            }
        }
    }
    if (mergeInfo.m_numLevels >= kMaxNumSearchMapLevels) {
        Unk_SearchMapMergeInfo::Level& topLevel = mergeInfo.m_levels[kMaxNumSearchMapLevels - 1];
        topLevel.m_entries[topLevel.m_numEntries++] = arrInfos[0];
        RECON_ASSERT(topLevel.m_numEntries <= kMaxNumNavMeshsInLevel, "topLevel.m_numInfos <= kMaxNumNavMeshsInLevel",
                     SEARCH_MAP_BUILD_FILE, "TryMergeNavMeshToLevels", 0x286);
        *pUsedInfoIndex = 0;
        return;
    }
    Unk_SearchMapMergeInfo::Level& newLevel = mergeInfo.m_levels[mergeInfo.m_numLevels];
    newLevel.m_entries[newLevel.m_numEntries++] = arrInfos[0];
    RECON_ASSERT(newLevel.m_numEntries <= kMaxNumNavMeshsInLevel, "newLevel.m_numInfos <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_BUILD_FILE, "TryMergeNavMeshToLevels", 0x28e);
    *pUsedInfoIndex = 0;
    ++mergeInfo.m_numLevels;
}

// @func 0x0085f5b0
// An info of the level merges well with pInfo.
bool sub_085f5b0(Unk_SearchMap* pMap, const Unk_SearchMapMergeInfo::Level* pLevel, const Info* pInfo)
{
    for (uint32_t i = 0; i < (uint32_t)pLevel->m_numEntries; ++i) {
        if (NavMeshInfoGoodMergedInSameLevel(pMap, (const Info*)pLevel->m_entries[i], pInfo))
            return true;
    }
    return false;
}

// @func 0x0085f610
// An info of the level conflicts with pInfo.
bool sub_085f610(Unk_SearchMap* pMap, const Unk_SearchMapMergeInfo::Level* pLevel, const Info* pInfo)
{
    for (uint32_t i = 0; i < (uint32_t)pLevel->m_numEntries; ++i) {
        if (NavMeshInfoNoMergedInSameLevel(pMap, (const Info*)pLevel->m_entries[i], pInfo))
            return true;
    }
    return false;
}

// Index of the first nav link / action pack link of pInfo leading to pMesh, -1 if none
// (inlined in both merge tests).
static inline int32_t FindNavLinkTo(const Info* pInfo, const Unk_NavMesh* pMesh)
{
    for (uint32_t i = 0; i < (uint32_t)pInfo->m_linkInfo.m_numNavLinks; ++i) {
        if (pInfo->m_linkInfo.GetNavLinkDestMesh(i) == pMesh)
            return i;
    }
    return -1;
}
static inline int32_t FindApLinkTo(const Info* pInfo, const Unk_NavMesh* pMesh)
{
    for (uint32_t i = 0; i < (uint32_t)pInfo->m_linkInfo.m_numActionPackLinks; ++i) {
        if (pInfo->m_linkInfo.GetActionPackDestMesh(i) == pMesh)
            return i;
    }
    return -1;
}

// @func 0x0085f670
// pInfo1 belongs in the level of pInfo0: their boxes are within 2 m vertically, pInfo0 links to
// pInfo1's mesh, and the bottoms (and the other box's top) are within 1 m.
bool NavMeshInfoGoodMergedInSameLevel(Unk_SearchMap* /*pMap*/, const Info* pInfo0, const Info* pInfo1)
{
    const Unk_NavMesh* pNavMesh0 = sub_08990d0(&pInfo0->m_basicInfo.m_hMesh);
    const Unk_NavMesh* pNavMesh1 = sub_08990d0(&pInfo1->m_basicInfo.m_hMesh);
    RECON_ASSERT(pNavMesh0 != NULL && pNavMesh1 != NULL, "pNavMesh0 != NULL && pNavMesh1 != NULL",
                 SEARCH_MAP_BUILD_FILE, "NavMeshInfoGoodMergedInSameLevel", 0x2ea);
    const __m128 min0 = pInfo0->m_basicInfo.m_20.m;
    const __m128 max0 = pInfo0->m_basicInfo.m_30.m;
    const __m128 min1 = pInfo1->m_basicInfo.m_20.m;
    const __m128 max1 = pInfo1->m_basicInfo.m_30.m;
    const __m128 d0 = UnkV_Abs(UnkV_Splat1(_mm_sub_ps(min0, max1)));
    const __m128 d1 = UnkV_Abs(UnkV_Splat1(_mm_sub_ps(max0, min1)));
    if (_mm_cvtss_f32(_mm_max_ps(d0, d1)) > 2.0f)
        return false;
    const int32_t iNavLink = FindNavLinkTo(pInfo0, pNavMesh1);
    const int32_t iApLink = FindApLinkTo(pInfo0, pNavMesh1);
    if (iNavLink == -1 && iApLink == -1)
        return false;
    return (fabsf(LaneY(_mm_sub_ps(min0, min1))) < 1.0f && _mm_cvtss_f32(d1) < 1.0f) ||
           (fabsf(LaneY(_mm_sub_ps(min1, min0))) < 1.0f && fabsf(LaneY(_mm_sub_ps(max1, min0))) < 1.0f);
}

// @func 0x0085f900
// pInfo1 must not share a level with pInfo0: their boxes are more than 2 m apart vertically,
// pInfo1's box lies inside pInfo0's in x and z, and pInfo0 has no link to pInfo1's mesh unless
// the bottoms (and the other box's top) are within 1 m.
bool NavMeshInfoNoMergedInSameLevel(Unk_SearchMap* /*pMap*/, const Info* pInfo0, const Info* pInfo1)
{
    const Unk_NavMesh* pNavMesh0 = sub_08990d0(&pInfo0->m_basicInfo.m_hMesh);
    const Unk_NavMesh* pNavMesh1 = sub_08990d0(&pInfo1->m_basicInfo.m_hMesh);
    RECON_ASSERT(pNavMesh0 != NULL && pNavMesh1 != NULL, "pNavMesh0 != NULL && pNavMesh1 != NULL",
                 SEARCH_MAP_BUILD_FILE, "NavMeshInfoNoMergedInSameLevel", 0x2b4);
    const __m128 min0 = pInfo0->m_basicInfo.m_20.m;
    const __m128 max0 = pInfo0->m_basicInfo.m_30.m;
    const __m128 min1 = pInfo1->m_basicInfo.m_20.m;
    const __m128 max1 = pInfo1->m_basicInfo.m_30.m;
    const __m128 d0 = UnkV_Abs(UnkV_Splat1(_mm_sub_ps(min0, max1)));
    const __m128 d1 = UnkV_Abs(UnkV_Splat1(_mm_sub_ps(max0, min1)));
    if (!(_mm_cvtss_f32(_mm_max_ps(d0, d1)) > 2.0f))
        return false;
    // x and z only: y replaced by -1 / +1 on both sides.
    const __m128 yLo = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
    if ((_mm_movemask_ps(_mm_cmple_ps(_mm_blend_ps(min0, yLo, 2), _mm_blend_ps(min1, yLo, 2))) & 7) != 7)
        return false;
    const __m128 yHi = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    if ((_mm_movemask_ps(_mm_cmple_ps(_mm_blend_ps(max1, yHi, 2), _mm_blend_ps(max0, yHi, 2))) & 7) != 7)
        return false;
    const int32_t iNavLink = FindNavLinkTo(pInfo0, pNavMesh1);
    const int32_t iApLink = FindApLinkTo(pInfo0, pNavMesh1);
    if (iNavLink == -1 && iApLink == -1)
        return true;
    if ((fabsf(LaneY(_mm_sub_ps(min0, min1))) < 1.0f && _mm_cvtss_f32(d1) < 1.0f) ||
        (fabsf(LaneY(_mm_sub_ps(min1, min0))) < 1.0f && fabsf(LaneY(_mm_sub_ps(max1, min0))) < 1.0f))
        return false;
    return true;
}

// @func 0x0085fc00
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line 0x4f) for
// the info pointers, as in msg-mem.cpp (0xc86420): Numerical Recipes sort with median of three,
// insertion sort below 7 elements and an explicit index stack; the comparator gets the elements.
void sub_085fc00(Info** arr, uint32_t n, int32_t (*cmp)(const Info*, const Info*), int32_t* istack,
                 uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t jstack = 0; // Q14: declared before l, matching the zeroing order
    int32_t l = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                Info* const a = arr[j];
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
            Info* t = arr[k];
            arr[k] = arr[l + 1];
            arr[l + 1] = t;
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
            Info* const a = arr[l + 1];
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
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", BIGSORT_H_FILE, "QuickSort", 0x4f);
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
