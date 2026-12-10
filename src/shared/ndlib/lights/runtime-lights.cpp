// runtime-lights.cpp
//
// TU 1193, 23 functions, 0x00a62800 .. 0x00a672e1.
// Original path (assert file string of the TU, used by ApplyForLightIndex):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/runtime-lights.cpp
//
// What it is: helpers of the runtime light list (Unk_RuntimeLightList, 0x260-byte lights;
// layouts in src/include/unk/ndlib-fx.h): adding a light with a shadow-slot kind (at most 32
// lights keep a kind; the farthest one gives its slot up), fade ranges, the light camera of a
// local shadow, and the culling frustum.
// Not reconstructed (see the note at the end of the file): sub_0a62e10, sub_0a63240,
// sub_0a638b0, sub_0a63ff0, sub_0a64e10, sub_0a65f10, sub_0a666a0.
//
// Names with image evidence: ApplyForLightIndex, farDistIndex (assert text in 0xa65c20).
// Everything else is sub_/m_/INFERRED.
//
// Reconstructed by o55-ndfx-2.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // sub_0c84610, Unk_AllocContext
#include "unk/level.h"          // sub_0c81270
#include "unk/msg.h"            // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/movie.h"          // sub_09b1f00
#include "unk/camera.h"         // g_181a770
#include "unk/render.h"         // Unk_RenderCamera, Unk_LocalShadowInfo, render-camera calls
#include "unk/ndlib-fx.h"

static const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/lights/runtime-lights.cpp";

// @func 0x00a62800 sym=_ZL11sub_0a62800PcmPKcz
// @func 0x00a628c0 sym=_ZL11sub_0a628c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a62800, sub_0a628c0)

// 1 when both ends are 0; otherwise (end - d) / (end - start) capped at 1 for a rising range,
// or a step at 'end' [V 0xa62b2f..0xa62b9d].  INFERRED helper.
static inline float Unk_FadeCapped(float start, float end, const float* pDist)
{
    float f = 1.0f;
    if (start != 0.0f || end != 0.0f) {
        const float d = *pDist;
        if (end > start) {
            const float t = (end - d) / (end - start);
            f = t < 1.0f ? t : 1.0f;
        } else {
            f = d < end ? 1.0f : 0.0f;
        }
    }
    return f;
}

// As Unk_FadeCapped, with the ratio clamped to [0, 1] on a splatted vector (vminps / vmaxps)
// [V 0xa62bdf..0xa62c16].  INFERRED helper.
static inline float Unk_FadeClamped(float start, float end, const float* pDist)
{
    float f = 1.0f;
    if (start != 0.0f || end != 0.0f) {
        const float d = *pDist;
        if (end > start) {
            const __m128 t = _mm_set1_ps((end - d) / (end - start));
            f = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), _mm_setzero_ps()));
        } else {
            f = d < end ? 1.0f : 0.0f;
        }
    }
    return f;
}

// @func 0x00a629e0
// Picks each (start, end) range from pA unless it is (0, 0), then from pB; scales range 1 by
// 0.3 or 1.0 (render option sub_0aebb90), and writes the fade of *pDist through ranges 0 and 1.
// Callers: sub_0a638b0, sub_0a63ff0, sub_0a64e10, sub_0a65f10.
Unk_LightFade sub_0a629e0(float* pFade0, float* pFade1, const float* pDist, const Unk_LightFade* pA,
                          const Unk_LightFade* pB)
{
    Unk_LightFade r = Unk_LightFade();
    for (I32 i = 0; i < 4; ++i) {
        if (pA->m_r[i].m_start != 0.0f || pA->m_r[i].m_end != 0.0f)
            r.m_r[i] = pA->m_r[i];
        else
            r.m_r[i] = pB->m_r[i];
    }
    const float scale = sub_0aebb90(g_181a770) ? 0.3f : 1.0f;
    r.m_r[1].m_start *= scale;
    r.m_r[1].m_end *= scale;
    *pFade0 = Unk_FadeCapped(r.m_r[0].m_start, r.m_r[0].m_end, pDist);
    *pFade1 = Unk_FadeClamped(r.m_r[1].m_start, r.m_r[1].m_end, pDist);
    return r;
}

// @func 0x00a62c60
// Sets up the camera of a light's local shadow.  Callers: RenderReflectiveShadowMap,
// RenderSpotShadow, DoLightCullingAndLocalShadowResolve, sub_0b10060.
void sub_0a62c60(const Unk_RuntimeLight* pLight, const Unk_LocalShadowInfo* pInfo, Unk_RenderCamera* pCam)
{
    Unk_Vec4f pos = pLight->m_pos;
    Unk_Vec4f dir = pLight->m_dir;
    Unk_Vec4f up = pLight->m_up;
    float nearDist = dir.m[3];
    float farDist = up.m[3];
    if ((pLight->m_flags & 0x40f) == 1 && pLight->m_74 > 1.0f) {
        nearDist = farDist / (pLight->m_74 + -1.0f);
        farDist = farDist + nearDist;
        UnkR_Store(pos, _mm_sub_ps(UnkR_Load(pos), _mm_mul_ps(_mm_set1_ps(nearDist), UnkR_Load(dir))));
    }
    farDist = farDist < pInfo->m_0f8 ? farDist : pInfo->m_0f8;
    if (nearDist > farDist) {
        sub_0c84610(2);
        sub_0c84640("Light found with zero radius\n");
        farDist = nearDist + 0.01f;
    }
    if ((pLight->m_flags & 0xf) == 2) {
        const float t = __builtin_tanf(pLight->m_58 * 0.5f);
        sub_0aab3f0(pCam, &pos, &dir, &up, false, nearDist, farDist, 1.0f / t, 1.0f);
    } else {
        const float s = pLight->m_5c;
        const float h = pLight->m_58 * s * 0.5f;
        float c = 1.0f / h;
        const U16 bit10 = pLight->m_flags & 0x400;
        if (bit10 == 0) {
            if (pLight->m_74 > 1.0f)
                c = nearDist / h;
            else if (pLight->m_74 == 0.0f)
                c = 1.0f / ((nearDist / farDist) * h);
        }
        sub_0aab3f0(pCam, &pos, &dir, &up, bit10 != 0, nearDist, farDist, c, 1.0f / s);
    }
    pCam->m_275 = 0;
}

// @func 0x00a63100
// Planes of the camera's view (side, near at 0, far at farDist when present).  Caller 0xabb470.
void sub_0a63100(Unk_LightCullFrustum* pFrustum, Unk_RenderCamera* pCam, float farDist)
{
    sub_0aa8850(pCam);
    pFrustum->m_numPlanes = sub_0aa9e70(pCam, &pFrustum->m_planes[0], NULL);
    sub_0aa9900(pCam, &pFrustum->m_planes[pFrustum->m_numPlanes], 0.0f);
    pFrustum->m_numPlanes++;
    if (sub_0aa97e0(pCam, &pFrustum->m_planes[pFrustum->m_numPlanes], farDist))
        pFrustum->m_numPlanes++;
}

// @func 0x00a63190
// Callers 0xa96dc0, 0xabb470 (tail).  UNRESOLVED: m_vecs holds 64 entries; the loop is not
// bounded by it.
void sub_0a63190(Unk_RuntimeLightList* pList)
{
    const U32 count = pList->m_count;
    for (U64 i = 0; i < count; ++i)   // 64-bit index [V cmp rdx, rax]
        pList->m_vecs[i] = pList->m_lights[i]->m_e0;
}

// @func 0x00a631d0
// The farthest light (largest m_7c) whose kind is not 'kind'.  No direct callers [V].
void sub_0a631d0(const Unk_RuntimeLightList* pList, U32* pIndex, Unk_Vec4f* pDist, U8 kind)
{
    __m128 best = _mm_set1_ps(-10000.0f);
    UnkR_Store(*pDist, best);
    *pIndex = 0xffffffff;
    for (U32 i = 0; i < pList->m_count; ++i) {
        const Unk_RuntimeLight* pLight = pList->m_lights[i];
        if (((pLight->m_flags >> 4) & 7) != kind && pLight->m_7c > _mm_cvtss_f32(best)) {
            best = _mm_set1_ps(pLight->m_7c);
            UnkR_Store(*pDist, best);
            *pIndex = i;
        }
    }
}

// @func 0x00a65c20
// Adds a light with distance pDist->x and shadow-slot kind 'kind' and returns its index.  When
// 32 or more lights already hold a kind, the farthest of them gives its kind up if *pDist is
// nearer in every lane; otherwise the new light gets kind 0.
U32 ApplyForLightIndex(Unk_RuntimeLightList* pList, const Unk_Vec4f* pDist, U32 kind)
{
    const U32 lightIndex = pList->m_count;
    U32 numWithKind = 0;
    for (U64 i = 0; i < lightIndex; ++i) {   // 64-bit index [V 0xa65c73]
        if ((pList->m_lights[i]->m_flags & 0x70) != 0)
            numWithKind++;
    }
    if (kind != 0 && numWithKind >= 0x20) {
        U32 farDistIndex = 0xffffffff;
        __m128 farDist = _mm_set1_ps(-10000.0f);
        for (U32 i = 0; i < lightIndex; ++i) {
            const Unk_RuntimeLight* pLight = pList->m_lights[i];
            if ((pLight->m_flags & 0x70) != 0 && pLight->m_7c > _mm_cvtss_f32(farDist)) {
                farDist = _mm_set1_ps(pLight->m_7c);
                farDistIndex = i;
            }
        }
        RECON_ASSERT(farDistIndex != (U32)-1, "farDistIndex != (U32F)-1", kFile, "ApplyForLightIndex", 0x195);
        U16 newKind = 0;
        if (_mm_movemask_ps(_mm_cmplt_ps(UnkR_Load(*pDist), farDist)) == 0xf) {
            // Original behaviour: indexes with 0xffffffff when the assert above fired.
            pList->m_lights[farDistIndex]->m_flags &= 0xff8f;
            newKind = (U16)((kind << 4) & 0x70);
        }
        if (pList->m_count < 0x1fa0) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x34;
            Unk_RuntimeLight* pLight = (Unk_RuntimeLight*)sub_0c81270(0x260, &ctx, 0x10);
            pLight->m_7c = pDist->m[0];
            pLight->m_flags = (U16)((pLight->m_flags & 0xff8f) | newKind);
            pList->m_lights[pList->m_count++] = pLight;
        } else {
            RECON_ASSERT_FAIL("0", kFile, "ApplyForLightIndex", "", 0x1a7);
        }
    } else {
        if (pList->m_count < 0x1fa0) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x34;
            Unk_RuntimeLight* pLight = (Unk_RuntimeLight*)sub_0c81270(0x260, &ctx, 0x10);
            pLight->m_7c = pDist->m[0];
            pLight->m_flags = (U16)((pLight->m_flags & 0xff8f) | ((kind << 4) & 0x70));
            pList->m_lights[pList->m_count++] = pLight;
        } else {
            RECON_ASSERT_FAIL("0", kFile, "ApplyForLightIndex", "", 0x1b6);
        }
    }
    return lightIndex;
}

// @func 0x00a65e80
// No direct callers [V].  UNRESOLVED: return type (eax = 0x20).
U32 sub_0a65e80()
{
    return 0x20;
}

// @func 0x00a65e90
// No direct callers [V].  UNRESOLVED: return type (al = 1).
bool sub_0a65e90()
{
    return true;
}

// @func 0x00a65ea0
// True when p->m_780 is set and the current frame's light index (frame +0xe8 -> +0x1e8) is
// -1 or equal to it.
bool sub_0a65ea0(const Unk_0a65ea0Obj* p)
{
    if (p->m_780 == -1)
        return false;
    if (*(const I32*)(*(U8* const*)(sub_09b1f00() + 0xe8) + 0x1e8) == -1)
        return true;
    return p->m_780 == *(const I32*)(*(U8* const*)(sub_09b1f00() + 0xe8) + 0x1e8);
}

// @func 0x00a65ef0
// No direct callers [V]; an empty function.
void sub_0a65ef0()
{
}

// @func 0x00a65f00
// No direct callers [V].  UNRESOLVED: return type (eax = 0).
U32 sub_0a65f00()
{
    return 0;
}

// @func 0x00a66580
// Eight vectors: (-x, y, -z), (-x, y, z), (x, y, z), (x, y, -z) of *pA, then of *pB, w = 0.
// No direct callers [V].
void sub_0a66580(Unk_Vec4f* pOut, const Unk_Vec4f* pA, const Unk_Vec4f* pB)
{
    // Each row re-reads its source vector (the stores may alias it) [V 0xa665ae, 0xa665e2].
    const Unk_Vec4f* src[2] = { pA, pB };
    for (I32 k = 0; k < 2; ++k) {
        const Unk_Vec4f* v = src[k];
        UnkR_Store(pOut[k * 4 + 0], _mm_setr_ps(-v->m[0], v->m[1], -v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 1], _mm_setr_ps(-v->m[0], v->m[1], v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 2], _mm_setr_ps(v->m[0], v->m[1], v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 3], _mm_setr_ps(v->m[0], v->m[1], -v->m[2], 0.0f));
    }
}

// @func 0x00a672d0
// No direct callers [V].  UNRESOLVED: return type (al = 1).
bool sub_0a672d0()
{
    return true;
}

// @func 0x00a672e0
// Empty; called by DoLightCullingAndLocalShadowResolve.
void sub_0a672e0()
{
}

// UNRESOLVED (not reconstructed; dense SIMD or too large to reconstruct faithfully here):
//   sub_0a62e10 (746 bytes): builds the light's matrices at +0x120..+0x19f from type, angle and
//     axes (tanf for type 2); reads xmm0 uninitialised on one path;
//   sub_0a63240 (1644), sub_0a638b0 (1841), sub_0a63ff0 (3614), sub_0a64e10 (3587),
//   sub_0a65f10 (1636), sub_0a666a0 (3107): per-light-type registration into the light list
//     (call sub_0a629e0, sub_0a62e10, ApplyForLightIndex, AddGeometry).
