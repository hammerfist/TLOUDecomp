// shared/src/ndlib/render/particle/ngen/particle-make-quad.cpp (TU 1468, 0xc5eca0..0xc62080, 14 functions).
// Reconstruction by o55-rpart-4; sub_0c60b90 by render-32.  Path from the assert strings.
//
// Quad (sprite) building of the particle cull job: every live particle of a block that
// passes the distance cull gets 4 (or 8: octagon / box) vertices in the job's vertex
// buffer (m_pVerts, Unk_PartKeyFlags::field_2c bytes each, field_20 per item).  The
// corners come from a frame of two scaled, rotated axes and a normal (sub_0c61960),
// pivoted by Unk_PartDef::field_16c / field_170; optional vertex attributes are
// written at offsets from the key flags (0xff = none), mostly as half floats.
// sub_0c5ff80 runs the child definition (CullJob::field_50 / field_58) on every
// particle of the block (BuildStateless), optionally sphere-culled against the view.
//
// The functions use the CullJob object (particle-cull.cpp, TU 1454) as 'this'; that
// they are CullJob members is INFERRED.
//
// BuildStateless (0xc5f4e0: spawns the stateless child particles through
// RunParticleScript and builds the visible ones as quads) added by render-50.  All 14
// functions of the TU are reconstructed.
//
// Not reconstructed: none.
//
// Names with image evidence: BuildOneQuad, BuildStateless (assert __FUNCTION__),
// 'kPartIndexInstance' (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"      // Unk_Vec4, Unk_Mat44, UnkV_*, sub_0c6e230
#include "unk/bound-frame.h"   // UnkQ_Rotate
#include "unk/msg.h"           // ScopedTempAllocator (BuildStateless)
#include "unk/ndlib-util.h"     // sub_0c810b0 (size, align)
#include "unk/particle-ngen.h" // CullJob, particle / key-flag / quad views

#define PARTICLE_MAKE_QUAD_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-make-quad.cpp"

// From the assert '(index >> 2) < kPartIndexInstance': the image compares index < 0xffc.
enum { kPartIndexInstance = 0x3ff };

// @func 0x00c5eca0 sym=_ZL11sub_0c5eca0PcmPKcz
// @func 0x00c5ed60 sym=_ZL11sub_0c5ed60PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c5eca0, sub_0c5ed60)

// Float to half without rounding (same inline code as particle-make-ribbon.cpp):
// exponents below 2^-15 give 0, otherwise sign, rebiased exponent (5 bits, wrapped)
// and the top 10 mantissa bits.
static inline uint32_t UnkP_FloatToHalf(float f)
{
    union { float f; uint32_t u; } bits;
    bits.f = f;
    uint32_t e = bits.u >> 23;
    if ((e & 0xf0) < 0x70)
        return 0;
    return ((bits.u >> 13) & 0x3ff) | ((bits.u >> 16) & 0x8000) | (((e << 10) + 0x4000) & 0x7c00);
}

// Three floats into lanes 0..2, lane 3 repeats lane 1 (vinsertps ..., 0x30 at 0xc6038b,
// 0xc60152, 0xc619a5), as in particle-make-instance.cpp.
static inline __m128 UnkP_Load3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

// x, y, z of v to p (vmovss + 2 x vextractps).
static inline void UnkP_Store3(char* p, __m128 v)
{
    float* f = (float*)p;
    f[0] = v[0];
    f[1] = v[1];
    f[2] = v[2];
}

// Linear ramp of d over [r[0], r[1]], clamped to [0, 1], then t + (1 - t) * 0 (the
// multiply by 0 is in the image), as in particle-make-instance.cpp.
static inline float UnkP_Ramp(float d, const float* r)
{
    float t = (d - r[0]) / (r[1] - r[0]);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return t + (1.0f - t) * 0.0f;
}

// v0 * x + v1 * y + v2 * z of the rows of m (lanes 0..2 of a).
static inline __m128 UnkP_Xform3(const Unk_Mat44& m, __m128 a)
{
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(a), m.row[2].m),
                      _mm_add_ps(_mm_mul_ps(m.row[0].m, UnkV_Splat0(a)), _mm_mul_ps(m.row[1].m, UnkV_Splat1(a))));
}

// @func 0x00c5ee80
// Builds the quads of up to 'count' live particles of the block, in rounds of at most
// as many quads as the vertex buffer (and field_2200) can hold; every round sorts and
// appends its entries (sub_0c4af40) and writes the output.  With definition flag bit
// 7 a round also stops at the first particle whose flag bit 15 differs from that of
// the particle the round started at.  Returns the number of quads built.
// Kept as in the image: the slot index is not reset between rounds, so when fewer than
// 'count' particles are alive the outer loop never ends; the bit-7 path reads the
// flags of the slot at the index even when it is past the last slot.
uint32_t CullJob::sub_0c5ee80(Unk_PartBlock* pBlock, uint32_t count)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    if (pKey->field_01 & 0x10)
        m_flags |= 0x1000;
    uint64_t byVerts = m_vertLimit / (uint32_t)(pKey->field_2c * pKey->field_20);
    uint64_t byOther = field_2200 / pKey->field_24;
    uint32_t limit = (uint32_t)(byVerts < byOther ? byVerts : byOther);

    uint32_t total = 0;
    if (count == 0)
        return total;
    uint32_t numSlots = pBlock->field_0e;
    Unk_Particle* pParts = (Unk_Particle*)((char*)pBlock + 0x30);
    bool bySign = (m_pDef->m_flags & 0x80) != 0;
    uint32_t i = 0;
    do {
        sub_0c4c4d0();
        uint32_t n = limit < count ? limit : count;
        uint16_t first = bySign ? UnkP_At(pParts, i)->m_flags : 0;
        uint32_t built = 0;
        for (; n != 0 && i < numSlots; i += m_stride) {
            Unk_Particle* pPart = UnkP_At(pParts, i);
            if (!(pPart->m_flags & 0x4000))
                continue;
            if (bySign && ((int16_t)pPart->m_flags < 0) != ((int16_t)first < 0))
                break;
            BuildOneQuad(pPart);
            --n;
            ++built;
        }
        uint8_t key = (uint8_t)pBlock->field_16;   // low byte only (movzx byte at 0xc5efb9)
        total += built;
        sub_0c4af40(key + (key >= 0xe ? m_pEmitter->field_22 : 0), bySign && (int16_t)first < 0, field_208d);
        WriteOutput();
        count -= built;
    } while (count != 0);
    return total;
}

// @func 0x00c5f140
// Distance cull, then takes field_20 vertices from the vertex buffer and fills them for
// one particle: corners, uv (flipbook or fixed), colour and the other attributes; adds
// a cull entry (sort key and the vertex index).  Returns false when culled or when the
// buffer is full.  The index is asserted before the buffer test.
bool CullJob::BuildOneQuad(Unk_Particle* pPart)
{
    __m128 p = _mm_loadu_ps(pPart->m_data);
    __m128 w = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m_xform[2]),
                          _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m_xform[0]),
                                     _mm_mul_ps(UnkV_Splat1(p), m_xform[1])));
    w = _mm_add_ps(w, m_xform[3]);
    if (m_pDef->m_flags & 0x10000) {
        __m128 d = _mm_sub_ps(*m_pCamPos, w);
        float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        if (m_pDef->m_fadeIn[0] >= dist)
            return false;
        if (dist >= m_pDef->m_fadeOut[1])
            return false;
    }

    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint32_t vertSize = pKey->field_2c;
    uint64_t pos = m_vertPos;
    uint32_t index = (uint32_t)(pos / vertSize);
    char* pVert = NULL;
    uint64_t next = pos + (uint32_t)(pKey->field_20 * vertSize);
    if (next <= m_vertLimit) {
        pVert = m_pVerts + pos;
        m_vertPos = next;
    }
    RECON_ASSERT((index >> 2) < kPartIndexInstance, "(index >> 2) < kPartIndexInstance",
                 PARTICLE_MAKE_QUAD_FILE, "BuildOneQuad", 0x1a9);
    if (pVert == NULL)
        return false;

    Unk_PartQuadTemp temp;
    sub_0c4c810(&temp, pPart);
    const Unk_PartView* pView = View();
    temp.m_depth = pView->m_mat[3][3] +
                   (w[2] * pView->m_mat[2][3] + (w[0] * pView->m_mat[0][3] + w[1] * pView->m_mat[1][3]));
    sub_0c603c0(pPart, &temp, pVert);
    if (m_pDef->field_181 == 1)
        sub_0c60b90(&temp, pVert);
    else
        sub_0c61310(&temp, pVert);
    sub_0c613a0(pPart, &temp, pVert);
    sub_0c61660(&temp, pVert);

    uint8_t mode = m_sortMode;
    bool invert = mode == 3 || mode == 6;
    if (mode == 2 || mode == 3) {
        m_entries[m_numEntries].m_key = temp.m_key ^ -(int32_t)invert;
        m_entries[m_numEntries].m_index = index;
    } else if (mode == 1 || mode == 4) {
        m_entries[m_numEntries].m_dist = temp.m_dist;
        m_entries[m_numEntries].m_index = index;
    } else {
        m_entries[m_numEntries].m_key = (int32_t)m_numEntries;
        m_entries[m_numEntries].m_index = index;
    }
    ++m_numEntries;
    return true;
}

// Spawn record of a stateless child (BuildStateless's third argument: the parent slot +
// Unk_PartDef::field_48 units).  File-local view; roles INFERRED.  [V 0xc5f527..0xc5f72f]
struct Unk_PartSpawnRec
{
    uint32_t field_00;
    uint32_t field_04;   // +0x04 spawn time, 16.16 frames
    uint16_t field_08;   // +0x08 seed of the evaluation context
    uint16_t field_0a;   // +0x0a seed of the spawned particles (advanced by 0x6255 / 0x3619)
};

// Definition fields read through the Unk_PartSystemDef view (pads of both views).  [V]
static inline const Unk_PartSystemDef* UnkP_SysDef(const Unk_PartDef* p) { return (const Unk_PartSystemDef*)p; }
static inline uint16_t UnkP_DefScriptStart(const Unk_PartDef* p) { return *(const uint16_t*)((const char*)p + 0xa2); }
static inline uint16_t UnkP_DefScriptLength(const Unk_PartDef* p) { return *(const uint16_t*)((const char*)p + 0xa6); }
static inline uint8_t UnkP_DefByte131(const Unk_PartDef* p) { return *((const uint8_t*)p + 0x131); }

// Four particle slots for the script, in one temp allocation.  The slot size (16-byte
// units) follows the definition's optional data.  Kept as in the image: the buffer is
// (units * 4) bytes (32-bit product), smaller than the four slots addressed in it.
// [V 0xc5f73a..0xc5f807]
static inline void UnkP_StatelessSlots(const Unk_PartDef* pDef, Unk_Particle** ppParts)
{
    uint64_t bytes = ((pDef->m_flags >> 14) & 0x40) + (uint64_t)(pDef->field_198 == 5) * 0x40;
    uint64_t extra = (pDef->m_flags & 8) ? (((uint32_t)UnkP_DefByte131(pDef) << 4) + 0x3f) & 0x1ff0 : 0;
    bytes |= (uint16_t)(pDef->field_198 - 3) < 2 ? 0x10 : 0;
    uint64_t units = ((bytes + extra) >> 4) + pDef->field_48;
    char* p = (char*)sub_0c810b0((uint64_t)(uint32_t)(units * 4), 0x10);
    ppParts[0] = (Unk_Particle*)p;
    ppParts[1] = (Unk_Particle*)(p + ((uint64_t)(uint32_t)units << 4));
    ppParts[2] = (Unk_Particle*)(p + ((units & 0x7fffffff) << 5));
    ppParts[3] = (Unk_Particle*)(p + ((uint64_t)(uint32_t)(units * 3) << 4));
}

// New particle header: birth frame, flag word 0x2801, seed (+0x06).
static inline void UnkP_StatelessInit(Unk_Particle* pPart, uint32_t birth, uint32_t seed)
{
    pPart->m_birth = birth;
    pPart->m_flags = 0x2801;
    *(uint16_t*)((char*)pPart + 6) = (uint16_t)seed;
}

// Position (+0x10) += dt x velocity (+0x20).
static inline void UnkP_StatelessAdvance(Unk_Particle* pPart, float dt)
{
    float* pPos = (float*)((char*)pPart + 0x10);
    const float* pVel = (const float*)((char*)pPart + 0x20);
    _mm_storeu_ps(pPos, _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dt), _mm_loadu_ps(pVel)), _mm_loadu_ps(pPos)));
}

// CullJob +0x34 (pad_0034): the time word of the evaluation context and the script's
// last argument.  [V 0xc5f6ec, 0xc5f8f8]
static inline uint32_t UnkP_Job34(const CullJob* p) { return p->pad_0034; }

// @func 0x00c5f4e0
// Stateless child particles of one parent: from the spawn time (record +0x04, 16.16
// frames) up to now, one particle every 19660800 / rate (definition +0x60) units is
// created in temp memory (birth frame, flag word 0x2801, the record's seed advanced by
// 0x6255 / 0x3619), its field node evaluated (sub_0c58b20, then sub_0b7c580 or
// sub_0b7be10 with the parent transform and the job rows at +0x20f0), moved by its age,
// run through the definition's script (RunParticleScript) and, when its culling sphere
// is in view, built as a quad.  With GlobalParams flag 0x08 (m_flags05) four particles
// share one script run (lane mask).  A batch stops at the item limit (vertex and index
// space) or when the flag-15 state of a built particle differs from the batch's (only
// with definition flag bit 7; otherwise any built particle after the first ends it); the
// entries are then sorted and appended (key, state) and written out, until the time is
// used up.  Returns the number of quads built.
// Kept as in the image: the spawn record is not NULL-tested; in the four-lane mode the
// lane seeds are advanced locally and the record seed again per visited lane.
// UNRESOLVED: the stack frame holds 0x80 bytes for the field state (Unk_PartFieldState
// is declared 0x100).
uint32_t CullJob::BuildStateless(const Unk_PartXform* pParent, Unk_Particle* pPart, Unk_Particle* pTrail,
                                 uint32_t key)
{
    if (m_pKeyFlags->field_01 & 0x10)
        m_flags |= 0x1000;
    const Unk_PartSpawnRec* pRec = (const Unk_PartSpawnRec*)pTrail;
    uint32_t seed = pRec->field_0a;
    const Unk_PartFieldNode* pNode = UnkP_SysDef(m_pDef)->field_e8;
    uint32_t frame = m_frame;
    int32_t remaining = (int32_t)((frame << 16) - pRec->field_04);
    uint64_t byVerts = m_vertLimit / (uint32_t)(m_pKeyFlags->field_2c * m_pKeyFlags->field_20);
    uint64_t byIndices = field_2200 / m_pKeyFlags->field_24;
    uint8_t defFlags = (uint8_t)m_pDef->m_flags;
    uint64_t maxItems = byVerts >= byIndices ? (uint32_t)byIndices : byVerts;
    const __m128i lane0 = _mm_cvtsi64_si128(0xffffffff);
    void* pRows = (char*)this + 0x20f0;   // UNRESOLVED: rows inside CullJob::pad_20f0
    uint32_t total = 0;

    do {
        sub_0c4c4d0();
        float rate = UnkP_SysDef(m_pDef)->field_60;
        RECON_ASSERT(9.2233720368547758e18f > rate, "spawnRate < rampIdx", PARTICLE_MAKE_QUAD_FILE,
                     "BuildStateless", 0x84);
        int64_t step = (int64_t)(19660800.0f / rate);
        uint32_t built = 0;
        bool state = false;
        Unk_PartEvalCtxView ctx;
        Unk_PartFieldState fieldState;
        Unk_Particle* parts[4];
        if (!(m_gparams->m_flags05 & 8)) {
            // One particle per script run.
            ScopedTempAllocator scope("", 0, "");
            uint32_t left = (uint32_t)maxItems;
            while (left != 0 && remaining > 0) {
                int32_t whole = remaining >> 16;
                uint32_t birth = frame - whole;
                ctx.m_t0 = (float)(uint64_t)(uint32_t)(birth - pPart->m_birth) / 300.0f;
                ctx.m_t1 = (float)(uint64_t)UnkP_Job34(this) / 300.0f;
                ctx.m_t2 = 0.0f;
                ctx.m_pDef = (Unk_PartSystemDef*)m_pDef;
                ctx.m_pInst = (Unk_ParticleInst*)m_pEmitter;
                ctx.m_seed = pRec->field_08;
                UnkP_StatelessSlots(m_pDef, parts);
                UnkP_StatelessInit(parts[0], birth, seed);
                sub_0c58b20(&fieldState, (Unk_PartEvalCtx*)&ctx);
                if (pNode->m_mode != 0)
                    sub_0b7c580(parts[0], (void*)pNode, &fieldState, &ctx, (void*)pParent, pRows);
                else
                    sub_0b7be10(parts[0], (void*)pNode, &fieldState, &ctx, (void*)pParent, pRows);
                UnkP_StatelessAdvance(parts[0], (float)whole / 300.0f);
                RunParticleScript(parts, UnkP_SysDef(m_pDef)->field_c8 + UnkP_DefScriptStart(m_pDef),
                                  UnkP_DefScriptLength(m_pDef), m_pDef, (Unk_ParticleInst*)m_pEmitter, m_frame,
                                  lane0, UnkP_Job34(this));
                Unk_Vec4 sphere = sub_0c4ced0(this, parts[0]);
                float sph[4];
                _mm_storeu_ps(sph, sphere.m);
                bool visible = sub_0c49560(View()->m_planes, sph);
                bool flag = (int8_t)defFlags < 0 ? (parts[0]->m_flags >> 15) != 0 : false;
                if (built == 0)
                    state = flag;
                if (visible) {
                    if (flag != state)
                        break;
                    BuildOneQuad(parts[0]);
                    left--;
                    built++;
                }
                remaining -= (int32_t)step;
                seed = seed * 0x6255 + 0x3619;
            }
        } else {
            // Four particles per script run.
            ScopedTempAllocator scope("", 0, "");
            int32_t negStep = -(int32_t)step;
            uint32_t left = (uint32_t)maxItems;
            bool go = true;
            while (go && left != 0 && remaining > 0) {
                ctx.m_t1 = (float)(uint64_t)UnkP_Job34(this) / 300.0f;
                ctx.m_t2 = 0.0f;
                ctx.m_pDef = (Unk_PartSystemDef*)m_pDef;
                ctx.m_pInst = (Unk_ParticleInst*)m_pEmitter;
                ctx.m_seed = pRec->field_08;
                UnkP_StatelessSlots(m_pDef, parts);
                union { __m128i v; uint32_t u[4]; } mask;
                mask.v = _mm_setzero_si128();
                int32_t r = remaining;
                uint32_t s = seed;
                for (uint32_t n = 1;; n++) {
                    mask.u[n - 1] = 0xffffffff;
                    int32_t whole = r >> 16;
                    float dt = (float)whole / 300.0f;
                    uint32_t birth = frame - whole;
                    ctx.m_t0 = (float)(uint64_t)(uint32_t)(birth - pPart->m_birth) / 300.0f;
                    UnkP_StatelessInit(parts[n - 1], birth, s);
                    sub_0c58b20(&fieldState, (Unk_PartEvalCtx*)&ctx);
                    if (pNode->m_mode != 0)
                        sub_0b7c580(parts[n - 1], (void*)pNode, &fieldState, &ctx, (void*)pParent, pRows);
                    else
                        sub_0b7be10(parts[n - 1], (void*)pNode, &fieldState, &ctx, (void*)pParent, pRows);
                    UnkP_StatelessAdvance(parts[n - 1], dt);
                    if (n > 3 || (int32_t)(r + negStep) <= 0)
                        break;
                    s = s * 0x6255 + 0x3619;
                    r -= (int32_t)step;
                }
                RunParticleScript(parts, UnkP_SysDef(m_pDef)->field_c8 + UnkP_DefScriptStart(m_pDef),
                                  UnkP_DefScriptLength(m_pDef), m_pDef, (Unk_ParticleInst*)m_pEmitter, m_frame,
                                  mask.v, UnkP_Job34(this));
                bool byFlag = (int8_t)defFlags < 0;
                for (uint32_t k = 1;; k++) {
                    if (mask.u[k - 1] != 0) {
                        Unk_Vec4 sphere = sub_0c4ced0(this, parts[k - 1]);
                        float sph[4];
                        _mm_storeu_ps(sph, sphere.m);
                        bool visible = sub_0c49560(View()->m_planes, sph);
                        bool flag = false;
                        if (byFlag) {
                            flag = (parts[k - 1]->m_flags >> 15) != 0;
                            if (built == 0)
                                state = flag;
                        } else if (built == 0) {
                            state = false;
                        }
                        if (visible) {
                            if (flag != state) {
                                go = false;
                                break;
                            }
                            BuildOneQuad(parts[k - 1]);
                            left--;
                            built++;
                        }
                        remaining -= (int32_t)step;
                        seed = seed * 0x6255 + 0x3619;
                    }
                    if (k > 3 || left == 0 || remaining <= 0)
                        break;
                }
            }
        }
        total += built;
        sub_0c4af40(key, state, false);
        WriteOutput();
    } while (remaining > 0);
    return total;
}

// @func 0x00c5ff80
// Child particles: with the child definition and key flags swapped in, every particle
// of the block (live or not) gets its position / rotation (sub_0c60280); when the child
// definition has an offset (field_80, w != -1) the offset point is sphere-tested against
// the view planes first; then BuildStateless.  Returns the sum of its results (0 when
// the child key flags lack bit 0).
uint32_t CullJob::sub_0c5ff80(Unk_PartBlock* pBlock)
{
    const Unk_PartKeyFlags* pChildKey = field_58;
    if (!(pChildKey->m_flags & 1))
        return 0;
    if (pChildKey->field_01 & 0x10)
        m_flags |= 0x1000;

    uint8_t key = (uint8_t)pBlock->field_16;   // low byte only (movzx byte at 0xc5ffc9)
    uint32_t itemKey = key + (key >= 0xe ? m_pEmitter->field_22 : 0);
    Unk_PartDef* pDef = m_pDef;
    uint32_t numSlots = pBlock->field_0e;
    uint32_t total = 0;
    Unk_PartKeyFlags* pKeyFlags = m_pKeyFlags;
    m_pDef = field_50;
    m_pKeyFlags = field_58;
    Unk_Particle* pParts = (Unk_Particle*)((char*)pBlock + 0x30);
    for (uint32_t i = 0; i < numSlots; i += m_stride) {
        Unk_Particle* pPart = UnkP_At(pParts, i);
        Unk_Particle* pTrail = NULL;
        if (pDef->field_198 == 5)
            pTrail = (Unk_Particle*)((char*)pPart + pDef->field_48 * 16);
        Unk_PartXform x = sub_0c60280(pDef, pPart);
        __m128 ofs = _mm_loadu_ps(field_50->field_80);
        if (ofs[3] != -1.0f) {
            float sphere[4];
            __m128 c = _mm_add_ps(_mm_loadu_ps(x.m_pos), UnkQ_Rotate(_mm_loadu_ps(x.m_rot), ofs));
            _mm_storeu_ps(sphere, _mm_blend_ps(c, ofs, 8));
            if (!sub_0c49560(View()->m_planes, sphere))
                continue;
        }
        total += BuildStateless(&x, pPart, pTrail, itemKey);
    }
    m_pDef = pDef;
    m_pKeyFlags = pKeyFlags;
    return total;
}

// @func 0x00c60280
// Position and rotation of a parent particle: the rotation takes the two direction
// vectors selected by pDef (field_1b8 / field_1ba, negated with bit 1 of the next
// byte) through sub_0c6e230.  Inlined in sub_0c5ff80; the out-of-line copy has no
// callers.
Unk_PartXform CullJob::sub_0c60280(const Unk_PartDef* pDef, Unk_Particle* pPart)
{
    Unk_PartInstTemp temp;
    sub_0c4c510(&temp, pPart);
    Unk_Vec4 a = sub_0c4d7f0(pDef->field_1b8, &temp);
    Unk_Vec4 dir(_mm_mul_ps(_mm_set1_ps((pDef->field_1b9 & 2) ? -1.0f : 1.0f), a.m));
    Unk_Vec4 b = sub_0c4d7f0(pDef->field_1ba, &temp);
    Unk_Vec4 up(_mm_mul_ps(_mm_set1_ps((pDef->field_1bb & 2) ? -1.0f : 1.0f), b.m));
    Unk_Vec4 q = sub_0c6e230(dir, up, pDef->field_1b9 & 1);
    Unk_PartXform x;
    _mm_storeu_ps(x.m_pos, UnkP_Load3(temp.m_pos));
    _mm_storeu_ps(x.m_rot, q.m);
    return x;
}

// @func 0x00c603c0
// Corner positions of the quad (4 vertices) or of an octagon (8, tan 22.5 deg = 0.414)
// or, with definition flag bit 7, of a box extruded along the normal by half the z
// scale (8); the pivot is (field_16c, field_170) in axis units.  With flag bit 17 the
// facing fade (smoothstep of |cos| between field_168 and field_164) goes to field_21b0.
// field_39 gets the reciprocal axis lengths and half z scale as halves; then the normal
// and x axis attributes (sub_0c61d10).
void CullJob::sub_0c603c0(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, char* pVert)
{
    uint64_t flags = m_pDef->m_flags;
    float axisX[4], axisY[4], normal[4], pos[4];
    sub_0c61960(pPart, pTemp, axisX, axisY, normal, pos);
    float scaleZ = pTemp->m_scale[2];
    if (flags & 0x20000) {
        const Unk_PartDef* pDef = m_pDef;
        __m128 d = _mm_sub_ps(_mm_loadu_ps(View()->m_pos), _mm_loadu_ps(pos));
        __m128 n = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        __m128 c = UnkV_Abs(UnkV_Dot3(n, _mm_loadu_ps(normal)));
        __m128 lo = _mm_set1_ps(pDef->field_168);
        __m128 range = _mm_sub_ps(_mm_set1_ps(pDef->field_164), lo);
        if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), range)))
            range = _mm_set1_ps(1.0f);
        __m128 t = _mm_mul_ps(_mm_sub_ps(c, lo), UnkV_RecipNR(range));
        t = _mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), _mm_setzero_ps());
        field_21b0 = _mm_mul_ps(_mm_mul_ps(t, t), _mm_sub_ps(_mm_set1_ps(3.0f), _mm_add_ps(t, t)));
    }

    const Unk_PartDef* pDef = m_pDef;
    __m128 ax = _mm_loadu_ps(axisX);
    float halfZ = scaleZ * 0.5f;
    float px = pDef->field_16c;
    float py = pDef->field_170;
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint32_t vertSize = pKey->field_2c;
    float lenX = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(ax, ax)));
    __m128 ay = _mm_loadu_ps(axisY);
    float lenY = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(ay, ay)));
    char* v0 = pVert;
    char* v1 = v0 + vertSize;
    char* v2 = v1 + vertSize;
    char* v3 = v2 + vertSize;
    if (pKey->field_20 == 4) {
        __m128 o = _mm_loadu_ps(pos);
        uint64_t ofs = pKey->field_30;
        __m128 p0 = _mm_sub_ps(o, _mm_mul_ps(_mm_set1_ps(px), ax));
        __m128 farY = _mm_mul_ps(_mm_set1_ps(2.0f - py), ay);
        __m128 farX = _mm_mul_ps(_mm_set1_ps(2.0f - px), ax);
        __m128 pivY = _mm_mul_ps(_mm_set1_ps(py), ay);
        UnkP_Store3(v0 + ofs, _mm_add_ps(p0, farY));
        UnkP_Store3(v1 + ofs, _mm_sub_ps(p0, pivY));
        __m128 p1 = _mm_add_ps(o, farX);
        UnkP_Store3(v2 + ofs, _mm_sub_ps(p1, pivY));
        UnkP_Store3(v3 + ofs, _mm_add_ps(p1, farY));

        ofs = m_pKeyFlags->field_39;
        if (ofs != 0xff) {
            uint64_t h = (uint64_t)UnkP_FloatToHalf(1.0f / lenX) | ((uint64_t)UnkP_FloatToHalf(1.0f / lenY) << 16) |
                         ((uint64_t)UnkP_FloatToHalf(1.0f / halfZ) << 32);
            *(uint64_t*)(v0 + ofs) = h;
            *(uint64_t*)(v1 + ofs) = h;
            *(uint64_t*)(v2 + ofs) = h;
            *(uint64_t*)(v3 + ofs) = h;
        }
    } else {
        char* v4 = v3 + vertSize;
        char* v5 = v4 + vertSize;
        char* v6 = v5 + vertSize;
        char* v7 = v6 + vertSize;
        __m128 o = _mm_loadu_ps(pos);
        __m128 p0 = _mm_sub_ps(o, _mm_mul_ps(_mm_set1_ps(px), ax));
        __m128 c0, c1, c2, c3, c4, c5, c6, c7;
        if (!(flags & 0x80)) {
            // Octagon: the corners lie at 1 -+ 0.414 of the axes around the centre.
            float my = 1.0f - py;
            float mx = 1.0f - px;
            __m128 yHi = _mm_mul_ps(_mm_set1_ps(my + 0.41421354f), ay);
            __m128 yLo = _mm_mul_ps(_mm_set1_ps(my - 0.41421354f), ay);
            c0 = _mm_add_ps(p0, yHi);
            c1 = _mm_add_ps(p0, yLo);
            __m128 qLo = _mm_add_ps(o, _mm_mul_ps(_mm_set1_ps(mx - 0.41421354f), ax));
            __m128 qHi = _mm_add_ps(o, _mm_mul_ps(_mm_set1_ps(mx + 0.41421354f), ax));
            __m128 pivY = _mm_mul_ps(_mm_set1_ps(py), ay);
            c2 = _mm_sub_ps(qLo, pivY);
            c3 = _mm_sub_ps(qHi, pivY);
            __m128 p2 = _mm_add_ps(o, _mm_mul_ps(_mm_set1_ps(2.0f - px), ax));
            c4 = _mm_add_ps(p2, yLo);
            c5 = _mm_add_ps(p2, yHi);
            __m128 farY = _mm_mul_ps(_mm_set1_ps(2.0f - py), ay);
            c6 = _mm_add_ps(qHi, farY);
            c7 = _mm_add_ps(qLo, farY);
        } else {
            // Box: the quad moved by -+ half the z scale along the normal.
            __m128 n = _mm_mul_ps(_mm_set1_ps(halfZ), _mm_loadu_ps(normal));
            __m128 pivY = _mm_mul_ps(_mm_set1_ps(py), ay);
            __m128 farY = _mm_mul_ps(_mm_set1_ps(2.0f - py), ay);
            __m128 a = _mm_sub_ps(p0, pivY);
            __m128 b = _mm_add_ps(p0, farY);
            __m128 p2 = _mm_add_ps(o, _mm_mul_ps(_mm_set1_ps(2.0f - px), ax));
            c1 = _mm_add_ps(a, n);
            c0 = _mm_add_ps(b, n);
            c4 = _mm_sub_ps(b, n);
            c5 = _mm_sub_ps(a, n);
            __m128 c = _mm_sub_ps(p2, pivY);
            __m128 d = _mm_add_ps(p2, farY);
            c2 = _mm_add_ps(c, n);
            c3 = _mm_add_ps(d, n);
            c6 = _mm_sub_ps(c, n);
            c7 = _mm_sub_ps(d, n);
        }
        uint64_t ofs = pKey->field_30;
        UnkP_Store3(v0 + ofs, c0);
        UnkP_Store3(v1 + ofs, c1);
        UnkP_Store3(v2 + ofs, c2);
        UnkP_Store3(v3 + ofs, c3);
        UnkP_Store3(v4 + ofs, c4);
        UnkP_Store3(v5 + ofs, c5);
        UnkP_Store3(v6 + ofs, c6);
        UnkP_Store3(v7 + ofs, c7);

        ofs = m_pKeyFlags->field_39;
        if (ofs != 0xff) {
            uint64_t h = (uint64_t)UnkP_FloatToHalf(1.0f / lenX) | ((uint64_t)UnkP_FloatToHalf(1.0f / lenY) << 16) |
                         ((uint64_t)UnkP_FloatToHalf(1.0f / halfZ) << 32);
            *(uint64_t*)(v0 + ofs) = h;
            *(uint64_t*)(v1 + ofs) = h;
            *(uint64_t*)(v2 + ofs) = h;
            *(uint64_t*)(v3 + ofs) = h;
            *(uint64_t*)(v4 + ofs) = h;
            *(uint64_t*)(v5 + ofs) = h;
            *(uint64_t*)(v6 + ofs) = h;
            *(uint64_t*)(v7 + ofs) = h;
        }
    }
    sub_0c61d10(pVert, axisX, normal);
}

// Two halves (lo, hi) as one 32-bit word.
static inline uint32_t UnkP_Half2(float lo, float hi)
{
    return UnkP_FloatToHalf(lo) | (UnkP_FloatToHalf(hi) << 16);
}

// @func 0x00c60b90
// Flipbook uv (halves) of the quad: frame floor(field_50) of a grid of field_182 columns
// (low byte) by rows (high byte), counted along the rows from the top (v = 1).  The row
// is floor((frame + 0.5) / columns).  4 vertices: the cell corners in the order of
// sub_0c603c0; 8 vertices: the octagon corners at 0.5 -+ 0.414 / 2 of the cell.
// Note: the vertex count alone selects the layout, so the 8-vertex box of sub_0c603c0
// (definition flag bit 7) gets the octagon uvs too.
void CullJob::sub_0c60b90(Unk_PartQuadTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint64_t ofs = pKey->field_31;
    if (ofs == 0xff)
        return;
    uint32_t vertSize = pKey->field_2c;
    uint16_t grid = m_pDef->field_182;
    char* v0 = pVert;
    char* v1 = v0 + vertSize;
    char* v2 = v1 + vertSize;
    char* v3 = v2 + vertSize;
    float cols = (float)(uint8_t)grid;
    float frame = floorf(pTemp->field_50);
    float rows = (float)(grid >> 8);
    float du = 1.0f / cols;
    float dv = 1.0f / rows;
    float row = floorf((frame + 0.5f) / cols);
    float col = frame - cols * row;
    float v = 1.0f - dv * row;
    float u = du * col;
    if (pKey->field_20 == 4) {
        *(uint32_t*)(v0 + ofs) = UnkP_Half2(u, v);
        *(uint32_t*)(v1 + ofs) = UnkP_Half2(u, v - dv);
        *(uint32_t*)(v2 + ofs) = UnkP_Half2(u + du, v - dv);
        *(uint32_t*)(v3 + ofs) = UnkP_Half2(u + du, v);
        return;
    }
    char* v4 = v3 + vertSize;
    char* v5 = v4 + vertSize;
    char* v6 = v5 + vertSize;
    char* v7 = v6 + vertSize;
    float vMid = v - dv * 0.5f;
    float dvk = dv * 0.41421354f * 0.5f;
    float vHi = dvk + vMid;
    float vLo = vMid - dvk;
    float uMid = du * 0.5f + u;
    float duk = du * 0.41421354f * 0.5f;
    float uLo = uMid - duk;
    float vBot = v - dv;
    float uHi = duk + uMid;
    float uRight = du + u;
    *(uint32_t*)(v0 + ofs) = UnkP_Half2(u, vHi);
    *(uint32_t*)(v1 + ofs) = UnkP_Half2(u, vLo);
    *(uint32_t*)(v2 + ofs) = UnkP_Half2(uLo, vBot);
    *(uint32_t*)(v3 + ofs) = UnkP_Half2(uHi, vBot);
    *(uint32_t*)(v4 + ofs) = UnkP_Half2(uRight, vLo);
    *(uint32_t*)(v5 + ofs) = UnkP_Half2(uRight, vHi);
    *(uint32_t*)(v6 + ofs) = UnkP_Half2(uHi, v);
    *(uint32_t*)(v7 + ofs) = UnkP_Half2(uLo, v);
}

// @func 0x00c61310
// Fixed uv (halves u, v) of the quad (0,1) (0,0) (1,0) (1,1), or of the octagon
// corners at 0.293 / 0.707 (0x34af / 0x39a8).  Inlined in BuildOneQuad.
// UNRESOLVED: the second argument is never read (pTemp by analogy with the others).
void CullJob::sub_0c61310(Unk_PartQuadTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint64_t ofs = pKey->field_31;
    if (ofs == 0xff)
        return;
    uint32_t vertSize = pKey->field_2c;
    char* v0 = pVert;
    char* v1 = v0 + vertSize;
    char* v2 = v1 + vertSize;
    char* v3 = v2 + vertSize;
    if (pKey->field_20 == 4) {
        *(uint32_t*)(v0 + ofs) = 0x3c000000;
        *(uint32_t*)(v1 + ofs) = 0;
        *(uint32_t*)(v2 + ofs) = 0x3c00;
        *(uint32_t*)(v3 + ofs) = 0x3c003c00;
        return;
    }
    char* v4 = v3 + vertSize;
    char* v5 = v4 + vertSize;
    char* v6 = v5 + vertSize;
    char* v7 = v6 + vertSize;
    *(uint32_t*)(v0 + ofs) = 0x39a80000;
    *(uint32_t*)(v1 + ofs) = 0x34af0000;
    *(uint32_t*)(v2 + ofs) = 0x34af;
    *(uint32_t*)(v3 + ofs) = 0x39a8;
    *(uint32_t*)(v4 + ofs) = 0x34af3c00;
    *(uint32_t*)(v5 + ofs) = 0x39a83c00;
    *(uint32_t*)(v6 + ofs) = 0x3c0039a8;
    *(uint32_t*)(v7 + ofs) = 0x3c0034af;
}

// @func 0x00c613a0
// Colour of the quad as 4 halves in every vertex: the particle colour (alpha only when
// field_208c), tinted by the emitter; alpha times the facing fade (flag bit 17), the
// per-particle alpha and the distance fade.
void CullJob::sub_0c613a0(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint64_t ofs = pKey->field_34;
    if (ofs == 0xff)
        return;
    const Unk_PartDef* pDef = m_pDef;
    const Unk_PartEmitter* pEmitter = m_pEmitter;
    uint16_t tint = pEmitter->m_flags & 8;
    uint64_t fade = pDef->m_flags & 0x10000;
    float alpha = (pDef->m_flags & 0x20000) ? field_21b0[0] : 1.0f;
    if (pDef->m_fieldMode == 1 && (pPart->m_flags04 & 2))
        alpha *= pPart->m_data[pDef->m_pLayout->m_scale];
    __m128 color;
    if (field_208c)
        color = _mm_setr_ps(0.0f, 0.0f, 0.0f, pTemp->m_color[3]);
    else
        color = _mm_setr_ps(pTemp->m_color[0], pTemp->m_color[1], pTemp->m_color[2], pTemp->m_color[3]);
    if (tint)
        color = _mm_mul_ps(color, pEmitter->m_color);
    if (fade) {
        float d = pTemp->m_dist;
        alpha *= UnkP_Ramp(d, pDef->m_fadeIn) - UnkP_Ramp(d, pDef->m_fadeOut);
    }
    uint32_t vertSize = pKey->field_2c;
    uint64_t h = (uint64_t)UnkP_FloatToHalf(color[0]) | ((uint64_t)UnkP_FloatToHalf(color[1]) << 16) |
                 ((uint64_t)UnkP_FloatToHalf(color[2]) << 32) |
                 ((uint64_t)UnkP_FloatToHalf(color[3] * alpha) << 48);
    for (uint32_t q = 0; q < m_pKeyFlags->field_20 / 4; ++q) {
        char* v0 = pVert + q * vertSize * 4;
        char* v1 = v0 + vertSize;
        char* v2 = v1 + vertSize;
        char* v3 = v2 + vertSize;
        *(uint64_t*)(v0 + ofs) = h;
        *(uint64_t*)(v1 + ofs) = h;
        *(uint64_t*)(v2 + ofs) = h;
        *(uint64_t*)(v3 + ofs) = h;
    }
}

// @func 0x00c61660
// Copies the optional vertex attributes of the particle into every vertex (groups of
// four), as sub_0c5eaa0 does for ribbon links.
void CullJob::sub_0c61660(Unk_PartQuadTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint32_t vertSize = pKey->field_2c;
    for (uint32_t q = 0; q < m_pKeyFlags->field_20 / 4; ++q) {
        char* v0 = pVert + q * vertSize * 4;
        char* v1 = v0 + vertSize;
        char* v2 = v1 + vertSize;
        char* v3 = v2 + vertSize;
        uint64_t ofs = pKey->field_35;
        if (ofs != 0xff) {
            uint64_t h = (uint64_t)UnkP_FloatToHalf(pTemp->field_64[0]) |
                         ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[1]) << 16) |
                         ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[2]) << 32) |
                         ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[3]) << 48);
            *(uint64_t*)(v0 + ofs) = h;
            *(uint64_t*)(v1 + ofs) = h;
            *(uint64_t*)(v2 + ofs) = h;
            *(uint64_t*)(v3 + ofs) = h;
        }
        ofs = pKey->field_36;
        if (ofs != 0xff) {
            __builtin_memcpy(v0 + ofs, pTemp->field_74, 16);
            __builtin_memcpy(v1 + ofs, pTemp->field_74, 16);
            __builtin_memcpy(v2 + ofs, pTemp->field_74, 16);
            __builtin_memcpy(v3 + ofs, pTemp->field_74, 16);
        }
        ofs = pKey->field_37;
        if (ofs != 0xff) {
            // The 16 bytes at +0x84 (field_84 .. field_90).
            __builtin_memcpy(v0 + ofs, &pTemp->field_84, 16);
            __builtin_memcpy(v1 + ofs, &pTemp->field_84, 16);
            __builtin_memcpy(v2 + ofs, &pTemp->field_84, 16);
            __builtin_memcpy(v3 + ofs, &pTemp->field_84, 16);
        }
        ofs = pKey->field_3a;
        if (ofs != 0xff) {
            __builtin_memcpy(v0 + ofs, pTemp->m_pos, 12);
            __builtin_memcpy(v1 + ofs, pTemp->m_pos, 12);
            __builtin_memcpy(v2 + ofs, pTemp->m_pos, 12);
            __builtin_memcpy(v3 + ofs, pTemp->m_pos, 12);
        }
    }
}

// @func 0x00c61960
// Frame of a quad: half the (x, y) scale (emitter scale with emitter flag bit 3; with a
// minimum / maximum screen size, field_178 / field_17c, clamped through the depth;
// times the per-particle scale) along x and y rotated by the angle, transformed by the
// particle's orientation matrix (sub_0c4d490); the normal is their normalised cross
// product (0 when degenerate) and the position the matrix translation.
// Kept as in the image: *pPos first receives the particle position, then the matrix
// translation.
void CullJob::sub_0c61960(Unk_Particle* pPart, Unk_PartQuadTemp* pTemp, float* pAxisX, float* pAxisY,
                          float* pNormal, float* pPos)
{
    __m128 p = UnkP_Load3(pTemp->m_pos);
    const Unk_PartEmitter* pEmitter = m_pEmitter;
    uint16_t tint = pEmitter->m_flags & 8;   // read before the store (0xc6199d)
    _mm_storeu_ps(pPos, p);
    float sx = pTemp->m_scale[0];
    float sy = pTemp->m_scale[1];
    float angle = pTemp->m_angle;
    if (tint) {
        sx *= pEmitter->m_scale[0];
        sy *= pEmitter->m_scale[1];
    }
    const Unk_PartDef* pDef = m_pDef;
    float minSize = pDef->field_178;
    float maxSize = pDef->field_17c;
    if (minSize != 0.0f || maxSize != 0.0f) {
        float depth = pTemp->m_depth;
        float k = View()->field_f4;
        float r = k / depth;
        float t = r > minSize ? r : minSize;
        float hi = maxSize == 0.0f ? t : maxSize;
        float s = t < maxSize ? t : hi;
        float f = depth * s / k;
        sx *= f;
        sy *= f;
    }
    if (pDef->m_fieldMode == 2 && (pPart->m_flags04 & 2)) {
        float v = pPart->m_data[pDef->m_pLayout->m_scale];
        sx *= v;
        sy *= v;
    }

    Unk_Mat44 m;
    sub_0c4d490(&m, this, pTemp);
    float rad = angle * 0.0174532924f;
    __m128 s = _mm_setr_ps(sinf(rad), sinf(rad), sinf(rad), sinf(rad));
    __m128 c = _mm_setr_ps(cosf(rad), cosf(rad), cosf(rad), cosf(rad));
    const __m128 half = _mm_set1_ps(0.5f);
    // INFERRED: the image takes lanes 2 / 3 of the sine and cosine vectors (all equal).
    _mm_storeu_ps(pAxisX, _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(sx), half), _mm_setr_ps(c[3], s[2], 0.0f, s[3])));
    __m128 ns = _mm_sub_ps(_mm_setzero_ps(), s);
    _mm_storeu_ps(pAxisY, _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(sy), half), _mm_setr_ps(ns[3], c[2], 0.0f, c[3])));
    _mm_storeu_ps(pNormal, _mm_setzero_ps());

    __m128 ax = UnkP_Xform3(m, _mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps(pAxisX), 7));
    _mm_storeu_ps(pAxisX, ax);
    __m128 ay = UnkP_Xform3(m, _mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps(pAxisY), 7));
    _mm_storeu_ps(pAxisY, ay);
    ax = _mm_loadu_ps(pAxisX);
    __m128 t = _mm_sub_ps(_mm_mul_ps(ax, _mm_permute_ps(ay, 9)), _mm_mul_ps(_mm_permute_ps(ax, 9), ay));
    __m128 n = _mm_permute_ps(t, 9);
    _mm_storeu_ps(pNormal, UnkV_NormalizeOr(n, UnkV_Dot3(n, n), _mm_setzero_ps()));
    _mm_storeu_ps(pPos, m.row[3].m);
}

// @func 0x00c61d10
// Normal (3 halves, w 0) at field_32 and the normalised x axis (3 halves, w 1.0) at
// field_33 of every vertex.
// Kept as in the image: the vertex pointer table has 8 entries but the loops run to
// field_20 in steps of 4.
void CullJob::sub_0c61d10(char* pVert, const float* pAxisX, const float* pNormal)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint32_t vertSize = pKey->field_2c;
    uint32_t n = pKey->field_20;
    char* v[8];
    v[0] = pVert;
    v[1] = v[0] + vertSize;
    v[2] = v[1] + vertSize;
    v[3] = v[2] + vertSize;
    if (n > 4) {
        v[4] = v[3] + vertSize;
        v[5] = v[4] + vertSize;
        v[6] = v[5] + vertSize;
        v[7] = v[6] + vertSize;
    }
    uint64_t ofs = pKey->field_32;
    if (ofs != 0xff) {
        __m128 nv = _mm_loadu_ps(pNormal);
        uint64_t h = (uint64_t)UnkP_FloatToHalf(nv[0]) | ((uint64_t)UnkP_FloatToHalf(nv[1]) << 16) |
                     ((uint64_t)UnkP_FloatToHalf(nv[2]) << 32);
        for (uint32_t i = 0; i < n; i += 4) {
            *(uint64_t*)(v[i] + ofs) = h;
            *(uint64_t*)(v[i + 1] + ofs) = h;
            *(uint64_t*)(v[i + 2] + ofs) = h;
            *(uint64_t*)(v[i + 3] + ofs) = h;
        }
    }
    ofs = m_pKeyFlags->field_33;
    if (ofs != 0xff) {
        __m128 a = _mm_loadu_ps(pAxisX);
        a = _mm_mul_ps(a, UnkV_RsqrtNR(UnkV_Dot3(a, a)));
        uint64_t h = (uint64_t)UnkP_FloatToHalf(a[0]) | ((uint64_t)UnkP_FloatToHalf(a[1]) << 16) |
                     ((uint64_t)UnkP_FloatToHalf(a[2]) << 32) | (0x3c00ull << 48);
        for (uint32_t i = 0; i < n; i += 4) {
            *(uint64_t*)(v[i] + ofs) = h;
            *(uint64_t*)(v[i + 1] + ofs) = h;
            *(uint64_t*)(v[i + 2] + ofs) = h;
            *(uint64_t*)(v[i + 3] + ofs) = h;
        }
    }
}
