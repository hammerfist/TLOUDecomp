// t1ps4/src/game/menu/control-clip.cpp (TU 379, 0x304270..0x3082b3, 34 functions).
// Path: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/
// control-clip.cpp' (Draw 0x306810, Update 0x307810).
// Reconstruction by o55-gmenu-2.
//
// The "clip" menu control: a page of clips (0x100-byte records found with
// LookupPointerOrDefault(control id)), each drawn as a textured / text item whose state comes
// from the menu data source.  The control (vtable vt_14a7f50) derives from Control
// (menucontrol.cpp); it is built by CreateControl (0x3197f0) through the constructor 0x304420.
// Strings: 'clip menu control has undefined id', 'clip page id %s not found', 'Too many menu clips
// on a single page' (kMaxMenuClips = 0x80), 'g_menuClipLayoutCache'.  Types live in
// unk/game-menu.h.  Every role below is INFERRED unless an assert string names it.
//
// The layout, input and rendering paths below use the cached selection pair.
// Rendering supports two special material IDs, ordinary and nine-slice quads,
// and a separately inset text box. The remaining mode names are inferred.
//
// The layout sentinels 10000 / 20000 / 30000 are the constants the code compares against;
// their meaning (relative to the far edge / parent edge / automatic size) is INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <float.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/camera.h"          // Unk_Vec2f
#include "unk/game-menu.h"
#include "unk/game-hud.h"
#include "unk/render.h"          // Unk_Vec4f, Unk_HudTexRef, sub_0af6920
#include "unk/script.h"          // LookupPointerOrDefault
#include "unk/state-script.h"    // g_1642b90, sub_0776d40
#include "unk/text.h"            // g_1a89460, sub_0be50f0
#include "unk/startup.h"         // g_156a480, Unk_AllocContext
#include "unk/corelib-memory.h"  // operator new[](size, const Unk_AllocContext*)
#include "unk/ndlib-gui.h"       // g_181db90, Unk_HudDrawItem, sub_0bac140

#define CONTROL_CLIP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/control-clip.cpp"

// Layout cache of the control being drawn (bss of this TU).
Unk_MenuClipLayout* g_158d348;
Control*            g_158d350;
int32_t             g_158d358;
Control*            g_158d360;

// Forward declaration for the draw-item submission path.
void sub_0304880(const Unk_MenuDrawItem* pItem, const Unk_MenuDrawCtx* pCtx, Unk_WindowContext* pWin);

// .data of this TU, initial value 4 [V 0x151b7c8]; set to 4 by vf_88, read by sub_0304880.
static int32_t g_151b7c8 = 4;

// @func 0x00304270
Control* sub_0304270()
{
    return g_158d360;
}

// @func 0x00304280
// True when all four components are zero.
bool sub_0304280(Unk_Vec4f v)
{
    return v.m[0] == 0.0f && v.m[1] == 0.0f && v.m[2] == 0.0f && v.m[3] == 0.0f;
}

// @func 0x003042c0
Unk_MenuRect sub_03042c0(Unk_Vec2f pos, Unk_Vec2f size)
{
    return Unk_MenuRect(pos.x, pos.y, size.x, size.y);
}

// @func 0x003042d0
// (1 - t) * a + t * b per component.
Unk_Vec4f sub_03042d0(const Unk_Vec4f* a, const Unk_Vec4f* b, float t)
{
    Unk_Vec4f r;
    r.m[0] = (1.0f - t) * a->m[0] + t * b->m[0];
    r.m[1] = (1.0f - t) * a->m[1] + t * b->m[1];
    r.m[2] = (1.0f - t) * a->m[2] + t * b->m[2];
    r.m[3] = (1.0f - t) * a->m[3] + t * b->m[3];
    return r;
}

// @func 0x00304310
// (1 - t) * a + t * b on the four lanes at once.
Unk_MenuRect sub_0304310(const Unk_MenuRect& a, const Unk_MenuRect& b, float t)
{
    Unk_MenuRect r;
    __m128 v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(1.0f - t), _mm_loadu_ps(&a.x)),
                          _mm_mul_ps(_mm_set1_ps(t), _mm_loadu_ps(&b.x)));
    _mm_storeu_ps(&r.x, v);
    return r;
}

// @func 0x00304340
// Collects the non-zero data-source keys of a clip (texture, text, +0xf8, name) and removes
// duplicates.  Returns the number of keys.
// Original bug kept: the removal loop copies downwards from the end (ids[k - 1] = ids[k]),
// which overwrites the entries between the duplicate and the end with the last key.
int sub_0304340(const Unk_MenuClip* pClip, uint32_t* ids)
{
    int n = 0;
    if (pClip->m_texId)
        ids[n++] = pClip->m_texId;
    if (pClip->m_textId)
        ids[n++] = pClip->m_textId;
    if (pClip->m_f8)
        ids[n++] = pClip->m_f8;
    if (pClip->m_nameId)
        ids[n++] = pClip->m_nameId;

    int count = n;
    for (int i = n - 1; i >= 0; --i)
    {
        for (int j = i - 1; j >= 0; --j)
        {
            if (ids[i] == ids[j])
            {
                for (int k = count - 1; k > i; --k)
                    ids[k - 1] = ids[k];
                --count;
                break;
            }
        }
    }
    return count;
}

// @func 0x00304420
Unk_14a7f50::Unk_14a7f50(uint32_t id, Unk_MenuDataSource* pDataSource, int a)
    : Control(id, pDataSource, a)
{
    Unk_ClipSel none = { -1, -1 };
    m_sel = none;     // +0xb4 is stored before +0xac [V 0x30443c]
    m_prev = none;
    m_bc = (int32_t)0xc0000000;
    m_c0 = false;
}

// @func 0x00304470
// Resolves the position sentinels of p (x, y) against the rectangle r.
void sub_0304470(float* p, const Unk_MenuRect* r)
{
    if (p[0] == 20000.0f || p[0] == 30000.0f)
        p[0] = r->x;
    else if (p[0] == 10000.0f)
        p[0] = r->x + r->w;

    if (p[1] == 20000.0f || p[1] == 30000.0f)
        p[1] = r->y;
    else if (p[1] == 10000.0f)
        p[1] = r->y + r->h;
}

// @func 0x003044f0
// Resolves the sentinels of a rectangle against the parent rectangle; an automatic size
// (30000) becomes the larger of the texture size and the text size.
void sub_03044f0(Unk_MenuRect* r, const Unk_MenuDrawItem* pItem, const Unk_MenuDrawCtx* pCtx,
                 const Unk_MenuRect* pParent)
{
    if (r->x == 20000.0f || r->x == 30000.0f)
        r->x = pParent->x;
    else if (r->x == 10000.0f)
        r->x = pParent->x + pParent->w;

    if (r->y == 20000.0f || r->y == 30000.0f)
        r->y = pParent->y;
    else if (r->y == 10000.0f)
        r->y = pParent->y + pParent->h;

    if (r->w == 10000.0f || r->w == 20000.0f)
        r->w = pParent->w;
    if (r->h == 10000.0f || r->h == 20000.0f)
        r->h = pParent->h;

    if (r->w == 30000.0f || r->h == 30000.0f)
    {
        float texW = 0.0f;
        float texH = 0.0f;
        // UNRESOLVED: only the low dword of the texture reference's first field is tested
        // (cmp dword [item+0x20], 0).
        if ((uint32_t)(uintptr_t)pItem->m_tex.m_table != 0)
        {
            const void* pTex = sub_0af6920(pItem->m_tex);
            if (pTex)
            {
                Unk_MenuSize size = sub_032c5e0(pTex);
                texW = size.x * pItem->m_uv.m[2];
                texH = size.y * pItem->m_uv.m[3];
            }
        }

        float textW = 0.0f;
        float textH = 0.0f;
        if (pItem->m_text)
        {
            float wrap = r->w == 30000.0f ? 0.0f : r->w;
            Unk_MenuSize size = sub_031ce40(pCtx->m_00, &pItem->m_textColor, pItem->m_text, wrap,
                                            pItem->m_c0, false);
            textW = size.x;
            textH = size.y;
        }

        if (r->w == 30000.0f)
            r->w = texW > textW ? texW : textW;
        if (r->h == 30000.0f)
            r->h = texH > textH ? texH : textH;
    }
}

// @func 0x003046d0
// Fits a texture of size (width, height) * scale into r keeping its aspect ratio.
// mode 0: r unchanged; 1: keep the width; 2: keep the height; 3: whichever fits.
// rotated swaps the texture's width and height.
Unk_MenuRect sub_03046d0(const Unk_MenuRect* r, const Unk_MenuRect* pScale, const void* pTex,
                         const uint32_t* pSize, int mode, bool rotated)
{
    float x = r->x;
    if (mode == 0)
        return *r;

    float y = r->y;
    float w = r->w;
    float h = r->h;

    float texW;
    float texH;
    if (pSize)
    {
        // UNRESOLVED: pSize points at a record whose +0x14 / +0x18 hold the size.
        // The unsigned values are converted through 64 bits (vcvtsi2ss rax) [V 0x304710].
        texW = (float)(int64_t)pSize[5];
        texH = (float)(int64_t)pSize[6];
    }
    else if (pTex)
    {
        Unk_MenuSize size = sub_032c5e0(pTex);
        texW = size.x;
        texH = size.y;
    }
    else
    {
        texW = 0.0f;
        texH = 0.0f;
    }
    texW *= pScale->w;
    texH *= pScale->h;

    float a = rotated ? texH : texW;
    float b = rotated ? texW : texH;
    if (a * b > FLT_MIN)
    {
        float aspect = b / a;
        float newW;
        switch (mode)
        {
        case 3:
            if (w > 0.0f && aspect > h / w)
            {
                newW = h / aspect;
                goto fitWidth;
            }
            // fall through
        case 1:
        {
            float newH = w * aspect;
            y = y + (r->h - newH) * 0.5f;
            h = newH;
            break;
        }
        case 2:
            newW = h / aspect;
        fitWidth:
            x = x + (r->w - newW) * 0.5f;
            w = newW;
            break;
        }
    }
    return Unk_MenuRect(x, y, w, h);
}

// @func 0x00305230
// Fills the draw item of one clip.  alt selects the clip's second ("alt") values; t blends
// from the normal values towards them.  The parent rectangle is advanced past the clip.
void sub_0305230(float t, Unk_MenuDrawItem* pItem, const Unk_MenuDrawCtx* pCtx,
                 const Unk_MenuClip* pClip, int index, Unk_MenuDataSource* pDs,
                 Unk_MenuClipParent* pParent, bool alt)
{
    pItem->m_90 = pClip->m_70;
    pItem->m_a0 = pClip->m_6c;
    pItem->m_a4 = pClip->m_f8;
    pItem->m_index = index;

    const Unk_Vec4f* pRect = &pClip->m_rect;
    if (alt && !sub_0304280(pClip->m_altRect))
        pRect = &pClip->m_altRect;
    Unk_Vec4f rect = *pRect;
    pItem->m_rect = Unk_MenuRect(rect.m[0], rect.m[1], rect.m[2], rect.m[3]);
    pItem->m_c0 = rect.m[2] != 30000.0f && pClip->m_80;

    const uint32_t* pTexId;
    if (alt && pClip->m_altTexId)
    {
        static const Unk_Vec4f kDefaultUv = { { 0.0f, 0.0f, 1.0f, 1.0f } };
        pItem->m_uv = sub_0304280(pClip->m_altUv) ? kDefaultUv : pClip->m_altUv;
        pItem->m_a8 = pClip->m_cc;
        pItem->m_b0 = pClip->m_d4;
        pTexId = &pClip->m_altTexId;
    }
    else
    {
        Unk_Vec4f uv = pClip->m_uv;
        pItem->m_uv = uv;
        pItem->m_a8 = pClip->m_50;
        pItem->m_b0 = pClip->m_58;
        pTexId = &pClip->m_texId;
    }

    if (*pTexId)
    {
        pItem->m_tex = sub_0af6800((void*)pTexId);
        if (alt && pClip->m_altF4 != 0.0f)
            pItem->m_bc = pClip->m_altF4 * t + (1.0f - t) * pClip->m_68;
        else
            pItem->m_bc = pClip->m_68;
    }

    Unk_Vec4f color;
    if (sub_0304280(pClip->m_altColor))
        color = pClip->m_color;
    else if (pClip->m_altTexId)
        color = alt ? pClip->m_altColor : pClip->m_color;
    else
        color = sub_03042d0(&pClip->m_color, &pClip->m_altColor, t);
    Unk_Vec4 c = sub_0337670(color);
    sub_031aac0(&pItem->m_color, &c);
    Unk_MenuColorXform xform(pParent->m_xform);
    sub_031ac90(&xform, &pItem->m_color);
    pItem->m_color = xform;

    uint32_t textId = 0;
    if (alt)
        textId = pClip->m_altTextId;
    if (!textId)
        textId = pClip->m_textId;
    if (textId)
    {
        pItem->m_text = sub_0be50f0(&g_1a89460, textId);

        Unk_Vec4f textColor;
        if (sub_0304280(pClip->m_altTextColor))
            textColor = pClip->m_textColor;
        else
            textColor = sub_03042d0(&pClip->m_textColor, &pClip->m_altTextColor, t);
        Unk_Vec4 tc = sub_0337670(textColor);
        sub_031aac0(&pItem->m_textColor, &tc);

        float f = pClip->m_64;
        if (pClip->m_altF0 != 0.0f)
            f = pClip->m_altF0 * t + (1.0f - t) * f;
        pItem->m_textColor.m[0] = f;
        if (alt)
            pItem->m_textColor.m[6] = 1.0f;

        Unk_MenuColorXform textXform(pParent->m_xform);
        sub_031ac90(&textXform, &pItem->m_textColor);
        pItem->m_textColor = textXform;
    }

    uint32_t ids[4];
    int n = sub_0304340(pClip, ids);
    for (int i = 0; i < n; i++)
        pDs->vf_188(ids[i], pItem);

    pItem->m_c0 = pItem->m_c0 && pItem->m_rect.w != 30000.0f;

    if (sub_0304280(pClip->m_altRect))
    {
        sub_03044f0(&pItem->m_rect, pItem, pCtx, &pParent->m_rect);
        pParent->m_rect = pItem->m_rect;
        return;
    }

    // The normal and the alt rectangle, resolved separately and blended.  (The clip rectangle
    // is read through the rectangle type: 16-byte copies [V 0x3057ef].)
    Unk_MenuRect a;
    Unk_MenuRect b;
    if (alt)
    {
        a = *(const Unk_MenuRect*)&pClip->m_rect;
        b = pItem->m_rect;
    }
    else
    {
        a = pItem->m_rect;
        b = *(const Unk_MenuRect*)&pClip->m_rect;
    }
    sub_03044f0(&a, pItem, pCtx, &pParent->m_rect);
    sub_03044f0(&b, pItem, pCtx, &pParent->m_rect);
    pItem->m_rect = sub_0304310(a, b, t);

    float top = a.y < b.y ? a.y : b.y;
    float bottomA = a.y + a.h;
    float bottomB = b.y + b.h;
    float bottom = bottomA > bottomB ? bottomA : bottomB;
    pParent->m_rect.x = a.x;
    pParent->m_rect.w = a.w;
    pParent->m_rect.y = top;
    pParent->m_rect.h = bottom - top;
}

// @func 0x00305930
// True when the data source reports state 0 for any key of the clip.
bool sub_0305930(const Unk_MenuClip* pClip, int index, Unk_MenuDataSource* pDs)
{
    uint32_t ids[4];
    int n = sub_0304340(pClip, ids);
    for (int i = 0; i < n; i++)
    {
        if (pDs->vf_160(ids[i], index) == 0)
            return true;
    }
    return false;
}

// @func 0x003059a0
// True when the data source reports a state other than 1 for any key of the clip.
bool sub_03059a0(const Unk_MenuClip* pClip, int index, Unk_MenuDataSource* pDs)
{
    uint32_t ids[4];
    int n = sub_0304340(pClip, ids);
    for (int i = 0; i < n; i++)
    {
        if (pDs->vf_160(ids[i], index) != 1)
            return true;
    }
    return false;
}

// @func 0x00305a10
// True when the clip is selectable, no key is in state 0 and vf_168 accepts every key.
bool sub_0305a10(const Unk_MenuClip* pClip, int index, Unk_MenuDataSource* pDs)
{
    if (!pClip->m_81)
        return false;
    if (sub_0305930(pClip, index, pDs))
        return false;

    uint32_t ids[4];
    int n = sub_0304340(pClip, ids);
    for (int i = 0; i < n; i++)
    {
        if (!pDs->vf_168(ids[i], index))
            return false;
    }
    return true;
}

// @func 0x00305ad0
bool sub_0305ad0(const Unk_MenuRect* r, Unk_Vec2f p)
{
    if (!(p.x >= r->x))
        return false;
    if (!(r->x + r->w >= p.x))
        return false;
    if (!(p.y >= r->y))
        return false;
    return r->y + r->h >= p.y;
}

// @func 0x00305b10
// Index of the clip whose name is id, or -1.
int sub_0305b10(uint32_t id, const Unk_MenuClipPage* pPage)
{
    for (int i = 0; i < pPage->m_count; i++)
    {
        if (pPage->m_clips[i].m_nameId == id)
            return i;
    }
    return -1;
}

// INFERRED helper (inlined): clamp to [0, 1] as compiled at 0x305dbe.
static inline float Clamp01(float t)
{
    return t > 1.0f ? 1.0f : (0.0f <= t ? t : 0.0f);
}

// @func 0x00305b50
// Draws one clip (a clip without the +0xf8 key): skipped while a key is in state 0 or the linked
// clip is not in state 1; blends towards the alt values over 0.1 * 300 frames after the
// selection reached (or left) it; records the clip's rectangle in the layout cache when it is
// selectable.
void Unk_14a7f50::sub_0305b50(void* pUnused, const Unk_MenuDrawCtx* pCtx, int clip, int index,
                              Unk_MenuClipParent* pParent, const Unk_MenuClipPage* pPage)
{
    const Unk_MenuClip* pClip = &pPage->m_clips[clip];
    Unk_MenuDataSource* pDs = ((const Unk_14a7f50*)this)->GetDataSource();
    if (sub_0305930(pClip, index, pDs))
        return;

    int link = -1;
    if (pClip->m_linkId)
    {
        link = sub_0305b10(pClip->m_linkId, pPage);
        if (link != -1 && sub_03059a0(&pPage->m_clips[link], index, pDs))
            return;
    }

    bool on = false;
    float t = 0.0f;
    if (m_08)
    {
        bool linked = link != -1 && !pClip->m_81;
        if ((m_sel.m_clip == clip && m_sel.m_index == index)
            || (linked && link == m_sel.m_clip && m_sel.m_index == index))
        {
            on = true;
            t = Clamp01((float)(int32_t)(g_156a480->field_130 - m_bc) / 300.0f / 0.1f);
        }
        else if ((m_prev.m_clip == clip && m_prev.m_index == index)
                 || (linked && link == m_prev.m_clip && m_prev.m_index == index))
        {
            t = 1.0f - Clamp01((float)(int32_t)(g_156a480->field_130 - m_bc) / 300.0f / 0.1f);
        }
    }

    uint32_t ids[4];
    if (link != -1)
    {
        int n = sub_0304340(&pPage->m_clips[link], ids);
        for (int i = 0; i < n; i++)
        {
            if (pDs->vf_178(ids[i], index, on) != on)
            {
                t = on ? 0.0f : 1.0f;
                on = !on;
                break;
            }
        }
    }
    int n = sub_0304340(pClip, ids);
    for (int i = 0; i < n; i++)
    {
        if (pDs->vf_178(ids[i], index, on) != on)
        {
            t = on ? 0.0f : 1.0f;
            on = !on;
            break;
        }
    }

    Unk_MenuDrawItem item;
    sub_0305230(t, &item, pCtx, pClip, index, pDs, pParent, on);
    sub_0304880(&item, pCtx, pParent->m_pWin);

    if (g_158d358 < 0x80 && sub_0305a10(pClip, index, pDs))
    {
        int i = g_158d358++;
        g_158d348[i].m_rect = *(const Unk_Vec4f*)&pParent->m_rect;
        g_158d348[i].m_clip = (int16_t)clip;
        g_158d348[i].m_index = (int16_t)index;
    }
}

// @func 0x00306180
// The clip page of a control id, with the two log messages.  The '%s' argument is "" in this
// build (the id-to-string conversion is compiled out [I]).
const Unk_MenuClipPage* sub_0306180(uint32_t id)
{
    if (id)
    {
        const Unk_MenuClipPage* pPage = (const Unk_MenuClipPage*)LookupPointerOrDefault(id, NULL);
        if (pPage)
            return pPage;
        sub_0776d40(&g_1642b90, "clip page id %s not found\n", "");
    }
    else
    {
        sub_0776d40(&g_1642b90, "clip menu control has undefined id\n");
    }
    return NULL;
}

// @func 0x00306810
// Draws the clips of the page and rebuilds the layout cache (kMaxMenuClips = 0x80 entries).
// Without a window context the draw is queued as a HUD item of type 0x3045.
void Unk_14a7f50::Draw(Unk_WindowContext* pWin, const Unk_MenuDrawCtx* pCtx)
{
    if (!m_id)
    {
        sub_0776d40(&g_1642b90, "clip menu control has undefined id\n");
        return;
    }
    const Unk_MenuClipPage* pPage = (const Unk_MenuClipPage*)LookupPointerOrDefault(m_id, NULL);
    if (!pPage)
    {
        sub_0776d40(&g_1642b90, "clip page id %s not found\n", "");
        return;
    }
    if (g_15d1a02 && m_id == 0x839c6fdb)
        return;

    RECON_ASSERTF(pPage->m_count <= 0x80, "pClipArray->m_count <= kMaxMenuClips", CONTROL_CLIP_FILE,
                  "Draw", 0x3a9, "Too many menu clips on a single page, the limit is currently %i",
                  0x80);

    if (pWin)
    {
        sub_0bac140(pWin);
    }
    else
    {
        // Inlined HudDrawQueue::PushItem (hud-draw-queue.h) of a marker item, type 0x3045.
        Unk_HudListNode zero = { NULL, NULL };
        Unk_HudDrawItem* pItem = (Unk_HudDrawItem*)g_181db90.m_arena.Allocate(0x18, 0x10);
        RECON_ASSERTF(pItem, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h",
                      "PushItem", 0xcc, "HudDrawQueue is out of space");
        *(Unk_HudListNode*)pItem = zero;
        pItem->m_type = 0x3045;
        Unk_HudListNode* pLast = g_181db90.m_list.m_prev;
        pItem->m_next = pLast->m_next;
        pItem->m_prev = pLast;
        pLast->m_next->m_prev = pItem;
        pItem->m_prev->m_next = pItem;
    }

    if (!g_158d348)
    {
        Unk_AllocContext context = { 0x13 };
        g_158d348 = new (&context) Unk_MenuClipLayout[0x80];
    }

    g_158d360 = this;
    int32_t savedCount = g_158d358;
    Control* pSavedOwner = g_158d350;
    g_158d358 = 0;
    g_158d350 = NULL;

    Unk_MenuClipParent parent;
    parent.m_rect = Unk_MenuRect(0.0f, 0.0f, 0.0f, 0.0f);
    parent.m_xform.m[4] = pCtx->m_xform.m[4];
    parent.m_xform.m[8] = pCtx->m_xform.m[8];
    parent.m_xform.m[9] = pCtx->m_xform.m[9];
    parent.m_pWin = pWin;

    int count = pPage->m_count;
    for (int i = 0; i < count;)
    {
        if (pPage->m_clips[i].m_f8)
        {
            sub_03061e0(NULL, pCtx, pPage, &i, &parent);
        }
        else
        {
            sub_0305b50(NULL, pCtx, i, 0, &parent, pPage);
            i++;
        }
    }

    if (pSavedOwner == this || g_158d358 > 0)
    {
        g_158d350 = this;
    }
    else
    {
        g_158d350 = pSavedOwner;
        g_158d358 = savedCount;
    }
    g_158d360 = NULL;
}

// @func 0x00307e30
// True when the data source refuses (vf_198, 6) a key of the selected clip.
bool Unk_14a7f50::vf_70()
{
    if (!m_08)
        return false;
    if (m_sel.m_clip == -1 || m_sel.m_index == -1)
        return false;

    const Unk_MenuClipPage* pPage = sub_0306180(m_id);
    if (!pPage)
        return false;
    if (m_sel.m_clip >= pPage->m_count)
        return false;

    Unk_MenuDataSource* pDs = GetDataSource();
    uint32_t ids[4];
    int n = sub_0304340(&pPage->m_clips[m_sel.m_clip], ids);
    if (n <= 0)
        return false;

    bool refused = false;
    for (int i = 0; i < n; i++)
    {
        if (!pDs->vf_198(ids[i], m_sel.m_index < 0 ? 0 : m_sel.m_index, 6))
            refused = true;
    }
    return refused;
}

// @func 0x00307fa0
// True when any clip of the page is selectable for index 0.
bool Unk_14a7f50::vf_58()
{
    const Unk_MenuClipPage* pPage = sub_0306180(m_id);
    if (!pPage)
        return false;
    // Q14: The first-index test is inlined in the page walk.
    auto selectable = [](const Unk_MenuClip* pClip, Unk_MenuDataSource* pDs) {
        if (!pClip->m_81)
            return false;
        if (sub_0305930(pClip, 0, pDs))
            return false;

        uint32_t ids[4];
        int n = sub_0304340(pClip, ids);
        for (int i = 0; i < n; i++)
        {
            if (!pDs->vf_168(ids[i], 0))
                return false;
        }
        return true;
    };
    for (int i = 0; i < pPage->m_count; i++)
    {
        if (selectable(&pPage->m_clips[i], ((const Unk_14a7f50*)this)->GetDataSource()))
            return true;
    }
    return false;
}

// @func 0x00308140
// Bit mask of the directions in which the selection can move (bits 2, 1, 4, 3).
int Unk_14a7f50::vf_60()
{
    int clip = -1;
    int index = -1;
    int mask = 0;
    if (sub_0306fe0(1, 0, false, &clip, &index))
        mask |= 4;
    if (sub_0306fe0(-1, 0, false, &clip, &index))
        mask |= 2;
    if (sub_0306fe0(0, 1, false, &clip, &index))
        mask |= 0x10;
    if (sub_0306fe0(0, -1, false, &clip, &index))
        mask |= 8;
    return mask;
}

// @func 0x00308210
void Unk_14a7f50::vf_80()
{
    Unk_ClipSel none = { -1, -1 };
    m_sel = none;
}

// @func 0x00308220
void Unk_14a7f50::vf_88()
{
    g_151b7c8 = 4;
}

// @func 0x00308230
bool Unk_14a7f50::vf_18()
{
    if (sub_0338390()->m_60 == 0xffff)
        return true;
    return sub_0338390()->m_60 == 0;
}

// @func 0x00308270 sym=_ZN11Unk_14a7f50D2Ev
// @func 0x00308280 sym=_ZN11Unk_14a7f50D0Ev
Unk_14a7f50::~Unk_14a7f50()
{
}

// @func 0x003082a0
Unk_MenuSize Unk_14a7f50::vf_48(const Unk_MenuDrawCtx* pCtx)
{
    return Unk_MenuSize(0.0f, 0.0f);
}

// @func 0x003082b0
// menucontrol.h inline virtual of Control (the base vtable vt_14ad6e0 and every control vtable
// point here); this TU's copy is the one the linker kept.  Return type UNRESOLVED (xor eax, eax).
int Control::vf_68()
{
    return 0;
}


// @func 0x00306bc0
// [I] Distance between successive copies of a repeated data-source group.
// Start at the selected clip, walk to the last matching key, wrap to the
// first matching key and resolve the selected clip once more.
__m128 sub_0306bc0(const Unk_MenuClipPage* page, int clip)
{
    if (!page || clip >= page->m_count) return _mm_setzero_ps();
    const Unk_MenuClip* clips = page->m_clips;
    uint32_t key = clips[clip].m_f8;
    if (!key) return _mm_setzero_ps();
    const float* original = clips[clip].m_rect.m;
    auto resolve = [](float input, float base, float size) {
        if (input == 20000.f || input == 30000.f) return base;
        if (input == 10000.f) return base + size;
        return input;
    };
    float x0 = resolve(original[0],0,1), y0 = resolve(original[1],0,1);
    float x = x0, y = y0;
    float w = original[2] < 10000.f ? original[2] : 1.f;
    float h = original[3] < 10000.f ? original[3] : 1.f;
    auto advance = [&](int i) {
        const float* r = clips[i].m_rect.m;
        x = resolve(r[0], x, w);
        y = resolve(r[1], y, h);
        if (r[2] < 10000.f) w = r[2];
        if (r[3] < 10000.f) h = r[3];
    };
    for (int i=clip+1; i<page->m_count && clips[i].m_f8==key; ++i) advance(i);
    int first=clip;
    while (first>0 && clips[first-1].m_f8==key) --first;
    for (int i=first; i<clip; ++i) advance(i);
    return _mm_setr_ps(resolve(original[0],x,w)-x0,resolve(original[1],y,h)-y0,0,0);
}


// @func 0x00306fe0
bool Unk_14a7f50::sub_0306fe0(int dx, int dy, bool wrap, int* pClip, int* pIndex)
{
    *pClip = *pIndex = -1;
    if (g_158d350 != this || !g_158d358) return false;
    if (!m_id) {
        sub_0776d40(&g_1642b90, "clip menu control has undefined id\n");
        return false;
    }
    const auto* page = (const Unk_MenuClipPage*)LookupPointerOrDefault(m_id, NULL);
    if (!page) {
        sub_0776d40(&g_1642b90, "clip page id %s not found\n", "");
        return false;
    }
    auto* ds = ((const Unk_14a7f50*)this)->GetDataSource();
    Unk_Vec4f origin = {};
    if (m_sel.m_clip >= 0 && m_sel.m_index >= 0 && m_sel.m_clip < page->m_count) {
        for (int i=0; i<g_158d358; ++i) {
            const auto& entry = g_158d348[i];
            if (entry.m_clip==m_sel.m_clip && entry.m_index==m_sel.m_index) {
                origin = entry.m_rect;
                break;
            }
        }
    }

    uint32_t key = 0;
    auto accept = [&](int clip, int index) {
        *pClip = clip;
        *pIndex = index;
        return true;
    };
    if (m_sel.m_clip!=-1 && m_sel.m_index!=-1) {
        const auto& current = page->m_clips[m_sel.m_clip];
        key = current.m_f8;
        if (key) {
            __m128 step = sub_0306bc0(page,m_sel.m_clip);
            int count = current.m_fc;
            int supplied = ds->vf_158(key);
            if (supplied>=0) count = supplied;
            if (step[1]*dy>0 || step[0]*dx>0) {
                for (int j=m_sel.m_index+1; j<count; ++j)
                    if (ds->vf_180(key,j)) return accept(m_sel.m_clip,j);
            } else if ((step[1]*dy<0 || step[0]*dx<0) && m_sel.m_index>0) {
                // [V 0x3077d5] Backward traversal does not query vf_180.
                return accept(m_sel.m_clip,m_sel.m_index-1);
            }
        }
    }

    // Score projected top-left displacements, rejecting nonoverlapping rows
    // or columns for single-axis motion. The most negative score wraps.
    __m128 dir = _mm_setr_ps((float)dx,(float)dy,0,0);
    dir = UnkV_NormalizeOr(dir,UnkV_Dot3(dir,dir),_mm_setzero_ps());
    float nearest = __FLT_MAX__, lowest = __FLT_MAX__;
    int forward = -1, opposite = -1;
    const float* a = origin.m;
    for (int i=0; i<g_158d358; ++i) {
        const auto& entry = g_158d348[i];
        if (entry.m_clip<0 || entry.m_index<0 || entry.m_clip>=page->m_count) continue;
        const float* r = entry.m_rect.m;
        if (!dx && dy && (r[0]>=a[0]+a[2] || a[0]>=r[0]+r[2])) continue;
        if (dx && !dy && (r[1]>=a[1]+a[3] || a[1]>=r[1]+r[3])) continue;
        if (entry.m_clip==m_sel.m_clip && entry.m_index==m_sel.m_index) continue;
        if (key && page->m_clips[entry.m_clip].m_f8==key) continue;
        float score = UnkV_Dot3(dir,_mm_setr_ps(r[0]-a[0],r[1]-a[1],0,0))[0];
        if (score>=0 && score<nearest) { nearest=score; forward=i; }
        if (score<lowest) { lowest=score; opposite=i; }
    }
    int result = forward==-1 && wrap ? opposite : forward;
    if (result!=-1) return accept(g_158d348[result].m_clip,g_158d348[result].m_index);
    if (key && wrap) {
        int count = page->m_clips[m_sel.m_clip].m_fc;
        int supplied = ds->vf_158(key);
        if (supplied>=0) count = supplied;
        __m128 step = sub_0306bc0(page,m_sel.m_clip);
        if (step[1]*dy>0 || step[0]*dx>0) return accept(m_sel.m_clip,0);
        if (step[1]*dy<0 || step[0]*dx<0) return accept(m_sel.m_clip,count-1);
    }
    return false;
}


// Shared across repeated groups in this TU. [V 0x30636e, 0x306389]
static float g_151b7cc = 1.0f;
static int g_151b7d0 = -1;
static float g_158d368;

// @func 0x003061e0
void Unk_14a7f50::sub_03061e0(void*, const Unk_MenuDrawCtx* ctx, const Unk_MenuClipPage* page,
                              int* pClip, Unk_MenuClipParent* parent)
{
    auto* ds = ((const Unk_14a7f50*)this)->GetDataSource();
    const auto& initial = page->m_clips[*pClip];
    uint32_t key = initial.m_f8;
    int capacity = initial.m_fc;
    int count = ds->vf_158(key);
    if (count < 0) count = capacity;
    int clip = *pClip, limit = page->m_count;
    int previous = -1;
    int end = clip;
    while (end < limit) {
        if (end == m_prev.m_clip) previous = m_prev.m_index;
        if (page->m_clips[end].m_f8 != key) break;
        ++end;
    }
    int selected = m_sel.m_clip >= clip && m_sel.m_clip < end ? m_sel.m_index : -1;
    int first = selected - capacity/2;
    if (first + capacity > count) first = count - capacity;
    if (first < 0) first = 0;
    int last = first + capacity - 1;
    if (last > count-1) last = count-1;

    float offset = 0, progress = 0;
    if (selected != -1) {
        float height = g_151b7cc;
        if (previous == -1 || g_151b7d0 == -1) {
            g_151b7d0 = first;
            g_158d368 = 0;
            g_151b7cc = 1;
        } else if (first != g_151b7d0) {
            g_158d368 = first > g_151b7d0 ? height : -height;
            g_151b7d0 = first;
        }
        if (previous != -1) {
            float dt;
            __builtin_memcpy(&dt, (const char*)g_156a480 + 0x138, sizeof(dt));
            float remaining = __builtin_fabsf(g_158d368) + height * (dt / -0.1f);
            float sign = g_158d368 < 0 ? -1.f : (g_158d368 == 0 ? 0.f : 1.f);
            offset = g_158d368 = sign * (remaining < 0 ? 0.f : remaining);
            parent->m_rect.y += offset;
            progress = 1.0f - Clamp01(__builtin_fabsf(offset) / height);
        }
    }

    int next = clip + 1;
    for (int index=first; index<=last; ++index) {
        if (!ds->vf_180(key,index)) continue;
        if (progress < 1.f) {
            bool edge = (offset<0 && index==first) || (offset>0 && index==last);
            parent->m_xform.m[4] = edge ? Clamp01((progress-0.75f)*4.f) : ctx->m_xform.m[4];
        }
        float bottom = parent->m_rect.y + parent->m_rect.h;
        next = *pClip;
        while (next<limit && page->m_clips[next].m_f8==key) {
            sub_0305b50(nullptr,ctx,next,index,parent,page);
            ++next;
        }
        if (index==first) {
            float delta = parent->m_rect.y + parent->m_rect.h - bottom;
            g_151b7cc = delta < 1.f ? 1.f : delta;
        }
    }
    parent->m_rect.y -= offset;
    parent->m_xform.m[4] = ctx->m_xform.m[4];
    *pClip = next;
}


// @func 0x00307810
// Update [N]. Keep the selection if still cached, otherwise ask the data
// source for an initial selection. Navigation only starts after neutral input.
void Unk_14a7f50::vf_30(void* input)
{
    if (!m_id) {
        sub_0776d40(&g_1642b90, "clip menu control has undefined id\n");
        return;
    }
    const auto* page = (const Unk_MenuClipPage*)LookupPointerOrDefault(m_id, NULL);
    if (!page) {
        sub_0776d40(&g_1642b90, "clip page id %s not found\n", "");
        return;
    }
    g_158d360 = this;
    auto* ds = GetDataSource();
    if (!m_08) {
        m_c0 = false;
        g_158d360 = nullptr;
        return;
    }
    auto action = [&]() { return ((const int32_t*)input)[2]; };
    m_c0 = m_c0 || action()==0;
    bool changed = false;
    uint32_t ids[4];
    if (g_158d350==this && g_158d358>0) {
        RECON_ASSERT(g_158d348,"g_menuClipLayoutCache",CONTROL_CLIP_FILE,"Update",0x4ea);
        bool valid = false;
        if (m_sel.m_clip>=0 && m_sel.m_index>=0 && m_sel.m_clip<page->m_count) {
            for (int i=0; i<g_158d358; ++i) {
                const auto& e = g_158d348[i];
                if (e.m_clip==m_sel.m_clip && e.m_index==m_sel.m_index) {
                    valid=true;
                    break;
                }
            }
        }
        if (!valid) m_sel = {-1,-1};
        Unk_ClipSel next = m_sel;
        if (!valid) {
            uint32_t priorKey=0;
            int priorIndex=-1;
            for (int i=0; i<g_158d358; ++i) {
                int clip=g_158d348[i].m_clip;
                if (clip<0 || clip>=page->m_count) continue;
                const auto* src=&page->m_clips[clip];
                int index=g_158d348[i].m_index;
                if (priorKey && priorKey==src->m_f8 && index!=priorIndex) continue;
                priorKey=src->m_f8;
                priorIndex=index;
                int n=sub_0304340(src,ids);
                for (int j=0; j<n; ++j) {
                    int candidate=index;
                    if (ds->vf_170(ids[j],&candidate)) {
                        next={clip,candidate};
                        break;
                    }
                }
                if (next.m_clip!=-1) break;
            }
        }
        if (m_c0 && next.m_clip==m_sel.m_clip) {
            static const int dx[4]={0,0,-1,1}, dy[4]={-1,1,0,0};
            unsigned int k=(unsigned int)action()-1;
            int x=k<4 ? dx[k] : (next.m_clip==-1);
            int y=k<4 ? dy[k] : (next.m_clip==-1);
            int clip,index;
            if ((x || y) && sub_0306fe0(x,y,true,&clip,&index)) next={clip,index};
        }
        if (next.m_clip!=m_sel.m_clip || next.m_index!=m_sel.m_index) {
            changed=true;
            m_prev=m_sel;
            m_sel=next;
            m_bc=g_156a480->field_130;
            if (m_prev.m_clip!=-1) {
                bool handled=false;
                if (next.m_clip>=0) {
                    int n=sub_0304340(&page->m_clips[next.m_clip],ids);
                    for (int i=0; i<n; ++i)
                        handled |= ds->vf_1a0(ids[i],m_sel.m_index<0 ? 0 : m_sel.m_index);
                }
                if (!handled) sub_030f3a0((int16_t)sub_0338390()->m_60>0 ? 4 : 3);
            }
            if (m_sel.m_clip!=-1) {
                int n=sub_0304340(&page->m_clips[m_sel.m_clip],ids);
                for (int i=0; i<n; ++i) ds->vf_190(ids[i],m_sel.m_index<0 ? 0 : m_sel.m_index);
            }
        }
    }
    if (m_c0 && m_sel.m_clip!=-1 && m_sel.m_index!=-1 && m_sel.m_clip<page->m_count) {
        int event=action();
        if ((event>=5 && event<=14) || (!changed && event>=1 && event<=4)) {
            int n=sub_0304340(&page->m_clips[m_sel.m_clip],ids);
            for (int i=0; i<n; ++i) ds->vf_198(ids[i],m_sel.m_index<0 ? 0 : m_sel.m_index,action());
        }
    }
    g_158d360=nullptr;
}


// [I] Mode 1 fixes width, 2 fixes height, and 3 fits inside both bounds.
static inline void ClipFit(Unk_MenuRect& r, int mode, float w, float h)
{
    if (!(w*h > __FLT_MIN__)) return;
    float ratio = h/w;
    if (mode == 3) mode = r.w > 0 && ratio > r.h/r.w ? 2 : 1;
    if (mode == 1) {
        float height = r.w*ratio;
        r.y += (r.h-height)*0.5f;
        r.h = height;
    } else if (mode == 2) {
        float width = r.h/ratio;
        r.x += (r.w-width)*0.5f;
        r.w = width;
    }
}

static inline Unk_Vec4f ClipTint(const Unk_MenuColorXform& xform)
{
    Unk_MenuColor c = sub_031aab0(&xform);
    return {{c.m[0],c.m[1],c.m[2],c.m[3]}};
}

// @func 0x00304880
void sub_0304880(const Unk_MenuDrawItem* item, const Unk_MenuDrawCtx* ctx, Unk_WindowContext* win)
{
    Unk_HudQuadState state;
    state.m_batch = win;
    __builtin_memset(state.pad_08,0,8);
    sub_0af8800(&state.m_textures,nullptr,nullptr,nullptr,nullptr);
    uint32_t id = item->m_tex.m_words[0];
    if (id) {
        float ox = (float)(int32_t)(0.5f+item->m_color.m[8]);
        float oy = (float)(int32_t)(0.5f+item->m_color.m[9]);
        Unk_MenuRect rect = item->m_rect;
        void* second = (void*)item->m_30;
        if (!second && (id==0x4ca3d4a0 || id==0xec23798f)) {
            rect.x += ox;
            rect.y += oy;
            Unk_031cd10Params params = {};
            params.m_00 = id==0x4ca3d4a0 ? 33 : 30;
            params.m_1c = params.m_24 = -1;
            params.m_28 = 1;
            sub_031cd10(ctx->m_00,win,&item->m_color,&params,&rect,1,1);
        } else if (void* tex = sub_0af6920(item->m_tex)) {
            const float* uv = item->m_uv.m;
            int mode=item->m_a0;
            int8_t turns=item->m_c1;
            if (mode) {
                Unk_MenuSize size;
                if (second) {
                    size.x = (float)((uint32_t*)second)[5];
                    size.y = (float)((uint32_t*)second)[6];
                } else {
                    size = sub_032c5e0(tex);
                }
                float w = uv[2]*size.x, h = uv[3]*size.y;
                ClipFit(rect,mode,(turns&1) ? h : w,(turns&1) ? w : h);
            }
            rect.x = ox + rect.x;
            rect.y = oy + rect.y;
            Unk_Vec4f tint=ClipTint(item->m_color);
            Unk_HudVec2 uv0={uv[0],uv[1]}, uv1={uv[0]+uv[2],uv[1]+uv[3]};
            Unk_HudVec2 border,uvBorder;
            __builtin_memcpy(&border,&item->m_a8,8);
            __builtin_memcpy(&uvBorder,&item->m_b0,8);
            if (!second && border.x*border.x+border.y*border.y>0 &&
                uvBorder.x*uvBorder.x+uvBorder.y*uvBorder.y!=0) {
                if (sub_0af9ce0(&state,tex,nullptr,nullptr)) {
                    Unk_HudSliceRect slice;
                    slice.m_rect={rect.w,rect.h,rect.x,rect.y,uv0,uv1};
                    slice.m_border=border;
                    slice.m_uvBorder=uvBorder;
                    slice.m_color=ClipTint(item->m_color);
                    Unk_HudVec2 zero={0,0};
                    tint=ClipTint(item->m_color);
                    sub_0afa380(&state,&slice,&zero,&tint);
                    sub_0af9ab0(&state,false);
                }
            } else {
                Unk_HudQuad quad;
                Unk_HudVec2 p0={rect.x,rect.y};
                if (turns&1) {
                    p0.x = rect.x + rect.w*0.5f - rect.h*0.5f;
                    p0.y = rect.y + rect.h*0.5f - rect.w*0.5f;
                }
                Unk_HudVec2 p1={p0.x+((turns&1) ? rect.h : rect.w),
                                p0.y+((turns&1) ? rect.w : rect.h)};
                Unk_Vec4f white={{1,1,1,1}};
                sub_0af8000(&quad,&p0,&p1,&tint,&tint,&uv0,&uv1,&white);
                if ((turns&3) || item->m_bc!=0) {
                    Unk_HudVec2 center={rect.x+0.5f*rect.w,rect.y+0.5f*rect.h};
                    sub_0af8420(&quad,&center,turns*1.57079637f + item->m_bc*3.14159274f/180.f);
                }
                sub_0af9680(&state,tex,&quad,second);
            }
        } else if (g_151b7c8>0) {
            --g_151b7c8;
            sub_0776d40(&g_1642b90,"menu material not found: %s\n","");
        }
    }
    if (item->m_text) {
        const float* v=item->m_90.m;
        const auto& r=item->m_rect;
        float box[]={v[2]+r.x,v[3]+r.y,v[2]*-2.f+r.w,r.h-(v[3]+v[3])};
        int32_t args[2];
        __builtin_memcpy(args,v,8);
        sub_031c850(ctx->m_00,win,&item->m_textColor,item->m_text,box,args[0],args[1],
                    item->m_c0,&r.x,false,false,false);
    }
}
