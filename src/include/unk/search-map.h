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
// Also used by search-map-post-process.cpp (TU 994), search-map-kick-job.cpp (TU 997) and
// search-map-portal.cpp (TU 996).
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
    uint8_t            pad_12c[0x24];
    uint8_t            field_150;        // +0x150 [V] 0 when constructed (o55-nav-5)
    uint8_t            pad_151[0xf];
    Unk_Vec4           m_160;            // +0x160 [V] local point used when a region has no centre cell [I]
    // +0x170..+0x19f split by o55-nav-5 from the inlined constructor (nav-mesh-login.cpp 0x88fac3).
    uint64_t           field_170;        // +0x170 [V] 0 when constructed
    float              field_178;        // +0x178 [V] -1.0f when constructed
    uint32_t           field_17c;        // +0x17c [V] 0 when constructed
    uint32_t           field_180;        // +0x180 [V] 0 when constructed
    uint8_t            pad_184[0xc];
    Unk_Vec4           field_190;        // +0x190 [V] (-1, -1, -1, -1) when constructed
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
    void*              field_1c8;        // +0x1c8 [V] freed by sub_0853dd0 (o55-nav-5); size 0x1d0 [V new 0x88fac3]

    // Constructor, inlined by NavMesh login (0x88fac3, o55-nav-5).  The stores are [V]; the
    // memsets stand for zero-initialised members whose types are UNRESOLVED.
    Unk_SearchMapGrid()
    {
        __builtin_memset(this, 0, 0xc0);
        m_checksum0 = 0x12345678;
        __builtin_memset(&m_probs, 0, sizeof(m_probs));
        m_checksum1 = 0x12345678;
        field_150 = 0;
        m_160 = _mm_setzero_ps();
        field_170 = 0;
        field_178 = -1.0f;
        field_17c = 0;
        field_180 = 0;
        field_190 = _mm_set1_ps(-1.0f);
        m_levelId = -1;
        m_regionResult.m_pBasicInfos = NULL;
        m_regionResult.m_pSpuInfos = NULL;
        field_1c8 = NULL;
        m_regionResult.m_numRegions = 0;
        m_hMesh.m_id.m_index = 0;
        m_hMesh.m_id.m_unique = 0;
        m_hMesh.m_id.m_iPoly = 0;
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
// Search map portals (search-map-portal.cpp TU 996, search-map-kick-job.cpp TU 997).
// Appended by o55-gai-2.  Offsets [V]; names [N] where an assert text gives them.
// ---------------------------------------------------------------------------
static const int32_t kMaxNumPortalPolys = 4;                       // [N]; 'cmp 5; jge' (0x970496) [V]
static const int32_t kMaxNumSearchMapNavLinkPortalsPerLevel = 32;  // [N]; 'cmp 0x21; jb' (0x972a07) [V]
static const int32_t kMaxNumSearchMapTapPortalsPerLevel = 32;      // [N]; 'cmp 0x21; jb' (0x972b23) [V]
static const int32_t kMaxNumSearchMapAllPortals = 64;              // [N]; 'cmp 0x41; jb' (0x972c98) [V]
// Declared by o55-nav-5 for nav-mesh-login.cpp.  sub_0852a50: 'Init' ('pNavMesh != NULL' [N]);
// sub_0853dd0: frees the grid buffers (the out-of-line destructor body; the caller then deletes).
void     sub_0852a50(Unk_SearchMapGrid* pGrid, Unk_NavMesh* pNavMesh, uint32_t a, uint32_t b);   // Init; a, b UNRESOLVED (0, 0 at login)
void     sub_0853dd0(Unk_SearchMapGrid* pGrid);
static const int32_t kMaxNumSearchMapNavMeshs = 16;                // [N]; 'cmp 0x11; jb' (0x972c5e) [V]
static const int32_t kMaxNumSearchGridsNormalizationJob = 32;      // [N]; 'cmp 0x21; jl' (0x97338e) [V]

// Cell rectangle of a portal side on its search grid.  Constructed to -1 (0x9723a7);
// field names from the Validate assert texts (search-map.h lines 0x14a / 0x14b). [N]
struct Unk_SearchMapCellRect
{
    int32_t m_iMinX;   // +0x00
    int32_t m_iMaxX;   // +0x04
    int32_t m_iMinZ;   // +0x08
    int32_t m_iMaxZ;   // +0x0c

    Unk_SearchMapCellRect() : m_iMinX(-1), m_iMaxX(-1), m_iMinZ(-1), m_iMaxZ(-1) {}
    void Validate() const
    {
        RECON_ASSERT(m_iMinX >= 0 && m_iMaxX >= m_iMinX, "m_iMinX >= 0 && m_iMaxX >= m_iMinX",
                     SEARCH_MAP_H_FILE, "Validate", 0x14a);
        RECON_ASSERT(m_iMinZ >= 0 && m_iMaxZ >= m_iMinZ, "m_iMinZ >= 0 && m_iMaxZ >= m_iMinZ",
                     SEARCH_MAP_H_FILE, "Validate", 0x14b);
    }
};

// Portal as built by BuildNavLinkPortal / BuildTapPortal (0xa0 bytes: the stack arrays of 32 in
// 0x970e70 and 0x971840 have a 0xa0 stride).  Constructor (inlined there, not reconstructed):
// level ids and poly indices -1, handles and poly handles 0, flags and counts 0, m_hAp from
// sub_0898520(&h, NULL).  alignas(16) INFERRED: 0x9c bytes of fields in a 0xa0 stride.
struct Unk_SearchMapLevel;
struct alignas(16) Unk_SearchMapFullPortal
{
    int32_t               m_srcLevelId;          // +0x00 [V] level id of the source side [I name]
    int32_t               m_dstLevelId;          // +0x04 [V]
    Unk_NavMeshHandle     m_hSrcMesh;            // +0x08 [V]
    Unk_NavMeshHandle     m_hDstMesh;            // +0x10 [V]
    Unk_SearchMapCellRect m_srcRect;             // +0x18 [V] (0x970870)
    Unk_SearchMapCellRect m_dstRect;             // +0x28 [V]
    bool                  m_38;                  // +0x38 [V] set with m_39 by the builders
    bool                  m_39;                  // +0x39 [V]
    bool                  m_valid;               // +0x3a [V] both sides have polys and level ids
    uint8_t               pad_3b;
    uint32_t              m_iSrcPoly0;           // +0x3c [V] poly indices into the meshes (GetPoly)
    uint32_t              m_iDstPoly0;           // +0x40 [V]
    uint32_t              m_iSrcPoly1;           // +0x44 [V]
    uint32_t              m_iDstPoly1;           // +0x48 [V]
    uint8_t               pad_4c[4];
    Unk_NavId             m_srcPolys[kMaxNumPortalPolys];   // +0x50 [V] NavPolyHandle ids
    Unk_NavId             m_dstPolys[kMaxNumPortalPolys];   // +0x70 [V]
    int32_t               m_iNumSrcPortalPoly;   // +0x90 [N]
    int32_t               m_iNumDstPortalPoly;   // +0x94 [N]
    uint32_t              m_hAp;                 // +0x98 [V] action pack handle (sub_0898520 / sub_0898540)

    // search-map-portal.cpp (TU 996).
    bool sub_0970280() const;                                        // GetPoly checks, returns true
    void BuildNavLinkPortal(const Unk_SearchMapLevel* pLevel);   // 0x970350 [N]
    void BuildTapPortal(const Unk_SearchMapLevel* pLevel);       // 0x970650 [N]
    void sub_0970870();                                              // cell rectangles of both sides
    bool sub_0970c40(const Unk_SearchMapFullPortal& other) const;    // same or reverse portal [I]
    bool sub_0970dd0() const;                                        // both meshes resolve
};

// Portal as stored in a search map level and handed to the normalization job (0x50 bytes:
// level arrays and the job's portal array have a 0x50 stride; 0x44 bytes are copied).
// alignas(16) INFERRED from that stride.
struct alignas(16) Unk_SearchMapPortal
{
    int32_t               m_srcLevelId;   // +0x00 [V]
    int32_t               m_dstLevelId;   // +0x04 [V]
    Unk_NavMeshHandle     m_hSrcMesh;     // +0x08 [V]
    Unk_NavMeshHandle     m_hDstMesh;     // +0x10 [V]
    Unk_SearchMapCellRect m_srcRect;      // +0x18 [V]
    Unk_SearchMapCellRect m_dstRect;      // +0x28 [V]
    bool                  m_valid;        // +0x38 [V]
    uint8_t               pad_39[3];
    uint32_t              m_hAp;          // +0x3c [V] action pack handle, -1 constructed
    uint32_t              m_checksum;     // +0x40 [V] 0x12345678 once converted

    // Constructor (0x972381, 0x9730e0): handles cleared, rectangles and m_hAp -1.
    // INFERRED: the handle clears stand for a NavMeshHandle constructor (stores of the
    // 16-, 32- and 16-bit parts).
    Unk_SearchMapPortal() : m_hAp(0xffffffff)
    {
        m_hSrcMesh.m_id.m_index = 0;
        m_hSrcMesh.m_id.m_iPoly = 0;
        m_hSrcMesh.m_id.m_unique = 0;
        m_hDstMesh.m_id.m_index = 0;
        m_hDstMesh.m_id.m_iPoly = 0;
        m_hDstMesh.m_id.m_unique = 0;
    }
    Unk_SearchMapPortal(const Unk_SearchMapFullPortal& src);   // 0x972370 (TU 996)
    bool sub_0970e20() const;                                  // both meshes resolve (TU 996)
};

// Per-level input of the tap-portal generation (0x971790): 3 records of 0x88 bytes, then the
// level count 'mergeInfo.m_numLevels' [N] at +0x198 [V].  Record contents are read only by
// 0x971840 (not reconstructed): +0x00 16 pointers, +0x80 their count [V].
struct Unk_SearchMapMergeInfo
{
    struct Level
    {
        void*   m_entries[16];   // +0x00 [V] UNRESOLVED type (+0x40 count, +0x44 action pack handles)
        int32_t m_numEntries;    // +0x80 [V]
        uint8_t pad_84[4];
    };
    Level   m_levels[3];         // +0x000
    int32_t m_numLevels;         // +0x198 [N]
};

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
    // pad_404[0x1420] split by o55-gai-2 (portal arrays [V] 0x9729b0, 0x972240):
    uint8_t                  pad_404[0xc];
    Unk_SearchMapPortal      m_navLinkPortals[kMaxNumSearchMapNavLinkPortalsPerLevel];   // +0x410 [V]
    int32_t                  m_numNavLinkPortals;     // +0xe10 [N]
    uint8_t                  pad_e14[0xc];
    Unk_SearchMapPortal      m_tapPortals[kMaxNumSearchMapTapPortalsPerLevel];           // +0xe20 [V]
    int32_t                  m_numTapPortals;         // +0x1820 [N]
    int32_t                  m_levelId;               // +0x1824 [V] [I name, from 'newLevelId']
    // sizeof 0x1830 [V]: stride of the levels in the search map (0x9717c3).

    int32_t GetNumLinkedNavMeshs() const
    {
        RECON_ASSERT(m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel,
                     "m_numLinkedNavMeshs >= 0 && m_numLinkedNavMeshs <= kMaxNumNavMeshsInLevel",
                     SEARCH_MAP_H_FILE, "GetNumLinkedNavMeshs", 0x410);
        return m_numLinkedNavMeshs;
    }
    // search-map.h inlines appended by o55-gai-2 [N function names and lines in the assert texts].
    const Unk_SearchMapNavMeshInfo* GetNavMeshInfoByIndex(int32_t Index) const
    {
        RECON_ASSERT(Index >= 0 && Index < m_numLinkedNavMeshs,
                     "Index >= 0 && Index < m_numLinkedNavMeshs",
                     SEARCH_MAP_H_FILE, "GetNavMeshInfoByIndex", 0x411);
        return &m_entries[Index];
    }
    int32_t GetNavLinkPortalsNum() const
    {
        RECON_ASSERT(m_numNavLinkPortals >= 0 && m_numNavLinkPortals <= kMaxNumSearchMapNavLinkPortalsPerLevel,
                     "m_numNavLinkPortals >= 0 && m_numNavLinkPortals <= kMaxNumSearchMapNavLinkPortalsPerLevel",
                     SEARCH_MAP_H_FILE, "GetNavLinkPortalsNum", 0x418);
        return m_numNavLinkPortals;
    }
    int32_t GetTapPortalsNum() const
    {
        RECON_ASSERT(m_numTapPortals >= 0 && m_numTapPortals <= kMaxNumSearchMapTapPortalsPerLevel,
                     "m_numTapPortals >= 0 && m_numTapPortals <= kMaxNumSearchMapTapPortalsPerLevel",
                     SEARCH_MAP_H_FILE, "GetTapPortalsNum", 0x41a);
        return m_numTapPortals;
    }
    const Unk_SearchMapPortal* GetTapPortal(int32_t Index) const
    {
        RECON_ASSERT(Index >= 0 && Index < m_numTapPortals, "Index >= 0 && Index < m_numTapPortals",
                     SEARCH_MAP_H_FILE, "GetTapPortal", 0x41b);
        return &m_tapPortals[Index];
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
    // pad_4c[0x489c] split by o55-gai-2: levels inline at +0x50, stride 0x1830 (0x9717c3) [V].
    uint8_t        pad_4c[4];
    Unk_SearchMapLevel m_levels[kMaxNumSearchMapLevels];   // +0x50 [V]
    uint8_t        pad_48e0[8];
    Unk_JobHandle* field_48e8;    // +0x48e8 [V] job counters waited on and cleared [I]
    Unk_JobHandle* field_48f0;    // +0x48f0 [V]
    // Appended by o55-gai-2 (search-map-kick-job.cpp):
    Unk_JobHandle* field_48f8;    // +0x48f8 [V] counter of the exposure jobs (0x973a24)
    bool           field_4900[kMaxNumSearchMapLevels];   // +0x4900 [V] exposure job kicked for the level (0x973a02)
};
static_assert(sizeof(Unk_SearchMapLevel) == 0x1830, "Unk_SearchMapLevel size");
static_assert(offsetof(Unk_SearchMap, field_48e8) == 0x48e8, "Unk_SearchMap layout");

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
// Arguments [V]: grid -> sub_0852ee0/sub_0854d40 (0x863584), out-float cleared at 0x863651;
// float result in xmm0 used by 0x84e120 through sub_096ee50.
float   InternalSearchMapGridSumCullAndAccumulate(Unk_SearchMapGrid* pGrid, float* pOut);   // 0x863570 [N]

// search-map-portal.cpp (TU 996).
void AddTemporaryPortals(Unk_SearchMapLevel* pLevel, const Unk_SearchMapNavMeshInfo* const* ppInfos,
                         int32_t numInfos);                                    // 0x970e70 [N]

// search-map-post-process.cpp (TU 994).  0x96ee50 forwards to
// InternalSearchMapGridSumCullAndAccumulate; the float result and the float out-parameter
// are [V] from the caller 0x84e120.
float sub_096ee50(Unk_SearchMapGrid* pGrid, float* pOut);
void  sub_096ec80(Unk_SearchMap* pMap);                       // forwards to sub_0972e30 [V]
void  sub_096ec90(Unk_SearchMap* pMap, const float* pA, const float* pB,
                  const float* pNewSums);                     // NormalizeGrid on every level
void  NormalizeGrid(Unk_SearchMapLevel* pLevel, float a, float b, float fNewSum);   // 0x96ed30 [N]

// search-map-kick-job.cpp (TU 997).
void sub_0972e30(Unk_SearchMap* pMap);   // [V] arg: walks pMap->m_numLevels levels via sub_085c5b0
void KickAllLevelPropagateProbabilityJob(Unk_SearchMap* pMap, float a, float b);   // 0x972610 [N]

// Job inputs of search-map-kick-job.cpp (appended by o55-gai-2).  Field names [N] from the
// job assert texts ('pMetaData->m_numLevels', ...), others by offset.
struct Unk_SearchMapPropagationMetaData     // 0x10 bytes (0x972868: index << 4)
{
    Unk_SearchMapGrid* m_pSearchGrid;   // +0x00 [V] 'pSearchGrid != NULL' [N local name]
    float              field_08;        // +0x08 [V] PropagateProbability argument 1
    float              field_0c;        // +0x0c [V] PropagateProbability argument 2
};
struct Unk_SearchMapNormalizationMetaData   // 0x110 bytes (operator new 0x972efc)
{
    int32_t            m_numLevels;         // +0x00 [N]
    int32_t            m_numPortals;        // +0x04 [N]
    int32_t            m_numSearchGrids;    // +0x08 [N]
    uint8_t            pad_0c[4];
    Unk_SearchMapGrid* m_pSearchGrids[32];  // +0x10 [V] (0x972fb2) [I name]
};
struct Unk_SearchMapExposureMetaData        // 0x910 bytes (array of 3, 0x973800)
{
    int32_t            m_numSearchGrids;                 // +0x000 [V] [I name]
    uint8_t            pad_004[4];
    Unk_SearchMapGrid* m_pSearchGrids[32];               // +0x008 [V]
    Locator            m_locs[32];                       // +0x110 [V] mesh locators
    Unk_SearchMapAabb  m_boxesLs[32];                    // +0x510 [V] mesh boxes, constructed empty (0x973540)
};
// Exposure job parameters (0x1060 bytes, the job's second buffer); filled by search-map.cpp. [V]
struct Unk_SearchMapExposureParams
{
    int32_t m_iLevel;            // +0x00 [V] level index passed to sub_085c5b0 [I name]
    int32_t m_numSearchGrids;    // +0x04 [N] 'params.m_numSearchGrids'
    uint8_t pad_08[0x1058];
};
void sub_0973470(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                 void* const* ppOut);   // kicks the exposure job of each flagged level

// search-map-shared.cpp (TU 871), not reconstructed.  Arguments [V] from the jobs in TU 997.
void sub_0862490(int32_t numLevels, uint32_t numGrids, Unk_SearchMapGrid** ppGrids, int32_t numPortals,
                 Unk_SearchMapPortal* pPortals);           // normalization over all grids and portals
bool sub_0860d30(const Unk_SearchMapExposureParams* pParams);   // UNRESOLVED (exposure job enabled)
void sub_0864b80(Unk_SearchMapExposureParams* pParams, void* pOut, uint32_t numGrids,
                 Unk_SearchMapGrid** ppGrids, Locator* pLocs, Unk_SearchMapAabb* pBoxesLs);   // exposure
// search-map-grid.cpp (TU 867), not reconstructed.
void PropagateProbability(Unk_SearchMapGrid* pGrid, float a, float b);   // 0x858310 [N, DB]
void sub_0858a70(Unk_SearchMapGrid* pGrid);                 // forwards to ValidateProbabilityGrid
bool sub_0855d30(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs, int32_t* pX, int32_t* pZ);   // cell of a point [I]
// search-map-region.cpp (TU 864), not reconstructed.
void sub_084cf30(Unk_SearchMapGrid* pGrid, int32_t levelId);   // UNRESOLVED (regions of a grid)

// search-map-portal.cpp (TU 996).
bool HasSameOrReverseTap(const Unk_ActionPack* pAp0, const Unk_ActionPack* pAp1);   // 0x970ce0 [N]
void sub_0971790(Unk_SearchMap* pMap, const Unk_SearchMapMergeInfo& mergeInfo);    // tap portals of every level
void sub_0971840(Unk_SearchMap* pMap, const Unk_SearchMapMergeInfo::Level* pInfo,
                 Unk_SearchMapLevel* pLevel);              // tap portals of one level (not reconstructed)
bool sub_0972240(Unk_SearchMap* pMap, const Unk_ActionPack* pAp);   // a tap portal of the map uses pAp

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
