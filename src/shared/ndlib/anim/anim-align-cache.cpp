// shared/src/ndlib/anim/anim-align-cache.cpp (TU 1090, 0x9d4700..0x9d6ea5, 17 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings of EvictEntry and
// ComputePhaseToMatchDistanceCached, which pass this file name.
//
// Cache of sampled align channels (Unk_AnimAlignCache, unk/anim-layer.h): a table of entries
// keyed by (anim, channel) and a pool of 14-byte packed locators, under a spin lock; one global
// instance g_1721c50 (static initialiser 0x9d6e60).  Inline helpers from the header
// '.\ndlib/anim/anim-align-cache.h' (FromLocator out of line, PhaseStart / PhaseEnd inlined).
//
// Not reconstructed (left out, claims released): 0x9d4a00 (2959 bytes, fills an entry by
// sampling a channel), ReadCachedChannel 0x9d5c20, 0x9d6770 (cached channel read + locator
// transform), ComputePhaseToMatchDistanceCached 0x9d6b10.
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

// The global cache (bss 0x1721c50).  Its static initialiser is the constructor, inlined.
extern Unk_AnimAlignCache g_1721c50;
// @func 0x009d6e60 sym=_GLOBAL__sub_I_anim_align_cache.cpp
Unk_AnimAlignCache g_1721c50;
