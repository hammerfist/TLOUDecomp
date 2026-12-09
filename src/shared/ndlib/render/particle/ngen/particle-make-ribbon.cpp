// shared/src/ndlib/render/particle/ngen/particle-make-ribbon.cpp (TU 1467, 0xc5ca00..0xc5ec91, 15 functions).
// Reconstruction by o55-rpart-3.  Path from the assert strings.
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
// Not reconstructed (left out, claims released): sub_0c5cd80 (0xc5cd80, 1915 bytes)
// and sub_0c5d9d0 (0xc5d9d0, 1771 bytes), the two trail walkers that fill the
// Unk_PartInstTemp of each link, sub_0c5e0c0 (0xc5e0c0, 1290 bytes, link geometry,
// calls 0xc61960) and sub_0c5e6d0 (0xc5e6d0, 962 bytes, link geometry): large SIMD
// code not reviewed to the standard required.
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
            len.m = _mm_add_ps(len.m, UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            prev = p;
        } while (i < numSlots);
    }
    *pEnd = i;
    return len;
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

// Two splatted constants of the trail walkers (sub_0c5cd80, sub_0c5d9d0), set by the
// TU's static initialiser.  The image addresses them rip-relative (internal); they are
// external here so that they survive while their users are not reconstructed.
__m128 g_1aa2df0;
__m128 g_1aa2e00;

// @func 0x00c5ec70
// Static initialiser of the TU.
void sub_0c5ec70(void)
{
    g_1aa2df0 = _mm_set1_ps(0.002f);
    g_1aa2e00 = _mm_set1_ps(1e-6f);
}
