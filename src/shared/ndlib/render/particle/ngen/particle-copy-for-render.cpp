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

#define PARTICLE_COPY_FOR_RENDER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-copy-for-render.cpp"

// @func 0x00c47d50 sym=_ZL11sub_0c47d50PcmPKcz
// @func 0x00c47e10 sym=_ZL11sub_0c47e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c47d50, sub_0c47e10)

// Job statistics block (GlobalParams+0x98), shared by the particle jobs: each job
// writes its own item count and adds its run time (microseconds).  [V] offsets
// (0x38/0x48/0x74 copy-for-render, 0x4c/0x78 light probes, 0x50/0x7c draw-reg,
// 0x58/0x84 draw-env).
struct Unk_ParticleJobStats
{
    int64_t  m_lock;          // +0x00 spin lock
    uint8_t  pad_08[0x30];
    uint32_t field_38;        // +0x38
    uint8_t  pad_3c[0xc];
    uint32_t field_48;        // +0x48
    uint32_t field_4c;        // +0x4c
    uint32_t field_50;        // +0x50
    uint32_t field_54;
    uint32_t field_58;        // +0x58
    uint8_t  pad_5c[0x18];
    float    field_74;        // +0x74
    float    field_78;        // +0x78
    float    field_7c;        // +0x7c
    float    field_80;
    float    field_84;        // +0x84
};

// Shared parameters of the particle jobs.  Name and 'magic' from the assert text.
struct GlobalParams
{
    enum { kMagic = 0x610ba10 };

    uint32_t              magic;      // +0x00 [N]
    uint8_t               pad_04[0x94];
    Unk_ParticleJobStats* m_pStats;   // +0x98 [V]
};

// Particle root data record (particle-root-data.cpp).  [V]
struct Unk_PartRootRecord
{
    uint32_t field_00;
    uint16_t m_flags;     // +0x04 0x2004 cleared by the copy
};
struct Unk_PartRootData;   // copied record (opaque)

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

// Particle block buffer (particle-engine.cpp).  [V]
struct Unk_PartBlockBuffer
{
    char*    m_pData;     // +0x00
    char*    m_pLimit;    // +0x08 m_pData + m_capacity
    int64_t  m_used;      // +0x10 bytes in use (stored with xchg)
    uint64_t field_18;
    uint64_t m_capacity;  // +0x20
};

// Particle block header (particle-engine.h).  [V]
struct Unk_PartBlock
{
    uint8_t            pad_00[0xa];
    uint16_t           m_slot;        // +0x0a root-data slot
    uint16_t           m_numQwords;   // +0x0c payload in 16-byte units after the 0x30-byte header
    uint8_t            pad_0e[0x12];
    Unk_PartRootData*  m_pRootData;   // +0x20
    uint64_t           field_28;
};

// Iterator over the blocks of a Unk_PartBlockBuffer (particle-engine.h; the
// constructor is out of line in particle-engine.cpp).  [V] 0x20 bytes.
struct Unk_PartBlockIter
{
    Unk_PartBlockIter(const Unk_PartBlockBuffer* pBuffer);   // 0xb849c0

    char* m_pBegin;   // +0x00
    char* m_pCur;     // +0x08
    char* m_pEnd;     // +0x10 [N]
    char* field_18;   // +0x18 buffer limit

    Unk_PartBlock* Begin()
    {
        m_pCur = m_pBegin;
        return m_pCur != m_pEnd ? (Unk_PartBlock*)m_pCur : NULL;
    }
    Unk_PartBlock* Next()
    {
        char* pNext = m_pCur + ((Unk_PartBlock*)m_pCur)->m_numQwords * 16 + 0x30;
        RECON_ASSERTF(pNext <= m_pEnd, "pNext <= m_pEnd", ".\\ndlib/render/particle/particle-engine.h", "Next",
                      0x54, "Error: Particle block traversal bug! current = %010llX, next = %010llX, end = %010llX\n",
                      m_pCur, pNext, m_pEnd);
        m_pCur = pNext;
        return pNext != m_pEnd ? (Unk_PartBlock*)pNext : NULL;
    }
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

// Job input.  [V] offsets.
struct Unk_CopyForRenderParams
{
    Unk_PartBlockBuffer*  m_pSrcBlocks;     // +0x00
    Unk_PartBlockBuffer*  m_pDstBlocks;     // +0x08
    char*                 m_pDstBlockData;  // +0x10
    bool                  m_copyBlocks;     // +0x18
    uint8_t               pad_19[7];
    Unk_PartRootCopyList* m_pRootCopies;    // +0x20
    char*                 m_pDstRootData;   // +0x28
    Unk_PartRootData**    m_ppRootData;     // +0x30 1024 slots
    uint32_t              m_numFields;      // +0x38
    uint32_t              pad_3c;
    Unk_PartGlobalField*  m_pSrcFields;     // +0x40
    Unk_PartGlobalField*  m_pDstFields;     // +0x48
};

class CopyForRenderJob
{
public:
    CopyForRenderJob(GlobalParams* pGParams, Unk_CopyForRenderParams* pParams);
    void Start();
    void Run();
    void CopyRootData();
    void CopyBlocks();
    void CopyGlobalFields();
    void PatchParticleBlocks();
    void PatchGlobalFields();
    void Finish();

    GlobalParams*            m_gparams;      // +0x00 [N]
    Unk_CopyForRenderParams* m_pParams;      // +0x08
    Unk_PartBlockBuffer*     m_pSrcBlocks;   // +0x10
    Unk_PartBlockBuffer*     m_pDstBlocks;   // +0x18
    bool                     m_copyBlocks;   // +0x20
    Unk_PartRootData**       m_ppRootData;   // +0x28
    uint64_t                 m_startTicks;   // +0x30
    uint32_t                 m_count;        // +0x38 added to the stats; not written in this TU [I]
};

// Seconds since 'start' (whole seconds plus the fraction, as floats).
static inline float Unk_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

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
