// t1ps4/src/game/menu/menucontrol.cpp, TU 388, 440 functions at 0x337670..0x370df0.
// Unique path in Control and settings assertions.
// The subclasses share Control teardown, including a virtual release on the data
// source. Settings colour records use alpha first, but draw transforms use alpha last.
#include "unk/menu-control.h"
#include "unk/game-hud.h"
#include "unk/movie.h"
#include "unk/level.h"
#include "unk/startup.h"
#include "unk/script.h"
#include "unk/game-net.h"
#include "unk/process.h"
#include "unk/menu-host.h"
#include "unk/menu-layout.h"
#include "unk/menu-page.h"
#include "unk/corelib-math.h"
#include "unk/sfx-process.h"
#include "unk/game-trophy.h"
#include "unk/menu-data.h"
#include "unk/sce-net.h"
#include "unk/text.h"
#include <stdio.h>
#include "unk/ndlib-gui.h"
#include "unk/ndlib-io.h"
#include "unk/save.h"
#include <string.h>
#include <math.h>
#include "unk/msg.h"
#include "unk/menu-score.h"

#define CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/menucontrol.cpp"

static_assert(sizeof(Control) == 0xb0, "Control with four bytes of tail padding");

// @func 0x00337670
Unk_Vec4 sub_0337670(Unk_Vec4f c)
{
    return _mm_setr_ps(c.m[1], c.m[2], c.m[3], c.m[0]);
}

// INFERRED: local view of the settings record selected by 0x7e2632bb.
// +0x24 is passed to the texture resolver, which can mutate the reference.
struct Unk_0337690
{
    float m_00, m_04, m_08;
    uint8_t pad_0c[8];
    float m_14[4];
    uint8_t m_24[16];
    Unk_Vec4f m_34;
    uint8_t m_44, pad_45[3];
    Unk_Vec4f m_48, m_58, m_68, m_78, m_88, m_98, m_a8;
};

static inline Unk_Vec4f RotateColor(Unk_Vec4f c)
{
    return {{c.m[1], c.m[2], c.m[3], c.m[0]}};
}

static inline void SetParams(Unk_031cd10Params& p, int kind)
{
    p.m_00 = kind;
    p.m_08[0] = p.m_08[1] = p.m_08[2] = p.m_08[3] = p.m_18 = 0;
    p.m_1c = -1;
    p.m_20 = 0;
    p.m_24 = -1;
    p.m_28 = 1.0f;
}

static inline void TextureParams(Unk_031cd10Params& p, Unk_HudTexRef tex)
{
    p.m_00 = 5;
    p.m_08[0] = 0;
    p.m_08[1] = 0;
    p.m_08[2] = 0x100;
    p.m_08[3] = tex.m_words[0];
    p.m_18 = tex.m_words[1];
    p.m_1c = tex.m_index;
    p.m_20 = 0;
    p.m_24 = -1;
    p.m_28 = 1.0f;
}

// @func 0x00337690
void InitControlSettings()
{
    if (g_1590d58)
        return;
    g_1590d58 = 1;
    auto* p = static_cast<Unk_0337690*>(LookupPointerOrDefault(0x7e2632bb, nullptr));
    RECON_ASSERT(p, "pDcSettings", CONTROL_FILE, "InitControlSettings", 0x59);
    auto& s = g_151b7f8;
    s.m_00 = p->m_04;
    s.m_04 = p->m_08;
    s.m_08 = RotateColor(p->m_58);
    s.m_18 = RotateColor(p->m_78);
    s.m_28 = RotateColor(p->m_88);
    s.m_38 = RotateColor(p->m_98);
    s.m_48 = RotateColor(p->m_a8);
    TextureParams(s.m_58, sub_0af6800(p->m_24));
    s.m_88 = -8.0f;
    s.m_8c = 12.0f;
    s.m_90 = 2.0f;
    s.m_94 = s.m_18;
    s.m_a4 = RotateColor(p->m_68);
    s.m_b4 = p->m_14[0];
    s.m_b8 = p->m_14[1];
    s.m_bc = p->m_14[2];
    s.m_c0 = p->m_14[3];
    s.m_c4 = RotateColor(p->m_34);
    Unk_HudTexRef tex = sub_0af6800(p->m_24);
    s.m_d4[0] = tex.m_words[0];
    s.m_d4[1] = tex.m_words[1];
    s.m_d4[2] = tex.m_index;
    s.m_e8 = p->m_44;
    s.m_ec = RotateColor(p->m_48);
    s.m_e0 = 8.0f;
    s.m_e4 = 0.0f;
    s.m_fc = 25.0f;
    s.m_100 = 0.47f;
    s.m_104 = 0.35f;
    s.m_108 = 0.15f;
    s.m_10c = 1.0f;
    s.m_110 = 0.7f;
    s.m_114 = 16;
    s.m_118 = 4.0f;
    s.m_11c = 0.0f;
}

static inline float UnitClamp(float x)
{
    return x > 0.0f ? (x < 1.0f ? x : 1.0f) : 0.0f;
}

// @func 0x00337960
uint32_t sub_0337960(float alpha)
{
    InitControlSettings();
    const float* c = g_151b7f8.m_94.m;
    return uint32_t(UnitClamp(c[0]) * 255.0f)
         | uint32_t(UnitClamp(c[1]) * 255.0f) << 8
         | uint32_t(UnitClamp(c[2]) * 255.0f) << 16
         | uint32_t(UnitClamp(alpha) * 255.0f) << 24;
}

// @func 0x00337a10
void InitControlButtonSettings()
{
    if (g_1590d59)
        return;
    g_1590d59 = 1;
    auto* p = static_cast<Unk_0337690*>(LookupPointerOrDefault(0x7e2632bb, nullptr));
    RECON_ASSERT(p, "pDcSettings", CONTROL_FILE, "InitControlButtonSettings", 0xa5);
    auto& s = g_151b918;
    s.m_00 = p->m_00;
    s.m_04 = {{0.4f, 0.8f, 1.0f, 1.0f}};
    s.m_14 = 1.0f;
    s.m_18 = 0.6f;
    SetParams(s.m_20, 0x1b);
    const float values[] = {4, 0, 8, 145, 138, 6, 0.35f, 2, 0.75f, 0.2f, 100};
    __builtin_memcpy(s.m_50, values, sizeof(values));
}

template <size_t N>
static inline void SetValues(float (&out)[N], const float (&values)[N])
{
    __builtin_memcpy(out, values, sizeof(out));
}

static inline void SetListDefaults(Unk_151b998& s, const Unk_0337690* p)
{
    s.m_8c = p->m_00;
    s.m_90 = p->m_08;
    s.m_00 = 0.75f;
    SetParams(s.m_08, 0x2f);
    SetValues(s.m_38, {4, 4, 4, 4, 8, 4, 16, 8});
    SetParams(s.m_58, 0x20);
    s.m_88 = 0.65f;
    SetValues(s.m_94, {2, 2, 10, 10, 0, 0, 0, 0.4f});
    SetParams(s.m_b8, 0x1e);
    s.m_e8 = 16;
    s.m_ec = 4;
    s.m_f0 = 0.5f;
    SetParams(s.m_f8, 0x2f);
    s.m_128 = 8;
    s.m_12c = 2;
    SetParams(s.m_130, 0x1e);
    SetValues(s.m_160, {4, 1, 0.3f, 0.3f, 0.3f, 0.3f});
    SetParams(s.m_178, 0x1e);
    SetParams(s.m_1a8, 12);
    SetParams(s.m_1d8, 11);
    SetValues(s.m_208, {0.6f, 0.6f, 0.6f, 0.5f, 0.5f});
    SetParams(s.m_220, 0x21);
    SetValues(s.m_250, {20, 0, 0.73f, 0.71f, 0.65f, 1, 0.85f, 0.85f,
                        1, 1, 1, 1, 28, 3, 0.75f, 0.7f, 0.75f, 76, 54, 10, 0.5f, 24});
    s.m_2a8 = 45;
    SetParams(s.m_2b0, 0x21);
    SetValues(s.m_2e0, {0, 0, 0, 0.18823531f, 4});
}

// @func 0x00337b10
void InitControlListSettings()
{
    if (g_1590d5a)
        return;
    g_1590d5a = 1;
    auto* p = static_cast<Unk_0337690*>(LookupPointerOrDefault(0x7e2632bb, nullptr));
    RECON_ASSERT(p, "pDcSettings", CONTROL_FILE, "InitControlListSettings", 0x10f);
    SetListDefaults(g_151b998, p);
}

// @func 0x00337f80
void InitControlDropdownSettings()
{
    if (g_1590d5c)
        return;
    g_1590d5c = 1;
    auto* p = static_cast<Unk_0337690*>(LookupPointerOrDefault(0x7e2632bb, nullptr));
    RECON_ASSERT(p, "pDcSettings", CONTROL_FILE, "InitControlDropdownSettings", 0x168);
    auto& s = g_151bf88;
    s.m_00 = RotateColor(p->m_34);
    s.m_10 = s.m_00;
    for (int i = 0; i < 3; ++i)
        s.m_10.m[i] *= 0.5f;
    TextureParams(s.m_20, sub_0af6800(p->m_24));
    s.m_50 = 8.0f;
    s.m_54 = p->m_00;
    s.m_58 = {{5, 0, 8, 0}};
    SetParams(s.m_68, 0x21);
}

// @func 0x003380e0
void sub_03380e0()
{
    g_1590d58 = 0;
    g_1590d59 = 0;
    g_1590d5a = 0;
    g_1590d5c = 0;
}

// @func 0x00338110
float sub_0338110()
{
    InitControlSettings();
    return g_151b7f8.m_c0;
}

// @func 0x00338130
Unk_031cd10Params* sub_0338130()
{
    InitControlSettings();
    return &g_151b7f8.m_58;
}

// @func 0x00338150
Control::Control(uint32_t id, Unk_MenuDataSource* dataSource, int flags)
{
    RECON_ASSERT(dataSource, "dataSource", CONTROL_FILE, "Control", 0x18f);
    m_id = id;
    m_pDataSource = dataSource;
    m_a8 = flags;
    // The original calls slot +0x50 before explicitly initializing +0x08.
    vf_50(false);
    Unk_MenuColorXform current = m_anim.sub_031aec0(false);
    m_anim.sub_031ad50(&current, 0, 0.0f);
    m_80 = nullptr;
    m_a0 = 0;
}

// @func 0x00338230 sym=_ZN7ControlD2Ev
// @func 0x00338270 sym=_ZN7ControlD0Ev
Control::~Control()
{
    if (m_pDataSource)
    {
        m_pDataSource->vf_018();
        m_pDataSource = nullptr;
    }
    m_88 = nullptr;
}

// @func 0x003382b0
const char* sub_03382b0(const Control* c)
{
    return c->m_pDataSource ? c->m_pDataSource->vf_040() : "";
}

// @func 0x003382d0
const char* sub_03382d0(const Control* c, int index)
{
    return c->m_pDataSource ? c->m_pDataSource->vf_058(index, 0) : "";
}

// @func 0x003382f0
bool sub_03382f0(const Control* c)
{
    const char* text = sub_03382b0(c);
    return text && *text;
}

// @func 0x00338320
bool Control::vf_58()
{
    return sub_031e3a0(static_cast<const Control*>(this)->GetDataSource());
}

// @func 0x00338380
void sub_0338380(Control* c, Unk_MenuControlSettings* settings)
{
    c->m_80 = settings;
}

// @func 0x00338390
Unk_MenuControlSettings* Control::sub_0338390() const
{
    return m_80;
}

// @func 0x003383a0
void Control::vf_30(void* p)
{
    m_anim.sub_031ad30(static_cast<const float*>(p)[3]);
    if (m_pDataSource)
        m_pDataSource->vf_028();
}

Unk_MenuColorXform sub_03384d0(Control* c, bool mode, bool check);

// @func 0x003383e0
void Control::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    void* font = ctx->m_00;
    Unk_MenuColorXform current = sub_03384d0(this, false, true);
    Unk_MenuColorXform color(current);
    sub_031ac90(&color, &ctx->m_xform);
    const char* text = sub_03382b0(this);
    float box[4] = {};
    sub_031c850(font, win, &color, text, m_90, 0, 1, 0, box, false, false, false);
}

// The settings vectors can be unaligned, unlike Unk_Vec4.  The image passes the record's
// address straight to 0x31aac0 (lea rsi, [g_151b7f8 + off]; e.g. 0x338762, 0x3387d0), which
// only reads it with dword loads, so no aligned copy is made here.
static inline Unk_MenuColorXform* SetColor(Unk_MenuColorXform& dst, const Unk_Vec4f& c)
{
    return sub_031aac0(&dst, reinterpret_cast<const Unk_Vec4*>(&c));
}

static inline bool CheckControl(Control* c)
{
    return static_cast<const Control*>(c)->GetDataSource()->vf_150() && c->vf_58();
}

// @func 0x003384d0
Unk_MenuColorXform sub_03384d0(Control* c, bool mode, bool check)
{
    bool overrideColor = (c->m_a8 & 0x10000000) != 0;
    if (check && !CheckControl(c) && !overrideColor)
    {
        InitControlSettings();
        Unk_MenuColorXform result;
        SetColor(result, g_151b7f8.m_28);
        return result;
    }
    // mode is passed in edx to 0x31aec0, which never reads it.
    Unk_MenuColorXform current = c->m_anim.sub_031aec0(mode);
    if (overrideColor && !CheckControl(c))
        SetColor(current, g_151b7f8.m_28);
    return Unk_MenuColorXform(current);
}

static inline float ControlWidth(const Control* c)
{
    return c->m_80 && c->m_80->m_62 ? float(c->m_80->m_62) : c->m_0c;
}

// @func 0x00338630
Unk_MenuSize Control::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_031e3a0(static_cast<const Control*>(this)->GetDataSource()))
        return Unk_MenuSize(0, 0);
    float width = ControlWidth(this);
    auto size = sub_031ce40(ctx->m_00, &ctx->m_xform, "", 0, false, false);
    return Unk_MenuSize(width, size.y);
}

// @func 0x00338710
float sub_0338710(const Control* c)
{
    return ControlWidth(c);
}

// @func 0x00338740
Unk_MenuColorXform Control::vf_00()
{
    InitControlSettings();
    Unk_MenuColorXform color;
    SetColor(color, g_151b7f8.m_a4);
    color.m[6] = 1.0f;
    if (!(m_a8 & 0x40000000))
        color.m[8] = g_151b7f8.m_b4;
    return color;
}

// @func 0x003387a0
Unk_MenuColorXform Control::vf_10(const Unk_MenuColorXform* src)
{
    InitControlSettings();
    Unk_MenuColorXform color(*src);
    float alpha = color.m[4];
    SetColor(color, g_151b7f8.m_a4);
    color.m[4] = alpha * g_151b7f8.m_a4.m[3];
    return color;
}

// @func 0x00338800
Unk_MenuColorXform Control::vf_08()
{
    InitControlSettings();
    Unk_MenuColorXform color;
    SetColor(color, g_151b7f8.m_18);
    return color;
}

// @func 0x00338840
float sub_0338840()
{
    InitControlSettings();
    float from = g_151b7f8.m_b8, to = g_151b7f8.m_bc;
    uint64_t ticks = __rdtsc() - g_1b76778;
    uint64_t freq = g_153d958;
    float time = float(ticks / freq) + float(ticks % freq) / float(freq);
    float t = UnitClamp((cosf(time + time) + 1.0f) * 0.5f);
    return t * to + (1.0f - t) * from;
}

// @func 0x00338950
Unk_MenuColorXform sub_0338950(float scale)
{
    Unk_MenuColorXform color;
    auto* out = SetColor(color, g_151b7f8.m_a4);
    out->m[0] = scale;
    return *out;
}

// @func 0x003389b0
Unk_MenuColorXform sub_03389b0(const Control* c, bool useSettings)
{
    if (useSettings)
    {
        InitControlSettings();
        Unk_MenuColorXform color;
        auto* out = SetColor(color, g_151b7f8.m_08);
        out->m[0] = g_151b7f8.m_00;
        return *out;
    }
    Unk_MenuColorXform base;
    base.m[0] = 1.25f;
    Unk_MenuColorXform result(base);
    Unk_MenuColorXform extra;
    sub_031ac90(&result, sub_031aae0(&extra, 0x8736fc45, 1.0f));
    return result;
}

// @func 0x00338a60
void Control::vf_50(bool active)
{
    InitControlSettings();
    if (m_08 != active)
    {
        g_151c020 = g_156a480->field_130;
        m_08 = active;
    }
    GetDataSource()->vf_0a0(active);
    Unk_MenuColorXform color = m_08 ? vf_00() : vf_08();
    m_anim.sub_031ad50(&color, 0, -1.0f);
}

static inline float AlignText(float origin, float extent, float size, int mode)
{
    if (mode == 0)
        return origin;
    if (mode == 2)
        return origin + extent - size;
    return (extent - size) * 0.5f + origin;
}

void sub_0338c40(Control*, Unk_WindowContext*, const Unk_MenuDrawCtx*, const Unk_MenuColorXform*,
                 const float*, const char*, int, int);

// @func 0x00338b40
void sub_0338b40(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform* style, const char* text, const float* rect, int align, int unused, const Unk_MenuColorXform* next, const char* suffix)
{
    InitControlSettings();
    auto size = sub_031ce40(ctx->m_00, style, text, 0, false, false);
    float x = AlignText(rect[0], rect[2], size.x, align);
    float bounds[] = {x + size.x + g_151b7f8.m_fc, rect[1], 1000.0f, size.y};
    // UNRESOLVED: the first argument is unused in both routines.
    sub_0338c40(c, win, ctx, next, bounds, suffix, 0, 1);
}

// @func 0x00338c40
void sub_0338c40(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform* style, const float* rect, const char* text, int alignX, int alignY)
{
    if (!text || !*text)
        return;
    InitControlSettings();
    auto& s = g_151b7f8;
    Unk_MenuColorXform color(*style);
    Unk_MenuColorXform scale;
    scale.m[0] = s.m_110;
    sub_031ac90(&color, &scale);
    Unk_MenuColorXform tint;
    Unk_Vec4f rgba = {{s.m_100, s.m_104, s.m_108, s.m_10c}};
    sub_031ac90(&color, SetColor(tint, rgba));
    color.m[7] = 0;
    color.m[5] = 0;
    auto size = sub_031ce40(ctx->m_00, &color, text, 0, false, false);
    float x = AlignText(rect[0], rect[2], size.x, alignX);
    float y = AlignText(rect[1], rect[3], size.y, alignY);
    float bounds[] = {x, y, size.x, size.y};
    float dx = s.m_118, dy = s.m_11c;
    float outer[] = {x - dx, y - dy, dx + dx + size.x, dy + dy + size.y};
    Unk_031cd10Params params;
    SetParams(params, s.m_114);
    sub_031cd10(ctx->m_00, win, &color, &params, outer, 1, 1);
    float box[4] = {};
    sub_031c850(ctx->m_00, win, &color, text, bounds, 1, 1, 0, box, false, false, false);
}

// @func 0x00338f30
Unk_MenuColorXform sub_0338f30(const Control* c, const Unk_MenuColorXform* src, uint32_t packed)
{
    Unk_MenuColorXform extra;
    auto* other = sub_031aa60(&extra, packed);
    Unk_MenuColorXform result(*src);
    sub_031ac90(&result, other);
    return result;
}

// @func 0x00338f90
float sub_0338f90(const Control* c)
{
    return c->m_80 ? float(c->m_80->m_64) : 0.0f;
}

inline Unk_1590d60::Unk_1590d60() : m_00{}
{
    for (auto& block : m_4a58)
        SetParams(block.m_00, 0);
}

// @func 0x00338fb0
Unk_1590d60* sub_0338fb0()
{
    static Unk_1590d60 cache;
    return &cache;
}

// @func 0x003390a0
bool Control::vf_78()
{
    return static_cast<const Control*>(this)->GetDataSource()->vf_150();
}

// @func 0x00339100
void Control::vf_90(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform* src, const float* rect)
{
    InitControlSettings();
    auto& s = g_151b7f8;
    if (!s.m_e8 && !(m_a8 & 0x200))
        return;
    Unk_Vec4f tint = s.m_c4;
    tint.m[3] = sub_0338840() * tint.m[3];
    for (int pass = 0; pass < 2; ++pass)
    {
        void* font = ctx->m_00;
        Unk_MenuColorXform extra;
        auto* other = SetColor(extra, pass == 0 ? tint : s.m_ec);
        Unk_MenuColorXform color(*src);
        sub_031ac90(&color, other);
        Unk_031cd10Params params;
        SetParams(params, pass == 0 ? 0x34 : 0x21);
        if (!pass)
        {
            params.m_08[3] = s.m_d4[0];
            params.m_18 = s.m_d4[1];
            params.m_1c = s.m_d4[2];
        }
        float x = s.m_e0, y = s.m_e4;
        float bounds[] = {rect[0] - x, rect[1] - y, x + x + rect[2], y + y + rect[3]};
        sub_031cd10(font, win, &color, &params, bounds, 1, 1);
    }
}

// @func 0x00339520
void Unk_14ae708::vf_30(void* p)
{
    Control::vf_30(p);
    switch (m_id)
    {
    case 0x8c795a45:
    case 0x09a1d591:
    case 0x74898bf1:
    case 0x1aa3ed9c:
        GetDataSource()->vf_030(&m_ac);
        break;
    default:
        m_ac = 1.0f;
    }
}

// @func 0x0033b520
void Unk_14ae7b0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!(m_a8 & 1))
        return;
    float rect[] = {m_90[0], m_90[1], m_90[2], m_90[3]};
    Unk_MenuColorXform copy(ctx->m_xform);
    rect[1] += 0.5f * rect[3];
    Unk_031cd10Params params;
    SetParams(params, 12);
    sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, rect, 0, 0);
}

// @func 0x0033b610
Unk_MenuSize Unk_14ae7b0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_a8 & 0x01000000)
        return Unk_MenuSize(0, 0);
    return Unk_MenuSize(0, m_80 && m_80->m_64 ? float(m_80->m_64) : 20.0f);
}

// @func 0x0033b660
Unk_14ad788::Unk_14ad788(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, bool option)
    : Control(id, source, flags)
{
    m_c0 = 0;
    m_b0 = host;
    m_a8 = flags;
    m_c4 = false;
    if (flags & 0x40)
    {
        Unk_MenuColorXform target;
        target.m[4] = 0;
        target.m[8] = 100;
        auto* anim = new Unk_MenuColorAnim;
        m_b8 = anim;
        anim->sub_031ad50(&target, 0, -1.0f);
    }
    else
        m_b8 = nullptr;
    m_c0 = 0;
    m_c5 = option;
}

// @func 0x0033b750
bool sub_033b750(const Control* c)
{
    if (!(c->m_a8 & 0x100))
        return true;
    uint64_t state;
    __builtin_memcpy(&state, reinterpret_cast<const uint8_t*>(g_156a480) + 0x910, sizeof(state));
    return (state & 0xfff7ffdfu) == 0x200948;
}

// @func 0x0033c8f0
void Unk_14ad788::vf_50(bool active)
{
    Control::vf_50(active);
    m_c0 = g_156a480->field_130;
}

// @func 0x0033c920
bool Unk_14ad788::vf_58()
{
    return Control::vf_58() && Control::vf_78();
}

// @func 0x0033cc70
Unk_14ad830::Unk_14ad830(uint32_t id, Unk_MenuDataSource* source, int flags, bool mode)
    : Control(id, source, flags)
{
    m_ac = mode;
    int index = sub_031e3f0(source, source->vf_000());
    m_168 = index;
    m_16c = index;
    m_170 = false;
    m_ad = true;
}

// @func 0x0033cd20
bool Unk_14ad830::vf_98()
{
    const Control* c = this;
    if (!sub_031e3c0(c->GetDataSource()))
        return false;
    if (vf_b0())
        return true;
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    return value > c->GetDataSource()->vf_048();
}

// @func 0x0033ce50
bool Unk_14ad830::vf_a0()
{
    const Control* c = this;
    if (!sub_031e3c0(c->GetDataSource()))
        return false;
    if (vf_b0())
        return true;
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    return value < c->GetDataSource()->vf_050();
}

// @func 0x0033d6d0
void Unk_14ad830::vf_b8()
{
    int action = 1;
    if (m_80 && m_80->m_30 == 5)
    {
        switch (m_80->m_34)
        {
        case 0xbbb7d9f5: action = 23; break;
        case 0xfb9947d4: action = 24; break;
        case 0xb30a5731: action = 25; break;
        case 0x5541898d: action = 26; break;
        case 0xff3dd5d0: action = 27; break;
        }
    }
    else
    {
        int fallback = 3;
        if (m_80 && (int16_t(m_80->m_60) > 0 || m_80->m_10 == 14))
            fallback = 4;
        else if (m_88)
            fallback += (static_cast<const Control*>(m_88)->m_a8 >> 10) & 1;
        if (!m_ac)
            action = fallback;
    }
    sub_030f3a0(action);
}

static inline float ClampLabel(float x, float width)
{
    x = x > width ? x : width;
    return x < width + width ? x : width + width;
}

// @func 0x0033e030
Unk_MenuRect sub_033e030(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    float width = ControlWidth(c);
    const char* text = sub_03382b0(c);
    auto size = sub_031ce40(ctx->m_00, &ctx->m_xform, text, 0, false, false);
    size.x = ClampLabel(size.x, width);
    return Unk_MenuRect(c->m_90[0], (c->m_90[3] - size.y) * 0.5f + c->m_90[1], size.x, size.y);
}

// @func 0x0033e110
Unk_MenuRect sub_033e110(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    float width = (c->m_a8 & 2 ? 0.75f : 1.0f) * ControlWidth(c);
    float h = sub_031ce40(ctx->m_00, &ctx->m_xform, "", 0, false, false).y;
    return Unk_MenuRect(c->m_90[0] + c->m_90[2] - width, (c->m_90[3] - h) * 0.5f + c->m_90[1], width, h);
}

// @func 0x0033e1f0
void sub_033e1f0(const Control* c, Unk_MenuColorXform* color)
{
    color->m[7] = 0;
    color->m[1] = 1;
    color->m[2] = 1;
    color->m[3] = 1;
    if (!c->m_08)
        color->m[4] = 0;
}

// @func 0x0033e220
void Unk_14ad830::vf_50(bool active)
{
    Control::vf_50(active);
}

// @func 0x0033e230
bool sub_033e230(Control* c, const Unk_MenuDrawCtx* ctx)
{
    void* font = ctx->m_00;
    auto active = c->vf_00();
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &active);
    float x = sub_031ce40(font, &color, sub_03382b0(c), 0, false, false).x;
    float offset = c->m_90[2] * -0.4f * (c->m_a8 & 2 ? 0.75f : 1.0f);
    return x > ControlWidth(c) + offset + 1.0f;
}

// @func 0x0033e320
float sub_033e320(const Control* c)
{
    return c->m_90[2] * 0.4f * (c->m_a8 & 2 ? 0.75f : 1.0f);
}

// @func 0x0033e350
Unk_MenuSize Unk_14ad830::vf_48(const Unk_MenuDrawCtx* ctx)
{
    Unk_MenuColorXform color(ctx->m_xform);
    Unk_MenuColorXform scale;
    scale.m[0] = 0.8f;
    sub_031ac90(&color, &scale);
    float width = ControlWidth(this);
    float height = sub_031ce40(ctx->m_00, &color, "", 0, false, false).y;
    float bound = ControlWidth(this);
    const char* text = sub_03382b0(this);
    float x = sub_031ce40(ctx->m_00, &ctx->m_xform, text, 0, false, false).x;
    float left = ClampLabel(x, bound) + 20.0f;
    float right = (m_a8 & 2 ? 0.75f : 1.0f) * ControlWidth(this);
    sub_031ce40(ctx->m_00, &ctx->m_xform, "", 0, false, false);
    return Unk_MenuSize(width > right + left ? width : right + left, height);
}

// @func 0x0033e530
bool Unk_14ad830::vf_58()
{
    bool enabled = m_ad;
    if (m_a8 < 0)
        enabled = enabled && Control::vf_58();
    return enabled;
}

// @func 0x0033e5a0
Unk_14ad900::Unk_14ad900(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, true)
{
    vf_a8(m_16c, m_16c);
}

// @func 0x0033e660
void Unk_14ad900::vf_a8(int value, int next)
{
    Unk_MenuColorXform base;
    base.m[0] = 0.75f;
    Unk_MenuColorXform edge(base);
    Unk_MenuColorXform other;
    other.m[0] = 0.75f;
    Unk_MenuColorXform normal(other);
    normal.m[4] = 0.5f;
    int lo = GetDataSource()->vf_048();
    int hi = GetDataSource()->vf_050();
    m_b0.sub_031ad50(value == lo ? &edge : &normal, 0, 0);
    m_10c.sub_031ad50(value == hi ? &edge : &normal, 0, 0);
    if (GetDataSource()->m_08 == 0x7a73188d)
        sub_0b3cba0();
}

// @func 0x0033ed90
Unk_MenuSize Unk_14ad900::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_03382f0(this))
        return Unk_MenuSize(0, 0);
    return Unk_14ad830::vf_48(ctx);
}

// @func 0x0033edf0
bool Unk_14ad900::vf_58()
{
    return sub_03382f0(this) && Control::vf_78() && Unk_14ad830::vf_58();
}

// @func 0x0033f480
bool sub_033f480(const Unk_14ad9d0* c)
{
    return (c->m_a8 & 5) && c->m_188 > c->m_190 + 10.0f;
}

// @func 0x0033f980
void Unk_14ad9d0::vf_a8(int value, int next)
{
    auto edge = vf_00();
    auto normal = vf_08();
    int lo = GetDataSource()->vf_048();
    int hi = GetDataSource()->vf_050();
    m_b0.sub_031ad50(value == lo ? &edge : &normal, 0, 0);
    m_10c.sub_031ad50(value == hi ? &edge : &normal, 0, 0);
}

// @func 0x003407a0
int Unk_14ad9d0::vf_60()
{
    return 1;
}

// @func 0x003407b0
Unk_14adaa0::Unk_14adaa0(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, true)
{
}

// @func 0x00340bd0
Unk_MenuSize Unk_14adaa0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_03382f0(this))
        return Unk_MenuSize(0, 0);
    return Unk_14ad830::vf_48(ctx);
}

// @func 0x00340c30
bool Unk_14adaa0::vf_58()
{
    return sub_03382f0(this) && Unk_14ad830::vf_58();
}

// @func 0x00340cd0
Unk_14adb70::Unk_14adb70(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, true)
{
    Unk_MenuColorXform color;
    color.m[4] = 0;
    m_10c.sub_031ad50(&color, 0, -1.0f);
}

// @func 0x00340dc0
void Unk_14adb70::vf_a8(int value, int next)
{
    Unk_MenuColorXform from;
    from.m[8] = value > next ? 0.0f : 50.0f;
    from.m[4] = 0;
    from.m[7] = 0;
    m_b0.sub_031ad50(&from, 0, -1);
    Unk_MenuColorXform normal;
    m_b0.sub_031ad50(&normal, 1, 0.25f);
    Unk_MenuColorXform reset;
    m_10c.sub_031ad50(&reset, 0, -1);
    Unk_MenuColorXform to;
    to.m[8] = value > next ? 50.0f : 0.0f;
    to.m[4] = 0;
    to.m[7] = 0;
    m_10c.sub_031ad50(&to, 1, 0.25f);
    GetDataSource()->vf_090(value, next);
}

// @func 0x00341500
Unk_14adc40::Unk_14adc40(void* unused, uint32_t id, Unk_MenuDataSource* source, int flags, bool a, bool b, bool c)
    : Control(id, source, flags)
{
    m_f0 = a;
    m_f1 = b;
    m_f2 = c;
    m_ac = 0;
}

// @func 0x00341850
int sub_0341850(const int8_t* a, const int8_t* b)
{
    if (a[4] != b[4])
        return a[4] < b[4] ? -1 : 1;
    if (a[5] != b[5])
        return a[5] < b[5] ? -1 : 1;
    // The original also returns +1 when both addresses are identical.
    return uintptr_t(a) < uintptr_t(b) ? -1 : 1;
}

// @func 0x003418b0
void Unk_14adc40::vf_80()
{
    GetDataSource()->vf_020();
}

static inline uint32_t MenuCount()
{
    uint32_t count;
    auto* p = sub_0314600(g_158d680) ? &g_15c3b60[0x3f78] : &g_15c3b60[0x68];
    __builtin_memcpy(&count, p, sizeof(count));
    return count;
}

// @func 0x00341910
void Unk_14adc40::vf_50(bool active)
{
    int state = sub_0314900(g_158d680, true, 0, nullptr);
    if (active && !m_f0)
    {
        // Q14: tests written in reverse; 3.8.1 emits equality chains in reverse source order
        if (state == 1)
            m_ac = int8_t(MenuCount() - 1u);
        else if (state == 2)
            m_ac = 0;
    }
    Control::vf_50(active);
}

// @func 0x003419a0
bool Unk_14adc40::vf_58()
{
    return true;
}

// @func 0x00344320
int Unk_14adc40::vf_60()
{
    bool last = MenuCount() - 1u == uint32_t(m_ac);
    if (m_ac == 0)
        return last ? 0 : 16;
    return last ? 8 : 24;
}

// @func 0x00345340
Unk_14adce8::Unk_14adce8(void* host, uint32_t id, Unk_MenuDataSource* source, int limit, int flags, int margin, bool option)
    : Unk_14ad830(id, source, flags, false)
{
    m_178 = host;
    m_184 = limit;
    m_a8 = flags;
    m_1c0 = margin;
    m_188 = GetDataSource()->vf_048();
    auto active = vf_00();
    m_b0.sub_031ad50(&active, 0, -1.0f);
    auto inactive = vf_08();
    m_10c.sub_031ad50(&inactive, 0, -1.0f);
    m_190 = 0;
    m_194 = 1;
    m_1c4 = 0;
    m_1c8 = 0;
    m_1cc = 0;
    m_198.m[4] = 0;
    m_1d0 = option;
    m_18c = -1;
    m_1d4 = m_1d8 = 0;
}

// @func 0x00345e70
bool sub_0345e70(const Unk_14adce8* c)
{
    return (c->m_a8 & 0x40) != 0;
}

// @func 0x00345e80
float sub_0345e80(const Unk_14adce8* c, const Unk_MenuDrawCtx* ctx)
{
    if (!sub_031e3c0(c->GetDataSource()))
        return 0;
    if (c->m_a8 & 0x200)
        return c->m_80->m_66;
    if (!(c->m_a8 & 0x400))
        return 0;
    auto* source = c->GetDataSource();
    auto* indexSource = c->GetDataSource();
    int index = sub_031e3f0(indexSource, indexSource->vf_000());
    const char* text = source->vf_058(index, 3);
    if (!text || !*text)
        return 0;
    void* font = ctx->m_00;
    Unk_MenuColorXform scale;
    scale.m[0] = 0.7f;
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &scale);
    return sub_031ce40(font, &color, text, c->m_80->m_66, true, false).y + 8.0f;
}

// @func 0x00346070
void Unk_14adce8::vf_80()
{
    GetDataSource()->vf_020();
}

// @func 0x003460d0
Unk_MenuColorXform sub_03460d0(const Unk_14adce8* c)
{
    InitControlListSettings();
    if (c->m_a8 & 4)
        return Unk_MenuColorXform();
    Unk_MenuColorXform color;
    color.m[0] = g_151b998.m_8c;
    return Unk_MenuColorXform(color);
}

// @func 0x00346130
Unk_MenuColorXform sub_0346130(const Unk_14adce8* c, bool active)
{
    InitControlListSettings();
    if (!(c->m_a8 & 8))
        return sub_03389b0(c, active);
    Unk_MenuColorXform color;
    color.m[0] = g_151b998.m_90;
    return Unk_MenuColorXform(color);
}

float sub_0349540(const Unk_14adce8* c);

// @func 0x00349470
float sub_0349470(const Unk_14adce8* c, const Unk_MenuDrawCtx* ctx)
{
    if ((c->m_a8 & 0x40) || !sub_031e3a0(c->GetDataSource()))
        return 0;
    void* font = ctx->m_00;
    const char* text = sub_03382b0(c);
    float width = sub_0349540(c);
    return sub_031ce40(font, &ctx->m_xform, text, width, true, false).y;
}

// @func 0x00349540
float sub_0349540(const Unk_14adce8* c)
{
    if (!(c->m_a8 & 0x20000))
    {
        float width = ControlWidth(c);
        if (c->m_a8 & 0x40)
            return width;
        return width - ((c->m_a8 & 0x600) ? 0.0f : float(c->m_1c0));
    }
    InitControlSettings();
    int count = c->GetDataSource()->vf_130();
    float total = 0;
    for (int i = 0; i < count; ++i)
        total += c->GetDataSource()->vf_100(0, i).m_18;
    float width = ControlWidth(c);
    return width > total ? width : total;
}

// @func 0x003496c0
float sub_03496c0(const Unk_14adce8* c, const Unk_MenuDrawCtx* ctx)
{
    InitControlListSettings();
    auto& settings = g_151b998;
    if (c->m_a8 & 0x4000)
        return settings.m_250[(c->m_a8 & 0x20000) ? 17 : 18];
    auto scale = sub_03460d0(c);
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &scale);
    float extra = (c->m_a8 & 0x2000) ? float(int(settings.m_250[19])) : 0.0f;
    return extra + sub_031ce40(ctx->m_00, &color, "", 0, false, false).y;
}

// @func 0x0034b190
bool Unk_14adce8::vf_58()
{
    if (m_a8 & 0x04000000)
        return false;
    const Control* c = this;
    int limit = m_184;
    int hi = c->GetDataSource()->vf_050();
    int count = int(uint32_t(hi) - uint32_t(c->GetDataSource()->vf_048()) + 1);
    if (!(limit <= count ? limit : count) && !sub_031e3a0(c->GetDataSource()))
        return false;
    return Unk_14ad830::vf_58();
}

// @func 0x0034b310
Unk_MenuSize Unk_14adce8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    const Control* c = this;
    int limit = m_184;
    int hi = c->GetDataSource()->vf_050();
    int count = int(uint32_t(hi) - uint32_t(c->GetDataSource()->vf_048()) + 1);
    if (limit <= count)
        count = limit;
    int rows = (m_a8 & 0x20) ? m_184 : count;
    if (!count && !sub_031e3a0(c->GetDataSource()))
        return Unk_MenuSize(0, 0);
    float width = sub_0349540(this);
    float head = sub_0349470(this, ctx);
    float height = head + sub_03496c0(this, ctx) * rows;
    if (m_a8 & 0x600)
        height += m_1c0;
    else
        width += m_1c0;
    return Unk_MenuSize(width, height);
}

// @func 0x0034b8b0
int Unk_14adce8::vf_60()
{
    if (m_a8 & 0x01000000)
        return 31;
    const Control* c = this;
    if (!sub_031e3c0(c->GetDataSource()))
        return 0;
    if (m_a8 & 0x10)
        return 1;
    if (!(m_a8 & 0x100000))
        return 24;
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    int lo = source->vf_048();
    int hi = source->vf_050();
    while (hi > lo && !source->vf_0b8(hi))
        --hi;
    while (hi > lo && !source->vf_0b8(lo))
        ++lo;
    int flags = 1 | (value > lo ? 8 : 0);
    if (value < hi)
        flags |= 16;
    return flags;
}

// @func 0x0034ba30
void sub_034ba30(Control* c, const Unk_MenuDrawCtx* ctx, const float* rect)
{
    c->m_0c = rect[2];
    float x = rect[0], y = rect[1];
    auto size = c->vf_48(ctx);
    float bounds[] = {x, y, size.x, size.y};
    c->vf_40(bounds);
}

// @func 0x0034ba90
Unk_14addb8::Unk_14addb8(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, int margin, int limit)
    : Control(id, source, flags)
{
    m_c0 = 0;
    auto* wrapper = new Unk_14af6f0;
    wrapper->m_08 = source->m_08;
    wrapper->m_0c = 0;
    wrapper->m_10 = source;
    m_b8 = wrapper;
    m_b0 = new Unk_14adce8(host, id, wrapper, limit, flags | 0x40, margin, false);
    m_c4 = 0;
}

// @func 0x0034bb70 sym=_ZN11Unk_14addb8D2Ev
// @func 0x0034bc00 sym=_ZN11Unk_14addb8D0Ev
Unk_14addb8::~Unk_14addb8()
{
    if (m_b8)
    {
        m_b8->vf_018();
        m_b8 = nullptr;
    }
    if (m_b0)
    {
        delete m_b0;
        m_b0 = nullptr;
    }
}

// @func 0x0034bc80
void Unk_14addb8::vf_50(bool active)
{
    Control::vf_50(active);
    if (!active)
        m_c0 = 0;
}

// @func 0x0034cb60
float sub_034cb60(const Control* c)
{
    return ControlWidth(c);
}

// @func 0x0034cb90
float sub_034cb90(const Control* c)
{
    return ControlWidth(c);
}

// @func 0x0034cbc0
Unk_MenuSize Unk_14addb8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    if (!sub_031e3a0(c->GetDataSource()) || !sub_031e3c0(c->GetDataSource()))
        return Unk_MenuSize(0, 0);
    InitControlDropdownSettings();
    float first = 0;
    if (sub_031e3a0(c->GetDataSource()))
    {
        first = ControlWidth(this);
        sub_031ce40(ctx->m_00, &ctx->m_xform, "", 0, false, false);
    }
    void* font = ctx->m_00;
    Unk_MenuColorXform scale;
    scale.m[0] = g_151bf88.m_54;
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &scale);
    float height = sub_031ce40(font, &color, "", 0, false, false).y;
    float second = ControlWidth(this);
    return Unk_MenuSize(first > second ? first : second, height);
}

// @func 0x0034ce00
void InitControlExecutionListSettings()
{
    if (g_1590d5b)
        return;
    g_1590d5b = 1;
    auto* p = static_cast<Unk_0337690*>(LookupPointerOrDefault(0x7e2632bb, nullptr));
    RECON_ASSERT(p, "pDcSettings", CONTROL_FILE, "InitControlExecutionListSettings", 0x102f);
    SetListDefaults(g_151bc90, p);
}

// @func 0x0034d270
Unk_14ade60::Unk_14ade60(void* host, uint32_t id, Unk_MenuDataSource* source, int limit, int flags, int margin, bool option)
    : Unk_14ad830(id, source, flags, false)
{
    m_178 = host;
    m_184 = limit;
    m_a8 = flags;
    m_1c0 = margin;
    m_188 = GetDataSource()->vf_048();
    auto active = vf_00();
    m_b0.sub_031ad50(&active, 0, -1.0f);
    auto inactive = vf_08();
    m_10c.sub_031ad50(&inactive, 0, -1.0f);
    m_190 = 0;
    m_194 = 1;
    m_1c4 = 0;
    m_1c8 = 0;
    m_1cc = 0;
    m_198.m[4] = 0;
    m_1d0 = option;
    m_18c = -1;
    m_1d4 = m_1d8 = 0;
}

// @func 0x0034dec0
bool sub_034dec0(const Unk_14ade60* c)
{
    return (c->m_a8 & 0x40) != 0;
}

// @func 0x0034ded0
float sub_034ded0(const Unk_14ade60* c, const Unk_MenuDrawCtx* ctx)
{
    if (!sub_031e3c0(c->GetDataSource()))
        return 0;
    if (c->m_a8 & 0x200)
        return c->m_80->m_66;
    if (!(c->m_a8 & 0x400))
        return 0;
    auto* source = c->GetDataSource();
    auto* indexSource = c->GetDataSource();
    int index = sub_031e3f0(indexSource, indexSource->vf_000());
    const char* text = source->vf_058(index, 3);
    if (!text || !*text)
        return 0;
    void* font = ctx->m_00;
    Unk_MenuColorXform scale;
    scale.m[0] = 0.7f;
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &scale);
    return sub_031ce40(font, &color, text, c->m_80->m_66, true, false).y + 8.0f;
}

// @func 0x0034e0c0
void Unk_14ade60::vf_80()
{
    GetDataSource()->vf_020();
}

// @func 0x0034e120
Unk_MenuColorXform sub_034e120(const Unk_14ade60* c)
{
    InitControlExecutionListSettings();
    if (c->m_a8 & 4)
        return Unk_MenuColorXform();
    Unk_MenuColorXform color;
    color.m[0] = g_151bc90.m_8c;
    return Unk_MenuColorXform(color);
}

// @func 0x0034e180
Unk_MenuColorXform sub_034e180(const Unk_14ade60* c, bool active)
{
    InitControlExecutionListSettings();
    if (!(c->m_a8 & 8))
        return sub_03389b0(c, active);
    Unk_MenuColorXform color;
    color.m[0] = g_151bc90.m_90;
    return Unk_MenuColorXform(color);
}

float sub_0351390(const Unk_14ade60* c);

// @func 0x003512c0
float sub_03512c0(const Unk_14ade60* c, const Unk_MenuDrawCtx* ctx)
{
    if ((c->m_a8 & 0x40) || !sub_031e3a0(c->GetDataSource()))
        return 0;
    void* font = ctx->m_00;
    const char* text = sub_03382b0(c);
    float width = sub_0351390(c);
    return sub_031ce40(font, &ctx->m_xform, text, width, true, false).y;
}

// @func 0x00351390
float sub_0351390(const Unk_14ade60* c)
{
    if (!(c->m_a8 & 0x20000))
    {
        float width = ControlWidth(c);
        if (c->m_a8 & 0x40)
            return width;
        return width - ((c->m_a8 & 0x600) ? 0.0f : float(c->m_1c0));
    }
    InitControlSettings();
    int count = c->GetDataSource()->vf_130();
    float total = 0;
    for (int i = 0; i < count; ++i)
        total += c->GetDataSource()->vf_100(0, i).m_18;
    float width = ControlWidth(c);
    return width > total ? width : total;
}

// @func 0x00351510
float sub_0351510(const Unk_14ade60* c, const Unk_MenuDrawCtx* ctx)
{
    InitControlExecutionListSettings();
    auto& settings = g_151bc90;
    if (c->m_a8 & 0x4000)
        return settings.m_250[(c->m_a8 & 0x20000) ? 17 : 18];
    auto scale = sub_034e120(c);
    Unk_MenuColorXform color(ctx->m_xform);
    sub_031ac90(&color, &scale);
    float extra = (c->m_a8 & 0x2000) ? float(int(settings.m_250[19])) : 0.0f;
    return extra + sub_031ce40(ctx->m_00, &color, "", 0, false, false).y;
}

// @func 0x00352910
bool Unk_14ade60::vf_58()
{
    if (m_a8 & 0x04000000)
        return false;
    const Control* c = this;
    int limit = m_184;
    int hi = c->GetDataSource()->vf_050();
    int count = int(uint32_t(hi) - uint32_t(c->GetDataSource()->vf_048()) + 1);
    if (!(limit <= count ? limit : count) && !sub_031e3a0(c->GetDataSource()))
        return false;
    return Unk_14ad830::vf_58();
}

// @func 0x00352a90
Unk_MenuSize Unk_14ade60::vf_48(const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    const Control* c = this;
    int limit = m_184;
    int hi = c->GetDataSource()->vf_050();
    int count = int(uint32_t(hi) - uint32_t(c->GetDataSource()->vf_048()) + 1);
    if (limit <= count)
        count = limit;
    int rows = (m_a8 & 0x20) ? m_184 : count;
    if (!count && !sub_031e3a0(c->GetDataSource()))
        return Unk_MenuSize(0, 0);
    float width = sub_0351390(this);
    float head = sub_03512c0(this, ctx);
    float height = head + sub_0351510(this, ctx) * rows;
    if (m_a8 & 0x600)
        height += m_1c0;
    else
        width += m_1c0;
    return Unk_MenuSize(width, height);
}

// @func 0x00353030
int Unk_14ade60::vf_60()
{
    if (m_a8 & 0x01000000)
        return 31;
    const Control* c = this;
    if (!sub_031e3c0(c->GetDataSource()))
        return 0;
    if (m_a8 & 0x10)
        return 1;
    if (!(m_a8 & 0x100000))
        return 24;
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    int lo = source->vf_048();
    int hi = source->vf_050();
    while (hi > lo && !source->vf_0b8(hi))
        --hi;
    while (hi > lo && !source->vf_0b8(lo))
        ++lo;
    int flags = 1 | (value > lo ? 8 : 0);
    if (value < hi)
        flags |= 16;
    return flags;
}

// @func 0x003531b0
void sub_03531b0(Control* c, const Unk_MenuDrawCtx* ctx, const float* rect)
{
    c->m_0c = rect[2];
    float x = rect[0], y = rect[1];
    auto size = c->vf_48(ctx);
    float bounds[] = {x, y, size.x, size.y};
    c->vf_40(bounds);
}

// @func 0x00353210
Unk_14adf30::Unk_14adf30(void* host, uint32_t id, Unk_MenuDataSource* source)
    : Unk_14ad830(id, source, 0, true)
{
    m_178 = host;
    m_190 = 1.0f;
    m_180 = {{0, 0, 0, 0}};
    m_194 = -1;
}

// @func 0x00353300
void Unk_14adf30::vf_50(bool active)
{
    Control::vf_50(active);
    if (active)
    {
        m_190 = 1.0f;
        m_180 = {{0, 0, 0, 0}};
    }
}

// @func 0x00353340
bool Unk_14adf30::vf_98()
{
    uint32_t state;
    __builtin_memcpy(&state, static_cast<const uint8_t*>(m_178) + 0x150, sizeof(state));
    if (state - 1u < 2)
        return false;
    return Unk_14ad830::vf_98();
}

// @func 0x00353370
bool Unk_14adf30::vf_a0()
{
    uint32_t state;
    __builtin_memcpy(&state, static_cast<const uint8_t*>(m_178) + 0x150, sizeof(state));
    if (state - 1u < 2)
        return false;
    return Unk_14ad830::vf_a0();
}

// @func 0x003533a0
void Unk_14adf30::vf_a8(int value, int next)
{
    m_180.m[0] = 0;
    m_194 = 0;
    if (next != value && next >= 0)
    {
        int direction = next < value ? 1 : -1;
        __builtin_memcpy(&m_180.m[2], &direction, sizeof(direction));
    }
}

// @func 0x00353f50
void Unk_14ae858::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    auto* input = static_cast<Unk_0339520*>(p);
    if (m_08 && input->m_08 == 5)
    {
        void* host = input->m_00;
        uint32_t id = m_id;
        auto* source = GetDataSource();
        HandleControlClicked(host, id, sub_031e3f0(source, source->vf_000()));
    }
}

// @func 0x00354000
int sub_0354000(const Control* c)
{
    return c->m_a8 & 1;
}

// @func 0x00354010
bool Unk_14ae858::vf_58()
{
    return (m_a8 & 1) && static_cast<const Control*>(this)->GetDataSource()->vf_128() != 0;
}

// @func 0x00354080
int Unk_14ae858::vf_60()
{
    return static_cast<const Control*>(this)->GetDataSource()->vf_078(0, 0x348751f2) ? 30 : (m_a8 & 1);
}

// @func 0x00355ad0
float sub_0355ad0(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    const char* text = sub_03382b0(c);
    if (!text || !*text)
        return 0.0f;
    return sub_031ce40(ctx->m_00, &ctx->m_xform, text, ControlWidth(c), false, false).y + 6.0f;
}

// @func 0x00355b70
float sub_0355b70(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    return sub_031ce40(ctx->m_00, &ctx->m_xform, " ", 0, false, false).y;
}

// @func 0x00355df0
float sub_0355df0(const Control* c, const Unk_MenuDrawCtx* ctx)
{
    const char* text = sub_03382b0(c);
    if (!text || !*text)
        return 0.0f;
    return sub_031ce40(ctx->m_00, &ctx->m_xform, text, ControlWidth(c), true, false).y + 6.0f;
}

// @func 0x00355e90
float sub_0355e90(const Control* c, const void* unused, int row)
{
    return c->GetDataSource()->vf_100(row, 0).m_18 + 2.0f;
}

// @func 0x00358040
int Unk_14ae928::vf_60()
{
    const Control* c = this;
    int last = c->GetDataSource()->vf_050();
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    int columns = c->GetDataSource()->vf_130();
    int row = value / columns;
    int result = value == 0 ? 1 : (row == 0 ? 3 : 11);
    if (value != last)
        result |= row == last / columns ? 4 : 20;
    return result;
}

// @func 0x00358180
bool Unk_14ae928::vf_70()
{
    return GetDataSource()->vf_0b0();
}

// @func 0x00358950
void Unk_14ae9d0::vf_30(void* p)
{
    Control::vf_30(p);
    auto* input = static_cast<Unk_0339520*>(p);
    if (((m_a8 & 4) && input->m_10) || input->m_08 == 5)
        GetDataSource()->vf_098(0);
}

// @func 0x003589f0
bool Unk_14ae9d0::vf_58()
{
    return static_cast<const Control*>(this)->GetDataSource()->vf_078(0, 0) != 0;
}

// @func 0x00358a50
Unk_14ae000::Unk_14ae000(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, false)
{
}

// @func 0x00358b00
void Unk_14ae000::vf_a8(int value, int next)
{
    Unk_MenuColorXform edge, normal;
    if (m_08)
    {
        sub_031aa60(&normal, 0xff808080);
        normal.m[7] = 0;
    }
    int lo = GetDataSource()->vf_048();
    int hi = GetDataSource()->vf_050();
    m_b0.sub_031ad50(value == lo ? &edge : &normal, 0, 0.16667f);
    m_10c.sub_031ad50(value == hi ? &edge : &normal, 0, 0.16667f);
}

// @func 0x00358c40
void Unk_14ae000::vf_50(bool active)
{
    Control::vf_50(active);
    auto* source = GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    // The second query is present even though the callee ignores next.
    source = GetDataSource();
    int next = sub_031e3f0(source, source->vf_000());
    Unk_14ae000::vf_a8(value, next);
}

// @func 0x00358d20
void Unk_14ae000::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    float width = ControlWidth(this);
    switch (GetDataSource()->vf_078(0, 0x7754e7af))
    {
    case 0:
        m_174 = width;
        m_178 = 0;
        break;
    case 1:
        m_174 = 0;
        m_178 = width;
        break;
    default:
        m_174 = m_178 = width;
    }
    auto* input = static_cast<Unk_0339520*>(p);
    if (input->m_08 == 5)
    {
        void* host = input->m_00;
        uint32_t id = m_id;
        auto* source = GetDataSource();
        HandleControlClicked(host, id, sub_031e3f0(source, source->vf_000()));
    }
}

// [V] Layout builders return the shared arena at 0x1590d60.
Unk_Layout376* sub_035a0d0(Control* c);
Unk_Layout376* sub_035afe0(Control* c);
Unk_Layout376* sub_035bc60(Control* c);
Unk_Layout376* sub_035c530(Control* c);
Unk_Layout376* sub_035cab0(Control* c);
Unk_Layout376* sub_03657d0(Control* c);
Unk_Layout376* sub_0367960(Control* c);
Unk_Layout376* sub_03681c0(Control* c, float t);
Unk_Layout376* sub_0369530(Control* c);
Unk_Layout376* sub_036af50(Control* c);
Unk_Layout376* sub_036ba10(Control* c);
Unk_Layout376* sub_036c180(Control* c);
Unk_Layout376* sub_036cf60(Control* c);

// @func 0x0035a700
Unk_MenuSize Unk_14ae000::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_03382f0(this))
        return Unk_MenuSize(0, 0);
    auto* layout = sub_035a0d0(this);
    Unk_MenuSize origin(0, 0);
    Unk_MenuSize available(ControlWidth(this), 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    const auto& rect = layout->nodes[0].rect;
    return Unk_MenuSize(rect.w, rect.h);
}

// @func 0x0035a7c0
bool Unk_14ae000::vf_58()
{
    return static_cast<const Control*>(this)->GetDataSource()->vf_078(0, 0x17809498) == 1;
}

// @func 0x0035a830
Unk_14ae0d0::Unk_14ae0d0(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, true)
{
}

// @func 0x0035a8e0
void Unk_14ae0d0::vf_a8(int value, int next)
{
    Unk_MenuColorXform edge, normal;
    if (m_08)
    {
        sub_031aa60(&normal, 0xff808080);
        normal.m[7] = 0;
    }
    int lo = GetDataSource()->vf_048();
    int hi = GetDataSource()->vf_050();
    m_b0.sub_031ad50(value == lo ? &edge : &normal, 0, 0.16667f);
    m_10c.sub_031ad50(value == hi ? &edge : &normal, 0, 0.16667f);
}

// @func 0x0035aa20
void Unk_14ae0d0::vf_50(bool active)
{
    Control::vf_50(active);
    auto* source = GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    // The second query is present even though the callee ignores next.
    source = GetDataSource();
    int next = sub_031e3f0(source, source->vf_000());
    Unk_14ae0d0::vf_a8(value, next);
}

// @func 0x0035ab00
void Unk_14ae0d0::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    float width = ControlWidth(this);
    m_174 = width;
    m_178 = width;
    if (static_cast<Unk_0339520*>(p)->m_08 == 5)
        GetDataSource()->vf_098(0);
}

// @func 0x0035b8d0
Unk_MenuSize Unk_14ae0d0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_03382f0(this))
        return Unk_MenuSize(0, 0);
    auto* layout = sub_035afe0(this);
    Unk_MenuSize origin(0, 0);
    Unk_MenuSize available(ControlWidth(this), 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    const auto& rect = layout->nodes[0].rect;
    return Unk_MenuSize(rect.w, rect.h);
}

// @func 0x0035b990
bool Unk_14ae0d0::vf_58()
{
    return true;
}

// @func 0x0035b9a0
Unk_14ae1a0::Unk_14ae1a0(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
}

// @func 0x0035c410
Unk_MenuSize Unk_14ae1a0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035bc60(this);
    Unk_MenuSize origin(0, 0);
    Unk_MenuSize available(0, 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    const auto& rect = layout->nodes[0].rect;
    return Unk_MenuSize(0.0f + rect.w, rect.h + 10.0f);
}

// @func 0x0035c490
Unk_14ae248::Unk_14ae248(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
}

// @func 0x0035c4c0
void Unk_14ae248::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035c530(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    sub_0301430(layout, ctx, &origin, &available);
    sub_0302950(layout, win, ctx);
}

// @func 0x0035c960
Unk_MenuSize Unk_14ae248::vf_48(const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035c530(this);
    const float width = ControlWidth(this);
    Unk_MenuSize origin, available;
    origin.x = 0;
    available.x = width;
    origin.y = 0;
    available.y = 0;
    sub_0301430(layout, ctx, &origin, &available);
    const auto& rect = layout->nodes[0].rect;
    return Unk_MenuSize(rect.w, rect.h);
}

// @func 0x0035c9f0
Unk_14ae2f0::Unk_14ae2f0(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
}

// @func 0x0035ca20
void Unk_14ae2f0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035cab0(this);
    Unk_MenuSize origin(m_90[0] - 8.0f, m_90[1]);
    Unk_MenuSize available(m_90[2] + 16.0f, 0);
    sub_0301430(layout, ctx, &origin, &available);
    sub_0302950(layout, win, ctx);
}

// @func 0x0035cd40
Unk_MenuSize Unk_14ae2f0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035cab0(this);
    const float width = ControlWidth(this);
    Unk_MenuSize origin, available;
    origin.x = 0;
    available.x = width;
    origin.y = 0;
    available.y = 0;
    sub_0301430(layout, ctx, &origin, &available);
    const auto& rect = layout->nodes[0].rect;
    return Unk_MenuSize(rect.w, rect.h);
}

// @func 0x0035cdd0
Unk_14ae398::Unk_14ae398(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
}

// @func 0x0035d030
Unk_MenuSize Unk_14ae398::vf_48(const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    if (!Control::vf_78())
        return Unk_MenuSize(0, 0);
    float y = g_151b7f8.m_8c;
    return Unk_MenuSize(ControlWidth(this), y + y + 3.0f);
}

// @func 0x0035d0f0
Unk_14ae440::Unk_14ae440(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
}

// @func 0x0035d2f0
Unk_MenuSize Unk_14ae440::vf_48(const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    float x = g_151b7f8.m_8c;
    return Unk_MenuSize(x + x + 3.0f, 450.0f);
}

// @func 0x0035d330
Unk_14ae4e8::Unk_14ae4e8(void* host, uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
    m_b0 = host;
    m_a8 = flags;
    m_b8 = 0;
    m_bc = 0;
}

// @func 0x0035d3a0
void Unk_14ae4e8::vf_30(void* p)
{
    Control::vf_30(p);
    auto* timing = static_cast<const float*>(sub_0bc4d50(0xe22974f4, 0x4240ef2e, nullptr));
    float hold = timing ? timing[3] : 3.0f;
    float period = hold + (timing ? timing[4] : 0.3f);
    float cycle = period * (!sub_039bfc0(g_159b218) ? 2.0f : 3.0f);
    float elapsed = float(int32_t(g_156a480->field_130 - m_b8)) / 300.0f;
    float phase = fmodf(elapsed, cycle);
    m_bc = floorf(phase / period);
    float blend = sub_0c6ee00(phase - period * m_bc, hold, period);
    m_bc = blend + m_bc;
}

// @func 0x0035e7f0
void Unk_14ae4e8::vf_50(bool active)
{
    Control::vf_50(active);
}

// @func 0x0035e800
Unk_MenuSize Unk_14ae4e8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (sub_03145e0(g_1590218))
        return Unk_MenuSize(0.0f, 0.0f);
    return Unk_MenuSize(300.0f, 60.0f);
}

// @func 0x0035e850
void Unk_14ae4e8::vf_80()
{
    m_b8 = g_156a480->field_130;
    m_bc = 0;
}

// @func 0x0035ec90
Unk_MenuSize Unk_14aeb20::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(640.0f, 360.0f);
}

// @func 0x0035edd0
Unk_14ae590::Unk_14ae590(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Unk_14ad830(id, source, flags, true)
{
}

// @func 0x0035ee80
void Unk_14ae590::vf_a8(int value, int next)
{
    m_174 = next;
    m_178 = 0;
}

// @func 0x0035eea0
bool Unk_14ae590::vf_70()
{
    return GetDataSource()->vf_0b0();
}

// @func 0x0035ef00
void Unk_14ae590::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    auto* source = GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    auto* input = static_cast<Unk_0339520*>(p);
    m_178 += (1.0f - m_178) * 12.0f * input->m_0c;
    if (m_178 >= 1.0f)
    {
        m_174 = value;
        m_178 = 0;
    }
    if (input->m_08 == 5)
        GetDataSource()->vf_098(value);
}

// @func 0x0035f030
int Unk_14ae590::vf_60()
{
    const Control* c = this;
    int lo = c->GetDataSource()->vf_048();
    int hi = c->GetDataSource()->vf_050();
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    if (value == hi)
        return 2;
    return value == lo ? 4 : 6;
}

// @func 0x0035f7b0
Unk_MenuSize Unk_14ae590::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(400.0f, 120.0f);
}

// @func 0x003606a0
Unk_MenuSize Unk_14aebc8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(512.0f, 256.0f);
}

// @func 0x00360930
void Unk_14aebc8::vf_88()
{
    m_d5 = 0;
    sub_0a7f5c0(m_d8, m_e0);
}

// @func 0x00360c70
Unk_MenuSize Unk_14aec70::vf_48(const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    auto* indexSource = c->GetDataSource();
    int value = sub_031e3f0(indexSource, indexSource->vf_000());
    if (source->vf_078(value, 0xa1443de7) && m_80)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(0, 0);
}

// @func 0x00361180
Unk_MenuSize Unk_14aed18::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(550.0f, 510.0f);
}

// @func 0x00361350
Unk_MenuSize Unk_14aedc0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, 20.0f);
    return Unk_MenuSize(200.0f, 20.0f);
}

// @func 0x00361760
Unk_MenuSize Unk_14aee68::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, 20.0f);
    return Unk_MenuSize(200.0f, 20.0f);
}

// @func 0x003617a0
void Unk_14aee68::vf_30(void*)
{
    // The override returns immediately.
}

// @func 0x00363590
Unk_MenuSize Unk_14aef10::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(1088.0f, 220.0f);
}

// @func 0x003635b0
void Unk_14aef10::vf_30(void*)
{
    // The override returns immediately.
}

// @func 0x003656b0
Unk_MenuSize Unk_14aefb8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(300.0f, 600.0f);
}

// @func 0x003656d0
void Unk_14aefb8::vf_30(void*)
{
    // The override returns immediately.
}

// @func 0x003656e0
void Unk_14af060::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_03657d0(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    Unk_031cd10Params params;
    SetParams(params, 11);
    float bounds[] = {310, 120, 410, 500};
    sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, bounds, 1, 1);
    sub_0302950(layout, win, ctx);
}

// @func 0x00366700
Unk_MenuSize Unk_14af060::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(425.0f, 350.0f);
}

// @func 0x00366750
void Unk_14af060::vf_30(void*)
{
    // The override returns immediately.
}

// @func 0x00366760
void* sub_0366760(uint32_t id)
{
    const auto* list = sub_04036a0(g_15dd368, 7);
    if (list)
        for (int i = 0; i < list->count; ++i)
            if (list->ids[i] == id)
                return sub_04034a0(g_15dd368, id);
    return nullptr;
}

// @func 0x00367860
Unk_MenuSize Unk_14af108::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(300.0f, 350.0f);
}

// @func 0x003678b0
void Unk_14af1b0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_0367960(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    if (m_a8 & 2)
    {
        Unk_MenuSize shift(50, 0);
        sub_0302c10(layout, &shift);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x00367f90
Unk_MenuSize Unk_14af1b0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(300.0f, 350.0f);
}

// @func 0x00367fe0
void Unk_14af258::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    float time;
    __builtin_memcpy(&time, g_159b218 + 0x2b8, sizeof(time));
    float delta = time - 0.95f;
    float t = delta / 0.05f;
    float u = UnitClamp(t);
    auto* layout = sub_03681c0(this, u + (1.0f - u) * 0.0f);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    if (time < 0.08f)
    {
        float f = UnitClamp(time / 0.08f);
        Unk_MenuSize slide(f * 0.0f + (1.0f - f) * -1000.0f, 0);
        sub_0302c10(layout, &slide);
    }
    Unk_MenuSize offset(260, 0);
    sub_0302c10(layout, &offset);
    if (time > 0.95f)
    {
        Unk_MenuSize end(t * -260.0f, (1.0f - t) * 120.0f);
        sub_0302c10(layout, &end);
        sub_0302c60(layout, delta * -0.5f / 0.05f + 1.5f);
    }
    else
    {
        Unk_MenuSize start(0, 120);
        sub_0302c10(layout, &start);
        sub_0302c60(layout, 1.5f);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x00369410
Unk_MenuSize Unk_14af258::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(525.0f, 512.0f);
}

// @func 0x00369460
void Unk_14af300::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_0369530(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    float time;
    __builtin_memcpy(&time, g_159b218 + 0x2bc, sizeof(time));
    if (time < 0.1f)
    {
        Unk_MenuSize slide((0.1f - time) * 6000.0f, 0);
        sub_0302c10(layout, &slide);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x0036add0
Unk_MenuSize Unk_14af300::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(425.0f, 200.0f);
}

// @func 0x0036ae20
float sub_036ae20(const uint32_t* stamp)
{
    float t = UnitClamp(float(int32_t(g_156a480->field_130 - *stamp)) / 300.0f / 0.1f);
    float remaining = 1.0f - t;
    return t + (remaining + remaining);
}

// @func 0x0036ae70
void Unk_14af3a8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_036af50(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    float time;
    __builtin_memcpy(&time, g_159b218 + 0x2bc, sizeof(time));
    if (time < 0.3f)
    {
        float t = UnitClamp(time / 0.3f);
        sub_0302c60(layout, t + (1.0f - t) * 5.0f);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x0036b940
Unk_MenuSize Unk_14af3a8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(556.0f, 384.0f);
}

// @func 0x0036b990
void Unk_14af450::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_036ba10(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    sub_0302950(layout, win, ctx);
}

// @func 0x0036c0b0
Unk_MenuSize Unk_14af450::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(425.0f, 300.0f);
}

// @func 0x0036c100
void Unk_14af5a0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_036c180(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    sub_0302950(layout, win, ctx);
}

// @func 0x0036c8a0
Unk_MenuSize Unk_14af5a0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(425.0f, 300.0f);
}

// @func 0x0036cdc0
void Unk_14af4f8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_036cf60(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    if (m_a8 & 1)
    {
        float x = m_90[0], y = m_90[1];
        Unk_MenuColorXform copy(ctx->m_xform);
        float cx = m_90[2] * 0.5f + m_90[0];
        float cy = m_90[3] * 0.5f + m_90[1];
        __m128 weight = _mm_mul_ps(_mm_set1_ps(g_151b7b4), UnkV_RecipNR(_mm_set1_ps(1.0f)));
        weight = _mm_min_ps(_mm_max_ps(weight, _mm_setzero_ps()), _mm_set1_ps(1.0f));
        float t = _mm_cvtss_f32(weight);
        Unk_MenuSize shift((cx - 640.0f) * t + 640.0f - m_90[2] * 0.5f - x,
                           (cy - 360.0f) * t + 360.0f - m_90[3] * 0.5f - y);
        sub_0302c10(layout, &shift);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x0036d830
Unk_MenuSize Unk_14af4f8::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (m_80 && m_80->m_62 > 0)
        return Unk_MenuSize(m_80->m_62, m_80->m_64);
    return Unk_MenuSize(728.0f, 128.0f);
}

// @func 0x0036d880
void Unk_14af4f8::vf_30(void* p)
{
    Control::vf_30(p);
    if (static_cast<Unk_0339520*>(p)->m_08 == 5)
        GetDataSource()->vf_098(0);
}

// @func 0x0036d910
Unk_MenuSize Unk_14aea78::vf_48(const Unk_MenuDrawCtx* ctx)
{
    auto* source = static_cast<const Control*>(this)->GetDataSource();
    int index = sub_031e3f0(source, source->vf_000());
    if (index < 0)
        return Unk_MenuSize(0, 0);
    uint32_t entry = source->vf_078(index, 0);
    auto* data = static_cast<const uint8_t*>(LookupPointerInModule(0x9353ed16, 0x863652c5));
    if (!data)
        return Unk_MenuSize(0, 0);
    const uint8_t* array;
    const uint8_t* item;
    __builtin_memcpy(&array, data + 0x48, sizeof(array));
    __builtin_memcpy(&item, array + size_t(entry) * 0x60 + 0x40, sizeof(item));
    float size[2];
    __builtin_memcpy(size, item + 0x14, sizeof(size));
    return Unk_MenuSize(size[0], size[1]);
}

// @func 0x0036dde0
void Unk_14af648::vf_30(void* p)
{
    m_ac = float(GetDataSource()->vf_078(0, 0xea80b480)) / 1000.0f;
    if (sub_0314900(g_158d680, true, 0, nullptr) == 6)
        sub_0309890(g_158d680, 0x0a4fb94e, 0x0260a263, 0x2211e8fb, 0x075bc82d, 0x6ef5d551, 0);
}

// @func 0x0036e4c0
Unk_MenuSize Unk_14af648::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!m_80)
        return Unk_MenuSize(0.0f, 0.0f);
    return Unk_MenuSize(m_80->m_62, m_80->m_64);
}

// @func 0x0036e790
void* sub_036e790(const Control* c, int mode)
{
    if (!c->m_88)
        return nullptr;
    switch (mode)
    {
    case 1: return sub_02f63a0(c->m_88, 0x60e02bb0);
    case 2: return sub_02f63a0(c->m_88, 0x905ec3ad);
    case 3: return sub_02f63a0(c->m_88, 0xbea3cef1);
    default: return nullptr;
    }
}

// @func 0x0036ef90
Unk_MenuSize Unk_14ae660::vf_48(const Unk_MenuDrawCtx* ctx)
{
    return Unk_MenuSize(0.0f, 0.0f);
}

// @func 0x0036efa0 sym=_ZN11Unk_14ae708D2Ev
// @func 0x0036efe0 sym=_ZN11Unk_14ae708D0Ev
Unk_14ae708::~Unk_14ae708()
{
}

// @func 0x0036f020
bool Unk_14ae708::vf_58()
{
    return false;
}

// @func 0x0036f030
int Control::vf_60()
{
    return 0;
}

// @func 0x0036f040 sym=_ZN11Unk_14ae7b0D2Ev
// @func 0x0036f080 sym=_ZN11Unk_14ae7b0D0Ev
Unk_14ae7b0::~Unk_14ae7b0()
{
}

// @func 0x0036f0c0
bool Unk_14ae7b0::vf_58()
{
    return false;
}

// @func 0x0036f0d0 sym=_ZN11Unk_14ad830D2Ev
// @func 0x0036f110 sym=_ZN11Unk_14ad830D0Ev
Unk_14ad830::~Unk_14ad830()
{
}

// @func 0x0036f150
int Unk_14ad830::vf_60()
{
    return m_ac ? 6 : 24;
}

// @func 0x0036f170
bool Unk_14ad830::vf_b0()
{
    return false;
}

// @func 0x0036f180 sym=_ZN11Unk_14ae858D2Ev
// @func 0x0036f1c0 sym=_ZN11Unk_14ae858D0Ev
Unk_14ae858::~Unk_14ae858()
{
}

// @func 0x0036f200 sym=_ZN11Unk_14ae928D2Ev
// @func 0x0036f240 sym=_ZN11Unk_14ae928D0Ev
Unk_14ae928::~Unk_14ae928()
{
}

// @func 0x0036f280
bool Unk_14ae928::vf_58()
{
    return true;
}

// @func 0x0036f290 sym=_ZN11Unk_14ae9d0D2Ev
// @func 0x0036f2d0 sym=_ZN11Unk_14ae9d0D0Ev
Unk_14ae9d0::~Unk_14ae9d0()
{
}

// @func 0x0036f310 sym=_ZN11Unk_14aea78D2Ev
// @func 0x0036f350 sym=_ZN11Unk_14aea78D0Ev
Unk_14aea78::~Unk_14aea78()
{
}

// @func 0x0036f390 sym=_ZN11Unk_14aeb20D2Ev
// @func 0x0036f3d0 sym=_ZN11Unk_14aeb20D0Ev
Unk_14aeb20::~Unk_14aeb20()
{
}

// @func 0x0036f410
bool Unk_14aeb20::vf_58()
{
    return false;
}

// @func 0x0036f420 sym=_ZN11Unk_14aebc8D2Ev
// @func 0x0036f460 sym=_ZN11Unk_14aebc8D0Ev
Unk_14aebc8::~Unk_14aebc8()
{
}

// @func 0x0036f4a0
bool Unk_14aebc8::vf_58()
{
    return true;
}

// @func 0x0036f4b0 sym=_ZN11Unk_14aec70D2Ev
// @func 0x0036f4f0 sym=_ZN11Unk_14aec70D0Ev
Unk_14aec70::~Unk_14aec70()
{
}

// @func 0x0036f530
bool Unk_14aec70::vf_58()
{
    return false;
}

// @func 0x0036f540 sym=_ZN11Unk_14aed18D2Ev
// @func 0x0036f580 sym=_ZN11Unk_14aed18D0Ev
Unk_14aed18::~Unk_14aed18()
{
}

// @func 0x0036f5c0
bool Unk_14aed18::vf_58()
{
    return true;
}

// @func 0x0036f5d0 sym=_ZN11Unk_14aedc0D2Ev
// @func 0x0036f610 sym=_ZN11Unk_14aedc0D0Ev
Unk_14aedc0::~Unk_14aedc0()
{
}

// @func 0x0036f650
bool Unk_14aedc0::vf_58()
{
    return false;
}

// @func 0x0036f660 sym=_ZN11Unk_14aee68D2Ev
// @func 0x0036f6a0 sym=_ZN11Unk_14aee68D0Ev
Unk_14aee68::~Unk_14aee68()
{
}

// @func 0x0036f6e0
bool Unk_14aee68::vf_58()
{
    return false;
}

// @func 0x0036f6f0 sym=_ZN11Unk_14aef10D2Ev
// @func 0x0036f730 sym=_ZN11Unk_14aef10D0Ev
Unk_14aef10::~Unk_14aef10()
{
}

// @func 0x0036f770
bool Unk_14aef10::vf_58()
{
    return false;
}

// @func 0x0036f780 sym=_ZN11Unk_14aefb8D2Ev
// @func 0x0036f7c0 sym=_ZN11Unk_14aefb8D0Ev
Unk_14aefb8::~Unk_14aefb8()
{
}

// @func 0x0036f800
bool Unk_14aefb8::vf_58()
{
    return false;
}

// @func 0x0036f810 sym=_ZN11Unk_14af060D2Ev
// @func 0x0036f850 sym=_ZN11Unk_14af060D0Ev
Unk_14af060::~Unk_14af060()
{
}

// @func 0x0036f890
bool Unk_14af060::vf_58()
{
    return false;
}

// @func 0x0036f8a0 sym=_ZN11Unk_14af108D2Ev
// @func 0x0036f8e0 sym=_ZN11Unk_14af108D0Ev
Unk_14af108::~Unk_14af108()
{
}

// @func 0x0036f920
bool Unk_14af108::vf_58()
{
    return false;
}

// @func 0x0036f930 sym=_ZN11Unk_14af1b0D2Ev
// @func 0x0036f970 sym=_ZN11Unk_14af1b0D0Ev
Unk_14af1b0::~Unk_14af1b0()
{
}

// @func 0x0036f9b0
bool Unk_14af1b0::vf_58()
{
    return false;
}

// @func 0x0036f9c0 sym=_ZN11Unk_14af258D2Ev
// @func 0x0036fa00 sym=_ZN11Unk_14af258D0Ev
Unk_14af258::~Unk_14af258()
{
}

// @func 0x0036fa40
bool Unk_14af258::vf_58()
{
    return false;
}

// @func 0x0036fa50 sym=_ZN11Unk_14af300D2Ev
// @func 0x0036fa90 sym=_ZN11Unk_14af300D0Ev
Unk_14af300::~Unk_14af300()
{
}

// @func 0x0036fad0
bool Unk_14af300::vf_58()
{
    return false;
}

// @func 0x0036fae0 sym=_ZN11Unk_14af3a8D2Ev
// @func 0x0036fb20 sym=_ZN11Unk_14af3a8D0Ev
Unk_14af3a8::~Unk_14af3a8()
{
}

// @func 0x0036fb60
bool Unk_14af3a8::vf_58()
{
    return false;
}

// @func 0x0036fb70 sym=_ZN11Unk_14af450D2Ev
// @func 0x0036fbb0 sym=_ZN11Unk_14af450D0Ev
Unk_14af450::~Unk_14af450()
{
}

// @func 0x0036fbf0
bool Unk_14af450::vf_58()
{
    return false;
}

// @func 0x0036fc00 sym=_ZN11Unk_14af4f8D2Ev
// @func 0x0036fc40 sym=_ZN11Unk_14af4f8D0Ev
Unk_14af4f8::~Unk_14af4f8()
{
}

// @func 0x0036fc80
bool Unk_14af4f8::vf_58()
{
    return false;
}

// @func 0x0036fc90 sym=_ZN11Unk_14af5a0D2Ev
// @func 0x0036fcd0 sym=_ZN11Unk_14af5a0D0Ev
Unk_14af5a0::~Unk_14af5a0()
{
}

// @func 0x0036fd10
bool Unk_14af5a0::vf_58()
{
    return false;
}

// @func 0x0036fd20 sym=_ZN11Unk_14af648D2Ev
// @func 0x0036fd60 sym=_ZN11Unk_14af648D0Ev
Unk_14af648::~Unk_14af648()
{
}

// @func 0x0036fda0
bool Unk_14af648::vf_58()
{
    return false;
}

// @func 0x0036fdb0 sym=_ZN11Unk_14ad788D2Ev
// @func 0x0036fdf0 sym=_ZN11Unk_14ad788D0Ev
Unk_14ad788::~Unk_14ad788()
{
}

// @func 0x0036fe30
int Unk_14ad788::vf_60()
{
    return (m_a8 & 4) ? 32 : 1;
}

// @func 0x0036fe50 sym=_ZN11Unk_14ad900D2Ev
// @func 0x0036fe90 sym=_ZN11Unk_14ad900D0Ev
Unk_14ad900::~Unk_14ad900()
{
}

// @func 0x0036fed0 sym=_ZN11Unk_14ad9d0D2Ev
// @func 0x0036ff10 sym=_ZN11Unk_14ad9d0D0Ev
Unk_14ad9d0::~Unk_14ad9d0()
{
}

// @func 0x0036ff50 sym=_ZN11Unk_14adaa0D2Ev
// @func 0x0036ff90 sym=_ZN11Unk_14adaa0D0Ev
Unk_14adaa0::~Unk_14adaa0()
{
}

// @func 0x0036ffd0 sym=_ZN11Unk_14adb70D2Ev
// @func 0x00370010 sym=_ZN11Unk_14adb70D0Ev
Unk_14adb70::~Unk_14adb70()
{
}

// @func 0x00370050
void Unk_14adb70::vf_80()
{
    GetDataSource()->vf_020();
}

// @func 0x003700b0
bool Unk_14adb70::vf_b0()
{
    return false;
}

// @func 0x003700c0 sym=_ZN11Unk_14adc40D2Ev
// @func 0x00370100 sym=_ZN11Unk_14adc40D0Ev
Unk_14adc40::~Unk_14adc40()
{
}

// @func 0x00370140
bool Unk_14adc40::vf_70()
{
    return false;
}

// @func 0x00370150 sym=_ZN11Unk_14adce8D2Ev
// @func 0x00370190 sym=_ZN11Unk_14adce8D0Ev
Unk_14adce8::~Unk_14adce8()
{
}

// @func 0x003701d0
bool Unk_14adce8::vf_70()
{
    return GetDataSource()->vf_0b0();
}

// @func 0x00370230
bool Unk_14adce8::vf_b0()
{
    return true;
}

// @func 0x00370240
int Unk_14addb8::vf_60()
{
    return 1;
}

// @func 0x00370250
int Unk_14addb8::vf_68()
{
    return m_c0;
}

// @func 0x00370260 sym=_ZN11Unk_14ade60D2Ev
// @func 0x003702a0 sym=_ZN11Unk_14ade60D0Ev
Unk_14ade60::~Unk_14ade60()
{
}

// @func 0x003702e0
bool Unk_14ade60::vf_70()
{
    return GetDataSource()->vf_0b0();
}

// @func 0x00370340
bool Unk_14ade60::vf_b0()
{
    return true;
}

// @func 0x00370350 sym=_ZN11Unk_14adf30D2Ev
// @func 0x00370390 sym=_ZN11Unk_14adf30D0Ev
Unk_14adf30::~Unk_14adf30()
{
}

// @func 0x003703d0
int Unk_14adf30::vf_60()
{
    return 0;
}

// @func 0x003703e0
bool Unk_14adf30::vf_b0()
{
    return true;
}

// @func 0x003703f0 sym=_ZN11Unk_14ae000D2Ev
// @func 0x00370430 sym=_ZN11Unk_14ae000D0Ev
Unk_14ae000::~Unk_14ae000()
{
}

// @func 0x00370470 sym=_ZN11Unk_14ae0d0D2Ev
// @func 0x003704b0 sym=_ZN11Unk_14ae0d0D0Ev
Unk_14ae0d0::~Unk_14ae0d0()
{
}

// @func 0x003704f0 sym=_ZN11Unk_14ae1a0D2Ev
// @func 0x00370530 sym=_ZN11Unk_14ae1a0D0Ev
Unk_14ae1a0::~Unk_14ae1a0()
{
}

// @func 0x00370570
bool Unk_14ae1a0::vf_58()
{
    return false;
}

// @func 0x00370580 sym=_ZN11Unk_14ae248D2Ev
// @func 0x003705c0 sym=_ZN11Unk_14ae248D0Ev
Unk_14ae248::~Unk_14ae248()
{
}

// @func 0x00370600
bool Unk_14ae248::vf_58()
{
    return false;
}

// @func 0x00370610 sym=_ZN11Unk_14ae2f0D2Ev
// @func 0x00370650 sym=_ZN11Unk_14ae2f0D0Ev
Unk_14ae2f0::~Unk_14ae2f0()
{
}

// @func 0x00370690
bool Unk_14ae2f0::vf_58()
{
    return false;
}

// @func 0x003706a0 sym=_ZN11Unk_14ae398D2Ev
// @func 0x003706e0 sym=_ZN11Unk_14ae398D0Ev
Unk_14ae398::~Unk_14ae398()
{
}

// @func 0x00370720
bool Unk_14ae398::vf_58()
{
    return false;
}

// @func 0x00370730 sym=_ZN11Unk_14ae440D2Ev
// @func 0x00370770 sym=_ZN11Unk_14ae440D0Ev
Unk_14ae440::~Unk_14ae440()
{
}

// @func 0x003707b0
bool Unk_14ae440::vf_58()
{
    return false;
}

// @func 0x003707c0 sym=_ZN11Unk_14ae4e8D2Ev
// @func 0x00370800 sym=_ZN11Unk_14ae4e8D0Ev
Unk_14ae4e8::~Unk_14ae4e8()
{
}

// @func 0x00370840
bool Unk_14ae4e8::vf_58()
{
    return false;
}

// @func 0x00370850
int Unk_14ae4e8::vf_60()
{
    return (m_a8 & 4) ? 32 : 1;
}

// @func 0x00370870 sym=_ZN11Unk_14ae590D2Ev
// @func 0x003708b0 sym=_ZN11Unk_14ae590D0Ev
Unk_14ae590::~Unk_14ae590()
{
}

// @func 0x003708f0
bool Unk_14ae590::vf_58()
{
    return true;
}

// @func 0x00370900 sym=_ZN11Unk_14ae660D2Ev
// @func 0x00370940 sym=_ZN11Unk_14ae660D0Ev
Unk_14ae660::~Unk_14ae660()
{
}

// @func 0x00370980
bool Unk_14ae660::vf_58()
{
    return false;
}
// @func 0x00370990
int Unk_14af6f0::vf_000()
{
    return m_18;
}

// @func 0x003709a0
void Unk_14af6f0::vf_008(int value)
{
    m_18 = value;
}

// @func 0x003709b0
void Unk_14af6f0::vf_010()
{
    // Complete teardown is a single return in the executable.
}

// @func 0x003709c0
void Unk_14af6f0::vf_018()
{
    ::operator delete(this);
}

// @func 0x003709d0
void Unk_14af6f0::vf_028()
{
    m_10->vf_028();
}

// @func 0x003709e0
void Unk_14af6f0::vf_038()
{
    m_10->vf_038();
}

// @func 0x003709f0
const char* Unk_14af6f0::vf_040()
{
    return m_10->vf_040();
}

// @func 0x00370a00
int Unk_14af6f0::vf_048()
{
    return m_10->vf_048();
}

// @func 0x00370a10
int Unk_14af6f0::vf_050()
{
    return m_10->vf_050();
}

// @func 0x00370a20
const char* Unk_14af6f0::vf_058(int index, int column)
{
    return m_10->vf_058(index, column);
}

// @func 0x00370a30
uint32_t Unk_14af6f0::vf_060(int index, int column)
{
    return m_10->vf_060(index, column);
}

// @func 0x00370a50
Unk_031cd10Params Unk_14af6f0::vf_070(int index, uint32_t key)
{
    return m_10->vf_070(index, key);
}

// @func 0x00370a70
uint32_t Unk_14af6f0::vf_078(int index, uint32_t key)
{
    return m_10->vf_078(index, key);
}

// @func 0x00370a80
bool Unk_14af6f0::vf_150()
{
    return m_10->vf_150();
}

// Selector control paths (menu4).
namespace {
template<class T> inline T& selectorAt(void* p, int offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
inline bool selectorIcon(const Unk_031cd10Params& p)
{
    return p.m_00 && (p.m_00 != 5 || p.m_08[3]);
}
inline Unk_MenuColorXform selectorCombine(const Unk_MenuColorXform& base, const Unk_MenuColorXform& layer)
{
    Unk_MenuColorXform style(base);
    sub_031ac90(&style, &layer);
    return style;
}
inline int selectorValue(Unk_MenuDataSource* source)
{
    return sub_031e3f0(source, source->vf_000());
}
inline void selectorSet(Unk_MenuDataSource* source, int index)
{
    source->vf_008(sub_031e3f0(source, index));
}
}

// @func 0x0033ae60
Unk_MenuColorXform sub_033ae60(const Control* c)
{
    uint32_t packed = 0;
    float scale = 0.9f;
    if (c->m_a8 & 1) scale = 1.125f;
    else if (c->m_a8 & 2) packed = 0xb0b0b0b0;
    else if (c->m_a8 & 4) scale = 1;
    else if (c->m_a8 & 0x20) {
        InitControlSettings();
        for (int i = 0; i < 4; ++i)
            packed |= uint32_t(UnitClamp(g_151b7f8.m_18.m[i]) * 255) << (8*i);
        scale = 1.2f;
    }
    if (c->m_a8 & 8) scale *= 0.8f;
    if (c->m_a8 & 0x10) scale *= 1.4f;
    Unk_MenuColorXform layer;
    if (packed) {
        layer.m[0] = scale;
        return *sub_031aa60(&layer, packed);
    }
    auto color = SetColor(layer, g_151b7f8.m_a4);
    color->m[0] = scale;
    return *color;
}

// @func 0x0033aff0
Unk_MenuSize Unk_14ae708::vf_48(const Unk_MenuDrawCtx* ctx)
{
    auto settings = m_80;
    if (settings && settings->m_62 > 0 && settings->m_64 > 0)
        return {float(settings->m_62), float(settings->m_64)};
    auto c = static_cast<const Control*>(this);
    const char* text = sub_03382b0(c);
    if (!text || !*text) return {0, 0};
    Unk_MenuSize size;
    if (selectorIcon(c->GetDataSource()->vf_070(0, 0x1d63916f))) {
        void* font = ctx->m_00;
        auto params = c->GetDataSource()->vf_070(0, 0x1d63916f);
        size = sub_031cf30(font, &ctx->m_xform, &params);
        size.x += 10;
        size.y += 10;
        font = ctx->m_00;
        auto style = selectorCombine(sub_033ae60(c), ctx->m_xform);
        size.x += sub_031ce40(font, &style, text, ControlWidth(c), true, false).x;
    } else {
        float pad = m_a8 & 4 ? 26 : m_a8 & 0x20 ? 40 : 4;
        void* font = ctx->m_00;
        auto style = selectorCombine(sub_033ae60(c), ctx->m_xform);
        size = sub_031ce40(font, &style, text, ControlWidth(c), true, false);
        size.x += 0.0f;
        size.y += pad;
    }
    if (!(m_a8 & 0x20)) {
        float width = ControlWidth(c);
        if (width <= size.x) size.x = width;
    }
    if (settings) {
        if (settings->m_62 > 0) size.x = settings->m_62;
        if (settings->m_64 > 0) size.y = settings->m_64;
    }
    float height = m_80 ? float(m_80->m_64) : 0;
    if (size.y <= height) size.y = height;
    return size;
}

void sub_033b9f0(Unk_14ad788*, bool);

// @func 0x0033b780
void Unk_14ad788::vf_30(void* p)
{
    auto u = static_cast<Unk_0339520*>(p);
    Control::vf_30(p);
    if (m_b8) {
        float old = m_b8->sub_031aec0(true).m[4];
        m_b8->sub_031ad30(u->m_0c);
        auto src = GetDataSource();
        const char* label = src->vf_058(selectorValue(GetDataSource()), 1);
        bool show = label && *label &&
            ((int32_t(g_156a480->field_130) > int32_t(m_c0 + 75) && m_08) || (m_a8 & 0x10));
        sub_033b9f0(this, show);
        if (old < 0.1f && m_c4 && m_b8->sub_031aec0(true).m[4] > 0.1f) sub_030f3a0(5);
    }
    if (((m_a8 & 4) && u->m_10) || u->m_08 == 5) {
        if ((m_a8 & 0x100) && (selectorAt<uint64_t>(g_156a480, 0x910) & 0xfff7ffdf) != 0x200948)
            return;
        GetDataSource()->vf_098(0);
        HandleControlClicked(m_b0, m_id, 0);
    }
}

// @func 0x0033b9f0
void sub_033b9f0(Unk_14ad788* c, bool show)
{
    InitControlButtonSettings();
    if (!c->m_b8) return;
    auto& s = g_151b918;
    if (show && !c->m_c4) {
        Unk_MenuColorXform initial;
        initial.m[4] = 0;
        initial.m[8] = s.m_50[10];
        c->m_b8->sub_031ad50(&initial, 0, -1);
        Unk_MenuColorXform target;
        target.m[4] = 1;
        c->m_b8->sub_031ad50(&target, 5, s.m_50[8]);
    } else if (!show && c->m_c4) {
        Unk_MenuColorXform target;
        target.m[4] = 0;
        c->m_b8->sub_031ad50(&target, 3, s.m_50[9]);
    }
    c->m_c4 = show;
}

// @func 0x0033c9d0
Unk_MenuSize Unk_14ad788::vf_48(const Unk_MenuDrawCtx* ctx)
{
    if (!sub_031e3a0(static_cast<const Control*>(this)->GetDataSource())) return {0, 0};
    InitControlSettings();
    InitControlButtonSettings();
    void* font = ctx->m_00;
    Unk_MenuColorXform style(ctx->m_xform);
    Unk_MenuColorXform first;
    first.m[0] = 1;
    sub_031ac90(&style, &first);
    Unk_MenuColorXform second;
    second.m[0] = g_151b918.m_00;
    sub_031ac90(&style, &second);
    auto size = sub_031ce40(font, &style, sub_03382b0(this), 0, false, false);
    if (m_a8 & 0x20) size.y += g_151b918.m_50[2];
    float width = ControlWidth(this);
    size.x = size.x > width ? size.x : width;
    return size;
}

// @func 0x0033cf80
void Unk_14ad830::vf_30(void* p)
{
    auto u = static_cast<Unk_0339520*>(p);
    if (!m_170) {
        int initial = selectorValue(GetDataSource());
        m_168 = m_16c = initial;
        vf_a8(initial, initial);
        m_170 = true;
    }
    Control::vf_30(p);
    int current = selectorValue(GetDataSource());
    int lo = GetDataSource()->vf_048(), hi = GetDataSource()->vf_050();
    m_ad = true;
    if (current < lo) current = lo;
    if (current > hi) current = hi;
    int count = hi - lo + 1;
    if (!GetDataSource()->vf_0b8(current) && hi >= lo) {
        for (int j = current - lo + 1; ; ++j) {
            int candidate = lo + j % count;
            if (candidate == current) {
                m_ad = false;
                break;
            }
            if (GetDataSource()->vf_0b8(candidate)) {
                selectorSet(GetDataSource(), candidate);
                current = selectorValue(GetDataSource());
                break;
            }
        }
    }
    if (m_16c > hi || m_16c != current || m_16c < lo || m_168 < lo || m_168 > hi) {
        m_168 = m_16c;
        vf_a8(current, m_16c);
    } else {
        bool previous = u->m_08 == (m_ac ? 3 : 1);
        bool next = u->m_08 == (m_ac ? 4 : 2);
        // Keep the original signed remainder and unbounded scans.
        if (previous && vf_98()) {
            int j = current + hi - 2*lo;
            int candidate;
            do { candidate = lo + j-- % count; } while (!GetDataSource()->vf_0b8(candidate));
            selectorSet(GetDataSource(), candidate);
        } else if (next && vf_a0()) {
            int j = current + 1 - lo;
            int candidate;
            do { candidate = lo + j++ % count; } while (!GetDataSource()->vf_0b8(candidate));
            selectorSet(GetDataSource(), candidate);
        }
        int value = selectorValue(GetDataSource());
        if (value != current) {
            m_168 = m_16c;
            vf_a8(value, current);
            vf_b8();
        }
    }
    m_b0.sub_031ad30(u->m_0c);
    m_10c.sub_031ad30(u->m_0c);
    m_16c = selectorValue(GetDataSource());
}


// @func 0x0033eef0
Unk_14ad9d0::Unk_14ad9d0(void* host, Unk_MenuDataSource* source, int flags)
    : Unk_14ad900(0, source, flags), m_178(host), m_180(0), m_184(0), m_188(0),
      m_18c(0), m_190(0), m_194(0), m_198(1)
{
    vf_a8(m_16c, m_16c);
}

// @func 0x0033f130
void Unk_14ad9d0::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    auto u = static_cast<Unk_0339520*>(p);
    if (m_178 && u->m_08 == 5) {
        for (int i = 0; i < 2; ++i) {
            if (GetDataSource()->vf_148(i) && selectorValue(GetDataSource()) == i) {
                void* host = m_178;
                HandleControlClicked(host, GetDataSource()->vf_148(i), 0);
            }
        }
    }
    if ((m_a8 & 1) && (m_a8 & 5) && m_08 && m_188 > m_190 + 10) {
        auto held = selectorAt<uint64_t>(g_156a480, 0x910);
        float speed = u->m_0c + m_198;
        m_198 = held & 3 ? (speed > 4 ? 4 : speed) : 1;
        float step = m_198 * (u->m_0c * 200);
        if (held & 1) {
            float y = m_194 - step;
            m_194 = y < 0 ? 0 : y;
        } else if (held & 2) {
            float y = step + m_194;
            m_194 = m_188 - m_190 < y ? m_188 - m_190 : y;
        }
    }
}

// INFERRED: TU-local rectangles from the stores through +0x7c and vf_48.
struct Unk_033f4b0
{
    Unk_MenuRect m_00, m_10, m_20, m_30, m_40, m_50, m_60, m_70;
};
static_assert(sizeof(Unk_033f4b0) == 0x80, "selector layout");

// @func 0x0033f4b0
Unk_033f4b0 sub_033f4b0(const Unk_14ad9d0* c, const Unk_MenuDrawCtx* ctx, const float* origin)
{
    void* font = ctx->m_00;
    auto params = c->GetDataSource()->vf_070(0, 0);
    auto size = sub_031cf30(font, &ctx->m_xform, &params);
    float gap = sub_033f480(c) ? 10 : 0;
    float x = origin[0], y = origin[1], w = size.x, h = size.y;
    Unk_033f4b0 result;
    result.m_60 = {x, y, w, h};
    if (c->m_a8 & 6) {
        result.m_60.x = x + 520 - w;
        result.m_00 = {35 + result.m_60.x, y + 0.0f, w - 40, h};
        result.m_10 = {result.m_00.x + 20, result.m_00.y + 40, (w - 40) - 40 - 16, (h - 80) - 45};
        result.m_20 = {x + 20 + 520 - gap, y, gap, h};
    } else if (c->m_a8 & 1) {
        h = 340;
        result.m_00 = {x + w, y, 520 - w - gap, h};
        result.m_10 = {x + w + 8, y + 8, result.m_00.w - 16 - 8, 324};
        result.m_20 = {x + 520 - gap, y, gap, h};
    } else {
        font = ctx->m_00;
        auto text = sub_03382b0(c);
        auto label = sub_031ce40(font, &ctx->m_xform, text, 520 - h - 16, true, false);
        x = origin[0];
        y = origin[1];
        float width = 520 - h;
        h = 16 + (h > label.y ? h : label.y);
        result.m_00 = {x + w, y, width, h};
        result.m_10 = {x + w + 8, y + 8, width - 16, h - 16};
        result.m_20 = {0, 0, 1, 1};
        result.m_60.h = h;
    }
    float row = y + h + 20;
    result.m_30 = {x, row, 520, 40};
    result.m_40 = {x, row, 210, 40};
    result.m_50 = {x + 260 + 50, row, 210, 40};
    result.m_70 = {x, y, 520, row + 40 - y};
    return result;
}

// @func 0x0033f870
void Unk_14ad9d0::vf_50(bool active)
{
    Control::vf_50(active);
    if (!active) return;
    if (m_a8 & 1) {
        m_180 = 0;
        m_194 = 0;
        m_198 = 1;
    }
    if (GetDataSource()->vf_050() == 1) selectorSet(GetDataSource(), 1);
}

// @func 0x00340750
Unk_MenuSize Unk_14ad9d0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    float origin[2] = {};
    auto layout = sub_033f4b0(this, ctx, origin);
    return {layout.m_70.w, layout.m_70.h};
}

// @func 0x00355bb0
Unk_MenuSize Unk_14ae858::vf_48(const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    int rows = int(c->GetDataSource()->vf_128());
    if (!rows)
        return Unk_MenuSize(0, 0);
    int columns = c->GetDataSource()->vf_130();
    float width = 0;
    for (int i = 0; i < columns; ++i)
        width += c->GetDataSource()->vf_100(0, i).m_14;
    float header = sub_0355ad0(c, ctx);
    return Unk_MenuSize(width, float(rows) * sub_0355b70(c, ctx) + header);
}

// @func 0x00358770
Unk_MenuSize Unk_14ae9d0::vf_48(const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    auto* index = c->GetDataSource();
    auto params = source->vf_070(sub_031e3f0(index, index->vf_000()), 0);
    if (!params.m_00 || (params.m_00 == 5 && !params.m_08[3]))
        return Unk_MenuSize(0, 0);
    auto size = sub_031cf30(ctx->m_00, &ctx->m_xform, &params);
    if (m_a8 & 1)
        return Unk_MenuSize(1.11111116f * size.x, 1.11111116f * size.y);
    float width = ControlWidth(this);
    if (size.x > width || ((m_a8 & 2) && width > size.x))
    {
        size.y *= width / size.x;
        size.x = width;
    }
    return size;
}

static inline Unk_MenuBorder ControlLineStyle(const Unk_MenuColorXform& xform)
{
    const auto& s = g_151b7f8;
    Unk_MenuBorder style;
    style.m_index = 14;
    style.m_width = s.m_90;
    style.m_u = 0;
    style.m_2c = 0;
    style.m_scale = 1;
    style.m_color.m[0] = s.m_94.m[0] * sub_031aab0(&xform).m[0];
    style.m_color.m[1] = s.m_94.m[1] * sub_031aab0(&xform).m[1];
    style.m_color.m[2] = s.m_94.m[2] * sub_031aab0(&xform).m[2];
    style.m_color.m[3] = xform.m[4];
    return style;
}

// @func 0x0035ce00
void Unk_14ae398::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    float x = float(int(0.5f + ctx->m_xform.m[8]));
    float y = float(int(0.5f + ctx->m_xform.m[9]));
    float inset = g_151b7f8.m_88;
    float cy = 0.5f * m_90[3] + m_90[1] + y;
    Unk_031d7d0Point line[] = {
        {m_90[0] + inset + x, cy, 0, -1},
        {m_90[0] + m_90[2] - inset + x, cy, 0, 1}
    };
    auto style = ControlLineStyle(ctx->m_xform);
    if (Control::vf_78())
        sub_031d7d0(ctx->m_00, win, &style, line, 2);
}

// @func 0x0035d120
void Unk_14ae440::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    float x = float(int(0.5f + ctx->m_xform.m[8]));
    float y = float(int(0.5f + ctx->m_xform.m[9]));
    float inset = g_151b7f8.m_88;
    float cx = 0.5f * m_90[2] + m_90[0] + x;
    Unk_031d7d0Point line[] = {
        {cx, m_90[1] - inset + y, -1, 0},
        {cx, m_90[1] + m_90[3] + inset + y, 1, 0}
    };
    auto style = ControlLineStyle(ctx->m_xform);
    sub_031d7d0(ctx->m_00, win, &style, line, 2);
}

// UNRESOLVED: no caller or table reference. Original instructions: xor eax, eax, ret.
// @func 0x0035d390
int sub_035d390()
{
    return 0;
}

// UNRESOLVED: no caller or table reference. Original instructions: ret.
// @func 0x0035e7e0
void sub_035e7e0()
{
}

// @func 0x0035ecb0
void Unk_14aeb20::vf_30(void* p)
{
    sub_0314900(g_158d680, true, 0, nullptr);
    if (!(static_cast<Unk_0339520*>(p)->m_0c > 0))
        return;
    if (g_16786d0.m_4d0 == 0x6299e3f0 && g_16786d0.m_390)
    {
        NdMusicManager* music;
        __builtin_memcpy(&music, g_1524a70.pad_58 + 0x38, sizeof(music));
        music->sub_0727c90(2);
        sub_084baf0(&g_16786d0, 1.0f);
    }
    else
    {
        sub_084bb00(&g_16786d0);
        sub_03095f0(g_158d680);
    }
}

// @func 0x0035ed60
void Unk_14aeb20::vf_80()
{
    if (sub_0317300(g_158d680) == 0xe29a2554 || sub_0317300(g_158d680) == 0x7a20df41)
        return;
    auto& state = g_16786d0;
    uint8_t* entry = &state.m_3a8[int64_t(state.m_4cc) * 0x104];   // 0x104-byte records
    sub_084bae0(&state, &entry[0xc0], 0x6299e3f0, 0);
}

// @func 0x0035edc0
void Unk_14aeb20::vf_88()
{
    sub_084bb00(&g_16786d0);
}

template<class List>
static void UpdateListPreview(List* list, int selection)
{
    int index = sub_03203c0(list->GetDataSource(), selection);
    float x = 0, y = 0, z = 0, scale = 1;
    if (index >= 0) {
        auto* table = (const uint8_t*)LookupPointer(0x8ad2cfce);
        if (table) {
            auto* data = *(const uint8_t* const*)(table + 8);
            auto* pos = (const float*)(data + index * 0x60 + 0x30);
            x = pos[0];
            y = pos[1];
            z = pos[2];
            scale = pos[3];
        }
    }
    void* scene = (uint8_t*)list->m_178 + 0x10;
    auto* source = list->GetDataSource();
    auto* name = source->vf_058(sub_031e3f0(source, source->vf_000()), 7);
    sub_031be40(scene, name, true, 0, -1, x, y, z, scale);
}

// Both list classes have the same focus path (normalized hash 3e9c0fe7195b11b9).
template<class List>
static void SetListFocus(List* list, bool active)
{
    list->Control::vf_50(active);
    auto fg = active ? list->vf_00() : list->vf_08();
    list->m_b0.sub_031ad50(&fg, 0, -1.0f);
    auto bg = list->vf_08();
    list->m_10c.sub_031ad50(&bg, 0, -1.0f);

    if (list->m_a8 & 0x40000) {
        if (active) {
            if (list->m_18c == -1) {
                auto* source = list->GetDataSource();
                list->m_18c = sub_031e3f0(source, source->vf_000());
            }
        } else if (sub_0314900(g_158d680, true, 0, nullptr) == 6) {
            auto* source = list->GetDataSource();
            source->vf_008(sub_031e3f0(source, list->m_18c));
            list->m_18c = -1;
        }
    }

    if (!(list->m_a8 & 2))
        return;
    if (!active) {
        sub_031be40((uint8_t*)list->m_178 + 0x10, nullptr, true, 0, -1, 0, 0, 0, 1);
        return;
    }

    UpdateListPreview(list, list->m_16c);
}

// @func 0x0034b4d0
void Unk_14adce8::vf_50(bool active)
{
    SetListFocus(this, active);
}

// @func 0x00352c50
void Unk_14ade60::vf_50(bool active)
{
    SetListFocus(this, active);
}

static int ListIndex(Unk_MenuDataSource* source)
{
    return sub_031e3f0(source, source->vf_000());
}

static void CopyListIndex(Unk_MenuDataSource* to, Unk_MenuDataSource* from)
{
    to->vf_008(sub_031e3f0(to, ListIndex(from)));
}

// @func 0x0034bcb0
void Unk_14addb8::vf_30(void* p)
{
    auto* u = (Unk_0339520*)p;
    m_anim.sub_031ad30(u->m_0c);
    if (m_pDataSource)
        m_pDataSource->vf_028();

    uint32_t action = 0;
    if (m_c0) {
        if (u->m_08 == 6 || !GetDataSource()->vf_150()) {
            CopyListIndex(m_b8, GetDataSource());
            m_c0 = 0;
            m_b0->vf_50(false);
            sub_030f3a0(14);
        } else if (u->m_08 == 5) {
            CopyListIndex(GetDataSource(), m_b8);
            m_c0 = 0;
            m_b0->vf_50(false);
            HandleControlClicked(u->m_00, m_id, ListIndex(GetDataSource()));
            GetDataSource()->vf_098(ListIndex(GetDataSource()));
        }
        if (m_c0)
            action = u->m_08;
    } else if (u->m_08 == 5) {
        CopyListIndex(m_b8, GetDataSource());
        sub_030f3a0(13);
        m_c0 = 1;
        m_b0->vf_50(true);
    }
    Unk_0339520 input{u->m_00, action, u->m_0c, 0};
    m_b0->vf_30(&input);
    float target = m_08 && m_c0 ? 1.0f : 0.0f;
    if (target > m_c4) {
        float v = m_c4 + 10.0f * u->m_0c;
        m_c4 = v < target ? v : target;
    }
    if (m_c4 > target) {
        float v = m_c4 - 10.0f * u->m_0c;
        m_c4 = v > target ? v : target;
    }
}

static int ClampedListIndex(Unk_14ad830* c, int index)
{
    int low = c->GetDataSource()->vf_048();
    int high = c->GetDataSource()->vf_050();
    if (index < low) index = low;
    return index > high ? high : index;
}

// @func 0x003533e0
void Unk_14adf30::vf_30(void* p)
{
    Unk_14ad830::vf_30(p);
    auto* u = (Unk_0339520*)p;
    int index = ListIndex(GetDataSource());
    float* motion = m_180.m;
    int direction;
    __builtin_memcpy(&direction, motion + 2, sizeof(direction));
    if (direction) {
        motion[3] = 0;
        uint32_t state = *(uint32_t*)((uint8_t*)m_178 + 0x150);
        if (state != 1 && state != 2)
            motion[0] += 1.5f * u->m_0c;
        if (motion[0] < 1.0f) {
            float t = 1.0f - motion[0];
            motion[1] = 1.0f - t * t;
            if (motion[1] < 0.5f && ClampedListIndex(this, m_168) >= 0)
                index = ClampedListIndex(this, m_168);
        } else {
            motion[2] = motion[0] = motion[1] = 0;
        }
    } else {
        motion[3] += u->m_0c;
    }
    if ((uint32_t)m_194 >= 7)
        sub_031df40((uint8_t*)m_178 + 0x10, GetDataSource()->vf_058(index, 5));
    m_194 = (int)((uint32_t)m_194 + 1);
    if (u->m_08 != 0 && u->m_08 != 3 && u->m_08 != 4)
        motion[3] = 0;
    float step = u->m_0c * 2.0f;
    if (motion[3] < 2.0f) {
        float v = m_190 + step;
        m_190 = v < 1.0f ? v : 1.0f;
    } else {
        float v = m_190 - step;
        m_190 = v > 0 ? v : 0;
    }
}

// @func 0x0033d7a0
void Unk_14ad830::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_MenuColorXform scaled(ctx->m_xform);
    Unk_MenuColorXform factor;
    factor.m[0] = 0.8f;
    sub_031ac90(&scaled, &factor);
    auto label = selectorCombine(scaled, sub_03384d0(this, false, true));
    auto clip = sub_033e030(this, ctx);
    clip.w += 0.0f - int(0.5f + label.m[8]);
    clip.h += 0.0f;
    void* font = ctx->m_00;
    auto text = sub_03382b0(this);
    auto rect = sub_033e030(this, ctx);
    sub_031c850(font, win, &label, text, &rect.x, 0, 1, 0, &clip.x, false, false, false);

    auto right = sub_033e110(this, ctx);
    Unk_MenuColorXform small;
    small.m[0] = 0.75f;
    auto style = selectorCombine(ctx->m_xform, small);
    if (m_08) vf_90(win, ctx, &style, m_90);
    auto c = static_cast<const Control*>(this);
    if (!c->GetDataSource()->vf_150()) return;
    Unk_MenuColorXform arrows;
    sub_033e1f0(this, &arrows);
    int current = selectorValue(c->GetDataSource());
    int lo = c->GetDataSource()->vf_048(), hi = c->GetDataSource()->vf_050();
    Unk_MenuRect arrow(right.x - 16 - 8, right.y, 16, right.h);
    for (int i = 0; i < 2; ++i) {
        font = ctx->m_00;
        auto edge = selectorCombine(selectorCombine(arrows, style), scaled);
        Unk_MenuColorXform opacity;
        opacity.m[4] = current == (i ? hi : lo) ? 0.25f : 1;
        auto color = selectorCombine(edge, opacity);
        Unk_031cd10Params params;
        SetParams(params, 8);
        params.m_08[2] = i ? 1 : -1;
        sub_031cd10(font, win, &color, &params, &arrow, i ? 0 : 2, 1);
        arrow.x += 16;
    }
}

// @func 0x0033e800
void Unk_14ad900::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto c = static_cast<const Control*>(this);
    if (!sub_031e3a0(c->GetDataSource())) return;
    Unk_14ad830::Draw(win, ctx);
    int lo = c->GetDataSource()->vf_048();
    const char* left = m_pDataSource ? m_pDataSource->vf_058(lo, 0) : "";
    int hi = c->GetDataSource()->vf_050();
    const char* right = m_pDataSource ? m_pDataSource->vf_058(hi, 0) : "";
    auto a = m_b0.sub_031aec0(true);
    auto b = m_10c.sub_031aec0(true);
    int current = selectorValue(c->GetDataSource());
    bool first = current == c->GetDataSource()->vf_048();
    auto& anim = first ? a : b;
    const char* text = first ? left : right;
    sub_031ce40(ctx->m_00, &anim, text, 0, false, false);
    auto r = sub_033e110(this, ctx);
    void* font = ctx->m_00;
    auto base = sub_03384d0(this, false, true);
    base.m[8] = ctx->m_xform.m[8] + 16;
    if (!first) base.m[8] += 16;
    auto style = selectorCombine(selectorCombine(base, anim), ctx->m_xform);
    float box[4] = {};
    sub_031c850(font, win, &style, text, &r.x, 0, 1, 0, box, false, false, false);
}

// @func 0x00340860
void Unk_14adaa0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!sub_03382f0(this)) return;
    Unk_14ad830::Draw(win, ctx);
    auto c = static_cast<const Control*>(this);
    int current = selectorValue(c->GetDataSource());
    int amount = (current - c->GetDataSource()->vf_048()) * 100;
    int hi = c->GetDataSource()->vf_050();
    int percent = amount / (hi - c->GetDataSource()->vf_048());
    auto r = sub_033e110(this, ctx);
    r.x += 16;
    r.w -= 16;
    void* font = ctx->m_00;
    auto base = sub_03384d0(this, false, true);
    base.m[8] = ctx->m_xform.m[8];
    auto color = selectorCombine(base, ctx->m_xform);
    Unk_031cd10Params params;
    SetParams(params, 6);
    params.m_08[2] = percent;
    sub_031cd10(font, win, &color, &params, &r, 2, 1);
}

// @func 0x00340f50
void Unk_14adb70::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto c = static_cast<const Control*>(this);
    Unk_MenuColorXform layer(ctx->m_xform);
    int hi = c->GetDataSource()->vf_050();
    if (hi <= c->GetDataSource()->vf_048()) {
        Unk_MenuColorXform tint;
        sub_031ac90(&layer, sub_031aa60(&tint, 0xff788870));
    }
    // INFERRED: the full draw context includes the 0x1c bytes after the base.
    struct LocalContext : Unk_MenuDrawCtx { uint8_t tail[0x1c]; };
    auto copy = *static_cast<const LocalContext*>(ctx);
    copy.m_xform = layer;
    int current = selectorValue(c->GetDataSource());
    auto r = sub_033e110(this, &copy);
    Unk_14ad830::Draw(win, &copy);
    auto base = sub_03384d0(this, false, true);
    base.m[8] = copy.m_xform.m[8] + 16;
    Unk_MenuColorXform small;
    small.m[0] = 0.75f;
    auto style = selectorCombine(selectorCombine(base, small), copy.m_xform);
    Unk_MenuRect box(r.x, r.y, r.w - int(0.5f + style.m[8]), r.h);
    bool option = m_a8 & 0x20000000;
    void* font = copy.m_00;
    auto color = selectorCombine(style, m_b0.sub_031aec0(true));
    const char* text = m_pDataSource ? m_pDataSource->vf_058(current, 0) : "";
    sub_031c850(font, win, &color, text, &r.x, 0, 1, 0, &box.x, false, false, option);
    font = copy.m_00;
    auto previous = selectorCombine(style, m_10c.sub_031aec0(true));
    int index = m_168;
    int lo = c->GetDataSource()->vf_048();
    hi = c->GetDataSource()->vf_050();
    if (index < lo) index = lo;
    if (index > hi) index = hi;
    text = m_pDataSource ? m_pDataSource->vf_058(index, 0) : "";
    sub_031c850(font, win, &previous, text, &r.x, 0, 1, 0, &box.x, false, false, option);
}



template<class List>
static void ScrollList(List* list, int value)
{
    int previous = list->m_188;
    list->m_1c4 = 1;
    int lo = list->GetDataSource()->vf_048(), hi = list->GetDataSource()->vf_050();
    int limit = list->m_184;
    if (hi - lo >= limit && !(list->m_a8 & 0x800000)) limit -= 2;
    if (hi - lo >= limit) {
        int half = (limit - 1) / 2;
        if (value >= half) list->m_188 = value - half;
        if (list->m_188 > hi - limit) list->m_188 = hi - limit + 1;
    }
    if (list->m_188 >= value) {
        list->m_188 = lo >= value - 1 ? lo : value - 1;
    } else if (limit - 1 + list->m_188 <= value) {
        list->m_188 = (hi <= value + 1 ? hi : value + 1) + 1 - limit;
    }
    if (previous != list->m_188) {
        list->m_190 = previous < list->m_188 ? 1 : -1;
        list->m_194 = 0;
    }
    auto normal = list->vf_08();
    auto active = list->m_08 ? list->vf_00() : normal;
    if (list->m_170) {
        list->m_b0.sub_031ad50(&normal, 0, 0);
        list->m_b0.sub_031ad50(&active, 0, -1);
        list->m_10c.sub_031ad50(&active, 0, 0);
    } else {
        list->m_b0.sub_031ad50(&active, 0, -1);
    }
    list->m_10c.sub_031ad50(&normal, 0, -1);
}

// @func 0x00345550
void Unk_14adce8::vf_a8(int value, int /*next*/)
{
    ScrollList(this, value);
    if (m_08 && (m_a8 & 2))
        UpdateListPreview(this, value);
}

// @func 0x003459a0
void Unk_14adce8::vf_30(void* p)
{
    auto u = static_cast<Unk_0339520*>(p);
    Unk_14ad830::vf_30(p);
    m_1c8 = m_1c8 * 0.4f + m_1cc * 0.6f;
    if (m_1c4 != 0) {
        m_1c4 += u->m_0c * -6;
        if (m_1c4 < 0) m_1c4 = 0;
    }
    if (m_190) {
        m_194 += u->m_0c * 8;
        if (m_194 > 1) m_190 = 0;
    }
    selectorValue(GetDataSource());
    GetDataSource()->vf_048();
    GetDataSource()->vf_050();
    uint32_t confirm = GetDataSource()->vf_078(0, 0x8581a8d1) ? 9 : 5;
    float dt = selectorAt<float>(g_156a480, 0x138);
    if (m_1d4 > 0) m_1d4 -= dt;
    if (m_1d8 > 0) m_1d8 -= dt;
    if (u->m_08 == 1) m_1d4 = 0.2f;
    if (u->m_08 == 2) m_1d8 = 0.2f;
    if (u->m_08 == confirm) {
        if (sub_031e3c0(GetDataSource())) {
            GetDataSource()->vf_098(m_16c);
            HandleControlClicked(m_178, m_id, m_16c);
        }
        if (m_a8 & 0x40000) {
            m_18c = -1;
            sub_030fcc0(m_178, false);
        }
    }
    if (m_id == 0xf700ae93) {
        switch (sub_0314900(g_158d680, true, 0, nullptr)) {
        case 7: {
            void* host = m_178;
            uint32_t action = sub_0be8610(m_id, "_ALL", true);
            HandleControlClicked(host, action, m_16c);
            break;
        }
        case 8: {
            auto& flag = selectorAt<int>(&g_181dc20, 0x140);
            flag = flag == 0;
            sub_030f3a0(1);
            break;
        }
        case 9:
            selectorAt<uint8_t>(g_156a488, 0x33e4) ^= 1;
            break;
        }
    }
    if (m_a8 & 2) {
        float step = u->m_0c;
        if (!sub_031bff0(static_cast<uint8_t*>(m_178) + 0x10) || !m_08) step = -step;
        float value = step + m_198.m[4];
        m_198.m[4] = value > 1 ? 1 : value < 0 ? 0 : value;
        if (sub_03203c0(GetDataSource(), m_16c) >= 0) LookupPointer(0x8ad2cfce);
    }
}

// @func 0x0035c530
Unk_Layout376* sub_035c530(Control* c)
{
    auto* layout = reinterpret_cast<Unk_Layout376*>(sub_0338fb0());
    sub_0301350(layout, 2);
    layout->inset = Unk_MenuRect(0, 0, 0, 0);
    Unk_MenuColorXform root;
    sub_031aa60(&root, 0x40000000);
    Unk_Image376 background;
    SetParams(background.params, 0);
    sub_0303060(layout->nodes, &root, background);

    auto* title = sub_0302dc0(layout->nodes, 0xed9203d6, 0, 0);
    Unk_MenuColorXform text;
    SetColor(text, g_151b7f8.m_a4)->m[0] = 1;
    const Control* control = c;
    title = sub_0302f30(title, &text, control->GetDataSource()->vf_040(), 1, 1, false, false, false);
    Unk_MenuColorXform fill;
    sub_031aa60(&fill, 0x50000000);
    Unk_Image376 image;
    SetParams(image.params, 0);
    sub_0303060(title, &fill, image);
    const char* detail = control->GetDataSource()->vf_058(0, 0);
    if (detail && *detail)
    {
        auto* line = sub_0302dc0(layout->nodes, 0xae324bfe, 0, 0);
        Unk_MenuColorXform color;
        SetColor(color, g_151b7f8.m_a4)->m[0] = 1;
        Unk_MenuColorXform scale;
        scale.m[0] = 0.75f;
        sub_031ac90(&color, &scale);
        sub_0302f30(line, &color, detail, 1, 1, true, false, false);
    }
    return layout;
}

// @func 0x0035cab0
Unk_Layout376* sub_035cab0(Control* c)
{
    auto* layout = reinterpret_cast<Unk_Layout376*>(sub_0338fb0());
    sub_0301350(layout, 2);
    layout->inset = Unk_MenuRect(0, 0, 0, 0);
    auto* icon = sub_0302dc0(layout->nodes, 0x14455511, 0, 20);
    Unk_MenuColorXform color;
    Unk_Image376 image;
    SetParams(image.params, 12);
    sub_0302e70(icon, &color, image, 1, 1);

    char number[64], text[128];
    sub_031e340(number, sizeof(number), g_15686f0.field_180);
    const char* prefix = sub_0be50f0(&g_1a89460, 0x9b5b3c66);
    const char* suffix = sub_0be50f0(&g_1a89460, 0x10401cf6);
    sprintf(text, "%s%s %s", prefix, number, suffix);
    auto* node = sub_0302dc0(layout->nodes, 0x80a038c1, 0, 0);
    Unk_MenuColorXform input;
    input.m[9] = 10;
    auto style = c->vf_10(&input);
    sub_0302f30(node, &style, text, 1, 1, true, false, false);
    return layout;
}

// @func 0x003606c0
void Unk_14aebc8::vf_30(void* p)
{
    auto* clock = g_156a480;
    float elapsed = float(int32_t(clock->field_130 - m_ac)) / 300.0f;
    if (elapsed < 0)
        return;
    uint32_t index = uint32_t(elapsed / 3.0f);
    if (index >= m_c8 || static_cast<Unk_0339520*>(p)->m_08 == 5)
    {
        uint32_t state = sub_03170c0(g_158d680);
        if (!state && !g_151f734[0xdb] && !m_d4)
        {
            m_d4 = 1;
            sub_03b5b30();
        }
        else if (g_151f734[0xdb])
        {
            m_ac = clock->field_130;
            m_cc = 0;
        }
    }
    else if (index != m_cc)
    {
        m_cc = index;
        Unk_SpawnInfo_14d83b8 info(0x7b5ce7bc, 0);
        sub_0a80bb0(&info, nullptr);
    }
    float t = UnitClamp((elapsed - float(int32_t(m_cc)) * 3.0f) * 2.0f);
    float scale = t + (1.0f - t) * 10.0f;
    m_d0 = scale < 1 ? 1 : (scale > 10 ? 10 : scale);
}

// @func 0x00360830
void Unk_14aebc8::vf_80()
{
    m_d5 = 1;
    m_d4 = 0;
    m_c4 = 1;
    m_cc = 0;
    m_d0 = 1;
    m_c0 = 0;
    m_ac = g_156a480->field_130;
    Unk_SpawnInfo_14d83b8 info(0x7b5ce7bc, 0);
    sub_0a80bb0(&info, nullptr);
    uint32_t value, first, second, extra;
    __builtin_memcpy(&value, g_158d680 + 0x2890, sizeof(value));
    m_b4 = sub_039cb70(g_159b218);
    __builtin_memcpy(&first, g_159b218 + 0x44, sizeof(first));
    __builtin_memcpy(&second, g_159b218 + 0x48, sizeof(second));
    m_b0 = m_b4 - first - second;
    uint32_t count = sub_04064f0(g_15dd3b0, value);
    __builtin_memcpy(&extra, g_159b218 + 0x3b0, sizeof(extra));
    m_c8 = count + extra;
    m_bc = sub_0407580(g_15dd3b0, m_b0);
}

// @func 0x003611a0
void Unk_14aedc0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_MenuColorXform input(ctx->m_xform);
    float rect[] = {m_90[0] + 2, m_90[1] + 2, m_90[2] - 4, m_90[3] - 4};
    int invitations = g_16f7960.field_04;
    const char* first = sub_0be50f0(&g_1a89460, 0x6e83df53);
    int count = g_1a92210.sub_0c0da50();
    const char* second = sub_0be50f0(&g_1a89460, 0x885ef7e9);
    char text[256];
    if (invitations)
        sprintf(text, "|T|%s(%i) |START|%s(%i)", first, count, second, g_16f7960.field_04);
    else
        sprintf(text, "|T|%s(%i) |START|%s", first, count, second);
    void* font = ctx->m_00;
    auto color = vf_10(&input);
    Unk_MenuColorXform scale;
    scale.m[0] = 0.75f;
    sub_031ac90(&color, &scale);
    float box[4] = {};
    sub_031c850(font, win, &color, text, rect, 0, 2, 0, box, false, false, false);
}

// @func 0x0034d480
void Unk_14ade60::vf_a8(int value, int /*next*/)
{
    ScrollList(this, value);
    if (m_08 && (m_a8 & 2))
        UpdateListPreview(this, m_16c);
}

// @func 0x0034d8b0
void Unk_14ade60::vf_30(void* p)
{
    auto u = static_cast<Unk_0339520*>(p);
    Unk_14ad830::vf_30(p);
    m_1c8 = m_1c8 * 0.3999999761581421f + m_1cc * 0.6f;
    if (m_1c4 != 0) {
        m_1c4 += u->m_0c * -6;
        if (m_1c4 < 0) m_1c4 = 0;
    }
    if (m_190) {
        m_194 += u->m_0c * 8;
        if (m_194 > 1) m_190 = 0;
    }
    selectorValue(GetDataSource());
    GetDataSource()->vf_048();
    GetDataSource()->vf_050();
    uint32_t confirm = GetDataSource()->vf_078(0, 0x8581a8d1) ? 9 : 5;
    float dt = selectorAt<float>(g_1524a70.field_18, 0x138);
    if (m_1d4 > 0) m_1d4 -= dt;
    if (m_1d8 > 0) m_1d8 -= dt;
    if (u->m_08 == 1) m_1d4 = 0.2f;
    if (u->m_08 == 2) m_1d8 = 0.2f;
    if (u->m_08 >= 3 && u->m_08 <= 5) {
        static constexpr uint32_t actions[] = {0x82e223e7, 0x5a329348, 0x26919b57};
        GetDataSource()->vf_088(m_16c, 0xa5798db6, actions[u->m_08 - 3]);
    }
    if (u->m_08 == confirm) {
        if (sub_031e3c0(GetDataSource())) {
            GetDataSource()->vf_098(m_16c);
            HandleControlClicked(m_178, m_id, m_16c);
        }
        if (m_a8 & 0x40000) {
            m_18c = -1;
            sub_030fcc0(m_178, false);
        }
    }
    if (m_id == 0xf700ae93) {
        switch (sub_0314900(g_158d680, true, 0, nullptr)) {
        case 7: {
            void* host = m_178;
            uint32_t action = sub_0be8610(m_id, "_ALL", true);
            HandleControlClicked(host, action, m_16c);
            break;
        }
        case 8: {
            auto& flag = selectorAt<int>(&g_181dc20, 0x140);
            flag = flag == 0;
            sub_030f3a0(1);
            break;
        }
        case 9:
            if (sub_0033d60(g_1518510))
                selectorAt<uint8_t>(g_156a488, 0x33e4) ^= 1;
            break;
        }
    }
    if (m_a8 & 2) {
        float step = u->m_0c;
        if (!sub_031bff0(static_cast<uint8_t*>(m_178) + 0x10) || !m_08) step = -step;
        float value = step + m_198.m[4];
        m_198.m[4] = value > 1 ? 1 : value < 0 ? 0 : value;
        if (sub_03203c0(GetDataSource(), m_16c) >= 0) LookupPointer(0x8ad2cfce);
    }
}

Unk_Layout376* sub_0366930(Control* c);

// @func 0x003667c0
void Unk_14af108::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    auto* layout = sub_0366930(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    if (m_a8 & 2)
    {
        Unk_MenuSize shift(50, 0);
        sub_0302c10(layout, &shift);
    }
    sub_0302950(layout, win, ctx);
    if (win)
    {
        sub_0bac140(win);
        return;
    }
    auto* item = static_cast<Unk_HudDrawItem*>(g_181db90.m_arena.Allocate(0x18, 0x10));
    RECON_ASSERTF(item, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h",
                  "PushItem", 0xcc, "HudDrawQueue is out of space");
    *static_cast<Unk_HudListNode*>(item) = {nullptr, nullptr};
    item->m_type = 0x3045;
    auto* last = g_181db90.m_list.m_prev;
    item->m_next = last->m_next;
    item->m_prev = last;
    last->m_next->m_prev = item;
    item->m_prev->m_next = item;
}

static inline bool ControlCenterMark()
{
    auto* p = reinterpret_cast<const uint8_t*>(&g_1622210);
    uint32_t flags, mode, state;
    __builtin_memcpy(&flags, p + 0x40, sizeof(flags));
    __builtin_memcpy(&mode, p + 0xa8, sizeof(mode));
    __builtin_memcpy(&state, p + 0xac, sizeof(state));
    return (flags & 1) && (mode | 1) == 3 && state != 3;
}

static inline float ControlMarkAngle(Control* child)
{
    auto* source = child->GetDataSource();
    return float(sub_031e3f0(source, source->vf_000())) * 31.4159279f / 360.0f;
}

static inline float ControlDamp(float current, float target, float& velocity, float speed, float dt)
{
    float x = dt * speed;
    float decay = 1.0f / (1.0f + x + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    float delta = current - target;
    float step = dt * (velocity + delta * speed);
    velocity = (velocity - speed * step) * decay;
    return target + (delta + step) * decay;
}

// @func 0x0036e500
Unk_14ae660::Unk_14ae660(uint32_t id, Unk_MenuDataSource* source, int flags)
    : Control(id, source, flags)
{
    m_ac = 0.125f;
    m_b0 = 20;
    m_b4 = 40;
    uint32_t stamp = g_156a480->field_130 - 37;
    m_128 = 0;
    bool center = ControlCenterMark();
    for (int i = 0; i < 4; ++i)
    {
        m_b8[i] = stamp;
        m_c8[i] = 0;
        m_d8[i] = 0;
        bool visible = center;
        if (i)
        {
            auto* child = static_cast<Control*>(sub_036e790(this, i));
            visible = child && child->vf_58();
            if (child)
            {
                bool active = child->m_08;
                m_c8[i] = ControlMarkAngle(child);
                m_d8[i] = active ? 1.0f : 0.0f;
            }
        }
        if (visible)
            m_128 |= 1u << i;
        m_e8[i] = m_c8[i];
        m_f8[i] = m_d8[i];
        m_108[i] = 0;
        m_118[i] = 0;
    }
}

// @func 0x0036e7d0
void Unk_14ae660::vf_30(void* p)
{
    auto* input = static_cast<Unk_0339520*>(p);
    uint32_t oldMask = m_128;
    m_128 = 0;
    bool center = ControlCenterMark();
    const float turn = 6.28318548f;
    for (int i = 0; i < 4; ++i)
    {
        m_d8[i] = 0;
        bool visible = center;
        if (i == 0)
            m_c8[i] = 0;
        else
        {
            auto* child = static_cast<Control*>(sub_036e790(this, i));
            visible = child && child->vf_58();
            if (visible)
            {
                bool active = child->m_08;
                m_c8[i] = ControlMarkAngle(child);
                m_d8[i] = active ? 1.0f : 0.0f;
            }
        }
        uint32_t bit = 1u << i;
        if (visible)
            m_128 |= bit;
        m_e8[i] = ControlDamp(m_e8[i] / turn, m_c8[i] / turn, m_108[i], m_b0, input->m_0c) * turn;
        m_f8[i] = ControlDamp(m_f8[i], m_d8[i], m_118[i], m_b4, input->m_0c);
        if ((oldMask ^ m_128) & bit)
        {
            m_b8[i] = g_156a480->field_130;
            if (m_128 & bit)
            {
                m_e8[i] = m_c8[i];
                m_f8[i] = m_d8[i];
                m_108[i] = 0;
                m_118[i] = 0;
            }
        }
    }
}

// @func 0x0036ebb0
void Unk_14ae660::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto* settings = m_80;
    if (!settings)
        return;
    float x = m_90[0], y = m_90[1], width = m_90[2];
    if (!Control::vf_78())
        return;
    float side = float(settings->m_64);
    float rect[] = {width + x - (float(settings->m_62) + side), y, side, side};
    Unk_MenuColorXform background(ctx->m_xform);
    Unk_031cd10Params base, mark;
    TextureParams(base, sub_0af54e0(0x329182e4, 0));
    base.m_08[2] = 0;
    sub_031cd10(ctx->m_00, win, &background, &base, rect, 1, 1);
    TextureParams(mark, sub_0af54e0(0x5c5c4a00, 0));
    mark.m_08[2] = 0;
    for (int i = 0; i < 4; ++i)
    {
        float alpha = (m_128 & (1u << i)) ? 1.0f : 0.0f;
        float elapsed = float(int32_t(g_156a480->field_130 - m_b8[i])) / 300.0f;
        if (elapsed < m_ac)
        {
            float t = elapsed / m_ac;
            alpha = alpha * t + (1 - alpha) * (1 - t);
        }
        if (!(alpha > 0))
            continue;
        float level = m_f8[i];
        Unk_MenuColorXform color(ctx->m_xform);
        float gray = level + (1 - level) * 0.65f;
        float a = alpha * sub_031aab0(&color).m[3];
        Unk_Vec4 rgba = _mm_setr_ps(gray, gray, gray, a);
        sub_031aac0(&color, &rgba);
        float angle = m_e8[i];
        __builtin_memcpy(&mark.m_20, &angle, sizeof(angle));
        sub_031cd10(ctx->m_00, win, &color, &mark, rect, 1, 1);
        if (i)
        {
            angle = 6.28318548f - angle;
            __builtin_memcpy(&mark.m_20, &angle, sizeof(angle));
            sub_031cd10(ctx->m_00, win, &color, &mark, rect, 1, 1);
        }
    }
}

// @func 0x0033faa0
void Unk_14ad9d0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto matrix = [ctx](float angle) {
        float c = cosf(angle), s = sinf(angle);
        float transform[] = {c,s,0,0, -s,c,0,0, 0,0,1,0, 0,0,0,1};
        __builtin_memcpy(static_cast<uint8_t*>(ctx->m_00) + 0x20, transform, sizeof(transform));
    };
    if (m_a8 & 2) matrix(0.05f);
    Unk_MenuColorXform base(ctx->m_xform);
    float origin[] = {m_90[0],m_90[1]};
    auto layout = sub_033f4b0(this, ctx, origin);
    auto c = static_cast<const Control*>(this);
    auto icon = c->GetDataSource()->vf_070(0, 0);
    if (selectorIcon(icon)) sub_031cd10(ctx->m_00, win, &base, &icon, &layout.m_60, 1, 1);
    Unk_MenuColorXform tint;
    if (m_a8 & 5) {
        Unk_MenuColorXform layer;
        layer.m[0] = 0.75f;
        auto style = selectorCombine(base, layer);
        sub_031ac90(&style, m_a8 & 2 ? sub_031aa60(&tint, 0xff302010) : SetColor(tint, g_151b7f8.m_a4));
        auto hash = StringToStringId(sub_03382b0(this), true);
        if (hash != m_180) {
            m_180 = hash;
            auto size = sub_031ce40(ctx->m_00, &style, sub_03382b0(this), layout.m_10.w, true, false);
            m_184 = size.x;
            m_188 = size.y;
        }
        m_18c = layout.m_10.w;
        m_190 = layout.m_10.h;
        Unk_MenuRect r(layout.m_10.x, layout.m_10.y - m_194, layout.m_10.w - 8, layout.m_10.h);
        sub_031c850(ctx->m_00, win, &style, sub_03382b0(this), &r.x, 0, 0, 1, &layout.m_10.x, false, false, false);
        if (sub_033f480(this)) {
            Unk_031cd10Params params;
            SetParams(params, 13);
            params.m_08[2] = (uint32_t(int(65535 * layout.m_10.h / m_188)) << 16) | uint32_t(int(65535 * m_194 / m_188));
            sub_031cd10(ctx->m_00, win, &base, &params, &layout.m_20, 1, 1);
        }
    } else {
        auto style = selectorCombine(base, *SetColor(tint, g_151b7f8.m_a4));
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &style, sub_03382b0(this), &layout.m_10.x, selectorIcon(icon) ? 0 : 1, 1, 1, box, false, false, false);
    }
    if (m_a8 & 2) matrix(0);
    if (c->GetDataSource()->vf_050() == 0) {
        auto color = sub_03384d0(this, false, true);
        color.m[8] = 0;
        auto style = selectorCombine(color, base);
        auto src = c->GetDataSource();
        auto text = src->vf_058(selectorValue(c->GetDataSource()), 0);
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &style, text, &layout.m_30.x, 1, 1, 0, box, false, false, false);
    }
    if (c->GetDataSource()->vf_050() == 1) {
        Unk_MenuColorXform scale;
        scale.m[0] = 1 / 0.75f;
        auto left = selectorCombine(scale, m_b0.sub_031aec0(true));
        auto right = selectorCombine(scale, m_10c.sub_031aec0(true));
        left.m[8] = 0;
        right.m[8] = 0;
        int current = selectorValue(c->GetDataSource());
        bool last = current == c->GetDataSource()->vf_050();
        auto focus = selectorCombine(base, last ? right : left);
        vf_90(win, ctx, &focus, last ? &layout.m_50.x : &layout.m_40.x);
        for (int i = 0; i < 2; i++) {
            auto style = selectorCombine(i ? right : left, base);
            auto src = c->GetDataSource();
            int index = i ? c->GetDataSource()->vf_050() : c->GetDataSource()->vf_048();
            auto text = src->vf_058(index, 0);
            float box[4] = {};
            sub_031c850(ctx->m_00, win, &style, text, i ? &layout.m_50.x : &layout.m_40.x, 1, 1, 0, box, false, false, false);
        }
    }
}

// @func 0x0033bbd0
void Unk_14ad788::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    InitControlButtonSettings();
    auto& s = g_151b918;
    auto c = static_cast<const Control*>(this);
    Unk_MenuRect r(m_90[0], m_90[1], m_90[2], m_90[3]);
    Unk_MenuColorXform base(ctx->m_xform), tint;
    if (m_a8 & 0x400) sub_031ac90(&base, SetColor(tint, g_151b7f8.m_38));
    Unk_MenuColorXform style, scale;
    scale.m[0] = s.m_00;
    sub_031ac90(&style, &scale);
    if (m_a8 & 1) {
        float t = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(ctx) + 0x40);
        float blend = (cosf(t * 6.283185307f * s.m_04.m[0]) + 1) * 0.5f;
        style.m[4] = blend + (1 - blend) * s.m_04.m[1];
    }
    void* font = ctx->m_00;
    if (m_a8 & 0x20) {
        Unk_Vec4f rgba = {{s.m_04.m[2], s.m_04.m[3], s.m_14, s.m_18}};
        auto background = selectorCombine(base, *SetColor(tint, rgba));
        float dx = s.m_50[0], dy = s.m_50[1];
        Unk_MenuRect bounds(r.x - dx, r.y - dy, 2 * dx + r.w, 2 * dy + r.h);
        sub_031cd10(font, win, &background, &s.m_20, &bounds, 1, 1);
    }
    if (m_08) vf_90(win, ctx, &base, &r.x);
    auto active = selectorCombine(base, sub_03384d0(this, false, true));
    sub_031ac90(&style, &active);
    if (m_a8 & 0x40000000) style.m[8] = base.m[8];
    else r.w -= g_151b7f8.m_b4;
    int align = (m_a8 >> 1) & 1;
    sub_031ac90(&style, sub_031aa60(&tint, c->GetDataSource()->vf_060(0, 0)));
    auto title = sub_03382b0(this);
    auto draw = [&](const char* text, const Unk_MenuRect& box, int mode) {
        sub_031c850(font, win, &style, text, &box.x, mode, 1, 0, &box.x, m_c5, false, false);
    };
    draw(title, r, align);
    float width = 0;
    if (title && *title) {
        width = sub_031ce40(font, &style, title, r.w, m_c5, false).x;
        auto src = c->GetDataSource();
        auto icon = src->vf_070(selectorValue(c->GetDataSource()), 0x7782c9f4);
        if (selectorIcon(icon)) {
            float inset = s.m_50[5];
            Unk_MenuRect box(r.x + r.w - s.m_50[3] + inset, r.y + inset, s.m_50[4] - 2*inset, r.h - 2*inset);
            sub_031cd10(font, win, &base, &icon, &box, 2, 1);
        }
        src = c->GetDataSource();
        icon = src->vf_070(selectorValue(c->GetDataSource()), 0x3ba253e5);
        if (selectorIcon(icon)) {
            Unk_MenuRect box(r.x + (width + style.m[8]), r.y, 24, r.h);
            sub_031cd10(font, win, &base, &icon, &box, 2, 1);
        }
        width += 24;
    }
    auto src = c->GetDataSource();
    auto text = src->vf_058(selectorValue(c->GetDataSource()), 0);
    if (text && *text) {
        if (!(m_a8 & 0x800) && width < r.w * s.m_50[6]) width = r.w * s.m_50[6];
        Unk_MenuRect box(r.x + width, r.y, r.w - width, r.h);
        if (m_a8 & 0x80) {
            box.w -= r.h + s.m_50[7];
            auto icon = c->GetDataSource()->vf_070(0, 0xdaf73b88);
            if (selectorIcon(icon)) {
                Unk_MenuRect square(box.x + box.w, box.y, box.h, box.h);
                sub_031cd10(font, win, &style, &icon, &square, 1, 1);
            }
        }
        draw(text, box, (m_a8 & 0x880) ? 0 : 2);
    }
    src = c->GetDataSource();
    auto suffix = src->vf_058(selectorValue(c->GetDataSource()), 1);
    if (suffix && *suffix) {
        if (m_b8) {
            auto label = sub_03382b0(this);
            auto anim = selectorCombine(m_b8->sub_031aec0(true), ctx->m_xform);
            sub_0338b40(this, win, ctx, &style, label, &r.x, align, 1, &anim, suffix);
        } else draw(suffix, r, 2);
    }
}

// The extended draw context carries the viewport immediately after the transform.
// [V 0x353785] This view only applies to controls receiving the full context.
static const Unk_MenuRect& ListViewport(const Unk_MenuDrawCtx* ctx)
{
    return *reinterpret_cast<const Unk_MenuRect*>(ctx + 1);
}

// @func 0x00353760
void Unk_14adf30::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const auto& viewport = ListViewport(ctx);
    Unk_MenuRect r(viewport);
    Unk_MenuColorXform base(ctx->m_xform);
    base.m[8] = 0;
    sub_031c120(ctx->m_00, win, &viewport, sub_031aa10(&ctx->m_xform) & 0xff000000);

    float t = m_180.m[1];
    float distance = __builtin_fabsf((t < 0.5f ? 0.0f : 1.0f) - t) * 4;
    float opacity = 1.0f - (distance < 1 ? distance : 1);
    int index = ListIndex(GetDataSource());
    int direction;
    __builtin_memcpy(&direction, m_180.m + 2, sizeof(direction));
    if (direction && m_180.m[1] < 0.5f)
        index = ClampedListIndex(this, m_168);

    Unk_MenuColorXform image(base), fade;
    image.m[0] = 1;
    fade.m[4] = opacity;
    sub_031ac90(&image, &fade);
    Unk_031cd10Params params{18, 0, {}, 0, -1, 0, -1, 1};
    sub_031cd10(ctx->m_00, win, &image, &params, &viewport, 1, 1);

    Unk_MenuColorXform caption(base), tint, visibility, offset;
    sub_031ac90(&caption, sub_031aa60(&tint, 0xffffffd0));
    visibility.m[4] = m_190;
    sub_031ac90(&caption, &visibility);
    r.y += r.h - 120;
    r.h = 60;
    offset.m[5] = 3;
    auto style = selectorCombine(caption, offset);
    auto title = selectorCombine(style, fade);
    float empty[4]{};
    void* font = ctx->m_00;
    auto* label = GetDataSource()->vf_058(index, 0);
    sub_031c850(font, win, &title, label, &r.x, 1, 1, 0, empty, false, false, false);

    Unk_MenuColorXform small;
    small.m[0] = 0.7f;
    auto subtitle = selectorCombine(style, small);
    font = ctx->m_00;
    label = GetDataSource()->vf_058(index, 2);
    Unk_MenuRect lower(r.x, r.y - 15, r.w, r.h + 30);
    float empty2[4]{};
    sub_031c850(font, win, &subtitle, label, &lower.x, 1, 2, 0, empty2, false, false, false);

    Unk_MenuRect arrows(r.x + 100, r.y, r.w - 200, r.h);
    caption.m[8] = 0;
    offset.m[4] = 0.75f;
    sub_031ac90(&caption, &offset);
    Unk_031cd10Params arrow{19, 0, {0, 0, -1, 0}, 0, -1, 0, -1, 1};
    if (Unk_14ad830::vf_98())
        sub_031cd10(ctx->m_00, win, &caption, &arrow, &arrows, 0, 1);
    if (Unk_14ad830::vf_a0()) {
        arrow.m_08[2] = 1;
        sub_031cd10(ctx->m_00, win, &caption, &arrow, &arrows, 2, 1);
    }
}

// @func 0x0034c160
void Unk_14addb8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    InitControlDropdownSettings();
    auto* text = GetDataSource()->vf_040();
    if (!text || !*text)
        return;

    auto& s = g_151bf88;
    auto& settings = g_151b7f8;
    Unk_MenuRect label(m_90[0], m_90[1], m_90[2], m_90[3]);
    if (m_80 && m_80->m_62)
        label.w = m_80->m_62;
    float x = label.x + label.w + 2 * s.m_50;
    float width = m_80 && m_80->m_3c ? float(m_80->m_3c) : m_90[2];
    Unk_MenuColorXform base(ctx->m_xform);
    if (m_08) {
        // The first settings/timer sample precedes interpolation in the original.
        sub_0338840();
        Unk_Vec4f rgba;
        float t = UnitClamp(m_c4);
        for (int i = 0; i < 4; ++i)
            rgba.m[i] = s.m_00.m[i] + (s.m_10.m[i] - s.m_00.m[i]) * t;
        rgba.m[3] *= sub_0338840();
        if (settings.m_e8) {
            auto draw = [&](const Unk_Vec4f& color, const Unk_031cd10Params& params) {
                Unk_MenuColorXform tint;
                auto style = selectorCombine(base, *SetColor(tint, color));
                Unk_MenuRect box(m_90[0] - s.m_50, m_90[1], m_90[2] + 2 * s.m_50, m_90[3]);
                sub_031cd10(ctx->m_00, win, &style, &params, &box, 1, 1);
            };
            draw(rgba, s.m_20);
            Unk_031cd10Params frame;
            SetParams(frame, 0x21);
            draw(settings.m_ec, frame);
        }
        label.w -= settings.m_b4;
    }
    auto style = selectorCombine(ctx->m_xform, sub_03384d0(this, false, true));
    Unk_MenuColorXform scale;
    scale.m[0] = s.m_54;
    sub_031ac90(&style, &scale);
    sub_031c850(ctx->m_00, win, &style, text, &label.x, 0, 1, 0, &label.x, false, false, false);

    if (!sub_031e3c0(GetDataSource()) || m_c4 == 0)
        return;
    auto* list = m_b0;
    float left = x + s.m_58.m[0];
    float top = label.y + s.m_58.m[1];
    list->m_0c = width;
    auto size = list->vf_48(ctx);
    float bounds[] = {left, top, size.x, size.y};
    list->vf_40(bounds);
    auto* rect = m_b0->m_90;
    float dx = s.m_58.m[2], dy = s.m_58.m[3];
    Unk_MenuRect box(rect[0] - dx, rect[1] - dy, rect[2] + dx * 2, rect[3] + dy * 2);
    auto rgba = s.m_10;
    rgba.m[3] *= m_c4;
    void* temp[2];
    sub_03266f0(temp, ctx->m_00);
    if (settings.m_e8) {
        Unk_MenuColorXform color;
        auto fill = selectorCombine(base, *SetColor(color, rgba));
        sub_031cd10(ctx->m_00, win, &fill, &s.m_68, &box, 1, 1);
    }
    Unk_MenuColorXform fade;
    fade.m[4] = m_c4;
    struct DropdownContext : Unk_MenuDrawCtx { uint8_t tail[0x1c]; };
    auto child = *static_cast<const DropdownContext*>(ctx);
    sub_031ac90(&child.m_xform, &fade);
    m_b0->Draw(win, &child);
}

// @func 0x00355f10
Unk_MenuSize Unk_14ae928::vf_48(const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    int columns = c->GetDataSource()->vf_130();
    int rows = (c->GetDataSource()->vf_050() + columns) / columns;
    int limit = m_80->m_18;
    int visible = rows < limit ? rows : limit;
    float width = float(m_80->m_62);
    if (!m_80->m_62)
    {
        width = 16;
        for (int i = 0; i < columns; ++i)
            width += c->GetDataSource()->vf_100(0, i).m_14;
        if (rows > limit)
            width += 16;
    }
    float multiplier = m_a8 & 1 ? 1.0f : 2.0f;
    float header = sub_0355df0(c, ctx) * multiplier;
    float height = sub_0355e90(c, ctx, 0) * float(visible) + header;
    return Unk_MenuSize(width, height + float(m_80->m_66) + 16);
}

// @func 0x00357cd0
void Unk_14ae928::vf_30(void* p)
{
    Control::vf_30(p);
    auto* input = static_cast<Unk_0339520*>(p);
    int last = GetDataSource()->vf_050();
    auto* source = GetDataSource();
    int old = sub_031e3f0(source, source->vf_000());
    int columns = GetDataSource()->vf_130();
    int lastRow = last / columns;
    int next = old;
    switch (input->m_08)
    {
    case 1: next -= columns; break;
    case 2: next += columns; break;
    case 3: --next; break;
    case 4: ++next; break;
    }
    if (next > last && next / columns == lastRow)
        next = last;
    if (next != old && next >= 0 && next <= last)
    {
        source = GetDataSource();
        source->vf_008(sub_031e3f0(source, next));
    }
    source = GetDataSource();
    int current = sub_031e3f0(source, source->vf_000());
    if (current != old)
        sub_030f3a0(4);
    uint32_t row = uint32_t(current / columns);
    int limit = m_80->m_18;
    if (lastRow < limit)
        m_ac = 0;
    if (row < m_ac)
    {
        m_ac = row;
        m_b0 += 1;
    }
    else if (row >= m_ac + limit)
    {
        m_ac = row + 1 - limit;
        m_b0 -= 1;
    }
    m_b0 *= 0.5f;
    if (input->m_08 == 5)
        GetDataSource()->vf_098(old);
}

// @func 0x0035b9d0
void Unk_14ae1a0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto* layout = sub_035bc60(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    const uint32_t ids[] = {0xa44d93c0, 0xa08c8e77};
    for (uint32_t id : ids)
    {
        auto* node = sub_0302080(layout, id);
        if (!node)
            continue;
        void* font = ctx->m_00;
        Unk_MenuColorXform tint;
        sub_031aa60(&tint, 0x40000000);
        Unk_MenuColorXform color(ctx->m_xform);
        sub_031ac90(&color, &tint);
        Unk_031cd10Params params;
        SetParams(params, 0x1b);
        Unk_MenuRect rect(node->rect);
        sub_031cd10(font, win, &color, &params, &rect, 1, 1);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x0035bc60
Unk_Layout376* sub_035bc60(Control* c)
{
    auto* layout = reinterpret_cast<Unk_Layout376*>(sub_0338fb0());
    sub_0301350(layout, 2);
    layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    Unk_MenuColorXform color;
    sub_031aae0(&color, 0xa1bec40a, 1);
    const Control* control = c;
    if (auto* title = sub_0302dc0(layout->nodes, 0xa44d93c0, 1, 0))
    {
        auto* icon = sub_0302dc0(title, 0xb25607a0, 0, 0);
        Unk_MenuColorXform plain;
        Unk_Image376 image;
        image.params = control->GetDataSource()->vf_070(0, 0xb81e2263);
        Unk_MenuSize square(40, 40);
        sub_0303050(sub_0302e70(icon, &plain, image, 1, 1), &square);
        auto* label = sub_0302dc0(title, 0x89e96364, 0, 0);
        Unk_MenuColorXform text(color);
        Unk_MenuSize size(300, 40);
        sub_0303050(sub_0302f30(label, &text, sub_03382b0(c), 1, 1, false, true, false), &size);
        auto* spacer = sub_0302dc0(title, 0xc2c97cda, 0, 0);
        Unk_MenuColorXform blank;
        Unk_Image376 empty;
        SetParams(empty.params, 0);
        sub_0303050(sub_0302e70(spacer, &blank, empty, 1, 1), &square);
    }

    const char* description = control->GetDataSource()->vf_058(0, 0);
    if (!description || !*description)
        return layout;
    auto* detail = sub_0302dc0(layout->nodes, 0xa08c8e77, 2, 10);
    if (!detail)
        return layout;
    auto* label = sub_0302dc0(detail, 0x08a398c9, 0, 0);
    Unk_MenuColorXform scale;
    scale.m[0] = 0.75f;
    Unk_MenuColorXform style(color);
    sub_031ac90(&style, &scale);
    sub_0302f30(label, &style, description, 1, 1, true, false, false);

    Unk_Image376 image;
    image.params = control->GetDataSource()->vf_070(0, 0x0a071025);
    const char* caption = control->GetDataSource()->vf_058(1, 0);
    bool hasImage = image.params.m_00 && (image.params.m_00 != 5 || image.params.m_08[3]);
    if (!hasImage && (!caption || !*caption))
        return layout;
    auto* row = sub_0302dc0(detail, 0, 1, 0);
    if (!row)
        return layout;
    if (hasImage)
    {
        auto* icon = sub_0302dc0(row, 0x16094dd2, 0, 0);
        Unk_MenuColorXform plain;
        Unk_MenuSize size(120, 60);
        sub_0303050(sub_0302e70(icon, &plain, image, 1, 1), &size);
    }
    auto* footer = sub_0302dc0(row, 0x3e4855c7, 0, 0);
    Unk_MenuColorXform small;
    small.m[0] = 0.65f;
    Unk_MenuColorXform text(color);
    sub_031ac90(&text, &small);
    caption = control->GetDataSource()->vf_058(1, 0);
    footer = sub_0302f30(footer, &text, caption, hasImage ? 0 : 1, 1, false, false, false);
    if (!hasImage)
    {
        Unk_MenuSize size(380, 40);
        sub_0303050(footer, &size);
    }
    return layout;
}



const uint8_t* sub_03d0530(const void* list, uint32_t index);

// [I] Sorted row for the session control, 8-byte stride in 0x341560.
struct Unk_0341560Row
{
    uint32_t id;
    bool different;
    int8_t rank;
    uint8_t pad_06[2];
};

// @func 0x00341560
void Unk_14adc40::vf_30(void* p)
{
    auto u = static_cast<Unk_0339520*>(p);
    auto list = g_15c3b60 + (sub_0314600(g_158d680) ? 0x3f78 : 0x68);
    auto& count = selectorAt<int8_t>(this, 0xad);
    auto rows = &selectorAt<Unk_0341560Row>(this, 0xb0);
    count = 0;
    __builtin_memset(rows, 0, 0x40);
    auto me = sub_03d0530(list, g_1590210);
    uint32_t total = selectorAt<uint32_t>(list, 0);
    if (total) {
        uint8_t team = me[7];
        for (uint32_t i = 0; i < total; ++i) {
            auto member = list + 0x5e8 + 0xd4*i;
            if (member[9]) continue;
            rows[count].id = selectorAt<uint32_t>(member, 0);
            rows[count].different = team != member[7];
            rows[count].rank = list[0xc88 + i*0x24c];
            ++count;
        }
    }
    if (uint32_t(count) >= 2) {
        ScopedTempAllocator allocator("", 0, "");
        auto temp = new int8_t[count * 8];
        sub_0370a90(reinterpret_cast<int8_t*>(rows), count, sub_0341850, temp, count * 8);
    }
    if (!m_f0 && !m_f1 && !m_f2 && m_08 && !sub_0314600(g_158d680)) {
        switch (u->m_08) {
        case 1:
            if (--m_ac < 0) m_ac = selectorAt<uint32_t>(list, 0) - 1;
            break;
        case 2:
            if (uint32_t(++m_ac) >= selectorAt<uint32_t>(list, 0)) m_ac = 0;
            break;
        case 5: {
            auto tracker = sub_03f1850(g_15d5d40, rows[m_ac].id);
            if (!tracker || !tracker->vf_20(false) || tracker->vf_18()) break;
            auto connection = g_1524840->vf_48(tracker->vf_08());
            if (connection) {
                auto voice = connection->vf_60();
                voice->sub_09a3bb0(!connection->vf_60()->sub_09a3bf0());
            }
            break;
        }
        case 8:
            g_151dc30.sub_09a1a80(g_151dc30.sub_09a1880(&g_151c030), &g_151c030);
            break;
        }
    }
    m_anim.sub_031ad30(u->m_0c);
    if (m_pDataSource) m_pDataSource->vf_028();
}

// @func 0x00370a90
void sub_0370a90(int8_t* data, int count, int (*compare)(const int8_t*, const int8_t*), int8_t* temp, int bytes)
{
    // [N] QuickSort, corelib/util/bigsort.h. This instantiation moves eight-byte records.
    // The supplied bound is compared against a stack index, not a byte offset.
    struct Entry { int8_t value[8]; };
    auto* entries = reinterpret_cast<Entry*>(data);
    auto* stack = reinterpret_cast<int32_t*>(temp);
    auto swap = [](Entry& a, Entry& b) {
        Entry old = a;
        a = b;
        b = old;
    };
    int low = 0, high = count - 1, top = 0;
    for (;;)
    {
        if (high - low < 7)
        {
            for (int i = low + 1; i <= high; ++i)
            {
                Entry item = entries[i];
                int j = i - 1;
                while (j >= 0 && compare(entries[j].value, item.value) > 0)
                {
                    entries[j + 1] = entries[j];
                    --j;
                }
                entries[j + 1] = item;
            }
            if (!top)
                return;
            high = stack[top--];
            low = stack[top--];
            continue;
        }

        swap(entries[(low + high) >> 1], entries[low + 1]);
        if (compare(entries[low].value, entries[high].value) > 0)
            swap(entries[low], entries[high]);
        if (compare(entries[low + 1].value, entries[high].value) > 0)
            swap(entries[low + 1], entries[high]);
        if (compare(entries[low].value, entries[low + 1].value) > 0)
            swap(entries[low], entries[low + 1]);

        int i = low + 1, j = high;
        Entry pivot = entries[i];
        for (;;)
        {
            do { ++i; } while (i <= j && compare(entries[i].value, pivot.value) < 0);
            do { --j; } while (j >= i && compare(entries[j].value, pivot.value) > 0);
            if (j < i)
                break;
            swap(entries[i], entries[j]);
        }
        entries[low + 1] = entries[j];
        entries[j] = pivot;

        top += 2;
        RECON_ASSERT(top <= bytes, "jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h", "QuickSort", 0x4f);
        if (high - i + 1 >= j - low)
        {
            stack[top] = high;
            stack[top - 1] = i;
            high = j - 1;
        }
        else
        {
            stack[top] = j - 1;
            stack[top - 1] = low;
            low = i;
        }
    }
}

bool sub_0033ca0(uint32_t* p);

static void selectorSweep(Unk_HudQuadState& state, const Unk_MenuRect& r, float time)
{
    sub_0afa3f0(&state, r.x, r.y, r.w, r.h);
    float t = fmodf(time, 2);
    auto texture = sub_0af54e0(0x9f207901, 0);
    float x = r.x + ((t + t) - 1) * r.w;
    for (int i = 0; i != 2; ++i, x += 20) {
        Unk_HudVertex a, b, c, d;
        auto vertex = [](Unk_HudVertex& v, float x, float y, float u, float t) {
            v.m_pos[0] = x;
            v.m_pos[1] = y;
            v.m_pos[2] = 0;
            v.m_uv = {u, t};
            v.m_color0 = Unk_Vec4(_mm_set1_ps(1));
        };
        vertex(a, x, r.y, 1-i, 1-i);
        vertex(b, x+20, r.y, 1-i, i);
        vertex(c, x, r.y + r.h, i, i);
        vertex(d, x-20, r.y + r.h, i, 1-i);
        Unk_HudQuad quad;
        sub_0af7f30(&quad, &a, &b, &c, &d);
        sub_0af9630(&state, texture, &quad);
    }
    g_181e640 = false;
}

// @func 0x003395e0
void Unk_14ae708::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_HudQuadState state;
    state.m_batch = win;
    __builtin_memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    InitControlSettings();
    auto settings = m_80;
    bool fixed = settings && settings->m_62 > 0 && settings->m_64 > 0;
    const char* text = nullptr;
    if (!(m_a8 & 0x2000) && (!(m_a8 & 0x4000) || !sub_0033ca0(g_1518510))) text = sub_03382b0(this);
    if (!fixed && (!text || !*text)) return;
    auto c = static_cast<const Control*>(this);
    auto style = selectorCombine(sub_033ae60(c), ctx->m_xform);
    Unk_MenuColorXform alpha;
    alpha.m[4] = m_ac;
    sub_031ac90(&style, &alpha);
    bool triple = c->GetDataSource()->vf_078(0, 0xcd0d25f7);
    Unk_MenuRect r(m_90[0], m_90[1], m_90[2], m_90[3]);
    Unk_MenuColorXform tint;
    int alignX = 0, alignY = 1;
    if (triple || selectorIcon(c->GetDataSource()->vf_070(0, 0x1d63916f))) {
        Unk_MenuColorXform icons(ctx->m_xform);
        float opacity = triple ? style.m[4] : icons.m[4];
        if (!triple) {
            sub_031ac90(&icons, sub_031aa60(&tint, c->GetDataSource()->vf_060(0, 3)));
            icons.m[4] = opacity;
        }
        for (int i = 0; i < (triple ? 3 : 1); ++i) {
            auto icon = c->GetDataSource()->vf_070(i, 0x1d63916f);
            auto size = sub_031cf30(ctx->m_00, &icons, &icon);
            icon = c->GetDataSource()->vf_070(i, 0x1d63916f);
            sub_031cd10(ctx->m_00, win, &icons, &icon, &r, 0, 1);
            r.x += size.x;
            r.w -= size.x;
        }
        auto color = c->GetDataSource()->vf_060(0, 0);
        sub_031ac90(&style, triple ? sub_031aae0(&tint, color, 1) : sub_031aa60(&tint, color));
        style.m[4] = opacity;
        sub_031ac90(&style, SetColor(tint, g_151b7f8.m_a4));
    } else {
        r.h -= 1;
        alignX = !(m_a8 & 0x200);
        alignY = !(m_a8 & 0x400);
        auto draw = [&](int kind, uint32_t color, const Unk_MenuRect& rect, bool flip) {
            Unk_MenuColorXform layer;
            auto shade = selectorCombine(ctx->m_xform, *sub_031aa60(&layer, color));
            Unk_031cd10Params params;
            SetParams(params, kind);
            if (flip) params.m_08[2] = 0x2000000;
            sub_031cd10(ctx->m_00, win, &shade, &params, &rect, 1, 1);
        };
        if (m_a8 & 4) {
            auto size = sub_031ce40(ctx->m_00, &style, sub_03382b0(this), r.w, true, false);
            float h = settings && settings->m_64 > 0 ? float(settings->m_64) : size.y;
            Unk_MenuRect bounds(r.x, r.y + (r.h - h) * 0.5f, r.w, h);
            auto fg = sub_0374850(0x9d29eeee, 1);
            auto bg = sub_0374850(0xfab820e5, 1);
            auto color = c->GetDataSource()->vf_140();
            bool alt = m_a8 & 0x40;
            if (alt) bg = sub_0374850(0xcc5f9f30, 1);
            else if (color & 0xffffff) {
                for (int i = 0; i < 3; ++i) {
                    fg.m[i] = ((color >> (8*i)) & 255) * (1.0f / 255);
                    bg.m[i] = fg.m[i] * 0.5f;
                }
                fg.m[3] = 1;
                bg.m[3] = 0.75f;
            }
            uint32_t packed = 0;
            for (int i = 0; i < 4; ++i) packed |= uint32_t(UnitClamp(bg.m[i])*255) << (8*i);
            draw(alt ? 31 : 25, packed, bounds, !alt);
            if (!(m_a8 & 2)) {
                Unk_MenuColorXform dim;
                dim.m[4] = 0.75f;
                sub_031ac90(&style, &dim);
                Unk_Vec4 v(_mm_loadu_ps(fg.m));
                sub_031ac90(&style, sub_031aac0(&tint, &v));
            }
            style.m[5] = 3;
        } else if (m_a8 & 0x20) {
            Unk_MenuRect bounds(r.x, r.y, r.w, 40);
            int index = selectorValue(c->GetDataSource());
            Unk_MenuColorXform layer(style);
            Unk_031cd10Params params;
            if (index) {
                SetParams(params, 45);
                params.m_08[2] = index * 100;
            } else {
                SetColor(tint, g_151b7f8.m_18);
                tint.m[0] = 0.4f;
                tint.m[4] = 1;
                sub_031ac90(&layer, &tint);
                SetParams(params, 20);
            }
            sub_031cd10(ctx->m_00, win, &layer, &params, &bounds, 1, 1);
            alignY = 2;
        } else if (m_a8 & 0x100) {
            auto accent = c->GetDataSource()->vf_140();
            draw(30, c->GetDataSource()->vf_060(0, 2), r, false);
            Unk_MenuRect section(r.x, r.y, r.w, r.h * 0.6f);
            draw(48, accent, section, false);
            section.y += r.h - section.h;
            draw(48, accent, section, true);
            selectorSweep(state, r, *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(ctx) + 0x40));
        } else if (!(m_a8 & 0x80)) {
            Unk_MenuRect bounds(r.x - 4, r.y, r.w + 8, r.h);
            draw(m_a8 & 0x1000 ? 27 : 30, 0x50000000, bounds, false);
        }
        auto color = c->GetDataSource()->vf_060(0, 0);
        sub_031ac90(&style, sub_031aa60(&tint, m_a8 & 0x800 ? 0xffa01000 : color));
        if (m_id == 0x1aa3ed9c || m_id == 0x09a1d591) {
            Unk_MenuColorXform opacity;
            opacity.m[4] = style.m[4];
            SetColor(style, m_id == 0x1aa3ed9c ? g_151b7f8.m_48 : g_151b7f8.m_18);
            sub_031ac90(&style, &opacity);
        }
    }
    float box[4] = {};
    sub_031c850(ctx->m_00, win, &style, text, &r.x, alignX, alignY, 1, box, false, false, false);
}

// @func 0x003581e0
void Unk_14ae9d0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    auto* index = c->GetDataSource();
    auto params = source->vf_070(sub_031e3f0(index, index->vf_000()), 0);
    if (!params.m_00 || (params.m_00 == 5 && !params.m_08[3]))
        return;
    Unk_MenuColorXform color(ctx->m_xform);
    if (m_a8 & 1)
    {
        Unk_MenuColorXform scale;
        scale.m[0] = 1.11111116f;
        sub_031ac90(&color, &scale);
    }
    if (m_a8 & 2)
    {
        auto size = sub_031cf30(ctx->m_00, &color, &params);
        float width = ControlWidth(this);
        if (width > size.x)
        {
            Unk_MenuColorXform scale;
            scale.m[0] = width / size.x;
            sub_031ac90(&color, &scale);
        }
    }
    float cx = 0.5f * m_90[2] + m_90[0];
    float cy = 0.5f * m_90[3] + m_90[1];
    __m128 weight = _mm_mul_ps(_mm_set1_ps(g_151b7b4), UnkV_RecipNR(_mm_set1_ps(1.0f)));
    weight = _mm_min_ps(_mm_max_ps(weight, _mm_setzero_ps()), _mm_set1_ps(1.0f));
    float t = _mm_cvtss_f32(weight);
    cx = (cx - 640) * t + 640;
    cy = (cy - 360) * t + 360;
    float a = UnitClamp(g_151b7b4), b = UnitClamp(g_151b7b0);
    float factor = (a + (1 - a) * 2) * (b + (1 - b) * 5);
    factor *= c->GetDataSource()->vf_0e0();
    float w = m_90[2] * factor, h = m_90[3] * factor;
    float rect[] = {cx - w * 0.5f, cy - h * 0.5f, w, h};
    Unk_MenuColorXform x;
    x.m[8] = c->GetDataSource()->vf_0d0();
    sub_031ac90(&color, &x);
    Unk_MenuColorXform y;
    y.m[9] = c->GetDataSource()->vf_0d8();
    sub_031ac90(&color, &y);
    if (c->GetDataSource()->vf_0e8())
        color.m[4] = 1;
    else if (c->GetDataSource()->vf_0f0())
        color.m[4] = 0;
    Unk_MenuColorXform scale;
    scale.m[0] = factor;
    Unk_MenuColorXform output(color);
    sub_031ac90(&output, &scale);
    sub_031cd10(ctx->m_00, win, &output, &params, rect, 1, 1);
}

// @func 0x0035abb0
void Unk_14ae0d0::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const char* title = sub_03382b0(this);
    if (!title || !*title)
        return;
    const Control* c = this;
    auto* source = c->GetDataSource();
    int first = sub_031e3f0(source, source->vf_000());
    source = c->GetDataSource();
    int second = sub_031e3f0(source, source->vf_000());
    auto* layout = sub_035afe0(this);
    Unk_MenuSize origin(m_90[0], m_90[1]);
    Unk_MenuSize available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    for (int i = 0; i < 2; ++i)
    {
        auto rect = sub_0302d70(layout, i ? 0xd65fd1d2 : 0xa6c0aaa8)->rect;
        if ((i ? second : first) != i)
            continue;
        rect.x += 50;
        rect.y += 40;
        rect.w -= 80;
        rect.h -= 80;
        void* font = ctx->m_00;
        Unk_MenuColorXform tint;
        tint.m[4] = (i ? m_10c : m_b0).sub_031aec0(true).m[4] * 0.5f;
        Unk_MenuColorXform color(ctx->m_xform);
        sub_031ac90(&color, &tint);
        Unk_031cd10Params params;
        SetParams(params, 0x34);
        params.m_08[3] = g_151b7f8.m_d4[0];
        params.m_18 = g_151b7f8.m_d4[1];
        params.m_1c = g_151b7f8.m_d4[2];
        sub_031cd10(font, win, &color, &params, &rect, 1, 1);
    }
    sub_0302950(layout, win, ctx);
}

// @func 0x00360950
void Unk_14aec70::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    int value = sub_031e3f0(source, source->vf_000());
    if (!source->vf_078(value, 0xa1443de7))
    {
        sub_03730f0(g_15965c0, 0);
        return;
    }
    sub_03730f0(g_15965c0, 0.9f);
    InitControlSettings();
    auto params = c->GetDataSource()->vf_070(value, 0);
    const char* text = source->vf_058(value, 4);
    Unk_MenuColorXform color(ctx->m_xform);
    float width = text ? sub_031ce40(ctx->m_00, &color, text, 0, false, false).x : 0;
    bool hasIcon = params.m_00 && (params.m_00 != 5 || params.m_08[3]);
    float side = hasIcon ? m_90[3] : 0;
    Unk_MenuColorXform tint;
    sub_031ac90(&color, SetColor(tint, g_151b7f8.m_a4));
    float x = side + (m_90[0] + 0.5f * m_90[2] - 0.5f * (width + side));
    float label[] = {x, m_90[1], width + 50, m_90[3]};
    float icon[] = {x - side, m_90[1], side, m_90[3]};
    if (hasIcon)
        sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, icon, 1, 1);
    if (text)
    {
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &color, text, label, 0, 1, 1, box, false, false, false);
    }
}

// @func 0x00360d90
void Unk_14aed18::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    auto* index = c->GetDataSource();
    auto params = source->vf_070(sub_031e3f0(index, index->vf_000()), 0);
    if (!params.m_00 || (params.m_00 == 5 && !params.m_08[3]))
        return;
    Unk_MenuRect rect(m_90[0], m_90[1], m_90[2], m_90[3]);
    Unk_MenuColorXform color(ctx->m_xform);
    index = c->GetDataSource();
    int value = sub_031e3f0(index, index->vf_000());
    int first = c->GetDataSource()->vf_048();
    c->GetDataSource()->vf_050();
    if (value != first)
    {
        Unk_MenuRect left(0.5f * rect.w + rect.x - 350, 0.5f * rect.h + rect.y - 50, 100, 100);
        Unk_031cd10Params arrow;
        SetParams(arrow, 8);
        arrow.m_08[2] = -1;
        sub_031cd10(ctx->m_00, win, &color, &arrow, &left, 0, 1);
    }
    Unk_MenuRect right(0.5f * rect.w + rect.x + 250, 0.5f * rect.h + rect.y - 50, 100, 100);
    Unk_031cd10Params arrow;
    SetParams(arrow, 8);
    arrow.m_08[2] = 1;
    sub_031cd10(ctx->m_00, win, &color, &arrow, &right, 2, 1);
    Unk_MenuColorXform scale;
    scale.m[0] = 1;
    sub_031ac90(&color, &scale);
    sub_031cd10(ctx->m_00, win, &color, &params, &rect, 1, 1);
}



template<class T>
static inline const T& scoreField(const uint8_t* base, int offset)
{
    return *reinterpret_cast<const T*>(base + offset);
}

static inline void scoreColor(float* rgba, uint32_t color)
{
    for (int i = 0; i < 4; ++i) rgba[i] = ((color >> (i*8)) & 255) * (1.0f / 255);
}

void sub_03419b0(Unk_14adc40* c, Unk_WindowContext* win, const uint8_t* panel, int side, uint8_t* list,
                 const Unk_MenuDrawCtx* ctx, Unk_HudVec2 pos, float alpha, Unk_NetTeamInfo info, bool combined);

// @func 0x00344380
void Unk_14adc40::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    auto layout = static_cast<const uint8_t*>(LookupPointer(0x77ee1b79));
    if (!layout) return;
    float saved = g_1526220;
    if (sub_0314600(g_158d680)) g_1526220 = sub_031aab0(&ctx->m_xform).m[3];
    float alpha = ctx->m_xform.m[4], dx = ctx->m_xform.m[8];
    auto list = g_15c3b60 + (sub_0314600(g_158d680) ? 0x3f78 : 0x68);
    int own = sub_03d0530(list, g_1590210)[7];
    auto pos = scoreField<Unk_HudVec2>(layout, sub_0314600(g_158d680) ? 8 : 0);
    pos.x += dx;
    sub_03fc230(g_15d5d40, list[4]);
    GetTeamInfo(g_15d5d40, own, own, true);
    auto base = vf_08();
    auto rgba = sub_031aab0(&base);
    rgba.m[3] = alpha * rgba.m[3] * g_1526220;
    Unk_Vec4 color(_mm_loadu_ps(rgba.m));
    sub_031aac0(&base, &color);
    if (!sub_0314600(g_158d680)) {
        auto divider = [&](int kind, const Unk_MenuRect& r) {
            Unk_031cd10Params params;
            SetParams(params, kind);
            sub_031cd10(ctx->m_00, win, &base, &params, &r, 1, 1);
        };
        divider(12, {100, 185, 1080, 120});
        divider(11, {500, 100, 5, 115});
        divider(11, {880, 100, 5, 115});
    }
    int other = (~own) & 1;
    auto first = GetTeamInfo(g_15d5d40, own, own, true);
    auto second = GetTeamInfo(g_15d5d40, other, own, true);
    int a = sub_0645a20(own), b = sub_0645a20(other);
    sub_063de70(win, !m_f0, {500, -150});
    bool combined = sub_03ed940(g_15d5d40) == 4;
    auto box = [&](int offset) -> const Unk_NdHudTextBox& { return scoreField<Unk_NdHudTextBox>(layout, offset); };
    if (m_f0) {
        int winner = selectorAt<int>(g_15d5d40, m_f1 ? 0x574c : 0x5750);
        if (winner == -1) {
            auto result = sub_0be50f0(&g_1a89460, m_f1 ? 0xddf679c5 : 0xde1d4f82);
            sub_0af48c0(!win, &box(0x130), &pos, alpha, result);
        } else {
            bool won = winner == own;
            auto title = box(won ? 0xd0 : 0x100);
            uint32_t key = won ? (m_f1 ? 0xf4d4472d : 0x2571c071) : (m_f1 ? 0x4216afef : 0xf6184ea3);
            scoreColor(title.m_color, (won ? first : second).m_08[1]);
            sub_0af48c0(!win, &title, &pos, alpha, sub_0be50f0(&g_1a89460, key));
        }
    } else if (!combined) {
        int duration = sub_03eddd0(g_15d5d40);
        char clock[128] = "--:--";
        if (duration > 0) {
            int elapsed;
            sub_03edb40(&elapsed, g_15d5d40);
            int seconds = duration - int(float(elapsed) / 300);
            seconds = seconds < 0 ? 0 : seconds > duration ? duration : seconds;
            sprintf(clock, "%02i:%02i", (seconds / 60) % 60, seconds % 60);
        }
        sub_0af48c0(!win, &box(0x960), &pos, alpha, clock);
    }
    if (!combined) {
        sub_0645a70(win, 0, own, a, a > b ? scoreField<float>(layout, 0xa20) : 1, pos, alpha,
                    first, box(0x990), scoreField<Tu623_TeamPanel>(layout, 0xa24));
        sub_0af48c0(!win, &box(0x9c0), &pos, alpha, ":");
        sub_0645a70(win, 1, other, b, b > a ? scoreField<float>(layout, 0xa20) : 1, pos, alpha,
                    second, box(0x9f0), scoreField<Tu623_TeamPanel>(layout, 0xb04));
    }
    sub_03419b0(this, win, layout + 0x1f0, 0, list, ctx, pos, alpha, first, combined);
    if (combined) pos.y += scoreField<float>(layout, 0x20c);
    sub_03419b0(this, win, layout + 0x590, 1, list, ctx, pos, alpha, second, combined);
    g_1526220 = saved;
    if (!sub_0314600(g_158d680) && !m_f0 && !m_f1 && !m_f2 && m_08) {
        auto button = scoreField<int>(reinterpret_cast<const uint8_t*>(ctx), 0x48) ? "|X|" : "|C|";
        auto single = sub_0be50f0(&g_1a89460, 0xffbbac12);
        auto all = sub_0be50f0(&g_1a89460, 0xd381d5d8);
        char message[128];
        snprintf(message, sizeof(message), "%s %s |S| %s", button, single, all);
        Unk_HudVec2 origin = {};
        sub_0af48c0(!win, &box(0x930), &origin, alpha, message);
    }
}

// @func 0x00361390
void Unk_14aedc0::vf_30(void* p)
{
    auto pad = []() {
        return reinterpret_cast<Unk_Joypad*>(reinterpret_cast<uint8_t*>(g_156a480) + 0x830);
    };
    if (g_15dee08[0x30])
    {
        if (!(pad()->m_buttons & 0x10))
            return;
        if (g_16f12a0)
            g_16f12a0->vf_38(0, 0, 0, -1, 0, 0, 0, 0, 0);
        if (g_16f12a8)
            g_16f12a8->vf_38(0, 0, 0, -1, 0, 0, 0, 0, 0);
        sub_030e8b0(g_158d680, 0xbb3595bc, 0, 0);
        return;
    }
    if (sub_03170c0(g_158d680) || selectorAt<uint32_t>(g_158d680, 8) - 7u < 2)
        return;
    uint64_t buttons = pad()->m_buttons;
    if (buttons & 0x10)
    {
        sub_030f3a0(0);
        sub_030e8b0(g_158d680, 0xc8d836e4, 0, 0);
    }
    else if (!(buttons & 0x4000) && (pad()->m_released & 0x1000))
    {
        sub_09ab530(reinterpret_cast<uint32_t*>(&g_16f7960));
        sub_0a44230(pad());
        HandleControlClicked(g_158d680, 0x13db43c9, 0);
        sub_030f3a0(0);
    }
}

// @func 0x00361510
void Unk_14aee68::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_MenuColorXform input(ctx->m_xform);
    int seconds = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1ea8);
    auto* config = sub_09b0ec0(g_1524a70.field_00);
    if (!(config->pad_1c9[3] & 8) || sub_006ef60(g_156aed8, 5) ||
        sub_006ef60(g_156aed8, 6) || seconds <= 0)
        return;
    float x = m_90[0], y = m_90[1], right = x + m_90[2], bottom = y + m_90[3];
    char text[256];
    sprintf(text, "%s %d:%02d:%02d", sub_0be50f0(&g_1a89460, 0x333290d1),
            seconds / 3600, seconds % 3600 / 60, seconds % 60);
    Unk_NdHudTextBox box = {x, y - 5, right - x, bottom - y, 0, 0.6f, 1, {1, 1, 1, 1},
                            true, true, true, false};
    Unk_HudVec2 offset = {};
    float alpha = g_1526220;
    g_1526220 = 1;
    sub_0af5c70(&box, &offset, 1, text);
    g_1526220 = alpha;
}

Unk_Layout376* sub_0361b90(Control* c);
Unk_Layout376* sub_03628f0(Control* c, int page);
Unk_Layout376* sub_0363930(Control* c);
Unk_Layout376* sub_0364860(Control* c, int page);

// Shared panel rotation state [V 0x3617b0, 0x3635c0].
extern int g_15963d8, g_15963e0;
extern float g_15963dc;
extern char g_15963f0[];

static inline int ControlPanelIndex()
{
    return sub_039b1c0(g_159b218) ? g_15963e0 % sub_039b1c0(g_159b218) : 0;
}

static inline float AdvanceControlPanel(int next, float dt, bool vertical)
{
    float progress = g_15963dc;
    if (progress < 1)
    {
        g_15963dc += dt * 3;
        return progress;
    }
    if (!(progress < 2))
        return 0;
    auto* timing = static_cast<const float*>(sub_0bc4d50(0xe22974f4, 0x4240ef2e, nullptr));
    float rate = 1;
    if (vertical)
    {
        if (next == 1)
        {
            float duration = timing[0];
            Unk_031cd10Params image;
            SetParams(image, 0);
            int index = ControlPanelIndex();
            rate = 1 / duration;
            sub_039c820(g_159b218, index, &image);
        }
        else if (!next)
            rate = 1 / timing[1];
    }
    else if (next >= 0 && next <= 2)
        rate = 1 / timing[2 - next];
    g_15963dc += rate * dt;
    if (g_15963dc >= 2)
    {
        g_15963d8 = next;
        g_15963dc = 0;
        if (vertical ? next != 0 : next == 0)
        {
            ++g_15963e0;
            const char* text;
            sub_0397500(g_159b218, ControlPanelIndex(), &text);
            strcpy(g_15963f0, text);
        }
    }
    return 1;
}

static inline void DrawControlPanel(Control* c, Unk_Layout376* layout, Unk_WindowContext* win,
                                    const Unk_MenuDrawCtx* ctx, const Unk_MenuSize* offset)
{
    Unk_MenuSize origin(c->m_90[0], c->m_90[1]);
    Unk_MenuSize available(c->m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    if (offset)
        sub_0302c10(layout, offset);
    sub_0302950(layout, win, ctx);
}

// @func 0x003617b0
void Unk_14aef10::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    DrawControlPanel(this, sub_0361b90(this), win, ctx, nullptr);
    int current = g_15963d8 > 1 ? 0 : g_15963d8;
    int next = current > 0 ? 0 : current + 1;
    float t = AdvanceControlPanel(next, selectorAt<float>(g_156a480, 0x138), true);
    float h = m_90[3];
    sub_0af95a0(uint32_t(m_90[0]), uint32_t(m_90[1] - 10), uint32_t(m_90[2]), uint32_t(h) - 35);
    Unk_MenuSize from(0, -(t * h)), to(0, (1 - t) * h - 10);
    DrawControlPanel(this, sub_03628f0(this, current), win, ctx, &from);
    DrawControlPanel(this, sub_03628f0(this, next), win, ctx, &to);
    g_181e640 = false;
}

// @func 0x003635c0
void Unk_14aefb8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (!Unk_NetIsNetGame())
        return;
    DrawControlPanel(this, sub_0363930(this), win, ctx, nullptr);
    int current = g_15963d8;
    float dt = selectorAt<float>(g_156a480, 0x138);
    int count = sub_0395590(g_159b218) ? 3 : 2;
    if (current >= count)
        current = 0;
    int next = current + 1 >= count ? 0 : current + 1;
    float t = AdvanceControlPanel(next, dt, false);
    float w = m_90[2];
    sub_0af95a0(uint32_t(m_90[0]) + 10, uint32_t(m_90[1]), uint32_t(w), uint32_t(m_90[3]));
    Unk_MenuSize from(10 - t * w, 0), to((1 - t) * w + 10, 0);
    DrawControlPanel(this, sub_0364860(this, current), win, ctx, &from);
    DrawControlPanel(this, sub_0364860(this, next), win, ctx, &to);
    g_181e640 = false;
}

// UNRESOLVED: tail dispatch preserves all other arguments. Uses the current base declaration.
// @func 0x00370a40
void Unk_14af6f0::vf_068()
{
    m_10->vf_068();
}

const uint8_t* sub_03d0580(const void* list, uint32_t id);
const uint8_t* sub_03d04f0(const void* list, uint32_t id);

static inline Unk_HudVec2 scoreAdd(Unk_HudVec2 a, Unk_HudVec2 b)
{
    return {a.x + b.x, a.y + b.y};
}

static void scoreQuad(Unk_HudQuadState& state, Unk_HudVec2 pos, Unk_HudVec2 size, const Unk_Vec4f& tint)
{
    auto end = scoreAdd(pos, size);
    Unk_HudVec2 uv0 = {0, 0}, uv1 = {1, 1};
    Unk_Vec4f white = {{1,1,1,1}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &pos, &end, &tint, &tint, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1);
}

// @func 0x003419b0
void sub_03419b0(Unk_14adc40* c, Unk_WindowContext* win, const uint8_t* panel, int side, uint8_t* list,
                 const Unk_MenuDrawCtx* ctx, Unk_HudVec2 pos, float alpha, Unk_NetTeamInfo info, bool combined)
{
    auto vec = [&](int offset) { return scoreField<Unk_HudVec2>(panel, offset); };
    auto scalar = [&](int offset) { return scoreField<float>(panel, offset); };
    auto box = [&](int offset) { return scoreField<Unk_NdHudTextBox>(panel, offset); };
    Unk_HudQuadState state;
    auto begin = [&](int offset) { return sub_0af9d10(&state, const_cast<uint8_t*>(panel) + offset, nullptr); };
    auto end = [&]() { sub_0af9ab0(&state, false); };
    alpha *= g_1526220;
    auto size = vec(0x18);
    if (combined) size.y *= 2;
    state.m_batch = win;
    __builtin_memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    Unk_Vec4f team;
    scoreColor(team.m, info.m_08[1]);
    if (begin(8)) {
        auto tint = team;
        tint.m[3] = 0.4f * alpha;
        scoreQuad(state, scoreAdd(scoreAdd(vec(0), pos), vec(0x20)), size, tint);
        end();
    }
    int title = side;
    auto me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (me && me->field_214 == 1) title = !side;
    if (g_159b218[0x34c]) title = !title;
    auto heading = [&](int offset, uint32_t id, bool shrink) {
        auto label = box(offset);
        if (shrink) label.m_scale *= 0.9f;
        auto at = scoreAdd(pos, vec(0));
        sub_0af48c0(!win, &label, &at, alpha, sub_0be50f0(&g_1a89460, id));
    };
    heading(0x28, title ? 0x6ec337fc : 0x6a022a4b, false);
    heading(0x58, combined ? 0xd6cfba68 : 0xf2083786, combined);
    heading(0x88, combined ? 0x9ca05319 : 0x49f5e231, combined);
    heading(0xb8, combined ? 0x715ec11b : 0x6c51a743, combined);
    heading(0x118, combined ? 0x29ea0b34 : 0xcd3394e9, false);
    heading(0xe8, combined ? 0x0dd2d724 : 0x5f0bcd65, combined);

    bool mark[8] = {}, muted[8] = {}, active[8] = {};
    int signal[8] = {};
    if (combined) pos.y += scalar(0x1c);
    auto step = vec(0x1d4);
    auto at = [&](int row, Unk_HudVec2 offset) {
        Unk_HudVec2 delta = {step.x * row, step.y * row};
        return scoreAdd(scoreAdd(scoreAdd(vec(0), pos), offset), delta);
    };
    int selected = -1, count = 0;
    auto rows = &selectorAt<Unk_0341560Row>(c, 0xb0);
    bool finish = true;
    for (int i = 0; i < selectorAt<int8_t>(c, 0xad); ++i) {
        if (rows[i].different != side) continue;
        alignas(4) uint8_t stats[0x24c], member[0xd4];
        __builtin_memcpy(stats, sub_03d0580(list, rows[i].id), sizeof(stats));
        __builtin_memcpy(member, sub_03d04f0(list, rows[i].id), sizeof(member));
        bool local = member[0xa] != 0;
        bool focus = c->m_08 ? i == c->m_ac : local;
        if (focus) selected = count;
        if (!sub_0314600(g_158d680)) {
            auto tracker = sub_03f1850(g_15d5d40, rows[i].id);
            if (tracker) {
                if (!c->m_f0) mark[count] = sub_0384e30(tracker);
                if (sub_0388c10(tracker)) muted[count] = true;
                else if (sub_0388b70(tracker)) active[count] = true;
                signal[count] = g_1524840->vf_70(tracker->vf_08());
                if (tracker->vf_18()) signal[count] = -1;
            }
        }
        auto p = at(count, vec(0x1f4));
        auto extent = vec(0x1ec);
        Unk_Vec4f tint;
        int texture;
        if (local || focus) {
            texture = local ? 0x158 : 0x148;
            p.x -= 1;
            p.y -= 1;
            extent.x += 2;
            extent.y += 2;
            scoreColor(tint.m, info.m_08[2]);
            tint.m[3] = alpha * 0.4f;
        } else {
            texture = 0x1dc;
            tint = {{0, 0, 0, alpha * scalar((count & 1) ? 0x1d0 : 0x1cc)}};
        }
        if (begin(texture)) {
            scoreQuad(state, p, extent, tint);
            end();
        }
        auto drawColumn = [&](int offset, const char* text, bool fit) {
            auto cell = box(offset);
            if (!focus) scoreColor(cell.m_color, info.m_08[1]);
            if (fit) {
                auto bounds = sub_0af5a10(&cell, text, 1);
                cell.m_scale *= UnitClamp((cell.m_w - 30) / bounds.x);
            }
            auto atCell = at(count, {0, 0});
            sub_0af48c0(!win, &cell, &atCell, alpha, text);
        };
        drawColumn(0x21c, reinterpret_cast<const char*>(member + 0x18), true);
        auto number = [&](int offset, int value) {
            char text[32];
            sprintf(text, "%d", value);
            drawColumn(offset, text, false);
        };
        number(0x24c, selectorAt<int>(stats, 4));
        number(0x27c, sub_03d06c0(stats, combined ? 0x92d1de09 : 0x5c494554));
        number(0x2ac, sub_03d06c0(stats, combined ? 0x51687988 : 0x5c8274db));
        number(0x2dc, sub_03d06c0(stats, combined ? 0x12607874 : 0x230015b3));
        number(0x30c, sub_03d06c0(stats, combined ? 0xc422be39 : 0x5c21d694));
        Unk_031cd10Params params;
        SetParams(params, 44);
        params.m_08[2] = selectorAt<uint32_t>(member, 0xc);
        auto icon = scoreAdd(scoreAdd(pos, vec(0x214)), vec(0));
        Unk_MenuRect rect(icon.x + step.x*count, icon.y + step.y*count, scalar(0x20c), scalar(0x210));
        Unk_MenuColorXform style(ctx->m_xform);
        style.m[8] = 0;
        style.m[0] = 0.2f;
        sub_031aa60(&style, 0xffffff | (uint32_t(UnitClamp(alpha)*255) << 24));
        sub_031cd10(ctx->m_00, win, &style, &params, &rect, 1, 1);
        if (!begin(0x1dc)) {
            finish = false;
            break;
        }
        ++count;
    }
    if (finish) end();

    auto focusColor = scoreField<Unk_Vec4f>(panel, 0x238);
    focusColor.m[3] *= alpha;
    auto normal = team;
    normal.m[3] *= alpha;
    if (begin(0x1dc)) {
        for (int i = 0; i < count; ++i) {
            if (!mark[i]) continue;
            Unk_Vec4f color = i == selected ? Unk_Vec4f{{0.85f, 0.85f, 0.74f, 1}} : team;
            color.m[3] *= alpha;
            scoreQuad(state, at(i, vec(0x204)), vec(0x1fc), color);
        }
        end();
    }
    auto voice = [&](int offset, bool* flags, int n) {
        if (sub_0314600(g_158d680) || !begin(offset)) return;
        for (int i = 0; i < n; ++i) {
            if (flags[i]) scoreQuad(state, at(i, vec(offset + 0x18)), vec(offset + 0x10), i == selected ? focusColor : normal);
        }
        end();
    };
    voice(0x33c, active, count);
    voice(0x35c, muted, 8);
    if (!sub_0314600(g_158d680) && begin(0x37c)) {
        auto bar = vec(0x38c);
        float spacing = bar.x + scalar(0x39c);
        for (int i = 0; i < count; ++i) {
            if (signal[i] == -1) continue;
            auto bright = i == selected ? focusColor : normal;
            bright.m[3] *= alpha;
            auto dim = bright;
            dim.m[3] *= 0.25f;
            for (int j = 0; j < 5; ++j) {
                auto p = at(i, vec(0x394));
                p.x += spacing * j;
                float inset = bar.y * ((1 - j * 0.25f) * 0.6f);
                p.y += inset;
                scoreQuad(state, p, {bar.x, bar.y - inset}, j < signal[i] ? bright : dim);
            }
        }
        end();
    }
    if (begin(0x168)) {
        normal.m[3] *= scalar(0x178);
        for (int j = 0; j < 5; ++j) {
            auto p = scoreAdd(scoreAdd(vec(0), pos), vec(0x184 + j*16));
            auto extent = vec(0x17c + j*16);
            if (combined) {
                p.y -= scalar(0x1c);
                extent.y += scalar(0x1c);
            }
            scoreQuad(state, p, extent, normal);
        }
        end();
    }
}

static Unk_MenuColorXform ListTint(const Unk_MenuColorXform& base, uint32_t packed)
{
    Unk_MenuColorXform tint;
    return selectorCombine(base, *sub_031aa60(&tint, packed));
}

static Unk_MenuColorXform ListScale(const Unk_MenuColorXform& base, float scale)
{
    Unk_MenuColorXform layer;
    layer.m[0] = scale;
    return selectorCombine(base, layer);
}

static Unk_MenuColorXform ListOpacity(const Unk_MenuColorXform& base, float opacity)
{
    Unk_MenuColorXform layer;
    layer.m[4] = opacity;
    return selectorCombine(base, layer);
}

static void ListText(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform& style,
                     const Unk_MenuRect& r, const char* text, int ax, int ay, bool option = false)
{
    float empty[4]{};
    sub_031c850(ctx->m_00, win, &style, text, &r.x, ax, ay, 0, empty, option, false, false);
}

// [V 0x349eab..0x34a290, 0x351c91..0x35203a] The column record packs
// alignment at +0/+4, colour at +0xc and special text mode at +0x10.
static void ListColumns(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                        const Unk_MenuColorXform& style, const Unk_MenuRect& row, int index)
{
    auto& s = g_151b998;
    int count = c->GetDataSource()->vf_130();
    Unk_MenuRect cell(row);
    if (c->m_a8 & 0x4000) {
        auto* label = c->GetDataSource()->vf_058(index, 0);
        if (label && *label) {
            float height = s.m_250[12];
            cell.h -= height;
            ListText(win, ctx, style, {cell.x, cell.y + cell.h, cell.w, height}, label, 0, 1);
        }
    }
    for (int i = 0; i < count; ++i) {
        auto col = c->GetDataSource()->vf_100(index, i);
        int fields[4];
        __builtin_memcpy(fields, &col, sizeof(fields));
        auto color = ListTint(style, fields[3]);
        cell.w = col.m_14;
        float dx = s.m_160[0], dy = s.m_160[1];
        Unk_MenuRect inner(cell.x + dx, cell.y + dy, cell.w - dx * 2, cell.h - dy * 2);
        auto icon = c->GetDataSource()->vf_110(index, i);
        if (icon.m_00 && (icon.m_00 != 5 || icon.m_08[3])) {
            if (sub_031cf30(ctx->m_00, &color, &icon).y != 0)
                sub_031cd10(ctx->m_00, win, &color, &icon, &cell, 1, 1);
        } else {
            auto* text = c->GetDataSource()->vf_108(index, i);
            if (col.m_00[0x10]) {
                sub_0338c40(c, win, ctx, &color, &cell.x, text, fields[0], fields[1]);
            } else {
                float width = sub_031ce40(ctx->m_00, &color, text, 0, false, false).x;
                auto fitted = ListScale(color, UnitClamp((inner.w - 15) / width));
                ListText(win, ctx, fitted, inner, text, fields[0], fields[1], index != 0);
            }
        }
        cell.x += cell.w;
    }
}

static float ListImageWidth(void* font, const Unk_MenuColorXform& style,
                            const Unk_031cd10Params& image, const Unk_MenuRect& row)
{
    auto size = sub_031cf30(font, &style, &image);
    if (size.x > row.w) {
        size.y *= row.w / size.x;
        size.x = row.w;
    }
    if (size.y > row.h)
        size.x *= row.h / size.y;
    return size.x == 0 ? 0 : size.x + 10;
}

struct MenuRowParts
{
    char label[128]{};
    const char* second;
    const char* third;
    Unk_031cd10Params rightImage, leftImage;
    uint32_t hideMeter, accent;
    Unk_MenuColorXform icons;
    Unk_MenuRect left, first, next, right;

    void Layout(Control* c, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform& style,
                const Unk_MenuRect& row, int i)
    {
        auto* name = c->GetDataSource()->vf_058(i, 0);
        if (name && !(c->m_a8 & 0x80000)) {
            strncpy(label, name, sizeof(label));
            label[127] = 0;
        }
        second = c->GetDataSource()->vf_058(i, 1);
        third = c->GetDataSource()->vf_058(i, 2);
        rightImage = c->GetDataSource()->vf_070(i, 0);
        leftImage = c->GetDataSource()->vf_070(i, 0xf5a294f3);
        hideMeter = c->GetDataSource()->vf_078(i, 0x076cd6ce);
        accent = c->GetDataSource()->vf_078(i, 0x05fc7ecf);
        if (second && !*second) second = nullptr;
        if (third && !*third) third = nullptr;
        icons = ListOpacity(style, c->GetDataSource()->vf_0f8(i));
        icons.m[0] = 1;
        float a = ListImageWidth(ctx->m_00, icons, leftImage, row);
        float b = ListImageWidth(ctx->m_00, icons, rightImage, row);
        float space = row.w - (a + b);
        bool stacked = c->m_a8 & 0x6000;
        float split = g_151b998.m_88;
        float w1 = *label ? space * (stacked || !second ? 1 : split) : 0;
        float w2 = second ? space * (stacked || !*label ? 1 : 1 - split) : 0;
        left = {row.x, row.y, a, row.h};
        first = {row.x + a, row.y, w1, row.h};
        next = {first.x + w1, row.y, w2, row.h};
        right = {next.x + w2, row.y, b, row.h};
    }

    Unk_MenuColorXform Begin(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                             const Unk_MenuColorXform& style, int i, bool option)
    {
        if (left.w)
            sub_031cd10(ctx->m_00, win, &icons, &leftImage, &left, 0, 1);
        if (!first.w)
            return style;
        auto color = ListOpacity(style, c->GetDataSource()->vf_0f8(i));
        if ((c->m_a8 & 0x6000) == 0x2000 && next.w)
            color = ListScale(color, g_151b998.m_250[14]);
        if (accent)
            SetColor(color, g_151b7f8.m_28);
        int align = (c->m_a8 & 0x6000) && second ? 0 : 1;
        sub_031c850(ctx->m_00, win, &color, label, &first.x, 0, align, 0, &first.x, option, false, false);
        return color;
    }
};

static void ClipListAxis(float& start, float& extent, float edge, float length)
{
    float excess = (start + extent) - (edge + length);
    if (excess > 0) extent -= extent < excess ? extent : excess;
    if (edge > start) {
        float d = extent < edge - start ? extent : edge - start;
        start += d;
        extent -= d;
    }
}

// @func 0x00349800
void sub_0349800(Unk_14adce8* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuColorXform* style, const Unk_MenuRect* row, int i)
{
    InitControlListSettings();
    if (c->m_a8 & 0x20000) {
        ListColumns(c, win, ctx, *style, *row, i);
        return;
    }
    auto& s = g_151b998;
    MenuRowParts p;
    p.Layout(c, ctx, *style, *row, i);
    float width = row->w * s.m_250[20];
    float height = s.m_250[21];
    Unk_MenuRect meter(row->x + row->w - width, row->y + row->h * 0.5f - height * 0.5f, width, height);
    p.Begin(c, win, ctx, *style, i, c->m_1d0);
    if (p.next.w) {
        auto color = ListOpacity(*style, c->GetDataSource()->vf_0f8(i));
        if (c->m_a8 & 0x20000000)
            color.m[8] = g_151b7f8.m_b4;
        if (c->m_a8 & 0x4000) {
            p.first.y += s.m_250[12] - s.m_250[13];
            p.first.h -= s.m_250[12];
            auto line = [&](const char* text, int align) {
                if (!text) return;
                auto small = ListScale(color, s.m_250[16]);
                Unk_MenuRect clip(p.first);
                ClipListAxis(clip.x, clip.w, row->x, row->w);
                ClipListAxis(clip.y, clip.h, row->y, row->h);
                sub_031c850(ctx->m_00, win, &small, text, &p.first.x, align, align, 0, &clip.x, false, false, false);
            };
            line(p.third, 0);
            line(p.second, 2);
        } else if (c->m_a8 & 0x2000) {
            auto small = ListScale(color, s.m_250[15]);
            ListText(win, ctx, small, p.first, p.second, 0, 2);
        } else {
            auto tinted = ListTint(color, c->GetDataSource()->vf_060(i, 1));
            sub_031c850(ctx->m_00, win, &tinted, p.second, &p.next.x, 2, 1, 0, &p.next.x, false, false, false);
        }
    }
    if (!p.hideMeter && (c->m_a8 & 0x10000)) {
        auto base = ListOpacity(*style, c->GetDataSource()->vf_0f8(i));
        Unk_MenuColorXform tint;
        Unk_Vec4f rgba;
        __builtin_memcpy(&rgba, s.m_2e0, sizeof(rgba));
        auto background = selectorCombine(base, *SetColor(tint, rgba));
        sub_031cd10(ctx->m_00, win, &background, &s.m_2b0, &meter, 1, 1);
        int amount = c->GetDataSource()->vf_078(i, 0x63f35e57);
        auto fg = ListOpacity(*style, c->GetDataSource()->vf_0f8(i));
        Unk_031cd10Params params;
        SetParams(params, s.m_2a8);
        params.m_08[2] = amount;
        float inset = s.m_2e0[4];
        meter.x += inset;
        meter.y += inset;
        meter.w -= 2 * inset;
        meter.h -= 2 * inset;
        sub_031cd10(ctx->m_00, win, &fg, &params, &meter, 1, 1);
    }
    if (p.right.w) {
        if (c->m_a8 & 0x6000)
            p.right.x -= p.next.w;
        if (c->m_a8 & 0x20000000)
            p.icons.m[8] = g_151b7f8.m_b4;
        sub_031cd10(ctx->m_00, win, &p.icons, &p.rightImage, &p.right, 2, 1);
    }
}

// @func 0x00351650
void sub_0351650(Unk_14ade60* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                 const Unk_MenuColorXform* style, const Unk_MenuRect* row, int i)
{
    InitControlListSettings();
    if (c->m_a8 & 0x20000) {
        ListColumns(c, win, ctx, *style, *row, i);
        return;
    }
    MenuRowParts p;
    p.Layout(c, ctx, *style, *row, i);
    Unk_MenuRect extra(p.right.x + p.right.w, row->y, 2 * p.first.w, row->h);
    auto color = p.Begin(c, win, ctx, *style, i, c->m_1d0);
    if (p.first.w) {
        auto* table = static_cast<const uint8_t*>(LookupPointer(0x4a3f21bb));
        RECON_ASSERT(*(const int*)table < 64, "kMaxExecutionCatagories > pCatagoryArray->m_num",
                     CONTROL_FILE, "DrawListItem", 0x13ee);
        auto available = [&]() {
            auto* entries = *(const uint8_t* const*)(table + 8);
            return sub_0406250(g_15dd3b0, 0, *(const uint32_t*)(entries + i * 32 + 24), 0);
        };
        if (!available()) {
            auto* values = static_cast<uint32_t*>(sub_03a6f50(g_15c1f80));
            values[2 + 0x79c + i] = 0;
        }
        auto* text = c->GetDataSource()->vf_058(i, 9);
        sub_031c850(ctx->m_00, win, &color, text, &extra.x, 0, 0, 0, &extra.x, c->m_1d0, false, false);
        if (!available()) {
            Unk_MenuRect badge(80, row->y, 50, 25);
            Unk_031cd10Params params;
            SetParams(params, 0x36);
            sub_031cd10(ctx->m_00, win, &p.icons, &params, &badge, 2, 1);
        }
    }

    auto* source = c->GetDataSource();
    auto* name = source->vf_058(ListIndex(c->GetDataSource()), 5);
    auto* icon = g_16e6300.sub_0994640(name);
    if (icon) {
        auto* texture = sub_0af6920(sub_0af54e0(0xf518a1aa, 0));
        Unk_HudVec2 origin{650, 50}, size{float(icon->m_width), float(icon->m_height)};
        Unk_HudVec2 start{0, 0}, end{1, 1};
        Unk_Vec4f white{{1, 1, 1, 1}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &origin, &size, &white, &white, &start, &end, &white);
        Unk_HudQuadState state{};
        state.m_batch = win;
        sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
        sub_0af9680(&state, texture, &quad, icon);
    }
}

static inline Unk_Layout376* BeginControlLayout(int kind)
{
    auto* layout = reinterpret_cast<Unk_Layout376*>(sub_0338fb0());
    sub_0301350(layout, kind);
    return layout;
}

static inline Unk_Node376* SizedControlNode(Unk_Node376* parent, uint32_t id, float width, float height)
{
    auto* node = sub_0302dc0(parent, id, 0, 0);
    Unk_MenuSize size(width, height);
    return sub_0303050(node, &size);
}

static inline void ControlImageChoice(const Control* c, Unk_Node376* row, int i, float width,
                                      float height, const Unk_MenuColorXform& style)
{
    auto* node = SizedControlNode(row, i ? 0xd65fd1d2 : 0xa6c0aaa8, width, height);
    Unk_MenuColorXform color(style);
    Unk_Image376 image;
    image.params = c->GetDataSource()->vf_070(i, 0);
    sub_0302e70(node, &color, image, 1, 1)->inset = Unk_MenuRect(0, 0, 0, 0);
}

// @func 0x0035a0d0
Unk_Layout376* sub_035a0d0(Control* c)
{
    auto* control = static_cast<Unk_14ae000*>(c);
    float widths[] = {control->m_174, control->m_178};
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = sub_03384d0(c, true, false);
    Unk_MenuColorXform colors[] = {base, base};
    if (widths[0] > 20 && widths[1] > 20)
    {
        auto first = control->m_b0.sub_031aec0(true);
        sub_031ac90(&colors[0], &first);
        auto second = control->m_10c.sub_031aec0(true);
        sub_031ac90(&colors[1], &second);
    }
    // Original builds these two temporary products but passes the unmodified colours.
    for (auto& color : colors)
    {
        Unk_MenuColorXform temp(color);
        sub_031ac90(&temp, &overlay);
    }
    auto* layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    const Control* view = c;
    auto* title = sub_0302dc0(layout->nodes, 0xfacb0546, 0, 0);
    Unk_MenuColorXform tint;
    SetColor(tint, g_151b7f8.m_a4)->m[0] = 1;
    Unk_MenuColorXform text(tint);
    title = sub_0302f30(title, &text, sub_03382b0(c), 1, 1, false, false, false);
    Unk_MenuColorXform fill;
    sub_031aa60(&fill, 0x50000000);
    Unk_Image376 background;
    SetParams(background.params, 0x1f);
    sub_0303060(title, &fill, background);
    view->GetDataSource()->vf_078(0, 0xbedebbb3);
    view->GetDataSource()->vf_078(1, 0xbedebbb3);
    auto* row = sub_0302dc0(layout->nodes, 0xb22d7ffc, 2, 0);
    if (widths[0] > 20)
        ControlImageChoice(view, row, 0, control->m_174, 178, colors[0]);
    if (widths[1] > 20)
        ControlImageChoice(view, row, 1, control->m_178, 178, colors[1]);
    return layout;
}

// @func 0x0035afe0
Unk_Layout376* sub_035afe0(Control* c)
{
    auto* control = static_cast<Unk_14ae0d0*>(c);
    float widths[] = {control->m_174, control->m_178};
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = sub_03384d0(c, true, false);
    Unk_MenuColorXform colors[] = {base, base};
    if (widths[0] > 20 && widths[1] > 20)
    {
        auto first = control->m_b0.sub_031aec0(true);
        sub_031ac90(&colors[0], &first);
        auto second = control->m_10c.sub_031aec0(true);
        sub_031ac90(&colors[1], &second);
        g_159b218[0x34c] = 0;
        sub_031aa60(&colors[0], GetTeamInfo(g_15d5d40, 0, 0, false).m_04);
        sub_031aa60(&colors[1], GetTeamInfo(g_15d5d40, 1, 1, false).m_04);
        auto* source = static_cast<const Control*>(c)->GetDataSource();
        bool secondSelected = sub_031e3f0(source, source->vf_000()) != 0;
        colors[0].m[4] = secondSelected ? 0.5f : 1;
        colors[1].m[4] = secondSelected ? 1 : 0.5f;
    }
    // Original builds these two temporary products but passes the unmodified colours.
    for (auto& color : colors)
    {
        Unk_MenuColorXform temp(color);
        sub_031ac90(&temp, &overlay);
    }
    auto* layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    const Control* view = c;
    auto* row = sub_0302dc0(layout->nodes, 0xb22d7ffc, 1, 0);
    for (int i = 0; i < 2; ++i)
    {
        if (!(widths[i] > 20))
            continue;
        auto* source = view->GetDataSource();
        if (sub_031e3f0(source, source->vf_000()) != i)
            colors[i].m[0] = 0.8f;
        ControlImageChoice(view, row, i, 256, 512, colors[i]);
    }
    auto* rule = SizedControlNode(row, 0x49dd7056, 5, 520);
    Unk_MenuColorXform color(base);
    Unk_Image376 image;
    SetParams(image.params, 11);
    sub_0302e70(rule, &color, image, 1, 1)->inset = Unk_MenuRect(20, 0, 20, 0);
    auto* detail = sub_0302dc0(row, 0x498c74f5, 2, 0);
    auto* title = SizedControlNode(detail, 0xa6f689fd, 300, 32);
    Unk_MenuColorXform heading(base);
    sub_0302f30(title, &heading, view->GetDataSource()->vf_040(), 0, 1, false, false, false)->inset =
        Unk_MenuRect(0, 0, 0, 0);
    auto* source = view->GetDataSource();
    auto* index = view->GetDataSource();
    const char* description = source->vf_058(sub_031e3f0(index, index->vf_000()), 0);
    auto* text = SizedControlNode(detail, 0x12dda063, 300, 500);
    base.m[0] = 0.75f;
    Unk_MenuColorXform body(base);
    sub_0302f30(text, &body, description, 0, 0, true, false, false)->inset = Unk_MenuRect(0, 0, 0, 0);
    return layout;
}

extern void* g_1596560[];
// UNRESOLVED: no caller. The third integer register is unused and only the
// hundreds digit is capped. As in the original, zero tens are omitted.

// @func 0x0036c8f0
void sub_036c8f0(void* batch, void* host, void* unused, int value, float x, float y, float w, float h)
{
    const int places[] = {100, 10, 1};
    for (int place : places)
    {
        if (place != 1 && value < place)
            continue;
        int digit = value / place;
        if (place == 100 && digit > 9)
            digit = 9;
        auto vertex = [](Unk_HudVertex& v, float x, float y, float u, float t) {
            v.m_pos[0] = x;
            v.m_pos[1] = y;
            v.m_pos[2] = 0;
            v.m_uv = {u, t};
            v.m_color0 = Unk_Vec4(_mm_set1_ps(1));
        };
        Unk_HudVertex a, b, c, d;
        vertex(a, x, y, 0, 0);
        vertex(b, x + w, y, 1, 0);
        vertex(c, x + w, y + h, 1, 1);
        vertex(d, x, y + h, 0, 1);
        void* texture = g_1596560[digit];
        Unk_HudQuad quad;
        sub_0af7f30(&quad, &a, &b, &c, &d);
        sub_031d6a0(host, batch, texture, &quad);
        x += w;
        value -= digit * place;
    }
}

static void scoreFrame(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform& accent,
                       const Unk_MenuRect& header, const Unk_MenuRect& body)
{
    float dx = float(int(0.5f + accent.m[8]));
    float dy = float(int(0.5f + accent.m[9]));
    float x = body.x - 6 + dx, y = body.y - 6 + dy;
    float right = x + (body.w + 12), bottom = y + (body.h + 12);
    float tab = header.x - 6 + dx, top = header.y - 6 + dy, edge = tab + (header.w + 12);
    float a = 1.963495493f, b = 2.748893738f, d = 1.178097248f, e = 0.392699093f;
    float ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
    float cd = cosf(d), sd = sinf(d), ce = cosf(e), se = sinf(e);
    Unk_031d7d0Point outline[] = {
        {x+4, y, ca, -sa}, {x, y+4, cb, -sb}, {x, bottom-4, cb, sb}, {x+4, bottom, ca, sa},
        {right-4, bottom, -ca, sa}, {right, bottom-4, -cb, sb}, {right, y+4, -cb, -sb}, {right-4, y, -ca, -sa},
        {edge+4, y, cd, -sd}, {edge, y-4, ce, -se}, {edge, top+4, -cb, -sb}, {edge-4, top, -ca, -sa},
        {tab+4, top, ca, -sa}, {tab, top+4, cb, -sb}, {tab, y-4, -ce, -se}, {tab-4, y, -cd, -sd}
    };
    Unk_MenuBorder style;
    style.m_index = 19;
    style.m_color = g_151b7f8.m_94;
    style.m_color.m[3] = sub_031aab0(&accent).m[3] * 0.9f;
    style.m_width = 20;
    style.m_u = 0;
    style.m_2c = 0;
    style.m_scale = 0.1f;
    sub_031d7d0(ctx->m_00, win, &style, outline, 16);
}

// @func 0x00354100
void Unk_14ae858::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    InitControlSettings();
    auto c = static_cast<const Control*>(this);
    int rows = c->GetDataSource()->vf_128();
    int columns = c->GetDataSource()->vf_130();
    if (columns > 16) columns = 16;
    if (!rows || !columns) return;
    Unk_MenuRect bounds(m_90[0], m_90[1], m_90[2], m_90[3]);
    float h = sub_0355ad0(c, ctx);
    Unk_MenuRect header(bounds.x, bounds.y, bounds.w, h - 2);
    auto accent = ListTint(ctx->m_xform, c->GetDataSource()->vf_140());
    auto shade = ListTint(ctx->m_xform, 0x40404040);
    auto title = vf_10(&ctx->m_xform);
    Unk_MenuRect body(bounds.x, bounds.y + h, bounds.w, bounds.h - h);
    if (c->GetDataSource()->vf_078(0, 0xe8e8f07c)) {
        float t = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(ctx) + 0x40);
        float pulse = UnitClamp(fabsf(cosf(t * 5)) * 0.5f);
        Unk_MenuBorder glow;
        glow.m_index = 19;
        glow.m_width = pulse * 30 + (1 - pulse) * 20;
        auto rgba = sub_031aab0(&accent);
        for (int i = 0; i < 3; ++i) glow.m_color.m[i] = rgba.m[i] + (1 - rgba.m[i]) * 0.25f;
        glow.m_color.m[3] = sub_031aab0(&accent).m[3] * 0.9f;
        glow.m_scale = 0.035f;
        glow.m_u = t * 4;
        glow.m_2c = 0;
        Unk_MenuRect r(body.x + int(accent.m[8] + 0.5f), body.y + int(accent.m[9] + 0.5f), body.w, body.h);
        sub_031daa0(ctx->m_00, win, &glow, &r, glow.m_width);
    }
    if (h != 0 && !c->GetDataSource()->vf_078(0, 0xffce262d))
        scoreFrame(win, ctx, accent, header, body);
    auto underline = [&](const Unk_MenuRect& rect) {
        Unk_MenuBorder style;
        style.m_index = 14;
        style.m_color = g_151b7f8.m_94;
        style.m_color.m[3] = sub_031aab0(&accent).m[3] * 0.9f;
        style.m_width = 2;
        style.m_u = 0;
        style.m_2c = 0;
        style.m_scale = 1;
        float y = rect.y + rect.h;
        Unk_031d7d0Point line[] = {{rect.x, y, 0, -1}, {rect.x + rect.w, y, 0, 1}};
        sub_031d7d0(ctx->m_00, win, &style, line, 2);
    };
    auto label = c->GetDataSource()->vf_040();
    if (label && *label) {
        ListText(win, ctx, title, header, c->GetDataSource()->vf_040(), 0, 1);
        underline(header);
    }
    Unk_MenuRect focus(body);
    auto selected = ListOpacity(ctx->m_xform, sub_03384d0(this, false, true).m[6]);
    int index = selectorValue(c->GetDataSource());
    int last = -1;
    float y = body.y;
    for (int row = 0; row < rows; ++row) {
        float height = sub_0355b70(c, ctx);
        Unk_MenuRect r(body.x, y, body.w, height);
        int value = c->GetDataSource()->vf_120(row);
        if (c->GetDataSource()->vf_078(row, 0x6a9b4a0c) || (value == index && value >= 0 && (m_a8 & 1))) {
            focus = r;
            vf_90(win, ctx, &selected, &focus.x);
            last = row;
        }
        float dx = g_151b7f8.m_e0, dy = g_151b7f8.m_e4;
        Unk_MenuRect outer(r.x - dx, r.y - dy, r.w + 2*dx, r.h + 2*dy);
        if (row == 0) underline(outer);
        else if (!(row & 1)) {
            auto stripe = ListTint(ctx->m_xform, 0x40808080);
            Unk_031cd10Params params;
            SetParams(params, 30);
            sub_031cd10(ctx->m_00, win, &stripe, &params, &outer, 1, 1);
        }
        for (int column = 0; column < columns; ++column) {
            auto data = c->GetDataSource()->vf_100(row, column);
            auto scaled = ListScale(ctx->m_xform, selectorAt<float>(&data, 8));
            auto colored = ListTint(scaled, selectorAt<uint32_t>(&data, 12));
            auto style = vf_10(&colored);
            r.w = data.m_14;
            Unk_MenuRect inner(r.x + 4, r.y + 1, r.w - 8, r.h - 2);
            auto icon = c->GetDataSource()->vf_110(row, column);
            if (selectorIcon(icon)) {
                if (sub_031cf30(ctx->m_00, &ctx->m_xform, &icon).y != 0)
                    sub_031cd10(ctx->m_00, win, &style, &icon, &r, 1, 1);
            } else {
                auto text = c->GetDataSource()->vf_108(row, column);
                int alignX = selectorAt<int>(&data, 0), alignY = selectorAt<int>(&data, 4);
                if (selectorAt<uint8_t>(&data, 16)) {
                    sub_0338c40(this, win, ctx, &style, &r.x, text, alignX, alignY);
                } else {
                    auto size = sub_031ce40(ctx->m_00, &style, text, 0, false, false);
                    auto adjusted = ListScale(style, UnitClamp((inner.w - 15) / size.x));
                    ListText(win, ctx, adjusted, inner, text, alignX, alignY, row != 0);
                }
            }
            r.x += r.w;
        }
        y += height;
    }
    if (c->GetDataSource()->vf_138()) {
        Unk_031cd10Params params;
        SetParams(params, 20);
        sub_031cd10(ctx->m_00, win, &ctx->m_xform, &params, &bounds, 1, 1);
    }
    if (last >= 0) {
        auto gray = ListTint(selected, 0xffb0b0b0);
        auto style = selectorCombine(gray, sub_03384d0(this, false, true));
        Unk_MenuRect arrows(focus.x - 100, focus.y + 8, focus.w + 100, focus.h);
        for (int i = 0; i < 2; ++i) {
            Unk_031cd10Params params;
            SetParams(params, 8);
            params.m_08[2] = i ? -1 : 1;
            sub_031cd10(ctx->m_00, win, &style, &params, &arrows, i*2, 1);
        }
    }
}

static inline Unk_Node376* ControlPanelRoot(int kind)
{
    auto* layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    return sub_0302dc0(layout->nodes, 0x3e4855c7, kind, 0);
}

static inline void ControlPanelImage(Unk_Node376* row, const Unk_MenuColorXform& style,
                                     uint32_t id, float width, float height, int kind)
{
    auto* node = SizedControlNode(row, id, width, height);
    Unk_MenuColorXform copy(style);
    Unk_Image376 image;
    SetParams(image.params, kind);
    sub_0302e70(node, &copy, image, 1, 1);
}

// @func 0x0036ba10
Unk_Layout376* sub_036ba10(Control* c)
{
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = sub_03384d0(c, true, false);
    auto color = c->vf_10(&base);
    auto* panel = ControlPanelRoot(2);
    color.m[0] = 0.8f;
    auto* title = SizedControlNode(panel, 0x062c491f, 425, 40);
    Unk_MenuColorXform heading(color);
    sub_0302f30(title, &heading, sub_0be50f0(&g_1a89460, 0x41bb5982), 0, 0, false, false, false);
    int total = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1be0);
    auto* board = g_15debb0;
    if (sub_0416b40(board) || !(selectorAt<float>(board, 0xa8) > 0))
    {
        ControlPanelImage(panel, color, 0x0c2e68ac, 128, 128, 20);
        return panel->owner;
    }

    char text[256];
    auto line = [&](uint32_t id, int value, int other, int h, int a, int b) {
        sub_0be5380(&g_1a89460, text, sizeof(text), id, value, other);
        auto* node = SizedControlNode(panel, 0x062c491f, 425, float(h));
        Unk_MenuColorXform copy(color);
        sub_0302f30(node, &copy, text, a, b, false, false, false);
    };
    int delta = total - int(selectorAt<float>(board, 0xa8));
    line(delta > 0 ? 0x2f35ef98 : 0x4100c733, delta > 0 ? delta : -delta, 0, 24, 0, 1);
    delta = total - (sub_0416b40(board) ? 0 : int(selectorAt<float>(board, 0xac)));
    line(delta > 0 ? 0x7b706e89 : 0x55af6201, delta > 0 ? delta : -delta, 0, 24, 0, 1);
    int first = sub_0416b40(board) ? 0 : selectorAt<int>(board, 0xb0);
    int second = sub_0416b40(board) ? 0 : selectorAt<int>(board, 0xb4);
    line(0xaccb356d, first, second, 48, 1, 2);
    line(0xb7d4683c, sub_0416b40(board) ? 0 : selectorAt<int>(board, 0xb8), 0, 24, 1, 1);
    line(0x3c8a5abd, selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1e30), 0, 24, 1, 1);
    return panel->owner;
}

// @func 0x0036c180
Unk_Layout376* sub_036c180(Control* c)
{
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    Unk_MenuColorXform base;
    auto color = c->vf_10(&base);
    auto* panel = ControlPanelRoot(2);
    auto* row = sub_0302dc0(panel, 0x3e4855c7, 1, 0);
    float percent = selectorAt<float>(sub_039ba10(g_159b218), 0x20) * 100;
    float rounded = floorf(percent);
    if (!(0.5f > percent - rounded))
        rounded = __builtin_ceilf(percent);
    char text[128];
    sub_0be5380(&g_1a89460, text, sizeof(text), 0x64f07c4b, int(rounded), 0);
    auto icon = [&](float w, float h, uint32_t id) {
        auto* node = SizedControlNode(row, 0x1d63916f, w, h);
        Unk_MenuColorXform style(color);
        Unk_Image376 image;
        TextureParams(image.params, sub_0af54e0(id, 1));
        image.params.m_08[2] = 0;
        sub_0302e70(node, &style, image, 1, 1);
    };
    auto label = [&](float w, uint32_t id) {
        auto* node = SizedControlNode(row, 0xf779ce8f, w, 68);
        Unk_MenuColorXform style(color);
        sub_0302f30(node, &style, sub_0be50f0(&g_1a89460, id), 0, 1, false, false, true);
    };
    icon(64, 64, 0x45c21690);
    auto* node = SizedControlNode(row, 0xb666391d, 525, 64);
    Unk_MenuColorXform style(color);
    sub_0302f30(node, &style, text, 0, 1, false, false, true);
    ControlPanelImage(panel, color, 0x49dd7056, 425, 50, 0);
    ControlPanelImage(panel, color, 0x49dd7056, 489, 5, 12);
    ControlPanelImage(panel, color, 0x49dd7056, 425, 20, 0);
    row = sub_0302dc0(panel, 0x3e4855c7, 1, 0);
    label(142, 0x352e2bac);
    icon(48, 68, 0x3e8cf9e9);
    label(400, 0x9804e0f7);
    return panel->owner;
}

// @func 0x0036cf60
Unk_Layout376* sub_036cf60(Control* c)
{
    const char* names[] = {"week/num-0", "week/num-1", "week/num-2", "week/num-3", "week/num-4",
                           "week/num-5", "week/num-6", "week/num-7", "week/num-8", "week/num-9"};
    for (int i = 1; i <= 10; ++i)
        g_1596560[i % 10] = g_16e6300.sub_0994640(names[i % 10]);
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto style = sub_03384d0(c, true, false);
    auto* row = ControlPanelRoot(1);
    auto add = [&](Unk_Node376* node, const Unk_MenuColorXform& color, void* pointer, int align) {
        Unk_Image376 image;
        SetParams(image.params, pointer ? 3 : 0);
        __builtin_memcpy(image.params.m_08, &pointer, sizeof(pointer));
        sub_0302e70(node, &color, image, align, 1);
    };
    auto digit = [&](int value) {
        auto* node = SizedControlNode(row, 0x79a215a6, 72, 128);
        Unk_MenuColorXform color(style);
        add(node, color, g_1596560[value], 0);
    };

    char path[256];
    if (c->m_a8 & 1)
    {
        int day = selectorAt<int>(sub_039bad0(g_159b218), 0x48);
        int number = (day + 1) / 7;
        if (day >= 69)
        {
            int tens = (day + 1) / 70;
            digit(tens);
            number -= 10 * tens;
        }
        digit(number);
        sprintf(path, "week/plural/week-%s-plural", g_1a89630.m_languages[g_1a89630.m_current[1]].field_28);
    }
    else
        sprintf(path, "week/week-%s", g_1a89630.m_languages[g_1a89630.m_current[1]].field_28);
    for (size_t i = 0, n = strlen(path); i < n; ++i)
        if (path[i] >= 'A' && path[i] <= 'Z')
            path[i] += 'a' - 'A';
    if (!g_16e6300.sub_0994640(path))
        return BeginControlLayout(2);
    auto* label = SizedControlNode(row, 0xeade1d3e, 512, 128);
    Unk_MenuColorXform color(style);
    add(label, color, g_16e6300.sub_0994640(path), 2);
    if (!(c->m_a8 & 1))
    {
        int day = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1ad4);
        int number = day / 7 + 1;
        if (day >= 693)
        {
            int hundreds = number / 100;
            if (hundreds > 9)
                hundreds = 9;
            digit(hundreds);
            number -= hundreds * 100;
        }
        if (number >= 10)
        {
            digit(number / 10);
            number %= 10;
        }
        digit(number);
    }
    return row->owner;
}

// @func 0x00367960
Unk_Layout376* sub_0367960(Control* c)
{
    Unk_MenuColorXform input;
    input.m[7] = 0;
    auto style = c->vf_10(&input);
    if (c->m_a8 & 4)
    {
        Unk_MenuColorXform white;
        Unk_Vec4f rgba = {{1, 1, 1, g_1526220}};
        sub_031ac90(&style, SetColor(white, rgba));
    }
    auto* layout = BeginControlLayout(2);
    layout->inset = Unk_MenuRect(0, 0, 0, 0);
    if (!sub_03f0420(g_15d5d40))
        return layout;
    layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    auto* panel = sub_0302dc0(layout->nodes, 0x590db485, 2, 0);
    Unk_MenuColorXform first(style);
    sub_031aa60(&first, sub_0399bb0(g_159b218));
    Unk_MenuColorXform second(style);
    sub_031aa60(&second, sub_0399c20(g_159b218));
    Unk_MenuColorXform gray(style);
    sub_031aa60(&gray, 0xff555555);
    int index = -1;
    auto* entry = sub_039bec0(g_159b218, &index);
    auto* data = sub_039ba10(g_159b218);
    if (!entry || (c->m_a8 & 4))
        return layout;
    auto* row = sub_0302dc0(panel, 0x8f1dac5d, 1, 0);
    int value = 0;
    if (data)
    {
        float multiplier = selectorAt<float>(data, 0x2c);
        value = int(float(sub_039b1c0(g_159b218)) * multiplier);
    }
    char text[256];
    sprintf(text, "+%d |POP| ", value);
    auto* count = SizedControlNode(row, 0xedd6520b, 100, 64);
    Unk_MenuColorXform label(first);
    sub_0302f30(count, &label, text, 0, 1, false, false, true);
    auto* plus = SizedControlNode(row, 0xedd6520b, 32, 64);
    Unk_MenuColorXform separator(gray);
    sub_0302f30(plus, &separator, "+", 0, 1, false, false, true);
    for (int i = 0; i < 3; ++i)
    {
        uint32_t id = sub_039bf60(g_159b218, index, i);
        auto* list = sub_04036a0(g_15dd368, 7);
        void* booster = nullptr;
        if (list)
        {
            for (int j = 0; j < list->count; ++j)
            {
                if (list->ids[j] != id)
                    continue;
                booster = sub_04034a0(g_15dd368, id);
                break;
            }
        }
        auto* node = SizedControlNode(row, 0xb9593877, 64, 64);
        Unk_MenuColorXform color(style);
        Unk_Image376 image;
        SetParams(image.params, booster ? 5 : 0);
        if (booster)
        {
            auto icon = sub_0403820(g_15dd368, booster, 0);
            __builtin_memcpy(&image.params.m_08[3], &icon.m_pIcon, sizeof(icon.m_pIcon));
            image.params.m_1c = icon.m_index;
        }
        sub_0302e70(node, &color, image, 1, 1);
    }
    return layout;
}

// @func 0x0036af50
Unk_Layout376* sub_036af50(Control* c)
{
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = sub_03384d0(c, true, false);
    auto color = c->vf_10(&base);
    auto* panel = ControlPanelRoot(2);
    sub_039b1c0(g_159b218);
    const Control* view = c;
    int count = view->GetDataSource()->vf_078(0, 0x2db91bf3);
    int first = view->GetDataSource()->vf_078(0, 0x9ccd8cc4);
    int third = view->GetDataSource()->vf_078(0, 0xd30ac39d);
    int second = view->GetDataSource()->vf_078(0, 0xc70b43c3);
    auto* row = sub_0302dc0(panel, 0x9a984864, 1, 0);
    auto* column = sub_0302dc0(row, 0x6573042d, 2, 0);
    auto* spacer = SizedControlNode(column, 0x85df3959, 320, 66);
    Unk_MenuColorXform blank(color);
    sub_0302f30(spacer, &blank, "", 2, 1, false, false, false);

    char text[256];
    sub_0be5380(&g_1a89460, text, 64, 0x5f96cf82, count, 0);
    auto* header = sub_0302dc0(column, 0x9a984864, 1, 0);
    Unk_MenuSize size(300, 64);
    header = sub_0303050(header, &size);
    auto* icon = sub_0302dc0(header, 0xf441022e, 0, 0);
    auto enlarged = [&]() {
        Unk_MenuColorXform scale;
        scale.m[0] = 1.2f;
        Unk_MenuColorXform copy(color);
        sub_031ac90(&copy, &scale);
        return copy;
    };
    auto iconColor = enlarged();
    Unk_Image376 image;
    TextureParams(image.params, sub_0af54e0(0x6452ad67, 1));
    image.params.m_08[2] = 0;
    sub_0302e70(icon, &iconColor, image, 2, 0);
    auto* title = sub_0302dc0(header, 0x062c491f, 0, 0);
    auto titleColor = enlarged();
    sub_0302f30(title, &titleColor, text, 2, 2, false, false, false);

    auto line = [&](const float* rgb, uint32_t id, int value) {
        uint32_t packed = 0xff000000 | uint32_t(int(255 * rgb[0])) << 16 |
                          (uint32_t(int(255 * rgb[1])) & 255) << 8 | (uint32_t(int(255 * rgb[2])) & 255);
        sub_031aa60(&color, packed);
        sub_0be5380(&g_1a89460, text, 64, id, value, 0);
        auto* node = SizedControlNode(column, 0x062c491f, 320, 32);
        Unk_MenuColorXform copy(color);
        sub_0302f30(node, &copy, text, 2, 1, false, false, false);
    };
    line(sub_039a0b0(g_159b218), 0xc2f1310b, first);
    line(sub_039a090(g_159b218), 0x91778c35, second);
    line(sub_039a070(g_159b218), 0xf8ff0228, third);
    auto* graphic = SizedControlNode(row, 0xd65fd1d2, 256, 256);
    Unk_MenuColorXform tint(color);
    image.params = view->GetDataSource()->vf_070(0, 0);
    sub_0302e70(graphic, &tint, image, 1, 1)->inset = Unk_MenuRect(0, 0, 0, 0);
    color.m[0] = 1.5f;
    Unk_Vec4 rgba(_mm_loadu_ps(sub_039b1e0(g_159b218)));
    sub_031aac0(&color, &rgba);
    uint32_t id = selectorAt<uint32_t>(sub_039ba10(g_159b218), 0x18);
    auto* entry = sub_039ba10(g_159b218);
    int value = sub_039c030(g_159b218, entry, selectorAt<int>(g_159b218, 0x120));
    sub_0be5380(&g_1a89460, text, sizeof(text), id, value, 0);
    char expanded[1024];
    sub_039c990(g_159b218, expanded, sizeof(expanded), text);
    auto* label = SizedControlNode(panel, 0x17a8fccb, 556, 128);
    Unk_MenuColorXform style(color);
    sub_0302f30(label, &style, expanded, 1, 1, true, false, false);
    return panel->owner;
}

static inline uint32_t panelColor(const float* rgb)
{
    return 0xff000000 | uint32_t(int(rgb[0]*255)) << 16 | uint32_t(uint8_t(int(rgb[1]*255))) << 8 |
           uint8_t(int(rgb[2]*255));
}

static Unk_Node376* panelText(Unk_Node376* node, const Unk_MenuColorXform& style,
                              const char* text, int x, int y, bool fit)
{
    Unk_MenuColorXform copy(style);
    return sub_0302f30(node, &copy, text, x, y, false, false, fit);
}

static Unk_Node376* panelImage(Unk_Node376* node, const Unk_MenuColorXform& style,
                               const Unk_031cd10Params& params, int x = 1, int y = 1)
{
    Unk_MenuColorXform copy(style);
    Unk_Image376 image;
    image.params = params;
    return sub_0302e70(node, &copy, image, x, y);
}

static Unk_Node376* panelTexture(Unk_Node376* node, const Unk_MenuColorXform& style, Unk_HudTexRef tex)
{
    Unk_031cd10Params params;
    TextureParams(params, tex);
    params.m_08[2] = 0;
    return panelImage(node, style, params);
}

static Unk_Node376* panelSprite(Unk_Node376* node, const Unk_MenuColorXform& style, int kind)
{
    Unk_031cd10Params params;
    SetParams(params, kind);
    return panelImage(node, style, params);
}

// @func 0x00361b90
Unk_Layout376* sub_0361b90(Control* c)
{
    auto control = static_cast<const Control*>(c);
    auto base = sub_03384d0(c, true, false);
    auto color = c->vf_10(&base);
    auto layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0,0,0,0);
    auto row = sub_0302dc0(layout->nodes, 0x7e1736b1, 1, 0);
    Unk_MenuColorXform primary(color), secondary(color);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    sub_039ba10(g_159b218);
    auto settings = static_cast<uint8_t*>(LookupPointerOrDefault(0x8ec9be95, nullptr));
    if (!settings) return layout;
    auto cell = [&](Unk_Node376* parent, uint32_t id, int offset) {
        auto size = scoreField<Unk_HudVec2>(settings, offset);
        return SizedControlNode(parent, id, size.x, size.y);
    };
    auto inset = [&](Unk_Node376* node, int offset) {
        auto d = scoreField<Unk_HudVec2>(settings, offset);
        node->inset = Unk_MenuRect(d.x,d.y,d.x,d.y);
    };
    auto badge = cell(row, 0xd52f568f, 0);
    auto texture = g_16e6300.sub_0994640(sub_039c6b0(g_159b218));
    Unk_031cd10Params image;
    SetParams(image, texture ? 3 : 0);
    __builtin_memcpy(image.m_08, &texture, sizeof(texture));
    inset(panelImage(badge, color, image), 8);
    inset(panelSprite(cell(row, 0x49dd7056, 0x10), color, 11), 0x18);
    auto column = sub_0302dc0(row, 0x590db485, 2, 0);
    auto group = sub_0302dc0(column, 0x9a984864, 1, 0);
    auto labels = sub_0302dc0(group, 0x3e4855c7, 2, 0);
    sub_039b1c0(g_159b218);
    int population = control->GetDataSource()->vf_078(0, 0x2db91bf3);
    int first = control->GetDataSource()->vf_078(0, 0x9ccd8cc4);
    int third = control->GetDataSource()->vf_078(0, 0xd30ac39d);
    int second = control->GetDataSource()->vf_078(0, 0xc70b43c3);
    color.m[0] = 0.8f;
    char text[64];
    sub_0be5380(&g_1a89460, text, sizeof(text), 0x5f96cf82, population, 0);
    auto title = cell(labels, 0x2db91bf3, 0x20);
    panelText(title, ListScale(color, scoreField<float>(settings, 0x28)), text, 0, 1, true);
    sub_0be5380(&g_1a89460, text, sizeof(text), 0xc2f1310b, first, 0);
    auto details = sub_0302dc0(labels, 0xc169a465, 1, 0);
    auto icon = cell(details, 0x1d63916f, 0x30);
    sub_031aa60(&color, sub_0399c90(g_159b218));
    auto scaled = ListScale(color, scoreField<float>(settings, 0x2c));
    panelTexture(icon, scaled, sub_0af6800(settings + 0x38));
    sub_031aa60(&color, panelColor(sub_039a0b0(g_159b218)));
    auto values = sub_0302dc0(details, 0x3e4855c7, 2, 0);
    inset(panelText(cell(values, 0x9f66cd6b, 0x48), color, text, 0, 0, true), 0x50);
    sub_031aa60(&color, panelColor(sub_039a090(g_159b218)));
    sub_0be5380(&g_1a89460, text, sizeof(text), 0x91778c35, second, 0);
    inset(panelText(cell(values, 0xd7f27701, 0x58), color, text, 0, 0, true), 0x60);
    sub_031aa60(&color, panelColor(sub_039a070(g_159b218)));
    sub_0be5380(&g_1a89460, text, sizeof(text), 0xf8ff0228, third, 0);
    inset(panelText(cell(values, 0x7a5a38b9, 0x68), color, text, 0, 0, true), 0x70);
    auto emblem = cell(group, 0x74a9b541, 0x78);
    inset(panelImage(emblem, color, control->GetDataSource()->vf_070(0, 0)), 0x80);
    color = c->vf_10(&color);
    auto footer = sub_0302dc0(column, 0x03adbbaa, 1, 0);
    int supplies = sub_03956d0(g_159b218);
    supplies -= sub_0395830(g_159b218);
    auto packed = sub_031aa10(&primary);
    auto caption = sub_0be50f0(&g_1a89460, 0x46ca1725);
    sprintf(text, "|@C%x||SUPPLIES||@RFFFFFFFF|%s|@C%x| %d", packed, caption, sub_031aa10(&primary), supplies);
    panelText(cell(footer, 0x175c00cb, 0x88), color, text, 1, 1, true);
    inset(panelSprite(cell(row, 0x49dd7056, 0x90), color, 11), 0x98);
    return layout;
}


// @func 0x00363930
Unk_Layout376* sub_0363930(Control* c)
{
    auto control = static_cast<const Control*>(c);
    auto base = sub_03384d0(c, true, false);
    auto color = c->vf_10(&base);
    Unk_MenuColorXform gray(color);
    sub_031aa60(&gray, 0xff888888);
    auto layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0,0,0,0);
    auto row = sub_0302dc0(layout->nodes, 0xd527915b, 1, 0);
    panelSprite(SizedControlNode(row, 0x310d862d, 5, 450), color, 11)->inset = Unk_MenuRect(0,5,15,0);
    auto column = sub_0302dc0(row, 0x590db485, 2, 0);
    int day = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1ad4);
    char date[128];
    sub_0be5380(&g_1a89460, date, sizeof(date), 0xfe5d1faf, day / 7 + 1, day % 7 + 1);
    color.m[0] = 1;
    panelText(SizedControlNode(column, 0x38d3f6f5, 320, 70), color, date, 0, 2, false);
    auto divider = [&]() {
        panelSprite(SizedControlNode(column, 0x49dd7056, 270, 3), gray, 12)->inset = Unk_MenuRect(0,5,5,17);
    };
    divider();
    color.m[0] = 0.7f;
    Unk_MenuColorXform primary(color), secondary(color);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    int population = control->GetDataSource()->vf_078(0, 0x2db91bf3);
    char text[64];
    sub_0be5380(&g_1a89460, text, sizeof(text), 0x5f96cf82, population, 0);
    auto panel = sub_0302dc0(column, 0xc169a465, 1, 0);
    auto icon = SizedControlNode(panel, 0x1d63916f, 32, 28);
    auto style = ListTint(primary, panelColor(sub_039a0b0(g_159b218)));
    panelTexture(icon, style, sub_0af54e0(0x6452ad67, 1));
    panelText(SizedControlNode(panel, 0x2db91bf3, 230, 28), color, text, 0, 1, true);
    auto body = sub_0302dc0(column, 0x590db485, 2, 0);
    auto group = sub_0302dc0(body, 0x9a984864, 1, 0);
    auto values = sub_0302dc0(group, 0x3e4855c7, 2, 0);
    sub_039b1c0(g_159b218);
    int first = control->GetDataSource()->vf_078(0, 0x9ccd8cc4);
    int third = control->GetDataSource()->vf_078(0, 0xd30ac39d);
    int second = control->GetDataSource()->vf_078(0, 0xc70b43c3);
    panelText(SizedControlNode(values, 0xf114b39d, 160, 20), color, "", 0, 0, false);
    auto value = [&](const float* tint, uint32_t sid, int amount, uint32_t id) {
        sub_031aa60(&color, panelColor(tint));
        sub_0be5380(&g_1a89460, text, sizeof(text), sid, amount, 0);
        panelText(SizedControlNode(values, id, 160, 24), color, text, 0, 0, true);
    };
    value(sub_039a0b0(g_159b218), 0xc2f1310b, first, 0x9f66cd6b);
    value(sub_039a090(g_159b218), 0x91778c35, second, 0xd7f27701);
    value(sub_039a070(g_159b218), 0xf8ff0228, third, 0x7a5a38b9);
    auto emblem = SizedControlNode(group, 0x74a9b541, 100, 100);
    panelImage(emblem, color, control->GetDataSource()->vf_070(0, 0));
    color = c->vf_10(&color);
    auto footer = sub_0302dc0(body, 0x03adbbaa, 1, 0);
    auto badge = SizedControlNode(footer, 0x1d63916f, 24, 24);
    panelTexture(badge, primary, sub_0af54e0(0xcbe5f247, 1));
    auto caption = SizedControlNode(footer, 0x175c00cb, 220, 28);
    panelText(caption, color, sub_0be50f0(&g_1a89460, 0x46ca1725), 0, 1, true);
    int supplies = sub_03956d0(g_159b218);
    supplies -= sub_0395830(g_159b218);
    char amount[32];
    sprintf(amount, "%d", supplies);
    panelText(SizedControlNode(footer, 0xccd1706e, 40, 28), primary, amount, 0, 1, false);
    divider();
    return layout;
}

static inline void SetControlClip(const Unk_MenuDrawCtx* ctx, const Unk_MenuRect* clip)
{
    float x = float(int(0.5f + ctx->m_xform.m[8])) + clip->x;
    float y = float(int(0.5f + ctx->m_xform.m[9])) + clip->y;
    sub_0af95a0(uint32_t(x), uint32_t(y), uint32_t(clip->w), uint32_t(clip->h));
}

static inline Unk_MenuColorXform ControlOpaqueLayer(Control* c, const Unk_MenuDrawCtx* ctx)
{
    auto base = c->vf_10(&ctx->m_xform);
    Unk_MenuColorXform layer;
    layer.m[4] = 1;
    Unk_MenuColorXform color(base);
    sub_031ac90(&color, &layer);
    return color;
}

// @func 0x0035d9b0
void sub_035d9b0(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, Unk_MenuRect* rect, const Unk_MenuRect* clip)
{
    SetControlClip(ctx, clip);
    const Control* view = c;
    float bounds[] = {rect->x, rect->y, rect->w - 60, rect->h};
    const char* text = view->GetDataSource()->vf_058(0, 0);
    float width = sub_031ce40(ctx->m_00, &ctx->m_xform, text, bounds[2] - 40, false, true).x;
    auto color = ControlOpaqueLayer(c, ctx);
    float icon[] = {bounds[0], bounds[1], 80, bounds[3]};
    void* font = ctx->m_00;
    auto left = view->GetDataSource()->vf_070(0, 0xd7340b28);
    sub_031cd10(font, win, &color, &left, icon, 0, 1);
    bounds[0] += icon[2] + 2;
    bounds[2] -= icon[2] + 2;
    float ratio = bounds[2] / width;
    font = ctx->m_00;
    auto label = ControlOpaqueLayer(c, ctx);
    Unk_MenuColorXform scale;
    scale.m[0] = 1 < ratio ? 1 : ratio;
    Unk_MenuColorXform result(label);
    sub_031ac90(&result, &scale);
    float box[] = {clip->x - 2, clip->y - 2, clip->w + 4, clip->h + 4};
    sub_031c850(font, win, &result, text, bounds, 0, 1, 0, box, true, true, false);
    font = ctx->m_00;
    auto right = view->GetDataSource()->vf_070(0, 0x4a392028);
    sub_031cd10(font, win, &ctx->m_xform, &right, rect, 2, 1);
    g_181e640 = false;
}

static inline void DrawControlCounterIcon(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                                          Unk_MenuRect* rect, const Unk_MenuRect* clip, bool population)
{
    SetControlClip(ctx, clip);
    Unk_MenuColorXform tint;
    sub_031aa60(&tint, 0xff303030);
    Unk_MenuColorXform background(ctx->m_xform);
    sub_031ac90(&background, &tint);
    float bar[] = {1 + rect->x, 1 + rect->y, rect->w - 2, 18};
    void* font = ctx->m_00;
    auto layer = [&](bool icon) {
        Unk_MenuColorXform hue;
        if (population)
        {
            Unk_Vec4 rgba(_mm_loadu_ps(sub_039a0b0(g_159b218)));
            sub_031aac0(&hue, &rgba);
        }
        else
            sub_031aa60(&hue, icon ? sub_0399bb0(g_159b218) : 0xff63423e);
        Unk_MenuColorXform color(ctx->m_xform);
        sub_031ac90(&color, &hue);
        return color;
    };
    auto color = layer(false);
    Unk_031cd10Params params;
    SetParams(params, 0x2f);
    params.m_08[2] = 0x10000000;
    sub_031cd10(font, win, &color, &params, bar, 1, 1);

    float icon[] = {rect->x, rect->y, population ? 20.0f : 40.0f, rect->h};
    font = ctx->m_00;
    auto style = layer(true);
    TextureParams(params, sub_0af54e0(population ? 0x6452ad67 : 0xcbe5f247, 1));
    params.m_08[2] = 0;
    sub_031cd10(font, win, &style, &params, icon, 0, 1);
    rect->x += icon[2] + 2;
    rect->w -= icon[2] + 2;
}

static inline void DrawControlCounterText(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                                          Unk_MenuRect* rect, const Unk_MenuRect* clip, const char* text)
{
    float width = sub_031ce40(ctx->m_00, &ctx->m_xform, text, rect->w, false, false).x;
    float ratio = rect->w / width;
    void* font = ctx->m_00;
    auto style = c->vf_10(&ctx->m_xform);
    Unk_MenuColorXform scale;
    scale.m[0] = 1 < ratio ? 1 : ratio;
    Unk_MenuColorXform label(style);
    sub_031ac90(&label, &scale);
    float box[] = {clip->x - 2, clip->y - 2, clip->w + 4, clip->h + 4};
    sub_031c850(font, win, &label, text, &rect->x, 0, 1, 0, box, false, true, false);
    g_181e640 = false;
}

// @func 0x0035de70
void sub_035de70(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, Unk_MenuRect* rect, const Unk_MenuRect* clip)
{
    DrawControlCounterIcon(win, ctx, rect, clip, false);
    int total = sub_039cb70(g_159b218);
    int target = sub_04074b0(g_15dd3b0, total);
    char text[64];
    if (target)
        sub_0be5380(&g_1a89460, text, sizeof(text), 0xb895cb17, total, target);
    else
        sprintf(text, "%d", total);
    DrawControlCounterText(c, win, ctx, rect, clip, text);
}

// @func 0x0035e320
void sub_035e320(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, Unk_MenuRect* rect, const Unk_MenuRect* clip)
{
    DrawControlCounterIcon(win, ctx, rect, clip, true);
    int value = sub_039bfc0(g_159b218);
    char text[64];
    if (value)
        sprintf(text, "+%d %s", value, sub_0be50f0(&g_1a89460, 0xadfdee1c));
    else
        sprintf(text, "%d", 0);
    DrawControlCounterText(c, win, ctx, rect, clip, text);
}

// @func 0x0035d4a0
void Unk_14ae4e8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    if (sub_03145e0(g_1590218))
        return;
    Unk_MenuRect frame(m_90[0], m_90[1], m_90[2], m_90[3]);
    Unk_MenuColorXform base(ctx->m_xform);
    Unk_MenuColorXform tint;
    sub_031aa60(&tint, 0xff303030);
    Unk_MenuColorXform background(base);
    sub_031ac90(&background, &tint);
    float phase = m_bc;
    auto draw = [&](int page, float top) {
        Unk_MenuRect rect(frame.x, top, frame.w, frame.h);
        Unk_MenuRect clip(frame.x + 1, frame.y + 11, frame.w - 2, frame.h - 22);
        switch (page)
        {
        case 0: sub_035d9b0(this, win, ctx, &rect, &clip); break;
        case 1: sub_035de70(this, win, ctx, &rect, &clip); break;
        case 2: sub_035e320(this, win, ctx, &rect, &clip); break;
        }
    };
    if (phase <= 0)
        draw(0, frame.y);
    else if (phase == 1)
        draw(1, frame.y);
    else if (phase == 2)
        draw(2, frame.y);
    else if (phase < 3)
    {
        int page = int(phase);
        float top = frame.y - frame.h * (phase - float(page));
        draw(page, top);
        int next = page == 0 ? 1 : (page == 1 && sub_039bfc0(g_159b218) ? 2 : 0);
        draw(next, top + frame.h);
    }
}

static void ListGraphic(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                        const Unk_MenuColorXform& style, const Unk_031cd10Params& params,
                        const Unk_MenuRect& r, int ax = 1, int ay = 1)
{
    sub_031cd10(ctx->m_00, win, &style, &params, &r, ax, ay);
}

static Unk_MenuColorXform ListColor(const Unk_MenuColorXform& base, const float* values)
{
    Unk_Vec4f rgba;
    __builtin_memcpy(&rgba, values, sizeof(rgba));
    Unk_MenuColorXform layer;
    return selectorCombine(base, *SetColor(layer, rgba));
}

static Unk_MenuRect ListOffset(const Unk_MenuRect& r, const float* offset)
{
    return {r.x + offset[0], r.y + offset[1], r.w + (offset[2] - offset[0]), r.h + (offset[3] - offset[1])};
}

static Unk_MenuRect ListExpand(const Unk_MenuRect& r, float x, float y)
{
    return {r.x - x, r.y - y, r.w + 2 * x, r.h + 2 * y};
}

// Header and right-aligned annotation. The control style is independent of the
// title font and scale, and remains in effect for the annotation icon.
template<class List>
static void DrawListHeader(List* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                           const Unk_MenuColorXform& base, const Unk_MenuRect& bounds, float header,
                           float footer, float (*width)(const List*),
                           Unk_MenuColorXform (*title)(const List*, bool))
{
    if (c->m_id == 0xd65ccdbc || (c->m_a8 & 0x40)) return;
    auto& s = g_151b998;
    if (c->m_a8 & 0x20000) {
        Unk_MenuRect panel(bounds);
        panel.h -= footer;
        ListGraphic(win, ctx, ListOpacity(base, s.m_f0), s.m_f8, ListExpand(panel, s.m_128, s.m_12c));
    }
    if (!header) return;
    float extra = (c->m_a8 & 0x10000000) ? 300.0f : 0.0f;
    Unk_MenuRect r(bounds.x, bounds.y, width(c) + extra, header);
    auto label = selectorCombine(base, title(c, true));
    auto* text = c->m_pDataSource ? c->m_pDataSource->vf_040() : "";
    float empty[4]{};
    sub_031c850(ctx->m_00, win, &label, text, &r.x, 0, 1, 1, empty, false, false, false);
    auto* annotation = c->GetDataSource()->vf_058(0, 0xee5350e3);
    if (annotation && *annotation) {
        auto color = ListColor(base, g_151b7f8.m_a4.m);
        ListText(win, ctx, color, r, annotation, 2, 1);
        auto measure = ListColor(base, g_151b7f8.m_a4.m);
        r.w -= sub_031ce40(ctx->m_00, &measure, annotation, 0, false, false).x;
    }
    auto icon = c->GetDataSource()->vf_070(0, 0xee5350e3);
    if (icon.m_00 && (icon.m_00 != 5 || icon.m_08[3]))
        ListGraphic(win, ctx, base, icon, r, 2, 1);
}

template<class List>
static Unk_MenuColorXform ListRowColor(List* c, const Unk_MenuColorXform& base,
                                      int index, int current, int prior, int slot, int last)
{
    auto sample = [&]() {
        if (index == current) return c->m_b0.sub_031aec0(true);
        if (index == prior) return c->m_10c.sub_031aec0(true);
        return c->vf_08();
    };
    auto color = selectorCombine(base, sample());
    float alpha = color.m[4];
    auto source = sample();
    auto rgba = sub_031aab0(&source);
    for (int j = 0; j < 3; ++j) color.m[1 + j] = rgba.m[j];
    color.m[4] = alpha;
    if (c->m_190 > 0) {
        if (!slot) color = ListOpacity(color, 1 - c->m_194);
        else if (slot == last) color = ListOpacity(color, c->m_194);
    } else if (c->m_190 < 0) {
        if (!slot) color = ListOpacity(color, c->m_194);
        else if (slot == last) color = ListOpacity(color, 1 - c->m_194);
    }
    return ListTint(color, c->GetDataSource()->vf_060(index, 0));
}

template<class List>
static void DrawListRows(List* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                         Unk_MenuColorXform& base, const Unk_MenuRect& bounds, Unk_MenuRect row,
                         float focus, int current, int prior, int low, int high,
                         void (*item)(List*, Unk_WindowContext*, const Unk_MenuDrawCtx*,
                                      const Unk_MenuColorXform*, const Unk_MenuRect*, int))
{
    auto& s = g_151b998;
    auto& settings = g_151b7f8;
    bool arrows = high - low >= c->m_184 && !(c->m_a8 & 0x800000);
    int slots = c->m_184 - (arrows ? 2 : 0);
    int start = c->m_188;
    int direction = c->m_190;
    int count = slots + (direction < 0 ? -direction : direction);
    if (count > high - low + 1) count = high - low + 1;
    if (c->m_a8 & 0x2000000) {
        auto bg = ListColor(ctx->m_xform, s.m_94 + 4);
        ListGraphic(win, ctx, bg, s.m_b8, ListOffset(bounds, s.m_94));
        ListGraphic(win, ctx, ctx->m_xform, s.m_08, ListOffset(bounds, s.m_38));
    }
    if (arrows) {
        Unk_MenuRect arrow(row.x, row.y, row.h, row.h);
        float up = c->m_1d4 > 0 ? 1 : 0.6f;
        float down = c->m_1d4 <= 0 && c->m_1d8 > 0 ? 1 : 0.6f;
        Unk_031cd10Params params;
        SetParams(params, 14);
        ListGraphic(win, ctx, ListOpacity(base, up), params, arrow);
        arrow.y += (slots + 1) * row.h;
        SetParams(params, 15);
        ListGraphic(win, ctx, ListOpacity(base, down), params, arrow);
        row.y += row.h;
    }
    if (c->m_190) {
        Unk_MenuColorXform scroll;
        scroll.m[9] = c->m_190 > 0 ? -row.h * c->m_194 : (c->m_194 - 1) * row.h;
        sub_031ac90(&base, &scroll);
    }
    if (direction > 0) --start;
    int last = high - low < count - 1 ? high - low : count - 1;
    for (int n = 0; n < count; ++n, row.y += row.h) {
        int i = start + n;
        if (i < 0 || i > high) continue;
        if (i < low) i = low;
        if (i > high) i = high;
        auto text = ListRowColor(c, base, i, current, prior, n, last);
        if (c->m_a8 & 0x20000) {
            auto tint = ListTint(base, c->GetDataSource()->vf_118(i));
            ListGraphic(win, ctx, tint, s.m_130, ListExpand(row, settings.m_e0, 0));
        }
        uint32_t highlight = c->GetDataSource()->vf_060(i, 2);
        if (highlight >= 2)
            ListGraphic(win, ctx, ListTint(base, highlight), s.m_58, ListExpand(row, settings.m_e0, 0));
        if (i == current && (focus != 0 || (c->m_a8 & 0x1000))) {
            Unk_MenuRect copy(row);
            c->vf_90(win, ctx, &base, &copy.x);
        }
        if (!(i & 1) && (c->m_a8 & 0x8000)) {
            auto stripe = ListColor(base, s.m_160 + 2);
            ListGraphic(win, ctx, stripe, s.m_178, ListExpand(row, settings.m_e0, settings.m_e4));
        }
        Unk_MenuRect r(row);
        if (!(c->m_a8 & 0x40000000)) r.w -= settings.m_b4;
        item(c, win, ctx, &text, &r, i);
        if (n > 0 && (c->m_a8 & 0x400000))
            ListGraphic(win, ctx, base, s.m_1a8, row, 1, 0);
    }
    if (settings.m_e8)
        ListGraphic(win, ctx, ListOpacity(base, s.m_208[4]), s.m_220, {0, 0, 0, 0});
}

static void DrawListLine(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                         const Unk_MenuColorXform& style, const Unk_MenuRect& r,
                         const char* text, bool option)
{
    sub_031c850(ctx->m_00, win, &style, text, &r.x, 0, 0, 1, &r.x, option, false, false);
}

static void AdvanceListLine(const Unk_MenuDrawCtx* ctx, const Unk_MenuColorXform& style,
                            Unk_MenuRect& r, const char* text)
{
    auto size = sub_031ce40(ctx->m_00, &style, text, r.w, true, false);
    float dy = size.y + g_151b998.m_250[1] * 0.5f;
    r.y += dy;
    r.h -= dy;
}

// Movie menu prompts and installation progress, 0x348ba9..0x3491de.
static void ListMovieLines(Control* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                           const Unk_MenuColorXform& style, Unk_MenuRect& r, bool option)
{
    Unk_MenuColorXform small;
    small.m[0] = 0.75f;
    auto prompts = ListColor(ListOpacity(small, ctx->m_xform.m[4]), g_151b998.m_250 + 2);
    if (c->m_id != 0xf700ae93) return;
    auto* source = c->GetDataSource();
    auto* name = source->vf_058(ListIndex(c->GetDataSource()), 5);
    auto id = StringToStringId(name, true);
    if (!id) return;
    auto* movie = (const uint8_t*)sub_0bc4d50(id, Unk_MovieDcModule(), nullptr);
    if (!movie) return;
    auto* chunks = *(const char* const*)(movie + 0x40);
    auto* db = &g_1a89460;
    if (sub_078dba0(chunks) && sub_078de70() && sub_078e000("core")) {
        char label[64];
        snprintf(label, sizeof(label), "%s %s", "|ENTER|", sub_0be50f0(db, 0xef88e8e4));
        DrawListLine(win, ctx, prompts, r, label, option);
        AdvanceListLine(ctx, prompts, r, label);
        snprintf(label, sizeof(label), "%s %s", "|START|", sub_0be50f0(db, 0xeb8e8a00));
        DrawListLine(win, ctx, prompts, r, label, option);
        AdvanceListLine(ctx, prompts, r, label);
    } else {
        float progress, seconds;
        GetMovieProgressForMenu(chunks, &progress, &seconds);
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "%s", sub_0be50f0(db, 0x3cb57d06));
        DrawListLine(win, ctx, style, r, sub_0be50f0(db, 0x3cb57d06), option);
        AdvanceListLine(ctx, style, r, buffer);
        sub_0be5750(db, buffer, sizeof(buffer), 0xc9e001a3, (uint32_t)seconds);
        DrawListLine(win, ctx, style, r, buffer, option);
        AdvanceListLine(ctx, style, r, buffer);
        int state = 0;
        if (sceNetCtlGetState(&state) < 0 || state != 3) {
            Unk_MenuRect warning(r.x, r.y, 500, 100);
            DrawListLine(win, ctx, ListScale(style, 0.75f), warning, sub_0be50f0(db, 0x88a082af), option);
        }
    }
}

template<class List>
static void DrawListDetailIcon(List* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                               const Unk_MenuColorXform& base, const Unk_MenuRect& r,
                               const Unk_031cd10Params& icon, int align, bool previous)
{
    if (!icon.m_00 || (icon.m_00 == 5 && !icon.m_08[3])) return;
    if (previous && !c->m_1c4) return;
    auto style = ListOpacity(base, previous ? c->m_1c4 : 1 - c->m_1c4);
    Unk_MenuColorXform x, y;
    x.m[8] = c->GetDataSource()->vf_0d0();
    sub_031ac90(&style, &x);
    float offset = previous ? (1 - c->m_1c4) * 20 : -c->m_1c4 * 20;
    y.m[9] = c->GetDataSource()->vf_0d8() + offset;
    sub_031ac90(&style, &y);
    style = ListScale(style, c->GetDataSource()->vf_0e0());
    if (c->GetDataSource()->vf_0e8()) style.m[4] = 1;
    else if (c->GetDataSource()->vf_0f0()) style.m[4] = 0;
    ListGraphic(win, ctx, style, icon, r, align, 0);
}

template<class List>
static void DrawListDetail(List* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx,
                           const Unk_MenuColorXform& base, Unk_MenuRect r, float bottom,
                           int current, int prior)
{
    auto& s = g_151b998;
    if (!(c->m_a8 & 0x40000000)) r.w -= g_151b7f8.m_b4;
    auto image = c->GetDataSource()->vf_070(current, 0x2138a9b2);
    auto old = c->GetDataSource()->vf_070(prior, 0x2138a9b2);
    auto size = sub_031cf30(ctx->m_00, &base, &image);
    if (size.x > r.w) size.y *= r.w / size.x;
    float height = size.y > r.h ? r.h : size.y;
    sub_031cf30(ctx->m_00, &base, &old);
    int align = (c->m_a8 >> 8) & 1;
    c->m_1cc = height;
    DrawListDetailIcon(c, win, ctx, base, r, image, align, false);
    DrawListDetailIcon(c, win, ctx, base, r, old, align, true);
    if (c->m_1c8 != 0) {
        r.y += c->m_1c8 + 10;
        r.h = bottom - r.y - 10;
    }
    auto* source = c->GetDataSource();
    auto color = ListTint(base, source->vf_060(ListIndex(c->GetDataSource()), 0));
    if (c->m_a8 & 0xc0) color = ListScale(color, 0.75f);
    r.x += c->GetDataSource()->vf_0c8();
    auto text = ListColor(color, s.m_250 + 2);
    if (!(c->m_a8 & 1)) {
        source = c->GetDataSource();
        auto* title = source->vf_058(ListIndex(c->GetDataSource()), 0);
        float box[4]{};
        sub_031c850(ctx->m_00, win, &text, title, &r.x, 0, 0, 1, box, false, false, false);
        AdvanceListLine(ctx, text, r, title);
    }
    float scale = !(c->m_a8 & 0x200) && (c->m_a8 & 0x400) ? s.m_250[7] : s.m_250[6];
    source = c->GetDataSource();
    auto* body = source->vf_058(ListIndex(c->GetDataSource()), 3);
    color = ListScale(color, scale);
    text = ListColor(color, s.m_250 + 2);
    DrawListLine(win, ctx, text, r, body, c->m_1d0);
    AdvanceListLine(ctx, text, r, body);
    ListMovieLines(c, win, ctx, text, r, c->m_1d0);
    source = c->GetDataSource();
    auto* note = source->vf_058(ListIndex(c->GetDataSource()), 4);
    color = ListScale(color, scale);
    DrawListLine(win, ctx, ListColor(color, s.m_250 + 8), r, note, c->m_1d0);
}

// Common list pass. Both draw paths use the ordinary list settings for the
// frame and details. Their header and row metrics come from separate tables.
template<class List>
static void DrawMenuList(List* c, Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx, bool categories,
                         float (*heading)(const List*, const Unk_MenuDrawCtx*),
                         float (*footer)(const List*, const Unk_MenuDrawCtx*),
                         float (*width)(const List*), float (*height)(const List*, const Unk_MenuDrawCtx*),
                         Unk_MenuColorXform (*title)(const List*, bool),
                         Unk_MenuColorXform (*scale)(const List*),
                         void (*item)(List*, Unk_WindowContext*, const Unk_MenuDrawCtx*,
                                      const Unk_MenuColorXform*, const Unk_MenuRect*, int))
{
    InitControlSettings();
    InitControlListSettings();
    auto base = c->vf_10(&ctx->m_xform);
    if (c->m_90[3] < 1) return;
    auto& s = g_151b998;
    Unk_MenuRect bounds(c->m_90[0], c->m_90[1], c->m_90[2], c->m_90[3]);
    float head = c->m_id == 0xd65ccdbc ? 0 : heading(c, ctx);
    float focus = sub_03384d0(c, false, true).m[6];
    float foot = footer(c, ctx);
    DrawListHeader(c, win, ctx, base, bounds, head, foot, width, title);
    float lineHeight = height(c, ctx);
    int current = ListIndex(c->GetDataSource());
    int prior = ClampedListIndex(c, c->m_168);
    int low = c->GetDataSource()->vf_048();
    int high = c->GetDataSource()->vf_050();
    int rows = c->m_184;
    if (!(c->m_a8 & 0x20) && rows > high - low + 1)
        rows = high - low + 1;
    float w = width(c);
    float y = bounds.y + head;
    float start = y + c->GetDataSource()->vf_0c0();
    auto rowStyle = scale(c);
    float t = (c->m_a8 & 0x4000000) ? 1 : UnitClamp(focus);
    auto layer = ListOpacity(rowStyle, t + (1 - t) * s.m_00);
    sub_031ac90(&base, &layer);
    DrawListRows(c, win, ctx, base, bounds, {bounds.x, start, w, lineHeight}, focus,
                 current, prior, low, high, item);

    if (current >= low && current <= high && (!(c->m_a8 & 0x800) || c->m_08)) {
        bool below = categories || foot != 0;
        float panelWidth = below ? w : c->m_1c0 ? c->m_1c0 - s.m_250[0] : 0;
        if (panelWidth != 0) {
            Unk_MenuColorXform detail;
            detail.m[7] = 0;
            detail.m[4] = base.m[4];
            auto style = selectorCombine(ctx->m_xform, detail);
            float top = below ? start + rows * lineHeight : y;
            float h = below ? c->m_1c0 - s.m_250[0] : bounds.h - head;
            float gap = below ? s.m_250[1] : s.m_250[0];
            Unk_MenuRect frame(below ? bounds.x : bounds.x + w + gap,
                               below ? top + gap : top, panelWidth, h);
            if (categories) {
                frame.y += gap - 170;
                frame.h -= gap;
            } else if (below) {
                ListGraphic(win, ctx, style, s.m_1a8, frame, 0, 0);
                frame.y += gap;
                frame.h -= gap;
            } else {
                ListGraphic(win, ctx, ListColor(style, s.m_208), s.m_1d8, frame, 0, 0);
                frame.x += gap;
                frame.w -= gap;
            }
            DrawListDetail(c, win, ctx, style, frame, top + h, current, prior);
        }
    }
    if (c->m_a8 & 2) {
        const auto& viewport = ListViewport(ctx);
        float half = viewport.w * 0.5f;
        Unk_MenuRect right(viewport.x + half, viewport.y, half, viewport.h);
        Unk_031cd10Params params;
        SetParams(params, 20);
        ListGraphic(win, ctx, selectorCombine(ctx->m_xform, c->m_198), params, right);
    }
}

// @func 0x003461a0
void Unk_14adce8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    DrawMenuList(this, win, ctx, false, sub_0349470, sub_0345e80, sub_0349540, sub_03496c0,
                 sub_0346130, sub_03460d0, sub_0349800);
}

// @func 0x0034e1f0
void Unk_14ade60::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    DrawMenuList(this, win, ctx, true, sub_03512c0, sub_034ded0, sub_0351390, sub_0351510,
                 sub_034e180, sub_034e120, sub_0351650);
}

int sub_03951d0(void* mgr, void* entry, int index);
int sub_03952a0(void* mgr, void* entry, int index);
int sub_03953f0(void* mgr, uint32_t id);

static Unk_Node376* panelPageRoot(const Unk_MenuColorXform& style, bool vertical)
{
    auto layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0,0,0,0);
    auto root = sub_0302dc0(layout->nodes, vertical ? 0x7e1736b1 : 0x590db485, vertical ? 1 : 2, 0);
    auto node = sub_0302dc0(root, 0xcde9fe39, 0, 0);
    auto blank = panelSprite(node, style, 0);
    Unk_MenuSize size(vertical ? 750 : 180, vertical ? 160 : 270);
    sub_0303050(blank, &size);
    return root;
}

static void panelPageMessage(Control* c, Unk_Node376* root, const Unk_MenuColorXform& style, bool vertical)
{
    Unk_031cd10Params params;
    SetParams(params, 0);
    sub_039c820(g_159b218, ControlPanelIndex(), &params);
    auto body = sub_0302dc0(root, 0xd527915b, vertical ? 1 : 2, 0);
    float width = 300;
    if (params.m_00) {
        auto node = SizedControlNode(body, 0xdf4ecd06, vertical ? 128 : 150, vertical ? 164 : 70);
        auto icon = ListScale(sub_03384d0(c, true, false), vertical ? 2 : 1);
        panelImage(node, icon, params);
        if (vertical) width = 172;
    }
    auto line = SizedControlNode(body, 0x3e4855c7, width, vertical ? 164 : 100);
    auto text = ListScale(style, 0.75f);
    line = sub_0302f30(line, &text, g_15963f0, 0, 1, true, false, false);
    if (vertical) line->inset = Unk_MenuRect(12, 0, 12, 0);
}

static void panelPageTime(Unk_Node376* parent, const Unk_MenuColorXform& style, bool vertical)
{
    auto config = static_cast<const uint8_t*>(sub_0bc4d50(0xd87d886b, 0x4240ef2e, nullptr));
    auto label = sub_0be50f0(&g_1a89460, 0x3945f4f6);
    int total = scoreField<int>(config, 0x48);
    int remaining = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1bc8);
    char text[256];
    sprintf(text, "%s %d/%d", label, total + 1 - remaining, scoreField<int>(config, 0x48));
    auto node = SizedControlNode(parent, vertical ? 0x93e61312 : 0x63f35e57, vertical ? 320 : 300, 28);
    panelText(node, style, text, 0, 1, false);
}

static Unk_HudTexRef panelEntryTexture(void* entry)
{
    auto tex = sub_0af54e0(selectorAt<uint32_t>(entry, 12), 1);
    if (tex.m_index == 0xffffffff) tex = sub_0af54e0(selectorAt<uint32_t>(entry, 12), 0);
    return tex;
}

static void panelPageLevels(Unk_Node376* parent, const Unk_MenuColorXform& style, void* entry, int current, bool vertical)
{
    char text[256], key[32];
    for (int i = 0; i < 3; ++i) {
        auto row = sub_0302dc0(parent, 0x8f1dac5d, 1, 0);
        int target = sub_03951d0(g_159b218, entry, i);
        int number = sub_03953f0(g_159b218, 0) + i + 1;
        sprintf(text, "%d ", number);
        sprintf(key, "icon-%d", i);
        auto id = StringToStringId(key, true);
        bool done = current >= target;
        if (vertical) {
            auto icon = SizedControlNode(row, id, 26, 28);
            auto color = done ? style : ListTint(style, 0);
            panelTexture(icon, color, sub_0af54e0(0xdba4c048, 1));
        } else {
            Unk_MenuColorXform color(style);
            color.m[0] = 0.5f;
            auto icon = SizedControlNode(row, id, 32, 28);
            Unk_031cd10Params params;
            SetParams(params, 2);
            params.m_08[2] = number;
            panelImage(icon, done ? color : ListTint(color, 0xff888888), params);
        }
        auto label = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 8));
        if (vertical) sprintf(text, "%d %s", target, label);
        else if (done) sprintf(text, " %d %s - %s", target, label, sub_0be50f0(&g_1a89460, 0x4a0d5edc));
        else sprintf(text, " %d %s", target, label);
        auto node = SizedControlNode(row, 0xedd6520b, vertical ? 358 : 450, 28);
        panelText(node, done ? style : ListTint(style, 0xff888888), text, 0, 1, true);
    }
}

// @func 0x003628f0
Unk_Layout376* sub_03628f0(Control* c, int page)
{
    auto base = sub_03384d0(c, true, false);
    Unk_MenuColorXform primary(base), secondary(base);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    auto style = c->vf_10(&base);
    auto root = panelPageRoot(style, true);
    if (page != 1) {
        panelPageMessage(c, root, style, true);
        return root->owner;
    }
    auto content = sub_0302dc0(root, 0x590db485, 2, 0);
    auto entry = sub_0395590(g_159b218);
    auto player = sub_03a6f50(g_15c1f80);
    if (!entry) return root->owner;
    int current = selectorAt<int>(player, 0x1bcc);
    style.m[0] = 0.8f;
    int total = sub_03951d0(g_159b218, entry, 2);
    if (current > total) current = total;
    int level = sub_03953f0(g_159b218, 0);
    auto title = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 0));
    char text[256];
    if (level) sprintf(text, "%s %d: %d/%d", title, level + 1, current, total);
    else sprintf(text, "%s: %d/%d", title, current, total);
    SizedControlNode(content, 0x8c345c40, 320, 20);
    panelText(SizedControlNode(content, 0x63f35e57, 320, 28), style, text, 0, 1, true);
    panelPageTime(content, style, true);
    auto tex = panelEntryTexture(entry);
    auto row = sub_0302dc0(content, 0xacf7df4f, 1, 0);
    panelTexture(SizedControlNode(row, 0x1d63916f, 100, 84), style, tex);
    panelPageLevels(sub_0302dc0(row, 0xa1183b6d, 2, 0), style, entry, current, true);
    return root->owner;
}

// @func 0x00364860
Unk_Layout376* sub_0364860(Control* c, int page)
{
    auto base = sub_03384d0(c, true, false);
    auto style = c->vf_10(&base);
    Unk_MenuColorXform primary(style), secondary(style);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    auto root = panelPageRoot(style, false);
    if (page == 0) {
        panelText(SizedControlNode(root, 0xd52f568f, 250, 25), style, "", 1, 1, false);
        auto node = SizedControlNode(root, 0xd52f568f, 250, 100);
        auto texture = g_16e6300.sub_0994640(sub_039c6b0(g_159b218));
        Unk_031cd10Params image;
        SetParams(image, texture ? 3 : 0);
        __builtin_memcpy(image.m_08, &texture, sizeof(texture));
        panelImage(node, style, image);
    } else if (page == 2) {
        auto content = sub_0302dc0(root, 0x590db485, 2, 0);
        auto entry = sub_0395590(g_159b218);
        auto player = sub_03a6f50(g_15c1f80);
        if (!entry) return root->owner;
        int current = selectorAt<int>(player, 0x1bcc);
        style.m[0] = 0.8f;
        panelText(SizedControlNode(content, 0xec23798f, 100, 10), style, "", 1, 1, false);
        auto row = sub_0302dc0(content, 0x8c75507b, 1, 0);
        auto tex = panelEntryTexture(entry);
        panelTexture(SizedControlNode(row, 0x1d63916f, 64, 50), style, tex);
        auto column = sub_0302dc0(row, 0x4df7f765, 2, 0);
        int limit = sub_03952a0(g_159b218, entry, 0);
        if (current > limit) current = limit;
        int total = sub_03952a0(g_159b218, entry, 0);
        auto title = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 0));
        char text[256];
        sprintf(text, "%d/%d %s", current, total, title);
        panelText(SizedControlNode(column, 0x63f35e57, 300, 28), style, text, 0, 1, true);
        panelPageTime(column, style, false);
        panelText(SizedControlNode(content, 0xec23798f, 100, 10), style, "", 1, 1, false);
        panelPageLevels(content, style, entry, current, false);
    } else {
        panelPageMessage(c, root, style, false);
    }
    return root->owner;
}

// @func 0x0035e880
void Unk_14aeb20::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    sub_0bac140(win);
    float left = m_90[0], top = m_90[1], height = m_90[3];
    Unk_HudQuadState state = {};
    state.m_batch = win;
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    float dx = 0.5f + ctx->m_xform.m[8], dy = 0.5f + ctx->m_xform.m[9];
    auto* level = sub_079f680(g_1524a70.field_48, 0x1ad3445f);
    if (!level)
        return;
    auto* table = selectorAt<Unk_MaterialTable*>(level, 0x178);
    uint32_t index = sub_0afe000(table, "general/hud/gallery/Default");
    if (index == 0xffffffff)
        return;
    auto* material = selectorAt<uint8_t*>(table, 8) + size_t(index) * 0x28;
    if (!material)
        return;
    auto size = vf_48(ctx);
    float width;
    if (m_b0)
    {
        width = size.x * 1.5f;
        height = size.y;
        left = (1280 - width) * 0.5f;
        top = (720 - height) * 0.5f;
    }
    else
    {
        left += float(int(dx));
        top += float(int(dy));
        width = height * size.x / size.y;
    }

    Unk_HudQuad quad;
    auto draw = [&](float x, float y, float w, float h, float alpha, void* first, void* second) {
        Unk_HudVec2 start = {x, y}, end = {x + w, y + h};
        Unk_HudVec2 uv0 = {0, 1}, uv1 = {1, 0};
        Unk_Vec4f white = {{1, 1, 1, 1}}, black = {{0, 0, 0, alpha}};
        const auto& color = first ? white : black;
        sub_0af8000(&quad, &start, &end, &color, &color, &uv0, &uv1, &white);
        if (sub_0af9ce0(&state, first, second, nullptr))
        {
            sub_0af9970(&state, &quad, 1);
            sub_0af9ab0(&state, false);
        }
    };
    draw(left, top, width, height, ctx->m_xform.m[4], nullptr, nullptr);
    if (g_16786d0.m_4d0 == 0x6299e3f0 && g_16786d0.m_390)
    {
        if (void* texture = sub_084bac0(&g_16786d0))
            draw(left + 2, top + 2, width - 4, height - 4, 1, material, texture);
    }
}

// [V 0x36d9d0] local views of the module's text and icon records.
struct Unk_036d9d0Text
{
    uint32_t id;
    Unk_NdHudTextBox box;
};
struct Unk_036d9d0Icon
{
    const char* name;
    Unk_HudColorRect rect;
};
static_assert(sizeof(Unk_036d9d0Text) == 0x34 && sizeof(Unk_036d9d0Icon) == 0x28, "menu records");

// @func 0x0036d9d0
void Unk_14aea78::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    Unk_HudQuadState state = {};
    state.m_batch = win;
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
    auto* module = const_cast<void*>(LookupPointerInModule(0x9353ed16, 0x863652c5));
    if (!module)
        return;
    auto* source = static_cast<const Control*>(this)->GetDataSource();
    int index = sub_031e3f0(source, source->vf_000());
    if (index < 0)
        return;
    uint32_t entry = source->vf_078(index, 0);
    auto* item = selectorAt<uint8_t*>(module, 0x48) + size_t(entry) * 0x60;
    Unk_HudVec2 offset = {
        float(int(0.5f + ctx->m_xform.m[8])) + selectorAt<float>(item, 0x1c),
        float(int(0.5f + ctx->m_xform.m[9])) + selectorAt<float>(item, 0x20)
    };
    auto rgba = sub_031aab0(&ctx->m_xform);
    Unk_Vec4f color;
    __builtin_memcpy(color.m, rgba.m, sizeof(color.m));
    for (uint32_t i = 0; i < selectorAt<uint32_t>(item, 0x38); ++i)
    {
        auto* data = selectorAt<uint8_t*>(item, 0x40) + size_t(i) * 0x60;
        sub_0af69d0(win, reinterpret_cast<Unk_NdHudSprite*>(data), &offset, color.m[3]);
    }
    auto* first = selectorAt<Unk_036d9d0Text*>(item, 0x30);
    sub_0af48c0(!win, &first->box, &offset, color.m[3], sub_0be50f0(&g_1a89460, first->id));
    for (uint32_t i = 1; i < selectorAt<uint32_t>(item, 0x28) - 1; ++i)
    {
        auto& line = selectorAt<Unk_036d9d0Text*>(item, 0x30)[i];
        auto box = line.box;
        sub_0af5570(!win, &box, &offset, color.m[3], sub_0be50f0(&g_1a89460, line.id));
    }
    auto* materials = selectorAt<uint8_t*>(module, 0x5e8);
    void* material = sub_0af6920(sub_0af6800(materials + 0x1168));
    for (uint32_t i = 0; i < selectorAt<uint32_t>(item, 0x48); ++i)
    {
        auto& icon = selectorAt<Unk_036d9d0Icon*>(item, 0x50)[i];
        auto* texture = g_16e6300.sub_0994640(icon.name);
        if (!texture || !sub_0af9ce0(&state, material, texture, nullptr))
            continue;
        Unk_HudVec2 uv0 = {0, 0}, uv1 = {1, 1};
        Unk_Vec4f white = {{1, 1, 1, 1}};
        Unk_HudQuad quad;
        sub_0af8320(&quad, &icon.rect, &offset, &color, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1);
        sub_0af9ab0(&state, false);
    }
}

// @func 0x0036dea0
void Unk_14af648::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    auto* source = c->GetDataSource();
    auto* index = c->GetDataSource();
    auto image = source->vf_070(sub_031e3f0(index, index->vf_000()), 0);
    if (image.m_00 && (image.m_00 != 5 || image.m_08[3]))
    {
        float rect[4];
        __builtin_memcpy(rect, ctx->m_00, sizeof(rect));
        sub_031cd10(ctx->m_00, win, &ctx->m_xform, &image, rect, 1, 1);
    }
    float progress[] = {775, 619, 375, 30};
    Unk_031cd10Params bar;
    SetParams(bar, 0x2d);
    bar.m_08[2] = int(m_ac * 10000);
    sub_031cd10(ctx->m_00, win, &ctx->m_xform, &bar, progress, 1, 1);
    Unk_MenuColorXform scale;
    scale.m[0] = 0.75f;
    Unk_MenuColorXform color(scale);
    sub_031ac90(&color, &ctx->m_xform);
    auto label = [&](int id, float x, float y, float width, int a, int b) {
        void* font = ctx->m_00;
        auto* text = c->GetDataSource()->vf_058(id, 1);
        float rect[] = {x, y, width, 25};
        float box[4] = {};
        sub_031c850(font, win, &color, text, rect, a, b, 0, box, false, false, false);
    };
    label(0x2f418450, 1155, 622, 800, 0, 0);
    label(0x5c3cf28f, 400, 675, 750, 2, 1);
    if (m_ac < 0.0001f || m_ac >= 1)
    {
        Unk_MenuColorXform tint;
        SetColor(tint, g_151b7f8.m_18);
        tint.m[0] = 0.4f;
        tint.m[4] = 1;
        Unk_MenuColorXform style(color);
        sub_031ac90(&style, &tint);
        float rect[] = {775, 600, 25, 25};
        Unk_031cd10Params params;
        SetParams(params, 20);
        sub_031cd10(ctx->m_00, win, &style, &params, rect, 1, 1);
    }
    else
        label(0x11e72dd1, 775, 600, 800, 0, 1);
    int state = 0;
    if (sceNetCtlGetState(&state) < 0 || state != 3)
    {
        auto* text = sub_0be50f0(&g_1a89460, 0x88a082af);
        float rect[] = {100, 550, 1000, 75};
        float box[4] = {};
        sub_031c850(ctx->m_00, win, &color, text, rect, 0, 0, 1, box, false, false, false);
    }
}

uint32_t sub_039be20(void* mgr, int level, int index);
void* sub_039bbb0(void* mgr);

static void panelBonusIcons(Unk_Node376* row, int level, const Unk_MenuColorXform& style)
{
    for (int j = 0; j < 3; ++j) {
        uint32_t id = sub_039be20(g_159b218, level, j);
        auto group = sub_04036a0(g_15dd368, 7);
        if (!group || group->count <= 0) continue;
        int n = 0;
        while (n < group->count && group->ids[n] != id) ++n;
        if (n == group->count) continue;
        auto bonus = sub_04034a0(g_15dd368, id);
        if (!bonus) continue;
        auto node = SizedControlNode(row, 0xb9593877, 64, 64);
        auto icon = sub_0403820(g_15dd368, bonus, 0);
        Unk_031cd10Params params;
        SetParams(params, 5);
        __builtin_memcpy(&params.m_08[3], &icon.m_pIcon, sizeof(icon.m_pIcon));
        params.m_1c = icon.m_index;
        panelImage(node, style, params);
    }
}

// @func 0x003657d0
Unk_Layout376* sub_03657d0(Control* c)
{
    auto base = sub_03384d0(c, true, false);
    auto style = c->vf_10(&base);
    auto layout = BeginControlLayout(2);
    layout->inset = layout->nodes->inset = Unk_MenuRect(0,0,0,0);
    auto root = sub_0302dc0(layout->nodes, 0x590db485, 2, 0);
    Unk_MenuColorXform primary(style), secondary(style);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    auto rules = sub_039ba10(g_159b218);
    auto entry = sub_0395590(g_159b218);
    if (!rules || !entry) return layout;
    bool loss = selectorAt<uint8_t>(rules, 0x4c);
    char title[256];
    sprintf(title, "%s:", sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 0)));
    auto header = sub_0302dc0(root, 0x590db485, 1, 0);
    auto tex = panelEntryTexture(entry);
    panelTexture(SizedControlNode(header, 0x1d63916f, 100, 100), style, tex);
    auto column = sub_0302dc0(header, 0x590db485, 2, 0);
    panelText(SizedControlNode(column, 0xbff4c4ed, 520, 64), style, title, 0, 2, false);
    style.m[0] = 0.7f;
    auto caption = SizedControlNode(column, 0xbff4c4ed, 520, 16);
    panelText(caption, style, sub_0be50f0(&g_1a89460, 0x35e47489), 0, 1, false);
    panelSprite(SizedControlNode(root, 0x49dd7056, 520, 20), style, 12);
    if (loss) {
        style.m[0] = 1;
        auto row = sub_0302dc0(root, 0x590db485, 1, 0);
        auto icon = SizedControlNode(row, 0x1d63916f, 100, 100);
        panelTexture(icon, style, sub_0af54e0(0x124eed81, 1));
        sprintf(title, "%s:", sub_0be50f0(&g_1a89460, 0x8d363474));
        panelText(SizedControlNode(row, 0xfacb0546, 520, 100), style, title, 0, 1, false);
    } else {
        auto body = sub_0302dc0(root, 0x590db485, 2, 0);
        sprintf(title, "%s:", sub_0be50f0(&g_1a89460, 0xc4f33337));
        style.m[0] = 1;
        panelText(SizedControlNode(body, 0xfacb0546, 520, 32), style, title, 0, 2, false);
        sprintf(title, "%s:", sub_0be50f0(&g_1a89460, 0x54fff700));
        style.m[0] = 0.7f;
        panelText(SizedControlNode(body, 0xfacb0546, 520, 32), style, title, 0, 1, false);
    }
    sub_03953f0(g_159b218, 0);
    int population = sub_039b1c0(g_159b218);
    auto levels = sub_0302dc0(root, 0x590db485, 2, 0);
    for (int i = loss ? -1 : 0; i < 3; ++i) {
        auto row = sub_0302dc0(levels, 0x590db485, 1, 0);
        int target = sub_03951d0(g_159b218, entry, i < 0 ? 0 : i);
        auto unit = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 8));
        char text[256];
        sprintf(text, i < 0 ? " <%2d %s:" : " %2d %s:", target, unit);
        style.m[0] = 0.9f;
        panelText(SizedControlNode(row, 0xedd6520b, loss ? 400 : 280, 64), style, text, 2, 1, false);
        style.m[0] = 1;
        float rate = selectorAt<float>(rules, 0x20 + (i + 1)*4);
        if (loss) {
            sprintf(text, " -%d%% |POP|", int(100 * rate));
            panelText(SizedControlNode(row, 0xedd6520b, 120, 64), secondary, text, 0, 1, false);
        } else {
            sprintf(text, " %d |POP|", int(population * rate));
            panelText(SizedControlNode(row, 0xedd6520b, 72, 64), primary, text, 0, 1, false);
            panelText(SizedControlNode(row, 0xedd6520b, 16, 64), style, "+", 0, 1, false);
            panelBonusIcons(row, i, style);
        }
    }
    return layout;
}

// @func 0x00366930
Unk_Layout376* sub_0366930(Control* c)
{
    Unk_MenuColorXform base;
    base.m[7] = 0;
    auto style = c->vf_10(&base);
    if (c->m_a8 & 4) {
        Unk_MenuColorXform tint;
        Unk_Vec4 white(_mm_setr_ps(1,1,1,g_1526220));
        sub_031ac90(&style, sub_031aac0(&tint, &white));
    }
    auto layout = BeginControlLayout(2);
    layout->inset = Unk_MenuRect(0,0,0,0);
    if (!sub_03f0420(g_15d5d40)) return layout;
    layout->nodes->inset = Unk_MenuRect(0,0,0,0);
    auto root = sub_0302dc0(layout->nodes, 0x590db485, 2, 0);
    Unk_MenuColorXform primary(style), secondary(style), gray(style);
    sub_031aa60(&primary, sub_0399bb0(g_159b218));
    sub_031aa60(&secondary, sub_0399c20(g_159b218));
    sub_031aa60(&gray, 0xff555555);
    auto entry = sub_0395590(g_159b218);
    auto rules = sub_039ba10(g_159b218);
    bool alternate = c->m_a8 & 2;
    int offset = 0;
    if (alternate) {
        entry = sub_039bbb0(g_159b218);
        if (selectorAt<uint32_t>(g_159b218, 0x120)) offset = -1;
    }
    auto player = sub_03a6f50(g_15c1f80);
    if (!entry) return layout;
    int current = selectorAt<int>(player, 0x1bcc);
    auto divider = [&]() { panelSprite(SizedControlNode(root, 0x49dd7056, 300, 5), style, 12); };
    if (!alternate) {
        style.m[0] = 1;
        auto title = SizedControlNode(root, 0xdc68cc52, 300, 32);
        panelText(title, style, sub_0be50f0(&g_1a89460, 0xbfcec7f1), 0, 1, true);
        divider();
    }
    style.m[0] = 0.8f;
    auto row = sub_0302dc0(root, 0x8c75507b, 1, 0);
    auto tex = panelEntryTexture(entry);
    panelTexture(SizedControlNode(row, 0x1d63916f, 64, 50), style, tex);
    auto column = sub_0302dc0(row, 0x4df7f765, 2, 0);
    int limit = sub_03952a0(g_159b218, entry, offset);
    if (current > limit) current = limit;
    int total = sub_03952a0(g_159b218, entry, offset);
    auto name = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 0));
    char text[256];
    sprintf(text, "%d/%d %s", current, total, name);
    if (alternate) {
        panelText(SizedControlNode(column, 0x63f35e57, 380, 24), style, "", 0, 1, false);
        panelText(SizedControlNode(column, 0x63f35e57, 380, 24), style, text, 0, 1, true);
        sub_0bc4d50(0xd87d886b, 0x4240ef2e, nullptr);
    } else {
        auto settings = static_cast<const uint8_t*>(sub_0bc4d50(0xd87d886b, 0x4240ef2e, nullptr));
        panelText(SizedControlNode(column, 0x63f35e57, 280, 24), style, text, 0, 1, true);
        auto label = sub_0be50f0(&g_1a89460, 0x3945f4f6);
        int days = scoreField<int>(settings, 0x48);
        int remaining = selectorAt<int>(sub_03a6f50(g_15c1f80), 0x1bc8);
        sprintf(text, "%s %d/%d", label, days + 1 - remaining, scoreField<int>(settings, 0x48));
        panelText(SizedControlNode(column, 0x63f35e57, 280, 24), style, text, 0, 1, true);
    }
    if (c->m_a8 & 4) return layout;
    divider();
    for (int i = 0; i < 3; ++i) {
        auto line = sub_0302dc0(root, 0x8f1dac5d, 1, 0);
        int target = sub_03951d0(g_159b218, entry, offset + i);
        int number = sub_03953f0(g_159b218, selectorAt<uint32_t>(entry, 0)) + offset + i + 1;
        sprintf(text, "%d ", number);
        char key[32];
        sprintf(key, "icon-%d", i);
        uint32_t id = StringToStringId(key, true);
        Unk_MenuColorXform small(style);
        small.m[0] = 0.5f;
        auto icon = SizedControlNode(line, id, 32, 28);
        bool done = current >= target;
        Unk_031cd10Params params;
        SetParams(params, 2);
        params.m_08[2] = number;
        panelImage(icon, done ? small : ListTint(small, 0xffaaaaaa), params);
        if (done && !alternate) {
            auto unit = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 8));
            auto result = sub_0be50f0(&g_1a89460, 0x4a0d5edc);
            sprintf(text, " %d %s - %s", target, unit, result);
        } else {
            int pct = 0;
            if (rules) {
                pct = int(100 * selectorAt<float>(rules, 0x24 + 4*i));
                if (selectorAt<int>(rules, 0x1c) != 4) pct = -pct;
            }
            auto unit = sub_0be50f0(&g_1a89460, selectorAt<uint32_t>(entry, 8));
            sprintf(text, " %d %s |POP| %d%%", target, unit, pct);
        }
        auto label = SizedControlNode(line, 0xedd6520b, 330, 28);
        panelText(label, done ? style : ListTint(style, 0xffaaaaaa), text, 0, 1, true);
    }
    return layout;
}

// @func 0x0035f150
void Unk_14ae590::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    uint32_t first = c->GetDataSource()->vf_048();
    uint32_t last = c->GetDataSource()->vf_050();
    auto* source = c->GetDataSource();
    int selected = sub_031e3f0(source, source->vf_000());
    Unk_MenuColorXform base(ctx->m_xform);
    float rect[] = {m_90[0] - 12, m_90[1] - 8, 100, 100};
    for (uint32_t i = first; i <= last; ++i)
    {
        auto image = c->GetDataSource()->vf_070(i, 0);
        const char* text = m_pDataSource ? m_pDataSource->vf_058(i, 0) : "";
        Unk_MenuColorXform color(base);
        if (i == uint32_t(selected))
        {
            float shrink = selected == m_174 ? 0 : (1 - m_178) * 20;
            rect[2] = rect[3] = 120 - shrink;
        }
        else
        {
            Unk_MenuColorXform tint;
            sub_031ac90(&color, sub_031aa60(&tint, 0xff808080));
            float grow = i == uint32_t(m_174) ? (1 - m_178) * 20 : 0;
            rect[2] = rect[3] = 100 + grow;
        }
        auto& language = g_1a89630.m_languages[g_1a89630.m_current[1]];
        float factor = language.m_id == 15 ? 0.55f : 0.8f;
        void* font = ctx->m_00;
        Unk_MenuColorXform scale;
        scale.m[0] = factor;
        Unk_MenuColorXform label(color);
        sub_031ac90(&label, &scale);
        float box[4] = {};
        sub_031c850(font, win, &label, text, rect, 1, 2, 0, box, false, false, false);

        font = ctx->m_00;
        float inner[] = {10 + rect[0], rect[1], rect[2] - 20, rect[3] - 30};
        if (image.m_08[0] || image.m_08[1])
            sub_031cd10(font, win, &color, &image, inner, 1, 1);
        else
        {
            Unk_MenuColorXform small;
            small.m[0] = 0.8f;
            Unk_MenuColorXform style(color);
            sub_031ac90(&style, &small);
            const char* fallback = sub_0be50f0(&g_1a89460, 0xabe1a5ff);
            float empty[4] = {};
            sub_031c850(font, win, &style, fallback, inner, 1, 1, 0, empty, false, false, false);
        }
        auto badge = c->GetDataSource()->vf_070(i, 0x35587809);
        if (badge.m_00 && (badge.m_00 != 5 || badge.m_08[3]))
        {
            float corner[] = {rect[0] + (rect[2] - 16), rect[1] + (rect[3] - 16), 16, 16};
            sub_031cd10(ctx->m_00, win, &ctx->m_xform, &badge, corner, 1, 1);
        }
        rect[0] += rect[2];
    }
}

extern int g_15964f0, g_15964f4; // [V 0x3681c0] last displayed supply counts

// @func 0x003681c0
Unk_Layout376* sub_03681c0(Control* c, float t)
{
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = c->vf_08();
    Unk_MenuColorXform normal(*SetColor(base, g_151b7f8.m_08));
    auto* layout = BeginControlLayout(2);
    layout->inset = Unk_MenuRect(0, 0, 0, 0);
    if (!sub_03f0420(g_15d5d40))
        return layout;
    layout->nodes->inset = Unk_MenuRect(0, 0, 0, 0);
    auto* panel = sub_0302dc0(layout->nodes, 0x590db485, 2, 0);
    Unk_MenuColorXform gain(normal);
    sub_031aa60(&gain, sub_0399bb0(g_159b218));
    Unk_MenuColorXform loss(normal);
    sub_031aa60(&loss, sub_0399c20(g_159b218));
    Unk_MenuColorXform gray(normal);
    sub_031aa60(&gray, 0xff555555);

    int old = selectorAt<int>(g_159b218, 0x40);
    int previous = selectorAt<int>(g_159b218, 0x44);
    float carried = float(previous);
    int converted = selectorAt<int>(g_159b218, 0x48);
    float parts = float(selectorAt<int>(g_159b218, 0x4c));
    int saved = selectorAt<int>(g_159b218, 0x50);
    auto& time = selectorAt<float>(g_159b218, 0x2b8);
    auto& first = selectorAt<float>(g_15d5d40, 0x28);
    auto& second = selectorAt<float>(g_15d5d40, 0x2c);
    float blend = UnitClamp((time - 0.3f) / 0.1f);
    if (!(time < 0.2f))
        parts *= blend * 0.0f + (1 - blend);
    float added = float(converted) * (blend + (1 - blend) * 0.0f);
    float total = carried + added;
    float bonus1 = total * first;
    float bonus2 = total * second;
    float end = UnitClamp((time - 0.7f) / 0.1f);
    int balance = int(float(previous + converted - old + saved) * (end + (1 - end) * 0.0f));
    if (g_15964f4 != int(added))
    {
        g_15964f4 = int(added);
        sub_030f3a0(19);
    }
    float cost = float(old - saved);
    if (g_15964f0 != balance)
    {
        sub_030f3a0(g_15964f0 > balance ? 20 : 19);
        g_15964f0 = balance;
    }
    float difference = total - cost;
    if (t == 0)
    {
        normal.m[0] = gain.m[0] = loss.m[0] = 0.8f;
        auto* row = sub_0302dc0(panel, 0xd527915b, 1, 0);
        auto* labels = sub_0302dc0(row, 0xce9ff35e, 2, 0);
        auto label = [&](uint32_t key, uint32_t sid, float threshold) {
            auto* node = SizedControlNode(labels, key, 300, 24);
            Unk_MenuColorXform color(normal);
            const char* text = threshold == 0 || time > threshold ? sub_0be50f0(&g_1a89460, sid) : "";
            sub_0302f30(node, &color, text, 0, 1, false, false, false);
        };
        label(0xf75aa5f0, 0x239e5e30, 0);
        label(0xf39bb847, 0x3d24b1c6, 0.3f);
        label(0xfed89e9e, 0x06941136, 0.55f);
        label(0xfa198329, 0x76b4b3b6, 0.6f);
        if (first > 1)
            label(0xe45ed32c, 0x52de4a0c, 0.65f);
        if (second > 1)
            label(0xe09fce9b, 0x82b8e906, 0.65f);

        auto* values = sub_0302dc0(row, 0xeb10fe71, 2, 0);
        auto value = [&](const Unk_MenuColorXform& style, const char* format, int n, float threshold) {
            char text[256];
            sprintf(text, format, n);
            auto* node = SizedControlNode(values, threshold == 0 ? 0x3a5cd77d : 0x7e325407, 130, 24);
            panelText(node, style, threshold == 0 || time > threshold ? text : "", 2, 1, false);
        };
        value(normal, "%d |PARTS|", int(parts), 0);
        value(gain, "%d |SUPPLIES|", int(added), 0.3f);
        value(gain, "%d |SUPPLIES|", int(carried), 0.55f);
        value(loss, "-%d |SUPPLIES|", int(cost), 0.6f);
        if (first > 1)
            value(gain, "%d |SUPPLIES|", int(bonus1 - cost - difference), 0.65f);
        if (second > 1)
            value(gain, "%d |SUPPLIES|", int(bonus2 - cost - difference), 0.65f);
        if (time > 0.7f)
        {
            auto* rule = SizedControlNode(panel, 0x49dd7056, 430, 10);
            panelSprite(rule, normal, time > 0.7f ? 12 : 0);
        }
    }
    else
    {
        float h = first > 1 ? 130 : 106;
        if (second > 1)
            h += 24;
        ControlPanelImage(panel, normal, 0x750cea8f, 390, (1 - t) * h, 0);
    }
    float phase = time;
    auto* footer = sub_0302dc0(panel, 0xd527915b, 1, 0);
    if (!(phase > 0.7f))
    {
        panelText(SizedControlNode(footer, 0xfacb0546, 240, 60), normal, "", 0, 1, false);
        return layout;
    }
    const char* title = sub_0be50f0(&g_1a89460, 0x2e6bdb94);
    float ratio = 239 / sub_031ce40(g_158d680 + 0x10, &normal, title, 0, false, false).x;
    auto small = ListScale(normal, 1 < ratio ? 1 : ratio);
    auto* node = SizedControlNode(footer, 0xfacb0546, 240, 60);
    Unk_MenuColorXform copy(small);
    sub_0302f30(node, &copy, sub_0be50f0(&g_1a89460, 0x2e6bdb94), 0, 1, false, false, false);
    normal.m[0] = 0.8f;
    if (difference == difference)
    {
        char text[256];
        sprintf(text, difference > 0 ? "+%d|SUPPLIES|" : "%d|SUPPLIES|", balance);
        auto* amount = SizedControlNode(footer, 0xfacb0546, 190, 60);
        auto color = ListScale(difference < 0 ? loss : (difference == 0 ? normal : gain), 1.5f);
        sub_0302f30(amount, &color, text, 2, 1, false, false, false);
    }
    return layout;
}

// @func 0x0035f7d0
void Unk_14aebc8::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    uint32_t group = selectorAt<uint32_t>(g_158d680, 0x2890);
    float line[] = {64 + m_90[0], 64 + m_90[1], m_90[2] - 64, 8};
    Unk_031cd10Params rule;
    SetParams(rule, 12);
    sub_031cd10(ctx->m_00, win, &ctx->m_xform, &rule, line, 1, 0);
    line[1] += 8;
    line[3] = 40;
    uint32_t index = m_cc;
    bool regular = index < sub_04064f0(g_15dd3b0, group);
    void* font = ctx->m_00;
    auto* title = sub_0be50f0(&g_1a89460, regular ? 0x9eb54405 : 0x8bc712b2);
    float box[4] = {};
    sub_031c850(font, win, &ctx->m_xform, title, line, 0, 1, 0, box, false, false, false);

    float heading[] = {line[0], line[1] - 48, line[2], 40};
    float badge[] = {line[0] - 64, heading[1] - 40, 64, 128};
    float y = line[1] + (line[3] + 2) + 3;
    float icon[] = {line[0] + 3 + 16, y + 16, 90, 90};
    Unk_031cd10Params caption, image, empty;
    SetParams(caption, 0);
    SetParams(image, 0);
    SetParams(empty, 0);
    Unk_MenuColorXform tint;
    // UNRESOLVED: some empty reward paths leave the original caption buffer
    // untouched. Keep it empty on these paths.
    char text[64] = {};
    uint32_t name = 0;
    int level = -1;
    auto texture = [](Unk_031cd10Params& out, Unk_HudTexRef ref) {
        TextureParams(out, ref);
        out.m_08[2] = 0;
    };
    auto boosterIcon = [&](void* booster, uint32_t variant) {
        auto ref = sub_0403820(g_15dd368, booster, variant);
        SetParams(image, 5);
        __builtin_memcpy(&image.m_08[3], &ref.m_pIcon, sizeof(ref.m_pIcon));
        image.m_1c = ref.m_index;
    };
    if (index < sub_04064f0(g_15dd3b0, group))
    {
        if (auto* entry = sub_04066c0(g_15dd3b0, group, index))
        {
            auto* list = selectorAt<void*>(entry, 0x18);
            if (list && selectorAt<int>(list, 0) > 0)
            {
                auto* item = selectorAt<void*>(list, 8);
                int kind = selectorAt<int>(item, 0);
                if (kind == 6 || kind == 8 || kind == 9)
                {
                    uint32_t message = kind == 6 ? 0x035733d4 : (kind == 8 ? 0x611672e3 : 0x165ea1d8);
                    sub_0be5380(&g_1a89460, text, sizeof(text), message, selectorAt<int>(item, 8), 0);
                    texture(caption, sub_0af54e0(kind == 6 ? 0xcbe5f247 : 0x54e55f05, 1));
                    if (kind == 6)
                        sub_031aa60(&tint, 0xff00bfff);
                }
            }
            switch (selectorAt<int>(entry, 4))
            {
            case 1:
            case 4:
            case 5:
                text[0] = 0;
                SetParams(caption, 0);
                texture(image, sub_0af54e0(0x22244423, 1));
                name = 0x12b6c655;
                break;
            case 2:
                if (auto* booster = sub_04034a0(g_15dd368, selectorAt<uint32_t>(entry, 8)))
                {
                    if (selectorAt<uint32_t>(booster, 8))
                        boosterIcon(booster, selectorAt<uint32_t>(entry, 0x10));
                    name = selectorAt<uint32_t>(booster, 4);
                    if (selectorAt<uint32_t>(booster, 8) >= 2)
                        level = selectorAt<int>(entry, 0x10);
                }
                break;
            case 3:
            {
                // Display data only: prefer the variant artwork and its localised label.
                auto* module = const_cast<void*>(LookupPointer(0x9353ed16));
                auto* icons = selectorAt<void*>(module, 0x28);
                uint32_t id = selectorAt<uint32_t>(entry, 8);
                auto* variant = sub_039cea0(id, selectorAt<uint32_t>(entry, 0x10));
                if (variant && selectorAt<uint32_t>(variant, 0x20) &&
                    sub_0af6920(sub_0af6800(static_cast<uint8_t*>(variant) + 0x20)))
                    texture(image, sub_0af6800(static_cast<uint8_t*>(variant) + 0x20));
                else
                {
                    for (auto* p = selectorAt<void*>(icons, 0xa8); p; p = selectorAt<void*>(p, 0xd0))
                        if (selectorAt<uint32_t>(p, 8) == id)
                            texture(image, sub_0af6720(selectorAt<const char*>(p, 0x30), 0));
                }
                if (variant)
                    name = selectorAt<uint32_t>(variant, 0);
                if (!name)
                    if (auto* fallback = sub_06be9d0(id))
                        __builtin_memcpy(&name, fallback->pad_00 + 4, sizeof(name));
                break;
            }
            case 7:
                texture(image, sub_0af54e0(0x563515cf, 1));
                name = 0x4fd67081;
                break;
            }
        }
    }
    else
    {
        int slot = int(index - sub_04064f0(g_15dd3b0, 0));
        int type = selectorAt<int>(g_159b218, 0x370 + slot * 4);
        if (type == 0)
        {
            sub_0be5380(&g_1a89460, text, sizeof(text), 0x08b62320, selectorAt<int>(g_159b218, 0x120), 0);
            if (sub_039bbb0(g_159b218))
                texture(caption, sub_0af54e0(selectorAt<uint32_t>(sub_039bbb0(g_159b218), 0xc), 1));
            if (caption.m_1c == -1)
                texture(caption, sub_0af54e0(selectorAt<uint32_t>(sub_039bbb0(g_159b218), 0xc), 0));
        }
        else if (type == 1)
        {
            sub_0be5380(&g_1a89460, text, sizeof(text), 0xccd1583f,
                        selectorAt<int>(g_159b218, 0x390 + slot * 4), 0);
            texture(caption, sub_0af54e0(0x54e55f05, 1));
            Unk_Vec4 color(_mm_loadu_ps(sub_039a0b0(g_159b218)));
            sub_031aac0(&tint, &color);
        }
        if (auto* booster = sub_04034a0(g_15dd368, selectorAt<uint32_t>(g_159b218, 0x350 + slot * 4)))
        {
            if (selectorAt<uint32_t>(booster, 8))
                boosterIcon(booster, 0);
            name = selectorAt<uint32_t>(booster, 4);
        }
    }

    if (text[0])
    {
        font = ctx->m_00;
        auto header = ListScale(ctx->m_xform, 1.2f);
        sub_031c850(font, win, &header, text, heading, 0, 1, 0, box, false, false, false);
        font = ctx->m_00;
        auto color = ListScale(ctx->m_xform, 2);
        sub_031ac90(&color, &tint);
        sub_031cd10(font, win, &color, &caption, badge, 1, 1);
    }
    float label[] = {line[0] + 128, y, 384, 122};
    auto* description = sub_0be50f0(&g_1a89460, name);
    if (level == -1)
        snprintf(text, sizeof(text), "%s", description);
    else
        snprintf(text, sizeof(text), "%s %i", description, level + 1);
    float grow = (m_d0 - 1) * 0.5f;
    float dx = icon[2] * grow, dy = icon[3] * grow;
    icon[0] -= dx;
    icon[1] -= dy;
    icon[2] += dx + dx;
    icon[3] += dy + dy;
    float alpha = 1 / (m_d0 * m_d0);
    if (alpha >= 1)
        sub_031c850(ctx->m_00, win, &ctx->m_xform, text, label, 0, 1, 0, box, false, true, false);
    // The second image is always empty. Its original rectangle has no initialising stores.
    float unused[4] = {};
    for (int i = 0; i < 2; ++i)
    {
        font = ctx->m_00;
        Unk_MenuColorXform layer;
        Unk_Vec4f rgba = {{1, 1, 1, alpha}};
        SetColor(layer, rgba)->m[0] = 4 * m_d0;
        Unk_MenuColorXform color(ctx->m_xform);
        sub_031ac90(&color, &layer);
        sub_031cd10(font, win, &color, i ? &empty : &image, i ? unused : icon, 1, 1);
    }
}

extern int g_15964fc, g_15964f8, g_1596508, g_1596504, g_1596500;

static inline void ControlCountChange(int& previous, uint32_t& stamp, int value, int sound)
{
    if (previous != value)
    {
        previous = value;
        stamp = g_156a480->field_130;
        sub_030f3a0(sound);
    }
}

static inline float ControlCountScale(uint32_t stamp)
{
    float t = UnitClamp(float(int32_t(g_156a480->field_130 - stamp)) / 300.0f / 0.1f);
    return t + (1 - t) * 2;
}

static inline void ControlPanelRGB(Unk_MenuColorXform& color, const float* rgb)
{
    uint32_t packed = 0xff000000 | uint32_t(int(255 * rgb[0])) << 16 |
                      (uint32_t(int(255 * rgb[1])) & 255) << 8 | (uint32_t(int(255 * rgb[2])) & 255);
    sub_031aa60(&color, packed);
}

// @func 0x00369530
Unk_Layout376* sub_0369530(Control* c)
{
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto base = c->vf_08();
    Unk_MenuColorXform color(*SetColor(base, g_151b7f8.m_08));
    auto* panel = ControlPanelRoot(1);
    ControlPanelImage(panel, color, 0x49dd7056, 10, 500, 11);
    auto* changes = sub_0302dc0(panel, 0x3e4855c7, 2, 0);
    SizedControlNode(changes, 0x750cea8f, 60, 136);
    auto* content = sub_0302dc0(panel, 0x3e4855c7, 2, 0);
    sub_039b1c0(g_159b218);
    const Control* view = c;
    auto get = [&](uint32_t key) { return int(view->GetDataSource()->vf_078(0, key)); };
    int total = get(0x2db91bf3);
    int first = get(0x6c9b8a98);
    int third = get(0x7a5a38b9);
    int second = get(0xd7f27701);
    int delta2 = get(0x1ab05900);
    int delta3 = get(0xa1c9f69d);
    int delta1 = get(0x42f29dd2);
    int added = get(0xac86963a);
    int lost = get(0xdb45d0c3);
    int delta = get(0xe4e3f13d);
    static uint32_t stampAdded, stampLost, stamp1, stamp2, stamp3;
    ControlCountChange(g_15964fc, stampAdded, added, 21);
    ControlCountChange(g_15964f8, stampLost, lost, 22);
    ControlCountChange(g_1596508, stamp1, delta1, 21);
    ControlCountChange(g_1596504, stamp3, delta3, 22);
    ControlCountChange(g_1596500, stamp2, delta2, 22);

    auto* header = sub_0302dc0(content, 0x3e4855c7, 1, 0);
    auto* label = SizedControlNode(header, 0x062c491f, 300, 60);
    Unk_MenuColorXform title(color);
    const char* text = sub_0be50f0(&g_1a89460, delta < 0 ? 0x9e88b57f : 0x61d7c745);
    sub_0302f30(label, &title, text, 0, 1, false, false, true);
    char number[256];
    if (delta < 0)
    {
        Unk_Vec4 rgba(_mm_loadu_ps(sub_039a070(g_159b218)));
        sub_031aac0(&color, &rgba);
        sprintf(number, "-%d", lost);
    }
    else
    {
        ControlPanelRGB(color, sub_039a0b0(g_159b218));
        sprintf(number, delta ? "+%d" : "%d", added);
    }
    auto* count = SizedControlNode(header, 0x062c491f, 40, 60);
    auto scale = ListScale(color, ControlCountScale(delta < 0 ? stampLost : stampAdded));
    sub_0302f30(count, &scale, number, 1, 1, false, false, true);
    auto* badge = SizedControlNode(header, 0x062c491f, 40, 60);
    Unk_MenuColorXform badgeColor(color);
    Unk_Image376 icon;
    TextureParams(icon.params, sub_0af54e0(0x6452ad67, 1));
    icon.params.m_08[2] = 0;
    sub_0302e70(badge, &badgeColor, icon, 0, 1);

    base = sub_03384d0(c, true, false);
    color = c->vf_10(&base);
    panelText(SizedControlNode(content, 0x750cea8f, 320, 20), color, "", 0, 0, false);
    char line[64];
    color.m[0] = 0.9f;
    sub_0be5380(&g_1a89460, line, sizeof(line), 0x5f96cf82, total, 0);
    panelText(SizedControlNode(content, 0x062c491f, 320, 40), color, line, 0, 0, false);
    auto* row = sub_0302dc0(content, 0x9a984864, 1, 0);
    auto* column = sub_0302dc0(row, 0x6573042d, 2, 0);
    panelText(SizedControlNode(column, 0x750cea8f, 180, 16), color, "", 0, 0, false);
    auto stat = [&](const float* rgb, uint32_t key, int value, int change, const uint32_t& stamp) {
        ControlPanelRGB(color, rgb);
        sub_0be5380(&g_1a89460, line, sizeof(line), key, value, 0);
        panelText(SizedControlNode(column, 0x062c491f, 180, 40), color, line, 0, 1, false);
        if (change)
            sprintf(line, change > 0 ? "+%d" : "%d", change);
        else
            strcpy(line, " ");
        auto* node = SizedControlNode(changes, 0x6654dd90, 60, 40);
        auto style = ListScale(color, ControlCountScale(stamp));
        sub_0302f30(node, &style, line, 1, 1, false, false, false);
    };
    stat(sub_039a0b0(g_159b218), 0xc2f1310b, first, delta1, stamp1);
    stat(sub_039a090(g_159b218), 0x91778c35, second, delta2, stamp2);
    // [V 0x369530] the third counter uses the loss time, even though its own stamp is updated.
    stat(sub_039a070(g_159b218), 0xf8ff0228, third, delta3, stampLost);
    auto* graphic = SizedControlNode(row, 0xd65fd1d2, 160, 160);
    Unk_MenuColorXform tint(color);
    icon.params = view->GetDataSource()->vf_070(0, 0);
    sub_0302e70(graphic, &tint, icon, 1, 1)->inset = Unk_MenuRect(0, 0, 0, 0);
    panelText(SizedControlNode(content, 0x750cea8f, 400, 48), color, "", 0, 1, false);

    int size = selectorAt<int>(g_159b218, 0x3b4);
    if (size)
    {
        float progress = float(size) * selectorAt<float>(g_159b218, 0x2c0);
        float rounded = floorf(progress);
        if (!(0.5f > progress - rounded))
            rounded = __builtin_ceilf(progress);
        int end = int(rounded);
        for (int i = end > 5 ? end - 5 : 0; i < end; ++i)
        {
            int id = selectorAt<int>(g_159b218, 0x3b8 + 4 * i);
            const char* name = sub_03a7d50(g_15c1f80, id);
            char message[256];
            sub_0be51e0(&g_1a89460, message, sizeof(message), 0xca28004d, name, nullptr, nullptr);
            ControlPanelRGB(color, sub_039a0b0(g_159b218));
            auto* node = SizedControlNode(content, 0x89e96364, 400, 30);
            auto small = ListScale(color, 0.75f);
            sub_0302f30(node, &small, message, 1, 1, true, false, false);
        }
    }
    return panel->owner;
}

// @func 0x00356250
void Unk_14ae928::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    int last = c->GetDataSource()->vf_050();
    auto* source = c->GetDataSource();
    int selected = sub_031e3f0(source, source->vf_000());
    int columns = c->GetDataSource()->vf_130();
    int rows = (last + columns) / columns;
    int limit = m_80->m_18;
    int visible = rows < limit ? rows : limit;
    auto cell = c->GetDataSource()->vf_100(0, 0);
    int align[2];
    __builtin_memcpy(align, cell.m_00, sizeof(align));
    float header = sub_0355df0(c, ctx);
    Unk_MenuRect frame(m_90[0], m_90[1], m_90[2], m_90[3]);
    Unk_031cd10Params params;
    SetParams(params, 0x2f);
    ListGraphic(win, ctx, ctx->m_xform, params, frame);
    frame = ListExpand(frame, -8, -8);
    Unk_MenuRect title(frame.x, frame.y, frame.w, header);
    Unk_MenuRect desc(frame.x, frame.y + header, frame.w, header != 0 ? header : 40);
    Unk_MenuRect grid(desc);
    if (!(m_a8 & 1)) grid.y += desc.h;
    grid.h = float(visible) * cell.m_18;
    Unk_MenuRect footer(grid.x, grid.y + grid.h, grid.w, float(m_80->m_66));
    ListTint(ctx->m_xform, c->GetDataSource()->vf_140());
    auto style = vf_10(&ctx->m_xform);
    ListText(win, ctx, style, title, sub_03382b0(this), 1, 1);
    if (rows > limit) {
        Unk_MenuRect scroll(grid.x, grid.y, 12, grid.h);
        grid.x += 12;
        grid.x += 10;
        grid.w -= 22;
        SetParams(params, 13);
        params.m_08[2] = (uint32_t(limit * 65535 / rows) << 16)
                       | uint32_t(int64_t((float(m_ac) + m_b0) * 65535 / float(rows)));
        ListGraphic(win, ctx, ctx->m_xform, params, scroll);
    }

    float offset = float(m_ac) + m_b0;
    SetControlClip(ctx, &grid);
    float clipTop = float(uint32_t(int64_t(float(int(0.5f + ctx->m_xform.m[9])) + grid.y)));
    float clipEnd = clipTop + grid.h;
    Unk_MenuColorXform overlay;
    overlay.m[4] = sub_03384d0(this, false, true).m[4];
    selectorCombine(ctx->m_xform, overlay);
    auto highlight = [&](const Unk_MenuRect& area, uint32_t packed) {
        auto color = ListTint(ctx->m_xform, packed);
        SetParams(params, 0x34);
        params.m_08[3] = g_151b7f8.m_d4[0];
        params.m_18 = g_151b7f8.m_d4[1];
        params.m_1c = g_151b7f8.m_d4[2];
        ListGraphic(win, ctx, color, params, area);
    };
    auto edge = [&](const Unk_MenuRect& area, int side) {
        auto black = ListTint(ctx->m_xform, 0xff000000);
        SetParams(params, 0x30);
        params.m_08[2] = side << 24;
        ListGraphic(win, ctx, black, params, area);
    };
    float y = grid.y - offset * cell.m_18;
    for (int row = 0; row < rows; ++row) {
        float current = y;
        y += cell.m_18;
        if (current > clipEnd || clipTop > y) continue;
        Unk_MenuRect r(grid.x, current, cell.m_14, cell.m_18);
        for (int col = 0; col < columns; ++col, r.x += r.w) {
            int index = row * columns + col;
            bool chosen = index == selected;
            if (chosen) highlight(r, 0xff959595);
            float pad = r.w > 128 ? 16 : 8;
            edge({r.x, r.y, pad, r.h}, 1);
            edge({r.x + (r.w - pad), r.y, pad, r.h}, 3);
            edge({r.x, r.y, r.w, pad}, 0);
            edge({r.x, r.y + (r.h - pad), r.w, pad}, 2);
            if (index > last) {
                edge(r, 0);
                continue;
            }
            auto tint = ListTint(ctx->m_xform, chosen ? 0xffffffff : 0xff808080);
            auto inner = ListExpand(r, -pad, -pad);
            auto image = c->GetDataSource()->vf_070(index, 0);
            if (selectorIcon(image)) {
                auto color = ListTint(ctx->m_xform, image.m_00 == 0x1e || chosen ? 0xffffffff : 0xff808080);
                if (image.m_00 == 0x1e) {
                    if (chosen) {
                        auto outline = image;
                        outline.m_24 = -1;
                        ListGraphic(win, ctx, color, outline, ListExpand(r, 1, 1));
                    }
                    ListGraphic(win, ctx, color, image, ListExpand(r, -2, -2));
                } else {
                    ListGraphic(win, ctx, tint, image, inner);
                }
            } else {
                auto* text = c->GetDataSource()->vf_058(index, 1);
                float width = sub_031ce40(ctx->m_00, &ctx->m_xform, text, 0, false, false).x;
                float ratio = (r.w - 15) / width;
                float scale = !(ratio <= 1) ? 1 : (ratio >= 0 ? ratio : 0);
                uint32_t packed = c->GetDataSource()->vf_060(index, 1);
                auto color = ListTint(ListScale(ctx->m_xform, scale), packed);
                ListText(win, ctx, color, r, text, align[0], align[1], true);
            }
            auto badge = c->GetDataSource()->vf_070(index, 0xec532cbb);
            if (selectorIcon(badge)) {
                ListGraphic(win, ctx, ctx->m_xform, badge,
                            {r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.5f, r.h * 0.5f});
            }
            Unk_MenuRect pos(r.x + (r.w - 60), r.y + (r.h - 60), 40, 40);
            badge = c->GetDataSource()->vf_070(index, 0x5095aa91);
            if (selectorIcon(badge)) ListGraphic(win, ctx, tint, badge, pos);
            pos.x -= 42;
            badge = c->GetDataSource()->vf_070(index, 0x5454b726);
            if (selectorIcon(badge)) ListGraphic(win, ctx, tint, badge, pos);
            badge = c->GetDataSource()->vf_070(index, 0xbb36238e);
            if (selectorIcon(badge)) {
                ListGraphic(win, ctx, tint, badge, {inner.x + (inner.w - 52), inner.y + 4, 48, 48});
            }
        }
    }

    g_181e640 = false;
    if (m_88 && sub_02f6c20(m_88) == m_id) {
        if (!(m_a8 & 1)) {
            auto* text = c->GetDataSource()->vf_058(selected, 0);
            if (text && *text) ListText(win, ctx, style, desc, text, 1, 0);
        }
        auto small = ListScale(ctx->m_xform, 0.75f);
        float box[4]{};
        auto* text = c->GetDataSource()->vf_058(selected, 3);
        if (text && *text) {
            sub_031c850(ctx->m_00, win, &small, text, &footer.x, 1, 0, 1, box, false, false, false);
        }
        text = c->GetDataSource()->vf_058(selected, 4);
        sub_031c850(ctx->m_00, win, &small, text, &footer.x, 1, 0, 1, box, false, false, false);
    }
    highlight(grid, 0x80808080);
}

// @func 0x00358e90
void Unk_14ae000::Draw(Unk_WindowContext* win, const Unk_MenuDrawCtx* ctx)
{
    const Control* c = this;
    const char* title = sub_03382b0(this);
    if (!title || !*title) return;
    float widths[] = {m_174, m_178};
    auto* layout = sub_035a0d0(this);
    Unk_MenuSize origin(m_90[0], m_90[1]), available(m_90[2], 0);
    layout = sub_0301430(layout, ctx, &origin, &available);
    const uint32_t ids[] = {0xa6c0aaa8, 0xd65fd1d2};
    Unk_MenuRect rects[2];
    Unk_031cd10Params params;
    for (int i = 0; i < 2; ++i) {
        rects[i] = sub_0302d70(layout, ids[i])->rect;
        if (widths[i] > 20) {
            Unk_MenuColorXform tint;
            tint.m[4] = (i ? m_10c : m_b0).sub_031aec0(true).m[4] * 0.05f;
            auto color = selectorCombine(ctx->m_xform, tint);
            SetParams(params, 0x1e);
            ListGraphic(win, ctx, color, params, rects[i]);
        }
    }
    sub_0302950(layout, win, ctx);
    Unk_031cd10Params mark;
    TextureParams(mark, sub_0af54e0(0x658daf73, 0));
    mark.m_08[2] = 0;
    uint32_t counts[] = {c->GetDataSource()->vf_078(0, 0xbedebbb3),
                         c->GetDataSource()->vf_078(1, 0xbedebbb3)};
    uint32_t selected = c->GetDataSource()->vf_078(0, 0x7bc431fb);
    auto base = sub_03384d0(this, false, true);
    Unk_MenuColorXform overlay;
    overlay.m[7] = 0;
    auto marks = selectorCombine(base, overlay);
    for (int i = 0; i < 2; ++i) {
        if (!(widths[i] > 20)) continue;
        auto strip = ListExpand(rects[i], -14, -2);
        auto text = ListExpand(strip, -3, -3);
        auto& style = sub_0302d70(layout, ids[i])->style;
        auto color = selectorCombine(ctx->m_xform, style);
        float box[4]{};
        auto* label = c->GetDataSource()->vf_058(i, 0);
        sub_031c850(ctx->m_00, win, &color, label, &text.x, 0, 0, 1, box, false, false, false);
        text.y += 30;
        auto small = selectorCombine(ListScale(ctx->m_xform, 0.5f), style);
        label = c->GetDataSource()->vf_058(i, 3);
        sub_031c850(ctx->m_00, win, &small, label, &text.x, 0, 0, 1, box, false, false, false);
        strip.y += strip.h - 30;
        strip.h = 30;
        auto bg = ListTint(ctx->m_xform, 0x50000000);
        SetParams(params, 31);
        ListGraphic(win, ctx, bg, params, strip);
        if (!counts[i]) continue;
        float step = strip.w / 10;
        float x = strip.x;
        for (uint32_t j = 0; j < counts[i]; ++j, x += step) {
            Unk_MenuRect cell(x + 2, strip.y + 2, step - 4, strip.h - 4);
            if (!j && selected == uint32_t(i)) {
                auto tint = ListTint(ctx->m_xform, 0x60000000);
                TextureParams(params, sub_0af54e0(0xff48ddb5, 1));
                params.m_08[2] = 0;
                ListGraphic(win, ctx, tint, params, cell, 0, 1);
            }
            auto fg = selectorCombine(ctx->m_xform, marks);
            ListGraphic(win, ctx, fg, mark, cell, 0, 1);
        }
    }
}
