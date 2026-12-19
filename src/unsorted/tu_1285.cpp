// TU 1285 (0xaef740..0xaf0773, 31 functions), source path unknown.
// Reconstruction by render-55.
//
// No source-path string.  It precedes ndlib/render/gui/hud-draw-queue.cpp (TU 1286);
// db/curated/tu_modules.csv labels it ndlib/render (neighbour interpolation, low).  It starts with
// the two per-TU ndlib helpers.
//
// Content: the debug rectangle / widget drawing layer.
// * The rect class Unk_Rect_14d7f10 (unk/ndlib-io.h): constructor 0xaef940 (the screen edges of
//   g_179f820), sub_0aef970 cuts a strip off one side of a rect.  vt_14d7f10 has two slots, the
//   rect get / set slots that Unk_Widget_717 also has.
// * Rect-relative draw helpers: add the rect origin (+0x10 edge to x, +0x08 edge to y, or another
//   corner) and forward to the window-context draw and text functions (unk/render.h).
// * A container widget (vtable 0x14f05f8, 11 slots; constructor 0xaeffc0) with up to 32 children:
//   it forwards pointer events to the visible child under the point in child-relative coordinates,
//   draws and lays out its children, and stacks itself on one side of its parent.  A root subclass
//   (vtable 0x14f0660, slot +0x58 0xaf06a0) feeds it the mouse state of g_1524a70.field_18.
// The event slot signatures contradict the parameterless slots of Unk_Widget_717 (unk/ndlib-io.h),
// as render-46 found for tu_1365.cpp, so the widget classes here are file-local with the same
// layout.  INFERRED: roles (mouse down / up / move / wheel / hover) from the dispatch in 0xaf06a0.
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"     // g_1524a70
#include "unk/process.h"     // Unk_1524a70_18
#include "unk/ndlib-io.h"    // Unk_Rect_14d7f10, Unk_Widget_717, g_179f820, sub_0ac50e0
#include "unk/render.h"      // sub_0ac4e40, sub_0ac5250, sub_0ac55d0, sub_0ac57c0, text printers

// @func 0x00aef740 sym=_ZL11sub_0aef740PcmPKcz
// @func 0x00aef800 sym=_ZL11sub_0aef800PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aef740, sub_0aef800)

// Pointer kept by this TU (written and read only by the two accessors below; type UNRESOLVED).
static void* g_181db88;

// @func 0x00aef920
void sub_0aef920(void* p)
{
    g_181db88 = p;
}

// @func 0x00aef930
void* sub_0aef930()
{
    return g_181db88;
}

// @func 0x00aef940
Unk_Rect_14d7f10::Unk_Rect_14d7f10()
{
    field_08 = g_179f820.field_40;
    field_0c = g_179f820.field_48;
    field_10 = g_179f820.field_3c;
    field_14 = g_179f820.field_44;
}

// @func 0x00aef970
// Cuts up to `amount` off side `side` of *pSrc (0 +0x08 edge, 1 +0x0c edge, 2 +0x10 edge,
// 3 +0x14 edge) and returns the strip; another side returns the screen rect unchanged.
Unk_Rect_14d7f10 sub_0aef970(Unk_Rect_14d7f10* pSrc, int32_t side, int32_t amount)
{
    Unk_Rect_14d7f10 r;
    switch (side) {
    case 0: {
        uint32_t edge = pSrc->field_08 + amount;
        if (pSrc->field_0c < edge)
            edge = pSrc->field_0c;
        r.field_08 = pSrc->field_08;
        r.field_10 = pSrc->field_10;
        r.field_14 = pSrc->field_14;
        r.field_0c = edge;
        pSrc->field_08 = edge;
        break;
    }
    case 1: {
        r.field_0c = pSrc->field_0c;
        r.field_10 = pSrc->field_10;
        r.field_14 = pSrc->field_14;
        uint32_t edge = pSrc->field_0c - amount;
        if (pSrc->field_08 > edge)
            edge = pSrc->field_08;
        r.field_08 = edge;
        pSrc->field_0c = edge;
        break;
    }
    case 2: {
        uint32_t edge = pSrc->field_10 + amount;
        if (pSrc->field_14 < edge)
            edge = pSrc->field_14;
        r.field_10 = pSrc->field_10;
        r.field_08 = pSrc->field_08;
        r.field_0c = pSrc->field_0c;
        r.field_14 = edge;
        pSrc->field_10 = edge;
        break;
    }
    case 3: {
        r.field_14 = pSrc->field_14;
        r.field_08 = pSrc->field_08;
        r.field_0c = pSrc->field_0c;
        uint32_t edge = pSrc->field_14 - amount;
        if (pSrc->field_10 > edge)
            edge = pSrc->field_10;
        r.field_10 = edge;
        pSrc->field_14 = edge;
        break;
    }
    }
    return r;
}

// @func 0x00aefa80
void sub_0aefa80(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 float x0, float y0, float x1, float y1)
{
    sub_0ac50e0(ctx, color, (float)pRect->field_10 + x0, (float)pRect->field_08 + y0,
                (float)pRect->field_10 + x1, (float)pRect->field_08 + y1);
}

// @func 0x00aefab0
void sub_0aefab0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color)
{
    uint32_t left = pRect->field_10;
    uint32_t top = pRect->field_08;
    sub_0ac55d0(ctx, color, (float)(x0 + left), (float)(y0 + top), (float)(x1 + left),
                (float)(y1 + top));
}

// @func 0x00aefaf0
void sub_0aefaf0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color, float x0,
                 float y0, float x1, float y1, float yTip)
{
    sub_0ac5250(ctx, color, (float)pRect->field_10 + x0, (float)pRect->field_08 + y0,
                (float)pRect->field_10 + x1, (float)pRect->field_08 + y1,
                (float)pRect->field_08 + yTip);
}

// @func 0x00aefb20
void sub_0aefb20(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t yTip, uint32_t color)
{
    uint32_t left = pRect->field_10;
    uint32_t top = pRect->field_08;
    sub_0ac57c0(ctx, color, (float)(x0 + left), (float)(y0 + top), (float)(x1 + left),
                (float)(y1 + top), (float)(top + yTip));
}

// @func 0x00aefb60
void sub_0aefb60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color)
{
    uint32_t left = pRect->field_10;
    uint32_t top = pRect->field_08;
    sub_0ac4e40(ctx, color, (float)(x0 + left), (float)(y0 + top), (float)(x1 + left),
                (float)(y1 + top));
}

// sub_0aefba0..sub_0aefc60: lines relative to one corner (no callers).  The third argument is not
// read [V edx unused].
// @func 0x00aefba0
void sub_0aefba0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color)
{
    (void)unused;
    uint32_t y = pRect->field_08;
    uint32_t x = pRect->field_10;
    sub_0ac4e40(ctx, color, (float)(x0 + x), (float)(y0 + y), (float)(x1 + x), (float)(y + y1));
}

// @func 0x00aefbe0
void sub_0aefbe0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color)
{
    (void)unused;
    uint32_t y = pRect->field_08;
    uint32_t x = pRect->field_14;
    sub_0ac4e40(ctx, color, (float)(x0 + x), (float)(y0 + y), (float)(x1 + x), (float)(y + y1));
}

// @func 0x00aefc20
void sub_0aefc20(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color)
{
    (void)unused;
    uint32_t y = pRect->field_0c;
    uint32_t x = pRect->field_10;
    sub_0ac4e40(ctx, color, (float)(x0 + x), (float)(y0 + y), (float)(x1 + x), (float)(y + y1));
}

// @func 0x00aefc60
void sub_0aefc60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color)
{
    (void)unused;
    uint32_t y = pRect->field_0c;
    uint32_t x = pRect->field_14;
    sub_0ac4e40(ctx, color, (float)(x0 + x), (float)(y0 + y), (float)(x1 + x), (float)(y + y1));
}

// @func 0x00aefca0
void sub_0aefca0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 const char* fmt, float x, float y, ...)
{
    va_list args;
    va_start(args, y);
    sub_0badd50(ctx, color, fmt, args, (float)pRect->field_10 + x, (float)pRect->field_08 + y);
    va_end(args);
}

// @func 0x00aefd40
void sub_0aefd40(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color, uint32_t font,
                 const char* fmt, float x, float y, ...)
{
    va_list args;
    va_start(args, y);
    sub_0badc90(ctx, color, font, fmt, args, (float)pRect->field_10 + x, (float)pRect->field_08 + y);
    va_end(args);
}

// @func 0x00aefdd0
void sub_0aefdd0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 const char* fmt, float x, float y, float scaleX, float scaleY, ...)
{
    va_list args;
    va_start(args, scaleY);
    sub_0bade20(ctx, color, fmt, args, (float)pRect->field_10 + x, (float)pRect->field_08 + y,
                scaleX, scaleY);
    va_end(args);
}

// @func 0x00aefe60
void sub_0aefe60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t a, uint32_t b,
                 const char* fmt, float x, float y, float c, float d, ...)
{
    va_list args;
    va_start(args, d);
    sub_0bad000(ctx, (float)pRect->field_10 + x, (float)pRect->field_08 + y, c, d, a, b, fmt, args);
    va_end(args);
}

// @func 0x00aefef0
// Frame of a widget: sub_0ac55d0 in colour c one unit down-right (shadow [I]), filled with a, then
// sub_0ac55d0 in colour b.
void sub_0aefef0(Unk_Widget_717* self, Unk_WindowContext* ctx, int32_t a, uint32_t b, uint32_t c)
{
    sub_0ac55d0(ctx, c, (float)(self->field_10 + 1), (float)(self->field_08 + 1),
                (float)(self->field_14 + 1), (float)(self->field_0c + 1));
    sub_0ac50e0(ctx, a, (float)self->field_10, (float)self->field_08, (float)self->field_14,
                (float)self->field_0c);
    sub_0ac55d0(ctx, b, (float)self->field_10, (float)self->field_08, (float)self->field_14,
                (float)self->field_0c);
}

// ---------------------------------------------------------------------------------------------
// File-local widget view (see the header comment).  Points are two floats passed in one xmm.
struct Unk_T1285Point {
    float m_x, m_y;
};

class Unk_T1285Widget : public Unk_Rect_14d7f10
{
public:
    // Abstract view [I]. The container at 0x14f05f8 supplies slots +0x18 through +0x50.
    virtual bool vf_10();                                          // +0x10 0xaf0770: true
    virtual void vf_18(Unk_T1285Point p) = 0;                      // +0x18 button 0 pressed [I]
    virtual void vf_20(Unk_T1285Point p) = 0;                      // +0x20 button 0 released [I]
    virtual void vf_28(Unk_T1285Point p, Unk_T1285Point delta) = 0; // +0x28 drag while captured [I]
    virtual void vf_30(Unk_T1285Point p, int32_t wheel) = 0;       // +0x30 wheel [I]
    virtual void vf_38(Unk_T1285Point p) = 0;                      // +0x38 every update (hover [I])
    virtual void vf_40(Unk_T1285Point p) = 0;                      // +0x40 button 2 bit pressed [I]
    virtual void vf_48(Unk_WindowContext* ctx) = 0;                // +0x48 draw
    virtual void vf_50(Unk_Rect_14d7f10* pParent) = 0;             // +0x50 layout
};

// Container, vtable 0x14f05f8 (0x128 bytes [I: last field +0x120]).
class Unk_T1285Container : public Unk_T1285Widget
{
public:
    Unk_T1285Container();
    virtual void vf_18(Unk_T1285Point p);
    virtual void vf_20(Unk_T1285Point p);
    virtual void vf_28(Unk_T1285Point p, Unk_T1285Point delta);
    virtual void vf_30(Unk_T1285Point p, int32_t wheel);
    virtual void vf_38(Unk_T1285Point p);
    virtual void vf_40(Unk_T1285Point p);
    virtual void vf_48(Unk_WindowContext* ctx);
    virtual void vf_50(Unk_Rect_14d7f10* pParent);

    Unk_T1285Widget* m_children[32];   // +0x018 [V ctor clear of 0x100 bytes]
    uint32_t         m_count;          // +0x118 [V] compared unsigned
    int32_t          m_captured;       // +0x11c [V] child of the last press, -1 = none
    uint32_t         m_side;           // +0x120 [V] sub_0aef970 side used by the layout; 1 by default
};

// Root container, vtable 0x14f0660 (constructor not in this TU).
class Unk_T1285Root : public Unk_T1285Container
{
public:
    virtual void vf_58();              // +0x58 0xaf06a0
};

// Mouse state at g_1524a70.field_18 +0x31c (not declared in unk/process.h).  INFERRED roles.
struct Unk_T1285Mouse {
    Unk_T1285Point m_pos;     // +0x31c [V]
    Unk_T1285Point m_delta;   // +0x324 [V] second point argument of vf_28
    uint32_t m_pressed;       // +0x32c [V] bit 0 -> vf_18, bit 2 -> vf_40
    uint32_t m_released;      // +0x330 [V] bit 0 -> vf_20
    uint32_t m_held;          // +0x334 [V] bit 0 with m_active -> vf_28
    uint8_t  pad_338[8];
    int32_t  m_wheel;         // +0x340 [V] non-zero -> vf_30
    bool     m_active;        // +0x344 [V]
};

// @func 0x00aeffc0
Unk_T1285Container::Unk_T1285Container()
{
    m_count = 0;
    m_captured = -1;
    m_side = 1;
    memset(m_children, 0, sizeof m_children);
}

// Hit test shared by the forwarding slots: visible child whose rect holds p (edges inclusive).
static inline bool Unk_T1285Hit(Unk_T1285Widget* w, Unk_T1285Point p)
{
    return w->vf_10() && p.m_x >= (float)w->field_10 && (float)w->field_14 >= p.m_x
        && p.m_y >= (float)w->field_08 && (float)w->field_0c >= p.m_y;
}

static inline Unk_T1285Point Unk_T1285Local(const Unk_T1285Widget* w, Unk_T1285Point p)
{
    Unk_T1285Point q;
    q.m_x = p.m_x - (float)w->field_10;
    q.m_y = p.m_y - (float)w->field_08;
    return q;
}

// @func 0x00af0050
void Unk_T1285Container::vf_18(Unk_T1285Point p)
{
    for (uint32_t i = 0; i < m_count; i++) {
        Unk_T1285Widget* w = m_children[i];
        if (Unk_T1285Hit(w, p)) {
            m_captured = i;
            w->vf_18(Unk_T1285Local(w, p));
            return;
        }
    }
}

// @func 0x00af0140
void Unk_T1285Container::vf_20(Unk_T1285Point p)
{
    if (m_captured >= 0) {
        Unk_T1285Widget* w = m_children[m_captured];
        w->vf_20(Unk_T1285Local(w, p));
        m_captured = -1;
    }
}

// @func 0x00af01a0
void Unk_T1285Container::vf_40(Unk_T1285Point p)
{
    for (uint32_t i = 0; i < m_count; i++) {
        Unk_T1285Widget* w = m_children[i];
        if (Unk_T1285Hit(w, p)) {
            w->vf_40(Unk_T1285Local(w, p));
            return;
        }
    }
}

// @func 0x00af0290
void Unk_T1285Container::vf_28(Unk_T1285Point p, Unk_T1285Point delta)
{
    if (m_captured >= 0) {
        Unk_T1285Widget* w = m_children[m_captured];
        w->vf_28(Unk_T1285Local(w, p), delta);
    }
}

// @func 0x00af02d0
void Unk_T1285Container::vf_30(Unk_T1285Point p, int32_t wheel)
{
    for (uint32_t i = 0; i < m_count; i++) {
        Unk_T1285Widget* w = m_children[i];
        if (Unk_T1285Hit(w, p)) {
            w->vf_30(Unk_T1285Local(w, p), wheel);
            return;
        }
    }
}

// @func 0x00af03d0
void Unk_T1285Container::vf_38(Unk_T1285Point p)
{
    for (uint32_t i = 0; i < m_count; i++) {
        Unk_T1285Widget* w = m_children[i];
        if (Unk_T1285Hit(w, p)) {
            w->vf_38(Unk_T1285Local(w, p));
            return;
        }
    }
}

// @func 0x00af04c0
// Takes a strip of the parent on side m_side (sides 0 / 1 by its own height, 2 / 3 by its width;
// another value keeps the screen rect), makes it its rect, and lays out the visible children in it.
void Unk_T1285Container::vf_50(Unk_Rect_14d7f10* pParent)
{
    Unk_Rect_14d7f10 r;
    uint32_t side = m_side;
    if (side - 2 < 2)
        r = sub_0aef970(pParent, side, field_14 - field_10);
    else if (side <= 1)
        r = sub_0aef970(pParent, side, field_0c - field_08);
    vf_08(r);
    for (uint32_t i = 0; i < m_count; i++)
        if (m_children[i]->vf_10())
            m_children[i]->vf_50(&r);
}

// @func 0x00af0640
void Unk_T1285Container::vf_48(Unk_WindowContext* ctx)
{
    for (uint32_t i = 0; i < m_count; i++)
        if (m_children[i]->vf_10())
            m_children[i]->vf_48(ctx);
}

// @func 0x00af06a0
void Unk_T1285Root::vf_58()
{
    const Unk_T1285Mouse* m = (const Unk_T1285Mouse*)((const uint8_t*)g_1524a70.field_18 + 0x31c);
    if (m_captured >= 0 && m->m_active && (m->m_held & 1))
        vf_28(m->m_pos, m->m_delta);
    if (m->m_pressed & 1)
        vf_18(m->m_pos);
    if (m->m_released & 1)
        vf_20(m->m_pos);
    if (m->m_pressed & 4)
        vf_40(m->m_pos);
    if (m->m_wheel != 0)
        vf_30(m->m_pos, m->m_wheel);
    vf_38(m->m_pos);
}

// @func 0x00af0770
// Widget base slot +0x10 (also in the TU 1365 widget vtable 0x14f22a0).
bool Unk_T1285Widget::vf_10()
{
    return true;
}
