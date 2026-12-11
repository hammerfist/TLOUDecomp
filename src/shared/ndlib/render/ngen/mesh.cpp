// shared/src/ndlib/render/ngen/mesh.cpp (TU 1330, 0xb6d3f0..0xb7a7ac, 146 functions).
// Reconstruction by render-3 (parts 1 and 2: 121 of 146 functions; the 25 not reconstructed are
// listed in docs/subsystems/ndlib-render.md).  Path from the assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/mesh.cpp'
// (unique-cpp-path-string).
//
// Mesh deformers.  A mesh object (Unk_NgenMesh, unk/render.h) holds an array of 0x390-byte
// sub-meshes (Unk_NgenSubMesh below).  A sub-mesh copies its source mesh record (Unk_GeoDescMesh,
// geometry section A) and owns optional GPU deformers, each with a create / discard / dispatch /
// destroy set of functions in this file:
//   +0x260 blend shapes ('Cs_BlendShape-attr1..4', 'Wait: Blend'),
//   +0x268 shape stream (per-frame vertex positions read from '%s/data/shapeStream/test.shapeStream.bin'),
//   +0x270 skinning ('skinning-result-buffer', 'Wait: Skin', function name 'Skin'),
//   +0x278 recompute normals ('recompute-normals-*', 'Wait: MeshNormal', function name 'Deform'),
//   +0x280 wind ('wind-position-result-buffer', 'Wait: Wind', function name 'Deform').
// Every dispatch counts itself in the statistics g_1a75768 (printed by sub_0b6ea40).
//
// Types used only by this TU are file-local (marked "file-local view"); field names are
// placeholders by offset unless an assert or debug-name string gives one.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, g_1524d10, sub_0c812c0, sub_0c84610, Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[]), sub_0c810b0 via ndlib-util.h
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/level.h"            // sub_0c81270
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndlib-io.h"         // Unk_FileSystem, g_1743038, PrefetchFile, sub_037d320
#include "unk/ndlib-fx.h"         // g_1a75f30, sub_0b436b0, sub_0b437d0
#include "unk/render.h"

#define MESH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/mesh.cpp"
#define VERTEX_STREAM_H_FILE ".\\ndlib/render/ngen/vertex-stream.h"

// @func 0x00b6d3f0 sym=_ZL11sub_0b6d3f0PcmPKcz
// @func 0x00b6d4b0 sym=_ZL11sub_0b6d4b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b6d3f0, sub_0b6d4b0)

// ---------------------------------------------------------------------------
// File-local views (types no other TU touches).
// ---------------------------------------------------------------------------

// Two SRT pointers handed to SetCsSrt (16 bytes on the stack) [V 0xb6edb6, 0xb6f35d].
struct Unk_MeshSrt
{
    void* m_00;   // resource descriptors
    void* m_08;   // constant data
};

// Skinning model (the sub-mesh's +0x28; assert text elsewhere in the TU calls it
// m_pSkinningModel).  Built by 0xb6d9f0 (not reconstructed); file-local view.
struct Unk_NgenSkinningModel
{
    uint32_t   m_00;      // +0x00 vertex count [V 0xb6f1e8]
    uint32_t   m_04;      // +0x04 [V 0xb6e863]
    uint8_t    pad_08[0x10];
    void*      m_18;      // +0x18 array, freed with operator delete[] [V 0xb6e2f3]
    Unk_Buffer m_20;      // +0x20 INFERRED: 'skinning-vertex-info-buffer'; view read by Skin
    void*      m_30;      // +0x30 array, freed with operator delete[] [V 0xb6e2d9]
    uint8_t    pad_38[8];
    Unk_Buffer m_40;      // +0x40 INFERRED: 'skinning-influence-buffer'; view read by Skin
    uint8_t    pad_50[3];
    uint8_t    m_53;      // +0x53 compared (result unused) by sub_0b6e2d0
    uint8_t    pad_54[8];
    uint32_t   m_5c;      // +0x5c result stride in bytes [V 0xb6e9b2]
};

// One vertex attribute read by the skinning shader (8 bytes) [V 0xb6e8a6..0xb6e8c4].
struct Unk_NgenSkinAttr
{
    uint16_t m_offset;        // +0x00 attribute byte offset (definition byte 1, sign-extended)
    uint16_t m_format;        // +0x02 definition byte 3
    uint16_t m_stride;        // +0x04 stream stride
    uint16_t m_numVertexes;   // +0x06 stream vertex count
};

// Skinning deformer, 0x70 bytes (new at 0xb73592); file-local view.
struct Unk_NgenSkin
{
    Unk_RwBuffer     m_00;          // +0x00 'skinning-result-buffer' / -texture / -rw-buffer
    uint8_t          pad_18[8];
    uint32_t         m_20;          // +0x20 } 16 bytes copied to the constant buffer by Skin
    uint32_t         m_24;          // +0x24 }
    uint32_t         m_28;          // +0x28 }
    uint32_t         m_2c;          // +0x2c }
    Unk_NgenSkinAttr m_30[3];       // +0x30 position, normal, tangent (semantics 0, 2, 3)
    int32_t          m_48;          // +0x48 number of m_50 entries
    uint8_t          pad_4c[4];
    uint64_t         m_50[3];       // +0x50 stream buffer views
    uint8_t          pad_68[8];
};

// Opaque argument of Skin: only +0x87c is read [V 0xb6f228].  File-local view.
struct Unk_NgenSkinParams
{
    uint8_t  pad_000[0x87c];
    uint32_t m_87c;
};

// Shape stream, 0x40 bytes (new at 0xb73519); file-local view.
struct Unk_NgenShapeStream
{
    uint32_t   m_00;      // +0x00 vertex count
    uint32_t   m_04;      // +0x04 frame count (file word 0)
    uint32_t   m_08;      // +0x08 vertices per frame (file word 1)
    uint32_t   m_0c;      // +0x0c first vertex
    uint32_t   m_10;      // +0x10 frame currently loaded
    uint8_t    pad_14[0xc];
    Unk_Buffer m_20;      // +0x20 'shape-stream-buffer' / -texture
    int32_t    m_30;      // +0x30 file handle (0 none)
    uint8_t    pad_34[0xc];
};

// Recompute-normals deformer data (the deformer's +0x00); file-local view.
struct Unk_NgenRecomputeInfo
{
    uint32_t m_00;
    int32_t  m_04;        // +0x04 vertex count
    uint32_t m_08;        // +0x08 index count
    uint8_t  pad_0c[4];
    void*    m_10;        // +0x10 indices data
    void*    m_18;        // +0x18 valences data
    void*    m_20;        // +0x20 offsets data
    void*    m_28;        // +0x28 mask data
};

// Recompute-normals deformer, 0xc0 bytes (new at 0xb736e4); file-local view.
struct Unk_NgenRecomputeNormals
{
    const Unk_NgenRecomputeInfo* m_00;
    uint64_t     m_08;    // +0x08 view of the input positions
    Unk_Buffer   m_10;    // +0x10 'recompute-normals-indices-info-buffer'
    Unk_Buffer   m_20;    // +0x20 'recompute-normals-valences-info-buffer'
    Unk_Buffer   m_30;    // +0x30 'recompute-normals-offsets-info-buffer'
    Unk_Buffer   m_40;    // +0x40 'recompute-normals-mask-info-buffer'
    Unk_RwBuffer m_50;    // +0x50 'recompute-positions-result-buffer'
    uint8_t      pad_68[8];
    Unk_RwBuffer m_70;    // +0x70 'recompute-normals-result-buffer'
    uint8_t      pad_88[8];
    int32_t      m_90;    // +0x90 vertex count
    uint8_t      pad_94[0x18];
    uint32_t     m_ac;    // +0xac
    uint32_t     m_b0;    // +0xb0
    uint8_t      pad_b4[0xc];
};

// Wind deformer (the sub-mesh's +0x280); file-local view.
struct Unk_NgenWind
{
    uint8_t      pad_00[8];
    uint64_t     m_08;    // +0x08 view
    uint64_t     m_10;    // +0x10 view
    uint64_t     m_18;    // +0x18 view (optional)
    Unk_RwBuffer m_20;    // +0x20 'wind-position-result-buffer' / -texture / -rwbuffer
    uint8_t      pad_38[0x20];
    uint32_t     m_58;    // +0x58
    uint32_t     m_5c;    // +0x5c
    uint32_t     m_60;    // +0x60
    uint32_t     m_64;    // +0x64 vertex count
};

// One blend-shape target (0x110 bytes); its first 0xa0 bytes are the shader's constants.
struct Unk_NgenBlendTarget
{
    uint32_t m_00;        // +0x00 number of attributes (at most 4 used)
    uint32_t m_04;        // +0x04 vertex count (statistics)
    uint32_t m_08;        // +0x08 non-zero: always dispatched
    uint8_t  pad_0c[0x54];
    uint32_t m_60[4];     // +0x60 weight index per attribute
    uint8_t  pad_70[0x30];
    uint32_t m_a0[4];     // +0xa0 weight name id per attribute [V 0xb70f61]
    uint64_t m_b0[4];     // +0xb0 views per attribute
    uint64_t m_d0[4];     // +0xd0
    uint64_t m_f0[4];     // +0xf0
};

// Blend shapes of a sub-mesh, 0x70 bytes (new at 0xb733e5); file-local view.
struct Unk_NgenBlendShapes
{
    uint8_t              pad_00[8];
    void*                m_08;   // +0x08 array (sub_0c81070 in 0xb70eb0)
    void*                m_10;   // +0x10 array (sub_0c810b0 at 0xb706c8)
    int32_t              m_18;   // +0x18 target count
    uint8_t              pad_1c[4];
    Unk_NgenBlendTarget* m_20;   // +0x20 targets
    uint8_t              pad_28[8];
    Unk_RwBuffer         m_30;   // +0x30 result buffer
    uint8_t              pad_48[0x28];
};

// Blend weights of a mesh object (Unk_NgenMesh::m_e0); file-local view.
struct Unk_NgenBlendWeights
{
    uint32_t     m_00;    // +0x00 weight count
    uint8_t      pad_04[4];
    float*       m_08;    // +0x08 weights
    uint32_t*    m_10;    // +0x10 name id per weight (second name of the pair) [V 0xb7107b]
    int32_t*     m_18;    // +0x18 index into the creation table, -1 = none [V 0xb71097]
    uint32_t*    m_20;    // +0x20 name id per weight (first name of the pair) [V 0xb7105c]
    uint8_t      pad_28[8];
    Unk_Buffer   m_30;    // +0x30 GPU buffer the weights are uploaded to (+0x38 view: the
                          // blend shader input) [V 0xb7112c Create3]
};

// 0x30-byte record built from the source mesh's +0x80 (also inlined at 0xb70057).
struct Unk_NgenMesh38
{
    uint32_t m_00;
    uint32_t m_04;
    uint32_t m_08;
    uint8_t  pad_0c[4];
    uint64_t m_10[4];
};

// Sub-mesh, 0x390 bytes (array at Unk_NgenMesh::m_158; constructor 0xb72920).  Only the fields
// read by the reconstructed functions are declared; file-local view.
// Attribute slot of a sub-mesh (4 bytes, 16 of them at +0x290; constructor sets {-1, 0, 0, 0})
// [V 0xb72a1e..0xb72a9a, 0xb740a0].  file-local view.
struct Unk_NgenAttrSlot
{
    int8_t  m_stream;    // +0 vertex stream index, < 0 = unused
    int8_t  m_offset;    // +1 byte offset of the attribute in the stream
    uint8_t m_02;
    uint8_t m_format;    // +3 data format of the attribute
};

// Morph targets of a sub-mesh (+0x258, 0x50 bytes, new at 0xb72ab0); file-local view.
struct Unk_NgenMorphRec   // 0x20 bytes
{
    uint32_t        m_00;   // +0x00 StringToStringId(name)
    int32_t         m_04;   // +0x04 index into the weight table, -1 = none
    int32_t         m_08;   // +0x08 number of affected vertices
    uint8_t         pad_0c[4];
    const uint16_t* m_10;   // +0x10 vertex indices
    const float*    m_18;   // +0x18 vertex weights
};
struct Unk_NgenMorphSrcRec   // 0x20 bytes, source of Unk_NgenMorphRec [V 0xb71680]
{
    const char* m_00;

    int32_t     m_08;
    uint8_t     pad_0c[4];
    const void* m_10[2];
};
struct Unk_NgenMorphSrc
{
    uint8_t                    pad_00[4];
    uint16_t                   m_04;   // +0x04 record count
    uint8_t                    pad_06[2];
    const Unk_NgenMorphSrcRec* m_08;
};
struct Unk_NgenMorphTable   // weight-name table matched by 0xb71750 (owner unknown)
{
    uint32_t        m_00;   // +0x00 count
    uint8_t         pad_04[0x24];
    const uint32_t* m_28;   // +0x28 name ids
};
struct Unk_NgenMorph
{
    Unk_NgenMorph();   // 0xb715f0

    uint16_t          m_00;   // +0x00 record count
    uint16_t          m_02;   // +0x02 set once the records are matched (0xb71750)
    int32_t           m_04;   // +0x04 vertex count
    uint8_t           pad_08[8];
    Unk_VertexStream  m_10;   // +0x10 per-vertex morph factor stream (semantic 0xe)
    Unk_NgenMorphRec* m_40;   // +0x40 records
    uint8_t           pad_48[8];
};

struct Unk_NgenSubMesh
{
    Unk_NgenSubMesh();   // 0xb72920

    int32_t                    m_00;     // +0x000 index count (/ 3 in 0xb745f0)
    int32_t                    m_04;
    int32_t                    m_08;     // +0x008 vertex stream count
    uint8_t                    pad_00c[4];
    Unk_Buffer                 m_10;     // +0x010 index buffer (copied from the source mesh)
    Unk_VertexStream*          m_20;     // +0x020 vertex streams
    Unk_NgenSkinningModel*     m_28;     // +0x028 [V 0xb72ca0]
    uint64_t                   m_30;
    Unk_NgenMaterial*          m_38;     // +0x038 material [V 0xb73ff1]
    Unk_NgenMatParam*          m_40[32]; // +0x040 passes [V 0xb73df0, 0xb741c0]
    Unk_VSharp                 m_140[16];// +0x140 attribute buffers, one per slot [V 0xb740e4]
    uint64_t                   m_240;    // +0x240 flags [V 0xb73f25]
    uint64_t                   m_248;
    uint32_t                   m_250;    // +0x250 0 / 4 / 5 [V 0xb73f1f]
    uint8_t                    pad_254[1];
    uint8_t                    m_255;
    bool                       m_256;    // +0x256 deformers enabled (constructor sets 1)
    uint8_t                    m_257;
    Unk_NgenMorph*             m_258;    // +0x258 morph targets
    Unk_NgenBlendShapes*       m_260;    // +0x260
    Unk_NgenShapeStream*       m_268;    // +0x268
    Unk_NgenSkin*              m_270;    // +0x270
    Unk_NgenRecomputeNormals*  m_278;    // +0x278
    Unk_NgenWind*              m_280;    // +0x280
    uint8_t                    pad_288[8];
    Unk_NgenAttrSlot           m_290[16];// +0x290
    Unk_Buffer                 m_2d0;    // +0x2d0 [V 0xb7421b]
    void*                      m_2e0;    // +0x2e0 bounding-box constant buffer (0xb74410)
    uint32_t                   m_2e8;    // +0x2e8 1 / 3 / 9 / 0x21, | 4 [V 0xb73fe2]
    uint8_t                    pad_2ec[4];
    void*                      m_2f0;    // +0x2f0 constant allocator (0xb745f0)
    uint8_t                    pad_2f8[8];
    Unk_Vec4f                  m_300;    // +0x300 bounding box min
    Unk_Vec4f                  m_310;    // +0x310 bounding box max
    const Unk_GeoDescMesh*     m_320;    // +0x320 source mesh record
    uint32_t                   m_328;
    int32_t                    m_32c;    // +0x32c -1 = not set yet [V 0xb73fce]
    uint32_t                   m_330;    // +0x330 OR of the passes' +0x00
    uint32_t                   m_334;    // +0x334 OR of the passes' +0x04
    uint8_t                    pad_338[8];
    Unk_CBufferPool            m_340;    // +0x340 (scope 5 in 0xb741c0)
    void*                      m_380;
    uint8_t                    pad_388[8];
};

static_assert(sizeof(Unk_NgenSubMesh) == 0x390, "Unk_NgenSubMesh");
static_assert(sizeof(Unk_NgenSkin) == 0x70, "Unk_NgenSkin");
static_assert(offsetof(Unk_NgenSubMesh, m_340) == 0x340, "Unk_NgenSubMesh");
static_assert(offsetof(Unk_NgenSubMesh, m_290) == 0x290, "Unk_NgenSubMesh");
static_assert(sizeof(Unk_NgenMorph) == 0x50, "Unk_NgenMorph");
static_assert(sizeof(Unk_NgenMorphRec) == 0x20, "Unk_NgenMorphRec");
static_assert(offsetof(Unk_NgenBlendWeights, m_30) == 0x30, "Unk_NgenBlendWeights");
static_assert(sizeof(Unk_NgenShapeStream) == 0x40, "Unk_NgenShapeStream");
static_assert(sizeof(Unk_NgenRecomputeNormals) == 0xc0, "Unk_NgenRecomputeNormals");
static_assert(sizeof(Unk_NgenBlendShapes) == 0x70, "Unk_NgenBlendShapes");
static_assert(sizeof(Unk_NgenBlendTarget) == 0x110, "Unk_NgenBlendTarget");
static_assert(sizeof(Unk_NgenMesh38) == 0x30, "Unk_NgenMesh38");
static_assert(offsetof(Unk_NgenWind, m_64) == 0x64, "Unk_NgenWind");
static_assert(offsetof(Unk_GeoDescMesh, m_80) == 0x80, "Unk_GeoDescMesh");

// ---------------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------------

// .data (initial values from the image).
uint32_t g_15383c0 = 0x136;   // clamped to <= 0x136 by sub_0b6eb10
uint8_t  g_15383c4 = 1;       // constant 4 of the recompute-normals shader
uint8_t  g_15383c5 = 1;       // constant 5 of the recompute-normals shader

// .bss
Unk_MeshDeformStats g_1a75768;   // per-frame deformer statistics
// Compute shaders; written by 0xb6d9f0 (not reconstructed): skinning (3 kernels x 16 modes,
// '%s-mode%d') and the blend-shape kernel.  The original reads g_1a75a08 rip-relative
// (internal linkage); it is external here so that the unreconstructed writer stays visible.
void** g_1a757a0[3][16];
void** g_1a75a08;
bool   g_1a75a13;                // print the statistics (sub_0b6ea40)

// ---------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------

// INFERRED: the last attribute definition of a stream description with this semantic, -1 if
// none (inlined; compiled as a backwards search whose result is tested with idx + 1 > 0).
static inline int32_t Unk_FindDescAttr(const Unk_VertexStreamDesc* pDesc, uint32_t semantic)
{
    for (int64_t i = pDesc->m_numAttributes; i > 0; --i) {
        if ((uint8_t)pDesc->m_pAttrDefs[i - 1] == semantic)
            return (int32_t)(i - 1);
    }
    return -1;
}

// AddStream of '.\ndlib/render/ngen/vertex-stream.h' (inlined; assert line 0x87) [N].
static inline void Unk_AddStream(Unk_VertexStreamSet* pSet, const Unk_VertexStream* pStream)
{
    RECON_ASSERT(pSet->m_streamCount < 32, "m_streamCount < kMaxVertexStreams", VERTEX_STREAM_H_FILE,
                 "AddStream", 0x87);
    sub_0b56d20(&pSet->m_streams[pSet->m_streamCount], pStream, false);
    pSet->m_streamCount++;
}

void sub_0b6eb70(Unk_NgenBlendShapes* pBlend, void** ppCompute, const Unk_NgenBlendWeights* pWeights,
                 uint32_t* pDoneLabel);

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x00b6d5d0
// Debug dump of a source mesh's positions (float3 only) to '<game dir>/shapeStream/shapeStream.txt'.
// Returns false when there is no position attribute, no vertex or the format is not 6.  No
// callers in the image.
bool sub_0b6d5d0(const Unk_GeoDescMesh* pMesh)
{
    for (int64_t s = 0; s < pMesh->m_24; ++s) {
        const Unk_VertexStreamDesc* pDesc = &pMesh->m_30[s];
        const int32_t idx = Unk_FindDescAttr(pDesc, 0);
        if (idx < 0)
            continue;
        const int32_t numVertexes = pMesh->m_1c;
        const uint32_t stride = pDesc->m_stride;
        if (numVertexes == 0)
            return false;
        const uint32_t def = pDesc->m_pAttrDefs[idx];
        if ((def >> 24) != 6)
            return false;
        const char* pData = (const char*)pDesc->m_pData;
        const int64_t offset = (int8_t)(def >> 8);
        char dir[0x200];
        char path[0x200];
        // The game interface object's +0x918 is a directory path [V].
        sprintf(dir, "%s/shapeStream", (const char*)g_1524a70.field_00 + 0x918);
        if (!g_1524a70.field_28->sub_0a48690(dir))
            g_1524a70.field_28->sub_0a485b0(dir);
        sprintf(path, "%s/shapeStream.txt", dir);
        printf("saving to %s\n", path);
        FILE* f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\r\n", numVertexes);
            const float* p = (const float*)(pData + offset);
            for (int32_t n = numVertexes; n > 0; --n) {
                fprintf(f, "%f %f %f\r\n", (double)p[0], (double)p[1], (double)p[2]);
                p = (const float*)((const char*)p + stride);
            }
            fclose(f);
        }
        return true;
    }
    return false;
}

// @func 0x00b6d790
// Bounds of a source mesh's positions (format 6: float3, format 0xa: signed short3 converted to
// float); any other format gives zero bounds.  Returns false without a position attribute or
// without vertices.  Caller: sub_0b72ab0 (outputs at the sub-mesh's +0x300 / +0x310).
bool sub_0b6d790(__m128* pMin, __m128* pMax, const Unk_GeoDescMesh* pMesh)
{
    for (int64_t s = 0; s < pMesh->m_24; ++s) {
        const Unk_VertexStreamDesc* pDesc = &pMesh->m_30[s];
        const int32_t idx = Unk_FindDescAttr(pDesc, 0);
        if (idx < 0)
            continue;
        int32_t numVertexes = pMesh->m_1c;
        const uint32_t stride = pDesc->m_stride;
        if (numVertexes == 0)
            return false;
        const uint32_t def = pDesc->m_pAttrDefs[idx];
        const char* p = (const char*)pDesc->m_pData + (int8_t)(def >> 8);
        const uint32_t format = (uint8_t)(def >> 24);
        __m128 vMin = _mm_setzero_ps();
        __m128 vMax = _mm_setzero_ps();
        // The w lane of every point is its y (vinsertps 0x30 from the y register) [V 0xb6d845].
        if (format == 0xa) {
            const int16_t* q = (const int16_t*)p;
            const float y = (float)q[1];
            vMin = _mm_setr_ps((float)q[0], y, (float)q[2], y);
            vMax = vMin;
            for (--numVertexes; numVertexes != 0; --numVertexes) {
                p += stride;
                q = (const int16_t*)p;
                const float qy = (float)q[1];
                const __m128 v = _mm_setr_ps((float)q[0], qy, (float)q[2], qy);
                vMin = _mm_min_ps(vMin, v);
                vMax = _mm_max_ps(vMax, v);
            }
        } else if (format == 6) {
            const float* q = (const float*)p;
            vMin = _mm_setr_ps(q[0], q[1], q[2], q[1]);
            vMax = vMin;
            for (--numVertexes; numVertexes != 0; --numVertexes) {
                p += stride;
                q = (const float*)p;
                const __m128 v = _mm_setr_ps(q[0], q[1], q[2], q[1]);
                vMin = _mm_min_ps(vMin, v);
                vMax = _mm_max_ps(vMax, v);
            }
        }
        *pMin = vMin;
        *pMax = vMax;
        return true;
    }
    return false;
}

// @func 0x00b6d940
// The first stream of a source mesh defining this semantic (front-to-back search; the
// counterpart of sub_0b57330 for stream descriptions).  No callers in the image.
bool sub_0b6d940(const Unk_GeoDescMesh* pMesh, uint32_t semantic, Unk_VertexAttribLookup* pOut)
{
    for (int64_t s = 0; s < pMesh->m_24; ++s) {
        const Unk_VertexStreamDesc* pDesc = &pMesh->m_30[s];
        for (int64_t i = 0; i < pDesc->m_numAttributes; ++i) {
            if ((uint8_t)pDesc->m_pAttrDefs[i] == semantic) {
                pOut->m_streamIndex = (uint32_t)s;
                pOut->m_attrDef = pDesc->m_pAttrDefs[i];
                pOut->m_pData = pMesh->m_30[s].m_pData;
                pOut->m_stride = pMesh->m_30[s].m_stride;
                return true;
            }
        }
    }
    return false;
}

// @func 0x00b6d9b0
// Word 1 of the source mesh's +0x60 record, 0 without one.  No callers in the image.
uint32_t sub_0b6d9b0(const Unk_GeoDescMesh* pMesh)
{
    const uint32_t* p = pMesh->m_60;
    return p ? p[1] : 0;
}

// @func 0x00b6d9c0
// [0, 1] to a 1.15 fixed-point word: <= 0 gives 0, >= 1 gives 0x8000.  No callers in the image.
uint16_t sub_0b6d9c0(float x)
{
    if (0.0f >= x)
        return 0;
    if (x >= 1.0f)
        return 0x8000;
    return (uint16_t)(int32_t)(x * 32768.0f);
}

// @func 0x00b6e2a0
// UNRESOLVED: a lone `ret` with no caller and no reference in the image; arguments unknown.
void sub_0b6e2a0()
{
}

// @func 0x00b6e2b0
// UNRESOLVED: a lone `ret` with no caller and no reference in the image; arguments unknown.
void sub_0b6e2b0()
{
}

// @func 0x00b6e2c0
// UNRESOLVED: a lone `ret` with no caller and no reference in the image; arguments unknown.
void sub_0b6e2c0()
{
}

// @func 0x00b6e2d0
// Release a skinning model's arrays and buffers.  No callers in the image.
void sub_0b6e2d0(Unk_NgenSkinningModel* pModel)
{
    // UNRESOLVED: the original compares byte +0x53 with 0 first and never uses the result
    // [V 0xb6e2dd]; not reproduced.
    if (pModel->m_30) {
        sub_0c81070(pModel->m_30);
        pModel->m_30 = NULL;
    }
    if (pModel->m_18) {
        sub_0c81070(pModel->m_18);
        pModel->m_18 = NULL;
    }
    pModel->m_20.Destroy();
    pModel->m_40.Destroy();
}

// @func 0x00b6e330
// Shape stream: open the stream file (from the +0x918 game directory when the game byte +0x2e20
// is set and the file exists, otherwise from the +0xd18 directory), read the frame count and
// the vertices per frame, upload numVertexes positions starting at firstVertex as a format-6
// stream (semantic 0) and add it to pSet.  Caller: sub_0b72ab0.
void sub_0b6e330(Unk_NgenShapeStream* pStream, void* pDevice, uint32_t numVertexes, Unk_VertexStreamSet* pSet,
                 uint32_t firstVertex)
{
    pStream->m_04 = 0;
    pStream->m_08 = 0;
    pStream->m_10 = 0;
    pStream->m_0c = firstVertex;
    pStream->m_00 = numVertexes;
    pStream->m_30 = 0;

    // Game interface object fields: +0x918 / +0xd18 directory paths, +0x2e20 / +0x2e3d flags [V].
    const char* pGame = (const char*)g_1524a70.field_00;
    const bool preferFirst = pGame[0x2e20] != 0;
    char path1[0x400];
    char path2[0x400];
    sub_037d320(path1, "%s/data/shapeStream/test.shapeStream.bin", pGame + 0x918);
    sub_037d320(path2, "%s/data/shapeStream/test.shapeStream.bin", pGame + 0xd18);
    const bool exists1 = g_1743038.sub_0a48010(path1);
    const bool exists2 = g_1743038.sub_0a48010(path2);
    const char* pAlt = exists2 ? path2 : "";
    const char* pPath = (exists1 && preferFirst) ? path1 : pAlt;
    if (*pPath == 0)
        return;

    PrefetchFile(g_1524a70.field_30, pPath, 1, 0, true);
    Unk_FileSystem* pFs = g_1524a70.field_28;
    pStream->m_30 = 0;
    if (((const char*)g_1524a70.field_00)[0x2e3d]) {
        if (exists2)
            pFs->sub_0a489b0(path2, &pStream->m_30, 0, 0);
    } else {
        pFs->sub_0a489b0(pPath, &pStream->m_30, 0, 0);
    }
    if (pStream->m_30 == 0)
        return;

    int64_t numRead = 0;
    pFs->sub_0a48c00(pStream->m_30, &pStream->m_04, 4, &numRead, 1, 0);
    if (numRead != 4)
        return;
    numRead = 0;
    pFs->sub_0a48c00(pStream->m_30, &pStream->m_08, 4, &numRead, 1, 0);
    if (numRead != 4)
        return;
    if (pStream->m_08 < firstVertex + numVertexes)
        return;
    if (pFs->sub_0a49690(pStream->m_30, (uint64_t)firstVertex * 12, 0, NULL) > 0)
        return;

    numRead = 0;
    const uint64_t size = (uint64_t)numVertexes * 12;
    void* pData = sub_0c810b0(size, 0x10);
    pFs->sub_0a48c00(pStream->m_30, pData, size, &numRead, 0, 0);
    pStream->m_20.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), (uint32_t)size, 2, 8, 0, (uint64_t)pData);
    sub_0b2db90(&pStream->m_20, "shape-stream-buffer");
    sub_0b2ddd0(&pStream->m_20.m_view, "shape-stream-texture");

    // The temporary stream is not constructed before sub_0b56ae0 fills it [V 0xb6e638].
    alignas(16) unsigned char tmp[sizeof(Unk_VertexStream)];
    Unk_VertexStream* pTmp = (Unk_VertexStream*)tmp;
    sub_0b56ae0(pTmp, &pStream->m_20, 0, numVertexes, 6, false, NULL);
    Unk_AddStream(pSet, pTmp);

    if (pData)
        sub_0c81070(pData);
}

// @func 0x00b6e6f0
// Shape stream per frame: when the clock flag (g_1524d10 +0x10) is set and the frame
// (g_1524d10 +0x14 modulo the frame count) changed, read that frame's positions from the file
// straight into the GPU buffer.  Callers: sub_0b77f60, sub_0b77f80.
void sub_0b6e6f0(Unk_NgenShapeStream* pStream, Unk_GfxContext* pCtx)
{
    // INFERRED: one 64-bit load of g_1524d10 +0x10 in the original: the low byte is a flag and
    // the high word a frame counter.
    const uint64_t clock = *(const uint64_t*)(g_1524d10 + 0x10);
    if ((uint8_t)clock == 0)
        return;
    if (pStream->m_04 == 0 || pStream->m_30 == 0)
        return;
    const uint32_t frame = (uint32_t)(clock >> 32) % pStream->m_04;
    if (pStream->m_10 == frame)
        return;

    Unk_FileSystem* pFs = g_1524a70.field_28;
    pStream->m_10 = frame;
    const uint32_t numVertexes = pStream->m_00;
    const uint32_t first = frame * pStream->m_08 + pStream->m_0c;
    if (pFs->sub_0a49690(pStream->m_30, (uint64_t)first * 12 + 8, 0, NULL) > 0)
        return;

    void* pGpu = NULL;
    const uint64_t size = (uint64_t)numVertexes * 12;
    void* hBuffer = pStream->m_20.m_pMemory;
    void* pDst = sub_0b436b0(&hBuffer, (uint32_t)size, &pGpu);
    int64_t numRead = 0;
    pFs->sub_0a48c00(pStream->m_30, pDst, size, &numRead, 1, 0);
    void* hBuffer2 = pStream->m_20.m_pMemory;
    sub_0b437d0(&hBuffer2, pCtx, pDst, (uint32_t)size);
}

// @func 0x00b6e800
// Shape stream release: close the file, destroy the buffer.  No callers in the image.
void sub_0b6e800(Unk_NgenShapeStream* pStream)
{
    if (pStream->m_30 != 0 && g_1524a70.field_28 != NULL)
        g_1524a70.field_28->sub_0a48ab0(pStream->m_30);
    pStream->m_20.Destroy();
}

// Fill one skinning attribute slot from a stream lookup and append the stream's buffer view.
static inline void Unk_SetSkinAttr(Unk_NgenSkin* pSkin, Unk_NgenSkinAttr* pAttr, const Unk_VertexStreamSet* pSet,
                                   const Unk_VertexAttribLookup& found)
{
    const Unk_VertexStream* pStream = &pSet->m_streams[(int32_t)found.m_streamIndex];
    pAttr->m_offset = (uint16_t)(int16_t)(int8_t)(found.m_attrDef >> 8);
    pAttr->m_stride = (uint16_t)found.m_stride;
    pAttr->m_format = (uint16_t)(found.m_attrDef >> 24);
    pAttr->m_numVertexes = (uint16_t)pStream->m_numVertexes;
    pSkin->m_50[pSkin->m_48++] = pStream->m_vtxBuf.m_view.m_00;
}

// @func 0x00b6e840
// Skinning deformer setup: position (semantic 0, assumed present), normal (2) and tangent (3)
// slots from the sub-mesh's stream set, then the result buffer (model +0x5c bytes per vertex).
// Caller: sub_0b72ab0.
void sub_0b6e840(Unk_NgenSkin* pSkin, void* pDevice, const Unk_NgenSkinningModel* pModel,
                 const Unk_VertexStreamSet* pSet)
{
    pSkin->m_24 = pModel->m_04;
    pSkin->m_20 = pModel->m_00;
    pSkin->m_48 = 0;
    Unk_VertexAttribLookup found;
    sub_0b572a0(pSet, 0, &found);   // result not tested
    Unk_SetSkinAttr(pSkin, &pSkin->m_30[0], pSet, found);
    if (sub_0b572a0(pSet, 2, &found))
        Unk_SetSkinAttr(pSkin, &pSkin->m_30[1], pSet, found);
    if (sub_0b572a0(pSet, 3, &found))
        Unk_SetSkinAttr(pSkin, &pSkin->m_30[2], pSet, found);
    // UNRESOLVED: semantic 7 is looked up and the result ignored [V 0xb6e9ad].
    sub_0b572a0(pSet, 7, &found);
    pSkin->m_00.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), pModel->m_5c * pModel->m_00, 4, 0x89, 0, 0);
    sub_0b2db90(&pSkin->m_00, "skinning-result-buffer");
    sub_0b2ddd0(&pSkin->m_00.m_view, "skinning-result-texture");
    sub_0b2ddd0(&pSkin->m_00.m_rwView, "skinning-result-rw-buffer");
}

// @func 0x00b6ea30
// Skinning deformer release (a jump to Unk_RwBuffer::Destroy).  No callers in the image.
void sub_0b6ea30(Unk_NgenSkin* pSkin)
{
    pSkin->m_00.Destroy();
}

// @func 0x00b6ea40
// Print the deformer statistics when g_1a75a13 is set, then clear g_1a75768.  Caller: sub_0a95470
// (with &g_1a75768).
void sub_0b6ea40(const Unk_MeshDeformStats* pStats)
{
    if (g_1a75a13) {
        sub_0c84610(2);
        sub_0c84640("Wrinkles: %d (%d verts)\n", pStats->m_00, pStats->m_04);
        sub_0c84610(2);
        sub_0c84640("Blends  : %d (%d verts)\n", pStats->m_08, pStats->m_0c);
        sub_0c84610(2);
        sub_0c84640("Skinning: %d (%d verts)\n", pStats->m_10, pStats->m_14);
        sub_0c84610(2);
        sub_0c84640("MeshNrm : %d (%d verts)\n", pStats->m_18, pStats->m_1c);
        sub_0c84610(2);
        sub_0c84640("Wind    : %d (%d verts)\n", pStats->m_20, pStats->m_24);
    }
    memset(&g_1a75768, 0, sizeof(g_1a75768));
}

// @func 0x00b6eb10
// Clamp g_15383c0 to 0x136.  Caller: sub_08b4ac0.
void sub_0b6eb10()
{
    if (g_15383c0 >= 0x137)
        g_15383c0 = 0x136;
}

// @func 0x00b6eb30
// Bind the blend-shape compute shader.  Caller: sub_0ab5090.
void sub_0b6eb30(void** ppCompute)
{
    SetCsShader(ppCompute, g_1a75a08);
}

// @func 0x00b6eb40
// Dispatch the blend shapes of a sub-mesh that has an index buffer.  No callers in the image
// (inlined into sub_0b6ee90).
void sub_0b6eb40(Unk_NgenSubMesh* pSub, void** ppCompute, const Unk_NgenBlendWeights* pWeights)
{
    if (pSub->m_10.m_pMemory != NULL && pSub->m_10.m_view.m_00 != 0 && pSub->m_260 != NULL)
        sub_0b6eb70(pSub->m_260, ppCompute, pWeights, NULL);
}

// @func 0x00b6eb70
// Blend shapes: one 1x1x1 dispatch per active target (flag +0x08 set, or a weight > 0 among its
// first four attributes), chained through labels; the last target signals pDoneLabel.
// Callers: sub_0b6eb40, sub_0b6ee90, sub_0b7a650.
void sub_0b6eb70(Unk_NgenBlendShapes* pBlend, void** ppCompute, const Unk_NgenBlendWeights* pWeights,
                 uint32_t* pDoneLabel)
{
    uint32_t* pLabel = NULL;
    for (int64_t i = 0; i < pBlend->m_18; ++i) {
        const Unk_NgenBlendTarget* pTarget = &pBlend->m_20[i];
        if (pTarget->m_08 == 0) {
            bool active = false;
            for (uint64_t k = 0; k < pTarget->m_00 && k < 4; ++k) {
                if (pWeights->m_08[pTarget->m_60[k]] > 0.0f) {
                    active = true;
                    break;
                }
            }
            if (!active)
                continue;
        }

        Unk_AllocContext ctx1;
        ctx1.field_00 = 0x32;
        uint64_t nullView = g_1a39248;
        Unk_VSharp* pRes = (Unk_VSharp*)sub_0c81270(0xe0, &ctx1, 0x10);
        pRes[0] = GetVSharp(&pBlend->m_30.m_rwView.m_00);
        uint64_t weightsView = pWeights->m_30.m_view.m_00;
        pRes[1] = sub_0b43b10(&weightsView);
        for (uint64_t k = 0; k < 4; ++k) {
            Unk_VSharp* p = &pRes[2 + 3 * k];
            if (k < pTarget->m_00) {
                p[0] = sub_0b43b10(&pTarget->m_b0[k]);
                p[1] = sub_0b43b10(&pTarget->m_d0[k]);
                p[2] = sub_0b43b10(&pTarget->m_f0[k]);
            } else {
                p[0] = sub_0b43b10(&nullView);
                p[1] = sub_0b43b10(&nullView);
                p[2] = sub_0b43b10(&nullView);
            }
        }
        Unk_AllocContext ctx2;
        ctx2.field_00 = 0x32;
        void* pConst = sub_0c81270(0xa0, &ctx2, 0x10);
        memcpy(pConst, pTarget, 0xa0);
        Unk_MeshSrt srt;
        srt.m_00 = pRes;
        srt.m_08 = pConst;
        SetCsSrt(ppCompute, &srt, 0x10);
        if (pLabel) {
            sub_0b2c650(ppCompute, "Wait: Blend");
            sub_0b2c5f0(ppCompute, pLabel);
        }
        g_1a75768.m_08++;
        g_1a75768.m_0c += pTarget->m_04;
        // UNRESOLVED: both dispatches also get "" in r9 (a sixth argument the callees do not read).
        if ((uint64_t)i == (uint32_t)(pBlend->m_18 - 1)) {
            sub_0b2c540(ppCompute, 1, 1, 1, pDoneLabel);
            pLabel = pDoneLabel;
        } else {
            sub_0b2c400(ppCompute, 1, 1, 1, &pLabel);
        }
    }
}

// Upload the blend weights to their GPU buffer (the body of sub_0b6f010, inlined into
// sub_0b6ee90).
static inline void Unk_UploadBlendWeights(const Unk_NgenBlendWeights* pWeights)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x33;
    uint32_t* pDst = (uint32_t*)sub_0c812c0((uint64_t)pWeights->m_00 * 4, &ctx, 0x10);
    const uint32_t count = pWeights->m_00;
    const uint32_t* pSrc = (const uint32_t*)pWeights->m_08;
    for (uint64_t i = 0; i < count; ++i)
        pDst[i] = pSrc[i];
    uint64_t buffer = (uint64_t)pWeights->m_30.m_pMemory;
    sub_0b43850(&buffer, pDst, count * 4);
}

// @func 0x00b6ee90
// Upload a mesh object's blend weights, then dispatch the blend shapes of every sub-mesh.  No
// callers in the image.
void sub_0b6ee90(Unk_NgenMesh* pMesh, void** ppCompute)
{
    if (pMesh->m_e0 == NULL)
        return;
    Unk_UploadBlendWeights(pMesh->m_e0);
    for (int64_t i = 0; i < pMesh->m_150; ++i)
        sub_0b6eb40(&pMesh->m_158[i], ppCompute, pMesh->m_e0);
}

// @func 0x00b6f010
// Upload blend weights (count * 4 bytes, memory context 0x33).  No callers in the image.
void sub_0b6f010(const Unk_NgenBlendWeights* pWeights)
{
    Unk_UploadBlendWeights(pWeights);
}

void Skin(Unk_NgenSkin* pSkin, void** ppCompute, const Unk_NgenSkinningModel* pModel, uint64_t hA, uint64_t hB,
          uint64_t hC, uint32_t* pWaitLabel, uint32_t* pDoneLabel, const Unk_NgenSkinParams* pParams);

// @func 0x00b6f110
// Skin a sub-mesh when its deformers are enabled: reset numLabels labels to 0, then Skin.  No callers in
// the image.
void sub_0b6f110(Unk_NgenSubMesh* pSub, void** ppCompute, uint64_t hA, uint64_t hB, uint64_t hC,
                 uint64_t* pLabels, int32_t numLabels, uint32_t* pWaitLabel, uint32_t* pDoneLabel,
                 const Unk_NgenSkinParams* pParams)
{
    if (!pSub->m_256)
        return;
    for (int32_t i = 0; i < numLabels; ++i)
        sub_0b2c610(ppCompute, &pLabels[i], 0);
    Skin(pSub->m_270, ppCompute, pSub->m_28, hA, hB, hC, pWaitLabel, pDoneLabel, pParams);
}

// @func 0x00b6f1b0
// Name: Skin [string-evidence: assert function name, curated].  Skinning dispatch: constants
// (m_20..m_2c, m_28 = params +0x87c), descriptors (result RW view, the model's two buffers, three
// caller views - hB falls back to hA - and one per skinned attribute), then
// ceil(max(m_20, m_24) / 1024) groups signalling pDoneLabel (asserted, line 0x377).
// Callers: sub_0b6f110, sub_0b7a670.
void Skin(Unk_NgenSkin* pSkin, void** ppCompute, const Unk_NgenSkinningModel* pModel, uint64_t hA, uint64_t hB,
          uint64_t hC, uint32_t* pWaitLabel, uint32_t* pDoneLabel, const Unk_NgenSkinParams* pParams)
{
    g_1a75768.m_10++;
    g_1a75768.m_14 += pModel->m_00;
    if (pWaitLabel) {
        sub_0b2c650(ppCompute, "Wait: Skin");
        sub_0b2c5f0(ppCompute, pWaitLabel);
    }
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x33;
    void* pConst = sub_0c81270(0x10, &ctx1, 0x10);
    pSkin->m_28 = pParams->m_87c;
    memcpy(pConst, &pSkin->m_20, 0x10);
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x33;
    Unk_VSharp* pRes = (Unk_VSharp*)sub_0c812c0((uint64_t)(uint32_t)(pSkin->m_48 + 6) * sizeof(Unk_VSharp),
                                                &ctx2, 0x10);
    pRes[0] = GetVSharp(&pSkin->m_00.m_rwView.m_00);
    uint64_t view1 = pModel->m_20.m_view.m_00;
    pRes[1] = sub_0b43b10(&view1);
    uint64_t view2 = pModel->m_40.m_view.m_00;
    pRes[2] = sub_0b43b10(&view2);
    pRes[3] = sub_0b43b10(&hA);
    pRes[4] = sub_0b43b10(hB ? &hB : &hA);
    pRes[5] = sub_0b43b10(&hC);
    for (int64_t i = 0; i < pSkin->m_48; ++i) {
        const Unk_NgenSkinAttr& a = pSkin->m_30[i];
        pRes[6 + i] = sub_0b43b60(&pSkin->m_50[i], a.m_offset, a.m_stride, a.m_format, a.m_numVertexes);
    }
    Unk_MeshSrt srt;
    srt.m_00 = pRes;
    srt.m_08 = pConst;
    SetCsSrt(ppCompute, &srt, 0x10);
    const uint32_t numVertexes = pSkin->m_20 > pSkin->m_24 ? pSkin->m_20 : pSkin->m_24;
    RECON_ASSERT(pDoneLabel, "pDoneLabel", MESH_FILE, "Skin", 0x377);
    // UNRESOLVED: "" is also passed in r9 (unread sixth argument).
    sub_0b2c540(ppCompute, (numVertexes + 0x3ff) >> 10, 1, 1, pDoneLabel);
}

// @func 0x00b6f400
// Bind skinning kernel `kernel` in mode `mode`.  Caller: sub_0ab5090.
void sub_0b6f400(void** ppCompute, int32_t kernel, int32_t mode)
{
    SetCsShader(ppCompute, g_1a757a0[kernel][mode]);
}

// @func 0x00b6f420
// Skinning deformer discard: re-allocate the result buffer memory (a jump to sub_0b43870).
// No callers in the image.
void sub_0b6f420(Unk_NgenSkin* pSkin)
{
    sub_0b43870(&pSkin->m_00.m_pMemory);
}

// @func 0x00b6f430
// UNRESOLVED: a lone `ret` with no caller and no reference in the image; arguments unknown.
void sub_0b6f430()
{
}

// @func 0x00b6f440
// Build the 0x30-byte record from the source mesh's +0x80 (the second argument is not read).
// The same code is inlined at 0xb70057.  No callers in the image.
void sub_0b6f440(Unk_NgenMesh38* p, void* pUnused, const Unk_GeoDescMesh* pMesh)
{
    (void)pUnused;
    p->m_00 = 1;
    const Unk_GeoMeshSkinRef* pSrc = pMesh->m_80;
    p->m_08 = pSrc->m_04;
    p->m_04 = pSrc->m_00;
    memcpy(p->m_10, pSrc->m_08, sizeof(p->m_10));
}

// @func 0x00b6f470
// Clear the 0x30-byte record.  No callers in the image.
void sub_0b6f470(Unk_NgenMesh38* p)
{
    p->m_00 = 0;
    p->m_08 = 0;
    p->m_04 = 0;
    p->m_10[0] = p->m_10[1] = p->m_10[2] = p->m_10[3] = 0;
}

// @func 0x00b6f490
// Recompute-normals deformer setup: four read-only info buffers (indices, valences, offsets,
// mask: 2-byte elements rounded up to even counts, format 9) and two RW result buffers of
// 12 bytes per vertex.  The third argument is not read.  Caller: sub_0b72ab0.
void sub_0b6f490(Unk_NgenRecomputeNormals* pRn, void* pDevice, void* pUnused, uint64_t inputView, uint32_t ac,
                 uint32_t b0, const Unk_NgenRecomputeInfo* pInfo)
{
    (void)pUnused;
    const int32_t numVertexes = pInfo->m_04;
    pRn->m_00 = pInfo;
    pRn->m_ac = ac;
    pRn->m_b0 = b0;
    pRn->m_08 = inputView;
    const uint32_t numIndices = pInfo->m_08;
    const uint32_t numVerts = (uint32_t)pInfo->m_04;
    const uint32_t vertWords = ((numVerts & 1) + numVerts) * 2;
    pRn->m_10.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), ((numIndices & 1) + numIndices) * 2, 9, 8, 0,
                              (uint64_t)pInfo->m_10);
    sub_0b2db90(&pRn->m_10, "recompute-normals-indices-info-buffer");
    sub_0b2ddd0(&pRn->m_10.m_view, "recompute-normals-indices-info-texture");
    pRn->m_20.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), vertWords, 9, 8, 0, (uint64_t)pInfo->m_18);
    sub_0b2db90(&pRn->m_20, "recompute-normals-valences-info-buffer");
    sub_0b2ddd0(&pRn->m_20.m_view, "recompute-normals-valences-info-texture");
    pRn->m_30.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), vertWords, 9, 8, 0, (uint64_t)pInfo->m_20);
    sub_0b2db90(&pRn->m_30, "recompute-normals-offsets-info-buffer");
    sub_0b2ddd0(&pRn->m_30.m_view, "recompute-normals-offsets-info-texture");
    pRn->m_40.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), vertWords, 9, 8, 0, (uint64_t)pInfo->m_28);
    sub_0b2db90(&pRn->m_40, "recompute-normals-mask-info-buffer");
    sub_0b2ddd0(&pRn->m_40.m_view, "recompute-normals-mask-info-texture");
    const uint32_t resultSize = (uint32_t)numVertexes * 12;
    pRn->m_70.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), resultSize, 4, 0x89, 0, 0);
    sub_0b2db90(&pRn->m_70, "recompute-normals-result-buffer");
    sub_0b2ddd0(&pRn->m_70.m_view, "recompute-normals-result-texture");
    sub_0b2ddd0(&pRn->m_70.m_rwView, "recompute-normals-result-rw-buffer");
    pRn->m_50.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), resultSize, 4, 0x89, 0, 0);
    sub_0b2db90(&pRn->m_50, "recompute-positions-result-buffer");
    sub_0b2ddd0(&pRn->m_50.m_view, "recompute-positions-result-texture");
    sub_0b2ddd0(&pRn->m_50.m_rwView, "recompute-positions-result-rw-buffer");
    pRn->m_90 = numVertexes;
}

// @func 0x00b6f740
// Recompute-normals deformer discard: re-allocate both result buffers.  No callers in the image.
void sub_0b6f740(Unk_NgenRecomputeNormals* pRn)
{
    sub_0b43870(&pRn->m_50.m_pMemory);
    sub_0b43870(&pRn->m_70.m_pMemory);
}

// @func 0x00b6f770
// Recompute-normals dispatch (assert function name 'Deform', line 0x435): constants (vertex and
// index counts, m_ac, m_b0, g_15383c4, g_15383c5, 0, arg), seven descriptors, shader
// g_1a75f30 +0x1e8, ceil(numVertexes / 1024) groups signalling pDoneLabel.  Caller: sub_0b7a730.
void sub_0b6f770(Unk_NgenRecomputeNormals* pRn, void** ppCompute, uint32_t arg, uint32_t* pWaitLabel,
                 uint32_t* pDoneLabel)
{
    if (pWaitLabel) {
        sub_0b2c650(ppCompute, "Wait: MeshNormal");
        sub_0b2c5f0(ppCompute, pWaitLabel);
    }
    g_1a75768.m_18++;
    const int32_t numVertexes = pRn->m_00->m_04;
    g_1a75768.m_1c += numVertexes;
    const uint32_t numIndices = pRn->m_00->m_08;
    const uint32_t ac = pRn->m_ac;
    const uint32_t b0 = pRn->m_b0;
    const uint32_t c4 = g_15383c4;
    const uint32_t c5 = g_15383c5;
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x33;
    uint32_t* pConst = (uint32_t*)sub_0c81270(0x20, &ctx1, 0x10);
    pConst[0] = (uint32_t)numVertexes;
    pConst[1] = numIndices;
    pConst[2] = ac;
    pConst[3] = b0;
    pConst[4] = c4;
    pConst[5] = c5;
    pConst[6] = 0;
    pConst[7] = arg;
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x32;
    Unk_VSharp* pRes = (Unk_VSharp*)sub_0c81270(0x70, &ctx2, 0x10);
    pRes[0] = sub_0b43b10(&pRn->m_08);
    uint64_t v1 = pRn->m_10.m_view.m_00;
    pRes[1] = sub_0b43b10(&v1);
    uint64_t v2 = pRn->m_20.m_view.m_00;
    pRes[2] = sub_0b43b10(&v2);
    uint64_t v3 = pRn->m_30.m_view.m_00;
    pRes[3] = sub_0b43b10(&v3);
    uint64_t v4 = pRn->m_40.m_view.m_00;
    pRes[4] = sub_0b43b10(&v4);
    uint64_t rw1 = pRn->m_70.m_rwView.m_00;
    pRes[5] = GetVSharp(&rw1);
    uint64_t rw2 = pRn->m_50.m_rwView.m_00;
    pRes[6] = GetVSharp(&rw2);
    Unk_MeshSrt srt;
    srt.m_00 = pRes;
    srt.m_08 = pConst;
    // Render globals +0x1e8: the recompute-normals compute shader [V].
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x1e8));
    SetCsSrt(ppCompute, &srt, 0x10);
    RECON_ASSERT(pDoneLabel, "pDoneLabel", MESH_FILE, "Deform", 0x435);
    // UNRESOLVED: "" is also passed in r9 (unread sixth argument).
    sub_0b2c540(ppCompute, (uint32_t)((numVertexes + 0x3ff) / 0x400), 1, 1, pDoneLabel);
}

// @func 0x00b6f9f0
// UNRESOLVED: a lone `ret` with no caller and no reference in the image; arguments unknown.
void sub_0b6f9f0()
{
}

// @func 0x00b6fa00
// Recompute-normals deformer release.  No callers in the image.
void sub_0b6fa00(Unk_NgenRecomputeNormals* pRn)
{
    pRn->m_10.Destroy();
    pRn->m_20.Destroy();
    pRn->m_30.Destroy();
    pRn->m_40.Destroy();
    pRn->m_70.Destroy();
    pRn->m_50.Destroy();
}

// @func 0x00b6fa50
// Wind deformer setup: three views and three words, and an RW result buffer of
// numVertexes * stride bytes.  The third argument is not read.  No callers in the image.
void sub_0b6fa50(Unk_NgenWind* pWind, void* pDevice, void* pUnused, uint32_t numVertexes, uint32_t w58,
                 uint32_t stride, uint32_t w60, uint64_t view08, uint64_t view10, uint64_t view18)
{
    (void)pUnused;
    pWind->m_58 = w58;
    pWind->m_5c = stride;
    pWind->m_60 = w60;
    pWind->m_08 = view08;
    pWind->m_10 = view10;
    pWind->m_18 = view18;
    pWind->m_20.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), stride * numVertexes, 4, 0x89, 0, 0);
    sub_0b2db90(&pWind->m_20, "wind-position-result-buffer");
    sub_0b2ddd0(&pWind->m_20.m_view, "wind-position-result-texture");
    sub_0b2ddd0(&pWind->m_20.m_rwView, "wind-position-result-rwbuffer");
    pWind->m_64 = numVertexes;
}

// @func 0x00b6fb10
// Wind deformer discard: re-allocate the result buffer memory.  No callers in the image.
void sub_0b6fb10(Unk_NgenWind* pWind)
{
    sub_0b43870(&pWind->m_20.m_pMemory);
}

// @func 0x00b6fe20
// Wind deformer release.  No callers in the image.
void sub_0b6fe20(Unk_NgenWind* pWind)
{
    pWind->m_20.Destroy();
}

// ===========================================================================
// Part 2 (render-3): 0xb70320 onwards.
// ===========================================================================

// .bss
bool g_1a75a12;   // disables the bounding-box upload of 0xb74410 [V 0xb7442d]

// Blend-shape patch buffers built by 0xb70320 (records of 0x18 bytes at Unk_NgenMesh270::m_250
// [V 0xb702d5]); file-local view.
struct Unk_NgenBlendPatchSet
{
    uint32_t          m_00;   // +0x00 copied from the source +0x24
    uint32_t          m_04;   // +0x04 patch count
    Unk_VertexStream* m_08;   // +0x08 one stream per patch
    Unk_Buffer*       m_10;   // +0x10 one index buffer per patch
};
// Source of 0xb70320 (the caller passes an entry of the source record's +0x70 table); file-local view.
struct Unk_NgenBlendPatchSrc
{
    uint8_t                     pad_00[0x10];
    const Unk_VertexStreamDesc* m_10;   // +0x10 stream descriptions
    void* const*                m_18;   // +0x18 index data per patch
    uint32_t                    m_20;   // +0x20 patch count
    uint32_t                    m_24;
};

// @func 0x00b70320
// Create the blend-shape patch streams and index buffers ('blend-shape-patch-index-buffer' /
// '-texture').  Caller: sub_0b6fe30.
// UNRESOLVED: rdi is never read; the caller's rdi at the call is not established.
void sub_0b70320(void* pUnused, void* pDevice, Unk_NgenBlendPatchSet* pOut, const Unk_NgenBlendPatchSrc* pSrc)
{
    const uint32_t count = pSrc->m_20;
    const uint32_t a24 = pSrc->m_24;
    const Unk_VertexStreamDesc* pDesc = pSrc->m_10;
    void* const* ppData = pSrc->m_18;
    pOut->m_04 = count;
    pOut->m_08 = new (16u) Unk_VertexStream[count];
    pOut->m_10 = new (16u) Unk_Buffer[count]();
    pOut->m_00 = a24;
    for (uint32_t i = 0; i < count; ++i) {
        void* pData = ppData[i];
        const uint32_t numIndices = pDesc[i].m_size / pDesc[i].m_stride;
        sub_0b56b70(&pOut->m_08[i], pDevice, &pDesc[i], 1, 1);
        pOut->m_10[i].Create2(pDevice, Unk_GpuFormat(0x10), (uint64_t)pData, numIndices * 2, 1, 1, 0x39);
        sub_0b2db90(&pOut->m_10[i], "blend-shape-patch-index-buffer");
        sub_0b2ddd0(&pOut->m_10[i].m_view, "blend-shape-patch-index-texture");
    }
}

// @func 0x00b70eb0
// Free three arrays of the blend shapes (the result buffer is not released here).  No callers
// in the image.
void sub_0b70eb0(Unk_NgenBlendShapes* pBlend)
{
    if (pBlend->m_10) {
        sub_0c81070(pBlend->m_10);
        pBlend->m_10 = NULL;
    }
    if (pBlend->m_08) {
        sub_0c81070(pBlend->m_08);
        pBlend->m_08 = NULL;
    }
    if (pBlend->m_20) {
        sub_0c81070(pBlend->m_20);
        pBlend->m_20 = NULL;
    }
}

// @func 0x00b70f10
// Resolve each blend target attribute's weight name to its index in the weight table.  An id
// that is not found leaves the previous index.  No callers in the image.
void sub_0b70f10(Unk_NgenBlendShapes* pBlend, const Unk_NgenBlendWeights* pWeights)
{
    for (int64_t i = 0; i < pBlend->m_18; ++i) {
        Unk_NgenBlendTarget* pTarget = &pBlend->m_20[i];
        const int32_t numAttrs = (int32_t)pTarget->m_00;
        for (int32_t k = 0; k < numAttrs; ++k) {
            const uint64_t numWeights = pWeights->m_00;
            for (uint64_t j = 0; j < numWeights; ++j) {
                if (pTarget->m_a0[k] == pWeights->m_10[j]) {
                    pTarget->m_60[k] = (uint32_t)j;
                    break;
                }
            }
        }
    }
}

// @func 0x00b70fa0
// Blend weights discard: re-allocate the GPU buffer memory.  No callers in the image.
void sub_0b70fa0(Unk_NgenBlendWeights* pWeights)
{
    sub_0b43870(&pWeights->m_30.m_pMemory);
}

// Weight-name pairs of a mesh (third argument of 0xb70fb0); file-local view.
struct Unk_NgenWeightNamePair { const char* m_00; const char* m_08; };
struct Unk_NgenWeightDesc
{
    uint8_t                       pad_00[0x38];
    const Unk_NgenWeightNamePair* m_38;   // +0x38
    uint32_t                      m_40;   // +0x40 weight count
};
// Name table the second names are looked up in (fourth argument); file-local view.
struct Unk_NgenWeightTableRec { const char* m_00; uint8_t pad_08[0x10]; };   // 0x18 bytes
struct Unk_NgenWeightTable
{
    uint32_t                      m_00;   // +0x00 count
    uint8_t                       pad_04[4];
    const Unk_NgenWeightTableRec* m_08;
};

// @func 0x00b70fb0
// Create the blend weights: four arrays of m_00 entries (weights cleared, the two name ids of
// each pair, the index of the second name in pTable or -1) and the weight buffer.  Caller:
// sub_0b75b90.
void sub_0b70fb0(Unk_NgenBlendWeights* pWeights, void* pDevice, const Unk_NgenWeightDesc* pDesc,
                 const Unk_NgenWeightTable* pTable)
{
    const uint32_t count = pDesc->m_40;
    pWeights->m_00 = count;
    pWeights->m_08 = new float[count];
    pWeights->m_10 = new uint32_t[count];
    pWeights->m_18 = new int32_t[count];
    pWeights->m_20 = new uint32_t[count];
    for (uint64_t i = 0; i < pWeights->m_00; ++i) {
        const Unk_NgenWeightNamePair* pPairs = pDesc->m_38;
        pWeights->m_08[i] = 0.0f;
        pWeights->m_20[i] = StringToStringId(pPairs[i].m_00, true);
        pWeights->m_10[i] = StringToStringId(pPairs[i].m_08, true);
        pWeights->m_18[i] = -1;
        for (uint64_t j = 0; j < pTable->m_00; ++j) {
            if (StringToStringId(pTable->m_08[j].m_00, true) == pWeights->m_10[i]) {
                pWeights->m_18[i] = (int32_t)j;
                break;
            }
        }
    }
    pWeights->m_30.Create3(pDevice, Unk_GpuFormat(0x10), 0, pWeights->m_00, 4, 7, 1, 0x29);
}

// @func 0x00b71140
// Free the blend weight arrays.  No callers in the image.
void sub_0b71140(Unk_NgenBlendWeights* pWeights)
{
    if (pWeights->m_08) {
        sub_0c81070(pWeights->m_08);
        pWeights->m_08 = NULL;
    }
    if (pWeights->m_10) {
        sub_0c81070(pWeights->m_10);
        pWeights->m_10 = NULL;
    }
    if (pWeights->m_18) {
        sub_0c81070(pWeights->m_18);
        pWeights->m_18 = NULL;
    }
    if (pWeights->m_20) {
        sub_0c81070(pWeights->m_20);
        pWeights->m_20 = NULL;
    }
}

// @func 0x00b711b0
// Set the blend weights, printing each value ('Value %d: %8.4f').  Caller: sub_0afd010.
void sub_0b711b0(Unk_NgenBlendWeights* pWeights, uint32_t count, const float* pValues)
{
    for (uint32_t i = 0; i != count; ++i) {
        sub_0c84610(2);
        sub_0c84640("Value %d: %8.4f\n", i, (double)pValues[i]);
        pWeights->m_08[i] = pValues[i];
    }
}

// @func 0x00b71230
// Release a source mesh: its index buffer, vertex streams and skinning model.  Caller:
// sub_0b55660 (geo-group.cpp).
// INFERRED: Unk_NgenMesh270 (render.h) keeps +0x10 as two words and +0x28 as four; this function
// reads +0x10 as an Unk_Buffer, +0x20 as the stream count, +0x28 as the stream array and +0x30 as
// the skinning model [V 0xb7123d..0xb712e1], so they are cast here.
void sub_0b71230(Unk_NgenMesh270* mesh)
{
    ((Unk_Buffer*)mesh->m_10)->Destroy();
    for (int64_t i = 0; i < mesh->m_20; ++i)
        sub_0b56dd0(&((Unk_VertexStream*)mesh->m_28[0])[i]);
    if (mesh->m_28[0]) {
        sub_0c81070((void*)mesh->m_28[0]);
        mesh->m_28[0] = 0;
    }
    Unk_NgenSkinningModel* pModel = (Unk_NgenSkinningModel*)mesh->m_28[1];
    if (pModel) {
        // UNRESOLVED: the inlined model release compares byte +0x53 with 0 and never uses the
        // result [V 0xb7129f] (as in 0xb6e2d0); not reproduced.
        if (pModel->m_30) {
            sub_0c81070(pModel->m_30);
            pModel->m_30 = NULL;
        }
        if (pModel->m_18) {
            sub_0c81070(pModel->m_18);
            pModel->m_18 = NULL;
        }
        pModel->m_20.Destroy();
        pModel->m_40.Destroy();
        delete (Unk_NgenSkinningModel*)mesh->m_28[1];
        mesh->m_28[1] = 0;
    }
}

// Fade parameters of a sub-mesh (0x14 bytes, built by 0xb713a0); file-local view.
struct Unk_NgenFade
{
    Unk_NgenFade();   // 0xb71390
    bool  m_00;   // +0x00 filled in
    bool  m_01;   // +0x01 first range enabled
    bool  m_02;   // +0x02 second range enabled
    bool  m_03;   // +0x03 set when the first range is off
    float m_04;   // +0x04 first range start
    float m_08;   // +0x08 first range end
    float m_0c;   // +0x0c second range start
    float m_10;   // +0x10 second range end
};
// Owner of the fade settings (+0x20 flags record, +0x48 ranges); type not established, file-local
// view [V 0xb71310, 0xb71330].
struct Unk_NgenFadeRanges { float m_00; float m_04; float m_08; float m_0c; };
struct Unk_NgenFadeSource
{
    uint8_t                   pad_00[0x20];
    const bool*               m_20;   // +0x20 bytes +0x01 / +0x0d enable the two ranges
    uint8_t                   pad_28[0x20];
    const Unk_NgenFadeRanges* m_48;   // +0x48
};
// g_181a770 (settings block, unk/camera.h) fields read here; file-local view.
struct Unk_NgenFadeSettings
{
    uint8_t pad_000[0x380];
    bool    m_380;   // use the overrides below for the first range
    uint8_t pad_381[3];
    float   m_384;
    float   m_388;
    float   m_38c;   // scale of every range
};
static inline const Unk_NgenFadeSettings* Unk_FadeSettings()
{
    return (const Unk_NgenFadeSettings*)g_181a770;
}

// @func 0x00b71310
// No callers in the image.
void sub_0b71310(const Unk_NgenFadeSource* pSrc, bool* pFirst, bool* pSecond)
{
    if (pSrc->m_20) {
        *pFirst = pSrc->m_20[1];
        *pSecond = pSrc->m_20[0xd];
    } else {
        *pFirst = false;
        *pSecond = false;
    }
}

// @func 0x00b71330
// No callers in the image.
void sub_0b71330(const Unk_NgenFadeSource* pSrc, float* pStart, float* pEnd)
{
    if (pSrc->m_48) {
        *pStart = pSrc->m_48->m_00;
        *pEnd = pSrc->m_48->m_04;
    } else {
        *pStart = 0.0f;
        *pEnd = 1.0f;
    }
}

// @func 0x00b71360
// No callers in the image.
void sub_0b71360(const Unk_NgenFadeSource* pSrc, float* pStart, float* pEnd)
{
    if (pSrc->m_48) {
        *pStart = pSrc->m_48->m_08;
        *pEnd = pSrc->m_48->m_0c;
    } else {
        *pStart = 0.0f;
        *pEnd = 0.0f;
    }
}

// @func 0x00b71390
// Fade parameters constructor.  No callers in the image.
Unk_NgenFade::Unk_NgenFade()
    : m_00(false), m_01(false), m_02(false), m_03(false), m_04(0.0f), m_08(0.0f), m_0c(0.0f), m_10(1.0f)
{
}

// @func 0x00b713a0
// Fill the fade parameters from their source (0xb71310 / 0xb71330 / 0xb71360 inlined).  No
// callers in the image.
void sub_0b713a0(Unk_NgenFade* pFade, const Unk_NgenFadeSource* pSrc)
{
    sub_0b71310(pSrc, &pFade->m_01, &pFade->m_02);
    if (pFade->m_01)
        sub_0b71330(pSrc, &pFade->m_04, &pFade->m_08);
    else
        pFade->m_03 = true;
    if (pFade->m_02)
        sub_0b71360(pSrc, &pFade->m_0c, &pFade->m_10);
    pFade->m_00 = true;
}

// Returned in xmm0 / xmm1 [V 0xb714f6].
struct Unk_NgenFadeScaleBias { float m_scale0, m_bias0, m_scale1, m_bias1; };

// @func 0x00b71420
// Scale and bias that map each fade range to 0..1: scale = 1 / (end - start + 1e-5),
// bias = -start * scale (ranges scaled by g_181a770 +0x38c; the first one taken from +0x384 /
// +0x388 when +0x380 is set).  A disabled range gives (0, 0) for the first and (0, 1) for the
// second; an unfilled record gives (0, 0, 0, 1).  No callers in the image.
Unk_NgenFadeScaleBias sub_0b71420(const Unk_NgenFade* pFade)
{
    Unk_NgenFadeScaleBias r;
    if (!pFade->m_00) {
        r.m_scale0 = 0.0f;
        r.m_bias0 = 0.0f;
        r.m_scale1 = 0.0f;
        r.m_bias1 = 1.0f;
        return r;
    }
    r.m_scale0 = 0.0f;
    r.m_bias0 = 0.0f;
    r.m_scale1 = 0.0f;
    r.m_bias1 = 1.0f;
    if (pFade->m_01) {
        const Unk_NgenFadeSettings* g = Unk_FadeSettings();
        const float* pStart = g->m_380 ? &g->m_384 : &pFade->m_04;
        const float* pEnd = g->m_380 ? &g->m_388 : &pFade->m_08;
        const float start = g->m_38c * *pStart;
        const float scale = 1.0f / (g->m_38c * *pEnd - start + 1e-5f);
        r.m_scale0 = scale;
        r.m_bias0 = -(start * scale);
    }
    if (pFade->m_02) {
        const Unk_NgenFadeSettings* g = Unk_FadeSettings();
        const float start = g->m_38c * pFade->m_0c;
        const float scale = 1.0f / (g->m_38c * pFade->m_10 - start + 1e-5f);
        r.m_scale1 = scale;
        r.m_bias1 = -(start * scale);
    }
    return r;
}

// @func 0x00b71510
// Classify a (x, y) pair against the fade ranges: 0, 1 or 2.  The tests are kept exactly as
// compiled [V 0xb71578..0xb715e9].  No callers in the image.
int32_t sub_0b71510(const Unk_NgenFade* pFade, float x, float y)
{
    if (!pFade->m_01 && !pFade->m_02 && !pFade->m_03)
        return 0;
    int32_t r = 0;
    if (pFade->m_01) {
        const Unk_NgenFadeSettings* g = Unk_FadeSettings();
        const float* pStart = g->m_380 ? &g->m_384 : &pFade->m_04;
        const float* pEnd = g->m_380 ? &g->m_388 : &pFade->m_08;
        const float start = g->m_38c * *pStart;
        const float end = g->m_38c * *pEnd;
        if (end > start) {
            r = 2;
            if (!(x > end))
                r = y > start;
        } else if (x > end) {
            r = 2;
        }
    }
    if (pFade->m_02) {
        const float scale = Unk_FadeSettings()->m_38c;
        const float start = pFade->m_0c * scale;
        const float end = pFade->m_10 * scale;
        if (end > start) {
            if (x > end)
                return r;
            return (y <= start) + 1;
        }
        if (end > y)
            return 2;
    }
    return r;
}

// @func 0x00b715f0
// Morph targets constructor.  No callers in the image (inlined at the new in 0xb72ab0).
Unk_NgenMorph::Unk_NgenMorph() : m_00(0), m_02(0), m_04(0), m_40(NULL)
{
}

// @func 0x00b71620
// Create the morph targets: one record per source entry (name id, index -1, count, index and
// weight arrays) and a semantic-0xe stream of numVertexes entries.  Caller: sub_0b72ab0.
void sub_0b71620(Unk_NgenMorph* pMorph, void* pDevice, const Unk_NgenMorphSrc* pSrc, int32_t numVertexes)
{
    pMorph->m_04 = numVertexes;
    pMorph->m_00 = pSrc->m_04;
    Unk_NgenMorphRec* pRecs = (Unk_NgenMorphRec*)sub_0c810b0((uint64_t)pMorph->m_00 * 0x20, 0x10);
    pMorph->m_40 = pRecs;
    for (int64_t i = 0; i < pMorph->m_00; ++i) {
        pMorph->m_40[i].m_00 = StringToStringId(pSrc->m_08[i].m_00, true);
        pMorph->m_40[i].m_04 = -1;
        pMorph->m_40[i].m_08 = pSrc->m_08[i].m_08;
        pMorph->m_40[i].m_10 = (const uint16_t*)pSrc->m_08[i].m_10[0];
        pMorph->m_40[i].m_18 = (const float*)pSrc->m_08[i].m_10[1];
    }
    sub_0b56630(&pMorph->m_10, pDevice, 0xe, (uint16_t)numVertexes, 0x29, NULL, 4, 1);
}

// @func 0x00b71710
// Release the morph targets.  The record pointer is cleared twice (original).  No callers in
// the image (inlined into 0xb741c0).
void sub_0b71710(Unk_NgenMorph* pMorph)
{
    if (pMorph->m_40) {
        sub_0c81070(pMorph->m_40);
        pMorph->m_40 = NULL;
    }
    pMorph->m_40 = NULL;
    sub_0b56dd0(&pMorph->m_10);
}

// @func 0x00b71750
// Resolve each morph record's name to its index in pTable (-1 when absent) and mark the morph
// as matched.  No callers in the image.
void sub_0b71750(Unk_NgenMorph* pMorph, const Unk_NgenMorphTable* pTable)
{
    for (int64_t i = 0; i < pMorph->m_00; ++i) {
        int32_t index = -1;
        for (uint64_t j = 0; j < pTable->m_00; ++j) {
            if (pTable->m_28[j] == pMorph->m_40[i].m_00) {
                index = (int32_t)j;
                break;
            }
        }
        pMorph->m_40[i].m_04 = index;
    }
    pMorph->m_02 = 1;
}

// @func 0x00b717f0
// Accumulate the weighted morph factors per vertex into a frame buffer (context 0x32), map
// each sum to clamp(v, -1, 1) + 1 and point the morph stream's buffer at it.  Counts the
// 'Wrinkles' statistics.  Caller: sub_0b77ae0.
void sub_0b717f0(Unk_NgenMorph* pMorph, const float* pWeights)
{
    g_1a75768.m_00++;
    g_1a75768.m_04 += pMorph->m_04;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    float* pSum = (float*)sub_0c812c0((uint64_t)(uint32_t)pMorph->m_04 * 4, &ctx, 0x10);
    if (pMorph->m_04 != 0)
        memset(pSum, 0, (uint64_t)(uint32_t)pMorph->m_04 * 4);
    for (int64_t i = 0; i < pMorph->m_00; ++i) {
        const Unk_NgenMorphRec* pRec = &pMorph->m_40[i];
        const int64_t index = pRec->m_04;
        if (index < 0)
            continue;
        const float weight = pWeights[index];
        if (weight == 0.0f)
            continue;
        for (int64_t j = 0; j < pRec->m_08; ++j) {
            if (pRec->m_18[j] > 0.0f) {
                const uint32_t v = pRec->m_10[j];
                if (v < (uint32_t)pMorph->m_04)
                    pSum[v] = weight * pRec->m_18[j] + pSum[v];
            }
        }
    }
    for (uint64_t i = 0; i < (uint32_t)pMorph->m_04; ++i) {
        const float v = pSum[i];
        pSum[i] = (v > 1.0f) ? 2.0f : ((v < -1.0f ? -1.0f : v) + 1.0f);
    }
    uint64_t buffer = (uint64_t)pMorph->m_10.m_vtxBuf.m_pMemory;
    sub_0b43850(&buffer, pSum, (uint32_t)pMorph->m_04 * 4);
}

// View of the 0x64-byte record cleared by 0xb719f0 (owner not established); file-local view.
struct Unk_NgenMesh64
{
    uint32_t m_00;
    uint8_t  pad_04[4];
    uint64_t m_08, m_10, m_18, m_20, m_28;
    uint32_t m_30;
    uint8_t  pad_34[4];
    uint64_t m_38;
    int32_t  m_40;
    uint32_t m_44[8];
};

// @func 0x00b719f0
// Clear a record (+0x40 = -1).  No callers in the image.
void sub_0b719f0(Unk_NgenMesh64* p)
{
    p->m_00 = 0;
    p->m_38 = 0;
    p->m_08 = p->m_10 = p->m_18 = p->m_20 = p->m_28 = 0;
    p->m_30 = 0;
    p->m_40 = -1;
    for (int i = 0; i < 8; ++i)
        p->m_44[i] = 0;
}

// Arrays of a mesh object (Unk_NgenMesh::m_d8), freed by 0xb72880; file-local view.
struct Unk_NgenMeshArrays
{
    uint8_t pad_00[8];
    float*  m_08;   // +0x08 morph weights (read by 0xb77ae0)
    void*   m_10;
    uint8_t pad_18[8];
    void*   m_20;
    void*   m_28;
    uint8_t pad_30[8];
    void*   m_38;
    uint8_t pad_40[8];
    void*   m_48;
};

// @func 0x00b72880
// Free six arrays.  Caller: sub_0b76380.
void sub_0b72880(Unk_NgenMeshArrays* p)
{
    if (p->m_48) {
        sub_0c81070(p->m_48);
        p->m_48 = NULL;
    }
    if (p->m_38) {
        sub_0c81070(p->m_38);
        p->m_38 = NULL;
    }
    if (p->m_08) {
        sub_0c81070(p->m_08);
        p->m_08 = NULL;
    }
    if (p->m_10) {
        sub_0c81070(p->m_10);
        p->m_10 = NULL;
    }
    if (p->m_20) {
        sub_0c81070(p->m_20);
        p->m_20 = NULL;
    }
    if (p->m_28) {
        sub_0c81070(p->m_28);
        p->m_28 = NULL;
    }
}

// @func 0x00b72920
// Sub-mesh constructor.  Caller: sub_0b76570 (once per sub-mesh).
Unk_NgenSubMesh::Unk_NgenSubMesh()
    : m_00(0), m_04(0), m_08(0), m_10(), m_20(NULL), m_28(NULL), m_30(0), m_38(NULL), m_240(0),
      m_248(0), m_255(0), m_256(true), m_257(0), m_258(NULL), m_260(NULL), m_268(NULL), m_270(NULL),
      m_278(NULL), m_280(NULL), m_2d0(), m_2e0(NULL), m_2e8(0), m_2f0(NULL), m_300(), m_310(),
      m_320(NULL), m_328(0), m_32c(-1), m_330(0), m_334(0), m_340(), m_380(NULL)
{
    for (int i = 0; i < 32; ++i)
        m_40[i] = NULL;
    m_240 = 0;
    for (int i = 0; i < 16; ++i) {
        m_290[i].m_stream = -1;
        m_290[i].m_offset = 0;
        m_290[i].m_02 = 0;
        m_290[i].m_format = 0;
    }
}

// @func 0x00b73df0
// Register the constant buffers of every pass.  No callers in the image.
void sub_0b73df0(Unk_NgenSubMesh* pSub, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope, uint32_t a)
{
    for (int i = 0; i < 32; ++i) {
        if (pSub->m_40[i])
            sub_0b6b250(pSub->m_40[i], pDevice, pPool, scope, a);
    }
}

// @func 0x00b73e60
// Derive the sub-mesh flags from its passes and material: m_330 / m_334 (OR of the passes' two
// words), m_250, bits 0x100..0x4000 of m_240, m_32c (once) and the shader variant m_2e8.
// Callers: sub_0b72ab0, sub_0b75980 (tail).
// INFERRED: +0x39 of a pass's technique (Unk_NgenMatParamDesc) is a byte flag [V 0xb73eea].
void sub_0b73e60(Unk_NgenSubMesh* pSub)
{
    pSub->m_330 = 0;
    pSub->m_334 = 0;
    for (int i = 0; i < 32; ++i) {
        if (pSub->m_40[i]) {
            pSub->m_330 |= pSub->m_40[i]->m_00;
            pSub->m_334 |= pSub->m_40[i]->m_04;
        }
    }
    bool pass9 = false;
    bool flag39 = false;
    for (uint64_t i = 0; i < 32; ++i) {
        Unk_NgenMatParam* pPass = pSub->m_40[i];
        if (pPass == NULL)
            continue;
        if (i - 9 < 2)
            pass9 = true;
        else if (i <= 3 && ((const uint8_t*)pPass->m_20)[0x39])
            flag39 = true;
    }
    pSub->m_250 = pass9 ? 5 : (flag39 ? 4 : 0);
    uint64_t flags = pSub->m_240;
    flags = pSub->m_40[22] ? (flags | 0x400) : (flags & ~(uint64_t)0x400);
    flags = pSub->m_40[29] ? (flags | 0x800) : (flags & ~(uint64_t)0x800);
    const uint32_t all = pSub->m_334 | pSub->m_330;
    flags = pSub->m_40[17] ? (flags | 0x4000) : (flags & ~(uint64_t)0x4000);
    flags = (all & 0x100) ? (flags | 0x100) : (flags & ~(uint64_t)0x100);
    flags = (all & 0x20000000) ? (flags | 0x200) : (flags & ~(uint64_t)0x200);
    flags = pSub->m_40[16] ? (flags | 0x2000) : (flags & ~(uint64_t)0x2000);
    pSub->m_240 = flags;
    if (pSub->m_32c == -1)
        pSub->m_32c = (all & 0x40000000) ? -1 : 0;
    pSub->m_2e8 = 1;
    const Unk_NgenMaterial* pMat = pSub->m_38;
    // UNRESOLVED: 0x6817d2c0 / 0xf2064703 are 32-bit ids at material +0x68; their names are unknown.
    if (pMat->m_68 != 0x6817d2c0) {
        if (pMat->m_68 == 0xf2064703)
            pSub->m_2e8 = 0x21;
        else
            pSub->m_2e8 = 3;
    }
    if (pMat->m_61)
        pSub->m_2e8 = 9;
    if (pMat->m_10 && pSub->m_40[0] && pSub->m_40[0]->m_20 && ((const uint8_t*)pSub->m_40[0]->m_20)[0x39])
        pSub->m_2e8 |= 4;
}

// Rebuild the attribute V#s from the slots (body of 0xb74070 / 0xb74520).
static inline void Unk_BuildSlotBuffers(Unk_NgenSubMesh* pSub)
{
    for (int i = 0; i < 16; ++i) {
        const Unk_NgenAttrSlot* pSlot = &pSub->m_290[i];
        if (pSlot->m_stream < 0) {
            pSub->m_140[i].m_00 = 0;
            pSub->m_140[i].m_08 = 0;
            continue;
        }
        const Unk_VertexStream* pStream = &pSub->m_20[pSlot->m_stream];
        uint64_t buffer = (uint64_t)pStream->m_vtxBuf.m_pMemory;
        pSub->m_140[i] = sub_0b43900(&buffer, pSlot->m_offset, pStream->m_stride, pSlot->m_format,
                                     pStream->m_numVertexes);
    }
}

// @func 0x00b74070
// Rebuild the attribute buffers of the 16 slots.  No callers in the image.
void sub_0b74070(Unk_NgenSubMesh* pSub)
{
    Unk_BuildSlotBuffers(pSub);
}

// @func 0x00b74130
// Unregister the constant buffers of every pass.  No callers in the image.
void sub_0b74130(Unk_NgenSubMesh* pSub, Unk_CBufferPool* pPool, uint32_t scope)
{
    for (int i = 0; i < 32; ++i) {
        if (pSub->m_40[i])
            UnregisterConstantBuffers(pSub->m_40[i], pPool, scope);
    }
}

// @func 0x00b74180
// No callers in the image.
uint32_t sub_0b74180(const Unk_NgenSubMesh* pSub, uint32_t pass)
{
    return pSub->m_40[pass] ? pSub->m_40[pass]->m_00 : 0;
}

// @func 0x00b741a0
// No callers in the image.
uint32_t sub_0b741a0(const Unk_NgenSubMesh* pSub, uint32_t pass)
{
    return pSub->m_40[pass] ? pSub->m_40[pass]->m_04 : 0;
}

// @func 0x00b741c0
// Release a sub-mesh: pass constant buffers (scope 5), its pool and buffers, vertex streams and
// every deformer (their release functions inlined).  Caller: sub_0b76f10.
void sub_0b741c0(Unk_NgenSubMesh* pSub)
{
    for (int i = 0; i < 32; ++i) {
        if (pSub->m_40[i])
            UnregisterConstantBuffers(pSub->m_40[i], &pSub->m_340, 5);
    }
    sub_0b621d0(&pSub->m_340);
    sub_0b43570(&pSub->m_2f0);
    pSub->m_2d0.Destroy();
    sub_0b43570(&pSub->m_2e0);
    for (int64_t i = 0; i < pSub->m_08; ++i)
        sub_0b56dd0(&pSub->m_20[i]);
    if (pSub->m_280) {
        pSub->m_280->m_20.Destroy();
        delete pSub->m_280;
        pSub->m_280 = NULL;
    }
    if (Unk_NgenRecomputeNormals* pRn = pSub->m_278) {
        pRn->m_10.Destroy();
        pRn->m_20.Destroy();
        pRn->m_30.Destroy();
        pRn->m_40.Destroy();
        pRn->m_70.Destroy();
        pRn->m_50.Destroy();
        delete pSub->m_278;
        pSub->m_278 = NULL;
    }
    if (pSub->m_270) {
        pSub->m_270->m_00.Destroy();
        delete pSub->m_270;
        pSub->m_270 = NULL;
    }
    if (pSub->m_380) {
        sub_0c81070(pSub->m_380);
        pSub->m_380 = NULL;
    }
    if (Unk_NgenMorph* pMorph = pSub->m_258) {
        if (pMorph->m_40) {
            sub_0c81070(pMorph->m_40);
            pMorph->m_40 = NULL;
        }
        pMorph->m_40 = NULL;
        sub_0b56dd0(&pMorph->m_10);
        delete pSub->m_258;
        pSub->m_258 = NULL;
    }
    if (Unk_NgenShapeStream* pStream = pSub->m_268) {
        if (pStream->m_30 != 0 && g_1524a70.field_28 != NULL)
            g_1524a70.field_28->sub_0a48ab0(pStream->m_30);
        pStream->m_20.Destroy();
        delete pSub->m_268;
        pSub->m_268 = NULL;
    }
    if (pSub->m_20) {
        sub_0c81070(pSub->m_20);
        pSub->m_20 = NULL;
    }
    pSub->m_320 = NULL;
}

// @func 0x00b74410
// Upload the bounding box (min.xyz, -777.666, max.xyz, 777.666) into the +0x2e0 constant
// buffer unless g_1a75a12 is set.  No callers in the image.
void sub_0b74410(Unk_NgenSubMesh* pSub)
{
    if (!sub_0b438f0(&pSub->m_2e0) || g_1a75a12)
        return;
    sub_0b43870(&pSub->m_2e0);
    float* p = (float*)sub_0b43830(&pSub->m_2e0);
    p[0] = pSub->m_300.m[0];
    p[1] = pSub->m_300.m[1];
    p[2] = pSub->m_300.m[2];
    p[3] = -777.666f;
    p[4] = pSub->m_310.m[0];
    p[5] = pSub->m_310.m[1];
    p[6] = pSub->m_310.m[2];
    p[7] = 777.666f;
}

// @func 0x00b74520
// Rebuild the attribute buffers of the 16 slots when the deformers are enabled.  Caller:
// CollectVertexStreamJob.
void sub_0b74520(Unk_NgenSubMesh* pSub)
{
    if (pSub->m_256)
        Unk_BuildSlotBuffers(pSub);
}

// @func 0x00b745f0
// When flag 8 is set and slots 0 and 1 are in use, write 0x20 bytes of shader constants (a,
// b << 16 | m_2e8, triangle count, then stride and offset of slots 0 and 1) and submit them.
// No callers in the image.
bool sub_0b745f0(Unk_NgenSubMesh* pSub, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    if (!(pSub->m_240 & 8))
        return false;
    if (!pSub->m_256)
        return false;
    const int64_t s0 = pSub->m_290[0].m_stream;
    if (s0 < 0)
        return false;
    const int64_t s1 = pSub->m_290[1].m_stream;
    if (s1 < 0)
        return false;
    const Unk_VertexStream* pStreams = pSub->m_20;
    const int32_t numTriangles = pSub->m_00 / 3;
    uint32_t* p = (uint32_t*)sub_0b436b0(&pSub->m_2f0, 0x20, NULL);
    p[0] = a;
    p[1] = (b << 16) | pSub->m_2e8;
    p[2] = numTriangles;
    p[4] = pSub->m_290[0].m_offset;
    p[3] = pStreams[s0].m_stride;
    p[6] = pSub->m_290[1].m_offset;
    p[5] = pStreams[s1].m_stride;
    sub_0b437d0(&pSub->m_2f0, pCtx, p, 0x20);
    return true;
}

// @func 0x00b74720
// Dispatch the per-sub-mesh compute pass: constant buffer +0x2f0 at slot 1, then four views
// (index buffer, the streams of slots 0 and 1, and the bounding-box buffer: a temporary view
// of +0x2e0 when it has memory, otherwise the +0x2d0 buffer's view), one group per 64
// triangles.  Caller: sub_0b78460.
void sub_0b74720(Unk_NgenSubMesh* pSub, Unk_GfxContext* pCtx)
{
    const int64_t s1 = pSub->m_290[1].m_stream;
    const Unk_VertexStream* pStreams = pSub->m_20;
    const int64_t s0 = pSub->m_290[0].m_stream;
    void* cb = pSub->m_2f0;
    sub_0b31df0(pCtx, 1, 1, &cb);
    void* view = NULL;
    const uint64_t cpu = sub_0b43830(&pSub->m_2e0);
    if (cpu)
        sub_0b43a10(&view, (Unk_GfxDevice*)sub_0b3a610(), pSub->m_2e0, 0);
    else
        view = (void*)pSub->m_2d0.m_view.m_00;
    void* views[4];
    views[0] = (void*)pSub->m_10.m_view.m_00;
    views[1] = (void*)pStreams[s0].m_vtxBuf.m_view.m_00;
    views[2] = (void*)pStreams[s1].m_vtxBuf.m_view.m_00;
    views[3] = view;
    sub_0b32210(pCtx, 1, 4, views);
    void* label = NULL;
    sub_0b30340(pCtx, (uint32_t)(pSub->m_00 / 3 + 0x3f) >> 6, 1, 1, &label);
    if (cpu)
        sub_0b41620(&view);
}

// @func 0x00b75930
// Bounding box of a sub-mesh with the given transform rows.  Callers: sub_0a9bf80,
// sub_0a9c0c0, sub_0a9c1f0 (background.cpp).
Unk_BgXformBox sub_0b75930(const void* pSubMesh, const Unk_Vec4f* pRows)
{
    const Unk_NgenSubMesh* pSub = (const Unk_NgenSubMesh*)pSubMesh;
    Unk_BgXformBox box;
    box.m_min = pSub->m_300;
    box.m_max = pSub->m_310;
    box.m_rows[0] = pRows[0];
    box.m_rows[1] = pRows[1];
    box.m_rows[2] = pRows[2];
    box.m_rows[3] = pRows[3];
    return box;
}

// Third argument of 0xb75980 (owner not established); file-local view.
struct Unk_NgenMatBind { uint8_t pad_00[0x28]; void* m_28; };

// @func 0x00b75980
// Bind a material to a sub-mesh (both pointers required): fill the passes, store the material
// and update the flags (0xb73e60).  Caller: sub_0afd010.
void sub_0b75980(Unk_NgenSubMesh* pSub, Unk_NgenMaterial* pMat, const Unk_NgenMatBind* pBind)
{
    if (pMat == NULL || pBind == NULL)
        return;
    sub_0b6c0e0(pSub->m_40, 0, pMat, pBind->m_28);
    pSub->m_38 = pMat;
    sub_0b73e60(pSub);
}

// Bone source (third argument of 0xb759c0 / 0xb75ad0; owner not established); file-local view.
struct Unk_NgenBoneSrc
{
    uint8_t  pad_00[0x24];
    uint16_t m_24;   // +0x24 bone count (buffers of 0x30 bytes per bone)
    uint8_t  pad_26[0x12];
    void*    m_38;
};

// @func 0x00b759c0
// Create the bone buffers: 'bone-buffer' (0x30 bytes per bone) and the 0x40-byte
// 'prev-delta-buffer'.  No callers in the image.
void sub_0b759c0(Unk_NgenMeshE8* pBones, void* pDevice, const Unk_NgenBoneSrc* pSrc, uint32_t a, uint32_t b)
{
    const uint32_t numBones = pSrc->m_24;
    pBones->m_50 = numBones;
    pBones->m_30 = pSrc->m_38;
    pBones->m_5c = false;
    pBones->m_5d = false;
    pBones->m_00.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), numBones * 0x30, 7, 8, 0, 0);
    sub_0b2db90(&pBones->m_00, "bone-buffer");
    sub_0b2ddd0(&pBones->m_00.m_view, "bone-texture");
    pBones->m_54 = a;
    pBones->m_58 = b;
    pBones->m_38 = 0;
    pBones->m_40 = NULL;
    pBones->m_48 = NULL;
    pBones->m_20.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), 0x40, 7, 8, 0, 0);
    sub_0b2db90(&pBones->m_20, "prev-delta-buffer");
    sub_0b2ddd0(&pBones->m_20.m_view, "prev-delta-texture");
}

// @func 0x00b75ad0
// Create the 'prev-bone-buffer'.  No callers in the image.
void sub_0b75ad0(Unk_NgenMeshE8* pBones, void* pDevice, const Unk_NgenBoneSrc* pSrc)
{
    pBones->m_10.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), (uint32_t)pSrc->m_24 * 0x30, 7, 8, 0, 0);
    sub_0b2db90(&pBones->m_10, "prev-bone-buffer");
    sub_0b2ddd0(&pBones->m_10.m_view, "prev-bone-texture");
}

// @func 0x00b75b50
// Release the bone buffers.  No callers in the image (inlined into 0xb76380).
void sub_0b75b50(Unk_NgenMeshE8* pBones)
{
    pBones->m_10.Destroy();
    pBones->m_20.Destroy();
    pBones->m_00.Destroy();
}

// Object read by 0xb75b80 (caller sub_0aecc50; type not established); file-local view.
struct Unk_NgenMesh108 { uint8_t pad_00[0x10]; void* m_10; };
struct Unk_NgenMeshView108 { uint8_t pad_00[0x108]; const Unk_NgenMesh108* m_108; };

// @func 0x00b75b80
// Caller: sub_0aecc50.
void* sub_0b75b80(const Unk_NgenMeshView108* p)
{
    return p->m_108->m_10;
}

// Arguments of 0xb762f0 (owners not established); file-local views.
struct Unk_NgenBoneCount { uint8_t pad_00[4]; int32_t m_04; };

// @func 0x00b762f0
// Create the mesh's 'prev-bone-buffer' when pCount->m_04 > 0, the source has bones and the
// bone buffers exist.  No callers in the image.
void sub_0b762f0(Unk_NgenMesh* mesh, void* pDevice, const Unk_NgenBoneCount* pCount, const Unk_NgenBoneSrc* pSrc)
{
    if (pCount->m_04 <= 0)
        return;
    const uint32_t numBones = pSrc->m_24;
    if (numBones == 0)
        return;
    Unk_NgenMeshE8* pBones = mesh->m_e8;
    if (pBones == NULL)
        return;
    pBones->m_10.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), numBones * 0x30, 7, 8, 0, 0);
    sub_0b2db90(&pBones->m_10, "prev-bone-buffer");
    sub_0b2ddd0(&pBones->m_10.m_view, "prev-bone-texture");
}

// Objects of Unk_NgenMesh::m_f0 / m_f8 (file-local views).
struct Unk_NgenMeshF0 { uint8_t pad_00[8]; void* m_08; void* m_10; };
struct Unk_NgenMeshF8 { uint8_t m_00; };   // INFERRED: contents not read here

// @func 0x00b76380
// Release the mesh object's bone buffers, arrays, blend weights and the +0xf0 / +0xf8 objects.
// The +0xf0 arrays are freed without clearing their pointers (original).  Caller: sub_0b76f10
// (tail).
void sub_0b76380(Unk_NgenMesh* mesh)
{
    if (mesh->m_e8) {
        Unk_NgenMeshE8* pBones = mesh->m_e8;
        pBones->m_10.Destroy();
        pBones->m_20.Destroy();
        pBones->m_00.Destroy();
        delete mesh->m_e8;
        mesh->m_e8 = NULL;
    }
    if (mesh->m_d8) {
        sub_0b72880(mesh->m_d8);
        delete mesh->m_d8;
        mesh->m_d8 = NULL;
    }
    if (Unk_NgenBlendWeights* pWeights = mesh->m_e0) {
        if (pWeights->m_08) {
            sub_0c81070(pWeights->m_08);
            pWeights->m_08 = NULL;
        }
        if (pWeights->m_10) {
            sub_0c81070(pWeights->m_10);
            pWeights->m_10 = NULL;
        }
        if (pWeights->m_18) {
            sub_0c81070(pWeights->m_18);
            pWeights->m_18 = NULL;
        }
        if (pWeights->m_20) {
            sub_0c81070(pWeights->m_20);
            pWeights->m_20 = NULL;
        }
        delete mesh->m_e0;
        mesh->m_e0 = NULL;
    }
    if (mesh->m_f8) {
        delete mesh->m_f8;
        mesh->m_f8 = NULL;
    }
    if (mesh->m_f0) {
        if (mesh->m_f0->m_08)
            sub_0c81070(mesh->m_f0->m_08);
        if (mesh->m_f0->m_10)
            sub_0c81070(mesh->m_f0->m_10);
        delete mesh->m_f0;
        mesh->m_f0 = NULL;
    }
}

// @func 0x00b764f0
// Set the bone source pointer and flag of the mesh's bone buffers (the third argument is not
// read).  Callers: sub_0aa0800, sub_0aa0ff0, sub_0aa24e0, sub_0aa43b0.
void sub_0b764f0(void* pMesh, void* pValue, uint32_t unused, bool flag)
{
    Unk_NgenMeshE8* pBones = ((Unk_NgenMesh*)pMesh)->m_e8;
    pBones->m_30 = pValue;
    pBones->m_5c = flag;
}

// @func 0x00b76500
// Caller: sub_0afd010.
void sub_0b76500(Unk_NgenMesh* mesh, void* p)
{
    mesh->m_e8->m_40 = p;
}

// @func 0x00b76510
// Caller: sub_0afd010.
void sub_0b76510(Unk_NgenMesh* mesh, void* p)
{
    mesh->m_e8->m_48 = p;
}

// @func 0x00b76520
// Bounding box and transform rows of the mesh object.  Callers: sub_0a9bd10, sub_0a9bdd0,
// sub_0a9be70 (background.cpp).
Unk_BgXformBox sub_0b76520(const Unk_NgenMesh* pMesh)
{
    Unk_BgXformBox box;
    box.m_min = pMesh->m_90;
    box.m_max = pMesh->m_a0;
    box.m_rows[0] = pMesh->m_50[0];
    box.m_rows[1] = pMesh->m_50[1];
    box.m_rows[2] = pMesh->m_50[2];
    box.m_rows[3] = pMesh->m_50[3];
    return box;
}

// @func 0x00b76f10
// Release the mesh object: for every sub-mesh unregister its passes from the mesh pools +0x160
// (scope 3) and +0x1a0 (scope 4) and release it (0xb741c0); then two bone buffers, the +0xd0
// constant buffer, both pools and the sub-mesh array; finally 0xb76380.  Callers: sub_0afb120,
// sub_0b55d60, sub_0b82460, sub_0b824f0.
// INFERRED: Unk_ConstBuffer40 (render.h) is the Unk_CBufferPool of constructor 0xb62020; cast.
void sub_0b76f10(Unk_NgenMesh* mesh)
{
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        for (int k = 0; k < 32; ++k) {
            if (mesh->m_158[i].m_40[k])
                UnregisterConstantBuffers(mesh->m_158[i].m_40[k], (Unk_CBufferPool*)&mesh->m_160, 3);
        }
        for (int k = 0; k < 32; ++k) {
            if (mesh->m_158[i].m_40[k])
                UnregisterConstantBuffers(mesh->m_158[i].m_40[k], (Unk_CBufferPool*)&mesh->m_1a0, 4);
        }
        sub_0b741c0(&mesh->m_158[i]);
    }
    if (mesh->m_e8) {
        mesh->m_e8->m_00.Destroy();
        mesh->m_e8->m_10.Destroy();
    }
    sub_0b43570(&mesh->m_d0);
    sub_0b621d0((Unk_CBufferPool*)&mesh->m_160);
    sub_0b621d0((Unk_CBufferPool*)&mesh->m_1a0);
    if (mesh->m_158) {
        sub_0c81070(mesh->m_158);
        mesh->m_158 = NULL;
    }
    mesh->m_150 = 0;
    sub_0b76380(mesh);
}

// @func 0x00b779f0
// Set the mesh bounding box when either corner moved (squared xyz distance > 1e-8) and copy
// it to every sub-mesh.  Callers: sub_0afd010, sub_0c16590.
void sub_0b779f0(Unk_NgenMesh* mesh, const Unk_Vec4f* pBox)
{
    const __m128 mn = UnkR_Load(pBox[0]);
    __m128 d = _mm_sub_ps(UnkR_Load(mesh->m_90), mn);
    d = _mm_mul_ps(d, d);
    float distMin = _mm_cvtss_f32(d) + _mm_cvtss_f32(_mm_shuffle_ps(d, d, 1)) +
                    _mm_cvtss_f32(_mm_shuffle_ps(d, d, 2));
    if (!(distMin > 1e-8f)) {
        __m128 e = _mm_sub_ps(UnkR_Load(mesh->m_a0), UnkR_Load(pBox[1]));
        e = _mm_mul_ps(e, e);
        float distMax = _mm_cvtss_f32(e) + _mm_cvtss_f32(_mm_shuffle_ps(e, e, 1)) +
                        _mm_cvtss_f32(_mm_shuffle_ps(e, e, 2));
        if (!(distMax > 1e-8f))
            return;
    }
    UnkR_Store(mesh->m_90, mn);
    mesh->m_a0 = pBox[1];
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        mesh->m_158[i].m_300 = mesh->m_90;
        mesh->m_158[i].m_310 = mesh->m_a0;
    }
}

// @func 0x00b77ae0
// Update the morph targets of every enabled sub-mesh from the mesh's +0xd8 weights.  Callers:
// SceneRenderingUpdateFgJob, sub_0ab1de0.
void sub_0b77ae0(Unk_NgenMesh* mesh)
{
    if (mesh->m_d8 == NULL)
        return;
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        Unk_NgenSubMesh* pSub = &mesh->m_158[i];
        if (pSub->m_256 && pSub->m_258)
            sub_0b717f0(pSub->m_258, mesh->m_d8->m_08);
    }
}

// Six setters of the mesh pool +0x160 (sub_0b63aa0 with a 32-bit key).
// UNRESOLVED: the keys (string ids) are not decoded.
// INFERRED: Unk_ConstBuffer40 is the Unk_CBufferPool of constructor 0xb62020; cast.

// @func 0x00b77b60
// Caller: sub_0afd010.
void sub_0b77b60(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x9f4ad919);
}

// @func 0x00b77b80
// Caller: sub_0b55a80 (geo-group.cpp).
void sub_0b77b80(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x9263c223);
}

// @func 0x00b77ba0
// Caller: sub_0afd010.
void sub_0b77ba0(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0xb0aa4f04);
}

// @func 0x00b77bc0
// Caller: sub_0afd010.
void sub_0b77bc0(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x67503478);
}

// @func 0x00b77be0
// Caller: sub_0afd010.
void sub_0b77be0(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x2d7af143);
}

// @func 0x00b77c00
// Caller: sub_0afd010.
void sub_0b77c00(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x322a7384);
}

// @func 0x00b77c20
// Caller: sub_0c46900.
void sub_0b77c20(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x32d51dff);
}

// @func 0x00b77c40
// World rows = local rows (+0x10..+0x40) times the parent transform (xyz of each local row
// weights the parent's first three rows; the last row adds the parent's fourth); clears flag 1
// and marks the transform constants (key 0x2b444d15) of the +0x160 pool.  Callers:
// UpdateRootTransform, sub_0c46900.
void sub_0b77c40(Unk_NgenMesh* mesh, const void* xform)
{
    const Unk_Vec4f* pParent = (const Unk_Vec4f*)xform;
    const __m128 p0 = UnkR_Load(pParent[0]);
    const __m128 p1 = UnkR_Load(pParent[1]);
    const __m128 p2 = UnkR_Load(pParent[2]);
    __m128 r[4];
    for (int i = 0; i < 4; ++i) {
        const __m128 l = UnkR_Load(mesh->m_10[i]);
        r[i] = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(l, l, 0xaa), p2),
                          _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(l, l, 0x00), p0),
                                     _mm_mul_ps(_mm_shuffle_ps(l, l, 0x55), p1)));
    }
    r[3] = _mm_add_ps(r[3], UnkR_Load(pParent[3]));
    UnkR_Store(mesh->m_50[0], r[0]);
    UnkR_Store(mesh->m_50[1], r[1]);
    UnkR_Store(mesh->m_50[2], r[2]);
    UnkR_Store(mesh->m_50[3], r[3]);
    *(uint8_t*)&mesh->m_b0 &= 0xfe;
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x2b444d15);
}

// @func 0x00b77d30
// When flag 1 is set, clear it and mark the transform constants (key 0x2b444d15).  Callers:
// SceneRenderingUpdateFgJob, sub_0ab1f00.
void sub_0b77d30(Unk_NgenMesh* mesh)
{
    uint16_t* pFlags = (uint16_t*)&mesh->m_b0;
    if (!(*pFlags & 1))
        return;
    *pFlags &= 0xfffe;
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x2b444d15);
}

// @func 0x00b77d60
// Upload the bone matrices (0x30 bytes per bone) to 'bone-buffer' unless both +0x5c flags are
// set; when the previous bones (+0x40) and 'prev-bone-buffer' exist upload them and the 0x40
// bytes at +0x48 to 'prev-delta-buffer' and set both flags.  Otherwise set both flags and
// upload an identity matrix (frame memory, context 0x32) to 'prev-delta-buffer'.  Callers:
// SceneRenderingUpdateFgJob, sub_0ab1f00, sub_0b55b60.
void sub_0b77d60(Unk_NgenMesh* mesh)
{
    Unk_NgenMeshE8* pBones = mesh->m_e8;
    if (!pBones->m_5c || !pBones->m_5d) {
        const uint32_t size = pBones->m_50 * 0x30;
        sub_0b43850((const uint64_t*)&pBones->m_00, pBones->m_30, size);
        pBones = mesh->m_e8;
        if (pBones->m_40 && pBones->m_10.m_pMemory && pBones->m_10.m_view.m_00) {
            sub_0b43850((const uint64_t*)&pBones->m_10, pBones->m_40, size);
            sub_0b43850((const uint64_t*)&mesh->m_e8->m_20, mesh->m_e8->m_48, 0x40);
            mesh->m_e8->m_5c = true;
            mesh->m_e8->m_5d = true;
            return;
        }
        pBones->m_5c = true;
        pBones->m_5d = true;
    }
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_Vec4f* pIdentity = (Unk_Vec4f*)sub_0c81270(0x40, &ctx, 0x10);
    UnkR_Store(pIdentity[0], _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    UnkR_Store(pIdentity[1], _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(pIdentity[2], _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    UnkR_Store(pIdentity[3], _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    sub_0b43850((const uint64_t*)&mesh->m_e8->m_20, pIdentity, 0x40);
}

// @func 0x00b77e70
// Set the local transform rows; flag 1 when they changed (memcmp), and copy them to the world
// rows +0x50.  Callers: sub_0afd010, sub_0c47a80.
// UNRESOLVED: particle-draw-reg.cpp declares this locally as (Unk_ParticleMesh*, const Unk_Mat44*)
// [V same registers]; the types here follow render.h's Unk_NgenMesh.
void sub_0b77e70(Unk_NgenMesh* mesh, const Unk_Vec4f* pRows)
{
    Unk_Vec4f old[4];
    old[0] = mesh->m_10[0];
    old[1] = mesh->m_10[1];
    old[2] = mesh->m_10[2];
    old[3] = mesh->m_10[3];
    const Unk_Vec4f r0 = pRows[0];
    mesh->m_10[0] = r0;
    const Unk_Vec4f r1 = pRows[1];
    mesh->m_10[1] = r1;
    const Unk_Vec4f r2 = pRows[2];
    mesh->m_10[2] = r2;
    const Unk_Vec4f r3 = pRows[3];
    mesh->m_10[3] = r3;
    if (memcmp(old, mesh->m_10, 0x40) != 0)
        *(uint8_t*)&mesh->m_b0 |= 1;
    mesh->m_50[0] = r0;
    mesh->m_50[1] = r1;
    mesh->m_50[2] = r2;
    mesh->m_50[3] = r3;
}

// @func 0x00b77f40
// Same key as 0xb77b80.  Callers: SceneRenderingUpdateFgJob, sub_0ab1e70.
void sub_0b77f40(Unk_NgenMesh* mesh)
{
    sub_0b63aa0((Unk_CBufferPool*)&mesh->m_160, 0x9263c223);
}

// @func 0x00b77f60
// Shape stream update of one sub-mesh.  No callers in the image.
void sub_0b77f60(Unk_NgenSubMesh* pSub, Unk_GfxContext* pCtx)
{
    if (pSub->m_268)
        sub_0b6e6f0(pSub->m_268, pCtx);
}

// @func 0x00b77f80
// Shape stream update of every sub-mesh when flag 0x40 is set.  No callers in the image.
void sub_0b77f80(Unk_NgenMesh* mesh, Unk_GfxContext* pCtx)
{
    if (!(*(const uint8_t*)&mesh->m_b0 & 0x40))
        return;
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        if (mesh->m_158[i].m_268)
            sub_0b6e6f0(mesh->m_158[i].m_268, pCtx);
    }
}

// @func 0x00b77ff0
// Bounding-box upload (0xb74410) of every sub-mesh.  Callers: SceneRenderingUpdateFgJob,
// sub_0ab1f90.
void sub_0b77ff0(Unk_NgenMesh* mesh)
{
    for (int64_t i = 0; i < mesh->m_150; ++i)
        sub_0b74410(&mesh->m_158[i]);
}

// @func 0x00b780c0
// With flag 8 set, RecomputeNormalsUpdate (0xb744a0, which only asserts 'false') inlined once
// per sub-mesh.  No callers in the image.
void sub_0b780c0(Unk_NgenMesh* mesh)
{
    if (!(*(const uint8_t*)&mesh->m_b0 & 8))
        return;
    for (int32_t i = 0; i < mesh->m_150; ++i)
        RECON_ASSERT(false, "false", MESH_FILE, "RecomputeNormalsUpdate", 0xd0c);
}

// @func 0x00b78150
// With flag 0x10 set, WindUpdate (0xb744e0, which only asserts 'false') inlined once per
// sub-mesh.  No callers in the image.
void sub_0b78150(Unk_NgenMesh* mesh)
{
    if (!(*(const uint8_t*)&mesh->m_b0 & 0x10))
        return;
    for (int32_t i = 0; i < mesh->m_150; ++i)
        RECON_ASSERT(false, "false", MESH_FILE, "WindUpdate", 0xd11);
}

// @func 0x00b781e0
// Rebuild the attribute buffers (0xb74520) of every sub-mesh.  Callers: sub_0c16590,
// sub_0c46900.
void sub_0b781e0(Unk_NgenMesh* mesh)
{
    for (int64_t i = 0; i < mesh->m_150; ++i)
        sub_0b74520(&mesh->m_158[i]);
}

// @func 0x00b78c80
// Register the pass constant buffers (0xb73df0) of every sub-mesh.  Caller: sub_0afb220.
void sub_0b78c80(Unk_NgenMesh* mesh, void* pDevice, Unk_CBufferPool* pPool, uint32_t scope, uint32_t a)
{
    for (int64_t i = 0; i < mesh->m_150; ++i)
        sub_0b73df0(&mesh->m_158[i], pDevice, pPool, scope, a);
}

// @func 0x00b78d20
// Unregister the pass constant buffers (0xb74130) of every sub-mesh.  Caller: sub_0afb120.
void sub_0b78d20(Unk_NgenMesh* mesh, Unk_CBufferPool* pPool, uint32_t scope)
{
    for (int64_t i = 0; i < mesh->m_150; ++i)
        sub_0b74130(&mesh->m_158[i], pPool, scope);
}

// @func 0x00b78db0
// OR of pass word +0x00 (0xb74180) over the sub-meshes.  Caller: sub_0b23b50.
uint32_t sub_0b78db0(const Unk_NgenMesh* mesh, uint32_t pass)
{
    uint32_t r = 0;
    for (int64_t i = 0; i < mesh->m_150; ++i)
        r |= sub_0b74180(&mesh->m_158[i], pass);
    return r;
}

// @func 0x00b78e00
// OR of pass word +0x04 (0xb741a0) over the sub-meshes.  Caller: sub_0b23b50.
uint32_t sub_0b78e00(const Unk_NgenMesh* mesh, uint32_t pass)
{
    uint32_t r = 0;
    for (int64_t i = 0; i < mesh->m_150; ++i)
        r |= sub_0b741a0(&mesh->m_158[i], pass);
    return r;
}

// @func 0x00b79840
// Four-component dot product, in every lane.  No callers in the image (inlined into 0xb79850).
__m128 sub_0b79840(__m128 a, __m128 b)
{
    __m128 m = _mm_mul_ps(a, b);
    m = _mm_hadd_ps(m, m);
    return _mm_hadd_ps(m, m);
}

// Planes tested by 0xb79850: count, then 16-byte planes from +0x10; file-local view.
struct Unk_NgenPlaneSet
{
    uint32_t  m_00;
    uint8_t   pad_04[0xc];
    Unk_Vec4f m_10[1];
};

// @func 0x00b79850
// Transform the box (pMin, pMax) by pXform (rows 0..2 scale, row 3 offset, w = 1) and return
// false when all eight corners are behind (dot < 0) one of the planes.  Caller: UpdateConstants.
bool sub_0b79850(const Unk_Vec4f* pMin, const Unk_Vec4f* pMax, const Unk_NgenPlaneSet* pPlanes,
                 const Unk_Vec4f* pXform)
{
    const uint64_t count = pPlanes->m_00;
    if (count == 0)
        return true;
    const __m128 mn = UnkR_Load(*pMin);
    const __m128 d = _mm_sub_ps(UnkR_Load(*pMax), mn);
    const __m128 r0 = UnkR_Load(pXform[0]);
    const __m128 r1 = UnkR_Load(pXform[1]);
    const __m128 r2 = UnkR_Load(pXform[2]);
    const __m128 zero = _mm_setzero_ps();
    const __m128 ax = _mm_blend_ps(_mm_mul_ps(r0, _mm_shuffle_ps(d, d, 0x00)), zero, 8);
    const __m128 ay = _mm_blend_ps(_mm_mul_ps(_mm_shuffle_ps(d, d, 0x55), r1), zero, 8);
    const __m128 az = _mm_blend_ps(_mm_mul_ps(_mm_shuffle_ps(d, d, 0xaa), r2), zero, 8);
    __m128 o = _mm_add_ps(_mm_mul_ps(r0, _mm_shuffle_ps(mn, mn, 0x00)),
                          _mm_mul_ps(_mm_shuffle_ps(mn, mn, 0x55), r1));
    o = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(mn, mn, 0xaa), r2), o);
    o = _mm_add_ps(o, UnkR_Load(pXform[3]));
    o = _mm_blend_ps(o, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const __m128 cx = _mm_add_ps(ax, o);
    const __m128 cz = _mm_add_ps(az, o);
    const __m128 cy = _mm_add_ps(ay, o);
    const __m128 cxz = _mm_add_ps(az, cx);
    const __m128 cyz = _mm_add_ps(ay, cz);
    const __m128 cxy = _mm_add_ps(ay, cx);
    const __m128 cxyz = _mm_add_ps(ay, cxz);
    for (uint64_t i = 0; i < count; ++i) {
        const __m128 p = UnkR_Load(pPlanes->m_10[i]);
        if (_mm_cvtss_f32(sub_0b79840(o, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cz, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cy, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cyz, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cx, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cxz, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cxy, p)) < 0.0f &&
            _mm_cvtss_f32(sub_0b79840(cxyz, p)) < 0.0f)
            return false;
    }
    return true;
}

// @func 0x00b799c0
// Whether a mesh takes part in a pass: bit idx of the +0xc8 bit set, at least one sub-mesh,
// flag 2 or 4 of +0xb0, neither bit 16 nor 17; then bit 18 or g_1526120 +0x1b == 0.  Callers:
// sub_0ab33a0, sub_0b533c0.
// INFERRED: +0xc8 is read as an array of 64-bit words (bit set) [V 0xb799c7].
bool sub_0b799c0(const Unk_NgenMesh* mesh, int32_t idx)
{
    const uint64_t* pBits = (const uint64_t*)&mesh->m_c8;
    if (!((pBits[(int64_t)idx >> 6] >> (idx & 63)) & 1))
        return false;
    if (mesh->m_150 == 0)
        return false;
    const uint32_t flags = mesh->m_b0;
    if (!(flags & 6))
        return false;
    if ((flags >> 16) & 3)
        return false;
    return ((flags >> 16) & 4) >> 2 | (g_1526120[0x1b] == 0);
}

// @func 0x00b7a610 sym=_ZN12Unk_NgenMeshD2Ev
// @func 0x00b7a620 sym=_ZN12Unk_NgenMeshD0Ev
// @func 0x00b7a630 sym=_ZThn320_N12Unk_NgenMeshD1Ev
// @func 0x00b7a640 sym=_ZThn320_N12Unk_NgenMeshD0Ev
// Mesh object destructor (vtable 0x14f1e50 slots 0 / 1, secondary-base thunks at 0x14f1e88 /
// 0x14f1e90).  Empty: the original destructor is a bare `ret` (the base destructors are empty;
// UNRESOLVED: render.h declares them out of line, so this build calls them).
Unk_NgenMesh::~Unk_NgenMesh()
{
}

// Deferred deformer commands: objects with a single-slot vtable whose one function runs a
// dispatch with the stored arguments.  file-local views; the vtables are 0x14f1ec8 (blend),
// 0x14f1ee0 (skin), 0x14f1ef8 (recompute normals) and 0x14f1f10 (wind).
// INFERRED: no common base class is visible (one slot each, no destructor).
class Unk_NgenBlendCmd
{
public:
    virtual void vf_00(void** ppCompute);
    const Unk_NgenBlendWeights* m_08;
    Unk_NgenBlendShapes*        m_10;
    uint32_t                    m_18;   // done label
};
class Unk_NgenSkinCmd
{
public:
    virtual void vf_00(void** ppCompute, const Unk_NgenSkinParams* pParams);
    Unk_NgenSubMesh* m_08;
    uint64_t         m_10;   // hA
    uint64_t         m_18;   // hB
    uint64_t         m_20;   // hC
    uint32_t         m_28;   // done label
    uint8_t          pad_2c[4];
    uint32_t*        m_30;   // wait label
    uint64_t*        m_38;   // labels cleared first
    int32_t          m_40;
};
class Unk_NgenRecomputeNormalsCmd
{
public:
    virtual void vf_00(void** ppCompute);
    Unk_NgenRecomputeNormals* m_08;
    uint32_t                  m_10;   // done label
    uint8_t                   pad_14[4];
    uint32_t                  m_18;
    uint8_t                   pad_1c[4];
    uint32_t*                 m_20;   // wait label
};
class Unk_NgenWindCmd
{
public:
    virtual void vf_00(void** ppCompute);
    Unk_NgenWind* m_08;
    uint32_t      m_10;
    uint8_t       pad_14[4];
    uint32_t      m_18;   // done label
    uint8_t       pad_1c[4];
    uint32_t*     m_20;   // wait label
};

// 0xb6fb20 (wind dispatch, not reconstructed; released).  INFERRED prototype from this caller
// and the recompute-normals dispatch 0xb6f770 it parallels [V 0xb7a750].
void sub_0b6fb20(Unk_NgenWind* pWind, void** ppCompute, uint32_t arg, uint32_t* pWait, uint32_t* pDone);

// @func 0x00b7a650
void Unk_NgenBlendCmd::vf_00(void** ppCompute)
{
    sub_0b6eb70(m_10, ppCompute, m_08, &m_18);
}

// @func 0x00b7a670
// Skin command: 0xb6f110 inlined.
void Unk_NgenSkinCmd::vf_00(void** ppCompute, const Unk_NgenSkinParams* pParams)
{
    sub_0b6f110(m_08, ppCompute, m_10, m_18, m_20, m_38, m_40, m_30, &m_28, pParams);
}

// @func 0x00b7a730
void Unk_NgenRecomputeNormalsCmd::vf_00(void** ppCompute)
{
    sub_0b6f770(m_08, ppCompute, m_18, m_20, &m_10);
}

// @func 0x00b7a750
void Unk_NgenWindCmd::vf_00(void** ppCompute)
{
    sub_0b6fb20(m_08, ppCompute, m_10, m_20, &m_18);
}

// Objects set up by the TU's static initialiser (0xb7a770): g_1a75928 is cleared with a plain
// store (internal linkage) and the four profiling counters (Unk_CBufferCounter, render.h;
// 'Render', 'DrawCall', 'ApplyTech', 'VBf') with an atomic exchange.
// INFERRED: Unk_MeshDebugCb (a constructor that clears the first word).
struct Unk_MeshDebugCb { Unk_MeshDebugCb() : m_00(NULL) {} void* m_00; };
static Unk_MeshDebugCb g_1a75928;   // debug constant buffer (b76570 / b752a0 / b753d0)
Unk_CBufferCounter g_1a75a20;
Unk_CBufferCounter g_1a75a30;
Unk_CBufferCounter g_1a75a40;
Unk_CBufferCounter g_1a75a50;
// @func 0x00b7a770 sym=_GLOBAL__sub_I_mesh.cpp
// (The static initialiser generated for the objects above.  UNRESOLVED: g_1a75928 is not used by
// any reconstructed function, so the compiler may drop its store.)
