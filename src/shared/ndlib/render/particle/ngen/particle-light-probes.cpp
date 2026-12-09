// shared/src/ndlib/render/particle/ngen/particle-light-probes.cpp (TU 1446, 0xc3e580..0xc3f12a, 8 functions).
// Reconstruction by o55-rpart-1.  Path from the assert strings.
//
// Particle light-probe job: for every particle instance whose bit is set in a 1024-bit
// mask, queue a light-probe query at the instance's world position, run the batched
// query (BatchLightProbeQueries, lightenv-mgr.cpp) and copy the results back into the
// instances.  The job reports its run time (microseconds) to a stats block of the
// shared GlobalParams.
//
// Names with image evidence: LightProbesJob (the constructor's __FUNCTION__),
// LightProbesJobEntryPoint (job-name registration string), GlobalParams, kMagic and
// m_gparams (assert text 'GlobalParams::kMagic == m_gparams->magic'),
// BatchLightProbeQueries (curated, string evidence).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h" // GlobalParams, job stats, bit-array / block iterators, instance view
#include "../../../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6b090

#define PARTICLE_LIGHT_PROBES_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-light-probes.cpp"

// @func 0x00c3e580 sym=_ZL11sub_0c3e580PcmPKcz
// @func 0x00c3e640 sym=_ZL11sub_0c3e640PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3e580, sub_0c3e640)

// Query record (0x18 bytes) handed to BatchLightProbeQueries.  [V]
struct Unk_LightProbeQuery
{
    float           m_pos[3];   // +0x00 world position
    uint32_t        pad_0c;
    Unk_LightProbe* m_pOut;     // +0x10 result
};

void BatchLightProbeQueries(void* pArg0, Unk_LightProbeQuery* pQueries, uint64_t numQueries, void* pLightEnv,
                            Unk_JobHandle* pCounter, float f);   // 0xb24f50, lightenv-mgr.cpp

// @func 0x00c3e760
LightProbesJob::LightProbesJob(GlobalParams* pGParams, Unk_LightProbesParams* pParams)
    : m_gparams(pGParams), m_pParams(pParams)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_LIGHT_PROBES_FILE, "LightProbesJob", 0x16);
}

// @func 0x00c3e7b0
void LightProbesJob::Start()
{
    m_startTicks = __rdtsc();
    m_pMask = m_pParams->m_pMask;
    m_ppInsts = m_pParams->m_ppInsts;
    m_all = m_pParams->m_all;
    m_pProbes = m_pParams->m_pProbes;
}

// @func 0x00c3e7e0
// Queues one query per active instance that needs a probe, runs the batch, then copies
// the probes of all active instances into the instances.
void LightProbesJob::Run()
{
    Unk_LightProbeQuery* pQueries =
        (Unk_LightProbeQuery*)sub_0c810b0(m_pMask->CountSetBits() * sizeof(Unk_LightProbeQuery), 16);
    m_numQueries = 0;

    for (Unk_BitArrayIter it(m_pMask); it.Valid(); it.Next()) {
        Unk_ParticleInst* pInst = m_ppInsts[it.m_index];
        if (!(pInst->m_flags & 0x80))
            continue;
        Unk_LightProbe* pProbe = &m_pProbes[it.m_index];
        if (pInst->m_flags & 0x2000) {
            __builtin_memset(pProbe, 0, sizeof(*pProbe));
            pProbe->m_v2 = _mm_blend_ps(pProbe->m_v2, _mm_set1_ps(-2.0f), 8);
        } else if (!(pInst->m_flags & 4) && !m_all) {
            continue;
        }
        Unk_LightProbeQuery* pQuery = &pQueries[m_numQueries++];
        pQuery->m_pOut = pProbe;
        Locator loc = (pInst->m_flags & 0x800) ? pInst->m_loc : pInst->m_frame.GetLocatorWs();
        pQuery->m_pos[0] = loc.m_pos.m[0];
        pQuery->m_pos[1] = loc.m_pos.m[1];
        pQuery->m_pos[2] = loc.m_pos.m[2];
        pInst->m_flags |= 0x100;
    }

    if (m_numQueries != 0 && m_pParams->m_pProbeArg0 != NULL && m_pParams->m_pLightEnv != NULL) {
        Unk_JobHandle* pCounter = sub_0c6a5e0("", 0, "", 0);
        BatchLightProbeQueries(m_pParams->m_pProbeArg0, pQueries, m_numQueries, m_pParams->m_pLightEnv, pCounter,
                               2.0f);
        sub_0c6b090(pCounter, 0, 0);
    }

    for (Unk_BitArrayIter it(m_pMask); it.Valid(); it.Next()) {
        Unk_ParticleInst* pInst = m_ppInsts[it.m_index];
        if (pInst->m_flags & 0x80)
            *(Unk_LightProbe*)&pInst->m_data[pInst->m_probeOfs] = m_pProbes[it.m_index];
    }
}

// @func 0x00c3ee40
// Adds the run time (microseconds) to the job stats.
void LightProbesJob::Finish()
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_startTicks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_4c = m_numQueries;
    pStats->field_78 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c3ef80
void LightProbesJobEntryPoint(uint64_t arg)
{
    LightProbesJob* pJob = (LightProbesJob*)arg;
    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    pJob->Start();
    pJob->Run();
    pJob->Finish();
    PopAllocator();
}

// Job-name registry node for LightProbesJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0498;

// @func 0x00c3f110
// Static initialiser of the TU: registers LightProbesJobEntryPoint under its name.
void sub_0c3f110(void)
{
    sub_0002570(&g_1aa0498, "LightProbesJobEntryPoint", LightProbesJobEntryPoint);
}
