// Reconstruction of TU 1242 (0xaae500..0xaaf05b, 7 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1241 and TU 1243; tu_modules.csv labels it ndlib/render by neighbour interpolation, so
// the file lives in src/unsorted/.
//
// The object g_179f5d0 (Unk_Obj179f5d0, unk/render.h): a 32x32 radial-falloff texture and three
// constant buffers made at device init, two full-screen pass sequences (0x79; 0x7a / 0x7b / 0x7c)
// and a read-back value cached per frame.  Names are placeholders.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // Unk_AllocContext, sub_0c812c0
#include "unk/ndlib-util.h"     // GetCurrentFrameNumber, sub_09b1e60, sub_09b1f00
#include "unk/camera.h"         // g_181a770
#include "unk/render.h"
#include "unk/ndlib-fx.h"       // sub_0b90ea0, sub_0b309c0

// @func 0x00aae500 sym=_ZL11sub_0aae500PcmPKcz
// @func 0x00aae5c0 sym=_ZL11sub_0aae5c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aae500, sub_0aae5c0)

static inline void* Unk_Rt(uint32_t off)
{
    return *(void* const*)(g_17a1290 + off);
}

// @func 0x00aae6e0
// [V] Texel (x, y) of the 32x32 texture = 255 * clamp(1 - |(x, y) - 15.5| / 16, 0, 1) in all four
// bytes; then the view (format 0x1c) and three constant buffers.
void sub_0aae6e0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_Obj179f5d0* o = (Unk_Obj179f5d0*)p;
    Unk_AllocContext ctx = { 0xb };
    uint32_t* pTexels = (uint32_t*)sub_0c812c0(0x1000, &ctx, 0x80);
    uint32_t* row = pTexels;
    for (uint64_t y = 0; y < 0x20; y++)
    {
        float fy = (float)(int64_t)y + -15.5f;
        fy = fy * fy;
        uint32_t* t = row;
        for (uint64_t x = 0; x < 0x20; x++)
        {
            float fx = (float)(int64_t)x + -15.5f;
            float v = sqrtf(fy + fx * fx) * -0.0625f + 1.0f;
            float c = 1.0f < v ? 1.0f : v;
            uint32_t n = (uint32_t)(int64_t)((double)c * 255.0);
            if (!(v > 0.0f))
                n = 0;
            *t++ = (n << 24) | (n << 16) | ((n << 8) | n);
        }
        row += 0x20;
    }

    Unk_TextureDesc2d desc;
    desc.m_00 = 0x20;
    desc.m_02 = 0x20;
    desc.m_04 = 1;
    desc.m_05 = 1;
    desc.m_06 = 0x1c;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;
    Unk_TextureInitData init;
    init.m_data = pTexels;
    init.m_08 = ((uint64_t)0x1000 << 32) | 0x80;   // two u32 stores: 0x80 (row pitch), 0x1000 [V]
    uint32_t memType = 0xe;
    void* pTex = CreateTextureMap2d(pDevice, &memType, &desc, &init, NULL);
    o->m_00 = sub_0b406c0(pDevice, pTex, 0x1c);
    uint32_t cbType0 = 0xf;
    o->m_10 = sub_0b49490(pDevice, &cbType0, 0x10, 7, NULL);
    uint32_t cbType1 = 0xf;
    o->m_18 = sub_0b49490(pDevice, &cbType1, 0x20, 7, NULL);
    uint32_t cbType2 = 0xf;
    o->m_20 = sub_0b49490(pDevice, &cbType2, 0x10, 7, NULL);
    o->m_30 = -1;
    o->m_28 = -1;
}

// @func 0x00aae8c0
// [V] Target set 0x99, viewport (0, 0, 2w, 2h) from the u32 pair at +0x08, textures
// (g_17a1290 +0x3f78, m_00), constants (a >> g_181a770[0x7d0], b, w, h) divided by the u16 divisors
// at g_17a1290 +0x1a6 / +0x1a8 (1 when 0), full-screen pass 0x79 between sub_0b32a50 / sub_0b32a80.
void sub_0aae8c0(uint8_t* p, Unk_GfxContext* pCtx, uint32_t a, uint32_t b)
{
    Unk_Obj179f5d0* o = (Unk_Obj179f5d0*)p;
    uint32_t w = *(const uint32_t*)(p + 0x08);
    uint32_t h = *(const uint32_t*)(p + 0x0c);
    sub_0abd6e0(g_17a1290, pCtx, 0x99, 0, 0, false);
    float fw = (float)(int64_t)w;
    float fh = (float)(int64_t)h;
    sub_0b30060(pCtx, 0.0f, 0.0f, fw + fw, fh + fh, 0.0f, 1.0f);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0a869f0(pCtx);
    void* tex[2] = { NULL, NULL };
    tex[0] = Unk_Rt(0x3f78);
    tex[1] = o->m_00;
    SetPsTextures(pCtx, 0, 2, tex);

    void* pGpu = NULL;
    float* cb = (float*)sub_0b436b0(&o->m_10, 0x10, &pGpu);
    uint16_t div0 = *(const uint16_t*)(g_17a1290 + 0x1a6);
    a >>= g_181a770[0x7d0];
    uint16_t div1 = *(const uint16_t*)(g_17a1290 + 0x1a8);
    float d0 = div0 != 0 ? (float)div0 : 1.0f;
    float d1 = div1 != 0 ? (float)div1 : 1.0f;
    cb[0] = (float)(int64_t)a / d0;
    cb[1] = (float)(int64_t)b / d1;
    cb[2] = fw / d0;
    cb[3] = fh / d1;
    sub_0b437d0(&o->m_10, pCtx, cb, 0x10);
    void* cbs[1] = { pGpu };
    SetPsConstantBuffers(pCtx, 0, 1, cbs);

    sub_0b32a50(pCtx, *(void* const*)(sub_09b1f00() + 0x8f8));
    sub_0b90ea0(g_1a79368, pCtx, 0x79, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    sub_0b32a80(pCtx, *(void* const*)(sub_09b1f00() + 0x8f8));
}

// Binds the surfaces of a g_17a1290 list (count at off, pointers after it) [V 0xaaed3a, 0xaaee5f].
static inline void Unk_BindSurfaceList(Unk_GfxContext* pCtx, uint32_t off)
{
    for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + off); i++)
    {
        const uint8_t* pSurf = *(const uint8_t* const*)(g_17a1290 + off + 8 + (uint64_t)i * 8);
        if (pSurf)
            sub_0b309c0(pCtx, *(void* const*)(pSurf + 0x20), i, 0);
    }
}

// @func 0x00aaeb00
// [V] Three full-screen passes: 0x7a into set 0x9a (textures +0x3f78, +0x3f70, m_00; constants
// from a..d and the camera at pFrame +8 -> +0x300), 0x7b into set 0x9b (texture +0x3d38; vertex
// constants from the next power of two >= max(c, d), at least 8, doubled), 0x7c into set 0x9c.
void sub_0aaeb00(uint8_t* p, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                 const uint8_t* pFrame)
{
    Unk_Obj179f5d0* o = (Unk_Obj179f5d0*)p;
    uint32_t m = c > d ? c : d;
    uint32_t pow2;
    uint32_t next = 1;
    do
    {
        pow2 = next;
        next = pow2 * 2;
    } while (pow2 < m);

    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0a869f0(pCtx);
    sub_0abd6e0(g_17a1290, pCtx, 0x9a, 0, 0, false);
    uint32_t size = pow2 >= 8 ? pow2 : 8;
    void* tex[3] = { NULL, NULL, NULL };
    tex[0] = Unk_Rt(0x3f78);
    tex[1] = Unk_Rt(0x3f70);
    tex[2] = o->m_00;
    SetPsTextures(pCtx, 0, 3, tex);

    void* pGpu = NULL;
    float* cb = (float*)sub_0b436b0(&o->m_18, 0x20, &pGpu);
    uint16_t div0 = *(const uint16_t*)(g_17a1290 + 0x1a6);
    a >>= g_181a770[0x7d0];
    uint16_t div1 = *(const uint16_t*)(g_17a1290 + 0x1a8);
    float d0 = div0 != 0 ? (float)div0 : 1.0f;
    float d1 = div1 != 0 ? (float)div1 : 1.0f;
    cb[0] = (float)(int64_t)a / d0;
    cb[1] = (float)(int64_t)b / d1;
    cb[2] = (float)(int64_t)c;
    cb[3] = (float)(int64_t)d;
    const uint8_t* pCam = *(const uint8_t* const*)(*(const uint8_t* const*)(pFrame + 8) + 0x300);
    cb[4] = *(const float*)(pCam + 0xa8);   // projection row 2 z
    cb[5] = *(const float*)(pCam + 0xb8);   // projection row 3 z
    cb[6] = 1.0f / d0;
    cb[7] = 1.0f / d1;
    sub_0b437d0(&o->m_18, pCtx, cb, 0x20);
    void* cbs[1] = { pGpu };
    SetPsConstantBuffers(pCtx, 0, 1, cbs);
    sub_0b90ea0(g_1a79368, pCtx, 0x7a, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Unk_BindSurfaceList(pCtx, 0x7870);

    sub_0abd6e0(g_17a1290, pCtx, 0x9b, 0, 0, false);
    tex[0] = Unk_Rt(0x3d38);
    SetPsTextures(pCtx, 0, 1, tex);
    size += size;
    pGpu = NULL;
    float* cb2 = (float*)sub_0b436b0(&o->m_20, 0x10, &pGpu);
    float fs = (float)(int64_t)size;
    float inv = 1.0f / fs;
    cb2[0] = inv;
    cb2[1] = inv;
    cb2[2] = fs;
    cb2[3] = fs;
    sub_0b437d0(&o->m_20, pCtx, cb2, 0x10);
    cbs[0] = pGpu;
    SetVsConstantBuffers(pCtx, 1, 1, cbs);
    sub_0b90ea0(g_1a79368, pCtx, 0x7b, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Unk_BindSurfaceList(pCtx, 0x78c0);

    sub_0abd6e0(g_17a1290, pCtx, 0x9c, 0, 0, false);
    tex[0] = Unk_Rt(0x3d90);
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b90ea0(g_1a79368, pCtx, 0x7c, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00aaef10
// [V] Cached after the first success.  Otherwise walks back from the current frame over at most 30
// frames to the newest whose result (frame block +0x8f8) is ready, takes its value, clears it and
// remembers the frame; when none is found the value and frame become 0.
int32_t sub_0aaef10(uint8_t* p, int64_t* pFrameOut)
{
    Unk_Obj179f5d0* o = (Unk_Obj179f5d0*)p;
    if (o->m_28 >= 0)
    {
        if (pFrameOut)
            *pFrameOut = o->m_30;
        return (int32_t)o->m_28;
    }

    int64_t frame = GetCurrentFrameNumber();
    for (uint32_t n = 0; frame >= 0;)
    {
        if (sub_0b2da50((uint8_t*)sub_09b1e60(frame) + 0x8f8))
        {
            o->m_28 = sub_0b2daa0((uint8_t*)sub_09b1e60(frame) + 0x8f8);
            o->m_30 = frame;
            sub_0b2d910((uint8_t*)sub_09b1e60(frame) + 0x8f8);
            if (pFrameOut)
                *pFrameOut = o->m_30;
            return (int32_t)o->m_28;
        }
        frame--;
        if (++n >= 0x1e)
        {
            o->m_28 = 0;
            o->m_30 = 0;
            if (pFrameOut)
            {
                *pFrameOut = 0;
                return (int32_t)o->m_28;
            }
            return 0;
        }
    }
    return 0;
}

// @func 0x00aaf000
float sub_0aaf000(void)
{
    float v = *sub_0b3df40(g_17a1290 + 0x3de0);
    float r = __isinff(v) ? 10000.0f : v;
    return v < 0.0f ? 10000.0f : r;
}
