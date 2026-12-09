// shared/src/ndlib/render/particle/ngen/particle-draw-env.cpp (TU 1455, 0xc4d9a0..0xc4e68a, 10 functions).
// Reconstruction by o55-rpart-1.  Path from the assert strings.
//
// Particle draw-environment job: refreshes the four per-entry constant buffers of every
// entry of the GlobalParams table (0x128-byte entries at +0xd8), then, for every
// instance whose bit is set in a 1024-bit mask, fills the instance's environment block
// (world position, scaled light probe, emitter transform) and its constant buffer and
// updates the materials of its draw items.  Finally commits the two dynamic buffers of
// the job input.  The job reports its run time (microseconds) to the stats block of
// the shared GlobalParams.
//
// Names with image evidence: DrawEnvJob (the constructor's __FUNCTION__),
// DrawEnvJobEntryPoint (job-name registration string), GlobalParams, kMagic and
// m_gparams (assert text), Commit (curated, dynamic-buffer.cpp).  Everything else is
// a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570

#define PARTICLE_DRAW_ENV_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-draw-env.cpp"

// @func 0x00c4d9a0 sym=_ZL11sub_0c4d9a0PcmPKcz
// @func 0x00c4da60 sym=_ZL11sub_0c4da60PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c4d9a0, sub_0c4da60)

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

// Object whose two buffers (at +0x54c0 / +0x5a90 of the block at +0x28) feed the
// constant buffers (TU 1250, no path).  [V] 0xabb3b0 / 0xabb3d0
struct Unk_EnvSource;
void* sub_0abb3b0(Unk_EnvSource* pSrc);   // 0xabb3b0 returns pSrc->+0x28 + 0x54c0
void* sub_0abb3d0(Unk_EnvSource* pSrc);   // 0xabb3d0 returns pSrc->+0x28 + 0x5a90

// Entry of the GlobalParams table (0x128 bytes).  [V]
struct Unk_EnvEntry
{
    void*          m_pData[4];     // +0x00
    void*          m_pBuffers[4];  // +0x20 constant buffers (const-buffer-mgr.cpp)
    Unk_EnvSource* m_pSource;      // +0x40
    uint8_t        pad_48[0xe0];
};

// Shared parameters of the particle jobs.  Name and 'magic' from the assert text.
struct GlobalParams
{
    enum { kMagic = 0x610ba10 };

    uint32_t              magic;          // +0x00 [N]
    uint8_t               pad_04[0x94];
    Unk_ParticleJobStats* m_pStats;       // +0x98 [V]
    uint32_t              m_numEntries;   // +0xa0 [V]
    uint8_t               pad_a4[0x34];
    Unk_EnvEntry          m_entries[1];   // +0xd8 [V] m_numEntries entries
};

// Constant-buffer update sources (const-buffer-mgr.cpp).  The 32-byte alignment is
// INFERRED from the realigned stack frames of both functions that build them.
struct alignas(32) Unk_CbSourceA
{
    void*   field_00;   // +0x00 entry data
    void*   field_08;   // +0x08
    void*   field_10;   // +0x10
    void*   field_18;   // +0x18
    void*   field_20;   // +0x20 64 zero bytes
    void*   field_28;   // +0x28
    void*   field_30;   // +0x30
};
struct Unk_CbSourceB
{
    void*   field_00[5];
    void*   field_28;   // +0x28 data
};
void sub_0b63ae0(void* pBuffer);   // 0xb63ae0 const-buffer-mgr.cpp: reset [I]
void sub_0b63030(void* pBuffer, void* pCmd, const Unk_CbSourceA* pSrcA, const Unk_CbSourceB* pSrcB,
                 bool flag);       // 0xb63030 const-buffer-mgr.cpp: update [I]
extern uint8_t g_1a79ad0[];        // .bss object, address only

// material.cpp.  UNRESOLVED role.
void sub_0b6bea0(void* pMaterial, void* pCmd, bool flag);   // 0xb6bea0

// ndgi-orbis.cpp (TU 1311).  UNRESOLVED roles (called around the job's GPU work).
void sub_0b2b930(void* pCmd, uint32_t arg);   // 0xb2b930
void sub_0b2ba90(void* pCmd, uint32_t arg);   // 0xb2ba90
void sub_0b2bba0(void* pCmd, uint32_t arg);   // 0xb2bba0

// Dynamic GPU buffer (dynamic-buffer.cpp, TU 1444).
class Unk_DynamicBuffer
{
public:
    void Commit(void* pCmd);   // 0xc3c2b0 [N]
};

// Draw data of a draw item.  [V]
struct Unk_PartDrawData
{
    uint8_t pad_00[0x50];
    void*   m_pMaterial;   // +0x50
};
struct Unk_PartDrawItem
{
    uint64_t          field_00;
    Unk_PartDrawData* m_pData;   // +0x08
};
struct Unk_PartDrawList
{
    uint8_t            pad_00[0x10];
    uint32_t           m_count;     // +0x10
    uint8_t            pad_14[0x2c];
    Unk_PartDrawItem** m_ppItems;   // +0x40
};

// Environment block of an instance (its render state).  [V]
struct Unk_PartEnv
{
    uint8_t  m_flags;      // +0x00 bit 0 set when filled
    uint8_t  pad_01[0xf];
    __m128   m_pos;        // +0x10 world position, w = 1
    __m128   m_probe1;     // +0x20
    __m128   m_probe0;     // +0x30 scaled
    __m128   m_probe2;     // +0x40 scaled
    __m128   m_xform[3];   // +0x50 emitter transform rows, translation in w
    uint8_t  pad_80[0x60];
    uint8_t  m_buffer[1];  // +0xe0 constant buffer object
};

// Light probe as stored in the instance data (see particle-light-probes.cpp).
struct Unk_LightProbe
{
    __m128 m_v0;
    __m128 m_v1;
    __m128 m_v2;
};

// Particle instance as seen by this job.  [V] offsets.
struct Unk_ParticleInst
{
    uint32_t          field_00;
    uint16_t          m_flags;      // +0x04 0x80 has a probe, 0x800 static locator
    uint8_t           pad_06[0x1d];
    uint8_t           m_probeOfs;   // +0x23 float index of the probe in m_data
    uint32_t          pad_24;
    Unk_PartEnv*      m_pEnv;       // +0x28
    Unk_PartDrawList* m_pList;      // +0x30
    uint8_t           pad_38[0x58];
    BoundFrame        m_frame;      // +0x90
    uint8_t           pad_f0[0x40];
    Locator           m_loc;        // +0x130
    float             m_data[1];    // +0x150
};

// 1024-bit mask of the instances to process.
struct Unk_BitArray1024
{
    uint64_t m_words[16];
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

// Emitter transform: rows 0..2 and the translation (x, y, z) at +0x30.  [V]
struct Unk_EnvXform
{
    __m128 m_row[3];   // +0x00
    float  m_t[3];     // +0x30
};
struct Unk_EnvSettings
{
    uint8_t pad_000[0x100];
    float   m_probeScale;   // +0x100
};

// Job input.  [V] offsets.
struct Unk_DrawEnvParams
{
    Unk_BitArray1024*  m_pMask;       // +0x00
    Unk_ParticleInst** m_ppInsts;     // +0x08 indexed by bit
    uint64_t           field_10;
    Unk_EnvSettings*   m_pSettings;   // +0x18
    Unk_EnvXform*      m_pXform;      // +0x20 may be NULL
    void*              m_pCmd;        // +0x28
    Unk_DynamicBuffer* m_pBuffer0;    // +0x30
    Unk_DynamicBuffer* m_pBuffer1;    // +0x38
};

class DrawEnvJob
{
public:
    DrawEnvJob(GlobalParams* pGParams, Unk_DrawEnvParams* pParams);
    void Start();
    void Run();
    void SetupInst(uint64_t index, Unk_ParticleInst* pInst);
    void UpdateMaterial(Unk_PartDrawData* pData);
    void Finish();

    GlobalParams*      m_gparams;      // +0x00 [N]
    Unk_DrawEnvParams* m_pParams;      // +0x08
    void*              m_pCmd;         // +0x10
    Unk_BitArray1024*  m_pMask;        // +0x18
    Unk_ParticleInst** m_ppInsts;      // +0x20
    float              m_probeScale;   // +0x28
    uint32_t           pad_2c;
    uint64_t           m_startTicks;   // +0x30
};

// Seconds since 'start' (whole seconds plus the fraction, as floats).
static inline float Unk_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

// @func 0x00c4db80
DrawEnvJob::DrawEnvJob(GlobalParams* pGParams, Unk_DrawEnvParams* pParams)
    : m_gparams(pGParams), m_pParams(pParams), m_probeScale(0.0f)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_DRAW_ENV_FILE, "DrawEnvJob", 0x1d);
}

// @func 0x00c4dbd0
void DrawEnvJob::Start()
{
    m_startTicks = __rdtsc();
    m_pCmd = m_pParams->m_pCmd;
    m_pMask = m_pParams->m_pMask;
    m_ppInsts = m_pParams->m_ppInsts;
    m_probeScale = m_pParams->m_pSettings->m_probeScale;
}

// @func 0x00c4dc00
void DrawEnvJob::Run()
{
    void* pCmd = m_pCmd;
    sub_0b2b930(pCmd, 0);

    alignas(32) uint8_t zeros[0x40] = {};
    for (uint64_t i = 0; i < m_gparams->m_numEntries; ++i) {
        Unk_EnvSource* pSource = m_gparams->m_entries[i].m_pSource;
        Unk_CbSourceA src = {};
        for (int k = 0; k < 4; ++k) {
            src.field_00 = m_gparams->m_entries[i].m_pData[k];
            src.field_08 = sub_0abb3d0(pSource);
            src.field_10 = sub_0abb3b0(pSource);
            src.field_18 = g_1a79ad0;
            src.field_20 = zeros;
            src.field_28 = NULL;
            sub_0b63ae0(m_gparams->m_entries[i].m_pBuffers[k]);
            sub_0b63030(m_gparams->m_entries[i].m_pBuffers[k], m_pCmd, &src, NULL, true);
        }
    }

    for (Unk_BitArrayIter it(m_pMask); it.Valid(); it.Next()) {
        Unk_ParticleInst* pInst = m_ppInsts[it.m_index];
        SetupInst(it.m_index, pInst);
        Unk_PartDrawList* pList = pInst->m_pList;
        for (uint64_t j = 0; j < pList->m_count; ++j) {
            Unk_PartDrawItem* pItem = pList->m_ppItems[j];
            if (pItem != NULL && pItem->m_pData != NULL)
                UpdateMaterial(pItem->m_pData);
        }
    }

    m_pParams->m_pBuffer0->Commit(m_pCmd);
    m_pParams->m_pBuffer1->Commit(m_pCmd);
    sub_0b2ba90(pCmd, 0);
    sub_0b2bba0(pCmd, 0);
}

// @func 0x00c4e1d0
// Fills the environment block of an instance and updates its constant buffer.
// UNRESOLVED: the second argument is never read (the caller passes an undefined
// register); the bit index is an INFERRED guess.
void DrawEnvJob::SetupInst(uint64_t index, Unk_ParticleInst* pInst)
{
    Unk_PartEnv* pEnv = pInst->m_pEnv;
    Unk_EnvXform* pXform = m_pParams->m_pXform;
    Locator loc = (pInst->m_flags & 0x800) ? pInst->m_loc : pInst->m_frame.GetLocatorWs();
    uint16_t flags = pInst->m_flags;
    __builtin_memset(&pEnv->m_pos, 0, 0xd0);
    sub_0b63ae0(pEnv->m_buffer);
    pEnv->m_pos = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    if (flags & 0x80) {
        const Unk_LightProbe* pProbe = (const Unk_LightProbe*)&pInst->m_data[pInst->m_probeOfs];
        __m128 scale = _mm_broadcast_ss(&m_probeScale);
        pEnv->m_probe2 = _mm_mul_ps(scale, pProbe->m_v2);
        pEnv->m_probe0 = _mm_mul_ps(scale, pProbe->m_v0);
        pEnv->m_probe1 = pProbe->m_v1;
    }
    __m128 row0, row1, row2;
    if (pXform != NULL) {
        row0 = _mm_blend_ps(_mm_broadcast_ss(&pXform->m_t[0]), pXform->m_row[0], 7);
        row1 = _mm_blend_ps(_mm_broadcast_ss(&pXform->m_t[1]), pXform->m_row[1], 7);
        row2 = _mm_blend_ps(_mm_broadcast_ss(&pXform->m_t[2]), pXform->m_row[2], 7);
    } else {
        row0 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        row1 = _mm_setzero_ps();
        row2 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.0001f);
    }
    pEnv->m_xform[0] = row0;
    pEnv->m_xform[1] = row1;
    pEnv->m_xform[2] = row2;
    Unk_CbSourceB src = {};
    src.field_28 = &pEnv->m_pos;
    sub_0b63030(pEnv->m_buffer, m_pCmd, NULL, &src, true);
    pEnv->m_flags |= 1;
}

// @func 0x00c4e390
void DrawEnvJob::UpdateMaterial(Unk_PartDrawData* pData)
{
    if (pData->m_pMaterial != NULL)
        sub_0b6bea0(pData->m_pMaterial, m_pCmd, true);
}

// @func 0x00c4e3b0
// Counts one run and adds the run time (microseconds) to the job stats.
void DrawEnvJob::Finish()
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_startTicks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_58++;
    pStats->field_84 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c4e4e0
void DrawEnvJobEntryPoint(uint64_t arg)
{
    DrawEnvJob* pJob = (DrawEnvJob*)arg;
    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    pJob->Start();
    pJob->Run();
    pJob->Finish();
    PopAllocator();
}

// Job-name registry node for DrawEnvJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0770;

// @func 0x00c4e670
// Static initialiser of the TU: registers DrawEnvJobEntryPoint under its name.
void sub_0c4e670(void)
{
    sub_0002570(&g_1aa0770, "DrawEnvJobEntryPoint", DrawEnvJobEntryPoint);
}
