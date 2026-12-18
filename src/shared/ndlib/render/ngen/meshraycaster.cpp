// shared/src/ndlib/render/ngen/meshraycaster.cpp (TU 1325, 0xb5ab90..0xb5f9f3, 22 functions; 22 reconstructed).
// Path from the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/
// ngen/meshraycaster.cpp' (unique-cpp-path-string).  Reconstruction by render-4.
//
// Mesh ray caster: callers queue ray requests (sub_0b5c9f0) into one of five ring buffers of the
// implementation object g_1a53a10; ProcessRayCasts (0xb5c090) dispatches them, on the GPU against
// meshes and through jobs against primitive kd-trees (CastRayAgainstPrimitiveTree, hits written
// by the callback PrimTreeRayHit); finished casts are handed to HandleResults (0xb5b1e0) and
// returned to the free list (sub_0b5cd00).  The facade object g_1a53a60 is passed in rdi to the
// public functions but never read.
//
// Second pass by render-28: CastRayAgainstPrimitiveTree 0xb5aee0 (the locator inverse is the
// affine-inverse sequence of render-camera.cpp), HandleResults 0xb5b1e0, the implementation set-up
// 0xb5b750 (constructor inlined) and its GPU buffers 0xb5bbb0.  With 0xb5b1e0 defined here clang
// passes undef for its unused first argument, so MeshRayCasterImplGpuResultsReady 0xb5b1d0 no
// longer loads it (8 vs 14 bytes; was MATCH*).
// render-46 added ProcessRayCasts 0xb5c090 (drains the five request queues into a free cast,
// uploads the input rays, runs CastRequestedRays and the result gather / read-back pass).
// render-62 added the last one, 0xb5ce60 CastRequestedRays (9926 bytes): all 22 functions are
// now reconstructed.  It box-tests the rays against level meshes (whole meshes, or sub-meshes
// with the frame setting +0x3b3) and foreground instances in their local spaces and dispatches
// the hit meshes through mesh.cpp's 0xb78460, or (settings +0x3b0 / +0x3b1) queues kd-tree casts
// as jobs, sorts the hits (0xb5f550) and dispatches each hit mesh with its hit sub-meshes; then
// it keeps the high-water statistics at +0x182e0 and prints them.  Its views of the level table
// entries, geo groups and foreground list are file-local (section above it).  Original
// behaviour kept: the sub-mesh path's mesh-box test result is unused; foreground tree casts use
// level id -1 (fails PrimTreeRayHit's assert); the hit-group path does not NULL-check the level;
// m_numDispatches (+0xd24) is not reset per cast.  UNRESOLVED: the three skipped level ids
// (0x852ff270, 0x1ad3445f, 0x4240ef2e) and the level flag bits (0x40, 0x80, 0x200, 0x400, 0x4000).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"      // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/job.h"         // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"       // g_181a770
#include "unk/startup.h"     // sub_0c6acc0, Unk_c6acc0_out, PushAllocator, PopAllocator, sub_0c7d010
#include "unk/corelib-memory.h"   // sub_0c7cf50, sub_0c7e9d0, sub_0c7ec20, sub_0c7ea10
#include "unk/ndlib-util.h"  // sub_0c810b0
#include "unk/ndlib-io.h"    // sub_0c6a740
#include "unk/msg.h"         // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/foreground.h"  // g_17a8d00
#include "unk/render.h"
#include "unk/ndlib-fx.h"   // g_1a75f30
#include "unk/ndphys.h"     // g_1aa4940 (render-62)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/meshraycaster.cpp";

// ---------------------------------------------------------------------------
// File-local views (types no other reconstructed TU touches).  Offsets [V]; names from assert
// text where noted, otherwise by offset.
// ---------------------------------------------------------------------------

// One hit of a primitive-tree cast (12 bytes) [V 0xb5aec3, comparator 0xb5f530].
struct Unk_MeshRayHit
{
    int32_t m_levelId;     // [N 'pData->m_levelId']
    int32_t m_objIndex;    // [N 'objIndex']
    int32_t m_primIndex;   // [N 'primIndex']
};

// Job data of CastRayAgainstPrimitiveTree / PrimTreeRayHit (built by 0xb5ce60) [V 0xb5ad8c,
// 0xb5aef7].
struct Unk_MeshTreeRayCast
{
    Unk_Vec4          m_start;       // +0x00
    Unk_Vec4          m_end;         // +0x10
    int32_t           m_levelId;     // +0x20 [N]
    int32_t           m_24;          // +0x24 result of the tree cast
    uint32_t          m_maxHits;     // +0x28 [N]
    uint8_t           pad_2c[4];
    void*             m_pTree;       // +0x30 kd-tree (virtual cast at slot 3)
    volatile int64_t* m_pNumHits;    // +0x38 shared hit counter
    Unk_MeshRayHit*   m_pHits;       // +0x40
    Unk_LevelFrame*   m_pFrame;      // +0x48 optional moving frame of the level
};

// A queued request (0xd0 bytes) [V 0xb5cc5f].
struct Unk_MeshRayRequest
{
    Unk_Vec4         m_start;       // +0x00
    Unk_Vec4         m_end;         // +0x10
    Unk_Vec4         m_dir;         // +0x20 (end - start) normalised
    uint32_t         m_30;
    uint32_t         m_34;          // flags (bit 3 tested by the push)
    Unk_CastCallback m_callback;    // +0x38
    uint8_t          m_user[0x90];  // +0x40 copy of the caller's block
};

// Ring buffer of requests (0x3420-byte stride, five queues from +0x7d40) [V 0xb5cbd6, 0xb5ce27];
// m_pEntries points at the queue's own storage, capacity 0x40 [V 0xb5b9ed, 0xb5b9f4].
struct Unk_MeshRayQueue
{
    int32_t             m_head;      // +0x00 oldest request
    int32_t             m_tail;      // +0x04 next write
    int32_t             m_count;     // +0x08
    uint8_t             pad_0c[4];
    Unk_MeshRayRequest* m_pEntries;  // +0x10
    int32_t             m_capacity;  // +0x18
    uint8_t             pad_1c[4];
    Unk_MeshRayRequest  m_storage[0x40];   // +0x20
};

// GPU completion record of a cast: +0x20 is non-zero while the GPU is busy [V 0xb5cdae].
struct Unk_MeshRayGpuDone
{
    uint8_t  pad_00[0x20];
    uint64_t m_20;
};

struct Unk_MeshRayCasterImpl;

// Per-cast statistics of CastRequestedRays (0x20 bytes) [V 0xb5cf01, 0xb5f3e1]; roles from the
// 'Mesh Raycast Stats: ... Fg: %d of %d (%d casts, %d tree casts) Bg: ...' print [N].
struct Unk_MeshRayStats
{
    uint32_t m_fgDispatched;   // +0x00 foreground meshes dispatched
    uint32_t m_fgTotal;        // +0x04 foreground instances considered
    uint32_t m_fgCasts;        // +0x08 sum of 0xb78460's results
    uint32_t m_fgTreeCasts;    // +0x0c
    uint32_t m_bgDispatched;   // +0x10
    uint32_t m_bgTotal;        // +0x14 level meshes with flag 8
    uint32_t m_bgCasts;        // +0x18
    uint32_t m_bgTreeCasts;    // +0x1c
};

// Result of one ray (0x40 bytes), read back from the GPU [V 0xb5b32a..0xb5b39c, 0xb5b6cc].
// Field roles from the 'Output Ray' debug print: (level, mesh instance, sub-mesh) @primitive,
// three floats, the hit position and the normal (both [I]).
struct Unk_MeshRayResult
{
    int32_t m_00;
    int32_t m_level;          // +0x04 background index, -1 for the foreground
    int32_t m_meshInstance;   // +0x08 'iMeshInstance' (foreground: instance index)
    int32_t m_subMesh;        // +0x0c 'iSubMesh'
    int32_t m_10;             // +0x10 printed after '@'
    float   m_14[3];          // +0x14 m_14[0] > 0 means a hit
    uint8_t pad_20[8];
    float   m_pos[3];         // +0x28
    float   m_normal[3];      // +0x34
};

// What the request callback receives (0x48 bytes on the stack) [V 0xb5b3e5..0xb5b6f7].
struct Unk_MeshRayHitInfo
{
    void*                    m_level;      // +0x00 background level (NULL for the foreground)
    void*                    m_fgInstance; // +0x08 foreground instance (NULL for a level)
    void*                    m_mesh;       // +0x10 mesh instance
    void*                    m_subMesh;    // +0x18 sub-mesh instance (0x390-byte records)
    Unk_Vec4                 m_pos;        // +0x20
    Unk_Vec4                 m_normal;     // +0x30
    const Unk_MeshRayResult* m_pResult;    // +0x40
};

// A dispatched cast (0x11e0 bytes, seven at +0x10 of the implementation) [V 0xb5bbf0..0xb5be94].
// The buffer names are the debug names given to them by 0xb5bbb0 [N].
struct Unk_MeshRayCast
{
    Unk_MeshRayCasterImpl* m_pImpl;               // +0x000 [V 0xb5bc10]
    Unk_FrameParams*       m_pRenderFrameParams;  // +0x008 [N 'pRenderFrameParams']
    int32_t                m_numRays;             // +0x010 [V 0xb5b2d5]
    uint8_t                pad_014[0xc];
    Unk_MeshRayRequest     m_requests[16];        // +0x020 copies of the queued requests [V 0xb5b3ba]
    int32_t                m_d20;                 // +0xd20 cleared by ProcessRayCasts; > 0 after
                                                  // 0xb5ce60 when there is gather work [V 0xb5c6bf];
                                                  // running dispatch count passed to 0xb78460
    int32_t                m_numDispatches;       // +0xd24 copy of m_d20 after each dispatch [N stats print]
    Unk_MeshRayStats       m_stats;               // +0xd28 cleared by 0xb5ce60 (one 32-byte store)
    uint8_t                pad_d48[8];
    Unk_Buffer             m_inputRay;            // +0xd50 'InputRayBuffer' / 'InputRayTexture'
    Unk_RwBuffer           m_hitsAccumulate;      // +0xd60 'OutputRayHitsAccumulate{Buffer,Texture,RwBuffer}'
    uint8_t                pad_d78[8];
    void*                  m_rayGatherConst;      // +0xd80 'RayGatherConstBuffer'
    uint8_t                pad_d88[8];
    Unk_RwBuffer           m_hits;                // +0xd90 'OutputRayHit{Buffer,Texture,RwBuffer}'
    uint8_t                pad_da8[8];
    void*                  m_hitFeedback;         // +0xdb0 'OutputRayHitFeedbackBuffer'
    void*                  m_debugHitCount;       // +0xdb8 'DebugHitCountBuffer'
    void*                  m_debugHitAccumulate;  // +0xdc0 'DebugHitAccumulateCopyBuffer'
    Unk_MeshRayGpuDone*    m_pGpuDone;            // +0xdc8 ['raycast.m_pGpuDoneCounter' in HandleResults];
                                                  // a job counter (sub_0c6a740)
    Unk_MeshRayResult      m_results[16];         // +0xdd0 [V 0xb5b32a]
    int32_t                m_totalHits;           // +0x11d0 ['Total Mesh Raycast Hits: %d']
    uint8_t                pad_11d4[4];
    void*                  m_11d8;                // +0x11d8 destination of the 0x2000-byte debug
                                                  // read-back (ProcessRayCasts) [V 0xb5c8bc]
};

// Implementation object, 0x18310 bytes [V 0xb5b7c6; offsets V].
struct Unk_MeshRayCasterImpl
{
    Unk_MeshRayCasterImpl();              // inlined in 0xb5b750
    bool              m_initialized;      // +0x00000 buffers created (0xb5bbb0)
    uint8_t           pad_00001[0xf];
    Unk_MeshRayCast   m_casts[7];         // +0x00010
    Unk_JobHandle*    m_pCounter;         // +0x07d30 sub_0c6a5e0(.., 1)
    uint8_t           pad_07d38[8];
    Unk_MeshRayQueue  m_queues[5];        // +0x07d40
    int32_t           m_freeHead;         // +0x181e0
    int32_t           m_freeTail;         // +0x181e4 free-list write index
    int32_t           m_freeCount;        // +0x181e8
    uint8_t           pad_181ec[4];
    Unk_MeshRayCast** m_pFree;            // +0x181f0
    int32_t           m_freeCapacity;     // +0x181f8
    uint8_t           pad_181fc[4];
    Unk_MeshRayCast*  m_freeStorage[7];   // +0x18200
    int32_t           m_pendingHead;      // +0x18238 oldest cast waiting for the GPU
    int32_t           m_pendingTail;      // +0x1823c
    int32_t           m_pendingCount;     // +0x18240
    uint8_t           pad_18244[4];
    Unk_MeshRayCast** m_pPending;         // +0x18248
    int32_t           m_pendingCapacity;  // +0x18250
    uint8_t           pad_18254[4];
    Unk_MeshRayCast*  m_pendingStorage[7];   // +0x18258
    Unk_SpinLock      m_lock;             // +0x18290
    volatile int64_t  m_lock2;            // +0x182b0 (cleared with xchg)
    uint8_t           pad_182b8[8];
    uint8_t*          m_pScratch;         // +0x182c0 sub_0c810b0 block of the heap's size - 0x40
    uint8_t*          m_pScratchF500;     // +0x182c8 block + 0xf500
    uint8_t*          m_pScratch1b900;    // +0x182d0 block + 0x1b900
    uint64_t          m_numScratch24;     // +0x182d8 24-byte records after +0x1b900
    uint64_t          m_182e0[4];         // +0x182e0
    uint32_t          m_18300;            // +0x18300
    uint8_t           pad_18304[0xc];
};
static_assert(offsetof(Unk_MeshRayCasterImpl, m_casts) == 0x10, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_pCounter) == 0x7d30, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_queues) == 0x7d40, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_freeTail) == 0x181e4, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_pendingHead) == 0x18238, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_lock) == 0x18290, "Unk_MeshRayCasterImpl");
static_assert(offsetof(Unk_MeshRayCasterImpl, m_pScratch) == 0x182c0, "Unk_MeshRayCasterImpl");
static_assert(sizeof(Unk_MeshRayCasterImpl) == 0x18310, "Unk_MeshRayCasterImpl");
static_assert(sizeof(Unk_MeshRayRequest) == 0xd0, "Unk_MeshRayRequest");
static_assert(sizeof(Unk_MeshRayCast) == 0x11e0, "Unk_MeshRayCast");
static_assert(offsetof(Unk_MeshRayCast, m_pGpuDone) == 0xdc8, "Unk_MeshRayCast");
static_assert(offsetof(Unk_MeshRayCast, m_d20) == 0xd20, "Unk_MeshRayCast");
static_assert(offsetof(Unk_MeshRayCast, m_11d8) == 0x11d8, "Unk_MeshRayCast");
static_assert(offsetof(Unk_MeshRayCast, m_stats) == 0xd28, "Unk_MeshRayCast");
static_assert(offsetof(Unk_MeshRayCast, m_inputRay) == 0xd50, "Unk_MeshRayCast");

// The implementation (bss 0x1a53a10, read with mov [rip+g]; allocated by 0xb5b750).
static Unk_MeshRayCasterImpl* g_1a53a10;

// Job entry points registered by the static initialiser (job-name records).
void CastRayAgainstPrimitiveTree(uint64_t data);       // 0xb5aee0
void MeshRayCasterImplGpuResultsReady(uint64_t data);
void RebuildForegroundKdTree(uint64_t data);
void sub_0b5b1e0(Unk_MeshRayCasterImpl* pImpl, Unk_MeshRayCast* pCast);   // 0xb5b1e0 HandleResults
void ProcessRayCasts(Unk_MeshRayCasterImpl* pImpl, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2,
                     const void* pFrame, void* a);     // 0xb5c090
// 0xb5ce60 CastRequestedRays [N assert function]; arguments as passed by ProcessRayCasts [V abi].
void sub_0b5ce60(Unk_MeshRayCasterImpl* pImpl, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2,
                 Unk_MeshRayCast* pCast, void* a);
void sub_0b5cd00(Unk_MeshRayCasterImpl* pImpl);

// @func 0x00b5ab90 sym=_ZL11sub_0b5ab90PcmPKcz
// @func 0x00b5ac50 sym=_ZL11sub_0b5ac50PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b5ab90, sub_0b5ac50)

// @func 0x00b5ad70
// kd-tree hit callback: appends (level, object, primitive) to the shared hit array.  Arguments
// 1, 4 and 5 are not read [abi].
void PrimTreeRayHit(void* a0, int32_t objIndex, int32_t primIndex, void* a3, void* a4,
                    Unk_MeshTreeRayCast* pData)
{
    (void)a0;
    (void)a3;
    (void)a4;
    const int64_t index = __sync_fetch_and_add(pData->m_pNumHits, (int64_t)1);
    RECON_ASSERTF(index < pData->m_maxHits, "index < pData->m_maxHits", s_file, "PrimTreeRayHit", 0x65,
                  "Out of room in PrimTreeRayHit: Please increase the buffer size and m_maxHits.");
    if (index < pData->m_maxHits) {
        RECON_ASSERT(pData->m_levelId >= 0 && pData->m_levelId < 0x30,
                     "pData->m_levelId >= 0 && pData->m_levelId < BackgroundTable::kMaxBackgrounds", s_file,
                     "PrimTreeRayHit", 0x68);
        RECON_ASSERT(objIndex >= 0 && objIndex < 500000, "objIndex >= 0 && objIndex < 500000", s_file,
                     "PrimTreeRayHit", 0x69);
        RECON_ASSERT(primIndex >= 0 && primIndex < 500000, "primIndex >= 0 && primIndex < 500000", s_file,
                     "PrimTreeRayHit", 0x6a);
        const int32_t levelId = pData->m_levelId;   // loaded before the hit array [V]
        Unk_MeshRayHit& hit = pData->m_pHits[index];
        hit.m_levelId = levelId;
        hit.m_objIndex = objIndex;
        hit.m_primIndex = primIndex;
    }
}

// Ray handed to the kd-tree (0x30 bytes on the stack) [V 0xb5b117, 0xb5b194, 0xb5b19a].
struct Unk_MeshTreeRay
{
    Unk_Vec4 m_start;    // +0x00
    Unk_Vec4 m_dir;      // +0x10 normalised
    Unk_Vec4 m_length;   // +0x20 splatted; 0 below FLT_MIN squared length
};

typedef void (*Unk_PrimTreeHitFn)(void* a0, int32_t objIndex, int32_t primIndex, void* a3, void* a4,
                                  Unk_MeshTreeRayCast* pData);

// The kd-tree of Unk_MeshTreeRayCast::m_pTree: only vtable slot 3 (+0x18, the ray cast) is
// called here [V 0xb5b1a3].  Slots 0-2 are not known.  File-local view.
class Unk_MeshPrimTree
{
public:
    virtual void vf_00() = 0;
    virtual void vf_08() = 0;
    virtual void vf_10() = 0;
    virtual int32_t CastRay(const Unk_MeshTreeRay* pRay, Unk_PrimTreeHitFn hit, Unk_MeshTreeRayCast* pData) = 0;
};

// Same inlined vector code as render-camera.cpp's RC_Cross / RC_AffineInverse and
// feature-db.cpp's Unk_LocatorToMat44 [V 0xb5af3b..0xb5b0a3].
static inline __m128 MeshRayCross(__m128 a, __m128 b)
{
    __m128 t = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    return _mm_permute_ps(t, 9);
}

// World-to-local matrix of a locator: the row matrix of the locator, inverted as an affine
// matrix (transposed cofactors over the determinant).
static inline void MeshRayLocatorInverse(Unk_Mat44* pOut, const Locator& loc)
{
    const __m128 q = loc.m_rot.m;
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    const __m128 zero = _mm_setzero_ps();
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    diag = _mm_blend_ps(diag, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    b = _mm_blend_ps(b, zero, 8);
    const __m128 r0 = _mm_blend_ps(_mm_blend_ps(b, diag, 1), a, 4);
    const __m128 r1 = _mm_blend_ps(_mm_blend_ps(diag, a, 1), b, 4);
    const __m128 r2 = _mm_blend_ps(_mm_blend_ps(a, b, 1), diag, 4);
    const __m128 t = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);

    const __m128 n0 = MeshRayCross(r1, r2);
    const __m128 n1 = MeshRayCross(r2, r0);
    const __m128 n2 = MeshRayCross(r0, r1);
    const __m128 negT = _mm_sub_ps(zero, t);
    const __m128 rdet = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(r2, n2)), zero, 8);
    const __m128 lo = _mm_unpacklo_ps(n0, n1);
    const __m128 hi = _mm_unpackhi_ps(n0, n1);
    const __m128 c0 = _mm_shuffle_ps(lo, n2, 0x04);
    const __m128 c1 = _mm_shuffle_ps(lo, n2, 0x1e);
    const __m128 c2 = _mm_shuffle_ps(hi, n2, 0x24);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), c0), _mm_mul_ps(UnkV_Splat1(negT), c1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), c2), tr);
    pOut->row[0] = Unk_Vec4(_mm_mul_ps(c0, rdet));
    pOut->row[1] = Unk_Vec4(_mm_mul_ps(c1, rdet));
    pOut->row[2] = Unk_Vec4(_mm_mul_ps(c2, rdet));
    pOut->row[3] = Unk_Vec4(_mm_add_ps(_mm_mul_ps(tr, rdet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
}

// Row-matrix point transform: row3 + (z row2 + (x row0 + y row1)).
static inline __m128 MeshRayMulPoint(const Unk_Mat44& m, __m128 p)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m.row[0].m), _mm_mul_ps(UnkV_Splat1(p), m.row[1].m));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m.row[2].m), r);
    return _mm_add_ps(m.row[3].m, r);
}

// @func 0x00b5aee0
// Job entry [N job-name record]: casts the segment through the level's kd-tree (in the level's
// local space when it has a moving frame: locator +0xb0 or +0x90 as elsewhere) and stores the
// tree's result in m_24; hits arrive through PrimTreeRayHit.
void CastRayAgainstPrimitiveTree(uint64_t data)
{
    Unk_MeshTreeRayCast* pData = (Unk_MeshTreeRayCast*)data;
    const Unk_LevelFrame* f = pData->m_pFrame;
    Unk_MeshPrimTree* pTree = (Unk_MeshPrimTree*)pData->m_pTree;
    __m128 start, end;
    if (f != NULL) {
        Unk_c6acc0_out info;
        const bool ok = sub_0c6acc0(&info);
        const Locator& loc = (ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90;
        Unk_Mat44 inv;
        MeshRayLocatorInverse(&inv, loc);
        start = MeshRayMulPoint(inv, pData->m_start.m);
        end = MeshRayMulPoint(inv, pData->m_end.m);
    } else {
        start = pData->m_start.m;
        end = pData->m_end.m;
    }
    Unk_MeshTreeRay ray;
    ray.m_start = Unk_Vec4(start);
    const __m128 d = _mm_sub_ps(end, start);
    const __m128 lenSq = UnkV_Dot3(d, d);
    const __m128 rs = UnkV_RsqrtNR(lenSq);
    ray.m_length = Unk_Vec4(_mm_and_ps(_mm_mul_ps(lenSq, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lenSq)));
    ray.m_dir = Unk_Vec4(_mm_mul_ps(d, rs));
    pData->m_24 = pTree->CastRay(&ray, PrimTreeRayHit, pData);
}

// @func 0x00b5b1c0
// Job entry: tail call into foreground.cpp's empty 0xac5d70.
void RebuildForegroundKdTree(uint64_t data)
{
    (void)data;
    sub_0ac5d70();
}

// @func 0x00b5b1d0
// Job entry: the job data is the cast; its first word is the implementation.
void MeshRayCasterImplGpuResultsReady(uint64_t data)
{
    Unk_MeshRayCast* pCast = (Unk_MeshRayCast*)data;
    sub_0b5b1e0(*(Unk_MeshRayCasterImpl**)pCast, pCast);
}

// Read lock of Unk_FrameParams +0x350 around its level table (+0x1c0, count +0x340) [V 0xb5b430,
// 0xb5b470]: the same reader/writer word as const-buffer-mgr.cpp's pools.
static inline volatile int64_t* FrameLevelLock(Unk_FrameParams* rf)
{
    return (volatile int64_t*)((uint8_t*)rf + 0x350);
}
static inline void FrameReadAcquire(volatile int64_t* pLock)
{
    for (;;) {
        const int64_t cur = *pLock & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(pLock, cur, cur + 1) == cur)
            break;
    }
    _mm_lfence();
}
static inline void FrameReadRelease(volatile int64_t* pLock)
{
    _mm_sfence();
    __sync_fetch_and_sub(pLock, (int64_t)1);
}

// Mesh / sub-mesh accessors inlined from '.\ndlib/render/ngen/geo-group.h' (GetMeshInstance,
// line 0x8d) and '.\ndlib/render/ngen/mesh.h' (GetSubMeshInstance, line 0x4d1).  Offsets [V].
static inline uint8_t* GetSubMeshInstance(uint8_t* pMesh, int64_t iSubMesh)
{
    RECON_ASSERT(iSubMesh < *(int32_t*)(pMesh + 0x150), "iSubMesh < m_numSubMeshInstances",
                 ".\\ndlib/render/ngen/mesh.h", "GetSubMeshInstance", 0x4d1);
    return *(uint8_t**)(pMesh + 0x158) + iSubMesh * 0x390;
}

// @func 0x00b5b1e0
// HandleResults [N assert function]: waits for the cast's GPU counter, prints the results when
// the debug settings ask for it, and calls each request's callback for every ray that hit
// (t > 0), with the level or foreground instance, mesh and sub-mesh that were hit.
void sub_0b5b1e0(Unk_MeshRayCasterImpl* pImpl, Unk_MeshRayCast* pCast)
{
    // Q14: dead read of the implementation; it keeps the argument the job entry passes in rdi.
    const bool bInitialized = pImpl->m_initialized;
    (void)bInitialized;
    RECON_ASSERT(pCast->m_pGpuDone, "raycast.m_pGpuDoneCounter", s_file, "HandleResults", 0x4d6);
    sub_0c6a740((Unk_JobHandle*)pCast->m_pGpuDone);
    pCast->m_pGpuDone = NULL;
    Unk_FrameParams* rf = pCast->m_pRenderFrameParams;
    RECON_ASSERT(rf, "pRenderFrameParams", s_file, "HandleResults", 0x4db);
    const uint32_t dbg = *(const uint32_t*)&g_181a770[0x3c8];
    if (g_181a770[0x3a9] && (uint8_t)dbg == 0)
        return;
    if (dbg & 0xff0000) {
        sub_0c84610(2);
        sub_0c84640("Total Mesh Raycast Hits: %d\n", pCast->m_totalHits);
    }
    volatile int64_t* pLock = FrameLevelLock(rf);
    for (int64_t i = 0; i < pCast->m_numRays; ++i) {
        const Unk_MeshRayResult& r = pCast->m_results[i];
        if (g_181a770[0x3c8]) {
            sub_0c84610(2);
            sub_0c84640("Output Ray %d: (%d, %d, %d) @%d (%f, %f, %f) [%f %f %f] [%f %f %f]\n", (int32_t)i,
                        r.m_level, r.m_meshInstance, r.m_subMesh, r.m_10, (double)r.m_14[0], (double)r.m_14[1],
                        (double)r.m_14[2], (double)r.m_pos[0], (double)r.m_pos[1], (double)r.m_pos[2],
                        (double)r.m_normal[0], (double)r.m_normal[1], (double)r.m_normal[2]);
        }
        const Unk_MeshRayRequest& req = pCast->m_requests[i];
        if (req.m_callback == NULL || !(r.m_14[0] > 0.0f))
            continue;
        Unk_MeshRayHitInfo info;
        memset(&info, 0, sizeof(info));
        info.m_pResult = &r;
        if (r.m_level == -1) {
            uint8_t* inst = (uint8_t*)g_17a8d00.m_head.m_pInstances + (uint32_t)r.m_meshInstance * 0x3f0;
            info.m_level = NULL;
            info.m_fgInstance = inst;
            info.m_mesh = inst + 0x1a0;
            if (*(int32_t*)(inst + 0x2f0) == 0)
                continue;
            info.m_subMesh = GetSubMeshInstance(inst + 0x1a0, r.m_subMesh);
        } else {
            if (r.m_level < 0)
                continue;
            FrameReadAcquire(pLock);
            const uint32_t numLevels = *(const uint32_t*)((const uint8_t*)rf + 0x340);
            FrameReadRelease(pLock);
            if ((uint32_t)r.m_level >= numLevels)
                continue;
            FrameReadAcquire(pLock);
            uint8_t* level = ((uint8_t**)((uint8_t*)rf + 0x1c0))[r.m_level];
            FrameReadRelease(pLock);
            info.m_level = level;
            if (level == NULL)
                continue;
            uint8_t* bg = *(uint8_t**)(level + 0xf0);
            if (bg == NULL)
                continue;
            uint8_t* geo = *(uint8_t**)(bg + 0x10);
            if (geo == NULL)
                continue;
            const int64_t iMeshInstance = r.m_meshInstance;
            if ((uint32_t)iMeshInstance >= *(uint32_t*)(geo + 8))
                continue;
            RECON_ASSERTF(iMeshInstance < *(int32_t*)(geo + 8), "iMeshInstance < m_numMeshInstances",
                          ".\\ndlib/render/ngen/geo-group.h", "GetMeshInstance", 0x8d,
                          "Requesting mesh instance %d, but only %d instances in geo group!",
                          (int32_t)iMeshInstance, *(int32_t*)(geo + 8));
            uint8_t* mesh = (*(uint8_t***)(geo + 0x10))[iMeshInstance];
            info.m_mesh = mesh;
            if ((uint32_t)r.m_subMesh >= *(uint32_t*)(mesh + 0x150))
                continue;
            info.m_subMesh = GetSubMeshInstance(mesh, r.m_subMesh);
        }
        // The image builds both vectors with w = y (vinsertps of the y lane into w) [V 0xb5b6f1].
        info.m_pos = Unk_Vec4(_mm_setr_ps(r.m_pos[0], r.m_pos[1], r.m_pos[2], r.m_pos[1]));
        info.m_normal = Unk_Vec4(_mm_setr_ps(r.m_normal[0], r.m_normal[1], r.m_normal[2], r.m_normal[1]));
        req.m_callback(&info, (void*)req.m_user);
    }
}

// The implementation's constructor, inlined in 0xb5b750: clears the buffer slots of every cast
// and sets up the queues and the two cast lists on their own storage.
__attribute__((always_inline)) inline Unk_MeshRayCasterImpl::Unk_MeshRayCasterImpl()
{
    m_initialized = false;
    for (int32_t i = 0; i < 7; ++i) {
        Unk_MeshRayCast& c = m_casts[i];
        c.m_inputRay.m_pMemory = NULL;
        c.m_inputRay.m_view.m_00 = 0;
        c.m_hitsAccumulate.m_pMemory = NULL;
        c.m_hitsAccumulate.m_view.m_00 = 0;
        c.m_hitsAccumulate.m_rwView.m_00 = 0;
        c.m_rayGatherConst = NULL;
        c.m_hits.m_pMemory = NULL;
        c.m_hits.m_view.m_00 = 0;
        c.m_hits.m_rwView.m_00 = 0;
        c.m_hitFeedback = NULL;
        c.m_debugHitCount = NULL;
        c.m_debugHitAccumulate = NULL;
    }
    for (int32_t i = 0; i < 5; ++i) {
        Unk_MeshRayQueue& q = m_queues[i];
        q.m_head = 0;
        q.m_tail = 0;
        q.m_count = 0;
        q.m_pEntries = q.m_storage;
        q.m_capacity = 0x40;
    }
    m_freeHead = 0;
    m_freeTail = 0;
    m_freeCount = 0;
    m_pFree = m_freeStorage;
    m_freeCapacity = 7;
    m_pendingHead = 0;
    m_pendingTail = 0;
    m_pendingCount = 0;
    m_pPending = m_pendingStorage;
    m_pendingCapacity = 7;
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    __sync_lock_test_and_set(&m_lock2, (int64_t)0);
    m_182e0[0] = 0;
    m_182e0[1] = 0;
    m_182e0[2] = 0;
    m_182e0[3] = 0;
    m_18300 = 0;
}

bool sub_0b5bbb0(Unk_MeshRayCasterImpl* pImpl, Unk_GfxDevice* pDevice, Unk_Allocator* pHeap);

// @func 0x00b5b750
// Creates the implementation g_1a53a10 from a heap of allocator context 0x7c (pushed as the
// current allocator) and its GPU buffers (0xb5bbb0).  Caller sub_0a86c60 (render-mgr.cpp).
void sub_0b5b750(uint8_t* p, Unk_GfxDevice* pDevice)
{
    (void)p;
    void* memory = sub_0c7cf50(0x7c, "", 0, "");
    const uint64_t size = sub_0c7d010(0x7c);
    // INFERRED: stack-local allocator object size from the frame (as dialog-manager.cpp).
    uint8_t heapStorage[0x108];
    Unk_Allocator* heap = (Unk_Allocator*)heapStorage;
    sub_0c7e9d0(heap, NULL);
    sub_0c7ec20(heap, memory, size);
    PushAllocator(heap, "", 0, "");
    g_1a53a10 = new Unk_MeshRayCasterImpl;
    sub_0b5bbb0(g_1a53a10, pDevice, heap);
    heap->vtbl->slot_98(heap);   // result not used
    PopAllocator();
    sub_0c7ea10(heap);
    // UNRESOLVED: the image returns true (al = 1); the shared declaration is void.
}

// @func 0x00b5bbb0
// Creates and names the GPU buffers of the seven casts (once) and the job counter, carves the
// scratch block from the rest of the heap, then puts the seven casts on the free list (each call:
// no check for room; original behaviour).  Always true.
bool sub_0b5bbb0(Unk_MeshRayCasterImpl* pImpl, Unk_GfxDevice* pDevice, Unk_Allocator* pHeap)
{
    if (!pImpl->m_initialized) {
        memset(pImpl->m_casts, 0, sizeof(pImpl->m_casts));
        for (int32_t i = 0; i < 7; ++i) {
            Unk_MeshRayCast& c = pImpl->m_casts[i];
            c.m_pImpl = pImpl;
            c.m_inputRay.Create(pDevice, Unk_GpuFormat(0xf), 0x20, 0x10, 2, 0);
            c.m_hitsAccumulate.Create(pDevice, Unk_GpuFormat(0xf), 0x40, 0x80, 0, 1, 0);
            const uint32_t memType = 0xf;
            const uint32_t init[4] = { 0x80, 0, 0, 0 };
            sub_0b49500(&c.m_rayGatherConst, pDevice, &memType, 0x10, 2, init);
            c.m_hits.Create(pDevice, Unk_GpuFormat(0xf), 0x40, 0x10, 0, 0, 0);
            Unk_AllocContext ctx;
            ctx.field_00 = 0xf;
            sub_0b49900(&c.m_hitFeedback, pDevice, &ctx, c.m_hits.m_pMemory);
            Unk_AllocContext ctx2;
            ctx2.field_00 = 0xf;
            const uint64_t countDesc[2] = { 4, 0x40003 };
            sub_0b43500(&c.m_debugHitCount, pDevice, &ctx2, countDesc, NULL, 0, 0);
            Unk_AllocContext ctx3;
            ctx3.field_00 = 0xf;
            const uint64_t copyDesc[2] = { 0x2000, 0x400003 };
            sub_0b43500(&c.m_debugHitAccumulate, pDevice, &ctx3, copyDesc, NULL, 0, 0);
            sub_0b2db90(&c.m_inputRay, "InputRayBuffer");
            sub_0b2ddd0(&c.m_inputRay.m_view, "InputRayTexture");
            sub_0b2db90(&c.m_hitsAccumulate, "OutputRayHitsAccumulateBuffer");
            sub_0b2ddd0(&c.m_hitsAccumulate.m_view, "OutputRayHitsAccumulateTexture");
            sub_0b2ddd0(&c.m_hitsAccumulate.m_rwView, "OutputRayHitsAccumulateRwBuffer");
            sub_0b2db90(&c.m_rayGatherConst, "RayGatherConstBuffer");
            sub_0b2db90(&c.m_hits, "OutputRayHitBuffer");
            sub_0b2ddd0(&c.m_hits.m_view, "OutputRayHitTexture");
            sub_0b2ddd0(&c.m_hits.m_rwView, "OutputRayHitRwBuffer");
            sub_0b2db90(&c.m_hitFeedback, "OutputRayHitFeedbackBuffer");
            sub_0b2db90(&c.m_debugHitCount, "DebugHitCountBuffer");
            sub_0b2db90(&c.m_debugHitAccumulate, "DebugHitAccumulateCopyBuffer");
        }
        pImpl->m_pCounter = sub_0c6a5e0("", 0, "", 1);
        const uint32_t n = pHeap->vtbl->slot_98(pHeap) - 0x40;
        uint8_t* block = (uint8_t*)sub_0c810b0(n, 0x40);
        pImpl->m_numScratch24 = ((uint64_t)n - 0x1b900) / 24;
        pImpl->m_pScratch = block;
        pImpl->m_pScratchF500 = block + 0xf500;
        pImpl->m_pScratch1b900 = block + 0x1b900;
        pImpl->m_initialized = true;
    }
    for (int32_t i = 0; i < 7; ++i) {
        const int32_t t = pImpl->m_freeTail;
        pImpl->m_pFree[t] = &pImpl->m_casts[i];
        pImpl->m_freeTail = (t + 1 == pImpl->m_freeCapacity) ? 0 : t + 1;
        ++pImpl->m_freeCount;
    }
    return true;
}

// @func 0x00b5c030
void sub_0b5c030(uint8_t* p)
{
    (void)p;
}

// @func 0x00b5c040
// Empty; no callers, arguments unknown (UNRESOLVED).
void sub_0b5c040(void)
{
}

// @func 0x00b5c050
// UpdateMeshRayCaster's call: skipped (false) while the setting g_181a770+0x3a8 is on and the flag
// g_181a770+0xa6c (bss 0x181b1dc, INFERRED to be in the same block) is clear.
void sub_0b5c050(uint8_t* p, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2, const void* pFrame, void* a)
{
    (void)p;
    if (g_181a770[0x3a8] && !g_181a770[0xa6c])
        return;   // UNRESOLVED: the original returns false (xor eax) here and true below, but the
                  // shared declaration (render-mgr.cpp's caller) is void.
    ProcessRayCasts(g_1a53a10, pCtx, pCtx2, pFrame, a);
}

// Lock of the request queues: a function-local static (guard 0x1a53a40, lock word 0x1a53a20,
// +0x10 cleared at 0x1a53a30) [V 0xb5ca4d].
struct Unk_MeshRayPushLock
{
    volatile int64_t m_word;
    uint64_t         pad_08;
    uint64_t         m_10;
    uint64_t         pad_18;
    Unk_MeshRayPushLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        m_10 = 0;
    }
};

// Settings block of the frame parameters (+0xe8), read again at every use as in the image
// [V 0xb5c208, 0xb5c46f, 0xb5c6f0, 0xb5c870]; offsets +0x3a9, +0x3ac, +0x3c8, +0x3ca are the
// same as g_181a770's debug settings read by HandleResults [I].
static inline const uint8_t* MeshRay_FrameSettings(const void* pFrame)
{
    return *(const uint8_t* const*)((const uint8_t*)pFrame + 0xe8);
}

// '-' or the letter for one request flag of the debug print [V 0xb5c4cb..0xb5c58a].
static inline int MeshRay_FlagChar(uint32_t flags, uint32_t bit, int letter)
{
    return (flags & bit) ? letter : '-';
}

// @func 0x00b5c090
// ProcessRayCasts [N assert function]: under the implementation lock, take a cast from the free
// list, move up to 16 queued requests (or the frame setting +0x3ac when g_181a770 +0xa6c is
// clear) from the five queues into it, upload them as 32-byte input rays (origin, flags
// m_34 << 16 | m_30, direction, length along the direction), run CastRequestedRays (0xb5ce60)
// and, when it produced work (+0xd20 > 0), the gather compute pass; then queue the GPU copies of
// the results, a GPU done counter, and put the cast on the pending list.  A cast with no
// requests, or with no work, goes straight back to the free list.
// When a queue still holds requests after the limit was reached, the requests after its head
// with flag 4 in m_34 each drop the oldest request (the test starts at head + 1, as in the
// image) [V 0xb5c32e..0xb5c38e].
void ProcessRayCasts(Unk_MeshRayCasterImpl* pImpl, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2,
                     const void* pFrame, void* a)
{
    Unk_SpinLockAcquire(&pImpl->m_lock.m_word);
    RECON_ASSERT(pImpl->m_freeCount != 0, "!m_freeRayCasts.IsEmpty()", s_file, "ProcessRayCasts", 0x3c3);
    const int32_t freeHead = pImpl->m_freeHead;
    --pImpl->m_freeCount;
    if (++pImpl->m_freeHead - pImpl->m_freeCapacity >= 0)
        pImpl->m_freeHead -= pImpl->m_freeCapacity;
    Unk_MeshRayCast** const ppRayCast = &pImpl->m_pFree[freeHead];
    RECON_ASSERT(ppRayCast != NULL && *ppRayCast != NULL, "ppRayCast != NULL && *ppRayCast != NULL", s_file,
                 "ProcessRayCasts", 0x3c5);
    Unk_MeshRayCast* const pCast = *ppRayCast;
    pCast->m_numRays = 0;
    pCast->m_d20 = 0;
    pCast->m_pGpuDone = NULL;
    pCast->m_pRenderFrameParams = (Unk_FrameParams*)pFrame;

    int32_t maxRays = 0x10;
    if (!g_181a770[0xa6c])
        maxRays = *(const int32_t*)(MeshRay_FrameSettings(pFrame) + 0x3ac);
    int32_t n = 0;
    for (int32_t qi = 0; qi < 5; ++qi) {
        Unk_MeshRayQueue& q = pImpl->m_queues[qi];
        if (n < maxRays) {
            while (q.m_count > 0) {
                const int32_t h = q.m_head;
                --q.m_count;
                if (++q.m_head - q.m_capacity >= 0)
                    q.m_head -= q.m_capacity;
                pCast->m_requests[n] = q.m_pEntries[h];
                if (++n >= maxRays)
                    break;
            }
        }
        if (n == maxRays && q.m_count > 0) {
            int32_t count = q.m_count;
            const int32_t cap = q.m_capacity;
            const Unk_MeshRayRequest* const pEntries = q.m_pEntries;
            int32_t i = q.m_head;
            const int32_t end = count + i;
            do {
                ++i;
                if (pEntries[i % cap].m_34 & 4) {
                    q.m_count = --count;
                    if (++q.m_head - cap >= 0)
                        q.m_head -= cap;
                }
            } while (i < end);
        }
    }
    pCast->m_numRays = n;

    if (n != 0) {
        uint8_t* const pIn = (uint8_t*)sub_0b436b0((void**)&pCast->m_inputRay, 0x200, NULL);
        for (int32_t i = 0; i < pCast->m_numRays; ++i) {
            const Unk_MeshRayRequest& r = pCast->m_requests[i];
            const __m128 start = r.m_start.m;
            const __m128 dir = r.m_dir.m;
            const uint32_t f30 = r.m_30;
            const uint32_t f34 = r.m_34;
            const __m128 d = _mm_mul_ps(_mm_sub_ps(r.m_end.m, start), dir);
            float dv[4];
            _mm_storeu_ps(dv, d);
            const float len = dv[2] + (dv[0] + dv[1]);
            float* const o = (float*)(pIn + i * 0x20);
            float sv[4];
            _mm_storeu_ps(sv, start);
            o[0] = sv[0];
            o[1] = sv[1];
            o[2] = sv[2];
            *(uint32_t*)&o[3] = (f34 << 16) | f30;
            float vv[4];
            _mm_storeu_ps(vv, dir);
            o[4] = vv[0];
            o[5] = vv[1];
            o[6] = vv[2];
            o[7] = len;
            if (MeshRay_FrameSettings(pFrame)[0x3c8]) {
                sub_0c84610(2);
                const char* const pOrigin = sub_0983ad0(&r.m_start, 0);
                const char* const pDir = sub_09837f0(&r.m_dir, 0);
                sub_0c84640("Input Ray % 2d: o:%s d:%s %6.2f %c%c%c%c%c %c%c%c%c%c\n", i, pOrigin, pDir, (double)len,
                            MeshRay_FlagChar(f30, 0x10, 'X'), MeshRay_FlagChar(f30, 8, 'W'),
                            MeshRay_FlagChar(f30, 4, 'T'), MeshRay_FlagChar(f30, 2, 'D'),
                            MeshRay_FlagChar(f30, 1, 'N'), MeshRay_FlagChar(f34, 1, 'B'),
                            MeshRay_FlagChar(f34, 2, 'F'), MeshRay_FlagChar(f34, 4, 'E'),
                            MeshRay_FlagChar(f34, 8, 'S'), MeshRay_FlagChar(f34, 0x10, 'A'));
            }
        }
        sub_0b437d0((void**)&pCast->m_inputRay, pCtx2, pIn, 0x200);

        uint64_t zero[2] = { 0, 0 };
        sub_0b31050(pCtx, (void*)pCast->m_hits.m_rwView.m_00, zero);
        sub_0b30860(pCtx);
        sub_0b5ce60(pImpl, pCtx, pCtx2, pCast, a);
        void* uav = (void*)pCast->m_hitsAccumulate.m_rwView.m_00;
        sub_0b32410(pCtx, 0, 1, &uav);
        void* none = NULL;
        sub_0b32230(pCtx, 0, 1, &none);
        sub_0b30870(pCtx);

        if (pCast->m_d20 > 0) {
            sub_0b30010(pCtx, (const uint32_t*)pCast->m_rayGatherConst, 4,
                        (const int32_t*)pCast->m_hitsAccumulate.m_rwView.m_00);
            if (MeshRay_FrameSettings(pFrame)[0x3ca]) {
                sub_0b30010(pCtx, (const uint32_t*)pCast->m_debugHitCount, 0,
                            (const int32_t*)pCast->m_hitsAccumulate.m_rwView.m_00);
                sub_0b2ffa0(pCtx, pCast->m_debugHitAccumulate, pCast->m_hitsAccumulate.m_pMemory);
            }
            sub_0b30860(pCtx);
            sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x310));
            sub_0b31df0(pCtx, 0, 1, &pCast->m_rayGatherConst);
            void* hitsUav = (void*)pCast->m_hits.m_rwView.m_00;
            sub_0b32230(pCtx, 0, 1, &hitsUav);
            void* views[4] = { (void*)pCast->m_hitsAccumulate.m_view.m_00, NULL, NULL, NULL };
            sub_0b32210(pCtx, 0, 4, views);
            void* pLabel = NULL;
            sub_0b30340(pCtx, 1, 1, 1, &pLabel);
            sub_0b30710(pCtx, pLabel);
            hitsUav = NULL;
            sub_0b32230(pCtx, 0, 1, &hitsUav);
            views[0] = NULL;
            sub_0b32210(pCtx, 0, 1, views);
            sub_0b30870(pCtx);
            sub_0b2ffa0(pCtx, pCast->m_hitFeedback, pCast->m_hits.m_pMemory);
            sub_0b30570(pCtx);
            // The copies read back the results (into m_results, m_totalHits and the +0x11d8
            // block); sub_0b30690's third parameter is named 'src' in its own TU [V 0xb5c889].
            const uint8_t* s = MeshRay_FrameSettings(pFrame);
            if (!s[0x3a9] || s[0x3c8]) {
                sub_0b30690(pCtx, pCast->m_hitFeedback, (uint64_t)(uintptr_t)pCast->m_results, 0x400);
                s = MeshRay_FrameSettings(pFrame);
                if (s[0x3ca] && pCast->m_11d8) {
                    sub_0b30690(pCtx, pCast->m_debugHitCount, (uint64_t)(uintptr_t)&pCast->m_totalHits, 4);
                    sub_0b30690(pCtx, pCast->m_debugHitAccumulate, (uint64_t)(uintptr_t)pCast->m_11d8, 0x2000);
                }
            }
            Unk_JobHandle* const pDone = sub_0c6a5e0("", 0, "", 1);
            pCast->m_pGpuDone = (Unk_MeshRayGpuDone*)pDone;
            sub_0b30960(pCtx, pDone, 0, 0);

            const int32_t t = pImpl->m_pendingTail;
            ++pImpl->m_pendingCount;
            pImpl->m_pendingTail = (t + 1 == pImpl->m_pendingCapacity) ? 0 : t + 1;
            pImpl->m_pPending[t] = pCast;
            // Reset the implementation's job counter (+0x20 of the handle) when it is negative or
            // has reached 99999 [V 0xb5c968..0xb5c98d].
            Unk_JobHandle* const pCounter = pImpl->m_pCounter;
            volatile int64_t* const pValue = (volatile int64_t*)((uint8_t*)pCounter + 0x20);
            if (*pValue < 0 || !(*pValue < 0x1869f)) {
                __sync_lock_test_and_set(pValue, (int64_t)0);
                sub_0c6a820(pCounter, 0);
            }
            Unk_SpinLockRelease(&pImpl->m_lock.m_word);
            return;
        }
    }

    const int32_t t = pImpl->m_freeTail;
    ++pImpl->m_freeCount;
    pImpl->m_freeTail = (t + 1 == pImpl->m_freeCapacity) ? 0 : t + 1;
    pImpl->m_pFree[t] = pCast;
    Unk_SpinLockRelease(&pImpl->m_lock.m_word);
}

// @func 0x00b5c9f0
// Queues a ray request in queue 'layers'; a full queue drops its oldest request.  Requests are
// ignored while g_181a770+0x3a8 is set, unless bit 3 of 'b' is set and g_181a770+0xa6c is set.
void sub_0b5c9f0(void* pQueue, const Unk_Vec4* pStart, const Unk_Vec4* pEnd, uint32_t a, uint32_t b,
                 uint32_t layers, Unk_CastCallback cb, void* pUser)
{
    (void)pQueue;
    if (g_181a770[0x3a8] && (!(b & 8) || !g_181a770[0xa6c]))
        return;

    static Unk_MeshRayPushLock s_lock;
    Unk_SpinLockAcquire(&s_lock.m_word);
    Unk_MeshRayCasterImpl* impl = g_1a53a10;
    Unk_SpinLockAcquire(&impl->m_lock.m_word);

    const __m128 start = pStart->m;
    const __m128 end = pEnd->m;
    const __m128 d = _mm_sub_ps(end, start);
    const __m128 rs = UnkV_RsqrtNR(UnkV_Dot3(d, d));
    uint8_t user[0x90];   // copied uninitialised when pUser is NULL (original behaviour)
    if (pUser)
        memcpy(user, pUser, sizeof(user));

    Unk_MeshRayQueue& q = impl->m_queues[(int32_t)layers];
    if (q.m_count == q.m_capacity) {
        --q.m_count;
        if (++q.m_head - q.m_capacity >= 0)
            q.m_head -= q.m_capacity;
    }
    ++q.m_count;
    const int32_t w = q.m_tail;
    q.m_tail = (w + 1 == q.m_capacity) ? 0 : w + 1;
    Unk_MeshRayRequest& r = q.m_pEntries[w];
    r.m_start = start;
    r.m_end = end;
    r.m_dir = _mm_mul_ps(d, rs);
    r.m_30 = a;
    r.m_34 = b;
    r.m_callback = cb;
    memcpy(r.m_user, user, sizeof(user));

    Unk_SpinLockRelease(&impl->m_lock.m_word);
    Unk_SpinLockRelease(&s_lock.m_word);
}

// @func 0x00b5ccf0
void sub_0b5ccf0(uint8_t* p)
{
    (void)p;
    sub_0b5cd00(g_1a53a10);
}

// @func 0x00b5cd00
// Hands every cast whose GPU work has finished to HandleResults, in order, and puts it back on
// the free list.  Stops at the first empty slot or busy cast.
void sub_0b5cd00(Unk_MeshRayCasterImpl* pImpl)
{
    Unk_SpinLockAcquire(&pImpl->m_lock.m_word);
    while (pImpl->m_pendingCount != 0) {
        const int32_t head = pImpl->m_pendingHead;
        if (!pImpl->m_pPending[head % pImpl->m_pendingCapacity])
            break;
        if (pImpl->m_pPending[head % pImpl->m_pendingCapacity]->m_pGpuDone->m_20 != 0)
            break;
        --pImpl->m_pendingCount;
        const int32_t next = head + 1;
        pImpl->m_pendingHead = next - (next < pImpl->m_pendingCapacity ? 0 : pImpl->m_pendingCapacity);
        // Original indexes the array with the unreduced head here (head < capacity by
        // construction, so it equals the slot tested above).
        Unk_MeshRayCast* pCast = pImpl->m_pPending[head];
        sub_0b5b1e0(pImpl, pCast);
        const int32_t t = pImpl->m_freeTail;
        ++pImpl->m_freeCount;
        pImpl->m_freeTail = (t + 1 == pImpl->m_freeCapacity) ? 0 : t + 1;
        pImpl->m_pFree[t] = pCast;
    }
    Unk_SpinLockRelease(&pImpl->m_lock.m_word);
}

// @func 0x00b5ce20
uint32_t sub_0b5ce20(uint8_t* p)
{
    (void)p;
    uint32_t n = 0;
    for (int32_t i = 0; i < 5; ++i)
        n += g_1a53a10->m_queues[i].m_count;
    return n;
}

// @func 0x00b5ce50
// Empty; no callers, arguments unknown (UNRESOLVED).
void sub_0b5ce50(void)
{
}

// ---------------------------------------------------------------------------
// CastRequestedRays (0xb5ce60, render-62).  File-local views of what it reads; offsets [V].
// ---------------------------------------------------------------------------

// Geo group of a level's background ('.\ndlib/render/ngen/geo-group.h'): mesh instance table.
struct Unk_MeshRayGeoGroup
{
    uint8_t        pad_00[8];
    int32_t        m_numMeshInstances;   // +0x08 [N 'm_numMeshInstances']
    uint8_t        pad_0c[4];
    Unk_NgenMesh** m_ppMeshes;           // +0x10
};
struct Unk_MeshRayBg
{
    uint8_t              pad_00[0x10];
    Unk_MeshRayGeoGroup* m_pGeo;         // +0x10
};
// Entry of the frame's level table (Unk_FrameParams +0x1c0).  The first 0xd0 bytes are the
// layout of unk/level.h's Unk_LevelFrame (the entry is handed to CastRayAgainstPrimitiveTree as
// its frame) [V 0xb5d3f7].
struct Unk_MeshRayLevel
{
    uint8_t        pad_00[0x90];
    Locator        m_loc90;              // +0x90
    Locator        m_locB0;              // +0xb0 render-frame copy [I]
    uint8_t        pad_d0[0x20];
    Unk_MeshRayBg* m_pBg;                // +0xf0
    uint8_t        pad_f8[8];
    uint32_t       m_id;                 // +0x100 three ids are skipped [V 0xb5d191]
    uint8_t        pad_104[4];
    const char*    m_name;               // +0x108 printed with '%s'
    uint8_t        pad_110[0xc];
    uint16_t       m_flags11c;           // +0x11c
    uint8_t        pad_11e[2];
    uint16_t       m_flags120;           // +0x120 read instead of +0x11c in a render-frame job
    uint8_t        pad_122[0x2e];
    void*          m_pKdTree;            // +0x150 primitive kd-tree (Unk_MeshPrimTree)
};
static_assert(offsetof(Unk_MeshRayLevel, m_pBg) == 0xf0, "Unk_MeshRayLevel");
static_assert(offsetof(Unk_MeshRayLevel, m_flags11c) == 0x11c, "Unk_MeshRayLevel");
static_assert(offsetof(Unk_MeshRayLevel, m_pKdTree) == 0x150, "Unk_MeshRayLevel");

// Fifth argument of CastRequestedRays: a counted list of foreground instances [V 0xb5e9aa,
// 0xb5ea92].
struct Unk_MeshRayFgList
{
    uint32_t        m_count;
    uint8_t         pad_04[4];
    Unk_FgInstance* m_items[];           // +0x08
};

int32_t sub_0b5f530(const Unk_MeshRayHit* a, const Unk_MeshRayHit* b);   // defined below
void sub_0b5f550(Unk_MeshRayHit* arr, uint32_t n, int32_t (*cmp)(const Unk_MeshRayHit*, const Unk_MeshRayHit*),
                 int32_t* istack, uint32_t bufferSize);                  // defined below

// High-water marks of the implementation (+0x182e0, declared there as m_182e0[4] / m_18300):
// the dispatch count (signed compare) and the eight statistics (unsigned compares)
// [V 0xb5f300..0xb5f3ba].
struct Unk_MeshRayHighWater
{
    int32_t          m_numDispatches;    // +0x182e0
    Unk_MeshRayStats m_stats;            // +0x182e4 .. +0x18303
};

// 'ndjob::IsRenderFrameJob()' [N assert text]: the same test as CastRayAgainstPrimitiveTree's.
static inline bool MeshRay_IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

static inline uint16_t* MeshRay_LevelFlags(Unk_MeshRayLevel* pLevel)
{
    return MeshRay_IsRenderFrameJob() ? &pLevel->m_flags120 : &pLevel->m_flags11c;
}

// The three level ids that are never cast against (UNRESOLVED: string ids of unknown names).
static inline bool MeshRay_IsSkippedLevel(const Unk_MeshRayLevel* pLevel)
{
    const uint32_t id = pLevel->m_id;
    return id == 0x852ff270 || id == 0x1ad3445f || id == 0x4240ef2e;
}

// Second settings block of the frame parameters (+0xf0): +0xa6 skips the levels, +0xa7 the
// foreground [V 0xb5d06a, 0xb5e7b4].
static inline const uint8_t* MeshRay_FrameSettingsF0(const void* pFrame)
{
    return *(const uint8_t* const*)((const uint8_t*)pFrame + 0xf0);
}

static inline Unk_MeshRayLevel* MeshRay_GetLevel(Unk_FrameParams* rf, volatile int64_t* pLock, int64_t i)
{
    FrameReadAcquire(pLock);
    Unk_MeshRayLevel* const pLevel = ((Unk_MeshRayLevel**)((uint8_t*)rf + 0x1c0))[i];
    FrameReadRelease(pLock);
    return pLevel;
}

// GetMeshInstance, inlined from '.\ndlib/render/ngen/geo-group.h' line 0x8d.
static inline Unk_NgenMesh* MeshRay_GetMeshInstance(const Unk_MeshRayGeoGroup* pGeo, int64_t iMeshInstance)
{
    RECON_ASSERTF(iMeshInstance < pGeo->m_numMeshInstances, "iMeshInstance < m_numMeshInstances",
                  ".\\ndlib/render/ngen/geo-group.h", "GetMeshInstance", 0x8d,
                  "Requesting mesh instance %d, but only %d instances in geo group!", (int32_t)iMeshInstance,
                  pGeo->m_numMeshInstances);
    return pGeo->m_ppMeshes[iMeshInstance];
}

// Foreground instance fields: flags +0x198, embedded mesh +0x1a0 (as HandleResults).
static inline uint32_t MeshRay_FgFlags(const Unk_FgInstance* pInst)
{
    return *(const uint32_t*)(pInst->m_bytes + 0x198);
}
static inline Unk_NgenMesh* MeshRay_FgMesh(Unk_FgInstance* pInst)
{
    return (Unk_NgenMesh*)(pInst->m_bytes + 0x1a0);
}
// Instance filter: with flag 0x200, only requests whose flags share bit 3 or (flag 0x4000 of the
// instance) bit 4 are cast; the bits are also passed to 0xb78460 [V 0xb5eaa8, 0xb5f093].
static inline uint32_t MeshRay_FgFilterBits(uint32_t instFlags)
{
    return ((instFlags >> 10) & 0x10) | 8;
}

// Second half of MeshRayLocatorInverse for explicit rows (r0..r2, translation t) [V 0xb5da12].
static inline void MeshRayRowsInverse(Unk_Mat44* pOut, __m128 r0, __m128 r1, __m128 r2, __m128 t)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 n0 = MeshRayCross(r1, r2);
    const __m128 n1 = MeshRayCross(r2, r0);
    const __m128 n2 = MeshRayCross(r0, r1);
    const __m128 negT = _mm_sub_ps(zero, t);
    const __m128 rdet = _mm_blend_ps(UnkV_RecipNR(UnkV_Dot3(r2, n2)), zero, 8);
    const __m128 lo = _mm_unpacklo_ps(n0, n1);
    const __m128 hi = _mm_unpackhi_ps(n0, n1);
    const __m128 c0 = _mm_shuffle_ps(lo, n2, 0x04);
    const __m128 c1 = _mm_shuffle_ps(lo, n2, 0x1e);
    const __m128 c2 = _mm_shuffle_ps(hi, n2, 0x24);
    __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), c0), _mm_mul_ps(UnkV_Splat1(negT), c1));
    tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), c2), tr);
    pOut->row[0] = Unk_Vec4(_mm_mul_ps(c0, rdet));
    pOut->row[1] = Unk_Vec4(_mm_mul_ps(c1, rdet));
    pOut->row[2] = Unk_Vec4(_mm_mul_ps(c2, rdet));
    pOut->row[3] = Unk_Vec4(_mm_add_ps(_mm_mul_ps(tr, rdet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
}

// Inverse of a mesh's transform rows (+0x10..+0x40).
static inline void MeshRayMeshInverse(Unk_Mat44* pOut, const Unk_NgenMesh* pMesh)
{
    MeshRayRowsInverse(pOut, UnkR_Load(pMesh->m_10[0]), UnkR_Load(pMesh->m_10[1]), UnkR_Load(pMesh->m_10[2]),
                       UnkR_Load(pMesh->m_10[3]));
}

// Row-matrix direction transform: z row2 + (x row0 + y row1).
static inline __m128 MeshRayMulDir(const Unk_Mat44& m, __m128 p)
{
    const __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m.row[0].m), _mm_mul_ps(UnkV_Splat1(p), m.row[1].m));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m.row[2].m), r);
}

// a * b for row matrices whose last column is (0, 0, 0, 1) [V 0xb5daee..0xb5dba9].
static inline void MeshRayConcat(Unk_Mat44* pOut, const Unk_Mat44& a, const Unk_Mat44& b)
{
    pOut->row[0] = Unk_Vec4(MeshRayMulDir(b, a.row[0].m));
    pOut->row[1] = Unk_Vec4(MeshRayMulDir(b, a.row[1].m));
    pOut->row[2] = Unk_Vec4(MeshRayMulDir(b, a.row[2].m));
    pOut->row[3] = Unk_Vec4(MeshRayMulPoint(b, a.row[3].m));
}

static inline bool MeshRayAllLessEq(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmple_ps(a, b)) == 0xf;
}

// True when one of the cast's rays, taken into the box's space by m, crosses the box: the
// segment test of tu_1483.cpp and enter <= 1, exit >= 0 (as kd-tree.cpp's box test).
static inline bool MeshRayAnyRayHitsBox(const Unk_MeshRayCast* pCast, uint32_t numRays, const Unk_Mat44& m,
                                        const Unk_BgAabb* pBox)
{
    for (uint64_t j = 0; j < numRays; ++j) {
        const Unk_MeshRayRequest& r = pCast->m_requests[j];
        Unk_Vec4f start, end, tEnter, tExit;
        UnkR_Store(start, MeshRayMulPoint(m, r.m_start.m));
        UnkR_Store(end, MeshRayMulPoint(m, r.m_end.m));
        if (sub_0c6dbb0(pBox, &start, &end, &tEnter, &tExit) && MeshRayAllLessEq(UnkR_Load(tEnter), g_1aa4940) &&
            MeshRayAllLessEq(g_1aa4930, UnkR_Load(tExit)))
            return true;
    }
    return false;
}

static inline void MeshRay_CountDispatch(Unk_MeshRayCast* pCast, int32_t n)
{
    pCast->m_d20 += n;
    pCast->m_numDispatches = pCast->m_d20;
}

// QuickSort front end of '.\corelib/util/bigsort.h' (inlined): nothing for fewer than two
// elements; the index stack comes from the scoped temp allocator and is sized in bytes of the
// array while 0xb5f550 compares it in elements (original).
static inline void MeshRay_SortHits(Unk_MeshRayHit* pHits, uint32_t n)
{
    if (n < 2)
        return;
    ScopedTempAllocator alloc("", 0, "");
    const uint64_t bufferSize = (uint64_t)n * sizeof(Unk_MeshRayHit);
    int32_t* const istack = (int32_t*)new uint8_t[bufferSize];
    sub_0b5f550(pHits, n, sub_0b5f530, istack, (uint32_t)bufferSize);
}

// @func 0x00b5ce60
// CastRequestedRays [N assert function]: finds the meshes the cast's rays may hit and issues
// their GPU ray-cast passes (0xb78460), or, with the frame setting +0x3b1 / +0x3b0, casts the
// rays through the foreground / level kd-trees in jobs (CastRayAgainstPrimitiveTree) and then
// dispatches the hit meshes with their hit sub-meshes.  Updates the cast's statistics and the
// implementation's high-water marks and prints both when the setting +0x3c8 is on.
//   Levels (skipped with settings F0 +0xa6): each level of the frame (skipping three ids and
//   levels whose flags say so) either queues one tree cast per ray (+0x3b0; a level without a
//   kd-tree is reported once), or tests each mesh's box (+0x3b3: each sub-mesh's box) against
//   the rays taken into the mesh's local space.
//   Foreground (skipped with settings F0 +0xa7): the kd-tree of g_17a8d00 (+0x4e0) with +0x3b1,
//   otherwise the instances of pFgList, box-tested as above.
void sub_0b5ce60(Unk_MeshRayCasterImpl* pImpl, Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2,
                 Unk_MeshRayCast* pCast, void* a)
{
    const Unk_MeshRayFgList* const pFgList = (const Unk_MeshRayFgList*)a;
    RECON_ASSERT((uint32_t)pCast->m_numRays <= 0x10, "raycast.m_numRequests <= MeshRayCaster::kMaxRaysPerFrame",
                 s_file, "CastRequestedRays", 0x1b5);
    Unk_FrameParams* const rf = pCast->m_pRenderFrameParams;
    const Unk_NgenRayCastOwner* const pOwner = (const Unk_NgenRayCastOwner*)rf;
    memset(&pCast->m_stats, 0, sizeof(pCast->m_stats));
    volatile int64_t* const pLock = FrameLevelLock(rf);
    FrameReadAcquire(pLock);
    const uint32_t numLevels = *(const uint32_t*)((const uint8_t*)rf + 0x340);
    FrameReadRelease(pLock);

    Unk_MeshTreeRayCast* const pTreeCasts = (Unk_MeshTreeRayCast*)pImpl->m_pScratch;
    Unk_JobDesc* const pJobs = (Unk_JobDesc*)pImpl->m_pScratchF500;
    Unk_MeshRayHit* const pHits = (Unk_MeshRayHit*)pImpl->m_pScratch1b900;
    volatile int64_t numHits;
    __sync_lock_test_and_set(&numHits, (int64_t)0);
    Unk_JobHandle* pTreeJobs = NULL;
    Unk_JobHandle* pRebuildJob = NULL;

    uint32_t reqFlags = 0;
    for (int64_t i = 0; i < pCast->m_numRays; ++i)
        reqFlags |= pCast->m_requests[i].m_34;

    if (MeshRay_FrameSettings(rf)[0x3b1]) {
        Unk_JobDesc desc = { RebuildForegroundKdTree, (uint64_t)(uintptr_t)&g_17a8d00, { 0, 0, 0, 0, 0 }, 0 };
        sub_0c6ad30(&desc, 1, &pRebuildJob, "", 0, "", 3, 0x3f);
    }

    uint32_t numTreeRayCasts = 0;
    if (!MeshRay_FrameSettingsF0(rf)[0xa6]) {
        for (uint32_t i = 0; i < numLevels; ++i) {
            Unk_MeshRayLevel* const pLevel = MeshRay_GetLevel(rf, pLock, (int32_t)i);
            if (pLevel == NULL || MeshRay_IsSkippedLevel(pLevel))
                continue;
            if (pLevel->m_pBg == NULL || pLevel->m_pBg->m_pGeo == NULL || pLevel->m_pBg->m_pGeo->m_numMeshInstances == 0)
                continue;
            const uint16_t levelFlags = *MeshRay_LevelFlags(pLevel);
            if ((levelFlags & 0x600) == 0x600)
                continue;
            if ((levelFlags & 0x46) != 2)
                continue;
            if (!(reqFlags & 8) && (levelFlags & 0x80))
                continue;

            const uint8_t* const s = MeshRay_FrameSettings(rf);
            if (s[0x3b0]) {
                // Tree casts against the level's kd-tree.
                void* const pTree = pLevel->m_pKdTree;
                if (pTree != NULL) {
                    for (uint32_t j = 0; j < (uint32_t)pCast->m_numRays; ++j) {
                        const uint32_t idx = numTreeRayCasts + j;
                        RECON_ASSERT(idx < 0x310, "numTreeRayCasts < kMaxTreeRayCasts", s_file, "CastRequestedRays",
                                     0x1fd);
                        Unk_MeshTreeRayCast& c = pTreeCasts[idx];
                        c.m_start = pCast->m_requests[j].m_start;
                        c.m_end = pCast->m_requests[j].m_end;
                        c.m_levelId = (int32_t)i;
                        c.m_24 = 0;
                        c.m_maxHits = (uint32_t)pImpl->m_numScratch24;
                        c.m_pTree = pTree;
                        c.m_pNumHits = &numHits;
                        c.m_pHits = pHits;
                        c.m_pFrame = (Unk_LevelFrame*)pLevel;
                        Unk_JobDesc& job = pJobs[idx];
                        job.field_00 = CastRayAgainstPrimitiveTree;
                        job.field_08 = (uint64_t)(uintptr_t)&c;
                        memset(job.field_10, 0, sizeof(job.field_10));
                        job.field_38 = 0;
                        ++pCast->m_stats.m_bgTreeCasts;
                    }
                    numTreeRayCasts += pCast->m_numRays;
                } else if (!(*MeshRay_LevelFlags(pLevel) & 0x4000)) {
                    // No kd-tree: report it once (flag 0x4000 of +0x11c).  The id test repeats the
                    // one above, so it is always true here (original).
                    const bool notSkipped = !MeshRay_IsSkippedLevel(pLevel);
                    RECON_ASSERT(MeshRay_IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", s_file, "CastRequestedRays",
                                 0x21c);
                    const uint16_t f = *MeshRay_LevelFlags(pLevel);
                    pLevel->m_flags11c |= 0x4000;
                    if (notSkipped && !(f & 0x80) && !(f & 0x40)) {
                        sub_0c84610(3);
                        sub_0c84640("MeshRayCaster: Background level '%s' has no kd-tree -- IT WILL BE IGNORED FOR "
                                    "MESH RAY CASTING!!!\n",
                                    pLevel->m_name);
                    }
                }
                continue;
            }

            Unk_MeshRayBg* const pBg = pLevel->m_pBg;
            const int32_t numMeshes = pBg->m_pGeo->m_numMeshInstances;
            if (!s[0x3b3]) {
                // Whole meshes: dispatch each mesh whose box one of the rays crosses.
                const Locator& loc = MeshRay_IsRenderFrameJob() ? pLevel->m_locB0 : pLevel->m_loc90;
                if (numMeshes > 0) {
                    Unk_Mat44 levelInv;
                    MeshRayLocatorInverse(&levelInv, loc);
                    for (int64_t k = 0; k < numMeshes; ++k) {
                        Unk_NgenMesh* const pMesh = MeshRay_GetMeshInstance(pBg->m_pGeo, k);
                        if (!(*((const uint8_t*)pMesh + 0xc8) & 8))
                            continue;
                        ++pCast->m_stats.m_bgTotal;
                        Unk_BgAabb box;
                        box.m_min = pMesh->m_90;
                        box.m_max = pMesh->m_a0;
                        Unk_Mat44 meshInv, m;
                        MeshRayMeshInverse(&meshInv, pMesh);
                        MeshRayConcat(&m, levelInv, meshInv);
                        if (MeshRayAnyRayHitsBox(pCast, pCast->m_numRays, m, &box)) {
                            const int32_t n = sub_0b78460(pMesh, pCtx, pCtx2, pOwner, (void*)pCast->m_inputRay.m_view.m_00,
                                                          (void*)pCast->m_hitsAccumulate.m_rwView.m_00, pCast->m_d20, 0x80,
                                                          pCast->m_numRays, (int32_t)i, (int32_t)k, 0, 0, NULL);
                            MeshRay_CountDispatch(pCast, n);
                            ++pCast->m_stats.m_bgDispatched;
                            pCast->m_stats.m_bgCasts += n;
                        }
                    }
                }
            } else {
                // Sub-meshes: dispatch each mesh with the sub-meshes whose box a ray crosses.
                const Locator& locRef = MeshRay_IsRenderFrameJob() ? pLevel->m_locB0 : pLevel->m_loc90;
                const Locator loc = locRef;
                int32_t maxSubMeshes = 0;
                for (int64_t k = 0; k < numMeshes; ++k) {
                    const Unk_NgenMesh* const pMesh = MeshRay_GetMeshInstance(pBg->m_pGeo, k);
                    if ((*((const uint8_t*)pMesh + 0xc8) & 8) && maxSubMeshes < pMesh->m_150)
                        maxSubMeshes = pMesh->m_150;
                }
                ScopedTempAllocator alloc("", 0, "");
                int32_t* const pSubs = new int32_t[maxSubMeshes];
                if (numMeshes > 0) {
                    Unk_Mat44 levelInv;
                    MeshRayLocatorInverse(&levelInv, loc);
                    for (int64_t k = 0; k < numMeshes; ++k) {
                        Unk_NgenMesh* const pMesh = MeshRay_GetMeshInstance(pBg->m_pGeo, k);
                        if (!(*((const uint8_t*)pMesh + 0xc8) & 8))
                            continue;
                        ++pCast->m_stats.m_bgTotal;
                        Unk_Mat44 meshInv, m;
                        MeshRayMeshInverse(&meshInv, pMesh);
                        MeshRayConcat(&m, levelInv, meshInv);
                        const int32_t numSubMeshes = pMesh->m_150;
                        Unk_BgAabb box;
                        box.m_min = pMesh->m_90;
                        box.m_max = pMesh->m_a0;
                        // The mesh box is tested (stopping at the first hit) but the result is not
                        // used (original) [V 0xb5e45e, 0xb5e46d both reach 0xb5e473].
                        MeshRayAnyRayHitsBox(pCast, pCast->m_numRays, m, &box);
                        if (numSubMeshes <= 0)
                            continue;
                        int32_t numSubs = 0;
                        for (int32_t sm = 0; sm < numSubMeshes; ++sm) {
                            const uint8_t* const pSub = (const uint8_t*)pMesh->m_158 + (int64_t)sm * 0x390;
                            if (pSub == NULL)
                                continue;
                            Unk_BgAabb subBox;
                            subBox.m_min = *(const Unk_Vec4f*)(pSub + 0x300);
                            subBox.m_max = *(const Unk_Vec4f*)(pSub + 0x310);
                            if (MeshRayAnyRayHitsBox(pCast, pCast->m_numRays, m, &subBox))
                                pSubs[numSubs++] = sm;
                        }
                        if (numSubs > 0) {
                            const int32_t n = sub_0b78460(pMesh, pCtx, pCtx2, pOwner, (void*)pCast->m_inputRay.m_view.m_00,
                                                          (void*)pCast->m_hitsAccumulate.m_rwView.m_00, pCast->m_d20, 0x80,
                                                          pCast->m_numRays, (int32_t)i, (int32_t)k, 0, numSubs, pSubs);
                            MeshRay_CountDispatch(pCast, n);
                            ++pCast->m_stats.m_bgDispatched;
                            pCast->m_stats.m_bgCasts += n;
                        }
                    }
                }
            }
        }
    }

    if (!MeshRay_FrameSettingsF0(rf)[0xa7]) {
        if (pRebuildJob != NULL)
            sub_0c6b090(pRebuildJob, 0, 0);
        void* const pFgTree = g_17a8d00.m_4e0;
        if (pFgTree != NULL && MeshRay_FrameSettings(rf)[0x3b1]) {
            // Tree casts against the foreground kd-tree.  m_levelId is -1, which fails
            // PrimTreeRayHit's level-id assert (original).
            for (uint32_t j = 0; j < (uint32_t)pCast->m_numRays; ++j) {
                const uint32_t idx = numTreeRayCasts + j;
                RECON_ASSERT(idx < 0x310, "numTreeRayCasts < kMaxTreeRayCasts", s_file, "CastRequestedRays", 0x2d3);
                Unk_MeshTreeRayCast& c = pTreeCasts[idx];
                c.m_start = pCast->m_requests[j].m_start;
                c.m_end = pCast->m_requests[j].m_end;
                c.m_levelId = -1;
                c.m_24 = 0;
                c.m_maxHits = (uint32_t)pImpl->m_numScratch24;
                c.m_pTree = pFgTree;
                c.m_pNumHits = &numHits;
                c.m_pHits = pHits;
                c.m_pFrame = NULL;
                Unk_JobDesc& job = pJobs[idx];
                job.field_00 = CastRayAgainstPrimitiveTree;
                job.field_08 = (uint64_t)(uintptr_t)&c;
                memset(job.field_10, 0, sizeof(job.field_10));
                job.field_38 = 0;
                ++pCast->m_stats.m_fgTreeCasts;
            }
            numTreeRayCasts += pCast->m_numRays;
        } else {
            for (uint32_t si = 0; si < pFgList->m_count; ++si) {
                Unk_FgInstance* const pInst = pFgList->m_items[si];
                const uint32_t instFlags = MeshRay_FgFlags(pInst);
                if (instFlags & 7)
                    continue;
                uint32_t filterBits = 0;
                if (instFlags & 0x200) {
                    filterBits = MeshRay_FgFilterBits(instFlags);
                    if (!(filterBits & reqFlags))
                        continue;
                }
                ++pCast->m_stats.m_fgTotal;
                Unk_NgenMesh* const pMesh = MeshRay_FgMesh(pInst);
                Unk_BgAabb box;
                box.m_min = pMesh->m_90;
                box.m_max = pMesh->m_a0;
                Unk_Mat44 meshInv;
                MeshRayMeshInverse(&meshInv, pMesh);
                if (MeshRayAnyRayHitsBox(pCast, pCast->m_numRays, meshInv, &box)) {
                    const int32_t n = sub_0b78460(pMesh, pCtx, pCtx2, pOwner, (void*)pCast->m_inputRay.m_view.m_00,
                                                  (void*)pCast->m_hitsAccumulate.m_rwView.m_00, pCast->m_d20, 0x80,
                                                  pCast->m_numRays, -1,
                                                  (int32_t)(pInst - g_17a8d00.m_head.m_pInstances), filterBits, 0,
                                                  NULL);
                    MeshRay_CountDispatch(pCast, n);
                    ++pCast->m_stats.m_fgDispatched;
                    pCast->m_stats.m_fgCasts += n;
                }
            }
        }
    }

    if (numTreeRayCasts != 0) {
        if (MeshRay_FrameSettings(rf)[0x3b2]) {
            sub_0c6ad30(pJobs, numTreeRayCasts, &pTreeJobs, "", 0, "", 3, 0x3f);
        } else {
            for (uint32_t j = 0; j < numTreeRayCasts; ++j)
                pJobs[j].field_00(pJobs[j].field_08);
        }
        if (pTreeJobs != NULL)
            sub_0c6b090(pTreeJobs, 0, 0);

        // Group the sorted hits by (level, object) and dispatch each mesh with its distinct hit
        // primitives as the sub-mesh list.
        const int32_t numHitsFound = (int32_t)numHits;
        if (numHitsFound != 0) {
            MeshRay_SortHits(pHits, (uint32_t)numHitsFound);
            int32_t next;
            for (int32_t first = 0; first < numHitsFound; first = next) {
                const int32_t levelId = pHits[first].m_levelId;
                const int32_t objIndex = pHits[first].m_objIndex;
                int32_t last = first;
                while (last + 1 < numHitsFound && pHits[last + 1].m_levelId == levelId &&
                       pHits[last + 1].m_objIndex == objIndex)
                    ++last;
                next = last + 1;

                Unk_MeshRayBg* pBg = NULL;
                Unk_FgInstance* pFgInst = NULL;
                if (levelId >= 0)
                    pBg = MeshRay_GetLevel(rf, pLock, levelId)->m_pBg;   // level not NULL-checked (original)
                else
                    pFgInst = &g_17a8d00.m_head.m_pInstances[(uint32_t)objIndex];
                if (!((levelId >= 0 && pBg != NULL) || (levelId < 0 && pFgInst != NULL)))
                    continue;

                Unk_NgenMesh* pMesh;
                uint32_t filterBits = 0;
                if (levelId >= 0) {
                    pMesh = MeshRay_GetMeshInstance(pBg->m_pGeo, objIndex);
                } else {
                    const uint32_t instFlags = MeshRay_FgFlags(pFgInst);
                    pMesh = MeshRay_FgMesh(pFgInst);
                    if (instFlags & 0x200) {
                        filterBits = MeshRay_FgFilterBits(instFlags);
                        if (!(filterBits & reqFlags))
                            continue;
                    }
                }

                ScopedTempAllocator alloc("", 0, "");
                int32_t* const pSubs = new int32_t[next - first];
                int32_t numSubs = 0;
                for (int32_t t = first; t <= last; ++t) {
                    const int32_t prim = pHits[t].m_primIndex;
                    pSubs[numSubs++] = prim;
                    while (t < last && pHits[t + 1].m_primIndex == prim)
                        ++t;
                }
                const int32_t n = sub_0b78460(pMesh, pCtx, pCtx2, pOwner, (void*)pCast->m_inputRay.m_view.m_00,
                                              (void*)pCast->m_hitsAccumulate.m_rwView.m_00, pCast->m_d20, 0x80,
                                              pCast->m_numRays, levelId, objIndex, filterBits, numSubs, pSubs);
                MeshRay_CountDispatch(pCast, n);
                if (levelId >= 0) {
                    pCast->m_stats.m_bgCasts += n;
                    ++pCast->m_stats.m_bgDispatched;
                } else {
                    pCast->m_stats.m_fgCasts += n;
                    ++pCast->m_stats.m_fgDispatched;
                }
            }
        }
    }

    // High-water marks.  m_numDispatches is not reset per cast, so a cast without dispatches
    // reports the value of the cast slot's previous use (original).
    Unk_MeshRayHighWater& hw = *(Unk_MeshRayHighWater*)pImpl->m_182e0;
    const Unk_MeshRayStats& st = pCast->m_stats;
    if (hw.m_numDispatches < pCast->m_numDispatches)
        hw.m_numDispatches = pCast->m_numDispatches;
    if (hw.m_stats.m_fgDispatched < st.m_fgDispatched)
        hw.m_stats.m_fgDispatched = st.m_fgDispatched;
    if (hw.m_stats.m_fgTotal < st.m_fgTotal)
        hw.m_stats.m_fgTotal = st.m_fgTotal;
    if (hw.m_stats.m_fgCasts < st.m_fgCasts)
        hw.m_stats.m_fgCasts = st.m_fgCasts;
    if (hw.m_stats.m_fgTreeCasts < st.m_fgTreeCasts)
        hw.m_stats.m_fgTreeCasts = st.m_fgTreeCasts;
    if (hw.m_stats.m_bgDispatched < st.m_bgDispatched)
        hw.m_stats.m_bgDispatched = st.m_bgDispatched;
    if (hw.m_stats.m_bgTotal < st.m_bgTotal)
        hw.m_stats.m_bgTotal = st.m_bgTotal;
    if (hw.m_stats.m_bgCasts < st.m_bgCasts)
        hw.m_stats.m_bgCasts = st.m_bgCasts;
    if (hw.m_stats.m_bgTreeCasts < st.m_bgTreeCasts)
        hw.m_stats.m_bgTreeCasts = st.m_bgTreeCasts;

    if (MeshRay_FrameSettings(rf)[0x3c8]) {
        sub_0c84610(4);
        sub_0c84640("Mesh Raycast Stats: %d dispatches: Fg: %d of %d (%d casts, %d tree casts) Bg: %d of %d (%d casts, "
                    "%d tree casts)\n        HIGH WATER: %d dispatches: Fg: %d of %d (%d casts, %d tree casts) Bg: %d "
                    "of %d (%d casts, %d tree casts)\n",
                    pCast->m_numDispatches, st.m_fgDispatched, st.m_fgTotal, st.m_fgCasts, st.m_fgTreeCasts,
                    st.m_bgDispatched, st.m_bgTotal, st.m_bgCasts, st.m_bgTreeCasts, hw.m_numDispatches,
                    hw.m_stats.m_fgDispatched, hw.m_stats.m_fgTotal, hw.m_stats.m_fgCasts, hw.m_stats.m_fgTreeCasts,
                    hw.m_stats.m_bgDispatched, hw.m_stats.m_bgTotal, hw.m_stats.m_bgCasts, hw.m_stats.m_bgTreeCasts);
        sub_0c84610(4);
        sub_0c84640("HIGH WATER KD PERF: %d nodes visited, %d prims visited, %d callbacks (%g us/ray avg.)\n",
                    g_1b768c4.m_nodes, g_1b768c4.m_tests, g_1b768c4.m_hits, (double)(g_1b768c4.m_timeMs * 1000.0f));
    }
}

// @func 0x00b5f530
// Hit order for the sort in 0xb5ce60: level, then object, then primitive.
int32_t sub_0b5f530(const Unk_MeshRayHit* a, const Unk_MeshRayHit* b)
{
    if (a->m_levelId != b->m_levelId)
        return a->m_levelId - b->m_levelId;
    if (a->m_objIndex != b->m_objIndex)
        return a->m_objIndex - b->m_objIndex;
    if (a->m_primIndex != b->m_primIndex)
        return a->m_primIndex - b->m_primIndex;
    return 0;
}

typedef int32_t (*Unk_MeshRayHitCompareFn)(const Unk_MeshRayHit* a, const Unk_MeshRayHit* b);

static inline void Unk_SwapHits(Unk_MeshRayHit& a, Unk_MeshRayHit& b)
{
    Unk_MeshRayHit t(a);
    a = b;
    b = t;
}

// @func 0x00b5f550
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize', line 0x4f), the
// instance for Unk_MeshRayHit; same algorithm as fact-manager.cpp's 0x77eec0.
void sub_0b5f550(Unk_MeshRayHit* arr, uint32_t n, Unk_MeshRayHitCompareFn cmp, int32_t* istack,
                 uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t jstack = 0; // Q14: declared before l, matching the zeroing order
    int32_t l = 0;
    Unk_MeshRayHit a;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            Unk_SwapHits(arr[k], arr[l + 1]);
            if (cmp(&arr[l], &arr[ir]) > 0)
                Unk_SwapHits(arr[l], arr[ir]);
            if (cmp(&arr[l + 1], &arr[ir]) > 0)
                Unk_SwapHits(arr[l + 1], arr[ir]);
            if (cmp(&arr[l], &arr[l + 1]) > 0)
                Unk_SwapHits(arr[l], arr[l + 1]);
            int32_t i = l + 1;
            int32_t j = ir;
            a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                Unk_SwapHits(arr[i], arr[j]);
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// Job-name records (bss 0x1a539e0, 0x1a539f8, 0x1a53a48).
static Unk_JobNameRecord s_castRayAgainstPrimitiveTreeRec;
static Unk_JobNameRecord s_rebuildForegroundKdTreeRec;
static Unk_JobNameRecord s_gpuResultsReadyRec;

// @func 0x00b5f9a0 sym=_GLOBAL__sub_I_meshraycaster.cpp
// Static initialiser: registers the three job entry points by name.
static void Unk_MeshRayCasterStaticInit()
{
    sub_0002570(&s_castRayAgainstPrimitiveTreeRec, "CastRayAgainstPrimitiveTree", CastRayAgainstPrimitiveTree);
    sub_0002570(&s_rebuildForegroundKdTreeRec, "RebuildForegroundKdTree", RebuildForegroundKdTree);
    sub_0002570(&s_gpuResultsReadyRec, "MeshRayCasterImplGpuResultsReady", MeshRayCasterImplGpuResultsReady);
}
static struct Unk_Init1325 { Unk_Init1325() { Unk_MeshRayCasterStaticInit(); } } s_init1325;
