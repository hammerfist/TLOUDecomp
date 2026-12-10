// Reconstruction of shared/src/ndlib/render/ndgi/cached-device-context.cpp (TU 1316,
// 0xb4a920..0xb4c5e5, 19 functions; 14 reconstructed here) by render-1.  Path from the
// __FILE__ string of its asserts.
//
// Redundant-state filters over the device context (Unk_GfxContext): each setter remembers the
// last value it passed to the ndgi-orbis-device-context.cpp setter (TU 1312) and skips the call
// when caching is on (g_181a770 +0x7b3) and the value is unchanged.  Array setters (constant
// buffers, samplers, textures) assert that neither the cache nor the source array lives in
// Garlic memory (the two areas of sub_0c7d240 / sub_0c7d270), compare with memcmp only when
// caching is on, and always copy the new values into the cache after the device call.
//
// Not reconstructed (claims released): 0xb4ab00, 0xb4ae10, 0xb4b060, 0xb4b2c0 and 0xb4b5b0,
// the reset/init routines (memset plus long runs of stores over the cached state).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c7d240, sub_0c7d270, Unk_MemoryArea_8018
#include "unk/memory.h"           // sub_0c7ba60, sub_0c7bfc0
#include "unk/camera.h"        // g_181a770
#include "unk/render.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/cached-device-context.cpp";

// Names from assert text; values [V].
static const uint32_t kMaxConstantBuffers = 16;
static const uint32_t kMaxSamplerStates = 16;
static const uint32_t kMaxTextures = 128;

// The cached state lives in Unk_NdgiDeviceContext (unk/render.h), the shared view of the
// incomplete Unk_GfxContext.
static inline Unk_NdgiDeviceContext* Cached(Unk_GfxContext* pCtx)
{
    return (Unk_NdgiDeviceContext*)pCtx;
}

static inline bool CachingEnabled()
{
    return ((const Unk_RenderOptions*)g_181a770)->field_7b3;
}

static inline bool InArea(const Unk_MemoryArea_8018* area, const void* p)
{
    const uint8_t* start = sub_0c7ba60(area);
    uint32_t sizeMB = sub_0c7bfc0(area);
    return start <= (const uint8_t*)p && (const uint8_t*)p < start + ((uint64_t)sizeMB << 20);
}

// Both areas are fetched before either is tested.
static inline bool IsGarlicPtr(const void* p)
{
    Unk_MemoryArea_8018* a = sub_0c7d240();
    Unk_MemoryArea_8018* b = sub_0c7d270();
    return InArea(a, p) || InArea(b, p);
}

static const float s_defaultBlendFactor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

// @func 0x00b4a920 sym=_ZL11sub_0b4a920PcmPKcz
// @func 0x00b4a9e0 sym=_ZL11sub_0b4a9e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b4a920, sub_0b4a9e0)

// @func 0x00b4b840
// The masks are not cached: a targetMask other than 0xff or a non-NULL pMask always reaches the
// device.
void sub_0b4b840(Unk_GfxContext* pCtx, void* pBlendState, const float* pBlendFactor, const uint32_t* pMask,
                 uint8_t targetMask)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    const float* factor = pBlendFactor ? pBlendFactor : s_defaultBlendFactor;
    if (c->field_e8d8 == pBlendState && CachingEnabled() &&
        factor[0] == c->field_e8e0[0] && factor[1] == c->field_e8e0[1] && factor[2] == c->field_e8e0[2] &&
        targetMask == 0xff && !pMask && factor[3] == c->field_e8e0[3])
        return;
    sub_0b2f730(pCtx, pBlendState, factor, pMask, targetMask);
    c->field_e8d8 = pBlendState;
    c->field_e8e0[0] = factor[0];
    c->field_e8e0[1] = factor[1];
    c->field_e8e0[2] = factor[2];
    c->field_e8e0[3] = factor[3];
}

// @func 0x00b4b920
void sub_0b4b920(Unk_GfxContext* pCtx, void* pDepthState, uint32_t stencilRef)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    if (c->field_e8f0 == pDepthState && c->field_e8f8 == stencilRef && CachingEnabled())
        return;
    sub_0b2f7f0(pCtx, pDepthState, stencilRef);
    c->field_e8f0 = pDepthState;
    c->field_e8f8 = stencilRef;
}

// @func 0x00b4b980
void sub_0b4b980(Unk_GfxContext* pCtx, void* pRasterState)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    if (c->field_e900 == pRasterState && CachingEnabled())
        return;
    sub_0b2ff00(pCtx, pRasterState);
    c->field_e900 = pRasterState;
}

// @func 0x00b4b9c0
void SetVsConstantBuffers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numBuffers,
                          void* const* phConstantBuffers)
{
    RECON_ASSERT(startSlot + numBuffers <= kMaxConstantBuffers, "startSlot + numBuffers <= kMaxConstantBuffers",
                 s_file, "SetVsConstantBuffers", 0x92);
    void** cache = &Cached(pCtx)->m_ahCurrentVsConstantBuffers[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phConstantBuffers),
                 "!IsGarlicPtr(&m_ahCurrentVsConstantBuffers[startSlot]) && !IsGarlicPtr(phConstantBuffers)",
                 s_file, "SetVsConstantBuffers", 0x94);
    size_t bytes = (size_t)numBuffers * sizeof(void*);
    if (CachingEnabled() && memcmp(cache, phConstantBuffers, bytes) == 0)
        return;
    sub_0b31bb0(pCtx, startSlot, numBuffers, phConstantBuffers);
    memcpy(cache, phConstantBuffers, bytes);
}

// @func 0x00b4bb90
void SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numBuffers,
                          void* const* phConstantBuffers)
{
    RECON_ASSERT(startSlot + numBuffers <= kMaxConstantBuffers, "startSlot + numBuffers <= kMaxConstantBuffers",
                 s_file, "SetPsConstantBuffers", 0xa0);
    void** cache = &Cached(pCtx)->m_ahCurrentPsConstantBuffers[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phConstantBuffers),
                 "!IsGarlicPtr(&m_ahCurrentPsConstantBuffers[startSlot]) && !IsGarlicPtr(phConstantBuffers)",
                 s_file, "SetPsConstantBuffers", 0xa2);
    size_t bytes = (size_t)numBuffers * sizeof(void*);
    if (CachingEnabled() && memcmp(cache, phConstantBuffers, bytes) == 0)
        return;
    sub_0b31c70(pCtx, startSlot, numBuffers, phConstantBuffers);
    memcpy(cache, phConstantBuffers, bytes);
}

// @func 0x00b4bd60
void SetVsSamplers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numSamplerStates,
                   void* const* phSamplerState)
{
    RECON_ASSERT(startSlot + numSamplerStates <= kMaxSamplerStates,
                 "startSlot + numSamplerStates <= kMaxSamplerStates", s_file, "SetVsSamplers", 0xad);
    void** cache = &Cached(pCtx)->m_ahCurrentVsSamplerStates[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phSamplerState),
                 "!IsGarlicPtr(&m_ahCurrentVsSamplerStates[startSlot]) && !IsGarlicPtr(phSamplerState)",
                 s_file, "SetVsSamplers", 0xaf);
    size_t bytes = (size_t)numSamplerStates * sizeof(void*);
    if (CachingEnabled() && memcmp(cache, phSamplerState, bytes) == 0)
        return;
    sub_0b31f10(pCtx, startSlot, numSamplerStates, phSamplerState);
    memcpy(cache, phSamplerState, bytes);
}

// @func 0x00b4bf30
void SetPsSamplers(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numSamplerStates,
                   void* const* phSamplerState)
{
    RECON_ASSERT(startSlot + numSamplerStates <= kMaxSamplerStates,
                 "startSlot + numSamplerStates <= kMaxSamplerStates", s_file, "SetPsSamplers", 0xbb);
    void** cache = &Cached(pCtx)->m_ahCurrentPsSamplerStates[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phSamplerState),
                 "!IsGarlicPtr(&m_ahCurrentPsSamplerStates[startSlot]) && !IsGarlicPtr(phSamplerState)",
                 s_file, "SetPsSamplers", 0xbd);
    size_t bytes = (size_t)numSamplerStates * sizeof(void*);
    if (CachingEnabled() && memcmp(cache, phSamplerState, bytes) == 0)
        return;
    sub_0b31f70(pCtx, startSlot, numSamplerStates, phSamplerState);
    memcpy(cache, phSamplerState, bytes);
}

// @func 0x00b4c100
// After the device call each non-NULL texture is passed to sub_0b43d00 with +0xe8c0.
void SetVsTextures(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numTextures, void* const* phTexture)
{
    RECON_ASSERT(startSlot + numTextures <= kMaxTextures, "startSlot + numTextures <= kMaxTextures", s_file,
                 "SetVsTextures", 0xd7);
    void** cache = &Cached(pCtx)->m_ahCurrentVsTextures[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phTexture),
                 "!IsGarlicPtr(&m_ahCurrentVsTextures[startSlot]) && !IsGarlicPtr(phTexture)", s_file,
                 "SetVsTextures", 0xd9);
    if (CachingEnabled() && memcmp(cache, phTexture, (size_t)numTextures * sizeof(void*)) == 0)
        return;
    sub_0b321b0(pCtx, startSlot, numTextures, phTexture);
    if (numTextures) {
        void* p = Cached(pCtx)->field_e8c0;
        void* const* pTex = phTexture;
        for (uint32_t i = numTextures; i != 0; i--, pTex++) {
            if (*pTex)
                sub_0b43d00(pTex, p);
        }
    }
    memcpy(cache, phTexture, (size_t)numTextures * sizeof(void*));
}

// @func 0x00b4c320
void SetPsTextures(Unk_GfxContext* pCtx, uint32_t startSlot, uint32_t numTextures, void* const* phTexture)
{
    RECON_ASSERT(startSlot + numTextures <= kMaxTextures, "startSlot + numTextures <= kMaxTextures", s_file,
                 "SetPsTextures", 0xe6);
    void** cache = &Cached(pCtx)->m_ahCurrentPsTextures[startSlot];
    RECON_ASSERT(!IsGarlicPtr(cache) && !IsGarlicPtr(phTexture),
                 "!IsGarlicPtr(&m_ahCurrentPsTextures[startSlot]) && !IsGarlicPtr(phTexture)", s_file,
                 "SetPsTextures", 0xe8);
    if (CachingEnabled() && memcmp(cache, phTexture, (size_t)numTextures * sizeof(void*)) == 0)
        return;
    sub_0b321d0(pCtx, startSlot, numTextures, phTexture);
    if (numTextures) {
        void* p = Cached(pCtx)->field_e8c0;
        void* const* pTex = phTexture;
        for (uint32_t i = numTextures; i != 0; i--, pTex++) {
            if (*pTex)
                sub_0b43d00(pTex, p);
        }
    }
    memcpy(cache, phTexture, (size_t)numTextures * sizeof(void*));
}

// @func 0x00b4c540
void sub_0b4c540(Unk_GfxContext* pCtx, void* p)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    if (c->field_f308 == p && CachingEnabled())
        return;
    sub_0b32430(pCtx, p);
    c->field_f308 = p;
}

// @func 0x00b4c580
void sub_0b4c580(Unk_GfxContext* pCtx, void* p)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    if (c->field_f310 == p && CachingEnabled())
        return;
    sub_0b325c0(pCtx, p);
    c->field_f310 = p;
}

// @func 0x00b4c5c0
// No device call: the caller does the work when this returns false.
bool sub_0b4c5c0(Unk_GfxContext* pCtx, void* p)
{
    Unk_NdgiDeviceContext* c = Cached(pCtx);
    bool same = c->field_f318 == p;
    bool enabled = CachingEnabled();
    c->field_f318 = p;
    return enabled && same;
}
