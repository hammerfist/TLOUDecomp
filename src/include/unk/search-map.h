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
    // pad_00/field_18/field_40/field_58 split by o55-gai-3 (search-map-shared.cpp TU 871).
    // pad_00/pad_20/pad_48 split by o55-glib-7 (search-map-grid.cpp TU 867): names [N] from the
    // RequestMemory asserts (0x853e90) and the SumGrid / ValidateProbabilityGrid assert texts.
    // INFERRED: +0x28..+0x58 belong to this block (kept here as o55-gai-3 placed +0x40 / +0x58).
    __m128*   m_probabilityGrid;       // +0x00 (grid +0xc8) [N]
    __m128*   m_spuPropagationGrid0;   // +0x08 (grid +0xd0) [N]
    __m128*   m_spuPropagationGrid1;   // +0x10 (grid +0xd8) [N]
    __m128*   field_18;   // +0x18 (grid +0xe0) [V] probability vectors normalised by 0x862050 and summed
                          //       by 0x860da0; filled by CopyPropagation1ToNormalization [I role]
                          //       o55-glib-7: 'm_spuNormalizeOutputGrid' [N] (assert 0x853e90)
    uint32_t  m_alignedCellCount;      // +0x20 [N] multiple of 4
    uint32_t  m_vectorCount;           // +0x24 [N] m_alignedCellCount / 4
    int8_t*   field_28;   // +0x28 (grid +0xf0) [V] cell heights (GetCellHeight 0x855950) [N function]
    uint8_t*  field_30;   // +0x30 (grid +0xf8) [V] cell nav poly ids (GetCell2NavPolyId 0x856040) [N function]
    int8_t*   field_38;   // +0x38 (grid +0x100) [V] visible timer (ClearVisibleTimerGrid 0x854260) [N function]
    int8_t*   field_40;   // +0x40 (grid +0x108) [V] 'cellLastVisibleTime' [N local name, 0x865e40]
    uint8_t*  field_48;   // +0x48 (grid +0x110) [V] cell adjacency masks (SetCellAdjacency 0x856100) [N function]
    uint64_t* field_50;   // +0x50 (grid +0x118) [V] source bit blocks: 6 blocks of grid->field_180 words;
                          //       blocks 0-5 back the grid's bit arrays (RequestMemory 0x852f50)
    uint64_t* field_58;   // +0x58 (grid +0x120) [V] 'dstBitBlock' [N local name]: bit blocks of
                          //       grid->field_180 words each (blocks 0-5 used by 0x864700)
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
    float     field_0c;           // +0x0c [V] compared with 3.0f by sub_0860d50 (o55-gai-3)
};

struct Unk_SearchMapRegionSpuInfo
{
    uint8_t   field_00;           // +0x00 [V] 0 when reset (0x854cd0) (o55-glib-7)
    uint8_t   pad_01;
    int16_t   m_probCenterCell;   // +0x02 [V] cell index or < 0 [I role]
    // pad_04 split by o55-glib-7: values stored by the reset loops 0x854cd0 / 0x8530d0. [V]
    float     field_04;           // +0x04 -1.0f when reset
    int16_t   field_08;           // +0x08 0 when reset
    uint8_t   pad_0a[2];
    float     field_0c;           // +0x0c -1.0f when reset
    int16_t   field_10;           // +0x10 0 when reset
    uint8_t   pad_12[2];
    uint32_t  field_14;           // +0x14 0 when reset
    uint32_t  field_18;           // +0x18 0 when reset
    uint8_t   pad_1c[4];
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
    uint32_t           field_28;         // +0x028 [V] word count of m_pBits20 (0x863570, o55-gai-3)
    uint8_t            pad_02c[0x94];
    uint32_t           m_checksum0;      // +0x0c0 [N] 0x12345678
    uint8_t            pad_0c4[4];
    Unk_SearchMapProbs m_probs;          // +0x0c8 [V]
    uint32_t           m_checksum1;      // +0x128 [N] 0x12345678
    // pad_12c split by o55-glib-7 (Init 0x852a50). [V]
    uint8_t            pad_12c[4];
    Unk_Vec4           field_130;        // +0x130 [V] mesh box minimum, local (Init)
    Unk_Vec4           field_140;        // +0x140 [V] mesh box maximum, grown to at least one cell (Init)
    uint8_t            field_150;        // +0x150 [V] 0 when constructed (o55-nav-5)
                                         //       o55-glib-7: bit 0 set by Init; bit 3 'm_bBuildDone' [N] (0x858c70)
    uint8_t            pad_151[0xf];
    Unk_Vec4           m_160;            // +0x160 [V] local point used when a region has no centre cell [I]
    // +0x170..+0x19f split by o55-nav-5 from the inlined constructor (nav-mesh-login.cpp 0x88fac3).
    // o55-glib-7: field_170 is the cell counts 'm_iDimX' / 'm_iDimZ' [N assert 'm_iDimX > 0 && m_iDimZ > 0'],
    // unsigned [V 'test; je' on the > 0 assert]; read together as one qword by every user.
    union {
        uint64_t       field_170;        // +0x170 [V] 0 when constructed
        struct {
            uint32_t   m_iDimX;          // +0x170 [N]
            uint32_t   m_iDimZ;          // +0x174 [N]
        };
    };
    float              field_178;        // +0x178 [V] -1.0f when constructed; 'm_fCellSize' [N] (o55-glib-7)
    uint32_t           field_17c;        // +0x17c [V] 0 when constructed; 'm_alignedCellCount' [N] (o55-glib-7)
    uint32_t           field_180;        // +0x180 [V] 0 when constructed; 'm_alignedBlockCount' [N] (o55-glib-7)
    uint8_t            pad_184[0xc];
    Unk_Vec4           field_190;        // +0x190 [V] (-1, -1, -1, -1) when constructed; 1 / cell size (Init, o55-glib-7)
    int32_t            m_levelId;        // +0x1a0 [V] [I name, from 'SetLevelId']
    uint8_t            pad_1a4[4];
    Unk_NavMeshHandle  m_hMesh;          // +0x1a8 [V] owning nav mesh
    Unk_SearchMapRegionResult m_regionResult;   // +0x1b0 [N]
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
// Declared by o55-nav-5 for nav-mesh-login.cpp.  sub_0852a50: 'Init' ('pNavMesh != NULL' [N]);
// sub_0853dd0: frees the grid buffers (the out-of-line destructor body; the caller then deletes).
void     sub_0852a50(Unk_SearchMapGrid* pGrid, Unk_NavMesh* pNavMesh, bool a, uint32_t b);   // Init; a, b UNRESOLVED (0, 0 at login)
                                                                    // o55-glib-7: a is a bool ('test r12b'), b the cell-count limit used when a is set (else 64)
void     sub_0853dd0(Unk_SearchMapGrid* pGrid);

// ---------------------------------------------------------------------------
// Search map portals (search-map-portal.cpp TU 996, search-map-kick-job.cpp TU 997).
// Appended by o55-gai-2.  Offsets [V]; names [N] where an assert text gives them.
// ---------------------------------------------------------------------------
static const int32_t kMaxNumPortalPolys = 4;                       // [N]; 'cmp 5; jge' (0x970496) [V]
static const int32_t kMaxNumSearchMapNavLinkPortalsPerLevel = 32;  // [N]; 'cmp 0x21; jb' (0x972a07) [V]
static const int32_t kMaxNumSearchMapTapPortalsPerLevel = 32;      // [N]; 'cmp 0x21; jb' (0x972b23) [V]
static const int32_t kMaxNumSearchMapAllPortals = 64;              // [N]; 'cmp 0x41; jb' (0x972c98) [V]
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

    // Constructor, inlined by the search map constructor (0x85ad90, o55-gai-3): the fields are
    // set, then set again after the handle is rebuilt from a NULL mesh. [V]
    Unk_SearchMapNavMeshInfo() : m_levelId(-1), m_20(_mm_setzero_ps()), m_30(_mm_setzero_ps())
    {
        m_hMesh.m_id.m_index = 0;
        m_hMesh.m_id.m_iPoly = 0;
        m_hMesh.m_id.m_unique = 0;
        Unk_NavMeshHandle hNull;
        sub_08990b0(&hNull, NULL);
        m_hMesh = hNull;
        m_levelId = -1;
        m_20 = _mm_setzero_ps();
        m_30 = _mm_setzero_ps();
    }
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

    // Constructor, inlined by the search map constructor (0x85ad20, o55-gai-3). [V]
    Unk_SearchMapLevel() : m_numLinkedNavMeshs(0), m_numNavLinkPortals(0), m_numTapPortals(0), m_levelId(-1) {}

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
    uint32_t       m_checkSumStart;   // +0x00 [N] 'm_checkSumStart == 0x12345678' (Valid, 0x85b410) (o55-gai-3)
    uint16_t       field_04;      // +0x04 [V] 1 after a point influence, 0 after a normalisation
                                  //       o55-gai-3: in fact two bools, +0x04 and +0x05 (byte stores in
                                  //       0x85ad20 / 0x85b62b; byte reads 0x85c610 / 0x85c640); kept as one
                                  //       uint16 because search-map-influence.cpp stores both at once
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
    float          field_48e0;    // +0x48e0 [V] read as a float by 0x85c1b0, zeroed by 0x85b2d0 (o55-gai-3)
    uint8_t        pad_48e4[4];
    Unk_JobHandle* field_48e8;    // +0x48e8 [V] job counters waited on and cleared [I]
    Unk_JobHandle* field_48f0;    // +0x48f0 [V]
    // Appended by o55-gai-2 (search-map-kick-job.cpp):
    Unk_JobHandle* field_48f8;    // +0x48f8 [V] counter of the exposure jobs (0x973a24)
    bool           field_4900[kMaxNumSearchMapLevels];   // +0x4900 [V] exposure job kicked for the level (0x973a02)
    // Appended by o55-gai-3 (search-map.cpp TU 868):
    uint8_t        pad_4903;
    uint32_t       m_checkSumEnd; // +0x4904 [N] 'm_checkSumEnd == 0x12345678'

    Unk_SearchMap();              // 0x85ad20
};
static_assert(offsetof(Unk_SearchMap, m_checkSumEnd) == 0x4904, "Unk_SearchMap layout");
static_assert(sizeof(Unk_SearchMapLevel) == 0x1830, "Unk_SearchMapLevel size");
static_assert(offsetof(Unk_SearchMap, field_48e8) == 0x48e8, "Unk_SearchMap layout");

extern uint8_t g_1520754[];   // search-map settings (debug flags); byte +0x38 [V] [I role]

Unk_SearchMapLevel* sub_085c550(Unk_SearchMap* pMap, int32_t i);   // level i (second accessor) [I]
Unk_SearchMapLevel* sub_085c5b0(Unk_SearchMap* pMap, int32_t i);   // level i
int32_t             sub_085c7d0(Unk_SearchMap* pMap, const Unk_Vec4& posWs);   // level index of a point, < 0 if none
void                sub_085bf10(Unk_SearchMap* pMap);              // UNRESOLVED (debug / validation)

// search-map-shared.cpp (TU 871).
int32_t InternalLevelFindBestSearchGridWs(const Unk_Vec4& posWs, uint32_t numGrids,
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
    // pad_08[0x1058] split by o55-gai-3 from the constructor 0x860cd0 (TU 871). [V]
    bool    field_08;            // +0x08 [V] false when constructed
    uint8_t pad_09[3];
    float   field_0c;            // +0x0c [V] -1.0f when constructed
    bool    field_10;            // +0x10 [V] false when constructed
    uint8_t pad_11[0x100f];
    bool    field_1020;          // +0x1020 [V] false when constructed
    uint8_t pad_1021[3];
    uint32_t m_checkSum;         // +0x1024 [N] 'params->m_checkSum == 0x12345678' (0x85cd58); set by the constructor
    bool    field_1028;          // +0x1028 [V] false when constructed
    uint8_t pad_1029[7];
    Unk_Vec4 field_1030;         // +0x1030 [V] zero when constructed
    Unk_Vec4 field_1040;         // +0x1040 [V] (0, 0, 0, 1) when constructed
    Unk_NavMeshHandle field_1050;   // +0x1050 [V] from a NULL mesh when constructed
    uint8_t pad_1058[8];

    Unk_SearchMapExposureParams();   // 0x860cd0 (TU 871)
};
static_assert(sizeof(Unk_SearchMapExposureParams) == 0x1060, "Unk_SearchMapExposureParams size");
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

// ---------------------------------------------------------------------------
// search-map-shared.cpp (TU 871), appended by o55-gai-3.  Names [N]: each function's own
// assert function name.  Cell arrays are __m128 vectors of four cell probabilities.
// ---------------------------------------------------------------------------
static const uint32_t kAlign4 = 4;     // [N] assert text; mask 0x1fffffffc [V]
static const uint32_t kAlign16 = 16;   // [N] assert text; mask 0x1fffffff0 [V]
static const int32_t  kMaxNumCellsEachDimension = 64;   // [N]; 'cmp 0x1000' on cellCount - 1 [V]

// search-map.h inlines [N function names and lines in the assert texts].
static inline size_t SearchMapAlignSize(size_t size, size_t align)   // 'AlignSize' [N]; INFERRED body
{
    return (size + align - 1) & ~(align - 1);
}
static inline uint32_t CellCountToVectorCount(uint32_t cellCount)
{
    RECON_ASSERT(cellCount > 0, "cellCount > 0", SEARCH_MAP_H_FILE, "CellCountToVectorCount", 0x250);
    RECON_ASSERT(SearchMapAlignSize(cellCount, kAlign4) == cellCount,
                 "AlignSize(cellCount, kAlign4) == cellCount", SEARCH_MAP_H_FILE,
                 "CellCountToVectorCount", 0x251);
    return cellCount / 4;
}
static inline float InternalGetProbability(const __m128* grid, uint32_t cellIndex, uint32_t cellCount)
{
    RECON_ASSERT(cellIndex < cellCount, "cellIndex < cellCount", SEARCH_MAP_H_FILE,
                 "InternalGetProbability", 0x27d);
    float v[4];
    _mm_storeu_ps(v, grid[cellIndex >> 2]);
    return v[cellIndex & 3];
}
static inline void InternalSetProbability(__m128* grid, uint32_t cellIndex, uint32_t cellCount, float prob)
{
    RECON_ASSERT(cellIndex < cellCount, "cellIndex < cellCount", SEARCH_MAP_H_FILE,
                 "InternalSetProbability", 0x285);
    __m128* pVec = &grid[cellIndex >> 2];
    static const __m128i s_lanes = _mm_setr_epi32(0, 1, 2, 3);   // guarded static [V] (0x863949)
    __m128 mask = _mm_castsi128_ps(_mm_cmpeq_epi32(_mm_set1_epi32((int)(cellIndex & 3)), s_lanes));
    *pVec = _mm_or_ps(_mm_and_ps(mask, _mm_set1_ps(prob)), _mm_andnot_ps(mask, *pVec));
}

// Bit array as built on the stack by ManageVisible (0x864700); 0x20 bytes.  The grid's +0x00
// and +0x20 members have the same shape [I].
struct Unk_SearchMapBitArray
{
    uint64_t* m_pWords;      // +0x00 [V]
    uint32_t  m_numWords;    // +0x08 [V] read by sub_085aba0
    uint8_t   pad_0c[4];
    uint64_t  m_numBits;     // +0x10 [V]
    uint64_t  m_numBitsAligned;   // +0x18 [V] m_numWords * 64

    Unk_SearchMapBitArray() : m_pWords(NULL), m_numWords(0), m_numBits(0) {}
};

int32_t sub_0860c80();                                       // returns 4 (UNRESOLVED role)
int32_t sub_0860c90(int32_t iDir, int32_t iAxis);            // neighbour offset table lookup
bool    sub_0860cb0(float f);                                // f > 0.05
bool    sub_0860cc0(uint32_t i);                             // i > 10 (unsigned compare)
bool    sub_0860d50(const Unk_SearchMapRegionBasicInfo* pBasic, bool bCheckSpu,
                    const Unk_SearchMapRegionSpuInfo* pSpu);
float   InternalSumProbabilityGrid(const __m128* grid, uint32_t cellCount);           // 0x860da0
int32_t GetCellCountShared(int32_t dimX, int32_t dimZ);                               // 0x860f50
void    XzFromCellIndexShared(int32_t* pX, int32_t* pZ, uint32_t cellIndex, int32_t dimX,
                              int32_t dimZ);                                          // 0x861020
int32_t CellIndexFromXzShared(int32_t iX, int32_t iZ, int32_t dimX, int32_t dimZ);    // 0x861150
void    InternalNormalizeGrid(__m128* grid, uint32_t cellCount, float fNormFactor);   // 0x862050
int32_t FindSearchGridInfoFromNavMeshHandle(Unk_NavMeshHandle hMesh, Unk_SearchMapGrid* const* arrSearchGrids,
                                            uint32_t numSearchGrids);                 // 0x8621f0
void    InternalLevelNormalizeGrid(uint32_t levelIndex, uint32_t numSearchGrids,
                                   Unk_SearchMapGrid* const* ppGrids, float a, float b,
                                   float fNewSum);                                    // 0x862280
void    InternalClearSingleCellAndAccumulate(float* pAccum, int32_t cellIndex, uint32_t cellCount,
                                             __m128* grid);                           // 0x863810
void    ClearCurrentFrameVisible(Unk_SearchMapGrid* pGrid);                           // 0x8639c0
void    InternalSetCellLastVisibleTime(int8_t* cellLastVisibleTime, uint32_t cellIndex, int8_t time,
                                       int32_t dimX, int32_t dimZ);                   // 0x8645e0
void    ManageVisible(Unk_SearchMapGrid* pGrid);                                      // 0x864700
bool    InternalIsInLevelBoundingBoxWs(const Unk_Vec4& posWs, uint32_t numNavMeshs,
                                       const Locator* arrNavmeshsParentSpace,
                                       const Unk_SearchMapAabb* arrNavmeshBoundingBoxPs);   // 0x865a20
void    IncreaseVisibleCellTime(Unk_SearchMapGrid* pGrid);                            // 0x865e40

// search-map-grid.cpp (TU 867), not reconstructed; arguments [V] from the TU 871 callers.
void CopyPropagation1ToNormalization(Unk_SearchMapProbs* pProbs);   // 0x8549f0 [N, DB]
void sub_0854ba0(__m128* grid, uint32_t cellCount);                 // 'InternalClearProbabilityGrid' inline copy [N]
bool sub_0858030(Unk_SearchMapGrid* pGrid, const Unk_Vec4& posLs);  // UNRESOLVED (point on the grid)
void sub_0858f60(Unk_SearchMapGrid* pGrid, int32_t iCell, int32_t* pAdjCells, int32_t* pNumAdjCells,
                 int32_t maxAdjCells, int32_t flag);                // adjacent cells; return UNRESOLVED
void sub_085aba0(Unk_SearchMapBitArray* pDst, const Unk_SearchMapBitArray* pA,
                 const Unk_SearchMapBitArray* pB);                  // dst = a | b over the shorter length

// ---------------------------------------------------------------------------
// search-map.cpp (TU 868), appended by o55-gai-3.  Free functions taking the map first, as the
// earlier declarations of this TU (sub_085c550 / sub_085c5b0 'GetLevelInfo' [N], sub_085c7d0,
// sub_085bf10 'ValidateSum' [N]).
// ---------------------------------------------------------------------------
bool     sub_085b2d0(Unk_SearchMap* pMap);                        // reset the influence state; returns true
void     sub_085b300(Unk_SearchMap* pMap);                        // empty; arguments UNRESOLVED
void     sub_085b310(Unk_SearchMap* pMap);                        // wait for and clear the three job counters
void     sub_085b380(const Unk_SearchMap* pMap);                  // 'Valid' [N] (second copy, no callers)
void     sub_085b410(const Unk_SearchMap* pMap);                  // 'Valid' [N]
bool     IsNavMeshInList(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh);   // 0x85b4a0 [N]
void     sub_085b500(Unk_SearchMap* pMap);                        // per-frame update
void     sub_085bcc0(Unk_SearchMap* pMap);                        // sub_084dac0 on every level
bool     sub_085bd60(Unk_SearchMap* pMap);                        // collect the field_48f0 jobs
bool     sub_085c000(Unk_SearchMap* pMap);                        // collect the field_48e8 jobs
void     sub_085c1b0(Unk_SearchMap* pMap);                        // kick the propagation jobs
void     sub_085c3f0(Unk_SearchMap* pMap);                        // sub_0854cd0(grid, level index) on every grid
int32_t  sub_085c4f0(Unk_SearchMap* pMap);                        // sum of sub_084d730 over the levels
bool     sub_085c610(const Unk_SearchMap* pMap);                  // byte +0x04
bool     sub_085c620(const Unk_SearchMap* pMap);                  // !byte +0x04 && byte +0x05
bool     sub_085c640(const Unk_SearchMap* pMap);                  // byte +0x05
float    sub_085c650(Unk_SearchMap* pMap, const Unk_Vec4& posWs, int32_t a, int32_t b);   // 'GetAreaEnergySum' [N]
void     sub_085c880(Unk_SearchMap* pMap);                        // collect the exposure jobs
void     sub_085ca40(Unk_SearchMap* pMap, int32_t iLevelIndex);   // 'ClearLevelEnergy' [N]
Unk_Vec4 sub_085caf0(const Unk_SearchMap* pMap, const Unk_SearchMapRegionBasicInfo& regionInfo);
Unk_Vec4 sub_085cb40(const Unk_SearchMap* pMap, const Unk_SearchMapRegionBasicInfo& regionInfo,
                     const Unk_SearchMapRegionSpuInfo& spuInfo);
int32_t  FindNavMeshLevelId(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh);   // 0x85cb90 [N]
float    sub_085cc40(Unk_SearchMap* pMap);                        // sum of sub_084e290 over the levels
void     sub_085ccb0(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                     void* const* ppOut);                         // 'ProcessExposureMapPpu' [N]
void     sub_085d110(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                     void* const* ppOut);                         // forwards to sub_0973470

// search-map-region.cpp (TU 864): definitions there; declared here by o55-gai-3.
Unk_Vec4 GetRegionCenterWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh,
                           const Unk_SearchMapRegionBasicInfo& regionInfo);           // 0x84c9b0 [N]
Unk_Vec4 GetRegionProbabilityCenterWs(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh,
                                      const Unk_SearchMapRegionBasicInfo& regionInfo,
                                      const Unk_SearchMapRegionSpuInfo& spuInfo);     // 0x84cb10 [N]

// search-map-grid.cpp (TU 867), not reconstructed.  The callers pass the level id; the callees
// do not read it ([V] abi: only rdi).  Names in their own asserts: CopyPropagation0ToPropagation1
// (0x858a80), CopyNormalizationToOriginal (0x858b40).
void sub_0858a80(Unk_SearchMapGrid* pGrid, int32_t levelId);
void sub_0858b40(Unk_SearchMapGrid* pGrid, int32_t levelId);

// search-map-build.cpp (TU 869), not reconstructed.  'FindLinkedNavMesh' [N] in both.
bool sub_085db70(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh);
bool sub_085e510(const Unk_SearchMapLevel* pLevel, const Unk_NavMesh* pNavMesh);

// ---------------------------------------------------------------------------
// exposure-map.cpp (TU 866), appended by o55-gai-3.  The exposure map manager: the global
// g_1678cb0 (.bss, constructed by the TU's static initialiser 0x852a20) holds 16 request
// entries keyed by a non-zero id (counter +0x2038); player-base.cpp (TU 465) takes ids with
// sub_0851f80 and gives them back with sub_0852540.  Layout only at the offsets the TU's small
// functions touch; the large functions (job kick, observers, height maps) are not reconstructed.
// ---------------------------------------------------------------------------
class Process;
struct Unk_ProcessHandleRec;

// 8-byte id cleared by every constructor of the manager as word +0, dword +4, word +2.
// INFERRED: a nav id (same shape as Unk_NavId).
struct Unk_ExposureMapId8 {
    uint16_t field_0;
    uint16_t field_2;
    uint32_t field_4;

    Unk_ExposureMapId8() { field_0 = 0; field_4 = 0; field_2 = 0; }
};

// 0x30-byte element whose constructor only clears its leading id. [V stride]
struct Unk_ExposureMapSlot {
    Unk_ExposureMapId8 m_id;      // +0x00
    uint8_t            pad_08[0x28];
};

// Request entry, 0x1e0 bytes (stride of every unrolled loop of the TU). [V]
struct Unk_ExposureMapEntry {
    uint8_t               pad_000[0x20];
    Unk_ExposureMapSlot   m_slots[8];    // +0x020
    uint32_t              field_1a0;     // +0x1a0
    uint8_t               pad_1a4[4];
    Unk_ExposureMapId8    field_1a8;     // +0x1a8
    uint8_t               pad_1b0[0x10];
    uint32_t              m_id;          // +0x1c0 request id, 0 = free [V]
    uint8_t               pad_1c4[4];
    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x1c8 requesting process's handle record [V]
    uint32_t              m_ownerId;     // +0x1d0 its unique id (+0x8c) [V]
    uint8_t               pad_1d4[4];
    bool                  field_1d8;     // +0x1d8
    uint8_t               pad_1d9[7];

    Unk_ExposureMapEntry()
        : field_1a0(0), m_id(0), m_pOwnerRec(NULL), m_ownerId(0), field_1d8(false) {}
};

enum { kMaxExposureMapEntries = 16 };   // [V] 16-step unrolled loops

// INFERRED overlay; the size is not known (last offset touched +0x2084).
struct Unk_ExposureMapMgr {
    uint8_t              pad_0000[0x20];
    Unk_ExposureMapEntry m_entries[kMaxExposureMapEntries];   // +0x0020
    Unk_ExposureMapId8   field_1e20[8];                       // +0x1e20
    uint8_t              pad_1e60[0x20];
    Unk_ExposureMapSlot  field_1e80[8];                       // +0x1e80
    uint32_t             field_2000;                          // +0x2000
    uint8_t              pad_2004[4];
    Unk_ExposureMapId8   field_2008;                          // +0x2008
    uint8_t              pad_2010[0x10];
    uint32_t             field_2020;                          // +0x2020
    uint32_t             field_2024;                          // +0x2024
    uint8_t              pad_2028[0x10];
    uint32_t             m_lastId;                            // +0x2038 request id counter [V]
    uint32_t             field_203c;                          // +0x203c
    uint32_t             field_2040;                          // +0x2040
    uint8_t              pad_2044[4];
    void*                field_2048;                          // +0x2048 0x800 bytes, align 0x80, context 0x39
    void*                field_2050;                          // +0x2050 0x2000 bytes, align 0x80, context 0x39
    uint8_t              pad_2058[0x2c];
    int32_t              field_2084;                          // +0x2084 -1 after init

    Unk_ExposureMapMgr();                                     // 0x8526e0
};

extern Unk_ExposureMapMgr g_1678cb0;   // the manager (.bss)

int32_t               sub_084e320(const void* a, const void* b);   // qsort comparator of the argument addresses
void                  ExposureMapJob(uint64_t arg);                // 0x84e340 [N DB], not reconstructed
void                  sub_084f190(Unk_ExposureMapMgr* pMgr);       // init (GameInitInternal)
Unk_ExposureMapEntry* sub_084f6d0(Unk_ExposureMapMgr* pMgr, uint32_t id);
Unk_Vec4              sub_0851b50(const Unk_Vec4& v);              // v + (-32, -0, -32, -0)
int32_t               sub_0851f50(const void* a, const void* b);   // qsort comparator of float +8
uint32_t              sub_0851f80(Unk_ExposureMapMgr* pMgr, const Process* pOwner);   // take an entry; 0 if full
bool                  sub_0852540(Unk_ExposureMapMgr* pMgr, uint32_t id);             // free an entry
void                  sub_0852a20(void);                           // static initialiser

// ---------------------------------------------------------------------------
// search-map-build.cpp (TU 869), appended by o55-gmix-1.  Names [N] from the assert texts.
// ---------------------------------------------------------------------------
static const int32_t kMaxNumTaps = 16;      // [N] 'm_numActionPackLinks <= kMaxNumTaps'; 'cmp 0x11' [V 0x85d1e2]
static const int32_t kMaxNumNavLink = 8;    // [N] 'm_numNavLinks <= kMaxNumNavLink'; 'cmp 9' [V 0x85d2f6]

// Links of one nav mesh to other meshes (0x120 bytes, at +0x40 of the build info). [V]
struct Unk_SearchMapLinkInfo
{
    int32_t           m_numActionPackLinks;               // +0x000 [N]
    uint32_t          m_hAps[kMaxNumTaps];                // +0x004 action pack handles (sub_0898520), -1 constructed
    uint32_t          pad_44;
    Unk_NavMeshHandle m_apDestMeshes[kMaxNumTaps];        // +0x048 mesh on the other side of each pack
    int32_t           m_numNavLinks;                      // +0x0c8 [N]
    int16_t           m_navLinkIndices[kMaxNumNavLink];   // +0x0cc link index in the own mesh
    uint8_t           pad_dc[4];
    Unk_NavMeshHandle m_navLinkDestMeshes[kMaxNumNavLink];   // +0x0e0

    // Constructor (inlined by BuildSearchMap 0x85d658..0x85d940). [V]
    Unk_SearchMapLinkInfo() : m_numActionPackLinks(0), m_numNavLinks(0)
    {
        for (int32_t i = 0; i < kMaxNumTaps; ++i)
            m_hAps[i] = 0xffffffff;
        for (int32_t i = 0; i < kMaxNumTaps; ++i) {
            m_apDestMeshes[i].m_id.m_index = 0;
            m_apDestMeshes[i].m_id.m_iPoly = 0;
            m_apDestMeshes[i].m_id.m_unique = 0;
        }
        for (int32_t i = 0; i < kMaxNumNavLink; ++i) {
            m_navLinkDestMeshes[i].m_id.m_index = 0;
            m_navLinkDestMeshes[i].m_id.m_iPoly = 0;
            m_navLinkDestMeshes[i].m_id.m_unique = 0;
        }
    }

    // search-map.h inlines [N function names and lines in the assert texts].
    Unk_NavMesh* GetActionPackDestMesh(int32_t index) const
    {
        RECON_ASSERT(index >= 0 && index < m_numActionPackLinks, "index >= 0 && index < m_numActionPackLinks",
                     SEARCH_MAP_H_FILE, "GetActionPackDestMesh", 0xc5);
        return sub_08990d0(&m_apDestMeshes[index]);
    }
    const Unk_ActionPack* GetActionPackLink(int32_t index) const;   // defined in search-map-build.cpp (TU 869)
    Unk_NavMesh* GetNavLinkDestMesh(int32_t index) const
    {
        RECON_ASSERT(index >= 0 && index < m_numNavLinks, "index >= 0 && index < m_numNavLinks",
                     SEARCH_MAP_H_FILE, "GetNavLinkDestMesh", 0xd3);
        return sub_08990d0(&m_navLinkDestMeshes[index]);
    }

    void AddActionPackLinkInfo(const Unk_NavMesh* pMesh, const Unk_ActionPack* pAp);   // 0x85d130 [N]
    void AddNavLinkInfo(const Unk_NavMesh* pMesh, int32_t iLink);                       // 0x85d230 [N]
};

// One nav mesh while the search map is built (0x160 bytes: stride of 'arrNavMeshInfos' [N]).
// m_basicInfo [N 'arrNavMeshInfos[0].m_basicInfo.m_hNavMesh.ToNavMesh() == pNavMesh'].
struct Unk_SearchMapBuildInfo
{
    Unk_SearchMapNavMeshInfo m_basicInfo;   // +0x000 [N] mesh handle, level id, world box (m_20 min, m_30 max)
    Unk_SearchMapLinkInfo    m_linkInfo;    // +0x040 [I name]

    // Constructor body (BuildSearchMap 0x85d949..0x85d96c): the fields are set again. [V]
    Unk_SearchMapBuildInfo()
    {
        Unk_NavMeshHandle hNull;
        sub_08990b0(&hNull, NULL);
        m_basicInfo.m_hMesh = hNull;
        m_basicInfo.m_levelId = -1;
        m_basicInfo.m_20 = _mm_setzero_ps();
        m_basicInfo.m_30 = _mm_setzero_ps();
        m_linkInfo.m_numActionPackLinks = 0;
        m_linkInfo.m_numNavLinks = 0;
    }
};
static_assert(sizeof(Unk_SearchMapBuildInfo) == 0x160, "Unk_SearchMapBuildInfo size");
static_assert(sizeof(Unk_SearchMapLinkInfo) == 0x120, "Unk_SearchMapLinkInfo size");
static_assert(offsetof(Unk_SearchMapLinkInfo, m_apDestMeshes) == 0x48, "Unk_SearchMapLinkInfo layout");
static_assert(offsetof(Unk_SearchMapLinkInfo, m_numNavLinks) == 0xc8, "Unk_SearchMapLinkInfo layout");
static_assert(offsetof(Unk_SearchMapLinkInfo, m_navLinkDestMeshes) == 0xe0, "Unk_SearchMapLinkInfo layout");

bool    BuildSearchMap(Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh, bool bForce);   // 0x85d560 [N]
void    CalculateNavMeshsLevelInfo2(Unk_SearchMap* pMap, Unk_SearchMapBuildInfo* arrNavMeshInfos,
                                    int32_t iNumNavMeshs);                                  // 0x85dd40 [N]
void    TryMergeNavMeshToLevels(Unk_SearchMap* pMap, Unk_SearchMapMergeInfo* pMergeInfo,
                                Unk_SearchMapBuildInfo* const* arrInfos, int32_t numInfos,
                                int32_t* pUsedInfoIndex);                                   // 0x85f1f0 [N]
bool    NavMeshInfoGoodMergedInSameLevel(Unk_SearchMap* pMap, const Unk_SearchMapBuildInfo* pInfo0,
                                         const Unk_SearchMapBuildInfo* pInfo1);             // 0x85f670 [N]
bool    NavMeshInfoNoMergedInSameLevel(Unk_SearchMap* pMap, const Unk_SearchMapBuildInfo* pInfo0,
                                       const Unk_SearchMapBuildInfo* pInfo1);               // 0x85f900 [N]

// ---------------------------------------------------------------------------
// search-map-grid.cpp (TU 867), appended by o55-glib-7.  The functions of the TU that are not
// reconstructed, declared for the reconstructed ones.  Arguments [V] from abi and the call sites.
// ---------------------------------------------------------------------------
void  sub_0853710(Unk_SearchMapGrid* pGrid, Unk_NavMesh* pNavMesh, const Unk_Vec4& center,
                  const Unk_Vec4& minCorner, const Unk_Vec4& cellSize);   // builds the cells (Init); return UNRESOLVED
float sub_0856ce0(Unk_SearchMapGrid* pGrid, const __m128* grid, int32_t iMinX, int32_t iMaxX,
                  int32_t iMinZ, int32_t iMaxZ, void* p7);                // sum over a cell rectangle [I]; p7 UNRESOLVED (NULL)
int32_t sub_0857a60(Unk_SearchMapGrid* pGrid, const Unk_NavMesh* pMesh, int32_t iCell);   // pMesh not read [V abi]
void  sub_085a520(Unk_SearchMapGrid* pGrid, Unk_SearchMapBitArray* pOut);  // fills a cell bit array; return UNRESOLVED
// search-map-shared.cpp (TU 871), not reconstructed: one propagation pass of pSrc into pDst over
// the masked cells [I].  Return value UNRESOLVED (not read by 0x858460).
void  sub_08612e0(Unk_SearchMapGrid* pGrid, const Unk_SearchMapBitArray* pMask, const __m128* pSrc,
                  __m128* pDst, float lambdaFactor);

// ---- play-7: exposure-map.cpp (TU 866) 0x852190, called by player-base.cpp 0x469eb0 ----
// One request, copied member by member into the entry (entry +0x20..+0x1b0 above) [V 0x852330..0x85250a].
struct Unk_ExposureMapObserver   // 0x30 bytes
{
    Unk_Vec4          m_pos;     // +0x00 [V]
    Unk_Vec4          m_rot;     // +0x10 [V 0x46a640] only set by the player's slot +0x980
    Unk_NavMeshHandle m_hMesh;   // +0x20 [V]
    float             field_28;  // +0x28 [V] 0
    float             field_2c;  // +0x2c [V] 40 / 50 / 20

    Unk_ExposureMapObserver() { m_hMesh.m_id.m_index = 0; m_hMesh.m_id.m_iPoly = 0; m_hMesh.m_id.m_unique = 0; }
};
struct Unk_ExposureMapRequest    // 0x1c0 bytes
{
    Unk_ExposureMapObserver m_observers[8];   // +0x000 [V]
    uint32_t                m_numObservers;   // +0x180 [V]
    float                   field_184;        // +0x184 [V]
    uint8_t                 pad_188[8];
    Unk_Vec4                m_center;         // +0x190 [V]
    int32_t                 m_frame;          // +0x1a0 [V] frame stamp of the last result
    uint32_t                pad_1a4;
    Unk_NavMeshHandle       m_hMesh;          // +0x1a8 [V]
    uint8_t                 field_1b0;        // +0x1b0 [V]
    uint8_t                 pad_1b1[3];
    int32_t                 field_1b4;        // +0x1b4 [V] 0x20
    uint8_t                 pad_1b8[8];

    Unk_ExposureMapRequest() : m_frame(0) { m_hMesh.m_id.m_index = 0; m_hMesh.m_id.m_iPoly = 0; m_hMesh.m_id.m_unique = 0; }
};
static_assert(sizeof(Unk_ExposureMapRequest) == 0x1c0, "Unk_ExposureMapRequest size");
bool sub_0852190(Unk_ExposureMapMgr* pMgr, uint32_t id, const Unk_ExposureMapRequest* pRequest);   // 0x852190 store a request; false without the id
// ---- end play-7 ----

#endif // UNK_SEARCH_MAP_H
