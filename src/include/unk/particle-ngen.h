// Provisional declarations shared by the particle job TUs of ndlib/render/particle/ngen
// (particle-setup.cpp TU 1445, particle-light-probes.cpp TU 1446, particle-build.cpp
// TU 1450, particle-draw-reg.cpp TU 1451, particle-copy-for-render.cpp TU 1452,
// particle-draw-env.cpp TU 1455).
// NOT an original header.  Owner: o55-rpart-2.  Other agents may append; keep edits small.
//
// Evidence tags: [V] offset/role read or written by the code as described, [N] name
// from image text, [I] inferred.  GlobalParams, kMagic and m_gparams come from the
// assert text 'GlobalParams::kMagic == m_gparams->magic' (every job constructor);
// Next, pNext and m_pEnd from the assert in particle-engine.h.
#ifndef UNK_PARTICLE_NGEN_H
#define UNK_PARTICLE_NGEN_H

#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/assert.h"        // RECON_ASSERTF (Unk_PartBlockIter::Next)
#include "unk/startup.h"       // g_153d958
#include "unk/bound-frame.h"   // BoundFrame, Locator

// Job statistics block (GlobalParams+0x98), shared by the particle jobs: each job
// writes its own item count and adds its run time (microseconds).  [V] offsets
// (0x20/0x3c/0x68 setup, 0x38/0x48/0x74 copy-for-render, 0x4c/0x78 light probes,
// 0x50/0x7c draw-reg, 0x58/0x84 draw-env, 0x34/0x60/0x8c build).
struct Unk_ParticleJobStats
{
    int64_t  m_lock;          // +0x00 spin lock
    uint8_t  pad_08[0x18];
    uint32_t field_20;        // +0x20 or-ed with SetupJob::m_flags
    uint8_t  pad_24[0x10];
    uint32_t field_34;        // +0x34 build items
    uint32_t field_38;        // +0x38
    uint32_t field_3c;        // +0x3c setup runs
    uint8_t  pad_40[0x8];
    uint32_t field_48;        // +0x48
    uint32_t field_4c;        // +0x4c
    uint32_t field_50;        // +0x50
    uint32_t field_54;
    uint32_t field_58;        // +0x58
    uint32_t pad_5c;
    uint32_t field_60;        // +0x60 build runs
    uint32_t pad_64;
    float    field_68;        // +0x68 setup run time
    uint8_t  pad_6c[0x8];
    float    field_74;        // +0x74
    float    field_78;        // +0x78
    float    field_7c;        // +0x7c
    float    field_80;
    float    field_84;        // +0x84
    float    field_88;
    float    field_8c;        // +0x8c build run time
};

// Object whose two buffers (at +0x54c0 / +0x5a90 of the block at +0x28) feed the
// constant buffers of the draw-env job (TU 1250, no path).  [V] 0xabb3b0 / 0xabb3d0
struct Unk_EnvSource;

// Entry of the GlobalParams table (0x128 bytes).  [V] (particle-draw-env.cpp)
struct Unk_EnvEntry
{
    void*          m_pData[4];     // +0x00
    void*          m_pBuffers[4];  // +0x20 constant buffers (const-buffer-mgr.cpp)
    Unk_EnvSource* m_pSource;      // +0x40
    uint8_t        pad_48[0xe0];
};

struct Unk_SetupJobParams;
struct Unk_CopyForRenderParams;
struct Unk_LightProbesParams;
struct Unk_DrawRegParams;
struct Unk_DrawEnvParams;
struct Unk_PartJobTable;
struct Unk_PartPassInfo;

// Shared parameters of the particle jobs.  Name and 'magic' from the assert text.
struct GlobalParams
{
    enum { kMagic = 0x610ba10 };

    uint32_t                 magic;          // +0x00 [N]
    uint8_t                  m_flags04;      // +0x04 [V] 0x10: no batching of sorted items (build)
    uint8_t                  m_flags05;      // +0x05 [V] 0x4: one view only (setup) [I]
    uint8_t                  pad_06[0xb];
    bool                     field_11;       // +0x11 [V] selects the draw-reg job graph (setup) [I]
    uint8_t                  pad_12[0x2];
    uint32_t                 m_passBuffer[15]; // +0x14 [V] per pass: index into Unk_EnvEntry::m_pBuffers (build)
    uint8_t                  pad_50[0x8];
    Unk_SetupJobParams*      m_pSetupParams; // +0x58 [V] one per SetupJob type
    void*                    field_60;       // +0x60 [V] passed to the preupdate / update jobs
    Unk_CopyForRenderParams* m_pCopyParams;  // +0x68 [V]
    Unk_LightProbesParams*   m_pProbeParams; // +0x70 [V]
    Unk_DrawRegParams*       m_pRegParams;   // +0x78 [V]
    Unk_DrawEnvParams*       m_pEnvParams;   // +0x80 [V]
    Unk_PartJobTable*        m_pJobTable;    // +0x88 [V] counters and job-array arguments
    Unk_PartPassInfo*        m_pPassInfo;    // +0x90 [V] per pass, 0x10 bytes each (build)
    Unk_ParticleJobStats*    m_pStats;       // +0x98 [V] stats of the jobs
    uint32_t                 m_numEntries;   // +0xa0 [V]
    uint8_t                  pad_a4[0x34];
    Unk_EnvEntry             m_entries[1];   // +0xd8 [V] m_numEntries entries
    // UNRESOLVED: the setup reads a pointer 0x10 bytes before each entry (+0xc8 +
    // i * 0x128, the sort-job input) and the build one 8 bytes before (+0xd0, the
    // sorted output), so the 0x128-byte entries may really start at +0xc8.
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

// Light-probe result (0x30 bytes), written by BatchLightProbeQueries and stored in the
// instance data.  [V] size.
struct Unk_LightProbe
{
    __m128 m_v0;   // +0x00
    __m128 m_v1;   // +0x10
    __m128 m_v2;   // +0x20 w = -2.0 marks a reset probe [I]
};

struct Unk_PartEnv;        // environment block / render state of an instance (particle-draw-env.cpp)
struct Unk_PartDrawList;   // draw-item list of an instance (file-local views differ)

// Particle instance as seen by the light-probe and draw-env jobs.  [V] offsets.
// (particle-draw-reg.cpp has its own view, Unk_PartInst, that types +0x28 differently.)
struct Unk_ParticleInst
{
    uint32_t          field_00;
    uint16_t          m_flags;      // +0x04 0x80 active / has a probe, 0x4 / 0x2000 need a probe,
                                    //       0x800 static locator, 0x100 probe queried [I]
    uint8_t           pad_06[0x1d];
    uint8_t           m_probeOfs;   // +0x23 float index of the probe in m_data
    uint32_t          pad_24;
    Unk_PartEnv*      m_pEnv;       // +0x28
    Unk_PartDrawList* m_pList;      // +0x30
    uint8_t           pad_38[0x58];
    BoundFrame        m_frame;      // +0x90
    uint8_t           pad_f0[0x40];
    Locator           m_loc;        // +0x130 used when (m_flags & 0x800)
    float             m_data[1];    // +0x150 per-instance data, probe at m_data[m_probeOfs]
};

struct Unk_PartRootData;   // root data record (opaque)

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
    uint64_t           field_00;      // +0x00 owner / sort key; 0 = none (particle-setup.cpp) [V]
    uint8_t            pad_08[0x2];   // +0x08 flags; read as one 8-byte word with +0x0e (particle-setup.cpp)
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

// Seconds since 'start' (whole seconds plus the fraction, as floats).
static inline float Unk_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

// ---------------------------------------------------------------------------
// Job graph (particle-setup.cpp builds the jobs below and kicks them through the
// corelib job system; entry points are registered under their names).
// ---------------------------------------------------------------------------
struct Unk_JobArray;        // corelib/job/job-system.h
struct Unk_LevelSet;        // unk/ndlib-util.h
struct Unk_PartInst;        // particle-draw-reg.cpp view of an instance
struct Unk_PartDrawItem;    // file-local views (draw-reg, draw-env)
struct Unk_PartDrawData;    // particle-draw-env.cpp
struct Unk_PartRootCopyList;
struct Unk_PartGlobalField; // particle-copy-for-render.cpp
class  Unk_DynamicBuffer;   // dynamic-buffer.cpp (TU 1444)

// Counters and job-array arguments of the particle job graph (GlobalParams+0x88).
// [V] sub_0b83b40 / sub_0b83b70 / sub_0b83ba0 and the inlined copy in sub_0c3d0d0.
struct Unk_PartJobTable
{
    Unk_JobHandle* m_counters[13];    // +0x00 indexed by stage
    uint64_t       m_arrayArgs[15];   // +0x68 sub_0c6a850 argument 1 / desc field_10, indexed by stage
};

// particle-engine.cpp (TU 1334).
Unk_JobHandle* sub_0b83b40(GlobalParams* pGParams, uint32_t idx, uint64_t value);   // 0xb83b40 set counter idx
Unk_JobArray*  sub_0b83b70(GlobalParams* pGParams, uint32_t idx, uint64_t count);   // 0xb83b70 new job array
Unk_JobDesc    sub_0b83ba0(GlobalParams* pGParams, uint32_t arrayIdx, uint32_t counterIdx); // 0xb83ba0 wait desc [I]

// Input of a SetupJob (0x10 bytes; GlobalParams::m_pSetupParams[type]).  [V]
struct Unk_SetupJobParams
{
    uint32_t             m_type;      // +0x00 0..4, selects the stage
    uint32_t             pad_04;
    Unk_PartBlockBuffer* m_pBlocks;   // +0x08 blocks to list (may be NULL)
};

// Entry of the sorted block list of a SetupJob (0x10 bytes).  [V]
struct Unk_SetupBlock
{
    Unk_PartBlock* m_pBlock;   // +0x00
    uint16_t       m_count;    // +0x08 blocks in the group starting here (first entry only)
    bool           m_same;     // +0x0a group flag of sub_0c3c950 [I]
};

// Particle setup job (particle-setup.cpp).  Name from the constructor's __FUNCTION__
// ('SetupJob'); m_gparams and m_pInputIterator from assert text.  0x40 bytes.  [V]
class SetupJob
{
public:
    SetupJob(GlobalParams* pGParams, Unk_SetupJobParams* pParams);
    void     Start();
    void     CreateBlockList(bool all);
    uint64_t GroupBlocks();
    void     Prepare0();
    void     Run0();
    void     Prepare1();
    void     Run1();
    void     Prepare2();
    void     Run2();
    void     Prepare3();
    void     Run3();
    void     Prepare4();
    void     Run4();
    void     Finish();

    GlobalParams*       m_gparams;          // +0x00 [N]
    Unk_SetupJobParams* m_pParams;          // +0x08
    uint32_t            m_type;             // +0x10
    uint32_t            pad_14;
    Unk_PartBlockIter*  m_pInputIterator;   // +0x18 [N]
    Unk_SetupBlock*     m_pBlockList;       // +0x20 0x800 entries
    uint64_t            m_numBlocks;        // +0x28
    uint64_t            m_startTicks;       // +0x30
    uint32_t            m_flags;            // +0x38 bit 0: block list overflow
    uint32_t            pad_3c;
};

void SetupJobEntryPoint(uint64_t arg);          // 0xc3ce40
void sub_0c3d0d0(GlobalParams* pGParams);       // 0xc3d0d0 kicks copy-for-render and the next setup [I]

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

void LightProbesJobEntryPoint(uint64_t arg);    // 0xc3ef80

// Job input (built by the particle setup).  [V] offsets.
struct Unk_DrawRegParams
{
    Unk_BitArray1024* m_pMask;      // +0x00 instances to process
    Unk_BitArray1024* m_pMarkMask;  // +0x08 instances to mark (flag 0x4)
    Unk_PartInst**    m_ppInsts;    // +0x10 indexed by bit
    Unk_LevelSet*     m_pLevels;    // +0x18
    void*             m_pArg;       // +0x20
    bool              m_force;      // +0x28 [I]
    bool              m_useList2;   // +0x29 [I]
    uint16_t          m_frameId;    // +0x2a [I]
};

class DrawRegJob
{
public:
    DrawRegJob(GlobalParams* pGParams, Unk_DrawRegParams* pParams);
    void Start();
    void Run();
    void Unregister(uint64_t index, Unk_PartInst* pInst);
    void Register(uint64_t index, Unk_PartInst* pInst);
    void Finish();
    void RegisterItem(Unk_PartDrawItem* pItem);

    GlobalParams*      m_gparams;    // +0x00 [N]
    Unk_DrawRegParams* m_pParams;    // +0x08
    void*              m_pDevice;    // +0x10
    void*              m_pArg;       // +0x18
    Unk_LevelSet*      m_pLevels;    // +0x20
    Unk_BitArray1024*  m_pMask;      // +0x28
    Unk_BitArray1024*  m_pMarkMask;  // +0x30
    Unk_PartInst**     m_ppInsts;    // +0x38
    bool               m_force;      // +0x40
    bool               m_useList2;   // +0x41
    uint16_t           m_frameId;    // +0x42
    uint32_t           pad_44;
    uint64_t           m_startTicks; // +0x48
};

void DrawRegJobEntryPoint(uint64_t arg);        // 0xc478d0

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

void CopyForRenderJobEntryPoint(uint64_t arg);  // 0xc48670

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

void DrawEnvJobEntryPoint(uint64_t arg);        // 0xc4e4e0

// Jobs of TUs not reconstructed yet: constructor and size only (sizes from the
// operator new calls in particle-setup.cpp).  [V]
class Unk_BakeFieldsJob                         // particle TU 1447 (no path)
{
public:
    Unk_BakeFieldsJob(GlobalParams* pGParams);  // 0xc3f310
    uint8_t m_data[0x8];
};
void BakeFieldsJobEntryPoint(uint64_t arg);     // 0xc3f410

class PreupdateJob                              // particle-preupdate.cpp (TU 1449)
{
public:
    PreupdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count);   // 0xc400e0
    uint8_t m_data[0x2a0];
};
void PreupdateJobEntryPoint(uint64_t arg);      // 0xc40cd0

class Unk_SortJob                               // particle TU 1453
{
public:
    Unk_SortJob(GlobalParams* pGParams, void* pParams);   // 0xc48a20
    uint8_t m_data[0x38];
};
void SortJobEntryPoint(uint64_t arg);           // 0xc49190

class CullJob                                   // particle-cull.cpp (TU 1454)
{
public:
    CullJob(GlobalParams* pGParams, Unk_SetupBlock* pBlocks, uint64_t count, uint32_t view);   // 0xc496d0
    uint8_t m_data[0x2340];
};
void CullJobEntryPoint(uint64_t arg);           // 0xc4a9b0

class UpdateJob                                 // particle-update.cpp (TU 1456)
{
public:
    UpdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count);   // 0xc4e870
    uint8_t m_data[0x1140];
};
void UpdateJobEntryPoint(uint64_t arg);         // 0xc4fd10

// ---------------------------------------------------------------------------
// Build stage (particle-build.cpp).
// ---------------------------------------------------------------------------
// Per-pass record of GlobalParams::m_pPassInfo (0x10 bytes).  [V]
struct Unk_PartPassInfo
{
    uint8_t pad_00[2];
    uint8_t m_flags;      // +0x02 0x4: alpha mask on for every item [I]
    uint8_t pad_03[0xd];
};

// Batch key of a sorted item: points at a flags byte (bit 3: alpha mask).  [V]
struct Unk_PartKeyFlags
{
    uint8_t m_flags;   // +0x00 bit 3: alpha mask ('alphaMask' in the assert text)
};
struct Unk_PartBatchKey
{
    Unk_PartKeyFlags* m_pFlags;   // +0x00
};

// Sorted draw item (0x20 bytes).  [V]
struct Unk_PartSortedItem
{
    uint8_t   pad_00[0xa];
    uint16_t  m_index;     // +0x0a 0x3ff: mesh item ('isMesh' in the assert text)
    uint8_t   field_0c;    // +0x0c batch key
    uint8_t   pad_0d;
    uint8_t   field_0e;    // +0x0e batch key (only zero / non-zero counts)
    uint8_t   pad_0f;
    Unk_PartBatchKey* m_pKey;   // +0x10 batch key
    uint64_t  field_18;
};

// Output of the sort stage for one view (GlobalParams+0xd0 + view * 0x128).  [V]
struct Unk_PartSortedRange
{
    Unk_PartSortedItem* m_pStart;   // +0x00 'pSortedInStart' [I]
    Unk_PartSortedItem* m_pEnd;     // +0x08 'pSortedInEnd' [I]
};
struct Unk_PartSortedOut
{
    Unk_PartSortedRange* m_pRange;    // +0x00
    uint32_t*            m_pStarts;   // +0x08 first item of each pass
    uint32_t*            m_pCounts;   // +0x10 items of each pass
};

// Buffer record read through Unk_EnvEntry::m_pBuffers by the build stage.  [V]
struct Unk_PartBuildBuffer
{
    uint32_t field_00;   // +0x00
    uint32_t pad_04;
    uint64_t field_08;   // +0x08
    uint32_t field_10;   // +0x10
};

// Draw output record of DrawStage (caller's).  [V]
struct Unk_PartDrawOut
{
    uint8_t  pad_00[0x18];
    uint32_t field_18;   // +0x18 Unk_PartBuildBuffer::field_00; cleared after the stage
    uint32_t pad_1c;
    uint64_t field_20;   // +0x20 Unk_PartBuildBuffer::field_08
    uint32_t field_28;   // +0x28 Unk_PartBuildBuffer::field_10
};

// 'bjparams' (assert text): input of a build job.  [V]
struct Unk_BuildJobParams
{
    uint32_t            m_pass;    // +0x00
    uint32_t            pad_04;
    Unk_PartSortedItem* pStart;    // +0x08 [N]
    Unk_PartSortedItem* pEnd;      // +0x10 [N]
    Unk_PartDrawOut*    m_pOut;    // +0x18
    void*               field_20;  // +0x20
    uint32_t            m_view;    // +0x28
};

// Build job (0x60 bytes, allocated by DrawStage and never freed).  Member names
// Construct, Run and DrawParticleBatch from assert text; the class name is UNRESOLVED.
class Unk_BuildJob
{
public:
    void                Construct(void* pArg, GlobalParams* pGParams, Unk_PartSortedOut* pSorted,
                                  Unk_BuildJobParams* pParams, void* pArg5, void* pArg6);
    void                Run();
    void                Finish();
    Unk_PartSortedItem* NextBatch(Unk_PartSortedItem* pItem);
    void                DrawParticleBatch(Unk_PartSortedItem* pItems, uint32_t count, Unk_PartBatchKey* pKey, bool flag0e,
                                          bool alphaMask);   // 0xc463b0 (not reconstructed)
    void                sub_0c46900(Unk_PartBatchKey* pKey, bool alphaMask);   // 0xc46900 mesh items (not reconstructed)

    GlobalParams*        m_gparams;     // +0x00 [N]
    void*                field_08;      // +0x08
    Unk_PartSortedOut*   field_10;      // +0x10
    Unk_PartPassInfo*    m_pPassInfo;   // +0x18
    Unk_BuildJobParams*  m_pParams;     // +0x20
    Unk_PartSortedItem*  m_pStart;      // +0x28
    Unk_PartSortedItem*  m_pEnd;        // +0x30
    Unk_PartDrawOut*     m_pOut;        // +0x38
    uint64_t             m_startTicks;  // +0x40
    uint32_t             m_count;       // +0x48 added to the stats; not written in this TU [I]
    uint32_t             pad_4c;
    void*                field_50;      // +0x50
    void*                field_58;      // +0x58
};

// The particle renderer object (particle-renderer.cpp, TU 1333) as seen by DrawStage.  [V]
struct Unk_PartDebugOptions
{
    uint8_t  pad_00[0x20];
    uint32_t m_onlyPass;   // +0x20 0xf: every pass [I]
};
class Unk_ParticleRenderer
{
public:
    void DrawStage(void* pArg1, Unk_PartDrawOut* pOut, void* pArg3, uint32_t view, uint32_t stage);   // 0xc45b30

    uint8_t               pad_000[0x10];
    GlobalParams*         m_gparams;     // +0x10 [N] ('m_gparams' assert in DrawPass)
    uint8_t               pad_018[0x58];
    uint8_t               field_70[0x40];   // +0x70 address passed to the build job
    uint8_t               field_b0[0x120];  // +0xb0 address passed to the build job
    Unk_PartDebugOptions* m_pOptions;    // +0x1d0
};

// TU 1 (no path): formats into a 0x40-byte buffer (vsnprintf).
void sub_0007af0(char* buf, const char* fmt, ...);   // 0x0007af0
// Names of the particle passes ('###### Particle Pass %s'), .data.rel.ro.
extern const char* const g_14f4210[];

#endif // UNK_PARTICLE_NGEN_H
