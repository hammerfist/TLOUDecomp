// TU 387, 17 functions, 0x003350c0..0x00337663 exclusive. Agent menu9.
// No .cpp path, only inline menucontrol.h assertions. CreateControl calls
// 0x3350c0, which installs vt_14ad610 + 16 over the TU 388 base.
// INFERRED: scrolling selection with a header and two layout builders.
#include "unk/menu-control.h"
#include "unk/menu-layout.h"
#include "unk/menu-host.h"
#include "unk/game-net.h"
#include "unk/text.h"
#include "unk/process.h"
#include <string.h>

static_assert(sizeof(Unk_14ad610) == 0x190, "control size");

// @func 0x003350c0 sym=_ZN11Unk_14ad610C2EPvjP18Unk_MenuDataSourceib
Unk_14ad610::Unk_14ad610(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, bool mode)
    : Unk_14ad830(id, source, flags, false), m_178(host)
{
    m_a8 = flags;
    m_184 = mode;
    m_180 = -1;
    m_188 = 0;
    m_18c = 0;
}

// @func 0x00335140
void Unk_14ad610::vf_30(void* event)
{
    Unk_14ad830::vf_30(event);
    auto* source = GetDataSource();
    sub_031e3f0(source, source->vf_000());
    GetDataSource()->vf_048();
    GetDataSource()->vf_050();
    if (static_cast<int*>(event)[2] != 5) return;
    if (sub_031e3c0(GetDataSource()))
    {
        GetDataSource()->vf_098(m_16c);
        HandleControlClicked(m_178, m_id, m_16c);
    }
    if (m_a8 & 0x40000)
    {
        m_180 = -1;
        sub_030fcc0(m_178, false);
    }
}

// @func 0x00335330
void Unk_14ad610::vf_80()
{
    GetDataSource()->vf_020();
}

static inline Unk_031cd10Params ImageParams(uint32_t id)
{
    return {id, 0, {}, 0, -1, 0, -1, 1};
}

static inline float HeaderHeight(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    if (!sub_031e3a0(c->GetDataSource())) return 0;
    void* font = ctx->m_00;
    return sub_031ce40(font, &ctx->m_xform, sub_03382b0(c), 0, false, false).y + 6;
}

Unk_Layout376* sub_03365a0(const Unk_14ad610*, int, bool);

// [V] The draw copy at 0x336392 extends 28 bytes beyond the common prefix.
struct Unk_0335390
{
    Unk_MenuDrawCtx ctx;
    uint8_t m_30[28];
};

// @func 0x00335390
void Unk_14ad610::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_MenuColorXform style(ctx->m_xform);
    const float x = m_90[0], y = m_90[1], w = m_90[2], h = m_90[3];
    if (h < 1) return;
    const auto* self = this;
    float header = HeaderHeight(this, ctx);
    float t = sub_03384d0(this, false, true).m[6];
    if (header != 0)
    {
        void* font = ctx->m_00;
        Unk_MenuColorXform background;
        auto* shade = sub_031aa60(&background, 0x50000000);
        Unk_MenuColorXform panel(style);
        sub_031ac90(&panel, shade);
        auto p = ImageParams(27);
        float rect[] = {x - 6, y, w + 12, 36};
        sub_031cd10(font, win, &panel, &p, rect, 1, 1);

        font = ctx->m_00;
        auto color = sub_0338950(1);
        Unk_MenuColorXform title(style);
        sub_031ac90(&title, &color);
        const char* text = sub_03382b0(this);
        float label[] = {x + 4, y + 0.0f, w, 36}, box[4] = {};
        sub_031c850(font, win, &title, text, label, 1, 1, 0, box, false, false, false);
    }

    auto* source = self->GetDataSource();
    int selected = sub_031e3f0(source, source->vf_000());
    self->GetDataSource()->vf_048();
    self->GetDataSource()->vf_050();
    self->GetDataSource()->vf_048();
    int last = self->GetDataSource()->vf_050();
    float width = sub_0338710(this);
    float top = y + header;
    Unk_MenuColorXform base;
    if (!(m_a8 & 4)) base.m[0] = 0.75f;
    Unk_MenuColorXform fade;
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    fade.m[4] = t + (1 - t) * 0.75f;
    Unk_MenuColorXform combined(base);
    sub_031ac90(&combined, &fade);
    sub_031ac90(&style, &combined);

    float bar[] = {x, top, 6, h};
    const float left = x + 6 + 10;
    const Unk_MenuSize bounds(width - 16, 0);
    int count = last + 1;
    auto scroll = ImageParams(13);
    scroll.m_08[2] = (uint32_t(0x4fffb / count) << 16) |
                     (int32_t(uint32_t(selected) * 65535) / count);
    sub_031cd10(ctx->m_00, win, &style, &scroll, bar, 1, 1);
    sub_0af95a0(int64_t(x - 4 + float(int(ctx->m_xform.m[8] + 0.5f))),
                int64_t(y - 4 + float(int(ctx->m_xform.m[9] + 0.5f))),
                int64_t(w) + 8, int64_t(h) + 8);

    auto measure = [&](Unk_Layout376* layout, float at) {
        Unk_MenuSize pos(left, at);
        sub_0301430(layout, ctx, &pos, &bounds);
        return layout->nodes[0].rect.h;
    };
    float delta = 0;
    if (selected < m_188)
    {
        for (int i = selected; i < m_188; ++i)
            delta -= measure(sub_03365a0(this, i, i == selected), top) + 4;
    }
    else
    {
        for (int i = m_188; i < selected; ++i)
            delta += measure(sub_03365a0(this, i, false), top) + 4;
    }
    float offset = delta + m_18c;
    m_18c = offset;
    m_188 = selected;
    offset = GetProcessDeltaTime() * offset * -10 + m_18c;
    m_18c = offset < 0 ? (offset > -h ? offset : -h) : (offset < h ? offset : h);

    // INFERRED: 0x380 bytes between the row array and next local, 12-byte
    // stride. As in the original there is no explicit capacity guard.
    struct Row { int index; float y, height; };
    Row rows[74];
    float center = top + m_18c;
    auto* layout = sub_03365a0(this, selected, true);
    float height = measure(layout, top);
    float cursor = (h - height) * 0.5f + center;
    rows[0] = {selected, cursor, height};
    int used = 1;
    auto otherHeight = [&](int i) {
        *layout = *sub_03365a0(this, i, false);
        return measure(layout, top);
    };
    auto prepend = [&](int i) {
        while (i > 0)
        {
            float size = otherHeight(--i);
            cursor -= size + 4;
            rows[used++] = {i, cursor, size};
            if (y > cursor) break;
        }
    };
    prepend(selected);
    int first = used - 1;
    bool shifted = cursor > y;
    if (shifted)
        for (int i = 0; i < used; ++i) rows[i].y -= cursor - y;
    cursor = rows[0].y + rows[0].height + 4;
    float bottom = y + h;
    for (int i = selected; i < last;)
    {
        float size = otherHeight(++i);
        rows[used++] = {i, cursor, size};
        cursor += size + 4;
        if (cursor > bottom) break;
    }
    if (!shifted && bottom > cursor)
    {
        for (int i = 0; i < used; ++i) rows[i].y += bottom - cursor;
        cursor = rows[first].y;
        prepend(rows[first].index);
    }

    for (int i = 0; i < used; ++i)
    {
        float at = rows[i].y;
        auto* item = sub_03365a0(this, rows[i].index, rows[i].index == selected);
        float end = at + measure(item, at);
        Unk_0335390 local{*ctx, {}};
        memcpy(local.m_30, reinterpret_cast<const uint8_t*>(ctx) + 0x30, 28);
        auto fadeEdge = [&](float distance) {
            float alpha = distance / 40;
            Unk_MenuColorXform edge;
            edge.m[4] = alpha < 0 ? 0 : alpha;
            sub_031ac90(&local.ctx.m_xform, &edge);
        };
        if (y > end - 40) fadeEdge(end - y);
        if (at + 40 > bottom) fadeEdge(bottom - at);
        item->clip = Unk_MenuRect(x, y, w, h);
        sub_0302950(item, win, &local.ctx);
    }
    g_181e640 = false;
}

// @func 0x003364f0
float sub_03364f0(const Unk_14ad610* control, const Unk_MenuDrawCtx* ctx)
{
    return HeaderHeight(control, ctx);
}

// @func 0x00336590
float sub_0336590(const Unk_14ad610* control)
{
    return sub_0338710(control);
}

static inline Unk_Layout376* BeginLayout()
{
    auto* layout = reinterpret_cast<Unk_Layout376*>(sub_0338fb0());
    sub_0301350(layout, 2);
    layout->inset = Unk_MenuRect(4, 0, 4, 0);
    return layout;
}

static inline Unk_Node376* SetSize(Unk_Node376* node, float w, float h)
{
    Unk_MenuSize size(w, h);
    return sub_0303050(node, &size);
}

static inline void AddIcon(Unk_Node376* parent, const Unk_031cd10Params& image, float size)
{
    auto* node = sub_0302dc0(parent, 0xce6f6e2d, 0, 0);
    Unk_MenuColorXform color;
    color.m[0] = 2;
    Unk_MenuColorXform style(color);
    auto* icon = sub_0302e70(node, &style, {image, 0}, 1, 0);
    SetSize(icon, size, size)->inset = Unk_MenuRect(2, 2, 2, 2);
}

static inline Unk_Node376* AddLabel(Unk_Node376* parent, const char* text, int align,
                                    float scale, const Unk_Vec4& color)
{
    auto* node = sub_0302dc0(parent, 0xf3d3f1a9, 0, 0);
    Unk_MenuColorXform base;
    base.m[0] = scale;
    Unk_MenuColorXform style(*sub_031aac0(&base, &color));
    return sub_0302f30(node, &style, text, 0, align, true, false, false);
}

// @func 0x003365a0
Unk_Layout376* sub_03365a0(const Unk_14ad610* c, int index, bool selected)
{
    auto* layout = BeginLayout();
    auto* root = layout->nodes;
    Unk_Vec4 gold(_mm_setr_ps(0.94901961f, 0.87843138f, 0.7019608f, 1));
    Unk_Vec4 white(_mm_setr_ps(1, 1, 1, 0.9f));
    Unk_MenuColorXform base;
    Unk_MenuColorXform style(*sub_031aa60(&base, selected ? 0x80808080 : 0x40000000));
    sub_0303060(root, &style, {ImageParams(32), 0});
    root->inset = Unk_MenuRect(8, 8, 8, 8);
    if (c->m_a8 & 0x40000000)
    {
        root->inset = Unk_MenuRect(1, 1, 1, 1);
        auto flag = c->GetDataSource()->vf_078(index, 0x3dcece4c);
        auto* row = sub_0302dc0(root, 0x2fa21e72, 1, 0);
        const char* label = c->GetDataSource()->vf_058(index, 0);
        if (flag)
            label = sub_031e190("%s (%s)\n", label, sub_0be50f0(&g_1a89460, 0x58541416));
        auto image = c->GetDataSource()->vf_070(index, 0);
        AddIcon(row, image, 60);
        auto* column = sub_0302dc0(row, 0x2fa21e72, 2, 0);
        SetSize(AddLabel(column, label, 0, 0.7f, gold), 820, 30);
        const char* second = c->GetDataSource()->vf_058(index, 2);
        SetSize(AddLabel(column, second, 2, 0.7f, white), 820, 30);
    }
    return layout;
}

static inline void AddSpace(Unk_Node376* parent, float height)
{
    auto* node = sub_0302dc0(parent, 0x750cea8f, 0, 0);
    Unk_MenuColorXform style;
    SetSize(sub_0302e70(node, &style, {ImageParams(0), 0}, 1, 1), 1, height);
}

// @func 0x00336a60
Unk_Layout376* sub_0336a60(const Unk_14ad610* c, int index)
{
    auto* layout = BeginLayout();
    auto* source = c->GetDataSource();
    Unk_Vec4 gold(_mm_setr_ps(0.94901961f, 0.87843138f, 0.7019608f, 1));
    Unk_Vec4 white(_mm_setr_ps(1, 1, 1, 0.9f));
    Unk_Vec4 grey(_mm_setr_ps(0.6f, 0.6f, 0.6f, 0.15f));
    Unk_MenuColorXform background;
    sub_031aac0(&background, &grey);
    if (!(c->m_a8 & 0x40000000)) return nullptr;
    auto* root = layout->nodes;
    auto* upper = sub_0302dc0(root, 0xbff4c4ed, 2, 0);
    Unk_MenuColorXform first(background);
    sub_0303060(upper, &first, {ImageParams(30), 0});
    auto image = source->vf_070(index, 0);
    const char* label = source->vf_058(index, 0);
    auto* row = sub_0302dc0(upper, 0x74c12d53, 1, 0);
    AddIcon(row, image, 140);
    auto* column = sub_0302dc0(row, 0x74c12d53, 2, 0);
    auto* title = AddLabel(column, label, 0, 0.8f, gold);
    title->inset = Unk_MenuRect(4, 4, 4, 4);
    SetSize(title, 430, 100);
    const char* second = source->vf_058(index, 2);
    SetSize(AddLabel(column, second, 1, 0.7f, white), 314, 40);
    AddSpace(root, 2);
    const char* description = source->vf_058(index, 1);
    auto* lower = sub_0302dc0(root, 0x2f197823, 2, 0);
    Unk_MenuColorXform last(background);
    sub_0303060(lower, &last, {ImageParams(30), 0});
    SetSize(AddLabel(lower, description, 0, 0.6f, white), 574, 290);
    AddSpace(root, 8);
    return layout;
}

static inline bool HasRows(const Control* c)
{
    int last = c->GetDataSource()->vf_050();
    int first = c->GetDataSource()->vf_048();
    return last - first != -1 || sub_031e3a0(c->GetDataSource());
}

// @func 0x003370e0
bool Unk_14ad610::vf_58()
{
    // Q14: Preserve the separate success and failure exits.
    if (HasRows(this)) return true;
    return false;
}

// @func 0x003371e0
Unk_MenuSize Unk_14ad610::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!HasRows(this)) return Unk_MenuSize(0, 0);
    float width = sub_0338710(this);
    float height = HeaderHeight(this, ctx);
    if (sub_0338390() && sub_0338390()->m_64)
        height = sub_0338390()->m_64;
    if (m_a8 & 0x40000000) width += 500;
    return Unk_MenuSize(width, height);
}

// @func 0x00337400
void Unk_14ad610::vf_50(bool active)
{
    Unk_14ad830::vf_50(active);
    auto tint = active ? vf_00() : vf_08();
    m_b0.sub_031ad50(&tint, 0, 0);
    auto inactive = vf_08();
    m_10c.sub_031ad50(&inactive, 0, 0);
    if (!(m_a8 & 0x40000)) return;
    if (active)
    {
        if (m_180 == -1)
        {
            auto* source = GetDataSource();
            m_180 = sub_031e3f0(source, source->vf_000());
        }
    }
    else if (sub_0314900(g_158d680, true, 0, nullptr) == 6)
    {
        auto* source = GetDataSource();
        source->vf_008(sub_031e3f0(source, m_180));
        m_180 = -1;
    }
}

// @func 0x003375a0
int Unk_14ad610::vf_60()
{
    return sub_031e3c0(static_cast<const Control*>(this)->GetDataSource()) ? 24 : 0;
}

// @func 0x00337610 sym=_ZN11Unk_14ad610D2Ev
// @func 0x00337620 sym=_ZN11Unk_14ad610D0Ev
Unk_14ad610::~Unk_14ad610() = default;

// @func 0x00337640
bool Control::vf_70()
{
    return false;
}

// @func 0x00337650
void Unk_14ad610::vf_a8(int, int)
{
    // Bare ret at 0x337650.
}

// @func 0x00337660
bool Unk_14ad610::vf_b0()
{
    return false;
}
