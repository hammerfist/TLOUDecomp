// Reconstruction of shared/src/ndlib/render/interface/fg-instance.cpp (TU 1293,
// 0xafae90..0xafd7cd, 34 functions) by render-24.
// Path from the TU's unique __FILE__ string (0x11728db, used by every assert of the TU).
//
// The foreground render instance (Unk_FgInstance, 0x3f0 bytes; class name 'FgInstance' from the
// assert text 'HasFlags(FgInstance::kHasPmInstanceParameters)').  The shared header declares it
// as an opaque byte array (unk/foreground.h, owner render-1), so this file reads it through the
// file-local overlay Unk_FgInstView below (proposal in docs/subsystems/ndlib-render.md: move the
// overlay into the header).  Layout [V offsets, roles I unless an assert names them]:
//   +0x000  Unk_FgMeshInstData m_data (0x170 bytes, the 'MeshInstanceData' [N])
//   +0x170  per-frame copies [4] ('pPerFrameInstanceData' [N]), indexed by frame & 3
//   +0x190  mesh data the instance was built from (Init's third argument)
//   +0x198  flags: 0x08 +0xe0 value set, 0x10 kHasPmInstanceParameters [N], 0x2000 set by Init
//   +0x19c  value of sub_0afca80
//   +0x1a0  embedded ngen mesh (Unk_NgenMesh, 0x1f0 bytes, vtable 0x14f1e50)
//   +0x390  constant-buffer pool (scope 6, 10 entries)
//   +0x3d0..+0x3e8  cleared by Init / Reset (+0x3d8 freed with operator delete[])
// GetMeshInstanceData (inlined everywhere, assert lines 0xaf and 0xbf = non-const and const
// versions) returns the per-frame copy inside a render-frame job, else m_data.
//
// Functions not reconstructed: none (34 of 34).  Function roles from the assert function strings
// (Init, ChangeMaterialByName x2, SetListenModeParams, GetListenModeParams, SetHighlight,
// AllocateShaderInstanceParams) are recorded in the database notes; only
// AllocateShaderInstanceParams carries its name in code (it was already named and declared).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"         // Unk_c6acc0_out, sub_0c6acc0, PushAllocator, PopAllocator, g_1524a70, g_1524d10
#include "unk/corelib-memory.h"  // sub_0c81070, sub_0c81090, sub_0c811e0, sub_0c81190, sub_0c7cfe0, sub_0c7e290
#include "unk/level.h"           // sub_0c81270
#include "unk/ndlib-util.h"      // sub_09b1f00, Unk_MaterialTable
#include "unk/anim-layer.h"      // Unk_AnimData::FindJointIndex
#include "unk/foreground.h"      // Unk_FgInstance, sub_0afb120, sub_0afb870
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/fg-instance.cpp";

// ---------------------------------------------------------------------------------------------
// File-local overlays (only this TU knows these layouts; see the header comment).
// ---------------------------------------------------------------------------------------------

// Shader instance parameters: 0x330 bytes, a copy of g_1a79d60 [V 0xafb6ca].
struct Unk_FgShaderParams
{
    uint8_t   pad_000[0x10];
    Unk_Vec4f m_highlight[3];  // +0x010 SetHighlight's three vectors [V 0xafc4b3]
    Unk_Vec4f m_listenMode;    // +0x040 SetListenModeParams / GetListenModeParams [V]
    uint8_t   pad_050[0x30];
    uint32_t  m_080;           // +0x080 sub_0afca80 [V]
    uint8_t   pad_084[0x21c];
    Unk_Vec4f m_2a0[4];        // +0x2a0 4x4 float block (row 0..3, column 0..3) [V 0xafca35]
    uint8_t   pad_2e0[0x10];
    float     m_2f0[4];        // +0x2f0 slot weights, 1.0 when a slot is used [V 0xafc687]
    Unk_Vec4f m_300[4];        // +0x300 slot vectors; [3] lies past the 0x330-byte block (read by
                               //        sub_0afc6d0 only when m_2f0[3] > 0) [V 0xafc8aa]
};

// 0x40-byte block at instance data +0x130, copied as a whole [V 0xafcf5a].
struct Unk_FgBlock40
{
    uint64_t m[8];
};

// Material swap queued by the two ChangeMaterialByName variants; a pointer pair or an id pair
// (the high word of the first one selects the form in sub_0afd010) [V 0xafbb14, 0xafbc74].
union Unk_FgSwapKey
{
    const char* m_name;
    uint32_t    m_id[2];
};
struct Unk_FgMaterialSwap
{
    Unk_FgSwapKey m_from;   // +0x00 current material (sub-mesh side)
    Unk_FgSwapKey m_to;     // +0x08 replacement (bound-material side)
};

// 'MeshInstanceData' [N assert text 'pMeshInstData'], 0x170 bytes (memcpy size 0xafcef1).
struct Unk_FgMeshInstData
{
    Unk_FgMeshInstData()
    {
        for (int i = 0; i < 4; i++) {
            m_90.m[i] = 3.40282347e+38f;    // 0x1172840
            m_a0.m[i] = -3.40282347e+38f;   // 0x1172850
        }
        m_e0 = 0;
        m_e8 = NULL;
        m_subMeshVisible[0] = m_subMeshVisible[1] = m_subMeshVisible[2] = m_subMeshVisible[3] = 0;
    }

    uint32_t            m_dirty;                // +0x000 1, 2 swaps, 4 sub-mesh mask, 8, 0x10, 0x20, 0x40
    uint8_t             pad_004[0xc];
    Unk_Vec4f           m_10[4];                // +0x010 transform rows (sub_0b77e70)
    Unk_Vec4f           m_50[4];                // +0x050 probe joint transform (SetProbeJointTransform)
    Unk_Vec4f           m_90;                   // +0x090 bounding box min (sub_0b779f0)
    Unk_Vec4f           m_a0;                   // +0x0a0 bounding box max
    Unk_Vec4f           m_b0;                   // +0x0b0 bounding sphere (listen-mode.cpp)
    uint32_t            m_visMask;              // +0x0c0 (Unk_FgInstanceParams::m_visMask)
    uint32_t            m_c4;                   // +0x0c4
    uint32_t            m_c8;                   // +0x0c8
    uint32_t            m_cc;                   // +0x0cc
    uint32_t            m_d0;                   // +0x0d0
    uint32_t            m_d4;                   // +0x0d4
    uint32_t            m_numMaterialSwaps;     // +0x0d8 [N assert text]
    uint8_t             m_dc;                   // +0x0dc (listen-mode.cpp)
    uint8_t             m_dd;                   // +0x0dd (listen-mode.cpp)
    bool                m_de;                   // +0x0de
    bool                m_df;                   // +0x0df probe joint transform valid
    float               m_e0;                   // +0x0e0
    uint8_t             pad_0e4[4];
    void*               m_e8;                   // +0x0e8
    uint64_t            m_subMeshVisible[4];    // +0x0f0 one bit per sub-mesh (256)
    void*               m_110;                  // +0x110
    void*               m_118;                  // +0x118
    void*               m_120;                  // +0x120
    Unk_FgShaderParams* m_pShaderParams;        // +0x128
    struct Unk_FgBlock40* m_130;                // +0x130 0x40-byte block
    Unk_FgMaterialSwap* m_pMaterialSwaps;       // +0x138 kMaxMaterialSwaps (0x40) entries [N]
    uint32_t            m_140;                  // +0x140 morph weight count
    uint32_t            m_144;                  // +0x144 blend weight count
    float*              m_148;                  // +0x148 morph weights
    float*              m_150;                  // +0x150 blend weights
    uint64_t            m_158;                  // +0x158
    uint32_t            m_160;                  // +0x160
    uint8_t             pad_164[0xc];
};

// Mesh data passed to Init (stored at +0x190) [V 0xafb320..0xafb40a, 0xafb8fc].
struct Unk_FgMeshData
{
    Unk_GeoMeshSource*    m_00;    // +0x00 sub-mesh records (0x88 bytes, u16 at +0x58)
    uint8_t*              m_08;    // +0x08 (+0x08 passed to sub_0b76570)
    Unk_GeoMaterialGroup* m_10;    // +0x10 bound materials
    Unk_MaterialTable*    m_18;    // +0x18 material table (+0x28 passed to sub_0b76570)
    uint8_t               pad_20[8];
    const char*           m_28;    // +0x28 passed as sub_0b76570's name
};

// Sub-mesh of the ngen mesh (0x390 bytes; full type is file-local to mesh.cpp) [V].
struct Unk_FgSubMeshView
{
    uint8_t           pad_000[0x38];
    Unk_NgenMaterial* m_38;      // +0x038 material
    uint8_t           pad_040[0x216];
    bool              m_256;     // +0x256 enabled
    uint8_t           pad_257[0xc9];
    const uint8_t*    m_320;     // +0x320 record with the name at +0x08
    uint8_t           pad_328[0x68];
};

// Description passed by Init to sub_0b76570 (0xc0-byte stack object) [V 0xafb287..0xafb316].
struct Unk_FgMeshInitDesc
{
    uint8_t   pad_00[0x18];
    uint8_t   m_18;
    uint8_t   m_19;
    uint8_t   m_1a;
    uint8_t   pad_1b;
    uint8_t   m_1c;
    uint8_t   pad_1d[7];
    uint16_t  m_24;              // sub-mesh record +0x58 of the first sub-mesh
    uint8_t   pad_26[0x5a];
    Unk_Vec4f m_80[4];           // identity
};

struct Unk_FgInstView
{
    // Class-specific placement form, used by the constructor only.
    static void* operator new(size_t, void* p) { return p; }

    Unk_FgInstView() : m_3d8(NULL) {}

    Unk_FgMeshInstData  m_data;           // +0x000
    Unk_FgMeshInstData* m_perFrame[4];    // +0x170
    Unk_FgMeshData*     m_pMeshData;      // +0x190
    uint32_t            m_flags;          // +0x198
    uint32_t            m_19c;            // +0x19c
    Unk_NgenMesh        m_mesh;           // +0x1a0
    Unk_CBufferPool     m_pool;           // +0x390
    void*               m_3d0;            // +0x3d0
    void*               m_3d8;            // +0x3d8 freed with operator delete[]
    void*               m_3e0;            // +0x3e0
    uint8_t             pad_3e8[8];
};
static_assert(sizeof(Unk_FgMeshInstData) == 0x170, "Unk_FgMeshInstData");
static_assert(sizeof(Unk_FgInstView) == 0x3f0, "Unk_FgInstView");
static_assert(sizeof(Unk_FgSubMeshView) == 0x390, "Unk_FgSubMeshView");
static_assert(sizeof(Unk_FgMeshInitDesc) == 0xc0, "Unk_FgMeshInitDesc");

enum { kHasPmInstanceParameters = 0x10 };   // [N assert text]; value [V 0xafc216]
enum { kMaxMaterialSwaps = 0x40 };          // [N assert text]; value [V 0xafba7e]
enum { kMaxNumFgSubMeshInstances = 0x100 }; // [N assert text]; value [V 0xafb55c]

static inline Unk_FgInstView* View(Unk_FgInstance* p) { return (Unk_FgInstView*)p; }
static inline const Unk_FgInstView* View(const Unk_FgInstance* p) { return (const Unk_FgInstView*)p; }

// Byte offset inside the embedded mesh, for words the mesh header leaves as padding.
template <typename T>
static inline T* MeshAt(Unk_NgenMesh* m, size_t off) { return (T*)((uint8_t*)m + off); }

static inline Unk_FgSubMeshView* SubMeshes(Unk_FgInstView* v) { return (Unk_FgSubMeshView*)v->m_mesh.m_158; }

// ndjob::IsGameFrameJob() / IsRenderFrameJob(): job query bits 0x40 / 0x80 of +0x38 [N].
static inline bool IsGameFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && (info.field_38 & 0x40);
}
static inline bool IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// FgInstance::GetMeshInstanceData() [N], non-const version (assert line 0xaf).
static inline Unk_FgMeshInstData* GetMeshInstanceData(Unk_FgInstView* v)
{
    if (IsRenderFrameJob()) {
        Unk_FgMeshInstData* pPerFrameInstanceData = v->m_perFrame[*(const uint64_t*)sub_09b1f00() & 3];
        RECON_ASSERT(pPerFrameInstanceData, "pPerFrameInstanceData", s_file, "GetMeshInstanceData", 0xaf);
        return pPerFrameInstanceData;
    }
    return &v->m_data;
}
// Const version (assert line 0xbf).
static inline const Unk_FgMeshInstData* GetMeshInstanceDataConst(Unk_FgInstView* v)
{
    if (IsRenderFrameJob()) {
        const Unk_FgMeshInstData* pPerFrameInstanceData = v->m_perFrame[*(const uint64_t*)sub_09b1f00() & 3];
        RECON_ASSERT(pPerFrameInstanceData, "pPerFrameInstanceData", s_file, "GetMeshInstanceData", 0xbf);
        return pPerFrameInstanceData;
    }
    return &v->m_data;
}

// Mesh flag words +0x148 / +0x14c of the embedded mesh (instance +0x2e8 / +0x2ec): either one
// negative makes Init allocate the shader parameters [V 0xafb542, 0xafca9f].  Roles UNRESOLVED.
static inline bool NeedsShaderParams(Unk_FgInstView* v)
{
    return *MeshAt<int32_t>(&v->m_mesh, 0x148) < 0 || *MeshAt<int32_t>(&v->m_mesh, 0x14c) < 0;
}

// Pool that backs the material-swap arrays (set by sub_0afb870) [V 0xafb870].
Unk_AllocatorPool_14f47b0* g_181e660;

// @func 0x00afae90 sym=_ZL11sub_0afae90PcmPKcz
// @func 0x00afaf50 sym=_ZL11sub_0afaf50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0afae90, sub_0afaf50)

// @func 0x00afb070
// Constructor: the inline constructors of the instance data (+0x90/+0xa0 box set to
// +-FLT_MAX, +0xe0..+0x110 cleared), the embedded mesh and the pool; +0x3d8 cleared; then Reset.
Unk_FgInstance::Unk_FgInstance()
{
    new (this) Unk_FgInstView;
    sub_0afb120(this);
}

// @func 0x00afb120
// Reset: unregister the sub-mesh constant buffers from the pool, release the pool and the shader
// parameters, release the mesh, clear the mesh-data pointer and flags, free +0x3d8 (operator
// delete[] through the allocator context 8) and clear the per-frame copies.
void sub_0afb120(Unk_FgInstance* pInst)
{
    Unk_FgInstView* v = View(pInst);
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    sub_0b78d20(&v->m_mesh, &v->m_pool, 6);
    sub_0b621d0(&v->m_pool);
    if (v->m_data.m_pShaderParams) {
        ::operator delete(v->m_data.m_pShaderParams);
        v->m_data.m_pShaderParams = NULL;
    }
    sub_0b76f10(&v->m_mesh);
    v->m_3d0 = NULL;
    v->m_pMeshData = NULL;
    v->m_flags = 0;
    v->m_19c = 0;
    void** p3d8 = &v->m_3d8;
    if (*p3d8) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx8 = { 8 };
        sub_0c7e290(&ctx8);
        if (*p3d8)
            sub_0c81070(*p3d8);
    }
    v->m_perFrame[0] = v->m_perFrame[1] = v->m_perFrame[2] = v->m_perFrame[3] = NULL;
    p3d8[0] = NULL;   // m_3d8
    v->m_3e0 = NULL;
    PopAllocator();
}

// @func 0x00afb220
// FgInstance::Init [N assert function 'Init'].  Look up the prototype by name (sub_0afae20),
// build the mesh (sub_0b76570) with the joint 0x12249e7c of the anim data, register its
// constant buffers in a new scope-6 pool, clear the instance data (free the swap array), allocate
// the shader parameters when the mesh asks for them, and show every sub-mesh.
// INFERRED: the fourth argument is the prototype name (it is passed to sub_0afae20 as the
// '%s' of "Prototype '%s' does not exist"); the shared declaration types it uint64_t.
void sub_0afb220(Unk_FgInstance* pInst, Unk_AnimData* pAnimData, void* pMeshData, uint64_t prototypeId)
{
    Unk_FgInstView* v = View(pInst);
    Unk_FgMeshData* pData = (Unk_FgMeshData*)pMeshData;
    const uint8_t* pPrototypeDesc = (const uint8_t*)sub_0afae20(pMeshData, (const char*)prototypeId);
    RECON_ASSERT(pPrototypeDesc, "pPrototypeDesc", s_file, "Init", 0x24);

    Unk_FgMeshInitDesc desc;
    memset(&desc, 0, sizeof(desc));
    desc.m_18 = 1;
    desc.m_19 = 1;
    desc.m_1c = 1;
    desc.m_1a = 1;
    desc.m_80[0].m[0] = 1.0f;
    desc.m_80[1].m[1] = 1.0f;
    desc.m_80[2].m[2] = 1.0f;
    desc.m_80[3].m[3] = 1.0f;
    desc.m_24 = 0;

    Unk_GeoMeshSource* pSrc = pData->m_00;
    if (*(const int32_t*)(pPrototypeDesc + 4) > 0) {
        int32_t firstSubMeshIndex = *(const int32_t*)(*(const uint8_t* const*)(pPrototypeDesc + 0x18) + 8);
        RECON_ASSERT((uint32_t)firstSubMeshIndex < (uint32_t)pSrc->m_08, "firstSubMeshIndex < numSubMeshes",
                     s_file, "Init", 0x38);
        firstSubMeshIndex = *(const int32_t*)(*(const uint8_t* const*)(pPrototypeDesc + 0x18) + 8);
        desc.m_24 = *(const uint16_t*)((const uint8_t*)&pSrc->m_10[firstSubMeshIndex] + 0x58);
    }

    v->m_flags |= 0x2000;
    int16_t joint = pAnimData->FindJointIndex(0x12249e7c);
    if (joint <= -2)
        joint = -1;
    v->m_pMeshData = pData;
    uint16_t local58 = 0;

    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    sub_0b76570(&v->m_mesh, sub_0b3a610(), pData->m_28, (void*)pPrototypeDesc, (Unk_GeoInstRec*)&desc,
                (Unk_GeoInstSource*)pSrc, *(void* const*)(pData->m_08 + 8),
                *(void* const*)((const uint8_t*)pData->m_18 + 0x28), &local58, pAnimData, joint, 0, 0);
    sub_0b62040(&v->m_pool, 6, 10);
    sub_0b78c80(&v->m_mesh, sub_0b3a610(), &v->m_pool, 6, 7);
    PopAllocator();

    v->m_3d0 = NULL;
    v->m_3d8 = NULL;
    v->m_3e0 = NULL;
    if (v->m_data.m_pMaterialSwaps) {
        sub_0afb610(v->m_data.m_pMaterialSwaps);
        v->m_data.m_pMaterialSwaps = NULL;
    }
    memset(&v->m_data, 0, sizeof(v->m_data));
    v->m_data.m_visMask = 0xff;
    if (NeedsShaderParams(v))
        AllocateShaderInstanceParams(pInst);
    RECON_ASSERTF(v->m_mesh.m_150 <= kMaxNumFgSubMeshInstances,
                  "m_meshInstance.GetNumSubMeshInstances() <= kMaxNumFgSubMeshInstances", s_file, "Init", 0x75,
                  "Foreground with more than %d sub-meshes (it has %d), inform Christian or Pal-Kristian",
                  kMaxNumFgSubMeshInstances, v->m_mesh.m_150);
    v->m_data.m_subMeshVisible[3] = ~0ull;
    v->m_data.m_subMeshVisible[2] = ~0ull;
    v->m_data.m_subMeshVisible[1] = ~0ull;
    v->m_data.m_subMeshVisible[0] = ~0ull;
}

// @func 0x00afb610
// Free through the swap-array pool (slot +0x58).  No callers (inlined in Init).
void sub_0afb610(void* p)
{
    g_181e660->vf_58(p, "", 0, "");
}

// @func 0x00afb640
// Allocate the 0x330-byte shader instance parameters as a copy of g_1a79d60 (once; flag 0x10).
void AllocateShaderInstanceParams(Unk_FgInstance* pInst)
{
    Unk_FgInstView* v = View(pInst);
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "AllocateShaderInstanceParams", 0x1f4);
    if (v->m_flags & kHasPmInstanceParameters)
        return;
    Unk_AllocContext ctx = { 0x2f };
    PushAllocator(&ctx, "", 0, "");
    v->m_data.m_pShaderParams = (Unk_FgShaderParams*)sub_0c81090(0x330, 0x10);
    memcpy(v->m_data.m_pShaderParams, &g_1a79d60, 0x330);
    v->m_flags |= kHasPmInstanceParameters;
    PopAllocator();
}

// @func 0x00afb700
// Relocate: the pool, then the shader parameters (+0x128) and the 0x40-byte block (+0x130) when
// they lie in [lo, hi).
void sub_0afb700(Unk_FgInstance* pInst, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_FgInstView* v = View(pInst);
    sub_0b621b0(&v->m_pool, delta, (char*)lo, (char*)hi);
    char* q = (char*)v->m_data.m_pShaderParams;
    if (q < (char*)hi && q >= (char*)lo && q)
        v->m_data.m_pShaderParams = (Unk_FgShaderParams*)(q + delta);
    q = (char*)v->m_data.m_130;
    if (q < (char*)hi && q >= (char*)lo && q)
        v->m_data.m_130 = (Unk_FgBlock40*)(q + delta);
}

// @func 0x00afb770
// GetMeshInstanceData() (non-const, line 0xaf).
Unk_FgInstanceParams* sub_0afb770(Unk_FgInstance* pInst)
{
    return (Unk_FgInstanceParams*)GetMeshInstanceData(View(pInst));
}

// @func 0x00afb7f0
// GetMeshInstanceData() const (line 0xbf).
const uint8_t* sub_0afb7f0(Unk_FgInstance* pInst)
{
    return (const uint8_t*)GetMeshInstanceDataConst(View(pInst));
}

// @func 0x00afb870
// Register the pool used for the material-swap arrays.
void sub_0afb870(Unk_AllocatorPool_14f47b0* pPool)
{
    g_181e660 = pPool;
}

// @func 0x00afb880
// Allocate from the swap-array pool (slot +0x48, alignment 8).  No callers (inlined).
void* sub_0afb880(uint32_t size)
{
    return g_181e660->vf_48(size, 8, "", 0, "");
}

// @func 0x00afb8b0
// Material-table entry of a sub-mesh's material: GetSubMeshInstance (mesh.h), GetMaterialIndex
// (geo-group.h) and GetMaterial (material-table.h) inlined.  The second argument is not read.
Unk_MaterialTableEntry* sub_0afb8b0(Unk_FgInstance* pInst, void* pUnused, int32_t iSubMesh)
{
    (void)pUnused;
    Unk_FgInstView* v = View(pInst);
    RECON_ASSERT(iSubMesh < v->m_mesh.m_150, "iSubMesh < m_numSubMeshInstances", ".\\ndlib/render/ngen/mesh.h",
                 "GetSubMeshInstance", 0x4d1);
    Unk_GeoMaterialGroup* pGroup = v->m_pMeshData->m_10;
    Unk_MaterialTable* pTable = v->m_pMeshData->m_18;
    Unk_NgenMaterial* pMaterial = SubMeshes(v)[iSubMesh].m_38;
    RECON_ASSERT(pMaterial >= &pGroup->m_10[0] && pMaterial <= &pGroup->m_10[pGroup->m_00 - 1],
                 "pMaterial >= &m_aBoundMaterial[0] && pMaterial <= &m_aBoundMaterial[m_numMaterialInstances - 1]",
                 ".\\ndlib/render/ngen/geo-group.h", "GetMaterialIndex", 0x2d);
    uint32_t index = (uint32_t)(pMaterial - pGroup->m_10);
    RECON_ASSERT(index < pTable->count, "index < m_numMaterials", ".\\ndlib/render/interface/material-table.h",
                 "GetMaterial", 0xa6);
    return (Unk_MaterialTableEntry*)((uint8_t*)pTable->entries + (uint64_t)index * 0x28);
}

// Pool allocation of the swap array (inlined copy of sub_0afb880).
static inline Unk_FgMaterialSwap* AllocSwaps()
{
    return (Unk_FgMaterialSwap*)g_181e660->vf_48(kMaxMaterialSwaps * sizeof(Unk_FgMaterialSwap), 8, "", 0, "");
}

// @func 0x00afb9e0
// FgInstance::ChangeMaterialByName(const char*, const char*) [N assert function string]: queue a
// swap (applied by sub_0afd010).
void sub_0afb9e0(Unk_FgInstance* pInst, const char* from, const char* to)
{
    Unk_FgMeshInstData* pMeshInstData = GetMeshInstanceData(View(pInst));
    Unk_FgMaterialSwap* pSwaps = pMeshInstData->m_pMaterialSwaps;
    if (pSwaps) {
        RECON_ASSERT(pMeshInstData->m_numMaterialSwaps < kMaxMaterialSwaps,
                     "pMeshInstData->m_numMaterialSwaps < kMaxMaterialSwaps", s_file, "ChangeMaterialByName", 0xec);
        pSwaps = pMeshInstData->m_pMaterialSwaps;
    } else {
        pSwaps = AllocSwaps();
        pMeshInstData->m_pMaterialSwaps = pSwaps;
        pMeshInstData->m_numMaterialSwaps = 0;
    }
    uint32_t n = pMeshInstData->m_numMaterialSwaps;
    pSwaps[n].m_from.m_name = from;
    pSwaps[n].m_to.m_name = to;
    pMeshInstData->m_numMaterialSwaps = n + 1;
    pMeshInstData->m_dirty |= 2;
}

// @func 0x00afbb40
// FgInstance::ChangeMaterialByName(StringId, StringId) [N assert function string, line 0xfd]:
// the id form (high words zero).
void sub_0afbb40(Unk_FgInstance* pInst, uint32_t from, uint32_t to)
{
    Unk_FgMeshInstData* pMeshInstData = GetMeshInstanceData(View(pInst));
    Unk_FgMaterialSwap* pSwaps = pMeshInstData->m_pMaterialSwaps;
    if (pSwaps) {
        RECON_ASSERT(pMeshInstData->m_numMaterialSwaps < kMaxMaterialSwaps,
                     "pMeshInstData->m_numMaterialSwaps < kMaxMaterialSwaps", s_file, "ChangeMaterialByName", 0xfd);
        pSwaps = pMeshInstData->m_pMaterialSwaps;
    } else {
        pSwaps = AllocSwaps();
        pMeshInstData->m_pMaterialSwaps = pSwaps;
        pMeshInstData->m_numMaterialSwaps = 0;
    }
    uint32_t n = pMeshInstData->m_numMaterialSwaps;
    pSwaps[n].m_from.m_id[0] = from;
    pSwaps[n].m_from.m_id[1] = 0;
    pSwaps[n].m_to.m_id[0] = to;
    pSwaps[n].m_to.m_id[1] = 0;
    pMeshInstData->m_numMaterialSwaps = n + 1;
    pMeshInstData->m_dirty |= 2;
}

// @func 0x00afbcb0
// Fill the morph and blend weight arrays of the instance data from an anim source (sub_09f6b30
// per index).  Arrays are allocated with operator new[] in context 0x31 and are not freed here.
// Blend weights 0..4 are replaced by the debug overrides at g_1524d10 +0x54 when byte +0x52 is set.
void sub_0afbcb0(Unk_FgInstance* pInst, bool enable, void* pSource, void* pAnim)
{
    Unk_FgInstView* v = View(pInst);
    Unk_FgMeshInstData* d = GetMeshInstanceData(v);
    d->m_140 = 0;
    d->m_144 = 0;
    d->m_148 = NULL;
    d->m_150 = NULL;
    if (!pSource || !enable || !pAnim)
        return;

    const uint8_t* pArrays = (const uint8_t*)v->m_mesh.m_d8;
    if (pArrays) {
        uint32_t count = *(const uint32_t*)(pArrays + 0x60);
        if (*(void* const*)(pArrays + 0x48) && count) {
            Unk_AllocContext ctx = { 0x31 };
            float* w = (float*)sub_0c811e0((uint64_t)count * 4, &ctx);
            uint32_t n = 0;
            for (uint64_t i = 0; i < (n = *(const uint32_t*)(pArrays + 0x60)); i++)
                w[i] = sub_09f6b30(pAnim, (int32_t)i);
            d->m_140 = n;
            d->m_148 = w;
        } else if ((count = *(const uint32_t*)pArrays) != 0) {
            Unk_AllocContext ctx = { 0x31 };
            float* w = (float*)sub_0c811e0((uint64_t)count * 4, &ctx);
            uint32_t n = 0;
            for (uint64_t i = 0; i < (n = *(const uint32_t*)pArrays); i++) {
                int32_t idx = (*(int32_t* const*)(pArrays + 0x20))[i];
                w[i] = idx >= 0 ? sub_09f6b30(pAnim, idx) : 0.0f;
            }
            d->m_140 = n;
            d->m_148 = w;
        }
    }

    const uint8_t* pWeights = (const uint8_t*)v->m_mesh.m_e0;
    if (pWeights) {
        uint32_t count = *(const uint32_t*)pWeights;
        if (count) {
            Unk_AllocContext ctx = { 0x31 };
            float* w = (float*)sub_0c811e0((uint64_t)count * 4, &ctx);
            uint32_t n = count;
            for (uint64_t i = 0; i < n; i++) {
                int32_t idx = (*(int32_t* const*)(pWeights + 0x18))[i];
                if (idx >= 0) {
                    float f = sub_09f6b30(pAnim, idx);
                    if (idx <= 4 && g_1524d10[0x52])
                        f = ((const float*)(g_1524d10 + 0x54))[idx];
                    w[i] = f;
                    n = *(const uint32_t*)pWeights;
                } else {
                    w[i] = 0.0f;
                }
            }
            d->m_144 = n;
            d->m_150 = w;
        }
    }
}

// @func 0x00afbf50
// Set the pointer at +0xe8 of the instance data.
void sub_0afbf50(Unk_FgInstance* pInst, void* p)
{
    GetMeshInstanceData(View(pInst))->m_e8 = p;
}

// @func 0x00afbfe0
// Pointer at +0xe8 of the instance data.
void* sub_0afbfe0(Unk_FgInstance* pInst)
{
    return GetMeshInstanceDataConst(View(pInst))->m_e8;
}

// @func 0x00afc070
// Set flag 8 and the float at +0xe0 of the instance data.
void sub_0afc070(Unk_FgInstance* pInst, float value)
{
    Unk_FgInstView* v = View(pInst);
    v->m_flags |= 8;
    GetMeshInstanceData(v)->m_e0 = value;
}

// @func 0x00afc110
// The float at +0xe0 when flag 8 is set, else -1.
float sub_0afc110(Unk_FgInstance* pInst)
{
    Unk_FgInstView* v = View(pInst);
    if (!(v->m_flags & 8))
        return -1.0f;
    return GetMeshInstanceDataConst(v)->m_e0;
}

// @func 0x00afc1b0
// FgInstance::SetListenModeParams [N assert function string].
void sub_0afc1b0(Unk_FgInstance* pInst, const Unk_Vec4f* pParams)
{
    Unk_FgInstView* v = View(pInst);
    RECON_ASSERT(IsGameFrameJob(), "ndjob::IsGameFrameJob()", s_file, "SetListenModeParams", 0x174);
    RECON_ASSERT(v->m_flags & kHasPmInstanceParameters,
                 "HasFlags(FgInstance::kHasPmInstanceParameters) && \"Instance needs to have listen mode params allocated!\"",
                 s_file, "SetListenModeParams", 0x175);
    if (v->m_flags & kHasPmInstanceParameters) {
        Unk_FgMeshInstData* d = GetMeshInstanceData(v);
        d->m_pShaderParams->m_listenMode = *pParams;
        d->m_dirty |= 8;
    }
}

// @func 0x00afc2e0
// FgInstance::GetListenModeParams [N assert function string]: (1, 1, 0, 0) without parameters.
Unk_Vec4 sub_0afc2e0(Unk_FgInstance* pInst)
{
    Unk_FgInstView* v = View(pInst);
    if (v->m_flags & kHasPmInstanceParameters) {
        const Unk_FgMeshInstData* pMeshInstData = GetMeshInstanceDataConst(v);
        RECON_ASSERT(pMeshInstData, "pMeshInstData", s_file, "GetListenModeParams", 0x185);
        if (pMeshInstData && pMeshInstData->m_pShaderParams)
            return Unk_Vec4(_mm_loadu_ps(pMeshInstData->m_pShaderParams->m_listenMode.m));
    }
    return Unk_Vec4(_mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
}

// @func 0x00afc3d0
// FgInstance::SetHighlight [N assert function string]: three vectors into the shader parameters,
// dirty bit 0x10, then register the instance with g_180cbc0 (sub_0ae06b0, TU 1274).
void sub_0afc3d0(Unk_FgInstance* pInst, const Unk_Vec4f* pA, const Unk_Vec4f* pB, const Unk_Vec4f* pC,
                 uint32_t d)
{
    Unk_FgInstView* v = View(pInst);
    RECON_ASSERT(v->m_flags & kHasPmInstanceParameters,
                 "HasFlags(FgInstance::kHasPmInstanceParameters) && \"Instance needs to have instance params allocated!\"",
                 s_file, "SetHighlight", 0x190);
    Unk_FgMeshInstData* pData = GetMeshInstanceData(v);
    pData->m_pShaderParams->m_highlight[0] = *pA;
    pData->m_pShaderParams->m_highlight[1] = *pB;
    pData->m_pShaderParams->m_highlight[2] = *pC;
    pData->m_dirty |= 0x10;
    sub_0ae06b0(g_180cbc0, pInst, (void*)pA, d);
}

// @func 0x00afc500
// Put (a, b, c, d) into the first free slot of three (weight not > 0); weight 1, dirty bit 1.
// False without shader parameters or when all three slots are used.
bool sub_0afc500(Unk_FgInstance* pInst, float a, float b, float c, float d)
{
    Unk_FgInstView* v = View(pInst);
    if (!(v->m_flags & kHasPmInstanceParameters))
        return false;
    const Unk_FgShaderParams* p = GetMeshInstanceData(v)->m_pShaderParams;
    uint32_t slot = 0;
    if (p->m_2f0[0] > 0.0f) {
        slot = 1;
        if (p->m_2f0[1] > 0.0f) {
            slot = 2;
            if (p->m_2f0[2] > 0.0f)
                return false;
        }
    }
    Unk_FgMeshInstData* pData = GetMeshInstanceData(v);
    pData->m_pShaderParams->m_2f0[slot] = 1.0f;
    pData->m_pShaderParams->m_300[slot].m[0] = a;
    pData->m_pShaderParams->m_300[slot].m[1] = b;
    pData->m_pShaderParams->m_300[slot].m[2] = c;
    pData->m_pShaderParams->m_300[slot].m[3] = d;
    pData->m_dirty |= 1;
    return true;
}

// Squared distance from (x, y) to the point (-z/x, -w/y) of a slot vector.
static inline float SlotDistSq(const Unk_Vec4f& s, float x, float y)
{
    float dx = -s.m[2] / s.m[0] - x;
    float dy = -s.m[3] / s.m[1] - y;
    return dx * dx + dy * dy;
}

// @func 0x00afc6d0
// Smallest distance from (x, y) to the used slots (weights +0x2f0.. tested in order; the scan
// stops at the first unused one), or -1 without parameters / with slot 0 unused.
// Original quirk kept: slot 3 reads +0x330, past the 0x330-byte parameter block.
float sub_0afc6d0(Unk_FgInstance* pInst, float x, float y)
{
    Unk_FgInstView* v = View(pInst);
    float best = -1.0f;
    if (!(v->m_flags & kHasPmInstanceParameters))
        return best;
    const Unk_FgShaderParams* p = GetMeshInstanceData(v)->m_pShaderParams;
    if (!(p->m_2f0[0] > 0.0f))
        return best;
    best = SlotDistSq(p->m_300[0], x, y);
    if (p->m_2f0[1] > 0.0f) {
        float d1 = SlotDistSq(p->m_300[1], x, y);
        best = d1 < best ? d1 : best;
        if (p->m_2f0[2] > 0.0f) {
            float d2 = SlotDistSq(p->m_300[2], x, y);
            best = d2 < best ? d2 : best;
            if (p->m_2f0[3] > 0.0f) {
                float d3 = SlotDistSq(p->m_300[3], x, y);
                best = d3 < best ? d3 : best;
            }
        }
    }
    if (best > 0.0f)
        best = sqrtf(best);
    return best;
}

// @func 0x00afc910
// HasFlags(kHasPmInstanceParameters).
bool sub_0afc910(Unk_FgInstance* pInst)
{
    return (View(pInst)->m_flags & kHasPmInstanceParameters) != 0;
}

// @func 0x00afc920
// Address of shader-parameter +0x90, or NULL without parameters.  No callers.
void* sub_0afc920(Unk_FgInstance* pInst)
{
    Unk_FgInstView* v = View(pInst);
    if (!(v->m_flags & kHasPmInstanceParameters))
        return NULL;
    return (uint8_t*)GetMeshInstanceData(v)->m_pShaderParams + 0x90;
}

// @func 0x00afc9c0
// Element (row, col) of the 4x4 block at +0x2a0, or 0.
float sub_0afc9c0(Unk_FgInstance* pInst, uint32_t row, uint32_t col)
{
    Unk_FgInstView* v = View(pInst);
    if (row > 3 || col > 3)
        return 0.0f;
    if (!(v->m_flags & kHasPmInstanceParameters))
        return 0.0f;
    return GetMeshInstanceDataConst(v)->m_pShaderParams->m_2a0[(int32_t)row].m[col];
}

// @func 0x00afca80
// Store a value at +0x19c and, when the mesh flag words ask for shader parameters, at
// parameter +0x80 with dirty bit 0x20.
void sub_0afca80(Unk_FgInstance* pInst, uint32_t a)
{
    Unk_FgInstView* v = View(pInst);
    v->m_19c = a;
    if (NeedsShaderParams(v)) {
        GetMeshInstanceData(v)->m_pShaderParams->m_080 = a;
        GetMeshInstanceData(v)->m_dirty |= 0x20;
    }
}

// @func 0x00afcba0
// Set element (row, col) of the 4x4 block; dirty bit 1.
bool sub_0afcba0(Unk_FgInstance* pInst, uint32_t row, uint32_t col, float value)
{
    Unk_FgInstView* v = View(pInst);
    if (row > 3 || col > 3)
        return false;
    if (!(v->m_flags & kHasPmInstanceParameters))
        return false;
    GetMeshInstanceData(v)->m_pShaderParams->m_2a0[(int32_t)row].m[col] = value;
    GetMeshInstanceData(v)->m_dirty |= 1;
    return true;
}

// @func 0x00afccf0
// Copy row `row` of the 4x4 block to *pOut.
bool sub_0afccf0(Unk_FgInstance* pInst, Unk_Vec4f* pOut, uint32_t row)
{
    Unk_FgInstView* v = View(pInst);
    if (row > 3)
        return false;
    if (!(v->m_flags & kHasPmInstanceParameters))
        return false;
    *pOut = GetMeshInstanceDataConst(v)->m_pShaderParams->m_2a0[(int32_t)row];
    return true;
}

// @func 0x00afcdb0
// Set row `row` of the 4x4 block; dirty bit 1.
bool sub_0afcdb0(Unk_FgInstance* pInst, uint32_t row, const Unk_Vec4f* pValue)
{
    Unk_FgInstView* v = View(pInst);
    if (row > 3)
        return false;
    if (!(v->m_flags & kHasPmInstanceParameters))
        return false;
    GetMeshInstanceData(v)->m_pShaderParams->m_2a0[(int32_t)row] = *pValue;
    GetMeshInstanceData(v)->m_dirty |= 1;
    return true;
}

// @func 0x00afcee0
// Snapshot the instance data into pDst for the current frame (context 0x31 copies of the shader
// parameters, the 0x40-byte block and, when dirty bit 2 is set, the swap array), clear the
// instance's dirty bits and swap count, and publish pDst as the per-frame copy (frame & 3).
void sub_0afcee0(Unk_FgInstance* pInst, Unk_FgMeshInstData* pDst)
{
    Unk_FgInstView* v = View(pInst);
    memcpy(pDst, &v->m_data, sizeof(Unk_FgMeshInstData));
    if (v->m_data.m_pShaderParams) {
        Unk_AllocContext ctx = { 0x31 };
        pDst->m_pShaderParams = (Unk_FgShaderParams*)sub_0c81270(0x330, &ctx, 0x10);
        memcpy(pDst->m_pShaderParams, v->m_data.m_pShaderParams, 0x330);
    }
    if (v->m_data.m_130) {
        Unk_AllocContext ctx = { 0x31 };
        Unk_FgBlock40* p = (Unk_FgBlock40*)sub_0c81190(0x40, &ctx);
        *p = Unk_FgBlock40();
        pDst->m_130 = p;
        *p = *v->m_data.m_130;
    }
    if ((v->m_data.m_dirty & 2) && v->m_data.m_pMaterialSwaps) {
        Unk_AllocContext ctx = { 0x31 };
        pDst->m_pMaterialSwaps = (Unk_FgMaterialSwap*)sub_0c811e0((uint64_t)v->m_data.m_numMaterialSwaps * 16, &ctx);
        memcpy(pDst->m_pMaterialSwaps, v->m_data.m_pMaterialSwaps, (uint64_t)v->m_data.m_numMaterialSwaps * 16);
    }
    v->m_data.m_dirty = 0;
    v->m_data.m_numMaterialSwaps = 0;
    v->m_perFrame[*(const uint64_t*)sub_09b1f00() & 3] = pDst;
}

// strstr-style test inlined twice in sub_0afd010 (needle constant).
static inline bool NameContains(const char* s, const char* sub)
{
    for (; *s; s++) {
        if (*s != sub[0])
            continue;
        for (uint64_t i = 0;; i++) {
            if (!sub[i])
                return true;
            if (s[i] != sub[i])
                break;
        }
    }
    return false;
}

// ASCII lower case as inlined (A..Z only).
static inline uint8_t LowerAscii(uint8_t c)
{
    return (uint8_t)(c - 'A') < 26 ? (uint8_t)(c + 0x20) : c;
}

// Case-insensitive prefix test inlined twice in sub_0afd010: true when every character of `a`
// matches `b` (an empty `a` matches; `b` may be longer).
static inline bool NamePrefixEqualNoCase(const char* a, const char* b)
{
    for (; *a; a++, b++) {
        if (!*b)
            return false;
        if (LowerAscii((uint8_t)*a) != LowerAscii((uint8_t)*b))
            return false;
    }
    return true;
}

// @func 0x00afd010
// Apply a (per-frame) instance data to the embedded mesh before rendering: transforms, box,
// visibility bits, probe joint transform (SetProbeJointTransform, mesh.h line 0x41e), morph and
// blend weights, shader parameters with their dirty updates, sub-mesh enables (dirty bit 4) and
// the queued material swaps (dirty bit 2).
void sub_0afd010(Unk_FgInstance* pInst, const Unk_FgMeshInstData* d)
{
    Unk_FgInstView* v = View(pInst);
    Unk_NgenMesh* mesh = &v->m_mesh;
    sub_0b77e70(mesh, d->m_10);
    sub_0b76510(mesh, d->m_120);
    sub_0b764f0(mesh, d->m_110, d->m_d0, d->m_de);
    sub_0b76500(mesh, d->m_118);
    sub_0b779f0(mesh, &d->m_90);
    uint16_t* pMeshFlags = MeshAt<uint16_t>(mesh, 0xb0);
    *pMeshFlags = (uint16_t)((*pMeshFlags & 0xfff9) + (d->m_visMask & 3) * 2);
    *MeshAt<uint32_t>(mesh, 0xbc) = d->m_c4;
    *MeshAt<uint32_t>(mesh, 0xc0) = d->m_c8;
    if (mesh->m_e8)
        mesh->m_e8->m_54 = d->m_cc;
    // Mesh::SetProbeJointTransform (mesh.h): the assert does not stop the store.
    const Unk_Vec4f* pProbe = d->m_df ? d->m_50 : NULL;
    RECON_ASSERT(mesh->m_e8, "m_pJointData", ".\\ndlib/render/ngen/mesh.h", "SetProbeJointTransform", 0x41e);
    mesh->m_e8->m_38 = (uint64_t)(uintptr_t)pProbe;

    *MeshAt<void*>(mesh, 0x120) = d->m_130;
    *MeshAt<uint32_t>(mesh, 0x128) = d->m_d4;
    *MeshAt<uint64_t>(mesh, 0x130) = d->m_158;
    *MeshAt<uint32_t>(mesh, 0x138) = d->m_160;

    // 'hero-trailer' meshes other than 'hero-trailer-head' (name of sub-mesh 0's record).
    bool heroTrailer = false;
    if (mesh->m_150 > 0 && !((const uint8_t*)&g_1524a70)[0xd8]) {
        const uint8_t* pRec = SubMeshes(v)[0].m_320;
        const char* name = pRec ? *(const char* const*)(pRec + 8) : "";
        bool found = false, foundHead = false;
        if (name && *name) {
            found = NameContains(name, "hero-trailer");
            foundHead = NameContains(name, "hero-trailer-head");
        }
        heroTrailer = found && !foundHead;
    }

    uint32_t numMorph = d->m_140;
    float* pMorph = d->m_148;
    void* pParams90 = NULL;
    if (v->m_flags & kHasPmInstanceParameters)
        pParams90 = (uint8_t*)GetMeshInstanceData(v)->m_pShaderParams + 0x90;
    if (mesh->m_d8) {
        sub_0b720a0(mesh->m_d8, numMorph, pMorph, pParams90, heroTrailer);
        if (mesh->m_d8 && d->m_140 && d->m_148)
            GetMeshInstanceData(v)->m_dirty |= 0x40;
    }
    if (mesh->m_e0)
        sub_0b711b0(mesh->m_e0, d->m_144, d->m_150);

    if (d->m_pShaderParams) {
        mesh->m_118 = d->m_pShaderParams;
        if (d->m_dirty & 0x40)
            sub_0b77b60(mesh);
        if (d->m_dirty & 1)
            sub_0b77ba0(mesh);
        if (d->m_dirty & 8)
            sub_0b77bc0(mesh);
        if (d->m_dirty & 0x10)
            sub_0b77be0(mesh);
        if (d->m_dirty & 0x20)
            sub_0b77c00(mesh);
    } else {
        mesh->m_118 = NULL;
    }

    uint32_t dirty = d->m_dirty;
    if ((dirty & 4) && mesh->m_150) {
        uint32_t n = (uint32_t)mesh->m_150;
        Unk_FgSubMeshView* pSub = SubMeshes(v);
        for (uint64_t i = 0; (uint32_t)i < n; i++)
            pSub[(int32_t)i].m_256 = (d->m_subMeshVisible[i >> 6] >> (i & 63)) & 1;
    }

    if (!(dirty & 2) || !d->m_numMaterialSwaps)
        return;
    for (uint32_t s = 0; s < d->m_numMaterialSwaps; s++) {
        const Unk_FgMaterialSwap* pSwap = &d->m_pMaterialSwaps[s];
        Unk_GeoMaterialGroup* pGroup = v->m_pMeshData->m_10;
        if (pSwap->m_from.m_id[1] != 0) {
            // Name form: replacement = bound material whose name starts with the 'to' name.
            Unk_NgenMaterial* pNew = NULL;
            for (int32_t iMaterial = 0; (uint32_t)iMaterial < (uint32_t)pGroup->m_00; iMaterial++) {
                RECON_ASSERT(iMaterial < pGroup->m_00, "iMaterial < m_numMaterialInstances",
                             ".\\ndlib/render/ngen/geo-group.h", "GetBoundMaterial", 0x33);
                Unk_NgenMaterial* pMat = &pGroup->m_10[iMaterial];
                const char* to = pSwap->m_to.m_name;
                pNew = pMat;
                if (NamePrefixEqualNoCase(to, (const char*)sub_0b6bdd0(pMat)))
                    break;
                pNew = NULL;
            }
            for (uint32_t i = 0; i < (uint32_t)v->m_mesh.m_150; i++) {
                Unk_FgSubMeshView* pSub = &SubMeshes(v)[(int32_t)i];
                if (NamePrefixEqualNoCase(pSwap->m_from.m_name, (const char*)sub_0b6bdd0(pSub->m_38)))
                    sub_0b75980((Unk_NgenSubMesh*)pSub, pNew, (const Unk_NgenMatBind*)v->m_pMeshData->m_18);
            }
        } else {
            // Id form: replacement = bound material with id (+0x64) equal to the 'to' id.
            Unk_NgenMaterial* pNew = NULL;
            for (int32_t iMaterial = 0; (uint32_t)iMaterial < (uint32_t)pGroup->m_00; iMaterial++) {
                RECON_ASSERT(iMaterial < pGroup->m_00, "iMaterial < m_numMaterialInstances",
                             ".\\ndlib/render/ngen/geo-group.h", "GetBoundMaterial", 0x33);
                if (*(const uint32_t*)((const uint8_t*)&pGroup->m_10[iMaterial] + 0x64) == pSwap->m_to.m_id[0]) {
                    pNew = &pGroup->m_10[iMaterial];
                    break;
                }
            }
            for (uint32_t i = 0; i < (uint32_t)v->m_mesh.m_150; i++) {
                Unk_FgSubMeshView* pSub = &SubMeshes(v)[(int32_t)i];
                if (*(const uint32_t*)((const uint8_t*)pSub->m_38 + 0x64) == pSwap->m_from.m_id[0])
                    sub_0b75980((Unk_NgenSubMesh*)pSub, pNew, (const Unk_NgenMatBind*)v->m_pMeshData->m_18);
            }
        }
    }
}
