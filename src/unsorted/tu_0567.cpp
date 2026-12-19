// TU 567, 0x585680..0x588d8b, 59 functions. Reconstruction by player10.
// No source-path string. Between player-jump-target-finder.cpp and
// player-climb-jumps-new.cpp. The factory table at 0x588d40 identifies
// five related jumps. [I] Layout from 0x585880 and slot +0x30 (0x585cc0).
#include "unk/player-basic-jumps.h"
#include "unk/player-fall.h"
#include "unk/game-ai.h"
#include "unk/player-climb-jumps.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/corelib-memory.h"

inline void* operator new(size_t, void* p) { return p; }

uint32_t g_15f7848;
Unk_PlayerJump *g_15f7850, *g_15f7858, *g_15f7868, *g_15f7870, *g_15f7878;

using Vec = Unk_Vec4;
using Ctrl = Unk_JumpController;
struct Unk_14bfd50 {
    Unk_14bf908* base() { return (Unk_14bf908*)this; }
    const uintptr_t* table;
    uint8_t pad_08[0x18];
    Unk_JumpChoice564* choice;
    uint8_t pad_28[8];
    Vec origin, direction, rotation;
    bool m_60, m_61, m_62;
    float m_64;
    Unk_JumpMotion motion;
    Vec target;
    RigidBodyHandle body;
    uint32_t overlay;
};
using Jump = Unk_14bfd50;
static_assert(offsetof(Jump, motion) == 0x70 && offsetof(Jump, overlay) == 0xf0, "jump layout");

template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class T> static inline T slot(void* p, int offset)
{
    return (T)at<const uintptr_t*>(p, 0)[offset / 8];
}

static inline BoundFrame& frame(Character* p) { return at<BoundFrame>(p, 0xd0); }
static inline Unk_NdPlayerCollision* collision(Character* p) { return &at<Unk_NdPlayerCollision>(p, 0x1e30); }
static inline float scale(Character* p) { return slot<float (*)(Character*)>(p, 0x1a0)(p); }
static inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 2); }
static inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); }
static inline float length3(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
// Q14: the same length with the swapped pair added as `vaddps x, swapped, t`.
static inline float length3P(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v, v))); }
static inline __m128 forward(__m128 q)
{
    float yz = q[1]*q[2] - q[3]*q[0];
    __m128 v = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], yz, 0.0f - (q[0]*q[0] + q[1]*q[1]), yz);
    return v + v + _mm_setr_ps(0, 0, 1, 0);
}

static inline Jump* allocateJump(size_t size, int kind, const char* name, const uintptr_t* table)
{
    Jump* jump = (Jump*)operator new(size);
    sub_057ed40(jump, kind, name);
    jump->table = table + 2;
    jump->motion.vptr = (void*)(vt_14c3720 + 2);
    jump->motion.start = 0;
    jump->motion.rate = 0;
    jump->body.m_pBody = NULL;
    jump->body.m_id = 0;
    return jump;
}

// Same allocation for the jumps whose table is stored after the members (WillGrab, Dive,
// Melee, Truck), as their image does [V 0x5889d0, 0x588af0].
static inline Jump* allocateJumpTableLast(size_t size, int kind, const char* name, const uintptr_t* table)
{
    Jump* jump = (Jump*)operator new(size);
    sub_057ed40(jump, kind, name);
    jump->motion.vptr = (void*)(vt_14c3720 + 2);
    jump->motion.start = 0;
    jump->motion.rate = 0;
    jump->body.m_pBody = NULL;
    jump->body.m_id = 0;
    jump->table = table + 2;
    return jump;
}

static inline void addAction(Ctrl* ctrl, bool flag, uint32_t id, const BoundFrame* ref, float in, float out)
{
    void* memory = operator new(sizeof(Unk_14b9260));
    auto* update = id ? new Unk_14b8d98(id, ref, in, out, 0, false, false) : NULL;
    auto* move = new Unk_14b9008;
    auto* action = new (memory) Unk_14b9260(move);
    move->m_08 = flag;
    action->m_pUpdate = update;
    action->ValidatePointers();
    ctrl->sub_07f4cd0(0, action);
}

static inline float downwardProbe(const Vec* origin, const Vec* dir, Unk_ProbeResult* result,
                                  float height, float distance, float drop)
{
    Vec start(origin->m + _mm_setr_ps(0, height, 0, height) + dir->m * _mm_set1_ps(distance));
    Vec end(start.m + _mm_setr_ps(0, -drop, 0, -drop));
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter = {0x1000da};
    Vec delta(end.m - start.m);
    return _SimpleProbe(&start, &delta, result, &filter, 0.2f, false, 0, 0);
}

// @func 0x00585680
bool sub_0585680(const Vec* origin, const Vec* dir)
{
    struct { Unk_ProbeResult result; uint32_t field_50; } probe;
    auto& result = probe.result;
    probe.field_50 = 0;
    result.pad_4c = 0;
    result.m_hBody.pad_0c = 0;
    result.m_normal = _mm_setzero_ps();
    result.m_surface = 0;
    result.m_t = -1;
    result.m_hRec = NULL;
    result.m_hPid = 0;
    return downwardProbe(origin, dir, &result, 0.75f, 2.50521755f, 1.5f) < 0 ||
           downwardProbe(origin, dir, &result, 1.25f, 3.50521755f, 2.0f) < 0 ||
           result.m_normal.m[1] < 0.5f;
}

// @func 0x00585880
Unk_PlayerJump* sub_0585880()
{
    return g_15f7850 = (Unk_PlayerJump*)allocateJump(0x100, 1, "BasicJump", vt_14bfd50);
}

// @func 0x00585910
void sub_0585910(Jump*) {}

// @func 0x00585920
void sub_0585920(Jump* jump)
{
    sub_0c81050(jump);
}

// @func 0x00585930
void sub_0585930(Jump* jump, Ctrl* ctrl, float stick)
{
    float limit = at<float>(g_15f5110, 0x40);
    RigidBody* body = jump->body.ToBody();
    if (!(limit > 10000.0f) || body) {
        Character* p = ctrl->m_pOwner;
        auto bind = slot<void (*)(Character*, RigidBody*)>(p, 0x1a8);
        bind(p, jump->body.ToBody());
        auto* c = collision(ctrl->m_pOwner);
        RigidBodyHandle h;
        sub_0a6dec0(&h, jump->body.ToBody());
        c->sub_07f5a10(h);
    }
    Character* p = ctrl->m_pOwner;
    if (!jump->m_61 || at<float>(p, 0x1e94) >= 0)
        at<bool>(p, 0x226c) = false;
    if (sub_059c530(p) == 0x7a92466e && !jump->m_61) {
        jump->m_60 = false;
        jump->m_61 = true;
        ctrl->CreateAction(1);
        addAction(ctrl, true, 0, NULL, 0, 0);
        Vec velocity = slot<Vec (*)(Jump*, Ctrl*)>(jump, 0x170)(jump, ctrl);
        float gravity = scale(ctrl->m_pOwner) * 10.0f;
        Vec start = jump->origin;
        sub_059d8b0(&jump->motion, start, velocity, gravity);
    }
    if (jump->m_60) {
        void* state = at<void*>(ctrl->m_pOwner, 0x1180);
        if (slot<bool (*)(void*)>(state, 0x98)(state)) {
            state = at<void*>(ctrl->m_pOwner, 0x1180);
            slot<void (*)(void*, bool)>(state, 0xb8)(state, true);
        }
    }
    if (jump->m_61) {
        frame(ctrl->m_pOwner).GetLocatorWs();
        float t = sub_059c4d0(ctrl->m_pOwner);
        if (t > 0.1f && !jump->choice)
            sub_057edd0(jump->base(), ctrl, &jump->direction, jump->m_62, jump->m_64);
        else if (jump->choice && slot<bool (*)(void*, Ctrl*)>(jump->choice, 0x28)(jump->choice, ctrl))
            slot<void (*)(Ctrl*, bool)>(ctrl, 0xb0)(ctrl, true);
        // The comparison flags for this ID are overwritten by the time test.
        (void)(jump->overlay == sub_04b0050("jump-high"));
        if (t > 0.9f && !jump->choice)
            slot<void (*)(Ctrl*, bool)>(ctrl, 0xb0)(ctrl, true);
    }
    jump->m_64 = stick;
    p = ctrl->m_pOwner;
    Vec rotation = frame(p).GetLocatorWs().m_rot;
    Vec amount(_mm_set1_ps(GetProcessDeltaTime() * 5.0f));
    p->sub_07cded0(sub_0cd19b0(rotation, jump->rotation, amount));
}

// @func 0x00585cb0
void sub_0585cb0(Jump*, Ctrl*) {}

static inline void* targetData(Ctrl* ctrl)
{
    return slot<void* (*)(Ctrl*, int)>(ctrl, 0x178)(ctrl, 0);
}

// @func 0x00585cc0
bool sub_0585cc0(Jump* jump, Ctrl* ctrl, const Vec& position, Vec* dir, void**, float stick)
{
    if (stick == 0 || sub_0473030(&at<Unk_PlayerMoveMode>(ctrl->m_pOwner, 0x2528)))
        return false;
    bool special = sub_0a7f180(ctrl->m_pOwner, 0x1d5fb978);
    if (special) {
        void* state = at<void*>(ctrl->m_pOwner, 0x1150);
        Vec facing = slot<Vec (*)(void*)>(state, 0x68)(state);
        if (dot(dir->m, facing.m) < 0)
            return false;
    }
    scale(ctrl->m_pOwner);
    jump->direction = flat(dir->m);
    __m128 fallback = forward(frame(ctrl->m_pOwner).GetLocatorWs().m_rot.m);
    __m128 v = jump->direction.m;
    jump->direction = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
    jump->m_62 = at<bool>(targetData(ctrl), 0x60);
    RigidBody* body = at<RigidBodyHandle>(targetData(ctrl), 0x50).ToBody();
    jump->target = at<Vec>(targetData(ctrl), 0x40);
    void* data = targetData(ctrl);
    jump->overlay = slot<uint32_t (*)(void*)>(data, 0x18)(data);
    if (jump->m_62) {
        __m128 delta = flat(jump->target.m - position.m);
        jump->direction = UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_set_ss(1));
    }
    sub_0a6dec0(&jump->body, body);
    jump->origin = position;
    if (!special) {
        if (jump->overlay == sub_04b0050("jump-flat"))
            return false;
        if (at<bool>(targetData(ctrl), 0x6d) && !jump->m_62)
            return false;
        if (at<bool>(targetData(ctrl), 0x480)) {
            jump->direction = at<Vec>(targetData(ctrl), 0x390);
            jump->origin = at<Vec>(targetData(ctrl), 0x3a0);
            sub_0a6dec0(&jump->body, NULL);
            return true;
        }
        if (!jump->m_62)
            return false;
    }
    return !at<bool>(targetData(ctrl), 0x6d);
}

static inline void notifyProcess(Process* p, uint32_t message)
{
    Unk_BoxedValue result, args[4];
    for (auto& arg : args) {
        arg.m_value = 0;
        arg.m_type = 0;
    }
    sub_0a71ca0(&result, NULL, 0, message, p ? p->m_pHandle : NULL, p ? p->field_8c : 0,
                args, args + 1, args + 2, args + 3);
}
void sub_0586650(Jump*);

// @func 0x00586090
void sub_0586090(Jump* jump, Ctrl* ctrl)
{
    sub_0586650(jump);
    Character* p = ctrl->m_pOwner;
    sub_09fa7a0(sub_07dcc00(p));
    at<Unk_AnimOverlays*>(sub_07dcc00(p), 0x48)->sub_09ee180(jump->overlay, false);
    __m128 v = flat(jump->direction.m);
    __m128 fallback = forward(frame(ctrl->m_pOwner).GetLocatorWs().m_rot.m);
    Vec dir(UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback));
    jump->rotation = sub_0c6e230(dir, _mm_setr_ps(0, 1, 0, 0), true);
    sub_059c550(ctrl->m_pOwner);
    jump->m_60 = true;
    jump->m_61 = false;
    slot<void (*)(Jump*, Ctrl*)>(jump, 0x158)(jump, ctrl);
    at<bool>(ctrl->m_pOwner, 0x226c) = false;
    if (ctrl->m_pOwner->sub_07cdf20())
        notifyProcess(sub_0a6c2d0(ctrl->m_pOwner->sub_07cdf20()), 0x380e50b8);
    jump->base()->Unk_14bf908::vf_40(ctrl);
}

// @func 0x00586320
bool sub_0586320(Jump*) { return false; }

// @func 0x00586330
bool sub_0586330(Jump*) { return false; }

// @func 0x00586340
bool sub_0586340(Jump* jump, void** out)
{
    // Q14: result and flag set in the branch, as the image keeps a separate flag register.
    RigidBody* body = jump->body.ToBody();
    void* p = NULL;
    bool ok = false;
    if (body) {
        p = sub_0a6c2d0(body);
        ok = true;
    }
    *out = p;
    return ok;
}

// @func 0x00586380
void sub_0586380(Jump*, Ctrl*, const Vec&, Vec*, void**, float) {}

// @func 0x00586390
void sub_0586390(Jump* jump, Ctrl* ctrl)
{
    Character* player = ctrl->m_pOwner;
    uint32_t id = length3P(at<Vec>(player, 0x1e90).m) > 2.0f ? 0x0d00228c : 0x47b1dcb8;
    if (sub_0a7f180(player, 0x5ec9a3e7))
        id = 0x7a92466e;
    ctrl->CreateAction(0);
    BoundFrame ref(frame(ctrl->m_pOwner));
    ref.sub_0a7c0a0(jump->rotation);
    ref.sub_0a7c000(jump->origin);
    addAction(ctrl, true, id, &ref, 0.2f, 0);
}

// @func 0x00586540
void sub_0586540(Jump*, const Vec& delta, Ctrl* ctrl)
{
    if (GetProcessDeltaTime() > 0) {
        frame(ctrl->m_pOwner).GetLocatorWs();
        SetVelocityFromDelta(collision(ctrl->m_pOwner), delta);
    }
    MoveAtCurrentVelocity(collision(ctrl->m_pOwner));   // unconditional [V 0x58658d]
}

// @func 0x005865b0
bool sub_05865b0(Jump* jump)
{
    return jump->choice && slot<bool (*)(void*)>(jump->choice, 0x50)(jump->choice);
}

// @func 0x005865d0
Vec sub_05865d0(Jump* jump, Ctrl* ctrl)
{
    float factor = at<float>(g_15f5110, 0x12c);
    __m128 v = jump->direction.m * _mm_set1_ps(2.478f) * _mm_set1_ps(factor);
    v[1] = factor * 3.614f;
    return v * _mm_set1_ps(scale(ctrl->m_pOwner));
}

// @func 0x00586650
void sub_0586650(Jump* jump)
{
    RigidBody* body = jump->body.ToBody();
    if (body && sub_0a6c2d0(body))
        notifyProcess(sub_0a6c2d0(body), 0x68ca61f4);
}

static inline Unk_CastJob* castJob(Jump* jump)
{
    return (Unk_CastJob*)((uint8_t*)jump + 0x180);
}
static inline Process* resolve(Jump* jump, int offset)
{
    auto& h = at<Unk_ProcessHandle>(jump, offset);
    return Unk_ProcessFromHandle(h);
}

// @func 0x00586720
Unk_PlayerJump* sub_0586720()
{
    auto* p = allocateJumpTableLast(0x250, 7, "MeleeJump", vt_14bfed8);
    for (int offset = 0xf8; offset <= 0x108; offset += 0x10) {
        auto& handle = at<Unk_ProcessHandle>(p, offset);
        handle.m_pRec = NULL;
        handle.m_id = 0;
    }
    new (&at<BoundFrame>(p, 0x120)) BoundFrame;
    sub_0936f00(castJob(p));
    return g_15f7858 = (Unk_PlayerJump*)p;
}

// @func 0x005867f0
void sub_05867f0(Jump* jump)
{
    jump->table = vt_14bfed8 + 2;
    sub_0927c10(castJob(jump));
}

// @func 0x00586810
void sub_0586810(Jump* jump)
{
    sub_05867f0(jump);
    sub_0c81050(jump);
}

// @func 0x00586850
bool sub_0586850(Jump*, Ctrl*, const Vec&, Vec*, void**, float) { return false; }

// Shared request layout also used by TU 570.
static_assert(offsetof(Unk_Request598, flag) == 0x3e0, "request flag");

// @func 0x00586860
void sub_0586860(Jump* jump, Ctrl* ctrl)
{
    sub_0586090(jump, ctrl);
    alignas(16) uint8_t storage[sizeof(Unk_Request598)];
    __builtin_memset(storage, 0, 25);
    auto* request = new (storage) Unk_Request598;
    request->player = ctrl->m_pOwner;
    request->target = resolve(jump, 0xf8);
    Unk_Action598 result;
    sub_05e98b0(&result, request, sub_05ec450(0xdd32105d, NULL, NULL));
    if (result.record)
        sub_05dfc70(&result);
}

// @func 0x00586990
bool sub_0586990(Jump*) { return true; }

// @func 0x005869a0
void sub_05869a0(Jump* jump, Process** target, Locator* loc)
{
    *target = resolve(jump, 0xf8);
    *loc = at<BoundFrame>(jump, 0x120).GetLocatorWs();
}

Character* sub_0587be0(Jump*, Character*, const Vec*, const Vec*);
Vec sub_0587f20(Jump*, Ctrl*, const Vec*, const Vec*);

static inline __m128 lengthXZ(__m128 v)
{
    __m128 sq = v * v;
    return UnkV_SafeSqrt(UnkV_Splat0(sq) + UnkV_Splat2(sq));
}
static inline __m128 unitXZ(__m128 v, __m128 fallback)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
// INFERRED: builds a locator from references (the position is read after the
// rotation call).
static inline Locator locatorOf(const Vec& pos, const Vec& rot) { return Locator(pos.m, rot.m); }
// Q14: unitXZ with the swapped pair added as `vaddps x, swapped, t`.
static inline __m128 unitXZP(__m128 v, __m128 fallback)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), fallback);
}

// [I] Shared flight calculation at 0x586cc1, 0x5875e4 and 0x5878f0.
// The original leaves a zero travel time unguarded. Constrain the launch
// speed in Y and recompute the horizontal speed if the constraint binds.
static inline __m128 flightVelocity(__m128 delta)
{
    __m128 distance = lengthXZ(delta);
    __m128 dir = unitXZ(delta, _mm_setr_ps(0, 0, 1, 0));
    __m128 t = UnkV_RecipNR(_mm_set1_ps(2.478f)) * distance;
    __m128 invTime = UnkV_RecipNR(t);
    __m128 dy = UnkV_Splat1(delta);
    __m128 vy = (dy + t * (t * _mm_set1_ps(5))) * invTime;
    if (vy[0] < 1.0f) {
        vy = _mm_set1_ps(1);
        __m128 root = UnkV_SafeSqrt(vy - dy * _mm_set1_ps(20));
        invTime = UnkV_RecipNR(UnkV_RecipNR(_mm_set1_ps(10)) * (root + vy));
    }
    return _mm_blend_ps(dir * (distance * invTime), vy, 2);
}

// @func 0x00586a70
void sub_0586a70(Jump* jump, Ctrl* ctrl, const Vec& position, Vec* dir, void**, float)
{
    auto* job = castJob(jump);
    if (sub_0937210(job))
        sub_0937230(job);
    float s = scale(ctrl->m_pOwner);
    jump->direction = flat(dir->m);
    __m128 fallback = forward(frame(ctrl->m_pOwner).GetLocatorWs().m_rot.m);
    __m128 v = jump->direction.m;
    jump->direction = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
    Character* target = sub_0587be0(jump, ctrl->m_pOwner, &position, &jump->direction);
    auto& h = at<Unk_ProcessHandle>(jump, 0x108);
    h.m_pRec = NULL;
    h.m_id = 0;
    if (!target)
        return;

    __m128 point = frame(target).GetLocatorWs().m_pos.m;
    h.m_pRec = target->m_pHandle;
    h.m_id = target->field_8c;
    __m128 origin = position.m;
    __m128 approach = unitXZ(point - origin, _mm_set_ss(1));
    __m128 end = point - approach;
    __m128 velocity = flightVelocity(end - origin);
    __m128 peak = UnkV_Splat1(velocity) * UnkV_RecipNR(_mm_set1_ps(10));
    __m128 duration = lengthXZ(origin - end) * UnkV_RecipNR(lengthXZ(velocity));
    __m128 mid = UnkV_RecipNR(_mm_set1_ps(2)) * (peak + duration);
    __m128 offset = _mm_set1_ps(s) * _mm_setr_ps(0, 1, 0, 1);
    __m128 gravity = _mm_setr_ps(0, -5, 0, -5);
    __m128 start = approach * _mm_set1_ps(0.5f) + (offset + origin);
    Vec points[4] = {start, peak * peak * gravity + (velocity * peak + start),
                     (start + velocity * mid) + mid * mid * gravity, offset + end};
    sub_0936fc0(job, 3, 1, 0x1000, 7, NULL, 0);
    for (int i = 0; i < 3; ++i) {
        sub_0937240(job, i, points + i, points + i + 1);
        sub_09372b0(job, i, s * 0.5f);
        Unk_ProcessHandle ignore = {};
        sub_09373f0(job, i, 0x10001a, 0, &ignore);
    }
}


// @func 0x00587150
void sub_0587150(Jump* jump, float)
{
    if (resolve(jump, 0x108))
        sub_09370e0(castJob(jump), "", 0, "", 3);
}

// @func 0x00587200
Process* sub_0587200(Jump* jump)
{
    auto* job = castJob(jump);
    if (!resolve(jump, 0x108) || !sub_0937210(job))
        return NULL;
    sub_0927f80(job);
    for (int i = 0; i != 3; ++i)
        if (sub_0937810(job, i, 0))
            return NULL;
    return resolve(jump, 0x108);
}

// @func 0x00587390
void sub_0587390(Jump* jump, Ctrl* ctrl)
{
    uint32_t id = length3(at<Vec>(ctrl->m_pOwner, 0x1e90).m) > 2.0f ? 0x0d00228c : 0x6d931979;
    if (resolve(jump, 0xf8)) {
        auto* target = (Character*)resolve(jump, 0xf8);
        Vec end = frame(target).GetLocatorWs().m_pos;
        Vec origin = frame(ctrl->m_pOwner).GetLocatorWs().m_pos;
        __m128 approach = unitXZ(end.m - origin.m, _mm_set_ss(1));
        __m128 velocity = flightVelocity(end.m - approach - origin.m);
        float speed = lengthXZ(velocity)[0] / 4.32f;
        speed = speed > 0.1f ? speed : 0.1f;
        speed = speed < 1.0f ? speed : 1.0f;
        void* anim = sub_09fa7a0(sub_07dcc00(ctrl->m_pOwner));
        at<float>(anim, 0x7c) = 1;
        at<float>(anim, 0x80) = speed;
    }
    ctrl->CreateAction(0);
    void* memory = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(id, NULL, 0.2f, 0, 0, false, false);
    void* move = operator new(0x20);
    at<const uintptr_t*>(move, 0) = vt_14b9108 + 2;
    at<bool>(move, 8) = true;
    at<Vec>(move, 0x10) = jump->rotation;
    auto* action = new (memory) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    ctrl->sub_07f4cd0(0, action);
}

// @func 0x005878f0
Vec sub_05878f0(Jump* jump, Ctrl* ctrl)
{
    jump->origin = frame(ctrl->m_pOwner).GetLocatorWs().m_pos;
    Vec end = sub_0587f20(jump, ctrl, &jump->origin, &jump->target);
    __m128 velocity = flightVelocity(end.m - jump->origin.m);
    return _mm_set1_ps(scale(ctrl->m_pOwner)) * velocity;
}



// @func 0x00587b50
Process* sub_0587b50(Jump* jump)
{
    return resolve(jump, 0xf8);
}

// @func 0x00587be0
Character* sub_0587be0(Jump*, Character* player, const Vec* origin, const Vec* direction)
{
    Unk_NpcManagerAccess access;
    Character* best = NULL;
    float bestScore = __FLT_MAX__;
    for (uint32_t i = 0; i < access.m_pMgr->m_numNpc; ++i) {
        auto* candidate = (Character*)sub_00c9250(access.m_pMgr, i);
        if (!g_1645f10.sub_07ce550(at<uint8_t>(candidate, 0x178), at<uint8_t>(player, 0x178)) ||
            slot<bool (*)(Character*)>(candidate, 0x6c0)(candidate))
            continue;
        Vec point = frame(candidate).GetLocatorWs().m_pos;
        __m128 d = point.m - origin->m;
        __m128 distance = lengthXZ(d);
        if (distance[0] < 2.0f || d[1] > -2.5f || d[1] < -at<float>(g_15f5110, 0x144))
            continue;
        __m128 t = _mm_max_ps(distance - _mm_set1_ps(1.5f), _mm_setzero_ps()) *
                   UnkV_RecipNR(_mm_set1_ps(2.478f));
        __m128 y = UnkV_Splat1(origin->m) + t * _mm_set1_ps(3.614f) - t * (t * _mm_set1_ps(5));
        if (UnkV_AllTrue(_mm_cmplt_ps(y, UnkV_Splat1(point.m))))
            continue;
        float alignment = dot(unitXZ(d, _mm_set_ss(1)), direction->m);
        float score = alignment < 0.408082068f ? __FLT_MAX__ : 1.0f - alignment;
        if (bestScore > score) {
            bestScore = score;
            best = candidate;
        }
    }
    return best;
}

// @func 0x00587f20
Vec sub_0587f20(Jump* jump, Ctrl* ctrl, const Vec* from, const Vec* to)
{
    Vec dir(unitXZP(to->m - from->m, _mm_setr_ps(0, 0, 1, 0)));
    Locator ref = locatorOf(*to, sub_0c6e0b0(dir)), adjusted;
    auto& bound = at<BoundFrame>(jump, 0x120);
    bound = frame((Character*)resolve(jump, 0xf8));
    bound.SetLocatorWs(ref);
    return sub_059bb90(ctrl, "hero-ledge-jump-rnk-tackle--land", &ref, &adjusted,
                       sub_04a0d30(ctrl->m_pOwner)) ? adjusted.m_pos : *to;
}


// @func 0x005880d0
Unk_PlayerJump* sub_05880d0()
{
    auto* p = allocateJumpTableLast(0x130, 0x15, "TruckJump", vt_14c0068);
    new (&at<Unk_FeatureEdgeRef>(p, 0x100)) Unk_FeatureEdgeRef(NULL, NULL);
    return g_15f7868 = (Unk_PlayerJump*)p;
}

// @func 0x00588180
void sub_0588180(Jump*) {}

// @func 0x00588190
void sub_0588190(Jump* jump)
{
    sub_0c81050(jump);
}

// @func 0x005881a0
bool sub_05881a0(Jump*, Ctrl*, const Vec&, Vec*, void**, float) { return false; }

// @func 0x005881b0
bool sub_05881b0(Jump*) { return true; }

struct Unk_588350 {
    Unk_FeatureEdgeRef edge;
    Vec point;
};
struct Unk_588350List {
    uint32_t count;
    Unk_588350* entries;
};

// @func 0x005881c0
void sub_05881c0(Jump* jump, Ctrl* ctrl)
{
    Vec rotation = sub_0c6e230(jump->direction, _mm_setr_ps(0, 1, 0, 0), true);
    Locator loc(at<Vec>(jump, 0x120).m, rotation.m);
    auto* body = at<RigidBodyHandle>(jump, 0x108).ToBody();
    if (body && !sub_0a6c2d0(body))
        body = NULL;
    BoundFrame ref(loc, Unk_Binding(body));
    ctrl->CreateAction(0);
    void* memory = operator new(sizeof(Unk_14b9260));
    auto* update = new Unk_14b8d98(0x4c879278, &ref, 0.2f, 0.5f, 0, false, false);
    void* move = operator new(0x20);
    at<const uintptr_t*>(move, 0) = vt_14b9148 + 2;
    at<bool>(move, 8) = false;
    at<Vec>(move, 0x10) = jump->rotation;
    auto* action = new (memory) Unk_14b9260(move);
    action->m_pUpdate = update;
    action->ValidatePointers();
    ctrl->sub_07f4cd0(0, action);
}

// @func 0x00588350
bool sub_0588350(Jump*, Unk_588350* result, Vec* position, const Vec* direction, Unk_588350List** list)
{
    float best = __FLT_MAX__;
    if (!(*list)->count)
        return false;
    Vec origin = *position;
    for (size_t i = 0; i < (*list)->count; ++i) {
        const auto& item = (*list)->entries[i];
        auto copy = item;
        Vec dir = *direction;
        Vec normal = copy.edge.GetWallNormal(_mm_setr_ps(0, 1, 0, 0));
        if (dot(dir.m, _mm_setzero_ps() - normal.m) < 0.7f)
            continue;
        __m128 d = copy.point.m - origin.m;
        __m128 xz = flat(d);
        __m128 unit = UnkV_NormalizeOr(xz, UnkV_Dot3(xz, xz), _mm_setr_ps(0, 0, 1, 0));
        if (dot(dir.m, unit) < 0.8f || d[1] < 0.7f || d[1] > 1.3f)
            continue;
        float distance = length3(xz);
        if (distance > 2.5f || !(copy.edge.GetFlags() & 2) || !(best > distance))
            continue;
        best = distance;
        RigidBody* body = item.edge.m_handle.ToBody();
        result->edge.sub_06eba20(body, item.edge.m_pSrcEdge);
        result->point = item.point;
        *position = copy.point;
    }
    return best < __FLT_MAX__;
}

float sub_0588750(Jump*, const Unk_588350*, const Unk_588350*);

// @func 0x00588650
bool sub_0588650(Jump* jump, const Unk_588350* ref, Unk_588350List** list)
{
    float best = __FLT_MAX__;
    for (size_t i = 0; i < (*list)->count; ++i) {
        auto edge = (*list)->entries[i];
        auto copy = *ref;
        float score = sub_0588750(jump, &edge, &copy);
        best = score < best ? score : best;
    }
    return best < __FLT_MAX__;
}

// @func 0x00588750
float sub_0588750(Jump*, const Unk_588350* a, const Unk_588350* b)
{
    Vec up(_mm_setr_ps(0, 1, 0, 0));
    Vec n0 = a->edge.GetWallNormal(up);
    Vec n1 = b->edge.GetWallNormal(up);
    if (dot(n0.m, n1.m) > -0.8f || !(a->edge.GetFlags() & 2) || !(a->edge.GetFlags() & 4))
        return __FLT_MAX__;
    Vec point = a->point;
    __m128 diff = point.m - b->point.m;
    if (__builtin_fabsf(diff[1]) > 0.3f)
        return __FLT_MAX__;
    float distance = length3(flat(diff));
    if (distance > 0.4f)
        return __FLT_MAX__;
    Vec start(a->edge.GetWallNormal(up).m * _mm_set1_ps(0.7f) + point.m + _mm_setr_ps(0, 0.4f, 0, 0.4f));
    Vec end(start.m + _mm_setr_ps(0, -1, 0, -1));
    sub_0923d00("", 0, "");
    Unk_ProbeFilter28 filter = {0x178a58};
    Vec delta(end.m - start.m);
    float hit = _SimpleProbe(&start, &delta, NULL, &filter, 0.2f, false, 0, 0);
    return 0 <= hit ? __FLT_MAX__ : distance;
}


// @func 0x005889d0
Unk_PlayerJump* sub_05889d0()
{
    return g_15f7870 = (Unk_PlayerJump*)allocateJumpTableLast(0x100, 5, "WillGrabJump", vt_14c0200);
}

// @func 0x00588a60
void sub_0588a60(Jump*) {}

// @func 0x00588a70
void sub_0588a70(Jump* jump)
{
    sub_0c81050(jump);
}

// @func 0x00588a80
bool sub_0588a80(Jump* jump, Ctrl* ctrl, const Vec& pos, Vec* dir, void** edges, float stick)
{
    Vec origin = pos, direction = *dir;
    return sub_0585cc0(jump, ctrl, origin, &direction, edges, stick) && jump->m_62;
}

// @func 0x00588ad0
Vec sub_0588ad0(Jump* jump)
{
    return jump->target;
}

// @func 0x00588ae0
bool sub_0588ae0(Jump*) { return true; }

// @func 0x00588af0
Unk_PlayerJump* sub_0588af0()
{
    return g_15f7878 = (Unk_PlayerJump*)allocateJumpTableLast(0x100, 3, "DiveJump", vt_14c0388);
}

// @func 0x00588b80
void sub_0588b80(Jump*) {}

// @func 0x00588b90
void sub_0588b90(Jump* jump)
{
    sub_0c81050(jump);
}

// @func 0x00588ba0
void sub_0588ba0(Jump*, Ctrl*, float) {}

// @func 0x00588bb0
void sub_0588bb0(Jump*, Ctrl*) {}

// @func 0x00588bc0
bool sub_0588bc0(Jump*, Ctrl* ctrl, const Vec&, Vec*, void**, float stick)
{
    if (!(stick > 0))
        return false;
    void* state = at<void*>(ctrl->m_pOwner, 0x1138);
    return slot<bool (*)(void*)>(state, 0x1f0)(state);
}

// @func 0x00588bf0
void sub_0588bf0(Jump*, Ctrl* ctrl)
{
    ctrl->CreateAction(0);
    addAction(ctrl, false, 0x887a1e05, NULL, 0.2f, 0.4f);
    void* camera = g_158ad80;
    uint64_t params = 0;
    sub_028c780(at<uint32_t>(ctrl->m_pOwner, 0x27d4), &camera, 0, &params, NULL);
}

// @func 0x00588d00
bool sub_0588d00(Jump*) { return false; }

// @func 0x00588d10
bool sub_0588d10(Jump*) { return false; }

// @func 0x00588d20
int32_t sub_0588d20(Jump*) { return 2; }

// @func 0x00588d30
bool sub_0588d30(Jump*) { return false; }

// @func 0x00588d40 sym=_Z11sub_0588d40v
__attribute__((constructor)) void sub_0588d40()
{
    g_15f7848 = 0;
    sub_059cde0(sub_0585880);
    sub_059cde0(sub_0586720);
    sub_059cde0(sub_05880d0);
    sub_059cde0(sub_05889d0);
    sub_059cde0(sub_0588af0);
}
