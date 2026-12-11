// Reconstruction of TU 1338 (0xb8f210..0xb90215, 11 functions): dynamic vertex / index streams.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string at all.  It sits between
// ndlib/render/post/post-shading-win.cpp (TU 1336, with TU 1337 between them; TU 1337 has no path)
// and ndlib/render/post/post-shape-win.cpp (TU 1339).  db/curated/tu_modules.csv gives
// ndlib/render/post (neighbour interpolation, medium).  The stream fields it touches are the
// Unk_DynamicStream of ndlib/render/post/dynamic-stream-mgr.h, which TU 1363 inlines (its assert
// texts name m_pBufferStart, m_pCurrent and m_bufferSize).  The file name stays tu_1338.cpp
// (src/unsorted/AGENTS.md).
//
// What the code does [V]:
//   * sub_0b8f3f0 creates one stream: size at +0x20, a word at +0x24, then the buffer at +0x00
//     (index buffer through sub_0b49360 when kind != 0, else a vertex buffer of size / 4 four-byte
//     elements through sub_0b49220).  sub_0b8f480 maps it (+0x10 = +0x18 = the CPU address,
//     +0x08 the GPU address); sub_0b8f4b0 unmaps it and clears +0x10..+0x1f; sub_0b8f4e0
//     releases the buffer.
//   * g_1a78788 holds 4 frames x 19 streams (0x2f8 bytes per frame).  sub_0b8f4f0 (render-mgr.cpp)
//     creates all of them, sub_0b8fac0 (frame-params.cpp) maps the streams of frame & 3 and returns
//     them, sub_0b8fc70 (RenderFrameJob) unmaps them, sub_0b8fed0 releases everything.  The stream
//     functions are inlined into these four.
//   * sub_0b8fff0 is the TU's static initialiser: every stream zeroed with +0x24 = 7.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"   // Unk_AllocContext
#include "unk/render.h"    // Unk_DynamicStream, sub_0b49220, sub_0b49360, render-42 / render-46 sections
#include "unk/nd-tu-statics.h"

// @func 0x00b8f210 sym=_ZL11sub_0b8f210PcmPKcz
// @func 0x00b8f2d0 sym=_ZL11sub_0b8f2d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b8f210, sub_0b8f2d0)

// Streams per frame and frames in g_1a78788 [V 0xb8fed0: 0x2f8 = 19 * 0x28, 0xbe0 = 4 * 0x2f8].
static const uint32_t kStreamsPerFrame = 19;
static const uint32_t kStreamFrames = 4;

static inline uint32_t& Dsm_Word24(Unk_DynamicStream* s)
{
    return *(uint32_t*)s->pad_24;   // +0x24: stored by sub_0b8f3f0, 7 after static init [V]
}
static inline void** Dsm_Buffer(Unk_DynamicStream* s)
{
    return (void**)s->pad_00;       // +0x00: the buffer [V]
}
static inline Unk_DynamicStream* Dsm_Frame(void* pMgr, int64_t frame)
{
    return (Unk_DynamicStream*)pMgr + (uint32_t)(frame & 3) * kStreamsPerFrame;
}

// Inline bodies of sub_0b8f3f0 / sub_0b8f480 / sub_0b8f4b0 / sub_0b8f4e0.
static inline void Dsm_Create(Unk_DynamicStream* s, void* pDevice, uint32_t size, uint32_t kind, uint32_t a)
{
    s->m_bufferSize = size;
    Dsm_Word24(s) = a;
    Unk_AllocContext ctx;
    if (kind != 0) {
        ctx.field_00 = 0xf;
        *Dsm_Buffer(s) = sub_0b49360((Unk_GfxDevice*)pDevice, &ctx, NULL, size, (uint16_t)a, 0, 0x39);
    } else {
        ctx.field_00 = 0xf;
        *Dsm_Buffer(s) = sub_0b49220((Unk_GfxDevice*)pDevice, &ctx, NULL, size >> 2, 4, (uint16_t)a, 0, 0);
    }
}
static inline void Dsm_Map(Unk_DynamicStream* s)
{
    void* p = NULL;
    if (*Dsm_Buffer(s) != NULL)
        p = sub_0b436b0(Dsm_Buffer(s), s->m_bufferSize, &s->m_08);
    s->m_pCurrent = (uint8_t*)p;
    s->m_pBufferStart = (uint8_t*)p;
}
static inline void Dsm_Unmap(Unk_DynamicStream* s, Unk_GfxContext* pCtx)
{
    if (*Dsm_Buffer(s) != NULL)
        sub_0b437d0(Dsm_Buffer(s), pCtx, s->m_pBufferStart, s->m_bufferSize);
    s->m_pCurrent = NULL;
    s->m_pBufferStart = NULL;
}

// @func 0x00b8f3f0
void sub_0b8f3f0(Unk_DynamicStream* pStream, void* pDevice, uint32_t size, uint32_t kind, uint32_t a)
{
    Dsm_Create(pStream, pDevice, size, kind, a);
}

// @func 0x00b8f480
// pCtx is not read [V].
void sub_0b8f480(Unk_DynamicStream* pStream, Unk_GfxContext* pCtx)
{
    (void)pCtx;
    Dsm_Map(pStream);
}

// @func 0x00b8f4b0
void sub_0b8f4b0(Unk_DynamicStream* pStream, Unk_GfxContext* pCtx)
{
    Dsm_Unmap(pStream, pCtx);
}

// @func 0x00b8f4e0
// Releases the buffer (no callers; inlined into sub_0b8fed0).
void sub_0b8f4e0(Unk_DynamicStream* pStream)
{
    sub_0b43570(Dsm_Buffer(pStream));
}

// @func 0x00b8f4f0
// Creates the 19 streams of each of the 4 frames.  Streams 0..5 are vertex buffers, 6..18 index
// buffers; stream 5 is created before stream 4 [V call order 0xb8f6a7 / 0xb8f6fb].  Sizes [V].
void sub_0b8f4f0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    for (uint32_t f = 0; f < kStreamFrames; f++) {
        Unk_DynamicStream* s = (Unk_DynamicStream*)p + f * kStreamsPerFrame;
        Dsm_Create(&s[0], pDevice, 0x40000, 0, 8);
        Dsm_Create(&s[1], pDevice, 0x40000, 0, 8);
        Dsm_Create(&s[2], pDevice, 0xe00000, 0, 8);
        Dsm_Create(&s[3], pDevice, 0x2c0000, 0, 8);
        Dsm_Create(&s[5], pDevice, 0x100000, 0, 8);
        Dsm_Create(&s[4], pDevice, 0x2000, 0, 8);
        Dsm_Create(&s[6], pDevice, 0x2000, 1, 8);
        Dsm_Create(&s[7], pDevice, 0x2000, 1, 8);
        Dsm_Create(&s[8], pDevice, 0x400000, 1, 8);
        Dsm_Create(&s[9], pDevice, 0x40000, 1, 8);
        Dsm_Create(&s[10], pDevice, 0x8000, 1, 8);
        Dsm_Create(&s[11], pDevice, 0x800, 1, 8);
        Dsm_Create(&s[12], pDevice, 0x3000, 1, 8);
        Dsm_Create(&s[13], pDevice, 0x2000, 1, 8);
        Dsm_Create(&s[14], pDevice, 0x1000, 1, 8);
        Dsm_Create(&s[15], pDevice, 0x1000, 1, 8);
        Dsm_Create(&s[16], pDevice, 0x1000, 1, 8);
        Dsm_Create(&s[17], pDevice, 0x1000, 1, 8);
        Dsm_Create(&s[18], pDevice, 0x1000, 1, 8);
    }
}

// @func 0x00b8fac0
// Maps the streams of frame (frame & 3) and returns the first of them.
void* sub_0b8fac0(void* pObj, int64_t frame)
{
    Unk_DynamicStream* s = Dsm_Frame(pObj, frame);
    for (uint32_t i = 0; i < kStreamsPerFrame; i++)
        Dsm_Map(&s[i]);
    return s;
}

// @func 0x00b8fc70
// Unmaps the streams of frame (frame & 3), with a NULL device context [V esi = 0].
void sub_0b8fc70(void* pObj, int64_t frame)
{
    Unk_DynamicStream* s = Dsm_Frame(pObj, frame);
    for (uint32_t i = 0; i < kStreamsPerFrame; i++)
        Dsm_Unmap(&s[i], NULL);
}

// @func 0x00b8fed0
// Releases the buffers of all 76 streams.
void sub_0b8fed0(uint8_t* p)
{
    Unk_DynamicStream* s = (Unk_DynamicStream*)p;
    for (uint32_t i = 0; i < kStreamFrames * kStreamsPerFrame; i++)
        sub_0b43570(Dsm_Buffer(&s[i]));
}

// The stream table.  render.h declares it as bytes; the original is an object whose constructor
// runs in the static initialiser below.  INFERRED: a 4 x 19 array of streams whose default
// constructor zeroes the stream and sets +0x24 to 7.
uint8_t g_1a78788[kStreamFrames * kStreamsPerFrame * sizeof(Unk_DynamicStream)] __attribute__((aligned(16)));

namespace {
struct Dsm_StaticInit
{
    Dsm_StaticInit()
    {
        Unk_DynamicStream* s = (Unk_DynamicStream*)g_1a78788;
        for (uint32_t i = 0; i < kStreamFrames * kStreamsPerFrame; i++) {
            Unk_DynamicStream* p = &s[i];
            *Dsm_Buffer(p) = NULL;
            p->m_08 = NULL;
            p->m_pBufferStart = NULL;
            p->m_pCurrent = NULL;
            p->m_bufferSize = 0;
            Dsm_Word24(p) = 7;
        }
    }
};
Dsm_StaticInit s_staticInit;
}   // namespace

// @func 0x00b8fff0 sym=_GLOBAL__sub_I_tu_1338.cpp
// Static initialiser: constructs g_1a78788 (above).
