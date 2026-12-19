// Reconstruction of shared/src/ndlib/render/gui/hud-quad.cpp (TU 1290,
// 0xaf7d50..0xafa60c, 30 functions; the quad builders and texture binding are reconstructed
// here) by render-1.  Path from the TU's unique __FILE__ string (asserts in Begin_Actual and
// End_Actual).
//
// HUD quads: four 0x40-byte vertices (Unk_HudQuad, unk/render.h) built from corners or a
// rectangle, and the texture state (Unk_HudQuadState).  Without an open batch, textures and quads
// are pushed onto the HUD draw queue (g_181db90) as list items.
//
// Second batch by render-29: 0xaf8210..0xaf86a0, 0xaf95a0, 0xaf9970, 0xaf9ab0, 0xaf9d60,
// 0xaf9f30 (nine-slice), 0xafa380, 0xafa3f0 and the static initialiser 0xafa480 (see
// there).  Batch code by render-35: Begin_Actual 0xaf8810, the quad append 0xaf8d40 and
// End_Actual 0xaf90f0 (at the end of the file).  All 30 functions are now here.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/ndlib-gui.h"   // Unk_HudDrawQueue, g_181db90
#include <string.h>          // memcmp (render-35)
#include <strings.h>         // strcasecmp (render-35)

// @func 0x00af7d50 sym=_ZL11sub_0af7d50PcmPKcz
// @func 0x00af7e10 sym=_ZL11sub_0af7e10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af7d50, sub_0af7e10)

// @func 0x00af7f30
// Quad from four complete vertices (29 callers).
void sub_0af7f30(Unk_HudQuad* pQuad, const Unk_HudVertex* v0, const Unk_HudVertex* v1,
                 const Unk_HudVertex* v2, const Unk_HudVertex* v3)
{
    pQuad->m_verts[0] = *v0;
    pQuad->m_verts[1] = *v1;
    pQuad->m_verts[2] = *v2;
    pQuad->m_verts[3] = *v3;
    pQuad->m_100 = 0;
}

// Corner (x, y) with texcoord (u, v) and the two colours.
static inline void SetVertex(Unk_HudVertex* v, float x, float y, const Unk_Vec4f* pColor0,
                             const Unk_Vec4f* pColor1)
{
    v->m_pos[0] = x;
    v->m_pos[1] = y;
    v->m_pos[2] = 0.0f;
    v->m_color0 = UnkR_Load(*pColor0);
    v->m_color1 = UnkR_Load(*pColor1);
}

// Corner (x, y) with texcoord (u, w) and the two colours; the caller reads the colours (and the
// texcoord) before the vertex is written [V 0xaf810d, 0xaf8147].  The texcoord comes either as two
// floats or as a whole pair (copied as one 8-byte move [V 0xaf8139]).
static inline void SetVertexUv(Unk_HudVertex* v, float x, float y, float u, float w, __m128 color0,
                               __m128 color1)
{
    v->m_pos[0] = x;
    v->m_pos[1] = y;
    v->m_pos[2] = 0.0f;
    v->m_uv.x = u;
    v->m_uv.y = w;
    v->m_color0 = color0;
    v->m_color1 = color1;
}
static inline void SetVertexUv(Unk_HudVertex* v, float x, float y, Unk_HudVec2 uv, __m128 color0, __m128 color1)
{
    v->m_pos[0] = x;
    v->m_pos[1] = y;
    v->m_pos[2] = 0.0f;
    v->m_uv = uv;
    v->m_color0 = color0;
    v->m_color1 = color1;
}

// @func 0x00af8000
// Axis-aligned quad between corners p0 and p1 with texcoords uv0 / uv1; 'top' colours the p0.y
// edge, 'bottom' the p1.y edge, 'color1' all four corners (48 callers).  Roles INFERRED.
void sub_0af8000(Unk_HudQuad* pQuad, const Unk_HudVec2* p0, const Unk_HudVec2* p1,
                 const Unk_Vec4f* top, const Unk_Vec4f* bottom, const Unk_HudVec2* uv0,
                 const Unk_HudVec2* uv1, const Unk_Vec4f* color1)
{
    const float x0 = p0->x;
    const float y0 = p0->y;
    const float x1 = p1->x;
    const float y1 = p1->y;
    Unk_HudVertex* v = pQuad->m_verts;
    SetVertexUv(&v[0], x0, y0, *uv0, UnkR_Load(*top), UnkR_Load(*color1));
    SetVertexUv(&v[1], x1, y0, uv1->x, uv0->y, UnkR_Load(*top), UnkR_Load(*color1));
    SetVertexUv(&v[2], x1, y1, *uv1, UnkR_Load(*bottom), UnkR_Load(*color1));
    SetVertexUv(&v[3], x0, y1, uv0->x, uv1->y, UnkR_Load(*bottom), UnkR_Load(*color1));
    pQuad->m_100 = 0;
}

// @func 0x00af8100
// Quad for a rectangle placed at 'offset' + its position (x1 = (offset.x + x) + w); one colour
// for all corners plus 'color1'.
void sub_0af8100(Unk_HudQuad* pQuad, const Unk_HudRect* pRect, const Unk_HudVec2* offset,
                 const Unk_Vec4f* color0, const Unk_Vec4f* color1)
{
    float x0 = offset->x + pRect->m_x;
    float y0 = offset->y + pRect->m_y;
    float x1 = x0 + pRect->m_w;
    float y1 = y0 + pRect->m_h;
    Unk_HudVertex* v = pQuad->m_verts;
    SetVertexUv(&v[0], x0, y0, pRect->m_uv0, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[1], x1, y0, pRect->m_uv1.x, pRect->m_uv0.y, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[2], x1, y1, pRect->m_uv1, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[3], x0, y1, pRect->m_uv0.x, pRect->m_uv1.y, UnkR_Load(*color0), UnkR_Load(*color1));
    pQuad->m_100 = 0;
}

// @func 0x00af87e0
// Empty (one caller).  INFERRED: no parameters.
void sub_0af87e0(void)
{
}

// @func 0x00af87f0
// Empty, no callers.
void sub_0af87f0(void)
{
}

// @func 0x00af8800
// Sets the four texture handles (75 callers).
void sub_0af8800(Unk_HudTextures* t, void* tex0, void* tex1, void* tex2, void* tex3)
{
    t->m_tex[0] = tex0;
    t->m_tex[1] = tex1;
    t->m_tex[2] = tex2;
    t->m_tex[3] = tex3;
}

// Inlined HudDrawQueue::PushItem (hud-draw-queue.h, assert "itemPlace"): copies the item into
// the queue's arena and appends it to the list [V 0xaf98b9..0xaf995a].
static const char s_drawQueueFile[] = ".\\ndlib/render/gui/hud-draw-queue.h";
static inline void PushTexturesItem(const Unk_HudTexturesItem& item)
{
    Unk_HudTexturesItem* pPlace =
        (Unk_HudTexturesItem*)g_181db90.m_arena.Allocate(sizeof(Unk_HudTexturesItem), 0x10);
    RECON_ASSERTF(pPlace, "itemPlace", s_drawQueueFile, "PushItem", 0xcc, "HudDrawQueue is out of space");
    *pPlace = item;
    Unk_HudListNode* pHead = g_181db90.m_list.m_prev;   // last item (or the sentinel)
    pPlace->m_link.m_next = pHead->m_next;
    pPlace->m_link.m_prev = pHead;
    pHead->m_next->m_prev = &pPlace->m_link;
    pPlace->m_link.m_prev->m_next = &pPlace->m_link;
}

// @func 0x00af9830
// Sets the current textures; passes them to the open batch, or queues a textures item (type
// 0x3039, with the colour when given).  True when queued.
bool sub_0af9830(Unk_HudQuadState* pState, const Unk_HudTextures* pTextures, const Unk_Vec4f* pColor)
{
    pState->m_textures = *pTextures;
    if (pState->m_batch)
        return sub_0af8810(pState->m_batch, &pState->m_textures, pColor);

    Unk_HudTexturesItem item;
    item.m_link.m_next = NULL;
    item.m_link.m_prev = NULL;
    item.m_type = 0x3039;
    item.m_textures = pState->m_textures;
    if (pColor) {
        item.m_color = *pColor;
        item.m_hasColor = true;
    } else {
        item.m_color = Unk_Vec4f();
        item.m_hasColor = false;
    }
    PushTexturesItem(item);
    return true;
}

// @func 0x00af96b0
// Draws a quad with the given textures: into the open batch (third argument 1.0f), otherwise as
// a quad item (type 0x303a) whose last word comes from sub_0ba1150; then sub_0af9ab0(state, false).
void sub_0af96b0(Unk_HudQuadState* pState, const Unk_HudTextures* pTextures, const Unk_HudQuad* pQuad)
{
    if (!sub_0af9830(pState, pTextures, NULL))
        return;
    if (pState->m_batch) {
        sub_0af8d40(pState->m_batch, pQuad, 1.0f);
    } else {
        Unk_HudQuadItem item;
        item.m_link.m_next = NULL;
        item.m_link.m_prev = NULL;
        item.m_type = 0x303a;
        item.m_quad = *pQuad;
        item.m_130 = sub_0ba1150();
        sub_0af9d60(&g_181db90, &item);
    }
    sub_0af9ab0(pState, false);
}

// @func 0x00af9630
// Quad with the texture resolved from a reference; nothing when it does not resolve.
void sub_0af9630(Unk_HudQuadState* pState, Unk_HudTexRef ref, const Unk_HudQuad* pQuad)
{
    void* tex = sub_0af6920(ref);
    if (tex) {
        Unk_HudTextures textures;
    sub_0af8800(&textures, tex, NULL, NULL, NULL);
        sub_0af96b0(pState, &textures, pQuad);
    }
}

// @func 0x00af9680
// Quad with two textures; nothing when the first is NULL.
void sub_0af9680(Unk_HudQuadState* pState, void* tex0, const Unk_HudQuad* pQuad, void* tex1)
{
    if (!tex0)
        return;
    Unk_HudTextures textures;
    sub_0af8800(&textures, tex0, tex1, NULL, NULL);
    sub_0af96b0(pState, &textures, pQuad);
}

// @func 0x00af9ce0
// Sets two textures (32 callers).
bool sub_0af9ce0(Unk_HudQuadState* pState, void* tex0, void* tex1, const Unk_Vec4f* pColor)
{
    Unk_HudTextures textures;
    sub_0af8800(&textures, tex0, tex1, NULL, NULL);
    return sub_0af9830(pState, &textures, pColor);
}

// @func 0x00af9d10
// Sets the texture resolved from 'p' (sub_0af6800, then sub_0af6920; no NULL test) (35 callers).
// Returns sub_0af9830's result: al is left from the call at 0xaf9d52 and hud-misc.cpp 0x63cf9c
// tests it (return type changed from void by render-46).
bool sub_0af9d10(Unk_HudQuadState* pState, void* p, const Unk_Vec4f* pColor)
{
    void* tex = sub_0af6920(sub_0af6800(p));
    Unk_HudTextures textures;
    sub_0af8800(&textures, tex, NULL, NULL, NULL);
    return sub_0af9830(pState, &textures, pColor);
}

// =============================================================================================
// Second batch (render-29).
// =============================================================================================

// Clip rectangle and its flag (bss 0x181e630 / 0x181e640), read by game TUs: extern.
uint32_t g_181e630[4];
bool     g_181e640;

// File-static state built by the static initialiser 0xafa480 and used by the batch code
// (0xaf8810 / 0xaf8d40).  Roles UNRESOLVED; only the stored values are known.
struct Hq_181e3f0 { uint64_t m_00; uint64_t m_08; };   // 0x10 bytes; +0x08 cleared [V]
struct Hq_181e600 { uint32_t m_00[4]; uint8_t m_10[4]; };
// INFERRED: external linkage; as statics with no reader in this build the compiler would drop
// them together with the initialiser.
uint32_t   g_181e3e0;          // bits 0,1,4,5,6 and 24..31 cleared [V 0xafa5f5]
uint8_t    g_181e3e4;
Hq_181e3f0 g_181e3f0[32];
Hq_181e600 g_181e600;

// Quad from a rectangle placed at 'offset' + its position, with explicit texcoord corners.
static inline void Hq_BuildRectQuad(Unk_HudQuad* pQuad, float x0, float y0, float x1, float y1,
                                    const Unk_Vec4f* color0, const Unk_HudVec2* uv0, const Unk_HudVec2* uv1,
                                    const Unk_Vec4f* color1)
{
    Unk_HudVertex* v = pQuad->m_verts;
    SetVertexUv(&v[0], x0, y0, *uv0, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[1], x1, y0, uv1->x, uv0->y, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[2], x1, y1, *uv1, UnkR_Load(*color0), UnkR_Load(*color1));
    SetVertexUv(&v[3], x0, y1, uv0->x, uv1->y, UnkR_Load(*color0), UnkR_Load(*color1));
    pQuad->m_100 = 0;
}

// @func 0x00af8210
// Like sub_0af8100 with the texcoord corners passed separately.
void sub_0af8210(Unk_HudQuad* pQuad, const Unk_HudRect* pRect, const Unk_HudVec2* offset, const Unk_Vec4f* color0,
                 const Unk_HudVec2* uv0, const Unk_HudVec2* uv1, const Unk_Vec4f* color1)
{
    float x0 = offset->x + pRect->m_x;
    float y0 = offset->y + pRect->m_y;
    Hq_BuildRectQuad(pQuad, x0, y0, x0 + pRect->m_w, y0 + pRect->m_h, color0, uv0, uv1, color1);
}

// @func 0x00af8320
// Like sub_0af8210 for a rectangle with its own colour, which multiplies color0 (loaded once).
void sub_0af8320(Unk_HudQuad* pQuad, const Unk_HudColorRect* pRect, const Unk_HudVec2* offset,
                 const Unk_Vec4f* color0, const Unk_HudVec2* uv0, const Unk_HudVec2* uv1, const Unk_Vec4f* color1)
{
    Unk_Vec4f c;
    UnkR_Store(c, _mm_mul_ps(UnkR_Load(*color0), UnkR_Load(pRect->m_color)));
    float x0 = offset->x + pRect->m_x;
    float y0 = offset->y + pRect->m_y;
    Hq_BuildRectQuad(pQuad, x0, y0, x0 + pRect->m_w, y0 + pRect->m_h, &c, uv0, uv1, color1);
}

// @func 0x00af8420
// Rotates the four corners by 'angle' radians around 'center' (y axis pointing down).
void sub_0af8420(Unk_HudQuad* pQuad, const Unk_HudVec2* center, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);
    float cx = center->x;
    float cy = center->y;
    for (int i = 0; i < 4; i++) {
        Unk_HudVertex& v = pQuad->m_verts[i];
        float dx = v.m_pos[0] - cx;
        float dy = cy - v.m_pos[1];
        v.m_pos[0] = cx + (c * dx + s * dy);
        v.m_pos[1] = cy + (s * dx - c * dy);
    }
}

// Bilinear weights of v's position inside the quad (from corners 1 and 3), applied to the
// colour, the texcoord and the two floats at +0x14 of the four corners.
static inline void Hq_Interpolate(const Unk_HudQuad* pQuad, Unk_HudVertex* v)
{
    const Unk_HudVertex* q = pQuad->m_verts;
    float a = (v->m_pos[0] - q[1].m_pos[0]) / (q[0].m_pos[0] - q[1].m_pos[0]);
    float b = (v->m_pos[1] - q[3].m_pos[1]) / (q[0].m_pos[1] - q[3].m_pos[1]);
    float w0 = a * b;
    float w1 = (1.0f - a) * b;
    float w2 = (1.0f - a) * (1.0f - b);
    float w3 = a * (1.0f - b);
    __m128 c = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(w0), q[0].m_color0.m), _mm_mul_ps(_mm_set1_ps(w1), q[1].m_color0.m));
    c = _mm_add_ps(c, _mm_mul_ps(_mm_set1_ps(w2), q[2].m_color0.m));
    v->m_color0 = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(w3), q[3].m_color0.m), c);
    v->m_uv.x = w0 * q[0].m_uv.x + w1 * q[1].m_uv.x + w2 * q[2].m_uv.x + w3 * q[3].m_uv.x;
    v->m_uv.y = w0 * q[0].m_uv.y + w1 * q[1].m_uv.y + w2 * q[2].m_uv.y + w3 * q[3].m_uv.y;
    v->m_14[0] = w0 * q[0].m_14[0] + w1 * q[1].m_14[0] + w2 * q[2].m_14[0] + w3 * q[3].m_14[0];
    v->m_14[1] = w0 * q[0].m_14[1] + w1 * q[1].m_14[1] + w2 * q[2].m_14[1] + w3 * q[3].m_14[1];
}

// @func 0x00af8570
// Interpolates one vertex inside the quad (no callers).
void sub_0af8570(const Unk_HudQuad* pQuad, Unk_HudVertex* v)
{
    Hq_Interpolate(pQuad, v);
}

// @func 0x00af86a0
// Interpolates the four corners of pOut inside pQuad.
void sub_0af86a0(const Unk_HudQuad* pQuad, Unk_HudQuad* pOut)
{
    for (int i = 0; i < 4; i++)
        Hq_Interpolate(pQuad, &pOut->m_verts[i]);
}

// Clip rectangle from a rectangle in 1280x720 pixels: converted to centred coordinates and
// back (constants -640 / -360 / 640 / 360 [V 0x1172464..]), stored and enabled.
static inline void Hq_SetClip(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    float x0 = (float)x + -640.0f;
    float y0 = (float)y + -360.0f;
    float x1 = (float)(x + w) + -640.0f;
    float y1 = (float)(y + h) + -360.0f;
    g_181e630[0] = (uint32_t)(x0 + 640.0f);
    g_181e630[1] = (uint32_t)(y0 + 360.0f);
    g_181e630[2] = (uint32_t)(x1 - x0);
    g_181e630[3] = (uint32_t)(y1 - y0);
    g_181e640 = true;
}

// @func 0x00af95a0
void sub_0af95a0(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    Hq_SetClip(x, y, w, h);
}

// Inlined HudDrawQueue::PushItem for any item type (same code as PushTexturesItem above).
template <class T>
static inline void Hq_PushItem(Unk_HudDrawQueue* pQueue, const T& item)
{
    T* pPlace = (T*)pQueue->m_arena.Allocate(sizeof(T), 0x10);
    RECON_ASSERTF(pPlace, "itemPlace", s_drawQueueFile, "PushItem", 0xcc, "HudDrawQueue is out of space");
    *pPlace = item;
    Unk_HudListNode* pHead = pQueue->m_list.m_prev;
    pPlace->m_link.m_next = pHead->m_next;
    pPlace->m_link.m_prev = pHead;
    pHead->m_next->m_prev = &pPlace->m_link;
    pPlace->m_link.m_prev->m_next = &pPlace->m_link;
}

// Draws a quad: into the open batch, or as a quad item (type 0x303a) stamped by sub_0ba1150.
static inline void Hq_DrawQuad(Unk_HudQuadState* pState, const Unk_HudQuad* pQuad, float a)
{
    if (pState->m_batch) {
        sub_0af8d40(pState->m_batch, pQuad, a);
        return;
    }
    Unk_HudQuadItem item;
    item.m_link.m_next = NULL;
    item.m_link.m_prev = NULL;
    item.m_type = 0x303a;
    item.m_quad = *pQuad;
    item.m_130 = sub_0ba1150();
    sub_0af9d60(&g_181db90, &item);
}

// @func 0x00af9970
void sub_0af9970(Unk_HudQuadState* pState, const Unk_HudQuad* pQuad, float a)
{
    Hq_DrawQuad(pState, pQuad, a);
}

// Draw-queue items for the end of a textured batch: type 0x303b (textures only) and 0x303c
// (textures and clip rectangle).  hud-draw-queue.cpp reads the clip at +0x38 [V].
struct Hq_EndItem
{
    Unk_HudListNode m_link;      // +0x00
    uint32_t        m_type;      // +0x10
    uint32_t        pad_14;
    Unk_HudTextures m_textures;  // +0x18
};
struct Hq_EndClipItem
{
    Unk_HudListNode m_link;      // +0x00
    uint32_t        m_type;      // +0x10
    uint32_t        pad_14;
    Unk_HudTextures m_textures;  // +0x18
    uint32_t        m_clip[4];   // +0x38
};

// @func 0x00af9ab0
// Ends the textured batch: End_Actual on the open batch (with the clip rectangle when enabled
// and noClip is false), otherwise queues a 0x303c item (with clip) or a 0x303b item.
void sub_0af9ab0(Unk_HudQuadState* pState, bool noClip)
{
    if (pState->m_batch) {
        const uint32_t* clip = g_181e640 ? g_181e630 : NULL;
        sub_0af90f0(pState->m_batch, &pState->m_textures, noClip ? NULL : clip, *(void* const*)pState->pad_08);
        return;
    }
    if (g_181e640 && !noClip) {
        Hq_EndClipItem item;
        item.m_link.m_next = NULL;
        item.m_link.m_prev = NULL;
        item.m_type = 0x303c;
        item.m_textures = pState->m_textures;
        item.m_clip[0] = g_181e630[0];
        item.m_clip[1] = g_181e630[1];
        item.m_clip[2] = g_181e630[2];
        item.m_clip[3] = g_181e630[3];
        Hq_PushItem(&g_181db90, item);
    } else {
        Hq_EndItem item;
        item.m_link.m_next = NULL;
        item.m_link.m_prev = NULL;
        item.m_type = 0x303b;
        item.m_textures = pState->m_textures;
        Hq_PushItem(&g_181db90, item);
    }
}

// @func 0x00af9d60
// HudDrawQueue::PushItem for quad items (out-of-line copy).
void sub_0af9d60(Unk_HudDrawQueue* pQueue, const Unk_HudQuadItem* pItem)
{
    Hq_PushItem(pQueue, *pItem);
}

// @func 0x00af9f30
// Nine-slice drawing: a 4x4 vertex grid (columns pos.x, pos.x + border.x, end.x - border.x,
// end.x; rows likewise; texcoords the same way with uvBorder; colour 'color', second colour
// (1, 1, 1, 1)), drawn as 3x3 quads (third argument 1.0f).
void sub_0af9f30(Unk_HudQuadState* pState, const Unk_HudVec2* pos, const Unk_HudVec2* end,
                 const Unk_HudVec2* border, const Unk_HudVec2* uv0, const Unk_HudVec2* uv1,
                 const Unk_HudVec2* uvBorder, const Unk_Vec4f* color)
{
    Unk_HudVec2 p[4];
    Unk_HudVec2 uv[4];
    p[0] = *pos;
    p[1].x = pos->x + border->x;
    p[1].y = border->y + pos->y;
    p[2].x = end->x - border->x;
    p[2].y = end->y - border->y;
    p[3] = *end;
    uv[0] = *uv0;
    uv[1].x = uv0->x + uvBorder->x;
    uv[1].y = uvBorder->y + uv0->y;
    uv[2].x = uv1->x - uvBorder->x;
    uv[2].y = uv1->y - uvBorder->y;
    uv[3] = *uv1;
    static const Unk_Vec4f kWhite = {{1.0f, 1.0f, 1.0f, 1.0f}};   // 0x11724a0
    Unk_HudVertex grid[4][4];
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k < 4; k++) {
            SetVertex(&grid[i][k], p[i].x, p[k].y, color, &kWhite);
            grid[i][k].m_uv.x = uv[i].x;
            grid[i][k].m_uv.y = uv[k].y;
        }
    }
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < 3; k++) {
            Unk_HudQuad quad;
            quad.m_verts[0] = grid[i][k];
            quad.m_verts[1] = grid[i + 1][k];
            quad.m_verts[2] = grid[i + 1][k + 1];
            quad.m_verts[3] = grid[i][k + 1];
            quad.m_100 = 0;
            Hq_DrawQuad(pState, &quad, 1.0f);
        }
    }
}

// @func 0x00afa380
// Nine-slice rectangle at offset + its position; colour = color * the rectangle's colour.
void sub_0afa380(Unk_HudQuadState* pState, const Unk_HudSliceRect* pRect, const Unk_HudVec2* offset,
                 const Unk_Vec4f* color)
{
    Unk_HudVec2 pos;
    pos.x = offset->x + pRect->m_rect.m_x;
    pos.y = offset->y + pRect->m_rect.m_y;
    Unk_HudVec2 end;
    end.x = pos.x + pRect->m_rect.m_w;
    end.y = pos.y + pRect->m_rect.m_h;
    Unk_Vec4f c;
    UnkR_Store(c, _mm_mul_ps(UnkR_Load(*color), UnkR_Load(pRect->m_color)));
    sub_0af9f30(pState, &pos, &end, &pRect->m_border, &pRect->m_rect.m_uv0, &pRect->m_rect.m_uv1, &pRect->m_uvBorder,
                &c);
}

// @func 0x00afa3f0
// Same as sub_0af95a0 with an unused first argument.
void sub_0afa3f0(void* pUnused, uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    (void)pUnused;
    Hq_SetClip(x, y, w, h);
}

// @func 0x00afa480 sym=_ZL13Hq_StaticInitv
// [V] Start-up clears the second qword of each record, installs the four input
// descriptors and masks the current state. Preserve the dynamic initialization
// even when the optimizer can fold the zero-initialized globals into .data.
// [I] The original C++ types and constructor boundaries remain unknown.
static void __attribute__((constructor, used)) Hq_StaticInit()
{
    // Force the observed load before the clears [V 0xafa480].
    uint32_t previous = static_cast<volatile uint32_t&>(g_181e3e0);
    for (int i = 0; i < 32; i++)
        g_181e3f0[i].m_08 = 0;
    g_181e600.m_00[0] = 0x02100000;
    g_181e600.m_00[1] = 0x10081001;
    g_181e600.m_00[2] = 0x10081802;
    g_181e600.m_00[3] = 0x02102003;
    g_181e600.m_10[0] = 4;
    g_181e600.m_10[1] = 0x30;
    g_181e600.m_10[2] = 0x10;
    g_181e600.m_10[3] = 2;
    g_181e3e0 = previous & 0xffff8c;
    g_181e3e4 = 0;
}

// =============================================================================================
// Batch code (render-35): Begin_Actual 0xaf8810, the quad append 0xaf8d40 and End_Actual
// 0xaf90f0.  The batch is the window context (Unk_WindowContext: +0x08 device context, +0x10
// vertex stream, +0x18 index stream, +0x48 first index of the batch, +0x50 input layout).
// =============================================================================================

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/hud-quad.cpp";
static const char s_streamFile[] = ".\\ndlib/render/post/dynamic-stream-mgr.h";

// Inline accessors of ndlib/render/post/dynamic-stream-mgr.h [N assert texts and functions].
static inline uint8_t* Hq_GetPointerAligned(Unk_DynamicStream* s, uint64_t align)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL, "m_pBufferStart != NULL && m_pCurrent != NULL",
                 s_streamFile, "GetPointerAligned", 0x71);
    uint64_t used = (uint64_t)(s->m_pCurrent - s->m_pBufferStart) + (align - 1);
    return s->m_pBufferStart + (used - (used & (align - 1)));
}
static inline int64_t Hq_GetIndexByPointerAndAlignedSize(Unk_DynamicStream* s, const void* p, int64_t size)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL, "m_pBufferStart != NULL && m_pCurrent != NULL",
                 s_streamFile, "GetIndexByPointerAndAlignedSize", 0x99);
    return ((const uint8_t*)p - s->m_pBufferStart) / size;
}
static inline uint8_t* Hq_GetPointer(Unk_DynamicStream* s)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL, "m_pBufferStart != NULL && m_pCurrent != NULL",
                 s_streamFile, "GetPointer", 0x87);
    return s->m_pCurrent;
}
static inline void Hq_SetPointer(Unk_DynamicStream* s, uint8_t* p)
{
    RECON_ASSERT(s->m_pBufferStart != NULL && s->m_pCurrent != NULL, "m_pBufferStart != NULL && m_pCurrent != NULL",
                 s_streamFile, "SetPointer", 0x92);
    s->m_pCurrent = p;
    RECON_ASSERT(s->m_pCurrent - s->m_pBufferStart <= (int64_t)s->m_bufferSize,
                 "m_pCurrent - m_pBufferStart <= m_bufferSize", s_streamFile, "SetPointer", 0x94);
}

// File-local views (no other TU reads inside them).  Offsets [V]; roles [I].
struct Hq_StringTable                 // name table: count, then names [V 0xaf8971 / 0xaf897d]
{
    uint16_t    m_count;
    uint8_t     pad_02[6];
    const char* m_names[1];           // +0x08
};
struct Hq_TechPass                    // pTech +0x20 [V 0xaf891f]
{
    uint8_t                pad_00[0x10];
    int32_t                m_numInputs;   // +0x10
    uint8_t                pad_14[4];
    Unk_ShaderInputAttrib* m_inputs;      // +0x18 (first word: name index)
    uint8_t                pad_20[8];
    void*                  m_28;          // +0x28 passed to sub_0b57100
    void*                  m_30;          // +0x30
};
struct Hq_Technique { uint8_t pad_00[0x20]; Hq_TechPass* m_pass; };
struct Hq_Material                    // *pTextures->m_tex[0]
{
    uint8_t         pad_00[8];
    Hq_Technique**  m_08;             // +0x08 -> pTech
    uint8_t         pad_10[0x10];
    uint32_t        m_20;             // +0x20..+0x30: constant-buffer view of the material
    uint8_t         pad_24[4];
    const void*     m_28;
    uint32_t        m_30;
};
struct Hq_Effect { uint8_t pad_00[0x28]; const Hq_StringTable* m_strings; };
struct Hq_MaterialInst                // pTextures->m_tex[0] when it is a material instance
{
    Hq_Material* m_mat;               // +0x00
    uint8_t      pad_08[8];
    Hq_Effect*   m_effect;            // +0x10
};
struct Hq_TexSlot                     // pTextures->m_tex[1..3] in End_Actual
{
    void*   m_handle;                 // +0x00
    uint8_t pad_08[8];
    bool    m_valid;                  // +0x10
};
struct Hq_Viewport                    // End_Actual's last argument (or the relro default) [V]
{
    uint8_t  pad_00[8];
    uint32_t m_width;                 // +0x08 [I] scissor reset to (0, 0, m_width, m_height)
    uint32_t m_height;                // +0x0c
    float    m_10;                    // +0x10 vertical scale [I]
    float    m_14;                    // +0x14
};
// GPU vertex written by the quad append, 0x40 bytes [V 0xaf8ed7..0xaf8f91].
struct Hq_GpuVertex
{
    float    m_x, m_y, m_z, m_w;      // +0x00 clip-space position (z 0, w 1)
    float    m_uv[2];                 // +0x10 u, 1 - v
    float    m_uv2[2];                // +0x18 m_14[0], 1 - m_14[1]
    Unk_Vec4 m_color0;                // +0x20 sub_0ba1290 of the corner colour
    Unk_Vec4 m_color1;                // +0x30
};

// Cached colour of the last Begin_Actual and the input-layout cache (bss 0x181e620 / 0x181e5f0).
Unk_Vec4f g_181e620;
uint32_t  g_181e5f0;

// @func 0x00af8810
// Begin_Actual [N assert function]: sets the colour constant (pool +0x1240 of g_1a74350) when it
// changed, then either applies the material of pTextures->m_tex[0] and picks (or creates and
// caches, by input mask) the input layout for its pass, or binds the plain HUD shaders and
// states.  Records the input layout and the first index of the batch.  False without a batch.
bool sub_0af8810(void* pBatch, const Unk_HudTextures* pTextures, const Unk_Vec4f* pColor)
{
    Unk_WindowContext* pWin = (Unk_WindowContext*)pBatch;
    if (pWin == NULL)
        return false;
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_Vec4f color;
    if (pColor != NULL)
        color = *pColor;
    else
        UnkR_Store(color, _mm_set1_ps(1.0f));
    if (memcmp(&color, &g_181e620, sizeof(color)) != 0) {
        const void* blocks[7] = { NULL, NULL, NULL, NULL, &color, NULL, NULL };
        sub_0b63030(g_1a74350 + 0x1240, pCtx, blocks, NULL, false);
    }
    g_181e620 = color;

    const Hq_MaterialInst* pInst = (const Hq_MaterialInst*)pTextures->m_tex[0];
    if (pInst != NULL && pInst->m_mat != NULL) {
        sub_0b6bea0(pInst->m_mat, pCtx, true);
        pInst = (const Hq_MaterialInst*)pTextures->m_tex[0];
        Hq_Technique* pTech = pInst->m_mat->m_08 != NULL ? *pInst->m_mat->m_08 : NULL;
        // The original dereferences pTech after the assert; the compiler ends that path with ud2.
        RECON_ASSERT(pTech, "pTech", s_file, "Begin_Actual", 0x12b);
        Hq_TechPass* pPass = pTech->m_pass;
        const Hq_StringTable* pStrings = pInst->m_effect->m_strings;
        Unk_ShaderInputAttrib inputs[16];   // INFERRED count: 0x100 bytes of the frame
        uint32_t mask = 0;
        for (int64_t i = 0; i < pPass->m_numInputs; ++i) {
            inputs[i] = pPass->m_inputs[i];
            uint32_t nameIndex = *(const uint16_t*)&inputs[i].m_00;
            const char* name = "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
            if (nameIndex < pStrings->m_count)
                name = pStrings->m_names[nameIndex];
            if (strcasecmp(name, "position") == 0) {
                inputs[i].m_semantic = 0;
                mask |= 1;
            } else if (strcasecmp(name, "uv") == 0 || strcasecmp(name, "uv0") == 0) {
                inputs[i].m_semantic = 1;
                mask |= 2;
            } else if (strcasecmp(name, "uv1") == 0) {
                inputs[i].m_semantic = 2;
                mask |= 4;
            } else if (strcasecmp(name, "color") == 0 || strcasecmp(name, "color0") == 0) {
                inputs[i].m_semantic = 3;
                mask |= 8;
            } else if (strcasecmp(name, "indirectLighting") == 0) {
                inputs[i].m_semantic = 4;
                mask |= 0x10;
            } else {
                RECON_ASSERT(false, "0", s_file, "Begin_Actual", 0x14f);
            }
        }

        // Input-layout cache (g_181e3f0: mask in the low word of +0x00, layout at +0x08); the
        // last matching entry wins.
        uint32_t numCached = g_181e5f0;
        uint32_t found = 0;
        bool hit = false;
        for (uint64_t k = 0; k < numCached; ++k) {
            if (*(const uint32_t*)&g_181e3f0[k].m_00 == mask) {
                found = (uint32_t)k;
                hit = true;
            }
        }
        if (!hit) {
            *(uint32_t*)&g_181e3f0[numCached].m_00 = mask;
            void* hInputLayout = sub_0b57100((const uint32_t*)&g_181e600, 5, inputs, (uint32_t)pPass->m_numInputs,
                                             pPass->m_28, pPass->m_30, pStrings);
            RECON_ASSERT(hInputLayout, "hInputLayout.Valid()", s_file, "Begin_Actual", 0x165);
            g_181e3f0[numCached].m_08 = (uint64_t)hInputLayout;
            ++g_181e5f0;
            found = numCached;
        }
        pWin->m_50 = (void*)g_181e3f0[found].m_08;
        g_181e3e0 &= ~2u;
    } else {
        const Unk_ShaderPair* pShaders = (const Unk_ShaderPair*)sub_0bb8ef0(&g_1a7c208, 0xb);
        sub_0b4c540(pCtx, pShaders->m_vs);
        sub_0b4c580(pCtx, pShaders->m_ps);
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[3]);
        sub_0b4b840(pCtx, g_179fb98.m_130[0], NULL, NULL, 0xff);
        pWin->m_50 = g_179fb98.m_1d0[8];
        g_181e3e0 |= 2;
    }
    Unk_DynamicStream* pIndexStream = pWin->m_18;
    uint8_t* pIndex = Hq_GetPointer(pIndexStream);
    pWin->m_48 = (uint32_t)Hq_GetIndexByPointerAndAlignedSize(pIndexStream, pIndex, 2);
    return true;
}

// @func 0x00af8d40
// Appends a quad to the batch: four 0x40-byte vertices (aligned to 0x40) and the six indices of
// two triangles.  Positions go from 1280x720 pixels to clip space (or from centred coordinates
// when g_181e3e0 bit 1 is set); v texcoords are flipped; the corner colour goes through
// sub_0ba1290 with 'a'.  The sub_0aebbf0 result (render mode 4) is not used.
void sub_0af8d40(void* pBatch, const Unk_HudQuad* pQuad, float a)
{
    Unk_WindowContext* pWin = (Unk_WindowContext*)pBatch;
    sub_0aebbf0((const Unk_RenderOptions*)g_181a770);
    Unk_DynamicStream* pVertexStream = pWin->m_10;
    Unk_DynamicStream* pIndexStream = pWin->m_18;
    Hq_GpuVertex* pVerts = (Hq_GpuVertex*)Hq_GetPointerAligned(pVertexStream, 0x40);
    int64_t base = Hq_GetIndexByPointerAndAlignedSize(pVertexStream, pVerts, 0x40);
    uint16_t* pIndices = (uint16_t*)Hq_GetPointer(pIndexStream);
    pIndices[0] = (uint16_t)base;
    pIndices[1] = (uint16_t)(base + 1);
    pIndices[2] = (uint16_t)(base + 2);
    pIndices[3] = (uint16_t)base;
    pIndices[4] = (uint16_t)(base + 2);
    pIndices[5] = (uint16_t)(base + 3);
    for (int i = 0; i < 4; i++) {
        const Unk_HudVertex& s = pQuad->m_verts[i];
        Hq_GpuVertex& d = pVerts[i];
        d.m_color0 = sub_0ba1290(&s.m_color0, true, a);
        d.m_uv[0] = s.m_uv.x;
        d.m_uv[1] = 1.0f - s.m_uv.y;
        d.m_uv2[0] = s.m_14[0];
        d.m_uv2[1] = 1.0f - s.m_14[1];
        d.m_color1 = s.m_color1;
        float x = s.m_pos[0];
        float y = s.m_pos[1];
        if (!(g_181e3e0 & 2)) {
            x = x * (1.0f / 640.0f) + -1.0f;
            y = y * (-1.0f / 360.0f) + 1.0f;
        } else {
            x = (x + -640.0f) * (1.0f / 640.0f);
            y = (360.0f - y) * (1.0f / 360.0f);
        }
        d.m_x = x;
        d.m_y = y;
        d.m_z = 0.0f;
        d.m_w = 1.0f;
    }
    Hq_SetPointer(pVertexStream, (uint8_t*)(pVerts + 4));
    Hq_SetPointer(pIndexStream, (uint8_t*)(pIndices + 6));
}

// @func 0x00af90f0
// End_Actual [N assert function]: applies the material pass (constant-buffer lists from the
// colour pool and the material, the vertex stream with the batch's input layout, up to three
// extra textures) or binds the vertex stream directly; binds the index stream (format 0x39,
// primitive type 5), sets the scissor from the clip rectangle when given, draws the indices
// added since Begin_Actual and resets the scissor to the viewport.
void sub_0af90f0(void* pBatch, const Unk_HudTextures* pTextures, const uint32_t* pClip, void* p)
{
    Unk_WindowContext* pWin = (Unk_WindowContext*)pBatch;
    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_DynamicStream* pVertexStream = pWin->m_10;
    Unk_DynamicStream* pIndexStream = pWin->m_18;
    const Hq_Viewport* pView = (const Hq_Viewport*)(p != NULL ? p : g_1512df0);
    const Hq_MaterialInst* pInst = (const Hq_MaterialInst*)pTextures->m_tex[0];
    if (pInst != NULL && pInst->m_mat != NULL) {
        Hq_Technique* pTech = pInst->m_mat->m_08 != NULL ? *pInst->m_mat->m_08 : NULL;
        if (pTech == NULL) {
            RECON_ASSERT(pTech, "pTech", s_file, "End_Actual", 0x1c8);
            pTech = NULL;
        }
        Unk_NgenCbView lists[8];
        sub_0b63b20((Unk_CBufferBindList*)lists);
        const Hq_Material* pMat = ((const Hq_MaterialInst*)pTextures->m_tex[0])->m_mat;
        lists[2].m_count = pMat->m_20;
        lists[2].m_pEntries = (const Unk_CBufferEntry*)pMat->m_28;
        *(uint32_t*)lists[2].pad_10 = pMat->m_30;
        lists[1].m_count = *(const uint32_t*)(g_1a74350 + 0x1240);
        lists[1].m_pEntries = *(const Unk_CBufferEntry* const*)(g_1a74350 + 0x1248);
        *(uint32_t*)lists[1].pad_10 = *(const uint32_t*)(g_1a74350 + 0x1250);

        // Vertex-stream block passed as 'streams' [V rsp+0x80..+0xb4].
        struct
        {
            void*           m_layout;
            uint32_t        m_count;
            void* const*    m_ppBuffers;
            const uint32_t* m_pStrides;
            uint32_t        m_20;
            void*           m_28;
            uint32_t        m_30;
        } streams;
        void* textures[4] = { NULL, NULL, NULL, NULL };
        uint32_t stride = 0x40;
        void* buffers[1];
        streams.m_layout = pWin->m_50;
        streams.m_count = 1;
        buffers[0] = pVertexStream->m_08;
        streams.m_ppBuffers = buffers;
        streams.m_pStrides = &stride;
        streams.m_20 = 0;
        streams.m_28 = NULL;
        streams.m_30 = 0xffffffff;

        int32_t numTextures = 0;
        const Hq_TexSlot* t1 = (const Hq_TexSlot*)pTextures->m_tex[1];
        if (t1 != NULL && t1->m_valid && t1->m_handle != NULL) {
            textures[0] = t1->m_handle;
            sub_0b43ca0(&textures[0]);
            numTextures = 1;
            const Hq_TexSlot* t2 = (const Hq_TexSlot*)pTextures->m_tex[2];
            if (t2 != NULL) {
                textures[1] = t2->m_valid ? t2->m_handle : NULL;
                sub_0b43ca0(&textures[1]);
                numTextures = 2;
                const Hq_TexSlot* t3 = (const Hq_TexSlot*)pTextures->m_tex[3];
                if (t3 != NULL) {
                    textures[2] = t3->m_valid ? t3->m_handle : NULL;
                    sub_0b43ca0(&textures[2]);
                    numTextures = 3;
                }
            }
        }
        // UNRESOLVED: argument 9 is stored as a 32-bit count (declared void* in render.h).
        sub_0b6af60((Unk_NgenMatParam*)pTech, pCtx, lists, NULL, NULL, NULL, NULL, &streams,
                    (void*)(intptr_t)numTextures, numTextures != 0 ? textures : NULL, NULL, NULL);
    } else {
        sub_0b2f490(pCtx, pWin->m_50, 0, pVertexStream->m_08, 0x40, 0, 0, 0xffffffff);
    }
    sub_0b2f670(pCtx, pIndexStream->m_08, 0x39, 0);
    sub_0b2f710(pCtx, 5);

    float scale = g_181a770[0x6f4] ? 1.0f : pView->m_10;
    if (pClip != NULL) {
        // Clip rectangle in 1280x720 pixels -> render-target pixels through the device
        // context's viewport scale (+0xe8a8) and offset (+0xe8b4).
        const Unk_NdgiDeviceContext* pDc = (const Unk_NdgiDeviceContext*)pCtx;
        float sy = pDc->field_e8a8[1];
        float sx = pDc->field_e8a8[0];
        float kx = (sx + sx) / 1280.0f;
        float ky = scale * (sy * -2.0f) / 720.0f;
        int32_t yOffset = (int32_t)((float)pView->m_height * pView->m_14);
        int32_t x0 = (int32_t)((pDc->field_e8b4[0] - sx) + kx * (float)pClip[0]);
        int32_t y0 = (int32_t)((float)yOffset + ((sy + pDc->field_e8b4[1]) + ky * (float)pClip[1]));
        int32_t x1 = (int32_t)(kx * (float)pClip[2]) + x0;
        int32_t y1 = (int32_t)(ky * (float)pClip[3]) + y0;
        sub_0b301b0(pCtx, (uint16_t)x0, (uint32_t)y0, (uint16_t)x1, (uint32_t)y1);
    }
    uint32_t first = pWin->m_48;
    uint8_t* pIndex = Hq_GetPointer(pIndexStream);
    uint32_t count = (uint32_t)Hq_GetIndexByPointerAndAlignedSize(pIndexStream, pIndex, 2) - first;
    if (count != 0)
        sub_0b301c0(pCtx, count, first, 0);
    if (pClip != NULL)
        sub_0b301b0(pCtx, 0, 0, (uint16_t)pView->m_width, pView->m_height);
}
