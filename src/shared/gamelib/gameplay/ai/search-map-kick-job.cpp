// shared/src/gamelib/gameplay/ai/search-map-kick-job.cpp (TU 997, 0x972570..0x973ac3, 8 functions).
// Reconstruction by o55-gai-2.  Path from the assert strings (__FILE__ of the job asserts).
//
// Kicks the search map jobs: one propagation job per linked search grid, one normalization
// job over all grids and portals, one exposure job per flagged level.  Every job receives a
// job argument block (Unk_JobArgBlock below) whose buffers hold its inputs; the three job
// entry points are registered by name in the static initialiser (0x973a70).
//
// Names with image evidence: SearchMapPropagationJob, SearchMapNormalizationJob,
// SearchMapExposureJob (job-name records, DB), KickAllLevelPropagateProbabilityJob (assert
// function name in this file).  Search map types: unk/search-map.h.
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/corelib-memory.h"   // operator new overloads (sub_0c81190 / sub_0c811e0 / sub_0c812c0)
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/nav.h"
#include "unk/search-map.h"
#include "unk/startup.h"          // Unk_JobDesc, Unk_JobHandle, Unk_AllocContext, sub_0c6ad30, sub_0c812c0

#define SEARCH_MAP_KICK_JOB_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/search-map-kick-job.cpp"

// Job argument block (0x108 bytes [V]: array strides 0x108, operator new 0x108): up to 16
// buffers {address, size} and a mask of the used slots; the constructor clears the mask
// (0x972660).  The job entry receives its address.  File-local overlay: no other
// reconstructed TU builds one.  Names [I].
struct Unk_JobArgBlock
{
    struct Buffer
    {
        void*    m_p;      // +0x00
        uint64_t m_size;   // +0x08
    };
    Buffer   m_buffers[16];   // +0x000
    uint32_t m_mask;          // +0x100

    Unk_JobArgBlock() : m_mask(0) {}
};

// @func 0x00972570
// Name: job-name record 'SearchMapPropagationJob' [string-evidence, DB].
void SearchMapPropagationJob(uint64_t arg)
{
    const Unk_JobArgBlock* pArgs = (const Unk_JobArgBlock*)arg;
    const Unk_SearchMapPropagationMetaData* pMetaData =
        (const Unk_SearchMapPropagationMetaData*)pArgs->m_buffers[0].m_p;
    RECON_ASSERT(pMetaData != NULL, "pMetaData != NULL", SEARCH_MAP_KICK_JOB_FILE,
                 "SearchMapPropagationJob", 0x34);
    Unk_SearchMapGrid* pSearchGrid = pMetaData->m_pSearchGrid;
    RECON_ASSERT(pSearchGrid != NULL, "pSearchGrid != NULL", SEARCH_MAP_KICK_JOB_FILE,
                 "SearchMapPropagationJob", 0x37);
    PropagateProbability(pSearchGrid, pMetaData->field_08, pMetaData->field_0c);
}

// @func 0x00972610
// Name: 'KickAllLevelPropagateProbabilityJob' [string-evidence: assert function name, this file].
// One propagation job per search grid of every level (at most kMaxNumSearchMapNavMeshs),
// all on the counter pMap->field_48e8.  The allocations are not freed here.
void KickAllLevelPropagateProbabilityJob(Unk_SearchMap* pMap, float a, float b)
{
    if (pMap->m_numLevels <= 0)
        return;

    Unk_AllocContext ctx1 = { 0xc };
    Unk_JobArgBlock* pArgs = new (&ctx1) Unk_JobArgBlock[kMaxNumSearchMapNavMeshs];
    Unk_AllocContext ctx2 = { 0xc };
    Unk_JobDesc* pDescs = (Unk_JobDesc*)sub_0c812c0(kMaxNumSearchMapNavMeshs * sizeof(Unk_JobDesc), &ctx2, 0x40);
    Unk_AllocContext ctx3 = { 0xc };
    Unk_SearchMapPropagationMetaData* pMetaData =
        new (&ctx3) Unk_SearchMapPropagationMetaData[kMaxNumSearchMapNavMeshs]();

    int32_t numSearchGridJobs = 0;
    for (int32_t iLevel = 0; iLevel < pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, iLevel);
        for (int32_t i = 0; i < pLevel->GetNumLinkedNavMeshs(); i++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[i].m_hMesh);
            if (!pMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            pGrid->ValidateChecksum();

            Unk_SearchMapPropagationMetaData* pData = &pMetaData[numSearchGridJobs];
            pData->m_pSearchGrid = pGrid;
            pData->field_08 = a;
            pData->field_0c = b;

            Unk_JobArgBlock* pArg = &pArgs[numSearchGridJobs];
            pArg->m_mask |= 1;
            pArg->m_buffers[0].m_p = pData;
            pArg->m_buffers[0].m_size = sizeof(Unk_SearchMapPropagationMetaData);

            Unk_JobDesc* pDesc = &pDescs[numSearchGridJobs];
            pDesc->field_00 = SearchMapPropagationJob;
            pDesc->field_08 = (uint64_t)pArg;
            __builtin_memset(pDesc->field_10, 0, sizeof(pDesc->field_10) + sizeof(pDesc->field_38));

            numSearchGridJobs++;
            if (numSearchGridJobs >= kMaxNumSearchMapNavMeshs)
                break;
        }
        if (numSearchGridJobs >= kMaxNumSearchMapNavMeshs)
            break;
    }
    RECON_ASSERT(numSearchGridJobs <= kMaxNumSearchMapNavMeshs, "numSearchGridJobs <= kMaxNumSearchMapNavMeshs",
                 SEARCH_MAP_KICK_JOB_FILE, "KickAllLevelPropagateProbabilityJob", 0x74);
    if (numSearchGridJobs > 0)
        sub_0c6ad30(pDescs, numSearchGridJobs, &pMap->field_48e8, "", 0, "", 4, 0x3f);
}

// @func 0x009729b0
// Collects the valid nav-link portals of every level, then the valid tap portals, into
// pPortals until kMaxNumSearchMapAllPortals are held.  UNRESOLVED: original name.
void sub_09729b0(Unk_SearchMap* pMap, Unk_SearchMapPortal* pPortals, int32_t* pNumPortals)
{
    for (int32_t iLevel = 0; *pNumPortals < kMaxNumSearchMapAllPortals && iLevel < pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, iLevel);
        for (int32_t i = 0; i < pLevel->GetNavLinkPortalsNum() && *pNumPortals < kMaxNumSearchMapAllPortals; i++) {
            const Unk_SearchMapPortal& portal = pLevel->m_navLinkPortals[i];
            if (portal.m_valid && portal.sub_0970e20())
                pPortals[(*pNumPortals)++] = portal;
        }
    }
    for (int32_t iLevel = 0; *pNumPortals < kMaxNumSearchMapAllPortals && iLevel < pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, iLevel);
        for (int32_t i = 0; i < pLevel->GetTapPortalsNum() && *pNumPortals < kMaxNumSearchMapAllPortals; i++) {
            const Unk_SearchMapPortal& portal = pLevel->m_tapPortals[i];
            if (portal.m_valid && portal.sub_0970e20())
                pPortals[(*pNumPortals)++] = portal;
        }
    }
}

// @func 0x00972c00
// Name: job-name record 'SearchMapNormalizationJob' [string-evidence, DB].
// Buffers: 0 = normalization metadata, 1 = portal array.
void SearchMapNormalizationJob(uint64_t arg)
{
    const Unk_JobArgBlock* pArgs = (const Unk_JobArgBlock*)arg;
    const Unk_SearchMapNormalizationMetaData* pMetaData =
        (const Unk_SearchMapNormalizationMetaData*)pArgs->m_buffers[0].m_p;
    Unk_SearchMapPortal* pPortals = (Unk_SearchMapPortal*)pArgs->m_buffers[1].m_p;
    RECON_ASSERT(pMetaData->m_numLevels >= 0 && pMetaData->m_numLevels <= kMaxNumSearchMapLevels,
                 "pMetaData->m_numLevels >= 0 && pMetaData->m_numLevels <= kMaxNumSearchMapLevels",
                 SEARCH_MAP_KICK_JOB_FILE, "SearchMapNormalizationJob", 0xd5);
    RECON_ASSERT(pMetaData->m_numSearchGrids >= 0 && pMetaData->m_numSearchGrids <= kMaxNumSearchMapNavMeshs,
                 "pMetaData->m_numSearchGrids >= 0 && pMetaData->m_numSearchGrids <= kMaxNumSearchMapNavMeshs",
                 SEARCH_MAP_KICK_JOB_FILE, "SearchMapNormalizationJob", 0xd6);
    RECON_ASSERT(pMetaData->m_numPortals >= 0 && pMetaData->m_numPortals <= kMaxNumSearchMapAllPortals,
                 "pMetaData->m_numPortals >= 0 && pMetaData->m_numPortals <= kMaxNumSearchMapAllPortals",
                 SEARCH_MAP_KICK_JOB_FILE, "SearchMapNormalizationJob", 0xd7);

    Unk_SearchMapGrid* pSearchGrids[kMaxNumSearchMapNavMeshs] = {};
    for (uint32_t i = 0; i < (uint32_t)pMetaData->m_numSearchGrids; i++) {
        Unk_SearchMapGrid* pSearchGrid = pMetaData->m_pSearchGrids[i];
        RECON_ASSERT(pSearchGrid != NULL, "pSearchGrid != NULL", SEARCH_MAP_KICK_JOB_FILE,
                     "SearchMapNormalizationJob", 0xdf);
        pSearchGrid->ValidateChecksum();
        pSearchGrids[i] = pSearchGrid;
    }
    sub_0862490(pMetaData->m_numLevels, pMetaData->m_numSearchGrids, pSearchGrids,
                pMetaData->m_numPortals, pPortals);

    if (g_1520754[0x38]) {
        for (uint32_t i = 0; i < (uint32_t)pMetaData->m_numSearchGrids; i++)
            sub_0858a70(pMetaData->m_pSearchGrids[i]);
    }
    for (uint32_t i = 0; i < (uint32_t)pMetaData->m_numSearchGrids; i++) {
        Unk_SearchMapGrid* pGrid = pMetaData->m_pSearchGrids[i];
        sub_084cf30(pGrid, pGrid->m_levelId);
    }
}

// @func 0x00972e30
// Kicks the normalization job (counter pMap->field_48f0) when any level has a linked nav
// mesh: metadata with every search grid, and the valid portals (sub_09729b0).
// Called through sub_096ec80.  UNRESOLVED: original name.
void sub_0972e30(Unk_SearchMap* pMap)
{
    int32_t numNavMeshs = 0;
    for (int32_t i = 0; i < pMap->m_numLevels; i++)
        numNavMeshs += sub_085c5b0(pMap, i)->GetNumLinkedNavMeshs();
    if (numNavMeshs == 0)
        return;

    Unk_AllocContext ctx1 = { 0xc };
    Unk_JobArgBlock* pArgs = new (&ctx1) Unk_JobArgBlock;
    Unk_AllocContext ctx2 = { 0xc };
    Unk_SearchMapNormalizationMetaData* pMetaData = new (&ctx2) Unk_SearchMapNormalizationMetaData();

    for (int32_t iLevel = 0; iLevel < pMap->m_numLevels; iLevel++) {
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, iLevel);
        for (int32_t i = 0; i < pLevel->GetNumLinkedNavMeshs(); i++) {
            Unk_NavMesh* pMesh = sub_08990d0(&pLevel->m_entries[i].m_hMesh);
            if (!pMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            pGrid->ValidateChecksum();
            pMetaData->m_pSearchGrids[pMetaData->m_numSearchGrids++] = pGrid;
        }
    }
    if (pMetaData->m_numSearchGrids <= 0)
        return;

    // The portal array is constructed and then cleared as a whole (0x9730e0, memset 0x973155).
    Unk_AllocContext ctx3 = { 0xc };
    Unk_SearchMapPortal* pPortals = new (&ctx3, 0x10) Unk_SearchMapPortal[kMaxNumSearchMapAllPortals];
    memset(pPortals, 0, kMaxNumSearchMapAllPortals * sizeof(Unk_SearchMapPortal));
    int32_t numPortals = 0;
    sub_09729b0(pMap, pPortals, &numPortals);
    pMetaData->m_numLevels = pMap->m_numLevels;
    pMetaData->m_numPortals = numPortals;

    pArgs->m_buffers[0].m_p = pMetaData;
    pArgs->m_buffers[0].m_size = sizeof(Unk_SearchMapNormalizationMetaData);
    pArgs->m_mask |= 3;
    pArgs->m_buffers[1].m_p = pPortals;
    pArgs->m_buffers[1].m_size = kMaxNumSearchMapAllPortals * sizeof(Unk_SearchMapPortal);

    Unk_JobDesc desc;
    desc.field_00 = SearchMapNormalizationJob;
    desc.field_08 = (uint64_t)pArgs;
    __builtin_memset(desc.field_10, 0, sizeof(desc.field_10) + sizeof(desc.field_38));
    sub_0c6ad30(&desc, 1, &pMap->field_48f0, "", 0, "", 4, 0x3f);
}

// @func 0x00973220
// Name: job-name record 'SearchMapExposureJob' [string-evidence, DB].
// Buffers: 0 = exposure metadata, 1 = parameters, 2 = output (0x800 bytes).  The local
// arrays hold kMaxNumSearchMapNavMeshs entries while the assert allows
// kMaxNumSearchGridsNormalizationJob (32); the kick side stops at 32 too.  Kept as compiled.
void SearchMapExposureJob(uint64_t arg)
{
    const Unk_JobArgBlock* pArgs = (const Unk_JobArgBlock*)arg;
    Unk_SearchMapExposureParams* pParams = (Unk_SearchMapExposureParams*)pArgs->m_buffers[1].m_p;
    const Unk_SearchMapExposureMetaData* pMetaData = (const Unk_SearchMapExposureMetaData*)pArgs->m_buffers[0].m_p;
    void* pOut = pArgs->m_buffers[2].m_p;
    if (!sub_0860d30(pParams))
        return;

    // INFERRED: the three arrays are cleared (32-byte zero stores), written here as memsets.
    Unk_SearchMapGrid* pSearchGrids[kMaxNumSearchMapNavMeshs];
    Locator            locs[kMaxNumSearchMapNavMeshs];
    Unk_SearchMapAabb  boxesLs[kMaxNumSearchMapNavMeshs];
    memset(pSearchGrids, 0, sizeof(pSearchGrids));
    memset(locs, 0, sizeof(locs));
    memset(boxesLs, 0, sizeof(boxesLs));

    RECON_ASSERT(pParams->m_numSearchGrids <= kMaxNumSearchGridsNormalizationJob,
                 "params.m_numSearchGrids <= kMaxNumSearchGridsNormalizationJob",
                 SEARCH_MAP_KICK_JOB_FILE, "SearchMapExposureJob", 0x165);
    for (uint32_t i = 0; i < (uint32_t)pParams->m_numSearchGrids; i++) {
        pSearchGrids[i] = pMetaData->m_pSearchGrids[i];
        locs[i] = pMetaData->m_locs[i];
        boxesLs[i] = pMetaData->m_boxesLs[i];
    }
    sub_0864b80(pParams, pOut, pParams->m_numSearchGrids, pSearchGrids, locs, boxesLs);
}

// @func 0x00973470
// Kicks one exposure job per level flagged in pKick (counter pMap->field_48f8) and records
// the kicked levels in pMap->field_4900.  The level of job iLevel is ppParams[iLevel]->m_iLevel.
// UNRESOLVED: original name and the role of the output buffers.
void sub_0973470(Unk_SearchMap* pMap, const bool* pKick, Unk_SearchMapExposureParams* const* ppParams,
                 void* const* ppOut)
{
    pMap->field_4900[0] = false;
    pMap->field_4900[1] = false;
    pMap->field_4900[2] = false;
    if (pMap->m_numLevels <= 0)
        return;

    Unk_AllocContext ctx1 = { 0xc };
    Unk_JobArgBlock* pArgs = new (&ctx1) Unk_JobArgBlock[kMaxNumSearchMapLevels];
    Unk_AllocContext ctx2 = { 0xc };
    Unk_JobDesc* pDescs = (Unk_JobDesc*)sub_0c812c0(kMaxNumSearchMapLevels * sizeof(Unk_JobDesc), &ctx2, 0x40);
    // Constructed (empty boxes, 0x973540) and then cleared as a whole (memset 0x9737c2).
    Unk_AllocContext ctx3 = { 0xc };
    Unk_SearchMapExposureMetaData* pMetaDatas = new (&ctx3) Unk_SearchMapExposureMetaData[kMaxNumSearchMapLevels];
    memset(pMetaDatas, 0, kMaxNumSearchMapLevels * sizeof(Unk_SearchMapExposureMetaData));

    int32_t numJobs = 0;
    for (uint32_t iLevel = 0; iLevel < (uint32_t)pMap->m_numLevels; iLevel++) {
        if (!pKick[iLevel])
            continue;
        Unk_SearchMapExposureMetaData* pMetaData = &pMetaDatas[numJobs];
        Unk_SearchMapExposureParams* pParams = ppParams[iLevel];
        void* pOut = ppOut[iLevel];
        Unk_SearchMapLevel* pLevel = sub_085c5b0(pMap, pParams->m_iLevel);
        for (uint32_t i = 0; i < (uint32_t)pLevel->GetNumLinkedNavMeshs(); i++) {
            const Unk_SearchMapNavMeshInfo* pInfo = pLevel->GetNavMeshInfoByIndex((int32_t)i);
            Unk_NavMesh* pMesh = sub_08990d0(&pInfo->m_hMesh);
            if (!pMesh)
                continue;
            Unk_SearchMapGrid* pGrid = pMesh->m_pSearchMapGrid;
            if (!pGrid)
                continue;
            pMetaData->m_pSearchGrids[pMetaData->m_numSearchGrids] = pGrid;
            pMetaData->m_locs[pMetaData->m_numSearchGrids] = pMesh->m_locator;
            pMetaData->m_boxesLs[pMetaData->m_numSearchGrids] =
                Unk_SearchMapAabb(_mm_sub_ps(pMesh->m_50.m, pMesh->m_60.m), _mm_add_ps(pMesh->m_50.m, pMesh->m_60.m));
            if (++pMetaData->m_numSearchGrids >= kMaxNumSearchGridsNormalizationJob)
                break;
        }
        if (pMetaData->m_numSearchGrids > 0) {
            pParams->m_numSearchGrids = pMetaData->m_numSearchGrids;

            Unk_JobArgBlock* pArg = &pArgs[numJobs];
            pArg->m_buffers[0].m_p = pMetaData;
            pArg->m_buffers[0].m_size = sizeof(Unk_SearchMapExposureMetaData);
            pArg->m_buffers[1].m_p = pParams;
            pArg->m_buffers[1].m_size = sizeof(Unk_SearchMapExposureParams);
            pArg->m_mask |= 7;
            pArg->m_buffers[2].m_p = pOut;
            pArg->m_buffers[2].m_size = 0x800;

            Unk_JobDesc* pDesc = &pDescs[numJobs];
            pDesc->field_00 = SearchMapExposureJob;
            pDesc->field_08 = (uint64_t)pArg;
            __builtin_memset(pDesc->field_10, 0, sizeof(pDesc->field_10) + sizeof(pDesc->field_38));
            numJobs++;
            pMap->field_4900[iLevel] = true;
        }
    }
    if (numJobs > 0)
        sub_0c6ad30(pDescs, numJobs, &pMap->field_48f8, "", 0, "", 4, 0x3f);
}

// Job-name records of the three jobs (.bss 0x16e4328, 0x16e4340, 0x16e4358).
static Unk_JobNameRecord g_16e4328;
static Unk_JobNameRecord g_16e4340;
static Unk_JobNameRecord g_16e4358;

// @func 0x00973a70
// Static initialiser of the TU: registers the three job entry points under their names.
void sub_0973a70(void)
{
    sub_0002570(&g_16e4328, "SearchMapPropagationJob", SearchMapPropagationJob);
    sub_0002570(&g_16e4340, "SearchMapNormalizationJob", SearchMapNormalizationJob);
    sub_0002570(&g_16e4358, "SearchMapExposureJob", SearchMapExposureJob);
}
