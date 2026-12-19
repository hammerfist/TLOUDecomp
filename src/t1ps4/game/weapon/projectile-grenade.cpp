#include <math.h>
// projectile-grenade.cpp (TU 676, 0x6a49e0..0x6aa74a, 65 functions).
// Reconstructed by gp6. Original path via Init. Class names [V 0x6aa560].
// Derived fields [V] factories and per-frame access. Roles and helper signatures [I].
#include "unk/static-init.h"
#include "unk/weapon-projectile-effects.h"
#include "unk/startup.h"
#include "unk/game-ai.h"
#include "unk/nav.h"
#include "unk/ndlib-io.h"
#include "unk/anim-layer.h"

using namespace Unk_Projectile;
#define GRENADE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-grenade.cpp"

Unk_TypeRecord g_160fb70, g_160fc20, g_160fcd0;
Unk_StateRecord g_160fc00, g_160fcb0, g_160fd60;
static Unk_StaticWord g_160fb60(0);
static Unk_StaticWord g_160fb64(0x67071fa3);
static Unk_StaticWord g_160fb68(0x9af4dec9);
bool g_160fb6c, g_160fb6d, g_160fb6e;
extern void* g_167b450;
extern U8 g_15ff120[], g_1647396[];
struct Unk_ParamEntry;
int sub_07ff760(void*, const Unk_ParamEntry**, int, const Unk_Vec4*, U32, U32, float);
bool sub_0610880(void*, U8*);
void sub_0610950(void*, U8);
void sub_06109b0(void*, U8, bool);
void sub_06106e0(void*, U8, I32, const Unk_Vec4*, I32, I32, float, const Unk_Vec4*, I32);
bool sub_03f4960(void*, U32);
U32 sub_0a6c5d0(RigidBody*);
void sub_0050690(const BoundFrame*, U32, Process*);
bool sub_0a053b0(void*, void*, U32);
void sub_0c05250(void*);
void sub_0c05380(void*, const BoundFrame*, U32, float);
void* operator new[](size_t);
// The two-argument declaration in game-weapon.h discards the particle reference.
// This caller also passes a process and consumes both return registers [V 0x6a4c60].

static int screens() { return at<U8>(g_156a488, 0x2ea1) ? 1 : 2; }
static U8* hud(int i) { return g_15ff120 + i * 0x5f0; }
static bool finite3(__m128 v)
{
    return __builtin_isfinite(v[0]) && __builtin_isfinite(v[1]) && __builtin_isfinite(v[2]);
}
static bool finiteLoc(const Locator& loc)
{
    return finite3(loc.m_pos.m) && __builtin_isfinite(loc.m_pos.m[3]) &&
           finite3(loc.m_rot.m) && __builtin_isfinite(loc.m_rot.m[3]);
}
static Unk_BoxedValue& arg(Unk_Event* e, int i)
{
    return i < e->m_numParams ? e->m_params[i] : g_17697c0;
}
static void* pointer(Unk_Event* e, int i)
{
    return ((BoxedValue*)&arg(e,i))->GetPointer();
}

class ProjectileGrenade : public ProjectileProcess {
public:
    class Active : public NdDrawableObject::Active {
    public:
        ~Active();
        void OnEvent(Unk_Event*) override;
        void Enter() override;
        void Update() override;
    };
    ProjectileGrenade();
    ~ProjectileGrenade();
    void vf_10(I64, uintptr_t, uintptr_t) override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    U32 vf_80() override;
    void vf_158() override;
    U64 vf_4b8() override;
    Unk_Vec4 ResolveSphereCollision(Unk_Vec4, Unk_Vec4, RigidBody*, float) override;
    void vf_698(RigidBody*, U64) override;
    bool vf_6a8(RigidBody*) override;
    virtual Clock* vf_6b8();
    virtual bool vf_6c0();
    virtual RigidBody* vf_6c8();
    virtual float vf_6d0();
    virtual void vf_6d8();
    virtual void ActiveUpdate();
    virtual void vf_6e8();

    void sub_06a5850();
    bool sub_06a5f80();
    Unk_Vec4 GetHomingVelocity();
    void sub_06a64e0();
    bool sub_06a65a0();
    float sub_06a6780();
    bool sub_06a8000(Process*);
    void sub_06a8110(const Unk_Vec4*);
    void sub_06a8aa0(const Unk_Vec4*);
    bool sub_06a8b50();

    I32 now() { return at<I32>(vf_6b8(), 0x10); }
    Unk_CastJob* job() { return (Unk_CastJob*)jobMem; }
    Unk_WaterDetector water;
    // Unk_WaterDetector retains 16-byte alignment, including padding up to +0xd80.
    float age;
    I32 start, impact, lastPulse, spawned;
    float field_d94, field_d98, field_d9c;
    U32 memberId;
    U8 pad_da4[12];
    Unk_Vec4 prev;
    BoundFrame initial, homing;
    Unk_ParticleRef marker;
    RigidBodyHandle platform;
    Unk_ParticleRef fx;
    U8 jobMem[0xd0];
    Unk_ProcessHandle hit;
    U32 m_explosionSettingsId;
    U32 field_f94;
    U32 count, capacity;
    Unk_ProcessHandle* ignored;
    U8 index[2], registered[2];
    U16 flags;
};
class AttachedGrenade : public ProjectileGrenade {
public:
    class Active : public ProjectileGrenade::Active {
    public:
        ~Active();
        void Update() override;
    };
    ~AttachedGrenade();
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void UpdateMovement(float) override;
    void vf_6d8() override;
    void vf_6e8() override;
    Locator sub_06aa220();
    Unk_ProcessHandle parent{};
    U8 point = 0xff;
    I32 duration = 0, attached;
};
class NetGrenade : public ProjectileGrenade {
public:
    class Active : public ProjectileGrenade::Active {
    public:
        ~Active();
        void OnEvent(Unk_Event*) override;
        void Update() override;
    };
    NetGrenade() { sub_0c05250(snapshots); }
    ~NetGrenade();
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    Clock* vf_6b8() override;
    alignas(16) U8 snapshots[0x5c0];
};
static_assert(offsetof(ProjectileGrenade, water) == 0xcf0, "water query");
static_assert(offsetof(ProjectileGrenade, flags) == 0xfac, "grenade flags");
static_assert(offsetof(AttachedGrenade, parent) == 0xfb0, "attachment");
static_assert(offsetof(NetGrenade, snapshots) == 0xfb0, "net history");
static_assert(sizeof(ProjectileGrenade) == 0xfc0 && sizeof(AttachedGrenade) == 0xfe0 &&
              sizeof(NetGrenade) == 0x1580, "grenade factories");


// @func 0x006a49e0
bool sub_06a49e0(U32 id, Process* owner, Clock* clock, const Unk_Vec4* pos,
                 const I32* start, I32* last, Unk_ParticleRef* fx, const I32* offset)
{
    auto settings = sub_0bc4c30(id);
    U32 effect = at<U32>(settings, 0xf8);
    float duration = at<float>(settings, *offset > 0 ? 0xc : 0x10);
    I32 now = at<I32>(clock, 0x10);
    float t = duration > 1.f/60 && *start ?
              clamp((now + *offset - *start) / 300.f / duration) : 0;
    float interval = 0.05f*t + (1-t);
    if (now - I32(interval*300) >= *last) {
        alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
        sub_0703250(storage, g_160fb68, *pos, 0);
        if (auto p = sub_0a80bb0((Unk_ProcessSpawnInfo*)storage, nullptr)) {
            Unk_BoxedValue pitch{0, 0, 6}, blank{}, out{};
            at<float>(&pitch, 0) = t + (1-t)*.4f;
            sub_0a71ca0(&out, nullptr, 0, 0x19fe6d8, p->m_pHandle, p->field_8c,
                        &pitch, &blank, &blank, &blank);
        }
        if (!valid(*fx))
            *fx = sub_06b6d70(pos, effect);
        *last = at<I32>(clock, 0x10);
    } else if (interval > .2f && (now - *last) / 300.f > .1f) {
        if (valid(*fx)) {
            sub_08ceed0(g_16970f0, fx, pos);
            sub_08ce0a0(g_16970f0, fx, false);
            *fx = {};
        }
        return false;
    }
    if (interval <= .2f) {
        if (!valid(*fx))
            *fx = sub_06b6d70(pos, effect);
        if (fx->m_p && fx->m_gen)
            sub_08ceed0(g_16970f0, fx, pos);
    }
    return true;
}

// @func 0x006a4d20
U64 ProjectileGrenade::vf_4b8()
{
    return uintptr_t(sub_03f1850(g_15d5d40, memberId));
}

// @func 0x006a4d40
Clock* ProjectileGrenade::vf_6b8()
{
    return g_15dee08[0x32] ? &at<Clock>(g_156a480, 0x240) : &at<Clock>(g_156a480, 0x90);
}

// @func 0x006a4d70
void* sub_06a4d70(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(ProjectileGrenade));
    return new(p) ProjectileGrenade;
}

// @func 0x006a4e70
ProjectileGrenade::ProjectileGrenade()
{
    water.sub_0948730();
    start = impact = lastPulse = spawned = 0;
    sub_0935bc0(job());
    hit = {};
    count = 0;
    capacity = 4;
    ignored = new Unk_ProcessHandle[4];
    registered[0] = registered[1] = 0;
}

// @func 0x006a4f50
I32 ProjectileGrenade::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result = ProjectileProcess::vf_60(info);
    if (result > 0)
        return result;
    auto blocker = sub_08879e0(&g_167b450, this, 2, 0);
    at<float>(blocker, 0x28) = 4;
    SetNavBlocker(this, blocker);
    flags &= ~1;
    age = 0;
    impact = 0;
    start = spawned = now();
    flags &= 0xff89;
    sub_0a6dec0(&platform, nullptr);
    field_d94 = .1f;
    field_d98 = 1;
    flags &= 0xf07f;
    fx = {};
    if (sub_0935fa0(job()))
        sub_0935fc0(job());
    prev = m_boundFrame.GetLocatorWs().m_pos;
    auto data = (Unk_ProjectileSpawn*)info->field_28;
    Process* owner = nullptr;
    if (data) {
        flags = (flags & ~0x11) | (data->m_92 << 4) | data->m_90;
        age = at<float>(data, 0x100);
        if (at<float>(data, 0x104) > 0)
            start = I32(at<float>(data, 0x104)*300);
        if (at<float>(data, 0x10c) > 0)
            spawned = I32(at<float>(data, 0x10c)*300);
        flags = (flags & ~2) | (data->m_91 << 1);
        initial = BoundFrame(m_boundFrame.GetLocatorWs().m_pos, m_boundFrame);
        owner = resolve(data->m_hOwner);
        flags &= ~8;
        if (owner) {
            if (owner->field_30 == 0xa5a63e9b)
                flags |= 8;
            sub_0a6dec0(&platform, sub_07e49a0((NdGameObject*)owner));
            vf_3b8(at<U8>(owner, 0x178));
        }
        flags = (flags & ~32) | (data->m_93 << 5);
        homing = data->m_homingFrame;
        if (homing == m_boundFrame)
            flags &= ~32;
    }
    if (m_650 == 0x0b8bd6d6) {
        U32 anim = sub_09f99e0(sub_07dcc00(this), 0xb44c6810) ? 0xb44c6810 : 0x150dcb2e;
        auto layer = sub_09f9d20(sub_07dcc00(this), 0x7339d08c);
        Unk_AnimSimplePlayParams params;
        sub_09e1050(layer, anim, &params);
    }
    AddToProjectileLimit();
    if (flags & 32)
        vf_1b0((U64)&homing);
    RECON_ASSERT(finiteLoc(homing.GetLocatorWs()), "IsFinite(m_homingTarget.GetLocator())",
                 GRENADE_FILE, "Init", 274);
    RECON_ASSERT(finiteLoc(m_boundFrame.GetLocatorWs()), "IsFinite(GetBoundFrame().GetLocator())",
                 GRENADE_FILE, "Init", 275);
    memberId = ~0u;
    if (g_15dee08[0x32]) {
        auto tracker = sub_03f4800(g_15d5d40, owner);
        if (!tracker)
            tracker = GetMeNetPlayerTracker(g_15d5d40, 0);
        memberId = slot<U32>(tracker, 0);
    }
    m_explosionSettingsId = GetExplosionSettingsId();
    RECON_ASSERT(m_explosionSettingsId, "m_explosionSettingsId", GRENADE_FILE, "Init", 291);
    if (at<U8>(sub_0677350(), 0x65))
        flags |= 2;
    return 0;
}

// @func 0x006a5570 sym=_ZN17ProjectileGrenadeD2Ev
// @func 0x006a5670 sym=_ZN17ProjectileGrenadeD0Ev
ProjectileGrenade::~ProjectileGrenade()
{
    sub_08ce0a0(g_16970f0, &fx, false);
    fx = {};
    for (int i = 0; i < screens(); ++i) {
        if (registered[i]) {
            sub_06109b0(hud(i), index[i], false);
            sub_0610950(hud(i), index[i]);
        }
    }
    count = 0;
    sub_0927c10(job());
}

// @func 0x006a5690
void ProjectileGrenade::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = (uintptr_t)ignored;
    if (p && p >= lo && p < hi)
        ignored = (Unk_ProcessHandle*)(p + delta);
    NdDrawableObject::vf_10(delta, lo, hi);
}

// @func 0x006a56c0
RigidBody* ProjectileGrenade::vf_6c8()
{
    if (flags & 32)
        if (auto body = homing.m_handle.ToBody())
            return body;
    return platform.ToBody();
}

// @func 0x006a5700
void ProjectileGrenade::vf_158()
{
    ProjectileProcess::vf_158();
    RemoveFromProjectileLimit();
}

// @func 0x006a5720
void ProjectileGrenade::vf_78(Unk_Event* event)
{
    switch (event->m_message) {
    case 0x3ff6ae92:
        if (U32 id = arg(event, 1).m_value)
            memberId = id;
        break;
    case 0x313722e2:
        sub_07cdd90(*(Locator*)pointer(event, 0));
        RECON_ASSERT(finiteLoc(m_boundFrame.GetLocatorWs()), "IsFinite(GetBoundFrame().GetLocator())",
                     GRENADE_FILE, "EventHandler", 353);
        sub_06a5850();
        sub_0a7f5b0(this);
        break;
    default:
        ProjectileProcess::vf_78(event);
    }
}

// @func 0x006a5850
void ProjectileGrenade::sub_06a5850()
{
    auto bullet = sub_0677350();
    if (bullet && at<U8>(bullet, 0x64)) {
        const Unk_Vec4* surface = nullptr;
        if (water.m_80) {
            if (at<U8>(&water, 0x30) && at<U8>(&water, 0x31))
                surface = &at<Unk_Vec4>(&water, 0x40);
        } else if (water.m_pResult && at<U8>(water.m_pResult, 0x38)) {
            surface = &at<Unk_Vec4>(water.m_pResult, 0x10);
        }
        bool wet = surface && __builtin_fabsf(surface->m[1] - m_boundFrame.GetLocatorWs().m_pos.m[1]) >= .5f;
        auto net = sub_03aded0(sub_06778e0(this));
        U32 id = net ? at<U32>(net, 0x1024) : 0;
        auto settings = sub_067a270();
        sub_0050cb0(settings, m_650, &m_boundFrame, &m_boundFrame, this, sub_06778e0(this),
                    this, wet, (flags >> 11) & 1, id);
        if (wet)
            sub_0050690(&m_boundFrame, 0xc4f9662d, this);
    }
    flags |= 64;
}

Unk_Binding sub_07e5570(NdGameObject*);

// @func 0x006a59d0
void ProjectileGrenade::vf_6d8()
{
    auto bullet = sub_0677350();
    if (bullet && at<U8>(bullet, 0x64)) {
        auto pos = m_boundFrame.GetLocatorWs().m_pos;
        const Unk_Vec4* surface = nullptr;
        if (water.m_80) {
            if (at<U8>(&water, 0x30) && at<U8>(&water, 0x31))
                surface = &at<Unk_Vec4>(&water, 0x40);
        } else if (water.m_pResult && at<U8>(water.m_pResult, 0x38)) {
            surface = &at<Unk_Vec4>(water.m_pResult, 0x10);
        }
        bool wet = surface && __builtin_fabsf(surface->m[1] - pos.m[1]) >= .5f;
        BoundFrame frame = m_boundFrame;
        if (m_4c0) {
            auto delta = prev.m - m_640.m;
            Unk_Vec4 dir(UnkV_NormalizeOr(delta, UnkV_Dot3(delta, delta), _mm_setr_ps(0,0,1,0)));
            frame.sub_0a7c000(m_640);
            frame.sub_0a7c0a0(sub_0c6e230(dir, m_550, false));
            auto binding = resolve(m_3f8) ? sub_07e5570((NdGameObject*)resolve(m_3f8))
                                          : Unk_Binding((RigidBody*)nullptr);
            frame.sub_0a7c150(binding);
        }
        if (auto body = m_490.ToBody()) {
            auto p = sub_0a6c2d0(body);
            if (p && Unk_TypeRecordIsA(p->field_38, &g_1645530))
                frame = ((NdGameObject*)p)->m_boundFrame;
        }
        Unk_ExplosionParams params;
        params.field_00 = m_explosionSettingsId;
        params.field_04 = m_650;
        params.field_10 = frame;
        params.field_e8 = params.field_f8 = handle(this);
        params.field_108 = handle(sub_06778e0(this));
        params.field_128_2 = (flags >> 4) & 1;
        params.field_128_3 = wet;
        params.field_128_4 = (flags >> 11) & 1;
        params.field_128_5 = m_4c5;
        auto owner = (NdGameObject*)sub_06778e0(this);
        auto origin = m_spawnFrame.GetLocatorWs().m_pos;
        auto loc = pos;
        sub_06b97f0(owner, nullptr, &origin, &loc, &pos, false);
        sub_00508d0(&params, &frame, false);
        if (wet)
            sub_0050690(&m_boundFrame, 0xc4f9662d, this);
    }
    flags |= 64;
}

// @func 0x006a5f80
bool ProjectileGrenade::sub_06a5f80()
{
    return !g_15dee08[0x32] || sub_03f4960(g_15d5d40, memberId);
}

// @func 0x006a5fb0
Unk_Vec4 ProjectileGrenade::GetHomingVelocity()
{
    auto pos = m_boundFrame.GetLocatorWs().m_pos;
    auto delta = pos.m - homing.GetLocatorWs().m_pos.m;
    if (length(delta) >= 1) {
        float vy = m_velocity.m[1];
        float disc = vy*vy + 39.2f*delta[1];
        if (disc >= 0) {
            float root = __builtin_sqrtf(disc);
            float t = __builtin_fmaxf((root-vy)/-19.6f, (-vy-root)/-19.6f);
            if (t > 0) {
                auto horizontal = _mm_setzero_ps() - delta;
                horizontal[1] = 0;
                float speed = length(horizontal) / t;
                auto dir = UnkV_NormalizeOr(horizontal, UnkV_Dot3(horizontal, horizontal),
                                             _mm_setr_ps(0,1,0,0));
                RECON_ASSERT(speed < 1000, "newXzSpeed < 1000.0f", GRENADE_FILE, "GetHomingVelocity", 514);
                Unk_Vec4 v(dir*_mm_set1_ps(speed) + _mm_setr_ps(0,vy,0,0));
                RECON_ASSERT(finite3(v.m), "IsFinite(homingVelocity)", GRENADE_FILE, "GetHomingVelocity", 516);
                return v;
            }
        }
    }
    flags &= ~32;
    return m_velocity;
}

// @func 0x006a6260
bool ProjectileGrenade::vf_6a8(RigidBody* body)
{
    bool candidate = body && (sub_0a6c5d0(body) == 4 || sub_0a6c5d0(body) == 5 ||
                              sub_0a6c5d0(body) == 6 || sub_0a6c5d0(body) == 7);
    return sub_06a5f80() && candidate && vf_6c0();
}

// @func 0x006a6310
Unk_Vec4 ProjectileGrenade::ResolveSphereCollision(Unk_Vec4 pos, Unk_Vec4 normal,
                                                     RigidBody* body, float bounce)
{
    bool stick = vf_6a8(body);
    if (stick)
        m_4c3 = 1;
    auto result = ProjectileProcess::ResolveSphereCollision(pos, normal, body, bounce);
    if (stick) {
        m_velocity.m = _mm_setzero_ps();
    } else {
        auto hitProcess = body ? resolve(at<Unk_ProcessHandle>(body, 0x88)) : nullptr;
        if (m_4c0 && (!body || !hitProcess ||
                       (sub_06778e0(this) && sub_06778e0(this) != hitProcess))) {
            auto v = m_velocity.m * _mm_setr_ps(.3f,1,.3f,1);
            if (v[1] > 0)
                v *= _mm_setr_ps(1,.5f,1,.5f);
            if (v[1] > 1)
                v /= _mm_set1_ps(v[1]);
            m_velocity.m = v;
        }
    }
    return result;
}

// @func 0x006a64e0
void ProjectileGrenade::sub_06a64e0()
{
    lastPulse = now();
    field_d9c = at<I32>(g_156a480, 0x250) / 300.f + .1f;
    for (int i = 0; i < screens(); ++i)
        registered[i] = sub_0610880(hud(i), &index[i]);
    sub_07ddf80(this, 0);
    flags |= 4;
}

// @func 0x006a65a0
bool ProjectileGrenade::sub_06a65a0()
{
    if (g_160fb6d) {
        bool trigger = g_160fb6e;
        g_160fb6e = false;
        return trigger;
    }
    if (at<U8>(sub_0677350(), 0xe8)) {
        auto pos = m_boundFrame.GetLocatorWs().m_pos;
        const Unk_ParamEntry* entry;
        if (sub_07ff760(g_1647396, &entry, 1, &pos, 0xcde4b742, 0xbb7c61c4, .1f))
            return true;
    }
    if (!age && (flags & 4) && impact && (now()-impact)/300.f > vf_6d0())
        return true;
    float elapsed = (now()-spawned)/300.f;
    if (age > 0 && age + elapsed > sub_06a6780())
        return true;
    if (elapsed > sub_06a6780() + vf_6d0() || (elapsed > 5 && !impact))
        return true;
    return m_boundFrame.GetLocatorWs().m_pos.m[1] < -1000;
}

// @func 0x006a6780
float ProjectileGrenade::sub_06a6780()
{
    return at<float>(sub_067a270(), 0xc);
}

// @func 0x006a8000
bool ProjectileGrenade::sub_06a8000(Process* p)
{
    if (p)
        for (U32 i = 0; i < count; ++i)
            if (resolve(ignored[i]) == p)
                return true;
    return false;
}

// @func 0x006a8aa0
void ProjectileGrenade::sub_06a8aa0(const Unk_Vec4* pos)
{
    sub_0935c70(job(), 1, 1, 8, 17, nullptr, 0);
    U64 filter[2]{};
    sub_0936310(job(), 0, 0x10001a, 0x200, filter);
    auto camera = g_172db10[0].m_loc.m_pos;
    sub_0935fd0(job(), 0, pos, &camera);
    sub_0935e50(job(), "", 0, "", 1);
}

// @func 0x006a8b50
bool ProjectileGrenade::sub_06a8b50()
{
    if (!sub_0935fa0(job()))
        return false;
    sub_0927f80(job());
    bool hit = sub_0936800(job(), 0, 0);
    sub_0935fc0(job());
    return hit;
}

// @func 0x006a8ba0
U32 ProjectileGrenade::vf_80()
{
    return 24;
}

// @func 0x006a8bb0
void ProjectileGrenade::vf_698(RigidBody* body, U64 a)
{
    RigidBody* base = nullptr;
    if (body)
        if (auto p = resolve(at<Unk_ProcessHandle>(body, 0x88)))
            base = sub_07e49a0((NdGameObject*)p);
    sub_0a6dec0(&platform, base);
    vf_1a8((U64)base);
    ProjectileProcess::vf_698(body, a);
}

// @func 0x006a8cb0
Unk_ProcessStateObj* sub_06a8cb0(const Unk_StateRecord* record, void*)
{
    auto s = new ProjectileGrenade::Active;
    s->m_pRecord = record;
    return s;
}

// @func 0x006a8ce0
void ProjectileGrenade::vf_58()
{
    sub_0a802a0(this, &g_160fc00);
}

// @func 0x006a8cf0
void* sub_06a8cf0(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(AttachedGrenade));
    return new(p) AttachedGrenade;
}

// @func 0x006a8e30
Unk_ProcessStateObj* sub_06a8e30(const Unk_StateRecord* record, void*)
{
    auto s = new AttachedGrenade::Active;
    s->m_pRecord = record;
    return s;
}

// @func 0x006a8e60
void AttachedGrenade::vf_58()
{
    sub_0a802a0(this, &g_160fcb0);
}

// @func 0x006a8e70
void* sub_06a8e70(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(NetGrenade));
    return new(p) NetGrenade;
}

// @func 0x006a8f90
Unk_ProcessStateObj* sub_06a8f90(const Unk_StateRecord* record, void*)
{
    auto s = new NetGrenade::Active;
    s->m_pRecord = record;
    return s;
}

// @func 0x006a8fc0
void NetGrenade::vf_58()
{
    sub_0a802a0(this, &g_160fd60);
}

// @func 0x006a8fd0
float ProjectileGrenade::vf_6d0()
{
    return at<float>(sub_067a270(), 0x10);
}

// @func 0x006a8fe0
bool ProjectileGrenade::vf_6c0()
{
    return flags & 2;
}

// @func 0x006a8ff0 sym=_ZN15AttachedGrenadeD2Ev
// @func 0x006a9000 sym=_ZN15AttachedGrenadeD0Ev
AttachedGrenade::~AttachedGrenade() {}

// @func 0x006a9020
I32 AttachedGrenade::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result = ProjectileGrenade::vf_60(info);
    if (result <= 0) {
        ChangeParentProcess(g_1769bb0.field_f8);
        m_4c0 = 1;
        attached = start;
    }
    return result;
}

// @func 0x006a9070
void AttachedGrenade::vf_78(Unk_Event* event)
{
    if (event->m_message == 0x2a858e04) {
        parent = handle(resolve(at<Unk_ProcessHandle>(&arg(event, 0), 0)));
        duration = arg(event, 1).m_value;
        start = attached + duration;
        UpdateMovement(0);
    }
    ProjectileGrenade::vf_78(event);
}

// @func 0x006a92b0
void AttachedGrenade::UpdateMovement(float)
{
    sub_07cdd90(sub_06aa220());
}

// @func 0x006a92f0
void AttachedGrenade::vf_6d8()
{
    if (auto owner = resolve(parent)) {
        Unk_AttachIndex i(0xff);
        sub_0a053b0(sub_07e05f0(owner), &i, 0x1ec37151);
        auto loc = GetLocator(sub_07e05f0(owner), i);
        Unk_Vec4 pos(loc.m_pos.m - UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0,.35f,0,0)));
        sub_07cde20(pos);
    }
    ProjectileGrenade::vf_6d8();
}

// @func 0x006a98d0 sym=_ZN10NetGrenadeD2Ev
// @func 0x006a98e0 sym=_ZN10NetGrenadeD0Ev
NetGrenade::~NetGrenade() {}

// @func 0x006a9900
I32 NetGrenade::vf_60(Unk_ProcessSpawnInfo* info)
{
    if (auto data = (Unk_ProjectileSpawn*)info->field_28) {
        start = I32(at<float>(data, 0x104)*300);
        age = at<float>(data, 0x100);
        flags = (flags & ~16) | (data->m_92 << 4);
        BoundFrame frame(*(Locator*)info->field_20, Unk_Binding());
        sub_0c05380(snapshots, &frame, 0, at<float>(data, 0x104));
    }
    I32 result = ProjectileGrenade::vf_60(info);
    if (result > 0)
        return result;
    memberId = ~0u;
    return 0;
}

// @func 0x006a99f0
void NetGrenade::vf_78(Unk_Event* event)
{
    switch (event->m_message) {
    case 0x3b4cacd2: {
        float t = at<float>(&arg(event, 0), 0);
        BoundFrame frame = *(BoundFrame*)pointer(event, 1);
        sub_0c05380(snapshots, &frame, arg(event, 2).m_value, t);
        break;
    }
    case 0x3ff6ae92: {
        I32 ticks = I32(at<float>(&arg(event, 0), 0)*300);
        U32 id = arg(event, 1).m_value;
        impact = ticks - I32(vf_6d0()*300);
        m_4c0 = 1;
        flags |= 4;
        if (id) {
            memberId = id;
            auto tracker = sub_03f1850(g_15d5d40, id);
            if (!tracker || at<U8>(tracker, 0x504))
                sub_0a7f5b0(this);
        }
        break;
    }
    case 0x75a9eee5: {
        U32 id = arg(event, 0).m_value;
        if (at<U32>(snapshots, 8) == id || memberId == id)
            sub_0a7f5b0(this);
        break;
    }
    case 0x313722e2:
        sub_07cdd90(*(Locator*)pointer(event, 0));
        sub_06a5850();
        sub_0a7f5b0(this);
        break;
    }
}

// @func 0x006a9bf0
Clock* NetGrenade::vf_6b8()
{
    return &at<Clock>(g_156a480, 0x240);
}

// @func 0x006a9c00 sym=_ZN17ProjectileGrenade6ActiveD2Ev
// @func 0x006a9c10 sym=_ZN17ProjectileGrenade6ActiveD0Ev
ProjectileGrenade::Active::~Active() {}

// @func 0x006a9c30
void ProjectileGrenade::Active::OnEvent(Unk_Event* event)
{
    if (event->m_message != 0x539335e) {
        Unk_ProcessStateObj::OnEvent(event);
        return;
    }
    auto p = (ProjectileGrenade*)m_pOwner;
    if (p->sub_06a5f80() && !at<U8>(p->sub_067a270(), 0x7c)) {
        p->vf_6d8();
        sub_0a7f5a0(p);
    }
}

// @func 0x006a9ca0
void ProjectileGrenade::Active::Enter()
{
    auto p = (ProjectileGrenade*)m_pOwner;
    p->vf_6b0();
    p->sub_06a64e0();
}

// @func 0x006a9d70
void ProjectileGrenade::Active::Update()
{
    ((ProjectileGrenade*)m_pOwner)->ActiveUpdate();
    NdDrawableObject::Active::Update();
}

// @func 0x006a9da0 sym=_ZN15AttachedGrenade6ActiveD2Ev
// @func 0x006a9db0 sym=_ZN15AttachedGrenade6ActiveD0Ev
AttachedGrenade::Active::~Active() {}

// @func 0x006a9dd0
void AttachedGrenade::Active::Update()
{
    auto p = (AttachedGrenade*)m_pOwner;
    if (p->now() - p->attached < p->duration)
        p->UpdateMovement(0);
    else
        ((AttachedGrenade*)m_pOwner)->ActiveUpdate();   // owner re-read [V 0x6a9e0d]
    NdDrawableObject::Active::Update();
}

// @func 0x006a9e30 sym=_ZN10NetGrenade6ActiveD2Ev
// @func 0x006a9e40 sym=_ZN10NetGrenade6ActiveD0Ev
NetGrenade::Active::~Active() {}

// @func 0x006a9e60
void NetGrenade::Active::OnEvent(Unk_Event* event)
{
    m_pOwner->vf_78(event);
}


// @func 0x006a8110
void ProjectileGrenade::sub_06a8110(const Unk_Vec4* pos)
{
    for (int i = 0; i < screens(); ++i) {
        auto player = (NdGameObject*)GetPlayer(i);
        if (!player)
            continue;
        auto origin = player->m_boundFrame.GetLocatorWs().m_pos;
        auto settings = sub_067a270();
        float dist = length(pos->m - origin.m);
        float scale = g_151dbf8.sub_038d490(0x658fcab1, handle(sub_06778e0(this)), 0, nullptr);
        float radius = sub_0050410(at<float*>(settings, 0x30), scale);
        auto owner = (NdGameObject*)sub_06778e0(this);
        bool occluded = sub_06a8b50();
        sub_06a8aa0(pos);
        bool show = !owner || !g_1645f10.sub_07ce520(owner->field_178, player->field_178) ||
                    (flags & 4);
        Unk_NdHudScreenMarker marker;
        sub_0af7260(&marker, i, (const Unk_Vec4f*)pos, true, 32, 32);
        if (dist > radius*1.5f || !show) {
            if (registered[i])
                sub_06109b0(hud(i), index[i], false);
            return;
        }
        if (registered[i]) {
            sub_06109b0(hud(i), index[i], true);
            auto color = at<Unk_Vec4>(settings, 0x110);
            float progress = impact ? clamp((now()-impact)/300.f/vf_6d0()) : 0;
            sub_06106e0(hud(i), index[i], i, pos, (flags >> 7) & 1, occluded, progress, &color, 0);
        }
    }
}

struct Unk_GrenadeNotice {
    Unk_ProcessHandle owner;
    Unk_ProcessHandle other;
    Unk_Vec4 from, pos;
};
static Unk_GrenadeNotice prepareNotice(ProjectileGrenade* g)
{
    auto pos = g->m_boundFrame.GetLocatorWs().m_pos;
    Unk_FindNavMeshParams q{};
    q.m_pos = pos;
    q.m_radius = 1;
    q.m_yThreshold = 2;
    sub_089a6e0(g_1520860, &q);
    sub_08990b0(&at<Unk_NavMeshHandle>(g->field_260, 0x10), q.m_pMesh);
    for (int i = 0; i < 3; ++i) {
        U32 bits = at<U32>(g, 0x110 + i*4);
        U32 exp = (bits >> 23) & 255;
        U32 value = exp <= 112 ? 0 : exp > 142 ? 0x7c00 :
                    (((bits << 3) & 0x7fff0000) + 0x40000000) >> 16;
        at<U16>(g->field_260, 2*i) = value | ((bits >> 16) & 0x8000);
    }
    return {handle(sub_06778e0(g)), {}, g->m_spawnFrame.GetLocatorWs().m_pos, pos};
}
static bool notify(Process* p, Unk_GrenadeNotice& notice, bool flag)
{
    auto delta = notice.pos.m - at<BoundFrame>(p, 0xd0).GetLocatorWs().m_pos.m;
    if (UnkV_Dot3(delta, delta)[0] > 25)
        return false;
    auto from = handle(GetContextProcess());
    auto to = handle(p);
    Unk_BoxedValue data{0,0,9}, enabled{flag,0,1}, blank{}, result{};
    sub_0becb40((void**)&data, &notice);
    sub_0a71ca0(&result, from.m_pRec, from.m_id, 0x6cd49dae, to.m_pRec, to.m_id,
                &data, &enabled, &blank, &blank);
    return true;
}

// @func 0x006a8560
void ProjectileGrenade::vf_6e8()
{
    auto notice = prepareNotice(this);
    auto player = (Process*)GetPlayer(0);
    bool near = player && notify(player, notice, true);
    Unk_NpcManagerAccessC access;
    for (U32 i = 0; i < at<U32>(access.m_pMgr, 0); ++i)
        notify(sub_00c9250(access.m_pMgr, i), notice, near);
}

// @func 0x006a9450
void AttachedGrenade::vf_6e8()
{
    auto notice = prepareNotice(this);
    Unk_NpcManagerAccessC access;
    auto exclude = resolve(parent);
    for (U32 i = 0; i < at<U32>(access.m_pMgr, 0); ++i) {
        auto npc = sub_00c9250(access.m_pMgr, i);
        if (npc != exclude)
            notify(npc, notice, true);
    }
}

void sub_0c058c0(void*, NdGameObject*);
bool sub_0c05680(void*, BoundFrame*);

// @func 0x006a9e70
void NetGrenade::Active::Update()
{
    auto p = (NetGrenade*)m_pOwner;
    auto diff = p->prev.m - p->m_boundFrame.GetLocatorWs().m_pos.m;
    if (UnkV_Dot3(diff,diff)[0] > 0) {
        auto v = p->m_boundFrame.GetLocatorWs().m_pos.m - p->prev.m;
        Unk_Vec4 dir(v / _mm_set1_ps(length(v))), up(_mm_setr_ps(0,1,0,0));
        p->sub_07cded0(sub_0c6e230(dir, up, true));
    }
    p->prev = p->m_boundFrame.GetLocatorWs().m_pos;
    BoundFrame frame;
    sub_0c058c0(p->snapshots, p);
    if (sub_0c05680(p->snapshots, &frame)) {
        p->sub_07cddc0(frame);
        if (p->m_680.m_p && p->m_680.m_gen) {
            auto parent = p->m_6a0.GetParentSpace();
            auto pos = p->m_boundFrame.GetLocatorWs().m_pos;
            pos.m = UnkQ_InvRotate(parent->m_rot.m, pos.m - parent->m_pos.m);
            sub_08ceed0(g_16970f0, &p->m_680, &pos);
        }
    }
    if (at<U8>(p->sub_0677350(), 0xdc)) {
        auto pos = p->m_boundFrame.GetLocatorWs().m_pos;
        p->sub_06a8110(&pos);
        auto owner = sub_06778e0(p);
        auto clock = p->vf_6b8();
        pos = p->m_boundFrame.GetLocatorWs().m_pos;
        I32 ticks = I32(p->age*300);
        bool pulse = sub_06a49e0(p->m_explosionSettingsId, owner, clock, &pos, &p->spawned,
                                  &p->lastPulse, &p->fx, &ticks);
        p->flags = (p->flags & ~128) | (U16(pulse) << 7);
    }
    if (p->sub_06a65a0() && p->sub_06a5f80()) {
        p->vf_6d8();
        sub_0a7f5a0(p);
    } else {
        NdDrawableObject::Active::Update();
    }
}

// @func 0x006aa220
Locator AttachedGrenade::sub_06aa220()
{
    auto owner = resolve(parent);
    if (!owner)
        return m_boundFrame.GetLocatorWs();
    Unk_AttachIndex i(0xff);
    sub_0a053b0(sub_07e05f0(owner), &i, 0x5bd59e0a);
    auto loc = GetLocator(sub_07e05f0(owner), i);
    const float h = .70710678f;
    auto q = UnkQ_Mul(_mm_setr_ps(0,0,h,h), _mm_setr_ps(h,0,0,h));
    auto offset = UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(.203f,-.025f,-.062f,-.025f));
    return Locator(loc.m_pos.m + offset, UnkQ_Mul(loc.m_rot.m, q));
}

// @func 0x006aa560 sym=_GLOBAL__sub_I_projectile_grenade.cpp
static void RegisterTypes()
{
    static const char name0[] = "ProjectileGrenade";
    sub_0beb8e0(&g_160fb70, (void*)name0, StringToStringId(name0, true),
                sub_06a4d70, 0x10000, StringToStringId("ProjectileProcess", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160fb70, g_1520448);
    sub_001b9a0(&g_160fc00, name0, "Active", sub_06a8cb0, StringToStringId("Active", true), 6);
    static const char name1[] = "AttachedGrenade";
    sub_0beb8e0(&g_160fc20, (void*)name1, StringToStringId(name1, true),
                sub_06a8cf0, 0x10000, StringToStringId("ProjectileGrenade", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160fc20, g_1520448);
    sub_001b9a0(&g_160fcb0, name1, "Active", sub_06a8e30, StringToStringId("Active", true), 6);
    static const char name2[] = "NetGrenade";
    sub_0beb8e0(&g_160fcd0, (void*)name2, StringToStringId(name2, true),
                sub_06a8e70, 0x10000, StringToStringId("ProjectileGrenade", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160fcd0, g_1520448);
    sub_001b9a0(&g_160fd60, name2, "Active", sub_06a8f90, StringToStringId("Active", true), 6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init676 { Unk_Init676() { RegisterTypes(); } } s_init676;
}  // namespace

extern U8 g_156feb0[];
bool sub_04ad670(Character*);
float sub_08e41b0();
Unk_Vec4 sub_0a6c600(const RigidBody*);
void sub_042d390(Process*, float);
void sub_03d8f10(void*);

static void sendContact(ProjectileGrenade* g, Process* target, RigidBody* body)
{
    alignas(16) U8 storage[sizeof(Unk_BulletAttack)];
    auto a = (Unk_BulletAttack*)storage;
    sub_003c350(a->Get(), 0);
    a->m_vptr = (void*)(g_1476240 + 2);
    sub_0a7b8e0(&a->m_frame);
    __builtin_memset(a->m_bloodEffects, 0, sizeof(a->m_bloodEffects));
    a->m_numBloodEffects = 0;
    a->m_flags &= 0xfc00;
    a->m_points.m_damage = U32(at<float>(g->sub_0677350(), 0xec));
    a->m_damageType = a->m_points.m_damage ? 4 : 3;
    a->m_hAttacker = handle(sub_06778e0(g));
    a->m_weaponId = 0x9e2e0076;
    a->m_frame = g->m_spawnFrame;
    if (!a->m_points.m_damage)
        a->m_flags |= 64;
    auto d = g->prev.m - g->m_640.m;
    auto dir = UnkV_NormalizeOr(d, UnkV_Dot3(d,d), _mm_setr_ps(0,0,1,0));
    a->m_points.m_790 = 0;
    a->m_points.m_numPoints = 1;
    auto& point = a->m_points.m_points[0];
    sub_0a6dec0(&point.m_hBody, body);
    point.m_pos = g->m_640;
    point.m_dir.m = dir;
    point.m_normal.m = _mm_setzero_ps() - dir;
    point.m_damage = 0;
    point.m_40 = at<U64>(body, 0x40);
    RECON_ASSERT(UnkV_Dot3(dir,dir)[0] > 0,
                 "LengthSqr(attackInfo.m_damageInfo.m_damagePoints[0].m_impactDir) > 0.0f",
                 GRENADE_FILE, "ActiveUpdate", 749);
    sub_003c800(a->Get(), target->m_pHandle, target->field_8c);
    RECON_ASSERTF(g->count < g->capacity, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 196,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", g->count, g->capacity);
    g->ignored[g->count++] = handle(target);
    sub_003c7e0(a->Get());
}
static void updateRotation(ProjectileGrenade* g)
{
    auto v = g->m_velocity.m;
    if (UnkV_Dot3(v,v)[0] <= 1)
        return;
    Locator loc;
    __m128 q;
    if (g->m_650 == 0x0b8bd6d6) {
        auto dir = UnkV_NormalizeOr(v, UnkV_Dot3(v,v), _mm_setr_ps(0,0,1,0));
        auto cross = _mm_setr_ps(-dir[2], 0, dir[0], 0);
        auto axis = UnkV_NormalizeOr(cross, UnkV_Dot3(cross,cross), _mm_setr_ps(0,0,1,0));
        float half = -.5f*length(v*_mm_set1_ps(GetProcessDeltaTime()));
        q = axis * _mm_set1_ps(sinf(half));
        q[3] = cosf(half);
        loc = g->m_boundFrame.GetLocatorWs();
    } else {
        loc = g->m_boundFrame.GetLocatorWs();
        float half = GetProcessDeltaTime()*10.25f*.5f;
        float s = sinf(half);
        q = _mm_setr_ps(s,s,s,cosf(half));
    }
    q /= _mm_set1_ps(__builtin_sqrtf(UnkV_Dot3(q,q)[0] + q[3]*q[3]));
    loc.m_rot.m = UnkQ_Mul(loc.m_rot.m, q);
    g->sub_07cdd90(loc);
}
static const Unk_Vec4* waterSurface(Unk_WaterDetector& w)
{
    if (w.m_80)
        return at<U8>(&w, 0x30) && at<U8>(&w, 0x31) ? &at<Unk_Vec4>(&w, 0x40) : nullptr;
    return w.m_pResult && at<U8>(w.m_pResult, 0x38) ? &at<Unk_Vec4>(w.m_pResult, 0x10) : nullptr;
}

// @func 0x006a6790
void ProjectileGrenade::ActiveUpdate()
{
    if (g_1520720->vtbl->slot_38(g_1520720)) {
        sub_0a7f5b0(this);
        return;
    }
    if (m_4c6 && (!marker.m_p || !marker.m_gen)) {
        if (auto player = (NdGameObject*)GetPlayer(0)) {
            auto d = m_4e0.GetLocatorWs().m_pos.m - player->m_boundFrame.GetLocatorWs().m_pos.m;
            d[1] = 0;
            if (UnkV_Dot3(d,d)[0] < .09f) {
                auto p = m_4e0.GetLocatorWs().m_pos;
                p.m[1] = player->m_boundFrame.GetLocatorWs().m_pos.m[1];
                m_4e0.sub_0a7c000(p);
            }
        }
        marker = sub_08cffe0(g_16970f0, &m_4e0, 0x5c5da38d, nullptr, 0, GRENADE_FILE, 669);
        auto d = m_boundFrame.GetLocatorWs().m_pos.m - m_4e0.GetLocatorWs().m_pos.m;
        auto v = m_velocity.m;
        d[1] = v[1] = 0;
        sub_08ce1a0(g_16970f0, &marker, 0x4194f0f4, UnkV_Dot3(d,d)[0] / UnkV_Dot3(v,v)[0]);
    }
    if (!g_15dee08[0x32] && !g_15f5110[0x173] && GetPlayer(0) && sub_04ad670(GetPlayer(0))) {
        sub_0a7f5b0(this);
        return;
    }
    float dt = sub_08e41b0();
    auto pos = m_boundFrame.GetLocatorWs().m_pos;
    auto old = prev;
    if (auto platformBody = vf_6c8())
        old.m -= sub_0a6c600(platformBody).m * _mm_set1_ps(dt);
    if (m_4c0) {
        auto owner = (NdGameObject*)sub_06778e0(this);
        auto from = m_spawnFrame.GetLocatorWs().m_pos;
        Unk_Vec4 prior(pos.m - m_velocity.m);
        sub_06b97f0(owner, nullptr, &from, &prior, &pos, false);
        if (auto body = m_490.ToBody()) {
            if (auto p = sub_0a6c2d0(body)) {
                if (Unk_TypeRecordIsA(p->field_38, &g_1645530))
                    flags |= 0x800;
                if (Unk_TypeRecordIsA(p->field_38, (Unk_TypeRecord*)g_156feb0) &&
                    !vf_6c0() && !sub_06a8000(p))
                    sendContact(this, p, body);
            }
        }
        flags &= ~0x28;
    }
    if (sub_06a65a0() && sub_06a5f80()) {
        vf_6d8();
        sub_0a7f5b0(this);
        return;
    }
    bool collided = m_4c0;
    auto body = m_490.ToBody();
    auto other = body ? sub_0a6c2d0(body) : nullptr;
    if (collided) {
        if (at<U8>(sub_0677350(), 0xf0)) {
            sub_0a7f5b0(this);
            return;
        }
        if (vf_6a8(body)) {
            vf_6d8();
            sub_0a7f5b0(this);
            return;
        }
        if (!sub_06a65a0() && (!other || (sub_06778e0(this) && sub_06778e0(this) != other)) &&
            (m_488 > 1 || !(flags & 4))) {
            float speed = m_488;
            alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
            auto info = (Unk_SfxSpawnInfo*)storage;
            sub_0702e10(info, g_160fb64, handle(this), 0, 0, 3);
            if (auto sfx = sub_0a80bb0(info, nullptr)) {
                float t = clamp((speed-1)/6);
                Unk_BoxedValue pitch{0,0,6}, out{}, blank{};
                at<float>(&pitch, 0) = t + (1-t)*.5f;
                sub_0a71ca0(&out, nullptr, 0, 0x19fe6d8, sfx->m_pHandle, sfx->field_8c,
                            &pitch, &blank, &blank, &blank);
            }
            field_d94 = .0025f;
            field_d98 = .5f;
        }
    }
    auto& v = m_velocity.m;
    if (dt > 0 && (flags & 8)) {
        auto clock = vf_6b8();
        if (flags & 32) {
            m_velocity = GetHomingVelocity();
            if (!(flags & 32))
                flags &= ~8;
            RECON_ASSERT(finite3(v), "IsFinite(m_velocity)", GRENADE_FILE, "ActiveUpdate", 827);
        } else {
            float t = (at<I32>(clock, 0x10) - start) / 300.f;
            auto displacement = initial.GetLocatorWs().m_pos.m - m_spawnFrame.GetLocatorWs().m_pos.m;
            auto expected = m_spawnFrame.GetLocatorWs().m_pos.m + displacement*_mm_set1_ps(t) -
                            _mm_setr_ps(0,4.9f,0,4.9f)*_mm_set1_ps((t*t));
            v = (expected - pos.m) / _mm_set1_ps(dt);
            RECON_ASSERT(finite3(v), "IsFinite(m_velocity)", GRENADE_FILE, "ActiveUpdate", 835);
        }
        UpdateMovement(dt);
    } else if (dt > 0 && (flags & 0x400)) {
        float drag = __builtin_powf(.01f, dt);
        v *= _mm_setr_ps(drag, __builtin_powf(.001f, dt), drag, 0);
        UpdateMovement(dt);
    } else {
        UpdateMovement(dt);
        float drag = __builtin_powf(field_d98, dt);
        v *= _mm_setr_ps(drag,1,drag,1);
        RECON_ASSERT(finite3(v), "IsFinite(m_velocity)", GRENADE_FILE, "ActiveUpdate", 851);
        if (field_d98 < 1 && length(v) > 10) {
            v = UnkV_NormalizeOr(v, UnkV_Dot3(v,v), _mm_setzero_ps())*_mm_set1_ps(10.f);
            RECON_ASSERT(finite3(v), "IsFinite(m_velocity)", GRENADE_FILE, "ActiveUpdate", 860);
        }
    }
    if (!impact && m_4c0) {
        impact = spawned = now();
        if (g_15dee08[0x32] && !vf_6c0())
            sub_042d390(this, at<I32>(g_156a480, 0x250)/300.f + vf_6d0());
    }
    updateRotation(this);
    auto bullet = sub_0677350();
    if (at<U8>(bullet, 0xdc))
        sub_06a8110(&old);
    prev = pos;
    if (vf_b0().m_value > 0 && (collided || length(_mm_setr_ps(v[0],0,v[2],0)) < 5))
        vf_6e8();
    if (at<U8>(bullet, 0xdc)) {
        I32 ticks = I32(age*300);
        bool pulse = sub_06a49e0(m_explosionSettingsId, sub_06778e0(this), vf_6b8(), &pos,
                                  &spawned, &lastPulse, &fx, &ticks);
        flags = (flags & ~128) | (U16(pulse) << 7);
    }
    if (g_15dee08[0x32] && at<I32>(g_156a480, 0x250)/300.f >= field_d9c) {
        sub_03d8f10(this);
        field_d9c += .1f;
    }
    water.Update(pos, 5);
    if (waterSurface(water) && bullet && !(flags & 0x200)) {
        auto splash = m_boundFrame.GetLocatorWs().m_pos;
        auto surface = waterSurface(water);
        float y = surface ? surface->m[1] : 0;
        auto dir = UnkV_NormalizeOr(_mm_setzero_ps()-v, UnkV_Dot3(v,v), _mm_setr_ps(0,1,0,0));
        splash.m += dir * _mm_set1_ps(__builtin_fmaxf(0, (y-splash.m[1])/dir[1]));
        splash.m[1] = y;
        if (auto id = at<U32>(bullet, 0x18))
            sub_06b6d70(&splash, id);
        alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
        sub_0703250(storage, 0xc99279d2, splash, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)storage, nullptr);
    }
    if (waterSurface(water) && !(flags & 0x400) && v[1] < 0) {
        if (!impact)
            impact = now();
        flags = (flags & ~0x28) | 0x400;
    }
    flags = (flags & ~0x200) | (waterSurface(water) ? 0x200 : 0);
}
