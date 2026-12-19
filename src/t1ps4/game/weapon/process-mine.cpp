// process-mine.cpp (TU 675, 0x6a1f70..0x6a49df, 34 functions). Reconstructed by gp6.
// Original path from Init. ProcessMine and its parent [V 0x6a4960].
// Layout and slots [V] factory 0x6a4470, vtables 0x14d0560/0x14d0c38. Roles [I].
#include "unk/static-init.h"
#include "unk/weapon-projectile-effects.h"
#include "unk/nd-interactable.h"
#include "unk/anim-layer.h"
#include "unk/startup.h"
#include "unk/level.h"
#include "unk/save.h"
using namespace Unk_Projectile;
#define MINE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-mine.cpp"

Unk_TypeRecord g_160fad0;
static Unk_StaticWord g_160fac8(0);
extern U8 g_15ff120[];
void sub_0610950(void*, U8);
void sub_07b0920(void*, Process*);
void sub_07b0e90(void*, U32, void*);
I32 sub_07e3e00(NdGameObject*, U32);
struct Unk_MineSave {
    Locator loc;
    float scale;
    U32 weapon, settings;
};
struct Unk_MineSpawn : Unk_ProjectileSpawn {
    bool restoring;
};

class Unk_MineControl : public Unk_GameInteractControl {
public:
    ~Unk_MineControl();
    I32 vf_08(const void*, Unk_ProcessHandleRec*, U32) override;
    void vf_10(Process*, Process*, const Unk_InteractAnimArgs*) override;
    void vf_28(Process*, Process*, bool, bool) override;
    __m128 vf_58(const void*, const void*) override;
    void vf_60(const void*, const void*, bool, bool) override;
    U32 vf_98(const void*, Process*) override;
};
class ProcessMine : public ProjectileThrowable {
public:
    ~ProcessMine();
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void vf_158() override;
    U64 vf_1e8() override;
    void UpdateMovement(float dt) override;
    void vf_668() override;
    void vf_670(const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, RigidBody*) override;
    void vf_6b8(Unk_Vec4 velocity, U32 a, float age) override;

    Process* sub_06a2480();
    bool sub_06a26a0();
    void sub_06a2790();
    void sub_06a2be0();
    void sub_06a2d50();
    void sub_06a2e60();
    void sub_06a2f90();
    void sub_06a3000();

    // The first derived bytes occupy ProjectileThrowable's explicit padding.
    U32& member() { return at<U32>(this, 0xdc4); }
    float& scale() { return at<float>(this, 0xdc8); }
    float& timer() { return at<float>(this, 0xdcc); }
    float delay;
    U8 pending, active, alerted, pad_dd7;
    Unk_ParticleRef marker;
    Unk_ParticleRef effect;
    U8 pad_df8[8];
    U8 jobMem[0xd0];
    Unk_CastJob* job() { return (Unk_CastJob*)jobMem; }
    Unk_Vec4 lastPos;
    U8 field_ee0;
    U8 pad_ee1[3];
    I32 lastFrame;
    void sub_06a30a0();
    void sub_06a3a90();
    float duration();
    void tick();
    Unk_MineControl control;
    U8 index, registered;
    ProcessMine() {
        sub_0935bc0(job());
        lastFrame = 0;
    }
};
static_assert(offsetof(ProcessMine, marker) == 0xdd8, "marker");
static_assert(offsetof(ProcessMine, jobMem) == 0xe00, "cast job");
static_assert(offsetof(ProcessMine, control) == 0xee8, "interaction");
static_assert(sizeof(ProcessMine) == 0xf60, "factory");

// @func 0x006a1f70
const ProcessMine* sub_06a1f70(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160fad0) ? (const ProcessMine*)p : nullptr;
}

// @func 0x006a1fb0
ProcessMine* sub_06a1fb0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_160fad0) ? (ProcessMine*)p : nullptr;
}

// @func 0x006a1ff0
I32 ProcessMine::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result = ProjectileThrowable::vf_60(info);
    if (result > 0)
        return result;
    auto data = (Unk_MineSpawn*)info->field_28;
    member() = at<U32>(data, 0x198);
    scale() = at<float>(data, 0x194);
    control.vf_b0(this, info, 0x206c2dc5, false, false);
    lastPos.m = _mm_setzero_ps();
    field_ee0 = 0;
    lastFrame = -0x40000000;   // [V 0x6a2079]
    if (field_210)
        sub_0921890((Unk_CompositeBodyData*)field_210, 0);
    if (auto owner = sub_06a2480()) {
        vf_3b8(at<U8>(owner, 0x178));
        I32 tier = g_151dbf8.sub_038d710(0x886b7437, handle(owner), 0, nullptr);
        auto table = sub_0bc4c30(g_15dee08[0x32] ? 0xb58cdd92 : 0x2843b954);
        if (table && tier < at<I32>(table, 0))
            scale() *= at<float*>(table, 8)[tier];
    } else if (member() && g_15dee08[0x32]) {
        vf_3b8(sub_0062a50());
        if (!sub_03eb200(g_15d5d40))
            if (auto t = sub_03f1850(g_15d5d40, member()))
                vf_3b8(sub_0062b00(at<U32>(t, 0x214)));
    } else {
        vf_3b8(g_1645f10.sub_07ce710(0xcde4b742));
    }
    auto settings = sub_067a270();
    RECON_ASSERT(settings, "pExplosionSettings", MINE_FILE, "Init", 80);
    bool enemy = at<float>(settings, 0x14) > 0 && GetPlayer(0) &&
                 g_1645f10.sub_07ce550(field_178, at<U8>(GetPlayer(0), 0x178));
    field_144 = (field_144 & 0xfeffffff) | (enemy ? 0x1000000 : 0);
    timer() = delay = -1;
    pending = active = registered = 0;
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this), 1);
    auto sys = (Unk_AttachSystem*)sub_07e05f0(this);
    Locator offset(_mm_setr_ps(0, .1f, 0, .1f), _mm_setr_ps(0, 0, 0, 1));
    Unk_AttachPointSpec spec(0x19d64d2a, sub_07e00e0(this, 0x19d64d2a), offset);
    sub_0a05200(sys, &spec);
    void* obj = ::operator new(0x320);
    sub_07b0920(obj, this);
    alignas(16) U8 desc[0x30]{};
    desc[0x21] = sub_07e3e00(this, 0x19d64d2a);
    sub_07b0e90(obj, 0, desc);
    sub_07e27a0(this, obj);
    if (m_4c4) {
        m_cf0 = 1;
        timer() = 1;
        sub_091dd60(field_210, 11);
    }
    if (auto level = sub_079f680(at<Unk_LevelMgr*>(&g_1524a70, 0x48), at<U32>(data, 0x19c))) {
        sub_0a7f3f0(this, level);
        sub_06a2550(this, !data->restoring);
    }
    return 0;
}

// @func 0x006a2480
Process* ProcessMine::sub_06a2480()
{
    auto owner = sub_06778e0(this);
    if (g_15dee08[0x32] && member())
        if (auto t = sub_03f1850(g_15d5d40, member()))
            return Unk_ProcessFromHandle(at<Unk_ProcessHandle>(t, 8));
    return owner;
}

// @func 0x006a2550
bool sub_06a2550(ProcessMine* p, bool add)
{
    if (g_15dee08[0x32] || !p->m_pLevel || !at<U32>(p->m_pLevel, 0x74))
        return false;
    auto level = at<U32>(p->m_pLevel, 0x74);
    Unk_MineSave record{p->m_boundFrame.GetLocatorWs(), p->scale(), p->m_650, p->m_bulletSettingsId};
    (add ? sub_06d1160 : sub_06d11c0)(&g_16107e8, p->field_a8, p->field_30, level, &record, 0x30);
    return true;
}

// @func 0x006a2610
void ProcessMine::vf_158()
{
    sub_06a26a0();
    sub_08ce0a0(g_16970f0, &marker, false);
    sub_08ce0a0(g_16970f0, &effect, false);
    if (registered)
        sub_0610950(g_15ff120, index);
    ProjectileThrowable::vf_158();
}

// @func 0x006a26a0
bool ProcessMine::sub_06a26a0()
{
    return !g_15dee08[0x32] && m_pLevel && at<U32>(m_pLevel, 0x74) &&
           sub_06d1bf0(&g_16107e8, field_a8, field_30, at<U32>(m_pLevel, 0x74));
}

// @func 0x006a26f0
void ProcessMine::vf_6b8(Unk_Vec4 velocity, U32 a, float age)
{
    ProjectileThrowable::vf_6b8(velocity, U8(a), age);
    // Q14: Dot3P reproduces the original's add operand order.
    if (UnkV_Dot3P(velocity.m, velocity.m)[0] == 0) {
        m_4c1 = 1;
        sub_091dd60(field_210, 11);
        auto settings = sub_0677350();
        timer() = U8(a) ? 0.0f : at<float>(settings, 0xa8);
    }
}

// @func 0x006a2790
void ProcessMine::sub_06a2790()
{
    if (m_flags & 4)
        return;
    BoundFrame frame = m_boundFrame;
    frame.sub_0a7c0a0(Unk_Vec4(_mm_setr_ps(0, 0, 0, 1)));
    Unk_ExplosionParams params;
    params.field_00 = GetExplosionSettingsId();
    params.field_04 = m_650;
    params.field_10 = frame;
    params.field_e8 = params.field_f8 = handle(this);
    params.field_108 = handle(sub_06a2480());
    params.field_08 = member();
    auto pos = frame.GetLocatorWs().m_pos;
    params.field_128_3 = sub_0930960(&pos);
    sub_00508d0(&params, &frame, false);
    sub_0a7f5b0(this);
}

// @func 0x006a29d0
void sub_06a29d0(StringId32 levelId, const U8* pData)
{
    RECON_ASSERT(pData, "pData", MINE_FILE, "SpawnFromSaveNoLock", 198);
    auto record = *(const Unk_MineSave*)pData;
    Unk_MineSpawn spawn;
    spawn.m_frame.SetLocatorWs(record.loc);
    spawn.m_hOwner = handle(sub_049c950((Process*)GetPlayer(0)));
    at<float>(&spawn, 0x194) = record.scale;
    spawn.m_174 = record.weapon;
    spawn.m_settingsId = record.settings;
    at<U32>(&spawn, 0x198) = -1;
    at<U32>(&spawn, 0x19c) = levelId;
    spawn.restoring = true;
    Unk_SpawnInfo_14ed1f0 info(0xc7730e56, g_1769bb0.field_c0, &record.loc, &spawn);
    if (auto p = (ProcessMine*)sub_0a80bb0(&info, nullptr))
        p->vf_6b8(Unk_Vec4(_mm_setr_ps(0, -1, 0, 0)), 0, 0);
}

// @func 0x006a2be0
void ProcessMine::sub_06a2be0()
{
    float t = 0;
    if (m_cf0 && timer() < 0) {
        auto settings = sub_067a270();
        float radius = at<float>(settings, 0x14);
        if (radius != 0) {
            auto camera = sub_074a020(0);
            float d = length(m_boundFrame.GetLocatorWs().m_pos.m - camera.m_pos.m);
            t = clamp(1 + (d - .8f * radius) / (-.2f * radius));
        }
    }
    Unk_Vec4 color(_mm_setr_ps(clamp(2*t-1), clamp(2*t), 0, 0));
    sub_07deaa0(this, &color);
}

// @func 0x006a2d50
void ProcessMine::sub_06a2d50()
{
    if (!g_15dee08[0x32])
        return;
    auto t = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!t)
        return;
    U32 team = slot<U32>(t, 0x30);
    if (!g_1645f10.sub_07ce520(field_178, sub_0062b00(team)))
        return;
    U32 rgba = GetTeamInfo(g_15d5d40, team, team, true).m_08[0];
    Unk_Vec4 color;
    for (int i = 0; i < 4; ++i)
        color.m[i] = U8(rgba >> (8*i)) * (1.f / 255);
    vf_298((U64)&color, 0);
}

// @func 0x006a2e60
void ProcessMine::sub_06a2e60()
{
    active = 1;
    auto bullet = sub_0677350();
    auto settings = sub_067a270();
    auto player = GetPlayer(0);
    if (player && at<U32>(settings, 0xf8) &&
        g_1645f10.sub_07ce520(at<U8>(player, 0x178), field_178))
        marker = sub_08cffe0(g_16970f0, &m_boundFrame, at<U32>(settings, 0xf8), nullptr, 0, MINE_FILE, 267);
    if (auto fx = at<U32>(bullet, 0xb0))
        effect = sub_08cffe0(g_16970f0, &m_boundFrame, fx, nullptr, 0, MINE_FILE, 271);
    if (auto id = at<U32>(bullet, 0xb4))
        sound(this, id, 0x19d64d2a);
}

// @func 0x006a2f90
void ProcessMine::sub_06a2f90()
{
    alerted = 1;
    if (auto id = at<U32>(sub_0677350(), 0xb8))
        sound(this, id, 0x19d64d2a);
}

// @func 0x006a3000
void ProcessMine::sub_06a3000()
{
    if (valid(marker))
        sub_08cf1b0(g_16970f0, &marker, &m_boundFrame);
    if (valid(effect))
        sub_08cf1b0(g_16970f0, &effect, &m_boundFrame);
}

extern U8 g_15c2338[];
extern Unk_TypeRecord g_1569448;
extern void* g_1645d10;
bool sub_07c0330(Character*);
void sub_0431180(Process*, bool, bool);
void sub_01d0bb0(U32, const Unk_Vec4*, Process*, I32, float);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*, U32, const Unk_BoxedValue*, const Unk_BoxedValue*,
                 const Unk_BoxedValue*, const Unk_BoxedValue*);
bool sub_0610880(void*, U8*);
void sub_06109b0(void*, U8, bool);
void sub_06106e0(void*, U8, I32, const Unk_Vec4*, I32, I32, float, const Unk_Vec4*, I32);

inline float ProcessMine::duration()
{
    auto settings = sub_0677350();
    float base = at<float>(settings, 0xac);
    U32 id = at<U8>(settings, 0x94) ? 0x76b34472 : 0x766d2060;
    return base * g_151dbf8.sub_038d490(id, handle(sub_06a2480()), 1, nullptr);
}

// @func 0x006a30a0
void ProcessMine::sub_06a30a0()
{
    bool clear = scale() <= 0;
    if (!clear && sub_0935fa0(job())) {
        sub_0927f80(job());
        for (U32 i = 0; i < at<U32>(jobMem, 0x50); ++i) {
            if (!sub_0936800(job(), i, 0)) {
                clear = true;
                break;
            }
        }
        sub_0935fc0(job());
    }
    if (clear) {
        delay = duration();
        pending = 1;
        if (delay == 0) {
            sub_06a2790();
            return;
        }
        sub_06a2f90();
        if (g_15dee08[0x32])
            sub_0431180(this, true, true);
        return;
    }
    auto mgr = (Unk_CharacterManager*)g_1645d10;
    I32 count = at<I32>(mgr, 0xc);
    auto pos = m_boundFrame.GetLocatorWs().m_pos;
    void* candidates[15];
    I32 n = 0;
    for (I32 i = 0; i < count && n < 15; ++i) {
        auto p = (NdGameObject*)mgr->GetCharacter(i);
        if (!p)
            continue;
        auto obj = sub_07e27b0(p);
        if (!obj)
            continue;
        auto delta = pos.m - at<Unk_Vec4>(obj, 0x60).m;
        if (UnkV_Dot3(delta, delta)[0] > scale()*scale())
            continue;
        if (Unk_TypeRecordIsA(p->field_38, (Unk_TypeRecord*)g_15c2338) ||
            Unk_TypeRecordIsA(p->field_38, &g_1569448))
            continue;
        if (g_1645f10.sub_07ce550(field_178, p->field_178) && !sub_07c0330((Character*)p))
            candidates[n++] = obj;
    }
    if (!n)
        return;

    pos = m_boundFrame.GetLocatorWs().m_pos;
    sub_0935c70(job(), n * (g_15dee08[0x32] ? 2 : 3), 1, 0, 14, nullptr, 0);
    int probe = 0;
    for (I32 i = 0; i < n; ++i) {
        auto obj = candidates[i];
        auto a = at<Unk_Vec4>(obj, 0x120).m;
        auto b = at<Unk_Vec4>(obj, 0xf0).m;
        Unk_Vec4 mid(a + (b-a)*_mm_set1_ps(.5f));
        sub_0935fd0(job(), probe++, &pos, &mid);
        sub_0935fd0(job(), probe++, &pos, &at<Unk_Vec4>(obj, 0x60));
        if (!g_15dee08[0x32])
            sub_0935fd0(job(), probe++, &pos, &at<Unk_Vec4>(obj, 0x30));
    }
    U64 filter[2]{};
    sub_0936160(job(), 0x10001a, 0x4000200, filter);
    sub_0935e50(job(), "", 0, "", probe);
}

inline void ProcessMine::tick()
{
    if (!(delay >= 0))
        sub_06a30a0();
    else if (pending && (delay -= GetProcessDeltaTime()) < 0)
        sub_06a2790();
}

// @func 0x006a35b0
void ProcessMine::UpdateMovement(float dt)
{
    ProjectileThrowable::UpdateMovement(dt);
    if (m_cf0 && !g_15f5110[0xb7]) {
        if (timer() >= 0 && (timer() -= GetProcessDeltaTime()) < 0) {
            sub_06a2e60();
            if (g_15dee08[0x32])
                sub_0431180(this, true, false);
        }
        if (active) {
            if (delay >= 0 && pending) {
                if ((delay -= GetProcessDeltaTime()) < 0) {
                    sub_06a2790();
                    return;
                }
            } else if (!(delay >= 0)) {
                sub_06a30a0();
            }
        }
    }
    if (m_cf0 && m_4c1 && at<U8>(sub_0677350(), 0x31)) {
        auto pos = m_boundFrame.GetLocatorWs().m_pos;
        if (!field_ee0 || (length(pos.m - lastPos.m) > 1 &&
                           at<I32>(field_b0, 0x10) - lastFrame <= 599)) {
            lastPos = m_boundFrame.GetLocatorWs().m_pos;
            pos = m_boundFrame.GetLocatorWs().m_pos;
            sub_01d0bb0(0xc6fe7863, &pos, this, 0, 1);
            Unk_BoxedValue id{field_a8, 0, 3}, blank{};
            sub_0777390(&g_1642b90, 0x8fa5df3b, &id, &blank, &blank, &blank);
            if (!field_ee0) {
                lastFrame = at<I32>(field_b0, 0x10);
                field_ee0 = 1;
            }
        }
    }
    sub_06a2d50();
    sub_06a2be0();
    sub_06a3000();
    if (m_cf0 && !g_15f5110[0xb7] && scale() <= 0)
        sub_06a3a90();
}

// @func 0x006a3a90
void ProcessMine::sub_06a3a90()
{
    auto player = (NdGameObject*)GetPlayer(0);
    if (!player)
        return;
    auto pos = player->m_boundFrame.GetLocatorWs().m_pos;
    auto settings = sub_067a270();
    auto owner = sub_06a2480();
    float factor = 1;
    if (owner) {
        I32 tier = g_151dbf8.sub_038d710(0x886b7437, handle(owner), 0, nullptr);
        auto table = sub_0bc4c30(g_15dee08[0x32] ? 0xb58cdd92 : 0x2843b954);
        if (table && tier < at<I32>(table, 0))
            factor = at<float*>(table, 8)[tier];
    }
    float d = length(m_boundFrame.GetLocatorWs().m_pos.m - pos.m);
    float radius = 1.1f * sub_0050410(at<float*>(settings, 0x30), factor);
    bool friendly = owner != player && !g_1645f10.sub_07ce550(field_178, player->field_178);
    if (d > radius || friendly) {
        if (registered)
            sub_06109b0(g_15ff120, index, false);
        return;
    }
    if (!registered) {
        registered = sub_0610880(g_15ff120, &index);
        if (!registered)
            return;
    }
    bool running = m_cf0 && active && !g_15f5110[0xb7] && delay >= 0;
    float total = duration();
    sub_06109b0(g_15ff120, index, true);
    pos = m_boundFrame.GetLocatorWs().m_pos;
    auto color = at<Unk_Vec4>(settings, 0x110);
    float progress = running ? 1-clamp(delay / total) : 0;
    sub_06106e0(g_15ff120, index, 0, &pos, 0, 0, progress, &color, 0);
}

// @func 0x006a3e20
void ProcessMine::vf_668()
{
    ProjectileProcess::vf_668();
    if (m_cf0 && active && !g_15f5110[0xb7])
        tick();
    if (g_15dee08[0x32] && m_cf0 && !g_15f5110[0xb7] && scale() <= 0)
        sub_06a3a90();
    sub_06a2d50();
    sub_06a2be0();
    sub_06a3000();
}

// @func 0x006a40d0
void ProcessMine::vf_670(const Unk_Vec4* start, const Unk_Vec4* pos,
                         const Unk_Vec4* normal, RigidBody* body)
{
    ProjectileThrowable::vf_670(start, pos, normal, body);
    sub_091dd60(field_210, 11);
    if (!active && timer() < 0)
        timer() = at<float>(sub_0677350(), 0xa8);
}

// @func 0x006a4130
void ProcessMine::vf_78(Unk_Event* event)
{
    sub_049c950(sub_07dbfd0(Unk_ProcessFromHandle(event->m_senderRec, event->m_senderPid)));
    if (event->m_message == 0x2476221a) {
        if (event->m_numParams > 0 && U8(event->m_params[0].m_value) && timer() >= 0) {
            timer() = -1;
            sub_06a2e60();
        }
        if (event->m_numParams > 1 && U8(event->m_params[1].m_value) && delay < 0) {
            delay = 1;
            sub_06a2f90();
        }
        return;
    }
    if (event->m_message != 0x539335e) {
        ProjectileProcess::vf_78(event);
        return;
    }
    if (event->m_numParams <= 0 || !m_cf0)
        return;
    void* hit = ((BoxedValue*)event->m_params)->GetPointer();
    U32 type = at<U32>(hit, 0xa4);
    if (!at<U32>(hit, 0xb0) || type > 5 || !(0x25 & (1u << type)))
        return;
    if (g_15dee08[0x32]) {
        U32 id = at<U32>(hit, 0x850);
        auto src = id ? sub_03f1850(g_15d5d40, id)
                      : sub_03f42e0(g_15d5d40, resolve(at<Unk_ProcessHandle>(hit, 8)));
        auto dst = member() ? sub_03f1850(g_15d5d40, member())
                            : sub_03f42e0(g_15d5d40, sub_06a2480());
        if (src && dst && src != dst && slot<U32>(src, 0x30) == slot<U32>(dst, 0x30))
            return;
        if (src)
            member() = slot<U32>(src, 0);
    }
    sub_06a2790();
}

// @func 0x006a4470
void* sub_06a4470(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(ProcessMine));
    return new(p) ProcessMine;
}

// @func 0x006a4510
I32 Unk_MineControl::vf_08(const void* obj, Unk_ProcessHandleRec* rec, U32 id)
{
    auto self = sub_06a1fb0((Process*)obj);
    RECON_ASSERT(self, "pSelf", MINE_FILE, "DetermineAvailability", 693);
    auto who = sub_049c950(Unk_ProcessFromHandle(rec, id));
    return !g_15dee08[0x32] && who == self->sub_06a2480();
}

// @func 0x006a4640
__m128 Unk_MineControl::vf_58(const void*, const void*)
{
    return _mm_setr_ps(sub_07ac430()->field_68, 1, 0, 0);
}

// @func 0x006a4660
U32 Unk_MineControl::vf_98(const void*, Process*)
{
    return sub_07ac430()->field_7c;
}

// @func 0x006a4670
void Unk_MineControl::vf_60(const void* obj, const void* who, bool c, bool d)
{
    if (!g_15dee08[0x32])
        vf_b8(obj, who, d, 1, c);
}

// @func 0x006a46a0
void Unk_MineControl::vf_28(Process* obj, Process* who, bool, bool)
{
    auto self = sub_06a1fb0(obj);
    RECON_ASSERT(self, "pSelf", MINE_FILE, "RequestInteract", 734);
    auto loc = self->m_boundFrame.GetLocatorWs();
    auto from = handle(obj), to = handle(who);
    // Q14: pack the locator and three distinct invalid arguments before the reply.
    auto* receiver = to.m_pRec;
    const U32 receiverId = to.m_id;
    Unk_BoxedValue param0, param1, param2, param3, result;
    param0.m_type = 12;
    sub_0becb40((void**)&param0.m_value, &loc);
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&result, from.m_pRec, from.m_id, 0x4825a9f1, receiver, receiverId,
                &param0, &param1, &param2, &param3);
}

// @func 0x006a4800
void Unk_MineControl::vf_10(Process* obj, Process* who, const Unk_InteractAnimArgs*)
{
    if (auto player = sub_049c950(who)) {
        slot<void>(at<void*>(player, 0x11c0), 0x80, 0x18a76844u, 1, 1, 1, 0);
        sub_0a7f5b0(obj);
    }
}

// @func 0x006a4860 sym=_ZN11ProcessMineD2Ev
// @func 0x006a48c0 sym=_ZN11ProcessMineD0Ev
ProcessMine::~ProcessMine()
{
    sub_0927c10(job());
}

// @func 0x006a4920
U64 ProcessMine::vf_1e8()
{
    return (U64)&control;
}

// @func 0x006a4930 sym=_ZN15Unk_MineControlD2Ev
// @func 0x006a4940 sym=_ZN15Unk_MineControlD0Ev
Unk_MineControl::~Unk_MineControl() {}

// @func 0x006a4960 sym=_GLOBAL__sub_I_process_mine.cpp
static void RegisterTypes()
{
    static const char name[] = "ProcessMine";
    sub_0beb8e0(&g_160fad0, (void*)name, StringToStringId(name, true),
                sub_06a4470, 0x10000, StringToStringId("ProjectileThrowable", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160fad0, g_1520448);
}
static struct Unk_Init675 { Unk_Init675() { RegisterTypes(); } } s_init675;
