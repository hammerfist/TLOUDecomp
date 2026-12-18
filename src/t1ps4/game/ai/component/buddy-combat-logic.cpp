// t1ps4/src/game/ai/component/buddy-combat-logic.cpp (TU 218).
// Reconstruction by pending2. Offsets from the constructor and update routines.
// Timers are process ticks (300/s); bit meanings and local names inferred.
#include "unk/buddy-combat-logic.h"
void sub_0017270(void*,U32,const U8*,const FactDictionary*,const ConversationHandle*,void*);
using namespace Unk_Ctrl;
#define BUDDY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/buddy-combat-logic.cpp"

void sub_01b3d00(void*,Character*);
void sub_01b49a0(void*,Character*);
void* sub_01b50e0(void*,Unk_Npc*);
bool sub_01b52a0(void*,Character*,bool);
bool TryNervousGesture(void*,Character*);
bool sub_01b7240(void*,Character*);
bool sub_01b77d0(void*,Character*);
bool sub_01b7c30(void*,Character*);
bool sub_01b7f60(void*,Character*);

static constexpr I32 kNeverBuddy=0xc0000000;
static constexpr I32 kNoDeadline=0x70000000;
I32 g_151a150=kNoDeadline;
Unk_ProcessHandle g_157dee0{};
static float buddyDistance(__m128 v) { return sqrtf(dot(v,v)); }
static auto buddyPos(void* p) -> __m128 { return at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m; }
static Process* buddyResolve(void* p,int offset) {
    auto h=at<Unk_ProcessHandle>(p,offset);
    auto* proc=h.m_pRec?h.m_pRec->m_pProcess:nullptr;
    return h.m_id && proc && proc->field_8c==h.m_id?proc:nullptr;
}
static void* playerSnapshot() { return (void*)sub_04aac60(0); }
static BoundFrame playerFrame(void* snapshot) {
    BoundFrame ref;
    if (snapshot) ref=at<BoundFrame>(snapshot,0x60);
    return ref;
}

// @func 0x001b2df0
void sub_01b2df0()
{
    // Q14: Reset the deadline before clearing the process handle fields.
    g_151a150=kNoDeadline;
    g_157dee0.m_pRec=nullptr;
    g_157dee0.m_id=0;
}

// @func 0x001b2e20
void sub_01b2e20()
{
    // Q14: Reset the deadline before clearing the process handle fields.
    g_151a150=kNoDeadline;
    g_157dee0.m_pRec=nullptr;
    g_157dee0.m_id=0;
}

// @func 0x001b2e50
void sub_01b2e50()
{
    if (g_151a150==kNoDeadline) return;
    auto* player=playerSnapshot();
    auto frame=playerFrame(player);
    if (!player || at<I32>(g_156a480,0x58)>g_151a150) { sub_01b2df0(); return; }
    auto* p=buddyResolve(&g_157dee0,0);
    if (!p) return;
    _mm_lfence();
    at<U8>(p,0x46)=1;
    _mm_sfence();
    if (buddyDistance(frame.GetLocatorWs().m_pos.m-buddyPos(p))<3) { sub_01b2df0(); return; }
    Unk_Vec4 scale=_mm_set1_ps(1);
    slot<void>(p,0x298,&scale,1);
}

// @func 0x001b3040
void sub_01b3040(Process* p)
{
    auto* player=playerSnapshot();
    auto frame=playerFrame(player);
    if (!player || !p || buddyDistance(frame.GetLocatorWs().m_pos.m-buddyPos(p))<3) return;
    g_151a150=at<I32>(g_156a480,0x58)+900;
    at<Unk_ProcessHandleRec*>(&g_157dee0,0)=p->m_pHandle;
    at<U32>(&g_157dee0,8)=p->field_8c;
}

// @func 0x001b3180
Unk_BuddyCombatLogic::Unk_BuddyCombatLogic()
{
    at<U32>(this,0)=(at<U32>(this,0)&0xfff04000)|0x20a;
    for (U32 i=4;i<=0x70;i+=4) at<I32>(this,i)=i==0x6c?0:kNeverBuddy;
    at<void*>(this,0x78)=at<void*>(this,0x88)=nullptr;
    at<U32>(this,0x80)=at<U32>(this,0x90)=0;
    memset(m_data+0x98,0,0x18);
    at<Unk_Vec4>(this,0xb0)=_mm_set_ss(1);
    for (U32 i=0xc0;i<=0xf0;i+=4) at<I32>(this,i)=kNeverBuddy;
    memset(m_data+0xf4,0,0x24);
    at<I32>(this,0x108)=-1;
}

// @func 0x001b3c00
bool sub_01b3c00(void* logic,Character*) { return at<U32>(logic,0)&0x40000; }

// @func 0x001b3c10
bool sub_01b3c10(void* logic,Character* p)
{
    if (!sub_01b3c00(logic,p)) return false;
    auto* other=sub_07be670(slot<Process*>(p,0xb90));
    if (!other) return false;
    if (sub_0238990(at<void*>(p,0xf90))) return true;
    auto* action=slot<Process*>(other,0x7f8);
    if (action && (sub_05d51e0(action)==other || (sub_05d4110(action)[0x1b]&0x40))) return false;
    auto* npc=sub_0095be0((Process*)other);
    // Q14: Share the final result between the absent NPC and failed NPC test.
    bool result = false;
    if (!npc || !sub_009cde0(npc)) result = true;
    return result;
}

// @func 0x001b4e20
void sub_01b4e20(void* logic,Character* p)
{
    bool was=sub_01b3c00(logic,p);
    auto* settings=sub_01b50e0(logic,(Unk_Npc*)p);
    bool active=sub_01b52a0(logic,p,false);
    auto& flags=at<U32>(logic,0);
    // Q14: Order the bit operations to match register allocation.
    flags = (U32(active) << 18) | (flags & ~0x40000u);
    if (!active) {
        if (was) at<I32>(logic,0x64)=now(p)+(settings?(I32)(at<float>(settings,4)*300):1500);
        at<I32>(logic,0x5c)=at<I32>(logic,0x60)=kNeverBuddy;
        return;
    }
    if (!was) at<I32>(logic,0x5c)=now(p);
    if (at<I32>(p,0x5b0)>at<I32>(logic,0x5c) && at<I32>(logic,0x60)==kNeverBuddy)
        at<I32>(logic,0x60)=now(p)+(settings?(I32)(at<float>(settings,0)*300):1500);
}

// @func 0x001b4f10
void sub_01b4f10(void* logic,Character* p)
{
    if (slot<void*>(p,0x2d0)) TryNervousGesture(logic,p);
}

// @func 0x001b3cb0
void sub_01b3cb0(Unk_BuddyCombatLogic* logic,Character* p)
{
    sub_01b3d00(logic,p);
    sub_01b49a0(logic,p);
    sub_01b4e20(logic,p);
    sub_01b4f10(logic,p);
}

// @func 0x001b58b0
bool sub_01b58b0(void* logic,Character* p)
{
    auto tick=now(p),end=at<I32>(logic,0x60);
    if (end!=kNeverBuddy && tick>end) return false;
    if (tick<at<I32>(logic,0x64)) return false;
    auto* action=at<void*>(p,0xf60);
    if (end==kNeverBuddy || !action) return true;
    float seconds=slot<float>(action,0x30);
    return seconds<0 || now(p)+(I32)(seconds*300)<=at<I32>(logic,0x60);
}

// @func 0x001b5940
float sub_01b5940(void* logic,Character* p) { return (now(p)-at<I32>(logic,0x58))/300.f; }

// @func 0x001b6540
void sub_01b6540(void* logic,Character* p) { at<I32>(logic,0xf0)=now(p); }

// @func 0x001b6560
void sub_01b6560(void* logic,Character* p)
{
    at<I32>(logic,0xec)=now(p);
    if (g_15198f8.active) {
        sub_0072af0(&g_15198f8);
        sub_04f4bd0(g_15eed78,1,0x41169f7c,0);
    }
}

// @func 0x001b65b0
void sub_01b65b0(void* logic,Character* p)
{
    at<I32>(logic,0xe8)=now(p);
    if (g_15198f8.active) {
        sub_0072b90(&g_15198f8);
        sub_04f4bd0(g_15eed78,1,0xd13ae61,0);
    }
    if (at<float>(&g_15198f8,0x48)<=0 || at<float>(&g_15198f8,0x4c)<=0) {
        sub_0072cd0(&g_15198f8);
        sub_0072d00(&g_15198f8);
        sub_04f4bd0(g_15eed78,1,0x2e42d4fc,0);
    }
}

// @func 0x001b6650
bool sub_01b6650(void*,Character*) { return true; }

// @func 0x001b6660
bool sub_01b6660(void*,Character*) { return true; }

// @func 0x001b6c30
void sub_01b6c30(void* logic,Character* p,void*,U32 kind)
{
    if ((kind>=1 && kind<=3) || kind==5) {
        at<I32>(logic,0x3c)=now(p);
        at<I32>(logic,0x58)=now(p);
    } else if (kind==4) at<I32>(logic,0x40)=now(p);
}

// @func 0x001b6c70
void sub_01b6c70(void* logic,Character* p,Process* other)
{
    auto* chr=(void*)sub_0139a40(other);
    auto* object=(void*)sub_07dc010(other);
    U32 id=object && sub_0bee150(slot<U32>(object,0x260))==0x47332a86?0xb5e64352:0x3b8710d6;
    U32 type=0;
    if (chr) switch (at<U32>(chr,0x1038)) {
        case 0xb51645f0:type=0x8d6b2ab1;break;
        case 0x79d0c21:type=0x88c8cd09;break;
        case 0x2a6f3b7d:type=0xa53afa55;break;
        case 0x507aebad:type=0xdf2f2a85;break;
    }
    at<I32>(logic,0x38)=now(p);
    at<U32>(logic,0xf4)=id;
    at<U32>(logic,0xf8)=type;
    at<U32>(logic,0)=(at<U32>(logic,0)&0xfffdf7ff)|(chr?0x20000:0);
}

// @func 0x001b6d60
void sub_01b6d60(void* logic,Character* p,Process* other)
{
    if (sub_0649970()==3) return;
    at<I32>(logic,0x44)=now(p);
    bool match=Unk_TypeRecordIsA(at<void*>(other,0x38),&g_15790d0);
    // Q14: Form the type-match bit before combining it with the preserved flags.
    at<U32>(logic,0)=(match<<16)|(at<U32>(logic,0)&0xfffefbff);
}

// @func 0x001b6dd0
void sub_01b6dd0(void* logic,Process* p)
{
    if ((U32)sub_0649970()<=1) at<I32>(logic,0xcc)=now(p);
}

// @func 0x001b6e00
bool sub_01b6e00(void*,Character* p) { return (U32)sub_0649970()>1 || sub_0106c50(p,1); }

// @func 0x001b7210
bool sub_01b7210(void*,Character* p)
{
    auto* state=(void*)sub_07e3dd0((NdGameObject*)p);
    return slot<U32>(state,0x90)-12<3;
}

// @func 0x001b7180
void sub_01b7180(void* logic,Character* p)
{
    if (!(at<U8>(logic,0)&8) || sub_01b7210(logic,p)) return;
    auto* snap=playerSnapshot();
    if (!snap || (at<U8>(snap,0x129)&2)) return;
    if (sub_01b7240(logic,p) || sub_01b77d0(logic,p) || sub_01b7c30(logic,p)) return;
    sub_01b7f60(logic,p);
}

// @func 0x001b8870
bool sub_01b8870(void* logic,Character* p)
{
    if (sub_01b7210(logic,p) || sub_0869260((Unk_NavCharacter*)p)) return false;
    auto handle=slot<Unk_ProcessHandle>(p,0x830);
    if (buddyResolve(&handle,0)) return false;
    auto* snap=playerSnapshot();
    return snap && !(at<U8>(snap,0x129)&2) && !buddyResolve(snap,0x168);
}

bool sub_01b6e30(void*,Process*);
static Unk_ProcessHandle buddyHandle(Process* p) {
    return p?Unk_ProcessHandle{p->m_pHandle,p->field_8c}:Unk_ProcessHandle{};
}
static auto knowledge(void* p) -> void* { return at<void*>(p,0xf40); }
static auto threats(void* p) -> AiThreatGroup* { return sub_021de90(knowledge(p)); }

// @func 0x001b4f50
void sub_01b4f50(void*,Character* p,Process* target)
{
    auto t=now(p);
    auto* k=knowledge(p);
    Unk_AiInferredStimulus event;
    at<Unk_ProcessHandle>(&event,0x70)=sub_04aac00(0);
    event.field_58=event.field_24=event.field_54=t;
    at<U8>(&event,0x60)&=~1;
    event.field_10=buddyHandle(target);
    if (target) {
        event.field_20=sub_01061e0((NdGameObject*)target);
        event.field_30=buddyPos(target);
    }
    sub_021aeb0(k,&event);
}

// @func 0x001b5020
bool sub_01b5020(void* logic,Character* p,Process* target)
{
    if ((void*)p==target) return false;
    auto leader=sub_04aac00(0), h=buddyHandle(target);
    if (h.m_pRec==leader.m_pRec && h.m_id==leader.m_id) return true;
    if (sub_01b6e30(logic,target)) return true;
    auto* e=sub_021cab0(knowledge(p),buddyHandle(target));
    return e && sub_020c9f0(e,e->field_78).m_value<150;
}

// @func 0x001b50e0
void* sub_01b50e0(void* s,Unk_Npc* p)
{
    RECON_ASSERT(at<void*>(p,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",36);
    U32 id=at<U32>(at<void*>(p,0x1040),0x28);
    if (!id) id=0x357bd6d2;
    auto& cached=at<Unk_ScriptPointer>(s,0x100);
    if (at<U32>(s,0xfc)!=id) {
        at<U32>(s,0xfc)=id;
        Unk_ScriptPointer ref{nullptr,-1,id,nullptr};
        sub_002e8f0(&ref);
        cached=ref;
        if (!Unk_ScriptPointerGet(&cached)) {
            auto* module=sub_0bbb760(at<U32>((void*)sub_01b0e70(&g_151a138),8));
            ref={nullptr,at<I32>(module,0x58),id,module};
            sub_002e8f0(&ref);
            cached=ref;
        }
    }
    return Unk_ScriptPointerGet(&cached);
}

// @func 0x001b52a0
bool sub_01b52a0(void* s,Character* p,bool checkTime)
{
    if (!slot<bool>(p,0x740) || sub_0238970(at<void*>(p,0xf90))) return false;
    if (sub_0197c20(at<void*>(at<void*>(at<void*>(p,0x610),8),8))==7) return false;
    auto* target=sub_07be670(slot<Process*>(p,0xb90));
    if (!target) return false;
    if (sub_0238990(at<void*>(p,0xf90))) return true;
    auto* snap=playerSnapshot();
    if (!snap || at<I32>(s,0x24)!=kNeverBuddy) return false;
    auto* group=threats(p);
    if (!group->sub_01ffbd0()) return false;
    if (sub_0200e90(group,false)) {
        auto pos=buddyPos(p);
        return buddyDistance(pos-buddyPos(target))<=20;
    }
    if (sub_0649970()!=3 || (checkTime && !sub_01b58b0(s,p))) return false;
    if (now(p)-at<I32>(snap,0x12c)<300) return true;
    if (now(p)-at<I32>(s,0x34)<1500) return false;
    if (sub_02389b0(at<void*>(p,0xf90))) return true;
    bool follow=false;
    if ((at<U8>(p,0xcd8)&0x80) && (at<U8>(p,0x2bb0)&0x14)==0x14) {
        Unk_FollowSettings f{};
        f.field_24=3;
        if (sub_00de9f0(p,&f)) {
            Unk_FollowEval out;
            EvaluateFollowPosition(p,&f,(U8*)p+0x2bb0,&out);
            follow=out.m_result==6;
        }
    }
    return group->sub_0200bc0((Process*)p,follow);
}

// @func 0x001b5780
bool sub_01b5780(void* s,Character* p)
{
    auto* cfg=sub_01b50e0(s,(Unk_Npc*)p);
    if ((cfg && at<U8>(cfg,0x11)) || sub_0870fc0((Process*)p) || sub_0118050(p)
        || slot<void*>(p,0x850) || !threats(p)->sub_01ffbd0()) return false;
    if (auto* a=at<void*>(p,0xf60)) {
        float duration=slot<float>(a,0x30);
        if (slot<bool>(a,0x38) && slot<bool>(a,0x90) && duration>0.5f) return true;
    }
    if (!(at<U8>(s,2)&4) || !slot<bool>(p,0x740)) return true;
    auto* e=sub_009c740(p);
    Unk_AiFrame age; age.m_value=600;
    return !e || !sub_020d0c0(e,-1,age);
}

// @func 0x001b5620
bool TryNervousGesture(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    if (!snap) return false;
    auto* gesture=slot<void*>(p,0x2d0);
    RECON_ASSERT(gesture,"pGestureController",BUDDY_FILE,"TryNervousGesture",916);
    int id=slot<int>(gesture,0x78,0x6c238f16);
    if (!sub_01b5780(s,p)) {
        if (id!=-1) slot<void>(gesture,0x48,id,0);
        return false;
    }
    if (id==-1) {
        auto pos=at<Unk_Vec4>(snap,0x130);
        alignas(16) U8 params[64]{};
        at<I32>(params,0x18)=3;
        for (int i=0x20;i<=0x30;i+=4) at<float>(params,i)=-1;
        at<float>(params,0x24)=sub_0104b10();
        slot<void>(gesture,0x38,0x6c238f16,&pos,params);
    }
    return true;
}

static void* playerView(Process* p) {
    auto* snapshot=at<ProcessSnapshot*>(p,0x80);
    if (!snapshot || !sub_0a73a90(snapshot)) return nullptr;
    auto bit=at<U32>(sub_04d6c80(),0x14);
    auto* info=at<void*>(snapshot,8);
    return at<U64>(info,0x20+8*(bit>>6))&(1ull<<(bit&63))?snapshot:nullptr;
}

// @func 0x001b7050
bool sub_01b7050(void*,Unk_ProcessHandle h,Process* target)
{
    auto* p=buddyResolve(&h,0);
    if (!target || !p) return false;
    if (auto* object=sub_07e27b0((NdGameObject*)target)) {
        auto* snapshot=playerView(p);
        auto* record=sub_04b4140(g_1512a18+at<int>(snapshot,0x1a0)*0x43a0,object,false);
        if (record && (record[0x8c]&2) && *(const int*)(record+0x38)==1) return true;
    }
    auto* n=sub_0095be0(target);
    if (!n || !knowledge(n)) return false;
    auto* entity=sub_021cab0(knowledge(n),h);
    Unk_AiFrame age; age.m_value=300;
    return entity && sub_020d0c0(entity,-1,age);
}

// @func 0x001b6e30
bool sub_01b6e30(void* s,Process* target)
{
    if (!target) return false;
    auto h=sub_04aac30(0);
    auto* p=buddyResolve(&h,0);
    if (!p || !playerView(p)) return false;
    auto camera=sub_074a020(0);
    Unk_Vec4 forward=axisZ(camera.m_rot.m);
    if (at<float>(s,0x9c)>0.707f || sub_0bc8af0(0)) return false;
    Unk_Vec4 delta=slot<Unk_Vec4>(target,0x258,0x3664cf97).m-camera.m_pos.m;
    static const Unk_Vec4 cutoff=_mm_set1_ps(cosf(0.698132f));
    return sub_06e0150(delta,forward,cutoff) && sub_01b7050(s,h,target);
}

// @func 0x001b5ec0
bool sub_01b5ec0(void* s,Unk_Npc* n)
{
    auto state=sub_08671d0((Unk_NavCharacter*)n);
    if (state==2) return false;
    auto* group=threats(n);
    if (!group->sub_01ffbd0()) return false;
    auto* ctrl=slot<void*>(at<void*>(n,0x610),0x38);
    if (slot<float>(ctrl,0x1e0)>5 && state==1) return false;
    auto* snap=playerSnapshot();
    auto frame=playerFrame(snap);
    if (!snap) return false;
    auto speed=at<Unk_Vec4>(snap,0xf0).m;
    if (!(at<U8>(snap,0x129)&1) && dot(speed,speed)<=9 &&
        sub_00ba700((Character*)n,frame.GetLocatorWs().m_pos)) return false;
    return !sub_0200e90(group,true) && !(at<U8>(s,2)&4);
}

struct BuddyLine {
    FactEntry entries[16];
    FactDictionary dict{entries,16,0};
    void set(U32 key,U32 val,U32 type=3) {
        Unk_BoxedValue box{};
        box.m_value=val;
        box.m_type=type;
        FactEntry entry(key,box);
        sub_0007480(&dict,&entry);
    }
    BuddyLine(Character* p,void* player) {
        set(0xb01c028e,at<U32>(p,0xa8));
        if (player) set(0x794b37d3,at<U32>(player,0x20));
    }
    void send(U32 id) {
        sub_0016fc0(g_1565d90,id,&dict,&g_16207d0,nullptr);
    }
};
static void buddyText(Character* p,const char* text) {
    Unk_AiFrame time; time.m_value=600;
    Unk_Vec4 color=_mm_set1_ps(1);
    sub_0037890(p,text,&time,&color);
}
static void buddyLook(Character* p,int duration,int priority) {
    auto* ctrl=at<void*>(p,0xf78);
    if (ctrl) if (auto* look=at<Unk_BuddyLookAim*>(ctrl,8)) {
        Unk_AiFrame time; time.m_value=duration;
        look->sub_01d3510(p,time,priority);
    }
}
static void occasionalLine(Character* p,I32& stamp,U32 id) {
    if ((U32)sub_0649970()<2) {
        if (now(p)-stamp<=18000) return;
        auto* snap=playerSnapshot();
        if (!snap) return;
        BuddyLine(p,snap).send(id);
    }
    stamp=now(p);
}

// @func 0x001b6020
void sub_01b6020(void* s,Character* p) { occasionalLine(p,at<I32>(s,0xe0),0x261c2d1b); }

// @func 0x001b62b0
void sub_01b62b0(void* s,Character* p) { occasionalLine(p,at<I32>(s,0xe4),0x59473d3); }

static void saved(void* s,Character* p,I32& stamp,U32 id,const char* text) {
    auto prev=stamp;
    stamp=now(p);
    auto* snap=playerSnapshot();
    if (!snap || (prev!=kNeverBuddy && stamp-prev<=9000)) return;
    BuddyLine(p,snap).send(id);
    buddyText(p,text);
    buddyLook(p,300,2);
    at<I32>(s,0x10)=now(p);
}

// @func 0x001b6670
void sub_01b6670(void* s,Character* p) { saved(s,p,at<I32>(s,0x48),0x49b02088,"buddy-saved-player"); }

// @func 0x001b6950
void sub_01b6950(void* s,Character* p) { saved(s,p,at<I32>(s,0x4c),0x7c54e671,"buddy-saved-by-player"); }

struct BuddyTimes {
    void* s;
    I32 tick;
    bool valid(I32 off) const { return at<I32>(s,off)!=kNeverBuddy; }
    I32 age(I32 off) const { return tick-at<I32>(s,off); }
};

// @func 0x001b7240
bool sub_01b7240(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!t.valid(0xd4) || t.valid(0xd8) || t.age(0xd4)<3000 || t.age(0x30)<4500 || t.age(8)<18000) return false;
    auto* snap=playerSnapshot();
    if (!snap) return false;
    bool corpse=now(p)-at<I32>(s,0xcc)<300;
    BuddyLine(p,snap).send(corpse?0xb7682a88:0xf2aa2daa);
    buddyText(p,corpse?"buddy-comment-stupid-corpse":"buddy-comment-stupid-gunfire");
    at<I32>(s,4)=at<I32>(s,8)=now(p);
    at<I32>(s,0xcc)=at<I32>(s,0xd4)=kNeverBuddy;
    buddyLook(p,600,2);
    return true;
}

// @func 0x001b77d0
bool sub_01b77d0(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!t.valid(0x30) || t.valid(0xd8) || t.valid(0xd0) || t.age(0xdc)<9000
        || t.age(0x30)<9000 || t.age(4)<4500 || t.age(12)<36000 || t.age(0xc4)<1500) return false;
    auto* snap=playerSnapshot();
    auto frame=playerFrame(snap);
    if (!snap || at<U32>(snap,0x24)==0xb713a9fd || at<U32>(snap,0x24)==0x2fd87916 ||
        now(p)-at<I32>(s,0xc0)<3000 || at<float>(s,0x98)>0.5f) return false;
    auto pos=frame.GetLocatorWs().m_pos.m;
    if (buddyDistance(pos-buddyPos(p))>4 || !sub_01b6e30(s,(Process*)p)) return false;
    BuddyLine(p,snap).send(0x1513c1c2);
    buddyLook(p,900,2);
    at<I32>(s,12)=now(p);
    return true;
}

// @func 0x001b7c30
bool sub_01b7c30(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!t.valid(0x30) || (at<U32>(s,0)&0x8000) || t.valid(0xd8) || t.valid(0xd0) ||
        t.age(0xdc)<36000 || t.age(0x30)<9000 || t.age(4)<4500) return false;
    auto* snap=playerSnapshot();
    if (!snap || at<U32>(snap,0x24)==0xb713a9fd || at<float>(s,0x98)>0.5f ||
        now(p)-at<I32>(s,0xc0)<36000) return false;
    BuddyLine(p,snap).send(0x69552523);
    buddyLook(p,900,2);
    at<U32>(s,0)|=0x8000;
    return true;
}

// @func 0x001b7f60
bool sub_01b7f60(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!t.valid(0x30) || t.age(0x30)<36000 || t.age(4)<90000) return false;
    auto* snap=playerSnapshot();
    if (!snap) return false;
    BuddyLine(p,snap).send(0xbd2e5b8b);
    at<I32>(s,4)=now(p);
    return true;
}

// @func 0x001b8350
void TryNotifyRunAway(void* s,Character* p)
{
    auto h=sub_04aac00(0);
    if (!buddyResolve(&h,0) || sub_0649970()!=3) return;
    BuddyTimes t{s,now(p)};
    if (t.valid(0x24) || t.age(0x18)<6000 || !t.valid(0x68) || t.age(0x68)<600) return;
    BoundFrame frame;
    bool valid=sub_04aad00(0,&frame);
    RECON_ASSERT(valid,"bPlayerLocValid",BUDDY_FILE,"TryNotifyRunAway",0xae8);
    auto pos=frame.GetLocatorWs().m_pos.m;
    if (buddyDistance(pos-buddyPos(p))>16) return;
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto* player=(Character*)Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    RECON_ASSERT(player,"pPlayer",BUDDY_FILE,"TryNotifyRunAway",0xaf0);
    if (!(at<U8>(player,0x1401)&2)) return;
    auto state=sub_09cd8b0(sub_09fad80(anim(player)));
    auto* action=at<void*>(player,0x2640);
    if (!action || !slot<bool>(action,0x40,at<void*>(player,0x2530)) ||
        (state!=0x505945f9 && state!=0x25a767cf)) return;
    BuddyLine line(player,nullptr);
    line.set(0x794b37d3,at<U32>(p,0xa8));
    sub_0017270(g_1565d90,0xb8c42ef9,(const U8*)player,&line.dict,&g_16207d0,nullptr);
    buddyText(player,"player-sprint-escaping");
    at<I32>(s,0x18)=now(p);
}

static bool finishLine(void* s,Character* p,const char* text,U32 flags=0) {
    buddyText(p,text);
    at<I32>(s,0x10)=now(p);
    at<U32>(s,0)|=flags;
    return true;
}
static Unk_AiFrame ticks(int n) { Unk_AiFrame t; t.m_value=n; return t; }
static Unk_BuddyLookAim* buddyAim(Character* p) {
    auto* a=at<void*>(p,0xf78);
    return a?at<Unk_BuddyLookAim*>(a,8):nullptr;
}
static void* npcView(void* addr,int offset) {
    auto* proc=buddyResolve(addr,offset);
    if (!proc) return nullptr;
    auto* snapshot=at<ProcessSnapshot*>(proc,0x80);
    if (!snapshot || !sub_0a73a90(snapshot)) return nullptr;
    auto bit=at<U32>((void*)sub_00c6a30(),0x14);
    return at<U64>(at<void*>(snapshot,8),0x20+8*(bit>>6))&(1ull<<(bit&63))?snapshot:nullptr;
}
static bool askBuddy(Character* p,U32 id) {
    Unk_BoxedValue result{},args[4]{};
    auto h=buddyHandle((Process*)p);
    sub_0a71ca0(&result,nullptr,0,id,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
    return result.m_type && (U8)result.m_value;
}
static U32 buddyArchetype(U32 type) {
    switch (type) {
        case 0xb51645f0:return 0x8d6b2ab1;
        case 0x79d0c21:return 0x88c8cd09;
        case 0x2a6f3b7d:return 0xa53afa55;
        case 0x507aebad:return 0xdf2f2a85;
        default:return 0;
    }
}

// @func 0x001b8920
bool sub_01b8920(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    BuddyTimes t{s,now(p)};
    if (!snap || (at<U32>(s,0)&0x400) || !t.valid(0x44) || t.age(0x44)>900) return false;
    BuddyLine line(p,snap);
    line.set(0x4702672,at<U8>(s,2)&1,1);
    line.send(0xd7a8ea08);
    return finishLine(s,p,"buddy-callout-spotted-me",0x400);
}

// @func 0x001b8c20
bool sub_01b8c20(void* s,Character* p)
{
    auto player=sub_04aac00(0);
    auto* snap=playerSnapshot();
    auto frame=playerFrame(snap);
    if (!snap || now(p)-at<I32>(s,0x14)<900 || !(at<U8>(s,0)&2) ||
        at<float>(s,0x98)>3 || at<I32>(s,0x24)!=kNeverBuddy) return false;
    auto* group=threats(p);
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || at<U32>(e,0x48)-3>1) continue;
        auto* view=npcView(e,0x38);
        if (!view) continue;
        auto pos=at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m;
        if (buddyDistance(pos-frame.GetLocatorWs().m_pos.m)>7 ||
            sub_020c9f0(e,sub_020ca10(e,-1)).m_value<2100) continue;
        auto h=at<Unk_ProcessHandle>(view,0x170);
        if (h.m_pRec!=player.m_pRec || h.m_id!=player.m_id) continue;
        bool special=at<U8>(view,0x7cf);
        if (special) {
            if (askBuddy(p,0x4a884ea9)) return true;
            Unk_ScopedProcessWriteLock lock("",0,"");
            auto target=at<Unk_ProcessHandle>(e,0x38);
            if (!askBuddy(sub_0095ba0(Unk_ProcessFromHandle(target.m_pRec,target.m_id)),0xe03a32)) continue;
        } else if (at<U32>(view,0x7d4)!=24) continue;
        view=npcView(e,0x38);
        if (!view) return false;
        sub_020c350(e);
        BuddyLine line(p,snap);
        line.set(0x9bc07793,at<U32>(view,0x20));
        line.set(0x4702672,special,1);
        line.set(0x2396642,buddyArchetype(at<U32>(view,0x6e0)));
        line.set(0xfc5ee1f2,1,1);
        line.send(0xc4725dc);
        if (auto* a=buddyAim(p)) a->sub_01d3480(p,e,ticks(300),2);
        finishLine(s,p,"buddy-callout-enemy (URGENT)");
        at<I32>(s,0x14)=now(p);
        return true;
    }
    return false;
}

// @func 0x001baa00
bool sub_01baa00(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!(at<U16>(p,0xcd8)&0x200) || (at<U32>(s,0)&0x800) || !t.valid(0x38) || t.age(0x38)>600) return false;
    BuddyLine line(p,nullptr);
    line.set(0x4702672,(at<U32>(s,0)>>17)&1,1);
    line.set(0x2396642,at<U32>(s,0xf8));
    line.set(0xc204eb24,at<U32>(s,0xf4));
    line.send(0xb842cb02);
    return finishLine(s,p,"buddy-remark-killed-enemy",0x800);
}

// @func 0x001bad30
bool sub_01bad30(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!t.valid(0x2c) || !t.valid(0xd8) || t.age(0xd8)<2250) return false;
    auto* snap=playerSnapshot();
    if (!snap) return false;
    BuddyLine line(p,snap);
    line.set(0xec7b17e5,t.valid(0x24),1);
    line.send(0x58e2090e);
    return finishLine(s,p,"buddy-remark-combat-inventory",0x1000);
}
static Process* entityObject(Unk_AiEntity* e) {
    auto h=at<Unk_ProcessHandle>(e,0x38);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}

// @func 0x001bb030
bool sub_01bb030(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    if (!snap || (at<U32>(s,0)&0x2000) || (U32)sub_0649970()<2) return false;
    BuddyTimes t{s,now(p)};
    auto stamp=t.valid(0x30)?0x30:0x24;
    if (!t.valid(stamp) || t.age(stamp)<3000) return false;
    AiThreatGroup group;
    auto time=ticks(0);
    sub_021e610(knowledge(p),&group,1,&time,7);
    Unk_AiEntity* nearest=nullptr;
    float best=7;
    for (int i=0;i<group.sub_01ffbd0();++i) {
        auto* entity=group.GetThreat(i);
        if (auto* target=entityObject(entity)) {
            auto pos=sub_07dcbe0((NdGameObject*)target);
            float distance=buddyDistance(buddyPos(p)-pos.m);
            if (distance<best) { best=distance; nearest=entity; }
        }
    }
    if (!nearest) return false;
    auto* body=sub_0044f60(entityObject(nearest));
    bool flag=false,first=false,second=false;
    if (body) {
        flag=at<U8>(body,0x6f0);
        if (slot<void*>(body,0x788)) first=slot<Dismemberment*>(body,0x788)->sub_01ad040();
        if (slot<void*>(body,0x788)) second=slot<Dismemberment*>(body,0x788)->sub_01ad880();
    }
    BuddyLine line(p,snap);
    line.set(0xec7b17e5,t.valid(0x24),1);
    line.set(0x4702672,body && at<U8>(body,0x178)==sub_0062a70(),1);
    line.set(0x5ee7ee81,flag,1);
    line.set(0x99a4405a,first,1);
    line.set(0xdcdca712,second,1);
    line.send(0xf104a350);
    if (auto* a=buddyAim(p)) a->sub_01d34e0(p,at<Unk_ProcessHandle>(nearest,0x38),ticks(900),2);
    buddyText(p,"buddy-remark-body-combat");
    at<U32>(s,0)|=0x2000;
    return true;
}

// @func 0x001bb7f0
bool sub_01bb7f0(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    BuddyTimes t{s,now(p)};
    if (!snap || !t.valid(0x70) || t.age(0x70)>600 || t.age(0x1c)<6000) return false;
    auto* view=npcView(s,0x78);
    if (!view || (at<U8>(view,0x655)&8)) return false;
    auto frame=playerFrame(snap);
    auto pos=buddyPos(p);
    if (buddyDistance(pos-frame.GetLocatorWs().m_pos.m)>10) return false;
    BuddyLine line(p,snap);
    line.set(0x4702672,at<U8>(view,0x7cf),1);
    line.send(0x6c5f69c2);
    if (auto* a=buddyAim(p)) a->sub_01d34e0(p,at<Unk_ProcessHandle>(s,0x78),ticks(300),2);
    buddyText(p,"buddy-remark-close-call");
    at<I32>(s,0x1c)=at<I32>(s,0x10)=now(p);
    at<I32>(s,0x70)=kNeverBuddy;
    at<Unk_ProcessHandle>(s,0x78)={};
    return true;
}

// @func 0x001bbcf0
bool sub_01bbcf0(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    if (!snap || (at<U32>(s,0)&0x180)) return false;
    int level=sub_0649970();
    BuddyTimes t{s,now(p)};
    if ((level!=2 && level!=4) || !t.valid(0x2c) || (U32)(t.age(0x2c)-300)>1200) return false;
    auto* group=threats(p);
    if (!group->sub_01ffbd0()) return false;
    bool any=false,recent=false;
    for (int i=0;i<group->sub_01ffbd0();++i) if (auto* e=group->GetThreat(i)) {
        if (at<U32>(e,0x48)==4) any=true;
        if (sub_020d0c0(e,-1,ticks(150))) recent=true;
    }
    BuddyLine line(p,snap);
    line.set(0xa2509817,group->sub_01ffbd0());
    line.set(0x4702672,any,1);
    line.set(0xeb2d504f,recent,1);
    line.send(0x71e9ae3d);
    return finishLine(s,p,"buddy-callout-danger",0x180);
}

static void recentBuddyEvents(BuddyLine& line,BuddyTimes t,int period) {
    line.set(0xa0921bd8,t.age(0x38)<period || t.age(0x3c)<period/2,1);
    line.set(0x398ac707,t.age(0x40)<period,1);
    line.set(0xa15f2ab8,t.age(0x48)<period,1);
    line.set(0xe17182ea,t.age(0x4c)<18000,1);
    line.set(0x1f91dcc0,t.age(0x44)<period,1);
}

// @func 0x001bc170
bool sub_01bc170(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    auto frame=playerFrame(snap);
    BuddyTimes t{s,now(p)};
    if (!snap || (at<U8>(s,0)&0x80) || !t.valid(0x24) || t.age(0x24)<1500 || sub_0649970()==2) return false;
    auto pos=buddyPos(p);
    if (buddyDistance(pos-frame.GetLocatorWs().m_pos.m)>5) return false;
    auto* group=threats(p);
    bool special=false;
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || at<U32>(e,0x48)-3>1) continue;
        auto* view=npcView(e,0x38);
        if (!view) continue;
        auto v=at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m;
        if (at<U32>(e,0x48)==4) special=true;
        if (buddyDistance(v-buddyPos(p))<6) return false;
    }
    t.tick=now(p);
    BuddyLine line(p,snap);
    recentBuddyEvents(line,t,18000);
    line.set(0x4702672,special,1);
    line.send(0xf872aa88);
    return finishLine(s,p,"buddy-callout-stealth",0x80);
}

// @func 0x001bc8e0
bool sub_01bc8e0(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    BuddyTimes t{s,now(p)};
    if (!snap || (at<U32>(s,0)&0x200) || !t.valid(0x30) || (U32)(t.age(0x30)-900)>2100) return false;
    if (!(at<U8>(s,0)&4)) {
        at<U32>(s,0)|=0x200;
        return false;
    }
    BuddyLine line(p,snap);
    line.set(0x8643717d,fabsf((at<I32>(s,0x30)-at<I32>(s,0x38))/300.f)<2,1);
    recentBuddyEvents(line,t,36000);
    line.send(0x9e0018a4);
    return finishLine(s,p,"buddy-remark-end-combat",0x200);
}

// @func 0x001bcdb0
bool sub_01bcdb0(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (!(at<U16>(p,0xcd8)&0x200) || t.age(0x20)<4500 || !t.valid(0x34) ||
        t.age(0x34)<3000 || t.valid(0x24)) return false;
    auto* snap=playerSnapshot();
    if (!snap) return false;
    auto* group=threats(p);
    if (!group->sub_01ffbd0()) return false;
    bool any=false,special=false;
    for (int i=0;i<group->sub_01ffbd0();++i) if (auto* e=group->GetThreat(i)) {
        if (at<U32>(e,0x48)==4) any=true;
        auto* target=sub_0139a00(entityObject(e));
        if (target && at<U32>(target,0x1038)==0x507aebad) special=true;
    }
    BuddyLine line(p,snap);
    line.set(0x4702672,any,1);
    line.set(0x4b301af2,special,1);
    line.set(0xa2509817,group->sub_01ffbd0());
    line.set(0x8f7974d2,now(p)-at<I32>(p,0x5b0)<1500,1);
    line.set(0xc204eb24,at<U32>(s,0xf4));
    line.send(0x8a95e7c8);
    finishLine(s,p,"buddy-remark-general-combat");
    auto tick=now(p);
    at<I32>(s,0x20)=tick+(I32)(sub_0104ae0(10,20)*300);
    return true;
}
bool sub_01b9650(void*,Character*);

// @func 0x001b81f0
void sub_01b81f0(void* s,Character* p)
{
    TryNotifyRunAway(s,p);
    if (!sub_01b8870(s,p)) return;
    auto h=sub_04aac00(0);
    RECON_ASSERT(buddyResolve(&h,0),"GetPlayerHandle(0).HandleValid()",BUDDY_FILE,"TryCombatDialogue",0x769);
    if (now(p)-at<I32>(s,0x10)>600 && (sub_01b8920(s,p) || sub_01b8c20(s,p) ||
        sub_01b9650(s,p) || sub_01baa00(s,p) || sub_01bad30(s,p) || sub_01bb030(s,p))) return;
    if (now(p)-at<I32>(s,0x10)>3000 && !sub_01bb7f0(s,p) && !sub_01bbcf0(s,p) &&
        !sub_01bc170(s,p) && !sub_01bc8e0(s,p)) sub_01bcdb0(s,p);
}

static void setBuddyGive(const void* out,U32 id,U32 count,U32 type) {
    alignas(8) U8 raw[sizeof(Unk_GiveParams)];
    initBuddyGive((Unk_GiveParams*)raw);
    memcpy((void*)out,raw,17);
    at<U32>((void*)out,4)=id;
    at<U32>((void*)out,8)=count;
    at<U32>((void*)out,12)=type;
}

// @func 0x001bd360
void sub_01bd360(U32,bool enabled,VoxCallbackContext* context)
{
    auto h=at<Unk_ProcessHandle>(context,0x10);
    auto* p=sub_0095ba0(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
    if (p && enabled) sub_01b3040((Process*)p);
}

// @func 0x001bd520
bool sub_01bd520(void* s,Character* p,const ProcessSnapshot* player,const void* out)
{
    if (sub_01b7210(s,p)) return false;
    BuddyTimes t{s,now(p)};
    if (t.age(0x54)<1500 || t.age(0x50)<1500) return false;
    if (t.valid(0x24)? t.age(0x24)<3000:(!t.valid(0x30) || t.age(0x30)<4500)) return false;
    bool ready=at<U8>(&g_15198f8,12) && now(GetContextProcess())>=at<I32>(&g_15198f8,16);
    if (!player || (t.age(0xec)<180000 && !ready)) return false;
    if (sub_0089540((const Unk_InvStore*)((U8*)player+0x258),0x21056c8b)+at<I32>((void*)player,0x1b0)) return false;
    auto* settings=(void*)LookupPointer(0x9353ed16);
    if (!ready && !(at<float>(at<void*>(settings,0x730),8)>at<float>((void*)player,0x150))) return false;
    setBuddyGive(out,0x21056c8b,1,1);
    return true;
}

// @func 0x001bd6c0
bool sub_01bd6c0(void* s,Character* p,const ProcessSnapshot* player,const void* out)
{
    if (sub_01b7210(s,p) || at<I32>(s,0x2c)==kNeverBuddy) return false;
    BuddyTimes t{s,now(p)};
    if (t.age(0x54)<1500 || t.age(0x50)<1500) return false;
    if ((!t.valid(0x24) || t.age(0x24)<1500) && at<float>(&g_15198f8,0x4c)>0) return false;
    bool ready=at<U8>(&g_15198f8,12) && now(GetContextProcess())>=at<I32>(&g_15198f8,20);
    float amount=at<float>(&g_15198f8,0x48);
    if (!ready && !(amount<=0)) return false;
    RECON_ASSERT(player,"pPlayerSnapshot",BUDDY_FILE,"NeedsAmmo",0xb97);
    U32 id=sub_004d610();
    auto* list=(const Unk_ItemDropList*)LookupPointer(id?id:0x158465e3);
    if (!list || ((g_15dee08[0x32] || !at<U8>((void*)player,0x1ae)) && amount<=0)) return false;
    auto* drop=sub_004daf0(list,true);
    if (!drop) return false;
    auto* pair=(void*)sub_004cc80(*(const U32*)drop,true);
    if (!pair || !at<void*>(pair,0)) return false;
    auto* table=at<Unk_AmmoDropList*>(at<void*>(pair,0),0x88);
    if (!table) return false;
    int count=sub_06850c0(table);
    if (count<=0) return false;
    auto* item=sub_004e1c0(*(const U32*)drop,count);
    if (!item) return false;
    setBuddyGive(out,item->m_id,count,2);
    return true;
}

// @func 0x001bd930
bool sub_01bd930(void* s,Character* p,const PlayerSnapshot* player)
{
    if (!player || now(p)-at<I32>(s,0xf0)<180000 || !sub_04d7230(player,0x21056c8b)) return false;
    auto* recipe=(void*)sub_045b580(0x21056c8b);
    if (!recipe) return false;
    auto* values=at<void*>(recipe,8);
    auto start=sub_0c6f800()%at<U32>(values,8);
    for (U32 i=0;i<at<U32>(values,8);++i) {
        auto index=(start+i)%at<U32>(values,8);
        sub_0089540((const Unk_InvStore*)((U8*)player+0x258),at<U32>(at<void*>(values,0),8*index));
    }
    return false;
}

// @func 0x001bd9e0
bool sub_01bd9e0(void* s,Character* p,Unk_Vec4* out)
{
    if (!(at<U8>(s,0)&1) || at<I32>(s,0x30)==kNeverBuddy || sub_01b7210(s,p) ||
        (at<U8>(s,2)&8) || !playerSnapshot() || now(p)-at<I32>(s,0x30)>36000) return false;
    AiThreatGroup group;
    auto time=ticks(0);
    sub_021e610(knowledge(p),&group,1,&time,15);
    float best=15;
    Process* nearest=nullptr;
    for (int i=0;i<group.sub_01ffbd0();++i) if (auto* target=entityObject(group.GetThreat(i))) {
        auto pos=sub_07dcbe0((NdGameObject*)target);
        auto distance=buddyDistance(buddyPos(p)-pos.m);
        if (distance<best) { best=distance; nearest=target; }
    }
    if (nearest) {
        U8 flags=0;
        if (auto* body=(void*)sub_0044fa0(nearest)) {
            if (at<U8>(body,0x6f0)) flags|=2;
            if (slot<void*>(body,0x788) && slot<Dismemberment*>(body,0x788)->sub_01ad040()) flags|=4;
            if (slot<void*>(body,0x788) && slot<Dismemberment*>(body,0x788)->sub_01ad880()) flags|=8;
            if (at<U8>(body,0x178)==sub_0062a70()) flags|=1;
        }
        *out=sub_07dcbe0((NdGameObject*)nearest);
        at<U64>(out,16)=0x8c22cd2d10836890ULL;
        at<U8>(out,24)=(at<U8>(out,24)&0xf0)|flags;
        at<U32>(s,0)|=0x80000;
    }
    return at<U32>(s,0)&0x80000;
}

static bool escaping(AiThreatGroup* group,__m128 pos,__m128 velocity) {
    auto dir=unit(velocity,_mm_setzero_ps());
    bool recent=false;
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || at<U32>(e,0x48)-3>1) continue;
        auto* view=npcView(e,0x38);
        if (!view) continue;
        auto delta=at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m-pos;
        float range=buddyDistance(delta);
        if (range>10) continue;
        if (sub_020d0c0(e,-1,ticks(900))) recent=true;
        if (range<3 || dot(unit(delta,_mm_setzero_ps()),dir)>0) return false;
    }
    return recent;
}
static void trackClosest(void* s,Character* p,AiThreatGroup* group,__m128 pos) {
    float best=__FLT_MAX__;
    Unk_ProcessHandle closest{};
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || at<U32>(e,0x48)-3>1) continue;
        auto* view=npcView(e,0x38);
        if (!view) continue;
        float range=buddyDistance(at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m-pos);
        if (range<best) {
            closest=at<Unk_ProcessHandle>(e,0x38);
            best=range;
        }
    }
    if (!buddyResolve(&closest,0)) return;
    if (best<4) {
        at<Unk_ProcessHandle>(s,0x88)=closest;
        at<Unk_ProcessHandle>(s,0x78)={};
    } else if (best>8) {
        at<I32>(s,0x70)=now(p);
        at<Unk_ProcessHandle>(s,0x78)=at<Unk_ProcessHandle>(s,0x88);
        at<Unk_ProcessHandle>(s,0x88)={};
    }
}

// @func 0x001b3d00
void sub_01b3d00(void* s,Character* p)
{
    auto h=sub_04aac00(0);
    auto* player=buddyResolve(&h,0);
    auto* snap=player?playerView(player):nullptr;
    auto frame=playerFrame(snap);
    if (!snap) return;
    auto pos=frame.GetLocatorWs().m_pos.m;
    {
        Unk_ScopedProcessWriteLock lock("",0,"");
        player=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
        if (!player) return;
        sub_01b4f50(s,p,player);
        Unk_AiProcessHandle targets[8]{};
        RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
        Unk_AiVec4 sphere(_mm_blend_ps(pos,_mm_set1_ps(30),8));
        U32 count=g_161f5c0->sub_06e1800(sphere,targets,8);
        for (U32 i=0;i<count;++i) {
            auto& target=targets[i];
            if (sub_01b5020(s,p,Unk_ProcessFromHandle(target.m_pRec,target.m_id)))
                sub_01b4f50(s,p,Unk_ProcessFromHandle(target.m_pRec,target.m_id));
        }
    }
    auto velocity=at<Unk_Vec4>(snap,0xf0).m;
    auto* group=threats(p);
    bool active=false,stealth=false;
    switch (sub_0649970()) {
        case 2: case 4:
            active=stealth=group->sub_01ffbd0()>0;
            break;
        case 3:
            active=group->sub_01ffbd0()>0;
            stealth=active && sub_02009d0(group,h);
            if (!stealth && at<I32>(s,0x24)!=kNeverBuddy) {
                at<I32>(s,0x24)=kNeverBuddy;
                at<I32>(s,0x28)=at<I32>(s,0x58)=now(p);
                at<I32>(s,0x3c)=at<I32>(s,0x40)=kNeverBuddy;
            }
            if (at<I32>(s,0x34)==kNeverBuddy) at<I32>(s,0x34)=now(p);
            break;
        default: at<I32>(s,0x24)=kNeverBuddy; break;
    }
    if (!escaping(group,pos,velocity)) at<I32>(s,0x68)=kNeverBuddy;
    else if (at<I32>(s,0x68)==kNeverBuddy) at<I32>(s,0x68)=now(p);
    if (stealth) trackClosest(s,p,group,pos);
    else {
        at<I32>(s,0x70)=kNeverBuddy;
        at<Unk_ProcessHandle>(s,0x88)=at<Unk_ProcessHandle>(s,0x78)={};
    }
    auto& flags=at<U32>(s,0);
    auto& peak=at<U32>(s,0x6c);
    if (active) {
        U32 count=group->sub_01ffbd0();
        if (peak<count) peak=count;
    }
    if (stealth && at<I32>(s,0x24)==kNeverBuddy) {
        at<I32>(s,0x24)=now(p);
        at<I32>(s,0x28)=kNeverBuddy;
        flags&=~0x80;
    }
    if (active) {
        if (at<I32>(s,0x2c)!=kNeverBuddy) return;
        at<I32>(s,0x4c)=at<I32>(s,0x48)=at<I32>(s,0x30)=at<I32>(s,0x38)=kNeverBuddy;
        at<I32>(s,0x2c)=now(p);
        flags&=0xfffdd6ff;
        at<U32>(s,0xf4)=at<U32>(s,0xf8)=0;
    } else if (at<I32>(s,0x30)==kNeverBuddy) {
        if (now(p)-at<I32>(s,0x2c)>9000 && peak>=2) flags&=~0x200;
        else flags|=0x200;
        at<I32>(s,0x2c)=kNeverBuddy;
        flags&=0xfff67bff;
        at<I32>(s,0x30)=now(p);
        at<I32>(s,4)=at<I32>(s,8)=at<I32>(s,12)=at<I32>(s,0x44)=kNeverBuddy;
        peak=0;
    }
}

// @func 0x001b49a0
void sub_01b49a0(void* s,Character* p)
{
    auto* snap=playerSnapshot();
    auto frame=playerFrame(snap);
    if (!snap) return;
    int tick=now(p);
    auto pos=frame.GetLocatorWs().m_pos.m;
    auto& old=at<Unk_Vec4>(s,0xa0);
    float delta=buddyDistance(old.m-pos);
    int age=now(p)-at<I32>(s,0xc0);
    if (delta>1) {
        at<float>(s,0x98)=age>0?delta/(age/300.f):0;
        old=pos;
        at<I32>(s,0xc0)=tick;
    } else if (age>300) at<float>(s,0x98)=0;
    float time=at<float>(at<void*>(p,0xb0),0x18);
    if (time>0) {
        auto forward=axisZ(sub_074a020(0).m_rot.m);
        auto& last=at<Unk_Vec4>(s,0xb0);
        at<float>(s,0x9c)=buddyDistance(forward-last.m)/time;
        last=forward;
        if (at<float>(s,0x9c)>0.5f) at<I32>(s,0xc4)=tick;
    }
    if ((U32)sub_0649970()>1) at<I32>(s,0xd4)=at<I32>(s,0xc8)=at<I32>(s,0xcc)=kNeverBuddy;
    else if (now(p)-at<I32>(snap,0x12c)<300) {
        at<I32>(s,0xc8)=now(p);
        if (at<I32>(s,0xd4)==kNeverBuddy) at<I32>(s,0xd4)=now(p);
    } else if (now(p)-at<I32>(s,0xc8)>1500) at<I32>(s,0xd4)=at<I32>(s,0xc8)=kNeverBuddy;
    if (at<U32>(snap,0x24)==0x3494d726) {
        if (at<I32>(s,0xd8)==kNeverBuddy) {
            at<I32>(s,0xdc)=kNeverBuddy;
            at<I32>(s,0xd8)=now(p);
            at<U32>(s,0)&=~0x1000;
        }
    } else if (at<I32>(s,0xdc)==kNeverBuddy) {
        at<I32>(s,0xdc)=now(p);
        at<I32>(s,0xd8)=kNeverBuddy;
    }
    if (at<U32>(snap,0x24)==0x25d76468) {
        if (at<I32>(s,0xd0)==kNeverBuddy) at<I32>(s,0xd0)=now(p);
    } else if (at<I32>(s,0xd0)!=kNeverBuddy) {
        at<I32>(s,0xd0)=kNeverBuddy;
        at<I32>(s,0xc0)=now(p);
    }
    auto handle=slot<Unk_ProcessHandle>(p,0x800);
    if (buddyResolve(&handle,0)) at<I32>(s,0x50)=now(p);
    handle=slot<Unk_ProcessHandle>(snap,0x10);
    if (buddyResolve(&handle,0)) at<I32>(s,0x54)=now(p);
}

// @func 0x001b5960
bool sub_01b5960(void* s,Unk_Npc* n)
{
    auto* p=(Character*)n;
    if (sub_0649970()!=3 || sub_0238970(at<void*>(p,0xf90)) ||
        sub_0197c20(at<void*>(at<void*>(at<void*>(p,0x610),8),8))==7) return false;
    auto* e=sub_009c740(p);
    if (!e || !sub_020d100(e)) return false;
    auto* target=sub_0095ba0(entityObject(e));
    if (!target || sub_009cde0(target) || slot<bool>(slot<void*>(at<void*>(target,0x610),0x68),0x108)) return false;
    if (at<I32>(s,0x2c)==kNeverBuddy || at<I32>(s,0x24)!=kNeverBuddy ||
        sub_020c9f0(e,sub_020b3c0(e,0)).m_value<600) return false;
    auto* cfg=sub_01b50e0(s,n);
    BuddyTimes t{s,now(p)};
    if (t.age(0x34)<3000 || t.age(0x28)<1200 || t.tick-at<I32>(p,0x10d0)<(I32)((cfg?at<float>(cfg,0x14):20)*300)) return false;
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto* player=sub_049c630(0);
    if (player) {
        Unk_Vec4 sphere=_mm_blend_ps(buddyPos(target),_mm_set1_ps(3),8);
        if (slot<bool>(player,0xbb8,&sphere)) return false;
    }
    auto* other=sub_009c740(target);
    if (!other || at<I32>(other,0x48)!=3 || sub_020ec50(other)) return false;
    auto pos=sub_020cc60(other);
    auto h=at<Unk_ProcessHandle>(other,0x10);
    auto gap=pos.m-buddyPos(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
    auto xz=_mm_blend_ps(gap,_mm_setzero_ps(),2);
    if (dot(xz,xz)>64 && !sub_020d100(other)) return false;
    auto* action=slot<void*>(target,0x7f8);
    if (action && (sub_05e2ec0(action,(Process*)target) ||
        (void*)sub_05d51c0(action)==player || sub_05d51e0(action)==target)) return false;
    auto here=buddyPos(p);
    auto delta=buddyPos(target)-here;
    float minDist=cfg?at<float>(cfg,0x18):3;
    float maxDist=cfg?at<float>(cfg,0x1c):12;
    if (dot(delta,delta)<minDist*minDist || dot(delta,delta)>maxDist*maxDist) return false;
    struct Query { BoundFrame frame; U8 data[32]; } q{};
    at<float>(&q,0x74)=4;
    at<float>(&q,0x78)=16;
    alignas(16) U8 out[64];
    return sub_00b7a30(p,sub_009c740(p),&q.frame) && sub_0230d70(p,sub_009c740(p),&q,out,nullptr) && !sub_00b0c10(p);
}

template<class... A> static void buddyPrint(const char* fmt,A... values) {
    sub_0c84610(2);
    sub_0c84640(fmt,values...);
}

// @func 0x001b32b0
void sub_01b32b0(void* s,Character* p)
{
    auto show=[](bool on,const char* msg) {
        sub_0c85090(2,on?0xff00ff00:0xff0000ff);
        buddyPrint(msg);
    };
    auto elapsed=[&](int off) { return (now(p)-at<I32>(s,off))/300.f; };
    auto stamp=[&](int off,const char* label) {
        if (at<I32>(s,off)!=kNeverBuddy) buddyPrint(label,elapsed(off));
    };
    const char* border="========================================\n";
    buddyPrint(border);
    sub_0c84610(2);
    sub_0c84640("Buddy logic for: %s\n",slot<const char*>(p,0x30));
    auto& flags=at<U32>(s,0);
    buddyPrint("Vox: ");
    show(flags&2,"WARN ");
    show(!(at<U16>(p,0xcd8)&0x200),"COMBAT-REMARKS ");
    show(flags&4,"END-COMBAT ");
    show(flags&8,"AMBIENT\n");
    sub_0c85090(2,0xffffffff);
    buddyPrint("Gifting: ");
    show(flags&16,"COMBAT ");
    show(flags&32,"EXPLORE ");
    show(flags&64,"FOLLOW\n");
    sub_0c85090(2,0xffffffff);
    buddyPrint("Misc: ");
    show(flags&1,"INSPECTBODY\n");
    sub_0c85090(2,0xffffffff);
    stamp(0x30,"SAFE: %.2f\n");
    stamp(0x2c,"DANGER: %.2f\n");
    if (at<I32>(s,0x24)==kNeverBuddy) stamp(0x28,"UNSTEALTH: %.2f\n");
    else stamp(0x24,"STEALTH: %.2f\n");
    stamp(0x34,"COMBAT: %.2f\n");
    stamp(0x38,"Last Kill: %.2f\n");
    stamp(0x3c,"Last Hit: %.2f\n");
    stamp(0x40,"Last Brick: %.2f\n");
    stamp(0x48,"Saved Player: %.2f\n");
    stamp(0x4c,"Saved By Player: %.2f\n");
    stamp(0x58,"Accuracy: %.2f\n");
    stamp(0x44,"Last Spotted: %.2f\n");
    stamp(0x10,"Last Warned: %.2f\n");
    stamp(0x14,"Last Warned Threat: %.2f\n");
    bool wants=flags&0x40000;
    show(wants,wants?"Wants to shoot\n":"Doesn't want to shoot\n");
    sub_0c85090(2,0xffffffff);
    bool permission=sub_01b3c10(s,p);
    show(permission,permission?"Permission to shoot\n":"No permission to shoot\n");
    sub_0c85090(2,0xffffffff);
    if (at<U8>(&g_15198f8,12)) {
        buddyPrint("Trap Door Health Gift Time: %.2f\n",(now(p)-at<I32>(&g_15198f8,16))/300.f);
        buddyPrint("Trap Door Ammo Gift Time: %.2f\n",(now(p)-at<I32>(&g_15198f8,20))/300.f);
    }
    buddyPrint("Low Ammo Gift Time: %.2f\n",at<float>(&g_15198f8,0x48));
    buddyPrint("\n=== PLAYER MODEL===\n");
    buddyPrint("Look turn time: %.2f\n",elapsed(0xc4));
    buddyPrint("Pos time: %.2f\n",elapsed(0xc0));
    buddyPrint("Speed: %.2f\n",at<float>(s,0x98));
    if (at<I32>(s,0xd4)!=kNeverBuddy) buddyPrint("Shooting: %.2f/%.2f\n",elapsed(0xd4),elapsed(0xc8));
    stamp(0xd8,"In inventory: %.2f\n");
    stamp(0xdc,"Last in inventory: %.2f\n");
    stamp(0xd0,"Scripted: %.2f\n");
    buddyPrint(border);
}

static int calloutDirection(Process* player,__m128 pos) {
    if (!player) return -1;
    auto delta=pos-buddyPos(player);
    if (buddyDistance(delta)<2 || fabsf(delta[1])>2) return -1;
    auto v=unit(delta,_mm_set_ss(1));
    auto camera=sub_074a020(at<I32>(player,0x27d4));
    auto forward=unit(_mm_blend_ps(axisZ(camera.m_rot.m),_mm_setzero_ps(),10),_mm_set_ss(1));
    float angle=atan2f(v[0]*forward[2]-forward[0]*v[2],dot(v,forward))*57.29578f;
    auto* settings=(const float*)LookupPointer(0x40daa42f);
    float ahead=settings?settings[0]*0.5f:30;
    float behind=settings?settings[1]*0.5f:45;
    if (angle<ahead && angle>-ahead) return 0;
    if (angle>180-behind || angle<behind-180) return 2;
    return angle>0?3:1;
}
static bool alertStamp(void* k,Unk_ProcessHandle h) {
    auto* e=sub_021cab0(k,h);
    return e && sub_020c9f0(e,e->field_78).m_value<0;
}
static bool hasVisionStimulus(void* k) {
    auto* node=sub_021db50(k);
    auto* end=sub_021db60(k);
    for (;node!=end;node=at<Unk_AiEntityNode*>(node,8)) {
        auto* stimulus=slot<void*>(node,0x20);
        if (slot<U32>(stimulus,0)==0xdf63802c && at<float>(stimulus,0x40)>1) return true;
    }
    return false;
}

// @func 0x001b9650
bool sub_01b9650(void* s,Character* p)
{
    BuddyTimes t{s,now(p)};
    if (t.age(0x14)<3000 || !(at<U8>(s,0)&2) || at<float>(s,0x98)>3 ||
        t.age(0xc4)<300 || !t.valid(0x2c) || t.age(0x2c)<1500) return false;
    auto h=sub_04aac00(0);
    auto* player=buddyResolve(&h,0);
    auto* snap=player?playerView(player):nullptr;
    auto frame=playerFrame(snap);
    if (!snap) return false;
    auto level=sub_0649970();
    auto* group=threats(p);
    Unk_AiEntity* best=nullptr;
    float distance=__FLT_MAX__;
    bool priority=false;
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || at<U32>(e,0x48)-3>1) continue;
        auto* view=npcView(e,0x38);
        if (!view || sub_020c9f0(e,sub_020ca10(e,-1)).m_value<6000) continue;
        auto pos=at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m;
        if (sub_020ca10(e,-1).m_value!=kNeverBuddy && buddyDistance(pos-at<Unk_Vec4>(e,0x1d0).m)<15) continue;
        float range=buddyDistance(pos-frame.GetLocatorWs().m_pos.m);
        if (range>30 || (level==3 && range>10)) continue;
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto target=at<Unk_ProcessHandle>(e,0x38);
        auto* npc=sub_0095be0(Unk_ProcessFromHandleNoMark(target.m_pRec,target.m_id));
        auto* k=knowledge(npc);
        if (!k || !hasVisionStimulus(k)) continue;
        bool seenPlayer=alertStamp(k,h);
        bool seenBuddy=alertStamp(k,buddyHandle((Process*)p));
        if (!priority && (seenPlayer || seenBuddy)) priority=true;
        else if (priority!=seenBuddy || distance<=range) continue;
        distance=range;
        best=e;
    }
    if (!best) return false;
    auto* view=npcView(best,0x38);
    if (!view) return false;
    U32 type=buddyArchetype(at<U32>(view,0x6e0));
    auto pos=at<BoundFrame>(view,0x60).GetLocatorWs().m_pos.m;
    U32 count=1;
    for (int i=0;i<group->sub_01ffbd0();++i) {
        auto* e=group->GetThreat(i);
        if (!e || e==best || at<U32>(e,0x48)-3>1) continue;
        auto* other=npcView(e,0x38);
        if (!other) continue;
        auto otherPos=at<BoundFrame>(other,0x60).GetLocatorWs().m_pos.m;
        if (buddyArchetype(at<U32>(other,0x6e0))==type && buddyDistance(otherPos-pos)<3) ++count;
    }
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto* target=sub_0095ba0(entityObject(best));
    player=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    int direction=calloutDirection(player,buddyPos(target));
    static const U32 ids[]={0x437bedd4,0xbdf264d4,0xd1fd57b8,0x45462ed0};
    static const char* labels[]={"Ahead of you","To your right","Behind you","To your left"};
    U32 item=slot<void*>(target,0x718)?sub_06c0f30(slot<void*>(target,0x718)):0;
    BuddyLine line(p,snap);
    line.set(0x9bc07793,at<U32>(target,0xa8));
    line.set(0x1ee19ac,direction<0?0:ids[direction]);
    line.set(0xa2509817,count);
    line.set(0x5b75de8f,item);
    line.set(0xec7b17e5,t.valid(0x24),1);
    line.set(0x4702672,at<U8>(target,0x178)==sub_0062a70(),1);
    line.set(0x2396642,type);
    auto* context=buddyCallback();
    at<decltype(&sub_01bd360)>(context,8)=sub_01bd360;
    at<Unk_ProcessHandle>(context,16)=buddyHandle((Process*)target);
    sub_0016fc0(g_1565d90,0xc4725dc,&line.dict,&g_16207d0,context);
    sub_020c350(best);
    if (auto* a=buddyAim(p)) a->sub_01d3480(p,best,ticks(300),2);
    char text[1024];
    int n=snprintf(text,sizeof(text),"buddy-callout-enemy");
    if (direction>=0) n+=snprintf(text+n,sizeof(text)-n," (%s)",labels[direction]);
    if (item) snprintf(text+n,sizeof(text)-n," (%s)","");
    finishLine(s,p,text);
    at<I32>(s,0x14)=now(p);
    return true;
}
