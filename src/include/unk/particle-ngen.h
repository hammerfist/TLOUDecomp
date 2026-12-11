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
    uint32_t field_24;        // +0x24 preupdate job: blocks (particle-preupdate.cpp 0xc40c9d) [V]
    uint32_t pad_28;
    uint32_t field_2c;        // +0x2c cull job: CullJob::field_2330 (0xc4a960)
    uint32_t field_30;        // +0x30 cull job: CullJob::field_2334 (0xc4a968)
    uint32_t field_34;        // +0x34 build items
    uint32_t field_38;        // +0x38
    uint32_t field_3c;        // +0x3c setup runs
    uint32_t field_40;        // +0x40 preupdate runs (particle-preupdate.cpp 0xc40cab) [V]
    uint32_t field_44;        // +0x44 update runs (particle-update.cpp 0xc4fce6)
    uint32_t field_48;        // +0x48
    uint32_t field_4c;        // +0x4c
    uint32_t field_50;        // +0x50
    uint32_t field_54;
    uint32_t field_58;        // +0x58
    uint32_t pad_5c;
    uint32_t field_60;        // +0x60 build runs
    uint32_t pad_64;
    float    field_68;        // +0x68 setup run time
    float    field_6c;        // +0x6c preupdate run time, microseconds (0xc40cb5) [V]
    float    field_70;        // +0x70 update run time, microseconds (particle-update.cpp 0xc4fcf0)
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
    uint8_t            field_08;      // +0x08 flags; read as one 8-byte word with +0x0e (particle-setup.cpp);
                                      //       bit 0 tested by PreupdateJob::sub_0c401b0 [V]
    uint8_t            field_09;      // +0x09 bit 5 cleared by sub_0c40ee0 [V]
    uint16_t           m_slot;        // +0x0a root-data slot
    uint16_t           m_numQwords;   // +0x0c payload in 16-byte units after the 0x30-byte header
    uint16_t           field_0e;      // +0x0e particle slots after the header (BuildInstances) [V]
    uint8_t            pad_10[0x4];
    uint16_t           field_14;      // +0x14 copied into the cull job's block record (CullJob::sub_0c4d3f0 0xc4d46c) [V]
    uint16_t           field_16;      // +0x16 sorted-item key; BuildInstances reads the low byte, the
                                      //       ribbon code the word (0xc5cd37, 0xc5d8c8) [V]
    uint8_t            pad_18[0x4];
    uint32_t           field_1c;      // +0x1c (sub_0c40ee0) [V]
    Unk_PartRootData*  m_pRootData;   // +0x20
    uint32_t           field_28;
    float              field_2c;      // +0x2c accumulated update time, microseconds (UpdateJob::sub_0c50600) [V]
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

struct Unk_PartDef;
class PreupdateJob                              // particle-preupdate.cpp (TU 1449)
{
public:
    PreupdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count);   // 0xc400e0
    void sub_0c40140();                          // 0xc40140 start
    void sub_0c401b0();                          // 0xc401b0 every block
    void sub_0c40210(Unk_PartBlock* pBlock);     // 0xc40210 one block (not reconstructed)
    void sub_0c40bb0();                          // 0xc40bb0 finish: stats
    void sub_0c44dd0(uint64_t key, const float* pA, const float* pB);   // 0xc44dd0 0x30-byte record

    // Layout from particle-preupdate.cpp (0x2a0 bytes, operator new in particle-setup.cpp).  [V]
    GlobalParams*   m_gparams;     // +0x000 [N]
    void*           m_pArg;        // +0x008 GlobalParams::field_60
    Unk_SetupBlock* m_pBlocks;     // +0x010
    uint64_t        m_numBlocks;   // +0x018 added to the stats (low 32 bits)
    uint64_t        pad_020;
    uint32_t        field_28;      // +0x028 (sub_0c40ee0)
    uint32_t        pad_02c;
    Unk_PartDef*    m_pDef;        // +0x030 field_20 read by sub_0c44dd0
    uint8_t         pad_038[0x10];
    uint64_t        m_startTicks;  // +0x048
    uint8_t         pad_050[0x8];
    uint32_t        m_flags;       // +0x058 or-ed into the job stats
    uint32_t        pad_05c;
    Unk_PartBlock*  field_60;      // +0x060 current block
    uint64_t        field_68;      // +0x068
    Unk_PartBlock*  field_70;      // +0x070 0x20000 bytes (start)
    char*           field_78;      // +0x078 0x8000-byte record buffer (start)
    uint64_t        field_80;      // +0x080 records used, bytes
    uint64_t        field_88;      // +0x088 record buffer size
    uint8_t         pad_090[0x14];
    uint16_t        field_a4;      // +0x0a4 nibble-swapped low word of the start ticks
    uint8_t         pad_0a6[0x1fa];
};

// Record appended by PreupdateJob::sub_0c44dd0 (type 5, 0x30 bytes).  [V]
struct Unk_PartVecRec
{
    uint16_t m_type  : 4;    // +0x00 5
    uint16_t m_slots : 12;   // +0x00 Unk_PartBlock::field_14
    uint16_t field_02;       // +0x02 Unk_PartBlock::m_slot
    uint32_t field_04;       // +0x04 Unk_PartDef::field_20
    uint64_t field_08;       // +0x08
    float    field_10[4];    // +0x10
    float    field_20[4];    // +0x20
};
// particle-preupdate.cpp (TU 1449): table entries (0x14f41e0 / 0x14f41f0 / 0x1555620).  [V]
void sub_0c40ee0(PreupdateJob* pJob, const Unk_PartBlock* pSrc, bool useJobKey);
void PreupdateJobEntryPoint(uint64_t arg);      // 0xc40cd0

class Unk_SortJob                               // particle TU 1453
{
public:
    Unk_SortJob(GlobalParams* pGParams, void* pParams);   // 0xc48a20
    uint8_t m_data[0x38];
};
void SortJobEntryPoint(uint64_t arg);           // 0xc49190

struct Unk_PartKeyFlags;
struct Unk_PartSortedItem;
struct Unk_PartInstance;
struct Unk_PartInstTemp;
struct Unk_PartQuadTemp;   // particle-make-quad.cpp
struct Unk_PartXform;      // particle-make-quad.cpp
struct Unk_PartView;       // CullJob::m_pCamPos
struct Unk_PartQuadBatch;  // particle-cull.cpp
struct Unk_PartBlockRec;   // particle-cull.cpp

// Particle slot of a block: 16-byte units after the 0x30-byte block header, the
// particle stride (in units) is CullJob::m_stride.  [V] (particle-make-instance.cpp)
struct Unk_Particle
{
    uint32_t m_birth;     // +0x00 frame of birth; age = CullJob::m_frame - m_birth [V]
    union {
        struct {
            uint8_t m_flags04;   // +0x04 bit 1: per-particle scale / alpha field present [I]
            uint8_t m_flags05;   // +0x05 bit 6: alive [I]
        };
        uint16_t m_flags;        // +0x04 the same flags as one word (particle-update.cpp 0xc50545, 0xc505f1) [V]
    };
    uint8_t  pad_06[0x2];
    uint16_t field_08;    // +0x08 compared with UpdateJob::m_arrays (0xc504d0) [V]
    uint8_t  pad_0a[0x6];
    float    m_data[4];   // +0x10 position (x, y, z) then the fields of Unk_PartLayout
};

// Field layout of a particle definition: float index into Unk_Particle::m_data, ~0 = none.  [V]
struct Unk_PartLayout
{
    uint8_t  pad_00[0x94];
    uint32_t m_lifespan;  // +0x94 ('lifespan' assert text)
    uint8_t  pad_98[0x4];
    uint32_t m_scale;     // +0x9c scale (mode 2) or alpha (mode 1)
};

// Particle definition (CullJob::m_pDef).  [V] (particle-make-instance.cpp)
struct Unk_PartDef
{
    uint8_t          pad_000[0x20];
    uint32_t         field_20;     // +0x20 copied into the cull job's block record (CullJob::sub_0c4d3f0 0xc4d47d) [V]
    uint8_t          pad_024[0x1c];
    uint64_t         m_flags;      // +0x40 bit 16: distance fade / cull
    uint8_t          field_48;     // +0x48 trail data offset in 16-byte units (BuildTrails 0xc5cc8d) [V]
    uint8_t          pad_049[0xb];
    float            field_54;     // +0x54 per-frame alpha change (UpdateJob::sub_0c50590) [V]
    uint8_t          m_fieldMode;  // +0x58 1: per-particle alpha, 2: per-particle scale [I]
    uint8_t          pad_059[0x27];
    float            field_80[4];  // +0x80 offset rotated into the parent particle's space; w = -1: none (0xc6016c) [V]
    uint8_t          pad_090[0x50];
    Unk_PartLayout*  m_pLayout;    // +0xe0
    uint8_t          pad_0e8[0x50];
    float            field_138;    // +0x138 ribbon u scale; 0: the trail length (CullJob::sub_0c5e5d0) [V]
    uint32_t         pad_13c;
    float            field_140;    // +0x140 tested with m_flags bit 3 (UpdateJob::sub_0c504b0) [V]
    uint8_t          pad_144[0xd];
    uint8_t          field_151;    // +0x151 copied to Unk_PartSortedItem::field_0d (CullJob::sub_0c4ae30) [V]
    uint8_t          field_152;    // +0x152 sort modes 2/3: Unk_PartSortedItem::field_08 (CullJob::sub_0c4ae30) [V]
    uint8_t          pad_153;
    float            m_fadeIn[2];  // +0x154 distance range: culled closer than [0], opaque from [1]
    float            m_fadeOut[2]; // +0x15c distance range: fades from [0], culled from [1]
    float            field_164;    // +0x164 facing fade: cosine range end (0xc604c3) [V]
    float            field_168;    // +0x168 facing fade: cosine range start (0xc60498) [V]
    float            field_16c;    // +0x16c quad pivot along the x axis (0xc60560) [V]
    float            field_170;    // +0x170 quad pivot along the y axis (0xc60568) [V]
    uint32_t         pad_174;
    float            field_178;    // +0x178 minimum screen size, 0 = none (0xc619e3) [V] [I] role
    float            field_17c;    // +0x17c maximum screen size, 0 = none (0xc619eb) [V] [I] role
    uint8_t          pad_180;
    uint8_t          field_181;    // +0x181 1: flipbook uv (sub_0c60b90) (0xc5f340) [V]
    uint16_t         field_182;    // +0x182 flipbook columns (low byte) and rows (high byte) (0xc60bc0) [V]
    uint8_t          pad_184[0x10];
    uint16_t         field_194;    // +0x194 index into UpdateJob::m_arrays, 0xffff = none (0xc504b4) [V]
    uint16_t         pad_196;
    uint16_t         field_198;    // +0x198 5: trail data 0x40 bytes further (BuildTrails 0xc5cc91) [V]
    uint8_t          pad_19a[0x1e];
    uint8_t          field_1b8;    // +0x1b8 CullJob::sub_0c4d7f0 selector of the child direction (0xc60071) [V]
    uint8_t          field_1b9;    // +0x1b9 bit 1: negate it; bit 0: keepA of sub_0c6e230 (0xc60093, 0xc6011a) [V]
    uint8_t          field_1ba;    // +0x1ba selector of the child up vector (0xc600c8) [V]
    uint8_t          field_1bb;    // +0x1bb bit 1: negate it (0xc600dd) [V]
};

// Field 'idx' of a particle, NULL when the layout has none (~0).  [V] (cmovne at
// 0xc5c7dd, 0xc50509, 0xc505c9)
static inline float* UnkP_Field(Unk_Particle* pPart, uint64_t idx)
{
    return idx != 0xffffffffu ? &pPart->m_data[idx] : NULL;
}

// Particle 'i' of a slot array: slots are 16-byte units (CullJob::m_stride units per
// particle), not sizeof(Unk_Particle).  [V] (shl 4 at 0xc5b6f3, 0xc5cc63, 0xc5d942)
static inline Unk_Particle* UnkP_At(Unk_Particle* pFirst, uint32_t i)
{
    return (Unk_Particle*)((char*)pFirst + (uint64_t)i * 16);
}

// Emitter seen by the cull job (CullJob::m_pEmitter).  [V]
struct Unk_PartEmitter
{
    uint32_t  field_00;
    uint16_t  m_flags;     // +0x04 bit 3: apply m_color and m_scale
    uint8_t   pad_06[0x1c];
    uint8_t   field_22;    // +0x22 added to Unk_PartBlock::field_16 when that is >= 0xe
    uint8_t   pad_23[0x5];
    void*     field_28;    // +0x28 copied to Unk_PartInstance::field_08
    uint8_t   pad_30[0x20];
    __m128    m_color;     // +0x50
    uint8_t   pad_60[0x1c];
    float     m_scale[3];  // +0x7c
};

// Instance entry of the cull job (0x10 bytes): sort key and the instance.  [V]
struct Unk_CullEntry
{
    union {
        int32_t m_key;     // +0x00 sort modes 2/3/5/6
        float   m_dist;    // +0x00 sort modes 1/4
    };
    uint32_t          pad_04;
    union {
        Unk_PartInstance* m_pInst;   // +0x08
        uint32_t          m_index;   // +0x08 ribbons: vertex index (BuildOneRibbonLink 0xc5d719)
    };
};

class CullJob                                   // particle-cull.cpp (TU 1454)
{
public:
    CullJob(GlobalParams* pGParams, Unk_SetupBlock* pBlocks, uint64_t count, uint32_t view);   // 0xc496d0

    // particle-make-instance.cpp (TU 1466).  Member functions INFERRED (this is the job).
    uint32_t BuildInstances(Unk_PartBlock* pBlock, uint32_t count);                     // 0xc5b680
    bool     sub_0c5c130(Unk_Particle* pPart);                                           // 0xc5c130
    void     InstStandardPos(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst);   // 0xc5c450
    void     sub_0c5c8b0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst);       // 0xc5c8b0
    void     sub_0c5c9e0(Unk_PartInstTemp* pTemp, Unk_PartInstance* pInst);                            // 0xc5c9e0

    // particle-cull.cpp (TU 1454, not reconstructed).
    Unk_PartSortedItem* sub_0c4ae30(void* pKey, uint16_t key0c, uint16_t index, const void* pSortKey, bool flag0e);   // 0xc4ae30 append a sorted item
    void                WriteOutput();                                                   // 0xc4c260
    void                sub_0c4c4d0();                                                   // 0xc4c4d0 reset the entry / item counts
    void                sub_0c4c810(Unk_PartInstTemp* pTemp, Unk_Particle* pPart);        // 0xc4c810 evaluate the particle fields
    Unk_PartInstance*   sub_0c4d930();                                                   // 0xc4d930 allocate an instance

    // particle-make-ribbon.cpp (TU 1467).  Member functions INFERRED (this is the job).
    uint32_t BuildTrails(Unk_PartBlock* pBlock, uint32_t count);                        // 0xc5cbe0
    bool     sub_0c5cd80(uint16_t key, Unk_Particle* pPart);                            // 0xc5cd80 (not reconstructed)
    bool     BuildOneRibbonLink(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, bool addEntry);   // 0xc5d500
    uint32_t sub_0c5d780(Unk_PartBlock* pBlock);                                         // 0xc5d780
    Unk_Vec4 sub_0c5d900(Unk_Particle* pParts, uint32_t numSlots, uint32_t* pEnd);       // 0xc5d900
    uint32_t sub_0c5d9d0(uint16_t key, Unk_Particle* pParts, uint32_t count);            // 0xc5d9d0 (not reconstructed)
    void     sub_0c5e0c0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert);     // 0xc5e0c0 (not reconstructed)
    void     sub_0c5e5d0(Unk_PartInstTemp* pTemp, char* pVert);                          // 0xc5e5d0
    void     sub_0c5e6d0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert);     // 0xc5e6d0 (not reconstructed)
    void     sub_0c5eaa0(Unk_PartInstTemp* pTemp, char* pVert);                          // 0xc5eaa0

    // particle-make-quad.cpp (TU 1468).  Member functions INFERRED (this is the job).
    uint32_t      sub_0c5ee80(Unk_PartBlock* pBlock, uint32_t count);                     // 0xc5ee80 quads of a block
    bool          BuildOneQuad(Unk_Particle* pPart);                                      // 0xc5f140
    uint32_t      BuildStateless(const Unk_PartXform* pParent, Unk_Particle* pPart, Unk_Particle* pTrail,
                                 uint32_t key);                                           // 0xc5f4e0 (not reconstructed)
    uint32_t      sub_0c5ff80(Unk_PartBlock* pBlock);                                     // 0xc5ff80 child emitters
    Unk_PartXform sub_0c60280(const Unk_PartDef* pDef, Unk_Particle* pPart);              // 0xc60280
    void          sub_0c603c0(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, char* pVert); // 0xc603c0 corner positions
    void          sub_0c60b90(Unk_PartQuadTemp* pTemp, char* pVert);                      // 0xc60b90 flipbook uv (not reconstructed)
    void          sub_0c61310(Unk_PartQuadTemp* pTemp, char* pVert);                      // 0xc61310 fixed uv
    void          sub_0c613a0(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, char* pVert); // 0xc613a0 colour
    void          sub_0c61660(Unk_PartQuadTemp* pTemp, char* pVert);                      // 0xc61660 other attributes
    void          sub_0c61960(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, float* pAxisX, float* pAxisY,
                              float* pNormal, float* pPos);                               // 0xc61960 quad frame
    void          sub_0c61d10(char* pVert, const float* pAxisX, const float* pNormal);   // 0xc61d10

    // particle-cull.cpp (TU 1454), used by the quad code.
    void          sub_0c4af40(uint32_t key, bool flag0e, bool same);                       // 0xc4af40 sort and append the entries
    void          sub_0c4c510(Unk_PartInstTemp* pTemp, Unk_Particle* pPart);              // 0xc4c510 fields of a parent particle [I]
    Unk_Vec4      sub_0c4d7f0(uint8_t which, const Unk_PartInstTemp* pTemp);              // 0xc4d7f0 direction selector

    // particle-cull.cpp (TU 1454), job flow.
    void          sub_0c497d0();                                                          // 0xc497d0 start: buffers
    void          sub_0c498e0();                                                          // 0xc498e0 run ('Run' assert __FUNCTION__; not reconstructed)
    void          sub_0c4a870();                                                          // 0xc4a870 finish: stats
    void          sub_0c4c1c0();                                                          // 0xc4c1c0 open a batch record
    Unk_PartBlockRec* sub_0c4d3f0();                                                      // 0xc4d3f0 new block record

    // View record behind m_pCamPos (see Unk_PartView).  INFERRED accessor.
    const Unk_PartView* View() const { return (const Unk_PartView*)m_pCamPos; }

    GlobalParams*      m_gparams;      // +0x0000 [N] (constructor assert)
    Unk_SetupBlock*    m_pBlocks;      // +0x0008 [V] constructor
    uint64_t           m_numBlocks;    // +0x0010 [V] constructor
    uint32_t           m_view;         // +0x0018 [V] constructor
    uint32_t           pad_001c;
    __m128*            m_pCamPos;      // +0x0020 [V] distance cull
    Unk_PartEmitter*   m_pEmitter;     // +0x0028 [V]
    uint32_t           m_frame;        // +0x0030 [V]
    uint32_t           pad_0034;
    Unk_PartDef*       m_pDef;         // +0x0038 [V]
    Unk_PartKeyFlags*  m_pKeyFlags;    // +0x0040 [V] copied to Unk_PartInstance::m_pKeyFlags
    uint8_t            m_sortMode;     // +0x0048 [V] 0..6
    uint8_t            pad_0049[0x7];
    Unk_PartDef*       field_50;       // +0x0050 [V] child definition, swapped into m_pDef (sub_0c5ff80)
    Unk_PartKeyFlags*  field_58;       // +0x0058 [V] child key flags, swapped into m_pKeyFlags (sub_0c5ff80)
    uint32_t           field_60;       // +0x0060 [V] copied to Unk_PartSortedItem::field_00 (sub_0c4ae30, read with +0x64 as one qword)
    uint16_t           field_64;       // +0x0064 [V] copied to Unk_PartSortedItem::field_08
    uint16_t           pad_0066;
    uint32_t           field_68;       // +0x0068 [V] sort modes 5 (inverted) / 6: Unk_PartSortedItem::field_04
    uint32_t           pad_006c;
    Unk_CullEntry      m_entries[0x200];  // +0x0070 [V]
    uint32_t           m_numEntries;   // +0x2070 [V]
    uint32_t           pad_2074;
    uint64_t           m_startTicks;   // +0x2078 [V] sub_0c497d0
    Unk_PartBlock*     field_2080;     // +0x2080 [V] block being culled (sub_0c49c50 0xc49d0b)
    uint32_t           m_stride;       // +0x2088 [V] particle stride in 16-byte units
    bool               field_208c;     // +0x208c [V] colour from alpha only
    bool               field_208d;     // +0x208d [V] constructor: pBlocks->m_same
    uint8_t            pad_208e[0x22];
    __m128             m_xform[4];     // +0x20b0 [V] particle space to world, rows
    uint8_t            pad_20f0[0x80];
    __m128             field_2170;     // +0x2170 [V] sub_0c4d7f0 selector 6
    __m128             field_2180;     // +0x2180 [V] selector 7
    __m128             field_2190;     // +0x2190 [V] selector 8
    uint8_t            pad_21a0[0x10];
    __m128             field_21b0;     // +0x21b0 [V] quad: facing fade (smoothstep), lane 0 read (sub_0c603c0, sub_0c613a0)
    __m128             field_21c0;     // +0x21c0 [V] ribbon: distance along the trail so far
    __m128             field_21d0;     // +0x21d0 [V] ribbon: trail length (splatted)
    char*              m_pVerts;       // +0x21e0 [V] ribbon vertex buffer
    uint64_t           m_vertLimit;    // +0x21e8 [V] bytes
    uint64_t           m_vertPos;      // +0x21f0 [V] bytes used
    uint16_t*          field_21f8;     // +0x21f8 [V] index buffer, 0x800 entries (sub_0c497d0; copied out by WriteOutput)
    uint64_t           field_2200;     // +0x2200 [V] index capacity; divided by Unk_PartKeyFlags::field_24 (sub_0c5ee80)
    uint64_t           field_2208;     // +0x2208 [V] indices used
    Unk_PartSortedItem* m_pItems;      // +0x2210 [V] sorted items, 0x200 (sub_0c4ae30)
    uint64_t           m_itemLimit;    // +0x2218 [V]
    uint64_t           m_numItems;     // +0x2220 [V]
    Unk_PartQuadBatch* field_2228;     // +0x2228 [V] current batch record (sub_0c4c1c0)
    Unk_PartQuadBatch** field_2230;    // +0x2230 [V] batch records of this output, 0x200
    uint32_t           field_2238;     // +0x2238 [V] batch records used
    uint32_t           pad_223c;
    uint8_t            field_2240[0x80];   // +0x2240 [V] cleared by sub_0c497d0
    __m128             field_22c0[4];  // +0x22c0 [V] identity rows (constructor) or the view frame (sub_0c498e0)
    uint8_t            field_2300_0 : 4;   // +0x2300 [V] bits 0..3: 3 (constructor)
    uint8_t            field_2300_4 : 4;
    uint8_t            pad_2301;
    uint8_t            field_2302;     // +0x2302 [V] 1 (constructor)
    uint8_t            pad_2303;
    uint16_t           field_2304;     // +0x2304 [V] 0
    uint16_t           pad_2306;
    float              field_2308;     // +0x2308 [V] 1.0
    uint16_t           field_230c;     // +0x230c [V] 0xffff
    uint8_t            field_230e;     // +0x230e [V] 1
    uint8_t            pad_230f[0x21];
    uint32_t           field_2330;     // +0x2330 [V] added to Unk_ParticleJobStats::field_2c
    uint32_t           field_2334;     // +0x2334 [V] added to Unk_ParticleJobStats::field_30
    uint32_t           m_flags;        // +0x2338 [V] bit 13: no key flags data (BuildInstances); bit 12 (quad / ribbon)
    uint32_t           pad_233c;
};
void CullJobEntryPoint(uint64_t arg);           // 0xc4a9b0

// Input of the update job (GlobalParams::field_60).  [V] (particle-update.cpp)
struct Unk_PartUpdateArrays
{
    uint16_t* m_pA;   // +0x00 indexed by Unk_PartDef::field_194
    uint16_t* m_pB;   // +0x08 limit of m_pA[i] - Unk_Particle::field_08
};
struct Unk_PartUpdateParams
{
    uint8_t              pad_00[0x38];
    Unk_PartUpdateArrays m_arrays;   // +0x38 copied to UpdateJob::m_arrays (0xc4e8f2)
};

// Particle update job (particle-update.cpp, TU 1456).  Name from the constructor's
// __FUNCTION__ ('UpdateJob'); m_gparams from the assert text.  0x1140 bytes
// (operator new in particle-setup.cpp).  [V]
class UpdateJob
{
public:
    UpdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count);   // 0xc4e870
    void sub_0c4e8d0();                          // 0xc4e8d0 start
    void sub_0c4e900();                          // 0xc4e900 update every block
    void sub_0c4e950(Unk_PartBlock* pBlock);     // 0xc4e950 update one block (not reconstructed)
    void sub_0c4fbf0();                          // 0xc4fbf0 finish: stats
    void sub_0c504b0(Unk_Particle* pPart);       // 0xc504b0
    void sub_0c50590(Unk_Particle* pPart);       // 0xc50590
    void sub_0c50600(Unk_PartBlock* pBlock);     // 0xc50600

    GlobalParams*         m_gparams;      // +0x0000 [N]
    Unk_PartUpdateParams* m_pParams;      // +0x0008 [V]
    Unk_SetupBlock*       m_pBlocks;      // +0x0010 [V]
    uint64_t              m_numBlocks;    // +0x0018 [V]
    uint64_t              pad_0020;
    Unk_PartRootData*     field_28;       // +0x0028 [V] 0xc4e9e9 the block's root data
    uint32_t              field_30;       // +0x0030 [V] 0xc4e9f1
    uint32_t              field_34;       // +0x0034 [V] 0xc4e9fe frames to advance [I]
    Unk_PartDef*          m_pDef;         // +0x0038 [V] Unk_PartBlock::field_00 of the current block
    Unk_PartUpdateArrays  m_arrays;       // +0x0040 [V]
    uint64_t              field_50;       // +0x0050 [V] 8 bytes at GlobalParams +0x310
    uint8_t               pad_0058[0x10c8];
    uint64_t              m_startTicks;   // +0x1120 [V]
    uint64_t              m_blockTicks;   // +0x1128 [V] start of the current block
    uint32_t              m_flags;        // +0x1130 [V] or-ed into the job stats
    uint8_t               pad_1134[0xc];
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
    uint8_t field_01;  // +0x01 bit 4: sets CullJob::m_flags bit 12 (BuildTrails) [V]
    uint8_t pad_02[0x1e];
    uint32_t field_20; // +0x20 vertices per quad item, 4 or 8 (particle-make-quad.cpp) [V]
    uint32_t field_24; // +0x24 divisor of CullJob::field_2200 (0xc5eec9) [V]
    uint32_t pad_28;
    uint32_t field_2c; // +0x2c ribbon vertex size in bytes (BuildOneRibbonLink) [V]
    uint8_t field_30;  // +0x30 quad vertex offset of the position, 0xff never tested (0xc60640) [V]
    uint8_t field_31;  // +0x31 ribbon vertex offset of the u coordinate, 0xff = none [V]
    uint8_t field_32;  // +0x32 quad vertex offset of 3 halves (normal), 0xff = none (0xc61d64) [V]
    uint8_t field_33;  // +0x33 quad vertex offset of 4 halves (x axis, 1), 0xff = none (0xc61ec5) [V]
    uint8_t field_34;  // +0x34 quad vertex offset of the colour (4 halves), 0xff = none (0xc613aa) [V]
    uint8_t field_35;  // +0x35 offset of 4 halves from Unk_PartInstTemp::field_64, 0xff = none [V]
    uint8_t field_36;  // +0x36 offset of Unk_PartInstTemp::field_74, 0xff = none [V]
    uint8_t field_37;  // +0x37 offset of Unk_PartInstTemp +0x84, 0xff = none [V]
    uint8_t pad_38;
    uint8_t field_39;  // +0x39 quad vertex offset of 3 halves (1 / axis lengths), 0xff = none (0xc606df) [V]
    uint8_t field_3a;  // +0x3a offset of the position, 0xff = none [V]
    uint8_t pad_3b[0xd];
    uint64_t field_48; // +0x48 0: CullJob::BuildInstances does nothing (particle-make-instance.cpp) [V]
};
struct Unk_PartBatchKey
{
    Unk_PartKeyFlags* m_pFlags;   // +0x00
};

// Sorted draw item (0x20 bytes).  [V]
struct Unk_PartSortedItem
{
    union {
        uint32_t field_00;   // +0x00 sort key: CullJob::field_60, 0x7149f2ca (modes 2/3) [V]
        float    field_00f;  // +0x00 mode 1: the distance [V]
    };
    union {
        uint32_t field_04;   // +0x04 modes 2/3/5/6 [V]
        float    field_04f;  // +0x04 mode 4: the distance [V]
    };
    uint16_t  field_08;    // +0x08 [V] (CullJob::sub_0c4ae30)
    uint16_t  m_index;     // +0x0a 0x3ff: mesh item ('isMesh' in the assert text)
    uint8_t   field_0c;    // +0x0c batch key
    uint8_t   field_0d;    // +0x0d Unk_PartDef::field_151; 0 in mode 1 [V]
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

// ---------------------------------------------------------------------------
// Instance building (particle-make-instance.cpp, TU 1466).
// ---------------------------------------------------------------------------
// Particle fields evaluated by CullJob::sub_0c4c810 (stack object, 0x98 bytes).  [V]
// The vectors are float triples (loaded lane by lane).
struct Unk_PartInstTemp
{
    int32_t  m_key;        // +0x00 sort key (age) [I]
    float    m_pos[3];     // +0x04
    float    field_10[3];  // +0x10
    float    m_scale[3];   // +0x1c
    float    m_axis[3];    // +0x28 rotation axis
    float    field_34[3];  // +0x34
    float    field_40[3];  // +0x40
    float    m_angle;      // +0x4c degrees
    float    field_50;     // +0x50
    float    m_color[4];   // +0x54
    float    field_64[4];  // +0x64
    float    field_74[4];  // +0x74
    float    field_84;     // +0x84
    float    field_88;     // +0x88
    uint32_t field_8c;     // +0x8c
    uint32_t field_90;     // +0x90
    float    m_dist;       // +0x94 distance to the camera
};

// Instance written by the cull job (0x90 bytes, CullJob::sub_0c4d930).  Seen by the
// build stage as Unk_PartBatchKey (first field).  [V]  Every vector is stored with
// vmovups (0xc5c83e..0xc5c889, 0xc5c9e5): float quadruples, not aligned __m128.
struct Unk_PartInstance
{
    Unk_PartKeyFlags* m_pKeyFlags;   // +0x00 CullJob::m_pKeyFlags
    void*             field_08;      // +0x08 Unk_PartEmitter::field_28
    float             m_pos[4];      // +0x10
    float             m_rot[4];      // +0x20 quaternion
    float             m_scale[4];    // +0x30
    float             m_color[4];    // +0x40
    float             field_50[4];   // +0x50 Unk_PartInstTemp::field_64
    float             field_60[4];   // +0x60 Unk_PartInstTemp::field_74
    float             m_time[4];     // +0x70 (age / lifespan, age, 0, 0)
    float             field_80[4];   // +0x80 position again
};

// ---------------------------------------------------------------------------
// Quad building (particle-make-quad.cpp, TU 1468).
// ---------------------------------------------------------------------------
// Unk_PartInstTemp plus the view depth of the particle (+0x98), as the quad code
// sees it: BuildOneQuad writes +0x98 after sub_0c4c810 (0xc5f332) and sub_0c61960
// reads it (0xc61a07).  The make-instance frames hold only 0x98 bytes, so the
// extension is a separate type here.  [V] offset, [I] shape.
struct Unk_PartQuadTemp : Unk_PartInstTemp
{
    float m_depth;   // +0x98
};

// Position (x, y, z, y) and rotation of a parent particle (0x20 bytes, returned by
// CullJob::sub_0c60280 through sret).  [V]
struct Unk_PartXform
{
    float m_pos[4];   // +0x00
    float m_rot[4];   // +0x10 quaternion
};

// Record behind CullJob::m_pCamPos.  [V] offsets: +0x00 camera position (distance
// cull), +0x10 five planes tested by sub_0c49560, +0x80 / +0x90 vectors of
// sub_0c4d7f0, column 3 of the matrix at +0xb0 (view depth, BuildOneQuad 0xc5f2ec),
// +0xf4 screen-size scale (sub_0c61960 0xc61a14).
struct Unk_PartView
{
    float m_pos[4];        // +0x00
    float m_planes[5][4];  // +0x10
    uint8_t pad_60[0x20];
    float field_80[4];     // +0x80
    float field_90[4];     // +0x90
    uint8_t pad_a0[0x10];
    float m_mat[4][4];     // +0xb0
    uint32_t pad_f0;
    float field_f4;        // +0xf4
    Unk_PartBlockBuffer* field_f8;    // +0xf8 sort buffer of WriteOutput ('pSortBuf') [V]
    Unk_PartBlockBuffer* field_100;   // +0x100 block records (CullJob::sub_0c4d3f0) [V]
    Unk_DynamicBuffer*   field_108;   // +0x108 vertex data (WriteOutput 'pVertexData') [V]
    Unk_DynamicBuffer*   field_110;   // +0x110 index data (WriteOutput 'pIndexData') [V]
};

// particle-cull.cpp (TU 1454): the sphere (xyz, radius w) is inside all five planes.  [V] 0xc49560
bool sub_0c49560(const float (*pPlanes)[4], const float* pSphere);
// particle-cull.cpp (TU 1454, no callers): the sphere is partly behind plane 4.  [V] 0xc49680
bool sub_0c49680(const float (*pPlanes)[4], const float* pSphere);

// Batch record of the cull output (0x20 bytes, 16-aligned allocation, CullJob::sub_0c4c1c0);
// WriteOutput stores the vertex and index starts.  [V]
struct Unk_PartQuadBatch
{
    Unk_PartKeyFlags* m_pKeyFlags;   // +0x00 CullJob::m_pKeyFlags
    void*             field_08;      // +0x08 Unk_PartEmitter::field_28
    uint32_t          field_10;      // +0x10 0
    uint32_t          field_14;      // +0x14 first vertex (WriteOutput 0xc4c49a)
    uint32_t          field_18;      // +0x18 first index (WriteOutput 0xc4c49d)
    uint32_t          field_1c;      // +0x1c ~0
};

// Block record written by CullJob::sub_0c4d3f0 (0x70 bytes from the view's record
// buffer, Unk_PartView +0x100).  [V]
struct Unk_PartBlockRec
{
    uint16_t m_type  : 4;    // +0x00 3
    uint16_t m_slots : 12;   // +0x00 Unk_PartBlock::field_14
    uint16_t field_02;       // +0x02 Unk_PartBlock::m_slot
    uint32_t field_04;       // +0x04 Unk_PartDef::field_20
    uint64_t field_08;       // +0x08 0
    uint8_t  pad_10[0x60];
};

struct Unk_Mat44;
// particle-cull.cpp (TU 1454, not reconstructed): orientation matrix of a particle.  [V] 0xc4d490
void sub_0c4d490(Unk_Mat44* pOut, CullJob* pJob, Unk_PartInstTemp* pTemp);

// ---------------------------------------------------------------------------
// Field node state (particle-node-state.cpp, TU 1464) and the evaluator it uses
// (particle-eval.cpp, TU 1332, not reconstructed).
// ---------------------------------------------------------------------------
// Field node of a particle definition: the parameters UpdateFieldState and
// sub_0c58b20 evaluate.  [V] offsets (0xc58b20, 0xc57d20); +0x50..+0x5c are read as a
// vector when m_mode != 0 and as four floats otherwise.
struct Unk_PartFieldNode
{
    uint32_t m_mode;          // +0x00 0 / non-zero selects the field set
    float    field_04;        // +0x04
    float    field_08;        // +0x08
    uint16_t field_0c;        // +0x0c first entry in Unk_PartSystemDef::field_c8
    uint16_t field_0e;        // +0x0e entries (sub_0b7e9f0)
    uint32_t pad_10;
    float    field_14;        // +0x14
    uint8_t  pad_18[0x8];
    float    field_20[4];     // +0x20
    float    field_30[4];     // +0x30
    float    field_40[4];     // +0x40
    float    field_50[4];     // +0x50
    float    field_60;        // +0x60
    float    field_64;        // +0x64
    float    field_68;        // +0x68
    float    field_6c;        // +0x6c
    float    field_70;        // +0x70
    float    field_74;        // +0x74
    float    field_78;        // +0x78
};

// Definition reached through Unk_PartEvalCtx +0x18.  [V] offsets (0xc57c74, 0xc58b36)
struct Unk_PartSystemDef
{
    uint8_t             pad_00[0x60];
    float               field_60;     // +0x60
    uint8_t             pad_64[0x3b];
    uint8_t             m_numNodes;   // +0x9f field nodes (sub_0c57c60)
    uint8_t             pad_a0[0x28];
    uint32_t*           field_c8;     // +0xc8 table for sub_0b7e9f0
    uint8_t             pad_d0[0x18];
    Unk_PartFieldNode*  field_e8;     // +0xe8 node of sub_0c58b20
    uint8_t             pad_f0[0x8];
    Unk_PartFieldNode** m_ppNodes;    // +0xf8 m_numNodes nodes
};

// Evaluation context (opaque except +0x18).  [V]
struct Unk_PartEvalCtx
{
    uint8_t            pad_00[0x18];
    Unk_PartSystemDef* m_pDef;        // +0x18
};

// Evaluated state of a field node (0x100 bytes, cleared by UpdateFieldState).  [V]
struct Unk_PartFieldState
{
    float   field_00[4];   // +0x00
    float   field_10[4];   // +0x10
    float   field_20[4];   // +0x20
    float   field_30[4];   // +0x30
    float   field_40;      // +0x40
    float   field_44;      // +0x44
    float   field_48;      // +0x48
    float   field_4c;      // +0x4c
    float   field_50;      // +0x50
    float   field_54;      // +0x54
    float   field_58;      // +0x58
    float   field_5c;      // +0x5c
    float   field_60;      // +0x60
    float   field_64;      // +0x64
    float   field_68;      // +0x68
    float   field_6c;      // +0x6c
    float   field_70;      // +0x70
    float   field_74;      // +0x74
    float   field_78;      // +0x78
    uint8_t pad_7c[0x84];
};

// particle-eval.cpp (TU 1332, not reconstructed).  [V] register use; roles INFERRED.
float    sub_0b7b4e0(Unk_PartEvalCtx* pCtx, float v);                    // 0xb7b4e0 evaluate a float
Unk_Vec4 sub_0b7b750(Unk_Vec4 v, Unk_PartEvalCtx* pCtx);                 // 0xb7b750 evaluate x, y, z (w = 0)
void     sub_0b7e9f0(Unk_PartFieldState* pState, const uint32_t* pEntries, Unk_PartEvalCtx* pCtx,
                     uint32_t count);                                    // 0xb7e9f0
// Six pointer arguments (abi); types and the bool return INFERRED.
bool     sub_0b7be10(void* a, void* b, void* c, void* d, void* e, void* f);   // 0xb7be10
bool     sub_0b7c580(void* a, void* b, void* c, void* d, void* e, void* f);   // 0xb7c580
// particle-preupdate.cpp (TU 1449): forwarders of the tables above.
bool     sub_0c45020(void* pObj, void* a, void* b, void* c, void* d);         // 0xc45020
bool     sub_0c45050(void* pObj, void* a, void* b, void* c, void* d);         // 0xc45050

// particle-node-state.cpp (TU 1464).
void     UpdateFieldState(Unk_PartFieldState* pState, const Unk_PartFieldNode* pNode,
                          Unk_PartEvalCtx* pCtx);                        // 0xc57cc0 (not reconstructed)
uint32_t sub_0c57c60(Unk_PartFieldState* pStates, void* pArg, Unk_PartEvalCtx* pCtx);   // 0xc57c60
void     sub_0c58b20(Unk_PartFieldState* pState, Unk_PartEvalCtx* pCtx);               // 0xc58b20

// Appended by o55-glib-1 (gamelib module-pool.cpp): particle-eval.cpp (TU 1332, not
// reconstructed).  [V 0xb7b480] rdi = particle definition (+0xa8/+0xb0 read), xmm0 in and out.
float    sub_0b7b480(const void* pDef, float t);                         // 0xb7b480

#endif // UNK_PARTICLE_NGEN_H
