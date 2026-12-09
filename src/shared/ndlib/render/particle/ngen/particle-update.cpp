// shared/src/ndlib/render/particle/ngen/particle-update.cpp (TU 1456, 0xc4e690..0xc506ca, 13 functions).
// Reconstruction by o55-rpart-3.  Path from the assert strings.
//
// Particle update job: for every block of its slice of the setup block list, takes
// the block's particle definition and updates the block (sub_0c4e950).  The job
// reports its run count and run time (microseconds) to the stats block of the shared
// GlobalParams.  Three small per-particle / per-block helpers (sub_0c504b0,
// sub_0c50590, sub_0c50600) have no callers: they are inlined into sub_0c4e950 and
// emitted out of line as well.
//
// Not reconstructed (left out, claims released): sub_0c4e950 (0xc4e950, 4755 bytes,
// the per-block update with RunParticleScript, BoundFrame and the unreconstructed
// callees 0xc57c60 / 0xc59710) and sub_0c4fee0 (0xc4fee0, 1477 bytes of SIMD
// integration code called by it).
//
// Names with image evidence: UpdateJob (the constructor's __FUNCTION__),
// UpdateJobEntryPoint (job-name registration string), GlobalParams, kMagic and
// m_gparams (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h" // GlobalParams, UpdateJob, job stats, particle views

#define PARTICLE_UPDATE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-update.cpp"

// @func 0x00c4e690 sym=_ZL11sub_0c4e690PcmPKcz
// @func 0x00c4e750 sym=_ZL11sub_0c4e750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c4e690, sub_0c4e750)

// @func 0x00c4e870
UpdateJob::UpdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count)
    : m_gparams(pGParams), m_pParams((Unk_PartUpdateParams*)pArg), m_pBlocks(pBlocks), m_numBlocks(count),
      m_flags(0)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_UPDATE_FILE, "UpdateJob", 0x21);
}

// @func 0x00c4e8d0
void UpdateJob::sub_0c4e8d0()
{
    m_startTicks = __rdtsc();
    // UNRESOLVED: 8 bytes at GlobalParams +0x310, inside the variable entry table as
    // it is declared (see GlobalParams).
    field_50 = *(uint64_t*)((char*)m_gparams + 0x310);
    m_arrays = m_pParams->m_arrays;
}

// @func 0x00c4e900
void UpdateJob::sub_0c4e900()
{
    for (uint64_t i = 0; i < m_numBlocks; ++i) {
        Unk_PartBlock* pBlock = m_pBlocks[i].m_pBlock;
        // INFERRED: Unk_PartBlock::field_00 holds the definition (read as one at +0x38).
        m_pDef = (Unk_PartDef*)pBlock->field_00;
        sub_0c4e950(pBlock);
    }
}

// @func 0x00c4fbf0
// Counts one run, adds the run time (microseconds) to the job stats and merges the
// job flags.  Only the low 32 bits of the tick difference are used (sub ecx).
void UpdateJob::sub_0c4fbf0()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_20 |= m_flags;
    pStats->field_44++;
    pStats->field_70 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c4fd10
void UpdateJobEntryPoint(uint64_t arg)
{
    UpdateJob* pJob = (UpdateJob*)arg;
    Unk_AllocContext context = { 0x31 };
    PushAllocator(&context, "", 0, "");
    pJob->sub_0c4e8d0();
    pJob->sub_0c4e900();
    pJob->sub_0c4fbf0();
    PopAllocator();
}

// @func 0x00c504b0
// When m_pA[i] - field_08 exceeds m_pB[i] (i = the definition's field_194): clears
// flag bit 0 (kept only when the field below is set and bit 6 is clear), and when the
// definition has a non-zero field_140 (with flag bit 3) or field_54, also sets bit 1
// when bit 6 is clear and sets the particle's scale / alpha field to 1.
void UpdateJob::sub_0c504b0(Unk_Particle* pPart)
{
    const Unk_PartDef* pDef = m_pDef;
    uint64_t idx = pDef->field_194;
    if (idx == 0xffff)
        return;
    uint32_t age = m_arrays.m_pA[idx] - pPart->field_08;
    if (age <= m_arrays.m_pB[idx])
        return;

    float* pField = UnkP_Field(pPart, pDef->m_pLayout->m_scale);
    bool set = false;
    if (pField != NULL) {
        if ((pDef->m_flags & 8) && pDef->field_140 != 0.0f)
            set = true;
        else
            set = pDef->field_54 != 0.0f;
    }
    uint16_t flags = pPart->m_flags;
    uint16_t bit6Clear = !((flags >> 6) & 1);
    flags &= set ? (uint16_t)(0xfffe | bit6Clear) : (uint16_t)0xfffe;
    pPart->m_flags = flags;
    if (set) {
        pPart->m_flags = flags | (uint16_t)(bit6Clear << 1);
        *pField = 1.0f;
    }
}

// @func 0x00c50590
// Moves the particle's scale / alpha field by field_34 frames of the definition's
// field_54 per 300 frames, clamped at 0; at 0 clears flag bits 0 and 1.
// Kept as in the image: the field pointer is used without a NULL test.
void UpdateJob::sub_0c50590(Unk_Particle* pPart)
{
    float delta = (float)field_34 / -300.0f * m_pDef->field_54;
    float* pField = UnkP_Field(pPart, m_pDef->m_pLayout->m_scale);
    float v = delta + *pField;
    v = v > 0.0f ? v : 0.0f;
    *pField = v;
    pPart->m_flags &= v == 0.0f ? (uint16_t)0xfffc : (uint16_t)0xffff;
}

// @func 0x00c50600
// Adds the time spent on the block since m_blockTicks (microseconds) to the block.
void UpdateJob::sub_0c50600(Unk_PartBlock* pBlock)
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_blockTicks);
    pBlock->field_2c += seconds * 1000000.0f;
}

// Job-name registry node for UpdateJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0788;

// @func 0x00c506b0
// Static initialiser of the TU: registers UpdateJobEntryPoint under its name.
void sub_0c506b0(void)
{
    sub_0002570(&g_1aa0788, "UpdateJobEntryPoint", UpdateJobEntryPoint);
}
