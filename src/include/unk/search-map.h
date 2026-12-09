// Search map types shared by the reconstructed shared/src/gamelib/gameplay/ai/search-map-*.cpp
// TUs (search-map-influence.cpp TU 863, search-map-region.cpp TU 864, search-map-level.cpp
// TU 865) and the declarations of their callees in search-map-grid.cpp (TU 867),
// search-map.cpp (TU 868), search-map-shared.cpp (TU 871), search-map-portal.cpp (TU 996).
// NOT an original header.  The original header is '.\gamelib/gameplay/ai/search-map.h'
// (assert file string of the inlined SetLevelId / ValidateChecksum / GetNumLinkedNavMeshs).
//
// Owner: o55-gai-1 (first author).  Others may append; do not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
// Type names are placeholders (Unk_*): no type-registration record names these classes.
//
// search-map-post-process.cpp (TU 994) predates this header and still declares its own
// partial Unk_SearchMap / Unk_SearchMapGrid; there 'Unk_SearchMapGrid' is the object this
// header calls Unk_SearchMapLevel (sub_085c5b0's result).
#ifndef UNK_SEARCH_MAP_H
#define UNK_SEARCH_MAP_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/nav.h"        // Unk_NavMesh, Unk_NavMeshHandle, Unk_NavId, Locator

struct Unk_JobHandle;       // unk/startup.h (job counter)

#define SEARCH_MAP_H_FILE ".\\gamelib/gameplay/ai/search-map.h"

static const int32_t kMaxNumNavMeshsInLevel = 16;   // [N] assert text; value from 'cmp 0x11' [V]
static const int32_t kMaxNumSearchMapLevels = 3;    // [N] assert text; value from 'cmp 2; ja' [V]

// Axis-aligned box: min / max.  The default constructor sets an empty box (+FLT_MAX,
// -FLT_MAX), seen unrolled over a local array in FindBestNavMeshInfoWs (0x84d858). [V] [I name]
struct Unk_SearchMapAabb
{
    Unk_Vec4 m_min;   // +0x00
    Unk_Vec4 m_max;   // +0x10

    Unk_SearchMapAabb()
        : m_min(_mm_set1_ps(3.40282347e+38f)), m_max(_mm_set1_ps(-3.40282347e+38f)) {}
    Unk_SearchMapAabb(__m128 mn, __m128 mx) : m_min(mn), m_max(mx) {}
};

// ---------------------------------------------------------------------------
// Per-nav-mesh search grid (search-map-grid.cpp, TU 867), reached through
// Unk_NavMesh::m_pSearchMapGrid (+0x100).  Partial; offsets [V].
// ---------------------------------------------------------------------------

// Cell-probability block at grid +0xc8 (get 0x854390 / set 0x854440 / sum 0x854670).
// Size UNRESOLVED (at most 0x60: the next known grid field is +0x128).
struct Unk_SearchMapProbs
{
    uint8_t m_data[0x60];
};
float sub_0854390(const Unk_SearchMapProbs* p, uint32_t iCell);          // probability of a cell [I]
void  sub_0854440(Unk_SearchMapProbs* p, uint32_t iCell, float prob);    // set a cell [I]
float sub_0854670(const Unk_SearchMapProbs* p);                          // total [I]

// Region tables (search-map-region.cpp).  Basic info 0x10 bytes, SPU info 0x20 bytes. [V size]
struct Unk_SearchMapRegionBasicInfo
{
    Unk_NavId m_polyId;           // +0x00 [V] compared with a NavPolyHandle as one qword (0x84ced0)
    int16_t   m_regionId;         // +0x08 [N 'regionInfo.m_regionId >= 0']
    int16_t   m_centerCell;       // +0x0a [V] cell index or < 0 [I role]
    uint8_t   pad_0c[4];
};

struct Unk_SearchMapRegionSpuInfo
{
    uint8_t   pad_00[2];
    int16_t   m_probCenterCell;   // +0x02 [V] cell index or < 0 [I role]
    uint8_t   pad_04[0x1c];
};

// 'm_regionResult' [N assert text]: count and the two tables.
struct Unk_SearchMapRegionResult
{
    int32_t                       m_numRegions;     // +0x00 [V] 'GetNumRegions()' [N]
    uint8_t                       pad_04[4];
    Unk_SearchMapRegionBasicInfo* m_pBasicInfos;    // +0x08 [V]
    Unk_SearchMapRegionSpuInfo*   m_pSpuInfos;      // +0x10 [V]

    int32_t GetNumRegions() const { return m_numRegions; }
};

struct Unk_SearchMapGrid
{
    uint64_t*          m_pBlockedBits;   // +0x000 [V] cell bit set tested before adding a cell [I role]
    uint8_t            pad_008[0x18];
    uint64_t*          m_pBits20;        // +0x020 [V] cell bit set cleared for every added cell [I role]
    uint8_t            pad_028[0x98];
    uint32_t           m_checksum0;      // +0x0c0 [N] 0x12345678
    uint8_t            pad_0c4[4];
    Unk_SearchMapProbs m_probs;          // +0x0c8 [V]
    uint32_t           m_checksum1;      // +0x128 [N] 0x12345678
    uint8_t            pad_12c[0x34];
    Unk_Vec4           m_160;            // +0x160 [V] local point used when a region has no centre cell [I]
    uint8_t            pad_170[0x30];
    int32_t            m_levelId;        // +0x1a0 [V] [I name, from 'SetLevelId']
    uint8_t            pad_1a4[4];
    Unk_NavMeshHandle  m_hMesh;          // +0x1a8 [V] owning nav mesh
    Unk_SearchMapRegionResult m_regionResult;   // +0x1b0 [N]

    // search-map.h inlines [N function names in the assert texts].
    void SetLevelId(int32_t levelId)
    {
        RECON_ASSERT(levelId >= 0 && levelId < kMaxNumSearchMapLevels,
                     "levelId >= 0 && levelId < kMaxNumSearchMapLevels",
                     SEARCH_MAP_H_FILE, "SetLevelId", 0x340);
        m_levelId = levelId;
    }
    void ValidateChecksum() const
    {
        RECON_ASSERT(m_checksum0 == 0x12345678 && m_checksum1 == 0x12345678,
                     "m_checksum0 == 0x12345678 && m_checksum1 == 0x12345678",
                     SEARCH_MAP_H_FILE, "ValidateChecksum", 0x2ed);
    }

    // search-map-region.cpp (TU 864) [N assert function names].
    Unk_SearchMapRegionBasicInfo* GetSearchMapRegionBasicInfo(int32_t Index);           // 0x84c830
    Unk_SearchMapRegionBasicInfo* GetSearchMapRegionBasicInfoModified(int32_t Index);   // 0x84c890
    Unk_SearchMapRegionSpuInfo*   GetSearchMapRegionSpuInfo(int32_t Index);             // 0x84c8f0
    Unk_SearchMapRegionSpuInfo*   GetSearchMapRegionSpuInfoModified(int32_t Index);     // 0x84c950
};

// search-map-grid.cpp (TU 867), not reconstructed.  Roles [I] from the callers in TUs 863-865.
uint32_t sub_0852ee0(Unk_SearchMapGrid* pGrid);                     // number of cells
float    sub_08536b0(Unk_SearchMapGrid* pGrid);                     // cell size
void     sub_08540b0(Unk_SearchMapGrid* pGrid);                     // UNRESOLVED (per-mesh reset)
void     sub_0854cd0(Unk_SearchMapGrid* pGrid, int32_t levelId);    // UNRESOLVED
uint32_t sub_0854d40(Unk_SearchMapGrid* pGrid);                     // cells along x
uint32_t sub_0854d50(Unk_SearchMapGrid* pGrid);                     // cells along z
Unk_Vec4 sub_0854d60(Unk_SearchMapGrid* pGrid, int32_t x, int32_t z);   // local cell position
Unk_Vec4 sub_0854f00(Unk_SearchMapGrid* pGrid, uint32_t iCell);     // local cell position
void     sub_0855130(Unk_SearchMapGrid* pGrid, int32_t* pX, int32_t* pZ, uint32_t iCell);   // cell -> x, z
float    sub_0855950(Unk_SearchMapGrid* pGrid, int32_t iCell);      // cell height
int32_t  sub_0855a10(Unk_SearchMapGrid* pGrid);                     // UNRESOLVED (a count)
uint32_t sub_0855ae0(Unk_SearchMapGrid* pGrid, int32_t x, int32_t z);   // x, z -> cell
float    sub_08578c0(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs,
                     int32_t a, int32_t b);                         // UNRESOLVED
float    sub_08579f0(Unk_SearchMapGrid* pGrid);                     // probability sum
int32_t  sub_0857f10(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs);   // cell at a point, < 0 if none
void     sub_0858930(Unk_SearchMapGrid* pGrid, float scale);        // scale probabilities
void     sub_0858950(Unk_SearchMapGrid* pGrid);                     // clear probabilities
void     HandleSpuJobExposureMapResult(Unk_SearchMapGrid* pGrid);   // 0x858c70 [N, DB]
bool     sub_085aaa0(Unk_SearchMapGrid* pGrid, int32_t iCell, int32_t dirMask);   // neighbour in direction (1/2/4/8)

// ---------------------------------------------------------------------------
// Search map level (search-map-level.cpp, TU 865): up to kMaxNumNavMeshsInLevel linked nav
// meshes.  At least 0x1828 bytes. [V offsets]
// ---------------------------------------------------------------------------

// One linked nav mesh (0x40 bytes).  Copied member by member (AddNavMeshInfo 0x84df00).
struct Unk_SearchMapNavMeshInfo
{
    Unk_NavMeshHandle    m_hMesh;      // +0x00 [V]
    alignas(16) int32_t  m_levelId;    // +0x10 [V] [I name]
    Unk_Vec4             m_20;         // +0x20 [V] UNRESOLVED role
    Unk_Vec4             m_30;         // +0x30 [V] UNRESOLVED role
};

struct Unk_SearchMapLevel
{
    Unk_SearchMapNavMeshInfo m_entries[16];           // +0x000 [V]
    int32_t                  m_numLinkedNavMeshs;     // +0x400 [N]
    uint8_t                  pad_404[0x1420];
    int32_t                  m_levelId;               // +0x1824 [V] [I name, from 'newLevelId']

    int32_t GetNumLinkedNavMeshs() const
    {
        RECON_ASSERT(m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel,
                     "m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                     SEARCH_MAP_H_FILE, "GetNumLinkedNavMeshs", 0x410);
        return m_numLinkedNavMeshs;
    }

    // search-map-level.cpp (TU 865).  Members: the assert texts of 0x84d800 / 0x84df00 name
    // m_numLinkedNavMeshs unqualified; the unnamed functions are taken as members too [I].
    int32_t                   sub_084d6c0() const;                       // total cells
    int32_t                   sub_084d730() const;                       // sum of sub_0855a10
    Unk_SearchMapNavMeshInfo* FindBestNavMeshInfoWs(const Unk_Vec4& posWs);   // 0x84d800 [N]
    void                      sub_084dac0();                             // sub_08540b0 on every grid
    void                      sub_084db20();                             // sub_0854cd0(grid, m_levelId) on every grid
    void                      SetupLevelWithNavMeshs(int32_t newLevelId,
                                                     const Unk_SearchMapNavMeshInfo* const* ppInfos,
                                                     int32_t iNumNavMeshs);       // 0x84db80 [N]
    bool                      sub_084ddb0(const Unk_Vec4& posWs) const;  // point inside a mesh box
    void                      sub_084de60();                             // sub_084dac0 + sub_084db20
    void                      AddNavMeshInfo(const Unk_SearchMapNavMeshInfo& info);   // 0x84df00 [N]
    void                      sub_084df80();                             // collect SPU results, validate
    float                     sub_084e040(const Unk_Vec4& posWs, int32_t a, int32_t b);
    float                     sub_084e0a0() const;                       // total probability
    float                     sub_084e120(float* pOut) const;            // sum-cull-accumulate over the grids
    int32_t                   sub_084e1e0(const Unk_Vec4& posWs);        // cell at a point, -1 if none
    void                      sub_084e230() const;                       // clear every grid
    float                     sub_084e290() const;                       // sum of the mesh areas [I]
};

// ---------------------------------------------------------------------------
// Search map (search-map.cpp, TU 868).  Partial. [V offsets]
// ---------------------------------------------------------------------------
struct Unk_SearchMap
{
    uint8_t        pad_00[4];
    uint16_t       field_04;      // +0x04 [V] 1 after a point influence, 0 after a normalisation
    uint8_t        pad_06[2];
    int32_t        field_08;      // +0x08 [V] reset to 0 by the influences
    uint8_t        pad_0c[4];
    Unk_Vec4       field_10;      // +0x10 [V] last point influence position
    int32_t        field_20;      // +0x20 [V] clock frame of the last point influence
    uint8_t        pad_24[0xc];
    Unk_Vec4       field_30;      // +0x30 [V] last area influence position
    int32_t        field_40;      // +0x40 [V] clock frame of the last area influence
    uint8_t        field_44;      // +0x44 [V] set by the point influence
    uint8_t        field_45;      // +0x45 [V] set by the area influence
    uint8_t        pad_46[2];
    int32_t        m_numLevels;   // +0x48 [V]
    uint8_t        pad_4c[0x489c];
    Unk_JobHandle* field_48e8;    // +0x48e8 [V] job counters waited on and cleared [I]
    Unk_JobHandle* field_48f0;    // +0x48f0 [V]
};

extern uint8_t g_1520754[];   // search-map settings (debug flags); byte +0x38 [V] [I role]

Unk_SearchMapLevel* sub_085c550(Unk_SearchMap* pMap, int32_t i);   // level i (second accessor) [I]
Unk_SearchMapLevel* sub_085c5b0(Unk_SearchMap* pMap, int32_t i);   // level i
int32_t             sub_085c7d0(Unk_SearchMap* pMap, const Unk_Vec4& posWs);   // level index of a point, < 0 if none
void                sub_085bf10(Unk_SearchMap* pMap);              // UNRESOLVED (debug / validation)

// search-map-shared.cpp (TU 871).
int32_t InternalLevelFindBestSearchGridWs(const Unk_Vec4& posWs, int32_t numGrids,
                                          Unk_SearchMapGrid* const* ppGrids, const Locator* pLocs,
                                          const Unk_SearchMapAabb* pBoxesLs);   // 0x865bb0 [N]
bool    sub_0865f50(const Unk_Vec4& posWs, const Locator& loc, const Unk_SearchMapAabb& boxLs,
                    float a, float b);                                         // point in box [I]

// search-map-portal.cpp (TU 996).
void AddTemporaryPortals(Unk_SearchMapLevel* pLevel, const Unk_SearchMapNavMeshInfo* const* ppInfos,
                         int32_t numInfos);                                    // 0x970e70 [N]

// search-map-post-process.cpp (TU 994).  0x96ee50 forwards to
// InternalSearchMapGridSumCullAndAccumulate; the float result and the float out-parameter
// are [V] from the caller 0x84e120 (TU 994 itself declares it as void*(void*, void*)).
float sub_096ee50(Unk_SearchMapGrid* pGrid, float* pOut);

// ---------------------------------------------------------------------------
// Functions of the reconstructed TUs used across TUs.
// ---------------------------------------------------------------------------

// search-map-influence.cpp (TU 863)
bool AddAreaProbabilityWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, const Unk_Vec4& posWs,
                          float radius, float amount);                                    // 0x84c2a0 [N]
void NormalizeVisibleProbability(Unk_SearchMap* pMap, int32_t iTotalCells, float fTotalSum);  // 0x84c030 [N]

// search-map-level.cpp (TU 865): members of Unk_SearchMapLevel (above), and
float  sub_084d7a0(int8_t height);   // stored height byte -> height (h / 127 * 4)
int32_t sub_084d7c0(float height);   // height -> stored height byte (clamped to +-4, rounded up)

#endif // UNK_SEARCH_MAP_H
