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
// All 23 functions are reconstructed.
//
// Names with image evidence: ApplyForLightIndex, farDistIndex (assert text in 0xa65c20).
// Everything else is sub_/m_/INFERRED.
//
// Reconstructed by o55-ndfx-2; sub_0a62e10, sub_0a63240, sub_0a638b0 and sub_0a65f10 by render-91
// (compared bit for bit with the original code run natively on 20000 random inputs each);
// sub_0a63ff0, sub_0a64e10 and sub_0a666a0 by render-92 (same comparison, 100000 inputs each).
#include <stddef.h>
#include <stdint.h>
#include <math.h>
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
#include "unk/joint-modifiers.h"  // sub_0a74fc0 (clock)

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

// @func 0x00a62e10
// Volume matrix of a light: rows +0x120 and their transpose +0x160.  Types 1 and 2 get a frustum
// box (side, direction, up scaled by half width, far distance, half height) and an up vector made
// orthogonal to the direction; every other type gets a scale by the radius.  Row 3: the position.
// No float argument: the xmm0 read at 0xa62e96 is a vinsertps whose immediate (0xeb) zeroes every
// lane that would come from it.
void sub_0a62e10(Unk_RuntimeLight* pLight)
{
    Unk_RuntimeLightFull* p = (Unk_RuntimeLightFull*)pLight;
    const U32 flags = p->m_flags;
    const U32 type = flags & 0xf;
    const __m128 zero = _mm_setzero_ps();
    const __m128 wOne = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __m128 r0, r1, r2, r3;
    if ((U16)(type - 1) <= 1) {
        const __m128 up = UnkR_Load(p->m_30);
        const __m128 farDist = UnkV_Splat3(up);
        __m128 scaleX, scaleZ;
        if (type == 2) {
            const __m128 t = _mm_set1_ps(__builtin_tanf(p->m_58 * 0.5f));
            scaleX = _mm_mul_ps(_mm_mul_ps(t, farDist), _mm_set1_ps(1.051462173461914f));
            scaleZ = scaleX;
        } else {
            scaleZ = _mm_set1_ps(p->m_58 * 0.5f);
            if ((flags & 0x400) == 0) {
                if (p->m_74 > 1.0f)
                    scaleZ = _mm_mul_ps(scaleZ, _mm_set1_ps(p->m_74));
                else if (p->m_74 != 0.0f)
                    scaleZ = _mm_mul_ps(scaleZ, _mm_mul_ps(farDist, UnkV_RecipNR(_mm_set1_ps(p->m_20.m[3]))));
            }
            scaleX = _mm_mul_ps(scaleZ, _mm_set1_ps(p->m_5c));
        }
        const __m128 dir = UnkR_Load(p->m_20);
        const __m128 pos = UnkR_Load(p->m_00);
        const __m128 dirYzx = _mm_permute_ps(dir, 0x09);
        // side = normalize(cross(dir, up)), no zero-length test [V 0xa62fa2]
        __m128 side = _mm_sub_ps(_mm_mul_ps(dir, _mm_permute_ps(up, 0x09)), _mm_mul_ps(dirYzx, up));
        side = _mm_permute_ps(_mm_blend_ps(side, zero, 8), 0xc9);
        side = _mm_mul_ps(side, UnkV_RsqrtNR(UnkV_Dot3(side, side)));
        side = _mm_blend_ps(side, zero, 8);
        // newUp = cross(side, dir)
        __m128 newUp = _mm_sub_ps(_mm_mul_ps(dirYzx, side), _mm_mul_ps(dir, _mm_permute_ps(side, 0x09)));
        newUp = _mm_permute_ps(_mm_blend_ps(newUp, zero, 8), 0xc9);
        UnkR_Store(p->m_30, _mm_blend_ps(newUp, up, 8));   // the far distance in w is kept
        r0 = _mm_blend_ps(_mm_mul_ps(scaleX, side), zero, 8);
        r1 = _mm_blend_ps(_mm_mul_ps(farDist, dir), zero, 8);
        r2 = _mm_blend_ps(_mm_mul_ps(scaleZ, newUp), zero, 8);
        r3 = _mm_blend_ps(pos, wOne, 8);
    } else {
        const __m128 pos = UnkR_Load(p->m_00);
        const __m128 radius = UnkV_Splat3(pos);
        r0 = _mm_blend_ps(zero, radius, 1);
        r1 = _mm_blend_ps(zero, radius, 2);
        r2 = _mm_blend_ps(zero, radius, 4);
        r3 = _mm_blend_ps(pos, wOne, 8);
    }
    UnkR_Store(p->m_120[0], r0);
    UnkR_Store(p->m_120[1], r1);
    UnkR_Store(p->m_120[2], r2);
    UnkR_Store(p->m_120[3], r3);
    const __m128 t0 = _mm_unpacklo_ps(r0, r1);
    const __m128 t1 = _mm_unpacklo_ps(r2, r3);
    const __m128 t2 = _mm_unpackhi_ps(r0, r1);
    const __m128 t3 = _mm_unpackhi_ps(r2, r3);
    UnkR_Store(p->m_160[0], _mm_movelh_ps(t0, t1));
    UnkR_Store(p->m_160[1], _mm_movehl_ps(t1, t0));
    UnkR_Store(p->m_160[2], _mm_movelh_ps(t2, t3));
    UnkR_Store(p->m_160[3], _mm_movehl_ps(t3, t2));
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

// The view block fields read below lie past the declared part of Unk_1a88070 (pView->m_10).
// INFERRED helper.
static inline const U8* Unk_LightViewBlock(const Unk_RenderViewCtx* pView)
{
    return (const U8*)pView->m_10;
}

// @func 0x00a63240
// Adds a dynamic light to the view's list: world locator, colour tint and intensity scale of the
// view (not for lights with m_132 or m_133), fade over the last m_14c ticks of the lifetime, then
// the registration function of the light's type.  Callers: sub_08ca140, sub_0a96dc0.
void sub_0a63240(Unk_RuntimeLightList* pList, uint8_t* pObj, uint8_t flag, Unk_RenderViewCtx* pView)
{
    DynamicGameLight* pLight = (DynamicGameLight*)pObj;
    const __m128 worldPos = sub_0a67c10(pLight).m_pos.m;
    const __m128 q = sub_0a67c10(pLight).m_rot.m;   // the locator is evaluated twice [V 0xa6327b]

    float scale;
    __m128 tint;
    if (pLight->m_132 || pLight->m_133) {
        scale = 1.0f;
        tint = _mm_set1_ps(1.0f);
    } else {
        const float* pTint = (const float*)(Unk_LightViewBlock(pView) + 0x10b0);
        tint = _mm_setr_ps(pTint[1], pTint[2], pTint[3], 1.0f);
        scale = pTint[0];
    }
    const __m128 color = _mm_setr_ps(pLight->m_c8[0], pLight->m_c8[1], pLight->m_c8[2], 0.0f);
    const __m128 vec20 = _mm_setr_ps(pLight->m_d8[0], pLight->m_d8[1], pLight->m_d8[2], 0.0f);
    float intensity = scale * pLight->m_e8;

    if (pLight->m_14c > 0) {
        const float age = (float)(I32)(sub_0a74fc0()->m_frame - pLight->m_148) / 300.0f;
        const float life = (float)pLight->m_144 / 300.0f;
        const float fade = (float)pLight->m_14c / 300.0f;
        if (fade > life - age) {
            const float start = life - fade;
            float t = (age - start) / (life - start);
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            intensity *= (1.0f - t) + t * 0.0f;   // lerp(1, 0, t) [V 0xa633cf]
        }
    }
    if (g_181a770[0x176] == 0)
        return;

    // Third axis of the rotation quaternion.
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 ax = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 ay = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 az = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 dir = _mm_unpackhi_ps(_mm_unpackhi_ps(ax, az), ay);
    dir = _mm_add_ps(_mm_add_ps(dir, dir), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    dir = _mm_blend_ps(dir, _mm_setzero_ps(), 8);
    const __m128 pos = _mm_blend_ps(worldPos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);

    // In all three descriptions the flag bits above the ones set here (point 24-31, type 1 28-31,
    // type 2 20-31) keep uninitialised stack contents in the image [V 0xa63523, 0xa63798,
    // 0xa63627]; they are 0 here.
    switch (pLight->m_00) {
    case 0: {
        Unk_PointLightDesc desc = Unk_PointLightDesc();
        UnkR_Store(desc.m_00, pos);
        UnkR_Store(desc.m_10, _mm_mul_ps(tint, color));
        UnkR_Store(desc.m_20, vec20);
        desc.m_30 = pLight->m_c4;
        desc.m_34 = intensity;
        desc.m_38 = pLight->m_ec;
        desc.m_3c = (U32)pLight->m_10d | ((U32)pLight->m_10e << 8) | ((U32)pLight->m_131 << 21);
        desc.m_40 = 0xffffffff;
        desc.m_4c = pLight->m_f8;
        desc.m_50 = pLight->m_fc;
        __builtin_memcpy(&desc.m_78, &pLight->m_118[2], 8);
        desc.m_80 = pLight->m_10f;
        desc.m_84 = pLight->m_110;
        desc.m_88 = pLight->m_114;
        desc.m_8c = pLight->m_100;
        desc.m_90 = pLight->m_108;
        sub_0a638b0(pList, pView, &desc, flag);
        break;
    }
    case 1: {
        Unk_ConeLightDesc desc = Unk_ConeLightDesc();
        UnkR_Store(desc.m_00, pos);
        UnkR_Store(desc.m_10, _mm_mul_ps(tint, color));
        UnkR_Store(desc.m_20, dir);
        desc.m_40 = pLight->m_c4;
        desc.m_44 = intensity;
        desc.m_48 = pLight->m_ec;
        desc.m_4c = pLight->m_f0;
        desc.m_50 = pLight->m_f4;
        // m_130 and m_131 are not reduced to one bit; m_131's bit 25 replaces m_130's [V 0xa6380f].
        desc.m_54 = (U32)pLight->m_10d | ((U32)pLight->m_10e << 8) | (((U32)pLight->m_130 << 21) & 0x1de00000)
                  | ((U32)pLight->m_131 << 25);
        desc.m_58 = 0xffffffff;
        desc.m_64 = pLight->m_f8;
        desc.m_68 = pLight->m_fc;
        __builtin_memcpy(&desc.m_90, &pLight->m_118[4], 8);
        __builtin_memcpy(&desc.m_98, &pLight->m_118[2], 8);
        desc.m_a0 = pLight->m_100;
        desc.m_a4 = pLight->m_104;
        desc.m_a8 = pLight->m_108;
        const I32 tick = sub_0a74fc0()->m_frame;
        const float* pRates = (const float*)&pLight->m_138;
        sub_0c1efe0(&tick, &desc.m_b8, &desc.m_bc, pRates[0], pRates[1]);
        sub_0a63ff0(pList, pView, &desc, flag);
        break;
    }
    case 2: {
        Unk_ConeLightDesc desc = Unk_ConeLightDesc();
        UnkR_Store(desc.m_00, pos);
        UnkR_Store(desc.m_10, _mm_loadu_ps(pLight->m_c8));   // untinted, w = m_d4 [V 0xa6361f]
        UnkR_Store(desc.m_20, dir);
        UnkR_Store(desc.m_30, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        desc.m_40 = pLight->m_c4;
        desc.m_44 = intensity;
        desc.m_48 = pLight->m_ec;
        desc.m_4c = pLight->m_f0;
        desc.m_50 = pLight->m_f0;
        desc.m_54 = ((U32)pLight->m_10e << 8) | ((U32)pLight->m_131 << 17) | 0x10000;
        desc.m_58 = 0xffffffff;
        desc.m_5c = 0.1f;
        desc.m_60 = pLight->m_c4;
        desc.m_64 = pLight->m_f8;
        desc.m_68 = pLight->m_fc;
        __builtin_memcpy(&desc.m_90, &pLight->m_118[4], 8);
        __builtin_memcpy(&desc.m_98, &pLight->m_118[2], 8);
        const I32 tick = sub_0a74fc0()->m_frame;
        const float* pRates = (const float*)&pLight->m_138;
        sub_0c1efe0(&tick, &desc.m_b8, &desc.m_bc, pRates[0], pRates[1]);
        sub_0a64e10(pList, pView, &desc, flag);
        break;
    }
    }
}

// Distance from the view's camera to the surface of the sphere, splatted [V 0xa639b2..0xa63a41].
// INFERRED helper.
static inline __m128 Unk_LightViewDistance(const Unk_RenderViewCtx* pView, const Unk_Vec4& sphere)
{
    const __m128 cam = _mm_blend_ps(UnkR_Load(sub_0abb180(pView)->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const __m128 d = _mm_sub_ps(sphere.m, cam);
    return _mm_sub_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), UnkV_Splat3(sphere.m));
}

// Default fade ranges of the view [V 0xa63a52..0xa63ab1].  INFERRED helper.
static inline Unk_LightFade Unk_LightViewFade(const Unk_RenderViewCtx* pView)
{
    const U8* pBlock = Unk_LightViewBlock(pView);
    Unk_LightFade r;
    r.m_r[0] = *(const Unk_LightFadeRange*)(pBlock + 0x3e8);
    r.m_r[1] = *(const Unk_LightFadeRange*)(pBlock + 0x3e0);
    r.m_r[2] = *(const Unk_LightFadeRange*)(pBlock + 0x448);
    r.m_r[3] = *(const Unk_LightFadeRange*)(pBlock + 0x450);
    return r;
}

// True when the list holds a type 0 light with the same shadow mode, kind, radius and position.
// Original behaviour: the radius difference is compared without an absolute value, so any light
// with a smaller radius also counts [V 0xa63b53, 0xa661b5].  INFERRED helper.
static inline bool Unk_HasSameLight(const Unk_RuntimeLightList* pList, const Unk_Vec4f& pos, const float& radius,
                                    const U32& kindFlags, U32 shadow)
{
    const U32 count = pList->m_count;
    Unk_RuntimeLight* const* ppLights = pList->m_lights;
    const __m128 eps = _mm_set1_ps(1e-05f);
    for (U32 i = 0; i < count; ++i) {
        const Unk_RuntimeLight* pLight = ppLights[i];
        const U32 flags = pLight->m_flags;
        if ((flags & 0xf) != 0 || ((flags >> 4) & 7) != shadow || ((flags >> 7) & 7) != (kindFlags & 0xff))
            continue;
        const __m128 p = UnkR_Load(pLight->m_pos);
        if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_sub_ps(UnkV_Splat3(p), _mm_set1_ps(radius)), eps)))
            continue;
        const __m128 d = _mm_sub_ps(p, UnkR_Load(pos));
        if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), eps)))
            return true;
    }
    return false;
}

// 1 / (end - start) and -start / (end - start), or (0, 0) without a range [V 0xa63e10..0xa63e60].
// INFERRED helper.
static inline void Unk_SetLightFadeScale(Unk_RuntimeLightFull* pLight, const Unk_LightFadeRange& r)
{
    const float start = r.m_start, end = r.m_end;
    if (start != 0.0f || end != 0.0f) {
        const float k = 1.0f / (end - start);
        pLight->m_80 = k;
        pLight->m_84 = -(start * k);
    } else {
        pLight->m_80 = 0.0f;
        pLight->m_84 = 0.0f;
    }
}

// @func 0x00a638b0
// Registers a point light (runtime type 0) in the list unless it is black, outside the frustum,
// faded out, a duplicate, or disabled by the render options (+0x14d: lights with a shadow slot,
// +0x14f: lights without one [I]), and queues its volume geometry.  The last argument is not read.
// Callers: AddGameRuntimeLights, sub_0a63240, sub_0c1f080, sub_0c1f220.
void sub_0a638b0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_PointLightDesc* pDesc, U8)
{
    const I32 mode = sub_0aebf30((const Unk_RenderOptions*)g_181a770);
    if (pDesc == NULL || mode == 0)
        return;
    if (pDesc->m_10.m[2] == 0.0f && pDesc->m_10.m[0] == 0.0f && pDesc->m_10.m[1] == 0.0f)
        return;
    if (pDesc->m_34 == 0.0f)
        return;
    const float nearDist = pDesc->m_44 > 0.0f ? pDesc->m_44 : 0.15f;
    float farDist = pDesc->m_48 > 0.0f ? pDesc->m_48 : pDesc->m_30;
    farDist = farDist < pDesc->m_30 ? farDist : pDesc->m_30;
    if (nearDist >= farDist)
        return;

    const Unk_Vec4 sphere(_mm_blend_ps(_mm_set1_ps(farDist), UnkR_Load(pDesc->m_00), 7));
    const int visible = sub_0c72e30((const Unk_PlaneSet*)((const U8*)pList + 0x530), sphere);
    Unk_Vec4f dist;
    UnkR_Store(dist, Unk_LightViewDistance(pView, sphere));
    const Unk_LightFade viewFade = Unk_LightViewFade(pView);
    float fade0 = 0.0f;
    float fade1 = 0.0f;
    const Unk_LightFade fade = sub_0a629e0(&fade0, &fade1, dist.m, &pDesc->m_54, &viewFade);
    if (visible == 0 || 0.0f > fade0)
        return;
    U32 shadow = 0;
    if (fade1 > 0.0f)
        shadow = (pDesc->m_3c >> 8) & 0xff;
    if (Unk_HasSameLight(pList, pDesc->m_00, pDesc->m_30, pDesc->m_3c, shadow))
        return;
    const U8 slotKind = shadow == 1 ? 2 : (U8)shadow;
    if (slotKind != 0 && g_181a770[0x14d] == 0)
        return;
    if ((g_181a770[0x14f] | slotKind) == 0)
        return;
    const Unk_Vec4f lightDist = dist;
    const U32 index = ApplyForLightIndex(pList, &lightDist, slotKind);
    if (index == (U32)-1)
        return;

    const __m128 zero = _mm_setzero_ps();
    Unk_RuntimeLightFull* pLight = (Unk_RuntimeLightFull*)pList->m_lights[index];
    pLight->m_64 = 0xff;
    UnkR_Store(pLight->m_00, _mm_blend_ps(_mm_set1_ps(pDesc->m_30), UnkR_Load(pDesc->m_00), 7));
    const __m128 color = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(pDesc->m_34), UnkR_Load(pDesc->m_10)), _mm_set1_ps(fade0));
    UnkR_Store(pLight->m_10, _mm_blend_ps(color, _mm_set1_ps(pDesc->m_4c), 8));
    UnkR_Store(pLight->m_20, _mm_setr_ps(0.0f, 0.0f, 0.0f, nearDist));
    UnkR_Store(pLight->m_30, _mm_setr_ps(0.0f, 0.0f, 0.0f, farDist));
    pLight->m_58 = 0.0f;
    pLight->m_6c = (pLight->m_6c & ~0x20u) | ((pDesc->m_3c >> 16) & 0x20);
    pLight->m_5c = 0.0f;
    pLight->m_flags &= 0xfff0;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfc7f) | ((pDesc->m_3c & 7) << 7));
    pLight->m_50 = pDesc->m_50;
    pLight->m_54 = pDesc->m_38;
    pLight->m_230 = pDesc->m_20;
    pLight->m_6c = (pLight->m_6c & ~0x40u) | ((pDesc->m_3c >> 14) & 0x40);
    pLight->m_6c = (pLight->m_6c & ~0x8000u) | ((pDesc->m_3c >> 8) & 0x8000);
    pLight->m_6c = (pLight->m_6c & ~0x4000u) | ((pDesc->m_3c >> 8) & 0x4000);
    pLight->m_68 = pDesc->m_40;
    pLight->m_6c &= ~0x100u;
    UnkR_Store(pLight->m_100, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(pLight->m_e0, sphere.m);
    const __m128 negInvSq = _mm_sub_ps(zero, UnkV_RecipNR(_mm_set1_ps(pDesc->m_30 * pDesc->m_30)));
    UnkR_Store(pLight->m_f0, _mm_blend_ps(negInvSq, UnkR_Load(pDesc->m_00), 7));
    const __m128 cam = _mm_blend_ps(UnkR_Load(sub_0abb180(pView)->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    UnkR_Store(pLight->m_110, _mm_blend_ps(_mm_sub_ps(UnkR_Load(pDesc->m_00), cam), negInvSq, 8));
    pLight->m_c8 = pDesc->m_78;
    pLight->m_d0 = 0;
    pLight->m_6c = (pLight->m_6c & 0xfffefff1) | 0x10000;
    Unk_SetLightFadeScale(pLight, fade.m_r[1]);
    pLight->m_88 = pDesc->m_94;
    pLight->m_8c = pDesc->m_98[0];
    pLight->m_90 = pDesc->m_98[1];
    pLight->m_94[0] = fade.m_r[2];
    pLight->m_94[1] = fade.m_r[3];
    pLight->m_70 = pDesc->m_8c;
    pLight->m_70 = 0.0f;   // overwrites the value just stored [V 0xa63eb3, 0xa63eb9]
    pLight->m_78 = 0.0f;
    pLight->m_6c &= ~0x80u;
    pLight->m_40[0] = 1.0f / pDesc->m_30;
    pLight->m_40[1] = 0.0f;
    const float kind = (float)(I32)(pDesc->m_3c & 0xff);
    pLight->m_40[2] = (kind + kind + 1.0f) * 0.125f;
    pLight->m_40[3] = fade1;
    pLight->m_a8 = pDesc->m_80;
    pLight->m_ac = pDesc->m_84;
    pLight->m_a4 = pDesc->m_88;
    pLight->m_6c &= ~0x200u;
    sub_0a62e10((Unk_RuntimeLight*)pLight);

    Unk_PostGeometry* pGeo = (Unk_PostGeometry*)g_1a793c0;
    const __m128 pos = UnkR_Load(pLight->m_00);
    const float size = pLight->m_00.m[3] * pGeo->m_meshes[0].m_0c;
    Unk_Mat44 mat;
    mat.row[0].m = _mm_setr_ps(size, 0.0f, 0.0f, 0.0f);
    mat.row[1].m = _mm_setr_ps(0.0f, size, 0.0f, 0.0f);
    mat.row[2].m = _mm_setr_ps(0.0f, 0.0f, size, 0.0f);
    mat.row[3].m = _mm_blend_ps(pos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    Unk_PostGeoItem* pItem = AddGeometry(pGeo, 0, &mat, NULL, 0.0f);
    pLight->m_248 = pItem;
    pLight->m_250 = pItem;
}

// ---- helpers of sub_0a63ff0, sub_0a64e10 and sub_0a666a0 (inlined in the image; INFERRED) ----

// Fields of the light and of the list that their declared types (unk/ndlib-fx.h) leave as padding.
template <class T> static inline T& Rl_At(void* p, U32 offset) { return *(T*)((U8*)p + offset); }
static inline const Unk_PlaneSet* Rl_Frustum(const Unk_RuntimeLightList* pList)
{
    return (const Unk_PlaneSet*)((const U8*)pList + 0x530);
}
static inline float Rl_SettingF(const Unk_RenderViewCtx* pView, U32 offset)
{
    return *(const float*)((const U8*)pView->m_10 + offset);
}
static inline __m128 Rl_SetW(__m128 v, __m128 w) { return _mm_blend_ps(v, w, 8); }
static inline __m128 Rl_PointW1() { return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f); }
static inline __m128 Rl_CameraPos(const Unk_RenderViewCtx* pView)
{
    return Rl_SetW(UnkR_Load(sub_0abb180(pView)->m_230), Rl_PointW1());
}
// |v| (xyz), 0 when the square is below FLT_MIN.
static inline __m128 Rl_Length(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v, v)); }
// Normalised with w = 0, no zero-length guard.
static inline __m128 Rl_UnitW0(__m128 v) { return Rl_SetW(UnkR_Normalize(v), _mm_setzero_ps()); }
// a - b < 1e-5 in every lane: a one-sided test (no absolute value), as in the image.
static inline bool Rl_NotAbove(__m128 a, __m128 b)
{
    return UnkV_AllTrue(_mm_cmplt_ps(_mm_sub_ps(a, b), _mm_set1_ps(1e-5f)));
}
static inline bool Rl_SamePoint(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    const __m128 d = _mm_sub_ps(UnkR_Load(a), UnkR_Load(b));
    return UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), _mm_set1_ps(1e-5f)));
}
// The view's fade ranges: settings (+0x3d4, +0x3d8), (+0x3cc, +0x3d0), +0x448 and +0x450.
static inline Unk_LightFade Rl_ViewFade(const Unk_RenderViewCtx* pView)
{
    const U8* pSet = (const U8*)pView->m_10;
    Unk_LightFade f;
    f.m_r[0].m_start = *(const float*)(pSet + 0x3d4);
    f.m_r[0].m_end = *(const float*)(pSet + 0x3d8);
    f.m_r[1].m_start = *(const float*)(pSet + 0x3cc);
    f.m_r[1].m_end = *(const float*)(pSet + 0x3d0);
    f.m_r[2] = *(const Unk_LightFadeRange*)(pSet + 0x448);
    f.m_r[3] = *(const Unk_LightFadeRange*)(pSet + 0x450);
    return f;
}
// Up vector of the desc, or an axis away from the direction when it is zero in all four lanes.
static inline __m128 Rl_UpOrDefault(const Unk_ConeLightDesc* pDesc)
{
    const __m128 up = UnkR_Load(pDesc->m_30);
    if (!UnkV_AllTrue(_mm_cmpeq_ps(up, _mm_setzero_ps())))
        return up;
    return __builtin_fabsf(pDesc->m_20.m[1]) > 0.99f ? _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)
                                                     : _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}
// Light +0x80 / +0x84: scale and offset of fade range 1 (zeros for an empty range).
static inline void Rl_StoreFadeScale(Unk_RuntimeLightFull* pLight, const Unk_LightFadeRange& r)
{
    if (r.m_start != 0.0f || r.m_end != 0.0f) {
        const float inv = 1.0f / (r.m_end - r.m_start);
        pLight->m_80 = inv;
        pLight->m_84 = -(r.m_start * inv);
    } else {
        pLight->m_80 = 0.0f;
        pLight->m_84 = 0.0f;
    }
}
// Rows of diag(s, s, s, 1) * (a, b, c, p), multiplied out in full like the image.
static inline void Rl_ScaledFrame(Unk_Mat44* pOut, __m128 a, __m128 b, __m128 c, __m128 p, float scale)
{
    const __m128 s = _mm_set1_ps(scale);
    const __m128 z = _mm_setzero_ps();
    const __m128 az = _mm_mul_ps(a, z), bz = _mm_mul_ps(b, z), cz = _mm_mul_ps(c, z), pz = _mm_mul_ps(p, z);
    pOut->row[0].m = _mm_add_ps(pz, _mm_add_ps(_mm_add_ps(bz, _mm_mul_ps(a, s)), cz));
    pOut->row[1].m = _mm_add_ps(pz, _mm_add_ps(_mm_add_ps(_mm_mul_ps(b, s), az), cz));
    pOut->row[2].m = _mm_add_ps(pz, _mm_add_ps(_mm_add_ps(bz, az), _mm_mul_ps(c, s)));
    pOut->row[3].m = _mm_add_ps(p, _mm_add_ps(_mm_add_ps(bz, az), cz));
}
// Four corners (-x, d, -z), (-x, d, z), (x, d, z), (x, d, -z).
static inline void Rl_StoreQuad(float* pOut, float x, float z, float d)
{
    const float nx = 0.0f - x, nz = 0.0f - z;
    _mm_storeu_ps(pOut + 0, _mm_setr_ps(nx, d, nz, 0.0f));
    _mm_storeu_ps(pOut + 4, _mm_setr_ps(nx, d, z, 0.0f));
    _mm_storeu_ps(pOut + 8, _mm_setr_ps(x, d, z, 0.0f));
    _mm_storeu_ps(pOut + 12, _mm_setr_ps(x, d, nz, 0.0f));
}

// @func 0x00a63ff0
// Adds a cone light (type 2) to the view's light list: rejects empty or out-of-view lights and
// (one-sided test) lights equal to one already in the list, then fills the light and queues its
// volume, a partial sphere of mesh 1 [I]; a second volume when +0x70 / +0x74 scale it.  A cone
// angle of 0 gives a sphere volume around a shifted centre.  'flag' is never read.
// Callers: sub_0a63240, sub_0c1f220, AddGameRuntimeLights.
void sub_0a63ff0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_ConeLightDesc* pDesc, U8 flag)
{
    (void)flag;
    if (sub_0aebf30((const Unk_RenderOptions*)g_181a770) == 0)
        return;
    if (pDesc->m_10.m[2] == 0.0f && pDesc->m_10.m[0] == 0.0f && pDesc->m_10.m[1] == 0.0f)
        return;
    if (pDesc->m_44 == 0.0f)
        return;
    const float angle = pDesc->m_4c;
    if (!(3.14159250f > angle))
        return;
    const float inner = pDesc->m_50;
    if (!(angle >= inner))
        return;
    const float radius = pDesc->m_40;
    float nearDist = 0.0f;
    float farDist = radius;
    if (angle != 0.0f) {
        nearDist = 0.0f < pDesc->m_5c ? pDesc->m_5c : 0.1f;
        const float f = 0.0f < pDesc->m_60 ? pDesc->m_60 : radius;
        farDist = f < radius ? f : radius;
    }
    if (nearDist >= farDist)
        return;

    Unk_Vec4 sphere;
    if (angle == 0.0f) {
        const float offset = pDesc->m_5c;
        const __m128 c = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(offset), UnkR_Load(pDesc->m_20)), _mm_set1_ps(0.5f)),
                                    UnkR_Load(pDesc->m_00));
        sphere.m = Rl_SetW(c, _mm_set1_ps((float)((double)radius + (double)offset * 0.5)));
    } else {
        const float half = farDist * 0.5f;
        const __m128 r = _mm_set1_ps(half / cosf(angle * 0.5f));
        sphere.m = Rl_SetW(_mm_add_ps(_mm_mul_ps(r, UnkR_Load(pDesc->m_20)), UnkR_Load(pDesc->m_00)), r);
    }
    const int visible = sub_0c72e30(Rl_Frustum(pList), sphere);

    Unk_Vec4f dist;   // distance to the surface of the sphere, splatted
    const __m128 toCamera = _mm_sub_ps(sphere.m, Rl_CameraPos(pView));
    UnkR_Store(dist, _mm_sub_ps(Rl_Length(toCamera), UnkV_Splat3(sphere.m)));
    const Unk_LightFade viewFade = Rl_ViewFade(pView);
    float fade0 = 0.0f, fade1 = 0.0f;
    const Unk_LightFade fade = sub_0a629e0(&fade0, &fade1, &dist.m[0], &pDesc->m_6c, &viewFade);
    if (visible == 0)
        return;
    if (0.0f > fade0)
        return;
    U32 kind = 0;
    if (fade1 > 0.0f)
        kind = (pDesc->m_54 >> 8) & 0xff;

    const U32 count = pList->m_count;
    for (U32 i = 0; i < count; ++i) {
        const Unk_RuntimeLightFull* p = (const Unk_RuntimeLightFull*)pList->m_lights[i];
        const U32 fl = p->m_flags;
        if ((fl & 0xf) == 2 && ((fl >> 4) & 7) == kind && ((fl >> 7) & 7) == (pDesc->m_54 & 0xff) &&
            Rl_NotAbove(_mm_set1_ps(p->m_58), _mm_set1_ps(angle)) &&
            Rl_NotAbove(_mm_set1_ps(p->m_5c), _mm_set1_ps(inner)) &&
            Rl_NotAbove(UnkV_Splat3(UnkR_Load(p->m_00)), _mm_set1_ps(radius)) &&
            Rl_SamePoint(p->m_00, pDesc->m_00))
            return;
    }
    if (angle == 0.0f)
        kind = 0;
    if (kind != 0 && g_181a770[0x14e] == 0)
        return;
    if ((g_181a770[0x150] | kind) == 0)
        return;

    const Unk_Vec4f distArg = dist;
    const U32 index = ApplyForLightIndex(pList, &distArg, kind);
    if (index == 0xffffffff)
        return;
    Unk_RuntimeLightFull* pLight = (Unk_RuntimeLightFull*)pList->m_lights[index];
    UnkR_Store(pLight->m_00, Rl_SetW(UnkR_Load(pDesc->m_00), _mm_set1_ps(radius)));
    UnkR_Store(pLight->m_10, Rl_SetW(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(pDesc->m_44), UnkR_Load(pDesc->m_10)),
                                                _mm_set1_ps(fade0)), _mm_set1_ps(pDesc->m_64)));
    const __m128 dir = UnkR_Load(pDesc->m_20);
    UnkR_Store(pLight->m_20, dir);
    UnkR_Store(pLight->m_20, Rl_SetW(dir, _mm_set1_ps(angle == 0.0f ? pDesc->m_5c : nearDist)));
    pLight->m_6c = (pLight->m_6c & ~0x40u) | ((pDesc->m_54 >> 14) & 0x40);       // bit 6 = desc bit 20
    pLight->m_6c = (pLight->m_6c & ~0x100u) | ((pDesc->m_54 >> 16) & 0x100);     // bit 8 = desc bit 24
    pLight->m_6c = (pLight->m_6c & ~0x3c00u) | ((pDesc->m_54 >> 6) & 0x3c00);    // bits 10-13 = desc 16-19
    pLight->m_6c = (pLight->m_6c & ~0x20u) | ((pDesc->m_54 >> 20) & 0x20);       // bit 5 = desc bit 25
    UnkR_Store(pLight->m_30, Rl_SetW(Rl_UpOrDefault(pDesc), _mm_set1_ps(farDist)));
    pLight->m_58 = angle;
    pLight->m_5c = angle == inner ? angle * 0.5f : inner;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfff0) | 2);
    pLight->m_flags = (U16)((pLight->m_flags & 0xfc7f) | ((pDesc->m_54 & 7) << 7));
    pLight->m_50 = pDesc->m_68;
    pLight->m_54 = pDesc->m_48;
    if (angle == 0.0f) {
        UnkR_Store(pLight->m_100, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    } else {
        const float cosOuter = cosf(angle * 0.5f);
        const float cosInner = cosf(pLight->m_5c * 0.5f);
        const float a = cosOuter - cosInner;
        const float b = 1.0f - cosOuter;
        UnkR_Store(pLight->m_100, _mm_setr_ps(-1.0f / a, cosOuter / a, 1.0f / b, -cosOuter / b));
    }
    const __m128 negInvSq = _mm_sub_ps(_mm_setzero_ps(), UnkV_RecipNR(_mm_set1_ps(radius * radius)));
    UnkR_Store(pLight->m_e0, sphere.m);
    UnkR_Store(pLight->m_f0, Rl_SetW(UnkR_Load(pDesc->m_00), negInvSq));
    const __m128 camPos = Rl_CameraPos(pView);
    UnkR_Store(pLight->m_110, Rl_SetW(_mm_sub_ps(UnkR_Load(pDesc->m_00), camPos), negInvSq));
    pLight->m_c8 = pDesc->m_98;
    pLight->m_d0 = pDesc->m_90;
    pLight->m_6c &= ~6u;
    pLight->m_6c = (pLight->m_6c & ~8u) | ((pDesc->m_54 >> 18) & 8);             // bit 3 = desc bit 21
    const U32 bit3 = pLight->m_6c & 8;
    pLight->m_6c = (pLight->m_6c & ~0x10u) | ((pDesc->m_54 >> 18) & 0x10);       // bit 4 = desc bit 22
    const U32 bit4 = pLight->m_6c & 0x10;
    pLight->m_6c = (pLight->m_6c & ~0x8000u) | ((pDesc->m_54 >> 12) & 0x8000);   // bit 15 = desc bit 27
    pLight->m_6c = (pLight->m_6c & ~0x4000u) | ((pDesc->m_54 >> 12) & 0x4000);   // bit 14 = desc bit 26
    pLight->m_68 = pDesc->m_58;
    if (bit3 != 0 && bit4 != 0)
        Rl_At<I32>(pList, 0x780) = (I32)index;   // Unk_0a65ea0Obj::m_780
    pLight->m_6c |= 0x10000;
    pLight->m_64 = 0xff;
    const U32 bit9 = kind != 0 ? 0 : (U32)(((pDesc->m_54 >> 8) & 0xff) != 0);
    pLight->m_6c = (pLight->m_6c & ~0x200u) | (bit9 << 9);
    // Desc bit 21 takes +0x88 / +0x8c from the view's settings.
    pLight->m_88 = *((pDesc->m_54 & 0x200000) ? (const U32*)((const U8*)pView->m_10 + 0x428) : &pDesc->m_ac[0]);
    pLight->m_8c = *((pDesc->m_54 & 0x200000) ? (const U32*)((const U8*)pView->m_10 + 0x42c) : &pDesc->m_ac[1]);
    pLight->m_90 = pDesc->m_ac[2];
    pLight->m_94[0] = fade.m_r[2];
    pLight->m_94[1] = fade.m_r[3];
    Rl_StoreFadeScale(pLight, fade.m_r[1]);
    const float a0 = pDesc->m_a0;
    const float scale70 = a0 < 1.0f ? a0 : 1.0f;
    pLight->m_70 = scale70;
    const float a4 = pDesc->m_a4;
    const float scale74 = a4 < 1.0f ? a4 : 1.0f;
    pLight->m_74 = scale74;
    float amount = 0.0f;
    if (((const U8*)pView->m_10)[0x215] != 0)
        amount = pDesc->m_a8;
    amount *= fade1;
    pLight->m_78 = amount;
    const bool bit7 = scale70 > 0.001f && scale74 > 0.001f && amount > 1e-6f;
    pLight->m_6c = (pLight->m_6c & ~0x80u) | ((U32)bit7 << 7);
    const float group = (float)(I32)(pDesc->m_54 & 0xff);
    _mm_storeu_ps(pLight->m_40, _mm_setr_ps(1.0f / radius, 0.0f, (group + group + 1.0f) * 0.125f, fade1));
    pLight->m_a4 = 0;
    pLight->m_a8 = 0;
    pLight->m_ac = 0;
    Rl_At<float>(pLight, 0xb8) = pDesc->m_b8;
    Rl_At<float>(pLight, 0xbc) = pDesc->m_bc;
    sub_0a62e10((Unk_RuntimeLight*)pLight);

    // Volume frame: y along the light direction, x and z from the axis of its smallest component.
    const __m128 axis = Rl_SetW(UnkR_Load(pLight->m_20), _mm_setzero_ps());
    const __m128 mag = UnkV_Abs(axis);
    const float least = _mm_cvtss_f32(_mm_min_ps(_mm_min_ps(UnkV_Splat0(mag), UnkV_Splat1(mag)), UnkV_Splat2(mag)));
    __m128 other;
    if (_mm_cvtss_f32(mag) == least)
        other = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    else if (_mm_cvtss_f32(UnkV_Splat1(mag)) == least)
        other = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    else
        other = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    const __m128 side = Rl_UnitW0(UnkR_Cross(axis, other));
    const __m128 up = Rl_UnitW0(UnkR_Cross(side, axis));
    const __m128 origin = Rl_SetW(UnkR_Load(pLight->m_00), Rl_PointW1());
    Unk_PostGeometry* pGeo = (Unk_PostGeometry*)g_1a793c0;

    float size = radius * pGeo->m_meshes[1].m_0c;
    __m128 base = _mm_sub_ps(origin, _mm_mul_ps(axis, _mm_set1_ps((size - radius) * 0.5f)));
    Unk_Mat44 frame;
    Rl_ScaledFrame(&frame, side, axis, up, base, size);
    const float degrees = angle / 3.14159250f * 180.0f;
    Unk_PostGeoItem* pItem = AddGeometry(pGeo, 1, &frame, NULL, degrees);
    pLight->m_248 = pItem;
    if ((pLight->m_6c & 0x80) != 0 && (pLight->m_74 != 1.0f || pLight->m_70 != 1.0f)) {
        const float radius2 = pLight->m_70 * radius;
        const float degrees2 = pLight->m_74 * degrees;
        size = radius2 * pGeo->m_meshes[1].m_0c;
        base = _mm_sub_ps(origin, _mm_mul_ps(axis, _mm_set1_ps((size - radius2) * 0.5f)));
        Unk_Mat44 frame2;
        Rl_ScaledFrame(&frame2, side, axis, up, base, size);
        pItem = AddGeometry(pGeo, 1, &frame2, NULL, degrees2);
    }
    pLight->m_250 = pItem;
}

// @func 0x00a64e10
// Adds a light of type 1 to the view's light list; desc +0x4c / +0x50 are a width and a height
// here, desc bit 16 selects a parallel projection and desc +0xa4 the widening over the distance
// ([I] from the volume corners below).  Same rejection tests as sub_0a63ff0, with other limits;
// the volume is mesh 2 with eight explicit corners.  'flag' is never read.
// Callers: sub_0a63240, sub_0c1f220.
void sub_0a64e10(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_ConeLightDesc* pDesc, U8 flag)
{
    (void)flag;
    if (sub_0aebf30((const Unk_RenderOptions*)g_181a770) == 0)
        return;
    if (pDesc->m_10.m[2] == 0.0f && pDesc->m_10.m[0] == 0.0f && pDesc->m_10.m[1] == 0.0f)
        return;
    if (pDesc->m_44 == 0.0f)
        return;
    const float nearDist = 0.0f < pDesc->m_5c ? pDesc->m_5c : 0.05f;
    const float farArg = 0.0f < pDesc->m_60 ? pDesc->m_60 : pDesc->m_40;
    const float farDist = farArg < pDesc->m_40 ? farArg : pDesc->m_40;
    if (nearDist >= farDist)
        return;
    if (0.01f > pDesc->m_4c)
        return;
    if (0.01f > pDesc->m_50)
        return;

    Unk_Vec4 sphere;
    const float diagSq = pDesc->m_4c * pDesc->m_4c + pDesc->m_50 * pDesc->m_50;
    if ((pDesc->m_54 & 0x10000) != 0) {
        const float d = farDist - nearDist;
        const float r = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(d * d + diagSq))) * 0.5f;
        const __m128 c = _mm_add_ps(_mm_mul_ps(_mm_set1_ps((nearDist + farDist) * 0.5f), UnkR_Load(pDesc->m_20)),
                                    UnkR_Load(pDesc->m_00));
        sphere.m = Rl_SetW(c, _mm_set1_ps(r));
    } else {
        const float widen = pDesc->m_a4;
        __m128 sq = _mm_set1_ps(diagSq * 0.25f);
        if (widen > 1.0f) {
            sq = _mm_mul_ps(sq, _mm_set1_ps(widen * widen));
        } else if (widen != 0.0f) {
            const float k = farDist / nearDist;
            sq = _mm_mul_ps(_mm_set1_ps(k * k), sq);
        }
        const float d = farDist - nearDist;
        const __m128 r = UnkV_SafeSqrt(_mm_add_ps(_mm_set1_ps(d * d * 0.25f), sq));
        const __m128 c = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(nearDist + farDist), UnkR_Load(pDesc->m_20)),
                                               _mm_set1_ps(0.5f)),
                                    UnkR_Load(pDesc->m_00));
        sphere.m = Rl_SetW(c, r);
    }

    Unk_Vec4f dist;   // distance to the surface of the sphere, splatted
    const __m128 toCamera = _mm_sub_ps(sphere.m, Rl_CameraPos(pView));
    UnkR_Store(dist, _mm_sub_ps(Rl_Length(toCamera), UnkV_Splat3(sphere.m)));
    const Unk_LightFade viewFade = Rl_ViewFade(pView);
    float fade0 = 0.0f, fade1 = 0.0f;
    const Unk_LightFade fade = sub_0a629e0(&fade0, &fade1, &dist.m[0], &pDesc->m_6c, &viewFade);
    if (sub_0c72e30(Rl_Frustum(pList), sphere) == 0)
        return;
    if (1e-5f > fade0)
        return;
    U32 kind = 0;
    if (fade1 > 0.0f)
        kind = (pDesc->m_54 >> 8) & 0xff;

    const U32 count = pList->m_count;
    for (U32 i = 0; i < count; ++i) {
        const Unk_RuntimeLightFull* p = (const Unk_RuntimeLightFull*)pList->m_lights[i];
        const U32 fl = p->m_flags;
        if ((fl & 0xf) == 1 && ((fl >> 4) & 7) == kind && ((fl >> 7) & 7) == (pDesc->m_54 & 0xff) &&
            Rl_NotAbove(_mm_set1_ps(p->m_58), _mm_set1_ps(pDesc->m_4c)) &&
            Rl_NotAbove(_mm_set1_ps(p->m_5c), _mm_set1_ps(pDesc->m_50 / pDesc->m_4c)) &&
            Rl_NotAbove(UnkV_Splat3(UnkR_Load(p->m_00)), _mm_set1_ps(pDesc->m_40)) &&
            Rl_SamePoint(p->m_00, pDesc->m_00))
            return;
    }
    if (kind != 0 && g_181a770[0x14e] == 0)
        return;
    if (kind == 0 && g_181a770[0x150] == 0)
        return;

    const Unk_Vec4f distArg = dist;
    const U32 index = ApplyForLightIndex(pList, &distArg, kind);
    if (index == 0xffffffff)
        return;
    Unk_RuntimeLightFull* pLight = (Unk_RuntimeLightFull*)pList->m_lights[index];
    UnkR_Store(pLight->m_00, Rl_SetW(UnkR_Load(pDesc->m_00), _mm_set1_ps(pDesc->m_40)));
    UnkR_Store(pLight->m_10, Rl_SetW(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(pDesc->m_44), UnkR_Load(pDesc->m_10)),
                                                _mm_set1_ps(fade0)), _mm_set1_ps(pDesc->m_64)));
    UnkR_Store(pLight->m_20, Rl_SetW(UnkR_Load(pDesc->m_20), _mm_set1_ps(nearDist)));
    pLight->m_50 = pDesc->m_68;
    pLight->m_54 = pDesc->m_48;
    pLight->m_6c = (pLight->m_6c & ~0x20u) | ((pDesc->m_54 >> 12) & 0x20);       // bit 5 = desc bit 17
    pLight->m_6c = (pLight->m_6c & ~0x8000u) | ((pDesc->m_54 >> 4) & 0x8000);    // bit 15 = desc bit 19
    pLight->m_6c = (pLight->m_6c & ~0x4000u) | ((pDesc->m_54 >> 4) & 0x4000);    // bit 14 = desc bit 18
    pLight->m_68 = pDesc->m_58;
    pLight->m_6c = (pLight->m_6c & ~0x3c58u) | 0x1000;   // bits 3, 4, 6 cleared, bits 10-13 = 4
    UnkR_Store(pLight->m_30, Rl_SetW(Rl_UpOrDefault(pDesc), _mm_set1_ps(farDist)));
    pLight->m_58 = pDesc->m_4c;
    const __m128 negInvSq = _mm_sub_ps(_mm_setzero_ps(), UnkV_RecipNR(_mm_set1_ps(pDesc->m_40 * pDesc->m_40)));
    pLight->m_5c = pDesc->m_50 / pDesc->m_4c;
    pLight->m_70 = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps(pDesc->m_a0), _mm_set1_ps(1.0f)),
                                            _mm_setzero_ps()));
    if ((pDesc->m_54 & 0x10000) == 0)
        pLight->m_74 = pDesc->m_a4;
    else
        pLight->m_74 = 0.0f;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfff0) | 1);
    pLight->m_flags = (U16)((pLight->m_flags & 0xfc7f) | ((pDesc->m_54 & 7) << 7));
    UnkR_Store(pLight->m_100, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(pLight->m_e0, sphere.m);
    UnkR_Store(pLight->m_f0, Rl_SetW(UnkR_Load(pDesc->m_00), negInvSq));
    const __m128 camPos = Rl_CameraPos(pView);
    UnkR_Store(pLight->m_110, Rl_SetW(_mm_sub_ps(UnkR_Load(pDesc->m_00), camPos), negInvSq));
    pLight->m_c8 = pDesc->m_98;
    pLight->m_d0 = pDesc->m_90;
    Rl_StoreFadeScale(pLight, fade.m_r[1]);
    pLight->m_6c &= ~6u;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfbff) | ((pDesc->m_54 >> 6) & 0x400));   // bit 10 = desc bit 16
    pLight->m_6c = (pLight->m_6c & ~0x10u) | ((pDesc->m_54 >> 13) & 0x10);       // bit 4 = desc bit 17
    pLight->m_78 = 0.0f;
    pLight->m_6c = (pLight->m_6c & ~0x10280u) | 0x10000;   // bits 7 and 9 cleared
    pLight->m_a4 = 0;
    pLight->m_a8 = 0;
    pLight->m_ac = 0;
    pLight->m_64 = 0xff;
    pLight->m_88 = pDesc->m_ac[0];
    pLight->m_8c = pDesc->m_ac[1];
    pLight->m_90 = pDesc->m_ac[2];
    pLight->m_94[0] = fade.m_r[2];
    pLight->m_94[1] = fade.m_r[3];
    const float group = (float)(I32)(pDesc->m_54 & 0xff);
    _mm_storeu_ps(pLight->m_40, _mm_setr_ps(1.0f / pDesc->m_40, 0.0f, (group + group + 1.0f) * 0.125f, fade1));
    Rl_At<float>(pLight, 0xb8) = pDesc->m_b8;
    Rl_At<float>(pLight, 0xbc) = pDesc->m_bc;
    sub_0a62e10((Unk_RuntimeLight*)pLight);

    // Volume: frame (side, direction, up, position) and the corners in that frame.  The second row
    // is the direction, so the corners are (across, along, up).
    const __m128 up = UnkR_Load(pLight->m_30);   // w (the far distance) stays in the frame [V 0xa65bc9]
    const __m128 dir = Rl_SetW(UnkR_Load(pLight->m_20), _mm_setzero_ps());
    const float lightFar = pLight->m_30.m[3];
    Unk_Mat44 frame;
    frame.row[0].m = Rl_UnitW0(UnkR_Cross(dir, up));
    frame.row[1].m = dir;
    frame.row[2].m = up;
    frame.row[3].m = Rl_SetW(UnkR_Load(pLight->m_00), Rl_PointW1());
    Unk_PostGeoParams corners;
    const float widen = pLight->m_74;
    if ((pLight->m_flags & 0x400) != 0) {
        const float w = pLight->m_58 * 0.5f;
        const float h = w * pLight->m_5c;
        Rl_StoreQuad(&corners.m[0], w, h, pLight->m_20.m[3]);
        Rl_StoreQuad(&corners.m[16], w, h, lightFar);
    } else if (widen > 1.0f) {
        const float w = pLight->m_58 * 0.5f;
        const float h = w * pLight->m_5c;
        const float w2 = widen * w;
        const float h2 = widen * h;
        if (((const U8*)&g_1524a70)[0xd8] != 0) {
            // Original behaviour: width and height are exchanged on this path [V 0xa657c6].
            Rl_StoreQuad(&corners.m[0], h, w, 0.0f);
            Rl_StoreQuad(&corners.m[16], h2, w2, lightFar);
        } else {
            const float apex = lightFar * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(widen + -1.0f)));
            Rl_StoreQuad(&corners.m[0], w, h, apex);
            Rl_StoreQuad(&corners.m[16], w2, h2, lightFar + apex);
        }
    } else {
        const float end = lightFar + 0.01f;
        const float w = (widen == -1.0f ? lightFar : 1.0f) * (pLight->m_58 * 0.5f);
        const float h = w * pLight->m_5c;
        Rl_StoreQuad(&corners.m[0], w / end * 0.01f, h / end * 0.01f, 0.01f);
        Rl_StoreQuad(&corners.m[16], w, h, end);
    }
    Unk_PostGeoItem* pItem = AddGeometry((Unk_PostGeometry*)g_1a793c0, 2, &frame, &corners, 0.0f);
    pLight->m_248 = pItem;
    pLight->m_250 = pItem;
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

// @func 0x00a65f10
// Registers a light of runtime type 4 (direction, up, width and height: an area light [I]); as
// sub_0a638b0 without the two render-option tests and without volume geometry.  The last argument
// is not read.  Caller: sub_0c1f220.
// Original behaviour: the duplicate test looks for lights of type 0, not 4 [V 0xa66188].
void sub_0a65f10(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, const Unk_BoxLightDesc* pDesc, U8)
{
    const I32 mode = sub_0aebf30((const Unk_RenderOptions*)g_181a770);
    if (pDesc == NULL || mode == 0)
        return;
    if (pDesc->m_10.m[2] == 0.0f && pDesc->m_10.m[0] == 0.0f && pDesc->m_10.m[1] == 0.0f)
        return;
    if (pDesc->m_54 == 0.0f)
        return;
    const float nearDist = pDesc->m_64 > 0.0f ? pDesc->m_64 : 0.15f;
    float farDist = pDesc->m_68 > 0.0f ? pDesc->m_68 : pDesc->m_50;
    farDist = farDist < pDesc->m_50 ? farDist : pDesc->m_50;
    if (nearDist >= farDist)
        return;

    const Unk_Vec4 sphere(_mm_blend_ps(_mm_set1_ps(farDist), UnkR_Load(pDesc->m_00), 7));
    const int visible = sub_0c72e30((const Unk_PlaneSet*)((const U8*)pList + 0x530), sphere);
    Unk_Vec4f dist;
    UnkR_Store(dist, Unk_LightViewDistance(pView, sphere));
    const Unk_LightFade viewFade = Unk_LightViewFade(pView);
    float fade0 = 0.0f;
    float fade1 = 0.0f;
    const Unk_LightFade fade = sub_0a629e0(&fade0, &fade1, dist.m, &pDesc->m_94, &viewFade);
    if (visible == 0 || 0.0f > fade0)
        return;
    U32 shadow = 0;
    if (fade1 > 0.0f)
        shadow = (pDesc->m_6c >> 8) & 0xff;
    if (Unk_HasSameLight(pList, pDesc->m_00, pDesc->m_50, pDesc->m_6c, shadow))
        return;
    const Unk_Vec4f lightDist = dist;
    const U32 index = ApplyForLightIndex(pList, &lightDist, shadow);
    if (index == (U32)-1)
        return;

    const __m128 zero = _mm_setzero_ps();
    Unk_RuntimeLightFull* pLight = (Unk_RuntimeLightFull*)pList->m_lights[index];
    pLight->m_64 = 0xff;
    UnkR_Store(pLight->m_00, _mm_blend_ps(_mm_set1_ps(pDesc->m_50), UnkR_Load(pDesc->m_00), 7));
    const __m128 color = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(pDesc->m_54), UnkR_Load(pDesc->m_10)), _mm_set1_ps(fade0));
    UnkR_Store(pLight->m_10, _mm_blend_ps(color, _mm_set1_ps(pDesc->m_74), 8));
    UnkR_Store(pLight->m_20, _mm_blend_ps(_mm_set1_ps(nearDist), UnkR_Load(pDesc->m_30), 7));
    UnkR_Store(pLight->m_30, _mm_blend_ps(_mm_set1_ps(farDist), UnkR_Load(pDesc->m_40), 7));
    pLight->m_58 = 0.0f;
    pLight->m_6c &= ~0x20u;
    pLight->m_5c = 0.0f;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfff0) | 4);
    pLight->m_flags = (U16)((pLight->m_flags & 0xfc7f) | ((pDesc->m_6c & 7) << 7));
    pLight->m_50 = pDesc->m_78;
    pLight->m_54 = pDesc->m_58;
    pLight->m_230 = pDesc->m_20;
    pLight->m_6c = (pLight->m_6c & ~0x40u) | ((pDesc->m_6c >> 10) & 0x40);
    pLight->m_6c = (pLight->m_6c & ~0x8000u) | ((pDesc->m_6c >> 3) & 0x8000);
    pLight->m_6c = (pLight->m_6c & ~0x4000u) | ((pDesc->m_6c >> 3) & 0x4000);
    pLight->m_68 = pDesc->m_70;
    pLight->m_6c &= ~0x100u;
    UnkR_Store(pLight->m_100, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    UnkR_Store(pLight->m_e0, sphere.m);
    const __m128 negInvSq = _mm_sub_ps(zero, UnkV_RecipNR(_mm_set1_ps(pDesc->m_50 * pDesc->m_50)));
    UnkR_Store(pLight->m_f0, _mm_blend_ps(negInvSq, UnkR_Load(pDesc->m_00), 7));
    const __m128 cam = _mm_blend_ps(UnkR_Load(sub_0abb180(pView)->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    UnkR_Store(pLight->m_110, _mm_blend_ps(_mm_sub_ps(UnkR_Load(pDesc->m_00), cam), negInvSq, 8));
    pLight->m_c8 = pDesc->m_c0;
    pLight->m_d0 = 0;
    pLight->m_6c = (pLight->m_6c & 0xfffefff1) | 0x10000;
    pLight->m_58 = pDesc->m_5c * 100.0f;
    pLight->m_5c = pDesc->m_60 / pDesc->m_5c;
    Unk_SetLightFadeScale(pLight, fade.m_r[1]);
    pLight->m_88 = pDesc->m_7c;
    pLight->m_8c = pDesc->m_80[0];
    pLight->m_90 = pDesc->m_80[1];
    pLight->m_94[0] = fade.m_r[2];
    pLight->m_94[1] = fade.m_r[3];
    pLight->m_70 = 0.0f;
    pLight->m_78 = 0.0f;
    pLight->m_6c &= ~0x80u;
    const float kind = (float)(I32)(pDesc->m_6c & 0xff);
    pLight->m_40[0] = 1.0f / pDesc->m_50;
    pLight->m_40[1] = 0.0f;
    pLight->m_40[2] = (kind + kind + 1.0f) * 0.125f;
    pLight->m_40[3] = fade1;
    pLight->m_a8 = pDesc->m_8c;
    pLight->m_ac = pDesc->m_90;
    pLight->m_a4 = pDesc->m_88;
    pLight->m_6c &= ~0x200u;
    sub_0a62e10((Unk_RuntimeLight*)pLight);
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
        UnkR_Store(pOut[k * 4 + 0], _mm_setr_ps(0.0f - v->m[0], v->m[1], 0.0f - v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 1], _mm_setr_ps(0.0f - v->m[0], v->m[1], v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 2], _mm_setr_ps(v->m[0], v->m[1], v->m[2], 0.0f));
        UnkR_Store(pOut[k * 4 + 3], _mm_setr_ps(v->m[0], v->m[1], 0.0f - v->m[2], 0.0f));
    }
}

// x * row0 + y * row1 + z * row2 + row3 of a point.  INFERRED helper (inlined in sub_0a666a0).
static inline __m128 Rl_TransformPoint(const Unk_Mat44& m, __m128 p)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), m.row[0].m), _mm_mul_ps(UnkV_Splat1(p), m.row[1].m));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), m.row[2].m), t);
    return _mm_add_ps(t, m.row[3].m);
}
// The same with row3 scaled by w [V 0xa66a9d, 0xa671e0].  INFERRED helper.
static inline __m128 Rl_Transform(const Unk_Mat44& m, __m128 v, __m128 w)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m.row[0].m), _mm_mul_ps(UnkV_Splat1(v), m.row[1].m));
    t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m), t);
    return _mm_add_ps(_mm_mul_ps(w, m.row[3].m), t);
}

// @func 0x00a666a0
// Adds a light of type 3 to the second light table (+0x428, count +0x78c, at most 32): the
// parallelogram with corners p0, p1, p2, p0 + p2 - p1 swept along the vector at g_1a7b050 +0x10
// (the sun direction [I]).  Its distance from the view, along the view z axis or (useDistance)
// from the camera position, scales it in from fadeInStart to fadeInEnd and, for the farthest
// corner, from 0 at fadeOutStart to 1 at fadeOutEnd; an empty second range is taken from the
// settings +0x430 / +0x434 and the shadow far distance.  The volume is mesh 2 with the eight
// corners of the sweep.  Caller: sub_0a6a190.  'unread' is never read.  Parameter roles INFERRED.
void sub_0a666a0(Unk_RuntimeLightList* pList, const Unk_RenderViewCtx* pView, U32 unread,
                 const Unk_Vec4f* pCorners, const Unk_Vec4f* pVec, bool useDistance, float depth,
                 float intensity, float fadeInStart, float fadeInEnd, float fadeOutEnd, float fadeOutStart)
{
    (void)unread;
    const I32 enabled = sub_0aebf30((const Unk_RenderOptions*)g_181a770);
    if (0.0f >= depth)
        return;
    if (enabled == 0)
        return;
    if (((const U8*)pView->m_10)[0x215] == 0)
        return;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);

    // 0x80 bytes aligned to 16 on the stack [V 0xa66744..0xa6675b]; only four vectors are used.
    Unk_Vec4f* c = (Unk_Vec4f*)(((uintptr_t)__builtin_alloca(0x80 + 0xf) + 0xf) & ~(uintptr_t)0xf);
    UnkR_Store(c[0], UnkR_Load(pCorners[0]));
    __m128 sum = _mm_add_ps(UnkR_Load(c[0]), _mm_setzero_ps());
    UnkR_Store(c[1], UnkR_Load(pCorners[1]));
    sum = _mm_add_ps(sum, UnkR_Load(c[1]));
    UnkR_Store(c[2], UnkR_Load(pCorners[2]));
    sum = _mm_add_ps(sum, UnkR_Load(c[2]));
    UnkR_Store(c[3], _mm_sub_ps(_mm_add_ps(UnkR_Load(pCorners[0]), UnkR_Load(pCorners[2])), UnkR_Load(pCorners[1])));
    sum = _mm_add_ps(sum, UnkR_Load(c[3]));
    const __m128 centre = _mm_mul_ps(sum, _mm_set1_ps(0.25f));

    __m128 viewDist;                 // of the centre
    float maxDist = -100000000.0f;   // of the corners
    if (useDistance) {
        viewDist = Rl_Length(_mm_sub_ps(centre, UnkR_Load(sub_0abb180(pView)->m_230)));
        for (I32 i = 0; i < 4; ++i) {
            UnkR_Store(c[i], Rl_SetW(UnkR_Load(c[i]), Rl_PointW1()));
            const Unk_RenderCamera* p = sub_0abb180(pView);
            const float d = _mm_cvtss_f32(Rl_Length(_mm_sub_ps(UnkR_Load(c[i]), UnkR_Load(p->m_230))));
            maxDist = d > maxDist ? d : maxDist;
        }
    } else {
        const Unk_Mat44& m = pCam->m_040;
        viewDist = UnkV_Splat2(Rl_Transform(m, centre, UnkV_Splat3(centre)));
        for (I32 i = 0; i < 4; ++i) {
            const __m128 v = UnkR_Load(c[i]);
            UnkR_Store(c[i], Rl_SetW(v, Rl_PointW1()));
            const float x = _mm_cvtss_f32(v), y = _mm_cvtss_f32(UnkV_Splat1(v)), z = _mm_cvtss_f32(UnkV_Splat2(v));
            const float d = _mm_cvtss_f32(UnkV_Splat2(m.row[3].m)) +
                            (z * _mm_cvtss_f32(UnkV_Splat2(m.row[2].m)) +
                             (x * _mm_cvtss_f32(UnkV_Splat2(m.row[0].m)) + y * _mm_cvtss_f32(UnkV_Splat2(m.row[1].m))));
            maxDist = d > maxDist ? d : maxDist;
        }
    }

    float shadowNear, shadowFar;
    sub_0b9aaa0(&g_1a7b050, &shadowNear, &shadowFar, pView);
    const float set430 = Rl_SettingF(pView, 0x430);
    const float set434 = Rl_SettingF(pView, 0x434);
    const bool noFadeIn = fadeInStart > fadeInEnd || (fadeInStart == 0.0f && fadeInEnd == 0.0f);
    if (fadeOutEnd > fadeOutStart || (fadeOutEnd == 0.0f && fadeOutStart == 0.0f)) {
        if (set430 > 0.0f) {
            fadeOutStart = shadowFar - (set434 > 0.0f ? set434 : 0.0f);
            fadeOutEnd = fadeOutStart - (set430 > 0.0f ? set430 : 0.0f);
        }
    } else {
        fadeOutStart = shadowFar < fadeOutStart ? shadowFar : fadeOutStart;
    }
    float fadeIn = 1.0f;
    if (!noFadeIn) {
        const __m128 t = _mm_mul_ps(_mm_sub_ps(viewDist, _mm_set1_ps(fadeInStart)),
                                    UnkV_RecipNR(_mm_set1_ps(fadeInEnd - fadeInStart)));
        fadeIn = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), _mm_setzero_ps()));
    }
    float fadeOut = 1.0f;
    if (fadeOutStart > fadeOutEnd) {
        const __m128 t = _mm_set1_ps((maxDist - fadeOutStart) / (fadeOutEnd - fadeOutStart));
        fadeOut = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(t, _mm_set1_ps(1.0f)), _mm_setzero_ps()));
    }
    if (Rl_At<U32>(pList, 0x78c) > 0x1f)
        return;

    const float fade = fadeIn * fadeOut;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x34;
    Unk_RuntimeLightFull* pLight = (Unk_RuntimeLightFull*)sub_0c81270(0x260, &ctx, 0x10);
    // The pointer is stored before the frustum test; the count only grows at the end [V 0xa672ad].
    Rl_At<Unk_RuntimeLightFull**>(pList, 0x428)[Rl_At<U32>(pList, 0x78c)] = pLight;
    pLight->m_58 = depth;
    pLight->m_78 = fade * intensity;
    pLight->m_flags = (U16)((pLight->m_flags & 0xfff0) | 3);
    UnkR_Store(pLight->m_230, Rl_SetW(UnkR_Load(*pVec), _mm_setzero_ps()));

    const __m128 sweep = _mm_loadu_ps((const float*)(&g_1a7b050 + 0x10));
    Unk_Vec4 sphere;
    sphere.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(depth * 0.5f), sweep), centre);
    __m128 maxSq = _mm_setzero_ps();
    for (I32 i = 0; i < 4; ++i) {
        const __m128 d = _mm_sub_ps(sphere.m, UnkR_Load(c[i]));
        const __m128 sq = UnkV_Dot3(d, d);
        if (UnkV_AllTrue(_mm_cmplt_ps(maxSq, sq)))
            maxSq = sq;
    }
    sphere.m = Rl_SetW(sphere.m, UnkV_SafeSqrt(maxSq));
    if (sub_0c72e30(Rl_Frustum(pList), sphere) == 0)
        return;

    const __m128 identity[4] = { _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                                 _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f) };
    for (I32 i = 0; i < 4; ++i)
        UnkR_Store(pLight->m_160[i], identity[i]);
    for (I32 i = 0; i < 4; ++i)
        UnkR_Store(pLight->m_120[i], identity[i]);

    // Corners in the order that makes the face normal point along the sweep, then swept copies.
    const __m128 p0 = UnkR_Load(c[0]);
    const __m128 normal = Rl_UnitW0(UnkR_Cross(_mm_sub_ps(UnkR_Load(c[1]), p0), _mm_sub_ps(UnkR_Load(c[2]), p0)));
    const bool flip = 0.0f > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(sweep, normal)));
    const __m128 offset = _mm_mul_ps(_mm_set1_ps(depth + 10.0f), sweep);
    Unk_PostGeoParams corners;
    const __m128 q0 = UnkR_Load(c[flip ? 3 : 0]);
    const __m128 q1 = UnkR_Load(c[flip ? 2 : 1]);
    const __m128 q2 = UnkR_Load(c[flip ? 1 : 2]);
    const __m128 q3 = UnkR_Load(c[flip ? 0 : 3]);
    _mm_storeu_ps(&corners.m[0], q0);
    _mm_storeu_ps(&corners.m[4], q1);
    _mm_storeu_ps(&corners.m[8], q2);
    _mm_storeu_ps(&corners.m[12], q3);
    _mm_storeu_ps(&corners.m[16], _mm_add_ps(offset, q0));
    _mm_storeu_ps(&corners.m[20], _mm_add_ps(offset, q1));
    _mm_storeu_ps(&corners.m[24], _mm_add_ps(offset, q2));
    _mm_storeu_ps(&corners.m[28], _mm_add_ps(offset, q3));
    for (I32 i = 0; i < 8; ++i) {   // light +0x1a0: the corners in the camera's +0x040 space
        const __m128 v = _mm_loadu_ps(&corners.m[i * 4]);
        _mm_storeu_ps(&corners.m[i * 4], Rl_SetW(v, Rl_PointW1()));
        UnkR_Store((&Rl_At<Unk_Vec4f>(pLight, 0x1a0))[i], Rl_TransformPoint(pCam->m_040, v));
    }
    UnkR_Store(Rl_At<Unk_Vec4f>(pLight, 0x220), Rl_Transform(pCam->m_040, sweep, _mm_setzero_ps()));
    Rl_At<float>(pLight, 0x240) = depth;
    Unk_Mat44 frame;
    for (I32 i = 0; i < 4; ++i)
        frame.row[i].m = UnkR_Load(pLight->m_120[i]);
    Unk_PostGeoItem* pItem = AddGeometry((Unk_PostGeometry*)g_1a793c0, 2, &frame, &corners, 0.0f);
    pLight->m_248 = pItem;
    pLight->m_250 = pItem;
    Rl_At<U32>(pList, 0x78c)++;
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
