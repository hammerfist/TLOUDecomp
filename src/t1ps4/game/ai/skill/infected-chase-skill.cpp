// t1ps4/src/game/ai/skill/infected-chase-skill.cpp
// TU 288, 0x0258370..0x025c8b6, 80 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/startup.h"
bool sub_0136d30(Unk_Npc*);
bool sub_0137410(Unk_Npc*,const Unk_Vec4*);
float sub_0137330(Unk_Npc*);
void sub_021e600(void*,AiThreatGroup*);
void sub_00d3a60(Unk_NpcManager*,Character*);
bool sub_086a540(Unk_NavCharacter*,U32);
Unk_AiEntity* GetEntityByGuid(void*,U32);
bool sub_0135f30(Character*,Unk_ProcessHandle,void*,I32);

static const I32 unset=I32(0xc0000000);
static I32 max300(I32 x) { return x>=300?x:300; }
static I32 age(Unk_Npc* n) {
    auto stamp=at<I32>(n,0x44fc);
    if (stamp==unset) return 18000;
    auto age=ticks(n)-stamp;
    return age>18000?18000:age;
}
static void* params(Unk_Npc* n) { return (void*)sub_0133640(chr(n)); }
static void notifyNpc(Unk_Npc* n,U32 id) {
    Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},empty={};
    sub_0777390(&g_1642b90,id,&actor,&empty,&empty,&empty);
}
static void chaseDialogue(Unk_Npc* n,U32 id) {
    if (!slot<bool>(slot<void*>(n,0x370),0xd8)) sub_0132e00(id,chr(n),0xe871ca39);
    if (sub_0137fb0(n)) sub_0137fd0(n,0,0);
}
static void endPursuit(Unk_Npc* n) {
    auto nav=sub_08681a0(chr(n));
    at<void*>(nav,0x70)=nullptr;
    at<I32>(nav,0x78)=0;
    Unk_AiPostRef empty={};
    empty.m_10=-1;
    empty.m_38=empty.m_3a=-1;
    sub_00c2630(chr(n),&empty);
    sub_0138050(n,0,0);
    sub_00c0e30(chr(n));
    runner(n)->DestroyChildBehavior(n);
}
static void setNavTarget(Unk_Npc* n) {
    auto nav=sub_08681a0(chr(n));
    auto p=slot<Process*>(n,0xb90);
    at<Unk_ProcessHandleRec*>(nav,0x70)=p?p->m_pHandle:nullptr;
    at<U32>(nav,0x78)=p?p->field_8c:0;
}

// Vtable 0x1498a48
class InfectedChaseSkill : public Unk_Skill {
public:
    InfectedChaseSkill();
    ~InfectedChaseSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_58() override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    I32 cachedPeriod,cachedTick,failedAt,selector;
    float radius;
    I32 duration,lastPause;
    U8 flags;
    Unk_AiEntity* current();
    bool shouldPause();
    bool tracking(const I32*);
    bool canMelee(const I32*);
    bool canCharge(const I32*);
    bool ready(const I32*);
    bool inRange(const I32*,float);
    bool nearTarget();
    Unk_AiFrame pauseDuration();
    bool GetApproachPosPs(Unk_Vec4*);
    void setMode(I32);
    bool retry(Behavior*);
    void retarget();
    // +0x90 also uses EDX for the mode in the binary.
    float sub_0259530(void*,U32);
    __m128 direction(bool track) {
        auto rotation=at<Unk_Vec4>(m_pOwner,0x120).m;
        if (track) if (auto e=current()) {
            auto d=sub_020cc60(e).m-at<Unk_Vec4>(m_pOwner,0x110).m;
            return UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
        }
        return UnkQ_Rotate(rotation,_mm_setr_ps(0,0,1,0));
    }
    BehaviorMoveTo* moveChild(Unk_Npc* n) {
        auto b=child(n);
        if (!b || !sub_0bebb00(at<void*>(b,0x18),0xba209099) || !sub_00c2730(chr(n))) b=nullptr;
        return retry(b)?nullptr:(BehaviorMoveTo*)b;
    }
    void updateMove(Unk_Npc* n,BehaviorMoveTo* b,I32 kind) {
        Unk_Vec4 point;
        if (!GetApproachPosPs(&point)) return;
        auto d=b->sub_010c6f0(n).m-point.m;
        if (UnkV_Dot3(d,d)[0]>1.f) {
            b->sub_010c9c0(n,&point,kind);
            setNavTarget(n);
        } else if (nearTarget()) retarget();
    }
    bool beginMove(I32 kind) {
        auto n=m_pOwner;
        Unk_Vec4 pos;
        if (!GetApproachPosPs(&pos)) return false;
        auto settings=params(n);
        auto nav=(Unk_NavCharacter*)n;
        sub_08682c0(nav);
        int offset=(kind==2 && sub_086a540(nav,2))?0x134:sub_086a540(nav,1)?0x130:0x12c;
        U32 value=at<U32>(settings,offset);
        sub_00c0e20(chr(n));
        sub_0137fd0(n,kind==2?0xe063e46c:0xeb14cb96,value);
        float time=at<float>(settings,0x110);
        sub_0138050(n,time,time);
        setNavTarget(n);
        BehaviorMoveTo::Params cfg(0);
        cfg.m_pos=pos;
        cfg.field_44=-1.f;
        cfg.field_4c=kind;
        cfg.m_lookAim=Unk_LookAimMode_1494f88();
        cfg.field_94=1;
        if (kind==1) cfg.field_98=1;
        moveTo(n,cfg);
        return true;
    }
};

// Vtable 0x1498b18
class Unk_1498b18 : public Unk_SkillState {
public:
    Unk_1498b18(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498b18() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498b60
class Unk_1498b60 : public Unk_SkillState {
public:
    Unk_1498b60(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498b60() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498ba8
class Unk_1498ba8 : public Unk_SkillState {
public:
    Unk_1498ba8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498ba8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool startMove();
};

// Vtable 0x1498bf0
class Unk_1498bf0 : public Unk_SkillState {
public:
    Unk_1498bf0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498bf0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool startMove();
};

// Vtable 0x1498c38
class Unk_1498c38 : public Unk_SkillState {
public:
    Unk_1498c38(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498c38() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void checkNearby(Unk_AiEntity*);
};

// Vtable 0x1498c80
class Unk_1498c80 : public Unk_SkillState {
public:
    Unk_1498c80(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498c80() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498cc8
class Unk_1498cc8 : public Unk_SkillState {
public:
    Unk_1498cc8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498cc8() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587c60;   // Announce
extern Unk_SkillStateDesc g_1587c78;   // Pause
extern Unk_SkillStateDesc g_1587c30;   // Chase
extern Unk_SkillStateDesc g_1587c48;   // Charge
extern Unk_SkillStateDesc g_1587c00;   // MeleeCharge
extern Unk_SkillStateDesc g_1587c18;   // Avoid
extern Unk_SkillStateDesc g_1587c90;   // Exit

// @func 0x00258370
InfectedChaseSkill::InfectedChaseSkill() : Unk_Skill("InfectedChaseSkill")
{
    at<U8>(this,0x7f)=0;
    cachedPeriod=0;
    cachedTick=0;
    failedAt=unset;
    selector=-1;
    radius=0;
    duration=0;
    lastPause=unset;
    flags=(flags&0xf0)|8;
}

// @func 0x002583e0
bool InfectedChaseSkill::Think(Unk_Npc* n)
{
    if (sub_00a07b0(chr(n))==this) return true;
    auto e=current();
    if (!e) return false;
    I32 period=age(n);
    return (at<U8>(e,0x1ff)&1) || sub_0136d30(n) || shouldPause() || tracking(&period);
}

// @func 0x002584b0
Unk_AiEntity* InfectedChaseSkill::current()
{
    auto n=m_pOwner;
    return UpdateCurrentEntity(n,sub_00ac0e0((Process*)n)!=this || (at<U8>(n,0x452c)&64));
}

// @func 0x002584f0
bool InfectedChaseSkill::shouldPause()
{
    auto n=m_pOwner;
    if ((flags&4) || at<I32>(n,0x44fc)!=unset) return false;
    auto e=current();
    if (!e || sub_020c9f0(e,at<Unk_AiFrame>(e,0x28)).m_value>=300) return false;
    auto point=predicted(e);
    return sub_0137410(n,&point);
}

// @func 0x002585c0
bool InfectedChaseSkill::tracking(const I32* period)
{
    auto e=current();
    if (!e) return false;
    I32 threshold=(at<U8>(e,0x1fd)&64)?now()-at<I32>(e,0x164):max300(*period);
    auto& cached=at<U8>(this,0x7f);
    if (cachedTick==now()) {
        if (threshold<=cachedPeriod && !cached) return false;
        if (threshold>=cachedPeriod && cached) return true;
    }
    cachedTick=now();
    cachedPeriod=threshold;
    cached=0;
    auto n=m_pOwner;
    if (sub_0869260((Unk_NavCharacter*)n)) return false;
    Unk_AiFrame limit;
    limit.m_value=threshold;
    if (sub_020d0c0(e,-1,limit) || sub_0137760(n,e,&threshold)==1 ||
        ((at<U32>(e,0x1fc)&0x100000) && sub_020c9f0(e,at<Unk_AiFrame>(e,0x168)).m_value<threshold) ||
        (at<U32>(e,0x1fc)&0x1000000)) cached=1;
    return cached!=0;
}

// @func 0x00258750
void InfectedChaseSkill::OnEnter(Unk_Npc* n)
{
    auto e=current();
    sub_0869fc0(chr(n),-1.f);
    auto settings=params(n);
    int level=sub_0649970();
    if (e && (at<U8>(e,0x1fd)&64)) {
        sub_020c310(e);
        sub_0132e00(0x5f0e0261,chr(n),0xe871ca39);
    } else if (sub_01371d0(e)) notifyNpc(n,0xaa65cb63);
    else if (level!=3) {
        auto p=resolve(e,0x38);
        if (p && at<U32>(p,0x30)==0xa5a63e9b) notifyNpc(n,0x77d5ef96);
        sub_0132e00(0xa91cac5b,chr(n),0xe871ca39);
    }
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,0);
    if (auto ctrl=slot<void*>(n,0xb80,1)) {
        at<U8>(ctrl,10)=0;
        at<U8>(ctrl,8)&=~1;
    }
    selector=-1;
    flags&=~1;
    bool pause=shouldPause();
    flags=(flags&~6)|(pause?2:0);
    duration=I32(sub_0104ae0(at<float>(settings,0x50),at<float>(settings,0x54))*300.f);
    radius=sub_0104ae0(at<float>(settings,0x60),at<float>(settings,0x64));
    I32 elapsed=18000;
    if (at<I32>(n,0x44fc)==unset) sub_0137310(n,true);
    else elapsed=age(n);
    bool forceCharge=false;
    if (e && (at<U8>(e,0x1ff)&1)) forceCharge=at<U8>(settings,0x98);
    else if (!sub_0136d30(n) && (level!=3 || (flags&2))) {
        transition(this,(flags&2)?g_1587c78:g_1587c60);
        return;
    }
    if (canMelee(&elapsed)) transition(this,g_1587c00);
    else if (forceCharge || canCharge(&elapsed)) transition(this,g_1587c48);
    else transition(this,g_1587c30);
}

// @func 0x00258c00
void sub_0258c00(InfectedChaseSkill* skill) { transition(skill,g_1587c78); }

// @func 0x00258c20
void sub_0258c20(InfectedChaseSkill* skill) { transition(skill,g_1587c60); }

// File-local: the window sits in an 8-aligned slot (rbp-0x20 [V 0x258ca0]; also rbp-0x68 in
// canCharge), the placement of a class object.  INFERRED: a 4-byte wrapper; UNRESOLVED: the
// original type.
struct Unk_ChaseWindow { I32 m_value; };

// @func 0x00258c40
bool InfectedChaseSkill::canMelee(const I32* period)
{
    if (!at<void*>(m_pOwner,0x1000) || !current()) return false;
    Unk_ChaseWindow window;
    window.m_value=max300(*period);
    return tracking(&window.m_value);
}

// @func 0x00258cc0
void sub_0258cc0(InfectedChaseSkill* skill) { transition(skill,g_1587c00); }

// @func 0x00258ce0
bool InfectedChaseSkill::canCharge(const I32* period)
{
    auto n=m_pOwner;
    auto e=current();
    if (!e || sub_01371d0(e)) return false;
    auto settings=params(n);
    auto value=slot<float>(at<void*>(n,0x3e8),0x108);
    if (!(at<float>(settings,0x94)>=value)) return false;
    I32 window=max300(*period);
    if (!tracking(&window)) return false;
    float distance=sub_0137330(n);
    if (distance==-1.f) distance=lengthFromSq(horizontalSq(e));
    float min=at<float>(settings,0x84);
    return distance>min && distance<min+at<float>(settings,0x90);
}

// @func 0x00258ee0
void sub_0258ee0(InfectedChaseSkill* skill) { transition(skill,g_1587c48); }

// @func 0x00258f00
void sub_0258f00(InfectedChaseSkill* skill) { transition(skill,g_1587c30); }

// @func 0x00258f20
bool InfectedChaseSkill::vf_30(Unk_Npc* n)
{
    AiThreatGroup list;
    list.sub_01ffa00();
    sub_021e600(at<void*>(n,0xf40),&list);
    if (!sub_009c740(chr(n)) && !list.sub_01ffbd0()) vf_48(n);
    auto st=m_fsm.m_pState;
    if ((flags&1) && (!st || at<U32>((void*)st->field_10,0x10)!=0xe5fee850)) transition(this,g_1587c90);
    {
        Unk_NpcManagerAccessB access;
        sub_00d3a60(access.m_pMgr,(Character*)n);
    }
    return sub_0253a80();
}

// @func 0x00259030
void sub_0259030(InfectedChaseSkill* skill) { transition(skill,g_1587c90); }

// @func 0x00259050
void InfectedChaseSkill::OnExit(Unk_Npc* n) { at<I32>(n,0x44c8)=0; }

// @func 0x00259060
void InfectedChaseSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00259070
void InfectedChaseSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    auto settings=params(n);
    switch (at<U32>(event,0)) {
    case 0x7b16eafd: {
        float a=at<float>(settings,0x10c),b=at<float>(settings,0x110);
        if (event->m_numParams>0) {
            auto anim=sub_09f99e0(sub_07dcc00((NdGameObject*)n),event->m_params[0].m_value);
            if (anim) {
                float length=sub_09dc500(anim);
                a+=length;
                b+=length;
            }
        }
        sub_0138050(n,a,b);
        return;
    }
    case 0xa6542646: {
        auto e=current();
        auto other=e?sub_07be670(resolve(e,0x38)):nullptr;
        answer(event,!slot<bool>(n,0xd68,other));
        return;
    }
    case 0xf664a5bb: answer(event,flags&2); return;
    case 0x4a884ea9: {
        auto st=m_fsm.m_pState;
        if (st && ((void*)st->field_10==&g_1587c00 || (void*)st->field_10==&g_1587c18)) answer(event,true);
        return;
    }
    case 0x8445aef4: {
        auto value=event->m_numParams>0?event->m_params:&g_17697c0;
        auto p=(Process*)Unk_AsBoxed(value)->GetPointer();
        auto target=slot<Unk_ProcessHandle>(n,0xb98);
        if (target.m_pRec!=(p?p->m_pHandle:nullptr) || target.m_id!=(p?p->field_8c:0)) return;
        auto& settings=at<void*>(n,0x1000);
        if (settings && !at<U8>(settings,0x38)) settings=nullptr;
        break;
    }
    }
    forward(n,event);
}

// @func 0x00259360
I32 InfectedChaseSkill::vf_b8(void* a,void* b,void* c,void* d) { return -1; }

// @func 0x00259370
bool InfectedChaseSkill::vf_58()
{
    auto e=current();
    if (!e) return false;
    auto p=resolve(e,0x38);
    if (!p) return false;
    auto actual=position(p);
    auto delta=sub_02118a0(e,predicted(e)).m-actual.m;
    return !(UnkV_Dot3(delta,delta)[0]>9.f) || sub_020c9f0(e,at<Unk_AiFrame>(e,0x28)).m_value<=300;
}

// @func 0x002594f0
Unk_AiEntity* sub_02594f0(InfectedChaseSkill* s) { return s->current(); }

// @func 0x00259530
float InfectedChaseSkill::sub_0259530(void*,U32 index)
{
    auto n=m_pOwner;
    auto settings=params(n);
    auto state=m_fsm.m_pState;
    auto desc=state?(void*)state->field_10:nullptr;
    float score=sub_0135d10(chr(n),index);
    float scale=desc==&g_1587c48 || desc==&g_1587c00?at<float>(settings,0x34):
                desc==&g_1587c30?at<float>(settings,0x30):1.f;
    return score*scale*((at<U8>(n,0x452c)&64)?at<float>(settings,0x24):1.f);
}

// @func 0x002595f0
const char* InfectedChaseSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00259620
void InfectedChaseSkill::vf_80() {}

// @func 0x00259630
bool InfectedChaseSkill::ready(const I32* elapsed)
{
    auto n=m_pOwner;
    if ((flags&4) || ticks(n)-lastPause<600) return false;
    if (slot<bool>(slot<void*>(at<void*>(n,0x610),0x38),0x1f0)) return false;
    auto settings=params(n);
    auto e=current();
    if (e) {
        if (at<U8>(e,0x1ff)&1) return false;
        auto here=at<Unk_Vec4>(n,0x110);
        auto point=sub_020cc60(e);
        auto delta=point.m-here.m;
        auto distSq=UnkV_Dot3(delta,delta)[0];
        float min=at<float>(settings,0x60);
        if (distSq<min*min) return false;
        auto v=at<Unk_Vec4>(e,0xb0).m;
        if (distSq<radius*radius && lengthFromSq(UnkV_Dot3(v,v)[0])<.1f &&
            sub_08693c0((Unk_NavCharacter*)n)->sub_089f6c0(here,point)) return true;
    }
    return !(at<float>(settings,0x54)<0.f) && *elapsed>=duration;
}

// @func 0x00259830
bool InfectedChaseSkill::inRange(const I32* period,float margin)
{
    auto n=m_pOwner;
    if (at<void*>(n,0x1000)) return false;
    auto e=current();
    if (!e) return false;
    auto p=sub_07be670(resolve(e,0x38));
    if (!p || !slot<bool>(n,0xd68,p) || sub_01371d0(e)) return false;
    I32 window=max300(*period);
    if (!tracking(&window)) return false;
    float distance=sub_0137330(n);
    if (distance==-1.f) distance=lengthFromSq(horizontalSq(e));
    return at<float>(params(n),0x84)+margin>=distance;
}

// @func 0x00259ac0
bool InfectedChaseSkill::nearTarget()
{
    auto e=current();
    return e && sub_020ec50(e) && lengthFromSq(horizontalSq(e))<6.f;
}

// @func 0x00259c30
Unk_AiFrame InfectedChaseSkill::pauseDuration()
{
    auto settings=params(m_pOwner);
    Unk_AiFrame time;
    time.m_value=I32(sub_0104ae0(at<float>(settings,0xc0),at<float>(settings,0xc4))*300.f);
    return time;
}

// @func 0x00259c70
bool InfectedChaseSkill::GetApproachPosPs(Unk_Vec4* out)
{
    RECON_ASSERT(out,"pOutPosPs","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/infected-chase-skill.cpp","GetApproachPosPs",0x2cf);
    auto n=m_pOwner;
    auto ctrl=slot<void*>(n,0xb80,1);
    if (!ctrl) return false;
    auto e=current();
    if (!e) return false;
    bool special=sub_01371d0(e);
    if (selector!=(special?14:13) || at<U8>(ctrl,10)!=(special?4:1)) {
        selector=special?14:13;
        sub_02326e0(ctrl,special?3:0);
        at<U8>(ctrl,10)=special?4:1;
        ResetSelector(chr(n),selector,true);
    }
    if (special) {
        auto point=predicted(e);
        at<U8>(n,0xcd6)|=128;
        at<Unk_Vec4>(n,0x3180)=point;
    }
    if (!sub_00c2390(chr(n),selector)) return false;
    auto post=GetAssignedPost(chr(n),selector);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    auto mesh=sub_08990d0((const Unk_NavMeshHandle*)sub_08681a0(chr(n)));
    if (mesh) {
        auto& loc=at<Locator>(mesh,0x80);
        Unk_Vec4 from(UnkQ_InvRotate(loc.m_rot.m,sub_06da8a0(&post).m-loc.m_pos.m));
        Unk_Vec4 to(UnkQ_InvRotate(loc.m_rot.m,predicted(e).m-loc.m_pos.m));
        if (sub_08681a0(chr(n))->sub_089f6c0(from,to)) {
            *out=sub_020cc60(e);
            return true;
        }
    }
    *out=localPost(n,post);
    return true;
}

// @func 0x0025a090
void InfectedChaseSkill::setMode(I32 value) { mode(m_pOwner,(at<U8>(m_pOwner,0x452c)&64)?1:value); }

// @func 0x0025a0c0
bool InfectedChaseSkill::retry(Behavior* b)
{
    if (b && (at<U32>(b,8)&3)==2) {
        if (failedAt==unset) failedAt=now();
        return now()-failedAt<150;
    }
    failedAt=unset;
    return false;
}

// @func 0x0025a130
void InfectedChaseSkill::retarget()
{
    auto n=m_pOwner;
    auto e=current();
    if (e) {
        at<U8>(e,0x1ff)&=~1;
        sub_020c1b0(e,true);
        sub_0132e00(0x32499343,chr(n),0xe871ca39);
    }
    auto next=current();
    if (next && next!=e) OnEnter(n);
    else vf_48(n);
}

// @func 0x0025a200
Unk_SkillState* sub_025a200(const Unk_SkillStateDesc* d,void*) { return new Unk_1498b18(d); }

// @func 0x0025a240
Unk_SkillState* sub_025a240(const Unk_SkillStateDesc* d,void*) { return new Unk_1498b60(d); }

// @func 0x0025a280
Unk_SkillState* sub_025a280(const Unk_SkillStateDesc* d,void*) { return new Unk_1498ba8(d); }

// @func 0x0025a2c0
Unk_SkillState* sub_025a2c0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498bf0(d); }

// @func 0x0025a300
Unk_SkillState* sub_025a300(const Unk_SkillStateDesc* d,void*) { return new Unk_1498c38(d); }

// @func 0x0025a340
Unk_SkillState* sub_025a340(const Unk_SkillStateDesc* d,void*) { return new Unk_1498c80(d); }

// @func 0x0025a380
void sub_025a380(InfectedChaseSkill* skill) { transition(skill,g_1587c18); }

// @func 0x0025a3a0
Unk_SkillState* sub_025a3a0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498cc8(d); }

// @func 0x0025a3e0 sym=_ZN18InfectedChaseSkillD2Ev
// @func 0x0025a400 sym=_ZN18InfectedChaseSkillD0Ev
InfectedChaseSkill::~InfectedChaseSkill() {}

// @func 0x0025a430 sym=_ZN11Unk_1498b18D2Ev
// @func 0x0025a440 sym=_ZN11Unk_1498b18D0Ev
Unk_1498b18::~Unk_1498b18() {}

// @func 0x0025a450
void Unk_1498b18::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    s->current();
    s->setMode(2);
    at<I32>(n,0x450c)=0x70000000;
    sub_0135bc0(n,"announce");
    if (slot<bool>(g_156a488,0x50)) {
        auto point=position(n);
        sub_01d0bb0(0x3fa66a31,&point,(Process*)n,0,1.f);
    }
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    auto direction=UnkQ_Rotate(parent->m_rot.m,s->direction(true));
    BehaviorSurprise::Params params;
    params.point=position(n).m+direction;
    params.mode=0;
    params.field_24=sub_08682a0((Unk_NavCharacter*)n);
    params.field_28=false;
    startChild<BehaviorSurprise>(n,params);
}

// @func 0x0025a760
void Unk_1498b18::OnExit()
{
    auto n=GetNpc();
    sub_0135bc0(n,"no-change");
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0025a7a0
bool Unk_1498b18::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    if (active(n,0x2fabca6d) && !sub_0136d30(n)) return true;
    I32 period=18000;
    if (s->canMelee(&period)) transition(s,g_1587c00);
    else {
        period=ticks(n)-field_18;
        transition(s,s->canCharge(&period)?g_1587c48:g_1587c30);
    }
    return true;
}

// @func 0x0025a8c0 sym=_ZN11Unk_1498b60D2Ev
// @func 0x0025a8d0 sym=_ZN11Unk_1498b60D0Ev
Unk_1498b60::~Unk_1498b60() {}

// @func 0x0025a8e0
void Unk_1498b60::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    s->setMode(2);
    at<I32>(n,0x450c)=0x70000000;
    BehaviorInfectedCanvass::Params params;
    params.other=s->direction(s->flags&2);
    params.duration=1.f;
    params.flags|=2;
    startChild<BehaviorInfectedCanvass>(n,params);
}

// @func 0x0025aac0
void Unk_1498b60::OnExit()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto settings=params(n);
    s->flags&=~2;
    s->lastPause=now();
    s->duration=I32(sub_0104ae0(at<float>(settings,0x50),at<float>(settings,0x54))*300.f);
    s->radius=sub_0104ae0(at<float>(settings,0x60),at<float>(settings,0x64));
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0025ab50
bool Unk_1498b60::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    if (active(n,0xa11a0243) && !sub_0136d30(n)) return true;
    I32 elapsed=ticks(n)-field_18;
    if (s->canMelee(&elapsed)) transition(s,g_1587c00);
    else {
        elapsed=ticks(n)-field_18;
        transition(s,s->canCharge(&elapsed)?g_1587c48:g_1587c30);
    }
    return true;
}

// @func 0x0025ac90 sym=_ZN11Unk_1498ba8D2Ev
// @func 0x0025aca0 sym=_ZN11Unk_1498ba8D0Ev
Unk_1498ba8::~Unk_1498ba8() {}

// @func 0x0025acb0
void Unk_1498ba8::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    s->setMode(2);
    at<I32>(GetNpc(),0x450c)=s->pauseDuration().m_value;
}

// @func 0x0025ad20
void Unk_1498ba8::OnExit() { endPursuit(GetNpc()); }

// @func 0x0025adc0
bool Unk_1498ba8::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=s->moveChild(n);
    I32 elapsed=ticks(n)-field_18;
    if (s->canMelee(&elapsed)) transition(s,g_1587c00);
    else if (s->canCharge(&elapsed)) transition(s,g_1587c48);
    else {
        I32 window=ticks(n)-field_18+300;
        if (s->inRange(&window,0.f)) transition(s,g_1587c18);
        else {
            elapsed=ticks(n)-field_18;
            if (s->ready(&elapsed)) transition(s,g_1587c78);
            else if (!b) startMove();
            else {
                chaseDialogue(n,0x2302da0b);
                if (finished(b)) s->retarget();
                else s->updateMove(n,b,1);
            }
        }
    }
    return true;
}

// @func 0x0025b100
bool Unk_1498ba8::startMove() { return ((InfectedChaseSkill*)m_pOwner)->beginMove(1); }

// @func 0x0025b2b0 sym=_ZN11Unk_1498bf0D2Ev
// @func 0x0025b2c0 sym=_ZN11Unk_1498bf0D0Ev
Unk_1498bf0::~Unk_1498bf0() {}

// @func 0x0025b2d0
void Unk_1498bf0::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    mode(n,2);
    at<I32>(n,0x450c)=s->pauseDuration().m_value;
}

// @func 0x0025b330
void Unk_1498bf0::OnExit() { endPursuit(GetNpc()); }

// @func 0x0025b3d0
bool Unk_1498bf0::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=s->moveChild(n);
    I32 period=18000;
    if (s->canMelee(&period)) transition(s,g_1587c00);
    else {
        period=ticks(n)-field_18+300;
        if (s->inRange(&period,0.f)) transition(s,g_1587c18);
        else {
            period=ticks(n)-field_18;
            if (s->ready(&period)) transition(s,g_1587c78);
            else if (!b) startMove();
            else {
                chaseDialogue(n,0x2aedadd7);
                if (finished(b)) {
                    if (auto e=s->current()) at<U8>(e,0x1ff)&=~1;
                    period=ticks(n)-field_18;
                    if (s->tracking(&period)) transition(s,g_1587c30);
                    else s->retarget();
                } else s->updateMove(n,b,2);
            }
        }
    }
    return true;
}

// @func 0x0025b720
bool Unk_1498bf0::startMove() { return ((InfectedChaseSkill*)m_pOwner)->beginMove(2); }

// @func 0x0025b8e0 sym=_ZN11Unk_1498c38D2Ev
// @func 0x0025b8f0 sym=_ZN11Unk_1498c38D0Ev
Unk_1498c38::~Unk_1498c38() {}

// @func 0x0025b900
void Unk_1498c38::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    mode(n,2);
    at<I32>(n,0x450c)=s->pauseDuration().m_value;
    s->flags|=8;
    auto e=s->current();
    if (!e) return;
    sub_020c310(e);
    if (!at<void*>(n,0x1000)) return;
    sub_0135bc0(n,"melee-charge");
    s->flags=(s->flags&~4)|(at<U8>(params(n),0xa0)<<2);
    Unk_MeleeAdvanceConfig cfg;
    cfg.m_pSettings=at<const Unk_MeleeAdvanceSettings*>(n,0x1000);
    if (auto p=resolve(e,0x38)) {
        cfg.m_hTarget.m_pRec=p->m_pHandle;
        cfg.m_hTarget.m_id=p->field_8c;
    }
    cfg.m_frenzy=s->flags&4;
    cfg.m_bloaterCharge=at<U8>(params(n),0xa1);
    runner(n)->sub_010df00(n);
    auto b=CreateMeleeAdvanceBehavior(&cfg);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x0025bb00
void Unk_1498c38::OnExit()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    s->flags&=~4;
    if (s->flags&8) {
        at<void*>(n,0x1000)=nullptr;
        sub_0135bc0(n,"no-change");
        auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
        if (sub_09ccfd0(layer,0xddd0db46)) sub_09cd8e0(layer,0xddd0db46,nullptr,-1.f);
        sub_0108a70(chr(n));
    }
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0025bba0
bool Unk_1498c38::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!slot<bool>(slot<void*>(n,0x370),0xd8)) sub_0132e00(0x9bc159ad,chr(n),0xe871ca39);
    I32 window=ticks(n)-field_18+300;
    if (s->inRange(&window,0.f)) transition(s,g_1587c18);
    else {
        window=ticks(n)-field_18;
        if (s->ready(&window)) transition(s,g_1587c78);
        else if (!b || finished(b)) {
            if (auto e=s->current()) at<U8>(e,0x1ff)&=~1;
            window=ticks(n)-field_18;
            if (s->canMelee(&window)) {
                transition(s,g_1587c00);
                s->flags&=~8;
            } else transition(s,g_1587c30);
        } else if (auto e=s->current()) {
            auto cfg=params(n);
            float threshold=at<float>(cfg,0x114);
            sub_01089a0(chr(n),horizontalSq(e)<threshold*threshold?at<float>(cfg,0x118):1.f);
            checkNearby(e);
        }
    }
    return true;
}

// @func 0x0025beb0
void Unk_1498c38::checkNearby(Unk_AiEntity* e)
{
    Unk_NpcManagerAccess access;
    auto count=at<U32>(access.m_pMgr,0);
    if (count==1) return;
    auto n=GetNpc();
    auto settings=params(n);
    auto target=resolve(e,0x38);
    auto dest=predicted(e);
    auto origin=position(n);
    auto delta=dest.m-origin.m;
    float distance=lengthFromSq(UnkV_Dot3(delta,delta)[0]);
    float reach=at<float>(settings,0x11c);
    if (!(reach<distance)) reach=distance;
    if (reach<1.f || !count) return;
    float radius=at<float>(settings,0x120);
    auto faction=at<U8>(n,0x178);
    auto segment=(origin.m+delta*_mm_set1_ps(reach/distance))-origin.m;
    float inv=1.f/UnkV_Dot3(segment,segment)[0];
    for (U32 i=0;i<count;++i) {
        auto p=sub_00c9250(access.m_pMgr,i);
        if (!p || p==target || slot<bool>(p,0x6c0) || g_1645f10.sub_07ce520(at<U8>(p,0x178),faction)) continue;
        auto point=position(p);
        float t=UnkV_Dot3(segment,point.m-origin.m)[0]*inv;
        if (t<0.f) t=0.f;
        if (t>1.f) t=1.f;
        auto d=point.m-(origin.m+segment*_mm_set1_ps(t));
        if (lengthFromSq(UnkV_Dot3(d,d)[0])<radius) {
            auto found=GetEntityByGuid(at<void*>(n,0xf40),at<U32>(p,0xa8));
            if (found && (at<U8>(found,0x1fd)&64)) sub_020c310(found);
            Unk_ProcessHandle handle={p->m_pHandle,p->field_8c};
            auto pos=position(p);
            sub_0135f30(chr(n),handle,&pos,3);
        }
    }
}

// @func 0x0025c330 sym=_ZN11Unk_1498c80D2Ev
// @func 0x0025c340 sym=_ZN11Unk_1498c80D0Ev
Unk_1498c80::~Unk_1498c80() {}

// @func 0x0025c350
void Unk_1498c80::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=s->current();
    if (!e) return;
    auto p=resolve(e,0x38);
    if (!p) return;
    mode(n,2);
    at<I32>(n,0x450c)=0;
    sub_00c0e20(chr(n));
    BehaviorAvoid::Params cfg;
    cfg.m_hObjRec=p->m_pHandle;
    cfg.m_hObjId=p->field_8c;
    cfg.field_48_2=at<U8>(p,0x178)!=sub_0062a70();
    cfg.field_40=at<float>(params(n),0x84);
    cfg.field_44=1.f;
    cfg.field_48_1=false;
    cfg.field_a0=2;
    cfg.field_50=-1.f;
    cfg.field_4c=-1.f;
    cfg.m_lookAim=Unk_LookAimMode_1494eb0();
    startChild<BehaviorAvoid>(n,cfg);
}

// @func 0x0025c560
void Unk_1498c80::OnExit()
{
    auto n=GetNpc();
    sub_00c0e30(chr(n));
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0025c590
bool Unk_1498c80::Eval()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (b && !sub_0bebb00(at<void*>(b,0x18),0x15a00e3f)) b=nullptr;
    I32 elapsed=ticks(n)-field_18;
    I32 time=now();
    auto ctrl=slot<void*>(at<void*>(n,0x610),0x60);
    I32 since=time-slot<Unk_AiFrame>(ctrl,0x118).m_value;
    if (since<elapsed) elapsed=since;
    I32 capped=elapsed>1500?1500:elapsed;
    if (s->canMelee(&elapsed)) transition(s,g_1587c00);
    else if (!b || finished(b) || !s->inRange(&capped,1.f))
        transition(s,s->canCharge(&elapsed)?g_1587c48:g_1587c30);
    return true;
}

// @func 0x0025c720 sym=_ZN11Unk_1498cc8D2Ev
// @func 0x0025c730 sym=_ZN11Unk_1498cc8D0Ev
Unk_1498cc8::~Unk_1498cc8() {}

// @func 0x0025c740
void Unk_1498cc8::OnEnter()
{
    auto s=(InfectedChaseSkill*)m_pOwner;
    auto e=s->current();
    if (e && !(s->flags&1) && !(at<U32>(e,0x1fc)&0x4000)) at<U32>(e,0x1fc)|=0x80000;
}

// @func 0x0025c7a0
bool Unk_1498cc8::Eval() { return 0; }

// @func 0x0025c7b0 sym=_GLOBAL__sub_I_infected_chase_skill.cpp
U32 g_1587bf0;
U32 g_1587bf4;
U32 g_1587bf8;
U32 g_1587bfc;
static struct Unk_Init1587bf0 {
    Unk_Init1587bf0() {
        g_1587bf0 = 0;
        g_1587bf4 = 150;
        g_1587bf8 = 300;
        g_1587bfc = 300;
    }
} s_init1587bf0;
Unk_SkillStateDesc g_1587c60(sub_025a200,"Announce",3);
Unk_SkillStateDesc g_1587c78(sub_025a240,"Pause",3);
Unk_SkillStateDesc g_1587c30(sub_025a280,"Chase",3);
Unk_SkillStateDesc g_1587c48(sub_025a2c0,"Charge",3);
Unk_SkillStateDesc g_1587c00(sub_025a300,"MeleeCharge",3);
Unk_SkillStateDesc g_1587c18(sub_025a340,"Avoid",3);
Unk_SkillStateDesc g_1587c90(sub_025a3a0,"Exit",3);
