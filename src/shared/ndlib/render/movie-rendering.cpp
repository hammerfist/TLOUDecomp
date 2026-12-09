// shared/src/ndlib/render/movie-rendering.cpp (TU 1255, 0xac4190..0xac4701, 7 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Render (0xac4390) draws the current movie frame: it asks the game interface object
// (g_1520720, slot 6) for the decoded frame, binds its two planes as textures and runs a
// compute pass over the screen; without a frame it clears with a constant colour.
// Graphics callees are other TUs and keep placeholder names; roles are INFERRED.
//
// Names with image evidence: Render (assert function name), movieFrameBuffer,
// m_frameBuffer (assert text).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-io.h"   // g_1520720, g_179f820

#define MOVIE_RENDERING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/movie-rendering.cpp"

// @func 0x00ac4190 sym=_ZL11sub_0ac4190PcmPKcz
// @func 0x00ac4250 sym=_ZL11sub_0ac4250PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ac4190, sub_0ac4250)

// Decoded movie frame, filled by g_1520720 slot 6. [V]
struct Unk_MovieFrameBuffer
{
    Unk_MovieFrameBuffer() : m_frameBuffer(NULL), m_height(0), m_0c(0), m_pitch(0) {}
    uint8_t* m_frameBuffer;   // +0x00 luma plane, then chroma at m_pitch * m_height
    uint32_t m_height;        // +0x08 [I]
    uint32_t m_0c;
    uint32_t m_pitch;         // +0x10 [I]
};

struct Unk_GfxContext;
struct Unk_GfxTexture
{
    uint8_t pad_00[0x18];
    void*   m_pView;          // +0x18 [I]
};

// Render globals (g_1a75f30, other TU). [V offsets]
struct Unk_1a75f30
{
    uint8_t         pad_000[0x440];
    void*           m_440;    // compute shader [I]
    uint8_t         pad_448[0x120];
    void*           m_568;    // constant allocator [I]
    uint8_t         pad_570[0x240];
    Unk_GfxTexture* m_7b0;    // large-movie luma / chroma textures [I]
    Unk_GfxTexture* m_7b8;
    Unk_GfxTexture* m_7c0;    // small-movie luma / chroma textures [I]
    Unk_GfxTexture* m_7c8;
};
extern Unk_1a75f30 g_1a75f30;

struct Unk_179fb98
{
    uint8_t pad_000[0x10];
    __m128  m_10;             // two sampler pointers [I]
    uint8_t pad_020[0xe8];
    void*   m_108;
    uint8_t pad_110[0x58];
    void*   m_168;
    uint8_t pad_170[0x30];
    void*   m_1a0;
};
extern Unk_179fb98 g_179fb98;

struct Unk_17a1290
{
    uint8_t pad_000[0x978];
    void*   m_978;            // output UAV [I]
};
extern Unk_17a1290 g_17a1290;
extern uint8_t g_1a79368[];   // full-screen quad helper [I]

uint8_t* sub_09b1f00(void);
void  sub_0abd6e0(Unk_17a1290* p, Unk_GfxContext* pCtx, uint32_t a, void* b, void* c, void* d);
void  sub_0b30860(Unk_GfxContext* pCtx);
void  sub_0b30870(Unk_GfxContext* pCtx);
void  sub_0b85340(Unk_GfxTexture* pTex, void* pData);
void  sub_0b32210(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppViews);
void  sub_0b32030(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, const void* pSamplers);
void  sub_0b32230(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppUavs);
void  sub_0b327b0(Unk_GfxContext* pCtx, void* pShader);
void  sub_0b30340(Unk_GfxContext* pCtx, uint32_t x, uint32_t y, uint32_t z, void** ppOut);
void  sub_0b30710(Unk_GfxContext* pCtx, void* p);
void* sub_0b436b0(void** pAlloc, uint32_t size, void** ppGpu);
void  sub_0b437d0(void** pAlloc, Unk_GfxContext* pCtx, void* p, uint32_t size);
void  SetPsConstantBuffers(Unk_GfxContext* pCtx, uint32_t slot, uint32_t count, void* const* ppBuffers);
void  sub_0b4b920(Unk_GfxContext* pCtx, void* p, uint32_t a);
void  sub_0b4b980(Unk_GfxContext* pCtx, void* p);
void  sub_0b4b840(Unk_GfxContext* pCtx, void* p, uint32_t a, uint32_t b, uint32_t c);
void  sub_0b90ea0(void* pQuad, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, uint32_t c,
                  float x0, float y0, float x1, float y1);

// Owner of Render (this is unused; placeholder class).
class Unk_MovieRenderer
{
public:
    void Render(Unk_GfxContext* pCtx);
};

// @func 0x00ac4370
void sub_0ac4370()
{
}

// @func 0x00ac4380
void sub_0ac4380()
{
}

// @func 0x00ac4390
// Name: Render [string-evidence: assert function name, expressions
// '!movieFrameBuffer.m_frameBuffer' (0x30, message "we don't need a buffer") and
// 'movieFrameBuffer.m_frameBuffer != NULL' (0x44)].  Caller sub_0a95470.
void Unk_MovieRenderer::Render(Unk_GfxContext* pCtx)
{
    Unk_MovieFrameBuffer movieFrameBuffer;
    int status = 0;
    if (g_1520720->vtbl->slot_30(g_1520720, &movieFrameBuffer, &status) != 0)
        return;
    sub_09b1f00();
    sub_0abd6e0(&g_17a1290, pCtx, 0x54, NULL, NULL, NULL);
    if (status >= 0) {
        RECON_ASSERT(movieFrameBuffer.m_frameBuffer != NULL, "movieFrameBuffer.m_frameBuffer != NULL",
                     MOVIE_RENDERING_FILE, "Render", 0x44);
        uint32_t height = movieFrameBuffer.m_height;
        sub_0b30860(pCtx);
        uint32_t pitch = movieFrameBuffer.m_pitch;
        Unk_GfxTexture** ppLuma;
        Unk_GfxTexture** ppChroma;
        if (height > 0x500) {
            pitch = (pitch + 0x3f) & ~0x3fu;
            sub_0b85340(g_1a75f30.m_7b0, movieFrameBuffer.m_frameBuffer);
            ppLuma = &g_1a75f30.m_7b0;
            ppChroma = &g_1a75f30.m_7b8;
        } else {
            sub_0b85340(g_1a75f30.m_7c0, movieFrameBuffer.m_frameBuffer);
            ppLuma = &g_1a75f30.m_7c0;
            ppChroma = &g_1a75f30.m_7c8;
        }
        sub_0b85340(*ppChroma, movieFrameBuffer.m_frameBuffer + pitch * height);
        void* views[2] = { (*ppLuma)->m_pView, (*ppChroma)->m_pView };
        sub_0b32210(pCtx, 0, 2, views);
        __m128 samplers = g_179fb98.m_10;
        sub_0b32030(pCtx, 0, 2, &samplers);
        void* uav = g_17a1290.m_978;
        sub_0b32230(pCtx, 0, 1, &uav);
        sub_0b327b0(pCtx, g_1a75f30.m_440);
        void* pOut = NULL;
        sub_0b30340(pCtx, g_179f820.field_08 >> 5, g_179f820.field_0c >> 1, 1, &pOut);
        sub_0b30710(pCtx, pOut);
        sub_0b30870(pCtx);
        return;
    }
    RECON_ASSERTF(!movieFrameBuffer.m_frameBuffer, "!movieFrameBuffer.m_frameBuffer", MOVIE_RENDERING_FILE,
                  "Render", 0x30, "we don't need a buffer");
    void* pGpu = NULL;
    void* pAlloc = g_1a75f30.m_568;
    __m128* pColor = (__m128*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    _mm_storeu_ps((float*)pColor, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    sub_0b437d0(&pAlloc, pCtx, pColor, 0x10);
    void* cb = pGpu;
    SetPsConstantBuffers(pCtx, 2, 1, &cb);
    sub_0b4b920(pCtx, g_179fb98.m_1a0, 0);
    sub_0b4b980(pCtx, g_179fb98.m_108);
    sub_0b4b840(pCtx, g_179fb98.m_168, 0, 0, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0x10, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00ac46f0
void sub_0ac46f0()
{
}

// @func 0x00ac4700
void sub_0ac4700()
{
}
