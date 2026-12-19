// t1ps4/src/game/player/player-aim.cpp (TU 523, 0x510d80..0x514a89, 41 functions).
// Path and names from IsValidAim and SetLayerGoal asserts at 0x511b94 and 0x513672.
// Virtual controller for player camera, animation weights and scene query jobs.
#include "unk/player-aim.h"
#include "unk/assert.h"
#include <math.h>
#define AIM_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-aim.cpp"

namespace {
template<class T> T& field(void* p, size_t n) { return *(T*)((U8*)p + n); }
template<class R, class... A> R slot(void* self, U32 offset, A... args)
{
    return ((R(*)(void*, A...))(*(void***)self)[offset / 8])(self, args...);
}
}

// @func 0x00510d80
Unk_CameraRay sub_0510d80(Character* p) { return sub_028cdd0(field<U32>(p, 0x27d4)); }

// @func 0x00510da0
void* sub_0510da0()
{
    auto* a = new Unk_PlayerAim;
    for (int i = 0; i < 7; ++i) {
        if (i == 4 || i == 6) sub_0935bc0(a->job(i));
        else sub_0936f00(a->job(i));
    }
    a->field_700 = false;
    a->field_701 = false;
    _mm_storeu_ps(a->field_704, _mm_setr_ps(0,1,0,1));
    a->elapsed = 0;
    a->field_75c = false;
    a->field_760 = 0;
    a->field_764 = 0;
    a->field_714 = 0;
    for (float& weight : a->weights) weight = 0;
    a->index = 0;
    a->scale = 0;
    a->stamp = 0;
    a->field_754 = false;
    a->layers[0] = 0xe7ffe7a0;
    a->layers[1] = 0xe33efa17;
    a->layers[2] = 0xee7ddcce;
    a->layers[3] = 0xeabcc179;
    a->layers[4] = 0xf4fb917c;
    a->layers[5] = 0xf03a8ccb;
    a->layers[6] = 0xfd79aa12;
    a->layers[7] = 0xf9b8b7a5;
    return a;
}

// @func 0x00510ec0
Unk_Vec4 sub_0510ec0(void* aim, uint64_t* out)
{
    auto value = static_cast<Unk_PlayerAim*>(aim)->vf_b8(0x1000000);
    *out = (uint64_t)sub_07b0890(&value.target);
    return value.point;
}

// @func 0x00510f10
Unk_Vec4 sub_0510f10(void* aim)
{
    return static_cast<Unk_PlayerAim*>(aim)->vf_b8(0x1000000).point;
}

// @func 0x00510f50
Process* sub_0510f50(void* aim, Unk_Vec4* out, bool flag)
{
    auto value = static_cast<Unk_PlayerAim*>(aim)->vf_b8(0x1000000 | U32(flag));
    *out = value.point;
    return Unk_ProcessFromHandle(value.object);
}

// @func 0x00511000
Process* sub_0511000(void* aim)
{
    return Unk_ProcessFromHandle(static_cast<Unk_PlayerAim*>(aim)->vf_b8(0x1000000).object);
}

// @func 0x005110a0 sym=_ZN13Unk_PlayerAimD1Ev
// @func 0x00511130 sym=_ZN13Unk_PlayerAimD0Ev
Unk_PlayerAim::~Unk_PlayerAim()
{
    for (int i = 6; i >= 0; --i) sub_0927c10(job(i));
}

// @func 0x005111c0
void Unk_PlayerAim::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x005111d0
bool Unk_PlayerAim::vf_30() { return false; }

// @func 0x005114f0
float Unk_PlayerAim::vf_40() { return weights[3] < weights[2] ? weights[2] : -weights[3]; }

// @func 0x00511520
void Unk_PlayerAim::vf_48() { elapsed = 0; }

// @func 0x00511530
void Unk_PlayerAim::vf_50() { elapsed = 0; sub_05132c0(0,0,0,0); }

// @func 0x005119c0
void Unk_PlayerAim::vf_60(const Unk_Vec4& point, const Unk_Vec4& dir, bool, bool b,
                         float a0, float a1, float a2, float a3)
{
    // vf_88 is called inside the argument list: the vf_58 slot is loaded before it.
    vf_58(_mm_permute_ps(vf_88().m, 0x64), _mm_permute_ps(point.m, 0x64),
          _mm_permute_ps(dir.m, 0x64), true, b, a2, a3, a0, a1);
}

// @func 0x00511a70
void Unk_PlayerAim::vf_68(const Unk_Vec4& dir, bool a, bool b, float a0, float a1, float a2, float a3)
{
    auto value = vf_b8(0x1000000);
    Unk_Vec4 point = value.point;
    // The slot is loaded before the direction argument is copied (call through a register) [V 0x511ae9].
    const auto aim = reinterpret_cast<void (*)(Unk_PlayerAim*, const Unk_Vec4&, const Unk_Vec4&, bool, bool,
                                               float, float, float, float)>((*reinterpret_cast<void***>(this))[0x60 / 8]);
    Unk_Vec4 copy = dir;
    aim(this, point, copy, a, b, a0, a1, a2, a3);
}

// @func 0x00511b10
void Unk_PlayerAim::vf_70(float value)
{
    scale = value;
    if (value == 0) vf_e8();
    auto* data = sub_04a0eb0(m_pOwner);
    U32 id = *(const U32*)(data+4);
    switch (sub_04a12f0(m_pOwner)) {
    case 1: case 4: case 13: break;
    case 2: case 3: case 11: id = *(const U32*)(data+12); break;
    case 5: id = *(const U32*)(data+20); break;
    case 0: case 6: case 7: case 8: case 9: case 10: case 12: case 14: id = 0; break;
    default: RECON_ASSERT_FAIL("0", AIM_FILE, "IsValidAim", "", 136);
    }
    if (id) field_700 = true;
    if (value == 0) sub_05132c0(0,0,0,0);
    else sub_05140e0(0,0,0,0);
}

// @func 0x00511c10
void Unk_PlayerAim::vf_78()
{
    field_75c = false;
    field_760 = 0;
    field_764 = 0;
    elapsed = 0;
    slot<void>(field<void*>(m_pOwner, 0x1088), 0x200);
}

// @func 0x00511c50
bool Unk_PlayerAim::vf_80() { return sub_04a0870(m_pOwner) ? elapsed > 4.f : elapsed > 10.f; }

// @func 0x00511ca0
Unk_Vec4 Unk_PlayerAim::vf_88()
{
    U8 index = FindAttachPoint(m_pOwner, 0x9c4fb3b0);
    return GetLocator(sub_07e05f0(m_pOwner), index).m_pos;
}

// @func 0x00511d00
void Unk_PlayerAim::vf_90() { stamp = field<U32>(field<void*>(m_pOwner, 0xb0), 0x10); }

// @func 0x00511d20
bool Unk_PlayerAim::vf_98() { return vf_a0() && (!sub_064c120() || !g_15f5110[0x333]); }

// @func 0x00511d60
bool Unk_PlayerAim::vf_a0() { return I32(field<U32>(field<void*>(m_pOwner, 0xb0), 0x10) - stamp) < 60; }

// @func 0x005123e0
void Unk_PlayerAim::vf_b0()
{
    field_754 = false;
    if (g_15dee08[0x32] && !sub_03eb200(g_15d5d40) && sub_0935fa0(job(4))) {
        sub_0927f80(job(4));
        if (sub_09367e0(job(4), 0) && sub_09367e0(job(4), 1))
            field_754 = true;
    }
}

// @func 0x00512c80
bool Unk_PlayerAim::vf_c8() { return field_754; }

// @func 0x00512df0
void Unk_PlayerAim::vf_d8() { elapsed = 0; }

// @func 0x005131a0
void Unk_PlayerAim::vf_e8()
{
    field_700 = true;
    index = 0;
    vf_e0();
    sub_05132c0(0,0,0,0);
    scale = 0;
}

// @func 0x005131f0
void Unk_PlayerAim::vf_f0()
{
    for (int i=0; i<8; i+=2) {
        auto* anim = sub_07dcc00(m_pOwner);
        sub_09fb640(anim, layers[index+i], 1, .2f);
    }
}

U64 g_15f3d28;
U32 g_15f3d30, g_15f3d34[2], g_15f3d3c[2], g_15f3d44[2];
U8 g_15f3d4c[2];
I32 g_15f3d50[2];
Unk_Vec4 g_15f3d60;

// @func 0x00514a60
void sub_0514a60()
{
    g_15f3d28 = 0x4000000;
    g_15f3d30 = 0;
    g_15f3d60.m = _mm_set_ss(-.015f);
}

// @func 0x00513580
void Unk_PlayerAim::SetLayerGoal(int i, U32 state, int priority, float weight)
{
    auto* anim = sub_07dcc00(m_pOwner);
    auto* layer = sub_09fa100(anim, layers[i]);
    if (!(weight > 0)) {
        if (layer) sub_09fb640(anim, layers[i], 1, 0.f);
        return;
    }
    if (layer) {
        sub_09f5120((AnimLayer*)layer, weight, 0, 1);
        return;
    }
    auto* created = sub_09f9540(anim, layers[i], 2, priority + 170);
    RECON_ASSERT(created, "pLayer", AIM_FILE, "SetLayerGoal", 586);
    sub_09f5120(created, weight, 0, 1);
    Unk_AnimFadeParams fade(0, 0, 0, 1);
    sub_09cd0d0((Unk_AnimStateLayer*)created, state, &fade);
}

// @func 0x005132c0
void Unk_PlayerAim::sub_05132c0(float l, float r, float up, float down)
{
    weights[0] = l;
    weights[1] = r;
    weights[2] = up;
    weights[3] = down;
    auto* data = sub_09fa7b0(sub_07dcc00(m_pOwner));
    field<float>(data, 0x128) = l;
    field<float>(data, 0x12c) = r;
    field<float>(data, 0x120) = down;
    field<float>(data, 0x124) = up;
    if (*sub_04a0eb0(m_pOwner)) return Unk_PlayerAim::vf_f0();
    if (sub_04a0eb0(m_pOwner)[0x20]) {
        SetLayerGoal(index, 0xbd28ee43, 0, l*scale);
        SetLayerGoal(index+2, 0x7c82e765, 1, r*scale);
    } else {
        for (int i=0; i<=2; i+=2) {
            int n = i + index;
            auto* anim = sub_07dcc00(m_pOwner);
            if (sub_09fa100(anim, layers[n])) sub_09fb640(anim, layers[n], 1, 0.f);
        }
    }
    SetLayerGoal(index+6, 0xe8651c16, 2, up*scale);
    SetLayerGoal(index+4, 0x7283b601, 3, down*scale);
}

// @func 0x005140e0
void Unk_PlayerAim::sub_05140e0(float l, float r, float up, float down)
{
    if (scale > 0) {
        float oldX = weights[0] > 0 ? -weights[0] : weights[1];
        float oldY = weights[3] > 0 ? -weights[3] : weights[2];
        auto* springs = (Unk_SpringTracker*)field_704;
        springs[0].k = 15.f;
        springs[1].k = 25.f;
        float x = sub_0bf7870(springs, oldX, l > 0 ? -l : r, GetProcessDeltaTime());
        float y = sub_0bf7870(springs+1, oldY, down > 0 ? -down : up, GetProcessDeltaTime());
        l = x > 0 ? 0 : -x;
        r = x > 0 ? x : 0;
        up = y > 0 ? y : 0;
        down = y > 0 ? 0 : -y;
    }
    sub_05132c0(l, r, up, down);
}

static U32 aimString523(Character* p, const U8* data, bool alt)
{
    if (g_15f5110[0x6b]) return *(const U32*)(data+0x1c);
    auto* ids = (const U32*)data + int(alt);
    switch (sub_04a12f0(p)) {
    case 1: case 4: case 13: return ids[1];
    case 2: case 3: case 11: return ids[3];
    case 5: case 10: return ids[5];
    default:
        RECON_ASSERT_FAIL("0", AIM_FILE, "SetStrings", "", alt ? 198 : 229);
        return ids[1];
    }
}

// @func 0x00512e00
void Unk_PlayerAim::vf_e0()
{
    auto* p = m_pOwner;
    auto* data = sub_04a0eb0(p);
    auto& cycle = g_15f3d50[field<U32>(p, 0x27d4)];
    cycle = (cycle+1) % 3;
    auto* ids = (const U32*)sub_04a0eb0(p);
    U32 valid = ids[1];
    switch (sub_04a12f0(p)) {
    case 1: case 4: case 13: break;
    case 2: case 3: case 11: valid = ids[3]; break;
    case 5: valid = ids[5]; break;
    case 0: case 6: case 7: case 8: case 9: case 10: case 12: case 14: valid = 0; break;
    default: RECON_ASSERT_FAIL("0", AIM_FILE, "IsValidAim", "", 136);
    }
    if (!valid) {
        field_700 = false;
        return;
    }
    U32 id = sub_04a0d30(p) ? aimString523(p, data, true) : 0;
    if (!sub_04a0d30(p) || !id) id = aimString523(p, data, false);
    U32 type = sub_04a12f0(p);
    g_15f3d44[field<U32>(p, 0x27d4)] = type;
    auto* info = sub_09f9630(sub_07dcc00(p));
    const char* names[] = {"-l", "-r", "-up", "-down"};
    for (int i=0; i<4; ++i)
        field<U32>(info, 0x104 + 4*i) = sub_04d1c60(p, sub_0be8610(id, names[i], true));
    bool alt = sub_04a0d30(p);
    U32 screen = field<U32>(p, 0x27d4);
    g_15f3d4c[screen] = alt;
    if (((const U32*)data)[1]) g_15f3d34[screen] = ((const U32*)data)[1];
    if (((const U32*)data)[2]) g_15f3d3c[screen] = ((const U32*)data)[2];
    field<U8>(info, 0x114) = data[0x23];
    vf_f0();
    sub_07dcc00(m_pOwner);
    if (!*sub_04a0eb0(m_pOwner)) index = (index+1) % 2;
    sub_05132c0(weights[0],weights[1],weights[2],weights[3]);
}

// @func 0x005111e0
void Unk_PlayerAim::vf_38()
{
    auto* anim = sub_09fa7b0(sub_07dcc00(m_pOwner));
    if (field<float>(anim, 0x134) > .9f) {
        field<float>(anim, 0x134) = 0;
        auto* seq = sub_049dc80(m_pOwner);
        void* block = seq->m_blockHeap.sub_0c648e0();
        int64_t used = seq->m_blockHeap.field_38;
        if (int64_t(seq->field_10) < used) seq->field_10 = used;
        if (block) *(U8*)block = 1;
        else {
            MsgSetThreadChannel(6);
            sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
        }
        seq->sub_07f4500(0x6617b422, block);
    }
    auto* p = m_pOwner;
    sub_09f9630(sub_07dcc00(p));
    auto* data = sub_04a0eb0(p);
    float goal = 1;
    if (data[0x21]) {
        auto* layer = sub_09fa100(sub_07dcc00(p), 0x7339d08c);
        float phase = sub_09fbd50(layer)->sub_09e2e50();
        if (data[0x22]) phase = 1-phase;
        float t = 1-phase;
        goal = (1.f - t*t - .4f)/.6f;
        goal = goal > 0 ? goal : 0;
        if (goal > 1) goal = 1;
        if (t > 0 && goal == 0) goal = .01f;
    }
    if (scale > 0) {
        p = m_pOwner;
        sub_09f9630(sub_07dcc00(p));
        auto* ids = (const U32*)sub_04a0eb0(p);
        auto screen = [p]() {return field<U32>(p, 0x27d4);};
        U32 type = g_15f3d44[screen()];
        if (type != sub_04a12f0(p) || g_15f3d4c[screen()] != sub_04a0d30(p) ||
            (ids[1] && g_15f3d34[screen()] != ids[1]) || (ids[2] && g_15f3d3c[screen()] != ids[2]))
            vf_e0();
    }
    bool enabled = field_700;
    float maxStep = GetProcessDeltaTime()*20.f;
    if (!(maxStep > 0)) maxStep = 0;
    float d = (enabled ? goal : 0) - scale;
    scale += d < -maxStep ? -maxStep : d > maxStep ? maxStep : d;
    if (scale == 0) vf_f0();
    if (scale > 0) field_700 = false;
    if (slot<void*>(m_pOwner, 0x718)) elapsed += GetProcessDeltaTime();
}

static __m128 forward523(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    auto axis = _mm_setr_ps(x*z+w*y, y*z-w*x, -(x*x+y*y), y*z-w*x);
    return axis + axis + _mm_setr_ps(0,0,1,0);
}

static __m128 view523(Character* p)
{
    return forward523(sub_074a020(field<I32>(p, 0x27d4)).m_rot.m);
}

// @func 0x00512ab0
Unk_Vec4 Unk_PlayerAim::vf_c0()
{
    auto forward = view523(m_pOwner);
    auto origin = sub_074a020(field<I32>(m_pOwner, 0x27d4)).m_pos.m + forward*_mm_set1_ps(.1f);
    Unk_ProbeResult result = {};
    result.m_t = -1;
    auto delta = forward * _mm_set1_ps(200.f) * _mm_set1_ps(.9f);
    float t = -1;
    if (sub_0937210(job(1))) {
        sub_0923d00("", 0, "");
        t = sub_0924440(job(1), delta, &result, 1);
    }
    return origin + delta * _mm_set1_ps(t < 0 ? 1.f : t);
}

// @func 0x00512c90
bool Unk_PlayerAim::vf_d0()
{
    if (!sub_0937210(job(5))) return false;
    auto forward = view523(m_pOwner);
    auto* def = sub_04a1310(m_pOwner);
    float distance = def ? field<float>(def, 0x60) : 0;
    Unk_ProbeResult result = {};
    result.m_t = -1;
    sub_0923d00("", 0, "");
    return sub_0924440(job(5), forward * _mm_set1_ps(distance), &result, 1) >= 0;
}

// @func 0x00514230
void Unk_PlayerAim::sub_0514230()
{
    auto* object = slot<void*>(m_pOwner, 0x718);
    if (!object) return;
    auto offset = field<Unk_NdPlayerCollision>(m_pOwner, 0x1e30).sub_07fb320(false).m_pos.m;
    Unk_Vec4 start = slot<Locator>(object, 0x728).m_pos.m + offset;
    U8 attachment = 0xff;
    m_pOwner->m_boundFrame.GetLocatorWs();
    U32 side = slot<U32>(field<void*>(m_pOwner, 0x1088), 0x2a0);
    auto position = [&](U32 id) {
        sub_0a053b0(sub_07e05f0(m_pOwner), &attachment, id);
        return GetLocator(sub_07e05f0(m_pOwner), attachment).m_pos.m + offset;
    };
    __m128 endpoints[2] = {position(side ? 0xc7ccd918 : 0xf23d57ff), position(0x9c4fb3b0)};
    Unk_Vec4 dir[2];
    float length[2];
    for (int i=0; i<2; ++i) {
        auto v = endpoints[i] - start.m;
        auto n = UnkV_Dot3(v, v);
        length[i] = UnkV_SafeSqrt(n)[0];
        dir[i] = UnkV_NormalizeOr(v, n, _mm_setr_ps(0,0,1,0));
    }
    sub_0935c70(job(4), 2, 1, 0x1020, 14, nullptr, 0);
    for (int i=0; i<2; ++i) {
        sub_0936090(job(4), i, &start, &dir[i], length[i]);
        Unk_ProcessHandle ignore = {};
        sub_0936310(job(4), i, 0x10001a, 0x200, &ignore);
    }
    sub_0935e50(job(4), "", 0, "", 2);
}

static NdGameObject* probeObject523(const Unk_ProbeResult& hit)
{
    return (NdGameObject*)Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec, hit.m_hPid);
}

// @func 0x005145c0
bool Unk_PlayerAim::sub_05145c0(Unk_Vec4* out, void** target)
{
    auto delta = view523(m_pOwner)*_mm_set1_ps(200.f);
    U8 index = 0xff;
    sub_0a053b0(sub_07e05f0(m_pOwner), &index, 0xc6c787fb);
    auto pos = GetLocator(sub_07e05f0(m_pOwner), index).m_pos.m;
    Unk_Vec4 start = pos + delta*_mm_set1_ps(.2f);
    Unk_Vec4 direction = delta*_mm_set1_ps(.8f);
    Unk_ProbeResult hit = {};
    hit.m_t = -1;
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x1000d8;
    if (!(_SimpleProbe(&start, &direction, &hit, &filter, 1.f, false, 0, 0.f) >= 0)) {
        *target = nullptr;
        return false;
    }
    if (auto* object = probeObject523(hit)) *target = sub_07e27b0(object);
    if (!*target) return false;
    start.m = pos;
    for (int i=0; i<15; ++i) {
        if (!(field<U16>(*target, 0x2d0) & (1<<i))) continue;
        auto point = _mm_loadu_ps((float*)((U8*)*target + 0x30*i));
        sub_0923d00("", 0, "");
        direction.m = point - start.m;
        filter.m_layers = 0x1000fa;
        filter.field_10 = m_pOwner ? m_pOwner->m_pHandle : nullptr;
        filter.field_18 = m_pOwner ? m_pOwner->field_8c : 0;
        float t = _SimpleProbe(&start, &direction, &hit, &filter, .002f, false, 0, 0.f);
        if (!(t >= 0)) continue;
        auto* object = probeObject523(hit);
        if (object && *target == sub_07e27b0(object)) {
            out->m = start.m + (point-start.m)*_mm_set1_ps(t);
            return true;
        }
    }
    *target = nullptr;
    return false;
}


static __m128 rotate523(__m128 q, __m128 v)
{
    auto shift = [](__m128 a) { return _mm_permute_ps(a, 9); };
    auto raw = shift(v)*q - v*shift(q);
    auto cross = shift(raw);
    auto delta = UnkV_Splat3(q)*cross + shift(q*shift(cross) - shift(q*raw));
    return v + (delta + delta);
}

// @func 0x00511d80
void Unk_PlayerAim::vf_a8()
{
    auto* def = sub_04a1310(m_pOwner);
    auto ray = sub_028cdd0(field<U32>(m_pOwner, 0x27d4));
    float range = def ? field<float>(def, 0x60) : 0;
    const int order[] = {0, 2, 3, 1};
    for (int i : order) sub_0936fc0(job(i), 1, 16, 0x1020, 14, nullptr, 0);
    Unk_ProbeFilter28 main = {}, near = {}, other = {};
    main.m_layers = 0x17cada;
    main.field_08 = 0x200;
    main.field_10 = m_pOwner ? m_pOwner->m_pHandle : nullptr;
    main.field_18 = m_pOwner ? m_pOwner->field_8c : 0;
    near.m_layers = 0x8d0;
    near.field_08 = 0x200;
    other.m_layers = 0x17cade;
    other.field_08 = 0x200;
    auto cast = [&](int i, __m128 v) {
        sub_0923d00("", 0, "");
        Unk_Vec4 start = v*_mm_set1_ps(.1f) + ray.m_pos.m;
        Unk_Vec4 direction = v*_mm_set1_ps(200.f)*_mm_set1_ps(.9f);
        sub_0924380(job(i), &start, &direction, &main, .002f);
    };
    cast(0, ray.m_dir.m);
    auto q = sub_074a020(field<I32>(m_pOwner, 0x27d4)).m_rot.m;
    float x=q[0], y=q[1], z=q[2], w=q[3];
    auto axis = _mm_setr_ps(-(y*y+z*z), x*y+w*z, x*z-w*y, 0);
    axis = axis + axis + _mm_setr_ps(1,0,0,0);
    constexpr float angle = -.06544984877109528f;
    auto rotation = axis*_mm_set1_ps(_FSin(angle,0));
    rotation[3] = _FSin(angle,1);
    rotation = rotation*UnkV_RsqrtNR(UnkV_Dot4(rotation,rotation));
    cast(1, rotate523(rotation, view523(m_pOwner)));
    sub_0923d00("", 0, "");
    Unk_Vec4 delta = _mm_set1_ps(range)*ray.m_dir.m;
    sub_0924380(job(2), &ray.m_pos, &delta, &near, .002f);
    sub_0923d00("", 0, "");
    sub_0924380(job(3), &ray.m_pos, &delta, &other, .002f);
    if (sub_0a7f180(m_pOwner, 0x06074763)) {
        sub_0936fc0(job(5), 1, 1, 0x1020, 14, nullptr, 0);
        sub_0923d00("", 0, "");
        Unk_ProbeFilter28 filter = {};
        filter.m_layers = 0x20;
        sub_0924380(job(5), &ray.m_pos, &delta, &filter, .002f);
    }
    if (g_15dee08[0x32] && !sub_03eb200(g_15d5d40)) sub_0514230();
}

static Unk_ProcessHandle handle523(Process* p)
{
    return {p ? p->m_pHandle : nullptr, p ? p->field_8c : 0};
}

static bool valid523(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id;
}

// @func 0x00512460
Unk_PlayerAimResult Unk_PlayerAim::vf_b8(U32 flags)
{
    auto* def = sub_04a1310(m_pOwner);
    auto ray = sub_028cdd0(field<U32>(m_pOwner, 0x27d4));
    float range = def ? field<float>(def, 0x60) : 0;
    Unk_PlayerAimResult value;
    value.point.m = _mm_setzero_ps();
    value.target = {};
    Unk_ProbeResult hit = {};
    hit.m_t = -1;
    float fraction = -1;
    U32 state = sub_0a7f240(m_pOwner);
    if ((flags & 0x1000000) && state == 0xb67442a2) {
        BoundFrame frame;
        Unk_ThrowArcResult arc = {};
        arc.m_28 = -1;
        sub_051db00(slot<void*>(field<void*>(m_pOwner, 0x10a8), 0xb8), &frame, &arc);
        Process* object = nullptr;
        if (flags & 1) object = Unk_ProcessFromHandle(arc.m_40.m_pRec, arc.m_40.m_id);
        if (!(flags & 1) || (object && g_1645f10.sub_07ce550(field<U8>(object, 0x178), field<U8>(m_pOwner, 0x178)))) {
            __builtin_memcpy(&hit, &arc, sizeof(hit));
            fraction = hit.m_t;
            value.point = hit.m_point;
        }
    } else {
        int i = ((flags & 0x10000) || sub_0aaef10(g_179f5d0, nullptr)) ? 2 : (flags & 1) ? -1 : 3;
        if (i >= 0 && sub_0937210(job(i))) {
            sub_0923d00("", 0, "");
            fraction = sub_0924440(job(i), _mm_set1_ps(range)*ray.m_dir.m, &hit, 1);
        }
        if (fraction < 0 && sub_0937210(job(0))) {
            sub_0923d00("", 0, "");
            fraction = sub_0924440(job(0), ray.m_dir.m*_mm_set1_ps(200.f)*_mm_set1_ps(.9f), &hit, 1);
            range = 200.f;
        }
        if (fraction >= 0) value.point.m = ray.m_pos.m + _mm_set1_ps(fraction)*(_mm_set1_ps(range)*ray.m_dir.m);
    }
    if (fraction < 0) value.point.m = ray.m_pos.m + ray.m_dir.m*_mm_set1_ps(200.f)*_mm_set1_ps(.9f);
    value.object = handle523(probeObject523(hit));
    if (!valid523(value.object)) {
        auto* mgr = &g_15e1f70[field<U32>(m_pOwner, 0x27d4)];
        if (field<U8>(mgr, 0x129) && field<U8>(mgr, 0x4358)) {
            Unk_Vec4 point;
            void* candidate = nullptr;
            if (sub_05145c0(&point, &candidate)) {
                value.point = point;
                value.object = handle523(((Unk_Targetable*)candidate)->sub_07b0b00());
            }
        }
    }
    if (valid523(value.object)) {
        auto* p = (NdGameObject*)Unk_ProcessFromHandle(value.object.m_pRec, value.object.m_id);
        auto* target = (Unk_Targetable*)sub_07e27b0(p);
        if (target) value.target = handle523(target->sub_07b0b00());
    }
    return value;
}

U8 g_152027d = 1;

static __m128 unit523(__m128 v) { return v * UnkV_RsqrtNR(UnkV_Dot3(v, v)); }
static float clamp523(float x, float lo, float hi)
{
    return _mm_min_ss(_mm_max_ss(_mm_set_ss(x), _mm_set_ss(lo)), _mm_set_ss(hi))[0];
}

// @func 0x00513740
void Unk_PlayerAim::sub_0513740(const Unk_Vec4& origin, const Unk_Vec4& point,
                                const Unk_Vec4& direction, bool alternate,
                                float left, float right, float pitch, float yaw)
{
    auto* object = slot<void*>(m_pOwner, 0x718);
    if (!object) return;
    bool immediate = false, skip = false;
    if (alternate != field_701 || scale == 0) {
        field_701 = alternate;
        vf_e8();
        if (sub_0a7f180(m_pOwner, 0x06074763)) {
            sub_05132c0(0,0,0,0);
            skip = true;
        } else {
            immediate = true;
            field_714 = 0;
        }
    }
    auto* ids = (const U32*)sub_04a0eb0(m_pOwner);
    U32 valid = ids[1];
    switch (sub_04a12f0(m_pOwner)) {
    case 1: case 4: case 13: break;
    case 2: case 3: case 11: valid = ids[3]; break;
    case 5: valid = ids[5]; break;
    case 0: case 6: case 7: case 8: case 9: case 10: case 12: case 14: valid = 0; break;
    default: RECON_ASSERT_FAIL("0", AIM_FILE, "IsValidAim", "", 136);
    }
    if (valid) field_700 = true;
    auto delta = unit523(point.m - origin.m);
    auto flat = unit523(_mm_blend_ps(delta, _mm_setzero_ps(), 2));
    auto forward = direction.m;
    auto base = unit523(_mm_blend_ps(forward, _mm_setzero_ps(), 2));
    float angle = acosf(UnkV_Dot3(base, flat)[0]);
    float elevation = asinf(delta[1])*57.29578f;
    float up = 90, down = 90;
    auto* config = (const Unk_CameraConfig*)g_158a9b0;
    if (auto* cam = sub_028c7d0(field<I32>(m_pOwner, 0x27d4), &config))
        slot<void>(cam, 0x318, &up, &down);
    pitch += elevation;
    if (!field_701 && m_pOwner && sub_04a12f0(m_pOwner) != 5 &&
        !sub_0a7f180(m_pOwner, 0xa62fcfd5) && !sub_0a7f180(m_pOwner, 0x06074763) &&
        !sub_0a7f180(m_pOwner, 0x33c8196e) &&
        !slot<bool>(field<void*>(m_pOwner, 0x1088), 0x2f8) &&
        !slot<bool>(field<void*>(m_pOwner, 0x1098), 0x38)) {
        auto loc = slot<Locator>(object, 0x728);
        auto axis = forward523(loc.m_rot.m);
        float x0, y0, x1, y1;
        sub_0aad640(sub_0aa82a0(field<U32>(m_pOwner, 0x27d4)), &x0, &y0, &loc.m_pos);
        Unk_Vec4 end = loc.m_pos.m + axis*_mm_set1_ps(5.f);
        sub_0aad640(sub_0aa82a0(field<U32>(m_pOwner, 0x27d4)), &x1, &y1, &end);
        x0 /= g_179f820.field_08;
        x1 /= g_179f820.field_08;
        y0 /= g_179f820.field_0c;
        y1 /= g_179f820.field_0c;
        auto center = unit523(_mm_setr_ps(__builtin_fabsf(.5f-x0), .5f-y0, 0, 0));
        auto screen = unit523(_mm_setr_ps(__builtin_fabsf(x1-x0), y1-y0, 0, 0));
        float correction = asinf(center[0]*screen[1] - center[1]*screen[0]);
        if (UnkV_Dot3(unit523(point.m-origin.m), axis)[0] > .65f) {
            float error = (pitch + field_714) - (weights[2]*up - weights[3]*down);
            auto sign = [](float x) { return x < 0 ? -1.f : x == 0 ? 0.f : 1.f; };
            if (sign(correction) == sign(error)) {
                float residual = __builtin_fabsf(correction) - __builtin_fabsf(error);
                correction = (correction + sign(correction)*(residual > 0 ? residual : 0)) * .5f;
            }
            float next = field_714 + (correction*30.f)*GetProcessDeltaTime();
            field_714 = clamp523(clamp523(next, -10, 10), -down-pitch, up-pitch);
        } else field_714 = 0;
    } else field_714 = 0;
    if (skip) return;
    auto side = _mm_setr_ps(-forward[2], 0, forward[0], forward[0]);
    float degrees = angle * 57.29578f;
    yaw += UnkV_Dot3(side, flat)[0] < 0 ? -degrees : degrees;
    if (g_152027d) pitch += field_714;
    float l = yaw < 0 ? clamp523(__builtin_fabsf(yaw)/left, 0, 1) : 0;
    float r = yaw < 0 ? 0 : clamp523(__builtin_fabsf(yaw)/right, 0, 1);
    float u = pitch > 0 ? clamp523(pitch/up, 0, 1) : 0;
    float d = pitch > 0 ? 0 : clamp523(-pitch/down, 0, 1);
    if (immediate) sub_05132c0(l, r, u, d);
    else sub_05140e0(l, r, u, d);
}

// @func 0x00511550
void Unk_PlayerAim::vf_58(const Unk_Vec4& origin, const Unk_Vec4& point,
                          const Unk_Vec4& dir, bool enable, bool alternate,
                          float left, float right, float pitch, float yaw)
{
    if (!alternate) slot<void>(field<void*>(m_pOwner, 0x1088), 0x1f8, enable);
    sub_0513740(origin, point, dir, alternate, left, right, pitch, yaw);
    elapsed = 0;
    if (valid523(field<Unk_ProcessHandle>(g_15f5110, 8))) {
        auto h = g_15f3600[0].m_hFlashlight;
        Unk_BoxedValue ret, arg = {0,0,9}, empty[3] = {};
        sub_0becb40((void**)&arg.m_value, (void*)&point);
        sub_0a71ca0(&ret, nullptr, 0, 0xbf0a77bb, h.m_pRec, h.m_id, &arg, empty, empty+1, empty+2);
    }
    if (field_75c) return;
    auto h = vf_b8(0x1000000).object;
    auto* obj = Unk_ProcessFromHandle(h.m_pRec, h.m_id);
    if (!obj) return;
    U32 id = slot<U32>(obj, 0x260);
    if (id != field_760) {
        field_760 = id;
        field_764 = field<U32>(sub_0a74fc0(), 0x10);
    }
    if (I32(field<U32>(sub_0a74fc0(), 0x10)-field_764)/300.f < .5f) return;
    U64 mask = 0;
    if (Unk_TypeRecordIsA(field<void*>(obj, 0x38), &g_1645530) &&
        !slot<bool>(field<void*>(obj, 0x3e8), 0x28) &&
        g_1645f10.sub_07ce550(field<U8>(obj, 0x178), field<U8>(m_pOwner, 0x178)))
        mask |= U64(1)<<49;
    auto* item = slot<ProcessWeaponBase*>(m_pOwner, 0x718);
    U64 mode = U64(1) << (item && item->sub_06c0c30() ? 52 : 53);
    if (field<U32>(obj, 0x30) == 0x310f465e && (field<U8>(obj, 0x518)&1))
        mask |= U64(1)<<47;
    switch (id) {
    case 0x7ea78fdc: mask |= U64(1)<<47; break;
    case 0x4e7dedce: mask |= U64(1)<<48; break;
    case 0x5fbff7eb: mask |= U64(1)<<51; break;
    case 0xfe692381: case 0x0471a598: case 0xe9ac48ea: case 0xf7eb18ef:
    case 0xfaa83e36: case 0x56f36af6: case 0xe02e7384: case 0xe4ef6e33:
        mask |= U64(1)<<50;
        break;
    }
    if (mask && m_pOwner) {
        slot<void>(field<U8*>(m_pOwner, 0x1080)+0x128, 0xb0, 0x84819f1du, 0, mask|mode, 0);
        field_75c = true;
    }
}
