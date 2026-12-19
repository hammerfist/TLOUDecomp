// t1ps4/src/game/player/jumps/player-vault-jumps.cpp
// TU 573, 0x5a1750..0x5a7d47, 84 functions. Reconstruction by player10.
// Path from the assertion at 0x5a5fc0. Factory labels T1Vault1M and T1Vault2M.
// [I] Both vaults share a secondary probe interface at +0x20, a list at
// +0x110 and a cast job at +0x120. Their result fields diverge at +0x200.
#include "unk/player-vault-jumps.h"
#include "unk/player-push-object.h"
#include "unk/player-landing.h"
#include "unk/game-player.h"
#include "unk/ndphys.h"
#include "unk/camera.h"
#include "unk/state-script.h"
#include "unk/startup.h"
#include "unk/level.h"
#include <math.h>
#include "unk/corelib-memory.h"

#define VAULT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-vault-jumps.cpp"
#define PROBE_FILE ".\\game/player/jumps/player-jump-probes.h"
void* operator new(size_t);
void* operator new[](size_t);
inline void* operator new(size_t, void* p) { return p; }

static uint32_t g_15f7c38;
Unk_PlayerJump *g_15f7c40, *g_15f7c48;

using Vec = Unk_Vec4;
using Ctrl = Unk_JumpController;
using Job = Unk_CastJob;
using Edge = Unk_FeatureEdgeRef;
using Ref = BoundFrame;
using Action = Unk_MoveAction;

static_assert(offsetof(Unk_Request598, flag) == 0x3e0, "request flag");

template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class T> static inline T slot(void* p, int offset)
{
    return (T)at<const uintptr_t*>(p, 0)[offset / 8];
}
static inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 2); }
static inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); }
static inline float len(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
static inline float distanceXZ(__m128 v)
{
    __m128 sq = v * v;
    return UnkV_SafeSqrt(UnkV_Splat0(sq) + UnkV_Splat2(sq))[0];
}
static inline __m128 normal(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
static inline __m128 up() { return _mm_setr_ps(0, 1, 0, 0); }
static inline __m128 vertical(float y) { return _mm_setr_ps(0, y, 0, y); }
static inline __m128 forward(__m128 q)
{
    float yz = q[1]*q[2] - q[3]*q[0];
    __m128 v = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], yz, 0.0f - (q[0]*q[0] + q[1]*q[1]), yz);
    return v + v + _mm_setr_ps(0, 0, 1, 0);
}

static inline float scale(Character* p) { return slot<float (*)(Character*)>(p, 0x1a0)(p); }
static inline Ref& frame(Character* p) { return at<Ref>(p, 0xd0); }
static inline Unk_AnimStateLayer* layer(Character* p) { return sub_09fad80(sub_07dcc00(p)); }
static inline uint32_t state(Character* p) { return sub_09cd890(layer(p)); }
static inline void overlay(Character* p, uint32_t id)
{
    at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48)->sub_09ee180(id, false);
}
static inline void* settings(Character* p)
{
    void* obj = at<void*>(p, 0x10c8);
    return slot<void* (*)(void*)>(obj, 0x190)(obj);
}
static inline bool queryC8(Character* p)
{
    void* obj = at<void*>(p, 0x1190);
    return slot<bool (*)(void*)>(obj, 0xc8)(obj);
}

struct Input { Edge edge; Vec point; };
struct InputList { uint32_t count; Input* items; };
static_assert(sizeof(Input) == 0x30, "input edge stride");

struct Unk_5a6400 {
    Edge edge;
    Vec point;
    Ref first, second;
    float rating;
    uint32_t kind;
    bool flag;
    Vec m_100;
    float m_110;

    Unk_5a6400() : edge(NULL, NULL), flag(false), m_100(_mm_setzero_ps()) {}
};
using Entry = Unk_5a6400;
static_assert(sizeof(Entry) == 0x120 && offsetof(Entry, rating) == 0xf0, "probe layout");

struct Unk_5a5320 {
    Entry* entries;
    uint32_t count, capacity;
    uint8_t m_10[0xd0];
    uint32_t numProbes, stamp;
    Job* job() { return (Job*)m_10; }
};
using List = Unk_5a5320;

struct Unk_14c3cd0 {
    const uintptr_t* table;
    int32_t kind, m_0c;
    const char* name;
    bool m_18;
    const uintptr_t* iface;
    Vec origin;
    Ref first;
    Vec facing, direction;
    Unk_ProcessHandle player, target;
    Edge edge;
    Vec point;
    List probes;
};
using Vault = Unk_14c3cd0;
static_assert(offsetof(Vault, probes) == 0x110 && offsetof(Vault, iface) == 0x20, "vault layout");

static inline void copyEdge(Edge& dst, const Edge& src)
{
    RigidBody* body = src.m_handle.ToBody();
    dst.sub_06eba20(body, src.m_pSrcEdge);
}
static inline void copyEntry(Entry& dst, const Entry& src)
{
    copyEdge(dst.edge, src.edge);
    dst.point = src.point;
    dst.first = src.first;
    dst.second = src.second;
    dst.flag = src.flag;
    dst.rating = src.rating;
    __builtin_memcpy(&dst.kind, &src.kind, sizeof(dst.kind));
    dst.m_100 = src.m_100;
    __builtin_memcpy(&dst.m_110, &src.m_110, sizeof(dst.m_110));
}
static inline void tables(Vault* v, const uintptr_t* table)
{
    v->table = table + 2;
    v->iface = table + 0x1d0 / 8;
}
static inline Unk_PlayerJump* makeVault(size_t size, const char* name, const uintptr_t* table, int offset)
{
    auto* v = (Vault*)operator new(size);
    v->name = name;
    v->m_18 = true;
    v->kind = 0x14;
    v->m_0c = 0;
    tables(v, vt_14c3cd0);
    new (&v->first) Ref;
    v->player.m_pRec = NULL;
    v->player.m_id = 0;
    v->target.m_pRec = NULL;
    v->target.m_id = 0;
    new (&v->edge) Edge(NULL, NULL);
    v->probes.entries = NULL;
    v->probes.count = v->probes.capacity = 0;
    sub_0936f00(v->probes.job());
    v->probes.numProbes = 0;
    tables(v, table);
    new (&at<Ref>(v, offset)) Ref;
    return (Unk_PlayerJump*)v;
}
static inline void releaseVault(Vault* v)
{
    tables(v, vt_14c3cd0);
    sub_0927c10(v->probes.job());
}

void sub_05a4ad0(Action*, uint32_t, uint32_t, Ref*, Ref*, bool);
void sub_05a4fa0(void*, Character*, float, float);
bool sub_05a5320(List*, void*, Entry*, Entry*, bool*, float);
void sub_05a5670(void*, Character*);
void sub_05a6400(List*, void*, uint32_t);
void sub_05a6db0(List*, const Entry*);
void sub_05a6ee0(List*, void*, float);

// Q14: `tall` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x5a1b40 and 0x5a71c0 each hold a full, constant-folded body).
template<bool tall>
static inline bool selectVault(Vault* v, Ctrl* ctrl, const Vec& position, const Vec* dir, float stick)
{
    if (stick == 0)
        return false;
    Character* p = ctrl->m_pOwner;
    v->player.m_pRec = p ? p->m_pHandle : NULL;
    v->player.m_id = p ? p->field_8c : 0;
    v->origin = position;
    v->facing = forward(frame(ctrl->m_pOwner).GetLocatorWs().m_rot.m);
    v->direction = normal(dir->m, v->facing.m);
    Entry result;
    if (!sub_05a5320(&v->probes, &v->iface, &result, NULL, NULL, scale(ctrl->m_pOwner)) ||
        result.kind == 1)
        return false;
    if (!tall) {
        queryC8(ctrl->m_pOwner);
        if (distanceXZ(position.m - result.first.GetLocatorWs().m_pos.m) > 2)
            return false;
    }
    at<uint32_t>(v, tall ? 0x200 : 0x260) = result.kind;
    Ref& end = at<Ref>(v, tall ? 0x210 : 0x200);
    end = result.second;
    v->first = result.first;
    at<bool>(v, tall ? 0x270 : 0x268) = tall && result.flag;
    at<float>(v, tall ? 0x274 : 0x264) = result.m_110;
    end.GetLocatorWs();
    v->first.GetLocatorWs();
    return true;
}

static inline void* blendUpdate(uint32_t name, Ref* first, float a, float b, float c, float d)
{
    void* update = operator new(0x140);
    at<const uintptr_t*>(update, 0) = vt_14b5b38 + 2;
    sub_06fa6c0((uint8_t*)update + 0x10, name, 1, *first, a, b, c, d, 2, 1);
    return update;
}
static inline void* makeMove(const uintptr_t* table, bool flag)
{
    void* move = operator new(0x10);
    at<const uintptr_t*>(move, 0) = table + 2;
    at<bool>(move, 8) = flag;
    if (table == vt_14b9048)
        at<bool>(move, 9) = false;
    return move;
}
static inline void setupAction(Action* action, void* move, uint32_t name, void* update, const uintptr_t* table)
{
    void* finish = NULL;
    if (name) {
        finish = operator new(0x18);
        sub_0497a30(finish, name);
    }
    auto* a = new (action) Unk_14b9260(move);
    a->m_pFinishCondition = finish;
    a->m_pUpdate = update;
    sub_049a280(a);
    at<const uintptr_t*>(action, 0) = table + 2;
}
static inline Unk_PlayerAnimRequest* request(void* action, int offset)
{
    return &at<Unk_PlayerAnimRequest>(action, offset);
}

// @func 0x005a1750
void sub_05a1750(void* p)
{
    // Only the low word of the first value is written; its upper half is left as it was.
    // Q14: tags before values, the first value last, as the image stores them.
    uint32_t id = at<uint32_t>(p, 0xa8);
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;
    p1.m_type = 0;
    p2.m_type = 0;
    p3.m_type = 0;
    p1.m_value = 0;
    p2.m_value = 0;
    p3.m_value = 0;
    *(uint32_t*)&p0.m_value = id;
    sub_0777390(&g_1642b90, 0x8f7d4199, &p0, &p1, &p2, &p3);
}

// @func 0x005a17c0
void sub_05a17c0(uint32_t skel, const Unk_9f99e0_Entry* anim, Locator* second, Locator* first)
{
    sub_09dc5f0(skel, anim, 0xb40384e6, first, false, false, 0, 0);
    sub_09dc5f0(skel, anim, 0xeb87513f, second, false, false, 0, 0);
}

// @func 0x005a1820
bool sub_05a1820(const Unk_9f99e0_Entry* a, const Unk_9f99e0_Entry* b)
{
    if (!a || !b)
        return false;
    auto* skel = sub_09d13b0(at<uint32_t>(b, 0x40));
    float last = (float)(at<uint16_t>(at<void*>(a, 0x28), 0x22) - 1);
    if (sub_09de240(skel, a, b, last, 0))
        return true;
    sub_0776d40(&g_1642b90, "Player vault anims don't match!! between %s and\n %s\n",
                at<const char*>(a, 0), at<const char*>(b, 0));
    return false;
}

// @func 0x005a18a0
Unk_PlayerJump* sub_05a18a0()
{
    return g_15f7c40 = makeVault(0x270, "T1Vault1M", vt_14c3ae8, 0x200);
}

// @func 0x005a19a0
void sub_05a19a0(Vault* v)
{
    releaseVault(v);
}

// @func 0x005a19d0
void sub_05a19d0(Vault* v)
{
    releaseVault(v);
    sub_0c81050(v);
}

// @func 0x005a1a10
void sub_05a1a10(Vault* v, Ctrl* ctrl)
{
    if (!at<bool>(v, 0x269) &&
        sub_07be4e0(&at<Unk_PlayerJoypad>(ctrl->m_pOwner, 0x1cb0), 0xabd6b2bd, false)) {
        if (sub_09cd010(layer(ctrl->m_pOwner), 0xd8333816)) {
            ctrl->sub_07f4e80(0, true);
            ctrl->CreateAction(0);
            auto* action = (Action*)operator new(0xd0);
            uint32_t mode = at<uint32_t>(v, 0x260) == 2 ? 2 : !(1.85f > at<float>(v, 0x264));
            sub_05a4ad0(action, 0x2cb38ede, mode, &v->first, &at<Ref>(v, 0x200), true);
            ctrl->sub_07f4cd0(0, action);
        }
    } else {
        at<bool>(v, 0x269) = true;
    }
    const Unk_CameraConfig* camera = &g_158a780;
    sub_028c7d0(at<int>(ctrl->m_pOwner, 0x27d4), &camera);
}

// @func 0x005a1b30
void sub_05a1b30(Vault*, Ctrl*) {}

// @func 0x005a1b40
bool sub_05a1b40(Vault* v, Ctrl* ctrl, const Vec& position, Vec* dir, void**, float stick)
{
    return selectVault<false>(v, ctrl, position, dir, stick);
}

// @func 0x005a1e50
void sub_05a1e50(Vault* v, Ctrl* ctrl)
{
    at<bool>(v, 0x269) = false;
    bool alternate = queryC8(ctrl->m_pOwner);
    ctrl->sub_07f4e80(0, true);
    slot<void (*)(Ctrl*, int)>(ctrl, 0xc0)(ctrl, 0);
    Ref& end = at<Ref>(v, 0x200);
    if (!(1.85f > at<float>(v, 0x264)) || at<uint32_t>(v, 0x260) == 2) {
        ctrl->CreateAction(0);
        Action* action;
        if (at<bool>(v, 0x268)) {
            action = sub_0588f90(&v->first, 0x52aea86c, ctrl->m_pOwner, true, 0.3f);
        } else {
            action = (Action*)operator new(0xd0);
            uint32_t mode = at<uint32_t>(v, 0x260) == 2 ? 2 : !(1.85f > at<float>(v, 0x264));
            sub_05a4ad0(action, alternate ? 0x2cb38ede : 0x32f1736a, mode, &v->first, &end, false);
        }
        ctrl->sub_07f4cd0(0, action);
        return;
    }

    Character* p = ctrl->m_pOwner;
    bool variant = slot<bool (*)(Character*)>(p, 0x950)(p);
    uint32_t name = alternate ? 0x87ffa2a6 : 0x87e6e247;
    bool hasTarget = at<uint32_t>(v, 0x260) == 3;
    ctrl->CreateAction(0);
    auto* launch = (Action*)operator new(0x120);
    void* update = blendUpdate(name, &v->first, 0.2f, 0.2f, 0.3f, 0);
    setupAction(launch, makeMove(vt_14b9008, false), name, update, vt_14c3f98);
    new (&at<Ref>(launch, 0x50)) Ref(v->first);
    new (&at<Ref>(launch, 0xb0)) Ref(end);
    at<bool>(launch, 0x110) = hasTarget || !variant;
    Vec start = v->first.GetLocatorWs().m_pos;
    at<float>(launch, 0x48) = distanceXZ(start.m - end.GetLocatorWs().m_pos.m);
    at<uint32_t>(launch, 0x4c) = name;
    if (hasTarget)
        at<const uintptr_t*>(launch, 0) = vt_14c3f28 + 2;
    ctrl->sub_07f4cd0(0, launch);

    ctrl->CreateAction(0);
    auto* travel = (Action*)operator new(0xc0);
    setupAction(travel, makeMove(vt_14b9008, false), 0x1e0750c2, NULL, vt_14c4078);
    new (&at<Ref>(travel, 0x50)) Ref(end);
    sub_04f9e30(request(travel, 0xb0), hasTarget || !variant ? 0x41c84248 : 0x25a767cf, 0x25a767cf);
    if (hasTarget)
        at<const uintptr_t*>(travel, 0) = vt_14c4008 + 2;
    ctrl->sub_07f4cd0(0, travel);

    ctrl->CreateAction(0);
    auto* finish = (Action*)operator new(hasTarget ? 0xc0 : 0xb0);
    Unk_ProcessHandle target;
    if (hasTarget)
        target = v->target;
    setupAction(finish, makeMove(vt_14b9048, false), 0, NULL, vt_14c4158);
    new (&at<Ref>(finish, 0x50)) Ref(end);
    if (hasTarget) {
        at<const uintptr_t*>(finish, 0) = vt_14c40e8 + 2;
        at<Unk_ProcessHandle>(finish, 0xb0) = target;
    }
    ctrl->sub_07f4cd0(0, finish);
}

// @func 0x005a25a0
bool sub_05a25a0(Vault*)
{
    return false;
}

// @func 0x005a25b0
bool sub_05a25b0(Vault*)
{
    return false;
}

// @func 0x005a25c0
int sub_05a25c0(Vault* v)
{
    return at<uint32_t>(v, 0x260) == 2;
}

// @func 0x005a25d0
bool sub_05a25d0(Vault*) { return true; }

// @func 0x005a25e0
bool sub_05a25e0(Vault* v, Locator* out)
{
    *out = v->first.GetLocatorWs();
    return true;
}

// @func 0x005a2620
float sub_05a2620(Vault*) { return 0.25f; }

static inline __m128 rightAxis(__m128 q)
{
    float xy = q[0]*q[1] + q[3]*q[2];
    __m128 x = _mm_setr_ps(0.0f - (q[1]*q[1] + q[2]*q[2]), xy, q[0]*q[2] - q[3]*q[1], xy);
    return x + x + _mm_set_ss(1);
}
static inline Vec tangent(__m128 n)
{
    return _mm_permute_ps(n * _mm_set_ss(1) - _mm_permute_ps(n, 9) * up(), 9);
}
static inline Vec intersect(const Edge& edge, const Vec& position, const Vec& axis,
                            Vec* point = NULL, Vec* hit = NULL)
{
    Vec first = edge.GetVert0();
    Vec last = edge.GetVert1();
    return sub_0924c90(position, axis, first, last, point, hit);
}
static inline __m128 correction(const Edge& edge, const Vec& origin)
{
    Vec axis = tangent(edge.GetWallNormal(up()).m);
    __m128 t = intersect(edge, origin, axis).m;
    __m128 clamped = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1));
    return (clamped - t) * edge.sub_06eb310().m;
}
static inline Unk_Binding binding(const Edge& edge)
{
    RigidBody* body = edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    return Unk_Binding(body);
}
float sub_05a6500(Vault*, const Input*, Locator*, Vec*, const Input*, const Vec*, const void*, float);

// @func 0x005a2630
void sub_05a2630(Vault* v, Ctrl* ctrl, const Vec& position, Vec* dir, InputList** list, float)
{
    v->origin = position;
    v->facing = forward(frame(ctrl->m_pOwner).GetLocatorWs().m_rot.m);
    v->direction = normal(dir->m, v->facing.m);
    float s = scale(ctrl->m_pOwner);
    if (auto* body = ctrl->m_pOwner->sub_07cdf20())
        sub_0a6c2d0(body);

    Vec plane(_mm_setzero_ps()), axis(_mm_setzero_ps()), projected(_mm_setzero_ps());
    uint32_t id = at<uint32_t>(g_15f5110, 0x184);
    EntitySpawner* spawner = id ? sub_07a0730(g_1524a70.field_48, id) : NULL;
    if (spawner) {
        plane = sub_0795d20(spawner).m_pos;
        axis = rightAxis(sub_0795d20(spawner).m_rot.m);
    }
    void* config = slot<void* (*)(Ctrl*)>(ctrl, 0x190)(ctrl);
    Input* selected;
    if (spawner) {
        using Select = Input* (*)(Vault*, InputList*, const Vec*, Vec*, const Vec*, const Vec*, const void*, float);
        Vec direction = *dir;
        selected = slot<Select>(v, 0x1a0)(v, *list, &direction, &projected, &plane, &axis, config, s);
    } else {
        using Select = Input* (*)(Vault*, InputList*, const Vec*, const void*, float);
        Vec direction = v->direction;
        selected = slot<Select>(v, 0x198)(v, *list, &direction, config, s);
    }
    // The empty edge's point is an uninitialised vector in the original.
    Input empty = {Edge(NULL, NULL), Vec()};
    copyEdge(v->edge, empty.edge);
    __builtin_memcpy(&v->point, &empty.point, sizeof(Vec));
    if (!selected)
        return;
    copyEdge(v->edge, selected->edge);
    v->point = selected->point;
    sub_05a6400(&v->probes, &v->iface, 10);
    for (uint32_t i = 0; i < (*list)->count; ++i) {
        Vec direction = *dir, point;
        Locator loc;
        float rating;
        if (spawner) {
            using Rate = float (*)(Vault*, const Input*, Locator*, Vec*, const Input*, const Vec*,
                                   const Vec*, const Vec*, const Vec*, const void*, float);
            rating = slot<Rate>(v, 0x178)(v, &(*list)->items[i], &loc, &point, selected, &direction,
                                         &projected, &plane, &axis, config, s);
        } else {
            rating = sub_05a6500(v, &(*list)->items[i], &loc, &point, selected, &direction, config, s);
        }
        if (!(100000 > rating))
            continue;
        Entry entry;
        auto& item = (*list)->items[i];
        copyEdge(entry.edge, item.edge);
        entry.point = item.point;
        entry.rating = rating;
        entry.second.sub_0a7c000(point);
        entry.second.sub_0a7c150(binding(entry.edge));
        entry.first.SetLocatorWs(loc);
        entry.first.sub_0a7c150(binding(entry.edge));
        if (!spawner) {
            __m128 a = correction(entry.edge, v->origin);
            __m128 b = correction(selected->edge, v->origin);
            entry.m_100 = dot(b, b) < dot(a, a) ? a : b;
        }
        sub_05a6db0(&v->probes, &entry);
    }
}

// @func 0x005a3090
void sub_05a3090(Vault* v, float s)
{
    if (v->edge.sub_06ecd90(up(), _mm_set1_ps(0.707f)))
        sub_05a6ee0(&v->probes, &v->iface, s);
}

// @func 0x005a3100
Unk_ProbeFilter28* sub_05a3100(Unk_ProbeFilter28* filter, Vault*)
{
    filter->m_layers = 0x10009a;
    filter->field_08 = 0;
    filter->field_10 = NULL;
    filter->field_18 = 0;
    filter->field_20 = 0;
    return filter;
}

static inline void addCast(Job* job, uint32_t* index, const Vec& start, const Vec& end,
                           float radius, const Unk_ProbeFilter28& filter)
{
    sub_0937240(job, *index, &start, &end);
    sub_09372b0(job, *index, radius);
    sub_09375a0(job, *index, &filter);
    ++*index;
}

// Q14: `tall` is a template argument so that each caller gets its own copy of the body, as
// the originals do (0x5a3140 and 0x5a7530 each hold a full, constant-folded body).
template<bool tall>
static inline void prepareCasts(Vault* v, Entry* entry, Job* job, uint32_t* index, float s)
{
    __m128 factor = _mm_set1_ps(s);
    __m128 end = entry->second.GetLocatorWs().m_pos.m;
    __m128 from, facing;
    if (tall) {
        from = entry->first.GetLocatorWs().m_pos.m;
        facing = forward(entry->first.GetLocatorWs().m_rot.m);
    }
    __m128 dir = forward(entry->first.GetLocatorWs().m_rot.m);
    Vec a, b;
    Vec c(factor * vertical(0.6f) + end);
    __m128 origin = v->origin.m + entry->m_100.m;
    Vec d;
    if (tall) {
        a = factor * vertical(0.5f) + origin;
        b = factor * vertical(-0.75f) + from + factor * (dir * _mm_set1_ps(-0.4f));
        d = _mm_blend_ps(from + vertical(0.6f) - _mm_set1_ps(0.5f) * facing, c.m, 2);
    } else {
        b = factor * vertical(0.43f) + end + factor * (dir * _mm_set1_ps(0.9f));
        a = _mm_blend_ps(origin, b.m, 2);
        d = _mm_blend_ps(origin, c.m, 2);
    }
    Vec high(factor * vertical(0.5f) + (end + factor * (dir * _mm_set1_ps(0.5f))));
    Vec low(factor * vertical(-7) + high.m + factor * dir);
    Unk_ProbeFilter28 filter;
    slot<decltype(&sub_05a3100)>(v, 0x158)(&filter, v);
    addCast(job, index, a, b, s * 0.2f, filter);
    addCast(job, index, c, d, s * 0.2f, filter);
    filter = {0x10001a};
    addCast(job, index, high, low, s * 0.4f, filter);
    filter = {0x44};
    addCast(job, index, high, low, s * 0.4f, filter);
    filter = {0x10001a};
    addCast(job, index, high, low, s * 0.1f, filter);

    Vec start;
    if (tall)
        start = v->origin.m + vertical(1.5f);
    else
        start = _mm_permute_ps(_mm_blend_ps(entry->point.m, v->origin.m, 0xd), 0x64);
    __m128 delta = entry->point.m - start.m;
    if (tall)
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 0xa);
    __m128 unit = normal(delta, _mm_setzero_ps());
    Vec stop(entry->point.m - unit * _mm_set1_ps(tall ? 0.45f : 0.15f) * factor);
    filter = {0x10001a};
    addCast(job, index, start, stop, s * (tall ? 0.25f : 0.1f), filter);

    Vec pos = entry->first.GetLocatorWs().m_pos;
    Vec wall = entry->edge.GetWallNormal(up());
    sub_05614f0(job, (int*)index, &pos, &wall, NULL, s, 0.8f, 0.6f);
}

// @func 0x005a3130
uint32_t sub_05a3130(void*, int)
{
    return 9;
}

// @func 0x005a3140
void sub_05a3140(Vault* v, Entry* entry, Job* job, uint32_t* index, float s)
{
    prepareCasts<false>(v, entry, job, index, s);
}

// @func 0x005a3680
bool sub_05a3680(Vault* v, Entry* entry, Job* job, uint32_t index, float s)
{
    if (sub_0937810(job, index + 5, 0) || sub_0937810(job, index, 0) || sub_0937810(job, index + 1, 0))
        return false;
    float first = -1, second = -1;
    float height = __FLT_MAX__, other = __FLT_MAX__;
    uint64_t surface = 0, objectSurface = 0;
    Process* process = NULL;
    if (sub_0937810(job, index + 2, 0)) {
        second = sub_0937970(job, index + 2, 0).m[0];
        surface = sub_0937ba0(job, index + 2, 0);
        float y = entry->second.GetLocatorWs().m_pos.m[1];
        float hit = sub_0937e10(job, index + 2, 0).m[1];
        if (!(sub_0937ba0(job, index + 2, 0) & 0x200000))
            height = y - hit;
    }
    if (sub_0937810(job, index + 3, 0)) {
        first = sub_0937970(job, index + 3, 0).m[0];
        objectSurface = sub_0937ba0(job, index + 3, 0);
        auto h = sub_0937b40(job, index + 3, 0);
        process = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)h.m_rec, h.m_pid);
        float y = entry->second.GetLocatorWs().m_pos.m[1];
        other = y - sub_0937e10(job, index + 3, 0).m[1];
    }
    using Classify = bool (*)(Vault*, const uint8_t*, Process*, const uint8_t*, uint32_t*,
                              float, float, float, float, float);
    if (!slot<Classify>(v, 0x1a8)(v, (uint8_t*)&objectSurface, process, (uint8_t*)&surface,
                                   &entry->kind, s, first, other, second, height))
        return false;
    if (first < 0) {
        if (!sub_0937810(job, index + 4, 0))
            return false;
        float y = entry->second.GetLocatorWs().m_pos.m[1];
        float drop = y - sub_0937e10(job, index + 4, 0).m[1];
        if (drop > at<float>(g_15f5110, 0x144) - 0.1f || (sub_0937ba0(job, index + 4, 0) & 0x200000))
            return false;
    }
    entry->m_110 = height;
    Vec direction;
    if (entry->kind == 1 || entry->kind == 2) {
        __m128 n = entry->edge.GetWallNormal(up()).m;
        if (entry->kind == 2)
            n = _mm_setzero_ps() - n;
        direction = normal(_mm_blend_ps(n, _mm_setzero_ps(), 0xa), _mm_set_ss(1));
    } else {
        direction = forward(entry->first.GetLocatorWs().m_rot.m);
    }
    entry->second.sub_0a7c0a0(sub_0c6e230(direction, up(), true));
    entry->flag = (entry->edge.GetFlags() & 2) && sub_0561960(job, index + 6, NULL);
    if (entry->m_110 < 0.7f && entry->first.GetLocatorWs().m_pos.m[1] - v->origin.m[1] < 0.7f)
        return false;
    return true;
}

static inline float clamp(float x, float low, float high)
{
    x = x > low ? x : low;
    return x < high ? x : high;
}

// @func 0x005a3c70
float sub_05a3c70(Vault* v, const Input* in, Locator* loc, Vec* point, const Input* selected,
                  const Vec* dir, const Vec* projected, const Vec* plane, const Vec* axis,
                  const void* config, float s)
{
    if (__builtin_fabsf(projected->m[1] - in->point.m[1]) > 0.3f)
        return 100000;
    Vec a = in->edge.GetWallNormal(up());
    Vec b = selected->edge.GetWallNormal(up());
    if (dot(a.m, b.m) > -0.8f)
        return 100000;
    __m128 d = flat(in->point.m - v->origin.m);
    if (len(d) > at<float>(config, 0x78) || dot(a.m, normal(d, _mm_setr_ps(0, 0, 1, 0))) > 0)
        return 100000;
    float gap = __builtin_fabsf(dot(a.m, flat(in->point.m - projected->m)));
    using Limit = float (*)(Vault*, const void*, float);
    if (gap > slot<Limit>(v, 0x180)(v, config, s))
        return 100000;

    Vec facing = b;
    float angle = acosf(clamp(dot(b.m, dir->m), -1, 1));
    float degrees = angle * 57.29578f;
    if (degrees > 25) {
        float t = 25.0f / degrees;
        float denominator = sinf(angle);
        __m128 first = _mm_set1_ps(sinf(angle * t) / denominator) * dir->m;
        __m128 second = _mm_set1_ps(sinf((1 - t) * angle) / denominator) * b.m;
        facing = normal(first + second, _mm_set_ss(1));
    }
    Vec hit;
    float t = intersect(in->edge, *plane, *axis, &hit).m[0];
    if (t > 1 || t < 0)
        return 100000;
    *point = *projected;
    float fraction = clamp((gap / s - 0.1f) / 0.65f, 0, 1);
    float distance = fraction * 0.6f + (1 - fraction) * 0.3f;
    loc->m_pos = projected->m - _mm_set1_ps(s) * (_mm_set1_ps(distance) * facing.m);
    loc->m_rot = sub_0c6e0b0(facing);
    return len(v->origin.m - in->point.m);
}

// @func 0x005a41b0
float sub_05a41b0(Vault*, const void* config, float s)
{
    return s * at<float>(config, 0x74);
}

// @func 0x005a41c0
float sub_05a41c0(Vault* v, const Input* in, const Vec* dir, const Vec* limit, float s)
{
    if (!(in->edge.GetFlags() & 0x100))
        return 100000;
    __m128 d = in->point.m - v->origin.m;
    __m128 xz = flat(d);
    __m128 sq = UnkV_Dot3(xz, xz);
    if (UnkV_AllTrue(_mm_cmplt_ps(limit->m, sq)) || d[1] < s * 0.5f || d[1] > s * 1.65f)
        return 100000;
    __m128 unit = UnkV_NormalizeOr(xz, sq, _mm_set_ss(1));
    if (dot(unit, dir->m) < 0.5f)
        return 100000;
    Vec n = in->edge.GetWallNormal(up());
    if (dot(n.m, dir->m) < 0.6f || dot(n.m, unit) < 0.707f)
        return 100000;
    return sq[0];
}

// @func 0x005a43b0
float sub_05a43b0(Vault* v, const Input* in, const Vec* dir, Vec* out, const Vec* origin,
                  const Vec* axis, const Vec* limit, float s)
{
    Vec first = in->edge.GetVert0();
    Vec last = in->edge.GetVert1();
    Vec point;
    Vec t = sub_0924c90(*origin, *axis, first, last, &point, NULL);
    if (t.m[0] > 1 || t.m[0] < 0)
        return 100000;
    __m128 d = point.m - v->origin.m;
    __m128 xz = flat(d);
    __m128 sq = UnkV_Dot3(xz, xz);
    if (UnkV_AllTrue(_mm_cmplt_ps(limit->m, sq)) || d[1] < s * 0.7f || d[1] > s * 1.6f)
        return 100000;
    __m128 unit = UnkV_NormalizeOr(xz, sq, _mm_set_ss(1));
    if (dot(unit, dir->m) < 0.7f || dot(dir->m, in->edge.GetWallNormal(up()).m) < 0.6f)
        return 100000;
    *out = point;
    return sq[0];
}

// @func 0x005a4610
Input* sub_05a4610(Vault* v, InputList* list, const Vec* dir, const void* config, float s)
{
    float radius = at<float>(config, 0x78) + at<float>(config, 0x74);
    Vec limit(_mm_set1_ps(radius * radius));
    float score = 100000;
    Input* best = NULL;
    for (size_t i = 0; i < list->count; ++i) {
        Vec direction = *dir;
        using Rate = decltype(&sub_05a41c0);
        float value = slot<Rate>(v, 0x188)(v, list->items + i, &direction, &limit, s);
        if (score > value) {
            score = value;
            best = list->items + i;
        }
    }
    return best;
}

// @func 0x005a46e0
Input* sub_05a46e0(Vault* v, InputList* list, const Vec* dir, Vec* point,
                   const Vec* origin, const Vec* axis, const void* config, float s)
{
    float radius = at<float>(config, 0x78) + at<float>(config, 0x74);
    Vec limit(_mm_set1_ps(radius * radius));
    float score = 100000;
    Input* best = NULL;
    for (size_t i = 0; i < list->count; ++i) {
        Vec direction = *dir, hit;
        using Rate = decltype(&sub_05a43b0);
        float value = slot<Rate>(v, 0x190)(v, list->items + i, &direction, &hit, origin, axis, &limit, s);
        if (score > value) {
            score = value;
            best = list->items + i;
            *point = hit;
        }
    }
    return best;
}

// @func 0x005a47f0
bool sub_05a47f0(Vault* v, const uint8_t* a, Process* process, const uint8_t* b,
                  uint32_t* kind, float s, float first, float y, float second, float height)
{
    if (first >= 0 && (a[1] & 0x40) && (!(second >= 0) || height - y > 1.5f)) {
        auto* p = (Character*)Unk_ProcessFromHandle(v->player.m_pRec, v->player.m_id);
        if (!sub_059e4d0(p, y))
            return false;
        *kind = 2;
        return true;
    }
    if (!g_15f5110[0xd8] && (v->edge.GetFlags() & 0x24)) {
        if ((b[2] & 0x20) || (height >= 2 && g_15f5110[0x178]) || second < 0 ||
            (height >= 2 && at<float>(g_15f5110, 0x40) > s * 10) || sub_044c7a0(&v->edge)) {
            *kind = 1;
            return false;
        }
    }
    if (b[2] & 0x20)
        return false;
    if (height >= 1.85f) {
        *kind = 2;
        return true;
    }
    if (!(height >= 0.45f))
        return false;
    if (auto* p = (Process*)sub_07be670(process)) {
        v->target.m_pRec = p->m_pHandle;
        v->target.m_id = p->field_8c;
        *kind = 3;
        return false;
    }
    *kind = 0;
    return true;
}

// @func 0x005a4a20
void sub_05a4a20(void* iface, Entry* entry, Job* job, uint32_t* index, float s)
{
    sub_05a3140((Vault*)((uint8_t*)iface - 0x20), entry, job, index, s);
}

// @func 0x005a4a30
bool sub_05a4a30(void* iface, Entry* entry, Job* job, uint32_t index, float s)
{
    return sub_05a3680((Vault*)((uint8_t*)iface - 0x20), entry, job, index, s);
}

// @func 0x005a4a40
uint32_t sub_05a4a40(void*, int)
{
    return 9;
}

// @func 0x005a4a50
void sub_05a4a50(Vault* v)
{
    releaseVault(v);
}

// @func 0x005a4a80
void sub_05a4a80(Vault* v)
{
    releaseVault(v);
    sub_0c81050(v);
}

// @func 0x005a4ac0
float sub_05a4ac0(Vault*, const void* config, float s)
{
    return s * at<float>(config, 0x74);
}

// @func 0x005a4ad0
void sub_05a4ad0(Action* action, uint32_t name, uint32_t mode, Ref* first, Ref* second, bool delayed)
{
    void* update;
    if (delayed) {
        update = operator new(0x90);
        sub_0498070(update, name, first);
    } else {
        update = blendUpdate(name, first, 0.2f, 0.2f, 0.3f, 0);
    }
    setupAction(action, makeMove(vt_14b9048, false), name, update, vt_14c3eb8);
    new (&at<Ref>(action, 0x50)) Ref(*second);
    at<bool>(action, 0xb0) = delayed;
    at<uint32_t>(action, 0xb4) = mode;
    static const uint32_t primary[] = {0x40d9a044, 0x91201877, 0x80d3cabd};
    static const uint32_t secondary[] = {0xd2318980, 0xff499e08, 0x80d3cabd};
    sub_04f9e30(request(action, 0xbc), mode <= 2 ? primary[mode] : 0, mode <= 2 ? secondary[mode] : 0);
    at<bool>(action, 0xcc) = false;
    Vec end = second->GetLocatorWs().m_pos;
    at<float>(action, 0xb8) = distanceXZ(end.m - first->GetLocatorWs().m_pos.m);
}

// @func 0x005a4d00
void sub_05a4d00(Action*) {}

// @func 0x005a4d10
void sub_05a4d10(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a4d20
void sub_05a4d20(void* action, Character* player)
{
    sub_049a220(action, player);
    bool close = at<float>(settings(player), 0x7c) > at<float>(action, 0xb8);
    overlay(player, sub_04b0050(close ? "jump-vault-close" : "jump-vault"));
    if (!at<bool>(action, 0xb0))
        sub_04f9e90(request(action, 0xbc), player, &at<Ref>(action, 0x50));
}

static inline bool inTransition(Character* player)
{
    return state(player) == 0xac8e3c84 || state(player) == 0x8da6c1e1;
}

// @func 0x005a4dc0
void sub_05a4dc0(void* action, Character* player)
{
    sub_049a3e0(action, player);
    if (!at<bool>(action, 0xcc) && inTransition(player)) {
        uint64_t unused;
        sub_05a4fa0(&unused, player, 1, 0);
        at<bool>(action, 0xcc) = true;
    }
    if (at<bool>(action, 0xb0)) {
        sub_04f9e90(request(action, 0xbc), player, &at<Ref>(action, 0x50));
        at<bool>(action, 0xb0) = false;
    } else {
        sub_04f9f10(request(action, 0xbc), player, &at<Ref>(action, 0x50));
    }
}

static inline void checkSeparation(void* action, Character* player)
{
    // INFERRED: a position helper; its inlined locators share one frame slot [V 0x5a62ea].
    auto positionWs = [](Ref& ref) { return ref.GetLocatorWs().m_pos; };
    Vec pos = positionWs(frame(player));
    float d = distanceXZ(pos.m - positionWs(at<Ref>(action, 0x50)).m);
    auto& collision = at<Unk_NdPlayerCollision>(player, 0x1e30);
    if (d > collision.vf_78(0) * 1.05f)
        at<bool>(at<void*>(action, 0x30), 8) = true;
}

// @func 0x005a4e80
void sub_05a4e80(void* action, Character* player)
{
    if (inTransition(player))
        checkSeparation(action, player);
    sub_049a4b0(action, player);
}

static inline void fade(Unk_AnimStateLayer* current, uint32_t id, const Ref& ref,
                        float phase, float duration)
{
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = 0;
    params.m_a8 = duration;
    params.m_c8 = 1;
    params.m_mode = 2;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(current, id, &params);
}

// @func 0x005a4fa0
void sub_05a4fa0(void* unused, Character* player, float phase, float limit)
{
    // Q14: dead read of the first argument; it keeps the slot address every caller passes in rdi.
    const uint64_t unusedValue = *(const uint64_t*)unused;
    (void)unusedValue;
    auto* current = layer(player);
    auto* instance = sub_09fbd50(current);
    Ref ref;
    sub_09ce530(current, &ref);
    Locator loc = ref.GetLocatorWs(), sample;
    auto* anim = instance->sub_09b6a30();
    uint32_t skel = slot<uint32_t (*)(Character*, int)>(player, 0x2c0)(player, 0);
    sub_09dc800(skel, anim, &loc, 0xeb87513f, &sample, false, phase);

    Vec start(sample.m_pos.m + vertical(1)), delta(vertical(-2));
    struct { Unk_ProbeResult hit; uint32_t field_50; } result;
    result.hit.m_normal = _mm_setzero_ps();
    result.hit.m_surface = 0;
    result.hit.m_t = -1;
    __builtin_memset(&result.hit.m_hBody, 0, 0x20);
    result.field_50 = 0;
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter = {0x10001a};
    float fraction = _SimpleProbe(&start, &delta, &result, &filter, 0.45f, false, 1, 0);
    __m128 point = sample.m_pos.m;
    if (!(fraction < 0))
        point = start.m + delta.m * _mm_set1_ps(fraction) + vertical(-0.45f);
    float dy = (point - sample.m_pos.m)[1];
    dy = limit < dy ? limit : dy;

    float duration = instance->sub_09b6c90();
    float remaining = duration * phase - instance->sub_09e2e50() * duration;
    ref.sub_0a7c000(vertical(dy) + ref.GetLocatorWs().m_pos.m);
    uint32_t id = sub_09cd890(current);
    fade(current, id, ref, instance->sub_09e2e50(), remaining);
}

// @func 0x005a5320
bool sub_05a5320(List* list, void* iface, Entry* best, Entry* previous, bool* hasPrevious, float s)
{
    if (hasPrevious)
        *hasPrevious = false;
    auto* job = list->job();
    if (!sub_0937210(job) || sub_08e41f0() > list->stamp + 1)
        return false;
    sub_0927f80(job);
    uint32_t step = slot<uint32_t (*)(void*, int)>(iface, 0x10)(iface, 0);
    float score = 100000, oldScore = 100000;
    Entry *winner = NULL, *old = NULL;
    // The second output tracks the displaced winner, not a sorted runner-up.
    for (uint32_t i = 0, index = 0; i < list->count; ++i, index += step) {
        using Test = bool (*)(void*, Entry*, Job*, uint32_t, float);
        if (!slot<Test>(iface, 8)(iface, &list->entries[i], job, index, s))
            continue;
        auto& item = list->entries[i];
        if (score > item.rating) {
            old = winner;
            oldScore = score;
            score = item.rating;
            winner = &item;
        }
    }
    if (100000 > oldScore) {
        if (previous)
            copyEntry(*previous, *old);
        if (hasPrevious)
            *hasPrevious = true;
    }
    if (!(100000 > score))
        return false;
    if (best)
        copyEntry(*best, *winner);
    return true;
}

// @func 0x005a55f0
void sub_05a55f0(Action*) {}

// @func 0x005a5600
void sub_05a5600(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a5610
void sub_05a5610(void* action, Character* player)
{
    sub_05a5670(action, player);
    auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
    overlays->sub_09ee180(sub_04b0050("jump-vault-melee"), false);
}

// @func 0x005a5650
void sub_05a5650(Action*) {}

// @func 0x005a5660
void sub_05a5660(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a5670
void sub_05a5670(void* action, Character* player)
{
    sub_049a220(action, player);
    auto* config = settings(player);
    uint32_t id = sub_04b0050("jump-vault");
    if (at<bool>(action, 0x110) && at<float>(config, 0x7c) > at<float>(action, 0x48))
        id = sub_04b0050("jump-vault-close");
    overlay(player, id);
    uint32_t skel = slot<uint32_t (*)(Character*, int)>(player, 0x2c0)(player, 0);
    auto* anim = sub_0588d90(player, at<uint32_t>(action, 0x4c));
    Locator first, second;
    sub_05a17c0(skel, anim, &second, &first);
    float span = distanceXZ(second.m_pos.m - first.m_pos.m);
    auto* travel = sub_0588d90(player, 0x1e0750c2);
    Locator start, end;
    sub_09dc5f0(skel, travel, 0x76655cc5, &start, false, false, 0, 0);
    sub_09dc5f0(skel, travel, 0x76655cc5, &end, false, false, 0, 1);
    float duration = sub_09dc500(travel);
    float speed = distanceXZ(start.m_pos.m - end.m_pos.m) / duration;
    float rate = speed / ((at<float>(action, 0x48) - span) / duration + speed);
    at<float>(sub_09fa7b0(sub_07dcc00(player)), 0x144) = rate;
}

// @func 0x005a58f0
void sub_05a58f0(Action*) {}

// @func 0x005a5900
void sub_05a5900(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a5910
void sub_05a5910(void* action, Character* player)
{
    sub_049a220(action, player);
    void* control = sub_07dcc00(player);
    auto* current = sub_09fad80(control);
    auto* instance = sub_09fbd50(current);
    uint32_t skel = slot<uint32_t (*)(Character*, int)>(player, 0x2c0)(player, 0);
    auto* anim = sub_09f99e0(control, at<uint32_t>(instance, 0x108));
    Locator a, b;
    sub_05a17c0(skel, anim, &b, &a);
    Ref ref;
    sub_09ce530(current, &ref);
    ref.GetLocatorWs();

    // Carry the animation's relative transform into the target frame.
    __m128 local = UnkQ_InvRotate(a.m_rot.m, b.m_pos.m - a.m_pos.m);
    __m128 rotation = UnkQ_Mul(UnkQ_Conj(a.m_rot.m), b.m_rot.m);
    auto& target = at<Ref>(action, 0x50);
    Locator to = target.GetLocatorWs();
    Locator loc(UnkQ_Rotate(to.m_rot.m, local) + to.m_pos.m, UnkQ_Mul(to.m_rot.m, rotation));
    __m128 y = _mm_max_ps(UnkV_Splat1(ref.GetLocatorWs().m_pos.m), UnkV_Splat1(loc.m_pos.m));
    Locator from = ref.GetLocatorWs();
    __m128 offset = UnkQ_InvRotate(from.m_rot.m, loc.m_pos.m - from.m_pos.m);
    if (offset[2] < 0)
        loc.m_pos.m += UnkV_Abs(UnkV_Splat2(offset)) * forward(ref.GetLocatorWs().m_rot.m);
    loc.m_pos.m = _mm_blend_ps(loc.m_pos.m, y, 2);
    Ref bound(loc, target);

    control = sub_07dcc00(player);
    float duration = sub_09dc500(sub_09f99e0(control, at<uint32_t>(instance, 0x108)));
    ref.GetLocatorWs();
    target.GetLocatorWs();
    float remaining = (1.0f - sub_09fbd50(current)->sub_09e2e50()) * duration;
    uint32_t id = sub_09cd890(current);
    fade(current, id, bound, sub_09fbd50(current)->sub_09e2e50(), remaining);
    sub_04f9e90(request(action, 0xb0), player, NULL);
}

// @func 0x005a5f50
void sub_05a5f50(void* action, Character* player)
{
    sub_049a3e0(action, player);
    sub_04f9f10(request(action, 0xb0), player, NULL);
}

// @func 0x005a5f80
void sub_05a5f80(Action*) {}

// @func 0x005a5f90
void sub_05a5f90(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a5fa0
void sub_05a5fa0(Action*) {}

// @func 0x005a5fb0
void sub_05a5fb0(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a5fc0
void sub_05a5fc0(void* action, Character* player)
{
    sub_049a220(action, player);
    sub_04a0e50(player);
    uint64_t unused;
    sub_05a4fa0(&unused, player, 1, 0.25f);

    alignas(16) uint8_t storage[sizeof(Unk_Request598)];
    __builtin_memset(storage, 0, 25);
    auto* input = new (storage) Unk_Request598;
    input->player = player;
    auto& h = at<Unk_ProcessHandle>(action, 0xb0);
    input->target = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    void* p = at<void*>(player, 0x1170);
    input->probe = slot<Unk_MeleeProbeResult (*)(void*, Process*)>(p, 0x190)(p, input->target);
    input->dir = forward(frame(player).GetLocatorWs().m_rot.m);
    input->flag = false;
    Unk_Action598 result;
    sub_05e98b0(&result, input, sub_05ec450(0xf674bea7, NULL, NULL));
    if (result.record) {
        RECON_ASSERT(!at<void*>(result.record, 0x20), "meleeInfo.m_pAttack->m_attackerInfo == NULL",
                     VAULT_FILE, "Start", 0x4ee);
        sub_05dfc70(&result);
    }
}

// @func 0x005a62c0
void sub_05a62c0(void* action, Character* player)
{
    checkSeparation(action, player);
    sub_049a4b0(action, player);
}

// @func 0x005a63a0
void sub_05a63a0(Action*) {}

// @func 0x005a63b0
void sub_05a63b0(Action* action)
{
    sub_0c81050(action);
}

// @func 0x005a63c0
void sub_05a63c0(void* action, Character* player)
{
    sub_049a220(action, player);
    sub_04a0e50(player);
    uint64_t unused;
    sub_05a4fa0(&unused, player, 1, 0.25f);
}

// @func 0x005a6400
void sub_05a6400(List* list, void*, uint32_t capacity)
{
    if (capacity) {
        Unk_AllocContext context = {12};
        PushAllocator(&context, "", 0, "");
        list->entries = new Entry[capacity];
        PopAllocator();
    } else {
        list->entries = NULL;
    }
    list->count = 0;
    list->capacity = capacity;
    list->stamp = sub_08e41f0();
}

static inline bool validNeighbor(const Edge& edge, bool last)
{
    RigidBody* body = edge.m_handle.ToBody();
    const auto* src = edge.m_pSrcEdge;
    uint16_t index = last ? src->field_3a : src->field_38;
    Edge neighbor(body, index == 0xffff ? NULL : src + (int(index) - src->field_3e));
    Edge checked = neighbor.sub_06ecd90(up(), _mm_set1_ps(0.707f)) ? neighbor : Edge(NULL, NULL);
    return checked.sub_06ecd90(up(), _mm_set1_ps(0.707f));
}

// @func 0x005a6500
float sub_05a6500(Vault* v, const Input* in, Locator* loc, Vec* point, const Input* selected,
                  const Vec*, const void* config, float s)
{
    if (__builtin_fabsf(selected->point.m[1] - in->point.m[1]) > 0.3f)
        return 100000;
    Vec a = in->edge.GetWallNormal(up());
    Vec b = selected->edge.GetWallNormal(up());
    if (dot(a.m, b.m) > -0.8f)
        return 100000;
    __m128 d = _mm_blend_ps(in->point.m - v->origin.m, _mm_setzero_ps(), 0xa);
    if (len(d) > at<float>(config, 0x78) || dot(a.m, d) > 0)
        return 100000;
    __m128 diff = _mm_blend_ps(in->point.m - selected->point.m, _mm_setzero_ps(), 0xa);
    float gap = __builtin_fabsf(dot(a.m, diff));
    if (gap > slot<decltype(&sub_05a41b0)>(v, 0x180)(v, config, s))
        return 100000;

    Vec nearPoint, hit;
    float t = intersect(in->edge, v->origin, tangent(b.m), &nearPoint, &hit).m[0];
    const Vec* origin = &v->origin;
    if (t > 1 || t < 0) {
        bool snap = false;
        if (!validNeighbor(in->edge, false) && !validNeighbor(in->edge, true)) {
            float u = clamp(t, 0, 1);
            if (s > len(in->edge.sub_06eb310().m) * __builtin_fabsf(u - t)) {
                Vec start = in->edge.GetVert0();
                Vec end = in->edge.GetVert1();
                nearPoint = start.m + _mm_set1_ps(u) * (end.m - start.m);
                origin = &nearPoint;
                snap = true;
            }
        }
        if (!snap && len(nearPoint.m - hit.m) > 0.4f)
            return 100000;
    }
    Vec farPoint;
    intersect(selected->edge, *origin, tangent(b.m), &farPoint);
    *point = farPoint;
    loc->m_pos = nearPoint;
    loc->m_rot = sub_0c6e0b0(b);
    __m128 local = UnkQ_InvRotate(loc->m_rot.m, selected->point.m - loc->m_pos.m);
    if (__builtin_fabsf(local[0]) > 0.25f)
        return 100000;
    return len(v->origin.m - in->point.m);
}

// @func 0x005a6db0
void sub_05a6db0(List* list, const Entry* entry)
{
    if (list->count >= list->capacity)
        return;
    RECON_ASSERT(__builtin_isfinite(entry->rating),
                 "IsFinite(const_cast<TProbeRating&>(climbEdgeInfo).GetRating())",
                 PROBE_FILE, "AddEdge", 0x4c);
    copyEntry(list->entries[list->count], *entry);
    ++list->count;
}

// @func 0x005a6ee0
void sub_05a6ee0(List* list, void* iface, float s)
{
    auto* job = list->job();
    if (sub_0937210(job))
        sub_0937230(job);
    if (!list->count)
        return;
    uint32_t step = slot<uint32_t (*)(void*, int)>(iface, 0x10)(iface, 0);
    sub_0936fc0(job, list->count * step, 1, 0x1000, 7, NULL, 0);
    uint32_t index = 0;
    for (uint32_t i = 0; i < list->count; ++i) {
        using Probe = void (*)(void*, Entry*, Job*, uint32_t*, float);
        uint32_t start = index;
        slot<Probe>(iface, 0)(iface, &list->entries[i], job, &index, s);
        RECON_ASSERT(index - start == step, "currentProbeIndex - initialIndex == probesPerEdge",
                     PROBE_FILE, "Kick", 0x5f);
    }
    list->numProbes = index;
    sub_09370e0(job, "", 0, "", index);
}

// @func 0x005a7030
Unk_PlayerJump* sub_05a7030()
{
    return g_15f7c48 = makeVault(0x280, "T1Vault2M", vt_14c41c8, 0x210);
}

// @func 0x005a7130
void sub_05a7130(Vault* v)
{
    releaseVault(v);
}

// @func 0x005a7160
void sub_05a7160(Vault* v)
{
    releaseVault(v);
    sub_0c81050(v);
}

// @func 0x005a71a0
void sub_05a71a0(Vault*, Ctrl*) {}

// @func 0x005a71b0
void sub_05a71b0(Vault*, Ctrl*) {}

// @func 0x005a71c0
bool sub_05a71c0(Vault* v, Ctrl* ctrl, const Vec& position, Vec* dir, void**, float stick)
{
    return selectVault<true>(v, ctrl, position, dir, stick);
}

// @func 0x005a7420
void sub_05a7420(Vault* v, Ctrl* ctrl)
{
    bool flag = queryC8(ctrl->m_pOwner);
    bool far = !(1.85f > at<float>(v, 0x274));
    ctrl->sub_07f4e80(0, true);
    ctrl->CreateAction(0);
    auto* action = (Action*)operator new(0xd0);
    uint32_t mode = at<uint32_t>(v, 0x200) == 2 ? 2 : far;
    sub_05a4ad0(action, flag ? 0x5e58d10d : 0x401a2cb9, mode, &v->first, &at<Ref>(v, 0x210), false);
    ctrl->sub_07f4cd0(0, action);
}

// @func 0x005a74e0
bool sub_05a74e0(Vault*)
{
    return false;
}

// @func 0x005a74f0
bool sub_05a74f0(Vault*)
{
    return false;
}

// @func 0x005a7500
int sub_05a7500(Vault* v)
{
    return at<uint32_t>(v, 0x200) == 2;
}

// @func 0x005a7510
float sub_05a7510(Vault*) { return 0.25f; }

// @func 0x005a7520
uint32_t sub_05a7520(void*, int)
{
    return 9;
}

// @func 0x005a7530
void sub_05a7530(Vault* v, Entry* entry, Job* job, uint32_t* index, float s)
{
    prepareCasts<true>(v, entry, job, index, s);
}

// @func 0x005a7b30
float sub_05a7b30(Vault* v, const Input* in, const Vec* dir, const Vec* limit, float s)
{
    __m128 d = in->point.m - v->origin.m;
    if (in->edge.GetFlags() & 0x20)
        return 100000;
    __m128 xz = _mm_blend_ps(_mm_setzero_ps(), d, 5);
    __m128 sq = UnkV_Dot3(xz, xz);
    if (UnkV_AllTrue(_mm_cmplt_ps(limit->m, sq)))
        return 100000;
    float height = in->point.m[1] - v->origin.m[1];
    if (height < s * 1.7f || height > s * 2.65f)
        return 100000;
    __m128 unit = UnkV_NormalizeOr(xz, sq, _mm_set_ss(1));
    if (dot(unit, dir->m) < 0 || dot(dir->m, in->edge.GetWallNormal(up()).m) < 0.6f)
        return 100000;
    return sq[0];
}

// @func 0x005a7cf0
float sub_05a7cf0(Vault*, const Input*, const Vec*, Vec*, const Vec*, const Vec*, const Vec*, float) { return 100000.0f; }

// @func 0x005a7d00
void sub_05a7d00(void* iface, Entry* entry, Job* job, uint32_t* index, float s)
{
    sub_05a7530((Vault*)((uint8_t*)iface - 0x20), entry, job, index, s);
}

// @func 0x005a7d10
uint32_t sub_05a7d10(void*, int)
{
    return 9;
}

// @func 0x005a7d20 sym=_Z11sub_05a7d20v
__attribute__((constructor)) void sub_05a7d20()
{
    g_15f7c38 = 0;
    sub_059cde0(sub_05a18a0);
    sub_059cde0(sub_05a7030);
}
