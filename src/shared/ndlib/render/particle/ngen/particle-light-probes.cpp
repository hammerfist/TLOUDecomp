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
#include "../../../../corelib/job/job-system.h"   // sub_0c6a5e0, sub_0c6b090

#define PARTICLE_LIGHT_PROBES_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-light-probes.cpp"

// @func 0x00c3e580 sym=_ZL11sub_0c3e580PcmPKcz
// @func 0x00c3e640 sym=_ZL11sub_0c3e640PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3e580, sub_0c3e640)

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
    Unk_ParticleJobStats* m_pStats;   // +0x98 [V] stats of this job
};

// Light-probe result (0x30 bytes), written by BatchLightProbeQueries.  [V] size.
struct Unk_LightProbe
{
    __m128 m_v0;   // +0x00
    __m128 m_v1;   // +0x10
    __m128 m_v2;   // +0x20 w = -2.0 marks a reset probe [I]
};

// Query record (0x18 bytes) handed to BatchLightProbeQueries.  [V]
struct Unk_LightProbeQuery
{
    float           m_pos[3];   // +0x00 world position
    uint32_t        pad_0c;
    Unk_LightProbe* m_pOut;     // +0x10 result
};

// Particle instance as seen by this job.  [V] offsets.
struct Unk_ParticleInst
{
    uint32_t   field_00;
    uint16_t   m_flags;          // +0x04 0x80 active, 0x4 / 0x2000 need a probe, 0x800 static locator,
                                 //       0x100 probe queried [I]
    uint8_t    pad_06[0x1d];
    uint8_t    m_probeOfs;       // +0x23 float index of the probe in m_data
    uint8_t    pad_24[0x6c];
    BoundFrame m_frame;          // +0x90
    uint8_t    pad_f0[0x40];
    Locator    m_loc;            // +0x130 used when (m_flags & 0x800)
    float      m_data[1];        // +0x150 per-instance data, probe at m_data[m_probeOfs]
};

// 1024-bit mask of the instances to process.
struct Unk_BitArray1024
{
    uint64_t m_words[16];

    uint32_t CountSetBits() const
    {
        uint32_t n = 0;
        for (int i = 0; i < 16; ++i)
            n += __builtin_popcountll(m_words[i]);
        return n;
    }
};

// Iterator over the set bits of a Unk_BitArray1024 (index >= 1024 ends).  [I] shape.
struct Unk_BitArrayIter
{
    const Unk_BitArray1024* m_pArray;
    uint64_t                m_bits;
    uint32_t                m_word;
    uint64_t                m_index;

    explicit Unk_BitArrayIter(const Unk_BitArray1024* pArray) : m_pArray(pArray), m_bits(0), m_index(~0ull)
    {
        for (m_word = 0; m_word < 16; ++m_word) {
            m_bits = pArray->m_words[m_word];
            if (m_bits != 0) {
                Take();
                return;
            }
        }
    }
    void Take()
    {
        uint64_t low = m_bits & (0 - m_bits);
        m_bits ^= low;
        m_index = (((uint64_t)m_word << 6) | 63) - __builtin_clzll(low);
    }
    void Next()
    {
        if (m_bits != 0) {
            Take();
            return;
        }
        m_index = 0x400;
        while (++m_word < 16) {
            m_bits = m_pArray->m_words[m_word];
            if (m_bits != 0) {
                Take();
                return;
            }
        }
    }
    bool Valid() const { return m_index < 0x400; }
};

// Job input (built by the particle setup, particle-setup.cpp).  [V] offsets.
struct Unk_LightProbesParams
{
    Unk_BitArray1024*  m_pMask;      // +0x00
    Unk_ParticleInst** m_ppInsts;    // +0x08 indexed by bit
    bool               m_all;        // +0x10 query every active instance [I]
    uint8_t            pad_11[7];
    void*              m_pProbeArg0; // +0x18 BatchLightProbeQueries arg 0
    void*              m_pLightEnv;  // +0x20 BatchLightProbeQueries arg 3 [I]
    Unk_LightProbe*    m_pProbes;    // +0x28 indexed by bit
};

void BatchLightProbeQueries(void* pArg0, Unk_LightProbeQuery* pQueries, uint64_t numQueries, void* pLightEnv,
                            Unk_JobHandle* pCounter, float f);   // 0xb24f50, lightenv-mgr.cpp

class LightProbesJob
{
public:
    LightProbesJob(GlobalParams* pGParams, Unk_LightProbesParams* pParams);
    void Start();
    void Run();
    void Finish();

    GlobalParams*          m_gparams;      // +0x00 [N]
    Unk_LightProbesParams* m_pParams;      // +0x08
    Unk_BitArray1024*      m_pMask;        // +0x10
    Unk_ParticleInst**     m_ppInsts;      // +0x18
    bool                   m_all;          // +0x20
    Unk_LightProbe*        m_pProbes;      // +0x28
    uint32_t               m_numQueries;   // +0x30
    uint64_t               m_startTicks;   // +0x38
};

// Seconds since 'start' (whole seconds plus the fraction, as floats).
static inline float Unk_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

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
