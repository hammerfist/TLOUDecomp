// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 269, 0x0242c00..0x024365b, 30 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

// Identical declarations from TU 127.
class BehaviorThrowGrenade : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32      m_typeId;   // +0x00 [V][N]
        U32      pad_04[3];
        Unk_Vec4 m_pos;      // +0x10 [V] position to throw at

        Params();
    };

    BehaviorThrowGrenade(const void* pRawParams);
    virtual ~BehaviorThrowGrenade();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);

    Params m_params;     // +0x40 [V]
    bool   m_released;   // +0x60 [V] release triggered [I name]
    bool   m_cover;      // +0x61 [V] started on the cover controller [I name]
    bool   m_moving;     // +0x62 [V] sub_08691d0 called (undone by sub_0869210 on stop) [I name]
};   // 0x70 [V]

class BehaviorDrawGrenade : public Behavior
{
public:
    struct Params   // 4 bytes
    {
        U32 m_typeId;   // +0x00 [V][N]

        Params();
    };

    BehaviorDrawGrenade(const void* pRawParams);
    virtual ~BehaviorDrawGrenade();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);

    Params m_params;   // +0x34 [V] (Behavior's tail padding)
    bool   m_moving;   // +0x38 [V] as BehaviorThrowGrenade::m_moving
};   // 0x40 [V]


// Vtable 0x1496d68
class ThrowGrenadeSkill : public Unk_Skill {
public:
    ThrowGrenadeSkill();
    ~ThrowGrenadeSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
};

// Vtable 0x1496e38
class Unk_1496e38 : public Unk_SkillState {
public:
    Unk_1496e38(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496e38() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
};

// Vtable 0x1496e90
class Unk_1496e90 : public Unk_SkillState {
public:
    Unk_1496e90(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496e90() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587570;   // Throw
extern Unk_SkillStateDesc g_1587588;   // DrawGrenade

// @func 0x00242c00
ThrowGrenadeSkill::ThrowGrenadeSkill() : Unk_Skill("ThrowGrenadeSkill") { at<U8>(this,0x7f)&=~1; }

// @func 0x00242c30
const char* ThrowGrenadeSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00242c60
bool sub_0242c60(ThrowGrenadeSkill*,Unk_Npc* n)
{
    auto entity=sub_009c740(chr(n));
    sub_021de90(at<void*>(n,0xf40));
    bool enabled=sub_00b74e0(chr(n));
    if (!entity || !enabled) return false;
    if (at<U32>(entity,0x48)-3>1) return false;
    if (resolve(entity,0x38) && sub_049c950(Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(entity,0x38)))) {
        auto player=resolve(entity,0x38);
        if (slot<bool>(at<void*>(player,0x1178),0x58)) return false;
        if (slot<bool>(g_156a488,0x50) && slot<void*>(player,0x7f8)) return false;
    }
    auto pos=sub_020cc60(entity);
    auto delta=pos.m-at<BoundFrame>(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(entity,0x10)),0xd0).GetLocatorWs().m_pos.m;
    auto sq=delta*delta;
    auto distance=UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq));
    if (distance[0]>at<float>((void*)GetCombatParams(chr(n)),8)) return false;
    int last=at<I32>(n,0x10d0);
    if (last>at<I32>(entity,0x28) || sub_086b7d0((Unk_NavCharacter*)n)) return false;
    if (slot<bool>(n,0xa28)) {
        if (!sub_00a47d0(n) && !sub_00a47e0(n)) return false;
        return ticks(n)-last>5999 || !slot<void*>(n,0x850);
    }
    if (slot<void*>(n,0x850) && at<U32>(slot<void*>(n,0x850),8)==0xac710200) {
        auto controllers=at<void*>(at<void*>(n,0x610),8);
        if (slot<bool>(at<void*>(controllers,8),0x60)) return false;
        return ticks(n)-last>=1500;
    }
    for (int i=2;i<=3;++i) {
        if (!sub_00c2390(chr(n),i)) return false;
        auto post=GetAssignedPost(chr(n),i);
        if (sub_06dab00(&post)) return false;
    }
    return true;
}

// @func 0x002430f0
bool ThrowGrenadeSkill::Think(Unk_Npc* n) { return sub_0242c60(this,n); }

// @func 0x00243100
void ThrowGrenadeSkill::OnEnter(Unk_Npc* n)
{
    at<U8>(config(n),0)|=4;
    at<U32>(at<void*>(n,0xf18),0x840)=2;
    at<U8>(this,0x7f)&=~1;
    if (!slot<bool>(n,0xa28)) transition(this,g_1587588);
    else if (sub_00a47d0(n) || sub_00a47e0(n)) transition(this,g_1587570);
    else at<U8>(this,0x7f)|=1;
}

// @func 0x002431d0
void sub_02431d0(ThrowGrenadeSkill* skill) { transition(skill,g_1587588); }

// @func 0x002431f0
void sub_02431f0(ThrowGrenadeSkill* skill) { transition(skill,g_1587570); }

// @func 0x00243210
bool ThrowGrenadeSkill::vf_30(Unk_Npc* n) { return !(at<U8>(this,0x7f)&1) && sub_0253a80(); }

// @func 0x00243230
void ThrowGrenadeSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x00243240
void ThrowGrenadeSkill::OnExit(Unk_Npc* n) { at<U8>(this,0x7f)&=~1; }

// @func 0x00243250
void ThrowGrenadeSkill::vf_80() {}

// @func 0x00243260
Unk_SkillState* sub_0243260(const Unk_SkillStateDesc* d,void*) { return new Unk_1496e38(d); }

// @func 0x002432a0
Unk_SkillState* sub_02432a0(const Unk_SkillStateDesc* d,void*) { return new Unk_1496e90(d); }

// @func 0x002432e0 sym=_ZN17ThrowGrenadeSkillD2Ev
// @func 0x00243300 sym=_ZN17ThrowGrenadeSkillD0Ev
ThrowGrenadeSkill::~ThrowGrenadeSkill() {}

// @func 0x00243330
U32 ThrowGrenadeSkill::vf_70() { return 0xa0; }

// @func 0x00243340
float ThrowGrenadeSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x00243350 sym=_ZN11Unk_1496e38D2Ev
// @func 0x00243360 sym=_ZN11Unk_1496e38D0Ev
Unk_1496e38::~Unk_1496e38() {}

// @func 0x00243370
void Unk_1496e38::OnEnter()
{
    auto n=GetNpc();
    auto entity=sub_009c740(chr(n));
    if (!entity) return;
    dialogue(n,0x3de912d5);
    BehaviorThrowGrenade::Params params;
    params.m_pos=sub_020b6c0(entity,sub_020cc60(entity));
    runner(n)->sub_010df00(n);
    auto b=new BehaviorThrowGrenade(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00243460
void Unk_1496e38::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00243480
bool Unk_1496e38::Eval()
{
    auto b=child(GetNpc());
    return b && !finished(b);
}

// @func 0x002434b0
void Unk_1496e38::vf_38() {}

// @func 0x002434c0
void Unk_1496e38::vf_40() {}

// @func 0x002434d0 sym=_ZN11Unk_1496e90D2Ev
// @func 0x002434e0 sym=_ZN11Unk_1496e90D0Ev
Unk_1496e90::~Unk_1496e90() {}

// @func 0x002434f0
void Unk_1496e90::OnEnter()
{
    auto n=GetNpc();
    if (!sub_009c740(chr(n))) return;
    NpcAndNearestAlly selector(chr(n),0,0,0);
    sub_00173a0(g_1565d90,0xea4e2edf,&selector,nullptr,nullptr);
    BehaviorDrawGrenade::Params params;
    runner(n)->sub_010df00(n);
    auto b=new BehaviorDrawGrenade(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x002435a0
void Unk_1496e90::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x002435c0
bool Unk_1496e90::Eval()
{
    auto b=child(GetNpc());
    return b && !finished(b);
}

// @func 0x002435f0 sym=_GLOBAL__sub_I_tu_0269.cpp
U32 g_1587560;
U32 g_1587564;
U32 g_1587568;
U32 g_158756c;
static struct Unk_Init1587560 {
    Unk_Init1587560() {
        g_1587560 = 0;
        g_1587564 = 150;
        g_1587568 = 300;
        g_158756c = 300;
    }
} s_init1587560;
Unk_SkillStateDesc g_1587570(sub_0243260,"Throw",3);
Unk_SkillStateDesc g_1587588(sub_02432a0,"DrawGrenade",3);
