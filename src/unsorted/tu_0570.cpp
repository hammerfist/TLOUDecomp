// TU 570, 0x593b70..0x5963d1, 69 functions. No source path string.
// Between player-jump-edge-filter.cpp and player-ladder-jumps-new.cpp.
// Five landing descriptors [N] and the probes used by three of them.
#include "unk/player-landing.h"
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include <string.h>

namespace {
using Ctrl = Unk_JumpController;
using Probe = Unk_LandingProbe;
using Vec = Unk_Vec4;
using Input = Unk_JumpProbe564;
template<class R, class... A> inline R dispatch(void* p, size_t slot, A... args)
{
    return ((R (*)(void*, A...))(*(void***)p)[slot / 8])(p, args...);
}
template<class T> inline T& at(void* p, size_t off)
{
    return *(T*)((uint8_t*)p + off);
}
inline float distance570(__m128 delta)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
}
// Q14: the same distance with the swapped-pair sum (vaddps operand order) [V 0x594631].
inline float distance570P(__m128 delta)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(delta, delta)));
}
// Q14: the second blend time is passed as a pair and picked where it is used [V 0x5940ac..0x5940cf].
inline void appendLanding(Ctrl* c, uint32_t id, const BoundFrame& frame, float in, bool pick, float out, float other)
{
    c->CreateAction(1);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(id, &frame, in, pick ? out : other, 0.0f, false, false);
    auto* action = new (mem) Unk_14b9260(new Unk_14b9008);
    action->m_pUpdate = update;
    action->ValidatePointers();
    c->sub_07f4cd0(0, action);
}
}

// @func 0x00593b70
bool sub_0593b70() { return false; }

// @func 0x00593b80
bool sub_0593b80(Character* player)
{
    auto* overlays = at<Unk_AnimOverlays*>(sub_07dcc00(player), 0x48);
    return overlays->sub_09ee180(sub_04b0050("ledge-grab"), false);
}

// @func 0x00593d70
void* sub_0593d70() { return new Unk_Landing(vt_014c1b78 + 2, 2, "GroundLanding"); }
// @func 0x00593db0
void sub_0593db0(Unk_Landing*) {}
// @func 0x00593dc0
void sub_0593dc0(Unk_Landing* p) { sub_0c81050(p); }

// @func 0x00593dd0
bool sub_0593dd0(Unk_Landing*, Ctrl* c, Input*)
{
    auto* owner = c->m_pOwner;
    // Q14: both tests are evaluated (no short circuit; the mask test has no side effects), as the
    // original keeps the splat across the call and ANDs the two results.
    Vec value(_mm_set1_ps(at<float>(owner, 0x1e94)));
    return sub_07f9950(&at<Unk_NdPlayerCollision>(owner, 0x1e30)) & (_mm_movemask_ps(value.m) != 0);
}

// @func 0x00593e10
bool sub_0593e10(Unk_Landing*) { return true; }

// @func 0x00593e20
void sub_0593e20(Unk_Landing*, Ctrl* c, float stick)
{
    auto* p = c->m_pOwner;
    void* target = at<void*>(p, 0x10d8);
    auto fn = (void (*)(void*, const Vec*, float))(*(void***)target)[8];
    Vec dir = sub_07be3d0(&at<Unk_PlayerJoypad>(p, 0x1cb0), 0);
    fn(target, &dir, stick);
}

// @func 0x00593e80
bool sub_0593e80(Unk_Landing*) { return true; }
// @func 0x00593e90
int32_t sub_0593e90(Unk_Landing*) { return 0; }
// @func 0x00593ea0
void sub_0593ea0(Unk_Landing*, Unk_FeatureEdgeRef&, Locator&) {}
// @func 0x00593eb0
bool sub_0593eb0(Unk_Landing*) { return false; }
// @func 0x00593ec0
bool sub_0593ec0(Unk_Landing*) { return true; }
// @func 0x00593ed0
bool sub_0593ed0(Unk_Landing*) { return false; }
// @func 0x00593ee0
bool sub_0593ee0(Unk_Landing*) { return false; }
// @func 0x00593ef0
void sub_0593ef0(Unk_Landing*, intptr_t, uintptr_t, uintptr_t) {}
// @func 0x00593f00
bool sub_0593f00(Unk_Landing*) { return false; }

// @func 0x00593f10
void* sub_0593f10() { return new Unk_LandingEdge(vt_014c1bf0 + 2, 3, "KneeLanding", vt_014c1c68 + 2); }
// @func 0x00593fa0
void sub_0593fa0(Unk_LandingEdge*) {}
// @func 0x00593fb0
void sub_0593fb0(Unk_LandingEdge* p) { sub_0c81050(p); }

// @func 0x00593fc0
bool sub_0593fc0(Unk_LandingEdge* p, Ctrl* c, Input* input)
{
    dispatch<void>(&p->test, 0x38, c, input);
    return dispatch<Unk_FeatureEdgeRef*>(&p->test, 0x40) != NULL;
}

// @func 0x00593ff0
void sub_0593ff0(Unk_LandingEdge* p, Ctrl* c, float)
{
    c->sub_07f4e80(0, true);
    BoundFrame frame = dispatch<BoundFrame>(&p->test, 0x48);
    dispatch<void>(c->m_pOwner, 0x1b0, &frame);
    bool same = sub_09cd890(sub_09fad80(sub_07dcc00(c->m_pOwner))) == 0x672d6ea1;
    if (!same) {
        auto* owner = c->m_pOwner;
        sub_04a0d50(owner, !sub_04a0d30(owner));
    }
    appendLanding(c, 0x89feb41e, frame, 0.2f, same, 0.2f, 0.4f);
}

// @func 0x00594160
bool sub_0594160(Unk_LandingEdge*) { return false; }
// @func 0x00594170
bool sub_0594170(Unk_LandingEdge*) { return false; }

// @func 0x00594570
Locator sub_0594570(Probe*, Ctrl* c, const Locator* ap)
{
    Locator result;
    sub_09dcc40(sub_07dcc00(c->m_pOwner), 0x4bbbee0b, ap, &result, false);
    return result;
}

// @func 0x005945b0
bool sub_05945b0(Probe*, Ctrl* c, const Vec& start, const Vec& end, const Vec& dir)
{
    float scale = c->m_pOwner->vf_1a0();
    __m128 d = _mm_mul_ps(dir.m, _mm_set1_ps(0.35f));
    __m128 center = _mm_add_ps(_mm_mul_ps(_mm_add_ps(d, d), _mm_set1_ps(scale)), start.m);
    float y = -0.525f * scale;
    center = _mm_add_ps(_mm_setr_ps(0, y, 0, y), center);
    return !(distance570P(_mm_sub_ps(end.m, center)) > scale * 0.35f);
}

// @func 0x00594cf0
// The value is splatted (vbroadcastss) and compared as a vector lane: a vector-scalar compare.
bool sub_0594cf0(Probe*, Ctrl* c)
{
    return !_mm_ucomigt_ss(_mm_set1_ps(at<float>(c->m_pOwner, 0x1e94)), _mm_setzero_ps());
}
// @func 0x00594d10
bool sub_0594d10(Probe*) { return true; }

// @func 0x00594d20
void sub_0594d20(Probe* probe, Ctrl* c, Input* input)
{
    struct Entries { uint32_t count; uint8_t* items; };
    auto list = [input]() { return *(Entries**)input->input; };
    probe->valid = false;
    float best = 100000.0f;
    Unk_FeatureEdgeRef* selected = NULL;
    for (uint64_t i = 0; i < list()->count; ++i) {
        BoundFrame frame;
        Unk_FeatureEdgeRef scratch(NULL, NULL);
        Vec origin = input->origin;
        Vec pos = input->position;
        auto* edge = (Unk_FeatureEdgeRef*)(list()->items + i * 0x30);
        float score = dispatch<float>(probe, 0x20, c, edge, &origin, &pos, &frame);
        if (score < best) {
            best = score;
            selected = (Unk_FeatureEdgeRef*)(list()->items + i * 0x30);
            probe->frame = frame;
        }
    }
    if (selected) {
        probe->edge.sub_06eba20(selected->m_handle.ToBody(), selected->m_pSrcEdge);
        probe->normal = at<Vec>(selected, 0x20);
        probe->frame.SetLocatorWs(sub_0495670(probe->frame.GetLocatorWs(), &probe->edge));
        probe->valid = true;
    }
}

// @func 0x00594ef0
Unk_FeatureEdgeRef* sub_0594ef0(Probe* p)
{
    if (!p->valid) return NULL;
    return &p->edge;
}
// @func 0x00594f10
BoundFrame sub_0594f10(Probe* p) { return p->frame; }

// @func 0x00595120
void* sub_0595120() { return new Unk_LandingEdge(vt_014c1d28 + 2, 4, "WaistLanding", vt_014c1da0 + 2); }
// @func 0x005951b0
void sub_05951b0(Unk_LandingEdge*) {}
// @func 0x005951c0
void sub_05951c0(Unk_LandingEdge* p) { sub_0c81050(p); }
// @func 0x005951d0
bool sub_05951d0(Unk_LandingEdge* p, Ctrl* c, Input* input)
{
    dispatch<void>(&p->test, 0x38, c, input);
    return dispatch<Unk_FeatureEdgeRef*>(&p->test, 0x40) != NULL;
}

// @func 0x00595200
void sub_0595200(Unk_LandingEdge* p, Ctrl* c, float)
{
    c->sub_07f4e80(0, true);
    BoundFrame frame = dispatch<BoundFrame>(&p->test, 0x48);
    dispatch<void>(c->m_pOwner, 0x1b0, &frame);
    appendLanding(c, 0xce4d7c57, frame, 0.2f, true, 0.2f, 0.2f);
}

// @func 0x00595320
bool sub_0595320(Unk_LandingEdge*) { return false; }

// @func 0x005955b0
Locator sub_05955b0(Probe*, Ctrl* c, const Locator* ap)
{
    Locator result;
    sub_09dcc40(sub_07dcc00(c->m_pOwner), 0xe41d5764, ap, &result, false);
    return result;
}

// @func 0x005955f0
bool sub_05955f0(Probe*, Ctrl* c, const Vec& start, const Vec& end, const Vec& dir)
{
    float scale = c->m_pOwner->vf_1a0();
    __m128 factor = _mm_set1_ps(scale);
    __m128 center = _mm_add_ps(_mm_mul_ps(factor, _mm_setr_ps(0, 0.7f, 0, 0.7f)), start.m);
    __m128 offset = _mm_mul_ps(dir.m, _mm_set1_ps(0.3f));
    center = _mm_add_ps(_mm_mul_ps(offset, factor), center);
    return !(distance570P(_mm_sub_ps(end.m, center)) > scale * 0.3f);
}

// @func 0x005956c0
bool sub_05956c0(Probe*) { return true; }
// @func 0x005956d0
void* sub_05956d0() { return new Unk_LandingChest(vt_014c1e00 + 2, vt_014c1e78 + 2); }
// @func 0x00595760
void sub_0595760(Unk_LandingChest*) {}
// @func 0x00595770
void sub_0595770(Unk_LandingChest* p) { sub_0c81050(p); }

// @func 0x005959c0
void sub_05959c0(Unk_LandingChest* p, Ctrl* c, float)
{
    p->m_e0 = false;
    c->sub_07f4e80(0, true);
    BoundFrame frame = dispatch<BoundFrame>(p->selected, 0x48);
    dispatch<void>(c->m_pOwner, 0x1b0, &frame);
    appendLanding(c, 0x2807379f, frame, 0.2f, true, 0.1f, 0.1f);
    auto* owner = c->m_pOwner;
    frame.GetLocatorWs();
    sub_0593b80(owner);
}

// @func 0x00595b20
bool sub_0595b20(Unk_LandingChest*) { return true; }
// @func 0x00595b30
int32_t sub_0595b30(Unk_LandingChest*) { return 0; }
// @func 0x00595b40
void sub_0595b40(Unk_LandingChest* p, Unk_FeatureEdgeRef& edge, Locator& loc)
{
    auto* ref = dispatch<Unk_FeatureEdgeRef*>(p->selected, 0x40);
    edge.sub_06eba20(ref->m_handle.ToBody(), ref->m_pSrcEdge);
    loc = dispatch<BoundFrame>(p->selected, 0x48).GetLocatorWs();
}

// @func 0x00595bd0
bool sub_0595bd0(Unk_LandingChest*) { return false; }
// @func 0x00595be0
bool sub_0595be0(Unk_LandingChest* p) { return p->m_e0; }
// @func 0x00595bf0
void sub_0595bf0(Unk_LandingChest* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t raw = (uintptr_t)p->selected;
    if (raw < hi && raw >= lo && raw)
        p->selected = (Probe*)(raw + delta);
}

// @func 0x00595e60
Locator sub_0595e60(Probe*, Ctrl* c, const Locator* ap)
{
    Locator result;
    sub_09dcc40(sub_07dcc00(c->m_pOwner), 0xfd9744d1, ap, &result, false);
    return result;
}

// @func 0x00595ea0
bool sub_0595ea0(Probe*, Ctrl* c, const Vec& start, const Vec& end, const Vec&)
{
    float scale = c->m_pOwner->vf_1a0();
    __m128 factor = _mm_set1_ps(scale);
    __m128 a = _mm_add_ps(start.m, _mm_mul_ps(factor, _mm_setr_ps(0, 0.2f, 0, 0.2f)));
    __m128 b = _mm_add_ps(start.m, _mm_mul_ps(factor, _mm_setr_ps(0, 0.4f, 0, 0.4f)));
    // Q14: swapped-pair dot forms (vaddps operand order, 0x595f31/0x595f35).
    __m128 high = UnkV_SafeSqrt(UnkV_Dot3P(_mm_sub_ps(end.m, b), _mm_sub_ps(end.m, b)));
    __m128 low = UnkV_SafeSqrt(UnkV_Dot3P(_mm_sub_ps(end.m, a), _mm_sub_ps(end.m, a)));
    // The minimum is taken on the splatted vectors (vminps) [V 0x595fa9].
    return !(_mm_cvtss_f32(_mm_min_ps(high, low)) > scale * 0.3f);
}

// @func 0x00595fc0
void* sub_0595fc0() { return new Unk_Landing(vt_014c1ed8 + 2, 6, "MeleeLanding"); }
// @func 0x00596000
void sub_0596000(Unk_Landing*) {}
// @func 0x00596010
void sub_0596010(Unk_Landing* p) { sub_0c81050(p); }
// @func 0x00596350
void sub_0596350(Unk_Landing*, Ctrl*, float) {}
// @func 0x00596360
bool sub_0596360(Unk_Landing*) { return true; }
// @func 0x00596370
int32_t sub_0596370(Unk_Landing*) { return 5; }
// @func 0x00596380
bool sub_0596380(Unk_Landing*) { return false; }

// @func 0x00596390 sym=_GLOBAL__sub_I_tu_0570.cpp
static struct Init570
{
    Init570()
    {
        sub_059d400(sub_0593d70);
        sub_059d400(sub_0593f10);
        sub_059d400(sub_0595120);
        sub_059d400(sub_05956d0);
        sub_059d400(sub_0595fc0);
    }
} s_init570;

struct LandingEdge570
{
    Unk_FeatureEdgeRef ref;
    uint8_t pad_18[8];
    Vec point;
};
namespace {
static_assert(sizeof(LandingEdge570) == 0x30, "landing edge stride");
inline bool obstructed570(Vec start, Vec end, float radius)
{
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    Vec dir = _mm_sub_ps(end.m, start.m);
    return _SimpleProbe(&start, &dir, NULL, &filter, radius, false, 0, 0) >= 0;
}
inline bool clear570(LandingEdge570* e, const Vec& origin, BoundFrame* frame, float scale)
{
    float adjust = frame->GetLocatorWs().m_pos.m[1] < e->point.m[1] ? -0.5f * scale : 0;
    float height = (float)((double)scale + adjust);
    Vec start = _mm_add_ps(_mm_setr_ps(0, height, 0, height), origin.m);
    Vec pos = frame->GetLocatorWs().m_pos;
    __m128 q = frame->GetLocatorWs().m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    __m128 axis = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0, 0, 1, 0));
    Vec end = _mm_sub_ps(pos.m, _mm_mul_ps(_mm_set1_ps(scale), _mm_mul_ps(axis, _mm_set1_ps(0.3f))));
    return !obstructed570(start, end, scale * 0.2f);
}
}

// @func 0x00593bb0
bool sub_0593bb0(const Unk_FeatureEdgeRef* edge, const Locator& loc, float scale)
{
    if (!edge->m_pSrcEdge)
        return false;
    if (sub_044c7a0(edge))
        return true;
    float y = scale * 0.3f;
    auto point = [&](float z) -> Vec {
        __m128 v = _mm_setr_ps(0, y, z, y);
        return _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, v));
    };
    return obstructed570(point(-0.1f * scale), point(0.25f * scale), scale * 0.1f);
}

// @func 0x00594180
bool sub_0594180(Probe*, LandingEdge570* e, float scale)
{
    Vec up = _mm_setr_ps(0, 1, 0, 0);
    Vec point = e->point;
    Vec wall = e->ref.GetWallNormal(up);
    if (!sub_05627a0(&point, &wall, NULL, scale))
        return false;
    point = e->point;
    wall = e->ref.GetWallNormal(up);
    __m128 s = _mm_set1_ps(scale);
    __m128 base = _mm_sub_ps(point.m, _mm_mul_ps(s, _mm_mul_ps(wall.m, _mm_set1_ps(0.5f))));
    Vec start = _mm_add_ps(_mm_mul_ps(s, _mm_setr_ps(0, 0.5f, 0, 0.5f)), base);
    Vec end = _mm_add_ps(_mm_mul_ps(s, _mm_setr_ps(0, -1, 0, -1)), start.m);
    return obstructed570(start, end, scale * 0.2f);
}

// @func 0x00594310
bool sub_0594310(Probe* p, LandingEdge570* e, const Vec& start, const Vec&, BoundFrame* frame, float scale)
{
    if (!(e->ref.GetFlags() & 2))
        return false;
    LandingEdge570 copy = *e;
    if (!dispatch<bool>(p, 0, &copy, scale))
        return false;
    return clear570(e, start, frame, scale);
}

// @func 0x00594f30
bool sub_0594f30(Probe*, LandingEdge570* e, const Vec& start, const Vec&, BoundFrame* frame, float scale)
{
    return clear570(e, start, frame, scale);
}

// @func 0x00595330
bool sub_0595330(Probe* p, LandingEdge570* e, const Vec& start, const Vec&, BoundFrame* frame, float scale)
{
    if (!(e->ref.GetFlags() & 2) || scale * 0.7f > sub_06e50f0(&e->ref, scale))
        return false;
    LandingEdge570 copy = *e;
    if (!dispatch<bool>(p, 0, &copy, scale))
        return false;
    return clear570(e, start, frame, scale);
}

// @func 0x00595780
bool sub_0595780(Unk_LandingChest* p, Ctrl* c, Input* input)
{
    p->selected = &p->test;
    dispatch<void>(p->selected, 0x38, c, input);
    if (!dispatch<Unk_FeatureEdgeRef*>(p->selected, 0x40))
        return false;
    float scale = c->m_pOwner->vf_1a0();
    auto* edge = dispatch<Unk_FeatureEdgeRef*>(p->selected, 0x40);
    BoundFrame frame = dispatch<BoundFrame>(p->selected, 0x48);
    return !sub_0593bb0(edge, frame.GetLocatorWs(), scale);
}

// @func 0x00595c10
bool sub_0595c10(Probe*, LandingEdge570* e, const Vec& start, const Vec&, BoundFrame* frame, float scale)
{
    if (!(e->ref.GetFlags() & 0x24) || !sub_044cee0(&e->ref) ||
        scale * 1.75f > sub_06e50f0(&e->ref, scale))
        return false;
    return clear570(e, start, frame, scale);
}

// @func 0x00594690
float sub_0594690(Probe* probe, Ctrl* c, LandingEdge570* e, const Vec& origin,
                   const Vec& direction, BoundFrame* out)
{
    const float reject = 100000.0f;
    float scale = c->m_pOwner->vf_1a0();
    if (!dispatch<bool>(probe, 0x28, c))
        return reject;
    if (!at<uint8_t>(g_156a488, 0x352d) && !(e->ref.GetFlags() & 2))
        return reject;
    Vec up = _mm_setr_ps(0, 1, 0, 0);
    Vec wall = e->ref.GetWallNormal(up);
    if (_mm_cvtss_f32(UnkV_Dot3(direction.m, wall.m)) > 0)
        return reject;

    Vec hit;
    Vec v0 = e->ref.GetVert0();
    Vec v1 = e->ref.GetVert1();
    if (!sub_059bc50(origin, direction, v0, v1, &hit, up, 20.0f))
        return reject;
    out->sub_0a7c000(hit);
    __m128 flat = _mm_sub_ps(_mm_setzero_ps(), e->ref.GetWallNormal(up).m);
    flat = _mm_blend_ps(flat, _mm_setzero_ps(), 2);
    Vec axis = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_set_ss(1.0f));
    out->sub_0a7c0a0(sub_0c6e230(axis, up, true));
    RigidBody* body = e->ref.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    out->sub_0a7c150(Unk_Binding(body));
    __m128 delta = _mm_sub_ps(out->GetLocatorWs().m_pos.m, origin.m);
    if (_mm_cvtss_f32(UnkV_Dot3(delta, direction.m)) < 0)
        return reject;
    delta = _mm_sub_ps(out->GetLocatorWs().m_pos.m, origin.m);
    __m128 forward = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), direction.m);
    __m128 original = direction.m;
    BoundFrame oriented(*out);
    flat = _mm_blend_ps(_mm_setzero_ps(), forward, 0xd);
    axis = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_set_ss(1.0f));
    oriented.sub_0a7c0a0(sub_0c6e230(axis, up, true));
    Locator ref = oriented.GetLocatorWs();
    Locator loc = dispatch<Locator>(probe, 0x10, c, &ref);
    Locator copy = loc;
    Vec point = origin;
    Vec dir = direction;
    if (!dispatch<bool>(probe, 0x18, c, &copy, &point, &dir))
        return reject;
    auto* player = c->m_pOwner;
    if (!dispatch<bool>(probe, 0x30, player, e, &hit, player->vf_1a0()))
        return reject;
    point = origin;
    dir = direction;
    if (!dispatch<bool>(probe, 8, e, &point, &dir, out, scale))
        return reject;
    float alignment = _mm_cvtss_f32(UnkV_Dot3(forward, original));
    return (1.0f - alignment) * 5.0f + distance570(_mm_sub_ps(origin.m, loc.m_pos.m));
}

static_assert(offsetof(Unk_Request598, flag) == 0x3e0, "request flag");

// @func 0x00596020
bool sub_0596020(Unk_Landing*, Ctrl* c, Input* input)
{
    if (!input->jump || !input->jump->vf_e0())
        return false;
    Process* target = NULL;
    Locator ap, loc;
    input->jump->vf_e8(&target, &ap);
    if (!target)
        return false;
    auto* player = c->m_pOwner;
    if (!sub_059bb90(c, "hero-ledge-jump-rnk-tackle--land", &ap, &loc, sub_04a0d30(player)))
        return false;
    Vec pos = loc.m_pos;
    float d = distance570(_mm_sub_ps(player->m_boundFrame.GetLocatorWs().m_pos.m, pos.m));
    if (!(d <= 0.5f))
        return false;

    alignas(16) uint8_t storage[sizeof(Unk_Request598)];
    memset(storage, 0, 25);
    auto* request = new (storage) Unk_Request598;
    request->player = player;
    request->target = target;
    Unk_Action598 result;
    sub_05e98b0(&result, request, sub_05ec450(0x8bfc0b0a, NULL, NULL));
    if (!result.record)
        return false;
    float speed = __builtin_fabsf(at<float>(player, 0x1e94));
    auto* anim = sub_09f99e0(sub_07dcc00(c->m_pOwner), 0xd3361b4f);
    __m128 motion = _mm_setzero_ps();
    if (anim) {
        Locator first, last;
        uint32_t skel = dispatch<uint32_t>(c->m_pOwner, 0x2c0, 0);
        sub_09dc5f0(skel, anim, 0x76655cc5, &first, false, false, 0, 0);
        skel = dispatch<uint32_t>(c->m_pOwner, 0x2c0, 0);
        sub_09dc5f0(skel, anim, 0x76655cc5, &last, false, false, 0, anim->field_28->field_24);
        __m128 dt = _mm_set1_ps(1.0f / anim->field_28->field_1c);
        motion = _mm_mul_ps(_mm_sub_ps(last.m_pos.m, first.m_pos.m), UnkV_RecipNR(dt));
    }
    // As in the original, there is no special case for zero vertical displacement.
    __m128 vertical = _mm_set1_ps(__builtin_fabsf(motion[1]));
    at<float>(result.record, 0x74) = _mm_cvtss_f32(UnkV_RecipNR(vertical)) * speed;
    sub_05dfc70(&result);
    return true;
}
