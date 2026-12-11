// shared/src/ndlib/render/particle/ngen/particle-renderer.cpp (TU 1333, 0xb7f5a0..0xb82efe, 33 functions).
// Reconstruction by render-7.  Path from the assert strings (unique-cpp-path-string).
//
// The particle renderer (Unk_ParticleRenderer, unk/particle-ngen.h): owns two dynamic buffers
// (+0x70 / +0xb0), two arrays of four constant-buffer pools (+0xf0 / +0xf8, one per view), three
// staging blocks (+0x108..+0x118: one per view, refilled each frame with 0x140000 bytes, and a
// shared 0x8000-byte one) and drives the particle job graph through the counter table at
// GlobalParams+0x88: UpdateRender kicks the frame (UpdateStaticJobData), DrawSetup releases the
// per-view jobs, sub_0b81260 waits for them, DrawPass asserts that every job has finished and runs
// the build stage (Unk_ParticleRenderer::DrawStage, particle-build.cpp).
//
// The job-counter table is indexed here as one array of 27 counters (+0x00..+0xd0): 0..4 game jobs
// (SetupPreupdate, Preupdate, SetupUpdate, Update, CopyForRender), 5..12 render jobs (SetupRender,
// LightProbes, (unnamed 7), SetupCull, Cull, SetupSort, Sort, DrawEnv) from the assert texts.
// UNRESOLVED: Unk_PartJobTable (particle-ngen.h) declares m_counters[13] then m_arrayArgs[15] at
// +0x68, but this TU waits on and frees +0x90..+0xc8 / +0x68..+0xd0 as job counters too.
//
// Not reconstructed (released): UpdateStaticJobData 0xb801a0 (3.3 KB), sub_0b81a60 (1.2 KB),
// sub_0b82550 (0.7 KB, declared in particle-draw-reg.cpp), sub_0b82830 (1 KB).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"         // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c812c0
#include "unk/corelib-memory.h"  // operator new / new[] (size, context[, align]), sub_0c7cfe0, sub_0c7e290
#include "unk/level.h"           // g_181a770, sub_0c81270 (size, context, align)
#include "unk/ndlib-util.h"      // Unk_MaterialTable(Entry), GetCurrentFrameNumber
#include "unk/particle-ngen.h"   // GlobalParams, Unk_ParticleRenderer, Unk_EnvXform, Unk_PartBuildBuffer
#include "unk/render.h"          // Unk_CBufferPool, Unk_NgenMesh, sub_0b6bf30, sub_0b6c010, sub_0afedd0, ...
#include "../../../../corelib/job/job-system.h"   // sub_0c6a740, sub_0c6a820, sub_0c6b160

#define PARTICLE_RENDERER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-renderer.cpp"

// @func 0x00b7f5a0 sym=_ZL11sub_0b7f5a0PcmPKcz
// @func 0x00b7f660 sym=_ZL11sub_0b7f660PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b7f5a0, sub_0b7f660)

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------
// Dynamic buffer (ngen/dynamic-buffer.cpp, TU 1444), where the class is file-local; repeated
// here with the same members because two are embedded in the renderer.  [V] dynamic-buffer.cpp
struct Unk_GpuBuffer;
class Unk_DynamicBuffer
{
public:
    bool  Create(void* pMgr, const Unk_AllocContext* pCtx, uint64_t size, uint16_t align, uint32_t arg,
                 bool threadSafe);   // 0xc3c0b0
    void  Release();                 // 0xc3c180
    void  BeginFrame();              // 0xc3c190

    bool           m_threadSafe;         // +0x00
    uint8_t        pad_01[7];
    Unk_GpuBuffer* m_pGpuBuffer;         // +0x08
    uint64_t       field_10;             // +0x10
    uint64_t       m_size;               // +0x18
    uint8_t*       m_pCpuBufferStart;    // +0x20
    uint64_t       pad_28;
    volatile uint64_t m_offset;          // +0x30
};

// Linear staging block (0x30 bytes, sub_0c81270(0x30, {0x24}, 16)).  [V 0xb7f829..0xb7f858,
// 0xb81019..0xb8103a, 0xb823b0]
struct Unk_PartStageBlock
{
    uint8_t*          m_pStart;   // +0x00
    uint8_t*          m_pEnd;     // +0x08
    volatile uint64_t m_used;     // +0x10 reset with xchg
    uint64_t          pad_18;
    uint64_t          m_size;     // +0x20
    uint64_t          pad_28;
};

// Statistics record at +0x1d8 (UpdateRender input +0x1c0).  [V 0xb823cf]
struct Unk_PartRenderStats
{
    uint8_t  pad_00[0xa8];
    uint32_t m_stageUsed;   // +0xa8 bytes used in the per-view staging blocks
    uint32_t m_stageSize;   // +0xac their total size
};

// Input block of UpdateRender.  Only the offsets read are declared.  [V 0xb80f0d..0xb80f73]
struct Unk_PartRenderInput
{
    uint8_t              pad_00[0x18];
    uint8_t              m_18[0x80];     // +0x18 address kept
    uint8_t              m_98[0x80];     // +0x98 address kept
    uint8_t              m_118[0x80];    // +0x118 address kept
    uint64_t             m_198;          // +0x198
    uint32_t             m_1a0;          // +0x1a0
    uint32_t             pad_1a4;
    uint64_t             m_1a8;          // +0x1a8
    GlobalParams*        m_gparams;      // +0x1b0
    uint64_t             m_1b8;          // +0x1b8
    Unk_PartRenderStats* m_pStats;       // +0x1c0
    Unk_PartDebugOptions* m_pOptions;    // +0x1c8
};

// File-local overlay of Unk_ParticleRenderer (particle-ngen.h declares only what DrawStage reads:
// m_gparams +0x10, +0x70, +0xb0, m_pOptions +0x1d0).  Offsets [V] at the addresses given.
// Proposal: merge into the particle-ngen.h class (owner o55-rpart-2).
struct Unk_PartRendererView
{
    int64_t               m_frame;           // +0x000 GlobalParams+0x08 (frame number) [V 0xb80fc2]
    bool                  m_jobsKicked;      // +0x008 set by UpdateRender, cleared after the waits
    bool                  m_09;              // +0x009 [V 0xb82402]
    uint8_t               pad_0a[6];
    GlobalParams*         m_gparams;         // +0x010 [N]
    uint64_t              m_18;              // +0x018
    uint8_t*              m_pIn18;           // +0x020 &input->m_18
    uint8_t*              m_pIn98;           // +0x028 &input->m_98
    uint8_t*              m_pIn118;          // +0x030 &input->m_118
    uint64_t              m_38;              // +0x038
    uint32_t              m_40;              // +0x040
    uint32_t              pad_44;
    uint64_t              m_48;              // +0x048
    uint32_t              m_numViews;        // +0x050
    uint32_t              pad_54;
    Unk_EnvSource*        m_pSources[2];     // +0x058 per view
    uint8_t               pad_68[8];
    Unk_DynamicBuffer     m_buf0;            // +0x070
    uint8_t               pad_a8[8];
    Unk_DynamicBuffer     m_buf1;            // +0x0b0
    uint8_t               pad_e8[8];
    Unk_CBufferPool*      m_pPools[2];       // +0x0f0 four pools per view
    Unk_EnvXform*         m_pEnvXform;       // +0x100 DrawEnvParams::m_pXform
    Unk_PartStageBlock*   m_pBlocks[3];      // +0x108 [0..1] per view, [2] shared
    uint8_t*              m_pScratch0;       // +0x120 0x8000 bytes (block [2])
    uint8_t*              m_pScratch1;       // +0x128 0xc000 bytes
    volatile uint64_t     m_130;             // +0x130 cleared with xchg [V 0xb7f7db]
    uint64_t              pad_138;
    uint64_t              m_140;             // +0x140
    uint64_t              pad_148;
    void*                 m_static[16];      // +0x150 cleared each frame (UpdateStaticJobData) [I]
    Unk_PartDebugOptions* m_pOptions;        // +0x1d0
    Unk_PartRenderStats*  m_pStats;          // +0x1d8
};

static inline Unk_PartRendererView* View(Unk_ParticleRenderer* p) { return (Unk_PartRendererView*)p; }

// Byte flags of the debug options record (raw offsets; particle-ngen.h declares only +0x20).
static inline uint8_t OptByte(Unk_PartRendererView* r, uint32_t off) { return ((uint8_t*)r->m_pOptions)[off]; }

// Job counter i of GlobalParams+0x88 (see the file header).
static inline Unk_JobHandle* JobCounter(Unk_PartRendererView* r, uint32_t i)
{
    return ((Unk_JobHandle**)r->m_gparams->m_pJobTable)[i];
}

// Counter add (lock xadd, then NotifyCounterUpdate), as in job-mutex.cpp.
static inline void CounterAdd(Unk_JobHandle* pCounter, int64_t delta)
{
    const int64_t old = (int64_t)__atomic_fetch_add(&pCounter->field_20, (uint64_t)delta, __ATOMIC_SEQ_CST);
    sub_0c6a820(pCounter, old + delta);
}

// INFERRED: the delete-with-context macro: every delete of this TU is preceded by these two calls.
static inline void SetDeleteContext(uint32_t id)
{
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = { id };
    sub_0c7e290(&ctx);
}

// GetMaterial of material-table.h, inlined with its assert [N assert text].
static inline Unk_MaterialTableEntry* TableMaterial(Unk_MaterialTable* t, uint32_t index)
{
    RECON_ASSERT(index < t->count, "index < m_numMaterials", ".\\ndlib/render/interface/material-table.h",
                 "GetMaterial", 0xa6);
    return (Unk_MaterialTableEntry*)((uint8_t*)t->entries + (size_t)index * 0x28);
}
// The first qword of an entry is the material object.  [V 0xb7ff3e]
static inline void* EntryMaterial(Unk_MaterialTableEntry* e) { return *(void**)e; }

// Draw record of a particle draw item (0x80 bytes, sub_0b82420), the uint64_t* m_pData of
// particle-draw-reg.cpp.  [V]
struct Unk_PartRenderRecord
{
    uint8_t            m_flags;       // +0x00 0x40: material table, else single material
    uint8_t            pad_01[0x3f];
    Unk_MaterialTable* m_pTable;      // +0x40
    Unk_NgenMesh*      m_pMesh;       // +0x48 mesh.cpp object (Unk_ParticleMesh in draw-reg)
    void*              m_pMaterial;   // +0x50
    uint8_t            pad_58[0x28];
};

// Callback context of sub_0b81f30 and its 0xc0-byte output record.  [V 0xb81f44..0xb81fc3]
struct Unk_PartPassCtx
{
    uint8_t               pad_00[8];
    Unk_ParticleRenderer* m_pRenderer;   // +0x08
    uint32_t              m_view;        // +0x10
    uint8_t               m_pass;        // +0x14
    uint8_t               pad_15[3];
    uint32_t              m_base;        // +0x18
    uint32_t              pad_1c;
    Unk_PartBuildBuffer*  m_pBuffer;     // +0x20 may be NULL
};
struct Unk_PartPassOut
{
    uint8_t  pad_00[0x90];
    uint32_t m_90;   // +0x90 Unk_PartBuildBuffer::field_00 (0 without a buffer)
    uint32_t pad_94;
    uint64_t m_98;   // +0x98 Unk_PartBuildBuffer::field_08
    uint32_t m_a0;   // +0xa0 Unk_PartBuildBuffer::field_10
    uint8_t  pad_a4[0x1c];
};

// Called from particle-draw-reg.cpp, which declares them with these types.
struct Unk_PartRenderState;
void sub_0b82c40(uint64_t* pData);
void sub_0b82c80(Unk_PartRenderState* pState, void* pDevice, void* pArg, uint64_t* pData);
void sub_0b82db0(Unk_PartRenderState* pState, void* pArg, uint64_t* pData);

// Material binding record of the per-instance render state (+0xe0).  [V 0xb82cb6]
static inline void* StateBinding(Unk_PartRenderState* p) { return (uint8_t*)p + 0xe0; }

static inline Unk_PartStageBlock* NewStageBlock()
{
    Unk_AllocContext ctx = { 0x24 };
    Unk_PartStageBlock* b = (Unk_PartStageBlock*)sub_0c81270(0x30, &ctx, 0x10);
    b->m_pStart = NULL;
    b->m_pEnd = NULL;
    __atomic_store_n(&b->m_used, 0, __ATOMIC_SEQ_CST);
    b->m_size = 0;
    return b;
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x00b7f780
// Body of the (inlined) constructor.  Caller sub_08c5200.
void sub_0b7f780(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    r->m_frame = -1;
    r->m_jobsKicked = false;
    r->m_48 = 0;
    r->m_numViews = 0;
    r->m_pSources[0] = NULL;
    r->m_pSources[1] = NULL;
    r->m_buf0.m_threadSafe = false;
    r->m_buf0.m_pGpuBuffer = NULL;
    r->m_buf0.field_10 = 0;
    r->m_buf0.m_size = 0;
    r->m_buf0.m_pCpuBufferStart = NULL;
    r->m_buf1.m_threadSafe = false;
    r->m_buf1.m_pGpuBuffer = NULL;
    r->m_buf1.field_10 = 0;
    r->m_buf1.m_size = 0;
    r->m_buf1.m_pCpuBufferStart = NULL;
    r->m_gparams = NULL;
    r->m_18 = 0;
    r->m_pIn18 = NULL;
    r->m_pIn98 = NULL;
    r->m_pIn118 = NULL;
    r->m_38 = 0;
    r->m_40 = 0;
    r->m_pBlocks[1] = NULL;
    r->m_pBlocks[2] = NULL;
    r->m_pScratch0 = NULL;
    r->m_pScratch1 = NULL;
    r->m_pPools[0] = NULL;
    r->m_pPools[1] = NULL;
    r->m_pEnvXform = NULL;
    r->m_pBlocks[0] = NULL;
    __atomic_store_n(&r->m_130, 0, __ATOMIC_SEQ_CST);
    r->m_140 = 0;
    r->m_pOptions = NULL;
    r->m_pStats = NULL;
}

// @func 0x00b7f800
// Allocates the staging blocks, the constant-buffer pools and the scratch areas, and creates the
// two dynamic buffers (0x800000 and 0x12c000 bytes).
void sub_0b7f800(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    r->m_pBlocks[2] = NewStageBlock();
    for (int v = 0; v < 2; v++) {
        r->m_pBlocks[v] = NewStageBlock();
        Unk_AllocContext ctx = { 0x24 };
        r->m_pPools[v] = new (&ctx, 0x10u) Unk_CBufferPool[4];
    }
    Unk_AllocContext ctx0 = { 0x25 };
    r->m_pScratch0 = new (&ctx0, 0x80u) uint8_t[0x8000];
    Unk_AllocContext ctx1 = { 0x25 };
    r->m_pScratch1 = new (&ctx1, 0x80u) uint8_t[0xc000];
    memset(r->m_pScratch0, 0, 0x8000);
    memset(r->m_pScratch1, 0, 0xc000);

    Unk_PartStageBlock* b = r->m_pBlocks[2];
    b->m_pStart = r->m_pScratch0;
    b->m_size = 0x8000;
    b->m_pEnd = r->m_pScratch0 + 0x8000;
    __atomic_store_n(&b->m_used, 0, __ATOMIC_SEQ_CST);

    void* pDevice = sub_0b3a610();
    Unk_AllocContext ctxB0 = { 0x32 };
    r->m_buf0.Create(pDevice, &ctxB0, 0x800000, 1, 0, true);
    Unk_AllocContext ctxB1 = { 0x32 };
    r->m_buf1.Create(pDevice, &ctxB1, 0x12c000, 2, 0x39, true);

    for (int v = 0; v < 2; v++)
        for (int i = 0; i < 4; i++)
            sub_0b62040(&r->m_pPools[v][i], 1, 0x10);
}

// @func 0x00b7fb50
// Shutdown: frees everything sub_0b7f800 allocated.
void sub_0b7fb50(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    SetDeleteContext(0x25);
    delete[] r->m_pScratch0;
    SetDeleteContext(0x25);
    delete[] r->m_pScratch1;
    r->m_pScratch0 = NULL;
    r->m_pScratch1 = NULL;
    SetDeleteContext(0x24);
    delete r->m_pBlocks[2];
    r->m_pBlocks[2] = NULL;
    r->m_buf0.Release();
    r->m_buf1.Release();
    for (int v = 0; v < 2; v++) {
        for (int i = 0; i < 4; i++)
            sub_0b621d0(&r->m_pPools[v][i]);
        // The per-view blocks were allocated with the scalar allocator but are freed with
        // operator delete[] (0xc81070) [V 0xb7fc90]; kept as in the original.
        SetDeleteContext(0x24);
        delete[] r->m_pBlocks[v];
        SetDeleteContext(0x24);
        delete[] r->m_pPools[v];
        r->m_pBlocks[v] = NULL;
        r->m_pPools[v] = NULL;
    }
}

// @func 0x00b7fda0
// Binds the eight pools (both views) to a material: sub_0b6bf30(material, device, pool, 1, 7).
void sub_0b7fda0(Unk_ParticleRenderer* pThis, void* pDevice, void* pMaterial)
{
    Unk_PartRendererView* r = View(pThis);
    for (int v = 0; v < 2; v++)
        for (int i = 0; i < 4; i++)
            sub_0b6bf30(pMaterial, pDevice, &r->m_pPools[v][i], 1, 7);
}

// @func 0x00b7fec0
// sub_0b7fda0 for every material of a table.
void sub_0b7fec0(Unk_ParticleRenderer* pThis, void* pDevice, Unk_MaterialTable* pTable)
{
    uint16_t n = pTable->count;
    for (uint32_t i = 0; i != n; i++)
        sub_0b7fda0(pThis, pDevice, EntryMaterial(TableMaterial(pTable, i)));
}

// @func 0x00b7ff60
// Unbinds the eight pools from a material: sub_0b6c010(material, pool, 1).
void sub_0b7ff60(Unk_ParticleRenderer* pThis, void* pMaterial)
{
    Unk_PartRendererView* r = View(pThis);
    for (int v = 0; v < 2; v++)
        for (int i = 0; i < 4; i++)
            sub_0b6c010(pMaterial, &r->m_pPools[v][i], 1);
}

// @func 0x00b80030
// sub_0b7ff60 for every material of a table.
void sub_0b80030(Unk_ParticleRenderer* pThis, Unk_MaterialTable* pTable)
{
    uint16_t n = pTable->count;
    for (uint32_t i = 0; i != n; i++)
        sub_0b7ff60(pThis, EntryMaterial(TableMaterial(pTable, i)));
}

// @func 0x00b80eb0
// Callers sub_08cfdb0 / sub_08cfdc0.  UNRESOLVED: meaning of the option bytes +0x00 / +0x42 and
// of g_181a770[0x3ed].
bool sub_0b80eb0(Unk_ParticleRenderer* pThis, bool skip)
{
    if (skip)
        return false;
    Unk_PartRendererView* r = View(pThis);
    if (!OptByte(r, 0))
        return false;
    if (!OptByte(r, 0x42))
        return false;
    return g_181a770[0x3ed] == 0;
}

// @func 0x00b80ef0
// Starts a frame: takes the input pointers, gives each view a fresh 0x140000-byte staging area,
// resets the dynamic buffers and the shared block, fills the static job data and releases
// counter 18.  Callers ParticleManagerUpdateRenderJobEntryPoint, sub_08cd200.
void UpdateRender(Unk_ParticleRenderer* pThis, Unk_PartRenderInput* pInput, uint64_t numViews,
                  Unk_EnvSource** ppSources)
{
    Unk_PartRendererView* r = View(pThis);
    r->m_pStats = pInput->m_pStats;
    r->m_pOptions = pInput->m_pOptions;
    r->m_gparams = pInput->m_gparams;
    r->m_18 = pInput->m_1b8;
    r->m_pIn18 = pInput->m_18;
    r->m_pIn98 = pInput->m_98;
    r->m_pIn118 = pInput->m_118;
    r->m_38 = pInput->m_198;
    r->m_40 = pInput->m_1a0;
    r->m_48 = pInput->m_1a8;
    RECON_ASSERT(GlobalParams::kMagic == r->m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_RENDERER_FILE, "UpdateRender", 0x1aa);
    r->m_frame = *(int64_t*)((uint8_t*)r->m_gparams + 8);   // GlobalParams+0x08 [V 0xb80fbb]
    r->m_numViews = (uint32_t)numViews;
    if (numViews != 0) {
        r->m_pSources[0] = ppSources[0];
        r->m_pSources[1] = numViews > 1 ? ppSources[1] : NULL;
        for (uint64_t i = 0; i < numViews; i++) {
            Unk_AllocContext ctx = { 0x32 };
            uint8_t* p = new (&ctx, 0x10u) uint8_t[0x140000];
            Unk_PartStageBlock* b = r->m_pBlocks[i];
            b->m_pStart = p;
            b->m_size = 0x140000;
            b->m_pEnd = p + 0x140000;
            __atomic_store_n(&b->m_used, 0, __ATOMIC_SEQ_CST);
        }
    } else {
        r->m_pSources[0] = NULL;
        r->m_pSources[1] = NULL;
    }
    for (int i = 0; i < 16; i++)
        r->m_static[i] = NULL;
    r->m_buf0.BeginFrame();
    r->m_buf1.BeginFrame();
    __atomic_store_n(&r->m_pBlocks[2]->m_used, 0, __ATOMIC_SEQ_CST);
    UpdateStaticJobData(pThis, numViews, ppSources, pInput);
    CounterAdd(JobCounter(r, 18), -1);
    r->m_jobsKicked = true;
}

// @func 0x00b810f0
// Keeps a copy of the environment transform (0x40 bytes, context 0x34) for the draw-env job.
// Callers sub_08cfbb0 / sub_08cfc70.
void sub_0b810f0(Unk_ParticleRenderer* pThis, const Unk_EnvXform* pXform)
{
    Unk_AllocContext ctx = { 0x34 };
    Unk_EnvXform* p = new (&ctx) Unk_EnvXform;
    p->m_row[0] = pXform->m_row[0];
    p->m_row[1] = pXform->m_row[1];
    p->m_row[2] = pXform->m_row[2];
    p->m_t[2] = pXform->m_t[2];
    p->m_t[0] = pXform->m_t[0];
    p->m_t[1] = pXform->m_t[1];
    View(pThis)->m_pEnvXform = p;
}

// @func 0x00b81150
// Prepares the jobs of one view and releases counters 24 / 25; option byte +0x57 waits at once.
void DrawSetup(Unk_ParticleRenderer* pThis, int32_t view)
{
    Unk_PartRendererView* r = View(pThis);
    RECON_ASSERT(GlobalParams::kMagic == r->m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_RENDERER_FILE, "DrawSetup", 0x1e1);
    r->m_gparams->m_pEnvParams->m_pXform = r->m_pEnvXform;
    Unk_EnvSource* pSrc = r->m_pSources[view];
    if (pSrc) {
        r->m_gparams->m_pProbeParams->m_pProbeArg0 = sub_0abb410(pSrc);
        r->m_gparams->m_pProbeParams->m_pLightEnv = *(void**)((uint8_t*)pSrc + 0x10);   // [V 0xb811d6]
    }
    CounterAdd(JobCounter(r, 24), -1);
    CounterAdd(JobCounter(r, 25), -1);
    if (OptByte(r, 0x57))
        sub_0b81260(pThis);
}

// @func 0x00b81260
// Waits for the kicked jobs (pairs 18/5, 20/7, and with GlobalParams::field_11 the rest), then
// asserts that none is running.
void sub_0b81260(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    if (!r->m_jobsKicked)
        return;
    sub_0c6b160(JobCounter(r, 18), 0, 0);
    sub_0c6b160(JobCounter(r, 5), 0, 0);
    sub_0c6b160(JobCounter(r, 20), 0, 0);
    sub_0c6b160(JobCounter(r, 7), 0, 0);
    if (r->m_gparams->field_11) {
        sub_0c6b160(JobCounter(r, 19), 0, 0);
        sub_0c6b160(JobCounter(r, 8), 0, 0);
        sub_0c6b160(JobCounter(r, 21), 0, 0);
        sub_0c6b160(JobCounter(r, 9), 0, 0);
        sub_0c6b160(JobCounter(r, 22), 0, 0);
        sub_0c6b160(JobCounter(r, 10), 0, 0);
        sub_0c6b160(JobCounter(r, 23), 0, 0);
        sub_0c6b160(JobCounter(r, 11), 0, 0);
        sub_0c6b160(JobCounter(r, 24), 0, 0);
        sub_0c6b160(JobCounter(r, 6), 0, 0);
        sub_0c6b160(JobCounter(r, 25), 0, 0);
        sub_0c6b160(JobCounter(r, 12), 0, 0);
    }
    AssertGameJobsNotRunning(pThis);
    AssertRenderJobsNotRunning(pThis);
    r->m_jobsKicked = false;
}

// @func 0x00b81430
// Stage = pass, plus base for passes >= 14.  Option byte +0x02 enables drawing.
void DrawPass(Unk_ParticleRenderer* pThis, void* pArg1, uint32_t view, Unk_PartDrawOut* pOut, void* pArg3,
              uint8_t pass, uint32_t base)
{
    Unk_PartRendererView* r = View(pThis);
    RECON_ASSERT(GlobalParams::kMagic == r->m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_RENDERER_FILE, "DrawPass", 0x201);
    AssertGameJobsNotRunning(pThis);
    AssertRenderJobsNotRunning(pThis);
    r->m_jobsKicked = false;
    if (OptByte(r, 2))
        pThis->DrawStage(pArg1, pOut, pArg3, view, (pass < 0xe ? 0 : base) + pass);
}

// @func 0x00b81500
void AssertGameJobsNotRunning(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    int64_t jobCounterSetupPreupdate = (int64_t)JobCounter(r, 0)->field_20;
    int64_t jobCounterPreupdate      = (int64_t)JobCounter(r, 1)->field_20;
    int64_t jobCounterSetupUpdate    = (int64_t)JobCounter(r, 2)->field_20;
    int64_t jobCounterUpdate         = (int64_t)JobCounter(r, 3)->field_20;
    int64_t jobCounterCopyForRender  = (int64_t)JobCounter(r, 4)->field_20;
    RECON_ASSERTF(jobCounterSetupPreupdate == 0, "jobCounterSetupPreupdate == 0", PARTICLE_RENDERER_FILE,
                  "AssertGameJobsNotRunning", 0x282, "%d SetupPreupdate jobs still running!", jobCounterSetupPreupdate);
    RECON_ASSERTF(jobCounterPreupdate == 0, "jobCounterPreupdate == 0", PARTICLE_RENDERER_FILE,
                  "AssertGameJobsNotRunning", 0x283, "%d Preupdate jobs still running!", jobCounterPreupdate);
    RECON_ASSERTF(jobCounterSetupUpdate == 0, "jobCounterSetupUpdate == 0", PARTICLE_RENDERER_FILE,
                  "AssertGameJobsNotRunning", 0x284, "%d SetupUpdate jobs still running!", jobCounterSetupUpdate);
    RECON_ASSERTF(jobCounterUpdate == 0, "jobCounterUpdate == 0", PARTICLE_RENDERER_FILE,
                  "AssertGameJobsNotRunning", 0x285, "%d Update jobs still running!", jobCounterUpdate);
    RECON_ASSERTF(jobCounterCopyForRender == 0, "jobCounterCopyForRender == 0", PARTICLE_RENDERER_FILE,
                  "AssertGameJobsNotRunning", 0x286, "%d CopyForRender jobs still running!", jobCounterCopyForRender);
}

// @func 0x00b81740
void AssertRenderJobsNotRunning(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    int64_t jobCounterSetupRender = (int64_t)JobCounter(r, 5)->field_20;
    int64_t jobCounterSetupCull   = (int64_t)JobCounter(r, 8)->field_20;
    int64_t jobCounterCull        = (int64_t)JobCounter(r, 9)->field_20;
    int64_t jobCounterSetupSort   = (int64_t)JobCounter(r, 10)->field_20;
    int64_t jobCounterSort        = (int64_t)JobCounter(r, 11)->field_20;
    int64_t jobCounterLightProbes = (int64_t)JobCounter(r, 6)->field_20;
    int64_t jobCounterDrawEnv     = (int64_t)JobCounter(r, 12)->field_20;
    RECON_ASSERTF(jobCounterSetupRender == 0, "jobCounterSetupRender == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x294, "%d SetupRender jobs still running!", jobCounterSetupRender);
    RECON_ASSERTF(jobCounterSetupCull == 0, "jobCounterSetupCull == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x295, "%d SetupCull jobs still running!", jobCounterSetupCull);
    RECON_ASSERTF(jobCounterCull == 0, "jobCounterCull == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x296, "%d Cull jobs still running!", jobCounterCull);
    RECON_ASSERTF(jobCounterSetupSort == 0, "jobCounterSetupSort == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x297, "%d SetupSort jobs still running!", jobCounterSetupSort);
    RECON_ASSERTF(jobCounterSort == 0, "jobCounterSort == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x298, "%d Sort jobs still running!", jobCounterSort);
    RECON_ASSERTF(jobCounterLightProbes == 0, "jobCounterLightProbes == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x299, "%d LightProbes jobs still running!", jobCounterLightProbes);
    RECON_ASSERTF(jobCounterDrawEnv == 0, "jobCounterDrawEnv == 0", PARTICLE_RENDERER_FILE,
                  "AssertRenderJobsNotRunning", 0x29a, "%d DrawEnv jobs still running!", jobCounterDrawEnv);
}

// @func 0x00b81f30
// Callback (pointer at 0x14f1f40, no direct callers): copies the output record, takes the buffer
// fields from the context and runs DrawPass (inlined).  UNRESOLVED: arguments 2 and 3 are unused.
void sub_0b81f30(Unk_PartPassCtx* pCtx, void* pArg1, void* pArg2, void* pArg3, const Unk_PartPassOut* pOut,
                 void* pArg5)
{
    Unk_PartPassOut out = *pOut;
    uint32_t n = 0;
    Unk_PartBuildBuffer* pBuf = pCtx->m_pBuffer;
    if (pBuf) {
        out.m_a0 = pBuf->field_10;
        out.m_98 = pBuf->field_08;
        n = pBuf->field_00;
    }
    out.m_90 = n;
    DrawPass(pCtx->m_pRenderer, pArg1, pCtx->m_view, (Unk_PartDrawOut*)&out, pArg5, pCtx->m_pass, pCtx->m_base);
}

// @func 0x00b82070
// Frees the 27 job counters, drops the environment transform and (option byte +0x1e) runs
// sub_0b82320.
void sub_0b82070(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    for (uint32_t i = 0; i < 27; i++)
        sub_0c6a740(JobCounter(r, i));
    r->m_pEnvXform = NULL;
    if (OptByte(r, 0x1e))
        sub_0b82320(pThis);
}

// @func 0x00b82320
// sub_0b622a0 on the first buffer pool of every GlobalParams entry.
void sub_0b82320(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    for (uint64_t i = 0; i < r->m_gparams->m_numEntries; i++)
        sub_0b622a0((Unk_CBufferPool*)r->m_gparams->m_entries[i].m_pBuffers[0]);
}

// @func 0x00b82380
// Writes the staging-memory usage of the per-view blocks to the stats record, for this frame only.
void sub_0b82380(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    if (r->m_frame != GetCurrentFrameNumber())
        return;
    uint64_t used = 0;
    uint64_t size = 0;
    for (uint64_t i = 0; i < r->m_numViews; i++) {
        used += r->m_pBlocks[i]->m_used;
        size += r->m_pBlocks[i]->m_size;
    }
    r->m_pStats->m_stageUsed = (uint32_t)used;
    r->m_pStats->m_stageSize = (uint32_t)size;
}

// @func 0x00b823e0
// UNRESOLVED: the object at +0x1b0 (filled by UpdateStaticJobData) and its +0x88 / +0xd0 fields.
// Callers sub_0a8ecb0, sub_0a96dc0.
void* sub_0b823e0(Unk_ParticleRenderer* pThis)
{
    uint8_t* p = (uint8_t*)View(pThis)->m_static[12];
    p = *(uint8_t**)(p + 0x88);
    return *(void**)(p + 0xd0);
}

// @func 0x00b82400
// UNRESOLVED: as sub_0b823e0 (+0x80 / +0x28), only when byte +0x09 is set.
void* sub_0b82400(Unk_ParticleRenderer* pThis)
{
    Unk_PartRendererView* r = View(pThis);
    void* result = NULL;
    if (r->m_09) {
        uint8_t* p = (uint8_t*)r->m_static[12];
        p = *(uint8_t**)(p + 0x80);
        result = *(void**)(p + 0x28);
    }
    return result;
}

// @func 0x00b82420
// New zeroed draw record (0x80 bytes, context 0x2f, 16-byte aligned).  Caller OnSymbolImported.
uint64_t* sub_0b82420(void)
{
    Unk_AllocContext ctx = { 0x2f };
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)sub_0c81270(0x80, &ctx, 0x10);
    uint64_t* q = (uint64_t*)p;
    for (int i = 0; i < 16; i++)
        q[i] = 0;
    return q;
}

// Mesh release shared by the three functions below (mesh.cpp sub_0b76f10, then the deleting
// destructor, vtable slot +0x08).
static inline void ReleaseRecordMesh(Unk_PartRenderRecord* p)
{
    if (p->m_pMesh) {
        sub_0b76f10(p->m_pMesh);
        delete p->m_pMesh;
        p->m_pMesh = NULL;
    }
}

// @func 0x00b82460
// Deletes a draw record (context 0x2f); its destructor (sub_0b824f0, inlined) releases the mesh.
// Caller sub_08c3280.
void sub_0b82460(uint64_t* pData)
{
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)pData;
    SetDeleteContext(0x2f);
    if (p) {
        Unk_AllocContext ctx = { 0x2f };
        PushAllocator(&ctx, "", 0, "");
        ReleaseRecordMesh(p);
        PopAllocator();
        operator delete(p);
    }
}

// @func 0x00b824f0
// Releases the record's mesh under allocator context 0x2f.  INFERRED: the record's destructor.
void sub_0b824f0(uint64_t* pData)
{
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    ReleaseRecordMesh((Unk_PartRenderRecord*)pData);
    PopAllocator();
}

// @func 0x00b82c40
// Releases the record's mesh.  Caller sub_0c47a80 (particle-draw-reg.cpp).
void sub_0b82c40(uint64_t* pData)
{
    ReleaseRecordMesh((Unk_PartRenderRecord*)pData);
}

// @func 0x00b82c80
// Registers a draw record: binds its material (or every material of its table) to the
// instance's binding record (+0xe0, 3, 2) and to the renderer's pools.  pArg is the renderer.
// Caller sub_0c47690 (particle-draw-reg.cpp).
void sub_0b82c80(Unk_PartRenderState* pState, void* pDevice, void* pArg, uint64_t* pData)
{
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)pData;
    Unk_ParticleRenderer* pRenderer = (Unk_ParticleRenderer*)pArg;
    if (!p)
        return;
    if (!(p->m_flags & 0x40)) {
        if (!p->m_pMaterial)
            return;
        sub_0b6bf30(p->m_pMaterial, pDevice, StateBinding(pState), 3, 2);
        sub_0b7fda0(pRenderer, pDevice, p->m_pMaterial);
    } else {
        if (!p->m_pTable)
            return;
        sub_0afedd0(p->m_pTable, pDevice, StateBinding(pState), 3, 2);
        sub_0b7fec0(pRenderer, pDevice, p->m_pTable);
    }
}

// @func 0x00b82db0
// Unregisters a draw record (reverse of sub_0b82c80).  pArg is the renderer.
void sub_0b82db0(Unk_PartRenderState* pState, void* pArg, uint64_t* pData)
{
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)pData;
    Unk_ParticleRenderer* pRenderer = (Unk_ParticleRenderer*)pArg;
    if (!p)
        return;
    if (!(p->m_flags & 0x40)) {
        if (!p->m_pMaterial)
            return;
        sub_0b6c010(p->m_pMaterial, StateBinding(pState), 3);
        sub_0b7ff60(pRenderer, p->m_pMaterial);
    } else {
        if (!p->m_pTable)
            return;
        sub_0afee40(p->m_pTable, StateBinding(pState), 3);
        sub_0b80030(pRenderer, p->m_pTable);
    }
}
