// shared/src/ndlib/render/shading/parameter-lookup.cpp (TU 1343, 0xb95dc0..0xb96644,
// 9 functions).  Reconstruction by o55-rnd-2.  Path from the assert strings
// (unique-cpp-path-string).
//
// A cuckoo hash table (".\ndlib/util/splash.h", assert function 'Insert') maps a mesh shader
// parameter key to its index in the static link table s_meshShaderLink (0x1538450, 0x20-byte
// records, 0x1ac entries) [N assert texts].  The key of a record is the FNV-1 hash of its name
// (seed 0), or its numeric id times 0xefedefee when it has no name (sub_0b95fa0).
//
// Table layout [V Find 0xb961e0, sub_0b962f0, static initialiser 0xb965e0]: 122 buckets of four
// keys and four payloads; bucket = (U64)(seed * key) * 122 >> 32, two seeds (0x9e3779b1,
// 0x811c9dc5); an empty slot holds the invalid payload (0xffffffff), keys start at 0.
// The global g_1a7a090 (0xf60 bytes) holds an "initialised" byte and the table at +0x10.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/hash.h"
#include "unk/render.h"

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/shading/parameter-lookup.cpp";

// @func 0x00b95dc0 sym=_ZL11sub_0b95dc0PcmPKcz
// @func 0x00b95e80 sym=_ZL11sub_0b95e80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b95dc0, sub_0b95e80)

// Bucket of the splash table: index = (U64)(seed * key) * 122 >> 32 [V 0xb96101..0xb96117].
static inline uint32_t UnkSplash_Bucket(uint32_t seed, uint32_t key)
{
    return (uint32_t)(((uint64_t)(uint32_t)(seed * key) * 122) >> 32);
}

// Lookup (inline in splash.h): compare the key against both candidate buckets at once; the
// result is the matching payload, or m_invalid when no lane matches [V 0xb961e6..0xb9628a].
inline uint32_t Unk_Splash::Lookup(uint32_t key) const
{
    const __m128i k = _mm_set1_epi32((int)key);
    const Unk_SplashBucket& b0 = m_buckets[UnkSplash_Bucket(m_seed0, key)];
    const Unk_SplashBucket& b1 = m_buckets[UnkSplash_Bucket(m_seed1, key)];
    const __m128i eq0 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)b0.m_keys));
    const __m128i eq1 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)b1.m_keys));
    const __m128i miss = _mm_xor_si128(_mm_or_si128(eq1, eq0), _mm_set1_epi32(-1));
    const __m128i hit = _mm_or_si128(_mm_and_si128(eq1, _mm_loadu_si128((const __m128i*)b1.m_values)),
                                     _mm_and_si128(eq0, _mm_loadu_si128((const __m128i*)b0.m_values)));
    const uint32_t none = m_invalid & (uint32_t)_mm_extract_epi32(miss, 0) &
                          (uint32_t)_mm_extract_epi32(miss, 1) & (uint32_t)_mm_extract_epi32(miss, 2) &
                          (uint32_t)_mm_extract_epi32(miss, 3);
    return (uint32_t)_mm_extract_epi32(hit, 0) | (uint32_t)_mm_extract_epi32(hit, 1) |
           (uint32_t)_mm_extract_epi32(hit, 2) | (uint32_t)_mm_extract_epi32(hit, 3) | none;
}

// @func 0x00b95fa0
// Key of a link record: hash of the name when there is one, otherwise id * 0xefedefee.
uint32_t sub_0b95fa0(uint32_t id, const char* name)
{
    if (name)
        return sub_0c685b0(name, 0);
    return id * 0xefedefee;
}

// @func 0x00b95fc0
void sub_0b95fc0(Unk_1a7a090* p)
{
    p->InsertKeys();
    p->m_initialized = true;
}

// @func 0x00b95fe0
// Inserts every record up to the terminator (m_1c == 3), then checks that each key finds its
// own record index.
void Unk_1a7a090::InsertKeys()
{
    for (uint32_t i = 0; i < 0x1ac && g_1538450[i].m_1c != 3; ++i) {
        const Unk_MeshShaderLink* pCurrentLink = &g_1538450[i];
        const uint32_t key = sub_0b95fa0(pCurrentLink->m_id, pCurrentLink->m_name);
        // UNRESOLVED: the assert text tests kRuntimeTexture and kInstanceTexture, but the code
        // compares m_blockType with the single value 6.
        RECON_ASSERT(pCurrentLink->m_blockType == 6 || (pCurrentLink->m_offset & 0xF) == 0,
                     "(pCurrentLink->m_blockType == kRuntimeTexture || pCurrentLink->m_blockType == "
                     "kInstanceTexture) || (pCurrentLink->m_offset & 0xF) == 0",
                     kFile, "InsertKeys", 0x268);
        m_table.Insert(key, i);
    }

    for (const Unk_MeshShaderLink* pCurrentLink = g_1538450; pCurrentLink->m_1c != 3; ++pCurrentLink) {
        const uint32_t key = sub_0b95fa0(pCurrentLink->m_id, pCurrentLink->m_name);
        const uint32_t retval = m_table.Lookup(key);
        RECON_ASSERT(retval == pCurrentLink - g_1538450, "retval == pCurrentLink - s_meshShaderLink",
                     kFile, "InsertKeys", 0x271);
    }
}

// @func 0x00b961e0
// Record for a key, or NULL when the key is not in the table.
const Unk_MeshShaderLink* Unk_1a7a090::Find(uint32_t key) const
{
    const uint32_t payLoad = m_table.Lookup(key);
    if (payLoad == 0xffffffff)
        return NULL;
    RECON_ASSERT(payLoad < 0x1ac, "payLoad < ARRAY_ELEMENT_COUNT(s_meshShaderLink)", kFile, "Find",
                 0x259);
    return &g_1538450[payLoad];
}

// @func 0x00b962f0
// Splash (cuckoo) insert from .\ndlib/util/splash.h: an existing key must carry the same
// payload; otherwise the first free slot of the two buckets is taken, and when both are full
// the oldest entry of one bucket (alternating) is evicted and re-inserted.  Gives up (false)
// after 0xf3f evictions, leaving the last evicted entry out of the table.
bool Unk_Splash::Insert(uint32_t key, uint32_t payload)
{
    const uint32_t lookup = Lookup(key);
    if (lookup != m_invalid) {
        RECON_ASSERT(payload == lookup, "payload == lookup", ".\\ndlib/util/splash.h", "Insert", 0x97);
        return true;
    }

    for (uint32_t iter = 0;; ++iter) {
        const uint32_t i0 = UnkSplash_Bucket(m_seed0, key);
        Unk_SplashBucket& b0 = m_buckets[i0];
        for (uint32_t slot = 0; slot < 4; ++slot) {
            if (b0.m_values[slot] == m_invalid) {
                b0.m_values[slot] = payload;
                b0.m_keys[slot] = key;
                ++m_count;
                return true;
            }
        }
        const uint32_t i1 = UnkSplash_Bucket(m_seed1, key);
        Unk_SplashBucket& b1 = m_buckets[i1];
        for (uint32_t slot = 0; slot < 4; ++slot) {
            if (b1.m_values[slot] == m_invalid) {
                b1.m_values[slot] = payload;
                b1.m_keys[slot] = key;
                ++m_count;
                return true;
            }
        }

        Unk_SplashBucket& victim = m_buckets[(iter & 1) ? i0 : i1];
        const uint32_t evictedPayload = victim.m_values[0];
        const uint32_t evictedKey = victim.m_keys[0];
        for (uint32_t slot = 0; slot < 3; ++slot) {
            victim.m_values[slot] = victim.m_values[slot + 1];
            victim.m_keys[slot] = victim.m_keys[slot + 1];
        }
        victim.m_values[3] = payload;
        victim.m_keys[3] = key;
        if (iter >= 0xf3f)
            return false;
        key = evictedKey;
        payload = evictedPayload;
    }
}

// @func 0x00b965d0
Unk_1a7a090* sub_0b965d0()
{
    return &g_1a7a090;
}

// Store order in the image: m_invalid, the buckets (payloads all-ones, keys zero), then
// m_count / m_seed0 / m_seed1 [V 0xb965f7..0xb96639].
Unk_Splash::Unk_Splash()
    : m_invalid(0xffffffff)
{
    for (uint32_t i = 0; i < 122; ++i) {
        _mm_storeu_si128((__m128i*)m_buckets[i].m_values, _mm_set1_epi32(-1));
        _mm_storeu_si128((__m128i*)m_buckets[i].m_keys, _mm_setzero_si128());
    }
    m_count = 0;
    m_seed0 = 0x9e3779b1;
    m_seed1 = 0x811c9dc5;
}

// @func 0x00b965e0 sym=_GLOBAL__sub_I_parameter_lookup.cpp
// Static initialiser (init_array slot 0x1555518): m_initialized = false, empty table.
Unk_1a7a090 g_1a7a090;
