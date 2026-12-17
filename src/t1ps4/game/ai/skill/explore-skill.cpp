// t1ps4/src/game/ai/skill/explore-skill.cpp
// TU 271, 0x0244090..0x0246999, 54 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/level.h"
#include "unk/startup.h"
#include "unk/game-interactable.h"

void* sub_04d6c80();
U32 sub_0c6f800();
void* sub_0bc4c30(U32);
void sub_0bedc00(const char*,...);
Unk_ActionPack* GetCinematicApFromSpawner(const EntitySpawner*);
const Unk_ActionPack* sub_00c8200(const Unk_ActionPack*);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);

// TU145's local Params view includes 7 tail padding bytes. Here the
// next index starts at +0xa4, four bytes before the end of that view.
// Clang 3.8 ignores asm labels on complete constructors. Label the call instead.
void initExploreGive(void*) asm("_ZN12BehaviorGive6ParamsC2Ev");
struct ExploreGive {
    U32 type,item,arg,mode;
    U8 flags;
    ExploreGive() { initExploreGive(this); }
};
void constructGive(Behavior*,const void*) asm("_ZN12BehaviorGiveC2EPKv");

// Unk_IdGroupRef is private to id-group.cpp. Direct calls avoid
// introducing a second definition of the group interface.
void initExploreGroup(void*, U32) asm("_ZN14Unk_IdGroupRefC2Ej");
struct ExploreGroup {
    U64 storage[5];
    ExploreGroup(U32 id) { initExploreGroup(this, id); }
    U32 Count() asm("_ZN14Unk_IdGroupRef5CountEv");
    U64 Get(U32) asm("_ZN14Unk_IdGroupRef3GetEj");
};

// Bit 7 visited, low seven bits reference count.  External linkage: the original takes its
// address with a relaxed GOT load (lea, then indexed) [V 0x244090].
U8 g_1587600[128];
static EntitySpawner* walkSpawner(U32 id) {
    auto sp=sub_07a0730(g_1524a70.field_48,id);
    if (!sp) sub_0bedc00("Explore Skill failed to find walk spawner \"%s\"\n","");
    return sp;
}
static Unk_EntityDbValue* value(EntitySpawner* sp,U32 key) {
    return sub_079ea80(at<Unk_EntityDbTable*>(sp,0x68),key);
}
static U32 readId(EntitySpawner* sp,U32 key) {
    auto v=value(sp,key);
    U32 def=0;
    return v?sub_079eba0(v,&def):0;
}
static void invalidSchema() {
    sub_0bedc00("Explore skill can only use CAPs and explore-walk schemas!\n");
}
static I32 runtimeIndex(EntitySpawner* sp) {
    auto v=value(sp,0xe1c43251);
    I32 def=-1;
    return v?sub_079eb40(v,&def):def;
}
static I32 walkIndex(U32 id) {
    auto sp=walkSpawner(id);
    return sp?runtimeIndex(sp):-1;
}
static bool finishExplore(Unk_Npc* n) {
    auto slot=at<void*>(n,0xf88);
    auto req=(AiRequest*)((uintptr_t(slot)+0x2f)&~uintptr_t(15));
    if (req->sub_0238000() && !at<U8>(slot,0x94)) {
        at<U8>(slot,0x94)=1;
        if (at<U8>(slot,0xbc)&2) sub_076ec60(&at<Unk_SsAction>(slot,0x98));
    }
    return false;
}

// Vtable 0x1497090
class ExploreSkill : public Unk_Skill {
public:
    ExploreSkill();
    ~ExploreSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 start;
    U32 field_84,walkGroup,current;
    ExploreGive give;
    struct Visit { U32 index; I32 tick; } history[4];
    signed char cursor;
    U32 ids[128],size;
    void syncWalkGroup();
    bool tryGive(Unk_Npc*,ExploreGive*);
    bool recent(Unk_Npc*,U32,const I32*);
    bool TryLook(Unk_Npc*,bool,Unk_Vec4*);
    void updateLook(Unk_Npc* n,I32& last,I32 duration) {
        auto look=Unk_NpcBuddyLookAim(chr(n));
        Unk_Vec4 point;
        if (look && ticks(n)-last>600 && TryLook(n,true,&point)) {
            last=ticks(n)+duration;
            Unk_AiFrame time;
            time.m_value=duration;
            look->sub_01d3450(chr(n),point,time,1);
        }
    }
};

// Vtable 0x1497160
class Unk_1497160 : public Unk_SkillState {
public:
    Unk_1497160(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497160() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    I32 start=0,lastLook=0;
    bool moving,useCap;
    bool TryMove();
};

// Vtable 0x14971b8
class Unk_14971b8 : public Unk_SkillState {
public:
    Unk_14971b8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14971b8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    I32 lastLook=0,start=0;
};

// Vtable 0x1497210
class Unk_1497210 : public Unk_SkillState {
public:
    Unk_1497210(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497210() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1497268
class Unk_1497268 : public Unk_SkillState {
public:
    Unk_1497268(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497268() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587698;   // Explore
extern Unk_SkillStateDesc g_15876b0;   // Wait
extern Unk_SkillStateDesc g_15876c8;   // UseCap
extern Unk_SkillStateDesc g_1587680;   // Supply

// @func 0x00244090
void sub_0244090() { memset(g_1587600,0,sizeof g_1587600); }

// @func 0x002440b0
void IncWalkSpawnerData(U32 id)
{
    auto sp=walkSpawner(id);
    if (!sp) return;
    I32 def=-2;
    auto v=value(sp,0xe1c43251);
    if (!v) { invalidSchema(); return; }
    auto index=const_cast<I32*>(sub_079ec30(v,&def));
    if (*index==-1) {
        for (int i=0;i<128;++i) {
            if (g_1587600[i]&127) continue;
            g_1587600[i]=1;
            *index=i;
            return;
        }
        RECON_ASSERTF(false,"newRuntimeDataIndex != -1","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","IncWalkSpawnerData",0x56,"UNABLE TO ALLOC EXPLORE RUNTIME DATA! Use fewer explore spawners, or get a programmer to increase the limit");
        *index=-1;
    } else if (*index<0) invalidSchema();
    else {
        RECON_ASSERT(*index<128,"*pRuntimeDataIndex >= 0 && *pRuntimeDataIndex < kMaxExplorePoints","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","IncWalkSpawnerData",0x61);
        auto& entry=g_1587600[*index];
        RECON_ASSERT(!(entry&64),"g_exploreData[*pRuntimeDataIndex].m_refCount < (1<<6)","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","IncWalkSpawnerData",0x62);
        entry=(entry&128)|((entry+1)&127);
    }
}

// @func 0x00244280
void sub_0244280(U32 id)
{
    auto sp=walkSpawner(id);
    if (!sp) return;
    auto v=value(sp,0xe1c43251);
    I32 def=-1;
    if (!v) { invalidSchema(); return; }
    auto index=const_cast<I32*>(sub_079ec30(v,&def));   // not checked for NULL in the original
    if (*index<0) { invalidSchema(); return; }
    RECON_ASSERT(*index<128,"*pRuntimeDataIndex >= 0 && *pRuntimeDataIndex < kMaxExplorePoints","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","DecWalkSpawnerData",0x7c);
    auto& entry=g_1587600[*index];
    RECON_ASSERT(entry&127,"g_exploreData[*pRuntimeDataIndex].m_refCount > 0","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","DecWalkSpawnerData",0x7d);
    entry=(entry&128)|((entry-1)&127);
    if (!(entry&127)) *index=-1;
}

// @func 0x002443d0
void ExploreSkill::syncWalkGroup()
{
    ExploreGroup group(walkGroup);
    int count=group.Count();
    for (int i=0;i<count;++i) {
        auto id=group.Get(i);
        U32 j=0;
        while (j<size && ids[j]!=id) ++j;
        if (j==size && size<128) {
            ids[size++]=id;
            IncWalkSpawnerData(id);
        }
    }
    for (U32 i=0;i<size;) {
        int j=0;
        while (j<count && group.Get(j)!=ids[i]) ++j;
        if (j<count) ++i;
        else {
            sub_0244280(ids[i]);
            ids[i]=ids[--size];
        }
    }
}

// @func 0x002445a0
// start and field_84 are cleared together (one qword store) before give is constructed [V 0x2445ca].
ExploreSkill::ExploreSkill() : Unk_Skill("ExploreSkill"),start(0),field_84(0)
{
    for (auto& visit:history) visit.tick=0;
}

// @func 0x00244610
const char* ExploreSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00244640
bool sub_0244640(ExploreSkill*,Unk_Npc* n)
{
    auto slot=at<void*>(n,0xf88);
    return slot && sub_02387f0(slot);
}

// @func 0x00244660
bool ExploreSkill::Think(Unk_Npc* n) { return sub_0244640(this,n); }

// @func 0x00244680
void ExploreSkill::OnEnter(Unk_Npc* n)
{
    walkGroup=sub_02387f0(at<void*>(n,0xf88))->m_08;
    current=0;
    at<U8>(this,0x7f)&=~3;
    cursor=-1;
    start=I32(0xc0000000);
    give=ExploreGive();
    sub_086a760((Unk_NavCharacter*)n);
    if (auto ctrl=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(ctrl,0x110);
    ExploreGroup group(walkGroup);
    auto count=group.Count();
    RECON_ASSERTF(count<=128,"walkCount <= kMaxExplorePoints","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","OnEnter",0x10b,"Please provide fewer than %d walk points to explore, or talk to Max.",128);
    if (count>128) count=128;
    for (U32 i=0;i<count;++i) {
        ids[i]=group.Get(i);
        IncWalkSpawnerData(ids[i]);
    }
    size=count;
    transition(this,g_1587698);
}

// @func 0x00244830
void sub_0244830(ExploreSkill* skill) { transition(skill,g_1587698); }

// @func 0x00244850
void sub_0244850(ExploreSkill*,Unk_Npc* n,U32 message,U32 recipient)
{
    if (!message) return;
    Process* p=recipient==0xffb75566?(Process*)n:recipient?sub_0a7a3d0(&g_1769bb0,recipient):nullptr;
    Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},empty={},result;
    if (p || recipient==0xffb75566)
        sub_0a71ca0(&result,nullptr,0,message,p?p->m_pHandle:nullptr,p?p->field_8c:0,&actor,&empty,&empty,&empty);
    else sub_0777390(&g_1642b90,message,&actor,&empty,&empty,&empty);
}

// @func 0x00244ab0
void ExploreSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x00244ac0
void ExploreSkill::OnExit(Unk_Npc* n)
{
    at<U8>(this,0x7f)&=~1;
    ExploreGroup group(walkGroup);
    int count=group.Count();
    syncWalkGroup();
    for (int i=0;i<count;++i) {
        sub_0244280(group.Get(i));
        ids[i]=0;
    }
    size=0;
}

// @func 0x00244b50
bool ExploreSkill::tryGive(Unk_Npc* n,ExploreGive* params)
{
    if ((m_fsm.m_pState && m_fsm.m_pState->field_10==(const Unk_FsmStateDesc*)&g_1587680) ||
        g_15198f8.sub_00727f0()==5 || !(at<U8>(n,0x494)&2) || (at<U8>(this,0x7f)&2)) return false;
    auto handle=sub_04aac00(0);
    if (!handle.m_pRec || !handle.m_id) return false;
    auto p=handle.m_pRec->m_pProcess;
    if (!p || p->field_8c!=handle.m_id) return false;
    auto snap=at<ProcessSnapshot*>(p,0x80);
    if (snap && sub_0a73a90(snap)) {
        auto bit=at<U32>(sub_04d6c80(),0x14);
        if (!((at<U64>(at<void*>(snap,8),0x20+8*(bit>>6))>>(bit&63))&1)) snap=nullptr;
    } else snap=nullptr;
    auto a=position(n);
    auto d=at<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m-a.m;
    if (lengthFromSq(UnkV_Dot3(d,d)[0])>10.f) return false;
    auto holder=at<void**>(n,0xf78);
    return holder && *holder && (at<U8>(*holder,0)&32) && sub_01bd520(*holder,chr(n),snap,params);
}

// @func 0x00244d30
bool ExploreSkill::vf_30(Unk_Npc* n)
{
    if ((at<U8>(this,0x7f)&1) || !sub_0244640(this,n)) return false;
    if (U32(sub_0649970())<=1 && sub_086a2e0((Unk_NavCharacter*)n)) sub_086a1d0(chr(n),0,-1);
    if (sub_086b870((Unk_NavCharacter*)n)<2.f) at<U8>(n,0x5f1)|=16;
    {
        Unk_BuddyLookAimMode look;
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    }
    return sub_0253a80();
}

// @func 0x00244e10
void ExploreSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    if (at<U32>(event,0)!=0xcbda08e8) return;
    auto param=event->m_numParams>0?event->m_params:&g_17697c0;
    if (((AiRequest*)Unk_AsBoxed(param)->GetPointer())->sub_0238000()==0x8d3e4821) {
        OnExit(n);
        OnEnter(n);
    }
}

// @func 0x00244eb0
void ExploreSkill::vf_80() {}

// @func 0x00244ec0
bool ExploreSkill::recent(Unk_Npc* n,U32 index,const I32* period)
{
    // Q14: indexed loop, so the unrolled compares share one indexed tail as in the original [V 0x244efb].
    for (int i=0;i<4;++i)
        if (history[i].index==index) return ticks(n)-history[i].tick<*period;
    return false;
}

// @func 0x00244f10
I32 ChooseRandomBit(const U64* bits)
{
    auto count=__builtin_popcountll(bits[0])+__builtin_popcountll(bits[1]);
    RECON_ASSERT(count,"count>0","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","ChooseRandomBit",0x1e7);
    auto pick=sub_0c6f800()%count;
    int word=0;
    auto mask=bits[0];
    while (!mask || pick) {
        if (!mask) mask=bits[++word];
        else { mask&=mask-1; --pick; }
    }
    return word*64+__builtin_ctzll(mask);
}

// @func 0x00245040
bool ExploreSkill::TryLook(Unk_Npc* n,bool wide,Unk_Vec4* out)
{
    ExploreGroup group(sub_02387f0(at<void*>(n,0xf88))->m_0c);
    U32 count=group.Count();
    RECON_ASSERTF(count<=128,"lookCount <= kMaxExplorePoints","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryLook",0x1fd,"Too many look points (%d > %d max), please provide fewer, or talk to Max.",count,128);
    U64 bits[2]={};
    I32 period=1500;
    for (U32 i=0;i<count;++i) {
        if (recent(n,i,&period)) continue;
        auto sp=sub_07a0730(g_1524a70.field_48,group.Get(i));
        if (!sp) { sub_0bedc00("Explore Skill failed to find look spawner \"%s\"\n",""); continue; }
        if (sub_01d3290(chr(n),sub_0795d20(sp).m_pos,wide?10.f:25.f,30.f,wide?80.f:10.f))
            bits[i>>6]|=U64(1)<<(i&63);
    }
    if (!bits[0] && !bits[1]) return false;
    auto index=ChooseRandomBit(bits);
    cursor=(cursor+1)&3;
    history[cursor].index=index;
    history[cursor].tick=ticks(n);
    auto sp=sub_07a0730(g_1524a70.field_48,group.Get(index));
    RECON_ASSERT(sp,"pLookSpawner","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryLook",0x223);
    *out=sub_0795d20(sp).m_pos;
    return true;
}

// @func 0x00245360
Unk_SkillState* sub_0245360(const Unk_SkillStateDesc* d,void*) { return new Unk_1497160(d); }

// @func 0x002453b0
Unk_SkillState* sub_02453b0(const Unk_SkillStateDesc* d,void*) { return new Unk_14971b8(d); }

// @func 0x00245400
void sub_0245400(ExploreSkill* skill) { transition(skill,g_15876b0); }

// @func 0x00245420
Unk_SkillState* sub_0245420(const Unk_SkillStateDesc* d,void*) { return new Unk_1497210(d); }

// @func 0x00245460
void sub_0245460(ExploreSkill* skill) { transition(skill,g_15876c8); }

// @func 0x00245480
Unk_SkillState* sub_0245480(const Unk_SkillStateDesc* d,void*) { return new Unk_1497268(d); }

// @func 0x002454c0
void sub_02454c0(ExploreSkill* skill) { transition(skill,g_1587680); }

// @func 0x002454e0 sym=_ZN12ExploreSkillD2Ev
// @func 0x00245500 sym=_ZN12ExploreSkillD0Ev
ExploreSkill::~ExploreSkill() {}

// @func 0x00245530
U32 ExploreSkill::vf_70() { return 0xa0; }

// @func 0x00245540 sym=_ZN11Unk_1497160D2Ev
// @func 0x00245550 sym=_ZN11Unk_1497160D0Ev
Unk_1497160::~Unk_1497160() {}

// @func 0x00245560
void Unk_1497160::OnEnter()
{
    auto n=GetNpc();   // Q14: the npc is fetched before the two stores, as in the original
    useCap=false;
    lastLook=I32(0xc0000000);
    start=ticks(n);
    moving=TryMove();
}

// @func 0x002455a0
void Unk_1497160::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    // Restores the speed scale only when no CAP was used (byte +0x25 tested with je) [V 0x2455c6].
    if (!useCap) sub_0869fc0(chr(n),1.f);
}

// @func 0x002455f0
bool Unk_1497160::Eval()
{
    auto s=(ExploreSkill*)m_pOwner;
    auto n=GetNpc();
    if (auto b=child(n)) sub_0bebb00(at<void*>(b,0x18),0xba209099);
    auto b=child(n);
    if (s->tryGive(n,&s->give)) transition(s,g_1587680);
    else if (!moving) moving=TryMove();
    else if (!b || finished(b)) {
        // Q14: completed (status 3) written as the 2-bit compare the original makes; after
        // finished() this equals testing bit 0 [V 0x245678].
        if (b && (at<U32>(b,8)&3)==3 && useCap &&sub_00c8200(slot<const Unk_ActionPack*>(n,0x850)))
            transition(s,g_15876c8);
        else transition(s,g_15876b0);
    } else {
        if (ticks(n)-start>300) {
            auto holder=at<void**>(n,0xf78);   // read only after the time test [V 0x2456fb]
            if (holder && *holder) sub_01b7180(*holder,chr(n));
        }
        s->updateLook(n,lastLook,450);
    }
    return true;
}

// @func 0x002457a0
void Unk_1497160::vf_38() {}

// @func 0x002457b0
void Unk_1497160::vf_40() {}

// @func 0x002457c0
bool Unk_1497160::TryMove()
{
    auto n=GetNpc();
    auto s=(ExploreSkill*)m_pOwner;
    auto req=sub_02387f0(at<void*>(n,0xf88));
    auto settings=(I32*)sub_0bc4c30(req->m_settingsId);
    ExploreGroup group(s->walkGroup);
    auto count=group.Count();
    RECON_ASSERTF(count<=128,"walkCount <= kMaxExplorePoints","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryMove",0x247,"Please provide fewer than %d walk points to explore, or talk to Max.",128);
    s->syncWalkGroup();
    I32 selected=-1;
    if (*settings==1) {
        for (U32 i=0;i<count;++i) {
            auto index=walkIndex(group.Get(i));
            if (index>=0 && !(g_1587600[index]&128)) {
                g_1587600[index]|=128;
                selected=i;
                break;
            }
        }
        if (selected<0) {
            if (req->m_flag14) return finishExplore(n);
            for (U32 i=0;i<count;++i) {
                auto index=walkIndex(group.Get(i));
                if (index<0) continue;
                if (selected<0) {
                    selected=i;
                    g_1587600[index]|=128;
                } else g_1587600[index]&=127;
            }
        }
    } else if (*settings==0 || *settings==2) {
        bool cycle=*settings==2;
        if (!cycle && req->m_flag14)
            sub_0bedc00("Explore Skill random cannot wait. I don't know what you'd expect me to do in that case!\nUse one of the sequential modes instead.");
        U64 choices[2]={};
        for (U32 i=0;i<count;++i) {
            auto index=walkIndex(group.Get(i));
            if (index>=0 && !(g_1587600[index]&128)) choices[i>>6]|=U64(1)<<(i&63);
        }
        if (!cycle && s->current) {
            auto sp=walkSpawner(s->current);
            if (sp) {
                auto index=runtimeIndex(sp);
                RECON_ASSERT(index>=0,"runtimeDataIndex>=0","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryMove",0x2f8);
                g_1587600[index]&=127;
            }
        }
        if (cycle && !(choices[0]|choices[1])) {
            if (req->m_flag14) return finishExplore(n);
            for (U32 i=0;i<count;++i) {
                auto index=walkIndex(group.Get(i));
                if (index<0) continue;
                g_1587600[index]&=127;
                choices[i>>6]|=U64(1)<<(i&63);
            }
        }
        if (choices[0]|choices[1]) {
            selected=ChooseRandomBit(choices);
            auto sp=sub_07a0730(g_1524a70.field_48,group.Get(selected));
            RECON_ASSERT(sp,"pWalkSpawner","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryMove",cycle?0x2c5:0x304);
            auto index=runtimeIndex(sp);
            RECON_ASSERT(index>=0,"runtimeDataIndex>=0","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","TryMove",cycle?0x2c9:0x308);
            g_1587600[index]|=128;
        }
    }
    if (selected<0) {
        sub_0bedc00("Explore Skill failed to select a walk spawner\n");
        return false;
    }
    U32 id=group.Get(selected);
    auto sp=walkSpawner(id);
    if (!sp) return false;
    BehaviorMoveTo::Params params(0);
    s->current=id;
    if (auto pack=GetCinematicApFromSpawner(sp)) {
        params.m_hAp=Unk_ApHandle(pack);
        useCap=true;
    } else {
        auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
        auto loc=sub_0795d20(sp);
        params.m_pos=UnkQ_InvRotate(parent->m_rot.m,loc.m_pos.m-parent->m_pos.m);
        auto rotation=UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),loc.m_rot.m);
        params.field_b0=params.m_pos.m+UnkQ_Rotate(rotation,_mm_setr_ps(0,0,100,0));
        params.field_c0=true;
        useCap=false;
    }
    params.field_4c=0;
    params.field_94=0;
    params.field_44=params.field_48=-1.f;
    moveTo(n,params);
    return true;
}

// @func 0x002463b0 sym=_ZN11Unk_14971b8D2Ev
// @func 0x002463c0 sym=_ZN11Unk_14971b8D0Ev
Unk_14971b8::~Unk_14971b8() {}

// @func 0x002463d0
void Unk_14971b8::OnEnter()
{
    auto s=(ExploreSkill*)m_pOwner;
    auto n=GetNpc();
    start=ticks(n);
    lastLook=I32(0xc0000000);
    if (auto sp=sub_07a0730(g_1524a70.field_48,s->current)) {
        U32 message=readId(sp,0x16dac961);
        sub_0244850(s,n,message,readId(sp,0x8c3fede));
    }
}

// @func 0x00246490
void Unk_14971b8::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    sub_00c0d00(chr(n),"",0,"",0);
}

// @func 0x002464d0
bool Unk_14971b8::Eval()
{
    auto s=(ExploreSkill*)m_pOwner;
    auto n=GetNpc();
    if (auto sp=sub_07a0730(g_1524a70.field_48,s->current)) {
        auto v=value(sp,0x383200e0);
        float def=5.f;
        int delay=v?I32(sub_079ebe0(v,&def)*300.f):1500;
        if (ticks(n)-start<=delay) {
            s->updateLook(n,lastLook,600);
            return true;
        }
        U32 message=readId(sp,0x3a11f84b);
        sub_0244850(s,n,message,readId(sp,0x8c3fede));
    }
    transition(s,g_1587698);
    return true;
}

// @func 0x00246660 sym=_ZN11Unk_1497210D2Ev
// @func 0x00246670 sym=_ZN11Unk_1497210D0Ev
Unk_1497210::~Unk_1497210() {}

// @func 0x00246680
void Unk_1497210::OnEnter()
{
    auto n=GetNpc();
    auto cap=sub_00c8200(slot<const Unk_ActionPack*>(n,0x850));
    RECON_ASSERT(cap,"pCap","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/explore-skill.cpp","OnEnter",0x3f6);
    runner(n)->sub_010df00(n);
    BehaviorUseCap::Params params(cap,0);
    auto b=new BehaviorUseCap(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00246750
void Unk_1497210::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00246770
bool Unk_1497210::Eval()
{
    auto b=child(GetNpc());
    if (!b || finished(b)) transition(m_pOwner,g_1587698);
    return true;
}

// @func 0x002467c0 sym=_ZN11Unk_1497268D2Ev
// @func 0x002467d0 sym=_ZN11Unk_1497268D0Ev
Unk_1497268::~Unk_1497268() {}

// @func 0x002467e0
void Unk_1497268::OnEnter()
{
    auto s=(ExploreSkill*)m_pOwner;
    auto n=GetNpc();
    runner(n)->sub_010df00(n);
    auto b=(Behavior*)::operator new(0xd8);
    constructGive(b,&s->give);
    runner(n)->ChangeChildBehavior(n,b);
    s->give=ExploreGive();
}

// @func 0x00246870
void Unk_1497268::OnExit()
{
    // Q14: owner kept in a local; the original does not reload it after the call [V 0x24688a].
    auto s=m_pOwner;
    auto n=s->m_pOwner;
    runner(n)->DestroyChildBehavior(n);
    at<U8>(s,0x7f)|=2;
}

// @func 0x002468a0
bool Unk_1497268::Eval()
{
    auto b=child(GetNpc());
    if (!b || finished(b)) transition(m_pOwner,g_1587698);
    return true;
}

// @func 0x002468f0 sym=_GLOBAL__sub_I_explore_skill.cpp
U32 g_15875f0;
// The state descriptors are registered after the counter and visit table are reset.
static struct Unk_Init2468f0
{
    Unk_Init2468f0()
    {
        g_15875f0=0;
        memset(g_1587600,0,sizeof g_1587600);
    }
} s_init2468f0;
Unk_SkillStateDesc g_1587698(sub_0245360,"Explore",3);
Unk_SkillStateDesc g_15876b0(sub_02453b0,"Wait",3);
Unk_SkillStateDesc g_15876c8(sub_0245420,"UseCap",3);
Unk_SkillStateDesc g_1587680(sub_0245480,"Supply",3);
