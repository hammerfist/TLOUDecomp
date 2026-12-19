// shared/src/ndlib/render/ngen/const-buffer-mgr.cpp (TU 1328, 0xb61d20..0xb65dfb, 41 functions;
// 29 reconstructed here).  Reconstruction by render-1.  Path from the assert file string.
//
// Constant-buffer pools (Unk_CBufferPool, unk/render.h).  RegisterCBufferInfo adds a reference to
// the buffer for a layout description (creating it on first use, named after the pool's scope);
// sub_0b62550 / sub_0b62660 drop references and release a buffer when its count reaches zero,
// trimming free slots from the end.  sub_0b62760 rebuilds the dirty buffers of a pool: each
// layout variable is filled from the matching named parameter or from its default data.  Two
// global counters track the registered buffers and their bytes; sub_0b62e50 prints and resets the
// per-frame timing counters.  Pools are guarded by a reader/writer lock (bit 63 = writer).
//
// Names with image evidence: RegisterCBufferInfo, CBufferScope (assert function names).
//
// Second pass (render-28): the remaining 12 functions, so all 41 are here.  sub_0b63030 is the
// per-pass pool update whose variables are filled from linked data blocks (s_meshShaderLink
// records); the registry g_1a53ad0 (sub_0b63c70 add / build, sub_0b64580 and sub_0b648a0 release)
// keeps one reference-counted Unk_CBufferInfo per layout key in a 0x4000-slot array with a used
// bitmap and a 4096-bucket splash table (Insert 0xb642b0); g_1a75690 lists every pool
// (sub_0b64bd0 creates the 78 static pools and lists them, sub_0b653d0 frees them).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"           // Unk_SpinLockAcquire / Release (Thread::SleepMs spin lock)
#include "unk/ndlib-util.h"       // Unk_MaterialTable
#include "unk/corelib-memory.h"   // operator new[] overloads, sub_0c81070, Unk_AllocContext
#include "unk/startup.h"          // PushAllocator, PopAllocator, sub_0c7d170, sub_0c84610, g_153d958
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/level.h"            // g_181a770
#include "unk/ndlib-fx.h"         // sub_0b436b0, sub_0b437d0
#include "unk/render.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/const-buffer-mgr.cpp";

static_assert(sizeof(Unk_CBufferPool) == 0x40, "Unk_CBufferPool");
static_assert(sizeof(Unk_CBufferEntry) == 0x38, "Unk_CBufferEntry");
static_assert(sizeof(Unk_CBufferVar) == 0x30, "Unk_CBufferVar");
static_assert(sizeof(Unk_CBufferParam) == 0x18, "Unk_CBufferParam");
static_assert(offsetof(Unk_CBufferPool, m_dirty) == 0x30, "Unk_CBufferPool");
static_assert(offsetof(Unk_CBufferInfo, m_pVars) == 0x20, "Unk_CBufferInfo");

// The registry g_1a53ad0 (0x20838 bytes): a lock, a 4096-bucket splash table and a block whose
// last word is a 0xc0000-byte buffer [V 0xb63b60, 0xb63be0].  File-local overlay; class name
// UNRESOLVED.
struct Unk_CBufferRegistryData
{
    uint64_t m_used[0x100];               // +0x000 used-slot bitmap, one bit per entry [V 0xb63dc0]
    void*    m_pBuffer;                   // +0x800 (registry +0x20830) Unk_CBufferRegistryEntry[0x4000]
};
// One registry slot (0x30 bytes): the layout and its reference count [V 0xb63e3c, 0xb64699].
struct Unk_CBufferRegistryEntry
{
    Unk_CBufferInfo m_info;               // +0x00
    uint32_t        m_refCount;           // +0x28
    uint8_t         m_2c[4];
};
static_assert(sizeof(Unk_CBufferRegistryEntry) == 0x30, "Unk_CBufferRegistryEntry");
struct Unk_CBufferRegistry
{
    Unk_CBufferRegistry();                // 0xb63b60

    volatile int64_t        m_lock;       // +0x00000
    uint64_t                m_08;
    uint64_t                m_10;         // +0x00010 cleared by the constructor
    uint64_t                m_18;
    Unk_SplashTable<12>     m_table;      // +0x00020
    Unk_CBufferRegistryData m_data;       // +0x20030
};
static_assert(offsetof(Unk_CBufferRegistry, m_data.m_pBuffer) == 0x20830, "Unk_CBufferRegistry");

// g_1a75690 (constructor 0xb64bb0): the list of all pools (0x50 pointers allocated by
// sub_0b64bd0), its count, a spin lock and a pointer.  File-local overlay.
struct Unk_1a75690
{
    Unk_1a75690();                        // 0xb64bb0

    Unk_CBufferPool** m_00;               // +0x00 pools [V 0xb65390]
    uint32_t          m_08;               // +0x08 pool count
    uint32_t         m_0c;
    volatile int64_t m_lock;              // +0x10
    uint64_t         m_18;
    void*            m_20;                // +0x20
};

// Eight (count, ...) lists cleared by sub_0b63b20 (0x18 bytes each).  Type name UNRESOLVED.
struct Unk_CBufferBindList
{
    uint32_t m_count;
    uint8_t  m_04[0x14];
};

Unk_CBufferRegistry g_1a53ad0;
Unk_CBufferPool     g_1a74310;
Unk_CBufferPool     g_1a74350[0x4c];
Unk_CBufferPool     g_1a75650;
Unk_1a75690         g_1a75690;
Unk_CBufferCounter  g_1a756c0;
Unk_CBufferCounter  g_1a756d0;
Unk_CBufferCounter  g_1a756e0;

static const char s_splashFile[] = ".\\ndlib/util/splash.h";

// ---------------------------------------------------------------------------
// Inlined helpers
// ---------------------------------------------------------------------------

static inline void Unk_PoolAcquireRead(Unk_CBufferPool* pPool)
{
    for (;;) {
        const int64_t cur = pPool->m_lock & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(&pPool->m_lock, cur, cur + 1) == cur)
            break;
    }
    _mm_lfence();
}

static inline void Unk_PoolReleaseRead(Unk_CBufferPool* pPool)
{
    _mm_sfence();
    __sync_fetch_and_sub(&pPool->m_lock, (int64_t)1);
}

static inline void Unk_PoolAcquireWrite(Unk_CBufferPool* pPool)
{
    while (__sync_val_compare_and_swap(&pPool->m_lock, (int64_t)0, (int64_t)INT64_MIN) != 0) {
    }
    _mm_lfence();
}

static inline void Unk_PoolReleaseWrite(Unk_CBufferPool* pPool)
{
    _mm_sfence();
    __sync_lock_test_and_set(&pPool->m_lock, (int64_t)0);
}

// Index of the used slot with this key, or -1.
static inline uint32_t Unk_PoolFind(const Unk_CBufferPool* pPool, uint32_t keyHi, uint32_t keyLo)
{
    for (uint64_t i = 0; i < pPool->m_count; ++i) {
        if (pPool->m_pEntries[i].m_keyHi == keyHi && pPool->m_pEntries[i].m_keyLo == keyLo)
            return (uint32_t)i;
    }
    return 0xffffffffu;
}

// After freeing the last slot, drop the free slots at the end.
static inline void Unk_PoolTrim(Unk_CBufferPool* pPool, uint32_t index)
{
    uint32_t last = pPool->m_count - 1;
    if (index == last && pPool->m_count != 0) {
        while (pPool->m_pEntries[last].m_keyHi == 0) {
            pPool->m_count = last;
            if (--last == 0xffffffffu)
                break;
        }
    }
}

// Release every used slot (the body of sub_0b62100, inlined in sub_0b621d0).  Keys and reference
// counts are left as they are (original behaviour).
static inline void Unk_PoolReleaseAll(Unk_CBufferPool* pPool)
{
    Unk_PoolAcquireWrite(pPool);
    uint32_t count = pPool->m_count;
    if (count != 0) {
        for (uint32_t i = 0; i < count; ++i) {
            if (pPool->m_pEntries[i].m_keyHi != 0) {
                sub_0b43570(&pPool->m_pEntries[i].m_pBuffer);
                pPool->m_pEntries[i].m_08 = NULL;
                __sync_fetch_and_sub(&g_1a756c0.m_value,
                                     (int64_t)pPool->m_pEntries[i].m_pInfo->m_size);
                count = pPool->m_count;
            }
        }
    }
    __sync_fetch_and_sub(&g_1a756d0.m_value, (int64_t)count);
    pPool->m_count = 0;
    Unk_PoolReleaseWrite(pPool);
}

// Mark every slot dirty (the body of sub_0b63ae0, inlined in sub_0b65c60).
static inline void Unk_PoolMarkAllDirty(Unk_CBufferPool* pPool)
{
    for (uint64_t i = 0; i < pPool->m_count; ++i)
        pPool->m_pEntries[i].m_dirty = true;
    pPool->m_dirty = true;
}

static inline bool Unk_StrEqual(const char* a, const char* b)
{
    for (;;) {
        if (*a != *b)
            return false;
        if (*a == 0)
            return true;
        ++a;
        ++b;
    }
}

// Copy one variable: memcpy above 0x40 bytes, otherwise dwords or qwords.
static inline void Unk_CopyVar(uint8_t* pDst, const void* pSrc, int32_t size)
{
    if (size > 0x40) {
        memcpy(pDst, pSrc, size);
    } else if (size & 7) {
        const int32_t n = size >> 2;
        for (int32_t i = 0; i < n; ++i)
            ((uint32_t*)pDst)[i] = ((const uint32_t*)pSrc)[i];
    } else {
        const int32_t n = size >> 3;
        for (int32_t i = 0; i < n; ++i)
            ((uint64_t*)pDst)[i] = ((const uint64_t*)pSrc)[i];
    }
}

// Fields of Unk_CBufferInfo and Unk_CBufferVar that the shared structs leave as padding
// (render-1's declarations; the offsets are the ones material.cpp reads too).
static inline uint32_t& InfoScope(Unk_CBufferInfo* p) { return *(uint32_t*)((uint8_t*)p + 0x08); }
static inline uint32_t& InfoFlags(Unk_CBufferInfo* p) { return *(uint32_t*)((uint8_t*)p + 0x14); }
static inline uint32_t& InfoType(Unk_CBufferInfo* p) { return *(uint32_t*)((uint8_t*)p + 0x18); }
// +0x08 pooled debug name, +0x18 / +0x24 words, +0x28 linked s_meshShaderLink record [V 0xb64118].
static inline char*& VarDebugName(Unk_CBufferVar* v) { return *(char**)((uint8_t*)v + 0x08); }
static inline uint32_t& VarWord18(Unk_CBufferVar* v) { return *(uint32_t*)((uint8_t*)v + 0x18); }
static inline uint32_t& VarId(Unk_CBufferVar* v) { return *(uint32_t*)((uint8_t*)v + 0x24); }
static inline const Unk_MeshShaderLink*& VarLink(Unk_CBufferVar* v)
{
    return *(const Unk_MeshShaderLink**)((uint8_t*)v + 0x28);
}
// Unk_MeshShaderLink +0x14 (bytes of the linked value, inside pad_14) and +0x18 (flags OR-ed into
// the layout) [V 0xb631e8, 0xb640e8].
static inline uint32_t LinkSize(const Unk_MeshShaderLink* l)
{
    return *(const uint32_t*)((const uint8_t*)l + 0x14);
}
static inline uint32_t LinkFlags(const Unk_MeshShaderLink* l)
{
    return *(const uint32_t*)((const uint8_t*)l + 0x18);
}
// Unk_NgenParamDesc +0x10 / +0x14 (inside pad_10) [V 0xb64106].
static inline uint32_t ParamWord(const Unk_NgenParamDesc* d, uint32_t off)
{
    return *(const uint32_t*)((const uint8_t*)d + off);
}

static inline Unk_CBufferRegistryEntry* RegistryEntries(Unk_CBufferRegistry* pRegistry)
{
    return (Unk_CBufferRegistryEntry*)pRegistry->m_data.m_pBuffer;
}

// The splash.h lookup (same body as in object-cache.cpp): the value stored with a key, or m_empty.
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

// The splash.h remove, inlined in sub_0b64580 / sub_0b648a0: the first slot holding the key in
// the first bucket, else in the second, gets m_empty and key 0 [V 0xb64795..0xb6488a].
template <int kBits>
static inline void Unk_SplashRemove(Unk_SplashTable<kBits>* pTable, uint32_t key)
{
    typename Unk_SplashTable<kBits>::Bucket& b0 =
        pTable->m_buckets[(pTable->m_mul0 * key) >> (32 - kBits)];
    for (int s = 0; s < 4; ++s) {
        if (b0.m_keys[s] == key) {
            b0.m_values[s] = pTable->m_empty;
            b0.m_keys[s] = 0;
            pTable->m_count--;
            return;
        }
    }
    typename Unk_SplashTable<kBits>::Bucket& b1 =
        pTable->m_buckets[(pTable->m_mul1 * key) >> (32 - kBits)];
    for (int s = 0; s < 4; ++s) {
        if (b1.m_keys[s] == key) {
            b1.m_values[s] = pTable->m_empty;
            b1.m_keys[s] = 0;
            pTable->m_count--;
            return;
        }
    }
}

// Frees a registry slot's variables (pooled names, default values) and the variable array
// [V 0xb646a3..0xb6478c].  Default values are freed but their pointers are left in place.
static inline __attribute__((always_inline)) void Unk_RegistryFreeEntry(Unk_CBufferRegistryEntry* pEntry)
{
    for (uint32_t i = 0; i < pEntry->m_info.m_numVars; ++i) {
        sub_0b3aa10(pEntry->m_info.m_pVars[i].m_pName);
        pEntry->m_info.m_pVars[i].m_pName = NULL;
        sub_0b3aa40(VarDebugName(&pEntry->m_info.m_pVars[i]));
        VarDebugName(&pEntry->m_info.m_pVars[i]) = NULL;
        if (pEntry->m_info.m_pVars[i].m_pDefault != NULL) {
            sub_0c7cfe0("", 0, "");
            Unk_AllocContext ctx;
            ctx.field_00 = 0x2e;
            sub_0c7e290(&ctx);
            if (pEntry->m_info.m_pVars[i].m_pDefault != NULL)
                sub_0c81070((void*)pEntry->m_info.m_pVars[i].m_pDefault);
        }
    }
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = 0x2e;
    sub_0c7e290(&ctx);
    if (pEntry->m_info.m_pVars != NULL)
        sub_0c81070(pEntry->m_info.m_pVars);
    pEntry->m_info.m_pVars = NULL;
}

// The tail shared by the two registry releases: free the slot, drop the key, clear the used bit.
static inline __attribute__((always_inline)) void Unk_RegistryRelease(Unk_CBufferRegistry* pRegistry, uint32_t index,
                                       Unk_CBufferRegistryEntry* pEntry, uint32_t key)
{
    Unk_RegistryFreeEntry(pEntry);
    Unk_SplashRemove(&pRegistry->m_table, key);
    pRegistry->m_data.m_used[index >> 6] &= ~(1ull << (index & 63));
}

// Adds a pool to the list unless it is already there (the body of sub_0b65320).
static inline void Unk_PoolListAdd(Unk_1a75690* pList, Unk_CBufferPool* pPool)
{
    Unk_SpinLockAcquire(&pList->m_lock);
    const uint32_t count = pList->m_08;
    bool found = false;
    for (uint32_t i = 0; i < count; ++i) {
        if (pList->m_00[i] == pPool) {
            found = true;
            break;
        }
    }
    if (!found) {
        pList->m_00[count] = pPool;
        pList->m_08 = count + 1;
    }
    Unk_SpinLockRelease(&pList->m_lock);
}

// ---------------------------------------------------------------------------

// @func 0x00b61d20 sym=_ZL11sub_0b61d20PcmPKcz
// @func 0x00b61de0 sym=_ZL11sub_0b61de0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b61d20, sub_0b61de0)

// @func 0x00b61f00
// True for 1, 4, 7 and 8 (bit mask 0xc9 over v - 1).  No direct callers.
bool sub_0b61f00(uint32_t v)
{
    switch (v) {
    case 1:
    case 4:
    case 7:
    case 8:
        return true;
    default:
        return false;
    }
}

// @func 0x00b61f20
// Scope from its name id.  The id-to-string conversion of the message is compiled out ("").
void CBufferScope(uint32_t* pScope, uint32_t nameId)
{
    switch ((int32_t)nameId) {
    case (int32_t)0x27e5a0d9u: *pScope = 0; return;   // Global
    case (int32_t)0x460911b9u: *pScope = 1; return;   // View
    case (int32_t)0x01f21598u: *pScope = 2; return;   // Material
    case (int32_t)0x6bbcf890u: *pScope = 3; return;   // Instance
    case (int32_t)0xce69e74cu: *pScope = 4; return;   // InstanceFrame
    case (int32_t)0xf25e9b07u: *pScope = 5; return;   // SubInstance
    case (int32_t)0x8d170e75u: *pScope = 6; return;   // LightEnv
    case (int32_t)0x446945feu: *pScope = 7; return;   // VertexStream
    default:
        RECON_ASSERTF(false, NULL, s_file, "CBufferScope", 0x50,
                      "Unknown constant buffer scope (%s)!", "");
        return;
    }
}

// @func 0x00b62020 sym=_ZN15Unk_CBufferPoolC2Ev
Unk_CBufferPool::Unk_CBufferPool()
{
    m_pEntries = NULL;
    m_count = 0;
    m_capacity = 0;
    m_scope = 0;
    __sync_lock_test_and_set(&m_lock, (int64_t)0);
}

// @func 0x00b62040
// Allocates the slots: from the default heap, unless the current allocator is the one for
// context 5, in which case from context 0x37 with 16-byte alignment.
void sub_0b62040(Unk_CBufferPool* pPool, uint32_t scope, uint32_t capacity)
{
    pPool->m_scope = scope;
    pPool->m_count = 0;
    pPool->m_capacity = capacity;
    Unk_Allocator* pCurrent = sub_0c7d340();
    Unk_AllocContext context5;
    context5.field_00 = 5;
    Unk_CBufferEntry* pEntries;
    if (pCurrent != sub_0c7d170(&context5)) {
        pEntries = capacity != 0 ? new Unk_CBufferEntry[capacity] : NULL;
    } else {
        pEntries = NULL;
        if (capacity != 0) {
            Unk_AllocContext context;
            context.field_00 = 0x37;   // [V 0xb620c3]
            pEntries = new (&context, 16u) Unk_CBufferEntry[capacity];
        }
    }
    pPool->m_pEntries = pEntries;
}

// @func 0x00b62100
// Releases every buffer; the slots keep their keys.  Callers: sub_08c7950, sub_08cd700.
void sub_0b62100(Unk_CBufferPool* pPool)
{
    Unk_PoolReleaseAll(pPool);
}

// @func 0x00b621b0
// Relocates the slot array when it lies in [pLo, pHi).
void sub_0b621b0(Unk_CBufferPool* pPool, intptr_t delta, char* pLo, char* pHi)
{
    char* q = (char*)pPool->m_pEntries;
    if (q < pHi && q >= pLo && q)
        pPool->m_pEntries = (Unk_CBufferEntry*)(q + delta);
}

// @func 0x00b621d0
// sub_0b62100, then frees the slot array.
void sub_0b621d0(Unk_CBufferPool* pPool)
{
    Unk_PoolReleaseAll(pPool);
    if (pPool->m_pEntries != NULL)
        sub_0c81070(pPool->m_pEntries);
    pPool->m_pEntries = NULL;
}

// @func 0x00b622a0
// A loop over the used slots with an empty body (the body is compiled out in this build).
void sub_0b622a0(Unk_CBufferPool* pPool)
{
    const uint64_t count = pPool->m_count;
    for (uint64_t i = 0; i < count; ++i) {
        // UNRESOLVED: no statement of the loop body survives in the image.
    }
}

// @func 0x00b622f0
void RegisterCBufferInfo(Unk_CBufferPool* pPool, void* pDevice, const Unk_CBufferInfo* pInfo,
                         uint32_t a, void* b)
{
    Unk_PoolAcquireWrite(pPool);
    const uint64_t key = *(const uint64_t*)pInfo;
    uint32_t index = Unk_PoolFind(pPool, pInfo->m_keyHi, (uint32_t)key);
    if (index != 0xffffffffu) {
        pPool->m_pEntries[index].m_refCount++;
        Unk_PoolReleaseWrite(pPool);
        return;
    }

    pPool->m_dirty = true;
    uint32_t slot = pPool->m_count;
    for (uint64_t i = 0; i < pPool->m_count; ++i) {
        if (pPool->m_pEntries[i].m_keyHi == 0) {
            slot = (uint32_t)i;
            break;
        }
    }
    Unk_CBufferEntry& e = pPool->m_pEntries[(int32_t)slot];
    e.m_pInfo = pInfo;
    e.m_keyLo = (uint32_t)key;
    e.m_keyHi = (uint32_t)(key >> 32);
    e.m_refCount = 1;
    e.m_dirty = true;
    uint32_t memType = 0x2f;   // [V 0xb62402]
    e.m_pBuffer = sub_0b49490(pDevice, &memType, pInfo->m_size, (uint16_t)a, NULL);
    e.m_08 = NULL;
    e.m_18 = b;
    e.m_30 = a;

    const char* pName;
    switch (pPool->m_scope) {
    case 0: pName = "Global ConstantBuffer"; break;
    case 1: pName = "View ConstantBuffer"; break;
    case 2: pName = "Material ConstantBuffer"; break;
    case 3: pName = "Instance ConstantBuffer"; break;
    case 4: pName = "InstanceFrame ConstantBuffer"; break;
    case 5: pName = "SubInstance ConstantBuffer"; break;
    case 6: pName = "LightEnv ConstantBuffer"; break;
    case 7: pName = "VertexStream ConstantBuffer"; break;
    default:
        pName = NULL;
        RECON_ASSERTF(false, NULL, s_file, "RegisterCBufferInfo", 0xf1,
                      "Unknown CBuffer::Scope value %d", pPool->m_scope);
        break;
    }
    if (pName != NULL)
        sub_0b2db90(&e, pName);

    if (slot == pPool->m_count)
        pPool->m_count = slot + 1;
    __sync_fetch_and_add(&g_1a756c0.m_value, (int64_t)pInfo->m_size);
    __sync_fetch_and_add(&g_1a756d0.m_value, (int64_t)1);
    Unk_PoolReleaseWrite(pPool);
}

// @func 0x00b62550
// Drops one reference; the buffer is released at zero.  Callers: sub_0b68140,
// UnregisterConstantBuffers.
void sub_0b62550(Unk_CBufferPool* pPool, const Unk_CBufferInfo* pInfo)
{
    Unk_PoolAcquireWrite(pPool);
    if (pPool->m_count != 0) {
        const uint32_t index = Unk_PoolFind(pPool, pInfo->m_keyHi, pInfo->m_keyLo);
        if (index != 0xffffffffu) {
            Unk_CBufferEntry& e = pPool->m_pEntries[index];
            if (--e.m_refCount == 0) {
                e.m_keyHi = 0;
                sub_0b43570(&e.m_pBuffer);
                pPool->m_pEntries[index].m_08 = NULL;
                Unk_PoolTrim(pPool, index);
                __sync_fetch_and_sub(&g_1a756c0.m_value, (int64_t)pInfo->m_size);
                __sync_fetch_and_sub(&g_1a756d0.m_value, (int64_t)1);
            }
        }
    }
    Unk_PoolReleaseWrite(pPool);
}

// @func 0x00b62660
// Adds delta to the reference count of a key; the buffer is released at zero.
void sub_0b62660(Unk_CBufferPool* pPool, uint32_t keyHi, uint32_t keyLo, int32_t delta)
{
    Unk_PoolAcquireWrite(pPool);
    if (pPool->m_count != 0) {
        const uint32_t index = Unk_PoolFind(pPool, keyHi, keyLo);
        if (index != 0xffffffffu) {
            Unk_CBufferEntry& e = pPool->m_pEntries[index];
            e.m_refCount += delta;
            if (e.m_refCount == 0) {
                e.m_keyHi = 0;
                sub_0b43570(&e.m_pBuffer);
                pPool->m_pEntries[index].m_08 = NULL;
                Unk_PoolTrim(pPool, index);
                __sync_fetch_and_sub(&g_1a756c0.m_value,
                                     (int64_t)pPool->m_pEntries[index].m_pInfo->m_size);
                __sync_fetch_and_sub(&g_1a756d0.m_value, (int64_t)1);
            }
        }
    }
    Unk_PoolReleaseWrite(pPool);
}

// @func 0x00b62760
// Rebuilds the buffers of a pool (only the dirty ones when onlyDirty, and nothing when the pool
// is clean).  sub_0b308e0 / sub_0b308f0 bracket the updates unless the context byte +0xe888 is
// set or there is no context.  The pool's dirty flag is cleared under the read lock.
void sub_0b62760(Unk_CBufferPool* pPool, Unk_GfxContext* pCtx, const Unk_CBufferParam* pParams,
                 uint32_t numParams, bool onlyDirty)
{
    bool noBracket = true;
    if (pCtx != NULL)
        noBracket = ((const uint8_t*)pCtx)[0xe888] != 0;
    if (onlyDirty && !pPool->m_dirty)
        return;

    Unk_PoolAcquireRead(pPool);
    bool began = false;
    for (uint32_t i = 0; i < pPool->m_count; ++i) {
        Unk_CBufferEntry* pEntry = &pPool->m_pEntries[i];
        if (pEntry->m_keyHi == 0)
            continue;
        if (onlyDirty && !pEntry->m_dirty)
            continue;
        if (!began && !noBracket) {
            sub_0b308e0(pCtx);
            began = true;
            pEntry = &pPool->m_pEntries[i];
        }
        const Unk_CBufferInfo* pInfo = pEntry->m_pInfo;
        uint8_t* pData = (uint8_t*)sub_0b436b0(&pEntry->m_pBuffer, pInfo->m_size, &pEntry->m_08);
        pPool->m_pEntries[i].m_dirty = false;
        for (uint32_t v = 0; v < pInfo->m_numVars; ++v) {
            const Unk_CBufferVar& var = pInfo->m_pVars[v];
            uint8_t* pDst = pData + var.m_offset;
            const void* pSrc = NULL;
            if (numParams != 0 && var.m_pName != NULL) {
                for (uint64_t k = 0; k < numParams; ++k) {
                    if (Unk_StrEqual(var.m_pName, pParams[k].m_pName) &&
                        (uint64_t)(uint32_t)var.m_size == (uint64_t)((int64_t)pParams[k].m_numDwords * 4)) {
                        pSrc = pParams[k].m_pData;
                        break;
                    }
                }
            }
            if (pSrc == NULL) {
                pSrc = var.m_pDefault;
                if (pSrc == NULL)
                    continue;
            }
            Unk_CopyVar(pDst, pSrc, var.m_size);
        }
        sub_0b437d0(&pEntry->m_pBuffer, pCtx, pData, pInfo->m_size);
    }
    if (began && !noBracket)
        sub_0b308f0(pCtx);
    pPool->m_dirty = false;
    Unk_PoolReleaseRead(pPool);
}

// @func 0x00b62e50
// When render option byte +0x35c is set, prints the frame's timing counters in milliseconds
// ('RingAlloc' is always 0.0); then resets them.  Caller: sub_0a95470.
void sub_0b62e50(void)
{
    if (g_181a770[0x35c]) {
        const double toMs = 1.0 / (double)g_153d958;
        const double update    = (double)g_1a756e0.m_value * toMs * 1000.0;
        const double prep4Draw = toMs * (double)g_1a756f0.m_value * 1000.0;
        const double render    = toMs * (double)g_1a75a20.m_value * 1000.0;
        const double drawCall  = toMs * (double)g_1a75a30.m_value * 1000.0;
        const double applyTech = toMs * (double)g_1a75a40.m_value * 1000.0;
        const double vbf       = toMs * (double)g_1a75a50.m_value * 1000.0;
        const double state     = toMs * (double)g_1a75720.m_value * 1000.0;
        const double shader    = toMs * (double)g_1a75710.m_value * 1000.0;
        sub_0c84610(2);
        sub_0c84640("Update    %.4f\nPrep4Draw %.4f\nRender    %.4f\nDrawCall  %.4f\n"
                    "ApplyTech %.4f\nVBf       %.4f\nState     %.4f\nShader    %.4f\n"
                    "RingAlloc %.4f\n",
                    update, prep4Draw, render, drawCall, applyTech, vbf, state, shader, 0.0);
    }
    __sync_lock_test_and_set(&g_1a756e0.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a756f0.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75a30.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75a20.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75a40.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75a50.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75720.m_value, (int64_t)0);
    __sync_lock_test_and_set(&g_1a75710.m_value, (int64_t)0);
}

// @func 0x00b63030
// Rebuilds the buffers of a pool (only the dirty ones when onlyDirty, and nothing when the pool
// is clean), like sub_0b62760, but each variable is filled from its linked record
// (s_meshShaderLink, Unk_CBufferVar +0x28): a record with source 0 reads data block
// m_blockType of pBlocksA, source 1 of pBlocksB, at m_offset, at most min(variable, record)
// bytes; otherwise the default data is copied.  The buffer handle is copied to a local before
// mapping.  The declaration (unk/ndlib-gui.h) types the pool as a byte pointer.
void sub_0b63030(uint8_t* pObj, Unk_GfxContext* pCtx, const void* p, void* q, bool onlyDirty)
{
    Unk_CBufferPool* pPool = (Unk_CBufferPool*)pObj;
    const void* const* pBlocksA = (const void* const*)p;
    const void* const* pBlocksB = (const void* const*)q;
    if (onlyDirty && !pPool->m_dirty)
        return;

    Unk_PoolAcquireRead(pPool);
    bool noBracket = true;
    if (pCtx != NULL)
        noBracket = ((const uint8_t*)pCtx)[0xe888] != 0;
    bool began = false;
    for (uint32_t i = 0; i < pPool->m_count; ++i) {
        if (pPool->m_pEntries[i].m_keyHi == 0)
            continue;
        if (onlyDirty && !pPool->m_pEntries[i].m_dirty)
            continue;
        if (!(began | noBracket)) {
            sub_0b308e0(pCtx);
            began = true;
        }
        void* pBuffer = pPool->m_pEntries[i].m_pBuffer;
        const Unk_CBufferInfo* pInfo = pPool->m_pEntries[i].m_pInfo;
        uint8_t* pData = (uint8_t*)sub_0b436b0(&pBuffer, pInfo->m_size, &pPool->m_pEntries[i].m_08);
        pPool->m_pEntries[i].m_dirty = false;
        for (uint32_t v = 0; v < pInfo->m_numVars; ++v) {
            Unk_CBufferVar* pVar = &pInfo->m_pVars[v];
            uint8_t* pDst = pData + pVar->m_offset;
            const Unk_MeshShaderLink* pLink = VarLink(pVar);
            const void* const* pBlocks = NULL;
            if (pLink != NULL) {
                if (pLink->m_1c == 0)
                    pBlocks = pBlocksA;
                else if (pLink->m_1c == 1)
                    pBlocks = pBlocksB;
            }
            if (pBlocks != NULL) {
                const uint8_t* pBlock = (const uint8_t*)pBlocks[pLink->m_blockType];
                if (pBlock != NULL) {
                    uint32_t n = LinkSize(pLink);
                    if ((uint32_t)pVar->m_size < n)
                        n = (uint32_t)pVar->m_size;
                    Unk_CopyVar(pDst, pBlock + pLink->m_offset, (int32_t)n);
                    continue;
                }
            }
            if (pVar->m_pDefault != NULL)
                Unk_CopyVar(pDst, pVar->m_pDefault, pVar->m_size);
        }
        sub_0b437d0(&pBuffer, pCtx, pData, pInfo->m_size);
    }
    if (began && !noBracket)
        sub_0b308f0(pCtx);
    pPool->m_dirty = false;
    Unk_PoolReleaseRead(pPool);
}

// @func 0x00b63aa0
// Marks the slots whose key high word matches (and the pool) dirty.
void sub_0b63aa0(Unk_CBufferPool* pPool, uint32_t keyHi)
{
    for (uint64_t i = 0; i < pPool->m_count; ++i) {
        if (pPool->m_pEntries[i].m_keyHi == keyHi) {
            pPool->m_pEntries[i].m_dirty = true;
            pPool->m_dirty = true;
        }
    }
}

// @func 0x00b63ae0
void sub_0b63ae0(Unk_CBufferPool* pPool)
{
    // Q14: Use this loop form to match the index and address calculation.
    for (uint64_t i = 0; i < pPool->m_count; ++i)
        pPool->m_pEntries[i].m_dirty = true;
    pPool->m_dirty = true;
}

// @func 0x00b63b20
// Clears the counts of eight lists.
void sub_0b63b20(Unk_CBufferBindList* pLists)
{
    for (int i = 0; i < 8; ++i)
        pLists[i].m_count = 0;
}

// The registry constructor body (emitted at 0xb63b60 and inlined in the static initialiser).
static inline void Unk_InitRegistry(Unk_CBufferRegistry* pRegistry)
{
    __sync_lock_test_and_set(&pRegistry->m_lock, (int64_t)0);
    pRegistry->m_10 = 0;
    Unk_SplashTable<12>& t = pRegistry->m_table;
    t.m_empty = 0xffffffffu;
    for (int i = 0; i < (1 << 12); ++i) {
        for (int s = 0; s < 4; ++s) {
            t.m_buckets[i].m_values[s] = 0xffffffffu;
            t.m_buckets[i].m_keys[s] = 0;
        }
    }
    t.m_count = 0;
    t.m_mul0 = 0x9e3779b1u;
    t.m_mul1 = 0x811c9dc5u;
    memset(&pRegistry->m_data, 0, sizeof(pRegistry->m_data));
}

// @func 0x00b63b60 sym=_ZN19Unk_CBufferRegistryC2Ev
Unk_CBufferRegistry::Unk_CBufferRegistry()
{
    Unk_InitRegistry(this);
}

// @func 0x00b63be0
// Allocates the registry's 0xc0000-byte buffer (context 0x37, 16-byte aligned).
// Caller: sub_0a86a90.
void sub_0b63be0(Unk_CBufferRegistry* pRegistry)
{
    Unk_AllocContext pushContext;
    pushContext.field_00 = 0x37;
    PushAllocator(&pushContext, "", 0, "");
    Unk_AllocContext context;
    context.field_00 = 0x37;
    pRegistry->m_data.m_pBuffer = sub_0c812c0(0xc0000, &context, 0x10);
    PopAllocator();
}

// @func 0x00b63c40
void sub_0b63c40(Unk_CBufferRegistry* pRegistry)
{
    if (pRegistry->m_data.m_pBuffer != NULL)
        sub_0c81070(pRegistry->m_data.m_pBuffer);
    pRegistry->m_data.m_pBuffer = NULL;
}

// @func 0x00b63c70
// Adds a reference to the registry's layout for a constant-buffer description and returns it
// (NULL for no description).  On first use the layout is built in the first free slot: key,
// scope (CBufferScope, inlined), size and type from the description, and one variable per
// parameter.  A parameter with names is linked to its s_meshShaderLink record (a parameter whose
// record is missing gets a cleared variable); a parameter without names gets a default value
// (CreateDefaultValue).  When no slot is free, the index is -1 and the used-bit store goes out of
// range (original behaviour).
Unk_CBufferInfo* sub_0b63c70(Unk_CBufferRegistry* pRegistry, const Unk_NgenStringTable* pTable,
                             const Unk_CBufferDesc* pDesc, bool unused3, bool binary,
                             void* unused5, void* unused6)
{
    (void)unused3;
    (void)unused5;
    (void)unused6;
    Unk_CBufferInfo* pResult = NULL;
    Unk_SpinLockAcquire(&pRegistry->m_lock);
    if (pDesc == NULL)
        goto unlock;
    {
        const uint32_t found = Unk_SplashLookup(&pRegistry->m_table, pDesc->m_keyLo);
        if (found != 0xffffffffu) {
            Unk_CBufferRegistryEntry* pEntry = &RegistryEntries(pRegistry)[found];
            pEntry->m_refCount++;
            pResult = &pEntry->m_info;
            goto unlock;
        }

        uint64_t index = ~0ull;
        for (uint64_t w = 0; w < 0x100; ++w) {
            const uint64_t bits = pRegistry->m_data.m_used[w];
            const uint64_t lowestFree = ~bits & (bits + 1);
            if (lowestFree != 0) {
                index = (w << 6 | 0x3f) - (uint64_t)__builtin_clzll(lowestFree);
                break;
            }
        }
        pRegistry->m_data.m_used[index >> 6] |= 1ull << (index & 63);
        Unk_1a7a090* pLinks = sub_0b965d0();

        Unk_CBufferRegistryEntry* pEntries = RegistryEntries(pRegistry);
        Unk_CBufferInfo* pInfo = &pEntries[index].m_info;
        pEntries[index].m_refCount = 1;
        pInfo->m_keyLo = pDesc->m_keyLo;
        pInfo->m_keyHi = pDesc->m_keyHi;
        uint32_t scope;   // left unset by an unknown scope (original behaviour)
        CBufferScope(&scope, pDesc->m_scopeNameId);
        InfoScope(pInfo) = scope;
        pInfo->m_size = pDesc->m_size;
        pInfo->m_numVars = pDesc->m_numParams;
        InfoFlags(pInfo) = 0;
        InfoType(pInfo) = pDesc->m_type;

        Unk_AllocContext varCtx;
        varCtx.field_00 = 0x2e;
        Unk_CBufferVar* pVars = new (&varCtx, 16u) Unk_CBufferVar[pDesc->m_numParams];
        pInfo->m_pVars = pVars;
        for (uint32_t i = 0; i < (uint32_t)pDesc->m_numParams; ++i) {
            const Unk_NgenParamDesc* d = &pDesc->m_pParams[i];
            Unk_CBufferVar* pVar = &pInfo->m_pVars[i];
            Unk_NgenParamName name;
            name.m_00 = NULL;
            name.m_08 = NULL;
            sub_0b66220(&name, pTable, d);
            const Unk_MeshShaderLink* pLink = NULL;
            if (name.m_00 != NULL || name.m_08 != NULL) {
                pLink = pLinks->Find(sub_0b66130(&name));
                if (pLink == NULL) {
                    memset(pVar, 0, sizeof(*pVar));
                    continue;
                }
                InfoFlags(pInfo) |= LinkFlags(pLink);
            }
            VarWord18(pVar) = ParamWord(d, 0x10);
            pVar->m_offset = (int32_t)ParamWord(d, 0x14);
            pVar->m_size = (int32_t)d->m_18;
            VarId(pVar) = sub_0b66080(&name);
            VarLink(pVar) = pLink;
            Unk_AllocContext nameCtx;
            nameCtx.field_00 = 0x2e;
            pVar->m_pName = sub_0b3a9e0(d->m_00 < pTable->m_00 ? pTable->m_08[d->m_00]
                                                               : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#",
                                        &nameCtx);
            Unk_AllocContext debugCtx;
            debugCtx.field_00 = 8;
            VarDebugName(pVar) = sub_0b3aa30(name.m_08, &debugCtx);
            if (sub_0b66270(&name) && (int32_t)d->m_18 > 0) {
                Unk_AllocContext defCtx;
                defCtx.field_00 = 0x2e;
                uint8_t* pDefault = new (&defCtx, 16u) uint8_t[(int32_t)d->m_18];
                CreateDefaultValue(&name, pTable, pDefault, (uint64_t)(int64_t)(int32_t)d->m_18,
                                   binary, d, NULL, 0);
                pVar->m_pDefault = pDefault;
            } else {
                pVar->m_pDefault = NULL;
            }
        }
        pRegistry->m_table.Insert(pDesc->m_keyLo, (uint32_t)index);
        pResult = pInfo;
    }
unlock:
    Unk_SpinLockRelease(&pRegistry->m_lock);
    return pResult;
}

// @func 0x00b642b0 sym=_ZN15Unk_SplashTableILi12EE6InsertEjj
// The splash.h Insert for the registry's 4096-bucket table: the same template body as in
// object-cache.cpp (emitted there for 256, 8 and 4 buckets), repeated here because the template
// is defined in that .cpp.  Cuckoo insert; an existing key must carry the same payload.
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

template bool Unk_SplashTable<12>::Insert(uint32_t, uint32_t);

// @func 0x00b64580
// Drops one reference to the layout with the info's key; at zero the slot is freed (variables,
// names, defaults), the key removed from the table and the used bit cleared.  Caller
// sub_0b67ce0.  The shared declaration returns void*; the image returns nothing (rax holds the
// lock word swapped out by the release): INFERRED NULL here, no caller reads it.
void* sub_0b64580(Unk_CBufferRegistry* pRegistry, const Unk_CBufferInfo* pInfo)
{
    Unk_SpinLockAcquire(&pRegistry->m_lock);
    if (pInfo != NULL) {
        const uint32_t index = Unk_SplashLookup(&pRegistry->m_table, pInfo->m_keyLo);
        Unk_CBufferRegistryEntry* pEntry = &RegistryEntries(pRegistry)[index];
        if (--pEntry->m_refCount == 0)
            Unk_RegistryRelease(pRegistry, index, pEntry, pInfo->m_keyLo);
    }
    Unk_SpinLockRelease(&pRegistry->m_lock);
    return NULL;
}

// @func 0x00b648a0
// Adds delta to the reference count of the layout with this key; at zero it is released as in
// sub_0b64580.  Caller sub_0b65a10.
void sub_0b648a0(Unk_CBufferRegistry* pRegistry, uint32_t key, int32_t delta)
{
    Unk_SpinLockAcquire(&pRegistry->m_lock);
    const uint32_t index = Unk_SplashLookup(&pRegistry->m_table, key);
    Unk_CBufferRegistryEntry* pEntry = &RegistryEntries(pRegistry)[index];
    pEntry->m_refCount += delta;
    if (pEntry->m_refCount == 0)
        Unk_RegistryRelease(pRegistry, index, pEntry, key);
    Unk_SpinLockRelease(&pRegistry->m_lock);
}

// @func 0x00b64bb0 sym=_ZN11Unk_1a75690C2Ev
Unk_1a75690::Unk_1a75690()
{
    m_00 = NULL;
    m_08 = 0;
    __sync_lock_test_and_set(&m_lock, (int64_t)0);
    m_20 = NULL;
}

// @func 0x00b64bd0
// Allocates the pool list (0x50 entries, context 0x37), sets up the static pools (g_1a74310:
// scope 0, 0x30 slots; g_1a75650: scope 6, 0x20 slots; g_1a74350[0x4c]: scope 1, 0x30 slots each;
// sub_0b62040 inlined) and adds them all to the list.  Caller: InitPlatform (render-mgr.cpp).
void sub_0b64bd0(Unk_1a75690* p)
{
    Unk_AllocContext context;
    context.field_00 = 0x37;
    p->m_00 = (Unk_CBufferPool**)sub_0c812c0(0x280, &context, 0x10);
    p->m_08 = 0;
    sub_0b62040(&g_1a74310, 0, 0x30);
    sub_0b62040(&g_1a75650, 6, 0x20);
    for (int i = 0; i < 0x4c; ++i)
        sub_0b62040(&g_1a74350[i], 1, 0x30);
    Unk_PoolListAdd(p, &g_1a74310);
    Unk_PoolListAdd(p, &g_1a75650);
    for (int i = 0; i < 0x4c; ++i)
        Unk_PoolListAdd(p, &g_1a74350[i]);
}

// @func 0x00b65320
// Adds a pool to the list unless it is already in it (spin lock).  No direct callers.
void sub_0b65320(Unk_1a75690* pList, Unk_CBufferPool* pPool)
{
    Unk_PoolListAdd(pList, pPool);
}

// @func 0x00b653d0
// Frees the pool list and releases the static pools (sub_0b621d0 inlined); the list count is
// cleared last.  No direct callers.
void sub_0b653d0(Unk_1a75690* pList)
{
    if (pList->m_00 != NULL)
        sub_0c81070(pList->m_00);
    pList->m_00 = NULL;
    sub_0b621d0(&g_1a74310);
    sub_0b621d0(&g_1a75650);
    for (int i = 0; i < 0x4c; ++i)
        sub_0b621d0(&g_1a74350[i]);
    pList->m_08 = 0;
}

// @func 0x00b65660
// Removes a pool from the list, moving the last entry into its place.  No direct callers.
void sub_0b65660(Unk_1a75690* pList, Unk_CBufferPool* pPool)
{
    Unk_SpinLockAcquire(&pList->m_lock);
    uint32_t count = pList->m_08;
    for (uint32_t i = 0; i < count; ++i) {
        if (pList->m_00[i] == pPool) {
            --count;
            if (i != count)
                pList->m_00[i] = pList->m_00[count];
            pList->m_08 = count;
            break;
        }
    }
    Unk_SpinLockRelease(&pList->m_lock);
}

// File-local overlay of Unk_MaterialTableEntry (incomplete in unk/ndlib-util.h, 0x28 bytes):
// only the first word is read here.  Indexing it as an array keeps the image's base/index order.
struct Cbm_MaterialEntry {
    void*   m_pMaterial;   // +0x00
    uint8_t unk_08[0x20];  // UNRESOLVED
};

// @func 0x00b65710
// Binds every listed pool to every material of a table (sub_0afedd0 of material-table.cpp
// inlined: sub_0b6bf30(material, pDevice, pool, pool scope, 7)).  Caller sub_0afe130.
void sub_0b65710(Unk_1a75690* pList, void* pDevice, Unk_MaterialTable* pTable)
{
    Unk_SpinLockAcquire(&pList->m_lock);
    for (uint32_t i = 0; i < pList->m_08; ++i) {
        Unk_CBufferPool* pPool = pList->m_00[i];
        for (uint32_t j = 0; j < pTable->count; ++j)
            sub_0b6bf30(((Cbm_MaterialEntry*)pTable->entries)[j].m_pMaterial, pDevice, pPool,
                        pPool->m_scope, 7);
    }
    Unk_SpinLockRelease(&pList->m_lock);
}

// @func 0x00b65820
Unk_CBufferRefList::Unk_CBufferRefList()
{
    m_count = 0;
    m_pEntries = NULL;
    m_capacity = 0;
}

// @func 0x00b65840
// 0x400 cleared entries, 16-byte aligned.
void sub_0b65840(Unk_CBufferRefList* pList)
{
    Unk_CBufferRefEntry* pEntries = (Unk_CBufferRefEntry*)sub_0c810b0(0x4000, 0x10);
    for (Unk_CBufferRefEntry* p = pEntries; p != pEntries + 0x400; ++p) {
        p->m_key = 0;
        p->m_count = 0;
    }
    pList->m_pEntries = pEntries;
    pList->m_capacity = 0x400;
    pList->m_count = 0;
}

// Lower bound of key in the sorted list.
static inline int32_t Unk_RefListLowerBound(const Unk_CBufferRefList* pList, uint64_t key)
{
    int32_t first = 0;
    int32_t len = (int32_t)pList->m_count;
    while (len > 0) {
        const int32_t half = len / 2;
        const int32_t mid = first + half;
        if (pList->m_pEntries[mid].m_key < key) {
            first = mid + 1;
            len = len - half - 1;
        } else {
            len = half;
        }
    }
    return first;
}

// @func 0x00b658a0
// Decrements the count of the info's key, or inserts the key with count -1 (in key order, while
// there is room).  Callers: sub_0b681e0, sub_0b6b500.
void sub_0b658a0(Unk_CBufferRefList* pList, const Unk_CBufferInfo* pInfo)
{
    const uint64_t key = (uint64_t)pInfo->m_keyLo | ((uint64_t)pInfo->m_keyHi << 32);
    const uint64_t count = pList->m_count;

    int64_t found = Unk_RefListLowerBound(pList, key);
    if ((uint64_t)found >= count || pList->m_pEntries[found].m_key != key)
        found = (int64_t)count;
    if ((uint64_t)found != count) {
        pList->m_pEntries[found].m_count--;
        return;
    }

    const int64_t pos = Unk_RefListLowerBound(pList, key);
    if ((uint64_t)pos < count && pList->m_pEntries[pos].m_key == key)
        return;
    if (count >= pList->m_capacity)
        return;
    for (int64_t i = (int32_t)count; i > pos; --i) {
        pList->m_pEntries[i].m_count = pList->m_pEntries[i - 1].m_count;
        pList->m_pEntries[i].m_key = pList->m_pEntries[i - 1].m_key;
    }
    pList->m_pEntries[pos].m_key = key;
    pList->m_pEntries[pos].m_count = -1;
    pList->m_count++;
}

// @func 0x00b659c0
// Applies every (key, count) of the list to a pool (sub_0b62660).
void sub_0b659c0(Unk_CBufferRefList* pList, Unk_CBufferPool* pPool)
{
    Unk_CBufferRefEntry* const pEnd = pList->m_pEntries + pList->m_count;   // read once [V 0xb659dd]
    for (Unk_CBufferRefEntry* p = pList->m_pEntries; p != pEnd; ++p)
        sub_0b62660(pPool, (uint32_t)(p->m_key >> 32), (uint32_t)p->m_key, p->m_count);
}

// @func 0x00b65a10
// Passes every (key low word, count) of the list to the registry (sub_0b648a0).
void sub_0b65a10(Unk_CBufferRefList* pList)
{
    Unk_CBufferRefEntry* const pEnd = pList->m_pEntries + pList->m_count;   // read once [V 0xb65a31]
    for (Unk_CBufferRefEntry* p = pList->m_pEntries; p != pEnd; ++p)
        sub_0b648a0(&g_1a53ad0, (uint32_t)p->m_key, p->m_count);
}

// @func 0x00b65a70
// Applies one reference list per scope (pLists[pool scope], sub_0b659c0 inlined) to every listed
// pool.  The declaration types the eight lists as Unk_NgenCbSet (the same 0x18-byte object as
// Unk_CBufferRefList).  Caller sub_0b54ec0.
void sub_0b65a70(void* pMgr, Unk_NgenCbSet* p)
{
    Unk_1a75690* pList = (Unk_1a75690*)pMgr;
    Unk_CBufferRefList* pLists = (Unk_CBufferRefList*)p;
    Unk_SpinLockAcquire(&pList->m_lock);
    for (uint32_t i = 0; i < pList->m_08; ++i) {
        Unk_CBufferPool* pPool = pList->m_00[i];
        Unk_CBufferRefList* pRefs = &pLists[pPool->m_scope];
        for (Unk_CBufferRefEntry* e = pRefs->m_pEntries; e != pRefs->m_pEntries + pRefs->m_count; ++e)
            sub_0b62660(pPool, (uint32_t)(e->m_key >> 32), (uint32_t)e->m_key, e->m_count);
    }
    Unk_SpinLockRelease(&pList->m_lock);
}

// @func 0x00b65b60
// Unbinds every listed pool from every material of a table (sub_0afee40 inlined:
// sub_0b6c010(material, pool, pool scope)).  No direct callers.
void sub_0b65b60(Unk_1a75690* pList, Unk_MaterialTable* pTable)
{
    Unk_SpinLockAcquire(&pList->m_lock);
    for (uint32_t i = 0; i < pList->m_08; ++i) {
        Unk_CBufferPool* pPool = pList->m_00[i];
        for (uint32_t j = 0; j < pTable->count; ++j)
            sub_0b6c010(((Cbm_MaterialEntry*)pTable->entries)[j].m_pMaterial, pPool,
                        pPool->m_scope);
    }
    Unk_SpinLockRelease(&pList->m_lock);
}

// @func 0x00b65c60
// Marks every slot of every pool of the list dirty.  Callers: sub_0a8ecb0, sub_0a95470.
void sub_0b65c60(Unk_CBufferPoolList* pList)
{
    for (uint32_t i = 0; i < pList->m_count; ++i)
        Unk_PoolMarkAllDirty(pList->m_ppPools[i]);
}

// @func 0x00b65cb0 sym=_GLOBAL__sub_I_const_buffer_mgr.cpp
// Static initialiser: constructs g_1a53ad0, the pools g_1a74310, g_1a74350[0x4c], g_1a75650,
// g_1a75690 and the counters g_1a756c0 / g_1a756d0 / g_1a756e0 (constructors above).
