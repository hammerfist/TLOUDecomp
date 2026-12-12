// shared/src/ndlib/anim/anim-align-cache.cpp (TU 1090, 0x9d4700..0x9d6ea5, 17 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings of EvictEntry and
// ComputePhaseToMatchDistanceCached, which pass this file name.
//
// Cache of sampled align channels (Unk_AnimAlignCache, unk/anim-layer.h): a table of entries
// keyed by (anim, channel) and a pool of 14-byte packed locators, under a spin lock; one global
// instance g_1721c50 (static initialiser 0x9d6e60).  Inline helpers from the header
// '.\ndlib/anim/anim-align-cache.h' (FromLocator out of line, PhaseStart / PhaseEnd inlined).
//
// o55-ndanim-25 added the remaining four: TryCacheAnim 0x9d4a00 (name from its asserts),
// ReadCachedChannel 0x9d5c20, sub_09d6770 (cached channel relative to an ap ref) and
// ComputePhaseToMatchDistanceCached 0x9d6b10.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/simd-vec.h"      // sub_0c6e5d0 (IsNormal)
#include "unk/bound-frame.h"   // Locator
#include "unk/anim-layer.h"    // Unk_AnimAlignCache
#include "unk/ndphys.h"        // sub_09d4130, Unk_RetargetEntry (o55-ndanim-25)
#include <math.h>              // floorf, fabsf

#define ANIM_ALIGN_CACHE_FILE   "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-align-cache.cpp"
#define ANIM_ALIGN_CACHE_H_FILE ".\\ndlib/anim/anim-align-cache.h"

enum { kAACSentinalVal = 0x53544f50 };   // [N] name from the assert text, value [V 0x9d49ca]

static_assert(sizeof(Unk_AACEntry) == 0xc, "layout");
static_assert(sizeof(Unk_AACPackedLocator) == 0xe, "layout");
static_assert(offsetof(Unk_AnimAlignCache, m_pEntries) == 0x20, "layout");
static_assert(offsetof(Unk_AnimAlignCache, m_pLocators) == 0x30, "layout");
static_assert(offsetof(Unk_AnimAlignCache, m_pSentinal) == 0x40, "layout");

// @func 0x009d4700 sym=_ZL11sub_09d4700PcmPKcz
// @func 0x009d47c0 sym=_ZL11sub_09d47c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d4700, sub_09d47c0)

// float -> half as inlined in FromLocator (and skel-table.cpp 0x9d3f00): exponent field
// <= 0x70 flushes to 0, > 0x8e saturates to infinity; mantissa truncated.  The arithmetic
// form is the one the code computes.  [V 0x9d59a8..0x9d5a06]
static inline uint16_t FloatToHalf(float f)
{
    uint32_t bits;
    memcpy(&bits, &f, 4);
    const uint32_t exp = (bits >> 23) & 0xff;
    uint32_t h = (((bits << 3) & 0xfc000000u) + ((bits << 3) & 0x03ff0000u) + 0x40000000u) >> 16;
    if (exp <= 0x70)
        h = 0;
    if (exp > 0x8e)
        h = 0x7c00;
    return (uint16_t)(h | ((bits >> 16) & 0x8000));
}

// x, y and z finite (exponent not all ones).
static inline bool IsFinite(const Unk_Vec4& p)
{
    const __m128 exp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 xyz = _mm_permute_ps(p.m, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, exp), exp)) == 0;
}

// o55-ndanim-25.  The cache lock held for a scope: TryCacheAnim and ReadCachedChannel release it
// on every return path (`xchg [this], 0` before each ret).  INFERRED form (a scoped guard).
struct AACLockGuard
{
    Unk_SpinLock* m_pLock;
    explicit AACLockGuard(Unk_SpinLock* pLock) : m_pLock(pLock) { Unk_SpinLockAcquire(&m_pLock->m_word); }
    ~AACLockGuard() { Unk_SpinLockRelease(&m_pLock->m_word); }
};

// Clamp to [0, 1] as compiled in TryCacheAnim: the upper test is on x itself, so NaN gives 1.
// [V 0x9d4ae9..0x9d4aff]
static inline float AAC_Clamp01(float x)
{
    const float t = 0.0f <= x ? x : 0.0f;
    return x <= 1.0f ? t : 1.0f;
}

// Half to float as ReadCachedChannel decodes it: no denormals, exponent 31 forced to infinity
// with the mantissa kept.  [V 0x9d5d7d..0x9d6041]
static inline float AAC_HalfToFloat(int16_t h16)
{
    const uint32_t h = (uint32_t)(int32_t)h16;
    const uint32_t em = h & 0x7fff;
    const uint32_t mag = em ? (em << 13) + 0x38000000u : 0;
    const uint32_t inf = em > 0x7bff ? 0x7f800000u : 0;
    const uint32_t u = ((h << 16) & 0x80000000u) | inf | mag;
    float f;
    memcpy(&f, &u, 4);
    return f;
}

// Packed locator to locator (inverse of FromLocator); the position's w lane comes out as y, as
// in the image (vinsertps of the y half into lane 3).  The rotation is normalised, falling back
// to the identity (0x1157410 = (0, 0, 0, 1)) when its squared length is not above 1e-30.
static inline Locator AAC_Unpack(const Unk_AACPackedLocator& p)
{
    const float px = AAC_HalfToFloat((int16_t)p.m_pos[0]);
    const float py = AAC_HalfToFloat((int16_t)p.m_pos[1]);
    const float pz = AAC_HalfToFloat((int16_t)p.m_pos[2]);
    const __m128 pos = _mm_setr_ps(px, py, pz, py);
    const __m128 q = _mm_setr_ps(AAC_HalfToFloat((int16_t)p.m_rot[0]), AAC_HalfToFloat((int16_t)p.m_rot[1]),
                                 AAC_HalfToFloat((int16_t)p.m_rot[2]), AAC_HalfToFloat((int16_t)p.m_rot[3]));
    const __m128 rot = UnkV_NormalizeOr(q, UnkV_Dot4(q, q), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    return Locator(pos, rot);
}

// Inline in anim-align-cache.h.  [V 0x9d6577..0x9d6630]
inline float Unk_AACEntry::PhaseStart() const
{
    float ps = 0.0f;
    if (m_numSamples >= 2) {
        ps = (float)m_firstSample / (float)(m_numSamples - 1);
        RECON_ASSERT(ps >= 0.0f && ps <= 1.0f, "ps >= 0.0f && ps <= 1.0f", ANIM_ALIGN_CACHE_H_FILE,
                     "PhaseStart", 0x64);
    }
    return ps;
}

inline float Unk_AACEntry::PhaseEnd() const
{
    float pe = 1.0f;
    if (m_numSamples >= 2) {
        pe = (float)(m_firstSample + m_numLocators - 1) / (float)(m_numSamples - 1);
        RECON_ASSERT(pe >= 0.0f && pe <= 1.0f, "pe >= 0.0f && pe <= 1.0f", ANIM_ALIGN_CACHE_H_FILE,
                     "PhaseEnd", 0x6e);
    }
    return pe;
}

// @func 0x009d48e0 sym=_ZN18Unk_AnimAlignCacheC2Ev
Unk_AnimAlignCache::Unk_AnimAlignCache()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    m_pEntries = NULL;
    m_numEntries = 0;
    m_maxEntries = 0;
    m_pLocators = NULL;
    m_numLocators = 0;
    m_maxLocators = 0;
    m_pSentinal = NULL;
}

// Allocates the entry and locator arrays (filled with 0xef) and the sentinel.
// @func 0x009d4920
bool Unk_AnimAlignCache::sub_09d4920(uint16_t maxEntries, uint16_t maxLocators)
{
    if (maxEntries == 0 || maxLocators == 0)
        return false;
    Unk_AACEntry* pEntries = new Unk_AACEntry[maxEntries];
    m_pEntries = pEntries;
    Unk_AACPackedLocator* pLocators = new Unk_AACPackedLocator[maxLocators];
    m_pLocators = pLocators;
    memset(pEntries, 0xef, (size_t)maxEntries * sizeof(Unk_AACEntry));
    memset(pLocators, 0xef, (size_t)maxLocators * sizeof(Unk_AACPackedLocator));
    m_maxEntries = maxEntries;
    m_maxLocators = maxLocators;
    m_numEntries = 0;
    m_numLocators = 0;
    m_pSentinal = new uint32_t;
    *m_pSentinal = kAACSentinalVal;
    return true;
}

// Called once per frame by PostRenderCameraFinalized; empty in this build.
// @func 0x009d49f0
void Unk_AnimAlignCache::sub_09d49f0()
{
}

// Samples channelId of pAnim over [phaseStart, phaseEnd] (clamped to [0, 1]) into a new entry; an
// entry already covering the range makes it a no-op, one covering part of it is evicted and its
// range merged in.  Old entries are evicted from the front until the entry and its locators fit.
// The 'PhaseStart' message prints the clamped phaseStart, not phaseStartToUse (as the image does).
// @func 0x009d4a00
bool Unk_AnimAlignCache::TryCacheAnim(const Unk_9f99e0_Entry* pAnim, uint32_t channelId, float phaseStart,
                                      float phaseEnd)
{
    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal", ANIM_ALIGN_CACHE_FILE,
                 "TryCacheAnim", 0x56);
    AACLockGuard lock(&m_lock);

    if (!pAnim || !pAnim->field_28 || pAnim->field_28->field_22 == 0)
        return false;
    const void* pChannel = sub_09f2960(pAnim, channelId);
    if (!pChannel)
        return false;

    phaseStart = AAC_Clamp01(phaseStart);
    phaseEnd = AAC_Clamp01(phaseEnd);
    if (phaseEnd - phaseStart < 0.0f)
        return false;

    const uint32_t key = sub_09d5590(pAnim, channelId);
    float phaseStartToUse = phaseStart;
    float phaseEndToUse = phaseEnd;
    const int32_t index = sub_09d55a0(key);
    if (index >= 0) {
        const Unk_AACEntry& entry = m_pEntries[index];
        const float ps = entry.PhaseStart();
        const float pe = entry.PhaseEnd();
        if (ps <= phaseStart && pe >= phaseEnd)
            return true;
        phaseStartToUse = phaseStart < ps ? phaseStart : ps;
        phaseEndToUse = phaseEnd > pe ? phaseEnd : pe;
        EvictEntry(index);
    }

    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal", ANIM_ALIGN_CACHE_FILE,
                 "TryCacheAnim", 0x88);
    if (m_numEntries >= m_maxEntries && !sub_09d5900())
        return false;
    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal", ANIM_ALIGN_CACHE_FILE,
                 "TryCacheAnim", 0x90);

    const uint16_t numSamples = pAnim->field_28->field_22;
    const uint32_t lastSample = numSamples - 1;
    phaseStartToUse = AAC_Clamp01(phaseStartToUse);
    phaseEndToUse = AAC_Clamp01(phaseEndToUse);
    uint32_t firstSample = (uint32_t)floorf(phaseStartToUse * (float)lastSample);
    uint32_t endSample = (uint32_t)__builtin_ceilf(phaseEndToUse * (float)lastSample);
    if ((float)firstSample / (float)lastSample > phaseStartToUse)
        firstSample = 0;
    if ((float)endSample / (float)lastSample < phaseEndToUse) {
        endSample++;
        if (endSample >= lastSample)
            endSample = lastSample;
    }

    if (m_numLocators > m_maxLocators)
        return false;
    const uint32_t numLocators = endSample - firstSample + 1;
    while (m_numLocators + numLocators > m_maxLocators) {
        if (m_numEntries == 0)
            return false;
        sub_09d5900();   // spins forever when m_pEntries is NULL (original behaviour)
    }

    Unk_AACEntry& newEntry = m_pEntries[m_numEntries];
    newEntry.m_key = key;
    newEntry.m_locatorStart = m_numLocators;
    newEntry.m_numLocators = (uint16_t)numLocators;
    newEntry.m_firstSample = (uint16_t)firstSample;
    newEntry.m_numSamples = numSamples;
    RECON_ASSERTF(newEntry.PhaseStart() <= phaseStartToUse, "newEntry.PhaseStart() <= phaseStartToUse",
                  ANIM_ALIGN_CACHE_FILE, "TryCacheAnim", 0xbe, "%f > %f (%s %d + %d / %d)",
                  (double)newEntry.PhaseStart(), (double)phaseStart, pAnim->field_00, firstSample,
                  numLocators, (uint32_t)numSamples);
    RECON_ASSERTF(newEntry.PhaseEnd() >= phaseEndToUse, "newEntry.PhaseEnd() >= phaseEndToUse",
                  ANIM_ALIGN_CACHE_FILE, "TryCacheAnim", 0xbf, "%f < %f (%s %d + %d / %d)",
                  (double)newEntry.PhaseEnd(), (double)phaseEndToUse, pAnim->field_00, firstSample,
                  numLocators, (uint32_t)numSamples);

    Unk_AnimChannelRequest req;
    req.m_pAnim = (Unk_9f99e0_Entry*)pAnim;
    req.m_channel = channelId;
    req.m_phase = 0.0f;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 0;
    for (uint32_t i = 0; i != numLocators; i++) {
        const uint32_t outputIndex = m_numLocators + i;
        RECON_ASSERTF(outputIndex < m_maxLocators, "outputIndex < m_maxLocators", ANIM_ALIGN_CACHE_FILE,
                      "TryCacheAnim", 0xc6, "Loc bounds error %d + %d >= %d", (uint32_t)m_numLocators, i,
                      (uint32_t)m_maxLocators);
        req.m_phase = (float)(firstSample + i) * pAnim->field_28->field_24;
        Unk_AnimJointSqt xform;
        sub_09f2c40(&req, pChannel, &xform);
        const Locator loc(xform.m_trans.m, xform.m_rot.m);
        m_pLocators[outputIndex].FromLocator(loc);
    }
    m_numLocators += numLocators;
    m_numEntries += 1;
    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal", ANIM_ALIGN_CACHE_FILE,
                 "TryCacheAnim", 0xd4);
    return true;
}

// @func 0x009d5590
uint32_t Unk_AnimAlignCache::sub_09d5590(const void* pAnim, uint32_t channelId) const
{
    if (!pAnim)
        return 0;
    const uint8_t* p = (const uint8_t*)pAnim;
    return channelId + *(const uint32_t*)(p + 0x18) + *(const uint32_t*)(p + 0x40);
}

// @func 0x009d55a0
int32_t Unk_AnimAlignCache::sub_09d55a0(uint32_t key) const
{
    if (!m_pEntries)
        return -1;
    for (int32_t i = 0; i < m_numEntries; ++i)
        if (m_pEntries[i].m_key == key)
            return i;
    return -1;
}

// Removes an entry and its locators, compacting both arrays.
// @func 0x009d55e0
void Unk_AnimAlignCache::EvictEntry(int32_t entryIndex)
{
    if (!m_pEntries || (uint32_t)entryIndex >= m_numEntries)
        return;
    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal",
                 ANIM_ALIGN_CACHE_FILE, "EvictEntry", 0x15e);
    RECON_ASSERT(entryIndex < m_maxEntries, "entryIndex < m_maxEntries", ANIM_ALIGN_CACHE_FILE,
                 "EvictEntry", 0x15f);
    RECON_ASSERT(m_numLocators <= m_maxLocators, "m_numLocators <= m_maxLocators",
                 ANIM_ALIGN_CACHE_FILE, "EvictEntry", 0x160);
    RECON_ASSERT(m_numEntries <= m_maxEntries, "m_numEntries <= m_maxEntries", ANIM_ALIGN_CACHE_FILE,
                 "EvictEntry", 0x161);

    const uint32_t locatorStart = m_pEntries[entryIndex].m_locatorStart;
    const uint32_t numLocators = m_pEntries[entryIndex].m_numLocators;
    for (int32_t i = entryIndex; i + 1 < m_numEntries; ++i) {
        m_pEntries[i] = m_pEntries[i + 1];
        m_pEntries[i].m_locatorStart -= numLocators;
    }

    if (m_numLocators > numLocators) {
        const uint32_t locatorEnd = locatorStart + numLocators;
        const uint32_t numTrailingLocators = m_numLocators - locatorEnd;
        if (numTrailingLocators != 0) {
            RECON_ASSERT(locatorStart < m_numLocators, "locatorStart < m_numLocators",
                         ANIM_ALIGN_CACHE_FILE, "EvictEntry", 0x173);
            RECON_ASSERT(locatorEnd < m_numLocators, "locatorEnd < m_numLocators", ANIM_ALIGN_CACHE_FILE,
                         "EvictEntry", 0x174);
            RECON_ASSERT(locatorEnd + numTrailingLocators <= m_numLocators,
                         "locatorEnd + numTrailingLocators <= m_numLocators", ANIM_ALIGN_CACHE_FILE,
                         "EvictEntry", 0x175);
            memmove(&m_pLocators[locatorStart], &m_pLocators[locatorEnd],
                    numTrailingLocators * sizeof(Unk_AACPackedLocator));
        }
    }
    m_numLocators -= numLocators;
    m_numEntries -= 1;
    RECON_ASSERT(*m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal",
                 ANIM_ALIGN_CACHE_FILE, "EvictEntry", 0x180);
}

// @func 0x009d5900
bool Unk_AnimAlignCache::sub_09d5900()
{
    if (!m_pEntries || m_numEntries == 0)
        return false;
    EvictEntry(0);
    return true;
}

// Inline in anim-align-cache.h.
// @func 0x009d5930
void Unk_AACPackedLocator::FromLocator(const Locator& loc)
{
    const Unk_Vec4 p = loc.m_pos;
    RECON_ASSERT(IsFinite(p), "IsFinite(p)", ANIM_ALIGN_CACHE_H_FILE, "FromLocator", 0x1a);
    m_pos[0] = FloatToHalf(_mm_cvtss_f32(p.m));
    m_pos[1] = FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(p.m, 0x55)));
    m_pos[2] = FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(p.m, 0xaa)));
    const Unk_Vec4 r = loc.m_rot;
    RECON_ASSERT(sub_0c6e5d0(r), "IsNormal(r)", ANIM_ALIGN_CACHE_H_FILE, "FromLocator", 0x20);
    m_rot[0] = FloatToHalf(_mm_cvtss_f32(r.m));
    m_rot[1] = FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(r.m, 0x55)));
    m_rot[2] = FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(r.m, 0xaa)));
    m_rot[3] = FloatToHalf(_mm_cvtss_f32(_mm_permute_ps(r.m, 0xff)));
}

// Locator of the cached channel at phase: the two cached samples around phase * (numSamples - 1),
// position lerped and rotation blended through sub_0cd19b0.  When skelId names another skeleton
// than the anim's and their retarget entry has field_22 == 0, the position is scaled by the
// entry's field_24.  False (pOut untouched) when the channel is not cached or phase lies outside
// the cached samples.  The first argument is the cache (free function as declared for
// pose-matching.cpp; the image passes it in rdi like a this pointer).
// @func 0x009d5c20
bool ReadCachedChannel(Unk_AnimAlignCache* pCache, uint32_t skelId, const Unk_9f99e0_Entry* pAnim,
                       uint32_t channelId, Locator* pOut, float phase)
{
    AACLockGuard lock(&pCache->m_lock);
    if (!pAnim)
        return false;
    const int32_t index = pCache->sub_09d55a0(pCache->sub_09d5590(pAnim, channelId));
    if ((uint32_t)index >= pCache->m_numEntries)
        return false;

    const Unk_AACEntry& entry = pCache->m_pEntries[index];
    const float sample = (float)(uint32_t)(entry.m_numSamples - 1) * phase;
    const float sampleLo = floorf(sample);
    if ((float)entry.m_firstSample > sampleLo)
        return false;
    const float sampleHi = __builtin_ceilf(sample);
    if (sampleHi > (float)(entry.m_firstSample + entry.m_numLocators - 1))
        return false;

    const Unk_AACPackedLocator* pLocators = pCache->m_pLocators;
    const Locator hi = AAC_Unpack(
        pLocators[entry.m_locatorStart + (uint16_t)((int32_t)sampleHi - entry.m_firstSample)]);
    const Locator lo = AAC_Unpack(
        pLocators[entry.m_locatorStart + (uint16_t)((int32_t)sampleLo - entry.m_firstSample)]);
    const Unk_Vec4 t(_mm_set1_ps(sample - sampleLo));
    __m128 pos = _mm_add_ps(lo.m_pos.m, _mm_mul_ps(t.m, _mm_sub_ps(hi.m_pos.m, lo.m_pos.m)));
    const Unk_Vec4 rot = sub_0cd19b0(lo.m_rot, hi.m_rot, t);

    if (skelId != 0 && pAnim->m_skelId != skelId) {
        const Unk_RetargetEntry* pRetarget = sub_09d4130(pAnim->m_skelId, skelId);
        if (pRetarget && pRetarget->field_22 == 0)   // INFERRED form: origin + (pos - origin) * scale
            pos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pRetarget->field_24), pos), _mm_setzero_ps());
    }
    if (pOut) {
        pOut->m_pos = pos;
        pOut->m_rot = rot;
    }
    RECON_ASSERT(*pCache->m_pSentinal == kAACSentinalVal, "*m_pSentinal == kAACSentinalVal",
                 ANIM_ALIGN_CACHE_FILE, "ReadCachedChannel", 0x10b);
    return true;
}

// True when the cache holds the channel of pAnim and phase lies in the cached phase range.
// @func 0x009d64b0
bool Unk_AnimAlignCache::sub_09d64b0(const void* pAnim, uint32_t channelId, float phase)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    bool result = false;
    if (m_pEntries && pAnim && m_pLocators) {
        const int32_t index = sub_09d55a0(sub_09d5590(pAnim, channelId));
        if ((uint32_t)index < m_numEntries) {
            const Unk_AACEntry& entry = m_pEntries[index];
            const float ps = entry.PhaseStart();
            const float pe = entry.PhaseEnd();
            result = !(ps > phase) & !(phase > pe);
        }
    }
    Unk_SpinLockRelease(&m_lock.m_word);
    return result;
}

// Evicts every entry under the lock.  Spins forever when entries are counted but the entry
// array is NULL (the inlined sub_09d5900 then never evicts): original behaviour, kept.
// @func 0x009d66e0
void Unk_AnimAlignCache::sub_09d66e0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    while (m_numEntries != 0)
        sub_09d5900();
    Unk_SpinLockRelease(&m_lock.m_word);
}

// Locator of channelId at phase relative to *pApRef.  From the cache: apRef * inverse(channel)
// (rotation renormalised), with x mirrored when `mirror` is set; failing that, for channels other
// than 0x76655cc5, apRef * (channel 0x76655cc5) from the cache (no mirroring on that path); else
// *pOut = *pApRef and the uncached sub_09dc800.  Roles [I]; 'mirror' name INFERRED from the
// negated x (position x, rotation x and w).
// @func 0x009d6770
bool sub_09d6770(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pApRef, uint32_t channelId,
                 bool mirror, Locator* pOut, float phase)
{
    if (!pOut)
        return false;

    Locator chan;
    if (ReadCachedChannel(&g_1721c50, skelId, pAnim, channelId, &chan, phase)) {
        const __m128 invRot = UnkQ_Conj(chan.m_rot.m);
        const __m128 invPos = UnkQ_Rotate(invRot, _mm_sub_ps(_mm_setzero_ps(), chan.m_pos.m));
        const __m128 apRot = pApRef->m_rot.m;
        __m128 pos = _mm_add_ps(UnkQ_Rotate(apRot, invPos), pApRef->m_pos.m);
        __m128 rot = UnkQ_Mul(apRot, invRot);
        rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
        if (mirror) {
            pos = _mm_blend_ps(pos, _mm_xor_ps(UnkV_Splat0(pos), _mm_set1_ps(-0.0f)), 1);
            rot = _mm_blend_ps(rot, _mm_sub_ps(_mm_setzero_ps(), rot), 9);
        }
        pOut->m_pos = pos;
        pOut->m_rot = rot;
        return true;
    }

    if (channelId != 0x76655cc5) {
        Locator align;
        if (ReadCachedChannel(&g_1721c50, skelId, pAnim, 0x76655cc5, &align, phase)) {
            const __m128 apRot = pApRef->m_rot.m;
            pOut->m_pos = _mm_add_ps(pApRef->m_pos.m, UnkQ_Rotate(apRot, align.m_pos.m));
            pOut->m_rot = UnkQ_Mul(apRot, align.m_rot.m);
            return true;
        }
    }
    *pOut = *pApRef;
    return sub_09dc800(skelId, pAnim, pApRef, channelId, pOut, mirror, phase);
}

// Phase in [minPhase, phase] at which the horizontal (xz) distance of the cached channel is
// closest to targetDistance, stepping back from phase by frameStep * clip +0x24 and
// interpolating inside the step that brackets the target.  Falls back to the uncached
// ComputePhaseToMatchDistance when either end is not cached; minPhase when a read fails.
// @func 0x009d6b10
float ComputePhaseToMatchDistanceCached(const Unk_9f99e0_Entry* pAnim, uint32_t channelId, float targetDistance,
                                        float frameStep, float minPhase, float phase)
{
    RECON_ASSERT(targetDistance < 1000.0f, "targetDistance < 1000.0f", ANIM_ALIGN_CACHE_FILE,
                 "ComputePhaseToMatchDistanceCached", 0x1d8);
    if (!pAnim || !pAnim->field_28 || pAnim->field_28->field_22 < 2)
        return minPhase;

    const uint32_t channel = channelId ? channelId : 0xeb87513f;
    if (!g_1721c50.sub_09d64b0(pAnim, channel, minPhase) || !g_1721c50.sub_09d64b0(pAnim, channel, phase))
        return ComputePhaseToMatchDistance(pAnim, channel, targetDistance, frameStep, minPhase, phase);

    const uint32_t skelId = pAnim->m_skelId;
    Locator loc;
    if (!ReadCachedChannel(&g_1721c50, skelId, pAnim, channel, &loc, phase))
        return minPhase;

    const float phaseStep = frameStep * pAnim->field_28->field_24;
    float curPhase = phase - phaseStep;
    float bestPhase = minPhase;
    if (curPhase >= minPhase) {
        const __m128 sq0 = _mm_mul_ps(loc.m_pos.m, loc.m_pos.m);
        float prevDist = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq0), UnkV_Splat2(sq0))));
        float bestDiff = 3.4028234663852886e+38f;
        float prevPhase = phase;
        do {
            if (!ReadCachedChannel(&g_1721c50, skelId, pAnim, channel, &loc, curPhase))
                return minPhase;
            const __m128 sq = _mm_mul_ps(loc.m_pos.m, loc.m_pos.m);
            const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
            const float lo = prevDist < dist ? prevDist : dist;
            const float hi = prevDist > dist ? prevDist : dist;
            float clamped = lo <= targetDistance ? targetDistance : lo;
            clamped = targetDistance <= hi ? clamped : hi;
            const float diff = fabsf(clamped - targetDistance);
            if (bestDiff >= diff) {
                float t = (clamped - prevDist) / (dist - prevDist);
                t = t > 0.0f ? t : 0.0f;
                t = t < 1.0f ? t : 1.0f;
                bestPhase = curPhase * t + (1.0f - t) * prevPhase;
                bestDiff = diff;
            }
            if (curPhase == minPhase)
                break;
            prevPhase = curPhase;
            const float next = curPhase - phaseStep;
            curPhase = minPhase > next ? minPhase : next;
            prevDist = dist;
        } while (curPhase >= minPhase);
    }
    return bestPhase;
}

// The global cache (bss 0x1721c50).  Its static initialiser is the constructor, inlined.
extern Unk_AnimAlignCache g_1721c50;
// @func 0x009d6e60 sym=_GLOBAL__sub_I_anim_align_cache.cpp
Unk_AnimAlignCache g_1721c50;
