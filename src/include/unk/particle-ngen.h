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
    uint32_t pad_40;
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
    uint32_t pad_6c;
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
    uint8_t            pad_08[0x2];   // +0x08 flags; read as one 8-byte word with +0x0e (particle-setup.cpp)
    uint16_t           m_slot;        // +0x0a root-data slot
    uint16_t           m_numQwords;   // +0x0c payload in 16-byte units after the 0x30-byte header
    uint16_t           field_0e;      // +0x0e particle slots after the header (BuildInstances) [V]
    uint8_t            pad_10[0x6];
    uint16_t           field_16;      // +0x16 sorted-item key; BuildInstances reads the low byte, the
                                      //       ribbon code the word (0xc5cd37, 0xc5d8c8) [V]
    uint8_t            pad_18[0x8];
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

struct Unk_PartKeyFlags;
struct Unk_PartSortedItem;
struct Unk_PartInstance;
struct Unk_PartInstTemp;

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
    uint8_t          pad_000[0x40];
    uint64_t         m_flags;      // +0x40 bit 16: distance fade / cull
    uint8_t          field_48;     // +0x48 trail data offset in 16-byte units (BuildTrails 0xc5cc8d) [V]
    uint8_t          pad_049[0xb];
    float            field_54;     // +0x54 per-frame alpha change (UpdateJob::sub_0c50590) [V]
    uint8_t          m_fieldMode;  // +0x58 1: per-particle alpha, 2: per-particle scale [I]
    uint8_t          pad_059[0x87];
    Unk_PartLayout*  m_pLayout;    // +0xe0
    uint8_t          pad_0e8[0x50];
    float            field_138;    // +0x138 ribbon u scale; 0: the trail length (CullJob::sub_0c5e5d0) [V]
    uint32_t         pad_13c;
    float            field_140;    // +0x140 tested with m_flags bit 3 (UpdateJob::sub_0c504b0) [V]
    uint8_t          pad_144[0x10];
    float            m_fadeIn[2];  // +0x154 distance range: culled closer than [0], opaque from [1]
    float            m_fadeOut[2]; // +0x15c distance range: fades from [0], culled from [1]
    uint8_t          pad_164[0x30];
    uint16_t         field_194;    // +0x194 index into UpdateJob::m_arrays, 0xffff = none (0xc504b4) [V]
    uint16_t         pad_196;
    uint16_t         field_198;    // +0x198 5: trail data 0x40 bytes further (BuildTrails 0xc5cc91) [V]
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
    uint8_t            pad_0049[0x27];
    Unk_CullEntry      m_entries[0x200];  // +0x0070 [V]
    uint32_t           m_numEntries;   // +0x2070 [V]
    uint8_t            pad_2074[0x14];
    uint32_t           m_stride;       // +0x2088 [V] particle stride in 16-byte units
    bool               field_208c;     // +0x208c [V] colour from alpha only
    bool               field_208d;     // +0x208d [V] constructor: pBlocks->m_same
    uint8_t            pad_208e[0x22];
    __m128             m_xform[4];     // +0x20b0 [V] particle space to world, rows
    uint8_t            pad_20f0[0xd0];
    __m128             field_21c0;     // +0x21c0 [V] ribbon: distance along the trail so far
    __m128             field_21d0;     // +0x21d0 [V] ribbon: trail length (splatted)
    char*              m_pVerts;       // +0x21e0 [V] ribbon vertex buffer
    uint64_t           m_vertLimit;    // +0x21e8 [V] bytes
    uint64_t           m_vertPos;      // +0x21f0 [V] bytes used
    uint8_t            pad_21f8[0x140];
    uint32_t           m_flags;        // +0x2338 [V] bit 13: no key flags data (BuildInstances)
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
    uint8_t pad_02[0x2a];
    uint32_t field_2c; // +0x2c ribbon vertex size in bytes (BuildOneRibbonLink) [V]
    uint8_t pad_30;
    uint8_t field_31;  // +0x31 ribbon vertex offset of the u coordinate, 0xff = none [V]
    uint8_t pad_32[0x3];
    uint8_t field_35;  // +0x35 offset of 4 halves from Unk_PartInstTemp::field_64, 0xff = none [V]
    uint8_t field_36;  // +0x36 offset of Unk_PartInstTemp::field_74, 0xff = none [V]
    uint8_t field_37;  // +0x37 offset of Unk_PartInstTemp +0x84, 0xff = none [V]
    uint8_t pad_38[0x2];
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

struct Unk_Mat44;
// particle-cull.cpp (TU 1454, not reconstructed): orientation matrix of a particle.  [V] 0xc4d490
void sub_0c4d490(Unk_Mat44* pOut, CullJob* pJob, Unk_PartInstTemp* pTemp);

#endif // UNK_PARTICLE_NGEN_H
