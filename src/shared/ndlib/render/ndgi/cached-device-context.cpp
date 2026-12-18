// shared/src/ndlib/render/ndgi/cached-device-context.cpp (TU 1316, 0xb4a920..0xb4c5e5, 19 functions).
// Reconstruction by o55-rnd-5.  Path from the assert file string (0xb4b9f6).
//
// The cached device context (Unk_GfxContext, layout in unk/render.h): a wrapper over the ndgi
// device context (TU 1312) that remembers the blend state, shaders, constant buffers, samplers
// and textures last set, and skips a device call when the same state is set again while the
// cache switch g_181a770[0x7b3] is on.
//
// Names with image evidence: SetVs/PsConstantBuffers, SetVs/PsSamplers, SetVs/PsTextures
// (function strings of their asserts), the m_ahCurrent* members and kMax* constants (assert
// text), IsGarlicPtr (assert text; inlined, so the helper here is a reconstruction of that
// inline).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c7d240, sub_0c7d270 (memory areas)
#include "unk/memory.h"           // sub_0c7ba60, sub_0c7bfc0
#include "unk/level.h"            // g_181a770, sub_0c81270
#include "unk/render.h"           // Unk_GfxContext, the ndgi device calls

#define CACHED_DEVICE_CONTEXT_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/cached-device-context.cpp"

// The cache switch.  INFERRED role from its use in every setter.
static inline bool Unk_StateCacheEnabled()
{
    return *(const bool*)&g_181a770[0x7b3];   // INFERRED: a bool flag
}

// Pointer inside a memory area (start, size in MiB).
static inline bool Unk_IsInArea(const Unk_MemoryArea_8018* pArea, const void* p)
{
    // Q14: Compare the lower address before computing the byte limit in pointer width.
    uintptr_t const start = (uintptr_t)sub_0c7ba60(pArea);
    const uint32_t sizeMB = sub_0c7bfc0(pArea);
    return (uintptr_t)p >= start && (uintptr_t)p < start + ((uint64_t)sizeMB << 20);
}

// IsGarlicPtr [N assert text]: inside one of the two memory areas sub_0c7d240 / sub_0c7d270.
static inline bool IsGarlicPtr(const void* p)
{
    Unk_MemoryArea_8018* const pA = sub_0c7d240();
    Unk_MemoryArea_8018* const pB = sub_0c7d270();
    return Unk_IsInArea(pA, p) || Unk_IsInArea(pB, p);
}

static const float s_defaultBlendFactor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };   // 0x1178e50

// @func 0x00b4a920 sym=_ZL11sub_0b4a920PcmPKcz
// @func 0x00b4a9e0 sym=_ZL11sub_0b4a9e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b4a920, sub_0b4a9e0)

// @func 0x00b4ab00
Unk_GfxContext* sub_0b4ab00(uint32_t a, void* b, uint32_t c, void* d, const Unk_AllocContext* pAllocCtx)
{
    Unk_AllocContext ctx;
    ctx.field_00 = pAllocCtx->field_00;
    Unk_GfxContext* const pCtx = (Unk_GfxContext*)sub_0c81270(sizeof(Unk_GfxContext), &ctx, 0x80);
    sub_0b4b2c0(pCtx, a, b, c, d, pAllocCtx);
    return pCtx;
}

// @func 0x00b4ae10
void sub_0b4ae10(Unk_GfxContext* pCtx)
{
    sub_0b2f150(pCtx, NULL);
    sub_0b4b060(pCtx);
    pCtx->m_f320 = 0;
    pCtx->m_f328 = 0;
}

// @func 0x00b4b060
// Forget every cached state.
void sub_0b4b060(Unk_GfxContext* pCtx)
{
    pCtx->m_e8d0 = 0;
    pCtx->m_e8d8 = NULL;
    pCtx->m_e8e0[0] = 0.0f;
    pCtx->m_e8e0[1] = 0.0f;
    pCtx->m_e8e0[2] = 0.0f;
    pCtx->m_e8e0[3] = 0.0f;
    pCtx->m_e8f0 = NULL;
    pCtx->m_e8f8 = 0;
    // The overlapping vector stores end at +0xe8fb.
    pCtx->m_e900 = NULL;
    for (uint32_t i = 0; i < kMaxConstantBuffers; ++i) {
        pCtx->m_ahCurrentVsConstantBuffers[i] = NULL;
        pCtx->m_ahCurrentPsConstantBuffers[i] = NULL;
    }
    for (uint32_t i = 0; i < kMaxSamplerStates; ++i) {
        pCtx->m_ahCurrentVsSamplerStates[i] = NULL;
        pCtx->m_ahCurrentPsSamplerStates[i] = NULL;
    }
    pCtx->m_f308 = NULL;
    pCtx->m_f310 = NULL;
    pCtx->m_f318 = NULL;
    for (uint32_t i = 0; i < kMaxTextures; ++i) {
        pCtx->m_ahCurrentVsTextures[i] = NULL;
        pCtx->m_ahCurrentPsTextures[i] = NULL;
    }
}

// @func 0x00b4b2c0
// Construct in place: device part, then the cache members, then Init.
void sub_0b4b2c0(Unk_GfxContext* pCtx, uint32_t a, void* b, uint32_t c, void* d,
                 const Unk_AllocContext* pAllocCtx)
{
    sub_0b2f150(pCtx, b);
    pCtx->m_e8d8 = NULL;
    pCtx->m_e8f0 = NULL;
    pCtx->m_f320 = 0;
    pCtx->m_e900 = NULL;
    memset(pCtx->m_ahCurrentVsConstantBuffers, 0,
           (uint8_t*)&pCtx->m_f308 - (uint8_t*)pCtx->m_ahCurrentVsConstantBuffers);   // INFERRED: member initializers
    sub_0b4b5b0(pCtx, a, b, c, d, pAllocCtx);
}

// @func 0x00b4b5b0
void sub_0b4b5b0(Unk_GfxContext* pCtx, uint32_t a, void* b, uint32_t c, void* d,
                 const Unk_AllocContext* pAllocCtx)
{
    pCtx->m_f328 = a;
    pCtx->m_e8c0 = d;
    pCtx->m_e890 = b;
    Unk_AllocContext ctx;
    ctx.field_00 = pAllocCtx->field_00;
    sub_0b2b790(pCtx, a >> 1, a >> 1, d, c, &ctx);
    sub_0b4b060(pCtx);
}

// @func 0x00b4b840
// Blend state and factor (NULL factor = 1, 1, 1, 1).  The comparison order (factor x, y, z,
// mask, p4, factor w) is the original's.
void sub_0b4b840(Unk_GfxContext* pCtx, void* p, const float* pFactor, const void* p4, uint8_t mask)
{
    const float* const f = pFactor ? pFactor : s_defaultBlendFactor;
    if (pCtx->m_e8d8 == p && Unk_StateCacheEnabled() && f[0] == pCtx->m_e8e0[0] &&
        f[1] == pCtx->m_e8e0[1] && f[2] == pCtx->m_e8e0[2] && mask == 0xff && p4 == NULL &&
        f[3] == pCtx->m_e8e0[3])
        return;
    sub_0b2f730(pCtx, p, f, p4, mask);
    pCtx->m_e8d8 = p;
    pCtx->m_e8e0[0] = f[0];
    pCtx->m_e8e0[1] = f[1];
    pCtx->m_e8e0[2] = f[2];
    pCtx->m_e8e0[3] = f[3];
}

// @func 0x00b4b920
void sub_0b4b920(Unk_GfxContext* pCtx, void* p, uint32_t a)
{
    if (pCtx->m_e8f0 == p && pCtx->m_e8f8 == a && Unk_StateCacheEnabled())
        return;
    sub_0b2f7f0(pCtx, p, a);
    pCtx->m_e8f0 = p;
    pCtx->m_e8f8 = a;
}

// @func 0x00b4b980
void sub_0b4b980(Unk_GfxContext* pCtx, void* p)
{
    if (pCtx->m_e900 == p && Unk_StateCacheEnabled())
        return;
    sub_0b2ff00(pCtx, p);
    pCtx->m_e900 = p;
}

// @func 0x00b4b9c0
void SetVsConstantBuffers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numBuffers,
                          void* const* phConstantBuffers)
{
    RECON_ASSERT(startSlot + numBuffers <= kMaxConstantBuffers,
                 "startSlot + numBuffers <= kMaxConstantBuffers", CACHED_DEVICE_CONTEXT_FILE,
                 "SetVsConstantBuffers", 0x92);
    void** const pCached = &pCtx->m_ahCurrentVsConstantBuffers[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phConstantBuffers),
                 "!IsGarlicPtr(&m_ahCurrentVsConstantBuffers[startSlot]) && !IsGarlicPtr(phConstantBuffers)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetVsConstantBuffers", 0x94);
    const size_t size = numBuffers * sizeof(void*);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phConstantBuffers, size) == 0)
        return;
    sub_0b31bb0(pCtx, startSlot, numBuffers, phConstantBuffers);
    memcpy(pCached, phConstantBuffers, size);
}

// @func 0x00b4bb90
void SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numBuffers,
                          void* const* phConstantBuffers)
{
    RECON_ASSERT(startSlot + numBuffers <= kMaxConstantBuffers,
                 "startSlot + numBuffers <= kMaxConstantBuffers", CACHED_DEVICE_CONTEXT_FILE,
                 "SetPsConstantBuffers", 0xa0);
    void** const pCached = &pCtx->m_ahCurrentPsConstantBuffers[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phConstantBuffers),
                 "!IsGarlicPtr(&m_ahCurrentPsConstantBuffers[startSlot]) && !IsGarlicPtr(phConstantBuffers)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetPsConstantBuffers", 0xa2);
    const size_t size = numBuffers * sizeof(void*);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phConstantBuffers, size) == 0)
        return;
    sub_0b31c70(pCtx, startSlot, numBuffers, phConstantBuffers);
    memcpy(pCached, phConstantBuffers, size);
}

// @func 0x00b4bd60
void SetVsSamplers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numSamplerStates,
                   void* const* phSamplerState)
{
    RECON_ASSERT(startSlot + numSamplerStates <= kMaxSamplerStates,
                 "startSlot + numSamplerStates <= kMaxSamplerStates", CACHED_DEVICE_CONTEXT_FILE,
                 "SetVsSamplers", 0xad);
    void** const pCached = &pCtx->m_ahCurrentVsSamplerStates[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phSamplerState),
                 "!IsGarlicPtr(&m_ahCurrentVsSamplerStates[startSlot]) && !IsGarlicPtr(phSamplerState)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetVsSamplers", 0xaf);
    const size_t size = numSamplerStates * sizeof(void*);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phSamplerState, size) == 0)
        return;
    sub_0b31f10(pCtx, startSlot, numSamplerStates, phSamplerState);
    memcpy(pCached, phSamplerState, size);
}

// @func 0x00b4bf30
void SetPsSamplers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numSamplerStates,
                   void* const* phSamplerState)
{
    RECON_ASSERT(startSlot + numSamplerStates <= kMaxSamplerStates,
                 "startSlot + numSamplerStates <= kMaxSamplerStates", CACHED_DEVICE_CONTEXT_FILE,
                 "SetPsSamplers", 0xbb);
    void** const pCached = &pCtx->m_ahCurrentPsSamplerStates[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phSamplerState),
                 "!IsGarlicPtr(&m_ahCurrentPsSamplerStates[startSlot]) && !IsGarlicPtr(phSamplerState)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetPsSamplers", 0xbd);
    const size_t size = numSamplerStates * sizeof(void*);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phSamplerState, size) == 0)
        return;
    sub_0b31f70(pCtx, startSlot, numSamplerStates, phSamplerState);
    memcpy(pCached, phSamplerState, size);
}

// @func 0x00b4c100
void SetVsTextures(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numTextures,
                   void* const* phTexture)
{
    RECON_ASSERT(startSlot + numTextures <= kMaxTextures,
                 "startSlot + numTextures <= kMaxTextures", CACHED_DEVICE_CONTEXT_FILE,
                 "SetVsTextures", 0xd7);
    void** const pCached = &pCtx->m_ahCurrentVsTextures[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phTexture),
                 "!IsGarlicPtr(&m_ahCurrentVsTextures[startSlot]) && !IsGarlicPtr(phTexture)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetVsTextures", 0xd9);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phTexture, numTextures * sizeof(void*)) == 0)
        return;
    sub_0b321b0(pCtx, startSlot, numTextures, phTexture);
    // Q14: Walk the handles with a cursor, preserving the base for the cache copy.
    void* const p = pCtx->m_e8c0;
    void* const* texture = phTexture;
    if (numTextures) {
        uint32_t left = numTextures;
        do {
            if (*texture)
                sub_0b43d00(texture, p);
            ++texture;
        } while (--left);
    }
    memcpy(pCached, phTexture, numTextures * sizeof(void*));
}

// @func 0x00b4c320
void SetPsTextures(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numTextures,
                   void* const* phTexture)
{
    RECON_ASSERT(startSlot + numTextures <= kMaxTextures,
                 "startSlot + numTextures <= kMaxTextures", CACHED_DEVICE_CONTEXT_FILE,
                 "SetPsTextures", 0xe6);
    void** const pCached = &pCtx->m_ahCurrentPsTextures[startSlot];
    RECON_ASSERT(!IsGarlicPtr(pCached) && !IsGarlicPtr(phTexture),
                 "!IsGarlicPtr(&m_ahCurrentPsTextures[startSlot]) && !IsGarlicPtr(phTexture)",
                 CACHED_DEVICE_CONTEXT_FILE, "SetPsTextures", 0xe8);
    if (Unk_StateCacheEnabled() && memcmp(pCached, phTexture, numTextures * sizeof(void*)) == 0)
        return;
    sub_0b321d0(pCtx, startSlot, numTextures, phTexture);
    // Q14: Walk the handles with a cursor, preserving the base for the cache copy.
    void* const p = pCtx->m_e8c0;
    void* const* texture = phTexture;
    if (numTextures) {
        uint32_t left = numTextures;
        do {
            if (*texture)
                sub_0b43d00(texture, p);
            ++texture;
        } while (--left);
    }
    memcpy(pCached, phTexture, numTextures * sizeof(void*));
}

// @func 0x00b4c540
void sub_0b4c540(Unk_GfxContext* pCtx, void* pVs)
{
    if (pCtx->m_f308 == pVs && Unk_StateCacheEnabled())
        return;
    sub_0b32430(pCtx, pVs);
    pCtx->m_f308 = pVs;
}

// @func 0x00b4c580
void sub_0b4c580(Unk_GfxContext* pCtx, void* pPs)
{
    if (pCtx->m_f310 == pPs && Unk_StateCacheEnabled())
        return;
    sub_0b325c0(pCtx, pPs);
    pCtx->m_f310 = pPs;
}

// @func 0x00b4c5c0
// Record p; true when it was already the recorded value and the cache is on.
bool sub_0b4c5c0(Unk_GfxContext* pCtx, void* p)
{
    const bool same = pCtx->m_f318 == p;
    const bool enabled = Unk_StateCacheEnabled();
    pCtx->m_f318 = p;
    return same & enabled;
}
