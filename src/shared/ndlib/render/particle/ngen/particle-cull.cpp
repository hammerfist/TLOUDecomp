// shared/src/ndlib/render/particle/ngen/particle-cull.cpp (TU 1454, 0xc49380..0xc4d99a, 25 functions).
// Reconstruction by o55-rpart-4.  Path from the assert strings.
//
// Particle cull job: for every block of its slice of the setup block list, culls the
// particles against the view of its camera and builds instances, ribbons or quads
// (particle-make-instance.cpp, particle-make-ribbon.cpp, particle-make-quad.cpp) into
// job-local buffers (0x7000 bytes of vertices, 0x800 indices, 0x200 sorted items,
// 0x200 batch records); WriteOutput copies them to the view's shared buffers.  The job
// reports its counts and run time (microseconds) to the stats block of GlobalParams.
//
// Reconstructed here: the constructor, start / finish and the entry point, the sphere
// / plane tests, the sorted-item append, the batch / instance / block-record
// allocators, the reset and the direction selector.
//
// Not reconstructed (left out, claims released):
//  * sub_0c498e0 (Run, 867 bytes: camera selection, view frame, block loop),
//    sub_0c49c50 (3089 bytes: one block, dispatch to instance / ribbon / quad building),
//    sub_0c4ac30 (498 bytes), sub_0c4af40 (3419 bytes: sort and append the entries),
//    sub_0c4bca0 (1311 bytes), sub_0c4c510 (757 bytes) and sub_0c4c810 (1717 bytes: the
//    particle field evaluation), sub_0c4ced0 (1304 bytes), sub_0c4d490 (862 bytes:
//    orientation matrix): large SIMD / control code not reviewed to the standard required.
//  * WriteOutput (0xc4c260): its vertex and index data come from Unk_DynamicBuffer::Allocate
//    (dynamic-buffer.cpp), whose class has no shared declaration yet (file-local in
//    dynamic-buffer.cpp and particle-draw-env.cpp).
//
// Names with image evidence: CullJob (constructor __FUNCTION__), CullJobEntryPoint
// (job-name registration string), GlobalParams, kMagic, m_gparams (assert text).
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"          // Unk_SpinLockAcquire / Release
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new[] (size, context)
#include "unk/level.h"           // sub_0c81270 (size, context, align)
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/simd-vec.h"        // Unk_Vec4, UnkV_*
#include "unk/particle-ngen.h"   // CullJob, GlobalParams, particle views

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
    return _mm_add_ps(UnkV_Splat3(plane), UnkV_Dot3(plane, s));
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
    __m128 s = _mm_loadu_ps(pSphere);
    __m128 d = UnkP_PlaneDist(pPlanes[4], s);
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
