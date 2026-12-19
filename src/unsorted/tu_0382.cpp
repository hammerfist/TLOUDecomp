// TU 382, 0x31aff0..0x31e10f, 58 functions. No source path, only an inline
// hud-draw-queue.h assertion. Menu renderer [I] at g_158d680 + 0x10 (TU 380).
// The material cache starts at +0x68. +0x60 holds TU 375's treasure scene.
// Roles and offset views below are inferred from the referenced instructions.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "unk/corelib-memory.h"
#include <string.h>
#include "unk/assert.h"
#include "unk/game-menu.h"
#include "unk/menu-host.h"
#include "unk/game-net.h"
#include "unk/game-hud.h"
#include "unk/level.h"
#include "unk/ndlib-gui.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"
#include "unk/text.h"
#include "unk/render.h"

template<class T> static inline T& field(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

static inline uint8_t* scene(void* p) { return field<uint8_t*>(p, 0x60); }

static inline void initCameraFields(uint8_t* q)
{
    field<float>(q, 0) = __FLT_MAX__;
    field<int>(q, 4) = 0;
    q[0x20] = q[0x21] = q[0x23] = q[0x24] = q[0x26] = 0;
    q[0x25] = 1;
    field<Unk_Vec4f>(q, 0x28) = {{-1,-1,1,1}};
    field<Unk_Vec4f>(q, 0x10) = {{1,1,0,0}};
}

inline void* operator new(size_t, void* p) noexcept { return p; }

// @func 0x0031aff0
void sub_031aff0(void* p)
{
    field<float>(p, 0x10) = 2.f / g_179f820.field_08;
    field<float>(p, 0x14) = (2.f / g_179f820.field_0c) * field<float>(&g_179f820, 0x10);
    memset(&field<char>(p, 0x68), 0, 0xd0);
    uint8_t* q = (uint8_t*)::operator new(0x1740);
    memset(q, 0, 0x1740);
    field<void*>(q, 0) = vt_14a7f00 + 0x10;
    field<const char*>(q, 0x20) = "";
    q[0x50] = 1;
    field<int>(q, 0x58) = -1;
    field<Unk_Vec4f>(q, 0x5c) = {{0,0,0,1}};
    sub_0a607a0(q + 0x340);
    initCameraFields(q + 0x13b0);
    initCameraFields(q + 0x1640);
    field<int>(q, 0x1688) = 0;
    new (q + 0x16c0) Unk_CBufferPool;
    memset(q + 0x1708, 0, 32);
    field<uint8_t*>(p, 0x60) = q;
    sub_02fcc20(q);
    sub_03729b0(g_15965c0);
    field<int>(p, 0x140) = 0;
    memset(&field<char>(p, 0x188), 0, 512);
    field<Unk_Vec4f>(p, 0x20) = {{1,0,0,0}};
    field<Unk_Vec4f>(p, 0x30) = {{0,1,0,0}};
    field<Unk_Vec4f>(p, 0x40) = {{0,0,1,0}};
    field<Unk_Vec4f>(p, 0x50) = {{0,0,0,1}};
    field<void*>(p, 0x138) = nullptr;
}

static inline void pushMarker(uint32_t type)
{
    auto* item = (Unk_HudDrawItem*)g_181db90.m_arena.Allocate(0x18, 0x10);
    RECON_ASSERTF(item, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h",
                  "PushItem", 204, "HudDrawQueue is out of space");
    *(Unk_HudListNode*)item = {nullptr, nullptr};
    item->m_type = type;
    auto* last = g_181db90.m_list.m_prev;
    item->m_next = last->m_next;
    item->m_prev = last;
    last->m_next->m_prev = item;
    item->m_prev->m_next = item;
}

static inline void* material(Unk_MaterialTable* table, uint32_t i)
{
    return i == 0xffffffffu ? nullptr : (uint8_t*)table->entries + size_t(i) * 0x28;
}

static inline void* logo(Unk_MaterialTable* table)
{
    char name[256];
    const char* base = "general/menu/menu-logo";
    snprintf(name, sizeof(name), "%s/%s", base, g_1a89630.m_languages[g_1a89630.m_current[1]].field_20);
    name[255] = 0;
    void* m = material(table, sub_0afe000(table, name));
    if (m) return m;
    snprintf(name, sizeof(name), "%s/default", base);
    name[255] = 0;
    return material(table, sub_0afe000(table, name));
}

// @func 0x0031b2e0
void sub_031b2e0(void* p, Unk_WindowContext* win, void* ctx)
{
    field<void*>(p, 0x138) = ctx;
    field<Unk_Vec4f>(p, 0) = {{0,0,1280,720}};
    field<uint64_t>(p, 0x10) = 0x3b360b613acccccdULL;
    sub_0ba9d30(0xa74);
    sub_0ba9d30(0x183c);
    sub_0ba9ca0(0);
    sub_0ba9cf0(2.f);
    if (win) sub_0ba6370(g_1a7bc48, win);
    else pushMarker(0x3040);

    auto slot = [p](size_t offset) -> void*& { return field<void*>(p, offset); };
    Level* level = sub_079f680(Unk_GetLevelMgr(), 0xd006e7b5);
    auto* table = level ? field<Unk_MaterialTable*>(level, 0x178) : nullptr;
    bool cached = slot(0x68) != nullptr;
    if (level && sub_079bb70(level))
    {
        slot(0x68) = logo(table);
        if (!cached)
        {
            auto lookup = [table](uint32_t id) { return material(table, sub_0afe0f0(table, id)); };
            slot(0x118) = lookup(0x6fbf4cc7);
            slot(0x70)  = lookup(0x5472cccd);
            slot(0x88)  = lookup(0x7c90341a);
            slot(0x128) = lookup(0x2d1f1563);
            slot(0x90)  = lookup(0x6a5b1077);
            slot(0x130) = lookup(0xfcffa4c9);
            slot(0x98)  = lookup(0x48e10acd);
            slot(0xa0)  = lookup(0x23f3e3f4);
            slot(0x110) = lookup(0x75b7cb9a);
        }
    }
    else if (cached)
    {
        // +0x130 is deliberately left alone (0x31b6a8..0x31b6dd).
        slot(0x68) = slot(0x70) = slot(0x128) = nullptr;
        memset(&slot(0x88), 0, 32);
        memset(&slot(0x110), 0, 16);
    }

    level = sub_079f680(Unk_GetLevelMgr(), 0x1ad3445f);
    table = level ? field<Unk_MaterialTable*>(level, 0x178) : nullptr;
    cached = slot(0x80) != nullptr;
    if (level && sub_079bb70(level) && table)
    {
        if (!cached)
        {
            auto lookup = [table](const char* name) { return material(table, sub_0afe000(table, name)); };
            slot(0x78) = lookup(g_10cb27b);
            slot(0xb8) = lookup(g_10cb29a);
            slot(0xc0) = lookup(g_10cb2b9);
            slot(0xc8) = lookup(g_10cb2da);
            slot(0x80) = lookup(g_10cb2fe);
            slot(0xd8) = lookup(g_10cb326);
            slot(0xd0) = lookup(g_10cb353);
            slot(0xe8) = lookup(g_10cb381);
            slot(0xe0) = lookup(g_10cb3a8);
            slot(0xf0) = lookup(g_10cb3cc);
            slot(0xa8) = lookup(g_10cb3f3);
            slot(0xf8) = lookup(g_10cb40f);
            slot(0x108) = lookup(g_10cb430);
            slot(0x120) = lookup(g_10cb44c);
        }
    }
    else if (cached)
    {
        slot(0x78) = slot(0x80) = slot(0xa8) = slot(0x108) = slot(0x120) = nullptr;
        memset(&slot(0xb8), 0, 0x48);
    }

    level = sub_079f680(Unk_GetLevelMgr(), 0x4240ef2e);
    cached = slot(0x100) != nullptr;
    if (table && level && sub_079bb70(level))
    {
        if (!cached) slot(0x100) = material(table, sub_0afe0f0(table, 0x836ef39d));
    }
    else if (cached) slot(0x100) = nullptr;

    sub_02fe610(scene(p));
    sub_0373210(g_15965c0);
    sub_031bb80(p);
}

// @func 0x0031bb80
void sub_031bb80(void* p)
{
    int& state = field<int>(p, 0x140);
    if (state == 2) return;
    char* pending = &field<char>(p, 0x288);
    if (field<int>(p, 0x388)-- <= 1) *pending = 0;
    // Q14: the current-name address is formed after the pending reset (0x31bbba).
    char* current = &field<char>(p, 0x188);
    if (!strcmp(pending, current)) return;
    auto& texture = field<Unk_TextureMap>(p, 0x148);
    if (texture.m_valid) sub_0afa960(&texture, 1);
    state = 0;
    *current = 0;
    if (*pending)
    {
        state = 2;
        strncpy(current, pending, 256);
        current[255] = 0;
        texture.Create(current);
        field<void*>(p, 0x168) = g_1a39238;
        field<bool>(p, 0x178) = true;
        state = 3;
    }
}

// @func 0x0031bc70
void sub_031bc70(void*, Unk_WindowContext* win)
{
    if (win)
    {
        sub_0bac140(win);
        sub_0ba6370(g_1a7bc48, win);
    }
    else
    {
        pushMarker(0x3045);
        pushMarker(0x3040);
    }
}

// @func 0x0031be30
void sub_031be30(void*) {} // Single ret in the image.

// @func 0x0031be40
void sub_031be40(void* p, const char* name, bool b, uint32_t c, uint32_t d,
                 float f0, float f1, float f2, float f3)
{
    if (name && *name) sub_02fd9d0(scene(p), name, b, c, d, f0, f1, f2, f3);
    else sub_02fdb60(scene(p), b);
}

// @func 0x0031be70
void sub_031be70(void* p)
{
    sub_02fdc90(scene(p));
}

// @func 0x0031be80
void sub_031be80(void* p)
{
    sub_02fe380(scene(p));
}

// @func 0x0031be90
void sub_031be90(void* p)
{
    sub_02fe450(scene(p));
}

// @func 0x0031bea0
void sub_031bea0(void* p)
{
    sub_02fe590(scene(p));
}

// @func 0x0031beb0
void sub_031beb0(void* p)
{
    sub_02fe5d0(scene(p));
}

// @func 0x0031bec0
void sub_031bec0(void* p)
{
    sub_02fe540(scene(p));
}

// @func 0x0031bed0
bool sub_031bed0(void* p)
{
    return field<float>(scene(p), 0x1e4) != 0.f;
}

// @func 0x0031bef0
bool sub_031bef0(void* p)
{
    return field<float>(scene(p), 0x1f0) == field<float>(field<void*>(scene(p), 0x16b8), 0x510);
}

// @func 0x0031bf20
bool sub_031bf20(void* p)
{
    return field<float>(scene(p), 0x1f0) == 1.f;
}

// @func 0x0031bf40
bool sub_031bf40(void* p)
{
    return field<float>(scene(p), 0x1fc) != field<float>(scene(p), 0x200);
}

// @func 0x0031bf60
bool sub_031bf60(void* p)
{
    return field<float>(scene(p), 0x208) != field<float>(scene(p), 0x20c);
}

// @func 0x0031bf80
bool sub_031bf80(void* p)
{
    return field<float>(scene(p), 0x208) == 0.f;
}

// @func 0x0031bfa0
bool sub_031bfa0(void* p)
{
    return field<float>(scene(p), 0x208) == 3.14159274f;
}

// @func 0x0031bfc0
void sub_031bfc0(void* p)
{
    sub_0300e70(scene(p));
}

// @func 0x0031bfd0
bool sub_031bfd0(void* p)
{
    return sub_0300f40(scene(p));
}

// @func 0x0031bfe0
void sub_031bfe0(void* p, void* settings)
{
    field<void*>(scene(p), 0x16b8) = settings;
}

// @func 0x0031bff0
bool sub_031bff0(void* p)
{
    return sub_0300f50(scene(p));
}

// @func 0x0031c000
void sub_031c000(void* p, void* ctx)
{
    sub_0300f60(scene(p), ctx);
}

// @func 0x0031c010
void* sub_031c010(void* p)
{
    return scene(p) + 0x1708;
}

// @func 0x0031c020
void sub_031c020(void* p, float f)
{
    field<float>(scene(p), 0x1680) = f;
}

// @func 0x0031c030
void sub_031c030(void* p, float f)
{
    field<float>(scene(p), 0x1684) = f;
}

// @func 0x0031c040
float sub_031c040(void* p)
{
    return field<float>(scene(p), 0x1680);
}

// @func 0x0031c050
float sub_031c050(void* p)
{
    return (-1.f + field<float>(scene(p), 0x1f0)) /
           (-1.f + field<float>(field<void*>(scene(p), 0x16b8), 0x510));
}

// @func 0x0031c080
bool sub_031c080(void*)
{
    return sub_0373940(g_15965c0);
}

// @func 0x0031c090
bool sub_031c090(void*)
{
    return sub_0373950(g_15965c0);
}

// @func 0x0031c0a0
void sub_031c0a0(void*, uint32_t mode)
{
    sub_03739a0(g_15965c0, mode);
}

// @func 0x0031c0b0
uint32_t sub_031c0b0(void*)
{
    return field<uint32_t>(g_15965c0, 0x1498);
}

// @func 0x0031c0c0
void sub_031c0c0(void*)
{
    sub_0373960(g_15965c0);
}

// @func 0x0031c0d0
void sub_031c0d0(void*)
{
    sub_0371420(g_15965c0);
}

// @func 0x0031c0e0
void sub_031c0e0(void* p, float x, float y)
{
    // File-local: the 16-byte object sub_03266f0 fills (owner, then a zero word); a struct,
    // not an array, as its 8-byte stack alignment shows.
    struct { void* owner; void* unk; } temp;
    sub_03266f0(&temp, p);
    sub_0326700(&temp, x, y);
}

static inline Unk_Vec4f unpack(uint32_t c)
{
    constexpr float k = 1.f / 255.f;
    return {{(c & 255) * k, ((c >> 8) & 255) * k, ((c >> 16) & 255) * k, (c >> 24) * k}};
}

static inline void initState(Unk_HudQuadState& state, void* batch)
{
    state.m_batch = batch;
    memset(state.pad_08, 0, 8);
    sub_0af8800(&state.m_textures, nullptr, nullptr, nullptr, nullptr);
}

static inline void submit(void* batch, void* tex0, void* tex1, const Unk_HudQuad* quad)
{
    Unk_HudQuadState state;
    initState(state, batch);
    if (sub_0af9ce0(&state, tex0, tex1, nullptr))
    {
        sub_0af9970(&state, quad, 1.f);
        sub_0af9ab0(&state, false);
    }
}

// @func 0x0031c120
void sub_031c120(void*, Unk_WindowContext* batch, const Unk_MenuRect* rect, uint32_t color)
{
    Unk_HudVec2 start = {rect->x, rect->y}, end = {rect->x + rect->w, rect->y + rect->h};
    Unk_HudVec2 uv0 = {0,0}, uv1 = {1,1};
    Unk_Vec4f top = unpack(color), bottom = top, white = {{1,1,1,1}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &start, &end, &top, &bottom, &uv0, &uv1, &white);
    submit(batch, nullptr, nullptr, &quad);
}

static inline bool getTexture(void* p, uint32_t index, void*& tex)
{
    tex = nullptr;
    if (index == 9) return true;
    tex = field<void*>(p, 0x68 + size_t(index) * 8);
    if (!tex) return false;
    return index != 8 || (field<bool>(p, 0x158) && field<int>(p, 0x140) == 3);
}

// @func 0x0031c2b0
void sub_031c2b0(void* p, void* batch, uint32_t index, const Unk_HudQuad* quad)
{
    void* tex;
    if (!getTexture(p, index, tex)) return;
    Unk_HudQuadState state;
    initState(state, batch);
    if (index == 8 && tex)
    {
        uint32_t count = GetNumTexturesByIndex((Unk_TextureCollectionSet*)tex, 0);
        Unk_HudTextures textures;
        sub_0af8800(&textures, tex, &field<char>(p, 0x148),
                    count > 1 ? &field<char>(p, 0x168) : nullptr, nullptr);
        if (!sub_0af9830(&state, &textures, nullptr)) return;
    }
    else if (!sub_0af9ce0(&state, tex, nullptr, nullptr)) return;
    sub_0af9970(&state, quad, 1.f);
    sub_0af9ab0(&state, false);
}

static inline void setVertex(Unk_HudVertex& v, float x, float y, float z, const Unk_Vec4f& color,
                             float u = 0.f, float t = 0.f)
{
    v.m_pos[0] = x;
    v.m_pos[1] = y;
    v.m_pos[2] = z;
    v.m_uv = {u,t};
    v.m_color0.m = UnkR_Load(color);
    // m_14 and m_color1 are also unwritten in the original.
}

// @func 0x0031c3c0
void sub_031c3c0(void*, void* batch, const Unk_HudVec2* a, const Unk_HudVec2* b,
                 uint32_t color0, uint32_t color1)
{
    float dx = b->x - a->x, dy = b->y - a->y;
    float length = __builtin_sqrtf(dy*dy + dx*dx + 0.f);
    float k = length <= 1.0842021724855044e-19f ? 1.f : 1.f / length;
    float x = dx*k, y = dy*k, z = k*0.f;
    Unk_Vec4f ca = unpack(color0), cb = unpack(color1);
    Unk_HudVertex v[4];
    setVertex(v[0], a->x-y, a->y+x, z+0.f, ca);
    setVertex(v[1], a->x+y, a->y-x, 0.f-z, ca);
    setVertex(v[2], b->x+y, b->y-x, 0.f-z, cb);
    setVertex(v[3], b->x-y, b->y+x, z+0.f, cb);
    Unk_HudQuad quad;
    sub_0af7f30(&quad, v, v+1, v+2, v+3);
    submit(batch, nullptr, nullptr, &quad);
}

// @func 0x0031c650
void sub_031c650(void*, void* batch, const Unk_HudVec2* a, const Unk_HudVec2* b,
                 const Unk_HudVec2* c, uint32_t color)
{
    Unk_HudVertex v[4];
    Unk_Vec4f tint = unpack(color);
    setVertex(v[0], a->x, a->y, 0, tint);
    setVertex(v[1], b->x, b->y, 0, tint);
    setVertex(v[2], c->x, c->y, 0, tint);
    setVertex(v[3], (a->x+c->x)*.5f, (a->y+c->y)*.5f, 0, tint);
    Unk_HudQuad quad;
    sub_0af7f30(&quad, v, v+1, v+2, v+3);
    submit(batch, nullptr, nullptr, &quad);
}


static inline void overrideClip(Unk_MenuRect& clip)
{
    if (g_181e640)
        clip = Unk_MenuRect(float(g_181e630[0]), float(g_181e630[1]),
                            float(g_181e630[2]), float(g_181e630[3]));
}

static inline Unk_031cd10Params textParams(int flags)
{
    return {1, 0, {0, 0, flags, 0}, 0, -1, 0, -1, 1.f};
}

// Lay the text out and draw it.  Size and clip are by-value copies [V 0x31cdae..0x31cdf7].  Name INFERRED.
static inline void drawText(void* p, void* batch, const Unk_MenuColorXform* xf, const Unk_031cd10Params* params,
                            const char* text, float scale, Unk_MenuSize size, Unk_MenuRect clip,
                            const float* rect, int horizontal, int vertical)
{
    Unk_032c7a0 layout;
    sub_032c7a0(&layout, params, text, &size, &clip, scale);
    sub_031cb10(p, batch, xf, &layout, rect, horizontal, vertical);
}

// Text record with the flag bits; its fields are stored one by one [V 0x31c9f4..0x31ca4a].
static inline Unk_031cd10Params clippedParams(int bits)
{
    Unk_031cd10Params params;
    params.m_00 = 1;
    *(uint64_t*)&params.m_08[0] = 0;   // Q14: m_08[0] and m_08[1] are cleared by one 8-byte store [V 0x31c9fe]
    params.m_08[2] = bits;
    params.m_08[3] = 0;
    params.m_18 = 0;
    params.m_1c = -1;
    params.m_20 = 0.f;
    params.m_24 = -1;
    params.m_28 = 1.f;
    return params;
}

// As drawText, for 0x31c850: the box size less the clip offset, and the fade product stored in the layout.
static inline void drawClipped(void* p, void* batch, const Unk_MenuColorXform* xf, const Unk_031cd10Params& params,
                               const char* text, float scale, Unk_MenuSize size, const Unk_MenuSize& offset,
                               Unk_MenuRect clip, const float* rect, int horizontal, int vertical)
{
    Unk_032c7a0 layout;
    size.x -= offset.x;
    size.y -= offset.y;
    sub_032c7a0(&layout, &params, text, &size, &clip, scale);
    layout.m_6c = xf->m[6] * xf->m[7] * xf->m[4];
    sub_031cb10(p, batch, xf, &layout, rect, horizontal, vertical);
}

// @func 0x0031c850
void sub_031c850(void* p, void* batch, const Unk_MenuColorXform* xf, const char* text,
                 const float* rect, int mode, int vertical, uint8_t flags, const float* box,
                 bool b, bool c, bool d)
{
    int bits = flags;
    if (mode == 1) bits |= 2;
    else if (mode == 2) bits |= 8;
    if (b) bits |= 4;
    if (c) bits |= 0x20;
    if (d) bits |= 0x40;
    Unk_MenuRect clip(0,0,0,0);
    Unk_MenuSize offset(0.f, 0.f);
    if (box[2] != 0.f)
    {
        if (d) offset = Unk_MenuSize(float(int(xf->m[8] + .5f)), float(int(xf->m[9] + .5f)));
        clip = Unk_MenuRect(float(int(xf->m[8] + .5f)) + box[0], float(int(xf->m[9] + .5f)) + box[1], box[2], box[3]);
    }
    overrideClip(clip);
    drawClipped(p, batch, xf, clippedParams(bits), text, xf->m[0], Unk_MenuSize(rect[2], rect[3]), offset, clip,
                rect, mode, vertical);
}

static inline float alignText(float start, float extent, float used, int mode)
{
    if (mode == 0) return start;
    if (mode == 2) return start + extent - used;
    return (extent - used) * .5f + start;
}

// @func 0x0031cb10
void sub_031cb10(void* p, void* batch, const Unk_MenuColorXform* xf, Unk_032c7a0* layout,
                 const float* rect, int horizontal, int vertical)
{
    const float* m = xf->m;
    if (sub_031aa10(xf) < 0x1000000 || m[0] < .001f) return;
    float factor = m[1] < .15f && m[2] < .15f && m[3] < .15f ? .5f : 1.f;
    Unk_MenuSize pos(alignText(rect[0], rect[2], layout->m_size.x, horizontal) + m[8],
                     alignText(rect[1], rect[3], layout->m_size.y, vertical) + m[9]);
    if (m[5] > .001f)
    {
        float scale = m[5] * .5f;
        if (scale > 1.f) scale = 1.f;
        float alpha = factor * (scale * (.5f * m[4])) * 255.f;
        Unk_MenuSize shadow(pos.x + 0.f, pos.y + float(int(m[5] + .5f)));
        sub_032d100(layout, batch, p, &shadow, uint32_t(int64_t(alpha)) << 24, 0.f);
    }
    sub_032d100(layout, batch, p, &pos, sub_031aa10(xf), .85f);
}

// @func 0x0031cd10
void sub_031cd10(void* p, void* batch, const void* style, const void* params,
                 const void* box, int horizontal, int vertical)
{
    auto* data = (const Unk_031cd10Params*)params;
    if (!data->m_00) return;
    // Q14: the override is read into separate floats, h declared first (register order 0x31cd86..0x31cda5).
    float h = 0, x = 0, y = 0, w = 0;
    if (g_181e640) {
        x = float(g_181e630[0]);
        y = float(g_181e630[1]);
        w = float(g_181e630[2]);
        h = float(g_181e630[3]);
    }
    Unk_MenuRect clip(x, y, w, h);
    auto* xf = (const Unk_MenuColorXform*)style;
    auto* rect = (const float*)box;
    drawText(p, batch, xf, data, nullptr, xf->m[0], Unk_MenuSize(rect[2], rect[3]), clip, rect, horizontal, vertical);
}

// @func 0x0031ce40
Unk_MenuSize sub_031ce40(void*, const Unk_MenuColorXform* xf, const char* text,
                         float wrap, bool a, bool b)
{
    auto params = textParams(int(a) + (b ? 4 : 0));
    Unk_MenuSize bounds(wrap != 0.f ? wrap : 10000.f, 10000.f);
    Unk_MenuRect clip(0,0,0,0);
    Unk_032c7a0 layout;
    sub_032c7a0(&layout, &params, text, &bounds, &clip, xf->m[0]);
    return layout.m_size;
}

// @func 0x0031cf30
Unk_MenuSize sub_031cf30(void*, const Unk_MenuColorXform* xf, const Unk_031cd10Params* params)
{
    Unk_MenuSize bounds(10000.f, 10000.f);
    Unk_MenuRect clip(0,0,0,0);
    Unk_032c7a0 layout;
    sub_032c7a0(&layout, params, nullptr, &bounds, &clip, xf->m[0]);
    return layout.m_size;
}

// @func 0x0031cfa0
void sub_031cfa0(void*, void* batch, void* tex0, void* tex1, const Unk_HudQuad* quad)
{
    submit(batch, tex0, tex1, quad);
}

// @func 0x0031d020
void sub_031d020(void*, void* batch, void* tex0, void* tex1, const Unk_HudQuad* src)
{
    // Three strips followed by two quads per corner. Only positions are supplied
    // before sub_0af86a0 interpolates the attributes of the original quad.
    Unk_HudVertex v[4];
    auto point = [&](int dst, int i, float dx, float dy)
    {
        const float* pos = src->m_verts[i].m_pos;
        v[dst].m_pos[0] = dx == 0.f ? pos[0] : pos[0] + dx;
        v[dst].m_pos[1] = dy == 0.f ? pos[1] : pos[1] + dy;
        v[dst].m_pos[2] = pos[2];
    };
    auto strip = [&]()
    {
        Unk_HudQuad q;
        sub_0af7f30(&q, v, v+1, v+2, v+3);
        sub_0af86a0(src, &q);
        submit(batch, tex0, tex1, &q);
    };
    point(0,0,7,0); point(1,1,-7,0); point(2,2,-7,0); point(3,3,7,0);
    strip();
    point(0,0,0,7); point(1,0,7,7); point(2,3,7,-7); point(3,3,0,-7);
    strip();
    point(0,1,-7,7); point(1,1,0,7); point(2,2,0,-7); point(3,2,-7,-7);
    strip();

    static const Unk_MenuSize signs[4] = {{1,1}, {-1,1}, {-1,-1}, {1,-1}};
    static const Unk_HudVec2 corner[8] = {
        {7,7}, {0,7}, {0,6}, {2,2}, {7,7}, {2,2}, {6,0}, {7,0}
    };
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j < 8; j += 4)
        {
            for (int k = 0; k < 4; ++k)
            {
                const float* pos = src->m_verts[i].m_pos;
                v[k].m_pos[0] = pos[0] + signs[i].x * corner[j+k].x;
                v[k].m_pos[1] = pos[1] + signs[i].y * corner[j+k].y;
                v[k].m_pos[2] = pos[2];
            }
            strip();
        }
    }
}

// @func 0x0031d650
void sub_031d650(void* p, void* batch, uint32_t index, const Unk_HudQuad* quad)
{
    void* tex;
    if (getTexture(p, index, tex))
    {
        void* map = &field<char>(p, 0x148);
        sub_031d020(map, batch, tex, map, quad);
    }
}

// @func 0x0031d6a0
void sub_031d6a0(void* p, void* batch, void* texture, const Unk_HudQuad* quad)
{
    if (!texture) return;
    unsigned index = field<uint32_t>(texture, 0x1c) == 0x47 ? 11 : 10;
    // Q14: indexed as an array of pointers (index * 8 kept at 0x31d6c8).
    void* tex = (&field<void*>(p, 0x68))[index];
    if (tex) submit(batch, tex, texture, quad);
}

// @func 0x0031d740
void sub_031d740(void* p, void* batch, void* texture, const Unk_HudQuad* quad)
{
    if (!texture) return;
    void* tex = field<void*>(p, 0xc8);
    if (tex) submit(batch, tex, texture, quad);
}


// @func 0x0031d7d0
void sub_031d7d0(void* p, void* batch, const Unk_MenuBorder* style,
                 const Unk_031d7d0Point* points, int count)
{
    Unk_HudQuadState state;
    initState(state, batch);
    void* tex = field<void*>(p, 0x68 + size_t(style->m_index) * 8);
    if (!sub_0af9ce0(&state, tex, nullptr, nullptr)) return;
    float outer = style->m_2c == 0.f ? 0.f : 1.f;
    float inner = style->m_2c == 0.f ? 1.f : 0.f;
    if (count > 0)
    {
        float half = style->m_width * .5f;
        float length = 0.f;
        for (int i = 0; i < count; ++i)
        {
            const auto& a = points[i];
            const auto& b = points[i == count - 1 ? 0 : i + 1];
            float dx = a.x - b.x, dy = a.y - b.y;
            float ax = half * a.nx, ay = half * a.ny;
            float bx = half * b.nx, by = half * b.ny;
            float u0 = style->m_u + length * style->m_scale;
            length += __builtin_sqrtf(dx*dx + dy*dy);
            float u1 = style->m_u + length * style->m_scale;
            Unk_HudVertex v[4];
            setVertex(v[0], ax+a.x, ay+a.y, 0, style->m_color, u0, outer);
            setVertex(v[1], bx+b.x, by+b.y, 0, style->m_color, u1, outer);
            setVertex(v[2], b.x-bx, b.y-by, 0, style->m_color, u1, inner);
            setVertex(v[3], a.x-ax, a.y-ay, 0, style->m_color, u0, inner);
            Unk_HudQuad q;
            sub_0af7f30(&q, v, v+1, v+2, v+3);
            sub_0af9970(&state, &q, 1.f);
        }
    }
    sub_0af9ab0(&state, false);
}

// @func 0x0031daa0
void sub_031daa0(void* p, void* batch, const Unk_MenuBorder* style, const Unk_MenuRect* rect,
                 float radius)
{
    float l = rect->x, t = rect->y, r = l + rect->w, b = t + rect->h;
    if (radius <= .0001f)
    {
        float h = style->m_width * .5f;
        Unk_031d7d0Point points[12] = {
            {r,t,1,-1}, {r-h,t,0,-1}, {h+l,t,0,-1},
            {l,t,-1,-1}, {l,h+t,-1,0}, {l,b-h,-1,0},
            {l,b,-1,1}, {h+l,b,0,1}, {r-h,b,0,1},
            {r,b,1,1}, {r,b-h,1,0}, {r,h+t,1,0}
        };
        sub_031d7d0(p, batch, style, points, 12);
    }
    else
    {
        float h = radius * .5f;
        Unk_HudVec2 centers[] = {{r-h,h+t}, {h+l,h+t}, {h+l,b-h}, {r-h,b-h}};
        const float base[] = {0, 1.57079637f, 3.14159274f, 4.71238899f};
        const float delta[] = {0, .785398185f, 1.57079637f};
        Unk_031d7d0Point points[12];
        for (int i = 0; i < 4; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                float angle = base[i] + delta[j];
                float x = cosf(angle), y = sinf(angle);
                points[i*3+j] = {x * radius + centers[i].x, centers[i].y - y * radius, x, -y};
            }
        }
        sub_031d7d0(p, batch, style, points, 12);
    }
}

// @func 0x0031df40
void sub_031df40(void* p, const char* name)
{
    field<int>(p, 0x388) = 10;
    char path[512];
    snprintf(path, sizeof(path), "%s/gallery1/%s", &field<char>(g_156a488, 0x1998), name);
    path[511] = 0;
    char* pending = &field<char>(p, 0x288);
    if (strcmp(pending, path))
    {
        strncpy(pending, path, 256);
        pending[255] = 0;
        if (!field<int>(p, 0x140)) field<int>(p, 0x140) = 1;
    }
}

static inline void createTexture(void* p)
{
    field<Unk_TextureMap>(p, 0x148).Create(&field<char>(p, 0x188));
    field<void*>(p, 0x168) = g_1a39238;
    field<bool>(p, 0x178) = true;
    field<int>(p, 0x140) = 3;
}

// @func 0x0031dff0
void sub_031dff0(void* p)
{
    createTexture(p);
}

// @func 0x0031e040
void* sub_031e040(void* p)
{
    InitializeThreadAllocStack();
    Unk_AllocContext context = {0x2e};
    PushAllocator(&context, "", 0, "");
    createTexture(p);
    PopAllocator();
    FreeThreadAllocStack();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x0031e0c0
Unk_TextureMap* sub_031e0c0(void* p)
{
    return field<int>(p, 0x140) == 3 ? &field<Unk_TextureMap>(p, 0x148) : nullptr;
}

// @func 0x0031e0e0
void sub_031e0e0(void*, void* arg, U8 b)
{
    sub_0371380(g_15965c0, arg, b);
}

// @func 0x0031e0f0
void sub_031e0f0(void* p, bool b)
{
    sub_0aae330(field<void*>(p, 0x138), b, 1, 0, 1.f);
}
