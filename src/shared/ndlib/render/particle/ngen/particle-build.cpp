// shared/src/ndlib/render/particle/ngen/particle-build.cpp (TU 1450, 0xc45950..0xc46cee, 9 functions).
// Reconstruction by o55-rpart-2.  Path from the assert strings.
//
// Particle build stage: DrawStage (called by the particle renderer for one view and
// pass) picks the pass's slice of the sorted draw items, fills the caller's output
// record from the view's buffer, and runs a build job over the slice: consecutive
// items with the same batch key are drawn as one batch (DrawParticleBatch), mesh items
// (index 0x3ff) one by one (sub_0c46900).  The job reports its item count and run time
// (microseconds) to the stats block of the shared GlobalParams.
//
// DrawParticleBatch (0xc463b0) and sub_0c46900 (0xc46900) added by render-50: the
// batch draw (material / pass / blend state, the blackout redraw of passes 7 and 8) and
// the mesh-item draw.  All 9 functions of the TU are reconstructed.
//
// Not reconstructed: none.
//
// Names with image evidence: DrawStage, Construct, Run, DrawParticleBatch (assert
// __FUNCTION__ strings), bjparams, pStart, pEnd, alphaMask, isMesh, GlobalParams,
// kMagic, m_gparams (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/level.h"         // sub_0c81270 (size, context, align)
#include "unk/render.h"        // Unk_NgenMesh, Unk_NgenCbView, Unk_CBufferPool, mesh.cpp and ndgi callees
#include "unk/ndlib-fx.h"      // RequestBlendState, ClearRenderSurface, g_17a1290, g_1a51360
#include "unk/particle-ngen.h" // GlobalParams, Unk_BuildJob, Unk_ParticleRenderer

#define PARTICLE_BUILD_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-build.cpp"

// @func 0x00c45950 sym=_ZL11sub_0c45950PcmPKcz
// @func 0x00c45a10 sym=_ZL11sub_0c45a10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c45950, sub_0c45a10)

// @func 0x00c45b30
// Runs the build job of pass 'stage' (clamped to 14) for one view; with the debug
// option m_onlyPass set (not 0xf) every other pass is skipped.
// Kept as in the image: the pass name and the sorted-item slice are indexed with the
// unclamped stage, the buffer table with the clamped pass.
void Unk_ParticleRenderer::DrawStage(void* pArg1, Unk_PartDrawOut* pOut, void* pArg3, uint32_t view, uint32_t stage)
{
    uint32_t pass = stage < 0xe ? stage : 0xe;
    uint32_t onlyPass = m_pOptions->m_onlyPass;
    if (onlyPass != 0xf && onlyPass != pass)
        return;
    if (onlyPass != 0xf)
        pass = onlyPass;

    Unk_AllocContext context = { 0x34 };
    PushAllocator(&context, "", 0, "");
    Unk_BuildJob* pJob = new Unk_BuildJob;
    // INFERRED: a profiler marker name; the buffer is not used further.
    char name[0x40];
    sub_0007af0(name, "###### Particle Pass %s", g_14f4210[stage]);

    GlobalParams* pGParams = m_gparams;
    // UNRESOLVED: read 8 bytes before entry 'view' (see GlobalParams).
    Unk_PartSortedOut* pSorted = *(Unk_PartSortedOut**)((char*)&pGParams->m_entries[view] - 8);
    uint32_t startIdx = pSorted->m_pStarts[stage];
    uint32_t endIdx = startIdx + pSorted->m_pCounts[stage];
    Unk_PartSortedItem* pItems = pSorted->m_pRange->m_pStart;
    Unk_PartBuildBuffer* pBuffer =
        (Unk_PartBuildBuffer*)pGParams->m_entries[view].m_pBuffers[pGParams->m_passBuffer[pass]];
    uint32_t value = 0;
    if (pBuffer != NULL) {
        pOut->field_28 = pBuffer->field_10;
        pOut->field_20 = pBuffer->field_08;
        value = pBuffer->field_00;
    }
    pOut->field_18 = value;

    Unk_BuildJobParams bjparams;
    bjparams.m_pass = pass;
    bjparams.pStart = pItems + startIdx;
    bjparams.pEnd = pItems + endIdx;
    bjparams.m_pOut = pOut;
    bjparams.field_20 = pArg3;
    bjparams.m_view = view;
    uint8_t* pSortedInStart = (uint8_t*)pSorted->m_pRange->m_pStart;
    uint8_t* pSortedInEnd = (uint8_t*)pSorted->m_pRange->m_pEnd;
    RECON_ASSERTF((uint8_t*)bjparams.pStart >= pSortedInStart && (uint8_t*)bjparams.pEnd < pSortedInEnd,
                  "(U8 *)bjparams.pStart >= pSortedInStart && (U8 *)bjparams.pEnd < pSortedInEnd",
                  PARTICLE_BUILD_FILE, "DrawStage", 0xe1, "Out of bounds for pass %d! startIdx %d endIdx %d", pass,
                  startIdx, endIdx);

    pJob->Construct(pArg1, m_gparams, pSorted, &bjparams, field_70, field_b0);
    pJob->Run();
    pJob->Finish();
    pOut->field_18 = 0;
    PopAllocator();
}

// @func 0x00c45f00
void Unk_BuildJob::Construct(void* pArg, GlobalParams* pGParams, Unk_PartSortedOut* pSorted,
                             Unk_BuildJobParams* pParams, void* pArg5, void* pArg6)
{
    m_startTicks = __rdtsc();
    m_gparams = pGParams;
    field_08 = pArg;
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_BUILD_FILE, "Construct", 0xfa);
    field_10 = pSorted;
    m_pPassInfo = &m_gparams->m_pPassInfo[pParams->m_pass];
    m_pParams = pParams;
    m_pStart = pParams->pStart;
    m_pEnd = pParams->pEnd;
    m_pOut = pParams->m_pOut;
    m_count = 0;
    field_50 = pArg5;
    field_58 = pArg6;
}

// @func 0x00c45fc0
// Draws the items batch by batch.  Passes 7 and 8 assert that the item is neither
// alpha-masked nor a mesh, then draw with the alpha mask on.
// Kept as in the image: the key of the item at m_pEnd is read before the loop test.
void Unk_BuildJob::Run()
{
    Unk_PartSortedItem* pItem = m_pStart;
    Unk_PartBatchKey* pKey = pItem->m_pKey;
    Unk_PartSortedItem* pNext = NextBatch(pItem);
    while (pItem < m_pEnd) {
        uint8_t flag0e = pItem->field_0e;
        uint16_t index = pItem->m_index;
        bool alphaMask = true;
        if (!(m_pPassInfo->m_flags & 4))
            alphaMask = (pKey->m_pFlags->m_flags & 8) >> 3;
        uint32_t pass = m_pParams->m_pass;
        if (pass == 7 || pass == 8) {
            bool isMesh = index == 0x3ff;
            RECON_ASSERT(alphaMask == false && !isMesh, "alphaMask == false && !isMesh", PARTICLE_BUILD_FILE, "Run",
                         0x1b2);
            alphaMask = true;
        }
        if (index == 0x3ff)
            sub_0c46900(pKey, alphaMask);
        else
            DrawParticleBatch(pItem, (uint32_t)(pNext - pItem), pKey, flag0e != 0, alphaMask);
        pItem = pNext;
        pKey = pItem->m_pKey;
        pNext = NextBatch(pItem);
    }
}

// @func 0x00c46220
// Adds the item count, one run and the run time (microseconds) to the job stats.
// The elapsed ticks are truncated to 32 bits.
void Unk_BuildJob::Finish()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_34 += m_count;
    pStats->field_60++;
    pStats->field_8c += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c46340
// End of the batch starting at pItem: the following items with the same key, +0x0c
// byte and +0x0e zero / non-zero state.  Mesh items, and every item when GlobalParams
// flag 0x10 is set, are batches of one.
Unk_PartSortedItem* Unk_BuildJob::NextBatch(Unk_PartSortedItem* pItem)
{
    Unk_PartSortedItem* pNext = pItem + 1;
    if (m_gparams->m_flags04 & 0x10)
        return pNext;
    if (pItem->m_index == 0x3ff)
        return pNext;
    Unk_PartBatchKey* pKey = pItem->m_pKey;
    uint8_t key0c = pItem->field_0c;
    bool key0e = pItem->field_0e != 0;
    for (; pNext < m_pEnd; ++pNext) {
        if (pNext->m_pKey != pKey || pNext->field_0c != key0c || (pNext->field_0e != 0) != key0e)
            break;
    }
    return pNext;
}

// Copies a constant-buffer pool into a view (count, entries and, at +0x10, the scope).
// INFERRED: an inline; the stores are written scope, entries, count as in the image.
static inline void Unk_PartSetView(Unk_NgenCbView* pView, const Unk_CBufferPool* pPool)
{
    *(uint32_t*)pView->pad_10 = pPool->m_scope;
    pView->m_pEntries = pPool->m_pEntries;
    pView->m_count = pPool->m_count;
}

// Name printed by the build stage: +0x18 of the object at Unk_PartKeyFlags::field_08.
static inline const char* Unk_PartKeyName(const Unk_PartKeyFlags* pFlags)
{
    return *(const char* const*)((const char*)pFlags->field_08 + 0x18);
}

// Vertex-stream arguments of sub_0b6af60 (0x38 bytes on the stack).  Same layout as
// material.cpp's file-local Unk_NgenVertexStreamArgs (proposal: move that type to
// unk/render.h and use it here).  [V] 0xc46523..0xc4656c
struct Unk_PartStreamArgs
{
    void*           m_layout;    // +0x00 Unk_PartKeyFlags::field_68 / field_70
    uint32_t        m_08;        // +0x08 1 (one stream)
    uint8_t         pad_0c[4];
    void* const*    m_ppBuf;     // +0x10
    const uint32_t* m_pStrides;  // +0x18
    uint32_t        m_20;        // +0x20 0
    uint8_t         pad_24[4];
    const uint32_t* m_pOffsets;  // +0x28
    uint32_t        m_count;     // +0x30 Unk_PartQuadBatch::field_1c
};

// Byte view of the render options g_181a770 ('g_renderOptions' in the assert text).
// +0x6da: m_bHasBlackoutThisFrame [N]; +0x6db and +0x74c roles UNRESOLVED.
enum { kRenderOptHasBlackout = 0x6da, kRenderOpt6db = 0x6db, kRenderOpt74c = 0x74c };

// @func 0x00c463b0
// Draws 'count' sorted items of one batch (key = the batch record written by the cull job).
// Constant-buffer view 2 gets the material's pool, view 3 the pool at +0xe0 of the
// batch's field_08; passes 0xb and 0xd draw the key's second pass (field_60 / field_70),
// other passes the first.  Draw state: g_153d5e0, or with key flag bit 4 g_153d618 (bit 7
// clear) / g_153d650 (bit 7 set); bit 4 also forces the technique's +0x70 to 1 (and its
// byte +0x68 to 0) when flag0e is set, else to 2, restored after the draw.  In passes 7
// and 8 a blend state is requested from the pass's own, with the separate alpha
// factors 6 / 4 unless sub_0b2a3b0 gives 1; a value of 2 marks the frame as having a
// blackout (asserted to happen once).  Once the frame has a blackout, no blend state is
// passed, and after the draw the targets of set 0x58 are cleared to 1.0, the batch is
// drawn again into them, and sets 0x58 / 0x57 are rebound.
// Kept as in the image: the "Sprite %s" name is formatted and never used; the first
// clear loop does not test the target pointers, the second does.
void Unk_BuildJob::DrawParticleBatch(Unk_PartSortedItem* pItems, uint32_t count, Unk_PartBatchKey* pKey,
                                     bool flag0e, bool alphaMask)
{
    const Unk_PartQuadBatch* pBatch = (const Unk_PartQuadBatch*)pKey;
    Unk_PartKeyFlags* pFlags = pBatch->m_pKeyFlags;
    Unk_NgenMaterial* pMat = pFlags->field_50;
    char name[0x40];
    sub_0007af0(name, "Sprite %s", Unk_PartKeyName(pFlags));

    void* const* texA = (void* const*)m_pParams->field_20;
    Unk_PartSetView(&((Unk_NgenCbView*)m_pOut)[2], &pMat->m_20);
    // UNRESOLVED: the type behind Unk_PartQuadBatch::field_08 (a pool at +0xe0).
    Unk_PartSetView(&((Unk_NgenCbView*)m_pOut)[3], (const Unk_CBufferPool*)((const char*)pBatch->field_08 + 0xe0));

    // UNRESOLVED: the u16 at +0x00 of the pass record (pass number 0xb / 0xd).
    uint16_t passId = *(const uint16_t*)m_pPassInfo;
    bool second = passId == 0xd || passId == 0xb;
    uint8_t flags = pFlags->m_flags;
    const Unk_NgenDrawState* pState = &g_153d5e0;
    if (flags & 0x10)
        pState = (flags & 0x80) ? &g_153d650 : &g_153d618;
    Unk_NgenMatParam* pPass = second ? pFlags->field_60 : pFlags->field_58;
    void* layout = second ? pFlags->field_70 : pFlags->field_68;
    Unk_NgenTechnique* pTech = (Unk_NgenTechnique*)pPass->m_20;
    uint32_t saved70 = pTech->m_70;
    uint64_t saved68 = *(const uint64_t*)&pTech->m_68;   // +0x68..+0x6f as one qword
    if (flags & 0x10) {
        if (flag0e) {
            pTech->m_70 = 1;
            pTech->m_68 = false;
        } else {
            pTech->m_70 = 2;
        }
    }

    // UNRESOLVED: +0x10 of the object at field_50 (the renderer's +0x70 block): the vertex buffer.
    void* vertexBuffer = *(void* const*)((const char*)field_50 + 0x10);
    uint32_t stride = pFlags->field_2c;
    uint32_t offset = pFlags->field_2c * pBatch->field_14;
    Unk_PartStreamArgs streams;
    streams.m_layout = layout;
    streams.m_08 = 1;
    streams.m_ppBuf = &vertexBuffer;
    streams.m_pStrides = &stride;
    streams.m_20 = 0;
    streams.m_pOffsets = &offset;
    streams.m_count = pBatch->field_1c;
    uint32_t colorMask = alphaMask ? 0xffffffffu : 0x77777777u;

    void* pBlend = NULL;
    if (m_pParams->m_pass - 7 <= 1) {
        void** ppBlend = &pPass->m_18;
        g_181a770[kRenderOpt6db] = 1;
        uint32_t alphaSrc = 0;
        uint32_t alphaDst = 0;
        if (sub_0b2a3b0(ppBlend) != 1) {
            alphaSrc = 6;
            alphaDst = 4;
            if (sub_0b2a3b0(ppBlend) == 2) {
                RECON_ASSERT(g_181a770[kRenderOptHasBlackout] == false,
                             "g_renderOptions.m_bHasBlackoutThisFrame == false", PARTICLE_BUILD_FILE,
                             "DrawParticleBatch", 0x2a7);
                g_181a770[kRenderOptHasBlackout] = 1;
            }
        }
        bool b = sub_0b2a380(ppBlend) != 0;
        uint32_t c = sub_0b2a390(ppBlend);
        uint32_t d = sub_0b2a3b0(ppBlend);
        uint32_t e = sub_0b2a3d0(ppBlend);
        int32_t writeMask = (int32_t)sub_0b2a3f0(ppBlend);
        pBlend = RequestBlendState(g_1a51360, false, b, c, d, e, alphaSrc, 1, alphaDst, writeMask);
    }
    if (g_181a770[kRenderOptHasBlackout])
        pBlend = NULL;
    // UNRESOLVED: argument 9 of sub_0b6af60 is stored as a 32-bit zero.
    sub_0b6af60(pPass, (Unk_GfxContext*)field_08, (Unk_NgenCbView*)m_pOut, texA, NULL, NULL, pState, &streams,
                NULL, NULL, &colorMask, pBlend);

    uint32_t indexCount = count * pBatch->field_10;
    uint32_t firstIndex = pItems->m_index * pBatch->field_10;
    sub_0b2f670((Unk_GfxContext*)field_08, *(void* const*)((const char*)field_58 + 0x10), 0x39,
                pBatch->field_18 * 2);
    sub_0b2f710((Unk_GfxContext*)field_08, 5);
    sub_0b301c0((Unk_GfxContext*)field_08, indexCount, firstIndex, 0);

    if (g_181a770[kRenderOptHasBlackout]) {
        sub_0abd6e0(g_17a1290, (Unk_GfxContext*)field_08, 0x58, 0, 0, false);
        Unk_Vec4f color;
        UnkR_Store(color, _mm_set1_ps(1.0f));
        // g_17a1290 +0x63d0: target count of set 0x58, +0x63d8: its targets (+0x20 surface).
        uint32_t* pNumTargets = (uint32_t*)(g_17a1290 + 0x63d0);
        uint8_t* const* ppTargets = (uint8_t* const*)(g_17a1290 + 0x63d8);
        if (*pNumTargets != 0) {
            uint8_t a = g_181a770[kRenderOpt74c];
            Unk_GfxContext* pCtx = (Unk_GfxContext*)field_08;
            for (uint32_t i = 0; i < *pNumTargets; ++i)
                ClearRenderSurface(pCtx, *(void* const*)(ppTargets[i] + 0x20), &color, a, i);
        }
        sub_0b301c0((Unk_GfxContext*)field_08, indexCount, firstIndex, 0);
        for (uint32_t i = 0; i < *pNumTargets; ++i) {
            if (ppTargets[i] != NULL)
                sub_0b309c0((Unk_GfxContext*)field_08, *(void* const*)(ppTargets[i] + 0x20), i, 0);
        }
        sub_0abeb80(g_17a1290, (Unk_GfxContext*)field_08, 0x58, 0, 0, 1);
        sub_0abd6e0(g_17a1290, (Unk_GfxContext*)field_08, 0x57, 0, 0, false);
    }

    ((Unk_NgenCbView*)m_pOut)[2].m_count = 0;
    ((Unk_NgenCbView*)m_pOut)[3].m_count = 0;
    pTech->m_70 = saved70;
    *(uint64_t*)&pTech->m_68 = saved68;
    m_count++;
}

// Constant block of a mesh item (Unk_PartInstance::field_08 for mesh items): the four
// vectors at +0xa0 are refreshed before the draw, and its +0x10 is stored in the mesh's
// +0x1e8 for the time of the mesh's slot 2 call.  File-local view.  [V] 0xc46aed..0xc46b41
struct Unk_PartMeshConsts
{
    uint8_t   pad_00[0xa0];
    Unk_Vec4f field_a0;   // +0xa0 Unk_PartInstance::m_color
    Unk_Vec4f field_b0;   // +0xb0 Unk_PartInstance::field_50
    Unk_Vec4f field_c0;   // +0xc0 Unk_PartInstance::field_60
    Unk_Vec4f field_d0;   // +0xd0 Unk_PartInstance::field_80, w = 1
};

// Slot 2 (+0x10) of the mesh's primary vtable as called here; the class declares it as
// vf_10() without arguments.  UNRESOLVED: the type of the last argument (a 32-bit zero).
typedef void (*Unk_PartMeshDrawFn)(Unk_NgenMesh* pMesh, Unk_GfxContext* pCtx, void* pTech, uint32_t arg);

// @func 0x00c46900
// Draws one mesh item (key = the cull job's Unk_PartInstance): the mesh's world rows
// become scale x rotation (the instance quaternion) + position, four instance vectors
// are copied into its constant block, the mesh's slot 2 runs with the pass technique, then
// every sub-mesh is drawn as pass 3, technique 0, with the material's (view 2), the
// mesh's (view 3) and the sub-mesh's (view 5) constant pools and the colour mask
// 0xffffffff (alphaMask) or 0x77777777.  m_pOut is read as the array of constant-buffer
// views of the draw.
// Kept as in the image: the "Mesh %s" name is formatted and never used, and the
// 0x40-byte zeroed texture table (allocator 0x34) is not freed here.
void Unk_BuildJob::sub_0c46900(Unk_PartBatchKey* pKey, bool alphaMask)
{
    const Unk_PartInstance* pInst = (const Unk_PartInstance*)pKey;
    void* const* texA = (void* const*)m_pParams->field_20;
    const Unk_PartKeyFlags* pFlags = pInst->m_pKeyFlags;
    Unk_NgenMesh* pMesh = (Unk_NgenMesh*)pFlags->field_48;
    // UNRESOLVED: the u16 at +0x00 of the pass record selects a word of m_passBuffer (low
    // 16 bits), which indexes the qwords from GlobalParams +0xd8 (entry 0, see GlobalParams).
    uint16_t passIdx = *(const uint16_t*)m_pPassInfo;
    uint16_t slot = (uint16_t)m_gparams->m_passBuffer[passIdx];
    void* pTech = *(void* const*)((const char*)m_gparams + 0xd8 + (uint64_t)slot * 8);
    char name[0x40];
    sub_0007af0(name, "Mesh %s", Unk_PartKeyName(pFlags));

    // Rotation rows from the quaternion (row-vector convention, w lanes 0).
    const __m128 q = _mm_loadu_ps(pInst->m_rot);
    const __m128 q2 = _mm_add_ps(q, q);
    const __m128 qYZX = _mm_permute_ps(q, 0x09);
    const __m128 qZXY = _mm_permute_ps(q, 0x12);
    const __m128 sq = _mm_mul_ps(q, q2);
    const __m128 w2 = _mm_permute_ps(q2, 0xff);
    const __m128 zero = _mm_setzero_ps();
    const __m128 one = _mm_set1_ps(1.0f);
    __m128 plus = _mm_blend_ps(_mm_add_ps(_mm_mul_ps(qZXY, q2), _mm_mul_ps(qYZX, w2)), zero, 8);
    __m128 minus = _mm_blend_ps(_mm_sub_ps(_mm_mul_ps(qYZX, q2), _mm_mul_ps(qZXY, w2)), zero, 8);
    __m128 diag = _mm_blend_ps(
        _mm_sub_ps(_mm_sub_ps(one, _mm_permute_ps(sq, 0x09)), _mm_permute_ps(sq, 0x12)), zero, 8);
    const __m128 r0 = _mm_blend_ps(_mm_blend_ps(plus, diag, 1), minus, 4);
    const __m128 r1 = _mm_blend_ps(_mm_blend_ps(diag, minus, 1), plus, 4);
    const __m128 r2 = _mm_blend_ps(_mm_blend_ps(minus, plus, 1), diag, 4);

    // Scale rows: the diagonal of (sx, sy, sz, 1).
    const __m128 unitW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 scale = _mm_blend_ps(unitW, _mm_loadu_ps(pInst->m_scale), 7);
    const __m128 pos = _mm_blend_ps(unitW, _mm_loadu_ps(pInst->m_pos), 7);
    const __m128 s[4] = { _mm_blend_ps(zero, scale, 1), _mm_blend_ps(zero, scale, 2),
                          _mm_blend_ps(zero, scale, 4), _mm_blend_ps(zero, scale, 8) };
    Unk_Vec4f xform[4];
    for (int i = 0; i < 4; ++i) {
        __m128 row = _mm_add_ps(_mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(s[i])), _mm_mul_ps(r1, UnkV_Splat1(s[i]))),
                                _mm_mul_ps(r2, UnkV_Splat2(s[i])));
        if (i == 3)
            row = _mm_add_ps(pos, row);
        UnkR_Store(xform[i], row);
    }
    sub_0b77c40(pMesh, xform);

    Unk_PartMeshConsts* pConsts = (Unk_PartMeshConsts*)pInst->field_08;
    UnkR_Store(pConsts->field_a0, _mm_loadu_ps(pInst->m_color));
    UnkR_Store(pConsts->field_b0, _mm_loadu_ps(pInst->field_50));
    UnkR_Store(pConsts->field_c0, _mm_loadu_ps(pInst->field_60));
    UnkR_Store(pConsts->field_d0, _mm_blend_ps(unitW, _mm_loadu_ps(pInst->field_80), 7));
    // UNRESOLVED: mesh +0x1e8 (inside Unk_NgenMesh::pad_1e0) holds the block for the call.
    *(void**)((char*)pMesh + 0x1e8) = (char*)pConsts + 0x10;
    sub_0b77c20(pMesh);
    sub_0b308e0((Unk_GfxContext*)field_08);
    (*(Unk_PartMeshDrawFn* const*)pMesh)[2](pMesh, (Unk_GfxContext*)field_08, pTech, 0);
    sub_0b308f0((Unk_GfxContext*)field_08);
    *(void**)((char*)pMesh + 0x1e8) = NULL;

    Unk_AllocContext context = { 0x34 };
    void** texB = (void**)sub_0c81270(0x40, &context, 0x10);
    __builtin_memset(texB, 0, 0x40);
    uint32_t colorMask = alphaMask ? 0xffffffffu : 0x77777777u;
    sub_0b2f710((Unk_GfxContext*)field_08, 5);
    sub_0b781e0(pMesh);

    Unk_PartSetView(&((Unk_NgenCbView*)m_pOut)[3], (const Unk_CBufferPool*)&pMesh->m_160);
    for (int32_t i = 0; i < pMesh->m_150; ++i) {
        // Unk_NgenSubMesh is file-local to mesh.cpp: material +0x38, pool +0x340, 0x390 bytes.
        Unk_NgenSubMesh* pSub = (Unk_NgenSubMesh*)((char*)pMesh->m_158 + (int64_t)i * 0x390);
        const Unk_NgenMaterial* pMat = *(Unk_NgenMaterial* const*)((const char*)pSub + 0x38);
        Unk_PartSetView(&((Unk_NgenCbView*)m_pOut)[2], &pMat->m_20);
        Unk_PartSetView(&((Unk_NgenCbView*)m_pOut)[5], (const Unk_CBufferPool*)((const char*)pSub + 0x340));
        sub_0b752a0(pSub, (Unk_GfxContext*)field_08, 3, 0, (Unk_NgenCbView*)m_pOut, texA, texB, NULL,
                    &colorMask);
        ((Unk_NgenCbView*)m_pOut)[2].m_count = 0;
        ((Unk_NgenCbView*)m_pOut)[5].m_count = 0;
    }
    ((Unk_NgenCbView*)m_pOut)[3].m_count = 0;
    m_count++;
}
