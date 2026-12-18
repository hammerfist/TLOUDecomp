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
// sub_0b82550 (draw-record fill) and sub_0b82830 (record input layouts) reconstructed by render-31,
// which also typed Unk_PartRenderRecord +0x04..+0x3f and +0x58..+0x77.
// sub_0b81a60 (draw-item registration of the pass callbacks) reconstructed by render-50.
// UpdateStaticJobData (0xb801a0: per-window culling records, viewport constants and the job
// parameter blocks of the frame) reconstructed by render-50, with the file-local views
// Unk_PartViewRec / Unk_PartWindowSlot / Unk_PartWindowRecA / B.
// Not reconstructed: none.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"         // Unk_AllocContext, PushAllocator, PopAllocator, sub_0c812c0
#include "unk/corelib-memory.h"  // operator new / new[] (size, context[, align]), sub_0c7cfe0, sub_0c7e290
#include "unk/level.h"           // g_181a770, sub_0c81270 (size, context, align)
#include "unk/ndlib-util.h"      // Unk_MaterialTable(Entry), GetCurrentFrameNumber
#include "unk/ndlib-io.h"        // g_179f820 (UpdateStaticJobData)
#include "unk/particle-ngen.h"   // GlobalParams, Unk_ParticleRenderer, Unk_EnvXform, Unk_PartBuildBuffer
#include "unk/ndlib-fx.h"        // g_1a51360 (render-31)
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

// The same as a macro with the context as a temporary: every use gets a stack slot of its own,
// never shared between uses (0xb7fb50: six slots rbp-0x18..-0x38) [V 0xb7fb6f, 0xb7fba8, 0xb7fbe3].
#define PR_SET_DELETE_CONTEXT(id)                                                     \
    do {                                                                              \
        sub_0c7cfe0("", 0, "");                                                       \
        sub_0c7e290(&static_cast<const Unk_AllocContext&>(Unk_AllocContext{ (id) })); \
    } while (0)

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
    uint8_t            pad_01[3];     // (render-31: +0x00 is written as a 32-bit word, RecordWord)
    uint32_t           m_frameId;     // +0x04 [V 0xb825d8] (render-31)
    Unk_PartDrawItem*  m_pItem;       // +0x08 [V 0xb825b2] (render-31)
    Unk_Vec4f          m_sphere;      // +0x10 mesh items: bounding sphere [V 0xb827de] (render-31)
    uint32_t           m_20;          // +0x20 [V 0xb82819] (render-31)
    uint32_t           m_24;          // +0x24 (render-31)
    uint32_t           m_28;          // +0x28 5 for material items [V 0xb825f0] (render-31)
    uint32_t           m_stride;      // +0x2c vertex stride [V 0xb82ba7] (render-31)
    uint8_t            m_attribOffsets[16];   // +0x30 by attribute type, 0xff absent [V 0xb82a7f] (render-31)
    Unk_MaterialTable* m_pTable;      // +0x40
    Unk_NgenMesh*      m_pMesh;       // +0x48 mesh.cpp object (Unk_ParticleMesh in draw-reg)
    void*              m_pMaterial;   // +0x50
    Unk_NgenMatParam*  m_pPass;       // +0x58 pass 0 of the material [V 0xb8286f] (render-31)
    Unk_NgenMatParam*  m_pPass13;     // +0x60 pass 13 [V 0xb82bcc] (render-31)
    void*              m_pLayout;     // +0x68 input layout of m_pPass [V 0xb82bbd] (render-31)
    void*              m_pLayout13;   // +0x70 input layout of m_pPass13 [V 0xb82bf8] (render-31)
    uint8_t            pad_78[8];
};
// The flag word at +0x00 (render-31) [V 0xb825b0, 0xb828a4].
static inline uint32_t& RecordWord(Unk_PartRenderRecord* p) { return *(uint32_t*)p; }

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
// render-31: sub_0b82550 is declared in particle-draw-reg.cpp with these types.
class Unk_ParticleMesh;   // particle-draw-reg.cpp (file-local there)
void sub_0b82550(uint64_t* pData, Unk_PartDrawItem* pItem, Unk_MaterialTable* pMaterials,
                 Unk_MaterialTableEntry* pEntry, Unk_ParticleMesh* pMesh, uint16_t frameId);
bool sub_0b82830(uint64_t* pData, Unk_NgenStringTable* pStrings);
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
    PR_SET_DELETE_CONTEXT(0x25);
    delete[] r->m_pScratch0;
    PR_SET_DELETE_CONTEXT(0x25);
    delete[] r->m_pScratch1;
    r->m_pScratch0 = NULL;
    r->m_pScratch1 = NULL;
    PR_SET_DELETE_CONTEXT(0x24);
    delete r->m_pBlocks[2];
    r->m_pBlocks[2] = NULL;
    r->m_buf0.Release();
    r->m_buf1.Release();
    for (int v = 0; v < 2; v++) {
        for (int i = 0; i < 4; i++)
            sub_0b621d0(&r->m_pPools[v][i]);
        // The per-view blocks were allocated with the scalar allocator but are freed with
        // operator delete[] (0xc81070) [V 0xb7fc90]; kept as in the original.
        PR_SET_DELETE_CONTEXT(0x24);
        delete[] r->m_pBlocks[v];
        PR_SET_DELETE_CONTEXT(0x24);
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
    // Q14: The table walk inlines the two pool loops of sub_0b7ff60.
    for (uint32_t i = 0; i != n; i++) {
        void* material = EntryMaterial(TableMaterial(pTable, i));
        Unk_PartRendererView* r = View(pThis);
        for (int v = 0; v < 2; v++)
            for (int j = 0; j < 4; j++)
                sub_0b6c010(material, &r->m_pPools[v][j], 1);
    }
}

// ---- UpdateStaticJobData (render-50) ----
// Per-view culling record (0x130 bytes, four per window), the record CullJob reaches through
// m_pCamPos (Unk_PartView in particle-ngen.h declares +0x00..+0x117 of it, with other pointer
// types at +0xf8 / +0x100).  [V 0xb806ce..0xb807d8]; roles INFERRED.
struct Unk_PartViewRec
{
    Unk_Vec4f            m_pos;          // +0x000 camera position (Unk_RenderCamera::m_230)
    Unk_Vec4f            m_planes[5];    // +0x010 side planes (sub_0aa9e70), [4] near plane (sub_0aa9900, 0)
    uint8_t              pad_060[0x10];
    Unk_Mat44            m_000;          // +0x070 Unk_RenderCamera::m_000
    Unk_Mat44            m_0c0;          // +0x0b0 Unk_RenderCamera::m_0c0
    uint32_t             m_window;       // +0x0f0
    float                m_f4;           // +0x0f4 -(Unk_RenderCamera +0x80)
    Unk_PartStageBlock*  m_pBlock;       // +0x0f8 the window's staging block
    Unk_PartStageBlock*  m_pShared;      // +0x100 the shared block (renderer +0x118)
    Unk_DynamicBuffer*   m_pBuf0;        // +0x108 renderer +0x70
    Unk_DynamicBuffer*   m_pBuf1;        // +0x110 renderer +0xb0
    volatile uint64_t*   m_p130;         // +0x118 &renderer +0x130
    void**               m_pStatic;      // +0x120 &renderer +0x150 (1024-bit mask)
    uint64_t             pad_128;
};

// Two 0x20-byte records per window (GlobalParams +0xc8 / +0xd0 + window * 0x128; see the
// UNRESOLVED note of GlobalParams).  [V 0xb80b6a..0xb80ba1]; roles INFERRED.
struct Unk_PartWindowRecA
{
    uint32_t            m_window;   // +0x00
    uint32_t            pad_04;
    Unk_PartStageBlock* m_pBlock;   // +0x08
    uint8_t*            m_p78;      // +0x10 &slot +0x78
    uint8_t*            m_pD0;      // +0x18 &slot +0xd0
};
struct Unk_PartWindowRecB
{
    Unk_PartStageBlock* m_pBlock;   // +0x00
    uint8_t*            m_p78;      // +0x08
    uint8_t*            m_pD0;      // +0x10
    uint64_t            pad_18;     // not written
};

// One window of GlobalParams as written here: 0x128 bytes from GlobalParams +0xa8 (so its
// +0x30 is Unk_EnvEntry; the entries of particle-ngen.h start at +0xd8).  [V]
struct Unk_PartWindowSlot
{
    Unk_PartViewRec*    m_pViews[4];    // +0x00 the window's camera, then the three fixed cameras
    Unk_PartWindowRecA* m_pRecA;        // +0x20
    Unk_PartWindowRecB* m_pRecB;        // +0x28
    Unk_ViewportConsts* m_pConsts[4];   // +0x30 Unk_EnvEntry::m_pData
    Unk_CBufferPool*    m_pPools[4];    // +0x50 Unk_EnvEntry::m_pBuffers
    Unk_EnvSource*      m_pSource;      // +0x70 Unk_EnvEntry::m_pSource
    uint8_t             m_78[0x58];     // +0x78
    uint8_t             m_d0[0x58];     // +0xd0
};
static inline Unk_PartWindowSlot* WindowSlot(GlobalParams* gp, uint64_t i)
{
    return (Unk_PartWindowSlot*)((uint8_t*)gp + 0xa8 + i * 0x128);
}

// Pass table entry (Unk_PartPassInfo) as written here: two words.  [V 0xb80d75, 0xb80dc9]
struct Unk_PartPassInfoWords
{
    uint16_t m_pass;    // +0x00
    uint16_t m_flags;   // +0x02 (Unk_PartPassInfo::m_flags is its low byte)
    uint8_t  pad_04[0xc];
};

// Fields of the opaque window source (TU 1250).  [V 0xb80593, 0xb80e7c]
static inline Unk_RenderCamera* SourceCamera(Unk_EnvSource* p)
{
    return *(Unk_RenderCamera**)(*(uint8_t**)((uint8_t*)p + 8) + 0x300);
}
static inline Unk_EnvSettings* SourceSettings(Unk_EnvSource* p)
{
    return *(Unk_EnvSettings**)((uint8_t*)p + 0x10);
}
// Input bytes +0x0a..+0x0f (inside Unk_PartRenderInput::pad_00).  [V 0xb80dfe, 0xb80e41]
static inline uint8_t InputByte(const Unk_PartRenderInput* p, uint32_t off) { return ((const uint8_t*)p)[off]; }
static inline uint16_t InputWord(const Unk_PartRenderInput* p, uint32_t off)
{
    return *(const uint16_t*)((const uint8_t*)p + off);
}
// 0 gives 1.0.  [V 0xb80bb0..0xb80c00]
static inline float SizeOr1(uint16_t v) { return v == 0 ? 1.0f : (float)v; }

static void FillViewRec(Unk_PartViewRec* v, const Unk_RenderCamera* pCam, uint32_t window, Unk_PartRendererView* r)
{
    v->m_pos = pCam->m_230;
    sub_0aa9e70(pCam, &v->m_planes[0], NULL);
    sub_0aa9900(pCam, &v->m_planes[4], 0.0f);
    v->m_window = window;
    v->m_000 = pCam->m_000;
    v->m_0c0 = pCam->m_0c0;
    v->m_f4 = 0.0f - ((const float*)pCam)[0x80 / 4];
    v->m_pBlock = r->m_pBlocks[window];
    v->m_pShared = r->m_pBlocks[2];
    v->m_pBuf0 = &r->m_buf0;
    v->m_pBuf1 = &r->m_buf1;
    v->m_p130 = &r->m_130;
    v->m_pStatic = r->m_static;
}

// @func 0x00b801a0
// Fills the static job data of the frame under allocator context 0x32: creates the
// 'ParticleUpdateContext' graphics context (sub_0b4ab00), allocates the light-probe,
// draw-reg and draw-env parameter blocks and the 15-entry pass table into GlobalParams
// (+0x70 / +0x78 / +0x80 / +0x90), sets up three fixed cameras at the origin looking
// down +z (near 0.1, far 100: perspective with a 90 degree fov, orthographic, and the
// sub_0aab3f0 one with up -y), and for each window allocates its four culling records
// (window camera + the three fixed cameras), its two 0x20-byte records and four
// viewport-constant blocks (sized by the render targets of g_17a1290; the fourth by
// another pair), and binds the window's four constant-buffer pools and source.
// Pass entry i: pass min(i, 14), flags 8 (none for pass 10, 6 for pass 14), plus 5 on
// pass 0 when sub_0b80eb0(pThis, false) would hold (inlined).  Caller UpdateRender.
// Kept as in the image: ppSources[0] is read for the draw-env settings even with no
// window.
void UpdateStaticJobData(Unk_ParticleRenderer* pThis, uint64_t numViews, Unk_EnvSource** ppSources,
                         Unk_PartRenderInput* pInput)
{
    Unk_PartRendererView* r = View(pThis);
    Unk_AllocContext pushCtx = { 0x32 };
    PushAllocator(&pushCtx, "", 0, "");
    GlobalParams* gp = r->m_gparams;
    Unk_LightProbesParams* pProbe = (Unk_LightProbesParams*)sub_0c81090(0x30, 0x10);
    Unk_DrawRegParams* pReg = (Unk_DrawRegParams*)sub_0c81090(0x30, 0x10);
    Unk_DrawEnvParams* pEnv = (Unk_DrawEnvParams*)sub_0c81090(0x40, 0x10);
    Unk_PartPassInfoWords* pPasses = (Unk_PartPassInfoWords*)sub_0c810b0(0xf0, 0x10);
    Unk_AllocContext gfxCtx = { 0x32 };
    Unk_GfxContext* pGfx = sub_0b4ab00(0, (void*)"ParticleUpdateContext", 0xffffffff,
                                       (void*)GetCurrentFrameNumber(), &gfxCtx);
    gp->m_pProbeParams = pProbe;
    gp->m_pRegParams = pReg;
    gp->m_pEnvParams = pEnv;
    gp->m_pPassInfo = (Unk_PartPassInfo*)pPasses;

    const float aspect = 1.0f / *(const float*)((const uint8_t*)&g_179f820 + 0x18);   // [V 0xb803d4]
    Unk_RenderCamera camPersp, camOrtho, camLight;
    Unk_Vec4f pos, dir, up;
    memset(&pos, 0, sizeof(pos));
    dir.m[0] = 0.0f; dir.m[1] = 0.0f; dir.m[2] = 1.0f; dir.m[3] = 0.0f;
    SetupCamera(&camPersp, &pos, &dir, false, 0.1f, 100.0f, 1.57079637f, aspect);
    sub_0aa8850(&camPersp);
    SetupCamera(&camOrtho, &pos, &dir, true, 0.1f, 100.0f, 1.57079637f, aspect);
    sub_0aa8850(&camOrtho);
    up.m[0] = 0.0f; up.m[1] = -1.0f; up.m[2] = 0.0f; up.m[3] = 0.0f;
    sub_0aab3f0(&camLight, &pos, &dir, &up, true, 0.1f, 100.0f, 1.0f, 1.0f);
    sub_0aa8850(&camLight);

    RECON_ASSERT(gp->m_numEntries == numViews, "gparams->numWindows == numWindows", PARTICLE_RENDERER_FILE,
                 "UpdateStaticJobData", 0xd9);
    for (uint64_t i = 0; i < numViews; i++) {
        Unk_PartWindowSlot* s = WindowSlot(gp, i);
        Unk_EnvSource* pSource = ppSources[i];
        Unk_RenderCamera* pCam = SourceCamera(pSource);
        s->m_pRecA = (Unk_PartWindowRecA*)sub_0c81090(0x20, 0x10);
        s->m_pRecB = (Unk_PartWindowRecB*)sub_0c81090(0x20, 0x10);
        for (int k = 0; k < 4; k++)
            s->m_pViews[k] = (Unk_PartViewRec*)sub_0c81090(0x130, 0x10);
        for (int k = 0; k < 4; k++)
            s->m_pConsts[k] = (Unk_ViewportConsts*)sub_0c81090(0x380, 0x80);
        for (int k = 0; k < 4; k++)
            s->m_pPools[k] = &r->m_pPools[i][k];
        FillViewRec(s->m_pViews[0], pCam, (uint32_t)i, r);
        FillViewRec(s->m_pViews[1], &camPersp, (uint32_t)i, r);
        FillViewRec(s->m_pViews[2], &camOrtho, (uint32_t)i, r);
        FillViewRec(s->m_pViews[3], &camLight, (uint32_t)i, r);
        s->m_pRecA->m_window = (uint32_t)i;
        s->m_pRecA->m_pBlock = r->m_pBlocks[i];
        s->m_pRecA->m_p78 = s->m_78;
        s->m_pRecA->m_pD0 = s->m_d0;
        s->m_pRecB->m_pBlock = r->m_pBlocks[i];
        s->m_pRecB->m_p78 = s->m_78;
        s->m_pRecB->m_pD0 = s->m_d0;
        s->m_pSource = pSource;
        float size[2];
        size[0] = SizeOr1(*(const uint16_t*)(g_17a1290 + 0x1a6));
        size[1] = SizeOr1(*(const uint16_t*)(g_17a1290 + 0x1a8));
        sub_0b95580(s->m_pConsts[0], pCam, NULL, NULL);
        sub_0b95580(s->m_pConsts[1], &camPersp, NULL, NULL);
        sub_0b95580(s->m_pConsts[2], &camOrtho, NULL, NULL);
        sub_0b95580(s->m_pConsts[3], &camLight, NULL, NULL);
        sub_0b95b50(s->m_pConsts[0], size);
        sub_0b95b50(s->m_pConsts[1], size);
        sub_0b95b50(s->m_pConsts[2], size);
        float size3[2];
        size3[0] = SizeOr1(*(const uint16_t*)(g_17a1290 + 0x1e2e));
        size3[1] = SizeOr1(*(const uint16_t*)(g_17a1290 + 0x1e30));
        sub_0b95b50(s->m_pConsts[3], size3);
    }

    for (uint32_t i = 0; i < 15; i++) {
        uint32_t pass = i < 0xe ? i : 0xe;
        pPasses[i].m_pass = (uint16_t)pass;
        uint16_t flags = 0;
        if (i == 0 && OptByte(r, 0) && OptByte(r, 0x42) && g_181a770[0x3ed] == 0)
            flags = 5;
        pPasses[i].m_flags = flags | (pass == 0xe ? 6 : (pass != 0xa ? 8 : 0));
    }

    pProbe->m_pMask = (Unk_BitArray1024*)r->m_pIn18;
    pProbe->m_ppInsts = (Unk_ParticleInst**)r->m_38;
    pProbe->m_all = InputByte(pInput, 0xa) != 0;
    pProbe->m_pProbeArg0 = NULL;
    pProbe->m_pLightEnv = NULL;
    pProbe->m_pProbes = (Unk_LightProbe*)r->m_pScratch1;
    pReg->m_pMask = (Unk_BitArray1024*)r->m_pIn18;
    pReg->m_pMarkMask = (Unk_BitArray1024*)r->m_pIn118;
    pReg->m_ppInsts = (Unk_PartInst**)r->m_38;
    pReg->m_pLevels = *(Unk_LevelSet* const*)((const uint8_t*)pInput + 0x10);
    pReg->m_pArg = pThis;
    pReg->m_force = InputByte(pInput, 0xb) != 0;
    pReg->m_useList2 = InputByte(pInput, 0xc) != 0;
    pReg->m_frameId = InputWord(pInput, 0xe);
    pEnv->m_pMask = (Unk_BitArray1024*)r->m_static;
    pEnv->m_ppInsts = (Unk_ParticleInst**)r->m_38;
    pEnv->field_10 = (uint64_t)r->m_pScratch1;
    pEnv->m_pSettings = SourceSettings(ppSources[0]);
    pEnv->m_pXform = NULL;
    pEnv->m_pCmd = pGfx;
    pEnv->m_pBuffer0 = &r->m_buf0;
    pEnv->m_pBuffer1 = &r->m_buf1;
    PopAllocator();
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
    // Q14: the translation is copied as one 12-byte block (dword +0x38, then qword +0x30)
    // [V 0xb81132].
    memcpy(p->m_t, pXform->m_t, sizeof(p->m_t));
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

// Next item of a draw-item page table (corelib/containers/page-table.h 'Allocate', inlined:
// 16 pages of 0x400 16-byte items, each page allocated on first use).  [V 0xb81ac1..0xb81b66]
static inline Unk_DrawItem* Unk_PartAllocDrawItem(Unk_DrawItemTable* pList)
{
    uint64_t currPage = pList->m_count >> 10;
    RECON_ASSERT(currPage < 16, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate", 0x2d);
    if (pList->m_pages[currPage] == NULL) {
        Unk_AllocContext ctx = { pList->m_allocCtx };
        pList->m_pages[currPage] = (Unk_DrawItem*)sub_0c812c0(0x4000, &ctx, 0x10);
        pList->m_pageCount[currPage] = 0;
    }
    ++pList->m_count;
    return &pList->m_pages[currPage][pList->m_pageCount[currPage]++];
}

// New callback context (vtable 0x14f1f30, slot sub_0b81f30) for one pass of the renderer.
static inline Unk_PartPassCtx* Unk_PartNewPassCtx(Unk_ParticleRenderer* pThis, uint8_t pass,
                                                  Unk_PartBuildBuffer* pBuffer)
{
    Unk_AllocContext ctx = { 0x34 };
    Unk_PartPassCtx* pCtx = new (&ctx) Unk_PartPassCtx;
    *(void**)pCtx->pad_00 = &vt_14f1f30[2];
    pCtx->m_pRenderer = pThis;
    pCtx->m_view = 0;
    pCtx->m_pass = pass;
    pCtx->m_base = 0;
    pCtx->m_pBuffer = pBuffer;
    return pCtx;
}

// @func 0x00b81a60
// Adds the particle draw items to a draw-item table (tail-called by sub_08cd4e0,
// particle.cpp).  'list' 0 needs 'type' 0xc, the others type 3: list 0 adds pass 0xb,
// 1 pass 5, 0x18 pass 0xd (all with key 0x3000000fff), 3 passes 1 and 3 (keys
// 0x5000000fff and 0x7000000fff).  Other combinations add nothing.
// UNRESOLVED: the meaning of 'type' and 'list' (compared only for equality).
void sub_0b81a60(Unk_ParticleRenderer* pThis, Unk_DrawItemTable* pList, uint32_t type, uint32_t list,
                 Unk_PartBuildBuffer* pBuffer)
{
    if (type != 0xc && list == 0)
        return;
    if (type != 3 && list != 0)
        return;
    const uint64_t key = 0x3000000fffull;
    Unk_DrawItem* pItem;
    switch (list) {
    case 0x18:
        pItem = Unk_PartAllocDrawItem(pList);
        pItem->m_key = key;
        pItem->m_pDrawable = Unk_PartNewPassCtx(pThis, 0xd, pBuffer);
        break;
    case 0:
        pItem = Unk_PartAllocDrawItem(pList);
        pItem->m_key = key;
        pItem->m_pDrawable = Unk_PartNewPassCtx(pThis, 0xb, pBuffer);
        break;
    case 1:
        pItem = Unk_PartAllocDrawItem(pList);
        pItem->m_key = key;
        pItem->m_pDrawable = Unk_PartNewPassCtx(pThis, 5, pBuffer);
        break;
    case 3:
        pItem = Unk_PartAllocDrawItem(pList);
        pItem->m_key = 0x5000000fffull;
        pItem->m_pDrawable = Unk_PartNewPassCtx(pThis, 1, pBuffer);
        pItem = Unk_PartAllocDrawItem(pList);
        pItem->m_key = 0x7000000fffull;
        pItem->m_pDrawable = Unk_PartNewPassCtx(pThis, 3, pBuffer);
        break;
    default:
        break;
    }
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
        sub_0b824f0(pData);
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

// x cross y through two yzx shuffles [V 0xb8263c..0xb8266a].
static inline __m128 PrCross(__m128 x, __m128 y)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(x, _mm_permute_ps(y, 9)), _mm_mul_ps(_mm_permute_ps(x, 9), y)), 9);
}

// @func 0x00b82550
// Fills a draw record for a draw item (callers in particle-draw-reg.cpp).  The record word +0x00
// gets bit 0 (valid), 0x02 (item bit 14), 0x04 (item flags & 0x48 == 0x40), 0x10 (item bit 28),
// 0x40 (item bit 5: material table / mesh item) and 0x80 (item bit 29).  Items with any of bits
// 8..10 stop there.  A material item without a material clears bits 0, 3 and 5; otherwise the
// vertex format is chosen (+0x20 / +0x24: 8 / 0x12 for flags & 0x48 == 0x40, 8 / 0x24 with item
// bit 7, else 4 / 6) and sub_0b82830 builds the input layouts.  A mesh item without a mesh sets
// 0x2000; with one, +0x10 is the mesh's bounding sphere (centre of the box +0x90..+0xa0 taken
// through the inverse of the mesh transform rows +0x10..+0x40, radius half the box diagonal).
// UNRESOLVED: roles of the flag bits and of +0x20 / +0x24 / +0x28.
void sub_0b82550(uint64_t* pData, Unk_PartDrawItem* pItem, Unk_MaterialTable* pMaterials,
                 Unk_MaterialTableEntry* pEntry, Unk_ParticleMesh* pMesh, uint16_t frameId)
{
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)pData;
    uint64_t itemFlags = *(const uint64_t*)((const uint8_t*)pItem + 0x40);
    uint32_t flags = 1 | (uint32_t)(itemFlags & 0x20) * 2 | (uint32_t)((itemFlags & 0x48) == 0x40) * 4 |
                     ((uint32_t)(itemFlags >> 13) & 2) | ((uint32_t)(itemFlags >> 24) & 0x10) |
                     ((uint32_t)(itemFlags >> 22) & 0x80);
    RecordWord(p) = flags;
    p->m_pItem = pItem;
    p->m_pTable = pMaterials;
    p->m_pMaterial = pEntry ? EntryMaterial(pEntry) : NULL;
    p->m_pMesh = (Unk_NgenMesh*)pMesh;
    p->m_pPass = NULL;
    p->m_pPass13 = NULL;
    p->m_pLayout = NULL;
    p->m_pLayout13 = NULL;
    p->m_frameId = frameId;
    if (itemFlags & 0x700)
        return;
    if (!(itemFlags & 0x20)) {
        if (!p->m_pMaterial) {
            RecordWord(p) = flags & 0xd6;
            return;
        }
        p->m_28 = 5;
        if ((itemFlags & 0x48) == 0x40) {
            p->m_20 = 8;
            p->m_24 = 0x12;
        } else if ((int8_t)itemFlags < 0) {
            p->m_20 = 8;
            p->m_24 = 0x24;
        } else {
            p->m_20 = 4;
            p->m_24 = 6;
        }
        // INFERRED: +0x28 of the level material object is the string table of the material names.
        sub_0b82830(pData, *(Unk_NgenStringTable**)((uint8_t*)pMaterials + 0x28));
        return;
    }
    if (!pMesh) {
        RecordWord(p) = flags | 0x2000;
        return;
    }
    const Unk_Vec4f* pRows = (const Unk_Vec4f*)((const uint8_t*)pMesh + 0x10);   // [V 0xb82619]
    __m128 a = UnkR_Load(pRows[0]);
    __m128 b = UnkR_Load(pRows[1]);
    __m128 c = UnkR_Load(pRows[2]);
    const __m128 zero = _mm_setzero_ps();
    __m128 ab = PrCross(a, b);
    __m128 bc = PrCross(b, c);
    __m128 ca = PrCross(c, a);
    __m128 nt = _mm_sub_ps(zero, UnkR_Load(pRows[3]));
    __m128 invDet = UnkV_RecipNR(UnkV_Dot3(c, ab));
    __m128 lo = _mm_unpacklo_ps(bc, ca);
    __m128 hi = _mm_unpackhi_ps(bc, ca);
    __m128 r0 = _mm_shuffle_ps(lo, ab, 0x04);
    __m128 r1 = _mm_shuffle_ps(lo, ab, 0x1e);
    __m128 r2 = _mm_shuffle_ps(hi, ab, 0x24);
    invDet = _mm_blend_ps(invDet, zero, 8);
    __m128 r3 = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nt), r2),
                           _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nt), r0), _mm_mul_ps(UnkV_Splat1(nt), r1)));
    const __m128 unitW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    r3 = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(r3, invDet), unitW), unitW, 8);
    r0 = _mm_mul_ps(r0, invDet);
    r1 = _mm_mul_ps(r1, invDet);
    r2 = _mm_mul_ps(r2, invDet);
    __m128 boxMin = UnkR_Load(*(const Unk_Vec4f*)((const uint8_t*)pMesh + 0x90));
    __m128 boxMax = UnkR_Load(*(const Unk_Vec4f*)((const uint8_t*)pMesh + 0xa0));
    __m128 half = _mm_mul_ps(_mm_sub_ps(boxMax, boxMin), _mm_set1_ps(0.5f));
    __m128 centre = _mm_add_ps(boxMin, half);
    __m128 radius = UnkV_SafeSqrt(UnkV_Dot3(half, half));
    __m128 s = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(centre), _mm_blend_ps(r2, zero, 8)),
                          _mm_add_ps(_mm_mul_ps(UnkV_Splat0(centre), _mm_blend_ps(r0, zero, 8)),
                                     _mm_mul_ps(UnkV_Splat1(centre), _mm_blend_ps(r1, zero, 8))));
    s = _mm_add_ps(r3, s);
    UnkR_Store(p->m_sphere, _mm_insert_ps(s, radius, 0x30));
}

// @func 0x00b82830
// Builds the input layouts of a material draw record: pass 0 and pass 13 of its material
// (sub_0b6c0e0 with the material-name string table), flag 0x08 when pass 0's technique
// description contains "AlphaDepthWrite", one "ATTR" element per technique attribute with its
// format, size and alignment by attribute type (offsets recorded at +0x30 + type, 0xff when
// absent; +0x2c the stride rounded to the largest alignment), then the layouts of pass 0 (+0x68)
// and pass 13 (+0x70).  True when every layout that is needed exists.
bool sub_0b82830(uint64_t* pData, Unk_NgenStringTable* pStrings)
{
    Unk_PartRenderRecord* p = (Unk_PartRenderRecord*)pData;
    Unk_NgenMatParam* passes[32];
    sub_0b6c0e0(passes, 0, (Unk_NgenMaterial*)p->m_pMaterial, pStrings);
    p->m_pPass = passes[0];
    if (!passes[0])
        return false;
    RecordWord(p) |= (uint32_t)sub_0b68260((const Unk_NgenTechnique*)p->m_pPass->m_20, pStrings,
                                           "AlphaDepthWrite") << 3;
    memset(p->m_attribOffsets, 0xff, sizeof(p->m_attribOffsets));
    const Unk_NgenTechnique* t = (const Unk_NgenTechnique*)p->m_pPass->m_20;
    uint32_t count = t->m_10;
    Unk_InputElementDesc elems[16] = {};
    uint32_t maxAlign = 0;
    uint32_t offset = 0;
    const Unk_ShaderInputAttrib* pAttribs = (const Unk_ShaderInputAttrib*)t->m_18;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t type = pAttribs[i].m_semantic;
        uint32_t format = 0;
        uint32_t size = 0;
        uint32_t align;
        switch (type) {
        case 0:
        case 10: format = 6;    size = 0xc;  align = 4; break;
        case 1:  format = 0x22; size = 4;    align = 2; break;
        case 2: case 3: case 4: case 5: case 9:
                 format = 0xa;  size = 8;    align = 2; break;
        case 6:
        case 7:  format = 2;    size = 0x10; align = 4; break;
        default: align = 0; break;
        }
        if (align) {
            offset = (uint32_t)(((uint64_t)offset + (align - 1)) & ~(uint64_t)(align - 1));
            if (maxAlign < align)
                maxAlign = align;
            p->m_attribOffsets[type] = (uint8_t)offset;
        }
        elems[i].m_pSemanticName = "ATTR";
        elems[i].m_semanticIndex = type;
        elems[i].m_0c = pAttribs[i].m_08;
        elems[i].m_format = format;
        elems[i].m_inputSlot = 0;
        elems[i].m_byteOffset = offset;
        elems[i].m_1c = 0;
        elems[i].m_20 = 0;
        offset += size;
    }
    p->m_stride = (maxAlign + offset - 1) & -maxAlign;
    p->m_pLayout = RequestInputLayout(g_1a51360, elems, count, t->m_28, (void*)t->m_30);
    p->m_pPass13 = passes[13];
    if (!p->m_pLayout)
        return false;
    if (p->m_pPass13) {
        const Unk_NgenTechnique* t13 = (const Unk_NgenTechnique*)p->m_pPass13->m_20;
        p->m_pLayout13 = RequestInputLayout(g_1a51360, elems, count, t13->m_28, (void*)t13->m_30);
        if (!p->m_pLayout)
            return false;
    }
    if (!p->m_pPass13)
        return true;
    return p->m_pLayout13 != NULL;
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
        // Q14: Capture the material before unbinding its eight pools.
        void* material = p->m_pMaterial;
        Unk_PartRendererView* r = View(pRenderer);
        for (int v = 0; v < 2; v++)
            for (int i = 0; i < 4; i++)
                sub_0b6c010(material, &r->m_pPools[v][i], 1);
    } else {
        if (!p->m_pTable)
            return;
        sub_0afee40(p->m_pTable, StateBinding(pState), 3);
        sub_0b80030(pRenderer, p->m_pTable);
    }
}
