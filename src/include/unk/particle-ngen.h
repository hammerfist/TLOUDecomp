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
    uint64_t pad_28;      // size 0x30: allocated with 0x30 bytes at 0xb83188 [V]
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
    bool     sub_0c5cd80(uint16_t key, Unk_Particle* pPart);                            // 0xc5cd80 (render-50)
    bool     BuildOneRibbonLink(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, bool addEntry);   // 0xc5d500
    uint32_t sub_0c5d780(Unk_PartBlock* pBlock);                                         // 0xc5d780
    Unk_Vec4 sub_0c5d900(Unk_Particle* pParts, uint32_t numSlots, uint32_t* pEnd);       // 0xc5d900
    uint32_t sub_0c5d9d0(uint16_t key, Unk_Particle* pParts, uint32_t count);            // 0xc5d9d0 (render-50)
    void     sub_0c5e0c0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert);     // 0xc5e0c0 (not reconstructed)
    void     sub_0c5e5d0(Unk_PartInstTemp* pTemp, char* pVert);                          // 0xc5e5d0
    void     sub_0c5e6d0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert);     // 0xc5e6d0 (not reconstructed)
    void     sub_0c5eaa0(Unk_PartInstTemp* pTemp, char* pVert);                          // 0xc5eaa0

    // particle-make-quad.cpp (TU 1468).  Member functions INFERRED (this is the job).
    uint32_t      sub_0c5ee80(Unk_PartBlock* pBlock, uint32_t count);                     // 0xc5ee80 quads of a block
    bool          BuildOneQuad(Unk_Particle* pPart);                                      // 0xc5f140
    uint32_t      BuildStateless(const Unk_PartXform* pParent, Unk_Particle* pPart, Unk_Particle* pTrail,
                                 uint32_t key);                                           // 0xc5f4e0 (render-50)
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
    void sub_0c4e950(Unk_PartBlock* pBlock);     // 0xc4e950 update one block (render-50)
    void sub_0c4fbf0();                          // 0xc4fbf0 finish: stats
    void sub_0c4fee0(Unk_Particle* pPart);       // 0xc4fee0 trail update (render-50)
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
    uint64_t              pad_0058;
    uint8_t               field_0060[0x1000]; // +0x0060 [V 0xc4ec06] 16 Unk_PartFieldState (0x100 each) filled by
                                            // sub_0c57c60 in sub_0c4e950 (render-50)
    float                 field_1060[4][4]; // +0x1060 [V 0xc4eb7f] locator rows of the block (sub_0c4e950, render-50)
    float                 field_10a0[4][4]; // +0x10a0 [V 0xc4eeb2] inverse of field_1060 (render-50)
    float                 field_10e0[4][4]; // +0x10e0 [V 0xc4ff54] rows applied to the particle position
                                            // (x, y, z rows, then the translation) by sub_0c4fee0 (render-50)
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
    uint8_t pad_02[6];
    const void* field_08; // +0x08 object whose +0x18 is the name printed by the build stage ("Sprite %s", "Mesh %s") [V 0xc463ef, 0xc46942] (render-50)
    uint8_t pad_10[0x10];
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
                       //       mesh items: the Unk_NgenMesh drawn by Unk_BuildJob::sub_0c46900 [V 0xc46946] (render-50)
    // render-50 (particle-build.cpp DrawParticleBatch 0xc463b0) [V]:
    struct Unk_NgenMaterial* field_50;  // +0x50 material; its pool +0x20 becomes constant-buffer view 2
    struct Unk_NgenMatParam* field_58;  // +0x58 pass drawn (passes other than 0xb / 0xd)
    struct Unk_NgenMatParam* field_60;  // +0x60 pass drawn in passes 0xb and 0xd
    void*    field_68; // +0x68 vertex-stream layout (with field_58)
    void*    field_70; // +0x70 vertex-stream layout (with field_60)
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
                                          bool alphaMask);   // 0xc463b0 (render-50)
    void                sub_0c46900(Unk_PartBatchKey* pKey, bool alphaMask);   // 0xc46900 mesh items (render-50)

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

// ---------------------------------------------------------------------------
// render-27: curve tables of particle-eval.cpp (TU 1332).  [V] offsets from 0xb7b110,
// 0xb7b480, 0xb7b4e0, 0xb7b840, 0xb7ba70, 0xb7bd50; roles INFERRED.
// ---------------------------------------------------------------------------
// Key of a keyed curve (16 bytes): value from m_v0 to m_v1 over [m_t0, m_t1).
struct Unk_PartCurveKey
{
    float m_v0;   // +0x00
    float m_v1;   // +0x04 (the last key's m_v1 is the value past the end)
    float m_t0;   // +0x08
    float m_t1;   // +0x0c
};
// Keyed-curve entry (4 bytes): m_hdr bits 0..12 first key, bits 13..15 interpolation
// (0 step, 2 square, 3 inverse square, 4 cosine, others linear).
struct Unk_PartCurveEntry
{
    uint8_t  m_param;   // +0x00 parameter that replaces t (0xff: none)
    uint8_t  m_count;   // +0x01 keys
    uint16_t m_hdr;     // +0x02
};
// Spline record (0x60 bytes): four cubic segments, one per lane.
struct Unk_PartSplineRec
{
    float m_start[4];   // +0x00
    float m_end[4];     // +0x10
    float m_c3[4];      // +0x20
    float m_c2[4];      // +0x30
    float m_c1[4];      // +0x40
    float m_c0[4];      // +0x50
};
struct Unk_PartSplineEntry
{
    uint16_t m_count;   // +0x00 records
    uint16_t m_first;   // +0x02 first record
};
// The four table pointers at Unk_PartSystemDef +0xa8..+0xc7 (inside that declaration's
// pad_a0; proposal: move them there).
struct Unk_PartCurveTables
{
    const Unk_PartSplineEntry* m_pSplines;      // +0xa8
    const Unk_PartSplineRec*   m_pSplineRecs;   // +0xb0
    const Unk_PartCurveEntry*  m_pCurves;       // +0xb8
    const Unk_PartCurveKey*    m_pKeys;         // +0xc0
};
static inline const Unk_PartCurveTables* UnkP_CurveTables(const Unk_PartSystemDef* pDef)
{
    return (const Unk_PartCurveTables*)((const char*)pDef + 0xa8);
}
// Operand of sub_0b7bd50: kind (low byte of the word at +4) and a base index.
struct Unk_PartEvalOperand
{
    float   m_value;   // +0x00 constant, or index
    uint8_t m_kind;    // +0x04 1..7
    uint8_t m_base;    // +0x05 added to the curve index (kind 3)
};

float  sub_0b7b110(const Unk_PartSplineEntry* pEntry, const Unk_PartSplineRec* pRecs, float t);   // 0xb7b110
__m128 sub_0b7b480(const Unk_PartSystemDef* pDef, float v);                                   // 0xb7b480 splatted
float  sub_0b7b840(const Unk_PartCurveEntry* pEntry, const Unk_PartCurveKey* pKeys, const float* pParams,
                   float t);                                                                  // 0xb7b840
float  sub_0b7ba70(const Unk_PartCurveEntry* pEntry, const Unk_PartCurveKey* pKeys, const float* pParams,
                   float t);                                                                  // 0xb7ba70
float  sub_0b7bd50(const Unk_PartSystemDef* pDef, const Unk_PartEvalOperand* pOp, const float* pParams,
                   float t0, float t1);                                                       // 0xb7bd50

// render-27: particle-cull.cpp (TU 1454).  Free functions with the job as first argument
// (the CullJob class declares no such members).  [V] register use.
Unk_Vec4 sub_0c4ced0(CullJob* pJob, Unk_Particle* pPart);       // 0xc4ced0 culling sphere (xyz, radius w) [I] (not reconstructed)
uint32_t sub_0c4ac30(CullJob* pJob, Unk_PartBlock* pBlock);     // 0xc4ac30 sphere cull of a block's particles

// ---------------------------------------------------------------------------
// render-24: particle-engine.cpp (TU 1334).  Offsets [V] from that TU's code; roles [I]
// unless stated.  The engine object is reached only through these functions (its
// owner in gamelib, 0x8c5200 .. 0x8cffe0, is not reconstructed).
// ---------------------------------------------------------------------------
struct Unk_JobArray;

// Settings record of the engine (Unk_PartEngine::m_pSettings); each flag becomes a
// bit of the GlobalParams word at +0x04 (sub_0b83be0).  [V] offsets.
struct Unk_PartEngineSettings
{
    uint8_t  pad_00[0x12];
    bool     field_12;    // +0x12 flag 0x4
    bool     field_13;    // +0x13 flag 0x8 (read with +0x12 as one word)
    bool     field_14;    // +0x14 flag 0x1000
    uint8_t  pad_15[0xf];
    bool     field_24;    // +0x24 enables the field_30 test
    uint8_t  pad_25[0xb];
    uint32_t field_30;    // +0x30 1: flag 0x100, 2: flag 0x200
    uint8_t  pad_34[0x1c];
    uint32_t field_50;    // +0x50 copied to GlobalParams+0x320
    bool     field_54;    // +0x54 flag 0x10
    uint8_t  pad_55;
    bool     field_56;    // +0x56 flag 0x2
    uint8_t  pad_57;
    bool     field_58;    // +0x58 flag 0x20
    uint8_t  pad_59[0x3];
    bool     field_5c;    // +0x5c flag 0x800
};

// Per-frame input of sub_0b84500 / sub_0b83be0; the +0x198 .. +0x1b8 fields are
// written back.  [V] offsets.
struct Unk_PartFrameParams
{
    int64_t               m_frame;        // +0x00 copied to GlobalParams+0x08; compared signed (sub_0b846d0)
    bool                  field_08;       // +0x08 swap the block buffers and kick the game update job
    bool                  field_09;       // +0x09 Unk_CopyForRenderParams::m_copyBlocks
    uint8_t               pad_0a[0x18e];
    Unk_PartRootData**    m_ppRootData;   // +0x198 out: 0x2000-byte root-data slot table
    uint32_t              m_numFields;    // +0x1a0 out
    uint32_t              pad_1a4;
    Unk_PartGlobalField*  m_pDstFields;   // +0x1a8 out
    GlobalParams*         m_gparams;      // +0x1b0 out
    Unk_PartBlockBuffer*  m_pDstBlocks;   // +0x1b8 out
    Unk_ParticleJobStats* m_pStats;       // +0x1c0 in: GlobalParams::m_pStats
};

// GlobalParams::field_60 is Unk_PartUpdateParams (above, 0x50 bytes allocated by
// sub_0b83be0), whose padding holds: +0x00 one 16-byte vector per view (+0x230 of the
// view object), +0x20 Unk_PartEngine::m_pBlocks, +0x28 m_pBuffer60, +0x30
// &Unk_PartEngine::field_40; m_arrays = {m_p30, LookupPointer(0x11d136f7)}.  [V]

// The engine (size 0x2898 or more: +0x2890 is the last field touched).  [V] offsets.
struct Unk_PartEngine
{
    Unk_JobHandle*         m_pCounter;      // +0x00 sub_0c6a5e0(.., 1); job-table argument 14
    bool                   m_running;       // +0x08 set by sub_0b84500, cleared after sub_0b84760
    uint8_t                pad_09[7];
    Unk_PartBlockBuffer*   m_pPrevBlocks;   // +0x10 last frame's blocks (setup job 0 input)
    Unk_PartBlockBuffer*   m_pBlocks;       // +0x18 this frame's blocks (SpawnEffect)
    char*                  m_pBlockData[2]; // +0x20 two 1 MB buffers, swapped by sub_0b84500
    void*                  m_p30;           // +0x30 0x80 bytes (Unk_PartUpdateArrays::m_pA)
    uint64_t               field_38;        // not set by the constructor
    int64_t                field_40;        // +0x40 stored with xchg
    uint64_t               field_48;
    uint64_t               field_50;        // +0x50
    uint64_t               field_58;
    Unk_PartBlockBuffer*   m_pBuffer60;     // +0x60 over m_p68
    char*                  m_p68;           // +0x68 0x8000 bytes
    GlobalParams*          m_gparams;       // +0x70 built by sub_0b83be0 every frame
    uint64_t               field_78;
    uint8_t                m_80[0x800];     // +0x80 passed to sub_0c3f700 / sub_0c3f950
    uint8_t                m_880[0x2000];   // +0x880 idem
    uint32_t               m_numFields;     // +0x2880 Unk_CopyForRenderParams::m_numFields
    uint32_t               m_count2884;     // +0x2884 GlobalParams+0x308; 0x100 bytes each
    Unk_PartGlobalField*   m_pFields;       // +0x2888 Unk_CopyForRenderParams::m_pSrcFields
    Unk_PartEngineSettings* m_pSettings;    // +0x2890 constructor argument
};

// Iterator state of sub_0b84a40 (0x18 bytes).  [V]
struct Unk_PartBlockRange
{
    char* m_pBegin;   // +0x00
    char* m_pCur;     // +0x08
    char* m_pEnd;     // +0x10 data + used
};

// Particle iterator of a block (sub_0b84a60, 0x20 bytes).  [V]
struct Unk_PartSlotIter
{
    uint64_t m_stride;   // +0x00 particle size in 16-byte units
    char*    m_pCur;     // +0x08 first particle
    char*    m_pFirst;   // +0x10 first particle
    char*    m_pEnd;     // +0x18 after Unk_PartBlock::field_0e slots
};

void           sub_0b830e0(Unk_PartEngine* pEngine, Unk_PartEngineSettings* pSettings);   // 0xb830e0 construct
void           sub_0b83150(Unk_PartEngine* pEngine);   // 0xb83150 allocate the buffers
void           sub_0b83350(Unk_PartEngine* pEngine);   // 0xb83350 free them
void           sub_0b83500(Unk_PartEngine* pEngine);   // 0xb83500 empty the block buffers
Unk_PartBlock* SpawnEffect(Unk_PartEngine* pEngine, const Unk_PartDef* pDef, uint16_t slot,
                           Unk_ParticleInst* pInst, uint16_t* pSeed);   // 0xb83520 [N]
GlobalParams*  sub_0b83be0(Unk_PartEngine* pEngine, uint64_t numViews, void* const* ppViews,
                           Unk_PartFrameParams* pFrame, Unk_PartRootCopyList* pRootCopies);   // 0xb83be0
void           KickGameUpdateJob(Unk_PartEngine* pEngine);   // 0xb842d0 [N]
void           sub_0b84460(Unk_PartEngine* pEngine);   // 0xb84460 run copy-for-render without the game update
void           sub_0b84500(Unk_PartEngine* pEngine, Unk_PartFrameParams* pFrame, Unk_PartRootCopyList* pRootCopies,
                           uint64_t numViews, void* const* ppViews);   // 0xb84500 frame start
void           sub_0b846d0(Unk_PartEngine* pEngine, int64_t frame);   // 0xb846d0 wait for a frame
bool           sub_0b84730(Unk_PartEngine* pEngine, int64_t frame);   // 0xb84730
void           sub_0b84760(Unk_PartEngine* pEngine);   // 0xb84760 'AssertJobsNotRunning' [N] (__FUNCTION__)
void           sub_0b849a0(Unk_PartEngine* pEngine, uint32_t numFields, uint32_t count2884,
                           Unk_PartGlobalField* pFields);   // 0xb849a0
void           sub_0b84a40(Unk_PartBlockRange* pOut, const Unk_PartBlockBuffer* pBuffer);   // 0xb84a40
void           sub_0b84a60(Unk_PartSlotIter* pOut, Unk_PartBlock* pBlock);   // 0xb84a60

// TU 1448 (no path), not reconstructed.
void sub_0c3f700(void* p80, void* p880);   // 0xc3f700
void sub_0c3f950(void* p80, void* p880);   // 0xc3f950 stores both pointers in .bss (0x1aa06e0 / 0x1aa06e8)

// ---------------------------------------------------------------------------
// render-32: particle-node-state.cpp (TU 1464) additions.  [V] offsets from 0xc58e00 and
// 0xc59390; roles INFERRED.
// ---------------------------------------------------------------------------
// Complete view of the evaluation context (Unk_PartEvalCtx declares only +0x18).
// Both builders in TU 1464 write +0x00..+0x20.  [V]
struct Unk_PartEvalCtxView
{
    float              m_t0;      // +0x00 (frame - start frame) / 300
    float              m_t1;      // +0x04 bits 36..47 of the instance word +0x18, / 300
    float              m_t2;      // +0x08 written 0
    uint32_t           pad_0c;
    Unk_ParticleInst*  m_pInst;   // +0x10
    Unk_PartSystemDef* m_pDef;    // +0x18
    uint16_t           m_seed;    // +0x20
};
// Instance and definition fields read by TU 1464 that the shared declarations pad.  [V]
static inline uint32_t UnkP_InstStartFrame(const Unk_ParticleInst* p)   // +0x14 (0xc593a5)
{
    return *(const uint32_t*)((const char*)p + 0x14);
}
static inline uint64_t UnkP_InstFrameWord(const Unk_ParticleInst* p)    // +0x18 low 32 bits: frame (0xc5939e)
{
    return *(const uint64_t*)((const char*)p + 0x18);
}
static inline const float* UnkP_InstScale(const Unk_ParticleInst* p)    // +0x70..+0x78, used with m_flags & 8 (0xc590c3)
{
    return (const float*)((const char*)p + 0x70);
}
static inline const Locator* UnkP_InstParentLoc(const Unk_ParticleInst* p)   // +0x110, used with m_flags & 0x800 (0xc58f29)
{
    return (const Locator*)((const char*)p + 0x110);
}
static inline uint8_t UnkP_DefSpaceMode(const Unk_PartSystemDef* p)    // +0x4d 1 parent space, 2 world (0xc58e8e)
{
    return *((const uint8_t*)p + 0x4d);
}
// Record passed to sub_0c58e00 (type UNRESOLVED; no caller found).  [V] 0xc58e41..0xc58f5b
struct Unk_PartNodeRec
{
    uint32_t m_startFrame;   // +0x00
    uint8_t  pad_04[0xc];
    float    m_offset[4];    // +0x10 rotated by the space rotation, added to its position
    uint8_t  pad_20[0x18];
    uint16_t m_seed;         // +0x38
    uint8_t  pad_3a[0x6];
    float    m_rot[4];       // +0x40 quaternion multiplied onto the space rotation
};
// render-32: the field node as UpdateFieldState (0xc57cc0) reads it.  Its layout differs
// from Unk_PartFieldNode (the sub_0c58b20 view of the definition's own node +0xe8);
// whether both are one type is UNRESOLVED.  [V] 0xc57d20..0xc57fdf, 0xc58359, 0xc5876f
struct Unk_PartFieldNodeU
{
    uint32_t m_type;      // +0x00 2..8 (two jump tables)
    uint8_t  field_04;    // +0x04 -> state +0x94
    uint8_t  field_05;    // +0x05 -> state +0x90
    uint8_t  field_06;    // +0x06 -> state +0x9e
    uint8_t  m_dirSpace;  // +0x07 1 parent rotation, 2 world rotation, 3 local x world, else identity
    float    field_08;    // +0x08
    float    field_0c;    // +0x0c
    float    field_10;    // +0x10
    uint16_t field_14;    // +0x14 first entry in Unk_PartSystemDef::field_c8
    uint16_t field_16;    // +0x16 entries (sub_0b7e9f0)
    uint8_t  pad_18[0x8];
    float    field_20[4]; // +0x20 position
    float    field_30[4]; // +0x30 Euler angles
    float    field_40[4]; // +0x40 scale
    float    field_50[4]; // +0x50 vector, or a float (types 5 and 8)
    float    field_60[6]; // +0x60 vector (type 8), floats (types 4, 7) or a byte (type 7)
};

struct Unk_Mat44;
void sub_0c58e00(Unk_Mat44* pOut, Unk_Vec4* pVec20, Unk_Vec4* pDir, Unk_PartSystemDef* pDef,
                 const Unk_PartNodeRec* pRec, Unk_ParticleInst* pInst);           // 0xc58e00
void sub_0c59390(Unk_Mat44* pOut, Unk_PartSystemDef* pDef, const Unk_PartFieldNode* pNode,
                 Unk_ParticleInst* pInst, uint16_t seed);                        // 0xc59390

// render-43: TU 1469 (no path, not reconstructed) 0xc62260, called by the block cull of
// particle-cull.cpp (0xc4a687) for definition flag 8; returns the built count.  [V] rdi job,
// rsi block, eax.
uint32_t sub_0c62260(CullJob* pJob, Unk_PartBlock* pBlock);

// ---- render-50 ----
// Trail history of a particle with trail data (Unk_PartDef::m_flags bit 3): a ring of
// m_capacity positions at the particle's slot + (((m_flags >> 14) & 0x40) +
// (field_198 == 5 ? 0x40 : 0)) / 16 + field_48 units.  Written by UpdateJob::sub_0c4fee0;
// CullJob::BuildTrails reads field_10 (as Unk_Particle::m_data[0]).  [V 0xc4fee0..0xc504a4]
struct Unk_PartTrail
{
    uint32_t m_capacity;      // +0x00 positions in the ring (>= 3 for the direction test)
    float    field_04;        // +0x04 length limit (shrinks with Unk_PartDef::field_140); 0: field_10
    float    field_08;        // +0x08 minimum distance between stored positions
    float    field_0c;        // +0x0c > -1: cosine limit of the direction change for a new position
    float    field_10;        // +0x10 trail length after the last cut
    uint32_t m_head;          // +0x14 newest position
    uint32_t m_tail;          // +0x18 oldest position kept
    uint32_t field_1c;        // +0x1c last position visited by the length cut
    float    field_20[4];     // +0x20 direction of the last stored segment
    float    m_points[1][4];  // +0x30 m_capacity positions
};
// TU 1465 (no path, not reconstructed); its only caller is UpdateJob::sub_0c4e950.  [V] rdi, rsi;
// the return value is unused.
void sub_0c59710(UpdateJob* pJob, Unk_PartBlock* pBlock);   // 0xc59710
// ---- end render-50 ----


// ---------------------------------------------------------------------------
// render-45: particle-eval.cpp (TU 1332), the last four functions.  [V] register use;
// types INFERRED.  sub_0b7be10 / sub_0b7c580 keep the void* declarations above (their
// arguments are: particle, field node, field state, Unk_PartEvalCtxView, Locator, row
// matrix).
// ---------------------------------------------------------------------------
// [N] __FUNCTION__ of the 'lifespanOffset >= 0' assert.  Callers: BuildStateless 0xc5f902,
// particle-update.cpp sub_0c4e950 0xc4f168.  The position of writeMask (xmm0) among the
// integer arguments is UNRESOLVED.
void RunParticleScript(Unk_Particle* const* ppParts, const uint32_t* pCode, uint32_t count,
                       const Unk_PartDef* pDef, Unk_ParticleInst* pInst, uint32_t frame,
                       __m128i writeMask, uint32_t arg7);                       // 0xb7d9b0
// Child locator (caller gamelib particle.cpp sub_08c8630); the three vectors by value.
Locator  sub_0b7eec0(const Unk_PartDef* pDef, Unk_ParticleInst* pInst, const Unk_Particle* pPart,
                     Unk_Vec4 pos, Unk_Vec4 v, Unk_Vec4 w);                     // 0xb7eec0

// ---- render-41: gamelib particle.cpp (TU 914) ----
// The particle manager g_16970f0 (other headers declare it as a byte array: unk/game-object.h,
// unk/render.h).  Offsets [V] from TU 914's code and its static initialiser 0x8d06e0; roles
// [I] unless marked.  Only the fields the reconstructed functions use are named.
struct Unk_PartRenderInput;   // unk/render.h (input block of UpdateRender)
struct Unk_ParticleRef;       // unk/game-object.h
// Field record of the manager (0x20 bytes), filled by SpawnFields.  The same record as
// Unk_PartGlobalField of particle-copy-for-render.cpp (file-local there; m_slot +0x02 and
// m_pRootData +0x10 agree).  Names m_pRootData and m_size [N assert
// 'field.m_pRootData->m_size <= ParticleRootData::kMaxSize'].
// Ray-cast request (0x60 bytes) of the manager's double buffer +0xe20 (KickRaycasts).  [V]
struct Unk_PartRayCast
{
    __m128   m_pos;      // +0x00 'ct.pos' [N assert text]
    __m128   m_vel;      // +0x10 'ct.vel' [N assert text]
    uint8_t  pad_20[0x18];
    uint32_t m_mask;     // +0x38 sub_0936310 filter arguments
    uint32_t m_layers;   // +0x3c
    uint8_t  pad_40[0x20];
};

struct Unk_PartRootDataHdr
{
    uint32_t field_00;
    uint8_t  field_04;       // +0x04 bits 0-1: the field ends (sub_08c7000)
    uint8_t  pad_05;
    uint16_t m_size;         // +0x06 [N] at most kMaxSize (0x400)
    uint8_t  pad_08[0xc];
    uint32_t field_14;       // +0x14 clock ticks (1/300 s): start
    uint32_t field_18;       // +0x18 clock ticks: now (age = field_18 - field_14)
    uint8_t  pad_1c[0x2c];
    int64_t  field_48;       // +0x48 frame number (sub_08c78f0)
};
struct Unk_PartFieldRec
{
    uint16_t             field_00;     // +0x00 0
    uint16_t             m_slot;       // +0x02 root-data slot
    uint32_t             field_04;     // +0x04 Unk_PartDef::field_20
    Unk_PartDef*         m_pDef;       // +0x08
    Unk_PartRootDataHdr* m_pRootData;  // +0x10 [N]
    uint16_t             m_seed;       // +0x18 the definition's seed (+0x4a), else the manager's
    uint8_t              pad_1a[6];
};
struct Unk_ParticleMgr
{
    Unk_PartEngine*        m_pEngine;      // +0x000 sub_0b846d0 / sub_0b84730 / SpawnEffect
    Unk_ParticleRenderer*  m_pRenderer;    // +0x008 UpdateRender / DrawSetup / DrawPass
    volatile int64_t       m_lock;         // +0x010 reader count, bit 63 writer (cleared with xchg)
    uint8_t                pad_018[8];
    Unk_JobHandle*         m_pGameJob;     // +0x020 waited on before the engine frame wait
    uint64_t               field_28;       // +0x028 returned by sub_08cd070
    Unk_JobHandle*         m_pCounter30;   // +0x030 decremented by sub_08cd550; sub_08c35a0 arg 4
    void*                  field_38;       // +0x038 its int +0x1c > 0 gates the tracker sweep (sub_08ca820)
    uint8_t                pad_040[8];
    uint8_t                m_modules[0x960];   // +0x048 constructed by sub_08c1dd0; sub_08c35a0, sub_08c2f90, sub_08c4120
    uint8_t                m_rootData[0x10];   // +0x9a8 Unk_ParticleRootData (particle-root-data.cpp, class local
                                               //        there): GetRootData, GetIndex (sub_0b7adb0), GetRecord (sub_0b7ad50)
    uint8_t                m_levels[0x90];     // +0x9b8 Unk_LevelSet (unk/ndlib-util.h; sub_0bef070 / sub_0bef090)
    Unk_PartFieldRec*      m_pFields;      // +0xa48 64 records (SpawnFields)
    uint32_t               m_numFields;    // +0xa50
    uint8_t                pad_a54[0xc];
    volatile int64_t       m_spawnLock;    // +0xa60 spin lock of SpawnGroup (0 free, -1 held)
    uint8_t                pad_a68[8];
    uint64_t               field_a70;      // +0xa70 0 at setup (sub_08c5050)
    uint8_t                pad_a78[8];
    uint64_t               m_maskA80[16];  // +0xa80 bit per root-data slot, set by sub_08cd700
    uint64_t               m_slotMask[16]; // +0xb00 one bit per root-data slot in use (SpawnFields)
    uint64_t               m_maskB80[16];  // +0xb80 set by sub_08c78f0
    uint64_t               m_maskC00[16];  // +0xc00 set by sub_08c78f0
    uint64_t               m_maskC80[16];  // +0xc80 slots whose root data is freed by sub_08c7e90
    uint16_t*              m_pSlotUse;     // +0xd00 one U16 per root-data slot (1 after SpawnFields)
    uint8_t*               m_pPools;       // +0xd08 0x400 records of 0x120 bytes, a pool at +0xe0 (sub_0b621d0)
    void*                  m_pGameViews[2];   // +0xd10 views of the game update (sub_08ccf40), 0x10 bytes apart
    Unk_EnvSource*         m_pSources[2];  // +0xd20 the views 0 and 1 of sub_08cd2e0 (NULL when absent)
    uint32_t               m_numGameViews; // +0xd30
    uint32_t               m_numViews;     // +0xd34
    // Three corelib hash tables (0x48 bytes each; Unk_HashTable in unk/hashtable.h, typed in
    // particle.cpp): <U32, 0x30-byte value> (Insert 0x8d0380), <U64, process ref> (Insert
    // 0x8d0530) and <U32, tracker> (Insert 0x8d01e0).  [V] layouts of the Inserts.
    uint8_t                m_tableD38[0x48];   // +0xd38
    uint8_t                m_tableD80[0x48];   // +0xd80
    uint8_t                m_trackers[0x48];   // +0xdc8
    uint32_t               m_trackerStamp;     // +0xe10 entries with another stamp are swept by sub_08ca820
    uint32_t               field_e14;          // +0xe14 sizes the ray-cast time (KickRaycasts)
    uint32_t               m_numRayCasts;      // +0xe18
    uint32_t               m_rayCastBuf;       // +0xe1c which of the two buffers is filled
    Unk_PartRayCast*       m_pRayCasts[2];     // +0xe20
    uint8_t                m_castJob[0xd0];    // +0xe30 Unk_CastJob (sub_0935bc0 / sub_0927c10); size UNRESOLVED
    uint8_t                pad_f00[0xc];
    uint16_t               m_levelStamp;   // +0xf0c (unk/game-object.h)
    uint16_t               pad_f0e;
    uint16_t               field_f10;
    uint16_t               m_seed;         // +0xf12 SpawnEffect seed; reset to 0x3619
    bool                   m_initialized;  // +0xf14 engine and renderer set up
    bool                   m_enabled;      // +0xf15 particle references are honoured
    uint8_t                pad_f16[2];
    bool                   field_f18;      // set when sub_08c35a0 succeeds (sub_08cfe30)
    uint8_t                pad_f19[2];
    bool                   field_f1b;
    bool                   field_f1c;
    uint8_t                pad_f1d;
    bool                   field_f1e;      // set by sub_08c78f0 / sub_08cd700
    uint8_t                pad_f1f[0x59];
    bool                   field_f78;      // +0xf78 tested by the particle trackers; 1 at start
    bool                   field_f79;
    bool                   field_f7a;      // set by cutscene-capture.cpp
    uint8_t                pad_f7b[0x16];
    bool                   field_f91;      // 1 at start
    uint8_t                pad_f92[3];
    uint8_t                field_f95[2];   // +0xf95 cleared as one word by sub_08cd550
    uint8_t                pad_f97[0x36];
    bool                   field_fcd;      // sub_08c35a0 arg 5
    uint8_t                pad_fce[0x1a];
    Unk_ParticleJobStats*  m_pStats;       // +0xfe8 (+0xa4: render update time, microseconds)
    uint8_t                pad_ff0[0x10];
};
#if __cplusplus >= 201103L
static_assert(offsetof(Unk_ParticleMgr, m_pSlotUse) == 0xd00, "Unk_ParticleMgr +0xd00");
static_assert(offsetof(Unk_ParticleMgr, m_slotMask) == 0xb00, "Unk_ParticleMgr +0xb00");
static_assert(offsetof(Unk_ParticleMgr, m_castJob) == 0xe30, "Unk_ParticleMgr +0xe30");
static_assert(offsetof(Unk_ParticleMgr, m_levelStamp) == 0xf0c, "Unk_ParticleMgr +0xf0c");
static_assert(offsetof(Unk_ParticleMgr, field_f78) == 0xf78, "Unk_ParticleMgr +0xf78");
static_assert(offsetof(Unk_ParticleMgr, field_f91) == 0xf91, "Unk_ParticleMgr +0xf91");
static_assert(offsetof(Unk_ParticleMgr, field_f95) == 0xf95, "Unk_ParticleMgr +0xf95");
static_assert(offsetof(Unk_ParticleMgr, field_fcd) == 0xfcd, "Unk_ParticleMgr +0xfcd");
static_assert(offsetof(Unk_ParticleMgr, m_pStats) == 0xfe8, "Unk_ParticleMgr +0xfe8");
static_assert(sizeof(Unk_ParticleMgr) == 0x1000, "Unk_ParticleMgr size");
#endif

// Up to 32 world locators attached to an instance (0x410 bytes, allocated with context 0x31
// and cleared by sub_08cfa30).  [V]
struct Unk_PartLocList
{
    uint64_t m_count;          // +0x00
    uint64_t pad_08;
    Locator  m_locs[32];       // +0x10
};

// Fields of Unk_ParticleInst (above) that its declaration leaves as padding, as the
// particle-reference setters of TU 914 write them.  [V] offsets; roles [I].
struct Unk_ParticleInstCtl
{
    uint32_t m_gen;          // +0x00 generation, compared with Unk_ParticleRef::m_gen
    uint16_t m_flags;        // +0x04 Unk_ParticleInst::m_flags: 1/2 kill (sub_08ce0a0), 8 colour or
                             //       alpha changed, 0x1000 m_pLocList valid,
                             //       alpha changed, 0x200 / 0x400 (sub_08cee40)
    uint8_t  pad_06[0xa];
    uint32_t field_10;       // +0x10 string id of spawner property 0xfe1e116f (sub_08cda60)
    uint8_t  pad_14[0xc];
    uint16_t m_timeScale;    // +0x20 8.8 fixed point
    uint8_t  field_22;       // +0x22 (sub_08ced70)
    uint8_t  pad_23[0x2d];
    float    m_color[3];     // +0x50
    float    m_alpha;        // +0x5c
    uint8_t  pad_60[0x10];
    float    field_70[3];    // +0x70 spawner property 0x5c11f709 (sub_08cda60)
    float    field_7c[3];    // +0x7c (sub_08cf360 / sub_08cf3f0)
    Unk_PartLocList* m_pLocList;   // +0x88 valid while m_flags & 0x1000 (sub_08cfa30)
    uint8_t  pad_90[0x60];   // +0x90 (m_frame)
    float    m_prevPos[4];   // +0xf0 position / rotation stored when the frame is moved
    float    m_prevRot[4];   // +0x100
    float    m_parentPos[4]; // +0x110 copy of m_frame.GetParentSpace()
    float    m_parentRot[4]; // +0x120
};

// Callees of TU 914 in the neighbouring gamelib TUs (not reconstructed).  Roles [I].
bool  sub_08c35a0(void* pModules, void* a, uint32_t b, Unk_JobHandle* pCounter, bool flag);   // module-pool.cpp (TU 913); rdx and r8 32-bit [V abi]
void* sub_08c4120(void* pModules, uint32_t id);   // module-pool.cpp (TU 913): module by id, or NULL [I]
// Unk_ParticleRootData::GetIndex / GetRootData (particle-root-data.cpp; the class is local to that
// file, so the calls are declared as free functions taking the object first, as nd-script-funcs.cpp
// does for sub_0b7adb0).  Proposal: move the class declaration into this header.
uint32_t sub_0b7adb0(void* pTable, void* p);      // record -> index ((p - base) / 0x28)
void*    sub_0b7ae00(void* pRootData, uint32_t index);   // GetRootData [N]: the record's data
size_t   sub_0b7add0(void* pRootData, uint32_t index);   // GetSize
int32_t  sub_0b7acc0(void* pRootData, size_t count);     // Alloc: index of a 0x150 + 4 * count byte record, -1 when full
void**   sub_0b7ad50(void* pRootData, uint32_t index);   // GetRecord: its relocatable record (*record = the data)
// ModulePool::ModulePool() (module-pool.cpp, 0x8c1dd0); called on m_modules by sub_08c5050.
void     sub_08c1dd0(void* pModulePool);
void     sub_0b7ad20(void* pRootData, uint32_t index);   // Free

// Light records read by the two SetRuntimeLight functions [N assert] of TU 914 (sub_08cfbb0,
// sub_08cfc70).  [V] offsets; roles [I].
struct Unk_RtPointLight
{
    float m_pos[4];        // +0x00
    float m_color[4];      // +0x10
    uint8_t pad_20[0x10];
    float m_radius;        // +0x30
    float m_intensity;     // +0x34 scales m_color
};
struct Unk_RtSpotLight
{
    float m_pos[4];        // +0x00
    float m_color[4];      // +0x10
    float m_dir[4];        // +0x20
    uint8_t pad_30[0x10];
    float m_radius;        // +0x40
    float m_intensity;     // +0x44 scales m_color
    float pad_48;
    float m_angle0;        // +0x4c full cone angle, radians; cos(m_angle0 / 2) is stored
    float m_angle1;        // +0x50 second cone angle (cosine difference, at least 1e-4)
};

// Effect parameter record read by sub_08ce360 (0x20 bytes).  [V] offsets.
struct Unk_PartEffectParam
{
    uint32_t m_type;     // +0x00 0 end of list, 1 vector, 2 float; others stop with failure
    uint32_t m_id;       // +0x04 parameter id (sub_08ce270 / sub_08ce1a0)
    float    m_value;    // +0x08 type 2
    uint32_t pad_0c;
    Unk_Vec4 m_vec;      // +0x10 type 1
};

// TU 914 functions called from other TUs without a declaration in a header.  Roles [I].
bool  sub_08ce360(void* pMgr, const Unk_ParticleRef* pRef, const Unk_PartEffectParam* pParams, int32_t count);
void  sub_08cfd80(void* pMgr, void* pLevel, bool primary);   // add a level (Unk_LevelSet) when non-NULL
void  sub_08cfe30(void* pMgr);                               // level-mgr.cpp
void  sub_08cd610(void* pMgr, bool b);                       // "kill-all-particles" native and others
void  sub_08cfda0(void* pMgr);                               // reset the spawn seed
void  sub_08cfdf0(void* pMgr, bool b);
bool  sub_08cfe20(const void* pMgr);
void  sub_08cd630(void* pMgr);                               // GameCloseInternal: free the engine and renderer data
bool  sub_08cdff0(void* pMgr, const Unk_ParticleRef* pRef);
bool  sub_08ced70(void* pMgr, const Unk_ParticleRef* pRef, uint8_t value);
bool  sub_08cf360(void* pMgr, const Unk_ParticleRef* pRef, const float* pValue);
bool  sub_08cf3f0(void* pMgr, const Unk_ParticleRef* pRef, const Unk_Vec4* pValue);
uint8_t* sub_08d01a0(void);                                  // &g_16970f0[0xf78] (module-pool.cpp)
void  sub_08d01c0(uint8_t* pMgr, void* a, void* b);          // empty [V]
void  sub_08cfc70(void* pMgr, const int32_t* pKind, const Unk_RtSpotLight* pLight);   // SetRuntimeLight [N]
// Named float list (TU 1126 / TU 1089, names UNRESOLVED): count +0x08, 8-byte entries from
// +0x10 {id via sub_09d4600, float +0x04}.  Read by sub_08cf620 (caller FireEffect).  [V]
const void* sub_0a0c330(const void* pList, uint32_t id);   // entry with that id, or NULL
float       sub_09d4630(const void* pEntry);               // the entry's float (+0x04)
// Cast-job query (TU 958, not declared elsewhere): the hit triangle of probe i, hit j, as three
// points; false when the hit has no triangle.  [V] 0x936af0 (rcx = output); name UNRESOLVED.
struct Unk_CastJob;
struct Unk_Vec4;
bool sub_0936af0(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* pTri);
void sub_0b7acb0(void* pRootData);   // Unk_ParticleRootData::Step (particle-root-data.cpp; caller sub_08c7180)
// Attach the world locator of a bound frame to an instance (particle.cpp; caller tu_0912.cpp).
bool sub_08cfa30(void* pMgr, const Unk_ParticleRef* pRef, BoundFrame* pFrame);
// ---- end render-41 ----

// ---- render-60: TU 1465 (tu_1465.cpp), the particle field functions ----
// View of Unk_PartFieldState (0x100 bytes) as the field functions of TU 1465 read it; the
// offsets below +0x7c fall in Unk_PartFieldState::pad_7c.  Whether the job's states
// (UpdateJob::field_0060) and the global records (UpdateJob::field_50, 0x100 apart) are both
// this type is INFERRED from the shared offsets (+0x90, +0x9c, +0x9e, +0xe0).  Roles [I] from
// the arithmetic of 0xc5a590..0xc5b0e0 unless marked.
struct Unk_PartFieldStateF
{
    uint8_t  pad_00[0x30];
    float    m_dir[4];      // +0x30 direction (types 2, 3, 4), added term (type 7) [V]
    float    m_axis[4];     // +0x40 axis (types 6, 7) [V]
    float    m_offset[4];   // +0x50 noise offset (type 8) [V]
    float    m_strength;    // +0x60 [V] every type
    float    m_falloff;     // +0x64 exponent of the distance falloff, 0: none [V 0xc5b30d]
    float    m_radius;      // +0x68 -1: unbounded [V 0xc5b277]
    float    field_6c;      // +0x6c type 4 [V]
    float    field_70;      // +0x70 type 4: cosine limit, -1: none [V]
    float    field_74;      // +0x74 type 5: weight floor [V]
    float    field_78;      // +0x78 type 7 weights [V]
    float    field_7c;      // +0x7c
    float    field_80;      // +0x80
    float    field_84;      // +0x84
    float    field_88;      // +0x88
    float    field_8c;      // +0x8c type 8: noise frequency [V]
    uint32_t m_shape;       // +0x90 1 box, 2 sphere, 3 y cylinder (unit size), else unbounded [V]
    uint32_t m_invert;      // +0x94 bit 0: invert the shape test [V]
    uint32_t field_98;      // +0x98 type 7: non-zero inverts the falloff weight [V]
    uint16_t m_type;        // +0x9c index into g_14f4310 [V 0xc59f80]
    uint16_t field_9e;      // +0x9e index into the definition's floats at +0x1cc [V 0xc5a040]
    float    m_xform[4][4]; // +0xa0 rows: world to the shape's unit space [V]
    float    m_centre[4];   // +0xe0 [V]
    float    field_f0;      // +0xf0 global records: radius of the block test [V 0xc599b0]
    uint8_t  pad_f4[0xc];
};
// Four particles in SoA form (x, y, z lanes), as sub_0c59710 builds them on its stack.  [V]
struct Unk_PartSoa3
{
    __m128 m_x;
    __m128 m_y;
    __m128 m_z;
};
// TU 1448 (tu_1448.cpp, render-1): vector fractal noise.  Same prototype as the definition;
// Unk_T1448Vec3x4 is defined there file-locally with the same members as Unk_PartSoa3, so the
// declaration here uses an identical layout.  Caller sub_0c5af60.
struct Unk_T1448Vec3x4
{
    __m128 m_x;
    __m128 m_y;
    __m128 m_z;
};
Unk_T1448Vec3x4 sub_0c3fca0(int32_t octaves, __m128 px, __m128 py, __m128 pz);   // 0xc3fca0
// ---- end render-60 ----

// ---- render-58 (particle.cpp, TU 914) ----
// Callees of the manager setup sub_08c5200 (particle.cpp), same prototypes as the definitions.
struct ModulePool;
void sub_08c1f70(ModulePool* p);   // module-pool.cpp (TU 913) initialisation [I]
// Unk_ParticleRootData::Init (particle-root-data.cpp 0xb7ac20; the class is local to that file,
// so declared as a free function taking the object first, like sub_0b7ae00 above).
void sub_0b7ac20(void* pRootData, uint32_t maxRecords, uint32_t size);
// ---- end render-58 ----
// Appended by o55-glib-1 (gamelib module-pool.cpp): particle-eval.cpp (TU 1332, not
// reconstructed).  [V 0xb7b480] rdi = particle definition (+0xa8/+0xb0 read), xmm0 in and out.
float    sub_0b7b480(const void* pDef, float t);                         // 0xb7b480

// ---- render-84 (gamelib particle.cpp UpdateEvents 0x8c8630) ----
// TU 928 (path-less, not reconstructed; also called by nd-player-collision.cpp 0x7fdcf0 and
// 0x935a80): writes the names of the bits 8..0x2f set in *pBits (name table 0x14e7890, format
// '%s%s' with a separator) into pBuf of 'size' bytes, always terminated.  [V 0x8eb290]; the size
// is 32-bit (dec edx); the return value is unused at 0x8c982e (void [I]).
void sub_08eb290(const uint64_t* pBits, char* pBuf, uint32_t size);   // 0x8eb290
// ---- end render-84 ----

#endif // UNK_PARTICLE_NGEN_H
