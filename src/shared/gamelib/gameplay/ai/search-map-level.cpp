// shared/src/gamelib/gameplay/ai/search-map-level.cpp (TU 865, 0x84d6c0..0x84e31c, 18 functions).
// Reconstruction by o55-gai-1.  Path from the assert strings.
//
// A search map level links up to kMaxNumNavMeshsInLevel (16) nav meshes; most functions run
// one search-grid operation over the grids of the linked meshes.  Types: unk/search-map.h.
//
// Names with image evidence: FindBestNavMeshInfoWs, SetupLevelWithNavMeshs, AddNavMeshInfo
// (assert function names), and the inlined search-map.h helpers SetLevelId, ValidateChecksum.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/search-map.h"

#define SEARCH_MAP_LEVEL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-level.cpp"

// @func 0x0084d6c0
// Total number of cells of the linked grids.
int32_t Unk_SearchMapLevel::sub_084d6c0() const
{
    int32_t numCells = 0;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            numCells += sub_0852ee0(pMesh->m_pSearchMapGrid);
    }
    return numCells;
}

// @func 0x0084d730
// Sum of sub_0855a10 over the linked grids.  UNRESOLVED: what sub_0855a10 counts.
int32_t Unk_SearchMapLevel::sub_084d730() const
{
    int32_t total = 0;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            total += sub_0855a10(pMesh->m_pSearchMapGrid);
    }
    return total;
}

// @func 0x0084d7a0
// Height from its stored byte: h / 127 * 4 (inverse of sub_084d7c0).
float sub_084d7a0(int8_t height)
{
    return (float)height / 127.0f * 4.0f;
}

// @func 0x0084d7c0
// Height to its stored byte: clamped to [-4, 4], scaled by 127/4 and rounded up.
// The rounding is ceilf (roundss mode 10, as the compiler lowers ceilf).
int32_t sub_084d7c0(float height)
{
    __m128 h = _mm_max_ps(_mm_min_ps(_mm_set1_ps(height), _mm_set1_ps(4.0f)), _mm_set1_ps(-4.0f));
    return (int8_t)ceilf(_mm_cvtss_f32(h) * 127.0f / 4.0f);
}

// @func 0x0084d800
// Name: DB 'FindBestNavMeshInfoWs' [string-evidence].  Gather the grid, locator and local box
// of every linked mesh that has a grid, let InternalLevelFindBestSearchGridWs pick one, and
// return the first entry whose slot in the gathered array holds the same grid.
// Kept as compiled: the final search indexes the gathered array (meshes without a grid
// skipped) with the entry index, and walks m_numLinkedNavMeshs slots of it.
Unk_SearchMapNavMeshInfo* Unk_SearchMapLevel::FindBestNavMeshInfoWs(const Unk_Vec4& posWs)
{
    RECON_ASSERT(m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel,
                 "m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_LEVEL_FILE, "FindBestNavMeshInfoWs", 0x59);
    Unk_SearchMapGrid* grids[kMaxNumNavMeshsInLevel];
    Locator locs[kMaxNumNavMeshsInLevel];
    Unk_SearchMapAabb boxesLs[kMaxNumNavMeshsInLevel];
    uint32_t numLinkedNavMeshs = 0;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh && pMesh->m_pSearchMapGrid) {
            uint32_t n = numLinkedNavMeshs++;
            grids[n] = pMesh->m_pSearchMapGrid;
            locs[n] = pMesh->m_locator;
            boxesLs[n].m_min = _mm_sub_ps(pMesh->m_50.m, pMesh->m_60.m);
            boxesLs[n].m_max = _mm_add_ps(pMesh->m_50.m, pMesh->m_60.m);
        }
    }
    RECON_ASSERT(numLinkedNavMeshs <= kMaxNumNavMeshsInLevel,
                 "numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_LEVEL_FILE, "FindBestNavMeshInfoWs", 0x75);
    int32_t iBest = InternalLevelFindBestSearchGridWs(posWs, numLinkedNavMeshs, grids, locs, boxesLs);
    if (iBest >= 0) {
        for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
            if (grids[i] == grids[iBest])
                return &m_entries[i];
        }
    }
    return NULL;
}

// @func 0x0084dac0
// sub_08540b0 on every linked grid.  UNRESOLVED: what sub_08540b0 resets.
void Unk_SearchMapLevel::sub_084dac0()
{
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            sub_08540b0(pMesh->m_pSearchMapGrid);
    }
}

// @func 0x0084db20
// sub_0854cd0(grid, m_levelId) on every linked grid.
void Unk_SearchMapLevel::sub_084db20()
{
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            sub_0854cd0(pMesh->m_pSearchMapGrid, m_levelId);
    }
}

// @func 0x0084db80
// Name: DB 'SetupLevelWithNavMeshs' [string-evidence].  Copy the mesh infos with the new level
// id, point each mesh's grid back at its mesh and level, then add the temporary portals.
void Unk_SearchMapLevel::SetupLevelWithNavMeshs(int32_t newLevelId,
                                                const Unk_SearchMapNavMeshInfo* const* ppInfos,
                                                int32_t iNumNavMeshs)
{
    RECON_ASSERT(newLevelId >= 0, "newLevelId >= 0",
                 SEARCH_MAP_LEVEL_FILE, "SetupLevelWithNavMeshs", 0xae);
    RECON_ASSERT(iNumNavMeshs <= kMaxNumNavMeshsInLevel, "iNumNavMeshs <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_LEVEL_FILE, "SetupLevelWithNavMeshs", 0xaf);
    m_levelId = newLevelId;
    m_numLinkedNavMeshs = iNumNavMeshs;
    for (int32_t i = 0; i < iNumNavMeshs; i++) {
        // Q14: member by member, as in AddNavMeshInfo: the original's assignment copies the
        // handle as its own 8-byte member [V 0x84dc56], not with the level id as one block.
        const Unk_SearchMapNavMeshInfo& info = *ppInfos[i];
        m_entries[i].m_hMesh = info.m_hMesh;
        m_entries[i].m_levelId = info.m_levelId;
        m_entries[i].m_20 = info.m_20;
        m_entries[i].m_30 = info.m_30;
        m_entries[i].m_levelId = newLevelId;
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh) {
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (pGrid) {
                Unk_NavMeshHandle hMesh;
                sub_08990b0(&hMesh, pMesh);
                pGrid->m_hMesh = hMesh;
                pMesh->m_pSearchMapGrid->SetLevelId(newLevelId);
            }
        }
    }
    AddTemporaryPortals(this, ppInfos, iNumNavMeshs);
}

// @func 0x0084ddb0
// True when the point is inside the local box of one of the linked meshes (sub_0865f50 with
// 0.5 and 2.0).
bool Unk_SearchMapLevel::sub_084ddb0(const Unk_Vec4& posWs) const
{
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh) {
            Unk_SearchMapAabb boxLs(_mm_sub_ps(pMesh->m_50.m, pMesh->m_60.m),
                                    _mm_add_ps(pMesh->m_50.m, pMesh->m_60.m));
            if (sub_0865f50(posWs, pMesh->m_locator, boxLs, 0.5f, 2.0f))
                return true;
        }
    }
    return false;
}

// @func 0x0084de60
void Unk_SearchMapLevel::sub_084de60()
{
    sub_084dac0();
    sub_084db20();
}

// @func 0x0084df00
// Name: DB 'AddNavMeshInfo' [string-evidence].  Append a mesh info (checked after the append).
void Unk_SearchMapLevel::AddNavMeshInfo(const Unk_SearchMapNavMeshInfo& info)
{
    // Memberwise transfer [V 0x84df14..0x84df33]. Leave the alignment gaps alone.
    Unk_SearchMapNavMeshInfo& entry = m_entries[m_numLinkedNavMeshs++];
    entry.m_hMesh = info.m_hMesh;
    entry.m_levelId = info.m_levelId;
    entry.m_20 = info.m_20;
    entry.m_30 = info.m_30;
    RECON_ASSERT(m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel,
                 "m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_LEVEL_FILE, "AddNavMeshInfo", 0xed);
}

// @func 0x0084df80
// Collect the SPU exposure-map result of every linked grid and validate its checksums.
void Unk_SearchMapLevel::sub_084df80()
{
    for (uint32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh) {
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (pGrid) {
                HandleSpuJobExposureMapResult(pGrid);
                pGrid->ValidateChecksum();
            }
        }
    }
}

// @func 0x0084e040
// sub_08578c0 on the grid of the point's mesh; 0 without one.  UNRESOLVED: roles of a, b.
float Unk_SearchMapLevel::sub_084e040(const Unk_Vec4& posWs, int32_t a, int32_t b)
{
    Unk_SearchMapNavMeshInfo* pInfo = FindBestNavMeshInfoWs(posWs);
    if (pInfo) {
        Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
        if (pMesh)
            return sub_08578c0(pMesh->m_pSearchMapGrid, pMesh, posWs, a, b);
    }
    return 0.0f;
}

// @func 0x0084e0a0
// Total probability of the linked grids.
float Unk_SearchMapLevel::sub_084e0a0() const
{
    float sum = 0.0f;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            sum += sub_08579f0(pMesh->m_pSearchMapGrid);
    }
    return sum;
}

// @func 0x0084e120
// Sum of sub_096ee50 over the linked grids; *pOut receives the sum of their out values.
float Unk_SearchMapLevel::sub_084e120(float* pOut) const
{
    *pOut = 0.0f;
    float sum = 0.0f;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh) {
            float out = 0.0f;
            sum += sub_096ee50(pMesh->m_pSearchMapGrid, &out);
            *pOut += out;
        }
    }
    return sum;
}

// @func 0x0084e1e0
// Cell of the point in its mesh's grid; -1 without a mesh.
int32_t Unk_SearchMapLevel::sub_084e1e0(const Unk_Vec4& posWs)
{
    Unk_SearchMapNavMeshInfo* pInfo = FindBestNavMeshInfoWs(posWs);
    if (pInfo) {
        Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
        if (pMesh)
            return sub_0857f10(pMesh->m_pSearchMapGrid, pMesh, posWs);
    }
    return -1;
}

// @func 0x0084e230
// Clear the probabilities of every linked grid.
void Unk_SearchMapLevel::sub_084e230() const
{
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            sub_0858950(pMesh->m_pSearchMapGrid);
    }
}

// @func 0x0084e290
// Sum of lane 0 of sub_0884fd0 over the linked meshes.  INFERRED: total area.
float Unk_SearchMapLevel::sub_084e290() const
{
    float sum = 0.0f;
    for (int32_t i = 0; i < m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&m_entries[i].m_hMesh);
        if (pMesh)
            sum += _mm_cvtss_f32(sub_0884fd0(pMesh).m);
    }
    return sum;
}
