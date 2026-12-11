// Reconstruction of TU 1237 (0xaa49b0..0xaa51e2, 4 functions) by render-44.
// No source-path string: besides the two per-TU helper copies the TU holds only the format
// strings '0x%08X: %u B (%u oB)' and '%s' [N], not a path.  It sits between TU 1236 and TU 1238;
// tu_modules.csv labels it ndlib/render by neighbour interpolation, so the file lives in
// src/unsorted/.
//
// A debug bar of a BigMalloc heap (Unk_HeapBarState, unk/render.h): the visible part of the heap
// is drawn as one strip with a rectangle per node (VisitAllNodes callback sub_0aa5000), the node
// under the mouse is highlighted and labelled, and marker lines are drawn on top.  The mouse
// wheel zooms around the mouse, the left button drags, and pad buttons zoom / scroll.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"    // g_1524a70
#include "unk/process.h"    // Unk_1524a70_20
#include "unk/memory.h"     // Unk_BigMallocHeap, VisitAllNodes
#include "unk/movie.h"      // sub_0bacdb0
#include "unk/ndlib-io.h"   // g_179f820, sub_0ac50e0
#include "unk/render.h"

// @func 0x00aa49b0 sym=_ZL11sub_0aa49b0PcmPKcz
// @func 0x00aa4a70 sym=_ZL11sub_0aa4a70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aa49b0, sub_0aa4a70)

// .bss byte: set once the mouse has been used on the bar; afterwards the mouse stays active [V].
static bool g_179ca68;

// Callback context of sub_0aa5000, on sub_0aa4b90's stack [V 0xaa4eab..0xaa4f2f].
struct Unk_HeapBarCtx
{
    int32_t            m_x0;        // +0x00 first visible byte offset
    int32_t            m_x1;        // +0x04 last visible byte offset
    float              m_scale;     // +0x08 pixels per byte
    uint32_t           pad_0c;
    uint64_t           m_base;      // +0x10 heap start
    int32_t            m_left;      // +0x18 strip, pixels
    int32_t            m_right;     // +0x1c
    int32_t            m_top;       // +0x20
    int32_t            m_bottom;    // +0x24
    uint32_t           m_index;     // +0x28 nodes visited
    uint32_t           pad_2c;
    uint64_t           m_hlAddr;    // +0x30 address under the mouse, 0 when none
    Unk_HeapBarState*  m_pState;    // +0x38
    Unk_WindowContext* m_pWin;      // +0x40
};

static inline int32_t Unk_ClampOffset(int32_t v, int32_t lo, int32_t hi)
{
    int32_t r = v > hi ? hi : v;
    return v < lo ? lo : r;
}

void sub_0aa5000(void* pNode, uint32_t size, uint32_t unk3, uint32_t unk4, bool isFree,
                 uint32_t numFree, uint32_t numUsed, void* pUserData);

// @func 0x00aa4b90
void sub_0aa4b90(Unk_WindowContext* pWin, Unk_BigMallocHeap* pHeap, Unk_HeapBarState* pState)
{
    static const float kWheelStep[2] = { -0.05f, 0.05f };   // 0x116b634, by wheel < 0

    const uint8_t* in = (const uint8_t*)g_1524a70.field_18;   // pad / mouse block [V offsets]
    float zoom0 = pState->m_zoom;
    int32_t wheel = *(const int32_t*)(in + 0x340);
    bool active;
    if (in[0x344] || wheel != 0)
    {
        g_179ca68 = true;
        active = true;
    }
    else
    {
        active = g_179ca68;
    }
    const float* pMouseX = (const float*)(in + 0x31c);
    int32_t mouseY = (int32_t)*(const float*)(in + 0x320);
    float zoom = zoom0;
    if (wheel != 0)
    {
        zoom = zoom0 + zoom0 * kWheelStep[wheel < 0];
        pState->m_zoom = zoom;
    }

    bool paused = g_1524a70.field_20->field_17 != 0;
    if (!paused)
    {
        uint64_t buttons = *(const uint64_t*)(in + 0x900);
        int16_t held = *(const int16_t*)(in + 0x910);
        if ((buttons & 1) && held < 0)
        {
            zoom += 0.05f;
            pState->m_zoom = zoom;
        }
        else if ((buttons & 2) && held < 0)
        {
            zoom += -0.1f;
            pState->m_zoom = zoom;
        }
    }
    zoom = zoom > 1.0f ? 1.0f : (zoom > 1e-05f ? zoom : 1e-05f);
    pState->m_zoom = zoom;

    float pos;
    if (active)
    {
        int32_t width = g_179f820.field_34 - pState->m_left - pState->m_right;
        pos = (*pMouseX - (float)(g_179f820.field_3c + pState->m_left)) / (float)width;
    }
    else
    {
        pos = 0.5f;
    }
    if (zoom0 != zoom)
        pState->m_scroll = zoom0 * pos + pState->m_scroll - pos * zoom;

    float cursor;
    if (active)
    {
        float s = pState->m_scroll;
        cursor = s + pos * zoom;
        cursor = cursor > 1.0f ? 1.0f : (0.0f <= cursor ? cursor : 0.0f);
        if (*(const int32_t*)(in + 0x32c) != 0)
        {
            pState->m_dragging = true;
            pState->m_dragAnchor = cursor;
        }
        if (*(const int32_t*)(in + 0x330) != 0)
            pState->m_dragging = false;
        else if (pState->m_dragging)
            pState->m_scroll = s + (pState->m_dragAnchor - cursor);
    }
    else
    {
        cursor = -1.0f;
    }

    if (!paused)
    {
        uint64_t buttons = *(const uint64_t*)(in + 0x900);
        int16_t held = *(const int16_t*)(in + 0x910);
        if ((buttons & 4) && held < 0)
            pState->m_scroll = -0.05f / zoom + pState->m_scroll;
        else if ((buttons & 8) && held < 0)
            pState->m_scroll = 0.05f / zoom + pState->m_scroll;
    }

    float s = pState->m_scroll;
    float maxScroll = 1.0f - zoom;
    s = s > maxScroll ? maxScroll : (0.0f <= s ? s : 0.0f);
    pState->m_scroll = s;
    if (cursor >= 0.0f)
    {
        int32_t barTop = pState->m_top + g_179f820.field_40;
        if (mouseY >= barTop + 10)
            cursor = -1.0f;
        if (mouseY < barTop - 2)
            cursor = -1.0f;
    }
    pState->m_cursor = cursor;

    // Both clamped to [0, 1] once more [V 0xaa4e3e..0xaa4e9c].
    s = s > 1.0f ? 1.0f : (0.0f <= s ? s : 0.0f);
    pState->m_scroll = s;
    zoom = zoom > 1.0f ? 1.0f : (0.0f <= zoom ? zoom : 0.0f);
    pState->m_zoom = zoom;

    float heapSize = (float)(uint64_t)pHeap->m_memSize;
    Unk_HeapBarCtx ctx;
    ctx.m_index = 0;
    ctx.m_x0 = (int32_t)(heapSize * s);
    int32_t visible = (int32_t)(heapSize * zoom);
    ctx.m_x1 = ctx.m_x0 + visible;
    ctx.m_base = (uint64_t)pHeap->field_20;
    int32_t width = g_179f820.field_34 - pState->m_left - pState->m_right;
    ctx.m_scale = (float)width / (float)visible;
    ctx.m_hlAddr = 0;
    if (cursor >= 0.0f)
        ctx.m_hlAddr = (uint64_t)pHeap->field_20 + (int64_t)(int32_t)(heapSize * cursor);
    ctx.m_left = g_179f820.field_3c + pState->m_left;
    ctx.m_right = ctx.m_left + width;
    ctx.m_top = pState->m_top + g_179f820.field_40;
    ctx.m_bottom = pState->m_top + g_179f820.field_40 + 8;
    ctx.m_pState = pState;
    ctx.m_pWin = pWin;

    sub_0ac50e0(pWin, pState->m_bgColor, (float)(ctx.m_left - 1), (float)(ctx.m_top - 1),
                (float)(ctx.m_right + 1), (float)(ctx.m_bottom + 1));
    VisitAllNodes(pHeap, sub_0aa5000, &ctx);

    for (uint32_t i = 0; i < pState->m_numMarkers; i++)
    {
        const Unk_HeapBarMarker* m = &pState->m_markers[i];
        int32_t off = Unk_ClampOffset((int32_t)(m->m_addr - (uint32_t)ctx.m_base), ctx.m_x0, ctx.m_x1) - ctx.m_x0;
        float x = (float)((int32_t)((float)off * ctx.m_scale) + ctx.m_left);
        sub_0ac4e40(pWin, m->m_color, x, (float)(ctx.m_top - 2), x, (float)(ctx.m_bottom + 2));
    }
}

// @func 0x00aa5000
// VisitAllNodes callback [V]: the node's visible part as a rectangle (colours alternate by node
// parity); the node under the mouse gets the highlight colour and a label with its user address,
// size and overhead (header size unk3 for free nodes, unk4 for allocated ones).
void sub_0aa5000(void* pNode, uint32_t size, uint32_t unk3, uint32_t unk4, bool isFree,
                 uint32_t numFree, uint32_t numUsed, void* pUserData)
{
    Unk_HeapBarCtx* ctx = (Unk_HeapBarCtx*)pUserData;
    uint64_t node = (uint64_t)pNode;
    int32_t a = Unk_ClampOffset((int32_t)node - (int32_t)ctx->m_base, ctx->m_x0, ctx->m_x1) - ctx->m_x0;
    int32_t x0 = (int32_t)(ctx->m_scale * (float)a);
    uint64_t end = node + size;
    int32_t b = Unk_ClampOffset((int32_t)end - (int32_t)ctx->m_base, ctx->m_x0, ctx->m_x1) - ctx->m_x0;
    int32_t x1 = (int32_t)(ctx->m_scale * (float)b);
    int32_t w = x1 - x0;
    if (w > 0)
    {
        uint32_t parity = (numFree + numUsed - ctx->m_index) & 1;
        const Unk_HeapBarState* st = ctx->m_pState;
        int32_t px1 = x1 + ctx->m_left;
        int32_t px0 = x0 + ctx->m_left;
        uint32_t color;
        if (ctx->m_hlAddr >= node && ctx->m_hlAddr < end)
        {
            color = isFree ? st->m_hlFreeColor : st->m_hlUsedColor;
            uint32_t overhead = isFree ? unk3 : unk4;
            char buf[0x100];
            // The 64-bit address is passed for %08X, which prints its low 32 bits [V 0xaa510d].
            snprintf(buf, 0xff, "0x%08X: %u B (%u oB)", node + overhead, size, overhead);
            buf[0xff] = 0;
            uint32_t textW = (uint32_t)sub_0bacdb0(0, buf, 0.7f);
            int32_t tx = w / 2 + px0 - (int32_t)(textW >> 1);
            sub_0bade40(ctx->m_pWin, color, "%s", (float)tx, (float)(ctx->m_bottom + 2), 0.7f, 0.7f, buf);
        }
        else
        {
            color = isFree ? st->m_freeColor[parity] : st->m_usedColor[parity];
        }
        sub_0ac50e0(ctx->m_pWin, color, (float)px0, (float)ctx->m_top, (float)px1, (float)ctx->m_bottom);
    }
    ctx->m_index++;
}
