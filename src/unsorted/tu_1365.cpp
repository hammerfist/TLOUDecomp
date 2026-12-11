// Reconstruction of TU 1365 (0xbb6690..0xbb7484, 10 functions): a time-range bar widget.
// Reconstruction by render-46.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1364 and TU 1366, which have
// no path; ndlib/render/util/screen-shot-bmp.cpp is TU 1367.  db/curated/tu_modules.csv gives
// ndlib/render/util (neighbour interpolation).  The file name stays tu_1365.cpp
// (src/unsorted/AGENTS.md); the class names below are file-local Unk_ names.
//
// What the code does [V]: an abstract widget (vtable 0x14f22a0, constructor 0xbb6870) drawn in
// rect-relative coordinates with the TU 1285 helpers.  It shows a time axis of length GetLength()
// (pure slot +0x60), the current time GetTime() (pure +0x68) and a visible window
// [m_start, m_end] (fractions of the length).  The mouse sets the time (SetTime, pure +0x70),
// drags either end of the window or the whole window, and the wheel zooms around the cursor.
// Subclasses: vtable 0x14d7eb0 (TU 717, constructed by 0x6f5860) and vtable 0x14db080 (TU 753,
// cutscene-timeline.cpp, constructed by 0x75c650).  Neither is reconstructed yet.
//
// Slots the class inherits and does not define here: +0x00 0x6f6680 / +0x08 0x6f66a0 (the rect
// get/set of Unk_Widget_717 in unk/ndlib-io.h), +0x10 0xaf0770 (returns true), +0x20 0x6f66c0,
// +0x38 0x75cd30 and +0x40 0x6f66d0 (empty).  Unk_Widget_717 declares slots +0x18 / +0x28 / +0x30
// without parameters, which this class contradicts (they take a point, and +0x30 a wheel delta), so
// the class here is a file-local hierarchy with the same layout instead of a subclass of it.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/ndlib-io.h"   // Unk_Rect_14d7f10, sub_0aef970, sub_0aefa80, Unk_WindowContext
#include "unk/nd-tu-statics.h"

extern "C" double pow(double x, double y);   // libc::pow (PLT 0x1087190); compat/math.h lacks it

// TU 1285 rect helpers (not reconstructed).  Coordinates are relative to the rect: x is offset
// by its +0x10 edge and y by its +0x08 edge [V 0xaefab0..0xaefdd0].  Roles INFERRED from the
// ndgi calls they forward to.
void sub_0aef940(void* pRect);   // rect constructor: vtable 0x14d7f10, edges from g_179f820
void sub_0aefab0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color);              // -> sub_0ac55d0
void sub_0aefaf0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color, float x0,
                 float y0, float x1, float y1, float yTip);              // -> sub_0ac5250
void sub_0aefb20(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t yTip, uint32_t color); // -> sub_0ac57c0
void sub_0aefb60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color);              // -> sub_0ac4e40 (line)
void sub_0aefdd0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 const char* fmt, float x, float y, float scaleX, float scaleY, ...);   // text

// @func 0x00bb6690 sym=_ZL11sub_0bb6690PcmPKcz
// @func 0x00bb6750 sym=_ZL11sub_0bb6750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb6690, sub_0bb6750)

struct Unk_T1365Point
{
    float m_x, m_y;   // passed by value in one xmm register [V]
};

// Rect part (same layout as Unk_Rect_14d7f10).  Its inline constructor zeroes the object and runs
// the rect constructor, as 0xbb6870 does before it stores the widget vtable.
class Unk_T1365RectBase
{
public:
    Unk_T1365RectBase()
    {
        m_top = 0;
        m_bottom = 0;
        m_left = 0;
        m_right = 0;
        sub_0aef940(this);
    }
    virtual Unk_Rect_14d7f10 GetRect() const;            // +0x00 0x6f6680
    virtual void SetRect(const Unk_Rect_14d7f10& rect);  // +0x08 0x6f66a0

    uint32_t m_top;      // +0x08
    uint32_t m_bottom;   // +0x0c
    uint32_t m_left;     // +0x10
    uint32_t m_right;    // +0x14
};

class Unk_T1365TimeBar : public Unk_T1365RectBase
{
public:
    Unk_T1365TimeBar();
    virtual bool vf_10();                                 // +0x10 0xaf0770
    virtual void OnPress(Unk_T1365Point p);               // +0x18
    virtual void vf_20();                                 // +0x20 0x6f66c0
    virtual void OnDrag(Unk_T1365Point p);                // +0x28
    virtual void OnWheel(Unk_T1365Point p, int32_t delta);   // +0x30
    virtual void vf_38();                                 // +0x38 0x75cd30
    virtual void vf_40();                                 // +0x40 0x6f66d0
    virtual void Draw(Unk_WindowContext* ctx);            // +0x48
    virtual void Layout(Unk_Rect_14d7f10* pParent);       // +0x50
    virtual void DrawTicks(Unk_WindowContext* ctx);       // +0x58
    virtual float GetLength() = 0;                        // +0x60
    virtual float GetTime() = 0;                          // +0x68
    virtual void SetTime(float t) = 0;                    // +0x70

    bool IsDragging() const;

    const Unk_Rect_14d7f10* Rect() const { return (const Unk_Rect_14d7f10*)(const void*)this; }

    int32_t m_mode;    // +0x18 0 none, 1 time, 2 window start, 3 window end, 4 whole window
    float   m_start;   // +0x1c visible window start, fraction of GetLength()
    float   m_end;     // +0x20 visible window end
};

// @func 0x00bb6870
Unk_T1365TimeBar::Unk_T1365TimeBar()
{
    m_mode = 0;
    m_start = 0.0f;
    m_end = 1.0f;
}

// @func 0x00bb68c0
bool Unk_T1365TimeBar::IsDragging() const
{
    return m_mode != 0;
}

// @func 0x00bb68d0
// Wheel over the time strip (y 0..24): scales the window length by 1.25^-delta (at least 0.5),
// keeping the point under the cursor fixed, then clamps the window to [0, length].
void Unk_T1365TimeBar::OnWheel(Unk_T1365Point p, int32_t delta)
{
    if (!(p.m_x >= 0.0f))
        return;
    const float w = (float)(m_right - m_left);
    if (!(w >= p.m_x) || !(p.m_y >= 0.0f) || !(24.0f >= p.m_y))
        return;
    const float length = GetLength();
    const float frac = p.m_x / w;
    const float s = GetLength() * m_start;
    const float e = GetLength() * m_end;
    const float len = e - s;
    float newLen = len * (float)pow(1.25, (double)-delta);
    newLen = newLen > 0.5f ? newLen : 0.5f;
    const float newS = frac * (len - newLen) + s;
    const float newE = e - (1.0f - frac) * (len - newLen);
    const float end = newS < 0.0f ? newLen : newE;
    float start;
    float stop;
    if (end > length) {
        const float d = length - newLen;
        start = 0.0f > d ? 0.0f : d;
        stop = length;
    } else {
        start = 0.0f > newS ? 0.0f : newS;
        stop = end;
    }
    m_start = start / GetLength();
    m_end = stop / GetLength();
}

// @func 0x00bb6a50
// Press: y 0..24 is the time strip (mode 1); y 26..46 is the window bar, where the 12-pixel
// handles select modes 2 / 3 and the rest of the window mode 4.
void Unk_T1365TimeBar::OnPress(Unk_T1365Point p)
{
    const uint32_t right = m_right;
    const uint32_t left = m_left;
    const float s = GetLength() * m_start;
    const float length = GetLength();
    const float e = GetLength() * m_end;
    const float length2 = GetLength();
    m_mode = 0;
    if (!(p.m_x >= 0.0f) || !((float)(m_right - m_left) >= p.m_x))
        return;
    if (p.m_y >= 0.0f && 24.0f >= p.m_y) {
        m_mode = 1;
        return;
    }
    if (!(p.m_y >= 26.0f) || !(46.0f >= p.m_y))
        return;
    const float w = (float)(int32_t)(right - 8 - left);
    const uint32_t x0 = (uint32_t)(int64_t)(w * s / length + 4.0f);
    const float f0 = (float)x0;
    if (p.m_x >= f0 && (float)(x0 + 12) >= p.m_x) {
        m_mode = 2;
        return;
    }
    const uint32_t x1 = (uint32_t)(int64_t)(w * e / length2 + 4.0f);
    const float f1 = (float)x1;
    if (f1 >= p.m_x && p.m_x >= (float)(int32_t)(x1 - 12)) {
        m_mode = 3;
        return;
    }
    if (f1 >= p.m_x && !(p.m_x < f0))
        m_mode = 4;
}

// @func 0x00bb6bd0
// Drag: the x position maps to a time over the whole strip, clamped to [0, length].
void Unk_T1365TimeBar::OnDrag(Unk_T1365Point p)
{
    if (m_mode == 0)
        return;
    const float w = (float)(m_right - m_left);
    const float s = GetLength() * m_start;
    const float e = GetLength() * m_end;
    const float length = GetLength();
    const bool inside = p.m_x >= 0.0f && w >= p.m_x;
    const float outside = p.m_x < 0.0f ? 0.0f : length;
    switch (m_mode) {
    case 1:
        SetTime(inside ? s + (p.m_x / w) * (e - s) : outside);
        return;
    case 2: {
        const float t = inside ? (p.m_x / w) * length : outside;
        const float lim = e + -0.5f;
        const float v = lim < t ? lim : t;
        m_start = v / GetLength();
        return;
    }
    case 3: {
        const float t = inside ? (p.m_x / w) * length : outside;
        const float lim = s + 0.5f;
        const float v = lim > t ? lim : t;
        m_end = v / GetLength();
        return;
    }
    case 4: {
        const float t = inside ? (p.m_x / w) * length : outside;
        const float half = (e - s) * 0.5f;
        float newS = t - half;
        float newE = half + t;
        if (0.0f > newS) {
            newE -= newS;
            newS -= newS;   // INFERRED spelling: the image computes newS - newS (0 for finite values)
        }
        if (newE > length) {
            const float d = newE - length;
            newS -= d;
            newE -= d;
        }
        m_start = newS / GetLength();
        m_end = newE / GetLength();
        return;
    }
    default:
        return;
    }
}

// @func 0x00bb6e00
// Time strip (y 0..24) with a 1-unit grid and the current-time marker, then the window bar
// (y 26..46) with its two handles, and the window start / end as text above the widget.
void Unk_T1365TimeBar::Draw(Unk_WindowContext* ctx)
{
    const Unk_Rect_14d7f10 r = GetRect();
    const int32_t w = (int32_t)(r.field_14 - r.field_10);
    const float length = GetLength();
    const float s = GetLength() * m_start;
    const float e = GetLength() * m_end;
    const float len = e - s;
    const float cur = GetTime();
    float frac = 0.0f;
    if (len != 0.0f)
        frac = (cur - s) / len;
    const float wf = (float)w;
    const int32_t xCur = (int32_t)(wf * frac);
    const bool visible = frac >= 0.0f && 1.0f >= frac && length > 0.0f;

    sub_0aefab0(&r, ctx, 1, 5, w + 1, 0x19, 0xff000000);
    if (visible)
        sub_0aefb20(&r, ctx, xCur - 3, 1, xCur + 5, 0x11, 0x15, 0xff000000);
    sub_0aefa80(&r, ctx, 0xc0878280, 0.0f, 4.0f, wf, 24.0f);
    sub_0aefab0(&r, ctx, 0, 4, w, 0x18, 0xffffffff);
    for (float t = (float)(uint32_t)s + 1.0f; e > t; t += 1.0f) {
        const int32_t x = (int32_t)(int64_t)((t - s) / len * (float)(r.field_14 - r.field_10));
        sub_0aefb60(&r, ctx, x, 6, x, 0x16, 0xc0000000);
    }
    if (len > 0.0f && wf / 200.0f > len)
        DrawTicks(ctx);

    if (visible) {
        const float x0 = (float)(xCur - 4);
        const float x1 = (float)(xCur + 4);
        sub_0aefaf0(&r, ctx, 0xff8c8480, x0, 0.0f, x1, 16.0f, 20.0f);
        sub_0aefb20(&r, ctx, (int32_t)x0, 0, (int32_t)x1, 0x10, 0x14, 0xffffffff);
    }
    sub_0aefab0(&r, ctx, 1, 0x1b, w + 1, 0x2f, 0xff000000);
    sub_0aefab0(&r, ctx, 0, 0x1a, w, 0x2e, 0xffffffff);
    if (length > 0.0f) {
        const float scale = (float)(w - 8) / length;
        const int32_t xs = (int32_t)(scale * s);
        const int32_t xe = (int32_t)(scale * e);
        sub_0aefa80(&r, ctx, 0xc0878280, (float)(xs + 2), 28.0f, (float)(xe + 6), 44.0f);
        sub_0aefab0(&r, ctx, xs + 2, 0x1c, xe + 6, 0x2c, 0xffffffff);
        sub_0aefa80(&r, ctx, 0xff8c8480, (float)(xs + 4), 30.0f, (float)(xs + 16), 42.0f);
        sub_0aefab0(&r, ctx, xs + 4, 0x1e, xs + 16, 0x2a, 0xffffffff);
        sub_0aefa80(&r, ctx, 0xff8c8480, (float)(xe - 8), 30.0f, (float)(xe + 4), 42.0f);
        sub_0aefab0(&r, ctx, xe - 8, 0x1e, xe + 4, 0x2a, 0xffffffff);
    }
    sub_0aefdd0(&r, ctx, 0xffffffff, "%.2f", 0.0f, -15.0f, 0.75f, 0.75f, (double)s);
    sub_0aefdd0(&r, ctx, 0xffffffff, "%8.2f", (float)(w - 0x3f), -15.0f, 0.75f, 0.75f, (double)e);
}

// @func 0x00bb7310
// Takes a 0x2e-high strip from side 1 of the parent.  The four 2-pixel cuts of that strip are
// computed into a temporary and discarded (original behaviour), so the strip is used uncut.
void Unk_T1365TimeBar::Layout(Unk_Rect_14d7f10* pParent)
{
    Unk_Rect_14d7f10 r = sub_0aef970(pParent, 1, 0x2e);
    Unk_Rect_14d7f10 cut = sub_0aef970(&r, 0, 2);
    cut = sub_0aef970(&r, 1, 2);
    cut = sub_0aef970(&r, 2, 2);
    cut = sub_0aef970(&r, 3, 2);
    (void)cut;
    SetRect(r);
}

// @func 0x00bb73a0
// One tick per 1/30 of a time unit inside the window (y 8..20).
void Unk_T1365TimeBar::DrawTicks(Unk_WindowContext* ctx)
{
    const float s = GetLength() * m_start;
    const float e = GetLength() * m_end;
    const uint32_t w = m_right - m_left;
    const uint32_t first = (uint32_t)(int64_t)__builtin_ceilf(s * 30.0f);
    const uint32_t last = (uint32_t)(int64_t)(e * 30.0f);
    if (first > last)
        return;
    const float pxPerUnit = (float)w / (e - s);
    for (uint32_t i = first; i <= last; i++) {
        const float t = (float)i / 30.0f;
        if (t > s) {
            const int32_t x = (int32_t)(int64_t)((t - s) * pxPerUnit);
            sub_0aefb60(Rect(), ctx, x, 8, x, 0x14, 0x80800000);
        }
    }
}
