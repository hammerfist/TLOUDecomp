// shared/src/gamelib/gameplay/ai/search-map-portal.cpp (TU 996, 0x970280..0x972562, 13 functions;
// 13 reconstructed here).  Reconstruction by o55-gai-2.  Path from the assert strings.
//
// Search map portals: a portal joins two nav meshes (across a nav link, or through a traversal
// action pack, "tap").  BuildNavLinkPortal / BuildTapPortal fill the full portal
// (Unk_SearchMapFullPortal, unk/search-map.h) from the poly indices, 0x970870 computes the cell
// rectangles of both sides on their search grids, and 0x972370 converts it to the compact
// portal stored in the search map level (Unk_SearchMapPortal).
//
// Names with image evidence: BuildNavLinkPortal, BuildTapPortal, HasSameOrReverseTap (assert
// function names in this file), AddTemporaryPortals (DB).
//
#include <stdint.h>

#include "unk/assert.h"
#include "unk/gamelib-script.h"   // sub_0898520 / sub_0898540 (action pack handle)
#include "unk/nav.h"
#include "unk/search-map.h"

#define SEARCH_MAP_PORTAL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-portal.cpp"
#define NAV_MESH_H ".\\gamelib/gameplay/nav/nav-mesh.h"

// Type value of a traversal action pack ('ActionPack::kTraversalActionPack' [N assert text],
// value [V] 0x970d07).
static const uint32_t kTraversalActionPack = 0xac710201;

// Inlined nav-mesh.h accessor (as in nav-mesh-util.cpp).
static inline Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, uint32_t i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}

// INFERRED: unk/nav.h declares Unk_ActionPack::vf_40 as void; 0x970da9 uses its result as an
// action pack pointer (compared with the other pack).  Called through the vtable here; the
// return type is proposed for nav.h in the report.
static inline const Unk_ActionPack* ApVf40(const Unk_ActionPack* pAp)
{
    typedef const Unk_ActionPack* (*Fn)(const Unk_ActionPack*);
    return (*(Fn const* const*)pAp)[0x40 / 8](pAp);
}

// @func 0x00970280
// Runs the GetPoly checks of the first poly of each side when both flags are set and both
// meshes resolve; always returns true.  UNRESOLVED: original name (a validation).
bool Unk_SearchMapFullPortal::sub_0970280() const
{
    if (m_38 && m_39) {
        Unk_NavMesh* pSrcMesh = sub_08990d0(&m_hSrcMesh);
        Unk_NavMesh* pDstMesh = sub_08990d0(&m_hDstMesh);
        if (pSrcMesh && pDstMesh) {
            GetPoly(pSrcMesh, m_iSrcPoly0);
            GetPoly(pDstMesh, m_iDstPoly0);
        }
    }
    return true;
}

// @func 0x00970350
// Name: 'BuildNavLinkPortal' [string-evidence: assert function name].  Two polys per side.
void Unk_SearchMapFullPortal::BuildNavLinkPortal(const Unk_SearchMapLevel* pLevel)
{
    m_iNumDstPortalPoly = 0;
    m_iNumSrcPortalPoly = 0;
    m_valid = false;
    Unk_NavMesh* pSrcMesh = sub_08990d0(&m_hSrcMesh);
    Unk_NavMesh* pDstMesh = sub_08990d0(&m_hDstMesh);
    if (!pSrcMesh || !pDstMesh)
        return;

    int32_t i = m_iNumSrcPortalPoly++;
    m_srcPolys[i] = NavPolyHandle(GetPoly(pSrcMesh, m_iSrcPoly0)).m_id;
    i = m_iNumSrcPortalPoly++;
    m_srcPolys[i] = NavPolyHandle(GetPoly(pSrcMesh, m_iSrcPoly1)).m_id;
    RECON_ASSERT(m_iNumSrcPortalPoly <= kMaxNumPortalPolys, "m_iNumSrcPortalPoly <= kMaxNumPortalPolys",
                 SEARCH_MAP_PORTAL_FILE, "BuildNavLinkPortal", 0x48);
    m_srcLevelId = pLevel->m_levelId;

    i = m_iNumDstPortalPoly++;
    m_dstPolys[i] = NavPolyHandle(GetPoly(pDstMesh, m_iDstPoly0)).m_id;
    i = m_iNumDstPortalPoly++;
    m_dstPolys[i] = NavPolyHandle(GetPoly(pDstMesh, m_iDstPoly1)).m_id;
    RECON_ASSERT(m_iNumDstPortalPoly <= kMaxNumPortalPolys, "m_iNumDstPortalPoly <= kMaxNumPortalPolys",
                 SEARCH_MAP_PORTAL_FILE, "BuildNavLinkPortal", 0x4d);
    m_dstLevelId = pLevel->m_levelId;

    m_38 = true;
    m_39 = true;
    if (m_iNumSrcPortalPoly > 0 && m_iNumDstPortalPoly > 0 && m_srcLevelId >= 0 && m_dstLevelId >= 0)
        m_valid = true;
}

// @func 0x00970650
// Name: 'BuildTapPortal' [string-evidence: assert function name].  One poly per side.
void Unk_SearchMapFullPortal::BuildTapPortal(const Unk_SearchMapLevel* pLevel)
{
    m_iNumDstPortalPoly = 0;
    m_iNumSrcPortalPoly = 0;
    m_valid = false;
    Unk_NavMesh* pSrcMesh = sub_08990d0(&m_hSrcMesh);
    Unk_NavMesh* pDstMesh = sub_08990d0(&m_hDstMesh);
    if (!pSrcMesh || !pDstMesh)
        return;

    int32_t i = m_iNumSrcPortalPoly++;
    m_srcPolys[i] = NavPolyHandle(GetPoly(pSrcMesh, m_iSrcPoly0)).m_id;
    RECON_ASSERT(m_iNumSrcPortalPoly <= kMaxNumPortalPolys, "m_iNumSrcPortalPoly <= kMaxNumPortalPolys",
                 SEARCH_MAP_PORTAL_FILE, "BuildTapPortal", 0x68);
    m_srcLevelId = pLevel->m_levelId;

    i = m_iNumDstPortalPoly++;
    m_dstPolys[i] = NavPolyHandle(GetPoly(pDstMesh, m_iDstPoly0)).m_id;
    RECON_ASSERT(m_iNumDstPortalPoly <= kMaxNumPortalPolys, "m_iNumDstPortalPoly <= kMaxNumPortalPolys",
                 SEARCH_MAP_PORTAL_FILE, "BuildTapPortal", 0x6c);
    m_dstLevelId = pLevel->m_levelId;

    m_38 = true;
    m_39 = true;
    if (m_iNumSrcPortalPoly > 0 && m_iNumDstPortalPoly > 0 && m_srcLevelId >= 0 && m_dstLevelId >= 0)
        m_valid = true;
}

// @func 0x00970870
// Cell rectangle of each side: the union of the cells of the corners of its polys on the
// side's search grid, then Validate.  The mesh is not tested for NULL before its grid is read
// (kept as compiled).  UNRESOLVED: original name.
void Unk_SearchMapFullPortal::sub_0970870()
{
    Unk_NavMeshHandle hSrc = m_hSrcMesh;
    Unk_NavMesh* pSrcMesh = sub_08990d0(&hSrc);
    if (m_iNumSrcPortalPoly > 0) {
        Unk_SearchMapGrid* pGrid = pSrcMesh->m_pSearchMapGrid;
        bool bFirst = true;
        for (int32_t i = 0; i < m_iNumSrcPortalPoly; i++) {
            Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)&m_srcPolys[i]);
            if (!pPoly)
                continue;
            Unk_Vec4 minLs = sub_089b600(pPoly);
            Unk_Vec4 maxLs = sub_089b730(pPoly);
            int32_t x0 = -1, z0 = -1, x1 = -1, z1 = -1;
            sub_0855d30(pGrid, minLs, &x0, &z0);
            sub_0855d30(pGrid, maxLs, &x1, &z1);
            if (bFirst) {
                bFirst = false;
                m_srcRect.m_iMinX = x0;
                m_srcRect.m_iMaxX = x1;
                m_srcRect.m_iMinZ = z0;
                m_srcRect.m_iMaxZ = z1;
            } else {
                m_srcRect.m_iMinX = m_srcRect.m_iMinX <= x0 ? m_srcRect.m_iMinX : x0;
                m_srcRect.m_iMaxX = m_srcRect.m_iMaxX >= x1 ? m_srcRect.m_iMaxX : x1;
                m_srcRect.m_iMinZ = m_srcRect.m_iMinZ <= z0 ? m_srcRect.m_iMinZ : z0;
                m_srcRect.m_iMaxZ = m_srcRect.m_iMaxZ >= z1 ? m_srcRect.m_iMaxZ : z1;
            }
        }
    }
    m_srcRect.Validate();

    Unk_NavMeshHandle hDst = m_hDstMesh;
    Unk_NavMesh* pDstMesh = sub_08990d0(&hDst);
    if (m_iNumDstPortalPoly > 0) {
        Unk_SearchMapGrid* pGrid = pDstMesh->m_pSearchMapGrid;
        bool bFirst = true;
        for (int32_t i = 0; i < m_iNumDstPortalPoly; i++) {
            Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)&m_dstPolys[i]);
            if (!pPoly)
                continue;
            Unk_Vec4 minLs = sub_089b600(pPoly);
            Unk_Vec4 maxLs = sub_089b730(pPoly);
            int32_t x0 = -1, z0 = -1, x1 = -1, z1 = -1;
            sub_0855d30(pGrid, minLs, &x0, &z0);
            sub_0855d30(pGrid, maxLs, &x1, &z1);
            if (bFirst) {
                bFirst = false;
                m_dstRect.m_iMinX = x0;
                m_dstRect.m_iMaxX = x1;
                m_dstRect.m_iMinZ = z0;
                m_dstRect.m_iMaxZ = z1;
            } else {
                m_dstRect.m_iMinX = m_dstRect.m_iMinX <= x0 ? m_dstRect.m_iMinX : x0;
                m_dstRect.m_iMaxX = m_dstRect.m_iMaxX >= x1 ? m_dstRect.m_iMaxX : x1;
                m_dstRect.m_iMinZ = m_dstRect.m_iMinZ <= z0 ? m_dstRect.m_iMinZ : z0;
                m_dstRect.m_iMaxZ = m_dstRect.m_iMaxZ >= z1 ? m_dstRect.m_iMaxZ : z1;
            }
        }
    }
    m_dstRect.Validate();
}

// @func 0x00970c40
// True when other joins the same meshes with the same first source poly, or joins them in the
// reverse direction sharing a source poly with a destination poly.  INFERRED role.
bool Unk_SearchMapFullPortal::sub_0970c40(const Unk_SearchMapFullPortal& other) const
{
    Unk_NavMesh* pSrc = sub_08990d0(&m_hSrcMesh);
    Unk_NavMesh* pDst = sub_08990d0(&m_hDstMesh);
    Unk_NavMesh* pOtherSrc = sub_08990d0(&other.m_hSrcMesh);
    Unk_NavMesh* pOtherDst = sub_08990d0(&other.m_hDstMesh);
    if (pSrc == pOtherSrc && pDst == pOtherDst) {
        if (m_iSrcPoly0 == other.m_iSrcPoly0)
            return true;
    } else if (pDst == pOtherSrc && pSrc == pOtherDst) {
        if (m_iSrcPoly0 == other.m_iDstPoly0 || m_iSrcPoly0 == other.m_iDstPoly1)
            return true;
        if (other.m_iSrcPoly0 == m_iDstPoly0 || other.m_iSrcPoly0 == m_iDstPoly1)
            return true;
    }
    return false;
}

// @func 0x00970ce0
// Name: 'HasSameOrReverseTap' [string-evidence: assert function name].  True when both packs
// have the same handle, or either is the other's vf_40 pack.
bool HasSameOrReverseTap(const Unk_ActionPack* pAp0, const Unk_ActionPack* pAp1)
{
    bool result = false;
    if (pAp0 && pAp1) {
        RECON_ASSERT(pAp0->m_type == kTraversalActionPack, "pAp0->GetType() == ActionPack::kTraversalActionPack",
                     SEARCH_MAP_PORTAL_FILE, "HasSameOrReverseTap", 0xdc);
        RECON_ASSERT(pAp1->m_type == kTraversalActionPack, "pAp1->GetType() == ActionPack::kTraversalActionPack",
                     SEARCH_MAP_PORTAL_FILE, "HasSameOrReverseTap", 0xdd);
        // Q14: Match the stack alignment of this argument.
        alignas(8) uint32_t hAp0;
        sub_0898520(&hAp0, pAp0);
        // Q14: Match the stack alignment of this argument.
        alignas(8) uint32_t hAp1;
        sub_0898520(&hAp1, pAp1);
        result = true;
        if (hAp1 != hAp0 && ApVf40(pAp0) != pAp1)
            result = ApVf40(pAp1) == pAp0;
    }
    return result;
}

// @func 0x00970dd0
// Both meshes of the portal resolve.  INFERRED: the full-portal twin of 0x970e20 (identical
// code, no callers).
bool Unk_SearchMapFullPortal::sub_0970dd0() const
{
    Unk_NavMeshHandle hSrc = m_hSrcMesh;
    Unk_NavMesh* pSrcMesh = sub_08990d0(&hSrc);
    Unk_NavMeshHandle hDst = m_hDstMesh;
    Unk_NavMesh* pDstMesh = sub_08990d0(&hDst);
    return pSrcMesh != NULL && pDstMesh != NULL;
}

// @func 0x00970e20
// Both meshes of the portal resolve (called on level portals by search-map-kick-job.cpp).
bool Unk_SearchMapPortal::sub_0970e20() const
{
    Unk_NavMeshHandle hSrc = m_hSrcMesh;
    Unk_NavMesh* pSrcMesh = sub_08990d0(&hSrc);
    Unk_NavMeshHandle hDst = m_hDstMesh;
    Unk_NavMesh* pDstMesh = sub_08990d0(&hDst);
    return pSrcMesh != NULL && pDstMesh != NULL;
}

// @func 0x00971790
// Tap portals of every level of the map from the merge info.  The assert function name is
// 'GenerateTapsPortals', also used by 0x971840: UNRESOLVED which one carries the name.
void sub_0971790(Unk_SearchMap* pMap, const Unk_SearchMapMergeInfo& mergeInfo)
{
    for (uint32_t iLevel = 0; iLevel < (uint32_t)pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = &pMap->m_levels[iLevel];
        RECON_ASSERT(iLevel < (uint32_t)mergeInfo.m_numLevels, "iLevel < mergeInfo.m_numLevels",
                     SEARCH_MAP_PORTAL_FILE, "GenerateTapsPortals", 0x159);
        sub_0971840(pMap, &mergeInfo.m_levels[iLevel], pLevel);
    }
}

// @func 0x00972240
// True when a tap portal of any level (second level accessor sub_085c550) refers to the same
// or the reverse traversal pack as pAp.
bool sub_0972240(Unk_SearchMap* pMap, const Unk_ActionPack* pAp)
{
    for (uint32_t iLevel = 0; iLevel < (uint32_t)pMap->m_numLevels; iLevel++) {
        const Unk_SearchMapLevel* pLevel = sub_085c550(pMap, iLevel);
        for (uint32_t i = 0; i < (uint32_t)pLevel->GetTapPortalsNum(); i++) {
            uint32_t* phAp = (uint32_t*)&pLevel->GetTapPortal((int32_t)i)->m_hAp;
            if (HasSameOrReverseTap((const Unk_ActionPack*)sub_0898540(phAp), pAp))
                return true;
        }
    }
    return false;
}

// @func 0x00972370
// Compact portal from a built portal; the rectangles are validated on the source before they
// are copied, and the action pack handle is rebuilt from its pack.
Unk_SearchMapPortal::Unk_SearchMapPortal(const Unk_SearchMapFullPortal& src)
    : Unk_SearchMapPortal()
{
    m_srcLevelId = src.m_srcLevelId;
    m_dstLevelId = src.m_dstLevelId;
    m_hSrcMesh = src.m_hSrcMesh;
    m_hDstMesh = src.m_hDstMesh;
    src.m_srcRect.Validate();
    m_srcRect = src.m_srcRect;
    src.m_dstRect.Validate();
    m_dstRect = src.m_dstRect;
    m_valid = src.m_valid;
    uint32_t hAp;
    sub_0898520(&hAp, sub_0898540((void*)&src.m_hAp));
    m_hAp = hAp;
    m_checksum = 0x12345678;
}

// Reconstruction by player8.
#include "unk/player-tu0996-extra.h"

static void InitPortal(Unk_SearchMapFullPortal& portal, Unk_NavMesh* src, Unk_NavMesh* dst,
                       const Unk_ActionPack* pack)
{
    sub_08990b0(&portal.m_hSrcMesh,src);
    sub_08990b0(&portal.m_hDstMesh,dst);
    sub_0898520(&portal.m_hAp,pack);
    portal.m_38 = portal.m_39 = true;
}

// @func 0x000970e70
void AddTemporaryPortals(Unk_SearchMapLevel* level, const Unk_SearchMapNavMeshInfo* const* infos, int32_t count)
{
    Unk_SearchMapFullPortal portals[32] = {};
    int n = 0;
    for (int i=0; i<count && n<32; ++i) {
        // The basic info passed by callers is the leading member of BuildInfo.
        // The link count at +0x108 and handle array at +0x120 identify its tail.
        auto info = reinterpret_cast<const Unk_SearchMapBuildInfo*>(infos[i]);
        auto src = sub_08990d0(&info->m_basicInfo.m_hMesh);
        if (!src) continue;
        auto& links = info->m_linkInfo;
        for (int j=0; j<links.m_numNavLinks && n<32; ++j) {
            auto dst = sub_08990d0(&links.m_navLinkDestMeshes[j]);
            unsigned index = links.m_navLinkIndices[j];
            RECON_ASSERT(index<src->m_linkCount,"i < m_linkCount",NAV_MESH_H,"GetLink",0x125);
            if (!dst || !sub_085e510(level,dst)) continue;
            auto& link = src->m_links[index];
            Unk_SearchMapFullPortal candidate = {};
            InitPortal(candidate,src,dst,nullptr);
            candidate.m_iSrcPoly0 = link.m_iPrePoly;
            candidate.m_iSrcPoly1 = link.m_iLinkPoly;
            candidate.m_iDstPoly0 = link.m_iOtherPrePoly;
            candidate.m_iDstPoly1 = link.m_iPoly;
            bool duplicate = false;
            for (int k=0; k<n; ++k)
                if (candidate.sub_0970c40(portals[k])) { duplicate = true; break; }
            if (!duplicate) portals[n++] = candidate;
        }
    }
    for (int i=0; i<n; ++i) {
        auto& portal = portals[i];
        portal.BuildNavLinkPortal(level);
        if (!portal.m_valid) continue;
        RECON_ASSERT(portal.m_srcLevelId==level->m_levelId,"srcLevelId == levelId",
                     SEARCH_MAP_PORTAL_FILE,"GenerateNavLinkPortals",0x13f);
        RECON_ASSERT(portal.m_dstLevelId==level->m_levelId,"dstLevelId == levelId",
                     SEARCH_MAP_PORTAL_FILE,"GenerateNavLinkPortals",0x140);
        portal.sub_0970870();
    }
    level->m_numNavLinkPortals = 0;
    for (int i=0; i<n; ++i)
        if (portals[i].m_valid) level->m_navLinkPortals[level->m_numNavLinkPortals++] = Unk_SearchMapPortal(portals[i]);
}

// @func 0x000971840
void sub_0971840(Unk_SearchMap* map, const Unk_SearchMapMergeInfo::Level* info, Unk_SearchMapLevel* level)
{
    Unk_SearchMapFullPortal portals[32] = {};
    int n = 0;
    for (int i=0; i<info->m_numEntries && n<32; ++i) {
        auto& links = static_cast<Unk_SearchMapBuildInfo*>(info->m_entries[i])->m_linkInfo;
        for (int j=0; j<links.m_numActionPackLinks && n<32; ++j) {
            auto pack = static_cast<TraversalActionPack*>(sub_0898540(&links.m_hAps[j]));
            RECON_ASSERT(pack && pack->m_type==kTraversalActionPack,"pAp && pAp->GetType() == ActionPack::kTraversalActionPack",
                         SEARCH_MAP_PORTAL_FILE,"GenerateTapsPortals",0x17f);
            if (!pack) continue;
            auto first = sub_08991d0(&pack->m_hRegisteredPoly);
            auto last = pack->sub_0891ae0();
            if (!first || !last) continue;
            Unk_NavMeshHandle a,b;
            a.m_id = first->m_meshId;
            b.m_id = last->m_meshId;
            auto src = sub_08990d0(&a);
            auto dst = sub_08990d0(&b);
            if (src==dst || !src || !dst) continue;
            bool srcInMap = sub_085db70(map,src);
            bool dstInMap = sub_085db70(map,dst);
            if (!srcInMap || !dstInMap) continue;
            bool duplicate = false;
            for (int k=0; k<n; ++k) {
                auto other = static_cast<Unk_ActionPack*>(sub_0898540(&portals[k].m_hAp));
                if (HasSameOrReverseTap(other,pack)) { duplicate = true; break; }
            }
            if (duplicate || sub_0972240(map,pack)) continue;
            Unk_SearchMapFullPortal candidate = {};
            InitPortal(candidate,src,dst,pack);
            candidate.m_iSrcPoly0 = first->m_iPoly;
            candidate.m_iDstPoly0 = last->m_iPoly;
            candidate.m_iSrcPoly1 = candidate.m_iDstPoly1 = 0xffffffff;
            candidate.BuildTapPortal(level);
            if (candidate.m_valid) portals[n++] = candidate;
        }
    }
    for (int i=0; i<n; ++i) {
        auto& portal = portals[i];
        RECON_ASSERT(portal.m_valid,"portal.m_valid",SEARCH_MAP_PORTAL_FILE,"GenerateTapsPortals",0x1b2);
        RECON_ASSERT(portal.m_srcLevelId==level->m_levelId,"srcLevelId == levelId",
                     SEARCH_MAP_PORTAL_FILE,"GenerateTapsPortals",0x1b5);
        RECON_ASSERT(portal.m_dstLevelId==level->m_levelId,"dstLevelId == levelId",
                     SEARCH_MAP_PORTAL_FILE,"GenerateTapsPortals",0x1b6);
        portal.sub_0970870();
    }
    level->m_numTapPortals = 0;
    for (int i=0; i<n; ++i) {
        RECON_ASSERT(portals[i].m_valid,"arrTapPortals[ii].IsGoodPortal()",SEARCH_MAP_PORTAL_FILE,"GenerateTapsPortals",0x1bf);
        level->m_tapPortals[level->m_numTapPortals++] = Unk_SearchMapPortal(portals[i]);
        if (level->GetTapPortalsNum()>=32) break;
    }
}
