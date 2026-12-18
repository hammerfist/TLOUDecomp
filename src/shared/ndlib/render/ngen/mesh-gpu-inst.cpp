// mesh-gpu-inst.cpp
// Original path: shared/src/ndlib/render/ngen/mesh-gpu-inst.cpp (TU 1319)
// Evidence: __FILE__ string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/
//   mesh-gpu-inst.cpp' in the asserts (unique-cpp-path-string).
// Address range 0x0b50350 - 0x0b54870, 23 functions; 23 reconstructed here.
// Reconstructed by render-9; UpdateInstanceStructuredBuffers and UpdateConstants by render-25.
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
// render-43 added sub_0b50600 (the sub-mesh Create, 6.8 KB; released earlier by render-9 and
// render-25).  The descriptions it reads are file-local overlays (Mgi_*).  The assert texts show
// that +0x244 / +0x248 of Unk_InstancedSubMesh are m_lodIndex / m_layerIndex (m_244 / m_lod in
// unk/render.h, not renamed here).
// Not reconstructed: none.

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
#include "unk/ndlib-util.h"       // sub_09b1f00 (render-25)
#include "unk/simd-vec.h"         // UnkV_Splat* (render-25)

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

// ---- render-43: the sub-mesh Create (0xb50600) ----
// File-local views of the descriptions Create reads (INFERRED overlays; offsets [V 0xb50600..
// 0xb52069], names from the assert texts where they exist).
struct Mgi_SubMeshRef {               // 0x10 [V stride 0xb51051]
    uint8_t  pad_00[8];
    uint32_t m_index;                 // +0x08 [N m_aSubMeshRef[subMeshIndex].m_index]
    uint8_t  pad_0c[4];
};
struct Mgi_PrototypeDesc {            // [N pPrototypeDesc]
    uint8_t         pad_00[0x18];
    Mgi_SubMeshRef* m_aSubMeshRef;    // +0x18 [N]
    const uint8_t*  m_pFlags;         // +0x20 bytes +2, +6, +7, +9, +0xa select techniques
    uint8_t         pad_28[8];
    uint32_t        m_30;             // +0x30 capacity of the scope-3 constant-buffer pool
};
struct Mgi_InstanceSubMeshDesc {      // 0x50 [N instanceSubMeshDesc] [V stride 0xb50a68]
    uint8_t               pad_00[8];
    uint32_t              m_subMeshRefIndex;   // +0x08 [N m_subMeshRef.m_index]
    uint8_t               pad_0c[4];
    int32_t               m_numStreams;        // +0x10 [N]
    uint8_t               pad_14[4];
    Unk_VertexStreamDesc* m_aStream;           // +0x18 instance streams (0x18 each)
    uint8_t               pad_20[9];
    int8_t                m_layerIndex;        // +0x29 [N]
    uint8_t               pad_2a[2];
    int32_t               m_lodIndex;          // +0x2c [N]
    uint8_t               pad_30[0x20];
};
struct Mgi_Instance {                 // one entry of the instance array
    uint8_t                  pad_00[0x30];
    Mgi_InstanceSubMeshDesc* m_aSubMesh;   // +0x30 indexed by subMeshIndex
};
struct Mgi_SubMeshDesc {              // the sub-mesh being instanced (sixth argument)
    uint8_t               pad_00[8];
    void*                 m_08;                // +0x08 loaded as a fourth argument of sub_0b57680
    uint8_t               pad_10[2];
    uint8_t               m_12;                // +0x12 clears technique bits 0..5 (except 4 [V])
    uint8_t               m_13;                // +0x13 copied to m_240
    uint8_t               m_14;                // +0x14 clears bits 3 and 5
    uint8_t               m_15;                // +0x15 clears bits 0 and 1
    uint8_t               m_16;                // +0x16 clears bit 2
    uint8_t               m_17;                // +0x17 clears bit 4
    uint8_t               m_18;                // +0x18 clears bit 1
    uint8_t               pad_19[3];
    uint32_t              m_numVertexes;       // +0x1c [N m_numVertexes] vertexes per instance
    uint32_t              m_numIndexes;        // +0x20
    int32_t               m_numStreams;        // +0x24 vertex streams
    int32_t               m_numInstanceStreams;   // +0x28 [N numInstanceStreams]
    uint8_t               pad_2c[4];
    Unk_VertexStreamDesc* m_aStream;           // +0x30 (0x18 each)
    uint8_t               pad_38[8];
    const void*           m_pIndexes;          // +0x40 16-bit indexes
    uint8_t               pad_48[0x20];
    uint32_t              m_68;                // +0x68 capacity of the scope-5 constant-buffer pool
};
struct Mgi_SubMeshModel {             // [N pSubMeshModel]
    uint8_t           pad_000[0x40];
    Unk_NgenMaterial* m_pMaterial;    // +0x40 [N GetMaterial()]
    uint8_t           pad_048[0x100];
    Unk_NgenMatParam* m_passes[32];   // +0x148
};
// The vertex-stream set as built on the stack here: one more word after the shared struct.
struct Mgi_StreamSet {
    Unk_VertexStreamSet m_set;
    void*               m_888;        // +0x888 the tenth argument (UNRESOLVED role)
};

static const int32_t kMaxInstanceStreams = 16;   // [N] value [V 0xb50ff7]

static inline uint64_t MgiBit(uint64_t m, uint64_t bit, bool on)
{
    return on ? (m | bit) : (m & ~bit);
}
// Equality as inlined for the instance-parameter names [V 0xb51908..0xb51ad8].
static inline bool MgiStrEq(const char* a, const char* b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

// First instance-stream attribute with a semantic (definition byte 0) [V 0xb51b40..0xb51b9a].
static inline bool MgiFindAttr(const Unk_VertexStreamDesc* odesc, int64_t numStreams, uint32_t semantic,
                               int64_t* pStream, int64_t* pAttr)
{
    for (int64_t s = 0; s < numStreams; ++s)
        for (int64_t a = 0; a < odesc[s].m_numAttributes; ++a)
            if ((uint8_t)odesc[s].m_pAttrDefs[a] == semantic) {
                *pStream = s;
                *pAttr = a;
                return true;
            }
    return false;
}

// @func 0x00b50600
// 'Create' [N assert function] of an instanced sub-mesh: technique bits from the prototype flags
// and the sub-mesh, the index buffer, the material passes of the model, the vertex streams (the
// sub-mesh streams plus an error stream) checked against each instance's streams, the vertex
// layouts, the per-instance index buffer and, per technique and shader stage, one structured
// buffer per slot: scope-7 buffers are filled from the instance streams (the parameter name picks
// the attribute semantic), the others are left empty.  Then the LOD / technique bits from the
// passes and the two constant-buffer pools.  No callers (an indirect use [I]).
// self+0x244 / +0x248 hold m_lodIndex / m_layerIndex [N assert texts] (m_244 / m_lod in render.h).
void sub_0b50600(Unk_InstancedSubMesh* self, void* pDevice, int32_t subMeshIndex,
                 const Mgi_PrototypeDesc* pPrototypeDesc, void* unused5, const Mgi_SubMeshDesc* pDesc,
                 const Mgi_SubMeshModel* pSubMeshModel, int32_t numInstances,
                 const Mgi_Instance* const* ppInstances, void* a10)
{
    (void)unused5;   // r8 is never read
    self->m_magic = 0xdeadbeef;
    self->m_instanceBase = subMeshIndex;
    RECON_ASSERT(pSubMeshModel, "pSubMeshModel", MGI_FILE, "Create", 0x42);
    RECON_ASSERT(pSubMeshModel->m_pMaterial, "pSubMeshModel->GetMaterial()", MGI_FILE, "Create", 0x43);
    *(const Mgi_SubMeshDesc**)((uint8_t*)self + 0x6e0) = pDesc;

    // Technique bits.
    const uint8_t* f = pPrototypeDesc->m_pFlags;
    uint64_t m = self->m_techMask[0];
    m = MgiBit(m, 8, !f[9]);
    m = MgiBit(m, 2, f[2] != 0);
    m = MgiBit(m, 1, f[6] != 0);
    m = MgiBit(m, 4, f[0xa] != 0);
    self->m_techMask[0] = m;
    m = MgiBit(m, 0x10, !f[9] && f[7]);
    m = MgiBit(m, 0x20, !f[9]);
    m |= 0x7f00;
    self->m_techMask[0] = m;
    m = MgiBit(m, 8, (m & 8) && !(pDesc->m_14 | pDesc->m_12));
    self->m_techMask[0] = m;
    m = MgiBit(m, 2, (m & 2) && !pDesc->m_12 && !pDesc->m_15 && !pDesc->m_18);
    self->m_techMask[0] = m;
    m = MgiBit(m, 1, (m & 1) && !(pDesc->m_15 | pDesc->m_12));
    self->m_techMask[0] = m;
    m = MgiBit(m, 4, (m & 4) && !(pDesc->m_16 | pDesc->m_12));
    self->m_techMask[0] = m;
    m = MgiBit(m, 0x10, (m & 0x10) && !(pDesc->m_17 | pDesc->m_12));
    self->m_techMask[0] = m;
    m = MgiBit(m, 0x20, (m & 0x20) && !(pDesc->m_14 | pDesc->m_12));
    self->m_techMask[0] = m;

    // Index buffer.
    self->m_240 = pDesc->m_13 != 0;
    self->m_04 = (uint32_t)numInstances;
    self->m_numIndexes = pDesc->m_numIndexes;
    self->m_vertexesPerInstance = pDesc->m_numVertexes;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x10;
    sub_0b493f0(&self->m_indexBuffer, (Unk_GfxDevice*)pDevice, &ctx, pDesc->m_pIndexes, (pDesc->m_numIndexes * 2 + 3) & ~3u, 9, 1,
                0x39);
    sub_0b2db90(&self->m_indexBuffer, "instanced-submesh-index-buffer");
    self->m_numStreams = 0;
    self->m_streams = NULL;
    self->m_pMaterial = pSubMeshModel->m_pMaterial;
    for (uint64_t t = 0; t < 32; ++t)
        self->m_passes[t] = pSubMeshModel->m_passes[t];
    self->m_244 = -1;
    for (int64_t i = 0; i < numInstances; ++i) {
        const Mgi_InstanceSubMeshDesc* inst = &ppInstances[i]->m_aSubMesh[subMeshIndex];
        if (i == 0) {
            self->m_244 = inst->m_lodIndex;
            self->m_lod = inst->m_layerIndex;
        } else {
            RECON_ASSERT(self->m_244 == inst->m_lodIndex, "m_lodIndex == instanceSubMeshDesc.m_lodIndex", MGI_FILE,
                         "Create", 0x92);
            RECON_ASSERT(self->m_lod == inst->m_layerIndex, "m_layerIndex == instanceSubMeshDesc.m_layerIndex",
                         MGI_FILE, "Create", 0x93);
        }
    }

    // Vertex streams of the sub-mesh (CreateAndAddStream, vertex-stream.h, inlined).
    Mgi_StreamSet set;
    set.m_set.m_streamCount = 0;
    set.m_set.m_errorStreamIdx = -1;
    for (uint64_t e = 0; e < 16; ++e)
        memset(&set.m_set.m_elements[e], 0, 0x24);
    set.m_888 = a10;
    for (int32_t k = 0; k < pDesc->m_numStreams; ++k) {
        RECON_ASSERT(set.m_set.m_streamCount < 32, "m_streamCount < kMaxVertexStreams",
                     ".\\ndlib/render/ngen/vertex-stream.h", "CreateAndAddStream", 0x90);
        sub_0b56b70(&set.m_set.m_streams[set.m_set.m_streamCount], pDevice, &pDesc->m_aStream[k], 9, 1);
        ++set.m_set.m_streamCount;
    }

    // Instance streams: all instances must agree with the first one.
    Unk_VertexStreamDesc odesc[kMaxInstanceStreams];
    memset(odesc, 0, sizeof(odesc));
    const int64_t numInstanceStreams = pDesc->m_numInstanceStreams;
    RECON_ASSERT(numInstanceStreams < kMaxInstanceStreams, "numInstanceStreams < kMaxInstanceStreams", MGI_FILE,
                 "Create", 0xa6);
    for (int32_t i = 0; i < numInstances; ++i) {
        const Mgi_InstanceSubMeshDesc* inst = &ppInstances[i]->m_aSubMesh[subMeshIndex];
        RECON_ASSERT(inst->m_subMeshRefIndex == pPrototypeDesc->m_aSubMeshRef[subMeshIndex].m_index,
                     "instanceSubMeshDesc.m_subMeshRef.m_index == pPrototypeDesc->m_aSubMeshRef[subMeshIndex].m_index",
                     MGI_FILE, "Create", 0xaf);
        RECON_ASSERT(inst->m_numStreams == (int32_t)numInstanceStreams,
                     "instanceSubMeshDesc.m_numStreams == numInstanceStreams", MGI_FILE, "Create", 0xb0);
        if (inst->m_numStreams <= 0)
            continue;
        if (i == 0) {
            for (int64_t s = 0; s < inst->m_numStreams; ++s)
                odesc[s] = inst->m_aStream[s];
            continue;
        }
        for (int64_t s = 0; s < inst->m_numStreams; ++s) {
            const Unk_VertexStreamDesc& nd = inst->m_aStream[s];
            const Unk_VertexStreamDesc& od = odesc[s];
            RECON_ASSERT(nd.m_numAttributes == od.m_numAttributes,
                         "ndesc.GetNumAttributes() == odesc.GetNumAttributes()", MGI_FILE, "Create", 0xc2);
            RECON_ASSERT(nd.m_stride == od.m_stride, "ndesc.GetStride() == odesc.GetStride()", MGI_FILE, "Create",
                         0xc3);
            RECON_ASSERT(nd.m_size / nd.m_stride == od.m_size / od.m_stride,
                         "ndesc.GetNumVertexes() == odesc.GetNumVertexes()", MGI_FILE, "Create", 0xc4);
            RECON_ASSERT(nd.m_size / nd.m_stride == self->m_vertexesPerInstance,
                         "ndesc.GetNumVertexes() == m_numVertexes", MGI_FILE, "Create", 0xc5);
            RECON_ASSERT(nd.m_size == od.m_size, "ndesc.GetStreamSize() == odesc.GetStreamSize()", MGI_FILE,
                         "Create", 0xc6);
            for (int64_t a = 0; a < nd.m_numAttributes; ++a) {
                const uint8_t* ndef = (const uint8_t*)&nd.m_pAttrDefs[a];
                const uint8_t* odef = (const uint8_t*)&od.m_pAttrDefs[a];
                RECON_ASSERT(ndef[0] == odef[0], "ndef.m_attrType == odef.m_attrType", MGI_FILE, "Create", 0xcc);
                RECON_ASSERT(ndef[1] == odef[1], "ndef.m_byteOffset == odef.m_byteOffset", MGI_FILE, "Create",
                             0xcd);
                RECON_ASSERT(ndef[2] == odef[2], "ndef.m_byteSize == odef.m_byteSize", MGI_FILE, "Create", 0xce);
                RECON_ASSERT(ndef[3] == odef[3], "ndef.m_format == odef.m_format", MGI_FILE, "Create", 0xcf);
            }
        }
    }

    CreateErrorStream(&set.m_set, pDevice, self->m_vertexesPerInstance);
    self->m_streams = sub_0b56f50(&set.m_set, &self->m_numStreams);
    for (int64_t i = 0; i < self->m_numStreams; ++i) {
        Unk_VertexStream* st = &self->m_streams[i];
        RECON_ASSERT(st->m_stride <= 16, "m_aVertexStream[i].GetStride() <= 16", MGI_FILE, "Create", 0xde);
        const uint32_t* pSize = sub_0b43550(&st->m_vtxBuf.m_pMemory);
        RECON_ASSERT(*pSize == self->m_streams[i].m_stride * self->m_streams[i].m_numVertexes,
                     "m_aVertexStream[i].GetBufferSize() == m_aVertexStream[i].GetStreamSize()", MGI_FILE, "Create",
                     0xdf);
    }
    // UNRESOLVED: rcx = pDesc->m_08 is loaded for this call, which reads only three arguments.
    sub_0b57680(&set.m_set, self->m_layouts, (Unk_ShaderWithInputs* const*)self->m_passes);

    // Per-instance index buffer (4 bytes per instance) and its view.
    Unk_AllocContext ibCtx;
    ibCtx.field_00 = 0x10;
    const uint64_t ibDesc[2] = { 0x800000000ull | (uint32_t)(self->m_04 << 2), 0x40002 };
    sub_0b43500(&self->m_hIndexBuf, (Unk_GfxDevice*)pDevice, &ibCtx, ibDesc, NULL, 0x2a, 1);
    sub_0b43a10(&self->m_hIndexTex, (Unk_GfxDevice*)pDevice, self->m_hIndexBuf, 0x2a);

    // Instance structured buffers per technique and stage (vertex, pixel).
    for (uint64_t t = 0; t < 32; ++t) {
        const Unk_NgenMatParam* pass = self->m_passes[t];
        if (!pass)
            continue;
        const Unk_NgenShaderInfo* shaders[2] = { pass->m_08->m_28, pass->m_10->m_28 };
        for (uint64_t v = 0; v < 2; ++v) {
            const Unk_NgenShaderInfo* pShaderInfo = shaders[v];
            const uint32_t numSlots = *(const uint32_t*)((const uint8_t*)pShaderInfo + 0x10);
            if (numSlots == 0)
                continue;
            Unk_StructuredBuffer* bufs = (Unk_StructuredBuffer*)operator new[]((uint64_t)numSlots << 5);
            memset(bufs, 0, (uint64_t)numSlots << 5);
            Unk_InstStructuredBufferArray* arr = &self->m_aInstanceBufferInfo.m_a[t].m_bufs[v];
            arr->m_data = bufs;
            arr->m_size = *(const uint32_t*)((const uint8_t*)pShaderInfo + 0x10);
            for (uint64_t k = 0; k < pShaderInfo->m_50; ++k) {
                const uint32_t iSlot = pShaderInfo->m_60[k] - pShaderInfo->m_30;
                const Unk_CBufferInfo* ci = pShaderInfo->m_58[k];
                RECON_ASSERT(iSlot < *(const uint32_t*)((const uint8_t*)pShaderInfo + 0x10),
                             "iSlot < pShaderInfo->m_numStructuredBufferSlots", MGI_FILE, "Create", 0x103);
                if (*(const uint32_t*)ci->m_08 != 7) {
                    const uint32_t memType = 0x10;
                    sub_0b52080(&arr->m_data[(int32_t)iSlot], pDevice, &memType, ci->m_size, (int64_t)numInstances,
                                2, NULL);
                    continue;
                }
                const uint64_t structSize = ci->m_size;
                RECON_ASSERT(structSize, "structSize > 0", MGI_FILE, "Create", 0x10a);
                const uint64_t bytes = structSize * (int64_t)numInstances;
                Unk_AllocContext dataCtx;
                dataCtx.field_00 = 8;
                uint8_t* pData = (uint8_t*)sub_0c812c0((int64_t)(int32_t)self->m_vertexesPerInstance * bytes,
                                                       &dataCtx, 0x10);
                RECON_ASSERT(pData, "pData", MGI_FILE, "Create", 0x10d);
                memset(pData, 0, (int64_t)(int32_t)self->m_vertexesPerInstance * bytes);
                for (uint64_t p = 0; p < ci->m_numVars; ++p) {
                    const Unk_CBufferVar* constantInfo = &ci->m_pVars[p];
                    const char* name = constantInfo->m_pName;
                    uint32_t semantic;
                    if (MgiStrEq(name, "basis3Direct")) {
                        semantic = 9;
                    } else if (MgiStrEq(name, "basis3Indirect")) {
                        semantic = 8;
                    } else if (MgiStrEq(name, "basis3WorldSpaceLightDirection")) {
                        semantic = 0xa;
                    } else if (MgiStrEq(name, "uv2")) {
                        semantic = 5;
                    } else if (MgiStrEq(name, "errorColor")) {
                        semantic = 0xf;
                    } else {
                        RECON_ASSERTF(false, "false", MGI_FILE, "Create", 0x11d,
                                      "Found unsupported instance parameter with name '%s'\n", name);
                        semantic = 0;
                    }
                    // The instance stream and attribute with this semantic; none: no data.
                    int64_t s, a;
                    if (!MgiFindAttr(odesc, numInstanceStreams, semantic, &s, &a))
                        continue;
                    const uint8_t* def = (const uint8_t*)&odesc[s].m_pAttrDefs[a];
                    const uint64_t attrStride = odesc[s].m_stride;
                    for (int32_t i = 0; i < numInstances; ++i) {
                        const uint8_t* src =
                            (const uint8_t*)ppInstances[i]->m_aSubMesh[subMeshIndex].m_aStream[s].m_pData;
                        if (constantInfo->m_size < (int8_t)def[2])
                            RECON_ASSERT(false, "constantInfo.m_size >= def.m_byteSize", MGI_FILE, "Create", 0x131);
                        const uint8_t format = def[3];
                        // INFERRED: 2, 6, 16, 41 are kR32f, kRg32f, kRgb32f, kRgba32f in the assert's order.
                        if (!(format == 2 || format == 6 || format == 16 || format == 41))
                            RECON_ASSERT(false,
                                         "def.m_format == ndgi::kR32f || def.m_format == ndgi::kRg32f || "
                                         "def.m_format == ndgi::kRgb32f || def.m_format == ndgi::kRgba32f",
                                         MGI_FILE, "Create", 0x133);
                        for (int64_t vtx = 0; vtx < (int32_t)self->m_vertexesPerInstance; ++vtx) {
                            const int32_t row = (int32_t)self->m_vertexesPerInstance * i + (int32_t)vtx;
                            uint8_t* dst = pData + (int64_t)row * structSize + constantInfo->m_offset;
                            memset(dst, 0, constantInfo->m_size);
                            memcpy(dst, src + (int8_t)def[1], (int8_t)def[2]);
                            src += attrStride;
                        }
                    }
                }
                const uint32_t memType = 0x10;
                sub_0b52080(&arr->m_data[(int32_t)iSlot], pDevice, &memType, structSize,
                            (int64_t)(int32_t)self->m_vertexesPerInstance * (int64_t)numInstances, 1, pData);
                if (pData)
                    sub_0c81070(pData);
            }
        }
    }

    // LOD and technique bits from the passes.
    uint32_t passBits = 0;
    for (uint64_t t = 0; t < 32; ++t)
        if (self->m_passes[t])
            passBits |= self->m_passes[t]->m_00 | self->m_passes[t]->m_04;
    if (self->m_lod == -1)
        self->m_lod = (int32_t)(passBits << 1) >> 31;
    m = self->m_techMask[0];
    m = MgiBit(m, 0x400, self->m_passes[22] != NULL);
    m = MgiBit(m, 0x800, self->m_passes[29] != NULL);
    m = MgiBit(m, 0x4000, self->m_passes[17] != NULL);
    m = MgiBit(m, 0x100, (passBits & 0x100) != 0);
    m = MgiBit(m, 0x200, (passBits & 0x20000000) != 0);
    m = MgiBit(m, 0x2000, self->m_passes[16] != NULL);
    self->m_techMask[0] = m;

    // Constant-buffer pools of scopes 3 and 5 (sub_0b52150 inlined twice).
    sub_0b62040(&self->m_cbScope3, 3, pPrototypeDesc->m_30);
    sub_0b52150(self, pDevice, &self->m_cbScope3, 3, 2);
    sub_0b62040(&self->m_cbScope5, 5, pDesc->m_68);
    sub_0b52150(self, pDevice, &self->m_cbScope5, 5, 2);
}

// File-local: a memory-type word held in a temporary (a class-type temporary gets an 8-aligned
// slot, as at 0xb52095).  UNRESOLVED: the original memory-type class.
struct MgiMemTypeTemp {
    uint32_t value;
    const uint32_t* Ptr() const { return &value; }
};

// @func 0x00b52080
// Create (structured-buffer.h, inlined header) [N assert function 'Create'].  Caller: sub_0b50600.
void sub_0b52080(Unk_StructuredBuffer* self, void* pDevice, const uint32_t* pMemType, uint64_t stride,
                 uint64_t count, uint16_t a, const void* pInit)
{
    self->m_stride = stride;
    self->m_count  = count;
    // The memory type is copied into a temporary whose address is passed: the image gives it
    // its own 8-aligned slot (rbp-0x18; a plain local sits at rbp-0x14) [V 0xb52095].
    self->m_hBuffer = sub_0b49580(pDevice, MgiMemTypeTemp{ *pMemType }.Ptr(), (uint32_t)stride, (uint32_t)count, a,
                                  pInit);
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

// Instance link of a structured-buffer variable (the variable's +0x28) [V 0xb52a16..0xb52af6];
// file-local view.  m_paramType [N assert text].
struct Mgi_ParamLink {
    uint8_t  pad_00[0xc];
    uint32_t m_0c;          // +0x0c slot in the 0x38-byte per-instance record (7 pointers)
    uint32_t m_10;          // +0x10 byte offset in the slot's data
    uint32_t m_14;          // +0x14 bytes available there
    uint8_t  pad_18[4];
    int32_t  m_paramType;   // +0x1c 1 = kInstanceParameter [N]
};

// @func 0x00b527f0
// Name: UpdateInstanceStructuredBuffers [string-evidence: assert function name].  For the vertex
// and pixel shader infos of technique techId: every structured-buffer info (type != 7) gets
// per-frame memory in the technique's instance buffer; for each listed instance every variable is
// filled with its default value, then with the instance's data (slot pLink->m_0c of the 0x38-byte
// record of that instance in pInstData), at most pLink->m_14 bytes.  Caller: sub_0b52c20.
// The original returns nothing (rax holds the loop count 2 at the end); render.h declared a bool.
void UpdateInstanceStructuredBuffers(Unk_InstancedSubMesh* self, Unk_GfxContext* pCtx, uint32_t techId,
                                     void* pInstData, const int32_t* pIndexes, int32_t count)
{
    const Unk_NgenShaderInfo* infos[2];
    infos[0] = self->m_passes[techId]->m_08->m_28;
    infos[1] = self->m_passes[techId]->m_10->m_28;
    sub_0b965d0();   // UNRESOLVED: called with the sub-mesh still in rdi; the result is not used.
    for (uint64_t k = 0; k < 2; ++k) {
        const Unk_NgenShaderInfo* pInfo = infos[k];
        if (*(const uint32_t*)pInfo->pad_10 == 0 || pInfo->m_50 == 0)
            continue;
        for (uint64_t j = 0; j < pInfo->m_50; ++j) {
            const Unk_CBufferInfo* pBuf = pInfo->m_58[j];
            if (*(const uint32_t*)pBuf->m_08 == 7)
                continue;
            const Unk_InstStructuredBufferArray& arr = self->m_aInstanceBufferInfo.m_a[techId].m_bufs[k];
            void* hInstanceVectorBuffer = arr.m_data[(int32_t)(pInfo->m_60[j] - pInfo->m_30)].m_hBuffer;
            RECON_ASSERT(hInstanceVectorBuffer, "hInstanceVectorBuffer.Valid()", MGI_FILE,
                         "UpdateInstanceStructuredBuffers", 0x233);
            const uint64_t size = *(const uint64_t*)sub_0b43550(&hInstanceVectorBuffer);
            uint8_t* pConstData = (uint8_t*)sub_0b436b0(&hInstanceVectorBuffer, (uint32_t)size, NULL);
            RECON_ASSERT(pConstData, "pConstData", MGI_FILE, "UpdateInstanceStructuredBuffers", 0x237);
            for (int32_t i = 0; i < count; ++i) {
                const int64_t inst = pIndexes[i];
                uint8_t* pDst = pConstData + (uint32_t)(pBuf->m_size * (uint32_t)inst);
                for (uint32_t p = 0; p < pBuf->m_numVars; ++p) {
                    const Unk_CBufferVar* pVar = &pBuf->m_pVars[p];
                    uint8_t* pVarDst = pDst + pVar->m_offset;
                    const uint32_t varSize = (uint32_t)pVar->m_size;
                    if (pVar->m_pDefault)
                        memcpy(pVarDst, pVar->m_pDefault, varSize);
                    const Mgi_ParamLink* pLink = *(const Mgi_ParamLink* const*)&pVar->m_24[4];
                    RECON_ASSERTF(pLink, "pLink", MGI_FILE, "UpdateInstanceStructuredBuffers", 0x24b,
                                  "Cannot update structured buffer containing non-instance parameters!");
                    RECON_ASSERTF(pLink->m_paramType == 1, "pLink->m_paramType == kInstanceParameter", MGI_FILE,
                                  "UpdateInstanceStructuredBuffers", 0x24c, "Parameter type must be 'instance'");
                    const uint8_t* pSrc = ((uint8_t* const*)((const uint8_t*)pInstData + inst * 0x38))[pLink->m_0c];
                    if (pSrc) {
                        memcpy(pVarDst, pSrc + pLink->m_10, varSize < pLink->m_14 ? varSize : pLink->m_14);
                    } else {
                        const int64_t sem = *(const int32_t*)pVar->m_24;
                        RECON_ASSERTF(false, "false", MGI_FILE, "UpdateInstanceStructuredBuffers", 0x25a,
                                      "Warning: Missing constant data for %s (tag='%s', semantic='%s')\n",
                                      pVar->m_pName, *(const char* const*)pVar->m_08,
                                      (uint64_t)sem <= 0x81 ? g_14f0dd0[sem] : "UNKNOWN_SEMANTIC");
                    }
                }
            }
            sub_0b437d0(&hInstanceVectorBuffer, pCtx, pConstData, (uint32_t)size);
        }
    }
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
            if (sub_0b799c0(g->m_meshes[i], (uint32_t)v)) {
                g->m_perView[v][g->m_perViewCount[v]] = g->m_meshes[i];
                g->m_perViewCount[v]++;
            }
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

// Per-instance record read by UpdateInstanceStructuredBuffers (0x38 bytes: seven data pointers
// selected by a variable's link); allocated per frame by UpdateConstants.  The inline
// constructor clears it (compiled as a memset over the array).  File-local view.
struct Mgi_InstData {
    Mgi_InstData() { for (int i = 0; i < 7; ++i) m_slots[i] = NULL; }
    void* m_slots[7];   // [1] the 0x330-byte block, [3] the 16 matrix rows [V 0xb53faf..0xb53fc6]
};
// Per-instance 0x330-byte block: a copy of g_1a79d60 with +0x00 / +0x04 and the LUT scale / bias
// at +0x50 / +0x60 replaced [V 0xb53f49..0xb53fa6].  File-local view of Unk_NgenMeshBlock330.
struct Mgi_InstBlock {
    float     m_00;
    float     m_04;
    uint8_t   pad_08[0x48];
    Unk_Vec4f m_50;
    Unk_Vec4f m_60;
    uint8_t   pad_70[0x2c0];
};
// Per-instance matrices, 16 rows (0x100 bytes) [V 0xb53d39..0xb53f17].  File-local view.
struct Mgi_InstMatrices {
    Unk_Vec4f m_rows[16];
};
// The view parameters UpdateConstants reads (the job's Execute argument b) [V 0xb53cb7, 0xb53dc8,
// 0xb53f56].  File-local view.
struct Mgi_ViewParams {
    uint8_t   pad_000[0x80];
    Unk_Vec4f m_80[4];
    uint8_t   pad_0c0[0x40];
    Unk_Vec4f m_100[4];
    uint8_t   pad_140[0x220];
    Unk_Vec4f m_360;
};

// v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3] (summed in that order).
static inline __m128 Mgi_RowTimes(__m128 v, const __m128* m)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m[0]), _mm_mul_ps(UnkV_Splat1(v), m[1]));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m[2]), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat3(v), m[3]), r);
}
// v.x * a + v.y * b + v.z * c.
static inline __m128 Mgi_Row3Times(__m128 v, __m128 a, __m128 b, __m128 c)
{
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), c),
                      _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), a), _mm_mul_ps(UnkV_Splat1(v), b)));
}
// 4x4 transpose (unpcklps / unpckhps, then unpcklpd / unpckhpd).
static inline void Mgi_Transpose(__m128 a, __m128 b, __m128 c, __m128 d, __m128* out)
{
    const __m128 ab0 = _mm_unpacklo_ps(a, b), ab1 = _mm_unpackhi_ps(a, b);
    const __m128 cd0 = _mm_unpacklo_ps(c, d), cd1 = _mm_unpackhi_ps(c, d);
    out[0] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(ab0), _mm_castps_pd(cd0)));
    out[1] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(ab0), _mm_castps_pd(cd0)));
    out[2] = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(ab1), _mm_castps_pd(cd1)));
    out[3] = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(ab1), _mm_castps_pd(cd1)));
}
// Words of a mesh object read here (inside Unk_NgenMeshPrimary::pad_b4, render.h): +0xb8 LUT name
// id (sub_0ab2f00) and +0xc4 instance index (mask bit) [V 0xb53a5e, 0xb53f30].  INFERRED types.
static inline uint32_t Mgi_MeshLutId(const Unk_NgenMesh* m) { return *(const uint32_t*)((const uint8_t*)m + 0xb8); }
static inline uint32_t Mgi_MeshIndex(const Unk_NgenMesh* m) { return *(const uint32_t*)((const uint8_t*)m + 0xc4); }

// @func 0x00b538d0
// Name: UpdateConstants [string-evidence: assert function name].  For the draw-list range
// [start, end) of instanced drawables: builds per-frame arrays (memory context 0x34) with one
// entry per mesh of the collection: visibility (mask bit +0xc4 of pMask, then the box against
// the planes pPlanes when given), and for visible meshes a 0x330-byte block (a copy of
// g_1a79d60 with a depth scale / offset from the view's +0x360 and the mesh's LUT scale / bias)
// and 16 matrix rows: view +0x100 times the transposed mesh rows, view +0x80 times them, the
// transposed mesh rows, and the transposed mesh rows translated by minus the camera position.
// Then every drawable of the range collects its visible instances (sub_0b53160).
// Caller: Unk_MeshInstConstJob::Execute (0xb54320).
void UpdateConstants(Unk_MeshInstGroup* pGroup, void* a, void* b, void* a5, void* a8,
                     Unk_DrawItemTable* pItems, int32_t start, int32_t end)
{
    Unk_GfxContext* pCtx = (Unk_GfxContext*)a;
    const Mgi_ViewParams* pView = (const Mgi_ViewParams*)b;
    const Unk_NgenPlaneSet* pPlanes = (const Unk_NgenPlaneSet*)a5;
    const uint32_t* pMask = (const uint32_t*)a8;
    if (start == end || pGroup->m_numMeshes == 0)
        return;
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x34;
    Unk_MeshInstEntry* pEntries = new (&ctx1) Unk_MeshInstEntry[pGroup->m_numMeshes];
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x34;
    Mgi_InstData* pInstData = new (&ctx2) Mgi_InstData[pGroup->m_numMeshes];
    Unk_AllocContext ctx3;
    ctx3.field_00 = 0x34;
    Mgi_InstMatrices* pMatrices = new (&ctx3) Mgi_InstMatrices[pGroup->m_numMeshes];
    Unk_AllocContext ctx4;
    ctx4.field_00 = 0x34;
    Mgi_InstBlock* pBlocks = new (&ctx4, 0x10) Mgi_InstBlock[pGroup->m_numMeshes];

    for (int64_t i = 0; i < pGroup->m_numMeshes; ++i) {
        const Unk_NgenMesh* pMesh = pGroup->m_meshes[i];
        const uint32_t index = Mgi_MeshIndex(pMesh);
        uint32_t bit = 1;
        if (pMask)
            bit = pMask[index >> 5] & (1u << (index & 31));
        bool visible = bit != 0;
        if (pPlanes && bit != 0) {
            Unk_Vec4f mn = pMesh->m_90;
            Unk_Vec4f mx = pMesh->m_a0;
            visible = sub_0b79850(&mn, &mx, pPlanes, pMesh->m_50) && visible;
        }
        pEntries[i].m_index = (int32_t)index;
        pEntries[i].m_visible = visible;
        if (!visible) {
            for (int s = 0; s < 6; ++s)
                pInstData[i].m_slots[s] = NULL;
            continue;
        }

        // Translation by minus the camera position (sub_09b1f00() +0xd8, +0x230).
        const uint8_t* pFrame = *(const uint8_t* const*)(sub_09b1f00() + 0xd8);
        const __m128 e0 = _mm_set_ss(1.0f);
        const __m128 e1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        const __m128 e2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        const __m128 w1 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        const __m128 t = _mm_blend_ps(_mm_sub_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)(pFrame + 0x230))),
                                      w1, 8);
        const __m128 r0 = UnkR_Load(pMesh->m_50[0]);
        const __m128 r1 = UnkR_Load(pMesh->m_50[1]);
        const __m128 r2 = UnkR_Load(pMesh->m_50[2]);
        const __m128 r3 = UnkR_Load(pMesh->m_50[3]);
        const __m128 zero = _mm_setzero_ps();
        const __m128 w0 = _mm_blend_ps(Mgi_Row3Times(r0, e0, e1, e2), zero, 8);
        const __m128 w1r = _mm_blend_ps(Mgi_Row3Times(r1, e0, e1, e2), zero, 8);
        const __m128 w2 = _mm_blend_ps(Mgi_Row3Times(r2, e0, e1, e2), zero, 8);
        const __m128 w3 = _mm_blend_ps(_mm_add_ps(t, Mgi_Row3Times(r3, e0, e1, e2)), w1, 8);
        __m128 mt[4];
        Mgi_Transpose(_mm_blend_ps(r0, zero, 8), _mm_blend_ps(r1, zero, 8), _mm_blend_ps(r2, zero, 8),
                      _mm_blend_ps(r3, w1, 8), mt);
        __m128 wt[4];
        Mgi_Transpose(w0, w1r, w2, w3, wt);

        Mgi_InstMatrices* pM = &pMatrices[i];
        for (int k = 0; k < 4; ++k)
            UnkR_Store(pM->m_rows[k], Mgi_RowTimes(UnkR_Load(pView->m_100[k]), mt));
        for (int k = 0; k < 4; ++k)
            UnkR_Store(pM->m_rows[4 + k], Mgi_RowTimes(UnkR_Load(pView->m_80[k]), mt));
        for (int k = 0; k < 4; ++k)
            UnkR_Store(pM->m_rows[8 + k], mt[k]);
        for (int k = 0; k < 4; ++k)
            UnkR_Store(pM->m_rows[12 + k], wt[k]);

        Unk_LutScaleBias lut;
        lut.m_view = NULL;
        sub_0ab2f00(&lut, Mgi_MeshLutId(pGroup->m_meshes[i]));
        Mgi_InstBlock* pBlock = &pBlocks[i];
        memcpy(pBlock, &g_1a79d60, sizeof(Mgi_InstBlock));
        const float zn = pView->m_360.m[0];
        const float scale = -1.0f / (pView->m_360.m[1] - zn);
        pBlock->m_00 = scale;
        pBlock->m_04 = 1.0f - zn * scale;
        pBlock->m_50 = lut.m_scale;
        pBlock->m_60 = lut.m_bias;
        pInstData[i].m_slots[0] = NULL;
        pInstData[i].m_slots[1] = pBlock;
        pInstData[i].m_slots[2] = NULL;
        pInstData[i].m_slots[3] = pM;
        pInstData[i].m_slots[4] = NULL;
        pInstData[i].m_slots[5] = NULL;
    }

    for (uint32_t i = (uint32_t)start; i < (uint32_t)end; ++i) {
        const int32_t idx = (int32_t)i;
        Unk_InstancedSubMeshDrawable* pDrawable =
            (Unk_InstancedSubMeshDrawable*)pItems->m_pages[idx / 1024][idx - (idx / 1024) * 1024].m_pDrawable;
        RECON_ASSERT(pDrawable->m_pInstancedSubMesh, "pDrawable->m_pInstancedSubMesh", MGI_FILE, "UpdateConstants",
                     0x399);
        RECON_ASSERT(pDrawable->m_pInstancedSubMesh->m_magic == 0xdeadbeef,
                     "pDrawable->m_pInstancedSubMesh->m_magic == 0xdeadbeef", MGI_FILE, "UpdateConstants", 0x39a);
        sub_0b53160(pDrawable, pCtx, pInstData, pEntries, pGroup->m_numMeshes, pMask);
    }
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
