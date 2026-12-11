// shared/src/ndlib/render/particle/ngen/particle-update.cpp (TU 1456, 0xc4e690..0xc506ca, 13 functions).
// Reconstruction by o55-rpart-3.  Path from the assert strings.
//
// Particle update job: for every block of its slice of the setup block list, takes
// the block's particle definition and updates the block (sub_0c4e950).  The job
// reports its run count and run time (microseconds) to the stats block of the shared
// GlobalParams.  Three small per-particle / per-block helpers (sub_0c504b0,
// sub_0c50590, sub_0c50600) have no callers: they are inlined into sub_0c4e950 and
// emitted out of line as well.
//
// sub_0c4fee0 (0xc4fee0, the trail-history update of one particle, Unk_PartTrail) and
// sub_0c4e950 (0xc4e950, the per-block update: locator rows, field nodes, the two
// particle scripts four lanes at a time) added by render-50.
//
// Not reconstructed: none.
//
// Names with image evidence: UpdateJob (the constructor's __FUNCTION__),
// UpdateJobEntryPoint (job-name registration string), GlobalParams, kMagic and
// m_gparams (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, g_153d958
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/simd-vec.h"      // UnkV_* (sub_0c4fee0, sub_0c4e950)
#include "unk/bound-frame.h"   // UnkQ_Conj / UnkQ_InvRotate, Locator, BoundFrame (sub_0c4e950)
#include "unk/particle-ngen.h" // GlobalParams, UpdateJob, job stats, particle views

#define PARTICLE_UPDATE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-update.cpp"

// @func 0x00c4e690 sym=_ZL11sub_0c4e690PcmPKcz
// @func 0x00c4e750 sym=_ZL11sub_0c4e750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c4e690, sub_0c4e750)

// @func 0x00c4e870
UpdateJob::UpdateJob(GlobalParams* pGParams, void* pArg, Unk_SetupBlock* pBlocks, uint64_t count)
    : m_gparams(pGParams), m_pParams((Unk_PartUpdateParams*)pArg), m_pBlocks(pBlocks), m_numBlocks(count),
      m_flags(0)
{
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_UPDATE_FILE, "UpdateJob", 0x21);
}

// @func 0x00c4e8d0
void UpdateJob::sub_0c4e8d0()
{
    m_startTicks = __rdtsc();
    // UNRESOLVED: 8 bytes at GlobalParams +0x310, inside the variable entry table as
    // it is declared (see GlobalParams).
    field_50 = *(uint64_t*)((char*)m_gparams + 0x310);
    m_arrays = m_pParams->m_arrays;
}

// @func 0x00c4e900
void UpdateJob::sub_0c4e900()
{
    for (uint64_t i = 0; i < m_numBlocks; ++i) {
        Unk_PartBlock* pBlock = m_pBlocks[i].m_pBlock;
        // INFERRED: Unk_PartBlock::field_00 holds the definition (read as one at +0x38).
        m_pDef = (Unk_PartDef*)pBlock->field_00;
        sub_0c4e950(pBlock);
    }
}

// ---- sub_0c4e950 helpers (render-50) ----
// Definition fields inside Unk_PartDef's pads.  [V 0xc4ea0c, 0xc4f145, 0xc4fa92]
static inline uint8_t UnkP_DefXformMode(const Unk_PartDef* p) { return *((const uint8_t*)p + 0x4c); }
static inline uint16_t UnkP_DefWord(const Unk_PartDef* p, uint32_t off)
{
    return *(const uint16_t*)((const uint8_t*)p + off);
}
// Script code of the definition (Unk_PartSystemDef::field_c8 + start).
static inline const uint32_t* UnkP_DefCode(const Unk_PartDef* p, uint32_t startOff)
{
    return ((const Unk_PartSystemDef*)p)->field_c8 + UnkP_DefWord(p, startOff);
}
// Locator of the instance at +0x110 (beside BoundFrame / m_loc, inside pad_f0).  [V 0xc4ead3]
static inline const Locator* UnkP_InstLoc110(const Unk_ParticleInst* p)
{
    return (const Locator*)((const uint8_t*)p + 0x110);
}

// Rows of the rotation matrix of quaternion q (w lanes 0), operation for operation as
// inlined at 0xc4eaed and 0xc4ec19.
static inline void UnkP_QuatRows(__m128 q, __m128* pRows)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9);
    __m128 zxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 wyzx = _mm_mul_ps(yzx, w2);
    __m128 a = _mm_mul_ps(yzx, q2);
    __m128 b = _mm_mul_ps(zxy, q2);
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 plus = _mm_add_ps(b, wyzx);
    __m128 minus = _mm_sub_ps(a, _mm_mul_ps(zxy, w2));
    plus = _mm_blend_ps(plus, zero, 8);
    diag = _mm_blend_ps(diag, zero, 8);
    minus = _mm_blend_ps(minus, zero, 8);
    pRows[0] = _mm_blend_ps(_mm_blend_ps(plus, diag, 1), minus, 4);
    pRows[1] = _mm_blend_ps(_mm_blend_ps(diag, minus, 1), plus, 4);
    pRows[2] = _mm_blend_ps(_mm_blend_ps(minus, plus, 1), diag, 4);
}

// Row v times the 3x3 rows b, as inlined at 0xc4ecf7..0xc4edb4: z * b2 + (x * b0 + y * b1).
static inline __m128 UnkP_RowMul(__m128 v, const __m128* b)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), b[0]), _mm_mul_ps(UnkV_Splat1(v), b[1]));
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), b[2]), xy);
}

// @func 0x00c4e950
// Updates one block.  The instance (block +0x20) gives the frame (+0x18 low word) and
// the frames to advance (bits 36..47); with none the function returns at once.  The
// definition's transform mode (+0x4c) selects the locator kept as rows at field_1060:
// 1 the instance's parent space, 2 its world locator (both from the cached copies at
// +0x110 / +0x130 when instance flag 0x800 is set, else through its BoundFrame), other
// values identity.  field_10a0 receives the inverse of those rows and field_10e0 their
// product with the inverse of the parent space (the rows sub_0c4fee0 applies).  The
// field nodes are evaluated into field_0060 (sub_0c57c60, 16 states), sub_0c59710 runs,
// then the particles go four at a time (slot stride from the definition): the lanes
// with flags & 0x2801 == 0x2001 run the update script (+0xa2 start, +0xa6 length);
// with definition flag 3 every lane gets its trail update unless flag 0x800 is set;
// with field_194 the lanes without flag bit 1 get sub_0c504b0, with a non-zero
// field_54 the lanes with bit 1 get sub_0c50590; the lanes that had flag 0x800 before
// the script run the second script (+0xa0 / +0xa4), after which 0x800 is cleared on
// every lane.  Finally the block time (sub_0c50600, inlined).
// The lane loop's next index is taken from the last lane below the slot count, as in
// the image (lzcnt of the mask edge).
void UpdateJob::sub_0c4e950(Unk_PartBlock* pBlock)
{
    const Unk_PartDef* pDef = m_pDef;
    const uint32_t idx194 = pDef->field_194;
    const uint64_t defFlags = pDef->m_flags;
    uint64_t bytes = ((defFlags >> 14) & 0x40) + (uint64_t)(pDef->field_198 == 5) * 0x40;
    uint64_t extra = (defFlags & 8) ? (((uint32_t)*((const uint8_t*)pDef + 0x131) << 4) + 0x3f) & 0x1ff0 : 0;
    bytes |= (uint16_t)(pDef->field_198 - 3) < 2 ? 0x10 : 0;
    const uint32_t units = (uint32_t)(((bytes + extra) >> 4) + pDef->field_48);
    m_blockTicks = __rdtsc();
    Unk_ParticleInst* pInst = (Unk_ParticleInst*)pBlock->m_pRootData;
    field_28 = pBlock->m_pRootData;
    const uint64_t word = UnkP_InstFrameWord(pInst);
    field_30 = (uint32_t)word;
    field_34 = (uint32_t)(word >> 36) & 0xfff;
    if (field_34 == 0)
        return;

    // Locator rows.
    const uint8_t mode = UnkP_DefXformMode(m_pDef);
    const bool cached = (pInst->m_flags & 0x800) != 0;
    __m128 rows[4];
    if (mode == 1 || mode == 2) {
        __m128 pos, rot;
        if (mode == 2) {
            if (!cached) {
                Locator loc = pInst->m_frame.GetLocatorWs();
                pos = loc.m_pos.m;
                rot = loc.m_rot.m;
            } else {
                pos = pInst->m_loc.m_pos.m;
                rot = pInst->m_loc.m_rot.m;
            }
        } else {
            const Locator* pLoc = cached ? UnkP_InstLoc110(pInst) : pInst->m_frame.GetParentSpace();
            pos = pLoc->m_pos.m;
            rot = pLoc->m_rot.m;
        }
        UnkP_QuatRows(rot, rows);
        rows[3] = _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    } else {
        rows[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        rows[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        rows[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        rows[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    }
    for (int k = 0; k < 4; k++)
        _mm_storeu_ps(field_1060[k], rows[k]);

    // Rows times the inverse of the parent space.
    const Locator* pParent = (pInst->m_flags & 0x800) ? UnkP_InstLoc110(pInst) : pInst->m_frame.GetParentSpace();
    const __m128 zero = _mm_setzero_ps();
    __m128 inv[4];
    UnkP_QuatRows(UnkQ_Conj(pParent->m_rot.m), inv);
    inv[3] = _mm_blend_ps(UnkQ_InvRotate(pParent->m_rot.m, _mm_sub_ps(zero, pParent->m_pos.m)),
                          _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    for (int k = 0; k < 3; k++)
        _mm_storeu_ps(field_10e0[k], UnkP_RowMul(_mm_loadu_ps(field_1060[k]), inv));
    _mm_storeu_ps(field_10e0[3], _mm_add_ps(inv[3], UnkP_RowMul(_mm_loadu_ps(field_1060[3]), inv)));

    // Inverse of the locator rows (transposed cross products over the determinant).
    {
        __m128 a0 = _mm_loadu_ps(field_1060[0]);
        __m128 a1 = _mm_loadu_ps(field_1060[1]);
        __m128 a2 = _mm_loadu_ps(field_1060[2]);
        __m128 s0 = _mm_permute_ps(a0, 9);
        __m128 s1 = _mm_permute_ps(a1, 9);
        __m128 s2 = _mm_permute_ps(a2, 9);
        __m128 c01 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a0, s1), _mm_mul_ps(s0, a1)), 9);
        __m128 c12 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a1, s2), _mm_mul_ps(s1, a2)), 9);
        __m128 c20 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(s0, a2), _mm_mul_ps(a0, s2)), 9);
        __m128 nt = _mm_sub_ps(zero, _mm_loadu_ps(field_1060[3]));
        __m128 d = _mm_mul_ps(a2, c01);
        __m128 h = _mm_add_ps(d, _mm_permute_ps(d, 0x39));
        h = _mm_add_ps(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d), 1)), h);
        __m128 r = _mm_blend_ps(UnkV_RecipNR(UnkV_Splat0(h)), zero, 8);
        __m128 lo = _mm_unpacklo_ps(c12, c20);
        __m128 hi = _mm_unpackhi_ps(c12, c20);
        __m128 i0 = _mm_shuffle_ps(lo, c01, 0x04);
        __m128 i1 = _mm_shuffle_ps(lo, c01, 0x1e);
        __m128 i2 = _mm_shuffle_ps(hi, c01, 0x24);
        __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nt), i2),
                              _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nt), i0), _mm_mul_ps(UnkV_Splat1(nt), i1)));
        _mm_storeu_ps(field_10a0[0], _mm_mul_ps(i0, r));
        _mm_storeu_ps(field_10a0[1], _mm_mul_ps(i1, r));
        _mm_storeu_ps(field_10a0[2], _mm_mul_ps(i2, r));
        _mm_storeu_ps(field_10a0[3], _mm_add_ps(_mm_mul_ps(t, r), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    }

    // Field nodes.
    Unk_PartEvalCtxView ctx;
    ctx.m_t0 = (float)(uint64_t)(uint32_t)(field_30 - UnkP_InstStartFrame(pInst)) / 300.0f;
    ctx.m_t1 = (float)(uint64_t)field_34 / 300.0f;
    ctx.m_t2 = 0.0f;
    ctx.m_pDef = (Unk_PartSystemDef*)m_pDef;
    ctx.m_pInst = pInst;
    ctx.m_seed = (uint16_t)pBlock->field_28;
    // UNRESOLVED: the second argument (never read by the callee) is 0x10 in the image.
    sub_0c57c60((Unk_PartFieldState*)field_0060, (void*)0x10, (Unk_PartEvalCtx*)&ctx);
    sub_0c59710(this, pBlock);

    const uint32_t count = pBlock->field_0e;
    if (count != 0) {
        char* pSlots = (char*)pBlock + 0x30;
        const __m128i countV = _mm_set1_epi32((int)count);
        const __m128i unitsV = _mm_set1_epi32((int)units);
        uint32_t i = 0;
        uint32_t next;
        do {
            uint32_t idx[4] = { i, i + units, i + units * 2, i + units * 3 };
            Unk_Particle* p[4];
            for (int k = 0; k < 4; k++)
                p[k] = (Unk_Particle*)(pSlots + ((uint64_t)idx[k] << 4));
            const __m128i flags = _mm_setr_epi32(p[0]->m_flags, p[1]->m_flags, p[2]->m_flags, p[3]->m_flags);
            const __m128i idxV = _mm_setr_epi32((int)idx[0], (int)idx[1], (int)idx[2], (int)idx[3]);
            const __m128i valid = _mm_cmpgt_epi32(countV, idxV);
            const __m128i alive = _mm_and_si128(
                valid, _mm_cmpeq_epi32(_mm_and_si128(flags, _mm_set1_epi32(0x2801)), _mm_set1_epi32(0x2001)));
            const uint32_t edge = (uint32_t)_mm_movemask_ps(_mm_castsi128_ps(_mm_xor_si128(valid, _mm_srli_si128(valid, 4))));
            union { __m128i v; uint32_t u[4]; } nextV;
            nextV.v = _mm_add_epi32(idxV, unitsV);
            next = nextV.u[31 - __builtin_clz(edge)];
            if (_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(alive, _mm_setzero_si128()))) != 0xf)
                RunParticleScript(p, UnkP_DefCode(m_pDef, 0xa2), UnkP_DefWord(m_pDef, 0xa6), m_pDef, pInst, field_30,
                                  alive, field_34);
            __m128i had800 = _mm_and_si128(flags, _mm_set1_epi32(0x800));
            if (m_pDef->m_flags & 8) {
                for (int k = 0; k < 4; k++)
                    if (idx[k] < next && !(p[k]->m_flags05 & 8))
                        sub_0c4fee0(p[k]);
            }
            had800 = _mm_cmpeq_epi32(had800, _mm_set1_epi32(0x800));
            if (idx194 != 0xffff) {
                for (int k = 0; k < 4; k++)
                    if (idx[k] < next && !(p[k]->m_flags & 2))
                        sub_0c504b0(p[k]);
            }
            had800 = _mm_and_si128(had800, valid);
            if (m_pDef->field_54 != 0.0f) {
                for (int k = 0; k < 4; k++)
                    if (idx[k] < next && (p[k]->m_flags & 2))
                        sub_0c50590(p[k]);
            }
            if (_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(had800, _mm_setzero_si128()))) != 0xf) {
                RunParticleScript(p, UnkP_DefCode(m_pDef, 0xa0), UnkP_DefWord(m_pDef, 0xa4), m_pDef, pInst, field_30,
                                  had800, field_34);
                for (int k = 0; k < 4; k++)
                    if (idx[k] < next)
                        p[k]->m_flags05 &= 0xf7;
            }
            i = next;
        } while (next < count);
    }
    sub_0c50600(pBlock);
}

// @func 0x00c4fbf0
// Counts one run, adds the run time (microseconds) to the job stats and merges the
// job flags.  Only the low 32 bits of the tick difference are used (sub ecx).
void UpdateJob::sub_0c4fbf0()
{
    uint32_t ticks = (uint32_t)(__rdtsc() - m_startTicks);
    float seconds = Unk_TicksToSeconds(ticks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_20 |= m_flags;
    pStats->field_44++;
    pStats->field_70 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c4fd10
void UpdateJobEntryPoint(uint64_t arg)
{
    UpdateJob* pJob = (UpdateJob*)arg;
    Unk_AllocContext context = { 0x31 };
    PushAllocator(&context, "", 0, "");
    pJob->sub_0c4e8d0();
    pJob->sub_0c4e900();
    pJob->sub_0c4fbf0();
    PopAllocator();
}

// Trail data of a particle (NULL without definition flag bit 3); the same computation as
// CullJob::BuildTrails.  [V 0xc4fee2..0xc4ff21]
static inline Unk_PartTrail* UnkP_Trail(const Unk_PartDef* pDef, Unk_Particle* pPart)
{
    if (!(pDef->m_flags & 8))
        return NULL;
    uint64_t ofs = ((pDef->m_flags >> 14) & 0x40) + (pDef->field_198 == 5 ? 0x40 : 0);
    return (Unk_PartTrail*)((char*)pPart + ((ofs >> 4) + pDef->field_48) * 16);
}

static inline __m128 UnkP_TrailPoint(const Unk_PartTrail* pTrail, uint32_t i)
{
    return _mm_loadu_ps(pTrail->m_points[i]);
}

// @func 0x00c4fee0
// Trail update of one particle.  Without particle flag bit 1 the particle position is
// transformed by the job's rows (field_10e0) and, when it moved away from the previous
// stored position: with a cosine limit (field_0c > -1, at least 3 positions) a new
// position is started once the direction turned past the limit and the distance exceeds
// field_08 (the head position always follows the particle); otherwise the gap is filled
// with positions field_08 apart.  With flag bit 1 the length limit shrinks by
// field_34 / 300 x the definition's field_140, and flag bits 0-1 are cleared when the
// trail length is 0.  Then the ring is walked from the head backwards, accumulating the
// segment lengths up to the limit (field_04, or 1000 when 0): the segment that crosses
// it is cut (its old end moved onto the limit) and becomes the tail.
// Kept as in the image: the trail pointer is used without a NULL test (it is NULL
// without definition flag bit 3); the head position is not stored when the distance is 0.
void UpdateJob::sub_0c4fee0(Unk_Particle* pPart)
{
    const Unk_PartDef* pDef = m_pDef;
    Unk_PartTrail* pTrail = UnkP_Trail(pDef, pPart);
    uint16_t flags = pPart->m_flags;
    uint32_t frames = field_34;
    __m128 shrink = _mm_setzero_ps();
    const __m128 dirDefault = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);

    if (!(flags & 2)) {
        const __m128 p = _mm_loadu_ps(pPart->m_data);
        __m128 world = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), _mm_loadu_ps(field_10e0[0])),
                                  _mm_mul_ps(UnkV_Splat1(p), _mm_loadu_ps(field_10e0[1])));
        world = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), _mm_loadu_ps(field_10e0[2])), world);
        world = _mm_add_ps(world, _mm_loadu_ps(field_10e0[3]));

        uint32_t n = pTrail->m_capacity;
        uint32_t head = pTrail->m_head;
        __m128 prev = UnkP_TrailPoint(pTrail, (head + n - 1) % n);
        __m128 d = _mm_sub_ps(prev, world);
        __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (_mm_cvtss_f32(dist) > 0.0f) {
            bool storeHead = true;
            if (n >= 3) {
                float cosMax = pTrail->field_0c;
                if (cosMax > -1.0f) {
                    __m128 e = _mm_sub_ps(world, UnkP_TrailPoint(pTrail, head));
                    __m128 dir = UnkV_NormalizeOr(e, UnkV_Dot3(e, e), dirDefault);
                    __m128 last = _mm_loadu_ps(pTrail->field_20);
                    if (1e-5f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(last, last)))) {
                        last = dir;
                        _mm_storeu_ps(pTrail->field_20, dir);
                    }
                    float c = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, last)));
                    if (cosMax > c && _mm_cvtss_f32(dist) > pTrail->field_08) {
                        head = (head + 1) % n;
                        _mm_storeu_ps(pTrail->field_20, dir);
                        pTrail->m_head = head;
                        uint32_t tail = pTrail->m_tail;
                        if (head == tail)
                            tail = (head + 1) % n;
                        pTrail->m_tail = tail;
                    }
                } else {
                    float minLen = pTrail->field_08;
                    if (_mm_cvtss_f32(dist) > minLen) {
                        __m128 e = _mm_sub_ps(world, prev);
                        __m128 vMin = _mm_set1_ps(minLen);
                        __m128 step = _mm_mul_ps(UnkV_NormalizeOr(e, UnkV_Dot3(e, e), dirDefault), vMin);
                        uint32_t tail = pTrail->m_tail;
                        uint32_t idx = head;
                        do {
                            prev = _mm_add_ps(step, prev);
                            _mm_storeu_ps(pTrail->m_points[idx], prev);
                            head = (head + 1) % n;
                            if (head == tail)
                                tail = (tail + 1) % n;
                            dist = _mm_sub_ps(dist, vMin);
                            idx = head;
                        } while (_mm_cvtss_f32(dist) > minLen);
                        pTrail->m_head = head;
                        pTrail->m_tail = tail;
                        _mm_storeu_ps(pTrail->m_points[head], world);
                        storeHead = false;
                    }
                }
            }
            if (storeHead)
                _mm_storeu_ps(pTrail->m_points[head], world);
        }
    } else {
        float s = (float)frames / 300.0f * pDef->field_140;
        pPart->m_flags = flags & (pTrail->field_10 == 0.0f ? (uint16_t)0xfffc : (uint16_t)0xffff);
        shrink = _mm_set1_ps(s);
    }

    // Length limit.
    float rem = pTrail->field_04;
    float s0 = _mm_cvtss_f32(shrink);
    float limit;
    if (s0 != 0.0f) {
        if (rem == 0.0f)
            rem = pTrail->field_10;
        float v = rem - s0;
        limit = v > 0.0f ? v : 0.0f;
        pTrail->field_04 = limit;
    } else {
        limit = rem != 0.0f ? rem : 1000.0f;
    }
    pTrail->field_10 = 0.0f;
    const __m128 vLimit = _mm_set1_ps(limit);

    // Walk back from the head while the accumulated length stays below the limit.
    uint32_t n = pTrail->m_capacity;
    uint32_t i = (pTrail->m_head + n - 1) % n;
    pTrail->field_1c = i;
    float* pNewer = pTrail->m_points[pTrail->m_head];
    float* pOlder = pTrail->m_points[i];
    __m128 older = _mm_loadu_ps(pOlder);
    __m128 d = _mm_sub_ps(older, _mm_loadu_ps(pNewer));
    __m128 seg = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    float acc = 0.0f;
    if (i != pTrail->m_tail) {
        for (;;) {
            if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(seg, _mm_set1_ps(acc)), vLimit)))
                break;
            acc += _mm_cvtss_f32(seg);
            pTrail->field_10 = acc;
            i = (i + n - 1) % n;
            pTrail->field_1c = i;
            pNewer = pOlder;
            pOlder = pTrail->m_points[i];
            __m128 p = _mm_loadu_ps(pOlder);
            d = _mm_sub_ps(p, older);
            seg = UnkV_SafeSqrt(UnkV_Dot3(d, d));
            older = p;
            if (i == pTrail->m_tail)
                break;
        }
    }
    __m128 vAcc = _mm_set1_ps(acc);
    __m128 add = seg;
    if (UnkV_AllTrue(_mm_cmplt_ps(vLimit, _mm_add_ps(seg, vAcc)))) {
        __m128 r = UnkV_RecipNR(seg);
        __m128 part = _mm_sub_ps(vLimit, vAcc);
        add = part;
        __m128 a = _mm_loadu_ps(pNewer);
        __m128 b = _mm_loadu_ps(pOlder);
        _mm_storeu_ps(pOlder, _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_mul_ps(part, r))));
        pTrail->m_tail = i;
    }
    acc += _mm_cvtss_f32(add);
    pTrail->field_10 = acc;
}

// @func 0x00c504b0
// When m_pA[i] - field_08 exceeds m_pB[i] (i = the definition's field_194): clears
// flag bit 0 (kept only when the field below is set and bit 6 is clear), and when the
// definition has a non-zero field_140 (with flag bit 3) or field_54, also sets bit 1
// when bit 6 is clear and sets the particle's scale / alpha field to 1.
void UpdateJob::sub_0c504b0(Unk_Particle* pPart)
{
    const Unk_PartDef* pDef = m_pDef;
    uint64_t idx = pDef->field_194;
    if (idx == 0xffff)
        return;
    uint32_t age = m_arrays.m_pA[idx] - pPart->field_08;
    if (age <= m_arrays.m_pB[idx])
        return;

    float* pField = UnkP_Field(pPart, pDef->m_pLayout->m_scale);
    bool set = false;
    if (pField != NULL) {
        if ((pDef->m_flags & 8) && pDef->field_140 != 0.0f)
            set = true;
        else
            set = pDef->field_54 != 0.0f;
    }
    uint16_t flags = pPart->m_flags;
    uint16_t bit6Clear = !((flags >> 6) & 1);
    flags &= set ? (uint16_t)(0xfffe | bit6Clear) : (uint16_t)0xfffe;
    pPart->m_flags = flags;
    if (set) {
        pPart->m_flags = flags | (uint16_t)(bit6Clear << 1);
        *pField = 1.0f;
    }
}

// @func 0x00c50590
// Moves the particle's scale / alpha field by field_34 frames of the definition's
// field_54 per 300 frames, clamped at 0; at 0 clears flag bits 0 and 1.
// Kept as in the image: the field pointer is used without a NULL test.
void UpdateJob::sub_0c50590(Unk_Particle* pPart)
{
    float delta = (float)field_34 / -300.0f * m_pDef->field_54;
    float* pField = UnkP_Field(pPart, m_pDef->m_pLayout->m_scale);
    float v = delta + *pField;
    v = v > 0.0f ? v : 0.0f;
    *pField = v;
    pPart->m_flags &= v == 0.0f ? (uint16_t)0xfffc : (uint16_t)0xffff;
}

// @func 0x00c50600
// Adds the time spent on the block since m_blockTicks (microseconds) to the block.
void UpdateJob::sub_0c50600(Unk_PartBlock* pBlock)
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_blockTicks);
    pBlock->field_2c += seconds * 1000000.0f;
}

// Job-name registry node for UpdateJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0788;

// @func 0x00c506b0
// Static initialiser of the TU: registers UpdateJobEntryPoint under its name.
void sub_0c506b0(void)
{
    sub_0002570(&g_1aa0788, "UpdateJobEntryPoint", UpdateJobEntryPoint);
}
