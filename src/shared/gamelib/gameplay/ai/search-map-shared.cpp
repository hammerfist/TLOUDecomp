// shared/src/gamelib/gameplay/ai/search-map-shared.cpp (TU 871, 0x860c80..0x86600b, 27 functions).
// Reconstruction by o55-gai-3.  Path from the assert strings (unique-cpp-path-string).
//
// Search-grid helpers shared between the PPU code and the jobs: cell index arithmetic, the
// probability vector operations (sum, normalise, clear-and-accumulate), the visibility bit
// blocks and the level box tests.  Types and declarations: unk/search-map.h.
//
// Names with image evidence (string-evidence, each function's own assert function name):
// InternalSumProbabilityGrid, GetCellCountShared, XzFromCellIndexShared, CellIndexFromXzShared,
// InternalNormalizeGrid, FindSearchGridInfoFromNavMeshHandle, InternalLevelNormalizeGrid,
// InternalSearchMapGridSumCullAndAccumulate, InternalClearSingleCellAndAccumulate,
// ClearCurrentFrameVisible, InternalSetCellLastVisibleTime, ManageVisible,
// InternalIsInLevelBoundingBoxWs, InternalLevelFindBestSearchGridWs, IncreaseVisibleCellTime.
//
// Not reconstructed (too large to reconstruct faithfully in this pass; claims released):
// 0x8612e0 (3439 bytes), 0x862490 (4319 bytes, normalization over all grids and portals),
// 0x863a60 (2942 bytes), 0x864b80 (3732 bytes, exposure).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_InvRotate
#include "unk/nav.h"
#include "unk/search-map.h"

#define SEARCH_MAP_SHARED_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-shared.cpp"

static const float kSearchMapSumDangerousThreshold = 10000.0f;   // [N] assert text; value [V] 0x112f0e0

// Neighbour offsets (x, z) of the eight directions (rodata 0x112f320). [V]
static const int32_t s_neighbourOffsets[8][2] = {
    { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 },
    { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 },
};

// Mesh handles compare as one qword (0x862254).
static inline bool SameNavMeshHandle(const Unk_NavMeshHandle& a, const Unk_NavMeshHandle& b)
{
    uint64_t x, y;
    __builtin_memcpy(&x, &a, sizeof(x));
    __builtin_memcpy(&y, &b, sizeof(y));
    return x == y;
}

// Inlined bit-set iteration over the grid's +0x20 bit set (0x863696..0x8637f8): lowest set bit
// at or after a position, ~0 when none.
static inline uint64_t LowestBitIndex(uint64_t word, uint64_t base)
{
    return (base | 63) - (uint64_t)__builtin_clzll(word & (0 - word));
}
static inline uint64_t FirstSetBit(const Unk_SearchMapGrid* pGrid)
{
    for (uint32_t w = 0; w < pGrid->field_28; w++) {
        if (pGrid->m_pBits20[w])
            return LowestBitIndex(pGrid->m_pBits20[w], (uint64_t)w << 6);
    }
    return ~(uint64_t)0;
}
static inline uint64_t NextSetBit(const Unk_SearchMapGrid* pGrid, uint64_t i)
{
    const uint64_t bit = (uint64_t)1 << (i & 63);
    const uint64_t word = pGrid->m_pBits20[i >> 6] & ~((bit - 1) | bit);
    if (word)
        return LowestBitIndex(word, i);
    for (uint64_t w = (i >> 6) + 1; w < pGrid->field_28; w++) {
        if (pGrid->m_pBits20[w])
            return LowestBitIndex(pGrid->m_pBits20[w], w << 6);
    }
    return ~(uint64_t)0;
}

static inline bool TestBit(const uint64_t* pWords, uint64_t i)
{
    return (pWords[i >> 6] >> (i & 63)) & 1;
}

// Bit array over a block of the grid's 'dstBitBlock'.  INFERRED: an inlined initialiser; the
// stores are [V] (0x864800..0x864857).
static inline void InitBitArray(Unk_SearchMapBitArray* pArray, uint64_t* pWords, uint64_t numBits)
{
    pArray->m_pWords = pWords;
    pArray->m_numWords = (uint32_t)((numBits + 63) >> 6);
    pArray->m_numBits = numBits;
    pArray->m_numBitsAligned = pArray->m_numWords * 64;
}

// @func 0x00860c80
// Returns 4.  UNRESOLVED: role (called by sub_08582b0 and PropagateProbability; perhaps the
// number of directions they use).
int32_t sub_0860c80()
{
    return 4;
}

// @func 0x00860c90
// Component iAxis (0: x, 1: z) of the neighbour offset in direction iDir.
int32_t sub_0860c90(int32_t iDir, int32_t iAxis)
{
    return s_neighbourOffsets[iDir][iAxis];
}

// @func 0x00860cb0
bool sub_0860cb0(float f)
{
    return f > 0.05f;
}

// @func 0x00860cc0
bool sub_0860cc0(uint32_t i)
{
    return i > 10;
}

// @func 0x00860cd0
Unk_SearchMapExposureParams::Unk_SearchMapExposureParams()
    : m_iLevel(-1), m_numSearchGrids(-1), field_08(false), field_0c(-1.0f), field_10(false),
      field_1020(false), m_checkSum(0x12345678), field_1028(false),
      field_1030(_mm_setzero_ps()), field_1040(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f))
{
    sub_08990b0(&field_1050, NULL);
}

// @func 0x00860d30
// The exposure job runs only for a valid level index and an intact checksum.
bool sub_0860d30(const Unk_SearchMapExposureParams* pParams)
{
    if (pParams->m_iLevel < 0 || pParams->m_iLevel >= kMaxNumSearchMapLevels)
        return false;
    return pParams->m_checkSum == 0x12345678;
}

// @func 0x00860d50
// Region usable: a region id, a centre cell, (optionally) a probability centre cell, and
// field_0c >= 3.  INFERRED role.
bool sub_0860d50(const Unk_SearchMapRegionBasicInfo* pBasic, bool bCheckSpu,
                 const Unk_SearchMapRegionSpuInfo* pSpu)
{
    if (pBasic->m_regionId < 0 || pBasic->m_centerCell == -1)
        return false;
    if (bCheckSpu && pSpu->m_probCenterCell == -1)
        return false;
    return pBasic->field_0c >= 3.0f;
}

// @func 0x00860da0
float InternalSumProbabilityGrid(const __m128* grid, uint32_t cellCount)
{
    RECON_ASSERT(grid != NULL, "grid != NULL", SEARCH_MAP_SHARED_FILE, "InternalSumProbabilityGrid", 0x64);
    RECON_ASSERT(cellCount > 0, "cellCount > 0", SEARCH_MAP_SHARED_FILE, "InternalSumProbabilityGrid", 0x65);
    const uint32_t numVectors = CellCountToVectorCount(cellCount);
    __m128 vSum = _mm_setzero_ps();
    for (uint32_t i = 0; i < numVectors; i++)
        vSum = _mm_add_ps(vSum, grid[i]);
    const float sum = _mm_cvtss_f32(vSum) + _mm_cvtss_f32(_mm_movehdup_ps(vSum))
                    + _mm_cvtss_f32(_mm_permute_ps(vSum, 0xaa)) + _mm_cvtss_f32(_mm_permute_ps(vSum, 0xff));
    RECON_ASSERT(sum >= 0.f, "sum >= 0.f", SEARCH_MAP_SHARED_FILE, "InternalSumProbabilityGrid", 0x70);
    return sum > 0.0f ? sum : 0.0f;
}

// @func 0x00860f50
int32_t GetCellCountShared(int32_t dimX, int32_t dimZ)
{
    RECON_ASSERT(dimX > 0, "dimX > 0", SEARCH_MAP_SHARED_FILE, "GetCellCountShared", 0x7a);
    RECON_ASSERT(dimZ > 0, "dimZ > 0", SEARCH_MAP_SHARED_FILE, "GetCellCountShared", 0x7b);
    const int32_t cellCount = dimX * dimZ;
    RECON_ASSERT(cellCount > 0 && cellCount <= kMaxNumCellsEachDimension * kMaxNumCellsEachDimension,
                 "cellCount > 0 && cellCount <= kMaxNumCellsEachDimension * kMaxNumCellsEachDimension",
                 SEARCH_MAP_SHARED_FILE, "GetCellCountShared", 0x7d);
    return cellCount;
}

// @func 0x00861020
// Cell index -> (x, z): x = index / dimZ, z = index % dimZ (unsigned division).
void XzFromCellIndexShared(int32_t* pX, int32_t* pZ, uint32_t cellIndex, int32_t dimX, int32_t dimZ)
{
    const int32_t iCellCount = GetCellCountShared(dimX, dimZ);
    RECON_ASSERT(cellIndex < (uint32_t)iCellCount, "cellIndex < iCellCount", SEARCH_MAP_SHARED_FILE,
                 "XzFromCellIndexShared", 0x85);
    *pX = cellIndex / (uint32_t)dimZ;
    *pZ = cellIndex % (uint32_t)dimZ;
}

// @func 0x00861150
int32_t CellIndexFromXzShared(int32_t iX, int32_t iZ, int32_t dimX, int32_t dimZ)
{
    RECON_ASSERT(iX >= 0 && iX < dimX, "iX >= 0 && iX < dimX", SEARCH_MAP_SHARED_FILE,
                 "CellIndexFromXzShared", 0x8d);
    RECON_ASSERT(iZ >= 0 && iZ < dimZ, "iZ >= 0 && iZ < dimZ", SEARCH_MAP_SHARED_FILE,
                 "CellIndexFromXzShared", 0x8e);
    const int32_t iCellCount = GetCellCountShared(dimX, dimZ);
    const int32_t iResult = iX * dimZ + iZ;
    RECON_ASSERT(iResult >= 0 && iResult < iCellCount, "iResult >= 0 && iResult < iCellCount",
                 SEARCH_MAP_SHARED_FILE, "CellIndexFromXzShared", 0x91);
    return iResult;
}

// @func 0x00862050
void InternalNormalizeGrid(__m128* grid, uint32_t cellCount, float fNormFactor)
{
    RECON_ASSERT(cellCount > 0, "cellCount > 0", SEARCH_MAP_SHARED_FILE, "InternalNormalizeGrid", 0x176);
    RECON_ASSERT(SearchMapAlignSize(cellCount, kAlign16) == cellCount,
                 "AlignSize(cellCount, kAlign16) == cellCount", SEARCH_MAP_SHARED_FILE,
                 "InternalNormalizeGrid", 0x177);
    RECON_ASSERT(fNormFactor >= 0.f, "fNormFactor >= 0.f", SEARCH_MAP_SHARED_FILE,
                 "InternalNormalizeGrid", 0x179);
    const uint32_t numVectors = CellCountToVectorCount(cellCount);
    const __m128 vFactor = _mm_set1_ps(fNormFactor);
    for (uint32_t i = 0; i < numVectors; i++)
        grid[i] = _mm_mul_ps(vFactor, grid[i]);
}

// @func 0x008621f0
// Index of the grid that belongs to the mesh, -1 if none.
int32_t FindSearchGridInfoFromNavMeshHandle(Unk_NavMeshHandle hMesh, Unk_SearchMapGrid* const* arrSearchGrids,
                                            uint32_t numSearchGrids)
{
    RECON_ASSERT(arrSearchGrids != NULL, "arrSearchGrids != NULL", SEARCH_MAP_SHARED_FILE,
                 "FindSearchGridInfoFromNavMeshHandle", 0x27f);
    for (uint32_t i = 0; i < numSearchGrids; i++) {
        if (SameNavMeshHandle(arrSearchGrids[i]->m_hMesh, hMesh))
            return i;
    }
    return -1;
}

// @func 0x00862280
// Rescale (or clear) the grids of one level so their sum becomes fNewSum; the current sum is
// a - b (as in NormalizeGrid, search-map-post-process.cpp).  UNRESOLVED: meaning of a and b.
void InternalLevelNormalizeGrid(uint32_t levelIndex, uint32_t numSearchGrids, Unk_SearchMapGrid* const* ppGrids,
                                float a, float b, float fNewSum)
{
    RECON_ASSERT(fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold,
                 "fNewSum >= 0.f && fNewSum < kSearchMapSumDangerousThreshold", SEARCH_MAP_SHARED_FILE,
                 "InternalLevelNormalizeGrid", 0x2ad);
    RECON_ASSERT(levelIndex < kMaxNumSearchMapLevels, "levelIndex < kMaxNumSearchMapLevels",
                 SEARCH_MAP_SHARED_FILE, "InternalLevelNormalizeGrid", 0x2ae);
    const float fOldSum = a - b;
    if (fNewSum < 0.005f || fOldSum < 0.005f) {
        for (uint32_t i = 0; i < numSearchGrids; i++) {
            Unk_SearchMapGrid* pGrid = ppGrids[i];
            const int32_t levelId = pGrid->m_levelId;
            RECON_ASSERT(levelId >= 0 && levelId < kMaxNumSearchMapLevels,
                         "levelId >= 0 && levelId < kMaxNumSearchMapLevels", SEARCH_MAP_SHARED_FILE,
                         "InternalLevelNormalizeGrid", 0x2b7);
            if ((uint32_t)levelId == levelIndex)
                sub_0854ba0(pGrid->m_probs.field_18, pGrid->field_17c);
        }
        return;
    }
    const float fNormFactor = fNewSum / fOldSum;
    if (fNormFactor < 0.99f || fNormFactor > 1.0001f) {
        for (uint32_t i = 0; i < numSearchGrids; i++) {
            Unk_SearchMapGrid* pGrid = ppGrids[i];
            const int32_t levelId = pGrid->m_levelId;
            RECON_ASSERT(levelId >= 0 && levelId < kMaxNumSearchMapLevels,
                         "levelId >= 0 && levelId < kMaxNumSearchMapLevels", SEARCH_MAP_SHARED_FILE,
                         "InternalLevelNormalizeGrid", 0x2ca);
            if ((uint32_t)levelId == levelIndex)
                InternalNormalizeGrid(pGrid->m_probs.field_18, pGrid->field_17c, fNormFactor);
        }
    }
}

// @func 0x00863570
// Copies the propagation buffer to the normalisation buffer, sums it, then clears every cell of
// the +0x20 bit set and its adjacent cells, accumulating the cleared probability in *pOut.
// Returns the sum taken before the clearing.
float InternalSearchMapGridSumCullAndAccumulate(Unk_SearchMapGrid* pGrid, float* pOut)
{
    const uint32_t cellCount = sub_0852ee0(pGrid);
    const uint32_t alignedCellCount = pGrid->field_17c;
    // UNRESOLVED: both results are unused in the machine code (the calls are kept).
    sub_0854d40(pGrid);
    sub_0854d50(pGrid);
    RECON_ASSERT(cellCount > 0, "cellCount > 0", SEARCH_MAP_SHARED_FILE,
                 "InternalSearchMapGridSumCullAndAccumulate", 0x353);
    RECON_ASSERT(SearchMapAlignSize(cellCount, kAlign16) == alignedCellCount,
                 "AlignSize(cellCount, kAlign16) == alignedCellCount", SEARCH_MAP_SHARED_FILE,
                 "InternalSearchMapGridSumCullAndAccumulate", 0x354);
    CopyPropagation1ToNormalization(&pGrid->m_probs);
    __m128* grid = pGrid->m_probs.field_18;
    const float sum = InternalSumProbabilityGrid(grid, alignedCellCount);
    *pOut = 0.0f;
    for (uint64_t i = FirstSetBit(pGrid); i != ~(uint64_t)0; i = NextSetBit(pGrid, i)) {
        InternalClearSingleCellAndAccumulate(pOut, (int32_t)i, cellCount, grid);
        int32_t adjCells[32];
        int32_t numAdjCells = 0;
        sub_0858f60(pGrid, (int32_t)i, adjCells, &numAdjCells, 32, 1);
        for (int32_t kk = 0; kk < numAdjCells; kk++) {
            RECON_ASSERT(adjCells[kk] >= 0 && (uint32_t)adjCells[kk] < cellCount,
                         "adjCells[kk] >= 0 && adjCells[kk] < cellCount", SEARCH_MAP_SHARED_FILE,
                         "InternalSearchMapGridSumCullAndAccumulate", 0x368);
            InternalClearSingleCellAndAccumulate(pOut, adjCells[kk], cellCount, grid);
        }
    }
    return sum;
}

// @func 0x00863810
// Adds the cell's probability (negative values count as 0) to *pAccum and clears the cell.
// The range assert uses '<=' (as compiled); the inlined InternalGetProbability then asserts '<'.
void InternalClearSingleCellAndAccumulate(float* pAccum, int32_t cellIndex, uint32_t cellCount, __m128* grid)
{
    RECON_ASSERT(grid != NULL, "grid != NULL", SEARCH_MAP_SHARED_FILE,
                 "InternalClearSingleCellAndAccumulate", 0x16b);
    RECON_ASSERT(cellIndex >= 0 && (uint32_t)cellIndex <= cellCount, "cellIndex >= 0 && cellIndex <= cellCount",
                 SEARCH_MAP_SHARED_FILE, "InternalClearSingleCellAndAccumulate", 0x16c);
    const float prob = InternalGetProbability(grid, cellIndex, cellCount);
    *pAccum += prob > 0.0f ? prob : 0.0f;
    InternalSetProbability(grid, cellIndex, cellCount, 0.0f);
}

// @func 0x008639c0
// Clears bit blocks 3 and 4 of 'dstBitBlock'.
void ClearCurrentFrameVisible(Unk_SearchMapGrid* pGrid)
{
    uint64_t* dstBitBlock = pGrid->m_probs.field_58;
    RECON_ASSERT(dstBitBlock != NULL, "dstBitBlock != NULL", SEARCH_MAP_SHARED_FILE,
                 "ClearCurrentFrameVisible", 0x374);
    const size_t numBytes = SearchMapAlignSize(pGrid->field_17c, 64) / 8;
    const uint32_t numWords = pGrid->field_180;
    memset(dstBitBlock + numWords * 3, 0, numBytes);
    memset(dstBitBlock + numWords * 4, 0, numBytes);
}

// @func 0x008645e0
void InternalSetCellLastVisibleTime(int8_t* cellLastVisibleTime, uint32_t cellIndex, int8_t time,
                                    int32_t dimX, int32_t dimZ)
{
    RECON_ASSERT(cellIndex < (uint32_t)GetCellCountShared(dimX, dimZ), "cellIndex < GetCellCountShared(dimX, dimZ)",
                 SEARCH_MAP_SHARED_FILE, "InternalSetCellLastVisibleTime", 0x41e);
    cellLastVisibleTime[cellIndex] = time;
}

// @func 0x00864700
// Visibility bookkeeping over the bit blocks of 'dstBitBlock' (block k starts at k * field_180
// words): block 2 = block 1; block 1 |= block 3 | block 5; block 5 cleared; bits of block 1
// also set in block 4 cleared; then each cell not in block 0 gets last-visible time 0 or -1
// from blocks 1-4.  INFERRED: roles of the blocks.
void ManageVisible(Unk_SearchMapGrid* pGrid)
{
    uint64_t* dstBitBlock = pGrid->m_probs.field_58;
    RECON_ASSERT(dstBitBlock != NULL, "dstBitBlock != NULL", SEARCH_MAP_SHARED_FILE, "ManageVisible", 0x426);
    int8_t* cellLastVisibleTime = pGrid->m_probs.field_40;
    RECON_ASSERT(cellLastVisibleTime != NULL, "cellLastVisibleTime != NULL", SEARCH_MAP_SHARED_FILE,
                 "ManageVisible", 0x428);

    Unk_SearchMapBitArray block1;
    Unk_SearchMapBitArray block3;
    Unk_SearchMapBitArray block5;
    const int32_t dimX = sub_0854d40(pGrid);
    const int32_t dimZ = sub_0854d50(pGrid);
    const uint32_t numWords = pGrid->field_180;
    const uint64_t numBits = pGrid->field_17c;
    InitBitArray(&block1, dstBitBlock + numWords, numBits);
    InitBitArray(&block3, dstBitBlock + numWords * 3, numBits);
    InitBitArray(&block5, dstBitBlock + numWords * 5, numBits);
    uint64_t* pBlock0 = dstBitBlock;
    uint64_t* pBlock2 = dstBitBlock + numWords * 2;
    uint64_t* pBlock4 = dstBitBlock + numWords * 4;

    // INFERRED: an inlined bit-array copy (block 2 from block 1; the tail clear never runs here).
    uint32_t w = 0;
    for (; w < block1.m_numWords; w++)
        pBlock2[w] = block1.m_pWords[w];
    for (; w < block1.m_numWords; w++)
        pBlock2[w] = 0;

    sub_085aba0(&block1, &block1, &block3);
    sub_085aba0(&block1, &block1, &block5);
    memset(block5.m_pWords, 0, block5.m_numWords * sizeof(uint64_t));

    const int32_t cellCount = GetCellCountShared(dimX, dimZ);
    for (int32_t i = 0; i < cellCount; i++) {
        if (TestBit(block1.m_pWords, i) && (pBlock4[(uint32_t)i >> 6] & ((uint64_t)1 << (i & 63))))
            block1.m_pWords[(uint32_t)i >> 6] &= ~((uint64_t)1 << (i & 63));
    }
    for (int32_t i = 0; i < cellCount; i++) {
        if (TestBit(pBlock0, i))
            continue;
        const uint64_t bit = (uint64_t)1 << (i & 63);
        const uint32_t iw = (uint32_t)i >> 6;
        const bool b1 = (block1.m_pWords[iw] & bit) != 0;
        const bool b2 = (pBlock2[iw] & bit) != 0;
        const bool b3 = (block3.m_pWords[iw] & bit) != 0;
        const bool b4 = (pBlock4[iw] & bit) != 0;
        if ((b1 && !b2) || b3)
            InternalSetCellLastVisibleTime(cellLastVisibleTime, i, 0, dimX, dimZ);
        else if ((!b1 && b2) || (b2 && b4))
            InternalSetCellLastVisibleTime(cellLastVisibleTime, i, -1, dimX, dimZ);
    }
}

// @func 0x00865a20
// True when the point is inside the local box of one of the meshes (sub_0865f50 with 0.5 below
// and 2.0 above, inlined).
bool InternalIsInLevelBoundingBoxWs(const Unk_Vec4& posWs, uint32_t numNavMeshs,
                                    const Locator* arrNavmeshsParentSpace,
                                    const Unk_SearchMapAabb* arrNavmeshBoundingBoxPs)
{
    RECON_ASSERT(arrNavmeshsParentSpace != NULL, "arrNavmeshsParentSpace != NULL", SEARCH_MAP_SHARED_FILE,
                 "InternalIsInLevelBoundingBoxWs", 0x529);
    RECON_ASSERT(arrNavmeshBoundingBoxPs != NULL, "arrNavmeshBoundingBoxPs != NULL", SEARCH_MAP_SHARED_FILE,
                 "InternalIsInLevelBoundingBoxWs", 0x52a);
    for (uint32_t i = 0; i < numNavMeshs; i++) {
        if (sub_0865f50(posWs, arrNavmeshsParentSpace[i], arrNavmeshBoundingBoxPs[i], 0.5f, 2.0f))
            return true;
    }
    return false;
}

// @func 0x00865bb0
// Index of the grid whose mesh box (y ignored: local y 0 against -1..1) contains the point and
// whose grid accepts the local point (sub_0858030); else the first box that contains it; else -1.
int32_t InternalLevelFindBestSearchGridWs(const Unk_Vec4& posWs, uint32_t numSearchGrids,
                                          Unk_SearchMapGrid* const* ppGrids, const Locator* pLocs,
                                          const Unk_SearchMapAabb* pBoxesLs)
{
    RECON_ASSERT(numSearchGrids <= kMaxNumNavMeshsInLevel, "numSearchGrids <= kMaxNumNavMeshsInLevel",
                 SEARCH_MAP_SHARED_FILE, "InternalLevelFindBestSearchGridWs", 0x53c);
    const __m128 vMinY = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
    const __m128 vMaxY = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    for (uint32_t i = 0; i < numSearchGrids; i++) {
        __m128 posLs = UnkQ_InvRotate(pLocs[i].m_rot.m, _mm_sub_ps(posWs.m, pLocs[i].m_pos.m));
        posLs = _mm_blend_ps(posLs, _mm_setzero_ps(), 2);
        const __m128 vMin = _mm_blend_ps(pBoxesLs[i].m_min.m, vMinY, 2);
        const __m128 vMax = _mm_blend_ps(pBoxesLs[i].m_max.m, vMaxY, 2);
        if ((_mm_movemask_ps(_mm_cmple_ps(vMin, posLs)) & 7) == 7
            && (_mm_movemask_ps(_mm_cmple_ps(posLs, vMax)) & 7) == 7) {
            Unk_Vec4 vPosLs(posLs);
            if (sub_0858030(ppGrids[i], vPosLs))
                return i;
        }
    }
    for (uint32_t i = 0; i < numSearchGrids; i++) {
        __m128 posLs = UnkQ_InvRotate(pLocs[i].m_rot.m, _mm_sub_ps(posWs.m, pLocs[i].m_pos.m));
        posLs = _mm_blend_ps(posLs, _mm_setzero_ps(), 2);
        const __m128 vMin = _mm_blend_ps(pBoxesLs[i].m_min.m, vMinY, 2);
        const __m128 vMax = _mm_blend_ps(pBoxesLs[i].m_max.m, vMaxY, 2);
        if ((_mm_movemask_ps(_mm_cmple_ps(vMin, posLs)) & 7) == 7
            && (_mm_movemask_ps(_mm_cmple_ps(posLs, vMax)) & 7) == 7)
            return i;
    }
    return -1;
}

// @func 0x00865e40
// Ages the last-visible time of every cell not in bit block 0: times below 40 count up; at 40 the
// cell's bit in block 1 is cleared and the time becomes -1.  Negative times are left alone.
void IncreaseVisibleCellTime(Unk_SearchMapGrid* pGrid)
{
    uint64_t* dstBitBlock = pGrid->m_probs.field_58;
    RECON_ASSERT(dstBitBlock != NULL, "dstBitBlock != NULL", SEARCH_MAP_SHARED_FILE,
                 "IncreaseVisibleCellTime", 0x4f9);
    int8_t* cellLastVisibleTime = pGrid->m_probs.field_40;
    RECON_ASSERT(cellLastVisibleTime != NULL, "cellLastVisibleTime != NULL", SEARCH_MAP_SHARED_FILE,
                 "IncreaseVisibleCellTime", 0x4fb);
    const uint32_t cellCount = sub_0852ee0(pGrid);
    uint64_t* pBlock1 = dstBitBlock + pGrid->field_180;
    for (uint32_t i = 0; i < cellCount; i++) {
        if (TestBit(dstBitBlock, i))
            continue;
        const int8_t time = cellLastVisibleTime[i];
        if (time < 0)
            continue;
        if (time >= 40) {
            pBlock1[i >> 6] &= ~((uint64_t)1 << (i & 63));
            cellLastVisibleTime[i] = -1;
        } else {
            cellLastVisibleTime[i] = time + 1;
        }
    }
}

// @func 0x00865f50
// True when the point, in the locator's space, is inside the box with its y range widened by
// belowY under and aboveY over (x and z exact).
bool sub_0865f50(const Unk_Vec4& posWs, const Locator& loc, const Unk_SearchMapAabb& boxLs,
                 float belowY, float aboveY)
{
    const __m128 vBelow = _mm_set1_ps(belowY);
    const __m128 posLs = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(posWs.m, loc.m_pos.m));
    const __m128 vMin = _mm_blend_ps(boxLs.m_min.m, _mm_sub_ps(UnkV_Splat1(boxLs.m_min.m), vBelow), 2);
    if ((_mm_movemask_ps(_mm_cmple_ps(vMin, posLs)) & 7) != 7)
        return false;
    const __m128 vMax = _mm_blend_ps(boxLs.m_max.m, _mm_add_ps(_mm_set1_ps(aboveY), UnkV_Splat1(boxLs.m_max.m)), 2);
    return (_mm_movemask_ps(_mm_cmple_ps(posLs, vMax)) & 7) == 7;
}
