// shared/src/ndlib/render/util/glyph.cpp (TU 1356, 0xba7d10..0xba84d6, 8 functions).
// Reconstruction by opus55-speech-1.  Path and the names FillVerts / Draw from the assert
// strings; the dynamic-stream accessors (IsMapped, SetPointer) are inlined from
// ndlib/render/post/dynamic-stream-mgr.h (assert strings and their field names).
//
// A glyph batch (0x10 bytes [V]): a capacity in glyphs, the number filled and the number
// already drawn, and the slot of the index stream it fills.  Each glyph is a quad of four
// 0x24-byte vertices and six 16-bit indices, appended to the frame's dynamic vertex and
// index streams.
//
// The class and stream type names are INFERRED; field names quoted in the assert strings
// (m_pBufferStart, m_pCurrent, m_bufferSize) are string-evidence.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"

#define GLYPH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/util/glyph.cpp"
#define DYNAMIC_STREAM_MGR_H ".\\ndlib/render/post/dynamic-stream-mgr.h"

// @func 0x00ba7d10 sym=_ZL11sub_0ba7d10PcmPKcz
// @func 0x00ba7dd0 sym=_ZL11sub_0ba7dd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba7d10, sub_0ba7dd0)

// One mapped dynamic stream (dynamic-stream-mgr.h).
struct Unk_DynamicStream
{
    uint64_t field_00;
    uint64_t m_gpuAddr;        // +0x08 [V] passed to the draw call [I]
    char*    m_pBufferStart;   // +0x10 [V]
    char*    m_pCurrent;       // +0x18 [V]
    uint32_t m_bufferSize;     // +0x20 [V]

    bool IsMapped() const { return m_pBufferStart != NULL && m_pCurrent != NULL; }

    // True when the stream can grow to pEnd.  INFERRED helper.
    bool Fits(const void* pEnd) const
    {
        return (const char*)pEnd - m_pBufferStart < (int64_t)m_bufferSize;
    }

    void SetPointer(void* p)
    {
        RECON_ASSERT(m_pBufferStart != NULL && m_pCurrent != NULL,
                     "m_pBufferStart != NULL && m_pCurrent != NULL", DYNAMIC_STREAM_MGR_H,
                     "SetPointer", 0x92);
        m_pCurrent = (char*)p;
        RECON_ASSERT(m_pCurrent - m_pBufferStart <= m_bufferSize,
                     "m_pCurrent - m_pBufferStart <= m_bufferSize", DYNAMIC_STREAM_MGR_H,
                     "SetPointer", 0x94);
    }
};

// Per-frame render context: the vertex stream at +0x20, index streams from +0x28.
struct Unk_GlyphRenderCtx
{
    uint8_t            pad_00[0x20];
    Unk_DynamicStream* m_pVertexStream;     // +0x20 [V]
    Unk_DynamicStream* m_pIndexStreams[1];  // +0x28 [V] indexed by the batch's slot
};

struct Unk_GlyphVertex
{
    uint32_t m_data[9];   // 0x24 bytes [V]; contents not touched here
};

struct Unk_GlyphQuad
{
    Unk_GlyphVertex m_verts[4];
};

// Screen scale for glyph rendering (reference resolution 1280x720).
struct Unk_GlyphScreenScale
{
    float m_refWidth;    // +0x00 [V] 1280
    float m_refHeight;   // +0x04 [V] 720
    float m_scaleX;      // +0x08 [V]
    float m_scaleY;      // +0x0c [V]
    float m_invTexW;     // +0x10 [V]
    float m_invTexH;     // +0x14 [V]
};

struct Unk_GlyphTexture
{
    uint8_t  pad_00[0x26];
    uint16_t m_width;    // +0x26 [V]
    uint16_t m_height;   // +0x28 [V]
};

class Unk_GlyphBatch
{
public:
    void     Init(uint32_t maxGlyphs, uint32_t indexSlot);
    uint64_t GetBufferSize() const;
    void     FillVerts(Unk_GlyphRenderCtx* pCtx, const Unk_GlyphQuad* pQuad);
    void     Draw(Unk_GlyphRenderCtx* pCtx, void** pCmdList);

    uint32_t m_maxGlyphs;   // +0x00 [V]
    uint32_t m_count;       // +0x04 [V]
    uint32_t m_drawn;       // +0x08 [V]
    uint32_t m_indexSlot;   // +0x0c [V]
};

extern uint8_t g_1a7b858[];   // draw helper object passed to sub_0ba0d80 [I]
void sub_0ba0d80(void* pThis, Unk_GlyphRenderCtx* pCtx, void** pCmdList, uint64_t vertexAddr,
                 uint64_t indexAddr, uint32_t stride, uint32_t firstIndex, uint32_t baseVertex,
                 uint32_t indexCount);   // TU 1347: indexed draw [I]

// @func 0x00ba7ef0
// Fill the screen scale for a w x h target and a glyph texture.
void sub_0ba7ef0(Unk_GlyphScreenScale* pOut, const Unk_GlyphTexture* pTex, float w, float h,
                 float aspect)
{
    pOut->m_scaleX    = 2.0f * (w / 1280.0f) / w;
    pOut->m_scaleY    = 2.0f * (h / 720.0f * aspect) / h;
    pOut->m_refWidth  = 1280.0f;
    pOut->m_refHeight = 720.0f;
    pOut->m_invTexW   = 1.0f / pTex->m_width;
    pOut->m_invTexH   = 1.0f / pTex->m_height;
}

// @func 0x00ba7f60
// The scale part only.  Callers PrepareNewRenderFrame, sub_09b2970.
void sub_0ba7f60(Unk_GlyphScreenScale* pOut, float w, float h, float aspect)
{
    // Q14: both scales are computed before either store, as the image does.
    const float scaleX = 2.0f * (w / 1280.0f) / w;
    const float scaleY = 2.0f * (h / 720.0f * aspect) / h;
    pOut->m_scaleX = scaleX;
    pOut->m_scaleY = scaleY;
}

// @func 0x00ba7f90
void Unk_GlyphBatch::Init(uint32_t maxGlyphs, uint32_t indexSlot)
{
    m_maxGlyphs = maxGlyphs;
    m_count     = 0;
    m_drawn     = 0;
    m_indexSlot = indexSlot;
}

// @func 0x00ba7fb0
// Bytes to reserve for the batch, rounded up to 64.
uint64_t Unk_GlyphBatch::GetBufferSize() const
{
    return ((uint64_t)m_maxGlyphs * 0x120 + 0x3f) & ~(uint64_t)0x3f;
}

// @func 0x00ba7fd0
// FillVerts (string-evidence): append one quad (4 vertices, 6 indices) when both streams
// are mapped, the batch has room and both streams can take it.
void Unk_GlyphBatch::FillVerts(Unk_GlyphRenderCtx* pCtx, const Unk_GlyphQuad* pQuad)
{
    Unk_DynamicStream* pVertexStream = pCtx->m_pVertexStream;
    Unk_DynamicStream* pIndexStream  = pCtx->m_pIndexStreams[m_indexSlot];
    RECON_ASSERT(pVertexStream && pVertexStream->IsMapped(),
                 "pVertexStream && pVertexStream->IsMapped()", GLYPH_FILE, "FillVerts", 0x60);
    RECON_ASSERT(pIndexStream && pIndexStream->IsMapped(),
                 "pIndexStream && pIndexStream->IsMapped()", GLYPH_FILE, "FillVerts", 0x61);

    if (!(pVertexStream && pVertexStream->IsMapped() && pIndexStream && pIndexStream->IsMapped()))
        return;
    if (m_count >= m_maxGlyphs)
        return;

    Unk_GlyphVertex* pVerts   = (Unk_GlyphVertex*)pVertexStream->m_pCurrent;
    uint16_t*        pIndices = (uint16_t*)pIndexStream->m_pCurrent;
    if (!pVertexStream->Fits(pVerts + 4) || !pIndexStream->Fits(pIndices + 6))
        return;

    uint16_t base = (uint16_t)(((char*)pVerts - pVertexStream->m_pBufferStart) /
                               (int64_t)sizeof(Unk_GlyphVertex));
    pIndices[0] = base;
    pIndices[1] = base + 1;
    pIndices[2] = base + 2;
    pIndices[3] = base;
    pIndices[4] = base + 2;
    pIndices[5] = base + 3;
    *(Unk_GlyphQuad*)pVerts = *pQuad;

    pVertexStream->SetPointer(pVerts + 4);
    pIndexStream->SetPointer(pIndices + 6);
    m_count++;
}

// @func 0x00ba83a0
// Draw (string-evidence): issue the glyphs filled since the last draw.  A null command
// list resets the batch.
void Unk_GlyphBatch::Draw(Unk_GlyphRenderCtx* pCtx, void** pCmdList)
{
    if (*pCmdList == NULL) {
        m_count = 0;
        m_drawn = 0;
        return;
    }
    if (m_count <= m_drawn)
        return;
    uint32_t newGlyphs = m_count - m_drawn;

    Unk_DynamicStream* pVertexStream = pCtx->m_pVertexStream;
    Unk_DynamicStream* pIndexStream  = pCtx->m_pIndexStreams[m_indexSlot];
    RECON_ASSERT(pVertexStream && pVertexStream->IsMapped(),
                 "pVertexStream && pVertexStream->IsMapped()", GLYPH_FILE, "Draw", 0x91);
    RECON_ASSERT(pIndexStream && pIndexStream->IsMapped(),
                 "pIndexStream && pIndexStream->IsMapped()", GLYPH_FILE, "Draw", 0x92);

    sub_0ba0d80(g_1a7b858, pCtx, pCmdList, pVertexStream->m_gpuAddr, pIndexStream->m_gpuAddr,
                sizeof(Unk_GlyphVertex), m_drawn * 6, 0, newGlyphs * 6);
    m_drawn = m_count;
}
