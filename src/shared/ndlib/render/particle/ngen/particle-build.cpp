// shared/src/ndlib/render/particle/ngen/particle-build.cpp (TU 1450, 0xc45950..0xc46cee, 9 functions).
// Reconstruction by o55-rpart-2.  Path from the assert strings.
//
// Particle build stage: DrawStage (called by the particle renderer for one view and
// pass) picks the pass's slice of the sorted draw items, fills the caller's output
// record from the view's buffer, and runs a build job over the slice: consecutive
// items with the same batch key are drawn as one batch (DrawParticleBatch), mesh items
// (index 0x3ff) one by one (sub_0c46900).  The job reports its item count and run time
// (microseconds) to the stats block of the shared GlobalParams.
//
// Not reconstructed (left out, claims released): DrawParticleBatch (0xc463b0, 1359
// bytes) and sub_0c46900 (0xc46900, 1006 bytes): large ndgi / mesh draw code with
// many callees that are not reconstructed.
//
// Names with image evidence: DrawStage, Construct, Run, DrawParticleBatch (assert
// __FUNCTION__ strings), bjparams, pStart, pEnd, alphaMask, isMesh, GlobalParams,
// kMagic, m_gparams (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/particle-ngen.h" // GlobalParams, Unk_BuildJob, Unk_ParticleRenderer

#define PARTICLE_BUILD_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-build.cpp"

// @func 0x00c45950 sym=_ZL11sub_0c45950PcmPKcz
// @func 0x00c45a10 sym=_ZL11sub_0c45a10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c45950, sub_0c45a10)

// @func 0x00c45b30
// Runs the build job of pass 'stage' (clamped to 14) for one view; with the debug
// option m_onlyPass set (not 0xf) every other pass is skipped.
// Kept as in the image: the pass name and the sorted-item slice are indexed with the
// unclamped stage, the buffer table with the clamped pass.
void Unk_ParticleRenderer::DrawStage(void* pArg1, Unk_PartDrawOut* pOut, void* pArg3, uint32_t view, uint32_t stage)
{
    uint32_t pass = stage < 0xe ? stage : 0xe;
    uint32_t onlyPass = m_pOptions->m_onlyPass;
    if (onlyPass != 0xf && onlyPass != pass)
        return;
    if (onlyPass != 0xf)
        pass = onlyPass;

    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    Unk_BuildJob* pJob = new Unk_BuildJob;
    // INFERRED: a profiler marker name; the buffer is not used further.
    char name[0x40];
    sub_0007af0(name, "###### Particle Pass %s", g_14f4210[stage]);

    GlobalParams* pGParams = m_gparams;
    // UNRESOLVED: read 8 bytes before entry 'view' (see GlobalParams).
    Unk_PartSortedOut* pSorted = *(Unk_PartSortedOut**)((char*)&pGParams->m_entries[view] - 8);
    uint32_t startIdx = pSorted->m_pStarts[stage];
    uint32_t endIdx = startIdx + pSorted->m_pCounts[stage];
    Unk_PartSortedItem* pItems = pSorted->m_pRange->m_pStart;
    Unk_PartBuildBuffer* pBuffer =
        (Unk_PartBuildBuffer*)pGParams->m_entries[view].m_pBuffers[pGParams->m_passBuffer[pass]];
    uint32_t value = 0;
    if (pBuffer != NULL) {
        pOut->field_28 = pBuffer->field_10;
        pOut->field_20 = pBuffer->field_08;
        value = pBuffer->field_00;
    }
    pOut->field_18 = value;

    Unk_BuildJobParams bjparams;
    bjparams.m_pass = pass;
    bjparams.pStart = pItems + startIdx;
    bjparams.pEnd = pItems + endIdx;
    bjparams.m_pOut = pOut;
    bjparams.field_20 = pArg3;
    bjparams.m_view = view;
    uint8_t* pSortedInStart = (uint8_t*)pSorted->m_pRange->m_pStart;
    uint8_t* pSortedInEnd = (uint8_t*)pSorted->m_pRange->m_pEnd;
    RECON_ASSERTF((uint8_t*)bjparams.pStart >= pSortedInStart && (uint8_t*)bjparams.pEnd < pSortedInEnd,
                  "(U8 *)bjparams.pStart >= pSortedInStart && (U8 *)bjparams.pEnd < pSortedInEnd",
                  PARTICLE_BUILD_FILE, "DrawStage", 0xe1, "Out of bounds for pass %d! startIdx %d endIdx %d", pass,
                  startIdx, endIdx);

    pJob->Construct(pArg1, m_gparams, pSorted, &bjparams, field_70, field_b0);
    pJob->Run();
    pJob->Finish();
    pOut->field_18 = 0;
    PopAllocator();
}

// @func 0x00c45f00
void Unk_BuildJob::Construct(void* pArg, GlobalParams* pGParams, Unk_PartSortedOut* pSorted,
                             Unk_BuildJobParams* pParams, void* pArg5, void* pArg6)
{
    m_startTicks = __rdtsc();
    m_gparams = pGParams;
    field_08 = pArg;
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_BUILD_FILE, "Construct", 0xfa);
    field_10 = pSorted;
    m_pPassInfo = &m_gparams->m_pPassInfo[pParams->m_pass];
    m_pParams = pParams;
    m_pStart = pParams->pStart;
    m_pEnd = pParams->pEnd;
    m_pOut = pParams->m_pOut;
    m_count = 0;
    field_50 = pArg5;
    field_58 = pArg6;
}

// @func 0x00c45fc0
// Draws the items batch by batch.  Passes 7 and 8 assert that the item is neither
// alpha-masked nor a mesh, then draw with the alpha mask on.
// Kept as in the image: the key of the item at m_pEnd is read before the loop test.
void Unk_BuildJob::Run()
{
    Unk_PartSortedItem* pItem = m_pStart;
    Unk_PartBatchKey* pKey = pItem->m_pKey;
    Unk_PartSortedItem* pNext = NextBatch(pItem);
    while (pItem < m_pEnd) {
        uint8_t flag0e = pItem->field_0e;
        uint16_t index = pItem->m_index;
        bool alphaMask = true;
        if (!(m_pPassInfo->m_flags & 4))
            alphaMask = (pKey->m_pFlags->m_flags & 8) >> 3;
        uint32_t pass = m_pParams->m_pass;
        if (pass == 7 || pass == 8) {
            bool isMesh = index == 0x3ff;
            RECON_ASSERT(alphaMask == false && !isMesh, "alphaMask == false && !isMesh", PARTICLE_BUILD_FILE, "Run",
                         0x1b2);
            alphaMask = true;
        }
        if (index == 0x3ff)
            sub_0c46900(pKey, alphaMask);
        else
            DrawParticleBatch(pItem, (uint32_t)(pNext - pItem), pKey, flag0e != 0, alphaMask);
        pItem = pNext;
        pKey = pItem->m_pKey;
        pNext = NextBatch(pItem);
    }
}

// @func 0x00c46220
// Adds the item count, one run and the run time (microseconds) to the job stats.
// The elapsed ticks are truncated to 32 bits.
void Unk_BuildJob::Finish()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_34 += m_count;
    pStats->field_60++;
    pStats->field_8c += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c46340
// End of the batch starting at pItem: the following items with the same key, +0x0c
// byte and +0x0e zero / non-zero state.  Mesh items, and every item when GlobalParams
// flag 0x10 is set, are batches of one.
Unk_PartSortedItem* Unk_BuildJob::NextBatch(Unk_PartSortedItem* pItem)
{
    Unk_PartSortedItem* pNext = pItem + 1;
    if (m_gparams->m_flags04 & 0x10)
        return pNext;
    if (pItem->m_index == 0x3ff)
        return pNext;
    Unk_PartBatchKey* pKey = pItem->m_pKey;
    uint8_t key0c = pItem->field_0c;
    bool key0e = pItem->field_0e != 0;
    for (; pNext < m_pEnd; ++pNext) {
        if (pNext->m_pKey != pKey || pNext->field_0c != key0c || (pNext->field_0e != 0) != key0e)
            break;
    }
    return pNext;
}
