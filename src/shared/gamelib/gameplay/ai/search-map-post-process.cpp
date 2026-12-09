// shared/src/gamelib/gameplay/ai/search-map-post-process.cpp (TU 994, 0x96ec80..0x96ee55, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Post-processing of the AI search map: after the per-grid sums are recomputed, every grid is
// renormalised so its total probability matches the new sum.  A grid holds up to +0x400 nav
// mesh entries of 0x40 bytes, each starting with a nav mesh handle (nav-mesh-handle.cpp).
//
// Names with image evidence: NormalizeGrid (assert function name), kSearchMapSumDangerousThreshold
// (assert text, 10000.0).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t U8;
typedef int32_t I32;

#define SEARCH_MAP_POST_PROCESS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-post-process.cpp"

static const float kSearchMapSumDangerousThreshold = 10000.0f;

struct Unk_NavMesh;
struct Unk_NavMeshHandle;
Unk_NavMesh* sub_08990d0(const Unk_NavMeshHandle* pHandle);     // handle -> mesh (nav-mesh-handle.cpp)

// Search map grid (partial). [V]
struct Unk_SearchMapGrid
{
    struct Entry { U8 m_handle[8]; U8 pad_08[0x38]; };   // begins with a nav mesh handle
    Entry m_entries[0x10];  // +0x000
    I32 m_numEntries;       // +0x400
};

struct Unk_SearchMap
{
    U8  pad_00[0x48];
    I32 m_numGrids;         // +0x48
};

extern U8 g_1520754[];                                           // search-map settings; byte +0x38 [I]
void               sub_0972e30(void* p);                         // search-map-kick-job.cpp
void*              InternalSearchMapGridSumCullAndAccumulate(void* a, void* b);   // search-map-shared.cpp
Unk_SearchMapGrid* sub_085c5b0(Unk_SearchMap* pMap, I32 i);      // grid i (search-map.cpp)
void               sub_085bf10(Unk_SearchMap* pMap);             // search-map.cpp
void               sub_084dac0(Unk_SearchMapGrid* pGrid);        // search-map-level.cpp (clear) [I]
void               sub_0858930(void* pMeshGrid, float scale);    // search-map-grid.cpp (scale) [I]

void NormalizeGrid(Unk_SearchMapGrid* pGrid, float a, float b, float fNewSum);

// @func 0x0096ec80
// Forwards to sub_0972e30.  UNRESOLVED: role and parameter type.
void sub_096ec80(void* p)
{
    sub_0972e30(p);
}

// @func 0x0096ec90
// INFERRED: renormalise every grid of the map to its new sum, then (when the setting is on)
// run sub_085bf10 on the map.
void sub_096ec90(Unk_SearchMap* pMap, const float* pA, const float* pB, const float* pNewSums)
{
    for (I32 i = 0; i < pMap->m_numGrids; i++)
        NormalizeGrid(sub_085c5b0(pMap, i), pA[i], pB[i], pNewSums[i]);
    if (g_1520754[0x38])
        sub_085bf10(pMap);
}

// @func 0x0096ed30
// Name: DB 'NormalizeGrid' [string-evidence: assert function name, expression
// 'fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold'].
// UNRESOLVED: meaning of a and b (the current sum is a - b).
void NormalizeGrid(Unk_SearchMapGrid* pGrid, float a, float b, float fNewSum)
{
    RECON_ASSERT(fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold,
                 "fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold",
                 SEARCH_MAP_POST_PROCESS_FILE, "NormalizeGrid", 0x3d);
    float fOldSum = a - b;
    if (fNewSum < 0.005f || fOldSum < 0.005f) {
        sub_084dac0(pGrid);
        return;
    }
    float scale = fNewSum / fOldSum;
    if (scale < 0.99f || scale > 1.0001f) {
        for (I32 i = 0; i < pGrid->m_numEntries; i++) {
            Unk_NavMesh* pMesh = sub_08990d0((const Unk_NavMeshHandle*)pGrid->m_entries[i].m_handle);
            if (pMesh)
                sub_0858930(*(void**)((U8*)pMesh + 0x100), scale);
        }
    }
}

// @func 0x0096ee50
// Forwards to InternalSearchMapGridSumCullAndAccumulate.  UNRESOLVED: parameter types.
void* sub_096ee50(void* a, void* b)
{
    return InternalSearchMapGridSumCullAndAccumulate(a, b);
}
