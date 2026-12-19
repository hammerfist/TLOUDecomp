// TU 462, 0x455750..0x459736, 48 functions. No source path string.
// After player-edge.cpp. Player::WallShimmy [N] registration at 0x4596f0.
// [V] 0x456160 installs the shimmy action table at 0x14b5bc0 + 0x10 (unk/player-wall-shimmy.h).
#include "unk/player-wall-shimmy.h"
#include "unk/ndlib-io.h"
#include "unk/level.h"
#include "unk/camera.h"
#include "unk/msg.h"
#include "unk/ndphys.h"
#include "unk/player-ledge-drop.h"

namespace {
using Vec = Unk_Vec4;
using Ctrl = Unk_ShimmyCtrl;
template<class T> T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
inline void* part(void* p, size_t offset) { return at<void*>(p, offset); }
template<class R, class... A> R slot(void* p, size_t offset, A... args)
{
    return ((R(*)(void*, A...))(*(void***)p)[offset/8])(p, args...);
}
inline Unk_AnimStateLayer* layer(Character* p) { return sub_09fad80(sub_07dcc00(p)); }
inline const Unk_ParamEntry* param(Unk_CatmullRom* spline, U32 key)
{
    void* data = part(spline, 0x10);
    return data ? sub_07a3700(key, at<I32>(data, 0x18), at<const Unk_ParamEntry*>(data, 0x20)) : NULL;
}
inline bool flag(Unk_CatmullRom* spline, U32 key, bool fallback)
{
    auto* entry = param(spline, key);
    return entry ? *sub_07a3770(entry, &fallback) : fallback;
}
inline void relocate(void*& ptr, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    auto a = (uintptr_t)ptr;
    if (a && a >= lo && a < hi)
        ptr = (void*)(a + delta);
}
}

struct Unk_WallShimmy : Unk_PlayerStateBase
{
    ~Unk_WallShimmy() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_38() override;
};

// @func 0x00455750
Vec sub_0455750(Unk_CatmullRom* spline, const Vec* pos)
{
    if (!spline)
        return _mm_setr_ps(0,0,1,0);
    float splineParam=sub_0787b80(spline, pos, -1, NULL);
    auto point = sub_0786e20(spline,splineParam);
    Vec local, other, tangent;
    EvaluateLocal(spline, point.m_segment, point.m_t, &local, &other, &tangent);
    __m128 t = tangent.m;
    __m128 cross = _mm_sub_ps(_mm_mul_ps(t, _mm_set_ss(1)),
                               _mm_mul_ps(_mm_permute_ps(t, 9), _mm_setr_ps(0,1,0,0)));
    cross = _mm_permute_ps(cross, 9);
    // Q14: swapped-pair dot form (vaddps operand order, 0x4557ef).
    return _mm_sub_ps(_mm_setzero_ps(), UnkV_NormalizeOr(cross, UnkV_Dot3P(cross,cross), _mm_set_ss(1)));
}

// @func 0x00455860
Ctrl* sub_0455860() { return new Ctrl; }

// @func 0x004558c0
Unk_ProcessStateObj* sub_04558c0(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_WallShimmy;
    state->m_pRecord = record;
    return state;
}

// @func 0x004558f0
bool sub_04558f0(Process* p) { return sub_0a802a0(p, &g_15df3d0); }

// @func 0x00455900 sym=_ZN14Unk_ShimmyCtrlD1Ev
// @func 0x00455920 sym=_ZN14Unk_ShimmyCtrlD0Ev
Unk_ShimmyCtrl::~Unk_ShimmyCtrl() {}

// @func 0x00455950
void Unk_ShimmyCtrl::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta,lo,hi);
}

// @func 0x00455960
bool Unk_ShimmyCtrl::vf_30(const Vec* input)
{
    if (_mm_cvtss_f32(UnkV_Dot3(input->m, at<Vec>(m_pOwner, 0x1e90).m)) < 0)
        return false;
    Vec dir = *input;
    auto* spline = sub_0457550(this, &dir);
    if (!spline)
        return false;
    U32 id = sub_09cd890(layer(m_pOwner));
    if (id == 0x9df2c03d || id == 0x3e8f2f85)
        return false;
    Vec pos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    path = sub_04572c0(spline, &pos, m_pOwner->vf_1a0());
    sub_04579d0(this, input);
    return true;
}

// @func 0x004569b0
bool Unk_ShimmyCtrl::vf_58()
{
    if (!sub_07f4f20(0, false))
        return false;
    auto* action = sub_07f4f20(0, false);
    return !action || at<U32>(action, 0x1c) != 1;
}

// @func 0x00456c40
Vec Unk_ShimmyCtrl::vf_68() { return path.normal; }
// @func 0x00456c50
bool Unk_ShimmyCtrl::vf_70() { return path.flags[3]; }
// @func 0x00456c60
bool Unk_ShimmyCtrl::vf_78() { return path.flags[4]; }

// @func 0x00456c70
void Unk_ShimmyCtrl::vf_80(int mode)
{
    auto* current = layer(m_pOwner);
    U32 id = sub_09cd890(current);
    bool jump = id == 0x1e414a8e || id == 0xe94a5ab2;
    if (!jump)
        mode = 0;
    auto* overlay = at<Unk_AnimOverlays*>(sub_07dcc00(m_pOwner), 0x48);
    U32 set = sub_04b0050(mode == 2 ? "wall-shimmy-jump-fail" :
                         mode == 1 ? "wall-shimmy-jump-tell" : "wall-shimmy-default");
    if (overlay->IsOverlaySet(set))
        return;
    overlay->sub_09ee180(set, false);
    if (sub_09cd840(current) || !jump)
        return;
    BoundFrame ref;
    sub_09ce7a0(current, &ref);
    float phase = sub_09fbd50(current)->sub_09e2e50();
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = 1.2f;
    params.m_c8 = 5;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(current, id, &params);
}

// @func 0x00456e60
BoundFrame Unk_ShimmyCtrl::vf_88()
{
    BoundFrame frame;
    sub_09ce530(layer(m_pOwner), &frame);
    return frame;
}

// @func 0x00456ea0
bool Unk_ShimmyCtrl::vf_90()
{
    switch (sub_09cd890(layer(m_pOwner))) {
    case 0x9df2c03d: case 0xd0d92682: case 0xe88b21a7:
    case 0xee53bc14: case 0xef24673a: case 0x1e414a8e:
        return true;
    default: return false;
    }
}

// @func 0x004572c0
Unk_ShimmyPath sub_04572c0(Unk_CatmullRom* spline, const Vec* pos, float)
{
    Unk_ShimmyPath result(spline);
    if (spline) {
        result.normal = sub_0455750(spline, pos);
        result.flags[0] = !flag(spline, 0x8c9a8234, false);
        I32 fallback = 0;
        auto* entry = param(spline, 0x57728c61);
        result.index = entry ? *sub_07a3730(entry, &fallback) : 0;
        result.flags[1] = flag(spline, 0x26b1c0dc, false);
        result.flags[2] = flag(spline, 0x886155f6, false);
        result.flags[3] = !flag(spline, 0x0b80cecb, true);
        result.flags[4] = flag(spline, 0x614adbc0, false);
    }
    return result;
}

// Each of these four default slots is a single ret, shared by other move components.
// @func 0x00458290
void Unk_14b9008::vf_00() {}
// @func 0x004582a0
void Unk_14b9008::vf_08() {}
// @func 0x004582b0
void Unk_14b9008::vf_10() {}
// @func 0x004582d0
void Unk_14b9008::vf_20() {}

// @func 0x004582e0
void sub_04582e0(void* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(at<void*>(p, 0x10), delta, lo, hi);
}

// @func 0x004585a0
void sub_04585a0(void* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    relocate(at<void*>(p, 0x48), delta, lo, hi);
    sub_049a530(p, delta, lo, hi);
}

// @func 0x00458b80 sym=_ZN14Unk_WallShimmyD1Ev
// @func 0x00458b90 sym=_ZN14Unk_WallShimmyD0Ev
Unk_WallShimmy::~Unk_WallShimmy() {}

// @func 0x00458bb0
void Unk_WallShimmy::Enter()
{
    auto* p = m_pOwner;
    bool special = slot<bool>(part(p,0x1150), 0x78);
    // Q14: one call per branch; below, index / camera / params are read and stored in this order.
    if (special)
        slot<void>(part(p,0x10b0), 0x58, 0.2f);
    else
        slot<void>(part(p,0x10b0), 0x98, 0.2f);
    auto* mode = &at<Unk_PlayerMoveMode>(p,0x2528);
    sub_0473160(mode, false, false);
    sub_0472bc0(mode, true);
    sub_04724c0(mode, sub_0472860(mode));
    const U32 index = at<U32>(p,0x27d4);
    void* camera = g_158ad80;
    U64 params = 0;
    sub_028c780(index, &camera, 0, &params, NULL);
    slot<void>(part(p,0x1150), 0x80, 0);
    slot<void>(part(p,0x1088), 0x1a8);
}

// @func 0x00458c80
void Unk_WallShimmy::Exit()
{
    sub_04ba4c0((Unk_AimSettings*)(g_15ea780 + size_t(0x50) * at<U32>(m_pOwner,0x27d4)));
}

// @func 0x004596d0
void Unk_WallShimmy::vf_38() { slot<void>(part(m_pOwner,0x1150), 0x60); }

Unk_StateRecord g_15df3d0;
// @func 0x004596f0 sym=_GLOBAL__sub_I_tu_0462.cpp
static struct Init462 {
    Init462()
    {
        sub_001b9a0(&g_15df3d0, "Player", "WallShimmy", sub_04558c0,
                    StringToStringId("WallShimmy", true), 6);
    }
} s_init462;

// @func 0x00458260
void sub_0458260(void* update, Character* player)
{
    sub_06fa920(&at<Unk_DoubleApBlend>(update, 0x10), player);
}

// @func 0x00458270
void sub_0458270() {} // Shared ret at slot +8 of 0x14b5b48.

// @func 0x00458280
void sub_0458280(void* update, Character* player)
{
    sub_06fb5c0(&at<Unk_DoubleApBlend>(update, 0x10), player);
}

// @func 0x004582c0
void sub_04582c0(void* move, Character* player)
{
    sub_0498870(move, player);
}

// @func 0x00458300
void sub_0458300(Unk_ShimmyAction*) {} // Complete destructor, single ret.

// @func 0x00458310
// Deleting destructor: the complete destructor is empty, so only the free remains [V 0x458310].
void sub_0458310(Unk_ShimmyAction* action) { ::operator delete(action); }

namespace {
void fadeShimmy(Unk_AnimStateLayer* current, const BoundFrame& frame, float phase)
{
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = params.m_a8 = 0.2f;
    params.m_c8 = 2;
    params.m_apRef = frame;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(current, 0x7556b6b7, &params);
}
}

// @func 0x00458320
void sub_0458320(Unk_ShimmyAction* action, Character* player)
{
    auto* current = layer(player);
    sub_09ce110(current, 0xff);
    fadeShimmy(current, action->initial, 0);
    sub_049a220(action, player);
}

// @func 0x00458430
void sub_0458430(Unk_ShimmyAction* action, Character* player)
{
    if (!action->switched) {
        auto* current = layer(player);
        if (sub_09cd890(current) == 0x7556b6b7 && sub_09fbd50(current)->sub_09e2e50() > 0.55) {
            float phase = sub_09fbd50(current)->sub_09e2e50();
            fadeShimmy(current, action->next, phase);
            action->switched = true;
        }
    }
    sub_049a3e0(action, player);
}

namespace {
inline bool validPath(const Unk_CatmullRomHandle& h)
{
    return h.m_index != 0xffffffff && sub_0782cd0(&g_1643670)[h.m_index].m_spline.m_pData == h.m_pData;
}
inline Unk_CatmullRom* resolvePath(const Unk_CatmullRomHandle& h)
{
    return validPath(h) ? &sub_0782cd0(&g_1643670)[h.m_index].m_spline : NULL;
}
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline __m128 cross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                     _mm_mul_ps(b,_mm_permute_ps(a,9))),9);
}
inline __m128 rotate(__m128 q, __m128 v)
{
    __m128 u = cross(q,v);
    __m128 t = _mm_add_ps(_mm_mul_ps(u, _mm_set1_ps(q[3])), cross(q,u));
    return _mm_add_ps(v,_mm_add_ps(t,t));
}
inline BoundFrame emptyFrame()
{
    return BoundFrame(Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)), Unk_Binding());
}
inline void evaluate(Unk_CatmullRom* curve, float arc, Vec& pos, Vec& second, Vec& tangent)
{
    auto t = sub_0787200(curve, NULL, arc);
    EvaluateLocal(curve, t.m_segment, t.m_t, &pos, &second, &tangent);
}
}

// @func 0x00457f50
BoundFrame sub_0457f50(Unk_ShimmyPath* path, const Vec* pos)
{
    if (!validPath(path->handle))
        return emptyFrame();
    auto* curve = resolvePath(path->handle);
    float arc = sub_0788d20(curve, pos, NULL);
    Vec local, second, tangent;
    evaluate(curve, arc, local, second, tangent);
    constexpr float angle = 0.785398163f;
    __m128 q = _mm_setr_ps(0, __builtin_sinf(angle), 0, __builtin_cosf(angle));
    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q,q)));
    __m128 dir = rotate(q,tangent.m);
    float side = dot(_mm_sub_ps(_mm_setzero_ps(),path->normal.m), dir);
    float sign = side >= 0 ? 1 : side < 0 ? -1 : 0;
    dir = _mm_mul_ps(_mm_mul_ps(dir, _mm_set1_ps(sign)), _mm_setr_ps(1,0,1,0));
    Vec unit = UnkV_NormalizeOr(dir, UnkV_Dot3(dir,dir), _mm_setr_ps(0,0,1,0));
    path->normal = _mm_sub_ps(_mm_setzero_ps(), unit.m);
    Vec rot = sub_0c6e0b0(unit);
    return BoundFrame(Locator(local.m, rot.m), at<Unk_Binding>(curve,0xb0));
}

// @func 0x00458950
BoundFrame sub_0458950(Unk_ShimmyPath* path, const Vec* pos, const Vec* offset)
{
    if (!validPath(path->handle))
        return emptyFrame();
    auto* curve = resolvePath(path->handle);
    Vec copy = *pos;
    float arc = sub_0788d20(curve, &copy, NULL);
    Vec local, second, tangent;
    evaluate(curve, arc, local, second, tangent);
    float step = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(offset->m,offset->m)));
    if (dot(offset->m,second.m) < 0)
        step = -step;
    evaluate(curve, arc + step, local, second, tangent);
    return sub_0457f50(path, &local);
}

// @func 0x004569f0
void Unk_ShimmyCtrl::vf_60()
{
    U32 id = sub_09cd890(layer(m_pOwner));
    bool reverse;
    switch (id) {
    case 0xb01fc309: case 0x10226621: case 0x68cd531f: reverse = true; break;
    case 0xd0d92682: case 0xe88b21a7: case 0xee53bc14: reverse = false; break;
    default: return;
    }
    Locator displacement;
    sub_09e42e0(sub_07dcc00(m_pOwner), 0x7339d08c, &displacement);
    __m128 v = displacement.m_pos.m;
    __m128 q = m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m;
    __m128 right = rotate(q, _mm_set_ss(1));
    if (reverse)
        right = _mm_sub_ps(_mm_setzero_ps(), right);
    Locator current;
    sub_09ce590(layer(m_pOwner), &current);
    Vec offset = _mm_mul_ps(right,UnkV_SafeSqrt(UnkV_Dot3(v,v)));
    BoundFrame target = sub_0458950(&path, &current.m_pos, &offset);
    SetApRefOnCurrentState(layer(m_pOwner), target);
}

namespace {
inline float distance462(__m128 a, __m128 b)
{
    __m128 delta = _mm_sub_ps(a,b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
}
inline bool busy(Ctrl* c)
{
    auto* a = c->sub_07f4f20(0,false);
    if (a && at<I32>(a,0x1c) == 0)
        return true;
    a = c->sub_07f4f20(0,false);
    return a && at<I32>(a,0x1c) == 1;
}
bool endpoints(Unk_CatmullRom* curve, const Vec* pos, const Vec* dir,
               float tolerance, const Unk_ShimmyPath* path)
{
    Vec first = sub_07855e0(curve,0);
    Vec last = sub_07855e0(curve,sub_0785870(curve)-1);
    bool start = false, end = false;
    if (distance462(pos->m,first.m) < tolerance) {
        auto t = sub_0786e20(curve,0.f);
        Vec v = sub_0786720(curve,t.m_segment,t.m_t);
        __m128 n = UnkV_NormalizeOr(v.m,UnkV_Dot3(v.m,v.m),_mm_set_ss(1));
        start = dot(_mm_sub_ps(_mm_setzero_ps(), n), dir->m) >= 0;
    }
    if (distance462(pos->m,last.m) < tolerance) {
        auto t = sub_0786e20(curve,1.f);
        Vec v = sub_0786720(curve,t.m_segment,t.m_t);
        __m128 n = UnkV_NormalizeOr(v.m,UnkV_Dot3(v.m,v.m),_mm_set_ss(1));
        end = dot(n,dir->m) >= 0;
    }
    if (path && !path->flags[0])
        return path->index == 0 ? start : end;
    return start || end;
}
}

// @func 0x00456f10
bool Unk_ShimmyCtrl::vf_98(const Vec* pos, const Vec* dir)
{
    if (busy(this) || path.flags[2])
        return false;
    return endpoints(resolvePath(path.handle), pos, dir, 0.05f, &path);
}

// @func 0x004585c0
bool sub_04585c0(Ctrl* c, const Vec* pos, const Vec* dir)
{
    if (busy(c))
        return false;
    auto* curve = resolvePath(c->path.handle);
    return !sub_0785810(curve) && endpoints(curve, pos, dir, 0.025f, NULL);
}

// @func 0x00457550
Unk_CatmullRom* sub_0457550(Ctrl* c, Vec* dir)
{
    __m128 horizontal = _mm_setr_ps(1,0,1,0);
    __m128 flat = _mm_mul_ps(dir->m,horizontal);
    dir->m = UnkV_NormalizeOr(flat, UnkV_Dot3(flat,flat), _mm_set_ss(1));
    Vec pos = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    Unk_CatmullRom* curves[32];
    U32 count = sub_07827b0(&g_1643670, pos, curves, 32, 0xedf79e36, 0, 0.75f);
    Unk_CatmullRom* best = NULL;
    float nearest = __FLT_MAX__;
    for (U32 i = 0; i < count; ++i) {
        auto* curve = curves[i];
        float splineParam=sub_0787b80(curve, &pos, -1, NULL);
        auto t = sub_0786e20(curve,splineParam);
        Vec point = sub_0786340(curve,t.m_segment,t.m_t);
        __m128 diff = _mm_sub_ps(point.m,pos.m);
        __m128 d = _mm_mul_ps(diff,horizontal);
        d = UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0));
        auto path = sub_04572c0(curve, &pos, c->m_pOwner->vf_1a0());
        bool strict = false;
        if (path.flags[1]) {
            Vec first = sub_07855e0(curve, 0);
            Vec last = sub_07855e0(curve,sub_0785870(curve)-1);
            float a = distance462(point.m,first.m);
            float b = distance462(point.m,last.m);
            strict = path.index ? a < b : b < a;
        }
        sub_0c84610(2);
        sub_0c84640("Dot to spline: %1.2f\n", dot(d,dir->m));
        if (dot(d,dir->m) > (strict ? 0.9f : 0.5f)) {
            float square = dot(diff,diff);
            if (square < nearest) {
                best = curve;
                nearest = square;
            }
        }
    }
    return best;
}

namespace {
struct ShimmyMove {
    void** table;
    bool flag;
    Unk_ShimmyPath* path;
    ShimmyMove(Unk_ShimmyPath* p) : table(vt_014b5b80 + 2), flag(false), path(p) {}
};
inline Vec closest(Unk_CatmullRom* curve, const Vec& position)
{
    float splineParam=sub_0787b80(curve, &position, -1, NULL);
    auto point = sub_0786e20(curve,splineParam);
    return sub_0786340(curve, point.m_segment, point.m_t);
}
inline void enqueue(Ctrl* c, void* mem, void* move, void* finish, void* update)
{
    auto* action = new (mem) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    c->sub_07f4cd0(0, action);
}
}

// @func 0x00455aa0
bool Unk_ShimmyCtrl::vf_38(float blend)
{
    Locator anim;
    bool found = sub_09dc710(sub_07dcc00(m_pOwner), 0x7dc0442a, 0xeb87513f, &anim, 0, 0, 0, 0);
    Locator world = m_pOwner->m_boundFrame.GetLocatorWs();
    Vec pos = world.m_pos;
    if (found)
        pos = _mm_add_ps(rotate(world.m_rot.m, anim.m_pos.m), world.m_pos.m);
    Unk_CatmullRom* curves[32];
    U32 count = sub_07827b0(&g_1643670, pos, curves, 32, 0xedf79e36, 0, 1);
    Unk_CatmullRom* selected = NULL;
    // The limit is a constant at 0x455cdc. Each finite candidate can replace its predecessor.
    for (U32 i = 0; i < count; ++i) {
        Vec point = closest(curves[i],pos);
        __m128 d = _mm_sub_ps(pos.m,point.m);
        if (dot(d,d) < __FLT_MAX__)
            selected = curves[i];
    }
    if (!selected)
        return false;
    Vec origin = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    path = sub_04572c0(selected, &origin, m_pOwner->vf_1a0());
    BoundFrame frame = sub_0457f50(&path,&pos);
    sub_07f4e80(0,true);
    CreateAction(2);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x1e414a8e,&frame,blend,blend,0,false,false);
    enqueue(this,mem,new ShimmyMove(&path),NULL,update);
    return true;
}

// @func 0x00455ec0
Unk_ShimmyTarget Unk_ShimmyCtrl::vf_40(BoundFrame* frame)
{
    Vec rotation = frame->GetLocatorWs().m_rot;
    Vec pos = frame->GetLocatorWs().m_pos;
    Unk_CatmullRom* curves[8];
    U32 count = sub_07827b0(&g_1643670,frame->GetLocatorWs().m_pos,curves,8,0xedf79e36,0,0.6f);
    __m128 forward = rotate(rotation.m, _mm_setr_ps(0,0,1,0));
    for (U32 i = 0; i < count; ++i) {
        Vec point = closest(curves[i],pos);
        __m128 d = _mm_sub_ps(pos.m,point.m);
        if (!(dot(d,d) < 0.36f))
            continue;
        auto candidate = sub_04572c0(curves[i],&pos,m_pOwner->vf_1a0());
        if (dot(forward,candidate.normal.m) < -0.707f) {
            Unk_ShimmyTarget result;
            result.frame = sub_0457f50(&candidate, &pos);
            sub_078b000(&result.handle,curves[i]);
            result.valid = true;
            return result;
        }
    }
    return Unk_ShimmyTarget();
}

// @func 0x00456160
void Unk_ShimmyCtrl::vf_48(Unk_ShimmyTarget* target)
{
    auto* curve = resolvePath(target->handle);
    Vec pos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    path = sub_04572c0(curve, &pos, m_pOwner->vf_1a0());
    sub_07f4e80(0,true);
    CreateAction(0);
    void* mem = operator new(0x120);
    auto* frame = sub_044cfb0(m_pOwner);
    auto* move = new ShimmyMove(&path);
    auto* finish = new Unk_14b8cd8(0x7556b6b7);
    auto* action = new (mem) Unk_ShimmyAction(move);
    action->m_pFinishCondition = finish;
    action->ValidatePointers();
    at<void**>(action, 0) = vt_014b5bc0 + 2;
    action->path = &path;
    action->next = target->frame;
    action->initial = *frame;
    action->switched = false;
    __m128 facing = rotate(frame->GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    __m128 start = action->initial.GetLocatorWs().m_pos.m;
    action->initial.sub_0a7c000(_mm_add_ps(start, _mm_mul_ps(facing,_mm_set1_ps(0.25f))));
    sub_07f4cd0(0, action);
    CreateAction(2);
    mem = operator new(sizeof(Unk_14b9260));
    enqueue(this,mem,new ShimmyMove(&path),NULL,NULL);
}

namespace {
inline Unk_PlayerJoypad* pad(Character* p) { return &at<Unk_PlayerJoypad>(p,0x1cb0); }
inline __m128 right462(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float xy = x*y + w*z;
    __m128 v = _mm_setr_ps(-(y*y+z*z),xy,x*z-w*y,xy);
    return _mm_add_ps(_mm_add_ps(v,v),_mm_set_ss(1));
}
inline void playShimmy(Ctrl* c, U32 state, void* update)
{
    void* memory = operator new(sizeof(Unk_14b9260));
    auto* move = new ShimmyMove(&c->path);
    auto* finish = new Unk_14b8cd8(state);
    enqueue(c,memory,move,finish,update);
}
}

// @func 0x004564d0
void Unk_ShimmyCtrl::vf_50()
{
    auto* action = sub_07f4f20(0,false);
    if (!action)
        return;
    if (at<I32>(action,0x1c) == 1 && (at<U32>(action,0x18) | 1) == 3)
        return sub_07f4e80(0,true);
    auto* current = layer(m_pOwner);
    Locator loc;
    sub_09ce590(current,&loc);
    Vec stick = sub_07be3d0(pad(m_pOwner),0);
    __m128 right = right462(loc.m_rot.m);
    U32 anim = 0x4d45adc7;
    if (sub_07be490(pad(m_pOwner),0) != 0) {
        __m128 n = UnkV_NormalizeOr(stick.m, UnkV_Dot3(stick.m,stick.m), _mm_setzero_ps());
        float d = dot(n,right);
        if (!(__builtin_fabsf(d) < 0.5f)) {
            anim = d > 0.5f ? 0xe2d1872c : d < -0.5f ? 0x8e6fcc68 : 0;
            float sign = d < 0 ? -1 : d == 0 ? 0 : 1;
            Vec dir = _mm_mul_ps(right,_mm_set1_ps(sign));
            if (__builtin_fabsf(d) > 0.5f && vf_98(&loc.m_pos,&dir)) {
                sub_07f4e80(0,true);
                CreateAction(1);
                anim = anim == 0xe2d1872c ? 0x3e8f2f85 : 0x9df2c03d;
                auto* mem = operator new(sizeof(Unk_14b9260));
                auto* update = new Unk_14b8d98(anim,NULL,0.2f,0.2f,0,false,false);
                auto* move = new ShimmyMove(&path);
                enqueue(this,mem,move,new Unk_14b8cd8(anim),update);
                return;
            }
            dir = _mm_mul_ps(right462(loc.m_rot.m),_mm_set1_ps(sign));
            if (sub_04585c0(this,&loc.m_pos,&dir))
                anim = 0x4d45adc7;
        }
    }
    if (sub_09cd010(current,anim))
        sub_09cd8e0(current,anim,NULL,-1);
}

// @func 0x004579d0
void sub_04579d0(Ctrl* c, const Vec*)
{
    Vec pos = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    BoundFrame target = sub_0457f50(&c->path,&pos);
    Vec point = target.GetLocatorWs().m_pos;
    __m128 along = _mm_setzero_ps();
    if (validPath(c->path.handle)) {
        auto* curve = resolvePath(c->path.handle);
        Vec first = sub_07855e0(curve,0);
        Vec last = sub_07855e0(curve,sub_0785870(curve)-1);
        along = distance462(first.m,point.m) < distance462(last.m,point.m)
              ? _mm_sub_ps(last.m,first.m) : _mm_sub_ps(first.m,last.m);
    }
    __m128 right = right462(target.GetLocatorWs().m_rot.m);
    bool reverse = dot(_mm_sub_ps(_mm_setzero_ps(),right),along) > 0;
    U32 anim = reverse ? 0xef24673a : 0x011e0e0c;
    float phase = 0;
    if (sub_049e590(c->m_pOwner)) {
        auto* track = sub_0588d90(c->m_pOwner,anim);
        __m128 delta = _mm_sub_ps(pos.m,target.GetLocatorWs().m_pos.m);
        float dist = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_set1_ps(delta[0]*delta[0]+delta[2]*delta[2])));
        phase = ComputePhaseToMatchDistance(track,0,dist+0.25f,1,0,1);
    }
    c->CreateAction(0);
    auto* update = (U8*)operator new(0x140);
    at<const uintptr_t*>(update,0) = vt_14b5b38 + 2;
    sub_06fa6c0(update+0x10,anim,1,target,0.4f,0.4f,0.4f,phase,2,1);
    update[0x102] = reverse;
    playShimmy(c,anim,update);
    c->CreateAction(2);
    void* mem = operator new(sizeof(Unk_14b9260));
    enqueue(c,mem,new ShimmyMove(&c->path),NULL,NULL);
}

struct Unk_ShimmyEdgeList {
    U32 count, capacity;
    Unk_LedgeCandidate* items;
};
struct Unk_ShimmyEdgeResult {
    U64 field_00;
    alignas(16) BoundFrame frame;
    Unk_LedgeCandidate hit;
    Unk_CatmullRomHandle handle;
    Unk_ShimmyEdgeResult() : field_00(0), hit{{NULL,NULL}, {}} { sub_078aff0(&handle); }
};
static_assert(__builtin_offsetof(Unk_ShimmyEdgeResult,hit) == 0x70, "hit offset");
namespace {
inline Ctrl* ctrl(Character* p) { return (Ctrl*)part(p,0x1150); }
void shimmyCamera(Character* p, U32 screen, BoundFrame& frame)
{
    Vec facing = rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    __m128 pos = frame.GetLocatorWs().m_pos.m;
    frame.sub_0a7c000(_mm_add_ps(pos,_mm_mul_ps(facing.m,_mm_set1_ps(-0.75f))));
    pos = frame.GetLocatorWs().m_pos.m;
    frame.sub_0a7c000(_mm_add_ps(pos,_mm_setr_ps(0,0.45f,0,0)));
    const auto* config = (const Unk_CameraConfig*)g_158a9b0;
    auto* camera = sub_028c7d0(screen,&config);
    if (!camera)
        return;
    slot<void>(camera,0x260,15,&frame);
    auto* settings = (Unk_AimSettings*)(g_15ea780+0x50*at<U32>(p,0x27d4));
    sub_04ba4c0(settings);
    float h = 1.570796327f;
    __m128 a = _mm_setr_ps(0,__builtin_sinf(h),0,__builtin_cosf(h));
    a = _mm_mul_ps(a,UnkV_RsqrtNR(UnkV_Dot4(a,a)));
    __m128 b = frame.GetLocatorWs().m_rot.m;
    __m128 v = _mm_add_ps(_mm_mul_ps(a,_mm_set1_ps(b[3])), _mm_mul_ps(b,_mm_set1_ps(a[3])));
    Vec rotation = _mm_add_ps(v,cross(a,b));
    rotation.m[3] = a[3]*b[3] - dot(a,b);
    settings = (Unk_AimSettings*)(g_15ea780+0x50*at<U32>(p,0x27d4));
    OverideHorizontalAngularConstraints(settings,110,*(const Unk_Float4*)&rotation,0);
}
bool transfer462(Unk_WallShimmy* state, Character* p, float scale)
{
    ScopedTempAllocator temp("",0,"");
    Unk_ShimmyEdgeList list = {0,128,(Unk_LedgeCandidate*)operator new[](0x1800)};
    Vec pos = _mm_add_ps(p->m_boundFrame.GetLocatorWs().m_pos.m,_mm_setr_ps(0,1,0,1));
    Vec up = _mm_setr_ps(0,1,0,0);
    Vec limit = _mm_set1_ps(0.707f);
    Unk_FeatureSphere sphere;
    sphere.m_sphere = _mm_add_ps(pos.m,up.m);
    sphere.m_sphere[3] = scale;
    sphere.field_10 = _mm_setzero_ps();
    sub_06e4890(&sphere,&list.count,part(p,0x1e08),&up,&limit,scale*0.3f);
    Unk_ShimmyEdgeResult result;
    auto stick = sub_07be450(pad(p),0);
    __m128 v = _mm_setr_ps(stick.x,0,stick.y,0);
    Vec direction = UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,0,1,0));
    Vec normal = ctrl(p)->vf_68();
    Vec rot = sub_0c6e0b0(_mm_sub_ps(_mm_setzero_ps(),normal.m));
    Locator loc(pos.m,rot.m);
    Unk_FeatureEdgeRef edge(NULL,NULL);
    if (!sub_04cdbf0(&list,p,&loc,&edge,0,&direction,&result,0,&sphere,0))
        return false;
    auto& hit = at<Unk_LedgeCandidate>(p,0x24f0);
    hit.edge.sub_06eba20(result.hit.edge.m_handle.ToBody(),result.hit.edge.m_pSrcEdge);
    hit.point = result.hit.point;
    auto& target = at<BoundFrame>(p,0x2490);
    target = result.frame;
    ctrl(p)->sub_07f4e80(0,true);
    ctrl(p)->CreateAction(0);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x2113723f,&target,0.5f,0.5f,0,false,false);
    auto* move = new Unk_14b9008;
    auto* action = new (mem) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    ctrl(p)->sub_07f4cd0(0,action);
    slot<void>(p,0xa38);
    sub_054ca70(state);
    return true;
}
}

// @func 0x00458ca0
void Unk_WallShimmy::Update()
{
    auto* p = (Character*)m_pOwner;
    float scale = p->vf_1a0();
    U32 screen = at<U32>(p,0x27d4);
    Locator loc = p->m_boundFrame.GetLocatorWs();
    Unk_NearbySearchRequest req = {};
    req.m_00 = screen;
    req.m_08 = &loc;
    req.m_28 = 1;
    auto* joy = pad(p);
    req.m_10 = sub_07be4e0(joy,0x42f684d3,false);
    req.m_12 = sub_07be4e0(joy,0xcace5954,false);
    req.m_11 = sub_07be4e0(joy,0xf942d520,false);
    req.m_13 = sub_07be4e0(joy,0x4c92a407,false);
    req.m_14 = false;
    sub_04e8b80(&req);
    if (sub_0a7de90(p))
        return sub_054ca70(this);
    if (ctrl(p)->vf_70() && sub_07be4e0(joy,0xb420e516,false)) {
        auto* jump = part(p,0x10c8);
        Vec dir = sub_07be3d0(joy,0);
        if (slot<bool>(jump,0x30,&dir,sub_07be490(joy,0))) {
            sub_054ca70(this);
            return slot<void>(p,0xa48);
        }
    }
    if (sub_07be4e0(joy,0x28dcc05a,false)) {
        Vec dir = _mm_setzero_ps();
        ((Unk_LedgeDropCtrl*)part(p,0x10e0))->vf_50(p,&dir,scale*0.5f,scale*1.75f);
        if (((Unk_LedgeDropCtrl*)part(p,0x10e0))->vf_30()) {
            sub_07be5c0(joy,0x28dcc05a);
            slot<void>(p,0xa30);
            return sub_054ca70(this);
        }
    }
    void* camera = g_158ad80;
    U64 params = 0;
    sub_028c780(at<U32>(m_pOwner,0x27d4), &camera, 0, &params, NULL);
    BoundFrame frame = ctrl((Character*)m_pOwner)->vf_88();
    shimmyCamera(p,at<U32>(p,0x27d4),frame);
    if (g_15f5110[0x1ca] && sub_07be490(joy,0) > 0 && transfer462(this,p,scale))
        return;
    int mode = 0;
    if (sub_07be490(joy,0) > 0 && ctrl(p)->vf_70()) {
        auto* jump = part(p,0x10c8);
        Vec dir = sub_07be3d0(joy,0);
        mode = 1;
        if (!slot<bool>(jump,0x130,&dir,&frame,sub_07be490(joy,0))) {
            dir = sub_07be3d0(joy,0);
            mode = dot(dir.m,ctrl(p)->vf_68().m) < 0 ? 0 : 2;
        }
    }
    ctrl(p)->vf_80(mode);
    ctrl(p)->vf_50();
    if (!ctrl(p)->vf_58())
        sub_04b1590(p);
    sub_054ca70(this);
}
