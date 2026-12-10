// Reconstruction of shared/src/ndlib/render/gui/hud-quad.cpp (TU 1290,
// 0xaf7d50..0xafa60c, 30 functions; the quad builders and texture binding are reconstructed
// here) by render-1.  Path from the TU's unique __FILE__ string (asserts in Begin_Actual and
// End_Actual).
//
// HUD quads: four 0x40-byte vertices (Unk_HudQuad, unk/render.h) built from corners or a
// rectangle, and the texture state (Unk_HudQuadState).  Without an open batch, textures and quads
// are pushed onto the HUD draw queue (g_181db90) as list items.
//
// Not reconstructed (claims released): 0xaf8210..0xaf86a0 (four more builders), Begin_Actual /
// End_Actual and the batch code (0xaf8810, 0xaf8d40, 0xaf90f0, 0xaf95a0), 0xaf9970,
// 0xaf9ab0, 0xaf9d60, 0xaf9f30, 0xafa380, 0xafa3f0 and 0xafa480.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/ndlib-gui.h"   // Unk_HudDrawQueue, g_181db90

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

// @func 0x00af8000
// Axis-aligned quad between corners p0 and p1 with texcoords uv0 / uv1; 'top' colours the p0.y
// edge, 'bottom' the p1.y edge, 'color1' all four corners (48 callers).  Roles INFERRED.
void sub_0af8000(Unk_HudQuad* pQuad, const Unk_HudVec2* p0, const Unk_HudVec2* p1,
                 const Unk_Vec4f* top, const Unk_Vec4f* bottom, const Unk_HudVec2* uv0,
                 const Unk_HudVec2* uv1, const Unk_Vec4f* color1)
{
    Unk_HudVertex* v = pQuad->m_verts;
    SetVertex(&v[0], p0->x, p0->y, top, color1);
    v[0].m_uv = *uv0;
    SetVertex(&v[1], p1->x, p0->y, top, color1);
    v[1].m_uv.x = uv1->x;
    v[1].m_uv.y = uv0->y;
    SetVertex(&v[2], p1->x, p1->y, bottom, color1);
    v[2].m_uv = *uv1;
    SetVertex(&v[3], p0->x, p1->y, bottom, color1);
    v[3].m_uv.x = uv0->x;
    v[3].m_uv.y = uv1->y;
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
    SetVertex(&v[0], x0, y0, color0, color1);
    v[0].m_uv = pRect->m_uv0;
    SetVertex(&v[1], x1, y0, color0, color1);
    v[1].m_uv.x = pRect->m_uv1.x;
    v[1].m_uv.y = pRect->m_uv0.y;
    SetVertex(&v[2], x1, y1, color0, color1);
    v[2].m_uv = pRect->m_uv1;
    SetVertex(&v[3], x0, y1, color0, color1);
    v[3].m_uv.x = pRect->m_uv0.x;
    v[3].m_uv.y = pRect->m_uv1.y;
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
void sub_0af9ce0(Unk_HudQuadState* pState, void* tex0, void* tex1, const Unk_Vec4f* pColor)
{
    Unk_HudTextures textures;
    sub_0af8800(&textures, tex0, tex1, NULL, NULL);
    sub_0af9830(pState, &textures, pColor);
}

// @func 0x00af9d10
// Sets the texture resolved from 'p' (sub_0af6800, then sub_0af6920; no NULL test) (35 callers).
void sub_0af9d10(Unk_HudQuadState* pState, void* p, const Unk_Vec4f* pColor)
{
    void* tex = sub_0af6920(sub_0af6800(p));
    Unk_HudTextures textures;
    sub_0af8800(&textures, tex, NULL, NULL, NULL);
    sub_0af9830(pState, &textures, pColor);
}
