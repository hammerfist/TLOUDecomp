// shared/src/ndlib/render/ngen/mesh.cpp (TU 1330, 0xb6d3f0..0xb7a7ac, 146 functions).
// Reconstruction by render-3 (parts 1 and 2: 121 of 146 functions; the 25 not reconstructed are
// listed in docs/subsystems/ndlib-render.md); render-25 added 13 more (0xb6fb20, 0xb6fe30, 0xb744a0,
// 0xb744e0, 0xb752a0, 0xb753d0, 0xb757d0, 0xb77080, 0xb771e0, 0xb77410, 0xb77570, 0xb776c0,
// 0xb782e0: 134 of 146; the 12 still open are listed in the render-25 section); render-41 added 7
// more (0xb6d9f0 skinning model build, 0xb704d0 blend-shape create, 0xb71a20 / 0xb720a0 mesh
// arrays build / per-frame pack, 0xb75b90 / 0xb76570 mesh object setup and creation, 0xb78460
// ray-cast pass): 141 of 146.  Not reconstructed (render-41, released): 0xb72ab0 (sub-mesh
// creation, 4.9 KB; only its prototype is declared, from the call in 0xb76570), 0xb74860 (draw
// key / command build: jump tables, inlined profiler spin lock and page-table Allocate),
// 0xb79a20 (its caller, with the same inlined Allocate).  render-1 then fixed the vf_10
// declaration in render.h and added 0xb78e50 Unk_NgenMesh::vf_10 with its thunk 0xb79830: 143 of
// 146; then 0xb74860 (the per-pass sub-mesh draw-item add, placed after the drawable class it
// allocates) and 0xb79a20 (the per-view sub-mesh list build that calls it) and 0xb72ab0 (sub-mesh
// creation; placed after the views it uses): 146 of 146.  Path from the assert file string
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
#include <math.h>               // powf (render-41)

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, g_1524d10, sub_0c812c0, sub_0c84610, Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81070 (operator delete[]), sub_0c810b0 via ndlib-util.h
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/level.h"            // sub_0c81270
#include "unk/ndlib-gui.h"        // sub_0b63030 (render-1, 0xb78e50)
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndlib-io.h"         // Unk_FileSystem, g_1743038, PrefetchFile, sub_037d320
#include "unk/ndlib-fx.h"         // g_1a75f30, sub_0b436b0, sub_0b437d0
#include "unk/render.h"
#include "unk/simd-vec.h"         // UnkV_Splat*, UnkV_Dot3, UnkV_SafeSqrt (render-25)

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
// m_pSkinningModel).  Built by 0xb6d9f0 (render-41); file-local view.
struct Unk_NgenSkinVertex;
struct Unk_NgenSkinningModel
{
    uint32_t   m_00;      // +0x00 vertex count [V 0xb6f1e8]
    uint32_t   m_04;      // +0x04 [V 0xb6e863] source record +0x58 (0xb6d9f0)
    int32_t    m_08;      // +0x08 influence count (0xb6d9f0 argument)
    int32_t    m_0c;      // +0x0c smallest influence count of a vertex
    int32_t    m_10;      // +0x10 largest influence count of a vertex
    uint8_t    pad_14[4];
    Unk_NgenSkinVertex* m_18;   // +0x18 per-vertex (count, byte offset), aligned new[] [V 0xb6e2f3]
    Unk_Buffer m_20;      // +0x20 INFERRED: 'skinning-vertex-info-buffer'; view read by Skin
    void*      m_30;      // +0x30 array, freed with operator delete[] [V 0xb6e2d9]
    uint8_t    pad_38[8];
    Unk_Buffer m_40;      // +0x40 INFERRED: 'skinning-influence-buffer'; view read by Skin
    bool       m_50;      // +0x50 has normals (semantic 2)
    bool       m_51;      // +0x51 has tangents (semantic 3)
    bool       m_52;      // +0x52 full mode: extra 12-byte result attribute
    uint8_t    m_53;      // +0x53 influences packed in one word (joints < 0x400); compared (result
                          // unused) by sub_0b6e2d0
    uint32_t   m_54;      // +0x54 added (<< 4) to the skinning mode key [V 0xb7729c]
    int32_t    m_baseMode;   // +0x58 [N assert 'm_pSkinningModel->m_baseMode < Skinning::kNumModes', 0xb7723b]
    uint32_t   m_5c;      // +0x5c result stride in bytes [V 0xb6e9b2]
    int32_t    m_60;      // +0x60 result attribute count
    uint32_t   m_64[4];   // +0x64 packed result attribute definitions
    uint8_t    pad_74[0xc];   // allocated as 0x80 bytes, 16-aligned [V 0xb70135]; +0x60..+0x73 copied
};
static_assert(sizeof(Unk_NgenSkinningModel) == 0x80, "Unk_NgenSkinningModel");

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
    // Created by 0xb704d0 with new[]: the constructor clears the three view arrays [V 0xb70bb0].
    Unk_NgenBlendTarget() { memset(m_b0, 0, sizeof(m_b0) + sizeof(m_d0) + sizeof(m_f0)); }

    uint32_t m_00;        // +0x00 number of attributes (at most 4 used)
    uint32_t m_04;        // +0x04 vertex count (statistics)
    uint32_t m_08;        // +0x08 non-zero: always dispatched (0xb704d0: bit k = attribute k
                          // is the first of its semantic and reads the base stream)
    uint32_t m_0c;
    int32_t  m_10[4];     // +0x10 base attribute byte offset (0xb704d0)
    uint32_t m_20[4];     // +0x20 base stream stride (0xb704d0)
    int32_t  m_30[4];     // +0x30 patch attribute byte offset (0xb704d0)
    int32_t  m_40[4];     // +0x40 patch stream stride, low 8 bits (0xb704d0)
    int32_t  m_50[4];     // +0x50 patch vertex count (0xb704d0)
    uint32_t m_60[4];     // +0x60 weight index per attribute
    int32_t  m_70[4];     // +0x70 attribute dwords (size / 4) (0xb704d0)
    int32_t  m_80[4];     // +0x80 result attribute byte offset (0xb704d0)
    uint32_t m_90[4];     // +0x90 result bytes per vertex (0xb704d0)
    uint32_t m_a0[4];     // +0xa0 weight name id per attribute [V 0xb70f61]
    uint64_t m_b0[4];     // +0xb0 views per attribute
    uint64_t m_d0[4];     // +0xd0
    uint64_t m_f0[4];     // +0xf0
};

// Blend shapes of a sub-mesh, 0x70 bytes (new at 0xb733e5); file-local view.
// Result attribute of the blend shapes (4 bytes, Unk_NgenBlendShapes::m_58) [V 0xb709ff..0xb70a21].
struct Unk_NgenBlendAttr
{
    uint8_t m_semantic;
    int8_t  m_offset;   // byte offset in the per-vertex result
    uint8_t m_size;     // bytes (definition byte 2)
    uint8_t m_format;   // 0x29 / 0x10 / 6 / 2 for 1..4 dwords, else 0
};
struct Unk_NgenBlendShapes
{
    uint32_t             m_00;   // +0x00 vertex count (0xb704d0)
    int32_t              m_04;   // +0x04 patch set count (0xb704d0)
    float*               m_08;   // +0x08 weight per patch set, cleared (sub_0c81070 in 0xb70eb0)
    uint32_t*            m_10;   // +0x10 patch set ids (sub_0c810b0 at 0xb706c8)
    int32_t              m_18;   // +0x18 target count
    uint8_t              pad_1c[4];
    Unk_NgenBlendTarget* m_20;   // +0x20 targets
    uint8_t              pad_28[8];
    Unk_RwBuffer         m_30;   // +0x30 result buffer
    uint8_t              pad_48[8];
    uint32_t             m_50;   // +0x50 result bytes per vertex (0xb704d0)
    int32_t              m_54;   // +0x54 result attribute count (0xb704d0)
    Unk_NgenBlendAttr    m_58[4];// +0x58 result attributes (0xb704d0)
    uint8_t              pad_68[8];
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
    uint32_t*                  m_288;    // +0x288 done label of the last deferred deformer command
                                         // (0xb776c0); waited on before drawing (0xb752a0)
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
    const char*                m_388;    // +0x388 name (0xb72ab0)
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
uint8_t  g_15383c6 = 1;       // constant +0x8c of the wind shader (also sub_08b4ac0) (render-25)

// .bss
Unk_MeshDeformStats g_1a75768;   // per-frame deformer statistics
// Compute shaders, looked up once by 0xb6d9f0: skinning (3 kernels x 16 modes, '%s-mode%d'),
// 'Cs_CalcBounds' (g_1a75920) and 'Cs_BlendShape-attr1..4' (g_1a759f0..g_1a75a08; sub_0b6eb30
// binds attr4).  The original reads g_1a75a08 rip-relative (internal linkage).
static bool   g_1a75790;                // the shaders were looked up (render-41)
void** g_1a757a0[3][16];
static void** g_1a75920;                // 'Cs_CalcBounds' (render-41)
static void** g_1a759f0;                // 'Cs_BlendShape-attr1' (render-41)
static void** g_1a759f8;                // 'Cs_BlendShape-attr2' (render-41)
static void** g_1a75a00;                // 'Cs_BlendShape-attr3' (render-41)
static void** g_1a75a08;
bool   g_1a75a13;                // print the statistics (sub_0b6ea40)
bool   g_1a75a14;                // selects the small-model skinning modes (0xb771e0) (render-25)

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

// Skinning source of a mesh record (Unk_NgenGeoMeshView::m_60 below); file-local view
// [V 0xb6de08..0xb6df6b].
struct Unk_NgenSkinData
{
    uint8_t         pad_00[4];
    int32_t         m_04;   // +0x04 influence count (all vertices)
    const int16_t*  m_08;   // +0x08 influences per vertex
    const uint16_t* m_10;   // +0x10 first influence of each vertex
    const int16_t*  m_18;   // +0x18 joint index per influence
    const float*    m_20;   // +0x20 weight per influence
};
// The fields of the source mesh record (same record as Unk_NgenGeoMeshView further down) read
// by 0xb6d9f0; file-local view.
struct Unk_NgenSkinSrcView
{
    uint8_t                     pad_00[0x1c];
    int32_t                     m_1c;   // vertex count
    uint8_t                     pad_20[4];
    int32_t                     m_24;   // vertex stream count
    uint8_t                     pad_28[8];
    const Unk_VertexStreamDesc* m_30;   // vertex streams
    uint8_t                     pad_38[0x20];
    int32_t                     m_58;
    uint8_t                     pad_5c[4];
    const Unk_NgenSkinData*     m_60;
};

// Whether any attribute of the record's streams has this semantic (definition byte 0).
static inline bool Unk_MeshHasSemantic(const Unk_NgenSkinSrcView* pRec, uint8_t semantic)
{
    for (int64_t i = 0; i < pRec->m_24; ++i) {
        const Unk_VertexStreamDesc& desc = pRec->m_30[i];
        for (int64_t j = 0; j < (int64_t)desc.m_numAttributes; ++j)
            if ((uint8_t)desc.m_pAttrDefs[j] == semantic)
                return true;
    }
    return false;
}

// INFERRED: round to nearest with halves up (floor, or ceil when the fraction is not below
// 0.5) [V 0xb6e0c7..0xb6e0dd].
static inline int32_t Unk_MeshRoundHalfUp(float x)
{
    float r = floorf(x);
    if (!(0.5f > x - r))
        r = __builtin_ceilf(x);
    return (int32_t)r;
}

// One vertex of Unk_NgenSkinningModel::m_18 (8 bytes): influence count and byte offset of its
// first influence in m_30.
struct Unk_NgenSkinVertex { int32_t m_00; int32_t m_04; };

// The shader library calls of 0xb6d9f0 (unk/ai-controller.h declares the formatter).
void sub_006dc00(char* pBuf, const char* fmt, ...);

// @func 0x00b6d9f0
// Build a skinning model from a source mesh record.  The first call looks up the compute
// shaders: 'Cs_SkinningPosOnly' / 'PosNormal' / 'PosNormalTangent' as '%s-mode%d' for modes
// 0..15, the four 'Cs_BlendShape-attrN' and 'Cs_CalcBounds'.  Fails without a position
// attribute or skinning data.  Otherwise records the normal / tangent presence, the result
// layout (attribute words at +0x64, stride +0x5c; full adds a 12-byte attribute), the mode bits
// at +0x58, the per-vertex (count, offset) table and the influences: packed into one word
// (22-bit weight, 10-bit joint) when every joint index is below 0x400, else weight and joint
// words.  Creates the 'skinning-vertex-info' and 'skinning-influence' buffers.  Caller:
// sub_0b6fe30.
bool sub_0b6d9f0(Unk_NgenSkinningModel* pModel, void* pDevice, const Unk_GeoMeshSrcRec* pRecord, int32_t count,
                 bool full)
{
    const Unk_NgenSkinSrcView* pRec = (const Unk_NgenSkinSrcView*)pRecord;
    memset(pModel, 0, sizeof(*pModel));
    const Unk_NgenSkinData* pSkin = pRec->m_60;

    if (!g_1a75790) {
        char name[256];
        for (int64_t i = 0; i < 16; ++i) {
            void** p = NULL;
            if (i <= 0xf) {
                sub_006dc00(name, "%s-mode%d", "Cs_SkinningPosOnly", (int32_t)i);
                p = sub_0a9a290(g_178c798, name);
            }
            g_1a757a0[0][i] = p;
        }
        for (int64_t i = 0; i < 16; ++i) {
            void** p = NULL;
            if (i <= 0xf) {
                sub_006dc00(name, "%s-mode%d", "Cs_SkinningPosNormal", (int32_t)i);
                p = sub_0a9a290(g_178c798, name);
            }
            g_1a757a0[1][i] = p;
        }
        for (int64_t i = 0; i < 16; ++i) {
            void** p = NULL;
            if (i <= 0xf) {
                sub_006dc00(name, "%s-mode%d", "Cs_SkinningPosNormalTangent", (int32_t)i);
                p = sub_0a9a290(g_178c798, name);
            }
            g_1a757a0[2][i] = p;
        }
        g_1a759f0 = sub_0a9a290(g_178c798, "Cs_BlendShape-attr1");
        g_1a759f8 = sub_0a9a290(g_178c798, "Cs_BlendShape-attr2");
        g_1a75a00 = sub_0a9a290(g_178c798, "Cs_BlendShape-attr3");
        g_1a75a08 = sub_0a9a290(g_178c798, "Cs_BlendShape-attr4");
        g_1a75920 = sub_0a9a290(g_178c798, "Cs_CalcBounds");
        g_1a75790 = true;
    }

    if (pRec->m_24 <= 0 || !Unk_MeshHasSemantic(pRec, 0))
        return false;
    if (pSkin == NULL)
        return false;

    pModel->m_00 = pRec->m_1c;
    pModel->m_50 = Unk_MeshHasSemantic(pRec, 2);
    pModel->m_51 = Unk_MeshHasSemantic(pRec, 3);
    pModel->m_52 = false;
    pModel->m_08 = count;
    pModel->m_04 = pRec->m_58;
    pModel->m_18 = (Unk_NgenSkinVertex*)sub_0c810b0((size_t)(int64_t)pRec->m_1c * sizeof(Unk_NgenSkinVertex), 0x10);

    // Result layout: position (12 bytes), then normal, tangent and the full-mode attribute.
    pModel->m_64[0] = 0x60c0000;
    pModel->m_5c = 0xc;
    uint32_t offset;
    int32_t numAttrs;
    if (pModel->m_50) {
        offset = 0x18;
        numAttrs = 2;
        pModel->m_64[1] = 0x60c0c02;
        pModel->m_5c = 0x18;
    } else {
        offset = 0xc;
        numAttrs = 1;
    }
    if (pModel->m_51) {
        pModel->m_64[numAttrs++] = (offset << 8) | 0x2100003;
        offset += 0x10;
        pModel->m_5c = offset;
    }
    if (full) {
        pModel->m_64[numAttrs++] = ((offset << 8) & 0xffff) | 0x60c0007;
        offset += 0xc;
        pModel->m_5c = offset;
        pModel->m_52 = true;
    }
    pModel->m_54 = pModel->m_50 ? (pModel->m_51 ? 2 : 1) : 0;

    pModel->m_53 = 1;
    bool small = true;
    for (int64_t k = pSkin->m_04; k > 0; --k) {
        if (pSkin->m_18[k - 1] >= 0x400) {
            small = false;
            pModel->m_53 = 0;
            break;
        }
    }
    pModel->m_baseMode = (pModel->m_52 ? 1 : 0) | (small ? 2 : 0) | ((int32_t)pModel->m_04 < 0x136 ? 8 : 0);
    pModel->m_60 = numAttrs;

    // UNRESOLVED: the size is computed with an overflow check (mul / cmovno), as for new[].
    uint8_t* const pInfluences = (uint8_t*)sub_0c810b0((size_t)(int64_t)count * (small ? 4 : 8), 0x10);
    pModel->m_30 = pInfluences;
    const uint32_t influenceBytes = (pModel->m_53 ? 4 : 8) * count;

    Unk_NgenSkinVertex* pVerts = pModel->m_18;
    int32_t minCount = 0x8000;
    int32_t maxCount = 0;
    uint8_t* pOut = pInfluences;
    for (int64_t v = 0; v < (int32_t)pModel->m_00; ++v) {
        const int32_t n = pSkin->m_08[v];
        const int32_t byteOffset = (int32_t)(pOut - pInfluences);
        if (n > 0) {
            const uint32_t first = pSkin->m_10[v];
            const int16_t* pJoints = pSkin->m_18 + first;
            const float* pWeights = pSkin->m_20 + first;
            if (pModel->m_53) {
                uint32_t* pWords = (uint32_t*)pOut;
                for (int32_t k = 0; k < n; ++k)
                    pWords[k] = ((uint32_t)Unk_MeshRoundHalfUp(pWeights[k] * 4194303.0f) & 0x3fffff) |
                                ((uint32_t)(uint16_t)pJoints[k] << 22);
                pOut += (int64_t)n * 4;
            } else {
                int32_t* pWords = (int32_t*)pOut;
                for (int32_t k = 0; k < n; ++k) {
                    pWords[2 * k] = *(const int32_t*)&pWeights[k];
                    pWords[2 * k + 1] = pJoints[k];
                }
                pOut += (int64_t)n * 8;
            }
        }
        minCount = n <= minCount ? n : minCount;
        maxCount = n >= maxCount ? n : maxCount;
        pVerts[v].m_00 = n;
        pVerts[v].m_04 = byteOffset;
    }
    pModel->m_0c = minCount;
    pModel->m_10 = maxCount;

    pModel->m_20.Create(pDevice, Unk_GpuFormat(0x10), 8, pModel->m_00, 1, (uint64_t)pModel->m_18);
    sub_0b2db90(&pModel->m_20, "skinning-vertex-info-buffer");
    sub_0b2ddd0(&pModel->m_20.m_view, "skinning-vertex-info-texture");
    pModel->m_40.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), influenceBytes, 1, 8, 0, (uint64_t)pModel->m_30);
    sub_0b2db90(&pModel->m_40, "skinning-influence-buffer");
    sub_0b2ddd0(&pModel->m_40.m_view, "skinning-influence-texture");
    return true;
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
    void* pDst = sub_0b436b0(&hBuffer, size, &pGpu);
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

// Constants of the wind dispatch, 0x90 bytes (allocated per dispatch); file-local view.  The
// words +0x10..+0x80 are copied from the view data the render manager keeps at g_177f750 +0x28
// (offsets +0x58c..+0x5f8 there); their meaning is UNRESOLVED.
struct Unk_NgenWindConsts
{
    int32_t  m_00;        // +0x00 vertex count
    uint32_t m_04;        // +0x04 wind +0x58
    uint32_t m_08;        // +0x08 wind +0x5c (stride)
    uint32_t m_0c;        // +0x0c wind +0x60 when the optional view +0x18 is set, else 0
    uint32_t m_10[4];     // +0x10
    uint64_t m_20;        // +0x20 cleared
    uint32_t m_28[22];    // +0x28..+0x7c
    uint32_t m_80;        // +0x80
    float    m_84;        // +0x84 g_179fe00 +0x1488 / 300
    float    m_88;        // +0x88 1.0
    uint32_t m_8c;        // +0x8c g_15383c6
};

// One 32-bit word of the render manager's view data (g_177f750 +0x28) at byte offset off.
static inline uint32_t Unk_WindParam(const uint8_t* pView, uint32_t off)
{
    return *(const uint32_t*)(pView + off);
}

// @func 0x00b6fb20
// Wind dispatch (assert function name 'Deform', line 0x507): statistics, optional label wait,
// 0x90 bytes of constants (the wind words, the vertex count and, when the render manager's view
// data exists, 30 words copied from it), four descriptors (views +0x08, +0x10, the optional
// +0x18 and the RW result view), shader g_1a75f30 +0x1f0, ceil(numVertexes / 1024) groups
// signalling pDoneLabel.  Caller: sub_0b7a750.
// Original quirk kept: constants +0x60 and +0x64 are written twice with the same words.
void sub_0b6fb20(Unk_NgenWind* pWind, void** ppCompute, int32_t numVertexes, uint32_t* pWaitLabel,
                 uint32_t* pDoneLabel)
{
    g_1a75768.m_20++;
    g_1a75768.m_24 += numVertexes;
    if (pWaitLabel) {
        sub_0b2c650(ppCompute, "Wait: Wind");
        sub_0b2c5f0(ppCompute, pWaitLabel);
    }
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x33;
    Unk_NgenWindConsts* pConst = (Unk_NgenWindConsts*)sub_0c81270(0x90, &ctx1, 0x10);
    // INFERRED: g_177f750 +0x28 is the view-data pointer inside view context 0 (render.h).
    const uint8_t* pView = *(const uint8_t* const*)&g_177f750.m_18[0x10];
    pConst->m_00 = numVertexes;
    pConst->m_04 = pWind->m_58;
    pConst->m_08 = pWind->m_5c;
    pConst->m_0c = pWind->m_18 ? pWind->m_60 : 0;
    pConst->m_84 = (float)*(const int32_t*)(g_179fe00 + 0x1488) / 300.0f;
    pConst->m_88 = 1.0f;
    pConst->m_8c = g_15383c6;
    if (pView) {
        pConst->m_20 = 0;
        pConst->m_28[0]  = Unk_WindParam(pView, 0x5b0);   // +0x28
        pConst->m_28[1]  = Unk_WindParam(pView, 0x5bc);   // +0x2c
        pConst->m_28[2]  = Unk_WindParam(pView, 0x5b4);   // +0x30
        pConst->m_28[3]  = Unk_WindParam(pView, 0x5c0);   // +0x34
        pConst->m_28[4]  = Unk_WindParam(pView, 0x5b8);   // +0x38
        pConst->m_28[5]  = Unk_WindParam(pView, 0x5c4);   // +0x3c
        pConst->m_28[6]  = Unk_WindParam(pView, 0x59c);   // +0x40
        const uint64_t w5a0 = *(const uint64_t*)(pView + 0x5a0);
        pConst->m_28[7]  = (uint32_t)w5a0;                // +0x44
        pConst->m_28[8]  = (uint32_t)(w5a0 >> 32);        // +0x48
        pConst->m_10[0]  = Unk_WindParam(pView, 0x5ac);
        pConst->m_10[1]  = Unk_WindParam(pView, 0x594);
        pConst->m_10[2]  = Unk_WindParam(pView, 0x58c);
        pConst->m_10[3]  = Unk_WindParam(pView, 0x590);
        pConst->m_80     = Unk_WindParam(pView, 0x5c8);
        pConst->m_28[10] = Unk_WindParam(pView, 0x5d0);   // +0x50
        pConst->m_28[11] = Unk_WindParam(pView, 0x5e4);   // +0x54
        pConst->m_28[12] = Unk_WindParam(pView, 0x5d8);   // +0x58
        pConst->m_28[13] = Unk_WindParam(pView, 0x5f0);   // +0x5c
        pConst->m_28[14] = Unk_WindParam(pView, 0x5dc);   // +0x60
        pConst->m_28[15] = Unk_WindParam(pView, 0x5ec);   // +0x64
        pConst->m_28[16] = Unk_WindParam(pView, 0x5d4);   // +0x68
        pConst->m_28[17] = Unk_WindParam(pView, 0x5e8);   // +0x6c
        pConst->m_28[20] = Unk_WindParam(pView, 0x5cc);   // +0x78
        pConst->m_28[21] = Unk_WindParam(pView, 0x5e0);   // +0x7c
        pConst->m_28[14] = Unk_WindParam(pView, 0x5dc);   // +0x60 again (original)
        pConst->m_28[15] = Unk_WindParam(pView, 0x5ec);   // +0x64 again (original)
        pConst->m_28[18] = Unk_WindParam(pView, 0x5f4);   // +0x70
        pConst->m_28[19] = Unk_WindParam(pView, 0x5f8);   // +0x74
    }
    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x33;
    Unk_VSharp* pRes = (Unk_VSharp*)sub_0c81270(0x40, &ctx2, 0x10);
    uint64_t rw = pWind->m_20.m_rwView.m_00;
    pRes[3] = GetVSharp(&rw);
    pRes[0] = sub_0b43b10(&pWind->m_08);
    pRes[1] = sub_0b43b10(&pWind->m_10);
    if (pWind->m_18)
        pRes[2] = sub_0b43b10(&pWind->m_18);
    Unk_MeshSrt srt;
    srt.m_00 = pRes;
    srt.m_08 = pConst;
    // Render globals +0x1f0: the wind compute shader [V].
    SetCsShader(ppCompute, *(void***)(g_1a75f30 + 0x1f0));
    SetCsSrt(ppCompute, &srt, 0x10);
    RECON_ASSERT(pDoneLabel, "pDoneLabel", MESH_FILE, "Deform", 0x507);
    // UNRESOLVED: "" is also passed in r9 (unread sixth argument).
    sub_0b2c540(ppCompute, (uint32_t)((numVertexes + 0x3ff) / 0x400), 1, 1, pDoneLabel);
}

// @func 0x00b6fe20
// Wind deformer release.  No callers in the image.
void sub_0b6fe20(Unk_NgenWind* pWind)
{
    pWind->m_20.Destroy();
}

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

// Source mesh, 0x270 bytes: Unk_NgenMesh270 of render.h as 0xb6fe30 fills it (that declaration
// keeps +0x10 / +0x28 as plain words) [V 0xb6fe69..0xb7027a].  file-local view.
struct Unk_NgenSrcMesh
{
    int32_t                 m_00;        // +0x000 index count
    int32_t                 m_04;        // +0x004 vertex count
    uint8_t                 pad_08[8];
    Unk_Buffer              m_10;        // +0x010 'submesh-index-buffer'
    int32_t                 m_20;        // +0x020 vertex stream count
    uint8_t                 pad_24[4];
    Unk_VertexStream*       m_28;        // +0x028 vertex streams
    Unk_NgenSkinningModel*  m_30;        // +0x030 skinning model (0x80 bytes, 16-aligned)
    Unk_NgenMesh38*         m_38;        // +0x038 skinning record (from the source +0x80)
    Unk_NgenMaterial*       m_40;        // +0x040 material
    Unk_NgenMatParam*       m_48[32];    // +0x048 passes, set 0
    Unk_NgenMatParam*       m_148[32];   // +0x148 passes, set 1
    int32_t                 m_248;       // +0x248 blend-shape patch set count
    uint8_t                 pad_24c[4];
    Unk_NgenBlendPatchSet*  m_250;       // +0x250 patch sets (0xb70320)
    bool                    m_258;       // +0x258 name contains 'hero-shirt-corrinne' or 'shirt-only'
    uint8_t                 pad_259[7];
    int64_t                 m_260;       // +0x260 last argument of 0xb6fe30
    uint8_t                 pad_268[8];
};
static_assert(sizeof(Unk_NgenSrcMesh) == 0x270, "Unk_NgenSrcMesh");

// The source mesh record (Unk_GeoDescMesh / Unk_GeoMeshSrcRec, 0x88 bytes) with the fields read by
// 0xb6fe30 that render.h keeps as padding [V 0xb6fe6e..0xb702c0].  file-local view.
struct Unk_NgenGeoMeshView
{
    uint8_t                         pad_00[8];
    const char*                     m_08;   // name
    uint8_t                         pad_10[9];
    bool                            m_19;   // has a skinning record (+0x80)
    uint8_t                         pad_1a[2];
    int32_t                         m_1c;   // vertex count
    int32_t                         m_20;   // index count
    int32_t                         m_24;   // vertex stream count
    uint8_t                         pad_28[8];
    const Unk_VertexStreamDesc*     m_30;   // vertex streams
    uint8_t                         pad_38[8];
    const void*                     m_40;   // index data (16-bit)
    uint8_t                         pad_48[0x10];
    int32_t                         m_58;   // > 0: skinned
    uint8_t                         pad_5c[4];
    const int32_t*                  m_60;   // [1] > 0: skinned
    uint32_t                        m_68;   // capacity of the scope-5 pool (render-1, 0xb73ca0)
    int32_t                         m_6c;   // blend-shape patch set count
    const Unk_NgenBlendPatchSrc* const* m_70;   // patch set sources (may be NULL)
    const Unk_NgenMorphSrc*         m_78;   // morph targets (render-1, 0xb732c2)
    const Unk_GeoMeshSkinRef*       m_80;
};
static_assert(sizeof(Unk_NgenGeoMeshView) == 0x88, "Unk_NgenGeoMeshView");

// INFERRED: whether pat occurs in s (an inlined substring search; the two copies in 0xb6fe30 are
// compiled slightly differently).
static inline bool Unk_MeshNameHas(const char* s, const char* pat)
{
    for (; *s; ++s) {
        uint64_t k = 0;
        for (;;) {
            if (pat[k] == 0)
                return true;
            if (s[k] != pat[k])
                break;
            ++k;
        }
    }
    return false;
}

void sub_0b70320(void* pUnused, void* pDevice, Unk_NgenBlendPatchSet* pOut, const Unk_NgenBlendPatchSrc* pSrc);

// @func 0x00b6fe30
// Source mesh init (0x270 bytes, cleared first): counts, the index buffer (mode 2 for
// 'rain-materials' meshes or when *pDynamic is set, else 1), the vertex streams, the skinning
// record, the material passes of sets 0 and 1, the skinning model (0xb6d9f0; 'shirt' names get
// m_258 unless g_1524a70 +0xd8 is set) and the blend-shape patch sets (0xb70320).
// Caller: sub_0b55150 (geo-group.cpp).
void sub_0b6fe30(Unk_NgenMesh270* pMesh270, void* pDevice, Unk_GeoMeshSrcRec* pRec, Unk_NgenMaterial* pMat,
                 Unk_NgenStringTable* pTable, void* pDynamic, int32_t flag, int64_t arg8)
{
    Unk_NgenSrcMesh* mesh = (Unk_NgenSrcMesh*)pMesh270;
    const Unk_NgenGeoMeshView* rec = (const Unk_NgenGeoMeshView*)pRec;
    memset(mesh, 0, sizeof(*mesh));
    const int32_t numIndices = rec->m_20;
    mesh->m_00 = numIndices;
    mesh->m_04 = rec->m_1c;
    const uint32_t dynMode = *(const uint8_t*)pDynamic ? 2 : 1;
    const uint32_t mode = strstr(rec->m_08, "rain-materials") ? 2 : dynMode;
    mesh->m_10.Create2(pDevice, Unk_GpuFormat(0x10), (uint64_t)rec->m_40, (uint32_t)(numIndices * 2 + 3) & ~3u,
                       mode, 1, 0x39);
    sub_0b2db90(&mesh->m_10, "submesh-index-buffer");
    sub_0b2ddd0(&mesh->m_10.m_view, "submesh-index-texture");
    const int64_t numStreams = rec->m_24;
    mesh->m_20 = (int32_t)numStreams;
    mesh->m_28 = new (16u) Unk_VertexStream[numStreams];
    for (int64_t i = 0; i < mesh->m_20; ++i)
        sub_0b56b70(&mesh->m_28[i], pDevice, &rec->m_30[i], mode, 1);
    mesh->m_30 = NULL;
    mesh->m_38 = NULL;
    if (rec->m_19 && rec->m_80) {
        // sub_0b6f440 inlined.
        const Unk_GeoMeshSkinRef* pSrc = rec->m_80;
        Unk_NgenMesh38* p = new Unk_NgenMesh38;
        mesh->m_38 = p;
        p->m_00 = 1;
        p->m_08 = pSrc->m_04;
        p->m_04 = pSrc->m_00;
        memcpy(p->m_10, pSrc->m_08, sizeof(p->m_10));
    }
    mesh->m_40 = pMat;
    sub_0b6c0e0(mesh->m_48, 0, pMat, pTable);
    sub_0b6c0e0(mesh->m_148, 1, mesh->m_40, pTable);
    if (rec->m_58 > 0 && rec->m_60 && rec->m_60[1] > 0) {
        // The model's inline constructor clears its two buffers.
        Unk_NgenSkinningModel model;
        model.m_20.m_pMemory = NULL;
        model.m_20.m_view.m_00 = 0;
        model.m_40.m_pMemory = NULL;
        model.m_40.m_view.m_00 = 0;
        // UNRESOLVED: the byte test of flag (int32_t in render.h) is as compiled [V 0xb700e0].
        const bool full = (uint8_t)flag || mesh->m_48[17] || mesh->m_148[17];
        if (sub_0b6d9f0(&model, pDevice, pRec, rec->m_60[1], full)) {
            Unk_NgenSkinningModel* p = (Unk_NgenSkinningModel*)sub_0c81090(sizeof(Unk_NgenSkinningModel), 0x10);
            p->m_20.m_pMemory = NULL;
            p->m_20.m_view.m_00 = 0;
            p->m_40.m_pMemory = NULL;
            p->m_40.m_view.m_00 = 0;
            mesh->m_30 = p;
            *p = model;
        } else {
            mesh->m_30 = NULL;
        }
        bool shirt = false;
        if (!((const uint8_t*)&g_1524a70)[0xd8] && mesh->m_30 && rec->m_08 && rec->m_08[0])
            shirt = Unk_MeshNameHas(rec->m_08, "hero-shirt-corrinne") || Unk_MeshNameHas(rec->m_08, "shirt-only");
        mesh->m_258 = shirt;
        mesh->m_260 = arg8;
    }
    mesh->m_248 = rec->m_6c;
    mesh->m_250 = NULL;
    if (mesh->m_248 > 0) {
        mesh->m_250 = new (16u) Unk_NgenBlendPatchSet[mesh->m_248];
        for (uint32_t i = 0; i < (uint32_t)mesh->m_248; ++i) {
            // UNRESOLVED: rdi is left unset at this call (the callee never reads it).
            sub_0b70320(NULL, pDevice, &mesh->m_250[i], rec->m_70 ? rec->m_70[(int32_t)i] : NULL);
        }
    }
}

// ===========================================================================
// Part 2 (render-3): 0xb70320 onwards.
// ===========================================================================

// .bss
bool g_1a75a12;   // disables the bounding-box upload of 0xb74410 [V 0xb7442d]

// Unk_NgenBlendPatchSet / Unk_NgenBlendPatchSrc: defined above 0xb6fe30 (moved by render-25).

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

// One patch attribute gathered by 0xb704d0 (0x18 bytes, a stack array of one per attribute of
// every patch stream, sorted by semantic); file-local.  All fields are read sign-extended
// [V 0xb70ca0..0xb70dd6].
struct Unk_NgenBlendPatchAttr
{
    int64_t  m_first    : 1;    // first record of its semantic
    int64_t  m_semantic : 7;
    int64_t  m_offset   : 8;    // attribute byte offset (definition byte 1)
    int64_t  m_size     : 8;    // attribute bytes (definition byte 2)
    int64_t  m_stride   : 8;    // the stream's stride, low 8 bits
    int64_t  m_set      : 16;   // patch set index
    int64_t  m_numVerts : 16;   // the stream's vertex count
    uint64_t m_view;            // the stream's buffer view
    uint64_t m_indexView;       // the patch's index buffer view
};

// Result format of an attribute of size / 4 dwords [V 0xb709bd..0xb709eb].
static inline uint8_t Unk_BlendAttrFormat(int8_t dwords)
{
    switch ((uint8_t)dwords) {
    case 1: return 0x29;
    case 2: return 0x10;
    case 3: return 6;
    default: return (uint8_t)dwords == 4 ? 2 : 0;
    }
}

// @func 0x00b704d0
// Create the blend shapes of a sub-mesh from the source mesh's patch sets: count the patch
// attributes per semantic, give each semantic one result attribute (in order of first use) and
// sort the attributes by semantic into a stack array, then pack them four per target
// (0x110 bytes): base stream view / offset / stride from pSet for the first attribute of each
// semantic (else g_1a39248), the patch stream and index views, offsets, counts, the result
// offset and the set id.  Creates the 'blendshape-result' buffer (stride m_50 per vertex).
// Caller: sub_0b72ab0.
void sub_0b704d0(Unk_NgenBlendShapes* pBlend, void* pDevice, uint32_t numVertexes, const Unk_VertexStreamSet* pSet,
                 const Unk_NgenBlendPatchSet* pSets, int32_t numSets)
{
    pBlend->m_00 = numVertexes;
    int32_t counts[16];
    memset(counts, 0, sizeof(counts));
    int32_t total = 0;
    for (int32_t s = 0; s < numSets; ++s) {
        for (int64_t k = 0; k < (int32_t)pSets[s].m_04; ++k) {
            const Unk_VertexStream* pStream = &pSets[s].m_08[k];
            const uint32_t n = pStream->m_numAttrDefs;
            if (n == 0)
                continue;
            for (uint64_t a = 0; a < n; ++a)
                counts[(uint8_t)pStream->m_attrDefs[a]]++;
            total += n;
        }
    }

    pBlend->m_04 = numSets;
    pBlend->m_10 = (uint32_t*)sub_0c810b0((size_t)(int64_t)numSets * 4, 0x10);
    pBlend->m_08 = (float*)sub_0c810b0((size_t)(int64_t)numSets * 4, 0x10);

    int32_t start[16];
    start[0] = 0;
    for (int i = 1; i < 16; ++i)
        start[i] = start[i - 1] + counts[i - 1];

    // INFERRED: a stack array whose element constructor clears the two views, then cleared
    // whole [V 0xb707e5..0xb70817].
    Unk_NgenBlendPatchAttr* pAttrs =
        (Unk_NgenBlendPatchAttr*)__builtin_alloca((size_t)(int64_t)total * sizeof(Unk_NgenBlendPatchAttr));
    for (int32_t i = 0; i < total; ++i) {
        pAttrs[i].m_view = 0;
        pAttrs[i].m_indexView = 0;
    }
    memset(pAttrs, 0, (size_t)(int64_t)total * sizeof(Unk_NgenBlendPatchAttr));

    int32_t cursor[16];
    int32_t slot[16];
    for (int i = 0; i < 16; ++i) {
        cursor[i] = start[i];
        slot[i] = -1;
    }
    pBlend->m_54 = 0;
    memset(pBlend->m_58, 0, sizeof(pBlend->m_58));

    int32_t resultBytes = 0;
    for (int32_t s = 0; s < numSets; ++s) {
        pBlend->m_10[s] = pSets[s].m_00;
        pBlend->m_08[s] = 0.0f;
        for (int64_t k = 0; k < (int32_t)pSets[s].m_04; ++k) {
            const Unk_VertexStream* pStream = &pSets[s].m_08[k];
            if (pStream->m_numAttrDefs == 0)
                continue;
            for (uint64_t a = 0; a < pStream->m_numAttrDefs; ++a) {
                const uint8_t* pDef = (const uint8_t*)&pStream->m_attrDefs[a];
                const uint8_t semantic = pDef[0];
                const int8_t offset = (int8_t)pDef[1];
                const int8_t size = (int8_t)pDef[2];
                const int32_t index = cursor[semantic];
                if (index == start[semantic]) {
                    const int32_t n = pBlend->m_54;
                    pBlend->m_58[n].m_semantic = semantic;
                    pBlend->m_58[n].m_offset = (int8_t)resultBytes;
                    resultBytes += size;
                    pBlend->m_58[n].m_size = (uint8_t)size;
                    pBlend->m_58[n].m_format = Unk_BlendAttrFormat((int8_t)(size >> 2));
                    slot[semantic] = n;
                    pBlend->m_54 = n + 1;
                }
                Unk_NgenBlendPatchAttr& attr = pAttrs[index];
                attr.m_first = index == start[semantic];
                attr.m_semantic = semantic & 0x7f;
                attr.m_offset = offset;
                attr.m_size = size;
                attr.m_stride = (int8_t)pStream->m_stride;
                attr.m_set = (int16_t)s;
                attr.m_numVerts = (int16_t)pStream->m_numVertexes;
                attr.m_view = pStream->m_vtxBuf.m_view.m_00;
                attr.m_indexView = pSets[s].m_10[k].m_view.m_00;
                cursor[semantic]++;
            }
        }
    }

    pBlend->m_50 = resultBytes;
    pBlend->m_18 = (total + 3) / 4;
    pBlend->m_20 = new (16u) Unk_NgenBlendTarget[pBlend->m_18];
    for (int64_t t = 0; t < pBlend->m_18; ++t) {
        int32_t n = total - (int32_t)t * 4;
        if (n >= 5)
            n = 4;
        Unk_NgenBlendTarget* pTarget = &pBlend->m_20[t];
        memset(pTarget, 0, 0xa0);
        pTarget->m_00 = n;
        pTarget->m_04 = pBlend->m_00;
        pTarget->m_08 = 0;
        pTarget->m_0c = 0;
        for (int64_t k = 0; k < n; ++k) {
            const Unk_NgenBlendPatchAttr& attr = pAttrs[t * 4 + k];
            if (attr.m_first) {
                Unk_VertexAttribLookup found;
                sub_0b572a0(pSet, (uint32_t)attr.m_semantic, &found);
                pTarget->m_b0[k] = pSet->m_streams[(int32_t)found.m_streamIndex].m_vtxBuf.m_view.m_00;
                pTarget->m_10[k] = (int8_t)(found.m_attrDef >> 8);
                pTarget->m_20[k] = found.m_stride;
                pTarget->m_08 |= 1u << k;
            } else {
                pTarget->m_b0[k] = g_1a39248;
                pTarget->m_10[k] = 0;
                pTarget->m_20[k] = 0;
            }
            pTarget->m_30[k] = (int32_t)attr.m_offset;
            pTarget->m_40[k] = (int32_t)attr.m_stride;
            pTarget->m_50[k] = (int32_t)attr.m_numVerts;
            pTarget->m_60[k] = 0;
            pTarget->m_70[k] = (int32_t)(attr.m_size >> 2);
            pTarget->m_80[k] = pBlend->m_58[slot[attr.m_semantic]].m_offset;
            pTarget->m_90[k] = pBlend->m_50;
            pTarget->m_a0[k] = pBlend->m_10[attr.m_set];
            pTarget->m_d0[k] = attr.m_view;
            pTarget->m_f0[k] = attr.m_indexView;
        }
    }

    pBlend->m_30.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), pBlend->m_50 * pBlend->m_00, 4, 0x89, 0, 0);
    sub_0b2db90(&pBlend->m_30, "blendshape-result-buffer");
    sub_0b2ddd0(&pBlend->m_30.m_view, "blendshape-result-texture");
    sub_0b2ddd0(&pBlend->m_30.m_rwView, "blendshape-result-rw-buffer");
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
struct Unk_NgenWeightTableRec   // 0x18 bytes
{
    const char* m_00;
    uint8_t     pad_08[8];
    int32_t     m_10;   // +0x10 index used by 0xb71a20 when the name matches (render-41)
    uint8_t     pad_14[4];
};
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
// Same 0x70-byte record as Unk_NgenMeshArrays (0xb75b90 inlines this clear before 0xb71a20).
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

// 0x2c-byte payload copied from the source records into Unk_NgenMeshArraysRec (0xb71a20 copies
// it as 32 + 3 * 4 bytes); file-local view (render-41).
struct Unk_NgenMeshArraysRecData { uint32_t m_00[11]; };
struct Unk_NgenMeshArraysRec   // 0x34 bytes, Unk_NgenMeshArrays::m_38 [V 0xb71a58]
{
    Unk_NgenMeshArraysRecData m_00;
    uint32_t                  m_2c;   // +0x2c StringToStringId(source name)
    int32_t                   m_30;   // +0x30 resolved index, -1 = none
};

// Arrays of a mesh object (Unk_NgenMesh::m_d8, 0x70 bytes allocated by 0xb75b90), filled by
// 0xb71a20, freed by 0xb72880; file-local view.
struct Unk_NgenMeshArrays
{
    uint32_t               m_00;   // +0x00 weight count
    uint8_t                pad_04[4];
    float*                 m_08;   // +0x08 morph weights (read by 0xb77ae0; cleared by 0xb71a20)
    uint32_t*              m_10;   // +0x10 name id per weight (second name of the pair)
    uint8_t                pad_18[8];
    int32_t*               m_20;   // +0x20 index into the name table, -1 = none
    uint32_t*              m_28;   // +0x28 name id per weight (first name of the pair)
    uint32_t               m_30;   // +0x30 record count
    uint8_t                pad_34[4];
    Unk_NgenMeshArraysRec* m_38;   // +0x38 records (aligned new, 16)
    uint32_t               m_40;   // +0x40 smallest resolved index (starts at 0xffffffff)
    uint32_t               m_44;   // +0x44 largest resolved index (starts at 0)
    uint32_t*              m_48;   // +0x48 m_60 entries
    uint32_t               m_50[4];// +0x50 copied from the source +0x58..+0x64
    uint32_t               m_60;   // +0x60 entry count of m_48
    uint32_t               m_64;   // +0x64 records packed into rows 0.. by 0xb720a0
    uint32_t               m_68;   // +0x68 9 + records packed into rows 9.. (0xb720a0 with flag)
    uint8_t                pad_6c[4];
};
static_assert(sizeof(Unk_NgenMeshArrays) == 0x70, "Unk_NgenMeshArrays");

// Source record of Unk_NgenMeshArraysRec (0x38 bytes) [V 0xb71a90..0xb71aea]; file-local view.
struct Unk_NgenMeshArraysSrcRec
{
    Unk_NgenMeshArraysRecData m_00;
    uint8_t                   pad_2c[4];
    const char*               m_30;   // +0x30 name
};
// Flag bytes at Unk_NgenMeshGeo::m_20 [V 0xb75c2c..0xb75cdd, 0xb7620a]; file-local view.
struct Unk_NgenMeshGeoFlags
{
    uint8_t m_00;
    uint8_t m_01;   // with m_0d: 0xb75b90 creates the +0xf8 record
    uint8_t m_02;   // mesh flag 2
    uint8_t pad_03[3];
    uint8_t m_06;   // mesh flag 1
    uint8_t m_07;   // mesh flag 0x10
    uint8_t pad_08[1];
    uint8_t m_09;   // set: mesh flags 8, 0x10 and 0x20 cleared
    uint8_t m_0a;   // mesh flag 4
    uint8_t pad_0b[2];
    uint8_t m_0d;
};
// Two pairs read by 0xb75b90 into the +0xf8 record (Unk_NgenMeshGeo::m_48); file-local view.
// render-1: m_00 / m_08 are floats (copied to Unk_NgenMeshF8::m_04 / m_0c, read with vmulss / vmovq in
// 0xb79a20 [V 0xb7a3f4, 0xb7a468]); they were declared uint32_t.
struct Unk_NgenMeshGeoF8Src { float m_00; float m_04; float m_08; float m_0c; };
// Geometry argument of 0xb76570 / 0xb75b90 (its fourth argument), also passed to 0xb71a20 and,
// as Unk_NgenWeightDesc, to 0xb70fb0 (render-41); file-local view.
struct Unk_NgenMeshGeo
{
    uint8_t                         pad_00[4];
    uint32_t                        m_04;   // +0x04 0: the mesh gets no bounding box / arrays
    int32_t                         m_08;   // +0x08 weight count (0xb75b90 tests it as signed)
    uint8_t                         pad_0c[0xc];
    const struct Unk_NgenMeshGeoSub* m_18;  // +0x18 one per sub-mesh (0xb76570)
    const Unk_NgenMeshGeoFlags*     m_20;   // +0x20 flag bytes (may be NULL)
    const Unk_NgenWeightNamePair*   m_28;   // +0x28 weight name pairs
    uint32_t                        m_30;   // +0x30 capacity of the mesh's +0x160 pool (0xb76570)
    uint8_t                         pad_34[4];
    const Unk_NgenWeightNamePair*   m_38;   // +0x38 blend weight name pairs (Unk_NgenWeightDesc)
    uint32_t                        m_40;   // +0x40 blend weight count (Unk_NgenWeightDesc)
    uint8_t                         pad_44[4];
    const Unk_NgenMeshGeoF8Src*     m_48;   // +0x48 (may be NULL)
    uint32_t                        m_50;   // +0x50 record count
    uint32_t                        m_54;   // +0x54 pair count of m_70
    uint32_t                        m_58[4];// +0x58 copied to Unk_NgenMeshArrays::m_50
    const Unk_NgenMeshArraysSrcRec* m_68;   // +0x68 records
    const Unk_NgenWeightNamePair*   m_70;   // +0x70 (record name, target name) pairs
};
static_assert(offsetof(Unk_NgenMeshGeo, m_70) == 0x70, "Unk_NgenMeshGeo");
static_assert(offsetof(Unk_NgenMeshGeoFlags, m_0d) == 0xd, "Unk_NgenMeshGeoFlags");

extern "C" unsigned long _Stoul(const char* str, char** pEnd, int base);   // libc 0x1085df0

// Widen the [m_40, m_44] range of resolved indices (unsigned compares) [V 0xb71e37..0xb71e52].
static inline void Unk_MeshArraysRange(Unk_NgenMeshArrays* p, uint32_t v)
{
    p->m_40 = p->m_40 > v ? v : p->m_40;
    p->m_44 = p->m_44 < v ? v : p->m_44;
}

// INFERRED: the inlined substring test of 0xb71a20.  Unlike Unk_MeshNameHas it is false for a NULL
// or empty pattern and for a NULL string [V 0xb71eb4..0xb71ecc, 0xb71f00..0xb71f14].
static inline bool Unk_MeshArraysNameHas(const char* s, const char* pat)
{
    if (s == NULL || pat == NULL || *pat == '\0')
        return false;
    return Unk_MeshNameHas(s, pat);
}

// @func 0x00b71a20
// Build the mesh object's arrays (Unk_NgenMesh::m_d8).  Copies pSrc's records (name ids, index
// -1) and its four words at +0x58, allocates the per-weight arrays as 0xb70fb0 does (weights
// cleared, pair name ids, index of the second name in pTable), then resolves each record:
// the record's name is looked up in pSrc->m_70 (if absent, pair i % m_54 is used), and the
// pair's target name is looked up in pTable by id; failing that, by the table name's extension
// (after the last '.') equal to the record name, then by either containing the other (both take
// the table entry's +0x10 and widen [m_40, m_44]), then by the target name read as a decimal
// number > 0.  Finally m_48 gets m_44 + 1 entries (or pTable->m_00 when nothing widened the
// range; none if that is 0).  Caller: sub_0b75b90.
void sub_0b71a20(Unk_NgenMeshArrays* p, const Unk_NgenMeshGeo* pSrc, const Unk_NgenWeightTable* pTable)
{
    p->m_30 = pSrc->m_50;
    p->m_38 = NULL;
    if (p->m_30 != 0) {
        p->m_38 = (Unk_NgenMeshArraysRec*)sub_0c810b0(p->m_30 * sizeof(Unk_NgenMeshArraysRec), 0x10);
        for (uint64_t i = 0; i < p->m_30; ++i) {
            const Unk_NgenMeshArraysSrcRec* pRec = &pSrc->m_68[i];
            p->m_38[i].m_2c = StringToStringId(pRec->m_30, true);
            p->m_38[i].m_30 = -1;
            p->m_38[i].m_00 = pRec->m_00;
        }
    }

    p->m_50[0] = pSrc->m_58[0];
    p->m_50[1] = pSrc->m_58[1];
    p->m_50[2] = pSrc->m_58[2];
    p->m_50[3] = pSrc->m_58[3];

    const uint32_t count = (uint32_t)pSrc->m_08;
    p->m_00 = count;
    p->m_08 = new float[count];
    p->m_10 = new uint32_t[count];
    p->m_20 = new int32_t[count];
    p->m_28 = new uint32_t[count];
    for (uint64_t i = 0; i < p->m_00; ++i) {
        const Unk_NgenWeightNamePair* pPairs = pSrc->m_28;
        p->m_08[i] = 0.0f;
        p->m_28[i] = StringToStringId(pPairs[i].m_00, true);
        p->m_10[i] = StringToStringId(pPairs[i].m_08, true);
        p->m_20[i] = -1;
        for (uint64_t j = 0; j < pTable->m_00; ++j) {
            if (StringToStringId(pTable->m_08[j].m_00, true) == p->m_10[i]) {
                p->m_20[i] = (int32_t)j;
                break;
            }
        }
    }

    p->m_40 = 0xffffffffu;
    p->m_44 = 0;
    for (uint64_t i = 0; i < p->m_30; ++i) {
        Unk_NgenMeshArraysRec* pRecs = p->m_38;
        const Unk_NgenMeshArraysSrcRec* pSrcRecs = pSrc->m_68;

        int32_t pair = -1;
        for (uint64_t k = 0; k < pSrc->m_54; ++k) {
            if (StringToStringId(pSrc->m_70[k].m_00, true) == pRecs[i].m_2c) {
                pair = (int32_t)k;
                break;
            }
        }
        // NOTE: original behaviour: with pSrc->m_54 == 0 this divides by zero [V 0xb71d1c].
        if (pair < 0)
            pair = (int32_t)((uint32_t)i % pSrc->m_54);

        const char* pTarget = pSrc->m_70[pair].m_08;
        const uint32_t targetId = StringToStringId(pTarget, true);
        int32_t index = -1;
        for (uint64_t k = 0; k < pTable->m_00; ++k) {
            if (StringToStringId(pTable->m_08[k].m_00, true) == targetId) {
                index = (int32_t)k;
                break;
            }
        }

        if (index < 0) {
            const char* pName = pSrcRecs[i].m_30;
            for (uint64_t k = 0; k < pTable->m_00; ++k) {
                const char* pEntry = pTable->m_08[k].m_00;
                const char* pDot = strrchr(pEntry, '.');
                const char* pExt = pDot ? pDot + 1 : pEntry;
                if (strcmp(pExt, pName) == 0) {
                    index = pTable->m_08[k].m_10;
                    Unk_MeshArraysRange(p, (uint32_t)index);
                    break;
                }
            }
            if (index < 0) {
                for (uint64_t k = 0; k < pTable->m_00; ++k) {
                    const char* pEntry = pTable->m_08[k].m_00;
                    const char* pDot = strrchr(pEntry, '.');
                    const char* pExt = pDot ? pDot + 1 : pEntry;
                    if (Unk_MeshArraysNameHas(pExt, pName) || Unk_MeshArraysNameHas(pName, pExt)) {
                        index = pTable->m_08[k].m_10;
                        Unk_MeshArraysRange(p, (uint32_t)index);
                        break;
                    }
                }
            }
            if (index < 0) {
                const int32_t value = (int32_t)_Stoul(pTarget, NULL, 10);
                if (value > 0) {
                    index = value;
                    Unk_MeshArraysRange(p, (uint32_t)value);
                }
            }
        }
        pRecs[i].m_30 = index;
    }

    uint32_t n;
    if (p->m_44 >= p->m_40) {
        n = p->m_44 + 1;
    } else {
        n = pTable->m_00;
        if (n == 0)
            return;
    }
    p->m_60 = n;
    p->m_48 = new uint32_t[n];
}

// One record's two output rows of 0xb720a0: pRow (16 rows earlier than pRow2) gets the record
// words 0 / 2 and m_50[1] minus words 3 / 1, pRow2 the weight, words 1 - 3 + m_50[3] and word
// 6 + 1 (unsigned differences converted as uint32) [V 0xb72460..0xb724f2].
static inline void Unk_MeshArraysRows(const Unk_NgenMeshArrays* p, const Unk_NgenMeshArraysRec* pRec, float weight,
                                      Unk_Vec4f* pRow, Unk_Vec4f* pRow2)
{
    const uint32_t* w = pRec->m_00.m_00;
    pRow2->m[1] = (float)(uint32_t)(w[1] - w[3] + p->m_50[3]);
    pRow2->m[2] = (float)(int32_t)(w[6] + 1);
    pRow2->m[0] = weight;
    pRow->m[0] = (float)(int32_t)w[0];
    pRow->m[1] = (float)(uint32_t)(p->m_50[1] - w[3]);
    pRow->m[2] = (float)(int32_t)w[2];
    pRow->m[3] = (float)(uint32_t)(p->m_50[1] - w[1]);
}

// Whether record i takes part in 0xb720a0: its index is valid, the record's word 10 is 0 and the
// weight passes the test (> 0 with flag, != 0 without).
static inline bool Unk_MeshArraysActive(const Unk_NgenMeshArraysRec* pRec, uint32_t count, const float* pWeights,
                                        bool positive)
{
    const int32_t index = pRec->m_30;
    if (index < 0 || (uint32_t)index >= count)
        return false;
    const float w = pWeights[index];
    if (positive ? !(w > 0.0f) : (w == 0.0f))
        return false;
    return pRec->m_00.m_00[10] == 0;
}

// @func 0x00b720a0
// Per-frame morph weights: store pWeights in m_08 when the count matches, then (pOut != NULL)
// clear the 32 output rows and pack the active records.  Without flag: up to 16 records with a
// non-zero weight, rows 0..15 and 16..31, m_64 = the count.  With flag: records below
// g_1524d10 +0xc with a positive weight go to rows 0..8 / 16..24 (at most 9, m_64), the others
// to rows 9..15 / 25..31 (at most 7, m_68 = 9 + that count) with their weights normalised by
// their sum and, below 1, raised to the power g_1524d10 +0x8 + 1.  The .w of rows 16..21 (22
// with flag) get 1, the row count and the four m_50 words.  The candidates are gathered into
// 128-entry stack arrays without a bound check (original) [V frame 0xc18].  Caller:
// sub_0afd010 ('hero-trailer' meshes pass flag).
void sub_0b720a0(Unk_NgenMeshArrays* p, uint32_t count, const float* pWeights, void* pParams90, bool flag)
{
    if (p->m_00 == count && count != 0) {
        for (uint32_t i = 0; i < count; ++i)
            p->m_08[i] = pWeights[i];
    }
    Unk_Vec4f* pOut = (Unk_Vec4f*)pParams90;
    if (pOut == NULL)
        return;
    for (int i = 0; i < 32; ++i)
        pOut[i] = Unk_Vec4f();
    const uint32_t numRecs = p->m_30;
    if (numRecs == 0)
        return;

    uint64_t idxA[128];
    float    valA[128];

    if (flag) {
        uint64_t idxB[128];
        float    valB[128];
        const int64_t split = *(const int32_t*)(g_1524d10 + 0xc);
        uint64_t numA = 0;
        if (split > 0 && pWeights != NULL) {
            for (int64_t i = 0; i < split; ++i) {
                const Unk_NgenMeshArraysRec* pRec = &p->m_38[i];
                if (Unk_MeshArraysActive(pRec, count, pWeights, true)) {
                    const float w = pWeights[pRec->m_30];
                    idxA[numA] = (uint64_t)i;
                    valA[numA] = (0.0f <= w) ? w : 0.0f;
                    ++numA;
                }
            }
        }
        uint64_t numB = 0;
        float sum = 0.0f;
        if ((uint32_t)split < numRecs && pWeights != NULL) {
            for (int64_t i = split; (uint32_t)i < numRecs; ++i) {
                const Unk_NgenMeshArraysRec* pRec = &p->m_38[i];
                if (Unk_MeshArraysActive(pRec, count, pWeights, true)) {
                    const float w = pWeights[pRec->m_30];
                    const float v = (0.0f <= w) ? w : 0.0f;
                    idxB[numB] = (uint64_t)i;
                    valB[numB] = v;
                    ++numB;
                    sum += v;
                }
            }
        }
        const uint64_t nA = numA > 9 ? 9 : numA;
        const uint64_t nB = numB > 7 ? 7 : numB;
        if (nB != 0) {
            const float exponent = *(const float*)(g_1524d10 + 0x8) + 1.0f;   // 0x117f76c
            for (uint64_t k = 0; k < nB; ++k) {
                float v = valB[k] / sum;
                if (1.0f > v)
                    v = powf(v, exponent);
                valB[k] = v;
            }
            for (uint64_t k = 0; k < nB; ++k)
                Unk_MeshArraysRows(p, &p->m_38[idxB[k]], valB[k], &pOut[9 + k], &pOut[0x19 + k]);
        }
        const uint64_t numRows = nB + 9;
        p->m_68 = (uint32_t)numRows;
        p->m_64 = (uint32_t)nA;
        pOut[0x10].m[3] = 1.0f;
        pOut[0x11].m[3] = (float)numRows;
        pOut[0x12].m[3] = (float)p->m_50[0];
        pOut[0x13].m[3] = (float)p->m_50[1];
        pOut[0x14].m[3] = (float)p->m_50[2];
        pOut[0x15].m[3] = (float)p->m_50[3];
        pOut[0x16].m[3] = 1.0f;
        for (uint64_t k = 0; k < nA; ++k)
            Unk_MeshArraysRows(p, &p->m_38[idxA[k]], valA[k], &pOut[k], &pOut[0x10 + k]);
        return;
    }

    uint64_t num = 0;
    if (pWeights != NULL) {
        for (uint64_t i = 0; i < numRecs; ++i) {
            const Unk_NgenMeshArraysRec* pRec = &p->m_38[i];
            if (Unk_MeshArraysActive(pRec, count, pWeights, false)) {
                const float w = pWeights[pRec->m_30];
                idxA[num] = i;
                valA[num] = (0.0f <= w) ? w : 0.0f;
                ++num;
            }
        }
    }
    const uint64_t n = num > 16 ? 16 : num;
    for (uint64_t k = 0; k < n; ++k)
        Unk_MeshArraysRows(p, &p->m_38[idxA[k]], valA[k], &pOut[k], &pOut[0x10 + k]);
    pOut[0x10].m[3] = 1.0f;
    pOut[0x11].m[3] = (float)n;
    pOut[0x12].m[3] = (float)p->m_50[0];
    pOut[0x13].m[3] = (float)p->m_50[1];
    pOut[0x14].m[3] = (float)p->m_50[2];
    pOut[0x15].m[3] = (float)p->m_50[3];
    p->m_64 = (uint32_t)n;
}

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

// @func 0x00b744a0
// Name: RecomputeNormalsUpdate [string-evidence: assert function name].  Only asserts 'false'
// (line 0xd0c); inlined once per sub-mesh into sub_0b780c0.  No callers in the image.
// INFERRED: no arguments (none is read).
void RecomputeNormalsUpdate()
{
    RECON_ASSERT(false, "false", MESH_FILE, "RecomputeNormalsUpdate", 0xd0c);
}

// @func 0x00b744e0
// Name: WindUpdate [string-evidence: assert function name].  Only asserts 'false' (line 0xd11);
// inlined once per sub-mesh into sub_0b78150.  No callers in the image.
// INFERRED: no arguments (none is read).
void WindUpdate()
{
    RECON_ASSERT(false, "false", MESH_FILE, "WindUpdate", 0xd11);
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
    // Q14: Keep the slot table across the shader constant allocation.
    auto slots = pSub->m_290;
    if (!(pSub->m_240 & 8))
        return false;
    if (!pSub->m_256)
        return false;
    const int64_t s0 = slots[0].m_stream;
    if (s0 < 0)
        return false;
    const int64_t s1 = slots[1].m_stream;
    if (s1 < 0)
        return false;
    const Unk_VertexStream* pStreams = pSub->m_20;
    const int32_t numTriangles = pSub->m_00 / 3;
    uint32_t* p = (uint32_t*)sub_0b436b0(&pSub->m_2f0, 0x20, NULL);
    p[0] = a;
    p[1] = (b << 16) | pSub->m_2e8;
    p[2] = numTriangles;
    p[4] = slots[0].m_offset;
    p[3] = pStreams[s0].m_stride;
    p[6] = slots[1].m_offset;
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

// Objects set up by the TU's static initialiser (0xb7a770): g_1a75928 is cleared with a plain
// store (internal linkage).  INFERRED: Unk_MeshDebugCb (a constructor that clears the first
// word).  The word is the constant allocator of the debug visualisation (sub_0b753d0).
struct Unk_MeshDebugCb { Unk_MeshDebugCb() : m_00(NULL) {} void* m_00; };
static Unk_MeshDebugCb g_1a75928;   // debug constant buffer (b76570 / b752a0 / b753d0)
static bool g_1a75930;              // g_1a75928 was created (0xb76570; render-41)

void sub_0b753d0(Unk_MeshDebugCb* pCb, Unk_GfxContext* pCtx, const Unk_NgenSubMesh* pSub);

// @func 0x00b752a0
// Draw one sub-mesh with technique techId: wait for its last deformer label (+0x288), apply the
// pass with the sub-mesh's attribute buffers (+0x140; colour mask 1 for pass 0x10, else 0xff),
// then bind the index buffer (format 0x39) and draw m_00 indices.  With the debug
// visualisation (g_1526120 +0x98) on, only pass 3 is drawn, through sub_0b753d0's pixel shader.
// Callers: sub_0b757d0, sub_0c46900.
void sub_0b752a0(Unk_NgenSubMesh* pSub, Unk_GfxContext* pCtx, uint32_t pass, uint32_t techId,
                 Unk_NgenCbView* views, void* const* texA, void* const* texB, const Unk_NgenDrawState* pState,
                 const void* p4)
{
    if (pSub->m_40[techId] == NULL)
        return;
    if (pSub->m_288)
        sub_0b30710(pCtx, pSub->m_288);
    // UNRESOLVED: argument 9 of sub_0b6b000 is stored as a 32-bit zero.
    sub_0b6b000(pSub->m_40[techId], pCtx, views, texA, texB, NULL, pState, pSub->m_140, NULL, NULL, p4,
                pass == 0x10 ? 1 : 0xff);
    if (*(const int32_t*)(g_1526120 + 0x98) != 0) {
        if (pass != 3)
            return;
        sub_0b753d0(&g_1a75928, pCtx, pSub);
    }
    sub_0b2f670(pCtx, pSub->m_10.m_pMemory, 0x39, 0);
    sub_0b301c0(pCtx, (uint32_t)pSub->m_00, 0, 0);
}

// Colour of the debug visualisation ramp; the non-constant constructor makes the table below a
// guarded function-local static (guard 0x1a759e0, table 0x1a75940) [V 0xb75605].  file-local.
struct Unk_MeshDbgColor
{
    Unk_MeshDbgColor(float r, float g, float b, float a) { m.m[0] = r; m.m[1] = g; m.m[2] = b; m.m[3] = a; }
    Unk_Vec4f m;
};

// Colour from a 32-bit key: (key % 12413, key % 742, key % 1001) as bytes / 255, alpha 1.
static inline __m128 Unk_MeshDbgKeyColor(uint32_t key)
{
    const float s = 1.0f / 255.0f;
    return _mm_setr_ps((float)(uint8_t)(key % 12413) * s, (float)(uint8_t)(key % 742) * s,
                       (float)(uint8_t)(key % 1001) * s, 1.0f);
}

// @func 0x00b753d0
// Debug visualisation of a sub-mesh (mode g_1526120 +0x98): depth state 3, blend state 7, one
// sampler, no textures; a colour in a 16-byte pixel constant buffer and a pixel shader by name
// id.  Modes: 1 colour from the sub-mesh address, 2 from its material, 3 / 4 a 10-colour ramp of
// the first pass's technique words +6 / +8 ((w - 12) / 52, (w - 24) / 72), 5 / 6 other shaders.
// Caller: sub_0b752a0.
void sub_0b753d0(Unk_MeshDebugCb* pCb, Unk_GfxContext* pCtx, const Unk_NgenSubMesh* pSub)
{
    sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* sampler = g_179fb98.m_000[1];
    SetPsConstantBuffers(pCtx, 0, 0, NULL);
    SetPsSamplers(pCtx, 0, 1, &sampler);
    SetPsTextures(pCtx, 0, 0, NULL);
    __m128 color = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    uint32_t shaderId = 0xabd8c04a;
    float t;
    switch (*(const int32_t*)(g_1526120 + 0x98)) {
    case 1:
        color = Unk_MeshDbgKeyColor((uint32_t)(uintptr_t)pSub);
        break;
    case 2:
        color = Unk_MeshDbgKeyColor((uint32_t)(uintptr_t)pSub->m_38);
        break;
    case 3:
        if (pSub->m_40[0] == NULL)
            break;
        t = ((float)((const uint16_t*)pSub->m_40[0]->m_20->m_98)[3] + -12.0f) / 52.0f;
        goto ramp;
    case 4:
        if (pSub->m_40[0] == NULL)
            break;
        t = ((float)((const uint16_t*)pSub->m_40[0]->m_20->m_98)[4] + -24.0f) / 72.0f;
    ramp: {
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        t = t + (1.0f - t) * 0.0f;   // as compiled (a lerp towards 1 by 0)
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        static Unk_MeshDbgColor s_ramp[10] = {
            Unk_MeshDbgColor(1.0f, 1.0f, 1.0f, 1.0f), Unk_MeshDbgColor(0.0f, 0.5f, 0.0f, 1.0f),
            Unk_MeshDbgColor(0.0f, 1.0f, 0.0f, 1.0f), Unk_MeshDbgColor(0.5f, 1.0f, 0.0f, 1.0f),
            Unk_MeshDbgColor(1.0f, 1.0f, 0.0f, 1.0f), Unk_MeshDbgColor(1.0f, 0.5f, 0.0f, 1.0f),
            Unk_MeshDbgColor(1.0f, 0.0f, 0.0f, 1.0f), Unk_MeshDbgColor(0.6f, 0.0f, 0.0f, 1.0f),
            Unk_MeshDbgColor(0.2f, 0.0f, 0.0f, 1.0f), Unk_MeshDbgColor(0.1f, 0.0f, 0.0f, 1.0f),
        };
        const float s = t * 8.0f;
        const int32_t i = (int32_t)s;
        const __m128 a = UnkR_Load(s_ramp[i].m);
        const __m128 b = UnkR_Load(s_ramp[i + 1].m);
        color = _mm_add_ps(a, _mm_mul_ps(_mm_set1_ps(s - (float)i), _mm_sub_ps(b, a)));
        break;
    }
    case 5:
        shaderId = 0x76974e7e;
        break;
    case 6:
        shaderId = 0x1e632804;
        break;
    }
    void* gpu = NULL;
    void* p = sub_0b436b0(&pCb->m_00, 0x10, &gpu);
    _mm_storeu_ps((float*)p, color);
    sub_0b437d0(&pCb->m_00, pCtx, p, 0x10);
    SetPsConstantBuffers(pCtx, 0, 1, &gpu);
    sub_0b4c580(pCtx, sub_0a9a520(g_178c798, shaderId));
}

// Constant-buffer view from a pool (the same inline as mesh-gpu-inst.cpp's).
static inline void Unk_MeshSetView(Unk_NgenCbView* pView, const Unk_CBufferPool* pPool)
{
    if (pPool) {
        // INFERRED: +0x10 of the view holds the scope.
        *(uint32_t*)pView->pad_10 = pPool->m_scope;
        pView->m_pEntries = pPool->m_pEntries;
    }
    pView->m_count = pPool ? pPool->m_count : 0;
}

// Sub-mesh drawable, vtable 0x14f1eb0 (one slot, no destructor); file-local view.
// INFERRED: built by the per-view draw-list code (sub_0b79a20).
class Unk_NgenSubMeshDrawable
{
public:
    virtual void vf_00(Unk_GfxContext* pCtx, uint32_t pass, uint32_t techId, Unk_NgenCbView* views,
                       void* const* texA);
    Unk_NgenSubMesh*         m_08;
    Unk_CBufferPool*         m_10;   // -> views[2]
    Unk_CBufferPool*         m_18;   // -> views[3]
    Unk_CBufferPool*         m_20;   // -> views[4]
    Unk_CBufferPool*         m_28;   // -> views[6]
    Unk_CBufferPool*         m_30;   // -> views[5]
    void* const*             m_38;   // textures
    const Unk_NgenDrawState* m_40;
};

// @func 0x00b757d0
// Drawable slot 0: exposes five pools as constant-buffer views 2, 3, 4, 6 and 5, prefetches
// the entries of views 0..6, draws (sub_0b752a0) and clears the counts of views 2, 3, 6 and 5.
// Original quirk kept: the count of view 4 is not cleared.
void Unk_NgenSubMeshDrawable::vf_00(Unk_GfxContext* pCtx, uint32_t pass, uint32_t techId,
                                    Unk_NgenCbView* views, void* const* texA)
{
    Unk_MeshSetView(&views[2], m_10);
    Unk_MeshSetView(&views[3], m_18);
    Unk_MeshSetView(&views[4], m_20);
    Unk_MeshSetView(&views[6], m_28);
    Unk_MeshSetView(&views[5], m_30);
    __builtin_prefetch(views[0].m_pEntries);
    __builtin_prefetch(views[1].m_pEntries);
    __builtin_prefetch(views[2].m_pEntries);
    __builtin_prefetch(views[3].m_pEntries);
    __builtin_prefetch(views[4].m_pEntries);
    __builtin_prefetch(views[6].m_pEntries);
    __builtin_prefetch(views[5].m_pEntries);
    sub_0b752a0(m_08, pCtx, pass, techId, views, texA, m_38, m_40, NULL);
    views[2].m_count = 0;
    views[3].m_count = 0;
    views[6].m_count = 0;
    views[5].m_count = 0;
}

// 0xb74860 is placed after the drawable class it allocates (out of address order).
// Placement new (no <new> in this tree; the same file-local form as dialog-manager.cpp).
inline void* operator new(size_t, void* p) noexcept { return p; }
// Technique index of each draw pass 0..0x1a (.rodata 0x1180430, 27 entries; the same values as
// mesh-gpu-inst.cpp's table at 0x117cde0).
static const uint32_t s_meshPassTechnique[27] = {
    13, 12, 12, 0, 22, 30, 4, 4, 5, 17, 13, 0, 0, 25, 14, 19, 21, 8, 23, 24, 24, 16, 4, 4, 29, 26, 0,
};
// One draw-statistics entry (g_1a9d720 blocks, 0x60 bytes); only the fields used here.
struct Unk_MeshDrawStat {
    uint8_t          pad_00[0x28];
    int64_t          m_28;     // sub-meshes submitted
    uint8_t          pad_30[0x20];
    volatile int64_t m_lock;   // +0x50
    uint8_t          pad_58[8];
};
// Draw-list Allocate (corelib/containers/page-table.h, inlined three times in 0xb74860).
static inline Unk_DrawItem* Mesh_AllocDrawItem(Unk_DrawItemTable* pList)
{
    const uint64_t page = pList->m_count >> 10;
    RECON_ASSERT(page < 16, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate", 0x2d);
    if (pList->m_pages[page] == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = pList->m_allocCtx;
        pList->m_pages[page] = (Unk_DrawItem*)sub_0c812c0(0x4000, &ctx, 0x10);
        pList->m_pageCount[page] = 0;
    }
    ++pList->m_count;
    return &pList->m_pages[page][pList->m_pageCount[page]++];
}
// Copy of a draw state in context 0x34 memory.  The inlined constructor's stores to +0x27,
// +0x2c, +0x34 and +0x36 come first and are overwritten by the copy [V 0xb74ebb..0xb74ee0].
static inline Unk_NgenDrawState* Mesh_CopyDrawState(const Unk_NgenDrawState* pSrc)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    Unk_NgenDrawState* p = (Unk_NgenDrawState*)sub_0c81190(sizeof(Unk_NgenDrawState), &ctx);
    p->m_27 = 0;
    p->m_2c = false;
    p->m_34 = 0;
    p->m_36 = 0;
    memcpy(p, pSrc, sizeof(Unk_NgenDrawState));
    return p;
}
static inline Unk_NgenSubMeshDrawable* Mesh_NewDrawable(Unk_NgenSubMesh* pSub, Unk_CBufferPool* pPool3,
                                                        Unk_CBufferPool* pPool4, Unk_CBufferPool* pPool6,
                                                        void* const* textures, const Unk_NgenDrawState* pState)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    Unk_NgenSubMeshDrawable* d = new (sub_0c81270(sizeof(Unk_NgenSubMeshDrawable), &ctx, 0x10))
        Unk_NgenSubMeshDrawable;
    d->m_08 = pSub;
    d->m_10 = &pSub->m_38->m_20;
    d->m_18 = pPool3;
    d->m_20 = pPool4;
    d->m_28 = pPool6;
    d->m_30 = &pSub->m_340;
    d->m_38 = textures;
    d->m_40 = pState;
    return d;
}

// @func 0x00b74860
// Add one sub-mesh to a draw list for a pass.  render-1.  Nothing is added when skinned meshes
// are hidden (g_1526120 +0xa8 with +0x28 set), the sub-mesh has no index buffer, pass is 0x1a,
// the sub-mesh's bit is clear in its +0x240 mask or its deformers are off (+0x256).  Picks the
// technique from the pass table and the sub-mesh's passes (the near-level variants when level
// is 1; pass 3: the +0x255 variants 2 / 3, technique 0x1f with a second, mirrored draw state
// when the sub-mesh has it; pass 8 adds sub_0acb3d0(); pass 14 skips +0x250 == 4; pass 15 picks
// 0x14 for +0x255), then appends {sort key, drawable} (Unk_NgenSubMeshDrawable, vtable
// 0x14f1eb0).  Key bits: technique << 58, flags << 48, layer << 36, the inverted-order flag
// << 33, the pass's shader hash (20 bits) << 12 and the depth (dist * 4 clamped to 0..0xfff,
// inverted for the flagged passes).  With pass 17 present the draw state is copied with bit
// 0x10 of +0x03 set.  Pass 3 also appends the +0x90 pass with technique 10 / layer 8 when its
// technique flag +0x39 is set.  Draw statistics (g_1aa0100) count the pass.  Caller: sub_0b79a20.
// UNRESOLVED: the ninth argument (stack slot 3) is neither written by the caller nor read.
void sub_0b74860(Unk_NgenSubMesh* pSub, Unk_DrawItemTable* pList, uint32_t bit, int32_t pass,
                 Unk_CBufferPool* pPool3, Unk_CBufferPool* pPool4, float dist, Unk_CBufferPool* pPool6,
                 void* const* textures, void* unused9, const Unk_NgenDrawState* pState, int32_t level,
                 bool flag)
{
    (void)unused9;
    if (g_1526120[0xa8] && pSub->m_28 != NULL)
        return;
    if (g_1aa0100) {
        uint8_t* pBlock = g_1a9d720 + (uint64_t)*(const uint32_t*)(g_1a9d720 + 0x28c0) * 0xa30;
        Unk_MeshDrawStat* pStat = (Unk_MeshDrawStat*)(pBlock + (uint64_t)(uint32_t)pass * 0x60);
        Unk_SpinLockAcquire(&pStat->m_lock);
        pStat->m_28 += 1;
        Unk_SpinLockRelease(&pStat->m_lock);
    }
    if (pSub->m_10.m_pMemory == NULL || pSub->m_10.m_view.m_00 == 0)
        return;
    if (pass == 0x1a)
        return;
    if (!((&pSub->m_240)[bit >> 6] & (1ULL << (bit & 63))))
        return;
    if (!pSub->m_256)
        return;

    uint32_t tech = 0;
    bool isPass0 = false;
    bool mirrored = false;
    if ((uint32_t)pass <= 0x1a) {
        tech = s_meshPassTechnique[pass];
        if (pass == 3) {
            const bool hideFlagged = g_1526120[0xb0] != 0;
            if (hideFlagged && pSub->m_40[tech] != NULL && pSub->m_40[tech]->m_20 != NULL &&
                ((const uint8_t*)pSub->m_40[tech]->m_20)[0x39])
                return;
            if (pSub->m_255 && !g_181a770[0x69c]) {
                tech = 2;
                if (level == 1 && pSub->m_40[3] != NULL)
                    tech = 3;
            } else if (level == 1 && pSub->m_40[1] != NULL) {
                tech = 1;
            }
            if (pSub->m_40[0x1f] != NULL) {
                if (hideFlagged)
                    return;
                tech = tech == 1 ? 1 : 0x1f;
                mirrored = true;
            }
            if (pSub->m_40[tech] == NULL && pSub->m_40[9] != NULL)
                tech = 9;
        } else if (pass == 0) {
            isPass0 = true;
            if (level == 1 && pSub->m_40[0x1b] != NULL)
                tech = 0x1b;
        } else if ((pass | 1) == 5) {
            if (level == 1 && pSub->m_40[0x1c] != NULL)
                tech = 0x1c;
        } else {
            switch (pass) {
            case 8:
                tech += sub_0acb3d0();
                break;
            case 9:
                tech = 0x11;
                if (level == 1 && pSub->m_40[0x12] != NULL)
                    tech = 0x12;
                break;
            case 14:
                if (pSub->m_250 == 4)
                    return;
                tech = 0xe;
                break;
            case 15:
                if (!g_181a770[0x69c] && pSub->m_255)
                    tech = 0x14;
                break;
            }
        }
    }

    Unk_NgenMatParam* pPass = pSub->m_40[tech];
    if (pPass == NULL)
        return;
    const uint32_t lod = (uint32_t)pSub->m_32c < 3 ? (uint32_t)pSub->m_32c : 3;
    uint32_t flags = pPass->m_00 | pPass->m_04;
    uint64_t waitLabel = isPass0 ? pSub->m_288 != NULL : 0;
    uint64_t keyFlags = 0;
    uint32_t layer = (flags & 0x200000) ? 4 : lod;
    uint32_t invert = (flags & 0x200000) >> 21;
    if (const Unk_NgenMatParamDesc* pTech = pPass->m_20) {
        // UNRESOLVED: byte +0x39 of the pass's technique description.
        const bool techFlag = ((const uint8_t*)pTech)[0x39] != 0;
        keyFlags = techFlag ? flag : 0;
        if (techFlag) {
            invert = 1;
            layer = 9;
        }
    }
    if ((flags & 0x8000000) && !flag) {
        const bool b = pSub->m_38 != NULL && pSub->m_38->m_61 != 0;
        waitLabel = b ^ 1;
        layer = 6;
        keyFlags = 1;
    }

    Unk_DrawItem* pItem = Mesh_AllocDrawItem(pList);
    int32_t depth = (int32_t)(dist * 4.0f);
    uint32_t d = depth < 0 ? 0 : (uint32_t)depth;
    if (d > 0xfff)
        d = 0xfff;
    const uint32_t invDepth = 0xfff - d;
    if (invert)
        d = invDepth;
    const uint64_t hash = (uint64_t)pPass->m_10 ^ (uint64_t)pPass->m_08;

    Unk_NgenSubMeshDrawable* pDraw = Mesh_NewDrawable(pSub, pPool3, pPool4, pPool6, textures, pState);
    if (pSub->m_40[0x11] != NULL) {
        const uint8_t b3 = pState->m_03 | 0x10;
        Unk_NgenDrawState* pCopy = Mesh_CopyDrawState(pState);
        pCopy->m_03 = b3;
        pDraw->m_40 = pCopy;
    }
    const uint64_t extraFlags = (keyFlags | ((flags >> 25) & 2)) & 0x3ff;
    if (mirrored) {
        Unk_NgenDrawState* pCopy = Mesh_CopyDrawState(pDraw->m_40);
        pCopy->m_27 = 1;
        if (pSub->m_257) {
            pCopy->m_26 = 0;
            pCopy->m_28 = 2;
        } else {
            pCopy->m_28 = 1;
        }
        pDraw->m_40 = pCopy;
    }
    const uint64_t key = ((uint64_t)tech << 58) | d | (extraFlags << 48) |
                         ((((uint64_t)layer << 36) | (waitLabel << 33)) & 0xfff200000000ULL) |
                         ((hash & 0xfffff) << 12);
    pItem->m_key = key;
    pItem->m_pDrawable = pDraw;
    if (mirrored) {
        Unk_NgenSubMeshDrawable* pDraw2 = Mesh_NewDrawable(pSub, pPool3, pPool4, pPool6, textures, pState);
        Unk_NgenDrawState* pCopy = Mesh_CopyDrawState(pDraw->m_40);
        pCopy->m_27 = 1;
        if (pSub->m_257) {
            pCopy->m_26 = 1;
            pCopy->m_28 = 1;
        } else {
            pCopy->m_28 = 2;
        }
        pDraw2->m_40 = pCopy;
        Unk_DrawItem* pItem2 = Mesh_AllocDrawItem(pList);
        pItem2->m_key = key;
        pItem2->m_pDrawable = pDraw2;
    }
    if (pass == 3) {
        Unk_NgenMatParam* pOverlay = pSub->m_40[10];
        // Original: the technique pointer is not checked here [V 0xb7519d].
        if (pOverlay != NULL && ((const uint8_t*)pOverlay->m_20)[0x39]) {
            const uint64_t hash2 = (uint64_t)pOverlay->m_10 ^ (uint64_t)pOverlay->m_08;
            Unk_DrawItem* pItem3 = Mesh_AllocDrawItem(pList);
            pItem3->m_key = 0x2800008000000000ULL | ((hash2 & 0xfffff) << 12) | (invDepth | (extraFlags << 48));
            pItem3->m_pDrawable = pDraw;
        }
    }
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

// Records of Unk_NgenMesh::m_f0, 0x20 bytes; 0xb75b90 copies 0x18 bytes of each [V 0xb760b0];
// file-local view.
struct Unk_NgenMeshF0Rec
{
    Unk_Vec4f m_00;
    uint32_t  m_10;   // the last record's m_10 + m_14 is the float count of Unk_NgenMeshF0::m_10
    uint32_t  m_14;
    uint8_t   pad_18[8];
};
// Objects of Unk_NgenMesh::m_f0 / m_f8 (file-local views; filled by 0xb75b90).
struct Unk_NgenMeshF0
{
    uint32_t           m_00;   // record count
    uint8_t            pad_04[4];
    Unk_NgenMeshF0Rec* m_08;   // records (aligned new[], 16)
    float*             m_10;   // squared source floats (aligned new[], 16)
};
struct Unk_NgenMeshF8   // 0x14 bytes [V 0xb76231..0xb762d0]
{
    bool     m_00;   // set once filled
    bool     m_01;   // copy of the geometry flag byte +0x01
    bool     m_02;   // copy of the geometry flag byte +0x0d
    bool     m_03;   // set when m_01 is clear
    float    m_04;   // render-1: near range start (float [V 0xb7a3f4]; was uint32_t)
    float    m_08;
    float    m_0c;   // render-1: far range start (float [V 0xb7a468]; was uint32_t)
    float    m_10;
};

// Instance record argument of 0xb75b90 (Unk_GeoInstRec of 0xb76570, read further than that
// view declares); file-local view.  +0x24 / +0x38 are the Unk_NgenBoneSrc fields.
struct Unk_NgenMeshInstView
{
    uint8_t                  pad_00[4];
    uint32_t                 m_04;   // copied to mesh +0xc4
    uint8_t                  pad_08[0x10];
    bool                     m_18;   // mesh flags 8, 0x20 and 0x1000
    bool                     m_19;   // mesh flags 1 and 2
    bool                     m_1a;   // mesh flag 0x10
    bool                     m_1b;   // mesh flag 4
    bool                     m_1c;   // mesh flag 2
    uint8_t                  pad_1d[3];
    uint32_t                 m_20;   // record count of m_30 (0xb76570)
    uint16_t                 m_24;   // bone count
    uint16_t                 m_26;   // Unk_NgenMeshF0 record count
    uint8_t                  pad_28[8];
    const struct Unk_NgenMeshInstSub* m_30;   // per-sub-mesh overrides (0xb76570)
    void*                    m_38;   // Unk_NgenMeshE8::m_30
    const Unk_NgenMeshF0Rec* m_40;
    const float*             m_48;
    uint8_t                  pad_50[0x10];
    Unk_Vec4f                m_60;   // bounding box min (0xb76570)
    Unk_Vec4f                m_70;   // bounding box max (0xb76570)
    Unk_Vec4f                m_80[4];// transform rows
};
static_assert(offsetof(Unk_NgenMeshInstView, m_24) == 0x24 && offsetof(Unk_NgenMeshInstView, m_38) == 0x38 &&
              offsetof(Unk_NgenMeshInstView, m_80) == 0x80, "Unk_NgenMeshInstView");
static_assert(sizeof(Unk_NgenMeshF0Rec) == 0x20 && sizeof(Unk_NgenMeshF0) == 0x18 && sizeof(Unk_NgenMeshF8) == 0x14 &&
              sizeof(Unk_NgenMeshE8) == 0x60 && sizeof(Unk_NgenBlendWeights) == 0x40, "mesh records");
// Ninth argument of 0xb76570 (sixth of 0xb75b90); owner not established; file-local view.
struct Unk_NgenMeshSkel
{
    uint8_t                    pad_00[0x88];
    const Unk_NgenWeightTable* m_88;   // name table for 0xb71a20 / 0xb70fb0
    int32_t                    m_90;   // Unk_NgenMeshE8::m_54
};

// Unk_NgenMesh fields that unk/render.h keeps as padding (accessed by offset, as elsewhere in
// this file).
template <typename T>
static inline T& Unk_MeshAt(Unk_NgenMesh* mesh, uint32_t offset)
{
    return *(T*)((uint8_t*)mesh + offset);
}

static inline void Unk_MeshSetFlag(uint64_t& flags, uint64_t bit, bool on)
{
    flags = on ? (flags | bit) : (flags & ~bit);
}

// @func 0x00b75b90
// Mesh object setup (before its sub-meshes): keep pGeo / pRec (+0x108 / +0x110), copy the
// transform rows into both row sets, derive the flags at +0xc8 from the geometry flag bytes and
// the instance record, set the +0xb0 bits (0x100 when the name contains 'molotov'), then create
// the bone buffers (inlined 0xb759c0), the arrays (0xb71a20), the blend weights (0xb70fb0), the
// +0xf0 record set with its squared floats, the 'RayCastMeshConstBuffer' and, when createF8 is
// set and a geometry flag byte asks for it, the +0xf8 record.  With pGeo->m_04 == 0 it clears
// the bounding box and the +0xd8..+0xe8 pointers and stops.  Caller: sub_0b76570.
void sub_0b75b90(Unk_NgenMesh* mesh, void* pDevice, const char* name, const Unk_NgenMeshGeo* pGeo,
                 const Unk_GeoInstRec* rec, const Unk_NgenMeshSkel* pSkel, uint32_t boneArg, bool createF8)
{
    const Unk_NgenMeshInstView* pRec = (const Unk_NgenMeshInstView*)rec;
    Unk_MeshAt<const Unk_NgenMeshGeo*>(mesh, 0x108) = pGeo;
    Unk_MeshAt<const Unk_GeoInstRec*>(mesh, 0x110) = rec;
    for (int i = 0; i < 4; ++i)
        mesh->m_10[i] = pRec->m_80[i];
    for (int i = 0; i < 4; ++i)
        mesh->m_50[i] = pRec->m_80[i];

    uint16_t bits = Unk_MeshAt<uint16_t>(mesh, 0xb0) & 0xfffe;
    Unk_MeshAt<uint16_t>(mesh, 0xb0) = bits;

    const Unk_NgenMeshGeoFlags* pFlags = pGeo->m_20;
    uint64_t& flags = Unk_MeshAt<uint64_t>(mesh, 0xc8);
    Unk_MeshSetFlag(flags, 8, !pFlags->m_09 && pRec->m_18);
    Unk_MeshSetFlag(flags, 2, pFlags->m_02 && pRec->m_19 && pRec->m_1c);
    Unk_MeshSetFlag(flags, 1, pFlags->m_06 && pRec->m_19);
    Unk_MeshSetFlag(flags, 4, pFlags->m_0a && pRec->m_1b);
    Unk_MeshSetFlag(flags, 0x10, !pFlags->m_09 && pFlags->m_07 && pRec->m_1a);
    Unk_MeshSetFlag(flags, 0x20, !pFlags->m_09 && pRec->m_18);
    // Bits 0x100..0x800 and 0x4000 always set, 0x1000 follows pRec->m_18, then 0x2000 set.
    if (pRec->m_18)
        flags |= 0x5f00;
    else
        flags = (flags & ~(uint64_t)0x7f00) | 0x4f00;
    flags |= 0x2000;

    Unk_MeshAt<uint8_t>(mesh, 0xb2) = 0;
    mesh->m_f0 = NULL;
    Unk_MeshAt<uint32_t>(mesh, 0xb8) = 0;
    Unk_MeshAt<uint64_t>(mesh, 0x120) = 0;
    Unk_MeshAt<uint32_t>(mesh, 0x128) = 0;
    bits |= 6;
    Unk_MeshAt<uint16_t>(mesh, 0xb0) = bits;
    Unk_MeshAt<uint32_t>(mesh, 0xc4) = pRec->m_04;
    mesh->m_118 = NULL;
    Unk_MeshAt<uint32_t>(mesh, 0x138) = 0;
    Unk_MeshAt<uint64_t>(mesh, 0x130) = 0;
    mesh->m_f8 = NULL;
    Unk_MeshAt<uint16_t>(mesh, 0xb0) =
        (uint16_t)((bits & 0xfefe) | (Unk_MeshArraysNameHas(name, "molotov") ? 0x100 : 0));

    if (pGeo->m_04 == 0) {
        mesh->m_90 = Unk_Vec4f();
        mesh->m_a0 = Unk_Vec4f();
        mesh->m_d8 = NULL;
        mesh->m_e0 = NULL;
        mesh->m_e8 = NULL;
        return;
    }

    if (pRec->m_24 != 0) {
        Unk_NgenMeshE8* pBones = (Unk_NgenMeshE8*)sub_0c81090(sizeof(Unk_NgenMeshE8), 0x10);
        memset(&pBones->m_00, 0, 3 * sizeof(Unk_Buffer));
        mesh->m_e8 = pBones;
        sub_0b759c0(pBones, pDevice, (const Unk_NgenBoneSrc*)pRec, pSkel ? (uint32_t)pSkel->m_90 : 0xffffffffu,
                    boneArg);
    } else {
        mesh->m_e8 = NULL;
    }

    // NOTE: original behaviour: with pSkel == NULL and pGeo->m_08 > 0 the arrays are created and
    // pSkel->m_88 is still read [V 0xb75ffd].
    if ((pSkel != NULL && pGeo->m_54 != 0 && pSkel->m_88 != NULL) || pGeo->m_08 > 0) {
        Unk_NgenMeshArrays* pArrays = (Unk_NgenMeshArrays*)sub_0c81090(sizeof(Unk_NgenMeshArrays), 0x10);
        sub_0b719f0((Unk_NgenMesh64*)pArrays);   // inlined clear
        mesh->m_d8 = pArrays;
        sub_0b71a20(pArrays, pGeo, pSkel->m_88);
    } else {
        mesh->m_d8 = NULL;
    }

    if (pGeo->m_40 != 0) {
        // NOTE: pSkel is not tested here (original) [V 0xb76046].
        Unk_NgenBlendWeights* pWeights = (Unk_NgenBlendWeights*)sub_0c81090(sizeof(Unk_NgenBlendWeights), 0x10);
        memset(&pWeights->m_30, 0, sizeof(pWeights->m_30));
        mesh->m_e0 = pWeights;
        sub_0b70fb0(pWeights, pDevice, (const Unk_NgenWeightDesc*)pGeo, pSkel->m_88);
    } else {
        mesh->m_e0 = NULL;
    }

    if (pRec->m_26 != 0) {
        Unk_NgenMeshF0Rec* pRecs = (Unk_NgenMeshF0Rec*)sub_0c810b0(pRec->m_26 * sizeof(Unk_NgenMeshF0Rec), 0x10);
        const uint64_t numRecs = pRec->m_26;
        for (uint64_t i = 0; i < numRecs; ++i) {
            pRecs[i].m_00 = pRec->m_40[i].m_00;
            pRecs[i].m_10 = pRec->m_40[i].m_10;
            pRecs[i].m_14 = pRec->m_40[i].m_14;
        }
        const uint32_t numFloats = pRecs[numRecs - 1].m_14 + pRecs[numRecs - 1].m_10;
        float* pSquares = (float*)sub_0c810b0((uint64_t)numFloats * 4, 0x10);
        for (uint64_t i = 0; i < numFloats; ++i)
            pSquares[i] = pRec->m_48[i] * pRec->m_48[i];
        Unk_NgenMeshF0* pF0 = (Unk_NgenMeshF0*)sub_0c81090(sizeof(Unk_NgenMeshF0), 0x10);
        mesh->m_f0 = pF0;
        pF0->m_00 = pRec->m_26;
        pF0->m_08 = pRecs;
        pF0->m_10 = pSquares;
    }

    const uint32_t memType = 0x10;
    sub_0b49500(&mesh->m_d0, pDevice, &memType, 0x90, 2, NULL);
    sub_0b2db90(&mesh->m_d0, "RayCastMeshConstBuffer");

    if (!createF8)
        return;
    const Unk_NgenMeshGeoFlags* pF = pGeo->m_20;
    const bool no01 = pF ? pF->m_01 == 0 : true;
    const bool no0d = pF ? pF->m_0d == 0 : true;
    if (no01 && no0d)
        return;

    Unk_NgenMeshF8* pF8 = (Unk_NgenMeshF8*)sub_0c81090(sizeof(Unk_NgenMeshF8), 0x10);
    memset(pF8, 0, 0x10);
    pF8->m_10 = 1.0f;
    mesh->m_f8 = pF8;
    pF = pGeo->m_20;
    pF8->m_01 = pF ? pF->m_01 != 0 : false;
    pF8->m_02 = pF ? pF->m_0d != 0 : false;
    if (pF8->m_01) {
        if (const Unk_NgenMeshGeoF8Src* pSrc = pGeo->m_48) {
            pF8->m_04 = pSrc->m_00;
            pF8->m_08 = pSrc->m_04;
        } else {
            pF8->m_04 = 0;
            pF8->m_08 = 1.0f;   // 0x117f790
        }
    } else {
        pF8->m_03 = true;
    }
    if (pF8->m_02) {
        if (const Unk_NgenMeshGeoF8Src* pSrc = pGeo->m_48) {
            pF8->m_0c = pSrc->m_08;
            pF8->m_10 = pSrc->m_0c;
        } else {
            pF8->m_0c = 0;
            pF8->m_10 = 0.0f;
        }
    }
    pF8->m_00 = true;
}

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

// Entry of Unk_NgenMeshGeo::m_18 (16 bytes, one per sub-mesh) [V 0xb76735..0xb7673d]; file-local.
struct Unk_NgenMeshGeoSub
{
    uint8_t  pad_00[8];
    int32_t  m_08;   // source mesh index (Unk_GeoMeshSource::m_10 / the Unk_NgenMesh270 array)
    uint8_t  pad_0c[4];
};
// 0x18-byte entry handed to 0xb72ab0 (copied 16 + 8 bytes into a 16-entry stack array).
struct Unk_NgenSubMeshEntry
{
    uint8_t  m_00[16];
    uint64_t m_10;
};
// Per-sub-mesh override of the instance record (0x50 bytes, Unk_NgenMeshInstView::m_30), found
// by the m_08 key [V 0xb766aa..0xb76716]; file-local view.
struct Unk_NgenMeshInstSub
{
    uint8_t                     pad_00[8];
    int32_t                     m_08;   // key: Unk_NgenMeshGeoSub::m_08
    uint8_t                     pad_0c[4];
    int32_t                     m_10;   // > 0: m_18 replaces the source entries
    uint8_t                     pad_14[4];
    const Unk_NgenSubMeshEntry* m_18;
    uint8_t                     m_20[9];   // flag bytes for 0xb72ab0
    int8_t                      m_29;
    uint8_t                     pad_2a[2];
    int32_t                     m_2c;
    Unk_Vec4f                   m_30;
    Unk_Vec4f                   m_40;
};
static_assert(sizeof(Unk_NgenMeshInstSub) == 0x50, "Unk_NgenMeshInstSub");
// The fields of a source mesh record (Unk_GeoMeshSrcRec) read by 0xb76570; file-local view.
struct Unk_NgenSrcRecEntries
{
    uint8_t                     pad_00[0x12];
    uint8_t                     m_12[0x16];   // +0x12 flag bytes for 0xb72ab0 (no override)
    int32_t                     m_28;   // entry count
    uint8_t                     pad_2c[0xc];
    const Unk_NgenSubMeshEntry* m_38;
};

// 0xb72ab0 is placed here, after the views and helpers it uses (out of address order).
// The vertex-stream set as built on the stack by 0xb72ab0: one more word after the shared struct
// (as in mesh-gpu-inst.cpp's Mgi_StreamSet).  The inlined constructor clears every stream, sets
// the count to 0 and the error-stream index to -1, and clears the first 0x24 bytes of each
// input element [V 0xb72e61..0xb7316c].  file-local.
struct Unk_NgenSubMeshStreamSet
{
    Unk_NgenSubMeshStreamSet()
    {
        m_set.m_streamCount = 0;
        m_set.m_errorStreamIdx = -1;
        for (int i = 0; i < 16; ++i)
            memset(&m_set.m_elements[i], 0, 0x24);
    }
    Unk_VertexStreamSet m_set;
    void*               m_888;   // +0x888 the eleventh argument (UNRESOLVED role)
};

// vertex-stream.h AddStream / CreateAndAddStream (inlined) [N assert function names].
static inline void Mesh_AddStream(Unk_VertexStreamSet* pSet, const Unk_VertexStream* pSrc)
{
    RECON_ASSERT(pSet->m_streamCount < 32, "m_streamCount < kMaxVertexStreams",
                 ".\\ndlib/render/ngen/vertex-stream.h", "AddStream", 0x87);
    sub_0b56d20(&pSet->m_streams[pSet->m_streamCount], pSrc, false);
    ++pSet->m_streamCount;
}
static inline void Mesh_CreateAndAddStream(Unk_VertexStreamSet* pSet, void* pDevice, const Unk_VertexStreamDesc* pDesc)
{
    RECON_ASSERT(pSet->m_streamCount < 32, "m_streamCount < kMaxVertexStreams",
                 ".\\ndlib/render/ngen/vertex-stream.h", "CreateAndAddStream", 0x90);
    sub_0b56b70(&pSet->m_streams[pSet->m_streamCount], pDevice, pDesc, 1, 1);
    ++pSet->m_streamCount;
}
// Result stride of the skinning model: 12 bytes (positions), 24 with normals, 16 more with tangents
// [V 0xb736ca..0xb736e0].
static inline uint32_t Mesh_SkinResultStride(const Unk_NgenSkinningModel* pModel)
{
    const uint32_t s = pModel->m_50 ? 0x18 : 0xc;
    return pModel->m_51 ? s + 0x10 : s;
}

// @func 0x00b72ab0
// Sub-mesh creation.  render-1.  Nothing is done without a source mesh or its material.  Sets the
// flags of +0x240 from the flag bytes (pFlags[0] clears 0x103f; otherwise bits 0x1000 / 8 / 0x20
// from byte 2, 2 and 1 from bytes 3 / 6 and the shadow byte, 4 from byte 4, 0x10 from byte 5),
// +0x255 from byte 1, +0x257 when the name contains 'main-menu-curtains', and copies the index
// buffer, counts, skinning model and passes of the source mesh.  A stream set is built from the
// source streams plus one per extra entry, and the deformers add theirs: morph targets (source
// record +0x78), blend shapes (source patch sets), shape stream and skinning (skinning model),
// recompute normals (flag byte 7) and wind (flag byte 8, with a position stream).  The streams
// and the per-semantic attribute slots (+0x290) are then taken from the set.  The bounding box is
// the given one (from the source mesh when empty, +/-1e6 when a11[0] is set) and goes to the
// 'BoundingBoxBuffer'; the 'DynamicBoundingBoxBuffer', the 'RayCastInstanceConstBuffer' and the
// scope-5 pool (capacity from the source record +0x68) are created and the passes registered.
// With no deformer the attribute buffers (+0x140) are built here and +0x254 is cleared, else set.
// Caller: sub_0b76570.
void sub_0b72ab0(Unk_NgenSubMesh* pSub, void* pDevice, const char* name, const Unk_GeoMeshSrcRec* pSrcRec,
                 Unk_NgenMesh270* pSrcMesh270, const uint8_t* pFlags, int32_t numEntries,
                 const Unk_NgenSubMeshEntry* pEntries, int32_t a8, int32_t a9, void* a10, void* a11,
                 const Unk_Vec4f* a12, const Unk_Vec4f* a13)
{
    Unk_NgenSrcMesh* pSrcMesh = (Unk_NgenSrcMesh*)pSrcMesh270;
    if (pSrcMesh == NULL || pSrcMesh->m_40 == NULL)
        return;
    const Unk_NgenGeoMeshView* pRec = (const Unk_NgenGeoMeshView*)pSrcRec;
    const uint8_t* pFlags2 = (const uint8_t*)a11;   // INFERRED: [0] no bounds, [1] shadow flags apply

    pSub->m_388 = name;
    pSub->m_320 = (const Unk_GeoDescMesh*)pSrcRec;
    pSub->m_328 = (uint32_t)a8;
    pSub->m_32c = a9;
    const bool shadowFlag = pFlags2[1] ? pFlags[2] != 0 : true;
    if (pFlags[0]) {
        pSub->m_240 &= ~0x101fULL;
        pSub->m_240 &= ~0x20ULL;
    } else {
        Unk_MeshSetFlag(pSub->m_240, 0x1000, !pFlags[2]);
        Unk_MeshSetFlag(pSub->m_240, 8, !pFlags[2]);
        Unk_MeshSetFlag(pSub->m_240, 2, !pFlags[3] && shadowFlag && !pFlags[6]);
        Unk_MeshSetFlag(pSub->m_240, 1, !pFlags[3] && shadowFlag);
        Unk_MeshSetFlag(pSub->m_240, 4, !pFlags[4]);
        Unk_MeshSetFlag(pSub->m_240, 0x10, !pFlags[5]);
        Unk_MeshSetFlag(pSub->m_240, 0x20, !pFlags[2]);
    }
    pSub->m_255 = pFlags[1];
    pSub->m_256 = true;
    pSub->m_257 = name != NULL && Unk_MeshNameHas(name, "main-menu-curtains");

    pSub->m_38 = pSrcMesh->m_40;
    pSub->m_00 = pSrcMesh->m_00;
    pSub->m_04 = pSrcMesh->m_04;
    pSub->m_10 = pSrcMesh->m_10;
    pSub->m_28 = pSrcMesh->m_30;
    for (int i = 0; i < 32; ++i)
        pSub->m_40[i] = pSrcMesh->m_48[i];
    pSub->m_08 = 0;
    pSub->m_20 = NULL;
    pSub->m_268 = NULL;
    pSub->m_30 = 0;
    pSub->m_278 = NULL;
    pSub->m_280 = NULL;

    Unk_NgenSubMeshStreamSet streams;
    streams.m_888 = a10;
    Unk_VertexStreamSet* pSet = &streams.m_set;
    for (int32_t i = 0; i < pSrcMesh->m_20; ++i)
        Mesh_AddStream(pSet, &pSrcMesh->m_28[i]);
    for (int32_t i = 0; i < numEntries; ++i)
        Mesh_CreateAndAddStream(pSet, pDevice, (const Unk_VertexStreamDesc*)&pEntries[i]);

    // Streams built in place by BoundVertexStream / sub_0b56ae0 (no constructor runs first).
    uint64_t tmpA[6], tmpB[6];
    Unk_VertexStream* pTmpA = (Unk_VertexStream*)tmpA;   // [rbp - 0x940]
    Unk_VertexStream* pTmpB = (Unk_VertexStream*)tmpB;   // [rbp - 0x8f0]
    Unk_VertexStreamDesc desc;

    if (const Unk_NgenMorphSrc* pMorphSrc = pRec->m_78) {
        pSub->m_380 = sub_0c810b0(0x200, 0x10);
        // The record count is compared as a signed 32-bit word here [V 0xb732e5].
        if (*(const int32_t*)&pMorphSrc->m_04 > 0) {
            Unk_NgenMorph* pMorph = new (sub_0c81090(sizeof(Unk_NgenMorph), 0x10)) Unk_NgenMorph;
            pSub->m_258 = pMorph;
            sub_0b71620(pMorph, pDevice, pMorphSrc, pSub->m_04);
            Mesh_AddStream(pSet, &pSub->m_258->m_10);
        }
    }
    if (pSrcMesh->m_250 != NULL && pSrcMesh->m_248 > 0) {
        Unk_NgenBlendShapes* pBlend = (Unk_NgenBlendShapes*)::operator new(sizeof(Unk_NgenBlendShapes));
        pBlend->m_30.m_pMemory = NULL;
        pBlend->m_30.m_view.m_00 = 0;
        pBlend->m_30.m_rwView.m_00 = 0;
        pSub->m_260 = pBlend;
        sub_0b704d0(pBlend, pDevice, pSub->m_04, pSet, pSrcMesh->m_250, pSrcMesh->m_248);
        Unk_NgenBlendShapes* p = pSub->m_260;
        desc.m_numAttributes = (uint16_t)p->m_54;
        desc.m_stride = (uint16_t)p->m_50;
        desc.m_size = pSub->m_04 * p->m_50;
        desc.m_pAttrDefs = (const uint32_t*)p->m_58;
        desc.m_pData = NULL;
        BoundVertexStream(pTmpB, &p->m_30, &desc, false);
        Mesh_AddStream(pSet, pTmpB);
    }

    if (pSub->m_28 == NULL) {
        pSub->m_270 = NULL;
    } else {
        const Unk_NgenSkinningModel* pModel = pSub->m_28;
        if (pSrcMesh->m_258) {
            Unk_NgenShapeStream* pShape = (Unk_NgenShapeStream*)::operator new(sizeof(Unk_NgenShapeStream));
            pShape->m_20.m_pMemory = NULL;
            pShape->m_20.m_view.m_00 = 0;
            pShape->m_00 = pShape->m_04 = pShape->m_08 = pShape->m_0c = 0;
            pShape->m_10 = 0;
            pSub->m_268 = pShape;
            sub_0b6e330(pShape, pDevice, pModel->m_00, pSet, (uint32_t)pSrcMesh->m_260);
            pModel = pSub->m_28;
        } else {
            pSub->m_268 = NULL;
        }
        Unk_NgenSkin* pSkin = (Unk_NgenSkin*)::operator new(sizeof(Unk_NgenSkin));
        pSkin->m_00.m_pMemory = NULL;
        pSkin->m_00.m_view.m_00 = 0;
        pSkin->m_00.m_rwView.m_00 = 0;
        pSkin->m_48 = 0;
        pSkin->m_50[0] = pSkin->m_50[1] = pSkin->m_50[2] = 0;
        pSub->m_270 = pSkin;
        sub_0b6e840(pSkin, pDevice, pModel, pSet);
        pModel = pSub->m_28;
        desc.m_numAttributes = (uint16_t)pModel->m_60;
        desc.m_stride = (uint16_t)pModel->m_5c;
        desc.m_size = pModel->m_00 * pModel->m_5c;
        desc.m_pAttrDefs = pModel->m_64;
        desc.m_pData = NULL;
        BoundVertexStream(pTmpB, &pSub->m_270->m_00, &desc, false);
        Mesh_AddStream(pSet, pTmpB);

        if (pFlags[7] && pSrcMesh->m_38 != NULL) {
            const Unk_NgenRecomputeInfo* pInfo = (const Unk_NgenRecomputeInfo*)pSrcMesh->m_38;
            const uint32_t stride = Mesh_SkinResultStride(pSub->m_28);
            pSub->m_30 = (uint64_t)pInfo;   // INFERRED: +0x30 keeps the recompute record
            Unk_NgenRecomputeNormals* pRn = (Unk_NgenRecomputeNormals*)::operator new(sizeof(Unk_NgenRecomputeNormals));
            memset(&pRn->m_08, 0, 0x68 - 0x08);
            pRn->m_70.m_pMemory = NULL;
            pRn->m_70.m_view.m_00 = 0;
            pRn->m_70.m_rwView.m_00 = 0;
            pSub->m_278 = pRn;
            // UNRESOLVED: the third argument (not read by 0xb6f490) holds the 12 / 24 stride base.
            sub_0b6f490(pRn, pDevice, NULL, pSub->m_270->m_00.m_view.m_00, stride, 0xc, pInfo);
            sub_0b56ae0(pTmpA, &pSub->m_278->m_70, 2, ((const Unk_NgenRecomputeInfo*)pSub->m_30)->m_04, 6, false,
                        NULL);
            Mesh_AddStream(pSet, pTmpA);
        }
        if (pFlags[8]) {
            Unk_VertexAttribLookup pos, a4, a6;
            const bool hasPos = sub_0b572a0(pSet, 0, &pos);
            const bool has4 = sub_0b572a0(pSet, 4, &a4);
            const bool has6 = sub_0b572a0(pSet, 6, &a6);
            if (hasPos) {
                const int64_t posStream = (int32_t)pos.m_streamIndex;
                const uint32_t stride = Mesh_SkinResultStride(pSub->m_28);
                uint64_t view18 = 0;
                if ((has6 | has4) == 1) {
                    const Unk_VertexAttribLookup* pPick = has4 ? &a4 : &a6;
                    view18 = pSet->m_streams[(int32_t)pPick->m_streamIndex].m_vtxBuf.m_view.m_00;
                }
                Unk_NgenWind* pWind = (Unk_NgenWind*)::operator new(sizeof(Unk_NgenWind));
                memset(pWind, 0, 0x38);
                pSub->m_280 = pWind;
                const uint32_t numVertexes = (uint32_t)pSub->m_04;
                pWind->m_58 = stride;
                pWind->m_5c = 0xc;
                pWind->m_60 = 0xc;
                pWind->m_08 = pSet->m_streams[posStream].m_vtxBuf.m_view.m_00;
                pWind->m_10 = pSub->m_270->m_00.m_view.m_00;
                pWind->m_18 = view18;
                pWind->m_20.CreateRawBuffer(pDevice, Unk_GpuFormat(0x10), numVertexes * 12, 4, 0x89, 0, 0);
                sub_0b2db90(&pWind->m_20, "wind-position-result-buffer");
                sub_0b2ddd0(&pWind->m_20.m_view, "wind-position-result-texture");
                sub_0b2ddd0(&pWind->m_20.m_rwView, "wind-position-result-rwbuffer");
                pWind->m_64 = numVertexes;
                sub_0b56ae0(pTmpA, &pSub->m_280->m_20, 0, pSub->m_04, 6, false, NULL);
                Mesh_AddStream(pSet, pTmpA);
            }
        }
    }

    CreateErrorStream(pSet, pDevice, pSub->m_04);
    pSub->m_20 = sub_0b56f50(pSet, &pSub->m_08);
    for (uint32_t s = 0; s < 16; ++s) {
        Unk_VertexAttribLookup lk;
        Unk_NgenAttrSlot& slot = pSub->m_290[s];
        if (sub_0b572a0(pSet, s, &lk)) {
            slot.m_stream = (int8_t)lk.m_streamIndex;
            slot.m_offset = (int8_t)(lk.m_attrDef >> 8);
            slot.m_02 = (uint8_t)(lk.m_attrDef >> 16);
            slot.m_format = (uint8_t)(lk.m_attrDef >> 24);
        } else {
            slot.m_stream = -1;
            slot.m_offset = 0;
            slot.m_02 = 0;
            slot.m_format = 0;
        }
    }

    __m128 bmin, bmax;
    if (pFlags2[0]) {
        bmin = _mm_set1_ps(-1000000.0f);   // 0x117f8c0
        bmax = _mm_set1_ps(1000000.0f);    // 0x117f8d0
        UnkR_Store(pSub->m_300, bmin);
        UnkR_Store(pSub->m_310, bmax);
    } else {
        bmin = UnkR_Load(*a12);
        UnkR_Store(pSub->m_300, bmin);
        bmax = UnkR_Load(*a13);
        UnkR_Store(pSub->m_310, bmax);
        if ((_mm_movemask_ps(_mm_cmplt_ps(bmax, bmin)) & 7) == 7) {
            sub_0b6d790((__m128*)&pSub->m_300, (__m128*)&pSub->m_310, (const Unk_GeoDescMesh*)pSrcRec);
            bmin = UnkR_Load(pSub->m_300);
            bmax = UnkR_Load(pSub->m_310);
        }
    }
    float box[8];
    box[0] = _mm_cvtss_f32(bmin);
    box[1] = _mm_cvtss_f32(_mm_permute_ps(bmin, 0x55));
    box[2] = _mm_cvtss_f32(_mm_permute_ps(bmin, 0xaa));
    box[3] = -1234.5677f;   // 0xc49a522b
    box[4] = _mm_cvtss_f32(bmax);
    box[5] = _mm_cvtss_f32(_mm_permute_ps(bmax, 0x55));
    box[6] = _mm_cvtss_f32(_mm_permute_ps(bmax, 0xaa));
    box[7] = 1234.5677f;    // 0x449a522b
    pSub->m_2d0.Create(pDevice, Unk_GpuFormat(0x10), 0x20, 1, 1, (uint64_t)box);
    sub_0b2db90(&pSub->m_2d0, "BoundingBoxBuffer");
    sub_0b2ddd0(&pSub->m_2d0.m_view, "BoundingBoxTexture");
    // +0x2e0 is created as a buffer; only its memory word is written here.
    Unk_AllocContext ctxDyn;
    ctxDyn.field_00 = 0x10;
    sub_0b495f0(&pSub->m_2e0, (Unk_GfxDevice*)pDevice, &ctxDyn, 0x20, 1, 4, NULL);
    sub_0b2db90(&pSub->m_2e0, "DynamicBoundingBoxBuffer");
    const uint32_t memType = 0x10;
    sub_0b49500(&pSub->m_2f0, pDevice, &memType, 0x20, 2, NULL);
    sub_0b2db90(&pSub->m_2f0, "RayCastInstanceConstBuffer");
    sub_0b62040(&pSub->m_340, 5, pRec->m_68);
    for (int i = 0; i < 32; ++i) {
        if (pSub->m_40[i] != NULL)
            sub_0b6b250(pSub->m_40[i], pDevice, &pSub->m_340, 5, 2);
    }
    sub_0b73e60(pSub);

    if (pSub->m_258 != NULL || pSub->m_260 != NULL || pSub->m_270 != NULL || pSub->m_278 != NULL ||
        pSub->m_280 != NULL) {
        pSub->pad_254[0] = 1;
        return;
    }
    for (int s = 0; s < 16; ++s) {
        const Unk_NgenAttrSlot& slot = pSub->m_290[s];
        if (slot.m_stream >= 0) {
            const Unk_VertexStream& st = pSub->m_20[slot.m_stream];
            const uint64_t mem = (uint64_t)st.m_vtxBuf.m_pMemory;
            pSub->m_140[s] = sub_0b43900(&mem, slot.m_offset, st.m_stride, slot.m_format, st.m_numVertexes);
        } else {
            pSub->m_140[s].m_00 = 0;
            pSub->m_140[s].m_08 = 0;
        }
    }
    pSub->m_288 = NULL;
    pSub->pad_254[0] = 0;
}


// @func 0x00b76570
// Mesh object creation: 0xb75b90, the shared 'debug-constant-buffer' (once), then one sub-mesh
// per pGeo entry (0xb72ab0 with the source mesh, its 0x18-byte entries and flag bytes, unless
// the instance record has an override with the same key: its entries, flags, two words and
// bounds).  The mesh flags at +0xb0 collect bits 3..7 from the sub-meshes, +0x148 the OR of
// their pass words.  Then the morph and blend-shape names are resolved (0xb71750 / 0xb70f10
// inlined), the bounding box is taken from the record or, when it is empty, from the
// sub-meshes, the two constant pools are set up and registered with every pass (0xb73df0
// inlined), the +0xc8 bits 0..14 no sub-mesh has are cleared and, with bit 7, the
// 'prev-bone-buffer' is created (0xb762f0 inlined).  The 16-entry stack array is overrun by a
// source with more entries (original).  Callers: sub_0afb220, sub_0b556d0, sub_0b559f0,
// sub_0c47a80.  src is the geometry description (read as Unk_GeoMeshSource, same object).
void sub_0b76570(Unk_NgenMesh* mesh, void* pDevice, const char* name, void* pGeoV, Unk_GeoInstRec* rec,
                 Unk_GeoInstSource* src, void* a6, void* a7, void* a8, void* a9, int32_t a10, int32_t a11,
                 int32_t a12)
{
    const Unk_NgenMeshGeo* pGeo = (const Unk_NgenMeshGeo*)pGeoV;
    const Unk_NgenMeshInstView* pRec = (const Unk_NgenMeshInstView*)rec;
    const Unk_GeoMeshSource* pSrc = (const Unk_GeoMeshSource*)src;
    sub_0b75b90(mesh, pDevice, name, pGeo, rec, (const Unk_NgenMeshSkel*)a9, (uint32_t)a10, (uint8_t)a11 != 0);

    if (!g_1a75930) {
        const uint32_t memType = 0x10;
        sub_0b49500(&g_1a75928, pDevice, &memType, 0x10, 7, NULL);
        sub_0b2db90(&g_1a75928, "debug-constant-buffer");
        g_1a75930 = true;
    }

    const int32_t numSubs = (int32_t)pGeo->m_04;
    mesh->m_150 = numSubs;
    if (numSubs == 0) {
        Unk_MeshAt<uint64_t>(mesh, 0x148) = 0;
        Unk_MeshAt<uint8_t>(mesh, 0xb0) &= 7;
        mesh->m_158 = NULL;
        sub_0b62040((Unk_CBufferPool*)&mesh->m_160, 3, 0);
        sub_0b62040((Unk_CBufferPool*)&mesh->m_1a0, 4, 0);
        return;
    }

    mesh->m_158 = new (16u) Unk_NgenSubMesh[numSubs];
    Unk_MeshAt<uint64_t>(mesh, 0x148) = 0;
    Unk_MeshAt<uint8_t>(mesh, 0xb0) &= 7;

    for (int64_t i = 0; i < mesh->m_150; ++i) {
        const int64_t srcIndex = pGeo->m_18[i].m_08;
        const Unk_NgenSrcRecEntries* pDesc = (const Unk_NgenSrcRecEntries*)&pSrc->m_10[srcIndex];
        Unk_NgenSubMeshEntry entries[16];
        memset(entries, 0, sizeof(entries));
        const int32_t numEntries = pDesc->m_28;
        for (int32_t k = 0; k < numEntries; ++k)
            entries[k] = pDesc->m_38[k];
        Unk_NgenMesh270* pSrcMesh = (Unk_NgenMesh270*)a6 + srcIndex;

        int32_t word2c = -1;
        int32_t byte29 = -1;
        const uint8_t* pFlags = pDesc->m_12;
        Unk_Vec4f boundA, boundB;
        const Unk_NgenMeshInstSub* pOverride = NULL;
        if (pRec->m_30 != NULL) {
            for (uint64_t k = 0; k < pRec->m_20; ++k) {
                if (pRec->m_30[k].m_08 == pGeo->m_18[i].m_08) {
                    pOverride = &pRec->m_30[k];
                    break;
                }
            }
        }
        if (pOverride) {
            word2c = pOverride->m_2c;
            boundA = pOverride->m_30;
            boundB = pOverride->m_40;
            byte29 = pOverride->m_29;
            pFlags = pOverride->m_20;
            if (pOverride->m_10 > 0) {
                for (int32_t k = 0; k < numEntries; ++k)
                    entries[k] = pOverride->m_18[k];
            }
        } else {
            for (int j = 0; j < 4; ++j) {
                boundA.m[j] = 1000000.0f;    // 0x117f9d0
                boundB.m[j] = -1000000.0f;   // 0x117f9c0
            }
        }
        Unk_NgenSubMesh* pSub = &mesh->m_158[i];
        sub_0b72ab0(pSub, pDevice, name, &pSrc->m_10[srcIndex], pSrcMesh, pFlags, numEntries, entries, word2c,
                    byte29, a7, a8, &boundA, &boundB);

        pSub = &mesh->m_158[i];
        Unk_MeshAt<uint32_t>(mesh, 0x148) |= pSub->m_330;
        Unk_MeshAt<uint32_t>(mesh, 0x14c) |= pSub->m_334;
        // Bits 7, 3, 4, 5, 6 of the 16-bit flags (each stored in turn in the original).
        uint16_t& flags = Unk_MeshAt<uint16_t>(mesh, 0xb0);
        flags |= (uint16_t)((pSub->m_40[17] != NULL) << 7);
        flags |= (uint16_t)((pSub->m_278 != NULL) << 3);
        flags |= (uint16_t)((pSub->m_280 != NULL) << 4);
        flags |= (uint16_t)((pSub->m_258 != NULL) << 5);
        flags |= (uint16_t)((pSub->m_268 != NULL) << 6);
    }

    Unk_NgenSubMesh* pSubs = mesh->m_158;
    if (mesh->m_d8 != NULL) {
        for (int64_t i = 0; i < mesh->m_150; ++i) {
            if (Unk_NgenMorph* pMorph = pSubs[i].m_258)
                sub_0b71750(pMorph, (const Unk_NgenMorphTable*)mesh->m_d8);
        }
    }
    if (const Unk_NgenBlendWeights* pWeights = mesh->m_e0) {
        for (int64_t i = 0; i < mesh->m_150; ++i) {
            if (Unk_NgenBlendShapes* pBlend = pSubs[i].m_260)
                sub_0b70f10(pBlend, pWeights);
        }
    }

    mesh->m_a0 = pRec->m_70;
    mesh->m_90 = pRec->m_60;
    if ((_mm_movemask_ps(_mm_cmplt_ps(UnkR_Load(pRec->m_70), UnkR_Load(pRec->m_60))) & 7) == 7) {
        __m128 lo = UnkR_Load(pSubs[0].m_300);
        __m128 hi = UnkR_Load(pSubs[0].m_310);
        UnkR_Store(mesh->m_90, lo);
        UnkR_Store(mesh->m_a0, hi);
        for (int64_t i = 1; i < mesh->m_150; ++i) {
            lo = _mm_min_ps(lo, UnkR_Load(mesh->m_158[i].m_300));
            hi = _mm_max_ps(hi, UnkR_Load(mesh->m_158[i].m_310));
            UnkR_Store(mesh->m_90, lo);
            UnkR_Store(mesh->m_a0, hi);
        }
    }

    sub_0b62040((Unk_CBufferPool*)&mesh->m_160, 3, pGeo->m_30);
    sub_0b62040((Unk_CBufferPool*)&mesh->m_1a0, 4, 4);
    Unk_MeshAt<uint64_t>(mesh, 0x1e8) = 0;
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        sub_0b73df0(&mesh->m_158[i], pDevice, (Unk_CBufferPool*)&mesh->m_160, 3, (uint8_t)a12 * 5 + 2);
        sub_0b73df0(&mesh->m_158[i], pDevice, (Unk_CBufferPool*)&mesh->m_1a0, 4, 7);
    }
    Unk_MeshAt<uint64_t>(mesh, 0x1e0) = ~(uint64_t)0;

    // Clear the bits 0..14 of the +0xc8 words that no sub-mesh has in its +0x240 words.
    for (int32_t b = 0; b != 0xf; ++b) {
        uint64_t& word = Unk_MeshAt<uint64_t>(mesh, 0xc8 + (b >> 6) * 8);
        const uint64_t bit = (uint64_t)1 << (b & 0x3f);
        if ((word & bit) == 0)
            continue;
        bool any = false;
        for (int64_t i = 0; i < mesh->m_150; ++i) {
            if ((&mesh->m_158[i].m_240)[b >> 6] & bit)
                any = true;
        }
        if (!any)
            word &= ~bit;
    }

    if ((int8_t)Unk_MeshAt<uint8_t>(mesh, 0xb0) < 0)
        sub_0b762f0(mesh, pDevice, (const Unk_NgenBoneCount*)pGeo, (const Unk_NgenBoneSrc*)rec);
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

// Deferred deformer commands: objects with a single-slot vtable whose one function runs a
// dispatch with the stored arguments.  file-local views; the vtables are 0x14f1ec8 (blend),
// 0x14f1ee0 (skin), 0x14f1ef8 (recompute normals) and 0x14f1f10 (wind).  They are built by
// 0xb77080 / 0xb771e0 / 0xb77410 / 0xb77570 (memory context 0x32) and chained through their
// labels: each waits on the label of the one built before it.
// INFERRED: no common base class is visible (one slot each, no destructor).
class Unk_NgenBlendCmd
{
public:
    virtual void vf_00(void** ppCompute);
    const Unk_NgenBlendWeights* m_08;
    Unk_NgenBlendShapes*        m_10;
    uint32_t                    m_18;   // done label
    uint32_t                    m_1c;   // 0xadeafdad when built (UNRESOLVED marker)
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
    uint32_t                  m_18;   // the sub-mesh's m_04
    uint8_t                   pad_1c[4];
    uint32_t*                 m_20;   // wait label
};
class Unk_NgenWindCmd
{
public:
    virtual void vf_00(void** ppCompute);
    Unk_NgenWind* m_08;
    int32_t       m_10;   // the sub-mesh's m_04 (vertex count of the dispatch)
    uint8_t       pad_14[4];
    uint32_t      m_18;   // done label
    uint8_t       pad_1c[4];
    uint32_t*     m_20;   // wait label
};

// Page table of corelib/containers/page-table.h (inlined Allocate, assert line 0x2d [N]):
// 16 pages of 0x800 entries.  The command table holds 16-byte entries (sort key, command); the
// sub-mesh table holds sub-mesh pointers.  file-local views [V 0xb77121..0xb771be, 0xb77919..].
struct Unk_NgenCmdEntry
{
    uint32_t m_key;   // bits 24.. labels flag; bits 16..23 kind (0 blend, 1 skin, 2 normals, 3 wind);
                      // bits 0..7 skinning mode
    uint8_t  pad_04[4];
    void*    m_cmd;
};
template <typename T> struct Unk_NgenPageTable
{
    uint32_t m_allocCtx;
    uint8_t  pad_04[4];
    uint64_t m_count;
    int32_t  m_pageCount[16];
    T*       m_pages[16];

    __attribute__((always_inline)) T* Allocate()   // inlined in every caller [V]
    {
        const uint64_t currPage = m_count >> 11;
        RECON_ASSERT(currPage < 16, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate",
                     0x2d);
        if (!m_pages[currPage]) {
            Unk_AllocContext ctx;
            ctx.field_00 = m_allocCtx;
            m_pages[currPage] = (T*)operator new[](0x800 * sizeof(T), &ctx, 0x10);
            m_pageCount[currPage] = 0;
        }
        m_count++;
        return &m_pages[currPage][m_pageCount[currPage]++];
    }
};
typedef Unk_NgenPageTable<Unk_NgenCmdEntry> Unk_NgenCmdTable;
typedef Unk_NgenPageTable<Unk_NgenSubMesh*> Unk_NgenSubMeshTable;

// @func 0x00b77080
// Queue the blend-shape command of a sub-mesh (blend shapes present and the +0x10 buffer valid):
// discard the result memory, build the command (weights, blend shapes) and add it with key
// useLabels << 24.  Returns its done label, NULL when nothing was queued.  Caller: sub_0b776c0.
uint32_t* sub_0b77080(Unk_NgenSubMesh* pSub, Unk_NgenCmdTable* pTable, const Unk_NgenBlendWeights* pWeights,
                      uint32_t useLabels)
{
    if (pSub->m_260 == NULL || pSub->m_10.m_pMemory == NULL || pSub->m_10.m_view.m_00 == 0)
        return NULL;
    sub_0b43870(&pSub->m_260->m_30.m_pMemory);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_NgenBlendCmd* pCmd = new (&ctx, 0x10) Unk_NgenBlendCmd;
    pCmd->m_08 = pWeights;
    pCmd->m_10 = pSub->m_260;
    pCmd->m_18 = 0;
    pCmd->m_1c = 0xadeafdad;
    Unk_NgenCmdEntry* pEntry = pTable->Allocate();
    pEntry->m_key = useLabels << 24;
    pEntry->m_cmd = pCmd;
    return &pCmd->m_18;
}

// @func 0x00b771e0
// Name: AddSkinningDeformer [string-evidence: assert function name, line 0x11e0].  Queue the
// skinning command of a sub-mesh (valid +0x10 buffer, skinning model, deformer, deformers
// enabled): assert the model's base mode, discard the result memory, build the command (views
// hA / hB / hC, wait label, labels to clear) and add it with key useLabels << 24 | 1 << 16 |
// mode, where mode = (m_54 << 4) + (base mode & ~8 | 8 when g_1a75a14 is set and the model has
// fewer than g_15383c0 vertices), truncated to a byte.  Returns its done label, or pWaitLabel
// when nothing was queued.  Caller: sub_0b776c0.
uint32_t* AddSkinningDeformer(Unk_NgenSubMesh* pSub, Unk_NgenCmdTable* pTable, uint64_t hA, uint64_t hB,
                              uint64_t hC, uint32_t* pWaitLabel, uint32_t useLabels, uint64_t* pLabels,
                              int32_t numLabels)
{
    if (pSub->m_10.m_pMemory == NULL || pSub->m_10.m_view.m_00 == 0 || pSub->m_28 == NULL ||
        pSub->m_270 == NULL || !pSub->m_256)
        return pWaitLabel;
    RECON_ASSERT(pSub->m_28->m_baseMode < 16, "m_pSkinningModel->m_baseMode < Skinning::kNumModes", MESH_FILE,
                 "AddSkinningDeformer", 0x11e0);
    sub_0b43870(&pSub->m_270->m_00.m_pMemory);
    const Unk_NgenSkinningModel* pModel = pSub->m_28;
    const uint32_t shift = pModel->m_54;
    const uint32_t base = pModel->m_baseMode & 0xf7;
    const bool small = g_1a75a14 ? pModel->m_04 < g_15383c0 : false;
    const uint32_t mode = (shift << 4) + ((uint32_t)small << 3 | base);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_NgenSkinCmd* pCmd = new (&ctx, 0x10) Unk_NgenSkinCmd;
    // UNRESOLVED: +0x10..+0x1f are also cleared with one 16-byte store before being written.
    pCmd->m_08 = pSub;
    pCmd->m_10 = hA;
    pCmd->m_18 = hB;
    pCmd->m_20 = hC;
    pCmd->m_28 = 0;
    pCmd->m_30 = pWaitLabel;
    pCmd->m_40 = numLabels;
    pCmd->m_38 = pLabels;
    Unk_NgenCmdEntry* pEntry = pTable->Allocate();
    pEntry->m_key = (useLabels << 24) + (uint8_t)mode + 0x10000;
    pEntry->m_cmd = pCmd;
    return &pCmd->m_28;
}

// @func 0x00b77410
// Queue the recompute-normals command of a sub-mesh (deformer and skinning present): discard
// both result buffers, build the command and add it with key useLabels << 24 | 2 << 16.  Returns
// its done label, or pWaitLabel when nothing was queued.  Caller: sub_0b776c0.
uint32_t* sub_0b77410(Unk_NgenSubMesh* pSub, Unk_NgenCmdTable* pTable, uint32_t* pWaitLabel, uint32_t useLabels)
{
    Unk_NgenRecomputeNormals* pRn = pSub->m_278;
    if (pRn == NULL || pSub->m_270 == NULL)
        return pWaitLabel;
    sub_0b43870(&pRn->m_50.m_pMemory);
    sub_0b43870(&pRn->m_70.m_pMemory);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_NgenRecomputeNormalsCmd* pCmd = new (&ctx, 0x10) Unk_NgenRecomputeNormalsCmd;
    pCmd->m_08 = pSub->m_278;
    pCmd->m_10 = 0;
    pCmd->m_20 = pWaitLabel;
    pCmd->m_18 = (uint32_t)pSub->m_04;
    Unk_NgenCmdEntry* pEntry = pTable->Allocate();
    pEntry->m_key = (useLabels << 24) | 0x20000;
    pEntry->m_cmd = pCmd;
    return &pCmd->m_10;
}

// @func 0x00b77570
// Queue the wind command of a sub-mesh (deformer and skinning present): discard the result
// buffer, build the command and add it with key useLabels << 24 | 3 << 16.  Returns its done
// label, or pWaitLabel when nothing was queued.  Caller: sub_0b776c0.
uint32_t* sub_0b77570(Unk_NgenSubMesh* pSub, Unk_NgenCmdTable* pTable, uint32_t* pWaitLabel, uint32_t useLabels)
{
    if (pSub->m_280 == NULL || pSub->m_270 == NULL)
        return pWaitLabel;
    sub_0b43870(&pSub->m_280->m_20.m_pMemory);
    Unk_AllocContext ctx;
    ctx.field_00 = 0x32;
    Unk_NgenWindCmd* pCmd = new (&ctx, 0x10) Unk_NgenWindCmd;
    pCmd->m_08 = pSub->m_280;
    pCmd->m_20 = pWaitLabel;
    pCmd->m_18 = 0;
    pCmd->m_10 = pSub->m_04;
    Unk_NgenCmdEntry* pEntry = pTable->Allocate();
    pEntry->m_key = (useLabels << 24) | 0x30000;
    pEntry->m_cmd = pCmd;
    return &pCmd->m_18;
}

// Words of the mesh object read only here (inside Unk_NgenMeshPrimary::pad_120, render.h):
// +0x130 labels cleared before skinning, +0x138 their count.  INFERRED types.
static inline uint64_t* Unk_MeshLabels(const Unk_NgenMesh* mesh)
{
    return *(uint64_t* const*)((const uint8_t*)mesh + 0x130);
}
static inline int32_t Unk_MeshNumLabels(const Unk_NgenMesh* mesh)
{
    return *(const int32_t*)((const uint8_t*)mesh + 0x138);
}

// @func 0x00b776c0
// Queue the deformer commands of every sub-mesh of a mesh object that has blend weights, bone
// buffers or arrays: upload the blend weights and queue the blend command, then (with bone
// buffers) skinning, recompute normals and wind, each waiting on the previous label.  The last
// label goes to the sub-mesh's +0x288 (waited on by sub_0b752a0) and the sub-mesh is appended to
// pSubMeshes.  Callers: sub_0ab2170, sub_0b55bc0.
void sub_0b776c0(Unk_NgenMesh* mesh, void* pSubMeshes, void* pCmds)
{
    Unk_NgenSubMeshTable* pSubTable = (Unk_NgenSubMeshTable*)pSubMeshes;
    Unk_NgenCmdTable* pCmdTable = (Unk_NgenCmdTable*)pCmds;
    if (mesh->m_e0 == NULL && mesh->m_e8 == NULL && mesh->m_d8 == NULL)
        return;
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        uint32_t useLabels = 0;
        if (mesh->m_e8)
            useLabels = Unk_MeshLabels(mesh) && Unk_MeshNumLabels(mesh) != 0;
        uint32_t* pLabel = NULL;
        if (mesh->m_e0) {
            Unk_UploadBlendWeights(mesh->m_e0);
            pLabel = sub_0b77080(&mesh->m_158[i], pCmdTable, mesh->m_e0, useLabels);
        }
        if (const Unk_NgenMeshE8* pBones = mesh->m_e8) {
            const uint64_t hA = pBones->m_00.m_view.m_00;
            const uint64_t hB = pBones->m_40 ? pBones->m_10.m_view.m_00 : hA;
            pLabel = AddSkinningDeformer(&mesh->m_158[i], pCmdTable, hA, hB, pBones->m_20.m_view.m_00, pLabel,
                                         useLabels, Unk_MeshLabels(mesh), Unk_MeshNumLabels(mesh));
            pLabel = sub_0b77410(&mesh->m_158[i], pCmdTable, pLabel, useLabels);
            pLabel = sub_0b77570(&mesh->m_158[i], pCmdTable, pLabel, useLabels);
        }
        mesh->m_158[i].m_288 = pLabel;
        Unk_NgenSubMesh** pSlot = pSubTable->Allocate();
        if (pSlot)   // placement-new NULL test as compiled
            *pSlot = &mesh->m_158[i];
    }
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

// @func 0x00b782e0
// Debug: the bounding sphere of every sub-mesh (box +0x300 / +0x310 through the mesh rows
// +0x50; centre at the middle, radius half the diagonal) tested against render camera 0; the
// result is not used.  No callers in the image.
void sub_0b782e0(Unk_NgenMesh* mesh)
{
    const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        const __m128 r0 = UnkR_Load(mesh->m_50[0]);
        const __m128 r1 = UnkR_Load(mesh->m_50[1]);
        const __m128 r2 = UnkR_Load(mesh->m_50[2]);
        const __m128 r3 = UnkR_Load(mesh->m_50[3]);
        const __m128 mn = UnkR_Load(mesh->m_158[i].m_300);
        const __m128 mx = UnkR_Load(mesh->m_158[i].m_310);
        const __m128 a = _mm_add_ps(r3, _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat0(mn), r0),
                                                              _mm_mul_ps(UnkV_Splat1(mn), r1)),
                                                   _mm_mul_ps(UnkV_Splat2(mn), r2)));
        const __m128 b = _mm_add_ps(r3, _mm_add_ps(_mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(mx)),
                                                              _mm_mul_ps(UnkV_Splat1(mx), r1)),
                                                   _mm_mul_ps(UnkV_Splat2(mx), r2)));
        const __m128 half = _mm_set1_ps(0.5f);
        const __m128 d = _mm_sub_ps(b, a);
        const __m128 centre = _mm_add_ps(a, _mm_mul_ps(d, half));
        const __m128 radius = _mm_mul_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), half);
        Unk_Vec4f sphere;
        UnkR_Store(sphere, _mm_blend_ps(centre, radius, 8));
        sub_0aaa8a0(pCam, &sphere);
    }
}

// Debug settings reached through the fourth argument of 0xb78460 (+0xe8); owner not
// established (caller sub_0b5ce60, the 'MeshRayCaster'); file-local views.
struct Unk_NgenRayCastDebug
{
    uint8_t pad_000[0x3b7];
    bool    m_3b7;   // with m_3b8: compute the world box of the selected sub-meshes
    bool    m_3b8;
    uint8_t pad_3b9[3];
    int32_t m_3bc;   // < 0 or equal to the a11 argument
    int32_t m_3c0;   // sub-mesh filter, < 0 = all
    int32_t m_3c4;   // 0 any, 1 only a10 != -1, 2 only a10 == -1
};
struct Unk_NgenRayCastOwner { uint8_t pad_00[0xe8]; const Unk_NgenRayCastDebug* m_e8; };

// a x b with the yzx swizzle on both sides (vpermilps 9), w not cleared [V 0xb78569..0xb78597].
static inline __m128 Unk_MeshCross9(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
}

// INFERRED: an inlined affine inverse of rows r[0..3] (3x3 adjugate over the determinant, one
// Newton step on the reciprocal, translation -r3 * M^-1 with w = 1) [V 0xb78542..0xb78666].
static inline void Unk_MeshAffineInverse(const Unk_Vec4f* r, __m128 out[4])
{
    const __m128 r0 = UnkR_Load(r[0]);
    const __m128 r1 = UnkR_Load(r[1]);
    const __m128 r2 = UnkR_Load(r[2]);
    const __m128 c01 = Unk_MeshCross9(r0, r1);
    const __m128 c12 = Unk_MeshCross9(r1, r2);
    const __m128 c20 = Unk_MeshCross9(r2, r0);
    const __m128 inv = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(r2, c01)), _mm_setzero_ps(), 8);
    const __m128 lo = _mm_unpacklo_ps(c12, c20);
    const __m128 hi = _mm_unpackhi_ps(c12, c20);
    const __m128 col0 = _mm_shuffle_ps(lo, c01, 0x04);
    const __m128 col1 = _mm_shuffle_ps(lo, c01, 0x1e);
    const __m128 col2 = _mm_shuffle_ps(hi, c01, 0x24);
    const __m128 t = _mm_sub_ps(_mm_setzero_ps(), UnkR_Load(r[3]));
    const __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(t), col2),
                                 _mm_add_ps(_mm_mul_ps(UnkV_Splat0(t), col0), _mm_mul_ps(UnkV_Splat1(t), col1)));
    out[0] = _mm_mul_ps(col0, inv);
    out[1] = _mm_mul_ps(col1, inv);
    out[2] = _mm_mul_ps(col2, inv);
    out[3] = _mm_add_ps(_mm_mul_ps(tr, inv), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));   // 0x117fa70
}

// Constant block of the ray-cast pass (0x90 bytes from the mesh's +0xd0 allocator); file-local.
struct Unk_NgenRayCastCb
{
    Unk_Vec4f m_00[4];   // mesh rows (+0x50), w = 0 / 0 / 0 / 1
    Unk_Vec4f m_40[4];   // their affine inverse, same w
    int32_t   m_80;      // a9
    int32_t   m_84;      // a10
    int32_t   m_88;      // a11
    int32_t   m_8c;      // a8
};
// Per-sub-mesh constants (0x20 bytes from the sub-mesh's +0x2f0 allocator); file-local.
struct Unk_NgenRayCastSubCb
{
    int32_t  m_00;   // sub-mesh index
    uint32_t m_04;   // sub-mesh +0x2e8 | a12 << 16
    int32_t  m_08;   // triangle count
    uint32_t m_0c;   // stride of the slot 0 stream
    int32_t  m_10;   // offset of attribute slot 0
    uint32_t m_14;   // stride of the slot 1 stream
    int32_t  m_18;   // offset of attribute slot 1
    uint8_t  pad_1c[4];
};

static inline Unk_Vec4f Unk_MeshW(__m128 v, float w)
{
    Unk_Vec4f r;
    UnkR_Store(r, _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, w), v, 7));
    return r;
}

// @func 0x00b78460
// Ray-cast pass of a mesh (caller sub_0b5ce60): only for meshes with flag 8 at +0xc8 and a
// non-zero sub-mesh count (numSubs entries of pSubs, or all sub-meshes when pSubs is NULL).
// On pUploadCtx it fills the mesh constants (rows, their inverse, a8..a11) and, for each
// sub-mesh with flag 8 at +0x240, deformers enabled and attribute slots 0 and 1, its 0x20-byte
// constants; then on pCtx it sets compute shader g_1a75f30 +0x308, the mesh constants, pUav
// (counter 0 or -1 from a7) and pView and dispatches each selected sub-mesh (0xb74720).  The
// debug pass computes the world box of selected sub-meshes (sub_0c73f30) and discards it.
// Returns the number of dispatched sub-meshes.  The bool array comes from the scoped temp
// allocator and is not deleted (original).
int32_t sub_0b78460(Unk_NgenMesh* mesh, Unk_GfxContext* pCtx, Unk_GfxContext* pUploadCtx,
                    const Unk_NgenRayCastOwner* pOwner, void* pView, void* pUav, int32_t a7, int32_t a8,
                    int32_t a9, int32_t a10, int32_t a11, uint32_t a12, int32_t numSubs, const int32_t* pSubs)
{
    const int32_t count = pSubs ? numSubs : mesh->m_150;
    int32_t numDispatched = 0;
    if (count == 0 || (Unk_MeshAt<uint64_t>(mesh, 0xc8) & 8) == 0)
        return 0;

    const Unk_NgenRayCastDebug* pDebug = pOwner->m_e8;
    ScopedTempAllocator alloc("", 0, "");
    bool* pActive = new bool[count];

    sub_0b308e0(pUploadCtx);
    __m128 inv[4];
    Unk_MeshAffineInverse(mesh->m_50, inv);
    Unk_NgenRayCastCb* pCb = (Unk_NgenRayCastCb*)sub_0b436b0(&mesh->m_d0, sizeof(Unk_NgenRayCastCb), NULL);
    pCb->m_00[0] = Unk_MeshW(UnkR_Load(mesh->m_50[0]), 0.0f);
    pCb->m_00[1] = Unk_MeshW(UnkR_Load(mesh->m_50[1]), 0.0f);
    pCb->m_00[2] = Unk_MeshW(UnkR_Load(mesh->m_50[2]), 0.0f);
    pCb->m_00[3] = Unk_MeshW(UnkR_Load(mesh->m_50[3]), 1.0f);   // 0x117fa80
    pCb->m_40[0] = Unk_MeshW(inv[0], 0.0f);
    pCb->m_40[1] = Unk_MeshW(inv[1], 0.0f);
    pCb->m_40[2] = Unk_MeshW(inv[2], 0.0f);
    pCb->m_40[3] = Unk_MeshW(inv[3], 1.0f);
    pCb->m_80 = a9;
    pCb->m_84 = a10;
    pCb->m_88 = a11;
    pCb->m_8c = a8;
    sub_0b437d0(&mesh->m_d0, pUploadCtx, pCb, sizeof(Unk_NgenRayCastCb));

    for (int32_t i = 0; i < count; ++i) {
        const int32_t s = pSubs ? pSubs[i] : i;
        Unk_NgenSubMesh* pSub = &mesh->m_158[s];
        bool ok = false;
        if ((pSub->m_240 & 8) && pSub->m_256 && pSub->m_290[0].m_stream >= 0 && pSub->m_290[1].m_stream >= 0) {
            const int64_t s0 = pSub->m_290[0].m_stream;
            const int64_t s1 = pSub->m_290[1].m_stream;
            const Unk_VertexStream* pStreams = pSub->m_20;
            const int32_t numTris = pSub->m_00 / 3;
            Unk_NgenRayCastSubCb* pSubCb =
                (Unk_NgenRayCastSubCb*)sub_0b436b0(&pSub->m_2f0, sizeof(Unk_NgenRayCastSubCb), NULL);
            pSubCb->m_00 = s;
            pSubCb->m_04 = pSub->m_2e8 | (a12 << 16);
            pSubCb->m_08 = numTris;
            pSubCb->m_10 = pSub->m_290[0].m_offset;
            pSubCb->m_0c = pStreams[s0].m_stride;
            pSubCb->m_18 = pSub->m_290[1].m_offset;
            pSubCb->m_14 = pStreams[s1].m_stride;
            sub_0b437d0(&pSub->m_2f0, pUploadCtx, pSubCb, sizeof(Unk_NgenRayCastSubCb));
            ok = true;
        }
        pActive[i] = ok;
    }
    sub_0b308f0(pUploadCtx);

    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x308));
    void* cb = mesh->m_d0;
    sub_0b31df0(pCtx, 0, 1, &cb);
    void* uav = pUav;
    const int32_t counter = a7 != 0 ? -1 : 0;
    sub_0b322f0(pCtx, 0, 1, &uav, &counter);
    void* view = pView;
    sub_0b32210(pCtx, 0, 1, &view);
    for (int32_t i = 0; i < count; ++i) {
        if (pActive[i]) {
            sub_0b74720(&mesh->m_158[pSubs ? pSubs[i] : i], pCtx);
            ++numDispatched;
        }
    }

    if ((pDebug->m_3bc < 0 || pDebug->m_3bc == a11) &&
        (pDebug->m_3c4 == 0 || (a10 != -1 && pDebug->m_3c4 == 1) || (a10 == -1 && pDebug->m_3c4 == 2))) {
        for (int64_t i = 0; i < (int64_t)count; ++i) {
            if (!pActive[i] || !pDebug->m_3b7)
                continue;
            const int32_t s = pSubs ? pSubs[i] : (int32_t)i;
            const Unk_NgenSubMesh* pSub = &mesh->m_158[s];
            if (pDebug->m_3c0 >= 0 && (pSubs ? s != pDebug->m_3c0 : i != (int64_t)(uint32_t)pDebug->m_3c0))
                continue;
            if (!pDebug->m_3b8)
                continue;
            Unk_BgXformBox box;
            box.m_min = pSub->m_300;
            box.m_max = pSub->m_310;
            box.m_rows[0] = mesh->m_50[0];
            box.m_rows[1] = mesh->m_50[1];
            box.m_rows[2] = mesh->m_50[2];
            box.m_rows[3] = mesh->m_50[3];
            // UNRESOLVED: the returned box is not used (a debug draw compiled out?) [V 0xb78b63].
            sub_0c73f30(&box);
        }
    }
    return numDispatched;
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

// Draw-view matrices read by Unk_NgenMesh::vf_10 (its second argument); file-local view.
// INFERRED: the render camera's projection (+0x80) and a second matrix at +0x100.
struct Unk_NgenMeshDrawView
{
    uint8_t   pad_000[0x80];
    Unk_Mat44 m_080;
    uint8_t   pad_0c0[0x40];
    Unk_Mat44 m_100;
};
// Data block 3 of the mesh constant buffers [V 0xb79244..0xb7928c]: the LUT scale / bias, then
// view(+0x100) * W^T, view(+0x80) * W^T, W^T and the camera-relative Wc^T; file-local view.
struct Unk_NgenMeshFrameMats
{
    Unk_LutScaleBias m_lut;     // +0x00
    uint8_t          pad_28[8];
    Unk_Mat44        m_30;      // +0x30
    Unk_Mat44        m_70;      // +0x70
    Unk_Mat44        m_b0;      // +0xb0 W^T
    Unk_Mat44        m_f0;      // +0xf0 Wc^T
};
// Data block 4 [V 0xb793ea, 0xb795a0..0xb795ef]: only +0x0c..+0x1f are written; file-local view.
struct Unk_NgenMeshBlock4
{
    float    m_00[3];   // never written (UNRESOLVED, as in the image)
    float    m_0c;      // 1.0, then per sub-mesh 1.0 when sub-mesh +0x255 is set
    float    m_10;      // 9.0 (rows from 9) or 0
    float    m_14;      // packed record count of the mesh arrays (+0x68 or +0x64)
    uint64_t m_18;      // 0
};

// row * T, summed as ((x * T0 + y * T1) + z * T2) + w * T3 [V 0xb7902c..0xb79069].
static inline __m128 Mesh_RowTimes(__m128 a, const __m128* t)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a, a, 0x00), t[0]), _mm_mul_ps(_mm_shuffle_ps(a, a, 0x55), t[1]));
    r = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a, a, 0xaa), t[2]), r);
    return _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(a, a, 0xff), t[3]), r);
}
static inline __m128 Mesh_LoadRow(const Unk_Mat44& m, int32_t i) { return _mm_loadu_ps((const float*)&m.row[i]); }
static inline void Mesh_StoreRow(Unk_Mat44& m, int32_t i, __m128 v) { _mm_storeu_ps((float*)&m.row[i], v); }
static inline void Mesh_Transpose(__m128* r)
{
    _MM_TRANSPOSE4_PS(r[0], r[1], r[2], r[3]);
}

// @func 0x00b78e50 sym=_ZN12Unk_NgenMesh5vf_10EP14Unk_GfxContextPKvb
// @func 0x00b79830 sym=_ZThn320_N12Unk_NgenMesh5vf_10EP14Unk_GfxContextPKvb
// Per-frame constants of a mesh object (vtable 0x14f1e50 slot +0x10; the secondary-base thunk
// 0xb79830 adjusts this by -0x140).  render-1.  Skipped when this frame's update was done and
// onlyDirty is set.  Builds W (transform rows +0x50.., w column 0 0 0 1) and the camera-relative
// Wc (row 3 minus the camera position of the frame's render camera), fills data block 3
// (Unk_NgenMeshFrameMats, LUT of the name id at +0xb8), block 1 (the +0x118 0x330-byte block, or a
// stack copy of g_1a79d60: its first two floats, the LUT scale / bias at +0x50 / +0x60 and the
// fade terms of the +0xf8 record at +0x290, inlined sub_0b71420), block 4 and block 5 (+0x1e8),
// and rebuilds the two mesh pools (+0x160 with onlyDirty, +0x1a0 always) and every drawable
// sub-mesh's pool (+0x340) and material.  The sub-mesh block 4 uses the arrays' +0x68 count with
// m_10 = 9 when the first sub-mesh's material is a 'fabric-shader' and its source mesh name
// contains 'hero-trailer' but not 'hero-trailer-head' (substring searches inlined); otherwise the
// +0x64 count.  Records the frame number at +0x1e0.
void Unk_NgenMesh::vf_10(Unk_GfxContext* pCtx, const void* pView, bool onlyDirty)
{
    const uint64_t frame = *(const uint64_t*)sub_09b1f00();
    if (frame == Unk_MeshAt<uint64_t>(this, 0x1e0) && onlyDirty)
        return;

    const Unk_RenderCamera* pCam = *(const Unk_RenderCamera* const*)(sub_09b1f00() + 0xd8);
    const Unk_NgenMeshDrawView* pDv = (const Unk_NgenMeshDrawView*)pView;
    const __m128 e0 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    const __m128 e1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    const __m128 e2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 e3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 zero = _mm_setzero_ps();
    const __m128 camOfs = _mm_blend_ps(_mm_sub_ps(zero, UnkR_Load(pCam->m_230)), e3, 8);

    __m128 w[4], wc[4];
    for (int32_t i = 0; i < 4; ++i) {
        const __m128 r = UnkR_Load(m_50[i]);
        // r.x * e0 + r.y * e1 + r.z * e2: the xyz part with w 0 [V 0xb78efc..0xb78f94].
        __m128 xyz = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(r, r, 0x00), e0), _mm_mul_ps(_mm_shuffle_ps(r, r, 0x55), e1));
        xyz = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(r, r, 0xaa), e2), xyz);
        if (i < 3) {
            w[i] = _mm_blend_ps(r, zero, 8);
            wc[i] = _mm_blend_ps(xyz, zero, 8);
        } else {
            w[i] = _mm_blend_ps(r, e3, 8);
            wc[i] = _mm_blend_ps(_mm_add_ps(camOfs, xyz), e3, 8);
        }
    }
    Mesh_Transpose(w);
    Mesh_Transpose(wc);

    Unk_NgenMeshFrameMats mats;
    for (int32_t i = 0; i < 4; ++i)
        Mesh_StoreRow(mats.m_30, i, Mesh_RowTimes(Mesh_LoadRow(pDv->m_100, i), w));
    mats.m_lut.m_view = NULL;
    for (int32_t i = 0; i < 4; ++i)
        Mesh_StoreRow(mats.m_70, i, Mesh_RowTimes(Mesh_LoadRow(pDv->m_080, i), w));
    for (int32_t i = 0; i < 4; ++i) {
        Mesh_StoreRow(mats.m_b0, i, w[i]);
        Mesh_StoreRow(mats.m_f0, i, wc[i]);
    }
    sub_0ab2f00(&mats.m_lut, Unk_MeshAt<uint32_t>(this, 0xb8));

    uint8_t localBlock[0x330];
    uint8_t* pBlock = (uint8_t*)m_118;
    if (pBlock == NULL) {
        memcpy(localBlock, &g_1a79d60, 0x330);
        pBlock = localBlock;
    }
    ((float*)pBlock)[0] = -0.0002f;   // 0xb951b717
    ((float*)pBlock)[1] = 1.0f;
    memcpy(pBlock + 0x50, &mats.m_lut.m_scale, 0x10);
    memcpy(pBlock + 0x60, &mats.m_lut.m_bias, 0x10);
    if (m_f8 != NULL) {
        const Unk_NgenFadeScaleBias sb = sub_0b71420((const Unk_NgenFade*)m_f8);   // same record
        memcpy(pBlock + 0x290, &sb, sizeof(sb));
    }

    Unk_NgenMeshBlock4 block4;
    block4.m_0c = 1.0f;
    // Block 3 is the matrices from +0x30 on (lea rcx,[rsp+0x3e0] at 0xb793f2, the LUT being at
    // rsp+0x3b0), not the start of the frame struct.
    const void* blocks[7] = { NULL, pBlock, NULL, &mats.m_30, &block4, Unk_MeshAt<void*>(this, 0x1e8), NULL };
    sub_0b63030((uint8_t*)&m_160, pCtx, NULL, blocks, onlyDirty);
    sub_0b63030((uint8_t*)&m_1a0, pCtx, NULL, blocks, false);

    bool fabric = false;
    bool heroHead = false;
    bool hero = false;
    if (m_d8 != NULL && m_150 > 0 && !((const uint8_t*)&g_1524a70)[0xd8]) {
        const Unk_NgenSubMesh* pSub = &m_158[0];
        if (pSub->m_10.m_pMemory != NULL && pSub->m_38 != NULL && pSub->m_10.m_view.m_00 != 0) {
            const char* name = pSub->m_320 ? pSub->m_320->m_08 : "";
            const char* shader = (const char*)sub_0b6bdd0(pSub->m_38);
            if (name != NULL && name[0] != '\0') {
                hero = strstr(name, "hero-trailer") != NULL;
                heroHead = strstr(name, "hero-trailer-head") != NULL;
            }
            fabric = shader != NULL && shader[0] != '\0' && strstr(shader, "fabric-shader") != NULL;
        }
    }

    const bool rowsFrom9 = fabric && !heroHead && hero;
    for (uint32_t i = 0; i < (uint32_t)m_150; ++i) {
        Unk_NgenSubMesh* pSub = &m_158[i];
        if (pSub->m_10.m_pMemory == NULL || pSub->m_38 == NULL || pSub->m_10.m_view.m_00 == 0)
            continue;
        block4.m_0c = pSub->m_255 ? 1.0f : 0.0f;
        if (m_d8 != NULL) {
            block4.m_10 = rowsFrom9 ? 9.0f : 0.0f;
            block4.m_14 = (float)(int32_t)(rowsFrom9 ? m_d8->m_68 : m_d8->m_64);
        } else {
            block4.m_10 = 0.0f;
            block4.m_14 = 0.0f;
        }
        block4.m_18 = 0;
        sub_0b63030((uint8_t*)&pSub->m_340, pCtx, NULL, blocks, onlyDirty);
        sub_0b6bea0(pSub->m_38, pCtx, true);
    }
    Unk_MeshAt<uint64_t>(this, 0x1e0) = frame;
}

// @func 0x00b79840
// Four-component dot product, in every lane.  No callers in the image (inlined into 0xb79850).
__m128 sub_0b79840(__m128 a, __m128 b)
{
    __m128 m = _mm_mul_ps(a, b);
    m = _mm_hadd_ps(m, m);
    return _mm_hadd_ps(m, m);
}

// Unk_NgenPlaneSet (planes tested by 0xb79850): unk/render.h (render-25; used by mesh-gpu-inst.cpp too).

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

// Page table of mesh draw interfaces (corelib/containers/page-table.h, inlined in 0xb79a20): 8 pages
// of 0x800 pointers [V 0xb7a55b..0xb7a5ec]; file-local view of the caller's second argument.
struct Unk_NgenMeshDrawPageTable
{
    uint32_t                m_allocCtx;
    uint8_t                 pad_04[4];
    uint64_t                m_count;
    int32_t                 m_pageCount[8];
    Unk_NgenMeshSecondary** m_pages[8];
};
// Debug switch read only by 0xb79a20 (nothing in the image writes it): with it set, the mesh
// frustum test is skipped and culled sub-meshes are still added.  INFERRED role.
static bool g_1a75a60;

// x + y + z of a vector, in the original's order: z + (x + y) [V 0xb79f2d..0xb79f3d].
static inline float Mesh_Sum3(__m128 v)
{
    const __m128 s = _mm_add_ps(v, _mm_permute_ps(v, 0x39));
    return _mm_cvtss_f32(_mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)), s));
}
// Square root of d2 (all lanes) with one Newton step on vrsqrtps; 0 below FLT_MIN.
static inline __m128 Mesh_Sqrt(__m128 d2)
{
    const __m128 half = _mm_set1_ps(0.5f);
    __m128 r = _mm_rsqrt_ps(d2);
    __m128 t = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), d2), _mm_set1_ps(-1.0f));
    t = _mm_sub_ps(_mm_setzero_ps(), t);
    r = _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, half), t));
    return _mm_and_ps(_mm_mul_ps(d2, r), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), d2));
}

// @func 0x00b79a20
// Add a mesh's sub-meshes to a draw list for one view / pass.  render-1.
//   Pass 0x17 needs bone buffers (+0xe8) unless g_181a770 +0x14a is set; pass 0x16 skips meshes
//   with them.  pVisBits (when given): bit +0xc4 + 1 + i must be set for sub-mesh i, and at least
//   one must be.  pPlanes (when given, unless g_1a75a60 or g_181a770 +0x74b): the mesh box (the
//   only sub-mesh's box when there is one) must not be behind a plane (sub_0b79850, inlined).
//   The LUT of name +0xb8 is looked up and its view stored in texture slot 4 of +0x120 (a fresh
//   zeroed 8-slot array in context 0x34 when the mesh has none).  The +0xf0 records mark which
//   sub-mesh groups are in range: each record with n > 1 thresholds gives n - 1 flags, set when
//   the squared camera distance d2 satisfies t[k] <= d2 < t[k + 1]; sub-mesh field +0x328 picks
//   the flag (-1: always).  Each remaining sub-mesh is box-tested again (several sub-meshes
//   only), its distance taken from its bounding sphere and, for views 3 and up, a level picked
//   from the +0xf8 ranges (scaled by g_181a770 +0x38c; +0x384 / +0x388 override when +0x380 is
//   set) before sub_0b74860 adds it.  When anything was added the mesh's draw interface (+0x140)
//   is appended to pMeshes.  Callers: sub_0ab33a0, sub_0b534b0, sub_0b55cd0, sub_0c16590.
// Original quirks kept: the LUT view is written into the mesh's own +0x120 array; the camera
// distance subtracts a centre whose w holds the radius (only x, y, z are summed, so it is
// harmless); a record with one threshold advances no flag.
void sub_0b79a20(Unk_NgenMesh* mesh, void* a1, void* a2, void* a3, void* a4, void* a5, int32_t a6, int32_t a7,
                 void* a8, void* a9)
{
    Unk_DrawItemTable* pList = (Unk_DrawItemTable*)a1;
    Unk_NgenMeshDrawPageTable* pMeshes = (Unk_NgenMeshDrawPageTable*)a2;
    Unk_CBufferPool* pPool6 = (Unk_CBufferPool*)a3;
    const uint8_t* pView = (const uint8_t*)a4;   // INFERRED: +0x240 is the camera position
    const Unk_NgenPlaneSet* pPlanes = (const Unk_NgenPlaneSet*)a5;
    const uint32_t bit = (uint32_t)a6;
    const int32_t pass = a7;
    const uint32_t* pVisBits = (const uint32_t*)a8;
    const Unk_NgenDrawState* pState = (const Unk_NgenDrawState*)a9;

    if (pass == 0x17) {
        if (mesh->m_e8 == NULL && !g_181a770[0x14a])
            return;
    } else if (pass == 0x16) {
        if (mesh->m_e8 != NULL)
            return;
    }
    if (pVisBits != NULL) {
        const int32_t count = mesh->m_150;
        if (count <= 0)
            return;
        const uint32_t first = Unk_MeshAt<uint32_t>(mesh, 0xc4) + 1;
        int32_t i = 0;
        for (; i < count; ++i) {
            const uint32_t b = first + i;
            if ((pVisBits[b >> 5] >> (b & 31)) & 1)
                break;
        }
        if (i == count)
            return;
    }
    if (pPlanes != NULL && (g_1a75a60 | g_181a770[0x74b]) == 0) {
        if (mesh->m_150 == 1) {
            if (!sub_0b79850(&mesh->m_158[0].m_300, &mesh->m_158[0].m_310, pPlanes, mesh->m_50))
                return;
        } else if (!sub_0b79850(&mesh->m_90, &mesh->m_a0, pPlanes, mesh->m_50)) {
            return;
        }
    }

    Unk_LutScaleBias lut;
    lut.m_view = NULL;
    sub_0ab2f00(&lut, Unk_MeshAt<uint32_t>(mesh, 0xb8));
    void** textures = Unk_MeshAt<void**>(mesh, 0x120);
    if (textures == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x34;
        textures = (void**)sub_0c81270(0x40, &ctx, 0x10);
        memset(textures, 0, 0x40);
    }
    textures[4] = lut.m_view;

    uint8_t inRange[0x1000];   // [0] = 1 for sub-meshes with +0x328 == -1
    inRange[0] = 1;
    if (const Unk_NgenMeshF0* pF0 = mesh->m_f0) {
        const uint32_t numRecs = pF0->m_00;
        if (numRecs != 0) {
            const __m128 zero = _mm_setzero_ps();
            const __m128 r0 = _mm_blend_ps(UnkR_Load(mesh->m_50[0]), zero, 8);
            const __m128 r1 = _mm_blend_ps(UnkR_Load(mesh->m_50[1]), zero, 8);
            const __m128 r2 = _mm_blend_ps(UnkR_Load(mesh->m_50[2]), zero, 8);
            const __m128 r3 = _mm_blend_ps(UnkR_Load(mesh->m_50[3]), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
            const __m128 cam = _mm_loadu_ps((const float*)(pView + 0x240));
            const float* pThresholds = pF0->m_10;
            uint32_t out = 0;
            for (uint32_t r = 0; r < numRecs; ++r) {
                const Unk_NgenMeshF0Rec& rec = pF0->m_08[r];
                const uint32_t n = rec.m_10;
                if (n == 1)
                    continue;
                const __m128 p = UnkR_Load(rec.m_00);
                __m128 w = _mm_add_ps(_mm_mul_ps(r0, _mm_permute_ps(p, 0x00)), _mm_mul_ps(r1, _mm_permute_ps(p, 0x55)));
                w = _mm_add_ps(_mm_mul_ps(r2, _mm_permute_ps(p, 0xaa)), w);
                w = _mm_add_ps(r3, w);
                const __m128 dv = _mm_sub_ps(cam, w);
                const float d2 = Mesh_Sum3(_mm_mul_ps(dv, dv));
                const float* t = pThresholds + rec.m_14;
                const uint32_t last = n - 1;   // 32-bit, as compiled
                uint64_t k = 0;
                do {
                    inRange[1 + (uint32_t)(out + k)] = d2 >= t[k] ? (t[k + 1] > d2) : 0;
                    ++k;
                } while (k < last);
                out += (uint32_t)k;
            }
        }
    }

    if (mesh->m_150 <= 0)
        return;
    const uint64_t countBefore = pList->m_count;
    uint32_t b = Unk_MeshAt<uint32_t>(mesh, 0xc4);
    for (int64_t i = 0; i < mesh->m_150; ++i) {
        ++b;
        if (pVisBits != NULL && !((pVisBits[b >> 5] >> (b & 31)) & 1))
            continue;
        Unk_NgenSubMesh* pSub = &mesh->m_158[i];
        if (!inRange[1 + (int32_t)pSub->m_328])
            continue;
        if (pPlanes != NULL && mesh->m_150 != 1 &&
            !sub_0b79850(&pSub->m_300, &pSub->m_310, pPlanes, mesh->m_50) && !g_1a75a60)
            continue;

        // Bounding sphere of the transformed box, then the distance from the camera to it.
        const __m128 mn = UnkR_Load(pSub->m_300);
        const __m128 mx = UnkR_Load(pSub->m_310);
        const __m128 r0 = UnkR_Load(mesh->m_50[0]);
        const __m128 r1 = UnkR_Load(mesh->m_50[1]);
        const __m128 r2 = UnkR_Load(mesh->m_50[2]);
        const __m128 r3 = UnkR_Load(mesh->m_50[3]);
        __m128 tmn = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(mn, 0x00), r0), _mm_mul_ps(_mm_permute_ps(mn, 0x55), r1));
        tmn = _mm_add_ps(r3, _mm_add_ps(_mm_mul_ps(_mm_permute_ps(mn, 0xaa), r2), tmn));
        __m128 tmx = _mm_add_ps(_mm_mul_ps(r0, _mm_permute_ps(mx, 0x00)), _mm_mul_ps(_mm_permute_ps(mx, 0x55), r1));
        tmx = _mm_add_ps(r3, _mm_add_ps(_mm_mul_ps(_mm_permute_ps(mx, 0xaa), r2), tmx));
        const __m128 half = _mm_set1_ps(0.5f);
        const __m128 ext = _mm_sub_ps(tmx, tmn);
        const __m128 radiusV = _mm_mul_ps(Mesh_Sqrt(_mm_set1_ps(Mesh_Sum3(_mm_mul_ps(ext, ext)))), half);
        const __m128 centre = _mm_blend_ps(_mm_mul_ps(_mm_add_ps(tmn, tmx), half), radiusV, 8);
        const float radius = _mm_cvtss_f32(_mm_permute_ps(radiusV, 0xe7));
        const __m128 dv = _mm_sub_ps(_mm_loadu_ps((const float*)(pView + 0x240)), centre);
        const float d = _mm_cvtss_f32(Mesh_Sqrt(_mm_set1_ps(Mesh_Sum3(_mm_mul_ps(dv, dv)))));
        const float nearD = d - radius > 0.0f ? d - radius : 0.0f;

        int32_t level = 0;
        const Unk_NgenMeshF8* pF8 = mesh->m_f8;
        if (bit >= 3 && pF8 != NULL && (pF8->m_01 || pF8->m_02 || pF8->m_03)) {
            const float farD = radius + d;
            const float scale = *(const float*)(g_181a770 + 0x38c);
            if (pF8->m_01) {
                const bool useDebug = g_181a770[0x380] != 0;
                const float lo = scale * (useDebug ? *(const float*)(g_181a770 + 0x384) : pF8->m_04);
                const float hi = scale * (useDebug ? *(const float*)(g_181a770 + 0x388) : pF8->m_08);
                if (hi > lo)
                    level = nearD > hi ? 2 : (farD > lo ? 1 : 0);
                else
                    level = nearD > hi ? 2 : 0;
            }
            if (pF8->m_02) {
                const float lo = pF8->m_0c * scale;
                const float hi = pF8->m_10 * scale;
                if (hi > lo) {
                    if (nearD > hi) {
                        if (level == 2)
                            continue;
                    } else {
                        level = 1;
                        if (!(farD > lo))
                            continue;
                    }
                } else {
                    if (level == 2)
                        continue;
                    if (hi > farD)
                        continue;
                }
            } else if (level == 2) {
                continue;
            }
        }
        // Unk_ConstBuffer40 (render.h) is an Unk_CBufferPool: the same constructor 0xb62020.
        sub_0b74860(pSub, pList, bit, pass, (Unk_CBufferPool*)&mesh->m_160, (Unk_CBufferPool*)&mesh->m_1a0, nearD,
                    pPool6, textures, NULL, pState, level, (mesh->m_b0 & 0x100) != 0);
    }
    if (pList->m_count == countBefore)
        return;
    const uint64_t page = pMeshes->m_count >> 11;
    RECON_ASSERT(pMeshes->m_count < 0x4000, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate",
                 0x2d);
    if (pMeshes->m_pages[page] == NULL) {
        Unk_AllocContext ctx;
        ctx.field_00 = pMeshes->m_allocCtx;
        pMeshes->m_pages[page] = (Unk_NgenMeshSecondary**)sub_0c812c0(0x4000, &ctx, 0x10);
        pMeshes->m_pageCount[page] = 0;
    }
    ++pMeshes->m_count;
    pMeshes->m_pages[page][pMeshes->m_pageCount[page]++] = static_cast<Unk_NgenMeshSecondary*>(mesh);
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

// Objects set up by the TU's static initialiser (0xb7a770): g_1a75928 (defined above with the
// draw path, sub_0b752a0) is cleared with a plain store (internal linkage) and the four
// profiling counters (Unk_CBufferCounter, render.h; 'Render', 'DrawCall', 'ApplyTech', 'VBf')
// with an atomic exchange.
Unk_CBufferCounter g_1a75a20;
Unk_CBufferCounter g_1a75a30;
Unk_CBufferCounter g_1a75a40;
Unk_CBufferCounter g_1a75a50;
// @func 0x00b7a770 sym=_GLOBAL__sub_I_mesh.cpp
// (The static initialiser generated for the objects above.)
