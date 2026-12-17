// shared/src/ndlib/render/window-context.cpp (TU 1257, 0xac49b0..0xac59db, 14 functions).
// Reconstruction by o55-rnd-2.  Path from the assert strings (unique-cpp-path-string).
//
// WindowContext binds a device context and the frame's dynamic streams for one of five
// window types (frame parameters from sub_09b1f00: +0xa8 stream array, +0xb0 device
// contexts, +0x8a0 four 16-byte glyph buffers).  The drawing helpers all follow one pattern:
// render states (sub_0ba4920 mode 1), shader pair 5 of g_1a7c208, vertices allocated from the
// vertex stream (sub_0ac4f80, the inlined dynamic-stream-mgr.h accessors), vertex layout 2 of
// g_179fb98, the screen transform (2/1280, -2/720, -1, 1) as a vertex constant buffer, then
// a draw.  Vertices are written after the state calls, as in the image.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // g_17aaa20
#include "unk/ndlib-util.h"    // sub_09b1f00
#include "unk/render.h"

static const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/window-context.cpp";
static const char kStreamFile[] = ".\\ndlib/render/post/dynamic-stream-mgr.h";

// Frame parameter fields used here (layout of the frame-params block UNRESOLVED).
static inline Unk_DynamicStream* UnkWin_Streams(uint8_t* pFrame)
{
    return *(Unk_DynamicStream**)(pFrame + 0xa8);
}
static inline Unk_GfxContext** UnkWin_Contexts(uint8_t* pFrame)
{
    return *(Unk_GfxContext***)(pFrame + 0xb0);
}

// @func 0x00ac49b0 sym=_ZL11sub_0ac49b0PcmPKcz
// @func 0x00ac4a70 sym=_ZL11sub_0ac4a70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac49b0, sub_0ac4a70)

// @func 0x00ac4b90 sym=_ZN17Unk_WindowContextC2EjP14Unk_GfxContext
// Types 0-2 take a device context from the frame, 3 and 4 the one passed in.  While
// g_17aaa20 is set the context is left disabled (type -1, no pointers).
Unk_WindowContext::Unk_WindowContext(uint32_t type, Unk_GfxContext* pCtx)
{
    m_50 = NULL;
    if (g_17aaa20) {
        m_type = 0xffffffff;
        m_08 = NULL;
        m_10 = NULL;
        m_18 = NULL;
        m_20 = NULL;
        m_28 = NULL;
        m_30 = NULL;
        m_38 = NULL;
        m_40 = NULL;
        m_48 = 0xffffffff;
        return;
    }

    m_type = type;
    uint8_t* pFrame = sub_09b1f00();
    Unk_DynamicStream* pStreams;
    switch (type) {
    case 0:
        m_08 = UnkWin_Contexts(pFrame)[0];
        pStreams = UnkWin_Streams(pFrame);
        m_10 = &pStreams[0];
        m_18 = &pStreams[6];
        break;
    case 1:
        m_08 = UnkWin_Contexts(pFrame)[2];
        pStreams = UnkWin_Streams(pFrame);
        m_10 = &pStreams[2];
        m_18 = &pStreams[8];
        break;
    case 2:
        m_08 = UnkWin_Contexts(pFrame)[1];
        pStreams = UnkWin_Streams(pFrame);
        m_10 = &pStreams[1];
        m_18 = &pStreams[7];
        break;
    case 3:
        m_08 = pCtx;
        pStreams = UnkWin_Streams(pFrame);
        m_10 = &pStreams[4];
        m_18 = &pStreams[13];
        break;
    case 4:
        m_08 = pCtx;
        pStreams = UnkWin_Streams(pFrame);
        m_10 = &pStreams[1];
        m_18 = &pStreams[7];
        break;
    default:
        // m_08 / m_10 / m_18 stay unset (as in the image).
        RECON_ASSERTF(false, NULL, kFile, "WindowContext", 0x72, "Unknown WindowContextType '%d'!", type);
        pStreams = UnkWin_Streams(pFrame);
        break;
    }
    m_20 = &pStreams[3];
    m_28 = &pStreams[9];
    m_30 = &UnkWin_Streams(pFrame)[10];
    m_38 = &UnkWin_Streams(pFrame)[11];
    m_40 = &UnkWin_Streams(pFrame)[12];
    m_48 = 0;
    m_50 = NULL;
}

// @func 0x00ac4d90 sym=_ZN17Unk_WindowContextD2Ev
Unk_WindowContext::~Unk_WindowContext()
{
}

// @func 0x00ac4da0
// Empty in the image (a single ret); no callers.
void sub_0ac4da0()
{
}

// @func 0x00ac4db0
void sub_0ac4db0(Unk_WindowContext* pWin)
{
    sub_0b2bba0(pWin->m_08, 0);
    sub_0b3ac80(pWin->m_08);
}

// @func 0x00ac4de0
void* Unk_WindowContext::GetGlyphBuffer(int32_t fontIndex)
{
    RECON_ASSERT(fontIndex < 4, "fontIndex < 4", kFile, "GetGlyphBuffer", 0x9c);
    // Q14: the index is widened before the call, as the image does (movsxd first).
    int64_t index = fontIndex;
    return sub_09b1f00() + 0x8a0 + index * 16;
}

// Vertex constant buffer (2/1280, -2/720, -1, 1) and the common state set-up of the drawing
// helpers.  INFERRED: written out in each helper in the original (each has its own
// constant-pool copy); kept as code, not as a helper, to keep the call order visible.
#define UNKWIN_SCREEN_XFORM { { 0.0015625f, -0.0027777778f, -1.0f, 1.0f } }

// @func 0x00ac4e40
// Line from (x0, y0) to (x1, y1).
void sub_0ac4e40(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1)
{
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 2);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    void* pCb = sub_0ba4d80(pCtx, &xform);
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y1;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    sub_0ba49f0(pWin, 3, 2, baseVertex);
}

// @func 0x00ac4f80
// Allocates count 16-byte vertices from the window's vertex stream; returns the index of the
// first one, or 0 with *ppOut = NULL when the stream is full.  The three dynamic-stream-mgr.h
// accessors (GetPointerAligned, SetPointer, GetIndexByPointerAndAlignedSize) are inline.
uint32_t sub_0ac4f80(Unk_WindowContext* pWin, void** ppOut, uint32_t count)
{
    Unk_DynamicStream* pStream = pWin->m_10;

    RECON_ASSERT(pStream->m_pBufferStart != NULL && pStream->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", kStreamFile, "GetPointerAligned", 0x71);
    const uint64_t used = (uint64_t)(pStream->m_pCurrent - pStream->m_pBufferStart) + 0xf;
    *ppOut = pStream->m_pBufferStart + (used - (used & 0xf));

    uint8_t* pNew = (uint8_t*)*ppOut + (uint64_t)count * 16;
    if (pStream->m_pBufferStart == NULL || pStream->m_pCurrent == NULL ||
        !(pNew - pStream->m_pBufferStart < (int64_t)pStream->m_bufferSize)) {
        *ppOut = NULL;
        return 0;
    }
    pStream->m_pCurrent = pNew;
    RECON_ASSERT(pStream->m_pCurrent - pStream->m_pBufferStart <= (int64_t)pStream->m_bufferSize,
                 "m_pCurrent - m_pBufferStart <= m_bufferSize", kStreamFile, "SetPointer", 0x94);

    RECON_ASSERT(pStream->m_pBufferStart != NULL && pStream->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", kStreamFile,
                 "GetIndexByPointerAndAlignedSize", 0x99);
    return (uint32_t)(((uint8_t*)*ppOut - pStream->m_pBufferStart) / 16);
}

// @func 0x00ac50e0
// Filled rectangle (x0, y0)-(x1, y1), triangle strip of 4 vertices.
void sub_0ac50e0(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1)
{
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 4);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    void* pCb = sub_0ba4d80(pCtx, &xform);
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y0;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    pVerts[2].m_x = x0;
    pVerts[2].m_y = y1;
    pVerts[2].m_z = 0.0f;
    pVerts[2].m_color = color;
    pVerts[3].m_x = x1;
    pVerts[3].m_y = y1;
    pVerts[3].m_z = 0.0f;
    pVerts[3].m_color = color;
    sub_0ba49f0(pWin, 6, 4, baseVertex);
}

// @func 0x00ac5250
// Filled pentagon: rectangle (x0, y0)-(x1, y1) with a tip at ((x0 + x1) / 2, yTip), drawn as
// a 3-triangle fan through an index list.
void sub_0ac5250(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                 float yTip)
{
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 5);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    sub_0ba4a30(pWin, 0x39, 0);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    void* pCb = sub_0ba4d80(pCtx, &xform);
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y0;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    pVerts[2].m_x = x1;
    pVerts[2].m_y = y1;
    pVerts[2].m_z = 0.0f;
    pVerts[2].m_color = color;
    pVerts[3].m_x = (x0 + x1) * 0.5f;
    pVerts[3].m_y = yTip;
    pVerts[3].m_z = 0.0f;
    pVerts[3].m_color = color;
    pVerts[4].m_x = x0;
    pVerts[4].m_y = y1;
    pVerts[4].m_z = 0.0f;
    pVerts[4].m_color = color;
    uint16_t* pIdx = NULL;
    uint32_t numIdx = 0;
    const uint32_t firstIndex = sub_0ba4a80(pWin, 9, &numIdx, &pIdx, 0x39);
    if (numIdx == 9) {
        pIdx[0] = 0;
        pIdx[1] = 1;
        pIdx[2] = 2;
        pIdx[3] = 0;
        pIdx[4] = 2;
        pIdx[5] = 3;
        pIdx[6] = 0;
        pIdx[7] = 3;
        pIdx[8] = 4;
    }
    sub_0ba49b0(pWin, 5, 9, firstIndex, baseVertex);
}

// @func 0x00ac5440
// Filled quad through four points, triangle strip.  The second vertex takes y0, not y1:
// the y1 argument is never read (kept from the image; likely an original bug).
void sub_0ac5440(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                 float x2, float y2, float x3, float y3)
{
    (void)y1;
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 4);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    sub_0ba4d80(pCtx, &xform);
    // The buffer bound is g_1a7c208.m_70, not the value sub_0ba4d80 returned (as in the image).
    void* pCb = g_1a7c208.m_70;
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y0;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    pVerts[2].m_x = x2;
    pVerts[2].m_y = y2;
    pVerts[2].m_z = 0.0f;
    pVerts[2].m_color = color;
    pVerts[3].m_x = x3;
    pVerts[3].m_y = y3;
    pVerts[3].m_z = 0.0f;
    pVerts[3].m_color = color;
    sub_0ba49f0(pWin, 6, 4, baseVertex);
}

// @func 0x00ac55d0
// Rectangle outline (x0, y0)-(x1, y1): indices 0 1 2 3 0.
void sub_0ac55d0(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1)
{
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 4);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    sub_0ba4a30(pWin, 0x39, 0);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    void* pCb = sub_0ba4d80(pCtx, &xform);
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y0;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    pVerts[2].m_x = x1;
    pVerts[2].m_y = y1;
    pVerts[2].m_z = 0.0f;
    pVerts[2].m_color = color;
    pVerts[3].m_x = x0;
    pVerts[3].m_y = y1;
    pVerts[3].m_z = 0.0f;
    pVerts[3].m_color = color;
    uint16_t* pIdx = NULL;
    uint32_t numIdx = 0;
    const uint32_t firstIndex = sub_0ba4a80(pWin, 5, &numIdx, &pIdx, 0x39);
    if (numIdx == 5) {
        pIdx[0] = 0;
        pIdx[1] = 1;
        pIdx[2] = 2;
        pIdx[3] = 3;
        pIdx[4] = 0;
    }
    sub_0ba49b0(pWin, 1, 1, firstIndex, baseVertex);
    sub_0ba49b0(pWin, 3, 5, firstIndex, baseVertex);
}

// @func 0x00ac57c0
// Pentagon outline (same points as sub_0ac5250): indices 0 1 2 3 4 0.
void sub_0ac57c0(Unk_WindowContext* pWin, uint32_t color, float x0, float y0, float x1, float y1,
                 float yTip)
{
    sub_0ba4920(pWin, 1);
    sub_0ba4980(pWin, sub_0bb8ef0(&g_1a7c208, 5));
    Unk_WindowVertex* pVerts = NULL;
    const uint32_t baseVertex = sub_0ac4f80(pWin, (void**)&pVerts, 5);
    sub_0b2f490(pWin->m_08, g_179fb98.m_1d0[2], 0, pWin->m_10->m_08, 0x10, 0, 0, 0xffffffff);
    sub_0ba4a30(pWin, 0x39, 0);
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f xform = UNKWIN_SCREEN_XFORM;
    void* pCb = sub_0ba4d80(pCtx, &xform);
    SetVsConstantBuffers(pCtx, 0, 1, &pCb);
    pVerts[0].m_x = x0;
    pVerts[0].m_y = y0;
    pVerts[0].m_z = 0.0f;
    pVerts[0].m_color = color;
    pVerts[1].m_x = x1;
    pVerts[1].m_y = y0;
    pVerts[1].m_z = 0.0f;
    pVerts[1].m_color = color;
    pVerts[2].m_x = x1;
    pVerts[2].m_y = y1;
    pVerts[2].m_z = 0.0f;
    pVerts[2].m_color = color;
    pVerts[3].m_x = (x0 + x1) * 0.5f;
    pVerts[3].m_y = yTip;
    pVerts[3].m_z = 0.0f;
    pVerts[3].m_color = color;
    pVerts[4].m_x = x0;
    pVerts[4].m_y = y1;
    pVerts[4].m_z = 0.0f;
    pVerts[4].m_color = color;
    uint16_t* pIdx = NULL;
    uint32_t numIdx = 0;
    const uint32_t firstIndex = sub_0ba4a80(pWin, 6, &numIdx, &pIdx, 0x39);
    if (numIdx == 6) {
        pIdx[0] = 0;
        pIdx[1] = 1;
        pIdx[2] = 2;
        pIdx[3] = 3;
        pIdx[4] = 4;
        pIdx[5] = 0;
    }
    sub_0ba49b0(pWin, 1, 1, firstIndex, baseVertex);
    sub_0ba49b0(pWin, 3, 6, firstIndex, baseVertex);
}
