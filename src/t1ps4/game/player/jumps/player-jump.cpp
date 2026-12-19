// t1ps4/src/game/player/jumps/player-jump.cpp
// TU 572, 131 functions in 0x59bb20..0x5a1750. Path from the KickProbes assert.
// [N] Player::Jump is registered at 0x5a174b. [I] Controller, candidate and
// filter roles follow the call sites, tables and constructor stores.
#include "unk/process.h"
#include "unk/player-jump.h"
#include "unk/player-jump-base.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/camera.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-io.h"
#include "unk/joint-modifiers.h"
#include "unk/corelib-memory.h"
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/ndphys.h"
#include "unk/script.h"
#include "unk/assert.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#define JUMP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-jump.cpp"

Unk_PlayerJumpFactory g_15f7900[64];
uint32_t g_15f7b00;
Unk_JumpAuxFactory g_15f7b10[32];
uint32_t g_15f7c10;

namespace {
// [V] Byte offsets in partial external types. The controller extends
// MoveActionController, but the complete class definition is unresolved.
template<class T> inline T& at(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset);
}
template<class R, class... Args> inline R slot(void* p, size_t offset, Args... args)
{
    using Fn = R (*)(void*, Args...);
    return at<Fn>(at<void*>(p, 0), offset)(p, args...);
}
inline Unk_PlayerJump*& active(Unk_JumpController* c) { return at<Unk_PlayerJump*>(c, 0x130); }
inline Unk_JumpList* jumpList(Unk_JumpController* c) { return &at<Unk_JumpList>(c, 0x640); }
inline Unk_JumpAuxList* auxList(Unk_JumpController* c) { return &at<Unk_JumpAuxList>(c, 0x16f0); }
}

// @func 0x0059bb20
bool sub_059bb20(Unk_FeatureEdgeRef* edge, float angle)
{
    bool result = (edge->GetFlags() & 2) != 0;
    if (result) {
        const Unk_Vec4* pos = &at<Unk_Vec4>(edge, 0x20);
        Unk_Vec4 normal = edge->GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
        result = sub_05627a0(pos, &normal, NULL, angle);
    }
    return result;
}

// @func 0x0059bb90
bool sub_059bb90(Unk_JumpController* ctrl, const char* name, const Locator* ref, Locator* out, bool flag)
{
    void* anim = sub_07dcc00(ctrl->m_pOwner);
    Locator result;
    bool ok = sub_09dcc40(anim, StringToStringId(name, true), ref, &result, flag);
    if (!ok) {
        sub_0c84610(6);
        sub_0c84a70("Could not find ApReference for anim:%s", name);
        result = *ref;
    }
    if (out)
        *out = result;
    return ok;
}

namespace {
// [V] The second variant normalizes the plane normal before intersection,
// but subtracts the scalar projection from all lanes during the angle test.
template<bool diagnostic>
inline bool edgePoint(const Unk_Vec4& from, const Unk_Vec4& heading, const Unk_Vec4& a,
                      const Unk_Vec4& b, Unk_Vec4* out, const Unk_Vec4& up, float limit)
{
    __m128 h = heading.m;
    __m128 n = _mm_sub_ps(_mm_mul_ps(h, _mm_permute_ps(up.m, 9)),
                          _mm_mul_ps(_mm_permute_ps(h, 9), up.m));
    n = _mm_permute_ps(n, 9);
    if (diagnostic)
        n = _mm_mul_ps(n, UnkV_RsqrtNR(UnkV_Dot3(n, n)));
    __m128 t = sub_0924c90(from, Unk_Vec4(n), a, b, NULL, NULL).m;
    // The projected point is written even when the subsequent angle test fails.
    out->m = _mm_add_ps(a.m, _mm_mul_ps(_mm_sub_ps(b.m, a.m), t));
    bool after = UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1), t));
    bool before = UnkV_AllTrue(_mm_cmplt_ps(t, _mm_setzero_ps()));
    float angle = 0;
    if (after || before) {
        __m128 v[2] = { _mm_sub_ps(after ? b.m : a.m, from.m), _mm_sub_ps(out->m, from.m) };
        for (auto& dir : v) {
            __m128 projected = UnkV_Dot3(dir, up.m);
            if (!diagnostic)
                projected = _mm_mul_ps(up.m, projected);
            dir = _mm_sub_ps(dir, projected);
            __m128 mag = UnkV_Dot3(dir, dir);
            dir = _mm_blendv_ps(_mm_setr_ps(0, 0, 1, 0), _mm_mul_ps(dir, UnkV_RsqrtNR(mag)),
                                _mm_cmplt_ps(_mm_set1_ps(1e-30f), mag));
        }
        angle = acosf(_mm_cvtss_f32(UnkV_Dot3(v[0], v[1]))) * 57.29578f;
    }
    if (diagnostic) {
        char label[80];
        sprintf(label, "Angle: %1.2f", double(angle));
    }
    if (angle > limit)
        return false;
    if (after || before) {
        __m128 edge = _mm_sub_ps(a.m, b.m);
        __m128 length = UnkV_SafeSqrt(UnkV_Dot3(edge, edge));
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(0.001f), length))) {
            __m128 inset = _mm_min_ps(_mm_mul_ps(length, _mm_set1_ps(0.1f)), _mm_set1_ps(0.5f));
            __m128 fraction = _mm_mul_ps(inset, UnkV_RecipNR(length));
            __m128 toward = after ? edge : _mm_sub_ps(b.m, a.m);
            out->m = _mm_add_ps(after ? b.m : a.m, _mm_mul_ps(toward, fraction));
        } else {
            *out = a;
        }
    }
    return true;
}
}

// @func 0x0059bc50
bool sub_059bc50(Unk_Vec4 a, Unk_Vec4 b, Unk_Vec4 c, Unk_Vec4 d, Unk_Vec4* pOut, Unk_Vec4 up, float angle)
{
    return edgePoint<false>(a, b, c, d, pOut, up, angle);
}

// @func 0x0059c050
bool sub_059c050(Unk_Vec4 a, Unk_Vec4 b, Unk_Vec4 c, Unk_Vec4 d, Unk_Vec4* pOut, Unk_Vec4 up, float angle)
{
    return edgePoint<true>(a, b, c, d, pOut, up, angle);
}

// @func 0x0059c4d0
float sub_059c4d0(Character* player)
{
    return sub_09fbd50(sub_09fa100(sub_07dcc00(player), 0x7339d08c))->sub_09e2e50();
}

// @func 0x0059c500
void sub_059c500(Character* player, float value)
{
    at<float>(sub_09fa7b0(sub_07dcc00(player)), 0x13c) = value;
}

// @func 0x0059c530
uint32_t sub_059c530(Character* player)
{
    return sub_09cd890(sub_09fa100(sub_07dcc00(player), 0x7339d08c));
}

// @func 0x0059c550
void sub_059c550(Character* player)
{
    sub_04a0d50(player, !sub_04a0d30(player));
}

namespace {
// The first five limits use normalized horizontal distance and height.
// Mixed precision and the order of the polynomial terms vary by curve.
struct JumpDelta {
    float x, y;
    JumpDelta(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
    {
        __m128 d = _mm_sub_ps(to.m, from.m);
        __m128 flat = _mm_blend_ps(d, _mm_setzero_ps(), 2);
        __m128 inv = UnkV_RecipNR(_mm_set1_ps(scale));
        x = _mm_cvtss_f32(_mm_mul_ps(inv, UnkV_SafeSqrt(UnkV_Dot3(flat, flat))));
        y = _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat1(d), inv));
    }
};
}

// @func 0x0059c580
bool Unk_PlayerJump::vf_100(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    JumpDelta d(from, to, scale);
    return (d.x * d.x) * -0.2 - d.x >= d.y;
}

// @func 0x0059c650
bool Unk_PlayerJump::vf_108(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    JumpDelta d(from, to, scale);
    return d.x * 0.8f + (d.x * d.x) * -0.2 >= d.y;
}

// @func 0x0059c720
bool Unk_PlayerJump::vf_110(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    JumpDelta d(from, to, scale);
    return d.x * 0.905819 + d.x * d.x * -0.2162f + 0.2f >= d.y;
}

// @func 0x0059c800
bool Unk_PlayerJump::vf_118(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    JumpDelta d(from, to, scale);
    return d.x * 0.928793f + d.x * d.x * -0.21672f + 0.9f >= d.y;
}

// @func 0x0059c8d0
bool Unk_PlayerJump::vf_120(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    JumpDelta d(from, to, scale);
    return d.x * 0.967985 + d.x * (d.x * -0.20716f) + 1.5 >= d.y;
}

// @func 0x0059c9b0
bool Unk_PlayerJump::vf_128(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    return sub_059ca70(from, to, scale);
}

// @func 0x0059ca70
bool sub_059ca70(const Unk_Vec4& from, const Unk_Vec4& to, float scale)
{
    __m128 d = _mm_sub_ps(to.m, from.m);
    __m128 flat = _mm_blend_ps(d, _mm_setzero_ps(), 2);
    __m128 x = UnkV_SafeSqrt(UnkV_Dot3P(flat, flat));
    __m128 k = _mm_set1_ps(scale);
    __m128 square = _mm_mul_ps(x, _mm_mul_ps(_mm_mul_ps(k, _mm_set1_ps(-0.2f)), x));
    __m128 linear = _mm_mul_ps(_mm_mul_ps(k, _mm_set1_ps(1.1f)), x);
    __m128 limit = _mm_add_ps(_mm_mul_ps(k, _mm_set1_ps(1.8f)), _mm_add_ps(linear, square));
    return UnkV_AllTrue(_mm_cmple_ps(UnkV_Splat1(d), limit));
}

// @func 0x0059cb30
float sub_059cb30(const Unk_Vec4& height, float scale)
{
    __m128 k = _mm_set1_ps(scale);
    __m128 a = _mm_mul_ps(k, _mm_set1_ps(-0.2f));
    __m128 b = _mm_mul_ps(k, _mm_set1_ps(1.1f));
    __m128 c = _mm_sub_ps(_mm_mul_ps(k, _mm_set1_ps(1.8f)), height.m);
    __m128 disc = _mm_sub_ps(_mm_mul_ps(b, b), _mm_mul_ps(_mm_mul_ps(a, _mm_set1_ps(4)), c));
    if (UnkV_AllTrue(_mm_cmplt_ps(disc, _mm_setzero_ps())))
        return -1.0f;
    __m128 root = UnkV_SafeSqrt(disc);
    __m128 minusB = _mm_sub_ps(_mm_setzero_ps(), b);
    __m128 inv = UnkV_RecipNR(_mm_add_ps(a, a));
    return _mm_cvtss_f32(_mm_max_ps(_mm_mul_ps(inv, _mm_add_ps(minusB, root)),
                                    _mm_mul_ps(inv, _mm_sub_ps(minusB, root))));
}

// @func 0x0059cc00
void sub_059cc00(void*, Unk_Vec4* dir)
{
    __m128 flat = _mm_blend_ps(dir->m, _mm_setzero_ps(), 2);
    // Q14: swapped-pair add order of the dot product.
    __m128 n = UnkV_Dot3P(flat, flat);
    dir->m = _mm_blendv_ps(_mm_set_ss(1), _mm_mul_ps(flat, UnkV_RsqrtNR(n)),
                           _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
}


namespace {
// Insertion after equal keys preserves the registration order.
template<class T>
inline void insertOrdered(T** items, uint32_t* keys, uint32_t& count, T* item, uint32_t key)
{
    uint32_t i = 0;
    while (i < count && keys[i] <= key)
        ++i;
    for (uint32_t j = count; j > i; --j) {
        items[j] = items[j - 1];
        keys[j] = keys[j - 1];
    }
    items[i] = item;
    keys[i] = key;
    ++count;
}
template<class T>
inline void fixup(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = reinterpret_cast<char*>(p);
    if (q < (char*)hi && q >= (char*)lo && q)
        p = reinterpret_cast<T*>(q + delta);
}
}

// @func 0x0059cd50
void sub_059cd50(Unk_JumpList* list)
{
    for (unsigned group = 0; group < 11; ++group)
        for (unsigned i = 0; i < list->count[group]; ++i)
            delete list->items[group][i];
    memset(list->count, 0, sizeof(list->count));
}

// @func 0x0059cc80
void sub_059cc80(Unk_JumpList* list)
{
    memset(list->items, 0, sizeof(list->items));
    memset(list->count, 0, sizeof(list->count));
    sub_059cd50(list);
}

// @func 0x0059cde0
void sub_059cde0(Unk_PlayerJumpFactory factory)
{
    // Q14: store before the increment, as the original orders them
    g_15f7900[g_15f7b00] = factory;
    g_15f7b00++;
}

// @func 0x0059ce00
void sub_059ce00(Unk_JumpList* list)
{
    for (unsigned i = 0; i < g_15f7b00; ++i) {
        Unk_PlayerJump* item = g_15f7900[i]();
        uint32_t g = item->m_0c;
        insertOrdered(list->items[g], list->keys[g], list->count[g], item, item->m_kind);
    }
}

// @func 0x0059cf80
void sub_059cf80(Unk_JumpList* list, Unk_PlayerJump* item, uint32_t key, uint32_t group)
{
    insertOrdered(list->items[group], list->keys[group], list->count[group], item, key);
}

// @func 0x0059d070
void sub_059d070(Unk_JumpList* list, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    for (unsigned group = 0; group < 11; ++group) {
        for (unsigned i = 0; i < list->count[group]; ++i) {
            Unk_PlayerJump*& p = list->items[group][i];
            if (p) {
                p->vf_10(delta, lo, hi);
                fixup(p, delta, lo, hi);
            }
        }
    }
}

// @func 0x0059d130
uint32_t sub_059d130(Unk_JumpList* list, Unk_PlayerJump*** out, uint32_t group)
{
    *out = list->items[group];
    return list->count[group];
}

void sub_059d150(Unk_DMenu* menu);

// @func 0x0059d270
void sub_059d270(Unk_JumpList* list, Unk_DMenu* menu)
{
    at<void (*)(Unk_DMenu*)>(menu, 0x68) = sub_059d150;
    for (unsigned group = 0; group < 11; ++group) {
        if (!list->count[group])
            continue;
        for (unsigned i = 0; i < list->count[group]; ++i)
            list->items[group][i]->vf_b0(menu);
        auto* separator = static_cast<Unk_DMenuItem*>(::operator new(0x90));
        sub_0a29510(separator);
        sub_0a2dcc0(menu, separator);
    }
}

// @func 0x0059d150
void sub_059d150(Unk_DMenu* menu)
{
    Unk_AllocContext context = {8};
    PushAllocator(&context, "", 0, "");
    sub_0a2da80(menu);
    auto* option = new Unk_DMenuItem;
    sub_0a29830(option, "Display Jump Curves", (bool*)&g_15f5110[0x70]);
    sub_0a2dcc0(menu, option);
    if (GetPlayer(0)) {
        void* ctrl = at<void*>(GetPlayer(0), 0x10c8);
        sub_059d270(slot<Unk_JumpList*>(ctrl, 0x180), menu);
    }
    PopAllocator();
}

// @func 0x0059d310
void Unk_PlayerJump::vf_b0(Unk_DMenu* menu)
{
    auto* item = new Unk_DMenuItem;
    sub_0a29830(item, m_pName, &m_18);
    sub_0a2dcc0(menu, item);
}

// @func 0x0059d360
void sub_059d360(Unk_JumpAuxList* list)
{
    list->count = 0;
    memset(list->items, 0, sizeof(list->items));
}

// @func 0x0059d3b0
void sub_059d3b0(Unk_JumpAuxList* list)
{
    for (unsigned i = 0; i < list->count; ++i)
        if (list->items[i])
            slot<void>(list->items[i], 8);
}

// @func 0x0059d400
void sub_059d400(Unk_JumpAuxFactory factory)
{
    // Q14: store before the increment, as the original orders them
    g_15f7b10[g_15f7c10] = factory;
    g_15f7c10++;
}

// @func 0x0059d420
void sub_059d420(Unk_JumpAuxList* list)
{
    list->count = 0;
    for (unsigned i = 0; i < g_15f7c10; ++i) {
        void* item = g_15f7b10[i]();
        list->items[list->count] = item;
        list->keys[list->count] = at<uint32_t>(item, 8);
        ++list->count;
    }
}

// @func 0x0059d490
void sub_059d490(Unk_JumpAuxList* list, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    for (unsigned i = 0; i < list->count; ++i) {
        void*& p = list->items[i];
        if (p) {
            slot<void>(p, 0x60, delta, lo, hi);
            fixup(p, delta, lo, hi);
        }
    }
}

// @func 0x0059d520
void sub_059d520(Unk_JumpAuxList* list, void* item, uint32_t key)
{
    insertOrdered(list->items, list->keys, list->count, item, key);
}

// @func 0x0059d5c0
uint32_t sub_059d5c0(void* p, void** out)
{
    *out = p;
    return static_cast<Unk_JumpAuxList*>(p)->count;
}

// @func 0x0059e1b0
float Selector564::vf_00()
{
    return 9.0f;
}

namespace {
struct EdgeArray {
    uint32_t count, capacity;
    void* data;
};
struct VisitContext {
    void* edges;
    uint64_t field_08;
    uint32_t field_10;
    uint32_t pad_14;
    void* field_18;
    void* field_20;
};

inline EdgeArray* collectEdges(Character* player, Unk_FeatureSphere& sphere, bool enable)
{
    auto* result = new EdgeArray;
    result->count = 0;
    result->capacity = 512;
    result->data = new unsigned char[0x6000];
    if (enable) {
        Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
        Unk_Vec4 cosLimit(_mm_set1_ps(0.707f));
        sub_06e4890(&sphere, &result->count, at<void*>(player, 0x1e08), &up, &cosLimit, 0.3f);
    }
    return result;
}
}

// @func 0x0059e1c0
void sub_059e1c0(void* visitor, void* edges, Character* player,
                 const Unk_Vec4* position, const Unk_Vec4* overridePosition)
{
    float radius = slot<float>(visitor, 0);
    VisitContext input = {};
    input.field_20 = slot<void*>(at<void*>(player, 0x10c8), 0x190);
    Locator loc = at<BoundFrame>(player, 0xd0).GetLocatorWs();
    if (overridePosition)
        loc.m_pos = *overridePosition;
    Unk_FeatureSphere sphere;
    sphere.field_10 = position->m;
    sphere.m_sphere = _mm_blend_ps(loc.m_pos.m, _mm_set1_ps(radius), 8);
    ScopedTempAllocator temp("", 0, "");
    if (!edges)
        edges = collectEdges(player, sphere, at<bool>(visitor, 0xc));
    input.edges = edges;
    input.field_10 = 0;
    input.field_08 = 0;
    input.field_18 = sub_04af130(player);
    Unk_Vec4 origin = loc.m_pos;
    slot<void>(visitor, 8, player, position, &origin, &input);
}

// @func 0x0059e370
void sub_059e370()
{
    for (int i = 0; i != 2; ++i) {
        Character* player = GetPlayer(i);
        if (player) {
            slot<void>(at<void*>(player, 0x10c8), 0x170);
            slot<void>(at<void*>(player, 0x1190), 0x130);
        }
    }
}

// @func 0x0059e420
bool sub_059e420()
{
    Character* p = GetPlayer(0);
    if (!p)
        return false;
    auto* buttons = sub_07be4b0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0xb420e516)->m_buttons;
    for (int i = 0; i < buttons->m_count; ++i)
        if (buttons->m_items[i].m_type == 2)
            return true;
    return false;
}

// @func 0x0059e4d0
bool sub_059e4d0(Character* player, float threshold)
{
    return slot<bool>(at<void*>(player, 0x1138), 0x168) &&
           slot<float>(at<void*>(player, 0x1138), 0x150) > threshold;
}


// Complete and deleting destructors of the jump interface at 0x14c35a8.
// @func 0x0059e520
void sub_059e520(Unk_PlayerJump*) {}

// @func 0x0059e530
void sub_059e530(Unk_PlayerJump* p)
{
    ::operator delete(p);
}

bool sub_05a0180(Unk_JumpController* ctrl, void* edges, Unk_Vec4 direction, uint32_t group,
                 uint32_t minKey, float stick);

namespace {
// Some entry points restore the prior selection on failure even though
// sub_05a0180 itself saves it around the visitor call.
inline bool tryGroup(Unk_JumpController* ctrl, const Unk_Vec4& dir, unsigned group, float stick)
{
    Unk_PlayerJump* saved = active(ctrl);
    bool ok = sub_05a0180(ctrl, NULL, dir, group, 0, stick);
    if (!ok)
        active(ctrl) = saved;
    return ok;
}
}

// @func 0x0059f020
bool sub_059f020(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return sub_05a0180(ctrl, NULL, dir, 0, 0, stick);
}

// @func 0x0059f050
bool sub_059f050(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return tryGroup(ctrl, dir, 9, stick);
}

// @func 0x0059f0a0
bool sub_059f0a0(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return tryGroup(ctrl, dir, 10, stick);
}

// @func 0x0059f0f0
bool sub_059f0f0(Unk_JumpController* ctrl, void* edges, const Unk_Vec4& dir, float stick)
{
    if (g_15f5110[0x4d] | g_15f5110[0x13d])
        return false;
    return sub_05a0180(ctrl, edges, dir, 1, 0, stick);
}

// @func 0x0059f130
bool sub_059f130(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return sub_05a0180(ctrl, NULL, dir, 3, 0, stick);
}

// @func 0x0059f160
bool sub_059f160(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return sub_05a0180(ctrl, NULL, dir, 4, 0, stick);
}

// @func 0x0059f190
bool sub_059f190(Unk_JumpController* ctrl, void* edges)
{
    return sub_05a0180(ctrl, edges, _mm_setzero_ps(), 2, 0, 0.0f);
}

// @func 0x0059f1c0
bool sub_059f1c0(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return tryGroup(ctrl, dir, 5, stick);
}

// @func 0x0059f210
bool sub_059f210(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return tryGroup(ctrl, dir, 6, stick);
}

// @func 0x0059f260
bool sub_059f260(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return tryGroup(ctrl, dir, 7, stick);
}

// @func 0x0059f2b0
bool sub_059f2b0(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return slot<bool>(ctrl, 0x30, Unk_Vec4(dir), stick);
}

// @func 0x0059f2e0
bool sub_059f2e0(Unk_JumpController* ctrl, const Unk_Vec4& dir, float stick)
{
    return sub_05a0180(ctrl, NULL, dir, 8, 0, stick);
}

// @func 0x0059f310
Process* sub_059f310(Unk_JumpController* ctrl)
{
    auto* list = slot<Unk_JumpList*>(ctrl, 0x180);
    for (int i = int(list->count[0]) - 1; i >= 0; --i)
        if (Process* p = list->items[0][i]->vf_148())
            return p;
    return NULL;
}

// @func 0x0059f360
void sub_059f360(Unk_JumpController* ctrl, float value)
{
    at<float>(ctrl, 0x187c) = value;
}

namespace {
inline bool phaseReady(Unk_JumpController* ctrl)
{
    if (at<bool>(ctrl, 0x1881))
        return at<bool>(ctrl, 0x1880);
    auto* layer = sub_09fad80(sub_07dcc00(ctrl->m_pOwner));
    auto* state = sub_04a0e50(ctrl->m_pOwner);
    return state->m_00 || (state->m_04 >= 0 && sub_09fbd30(layer)->sub_09e2e50() >= state->m_04);
}
}

// @func 0x0059f370
void sub_059f370(Unk_JumpController* ctrl)
{
    at<int32_t>(ctrl, 0x128) = sub_0a74fc0()->m_frame;
    // 0x59f395 also passes the saved value in xmm0 to the extended entry.
    auto* jump = active(ctrl);
    slot<void>(jump, 0x18, ctrl, at<float>(ctrl, 0x187c));
    if (phaseReady(ctrl))
        active(ctrl)->vf_20(ctrl);
}

// @func 0x0059f440
void sub_059f440(Unk_JumpController* ctrl)
{
    at<Unk_PlayerJump*>(ctrl, 0x138) = active(ctrl);
    active(ctrl) = NULL;
}

// @func 0x0059f460
void sub_059f460(Unk_JumpController* ctrl, bool value)
{
    at<bool>(ctrl, 0x1881) = true;
    at<bool>(ctrl, 0x1880) = value;
}

// @func 0x0059f470
uint64_t sub_059f470(Unk_JumpController* ctrl)
{
    return at<uint64_t>(ctrl, 0x18b0);
}

// @func 0x0059f480
void sub_059f480(Unk_JumpController* ctrl, uint64_t value)
{
    at<uint32_t>(ctrl, 0x18b0) = uint32_t(value);
    at<uint8_t>(ctrl, 0x18b4) = uint8_t(value >> 32);
}

// @func 0x0059f4a0
bool sub_059f4a0(Unk_JumpController* ctrl)
{
    return !phaseReady(ctrl);
}

// @func 0x0059f520
bool sub_059f520(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return !jump || jump->vf_60();
}

// @func 0x0059f540
bool sub_059f540(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return jump && jump->vf_88();
}

// @func 0x0059f560
bool sub_059f560(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return jump && jump->vf_48();
}

// @func 0x0059f580
bool sub_059f580(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return jump && jump->vf_50();
}

// @func 0x0059f5a0
int32_t sub_059f5a0(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return jump ? jump->vf_68() : 0;
}

// @func 0x0059f5c0
void sub_059f5c0(Unk_JumpController* ctrl, Unk_FeatureEdgeRef& edge, Locator& loc)
{
    auto* jump = active(ctrl);
    if (jump)
        jump->GetEdgeData(edge, loc);
}

// @func 0x0059f5e0
bool sub_059f5e0(Unk_JumpController* ctrl)
{
    auto* jump = active(ctrl);
    return jump && jump->vf_78();
}


// Stack visitors. [V] vtable address points 0x14c3a10 and 0x14c3a30.
// The second visitor tests two groups in one edge search.
struct Unk_14c3a00 {
    virtual float vf_00();
    virtual void vf_08(Character*, const Unk_Vec4*, const Unk_Vec4*, VisitContext*);
    uint32_t playerIndex;
    bool enabled;
    uint32_t group;
    uint32_t minKey;
    float stick;
    Unk_JumpController* ctrl;
    Unk_PlayerJump* result;

    Unk_14c3a00(Unk_JumpController* c, uint32_t g, uint32_t key, float s)
        : group(g), minKey(key), stick(s), ctrl(c), result(NULL)
    {
        // The player index and enable flag are written after the other members, as in the image.
        playerIndex = at<uint32_t>(c->m_pOwner, 0x27d4);
        enabled = g != 3;
    }
};
static_assert(offsetof(Unk_14c3a00, result) == 0x28, "jump visitor result");

// The visitor is built inside this helper, so its slot sits above the caller's direction copy.
static inline Unk_PlayerJump* visitJumps(Unk_JumpController* ctrl, void* edges, Unk_Vec4* dir,
                                         const Unk_Vec4* origin, uint32_t group, uint32_t key, float stick)
{
    Unk_14c3a00 probe(ctrl, group, key, stick);
    sub_059e1c0(&probe, edges, ctrl->m_pOwner, dir, origin);
    return probe.result;
}

struct Unk_14c3a20 {
    struct Choice { uint32_t group; Unk_PlayerJump* result; };
    virtual float vf_00() { return 9.0f; } // shared default, 0x59e1b0
    virtual void vf_08(Character*, const Unk_Vec4*, const Unk_Vec4*, VisitContext*);
    uint32_t playerIndex;
    bool enabled;
    Choice* choices;
    uint32_t count;
    float stick;
    Unk_JumpController* ctrl;
};
static_assert(offsetof(Unk_14c3a20, ctrl) == 0x20, "jump visitor controller");

// @func 0x0059f600
bool sub_059f600(Unk_JumpController* ctrl, void* edges, const Unk_Vec4& dir, bool* queried,
                 void* output, uint32_t* id, float stick)
{
    if (g_15f5110[0x13d]) {
        *queried = false;
        return false;
    }
    Unk_Vec4 direction = dir;
    auto* p = visitJumps(ctrl, edges, &direction, NULL, 1, 0, stick);
    if (!p) {
        *queried = true;
        *id = 0;
        return false;
    }
    p->vf_58();
    *queried = true;
    *id = p->vf_b8();
    if (p->vf_80())
        p->vf_a8(output);
    return p->vf_80();
}

// @func 0x0059f700
bool sub_059f700(Unk_JumpController* ctrl, void* edges, bool* type3)
{
    if (g_15f5110[0x4d] | g_15f5110[0x13d])   // Q14: operand order sets the load order
        return false;
    Unk_Vec4 dir(_mm_setzero_ps());
    Unk_PlayerJump* result = visitJumps(ctrl, edges, &dir, NULL, 2, 0, 0);
    active(ctrl) = result;
    bool match = result && result->vf_68() == 3;
    bool found = active(ctrl) != NULL;
    *type3 = match;
    return found;
}

namespace {
inline Unk_PlayerJump* queryGroup(Unk_JumpController* ctrl, const Unk_Vec4& dir, uint32_t group,
                                  const Unk_Vec4* origin, float stick)
{
    return slot<Unk_PlayerJump*>(ctrl, 0x140, Unk_Vec4(dir), group, origin, 0u, stick);
}
}

// @func 0x0059f7d0
bool sub_059f7d0(Unk_JumpController* ctrl, const Unk_Vec4& dir)
{
    auto* jump = queryGroup(ctrl, dir, 6, NULL, 1.0f);
    return jump && jump->vf_80();
}

// @func 0x0059f830
bool sub_059f830(Unk_JumpController* ctrl, const Unk_Vec4& dir, const Unk_Vec4* origin, float stick)
{
    auto* jump = queryGroup(ctrl, dir, 5, origin, stick);
    active(ctrl) = jump;
    return jump && jump->vf_80();
}

// @func 0x0059f890
bool sub_059f890(Unk_JumpController* ctrl, const Unk_Vec4& dir, uint32_t group, float stick)
{
    auto* jump = queryGroup(ctrl, dir, group, NULL, stick);
    return jump && jump->vf_80();
}

// @func 0x0059f8e0
bool sub_059f8e0(Unk_JumpController* ctrl, const Unk_Vec4& dir, Unk_Vec4* out, float stick)
{
    // The slot is loaded before the direction copy is built [V 0x59f905: call rax].
    using QueryFn = Unk_PlayerJump* (*)(void*, Unk_Vec4, uint32_t, const Unk_Vec4*, uint32_t, float);
    QueryFn query = at<QueryFn>(at<void*>(ctrl, 0), 0x140);
    auto* jump = query(ctrl, Unk_Vec4(dir), 0u, NULL, 0u, stick);
    if (!jump || !jump->vf_80())
        return false;
    Unk_Vec4 v = jump->vf_38();
    // [V] 0x59f9a8 rejects negative length only (zero accepted).
    // Q14: swapped-pair add order of the dot product.
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v.m, v.m))) < 0)
        return false;
    *out = v;
    return true;
}

// @func 0x0059f9d0
void sub_059f9d0(Unk_JumpController* ctrl, void* edges, const Unk_Vec4* dir, bool* ok, bool* found,
                 bool* type3, bool* flag, void* output, uint32_t* id, float stick)
{
    if (g_15f5110[0x13d]) {
        // [V] These writes do not skip the following search.
        *flag = false;
        *found = false;
        *ok = false;
        *type3 = false;
    }
    Unk_14c3a20::Choice choices[] = { {1, NULL}, {2, NULL} };
    Unk_14c3a20 probe;
    probe.playerIndex = at<uint32_t>(ctrl->m_pOwner, 0x27d4);
    probe.enabled = true;
    probe.choices = choices;
    probe.count = 2;
    probe.stick = stick;
    probe.ctrl = ctrl;
    sub_059e1c0(&probe, edges, ctrl->m_pOwner, dir, NULL);
    auto*& a = choices[0].result;
    auto*& b = choices[1].result;
    *ok = a && a->vf_80();
    *flag = a && a->vf_58();
    *id = a ? a->vf_b8() : 0;
    *found = b != NULL;
    *type3 = b && b->vf_68() == 3;
    if (*ok)
        a->vf_a8(output);
}

// @func 0x0059fb00
Unk_PlayerJump* sub_059fb00(Unk_JumpController* ctrl, const Unk_Vec4& dir, uint32_t group,
                            const Unk_Vec4* origin, uint32_t minKey, float stick)
{
    Unk_Vec4 direction = dir;
    return visitJumps(ctrl, NULL, &direction, origin, group, minKey, stick);
}

// @func 0x0059fb80
Unk_Vec4 sub_059fb80(Unk_JumpController* ctrl)
{
    auto* p = active(ctrl);
    return p ? p->vf_98() : Unk_Vec4(_mm_set_ss(1.0f));
}

// @func 0x0059fbc0
bool sub_059fbc0(Unk_JumpController* ctrl, const Unk_Vec4& dir)
{
    auto* p = active(ctrl);
    return p && p->vf_90(ctrl, dir);
}

// @func 0x0059fc00
Unk_PlayerJump* sub_059fc00(Unk_JumpController* ctrl)
{
    return active(ctrl);
}

// @func 0x0059fc10
bool sub_059fc10(Unk_JumpController* ctrl)
{
    return at<bool>(ctrl, 0x12c);
}

// @func 0x0059fc20
int32_t* sub_059fc20(int32_t* out, Unk_JumpController* ctrl)
{
    *out = at<int32_t>(ctrl, 0x128);
    return out;
}

// @func 0x005a0040
void* sub_05a0040(Unk_JumpController* ctrl, uint32_t group)
{
    return group == 0 ? &at<uint8_t>(ctrl, 0x140) : NULL;
}

// @func 0x005a0050
Unk_JumpList* sub_05a0050(Unk_JumpController* ctrl)
{
    return jumpList(ctrl);
}

// @func 0x005a0060
Unk_JumpAuxList* sub_05a0060(Unk_JumpController* ctrl)
{
    return auxList(ctrl);
}

// @func 0x005a0070
const void* sub_05a0070(Unk_JumpController* ctrl)
{
    return LookupPointer(at<uint32_t>(ctrl, 0x1878));
}

// @func 0x005a0080
uint32_t sub_05a0080(Unk_JumpController* ctrl)
{
    return at<uint32_t>(ctrl, 0x1878);
}

// @func 0x005a0090
bool sub_05a0090(Unk_JumpController* ctrl, void* arg)
{
    auto* p = active(ctrl);
    return p && p->vf_150(ctrl->m_pOwner, arg);
}

// @func 0x005a00c0
float sub_05a00c0(Unk_JumpController* ctrl)
{
    auto* p = active(ctrl);
    if (!p)
        p = at<Unk_PlayerJump*>(ctrl, 0x138);
    return p ? p->vf_f8() : 1.0f;
}

// @func 0x005a00f0
void sub_05a00f0(Unk_JumpController* ctrl, const Unk_FeatureEdgeRef* edge, const Unk_Vec4& pos)
{
    Unk_FeatureEdgeRef* dst = &at<Unk_FeatureEdgeRef>(ctrl, 0x1888);
    RigidBody* body = edge->m_handle.ToBody();
    dst->sub_06eba20(body, edge->m_pSrcEdge);
    at<Unk_Vec4>(ctrl, 0x18a0) = pos;
}

// @func 0x005a0140
Unk_FeatureEdgeRef sub_05a0140(Unk_JumpController* ctrl)
{
    return at<Unk_FeatureEdgeRef>(ctrl, 0x1888);   // copy constructor: edge pointer, then the 16-byte handle
}

// @func 0x005a0160
Unk_Vec4 sub_05a0160(Unk_JumpController* ctrl)
{
    return at<Unk_Vec4>(ctrl, 0x18a0);
}

// @func 0x005a0170
bool sub_05a0170(Unk_JumpController* ctrl)
{
    return at<bool>(ctrl, 0x1882);
}


namespace {
inline Process* playerHandle(Character* player, unsigned offset)
{
    return Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(player, offset), at<uint32_t>(player, offset + 8));
}
}

// @func 0x005a0180
bool sub_05a0180(Unk_JumpController* ctrl, void* edges, Unk_Vec4 direction, uint32_t group,
                 uint32_t minKey, float stick)
{
    if (group != 3 && g_15f5110[0x11b])
        return false;
    if (sub_04a5810(ctrl->m_pOwner))
        return false;
    if (at<bool>(ctrl->m_pOwner, 0x1f92)) {
        auto* a = playerHandle(ctrl->m_pOwner, 0x1fd0);
        auto* b = playerHandle(ctrl->m_pOwner, 0x1fe0);
        if ((a && slot<bool>(a, 0x550)) || (b && slot<bool>(b, 0x550)))
            return false;
    }
    auto* saved = active(ctrl);
    Unk_Vec4 dir = direction;
    Unk_PlayerJump* found = visitJumps(ctrl, edges, &dir, NULL, group, minKey, stick);
    active(ctrl) = found;
    if (!found) {
        active(ctrl) = saved;
        return false;
    }
    ctrl->sub_07f4e80(0, true);
    at<bool>(ctrl, 0x1880) = false;
    at<bool>(ctrl, 0x1881) = false;
    Process* target = sub_04ab190();
    void* attached = NULL;
    if (target && active(ctrl)->vf_c0(&attached)) {
        auto* p = static_cast<Process*>(attached);
        while (p && p->field_30 != 0xf812794b)
            p = static_cast<NdLocatableObject*>(p)->sub_07cdfc0();
        if (p != target) {
            Unk_BoxedValue result, args[4];
            for (auto& arg : args) {
                arg.m_value = 0;
                arg.m_type = 0;
            }
            sub_0a71ca0(&result, NULL, 0, 0x301ce737, target->m_pHandle, target->field_8c,
                        &args[3], &args[2], &args[1], &args[0]);
        }
    }
    active(ctrl)->vf_40(ctrl);
    at<bool>(ctrl, 0x12c) = active(ctrl)->vf_a0();
    return true;
}

// @func 0x005a0550
float Unk_14c3a00::vf_00()
{
    return group == 3 ? 1.1f : 9.0f;
}

namespace {
inline void applyFilter(Unk_JumpController* ctrl, uint32_t group, Character* player,
                        const Unk_Vec4* direction, const Unk_Vec4* origin, VisitContext* input)
{
    if (slot<void*>(ctrl, 0x178, group)) {
        void* filter = slot<void*>(ctrl, 0x178, group);
        float scale = player->vf_1a0();
        sub_05836d0(filter, direction, *origin, input, false, scale);
    }
}
inline Unk_PlayerJump* selectJump(Unk_JumpController* ctrl, Character* player, uint32_t group,
                                   const uint32_t* minimum, const Unk_Vec4* direction,
                                   VisitContext* input, float stick)
{
    auto* list = slot<Unk_JumpList*>(at<void*>(player, 0x10c8), 0x180);
    for (int i = int(list->count[group]) - 1; i >= 0; --i) {
        auto*& jump = list->items[group][i];
        if (minimum && uint32_t(jump->m_kind) < *minimum)
            break;
        if (!jump->m_18)
            continue;
        auto* p = jump;
        Unk_Vec4 pos = at<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
        Unk_Vec4 dir = *direction;
        if (p->vf_30(ctrl, pos, &dir, &input->edges, stick))
            return jump;
    }
    return NULL;
}
}

// @func 0x005a0570
void Unk_14c3a00::vf_08(Character* player, const Unk_Vec4* dir, const Unk_Vec4* origin, VisitContext* input)
{
    applyFilter(ctrl, group, player, dir, origin, input);
    result = NULL;
    result = selectJump(ctrl, player, group, &minKey, dir, input, stick);
}

// @func 0x005a0740
void Unk_14c3a20::vf_08(Character* player, const Unk_Vec4* dir, const Unk_Vec4* origin, VisitContext* input)
{
    for (uint32_t i = 0; i < count; ++i) {
        choices[i].result = NULL;
        applyFilter(ctrl, choices[i].group, player, dir, origin, input);
        if (auto* p = selectJump(ctrl, player, choices[i].group, NULL, dir, input, stick))
            choices[i].result = p;
    }
}


// Jump motion. [V] +0x40 uses the 300 Hz process clock. The time limit
// clamps the height in 0x59dd60 but never the horizontal coordinates.
namespace {
inline float lower(float a, float b) { return a < b ? a : b; }
inline float higher(float a, float b) { return a > b ? a : b; }
inline float unit(float x) { return lower(higher(x, 0), 1); }
inline float laneY(__m128 v) { return _mm_cvtss_f32(UnkV_Splat1(v)); }
inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 2); }
inline __m128 normalizedXZ(__m128 v)
{
    __m128 n = UnkV_Dot3P(v, v);
    return _mm_blendv_ps(_mm_setr_ps(0, 0, 1, 0), _mm_mul_ps(v, UnkV_RsqrtNR(n)),
                         _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
}
inline float length3(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
}
inline float elapsed(Unk_JumpMotion* p)
{
    return float(int32_t(uint32_t(sub_0a74fc0()->m_frame) - uint32_t(p->start))) / 300.0f;
}
inline __m128 positionAt(Unk_JumpMotion* p, __m128 t)
{
    __m128 pos = _mm_add_ps(p->origin.m, _mm_mul_ps(p->velocity.m, t));
    __m128 y = _mm_add_ps(UnkV_Splat1(p->origin.m), _mm_mul_ps(t, UnkV_Splat1(p->velocity.m)));
    y = _mm_sub_ps(y, _mm_mul_ps(t, _mm_mul_ps(t, _mm_set1_ps(p->gravity * 0.5f))));
    return _mm_blend_ps(pos, y, 2);
}
}

// @func 0x0059d5d0
void sub_059d5d0(Unk_JumpMotion* p, const Unk_Vec4& from, const Unk_Vec4& to, float gravity)
{
    p->gravity = gravity;
    Unk_Vec4 dir(normalizedXZ(flat(_mm_sub_ps(to.m, from.m))));
    Unk_Vec4 q = sub_0c6e230(dir, _mm_setr_ps(0, 1, 0, 0), true);
    slot<void>(p, 0x18, from, to, q, gravity);
}

// @func 0x0059d6e0
void sub_059d6e0(Unk_JumpMotion* p, const Unk_Vec4& from, const Unk_Vec4& to,
                 const Unk_Vec4& facing, float gravity)
{
    p->gravity = gravity;
    __m128 d = _mm_sub_ps(to.m, from.m);
    float y = laneY(d);
    __m128 horizontal = flat(d);
    float distance = length3(horizontal);
    float a = unit(y / 3.0f);
    float launch = a * 6.75f + (1 - a) * 2.5f;
    float root = sqrtf(launch * launch + (gravity * -2.0f) * y);
    float t = higher((root - launch) / -gravity, (-launch - root) / -gravity);
    float b = unit((distance - 1.0f) / 5.0f);
    float speed = b * 5.5f + (1 - b) * 4.5f;
    t = higher(t, distance / speed);
    __m128 v = _mm_mul_ps(normalizedXZ(horizontal), _mm_set1_ps(distance / t));
    v = _mm_blend_ps(v, _mm_set1_ps((y + (gravity * 0.5f) * (t * t)) / t), 2);
    slot<void>(p, 0x10, from, Unk_Vec4(v), facing, gravity);
    p->duration = t;
}

// @func 0x0059d8b0
void sub_059d8b0(Unk_JumpMotion* p, const Unk_Vec4& from, const Unk_Vec4& velocity, float gravity)
{
    p->gravity = gravity;
    Unk_Vec4 dir(normalizedXZ(flat(velocity.m)));
    Unk_Vec4 q = sub_0c6e230(dir, _mm_setr_ps(0, 1, 0, 0), true);
    slot<void>(p, 0x10, from, velocity, q, gravity);
}

// @func 0x0059d9c0
void sub_059d9c0(Unk_JumpMotion* p, const Unk_Vec4& from, const Unk_Vec4& velocity,
                 const Unk_Vec4& facing, float gravity)
{
    p->gravity = gravity;
    p->rotation = facing;
    p->velocity = velocity;
    p->origin = from;
    p->rate = 0;
    p->ended = false;
    p->duration = -1;
    p->start = sub_0a74fc0()->m_frame;
}

// @func 0x0059da10
bool sub_059da10(Unk_JumpMotion* p)
{
    return p->duration > 0 && p->ended;
}

// @func 0x0059da30
void sub_059da30(Unk_JumpMotion* p)
{
    p->duration = -1;
}

// @func 0x0059da40
Unk_Vec4 sub_059da40(Unk_JumpMotion* p, const Unk_Vec4& current)
{
    float dot = _mm_cvtss_f32(UnkV_Dot4(current.m, p->rotation.m));
    float angle = acosf(lower(higher(dot, -1), 1));
    float dt = GetProcessDeltaTime();
    float x = dt * 10.0f;
    float decay = 1.0f / (((x + 1.0f) + x * (x * 0.48f)) + x * (x * (x * 0.235f)));
    float step = dt * (angle * 10.0f + p->rate);
    p->rate = (p->rate - step * 10.0f) * decay;
    if (angle > 0.001f) {
        float t = (angle - ((angle + step) * decay + 0.0f)) / angle;
        __m128 q = sub_0cd19b0(current, p->rotation, _mm_set1_ps(t)).m;
        return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    }
    return current;
}

// @func 0x0059dbc0
Unk_Vec4 sub_059dbc0(Unk_JumpMotion* p, const Unk_Vec4& offset)
{
    float t = elapsed(p);
    __m128 next = _mm_add_ps(_mm_set1_ps(GetProcessDeltaTime() + t), offset.m);
    __m128 now = _mm_set1_ps(elapsed(p));
    if (_mm_cvtss_f32(next) > p->duration)
        p->ended = true;
    return _mm_sub_ps(positionAt(p, next), positionAt(p, now));
}

// @func 0x0059dcd0
Unk_Vec4 sub_059dcd0(Unk_JumpMotion* p)
{
    return slot<Unk_Vec4>(p, 0x48, Unk_Vec4(_mm_setzero_ps()));
}

// @func 0x0059dd00
float sub_059dd00(Unk_JumpMotion* p)
{
    return float(int32_t(uint32_t(sub_0a74fc0()->m_frame) - uint32_t(p->start))) / -300.0f + p->duration;
}

// @func 0x0059dd30
Unk_Vec4 sub_059dd30(Unk_JumpMotion* p)
{
    return slot<Unk_Vec4>(p, 0x58, Unk_Vec4(_mm_setzero_ps()));
}

// @func 0x0059dd60
Unk_Vec4 sub_059dd60(Unk_JumpMotion* p, const Unk_Vec4& offset)
{
    float t = elapsed(p) + _mm_cvtss_f32(offset.m);
    __m128 pos = _mm_add_ps(p->origin.m, _mm_mul_ps(p->velocity.m, _mm_set1_ps(t)));
    if (t > p->duration && p->duration > 0) {
        t = p->duration;
        p->ended = true;
    }
    float y = laneY(p->origin.m) + laneY(p->velocity.m) * t - t * (t * (p->gravity * 0.5f));
    return _mm_blend_ps(pos, _mm_set1_ps(y), 2);
}

// @func 0x0059de20
void sub_059de20(Unk_JumpMotion* p, const Unk_Vec4& rotation)
{
    // [V] Rotate both velocity and orientation. Preserve the fourth SIMD
    // lane of the velocity calculation rather than assuming it is zero.
    const __m128 q = rotation.m;
    const __m128 v = p->velocity.m;
    const __m128 w = UnkV_Splat3(q);
    __m128 d = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(v, 9)), _mm_mul_ps(_mm_permute_ps(q, 9), v));
    __m128 cross = _mm_permute_ps(d, 9);
    __m128 r = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(cross, 9)), _mm_permute_ps(_mm_mul_ps(q, d), 9));
    r = _mm_add_ps(_mm_mul_ps(w, cross), _mm_permute_ps(r, 9));
    p->velocity.m = _mm_add_ps(v, _mm_add_ps(r, r));

    __m128 a = p->rotation.m;
    __m128 neg = _mm_sub_ps(_mm_setzero_ps(), a);
    __m128 x = _mm_shuffle_ps(a, neg, 0x1b);
    __m128 y = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(neg, a, 9)), 1));
    __m128 z = _mm_permute_ps(_mm_blend_ps(neg, a, 10), 0xb1);
    __m128 product = _mm_add_ps(_mm_mul_ps(a, w), _mm_setzero_ps());
    product = _mm_add_ps(_mm_mul_ps(x, UnkV_Splat0(q)), product);
    product = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(q), y), product);
    p->rotation.m = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(q), z), product);
}

// @func 0x0059def0
Unk_Vec4 sub_059def0(Unk_JumpMotion* p)
{
    float t = elapsed(p);
    return _mm_blend_ps(p->velocity.m, _mm_sub_ps(_mm_permute_ps(p->velocity.m, 0x55), _mm_set1_ps(t * p->gravity)), 2);
}

// @func 0x0059df50
void sub_059df50(Unk_JumpMotion* p, BoundFrame* from, BoundFrame* to,
                 const Unk_Vec4& facing, float gravity)
{
    p->gravity = gravity;
    __m128 end = to->GetLocatorWs().m_pos.m;
    __m128 d = _mm_sub_ps(end, from->GetLocatorWs().m_pos.m);
    float y = laneY(d);
    float distance = length3(d);
    float a = unit((distance - 0.5f) / 3.5f);
    float speed = a * 6.5f + (1 - a) * 5.5f;
    float t = higher(distance / speed, y / 5.0f);
    __m128 horizontal = flat(d);
    __m128 v = _mm_mul_ps(normalizedXZ(horizontal), _mm_set1_ps(length3(horizontal) / t));
    // [V] This variant uses 5.0 regardless of the gravity stored for later evaluation.
    v = _mm_blend_ps(v, _mm_set1_ps((y + (t * t) * 5.0f) / t), 2);
    sub_059d9c0(p, from->GetLocatorWs().m_pos, Unk_Vec4(v), facing, gravity);
    p->duration = t;
}

// @func 0x0059e170
float sub_059e170(Unk_JumpMotion* p)
{
    return lower(1.0f, elapsed(p) / p->duration);
}


namespace {
// [V] Position and stick are both copied before each candidate call.
// The flag and edge array belong to the same transient query.
inline Unk_Vec4 probeDirection(Unk_JumpController* ctrl)
{
    __m128 stick = sub_07be3d0(&at<Unk_PlayerJoypad>(ctrl->m_pOwner, 0x1cb0), 0).m;
    __m128 q = at<BoundFrame>(ctrl->m_pOwner, 0xd0).GetLocatorWs().m_rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 sq = _mm_mul_ps(q, q);
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 f = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    f = _mm_add_ps(_mm_add_ps(f, f), _mm_setr_ps(0, 0, 1, 0));
    f = _mm_mul_ps(f, _mm_setr_ps(1, 0, 1, 0));
    f = _mm_mul_ps(f, UnkV_RsqrtNR(UnkV_Dot3(f, f)));
    __m128 n = UnkV_Dot3(stick, stick);
    return _mm_blendv_ps(f, _mm_mul_ps(stick, UnkV_RsqrtNR(n)), _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
}
}

// @func 0x005a0920
void DoKickProbes(Unk_JumpController* ctrl, uint32_t group, const Unk_Vec4* direction,
                  VisitContext* input, float scale)
{
    void* owner = NULL;
    switch (group) {
    case 0: owner = &at<uint8_t>(ctrl, 0x600); break;
    case 1: owner = &at<uint8_t>(ctrl, 0x610); break;
    case 9: owner = &at<uint8_t>(ctrl, 0x620); break;
    case 10: owner = &at<uint8_t>(ctrl, 0x630); break;
    }
    auto* list = jumpList(ctrl);
    uint32_t count = list->count[group];
    for (uint32_t i = 0; i < count; ++i) {
        auto* p = list->items[group][i];
        Unk_Vec4 pos = at<BoundFrame>(ctrl->m_pOwner, 0xd0).GetLocatorWs().m_pos;
        Unk_Vec4 dir = *direction;
        p->vf_138(ctrl, pos, &dir, &input->edges, 1.0f);
    }
    if (owner) {
        Character* player = ctrl->m_pOwner;
        Unk_Vec4 pos = at<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos;
        slot<void>(owner, 0x10, player, pos, direction, input->edges);
    }
    for (uint32_t i = 0; i < count; ++i)
        list->items[group][i]->vf_140(scale);
    RECON_ASSERT(static_cast<EdgeArray*>(input->edges)->data != NULL,
                 "envData.m_pEdges->array_pointer() != NULL", JUMP_FILE, "DoKickProbes", 0x6b8);
    if (void* filter = slot<void*>(ctrl, 0x178, group)) {
        Unk_Vec4 pos = at<BoundFrame>(ctrl->m_pOwner, 0xd0).GetLocatorWs().m_pos;
        sub_0582c10(filter, direction, pos, input, scale);
    }
    RECON_ASSERT(static_cast<EdgeArray*>(input->edges)->data != NULL,
                 "envData.m_pEdges->array_pointer() != NULL", JUMP_FILE, "DoKickProbes", 0x6be);
}

// @func 0x0059fc30
void KickProbes(Unk_JumpController* ctrl)
{
    ScopedTempAllocator temp("", 0, "");
    at<bool>(ctrl, 0x1882) = false;
    VisitContext input = {};
    input.field_20 = slot<void*>(at<void*>(ctrl->m_pOwner, 0x10c8), 0x190);
    Unk_Vec4 dir = probeDirection(ctrl);
    Unk_FeatureSphere sphere;
    sphere.m_sphere = _mm_blend_ps(at<BoundFrame>(ctrl->m_pOwner, 0xd0).GetLocatorWs().m_pos.m,
                                    _mm_set1_ps(9.0f), 8);
    sphere.field_10 = dir.m;
    auto* edges = collectEdges(ctrl->m_pOwner, sphere, true);
    input.edges = edges;
    input.field_10 = 0;
    input.field_08 = 0;
    input.field_18 = sub_04af130(ctrl->m_pOwner);
    float scale = ctrl->m_pOwner->vf_1a0();
    RECON_ASSERT(edges->data != NULL, "envData.m_pEdges->array_pointer() != NULL", JUMP_FILE,
                 "KickProbes", 0x673);
    uint32_t state = sub_0a7f240(ctrl->m_pOwner);
    if (state == 0xd69dcc37 || state == 0xc82cc954) {
        DoKickProbes(ctrl, 1, &dir, &input, scale);
        return;
    }
    bool pressed = sub_07be4e0(&at<Unk_PlayerJoypad>(ctrl->m_pOwner, 0x1cb0), 0xb420e516, false);
    if (state == 0xb713a9fd) {
        if (pressed) {
            at<bool>(ctrl, 0x1882) = true;
            DoKickProbes(ctrl, 9, &dir, &input, scale);
            DoKickProbes(ctrl, 10, &dir, &input, scale);
        }
    } else {
        if (pressed) {
            at<bool>(ctrl, 0x1882) = true;
            DoKickProbes(ctrl, 0, &dir, &input, scale);
        }
        DoKickProbes(ctrl, 3, &dir, &input, scale);
    }
}

// [I] Complete controller storage is 0x18c0 bytes. The base is the
// existing move-action controller; remaining partial views use offsets.
// @func 0x0059e540
void sub_059e540(Unk_JumpController* ctrl)
{
    new (ctrl) Unk_JumpController;
    at<const uintptr_t*>(ctrl, 0) = vt_14c3820 + 2;
    at<int32_t>(ctrl, 0x128) = 0;
    at<const uintptr_t*>(ctrl, 0x140) = vt_14bfc00 + 2;
    at<const uintptr_t*>(ctrl, 0x148) = vt_14bfc00 + 18;
    at<Unk_Vec4>(ctrl, 0x160).m = _mm_setzero_ps();
    at<uint64_t>(ctrl, 0x190) = 0;
    at<uint32_t>(ctrl, 0x198) = 0;
    at<float>(ctrl, 0x1a4) = 20;
    new (&at<BoundFrame>(ctrl, 0x1c0)) BoundFrame;
    sub_0936f00(&at<Unk_CastJob>(ctrl, 0x220));
    at<Unk_Vec4>(ctrl, 0x2f0).m = _mm_setzero_ps();
    sub_0936f00(&at<Unk_CastJob>(ctrl, 0x300));
    at<uint32_t>(ctrl, 0x3d0) = 0;
    at<Unk_Vec4>(ctrl, 0x3e0).m = _mm_setzero_ps();
    sub_0936f00(&at<Unk_CastJob>(ctrl, 0x3f0));
    at<uint32_t>(ctrl, 0x4c0) = 0;
    sub_0936f00(&at<Unk_CastJob>(ctrl, 0x4f0));
    at<uint32_t>(ctrl, 0x5c4) = 0;
    at<Unk_Vec4>(ctrl, 0x150).m = _mm_set1_ps(cosf(at<float>(ctrl, 0x1a4) * 0.017453292f));
    at<bool>(ctrl, 0x1ac) = false;
    at<bool>(ctrl, 0x5c0) = false;
    at<const uintptr_t*>(ctrl, 0x140) = vt_14bfca8 + 2;
    at<const uintptr_t*>(ctrl, 0x148) = vt_14bfca8 + 18;
    at<Unk_Vec4>(ctrl, 0x160).m = _mm_set1_ps(-0.5f);
    at<float>(ctrl, 0x5f0) = 2.478f;
    at<float>(ctrl, 0x5f4) = 3.614f;
    for (size_t offset = 0x600; offset <= 0x630; offset += 0x10) {
        at<const uintptr_t*>(ctrl, offset) = (offset == 0x610 ? vt_14c1988 : vt_14c1960) + 2;
        at<void*>(ctrl, offset + 8) = NULL;
    }
    sub_059cc80(jumpList(ctrl));
    sub_059d360(auxList(ctrl));
    new (&at<Unk_FeatureEdgeRef>(ctrl, 0x1888)) Unk_FeatureEdgeRef(NULL, NULL);
    at<uint32_t>(ctrl, 0x18b0) = 0;
    at<uint8_t>(ctrl, 0x18b4) = 0;
    at<bool>(ctrl, 0x1880) = false;
    at<bool>(ctrl, 0x1881) = false;
    at<int32_t>(ctrl, 0x128) = 0;
    active(ctrl) = NULL;
    at<Unk_PlayerJump*>(ctrl, 0x138) = NULL;
    at<bool>(ctrl, 0x12c) = true;
    sub_059ce00(jumpList(ctrl));
    sub_059d420(auxList(ctrl));
    slot<void>(g_156abf0, 0x30, "Jumps");
    at<Unk_Vec4>(ctrl, 0x18a0).m = _mm_setzero_ps();
    at<bool>(ctrl, 0x1882) = false;
}

// @func 0x0059e3f0
Unk_JumpController* sub_059e3f0()
{
    auto* ctrl = static_cast<Unk_JumpController*>(::operator new(0x18c0));
    sub_059e540(ctrl);
    return ctrl;
}

// @func 0x0059eaa0
void sub_059eaa0(Unk_JumpController* ctrl)
{
    at<const uintptr_t*>(ctrl, 0) = vt_14c3820 + 2;
    sub_0590710(&at<uint8_t>(ctrl, 0x630));
    sub_0590710(&at<uint8_t>(ctrl, 0x620));
    sub_0590710(&at<uint8_t>(ctrl, 0x610));
    sub_0590710(&at<uint8_t>(ctrl, 0x600));
    at<const uintptr_t*>(ctrl, 0x140) = vt_14bfc00 + 2;
    at<const uintptr_t*>(ctrl, 0x148) = vt_14bfc00 + 18;
    sub_0927c10(&at<Unk_CastJob>(ctrl, 0x4f0));
    sub_0927c10(&at<Unk_CastJob>(ctrl, 0x3f0));
    sub_0927c10(&at<Unk_CastJob>(ctrl, 0x300));
    sub_0927c10(&at<Unk_CastJob>(ctrl, 0x220));
    ctrl->Unk_JumpController::~Unk_JumpController();
}

// @func 0x0059eb60
void sub_059eb60(Unk_JumpController* ctrl)
{
    sub_059eaa0(ctrl);
    ::operator delete(ctrl);
}

// @func 0x0059ec30
void sub_059ec30(Unk_JumpController* ctrl, Character* player, PlayerMoveSequencer* sequencer)
{
    at<uint32_t>(ctrl, 0x5c4) = at<uint32_t>(player, 0x27d4);
    ctrl->MoveActionController::vf_10(player, sequencer);
    at<uint32_t>(ctrl, 0x1878) = 0xd9eccf9f;
    auto* settings = slot<const void*>(ctrl, 0x190);
    CreateClimbJumpEdgeFilter(player, settings, &at<uint8_t>(ctrl, 0x600));
    CreateFromEdgeJumpEdgeFilter(player, settings, &at<uint8_t>(ctrl, 0x610));
    CreateFromSwimClimbJumpEdgeFilter(player, settings, &at<uint8_t>(ctrl, 0x620));
    CreateFromSwimToLadderJumpEdgeFilter(player, settings, &at<uint8_t>(ctrl, 0x630));
}

// @func 0x0059ecc0
void sub_059ecc0(Unk_JumpController* ctrl, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    fixup(active(ctrl), delta, lo, hi);
    fixup(at<Unk_PlayerJump*>(ctrl, 0x138), delta, lo, hi);
    sub_059d070(jumpList(ctrl), delta, lo, hi);
    sub_059d490(auxList(ctrl), delta, lo, hi);
    for (size_t offset = 0x608; offset <= 0x638; offset += 0x10) {
        void*& p = at<void*>(ctrl, offset);
        slot<void>(p, 0x18, delta, lo, hi);
        fixup(p, delta, lo, hi);
    }
    ctrl->MoveActionController::vf_18(delta, lo, hi);
    slot<void>(g_156abf0, 0x30, "Jumps");
}

// @func 0x0059ef50
void sub_059ef50(Unk_JumpController* ctrl)
{
    sub_059cd50(jumpList(ctrl));
    sub_059d3b0(auxList(ctrl));
    ctrl->MoveActionController::vf_20();
}


// [N] Player::Jump state, registered at 0x5a174b.
// [V] vtable 0x14c3a50, 19 entries including both destructor variants.
class Unk_PlayerJumpState : public Unk_PlayerStateBase
{
public:
    ~Unk_PlayerJumpState() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    Unk_Vec4 vf_50() override;
    void vf_58() override;
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* record, void* mem);

    bool m_18, m_19;
};
static_assert(sizeof(Unk_PlayerJumpState) == 0x20, "Player::Jump allocation");

Unk_StateRecord g_15f7c18;
static volatile uint32_t g_15f78f8; // [V] cleared at 0x5a1712, other uses unknown

// @func 0x0059e490
Unk_ProcessStateObj* Unk_PlayerJumpState::StateFactory(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_PlayerJumpState;
    state->m_pRecord = record;
    return state;
}

// @func 0x0059e4c0
bool sub_059e4c0(Process* p)
{
    return sub_0a802a0(p, &g_15f7c18);
}

// @func 0x005a0c10 sym=_ZN19Unk_PlayerJumpStateD1Ev
Unk_PlayerJumpState::~Unk_PlayerJumpState()
{
}

// @func 0x005a0c20 sym=_ZN19Unk_PlayerJumpStateD0Ev

namespace {
inline Unk_JumpController* jumpController(Process* player)
{
    return at<Unk_JumpController*>(player, 0x10c8);
}
inline Unk_PlayerJump* currentJump(Process* player)
{
    return slot<Unk_PlayerJump*>(jumpController(player), 0x158);
}
}

// @func 0x005a0c40
void Unk_PlayerJumpState::Enter()
{
    m_18 = false;
    auto* p = static_cast<Character*>(m_pOwner);
    sub_059c550(p);
    if (slot<bool>(jumpController(p), 0xd8))
        slot<void>(at<void*>(p, 0x10b0), 0x58, 0.2f);
    else
        slot<void>(at<void*>(p, 0x10b0), 0x98, 0.0f);
    if (slot<bool>(jumpController(p), 0xe0)) {
        if (slot<void*>(p, 0x720))
            m_18 = true;
        slot<void>(at<void*>(p, 0x1088), 0x1b8);
    }
    auto* jump = currentJump(p);
    if (jump && (jump->m_0c != 3 || jump->m_kind != 2))
        at<bool>(p, 0x1e18) = false;
    m_19 = false;
}

// @func 0x005a0d10
void Unk_PlayerJumpState::Exit()
{
    auto* p = static_cast<Character*>(m_pOwner);
    auto* jump = currentJump(p);
    jump->vf_28(jumpController(p));
    void* action = at<void*>(p, 0x10d8);
    slot<void>(action, 0x68, jump->vf_d8());
    if (!sub_0a7f1e0(p, 0x5ec9a3e7)) {
        slot<void>(jumpController(p), 0xa8);
        auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
        overlays->sub_09ee180(sub_04b0050("jump-high"), false);
    }
    slot<void>(at<void*>(p, 0x1180), 0xc0);
    if (m_18 && !sub_0a7f1e0(p, 0xd69dcc37))
        slot<void>(at<void*>(p, 0x1088), 0x60, 1);
    if (!sub_0a7f1e0(p, 0xf60bc7de))
        at<bool>(p, 0x1e18) = false;
}

namespace {
// [V] 0x5a0f6a and 0x5a1135. Both paths refresh the bound frame,
// only the first forwards the new data to the player's edge controller.
inline void bindJumpEdge(Character* p, bool notify)
{
    Locator loc = sub_044cfb0(p)->GetLocatorWs();
    auto ref = sub_044cfd0(p);
    auto* edge = &ref;
    slot<void>(jumpController(p), 0xf8, edge, &loc);
    at<Unk_FeatureEdgeRef>(p, 0x24f0).sub_06eba20(edge->m_handle.ToBody(), edge->m_pSrcEdge);
    RigidBody* body = edge->m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    BoundFrame& frame = at<BoundFrame>(p, 0x2490);
    frame = BoundFrame(loc, Unk_Binding(body));
    if (notify) {
        Unk_FeatureEdgeRef copy = *edge;
        slot<void>(at<void*>(p, 0x10a0), 0x158, &copy, &frame);
    }
}

inline void applyJumpMotion(Character* p, unsigned positionOffset)
{
    __m128 q = at<BoundFrame>(p, 0xd0).GetLocatorWs().m_rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 sq = _mm_mul_ps(q, q);
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 f = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    f = _mm_add_ps(_mm_add_ps(f, f), _mm_setr_ps(0, 0, 1, 0));
    __m128 down = _mm_setr_ps(0, -1, 0, -1);
    f = _mm_add_ps(f, down);
    __m128 n = UnkV_Dot3(f, f);
    Unk_Vec4 dir(_mm_blendv_ps(down, _mm_mul_ps(f, UnkV_RsqrtNR(n)), _mm_cmplt_ps(_mm_set1_ps(1e-30f), n)));
    sub_04ccf20(at<BoundFrame>(p, positionOffset).GetLocatorWs().m_pos, p, &dir);
}

inline void finishJump(Character* p, Unk_PlayerJoypad* pad)
{
    switch (slot<int>(jumpController(p), 0xf0)) {
    case 0:
        applyJumpMotion(p, 0xd0);
        if (!slot<bool>(jumpController(p), 0xd0) ||
            (sub_07f9950(&at<Unk_NdPlayerCollision>(p, 0x1e30)) &&
             sub_09cd890(sub_09fad80(sub_07dcc00(p))) != 0x80d3cabd)) {
            if (slot<void*>(at<void*>(p, 0x11a0), 0x40) &&
                (at<uint8_t>(slot<void*>(at<void*>(p, 0x11a0), 0x40), 0x519) & 0x10))
                slot<void>(p, 0xad8);
            else
                sub_04b1590(p);
            break;
        }
        // Fall through.
    case 1:
        slot<void>(p, 0xa60);
        break;
    case 2:
        slot<void>(p, 0xa68);
        break;
    case 3:
        applyJumpMotion(p, 0x2490);
        slot<void>(p, 0xa38);
        break;
    case 4:
        sub_04b1590(p);
        break;
    case 5:
        slot<void>(p, 0xa90);
        break;
    case 6: {
        auto* ctrl = jumpController(p);
        Unk_Vec4 dir = sub_07be3d0(pad, 0);
        float strength = sub_07be490(pad, 0);
        if (slot<bool>(ctrl, 0x30, dir, strength))
            slot<void>(p, 0xa48);
        else
            sub_04b1590(p);
        break;
    }
    default:
        sub_0c84610(2);
        sub_0c84640("Unknown desired jump state\n");
    }
}
}

// @func 0x005a0e20
void Unk_PlayerJumpState::Update()
{
    auto* p = static_cast<Character*>(m_pOwner);
    auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
    sub_07be4b0(pad, 0x0b7ad9b2);
    sub_0473160(&at<uint8_t>(p, 0x2528), sub_04b14c0(p), false);
    float stick = sub_07be490(pad, 0);
    if (sub_07be4e0(pad, 0xb420e516, false)) {
        auto* ctrl = jumpController(p);
        if (!slot<bool>(ctrl, 0x150, sub_07be3d0(pad, 0), stick) && !m_19) {
            ctrl = jumpController(p);
            slot<void>(ctrl, 0x78, sub_07be3d0(pad, 0), stick);
            m_19 = true;
        }
    }
    if ((slot<bool>(jumpController(p), 0xe8) || !slot<bool>(jumpController(p), 0xe0)) &&
        sub_04a5c90_result(static_cast<Character*>(m_pOwner), true))
        m_18 = true;
    if (slot<int>(jumpController(p), 0xf0) == 3)
        bindJumpEdge(p, true);
    if ((slot<int>(jumpController(p), 0xf0) == 2 &&
         slot<bool>(at<void*>(p, 0x1138), 0xf8, 0.0f) && at<float>(p, 0x1e94) < -0.5f) ||
        (slot<bool>(at<void*>(p, 0x1138), 0xc8, __FLT_MAX__) &&
         slot<bool>(at<void*>(p, 0x1138), 0x100))) {
        sub_04b0b80(p);
    } else {
        slot<void>(jumpController(p), 0x98, stick);
        slot<void>(jumpController(p), 0xa0);
        if (slot<int>(jumpController(p), 0xf0) == 3)
            bindJumpEdge(p, false);
        if (slot<bool>(jumpController(p), 0xc8)) {
            if (!slot<bool>(jumpController(p), 0xc8) && slot<bool>(jumpController(p), 0xd0))
                sub_04a9c70(p);
            if (!currentJump(p) || !currentJump(p)->vf_130()) {
                void* camera = &g_158a780;
                uint64_t param = 0;
                sub_028c780(at<uint32_t>(p, 0x27d4), &camera, 0, &param, NULL);
            }
        } else {
            finishJump(p, pad);
        }
    }
    sub_054ca70(this);
}

// @func 0x005a1660
Unk_Vec4 Unk_PlayerJumpState::vf_50()
{
    Unk_Vec4 out;
    if (slot<bool>(jumpController(m_pOwner), 0x1a0, &out))
        return out;
    return Unk_PlayerStateBase::vf_50();
}

// @func 0x005a16b0
void Unk_PlayerJumpState::vf_58()
{
    auto* p = static_cast<Character*>(m_pOwner);
    auto* jump = currentJump(p);
    if (!jump || (jump->m_0c != 1 && jump->m_0c != 3 && jump->m_0c != 8))
        sub_07bec40(p, 13);
    at<uint16_t>(p, 0x1018) = 0x10;
}

// @func 0x005a1700 sym=_GLOBAL__sub_I_player_jump.cpp
static void registerJump()
{
    g_15f78f8 = 0;
    sub_001b9a0(&g_15f7c18, "Player", "Jump", Unk_PlayerJumpState::StateFactory,
                StringToStringId("Jump", true), 6);
}
static struct Unk_Init572 { Unk_Init572() { registerJump(); } } s_init572;
