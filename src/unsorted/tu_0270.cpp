// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 270, 0x0243660..0x024408c, 31 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/static-init.h"
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

class PickupFirearmSkill;
struct Unk_243930 {
    Unk_243930() : pos(_mm_setzero_ps()),limit(_mm_setzero_ps()),best(nullptr),distance(_mm_set1_ps(__FLT_MAX__)) {}
    Unk_Npc* npc;
    Unk_Vec4 pos,limit;
    Process* best;
    Unk_Vec4 distance;
};
Process* sub_0243790(PickupFirearmSkill*,Unk_Npc*,float);
bool sub_0243930(Process*,void*);

// Vtable 0x1496ee8
class PickupFirearmSkill : public Unk_Skill {
public:
    PickupFirearmSkill();
    ~PickupFirearmSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    const char* GetStateName() override;
    Unk_ProcessHandleRec* rec;
    U32 id;
    U32 pad_8c;
    bool exitRequested;
};

// Vtable 0x1496fb8
class Unk_1496fb8 : public Unk_SkillState {
public:
    Unk_1496fb8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496fb8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1497000
class Unk_1497000 : public Unk_SkillState {
public:
    Unk_1497000(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497000() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1497048
class Unk_1497048 : public Unk_SkillState {
public:
    Unk_1497048(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497048() override;
    void OnEnter() override {}
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_15875a8;   // MoveToWeapon
extern Unk_SkillStateDesc g_15875c0;   // PickupWeapon
extern Unk_SkillStateDesc g_15875d8;   // Exit

// @func 0x00243660
PickupFirearmSkill::PickupFirearmSkill() : Unk_Skill("PickupFirearmSkill")
{
    rec=nullptr;
    id=0;
    exitRequested=false;
}

// @func 0x002436b0
bool PickupFirearmSkill::Think(Unk_Npc* n) { return 0; }

// @func 0x002436c0
void PickupFirearmSkill::OnEnter(Unk_Npc* n)
{
    exitRequested=false;
    if (auto p=sub_0243790(this,n,15.f)) {
        // Q14: the handle (record, id) is read whole before it is stored, as the original loads both first.
        Unk_ProcessHandleRec* pRec=p->m_pHandle;
        U32 handleId=p->field_8c;
        rec=pRec;
        id=handleId;
        transition(this,g_15875a8);
    } else transition(this,g_15875d8);
}

// @func 0x00243790
Process* sub_0243790(PickupFirearmSkill*,Unk_Npc* n,float radius)
{
    Unk_243930 query;
    query.npc=n;
    query.pos=position(n);
    query.limit.m=_mm_set1_ps(radius);
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_c0,sub_0243930,&query);
    return query.best;
}

// @func 0x00243820
void sub_0243820(PickupFirearmSkill* skill) { transition(skill,g_15875d8); }

// @func 0x00243840
void sub_0243840(PickupFirearmSkill* skill) { transition(skill,g_15875a8); }

// @func 0x00243860
bool PickupFirearmSkill::vf_30(Unk_Npc* n)
{
    if (exitRequested) transition(this,g_15875d8);
    if (!rec || !id || !rec->m_pProcess || rec->m_pProcess->field_8c!=id)
        transition(this,g_15875d8);
    return sub_0253a80();
}

// @func 0x002438d0
void PickupFirearmSkill::vf_48(Unk_Npc* n) { exitRequested=true; }

// @func 0x002438e0
void PickupFirearmSkill::OnExit(Unk_Npc* n)
{
    rec=nullptr;
    id=0;
}

// @func 0x00243900
const char* PickupFirearmSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00243930
bool sub_0243930(Process* p,void* context)
{
    auto& query=*(Unk_243930*)context;
    if (!p) return true;
    Unk_Vec4 pos(_mm_setzero_ps());
    if (sub_0bebb00(at<void*>(p,0x38),0xc45de637)) {
        if (!sub_0a7f180(p,0xff44a856) || !sub_06c1070(p) || !slot<U32>(p,0x6b8)) return true;
    } else {
        if (at<U32>(p,0x30)!=0x262e333b || (at<U8>(p,0x425)&1)) return true;
        if (!sub_06bf260(at<U32>(p,0x500))) return true;
    }
    pos=position(p);
    auto delta=pos.m-query.pos.m;
    auto sq=delta*delta;
    auto distance=UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq));
    if (_mm_movemask_ps(_mm_cmplt_ps(distance,query.limit.m))!=15 ||
        _mm_movemask_ps(_mm_cmplt_ps(distance,query.distance.m))!=15) return true;
    if (!sub_0860500(sub_00b8630(chr(query.npc)),&pos,nullptr,.5f)) return true;
    Unk_FindNavMeshParams nav;
    nav.m_pos=pos;
    nav.m_radius=1;
    nav.m_yThreshold=.7f;
    nav.m_bindSpawnerId=0;
    nav.field_1c=0;
    nav.m_pPoly=nullptr;
    nav.m_pMesh=nullptr;
    sub_089a6e0(g_1520860,&nav);
    if (nav.m_pMesh) {
        query.best=p;
        query.distance.m=distance;
    }
    return true;
}

// @func 0x00243af0
Unk_SkillState* sub_0243af0(const Unk_SkillStateDesc* d,void*) { return new Unk_1496fb8(d); }

// @func 0x00243b30
Unk_SkillState* sub_0243b30(const Unk_SkillStateDesc* d,void*) { return new Unk_1497000(d); }

// @func 0x00243b70
void sub_0243b70(PickupFirearmSkill* skill) { transition(skill,g_15875c0); }

// @func 0x00243b90
Unk_SkillState* sub_0243b90(const Unk_SkillStateDesc* d,void*) { return new Unk_1497048(d); }

// @func 0x00243bd0 sym=_ZN18PickupFirearmSkillD2Ev
// @func 0x00243bf0 sym=_ZN18PickupFirearmSkillD0Ev
PickupFirearmSkill::~PickupFirearmSkill() {}

// @func 0x00243c20 sym=_ZN9Unk_Skill5vf_80Ev
// Unk_Skill's inline default virtual (unk/game-skill.h), emitted here with this TU's skill vtable;
// the base vtable 0x14981e0 holds the same address.

// @func 0x00243c30 sym=_ZN11Unk_1496fb8D2Ev
// @func 0x00243c40 sym=_ZN11Unk_1496fb8D0Ev
Unk_1496fb8::~Unk_1496fb8() {}

// @func 0x00243c50
void Unk_1496fb8::OnEnter()
{
    auto n=GetNpc();
    auto target=resolve(m_pOwner,0x80);
    if (!target) return;
    auto pos=position(target);
    if (!sub_08681a0(chr(n))->sub_089f9c0(pos,&pos,1)) return;
    runner(n)->sub_010df00(n);
    BehaviorMoveTo::Params params(0);
    auto frame=at<BoundFrame>(n,0xd0).GetParentSpace();
    params.m_pos.m=UnkQ_InvRotate(frame->m_rot.m,pos.m-frame->m_pos.m);
    params.field_44=1;
    params.field_94=2;
    params.field_4c=1;
    params.field_9c=1;
    auto b=new BehaviorMoveTo(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00243e30
void Unk_1496fb8::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00243e50
bool Unk_1496fb8::Eval()
{
    auto b=child(GetNpc());
    if (!b || (at<U32>(b,8)&3)==2) transition(m_pOwner,g_15875d8);
    else if ((at<U32>(b,8)&3)==3) transition(m_pOwner,g_15875c0);
    return true;
}

// @func 0x00243eb0 sym=_ZN11Unk_1497000D2Ev
// @func 0x00243ec0 sym=_ZN11Unk_1497000D0Ev
Unk_1497000::~Unk_1497000() {}

// @func 0x00243ed0
void Unk_1497000::OnEnter()
{
    auto n=GetNpc();
    auto skill=(PickupFirearmSkill*)m_pOwner;
    if (PickupItemImmediate(chr(n),Unk_ProcessFromHandle(at<Unk_ProcessHandle>(skill,0x80)))) {
        int duration=450;
        Unk_Vec4 color=_mm_set1_ps(1);
        sub_0037890(n,"Picked Up Firearm.",&duration,&color);
        skill->rec=nullptr;
        skill->id=0;
        transition(skill,g_15875d8);
    }
}

// @func 0x00243fd0
bool Unk_1497000::Eval() { return true; }

// @func 0x00243fe0 sym=_ZN11Unk_1497048D2Ev
// @func 0x00243ff0 sym=_ZN11Unk_1497048D0Ev
Unk_1497048::~Unk_1497048() {}

// @func 0x00244000
bool Unk_1497048::Eval() { return slot<bool>(GetNpc(),0x9b0,0); }

// @func 0x00244020 sym=_GLOBAL__sub_I_tu_0270.cpp
static Unk_StaticWord g_15875a0(0);
static struct Unk_Init15875a0 {
    Unk_Init15875a0() {
    }
} s_init15875a0;
Unk_SkillStateDesc g_15875a8(sub_0243af0,"MoveToWeapon",3);
Unk_SkillStateDesc g_15875c0(sub_0243b30,"PickupWeapon",3);
Unk_SkillStateDesc g_15875d8(sub_0243b90,"Exit",3);
