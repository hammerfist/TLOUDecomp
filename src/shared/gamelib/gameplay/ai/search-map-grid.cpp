// Original: shared/src/gamelib/gameplay/ai/search-map-grid.cpp (TU 867)
// Address range 0x852a50..0x85ad1d, 74 functions (74 reconstructed here).
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// gameplay/ai/search-map-grid.cpp' (unique-cpp-path-string).
// Reconstructed by o55-glib-7.
//
// The search grid of one nav mesh (Unk_SearchMapGrid, unk/search-map.h): a box of
// m_iDimX * m_iDimZ square cells around the mesh, with per-cell probability vectors (the
// Unk_SearchMapProbs block at +0xc8: original, two SPU propagation buffers and the normalisation
// output), per-cell byte tables (height, nav poly id, visible timer, last visible time, adjacency
// mask), six cell bit arrays at the start of the grid backed by the source bit block, and the
// region tables.  Init sizes the grid (cells of 1 m doubled until both counts fit the limit),
// RequestMemory allocates the tables, the rest are accessors, clears, the copies between the
// probability buffers around the SPU jobs, the cell lookups of a local point and the PPU side of
// the probability propagation.
//
// Names (string-evidence, the function's own assert function name): ValidateProbabilityGrid,
// GetMaxProbability, CopyPropagation0ToPropagation1, CopyNormalizationToOriginal,
// ClearNavPolyRegionId, ClearVisibleTimerGrid, ClearCellAdjacency, ClearGridComplete,
// SetBlockedCell, GetCell2NavPolyId, SetCellAdjacency, IsBlockedCell, CheckPolyAdjacencyRecursively,
// ClearVisibleCellBit, PropagateProbability, InternalPropagateProbabilityIterations,
// ClearSingleCellAndAccumulate, HandleSpuJobExposureMapResult, CopyBitBlockSrcToDst, IsVisibleCell.
// Functions declared earlier with sub_ names in unk/search-map.h keep them (their assert names are
// in the comments): Init 0x852a50, GetCellCount 0x852ee0, RequestMemory 0x852f50 / 0x853e90,
// GetCellSize 0x8536b0, ClearProbabilityGrid 0x8540b0, GetProbability 0x854390, SetProbability
// 0x854440, SumGrid 0x854670 / 0x8579f0, GetCellHeight 0x855950, IsCellAdjacency 0x85aaa0,
// HandleSpuJobNormalizeResult 0x858b40.
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"     // Locator, UnkQ_InvRotate
#include "unk/corelib-memory.h"  // sub_0c81070 (operator delete[])
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/nav.h"
#include "unk/ndlib-util.h"      // sub_0c810b0 (operator new[] (size, align))
#include "unk/search-map.h"
#include "unk/simd-vec.h"

#define SEARCH_MAP_GRID_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-grid.cpp"
#define NAV_MESH_H_FILE ".\\gamelib/gameplay/nav/nav-mesh.h"

static const uint32_t kNumFloatPerVector = 4;        // [N] assert text; 'shl 2' [V]
static const uint32_t kNavPolyMaxPolyCount = 0xffff;  // 'NavPoly::kMaxPolyCount' [N]; 'iPolyCount - 1 < 0xfffe' [V]
static const uint32_t kNavPolyNoAdjacent = 0xffffffff;   // 'NavPoly::kNoAdjacent' [N]; 'cmp -1' [V]
static const int32_t  kAdjacencyMaskNone = 0;        // 'SearchMapGrid::kAdjacencyMaskNone' [N]; 'test; jne' [V]

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------

// INFERRED: the grid starts with six 0x20-byte cell bit arrays (+0x00 .. +0xbf), the layout of
// Unk_SearchMapBitArray: RequestMemory stores words / word count / bit count / aligned bit count
// at +0x20 * i (0x8531d6..0x8532db) and 0x858460 passes grid + 0x60 as a bit array to 0x85aba0.
// Array 0: blocked cells (IsBlockedCell), 1: visible cells (IsVisibleCell); 2-5 roles UNRESOLVED.
static inline Unk_SearchMapBitArray* GridBits(Unk_SearchMapGrid* pGrid, int i)
{
    return reinterpret_cast<Unk_SearchMapBitArray*>(reinterpret_cast<char*>(pGrid) + 0x20 * i);
}

// Bit array set-up and fill, inlined (0x8531d6.., 0x8585c4..). [V stores]
static inline void InitBitArray(Unk_SearchMapBitArray* pArray, uint64_t* pWords, uint32_t numBits)
{
    pArray->m_numBits = numBits;
    pArray->m_numWords = (uint32_t)(((uint64_t)numBits + 63) >> 6);
    pArray->m_pWords = pWords;
    pArray->m_numBitsAligned = (numBits + 63) & ~63u;
    memset(pWords, 0, (size_t)pArray->m_numWords * sizeof(uint64_t));
}
static inline void FillBitArray(Unk_SearchMapBitArray* pArray, int value)
{
    memset(pArray->m_pWords, value, (size_t)pArray->m_numWords * sizeof(uint64_t));
}
static inline bool TestBit(const uint64_t* pWords, uint64_t i)
{
    return (pWords[i >> 6] >> (i & 63)) & 1;
}
static inline void SetBit(uint64_t* pWords, uint64_t i)
{
    pWords[i >> 6] |= (uint64_t)1 << (i & 63);
}

// The buffers are released with operator delete[] (0xc81070) when set.
static inline void FreeBuffer(void* p)
{
    if (p)
        sub_0c81070(p);
}

// INFERRED: the reset of a region SPU info, inlined in RequestMemory (0x8530d0, 0x853130) and in
// 0x854cd0 (a constructor or a Reset method).  Stores [V].
static inline void ResetSpuInfo(Unk_SearchMapRegionSpuInfo* p)
{
    p->field_00 = 0;
    p->m_probCenterCell = -1;
    p->field_04 = -1.0f;
    p->field_0c = -1.0f;
    p->field_08 = 0;
    p->field_18 = 0;
    p->field_14 = 0;
    p->field_10 = 0;
}

static inline float LaneX(__m128 v) { return _mm_cvtss_f32(v); }
static inline float LaneZ(__m128 v) { return _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))); }

// IsFinite: the exponent of the float is not all ones (tested on the bit pattern [V]).
static inline bool IsFinite(float f)
{
    union { float f; uint32_t u; } bits;
    bits.f = f;
    return (bits.u & 0x7f800000) != 0x7f800000;
}

// nav-mesh.h inline [N function name and line in the assert text].
static inline const Unk_NavPoly* GetPoly(const Unk_NavMesh* pMesh, uint32_t i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", NAV_MESH_H_FILE, "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}

// INFERRED: clamp of the diffusion product to [0, 1] in the vector library's select form
// (0x8582b8..0x8582de: (0 <= x ? x : 0), then 1 when !(x <= 1)).
static inline float ClampUnit(float x)
{
    return (x <= 1.0f) ? ((0.0f <= x) ? x : 0.0f) : 1.0f;   // NaN -> 1 (vcmpnless) [V]
}

// Functions of this TU used before their definition.
void          sub_08540b0(Unk_SearchMapGrid* pGrid);
void          ClearGridComplete(Unk_SearchMapGrid* pGrid);
Unk_Vec4      sub_08535f0(Unk_SearchMapGrid* pGrid);
void          sub_0852f50(Unk_SearchMapGrid* pGrid, uint32_t iCellCount, uint32_t iPolyCount);
void          sub_0853e90(Unk_SearchMapProbs* pProbs, uint32_t alignedCellCount);
void          sub_0854b60(Unk_SearchMapProbs* pProbs);
void          ClearNavPolyRegionId(Unk_SearchMapGrid* pGrid, int32_t iCellCount);
void          ClearVisibleTimerGrid(Unk_SearchMapGrid* pGrid, int32_t iCellCount);
void          ClearCellAdjacency(Unk_SearchMapGrid* pGrid, int32_t iCellCount);
void          ValidateProbabilityGrid(const Unk_SearchMapProbs* pProbs);
void          CopyPropagation0ToPropagation1(Unk_SearchMapProbs* pProbs);
void          CopyNormalizationToOriginal(Unk_SearchMapProbs* pProbs);
float         sub_08582b0(float diffusionConstant, float dt);
void          InternalPropagateProbabilityIterations(Unk_SearchMapGrid* pGrid, float lambdaFactor);

// ---------------------------------------------------------------------------

// @func 0x00852a50
// 'Init' [N].  Grid box = the mesh box (m_50 +- m_60), each side grown by 1 m steps while it is
// shorter than 1 m; cells of 1 m, doubled until both counts are <= the limit (b when a is set,
// else kMaxNumCellsEachDimension).  Then allocates and clears the tables and builds the cells.
void sub_0852a50(Unk_SearchMapGrid* pGrid, Unk_NavMesh* pNavMesh, bool a, uint32_t b)
{
    RECON_ASSERT(pNavMesh != NULL, "pNavMesh != NULL", SEARCH_MAP_GRID_FILE, "Init", 0x24);

    const __m128 vMin = _mm_sub_ps(pNavMesh->m_50.m, pNavMesh->m_60.m);
    pGrid->field_130 = vMin;
    __m128 vMax = _mm_add_ps(pNavMesh->m_60.m, pNavMesh->m_50.m);
    pGrid->field_140 = vMax;
    __m128 vSize = _mm_sub_ps(vMax, vMin);
    Unk_Vec4 center(_mm_add_ps(vMin, _mm_mul_ps(vSize, _mm_set1_ps(0.5f))));

    while (LaneX(vSize) > 0.0f && LaneX(vSize) < 1.0f) {
        vMax = _mm_blend_ps(vMax, _mm_add_ps(UnkV_Splat0(vMax), _mm_set1_ps(1.0f)), 1);
        vSize = _mm_sub_ps(vMax, vMin);
        pGrid->field_140 = vMax;
        center = _mm_add_ps(vMin, _mm_mul_ps(vSize, _mm_set1_ps(0.5f)));
    }
    while (LaneZ(vSize) > 0.0f && LaneZ(vSize) < 1.0f) {
        vMax = _mm_blend_ps(vMax, _mm_add_ps(UnkV_Splat2(vMax), _mm_set1_ps(1.0f)), 4);
        vSize = _mm_sub_ps(vMax, vMin);
        pGrid->field_140 = vMax;
        center = _mm_add_ps(vMin, _mm_mul_ps(vSize, _mm_set1_ps(0.5f)));
    }

    pGrid->m_160 = center;
    pGrid->field_150 |= 1;
    float fCellSize = 1.0f;
    pGrid->field_178 = fCellSize;
    __m128 vInvCellSize = UnkV_RecipNR(_mm_set1_ps(fCellSize));
    pGrid->field_190 = vInvCellSize;
    pGrid->m_iDimX = (uint32_t)(LaneX(vSize) * LaneX(vInvCellSize));
    pGrid->m_iDimZ = (uint32_t)(LaneZ(vSize) * LaneX(vInvCellSize));
    if (pGrid->m_iDimX == 0)
        pGrid->m_iDimX = 1;
    if (pGrid->m_iDimZ == 0)
        pGrid->m_iDimZ = 1;

    const uint32_t maxDim = a ? b : (uint32_t)kMaxNumCellsEachDimension;
    while (pGrid->m_iDimX > maxDim || pGrid->m_iDimZ > maxDim) {
        fCellSize += fCellSize;
        vInvCellSize = UnkV_RecipNR(_mm_set1_ps(fCellSize));
        pGrid->field_178 = fCellSize;
        pGrid->field_190 = vInvCellSize;
        pGrid->m_iDimX = (uint32_t)(LaneX(vSize) * LaneX(vInvCellSize));
        pGrid->m_iDimZ = (uint32_t)(LaneZ(vSize) * LaneX(vInvCellSize));
    }

    pGrid->field_17c = (sub_0852ee0(pGrid) + 15) & ~15u;
    sub_0852f50(pGrid, pGrid->field_17c, pNavMesh->m_numPolys);
    ClearGridComplete(pGrid);

    const Unk_Vec4 minCorner = sub_08535f0(pGrid);
    const float fSizeX = sub_08536b0(pGrid);
    const Unk_Vec4 cellSize(_mm_setr_ps(fSizeX, 0.0f, sub_08536b0(pGrid), 0.0f));
    sub_0853710(pGrid, pNavMesh, center, minCorner, cellSize);
}

// @func 0x00852ee0
// 'GetCellCount' [N].
uint32_t sub_0852ee0(Unk_SearchMapGrid* pGrid)
{
    RECON_ASSERT(pGrid->m_iDimX > 0 && pGrid->m_iDimZ > 0, "m_iDimX > 0 && m_iDimZ > 0",
                 SEARCH_MAP_GRID_FILE, "GetCellCount", 0x554);
    return GetCellCountShared(pGrid->m_iDimX, pGrid->m_iDimZ);
}

// @func 0x00852f50
// 'RequestMemory' [N]: the bit blocks (6 blocks of m_alignedBlockCount words, source and
// destination), the per-cell byte tables, the region tables (one entry per poly) and the
// probability buffers; then the bit arrays over the source block and the clears.
void sub_0852f50(Unk_SearchMapGrid* pGrid, uint32_t iCellCount, uint32_t iPolyCount)
{
    const uint64_t numWords = ((uint64_t)iCellCount + 63) >> 6;
    pGrid->field_180 = (uint32_t)numWords;
    const size_t blockBytes = numWords * 2 * sizeof(uint64_t) * 3;
    pGrid->m_probs.field_50 = (uint64_t*)sub_0c810b0(blockBytes, 16);
    pGrid->m_probs.field_58 = (uint64_t*)sub_0c810b0(blockBytes, 16);
    pGrid->m_probs.field_28 = (int8_t*)sub_0c810b0(iCellCount, 16);
    pGrid->m_probs.field_30 = (uint8_t*)sub_0c810b0(iCellCount, 16);
    pGrid->m_probs.field_38 = (int8_t*)sub_0c810b0(iCellCount, 16);
    pGrid->m_probs.field_40 = (int8_t*)sub_0c810b0(iCellCount, 16);

    RECON_ASSERT(iPolyCount > 0 && iPolyCount < kNavPolyMaxPolyCount,
                 "iPolyCount > 0 && iPolyCount < NavPoly::kMaxPolyCount", SEARCH_MAP_GRID_FILE,
                 "RequestMemory", 0x7e);

    // INFERRED: the element loops are the constructors of new-expressions (no cookie, the
    // sizes cannot overflow).  Stores [V].
    Unk_SearchMapRegionBasicInfo* pBasic =
        (Unk_SearchMapRegionBasicInfo*)sub_0c810b0((size_t)iPolyCount * sizeof(Unk_SearchMapRegionBasicInfo), 16);
    for (Unk_SearchMapRegionBasicInfo* p = pBasic; p != pBasic + iPolyCount; ++p) {
        p->m_polyId.m_index = 0;
        p->m_polyId.m_unique = 0;
        p->m_polyId.m_iPoly = 0;
        p->m_regionId = -1;
        p->m_centerCell = -1;
        p->field_0c = 0.0f;
    }
    pGrid->m_regionResult.m_pBasicInfos = pBasic;

    Unk_SearchMapRegionSpuInfo* pSpu =
        (Unk_SearchMapRegionSpuInfo*)sub_0c810b0((size_t)iPolyCount * sizeof(Unk_SearchMapRegionSpuInfo), 16);
    for (Unk_SearchMapRegionSpuInfo* p = pSpu; p != pSpu + iPolyCount; ++p)
        ResetSpuInfo(p);
    pGrid->m_regionResult.m_pSpuInfos = pSpu;

    Unk_SearchMapRegionSpuInfo* pSpuOut =
        (Unk_SearchMapRegionSpuInfo*)sub_0c810b0((size_t)iPolyCount * sizeof(Unk_SearchMapRegionSpuInfo), 16);
    for (Unk_SearchMapRegionSpuInfo* p = pSpuOut; p != pSpuOut + iPolyCount; ++p)
        ResetSpuInfo(p);
    pGrid->field_1c8 = pSpuOut;

    pGrid->m_probs.field_48 = (uint8_t*)sub_0c810b0(iCellCount, 16);
    sub_0853e90(&pGrid->m_probs, iCellCount);

    if (pGrid->m_probs.field_50 == NULL || pGrid->m_probs.field_28 == NULL || pGrid->m_probs.field_38 == NULL)
        return;

    InitBitArray(GridBits(pGrid, 0), pGrid->m_probs.field_50, iCellCount);
    InitBitArray(GridBits(pGrid, 1), pGrid->m_probs.field_50 + numWords, iCellCount);
    InitBitArray(GridBits(pGrid, 2), pGrid->m_probs.field_50 + numWords * 2, iCellCount);
    InitBitArray(GridBits(pGrid, 3), pGrid->m_probs.field_50 + numWords * 3, iCellCount);
    InitBitArray(GridBits(pGrid, 4), pGrid->m_probs.field_50 + numWords * 4, iCellCount);
    InitBitArray(GridBits(pGrid, 5), pGrid->m_probs.field_50 + numWords * 5, iCellCount);

    sub_08540b0(pGrid);
    ClearNavPolyRegionId(pGrid, (int32_t)iCellCount);
    ClearVisibleTimerGrid(pGrid, (int32_t)iCellCount);
    ClearCellAdjacency(pGrid, (int32_t)iCellCount);
}

// @func 0x00853450
// Clears the probabilities and every bit array (the blocked cells to 1, the rest to 0) and the
// cell heights.
void ClearGridComplete(Unk_SearchMapGrid* pGrid)
{
    RECON_ASSERT(sub_0852ee0(pGrid) > 0, "GetCellCount() > 0", SEARCH_MAP_GRID_FILE, "ClearGridComplete", 0x253);
    sub_08540b0(pGrid);
    FillBitArray(GridBits(pGrid, 1), 0);
    FillBitArray(GridBits(pGrid, 2), 0);
    FillBitArray(GridBits(pGrid, 3), 0);
    FillBitArray(GridBits(pGrid, 4), 0);
    FillBitArray(GridBits(pGrid, 5), 0);
    FillBitArray(GridBits(pGrid, 0), 0xff);
    int8_t* pHeights = pGrid->m_probs.field_28;
    memset(pHeights, 0, sub_0852ee0(pGrid));
}

// @func 0x008535f0
// Minimum corner of the grid, local: the centre m_160 minus half the extents.  No callers (the
// same code is inlined by the cell-position functions).
Unk_Vec4 sub_08535f0(Unk_SearchMapGrid* pGrid)
{
    const float fCellSize = sub_08536b0(pGrid);
    const __m128 vHalf = _mm_setr_ps(fCellSize * (float)pGrid->m_iDimX * 0.5f, 0.0f,
                                     fCellSize * (float)pGrid->m_iDimZ * 0.5f, 0.0f);
    return Unk_Vec4(_mm_sub_ps(pGrid->m_160.m, vHalf));
}

// @func 0x008536b0
// 'GetCellSize' [N].
float sub_08536b0(Unk_SearchMapGrid* pGrid)
{
    RECON_ASSERT(pGrid->field_178 > 0.f, "m_fCellSize > 0.f", SEARCH_MAP_GRID_FILE, "GetCellSize", 0x15d);
    return pGrid->field_178;
}

// @func 0x00853dd0
// Frees the grid's buffers (the probability buffers are freed by 0x854340).
void sub_0853dd0(Unk_SearchMapGrid* pGrid)
{
    FreeBuffer(pGrid->m_probs.field_50);
    FreeBuffer(pGrid->m_probs.field_58);
    FreeBuffer(pGrid->m_probs.field_28);
    FreeBuffer(pGrid->m_probs.field_30);
    FreeBuffer(pGrid->m_probs.field_38);
    FreeBuffer(pGrid->m_probs.field_40);
    FreeBuffer(pGrid->m_regionResult.m_pBasicInfos);
    FreeBuffer(pGrid->m_regionResult.m_pSpuInfos);
    FreeBuffer(pGrid->field_1c8);
    FreeBuffer(pGrid->m_probs.field_48);
}

// @func 0x00853e90
// 'RequestMemory' [N] of the probability block: four vector buffers of alignedCellCount cells.
void sub_0853e90(Unk_SearchMapProbs* pProbs, uint32_t alignedCellCount)
{
    RECON_ASSERT(SearchMapAlignSize(alignedCellCount, kAlign4) == alignedCellCount,
                 "AlignSize(alignedCellCount, kAlign4) == alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "RequestMemory", 0x9d);
    pProbs->m_alignedCellCount = alignedCellCount;
    pProbs->m_vectorCount = CellCountToVectorCount(alignedCellCount);
    pProbs->m_probabilityGrid = (__m128*)sub_0c810b0((size_t)pProbs->m_vectorCount * sizeof(__m128), 16);
    pProbs->m_spuPropagationGrid0 = (__m128*)sub_0c810b0((size_t)pProbs->m_vectorCount * sizeof(__m128), 16);
    pProbs->m_spuPropagationGrid1 = (__m128*)sub_0c810b0((size_t)pProbs->m_vectorCount * sizeof(__m128), 16);
    pProbs->field_18 = (__m128*)sub_0c810b0((size_t)pProbs->m_vectorCount * sizeof(__m128), 16);
    RECON_ASSERT(pProbs->m_probabilityGrid, "m_probabilityGrid", SEARCH_MAP_GRID_FILE, "RequestMemory", 0xa5);
    RECON_ASSERT(pProbs->m_spuPropagationGrid0, "m_spuPropagationGrid0", SEARCH_MAP_GRID_FILE, "RequestMemory", 0xa6);
    RECON_ASSERT(pProbs->m_spuPropagationGrid1, "m_spuPropagationGrid1", SEARCH_MAP_GRID_FILE, "RequestMemory", 0xa7);
    RECON_ASSERT(pProbs->field_18, "m_spuNormalizeOutputGrid", SEARCH_MAP_GRID_FILE, "RequestMemory", 0xa8);
}

// @func 0x008540b0
// 'ClearProbabilityGrid' [N].
void sub_08540b0(Unk_SearchMapGrid* pGrid)
{
    const uint32_t iCellCount = sub_0852ee0(pGrid);
    RECON_ASSERT(iCellCount > 0, "iCellCount > 0", SEARCH_MAP_GRID_FILE, "ClearProbabilityGrid", 0x12f);
    RECON_ASSERT(SearchMapAlignSize(iCellCount, kAlign16) == pGrid->field_17c,
                 "AlignSize(iCellCount, kAlign16) == m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "ClearProbabilityGrid", 0x130);
    sub_0854b60(&pGrid->m_probs);
}

// @func 0x008541f0
void ClearNavPolyRegionId(Unk_SearchMapGrid* pGrid, int32_t iCellCount)
{
    RECON_ASSERT(iCellCount >= 0 && (uint32_t)iCellCount <= pGrid->field_17c,
                 "iCellCount >= 0 && iCellCount <= m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "ClearNavPolyRegionId", 0x137);
    memset(pGrid->m_probs.field_30, 0xff, iCellCount);
}

// @func 0x00854260
void ClearVisibleTimerGrid(Unk_SearchMapGrid* pGrid, int32_t iCellCount)
{
    RECON_ASSERT(iCellCount >= 0 && (uint32_t)iCellCount <= pGrid->field_17c,
                 "iCellCount >= 0 && iCellCount <= m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "ClearVisibleTimerGrid", 0x14a);
    memset(pGrid->m_probs.field_38, 0xff, iCellCount);
}

// @func 0x008542d0
void ClearCellAdjacency(Unk_SearchMapGrid* pGrid, int32_t iCellCount)
{
    RECON_ASSERT(iCellCount >= 0 && (uint32_t)iCellCount <= pGrid->field_17c,
                 "iCellCount >= 0 && iCellCount <= m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "ClearCellAdjacency", 0x154);
    memset(pGrid->m_probs.field_48, 0, iCellCount);
}

// @func 0x00854340
// Frees the probability buffers and zeroes the counts.  No callers.
void sub_0854340(Unk_SearchMapProbs* pProbs)
{
    FreeBuffer(pProbs->m_probabilityGrid);
    FreeBuffer(pProbs->m_spuPropagationGrid0);
    FreeBuffer(pProbs->m_spuPropagationGrid1);
    FreeBuffer(pProbs->field_18);
    pProbs->m_alignedCellCount = 0;
    pProbs->m_vectorCount = 0;
}

// @func 0x00854390
// 'GetProbability' [N].
float sub_0854390(const Unk_SearchMapProbs* p, uint32_t iCell)
{
    RECON_ASSERT(iCell < p->m_alignedCellCount, "cellIndex < m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "GetProbability", 0xbd);
    return InternalGetProbability(p->m_probabilityGrid, iCell, p->m_alignedCellCount);
}

// @func 0x00854440
// 'SetProbability' [N].
void sub_0854440(Unk_SearchMapProbs* p, uint32_t iCell, float prob)
{
    RECON_ASSERT(iCell < p->m_alignedCellCount, "cellIndex < m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "SetProbability", 0xc6);
    RECON_ASSERT(prob >= 0.f, "newVal >= 0.f", SEARCH_MAP_GRID_FILE, "SetProbability", 0xc7);
    InternalSetProbability(p->m_probabilityGrid, iCell, p->m_alignedCellCount, prob);
}

// @func 0x008545b0
// Largest cell probability.  No callers.
float GetMaxProbability(const Unk_SearchMapProbs* pProbs)
{
    RECON_ASSERT(SearchMapAlignSize(pProbs->m_alignedCellCount, kAlign16) == pProbs->m_alignedCellCount,
                 "AlignSize(m_alignedCellCount, kAlign16) == m_alignedCellCount", SEARCH_MAP_GRID_FILE,
                 "GetMaxProbability", 0xd4);
    __m128 vMax = _mm_setzero_ps();
    for (uint32_t i = 0; i < pProbs->m_vectorCount; i++)
        vMax = _mm_max_ps(pProbs->m_probabilityGrid[i], vMax);
    __m128 m = _mm_max_ss(vMax, _mm_movehdup_ps(vMax));
    m = _mm_max_ss(m, _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(vMax), 1)));
    m = _mm_max_ss(m, _mm_permute_ps(vMax, 0xe7));
    return _mm_cvtss_f32(m);
}

// @func 0x00854670
// 'SumGrid' [N] of the probability block.
float sub_0854670(const Unk_SearchMapProbs* p)
{
    RECON_ASSERT(CellCountToVectorCount(p->m_alignedCellCount) == p->m_vectorCount,
                 "CellCountToVectorCount(m_alignedCellCount) == m_vectorCount", SEARCH_MAP_GRID_FILE,
                 "SumGrid", 0xe7);
    return InternalSumProbabilityGrid(p->m_probabilityGrid, p->m_alignedCellCount);
}

// @func 0x00854750
// Asserts that every value of the normalisation output is finite.
void ValidateProbabilityGrid(const Unk_SearchMapProbs* pProbs)
{
    RECON_ASSERT(pProbs->m_alignedCellCount > 0, "m_alignedCellCount > 0", SEARCH_MAP_GRID_FILE,
                 "ValidateProbabilityGrid", 0xef);
    RECON_ASSERT(pProbs->m_alignedCellCount == pProbs->m_vectorCount * kNumFloatPerVector,
                 "m_alignedCellCount == m_vectorCount * kNumFloatPerVector", SEARCH_MAP_GRID_FILE,
                 "ValidateProbabilityGrid", 0xf0);
    for (uint32_t i = 0; i < pProbs->m_vectorCount; i++) {
        const __m128 v = pProbs->field_18[i];
        const float probability0 = _mm_cvtss_f32(v);
        const float probability1 = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
        const float probability2 = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
        const float probability3 = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xff));
        RECON_ASSERT(IsFinite(probability0), "IsFinite(probability0)", SEARCH_MAP_GRID_FILE, "ValidateProbabilityGrid", 0xfa);
        RECON_ASSERT(IsFinite(probability1), "IsFinite(probability1)", SEARCH_MAP_GRID_FILE, "ValidateProbabilityGrid", 0xfb);
        RECON_ASSERT(IsFinite(probability2), "IsFinite(probability2)", SEARCH_MAP_GRID_FILE, "ValidateProbabilityGrid", 0xfc);
        RECON_ASSERT(IsFinite(probability3), "IsFinite(probability3)", SEARCH_MAP_GRID_FILE, "ValidateProbabilityGrid", 0xfd);
    }
}

// The body of CopyPropagation0ToPropagation1, also inlined by the grid wrapper 0x858a80.
static inline void InlineCopyPropagation0ToPropagation1(Unk_SearchMapProbs* pProbs)
{
    RECON_ASSERT(pProbs->m_alignedCellCount > 0, "m_alignedCellCount > 0", SEARCH_MAP_GRID_FILE,
                 "CopyPropagation0ToPropagation1", 0x108);
    RECON_ASSERT(pProbs->m_alignedCellCount == pProbs->m_vectorCount * kNumFloatPerVector,
                 "m_alignedCellCount == m_vectorCount * kNumFloatPerVector", SEARCH_MAP_GRID_FILE,
                 "CopyPropagation0ToPropagation1", 0x109);
    memcpy(pProbs->m_spuPropagationGrid1, pProbs->m_spuPropagationGrid0, (size_t)pProbs->m_vectorCount * sizeof(__m128));
}

// @func 0x00854940
void CopyPropagation0ToPropagation1(Unk_SearchMapProbs* pProbs)
{
    InlineCopyPropagation0ToPropagation1(pProbs);
}

// @func 0x008549f0
void CopyPropagation1ToNormalization(Unk_SearchMapProbs* pProbs)
{
    RECON_ASSERT(pProbs->m_alignedCellCount > 0, "m_alignedCellCount > 0", SEARCH_MAP_GRID_FILE,
                 "CopyPropagation1ToNormalization", 0x110);
    RECON_ASSERT(pProbs->m_alignedCellCount == pProbs->m_vectorCount * kNumFloatPerVector,
                 "m_alignedCellCount == m_vectorCount * kNumFloatPerVector", SEARCH_MAP_GRID_FILE,
                 "CopyPropagation1ToNormalization", 0x111);
    memcpy(pProbs->field_18, pProbs->m_spuPropagationGrid1, (size_t)pProbs->m_vectorCount * sizeof(__m128));
}

// The body of CopyNormalizationToOriginal, also inlined by HandleSpuJobNormalizeResult 0x858b40.
static inline void InlineCopyNormalizationToOriginal(Unk_SearchMapProbs* pProbs)
{
    RECON_ASSERT(pProbs->m_alignedCellCount > 0, "m_alignedCellCount > 0", SEARCH_MAP_GRID_FILE,
                 "CopyNormalizationToOriginal", 0x119);
    RECON_ASSERT(pProbs->m_alignedCellCount == pProbs->m_vectorCount * kNumFloatPerVector,
                 "m_alignedCellCount == m_vectorCount * kNumFloatPerVector", SEARCH_MAP_GRID_FILE,
                 "CopyNormalizationToOriginal", 0x11a);
    if (g_1520754[0x38])
        ValidateProbabilityGrid(pProbs);
    memcpy(pProbs->m_probabilityGrid, pProbs->field_18, (size_t)pProbs->m_vectorCount * sizeof(__m128));
}

// @func 0x00854aa0
void CopyNormalizationToOriginal(Unk_SearchMapProbs* pProbs)
{
    InlineCopyNormalizationToOriginal(pProbs);
}

// @func 0x00854b60
// Clears the four probability buffers (inlined by ClearProbabilityGrid 0x8540b0).
void sub_0854b60(Unk_SearchMapProbs* pProbs)
{
    sub_0854ba0(pProbs->m_probabilityGrid, pProbs->m_alignedCellCount);
    sub_0854ba0(pProbs->m_spuPropagationGrid0, pProbs->m_alignedCellCount);
    sub_0854ba0(pProbs->m_spuPropagationGrid1, pProbs->m_alignedCellCount);
    sub_0854ba0(pProbs->field_18, pProbs->m_alignedCellCount);
}

// @func 0x00854ba0
// Out-of-line copy of the search-map.h inline 'InternalClearProbabilityGrid' [N].
void sub_0854ba0(__m128* grid, uint32_t cellCount)
{
    RECON_ASSERT(grid != NULL, "grid != NULL", SEARCH_MAP_H_FILE, "InternalClearProbabilityGrid", 0x292);
    RECON_ASSERT(SearchMapAlignSize(cellCount, kAlign4) == cellCount, "AlignSize(cellCount, kAlign4) == cellCount",
                 SEARCH_MAP_H_FILE, "InternalClearProbabilityGrid", 0x293);
    memset(grid, 0, (size_t)CellCountToVectorCount(cellCount) * sizeof(__m128));
}

// @func 0x00854cd0
// Resets the SPU info of every region.  The level id is not read ([V] abi: only rdi).
void sub_0854cd0(Unk_SearchMapGrid* pGrid, int32_t levelId)
{
    (void)levelId;
    for (int32_t i = 0; i < pGrid->m_regionResult.m_numRegions; i++)
        ResetSpuInfo(pGrid->GetSearchMapRegionSpuInfoModified(i));
}

// @func 0x00854d40
uint32_t sub_0854d40(Unk_SearchMapGrid* pGrid)
{
    return pGrid->m_iDimX;
}

// @func 0x00854d50
uint32_t sub_0854d50(Unk_SearchMapGrid* pGrid)
{
    return pGrid->m_iDimZ;
}

// @func 0x00854d60
// Centre of cell (x, z), local; the grid centre when the cell is outside the grid.  x and z are
// compared and converted unsigned [V].
Unk_Vec4 sub_0854d60(Unk_SearchMapGrid* pGrid, int32_t x, int32_t z)
{
    const float fCellSize = sub_08536b0(pGrid);
    const uint32_t ux = (uint32_t)x;
    const uint32_t uz = (uint32_t)z;
    if (ux < pGrid->m_iDimX && uz < pGrid->m_iDimZ) {
        const Unk_Vec4 vMin = sub_08535f0(pGrid);
        const __m128 vOffset = _mm_setr_ps((float)ux * fCellSize, 0.0f, (float)uz * fCellSize, 0.0f);
        const __m128 vHalf = _mm_setr_ps(fCellSize * 0.5f, 0.0f, fCellSize * 0.5f, 0.0f);
        return Unk_Vec4(_mm_add_ps(vHalf, _mm_add_ps(vOffset, vMin.m)));
    }
    return pGrid->m_160;
}

// @func 0x00854f00
// Centre of a cell by index (sub_0854d60 inlined); the grid centre for an index out of range.
Unk_Vec4 sub_0854f00(Unk_SearchMapGrid* pGrid, uint32_t iCell)
{
    if (iCell < sub_0852ee0(pGrid)) {
        int32_t x, z;
        XzFromCellIndexShared(&x, &z, iCell, pGrid->m_iDimX, pGrid->m_iDimZ);
        return sub_0854d60(pGrid, x, z);
    }
    return pGrid->m_160;
}

// @func 0x00855130
void sub_0855130(Unk_SearchMapGrid* pGrid, int32_t* pX, int32_t* pZ, uint32_t iCell)
{
    XzFromCellIndexShared(pX, pZ, iCell, pGrid->m_iDimX, pGrid->m_iDimZ);
}

// Corners of cell (x, z), local; the grid centre when the cell is outside the grid.  The four
// functions differ only in the +1 on x and/or z.  No callers.  INFERRED: the common body is an
// inline of the original source (one function per corner in the image).
static inline Unk_Vec4 CellCorner(Unk_SearchMapGrid* pGrid, uint32_t x, uint32_t z, uint32_t dx, uint32_t dz)
{
    if (x < pGrid->m_iDimX && z < pGrid->m_iDimZ) {
        const Unk_Vec4 vMin = sub_08535f0(pGrid);
        const float fX = (float)(x + dx) * sub_08536b0(pGrid);
        const float fZ = (float)(z + dz) * sub_08536b0(pGrid);
        return Unk_Vec4(_mm_add_ps(vMin.m, _mm_setr_ps(fX, 0.0f, fZ, 0.0f)));
    }
    return pGrid->m_160;
}

// @func 0x00855150
// Corner (x, z).
Unk_Vec4 sub_0855150(Unk_SearchMapGrid* pGrid, uint32_t x, uint32_t z)
{
    return CellCorner(pGrid, x, z, 0, 0);
}

// @func 0x00855350
// Corner (x, z + 1).
Unk_Vec4 sub_0855350(Unk_SearchMapGrid* pGrid, uint32_t x, uint32_t z)
{
    return CellCorner(pGrid, x, z, 0, 1);
}

// @func 0x00855550
// Corner (x + 1, z).
Unk_Vec4 sub_0855550(Unk_SearchMapGrid* pGrid, uint32_t x, uint32_t z)
{
    return CellCorner(pGrid, x, z, 1, 0);
}

// @func 0x00855750
// Corner (x + 1, z + 1).
Unk_Vec4 sub_0855750(Unk_SearchMapGrid* pGrid, uint32_t x, uint32_t z)
{
    return CellCorner(pGrid, x, z, 1, 1);
}

// @func 0x00855950
// 'GetCellHeight' [N].  The index is compared and used unsigned [V].
float sub_0855950(Unk_SearchMapGrid* pGrid, int32_t iCell)
{
    const uint32_t iCellIndex = (uint32_t)iCell;
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "GetCellHeight", 0x1c1);
    return sub_084d7a0(pGrid->m_probs.field_28[iCellIndex]);
}

// @func 0x00855a10
// Number of cells that are not blocked.
int32_t sub_0855a10(Unk_SearchMapGrid* pGrid)
{
    // Q14: index declared before the count and TestBit written out, matching the registers.
    uint64_t i = 0;
    int32_t count = 0;
    for (; i < sub_0852ee0(pGrid); i++) {
        if (!((GridBits(pGrid, 0)->m_pWords[i >> 6] >> (i & 63)) & 1))
            count++;
    }
    return count;
}

// @func 0x00855ad0
// 1 / cell size (field_190).  No callers.
Unk_Vec4 sub_0855ad0(Unk_SearchMapGrid* pGrid)
{
    return pGrid->field_190;
}

// @func 0x00855ae0
uint32_t sub_0855ae0(Unk_SearchMapGrid* pGrid, int32_t x, int32_t z)
{
    return CellIndexFromXzShared(x, z, pGrid->m_iDimX, pGrid->m_iDimZ);
}

// Cell coordinates of a local point, clamped to the grid; true when the point is inside the
// grid (the inline body of 0x855b00 and 0x855d30).
static inline bool CellXzFromPointLs(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs, int32_t* pX, int32_t* pZ)
{
    const uint32_t dimX = pGrid->m_iDimX;
    const uint32_t dimZ = pGrid->m_iDimZ;
    const float fCellSize = sub_08536b0(pGrid);
    const __m128 vLocal = _mm_sub_ps(posLs.m, sub_08535f0(pGrid).m);
    const __m128 vCell = _mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(fCellSize)), vLocal);
    const int32_t iX = (int32_t)LaneX(vCell);
    const int32_t iZ = (int32_t)LaneZ(vCell);
    const bool bInside = iX >= 0 && (uint32_t)iX < dimX && iZ >= 0 && (uint32_t)iZ < dimZ;
    *pX = (int32_t)_mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps((float)iX), _mm_set1_ps((float)(dimX - 1))),
                                            _mm_setzero_ps()));
    *pZ = (int32_t)_mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps((float)iZ), _mm_set1_ps((float)(dimZ - 1))),
                                            _mm_setzero_ps()));
    return bInside;
}

// @func 0x00855b00
// Cell index of a local point (clamped to the grid); true when the point is inside the grid.
bool sub_0855b00(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs, int32_t* pCell)
{
    int32_t iX, iZ;
    const bool bInside = CellXzFromPointLs(pGrid, posLs, &iX, &iZ);
    *pCell = CellIndexFromXzShared(iX, iZ, pGrid->m_iDimX, pGrid->m_iDimZ);
    return bInside;
}

// @func 0x00855d30
// Cell coordinates of a local point (clamped to the grid); true when the point is inside the grid.
bool sub_0855d30(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs, int32_t* pX, int32_t* pZ)
{
    return CellXzFromPointLs(pGrid, posLs, pX, pZ);
}

// @func 0x00855f60
void SetBlockedCell(Unk_SearchMapGrid* pGrid, uint32_t iCellIndex, bool bBlocked)
{
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "SetBlockedCell", 0x232);
    // Q14: the bit operations written out on a 64-bit index, matching the register order.
    const uint64_t i = iCellIndex;
    const uint64_t bit = (uint64_t)1 << (i & 63);
    uint64_t* pWords = GridBits(pGrid, 0)->m_pWords;
    if (bBlocked)
        pWords[i >> 6] |= bit;
    else
        pWords[i >> 6] &= ~bit;
}

// @func 0x00856040
uint8_t GetCell2NavPolyId(Unk_SearchMapGrid* pGrid, uint32_t iCellIndex)
{
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "GetCell2NavPolyId", 0x23e);
    return pGrid->m_probs.field_30[iCellIndex];
}

// @func 0x00856100
// The mask is a 32-bit argument: the original combines it with the zero-extended byte in 32-bit
// registers (or edx, r14d / andn edx, r14d, edx) [V 0x8561be].
void SetCellAdjacency(Unk_SearchMapGrid* pGrid, uint32_t iCellIndex, bool bSet, uint32_t mask)
{
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "SetCellAdjacency", 0x247);
    uint8_t* pAdjacency = pGrid->m_probs.field_48;
    if (bSet)
        pAdjacency[iCellIndex] |= mask;
    else
        pAdjacency[iCellIndex] &= ~mask;
}

// @func 0x008561e0
bool IsBlockedCell(Unk_SearchMapGrid* pGrid, uint32_t iCellIndex)
{
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "IsBlockedCell", 0x542);
    // Q14: TestBit written out with the index taken first, matching the register order.
    const uint64_t i = iCellIndex;
    return (GridBits(pGrid, 0)->m_pWords[i >> 6] >> (i & 63)) & 1;
}

// @func 0x00856b40
// Sets *pFound to 1 when targetPolyId is adjacent to curPoly or, recursively, to its neighbours
// up to depth 2.  The search does not stop at the first hit.
void CheckPolyAdjacencyRecursively(const Unk_NavPoly* curPoly, uint32_t targetPolyId, int32_t depth, int32_t* pFound)
{
    RECON_ASSERT(targetPolyId != kNavPolyNoAdjacent, "targetPolyId != NavPoly::kNoAdjacent", SEARCH_MAP_GRID_FILE,
                 "CheckPolyAdjacencyRecursively", 0x2cc);
    RECON_ASSERT(curPoly != NULL, "curPoly != NULL", SEARCH_MAP_GRID_FILE, "CheckPolyAdjacencyRecursively", 0x2cd);
    if (depth > 2)
        return;
    Unk_NavMeshHandle hMesh;
    hMesh.m_id = curPoly->m_meshId;
    const Unk_NavMesh* pNavMesh = sub_08990d0(&hMesh);
    RECON_ASSERT(pNavMesh != NULL, "pNavMesh != NULL", SEARCH_MAP_GRID_FILE, "CheckPolyAdjacencyRecursively", 0x2d1);
    depth++;
    const uint32_t numAdjacent = curPoly->m_numAdjacent;
    for (uint32_t i = 0; i < numAdjacent; i++) {
        const uint32_t adjId = curPoly->m_adjacent[i];
        if (adjId == targetPolyId)
            *pFound = 1;
        else if (adjId != kNavPolyNoAdjacent)
            CheckPolyAdjacencyRecursively(GetPoly(pNavMesh, adjId), targetPolyId, depth, pFound);
    }
}

// World point -> mesh-local point (the mesh locator at +0x80, inlined in 0x8578c0 / 0x857f10).
static inline Unk_Vec4 PointWsToLs(const Unk_NavMesh* pMesh, const Unk_Vec4& posWs)
{
    return Unk_Vec4(UnkQ_InvRotate(pMesh->m_locator.m_rot.m, _mm_sub_ps(posWs.m, pMesh->m_locator.m_pos.m)));
}

// @func 0x008578c0
// Sum of the probabilities in the cell rectangle of half sizes (a, b) around the cell of a
// world point (clamped to the grid); -1 when the point is outside the grid.
float sub_08578c0(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs, int32_t a, int32_t b)
{
    const Unk_Vec4 posLs = PointWsToLs(pMesh, posWs);
    int32_t iCell = -1;
    if (!sub_0855b00(pGrid, posLs, &iCell))
        return -1.0f;
    int32_t iX, iZ;
    XzFromCellIndexShared(&iX, &iZ, iCell, pGrid->m_iDimX, pGrid->m_iDimZ);
    int32_t iMinX = iX - a;
    if (iMinX < 0)
        iMinX = 0;
    int32_t iMaxX = iX + a;
    if (iMaxX > (int32_t)(pGrid->m_iDimX - 1))
        iMaxX = pGrid->m_iDimX - 1;
    int32_t iMinZ = iZ - b;
    if (iMinZ < 0)
        iMinZ = 0;
    int32_t iMaxZ = iZ + b;
    if (iMaxZ > (int32_t)(pGrid->m_iDimZ - 1))
        iMaxZ = pGrid->m_iDimZ - 1;
    return sub_0856ce0(pGrid, pGrid->m_probs.m_probabilityGrid, iMinX, iMaxX, iMinZ, iMaxZ, NULL);
}

// @func 0x008579f0
// 'SumGrid' [N] of the grid: the probability sum, asserted non-negative.
float sub_08579f0(Unk_SearchMapGrid* pGrid)
{
    const float sum = sub_0854670(&pGrid->m_probs);
    RECON_ASSERT(sum >= 0.f, "sum >= 0.f", SEARCH_MAP_GRID_FILE, "SumGrid", 0x3ca);
    return sum;
}

// @func 0x00857f10
// sub_0857a60 for the cell of a world point; -1 when the point maps to no cell.  The image does
// not set rsi for the call (0x857a60 does not read it); pMesh is passed here.
int32_t sub_0857f10(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs)
{
    const Unk_Vec4 posLs = PointWsToLs(pMesh, posWs);
    int32_t iCell = -1;
    sub_0855b00(pGrid, posLs, &iCell);
    if (iCell >= 0 && (uint32_t)iCell < sub_0852ee0(pGrid))
        return sub_0857a60(pGrid, pMesh, iCell);
    return -1;
}

// @func 0x00858030
// True when the cell of a local point is blocked, or when the point maps to no cell.
bool sub_0858030(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs)
{
    const uint32_t cellCount = sub_0852ee0(pGrid);
    int32_t iCell = -1;
    sub_0855b00(pGrid, posLs, &iCell);
    if (iCell < 0 || (uint32_t)iCell >= cellCount)
        return true;
    // Q14: TestBit written out with the index taken first, matching the register order.
    const uint64_t i = (uint64_t)(int64_t)iCell;
    return (GridBits(pGrid, 0)->m_pWords[i >> 6] >> (i & 63)) & 1;
}

// @func 0x008580f0
void ClearVisibleCellBit(Unk_SearchMapGrid* pGrid, uint32_t cellIndex)
{
    RECON_ASSERT(cellIndex < sub_0852ee0(pGrid), "cellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "ClearVisibleCellBit", 0x434);
    // Q14: the bit operations written out on a 64-bit index, matching the register order.
    const uint64_t i = cellIndex;
    uint64_t* pWords = GridBits(pGrid, 1)->m_pWords;
    if ((pWords[i >> 6] >> (i & 63)) & 1)
        pWords[i >> 6] &= ~((uint64_t)1 << (i & 63));
}

// @func 0x008581d0
// True when no cell is set in both bit arrays 3 and 4.  No callers.
bool sub_08581d0(Unk_SearchMapGrid* pGrid)
{
    for (uint64_t i = 0; i < sub_0852ee0(pGrid); i++) {
        if (TestBit(GridBits(pGrid, 3)->m_pWords, i) && TestBit(GridBits(pGrid, 4)->m_pWords, i))
            return false;
    }
    return true;
}

// @func 0x008582b0
// Lambda factor of the propagation: clamp(diffusionConstant * dt, 0, 1) / sub_0860c80()
// (inlined by PropagateProbability).  The count is converted unsigned [V].
float sub_08582b0(float diffusionConstant, float dt)
{
    const float f = ClampUnit(diffusionConstant * dt);
    return (1.0f / (float)(uint32_t)sub_0860c80()) * f;
}

// @func 0x00858310
void PropagateProbability(Unk_SearchMapGrid* pGrid, float diffusionConstant, float dt)
{
    RECON_ASSERT(diffusionConstant > 0.f, "diffusionConstant > 0.f", SEARCH_MAP_GRID_FILE, "PropagateProbability", 0x459);
    RECON_ASSERT(dt > 0.f, "dt > 0.f", SEARCH_MAP_GRID_FILE, "PropagateProbability", 0x45a);
    const float lambdaFactor = sub_08582b0(diffusionConstant, dt);
    RECON_ASSERT(lambdaFactor > 0.f, "lambdaFactor > 0.f", SEARCH_MAP_GRID_FILE, "PropagateProbability", 0x45c);
    InternalPropagateProbabilityIterations(pGrid, lambdaFactor);
}

// @func 0x00858460
// Three propagation passes (original -> propagation 0 -> temporary -> propagation 0) over the
// cells of (bit array 0 | the cells of sub_085a520) | bit array 3, with temporary buffers from a
// scoped temp allocator.
void InternalPropagateProbabilityIterations(Unk_SearchMapGrid* pGrid, float lambdaFactor)
{
    RECON_ASSERT(lambdaFactor > 0.f, "lambdaFactor > 0.f", SEARCH_MAP_GRID_FILE,
                 "InternalPropagateProbabilityIterations", 0x51d);
    const uint32_t cellCount = pGrid->field_17c;
    const uint32_t blockCount = pGrid->field_180;
    const uint32_t vectorCount = CellCountToVectorCount(cellCount);

    ScopedTempAllocator tempAlloc("", 0, "");
    uint64_t* pWords = new uint64_t[2 * blockCount];
    __m128* pTemp = new __m128[vectorCount];

    Unk_SearchMapBitArray cells;
    Unk_SearchMapBitArray mask;
    InitBitArray(&cells, pWords, cellCount);
    InitBitArray(&mask, pWords + blockCount, cellCount);

    sub_085a520(pGrid, &cells);
    sub_085aba0(&mask, GridBits(pGrid, 0), &cells);
    sub_085aba0(&mask, &mask, GridBits(pGrid, 3));
    sub_08612e0(pGrid, &mask, pGrid->m_probs.m_probabilityGrid, pGrid->m_probs.m_spuPropagationGrid0, lambdaFactor);
    sub_08612e0(pGrid, &mask, pGrid->m_probs.m_spuPropagationGrid0, pTemp, lambdaFactor);
    sub_08612e0(pGrid, &mask, pTemp, pGrid->m_probs.m_spuPropagationGrid0, lambdaFactor);
}

// @func 0x008586c0
// Adds the (non-negative part of the) probability of a cell to *pAccum and clears the cell.
// Original bug kept: the assert allows cellIdx == GetCellCount() ('<=').
void ClearSingleCellAndAccumulate(Unk_SearchMapGrid* pGrid, float* pAccum, int32_t cellIdx)
{
    RECON_ASSERT(cellIdx >= 0 && (uint32_t)cellIdx <= sub_0852ee0(pGrid), "cellIdx >= 0 && cellIdx <= GetCellCount()",
                 SEARCH_MAP_GRID_FILE, "ClearSingleCellAndAccumulate", 0x46b);
    const float prob = sub_0854390(&pGrid->m_probs, cellIdx);
    *pAccum += (prob > 0.0f) ? prob : 0.0f;
    sub_0854440(&pGrid->m_probs, cellIdx, 0.0f);
}

// @func 0x00858930
// Scales the normalisation output by 'scale'.
void sub_0858930(Unk_SearchMapGrid* pGrid, float scale)
{
    InternalNormalizeGrid(pGrid->m_probs.field_18, pGrid->field_17c, scale);
}

// @func 0x00858950
// Clears the probabilities, bit arrays 1, 3, 4, 5 and the visible timers.
void sub_0858950(Unk_SearchMapGrid* pGrid)
{
    sub_08540b0(pGrid);
    FillBitArray(GridBits(pGrid, 1), 0);
    FillBitArray(GridBits(pGrid, 3), 0);
    FillBitArray(GridBits(pGrid, 4), 0);
    FillBitArray(GridBits(pGrid, 5), 0);
    ClearVisibleTimerGrid(pGrid, sub_0852ee0(pGrid));
}

// @func 0x00858a70
void sub_0858a70(Unk_SearchMapGrid* pGrid)
{
    ValidateProbabilityGrid(&pGrid->m_probs);
}

// @func 0x00858a80
// CopyPropagation0ToPropagation1 of the grid's block.  The level id is not read.
void sub_0858a80(Unk_SearchMapGrid* pGrid, int32_t levelId)
{
    (void)levelId;
    InlineCopyPropagation0ToPropagation1(&pGrid->m_probs);
}

// @func 0x00858b40
// 'HandleSpuJobNormalizeResult' [N]: the normalisation output becomes the original, and the
// region SPU results (field_1c8) replace the region SPU infos.  The level id is not read.
void sub_0858b40(Unk_SearchMapGrid* pGrid, int32_t levelId)
{
    (void)levelId;
    InlineCopyNormalizationToOriginal(&pGrid->m_probs);
    RECON_ASSERT(pGrid->m_regionResult.GetNumRegions() > 0, "m_regionResult.GetNumRegions() > 0",
                 SEARCH_MAP_GRID_FILE, "HandleSpuJobNormalizeResult", 0x499);
    memcpy(pGrid->m_regionResult.m_pSpuInfos, pGrid->field_1c8,
           (size_t)pGrid->m_regionResult.m_numRegions * sizeof(Unk_SearchMapRegionSpuInfo));
}

// @func 0x00858c70
// Copies the exposure job's results back: destination bit blocks -> source bit blocks and the
// last visible times -> visible timers.
void HandleSpuJobExposureMapResult(Unk_SearchMapGrid* pGrid)
{
    RECON_ASSERT(pGrid->field_150 & 8, "m_bBuildDone", SEARCH_MAP_GRID_FILE, "HandleSpuJobExposureMapResult", 0x4a1);
    RECON_ASSERT(pGrid->field_17c > 0, "m_alignedCellCount > 0", SEARCH_MAP_GRID_FILE,
                 "HandleSpuJobExposureMapResult", 0x4a2);
    RECON_ASSERT(pGrid->field_180 > 0, "m_alignedBlockCount > 0", SEARCH_MAP_GRID_FILE,
                 "HandleSpuJobExposureMapResult", 0x4a3);
    memcpy(pGrid->m_probs.field_50, pGrid->m_probs.field_58, (pGrid->field_180 * 6) * sizeof(uint64_t));
    memcpy(pGrid->m_probs.field_38, pGrid->m_probs.field_40, pGrid->field_17c);
}

// @func 0x00858d70
void CopyBitBlockSrcToDst(Unk_SearchMapGrid* pGrid)
{
    const uint32_t alignedBlockCount = pGrid->field_180;
    RECON_ASSERT(alignedBlockCount > 0, "alignedBlockCount > 0", SEARCH_MAP_GRID_FILE, "CopyBitBlockSrcToDst", 0x4ac);
    memcpy(pGrid->m_probs.field_58, pGrid->m_probs.field_50, (alignedBlockCount * 6) * sizeof(uint64_t));
}

// @func 0x00858de0
// Visible timers -> last visible times.
void sub_0858de0(Unk_SearchMapGrid* pGrid)
{
    memcpy(pGrid->m_probs.field_40, pGrid->m_probs.field_38, pGrid->field_17c);
}

// @func 0x00858e00
// Marks the cell of a local point (when not blocked) and its adjacent cells (sub_0858f60, at most
// 32, flag 3) in destination bit block 5.  The cell count and the x, z of the cell are computed
// and not used.
void sub_0858e00(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs)
{
    const uint32_t cellCount = sub_0852ee0(pGrid);
    (void)cellCount;
    int32_t iCell = -1;
    if (!sub_0855b00(pGrid, posLs, &iCell))
        return;
    uint64_t* pBlock = pGrid->m_probs.field_58 + pGrid->field_180 * 5;
    int32_t iX, iZ;
    XzFromCellIndexShared(&iX, &iZ, iCell, pGrid->m_iDimX, pGrid->m_iDimZ);
    if (!TestBit(GridBits(pGrid, 0)->m_pWords, (int64_t)iCell))
        SetBit(pBlock, (int64_t)iCell);
    int32_t adjCells[32];
    int32_t numAdjCells = 0;
    sub_0858f60(pGrid, iCell, adjCells, &numAdjCells, 32, 3);
    for (int64_t i = 0; i < numAdjCells; i++)
        SetBit(pBlock, (int64_t)adjCells[i]);
}

// @func 0x0085aaa0
// 'IsCellAdjacency' [N]: the adjacency mask of the cell has a bit of 'mask'.
bool sub_085aaa0(Unk_SearchMapGrid* pGrid, int32_t iCell, int32_t dirMask)
{
    RECON_ASSERT(dirMask != kAdjacencyMaskNone, "mask != SearchMapGrid::kAdjacencyMaskNone", SEARCH_MAP_GRID_FILE,
                 "IsCellAdjacency", 0x55c);
    const uint32_t nIdx = (uint32_t)iCell;
    RECON_ASSERT(nIdx < sub_0852ee0(pGrid), "nIdx < GetCellCount()", SEARCH_MAP_GRID_FILE, "IsCellAdjacency", 0x55d);
    return (pGrid->m_probs.field_48[nIdx] & dirMask) != 0;
}

// @func 0x0085aba0
// dst = a | b over the shorter of a and b: four words per step, then the remaining 0-3 words
// (a fall-through switch; the image reloads the word pointers in each case).
void sub_085aba0(Unk_SearchMapBitArray* pDst, const Unk_SearchMapBitArray* pA, const Unk_SearchMapBitArray* pB)
{
    const uint32_t numWords = pA->m_numWords < pB->m_numWords ? pA->m_numWords : pB->m_numWords;
    const uint32_t numWords4 = numWords & ~3u;
    for (uint64_t i = 0; i < numWords4; i += 4) {
        pDst->m_pWords[i + 0] = pA->m_pWords[i + 0] | pB->m_pWords[i + 0];
        pDst->m_pWords[i + 1] = pA->m_pWords[i + 1] | pB->m_pWords[i + 1];
        pDst->m_pWords[i + 2] = pA->m_pWords[i + 2] | pB->m_pWords[i + 2];
        pDst->m_pWords[i + 3] = pA->m_pWords[i + 3] | pB->m_pWords[i + 3];
    }
    switch (numWords & 3) {
    case 3:
        pDst->m_pWords[numWords4 + 2] = pA->m_pWords[numWords4 + 2] | pB->m_pWords[numWords4 + 2];
    case 2:
        pDst->m_pWords[numWords4 + 1] = pA->m_pWords[numWords4 + 1] | pB->m_pWords[numWords4 + 1];
    case 1:
        pDst->m_pWords[numWords4] = pA->m_pWords[numWords4] | pB->m_pWords[numWords4];
    }
}

// @func 0x0085ac60
bool IsVisibleCell(Unk_SearchMapGrid* pGrid, uint32_t iCellIndex)
{
    RECON_ASSERT(iCellIndex < sub_0852ee0(pGrid), "iCellIndex < GetCellCount()", SEARCH_MAP_GRID_FILE,
                 "IsVisibleCell", 0x54b);
    // Q14: TestBit written out with the index taken first, matching the register order.
    const uint64_t i = iCellIndex;
    return (GridBits(pGrid, 1)->m_pWords[i >> 6] >> (i & 63)) & 1;
}

// Reconstruction by player8.
#include "unk/player-tu0867-extra.h"

// The area-energy functions share the same validation and walk: five live asserts at the
// caller's own lines (base, base+1, ...), then GetCellCount (inlined, 0x554), then every
// unblocked cell of the rectangle. The caller's extra check sits between the two (pre).
template<class Pre, class Fn>
static void ForEachEnergyCell(Unk_SearchMapGrid* g, const __m128* values, int x0,int x1,int z0,int z1,
                              const char* func, int line, Pre pre, Fn apply)
{
    RECON_ASSERT(values,"grid != NULL",SEARCH_MAP_GRID_FILE,func,line);
    RECON_ASSERT(x0>=0 && x0<=x1,"cellXStart >= 0 && cellXStart <= cellXEnd",SEARCH_MAP_GRID_FILE,func,line+1);
    RECON_ASSERT(unsigned(x1)<g->m_iDimX,"cellXEnd < GetDimensionX()",SEARCH_MAP_GRID_FILE,func,line+2);
    RECON_ASSERT(z0>=0 && z0<=z1,"cellZStart >= 0 && cellZStart <= cellZEnd",SEARCH_MAP_GRID_FILE,func,line+3);
    RECON_ASSERT(unsigned(z1)<g->m_iDimZ,"cellZEnd < GetDimensionZ()",SEARCH_MAP_GRID_FILE,func,line+4);
    pre();
    const auto count = sub_0852ee0(g);
    for (int x=x0; x<=x1; ++x) {
        for (int z=z0; z<=z1; ++z) {
            int i = sub_0855ae0(g,x,z);   // signed: the bit tests sign-extend it (movsxd, 0x85779e)
            if (TestBit(GridBits(g,0)->m_pWords,i) || TestBit(GridBits(g,1)->m_pWords,i)) continue;
            apply(i,count);
        }
    }
}

// @func 0x000853710
void sub_0853710(Unk_SearchMapGrid* g, Unk_NavMesh* mesh, const Unk_Vec4& center, const Unk_Vec4& minimum, const Unk_Vec4& cellSize)
{
    // BuildGrid. The first containing polygon to claim a cell supplies its height.
    RECON_ASSERT(mesh->m_numPolys>0,"pNavMesh->GetPolyCount() > 0",SEARCH_MAP_GRID_FILE,"BuildGrid",0x26d);
    g->m_regionResult.m_numRegions = mesh->m_numPolys;
    for (unsigned i=0; i<mesh->m_numPolys; ++i) {
        auto poly = GetPoly(mesh,i);
        NavPolyHandle handle(poly);
        auto lo = sub_089b4e0(poly), hi = sub_089b570(poly);
        auto begin = _mm_sub_ps(_mm_add_ps(mesh->m_50.m,lo.m),minimum.m);
        auto end = _mm_add_ps(_mm_sub_ps(_mm_add_ps(mesh->m_50.m,hi.m),minimum.m),cellSize.m);
        begin = _mm_mul_ps(begin,g->field_190.m);
        end = _mm_mul_ps(end,g->field_190.m);
        float y = lo.m[1]+.5f*(hi.m[1]-lo.m[1]);
        for (unsigned x=unsigned(begin[0]); x<unsigned(end[0]); ++x) {
            for (unsigned z=unsigned(begin[2]); z<unsigned(end[2]); ++z) {
                if (x>=g->m_iDimX || z>=g->m_iDimZ) continue;
                unsigned cell = sub_0855ae0(g,x,z);
                if (!IsBlockedCell(g,cell)) continue;
                Unk_Vec4 p = _mm_sub_ps(sub_0854d60(g,x,z).m,mesh->m_50.m);
                p.m[1] = y;
                if (!sub_089bef0(poly,p)) continue;
                Unk_Vec4 point = _mm_setzero_ps(), normal = _mm_setr_ps(0,1,0,0);
                sub_089c070(poly,&point,&normal,p);
                g->m_probs.field_28[cell] = sub_084d7c0(point.m[1]+mesh->m_50.m[1]-center.m[1]);
                SetBlockedCell(g,cell,false);
                unsigned id = handle.m_id.m_iPoly;
                g->m_probs.field_30[cell] = id;
                auto region = g->GetSearchMapRegionBasicInfoModified(id);
                if (region->m_regionId<0) {
                    region->m_regionId = id;
                    region->m_polyId = handle.m_id;
                }
            }
        }
    }
    sub_08562a0(g,mesh);
    for (int i=0; i<g->m_regionResult.m_numRegions; ++i) {
        auto region = g->GetSearchMapRegionBasicInfoModified(i);
        if (region->m_regionId<0) continue;
        auto poly = sub_08991d0(reinterpret_cast<const NavPolyHandle*>(&region->m_polyId));
        RECON_ASSERT(poly,"poly != NULL",SEARCH_MAP_GRID_FILE,"BuildGrid",0x2b8);
        region->m_polyId = NavPolyHandle(poly).m_id;
        Unk_Vec4 pos = _mm_add_ps(sub_089b430(poly).m,mesh->m_50.m);
        int cell = -1;
        if (sub_0855b00(g,pos,&cell)) {
            region->m_centerCell = cell;
            region->field_0c = sub_0884f50(poly).m[0];
        }
    }
    g->field_150 |= 8;
}

// @func 0x0008562a0 sym=_Z11sub_08562a0P17Unk_SearchMapGridPK11Unk_NavMesh
void sub_08562a0(Unk_SearchMapGrid* g, const Unk_NavMesh* mesh)
{
    for (unsigned x=0; x<g->m_iDimX; ++x) {
        for (unsigned z=0; z<g->m_iDimZ; ++z) {
            auto cell = sub_0855ae0(g,x,z);
            if (IsBlockedCell(g,cell)) continue;
            auto id = GetCell2NavPolyId(g,cell);
            Unk_NavMeshHandle handle;
            sub_08990b0(&handle,mesh);
            handle.m_id.m_iPoly = id;
            auto poly = sub_08991d0(reinterpret_cast<const NavPolyHandle*>(&handle));
            auto connect = [&](unsigned u,unsigned v,uint8_t mask) {
                if (u>=g->m_iDimX || v>=g->m_iDimZ) return;
                auto other = sub_0855ae0(g,u,v);
                auto dest = GetCell2NavPolyId(g,other);
                if (IsBlockedCell(g,other)) return;
                int adjacent = id==dest;
                if (!adjacent) CheckPolyAdjacencyRecursively(poly,dest,0,&adjacent);
                if (adjacent) SetCellAdjacency(g,cell,true,mask);
            };
            connect(x,z+1,1);
            connect(x,z-1,2);
            connect(x-1,z,4);
            connect(x+1,z,8);
        }
    }
}

// @func 0x000856ce0
float sub_0856ce0(Unk_SearchMapGrid* g, const __m128* values, int x0, int x1, int z0, int z1, void* counter)
{
    // GetAreaEnergySum. The optional pointer receives an accumulated count.
    float sum = 0;
    ForEachEnergyCell(g,values,x0,x1,z0,z1,"GetAreaEnergySum",0x355,[]{},[&](unsigned i, unsigned count) {
        float v = InternalGetProbability(values,i,count);
        RECON_ASSERT(v>=0,"probability >= 0.f",SEARCH_MAP_GRID_FILE,"GetAreaEnergySum",0x367);
        if (counter) ++*static_cast<int*>(counter);
        sum += v>0 ? v:0;
    });
    return sum;
}

// @func 0x000857170
float GetAreaEnergyPeak(Unk_SearchMapGrid* g, const __m128* values, int x0, int x1, int z0, int z1, int* counter)
{
    float peak = -1;
    ForEachEnergyCell(g,values,x0,x1,z0,z1,"GetAreaEnergyPeak",0x376,[]{},[&](unsigned i, unsigned count) {
        float v = InternalGetProbability(values,i,count);
        if (counter) ++*counter;
        if (v>peak) peak = v;
    });
    return peak;
}

// @func 0x000857550
void SetAreaAverageEnergy(Unk_SearchMapGrid* g, __m128* values, int x0, int x1, int z0, int z1, float energy)
{
    ForEachEnergyCell(g,values,x0,x1,z0,z1,"SetAreaAverageEnergy",0x39b,[&]{
        RECON_ASSERT(energy>=0,"fAverageEnergy >= 0.f",SEARCH_MAP_GRID_FILE,"SetAreaAverageEnergy",0x3a0);
    },[&](unsigned i, unsigned count) {
        InternalSetProbability(values,i,count,energy);
    });
}

// @func 0x000857a60
int32_t sub_0857a60(Unk_SearchMapGrid* g, const Unk_NavMesh* mesh, int32_t cell)
{
    if (cell<0 || unsigned(cell)>=sub_0852ee0(g)) return -1;
    int x,z;
    sub_0855130(g,&x,&z,cell);
    auto center = sub_0854d60(g,x,z);
    const int width = g->m_iDimX, depth = g->m_iDimZ;
    x = x<0 ? 0 : x>=width ? width-1:x;
    z = z<0 ? 0 : z>=depth ? depth-1:z;
    auto index = sub_0855ae0(g,x,z);
    if (!TestBit(GridBits(g,0)->m_pWords,index)) return index;
    const unsigned count = sub_0852ee0(g);
    for (int radius=1; radius<(width>depth ? width:depth); ++radius) {
        int best = -1;
        float nearest = __FLT_MAX__;
        for (int i=0; i<8; ++i) {
            int u = x+radius*sub_0860c90(i,0);
            int v = z+radius*sub_0860c90(i,1);
            if (unsigned(u)>=g->m_iDimX || unsigned(v)>=g->m_iDimZ) continue;
            int n = sub_0855ae0(g,u,v);
            if (TestBit(GridBits(g,0)->m_pWords,n)) continue;
            auto d = _mm_sub_ps(center.m,sub_0854f00(g,n).m);
            float distance = UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
            if (distance<nearest) { nearest=distance; best=n; }
        }
        if (best>=0 && unsigned(best)<count) return best;
    }
    return -1;
}

// @func 0x000858f60 sym=_Z11sub_0858f60P17Unk_SearchMapGridiPiS1_ii
void sub_0858f60(Unk_SearchMapGrid* g, int32_t cell, int32_t* out, int32_t* count, int32_t capacity, int32_t range)
{
    // GetAdjacencyCells. Diagonals reached by two different paths are retained.
    *count = 0;
    int x,z;
    sub_0855130(g,&x,&z,cell);
    auto add = [&](int from, int u,int v,int mask) {
        if (unsigned(u)>=g->m_iDimX || unsigned(v)>=g->m_iDimZ || !sub_085aaa0(g,from,mask)) return -1;
        int next = sub_0855ae0(g,u,v);
        if (TestBit(g->m_pBlockedBits,next)) return -1;
        // Inlined SimpleAddCellIndex: store, increment, then assert (0x85911c..0x85912a).
        out[*count] = next;
        ++*count;
        RECON_ASSERT(*count<=capacity,"(*numAdj) <= maxNum",SEARCH_MAP_GRID_FILE,"SimpleAddCellIndex",0x567);
        return next;
    };
    auto visit = [&](int dx,int dz,int mask) {
        if (range<1) return;
        int u=x+dx, v=z+dz;
        int next = add(cell,u,v,mask);
        if (next<0 || range<2) return;
        if (dx) {
            add(next,u,v+1,1);
            add(next,u,v-1,2);
        } else {
            add(next,u+1,v,8);
            add(next,u-1,v,4);
        }
        if (range>=3) add(next,u+dx,v+dz,mask);
    };
    visit(1,0,8);
    visit(-1,0,4);
    visit(0,1,1);
    visit(0,-1,2);
    RECON_ASSERT(*count<=capacity,"(*numAdj) <= maxNum",SEARCH_MAP_GRID_FILE,"GetAdjacencyCells",0x63c);
}

// @func 0x00085a520
void sub_085a520(Unk_SearchMapGrid* g, Unk_SearchMapBitArray* out)
{
    unsigned count = sub_0852ee0(g);
    for (unsigned i=0; i<count; ++i) {
        if (!TestBit(GridBits(g,1)->m_pWords,i) && !TestBit(GridBits(g,3)->m_pWords,i)) continue;
        SetBit(out->m_pWords,i);
        int x,z;
        sub_0855130(g,&x,&z,i);
        auto include = [&](int u,int v,int mask) {
            if (unsigned(u)>=g->m_iDimX || unsigned(v)>=g->m_iDimZ || !sub_085aaa0(g,i,mask)) return;
            auto n = sub_0855ae0(g,u,v);
            RECON_ASSERT(n<count,"adjCell < cellCount",SEARCH_MAP_GRID_FILE,"AdjacentCells",0x530);
            SetBit(out->m_pWords,n);
        };
        include(x-1,z,4);
        include(x+1,z,8);
        include(x,z-1,2);
        include(x,z+1,1);
    }
}
