// TU 466, 0x46f190..0x471a06, 24 functions. No source path string.
// Before player-move-mode.cpp. LedgeDrop registration [N] at 0x4719c0.
#include "unk/player-ledge-drop.h"
#include "unk/ndlib-io.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include <stdio.h>
#include <math.h>
#include "unk/ndphys.h"

namespace {
using Vec = Unk_Vec4;
template<class T> T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
inline void* part(void* p, size_t offset) { return at<void*>(p, offset); }
template<class R, class... A> R slot(void* p, size_t offset, A... args)
{
    return ((R(*)(void*, A...))(*(void***)p)[offset/8])(p, args...);
}
inline U32 now() { return at<U32>(sub_0a74fc0(), 0x10); }
inline Unk_PlayerJoypad* pad(Process* p) { return &at<Unk_PlayerJoypad>(p, 0x1cb0); }
inline __m128 axis(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    __m128 a = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    return _mm_add_ps(_mm_add_ps(a,a), _mm_setr_ps(0,0,1,0));
}
}

struct Unk_LedgeDrop : Unk_PlayerStateBase
{
    ~Unk_LedgeDrop() override;
    void Enter() override;
    void Update() override;
    void vf_58() override;
    U32 start;
    bool pending;
    Vec forward;
};
static_assert(sizeof(Unk_LedgeDrop) == 0x30, "ledge state size");

// @func 0x0046f190
Unk_LedgeDropCtrl* sub_046f190()
{
    auto* ctrl = new Unk_LedgeDropCtrl;
    ctrl->speed = 0;
    return ctrl;
}

// @func 0x0046f1d0
Unk_ProcessStateObj* sub_046f1d0(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_LedgeDrop;
    state->start = 0;
    state->m_pRecord = record;
    return state;
}

// @func 0x0046f210
bool sub_046f210(Process* p) { return sub_0a802a0(p, &g_15dff38); }

// @func 0x0046f220 sym=_ZN17Unk_LedgeDropCtrlD1Ev
// @func 0x0046f240 sym=_ZN17Unk_LedgeDropCtrlD0Ev
Unk_LedgeDropCtrl::~Unk_LedgeDropCtrl() {}

// @func 0x0046f270
void Unk_LedgeDropCtrl::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x0046f280
bool Unk_LedgeDropCtrl::vf_30()
{
    auto* action = sub_07f4f20(0, false);
    return action && (at<U32>(action, 0x18) | 1) != 3;
}

// @func 0x0046f2b0
void Unk_LedgeDropCtrl::vf_38()
{
    float target = sub_07be490(pad(m_pOwner), 0);
    __m128 v = at<Vec>(m_pOwner, 0x1e90).m;
    v[1] = 0;
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))) < 1.5f)
        target = 0;
    float step = GetProcessDeltaTime() * 20;
    step = step > 0 ? step : 0;
    float delta = target - speed;
    if (delta < 0)
        speed += delta > -step ? delta : -step;
    else
        speed += delta < step ? delta : step;
    if (speed > target)
        speed = target;
}

// @func 0x0046f670
void Unk_LedgeDropCtrl::vf_48(Character* p, const Vec* direction, float a, float b)
{
    BoundFrame target;
    // Q14: the slot is fetched before the direction is copied, as the image does.
    auto fn = (bool(*)(Unk_LedgeDropCtrl*, Character*, Vec*, BoundFrame*, float, float))(*(void***)this)[0x40/8];
    Vec v = *direction;
    if (fn(this, p, &v, &target, a, b))
        vf_58(p, &target);
}

// @func 0x0046fe80
bool Unk_LedgeDropCtrl::vf_60(Character*, const Locator* loc)
{
    __m128 a = axis(m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 b = axis(loc->m_rot.m);
    return _mm_cvtss_f32(UnkV_Dot3(a,b)) < 0;
}

// @func 0x00471680 sym=_ZN13Unk_LedgeDropD1Ev
// @func 0x00471690 sym=_ZN13Unk_LedgeDropD0Ev
Unk_LedgeDrop::~Unk_LedgeDrop() {}

// @func 0x004716b0
void Unk_LedgeDrop::Enter()
{
    float value = 0.9f;
    I32 duration = 75;
    sub_0bca690(0x9e68611a, (float*)(g_1512af0 + 0x12c), &value, 100, &duration, 1);
    slot<void>(part(m_pOwner, 0x1088), 0x270);
    slot<void>(part(m_pOwner, 0x10b0), 0x98, 0.0f);
    start = now();
    pending = false;
    forward = axis(((Character*)m_pOwner)->m_boundFrame.GetLocatorWs().m_rot.m);
}

// @func 0x004717c0
void Unk_LedgeDrop::Update()
{
    auto* p = (Character*)m_pOwner;
    slot<void>(part(p, 0x10e0), 0x38);
    float y = at<BoundFrame>(p, 0x2490).GetLocatorWs().m_pos.m[1];
    at<float>(m_pOwner, 0x1070) = y;
    if (sub_07be4e0(pad(p), 0x28dcc05a, false) && I32(now() - start) >= 76)
        pending = true;
    if (pending && I32(now() - start) >= 151) {
        auto* owner = m_pOwner;
        float vy = at<Vec>(owner, 0x1e90).m[1];
        SetVelocity(&at<Unk_NdPlayerCollision>(owner, 0x1e30), _mm_setr_ps(0,vy,0,0));
        ((MoveActionController*)part(m_pOwner, 0x10e0))->sub_07f4e80(0, true);
        slot<void>(p, 0xa60);
        slot<void>(part(p, 0x10a0), 0x148);
        slot<void>(part(p, 0x10a0), 0x138);
        MoveAtCurrentVelocity(&at<Unk_NdPlayerCollision>(m_pOwner, 0x1e30));
    } else {
        bool transition = false;
        if (sub_07be4e0(pad(p), 0xb420e516, false) && sub_07be490(pad(p), 0) > 0 &&
            I32(now() - start) <= 74) {
            void* ctrl = part(p, 0x10c8);
            Vec dir = forward;
            transition = slot<bool>(ctrl, 0x30, &dir, sub_07be490(pad(p), 0));
        }
        slot<void>(p, transition ? 0xa48 : 0xa60);
    }
    sub_054ca70(this);
}

// @func 0x00471980
void Unk_LedgeDrop::vf_58()
{
    if (!g_15dee08[0x32])
        return Unk_PlayerStateBase::vf_58();
    auto* player = (Character*)m_pOwner;
    sub_07bec40(player, 11);
    at<U16>(player, 0x1018) = 8;
}

Unk_StateRecord g_15dff38;
// @func 0x004719c0 sym=_GLOBAL__sub_I_tu_0466.cpp
static struct Init466 {
    Init466()
    {
        sub_001b9a0(&g_15dff38, "Player", "LedgeDrop", sub_046f1d0,
                    StringToStringId("LedgeDrop", true), 6);
    }
} s_init466;

namespace {
Vec grabRotation(const Unk_FeatureEdgeRef& edge)
{
    switch (at<U32>(g_15f5110, 0x110)) {
    case 1: return edge.sub_06ebae0();
    case 2: return edge.GetGrabQuaternionSpiderMode();
    default: return edge.sub_06ec2c0();
    }
}

template<bool alternate>
float findLedge(Unk_LedgeDropCtrl* c, Unk_LedgeCandidate* out, const Vec* direction,
                float scale, float a, float b)
{
    Vec origin = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    if (alternate)
        scale = c->m_pOwner->vf_1a0();
    ScopedTempAllocator temp("", 0, "");
    struct { U32 count, capacity; Unk_LedgeCandidate* data; } list =
        {0, 512, (Unk_LedgeCandidate*)operator new[](0x6000)};
    Vec up = _mm_setr_ps(0, 1, 0, 0);
    float radius = alternate ? (a > b ? a : b) : scale;
    I32 count = sub_0924dc0(&origin, &list.count, part(c->m_pOwner, 0x1e08), &up, radius, 0.5f);
    float best = 100000;
    for (I32 i = 0; i < count; ++i) {
        Vec dir = *direction;
        float cost = alternate ? sub_0471040(c, list.data + i, &dir, scale, a, b)
                               : sub_0470170(c, list.data + i, &dir, scale, a, b);
        if (cost < best) {
            best = cost;
            auto& hit = list.data[i];
            RigidBody* body = hit.edge.m_handle.ToBody();
            new (&out->edge) Unk_FeatureEdgeRef(body, hit.edge.m_pSrcEdge);
            out->point = hit.point;
        }
    }
    return best;
}
}

// @func 0x0046ffa0
float sub_046ffa0(Unk_LedgeDropCtrl* c, Unk_LedgeCandidate* out, const Vec* dir,
                  float scale, float speed, float limit)
{
    return findLedge<false>(c, out, dir, scale, speed, limit);
}

// @func 0x00470e50
float sub_0470e50(Unk_LedgeDropCtrl* c, Unk_LedgeCandidate* out, const Vec* dir, float a, float b)
{
    return findLedge<true>(c, out, dir, 0, a, b);
}

// @func 0x0046f3b0
bool Unk_LedgeDropCtrl::vf_40(Character* p, Vec* dir, BoundFrame* target, float, float)
{
    float scale = p->vf_1a0();
    if (g_15f5110[0x128])
        return false;
    __m128 fallback = axis(p->m_boundFrame.GetLocatorWs().m_rot.m);
    dir->m = UnkV_NormalizeOr(dir->m, UnkV_Dot3(dir->m, dir->m), fallback);
    float input = speed;
    if (sub_0473030(&at<Unk_PlayerMoveMode>(p, 0x2528)))
        input = 0;
    auto& hit = at<Unk_LedgeCandidate>(p, 0x24f0);
    Vec copy = *dir;
    if (sub_046ffa0(this, &hit, &copy, p->vf_1a0(), input, scale * 7) == 100000)
        return false;
    Vec rot = grabRotation(hit.edge);
    Locator loc(hit.point.m, rot.m);
    RigidBody* body = hit.edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    *target = BoundFrame(loc, Unk_Binding(body));
    target->SetLocatorWs(sub_0495670(target->GetLocatorWs(), &hit.edge));
    return true;
}

namespace {
void appendDrop(Unk_LedgeDropCtrl* c, BoundFrame* frame, U32 anim, float a, float b, float delay)
{
    c->CreateAction(0);
    void* memory = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(anim, frame, false, false, a, b, delay);
    auto* action = new (memory) Unk_14b9260(new Unk_14b9008);
    action->m_pUpdate = update;
    action->ValidatePointers();
    c->sub_07f4cd0(0, action);
}
inline bool testFrame(Character* p, BoundFrame& frame, float scale)
{
    Locator loc = frame.GetLocatorWs();
    return sub_0449be0(p, &loc, scale);
}
}

// @func 0x0046f710
void Unk_LedgeDropCtrl::vf_50(Character* p, const Vec* dir, float a, float b)
{
    if (g_15f5110[0x99])
        return;
    float scale = p->vf_1a0();
    Vec copy = *dir;
    auto& hit = at<Unk_LedgeCandidate>(p, 0x24f0);
    if (sub_0470e50(this, &hit, &copy, a, b) == 100000)
        return;
    m_pOwner->m_boundFrame.GetLocatorWs();
    hit.edge.GetWallNormal(_mm_setr_ps(0,1,0,0));
    sub_07f4e80(0, true);
    Vec rot = grabRotation(hit.edge);
    Locator loc(hit.point.m, rot.m);
    auto& frame = at<BoundFrame>(p, 0x2490);
    RigidBody* body = hit.edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    frame = BoundFrame(loc, Unk_Binding(body));
    frame.SetLocatorWs(sub_0495670(frame.GetLocatorWs(), &hit.edge));
    sub_09fa100(sub_07dcc00(m_pOwner), 0x7339d08c);
    if (sub_0a7f180(p, 0x1d5fb978)) {
        appendDrop(this, &frame, 0x8a662e9a, 0.2f, 0.2f, 0);
        return;
    }
    auto* mode = &at<Unk_PlayerMoveMode>(p, 0x2528);
    Locator ws = frame.GetLocatorWs();
    bool reverse = vf_60(p, &ws) || sub_0473030(mode);
    if (reverse)
        sub_0473030(mode);
    bool alt = testFrame(p, frame, scale);
    U32 anim = reverse ? (alt ? 0x422b0482 : 0x07fe7359) : (alt ? 0xc4f0a861 : 0x4895eb4e);
    appendDrop(this, &frame, anim, 0.4f, 0.4f, 0);
}

// @func 0x0046fb20
void Unk_LedgeDropCtrl::vf_58(Character* p, BoundFrame* target)
{
    sub_07f4e80(0, true);
    float scale = p->vf_1a0();
    auto& frame = at<BoundFrame>(p, 0x2490);
    frame = *target;
    sub_09fa100(sub_07dcc00(m_pOwner), 0x7339d08c);
    p->vf_1b0((U64)&frame);
    Locator ws = frame.GetLocatorWs();
    if (vf_60(p, &ws)) {
        __m128 forward = axis(p->m_boundFrame.GetLocatorWs().m_rot.m);
        __m128 q = frame.GetLocatorWs().m_rot.m;
        float x = q[0], y = q[1], z = q[2], w = q[3];
        __m128 right = _mm_setr_ps(-(y*y+z*z), x*y+w*z, x*z-w*y, 0);
        right = _mm_add_ps(_mm_add_ps(right,right), _mm_set_ss(1));
        sub_04a0d50(p, !(_mm_cvtss_f32(UnkV_Dot3(forward, right)) > 0));
        bool alt = testFrame(p, frame, scale);
        appendDrop(this, &frame, alt ? 0x422b0482 : 0x07fe7359, 0.4f, 1, 0.15f);
    } else {
        bool alt = testFrame(p, frame, scale);
        appendDrop(this, &frame, alt ? 0xc4f0a861 : 0x4895eb4e, 0.5f, 0.5f, 0);
    }
}

namespace {
inline __m128 upAxis(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 v = _mm_setr_ps(x*y-w*z, -(x*x+z*z), y*z+w*x, -(x*x+z*z));
    return _mm_add_ps(_mm_add_ps(v,v), _mm_setr_ps(0,1,0,0));
}
inline __m128 wall(const Unk_FeatureEdgeRef& edge)
{
    return edge.GetWallNormal(_mm_setr_ps(0,1,0,0)).m;
}
inline __m128 mul(__m128 v, float scale) { return _mm_mul_ps(v, _mm_set1_ps(scale)); }
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline bool blocked(const Vec& origin, const Vec& end, U64 mask, float radius)
{
    sub_0923d00("", 0, "");
    Unk_FeatureFilter filter = {};
    filter.m_mask = mask;
    Vec dir = _mm_sub_ps(end.m, origin.m);
    return _SimpleProbe(&origin, &dir, NULL, &filter, radius, false, 0, 0) >= 0;
}
}

// @func 0x00470a20
float sub_0470a20(Unk_LedgeDropCtrl*, Unk_LedgeCandidate* hit, float scale, float limit)
{
    Unk_SimpleProbe probes[2] = {};
    for (auto& probe : probes)
        probe.m_result.m_t = -1;
    float distance = (float)__builtin_sqrt(double(scale) * (double(limit) + limit) / 10.0) * 5;
    __m128 up = upAxis(grabRotation(hit->edge).m);
    __m128 point = hit->point.m;
    __m128 origin = _mm_add_ps(point, mul(mul(wall(hit->edge), 0.3f), scale));
    probes[0].m_start = origin;
    probes[0].m_dir = _mm_add_ps(mul(mul(up, -10), scale), mul(mul(wall(hit->edge), 2.68f), scale));
    probes[0].m_radius = 0.16f * scale;
    probes[1].m_start = origin;
    __m128 v = _mm_set1_ps(limit);
    __m128 r = _mm_rcp_ps(v);
    r = _mm_add_ps(r, _mm_mul_ps(r, _mm_sub_ps(_mm_set1_ps(1), _mm_mul_ps(v,r))));
    __m128 side = _mm_mul_ps(mul(mul(wall(hit->edge), distance), 10), r);
    probes[1].m_dir = _mm_add_ps(mul(_mm_setr_ps(0,-10,0,-10), scale), side);
    probes[1].m_radius = probes[0].m_radius;
    sub_0923d00("", 0, "");
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, NULL);
    _SimpleProbeBatched(probes, &filter, 2, 0, 7);
    float heights[2];
    for (int i = 0; i < 2; ++i) {
        float& t = probes[i].m_fraction;
        if (t < 0 || (t > 0 && (probes[i].m_result.m_surface & 0x204000)))
            t = 1;
        heights[i] = scale * (10 * t + 0.25f);
    }
    float a = heights[0], b = heights[1];
    if (a < scale * 2 || b < scale * 2)
        return b > a ? a : b;
    return a > b ? a : b;
}

// @func 0x00470170
float sub_0470170(Unk_LedgeDropCtrl* c, Unk_LedgeCandidate* hit, Vec*, float scale, float, float limit)
{
    constexpr float reject = 100000;
    float maxDrop = scale * 8;
    if (g_15f5110[0x9b])
        limit = maxDrop;
    __m128 origin = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 rot = c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m;
    __m128 point = hit->point.m;
    auto& edge = hit->edge;
    if (!(edge.GetFlags() & 0x24))
        return reject;
    __m128 delta = _mm_sub_ps(point, origin);
    __m128 square = UnkV_Dot3(delta,delta);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(square));
    if (!at<U8>(g_156a488, 0x352d) && !(edge.GetFlags() & 2))
        return reject;
    if (dist > scale || scale * 0.5f > dist)
        return reject;
    if (dot(axis(rot), wall(edge)) < 0)
        return reject;
    if (dot(UnkV_NormalizeOr(delta, square, _mm_setzero_ps()), wall(edge)) > 0)
        return reject;
    float drop = sub_0470a20(c, hit, scale, limit);
    if (limit > drop) {
        char msg[256];
        sprintf(msg, "DropHeight = %1.2f", drop);
        return reject;
    }
    wall(edge);
    if ((maxDrop > drop && g_15dee08[0x32]) || !sub_044cee0(&edge))
        return reject;
    __m128 up = upAxis(grabRotation(edge).m);
    Vec start = _mm_add_ps(origin, mul(_mm_setr_ps(0,1.2f,0,1.2f), scale));
    __m128 base = hit->point.m;
    Vec top = _mm_add_ps(mul(up, scale), _mm_add_ps(base, mul(mul(wall(edge), 0.5f), scale)));
    if (blocked(start, top, 0x10001e, scale * 0.2f))
        return reject;
    base = hit->point.m;
    Vec bottom = _mm_add_ps(mul(mul(up,-0.5f), scale), _mm_add_ps(base, mul(mul(wall(edge), 0.5f), scale)));
    if (blocked(top, bottom, 0x10001a, scale * 0.2f))
        return reject;
    if (sub_044c930(&edge) && sub_044c850(&edge, &hit->point, scale)) {
        Vec adjusted = hit->point;
        if (edge.GetFlags() & 2) {
            Vec normal = _mm_sub_ps(_mm_setzero_ps(), axis(grabRotation(edge).m));
            if (sub_05627a0(&adjusted, &normal, NULL, scale))
                return dist;
        }
        Vec pos = hit->point;
        auto ref = edge;
        Vec half = _mm_set1_ps(scale * 0.5f);
        if (!sub_0562af0(&pos, &ref, &half, &adjusted, scale))
            return reject;
        hit->point = adjusted;
    }
    return dist;
}

// @func 0x00471040
float sub_0471040(Unk_LedgeDropCtrl* c, Unk_LedgeCandidate* hit, Vec* dir,
                  float scale, float a, float b)
{
    constexpr float reject = 100000;
    auto& edge = hit->edge;
    if (!(edge.GetFlags() & 0x24))
        return reject;
    __m128 origin = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 rot = c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m;
    __m128 delta = _mm_sub_ps(hit->point.m, origin);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
    __m128 n = wall(edge);
    n = UnkV_NormalizeOr(n, UnkV_Dot3(n,n), _mm_set_ss(1));
    float radius = scale * 0.2f;
    if (dot(n, delta) < 0 && dist > radius)
        return reject;
    if (dot(n, dir->m) < 0 || __builtin_fabsf(hit->point.m[1] - origin[1]) > radius)
        return reject;
    __m128 forward = axis(rot);
    float t = dot(forward, n);
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    float low = a < b ? a : b;
    float high = a > b ? a : b;
    float range = t*b + (1-t)*a;
    range = range > low ? range : low;
    range = range < high ? range : high;
    if (dist > range || !sub_044cee0(&edge) || sub_044c850(&edge, &hit->point, scale))
        return reject;
    if (scale + scale > sub_06e50f0(&edge, scale))
        return reject;
    __m128 point = hit->point.m;
    __m128 lift = _mm_setr_ps(0, scale * 0.5f, 0, 0);
    Vec start = _mm_add_ps(origin, lift);
    Vec top = _mm_add_ps(_mm_add_ps(point, mul(mul(wall(edge), 0.5f), scale)), lift);
    if (blocked(start, top, 0x10001e, radius))
        return reject;
    Vec end = _mm_add_ps(top.m, _mm_setr_ps(0, -2*scale, 0, 0));
    if (blocked(top, end, 0x10001a, radius))
        return reject;
    delta = _mm_sub_ps(point, origin);
    __m128 toward = UnkV_NormalizeOr(delta, UnkV_Dot3(delta,delta), forward);
    return dot(forward, toward) > 0 ? dist - 0.5f : dist;
}
