// Reconstruction of TU 1314 (0xb49040..0xb49c6e, 19 functions): typed ndgi buffer creation
// wrappers and the default (fallback) textures / null buffer.
// Reconstruction by render-56; the six *ppBuf wrappers share one prototype with unk/render.h
// (render-64 declaration fix).
//
// Path UNRESOLVED.  The TU has no path string; its only strings are the debug names of the
// buffers it creates ('VertexBuffer', 'IndexBuffer', 'ConstantBuffer', 'StructuredBuffer',
// 'RwStructuredBuffer', 'RawBuffer', 'FeedbackBuffer', 'NullBuffer' [N 0x1178cad..0x1178d12]).
// It sits between ndlib/render/ndgi/ndgi-orbis-device.cpp (TU 1313) and
// ndlib/render/ndgi/frame-submission.cpp (TU 1315); db/curated/tu_modules.csv gives
// ndlib/render/ndgi (neighbour interpolation).  The file name stays tu_1314.cpp.
//
// Every wrapper copies the 4-byte allocation context into a local, packs a two-qword buffer
// description and calls one of the two ndgi creation entry points of TU 1313:
//   sub_0b430f0 (returns the buffer; then named with sub_0b2db90 unconditionally), or
//   sub_0b43500 (writes *ppBuf and returns a bool; named only on success).
// Description bits as written here (meaning from NdgiCreateBuffer 0xb43120, roles [I]):
//   q0: bits 0..31 size in bytes; bits 32..47 a 16-bit argument of the raw-buffer wrappers;
//       0x1 << 32 vertex, 0x2 << 32 index, 0x4 << 32 constant, 0x8 << 32 structured,
//       0x80 << 32 read/write; (flag == 1) adds 0x8 << 32 and bit 53 (vertex / index);
//       bit 54 structured; bit 53 raw (+ bit 52 when the raw flag is set).
//   q1: bits 0..15 usage, bits 16..31 stride.
// The three device functions at the end create two 16x16 textures (zero / 0xff texels, format
// 0x1c, memory type 0xe) and a 1x1 six-face texture, store views of them in g_1a39230,
// g_1a39238 and g_1a39240, and a 4-byte buffer of memory type 0xf whose view is g_1a39248.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"   // Unk_AllocContext
#include "unk/render.h"    // sub_0b43500, sub_0b2db90, sub_0b43550, CreateTextureMap2d, render-56 section

// @func 0x00b49040 sym=_ZL11sub_0b49040PcmPKcz
// @func 0x00b49100 sym=_ZL11sub_0b49100PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b49040, sub_0b49100)

// The 16-byte description returned by sub_0b43550 (the existing buffer's description), as the
// feedback-buffer wrappers rewrite it [V 0xb498b5..0xb498c1].  File-local.
struct Unk_T1314BufDesc
{
    union {
        uint64_t m_00;     // low dword kept, high dword cleared
        uint32_t m_00lo;   // INFERRED: read as a dword (`mov eax, dword`) [V 0xb498ba, 0xb49940]
    };
    uint32_t m_08;   // set to 3 (usage [I])
    uint32_t m_0c;   // kept
};

// @func 0x00b49220
// Vertex buffer of count * stride bytes.  usage == 1 selects kind 0x9 and bit 53.
void* sub_0b49220(Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t count,
                  uint32_t stride, uint16_t a, uint32_t usage, uint32_t b)
{
    const bool one = usage == 1;
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | (one ? 0x900000000ULL : 0x100000000ULL) | ((uint64_t)one << 53);
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx = *pCtx;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pData, b, 1);
    sub_0b2db90(&pBuf, "VertexBuffer");
    return pBuf;
}

// @func 0x00b492c0
// Vertex buffer into *ppBuf through sub_0b43500 (track = 1); returns the creation result in al
// [V 0xb4934e].  Prototype shared with unk/render.h (render-64 declaration fix).
bool sub_0b492c0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t count,
                 uint32_t stride, uint16_t a, uint32_t usage, uint32_t b)
{
    const bool one = usage == 1;
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | (one ? 0x900000000ULL : 0x100000000ULL) | ((uint64_t)one << 53);
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, desc, pData, b, 1);
    if (ok)
        sub_0b2db90(ppBuf, "VertexBuffer");
    return ok;
}

// @func 0x00b49360
// Index buffer of size bytes; usage == 1 selects kind 0xa and bit 53.  'format' is forwarded
// as the creation argument (0x39 from TU 1338).
void* sub_0b49360(Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t size,
                  uint16_t a, uint32_t usage, uint32_t format)
{
    const bool one = usage == 1;
    uint64_t desc[2];
    desc[0] = (uint64_t)size | (one ? 0xa00000000ULL : 0x200000000ULL) | ((uint64_t)one << 53);
    desc[1] = a;
    Unk_AllocContext ctx = *pCtx;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pData, format, 1);
    sub_0b2db90(&pBuf, "IndexBuffer");
    return pBuf;
}

// @func 0x00b493f0
// Index buffer into *ppBuf.
bool sub_0b493f0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, const void* pData, uint32_t size,
                 uint16_t format, uint32_t flag, uint32_t a)
{
    const bool one = flag == 1;
    uint64_t desc[2];
    desc[0] = (uint64_t)size | (one ? 0xa00000000ULL : 0x200000000ULL) | ((uint64_t)one << 53);
    desc[1] = format;
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, desc, pData, a, 1);
    if (ok)
        sub_0b2db90(ppBuf, "IndexBuffer");
    return ok;
}

// @func 0x00b49490
// Constant buffer, size rounded up to 16.
void* sub_0b49490(void* pDevice, const uint32_t* pMemType, uint32_t size, uint16_t a, const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)((size + 0xf) & ~0xfu) | 0x400000000ULL;
    desc[1] = a;
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pInit, 0, 1);
    sub_0b2db90(&pBuf, "ConstantBuffer");
    return pBuf;
}

// @func 0x00b49500
// Constant buffer into *pBuf; pDevice is forwarded unread.
bool sub_0b49500(void* pBuf, void* pDevice, const uint32_t* pMemType, uint32_t size, uint16_t a,
                 const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)((size + 0xf) & ~0xfu) | 0x400000000ULL;
    desc[1] = a;
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    const bool ok = sub_0b43500((void**)pBuf, (Unk_GfxDevice*)pDevice, &ctx, desc, pInit, 0, 1);
    if (ok)
        sub_0b2db90(pBuf, "ConstantBuffer");
    return ok;
}

// @func 0x00b49580
// Structured buffer of count elements of stride bytes.
void* sub_0b49580(void* pDevice, const uint32_t* pMemType, uint32_t stride, uint32_t count, uint16_t a,
                  const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | 0x40000800000000ULL;
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pInit, 0, 1);
    sub_0b2db90(&pBuf, "StructuredBuffer");
    return pBuf;
}

// @func 0x00b495f0
// Structured buffer into *ppBuf; the result is the creation byte [V 0xb4965c].  buffers.cpp
// passes its m_pMemory slot and a context copied from its by-value format object.
bool sub_0b495f0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t stride, uint32_t count,
                 uint16_t a, const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | 0x40000800000000ULL;
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, desc, pInit, 0, 1);
    if (ok)
        sub_0b2db90(ppBuf, "StructuredBuffer");
    return ok;
}

// @func 0x00b49670
// Read/write structured buffer (no callers in the image).
void* sub_0b49670(void* pDevice, const uint32_t* pMemType, uint32_t stride, uint32_t count, uint16_t a,
                  const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | 0x40008800000000ULL;
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pInit, 0, 1);
    sub_0b2db90(&pBuf, "RwStructuredBuffer");
    return pBuf;
}

// @func 0x00b496e0
// Read/write structured buffer into *ppBuf (result: creation byte [V 0xb4974c]).
bool sub_0b496e0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t stride, uint32_t count,
                 uint16_t a, const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)(count * stride) | 0x40008800000000ULL;
    desc[1] = (uint64_t)(stride << 16) | a;
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, desc, pInit, 0, 1);
    if (ok)
        sub_0b2db90(ppBuf, "RwStructuredBuffer");
    return ok;
}

// @func 0x00b49760
// Raw buffer (no callers in the image): bit 53, plus bit 52 when 'rw' is set; b (low 16 bits)
// goes to q0 bits 32..47.
void* sub_0b49760(void* pDevice, const uint32_t* pMemType, uint32_t size, uint16_t a, uint32_t b, bool rw,
                  const void* pInit)
{
    uint64_t desc[2];
    desc[0] = (uint64_t)size | (rw ? 0x30000000000000ULL : 0x20000000000000ULL) | ((uint64_t)(b & 0xffff) << 32);
    desc[1] = a;
    Unk_AllocContext ctx;
    ctx.field_00 = *pMemType;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, pInit, 0, 1);
    sub_0b2db90(&pBuf, "RawBuffer");
    return pBuf;
}

// @func 0x00b497f0
// Raw buffer into *ppBuf (CreateRawBuffer's forward; result: creation byte [V 0xb49874]).
// 'rw' is a byte tested with `test bl, bl` [V 0xb4981b]; uint8_t as its callers pass it.
bool sub_0b497f0(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, uint32_t size, uint16_t a,
                 uint32_t b, uint8_t rw, const void* pInit)
{
    uint64_t desc[2];
    desc[1] = a;
    desc[0] = ((uint64_t)(b & 0xffff) << 32) | size | (rw ? 0x30000000000000ULL : 0x20000000000000ULL);
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, desc, pInit, 0, 1);
    if (ok)
        sub_0b2db90(ppBuf, "RawBuffer");
    return ok;
}

// @func 0x00b49880
// Feedback buffer for pBuf (no callers in the image): pBuf's description with the high dword
// of q0 cleared and the low dword of q1 set to 3; no initial data, creation arguments 0, 0.
void* sub_0b49880(void* pDevice, const Unk_AllocContext* pCtx, void* pBuf)
{
    Unk_T1314BufDesc desc = *(const Unk_T1314BufDesc*)sub_0b43550(&pBuf);
    desc.m_00 = desc.m_00lo;   // low dword reloaded, stored back as a qword [V 0xb498ba]
    desc.m_08 = 3;
    Unk_AllocContext ctx = *pCtx;
    void* pNew = sub_0b430f0(pDevice, &ctx, (const uint64_t*)&desc, NULL, 0, 0);
    sub_0b2db90(&pNew, "FeedbackBuffer");
    return pNew;
}

// @func 0x00b49900
// Feedback buffer for pBuf into *ppBuf (track = 0).
bool sub_0b49900(void** ppBuf, Unk_GfxDevice* pDevice, const Unk_AllocContext* pCtx, void* pBuf)
{
    Unk_T1314BufDesc desc = *(const Unk_T1314BufDesc*)sub_0b43550(&pBuf);
    desc.m_00 = desc.m_00lo;   // low dword reloaded, stored back as a qword [V 0xb498ba]
    desc.m_08 = 3;
    Unk_AllocContext ctx = *pCtx;
    const bool ok = sub_0b43500(ppBuf, pDevice, &ctx, (const uint64_t*)&desc, NULL, 0, 0);
    if (ok)
        sub_0b2db90(ppBuf, "FeedbackBuffer");
    return ok;
}

// @func 0x00b49990
// Two 16x16 textures (format 0x1c, row pitch 0x40), one with zero texels and one with 0xff
// texels; their views (format 0x1c) become g_1a39230 and g_1a39238.  Caller sub_0a86a90.
void sub_0b49990(Unk_GfxDevice* pDevice)
{
    uint8_t texels[0x400];
    memset(texels, 0, sizeof(texels));
    Unk_TextureDesc2d desc;
    desc.m_00 = 0x10;
    desc.m_02 = 0x10;
    desc.m_04 = 1;
    desc.m_05 = 1;
    desc.m_06 = 0x1c;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;
    {
        Unk_TextureInitData init;
        init.m_data = texels;
        init.m_08 = 0x40;
        uint32_t memType = 0xe;
        void* pTex = CreateTextureMap2d(pDevice, &memType, &desc, &init, NULL);
        g_1a39230 = sub_0b406c0(pDevice, pTex, 0x1c);
    }
    memset(texels, 0xff, sizeof(texels));
    {
        Unk_TextureInitData init;
        init.m_data = texels;
        init.m_08 = 0x40;
        uint32_t memType = 0xe;
        void* pTex = CreateTextureMap2d(pDevice, &memType, &desc, &init, NULL);
        g_1a39238 = sub_0b406c0(pDevice, pTex, 0x1c);
    }
}

// @func 0x00b49ac0
// 1x1 texture with six faces (m_05 = 6 [I]), each a zero texel with row pitch 4; its view
// becomes g_1a39240 (the default cubemap of bg-geometry.cpp).
void sub_0b49ac0(Unk_GfxDevice* pDevice)
{
    Unk_TextureDesc2d desc;
    desc.m_00 = 1;
    desc.m_02 = 1;
    desc.m_04 = 1;
    desc.m_05 = 6;
    desc.m_06 = 0x1c;
    desc.m_07 = 0;
    desc.m_08 = 0x10001;
    desc.m_0c = 8;
    uint32_t texels[6] = { 0, 0, 0, 0, 0, 0 };
    Unk_TextureInitData init[6] = {
        { &texels[0], 4 }, { &texels[1], 4 }, { &texels[2], 4 },
        { &texels[3], 4 }, { &texels[4], 4 }, { &texels[5], 4 },
    };
    uint32_t memType = 0xe;
    void* pTex = CreateTextureMap2d(pDevice, &memType, &desc, init, NULL);
    g_1a39240 = sub_0b406c0(pDevice, pTex, 0x1c);
}

// @func 0x00b49c00
// 4-byte buffer (q0 = 0, q1 = 4) in memory type 0xf; its view (sub_0b43970) becomes g_1a39248.
void sub_0b49c00(Unk_GfxDevice* pDevice)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xf;
    uint64_t desc[2];
    desc[0] = 0;
    desc[1] = 4;
    void* pBuf = sub_0b430f0(pDevice, &ctx, desc, NULL, 0, 1);
    sub_0b2db90(&pBuf, "NullBuffer");
    g_1a39248 = (uint64_t)sub_0b43970(pDevice, pBuf, 0);
}
