// shared/src/gamelib/gameplay/ai/search-map-post-process.cpp (TU 994, 0x96ec80..0x96ee55, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Post-processing of the AI search map: after the per-level sums are recomputed, every search
// map level (Unk_SearchMapLevel, unk/search-map.h) is renormalised so its total probability
// matches the new sum, by scaling the search grid of each linked nav mesh.
//
// Names with image evidence: NormalizeGrid (assert function name), kSearchMapSumDangerousThreshold
// (assert text, 10000.0).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/nav.h"
#include "unk/search-map.h"

#define SEARCH_MAP_POST_PROCESS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-post-process.cpp"

static const float kSearchMapSumDangerousThreshold = 10000.0f;

// @func 0x0096ec80
// Forwards to sub_0972e30 (search-map-kick-job.cpp).  The argument is the search map [V]:
// the caller 0x85b500 passes its 'this', checked against m_checkSumStart.
// UNRESOLVED: role.
void sub_096ec80(Unk_SearchMap* pMap)
{
    sub_0972e30(pMap);
}

// @func 0x0096ec90
// INFERRED: renormalise every level of the map to its new sum, then (when the setting is on)
// run sub_085bf10 on the map.
void sub_096ec90(Unk_SearchMap* pMap, const float* pA, const float* pB, const float* pNewSums)
{
    for (int32_t i = 0; i < pMap->m_numLevels; i++)
        NormalizeGrid(sub_085c5b0(pMap, i), pA[i], pB[i], pNewSums[i]);
    if (g_1520754[0x38])
        sub_085bf10(pMap);
}

// @func 0x0096ed30
// Name: DB 'NormalizeGrid' [string-evidence: assert function name, expression
// 'fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold'].
// UNRESOLVED: meaning of a and b (the current sum is a - b).
void NormalizeGrid(Unk_SearchMapLevel* pLevel, float a, float b, float fNewSum)
{
    RECON_ASSERT(fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold,
                 "fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold",
                 SEARCH_MAP_POST_PROCESS_FILE, "NormalizeGrid", 0x3d);
    float fOldSum = a - b;
    if (fNewSum < 0.005f || fOldSum < 0.005f) {
        pLevel->sub_084dac0();
        return;
    }
    float scale = fNewSum / fOldSum;
    if (scale < 0.99f || scale > 1.0001f) {
        for (int32_t i = 0; i < pLevel->m_numLinkedNavMeshs; i++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[i].m_hMesh);
            if (pMesh)
                sub_0858930(pMesh->m_pSearchMapGrid, scale);
        }
    }
}

// @func 0x0096ee50
// Forwards to InternalSearchMapGridSumCullAndAccumulate.  Types [V]: the caller 0x84e120 passes
// a nav mesh's search grid and a float out-parameter and uses the float result.
float sub_096ee50(Unk_SearchMapGrid* pGrid, float* pOut)
{
    return InternalSearchMapGridSumCullAndAccumulate(pGrid, pOut);
}
