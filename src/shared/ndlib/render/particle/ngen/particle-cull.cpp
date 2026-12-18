// shared/src/ndlib/render/particle/ngen/particle-cull.cpp (TU 1454, 0xc49380..0xc4d99a, 25 functions).
// Reconstruction by o55-rpart-4; render-27 added 0xc4ac30 (sphere cull of a block),
// 0xc4c510 (parent particle fields) and 0xc4d490 (orientation matrix); render-1 added
// WriteOutput 0xc4c260; render-43 added Run 0xc498e0, the block cull 0xc49c50, the
// sort / append 0xc4af40 (bigsort.h QuickSort inlined twice), the index writer 0xc4bca0,
// the particle field evaluation 0xc4c810 and the culling sphere 0xc4ced0: 25 of 25.
// Path from the assert strings.
//
// Particle cull job: for every block of its slice of the setup block list, culls the
// particles against the view of its camera and builds instances, ribbons or quads
// (particle-make-instance.cpp, particle-make-ribbon.cpp, particle-make-quad.cpp) into
// job-local buffers (0x7000 bytes of vertices, 0x800 indices, 0x200 sorted items,
// 0x200 batch records); WriteOutput copies them to the view's shared buffers.  The job
// reports its counts and run time (microseconds) to the stats block of GlobalParams.
//
// Reconstructed here: every function of the TU.  Several fields read by the render-43
// functions sit in padding of the shared declarations (CullJob +0x34, +0x2090..+0x2160,
// +0x21a0; definition +0x04, +0x08, +0x4c, +0x4d, +0x100, +0x114, +0x131, +0x150, +0x1b0;
// emitter +0x18, +0x70..+0x78, +0x90..+0x140; GlobalParams +0x04 dword, +0xa8 camera
// table, +0x320; key flags +0x10, +0x70; view +0x70, +0x118, +0x120); they are read
// through file-local offset accessors marked INFERRED.
//
// Not reconstructed: none.  Open points: Run's +0x2300 byte copies an uninitialised high
// nibble (UNRESOLVED, not reproduced); the inline copies of sub_0c4c1c0 / sub_0c4ae30 in
// 0xc4af40 are written as calls.
//
// Names with image evidence: CullJob (constructor __FUNCTION__), CullJobEntryPoint
// (job-name registration string), GlobalParams, kMagic, m_gparams (assert text).
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Release
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new[] (size, context)
#include "unk/level.h"           // sub_0c81270 (size, context, align)
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/simd-vec.h"        // Unk_Vec4, UnkV_*
#include "unk/render.h"          // sub_0aa82a0, Unk_RenderCamera (Run)
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/particle-ngen.h"   // CullJob, GlobalParams, particle views, curve operands

#define PARTICLE_CULL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-cull.cpp"

static_assert(offsetof(CullJob, m_numEntries) == 0x2070, "CullJob layout");
static_assert(offsetof(CullJob, m_stride) == 0x2088, "CullJob layout");
static_assert(offsetof(CullJob, field_2170) == 0x2170, "CullJob layout");
static_assert(offsetof(CullJob, field_21b0) == 0x21b0, "CullJob layout");
static_assert(offsetof(CullJob, m_pVerts) == 0x21e0, "CullJob layout");
static_assert(offsetof(CullJob, field_2238) == 0x2238, "CullJob layout");
static_assert(offsetof(CullJob, field_22c0) == 0x22c0, "CullJob layout");
static_assert(offsetof(CullJob, field_2302) == 0x2302, "CullJob layout");
static_assert(offsetof(CullJob, field_230e) == 0x230e, "CullJob layout");
static_assert(offsetof(CullJob, field_2330) == 0x2330, "CullJob layout");
static_assert(offsetof(CullJob, m_flags) == 0x2338, "CullJob layout");
static_assert(sizeof(CullJob) == 0x2340, "CullJob size");
static_assert(offsetof(Unk_PartView, field_110) == 0x110, "Unk_PartView layout");

// @func 0x00c49380 sym=_ZL11sub_0c49380PcmPKcz
// @func 0x00c49440 sym=_ZL11sub_0c49440PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c49380, sub_0c49440)

// Signed distance of s to the plane p (w = offset), splatted.
static inline __m128 UnkP_PlaneDist(const float* p, __m128 s)
{
    __m128 plane = _mm_loadu_ps(p);
    // Q14: the dot product before the w splat, with the swapped-pair sum order [V 0xc49591].
    __m128 dot = UnkV_Dot3P(plane, s);
    return _mm_add_ps(UnkV_Splat3(plane), dot);
}

// @func 0x00c49560
// True when the sphere (xyz, radius w) is not entirely behind any of the five planes:
// the sign bits of min(r + d0 .. r + d4) are all clear.
bool sub_0c49560(const float (*pPlanes)[4], const float* pSphere)
{
    __m128 s = _mm_loadu_ps(pSphere);
    __m128 d0 = UnkP_PlaneDist(pPlanes[0], s);
    __m128 d1 = UnkP_PlaneDist(pPlanes[1], s);
    __m128 d2 = UnkP_PlaneDist(pPlanes[2], s);
    __m128 d3 = UnkP_PlaneDist(pPlanes[3], s);
    __m128 d4 = UnkP_PlaneDist(pPlanes[4], s);
    __m128 r = UnkV_Splat3(s);
    __m128 m = _mm_min_ps(_mm_min_ps(_mm_add_ps(r, d0), _mm_add_ps(r, d1)),
                          _mm_min_ps(_mm_add_ps(r, d2), _mm_add_ps(r, d3)));
    m = _mm_min_ps(m, _mm_add_ps(r, d4));
    return _mm_movemask_ps(m) == 0;
}

// @func 0x00c49680
// True when the sphere is not entirely in front of plane 4 (d - r has a sign bit set).
bool sub_0c49680(const float (*pPlanes)[4], const float* pSphere)
{
    // Q14: the plane is loaded before the sphere and the dot product is taken before the w
    // splat, with the swapped-pair sum order [V 0xc496a9].
    __m128 plane = _mm_loadu_ps(pPlanes[4]);
    __m128 s = _mm_loadu_ps(pSphere);
    __m128 dot = UnkV_Dot3P(plane, s);
    __m128 d = _mm_add_ps(UnkV_Splat3(plane), dot);
    return _mm_movemask_ps(_mm_sub_ps(d, UnkV_Splat3(s))) != 0;
}

// @func 0x00c496d0
CullJob::CullJob(GlobalParams* pGParams, Unk_SetupBlock* pBlocks, uint64_t count, uint32_t view)
    : m_gparams(pGParams), m_pBlocks(pBlocks), m_numBlocks(count), m_view(view)
{
    field_208d = pBlocks->m_same;
    m_pVerts = NULL;
    m_vertLimit = 0;
    m_vertPos = 0;
    field_21f8 = NULL;
    field_2200 = 0;
    field_2208 = 0;
    m_pItems = NULL;
    m_itemLimit = 0;
    m_numItems = 0;
    field_2302 = 1;
    field_2304 = 0;
    field_2308 = 1.0f;
    field_2300_0 = 3;
    field_230c = 0xffff;
    field_230e = 1;
    field_22c0[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    field_22c0[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    field_22c0[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    field_22c0[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_flags = 0;
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_CULL_FILE, "CullJob", 0x44);
}

// @func 0x00c497d0
// Start: the job-local vertex (0x7000 bytes), index (0x800), sorted-item (0x200) and
// batch-record (0x200) buffers.
void CullJob::sub_0c497d0()
{
    m_startTicks = __rdtsc();
    Unk_AllocContext ctxVerts = { 0x32 };
    m_pVerts = new (&ctxVerts) char[0x7000];
    m_vertLimit = 0x7000;
    m_vertPos = 0;
    Unk_AllocContext ctxIndices = { 0x32 };
    field_21f8 = new (&ctxIndices) uint16_t[0x800];
    field_2200 = 0x800;
    field_2208 = 0;
    Unk_AllocContext ctxItems = { 0x32 };
    m_pItems = new (&ctxItems) Unk_PartSortedItem[0x200];
    m_itemLimit = 0x200;
    m_numItems = 0;
    field_2228 = NULL;
    Unk_AllocContext ctxBatches = { 0x32 };
    field_2230 = new (&ctxBatches) Unk_PartQuadBatch*[0x200];
    __builtin_memset(field_2240, 0, sizeof(field_2240));
    field_2330 = 0;
    field_2334 = 0;
}

// Run (0xc498e0) reads: the definition's pass (+0x04) and key flags (+0x08), GlobalParams
// flags +0x04 as one dword, the camera table at +0xa8 + view * 0x128 + camIdx * 8, and the
// view's lock (+0x118) and particle mask (+0x120).  INFERRED overlays: those offsets are
// padding in the shared declarations.  [V 0xc49918..0xc49bd2]
static inline uint16_t UnkP_DefPass(const Unk_PartDef* pDef)
{
    return *(const uint16_t*)((const char*)pDef + 0x4);
}
static inline Unk_PartKeyFlags* UnkP_DefKeyFlags(const Unk_PartDef* pDef)
{
    return *(Unk_PartKeyFlags* const*)((const char*)pDef + 0x8);
}
static inline uint32_t UnkP_GParamsFlags(const GlobalParams* pGParams)
{
    return *(const uint32_t*)((const char*)pGParams + 0x4);
}
static inline __m128* UnkP_GParamsCamera(const GlobalParams* pGParams, int32_t view, uint64_t camIdx)
{
    return *(__m128* const*)((const char*)pGParams + (int64_t)view * 0x128 + camIdx * 8 + 0xa8);
}
static inline volatile int64_t* UnkP_ViewLock(const Unk_PartView* pView)
{
    return *(volatile int64_t* const*)((const char*)pView + 0x118);
}
static inline Unk_BitArray1024* UnkP_ViewMask(const Unk_PartView* pView)
{
    return *(Unk_BitArray1024* const*)((const char*)pView + 0x120);
}

bool sub_0c49c50(CullJob* pJob, Unk_PartBlock* pBlock);   // 0xc49c50, below

// @func 0x00c498e0
// Run (__FUNCTION__ of the 'camIdx < kNumPartCameras' assert).  For every block of the
// job's list: the definition (block field_00) and its key flags, field_208c from
// GlobalParams flag 0x40, the camera of the definition's pass (GlobalParams
// m_passBuffer).  Blocks whose key flags lack bit 0 are skipped, and so are the blocks
// filtered by GlobalParams flags 0x100 (definition flag bit 31 set) / 0x200 (definition
// flag bit 32 clear).  With any of the GlobalParams flags 0x100c the view frame
// (field_22c0..) is reset: for cameras 1 and 2 the rows of render camera 0 with row 2
// scaled by its projection [0][0] over the depth of the view's +0x70 point (column 0 of
// m_mat), otherwise the identity.  Then the block is culled (sub_0c49c50); a true result
// sets key-flags bit 5.  Last, under the view's lock, ORs the job's particle mask
// (field_2240) into the view's.
void CullJob::sub_0c498e0()
{
    // UNRESOLVED: the image keeps a byte local that is never initialised (it starts as
    // the garbage in al) and stores (local & 0xf0) | 7 to +0x2300, keeping (local & 0xf0)
    // | 3 for the next block: a copied temporary whose bits 0..3 are 3, then bit 2 set.
    // Its undefined high nibble is not reproduced; bits 0..3 become 7.
    for (uint64_t i = 0; i < m_numBlocks; i++) {
        Unk_PartBlock* pBlock = m_pBlocks[i].m_pBlock;
        Unk_PartDef* pDef = (Unk_PartDef*)pBlock->field_00;
        m_pDef = pDef;
        m_pKeyFlags = UnkP_DefKeyFlags(pDef);
        field_208c = (pDef->m_flags & 0x400000) ? (m_gparams->m_flags04 & 0x40) >> 6 : 0;
        const uint64_t camIdx = m_gparams->m_passBuffer[UnkP_DefPass(pDef)];
        RECON_ASSERT(camIdx < 4, "camIdx < kNumPartCameras", PARTICLE_CULL_FILE, "Run", 0x6b);
        m_pCamPos = UnkP_GParamsCamera(m_gparams, (int32_t)m_view, camIdx);
        if (!(*(const uint8_t*)m_pKeyFlags & 1))
            continue;
        const uint32_t gflags = UnkP_GParamsFlags(m_gparams);
        if ((gflags & 0x100) && (int32_t)m_pDef->m_flags < 0)
            continue;
        if ((gflags & 0x200) && !((m_pDef->m_flags >> 32) & 1))
            continue;
        if (gflags & 0x100c) {
            const Unk_RenderCamera* pCam = (const Unk_RenderCamera*)sub_0aa82a0(0);
            __m128 r0, r1, r2, r3;
            if (camIdx - 1 <= 1) {
                const Unk_PartView* pView = (const Unk_PartView*)
                    UnkP_GParamsCamera(m_gparams, (int32_t)m_view, camIdx);
                // xyz of the point, w = 0.
                float pt[4];
                _mm_storeu_ps(pt, _mm_castsi128_ps(_mm_blend_epi16(
                    _mm_setzero_si128(), _mm_loadu_si128((const __m128i*)((const char*)pView + 0x70)), 0x3f)));
                const float depth = pt[3] * pView->m_mat[3][0] +
                                    (pt[2] * pView->m_mat[2][0] + (pt[0] * pView->m_mat[0][0] +
                                                                   pt[1] * pView->m_mat[1][0]));
                const float s = _mm_cvtss_f32(pCam->m_080.row[0].m) / depth;
                // diag(1, 1, s, 1) * camera rows, a full product (the products by 0 are kept).
                const __m128 zero = _mm_setzero_ps();
                const __m128 c0 = pCam->m_000.row[0].m;
                const __m128 c1 = pCam->m_000.row[1].m;
                const __m128 c2 = pCam->m_000.row[2].m;
                const __m128 c3 = pCam->m_000.row[3].m;
                r0 = _mm_add_ps(_mm_mul_ps(c3, zero),
                                _mm_add_ps(_mm_mul_ps(c2, zero), _mm_add_ps(c0, _mm_mul_ps(c1, zero))));
                r1 = _mm_add_ps(_mm_mul_ps(c3, zero),
                                _mm_add_ps(_mm_add_ps(_mm_mul_ps(c0, zero), c1), _mm_mul_ps(c2, zero)));
                r2 = _mm_add_ps(_mm_mul_ps(c3, zero),
                                _mm_add_ps(_mm_add_ps(_mm_mul_ps(c0, zero), _mm_mul_ps(c1, zero)),
                                           _mm_mul_ps(c2, _mm_set1_ps(s))));
                r3 = _mm_add_ps(c3, _mm_add_ps(_mm_mul_ps(c2, zero),
                                               _mm_add_ps(_mm_mul_ps(c0, zero), _mm_mul_ps(c1, zero))));
            } else {
                r0 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
                r1 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                r2 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
                r3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            }
            field_22c0[0] = r0;
            field_22c0[1] = r1;
            field_22c0[2] = r2;
            field_22c0[3] = r3;
            field_2302 = 1;
            field_2304 = 0;
            field_2308 = 1.0f;
            field_230c = 0xffff;
            field_230e = 1;
            field_2300_0 = 7;
        }
        if (sub_0c49c50(this, pBlock))
            *(uint32_t*)m_pKeyFlags |= 0x20;
    }

    volatile int64_t* pLock = UnkP_ViewLock(View());
    Unk_SpinLockAcquire(pLock);
    Unk_BitArray1024* pMask = UnkP_ViewMask(View());
    const uint64_t* pOurs = (const uint64_t*)field_2240;
    for (int k = 0; k < 16; k++)
        pMask->m_words[k] |= pOurs[k];
    Unk_SpinLockRelease(UnkP_ViewLock(View()));
}

// Block culling (0xc49c50) reads: GlobalParams +0x320 (sort mode, 7: from the
// definition), definition +0x4c / +0x4d (frame modes), +0x131, +0x150, +0x1b0 (child
// definition, its key flags at +0x08), emitter (root data) +0x18 (frame word), +0x70..+0x78
// (scale), +0x90 (BoundFrame), +0x110 / +0x130 (cached parent / world locators), block +0x08
// (flags word), +0x2a (built count), and CullJob +0x34, +0x2090 / +0x20a0 (locator of
// mode +0x4d), +0x20f0.. (inverse of m_xform), +0x2130.. (world rows).  INFERRED overlays:
// padding in the shared declarations.  [V 0xc49c6e..0xc4a6b8]
template <typename T>
static inline T& UnkP_Ofs(void* p, size_t offset)
{
    return *(T*)((char*)p + offset);
}

// Rotation rows of a quaternion (w = 0), as inlined in 0xc49c50 (the same sequence as
// particle-preupdate.cpp's UnkP_QuatRows).
static inline void UnkP_CullQuatRows(__m128 q, __m128* pR0, __m128* pR1, __m128* pR2)
{
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 yzx = _mm_permute_ps(q, 9);
    const __m128 zxy = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = UnkV_Splat3(q2);
    const __m128 zero = _mm_setzero_ps();
    const __m128 a = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2)), zero, 8);
    const __m128 b = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2)), zero, 8);
    const __m128 c = _mm_blend_ps(_mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)),
                                             _mm_permute_ps(sq, 0x12)), zero, 8);
    *pR0 = _mm_blend_ps(_mm_blend_ps(a, c, 1), b, 4);
    *pR1 = _mm_blend_ps(_mm_blend_ps(c, b, 1), a, 4);
    *pR2 = _mm_blend_ps(_mm_blend_ps(b, a, 1), c, 4);
}

// Locator rows: the rotation rows and the position with w = 1.
static inline void UnkP_CullLocRows(const Locator& loc, __m128* pRows)
{
    UnkP_CullQuatRows(loc.m_rot.m, &pRows[0], &pRows[1], &pRows[2]);
    pRows[3] = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
}

static inline Locator UnkP_EmitterLoc(Unk_PartEmitter* pEmitter, size_t offset)
{
    return Locator(_mm_loadu_ps(&UnkP_Ofs<float>(pEmitter, offset)),
                   _mm_loadu_ps(&UnkP_Ofs<float>(pEmitter, offset + 0x10)));
}

// @func 0x00c49c50
// Culls and builds one block (called by Run): sort mode (GlobalParams +0x320; 7: the
// definition's +0x150; definition flag 5: 1), particle stride, block and emitter, the
// child definition (+0x1b0 when field_198 is 5).  With a bounding sphere (definition
// field_80, w != -1: centre in the emitter's world locator, radius w times the largest
// emitter scale) outside the view planes, false.  Otherwise the frame word, the frames
// (definition +0x4d / +0x4c: 1 parent space, 2 world, else identity; emitter flag
// 0x800 uses the cached locators), m_xform and its affine inverse, the world rows,
// field_2170.. (parent space), the camera distance, then with emitter flag 0x20 the
// particles are culled (sub_0c4ac30) and built by type (definition flags 3 trails, 4
// sub_0c5d780, 5 instances, 8 sub_0c62260, 9..10 nothing, 24 stateless, else quads),
// child emitters added; the built count goes to field_2334, block +0x2a and the job's
// particle mask.  Returns whether any particle was inside.
bool sub_0c49c50(CullJob* pJob, Unk_PartBlock* pBlock)
{
    Unk_PartDef* pDef = pJob->m_pDef;
    const uint32_t gmode = UnkP_Ofs<uint32_t>(pJob->m_gparams, 0x320);
    uint8_t mode = (uint8_t)gmode;
    if (gmode == 7)
        mode = UnkP_Ofs<uint8_t>(pDef, 0x150);
    uint64_t flags = pDef->m_flags;
    if (flags & 0x20)
        mode = 1;
    pJob->m_sortMode = mode;

    const uint16_t kind = pDef->field_198;
    uint64_t ofs = ((flags >> 14) & 0x40) + (kind == 5 ? 0x40 : 0);
    uint64_t trail = 0;
    if (flags & 8)
        trail = (uint32_t)((UnkP_Ofs<uint8_t>(pDef, 0x131) << 4) + 0x3f) & 0x1ff0;
    ofs |= (uint16_t)(kind - 3) < 2 ? 0x10 : 0;
    pJob->m_stride = pDef->field_48 + (uint32_t)((ofs + trail) >> 4);
    pJob->field_2080 = pBlock;
    pJob->field_50 = NULL;
    pJob->field_58 = NULL;
    if (kind == 5) {
        Unk_PartDef* pChild = UnkP_Ofs<Unk_PartDef*>(pDef, 0x1b0);
        if (pChild != NULL) {
            pJob->field_50 = pChild;
            pJob->field_58 = UnkP_DefKeyFlags(pChild);
        }
    }
    Unk_PartEmitter* pEmitter = (Unk_PartEmitter*)pBlock->m_pRootData;
    pJob->m_pEmitter = pEmitter;
    BoundFrame* pFrame = &UnkP_Ofs<BoundFrame>(pEmitter, 0x90);

    const __m128 bound = _mm_loadu_ps(pDef->field_80);
    if (pDef->field_80[3] != -1.0f) {
        // vmaxss: the first operand when it is greater, else the second.
        const float e70 = UnkP_Ofs<float>(pEmitter, 0x70);
        const float e74 = UnkP_Ofs<float>(pEmitter, 0x74);
        const float e78 = UnkP_Ofs<float>(pEmitter, 0x78);
        const float t = e74 > e78 ? e74 : e78;
        const float scale = e70 > t ? e70 : t;
        const Locator loc = (pEmitter->m_flags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x130)
                                                         : pFrame->GetLocatorWs();
        __m128 rows[4];
        UnkP_CullLocRows(loc, rows);
        __m128 sphere = _mm_add_ps(rows[3], _mm_add_ps(_mm_mul_ps(UnkV_Splat2(bound), rows[2]),
                                                      _mm_add_ps(_mm_mul_ps(UnkV_Splat0(bound), rows[0]),
                                                                 _mm_mul_ps(UnkV_Splat1(bound), rows[1]))));
        sphere = _mm_blend_ps(sphere, _mm_mul_ps(_mm_set1_ps(scale), _mm_set1_ps(UnkP_Ofs<float>(pDef, 0x8c))), 8);
        float s[4];
        _mm_storeu_ps(s, sphere);
        // The inline copy of sub_0c49560.
        if (!sub_0c49560(pJob->View()->m_planes, s))
            return false;
        pDef = pJob->m_pDef;
    }

    const uint64_t frameWord = UnkP_Ofs<uint64_t>(pEmitter, 0x18);
    pJob->m_frame = (uint32_t)frameWord;
    UnkP_Ofs<uint32_t>(pJob, 0x34) = (uint32_t)(frameWord >> 36) & 0xfff;

    // Frame of definition mode +0x4d (+0x2090 position, +0x20a0 rotation).
    const uint8_t frameMode = UnkP_Ofs<uint8_t>(pDef, 0x4d);
    Locator frame;
    if (!(pEmitter->m_flags & 0x800)) {
        if (frameMode == 2)
            frame = pFrame->GetLocatorWs();
        else if (frameMode == 1)
            frame = *pFrame->GetParentSpace();
        else
            frame = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    } else {
        if (frameMode == 2)
            frame = UnkP_EmitterLoc(pEmitter, 0x130);
        else if (frameMode == 1)
            frame = UnkP_EmitterLoc(pEmitter, 0x110);
        else
            frame = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    }
    _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x2090), frame.m_pos.m);
    _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x20a0), frame.m_rot.m);

    // m_xform from definition mode +0x4c.
    const uint8_t xformMode = UnkP_Ofs<uint8_t>(pJob->m_pDef, 0x4c);
    __m128 x[4];
    if (xformMode == 1 || xformMode == 2) {
        Locator loc;
        if (xformMode == 2)
            loc = (pEmitter->m_flags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x130) : pFrame->GetLocatorWs();
        else
            loc = (pEmitter->m_flags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x110) : *pFrame->GetParentSpace();
        UnkP_CullLocRows(loc, x);
    } else {
        x[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        x[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        x[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        x[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    }
    pJob->m_xform[0] = x[0];
    pJob->m_xform[1] = x[1];
    pJob->m_xform[2] = x[2];
    pJob->m_xform[3] = x[3];

    // Affine inverse of m_xform (+0x20f0..+0x2120): the adjugate rows from cross
    // products, transposed, times 1 / det (one Newton step); translation -t taken
    // through them, w = 1.
    {
        const __m128 c01 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(_mm_permute_ps(x[1], 9), x[0]),
                                                     _mm_mul_ps(x[1], _mm_permute_ps(x[0], 9))), 9);
        const __m128 c12 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(x[1], _mm_permute_ps(x[2], 9)),
                                                     _mm_mul_ps(_mm_permute_ps(x[1], 9), x[2])), 9);
        const __m128 c20 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(x[2], _mm_permute_ps(x[0], 9)),
                                                     _mm_mul_ps(_mm_permute_ps(x[2], 9), x[0])), 9);
        const __m128 negT = _mm_sub_ps(_mm_setzero_ps(), x[3]);
        __m128 rdet = UnkV_RecipNR(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(x[2], c01))));
        const __m128 lo = _mm_unpacklo_ps(c12, c20);
        const __m128 hi = _mm_unpackhi_ps(c12, c20);
        const __m128 t0 = _mm_shuffle_ps(lo, c01, 0x04);
        const __m128 t1 = _mm_shuffle_ps(lo, c01, 0x1e);
        const __m128 t2 = _mm_shuffle_ps(hi, c01, 0x24);
        rdet = _mm_blend_ps(rdet, _mm_setzero_ps(), 8);
        const __m128 tr = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(negT), t2),
                                     _mm_add_ps(_mm_mul_ps(UnkV_Splat0(negT), t0), _mm_mul_ps(UnkV_Splat1(negT), t1)));
        _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x20f0), _mm_mul_ps(t0, rdet));
        _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x2100), _mm_mul_ps(t1, rdet));
        _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x2110), _mm_mul_ps(t2, rdet));
        _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x2120),
                      _mm_add_ps(_mm_mul_ps(tr, rdet), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    }

    // World rows (+0x2130..+0x2160).
    {
        const Locator loc = (pEmitter->m_flags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x130) : pFrame->GetLocatorWs();
        __m128 rows[4];
        UnkP_CullLocRows(loc, rows);
        for (int i = 0; i < 4; i++)
            _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x2130 + i * 0x10), rows[i]);
    }
    // Parent-space rows (field_2170..+0x21a0).
    {
        const Locator loc = (pEmitter->m_flags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x110) : *pFrame->GetParentSpace();
        __m128 rows[4];
        UnkP_CullLocRows(loc, rows);
        pJob->field_2170 = rows[0];
        pJob->field_2180 = rows[1];
        pJob->field_2190 = rows[2];
        _mm_storeu_ps(&UnkP_Ofs<float>(pJob, 0x21a0), rows[3]);
    }

    const uint16_t emitterFlags = pEmitter->m_flags;
    const __m128 worldPos = (emitterFlags & 0x800) ? UnkP_EmitterLoc(pEmitter, 0x130).m_pos.m
                                                  : pFrame->GetLocatorWs().m_pos.m;
    const __m128 d = _mm_sub_ps(_mm_loadu_ps(pJob->View()->m_pos), worldPos);
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d)))));
    memcpy(&pJob->field_60, &dist, sizeof(dist));
    pJob->field_64 = pBlock->m_slot;
    pJob->field_68 = pJob->m_frame - pBlock->field_1c;

    uint32_t numInside = 0;
    uint32_t numBuilt = 0;
    if (emitterFlags & 0x20) {
        flags = pJob->m_pDef->m_flags;
        numInside = sub_0c4ac30(pJob, pBlock);
        if (numInside != 0) {
            if (flags & 8) {
                numBuilt = pJob->BuildTrails(pBlock, numInside);
            } else if (flags & 0x10) {
                numBuilt = pJob->sub_0c5d780(pBlock);
            } else if (flags & 0x20) {
                numBuilt = pJob->BuildInstances(pBlock, numInside);
            } else if (flags & 0x100) {
                numBuilt = sub_0c62260(pJob, pBlock);
            } else if (flags & 0x600) {
                // nothing built
            } else if (!(flags & 0x1000000)) {
                numBuilt = pJob->sub_0c5ee80(pBlock, numInside);
            } else {
                // Stateless: the parent particle after the block header, taken through the
                // +0x2090 frame.
                const uint64_t blockWord = UnkP_Ofs<uint64_t>(pBlock, 0x08);
                if (blockWord & 1) {
                    Unk_Particle* pParent = (Unk_Particle*)((char*)pBlock + ((blockWord >> 44) & 0xffff0) + 0x30);
                    if (pParent != NULL) {
                        const __m128 fpos = _mm_loadu_ps(&UnkP_Ofs<float>(pJob, 0x2090));
                        const __m128 frot = _mm_loadu_ps(&UnkP_Ofs<float>(pJob, 0x20a0));
                        Unk_PartXform xf;
                        _mm_storeu_ps(xf.m_pos, _mm_add_ps(UnkQ_Rotate(frot, _mm_loadu_ps(pParent->m_data)), fpos));
                        _mm_storeu_ps(xf.m_rot, UnkQ_Mul(frot, _mm_loadu_ps(&UnkP_Ofs<float>(pParent, 0x40))));
                        const uint32_t key = (uint8_t)pBlock->field_16;
                        numBuilt = pJob->BuildStateless(&xf, pParent, (Unk_Particle*)((char*)pParent + 0x30),
                                                        key + (key >= 0xe ? pEmitter->field_22 : 0));
                    }
                }
            }
        }
    }
    if (pJob->field_50 != NULL)
        numBuilt += pJob->sub_0c5ff80(pBlock);
    pJob->field_2334 += numBuilt;
    UnkP_Ofs<uint16_t>(pBlock, 0x2a) = (uint16_t)numBuilt;
    if (numBuilt != 0) {
        const uint32_t slot = pBlock->m_slot;
        ((uint64_t*)pJob->field_2240)[slot >> 6] |= 1ull << (slot & 63);
    }
    return numInside != 0;
}

// @func 0x00c4a870
// Finish: adds the job's counters and run time (microseconds) to the job stats and
// merges the job flags.  Only the low 32 bits of the tick difference are used.
void CullJob::sub_0c4a870()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_2c += field_2330;
    pStats->field_30 += field_2334;
    pStats->field_54++;
    pStats->field_80 += seconds * 1000000.0f;
    pStats->field_20 |= m_flags;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c4a9b0
void CullJobEntryPoint(uint64_t arg)
{
    CullJob* pJob = (CullJob*)arg;
    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    pJob->sub_0c497d0();
    pJob->sub_0c498e0();
    pJob->sub_0c4a870();
    PopAllocator();
}

// @func 0x00c4ac30
// Sphere culls the live particles of a block (flags bits 0..1) against the view
// planes: sets particle flag 0x4000 (inside all five) and 0x8000 (partly behind plane
// 4) after clearing both, counts the culled particles in field_2330 and returns the
// number inside plus definition flag bit 4.  Definition flag bit 24: 1, nothing culled.
uint32_t sub_0c4ac30(CullJob* pJob, Unk_PartBlock* pBlock)
{
    const uint64_t defFlags = pJob->m_pDef->m_flags;
    if (defFlags & 0x1000000)
        return 1;
    const uint32_t numSlots = pBlock->field_0e;
    Unk_Particle* pFirst = (Unk_Particle*)((char*)pBlock + 0x30);
    uint32_t numInside = (uint32_t)(defFlags >> 4) & 1;
    for (uint32_t i = 0; i < numSlots; i += pJob->m_stride) {
        Unk_Particle* pPart = UnkP_At(pFirst, i);
        const uint16_t flags = pPart->m_flags;
        pPart->m_flags = flags & 0x3fff;
        if (!(flags & 3))
            continue;
        pJob->field_2330++;
        Unk_Vec4 sphere = sub_0c4ced0(pJob, pPart);
        float s[4];
        _mm_storeu_ps(s, sphere.m);
        const bool inside = sub_0c49560(pJob->View()->m_planes, s);
        const bool behind = sub_0c49680(pJob->View()->m_planes, s);
        numInside += inside;
        pPart->m_flags |= (uint16_t)(((uint32_t)behind << 15) | ((uint32_t)inside << 14));
    }
    return numInside;
}

// @func 0x00c4ae30
// Appends a sorted item (NULL when the item buffer is full); its sort fields depend on
// the sort mode, from *pSortKey (0 when NULL) or the job's field_68.
Unk_PartSortedItem* CullJob::sub_0c4ae30(void* pKey, uint16_t key0c, uint16_t index, const void* pSortKey,
                                         bool flag0e)
{
    uint64_t n = m_numItems;
    if (n + 1 > m_itemLimit)
        return NULL;
    Unk_PartSortedItem* pItem = &m_pItems[n];
    m_numItems = n + 1;
    if (pItem == NULL)
        return NULL;

    pItem->m_index = index;
    pItem->field_0e = flag0e;
    pItem->field_0c = (uint8_t)key0c;
    pItem->m_pKey = (Unk_PartBatchKey*)pKey;
    pItem->field_0d = m_pDef->field_151;
    pItem->field_00 = field_60;
    pItem->field_08 = field_64;
    switch (m_sortMode) {
    case 1:
        pItem->field_0d = 0;
        pItem->field_00f = pSortKey != NULL ? *(const float*)pSortKey : 0.0f;
        pItem->field_08 = 0;
        pItem->field_04 = 0;
        break;
    case 2:
    case 3:
        pItem->field_00 = 0x7149f2ca;
        pItem->field_08 = m_pDef->field_152;
        pItem->field_04 = pSortKey != NULL ? *(const uint32_t*)pSortKey : 0;
        break;
    case 4:
        pItem->field_04f = pSortKey != NULL ? *(const float*)pSortKey : 0.0f;
        break;
    case 5:
        pItem->field_04 = ~field_68;
        break;
    case 6:
        pItem->field_04 = field_68;
        break;
    }
    return pItem;
}

// QuickSort of corelib/util/bigsort.h (assert text), inlined twice in 0xc4af40: the
// Numerical Recipes scheme (median of three, insertion sort below 7 elements, an explicit
// stack of (lo, hi) pairs indexed from 1) with bounded scans.  cmp(x, y) > 0 means x
// sorts after y.  Differences kept from the image: the i scan stops at j, the j scan
// stops at i (the pivot then goes to j - 1), and the insertion sort shifts down to index
// 0 rather than to lo.  The stack bound is asserted against bufferSize, the byte size of
// the buffer (four times its int count).
template <typename Cmp>
static inline void UnkP_QuickSort(Unk_CullEntry* a, int32_t n, int32_t* pStack, uint64_t bufferSize, Cmp cmp)
{
    int32_t l = 0;
    int32_t ir = n - 1;
    int32_t jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; j++) {
                const Unk_CullEntry v = a[j];
                int32_t i = j - 1;
                for (; i >= 0; i--) {
                    if (!(cmp(a[i], v) > 0))
                        break;
                    a[i + 1] = a[i];
                }
                a[i + 1] = v;
            }
            if (jstack == 0)
                break;
            ir = pStack[jstack];
            l = pStack[jstack - 1];
            jstack -= 2;
            continue;
        }
        Unk_CullEntry t;
        const int32_t k = (l + ir) >> 1;
        t = a[k];
        a[k] = a[l + 1];
        a[l + 1] = t;
        if (cmp(a[l], a[ir]) > 0) {
            t = a[l];
            a[l] = a[ir];
            a[ir] = t;
        }
        if (cmp(a[l + 1], a[ir]) > 0) {
            t = a[l + 1];
            a[l + 1] = a[ir];
            a[ir] = t;
        }
        if (cmp(a[l], a[l + 1]) > 0) {
            t = a[l];
            a[l] = a[l + 1];
            a[l + 1] = t;
        }
        const Unk_CullEntry pivot = a[l + 1];
        int32_t i = l + 1;
        int32_t j = ir;
        for (;;) {
            while (i < j && cmp(a[i + 1], pivot) < 0)
                i++;
            i++;
            bool crossed = false;
            for (;;) {
                if (j <= i) {
                    crossed = true;
                    break;
                }
                j--;
                if (!(cmp(a[j], pivot) > 0))
                    break;
            }
            if (crossed)
                break;
            t = a[i];
            a[i] = a[j];
            a[j] = t;
        }
        const int32_t p = j - 1;
        a[l + 1] = a[p];
        a[p] = pivot;
        jstack += 2;
        RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                     "QuickSort", 0x4f);
        if (ir - i + 1 >= p - l) {
            pStack[jstack] = ir;
            pStack[jstack - 1] = i;
            ir = p - 1;
        } else {
            pStack[jstack] = p - 1;
            pStack[jstack - 1] = l;
            l = i;
        }
    }
}

// The two orders: descending distance (float difference) and descending key (sign of the
// wrapping 32-bit difference).
static inline float UnkP_CmpDist(const Unk_CullEntry& x, const Unk_CullEntry& y)
{
    return y.m_dist - x.m_dist;
}
static inline int UnkP_CmpKey(const Unk_CullEntry& x, const Unk_CullEntry& y)
{
    const int32_t d = (int32_t)((uint32_t)y.m_key - (uint32_t)x.m_key);
    return (d > 0) - (d < 0);
}

uint32_t sub_0c4bca0(CullJob* pJob);   // 0xc4bca0, below

// @func 0x00c4af40
// Sorts the job's entries and appends them: sort modes 2 / 3 by key, 1 / 4 by distance
// (both descending, in a scoped temp allocation), then the indices (sub_0c4bca0) under
// a batch record (sub_0c4c1c0).  Modes 1..3 (and 4 with 'same'): the record counts
// key-flags field_24 indices and every entry becomes a sorted item.  Otherwise the
// record starts at the index position and one sorted item is appended; with key flags
// +0x70 set a second one (key 0xd with definition flag 30, else 0xb) follows.  A failed
// record allocation leaves NULL, which is written through (original behaviour).
void CullJob::sub_0c4af40(uint32_t key, bool flag0e, bool same)
{
    const uint32_t n = m_numEntries;
    if (n == 0)
        return;
    const uint8_t mode = m_sortMode;
    if ((uint8_t)(mode - 2) < 2) {
        if (n >= 2) {
            ScopedTempAllocator scope("", 0, "");
            const uint64_t bufferSize = (uint64_t)n << 4;
            int32_t* pStack = (int32_t*)operator new[](bufferSize);
            UnkP_QuickSort(m_entries, (int32_t)n, pStack, bufferSize, UnkP_CmpKey);
        }
    } else if ((mode == 4 || mode == 1) && n >= 2) {
        ScopedTempAllocator scope("", 0, "");
        const uint64_t bufferSize = (uint64_t)n << 4;
        int32_t* pStack = (int32_t*)operator new[](bufferSize);
        UnkP_QuickSort(m_entries, (int32_t)n, pStack, bufferSize, UnkP_CmpDist);
    }

    const uint32_t maxEnd = sub_0c4bca0(this);
    const uint8_t mode2 = m_sortMode;
    if ((uint8_t)(mode2 - 1) < 3 || (mode2 == 4 && same)) {
        sub_0c4c1c0();   // inline in the image
        Unk_PartQuadBatch* pBatch = field_2228;
        pBatch->field_10 = m_pKeyFlags->field_24;
        pBatch->field_1c = maxEnd;
        for (uint32_t i = 0; i < m_numEntries; i++)
            sub_0c4ae30(pBatch, (uint16_t)key, (uint16_t)i, &m_entries[i], flag0e);   // a call in the image
        return;
    }
    sub_0c4c1c0();   // inline in the image
    Unk_PartQuadBatch* pBatch = field_2228;
    pBatch->field_10 = (uint32_t)field_2208;
    pBatch->field_1c = maxEnd;
    sub_0c4ae30(pBatch, (uint16_t)key, 0, NULL, flag0e);   // inline in the image
    if (*(const uint64_t*)((const char*)m_pKeyFlags + 0x70) != 0) {
        sub_0c4c1c0();   // inline in the image
        Unk_PartQuadBatch* pBatch2 = field_2228;
        pBatch2->field_10 = pBatch->field_10;
        pBatch2->field_1c = maxEnd;
        sub_0c4ae30(pBatch2, (m_pDef->m_flags & 0x40000000) ? 0xd : 0xb, 0, NULL, flag0e);   // inline in the image
    }
}

// Index patterns of one item at vertex v (inlined in 0xc4bca0; each returns the end
// vertex v + 4 / v + 8 as 16 bits).
static inline uint32_t UnkP_IndexQuad(uint16_t* p, uint32_t v)   // fan 0 1 2, 0 2 3
{
    p[0] = (uint16_t)v;
    p[1] = (uint16_t)(v + 1);
    p[2] = (uint16_t)(v + 2);
    p[3] = (uint16_t)v;
    p[4] = (uint16_t)(v + 2);
    p[5] = (uint16_t)(v + 3);
    return (uint16_t)(v + 4);
}
static inline uint32_t UnkP_IndexQuadZ(uint16_t* p, uint32_t v)  // 0 1 3, 0 3 2
{
    p[0] = (uint16_t)v;
    p[1] = (uint16_t)(v + 1);
    p[2] = (uint16_t)(v + 3);
    p[3] = (uint16_t)v;
    p[4] = (uint16_t)(v + 3);
    p[5] = (uint16_t)(v + 2);
    return (uint16_t)(v + 4);
}
static inline uint32_t UnkP_IndexFan8(uint16_t* p, uint32_t v)   // fan of 8: 0 k k+1, k = 1..6
{
    for (uint32_t k = 1; k < 7; k++) {
        p[0] = (uint16_t)v;
        p[1] = (uint16_t)(v + k);
        p[2] = (uint16_t)(v + k + 1);
        p += 3;
    }
    return (uint16_t)(v + 8);
}
static inline uint32_t UnkP_IndexBox8(uint16_t* p, uint32_t v)   // 12 triangles of 8 corners
{
    p[0] = (uint16_t)v;        p[1] = (uint16_t)(v + 1);  p[2] = (uint16_t)(v + 2);
    p[3] = (uint16_t)v;        p[4] = (uint16_t)(v + 2);  p[5] = (uint16_t)(v + 3);
    p[6] = (uint16_t)(v + 1);  p[7] = (uint16_t)(v + 5);  p[8] = (uint16_t)(v + 6);
    p[9] = (uint16_t)(v + 1);  p[10] = (uint16_t)(v + 6); p[11] = (uint16_t)(v + 2);
    p[12] = (uint16_t)(v + 2); p[13] = (uint16_t)(v + 6); p[14] = (uint16_t)(v + 7);
    p[15] = (uint16_t)(v + 2); p[16] = (uint16_t)(v + 7); p[17] = (uint16_t)(v + 3);
    p[18] = (uint16_t)(v + 7); p[19] = (uint16_t)(v + 6); p[20] = (uint16_t)(v + 5);
    p[21] = (uint16_t)(v + 7); p[22] = (uint16_t)(v + 5); p[23] = (uint16_t)(v + 4);
    p[24] = (uint16_t)(v + 3); p[25] = (uint16_t)(v + 7); p[26] = (uint16_t)(v + 4);
    p[27] = (uint16_t)(v + 3); p[28] = (uint16_t)(v + 4); p[29] = (uint16_t)v;
    p[30] = (uint16_t)v;       p[31] = (uint16_t)(v + 4); p[32] = (uint16_t)(v + 5);
    p[33] = (uint16_t)v;       p[34] = (uint16_t)(v + 5); p[35] = (uint16_t)(v + 1);
    return (uint16_t)(v + 8);
}

// @func 0x00c4bca0
// Writes the 16-bit indices of the job's entries (their m_index is the first vertex)
// into the job's index buffer: key-flags field_24 indices per entry.  The shape comes
// from the definition flags: bit 6 a fan of 8 vertices, bit 7 a box of 8, bits 3..4
// clear a quad (0 1 2, 0 2 3), else a quad (0 1 3, 0 3 2).  Sort mode 5 walks the
// entries backwards.  Returns the highest end vertex (16 bits), ~0 when it is 0.
// The index space is not checked before writing: when it is short the pointer is NULL
// and the indices are written through it anyway (original behaviour).
uint32_t sub_0c4bca0(CullJob* pJob)
{
    const uint32_t n = pJob->m_numEntries;
    const uint64_t need = (uint32_t)(pJob->m_pKeyFlags->field_24 * n);
    const uint64_t pos = pJob->field_2208;
    uint16_t* p = NULL;
    if (pos + need <= pJob->field_2200) {
        pJob->field_2208 = pos + need;
        p = pJob->field_21f8 + pos;
    }
    const uint64_t flags = pJob->m_pDef->m_flags;
    uint32_t maxEnd = 0;
    // INFERRED form: the image has the eight loops (four shapes, two directions) unswitched.
    const int shape = (flags & 0x40) ? 0 : (flags & 0x80) ? 1 : (flags & 0x18) == 0 ? 2 : 3;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t v = pJob->m_entries[pJob->m_sortMode == 5 ? n - 1 - i : i].m_index;
        uint32_t end;
        switch (shape) {
        case 0:
            end = UnkP_IndexFan8(p, v);
            p += 18;
            break;
        case 1:
            end = UnkP_IndexBox8(p, v);
            p += 36;
            break;
        case 2:
            end = UnkP_IndexQuad(p, v);
            p += 6;
            break;
        default:
            end = UnkP_IndexQuadZ(p, v);
            p += 6;
            break;
        }
        if (end > maxEnd)
            maxEnd = end;
    }
    return maxEnd != 0 ? maxEnd : 0xffffffffu;
}

// @func 0x00c4c1c0
// Opens a new batch record unless the current one has the same key flags and emitter
// key; the record is appended to the job's record list.  Nothing when the allocation
// fails (the old record is lost).
void CullJob::sub_0c4c1c0()
{
    Unk_PartQuadBatch* pBatch = field_2228;
    if (pBatch != NULL && pBatch->m_pKeyFlags == m_pKeyFlags && pBatch->field_08 == m_pEmitter->field_28)
        return;
    Unk_AllocContext ctx = { 0x34 };
    pBatch = (Unk_PartQuadBatch*)sub_0c81270(0x20, &ctx, 0x10);
    field_2228 = pBatch;
    if (pBatch == NULL)
        return;
    pBatch->m_pKeyFlags = m_pKeyFlags;
    pBatch->field_08 = m_pEmitter->field_28;
    pBatch->field_10 = 0;
    pBatch->field_14 = 0;
    pBatch->field_18 = 0;
    pBatch->field_1c = 0xffffffff;
    field_2230[field_2238++] = pBatch;
}

// Lock-free 16-aligned bump allocation from a block buffer: NULL when full.  INFERRED
// helper (inlined; the original is presumably in particle-engine.h).
static inline char* UnkP_BufferAlloc(Unk_PartBlockBuffer* pBuf, uint64_t size)
{
    char* p = NULL;
    uint64_t limit = pBuf->m_capacity;
    uint64_t cur = pBuf->m_used;
    uint64_t start = (cur + 15) & ~15ull;
    while (start + size < limit) {
        if (__sync_val_compare_and_swap((uint64_t*)&pBuf->m_used, cur, start + size) == cur) {
            p = pBuf->m_pData + start;
            if (p != NULL)
                break;
        }
        cur = pBuf->m_used;
        start = (cur + 15) & ~15ull;
    }
    return p;
}

// Dynamic buffer (ngen/dynamic-buffer.cpp, TU 1444), where the class is file-local; only the
// member WriteOutput calls is repeated here.  [V dynamic-buffer.cpp 0xc3c1d0]
class Unk_DynamicBuffer
{
public:
    void* Allocate(uint64_t count, uint64_t elemSize, uint64_t* pIndex);   // 0xc3c1d0
};

// @func 0x00c4c260
// render-1.  Copies the job's output to its view: the vertices (m_vertPos bytes, element size
// m_pKeyFlags +0x2c) and the 16-bit indices into the view's dynamic buffers +0x108 / +0x110,
// whose start indices go to every batch record of this output; the sorted items (0x20 bytes
// each) into the view's sort buffer +0xf8.  Nothing when there are no sorted items; the vertex
// and index copies are skipped when both counts are 0.  The asserts do not stop the copies
// (original behaviour; a NULL pSortBuf is written to as well).
void CullJob::WriteOutput()
{
    const uint64_t stride = m_pKeyFlags->field_2c;
    const uint64_t numVerts = stride != 0 ? m_vertPos / stride : 0;
    const uint64_t numIndices = field_2208;
    uint64_t vertIndex = 0;
    uint64_t indexIndex = 0;
    const uint64_t sortBytes = m_numItems * 0x20;
    if (sortBytes == 0)
        return;
    void* pVertexData = NULL;
    void* pIndexData = NULL;
    const Unk_PartView* pView = View();
    if (numVerts + numIndices != 0) {
        pVertexData = pView->field_108->Allocate(numVerts, stride, &vertIndex);
        pIndexData = pView->field_110->Allocate(numIndices, 2, &indexIndex);
        RECON_ASSERT(pVertexData, "pVertexData", PARTICLE_CULL_FILE, "WriteOutput", 0x1dd);
        RECON_ASSERT(pIndexData, "pIndexData", PARTICLE_CULL_FILE, "WriteOutput", 0x1de);
    }
    char* pSortBuf = UnkP_BufferAlloc(pView->field_f8, sortBytes);
    RECON_ASSERT(pSortBuf, "pSortBuf", PARTICLE_CULL_FILE, "WriteOutput", 0x1e2);
    if (numVerts + numIndices != 0) {
        memcpy(pVertexData, m_pVerts, m_vertPos);
        memcpy(pIndexData, field_21f8, field_2208 * 2);
        for (uint64_t i = 0; i < field_2238; i++) {
            field_2230[i]->field_14 = (uint32_t)vertIndex;
            field_2230[i]->field_18 = (uint32_t)indexIndex;
        }
    }
    memcpy(pSortBuf, m_pItems, m_numItems * 0x20);
}

// @func 0x00c4c4d0
void CullJob::sub_0c4c4d0()
{
    m_vertPos = 0;
    field_2208 = 0;
    m_numEntries = 0;
    field_2238 = 0;
    m_numItems = 0;
    field_2228 = NULL;
}

// Definition bytes read by the parent-field and orientation code.  INFERRED: the
// Unk_PartDef declaration has padding there (+0x5a flags word, +0xd8 operand table,
// +0x174..+0x177 two direction selectors and their flags).
static inline uint16_t UnkP_DefFlags5a(const Unk_PartDef* pDef)
{
    return *(const uint16_t*)((const char*)pDef + 0x5a);
}
static inline const Unk_PartEvalOperand* UnkP_DefOperands(const Unk_PartDef* pDef)
{
    return *(const Unk_PartEvalOperand* const*)((const char*)pDef + 0xd8);
}
static inline uint8_t UnkP_DefByte(const Unk_PartDef* pDef, size_t offset)
{
    return *((const uint8_t*)pDef + offset);
}
// The definition seen by the evaluator (the same object as Unk_PartDef).  INFERRED.
static inline const Unk_PartSystemDef* UnkP_EvalDef(const Unk_PartDef* pDef)
{
    return (const Unk_PartSystemDef*)pDef;
}

// Three operands evaluated and taken through the particle-to-world rows (no
// translation).  Inline in 0xc4c510.
static inline __m128 UnkP_EvalDir(CullJob* pJob, const Unk_PartEvalOperand* pOps, uint32_t first,
                                  Unk_Particle* pPart, float age, float rel)
{
    const float x = sub_0b7bd50(UnkP_EvalDef(pJob->m_pDef), &pOps[first], (const float*)pPart, age, rel);
    const float y = sub_0b7bd50(UnkP_EvalDef(pJob->m_pDef), &pOps[first + 1], (const float*)pPart, age, rel);
    const float z = sub_0b7bd50(UnkP_EvalDef(pJob->m_pDef), &pOps[first + 2], (const float*)pPart, age, rel);
    return _mm_add_ps(_mm_mul_ps(_mm_set1_ps(z), pJob->m_xform[2]),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(x), pJob->m_xform[0]),
                                 _mm_mul_ps(_mm_set1_ps(y), pJob->m_xform[1])));
}

// @func 0x00c4c510
// Fields of a particle in world space: position and velocity through the particle-to-
// world rows, the scale (operands 3..5, at the age in 1/300 units and the age relative
// to the particle's lifespan field), and with definition flag bits 0 / 1 two
// directions (operands 14..16, then the next three).
void CullJob::sub_0c4c510(Unk_PartInstTemp* pTemp, Unk_Particle* pPart)
{
    const __m128 p = _mm_loadu_ps(pPart->m_data);
    const uint32_t lifeField = m_pDef->m_pLayout->m_lifespan;
    __m128 pos = _mm_add_ps(_mm_mul_ps(m_xform[0], UnkV_Splat0(p)), _mm_mul_ps(UnkV_Splat1(p), m_xform[1]));
    pos = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m_xform[2]), pos), m_xform[3]);
    // xyz of the second vector, w = 0.
    const __m128 v = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(),
                                                      _mm_loadu_si128((const __m128i*)&pPart->m_data[4]), 0x3f));
    __m128 vel = _mm_add_ps(_mm_mul_ps(m_xform[0], UnkV_Splat0(v)), _mm_mul_ps(m_xform[1], UnkV_Splat1(v)));
    vel = _mm_add_ps(_mm_mul_ps(m_xform[2], UnkV_Splat2(v)), vel);
    const float age = (float)(uint32_t)(m_frame - pPart->m_birth) / 300.0f;
    const float rel = age / pPart->m_data[lifeField];

    float t[4];
    _mm_storeu_ps(t, pos);
    pTemp->m_pos[0] = t[0];
    pTemp->m_pos[1] = t[1];
    pTemp->m_pos[2] = t[2];
    _mm_storeu_ps(t, vel);
    pTemp->field_10[0] = t[0];
    pTemp->field_10[1] = t[1];
    pTemp->field_10[2] = t[2];

    const Unk_PartEvalOperand* pOps = UnkP_DefOperands(m_pDef);
    const float sx = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[3], (const float*)pPart, age, rel);
    const float sy = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[4], (const float*)pPart, age, rel);
    const float sz = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[5], (const float*)pPart, age, rel);
    pTemp->m_scale[0] = sx;
    pTemp->m_scale[1] = sy;
    pTemp->m_scale[2] = sz;

    uint32_t next = 14;
    if (UnkP_DefFlags5a(m_pDef) & 1) {
        _mm_storeu_ps(t, UnkP_EvalDir(this, pOps, 14, pPart, age, rel));
        pTemp->field_34[0] = t[0];
        pTemp->field_34[1] = t[1];
        pTemp->field_34[2] = t[2];
        next = 17;
    }
    if (UnkP_DefFlags5a(m_pDef) & 2) {
        _mm_storeu_ps(t, UnkP_EvalDir(this, pOps, next, pPart, age, rel));
        pTemp->field_40[0] = t[0];
        pTemp->field_40[1] = t[1];
        pTemp->field_40[2] = t[2];
    }
}

// @func 0x00c4c810
// Fields of a particle for building (instances, ribbons, quads): sort key (age in
// frames), world position and velocity (particle-to-world rows), the age in 1/300
// units and relative to the lifespan field, the distance to the camera; defaults
// (scale 1, axis z, angle 0, directions z / y, zero colour extras), then evaluated:
// scale (operands 3..5), colour (6..9), axis (10..12), angle (13, fmodf 360), and from
// operand 14 on, by definition flag bits (+0x5a): 0 / 1 directions through the rows,
// 2 field_50, 3 field_64, 4 field_74.
void CullJob::sub_0c4c810(Unk_PartInstTemp* pTemp, Unk_Particle* pPart)
{
    const __m128 p = _mm_loadu_ps(pPart->m_data);
    const uint32_t key = m_frame - pPart->m_birth;
    const uint32_t lifeField = m_pDef->m_pLayout->m_lifespan;
    __m128 pos = _mm_add_ps(_mm_mul_ps(m_xform[0], UnkV_Splat0(p)), _mm_mul_ps(UnkV_Splat1(p), m_xform[1]));
    pos = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m_xform[2]), pos), m_xform[3]);
    // xyz of the second vector, w = 0.
    const __m128 v = _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(),
                                                      _mm_loadu_si128((const __m128i*)&pPart->m_data[4]), 0x3f));
    __m128 vel = _mm_add_ps(_mm_mul_ps(m_xform[0], UnkV_Splat0(v)), _mm_mul_ps(m_xform[1], UnkV_Splat1(v)));
    vel = _mm_add_ps(_mm_mul_ps(m_xform[2], UnkV_Splat2(v)), vel);
    const float age = (float)key / 300.0f;
    const float rel = age / pPart->m_data[lifeField];

    float t[4];
    pTemp->m_key = (int32_t)key;
    _mm_storeu_ps(t, pos);
    pTemp->m_pos[0] = t[0];
    pTemp->m_pos[1] = t[1];
    pTemp->m_pos[2] = t[2];
    _mm_storeu_ps(t, vel);
    pTemp->field_10[0] = t[0];
    pTemp->field_10[1] = t[1];
    pTemp->field_10[2] = t[2];
    const __m128 d = _mm_sub_ps(_mm_loadu_ps(View()->m_pos), pos);
    pTemp->m_dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d)))));
    _mm_storeu_ps(pTemp->field_64, _mm_setzero_ps());
    _mm_storeu_ps(pTemp->field_74, _mm_setzero_ps());
    pTemp->field_84 = age;
    pTemp->field_88 = rel;
    pTemp->field_8c = 0;
    pTemp->field_90 = 0;
    pTemp->field_34[0] = 0.0f;
    pTemp->field_34[1] = 0.0f;
    pTemp->field_34[2] = 1.0f;
    pTemp->field_40[0] = 0.0f;
    pTemp->field_40[1] = 1.0f;
    pTemp->field_40[2] = 0.0f;
    pTemp->m_scale[0] = 1.0f;
    pTemp->m_scale[1] = 1.0f;
    pTemp->m_scale[2] = 1.0f;
    pTemp->m_axis[0] = 0.0f;
    pTemp->m_axis[1] = 0.0f;
    pTemp->m_axis[2] = 1.0f;
    pTemp->m_angle = 0.0f;

    const Unk_PartEvalOperand* pOps = UnkP_DefOperands(m_pDef);
    const float* pParams = (const float*)pPart;
    float a = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[3], pParams, age, rel);
    float b = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[4], pParams, age, rel);
    float c = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[5], pParams, age, rel);
    pTemp->m_scale[0] = a;
    pTemp->m_scale[1] = b;
    pTemp->m_scale[2] = c;
    a = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[6], pParams, age, rel);
    b = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[7], pParams, age, rel);
    c = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[8], pParams, age, rel);
    float e = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[9], pParams, age, rel);
    pTemp->m_color[0] = a;
    pTemp->m_color[1] = b;
    pTemp->m_color[2] = c;
    pTemp->m_color[3] = e;
    a = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[10], pParams, age, rel);
    b = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[11], pParams, age, rel);
    c = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[12], pParams, age, rel);
    pTemp->m_axis[0] = a;
    pTemp->m_axis[1] = b;
    pTemp->m_axis[2] = c;
    pTemp->m_angle = fmodf(sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[13], pParams, age, rel), 360.0f);

    uint32_t next = 14;
    if (UnkP_DefFlags5a(m_pDef) & 1) {
        _mm_storeu_ps(t, UnkP_EvalDir(this, pOps, 14, pPart, age, rel));
        pTemp->field_34[0] = t[0];
        pTemp->field_34[1] = t[1];
        pTemp->field_34[2] = t[2];
        next = 17;
    }
    if (UnkP_DefFlags5a(m_pDef) & 2) {
        _mm_storeu_ps(t, UnkP_EvalDir(this, pOps, next, pPart, age, rel));
        pTemp->field_40[0] = t[0];
        pTemp->field_40[1] = t[1];
        pTemp->field_40[2] = t[2];
        next += 3;
    }
    if (UnkP_DefFlags5a(m_pDef) & 4) {
        pTemp->field_50 = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next], pParams, age, rel);
        next++;
    }
    if (UnkP_DefFlags5a(m_pDef) & 8) {
        a = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next], pParams, age, rel);
        b = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 1], pParams, age, rel);
        c = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 2], pParams, age, rel);
        e = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 3], pParams, age, rel);
        next += 4;
        pTemp->field_64[0] = a;
        pTemp->field_64[1] = b;
        pTemp->field_64[2] = c;
        pTemp->field_64[3] = e;
    }
    if (UnkP_DefFlags5a(m_pDef) & 0x10) {
        a = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next], pParams, age, rel);
        b = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 1], pParams, age, rel);
        c = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 2], pParams, age, rel);
        e = sub_0b7bd50(UnkP_EvalDef(m_pDef), &pOps[next + 3], pParams, age, rel);
        pTemp->field_74[0] = a;
        pTemp->field_74[1] = b;
        pTemp->field_74[2] = c;
        pTemp->field_74[3] = e;
    }
}

// Culling sphere reads: key flags +0x10 (offset xyz in the particle frame, radius scale
// w), definition +0x100 bit 5 and +0x114, CullJob +0x21a0 (translation row after
// field_2170..field_2190).  INFERRED overlays: padding in the shared declarations.
// [V 0xc4d2a2, 0xc4d317, 0xc4d3a4, 0xc4d12e]
static inline __m128 UnkP_KeyFlagsOffset(const Unk_PartKeyFlags* pKeyFlags)
{
    return _mm_loadu_ps((const float*)((const char*)pKeyFlags + 0x10));
}
static inline float UnkP_DefFloat(const Unk_PartDef* pDef, size_t offset)
{
    return *(const float*)((const char*)pDef + offset);
}

// Squared length (x, y, z of v * v) and its square root as the cull code inlines it.
static inline float UnkP_HalfLength(__m128 v)
{
    const __m128 sq = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(v, v)));
    return _mm_cvtss_f32(UnkV_SafeSqrt(sq)) * 0.5f;
}

// @func 0x00c4ced0
// Culling sphere of a particle (xyz centre, radius w), from its world fields
// (sub_0c4c510) and scale (z only with definition flags 0x80 / 0x20, both scaled by the
// emitter's m_scale with emitter flag 3):
//  * definition flag 3 (trail): the midpoint of the trail's first segment through the
//    job's frame (field_2170..+0x21a0), radius half the length of (segment, scale x);
//    a trail whose +0x08 is not 0 or whose +0x0c is above -1 gives (0, 0, 0, 1e6);
//  * flag 5: the particle's matrix (sub_0c4d490) scaled, the key-flags offset taken
//    through it, radius max(x, y, z scale) * key-flags w;
//  * otherwise the particle position, radius half the extent of the quad pivoted at
//    definition +0x16c / +0x170 (flag 8: a flat quad of x scale, times max(+0x114, 1)
//    with definition +0x100 bit 5).
// The trail's +0x1c is written with the second index (twice).
Unk_Vec4 sub_0c4ced0(CullJob* pJob, Unk_Particle* pPart)
{
    Unk_PartInstTemp temp;
    pJob->sub_0c4c510(&temp, pPart);
    const Unk_PartDef* pDef = pJob->m_pDef;
    const Unk_PartEmitter* pEmitter = pJob->m_pEmitter;
    const uint64_t flags = pDef->m_flags;
    float sz = (flags & 0xa0) ? temp.m_scale[2] : 0.0f;
    float sx = temp.m_scale[0];
    float sy = temp.m_scale[1];
    if (pEmitter->m_flags & 8) {
        sz *= pEmitter->m_scale[2];
        sx *= pEmitter->m_scale[0];
        sy *= pEmitter->m_scale[1];
    }

    __m128 centre;
    float radius;
    if (flags & 8) {
        const uint64_t ofs = ((flags >> 14) & 0x40) + (pDef->field_198 == 5 ? 0x40 : 0);
        char* pTrail = (char*)pPart + ((ofs >> 4) + pDef->field_48) * 16;
        centre = _mm_setzero_ps();
        radius = 1000000.0f;
        if (*(const float*)(pTrail + 0x08) == 0.0f && !(*(const float*)(pTrail + 0x0c) > -1.0f)) {
            uint32_t idx = *(const uint32_t*)(pTrail + 0x14);
            *(uint32_t*)(pTrail + 0x1c) = idx;
            const __m128 first = _mm_loadu_ps((const float*)(pTrail + 0x30 + (uint64_t)idx * 16));
            if (idx != *(const uint32_t*)(pTrail + 0x18)) {
                const uint32_t n = *(const uint32_t*)pTrail;
                idx = (idx + n - 1) % n;
            }
            *(uint32_t*)(pTrail + 0x1c) = idx;
            const __m128 d = _mm_sub_ps(_mm_loadu_ps((const float*)(pTrail + 0x30 + (uint64_t)idx * 16)), first);
            const __m128 mid = _mm_add_ps(first, _mm_mul_ps(d, _mm_set1_ps(0.5f)));
            const __m128 row3 = _mm_loadu_ps((const float*)((const char*)pJob + 0x21a0));
            centre = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(mid), pJob->field_2190),
                                           _mm_add_ps(_mm_mul_ps(UnkV_Splat0(mid), pJob->field_2170),
                                                      _mm_mul_ps(UnkV_Splat1(mid), pJob->field_2180))),
                                row3);
            const __m128 sq = _mm_add_ps(_mm_set1_ps(sx * sx), UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d))));
            radius = _mm_cvtss_f32(UnkV_SafeSqrt(sq)) * 0.5f;
        }
    } else if (flags & 0x20) {
        Unk_Mat44 m;
        sub_0c4d490(&m, pJob, &temp);
        // Rows of diag(sx, sy, sz) taken through m (row 3 as a point).
        const __m128 s0 = _mm_setr_ps(sx, 0.0f, 0.0f, 0.0f);
        const __m128 s1 = _mm_setr_ps(0.0f, sy, 0.0f, 0.0f);
        const __m128 s2 = _mm_setr_ps(0.0f, 0.0f, sz, 0.0f);
        const __m128 s3 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        const __m128 m0 = m.row[0].m, m1 = m.row[1].m, m2 = m.row[2].m;
        const __m128 r0 = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s0), m2),
                                     _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s0), m0), _mm_mul_ps(UnkV_Splat1(s0), m1)));
        const __m128 r1 = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s1), m2),
                                     _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s1), m0), _mm_mul_ps(UnkV_Splat1(s1), m1)));
        const __m128 r2 = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s2), m2),
                                     _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s2), m0), _mm_mul_ps(UnkV_Splat1(s2), m1)));
        const __m128 r3 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(s3), m2),
                                                _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s3), m0),
                                                           _mm_mul_ps(UnkV_Splat1(s3), m1))),
                                     m.row[3].m);
        const __m128 k = UnkP_KeyFlagsOffset(pJob->m_pKeyFlags);
        centre = _mm_add_ps(r3, _mm_add_ps(_mm_mul_ps(UnkV_Splat2(k), r2),
                                           _mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(k)),
                                                      _mm_mul_ps(UnkV_Splat1(k), r1))));
        // vmaxss: the first operand when it is greater, else the second.
        const float t = sy > sz ? sy : sz;
        radius = (sx > t ? sx : t) * _mm_cvtss_f32(UnkV_Splat3(k));
    } else {
        centre = _mm_setr_ps(temp.m_pos[0], temp.m_pos[1], temp.m_pos[2], temp.m_pos[1]);
        const __m128 pivot = _mm_setr_ps(UnkP_DefFloat(pDef, 0x16c), UnkP_DefFloat(pDef, 0x170), 0.0f,
                                         UnkP_DefFloat(pDef, 0x170));
        if (flags & 0x100) {
            const __m128 a = UnkV_Abs(_mm_sub_ps(_mm_setzero_ps(), pivot));
            const __m128 b = UnkV_Abs(_mm_sub_ps(_mm_setr_ps(2.0f, 2.0f, 0.0f, 2.0f), pivot));
            radius = UnkP_HalfLength(_mm_mul_ps(_mm_set1_ps(sx), _mm_max_ps(a, b)));
            if (UnkP_DefByte(pDef, 0x100) & 0x20) {
                const float g = UnkP_DefFloat(pDef, 0x114);
                radius *= g > 1.0f ? g : 1.0f;
            }
        } else {
            const __m128 a = UnkV_Abs(_mm_sub_ps(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), pivot));
            const __m128 b = UnkV_Abs(_mm_sub_ps(_mm_setr_ps(2.0f, 2.0f, 1.0f, 2.0f), pivot));
            radius = UnkP_HalfLength(_mm_mul_ps(_mm_setr_ps(sx, sy, sz, sz), _mm_max_ps(a, b)));
        }
    }
    float c[4];
    _mm_storeu_ps(c, centre);
    return Unk_Vec4(_mm_setr_ps(c[0], c[1], c[2], radius));
}

// @func 0x00c4d3f0
// A 0x70-byte block record from the view's record buffer (NULL when full): type 3, the
// current block's slot count and root slot, the definition's field_20.
Unk_PartBlockRec* CullJob::sub_0c4d3f0()
{
    Unk_PartBlockRec* pRec = (Unk_PartBlockRec*)UnkP_BufferAlloc(View()->field_100, 0x70);
    if (pRec != NULL) {
        pRec->m_type = 3;
        pRec->field_02 = field_2080->m_slot;
        pRec->m_slots = field_2080->field_14;
        pRec->field_04 = m_pDef->field_20;
        pRec->field_08 = 0;
    }
    return pRec;
}

// @func 0x00c4d490
// Orientation of a particle: the basis (sub_0c6de10) of the two directions the
// definition selects (+0x174 / +0x176, negated by bit 1 of +0x175 / +0x177; bit 0 of
// +0x175 is keepA), translated to the particle position.  The output is set to the
// identity first.  UNRESOLVED: the image returns pOut in rax (an sret return); the
// shared declaration is void.
void sub_0c4d490(Unk_Mat44* pOut, CullJob* pJob, Unk_PartInstTemp* pTemp)
{
    pOut->row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    pOut->row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pOut->row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    pOut->row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const Unk_PartDef* pDef = pJob->m_pDef;
    const uint8_t flagsA = UnkP_DefByte(pDef, 0x175);
    Unk_Vec4 a = pJob->sub_0c4d7f0(UnkP_DefByte(pDef, 0x174), pTemp);
    a.m = _mm_mul_ps(a.m, (flagsA & 2) ? _mm_set1_ps(-1.0f) : _mm_set1_ps(1.0f));
    Unk_Vec4 b = pJob->sub_0c4d7f0(UnkP_DefByte(pDef, 0x176), pTemp);
    b.m = _mm_mul_ps(b.m, (UnkP_DefByte(pDef, 0x177) & 2) ? _mm_set1_ps(-1.0f) : _mm_set1_ps(1.0f));
    Unk_Mat44 basis = sub_0c6de10(a, b, flagsA & 1);
    pOut->row[0] = basis.row[0];
    pOut->row[1] = basis.row[1];
    pOut->row[2] = basis.row[2];
    pOut->row[3].m = _mm_setr_ps(pTemp->m_pos[0], pTemp->m_pos[1], pTemp->m_pos[2], 1.0f);
}

// @func 0x00c4d7f0
// Direction selected by a definition byte: 0 camera - particle, 1 / 2 view vectors,
// 3..5 the particle-to-world rows, 6..8 job vectors, 9..11 and 15 unit axes, 12..14
// particle fields; anything else row 2.  The byte is zero-extended by every caller
// (movzx); the image compares edx and indexes its jump table with the full rdx.
Unk_Vec4 CullJob::sub_0c4d7f0(uint8_t which, const Unk_PartInstTemp* pTemp)
{
    Unk_Vec4 r;
    switch (which) {
    case 0:
        r.m = _mm_sub_ps(_mm_loadu_ps(View()->m_pos),
                         _mm_setr_ps(pTemp->m_pos[0], pTemp->m_pos[1], pTemp->m_pos[2], pTemp->m_pos[1]));
        break;
    case 1:
        r.m = _mm_loadu_ps(View()->field_80);
        break;
    case 2:
        r.m = _mm_loadu_ps(View()->field_90);
        break;
    case 3:
        r.m = m_xform[0];
        break;
    case 4:
        r.m = m_xform[1];
        break;
    case 6:
        r.m = field_2170;
        break;
    case 7:
        r.m = field_2180;
        break;
    case 8:
        r.m = field_2190;
        break;
    case 9:
        r.m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        break;
    case 10:
        r.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        break;
    case 11:
        r.m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        break;
    case 12:
        r.m = _mm_setr_ps(pTemp->field_10[0], pTemp->field_10[1], pTemp->field_10[2], pTemp->field_10[1]);
        break;
    case 13:
        r.m = _mm_setr_ps(pTemp->field_34[0], pTemp->field_34[1], pTemp->field_34[2], pTemp->field_34[1]);
        break;
    case 14:
        r.m = _mm_setr_ps(pTemp->field_40[0], pTemp->field_40[1], pTemp->field_40[2], pTemp->field_40[1]);
        break;
    case 15:
        r.m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        break;
    case 5:
    default:
        r.m = m_xform[2];
        break;
    }
    return r;
}

// @func 0x00c4d930
// A 0x90-byte instance (16-aligned), NULL when the allocation fails.
Unk_PartInstance* CullJob::sub_0c4d930()
{
    Unk_AllocContext ctx = { 0x34 };
    Unk_PartInstance* pInst = (Unk_PartInstance*)sub_0c81270(0x90, &ctx, 0x10);
    if (pInst != NULL) {
        pInst->m_pKeyFlags = m_pKeyFlags;
        pInst->field_08 = m_pEmitter->field_28;
    }
    return pInst;
}

// Job-name registry node for CullJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0758;

// @func 0x00c4d980
// Static initialiser of the TU: registers CullJobEntryPoint under its name.
void sub_0c4d980(void)
{
    sub_0002570(&g_1aa0758, "CullJobEntryPoint", CullJobEntryPoint);
}
