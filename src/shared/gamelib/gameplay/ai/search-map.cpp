// shared/src/gamelib/gameplay/ai/search-map.cpp (TU 868, 0x85ad20..0x85d114, 30 functions).
// Reconstruction by o55-gai-3.  Path from the assert strings (unique-cpp-path-string).
//
// The search map: up to kMaxNumSearchMapLevels levels of linked nav meshes (each with a
// search grid), the per-frame update that collects and kicks the propagation, normalisation
// and exposure jobs, and level lookups.  Types and declarations: unk/search-map.h.
//
// Names with image evidence (string-evidence): IsNavMeshInList, FindNavMeshLevelId (DB), and
// the assert function names Valid (0x85b380 / 0x85b410), GetLevelInfo (0x85c550 const copy,
// line 0x1aa; 0x85c5b0, line 0x1b3), ValidateSum (0x85bf10), GetAreaEnergySum (0x85c650),
// ClearLevelEnergy (0x85ca40), ProcessExposureMapPpu (0x85ccb0).  They stay as placeholders
// where the database already has another function of the same name or where they would need
// a class (the header declares this TU's functions as free functions taking the map).
// 'm_iNumNavMeshsLevels' [N] is Unk_SearchMap::m_numLevels.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/nav.h"
#include "unk/process.h"   // GetProcessDeltaTime
#include "unk/search-map.h"
#include "unk/startup.h"   // Unk_JobHandle, sub_0c6b090 (wait for a job counter)

#define SEARCH_MAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map.cpp"

// 'IsFinite(single)' [N]: exponent not all ones.
static inline bool IsFinite(float f)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &f, sizeof(bits));
    return (bits & 0x7f800000) != 0x7f800000;
}

// Float settings of g_1520754 read by the propagation kick (0x85c2bd..0x85c2fd). [V]
static inline float SearchMapSetting(uint32_t offset)
{
    float f;
    __builtin_memcpy(&f, &g_1520754[offset], sizeof(f));
    return f;
}

// @func 0x0085ad20
// Constructor: checksums, flags and counters; the levels construct their linked mesh infos and
// portals (header constructors).  The bools at +0x04 / +0x05 are one uint16 in the header (see
// there): the original stores them as two bytes.
Unk_SearchMap::Unk_SearchMap()
    : m_checkSumStart(0x12345678), field_04(0), field_08(0), field_20(0), field_40(0), field_44(0),
      field_45(0), m_numLevels(0), field_48e8(NULL), field_48f0(NULL), field_48f8(NULL)
{
    m_checkSumEnd = 0x12345678;
    field_4900[2] = false;
    field_4900[0] = false;
    field_4900[1] = false;
}

// @func 0x0085b2d0
// Forget the last point and area influences (frames set to -0x40000000) and field_48e0.
bool sub_085b2d0(Unk_SearchMap* pMap)
{
    pMap->field_10 = _mm_setzero_ps();
    pMap->field_20 = -0x40000000;
    pMap->field_30 = _mm_setzero_ps();
    pMap->field_40 = -0x40000000;
    pMap->field_48e0 = 0.0f;
    return true;
}

// @func 0x0085b300
// Empty.  UNRESOLVED: arguments (no callers).
void sub_085b300(Unk_SearchMap* pMap)
{
}

// @func 0x0085b310
// Wait for the three job counters, then clear them.
void sub_085b310(Unk_SearchMap* pMap)
{
    if (pMap->field_48f8)
        sub_0c6b090(pMap->field_48f8, 0, 0);
    if (pMap->field_48e8)
        sub_0c6b090(pMap->field_48e8, 0, 0);
    if (pMap->field_48f0)
        sub_0c6b090(pMap->field_48f0, 0, 0);
    pMap->field_48e8 = NULL;
    pMap->field_48f0 = NULL;
    pMap->field_48f8 = NULL;
}

// @func 0x0085b380
// 'Valid' [N]: a second, identical copy (no callers).
void sub_085b380(const Unk_SearchMap* pMap)
{
    RECON_ASSERT(pMap->m_checkSumStart == 0x12345678, "m_checkSumStart == 0x12345678", SEARCH_MAP_FILE,
                 "Valid", 0x1a1);
    RECON_ASSERT(pMap->m_checkSumEnd == 0x12345678, "m_checkSumEnd == 0x12345678", SEARCH_MAP_FILE,
                 "Valid", 0x1a2);
}

// @func 0x0085b410
// 'Valid' [N].
void sub_085b410(const Unk_SearchMap* pMap)
{
    RECON_ASSERT(pMap->m_checkSumStart == 0x12345678, "m_checkSumStart == 0x12345678", SEARCH_MAP_FILE,
                 "Valid", 0x1a1);
    RECON_ASSERT(pMap->m_checkSumEnd == 0x12345678, "m_checkSumEnd == 0x12345678", SEARCH_MAP_FILE,
                 "Valid", 0x1a2);
}

// @func 0x0085b4a0
bool IsNavMeshInList(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh)
{
    RECON_ASSERT(pNavMesh != NULL, "pNavMesh != NULL", SEARCH_MAP_FILE, "IsNavMeshInList", 0x6c);
    return sub_085db70(pMap, pNavMesh);
}

// @func 0x0085b500
// Per-frame update.  A debug request (g_1520754[1]) or a map that cannot run (byte +0x04 or
// +0x05 set, no level, or no influence since the last reset) resets the levels' grids;
// otherwise the finished propagation / normalisation jobs are collected and new ones kicked.
void sub_085b500(Unk_SearchMap* pMap)
{
    sub_085b410(pMap);
    if (g_1520754[1]) {
        sub_085bcc0(pMap);
        g_1520754[1] = 0;
    } else if (pMap->field_04 == 0 && pMap->m_numLevels > 0 && (pMap->field_44 || pMap->field_45)) {
        pMap->field_08++;
        sub_085b410(pMap);
        const bool bPropagated = sub_085bd60(pMap);
        if (g_1520754[0x38])
            sub_085bf10(pMap);
        sub_085b410(pMap);
        const bool bNormalized = sub_085c000(pMap);
        sub_085b410(pMap);
        if (bNormalized) {
            sub_085b410(pMap);
            sub_096ec80(pMap);
            sub_085b410(pMap);
        }
        if (bPropagated || pMap->field_08 == 1) {
            sub_085b410(pMap);
            sub_085c1b0(pMap);
            sub_085b410(pMap);
        }
        pMap->field_04 &= 0xff00;   // byte +0x04 = false
        sub_085b410(pMap);
        return;
    }

    if (pMap->field_48e8)
        sub_0c6b090(pMap->field_48e8, 0, 0);
    if (pMap->field_48f0)
        sub_0c6b090(pMap->field_48f0, 0, 0);
    pMap->field_48e8 = NULL;
    pMap->field_48f0 = NULL;
    sub_085c3f0(pMap);
    pMap->field_08 = 0;
    pMap->field_04 &= 0xff00;   // byte +0x04 = false
    sub_085b410(pMap);
}

// @func 0x0085bcc0
// sub_084dac0 on every level; then byte +0x04 = false, byte +0x05 = true.
void sub_085bcc0(Unk_SearchMap* pMap)
{
    // Q14: Guard the first level, then reload the level count after each update.
    int32_t i = 0;
    if (i < pMap->m_numLevels) {
        do {
            sub_085c5b0(pMap, i)->sub_084dac0();
            ++i;
        } while (i < pMap->m_numLevels);
    }
    pMap->field_04 = 0x100;
}

// @func 0x0085bd60
// Collect the jobs of field_48f0: wait, clear, and run sub_0858b40 ('CopyNormalizationToOriginal'
// [N in the callee]) on every grid.  False when no job was pending.
bool sub_085bd60(Unk_SearchMap* pMap)
{
    if (!pMap->field_48f0)
        return false;
    sub_0c6b090(pMap->field_48f0, 0, 0);
    pMap->field_48f0 = NULL;
    for (int32_t i = 0; i < pMap->m_numLevels; i++) {
        Unk_SearchMapLevel* pLevel = &pMap->m_levels[i];
        for (int32_t j = 0; j < pLevel->GetNumLinkedNavMeshs(); j++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[j].m_hMesh);
            if (!pMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            sub_0858b40(pGrid, pLevel->m_levelId);
            pGrid->ValidateChecksum();
        }
    }
    return true;
}

// @func 0x0085bf10
// 'ValidateSum' [N]: every level's probability total is finite; a non-zero total outside
// [30, 10000] traps (bare 'int 0x41', no handler call).
void sub_085bf10(Unk_SearchMap* pMap)
{
    float sum = 0.0f;
    for (int32_t i = 0; i < pMap->m_numLevels; i++) {
        const float single = pMap->m_levels[i].sub_084e0a0();
        RECON_ASSERT(IsFinite(single), "IsFinite(single)", SEARCH_MAP_FILE, "ValidateSum", 0x1ea);
        sum += single;
    }
    // Q14: Group the two range checks before applying the zero exception.
    const int outOfRange = sum < 30.0f || sum > 10000.0f;
    if (sum != 0.0f && outOfRange)
        RECON_TRAP();
}

// @func 0x0085c000
// Collect the jobs of field_48e8: as sub_085bd60 with sub_0858a80
// ('CopyPropagation0ToPropagation1' [N in the callee]).
bool sub_085c000(Unk_SearchMap* pMap)
{
    if (!pMap->field_48e8)
        return false;
    sub_0c6b090(pMap->field_48e8, 0, 0);
    pMap->field_48e8 = NULL;
    for (int32_t i = 0; i < pMap->m_numLevels; i++) {
        Unk_SearchMapLevel* pLevel = &pMap->m_levels[i];
        for (int32_t j = 0; j < pLevel->GetNumLinkedNavMeshs(); j++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[j].m_hMesh);
            if (!pMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            sub_0858a80(pGrid, pLevel->m_levelId);
            pGrid->ValidateChecksum();
        }
    }
    return true;
}

// @func 0x0085c1b0
// Kick the propagation jobs: the first argument blends settings +0x30 and +0x34 by field_48e0
// mapped from [setting +0x28, setting +0x2c] to [0, 1] (0.5 while field_48e0 <= 0); the second
// is the frame time.  ValidateSum before and after when settings byte +0x38 is set.
void sub_085c1b0(Unk_SearchMap* pMap)
{
    if (g_1520754[0x38])
        sub_085bf10(pMap);
    const float dt = GetProcessDeltaTime();
    float t;
    if (pMap->field_48e0 > 0.0f) {
        const float lo = SearchMapSetting(0x28);
        const float r = (pMap->field_48e0 - lo) / (SearchMapSetting(0x2c) - lo);
        const float c = r > 0.0f ? r : 0.0f;
        t = c < 1.0f ? c : 1.0f;
    } else {
        t = 0.5f;
    }
    KickAllLevelPropagateProbabilityJob(pMap, (1.0f - t) * SearchMapSetting(0x30) + t * SearchMapSetting(0x34), dt);
    if (g_1520754[0x38])
        sub_085bf10(pMap);
}

// @func 0x0085c3f0
// sub_0854cd0(grid, level index) on every grid.
void sub_085c3f0(Unk_SearchMap* pMap)
{
    for (int32_t i = 0; i < pMap->m_numLevels; i++) {
        Unk_SearchMapLevel* pLevel = &pMap->m_levels[i];
        for (int32_t j = 0; j < pLevel->GetNumLinkedNavMeshs(); j++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[j].m_hMesh);
            if (pMesh && pMesh->m_pSearchMapGrid)
                sub_0854cd0(pMesh->m_pSearchMapGrid, i);
        }
    }
}

// @func 0x0085c4f0
int32_t sub_085c4f0(Unk_SearchMap* pMap)
{
    int32_t total = 0;
    for (int32_t i = 0; i < pMap->m_numLevels; i++)
        total += pMap->m_levels[i].sub_084d730();
    return total;
}

// @func 0x0085c550
// 'GetLevelInfo' [N], the const copy (line 0x1aa).
Unk_SearchMapLevel* sub_085c550(Unk_SearchMap* pMap, int32_t iIndex)
{
    RECON_ASSERT(iIndex >= 0 && iIndex < pMap->m_numLevels, "iIndex >= 0 && iIndex < m_iNumNavMeshsLevels",
                 SEARCH_MAP_FILE, "GetLevelInfo", 0x1aa);
    return &pMap->m_levels[iIndex];
}

// @func 0x0085c5b0
// 'GetLevelInfo' [N] (line 0x1b3).
Unk_SearchMapLevel* sub_085c5b0(Unk_SearchMap* pMap, int32_t iIndex)
{
    RECON_ASSERT(iIndex >= 0 && iIndex < pMap->m_numLevels, "iIndex >= 0 && iIndex < m_iNumNavMeshsLevels",
                 SEARCH_MAP_FILE, "GetLevelInfo", 0x1b3);
    return &pMap->m_levels[iIndex];
}

// @func 0x0085c610
bool sub_085c610(const Unk_SearchMap* pMap)
{
    return (uint8_t)pMap->field_04 != 0;
}

// @func 0x0085c620
// Byte +0x04 clear and byte +0x05 set.
bool sub_085c620(const Unk_SearchMap* pMap)
{
    return (uint8_t)pMap->field_04 == 0 && pMap->field_04 > 0xff;
}

// @func 0x0085c640
bool sub_085c640(const Unk_SearchMap* pMap)
{
    return (pMap->field_04 >> 8) != 0;
}

// @func 0x0085c650
// 'GetAreaEnergySum' [N]: sub_084e040 of the level that contains the point.
float sub_085c650(Unk_SearchMap* pMap, const Unk_Vec4& posWs, int32_t a, int32_t b)
{
    const int32_t iLevelIndex = sub_085c7d0(pMap, posWs);
    RECON_ASSERT(iLevelIndex >= 0 && iLevelIndex < pMap->m_numLevels,
                 "iLevelIndex >= 0 && iLevelIndex < m_iNumNavMeshsLevels", SEARCH_MAP_FILE,
                 "GetAreaEnergySum", 0x135);
    return sub_085c550(pMap, iLevelIndex)->sub_084e040(posWs, a, b);
}

// @func 0x0085c7d0
// Index of the last level whose meshes contain the point.  Kept as compiled: -1 only when there
// is no level; when no level contains the point the result is 0 (the last index tried).
int32_t sub_085c7d0(Unk_SearchMap* pMap, const Unk_Vec4& posWs)
{
    int32_t iLevel = -1;
    for (int32_t i = pMap->m_numLevels - 1; i >= 0; i--) {
        iLevel = i;
        if (sub_085c550(pMap, i)->sub_084ddb0(posWs))
            break;
    }
    return iLevel;
}

// @func 0x0085c880
// Collect the exposure jobs: wait for field_48f8, clear it, and run sub_084df80 on every level
// whose job was kicked.  Valid before and after.
void sub_085c880(Unk_SearchMap* pMap)
{
    sub_085b410(pMap);
    if (pMap->field_48f8) {
        sub_0c6b090(pMap->field_48f8, 0, 0);
        pMap->field_48f8 = NULL;
        for (uint32_t i = 0; i < (uint32_t)pMap->m_numLevels; i++) {
            if (pMap->field_4900[i])
                sub_085c5b0(pMap, i)->sub_084df80();
        }
    }
    sub_085b410(pMap);
}

// @func 0x0085ca40
// 'ClearLevelEnergy' [N].
void sub_085ca40(Unk_SearchMap* pMap, int32_t iLevelIndex)
{
    RECON_ASSERT(iLevelIndex >= 0 && iLevelIndex < pMap->m_numLevels,
                 "iLevelIndex >= 0 && iLevelIndex < m_iNumNavMeshsLevels", SEARCH_MAP_FILE,
                 "ClearLevelEnergy", 0x167);
    sub_085c5b0(pMap, iLevelIndex)->sub_084dac0();
}

// @func 0x0085caf0
// World-space centre of a region (zero when its mesh is gone).  The map is not read.
Unk_Vec4 sub_085caf0(const Unk_SearchMap* pMap, const Unk_SearchMapRegionBasicInfo& regionInfo)
{
    Unk_NavMesh* pMesh = sub_08991b0((const NavPolyHandle*)&regionInfo.m_polyId);
    if (pMesh)
        return GetRegionCenterWs(pMesh->m_pSearchMapGrid, pMesh, regionInfo);
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x0085cb40
// World-space probability centre of a region (zero when its mesh is gone).
Unk_Vec4 sub_085cb40(const Unk_SearchMap* pMap, const Unk_SearchMapRegionBasicInfo& regionInfo,
                     const Unk_SearchMapRegionSpuInfo& spuInfo)
{
    Unk_NavMesh* pMesh = sub_08991b0((const NavPolyHandle*)&regionInfo.m_polyId);
    if (pMesh)
        return GetRegionProbabilityCenterWs(pMesh->m_pSearchMapGrid, pMesh, regionInfo, spuInfo);
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x0085cb90
int32_t FindNavMeshLevelId(const Unk_SearchMap* pMap, const Unk_NavMesh* pNavMesh)
{
    int32_t id = -1;
    if (pNavMesh) {
        for (int32_t i = 0; i < pMap->m_numLevels; i++) {
            if (sub_085e510(&pMap->m_levels[i], pNavMesh)) {
                id = i;
                break;
            }
        }
    } else {
        RECON_ASSERT_FAIL("pNavMesh != NULL", SEARCH_MAP_FILE, "FindNavMeshLevelId", "", 0x1d0);
    }
    return id;
}

// @func 0x0085cc40
float sub_085cc40(Unk_SearchMap* pMap)
{
    float total = 0.0f;
    for (int32_t i = 0; i < pMap->m_numLevels; i++)
        total += pMap->m_levels[i].sub_084e290();
    return total;
}

// @func 0x0085ccb0
// 'ProcessExposureMapPpu' [N]: the PPU path of the exposure job.  For every flagged level, the
// grids, locators and local boxes of its linked meshes go to sub_0864b80 and the level is
// marked in field_4900.
void sub_085ccb0(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                 void* const* ppOut)
{
    pMap->field_4900[2] = false;
    pMap->field_4900[0] = false;
    pMap->field_4900[1] = false;
    for (uint32_t i = 0; i < (uint32_t)pMap->m_numLevels; i++) {
        if (!pKick[i])
            continue;
        Unk_SearchMapExposureParams* params = ppParams[i];
        RECON_ASSERT(((uintptr_t)params) % 16 == 0x0, "((uintptr_t)params) % 16 == 0x0", SEARCH_MAP_FILE,
                     "ProcessExposureMapPpu", 0x213);
        void* pExposureMap = ppOut[i];
        RECON_ASSERT(params->m_checkSum == 0x12345678, "params->m_checkSum == 0x12345678", SEARCH_MAP_FILE,
                     "ProcessExposureMapPpu", 0x216);
        RECON_ASSERT(((uintptr_t)pExposureMap & 0xf) == 0x0, "((uintptr_t)pExposureMap & 0xf) == 0x0",
                     SEARCH_MAP_FILE, "ProcessExposureMapPpu", 0x217);

        Unk_SearchMapGrid* searchGrids[kMaxNumNavMeshsInLevel];
        Locator locs[kMaxNumNavMeshsInLevel];
        Unk_SearchMapAabb boxesLs[kMaxNumNavMeshsInLevel];
        __builtin_memset(searchGrids, 0, sizeof(searchGrids));
        __builtin_memset(locs, 0, sizeof(locs));
        __builtin_memset(boxesLs, 0, sizeof(boxesLs));

        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, params->m_iLevel);
        int32_t numSearchGrids = 0;
        for (uint32_t j = 0; j < (uint32_t)pLevel->GetNumLinkedNavMeshs(); j++) {
            const Unk_SearchMapNavMeshInfo* pInfo = pLevel->GetNavMeshInfoByIndex(j);
            Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
            if (!pMesh || !pMesh->m_pSearchMapGrid)
                continue;
            searchGrids[numSearchGrids] = pMesh->m_pSearchMapGrid;
            locs[numSearchGrids] = pMesh->m_locator;
            boxesLs[numSearchGrids] = Unk_SearchMapAabb(_mm_sub_ps(pMesh->m_50.m, pMesh->m_60.m),
                                                        _mm_add_ps(pMesh->m_50.m, pMesh->m_60.m));
            numSearchGrids++;
        }
        if (numSearchGrids > 0) {
            params->m_numSearchGrids = numSearchGrids;
            sub_0864b80(params, pExposureMap, numSearchGrids, searchGrids, locs, boxesLs);
            pMap->field_4900[i] = true;
        }
    }
}

// @func 0x0085d110
void sub_085d110(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                 void* const* ppOut)
{
    sub_0973470(pMap, pKick, ppParams, ppOut);
}
