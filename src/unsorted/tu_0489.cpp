// TU 489 (0x4c1280..0x4c43a8), 40 functions. No source path string.
// Fall and DiveFall [N] precede player-push-object.cpp.
#include "unk/static-init.h"
#include "unk/player-fall.h"
#include "unk/ndlib-io.h"
#include "unk/anim-layer.h"
#include "unk/common-audio.h"
#include "unk/ndphys.h"
#include "unk/player-jump.h"
#include "unk/startup.h"

namespace {
using Vec = Unk_Vec4;
template<class T> inline T& at(void* p, size_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
inline void* part(void* p, size_t offset) { return at<void*>(p, offset); }
template<class R, class... A> inline R slot(void* p, size_t offset, A... args)
{
    return ((R (*)(void*, A...))(*(void***)p)[offset / 8])(p, args...);
}
inline Unk_NdPlayerCollision* collision(Character* p)
{
    return &at<Unk_NdPlayerCollision>(p, 0x1e30);
}
inline Vec velocity(Character* p) { return at<Vec>(p, 0x1e90); }
inline float yPos(Character* p) { return p->m_boundFrame.GetLocatorWs().m_pos.m[1]; }
inline uint32_t tick(Character* p) { return at<uint32_t>(part(p, 0xb0), 0x10); }
inline uint32_t stateId(Character* p) { return sub_09cd890(sub_09fa100(sub_07dcc00(p), 0x7339d08c)); }
inline void timedSetting()
{
    float value = 0.9f;
    int32_t duration = 60;
    sub_0bca690(0x80d3cabd, (float*)(g_15f5110 + 0x12c), &value, 100, &duration, 1.0f);
}
inline void zeroUpward(Character* p)
{
    Vec v = velocity(p);
    v.m[1] = _mm_cvtss_f32(_mm_min_ss(_mm_setzero_ps(), _mm_set_ss(v.m[1])));
    SetVelocity(collision(p), v);
}
}

struct Unk_FallState : Unk_PlayerStateBase
{
    ~Unk_FallState() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_58() override;
    float time, elapsed;
    bool m_20, m_21, m_22;
    BoundFrame frame;
};
struct Unk_DiveFallState : Unk_PlayerStateBase
{
    ~Unk_DiveFallState() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void vf_58() override;
    float time, elapsed;
    bool m_20, m_21;
    BoundFrame frame;
};
static_assert(offsetof(Unk_FallState, frame) == 0x30 && sizeof(Unk_DiveFallState) == 0x90, "state layout");

// @func 0x004c1280
Unk_ProcessStateObj* sub_04c1280(const Unk_StateRecord* record, void*)
{
    auto* p = new Unk_FallState;
    p->m_pRecord = record;
    return p;
}
// @func 0x004c12c0
bool sub_04c12c0(Process* p) { return sub_0a802a0(p, &g_15ea8e8); }
// @func 0x004c12d0
Unk_ProcessStateObj* sub_04c12d0(const Unk_StateRecord* record, void*)
{
    auto* p = new Unk_DiveFallState;
    p->m_pRecord = record;
    return p;
}
// @func 0x004c1310
bool sub_04c1310(Process* p) { return sub_0a802a0(p, &g_15ea908); }

// @func 0x004c1320
Unk_FallController* sub_04c1320()
{
    auto* p = new Unk_FallController();
    p->m_128 = false;
    p->height = 0;
    p->m_130 = false;
    p->m_131 = true;
    p->timestamp = uint32_t(-3000);
    return p;
}

// @func 0x004c13d0 sym=_ZN13Unk_FallStateD1Ev
// @func 0x004c13e0 sym=_ZN13Unk_FallStateD0Ev
Unk_FallState::~Unk_FallState() {}

// @func 0x004c1400
void Unk_FallState::Enter()
{
    auto* p = (Character*)m_pOwner;
    float scale = p->vf_1a0();
    timedSetting();
    at<uint8_t>(p, 0x226c) = 0;
    slot<void>(part(p, 0x10d8), 0x30);
    if (sub_0a7f1b0(p, 0x643ee14e))
        slot<void>(part(p, 0x10d8), 0x38, scale * 5.0f);
    at<uint8_t>(p, 0x1464) |= 1;
    slot<void>(part(p, 0x10b0), 0x98, 0.5f);
    slot<void>(part(p, 0x10a0), 0x138);
    slot<void>(part(p, 0x10a0), 0x148);
    zeroUpward(p);
    at<uint8_t>(p, 0x13a7) = sub_0022040()[0x11];
    m_20 = m_21 = false;
    time = elapsed = 0;
    uint32_t state = sub_0a7f280(p);
    m_22 = state == 0xe1939f43 || state == 0x12d842c0 || state == 0xf60bc7de;
}

// @func 0x004c1560
void Unk_FallState::Exit()
{
    auto* p = m_pOwner;
    at<uint8_t>(p, 0x1464) &= 0xfe;
    at<uint8_t>(p, 0x13a7) = 0;
    if (slot<bool>(part(p, 0x10d8), 0x70))
        slot<void>(part(p, 0x10d8), 0x68, false);
}

// @func 0x004c22b0
void Unk_FallState::vf_58()
{
    auto* p = (Character*)m_pOwner;
    sub_07bec40(p, 13);
    at<uint16_t>(p, 0x1018) = 16;
}

// @func 0x004c22e0 sym=_ZN17Unk_DiveFallStateD1Ev
// @func 0x004c22f0 sym=_ZN17Unk_DiveFallStateD0Ev
Unk_DiveFallState::~Unk_DiveFallState() {}

// @func 0x004c2310
void Unk_DiveFallState::Enter()
{
    ((Character*)m_pOwner)->vf_1a0();
    timedSetting();
    at<uint8_t>(m_pOwner, 0x226c) = 0;
    slot<void>(part(m_pOwner, 0x10d8), 0x30);
    slot<void>(part(m_pOwner, 0x10d8), 0x38, 0.0f);
    at<uint8_t>(m_pOwner, 0x1464) |= 1;
    slot<void>(part(m_pOwner, 0x10b0), 0x98, 0.5f);
    slot<void>(part(m_pOwner, 0x10a0), 0x138);
    slot<void>(part(m_pOwner, 0x10a0), 0x148);
    zeroUpward((Character*)m_pOwner);
    uint8_t flag = sub_0022040()[0x11];
    at<uint8_t>(m_pOwner, 0x13a7) = flag;
    m_20 = m_21 = false;
    time = elapsed = 0;
}

// @func 0x004c2440
void Unk_DiveFallState::Exit()
{
    at<uint8_t>(m_pOwner, 0x1464) &= 0xfe;
    at<uint8_t>(m_pOwner, 0x13a7) = 0;
}

// @func 0x004c2ae0
void Unk_DiveFallState::vf_58()
{
    auto* p = (Character*)m_pOwner;
    sub_07bec40(p, 13);
    at<uint16_t>(p, 0x1018) = 16;
}

// @func 0x004c2b10 sym=_ZN18Unk_FallControllerD1Ev
// @func 0x004c2b30 sym=_ZN18Unk_FallControllerD0Ev
Unk_FallController::~Unk_FallController() {}

// @func 0x004c2b60
void Unk_FallController::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004c2b70
void Unk_FallController::vf_30()
{
    m_131 = true;
    height = yPos(m_pOwner);
    if (g_15f5110[0x44])
        sub_07fd5f0(collision(m_pOwner));
    m_130 = false;
    m_128 = false;
}

// @func 0x004c2be0
void Unk_FallController::vf_38(float limit)
{
    auto* p = m_pOwner;
    Vec v = velocity(p);
    __m128 flat = _mm_blend_ps(v.m, _mm_setzero_ps(), 2);
    // Q14: swapped-pair dot form (vaddps operand order, 0x4c2c0d).
    __m128 length = UnkV_SafeSqrt(UnkV_Dot3P(flat, flat));
    if (_mm_cvtss_f32(length) > limit)
        flat = _mm_mul_ps(flat, _mm_mul_ps(_mm_set1_ps(limit), UnkV_RecipNR(length)));
    float y = v.m[1] < 0 ? v.m[1] : 0;
    SetVelocity(collision(p), _mm_blend_ps(flat, _mm_set1_ps(y), 2));
}

// @func 0x004c2cc0
void Unk_FallController::vf_40(const Vec& dir, float amount)
{
    float scale = m_pOwner->vf_1a0();
    m_pOwner->m_boundFrame.GetLocatorWs();
    m_130 = true;
    bool test = slot<bool>(part(m_pOwner, 0x1190), 0xd0);
    bool clear = false;
    if (amount != 0 && test) {
        auto* p = m_pOwner;
        Vec v = velocity(p);
        if (!(_mm_cvtss_f32(UnkV_Dot3(v.m, dir.m)) < 0)) {
            __m128 zero = _mm_setzero_ps();
            __m128 flat = _mm_blend_ps(v.m, zero, 10);
            flat = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), zero);
            Vec pos = p->m_boundFrame.GetLocatorWs().m_pos;
            __m128 s = _mm_set1_ps(scale);
            Vec start = _mm_add_ps(_mm_mul_ps(s, _mm_setr_ps(0, .7f, 0, .7f)), pos.m);
            Vec end = _mm_add_ps(_mm_add_ps(_mm_mul_ps(s, flat), start.m), _mm_setr_ps(0, 1, 0, 1));
            sub_0923d00("", 0, "");
            Unk_ProbeFilter28 filter = {};
            filter.m_layers = 0x10001a;
            Vec delta = _mm_sub_ps(end.m, start.m);
            clear = !(_SimpleProbe(&start, &delta, NULL, &filter, scale * .3f, false, 0, 0) >= 0);
        }
    }
    slot<void>(collision(m_pOwner), 0x38);
    sub_04c35b0(this, m_pOwner->m_boundFrame, clear);
}

// @func 0x004c2f30
bool Unk_FallController::vf_48()
{
    sub_07f9950(collision(m_pOwner));
    return !sub_07f9950(collision(m_pOwner));
}

// @func 0x004c2f70
void Unk_FallController::vf_50()
{
    m_pOwner->vf_1a0();
    bool transition = sub_04c3e30(this);
    if (!transition && (vf_60() || sub_07f4f50(0, false) == 1))
        return;
    uint32_t id = transition ? 0 : stateId(m_pOwner);
    sub_07f4e80(0, true);
    CreateAction(transition ? 0 : 1);
    void* mem = operator new(sizeof(Unk_14b9260));
    Unk_14b8d98* update = NULL;
    void* move;
    if (transition) {
        update = new Unk_14b8d98(0xcd1f769, NULL, 0.2f, 0.2f, 0, false, false);
        move = new Unk_14b9008;
    } else {
        if (id != 0xa8dd61b6 && id != 0x80d3cabd)
            update = new Unk_14b8d98(0x80d3cabd, NULL, 0.75f, 0.5f, 0, false, false);
        move = new Unk_FallMove();
    }
    auto* action = new (mem) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    sub_07f4cd0(0, action);
}

static inline void advance489(Character* p, float scale)
{
    Vec v = velocity(p);
    float dy = GetProcessDeltaTime() * (scale * 10.0f);
    SetVelocity(collision(p), _mm_sub_ps(v.m, _mm_setr_ps(0, dy, 0, dy)));
    MoveAtCurrentVelocity(collision(p));
}

// @func 0x004c3240
void Unk_FallController::vf_58()
{
    float scale = m_pOwner->vf_1a0();
    if (!m_128) {
        CreateAction(1);
        void* mem = operator new(sizeof(Unk_14b9260));
        auto* update = new Unk_14b8d98(0xe77691e8, NULL, 0.2f, 0.2f, 0, false, false);
        auto* action = new (mem) Unk_14b9260(NULL);
        action->m_pUpdate = update;
        action->ValidatePointers();
        sub_07f4cd0(0, action);
        m_128 = true;
    }
    advance489(m_pOwner, scale);
}

// @func 0x004c33a0
bool Unk_FallController::vf_60() { return stateId(m_pOwner) == 0xcd1f769; }
// @func 0x004c33d0
void Unk_FallController::vf_68(bool active) { timestamp = active ? tick(m_pOwner) : uint32_t(-3000); }
// @func 0x004c3400
bool Unk_FallController::vf_70() { return int32_t(tick(m_pOwner) - timestamp) < 3000; }

// @func 0x004c3420
void Unk_FallController::vf_78()
{
    void* control = sub_07dcc00(m_pOwner);
    switch (sub_09cd890(sub_09fad80(control))) {
    case 0x9ea8121e: case 0xad370392: case 0xb5b9fbd5: case 0x105c8c29: case 0x1f48b8ff:
    case 0x3841e603: case 0x41614fdb: case 0x4bcc3f91: case 0x5d21a704: case 0x7a4963d6:
        return;
    }
    auto* layer = sub_09fa100(control, 0xa79e226a);
    if (layer && !at<uint8_t>(layer, 0x3d)) {
        auto* instance = sub_09fbd50(layer);
        if (instance) {
            float duration = sub_09b6c90(instance);
            sub_09c6e90((AnimLayer*)layer, (1.0f - instance->sub_09e2e50()) * duration, 2);
        }
    }
}

// @func 0x004c3540
void Unk_FallController::vf_80(float t)
{
    auto* layer = sub_09fa100(sub_07dcc00(m_pOwner), 0xa79e226a);
    if (layer && (!at<uint8_t>(layer, 0x3d) || slot<float>(layer, 0x10) > t))
        sub_09c6e90((AnimLayer*)layer, t, 1);
}

// @func 0x004c3e30
bool sub_04c3e30(Unk_FallController* c)
{
    float scale = c->m_pOwner->vf_1a0();
    if (stateId(c->m_pOwner) == 0xbe74a1c7)
        return true;
    if (stateId(c->m_pOwner) != 0x47c4be15)
        return false;
    float y = yPos(c->m_pOwner);
    float edgeY = sub_044cfb0(c->m_pOwner)->GetLocatorWs().m_pos.m[1];
    return 1.05f * scale > edgeY - y;
}

// @func 0x004c3f20
void Unk_FallMove::vf_00() {}
// @func 0x004c3f30
void Unk_FallMove::vf_08() {}
// @func 0x004c3f40
void Unk_FallMove::vf_10() {}

// @func 0x004c3f50
void Unk_FallMove::vf_18(Character* p)
{
    float scale = p->vf_1a0();
    Vec before = p->m_boundFrame.GetLocatorWs().m_pos;
    advance489(p, scale);
    __m128 q = p->m_boundFrame.GetLocatorWs().m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    __m128 axis = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0, 0, 1, 0));
    __m128 flat = _mm_blend_ps(_mm_setzero_ps(), velocity(p).m, 5);
    __m128 dir = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), axis);
    if (_mm_cvtss_f32(UnkV_Dot3(dir, axis)) < 0)
        dir = _mm_sub_ps(_mm_setzero_ps(), dir);
    Vec rot = p->m_boundFrame.GetLocatorWs().m_rot;
    Vec target = sub_0c6e0b0(dir);
    p->sub_07cded0(sub_0bf7c90(&at<Vec>(this, 0x10), rot, target, 10.0f, GetProcessDeltaTime()));
    Vec after = p->m_boundFrame.GetLocatorWs().m_pos;
    float dt = GetProcessDeltaTime();
    if (dt > 0) {
        __m128 v = _mm_mul_ps(_mm_sub_ps(after.m, before.m), UnkV_RecipNR(_mm_set1_ps(dt)));
        __m128 n = UnkV_Dot3(v, v);
        __m128 current = velocity(p).m;
        __m128 limit = UnkV_SafeSqrt(UnkV_Dot3(current, current));
        if (_mm_movemask_ps(_mm_cmplt_ps(limit, UnkV_SafeSqrt(n))) == 15)
            v = _mm_mul_ps(limit, UnkV_NormalizeOr(v, n, _mm_setzero_ps()));
        SetVelocity(collision(p), v);
    }
}

// @func 0x004c4300
void Unk_FallMove::vf_20() {}
// @func 0x004c4310
void Unk_FallMove::vf_28() {}

static Unk_StaticWord g_15ea8e0(0x70027340);
Unk_StateRecord g_15ea8e8, g_15ea908;
// @func 0x004c4320 sym=_GLOBAL__sub_I_tu_0489.cpp
static struct Init489
{
    Init489()
    {
        sub_001b9a0(&g_15ea8e8, "Player", "Fall", sub_04c1280, StringToStringId("Fall", true), 6);
        sub_001b9a0(&g_15ea908, "Player", "DiveFall", sub_04c12d0, StringToStringId("DiveFall", true), 6);
    }
} s_init489;


namespace {
inline __m128 axis489(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    __m128 a = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    return _mm_add_ps(_mm_add_ps(a, a), _mm_setr_ps(0, 0, 1, 0));
}

inline void orient489(Character* p)
{
    __m128 forward = axis489(p->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 flat = _mm_blend_ps(forward, _mm_setzero_ps(), 2);
    Vec axis = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_set_ss(1));
    Vec rot = p->m_boundFrame.GetLocatorWs().m_rot;
    Vec target = sub_0c6e230(axis, _mm_setr_ps(0, 1, 0, 0), true);
    float dt = GetProcessDeltaTime();
    p->sub_07cded0(sub_0cd19b0(rot, target, _mm_set1_ps(dt + dt)));
}

inline void camera489(Character* p, bool falling, float& time)
{
    void* cam = falling ? g_158ac60 : g_158ad80;
    uint64_t params = 0;
    sub_028c780(at<uint32_t>(p, 0x27d4), &cam, 0, &params, NULL);
    if (falling)
        time += GetProcessDeltaTime();
}
inline void* speech489(Character* p) { return (uint8_t*)part(p, 0x1080) + 0x128; }
inline void speak489(Character* p, uint32_t id)
{
    slot<void>(speech489(p), 0xb0, id, true, 0, 0);
}
inline bool allowed489() { return !g_15f5110[0x71] || sub_037cd90(); }
inline void end489(Character* p, bool notify)
{
    slot<void>(part(p, 0x10e8), 0x30, true);
    if (notify)
        slot<void>(part(p, 0x10e8), 0x130, 0xdf95da88u);
    slot<void>(p, 0x9f0);
}

inline bool timeout489(Character* p, float elapsed, float scale)
{
    if (elapsed > 5.0f && !sub_0a7f180(p, 0x4f875693) && allowed489()) {
        end489(p, true);
        return true;
    }
    if (slot<bool>(p, 0x6c0) && sub_0c1a3d0(g_1a999a0, scale * 1.6f + yPos(p)) &&
        !sub_0a7f180(p, 0x4f875693) && allowed489()) {
        end489(p, false);
        return true;
    }
    return false;
}

inline bool inAir489(Character* p, float time)
{
    if (slot<bool>(part(p, 0x10d8), 0x60))
        return true;
    if (!slot<bool>(part(p, 0x10d8), 0x48))
        return false;
    return !slot<bool>(p, 0x6c0) || (!(time > 2.0f) && !at<uint8_t>(p, 0x1f92));
}

inline void checkHeight489(Character* p)
{
    float y = at<float>(p, 0x1070);
    float delta = y - slot<float>(part(p, 0x1138), 0x140);
    if (delta > slot<float>(part(p, 0x1138), 0x150))
        end489(p, true);
    else
        sub_04b0b80(p);
}

inline void landed489(Character* p)
{
    if (slot<uint32_t>(speech489(p), 0x88) == 0xfcbd0223)
        speak489(p, 0xf87536b9);
    slot<void>(part(p, 0x10b0), 0x58, 0.2f);
    void* ctrl = part(p, 0x10d8);
    auto fn = (void (*)(void*, const Vec*, float))(*(void***)ctrl)[8];
    auto* pad = &at<Unk_PlayerJoypad>(p, 0x1cb0);
    float amount = sub_07be490(pad, 0);
    Vec dir = sub_07be3d0(pad, 0);
    fn(ctrl, &dir, amount);
    uint32_t id = slot<bool>(p, 0x668) ? 0xae1d01eb : 0x71c89c0a;
    Vec pos = p->m_boundFrame.GetLocatorWs().m_pos;
    int type = slot<uint8_t>(p, 0x6a8);
    sub_01d0bb0(id, &pos, p, type, slot<float>(p, 0x940));
}

inline Vec down489(Character* p)
{
    __m128 axis = axis489(p->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 down = _mm_setr_ps(0, -1, 0, -1);
    __m128 dir = _mm_add_ps(_mm_mul_ps(axis, _mm_set1_ps(0.2f)), down);
    return UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), down);
}

inline void contact489(Character* p)
{
    if (slot<bool>(p, 0x6c0) || !at<uint8_t>(p, 0x1f92))
        return;
    auto* obj = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p, 0x1fe0), at<uint32_t>(p, 0x1fe8));
    if (!obj || !slot<bool>(obj, 0x558))
        return;
    float y = yPos(p);
    auto& other = at<BoundFrame>(obj, 0xd0);
    if (!(other.GetLocatorWs().m_pos.m[1] - 0.2f < y))
        return;
    Vec dir = down489(p);
    sub_04cd0e0(obj, p->m_boundFrame.GetLocatorWs().m_pos, &dir, 1.0f);
    Vec pos = other.GetLocatorWs().m_pos;
    __m128 delta = _mm_sub_ps(pos.m, p->m_boundFrame.GetLocatorWs().m_pos.m);
    delta = _mm_blend_ps(delta, _mm_setzero_ps(), 2);
    Vec flat = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setzero_ps());
    slot<void>(obj, 0x5b0, &flat, true, 5.0f);
}
}

// @func 0x004c15b0
void Unk_FallState::Update()
{
    auto* p = (Character*)m_pOwner;
    float scale = p->vf_1a0();
    elapsed += GetProcessDeltaTime();
    bool special = slot<bool>(p, 0x6c0);
    orient489(p);
    slot<void>(part(p, 0x10d8), 0x50, false);
    float start = at<float>(p, 0x1070);
    float drop = start - yPos(p);
    bool extra = slot<bool>(part(p, 0x10d8), 0x70);
    float threshold = at<float>(g_15f5110, 0x144);
    bool large = drop > threshold + (extra ? 1.0f : 0.0f);
    bool offline = !g_15dee08[0x32];
    float adjusted = drop - 1.75f;
    bool falling = large && offline && !(adjusted > threshold);
    camera489(p, special || falling, time);
    if (!special && !m_20 && falling) {
        speak489(p, 0xfcbd0223);
        m_20 = true;
    }
    if (timeout489(p, elapsed, scale))
        return sub_054ca70(this);
    if (!inAir489(p, time)) {
        if ((special || (large && offline)) && part(p, 0x10e8) && allowed489()) {
            if (!sub_0a7f180(p, 0x4f875693))
                end489(p, true);
        } else {
            landed489(p);
            void* ctrl = part(p, 0x11a0);
            if (slot<void*>(ctrl, 0x40) && (at<uint8_t>(slot<void*>(part(p, 0x11a0), 0x40), 0x519) & 16))
                slot<void>(p, 0xad8);
            else
                sub_04b1590(p);
            Vec dir = down489(p);
            sub_04ccf20(p->m_boundFrame.GetLocatorWs().m_pos, p, &dir);
        }
        return sub_054ca70(this);
    }
    contact489(p);
    if (!special) {
        void* obj = part(p, 0x1138);
        if (slot<float>(obj, 0x148, yPos(p)) > 0.8f && !slot<bool>(part(p, 0x1138), 0x108)) {
            checkHeight489(p);
            return sub_054ca70(this);
        }
        if (!(adjusted > threshold) && at<int32_t>(sub_0a74fc0(), 0x10) > at<int32_t>(p, 0x2480) &&
            !(at<uint8_t>(p, 0x40) & 4)) {
            bool enabled = at<uint8_t>(g_156a488, 0x352d) || sub_0a7f1b0(p, 0x5ec9a3e7);
            bool delay = sub_0a7f1b0(p, 0xe1939f43) || sub_0a7f1b0(p, 0xf60bc7de);
            if (enabled && !(delay && 0.2f > elapsed)) {
                if (m_21)
                    slot<void>(part(p, 0x10e0), 0x58, p, &frame);
                if (slot<bool>(part(p, 0x10e0), 0x30)) {
                    slot<void>(p, 0xa30);
                    return sub_054ca70(this);
                }
            }
        }
    }
    void* mode = (uint8_t*)p + 0x2528;
    sub_0473160(mode, sub_04b14c0(p), false);
    sub_04724c0(mode, sub_0472860(mode));
    sub_04a5c90(p, true);
    sub_054ca70(this);
}

// @func 0x004c2460
void Unk_DiveFallState::Update()
{
    auto* p = (Character*)m_pOwner;
    float scale = p->vf_1a0();
    elapsed += GetProcessDeltaTime();
    bool special = slot<bool>(p, 0x6c0);
    orient489(p);
    slot<void>(part(p, 0x10d8), 0x58);
    float start = at<float>(p, 0x1070);
    float drop = start - yPos(p);
    float threshold = at<float>(g_15f5110, 0x144);
    bool falling = special || drop > threshold;
    camera489(p, falling, time);
    if (!special && !m_20 && drop > threshold) {
        speak489(p, 0xfcbd0223);
        m_20 = true;
    }
    if (timeout489(p, elapsed, scale))
        return sub_054ca70(this);
    if (inAir489(p, time)) {
        if (!special && slot<bool>(part(p, 0x1138), 0xf8, 0.8f) && !slot<bool>(part(p, 0x1138), 0x108))
            checkHeight489(p);
        else
            sub_04a5c90(p, true);
    } else if (falling && part(p, 0x10e8) && allowed489()) {
        if (!sub_0a7f180(p, 0x4f875693))
            end489(p, true);
    } else {
        landed489(p);
        sub_04b1590(p);
    }
    sub_054ca70(this);
}

namespace {
struct FallSetting {
    float minDrop, maxDrop, low, high;
    uint32_t effect, normal, forward, back;
    bool useAlternate, uncapped;
    const FallSetting* next;
};
static_assert(__builtin_offsetof(FallSetting, next) == 0x28, "fall settings chain");

void fadeLanding(AnimLayer* layer, float start, float duration)
{
    Unk_AnimFadeParams params;
    params.m_a0 = start;
    params.m_a4 = params.m_a8 = duration;
    params.m_c8 = 1;
    params.m_hasApRef = params.m_c9_9 = 0;
    sub_09cd0d0((Unk_AnimStateLayer*)layer, 0x855bd89a, &params);
}
}

// @func 0x004c35b0
void sub_04c35b0(Unk_FallController* c, BoundFrame frame, bool clear)
{
    c->m_pOwner->vf_1a0();
    Vec v = velocity(c->m_pOwner);
    __m128 axis = axis489(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot.m);
    float forward = _mm_cvtss_f32(UnkV_Dot3(axis, v.m));
    float initial = at<float>(c->m_pOwner, 0x1070);
    float drop = initial - yPos(c->m_pOwner);
    drop = drop > 0 ? drop : 0;
    if (c->vf_70()) {
        float limit = at<float>(g_15f5110, 0x144) - 0.05f;
        drop = drop < limit ? drop : limit;
    }
    const auto* s = (const FallSetting*)LookupPointer(g_15dee08[0x32] ? 0x6577007e : 0x8172d4c7);
    uint32_t anim = clear ? 0xb5b9fbd5 : 0x7a4963d6;
    uint32_t effect = 0x33e3168b;
    void* clip = NULL;
    if (s) {
        while (s->next && !(drop >= s->minDrop && drop < s->maxDrop))
            s = s->next;
        slot<bool>(c->m_pOwner, 0x6c0);
        // 0x4c37ee subtracts the lower bound from itself, including at the boundary.
        float t = (drop - s->minDrop) / (s->minDrop - s->minDrop);
        t = t > 0 ? t : 0;
        t = t < 1 ? t : 1;
        int value = (int)((1 - t) * s->low + t * s->high);
        if (!s->uncapped) {
            int cap = slot<int>(part(c->m_pOwner, 0x3e8), 0xb0) - 1;
            if (value > cap)
                value = cap;
        }
        alignas(16) uint8_t rec[0x880];
        sub_003c350(rec, 7);
        Character* p = c->m_pOwner;
        auto* sender = p ? p->m_pHandle : NULL;
        uint32_t id = p ? at<uint32_t>(p, 0x8c) : 0;
        at<Unk_ProcessHandleRec*>(rec, 8) = sender;
        at<uint32_t>(rec, 0x10) = id;
        at<int>(rec, 0xb0) = value;
        rec[0x878] &= 0xfd;
        sub_003c800(rec, sender, id);
        if (slot<bool>(c->m_pOwner, 0x6c0) || slot<bool>(c->m_pOwner, 0x6c8)) {
            sub_003c7e0(rec);
            return;
        }
        effect = s->effect;
        anim = !clear ? s->normal : forward > 0 ? s->forward : s->back;
        if (g_15f5110[0xb6] && s->useAlternate && slot<bool>(g_156a488, 0x50))
            anim = 0x105c8c29;
        Unk_AnimTrack track = sub_0588dc0(c->m_pOwner, anim, NULL, NULL);
        clip = part(&track, 0x10);
        if (!clip) {
            sub_0776d40(&g_1642b90, "Player: cannot find land anim '%s'  using idle state instead\n", "");
            anim = s->normal;
        }
        sub_003c7e0(rec);
    }
    bool small = drop < 0.25f;
    if (!small && effect)
        sub_084b110(at<int>(c->m_pOwner, 0x27d4), effect, false, 1, -1);
    c->CreateAction(2);
    auto* update = small
        ? new Unk_14b8d98(forward > 0 ? 0x9c07ca40 : 0x18b42c6c, NULL, 0.4f, 0.4f, 0, false, false)
        : new Unk_14b8d98(anim, &frame, g_1520260, 0, 0, false, false);
    void* mem = operator new(sizeof(Unk_14b9260));
    auto* action = new (mem) Unk_14b9260(new void**(vt_014b92d0 + 2));
    action->m_pUpdate = update;
    action->ValidatePointers();
    c->sub_07f4cd0(0, action);
    if (!small && clip && g_1520264) {
        void* control = sub_07dcc00(c->m_pOwner);
        at<uint32_t>(sub_09f9630(control), 0x128) = at<uint32_t>(clip, 0x18);
        auto* layer = (AnimLayer*)sub_09fa100(control, 0xa79e226a);
        if (layer) {
            sub_09c6ed0(layer);
            at<uint8_t>(layer, 0x4e8) = 1;
            sub_09f5120(layer, 1, g_1520260 * 2, 1);
            fadeLanding(layer, 0, g_1520260);
        } else {
            layer = sub_09f9540(control, 0xa79e226a, 1, 15);
            at<uint8_t>(layer, 0x3e) = 1;
            at<void(*)()>(layer, 0x520) = sub_0a1bcc0;
            at<void(*)()>(layer, 0x528) = sub_0a1bd10;
            fadeLanding(layer, 1, 0);
            sub_09f5120(layer, 1, g_1520260 * 2, 1);
        }
    }
    float y = yPos(c->m_pOwner);
    at<float>(c->m_pOwner, 0x1070) = y;
}
