// shared/src/ndlib/render/particle/ngen/particle-preupdate.cpp (TU 1449, 0xc3ff00..0xc4594a, 30 functions).
// Reconstruction by o55-rpart-4.  Path from the assert strings.
//
// Particle preupdate job: for every listed block with particles (or flag bit 0) and a
// definition, sub_0c40210 advances the block's emitters into a 0x20000-byte block
// buffer and an 0x8000-byte record buffer.  The job reports its block count, flags and
// run time (microseconds) to the stats block of GlobalParams.
//
// Reconstructed here: the constructor, start / block loop / finish, the entry point,
// the block-header copy, the type-5 record, the two table forwarders and the static
// initialiser.
//
// Not reconstructed (left out, claims released): sub_0c40210 (2457 bytes, one block),
// sub_0c40f30 (1012), sub_0c41330 (1676), sub_0c419c0 (898), sub_0c41d50 (280),
// sub_0c41e70 (3905), sub_0c42dc0 (412), sub_0c42f60 (356), sub_0c430d0 (2049),
// sub_0c438e0 (969), sub_0c43cb0 (1291), sub_0c441c0 (317), sub_0c44300 (1593),
// sub_0c44940 / sub_0c44a70 (299 / 288, UpdateStatelessEmitter spawn counters; their
// object layouts are not established), sub_0c44b90 (568), sub_0c44e50 (460, type-4
// record with a quaternion transform), sub_0c45080 (2218): emitter / field SIMD code
// not reviewed to the standard required.
//
// Names with image evidence: PreupdateJob (constructor __FUNCTION__),
// PreupdateJobEntryPoint (job-name string), GlobalParams, kMagic, m_gparams (assert
// text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Release
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/ndlib-util.h"      // sub_0c810b0 (size, align)
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h"   // PreupdateJob, GlobalParams, particle blocks

#define PARTICLE_PREUPDATE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-preupdate.cpp"

static_assert(offsetof(PreupdateJob, m_startTicks) == 0x48, "PreupdateJob layout");
static_assert(offsetof(PreupdateJob, field_88) == 0x88, "PreupdateJob layout");
static_assert(offsetof(PreupdateJob, field_a4) == 0xa4, "PreupdateJob layout");
static_assert(sizeof(PreupdateJob) == 0x2a0, "PreupdateJob size");
static_assert(sizeof(Unk_PartBlock) == 0x30, "Unk_PartBlock size");
static_assert(offsetof(Unk_PartBlock, field_1c) == 0x1c, "Unk_PartBlock layout");
static_assert(sizeof(Unk_PartVecRec) == 0x30, "Unk_PartVecRec size");

// @func 0x00c3ff00 sym=_ZL11sub_0c3ff00PcmPKcz
// @func 0x00c3ffc0 sym=_ZL11sub_0c3ffc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3ff00, sub_0c3ffc0)

// @func 0x00c400e0
PreupdateJob::PreupdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count)
    : m_gparams(pGParams), m_pArg(pArg), m_pBlocks(pBlocks), m_numBlocks(count)
{
    m_flags = 0;
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_PREUPDATE_FILE, "PreupdateJob", 0x2f);
}

// @func 0x00c40140
// Start: tick stamp, a seed from its low word (nibbles of each byte swapped), the
// block buffer (0x20000 bytes) and the record buffer (0x8000 bytes).
void PreupdateJob::sub_0c40140()
{
    uint64_t ticks = __rdtsc();
    m_startTicks = ticks;
    uint32_t lo = (uint32_t)ticks;
    field_a4 = (uint16_t)(((lo << 4) & 0xf0f0) | ((lo >> 4) & 0x0f0f));
    field_70 = (Unk_PartBlock*)sub_0c810b0(0x20000, 0x10);
    field_78 = (char*)sub_0c810b0(0x8000, 0x10);
    field_88 = 0x8000;
}

// @func 0x00c401b0
// Every listed block that has particle slots or flag bit 0, and a definition.
void PreupdateJob::sub_0c401b0()
{
    for (uint64_t i = 0; i < m_numBlocks; ++i) {
        Unk_PartBlock* pBlock = m_pBlocks[i].m_pBlock;
        if ((pBlock->field_0e != 0 || (pBlock->field_08 & 1)) && pBlock->field_00 != 0)
            sub_0c40210(pBlock);
    }
}

// @func 0x00c40bb0
// Finish: adds the block count, the flags, one run and the run time (microseconds)
// to the job stats.  Only the low 32 bits of the tick difference are used (sub ecx).
void PreupdateJob::sub_0c40bb0()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_24 += (uint32_t)m_numBlocks;
    pStats->field_20 |= m_flags;
    pStats->field_40++;
    pStats->field_6c += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c40cd0
// Job entry point: start, block loop and finish (inlined) under a scoped temp allocator.
void PreupdateJobEntryPoint(uint64_t arg)
{
    PreupdateJob* pJob = (PreupdateJob*)arg;
    ScopedTempAllocator scope("", 0, "");
    pJob->sub_0c40140();
    pJob->sub_0c401b0();
    pJob->sub_0c40bb0();
}

// @func 0x00c40ee0
// Copies a block header to the start of the job's block buffer, with an empty
// payload (0x1ffd qwords), no particles and flag bit 0x20 of byte 9 cleared; field_1c
// is taken from the job when useJobKey.  Resets field_68 and the record count.
void sub_0c40ee0(PreupdateJob* pJob, const Unk_PartBlock* pSrc, bool useJobKey)
{
    Unk_PartBlock* pDst = pJob->field_70;
    *pDst = *pSrc;
    pDst->field_1c = useJobKey ? pJob->field_28 : pDst->field_1c;
    pDst->field_09 &= 0xdf;
    pDst->m_numQwords = 0x1ffd;
    pDst->field_0e = 0;
    pJob->field_68 = 0;
    pJob->field_80 = 0;
}

// @func 0x00c44dd0
// Appends a type-5 record (current block's slot count and root slot, the definition's
// field_20, key, two vectors); nothing when the record buffer is full.
void PreupdateJob::sub_0c44dd0(uint64_t key, const float* pA, const float* pB)
{
    uint64_t pos = field_80;
    if (pos + 0x30 > field_88)
        return;
    Unk_PartVecRec* pRec = (Unk_PartVecRec*)(field_78 + pos);
    field_80 = pos + 0x30;
    pRec->m_type = 5;
    pRec->field_02 = field_60->m_slot;
    pRec->m_slots = field_60->field_14;
    pRec->field_04 = m_pDef->field_20;
    pRec->field_08 = key;
    _mm_storeu_ps(pRec->field_10, _mm_loadu_ps(pA));
    _mm_storeu_ps(pRec->field_20, _mm_loadu_ps(pB));
}

// @func 0x00c45020
// Table entry: forwards to sub_0b7be10 with the object's +0x140 and +0x1a0 areas.
// INFERRED: the object type (the areas are not otherwise established).
bool sub_0c45020(void* pObj, void* a, void* b, void* c, void* d)
{
    return sub_0b7be10(a, b, c, d, (char*)pObj + 0x140, (char*)pObj + 0x1a0);
}

// @func 0x00c45050
// Table entry: forwards to sub_0b7c580 with the object's +0x140 and +0x1a0 areas.
bool sub_0c45050(void* pObj, void* a, void* b, void* c, void* d)
{
    return sub_0b7c580(a, b, c, d, (char*)pObj + 0x140, (char*)pObj + 0x1a0);
}

// Job-name registry node for PreupdateJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa06f8;

// @func 0x00c45930
// Static initialiser of the TU: registers PreupdateJobEntryPoint under its name.
void sub_0c45930(void)
{
    sub_0002570(&g_1aa06f8, "PreupdateJobEntryPoint", PreupdateJobEntryPoint);
}
