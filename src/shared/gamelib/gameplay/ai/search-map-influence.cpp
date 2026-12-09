// shared/src/gamelib/gameplay/ai/search-map-influence.cpp (TU 863, 0x84bc40..0x84c82d, 9 functions).
// Reconstruction by o55-gai-1.  Path from the assert strings.
//
// Influences on the AI search map: a point influence puts all the probability into the cell
// of one point; an area influence spreads an amount over the cells within a radius of a point
// (AddAreaProbabilityWs), then the whole map is renormalised to a total of 100
// (NormalizeVisibleProbability).  Types: unk/search-map.h.
//
// Names with image evidence: NormalizeVisibleProbability, AddAreaProbabilityWs (assert function
// names).  The other functions keep placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // UnkQ_InvRotate
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/process.h"       // GetContextProcess, Clock
#include "unk/search-map.h"
#include "unk/startup.h"       // sub_0c6b090

#define SEARCH_MAP_INFLUENCE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-influence.cpp"

bool sub_084bd10(Unk_SearchMapLevel* pLevel, const Unk_Vec4& posWs);
bool sub_084bf40(Unk_SearchMapLevel* pLevel, const Unk_Vec4& posWs, float radius, float amount);
void sub_084bfa0(Unk_SearchMap* pMap);
void sub_084c1c0(Unk_SearchMapLevel* pLevel, float scale);
bool sub_084c230(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs);

// INFERRED helper: lo when f < lo, hi when f > hi (written to give the compiled select order:
// the upper test is on f itself).
static inline float ClampProb(float f, float lo, float hi)
{
    return f <= hi ? (lo <= f ? f : lo) : hi;
}

// @func 0x0084bc40
// Point influence: when the point lies on a nav mesh of one of the levels, every other level
// is cleared and the point's level gets all its probability in the point's cell.
// UNRESOLVED: the result is always false (callers ignore it); bool or int unknown.
bool sub_084bc40(Unk_SearchMap* pMap, const Unk_Vec4& posWs)
{
    int32_t iLevel = sub_085c7d0(pMap, posWs);
    if (iLevel >= 0 && iLevel < pMap->m_numLevels) {
        if (sub_084bd10(sub_085c5b0(pMap, iLevel), posWs)) {
            for (int32_t i = 0; i < pMap->m_numLevels; i++) {
                if (iLevel != i)
                    sub_085c5b0(pMap, i)->sub_084e230();
            }
            pMap->field_04 = 1;
            pMap->field_44 = 1;
            pMap->field_10 = posWs;
            pMap->field_20 = GetContextProcess()->field_b0->m_frame;
            pMap->field_08 = 0;
            if (g_1520754[0x38])
                sub_085bf10(pMap);
        }
    }
    return false;
}

// @func 0x0084bd10
// Point influence on one level: clear the level, then put 100 into the point's cell.
// The result does not depend on whether the point maps to a cell.
bool sub_084bd10(Unk_SearchMapLevel* pLevel, const Unk_Vec4& posWs)
{
    Unk_SearchMapNavMeshInfo* pInfo = pLevel->FindBestNavMeshInfoWs(posWs);
    if (!pInfo)
        return false;
    Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
    if (!pMesh)
        return false;
    pLevel->sub_084e230();
    sub_084c230(pMesh->m_pSearchMapGrid, pMesh, posWs);
    return true;
}

// @func 0x0084bdc0
// Area influence: add the amount around the point on its level, renormalise the whole map,
// record the influence and wait for (then forget) the two pending job counters.
// UNRESOLVED: the result is always false (callers ignore it).
bool sub_084bdc0(Unk_SearchMap* pMap, const Unk_Vec4& posWs, float radius, float amount)
{
    int32_t iLevel = sub_085c7d0(pMap, posWs);
    if (iLevel >= 0 && iLevel < pMap->m_numLevels) {
        if (sub_084bf40(sub_085c5b0(pMap, iLevel), posWs, radius, amount))
            sub_084bfa0(pMap);
        pMap->field_45 = 1;
        pMap->field_30 = posWs;
        pMap->field_40 = GetContextProcess()->field_b0->m_frame;
        if (pMap->field_48e8)
            sub_0c6b090(pMap->field_48e8, 0, 0);
        if (pMap->field_48f0)
            sub_0c6b090(pMap->field_48f0, 0, 0);
        pMap->field_08 = 0;
        pMap->field_48e8 = NULL;
        pMap->field_48f0 = NULL;
        if (g_1520754[0x38])
            sub_085bf10(pMap);
    }
    return false;
}

// @func 0x0084bf40
// Area influence on the nav mesh of the point within one level.
bool sub_084bf40(Unk_SearchMapLevel* pLevel, const Unk_Vec4& posWs, float radius, float amount)
{
    Unk_SearchMapNavMeshInfo* pInfo = pLevel->FindBestNavMeshInfoWs(posWs);
    if (!pInfo)
        return false;
    Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
    if (!pMesh)
        return false;
    return AddAreaProbabilityWs(pMesh->m_pSearchMapGrid, pMesh, posWs, radius, amount);
}

// @func 0x0084bfa0
// Renormalise the whole map from the cell count and probability sum of every level.
void sub_084bfa0(Unk_SearchMap* pMap)
{
    int32_t iTotalCells = 0;
    float fTotalSum = 0.0f;
    for (int32_t i = 0; i < pMap->m_numLevels; i++) {
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, i);
        iTotalCells += pLevel->sub_084d6c0();
        fTotalSum += pLevel->sub_084e0a0();
    }
    NormalizeVisibleProbability(pMap, iTotalCells, fTotalSum);
}

// @func 0x0084c030
// Name: DB 'NormalizeVisibleProbability' [string-evidence].  Scale every grid so the map
// totals 100.
void NormalizeVisibleProbability(Unk_SearchMap* pMap, int32_t iTotalCells, float fTotalSum)
{
    RECON_ASSERT(iTotalCells >= 0, "iTotalCells >= 0",
                 SEARCH_MAP_INFLUENCE_FILE, "NormalizeVisibleProbability", 0x83);
    RECON_ASSERT(fTotalSum >= 0.f, "fTotalSum >= 0.f",
                 SEARCH_MAP_INFLUENCE_FILE, "NormalizeVisibleProbability", 0x84);
    if (iTotalCells > 0 && fTotalSum > 0.0f) {
        float scale = 100.0f / fTotalSum;
        for (int32_t i = 0; i < pMap->m_numLevels; i++)
            sub_084c1c0(sub_085c5b0(pMap, i), scale);
        pMap->field_04 = 0;
    }
    if (g_1520754[0x38])
        sub_085bf10(pMap);
}

// @func 0x0084c1c0
// Scale the probabilities of every grid of a level.
void sub_084c1c0(Unk_SearchMapLevel* pLevel, float scale)
{
    for (int32_t i = 0; i < pLevel->m_numLinkedNavMeshs; i++) {
        Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[i].m_hMesh);
        if (pMesh)
            sub_0858930(pMesh->m_pSearchMapGrid, scale);
    }
}

// @func 0x0084c230
// Clear the grid and put 100 into the cell of the point; false if the point has no cell.
bool sub_084c230(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs)
{
    uint32_t numCells = sub_0852ee0(pGrid);
    int32_t iCell = sub_0857f10(pGrid, pMesh, posWs);
    if (iCell >= 0 && iCell < numCells) {
        sub_0858950(pGrid);
        sub_0854440(&pGrid->m_probs, iCell, 100.0f);
        return true;
    }
    return false;
}

// @func 0x0084c2a0
// Name: DB 'AddAreaProbabilityWs' [string-evidence].  Collect the free cells whose centre is
// within radius of the point (searched in a square of cells around the point's cell, the
// square widened by half a cell), scale the existing probabilities down so the grid total
// leaves room for the added 100*amount, and spread that amount evenly over the cells found.
// Returns true when amount > 0 and the grid total ends above 0.
// Kept as compiled: the per-cell add reads the probability of cell index k (the loop index)
// and writes cell cells[k].
bool AddAreaProbabilityWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs,
                          float radius, float amount)
{
    int32_t iCell = sub_0857f10(pGrid, pMesh, posWs);
    uint32_t numCells = sub_0852ee0(pGrid);
    if (iCell < 0 || iCell >= numCells)
        return false;

    __m128 posLs = UnkQ_InvRotate(pMesh->m_locator.m_rot.m,
                                  _mm_sub_ps(posWs.m, pMesh->m_locator.m_pos.m));
    Unk_Vec4 cellPos = sub_0854f00(pGrid, iCell);
    __m128 radiusSqr = _mm_set1_ps(radius * radius);
    if (UnkV_AllTrue(_mm_cmplt_ps(radiusSqr, UnkV_Dot3(_mm_sub_ps(cellPos.m, posLs),
                                                       _mm_sub_ps(cellPos.m, posLs)))))
        return false;

    float curSum = sub_0854670(&pGrid->m_probs);
    int32_t x, z;
    sub_0855130(pGrid, &x, &z, iCell);
    radius += sub_08536b0(pGrid) * 0.5f;
    int32_t range = (int32_t)(1.0f / sub_08536b0(pGrid) * radius);

    bool result = false;
    ScopedTempAllocator scope("", 0, "");
    uint32_t* pCells = new uint32_t[numCells];
    uint32_t sizeX = sub_0854d40(pGrid);
    uint32_t sizeZ = sub_0854d50(pGrid);
    if (range > -range) {
        uint32_t numFound = 0;
        curSum = ClampProb(curSum, 0.0f, 100.0f);
        for (int32_t dx = -range; dx < range; dx++) {
            int32_t cx = x + dx;
            if (cx < 0 || cx >= sizeX)
                continue;
            for (int32_t dz = -range; dz < range; dz++) {
                int32_t cz = z + dz;
                if (cz < 0 || cz >= sizeZ)
                    continue;
                uint32_t iFound = sub_0855ae0(pGrid, cx, cz);
                if ((pGrid->m_pBlockedBits[iFound >> 6] >> (iFound & 63)) & 1)
                    continue;
                Unk_Vec4 foundPos = sub_0854f00(pGrid, iFound);
                if (!UnkV_AllTrue(_mm_cmplt_ps(radiusSqr, UnkV_Dot3(_mm_sub_ps(posLs, foundPos.m),
                                                                    _mm_sub_ps(posLs, foundPos.m)))))
                    pCells[numFound++] = iFound;
            }
        }

        if (numFound != 0) {
            float addTotal = 100.0f * amount;
            float reductFactor;
            if (curSum > 0.0f) {
                float keep = addTotal + (100.0f - curSum);
                keep = ClampProb(keep, 0.0f, 100.0f);
                keep = keep < curSum ? keep : curSum;
                reductFactor = (curSum - keep) / curSum;
                RECON_ASSERT(reductFactor >= 0.f, "reductFactor >= 0.f",
                             SEARCH_MAP_INFLUENCE_FILE, "AddAreaProbabilityWs", 0xf3);
            } else {
                reductFactor = 0.0f;
            }

            Unk_SearchMapProbs* pProbs = &pGrid->m_probs;
            for (uint32_t i = 0; i < numCells; i++) {
                float p = sub_0854390(pProbs, i) * reductFactor;
                sub_0854440(pProbs, i, p > 0.0f ? p : 0.0f);
            }

            float addAmount = addTotal / (float)numFound;
            RECON_ASSERT(addAmount >= 0.f, "addAmount >= 0.f",
                         SEARCH_MAP_INFLUENCE_FILE, "AddAreaProbabilityWs", 0x100);
            for (uint32_t k = 0; k < numFound; k++) {
                uint32_t iAdd = pCells[k];
                if (iAdd < numCells) {
                    pGrid->m_pBits20[iAdd >> 6] &= ~(1ull << (iAdd & 63));
                    float p = sub_0854390(pProbs, k) + addAmount;
                    sub_0854440(pProbs, iAdd, p > 0.0f ? p : 0.0f);
                }
            }

            if (amount > 0.0f)
                result = sub_0854670(pProbs) > 0.0f;
        }
    }
    return result;
}
