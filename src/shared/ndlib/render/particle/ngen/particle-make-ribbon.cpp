// shared/src/ndlib/render/particle/ngen/particle-make-ribbon.cpp (TU 1467, 0xc5ca00..0xc5ec91, 15 functions).
// Reconstruction by o55-rpart-3; sub_0c5e0c0 and sub_0c5e6d0 by render-32.  Path from the
// assert strings.
//
// Ribbon (trail) building of the particle cull job: the live particles of a block are
// walked as trails; every link of a trail gets two vertices in the job's ribbon vertex
// buffer (m_pVerts, CullJob::m_pKeyFlags->field_2c bytes each).  The u coordinate is
// the distance along the trail (field_21c0) over the trail length (field_21d0) or a
// fixed scale of the definition, written as half floats with v = 1 and v = 0.
// Optional vertex attributes (4 halves, two float quadruples, the position) are
// copied to both vertices at offsets from the key flags (0xff = none).
//
// The functions use the CullJob object (particle-cull.cpp, TU 1454) as 'this'; that
// they are CullJob members is INFERRED.
//
// The two trail walkers sub_0c5cd80 (0xc5cd80, trail history of one particle, three
// rotating temp records) and sub_0c5d9d0 (0xc5d9d0, a trail of particles) added by
// render-50.  All 15 functions of the TU are reconstructed.
//
// Not reconstructed: none.
//
// Names with image evidence: BuildTrails, BuildOneRibbonLink (assert __FUNCTION__),
// 'lifespan' and 'kPartIndexInstance' (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_*
#include "unk/particle-ngen.h" // CullJob, particle / key-flag views

#define PARTICLE_MAKE_RIBBON_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-make-ribbon.cpp"

// From the assert '(index >> 2) < kPartIndexInstance': the image compares index < 0xffc.
// The same value is the mesh / instance item index of the sorted items (0x3ff).
enum { kPartIndexInstance = 0x3ff };

// @func 0x00c5ca00 sym=_ZL11sub_0c5ca00PcmPKcz
// @func 0x00c5cac0 sym=_ZL11sub_0c5cac0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c5ca00, sub_0c5cac0)

// Float to half without rounding: exponents below 2^-15 (exponent byte & 0xf0 < 0x70)
// give 0, otherwise sign, rebiased exponent (5 bits, wrapped) and the top 10 mantissa
// bits.  Inlined four times in the image (0xc5d64b, 0xc5e66d, 0xc5ead4...).
static inline uint32_t UnkP_FloatToHalf(float f)
{
    union { float f; uint32_t u; } bits;
    bits.f = f;
    uint32_t e = bits.u >> 23;
    if ((e & 0xf0) < 0x70)
        return 0;
    return ((bits.u >> 13) & 0x3ff) | ((bits.u >> 16) & 0x8000) | (((e << 10) + 0x4000) & 0x7c00);
}

// Two splatted constants of the trail walkers (sub_0c5cd80, sub_0c5d9d0), set by the
// TU's static initialiser: the minimum link length (0.002) and the minimum squared
// length of the direction sum (1e-6).  The image addresses them rip-relative (internal).
__m128 g_1aa2df0;
__m128 g_1aa2e00;

// Particle position to world space: m_xform rows (x * r0 + y * r1, then z * r2 + that,
// plus r3).  [V 0xc5da81..0xc5dab7]
static inline __m128 UnkP_ToWorld(const CullJob* pJob, const float* p)
{
    __m128 v = _mm_loadu_ps(p);
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), pJob->m_xform[0]), _mm_mul_ps(UnkV_Splat1(v), pJob->m_xform[1]));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), pJob->m_xform[2]), r);
    return _mm_add_ps(r, pJob->m_xform[3]);
}

// Trail position to world space: the rows field_2170 / 2180 / 2190 and the translation at
// +0x21a0 (inside CullJob::pad_21a0).  [V 0xc5cf18..0xc5cf4d]
static inline __m128 UnkP_TrailToWorld(const CullJob* pJob, const float* p)
{
    __m128 v = _mm_loadu_ps(p);
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), pJob->field_2170), _mm_mul_ps(UnkV_Splat1(v), pJob->field_2180));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), pJob->field_2190), r);
    return _mm_add_ps(r, *(const __m128*)((const char*)pJob + 0x21a0));
}

// Trail data of a particle (NULL without definition flag bit 3), as in BuildTrails.
static inline Unk_PartTrail* UnkP_TrailOf(const Unk_PartDef* pDef, Unk_Particle* pPart)
{
    if (!(pDef->m_flags & 8))
        return NULL;
    uint64_t ofs = ((pDef->m_flags >> 14) & 0x40) + (pDef->field_198 == 5 ? 0x40 : 0);
    return (Unk_PartTrail*)((char*)pPart + ((ofs >> 4) + pDef->field_48) * 16);
}

static inline void UnkP_SetXyz(float* pDst, __m128 v)
{
    pDst[0] = v[0];
    pDst[1] = v[1];
    pDst[2] = v[2];
}

// @func 0x00c5cbe0
// Builds the trail of every live particle of the block (sub_0c5cd80) until 'count'
// particles are done.  Returns the number of trails sub_0c5cd80 reported as built.
// Kept as in the image: the slot index is not reset between rounds, so when fewer than
// 'count' particles are alive the outer loop calls sub_0c4c4d0 forever; the trail
// data pointer is NULL (and read) when the definition has no trail data (flag bit 3);
// the 'lifespan' field is only asserted.
uint32_t CullJob::BuildTrails(Unk_PartBlock* pBlock, uint32_t count)
{
    if (m_pKeyFlags->field_01 & 0x10)
        m_flags |= 0x1000;

    uint32_t total = 0;
    if (count == 0)
        return total;
    uint32_t numSlots = pBlock->field_0e;
    Unk_Particle* pParts = (Unk_Particle*)((char*)pBlock + 0x30);
    uint32_t i = 0;
    do {
        sub_0c4c4d0();
        for (; i < numSlots; i += m_stride) {
            Unk_Particle* pPart = UnkP_At(pParts, i);
            if (!(pPart->m_flags05 & 0x40))
                continue;
            const Unk_PartDef* pDef = m_pDef;
            Unk_Particle* pTrail = NULL;
            if (pDef->m_flags & 8) {
                uint64_t ofs = ((pDef->m_flags >> 14) & 0x40) + (pDef->field_198 == 5 ? 0x40 : 0);
                pTrail = (Unk_Particle*)((char*)pPart + ((ofs >> 4) + pDef->field_48) * 16);
            }
            float* lifespan = UnkP_Field(pPart, pDef->m_pLayout->m_lifespan);
            RECON_ASSERT(lifespan, "lifespan", PARTICLE_MAKE_RIBBON_FILE, "BuildTrails", 0x3e);
            field_21c0 = _mm_setzero_ps();
            field_21d0 = _mm_broadcast_ss(&pTrail->m_data[0]);
            total += sub_0c5cd80(pBlock->field_16, pPart);
            --count;
        }
    } while (count != 0);
    return total;
}

// @func 0x00c5cd80
// Builds the ribbon of one trail-history particle (BuildTrails): the ring of Unk_PartTrail
// positions (rows field_2170.. to world) is walked from the head back to the tail.  Three
// temp records rotate: the next position goes into one, the link direction (mean of the
// incoming and outgoing directions, the outgoing one alone when the sum is shorter than
// 1e-3 or the incoming one is 0; the outgoing falls back to minus the incoming) into the
// candidate, which is built as a link with a cull entry once it lies 0.002 (g_1aa2df0)
// beyond the previous link; otherwise the candidate is overwritten with the previous
// record.  After every maxLinks links (vertex and index space of the job) and at the
// tail, one more link is built without an entry from a record extrapolated by the last
// step, and the entries are sorted, appended (key 'key' + the emitter's field_22 from 0xe
// on) and written out.  Returns whether any entry was written (the sum of m_numEntries).
// Kept as in the image: only the low byte of 'key' is used; the trail pointer is not
// tested; the extrapolated position goes into the copy, the closing link is built from
// the record it was copied from; the 'no links left' test on a skipped candidate can
// never be true there.
bool CullJob::sub_0c5cd80(uint16_t key, Unk_Particle* pPart)
{
    uint8_t key8 = (uint8_t)key;
    uint32_t total = 0;
    uint64_t byVerts = m_vertLimit / (uint32_t)(m_pKeyFlags->field_2c * 4);
    uint64_t byIndices = field_2200 >> 2;
    uint32_t maxLinks = byVerts < byIndices ? (uint32_t)byVerts : (uint32_t)byIndices;
    uint32_t sortKey = key8 < 0xe ? 0 : m_pEmitter->field_22;
    Unk_PartTrail* pTrail = UnkP_TrailOf(m_pDef, pPart);
    sortKey += key8;

    Unk_PartQuadTemp tempA, tempB, tempC;
    sub_0c4c810(&tempA, pPart);
    tempB = tempA;
    tempC = tempA;
    uint32_t head = pTrail->m_head;
    pTrail->field_1c = head;
    __m128 world = UnkP_TrailToWorld(this, pTrail->m_points[head]);
    UnkP_SetXyz(tempB.m_pos, world);
    UnkP_SetXyz(tempC.m_pos, world);
    UnkP_SetXyz(tempA.m_pos, world);
    const __m128 zero = _mm_setzero_ps();
    UnkP_SetXyz(tempB.field_10, zero);
    UnkP_SetXyz(tempC.field_10, zero);
    UnkP_SetXyz(tempA.field_10, zero);
    __m128 posCur = world;
    __m128 posPrev = world;
    bool noLinks = maxLinks == 0;
    bool done = false;
    Unk_PartQuadTemp* pX = &tempB;
    Unk_PartQuadTemp* pY = &tempA;
    Unk_PartQuadTemp* pZ = &tempC;

    do {
        sub_0c4c4d0();
        __m128 pos = posCur;
        Unk_PartQuadTemp* pOut;
        Unk_PartQuadTemp* pLink;
        if (maxLinks == 0) {
            pOut = pX;
            pLink = pZ;
        } else {
            uint32_t left = maxLinks;
            __m128 posLink = pos;
            bool none = noLinks;
            Unk_PartQuadTemp* t0 = pZ;
            Unk_PartQuadTemp* t1 = pX;
            Unk_PartQuadTemp* t2 = pY;
            for (;;) {
                Unk_PartQuadTemp* r = t0;
                t0 = t1;
                t1 = t2;
                t2 = r;
                if (done) {
                    pOut = t0;
                    pos = posLink;
                    pY = t1;
                    pLink = t2;
                    break;
                }
                if (pTrail->field_1c == pTrail->m_tail) {
                    done = true;
                    continue;
                }
                uint32_t n = pTrail->m_capacity;
                uint32_t i = (pTrail->field_1c + n - 1) % n;
                pTrail->field_1c = i;
                pos = UnkP_TrailToWorld(this, pTrail->m_points[i]);
                __m128 e0 = _mm_sub_ps(posLink, posPrev);
                UnkP_SetXyz(t1->m_pos, pos);
                __m128 dirIn = UnkV_NormalizeOr(e0, UnkV_Dot3(e0, e0), zero);
                __m128 e1 = _mm_sub_ps(pos, posLink);
                __m128 len2 = UnkV_Dot3(e1, e1);
                __m128 dir = UnkV_NormalizeOr(e1, len2, _mm_sub_ps(zero, dirIn));
                if ((_mm_movemask_ps(_mm_cmpeq_ps(dirIn, zero)) & 7) != 7) {
                    __m128 s = _mm_add_ps(dirIn, dir);
                    __m128 l2 = UnkV_Dot3(s, s);
                    if (!UnkV_AllTrue(_mm_cmplt_ps(l2, g_1aa2e00)))
                        dir = UnkV_NormalizeOr(s, l2, dir);
                }
                __m128 dist = UnkV_SafeSqrt(len2);
                UnkP_SetXyz(t0->field_10, dir);
                if (!UnkV_AllTrue(_mm_cmplt_ps(g_1aa2df0, dist))) {
                    // Too close to the previous link: drop the candidate.
                    *t0 = *t2;
                    posLink = pos;
                    if (!none)
                        continue;
                    pOut = t1;
                    pY = t2;
                    pLink = t0;
                    break;
                }
                BuildOneRibbonLink(pPart, t0, true);
                posCur = pos;
                field_21c0 = _mm_add_ps(dist, field_21c0);
                left--;
                posPrev = posLink;
                none = left == 0;
                if (left != 0) {
                    posLink = pos;
                    continue;
                }
                pOut = t1;
                pY = t2;
                pLink = t0;
                break;
            }
        }

        // Closing link, extrapolated by the last step.
        __m128 d = _mm_sub_ps(pos, posPrev);
        posCur = pos;
        *pOut = *pLink;
        UnkP_SetXyz(pOut->m_pos, _mm_add_ps(pos, d));
        UnkP_SetXyz(pLink->field_10, UnkV_NormalizeOr(d, UnkV_Dot3(d, d), d));
        BuildOneRibbonLink(pPart, pLink, false);
        sub_0c4af40(sortKey, false, field_208d);
        WriteOutput();
        total += m_numEntries;
        pX = pOut;
        pZ = pLink;
    } while (!done);
    return total != 0;
}

// @func 0x00c5d500
// Takes two vertices from the ribbon vertex buffer and fills them for one link;
// with addEntry, also adds a cull entry (sort key and the vertex index).  Returns false
// when the buffer is full.  The index is asserted before the buffer test.
bool CullJob::BuildOneRibbonLink(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, bool addEntry)
{
    uint32_t vertSize = m_pKeyFlags->field_2c;
    uint64_t pos = m_vertPos;
    uint32_t index = (uint32_t)(pos / vertSize);
    char* pVert = NULL;
    uint64_t next = pos + (uint32_t)(vertSize * 2);
    if (next <= m_vertLimit) {
        pVert = m_pVerts + pos;
        m_vertPos = next;
    }
    RECON_ASSERT((index >> 2) < kPartIndexInstance, "(index >> 2) < kPartIndexInstance",
                 PARTICLE_MAKE_RIBBON_FILE, "BuildOneRibbonLink", 0x18c);
    if (pVert == NULL)
        return false;

    sub_0c5e0c0(pPart, pTemp, pVert);
    sub_0c5e5d0(pTemp, pVert);
    sub_0c5e6d0(pPart, pTemp, pVert);
    sub_0c5eaa0(pTemp, pVert);
    if (!addEntry)
        return true;

    uint8_t mode = m_sortMode;
    bool invert = mode == 3 || mode == 6;
    if (mode == 2 || mode == 3) {
        m_entries[m_numEntries].m_key = pTemp->m_key ^ -(int32_t)invert;
        m_entries[m_numEntries].m_index = index;
    } else if (mode == 1 || mode == 4) {
        m_entries[m_numEntries].m_dist = pTemp->m_dist;
        m_entries[m_numEntries].m_index = index;
    } else {
        m_entries[m_numEntries].m_key = (int32_t)m_numEntries;
        m_entries[m_numEntries].m_index = index;
    }
    ++m_numEntries;
    return true;
}

// @func 0x00c5d780
// Splits the block's particles into trails (sub_0c5d900 measures one and returns its
// length) and builds each (sub_0c5d9d0).  Returns the sum of sub_0c5d9d0's results.
uint32_t CullJob::sub_0c5d780(Unk_PartBlock* pBlock)
{
    if (m_pKeyFlags->field_01 & 0x10)
        m_flags |= 0x1000;

    uint32_t total = 0;
    uint32_t numSlots = pBlock->field_0e;
    Unk_Particle* pParts = (Unk_Particle*)((char*)pBlock + 0x30);
    for (uint32_t i = 0; i < numSlots;) {
        Unk_Particle* pFirst = UnkP_At(pParts, i);
        uint32_t n;
        field_21d0 = sub_0c5d900(pFirst, numSlots - i, &n).m;
        total += sub_0c5d9d0(pBlock->field_16, pFirst, n);
        i += n;
    }
    return total;
}

// @func 0x00c5d900
// Length of the trail starting at pParts: sum of the distances between consecutive
// particles (stride m_stride) up to the first one with flag bit 9 (m_flags05 bit 1)
// or the end.  *pEnd = slots covered.
Unk_Vec4 CullJob::sub_0c5d900(Unk_Particle* pParts, uint32_t numSlots, uint32_t* pEnd)
{
    Unk_Vec4 len(_mm_setzero_ps());
    uint32_t stride = m_stride;
    uint32_t i = stride;
    if (i < numSlots) {
        __m128 prev = _mm_loadu_ps(pParts->m_data);
        do {
            Unk_Particle* pPart = UnkP_At(pParts, i);
            if (pPart->m_flags05 & 2)
                break;
            __m128 p = _mm_loadu_ps(pPart->m_data);
            i += stride;
            __m128 d = _mm_sub_ps(p, prev);
            // Q14: swapped-pair sum order [V 0xc5d970]
            len.m = _mm_add_ps(len.m, UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
            prev = p;
        } while (i < numSlots);
    }
    *pEnd = i;
    return len;
}

// Unk_PartDef +0x130 (inside its pad_0e8): 3 makes the ribbon run along the x axis of
// sub_0c61960's frame, anything else along the y axis.  [V] 0xc5e10c
static inline uint8_t UnkP_DefRibbonAxis(const Unk_PartDef* pDef)
{
    return *((const uint8_t*)pDef + 0x130);
}

// Halves of lanes 0..2 of v (the w half from 'w').
static inline uint64_t UnkP_Halves3(__m128 v, uint64_t w)
{
    return (uint64_t)UnkP_FloatToHalf(v[0]) | ((uint64_t)UnkP_FloatToHalf(v[1]) << 16) |
           (((uint64_t)UnkP_FloatToHalf(v[2]) << 32) | w);
}

// @func 0x00c5d9d0
// Builds the ribbon of one trail of 'count' slots starting at pParts (sub_0c5d780).  The
// links are cut 0.002 apart (g_1aa2df0): from the current particle, the following ones
// are skipped until one lies at least that far (world space, m_xform); the link
// direction is the mean of the incoming and outgoing directions (the outgoing one alone
// when the sum is shorter than 1e-3 or the incoming one is 0).  When the trail runs out
// below the distance, a last link is extrapolated with the previous direction and the
// walk ends.  A link is built (BuildOneRibbonLink) once the trail has been alive (bit 14
// of the flag word of the current or the next particle); it adds a cull entry unless it
// is the last link.  Every maxLinks links (vertex and index space of the job) and at the
// end, the entries are sorted and appended (sub_0c4af40, key 'key' + the emitter's
// field_22 from 0xe on) and written out.  Returns the total of m_numEntries after each
// write.  A trail of a single particle builds nothing.
// Kept as in the image: only the low byte of 'key' is used; maxLinks is truncated to 32
// bits; the link of the extrapolated end uses the temp fields of the last particle.
uint32_t CullJob::sub_0c5d9d0(uint16_t key, Unk_Particle* pParts, uint32_t count)
{
    uint8_t key8 = (uint8_t)key;
    uint32_t total = 0;
    uint64_t byVerts = m_vertLimit / (uint32_t)(m_pKeyFlags->field_2c * 2);
    uint64_t byIndices = field_2200 / m_pKeyFlags->field_24;
    uint32_t maxLinks = byVerts >= byIndices ? (uint32_t)byIndices : (uint32_t)byVerts;
    uint32_t extra = key8 < 0xe ? 0 : m_pEmitter->field_22;
    uint32_t slot = m_stride;
    if (count / m_stride == 1)
        return total;

    uint32_t sortKey = extra + key8;
    bool alive = (pParts->m_flags >> 14) & 1;
    __m128 cur = UnkP_ToWorld(this, pParts->m_data);
    Unk_PartInstTemp temp;
    sub_0c4c810(&temp, pParts);
    field_21c0 = _mm_setzero_ps();
    __m128 lastDir = _mm_setzero_ps();
    __m128 prev = cur;
    Unk_Particle* pCur = pParts;
    bool linked = false;   // a link has been built for the live part of the trail
    bool done = false;
    const __m128 zero = _mm_setzero_ps();

    do {
        sub_0c4c4d0();
        bool aliveNext = alive;
        if (maxLinks != 0 && !done) {
            uint32_t left = maxLinks;
            for (;;) {
                const __m128 minDist = g_1aa2df0;
                __m128 older = prev;
                prev = cur;
                __m128 dist = _mm_setzero_ps();
                Unk_Particle* pNext = NULL;
                aliveNext = alive;
                while (slot < count) {
                    if (!UnkV_AllTrue(_mm_cmplt_ps(dist, minDist)))
                        break;
                    pNext = UnkP_At(pParts, slot);
                    slot += m_stride;
                    aliveNext = (pNext->m_flags >> 14) & 1;
                    cur = UnkP_ToWorld(this, pNext->m_data);
                    __m128 d = _mm_sub_ps(cur, prev);
                    dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
                }

                __m128 dir;
                if (UnkV_AllTrue(_mm_cmplt_ps(dist, minDist))) {
                    // Out of particles: extrapolate one link and stop.
                    dir = lastDir;
                    done = true;
                    cur = _mm_add_ps(prev, lastDir);
                } else {
                    __m128 e0 = _mm_sub_ps(prev, older);
                    __m128 dirIn = UnkV_NormalizeOr(e0, UnkV_Dot3(e0, e0), zero);
                    __m128 e1 = _mm_sub_ps(cur, prev);
                    dir = UnkV_NormalizeOr(e1, UnkV_Dot3(e1, e1), dirIn);
                    if ((_mm_movemask_ps(_mm_cmpeq_ps(dirIn, zero)) & 7) != 7) {
                        __m128 s = _mm_add_ps(dirIn, dir);
                        __m128 len2 = UnkV_Dot3(s, s);
                        if (!UnkV_AllTrue(_mm_cmplt_ps(len2, g_1aa2e00)))
                            dir = UnkV_NormalizeOr(s, len2, dir);
                    }
                }

                bool linkAlive = (alive | aliveNext) & 1;
                temp.field_10[0] = dir[0];
                temp.field_10[1] = dir[1];
                temp.field_10[2] = dir[2];
                if (!linked && !linkAlive) {
                    lastDir = dir;
                } else {
                    linked = linkAlive;
                    bool last = left == 1 ? true : done;
                    BuildOneRibbonLink(pCur, &temp, linkAlive && !last);
                    lastDir = dir;
                    left--;
                    done = last;
                }
                field_21c0 = _mm_add_ps(dist, field_21c0);

                Unk_Particle* pNew = NULL;
                if (pNext != NULL) {
                    if (!(pNext->m_flags05 & 4)) {
                        sub_0c4c810(&temp, pNext);
                    } else {
                        temp.m_pos[0] = cur[0];
                        temp.m_pos[1] = cur[1];
                        temp.m_pos[2] = cur[2];
                    }
                    pNew = pNext;
                }
                pCur = pNew;
                if (left == 0)
                    break;
                alive = aliveNext;
                if (done)
                    break;
            }
        }
        sub_0c4af40(sortKey, false, field_208d);
        WriteOutput();
        total += m_numEntries;
        alive = aliveNext;
    } while (!done);
    return total;
}

// @func 0x00c5e0c0
// Geometry of a link: the frame of sub_0c61960 (its quad-temp argument is this 0x98-byte
// Unk_PartInstTemp), the ribbon direction (x axis with definition byte +0x130 == 3,
// else y axis) and the side vector normalize(field_10 x direction) (0, 1, 0 when too
// short).  With flag bit 17 the facing fade (smoothstep of |side . to-camera| between
// field_168 and field_164) goes to field_21b0.  The two vertex positions are
// pos + dir * (2 - field_16c) and pos - dir * field_16c (also kept at +0x2310 / +0x2320
// when GlobalParams flag 8 is set); field_32 gets the side vector and field_33 the
// normalized direction (w = 1) as halves, in both vertices.
// Kept as in the image: sub_0c61960 reads +0x98 of the temp, past the 0x98 bytes.
void CullJob::sub_0c5e0c0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert)
{
    uint64_t facing = m_pDef->m_flags & 0x20000;
    float axisX[4], axisY[4], normal[4], pos[4];
    sub_0c61960(pPart, (Unk_PartQuadTemp*)pTemp, axisX, axisY, normal, pos);
    const Unk_PartDef* pDef = m_pDef;
    const float* pAxis = axisX;
    if (UnkP_DefRibbonAxis(pDef) != 3)
        pAxis = axisY;
    __m128 v = _mm_setr_ps(pTemp->field_10[0], pTemp->field_10[1], pTemp->field_10[2], pTemp->field_10[1]);
    __m128 dir = _mm_loadu_ps(pAxis);
    float pivot = pDef->field_16c;
    __m128 c = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(_mm_permute_ps(dir, 9), v), _mm_mul_ps(dir, _mm_permute_ps(v, 9))),
                              9);
    __m128 side = UnkV_NormalizeOr(c, UnkV_Dot3(c, c), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    _mm_storeu_ps(normal, side);
    __m128 p = _mm_loadu_ps(pos);
    if (facing) {
        __m128 d = _mm_sub_ps(*m_pCamPos, p);
        __m128 n = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        __m128 cosv = UnkV_Abs(UnkV_Dot3(side, n));
        __m128 lo = _mm_set1_ps(pDef->field_168);
        __m128 range = _mm_sub_ps(_mm_set1_ps(pDef->field_164), lo);
        if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), range)))
            range = _mm_set1_ps(1.0f);
        __m128 t = _mm_mul_ps(_mm_sub_ps(cosv, lo), UnkV_RecipNR(range));
        t = _mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), _mm_setzero_ps());
        field_21b0 = _mm_mul_ps(_mm_mul_ps(t, t), _mm_sub_ps(_mm_set1_ps(3.0f), _mm_add_ps(t, t)));
    }

    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    char* pVert2 = pVert + pKey->field_2c;
    __m128 v0 = _mm_add_ps(_mm_mul_ps(dir, _mm_set1_ps(2.0f - pivot)), p);
    __m128 v1 = _mm_sub_ps(p, _mm_mul_ps(dir, _mm_set1_ps(pivot)));
    if (m_gparams->m_flags04 & 8) {
        // INFERRED: +0x2310 / +0x2320 are inside CullJob::pad_230f.
        _mm_storeu_ps((float*)((char*)this + 0x2310), v0);
        _mm_storeu_ps((float*)((char*)this + 0x2320), v1);
    }
    uint64_t ofs = pKey->field_30;
    float* f0 = (float*)(pVert + ofs);
    f0[0] = v0[0];
    f0[1] = v0[1];
    f0[2] = v0[2];
    float* f1 = (float*)(pVert2 + ofs);
    f1[0] = v1[0];
    f1[1] = v1[1];
    f1[2] = v1[2];

    pKey = m_pKeyFlags;
    ofs = pKey->field_32;
    if (ofs != 0xff) {
        uint64_t h = UnkP_Halves3(side, 0);
        *(uint64_t*)(pVert + ofs) = h;
        *(uint64_t*)(pVert2 + ofs) = h;
        pKey = m_pKeyFlags;
    }
    ofs = pKey->field_33;
    if (ofs != 0xff) {
        __m128 dn = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
        uint64_t h = UnkP_Halves3(dn, 0x3c00000000000000ull);
        *(uint64_t*)(pVert + ofs) = h;
        *(uint64_t*)(pVert2 + ofs) = h;
    }
}

// @func 0x00c5e5d0
// u coordinate of a link: (distance along the trail, or length minus it with
// definition flag bit 27) times 1 / field_138 (1 / trail length when 0), as the halves
// (1, u) in the first vertex and (0, u) in the second.
// UNRESOLVED: the second argument is never read (pTemp by analogy with sub_0c5eaa0).
void CullJob::sub_0c5e5d0(Unk_PartInstTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint64_t ofs = pKey->field_31;
    if (ofs == 0xff)
        return;
    const Unk_PartDef* pDef = m_pDef;
    __m128 len = field_21d0;
    __m128 scale;
    if (pDef->field_138 != 0.0f)
        scale = UnkV_RecipNR(_mm_set1_ps(pDef->field_138));
    else
        scale = UnkV_RecipNR(len);
    __m128 dist = field_21c0;
    if (pDef->m_flags & 0x8000000)
        dist = _mm_sub_ps(len, dist);
    float u = _mm_cvtss_f32(_mm_mul_ps(scale, dist));
    uint32_t h = UnkP_FloatToHalf(u) << 16;
    *(uint32_t*)(pVert + ofs) = h + 0x3c00;
    *(uint32_t*)(pVert + pKey->field_2c + ofs) = h;
}

// Linear ramp of d over [r[0], r[1]], clamped to [0, 1], then t + (1 - t) * 0 (the
// multiply by 0 is in the image), as in particle-make-quad.cpp.
static inline float UnkP_Ramp(float d, const float* r)
{
    float t = (d - r[0]) / (r[1] - r[0]);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return t + (1.0f - t) * 0.0f;
}

// Clamped to [0, 1], then t * 0 + (1 - t) (the multiply by 0 is in the image).
static inline float UnkP_InvRamp(float t)
{
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return t * 0.0f + (1.0f - t);
}

// Unk_PartDef +0x13c (inside its pad_13c): ribbon end-fade length, -1 = none.  [V] 0xc5e6fd
static inline float UnkP_DefRibbonFade(const Unk_PartDef* pDef)
{
    return *(const float*)((const char*)pDef + 0x13c);
}

// @func 0x00c5e6d0
// Colour of a link as 4 halves in both vertices: the particle colour (alpha only when
// field_208c), tinted by the emitter.  The alpha factor is the per-particle alpha, times
// the distance fade (flag bit 16), times the smaller of the two trail-end fades over
// +0x13c (unless -1), times the facing fade (flag bit 17); only its w lane is used.
void CullJob::sub_0c5e6d0(Unk_Particle* pPart, Unk_PartInstTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    uint64_t ofs = pKey->field_34;
    if (ofs == 0xff)
        return;
    const Unk_PartDef* pDef = m_pDef;
    const Unk_PartEmitter* pEmitter = m_pEmitter;
    uint64_t flags = pDef->m_flags;
    float endFade = UnkP_DefRibbonFade(pDef);
    uint16_t tint = pEmitter->m_flags & 8;
    uint64_t facing = flags & 0x20000;
    uint64_t fade = flags & 0x10000;
    bool perPart = pDef->m_fieldMode == 1 ? (pPart->m_flags04 & 2) >> 1 : false;
    uint32_t vertSize = pKey->field_2c;

    __m128 color;
    if (field_208c)
        color = _mm_setr_ps(0.0f, 0.0f, 0.0f, pTemp->m_color[3]);
    else
        color = _mm_setr_ps(pTemp->m_color[0], pTemp->m_color[1], pTemp->m_color[2], pTemp->m_color[3]);
    if (tint)
        color = _mm_mul_ps(color, pEmitter->m_color);

    __m128 alpha;
    if (perPart)
        alpha = _mm_set1_ps(pPart->m_data[pDef->m_pLayout->m_scale]);
    else
        alpha = _mm_set1_ps(1.0f);
    if (fade) {
        __m128 d = _mm_sub_ps(*m_pCamPos, _mm_setr_ps(pTemp->m_pos[0], pTemp->m_pos[1], pTemp->m_pos[2],
                                                       pTemp->m_pos[1]));
        float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        alpha = _mm_mul_ps(alpha, _mm_set1_ps(UnkP_Ramp(dist, pDef->m_fadeIn) - UnkP_Ramp(dist, pDef->m_fadeOut)));
    }
    if (endFade != -1.0f) {
        float len = field_21d0[0];
        float pos = field_21c0[0];
        float start = len - endFade;
        __m128 a = _mm_set1_ps(UnkP_InvRamp((pos - start) / (len - start)));
        __m128 b = _mm_set1_ps(UnkP_InvRamp((pos - endFade) / (0.0f - endFade)));
        __m128 f = a;
        if (!UnkV_AllTrue(_mm_cmplt_ps(a, b)))
            f = b;
        alpha = _mm_mul_ps(alpha, f);
    }
    if (facing)
        alpha = _mm_mul_ps(alpha, field_21b0);
    // (1, 1, 1, alpha.w) through two unpacks of constants.
    __m128 t = _mm_unpackhi_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), alpha);
    color = _mm_mul_ps(color, _mm_unpackhi_ps(_mm_setr_ps(0.0f, 0.0f, 1.0f, 1.0f), t));

    uint64_t h = (uint64_t)UnkP_FloatToHalf(color[0]) | ((uint64_t)UnkP_FloatToHalf(color[1]) << 16) |
                 ((uint64_t)UnkP_FloatToHalf(color[2]) << 32) | ((uint64_t)UnkP_FloatToHalf(color[3]) << 48);
    *(uint64_t*)(pVert + ofs) = h;
    *(uint64_t*)(pVert + vertSize + ofs) = h;
}

// @func 0x00c5eaa0
// Copies the optional vertex attributes of a link into both of its vertices.
void CullJob::sub_0c5eaa0(Unk_PartInstTemp* pTemp, char* pVert)
{
    const Unk_PartKeyFlags* pKey = m_pKeyFlags;
    char* pVert2 = pVert + pKey->field_2c;
    uint64_t ofs = pKey->field_35;
    if (ofs != 0xff) {
        uint64_t h = (uint64_t)UnkP_FloatToHalf(pTemp->field_64[0]) |
                     ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[1]) << 16) |
                     ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[2]) << 32) |
                     ((uint64_t)UnkP_FloatToHalf(pTemp->field_64[3]) << 48);
        *(uint64_t*)(pVert + ofs) = h;
        *(uint64_t*)(pVert2 + ofs) = h;
    }
    ofs = pKey->field_36;
    if (ofs != 0xff) {
        __builtin_memcpy(pVert + ofs, pTemp->field_74, 16);
        __builtin_memcpy(pVert2 + ofs, pTemp->field_74, 16);
    }
    ofs = pKey->field_37;
    if (ofs != 0xff) {
        // The 16 bytes at +0x84 (field_84 .. field_90).
        __builtin_memcpy(pVert + ofs, &pTemp->field_84, 16);
        __builtin_memcpy(pVert2 + ofs, &pTemp->field_84, 16);
    }
    ofs = pKey->field_3a;
    if (ofs != 0xff) {
        __builtin_memcpy(pVert + ofs, pTemp->m_pos, 12);
        __builtin_memcpy(pVert2 + ofs, pTemp->m_pos, 12);
    }
}

// @func 0x00c5ec70
// Static initialiser of the TU.
void sub_0c5ec70(void)
{
    g_1aa2df0 = _mm_set1_ps(0.002f);
    g_1aa2e00 = _mm_set1_ps(1e-6f);
}
