// t1ps4/src/game/menu/control-clip.cpp (TU 379, 0x304270..0x3082b3, 34 functions; 29 here).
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
// Left out (released, not reconstructed; too large for this batch): sub_0304880 (2478 bytes, draws
// a draw item through the HUD quad / text calls; reads g_151b7c8), sub_03061e0 (1570, Draw's path
// for clips with a +0xf8 key, iterates data indices), sub_0306bc0 (1041), sub_0306fe0 (2093, moves
// the selection by (dx, dy) through the layout cache), Update 0x307810 (1556, assert 'Update' and
// 'g_menuClipLayoutCache').  g_151b7c8 is file-static in the original (mov [rip]); it is declared
// non-static here because its only reader, sub_0304880, is missing and the store would be dropped.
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

// Functions of this TU that are not reconstructed (see the header comment).
void sub_0304880(const Unk_MenuDrawItem* pItem, const Unk_MenuDrawCtx* pCtx, Unk_WindowContext* pWin);

// .data of this TU, initial value 4 [V 0x151b7c8]; set to 4 by vf_88, read by sub_0304880.
int32_t g_151b7c8 = 4;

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
    for (int i = 0; i < pPage->m_count; i++)
    {
        if (sub_0305a10(&pPage->m_clips[i], 0, ((const Unk_14a7f50*)this)->GetDataSource()))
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
