// t1ps4/src/game/menu/menucontrolpage.cpp (TU 374, 0x2f6050..0x2fcc1e, 47 functions).
// Path evidence: AddControl assertion at 0x2f6328. Reconstructed by menu4.
// Pages borrow consecutive slots from a shared 548-pointer pool. The active page
// stores focus in its children, an inactive one remembers an index at +0xd8.
#include "unk/menu-page.h"
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/script.h"
#include "unk/render.h"
#include "unk/game-hud.h"
#include "unk/level.h"
#include "unk/save.h"
#include "unk/movie.h"
#include "unk/ndlib-gui.h"
#include "unk/msg.h"
#include "unk/text.h"
#include <string.h>
#include <math.h>
#include <stdio.h>

#define PAGE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/menucontrolpage.cpp"

namespace {
using Page = Unk_14a7e40;
static Control* g_158c220[0x1120 / sizeof(Control*)];
static int g_158d340;
static float g_151b7c0 = 1, g_151b7c4 = 1; // [V] updated at 0x2f8d50 and 0x2f8d7e

template<class T> inline T& at(void* p, int offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
inline int column(Control* c)
{
    if (!c->m_80) return 0;
    int x = int16_t(c->m_80->m_60);
    return x < -1 ? -1 : x > 2 ? 2 : x;
}
inline Control* selected(const Page* p)
{
    for (int i = 0; i < p->m_ac; ++i)
        if (p->m_b0[i]->m_08) return p->m_b0[i];
    return nullptr;
}
inline int indexOf(const Page* p, const Control* c)
{
    for (int i = 0; i < p->m_ac; ++i)
        if (p->m_b0[i] == c) return i;
    return -1;
}
}

// @func 0x002f6050
Unk_14a7e40::Unk_14a7e40(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
    m_b0 = nullptr;
    m_ac = 0;
    m_e0 = -1;
    m_e4 = 0;
    m_f8 = nullptr;
    m_e8 = false;
    m_dc = 0;
    m_e9 = false;
    m_ec = 0;
    m_f0 = 2;
    m_a8 |= 0x1000;
    m_d8 = 0;
}

// @func 0x002f60f0 sym=_ZN11Unk_14a7e40D2Ev
// @func 0x002f6190 sym=_ZN11Unk_14a7e40D0Ev
Unk_14a7e40::~Unk_14a7e40()
{
    if (m_b0) {
        for (int i = 0; i < m_ac; ++i) delete m_b0[i];
        memset(m_b0, 0, m_ac * sizeof(Control*));
    }
    m_ac = 0;
}

// @func 0x002f6230
void AddControl(Page* p, Control* c)
{
    using Query = bool (*)(void*);
    if (at<Query*>(g_156a488, 0)[4](g_156a488)) {
        if (c->m_id == 0xb861a261 || c->m_id == 0xc79a65b5 || c->m_id == 0x4edba895)
            return;
    }
    int i = p->m_ac;
    if (!i) p->m_b0 = g_158c220 + g_158d340;
    ++g_158d340;
    ++p->m_ac;
    p->m_b0[i] = c;
    c->m_88 = p;
    c->vf_50(false);
    int flags = p->m_a8;
    if (flags & 0x80) c->m_0c = 600.0f;
    else if (flags & 0x10000) c->m_0c = 400.0f;
    else {
        void* settings = LookupPointerOrDefault(0x7e2632bb, nullptr);
        bool alternate = flags & 0x400;
        RECON_ASSERT(settings, "pDcSettings", PAGE_FILE, "AddControl", alternate ? 0x89 : 0x8f);
        c->m_0c = at<float>(settings, alternate ? 0x10 : 0xc);
    }
}

// @func 0x002f63a0
void* sub_02f63a0(const void* page, uint32_t id)
{
    auto p = static_cast<const Page*>(page);
    for (int i = 0; i < p->m_ac; ++i)
        if (p->m_b0[i]->m_id == id) return p->m_b0[i];
    return nullptr;
}

// @func 0x002f63e0
void sub_02f63e0(Page* p)
{
    if (p->m_08) {
        int i = p->m_e0;
        sub_02f64d0(p, p->m_b0[i >= 0 && i < p->m_ac ? i : 0]);
    } else p->m_d8 = 0;
    for (int i = 0; i < p->m_ac; ++i)
        p->m_b0[i]->GetDataSource()->vf_038();
    p->m_ec = 0;
}

// @func 0x002f64d0
void sub_02f64d0(Page* p, Control* c)
{
    if (!p->m_08) {
        int i = indexOf(p, c);
        p->m_d8 = i < 0 ? 0 : i;
        return;
    }
    if (Control* prev = selected(p)) prev->vf_50(false);
    if (c && c->vf_58()) c->vf_50(true);
    else sub_02f65e0(p, 0, 1);
}

// @func 0x002f65a0
Control* sub_02f65a0(Page* p)
{
    return selected(p);
}

// @func 0x002f65e0
void sub_02f65e0(Page* p, int dx, int dy)
{
    Control* cur = selected(p);
    int col = cur ? column(cur) : 0;
    bool valid = cur && cur->vf_58();
    if (!(dx | dy)) return;
    if (!valid) {
        if (cur) {
            auto settings = cur->sub_0338390();
            if (p->m_ac <= 0) return;
            uint16_t raw = settings->m_60;
            for (int i = 0; i < p->m_ac; ++i)
                if (p->m_b0[i]->vf_58() && p->m_b0[i]->sub_0338390()->m_60 == raw)
                    return sub_02f64d0(p, p->m_b0[i]);
        }
        for (int i = 0; i < p->m_ac; ++i)
            if (p->m_b0[i]->vf_58()) return sub_02f64d0(p, p->m_b0[i]);
        return;
    }
    if (dx) {
        int target = col + dx;
        target = target < 0 ? 0 : target > 2 ? 2 : target;
        if (target == col) return;
        Control* best = nullptr;
        float distance = 1.0e20f;
        for (int i = 0; i < p->m_ac; ++i) {
            Control* c = p->m_b0[i];
            if (column(c) == col || !c->vf_58()) continue;
            int delta = __builtin_abs(target - column(c));
            int prior = best ? __builtin_abs(target - column(best)) : 0x7fffffff;
            float d = __builtin_fabsf(c->m_90[1] - cur->m_90[1]);
            if (delta < prior || (delta == prior && distance > d)) {
                best = c;
                distance = d;
            }
        }
        if (best) sub_02f64d0(p, best);
        return;
    }

    int start = indexOf(p, cur);
    int i = (start + dy + p->m_ac) % p->m_ac;
    do {
        if (p->m_b0[i]->vf_58()) {
            Control* c = p->m_b0[i];
            if (column(c) == col || c->vf_18()) break;
        }
        i = (i + dy + p->m_ac) % p->m_ac;
    } while (i != start);
    if (i == start) return;
    Control* c = p->m_b0[i];
    sub_02f64d0(p, c);
    auto settings = c->sub_0338390();
    if (!settings) return;
    uint64_t type = at<uint64_t>(settings, 0x10);
    if (uint32_t(type) == 0x18) {
        auto src = c->GetDataSource();
        int columns = src->vf_130();
        int pos = sub_031e3f0(src, src->vf_000()) % columns;
        if (dy <= 0) {
            int last = src->vf_050();
            pos += last - last % columns;
            if (last <= pos) pos = last;
        }
        src->vf_008(sub_031e3f0(src, pos));
    } else if (uint32_t(type) == 7 && (type & (1ull << 52))) {
        auto src = c->GetDataSource();
        int lo = src->vf_048(), hi = src->vf_050();
        while (hi > lo && !src->vf_0b8(hi)) --hi;
        while (hi > lo && !src->vf_0b8(lo)) ++lo;
        src->vf_008(sub_031e3f0(src, dy < 0 ? hi : lo));
    }
}

// @func 0x002f6ba0
int sub_02f6ba0(const Page* p, const Control* c)
{
    return indexOf(p, c);
}

// @func 0x002f6be0
const Control* sub_02f6be0(const Page* p)
{
    return selected(p);
}

// @func 0x002f6c20
uint32_t sub_02f6c20(const void* page)
{
    auto p = static_cast<const Page*>(page);
    if (p->m_08) {
        auto c = selected(p);
        return c ? c->m_id : 0;
    }
    int i = p->m_d8;
    return i >= 0 && i < p->m_ac ? p->m_b0[i]->m_id : 0;
}

// @func 0x002f6c90
void Unk_14a7e40::vf_a8()
{
    uint32_t id;
    if (m_id == 0xf08d9786 || m_id == 0x85bffff6) {
        switch (at<int32_t>(g_156a488, 0x2f30)) {
        case 1: id = 0x0c9b4ab6; break;
        case 2: id = 0xd8e3038b; break;
        case 3: id = 0xfa2c9871; break;
        case 4: id = 0xa25cebac; break;
        case 5: id = 0xc8d44e0b; break;
        default: return;
        }
    } else {
        if (!m_f8 || !(id = at<uint32_t>(m_f8, 0x78))) return;
    }
    if (sub_02f63a0(this, id)) Unk_14a7e40::vf_a0(id);
}

// @func 0x002f6d40
void Unk_14a7e40::vf_98(bool active, bool preserve)
{
    Control::vf_50(active);
    if (!active) {
        for (int i = 0; i < m_ac; ++i) m_b0[i]->vf_88();
        if (Control* c = selected(this)) {
            c->vf_50(false);
            m_d8 = indexOf(this, c);
        } else m_d8 = 0;
        return;
    }
    Unk_0339520 update = {g_158d680, 0, 0.0f, 0};
    if (!preserve) m_100 = m_f8 && (at<uint8_t>(m_f8, 0x47) & 0x20) ? 0.0f : 1.0f;
    for (int i = 0; i < m_ac; ++i) {
        m_b0[i]->vf_80();
        m_b0[i]->vf_30(&update);
    }
    if (m_d8 >= 0) sub_02f64d0(this, m_b0[m_d8]);
    m_f0 = 2;
    if (g_15dee08[0x32] && (m_a8 & 0x4000) && at<int>(g_15c1f80, 0xf144) != 3)
        sub_03a60f0(g_15c1f80);
}

// @func 0x002f6f60
bool Unk_14a7e40::vf_70()
{
    for (int i = 0; i < m_ac; ++i)
        if (m_b0[i]->vf_70()) return true;
    return false;
}


// INFERRED: local view of the three 0x108-byte records passed by 0x317430.
struct Unk_02f7100
{
    float x, y, width, height;
    int count;
    Control* items[30];
};
static_assert(sizeof(Unk_02f7100) == 0x108, "column stride");
using Column = Unk_02f7100;
namespace {
inline float* bounds(Control* c) { return reinterpret_cast<float*>(c->m_a0); }
inline void setBounds(float* out, float x, float y, float w, float h)
{
    out[0] = x;
    out[1] = y;
    out[2] = w;
    out[3] = h;
}
inline bool hasLabel(const Unk_031cd10Params& label)
{
    return label.m_00 && (label.m_00 != 5 || label.m_08[3]);
}
}

// @func 0x002f6fc0
float sub_02f6fc0(void*, const Unk_MenuDrawCtx* ctx, Column* col, Control** items, int n, float width)
{
    float top = col->y;
    float offset = 0;
    if (n <= 0) return offset + (top - top);
    float left = col->x;
    for (int i = 0; i < n; ++i) {
        Control* c = items[i];
        if (c->sub_0338390() && at<int16_t>(c->sub_0338390(), 0x6c) != -1) {
            top = at<int16_t>(c->sub_0338390(), 0x6c);
            offset = 0;
        }
        float h = c->vf_48(ctx).y;
        if (h != 0 && (c->m_a8 & 0x8000000)) offset += g_151b7bc;
        setBounds(bounds(c), left, top + offset, width, h);
        offset += h;
    }
    return offset + (top - col->y);
}

// @func 0x002f7100
float sub_02f7100(void* page, const Unk_MenuDrawCtx* ctx, Column* cols)
{
    float bottom = 0;
    float heights[3] = {};
    for (int i = 0; i < 3; ++i) {
        Column& col = cols[i];
        if (col.count)
            heights[i] = col.height = sub_02f6fc0(page, ctx, &col, col.items, col.count, col.width);
        float end = heights[i] + col.y;
        bottom = end <= bottom ? bottom : end;
    }
    for (int i = 0; i < 3; ++i) {
        Column& col = cols[i];
        float space = bottom - (heights[i] + col.y);
        if (0 >= space) continue;
        int n = 0;
        for (int j = 0; j < col.count; ++j)
            n += (col.items[j]->m_a8 >> 24) & 1;
        if (!n) continue;
        space /= n;
        for (int j = 0; j < col.count; ++j)
            if (col.items[j]->m_a8 & 0x1000000) {
                for (int k = j + 1; k < col.count; ++k) {
                    float* r = bounds(col.items[k]);
                    r[0] += 0.0f;
                    r[1] += space;
                }
            }
    }
    for (int i = 0; i < 3; ++i) cols[i].count = 0;
    return bottom;
}

// @func 0x002f7390
void sub_02f7390(void* page, void* context, void* scratch)
{
    auto p = static_cast<Page*>(page);
    auto ctx = static_cast<Unk_MenuDrawCtx*>(context);
    auto cols = static_cast<Column*>(scratch);
    float gap = p->m_f8 ? float(at<int>(p->m_f8, 0x50)) : 100.0f;
    float rects[32][4];
    // The original checks capacity only after assigning the scratch pointers.
    for (int i = 0; i < p->m_ac; ++i) p->m_b0[i]->m_a0 = uintptr_t(rects[i]);
    RECON_ASSERT(p->m_ac < 32, "m_numControls < kMaxControlsPerPage", PAGE_FILE, "PerformLayout", 0x1b5);
    float full = 0, span = 0;
    bool fixed = false;
    for (int j = 0; j < 3; ++j) {
        Column& col = cols[j];
        bool haveX = false, haveY = false;
        for (int i = 0; i < p->m_ac; ++i) {
            Control* c = p->m_b0[i];
            int index = column(c);
            if (index < 0) {
                float w = c->vf_48(ctx).x;
                full = w <= full ? full : w;
            } else if (index == j) {
                float w = c->vf_48(ctx).x;
                col.width = w <= col.width ? col.width : w;
                if (!c->sub_0338390()) continue;
                auto s = c->sub_0338390();
                if (!haveX && at<int16_t>(s, 0x6e) != -1) {
                    col.x = at<int16_t>(c->sub_0338390(), 0x6e);
                    haveX = fixed = true;
                }
                s = c->sub_0338390();
                if (!haveY && at<int16_t>(s, 0x6c) != -1) {
                    col.y = at<int16_t>(c->sub_0338390(), 0x6c);
                    haveY = true;
                }
            }
        }
        if (col.width != 0) {
            span += col.width;
            if (j && cols[j-1].width != 0) span += gap;
            if (j < 2) cols[j+1].x = (col.width + col.x) + gap;
        }
    }
    float saved[3];
    for (int i = 0; i < 3; ++i) {
        saved[i] = cols[i].y;
        if (cols[i].width != 0) span = cols[i].width + cols[i].x;
    }
    float total = full > span ? full : span;
    for (int i = 0; i < p->m_ac; ++i) {
        Control* c = p->m_b0[i];
        int j = column(c);
        if (j >= 0) {
            Column& col = cols[j];
            col.items[col.count++] = c;
            continue;
        }
        float y = sub_02f7100(p, ctx, cols);
        if (c->sub_0338390() && at<int16_t>(c->sub_0338390(), 0x6c) != -1)
            y = at<int16_t>(c->sub_0338390(), 0x6c);
        float top = y;
        if (c->sub_0338390() && at<int16_t>(c->sub_0338390(), 0x6c) != -1)
            top = at<int16_t>(c->sub_0338390(), 0x6c);
        float h = c->vf_48(ctx).y;
        float extra = h != 0 && (c->m_a8 & 0x8000000) ? 0.0f + g_151b7bc : 0;
        setBounds(bounds(c), 0, top + extra, total, h);
        cols[0].y = cols[1].y = cols[2].y = y + ((top - y) + (extra + h));
    }
    sub_02f7100(p, ctx, cols);
    for (int i = 0; i < 3; ++i) cols[i].y = saved[i];

    float x0 = 100000, y0 = 100000, x1 = 0, y1 = 0;
    for (int i = 0; i < p->m_ac; ++i) {
        float* r = bounds(p->m_b0[i]);
        if (r[2] != 0) {
            x0 = x0 <= r[0] ? x0 : r[0];
            float right = r[2] + r[0];
            x1 = right <= x1 ? x1 : right;
        }
        if (r[3] != 0) {
            y0 = y0 <= r[1] ? y0 : r[1];
            float end = r[1] + r[3];
            y1 = end <= y1 ? y1 : end;
        }
    }
    float width = x1 - x0, height = y1 - y0;
    float x = (at<float>(ctx, 0x38) - width) * 0.5f, y;
    memcpy(p->m_90, &at<float>(ctx, 0x30), 16);
    if (p->m_a8 & 0x400) {
        p->m_90[2] = width + 40 > 400 ? width + 40 : 400;
        p->m_90[0] = (at<float>(ctx, 0x38) - p->m_90[2]) * 0.5f;
        bool title = sub_031e3a0(p->GetDataSource());
        float h = (title ? height + 50 : height) + 0.0f;
        p->m_90[3] = h;
        p->m_90[1] = (at<float>(ctx, 0x3c) - h) * 0.5f;
        y = (title ? p->m_90[1] + 50 : p->m_90[1]) + 0.0f;
        setBounds(p->m_b8, x, y, width, height);
    } else {
        if (fixed) x = 96;
        if (p->m_a8 & 0x10000) {
            p->m_e8 = false;
            x = 120;
            y = 660 - height;
        } else if (at<uint8_t>(ctx, 0x44) || height > 250 || (p->m_a8 & 0x21000)) {
            p->m_e8 = false;
            y = 114;
        } else {
            p->m_e8 = true;
            y = height * -0.5f + 485;
            if (620 < height + y) y -= (height + y) - 620;
        }
        if (!(p->m_a8 & 0x1000)) {
            float label = 0;
            if (sub_031e3a0(p->GetDataSource())) {
                void* font = ctx->m_00;
                auto transform = sub_03389b0(p, false);
                Unk_MenuColorXform color(ctx->m_xform);
                sub_031ac90(&color, &transform);
                label = sub_031ce40(font, &color, sub_03382b0(p), 0, false, false).x;
            }
            if (hasLabel(p->GetDataSource()->vf_070(0, 0))) {
                void* font = ctx->m_00;
                auto transform = sub_03389b0(p, false);
                Unk_MenuColorXform color(ctx->m_xform);
                sub_031ac90(&color, &transform);
                auto params = p->GetDataSource()->vf_070(0, 0);
                float w = sub_031cf30(font, &color, &params).x;
                label = label > w ? label : w;
            }
            if (label != 0) {
                float available = (x - 60) - 120;
                float w = label < 300 ? label : 300;
                setBounds(p->m_c8, 120, y, w, height);
                if (w > available) x += w - available;
                p->m_c8[0] = (x - 60) - w;
            }
        }
        setBounds(p->m_b8, x, y, width, height);
        p->m_90[1] = y - 25;
        p->m_90[3] = (height + 25) + 27;
    }
    for (int i = 0; i < 3; ++i) {
        cols[i].x += x;
        cols[i].y += y;
    }
    for (int i = 0; i < p->m_ac; ++i) {
        Control* c = p->m_b0[i];
        float* r = bounds(c);
        r[0] += x;
        r[1] += y;
        c->vf_40(r);
        c->m_a0 = 0;
    }
    if (p->m_f0) --p->m_f0;
}

// @func 0x002f8150
Unk_MenuRect sub_02f8150(const Page* p, const Unk_MenuRect* rect)
{
    if (p->m_a8 & 4)
        return {rect->x, rect->y + 100, rect->w + 0.0f, rect->h - 200};
    return {p->m_90[0], p->m_90[1] - 10, p->m_90[2] + 0.0f, p->m_90[3] + 20};
}

// @func 0x002f81d0
int sub_02f81d0(const Page* p)
{
    auto c = selected(p);
    return c ? c->vf_68() : 0;
}

// @func 0x002f8220
bool sub_02f8220(const Page* p)
{
    return !(p->m_a8 & 1) && !uint8_t(sub_02f81d0(p)) && !p->m_e9;
}

// @func 0x002f8290
bool sub_02f8290(const Page* p)
{
    if (p->m_a8 & 2) return false;
    auto c = selected(p);
    return !c || (uint8_t(c->vf_68()) ^ 1);
}

// @func 0x002f82f0
bool sub_02f82f0(const Page* p)
{
    return !(p->m_a8 & 0x2000001) && !p->m_e9;
}

// @func 0x002f8310
bool sub_02f8310(const Page* p)
{
    return (p->m_a8 & 0x4000000) != 0;
}

// @func 0x002f8320
bool sub_02f8320(const Page* p)
{
    return (p->m_a8 & 0x8000000) != 0;
}

// @func 0x002f8330
bool sub_02f8330(const Page* p)
{
    return !(p->m_a8 & 0x402);
}

// @func 0x002f8340
int sub_02f8340(const Page* p)
{
    const Control* c = selected(p);
    if (!c) return -1;
    auto settings = c->sub_0338390();
    if (!settings || settings->m_10 != 7) return -1;
    auto source = c->GetDataSource();
    return sub_031e3f0(source, source->vf_000());
}

// @func 0x002f83f0
void sub_02f83f0(Page* p, void* settings)
{
    p->m_f8 = settings;
    p->m_dc = at<int>(settings, 0x88);
}


// @func 0x002f8410
void Unk_14a7e40::vf_30(void* input)
{
    auto u = static_cast<Unk_0339520*>(input);
    auto settings = LookupPointerOrDefault(m_f8 ? at<uint32_t>(m_f8, 0x98) : 0x99e55e57, nullptr);
    if (m_f8 && !at<int>(g_16970f0, 0xf7c)) {
        sub_0c84610(2);
        sub_0c84640("ControlPage - %s\n", "");
    }

    Control* cur = selected(this);
    if (m_08 && (!cur || !(cur->m_a8 & 0x2000000))) {
        for (int i = 0; i < m_ac; ++i) {
            Control* c = m_b0[i];
            if ((c->m_a8 & 0x2000000) && c->vf_58() && c->GetDataSource()->vf_150()) {
                sub_02f64d0(this, c);
                break;
            }
        }
    }
    Control* previous = selected(this);
    if (m_08 && (!previous || !previous->vf_58()) && m_ac >= 2)
        sub_02f65e0(this, 0, 1);

    bool changed = false;
    if (uint8_t(sub_02f81d0(this))) {
        m_ec += u->m_0c * 5;
        if (m_ec > 1) m_ec = 1;
    } else {
        m_ec -= u->m_0c * 5;
        if (m_ec < 0) m_ec = 0;
        int mask = previous && previous->GetDataSource()->vf_150() ? previous->vf_60() : 0;
        if (u->m_08 == 1 && !(mask & 8)) sub_02f65e0(this, 0, -1);
        else if (u->m_08 == 2 && !(mask & 16)) sub_02f65e0(this, 0, 1);
        else if (u->m_08 == 3 && !(mask & 2)) {
            if (sub_0317340(u->m_00) == this) {
                static_cast<Page*>(sub_0309370(u->m_00))->vf_98(true, false);
                vf_98(false, false);
            } else sub_02f65e0(this, -1, 0);
        } else if (u->m_08 == 4 && !(mask & 4)) sub_02f65e0(this, 1, 0);
        if (selected(this) != previous) {
            bool alternate = (m_a8 & 0x400) ||
                (selected(this) && selected(this)->sub_0338390() &&
                 int16_t(selected(this)->sub_0338390()->m_60) > 0);
            sub_030f3a0(alternate ? 4 : 3);
            changed = true;
        }
    }
    cur = selected(this);
    for (int i = 0; i < m_ac; ++i) {
        Control* c = m_b0[i];
        void* host = u->m_00;
        uint32_t event = !changed && c == cur && c->vf_78() ? u->m_08 : 0;
        Unk_0339520 update = {host, event, u->m_0c, u->m_10};
        c->vf_30(&update);
    }

    auto& lang = g_1a89630;
    int system = lang.sub_0bea150();
    if ((m_a8 & 0x10) && system != lang.m_languages[lang.m_current[1]].m_id &&
        lang.sub_0bea100(1, system) >= 0 && u->m_08 == 8) {
        lang.sub_0be9f40(1, lang.sub_0bea150());
        lang.sub_0be9f40(3, lang.sub_0bea150());
    }
    if (m_a8 & 0x20) {
        if (m_08 && (at<uint64_t>(g_156a480, 0x910) & 0xa10) == 0xa10) {
            m_e4 += u->m_0c * 0.2f;
            if (m_e4 > 1) m_e4 = 1;
        } else {
            m_e4 -= u->m_0c;
            if (m_e4 < 0) m_e4 = 0;
        }
    }
    if (!uint8_t(sub_02f81d0(this))) {
        uint32_t menu = sub_0317300(u->m_00);
        uint32_t id = sub_03170c0(u->m_00);
        if (!cur || !(cur->m_a8 & 0x4000000)) {
            for (int i = 0; i <= GetDataSource()->vf_050(); ++i) {
                uint32_t action = GetDataSource()->vf_148(i);
                if (!action) continue;
                uint32_t event = GetDataSource()->vf_078(i, 0);
                if (event && u->m_08 == event) {
                    void* host = u->m_00;
                    HandleControlClicked(host, action, sub_02f8340(this));
                    if (sub_0317300(u->m_00) != menu || sub_03170c0(u->m_00) != id) break;
                }
            }
        }
    }
    if (m_08) {
        float step = at<float>(g_156a480, 0x138) * 4;
        float target = g_151b7c4 = (m_a8 & 0x400) ? 0 : 1;
        if (target > g_151b7c0) {
            g_151b7c0 += step;
            if (target < g_151b7c0) g_151b7c0 = target;
        } else if (g_151b7c0 > target) {
            g_151b7c0 -= step;
            if (target > g_151b7c0) g_151b7c0 = target;
        }
    }
    m_100 = m_100 < 1 ? m_100 + (1.0f / at<float>(settings, 0x1c)) * u->m_0c : 1;
}

// @func 0x002f8e10
bool sub_02f8e10(const Page* p)
{
    auto& lang = g_1a89630;
    int id = lang.sub_0bea150();
    return (p->m_a8 & 0x10) && id != lang.m_languages[lang.m_current[1]].m_id &&
           lang.sub_0bea100(1, id) >= 0;
}

// UNRESOLVED: no caller or parameter evidence. The entire body is a single ret.
// @func 0x002f8e70
void sub_02f8e70() {}


// INFERRED: 0x4c bytes copied for each child, including the 0x30-byte base.
struct Unk_02f9ba0 : Unk_MenuDrawCtx
{
    float rect[4];
    uint32_t m_40[3];
    Unk_02f9ba0(void* font, const Unk_MenuColorXform& style)
        : Unk_MenuDrawCtx{font, style} {}
};

using PageContext = Unk_02f9ba0;

namespace {
inline float fade(float t)
{
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    return t + (1 - t) * 0.0f;
}

inline Unk_MenuColorXform faded(const Unk_MenuColorXform& base, float alpha)
{
    Unk_MenuColorXform transform;
    Unk_Vec4 color(_mm_set_ps(alpha, 1, 1, 1));
    auto src = sub_031aac0(&transform, &color);
    Unk_MenuColorXform out(base);
    sub_031ac90(&out, src);
    return out;
}
}

float sub_02f9aa0(const Page*);

// @func 0x002f8e80
void Unk_14a7e40::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* input)
{
    auto ctx = static_cast<const PageContext*>(input);
    Unk_MenuColorXform base(ctx->m_xform);
    auto s = static_cast<float*>(LookupPointerOrDefault(m_f8 ? at<uint32_t>(m_f8, 0x98) : 0x99e55e57, nullptr));
    auto source = [&]() { return static_cast<const Control*>(this)->GetDataSource(); };
    auto drawText = [&](const Unk_MenuColorXform& style, const char* text, const float* rect,
                        int mode, int align, uint8_t flags) {
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &style, text, rect, mode, align, flags, box, false, false, false);
    };
    auto titleColor = [&](bool useSettings) {
        auto layer = sub_03389b0(this, useSettings);
        Unk_MenuColorXform color(base);
        sub_031ac90(&color, &layer);
        return color;
    };
    if (m_a8 & 0x10000) {
        void* renderer[2];
        sub_03266f0(renderer, ctx->m_00);
        Unk_MenuRect r(m_b8[0] - 20 + int(0.5f + ctx->m_xform.m[8]),
                       m_b8[1] - 10 + int(0.5f + ctx->m_xform.m[9]), m_b8[2] + 40, m_b8[3] + 20);
        sub_032a570(renderer, win, &r, ctx->m_xform.m[4] * 0.8f);
    }
    if (m_a8 & 0x400) {
        if (sub_031e3a0(source())) {
            float rect[4];
            if (m_a8 & 4) setBounds(rect, ctx->rect[0], ctx->rect[1]+100, ctx->rect[2]+0.0f, 50);
            else setBounds(rect, m_90[0], m_90[1]-10, m_90[2]+0.0f, 50);
            auto color = titleColor(true);
            drawText(color, sub_03382b0(this), rect, 1, 2, 0);
        }
    } else {
        float a = fade((m_100 - s[5]) / (s[6] - s[5]));
        Unk_MenuColorXform transform;
        Unk_Vec4 vec(_mm_set_ps(a, 1, 1, 1));
        sub_031ac90(&base, sub_031aac0(&transform, &vec));
        float rect[4] = {0, m_b8[1], m_b8[0] - 60, m_b8[3]};
        if (sub_031e3a0(source())) {
            if (!(m_a8 & 0x1000)) {
                auto color = titleColor(false);
                drawText(color, sub_03382b0(this), m_c8, 2, 0, 0);
            } else {
                if (sub_0aebb90(g_181a770)) sub_031e0f0(ctx->m_00, false);
                if (sub_0aebb90(g_181a770)) sub_031e0f0(ctx->m_00, true);
                auto color = titleColor(true);
                void* font = ctx->m_00;
                auto size = sub_031ce40(font, &color, sub_03382b0(this), 0, false, false);
                setBounds(rect, 96, 54, 1088, size.y);
                if (g_15dee08[0x32] && m_id != 0xd168be5c) {
                    int team = at<int>(sub_03a6f50(g_15c1f80), 0x1adc);
                    uint32_t ids[] = {0x7fd19ddd, 0xe30c8079};
                    uint8_t saved = g_159b218[0x34c];
                    g_159b218[0x34c] = 0;
                    font = ctx->m_00;
                    Unk_MenuColorXform tint;
                    auto info = GetTeamInfo(g_15d5d40, team, team, false);
                    auto layer = sub_031aa60(&tint, info.m_04);
                    Unk_MenuColorXform style(base);
                    sub_031ac90(&style, layer);
                    auto tex = sub_0af54e0(ids[team], 1);
                    Unk_031cd10Params params;
                    params.m_00 = 5;
                    params.m_08[0] = params.m_08[1] = params.m_08[2] = 0;
                    params.m_08[3] = tex.m_words[0];
                    params.m_18 = tex.m_words[1];
                    params.m_1c = tex.m_index;
                    params.m_20 = 0;
                    params.m_24 = -1;
                    params.m_28 = 1;
                    sub_031cd10(font, win, &style, &params, rect, 0, 1);
                    g_159b218[0x34c] = saved;
                    rect[0] += 64;
                }
                drawText(color, sub_03382b0(this), rect, 0, 0, 0);
            }
        }
        const char* footer = source()->vf_058(0, 6);
        if (footer && *footer) {
            float r[] = {0, 0, ctx->rect[2], ctx->rect[3] - 80};
            Unk_MenuColorXform layer;
            layer.m[0] = 0.65f;
            layer.m[4] = 0.85f;
            Unk_MenuColorXform style(base);
            sub_031ac90(&style, &layer);
            drawText(style, footer, r, 1, 2, 1);
        }
        if (m_e4 != 0) {
            uint32_t color = uint32_t(int(m_e4 * (m_e4 * 38.25f) * ctx->m_xform.m[4])) << 24;
            float top = m_b8[1], bottom = top + m_b8[3] - 4;
            for (int i = 0; i < 16; i += 5) {
                float dx = int(0.5f + ctx->m_xform.m[8]);
                float dy = int(0.5f + ctx->m_xform.m[9]);
                float left = sub_02f9aa0(this);
                float t = float(i) / 15;
                Unk_MenuRect r(left - 1 + dx - 4, t*top + (1-t)*bottom + dy - 1, 4, 2);
                sub_031c120(ctx->m_00, win, &r, color);
            }
        }
        RECON_ASSERTF(at<int>(g_156a488, 0x34c8), "g_pGameInfo->m_enableNpTrophies",
                      PAGE_FILE, "Draw", 0x4c7, "Save data cannot be from another user on PS4, yet we THINK it is!");
        if ((m_a8 & 0x100) && !at<int>(g_156a488, 0x34c8)) {
            Unk_031cd10Params params;
            params.m_00 = 0x16;
            memset(params.m_08, 0, 16);
            params.m_18 = params.m_20 = 0;
            params.m_1c = params.m_24 = -1;
            params.m_28 = 1;
            float r[] = {144, m_b8[1] + m_b8[3] - 40, 100, 100};
            sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, r, 0, 0);
        }
    }
    DrawControls(this, win, const_cast<PageContext*>(ctx));
    if (m_a8 & 0x800000) {
        Unk_MenuColorXform style(ctx->m_xform);
        float a = sub_031aab0(&style).m[3];
        float phase = (float(at<int>(g_156a480, 0x130)) / 300) * 3.14159274f;
        Unk_Vec4 color(_mm_set_ps((sinf(phase)+1) * 0.5f * a, 1, 1, 1));
        sub_031aac0(&style, &color);
        float r[] = {1150, 620, 200, 160};
        drawText(style, at<const char*>(g_156a488, 0x3500), r, 0, 0, 0);
    }
}


// @func 0x002f9aa0
float sub_02f9aa0(const Page* p)
{
    if (p->m_a8 & 0x1000) return -20;
    if (sub_031e3a0(p->GetDataSource()) || hasLabel(p->GetDataSource()->vf_070(0, 0)))
        return p->m_b8[0] - 30;
    return -20;
}

// @func 0x002f9ba0
void DrawControls(void* page, Unk_WindowContext* win, void* context)
{
    auto p = static_cast<Page*>(page);
    auto ctx = static_cast<PageContext*>(context);
    bool inOrder = p->m_id == 0x84c708cf;
    auto s = static_cast<float*>(LookupPointerOrDefault(
        p->m_f8 ? at<uint32_t>(p->m_f8, 0x98) : 0x99e55e57, nullptr));
    RECON_ASSERT(s, "pDcSettings", PAGE_FILE, "DrawControls", 0x4f3);

    Control* active = selected(p);
    auto draw = [&](int index, Control* last) {
        auto color = faded(ctx->m_xform, fade((p->m_100 - s[5]) / (s[6] - s[5])));
        if (!last) g_151b7b0 = g_151b7b4 = g_151b7b8 = 1;
        Control* c = last ? last : p->m_b0[index];
        uint32_t id = p->m_f8 && c->m_80 ? at<uint32_t>(c->m_80, 8) : 0;
        if (id && id == at<uint32_t>(p->m_f8, 0x90)) {
            color = faded(ctx->m_xform, fade(p->m_100 / s[0]));
            if (at<uint8_t>(s, 0x20)) g_151b7b0 = fade(p->m_100 / s[0]);
            g_151b7b4 = fade((p->m_100 - s[2]) / (s[1] - s[2]));
            g_151b7b8 = fade(p->m_100 / s[0]);
        } else if (last) {
            g_151b7b0 = g_151b7b4 = g_151b7b8 = 1;
        } else if (id && id == at<uint32_t>(p->m_f8, 0x94)) {
            color = faded(ctx->m_xform, fade((p->m_100 - s[3]) / (s[4] - s[3])));
        }
        PageContext child(*ctx);
        child.m_xform = color;
        (last ? last : p->m_b0[index])->Draw(win, &child);
        if (g_158d344) {
            float* r = (last ? last : p->m_b0[index])->m_90;
            Unk_MenuRect box(r[0]+3, r[1]+3, r[2]-6, r[3]-6);
            sub_031c120(ctx->m_00, win, &box, 0x40ff0000);
        }
    };
    for (int i = 0; i < p->m_ac; ++i)
        if (p->m_b0[i] != active || inOrder) draw(i, nullptr);
    float amount = sub_0ba1150();
    sub_0ba1140(1);
    sub_031bc70(ctx->m_00, win);
    if (active && !inOrder) draw(0, active);
    sub_0ba1140(amount);
}

// @func 0x002fa500
int Unk_14a7e40::vf_60()
{
    Control* c = selected(this);
    if (c && static_cast<const Control*>(c)->GetDataSource()->vf_150()) return c->vf_60();
    return 0;
}

Unk_MenuColorXform sub_02fbb40(const Page*);
void sub_02fbb90(void*, float);
// @func 0x002fa5a0
void sub_02fa5a0(Page* p, Unk_WindowContext* win, PageContext* ctx,
                 const Unk_MenuColorXform* parent, const Unk_MenuRect* area)
{
    if (p->m_a8 & 0x18000) return;
    auto s = static_cast<float*>(LookupPointerOrDefault(
        p->m_f8 ? at<uint32_t>(p->m_f8, 0x98) : 0x99e55e57, nullptr));
    p->vf_60();
    int flags = p->m_a8;
    bool confirm = sub_02f82f0(p);
    bool extra = sub_02f8330(p) && at<uint8_t>(ctx, 0x44);
    bool language = sub_02f8e10(p);

    Unk_MenuColorXform scale;
    scale.m[0] = 0.75f;
    Unk_MenuColorXform tinted(scale);
    Unk_Vec4 gray(_mm_set_ps(1, 0.8f, 0.8f, 0.8f));
    Unk_MenuColorXform combined(*sub_031aac0(&tinted, &gray));
    sub_031ac90(&combined, parent);
    Unk_MenuColorXform color(combined);
    float t = fade((p->m_100 - s[5]) / (s[6] - s[5]));
    Unk_MenuColorXform alpha;
    Unk_Vec4 white(_mm_set_ps(t, 1, 1, 1));
    sub_031ac90(&color, sub_031aac0(&alpha, &white));
    color = p->vf_10(&color);
    color.m[4] = t * parent->m[4];

    bool inset = p->m_a8 & 0x400;
    float x = area->x + (inset ? 20 : 96);
    float y = area->y + area->h + (inset ? 5 : -35);
    float w = area->w + (inset ? -40 : -192);
    float r[] = {x, y, w, 100};
    char buf[64];
    auto text = [](uint32_t id) { return sub_0be50f0(&g_1a89460, id); };
    auto measure = [&](const char* str) {
        return sub_031ce40(ctx->m_00, &color, str, 0, false, false).x;
    };
    auto draw = [&](const char* str, int mode) {
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &color, str, r, mode, 0, 0, box, false, false, false);
    };
    auto button = [&](const char* icon, uint32_t id, int mode, bool advance) {
        snprintf(buf, sizeof(buf), "%s %s", icon, text(id));
        buf[63] = 0;
        float width = measure(buf);
        draw(buf, mode);
        if (advance) r[0] += width + 20;
    };

    if (flags & 0x4000000) {
        button(ctx->m_40[2] ? "|X|" : "|C|", 0xcbfac302, 2, false);
    } else if ((flags & 0x8000000) && g_15dee08[0x32]) {
        button(ctx->m_40[2] ? "|X|" : "|C|", 0x3b0bd611, 2, false);
    }
    if (confirm) {
        uint32_t id = 0xd9791b19;
        if (g_15dee08[0x32] && p->m_id == 0xda1f28d9) {
            uint32_t value = at<uint32_t>(sub_04057e0(), 0xc);
            if (value != at<uint32_t>(sub_03a6f50(g_15c1f80), 0x2fc)) id = 0xdb87e858;
        }
        button(ctx->m_40[2] ? "|C|" : "|X|", id, 0, true);
    }
    if (flags & 0x10000000) {
        char other[64];
        snprintf(buf, sizeof(buf), "%s %s", "|S|", text(at<int>(&g_181dc20, 0x140) ? 0xccc1ab8b : 0xd65fe6a));
        snprintf(other, sizeof(other), "%s %s", "|S|", text(at<int>(&g_181dc20, 0x140) ? 0xd65fe6a : 0xccc1ab8b));
        float a = measure(buf), b = measure(other);
        draw(buf, 0);
        r[0] += (a > b ? a : b) + 20;
        if (sub_0810ac0().m_value != g_1647ac4.m_value)
            button("|T|", at<uint8_t>(g_156a488, 0x33e4) ? 0xeca17f7e : 0xf592bd8a, 0, true);
    }
    if (extra) {
        auto label = text(0x5be3b79b);
        float width = measure(label);
        draw(label, 0);
        r[0] += width + 20;
    }
    if (!g_15dee08[0x32] && (flags & 0x8000000))
        button(ctx->m_40[2] ? "|X|" : "|C|", 0x3b0bd611, 0, false);

    Control* cur = selected(p);
    if (!cur || !(cur->m_a8 & 0x4000000)) {
        auto page = static_cast<const Page*>(p);
        for (int i = page->GetDataSource()->vf_050(); i >= 0; --i) {
            if (!page->GetDataSource()->vf_148(i)) continue;
            const char* label = page->GetDataSource()->vf_058(i, 0);
            if (!label || !*label) continue;
            auto params = page->GetDataSource()->vf_070(i, 0xe22838bd);
            if (hasLabel(params)) {
                float icon[] = {r[2] - 32 + r[0], r[1] - 4, 32, 32};
                r[0] -= 36;
                sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, icon, 1, 1);
            }
            float width = measure(label);
            draw(label, 0);
            r[0] += 20 + width;
        }
    }
    if (language) {
        auto& lang = g_1a89630;
        int id = lang.sub_0bea150();
        if (id == -1 || id == lang.m_languages[lang.m_current[1]].m_id) return;
        snprintf(buf, sizeof(buf), "|S| %s", text(lang.m_languages[id].m_nameId));
        void* font = ctx->m_00;
        Unk_MenuColorXform large;
        large.m[0] = 1.4f;
        Unk_MenuColorXform style(color);
        sub_031ac90(&style, &large);
        float target[] = {x + 0.0f, y - 5, w, 100}, box[4] = {};
        sub_031c850(font, win, &style, buf, target, 1, 0, 0, box, false, false, false);
    }
}



// @func 0x002fb5a0
void sub_02fb5a0(Unk_WindowContext* win, const PageContext* context, Page* p, float alpha)
{
    PageContext ctx(*context);
    Unk_HudQuadState state;
    state.m_batch = win;
    memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    if (sub_0aebb90(g_181a770)) sub_031e0f0(ctx.m_00, true);
    auto transform = sub_02fbb40(p);
    sub_031ac90(&ctx.m_xform, &transform);

    void* material = nullptr;
    if (sub_07a0370(g_1524a70.field_48, 0xd006e7b5)) {
        auto level = sub_079f680(g_1524a70.field_48, 0x1ad3445f);
        auto table = at<Unk_MaterialTable*>(level, 0x178);
        uint32_t index = sub_0afe000(table, "general/hud/gallery/Default");
        if (index != 0xffffffff) material = at<uint8_t*>(table, 8) + 40ull * index;
    } else if (!(p->m_a8 & 0x40000)) sub_02fbb90(win, alpha);

    float saved = sub_0ba1150();
    sub_0ba1140(((p->m_a8 & 0x400) ? 1 : g_151b7c0) * (1 - p->m_ec));
    sub_0ba1140(1);
    if (!at<uint8_t>(&ctx, 0x44) && !(p->m_a8 & 0x404) && p->m_e8) {
        Unk_MenuColorXform color(ctx.m_xform);
        Unk_031cd10Params params;
        params.m_00 = 10;
        memset(params.m_08, 0, 16);
        params.m_18 = params.m_20 = 0;
        params.m_1c = params.m_24 = -1;
        params.m_28 = 1;
        sub_031cd10(ctx.m_00, win, &color, &params, ctx.rect, 1, 0);
    }
    Column cols[3];
    for (Column& c : cols) {
        c.x = c.y = c.width = 0;
        c.count = 0;
    }
    sub_02f7390(p, &ctx, cols);
    Unk_MenuRect viewport(ctx.rect[0], ctx.rect[1], ctx.rect[2], ctx.rect[3]);
    auto box = sub_02f8150(p, &viewport);
    box.x += int(0.5f + ctx.m_xform.m[8]);
    box.y += int(0.5f + ctx.m_xform.m[9]);
    if ((p->m_a8 & 0x100400) && material && !(p->m_a8 & 0x800)) {
        bool clear = sub_03170c0(g_158d680) == 0x471007a1 &&
                     at<uint32_t>(at<void*>(g_158d680, 0x15a0), 8) == 0x64b1c3be;
        Unk_HudVec2 origin = {0, 0}, size = {1280, 720}, a = {0, 1}, b = {1, 0};
        Unk_Vec4f color = {0, 0, 0, clear ? 0 : alpha * 0.5f}, white = {1, 1, 1, 1};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &origin, &size, &color, &color, &a, &b, &white);
        if (sub_0af9ce0(&state, material, nullptr, nullptr)) {
            sub_0af9970(&state, &quad, 1);
            sub_0af9ab0(&state, false);
        }
    }
    if (!(p->m_a8 & 0x10800)) {
        void* renderer[2];
        sub_03266f0(renderer, ctx.m_00);
        if (p->m_a8 & 0x400) sub_032a570(renderer, win, &box, alpha);
    }
    p->Draw(win, &ctx);
    if (!(p->m_a8 & 0x10804)) {
        static const Unk_MenuRect standard(0, 54, 1280, 612);
        sub_02fa5a0(p, win, &ctx, &ctx.m_xform, p->m_a8 & 0x400 ? &box : &standard);
    }
    sub_0ba1140(saved);
}


// @func 0x002fbb40
Unk_MenuColorXform sub_02fbb40(const Page* p)
{
    if (!(p->m_a8 & 0x10000)) return Unk_MenuColorXform();
    Unk_MenuColorXform color;
    color.m[0] = 0.75f;
    return Unk_MenuColorXform(color);
}

// @func 0x002fbb90
void sub_02fbb90(void* batch, float alpha)
{
    auto level = sub_079f680(g_1524a70.field_48, 0x1ad3445f);
    auto table = at<Unk_MaterialTable*>(level, 0x178);
    uint32_t index = sub_0afe000(table, "general/hud/gallery/Default");
    void* material = index == 0xffffffff ? nullptr : at<uint8_t*>(table, 8) + 40ull * index;
    Unk_HudVec2 origin = {0, 0}, size = {1280, 720}, a = {0, 1}, b = {1, 0};
    Unk_Vec4f color = {0, 0, 0, alpha * 0.75f}, white = {1, 1, 1, 1};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &origin, &size, &color, &color, &a, &b, &white);
    Unk_HudQuadState state;
    state.m_batch = batch;
    memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    if (sub_0af9ce0(&state, material, nullptr, nullptr)) {
        sub_0af9970(&state, &quad, 1);
        sub_0af9ab0(&state, false);
    }
}

namespace {
inline void pageSeparator(Unk_WindowContext* win)
{
    if (win) {
        sub_0bac140(win);
        return;
    }
    auto item = static_cast<Unk_HudDrawItem*>(g_181db90.m_arena.Allocate(0x18, 0x10));
    RECON_ASSERTF(item, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h",
                  "PushItem", 0xcc, "HudDrawQueue is out of space");
    *static_cast<Unk_HudListNode*>(item) = {nullptr, nullptr};
    item->m_type = 0x3045;
    auto last = g_181db90.m_list.m_prev;
    item->m_next = last->m_next;
    item->m_prev = last;
    last->m_next->m_prev = item;
    item->m_prev->m_next = item;
}
inline float clampTime(float t)
{
    return t <= 1 ? (0 <= t ? t : 0) : 1;
}
}

// @func 0x002fbd30
void sub_02fbd30(Unk_WindowContext* win, PageContext* ctx, Page* from, Page* to,
                 int direction, float t, float alpha)
{
    float saved = sub_0ba1150();
    sub_0ba1140(g_151b7c0);
    if (at<uint8_t>(ctx, 0x44)) {
        if ((to && !(to->m_a8 & 0x40000)) || (from && !(from->m_a8 & 0x40000)))
            sub_02fbb90(win, alpha);
    } else {
        bool a = !(from->m_a8 & 4) && from->m_e8;
        bool b = !(to->m_a8 & 4) && to->m_e8;
        if (a || b) {
            Unk_031cd10Params params;
            params.m_00 = 10;
            memset(params.m_08, 0, 16);
            params.m_18 = params.m_20 = 0;
            params.m_1c = params.m_24 = -1;
            params.m_28 = 1;
            if (a == b) {
                sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, ctx->rect, 1, 0);
            } else {
                Unk_MenuColorXform layer;
                layer.m[4] = a ? 1 - t : t;
                void* font = ctx->m_00;
                Unk_MenuColorXform style(layer);
                sub_031ac90(&style, &ctx->m_xform);
                sub_031cd10(font, win, &style, &params, ctx->rect, 1, 0);
            }
        }
    }

    auto& base = ctx->m_xform;
    if ((from->m_a8 & 0x400) || (to->m_a8 & 0x400)) {
        Page* first = (from->m_a8 & 0x400) ? to : from;
        Page* second = (from->m_a8 & 0x400) ? from : to;
        float progress = direction < 0 ? 1 - t : t;
        float a = first == from ? 1 - progress : progress;
        float b = second == from ? 1 - progress : progress;
        auto tone = [&](uint32_t value) {
            Unk_MenuColorXform tint;
            auto layer = sub_031aa60(&tint, value);
            Unk_MenuColorXform result(base);
            sub_031ac90(&result, layer);
            return result;
        };
        auto dim = tone(0xff505050);
        if (second->m_id == 0xa0f9734a) dim = tone(0xff303030);
        Unk_MenuColorXform full(base);
        auto bg = sub_031ab10(&dim, &full, a*a);
        Unk_MenuColorXform shift;
        shift.m[4] = 0;
        shift.m[9] = 10;
        Unk_MenuColorXform initial(base);
        sub_031ac90(&initial, &shift);
        Unk_MenuColorXform end(base);
        auto fg = sub_031ab10(&initial, &end, b*b);
        PageContext back(ctx->m_00, bg);
        memcpy(back.rect, ctx->rect, 16);
        memcpy(back.m_40, ctx->m_40, 12);
        PageContext front(ctx->m_00, fg);
        memcpy(front.rect, ctx->rect, 16);
        memcpy(front.m_40, ctx->m_40, 12);
        sub_02fb5a0(win, &back, first, alpha * bg.m[4]);
        pageSeparator(win);
        sub_02fb5a0(win, &front, second, alpha * fg.m[4]);
    } else {
        Unk_MenuColorXform a;
        a.m[8] = float(-direction) * 0.0f;
        a.m[4] = 0;
        sub_031ac90(&a, &base);
        a = sub_031ab10(&base, &a, clampTime(t / 0.3f));
        auto first = sub_02fbb40(from);
        sub_031ac90(&a, &first);
        Unk_MenuColorXform b;
        b.m[8] = float(direction) * 0.0f;
        b.m[4] = 0;
        sub_031ac90(&b, &base);
        b = sub_031ab10(&b, &base, clampTime((t - 0.7f) / 0.3f));
        auto second = sub_02fbb40(to);
        sub_031ac90(&b, &second);

        PageContext out(ctx->m_00, a);
        memcpy(out.rect, ctx->rect, 16);
        memcpy(out.m_40, ctx->m_40, 12);
        PageContext in(ctx->m_00, b);
        memcpy(in.rect, ctx->rect, 16);
        memcpy(in.m_40, ctx->m_40, 12);
        Column left[3], right[3];
        for (int i = 0; i < 3; ++i) {
            left[i].x = left[i].y = left[i].width = 0;
            left[i].count = 0;
            right[i].x = right[i].y = right[i].width = 0;
            right[i].count = 0;
        }
        sub_02f7390(from, &out, left);
        sub_02f7390(to, &in, right);
        void* renderer[2];
        sub_03266f0(renderer, ctx->m_00);
        float squared = t*t;
        float blend = (from->m_a8 & 0x10000) ? 1 : squared;
        if (to->m_a8 & 0x10000) blend = 0;
        Unk_MenuRect viewport(ctx->rect[0], ctx->rect[1], ctx->rect[2], ctx->rect[3]);
        auto start = sub_02f8150(from, &viewport);
        auto finish = sub_02f8150(to, &viewport);
        auto mix = [&](float x, float y) { return x + blend*(y - x); };
        Unk_MenuRect box(mix(start.x, finish.x), mix(start.y, finish.y),
                         mix(start.w, finish.w), mix(start.h, finish.h));

        // INFERRED: this block is constructed even though the callee is a single ret.
        struct {
            Unk_MenuRect rect;
            float bounds[4];
            uint32_t m_20;
            float m_24, m_28;
            uint8_t m_2c;
        } params;
        params.rect = box;
        const float delta[4] = {-25, -10, 50, 20};
        for (int i = 0; i < 4; ++i)
            params.bounds[i] = mix(from->m_b8[i], to->m_b8[i]) + delta[i];
        float f = t + t - 1;
        float k = 1 - __builtin_fabsf(f);
        params.m_20 = ctx->m_40[0];
        params.m_24 = ((f < 0 ? -1 : 1) * (1 - k*k) + 1) * 0.5f * direction;
        float v0 = from->m_a8 & 0x10800 ? 0 : 1;
        float v1 = to->m_a8 & 0x10800 ? 0 : 1;
        params.m_28 = ((1 - squared)*v0 + squared*v1) * alpha;
        params.m_2c = at<uint8_t>(ctx, 0x44);
        sub_0328420(renderer, win, &params);
        from->Draw(win, &out);
        pageSeparator(win);
        to->Draw(win, &in);
        static const Unk_MenuRect standard(0, 54, 1280, 612);
        if (!(to->m_a8 & 4))
            sub_02fa5a0(to, win, ctx, &b, to->m_a8 & 0x400 ? &box : &standard);
        if (!(from->m_a8 & 4))
            sub_02fa5a0(from, win, ctx, &a, from->m_a8 & 0x400 ? &box : &standard);
    }
    sub_0ba1140(saved);
}


// @func 0x002fcb30
void sub_02fcb30()
{
    g_158d340 = 0;
    memset(g_158c220, 0, sizeof(g_158c220));
}

// @func 0x002fcb50
bool Control::vf_18() { return false; }

// @func 0x002fcb60
void Control::vf_40(const float* rect)
{
    memcpy(m_90, rect, sizeof(m_90));
}

// @func 0x002fcb70
int Unk_14a7e40::vf_68()
{
    auto c = selected(this);
    return c ? c->vf_68() : 0;
}

// Both base hooks are single ret instructions in the image.
// @func 0x002fcbc0
void Control::vf_80() {}

// @func 0x002fcbd0
void Control::vf_88() {}

// @func 0x002fcbe0
void Unk_14a7e40::vf_a0(uint32_t id)
{
    sub_02f64d0(this, static_cast<Control*>(sub_02f63a0(this, id)));
}
