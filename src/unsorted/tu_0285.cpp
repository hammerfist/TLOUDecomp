// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 285, 0x0255b20..0x02568fb, 31 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/game-net.h"
#include "unk/behavior-cover-children.h"


// Vtable 0x14985e0
class PickupWeaponSkill : public Unk_Skill {
public:
    PickupWeaponSkill();
    ~PickupWeaponSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    Unk_ProcessHandleRec* rec;
    U32 id,pad;
    U8 flags;
    Process* sub_0255cf0(Unk_Npc*);
};

// Vtable 0x14986b0
class Unk_14986b0 : public Unk_SkillState {
public:
    Unk_14986b0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14986b0() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    I32 field_1c=0,sent=0;
};

// Vtable 0x1498708
class Unk_1498708 : public Unk_SkillState {
public:
    Unk_1498708(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498708() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    I32 field_1c=0;
};

extern Unk_SkillStateDesc g_1587b40;   // Move
extern Unk_SkillStateDesc g_1587b58;   // Pickup

// @func 0x00255b20
PickupWeaponSkill::PickupWeaponSkill() : Unk_Skill("PickupWeaponSkill")
{
    rec=nullptr;
    id=0;
    flags&=~1;
}

// @func 0x00255b70
const char* PickupWeaponSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00255ba0
bool sub_0255ba0(PickupWeaponSkill*) { return false; }

// @func 0x00255bb0
bool PickupWeaponSkill::Think(Unk_Npc* n)
{
    auto group=sub_021de90(at<void*>(n,0xf40));
    auto e=sub_009c740(chr(n));
    if (group->sub_01ffc60() && e) {
        Unk_AiFrame time;
        time.m_value=1200;
        sub_020d0c0(e,-1,time);
    }
    // Original returns false even after the query.
    return false;
}

// @func 0x00255c10
void PickupWeaponSkill::OnEnter(Unk_Npc* n)
{
    at<U8>(config(n),0)|=4;
    at<I32>(at<void*>(n,0xf18),0x840)=2;
    transition(this,g_1587b40);
    auto target=sub_0255cf0(n);
    rec=target?target->m_pHandle:nullptr;
    id=target?target->field_8c:0;
    flags&=~1;
}

// @func 0x00255cd0
void sub_0255cd0(PickupWeaponSkill* skill) { transition(skill,g_1587b40); }

// @func 0x00255cf0
Process* PickupWeaponSkill::sub_0255cf0(Unk_Npc* n)
{
    AiThreatGroup group;
    group.sub_01ffa00();
    sub_021eee0(at<void*>(n,0xf40),&group);
    Process* result=nullptr;
    float best=__FLT_MAX__;
    for (I32 i=0;i<group.sub_01ffbd0();++i) {
        auto e=group.GetThreat(i);
        auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(e,0x38));
        // The original assumes that the entity resolves here.
        if (sub_0bebb00(at<void*>(p,0x38),0x262e333b)) {
            if (sub_0a7f180(p,0x8eb432dc)) continue;
            auto def=sub_06be9d0(at<U32>(p,0x500));
            if (def && at<I32>((void*)def,0xc)==6 && slot<void*>(n,0x718)) continue;
        }
        if (sub_0bebb00(at<void*>(p,0x38),0x7b10e2e3) && slot<void*>(n,0x718)) continue;
        if (sub_020c9f0(e,e->field_78).m_value>149) continue;
        auto pos=at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto delta=pos.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        auto dist=UnkV_Dot3(delta,delta)[0];
        if (dist<best) {
            best=dist;
            result=p;
        }
    }
    return result;
}

// @func 0x00255f90
bool PickupWeaponSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0253a80(); }

// @func 0x00255fb0
void PickupWeaponSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00255fc0
void PickupWeaponSkill::OnExit(Unk_Npc* n)
{
    flags&=~1;
    if (g_15dee08[0x32])
        if (auto p=resolve(this,0x80)) sub_041d5e0((Process*)n,at<U32>(p,0xa8));
}

// @func 0x00256070
void PickupWeaponSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    if (event->m_message==0x91a4997d) vf_48(n);
    else if (event->m_message==0x4825a9f1) transition(this,g_1587b58);
}

// @func 0x002560a0
void sub_02560a0(PickupWeaponSkill* skill) { transition(skill,g_1587b58); }

// @func 0x002560c0
void PickupWeaponSkill::vf_80() {}

// @func 0x002560d0
Unk_SkillState* sub_02560d0(const Unk_SkillStateDesc* d,void*) { return new Unk_14986b0(d); }

// @func 0x00256120
Unk_SkillState* sub_0256120(const Unk_SkillStateDesc* d,void*) { return new Unk_1498708(d); }

// @func 0x00256160 sym=_ZN17PickupWeaponSkillD2Ev
// @func 0x00256180 sym=_ZN17PickupWeaponSkillD0Ev
PickupWeaponSkill::~PickupWeaponSkill() {}

// @func 0x002561b0
U32 PickupWeaponSkill::vf_70() { return 0xa0; }

// @func 0x002561c0
float PickupWeaponSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x002561d0 sym=_ZN11Unk_14986b0D2Ev
// @func 0x002561e0 sym=_ZN11Unk_14986b0D0Ev
Unk_14986b0::~Unk_14986b0() {}

// @func 0x002561f0
void Unk_14986b0::OnEnter()
{
    if (!resolve(m_pOwner,0x80)) return;
    auto n=GetNpc();
    auto pos=at<BoundFrame>(resolve(m_pOwner,0x80),0xd0).GetLocatorWs().m_pos;
    auto frame=at<BoundFrame>(n,0xd0).GetParentSpace();
    auto local=UnkQ_InvRotate(frame->m_rot.m,pos.m-frame->m_pos.m);
    BehaviorMoveTo::Params params(0);
    params.m_pos.m=local;
    params.field_94=0;
    params.field_4c=1;
    params.field_9c=2;
    params.field_44=params.field_48=-1;
    params.m_lookAim=Unk_LookAimMode_1494f40();
    moveTo(n,params);
    sent=0;
}

// @func 0x00256490
bool Unk_14986b0::Eval()
{
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(m_pOwner,0x80));
    if (!p) return false;
    auto n=GetNpc();
    auto b=child(n);
    at<BoundFrame>(p,0xd0).GetLocatorWs();
    at<BoundFrame>(n,0xd0).GetLocatorWs();
    if (b && !finished(b)) return true;
    if (sent) return ticks(n)-sent<=1500;
    auto owner=(Process*)n;
    Unk_BoxedValue result,params[4]={};
    sub_0a71ca0(&result,owner->m_pHandle,owner->field_8c,0x67a8a308,p->m_pHandle,p->field_8c,
                 params,params+1,params+2,params+3);
    sent=ticks(n);
    return true;
}

// @func 0x00256640
void Unk_14986b0::vf_38() {}

// @func 0x00256650
void Unk_14986b0::vf_40() {}

// @func 0x00256660 sym=_ZN11Unk_1498708D2Ev
// @func 0x00256670 sym=_ZN11Unk_1498708D0Ev
Unk_1498708::~Unk_1498708() {}

// @func 0x00256680
void Unk_1498708::OnEnter()
{
    auto n=GetNpc();
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(m_pOwner,0x80));
    runner(n)->DestroyChildBehavior(n);
    runner(n)->sub_010df00(n);
    BehaviorPickUp::Params params;
    params.m_hObjRec=p?p->m_pHandle:nullptr;
    params.m_hObjId=p?p->field_8c:0;
    params.m_heldItem=false;
    auto b=new BehaviorPickUp(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x002567a0
void Unk_1498708::OnExit()
{
    auto s=(PickupWeaponSkill*)m_pOwner;
    runner(GetNpc())->DestroyChildBehavior(GetNpc());
    s->rec=nullptr;
    s->id=0;
}

// @func 0x002567e0
bool Unk_1498708::Eval()
{
    if (!resolve(m_pOwner,0x80)) return false;
    auto b=child(GetNpc());
    return b && !finished(b);
}

// @func 0x00256890 sym=_GLOBAL__sub_I_tu_0285.cpp
U32 g_1587b30;
U32 g_1587b34;
U32 g_1587b38;
U32 g_1587b3c;
static struct Unk_Init1587b30 {
    Unk_Init1587b30() {
        g_1587b30 = 0;
        g_1587b34 = 150;
        g_1587b38 = 300;
        g_1587b3c = 300;
    }
} s_init1587b30;
Unk_SkillStateDesc g_1587b40(sub_02560d0,"Move",3);
Unk_SkillStateDesc g_1587b58(sub_0256120,"Pickup",3);
