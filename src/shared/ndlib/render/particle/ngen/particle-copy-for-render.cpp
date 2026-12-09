// shared/src/ndlib/render/particle/ngen/particle-copy-for-render.cpp (TU 1452, 0xc47d50..0xc4883a, 13 functions).
// Reconstruction by o55-rpart-1.  Path from the assert strings.
//
// Particle copy-for-render job: copies the particle root data records, the particle
// block buffer and the global-field table into the render-side buffers, then patches
// the root-data pointers held by the copied blocks and global fields (indexed by
// root-data slot, 1024 slots).  The job reports its run time (microseconds) to the
// stats block of the shared GlobalParams.
//
// Several member functions are emitted out of line but only used inlined in Run
// (0xc481a0, 0xc48250, 0xc482b0, 0xc48440); they are kept as members.
//
// Names with image evidence: CopyForRenderJob (the constructor's __FUNCTION__),
// CopyForRenderJobEntryPoint (job-name registration string), PatchParticleBlocks and
// PatchGlobalFields (assert __FUNCTION__ strings), GlobalParams, kMagic, m_gparams,
// pRootData (assert text), Next, pNext and m_pEnd (assert in particle-engine.h).
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h" // GlobalParams, job stats, bit-array / block iterators, instance view

#define PARTICLE_COPY_FOR_RENDER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-copy-for-render.cpp"

// @func 0x00c47d50 sym=_ZL11sub_0c47d50PcmPKcz
// @func 0x00c47e10 sym=_ZL11sub_0c47e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c47d50, sub_0c47e10)

// Particle root data record (particle-root-data.cpp).  [V]
struct Unk_PartRootRecord
{
    uint32_t field_00;
    uint16_t m_flags;     // +0x04 0x2004 cleared by the copy
};

// Root data to copy: one entry per used slot.  [V] 0x10 bytes.
struct Unk_PartRootCopy
{
    uint32_t            m_slot;   // +0x00
    uint32_t            m_size;   // +0x04
    Unk_PartRootRecord* m_pSrc;   // +0x08
};
struct Unk_PartRootCopyList
{
    Unk_PartRootCopy* m_pEntries;   // +0x00
    uint32_t          m_count;      // +0x08
};

// Global field record (0x20 bytes).  [V]
struct Unk_PartGlobalField
{
    uint16_t          field_00;
    uint16_t          m_slot;        // +0x02 root-data slot
    uint8_t           pad_04[0xc];
    Unk_PartRootData* m_pRootData;   // +0x10
    uint64_t          field_18;
};

// @func 0x00c47f30
CopyForRenderJob::CopyForRenderJob(GlobalParams* pGParams, Unk_CopyForRenderParams* pParams)
    : m_gparams(pGParams), m_pParams(pParams)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_COPY_FOR_RENDER_FILE, "CopyForRenderJob", 0x13);
}

// @func 0x00c47f80
void CopyForRenderJob::Start()
{
    m_startTicks = __rdtsc();
    m_pSrcBlocks = m_pParams->m_pSrcBlocks;
    m_pDstBlocks = m_pParams->m_pDstBlocks;
    m_copyBlocks = m_pParams->m_copyBlocks;
    m_ppRootData = m_pParams->m_ppRootData;
    memset(m_ppRootData, 0, 0x400 * sizeof(Unk_PartRootData*));
}

// @func 0x00c47fc0
void CopyForRenderJob::Run()
{
    CopyRootData();
    CopyBlocks();
    CopyGlobalFields();
    PatchParticleBlocks();
    PatchGlobalFields();
}

// @func 0x00c481a0
// Copies the root data records into the render-side area (16-byte aligned) and fills
// the slot table; clears flags 0x2004 of the source records.
void CopyForRenderJob::CopyRootData()
{
    Unk_PartRootCopyList* pList = m_pParams->m_pRootCopies;
    char* pDst = m_pParams->m_pDstRootData;
    uint64_t offset = 0;
    for (uint64_t i = 0; i < pList->m_count; ++i) {
        Unk_PartRootCopy* pCopy = &pList->m_pEntries[i];
        Unk_PartRootRecord* pSrc = pCopy->m_pSrc;
        char* pRecord = pDst + offset;
        m_ppRootData[pCopy->m_slot] = (Unk_PartRootData*)pRecord;
        offset += ((uint64_t)pCopy->m_size + 15) & ~(uint64_t)15;
        memcpy(pRecord, pSrc, pCopy->m_size);
        pSrc->m_flags &= ~0x2004;
    }
}

// @func 0x00c48250
// Copies the particle blocks (only when m_copyBlocks; otherwise the render buffer is
// left empty) and sets up the render-side buffer.
void CopyForRenderJob::CopyBlocks()
{
    uint64_t size = 0;
    if (m_copyBlocks)
        size = m_pSrcBlocks->m_used;
    uint64_t capacity = m_pSrcBlocks->m_capacity;
    memcpy(m_pParams->m_pDstBlockData, m_pSrcBlocks->m_pData, size);
    char* pData = m_pParams->m_pDstBlockData;
    m_pDstBlocks->m_pData = pData;
    m_pDstBlocks->m_capacity = capacity;
    m_pDstBlocks->m_pLimit = pData + capacity;
    __sync_lock_test_and_set(&m_pDstBlocks->m_used, (int64_t)size);
}

// @func 0x00c482b0
void CopyForRenderJob::CopyGlobalFields()
{
    memcpy(m_pParams->m_pDstFields, m_pParams->m_pSrcFields, m_pParams->m_numFields * sizeof(Unk_PartGlobalField));
}

// @func 0x00c482d0
// Points every copied block at the copied root data of its slot.
void CopyForRenderJob::PatchParticleBlocks()
{
    Unk_PartBlockIter it(m_pDstBlocks);
    for (Unk_PartBlock* pBlock = it.Begin(); pBlock != NULL; pBlock = it.Next()) {
        Unk_PartRootData* pRootData = m_ppRootData[pBlock->m_slot];
        RECON_ASSERTF(pRootData, "pRootData", PARTICLE_COPY_FOR_RENDER_FILE, "PatchParticleBlocks", 0x93,
                      "NULL PRD index '%d'! Old: %010llX edesc: %s", pBlock->m_slot, pBlock->m_pRootData, "");
        pBlock->m_pRootData = pRootData;
    }
}

// @func 0x00c48440
// Points every copied global field at the copied root data of its slot.
void CopyForRenderJob::PatchGlobalFields()
{
    for (uint64_t i = 0; i < m_pParams->m_numFields; ++i) {
        Unk_PartGlobalField* pField = &m_pParams->m_pDstFields[i];
        Unk_PartRootData* pRootData = m_ppRootData[pField->m_slot];
        RECON_ASSERTF(pRootData, "pRootData", PARTICLE_COPY_FOR_RENDER_FILE, "PatchGlobalFields", 0xa3,
                      "NULL PRD index '%d'! Old: %010llX edesc: %s", pField->m_slot, pField->m_pRootData, "");
        pField->m_pRootData = pRootData;
    }
}

// @func 0x00c48530
// Adds the count, one run and the run time (microseconds) to the job stats.
void CopyForRenderJob::Finish()
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_startTicks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_38 += m_count;
    pStats->field_48++;
    pStats->field_74 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c48670
void CopyForRenderJobEntryPoint(uint64_t arg)
{
    CopyForRenderJob* pJob = (CopyForRenderJob*)arg;
    Unk_AllocContext context = { 0x31 };
    PushAllocator(&context, "", 0, "");
    pJob->Start();
    pJob->Run();
    pJob->Finish();
    PopAllocator();
}

// Job-name registry node for CopyForRenderJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0728;

// @func 0x00c48820
// Static initialiser of the TU: registers CopyForRenderJobEntryPoint under its name.
void sub_0c48820(void)
{
    sub_0002570(&g_1aa0728, "CopyForRenderJobEntryPoint", CopyForRenderJobEntryPoint);
}
