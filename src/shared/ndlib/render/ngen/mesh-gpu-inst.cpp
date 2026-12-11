// mesh-gpu-inst.cpp
// Original path: shared/src/ndlib/render/ngen/mesh-gpu-inst.cpp (TU 1319)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/
//   mesh-gpu-inst.cpp' in the asserts (unique-cpp-path-string).
// Address range 0x0b50350 - 0x0b54870, 23 functions; 20 reconstructed here.
// Reconstructed by render-9.
//
// GPU-instanced sub-meshes of a background collection (Unk_BgCollection, driven by bg-geometry.cpp
// TU 1296; its fields as read here are Unk_MeshInstGroup in unk/render.h).  A collection holds
// m_numInstancedSubMeshes Unk_InstancedSubMesh (0x6f0 bytes each: index buffer, vertex streams,
// one material pass and vertex layout per technique, per-technique instance structured buffers and
// two constant-buffer pools of scopes 3 and 5).  AddDrawables either adds one drawable per instanced
// sub-mesh to the draw list and queues a job that fills their instance constants (UpdateConstants),
// or falls back to the per-view mesh lists (sub_0b79a20 per mesh), depending on settings bytes of
// g_181a770 (+0x7ae, +0x7af, +0x7b0).
//
// Not reconstructed: sub_0b50600 (the sub-mesh Create, 6.8 KB; released), and the two named
// functions UpdateInstanceStructuredBuffers (0xb527f0) and UpdateConstants (0xb538d0), which
// were not part of the claim.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release
#include "unk/corelib-memory.h"   // sub_0c81070, operator new (size, context)
#include "unk/startup.h"          // sub_0c812c0
#include "unk/level.h"            // g_181a770
#include "unk/render.h"
#include "unk/ndlib-fx.h"         // sub_0b436b0, sub_0b437d0
#include "unk/ndlib-gui.h"        // sub_0b63030

#define MGI_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/mesh-gpu-inst.cpp"
#define SB_FILE ".\\ndlib/render/ngen/structured-buffer.h"
#define PT_FILE ".\\corelib/containers/page-table.h"

// @func 0x00b50350 sym=_ZL11sub_0b50350PcmPKcz
// @func 0x00b50410 sym=_ZL11sub_0b50410PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b50350, sub_0b50410)

// File-local view (INFERRED): one 0x60-byte draw statistics entry of g_1a9d720 [V 0xb52f9a..0xb53025].
// The printer of these statistics is not identified, so the type stays local to this file.
struct Mgi_DrawStat {
    uint8_t          pad_00[0x30];
    int64_t          m_30;     // draws
    int64_t          m_38;     // indexes * instances
    int64_t          m_40;     // vertexes per instance * instances
    uint8_t          pad_48[8];
    volatile int64_t m_lock;   // +0x50
    uint8_t          pad_58[8];
};

// Technique index of each draw pass 0..0x1a (.rodata 0x117cde0, 27 entries).
static const uint32_t s_passTechnique[27] = {
    13, 12, 12, 0, 22, 30, 4, 4, 5, 17, 13, 0, 0, 25, 14, 19, 21, 8, 23, 24, 24, 16, 4, 4, 29, 26, 0,
};

// @func 0x00b50530 sym=_ZN20Unk_InstancedSubMeshC2Ev
// Constructor.  +0x04..+0x13 come from a 16-byte constant {0, 0, 0, -1}; the body clears the
// passes, the layouts and the technique mask (0x208 bytes) again after the pools are constructed.
Unk_InstancedSubMesh::Unk_InstancedSubMesh()
    : m_04(0), m_numIndexes(0), m_vertexesPerInstance(0), m_instanceBase(-1), m_indexBuffer(NULL),
      m_numStreams(0), m_streams(NULL), m_pMaterial(NULL), m_layouts(), m_techMask(), m_240(false),
      m_lod(-1), m_hIndexBuf(NULL), m_hIndexTex(NULL)
{
    // UNRESOLVED: m_magic and m_244 are not written here.
    memset(m_passes, 0, 0x208);
}

// @func 0x00b52080
// Create (structured-buffer.h, inlined header) [N assert function 'Create'].  Caller: sub_0b50600.
void sub_0b52080(Unk_StructuredBuffer* self, void* pDevice, const uint32_t* pMemType, uint64_t stride,
                 uint64_t count, uint16_t a, const void* pInit)
{
    self->m_stride = stride;
    self->m_count  = count;
    uint32_t memType = *pMemType;
    self->m_hBuffer = sub_0b49580(pDevice, &memType, (uint32_t)stride, (uint32_t)count, a, pInit);
    RECON_ASSERT(self->m_hBuffer != NULL, "m_hBuffer.Valid()", SB_FILE, "Create", 0x16);
    self->m_hTexture = sub_0b43970(pDevice, self->m_hBuffer, 0);
    RECON_ASSERT(self->m_hTexture != NULL, "m_hTexture.Valid()", SB_FILE, "Create", 0x18);
}

// @func 0x00b52150
// Registers the constant buffers of every technique's pass in pPool.  No direct callers.
void sub_0b52150(Unk_InstancedSubMesh* self, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope, uint32_t a)
{
    for (uint64_t i = 0; i < 32; ++i)
        if (self->m_passes[i])
            sub_0b6b250(self->m_passes[i], pDevice, pPool, scope, a);
}

// @func 0x00b521c0
void sub_0b521c0(Unk_InstancedSubMesh* self, Unk_CBufferPool* pPool, uint32_t scope)
{
    for (uint64_t i = 0; i < 32; ++i)
        if (self->m_passes[i])
            UnregisterConstantBuffers(self->m_passes[i], pPool, scope);
}

// @func 0x00b52210
// Releases a sub-mesh (caller sub_0b54100).  The instance index buffer m_hIndexBuf and the
// structured buffers of m_aInstanceBufferInfo are not released here.
void sub_0b52210(Unk_InstancedSubMesh* self)
{
    sub_0b43570(&self->m_indexBuffer);
    for (uint64_t i = 0; i < 32; ++i)
        if (self->m_passes[i])
            UnregisterConstantBuffers(self->m_passes[i], &self->m_cbScope5, 5);
    sub_0b621d0(&self->m_cbScope5);
    for (uint64_t i = 0; i < 32; ++i)
        if (self->m_passes[i])
            UnregisterConstantBuffers(self->m_passes[i], &self->m_cbScope3, 3);
    sub_0b621d0(&self->m_cbScope3);
    for (int64_t i = 0; i < self->m_numStreams; ++i)
        sub_0b56dd0(&self->m_streams[i]);
    if (self->m_streams) {
        sub_0c81070(self->m_streams);
        self->m_streams = NULL;
    }
    for (int i = 0; i < 32; ++i)
        sub_0b2a6f0(&self->m_layouts[i]);
}

// @func 0x00b52470
// True when the sub-mesh can draw technique techId [I].  No direct callers.
bool sub_0b52470(const Unk_InstancedSubMesh* self, int32_t techId)
{
    if (self->m_indexBuffer == NULL)
        return false;
    if (!((self->m_techMask[(uint64_t)(int64_t)techId >> 6] >> (techId & 63)) & 1))
        return false;
    return self->m_244 <= 0;
}

// @func 0x00b524a0
// AddDrawable [N assert function].  Picks the technique of a draw pass, allocates a draw-list entry
// (page table, inlined) and a drawable, and builds the 64-bit sort key.  Caller sub_0b534b0.
// Arguments 3, 5, 6 and 7 are not read [abi]; the caller leaves those registers unset.
void Unk_InstancedSubMesh::AddDrawable(Unk_DrawItemTable* pList, void* unused2, int32_t pass, void* unused4,
                                       void* unused5, void* unused6, void* pPool6, void* textures, void* pState)
{
    (void)unused2; (void)unused4; (void)unused5; (void)unused6;
    uint32_t techId = 0;
    if ((uint32_t)pass <= 0x1a)
        techId = s_passTechnique[pass];
    if (pass == 3) {
        uint32_t t = g_181a770[0x69c] ? techId : 2;
        if (!m_240)
            t = techId;
        if (m_passes[t] != NULL)
            techId = t;
        else
            techId = m_passes[9] != NULL ? 9 : t;
    } else if (pass == 8) {
        techId += sub_0acb3d0();
    } else if (pass == 0xf) {
        uint32_t t = g_181a770[0x69c] ? techId : 0x14;
        if (m_240)
            techId = t;
    } else if (pass == 0x1a) {
        return;
    }

    Unk_NgenMatParam* pPass = m_passes[techId];
    if (pPass == NULL || m_layouts[techId] == NULL)
        return;
    uint64_t lod = (uint32_t)m_lod < 3 ? (uint32_t)m_lod : 3;
    uint32_t flags = pPass->m_00 | pPass->m_04;
    // UNRESOLVED: byte +0x39 of the pass's technique description (pPass->m_20).
    uint8_t techFlag = ((const uint8_t*)pPass->m_20)[0x39];

    uint64_t page = pList->m_count >> 10;
    RECON_ASSERT(page < 16, "currPage < kNumPages", PT_FILE, "Allocate", 0x2d);
    if (pList->m_pages[page] == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = pList->m_allocCtx;
        pList->m_pages[page] = (Unk_DrawItem*)sub_0c812c0(0x4000, &ctx, 0x10);
        pList->m_pageCount[page] = 0;
    }
    ++pList->m_count;
    Unk_DrawItem* pDrawableItem = &pList->m_pages[page][pList->m_pageCount[page]++];
    RECON_ASSERT(pDrawableItem != NULL, "pDrawableItem", MGI_FILE, "AddDrawable", 0x1f4);

    uint64_t depth = ((flags & 0x200000) && !techFlag) ? 0xfff : 0;
    uint64_t layer;
    if (techFlag)
        layer = 0x9000000000ull;
    else if (flags & 0x200000)
        layer = 0x4000000000ull;
    else
        layer = (lod & 0xfff) << 36;
    if (flags & 0x8000000)
        layer = 0x6000000000ull;
    uint32_t shader = ((uint32_t)(uintptr_t)pPass->m_10 ^ (uint32_t)(uintptr_t)pPass->m_08) << 12;

    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    Unk_InstancedSubMeshDrawable* pDrawable = new (&ctx) Unk_InstancedSubMeshDrawable;
    pDrawable->m_pInstancedSubMesh = this;
    pDrawable->m_numInstances      = 0;
    pDrawable->m_pPool2            = &m_pMaterial->m_20;
    pDrawable->m_pPool3            = &m_cbScope3;
    pDrawable->m_pPool6            = (Unk_CBufferPool*)pPool6;
    pDrawable->m_pPool5            = &m_cbScope5;
    pDrawable->m_textures          = (void**)textures;
    pDrawable->m_pState            = (const Unk_NgenDrawState*)pState;

    uint64_t bits = ((flags >> 25) & 2) | ((flags & 0x8000000) >> 27);
    pDrawableItem->m_key = (bits << 48) | layer | ((uint64_t)techId << 58) | depth | shader;
    pDrawableItem->m_pDrawable = pDrawable;
}

// @func 0x00b52c20
// Uploads the visible instance indexes and the per-draw constants, then the instance structured
// buffers of every technique.  Caller sub_0b53160.
void sub_0b52c20(Unk_InstancedSubMesh* self, Unk_GfxContext* pCtx, void* a2, const int32_t* pIndexes, int32_t count)
{
    if (count == 0)
        return;
    sub_0b6bea0(self->m_pMaterial, pCtx, true);
    uint32_t size = *sub_0b43550(&self->m_hIndexBuf);
    int32_t* pDst = (int32_t*)sub_0b436b0(&self->m_hIndexBuf, size, NULL);
    for (int32_t i = 0; i < count; ++i)
        pDst[i] = pIndexes[i];
    sub_0b437d0(&self->m_hIndexBuf, pCtx, pDst, size);

    uint32_t vertexesPerInstance = self->m_vertexesPerInstance;
    Unk_CBufferParam param;
    param.m_pName      = "g_vertexesPerInstance";
    param.m_pData      = &vertexesPerInstance;
    param.m_numDwords  = 1;
    sub_0b62760(&self->m_cbScope3, pCtx, &param, 1, true);

    // UNRESOLVED: a 16-byte local of which only +0x0c is written (1.0f when m_240, else 0.0f);
    // the 0x30-byte block passed to sub_0b63030 is zero apart from +0x20 = &v.
    float v[4];
    v[3] = self->m_240 ? 1.0f : 0.0f;
    struct { uint8_t m_00[0x20]; float* m_20; void* m_28; } block;
    memset(block.m_00, 0, sizeof(block.m_00));
    block.m_20 = v;
    block.m_28 = NULL;
    sub_0b63030((uint8_t*)&self->m_cbScope3, pCtx, NULL, &block, true);

    for (uint32_t t = 0; t < 32; ++t)
        if (self->m_passes[t])
            UpdateInstanceStructuredBuffers(self, pCtx, t, a2, pIndexes, count);
}

// @func 0x00b52e50
// Render [N assert function]: applies the technique's pass with the instance buffers, counts the
// draw in the statistics, binds the vertex streams and the index buffer and draws numInstances
// instances.  Texture slot 7 holds the instance index buffer view during the draw.
void Unk_InstancedSubMesh::Render(Unk_GfxContext* pCtx, uint32_t statSlot, uint32_t techId, Unk_NgenCbView* views,
                                  void* const* texA, void** textures, int32_t numInstances,
                                  const Unk_NgenDrawState* pState)
{
    if (numInstances == 0 || m_passes[techId] == NULL)
        return;
    Unk_InstanceBufferInfo* pInfo = &m_aInstanceBufferInfo.m_a[techId];
    RECON_ASSERT(pInfo->m_bufs[0].m_size > 0,
                 "m_aInstanceBufferInfo[techId].m_bufs[kVsInfo].m_aStructuredBuffer.size() > 0", MGI_FILE,
                 "Render", 0x298);
    textures[7] = m_hIndexTex;
    // UNRESOLVED: the instance-buffer info goes in the pRuntime slot; argument 9 is stored as a
    // 32-bit zero.
    sub_0b6af60(m_passes[techId], pCtx, views, texA, textures, (Unk_NgenRuntimeTex* const*)pInfo, pState,
                NULL, NULL, NULL, NULL, NULL);

    if (g_1aa0100) {
        uint8_t* pBlock = g_1a9d720 + (uint64_t)*(const uint32_t*)(g_1a9d720 + 0x28c0) * 0xa30;
        Mgi_DrawStat* pStat = (Mgi_DrawStat*)(pBlock + (uint64_t)statSlot * 0x60);
        Unk_SpinLockAcquire(&pStat->m_lock);
        pStat->m_30 += 1;
        pStat->m_38 += (int32_t)(m_numIndexes * numInstances);
        pStat->m_40 += (int32_t)(m_vertexesPerInstance * numInstances);
        Unk_SpinLockRelease(&pStat->m_lock);
    }

    int64_t numStreams = m_numStreams;
    void* buffers[numStreams];
    if (numStreams != 0)
        memset(buffers, 0, numStreams * sizeof(void*));
    uint32_t strides[m_numStreams];
    for (int64_t i = 0; i < m_numStreams; ++i) {
        buffers[i] = m_streams[i].m_vtxBuf.m_pMemory;
        strides[i] = m_streams[i].m_stride;
    }
    sub_0b2f3d0(pCtx, (const Ndgi_VertexLayout*)m_layouts[techId], NULL, NULL, buffers, strides, NULL, NULL,
                0xffffffffu);
    sub_0b2f670(pCtx, m_indexBuffer, 0x39, 0);
    // UNRESOLVED: r8 and r9 are also zeroed for this call (a 6-argument draw wrapper?).
    sub_0b30230(pCtx, m_numIndexes, (uint32_t)numInstances, 0);
    textures[7] = NULL;
}

// @func 0x00b53160
// Collects the indexes of the visible instance entries (optionally filtered by the bit set pMask,
// bit m_instanceBase + m_index + 1) into a frame allocation (context 0x34, not freed here) and
// uploads them.  Caller UpdateConstants.
void sub_0b53160(Unk_InstancedSubMeshDrawable* pDrawable, Unk_GfxContext* pCtx, void* a2,
                 const Unk_MeshInstEntry* pEntries, int32_t count, const uint32_t* pMask)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    int32_t* pIndexes = new (&ctx) int32_t[count];
    pDrawable->m_numInstances = 0;
    if (count > 0) {
        if (pMask) {
            for (int32_t i = 0; i < count; ++i) {
                if (!pEntries[i].m_visible)
                    continue;
                uint32_t bit = pEntries[i].m_index + pDrawable->m_pInstancedSubMesh->m_instanceBase + 1;
                if ((pMask[bit >> 5] >> (bit & 31)) & 1)
                    pIndexes[pDrawable->m_numInstances++] = i;
            }
        } else {
            for (int32_t i = 0; i < count; ++i)
                if (pEntries[i].m_visible)
                    pIndexes[pDrawable->m_numInstances++] = i;
        }
    }
    if (pDrawable->m_numInstances > 0)
        sub_0b52c20(pDrawable->m_pInstancedSubMesh, pCtx, a2, pIndexes, pDrawable->m_numInstances);
}

static inline void Mgi_SetView(Unk_NgenCbView* pView, const Unk_CBufferPool* pPool)
{
    if (pPool) {
        uint32_t scope = pPool->m_scope;
        memcpy(pView->pad_10, &scope, sizeof(scope));   // INFERRED: +0x10 of the view holds the scope
        pView->m_pEntries = pPool->m_pEntries;
    }
    pView->m_count = pPool ? pPool->m_count : 0;
}

// @func 0x00b53260
// Render [N assert function] of the drawable (vtable 0x14f0d98 slot 0): exposes its four
// constant-buffer pools as views 2, 3, 6 and 5, draws, and clears the view counts again.
void Unk_InstancedSubMeshDrawable::Render(Unk_GfxContext* pCtx, uint32_t statSlot, uint32_t techId,
                                          Unk_NgenCbView* views, void* const* texA)
{
    RECON_ASSERT(m_pInstancedSubMesh, "m_pInstancedSubMesh", MGI_FILE, "Render", 0x2dd);
    if (m_numInstances <= 0)
        return;
    Mgi_SetView(&views[2], m_pPool2);
    Mgi_SetView(&views[3], m_pPool3);
    Mgi_SetView(&views[6], m_pPool6);
    Mgi_SetView(&views[5], m_pPool5);
    m_pInstancedSubMesh->Render(pCtx, statSlot, techId, views, texA, m_textures, m_numInstances, m_pState);
    views[2].m_count = 0;
    views[3].m_count = 0;
    views[6].m_count = 0;
    views[5].m_count = 0;
}

// @func 0x00b533c0
// UpdatePerViewArrays [N assert function]: per view 0..14, the meshes drawn in that view.
// Callers sub_0ae2e60, sub_0ae3aa0, sub_0ae4a10, sub_0b03f00.
void sub_0b533c0(Unk_BgCollection* c)
{
    Unk_MeshInstGroup* g = (Unk_MeshInstGroup*)c;
    for (uint64_t v = 0; v < 15; ++v) {
        g->m_perViewCount[v] = 0;
        for (int64_t i = 0; i < g->m_numMeshes; ++i)
            if (sub_0b799c0(g->m_meshes[i], (uint32_t)v))
                g->m_perView[v][g->m_perViewCount[v]++] = g->m_meshes[i];
        RECON_ASSERT(g->m_numInstancedSubMeshes == 0, "m_numInstancedSubMeshes == 0", MGI_FILE,
                     "UpdatePerViewArrays", 0x2ff);
    }
    g->m_perViewDirty = false;
}

// @func 0x00b534b0
// AddDrawables [N assert function] (caller sub_0b03f50).  a1 is the draw list, a2 the job list,
// a6 the view index and a7 the draw pass [I from the uses].  Argument a4 is not read on the
// instanced path; p is passed to AddDrawable only.
void sub_0b534b0(Unk_BgCollection* c, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6,
                 int32_t a7, void* a8, void* p, void* a9)
{
    Unk_MeshInstGroup* g = (Unk_MeshInstGroup*)c;
    RECON_ASSERT(g->m_perViewDirty == false, "m_perViewDirty == false", MGI_FILE, "AddDrawables", 0x30d);
    bool instancing = g_181a770[0x7ae] != 0;
    bool b7af = g_181a770[0x7af] != 0;
    if (instancing && g->m_numInstancedSubMeshes != 0) {
        if (b7af)
            return;
        Unk_DrawItemTable* pList = (Unk_DrawItemTable*)a1;
        int32_t start = (int32_t)pList->m_count;
        // Original: on this path the count is non-zero, so the assert always fires.
        RECON_ASSERT(g->m_numInstancedSubMeshes == 0, "m_numInstancedSubMeshes == 0", MGI_FILE, "AddDrawables",
                     0x32d);
        for (int64_t i = 0; i < g->m_numInstancedSubMeshes; ++i) {
            RECON_ASSERT(g->m_paInstancedSubMesh[i].m_magic == 0xdeadbeef,
                         "m_paInstancedSubMesh[iSubMesh].m_magic == 0xdeadbeef", MGI_FILE, "AddDrawables", 0x330);
            g->m_paInstancedSubMesh[i].AddDrawable(pList, NULL, a7, NULL, NULL, NULL, a3, p, a9);
        }
        if (pList->m_count > (uint64_t)(int64_t)start) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x34;
            Unk_MeshInstConstJob* pJob = new (&ctx) Unk_MeshInstConstJob;
            pJob->m_pGroup = g;
            pJob->m_10     = a8;
            pJob->m_18     = a5;
            pJob->m_pItems = pList;
            pJob->m_start  = start;
            pJob->m_end    = (int32_t)pList->m_count;

            Unk_MeshInstJobTable* pJobs = (Unk_MeshInstJobTable*)a2;
            uint64_t page = pJobs->m_count >> 11;
            RECON_ASSERT(page < 8, "currPage < kNumPages", PT_FILE, "Allocate", 0x2d);
            if (pJobs->m_pages[page] == NULL) {
                Unk_AllocContext pageCtx;
                pageCtx.field_00 = pJobs->m_allocCtx;
                pJobs->m_pages[page] = (Unk_MeshInstConstJob**)sub_0c812c0(0x4000, &pageCtx, 0x10);
                pJobs->m_pageCount[page] = 0;
            }
            ++pJobs->m_count;
            pJobs->m_pages[page][pJobs->m_pageCount[page]++] = pJob;
        }
        return;
    }
    if (g_181a770[0x7b0] && g->m_numInstancedSubMeshes == 0)
        return;
    if (b7af && g->m_numInstancedSubMeshes > 0)
        return;
    uint32_t view = (uint32_t)a6;
    for (int64_t i = 0; i < g->m_perViewCount[view]; ++i)
        sub_0b79a20(g->m_perView[view][i], a1, a2, a3, a4, a5, a6, a7, a8, a9);
}

// @func 0x00b54100
// Per-collection cleanup (caller sub_0b03df0): releases every instanced sub-mesh, then the array
// and the 15 per-view arrays.
void sub_0b54100(Unk_BgCollection* c)
{
    Unk_MeshInstGroup* g = (Unk_MeshInstGroup*)c;
    if (g->m_paInstancedSubMesh) {
        for (uint32_t i = 0; i < (uint32_t)g->m_numInstancedSubMeshes; ++i)
            sub_0b52210(&g->m_paInstancedSubMesh[i]);
        sub_0c81070(g->m_paInstancedSubMesh);
        g->m_paInstancedSubMesh = NULL;
    }
    for (int v = 0; v < 15; ++v) {
        if (g->m_perView[v]) {
            sub_0c81070(g->m_perView[v]);
            g->m_perView[v] = NULL;
        }
    }
}

// @func 0x00b54300
// Destructor (vtable 0x14f0db0 slot 0) and deleting destructor (slot 1, operator delete).
// @func 0x00b54310 sym=_ZN20Unk_MeshInstConstJobD0Ev
Unk_MeshInstConstJob::~Unk_MeshInstConstJob()
{
}

// @func 0x00b54320
// Slot 2: forwards both arguments to UpdateConstants for the job's draw-list range.
void Unk_MeshInstConstJob::Execute(void* a, void* b)
{
    UpdateConstants(m_pGroup, a, b, m_18, m_10, m_pItems, m_start, m_end);
}

// @func 0x00b54360 sym=_ZN23Unk_InstanceBufferTableC2Ev
// Clears the 32 x 2 structured-buffer arrays (pointer and size).
Unk_InstanceBufferTable::Unk_InstanceBufferTable()
{
    for (int i = 0; i < 32; ++i) {
        for (int k = 0; k < 2; ++k) {
            m_a[i].m_bufs[k].m_data = NULL;
            m_a[i].m_bufs[k].m_size = 0;
        }
    }
}
