// shared/src/gamelib/gameplay/ai/search-map-portal.cpp (TU 996, 0x970280..0x972562, 13 functions;
// 11 reconstructed here).  Reconstruction by o55-gai-2.  Path from the assert strings.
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
// Not reconstructed (left out, claims released):
//   0x970e70 AddTemporaryPortals (2335 bytes): builds up to 32 nav-link portals on the stack
//     (inlined full-portal constructor, inlined duplicate test of 0x970c40, inlined
//     'GenerateNavLinkPortals'), then stores them through 0x972370.  Its inputs (the objects
//     behind ppInfos: +0x108 m_numNavLinks, +0x10c link indices, +0x120 handles) contradict the
//     declared 'const Unk_SearchMapNavMeshInfo* const*' (0x40-byte infos) and need the nav mesh
//     link fields +0x8..+0x14 (padding in unk/nav.h): UNRESOLVED.
//   0x971840 (2546 bytes): tap portals of one level (asserts 'GenerateTapsPortals'); needs the
//     merge-info entries and sub_0891ae0 / sub_085db70, all UNRESOLVED.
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
        uint32_t hAp0;
        sub_0898520(&hAp0, pAp0);
        uint32_t hAp1;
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
