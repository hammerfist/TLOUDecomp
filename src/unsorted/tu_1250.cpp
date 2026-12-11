// Reconstruction of TU 1250 (0xabaf30..0xabb681, 30 functions): accessors and per-frame helpers of
// the render view context (Unk_RenderViewCtx, unk/render.h).
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1250.cpp (src/unsorted/AGENTS.md).
// Render evidence: the functions are called from render-mgr.cpp, cubemap-set.cpp, ssr.cpp, the
// render jobs and others.  sub_0abb180, the render camera of a view, alone has 53 callers [V].
//
// Layout used here [V]: view +0x18 and +0x20 are pointers stored by sub_0abb110 or read back; view
// +0x28 points to the view's data block.  That block holds:
//   +0x28 render camera    +0x30 a pointer          +0x60 / +0xc0 sub-objects
//   +0x4d10 light list     +0x5130 light pointers   +0x5140 32 x 8-byte slots
//   +0x5490..+0x549f four dwords (+0x5494 spot count, +0x5498 omni count)
//   +0x54a0 sun state (6 floats)                    +0x54c0, +0x5a90 (0x2c0 bytes), +0x5d50, +0x5d90
//   byte +0x5d80 bit 3
// Unk_RenderViewCtx types only +0x00..+0x17, so these offsets are read through ViewData().
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/simd-vec.h"
#include "unk/process.h"     // GetProcessDeltaTime
#include "unk/ndlib-util.h"  // sub_09b1f00
#include "unk/ndlib-fx.h"    // Unk_LightCullFrustum, Unk_RuntimeLightList, sub_0a63100, sub_0a63190, g_17585f0
#include "unk/render.h"      // Unk_RenderViewCtx, Unk_1a88070, g_1a88070, g_181a770, g_1512e98, declarations
#include "unk/nd-tu-statics.h"

static inline uint8_t* ViewData(const Unk_RenderViewCtx* pView)
{
    return *(uint8_t* const*)((const uint8_t*)pView + 0x28);
}

// @func 0x00abaf30 sym=_ZL11sub_0abaf30PcmPKcz
// @func 0x00abaff0 sym=_ZL11sub_0abaff0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0abaf30, sub_0abaff0)

// @func 0x00abb110
// Stores its arguments in the view (+0x00, +0x08, +0x04, +0x10, +0x20), and `c` in the block's
// +0x450 [V].
void sub_0abb110(Unk_RenderViewCtx* pView, int32_t a, uint8_t* pBlock, uint32_t c, uint32_t b,
                 Unk_1a88070* pSettings, void* d)
{
    pView->m_00 = a;
    pView->m_08 = pBlock;
    *(uint32_t*)(pBlock + 0x450) = c;
    *(uint32_t*)((uint8_t*)pView + 4) = b;
    pView->m_10 = pSettings;
    *(void**)((uint8_t*)pView + 0x20) = d;
}

// @func 0x00abb130
// Updates the light environment at the data block's +0xc0, when the view has a data block [V].
void sub_0abb130(Unk_RenderViewCtx* pView)
{
    uint8_t* pData = ViewData(pView);
    if (pData != NULL)
        sub_0b22ed0((Unk_LightEnvMgr*)(pData + 0xc0));
}

// @func 0x00abb150
// Returns data +0x5d90; the body is identical to 0xabb160 [V].  No callers.
void* sub_0abb150(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x5d90;
}

// @func 0x00abb160
// Returns data +0x5d90 [V].
void* sub_0abb160(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x5d90;
}

// @func 0x00abb170
// Returns bit 3 of data byte +0x5d80 [V].  No callers.
bool sub_0abb170(const Unk_RenderViewCtx* pView)
{
    return (ViewData(pView)[0x5d80] & 8) >> 3;
}

// @func 0x00abb180
// Returns the render camera, data +0x28 [V].
const Unk_RenderCamera* sub_0abb180(const Unk_RenderViewCtx* pView)
{
    return *(const Unk_RenderCamera* const*)(ViewData(pView) + 0x28);
}

// @func 0x00abb190
// Returns the data block itself [V].
const uint8_t* sub_0abb190(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView);
}

// @func 0x00abb1a0
// Returns view +0x18 [V].  No callers.
void* sub_0abb1a0(const Unk_RenderViewCtx* pView)
{
    return *(void* const*)((const uint8_t*)pView + 0x18);
}

// @func 0x00abb1b0
// Advances the sun state by dt [V].  pState is data +0x54a0 (six floats), and pSettings is the
// view's +0x10 object; its offsets lie past the 0x4a8 bytes declared for Unk_1a88070, so it is
// read as bytes.
// When settings +0x10e4 is set and options byte g_181a770 +0x73c is set, several dwords of
// g_1a88070 are copied (+0x7e0.. -> +0x480.., +0x850.. -> +0x4f0..).  The sun azimuth and
// elevation (degrees, clamped to [0, 360] and [-90, 90]) are then derived from the normalised
// direction at settings +0x20 and stored at g_1a88070 +0x864 / +0x504 and +0x868 / +0x508.
// Roles of the copied fields UNRESOLVED.
void sub_0abb1b0(float* pState, const uint8_t* pSettings, float dt)
{
    const float* s = (const float*)pSettings;
    pState[0] += dt * s[0x4b8 / 4];
    pState[1] += dt * s[0x4bc / 4];
    pState[2] += dt * s[0x4c0 / 4];
    pState[3] += dt * s[0x4dc / 4];
    pState[4] += dt * s[0x4e0 / 4];
    pState[5] += dt * s[0x4e4 / 4];

    if (*(const int32_t*)(pSettings + 0x10e4) == 0 || !g_181a770[0x73c])
        return;
    uint8_t* g = (uint8_t*)&g_1a88070;
    *(uint32_t*)(g + 0x480) = *(const uint32_t*)(g + 0x7e0);
    *(uint32_t*)(g + 0x484) = *(const uint32_t*)(g + 0x7e4);
    *(uint32_t*)(g + 0x488) = *(const uint32_t*)(g + 0x7e8);
    *(uint32_t*)(g + 0x50c) = *(const uint32_t*)(g + 0x86c);
    *(uint32_t*)(g + 0x4f0) = *(const uint32_t*)(g + 0x850);
    *(uint32_t*)(g + 0x4f4) = *(const uint32_t*)(g + 0x854);
    *(uint32_t*)(g + 0x4f8) = *(const uint32_t*)(g + 0x858);
    *(uint32_t*)(g + 0x510) = *(const uint32_t*)(g + 0x870);
    *(uint32_t*)(g + 0x4fc) = *(const uint32_t*)(g + 0x85c);
    *(uint32_t*)(g + 0x500) = *(const uint32_t*)(g + 0x860);

    // Normalise (x, y, z) with one Newton step on rsqrt; the w lane is filled with y [V].
    float x = s[0x20 / 4], y = s[0x24 / 4], z = s[0x28 / 4];
    float len2 = x * x + y * y + z * z;
    __m128 r = _mm_rsqrt_ps(_mm_set1_ps(len2));
    __m128 n = _mm_add_ps(r, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)),
                                        _mm_sub_ps(_mm_setzero_ps(),
                                                   _mm_add_ps(_mm_mul_ps(_mm_mul_ps(r, r), _mm_set1_ps(len2)),
                                                              _mm_set1_ps(-1.0f)))));
    float dir[4];
    _mm_storeu_ps(dir, _mm_mul_ps(_mm_setr_ps(x, y, z, y), n));

    float azimuth = (atan2f(dir[2], dir[0]) + 3.14159274f) * 57.2957802f;
    azimuth = azimuth < 360.0f ? azimuth : 360.0f;
    azimuth = azimuth > 0.0f ? azimuth : 0.0f;
    *(float*)(g + 0x864) = azimuth;
    *(float*)(g + 0x504) = azimuth;
    float elevation = asinf(0.0f - dir[1]) * 57.2957802f;
    elevation = elevation < 90.0f ? elevation : 90.0f;
    elevation = elevation > -90.0f ? elevation : -90.0f;
    *(float*)(g + 0x868) = elevation;
    *(float*)(g + 0x508) = elevation;
}

// @func 0x00abb3b0
// Returns data +0x54c0 [V].
void* sub_0abb3b0(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x54c0;
}

// @func 0x00abb3c0
// Returns data +0x30 [V].  No callers.
void* sub_0abb3c0(const Unk_RenderViewCtx* pView)
{
    return *(void* const*)(ViewData(pView) + 0x30);
}

// @func 0x00abb3d0
// Returns data +0x5a90 [V].
void* sub_0abb3d0(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x5a90;
}

// @func 0x00abb3e0
// Copies 0x2c0 bytes from pSrc to data +0x5a90 [V].
void sub_0abb3e0(const Unk_RenderViewCtx* pView, const void* pSrc)
{
    memcpy(ViewData(pView) + 0x5a90, pSrc, 0x2c0);
}

// @func 0x00abb400
// Returns data +0x60 [V].
void* sub_0abb400(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x60;
}

// @func 0x00abb410
// Returns data +0xc0 [V].  The caller in particle-ngen code passes an Unk_EnvSource whose +0x28 is
// the same pointer (declaration in unk/render.h).
void* sub_0abb410(Unk_EnvSource* pSrc)
{
    return *(uint8_t* const*)((const uint8_t*)pSrc + 0x28) + 0xc0;
}

// @func 0x00abb420
// Returns data +0x4d10, the light list [V].
const Unk_0a65ea0Obj* sub_0abb420(const Unk_RenderViewCtx* pView)
{
    return (const Unk_0a65ea0Obj*)(ViewData(pView) + 0x4d10);
}

// @func 0x00abb430
// Returns data +0x54a0, the sun state [V].
const float* sub_0abb430(const Unk_RenderViewCtx* pView)
{
    return (const float*)(ViewData(pView) + 0x54a0);
}

// @func 0x00abb440
// Returns data +0x5d50 [V].  No callers.
void* sub_0abb440(const Unk_RenderViewCtx* pView)
{
    return ViewData(pView) + 0x5d50;
}

// @func 0x00abb450
// Returns 0 [V].  No callers.
int32_t sub_0abb450()
{
    return 0;
}

// @func 0x00abb460
// Empty [V].
void sub_0abb460()
{
}

// @func 0x00abb470
// Resets the view's light list and culls the lights against the camera (far distance = camera
// +0x24c).  It then calls pfn(list, flag, view) when given, and finishes the list (sub_0a63190,
// tail) [V].  `unread` is never read.
void sub_0abb470(Unk_RenderViewCtx* pView, void (*pfn)(Unk_RuntimeLightList*, uint8_t, Unk_RenderViewCtx*),
                 uint8_t flag, void* unread)
{
    uint8_t* pData = ViewData(pView);
    Unk_RenderCamera* pCam = *(Unk_RenderCamera* const*)(pData + 0x28);
    float farDist = *(const float*)((const uint8_t*)pCam + 0x24c);
    *(uint32_t*)(pData + 0x4d10) = 0;
    *(uint64_t*)(pData + 0x4d18) = 0;
    uint32_t* pCounts = (uint32_t*)(pData + 0x5490);
    pCounts[0] = 0xffffffff;
    pCounts[1] = 0;
    pCounts[2] = 0;
    pCounts[3] = 0;
    for (int i = 0; i < 0x20; ++i) {
        pData[0x5145 + i * 8] = 0;
        ++*(uint16_t*)(pData + 0x5146 + i * 8);
    }
    sub_0a63100((Unk_LightCullFrustum*)(pData + 0x4d10), pCam, farDist);
    sub_0c1f080(ViewData(pView) + 0x4d10, pView, g_1512e98 + 0x650, flag);
    uint8_t* pFrame = sub_09b1f00();
    sub_0a6a190(g_17585f0, pView, *(const uint32_t*)(pFrame + 0x828), *(void* const*)(pFrame + 0xf8));
    if (pfn != NULL)
        pfn((Unk_RuntimeLightList*)(ViewData(pView) + 0x4d10), flag, pView);
    sub_0a63190((Unk_RuntimeLightList*)(ViewData(pView) + 0x4d10));
}

// @func 0x00abb570
// Counts the list's lights whose type bits (u16 +0x60 & 0x70) are 0x10 (data +0x5494) and 0x20
// (+0x5498), storing the running count at each match [V].
void sub_0abb570(Unk_RenderViewCtx* pView)
{
    uint8_t* pData = ViewData(pView);
    uint32_t& spots = *(uint32_t*)(pData + 0x5494);
    uint32_t& omnis = *(uint32_t*)(pData + 0x5498);
    spots = 0;
    uint32_t n = *(const uint32_t*)(pData + 0x4d10);
    if (n == 0) {
        omnis = 0;
        return;
    }
    const uint8_t* const* ppLights = *(const uint8_t* const* const*)(pData + 0x5130);
    uint32_t count = 0;
    for (uint64_t i = 0; i < n; ++i) {
        if ((*(const uint16_t*)(ppLights[i] + 0x60) & 0x70) == 0x10)
            spots = ++count;
    }
    omnis = 0;
    ppLights = *(const uint8_t* const* const*)(pData + 0x5130);
    count = 0;
    for (uint64_t i = 0; i < n; ++i) {
        if ((*(const uint16_t*)(ppLights[i] + 0x60) & 0x70) == 0x20)
            omnis = ++count;
    }
}

// @func 0x00abb610
// Empty [V].
void sub_0abb610()
{
}

// @func 0x00abb620
// Empty [V].
void sub_0abb620()
{
}

// @func 0x00abb630
// Empty [V].
void sub_0abb630()
{
}

// @func 0x00abb640
// Advances the view's sun state by the process delta time x 30 (rodata 0x116c6d4) [V].
void sub_0abb640(Unk_RenderViewCtx* pView)
{
    float dt = GetProcessDeltaTime() * 30.0f;
    sub_0abb1b0((float*)(ViewData(pView) + 0x54a0), (const uint8_t*)pView->m_10, dt);
}

// @func 0x00abb670
// Empty [V].
void sub_0abb670()
{
}

// @func 0x00abb680
// Empty [V].
void sub_0abb680()
{
}
