// projectile-rendering.cpp
//
// TU 673 (0x69f840..0x6a0244, 3 functions, all reconstructed).  Reconstruction by
// render-45; RenderGrenadeArc by render-86.
// Original path (assert file string of RenderGrenadeArc, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-rendering.cpp
//
// The grenade-arc renderer: a dynamic vertex buffer (0xc4 vertices of 0x24 bytes) created at
// start-up and drawn by RenderGrenadeArc.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"           // RECON_ASSERT
#include "unk/simd-vec.h"         // UnkV_* vector helpers
#include "unk/startup.h"          // sub_069f840 declaration
#include "unk/corelib-memory.h"   // Unk_AllocContext
#include "unk/render.h"           // sub_0b49220, Unk_GfxDevice, RenderGrenadeArc callees
#include "unk/ndlib-util.h"       // sub_09b1f00 (frame parameters)
#include "unk/ndlib-gui.h"        // g_1a74350
#include "unk/ndlib-fx.h"         // g_1a51360, sub_0b436b0, sub_0b437d0
#include "unk/process.h"          // U32, StringId32 (needed by game-player.h)
#include "unk/game-player.h"      // g_160f960

#define PROJECTILE_RENDERING_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-rendering.cpp"

// Vertex buffer of the arc (sub_069f840; cleared by the static initialiser).
static void* g_160fa00;
// g_1520400 (.data word copied to g_160f960 +0x88; it holds 0x110618c, a rodata address) is
// declared in unk/game-player.h as the default effect name (merge).

// @func 0x0069f840
// Creates the arc vertex buffer: 0xc4 vertices of 0x24 bytes, no initial data, context 0xf
// (common-game-init.cpp passes the device).
void sub_069f840(void* a0)
{
    Unk_AllocContext ctx = { 0xf };
    g_160fa00 = sub_0b49220((Unk_GfxDevice*)a0, &ctx, NULL, 0xc4, 0x24, 7, 0, 0);
}

// ---- render-86: RenderGrenadeArc ----
enum
{
    NUM_VERTEXT_ATTRIBUTES = 3,       // [N assert text (sic)], value [V 0x69f9c9]
    kArcNumSegments        = 49,      // [V 0x69fe83]
    kArcNumVertexes        = 0xc4,    // four per segment [V 0x6a01ab]
};

// Vertex of g_160fa00, 0x24 bytes.  Offsets and formats as in the input layout below.
struct Unk_ArcVertex
{
    float m_pos[3];     // +0x00 attribute semantic 0, format 6
    float m_uv[2];      // +0x0c semantic 1, format 0x10
    float m_color[4];   // +0x14 semantic 4, format 2
};
static_assert(sizeof(Unk_ArcVertex) == 0x24, "Unk_ArcVertex size");
static_assert(sizeof(Unk_ArcVertex) * kArcNumVertexes == 0x1b90, "arc vertex buffer size");

// Vertex-stream block of sub_0b6af60 (same layout as in lensflare.cpp and hud-quad.cpp)
// [V rsp+0xb8..+0xe8].
struct Unk_ArcStreams
{
    void*           m_layout;
    uint32_t        m_count;
    void* const*    m_ppBuffers;
    const uint32_t* m_pStrides;
    uint32_t        m_20;
    void*           m_28;
    uint32_t        m_30;   // vertex count here
};

// INFERRED helpers (inlined in the image).
static inline void ArcSetView(Unk_NgenCbView& view, const Unk_CBufferPool& pool)
{
    view.m_count = pool.m_count;
    view.m_pEntries = pool.m_pEntries;
    *(uint32_t*)view.pad_10 = pool.m_scope;
}
// Element for a shader attribute of the arc vertex.  Returns the size of the attribute.  Any other
// semantic gets size 0, format 0 and offset -1 [V tables 0x1106270, 0x1106290, 0x11062b0].
static inline uint32_t ArcSetElement(Unk_InputElementDesc& elem, const Unk_ShaderInputAttrib& attrib)
{
    uint32_t size, offset, format;
    switch (attrib.m_semantic)
    {
    case 0:  size = 0x0c; offset = offsetof(Unk_ArcVertex, m_pos);   format = 6;    break;
    case 1:  size = 0x08; offset = offsetof(Unk_ArcVertex, m_uv);    format = 0x10; break;
    case 4:  size = 0x10; offset = offsetof(Unk_ArcVertex, m_color); format = 2;    break;
    default: size = 0;    offset = 0xffffffffu;                      format = 0;    break;
    }
    elem.m_pSemanticName = "ATTR";
    elem.m_semanticIndex = attrib.m_semantic;
    elem.m_0c = attrib.m_08;
    elem.m_format = format;
    elem.m_inputSlot = 0;
    elem.m_byteOffset = offset;
    elem.m_1c = 0;
    elem.m_20 = 0;
    return size;
}
static inline void ArcSetVertex(Unk_ArcVertex& v, __m128 pos, float u, __m128 vCoord, __m128 color)
{
    _mm_storel_pi((__m64*)&v.m_pos[0], pos);
    _mm_store_ss(&v.m_pos[2], UnkV_Splat2(pos));
    v.m_uv[0] = u;
    _mm_store_ss(&v.m_uv[1], vCoord);
    _mm_storeu_ps(v.m_color, color);
}
// cross(a, b) (w lane 0 for finite input) [V 0x69fd03..0x69fd1b].
static inline __m128 ArcCross(__m128 a, __m128 b)
{
    const __m128 c = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b));
    return _mm_permute_ps(c, 9);
}
static inline __m128 ArcNormalize(__m128 v) { return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v))); }

// @func 0x0069f890
// Name [N assert function string].  Draws the throw arc of the render frame for one window: the
// frame parameters point at +0x140 to an object with the layout of g_160f960 (INFERRED: a copy); caller 0x10590 (TU 4), once per window.
// Nothing is drawn in photo mode with byte +0xd8 set, when the arc is off (m_80) or when its
// material is missing.
// The arc is a ribbon of 49 quads: centre p(t) = start + v * t - t * (t * g / 2) with t from m_60
// to m_40, widened by m_94 along the cross product of its direction and the direction to the
// camera.  Texture v grows with the arc length / m_98 (at most 1), but by at least 0.02 * m_90 per
// segment.  Roles INFERRED.
// As compiled: the first pair of vertices uses a half width of 0.02 instead of m_94 and alpha 0;
// m_08 of the material is tested for NULL but the pass is then used anyway; the direction of a
// zero-length segment is not guarded.
void RenderGrenadeArc(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    if (sub_02f0ba0(g_158bf10) && g_158bf10[0xd8])
        return;
    const Unk_160f960* const pArc = *(const Unk_160f960* const*)(sub_09b1f00() + 0x140);
    if (!pArc->m_80)
        return;

    const Unk_RenderCamera* const pCam = sub_0abb180(pView);
    Unk_NgenMaterial* const* const ppMat =
        (Unk_NgenMaterial* const*)sub_0af6920(sub_0af6720(pArc->m_88, 0));
    if (ppMat == NULL)
        return;
    sub_0b6bea0(*ppMat, pCtx, true);

    Unk_NgenCbView views[8];
    sub_0b63b20((Unk_CBufferBindList*)views);
    ArcSetView(views[0], g_1a74310);
    ArcSetView(views[1], *(const Unk_CBufferPool*)g_1a74350);
    ArcSetView(views[2], (*ppMat)->m_20);
    Unk_NgenMatParam* const pPass = (*ppMat)->m_08 != NULL ? *(*ppMat)->m_08 : NULL;

    sub_0b2f710(pCtx, 8);

    const Unk_NgenTechnique* const pTechInfo = (const Unk_NgenTechnique*)pPass->m_20;
    RECON_ASSERT(pTechInfo->m_10 == NUM_VERTEXT_ATTRIBUTES,
                 "pTechInfo->m_numAttribs == NUM_VERTEXT_ATTRIBUTES", PROJECTILE_RENDERING_FILE,
                 "RenderGrenadeArc", 0x14c);
    uint32_t stride = 0;
    Unk_InputElementDesc elems[NUM_VERTEXT_ATTRIBUTES] = {};
    for (uint32_t i = 0; i < NUM_VERTEXT_ATTRIBUTES; ++i)   // unrolled [V]
        stride += ArcSetElement(elems[i], ((const Unk_ShaderInputAttrib*)pTechInfo->m_18)[i]);
    void* const pLayout = RequestInputLayout(g_1a51360, elems, NUM_VERTEXT_ATTRIBUTES, pTechInfo->m_28,
                                             (void*)pTechInfo->m_30);

    void* pBuffer = NULL;
    Unk_ArcVertex* const pVertexes = (Unk_ArcVertex*)sub_0b436b0(
        &g_160fa00, (uint32_t)(kArcNumVertexes * sizeof(Unk_ArcVertex)), &pBuffer);

    const __m128 zero = _mm_setzero_ps();
    const __m128 unitY = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 prevPos = pArc->m_00.m;
    // Direction against the start velocity, direction to the camera.
    const __m128 back = _mm_sub_ps(zero, ArcNormalize(pArc->m_20.m));
    const __m128 toCam0 = ArcNormalize(_mm_sub_ps(_mm_loadu_ps(pCam->m_230.m), prevPos));
    const __m128 side0 = ArcCross(back, toCam0);
    __m128 prevOffset =
        _mm_mul_ps(UnkV_NormalizeOr(side0, UnkV_Dot3(side0, side0), unitY), _mm_set1_ps(0.02f));
    const __m128 halfGravity = pArc->m_9c ? _mm_setr_ps(0.0f, 5.0f, 0.0f, 5.0f)
                                          : _mm_setr_ps(0.0f, 4.9f, 0.0f, 4.9f);
    const __m128 minStep = _mm_set_ss(pArc->m_90 * 0.02f);

    __m128 prevV = zero;                                          // lane 0 only
    __m128 prevColor = _mm_setr_ps(1.0f, 1.0f, 1.0f, 0.0f);
    const __m128 color = _mm_set1_ps(1.0f);
    __m128 length = zero;                                         // lane 0 only
    Unk_ArcVertex* pOut = pVertexes;
    for (uint32_t i = 1; i <= kArcNumSegments; ++i, pOut += 4)
    {
        const __m128 f = _mm_set1_ps((float)i / 49.0f);
        const __m128 t = _mm_add_ps(pArc->m_60.m, _mm_mul_ps(f, _mm_sub_ps(pArc->m_40.m, pArc->m_60.m)));
        const __m128 pos = _mm_add_ps(pArc->m_00.m,
                                      _mm_sub_ps(_mm_mul_ps(pArc->m_20.m, t),
                                                 _mm_mul_ps(t, _mm_mul_ps(t, halfGravity))));
        const __m128 delta = _mm_sub_ps(pos, prevPos);
        const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
        length = _mm_add_ss(length, len);
        const __m128 dir = _mm_mul_ps(_mm_sub_ps(prevPos, pos), UnkV_RecipNR(len));
        const __m128 toCam = ArcNormalize(_mm_sub_ps(_mm_loadu_ps(pCam->m_230.m), pos));
        const __m128 side = ArcCross(dir, toCam);
        const __m128 offset = _mm_mul_ps(UnkV_NormalizeOr(side, UnkV_Dot3(side, side), unitY),
                                         _mm_set1_ps(pArc->m_94));

        ArcSetVertex(pOut[0], _mm_add_ps(prevOffset, prevPos), 1.0f, prevV, prevColor);
        ArcSetVertex(pOut[1], _mm_sub_ps(prevPos, prevOffset), 0.0f, prevV, prevColor);
        const __m128 v = _mm_max_ss(_mm_add_ss(prevV, minStep),
                                    _mm_min_ss(_mm_set_ss(1.0f), _mm_div_ss(length, _mm_set_ss(pArc->m_98))));
        ArcSetVertex(pOut[2], _mm_sub_ps(pos, offset), 0.0f, v, color);
        ArcSetVertex(pOut[3], _mm_add_ps(pos, offset), 1.0f, v, color);

        prevPos = pos;
        prevOffset = offset;
        prevV = v;
        prevColor = color;
    }
    sub_0b437d0(&g_160fa00, pCtx, pVertexes, (uint32_t)(kArcNumVertexes * sizeof(Unk_ArcVertex)));

    Unk_ArcStreams streams;
    streams.m_layout = pLayout;
    streams.m_count = 1;
    streams.m_ppBuffers = &pBuffer;
    streams.m_pStrides = &stride;
    streams.m_20 = 0;
    streams.m_28 = NULL;
    streams.m_30 = kArcNumVertexes;
    // Argument 9 is stored as a 32-bit 0 [V 0x6a01d6] (declared void* in render.h).
    sub_0b6af60(pPass, pCtx, views, NULL, NULL, NULL, NULL, &streams, NULL, NULL, NULL, NULL);
    sub_0b302f0(pCtx, kArcNumVertexes, 0);
}

// @func 0x006a0210 sym=_GLOBAL__sub_I_projectile_rendering.cpp
// INFERRED: the constructors of the TU's globals inlined into the initialiser.  g_160f960 is
// larger than the 0x40 bytes unk/game-player.h declares: +0x60 (16 bytes), +0x80 and +0x88 are
// written here, so they are reached through byte offsets.
static void InitProjectileRenderingGlobals()
{
    g_160fa00 = NULL;
    uint8_t* const p = (uint8_t*)&g_160f960;
    void* const v = (void*)g_1520400;
    *(uint64_t*)(p + 0x60) = 0;
    *(uint64_t*)(p + 0x68) = 0;
    p[0x80] = 0;
    *(void**)(p + 0x88) = v;
}
static struct Unk_Init673 { Unk_Init673() { InitProjectileRenderingGlobals(); } } s_init673;
