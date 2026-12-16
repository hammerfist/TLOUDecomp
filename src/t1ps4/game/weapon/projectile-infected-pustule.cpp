// projectile-infected-pustule.cpp (TU 685, 0x6c7bd0..0x6c92d2, 30 functions)
// Original path [V] from assertion below. Reconstructed by gp6.
// Class and state names [V] 0x6c91c0. Field and parameter meanings [I].
#include "unk/weapon-projectile-effects.h"
#include "unk/game-interactable.h"

#define CLOUD_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/projectile-infected-pustule.cpp"
using namespace Unk_Projectile;

Unk_TypeRecord g_1610520, g_16105d8;
Unk_StateRecord g_16105b0;
U32 g_16105d0;
extern U32 g_1520414, g_1520418;

class InfectedPustuleCloud : public NdGameObject {
public:
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active();
        void Update() override;
    };
    ~InfectedPustuleCloud();
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_158() override;

    I32 created = 0;
    Unk_Vec4 sphere;
    U8 pad_3d0[16];
};
static_assert(offsetof(InfectedPustuleCloud, created) == 0x3b8, "cloud clock");
static_assert(offsetof(InfectedPustuleCloud, sphere) == 0x3c0, "cloud bounds");
static_assert(sizeof(InfectedPustuleCloud) == 0x3e0, "cloud factory");

class ProjectileInfectedPustule : public ProjectileThrowable {
public:
    ~ProjectileInfectedPustule();
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_670(const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*, RigidBody*) override;
    U8& impacted() { return pad_dc1[0]; } // +0xdc1 [V] init and collision
};

struct Unk_CloudList {
    U32 count;
    U32 pad;
    Unk_ProcessHandle entries[5];
    Unk_CloudList() : count(0), pad(0), entries{} {}
};
struct Unk_CloudParams {
    float duration, growth, growth5, radius5, radius;
    float values[5];
};

void sub_06c7d20(Unk_CloudList*, Unk_ProcessHandle);
float sub_06c7ea0(Process*);
void sub_06c81f0(InfectedPustuleCloud*);
Unk_CloudParams* sub_06c8810();
bool sub_06c8cd0();
bool sub_06c8da0(Process*, void*);


// @func 0x006c7bd0
Unk_CloudList* sub_06c7bd0()
{
    static Unk_CloudList list;
    return &list;
}

// @func 0x006c7c80
void sub_06c7c80(Unk_CloudList* l, Unk_ProcessHandle h)
{
    if (l->count == 5)
        sub_06c7d20(l, l->entries[0]);
    auto& dst = l->entries[l->count++];
    dst.m_pRec = h.m_pRec;
    dst.m_id = h.m_id;
}

// @func 0x006c7d20
void sub_06c7d20(Unk_CloudList* l, Unk_ProcessHandle h)
{
    for (U32 i = 0; i < l->count; ++i) {
        if (l->entries[i].m_pRec != h.m_pRec || l->entries[i].m_id != h.m_id)
            continue;
        --l->count;
        for (; i < l->count; ++i) {
            l->entries[i].m_pRec = l->entries[i+1].m_pRec;
            l->entries[i].m_id = l->entries[i+1].m_id;
        }
        break;
    }
}

// @func 0x006c7d90
bool sub_06c7d90(Unk_CloudList* l, const Unk_Vec4* pos, float* value)
{
    for (U32 i = 0; i < l->count; ++i) {
        auto cloud = (InfectedPustuleCloud*)l->entries[i].m_pRec->m_pProcess;
        touch(cloud);
        auto sphere = cloud->sphere.m;
        auto delta = pos->m - sphere;
        if (UnkV_Dot3(delta, delta)[0] < sphere[3] * sphere[3]) {
            if (value)
                *value = sub_06c7ea0(cloud);
            return true;
        }
    }
    return false;
}

// @func 0x006c7ea0
float sub_06c7ea0(Process*)
{
    auto params = sub_06c8810();
    U32 index = U32(g_15198f8.sub_00727f0()) - 1;
    return index < 5 ? params->values[index] : 0.0f;
}

// @func 0x006c7f80
void sub_06c7f80()
{
    // Single ret.
}

// @func 0x006c7f90
Unk_ProcessHandle sub_06c7f90(BoundFrame* frame)
{
    Locator loc = frame->GetLocatorWs();
    Unk_SpawnInfo_14ed1f0 info(0xbbf90d2a, g_1769bb0.field_c0, &loc);
    return handle(sub_0a80bb0(&info, nullptr));
}

// @func 0x006c8020
I32 InfectedPustuleCloud::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result = NdGameObject::vf_60(info);
    if (result <= 0) {
        created = at<I32>(field_b0, 0x10);
        sphere = m_boundFrame.GetLocatorWs().m_pos;
        sphere.m[3] = 0.1f;
        sub_06c81f0(this);
        sub_06c7c80(sub_06c7bd0(), handle(this));
    }
    return result;
}

// @func 0x006c81f0
void sub_06c81f0(InfectedPustuleCloud* cloud)
{
    BoundFrame origin = cloud->m_boundFrame;
    BoundFrame camera(sub_074a020(0), Unk_Binding());
    auto fx = sub_08cffe0(g_16970f0, &camera, 0xf8805107, nullptr, 0, CLOUD_FILE, 184);
    sub_08ce1a0(g_16970f0, &fx, 0x8dc65186, sub_06c8810()->duration);
    auto pos = origin.GetLocatorWs().m_pos;
    sub_08ce270(g_16970f0, &fx, 0xdedf543b, &pos);
    sub_08cee40(g_16970f0, &fx, true, true);
    sub_08ce1a0(g_16970f0, &fx, 0x7a26d6dc, sub_06c8810()->radius);
    fx = sub_08cffe0(g_16970f0, &origin, 0xab9491f9, nullptr, 0, CLOUD_FILE, 190);
    sub_08ce1a0(g_16970f0, &fx, 0xac388a20, 1.0f);
    sub_08ce1a0(g_16970f0, &fx, 0x7a26d6dc, sub_06c8810()->radius);
    sub_08ce1a0(g_16970f0, &fx, 0x8dc65186, sub_06c8810()->duration);
    const float sizes[] = {2, 2, 1.5f, 3};
    for (int i = 0; i < 4; ++i) {
        fx = sub_08cffe0(g_16970f0, &origin, 0xd32624b8, nullptr, 0, CLOUD_FILE, 195 + 3*i);
        sub_08ce1a0(g_16970f0, &fx, 0x0ed4812e, sizes[i]);
    }
}

// @func 0x006c86d0
void InfectedPustuleCloud::vf_158()
{
    NdGameObject::vf_158();
    sub_06c7d20(sub_06c7bd0(), handle(this));
}

// @func 0x006c8810
Unk_CloudParams* sub_06c8810()
{
    auto params = (Unk_CloudParams*)sub_0bc4cb0(g_15dee08[0x32] ? 0x774420e5 : 0xcf42d9e1, false);
    RECON_ASSERTF(params, "pParams", CLOUD_FILE, "GetParams", 174,
                  "Infected Pustule Cloud params %s not found!", "");
    return params;
}

// @func 0x006c88b0
void InfectedPustuleCloud::Active::Update()
{
    sub_07e99a0((U8*)this);
    auto p = (InfectedPustuleCloud*)m_pOwner;
    float elapsed = (at<I32>(p->field_b0, 0x10) - p->created) / 300.0f;
    auto params = sub_06c8810();
    if (elapsed > params->duration) {
        sub_0a7f5a0(p);
        return;
    }
    bool mode5 = g_15198f8.sub_00727f0() == 5;
    float growth = mode5 ? params->growth5 : params->growth;
    float radius = mode5 ? params->radius5 : params->radius;
    float t = __builtin_fminf(1, __builtin_fmaxf(0, elapsed / growth));
    p->sphere.m[3] = (1-t) * 0.1f + t * radius;
}

// @func 0x006c8a30
void* sub_06c8a30(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(InfectedPustuleCloud));
    return new(p) InfectedPustuleCloud;
}

// @func 0x006c8a80
Unk_ProcessStateObj* sub_06c8a80(const Unk_StateRecord* record, void*)
{
    auto s = new InfectedPustuleCloud::Active;
    s->m_pRecord = record;
    return s;
}

// @func 0x006c8ab0
void InfectedPustuleCloud::vf_58()
{
    sub_0a802a0(this, &g_16105b0);
}

// @func 0x006c8ac0 sym=_ZN25ProjectileInfectedPustuleD2Ev
// @func 0x006c8b00 sym=_ZN25ProjectileInfectedPustuleD0Ev
ProjectileInfectedPustule::~ProjectileInfectedPustule()
{
    --g_16105d0;
}

// @func 0x006c8b50
I32 ProjectileInfectedPustule::vf_60(Unk_ProcessSpawnInfo* info)
{
    impacted() = false;
    ++g_16105d0;
    return ProjectileThrowable::vf_60(info);
}

// @func 0x006c8b70
void sub_06c8b70()
{
    U32 count = g_16105d0;
    if (g_15761d0[0xa2]) {
        sub_0c84610(2);
        sub_0c84640("Num Pustule: %d\n", count);
        sub_0c84610(2);
        sub_0c84640("Soft Pustule Limit: %u%s\n", g_1520414,
                    count > g_1520414 ? " - Removing off-screen pustules" : "");
        sub_0c84610(2);
        sub_0c84640("Hard Pustule Limit: %u%s\n", g_1520418,
                    count > g_1520418 ? " - FORCING REMOVAL OF PUSTULES" : "");
    }
    if (g_1520414 > g_1520418 - 1)
        g_1520414 = g_1520418 - 1;
    while (count > g_1520414 && sub_06c8cd0())
        --count;
    while (count > g_1520418 && sub_06c8cd0())
        --count;
    auto player = GetPlayer(0);
    if (player && live(sub_05ed730((Process*)player)))
        while (sub_06c8cd0()) {}
}

struct Unk_PustuleQuery {
    Unk_ProcessHandle selected;
    float distance;
    bool skipVisible;
};

// @func 0x006c8cd0
bool sub_06c8cd0()
{
    Unk_PustuleQuery q{};
    q.skipVisible = true;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_c0, sub_06c8da0, &q);
    if (auto p = resolve(q.selected)) {
        sub_0a7f5b0(p);
        return true;
    }
    return false;
}

// @func 0x006c8da0
bool sub_06c8da0(Process* p, void* data)
{
    if (!data || !Unk_TypeRecordIsA(p->field_38, &g_16105d8))
        return true;
    auto& q = *(Unk_PustuleQuery*)data;
    auto old = (ProjectileInfectedPustule*)resolve(q.selected);
    auto candidate = (ProjectileInfectedPustule*)p;
    bool prev = old && old->impacted();
    if (prev && !candidate->impacted())
        return true;
    auto sphere = sub_07dcbe0(candidate);
    if (q.skipVisible && sub_0aaa8a0((const Unk_RenderCamera*)sub_0aa82a0(0),
                                     (const Unk_Vec4f*)&sphere))
        return true;
    auto player = GetPlayer(0);
    auto origin = player ? at<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos : g_172db10[0].m_loc.m_pos;
    auto diff = origin.m - sphere.m;
    float distance = UnkV_SafeSqrt(UnkV_Dot3(diff, diff))[0];
    if (distance > q.distance || (candidate->impacted() && !prev)) {
        q.distance = distance;
        q.selected = handle(candidate);
    }
    return true;
}

// @func 0x006c8fa0
void ProjectileInfectedPustule::vf_670(const Unk_Vec4* start, const Unk_Vec4* pos,
                                       const Unk_Vec4* normal, RigidBody* body)
{
    BoundFrame frame = m_boundFrame;
    frame.sub_0a7c0a0(sub_0c6e0b0(field_230));
    sub_07cddc0(frame);
    sub_06c7f90(&frame);
    impacted() = true;
    ProjectileThrowable::vf_670(start, pos, normal, body);
}

// @func 0x006c90a0
void* sub_06c90a0(void*, void* p)
{
    if (!p)
        p = ::operator new(sizeof(ProjectileInfectedPustule));
    return new(p) ProjectileInfectedPustule;
}

// @func 0x006c90e0
ProjectileInfectedPustule* sub_06c90e0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_16105d8) ? (ProjectileInfectedPustule*)p : nullptr;
}

// @func 0x006c9120
const ProjectileInfectedPustule* sub_06c9120(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38, &g_16105d8) ? (const ProjectileInfectedPustule*)p : nullptr;
}

// @func 0x006c9160 sym=_ZN20InfectedPustuleCloud6ActiveD2Ev
// @func 0x006c9170 sym=_ZN20InfectedPustuleCloud6ActiveD0Ev
InfectedPustuleCloud::Active::~Active() {}

// @func 0x006c9190 sym=_ZN20InfectedPustuleCloudD2Ev
// @func 0x006c91a0 sym=_ZN20InfectedPustuleCloudD0Ev
InfectedPustuleCloud::~InfectedPustuleCloud() {}

// @func 0x006c91c0 sym=_GLOBAL__sub_I_projectile_infected_pustule.cpp
static void RegisterTypes()
{
    static const char cloud[] = "InfectedPustuleCloud";
    static const char projectile[] = "ProjectileInfectedPustule";
    sub_0beb8e0(&g_1610520, (void*)cloud, StringToStringId(cloud, true),
                sub_06c8a30, 0x10000, StringToStringId("NdGameObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1610520, g_1520448);
    sub_001b9a0(&g_16105b0, cloud, "Active", sub_06c8a80, StringToStringId("Active", true), 6);
    sub_0beb8e0(&g_16105d8, (void*)projectile, StringToStringId(projectile, true),
                sub_06c90a0, 0x10000, StringToStringId("ProjectileThrowable", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16105d8, g_1520448);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init685 { Unk_Init685() { RegisterTypes(); } } s_init685;
}  // namespace
