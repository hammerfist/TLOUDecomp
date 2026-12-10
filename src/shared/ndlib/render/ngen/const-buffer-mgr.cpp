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
// Not reconstructed yet (released): 0xb63030 (34 callers), 0xb63c70, 0xb642b0 (the splash.h
// Insert for the 4096-bucket table), 0xb64580, 0xb648a0, 0xb64bd0, 0xb65320, 0xb653d0, 0xb65660,
// 0xb65710, 0xb65a70, 0xb65b60.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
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
    uint8_t m_000[0x800];
    void*   m_pBuffer;                    // +0x800 (registry +0x20830)
};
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

// g_1a75690 (constructor 0xb64bb0): a pointer, a word, a lock and a pointer.  File-local overlay.
struct Unk_1a75690
{
    Unk_1a75690();                        // 0xb64bb0

    void*            m_00;
    uint32_t         m_08;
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

// Registry function, not reconstructed yet.
void sub_0b648a0(Unk_CBufferRegistry* pRegistry, uint32_t key, int32_t count);   // 0xb648a0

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
        Unk_AllocContext context;
        context.field_00 = 0x37;   // [V 0xb620c3]
        pEntries = capacity != 0 ? new (&context, 16u) Unk_CBufferEntry[capacity] : NULL;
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
    Unk_PoolMarkAllDirty(pPool);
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

// @func 0x00b64bb0 sym=_ZN11Unk_1a75690C2Ev
Unk_1a75690::Unk_1a75690()
{
    m_00 = NULL;
    m_08 = 0;
    __sync_lock_test_and_set(&m_lock, (int64_t)0);
    m_20 = NULL;
}

// @func 0x00b65820
void sub_0b65820(Unk_CBufferRefList* pList)
{
    pList->m_count = 0;
    pList->m_pEntries = NULL;
    pList->m_capacity = 0;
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
    for (Unk_CBufferRefEntry* p = pList->m_pEntries; p != pList->m_pEntries + pList->m_count; ++p)
        sub_0b62660(pPool, (uint32_t)(p->m_key >> 32), (uint32_t)p->m_key, p->m_count);
}

// @func 0x00b65a10
// Passes every (key low word, count) of the list to the registry (sub_0b648a0).
void sub_0b65a10(Unk_CBufferRefList* pList)
{
    for (Unk_CBufferRefEntry* p = pList->m_pEntries; p != pList->m_pEntries + pList->m_count; ++p)
        sub_0b648a0(&g_1a53ad0, (uint32_t)p->m_key, p->m_count);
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
