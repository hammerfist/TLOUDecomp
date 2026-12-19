// c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-edge.cpp
// TU 461, 0x4497c0..0x455746, 134 functions. Owner player8.
// INFERRED: offset views and virtual prototypes in player-edge.h.
#include "unk/player-edge.h"

using namespace EdgeDetail;

U32 g_15df388;
Unk_StateRecord g_15df390, g_15df3b0;

#define PLAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-edge.cpp"

// @func 0x0004497c0
bool sub_04497c0(U32 id)
{
    return id == 0x923325e5 || id == 0x95fc0030 || id == 0xbc4548f8 || id == 0xd378028a;
}

// @func 0x0004497f0
bool sub_04497f0(U32 id)
{
    return sub_04497c0(id) || id == 0x14b63a05 || id == 0x2113723f || id == 0x46740ba5;
}

// @func 0x000449850
Unk_Vec4 sub_0449850(const Unk_Vec4* pos, const Unk_Vec4* direction, int screen)
{
    auto cam = sub_04af780(screen, true);
    return sub_0449980(pos, direction, &cam);
}

// @func 0x000449980
Unk_Vec4 sub_0449980(const Unk_Vec4* pos, const Unk_Vec4* direction, const Unk_RenderCamera* cam)
{
    float x0, y0, x1, y1;
    bool start = sub_0aad640(cam, &x0, &y0, pos);
    Unk_Vec4 end(_mm_add_ps(pos->m, scale(direction->m, 0.05f)));
    bool finish = sub_0aad640(cam, &x1, &y1, &end);
    if (!start || !finish) return _mm_setzero_ps();
    return _mm_mul_ps(unit(_mm_setr_ps(x1 - x0, y1 - y0, 0, y1 - y0)), _mm_setr_ps(-1, -1, 0, -1));
}

// @func 0x000449aa0
void sub_0449aa0(const Unk_FeatureEdgeRef* edge)
{
    if (auto* owner = edge->sub_06ecd70()) queryOwner(owner, 0xbe35e8b5);
}

// @func 0x000449b40
void sub_0449b40(const Unk_FeatureEdgeRef* edge)
{
    if (auto* owner = edge->sub_06ecd70()) queryOwner(owner, 0x8b564bb5);
}

// @func 0x000449be0
bool sub_0449be0(Character* p, const Locator* loc, float size)
{
    if (g_15f5110[0x119] || slot<bool>(control(p), 0x40)) return true;
    if (slot<bool>(control(p), 0x48)) return false;
    auto* config = static_cast<const float*>(LookupPointer(0x63dab4e6));
    auto q = loc->m_rot.m;
    auto dir = scale(forward(q), 1.05f);
    auto origin = _mm_add_ps(loc->m_pos.m, scale(vertical(q), -1.3f * size));
    origin = _mm_sub_ps(origin, scale(dir, size * config[2]));
    Unk_Vec4 start(_mm_add_ps(origin, scale(right(q), 0.1f * size)));
    auto filter = makeFilter(0x10001a);
    if (cast(start, scale(dir, size * (config[2] + config[0])), 0.1f * size, filter) < 0.f) return true;
    start.m = _mm_sub_ps(start.m, scale(right(loc->m_rot.m), 0.2f * size));
    return cast(start, scale(dir, size), 0.1f * size, filter) < 0.f;
}

// @func 0x000449f40
Unk_FeatureEdgeRef sub_0449f40(Unk_FeatureEdgeRef* edge, Locator* loc, bool clamp, bool allowSteep, bool turnCorner)
{
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0)), limit(_mm_set1_ps(0.707f));
    if (!(allowSteep ? edge->sub_06ecf50() : edge->sub_06ecd90(up, limit))) return Edge(nullptr, nullptr);
    auto original = *edge;
    __m128 segment;
    auto project = [&](bool first) {
        auto delta = _mm_sub_ps(loc->m_pos.m, edge->GetVert0().m);
        auto end = edge->GetVert1();
        segment = _mm_sub_ps(end.m, edge->GetVert0().m);
        float denom = dot(segment, segment);
        float numer = dot(segment, delta);
        if (!first && denom == 0.f && numer == 0.f) return 0.f;
        if (denom > 0.f) return numer / denom;
        return numer > 0.f ? 2.f : -1.f;
    };
    float t = project(true);
    bool next = t > 1.f;
    float minDot = turnCorner ? -0.9f : 0.35f;
    // Walk adjacent edges only in the initial direction, stopping at a loop or a short dead end.
    while (t < 0.f || t > 1.f) {
        bool atEnd = t > 1.f;
        auto candidate = adjacent(*edge, atEnd);
        bool valid = candidate.sub_06ecd90(up, limit);
        bool follow = atEnd == next && valid && (candidate.GetFlags() & 0x24);
        if (follow && !adjacent(candidate, atEnd).m_pSrcEdge)
            follow = length(candidate.sub_06eb310().m) > 0.05f;
        if (follow) {
            auto wall = candidate.GetWallNormal(up);
            follow = dot(wall.m, edge->GetWallNormal(up).m) > minDot;
        }
        if (!follow) {
            if (clamp) {
                loc->m_pos = atEnd ? edge->GetVert1() : edge->GetVert0();
                loc->m_rot = grabRotation(*edge);
                return *edge;
            }
            break;
        }
        edge->sub_06eba20(candidate.m_handle.ToBody(), candidate.m_pSrcEdge);
        loc->m_rot = grabRotation(*edge);
        t = project(false);
        if (t < 0.f || t > 1.f) {
            auto prev = adjacent(*edge, false);
            auto following = adjacent(*edge, true);
            if (sameEdge(prev, following) || sameEdge(*edge, original)) break;
        }
    }
    loc->m_pos.m = _mm_add_ps(edge->GetVert0().m, scale(segment, t));
    loc->m_rot = grabRotation(*edge);
    return *edge;
}

// @func 0x00044ae70
Unk_Vec4 sub_044ae70(const Unk_FeatureEdgeRef* edge, const Unk_Vec4* pos, const Unk_Vec4* direction, Character* p, bool turnCorner)
{
    float size = slot<float>(p, 0x1a0);
    auto segment = edge->sub_06eb310();
    auto offset = _mm_sub_ps(pos->m, edge->GetVert0().m);
    bool next = dot(segment.m, direction->m) > 0;
    float distance = next ? length(segment.m) - length(offset) : length(offset);
    auto vertex = [next](const Edge& e) { return next ? e.GetVert1() : e.GetVert0(); };
    auto delta = _mm_sub_ps(vertex(*edge).m, pos->m);
    float len = length(delta);
    float margin = size * 0.33f;
    if (len > size * 1.e-6f)
        delta = scale(delta, __builtin_fmaxf(0.f, len - margin) / len);

    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0));
    auto down = scale(_mm_setr_ps(0, -0.72f, 0, -0.72f), size);
    auto wall = [&](const Edge& e) { return e.GetWallNormal(up).m; };
    Unk_Vec4 start(_mm_add_ps(_mm_add_ps(pos->m, scale(wall(*edge), margin)), down));
    auto from = _mm_add_ps(pos->m, scale(wall(*edge), margin));
    Unk_FeatureFilter filter;
    sub_0923d00("", 0, "");
    sub_06ecf90(&filter, nullptr);
    Unk_Vec4 dir(delta);
    float fraction = _SimpleProbe(&start, &dir, nullptr, &filter, size * 0.3f, false, 0, 0.f);
    if (fraction >= 0.f) return _mm_set1_ps(fraction * distance);

    float minDot = turnCorner ? -0.9f : 0.35f;
    auto first = adjacent(*edge, next);
    if (first.m_pSrcEdge && dot(wall(*edge), wall(first)) < minDot) return _mm_set1_ps(distance);
    auto eligible = [&](const Edge& candidate) {
        return candidate.m_pSrcEdge && !sameEdge(candidate, *edge) && (candidate.GetFlags() & 0x24);
    };
    auto corner = [&](const Edge& a, const Edge& b, __m128 at) {
        auto n = wall(a), m = wall(b);
        auto bisector = scale(_mm_add_ps(n, m), margin * (1.f - 0.5f * dot(n, m)));
        return _mm_add_ps(_mm_add_ps(at, bisector), down);
    };
    Unk_SimpleProbe probes[5]{};
    for (auto& probe : probes) {
        probe.m_result.m_t = -1.f;
        probe.m_fraction = -1.f;
    }
    auto cursor = _mm_add_ps(_mm_add_ps(from, delta), down);
    int count = 0;
    auto append = [&](const __m128 end, float radius) {
        auto& probe = probes[count++];
        probe.m_start.m = cursor;
        probe.m_dir.m = _mm_sub_ps(end, cursor);
        probe.m_radius = radius;
        cursor = end;
    };
    if (eligible(first)) append(corner(*edge, first, vertex(*edge).m), 0.001f);
    auto current = first;
    while (count < 5 && eligible(current)) {
        auto following = adjacent(current, next);
        bool linked = following.m_pSrcEdge && dot(wall(current), wall(following)) > minDot;
        auto begin = next ? current.GetVert0() : current.GetVert1();
        auto end = vertex(current);
        auto goal = linked ? corner(current, following, end.m) :
                             _mm_add_ps(cursor, _mm_sub_ps(end.m, begin.m));
        append(goal, size * 0.001f);
        if (!linked) break;
        current.sub_06eba20(following.m_handle.ToBody(), following.m_pSrcEdge);
    }
    sub_0923d00("", 0, "");
    sub_06ecf90(&filter, nullptr);
    _SimpleProbeBatched(probes, &filter, count, 0, 7);
    auto adjacentEdge = adjacent(*edge, next);
    current.sub_06eba20(adjacentEdge.m_handle.ToBody(), adjacentEdge.m_pSrcEdge);
    if (probes[0].m_fraction >= 0.f) return _mm_set1_ps(distance);
    // The second pass accumulates walkable distance, including unprobed links beyond the batch.
    for (int i = 1; eligible(current); ++i) {
        auto following = adjacent(current, next);
        bool linked = following.m_pSrcEdge && dot(wall(current), wall(following)) > minDot;
        auto begin = next ? current.GetVert0() : current.GetVert1();
        auto end = vertex(current);
        float span = length(_mm_sub_ps(end.m, begin.m));
        if (i < count && probes[i].m_fraction >= 0.f) {
            span *= probes[i].m_fraction;
            linked = false;
        }
        if (!linked) span -= size * 0.05f;
        distance += span;
        if (!linked) break;
        current.sub_06eba20(following.m_handle.ToBody(), following.m_pSrcEdge);
    }
    return _mm_set1_ps(__builtin_fmaxf(distance, 0.f));
}

// @func 0x00044c6a0
Unk_ProcessStateObj* sub_044c6a0(const Unk_StateRecord* record, void*)
{
    auto* state = static_cast<Unk_ProcessStateObj*>(::operator new(0x2c0));
    field<void**>(state, 0) = vt_14b5530 + 2;
    field<U32>(state, 0x20) = 0;
    field<U32>(state, 0x2c) = 0;
    field<U32>(state, 0x30) = 0;
    field<U8>(state, 0x60) = 0;
    sub_0936f00(&field<Unk_CastJob>(state, 0x80));
    for (int i = 0; i < 2; ++i) {
        auto* entry = &field<U8>(state, 0x180 + 0xa0 * i);
        field<Unk_Vec4>(entry, 0).m = _mm_setzero_ps();
        field<U64>(entry, 0x20) = 0;
        field<float>(entry, 0x28) = -1.f;
        field<U32>(entry, 0x50) = 0;
        __builtin_memset(entry + 0x30, 0, 0x1c);
    }
    field<U64>(state, 0x2a0) = 0;
    field<U32>(state, 0x2a8) = 0;
    state->m_pRecord = record;
    return state;
}

// @func 0x00044c780
bool sub_044c780(Process* p)
{
    return sub_0a802a0(p, &g_15df390);
}

// @func 0x00044c790
bool sub_044c790(Process* p)
{
    return sub_0a802a0(p, &g_15df3b0);
}

// @func 0x00044c7a0
bool sub_044c7a0(const Unk_FeatureEdgeRef* edge)
{
    return edge->m_pSrcEdge && (edge->GetFlags() & 0x20);
}

// @func 0x00044c7c0
bool sub_044c7c0(const Unk_FeatureEdgeRef* edge)
{
    return edge->sub_06ecd90(_mm_setr_ps(0, 1, 0, 0), _mm_set1_ps(0.707f)) &&
           sub_044c7a0(edge);
}

// @func 0x00044c820
MoveActionController* sub_044c820()
{
    auto* c = static_cast<MoveActionController*>(::operator new(0x1640));
    sub_0452520(c);
    return c;
}

// @func 0x00044c850
bool sub_044c850(const Unk_FeatureEdgeRef* edge, const Unk_Vec4* pos, float height)
{
    auto* owner = edge->sub_06ecd70();
    if (!owner) return false;
    auto type = field<U32>(owner, 0x30);
    if (type != 0xf812794b && type != 0xdfddf753) return false;
    auto loc = field<BoundFrame>(owner, 0xd0).GetLocatorWs();
    auto local = UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(pos->m, loc.m_pos.m));
    return _mm_cvtss_f32(UnkV_Splat1(local)) < height + height;
}

// @func 0x00044c930
bool sub_044c930(const Unk_FeatureEdgeRef* edge)
{
    auto* owner = edge->sub_06ecd70();
    return owner && field<U32>(owner, 0x30) == 0xdfddf753;
}

// @func 0x00044c950
Unk_Vec4 sub_044c950(Character* p, const Unk_Vec4* stick, const Locator* loc)
{
    I32 screen = field<I32>(p, 0x27d4);
    return projectStick(sub_04af340(screen, sub_0a7f180(p, 0xd69dcc37)), stick, loc);
}

// @func 0x00044cc40
Unk_Vec4 sub_044cc40(Character*, const Unk_Vec4* stick, const Locator* loc, const Locator* camera)
{
    return projectStick(*camera, stick, loc);
}

// @func 0x00044cee0
bool sub_044cee0(const Unk_FeatureEdgeRef* edge)
{
    if (!edge->sub_06ecd70()) return true;
    auto reply = queryOwner(edge->sub_06ecd70(), 0x9f72cde2);
    return !reply.m_type || U8(reply.m_value);
}

// @func 0x00044cfb0
BoundFrame* sub_044cfb0(Process* p)
{
    return &field<BoundFrame>(control(p), 0x140);
}

// @func 0x00044cfc0
BoundFrame* sub_044cfc0(Process* p)
{
    return &field<BoundFrame>(control(p), 0x1a0);
}

// @func 0x00044cfd0
Unk_FeatureEdgeRef sub_044cfd0(Character* p)
{
    return field<Edge>(control(p), 0x128);
}

// @func 0x00044d000
void sub_044d000(Character* p, const Unk_FeatureEdgeRef& edge, const Locator& loc)
{
    // The slot is loaded before the arguments are copied (call through a register).
    void* c = control(p);
    const auto set = reinterpret_cast<void (*)(void*, Unk_FeatureEdgeRef*, Locator*)>(
        (*static_cast<void***>(c))[0x198 / 8]);
    auto copy = edge;
    auto target = loc;
    set(c, &copy, &target);
}

// @func 0x00044d050
void sub_044d050(Character* p, const BoundFrame& frame)
{
    slot<void>(control(p), 0x1a0, &frame);
}

// @func 0x00044d070
Unk_Vec4 sub_044d070(void* cache, Character* p, const Unk_Vec4* stick, const Locator* loc)
{
    auto& valid = field<bool>(cache, 0x20);
    if (length(stick->m) <= 0.f) valid = false;
    auto& camera = field<Locator>(cache, 0);
    if (!valid) {
        I32 screen = field<I32>(p, 0x27d4);
        camera = sub_04af340(screen, sub_0a7f180(p, 0xd69dcc37));
        valid = true;
    }
    return projectStick(camera, stick, loc);
}

// @func 0x00044d3f0
void sub_044d3f0(void* self)
{
    field<bool>(self, 0x20) = false;
}

// @func 0x00044d400
void sub_044d400(void* self)
{
    field<bool>(self, 0x20) = false;
}

// @func 0x00044d410
void sub_044d410(Unk_ProcessStateObj* state)
{
    field<void**>(state, 0) = vt_14b5530 + 2;
    sub_0927c10(&field<Unk_CastJob>(state, 0x80));
    state->Unk_ProcessStateObj::~Unk_ProcessStateObj();
}

// @func 0x00044d440
void sub_044d440(Unk_ProcessStateObj* state)
{
    sub_044d410(state);
    sub_0c81050(state);
}

// @func 0x00044d950
void sub_044d950(void* self)
{
    auto* p = player(self);
    slot<void>(control(p), 0x148);
    slot<void>(control(p), 0x138);
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
    overlays->sub_09ee180(sub_04b0050("ledge-grab"), false);
    if (!sub_0a7f1e0(p, 0xd69dcc37)) {
        auto edge = sub_044cfd0(p);
        sub_0449b40(&edge);
        sub_07bec40(p, 5);
        field<U16>(p, 0x1018) = 2;
    }
    if (sub_0a7f1e0(p, 0x6a3a8c4c)) sub_0571870(p, false);
}

// @func 0x00044dab0 sym=_Z11sub_044dab0P19Unk_PlayerStateBase
void sub_044dab0(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    auto* pad = joy(p);
    float size = slot<float>(p, 0x1a0);
    sub_04a0d50(p, false);
    if (sub_07be490(pad, 0) == 0) field<U8>(state, 0x60) = 0;
    sub_044fcc0(state);
    if (sub_04b0540(p, 0)) return sub_054ca70(state);
    auto& saved = field<BoundFrame>(p, 0x2490);
    slot<void>(p, 0x1b0, &saved);
    auto* layer = sub_09fa100(sub_07dcc00(player(state)), 0x7339d08c);
    sub_04a62c0(p);
    slot<void>(control(p), 0x188);

    ScopedTempAllocator temp("", 0, "");
    Unk_ShimmyEdgeList list{0, 1024, static_cast<Unk_LedgeCandidate*>(::operator new[](0xc000))};
    auto& frame = field<BoundFrame>(p, 0xd0);
    Unk_FeatureSphere sphere{_mm_blend_ps(frame.GetLocatorWs().m_pos.m, _mm_set1_ps(size*5.f), 8), _mm_setzero_ps()};
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0)), limit(_mm_set1_ps(0.707f)), axis(up);
    if (field<U32>(g_15f5110, 0x110)) axis.m = vertical(sub_044cfb0(p)->GetLocatorWs().m_rot.m);
    sub_06e4890(&sphere, &list.count, field<void*>(p, 0x1e08), &axis, &limit, size*0.3f);
    auto edge = sub_044cfd0(p);
    sub_044cfb0(p)->GetLocatorWs();
    bool ladder = sub_044c7c0(&edge);
    sub_044fb50(state);
    if (sub_0a7f1e0(p, 0x7be89434)) return sub_054ca70(state);
    slot<void>(control(p), 0x50);
    auto* overlays = field<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48);
    sub_09fa7a0(sub_07dcc00(p));
    overlays->sub_09ee180(sub_04b0050(ladder ? "ledge-ladder" : "ledge-grab"), false);
    if (!sub_044fe90(state, p)) return;
    sub_09cd890(sub_09fa100(sub_07dcc00(p), 0x7339d08c));
    auto* coll = collision(p);
    auto* body = sub_044cfd0(p).m_handle.ToBody();
    if (body && !sub_0a6c2d0(body)) body = nullptr;
    SetHangingOnObject(coll, body);
    if (!slot<bool>(control(p), 0x1e0)) {
        control(p)->sub_07f4e80(0, true);
        slot<void>(&field<U8>(field<void*>(p, 0x1080), 0x128), 0xb0, 0x8801f3e2u, true, 0, 0);
        releaseEdge(player(state), true);
        return sub_054ca70(state);
    }
    field<float>(p, 0x1070) = y(frame.GetLocatorWs().m_pos.m);
    if (sub_0450470(state)) return sub_054ca70(state);
    if (slot<bool>(control(p), 0x108)) {
        if (sub_0450470(state) || sub_0450a00(state)) return sub_054ca70(state);
        g_15f5110[0x1ab] = 0;
        sub_07be4e0(pad, 0x187bb094, false);
    }
    auto* owner = sub_044cfd0(p).sub_06ecd70();
    auto frames = p->vf_b0().m_value;
    auto isLadder = [p]() { auto e = sub_044cfd0(p); return sub_044c7a0(&e); };
    float distance = field<float>(state, 0x294);
    if (!isLadder() && frames >= 21 && !(distance >= 0 && distance < size*1.2f)) {
        SetVelocity(coll, _mm_setzero_ps());
        float depth = 0;
        if (sub_0649970() == 3 || isLadder()) sub_0450e60(state, &depth, size);
        if (isLadder()) sub_044cfd0(p).GetWallNormal(up);
        Edge tempEdge(nullptr, nullptr);
        if (g_15dee08[0x32]) sub_07be4e0(pad, 0x28dcc05a, false);
        auto stop = [&]() {
            sub_054ca70(state);
            SetVelocity(coll, _mm_blend_ps(field<Unk_Vec4>(p, 0x1e90).m, _mm_setzero_ps(), 5));
        };
        if (sub_09cd890(layer) == 0x2bccf533 || sub_09cd890(layer) == 0x96c3be89) {
            control(p)->sub_07f4e80(0, true);
            sub_04b0b80(p);
            return stop();
        }
        if (sub_09cd890(layer) != 0x4b4985be && sub_09cd890(layer) != 0x7220b882 &&
            sub_09cd890(layer) != 0x78ce3a44 && sub_09cd890(layer) != 0x20e141b0 && !g_15f5110[0x116]) {
            frame.GetLocatorWs();
            sub_04af340(field<I32>(p, 0x27d4), true);
            releaseEdge(player(state), true);
            if (owner) queryOwner(owner, 0x380e50b8);
            return stop();
        }
    }
    slot<void>(control(p), 0x130);
    slot<void>(control(p), 0x140);
    auto* extra = sub_09fa100(sub_07dcc00(p), 0xf9d5b190);
    auto refresh = [&]() {
        auto* obj = player(state);
        auto& stamp = field<I32>(state, 0x30);
        if (slot<bool>(field<void*>(obj, 0x1088), 0x318)) stamp = sub_0a74fc0()->m_frame;
        if (sub_0a74fc0()->m_frame - stamp < 120 || slot<bool>(control(obj), 0x80))
            slot<void>(control(obj), 0x150);
        if (extra) setBlock(control(p), 0xd19f7bec, 0);
    };
    refresh();
    if (g_15f5110[0xe0]) {
        sub_044cfb0(p)->GetLocatorWs();
        sub_07be3d0(pad, 0);
        sub_07be490(pad, 0);
    }
    auto blocked = [p]() { return slot<bool>(field<void*>(p, 0x1138), 0xe8); };
    g_15f5110[0x4c] = sub_04510a0(state) && !blocked();
    if (!g_15f5110[0x4c]) field<I32>(g_15f5110, 0x48) = sub_0a74fc0()->m_frame;
    bool reset = g_15f5110[0x4c];
    bool flagB = false, hasTarget = false, canShimmy = false, flagD = false;
    U32 type = 0;
    Unk_Vec4 target(_mm_setzero_ps());
    sub_0451180(state, &list, reset, &hasTarget, &flagB, &canShimmy, &flagD, &target, &type);
    Edge temp1(nullptr, nullptr), temp2(nullptr, nullptr);
    sub_044cfb0(p)->GetLocatorWs();
    auto direction = sub_07be3d0(pad, 0);
    sub_07be450(pad, 0);
    auto wall = sub_044cfd0(p).GetWallNormal(up);
    auto input = sub_07be3d0(joy(player(state)), 0);
    auto normalized = [&](__m128 v) { return dot(v,v) > 1.e-30f ? unit(v) : up.m; };
    float align = !g_15f5110[0x118] ? dot(normalized(input.m), wall.m) : 0;
    if (sub_07be490(pad, 0) > 0.3f && !blocked())
        reset |= align > (g_15f5110[0x118] ? 2.f : 0.8f);
    reset = !g_15f5110[0x118] && !g_15f5110[0x117] && reset && g_15f5110[0xb5];
    bool skip = reset;
    if (!reset && sub_07be490(pad, 0) > 0.3f) {
        auto normal = sub_044cfd0(p).GetWallNormal(up);
        if (type == 1 && dot(normalized(direction.m), normal.m) < -0.707f) hasTarget = false;
    }
    auto* shimmy = field<Unk_ShimmyCtrl*>(p, 0x1150);
    auto dest = shimmy->vf_40(sub_044cfb0(p));
    if (blocked()) hasTarget = false;
    slot<bool>(field<void*>(p, 0x1138), 0xc8, __FLT_MAX__);
    bool suppress = false;
    if (auto* obj = sub_044cfd0(player(state)).sub_06ecd70()) {
        auto reply = queryOwner(obj, 0x2c7f15ba);
        suppress = reply.m_type && U8(reply.m_value) && !hasTarget;
    }
    bool locked = sub_04512e0(state);
    if (hasTarget && (reset || !(sub_0452290(state, &target) <= -1000.f))) {
        sub_0451360(state, &target, true, type == 1, false);
        if (type != 1 && hasTarget) skip = false;
    } else {
        hasTarget = false;
        sub_0451360(state, &target, false, reset, false);
    }
    refresh();
    sub_07be4e0(pad, 0xb420e516, false);
    if (!skip && !hasTarget) {
        float strength = sub_07be490(pad, 0);
        auto dir = sub_07be3d0(pad, 0);
        auto normal = sub_044cfd0(p).GetWallNormal(up);
        if (canShimmy && strength * dot(dir.m, normal.m) < 0.05f && dest.valid) {
            field<Unk_ShimmyCtrl*>(p, 0x1150)->vf_48(&dest);
            slot<void>(p, 0xa80);
            return sub_054ca70(state);
        }
    }
    Unk_ShimmyEdgeResult result;
    if (!suppress && !locked) {
        auto dir = stickDirection(state, player(state));
        bool disabled = blocked();
        if ((y(dir.m) > 0 || !disabled) &&
            slot<bool>(field<void*>(p, 0x10c8), 0x48, &list, &dir, 2.f*sub_07be490(pad, 0))) {
            slot<void>(p, 0xa48);
            if (owner) queryOwner(owner, 0x380e50b8);
            return sub_054ca70(state);
        }
    }
    bool manual = ((sub_07be4e0(pad, 0xb420e516, false) && slot<bool>(control(p), 0x120)) ||
                   sub_07be4e0(pad, 0x28dcc05a, false)) && !slot<bool>(control(p), 0x110);
    if (!manual) {
        if (g_15f5110[0x1ca] && sub_04516c0(state, &list)) return sub_054ca70(state);
        if (g_15f5110[0x1ca] && sub_07be490(pad, 0) > 0) {
            Unk_ShimmyEdgeResult hit;
            sub_044cfd0(p).sub_06eb310();
            sub_044cfb0(p)->GetLocatorWs();
            Locator cam;
            sub_07be280(&cam, pad);
            auto stick = sub_07be450(pad, 0);
            auto raw = _mm_setr_ps(stick.x, stick.y, 0, stick.y);
            Unk_Vec4 dir(dot(raw,raw) > 1.e-30f ? unit(raw) : _mm_setr_ps(0,0,1,0));
            auto loc = sub_044cfb0(p)->GetLocatorWs();
            auto current = sub_044cfd0(p);
            // 0x44f36b passes the address of the direction cache in the last stack slot.
            if (sub_04cdbf0(&list,p,&loc,&current,0,&dir,&hit,0,nullptr,&field<U8>(state,0x40))) {
                auto* data = reinterpret_cast<void*>(hit.field_00);
                if (!(data && field<U32>(data, 0x54) == 0x9d9e8e87 && field<bool>(state, 0x298)) &&
                    slot<bool>(control(p), 0x100, &hit, 0)) return sub_054ca70(state);
            }
        }
        if (!slot<bool>(control(p), 0x108)) {
            slot<void>(control(p), 0x130);
            sub_0451990(state);
            field<I32>(state, 0x2c) = sub_0a74fc0()->m_frame;
            return sub_054ca70(state);
        }
    }
    auto pos = frame.GetLocatorWs().m_pos;
    const Unk_ParamEntry* entry;
    sub_07ff760(g_1647396, &entry, 1, &pos, 0xcde4b742, 0x840093c9, 0.1f);
    auto* c = control(p);
    auto original = field<Edge>(c, 0x128);
    auto copy = original;
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    auto adjusted = slot<Locator>(c, 0xa0, &copy, &loc);
    slot<void>(control(p), 0x198, &original, &adjusted);
    saved = *sub_044cfb0(p);
    if (sub_09cd890(layer) == 0xccaa8433 || sub_09cd890(layer) == 0x0d0f2404 ||
        sub_09cd890(layer) == 0xbb40b813 || slot<bool>(field<void*>(p, 0x1088), 0x318) ||
        slot<bool>(control(p), 0x80)) slot<void>(control(p), 0x150);
    if (extra) setBlock(control(p), 0xd19f7bec, 0);
    auto* seq = sub_049dc80(p);
    auto* msg = message(seq);
    if (msg) field<U8>(msg, 0) = 0;
    seq->sub_07f4500(0x40550020, msg);
    slot<void>(state, 0x60);
    sub_0451990(state);
}

// @func 0x00044f6c0
void sub_044f6c0(void* self)
{
    float size = slot<float>(player(self), 0x1a0);
    auto* p = player(self);
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    sub_0451c40(&field<Unk_CastJob>(self, 0x80), &loc, false, size);
    for (int i = 0; i < 2; ++i) {
        auto* job = slot<Unk_CastJob*>(control(p), i ? 0x1c0 : 0x1b8);
        auto up = vertical(loc.m_rot.m);
        auto dir = forward(loc.m_rot.m);
        if (sub_0937210(job)) sub_0937230(job);
        auto& probe = field<Unk_SimpleProbe>(job, 0xd0);
        auto start = _mm_add_ps(loc.m_pos.m, scale(up, size * (i ? 0.f : -1.3f)));
        probe.m_start.m = _mm_sub_ps(start, scale(dir, size * (i ? 0.2f : 0.4f)));
        probe.m_dir.m = scale(_mm_setr_ps(0, 1, 0, 1), size * (i ? 1.2f : -6.f));
        probe.m_radius = size * 0.1f;
        sub_0923e20(job, &probe, 1, 1, 0, 7);
        sub_0923d00("", 0, "");
        Unk_FeatureFilter filter;
        if (i) sub_06ed010(&filter);
        else sub_06ecf90(&filter, nullptr);
        sub_0924100(job, &probe, &filter, 1);
    }
}

// @func 0x00044fa50
Unk_Vec4 sub_044fa50(void* self)
{
    return GetDefaultCameraLookAtPoint(field<Character*>(self, 8));
}

// @func 0x00044fa70
void sub_044fa70(void* self)
{
    auto* p = field<Character*>(self, 8);
    sub_07bec40(p, 11);
    field<U16>(p, 0x1018) = 8;
    field<U8>(p, 0x578) |= 1;
    sub_07c2580(50, 60, p);
    auto loc = field<BoundFrame>(p, 0xd0).GetLocatorWs();
    Unk_Vec4 facing(forward(loc.m_rot.m));
    sub_07c25a0(p, &facing);
}

// @func 0x00044fb40
bool sub_044fb40(const void*)
{
    return false;
}

// @func 0x00044fb50
void sub_044fb50(void* self)
{
    auto* p = player(self);
    auto* mode = &field<Unk_PlayerMoveMode>(p, 0x2528);
    if (!sub_0472b80(mode, sub_0472860(mode))) {
        U32 value = sub_0472860(mode);
        auto* layer = sub_09fad80(sub_07dcc00(p));
        if (!sub_09cd840(layer)) {
            U32 id = sub_09cd890(layer);
            float phase = sub_09fbd50(layer)->sub_09e2e50();
            Unk_AnimFadeParams params;
            params.m_a0 = phase;
            params.m_a4 = params.m_a8 = 0.4f;
            params.m_c8 = 1;
            params.m_hasApRef = params.m_c9_9 = 0;
            sub_09cd0d0(layer, id, &params);
            sub_04724c0(mode, value);
        }
    }
    auto* data = sub_09fa7a0(sub_07dcc00(p));
    sub_03f4800(g_15d5d40, p);
    field<U32>(data, 0x78) = field<U32>(sub_0472b10(mode), 0x50);
}

// @func 0x00044fcc0
void sub_044fcc0(void* self)
{
    float size = slot<float>(player(self), 0x1a0);
    auto* p = player(self);
    auto* job = &field<Unk_CastJob>(self, 0x80);
    if (!sub_0937210(job)) {
        auto loc = sub_044cfb0(p)->GetLocatorWs();
        sub_0451c40(job, &loc, true, size);
    }
    bool hit = false;
    if (sub_0937210(job)) {
        auto filter = probeFilter();
        if (!field<U32>(g_15f5110, 0x110)) filter.field_08 = 0x200;
        sub_0923d00("", 0, "");
        auto* probes = &field<Unk_SimpleProbe>(self, 0x150);
        sub_09241b0(job, probes, &filter, 2);
        sub_0937230(job);
        hit = probes[0].m_fraction >= 0.f || probes[1].m_fraction >= 0.f;
    }
    field<bool>(self, 0x290) = hit;
    field<float>(self, 0x294) = sub_0451f50(slot<Unk_CastJob*>(control(p), 0x1b8));
    auto* other = slot<Unk_CastJob*>(control(p), 0x1c0);
    bool blocked = false;
    if (sub_0937210(other)) {
        sub_0923d00("", 0, "");
        auto& probe = field<Unk_SimpleProbe>(other, 0xd0);
        Unk_FeatureFilter filter;
        sub_06ed010(&filter);
        sub_09241b0(other, &probe, &filter, 1);
        blocked = probe.m_fraction >= 0.f;
    }
    field<bool>(self, 0x298) = blocked;
}

// @func 0x00044fe90
bool sub_044fe90(Unk_PlayerStateBase* state, Character* p)
{
    float size = slot<float>(p, 0x1a0);
    bool active = slot<bool>(control(p), 0x1e0);
    bool drop = !active;
    if (active && field<bool>(state, 0x290)) {
        auto pos = field<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos;
        auto loc = sub_044cfb0(p)->GetLocatorWs();
        drop = dot(_mm_sub_ps(loc.m_pos.m, pos.m), forward(loc.m_rot.m)) > size * 0.2f;
    }
    if (drop) {
        slot<void>(control(p), 0x178);
        auto* channel = &field<U8>(field<void*>(p, 0x1080), 0x128);
        slot<void>(channel, 0xb0, 0x8801f3e2u, true, 0, 0);
        releaseEdge(player(state), active);
        sub_054ca70(state);
        return false;
    }
    auto* owner = sub_044cfd0(p).sub_06ecd70();
    if (!owner) return true;
    auto edge = sub_044cfd0(p);
    bool same = slot<bool>(control(p), 0x88, &edge);
    if (auto* object = sub_044cfd0(player(state)).sub_06ecd70()) {
        auto reply = queryOwner(object, 0x2c7f15ba);
        auto now = [p]() { return field<I32>(field<void*>(p, 0xb0), 0x10) / 300.f; };
        auto& last = field<float>(state, 0x28);
        if (reply.m_type && U8(reply.m_value) && now() - last > 0.2) {
            sub_084b110(field<I32>(p, 0x27d4), 0x776d08dd, false, 1.f, -1.f);
            last = now();
        }
    }
    if (!same) {
        auto updated = sub_044cfd0(p);
        slot<void>(control(p), 0x90, &updated);
        queryOwner(owner, 0x8b55fbb0);
    }
    auto reply = queryOwner(owner, 0xa3375591);
    if (!reply.m_type || U8(reply.m_value)) return true;
    releaseEdge(player(state), true);
    sub_054ca70(state);
    return false;
}

// @func 0x000450470
bool sub_0450470(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    float size = slot<float>(p, 0x1a0);
    auto edge = sub_044cfd0(p);
    if (!sub_044c7a0(&edge) || sub_07be490(joy(p), 0) < 0.01f) return false;
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    auto direction = stickDirection(state, p);
    if (!(y(direction.m) < 0.f)) return false;
    auto id = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    auto& previous = field<U32>(state, 0x2b0);
    if (id != 0x2113723f && previous == id) return false;
    previous = id;
    auto wall = edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
    Unk_Vec4 start(_mm_add_ps(loc.m_pos.m, scale(wall.m, 0.4f * size)));
    float depth = sub_04a5ad0(sub_049e590(p), true);
    if (slot<bool>(g_156a488, 0x50)) depth += 0.25f;
    auto end = _mm_sub_ps(start.m, scale(edge.GetTopNormal().m, depth * size));
    Unk_ProbeResult result{};
    result.m_t = -1.f;
    float fraction = cast(start, _mm_sub_ps(end, start.m), 0.15f * size, makeFilter(0x1000fa, p), &result);
    if (!(fraction > 0 && y(result.m_normal.m) > 0.707f)) return false;
    auto* rec = static_cast<Unk_ProcessHandleRec*>(result.m_hRec);
    if (Unk_ProcessFromHandle(rec, result.m_hPid)) {
        auto* hit = Unk_ProcessFromHandle(rec, result.m_hPid);
        if (Unk_TypeRecordIsA(field<void*>(hit, 0x38), g_156feb0)) return false;
    }
    slot<void>(field<void*>(p, 0x10c8), 0x1b0, &edge, &result.m_point);
    auto* move = field<void*>(p, 0x10c8);
    if (slot<bool>(move, 0x88, &direction, sub_07be490(joy(p), 0))) {
        slot<void>(p, 0xa48);
        if (auto* owner = edge.sub_06ecd70()) queryOwner(owner, 0x380e50b8);
        sub_054ca70(state);
    }
    return true;
}

// @func 0x000450a00
bool sub_0450a00(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    float size = slot<float>(p, 0x1a0);
    auto edge = sub_044cfd0(p);
    if (!sub_044c7a0(&edge) || sub_07be490(joy(p), 0) < 0.01f) return false;
    auto* layer = sub_09fad80(sub_07dcc00(p));
    if (sub_09cd890(layer) == 0x4b4985be || sub_09cd890(layer) == 0x7220b882 ||
        sub_09cd890(layer) == 0x20e141b0) return false;
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    if (!(y(stickDirection(state, p).m) < 0.f)) return false;
    auto wall = edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
    Unk_Vec4 start(_mm_add_ps(loc.m_pos.m, scale(wall.m, 0.4f * size)));
    auto end = _mm_sub_ps(start.m, scale(edge.GetTopNormal().m, 2.3f * size));
    Unk_ProbeResult result{};
    result.m_t = -1.f;
    float fraction = cast(start, _mm_sub_ps(end, start.m), 0.15f * size, makeFilter(0x1000fa, p), &result);
    if (!(fraction < 0.f) || !sub_04520b0(state, &edge, p)) return false;
    releaseEdge(player(state), true);
    if (auto* owner = edge.sub_06ecd70()) queryOwner(owner, 0x380e50b8);
    SetVelocity(collision(p), _mm_blend_ps(field<Unk_Vec4>(p, 0x1e90).m, _mm_setzero_ps(), 5));
    return true;
}

// @func 0x000450e60
bool sub_0450e60(void* self, float* distance, float size)
{
    auto* p = player(self);
    auto edge = sub_044cfd0(p);
    auto pos = sub_044cfb0(p)->GetLocatorWs().m_pos;
    auto normal = edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
    Unk_Vec4 start(_mm_add_ps(pos.m, scale(normal.m, 0.52f * size)));
    auto end = _mm_sub_ps(start.m, scale(edge.GetTopNormal().m, 8.f * size));
    Unk_ProbeResult result{};
    result.m_t = -1.f;
    float fraction = cast(start, _mm_sub_ps(end, start.m), 0.15f * size, makeFilter(0x1000fa, p), &result);
    *distance = fraction * _mm_cvtss_f32(UnkV_Splat1(_mm_sub_ps(start.m, end)));
    return fraction >= 0.f && !(result.m_surface & 0x200000) &&
           _mm_cvtss_f32(UnkV_Splat1(result.m_normal.m)) >= 0.7f;
}

// @func 0x0004510a0
bool sub_04510a0(void* self)
{
    auto& timer = field<float>(self, 0x18);
    auto& active = field<bool>(self, 0x1c);
    timer -= GetProcessDeltaTime();
    auto pad = [self]() { return &field<Unk_PlayerJoypad>(field<Character*>(self, 8), 0x1cb0); };
    if (!(sub_07be490(pad(), 0) < 0.1)) return active = false;
    if (sub_07be3b0(pad()) > 0.5f && !active) timer = 1.f;
    else if (sub_07be3b0(pad()) < 0.6f) timer = -1.f;
    active = sub_07be3b0(pad()) > 0.5f || timer > 0;
    return active;
}

// @func 0x000451180
void sub_0451180(void* self, void* data, bool, bool* flagA, bool* flagB, bool* flagC, bool* flagD, Unk_Vec4* vec, U32* id)
{
    auto* p = player(self);
    *flagD = false;
    auto* pad = &field<Unk_PlayerJoypad>(p, 0x1cb0);
    auto stick = sub_07be450(pad, 0);
    Unk_Vec4 input(_mm_setr_ps(stick.x, stick.y, 0, stick.y));
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    auto direction = sub_044d070(&field<U8>(self, 0x40), p, &input, &loc);
    float magnitude = sub_07be490(pad, 0);
    if (g_15f5110[0x1d5]) {
        sub_044cfb0(p)->GetLocatorWs();
        slot<float>(player(self), 0x1a0);
    }
    slot<void>(field<void*>(p, 0x10c8), 0x138, data, &direction, flagA, flagC, flagD,
               flagB, vec, id, magnitude + magnitude);
}

// @func 0x0004512e0
bool sub_04512e0(void* self)
{
    auto* p = field<Character*>(self, 8);
    auto* layer = sub_09fad80(sub_07dcc00(p));
    if (!layer || !sub_09fbd50(layer)) return false;
    auto id = sub_09fbd50(layer)->sub_09e2b40();
    return sub_04b1720(p, id, sub_09fbd50(layer)->sub_09e2e50());
}

// @func 0x000451360
void sub_0451360(void* self, const Unk_Vec4* target, bool hasTarget, bool reset, bool special)
{
    auto* p = player(self);
    slot<void>(control(p), 0xf0);
    if (hasTarget) {
        sub_044cfb0(p)->GetLocatorWs();
        if (special) slot<void>(control(p), 0xd8);
        else if (reset) {
            slot<void>(control(p), 0xd0);
            slot<void>(control(p), 0xb8);
        } else {
            slot<void>(control(p), 0xc8);
            auto origin = sub_044cfb0(p)->GetLocatorWs().m_pos.m;
            auto normal = forward(sub_044cfb0(p)->GetLocatorWs().m_rot.m);
            auto delta = _mm_sub_ps(target->m, origin);
            Unk_Vec4 projected(_mm_add_ps(origin, _mm_sub_ps(delta, scale(normal, dot(delta, normal)))));
            slot<void>(control(p), 0xa8, &projected);
        }
    } else {
        auto* pad = &field<Unk_PlayerJoypad>(p, 0x1cb0);
        float input = sub_07be490(pad, 0);
        slot<void>(control(p), 0xe0);
        if (reset) slot<void>(control(p), 0xb8);
        else if (input > 0.3f) {
            auto dir = sub_07be3d0(pad, 0);
            auto& base = field<BoundFrame>(p, 0xd0);
            float x = dot(right(base.GetLocatorWs().m_rot.m), dir.m);
            float y = dot(UnkQ_Rotate(base.GetLocatorWs().m_rot.m, _mm_setr_ps(0, 1, 0, 0)), dir.m);
            slot<void>(control(p), 0xb0, x, y);
        } else slot<void>(control(p), 0xc0);
    }
    slot<void>(control(p), 0xf8);
}

// @func 0x0004516c0
bool sub_04516c0(void* self, Unk_ShimmyEdgeList* list)
{
    U32 id = field<U32>(g_15f5110, 0x188);
    if (!id) return false;
    auto* p = player(self);
    auto* target = sub_07a0730(g_1524a70.field_48, id);
    if (!target) return false;
    auto position = sub_0795d20(target).m_pos;
    auto cam = sub_04af780(field<I32>(p, 0x27d4), true);
    float tx, ty, x, y;
    if (!sub_0aad640(&cam, &tx, &ty, &position)) return false;
    auto pos = sub_044cfb0(p)->GetLocatorWs().m_pos;
    auto current = sub_04af780(field<I32>(p, 0x27d4), true);
    if (!sub_0aad640(&current, &x, &y, &pos)) return false;
    Unk_ShimmyEdgeResult result;
    auto delta = _mm_setr_ps(tx - x, ty - y, 0, ty - y);
    Unk_Vec4 dir(dot(delta, delta) > 1.e-30f ? unit(delta) : _mm_setr_ps(0, 0, 1, 0));
    auto loc = sub_044cfb0(p)->GetLocatorWs();
    auto edge = sub_044cfd0(p);
    if (!sub_04cdbf0(list, p, &loc, &edge, 0, &dir, &result, 0, nullptr, 0)) return false;
    return slot<bool>(control(p), 0x100, &result, 0);
}

// @func 0x000451990
void sub_0451990(void* self)
{
    auto* p = player(self);
    U32 id = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    bool special = false;
    switch (id) {
    case 0x546c6b2a: case 0x2ba30ccd: case 0x552ca2ee: case 0x67554315:
        special = true;
        break;
    case 0x3e442257: case 0x46740ba5: case 0x950faddd: case 0x95fc0030:
    case 0x9a158fa9: case 0x2ca48bb8: case 0x315e0023: case 0x14b63a05:
    case 0x1a07f21f: case 0x1edd6a43: case 0x64e03790: case 0x87098f83:
    case 0x923325e5: case 0x2113723f: case 0x287e13e4: case 0xbc4548f8:
    case 0xd378028a:
        break;
    default:
        return;
    }
    Unk_NearbySearchRequest req{};
    req.m_00 = field<U32>(p, 0x27d4);
    auto loc = field<BoundFrame>(p, 0xd0).GetLocatorWs();
    req.m_08 = &loc;
    req.m_28 = 1.f;
    auto* pad = &field<Unk_PlayerJoypad>(p, 0x1cb0);
    req.m_10 = sub_07be4e0(pad, 0x42f684d3, false);
    req.m_12 = sub_07be4e0(pad, 0xcace5954, false);
    req.m_11 = sub_07be4e0(pad, 0xf942d520, false);
    req.m_30 = special;
    sub_04e8b80(&req);
}

// @func 0x000451c40
void sub_0451c40(Unk_CastJob* job, const Locator* loc, bool async, float size)
{
    float y = g_15f5110[0x17b] ? size * 0.5f : float(-0.3 * size);
    auto from = _mm_setr_ps(0, y, -0.5f * size, y);
    auto to = _mm_setr_ps(0, float(-0.9 * size), float(-0.6 * size), float(-0.9 * size));
    auto start = _mm_add_ps(loc->m_pos.m, UnkQ_Rotate(loc->m_rot.m, from));
    auto end = _mm_add_ps(loc->m_pos.m, UnkQ_Rotate(loc->m_rot.m, to));
    if (sub_0937210(job)) sub_0937230(job);
    float width = float(size * (g_15dee08[0x32] ? 0.075 : 0.15));
    auto offset = scale(right(loc->m_rot.m), width);
    auto* probes = &field<Unk_SimpleProbe>(job, 0xd0);
    probes[0].m_start.m = _mm_add_ps(start, offset);
    probes[1].m_start.m = _mm_sub_ps(start, offset);
    probes[0].m_dir.m = probes[1].m_dir.m = _mm_sub_ps(end, start);
    probes[0].m_radius = probes[1].m_radius = 0.15f * size;
    sub_0923e20(job, probes, 2, 1, async ? 2 : 0, 7);
    sub_0923d00("", 0, "");
    auto filter = probeFilter();
    sub_0924100(job, probes, &filter, 2);
}

// @func 0x000451f50
float sub_0451f50(Unk_CastJob* job)
{
    if (!sub_0937210(job)) return -1.f;
    sub_0923d00("", 0, "");
    auto& probe = field<Unk_SimpleProbe>(job, 0xd0);
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, nullptr);
    sub_09241b0(job, &probe, &filter, 1);
    if (!(probe.m_fraction >= 0.f)) return -1.f;
    auto* p = Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(probe.m_result.m_hRec),
                                    probe.m_result.m_hPid);
    if (!p || !Unk_TypeRecordIsA(field<void*>(p, 0x38), &g_1645530)) return -1.f;
    return field<float>(job, 0xd4) - field<float>(job, 0x114);
}

// @func 0x0004520b0
bool sub_04520b0(void*, const Unk_FeatureEdgeRef* edge, Character* p)
{
    if (!sub_044c7a0(edge)) return false;
    auto midpoint = edge->sub_06eb560();
    Unk_FeatureSphere sphere;
    sphere.m_sphere = _mm_blend_ps(edge->sub_06eb560().m, _mm_set1_ps(1.9052559f), 8);
    sphere.field_10 = _mm_setzero_ps();
    ScopedTempAllocator temp("", 0, "");
    Unk_FeatureList<U8> list{0, 64, static_cast<U8*>(::operator new[](64 * 0x30))};
    Unk_Vec4 up(_mm_setr_ps(0, 1, 0, 0)), limit(_mm_set1_ps(0.707f));
    sub_06e4890(&sphere, &list.m_size, field<void*>(p, 0x1e08), &up, &limit, 1.f);
    for (U32 i = 0; i < list.m_size; ++i) {
        auto& other = field<Edge>(list.m_pData, 0x30 * i);
        if (!sub_044c7a0(&other)) continue;
        if (other.m_pSrcEdge == edge->m_pSrcEdge && other.m_handle.ToBody() == edge->m_handle.ToBody()) continue;
        if (_mm_cvtss_f32(UnkV_Splat1(other.sub_06eb560().m)) < _mm_cvtss_f32(UnkV_Splat1(midpoint.m)))
            return false;
    }
    return true;
}

// @func 0x000452290
float sub_0452290(void* self, const Unk_Vec4* target)
{
    auto pos = sub_044cfb0(player(self))->GetLocatorWs().m_pos;
    auto delta = _mm_sub_ps(target->m, pos.m);
    Unk_Vec4 dir(dot(delta, delta) > 1.e-30f ? unit(delta) : _mm_setr_ps(0, 1, 0, 0));
    auto projected = sub_0449850(&pos, &dir, field<I32>(player(self), 0x27d4));
    auto stick = sub_07be450(&field<Unk_PlayerJoypad>(player(self), 0x1cb0), 0);
    return dot(unit(_mm_setr_ps(-stick.x, -stick.y, 0, -stick.y)), projected.m);
}

// @func 0x000452520
void sub_0452520(MoveActionController* c)
{
    auto initEdge = [c](int off) {
        new (&field<Edge>(c, off)) Edge;
    };
    auto initFrame = [c](int off) { new (&field<BoundFrame>(c, off)) BoundFrame; };
    auto initHits = [c](int off, int count) {
        for (int i = 0; i < count; ++i) {
            U8* hit = &field<U8>(c, off + i * 0xa0);
            field<Unk_Vec4>(hit, 0).m = _mm_setzero_ps();
            field<U64>(hit, 0x20) = 0;
            field<float>(hit, 0x28) = -1.f;
            field<U32>(hit, 0x50) = 0;
            __builtin_memset(hit + 0x30, 0, 0x1c);
        }
    };
    new (c) MoveActionController;
    field<void**>(c, 0) = vt_14b5808 + 2;
    initEdge(0x128);
    initFrame(0x140);
    initFrame(0x1a0);
    field<void**>(c, 0) = vt_14b55d8 + 2;
    field<Unk_Vec4>(c, 0x230).m = _mm_setzero_ps();
    field<float>(c, 0x244) = 0;
    __builtin_memset(&field<U8>(c, 0x200), 0, 0x20);
    for (int i = 0; i < 5; ++i) initFrame(0x250 + i * 0x70);
    sub_04552d0(c);
    field<void*>(c, 0x490) = &field<U8>(c, 0x250);
    field<U32>(c, 0x498) = 5;
    initEdge(0x4a0);
    field<float>(c, 0x4c8) = 0;
    initFrame(0x4d0);
    sub_0936f00(&field<Unk_CastJob>(c, 0x550));
    sub_0935bc0(&field<Unk_CastJob>(c, 0x620));
    initHits(0x720, 6);
    initFrame(0xae0);
    for (int i = 0; i < 2; ++i) {
        int base = 0xb50 + i * 0xe0;
        initFrame(base);
        initFrame(base + 0x60);
        initEdge(base + 0xc0);
        field<bool>(c, base + 0xd8) = false;
    }
    sub_0936f00(&field<Unk_CastJob>(c, 0xd10));
    initHits(0xe10, 1);
    field<U8>(c, 0xe81) &= ~1;
    field<U32>(c, 0xe88) = field<U32>(c, 0xe90) = 0;
    sub_0936f00(&field<Unk_CastJob>(c, 0xea0));
    initHits(0xfa0, 6);
    initEdge(0x1330);
    sub_0936f00(&field<Unk_CastJob>(c, 0x1360));
    initHits(0x1460, 1);
    sub_0936f00(&field<Unk_CastJob>(c, 0x14d0));
    initHits(0x15d0, 1);
}

// @func 0x000452ad0
void sub_0452ad0(MoveActionController* c)
{
    field<void**>(c, 0) = vt_14b55d8 + 2;
    const int jobs[] = {0x14d0, 0x1360, 0xea0, 0xd10};
    for (int off : jobs) sub_0927c10(&field<Unk_CastJob>(c, off));
    // The last two jobs are one pair at +0x550, released last to first.
    U8* pair = &field<U8>(c, 0x550);
    sub_0927c10(&field<Unk_CastJob>(pair, 0xd0));
    sub_0927c10(&field<Unk_CastJob>(pair, 0));
    sub_04553e0(c);
}

// @func 0x000452b60
void sub_0452b60(MoveActionController* c)
{
    sub_0452ad0(c);
    sub_0c81050(c);
}

// @func 0x000452bf0
void sub_0452bf0(MoveActionController* c, Character* owner, PlayerMoveSequencer* sequencer)
{
    c->MoveActionController::vf_10(owner, sequencer);
    slot<void>(c, 0x200);
    field<U32>(c, 0x4c8) = 0;
    field<float>(c, 0x4c4) = 0;
    field<bool>(c, 0x4cc) = false;
    field<U32>(c, 0xb40) = 0;
    field<U32>(c, 0x244) = 0;
    field<bool>(c, 0xe80) = false;
}

// @func 0x000452c50
void sub_0452c50(MoveActionController* c, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    c->MoveActionController::vf_18(delta, lo, hi);
    auto& ptr = field<uintptr_t>(c, 0x490);
    if (ptr && ptr >= lo && ptr < hi) ptr += delta;
}

// @func 0x000452ca0
void sub_0452ca0(MoveActionController* c)
{
    field<bool>(c, 0x4cc) = true;
    field<float>(c, 0x4c4) = 0;
    field<float>(c, 0x4c8) = 0;
    field<float>(animData(c), 0x84) = field<float>(c, 0x4c4);
}

// Slots of 0x14b5a60 + 0x10 are 0x455520, 0x455530, 0x4423c0.
class Unk_14b5a70 : public Unk_CommonFinishCondition {
public:
    void vf_08(Character* p) override;
};
static_assert(sizeof(Unk_14b5a70)==0x10,"finish condition size");

// @func 0x000452cf0
void sub_0452cf0(MoveActionController* c, const Unk_FeatureEdgeRef* edge, const Locator* loc, bool alt)
{
    edge->sub_06ecd90(vertical(loc->m_rot.m), _mm_set1_ps(0.707f));
    auto sample = [c](U32 key) {
        auto id = sub_04d1c60(c->m_pOwner, key);
        auto* entry = sub_09f99e0(sub_07dcc00(c->m_pOwner), id);
        if (!entry) return 0.f;
        auto* data = field<void*>(entry, 0x28);
        return field<float>(data, 0x1c) * field<float>(data, 0x24);
    };
    field<float>(c, 0x4bc) = sample(0xaca9f5f7);
    field<float>(c, 0x4c0) = sample(0xd6f2fb5e);
    auto copy = *edge;
    auto target = *loc;
    slot<void>(c, 0x198, &copy, &target);
    field<bool>(c, 0x4b8) = alt;
    sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c);
    BoundFrame ref(*sub_044cfb0(c->m_pOwner));
    auto* coll = collision(c->m_pOwner);
    auto* body = edge->m_handle.ToBody();
    if (body && !sub_0a6c2d0(body)) body = nullptr;
    SetHangingOnObject(coll, body);
    c->CreateAction(1);
    bool immediate = field<bool>(c, 0x4cc);
    void* memory = ::operator new(0x48);
    void* update;
    if (immediate) {
        update = ::operator new(0x90);
        sub_0498530(update, 0x2113723f, 0, 0, &ref, 2);
    } else {
        update = ::operator new(0x80);
        field<void**>(update, 0) = vt_14b5a18 + 2;
        auto* frame = new (&field<BoundFrame>(update, 0x10)) BoundFrame;
        field<bool>(update, 0x70) = true;
        *frame = ref;
    }
    auto* move = ::operator new(0x10);
    field<void**>(move, 0) = vt_14b9008 + 2;
    field<bool>(move, 8) = false;
    auto* finish = immediate ? nullptr : new Unk_14b5a70;
    auto* action = new (memory) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    if (immediate) field<bool>(c, 0x4cc) = false;
    c->sub_07f4cd0(0, action);
    U32 id = field<bool>(c, 0x4b8) ? 0x96c3be89 : 0x2113723f;
    field<U32>(c, 0x544) = id;
    setBlock(c, 0x66be5a20, id);
    setBlock(c, 0x66be5a20, alt ? 0x96c3be89 : 0x2113723f);
    slot<void>(c, 0x140);
    slot<void>(c, 0x130);
    __builtin_memset(&field<U8>(c, 0x200), 0, 0x40);
    field<float>(c, 0x240) = 0;
    slot<void>(c, 0x200);
}

// @func 0x000453240
bool sub_0453240(const void*)
{
    return false;
}

// @func 0x000453250
bool sub_0453250(MoveActionController* c)
{
    auto* body = c->m_pOwner->sub_07cdf20();
    if (!body) return false;
    auto* dynamicBody = sub_0a6c290(body);
    if (!dynamicBody || sub_08e97a0(reinterpret_cast<Unk_RigidBodyData*>(dynamicBody)) != 3) return false;
    I32 value = 2, duration = 0;
    sub_0bca5c0(0xcd146ccf, &field<I32>(g_15f5110, 0x110), &value, 150, &duration, 1.f);
    return true;
}

// @func 0x0004532d0
bool sub_04532d0(const void*)
{
    return false;
}

// @func 0x0004532e0
bool sub_04532e0(MoveActionController* c)
{
    return field<float>(c, 0xe84) > 0.1f;
}

// @func 0x000453300
bool sub_0453300(MoveActionController* c)
{
    auto* a = c->sub_07f4f20(0, false);
    // Q14: Keep the positive return inside the short-circuit test.
    if (a && a->m_id == 3 && finishing(a))
        return true;
    return false;
}

// @func 0x000453330
void sub_0453330(MoveActionController* c)
{
    auto* data = animData(c);
    float dt = GetProcessDeltaTime();
    float t = dt * 10.f;
    float decay = 1.f / (1.f + t + t * (t * 0.48f) + t * (t * (t * 0.235f)));
    auto& value = field<float>(c, 0x4c4);
    auto& velocity = field<float>(c, 0x4c8);
    float step = dt * (velocity + value * 10.f);
    velocity = decay * (velocity - 10.f * step);
    value = (value + step) * decay;
    field<float>(data, 0x84) = value;
    float blend = __builtin_fminf(1.f, __builtin_fmaxf(value, 0.f));
    field<float>(data, 0x8c) = blend * field<float>(c, 0x4c0) + (1.f - blend) * field<float>(c, 0x4bc);
}

// @func 0x000453420
bool sub_0453420(MoveActionController* c)
{
    bool previous = field<bool>(c, 0x541);
    field<bool>(c, 0x541) = false;
    if (slot<bool>(field<void*>(c->m_pOwner, 0x1088), 0x318) ||
        slot<bool>(field<void*>(c->m_pOwner, 0x10d0), 0x80)) return false;
    field<bool>(c, 0x541) = true;
    if (!previous || !slot<bool>(c, 0x80)) return false;
    auto* layer = sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c);
    return !slot<U32>(layer, 0x18);
}

// @func 0x0004534d0
void sub_04534d0(MoveActionController* c)
{
    if (slot<bool>(c, 0x80)) return;
    c->sub_07f4e80(0, true);
    c->CreateAction(8);
    void* memory = ::operator new(0x48);
    auto* update = ::operator new(0x90);
    sub_0498530(update, 0xb3fbd718, 0.2f, 0.2f, nullptr, 2);
    auto* move = ::operator new(0x10);
    field<void**>(move, 0) = vt_14b9008 + 2;
    field<bool>(move, 8) = false;
    auto* a = new (memory) Unk_14b9260(move);
    a->m_pUpdate = update;
    a->ValidatePointers();
    c->sub_07f4cd0(0, a);
}

// @func 0x0004535d0
bool sub_04535d0(MoveActionController* c)
{
    auto* layer = sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c);
    return sub_09cd890(layer) == 0xb3fbd718;
}

// @func 0x000453600
bool sub_0453600(MoveActionController* c, const Unk_FeatureEdgeRef* edge)
{
    return edge->m_handle.ToBody() == field<Edge>(c, 0x4a0).m_handle.ToBody();
}

// @func 0x000453630
void sub_0453630(MoveActionController* c, const Unk_FeatureEdgeRef* edge)
{
    field<Edge>(c, 0x4a0).sub_06eba20(edge->m_handle.ToBody(), edge->m_pSrcEdge);
}

// @func 0x000453660
void sub_0453660(MoveActionController* c)
{
    field<Edge>(c, 0x4a0).sub_06eba20(nullptr, nullptr);
}

// @func 0x000453670
Locator sub_0453670(MoveActionController*, const Unk_FeatureEdgeRef* edge, Locator* loc)
{
    int mode = field<int>(g_15f5110, 0x110);
    auto q = mode == 1 ? edge->sub_06ebae0() :
             mode == 2 ? edge->GetGrabQuaternionSpiderMode() : edge->sub_06ec2c0();
    q.m = normQ(q.m);
    float dot = _mm_cvtss_f32(UnkV_Dot4(loc->m_rot.m, q.m));
    float angle = __builtin_fabsf(__builtin_acosf(__builtin_fminf(1.f, __builtin_fmaxf(-1.f, dot))));
    if (angle > 0.001f) {
        float remaining = __builtin_fmaxf(0.f, angle - GetProcessDeltaTime());
        float t = clamp01(1.f - remaining / angle);
        auto blended = sub_0cd19b0(loc->m_rot, q, _mm_set1_ps(t));
        loc->m_rot.m = normQ(blended.m);
    }
    return *loc;
}

// @func 0x000453870
void sub_0453870(MoveActionController* c, const Unk_Vec4* pos)
{
    auto rot = sub_044cfb0(c->m_pOwner)->GetLocatorWs().m_rot;
    auto base = sub_044cfb0(c->m_pOwner)->GetLocatorWs().m_pos;
    auto delta = _mm_sub_ps(pos->m, _mm_add_ps(base.m, _mm_setr_ps(0, -0.25f, 0, -0.25f)));
    auto local = UnkQ_InvRotate(rot.m, delta);
    local = scale(local, __builtin_fminf(1.f, 1.5f / length(local)));
    slot<void>(c, 0xb0, _mm_cvtss_f32(local), _mm_cvtss_f32(UnkV_Splat1(local)));
}

// @func 0x0004539e0
void sub_04539e0(MoveActionController* c, float x, float y)
{
    auto& flags = field<U8>(c, 0xe81);
    flags = (flags & ~0xc) | (x < 0.f ? 8 : 0);
    sub_09cd890(sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c));
    dampInput(c, _mm_setr_ps(x, y, 0, y), false);
    sub_04555c0(c);
}

// @func 0x000453bc0
void sub_0453bc0(MoveActionController* c)
{
    field<U8>(c, 0xe81) |= 4;
    dampInput(c, _mm_setzero_ps(), true);
    sub_04555c0(c);
}

// @func 0x000453d20
void sub_0453d20(MoveActionController* c)
{
    field<U8>(c, 0xe81) &= ~1;
    slot<void>(c, 0xb0, 0.f, 0.f);
}

// @func 0x000453d40
void sub_0453d40(MoveActionController* c)
{
    auto& flags = field<U8>(c, 0xe81);
    flags = (flags & ~6) | 2;
}

// @func 0x000453d60
void sub_0453d60(MoveActionController* c)
{
    field<U8>(c, 0xe81) |= 6;
}

// @func 0x000453d70
void sub_0453d70(MoveActionController* c)
{
    field<U8>(c, 0xe81) |= 0x12;
    sub_04555c0(c);
}

// @func 0x000453d80
void sub_0453d80(MoveActionController* c)
{
    if (slot<bool>(c, 0x80)) return;
    field<U8>(c, 0xe81) &= ~2;
    U32 id = field<U8>(c, 0x4b8) ? 0x96c3be89 : 0x2113723f;
    field<U32>(c, 0x544) = id;
    setBlock(c, 0x66be5a20, id);
}

// @func 0x000453e70
U32 sub_0453e70(MoveActionController* c)
{
    return field<U32>(c, 0x544);
}

// @func 0x000453e80
void sub_0453e80(MoveActionController* c)
{
    auto& flags = field<U8>(c, 0xe81);
    flags = (flags & ~0x11) | 1;
}

// @func 0x000453ea0
void sub_0453ea0(MoveActionController* c)
{
    field<U8>(c, 0xe81) &= ~1;
}

// @func 0x000453eb0
bool sub_0453eb0(MoveActionController* c, const void* climb, bool flag)
{
    setBlock(c, 0x0a7f267b, 0);
    bool start = slot<bool>(c, 0x108);
    if (!start) {
        auto* a = c->sub_07f4f20(0, false);
        start = a && a->m_id == 9 && !finishing(a) && slot<bool>(a, 0x60, c->m_pOwner, climb);
    }
    auto* layer = sub_09fad80(sub_07dcc00(c->m_pOwner));
    if (!sub_09cd010(layer, field<U32>(field<void*>(climb, 0), 0x54))) return false;
    sub_09ce110(sub_09fad80(sub_07dcc00(c->m_pOwner)), 2);
    if (start) {
        c->sub_07f4e80(0, true);
        c->CreateAction(9);
        auto edge = sub_044cfd0(c->m_pOwner);
        auto* action = sub_05719b0(field<U32>(c->m_pOwner, 0x27d4), &edge, climb, !flag);
        c->sub_07f4cd0(0, action);
        c->CreateAction(10);
        void* memory = ::operator new(0x48);
        auto* update = ::operator new(0x80);
        field<void**>(update, 0) = vt_14b5a18 + 2;
        new (&field<BoundFrame>(update, 0x10)) BoundFrame;
        field<bool>(update, 0x70) = false;
        auto* move = ::operator new(0x10);
        field<void**>(move, 0) = vt_14b9008 + 2;
        field<bool>(move, 8) = false;
        auto* follow = new (memory) Unk_14b9260(move);
        follow->m_pUpdate = update;
        follow->ValidatePointers();
        c->sub_07f4cd0(0, follow);
    }
    field<U32>(c, 0x544) = 0x2113723f;
    setBlock(c, 0x66be5a20, 0x2113723f);
    return start;
}

// @func 0x0004541a0
bool sub_04541a0(MoveActionController* c)
{
    auto* a = c->sub_07f4f20(0, false);
    return !a || (a->m_id != 9 && a->m_id != 10) || finishing(a);
}

// @func 0x0004541f0
bool sub_04541f0(MoveActionController* c)
{
    auto* a = c->sub_07f4f20(0, false);
    return a && a->m_id == 9 && !finishing(a) && !slot<bool>(a, 0x70);
}

// @func 0x000454240
void sub_0454240(MoveActionController* c)
{
    if (slot<bool>(c, 0x108)) return;
    auto* a = c->sub_07f4f20(0, false);
    if (a && a->m_id == 9) slot<void>(a, 0x68, c->m_pOwner);
}

// @func 0x000454290
bool sub_0454290(MoveActionController* c)
{
    return slot<bool>(c, 0x108) || slot<bool>(c->sub_07f4f20(0, false), 0x80);
}

// @func 0x0004542d0
void sub_04542d0(MoveActionController* c, const void* params)
{
    slot<void>(c, 0x130);
    sub_048ed10(c->sub_07f4d20(3, 7, false), params);
}

// @func 0x000454310
void sub_0454310(MoveActionController* c)
{
    auto* data = sub_04a0f70(c->m_pOwner);
    if (field<U32>(data, 0) || field<float>(data, 4) > instance(c->m_pOwner)->sub_09e2e50()) {
        slot<void>(c, 0x138);
        return;
    }
    ensureAction7(c);
    setBlock(c, 0xe11b9cc8, 0x3f800000);
}

// @func 0x000454440
void sub_0454440(MoveActionController* c)
{
    setBlock(c, 0xe11b9cc8, 0);
}

// @func 0x0004544c0
void sub_04544c0(MoveActionController* c)
{
    auto* data = sub_04a0f70(c->m_pOwner);
    float threshold = field<float>(data, 8);
    auto phase = [c]() { return instance(c->m_pOwner)->sub_09e2e50(); };
    bool late;
    if (threshold >= 0.f) {
        if (threshold > phase()) return slot<void>(c, 0x148);
        late = !(field<float>(data, 4) > phase());
    } else {
        if (field<float>(data, 4) > phase()) return slot<void>(c, 0x148);
        late = true;
    }
    if (sub_09cd890(sub_09fa100(sub_07dcc00(c->m_pOwner), 0x7339d08c)) == 0x2bccf533)
        return slot<void>(c, 0x148);
    ensureAction7(c);
    setBlock(c, 0xbb835e5b, 0x3f800000);
    setBlock(c, 0x838bff5d, 0x3f800000);
    setBlock(c, 0xd19f7bec, 0x3f800000);
    if (!late) setBlock(c, 0xe11b9cc8, 0);
}

// @func 0x0004547f0
void sub_04547f0(MoveActionController* c)
{
    setBlock(c, 0xbb835e5b, 0);
}

// @func 0x000454870
void sub_0454870(MoveActionController* c)
{
    bool alt = slot<U32>(field<void*>(c->m_pOwner, 0x1088), 0x2a0) != 0;
    setBlock(c, alt ? 0xd19f7bec : 0x838bff5d, 0);
}

// @func 0x000454920
void sub_0454920(MoveActionController* c, const Unk_FeatureEdgeRef* edge, BoundFrame* frame)
{
    auto* anim = instance(c->m_pOwner);
    auto* data = sub_04a0f70(c->m_pOwner);
    auto crossed = [anim](const float& threshold) {
        return sub_09e2e70(anim) < threshold && anim->sub_09e2e50() >= threshold;
    };
    bool first = crossed(field<float>(data, 8));
    bool second = crossed(field<float>(data, 4));
    if (!first && !second) return;
    auto copy = *edge;
    auto loc = frame->GetLocatorWs();
    slot<void>(c, 0x198, &copy, &loc);
    if (first) slot<void>(c, 0x140);
    else {
        slot<void>(c, 0x130);
        slot<void>(c, 0x148);
    }
}

// @func 0x000454a40
void sub_0454a40(MoveActionController* c)
{
    if (auto* action = c->sub_07f4d20(3, 7, false)) {
        field<U32>(action, 0x254) = 0;
        field<U32>(action, 0x250) = 0;
        field<Unk_Vec4>(action, 0x240).m = _mm_setzero_ps();
        action->m_flags |= 1;
    }
    if (auto* action = c->sub_07f4d20(3, 15, false)) {
        field<bool>(action, 0x178) = true;
        field<U32>(action, 0xe8) = 0;
        action->m_flags |= 1;
    }
}

// @func 0x000454ac0
void sub_0454ac0(MoveActionController* c)
{
    if (c->sub_07f4d20(3, 15, false)) return;
    c->CreateAction(15);
    auto* a = static_cast<Unk_MoveAction*>(::operator new(0x180));
    sub_048a970(a, c->m_pOwner);
    field<void**>(a, 0) = vt_14b8880 + 2;
    field<U32>(a, 0xe8) = 0;
    field<bool>(a, 0x178) = false;
    c->sub_07f4cd0(3, a);
}

// @func 0x000454b50
void sub_0454b50(MoveActionController* c)
{
    if (auto* a = c->sub_07f4d20(3, 15, false)) field<bool>(a, 0x178) = true;
}

// @func 0x000454b80
void sub_0454b80(MoveActionController* c)
{
    c->sub_07f4e80(0, true);
    c->CreateAction(13);
    sub_09e5450(sub_09fad80(sub_07dcc00(c->m_pOwner)));
    FullyDettachFromHangingObject(&field<Unk_NdPlayerCollision>(c->m_pOwner, 0x1e30));
    void* memory = ::operator new(0x48);
    auto* update = ::operator new(0x90);
    sub_0498530(update, 0xa8dd61b6, 0.2f, 0.2f, nullptr, 2);
    auto* move = ::operator new(0x10);
    field<void**>(move, 0) = vt_14b9008 + 2;
    field<bool>(move, 8) = true;
    void* finish = ::operator new(0x18);
    sub_0498630(finish, 0x80d3cabd);
    auto* a = new (memory) Unk_14b9260(move);
    a->m_pFinishCondition = finish;
    a->m_pUpdate = update;
    a->ValidatePointers();
    c->sub_07f4cd0(0, a);
    sub_049dc80(c->m_pOwner)->sub_07f4680(0xf9cb1aa1);
    sub_04a0d50(c->m_pOwner, sub_0c6f700() < 0.5f);
}

// @func 0x000454cf0
void sub_0454cf0(MoveActionController* c)
{
    field<float>(c, 0x4c4) = 1.f;
    field<float>(c, 0x4c8) = 0.f;
}

// @func 0x000454d00
void sub_0454d00(MoveActionController* c)
{
    auto* job = &field<Unk_CastJob>(c, 0xd10);
    auto& start = field<Unk_Vec4>(c, 0xde0);
    auto& dir = field<Unk_Vec4>(c, 0xdf0);
    float last = -1.f;
    if (sub_0937210(job)) {
        field<ICollCastJob>(job, 0).sub_0927f80();
        sub_0923d00("", 0, "");
        last = sub_0924400(job, dir, nullptr);
    }
    auto rot = field<BoundFrame>(c->m_pOwner, 0xd0).GetLocatorWs().m_rot;
    auto pos = field<BoundFrame>(c->m_pOwner, 0xd0).GetLocatorWs().m_pos;
    auto x = UnkV_Splat0(rot.m), y = UnkV_Splat1(rot.m), z = UnkV_Splat2(rot.m), w = UnkV_Splat3(rot.m);
    auto axis = _mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y, _mm_setzero_ps()-(x*x+y*y)), y*z-w*x);
    auto front = axis+axis+_mm_setr_ps(0, 0, 1, 0);
    start.m = _mm_sub_ps(_mm_add_ps(pos.m, _mm_setr_ps(0, 1, 0, 1)), scale(front, 0.2f));
    dir.m = _mm_setr_ps(0, 1.5f, 0, 1.5f);
    field<float>(c, 0xe00) = 0.1f;
    sub_0936fc0(job, 1, 1, 0, 7, nullptr, 0);
    sub_0923d00("", 0, "");
    U64 filter[5] = {0x10001a};
    sub_0924380(job, &start, &dir, filter, field<float>(c, 0xe00));
    field<bool>(c, 0xe80) = last > 0.f && last < 1.f;
}

// @func 0x000454f00
bool sub_0454f00(MoveActionController* c)
{
    return field<bool>(c, 0xe80);
}

// @func 0x000454f10
void sub_0454f10(MoveActionController* c, const Unk_FeatureEdgeRef* edge, const Locator* loc)
{
    field<Edge>(c, 0x128).sub_06eba20(edge->m_handle.ToBody(), edge->m_pSrcEdge);
    auto* body = edge->m_handle.ToBody();
    if (body && !sub_0a6c2d0(body)) body = nullptr;
    auto& frame = field<BoundFrame>(c, 0x140);
    frame = BoundFrame(*loc, Unk_Binding(body));
    field<BoundFrame>(c, 0x1a0) = frame;
}

// @func 0x000454fd0
void sub_0454fd0(MoveActionController* c, const BoundFrame& frame)
{
    field<BoundFrame>(c, 0x1a0) = frame;
}

// @func 0x000454fe0
void* sub_0454fe0(MoveActionController* c)
{
    return &field<U8>(c, 0x550);
}

// @func 0x000454ff0
void* sub_0454ff0(MoveActionController* c)
{
    return &field<U8>(c, 0xea0);
}

// @func 0x000455000
void* sub_0455000(MoveActionController* c)
{
    return &field<U8>(c, 0x1360);
}

// @func 0x000455010
void* sub_0455010(MoveActionController* c)
{
    return &field<U8>(c, 0x14d0);
}

// @func 0x000455020
U32 sub_0455020(MoveActionController* c)
{
    return field<U32>(c, 0xb40);
}

// @func 0x000455030
void sub_0455030(MoveActionController* c, U32 value)
{
    field<U32>(c, 0xb40) = value;
}

// @func 0x000455040
void* sub_0455040(MoveActionController* c, U32 index)
{
    return (U8*)c + 0xb50 + size_t(index) * 0xe0;
}

// @func 0x000455060
bool sub_0455060(MoveActionController* c)
{
    float minDot = motionKind3(c) ? 0.1f : 0.707f;
    auto edge = slot<Edge>(c, 0x218);
    auto& held = field<Edge>(c, 0x128);
    auto up = field<U32>(g_15f5110, 0x110) && held.sub_06ecf50() ?
              held.GetTopNormal() : Unk_Vec4(_mm_setr_ps(0, 1, 0, 0));
    return edge.sub_06ecd90(up, _mm_set1_ps(minDot)) || sub_0496240(c->m_pOwner);
}

// @func 0x0004551e0
void sub_04551e0(MoveActionController* c, U32 id, bool flag, const BoundFrame& frame)
{
    BoundFrame copy;
    copy = frame;
    auto& head = field<int>(c, 0x480);
    auto& tail = field<int>(c, 0x484);
    auto& count = field<int>(c, 0x488);
    int capacity = field<int>(c, 0x498);
    if (count == capacity) {
        if (++head >= count) head -= count;
        --count;
    }
    int index = tail;
    if (++tail == capacity) tail = 0;
    ++count;
    auto* entry = field<U8*>(c, 0x490) + index * 0x70;
    new (entry) BoundFrame(copy);
    field<bool>(entry, 0x64) = flag;
    field<U32>(entry, 0x60) = id;
}

// @func 0x0004552c0
void* sub_04552c0(MoveActionController* c)
{
    return &field<U8>(c, 0x250);
}

// @func 0x0004552d0
void sub_04552d0(MoveActionController* c)
{
    field<U32>(c, 0x488) = 0;
    field<U64>(c, 0x480) = 0;
}

// @func 0x0004552f0
void sub_04552f0(MoveActionController* c)
{
    auto sample = [c](U32 key) {
        auto id = sub_04d1c60(c->m_pOwner, key);
        auto* entry = sub_09f99e0(sub_07dcc00(c->m_pOwner), id);
        if (!entry) return 0.f;
        auto* data = field<void*>(entry, 0x28);
        return field<float>(data, 0x1c) * field<float>(data, 0x24);
    };
    field<float>(c, 0x4bc) = sample(0x5b3f9c1b);
    field<float>(c, 0x4c0) = sample(0x59c337ff);
}

// @func 0x0004553a0
BoundFrame* sub_04553a0(MoveActionController* c)
{
    return &field<BoundFrame>(c, 0x140);
}

// @func 0x0004553b0
BoundFrame* sub_04553b0(MoveActionController* c)
{
    return &field<BoundFrame>(c, 0x1a0);
}

// @func 0x0004553c0
Unk_FeatureEdgeRef sub_04553c0(MoveActionController* c)
{
    return field<Edge>(c, 0x128);
}

// @func 0x0004553e0
void sub_04553e0(MoveActionController* c)
{
    field<void**>(c, 0) = vt_014e3a80 + 2;
    sub_0c7ea10(&field<Unk_Allocator>(c, 0x10));
}

// @func 0x000455400
void sub_0455400(MoveActionController* c)
{
    sub_04553e0(c);
    sub_0c81050(c);
}

// @func 0x000455440
void sub_0455440(void* self, Character* p)
{
    auto* layer = sub_09fad80(sub_07dcc00(p));
    U32 id = sub_09cd890(layer);
    if (id == slot<U32>(control(p), 0xe8)) return;
    U32 target = slot<U32>(control(p), 0xe8);
    BoundFrame* ref = nullptr;
    if (field<bool>(self, 0x70)) ref = &field<BoundFrame>(self, 0x10);
    sub_09cd8e0(layer, target, ref, -1.f);
}

// @func 0x000455530
void Unk_14b5a70::vf_08(Character* p)
{
    auto& state = m_state;
    if (state) return;
    U32 id = sub_09cd890(sub_09fad80(sub_07dcc00(p)));
    if (id == 0x96c3be89 || sub_04497f0(id)) state = 1;
}

// @func 0x0004555c0
void sub_04555c0(MoveActionController* c)
{
    auto* data = animData(c);
    auto clamp = [](float x) { return __builtin_fminf(1.f, __builtin_fmaxf(-1.f, x)); };
    float x = clamp(field<float>(c, 0x220));
    float y = clamp(field<float>(c, 0x224));
    field<float>(data, 0xa8) = 1.f;
    field<float>(data, 0x98) = __builtin_fminf(1.f, 2.f * __builtin_fabsf(x));
    field<float>(data, 0x9c) = float(0.5 - x * 0.5);
    field<float>(data, 0x94) = float(0.5 - clamp(field<float>(c, 0x240)) * 0.5);
    field<float>(data, 0xa0) = y < 0.f ? 0.f : y;
    field<float>(data, 0xa4) = y < 0.f ? -y : 0.f;
}

// @func 0x0004556c0
void sub_04556c0()
{
    g_15df388 = 0;
    sub_001b9a0(&g_15df390, "Player", "Edge", sub_044c6a0, StringToStringId("Edge", true), 6);
    sub_001b9a0(&g_15df3b0, "Player", "Edge", sub_044c6a0, StringToStringId("Edge", true), 0);
}

// Additional reconstruction by player8.
#include "unk/player-tu0461-more.h"
#include "unk/game-net.h"
#include <float.h>

// Inherited inline virtuals emitted by Unk_14b9198 and Unk_14b5a70.
// @func 0x0004554d0 sym=_ZN16Unk_CommonUpdate5vf_10EP9Character
// @func 0x0004554e0 sym=_ZN16Unk_CommonUpdate5vf_18EP9Character
// @func 0x0004554f0 sym=_ZN16Unk_CommonUpdate5vf_20EP9Character
// @func 0x000455500 sym=_ZN16Unk_CommonUpdate5vf_28EP9Character
// @func 0x000455510 sym=_ZN16Unk_CommonUpdate5vf_30Elmm
// @func 0x000455520 sym=_ZN25Unk_CommonFinishCondition5vf_00EP9Character

// @func 0x00044d480
void sub_044d480(Unk_PlayerStateBase* state, Unk_Event* event)
{
    auto* p = player(state);
    switch (event->m_message) {
    case 0x4825a9f1: {
        auto* obj = sub_07dbfd0(Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid));
        if (!obj || field<U32>(obj,0x30) == 0x310f465e) return;
        auto* ctrl = interaction(obj);
        RECON_ASSERT(ctrl,"pInteractCtrl",PLAYER_FILE,"EventHandler",0x829);
        sub_07ad600(ctrl,obj,p,false);
        auto* held = slot<void*>(p,0x718);
        if (held && sub_06c1510(held)) slot<void>(field<void*>(p,0x1088),0x270);
        return;
    }
    case 0x0539335e: {
        auto* attack = sub_003dd90(event);
        if (field<I32>(attack,0xa4) == 2 && field<I32>(attack,0x8f4) == 5) {
            Unk_Vec4 velocity = field<Unk_Vec4>(p,0x1e90);
            SetVelocity(&field<Unk_NdPlayerCollision>(p,0x1e30),velocity);
            control(p)->sub_07f4e80(0,true);
            slot<void>(p,0xa60);
        }
        break;
    }
    case 0x73e1bf87:
        event->m_response = {0,0,1};
        return;
    }
    state->Unk_PlayerStateBase::OnEvent(event);
}

// @func 0x00044d6a0
void sub_044d6a0(Unk_PlayerStateBase* state)
{
    auto* p = player(state);
    field<I32>(state,0x30) = 0;
    field<U64>(state,0x2a0) = 0;
    field<U32>(state,0x2a8) = 0;
    sub_044fb50(state);
    field<I32>(state,0x70) = 0;
    auto* held = slot<void*>(p,0x720);
    slot<void>(field<void*>(p,0x1088), held && sub_06c1510(held) ? 0x270 : 0x278);
    if (slot<bool>(control(p),0x108)) {
        auto* c = control(p);
        auto edge = field<Edge>(p,0x24f0);
        auto loc = field<BoundFrame>(p,0x2490).GetLocatorWs();
        bool flag = slot<bool>(field<void*>(p,0x1138),0xc8,FLT_MAX);
        slot<void>(c,0x38,&edge,&loc,flag);
        bool active = sub_0a7f1b0(p,0x5ec9a3e7) && slot<bool>(field<void*>(p,0x10c8),0x160);
        if (sub_0a7f1b0(p,0x6a3a8c4c) || active || sub_0a7f1b0(p,0x951b93ff)) {
            auto current = field<Edge>(p,0x24f0);
            if (auto* owner = current.sub_06ecd70()) queryOwner(owner,0xbe35e8b5);
        }
    }
    slot<void>(control(p),0x98);
    field<I32>(state,0x2c) = sub_0a74fc0()->m_frame;
    field<float>(state,0x18) = -1.f;
    field<bool>(state,0x1c) = false;
    slot<void>(field<void*>(p,0x10b0),0x98,.2f);
    field<I32>(g_15f5110,0x48) = sub_0a74fc0()->m_frame;
    field<U32>(state,0x20) = 0;
    field<bool>(state,0x24) = false;
    field<float>(state,0x28) = -1.f;
    field<bool>(state,0x290) = false;
    field<float>(state,0x294) = -1.f;
    field<bool>(state,0x298) = false;
    field<I32>(state,0x2b0) = 0;
}

// @func 0x000455430
void Unk_14b9198::vf_00(Character*)
{

}
