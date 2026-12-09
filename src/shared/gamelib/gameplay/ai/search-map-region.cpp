// shared/src/gamelib/gameplay/ai/search-map-region.cpp (TU 864, 0x84c830..0x84d6b2, 8 functions).
// Reconstruction by o55-gai-1.  Path from the assert strings.
//
// Regions of a nav mesh's search grid: per region a basic info (poly handle, region id, centre
// cell; 0x10 bytes) and an SPU info (probability centre cell at +2; 0x20 bytes), held in the
// grid's m_regionResult.  Types: unk/search-map.h.
//
// Names with image evidence: the four region-info accessors, GetRegionCenterWs,
// GetRegionProbabilityCenterWs (assert function names).
// Not reconstructed: 0x84cf30 (1922 bytes, ExpandNavPolyRegion / InternalClearNavPolyRegions /
// CellCountToVectorCount / GetNavPolyRegionIdFromIndex inlined, with a guarded static).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // UnkQ_Rotate
#include "unk/search-map.h"

#define SEARCH_MAP_REGION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-region.cpp"

Unk_Vec4 GetRegionCenterWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh,
                           const Unk_SearchMapRegionBasicInfo& regionInfo);

// Same 64-bit value (the image compares the two handles as one qword).  INFERRED helper.
static inline bool SameNavId(const Unk_NavId& a, const Unk_NavId& b)
{
    uint64_t x, y;
    __builtin_memcpy(&x, &a, sizeof(x));
    __builtin_memcpy(&y, &b, sizeof(y));
    return x == y;
}

// Local cell position lifted by the cell height.  The image builds the offset as (0, h, 0, h)
// (vmovss + vpermilps 0x11, w lane = h).  UNRESOLVED: the original vector constructor.
static inline __m128 CellPosLs(Unk_SearchMapGrid* pGrid, int32_t iCell)
{
    int32_t x, z;
    sub_0855130(pGrid, &x, &z, iCell);
    Unk_Vec4 cellPos = sub_0854d60(pGrid, x, z);
    float h = sub_0855950(pGrid, iCell);
    return _mm_add_ps(_mm_setr_ps(0.0f, h, 0.0f, h), cellPos.m);
}

// @func 0x0084c830
// Name: DB 'GetSearchMapRegionBasicInfo' [string-evidence: assert function name; the assert
// text names the member m_regionResult, so this is a member of the grid class].
Unk_SearchMapRegionBasicInfo* Unk_SearchMapGrid::GetSearchMapRegionBasicInfo(int32_t Index)
{
    RECON_ASSERT(Index >= 0 && Index < m_regionResult.GetNumRegions(),
                 "Index >= 0 && Index < m_regionResult.GetNumRegions()",
                 SEARCH_MAP_REGION_FILE, "GetSearchMapRegionBasicInfo", 0x23);
    return &m_regionResult.m_pBasicInfos[Index];
}

// @func 0x0084c890
// Name: DB 'GetSearchMapRegionBasicInfoModified' [string-evidence].  Same code as the accessor
// above.  UNRESOLVED: what makes it the 'Modified' variant (constness, a dirty flag elsewhere).
Unk_SearchMapRegionBasicInfo* Unk_SearchMapGrid::GetSearchMapRegionBasicInfoModified(int32_t Index)
{
    RECON_ASSERT(Index >= 0 && Index < m_regionResult.GetNumRegions(),
                 "Index >= 0 && Index < m_regionResult.GetNumRegions()",
                 SEARCH_MAP_REGION_FILE, "GetSearchMapRegionBasicInfoModified", 0x2a);
    return &m_regionResult.m_pBasicInfos[Index];
}

// @func 0x0084c8f0
// Name: DB 'GetSearchMapRegionSpuInfo' [string-evidence: assert function name].
Unk_SearchMapRegionSpuInfo* Unk_SearchMapGrid::GetSearchMapRegionSpuInfo(int32_t Index)
{
    RECON_ASSERT(Index >= 0 && Index < m_regionResult.GetNumRegions(),
                 "Index >= 0 && Index < m_regionResult.GetNumRegions()",
                 SEARCH_MAP_REGION_FILE, "GetSearchMapRegionSpuInfo", 0x33);
    return &m_regionResult.m_pSpuInfos[Index];
}

// @func 0x0084c950
// Name: DB 'GetSearchMapRegionSpuInfoModified' [string-evidence].  Same code as the accessor above.
Unk_SearchMapRegionSpuInfo* Unk_SearchMapGrid::GetSearchMapRegionSpuInfoModified(int32_t Index)
{
    RECON_ASSERT(Index >= 0 && Index < m_regionResult.GetNumRegions(),
                 "Index >= 0 && Index < m_regionResult.GetNumRegions()",
                 SEARCH_MAP_REGION_FILE, "GetSearchMapRegionSpuInfoModified", 0x3a);
    return &m_regionResult.m_pSpuInfos[Index];
}

// @func 0x0084c9b0
// Name: DB 'GetRegionCenterWs' [string-evidence].  The region's centre cell (raised by the cell
// height) or, without a valid centre cell, the grid's m_160, taken to world space by the mesh
// locator.
Unk_Vec4 GetRegionCenterWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh,
                           const Unk_SearchMapRegionBasicInfo& regionInfo)
{
    RECON_ASSERT(regionInfo.m_regionId >= 0, "regionInfo.m_regionId >= 0",
                 SEARCH_MAP_REGION_FILE, "GetRegionCenterWs", 0x44);
    int32_t iCell = regionInfo.m_centerCell;
    __m128 posLs;
    if (iCell >= 0 && iCell < sub_0852ee0(pGrid))
        posLs = CellPosLs(pGrid, iCell);
    else
        posLs = pGrid->m_160.m;
    return _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, posLs), pMesh->m_locator.m_pos.m);
}

// @func 0x0084cb10
// Name: DB 'GetRegionProbabilityCenterWs' [string-evidence].  The SPU info's probability centre
// cell when it is valid and has more than two of its four neighbours (sub_085aaa0 with
// 1, 2, 4, 8), else GetRegionCenterWs.
Unk_Vec4 GetRegionProbabilityCenterWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh,
                                      const Unk_SearchMapRegionBasicInfo& regionInfo,
                                      const Unk_SearchMapRegionSpuInfo& spuInfo)
{
    RECON_ASSERT(regionInfo.m_regionId >= 0, "regionInfo.m_regionId >= 0",
                 SEARCH_MAP_REGION_FILE, "GetRegionProbabilityCenterWs", 0x58);
    int32_t iCell = spuInfo.m_probCenterCell;
    if (iCell >= 0 && iCell < sub_0852ee0(pGrid)) {
        uint32_t numNeighbours = sub_085aaa0(pGrid, iCell, 1);
        numNeighbours += sub_085aaa0(pGrid, iCell, 2);
        numNeighbours += sub_085aaa0(pGrid, iCell, 4);
        numNeighbours += sub_085aaa0(pGrid, iCell, 8);
        if (numNeighbours > 2) {
            __m128 posLs = CellPosLs(pGrid, iCell);
            return _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, posLs), pMesh->m_locator.m_pos.m);
        }
    }
    return GetRegionCenterWs(pGrid, pMesh, regionInfo);
}

// @func 0x0084ccd0
// Find the region infos of a nav poly: search every level of the map for the poly's mesh
// (registered and with a search grid) and return the infos at the poly's index when their
// poly handle is the poly's.
bool sub_084ccd0(Unk_SearchMap* pMap, NavPolyHandle hPoly,
                 Unk_SearchMapRegionBasicInfo** ppBasicInfo, Unk_SearchMapRegionSpuInfo** ppSpuInfo)
{
    *ppBasicInfo = NULL;
    *ppSpuInfo = NULL;
    Unk_NavPoly* pPoly = sub_08991d0(&hPoly);
    if (!pPoly)
        return false;
    Unk_NavMeshHandle hMesh;
    hMesh.m_id = pPoly->m_meshId;
    Unk_NavMesh* pPolyMesh = sub_08990d0(&hMesh);
    for (int32_t iLevel = 0; iLevel < pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = sub_085c550(pMap, iLevel);
        for (int32_t i = 0; i < pLevel->GetNumLinkedNavMeshs(); i++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[i].m_hMesh);
            if (!pMesh || !sub_089df60(pMesh) || pMesh != pPolyMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            int32_t iPoly = pPoly->m_iPoly;
            Unk_SearchMapRegionBasicInfo* pBasicInfo = pGrid->GetSearchMapRegionBasicInfo(iPoly);
            Unk_SearchMapRegionSpuInfo* pSpuInfo = pGrid->GetSearchMapRegionSpuInfo(iPoly);
            if (SameNavId(pBasicInfo->m_polyId, hPoly.m_id)) {
                *ppBasicInfo = pBasicInfo;
                *ppSpuInfo = pSpuInfo;
                return true;
            }
        }
    }
    return false;
}
