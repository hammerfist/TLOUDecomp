// shared/src/ndlib/render/ngen/object-cache.cpp (TU 1323, 0xb57770..0xb59bfb, 15 functions).
// Reconstruction by render-1.  Path from the assert file string.
//
// The GPU state-object cache (Unk_ObjectCache, unk/render.h; the one instance is g_1a51360).
// Each Request* function builds a key from its arguments, hashes it (sub_0c68740; the
// rasterizer key is used as its own hash) and looks it up under a read lock.  On a miss it takes
// the write lock, looks again only if another thread added objects in between, creates the
// object through the ndgi create function and inserts its index.  When the cache is disabled
// (render option byte g_181a770[0x7b2] clear) every request creates a new object.
//
// The cuckoo hash table ("splash" table) is inlined from ndlib/util/splash.h [N assert file
// '.\ndlib/util/splash.h']: lookups are inlined into each Request function, Insert is emitted
// once per table size (0xb582b0: 256 buckets, 0xb58960: 8, 0xb59460: 4).
//
// Names with image evidence: RequestInputLayout, RequestBlendState, RequestDepthStencilState,
// RequestRasterizerState, RequestSamplerState, UpdateSamplers (assert function names, curated).
// The meaning of most state arguments is UNRESOLVED; they are passed through to the create
// functions in register order.
//
// g_1a51360 is declared `extern U8 g_1a51360[]` in unk/ndlib-fx.h for its users; this file
// defines it with its real type and therefore does not include that header.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c811e0, sub_0c81070, Unk_AllocContext
#include "unk/startup.h"          // PushAllocator, PopAllocator
#include "unk/hash.h"             // sub_0c68740
#include "unk/level.h"            // g_181a770
#include "unk/render.h"           // Unk_ObjectCache, create / release functions

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/object-cache.cpp";
static const char s_splashFile[] = ".\\ndlib/util/splash.h";

static_assert(offsetof(Unk_ObjectCache, m_inputLayouts.m_lock) == 0x2020, "Unk_ObjectCache");
static_assert(offsetof(Unk_ObjectCache, m_blendStates) == 0x20b0, "Unk_ObjectCache");
static_assert(offsetof(Unk_ObjectCache, m_depthStencilStates) == 0x2260, "Unk_ObjectCache");
static_assert(offsetof(Unk_ObjectCache, m_rasterizerStates) == 0x2410, "Unk_ObjectCache");
static_assert(offsetof(Unk_ObjectCache, m_samplerStates) == 0x2540, "Unk_ObjectCache");
static_assert(offsetof(Unk_ObjectCache, m_pDevice) == 0x2678, "Unk_ObjectCache");

// The cache instance (callers in other TUs see it as a byte array).
Unk_ObjectCache g_1a51360;

// ---------------------------------------------------------------------------
// Inlined helpers
// ---------------------------------------------------------------------------

// Look a key up in both of its buckets: the value stored with it, or m_empty [V 0xb5802e].
template <int kBits>
static inline uint32_t Unk_SplashLookup(const Unk_SplashTable<kBits>* pTable, uint32_t key)
{
    const typename Unk_SplashTable<kBits>::Bucket& b0 =
        pTable->m_buckets[(pTable->m_mul0 * key) >> (32 - kBits)];
    const typename Unk_SplashTable<kBits>::Bucket& b1 =
        pTable->m_buckets[(pTable->m_mul1 * key) >> (32 - kBits)];
    const __m128i k   = _mm_set1_epi32((int)key);
    const __m128i eq0 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)b0.m_keys));
    const __m128i eq1 = _mm_cmpeq_epi32(k, _mm_loadu_si128((const __m128i*)b1.m_keys));
    const __m128i miss = _mm_xor_si128(_mm_or_si128(eq1, eq0), _mm_set1_epi32(-1));
    const __m128i hit  = _mm_or_si128(
        _mm_and_si128(eq1, _mm_loadu_si128((const __m128i*)b1.m_values)),
        _mm_and_si128(eq0, _mm_loadu_si128((const __m128i*)b0.m_values)));
    const uint32_t notFound = pTable->m_empty & (uint32_t)_mm_cvtsi128_si32(miss) &
                              (uint32_t)_mm_extract_epi32(miss, 1) &
                              (uint32_t)_mm_extract_epi32(miss, 2) &
                              (uint32_t)_mm_extract_epi32(miss, 3);
    return (uint32_t)_mm_cvtsi128_si32(hit) | (uint32_t)_mm_extract_epi32(hit, 1) |
           (uint32_t)_mm_extract_epi32(hit, 2) | (uint32_t)_mm_extract_epi32(hit, 3) | notFound;
}

static inline void Unk_AcquireRead(Unk_ObjectCacheLock* pLock)
{
    for (;;) {
        const int64_t cur = pLock->m_word & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(&pLock->m_word, cur, cur + 1) == cur)
            break;
    }
    _mm_lfence();
}

static inline void Unk_ReleaseRead(Unk_ObjectCacheLock* pLock)
{
    _mm_sfence();
    __sync_fetch_and_sub(&pLock->m_word, (int64_t)1);
}

static inline void Unk_AcquireWrite(Unk_ObjectCacheLock* pLock)
{
    while (__sync_val_compare_and_swap(&pLock->m_word, (int64_t)0, (int64_t)INT64_MIN) != 0) {
    }
    _mm_lfence();
}

static inline void Unk_ReleaseWrite(Unk_ObjectCacheLock* pLock)
{
    _mm_sfence();
    __sync_lock_test_and_set(&pLock->m_word, (int64_t)0);
}

template <int kBits>
static inline void Unk_InitSection(Unk_ObjectCacheSection<kBits>* pSection)
{
    Unk_SplashTable<kBits>& t = pSection->m_table;
    t.m_empty = 0xffffffffu;
    for (int i = 0; i < (1 << kBits); ++i) {
        for (int s = 0; s < 4; ++s) {
            t.m_buckets[i].m_values[s] = 0xffffffffu;
            t.m_buckets[i].m_keys[s] = 0;
        }
    }
    t.m_count = 0;
    t.m_mul0 = 0x9e3779b1u;
    t.m_mul1 = 0x811c9dc5u;
    pSection->m_ppObjects = NULL;
    pSection->m_numObjects = 0;
    __sync_lock_test_and_set(&pSection->m_lock.m_word, (int64_t)0);
}

// The release loop of sub_0b57d50, once per section.
template <int kBits>
static inline void Unk_ReleaseSection(Unk_ObjectCacheSection<kBits>* pSection,
                                      void (*pfnRelease)(void**))
{
    for (uint32_t i = 0; i < pSection->m_numObjects; ++i)
        pfnRelease(&pSection->m_ppObjects[i]);
    if (pSection->m_ppObjects != NULL)
        sub_0c81070(pSection->m_ppObjects);
    pSection->m_ppObjects = NULL;
}

// ---------------------------------------------------------------------------

// @func 0x00b57770 sym=_ZL11sub_0b57770PcmPKcz
// @func 0x00b57830 sym=_ZL11sub_0b57830PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b57770, sub_0b57830)

// @func 0x00b57950 sym=_ZN15Unk_ObjectCacheC2Ev
// Constructor: empty tables (hash multipliers 0x9e3779b1 / 0x811c9dc5), no arrays, unlocked.
// The four small tables' headers are one 16-byte store of the constant 0x117d330.
Unk_ObjectCache::Unk_ObjectCache()
{
    Unk_InitSection(&m_inputLayouts);
    Unk_InitSection(&m_blendStates);
    Unk_InitSection(&m_depthStencilStates);
    Unk_InitSection(&m_rasterizerStates);
    Unk_InitSection(&m_samplerStates);
    m_pSamplerSharps = NULL;
    m_pDevice = NULL;
}

// @func 0x00b57c00
// Stores the device and allocates the zeroed object arrays under allocator context 0x36.
// Caller: sub_0a86a90.
void sub_0b57c00(Unk_ObjectCache* pCache, Unk_GfxDevice* pDevice)
{
    pCache->m_pDevice = pDevice;
    Unk_AllocContext context;
    context.field_00 = 0x36;   // [V 0xb57c22]
    PushAllocator(&context, "", 0, "");

    void** pp = new void*[0x400];
    memset(pp, 0, 0x400 * sizeof(void*));
    pCache->m_inputLayouts.m_ppObjects = pp;

    pp = new void*[0x20];
    memset(pp, 0, 0x20 * sizeof(void*));
    pCache->m_blendStates.m_ppObjects = pp;

    pp = new void*[0x20];
    memset(pp, 0, 0x20 * sizeof(void*));
    pCache->m_depthStencilStates.m_ppObjects = pp;

    pp = new void*[0x10];
    memset(pp, 0, 0x10 * sizeof(void*));
    pCache->m_rasterizerStates.m_ppObjects = pp;

    pp = new void*[0x10];
    memset(pp, 0, 0x10 * sizeof(void*));
    pCache->m_samplerStates.m_ppObjects = pp;

    PopAllocator();
}

// @func 0x00b57d50
// Releases every cached object and frees the arrays.  The counts and tables are left as they
// are (original behaviour).  Caller: sub_0a86ef0.
void sub_0b57d50(Unk_ObjectCache* pCache)
{
    Unk_ReleaseSection(&pCache->m_inputLayouts, sub_0b2a6f0);
    Unk_ReleaseSection(&pCache->m_blendStates, sub_0b2a350);
    Unk_ReleaseSection(&pCache->m_depthStencilStates, sub_0b2a520);
    Unk_ReleaseSection(&pCache->m_rasterizerStates, sub_0b2a610);
    Unk_ReleaseSection(&pCache->m_samplerStates, sub_0b2a090);
}

// Input-layout key element: 16 bytes per element [V 0xb57f60].
struct Unk_PackedInputElement
{
    uint32_t m_semanticIndex : 4;   // element +0x08
    uint32_t m_0c : 4;              // element +0x0c
    uint32_t m_inputSlot : 4;       // element +0x14
    uint32_t m_1c : 2;              // element +0x1c
    uint32_t m_pad : 18;            // cleared last [V 0xb57fb3]
    uint32_t m_format;              // element +0x10
    uint32_t m_byteOffset;          // element +0x18
    uint32_t m_20;                  // element +0x20
};
static_assert(sizeof(Unk_PackedInputElement) == 0x10, "Unk_PackedInputElement");

// @func 0x00b57ef0
// Key: the packed elements hashed, then the shader code (a, size b) hashed with that seed.
void* RequestInputLayout(void* pCacheArg, const Unk_InputElementDesc* pElements,
                         uint32_t numElements, void* a, void* b)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    if (!g_181a770[0x7b2])
        return sub_0b43fe0(pCache->m_pDevice, (const Unk_VertexElemDesc*)pElements, numElements,
                           a, (uint64_t)b);

    Unk_PackedInputElement* pPacked = (Unk_PackedInputElement*)
        (((uintptr_t)__builtin_alloca((size_t)numElements * 16 + 16) + 15) & ~(uintptr_t)15);
    for (uint32_t i = 0; i < numElements; ++i) {
        pPacked[i].m_semanticIndex = pElements[i].m_semanticIndex;
        pPacked[i].m_0c = pElements[i].m_0c;
        pPacked[i].m_inputSlot = pElements[i].m_inputSlot;
        pPacked[i].m_1c = pElements[i].m_1c;
        pPacked[i].m_format = pElements[i].m_format;
        pPacked[i].m_byteOffset = pElements[i].m_byteOffset;
        pPacked[i].m_20 = pElements[i].m_20;
        pPacked[i].m_pad = 0;
    }
    uint32_t hash = sub_0c68740(pPacked, (int32_t)(numElements * 16), 0);
    hash = sub_0c68740(a, (int32_t)(uintptr_t)b, hash);

    Unk_ObjectCacheSection<8>& s = pCache->m_inputLayouts;
    Unk_AcquireRead(&s.m_lock);
    uint32_t index = Unk_SplashLookup(&s.m_table, hash);
    if (index != 0xffffffffu) {
        void* pLayout = s.m_ppObjects[index];
        Unk_ReleaseRead(&s.m_lock);
        return pLayout;
    }
    const uint32_t numSeen = s.m_numObjects;
    Unk_ReleaseRead(&s.m_lock);

    Unk_AcquireWrite(&s.m_lock);
    void* pLayout;
    if (numSeen != s.m_numObjects &&
        (index = Unk_SplashLookup(&s.m_table, hash)) != 0xffffffffu) {
        pLayout = s.m_ppObjects[index];
    } else {
        pLayout = sub_0b43fe0(pCache->m_pDevice, (const Unk_VertexElemDesc*)pElements,
                              numElements, a, (uint64_t)b);
        RECON_ASSERT(s.m_numObjects < 0x400, "m_numInputLayouts < kMaxInputLayouts", s_file,
                     "RequestInputLayout", 0xa3);
        s.m_ppObjects[s.m_numObjects] = pLayout;
        s.m_table.Insert(hash, s.m_numObjects);
        s.m_numObjects++;
    }
    Unk_ReleaseWrite(&s.m_lock);
    return pLayout;
}

// @func 0x00b582b0 sym=_ZN15Unk_SplashTableILi8EE6InsertEjj
// @func 0x00b58960 sym=_ZN15Unk_SplashTableILi3EE6InsertEjj
// @func 0x00b59460 sym=_ZN15Unk_SplashTableILi2EE6InsertEjj
// Cuckoo insert.  An existing key must carry the same payload (assert, then true).  Otherwise
// the first free slot of either bucket takes the pair; failing that, the oldest pair of one
// bucket (the second bucket on odd tries, the first on even ones) is evicted and reinserted.
// After (1 << kBits) * 32 - 1 evictions it gives up and returns false; the last evicted pair
// is then lost (original behaviour).
template <int kBits>
bool Unk_SplashTable<kBits>::Insert(uint32_t key, uint32_t payload)
{
    const uint32_t lookup = Unk_SplashLookup(this, key);
    if (lookup != m_empty) {
        RECON_ASSERT(payload == lookup, "payload == lookup", s_splashFile, "Insert", 0x97);
        return true;
    }
    for (uint32_t tries = 1;; ++tries) {
        const uint32_t i0 = (m_mul0 * key) >> (32 - kBits);
        const uint32_t i1 = (m_mul1 * key) >> (32 - kBits);
        Bucket& b0 = m_buckets[i0];
        for (int s = 0; s < 4; ++s) {
            if (b0.m_values[s] == lookup) {
                b0.m_values[s] = payload;
                b0.m_keys[s] = key;
                m_count++;
                return true;
            }
        }
        Bucket& b1 = m_buckets[i1];
        for (int s = 0; s < 4; ++s) {
            if (b1.m_values[s] == lookup) {
                b1.m_values[s] = payload;
                b1.m_keys[s] = key;
                m_count++;
                return true;
            }
        }
        Bucket& victim = ((tries - 1) & 1) ? b0 : b1;
        const uint32_t evictedKey = victim.m_keys[0];
        const uint32_t evictedValue = victim.m_values[0];
        victim.m_values[0] = victim.m_values[1];
        victim.m_keys[0] = victim.m_keys[1];
        victim.m_values[1] = victim.m_values[2];
        victim.m_values[2] = victim.m_values[3];
        victim.m_keys[1] = victim.m_keys[2];
        victim.m_keys[2] = victim.m_keys[3];
        victim.m_values[3] = payload;
        victim.m_keys[3] = key;
        if (tries > (1u << kBits) * 32 - 1)
            return false;
        key = evictedKey;
        payload = evictedValue;
    }
}

template bool Unk_SplashTable<8>::Insert(uint32_t, uint32_t);
template bool Unk_SplashTable<3>::Insert(uint32_t, uint32_t);
template bool Unk_SplashTable<2>::Insert(uint32_t, uint32_t);

// Blend-state key: 28 bits of state and the last argument [V 0xb585bf..0xb58626].
struct Unk_BlendKey
{
    uint32_t a : 1;
    uint32_t b : 1;
    uint32_t c : 5;
    uint32_t d : 5;
    uint32_t e : 3;
    uint32_t f : 5;
    uint32_t g : 5;
    uint32_t h : 3;
    uint32_t pad : 4;
    int32_t  i;
};
static_assert(sizeof(Unk_BlendKey) == 8, "Unk_BlendKey");

// @func 0x00b58580
void* RequestBlendState(void* pCacheArg, bool a, bool b, uint32_t c, uint32_t d, uint32_t e,
                        uint32_t f, uint32_t g, uint32_t h, int32_t i)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    if (!g_181a770[0x7b2]) {
        void* pState = NULL;
        sub_0b2a260(&pState, pCache->m_pDevice, a, b, c, d, e, f, g, h, (uint32_t)i);
        return pState;
    }

    Unk_BlendKey key;
    key.a = a;
    key.b = b;
    key.c = c;
    key.d = d;
    key.e = e;
    key.f = f;
    key.g = g;
    key.h = h;
    key.pad = 0;
    key.i = i;
    const uint32_t hash = sub_0c68740(&key, 8, 0);

    Unk_ObjectCacheSection<3>& s = pCache->m_blendStates;
    Unk_AcquireRead(&s.m_lock);
    uint32_t index = Unk_SplashLookup(&s.m_table, hash);
    if (index != 0xffffffffu) {
        void* pState = s.m_ppObjects[index];
        Unk_ReleaseRead(&s.m_lock);
        return pState;
    }
    const uint32_t numSeen = s.m_numObjects;
    Unk_ReleaseRead(&s.m_lock);

    Unk_AcquireWrite(&s.m_lock);
    void* pResult;
    if (numSeen != s.m_numObjects &&
        (index = Unk_SplashLookup(&s.m_table, hash)) != 0xffffffffu) {
        pResult = s.m_ppObjects[index];
    } else {
        void* pState = NULL;
        sub_0b2a260(&pState, pCache->m_pDevice, a, b, c, d, e, f, g, h, (uint32_t)i);
        RECON_ASSERT(s.m_numObjects < 0x20, "m_numBlendStates < kMaxBlendStates", s_file,
                     "RequestBlendState", 0xfd);
        s.m_ppObjects[s.m_numObjects] = pState;
        s.m_table.Insert(hash, s.m_numObjects);
        s.m_numObjects++;
        pResult = pState;
    }
    Unk_ReleaseWrite(&s.m_lock);
    return pResult;
}

// Depth-stencil key: 30 bits of state, two flags and two zero bytes [V 0xb58c77..0xb58d18].
struct Unk_DepthStencilKey
{
    uint32_t a : 1;
    uint32_t b : 1;
    uint32_t c : 3;
    uint32_t d : 1;
    uint32_t g : 3;
    uint32_t h : 3;
    uint32_t i : 3;
    uint32_t j : 3;
    uint32_t k : 3;
    uint32_t l : 3;
    uint32_t m : 3;
    uint32_t n : 3;
    uint32_t pad : 2;
    bool     e;          // +0x04
    bool     f;          // +0x05
    uint16_t pad6;       // +0x06 zero
};
static_assert(sizeof(Unk_DepthStencilKey) == 8, "Unk_DepthStencilKey");

// @func 0x00b58c30
void* RequestDepthStencilState(void* pCacheArg, bool a, bool b, uint32_t c, bool d, bool e,
                               bool f, uint32_t g, uint32_t h, uint32_t i, uint32_t j,
                               uint32_t k, uint32_t l, uint32_t m, uint32_t n)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    if (!g_181a770[0x7b2]) {
        void* pState = NULL;
        sub_0b2a400(&pState, pCache->m_pDevice, a, b, c, d, e, f, g, h, i, j, k, l, m, n);
        return pState;
    }

    Unk_DepthStencilKey key;
    key.a = a;
    key.b = b;
    key.c = c;
    key.d = d;
    key.g = g;
    key.h = h;
    key.i = i;
    key.j = j;
    key.k = k;
    key.l = l;
    key.m = m;
    key.n = n;
    key.pad = 0;
    key.e = e;
    key.f = f;
    key.pad6 = 0;
    const uint32_t hash = sub_0c68740(&key, 8, 0);

    Unk_ObjectCacheSection<3>& s = pCache->m_depthStencilStates;
    Unk_AcquireRead(&s.m_lock);
    uint32_t index = Unk_SplashLookup(&s.m_table, hash);
    if (index != 0xffffffffu) {
        void* pState = s.m_ppObjects[index];
        Unk_ReleaseRead(&s.m_lock);
        return pState;
    }
    const uint32_t numSeen = s.m_numObjects;
    Unk_ReleaseRead(&s.m_lock);

    Unk_AcquireWrite(&s.m_lock);
    void* pResult;
    if (numSeen != s.m_numObjects &&
        (index = Unk_SplashLookup(&s.m_table, hash)) != 0xffffffffu) {
        pResult = s.m_ppObjects[index];
    } else {
        void* pState = NULL;
        sub_0b2a400(&pState, pCache->m_pDevice, a, b, c, d, e, f, g, h, i, j, k, l, m, n);
        RECON_ASSERT(s.m_numObjects < 0x20, "m_numDepthStencilStates < kMaxDepthStencilStates",
                     s_file, "RequestDepthStencilState", 0x169);
        s.m_ppObjects[s.m_numObjects] = pState;
        s.m_table.Insert(hash, s.m_numObjects);
        s.m_numObjects++;
        pResult = pState;
    }
    Unk_ReleaseWrite(&s.m_lock);
    return pResult;
}

// @func 0x00b590b0
// The 8-bit key is its own hash.  The create call passes 0, 0.0f, 0.0f for the arguments this
// function does not take [V 0xb5937e].
void* RequestRasterizerState(void* pCacheArg, bool a, uint32_t b, bool c, bool d, bool e, bool f,
                             bool g)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    if (!g_181a770[0x7b2]) {
        void* pState = NULL;
        sub_0b2a550(&pState, pCache->m_pDevice, a, b, c, 0, 0.0f, 0.0f, d, e, f, g);
        return pState;
    }

    const uint32_t key = (uint32_t)a | ((b & 3) << 1) | ((uint32_t)c << 3) | ((uint32_t)d << 4) |
                         ((uint32_t)e << 5) | ((uint32_t)f << 6) | ((uint32_t)g << 7);

    Unk_ObjectCacheSection<2>& s = pCache->m_rasterizerStates;
    Unk_AcquireRead(&s.m_lock);
    uint32_t index = Unk_SplashLookup(&s.m_table, key);
    if (index != 0xffffffffu) {
        void* pState = s.m_ppObjects[index];
        Unk_ReleaseRead(&s.m_lock);
        return pState;
    }
    const uint32_t numSeen = s.m_numObjects;
    Unk_ReleaseRead(&s.m_lock);

    Unk_AcquireWrite(&s.m_lock);
    void* pResult;
    if (numSeen != s.m_numObjects &&
        (index = Unk_SplashLookup(&s.m_table, key)) != 0xffffffffu) {
        pResult = s.m_ppObjects[index];
    } else {
        void* pState = NULL;
        sub_0b2a550(&pState, pCache->m_pDevice, a, b, c, 0, 0.0f, 0.0f, d, e, f, g);
        RECON_ASSERT(s.m_numObjects < 0x10, "m_numRasterizerStates < kMaxRasterizerStates",
                     s_file, "RequestRasterizerState", 0x1ba);
        s.m_ppObjects[s.m_numObjects] = pState;
        s.m_table.Insert(key, s.m_numObjects);
        s.m_numObjects++;
        pResult = pState;
    }
    Unk_ReleaseWrite(&s.m_lock);
    return pResult;
}

// Sampler key: 17 bits of state, three floats, one word and the border colour (0x24 bytes)
// [V 0xb5975a..0xb597e2].
struct Unk_SamplerKey
{
    uint32_t  a : 5;
    uint32_t  b : 3;
    uint32_t  c : 3;
    uint32_t  d : 3;
    uint32_t  e : 3;
    uint32_t  pad : 15;
    float     f0;        // +0x04
    float     f1;        // +0x08
    uint32_t  f;         // +0x0c
    float     f2;        // +0x10
    Unk_Vec4f border;    // +0x14
};
static_assert(sizeof(Unk_SamplerKey) == 0x24, "Unk_SamplerKey");

static const Unk_Vec4f s_defaultBorderColor = { { 0.0f, 0.0f, 0.0f, 0.0f } };   // 0x117d540

// @func 0x00b59720
// A null border colour means (0, 0, 0, 0) for the key and the create call; the uncached path
// passes the pointer through unchanged.
void* RequestSamplerState(void* pCacheArg, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                          uint32_t e, float f0, float f1, float f2, uint32_t f,
                          const void* pBorderColor)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    if (!g_181a770[0x7b2]) {
        void* pState = NULL;
        sub_0b29e50(&pState, pCache->m_pDevice, a, b, c, d, f0, f1, f2, e, f, pBorderColor);
        return pState;
    }

    const Unk_Vec4f* pBorder =
        pBorderColor != NULL ? (const Unk_Vec4f*)pBorderColor : &s_defaultBorderColor;
    Unk_SamplerKey key;
    key.a = a;
    key.b = b;
    key.c = c;
    key.d = d;
    key.e = e;
    key.pad = 0;
    key.f0 = f0;
    key.f1 = f1;
    key.f = f;
    key.f2 = f2;
    key.border = *pBorder;
    const uint32_t hash = sub_0c68740(&key, 0x24, 0);

    Unk_ObjectCacheSection<2>& s = pCache->m_samplerStates;
    Unk_AcquireRead(&s.m_lock);
    uint32_t index = Unk_SplashLookup(&s.m_table, hash);
    if (index != 0xffffffffu) {
        void* pState = s.m_ppObjects[index];
        Unk_ReleaseRead(&s.m_lock);
        return pState;
    }
    const uint32_t numSeen = s.m_numObjects;
    Unk_ReleaseRead(&s.m_lock);

    Unk_AcquireWrite(&s.m_lock);
    void* pResult;
    if (numSeen != s.m_numObjects &&
        (index = Unk_SplashLookup(&s.m_table, hash)) != 0xffffffffu) {
        pResult = s.m_ppObjects[index];
    } else {
        void* pState = NULL;
        sub_0b29e50(&pState, pCache->m_pDevice, a, b, c, d, f0, f1, f2, e, f, pBorder);
        RECON_ASSERT(s.m_numObjects < 0x10, "m_numSamplerStates < kMaxSamplerStates", s_file,
                     "RequestSamplerState", 0x218);
        s.m_ppObjects[s.m_numObjects] = pState;
        s.m_table.Insert(hash, s.m_numObjects);
        s.m_numObjects++;
        pResult = pState;
    }
    Unk_ReleaseWrite(&s.m_lock);
    return pResult;
}

// @func 0x00b59af0
// Applies two settings to every cached sampler and rebuilds the descriptor array
// (m_pSamplerSharps, allocator context 0x32; the previous array is not freed here).  The assert
// checks the count with '<' like the Request functions, so a full table of 16 samplers fires it
// (original behaviour).  Caller: RenderFrameJob.
void UpdateSamplers(void* pCacheArg, uint32_t b, float a)
{
    Unk_ObjectCache* pCache = (Unk_ObjectCache*)pCacheArg;
    RECON_ASSERT(pCache->m_samplerStates.m_numObjects < 0x10,
                 "m_numSamplerStates < kMaxSamplerStates", s_file, "UpdateSamplers", 0x225);
    Unk_AllocContext context;
    context.field_00 = 0x32;   // [V 0xb59b58]
    pCache->m_pSamplerSharps = (Unk_SSharp*)sub_0c811e0(
        (size_t)pCache->m_samplerStates.m_numObjects * sizeof(Unk_SSharp), &context);
    for (uint32_t i = 0; i < pCache->m_samplerStates.m_numObjects; ++i) {
        sub_0b2a0c0(&pCache->m_samplerStates.m_ppObjects[i], a);
        sub_0b2a0f0(&pCache->m_samplerStates.m_ppObjects[i], b);
        pCache->m_pSamplerSharps[i] = GetSSharp(&pCache->m_samplerStates.m_ppObjects[i]);
    }
}

// @func 0x00b59bf0 sym=_GLOBAL__sub_I_object_cache.cpp
// Static initialiser (init_array slot 0x15554c0): constructs g_1a51360.
