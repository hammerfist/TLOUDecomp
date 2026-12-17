// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 299, 0x026efe0..0x0270cb8, 55 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

extern Unk_FsmStateDesc g_167b258;
void sub_00c2450(Unk_Npc*);
bool sub_01e0740(Coordinator*);
bool sub_01df720(Coordinator*,Unk_Npc*) __asm__("_Z11sub_01df720P11CoordinatorP9Character");
Unk_AiPostRef sub_01df4e0(Coordinator*,Unk_Npc*) __asm__("_Z11sub_01df4e0P11CoordinatorP9Character");
static bool requestNow(Coordinator* g,Unk_Npc* n,I32 role) {
    I32 time=0;
    return slot<I32>(g,0x70,n,role,&time)==1;
}
static bool targetBusy(Unk_Npc* n) {
    auto e=sub_009c740(chr(n));
    auto p=e?sub_049c950(resolve(e,0x38)):nullptr;
    return p && sub_0a7f180(p,0xc6766de4);
}
static bool specialPost(Unk_Npc* n) {
    return at<U16>((void*)sub_00c2720(n),0x3a)==4;
}
// Same private declaration as TU 137.
class BehaviorShootMoving : public BehaviorMoveTo
{
public:
    struct Params {
        Params();
        U32 m_typeId;
        BehaviorMoveTo::Params move;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
        U8 field_e2;
    };
    explicit BehaviorShootMoving(const void* raw);
    ~BehaviorShootMoving() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    U8 a : 3;
    U8 b : 5;
    U8 c : 4;
    U8 d : 4;
    I32 frame;
    U8 field_140;
};

// Same private declaration as TU 124.
class BehaviorShootStationary : public BehaviorFsm {
public:
    class TurnToFace : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~TurnToFace() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorShootStationary() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params(I32,I32,I32,bool);
        U32 m_typeId;
        I32 mode,limit;
        bool field_0c,field_0d;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
    };
    explicit BehaviorShootStationary(const void*);
    void sub_010a450();
    void sub_010a4b0(Unk_Npc*);
    bool sub_010a560(Unk_Npc*);
    U32 sub_010a610(Unk_Npc*);
    void sub_010a670();
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    Params params;
    U32 initial;
    I32 last;
};

// Same private declaration as TU 139.
class BehaviorRileyTaunt : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
    };
    explicit BehaviorRileyTaunt(const void* raw);
    ~BehaviorRileyTaunt() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;
    AnimAction action;
    bool done;
};


// Vtable 0x149a580
class AdvanceSkill : public Unk_Skill {
public:
    AdvanceSkill();
    ~AdvanceSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    I32 previous;
    U8 flags;
};

// Vtable 0x149a650
class Unk_149a650 : public Unk_SkillState {
public:
    Unk_149a650(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a650() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool started;
    bool sub_026f9d0();
};

// Vtable 0x149a6a8
class Unk_149a6a8 : public Unk_SkillState {
public:
    Unk_149a6a8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a6a8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    virtual void vf_48();
};

// Vtable 0x149a708
class Unk_149a708 : public Unk_SkillState {
public:
    Unk_149a708(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a708() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    virtual void vf_48();
};

// Vtable 0x149a768
class Unk_149a768 : public Unk_SkillState {
public:
    Unk_149a768(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a768() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a7c0
class Unk_149a7c0 : public Unk_SkillState {
public:
    Unk_149a7c0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a7c0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool started;
    bool sub_0270990();
};

extern Unk_SkillStateDesc g_15882b8;   // Enter
extern Unk_SkillStateDesc g_15882d0;   // Cover
extern Unk_SkillStateDesc g_15882e8;   // OpenCover
extern Unk_SkillStateDesc g_1588300;   // RileyTaunt
extern Unk_SkillStateDesc g_1588318;   // Advance

// @func 0x0026efe0
AdvanceSkill::AdvanceSkill() : Unk_Skill("AdvanceSkill") { flags&=~1; }

// @func 0x0026f020
const char* AdvanceSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x0026f050
bool sub_026f050(AdvanceSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e || combatByte(n,0x17)) return false;
    if (combatInt(n,12)==1 && !combatByte(n,0x15)) return false;
    if (combatByte(n,0x16) || (at<U8>(e,0x1fd)&64) || U32(at<I32>(e,0x48)-3)>1 ||
        at<void*>(n,0x1000)) return false;
    float dist=lengthFromSq(horizontalSq(e));
    return !(dist>at<float>((void*)GetCombatParams(chr(n)),4)) || sub_009f880(chr(n));
}

// @func 0x0026f220
bool AdvanceSkill::Think(Unk_Npc* n) { return !targetBusy(n) && sub_026f050(this,n); }

// @func 0x0026f2e0
void AdvanceSkill::OnEnter(Unk_Npc* n)
{
    sub_00c0d00(chr(n),"",0,"",3);
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    previous=at<I32>(at<void*>(n,0xf18),0x840);
    mode(n,2);
    if (auto e=sub_009c740(chr(n))) at<U8>(e,0x1ff)|=4;
    flags&=~1;
    auto pack=slot<void*>(n,0x850);
    Unk_AiPostRef post;
    sub_06da320(&post,sub_00c2720(n));
    sub_086a1d0(chr(n),1,-1);
    bool cover=pack && at<U32>(pack,8)==0xac710200 && sub_00c2730(chr(n)) && sub_06daae0(&post)==pack;
    if (cover) transition(this,g_15882d0);
    else transition(this,g_15882b8);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a1d0(chr(n),1,-1);
    sub_00c2450(n);
}

// @func 0x0026f450
void sub_026f450(AdvanceSkill* skill) { transition(skill,g_15882d0); }

// @func 0x0026f470
void sub_026f470(AdvanceSkill* skill) { transition(skill,g_15882b8); }

// @func 0x0026f490
void AdvanceSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x0026f4a0
void AdvanceSkill::OnExit(Unk_Npc* n)
{
    // Q14: the slot is formed before the value is read (controller load first).
    U32& slot=at<U32>(at<void*>(n,0xf18),0x840);
    slot=previous;
    sub_00c0e30(chr(n));
    flags&=~1;
}

// @func 0x0026f4e0
bool AdvanceSkill::vf_30(Unk_Npc* n)
{
    if ((flags&1) || !sub_026f050(this,n)) return false;
    if (controlAge(n)<=299) sub_009e330(n);
    if (!inState(this,0x48c615d8) && targetBusy(n)) return false;
    resetView(n);
    return sub_0253a80();
}

// @func 0x0026f650
void AdvanceSkill::vf_80() {}

// @func 0x0026f660
Unk_SkillState* sub_026f660(const Unk_SkillStateDesc* d,void*) { return new Unk_149a650(d); }

// @func 0x0026f6a0
Unk_SkillState* sub_026f6a0(const Unk_SkillStateDesc* d,void*) { return new Unk_149a6a8(d); }

// @func 0x0026f6e0
Unk_SkillState* sub_026f6e0(const Unk_SkillStateDesc* d,void*) { return new Unk_149a708(d); }

// @func 0x0026f720
void sub_026f720(AdvanceSkill* skill) { transition(skill,g_15882e8); }

// @func 0x0026f740
Unk_SkillState* sub_026f740(const Unk_SkillStateDesc* d,void*) { return new Unk_149a768(d); }

// @func 0x0026f780
void sub_026f780(AdvanceSkill* skill) { transition(skill,g_1588300); }

// @func 0x0026f7a0
Unk_SkillState* sub_026f7a0(const Unk_SkillStateDesc* d,void*) { return new Unk_149a7c0(d); }

// @func 0x0026f7e0
void sub_026f7e0(AdvanceSkill* skill) { transition(skill,g_1588318); }

// @func 0x0026f800 sym=_ZN12AdvanceSkillD2Ev
// @func 0x0026f820 sym=_ZN12AdvanceSkillD0Ev
AdvanceSkill::~AdvanceSkill() {}

// @func 0x0026f850
U32 AdvanceSkill::vf_70() { return 0xa0; }

// @func 0x0026f860
float AdvanceSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x0026f870 sym=_ZN11Unk_149a650D2Ev
// @func 0x0026f880 sym=_ZN11Unk_149a650D0Ev
Unk_149a650::~Unk_149a650() {}

// @func 0x0026f890
void Unk_149a650::OnEnter() { started=false; }

// @func 0x0026f8a0
void Unk_149a650::OnExit()
{
    auto n=GetNpc();
    sub_086a1d0(chr(n),1,-1);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0026f8e0
bool Unk_149a650::Eval()
{
    auto s=m_pOwner;
    auto n=GetNpc();
    if (sub_00ade70(n) && combatByte(n,0x16)) {
        if (auto p=slot<void*>(n,0x718)) slot<void>(p,0x6d8,0);
    } else if (started) {
        if (finished(child(n))) transition(s,specialPost(n)?g_15882e8:g_15882d0);
    } else if (!sub_026f9d0()) transition(s,g_1588318);
    return true;
}

// @func 0x0026f9b0
void Unk_149a650::vf_38() {}

// @func 0x0026f9c0
void Unk_149a650::vf_40() {}

// @func 0x0026f9d0
bool Unk_149a650::sub_026f9d0()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),n && combatByte(n,0x15)?4:2)) return true;
    auto post=GetAssignedPost(chr(n),n && combatByte(n,0x15)?4:2);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorShootMoving::Params params;
    params.move.field_94=2;
    params.move.m_hAp=Unk_ApHandle(sub_06da880(&post));
    params.move.m_pos=localPost(n,post);
    params.move.field_4c=1;
    params.move.m_lookAim=Unk_LookAimMode_1494f88();
    params.move.field_44=params.move.field_48=-1;
    startChild<BehaviorShootMoving>(n,params);
    started=true;
    return true;
}

// @func 0x0026fc10 sym=_ZN11Unk_149a6a8D2Ev
// @func 0x0026fc20 sym=_ZN11Unk_149a6a8D0Ev
Unk_149a6a8::~Unk_149a6a8() {}

// @func 0x0026fc30
void Unk_149a6a8::OnEnter()
{
    notify(GetNpc(),0xcd34300f);
    vf_48();
}

// @func 0x0026fcc0
void Unk_149a6a8::OnExit()
{
    auto n=GetNpc();
    auto b=child(n);
    if (b && !finished(b)) {
        // Only the value and type words are cleared in the image (m_extra is left as is).
        Unk_BoxedValue a0, a1, a2, a3;
        a0.m_value = 0; a0.m_type = 0;
        a1.m_value = 0; a1.m_type = 0;
        a2.m_value = 0; a2.m_type = 0;
        a3.m_value = 0; a3.m_type = 0;
        sub_010e330(runner(n),(Unk_BehaviorRunner*)n,0x693a259d,&a0,&a1,&a2,&a3);
    }
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0026fd70
bool Unk_149a6a8::Eval()
{
    auto s=m_pOwner;
    auto n=GetNpc();
    auto g=groupOf(n);
    auto list=threats(n);
    auto e=sub_009c740(chr(n));
    bool valid=sub_00c2730(chr(n));
    auto b=child(n);
    // The compiled routine reads +8 before testing the child pointer.
    U32 status=at<U32>(b,8);
    bool change=b?((status&2) || !valid):((status&3)==2);
    if (!b && !change) vf_48();
    if (change) {
        if (assignRole7(n,g,e)) return false;
        if (!list->sub_01ffe00() && list->sub_01ffc60() && !list->sub_0200350() &&
            (!g || sub_01df0c0(g,chr(n))) && sub_00c2390(chr(n),18)) {
            auto post=GetAssignedPost(chr(n),18);
            if (sub_06dab00(&post) && sub_00b19d0((Process*)n,18)) return false;
        }
        transition(s,g_15882b8);
        return false;
    }
    auto knowledge=at<void*>(n,0xf40);
    auto point=predicted(e);
    if (sub_021c6b0(knowledge,&point) || sub_00ba380(chr(n)) || !g) return true;
    if (ShouldApproach(g,chr(n)) && requestNow(g,n,2)) {
        g->sub_01e3080(chr(n),2);
        return false;
    }
    if (at<U8>(sub_00c4330(),9) && sub_020ec50(e) && !sub_01e0740(g) &&
        sub_01ded80(g,at<Unk_ProcessHandle>(e,0x38)).m_value>6000) {
        auto coord=at<void*>(n,0xeb8);
        if (coord && !(at<U8>(coord,0x6ce8)&1)) sub_01d90c0(coord);
    }
    auto nav=at<void*>(n,0x600);
    auto state=at<void*>(nav,0x10);
    if (!state) return true;
    auto desc=at<void*>(state,0x10);
    if (desc!=&g_167b258 && desc!=g_167b300) return true;
    if (ticks(n)-at<I32>(nav,0x20c)>1200 && request(g,n,0)) g->sub_01e3080(chr(n),0);
    else if (sub_020c9f0(e,at<Unk_AiFrame>(e,0x78)).m_value>1200 && !sub_020ec50(e) &&
             at<U8>(sub_00c4330(),0) && requestNow(g,n,0)) g->sub_01e3080(chr(n),7);
    else return true;
    transition(s,g_1588318);
    return true;
}

// @func 0x00270130
void Unk_149a6a8::vf_48()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    runner(n)->sub_010df00(n);
    BehaviorCover::Params params;
    auto b=new BehaviorCover(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x002701b0 sym=_ZN11Unk_149a708D2Ev
// @func 0x002701c0 sym=_ZN11Unk_149a708D0Ev
Unk_149a708::~Unk_149a708() {}

// @func 0x002701d0
void Unk_149a708::OnEnter() { vf_48(); }

// @func 0x002701e0
void Unk_149a708::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00270200
bool Unk_149a708::Eval()
{
    auto s=m_pOwner;
    auto n=GetNpc();
    auto g=groupOf(n);
    auto e=sub_009c740(chr(n));
    if (sub_00ade70(n) && specialCombat(n)) {
        if (auto p=slot<void*>(n,0x718)) slot<void>(p,0x6d8,0);
        auto player=GetPlayer(0);
        if (player && (lengthFromSq(horizontalSq(e))>14.f || slot<bool>(at<void*>(player,0x1088),0x2f8) ||
            (slot<void*>(player,0x720) && slot<I32>(slot<void*>(player,0x720),0x6b8)<=19 &&
            (at<U8>(e,0x1e4)&0x78)==16))) transition(s,g_1588300);
        return true;
    }
    auto knowledge=at<void*>(n,0xf40);
    auto point=predicted(e);
    if (sub_021c6b0(knowledge,&point) || (sub_00ba380(chr(n)) && sub_00add70(chr(n))) || !g) return true;
    if ((ShouldApproach(g,chr(n)) && requestNow(g,n,2)) ||
        (combatInt(n,12)==1 && requestNow(g,n,2))) {
        g->sub_01e3080(chr(n),2);
        return false;
    }
    if ((ticks(n)-at<I32>(at<void*>(n,0x600),0x20c)>1200 && request(g,n,0)) ||
        (sub_020c9f0(e,at<Unk_AiFrame>(e,0x78)).m_value>=150 && requestNow(g,n,0))) {
        g->sub_01e3080(chr(n),0);
        transition(s,g_1588318);
    }
    return true;
}

// @func 0x002705f0
void Unk_149a708::vf_48()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    runner(n)->sub_010df00(n);
    BehaviorShootStationary::Params params(1,1,-1,false);
    params.field_0d=true;
    auto b=new BehaviorShootStationary(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00270680 sym=_ZN11Unk_149a768D2Ev
// @func 0x00270690 sym=_ZN11Unk_149a768D0Ev
Unk_149a768::~Unk_149a768() {}

// @func 0x002706a0
void Unk_149a768::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    runner(n)->sub_010df00(n);
    BehaviorRileyTaunt::Params params;
    auto b=new BehaviorRileyTaunt(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00270720
void Unk_149a768::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00270740
bool Unk_149a768::Eval()
{
    auto b=child(GetNpc());
    return b && !finished(b);
}

// @func 0x00270770 sym=_ZN11Unk_149a7c0D2Ev
// @func 0x00270780 sym=_ZN11Unk_149a7c0D0Ev
Unk_149a7c0::~Unk_149a7c0() {}

// @func 0x00270790
void Unk_149a7c0::OnEnter() { started=false; }

// @func 0x002707a0
void Unk_149a7c0::OnExit()
{
    auto n=GetNpc();
    sub_086a1d0(chr(n),1,-1);
    runner(n)->DestroyChildBehavior(n);
    if (auto g=groupOf(n)) g->sub_01e3170(chr(n),0);
}

// @func 0x00270800
bool Unk_149a7c0::Eval()
{
    auto s=m_pOwner;
    auto n=GetNpc();
    if (!started) {
        if (sub_0270990()) return true;
        if (!sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))) return false;
        transition(s,g_15882d0);
        return true;
    }
    auto g=groupOf(n);
    auto e=sub_009c740(chr(n));
    if (!sub_00c2730(chr(n)) && !specialPost(n)) {
        if (threats(n)->sub_01ffe00() || !assignRole7(n,g,e)) transition(s,g_15882b8);
        return false;
    }
    if (finished(child(n))) {
        if (specialPost(n)) {
            if (slot<bool>(n,0x740)) transition(s,g_15882e8);
            else transition(s,g_1588318);
        } else transition(s,g_15882d0);
    }
    return true;
}

// @func 0x00270990
bool Unk_149a7c0::sub_0270990()
{
    auto n=GetNpc();
    auto list=threats(n);
    if (!list->sub_01ffe00()) list->sub_01ffd40();
    auto g=groupOf(n);
    if (!g) return false;
    if (!sub_01df720(g,n)) return true;
    auto post=sub_01df4e0(g,n);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorShootMoving::Params params;
    params.move.field_94=2;
    int choice=combatInt(n,0x10);
    if (choice==0 || choice==1) params.move.field_4c=choice;
    params.move.m_hAp=Unk_ApHandle(sub_06da880(&post));
    params.move.m_pos=localPost(n,post);
    params.move.m_lookAim=Unk_LookAimMode_1494eb0();
    params.move.field_44=params.move.field_48=-1;
    startChild<BehaviorShootMoving>(n,params);
    started=true;
    return true;
}

// @func 0x00270bf0 sym=_GLOBAL__sub_I_tu_0299.cpp
U32 g_15882a8;
U32 g_15882ac;
U32 g_15882b0;
U32 g_15882b4;
static struct Unk_Init15882a8 {
    Unk_Init15882a8() {
        g_15882a8 = 0;
        g_15882ac = 150;
        g_15882b0 = 300;
        g_15882b4 = 300;
    }
} s_init15882a8;
Unk_SkillStateDesc g_15882b8(sub_026f660,"Enter",3);
Unk_SkillStateDesc g_15882d0(sub_026f6a0,"Cover",3);
Unk_SkillStateDesc g_15882e8(sub_026f6e0,"OpenCover",3);
Unk_SkillStateDesc g_1588300(sub_026f740,"RileyTaunt",3);
Unk_SkillStateDesc g_1588318(sub_026f7a0,"Advance",3);
