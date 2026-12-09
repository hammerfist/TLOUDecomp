// shared/src/ndlib/render/particle/ngen/particle-draw-reg.cpp (TU 1451, 0xc46cf0..0xc47d4a, 11 functions).
// Reconstruction by o55-rpart-1.  Path from the assert strings.
//
// Particle draw-registration job.  Three passes over 1024-bit instance masks: mark the
// instances of the second mask (state flag 0x4), unregister the draw items of instances
// that were registered (state flag 0x2, sub_0c475b0), then register the draw items of
// the rest (sub_0c47690, sub_0c47a80): each item gets a material from the level set,
// or, for mesh items (item flag 0x20), a mesh object built here.  The job reports its
// run time (microseconds) to the stats block of the shared GlobalParams.
//
// Names with image evidence: DrawRegJob (the constructor's __FUNCTION__),
// DrawRegJobEntryPoint (job-name registration string), GlobalParams, kMagic and
// m_gparams (assert text), '<unknown_part_level>' (string).  Everything else is a
// placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/ndlib-util.h"    // Unk_LevelSet, Unk_MaterialTable(Entry), sub_0bef190, sub_0bef2a0
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570

#define PARTICLE_DRAW_REG_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-draw-reg.cpp"

// @func 0x00c46cf0 sym=_ZL11sub_0c46cf0PcmPKcz
// @func 0x00c46db0 sym=_ZL11sub_0c46db0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c46cf0, sub_0c46db0)

void* operator new(size_t size);   // 0xc81010 (corelib memory-new-malloc-ps4.cpp)

// Job statistics block (GlobalParams+0x98), shared by the particle jobs: each job
// writes its own item count and adds its run time (microseconds).  [V] offsets
// (0x38/0x48/0x74 copy-for-render, 0x4c/0x78 light probes, 0x50/0x7c draw-reg,
// 0x58/0x84 draw-env).
struct Unk_ParticleJobStats
{
    int64_t  m_lock;          // +0x00 spin lock
    uint8_t  pad_08[0x30];
    uint32_t field_38;        // +0x38
    uint8_t  pad_3c[0xc];
    uint32_t field_48;        // +0x48
    uint32_t field_4c;        // +0x4c
    uint32_t field_50;        // +0x50
    uint32_t field_54;
    uint32_t field_58;        // +0x58
    uint8_t  pad_5c[0x18];
    float    field_74;        // +0x74
    float    field_78;        // +0x78
    float    field_7c;        // +0x7c
    float    field_80;
    float    field_84;        // +0x84
};

// Shared parameters of the particle jobs.  Name and 'magic' from the assert text.
struct GlobalParams
{
    enum { kMagic = 0x610ba10 };

    uint32_t              magic;      // +0x00 [N]
    uint8_t               pad_04[0x94];
    Unk_ParticleJobStats* m_pStats;   // +0x98 [V]
};

// 1024-bit mask of the instances to process.
struct Unk_BitArray1024
{
    uint64_t m_words[16];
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

// Renderer-side state of an instance (particle-renderer.cpp).  [V]
struct Unk_PartRenderState
{
    uint16_t m_flags;   // +0x00 0x2 registered, 0x4 marked for re-registration [I]
};

// Draw item of an instance.  [V] offsets.
struct Unk_PartDrawItem
{
    uint64_t  field_00;
    uint64_t* m_pData;      // +0x08 bit 0 of *m_pData: tagged with a frame id in bits 32..63 [I]
    uint8_t   pad_10[0x30];
    uint8_t   m_flags40;    // +0x40 0x20 mesh item
    uint8_t   m_flags41;    // +0x41 0x2 skip
    uint8_t   pad_42[0xe];
    uint32_t  m_id;         // +0x50 material / mesh id (string id) [I]
};

// List of draw items.  [V]
struct Unk_PartDrawList
{
    uint8_t            pad_00[0x10];
    uint32_t           m_count;     // +0x10
    uint8_t            m_flags;     // +0x14 bit 0: disabled [I]
    uint8_t            pad_15[0x2b];
    Unk_PartDrawItem** m_ppItems;   // +0x40
};

// Particle instance as seen by this job.  [V]
struct Unk_PartInst
{
    uint8_t              pad_00[0x28];
    Unk_PartRenderState* m_pState;   // +0x28
    Unk_PartDrawList*    m_pList;    // +0x30
    Unk_PartDrawList*    m_pList2;   // +0x38 alternative list [I]
};

// Level as seen here: name at +0x34, material table at +0x178.  [V]
struct Unk_PartLevel
{
    uint8_t            pad_000[0x34];
    char               m_name[0x144];   // +0x34
    Unk_MaterialTable* m_pMaterials;    // +0x178
};

// Mesh lookup results of sub_0bef2a0 (level.cpp).  [V] offsets read here.
struct Unk_PartMeshSub
{
    uint64_t field_00;
    void*    field_08;     // +0x08
    uint8_t  pad_10[0x18];
    void*    field_28;     // +0x28
};
struct Unk_PartMeshRes
{
    uint8_t pad_00[0x10];
    int32_t m_index;       // +0x10
};
struct Unk_PartMeshInfo
{
    void*            field_00;
    uint8_t          pad_08[0x18];
    void**           field_20;   // +0x20
};
struct Unk_PartMeshDesc
{
    Unk_PartMeshInfo* field_00;   // +0x00
    Unk_PartMeshSub*  field_08;   // +0x08
    uint8_t           pad_10[0x10];
    Unk_PartMeshSub*  field_20;   // +0x20
};

// Constant buffer (const-buffer-mgr.cpp); only the constructor is used.  [V] 0xb62020
struct Unk_ConstBuffer
{
    Unk_ConstBuffer();   // 0xb62020
    uint8_t m_data[0x40];
};

// Mesh object (mesh.cpp), vtable 0x14f1e50: a primary part with a virtual destructor
// (slots 0xb7a610 / 0xb7a620) and a secondary base at +0x140 (slots 0xb7a630 /
// 0xb7a640 / 0xb79830).  0x1f0 bytes.  Only what the inline constructor writes is
// declared.  [V]
class Unk_MeshPrimary
{
public:
    Unk_MeshPrimary() : field_c8(NULL), field_d0(NULL) {}
    virtual ~Unk_MeshPrimary();
    uint8_t pad_08[0xc0];
    void*   field_c8;    // +0xc8
    void*   field_d0;    // +0xd0
    uint8_t pad_d8[0x68];
};
class Unk_MeshSecondary
{
public:
    virtual ~Unk_MeshSecondary();
    virtual void vf_10();
};
class Unk_ParticleMesh : public Unk_MeshPrimary, public Unk_MeshSecondary
{
public:
    virtual ~Unk_ParticleMesh();
    virtual void vf_10();   // 0xb78e50 (thunk 0xb79830)
    uint8_t         pad_148[0x18];
    Unk_ConstBuffer m_cb0;  // +0x160
    Unk_ConstBuffer m_cb1;  // +0x1a0
    uint8_t         pad_1e0[0x10];
};
struct Unk_Mat44
{
    __m128 m_row[4];
};
// mesh.cpp.  UNRESOLVED: roles of the arguments.
void sub_0b76570(Unk_ParticleMesh* pMesh, void* pDevice, const char* levelName, void* pArg3, Unk_PartMeshRes* pRes,
                 Unk_PartMeshInfo* pInfo, void* pArg6, void* pArg7, uint16_t* pArg8, void* pArg9, int32_t arg10,
                 int32_t arg11, int32_t arg12);   // 0xb76570
void sub_0b77e70(Unk_ParticleMesh* pMesh, const Unk_Mat44* pXform);   // 0xb77e70

// particle-renderer.cpp (TU 1333).
void sub_0b82550(uint64_t* pData, Unk_PartDrawItem* pItem, Unk_MaterialTable* pMaterials,
                 Unk_MaterialTableEntry* pEntry, Unk_ParticleMesh* pMesh, uint16_t frameId);   // 0xb82550
void sub_0b82c40(uint64_t* pData);                                                   // 0xb82c40
void sub_0b82c80(Unk_PartRenderState* pState, void* pDevice, void* pArg, uint64_t* pData);   // 0xb82c80
void sub_0b82db0(Unk_PartRenderState* pState, void* pArg, uint64_t* pData);           // 0xb82db0, unregister [I]

void* sub_0b3a610(void);   // 0xb3a610 (ndgi-orbis-device.cpp): returns a global (device) [I]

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

// Seconds since 'start' (whole seconds plus the fraction, as floats).
static inline float Unk_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

// @func 0x00c46ed0
DrawRegJob::DrawRegJob(GlobalParams* pGParams, Unk_DrawRegParams* pParams)
    : m_gparams(pGParams), m_pParams(pParams)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_DRAW_REG_FILE, "DrawRegJob", 0x1b);
}

// @func 0x00c46f20
void DrawRegJob::Start()
{
    m_startTicks = __rdtsc();
    m_pDevice = sub_0b3a610();
    m_pArg = m_pParams->m_pArg;
    m_pLevels = m_pParams->m_pLevels;
    m_pMask = m_pParams->m_pMask;
    m_pMarkMask = m_pParams->m_pMarkMask;
    m_ppInsts = m_pParams->m_ppInsts;
    m_force = m_pParams->m_force;
    m_useList2 = m_pParams->m_useList2;
    m_frameId = m_pParams->m_frameId;
}

// @func 0x00c46f80
void DrawRegJob::Run()
{
    for (Unk_BitArrayIter it(m_pMarkMask); it.Valid(); it.Next())
        m_ppInsts[it.m_index]->m_pState->m_flags |= 4;
    for (Unk_BitArrayIter it(m_pMask); it.Valid(); it.Next())
        Unregister(it.m_index, m_ppInsts[it.m_index]);
    for (Unk_BitArrayIter it(m_pMask); it.Valid(); it.Next())
        Register(it.m_index, m_ppInsts[it.m_index]);
}

// @func 0x00c475b0
// Unregisters the draw items of a registered instance (state flag 0x2) when it is
// marked, when forced, or when it switches to its second list; clears flag 0x2.
// UNRESOLVED: the second argument is never read (the caller passes an undefined
// register); the bit index is an INFERRED guess.
void DrawRegJob::Unregister(uint64_t index, Unk_PartInst* pInst)
{
    Unk_PartRenderState* pState = pInst->m_pState;
    if (!(pState->m_flags & 2))
        return;
    Unk_PartDrawList* pList = pInst->m_pList;
    Unk_PartDrawList* pList2 = pInst->m_pList2;
    bool switching = m_useList2 && pList2 != pList;
    if (!(pState->m_flags & 4) && !m_force && !switching)
        return;
    if (m_useList2)
        pList = pList2;
    if (!(pList->m_flags & 1)) {
        for (uint32_t i = 0; i < pList->m_count; ++i) {
            Unk_PartDrawItem* pItem = pList->m_ppItems[i];
            if (!(pItem->m_flags41 & 2))
                sub_0b82db0(pState, m_pArg, pItem->m_pData);
        }
    }
    pState->m_flags &= ~2;
}

// @func 0x00c47690
// Registers the draw items of an instance that is not marked (state flag 0x4): the
// items themselves when the instance is new or forced, their render state when it is
// new, forced or switching lists; sets state flag 0x2.
// UNRESOLVED: the second argument is never read (see Unregister).
void DrawRegJob::Register(uint64_t index, Unk_PartInst* pInst)
{
    Unk_PartRenderState* pState = pInst->m_pState;
    if (pState->m_flags & 4)
        return;
    bool registered = (pState->m_flags & 2) != 0;
    if (registered && !m_useList2 && !m_force)
        return;
    Unk_PartDrawList* pList = pInst->m_pList;
    bool switching = m_useList2 && pInst->m_pList2 != pList;
    if (pList == NULL || (pList->m_flags & 1))
        return;
    if (!registered || m_force) {
        for (uint32_t i = 0; i < pList->m_count; ++i) {
            Unk_PartDrawItem* pItem = pList->m_ppItems[i];
            if (!(pItem->m_flags41 & 2))
                RegisterItem(pItem);
        }
    }
    if (switching || !registered || m_force) {
        for (uint32_t i = 0; i < pList->m_count; ++i) {
            Unk_PartDrawItem* pItem = pList->m_ppItems[i];
            if (!(pItem->m_flags41 & 2))
                sub_0b82c80(pState, m_pDevice, m_pArg, pItem->m_pData);
        }
    }
    pState->m_flags |= 2;
}

// @func 0x00c477b0
// Counts one run and adds the run time (microseconds) to the job stats.
void DrawRegJob::Finish()
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_startTicks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_50++;
    pStats->field_7c += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c478d0
void DrawRegJobEntryPoint(uint64_t arg)
{
    DrawRegJob* pJob = (DrawRegJob*)arg;
    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    pJob->Start();
    pJob->Run();
    pJob->Finish();
    PopAllocator();
}

// @func 0x00c47a80
// Registers one draw item unless it is already tagged with this frame id.  Plain items
// get their material (string id, default 0xa9bdec72) from the level set; when it is
// missing the default material is used and the item is flagged 0x1000.  Mesh items
// (flag 0x20) get a new mesh object built from the level's mesh data, under allocator
// context 0x2f.
void DrawRegJob::RegisterItem(Unk_PartDrawItem* pItem)
{
    if (pItem == NULL || pItem->m_pData == NULL)
        return;
    uint64_t tag = *pItem->m_pData;
    if ((tag & 1) && (uint32_t)(tag >> 32) == m_frameId)
        return;

    if (!(pItem->m_flags40 & 0x20)) {
        uint32_t defaultId = 0xa9bdec72;
        Unk_PartLevel* pLevel = NULL;
        Unk_MaterialTableEntry* pEntry = NULL;
        const uint32_t& id = pItem->m_id != 0 ? pItem->m_id : defaultId;
        if (sub_0bef190(m_pLevels, id, (void**)&pLevel, &pEntry)) {
            sub_0b82550(pItem->m_pData, pItem, pLevel->m_pMaterials, pEntry, NULL, m_frameId);
        } else {
            sub_0bef190(m_pLevels, 0xa9bdec72, (void**)&pLevel, &pEntry);
            sub_0b82550(pItem->m_pData, pItem, pLevel->m_pMaterials, pEntry, NULL, m_frameId);
            *(uint32_t*)pItem->m_pData |= 0x1000;
        }
        return;
    }

    Unk_AllocContext context = { 0x2f };
    PushAllocator(&context, "", 0, "");
    Unk_ParticleMesh* pMesh = NULL;
    sub_0b82c40(pItem->m_pData);
    Unk_PartLevel* pLevel = NULL;
    Unk_PartMeshDesc* pDesc = NULL;
    Unk_PartMeshRes* pRes = NULL;
    if (sub_0bef2a0(m_pLevels, pItem->m_id, (void**)&pLevel, (void**)&pDesc, (void**)&pRes)) {
        void* pArg3 = pDesc->field_00->field_20[pRes->m_index];
        uint16_t out = 0;
        pMesh = new Unk_ParticleMesh;
        sub_0b76570(pMesh, m_pDevice, pLevel != NULL ? pLevel->m_name : "<unknown_part_level>", pArg3, pRes,
                    pDesc->field_00, pDesc->field_08->field_08, pDesc->field_20->field_28, &out, NULL, -1, 0, 1);
        Unk_Mat44 xform = { { _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                              _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f) } };
        sub_0b77e70(pMesh, &xform);
    }
    sub_0b82550(pItem->m_pData, pItem, pLevel->m_pMaterials, NULL, pMesh, m_frameId);
    PopAllocator();
}

// Job-name registry node for DrawRegJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0710;

// @func 0x00c47d30
// Static initialiser of the TU: registers DrawRegJobEntryPoint under its name.
void sub_0c47d30(void)
{
    sub_0002570(&g_1aa0710, "DrawRegJobEntryPoint", DrawRegJobEntryPoint);
}
