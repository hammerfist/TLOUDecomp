// Reconstruction of TU 1341 (0xb93cf0..0xb95335, 4 functions): sky fog constants.
// Reconstruction by render-1 (3 of 4 functions).
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It sits
// between ndlib/render/post/post-geometry.cpp (TU 1340) and TU 1342 (no path);
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation).  The file name stays
// tu_1341.cpp (src/unsorted/AGENTS.md).
//
// sub_0b93f40 (5117 bytes, declared in unk/render.h: the sky-fog constant block, called by
// render-mgr.cpp) was added by render-55: it copies many settings fields (view data +0x10 block
// +0xfc..+0x1088) into the constant block at rdi (+0x00..+0x5c3) and evaluates fog terms with
// expf / exp2f / _FSin; eleven 0x20-byte colour records are the inlined sub_0b93ed0.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"      // Unk_RenderViewCtx, Unk_RenderCamera, g_1961cd8, sub_0abb160, sub_0b870b0
#include "unk/ndlib-fx.h"    // g_179fe00
#include "unk/level.h"       // g_181a770
#include "unk/simd-vec.h"    // UnkV_* (UnkR_Normalize is in unk/render.h)
#include <math.h>            // expf, exp2f, sinf / cosf (_FSin)

// @func 0x00b93cf0 sym=_ZL11sub_0b93cf0PcmPKcz
// @func 0x00b93db0 sym=_ZL11sub_0b93db0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b93cf0, sub_0b93db0)

// @func 0x00b93ed0
// Fills a 0x20-byte record [V]: +0x00..+0x08 (a.xyz * a[3]) * b.xyz, +0x0c *c, +0x10 the dword
// a[4], +0x14..+0x1f zero.  No caller; roles UNRESOLVED.
void sub_0b93ed0(float* pOut, const float* a, const float* b, const float* c)
{
    const float s = a[3];
    pOut[0] = (a[0] * s) * b[0];
    pOut[1] = (a[1] * s) * b[1];
    pOut[2] = (a[2] * s) * b[2];
    pOut[3] = *c;
    ((uint32_t*)pOut)[4] = ((const uint32_t*)a)[4];
    ((uint32_t*)pOut)[5] = 0;
    ((uint32_t*)pOut)[6] = 0;
    ((uint32_t*)pOut)[7] = 0;
}

// ---------------------------------------------------------------------------------------------
// sub_0b93f40 (render-55).  The settings object (pView->m_10, Unk_1a88070) and the constant
// block are read and written at raw offsets: neither layout is declared for these fields.
static inline float    T1341_F(const uint8_t* s, uint32_t off) { return *(const float*)(s + off); }
static inline uint32_t T1341_U(const uint8_t* s, uint32_t off) { return *(const uint32_t*)(s + off); }
static inline float&    T1341_OF(uint8_t* o, uint32_t off) { return *(float*)(o + off); }
static inline uint32_t& T1341_OU(uint8_t* o, uint32_t off) { return *(uint32_t*)(o + off); }
static inline float T1341_Max(float a, float b) { return a > b ? a : b; }
static inline float T1341_Min(float a, float b) { return a < b ? a : b; }

// Multiplier of the first colour record.  INFERRED: the record is built by the same inline as the
// others (sub_0b93ed0 shape) with an all-ones colour, which the compiler folds away.
static const float kT1341One[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

// @func 0x00b93f40
// Fills the sky-fog constant block p (+0x000..+0x5c3) from the view settings (pView->m_10; nothing
// when NULL), the camera position and a few globals.  Degrees are converted with 0.017453292
// (pi / 180); 1.2011224 and 60000 are rodata constants [V 0x1183088..0x11830ec].  Roles of the
// fields UNRESOLVED; pFogColor is only tested against NULL [V 0xb94375].
void sub_0b93f40(void* p, const Unk_RenderViewCtx* pView, const Unk_RenderCamera* pCam, void* pFogColor)
{
    const uint8_t* s = (const uint8_t*)pView->m_10;
    if (s == NULL)
        return;
    uint8_t* o = (uint8_t*)p;
    const float kDegToRad = 0.017453292f;

    T1341_OU(o, 0x4d0) = T1341_U(s, 0x1060);
    T1341_OU(o, 0x4d4) = T1341_U(s, 0x1064);
    T1341_OU(o, 0x4d8) = T1341_U(s, 0x1084);
    T1341_OU(o, 0x4dc) = T1341_U(s, 0x1088);
    T1341_OU(o, 0x4e0) = T1341_U(s, 0x1068);
    T1341_OU(o, 0x4e4) = T1341_U(s, 0x106c);
    T1341_OU(o, 0x4e8) = T1341_U(s, 0x1070);
    T1341_OU(o, 0x4f0) = T1341_U(s, 0x1074);
    T1341_OU(o, 0x4f4) = T1341_U(s, 0x1078);
    T1341_OU(o, 0x4f8) = T1341_U(s, 0x107c);
    T1341_OU(o, 0x4fc) = T1341_U(s, 0x1080);
    T1341_OU(o, 0x500) = T1341_U(s, 0x2ec);
    T1341_OU(o, 0x504) = T1341_U(s, 0x2f0);
    T1341_OU(o, 0x510) = T1341_U(s, 0x2f4);
    T1341_OU(o, 0x4c0) = T1341_U(s, 0x16c);
    T1341_OU(o, 0x480) = T1341_U(s, 0x1034);
    T1341_OU(o, 0x520) = T1341_U(s, 0x1034);
    T1341_OU(o, 0x524) = T1341_U(s, 0x18c);
    T1341_OF(o, 0x528) = T1341_F(s, 0x190);
    T1341_OF(o, 0x52c) = 1.0f / (T1341_F(s, 0x190) + 1e-5f);
    T1341_OU(o, 0x530) = T1341_U(s, 0x10c);
    T1341_OU(o, 0x540) = T1341_U(s, 0x174);
    T1341_OU(o, 0x544) = T1341_U(s, 0x178);
    float inv = 1.0f;
    if (T1341_F(s, 0x194) > 0.0f)
        inv = 1.0f / T1341_F(s, 0x194);
    T1341_OF(o, 0x550) = inv * inv;
    T1341_OF(o, 0x554) = 0.0f;
    T1341_OF(o, 0x558) = 1.0f;
    T1341_OF(o, 0x55c) = 0.0f;
    float shadow = 0.0f;
    if (g_1961cd8 != NULL)
        shadow = *(const float*)((const uint8_t*)g_1961cd8 + 0x1d8);
    T1341_OF(o, 0x560) = shadow;
    T1341_OF(o, 0x564) = 0.0f;
    T1341_OF(o, 0x568) = 0.0f;
    T1341_OF(o, 0x56c) = 0.0f;
    T1341_OU(o, 0x490) = T1341_U(s, 0x184);
    _mm_storeu_ps((float*)(o + 0x3d0), _mm_loadu_ps((const float*)((const uint8_t*)sub_0abb160(pView) + 0x10)));
    T1341_OU(o, 0x4a0) = T1341_U(s, 0x180);
    T1341_OF(o, 0x4b0) = s[0x170] != 0 ? 1.0f : 0.0f;
    T1341_OU(o, 0x5c0) = T1341_U(s, 0x188);
    T1341_OF(o, 0x5a0) = pCam->m_230.m[0];
    T1341_OF(o, 0x5a4) = pCam->m_230.m[1];
    T1341_OF(o, 0x5a8) = pCam->m_230.m[2];
    T1341_OF(o, 0x270) = (float)*(const int32_t*)(g_179fe00 + 0x1488) / 300.0f;

    // Angle in turns, wrapped once into [0, 1) from below.
    float turns = kDegToRad * T1341_F(s, 0x610) / 6.2831855f;
    if (turns < 0.0f)
        turns = turns + 1.0f;

    float h0 = T1341_F(s, 0x494) / 1.2011224f;
    T1341_OF(o, 0x00) = 1.0f / h0;
    T1341_OF(o, 0x04) = -T1341_F(s, 0x490) / h0;
    T1341_OF(o, 0x08) = -1.0f / T1341_F(s, 0x49c);
    T1341_OF(o, 0x0c) = T1341_F(s, 0x498) / T1341_F(s, 0x49c) + 1.0f;
    float hScale = -1.0f / T1341_F(s, 0x4c8);
    float hBias = T1341_F(s, 0x4c4) / T1341_F(s, 0x4c8) + 1.0f;
    T1341_OU(o, 0x10) = T1341_U(s, 0x4cc);
    T1341_OF(o, 0x14) = kDegToRad * T1341_F(s, 0x4fc);
    T1341_OF(o, 0x18) = hScale;
    T1341_OF(o, 0x1c) = hBias;
    float k = T1341_F(s, 0x50c);
    T1341_OF(o, 0x30) = k * T1341_F(s, 0x480);
    T1341_OF(o, 0x34) = k * T1341_F(s, 0x484);
    T1341_OF(o, 0x38) = k * T1341_F(s, 0x488);
    T1341_OU(o, 0x3c) = T1341_U(s, 0x4a8);
    float amount = 0.0f;
    if (T1341_F(s, 0x48c) == 1.0f)
        amount = T1341_F(s, 0x4a0);
    float m = T1341_Min(amount * T1341_F(s, 0x4e8), 1.0f);
    T1341_OF(o, 0x20) = amount;
    T1341_OF(o, 0x24) = 1.0f - amount;
    T1341_OF(o, 0x28) = m;
    T1341_OF(o, 0x2c) = 1.0f - m;
    float h = T1341_Max(hBias + hScale * pCam->m_230.m[1], 0.0f);
    float e = expf(-(h * h));
    T1341_OF(o, 0x40) = T1341_Min(T1341_Max((1.0f - e) * m, 0.0f), 1.0f);
    T1341_OF(o, 0x44) = turns;
    T1341_OU(o, 0x48) = T1341_U(s, 0x53c);
    T1341_OU(o, 0x4c) = T1341_U(s, 0x540);
    float fog = pFogColor != NULL ? 1.0f : 0.0f;
    T1341_OU(o, 0x50) = T1341_U(s, 0x534);
    T1341_OU(o, 0x54) = T1341_U(s, 0x538);
    T1341_OF(o, 0x58) = T1341_U(s, 0x530) != 0 ? fog : 0.0f;
    T1341_OU(o, 0x5c) = T1341_U(s, 0x618);

    float q = 1.0f / (T1341_F(s, 0x7f4) * 60000.0f / 1.2011224f);
    T1341_OF(o, 0x60) = q;
    T1341_OF(o, 0x64) = T1341_F(s, 0x7f0) * -60000.0f * q;
    T1341_OF(o, 0x68) = -1.0f / T1341_F(s, 0x7fc);
    T1341_OF(o, 0x6c) = T1341_F(s, 0x7f8) / T1341_F(s, 0x7fc) + 1.0f;
    if (1.0f > T1341_F(s, 0x7ec) || *(const int32_t*)(g_181a770 + 0x348) != 0) {
        T1341_OF(o, 0x70) = 0.0f;
        T1341_OF(o, 0x74) = 1.0f;
    } else {
        T1341_OF(o, 0x70) = T1341_F(s, 0x800);
        T1341_OF(o, 0x74) = 1.0f - T1341_F(s, 0x800);
    }
    T1341_OF(o, 0x78) = 0.0f;
    T1341_OF(o, 0x7c) = kDegToRad * T1341_F(s, 0x85c);
    T1341_OF(o, 0x80) = T1341_F(s, 0x7e0) * T1341_F(s, 0x86c);
    T1341_OF(o, 0x84) = T1341_F(s, 0x7e4) * T1341_F(s, 0x86c);
    T1341_OF(o, 0x88) = T1341_F(s, 0x7e8) * T1341_F(s, 0x86c);
    T1341_OU(o, 0x8c) = T1341_U(s, 0x7ec);

    // Eleven colour records (0x20 bytes each): the first one scaled by its intensity, the others
    // also multiplied by the first.  Unk_RenderViewCtx +0x20 (not declared): object with a float
    // at +0x210.
    const uint8_t* p20 = *(const uint8_t* const*)((const uint8_t*)pView + 0x20);
    float scale;
    if (p20 != NULL)
        scale = 1.0f / (exp2f(T1341_F(s, 0xb14)) * *(const float*)(p20 + 0x210));
    else
        scale = 1.0f;
    sub_0b93ed0((float*)(o + 0x90), (const float*)(s + 0x8f0), kT1341One, &scale);
    for (int i = 1; i < 11; i++)
        sub_0b93ed0((float*)(o + 0x90 + 0x20 * i), (const float*)(s + 0x8f0 + 0x20 * i),
                    (const float*)(o + 0x90), &scale);

    T1341_OU(o, 0x5b0) = T1341_U(s, 0xfc);
    T1341_OU(o, 0x280) = T1341_U(s, 0x55c);
    T1341_OU(o, 0x284) = T1341_U(s, 0x560);
    T1341_OU(o, 0x288) = T1341_U(s, 0x564);
    T1341_OU(o, 0x28c) = T1341_U(s, 0x568);
    __m128 dir = _mm_setr_ps(T1341_F(s, 0x550), T1341_F(s, 0x554), T1341_F(s, 0x558), 0.0f);
    dir = UnkR_Normalize(dir);
    T1341_OF(o, 0x290) = _mm_cvtss_f32(dir);
    T1341_OF(o, 0x294) = _mm_cvtss_f32(_mm_permute_ps(dir, 0x55));
    T1341_OF(o, 0x298) = _mm_cvtss_f32(_mm_permute_ps(dir, 0xaa));
    T1341_OU(o, 0x29c) = T1341_U(s, 0x56c);
    T1341_OU(o, 0x2a0) = T1341_U(s, 0x570);
    T1341_OU(o, 0x2a4) = T1341_U(s, 0x574);
    T1341_OU(o, 0x2a8) = T1341_U(s, 0x578);
    T1341_OU(o, 0x2ac) = T1341_U(s, 0x57c);
    T1341_OU(o, 0x2b0) = T1341_U(s, 0x594);
    T1341_OU(o, 0x2b4) = T1341_U(s, 0x5ac);
    T1341_OU(o, 0x2b8) = T1341_U(s, 0x58c);
    T1341_OU(o, 0x2bc) = T1341_U(s, 0x590);
    T1341_OF(o, 0x2c0) = T1341_F(s, 0x594) * T1341_F(s, 0x5b0);
    T1341_OF(o, 0x2c4) = T1341_F(s, 0x594) * T1341_F(s, 0x5bc);
    T1341_OU(o, 0x2d0) = T1341_U(s, 0x5b4);
    T1341_OU(o, 0x2d4) = T1341_U(s, 0x5c0);
    T1341_OU(o, 0x2e0) = T1341_U(s, 0x5b8);
    T1341_OU(o, 0x2e4) = T1341_U(s, 0x5c4);
    T1341_OU(o, 0x300) = T1341_U(s, 0x5c8);
    T1341_OU(o, 0x304) = T1341_U(s, 0x59c);
    T1341_OU(o, 0x308) = T1341_U(s, 0x5a0);
    T1341_OU(o, 0x30c) = T1341_U(s, 0x5a4);
    T1341_OU(o, 0x310) = T1341_U(s, 0x5d0);
    T1341_OU(o, 0x314) = T1341_U(s, 0x5e4);
    T1341_OU(o, 0x318) = T1341_U(s, 0x5d8);
    T1341_OU(o, 0x31c) = T1341_U(s, 0x5f0);
    T1341_OU(o, 0x320) = T1341_U(s, 0x5dc);
    T1341_OU(o, 0x324) = T1341_U(s, 0x5ec);
    T1341_OU(o, 0x328) = T1341_U(s, 0x5d4);
    T1341_OU(o, 0x32c) = T1341_U(s, 0x5e8);
    T1341_OU(o, 0x330) = T1341_U(s, 0x5f4);
    T1341_OU(o, 0x334) = T1341_U(s, 0x5cc);
    T1341_OU(o, 0x338) = T1341_U(s, 0x5e0);
    T1341_OU(o, 0x33c) = T1341_U(s, 0x5f8);

    float bias[3];
    float scl[3];
    sub_0b870b0(scl, bias, s);
    T1341_OF(o, 0x340) = scl[0];
    T1341_OF(o, 0x344) = scl[1];
    T1341_OF(o, 0x348) = scl[2];
    T1341_OF(o, 0x34c) = 1.0f;
    T1341_OF(o, 0x350) = bias[0];
    T1341_OF(o, 0x354) = bias[1];
    T1341_OF(o, 0x358) = bias[2];
    T1341_OF(o, 0x35c) = 0.0f;
    T1341_OF(o, 0x360) = kDegToRad * T1341_F(s, 0x610) / 6.2831855f;
    T1341_OU(o, 0x370) = T1341_U(s, 0x618);
    float g = T1341_F(s, 0x60c);
    T1341_OF(o, 0x380) = g * T1341_F(s, 0x600);
    T1341_OF(o, 0x384) = g * T1341_F(s, 0x604);
    T1341_OF(o, 0x388) = g * T1341_F(s, 0x608);
    T1341_OU(o, 0x38c) = T1341_U(s, 0x698);
    T1341_OU(o, 0x390) = T1341_U(s, 0x61c);
    T1341_OU(o, 0x394) = T1341_U(s, 0x620);
    T1341_OU(o, 0x398) = T1341_U(s, 0x624);
    T1341_OU(o, 0x39c) = T1341_U(s, 0x628);
    T1341_OF(o, 0x3a0) = kDegToRad * T1341_F(s, 0x62c);
    T1341_OF(o, 0x3b0) = kDegToRad * T1341_F(s, 0x630);
    // Direction from the two angles (re-read from the block after each call).
    float dx = cosf(T1341_OF(o, 0x3b0)) * cosf(T1341_OF(o, 0x3a0));
    float dy = sinf(T1341_OF(o, 0x3b0));
    float dz = cosf(T1341_OF(o, 0x3b0)) * sinf(T1341_OF(o, 0x3a0));
    float invSin = 1.0f / sinf(T1341_OF(o, 0x3b0));
    T1341_OF(o, 0x3c0) = dx;
    T1341_OF(o, 0x3c4) = dy;
    T1341_OF(o, 0x3c8) = dz;
    T1341_OF(o, 0x3cc) = invSin;

    T1341_OU(o, 0x3e0) = T1341_U(s, 0x640);
    T1341_OU(o, 0x3e4) = T1341_U(s, 0x644);
    T1341_OU(o, 0x3e8) = T1341_U(s, 0x648);
    T1341_OF(o, 0x3ec) = 1.0f;
    float a = T1341_F(s, 0xfa0);
    T1341_OF(o, 0x3f0) = a * T1341_F(s, 0xfa4);
    T1341_OF(o, 0x3f4) = a * T1341_F(s, 0xfa8);
    T1341_OF(o, 0x3f8) = a * T1341_F(s, 0xfac);
    T1341_OU(o, 0x3fc) = T1341_U(s, 0xfc0);
    float b = T1341_F(s, 0xfb0);
    T1341_OF(o, 0x400) = b * T1341_F(s, 0xfb4);
    T1341_OF(o, 0x404) = b * T1341_F(s, 0xfb8);
    T1341_OF(o, 0x408) = b * T1341_F(s, 0xfbc);
    T1341_OU(o, 0x40c) = T1341_U(s, 0xfc4);
    float c = T1341_F(s, 0xfc8);
    T1341_OF(o, 0x410) = c * T1341_F(s, 0xfcc);
    T1341_OF(o, 0x414) = c * T1341_F(s, 0xfd0);
    T1341_OF(o, 0x418) = c * T1341_F(s, 0xfd4);
    float d = T1341_F(s, 0xfd8);
    T1341_OF(o, 0x420) = d * T1341_F(s, 0xfdc);
    T1341_OF(o, 0x424) = d * T1341_F(s, 0xfe0);
    T1341_OF(o, 0x428) = d * T1341_F(s, 0xfe4);
    T1341_OU(o, 0x430) = T1341_U(s, 0xfe8);
    T1341_OU(o, 0x434) = T1341_U(s, 0xfec);
    T1341_OU(o, 0x438) = T1341_U(s, 0xff0);
    T1341_OU(o, 0x43c) = T1341_U(s, 0xff4);
    T1341_OU(o, 0x440) = T1341_U(s, 0x1004);
    T1341_OU(o, 0x444) = T1341_U(s, 0x1008);
    T1341_OF(o, 0x448) = 0.0f;
    T1341_OF(o, 0x44c) = 0.0f;
    T1341_OU(o, 0x450) = T1341_U(s, 0x100c);
    T1341_OU(o, 0x454) = T1341_U(s, 0x1010);
    T1341_OU(o, 0x458) = T1341_U(s, 0x1014);
    T1341_OU(o, 0x45c) = T1341_U(s, 0x1018);
    T1341_OU(o, 0x460) = T1341_U(s, 0x1020);
    T1341_OF(o, 0x464) = 0.0f;
    T1341_OF(o, 0x468) = 0.0f;
    T1341_OF(o, 0x46c) = 0.0f;
    T1341_OU(o, 0x470) = T1341_U(s, 0x101c);
    T1341_OF(o, 0x474) = 0.0f;
    T1341_OF(o, 0x478) = 0.0f;
    T1341_OF(o, 0x47c) = 0.0f;
}
