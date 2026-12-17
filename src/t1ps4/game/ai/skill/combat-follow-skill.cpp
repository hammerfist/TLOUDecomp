// t1ps4/src/game/ai/skill/combat-follow-skill.cpp
// TU 295, 0x02666b0..0x026af40, 83 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

class BehaviorGive : public BehaviorFsm
{
public:
    struct Params   // 0x18 bytes
    {
        U32 m_typeId;     // +0x00 [V][N]
        U32 field_04;     // +0x04 [V] item pickup id (key of the sub_02c07f0 list) [I]
        U32 field_08;     // +0x08 [V] passed to the player's +0x11c0 object
        U32 field_0c;     // +0x0c [V] 1..3 selects a call in the update
        U8  field_10 : 1; // +0x10 bit 0 [V] never follow
        U8  pad_10 : 7;
        U8  pad_11[7];

        Params();
    };

    class Follow : public Unk_BehaviorFsmState
    {
    public:
        Follow(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Follow();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorGive* Self() const { return (BehaviorGive*)m_pSelf; }
    };

    class Stand : public Unk_BehaviorFsmState
    {
    public:
        Stand(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Stand();
        virtual void OnEnter();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorGive* Self() const { return (BehaviorGive*)m_pSelf; }
    };

    BehaviorGive(const void* pRawParams);
    virtual ~BehaviorGive();
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);
    virtual bool vf_38(Unk_Npc* pNpc, void* pOut);
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);   // 0x117610

    static void* TypeFactory(void* pParams, void* pMem);
    bool CreateItem(Unk_Npc*, const Unk_ItemPickupEntry*);
    void sub_0117c40(Unk_Npc*);
    void sub_0117cf0(Unk_Npc*, U32, U32);
    bool ShouldFollow(Unk_Npc* pNpc);
    bool GoFollow();
    bool GoStand();
    void GiveItem(Unk_Npc* pNpc);
    const Unk_ItemPickupEntry* sub_0117a40();

    U8                m_bCreatedItem : 1;   // +0xa0 bit 0 [V][N 'm_bCreatedItem']
    U8                m_bGiven : 1;         //        bit 1 [V] set by GiveItem [I name]
    U8                field_a0_2 : 1;       //        bit 2 [V] cleared on start
    U8                field_a0_3 : 1;       //        bit 3 [V] set by the update
    U8                pad_a0 : 4;
    U8                pad_a1[3];
    U32               field_a4;             // +0xa4 [V] passed to the player's +0x11c0 object
    U32               field_a8;             // +0xa8 [V] event 0xc10c134c response
    U32               pad_ac;
    Unk_ProcessHandle m_hItem;              // +0xb0 [V] the created item process [I]
    Params            m_params;             // +0xc0 [V]
};
#include "unk/game-interactable.h"
void* sub_04d6c80();

struct PlayerSnapshot;
PlayerSnapshot* sub_04d6cd0(ProcessSnapshot*);
Unk_TypeRecord* sub_07c27b0();
void* sub_01b50e0(void*,Unk_Npc*);
bool sub_01b5ec0(void*,Unk_Npc*);
void StartNewFollow(Character*,const Unk_FollowSettings*);
extern Unk_ScriptPointer followProfiles[7];
extern I32 followTimes[4];
class CombatFollowSkill;
static void* team(Unk_Npc* n) {
    auto link=at<void**>(n,0xf78);
    return link?*link:nullptr;
}
static bool cover(Unk_Npc* n) {
    return sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))!=nullptr;
}
static ProcessSnapshot* snapshot(Process* p,int character=0) {
    if (!p) return nullptr;
    auto snap=(ProcessSnapshot*)p->field_80;
    if (!snap || !sub_0a73a90(snap)) return nullptr;
    auto type=character==2?sub_04d6c80():character?(void*)sub_07c27b0():sub_07dc960();
    auto i=at<U32>(type,0x14);
    return at<U64>(snap->m_pTypeRecord,0x20+8*(i>>6))&(1ull<<(i&63))?snap:nullptr;
}
static Unk_Vec4 snapPos(ProcessSnapshot* p) {
    return at<BoundFrame>(p,0x60).GetLocatorWs().m_pos;
}
static Unk_FollowSettings settings(Unk_Skill* s,Unk_Npc* n) {
    Unk_FollowSettings out={};
    out.field_24=3;
    s->vf_68(n,&out);
    return out;
}
static bool canFollow(Unk_Skill* s,Unk_Npc* n) {
    if ((U32)sub_0649970()<2 || !at<void*>(n,0xf88)) return false;
    auto out=settings(s,n);
    return resolve(&out,0x10)!=nullptr;
}
static bool keepFollowing(Unk_Skill* s,Unk_Npc* n) {
    auto out=settings(s,n);
    Unk_FollowEval eval;
    EvaluateFollowPosition(chr(n),&out,(char*)n+0x2bb0,&eval);
    return eval.m_result==6;
}
bool sub_0266de0(CombatFollowSkill*,Unk_Npc*,const Unk_Vec4*,bool*);
bool sub_0267500(CombatFollowSkill*,Unk_Npc*);
bool sub_02675b0(CombatFollowSkill*,Unk_Npc*);
I32 sub_0267740(CombatFollowSkill*,Unk_Npc*,EntitySpawner**);
bool sub_02683a0(Unk_Npc*,const Unk_Vec4*);

U32 sub_0c6f800();
Locator sub_0795d20(const EntitySpawner*);
void* sub_00c6e70(EntitySpawner*);

bool sub_01bd6c0(void*,Character*,const ProcessSnapshot*,const void*);
bool sub_0268a90(CombatFollowSkill*,Unk_Npc*,BehaviorGive::Params*);
void initGroup(void*,U32) __asm__("_ZN14Unk_IdGroupRefC2Ej");
U32 groupCount(void*) __asm__("_ZN14Unk_IdGroupRef5CountEv");
U64 groupGet(void*,U32) __asm__("_ZN14Unk_IdGroupRef3GetEj");
static float magnitude(__m128 v) {
    return lengthFromSq(UnkV_Dot3(v,v)[0]);
}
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

class Unk_1499e40;
class Unk_1499fa0;
bool sub_0269810(Unk_1499e40*);
bool sub_026a740(Unk_1499fa0*);
const Unk_ActionPack* sub_00c8200(const Unk_ActionPack*);
void sub_0898520(void*,const void*);
Process* sub_049c630(int);
void sub_0199100(void*);
void sub_0199160(void*);
static void clearPost(Unk_Npc* n) {
    Unk_AiPostRef p={};
    p.m_10=-1;
    p.m_38=p.m_3a=-1;
    sub_00c2630(chr(n),&p);
}
static void resetGive(BehaviorGive::Params& p) {
    BehaviorGive::Params fresh;
    memcpy(&p,&fresh,17);
}

// Vtable 0x1499d18
class CombatFollowSkill : public Unk_Skill {
public:
    CombatFollowSkill();
    ~CombatFollowSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_68(Unk_Npc* n,Unk_FollowSettings* out) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    U32 vf_98() override;
    Unk_Vec4 visited;
    BehaviorGive::Params give;
    // The last four bytes of GiveParams padding are reused for the request id.
    I32 lastCheck, lastMove;
    U8 flags;
};

// Vtable 0x1499de8
class Unk_1499de8 : public Unk_SkillState {
public:
    Unk_1499de8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499de8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
};

// Vtable 0x1499e40
class Unk_1499e40 : public Unk_SkillState {
public:
    Unk_1499e40(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499e40() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool moving, useCap;
    Unk_Vec4 destination;
};

// Vtable 0x1499e98
class Unk_1499e98 : public Unk_SkillState {
public:
    Unk_1499e98(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499e98() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499ef0
class Unk_1499ef0 : public Unk_SkillState {
public:
    Unk_1499ef0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499ef0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    I32 start=0;
};

// Vtable 0x1499f48
class Unk_1499f48 : public Unk_SkillState {
public:
    Unk_1499f48(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499f48() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    I32 start=0;
};

// Vtable 0x1499fa0
class Unk_1499fa0 : public Unk_SkillState {
public:
    Unk_1499fa0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499fa0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool moving;
};

// Vtable 0x1499ff8
class Unk_1499ff8 : public Unk_SkillState {
public:
    Unk_1499ff8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499ff8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1588168;   // Follow
extern Unk_SkillStateDesc g_1588120;   // CombatPoint
extern Unk_SkillStateDesc g_1588138;   // UseCap
extern Unk_SkillStateDesc g_1588180;   // Stand
extern Unk_SkillStateDesc g_1588198;   // Hunker
extern Unk_SkillStateDesc g_1588108;   // Flee
extern Unk_SkillStateDesc g_1588150;   // Supply

// @func 0x002666b0
CombatFollowSkill::CombatFollowSkill() : Unk_Skill("CombatFollowSkill")
{
    visited.m=_mm_setzero_ps();
    lastCheck=0;
    lastMove=0xc0000000;
    flags&=~1;
}

// @func 0x00266710
const char* CombatFollowSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00266740
Unk_ProcessHandle sub_0266740(CombatFollowSkill* s,Unk_Npc* n) { return settings(s,n).m_hLeader; }

// @func 0x00266790
const void* sub_0266790(CombatFollowSkill* s,Unk_Npc* n) { return settings(s,n).m_pDcSettings; }

// @func 0x002667e0
bool CombatFollowSkill::vf_68(Unk_Npc* n,Unk_FollowSettings* out)
{
    auto request=sub_02387d0(at<void*>(n,0xf88));
    if (!request) return false;
    auto leader=snapshot(resolve((void*)request,0x40),true);
    if (!leader) return false;
    bool close=false;
    auto pos=snapPos(leader);
    bool special=sub_0266de0(this,n,&pos,&close);
    bool recentMove=at<I32>(at<void*>(leader,0x18),0x10)-at<I32>(leader,0x154)<600;
    auto player=sub_04d6cd0(leader);
    if (player && at<U8>(player,0x1ad)) recentMove=true;
    auto group=threats(n);
    bool alt=request->field_50&4;
    int profile;
    if (recentMove || close) profile=alt?0:1;
    else if (!group->sub_01ffbd0()) profile=2;
    else if (slot<bool>(n,0x740) && ((const Unk_02380e0*)request)->sub_0238370(chr(n))) profile=alt?3:4;
    else profile=alt?5:6;
    out->m_pDcSettings=Unk_ScriptPointerGet(&followProfiles[profile]);
    bool useCover;
    if (group->sub_01ffbd0()) {
        auto t=team(n);
        if (t && slot<bool>(n,0x740)) {
            bool crouched=cover(n) && (at<U64>(n,0xcd0)&(1ull<<51));
            bool allowed=!special || at<I32>(t,0x24)!=I32(0xc0000000);
            useCover=(crouched || !sub_01b3c00(t,chr(n))) && allowed;
        } else useCover=true;
    } else useCover=cover(n);
    out->field_20=(out->field_20&~8)|(useCover<<3);
    float distance=group->sub_0201360(position(n),nullptr).m[0];
    out->m_hLeader.m_pRec=request->field_40;
    out->m_hLeader.m_id=request->field_48;
    out->field_20=(out->field_20&0xea)|4|(!slot<bool>(n,0x740)||distance<5);
    if (auto t=team(n)) {
        if (auto tuning=sub_01b50e0(t,n)) {
            out->field_24=at<float>(tuning,at<I32>(t,0x24)==I32(0xc0000000)?8:12);
            out->field_20=(out->field_20&~16)|(at<U8>(tuning,0x10)<<4);
        }
    }
    return true;
}

// @func 0x00266de0
bool sub_0266de0(CombatFollowSkill*,Unk_Npc* n,const Unk_Vec4* pos,bool* near)
{
    auto group=threats(n);
    if (near) *near=false;
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto e=group->GetThreat(i);
        if (!e) continue;
        auto object=resolve(e,0x38);
        if (!object) continue;
        auto snap=snapshot(object);
        auto bit=at<U32>(&g_15790d0,0x14);
        if (!(at<U64>(at<void*>(snap,0x10),0x20+8*(bit>>6))&(1ull<<(bit&63)))) continue;
        if (near) {
            auto d=snapPos(snap).m-pos->m;
            *near=lengthFromSq(d[0]*d[0]+d[2]*d[2])<7.5f;
        }
        return true;
    }
    return false;
}

// @func 0x00267080
bool sub_0267080(CombatFollowSkill* s,Unk_Npc* n) { return canFollow(s,n); }

// @func 0x00267110
bool CombatFollowSkill::Think(Unk_Npc* n) { return canFollow(this,n); }

// @func 0x002671a0
bool sub_02671a0(CombatFollowSkill* s,Unk_Npc* n)
{
    auto st=s->m_fsm.m_pState;
    if (st && (void*)st->field_10==&g_1588108) return false;
    auto t=team(n);
    return t && sub_01b5ec0(t,n);
}

// @func 0x002671e0
void CombatFollowSkill::OnEnter(Unk_Npc* n)
{
    sub_00c0d00(chr(n),"",0,"",3);
    {
        Unk_BuddyLookAimMode look;
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1);
    }
    at<U8>(config(n),0)|=4;
    mode(n,2);
    sub_00c0e30(chr(n));
    flags&=~1;
    lastMove=lastCheck=0xc0000000;
    visited.m=_mm_setzero_ps();
    resetGive(give);
    auto req=sub_02387d0(at<void*>(n,0xf88));
    at<U32>(this,0xa4)=req?at<U32>((void*)req,12):0;
    auto out=settings(this,n);
    StartNewFollow(chr(n),&out);
    sub_02326e0(slot<void*>(n,0xb80,1),4);
    if (sub_0267500(this,n) && sub_02675b0(this,n)) transition(this,g_1588108);
    else if (sub_0267740(this,n,nullptr)>=0) transition(this,g_1588120);
    else if ((at<U8>(n,0xcd8)&0x80) && (at<U8>(n,0x2bb0)&0x14)==0x14 && keepFollowing(this,n)) transition(this,g_1588168);
    else if ((at<U8>(n,0xcd8)&0x40) && (at<U8>(n,0x2c50)&2) && cover(n)) transition(this,g_1588198);
    else transition(this,g_1588180);
}

// @func 0x00267500
bool sub_0267500(CombatFollowSkill* s,Unk_Npc* n)
{
    auto req=sub_02387d0(at<void*>(n,0xf88));
    if (!req || !(req->field_50&2) || !sub_00c2390(chr(n),11)) return false;
    Unk_Vec4 origin={};
    if (!sub_0266de0(s,n,&origin,nullptr)) return false;
    auto post=GetAssignedPost(chr(n),11);
    if (!sub_06dab00(&post)) return false;
    auto p=sub_06da820(&post);
    return sub_02683a0(n,&p);
}

// @func 0x002675b0
bool sub_02675b0(CombatFollowSkill* s,Unk_Npc* n)
{
    Unk_Vec4 p;
    if (at<U8>(n,0xcd8)&0x80) {
        auto frame=at<BoundFrame>(n,0xd0).GetParentSpace();
        p.m=UnkQ_Rotate(frame->m_rot.m,at<Unk_Vec4>(n,0x2bc0).m)+frame->m_pos.m;
    } else {
        auto out=settings(s,n);
        p=snapPos(snapshot(resolve(&out,0x10)));
    }
    return !sub_02683a0(n,&p);
}

// @func 0x00267720
void sub_0267720(CombatFollowSkill* skill) { transition(skill,g_1588108); }

// @func 0x00267740
I32 sub_0267740(CombatFollowSkill* s,Unk_Npc* n,EntitySpawner** out)
{
    auto req=sub_02387d0(at<void*>(n,0xf88));
    if (!req || !at<U32>((void*)req,12)) return -1;
    auto follow=settings(s,n);
    auto leader=snapshot(resolve(&follow,0x10));
    if (!leader) return -1;
    auto target=sub_009c740(chr(n));
    auto leaderPos=snapPos(leader);
    alignas(16) U8 group[96];
    initGroup(group,at<U32>((void*)req,12));
    int count=groupCount(group);
    auto point=[&](int i) { return sub_07a0730(g_1524a70.field_48,U32(groupGet(group,i))); };
    int selected=-1;
    if (target && (at<U8>(target,0x1fd)&1) && sub_020c9f0(target,sub_020b3c0(target,-1)).m_value>600) {
        float best=3.40282346e38f;
        for (int i=0;i<count;++i) {
            auto sp=point(i);
            if (!sp) continue;
            auto p=sub_0795d20(sp).m_pos;
            if (!sub_02683a0(n,&p)) continue;
            float distance=magnitude(p.m-position(n).m);
            if (distance>best || magnitude(leaderPos.m-p.m)<5) continue;
            auto d=_mm_blend_ps(predicted(target).m-p.m,_mm_setzero_ps(),10);
            auto sq=UnkV_Dot3(d,d);
            auto direction=sq[0]>1.e-30f?d*UnkV_RsqrtNR(sq):_mm_setr_ps(0,1,0,0);
            auto axis=UnkQ_Rotate(sub_0795d20(sp).m_rot.m,_mm_setr_ps(0,0,1,0));
            if (sub_00c6e70(sp)) axis=_mm_setzero_ps()-axis;
            if (axis[0]*direction[0]+axis[2]*direction[2]>0.2f) {
                selected=i;
                best=distance;
            }
        }
    } else {
        U64 available[2]={};
        for (int i=0;i<count;++i) {
            auto sp=point(i);
            if (!sp) continue;
            auto p=sub_0795d20(sp).m_pos;
            if (magnitude(p.m-position(n).m)<5 || magnitude(leaderPos.m-p.m)<5) continue;
            if (sub_02683a0(n,&p)) available[i>>6]|=1ull<<(i&63);
        }
        available[0]&=~at<U64>(s,0x80);
        available[1]&=~at<U64>(s,0x88);
        U32 left=__builtin_popcountll(available[0])+__builtin_popcountll(available[1]);
        if (!left) return -1;
        U32 pick=sub_0c6f800()%left;
        for (int i=0;i<count;++i) {
            if ((available[i>>6]&(1ull<<(i&63))) && !pick--) {
                selected=i;
                break;
            }
        }
    }
    if (selected<0 || selected>=count) return -1;
    if (out && !(*out=point(selected))) return -1;
    return selected;
}

// @func 0x00268280
void sub_0268280(CombatFollowSkill* skill) { transition(skill,g_1588120); }

// @func 0x002682a0
bool sub_02682a0(CombatFollowSkill* s,Unk_Npc* n)
{
    return (at<U8>(n,0xcd8)&0x80) && (at<U8>(n,0x2bb0)&0x14)==0x14 && keepFollowing(s,n);
}

// @func 0x00268340
void sub_0268340(CombatFollowSkill* skill) { transition(skill,g_1588168); }

// @func 0x00268360
void sub_0268360(CombatFollowSkill* skill) { transition(skill,g_1588198); }

// @func 0x00268380
void sub_0268380(CombatFollowSkill* skill) { transition(skill,g_1588180); }

// @func 0x002683a0
bool sub_02683a0(Unk_Npc* n,const Unk_Vec4* point)
{
    auto req=(const Unk_02380e0*)sub_02387d0(at<void*>(n,0xf88));
    float radius=req->sub_0238370(chr(n))?8:15;
    auto group=threats(n);
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto e=group->GetThreat(i);
        if (!e || !(at<U8>(e,0x1fd)&1)) continue;
        auto p=resolve(e,0x38);
        if (!p || !Unk_TypeRecordIsA(p->field_38,g_156feb0)) continue;
        auto d=predicted(e).m-point->m;
        float sq=d[0]*d[0]+d[2]*d[2];
        if (sq>radius*radius) continue;
        auto target=sub_009c740((Character*)p);
        bool tracking=target && at<int>(target,0x48)==3;
        if (!Unk_TypeRecordIsA(p->field_38,&g_15790d0) || !slot<bool>(p,0xce0)) {
            if (sq<25) return false;
        } else if (sub_0649970()!=3) {
            if (!slot<void*>(n,0x850) && sq<16) return false;
        } else if (tracking) {
            auto origin=position(p);
            auto path=predicted(target).m-origin.m;
            auto delta=point->m-origin.m;
            float len=UnkV_Dot3(path,path)[0];
            if (len>=1.e-30f) {
                float t=UnkV_Dot3(path,delta)[0]/len;
                delta-=path*_mm_set1_ps(t<0?0:t>1?1:t);
            }
            if (magnitude(delta)<4) return false;
        }
    }
    return true;
}

// @func 0x00268800
U32 CombatFollowSkill::vf_98() { return 0; }

// @func 0x00268810
void sub_0268810(CombatFollowSkill* s,Unk_Npc* n) { s->lastMove=ticks(n); }

// @func 0x00268830
void CombatFollowSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00268840
void CombatFollowSkill::OnExit(Unk_Npc* n)
{
    sub_02326e0(slot<void*>(n,0xb80,1),0);
    sub_0872260(chr(n),0);
    flags&=~1;
}

// @func 0x00268880
bool CombatFollowSkill::vf_30(Unk_Npc* n)
{
    if ((flags&1) || !canFollow(this,n)) return false;
    auto req=sub_02387d0(at<void*>(n,0xf88));
    U32 id=req?at<U32>((void*)req,12):0;
    if (id!=at<U32>(this,0xa4)) {
        at<U32>(this,0xa4)=id;
        visited.m=_mm_setzero_ps();
        auto st=m_fsm.m_pState;
        if (st && ((void*)st->field_10==&g_1588120 || (void*)st->field_10==&g_1588138))
            transition(this,sub_02682a0(this,n)?g_1588168:g_1588180);
    }
    if (sub_0268a90(this,n,&give)) transition(this,g_1588150);
    return sub_0253a80();
}

// @func 0x00268a90
bool sub_0268a90(CombatFollowSkill* s,Unk_Npc* n,BehaviorGive::Params* give)
{
    auto st=s->m_fsm.m_pState;
    if ((st && (void*)st->field_10==&g_1588150) || g_15198f8.sub_00727f0()==5) return false;
    auto out=settings(s,n);
    auto leader=snapshot(resolve(&out,0x10),2);
    if (!leader) return false;
    auto p=snapPos(leader);
    if (magnitude(position(n).m-p.m)>5) return false;
    auto t=team(n);
    return t && (at<U8>(t,0)&16) && (sub_01bd520(t,chr(n),leader,give)||sub_01bd6c0(t,chr(n),leader,give));
}

// @func 0x00268cc0
void sub_0268cc0(CombatFollowSkill* skill) { transition(skill,g_1588150); }

// @func 0x00268ce0
void CombatFollowSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    if (at<U32>(event,0)==0xd3187bd) lastMove=ticks(n);
}

// @func 0x00268d40
void CombatFollowSkill::vf_80() {}

// @func 0x00268d50
bool sub_0268d50(CombatFollowSkill*,Unk_Npc* n)
{
    if (!(at<U8>(n,0x2bb0)&16)) return false;
    RECON_ASSERT(at<U8>(n,0x2bb0)&4,"followEval.m_analyzed","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/combat-follow-skill.cpp","ShouldFollow",0x2f2);
    RECON_ASSERT(at<U8>(n,0x2bb0)&16,"followEval.m_validPath","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/combat-follow-skill.cpp","ShouldFollow",0x2f3);
    if (!(at<float>(n,0x2c40)>12)) {
        sub_009c740(chr(n));
        sub_02387d0(at<void*>(n,0xf88));
    }
    return true;
}

// @func 0x00268e20
void sub_0268e20(CombatFollowSkill* s,Unk_Npc* n)
{
    auto nav=(Unk_NavCharacter*)n;
    if (sub_00c81a0(sub_08688a0(nav)) && sub_086b870(nav)<3) return;
    unsigned index=sub_02671a0(s,n)?2:1;
    if (sub_08682a0(nav)==index) return;
    s->lastCheck=ticks(n);
    if (cover(n)) sub_086a250(nav,index,-1);
    else sub_086a1d0(chr(n),index,-1);
}

// @func 0x00268f10
Unk_SkillState* sub_0268f10(const Unk_SkillStateDesc* d,void*) { return new Unk_1499de8(d); }

// @func 0x00268f50
Unk_SkillState* sub_0268f50(const Unk_SkillStateDesc* d,void*) { return new Unk_1499e40(d); }

// @func 0x00268f90
Unk_SkillState* sub_0268f90(const Unk_SkillStateDesc* d,void*) { return new Unk_1499e98(d); }

// @func 0x00268fd0
void sub_0268fd0(CombatFollowSkill* skill) { transition(skill,g_1588138); }

// @func 0x00268ff0
Unk_SkillState* sub_0268ff0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499ef0(d); }

// @func 0x00269030
Unk_SkillState* sub_0269030(const Unk_SkillStateDesc* d,void*) { return new Unk_1499f48(d); }

// @func 0x00269070
Unk_SkillState* sub_0269070(const Unk_SkillStateDesc* d,void*) { return new Unk_1499fa0(d); }

// @func 0x002690b0
Unk_SkillState* sub_02690b0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499ff8(d); }

// @func 0x002690f0 sym=_ZN17CombatFollowSkillD2Ev
// @func 0x00269110 sym=_ZN17CombatFollowSkillD0Ev
CombatFollowSkill::~CombatFollowSkill() {}

// @func 0x00269140
U32 CombatFollowSkill::vf_70() { return 0xa0; }

// @func 0x00269150
float CombatFollowSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x00269160 sym=_ZN11Unk_1499de8D2Ev
// @func 0x00269170 sym=_ZN11Unk_1499de8D0Ev
Unk_1499de8::~Unk_1499de8() {}

// @func 0x00269180
void Unk_1499de8::OnEnter()
{
    auto n=GetNpc();
    clearPost(n);
    BehaviorFollow::Params p;
    p.field_04=2|(slot<bool>(n,0x740)<<2);
    startChild<BehaviorFollow>(n,p);
    if (slot<bool>(n,0x740) && sub_009c740(chr(n))) {
        Unk_LookAimMode_1494f88 look;
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1);
    }
}

// @func 0x002692c0
void Unk_1499de8::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    Unk_BuddyLookAimMode look;
    sub_00ac0f0(chr(n),"",0,"",&look,0,-1);
}

// @func 0x00269330
bool Unk_1499de8::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    sub_02387d0(at<void*>(n,0xf88));
    sub_0268e20(s,n);
    auto b=child(n);
    if ((at<U8>(n,0xcd8)&0x80) && (at<U8>(n,0x2bb0)&4) && at<float>(n,0x2c40)<12 &&
        sub_0267500(s,n) && sub_02675b0(s,n)) transition(s,g_1588108);
    else if (b && !finished(b)) {
        if (sub_0267740(s,n,nullptr)>=0) transition(s,g_1588120);
    } else {
        auto pack=slot<void*>(n,0x850);
        if (pack && at<U32>(pack,8)==0xac710200 && (at<U8>(n,0x2c50)&2)) transition(s,g_1588198);
        else if (b && (at<U32>(b,8)&3)==2 && sub_0267500(s,n) && sub_02675b0(s,n)) transition(s,g_1588108);
        else transition(s,g_1588180);
    }
    return true;
}

// @func 0x00269470
void Unk_1499de8::vf_38() {}

// @func 0x00269480
void Unk_1499de8::vf_40() {}

// @func 0x00269490 sym=_ZN11Unk_1499e40D2Ev
// @func 0x002694a0 sym=_ZN11Unk_1499e40D0Ev
Unk_1499e40::~Unk_1499e40() {}

// @func 0x002694b0
void Unk_1499e40::OnEnter()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    useCap=false;
    moving=sub_0269810(this);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) {
        s->lastCheck=ticks(n);
        sub_086a1d0(chr(n),1,-1);
    }
}

// @func 0x00269510
void Unk_1499e40::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    sub_00c0d00(chr(n),"",0,"",0);
    if (useCap) sub_0869fc0(chr(n),1);
}

// @func 0x00269570
bool Unk_1499e40::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    auto out=settings(s,n);
    auto leader=snapshot(resolve(&out,0x10));
    if (sub_0267500(s,n) && sub_02675b0(s,n)) {
        transition(s,g_1588108);
        return true;
    }
    auto p=snapPos(leader);
    bool path=(at<U8>(n,0xcd8)&0x80) && (at<U8>(n,0x2bb0)&16);
    if (!sub_02683a0(n,&p)) transition(s,g_1588180);
    else if (path && at<float>(n,0x2c40)>20) transition(s,g_1588168);
    else if (!moving) {
        if (!sub_0269810(this)) transition(s,path?g_1588168:g_1588180);
    } else if (!sub_02683a0(n,&destination)) transition(s,g_1588180);
    else {
        auto b=child(n);
        if (b && !finished(b)) return true;
        if (b && (at<U32>(b,8)&1) && useCap) {
            auto target=sub_009c740(chr(n));
            if ((!target || !sub_020d100(target)) && sub_00c8200(slot<const Unk_ActionPack*>(n,0x850))) {
                transition(s,g_1588138);
                return true;
            }
        }
        transition(s,g_1588180);
    }
    return true;
}

// @func 0x00269810
bool sub_0269810(Unk_1499e40* state)
{
    auto s=(CombatFollowSkill*)state->m_pOwner;
    auto n=state->GetNpc();
    EntitySpawner* sp=nullptr;
    int index=sub_0267740(s,n,&sp);
    if (index<0) return false;
    BehaviorShootMoving::Params p;
    at<int>(&p,0x5c)=1;
    at<int>(&p,0xa4)=0;
    at<float>(&p,0x54)=at<float>(&p,0x58)=-1;
    auto pack=sub_00c6e70(sp);
    if (pack) {
        U32 handle;
        sub_0898520(&handle,pack);
        at<U32>(&p,0x30)=handle;
    } else {
        auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
        auto loc=sub_0795d20(sp);
        auto q=UnkQ_Conj(parent->m_rot.m);
        auto pos=UnkQ_InvRotate(parent->m_rot.m,loc.m_pos.m-parent->m_pos.m);
        at<Unk_Vec4>(&p,0x20).m=pos;
        auto axis=UnkQ_Rotate(UnkQ_Mul(q,loc.m_rot.m),_mm_setr_ps(0,0,1,0));
        at<Unk_Vec4>(&p,0xc0).m=pos+axis*_mm_set1_ps(100);
        at<U8>(&p,0xd0)=1;
    }
    state->useCap=pack!=nullptr;
    startChild<BehaviorShootMoving>(n,p);
    state->moving=true;
    state->destination=sub_0795d20(sp).m_pos;
    auto req=sub_02387d0(at<void*>(n,0xf88));
    alignas(16) U8 group[96];
    initGroup(group,at<U32>((void*)req,12));
    U32 used=__builtin_popcountll(at<U64>(s,0x80))+__builtin_popcountll(at<U64>(s,0x88));
    if (used>=groupCount(group)-1) s->visited.m=_mm_setzero_ps();
    at<U64>(s,0x80+8*(index>>6))|=1ull<<(index&63);
    return true;
}

// @func 0x00269b60 sym=_ZN11Unk_1499e98D2Ev
// @func 0x00269b70 sym=_ZN11Unk_1499e98D0Ev
Unk_1499e98::~Unk_1499e98() {}

// @func 0x00269b80
void Unk_1499e98::OnEnter()
{
    auto n=GetNpc();
    auto pack=sub_00c8200(slot<const Unk_ActionPack*>(n,0x850));
    if (!pack) return;
    runner(n)->sub_010df00(n);
    BehaviorUseCap::Params p(pack,0);
    auto b=new BehaviorUseCap(&p);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00269c10
void Unk_1499e98::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00269c30
bool Unk_1499e98::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!sub_00c8200(slot<const Unk_ActionPack*>(n,0x850))) transition(s,g_1588180);
    else {
        auto target=sub_009c740(chr(n));
        if (target && sub_020d100(target)) transition(s,g_1588180);
        else if (!b || finished(b)) {
            if (sub_0267500(s,n) && sub_02675b0(s,n)) transition(s,g_1588108);
            else transition(s,sub_0267740(s,n,nullptr)>=0?g_1588120:g_1588168);
        }
    }
    return true;
}

// @func 0x00269d10 sym=_ZN11Unk_1499ef0D2Ev
// @func 0x00269d20 sym=_ZN11Unk_1499ef0D0Ev
Unk_1499ef0::~Unk_1499ef0() {}

// @func 0x00269d30
void Unk_1499ef0::OnEnter()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    sub_0869fc0(chr(n),1);
    start=ticks(n);
    BehaviorShootStationary::Params p(1,1,-1,false);
    p.mode=sub_02671a0(s,n)?2:1;
    startChild<BehaviorShootStationary>(n,p);
}

// @func 0x00269e10
void Unk_1499ef0::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00269e30
bool Unk_1499ef0::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    sub_0268e20(s,n);
    auto target=sub_009c740(chr(n));
    auto req=(const Unk_02380e0*)sub_02387d0(at<void*>(n,0xf88));
    if (target && sub_020c9f0(target,sub_020b3c0(target,-1)).m_value>600 &&
        sub_0267740(s,n,nullptr)>=0 && req->sub_0238370(chr(n))) transition(s,g_1588120);
    else if (sub_02682a0(s,n) && sub_0268d50(s,n)) transition(s,g_1588168);
    else if (sub_0267500(s,n) && sub_02675b0(s,n)) transition(s,g_1588108);
    return true;
}

// @func 0x00269fd0 sym=_ZN11Unk_1499f48D2Ev
// @func 0x00269fe0 sym=_ZN11Unk_1499f48D0Ev
Unk_1499f48::~Unk_1499f48() {}

// @func 0x00269ff0
void Unk_1499f48::OnEnter()
{
    auto n=GetNpc();
    BehaviorCover::Params p;
    at<U8>(&p,8)=1;
    startChild<BehaviorCover>(n,p);
    start=ticks(n);
    auto player=sub_049c630(0);
    auto pack=sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850));
    if (!at<void*>(n,0x610) || !pack || !player) return;
    auto ctrl=ctrl8(n);
    if (!ctrl) return;
    auto pos=position(n);
    auto delta=_mm_blend_ps(pos.m-position(player).m,_mm_setzero_ps(),10);
    auto sq=UnkV_Dot3(delta,delta);
    auto dir=sq[0]>1.e-30f?delta*UnkV_RsqrtNR(sq):_mm_setr_ps(0,1,0,0);
    auto q=at<BoundFrame>((void*)pack,0x20).GetLocatorWs().m_rot;
    auto axis=UnkQ_Rotate(q.m,_mm_setr_ps(1,0,0,0));
    if (dir[0]*axis[0]+dir[2]*axis[2]>0) sub_0199100(ctrl);
    else sub_0199160(ctrl);
}

// @func 0x0026a220
void Unk_1499f48::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0026a240
bool Unk_1499f48::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    sub_0268e20(s,n);
    auto t=team(n);
    auto target=sub_009c740(chr(n));
    if (t && target) {
        if (auto object=resolve(target,0x38)) {
            auto pos=position(object);
            if (sub_01b3c00(t,chr(n)) && !sub_00b1200(chr(n),pos)) {
                transition(s,g_1588180);
                return true;
            }
        }
    }
    if (sub_02682a0(s,n) && sub_0268d50(s,n)) transition(s,g_1588168);
    else {
        if (sub_0267500(s,n)) {
            auto p=position(n);
            if (!sub_02683a0(n,&p)) {
                transition(s,g_1588108);
                return true;
            }
        }
        if (!child(n)) transition(s,g_1588180);
    }
    return true;
}

// @func 0x0026a470 sym=_ZN11Unk_1499fa0D2Ev
// @func 0x0026a480 sym=_ZN11Unk_1499fa0D0Ev
Unk_1499fa0::~Unk_1499fa0() {}

// @func 0x0026a490
void Unk_1499fa0::OnEnter()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    clearPost(n);
    moving=false;
    sub_026a740(this);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) {
        s->lastCheck=ticks(n);
        sub_086a1d0(chr(n),1,-1);
    }
}

// @func 0x0026a530
void Unk_1499fa0::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0026a550
bool Unk_1499fa0::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    auto target=sub_009c740(chr(n));
    auto req=(const Unk_02380e0*)sub_02387d0(at<void*>(n,0xf88));
    if (target && sub_020d100(target) && req->sub_0238370(chr(n))) {
        auto p=position(n);
        if (sub_02683a0(n,&p)) {
            transition(s,g_1588180);
            return true;
        }
    }
    if (sub_02682a0(s,n) && sub_0268d50(s,n)) transition(s,g_1588168);
    else {
        if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a1d0(chr(n),1,-1);
        if (!at<U8>(n,0x2a23)) moving=false;
        if (!moving) {
            if (!sub_026a740(this)) transition(s,(at<U8>(n,0x2bb0)&16)?g_1588168:g_1588180);
        } else if (!b || finished(b)) transition(s,g_1588180);
    }
    return true;
}

// @func 0x0026a740
bool sub_026a740(Unk_1499fa0* state)
{
    auto n=state->GetNpc();
    if (!sub_00c2390(chr(n),11)) return true;
    auto post=GetAssignedPost(chr(n),11);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    auto req=(const Unk_02380e0*)sub_02387d0(at<void*>(n,0xf88));
    auto out=settings(state->m_pOwner,n);
    auto leader=snapshot(resolve(&out,0x10));
    BehaviorShootMoving::Params p;
    bool slow=req->sub_0238370(chr(n)) && sub_01b3c00(team(n),chr(n));
    at<int>(&p,0x5c)=1;
    at<int>(&p,0xa4)=slow?2:0;
    at<float>(&p,0x58)=slow?1.5f:-1.f;
    at<float>(&p,0x54)=-1;
    at<Unk_Vec4>(&p,0x20)=localPost(n,post);
    auto target=sub_009c740(chr(n));
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    auto pos=target?predicted(target):snapPos(leader);
    at<Unk_Vec4>(&p,0xc0).m=UnkQ_InvRotate(parent->m_rot.m,pos.m-parent->m_pos.m);
    at<U8>(&p,0xd0)=1;
    startChild<BehaviorShootMoving>(n,p);
    state->moving=true;
    return true;
}

// @func 0x0026aae0 sym=_ZN11Unk_1499ff8D2Ev
// @func 0x0026aaf0 sym=_ZN11Unk_1499ff8D0Ev
Unk_1499ff8::~Unk_1499ff8() {}

// @func 0x0026ab00
void Unk_1499ff8::OnEnter()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    s->give.field_10=true;
    startChild<BehaviorGive>(n,s->give);
    resetGive(s->give);
}

// @func 0x0026aba0
void Unk_1499ff8::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0026abc0
bool Unk_1499ff8::Eval()
{
    auto s=(CombatFollowSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!b || finished(b)) transition(s,sub_02682a0(s,n) && sub_0268d50(s,n)?g_1588168:g_1588180);
    return true;
}

// @func 0x0026acc0 sym=_GLOBAL__sub_I_combat_follow_skill.cpp
I32 followTimes[]={0,150,300,300};
static Unk_ScriptPointer loadProfile(U32 id) {
    Unk_ScriptPointer p={nullptr,-1,id,nullptr};
    sub_002e8f0(&p);
    return p;
}
Unk_ScriptPointer followProfiles[]={
    loadProfile(0x3147c9c5),loadProfile(0x1e46953c),loadProfile(0x0298ea3e),
    loadProfile(0x93502fa0),loadProfile(0x3a6013ca),loadProfile(0xfd6fda83),
    loadProfile(0x3873cc3a)
};

static_assert(__builtin_offsetof(CombatFollowSkill,lastCheck)==0xa8,"follow clock");
static_assert(__builtin_offsetof(CombatFollowSkill,flags)==0xb0,"follow flags");
static_assert(__builtin_offsetof(Unk_1499e40,moving)==0x1c,"moving flag");
static_assert(__builtin_offsetof(Unk_1499e40,destination)==0x20,"combat point");
static_assert(sizeof(Unk_1499e40)==0x30,"combat point state");
Unk_SkillStateDesc g_1588168(sub_0268f10,"Follow",3);
Unk_SkillStateDesc g_1588120(sub_0268f50,"CombatPoint",3);
Unk_SkillStateDesc g_1588138(sub_0268f90,"UseCap",3);
Unk_SkillStateDesc g_1588180(sub_0268ff0,"Stand",3);
Unk_SkillStateDesc g_1588198(sub_0269030,"Hunker",3);
Unk_SkillStateDesc g_1588108(sub_0269070,"Flee",3);
Unk_SkillStateDesc g_1588150(sub_02690b0,"Supply",3);
