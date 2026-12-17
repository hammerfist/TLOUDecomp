// Reconstruction of TU 1351 (0xba46a0..0xba5315, 18 functions): window-context drawing helpers
// and small constant-buffer builders.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no .cpp path string; its only path string is the inlined header
// .\ndlib/render/post/dynamic-stream-mgr.h (sub_0ba4a80's asserts).  It follows TU 1350
// (screen-shot.cpp); db/curated/tu_modules.csv gives ndlib/render/util (neighbour
// interpolation, medium).  The file name stays tu_1351.cpp (src/unsorted/AGENTS.md).
//
// What the code does [V]:
//   * g_1a7bb90 is a table of five render-state sets {rasterizer, blend, depth-stencil}, zeroed
//     by the static initialiser 0xba52f0 and filled from g_179fb98 by sub_0ba4880.
//     sub_0ba4920 binds one set on a window context's device context.
//   * sub_0ba4980 / sub_0ba49b0 / sub_0ba49f0 / sub_0ba4a30 / sub_0ba4a50 bind a shader pair,
//     draw (indexed or not) and bind the index stream of a window context (window-context.cpp
//     and others are the callers).
//   * sub_0ba4a80 allocates indices from the window context's index stream (+0x18), 16-bit
//     when the format is 0x39, else 32-bit.
//   * sub_0ba4cf0 / sub_0ba4d80 / sub_0ba4df0 / sub_0ba4eb0 / sub_0ba4f20 / sub_0ba5000 /
//     sub_0ba50d0 fill a constant buffer from one of the allocators g_1a7c208 holds at +0x60,
//     +0x70, +0x78, +0x80 and +0x88, and return its GPU address.  The +0x88 buffers are nine
//     vectors; sub_0ba50d0 fills them with the standard order-2 spherical-harmonic basis
//     constants (0.282095, 0.488603, 1.092548, 0.315392, 0.546274 [V rodata 0x11865f8..]).
//     Their callers' roles are INFERRED; render.h says "debug sphere" for 0xba4f20 / 0xba5000.
//
// Functions with no caller in the image: 0xba4a50, 0xba4df0 and 0xba50d0 (0xba46a0 and
// 0xba4760 are the per-TU ndlib helper pair, code hashes 067a7c8b... and 0f68aaf4...).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"      // sub_0b436b0, sub_0b437d0

// @func 0x00ba46a0 sym=_ZL11sub_0ba46a0PcmPKcz
// @func 0x00ba4760 sym=_ZL11sub_0ba4760PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba46a0, sub_0ba4760)

// One render-state set [V 0xba4920]: +0x00 goes to sub_0b4b980, +0x08 to sub_0b4b840 (blend
// state, render.h), +0x10 to sub_0b4b920.  The +0x00 entries are g_179fb98.m_108 (rasterizer
// copies) and the +0x10 entries g_179fb98.m_1a0 (depth-stencil states) [V 0xba4880].
struct Unk_Tu1351StateSet
{
    void* m_00;     // rasterizer state
    void* m_08;     // blend state
    void* m_10;     // depth-stencil state
};

static Unk_Tu1351StateSet g_1a7bb90[5];
static_assert(sizeof(g_1a7bb90) == 0x78, "five render-state sets");

// @func 0x00ba52f0 sym=_ZL11sub_0ba52f0v
// Startup entry 0x1555540 clears the table with four overlapping 32-byte
// stores. Keep it explicit so Clang does not fold the constructor into .bss.
static void __attribute__((constructor, used)) sub_0ba52f0()
{
    __builtin_memset(g_1a7bb90, 0, sizeof(g_1a7bb90));
    // A compiler-only fence keeps the startup slot as well as the function.
    __atomic_signal_fence(__ATOMIC_RELEASE);
}

static const char s_streamFile[] = ".\\ndlib/render/post/dynamic-stream-mgr.h";

// Inline accessors of ndlib/render/post/dynamic-stream-mgr.h [N assert texts and functions].
static inline uint8_t* T1351_GetPointerAligned(Unk_DynamicStream* s, uint64_t align)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "GetPointerAligned", 0x71);
    uint64_t used = (uint64_t)(s->m_pCurrent - s->m_pBufferStart) + (align - 1);
    return s->m_pBufferStart + (used - (used & (align - 1)));
}
static inline void T1351_SetPointer(Unk_DynamicStream* s, uint8_t* p)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile, "SetPointer", 0x92);
    s->m_pCurrent = p;
    RECON_ASSERT(s->m_pCurrent - s->m_pBufferStart <= (int64_t)s->m_bufferSize,
                 "m_pCurrent - m_pBufferStart <= m_bufferSize", s_streamFile, "SetPointer", 0x94);
}
static inline int64_t T1351_GetIndexByPointerAndAlignedSize(Unk_DynamicStream* s, const void* p,
                                                            int64_t size)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL,
                 "m_pBufferStart != NULL && m_pCurrent != NULL", s_streamFile,
                 "GetIndexByPointerAndAlignedSize", 0x99);
    return ((const uint8_t*)p - s->m_pBufferStart) / size;
}

// @func 0x00ba4880
// Fills the five render-state sets from g_179fb98 [V]: every set takes rasterizer m_108[0];
// blends m_130[7], m_130[0], m_130[7], m_130[7], m_130[0]; depth-stencil states m_1a0[0],
// m_1a0[0], m_1a0[2], m_1a0[3], m_1a0[2].
void sub_0ba4880(void)
{
    g_1a7bb90[0].m_00 = g_179fb98.m_108[0];
    g_1a7bb90[0].m_08 = g_179fb98.m_130[7];
    g_1a7bb90[0].m_10 = g_179fb98.m_1a0[0];

    g_1a7bb90[1].m_00 = g_179fb98.m_108[0];
    g_1a7bb90[1].m_08 = g_179fb98.m_130[0];
    g_1a7bb90[1].m_10 = g_179fb98.m_1a0[0];

    g_1a7bb90[2].m_00 = g_179fb98.m_108[0];
    g_1a7bb90[2].m_08 = g_179fb98.m_130[7];
    g_1a7bb90[2].m_10 = g_179fb98.m_1a0[2];

    g_1a7bb90[3].m_00 = g_179fb98.m_108[0];
    g_1a7bb90[3].m_08 = g_179fb98.m_130[7];
    g_1a7bb90[3].m_10 = g_179fb98.m_1a0[3];

    g_1a7bb90[4].m_00 = g_179fb98.m_108[0];
    g_1a7bb90[4].m_08 = g_179fb98.m_130[0];
    g_1a7bb90[4].m_10 = g_179fb98.m_1a0[2];
}

// @func 0x00ba4920
void sub_0ba4920(Unk_WindowContext* pWin, uint32_t mode)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    const Unk_Tu1351StateSet& set = g_1a7bb90[mode];
    sub_0b4b920(pCtx, set.m_10, 0);
    sub_0b4b980(pCtx, set.m_00);
    sub_0b4b840(pCtx, set.m_08, NULL, NULL, 0xff);
}

// @func 0x00ba4980
// pShaders: {vertex shader, pixel shader} [V].
void sub_0ba4980(Unk_WindowContext* pWin, void* pShaders)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    void* const* pPair = (void* const*)pShaders;
    sub_0b4c540(pCtx, pPair[0]);
    sub_0b4c580(pCtx, pPair[1]);
}

// @func 0x00ba49b0
void sub_0ba49b0(Unk_WindowContext* pWin, uint32_t prim, uint32_t count, uint32_t firstIndex,
                 uint32_t baseVertex)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    sub_0b2f710(pCtx, prim);
    sub_0b301c0(pCtx, count, firstIndex, baseVertex);
}

// @func 0x00ba49f0
void sub_0ba49f0(Unk_WindowContext* pWin, uint32_t prim, uint32_t count, uint32_t first)
{
    Unk_GfxContext* pCtx = pWin->m_08;
    sub_0b2f710(pCtx, prim);
    sub_0b302f0(pCtx, count, first);
}

// @func 0x00ba4a30
// Binds the index stream's buffer: a = format, b = offset (sub_0b2f670) [I].
void sub_0ba4a30(Unk_WindowContext* pWin, uint32_t a, uint32_t b)
{
    sub_0b2f670(pWin->m_08, pWin->m_18->m_08, a, b);
}

// The record sub_0ba4a50 reads [V]; no caller, so its type is UNRESOLVED.
struct Unk_Tu1351IndexRec
{
    uint8_t  pad_00[0x84];
    uint32_t m_84;      // +0x84 offset argument of sub_0b2f670
    uint8_t  pad_88[4];
    uint32_t m_8c;      // +0x8c format argument of sub_0b2f670
};

// @func 0x00ba4a50
void sub_0ba4a50(Unk_WindowContext* pWin, const Unk_Tu1351IndexRec* pRec)
{
    sub_0b2f670(pWin->m_08, pWin->m_18->m_08, pRec->m_8c, pRec->m_84);
}

// @func 0x00ba4a80
// Allocates up to `count` indices of format `fmt` (0x39: 16-bit, otherwise 32-bit) from the
// index stream.  *ppOut gets the 4-aligned write pointer and *pOutCount the number that fits;
// returns the first index.  When nothing fits beyond the buffer the pointer is cleared and 0
// returned, but *pOutCount keeps the count already stored (as in the image).
uint32_t sub_0ba4a80(Unk_WindowContext* pWin, uint32_t count, uint32_t* pOutCount,
                     uint16_t** ppOut, uint32_t fmt)
{
    Unk_DynamicStream* pStream = pWin->m_18;
    const uint32_t indexSize = (fmt != 0x39) ? 4 : 2;

    *ppOut = (uint16_t*)T1351_GetPointerAligned(pStream, 4);

    const int64_t used = T1351_GetPointerAligned(pStream, 4) - pStream->m_pBufferStart;
    uint32_t avail = ((int64_t)pStream->m_bufferSize > used) ? pStream->m_bufferSize - (uint32_t)used : 0;
    uint32_t num = avail >> ((fmt != 0x39) ? 2 : 1);
    if (num >= count)
        num = count;
    *pOutCount = num;

    if (num != 0)
    {
        uint8_t* pEnd = (uint8_t*)*ppOut + num * indexSize;
        if (pStream->m_pBufferStart == NULL || pStream->m_pCurrent == NULL ||
            pEnd - pStream->m_pBufferStart >= (int64_t)pStream->m_bufferSize)
        {
            *ppOut = NULL;
            return 0;
        }
        T1351_SetPointer(pStream, pEnd);
    }
    return (uint32_t)T1351_GetIndexByPointerAndAlignedSize(pStream, *ppOut, indexSize);
}

// Allocator slot of g_1a7c208 at byte offset `off` [V]: render.h's Unk_1a7c208 lays out only
// +0x58 and +0x70.
static inline void* T1351_Allocator(uint32_t off)
{
    return *(void* const*)((const uint8_t*)&g_1a7c208 + off);
}

// @func 0x00ba4cf0
// 0x40 bytes: the matrix (allocator +0x60).
void* sub_0ba4cf0(Unk_GfxContext* pCtx, const Unk_Mat44* pMat)
{
    // Q14: Declare the zeroed local first to match register allocation.
    void* pGpu = NULL;
    void* pAlloc = T1351_Allocator(0x60);
    float* p = (float*)sub_0b436b0(&pAlloc, 0x40, &pGpu);
    const float* pSrc = (const float*)pMat;
    for (int i = 0; i < 4; ++i)
        _mm_storeu_ps(p + i * 4, _mm_loadu_ps(pSrc + i * 4));
    sub_0b437d0(&pAlloc, pCtx, p, 0x40);
    return pGpu;
}

// @func 0x00ba4d80
// One vector (allocator +0x70).
void* sub_0ba4d80(Unk_GfxContext* pCtx, const Unk_Vec4f* pData)
{
    // Q14: Declare the zeroed local first to match register allocation.
    void* pGpu = NULL;
    void* pAlloc = T1351_Allocator(0x70);
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    UnkR_Store(*p, UnkR_Load(*pData));
    sub_0b437d0(&pAlloc, pCtx, p, 0x10);
    return pGpu;
}

// @func 0x00ba4df0
// Screen transform for a width x height target (allocator +0x78): (2/w, -2/h, -1, 1), then the
// constant rows (2, -2, -1, 1) and (1, 1, 0, 0) [V rodata 0x1186610, 0x1186620].  Roles of the
// rows INFERRED; no caller.
void* sub_0ba4df0(Unk_GfxContext* pCtx, float width, float height)
{
    void* pAlloc = T1351_Allocator(0x78);
    void* pGpu = NULL;
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x30, &pGpu);
    p[0].m[0] = 2.0f / width;
    p[0].m[1] = -2.0f / height;
    p[0].m[2] = -1.0f;
    p[0].m[3] = 1.0f;
    UnkR_Store(p[1], _mm_setr_ps(2.0f, -2.0f, -1.0f, 1.0f));
    UnkR_Store(p[2], _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f));
    sub_0b437d0(&pAlloc, pCtx, p, 0x30);
    return pGpu;
}

// @func 0x00ba4eb0
// One vector (allocator +0x80).
void* sub_0ba4eb0(Unk_GfxContext* pCtx, const Unk_Vec4f* pData)
{
    // Q14: Declare the zeroed local first to match register allocation.
    void* pGpu = NULL;
    void* pAlloc = T1351_Allocator(0x80);
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    UnkR_Store(*p, UnkR_Load(*pData));
    sub_0b437d0(&pAlloc, pCtx, p, 0x10);
    return pGpu;
}

// Packed nine-vector record read by sub_0ba4f20 [V]: a float scale, then nine signed-byte
// triples in units of 1/127.  0x20 bytes (render.h).
struct Unk_Tu1351PackedVecs
{
    float  m_scale;         // +0x00
    int8_t m_v[9][3];       // +0x04
};

// @func 0x00ba4f20
// Nine vectors (allocator +0x88): (scale * b / 127) per component, w = 0, all times f.
void* sub_0ba4f20(Unk_GfxContext* pCtx, const void* pRec, float f)
{
    const Unk_Tu1351PackedVecs* pSrc = (const Unk_Tu1351PackedVecs*)pRec;
    // Q14: Declare the zeroed local first to match register allocation.
    void* pGpu = NULL;
    void* pAlloc = T1351_Allocator(0x88);
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x90, &pGpu);
    const __m128 vf = _mm_set1_ps(f);
    const float scale = pSrc->m_scale;
    for (int i = 0; i < 9; ++i)
    {
        const float x = scale * ((float)pSrc->m_v[i][0] / 127.0f);
        const float y = scale * ((float)pSrc->m_v[i][1] / 127.0f);
        const float z = scale * ((float)pSrc->m_v[i][2] / 127.0f);
        UnkR_Store(p[i], _mm_mul_ps(vf, _mm_setr_ps(x, y, z, 0.0f)));
    }
    sub_0b437d0(&pAlloc, pCtx, p, 0x90);
    return pGpu;
}

// @func 0x00ba5000
// Nine vectors copied as they are (allocator +0x88); the float argument is never read.
void* sub_0ba5000(Unk_GfxContext* pCtx, const void* pSrcData, float unused)
{
    (void)unused;
    const Unk_Vec4f* pSrc = (const Unk_Vec4f*)pSrcData;
    // Q14: Declare the zeroed local first to match register allocation.
    void* pGpu = NULL;
    void* pAlloc = T1351_Allocator(0x88);
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x90, &pGpu);
    for (int i = 0; i < 9; ++i)
        UnkR_Store(p[i], UnkR_Load(pSrc[i]));
    sub_0b437d0(&pAlloc, pCtx, p, 0x90);
    return pGpu;
}

// Input of sub_0ba50d0 [V]; field roles INFERRED (a colour projected onto the SH basis along a
// direction, plus a vector added to band 0).
struct Unk_Tu1351ShSource
{
    Unk_Vec4f m_color;      // +0x00 (x, y, z read)
    Unk_Vec4f m_dir;        // +0x10 (x, y, z read)
    Unk_Vec4f m_ambient;    // +0x20 added to coefficient 0
};

// @func 0x00ba50d0
// Nine vectors (allocator +0x88): coefficient i of the order-2 SH basis evaluated at m_dir
// (no sign flips on the band-1 terms) times m_color, w = 1; m_ambient is added to the first;
// every vector is then scaled by (f, f, f, 0), so w ends as 0.  No caller.
void* sub_0ba50d0(Unk_GfxContext* pCtx, const Unk_Tu1351ShSource* pSrc, float f)
{
    void* pAlloc = T1351_Allocator(0x88);
    void* pGpu = NULL;
    Unk_Vec4f* p = (Unk_Vec4f*)sub_0b436b0(&pAlloc, 0x90, &pGpu);

    const float x = pSrc->m_dir.m[0];
    const float y = pSrc->m_dir.m[1];
    const float z = pSrc->m_dir.m[2];
    const float xx = x * x;
    const float yy = y * y;

    float sh[9];
    sh[0] = 0.2820949852466583f;
    sh[1] = 0.48860299587249756f * y;
    sh[2] = 0.48860299587249756f * z;
    sh[3] = 0.48860299587249756f * x;
    sh[4] = (x * 1.0925480127334595f) * y;
    sh[5] = (y * 1.0925480127334595f) * z;
    sh[6] = (z * (z + z) - xx - yy) * 0.31539198756217957f;
    sh[7] = x * (z * 1.0925480127334595f);
    sh[8] = (xx - yy) * 0.5462740063667297f;

    for (int i = 0; i < 9; ++i)
    {
        const __m128 c = UnkR_Load(pSrc->m_color);
        const __m128 s = _mm_set1_ps(sh[i]);
        const __m128 vx = _mm_mul_ps(_mm_shuffle_ps(c, c, 0x00), s);
        const __m128 vy = _mm_mul_ps(_mm_shuffle_ps(c, c, 0x55), s);
        const __m128 vz = _mm_mul_ps(_mm_shuffle_ps(c, c, 0xaa), s);
        UnkR_Store(p[i], _mm_unpackhi_ps(_mm_unpackhi_ps(vx, vz),
                                         _mm_unpackhi_ps(vy, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f))));
    }

    const __m128 m = _mm_setr_ps(f, f, f, 0.0f);
    UnkR_Store(p[0], _mm_mul_ps(m, _mm_add_ps(UnkR_Load(p[0]), UnkR_Load(pSrc->m_ambient))));
    for (int i = 1; i < 9; ++i)
        UnkR_Store(p[i], _mm_mul_ps(m, UnkR_Load(p[i])));

    sub_0b437d0(&pAlloc, pCtx, p, 0x90);
    return pGpu;
}
