// TU 143, 0x0112dc0..0x01154f6, 79 functions. Path from ShouldHide / SetCoverMode asserts.
// Reconstructed by pending3. BehaviorCover [N], vt 0x1482220 [V]. Field roles inferred.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
#include "unk/behavior-params.h"
#include "unk/behavior-cover-children.h"
#include "unk/ai-coordinator.h"
#define COVER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-cover.cpp"

void* sub_0bc4c30(U32);
float sub_0c6f700();
bool sub_0104d50();
I32 sub_0197c20(void*);
void sub_0197840(void*);
void sub_0198020(void*);
void sub_0198130(void*);
bool sub_0198330(void*);
void sub_01984c0(void*);
void sub_01986c0(void*);
void sub_01992b0(void*,const Unk_ProcessFrames*);
void sub_019be60(void*,bool);
bool sub_00ade70(Unk_Npc*);
bool sub_00a1120(Unk_Npc*);
bool sub_01df0c0(Coordinator*,Character*);
bool sub_06c13d0(void*);
void sub_06d1f90(Unk_Npc*,const Unk_Vec4*,float);
I32 sub_00cb010(Unk_NpcManager*,Character*);

static I32 frame(Unk_Npc* n) { return at<I32>(at<void*>(n,0xb0),0x10); }
static void* cover(Unk_Npc* n) { return ctrl(n,8); }
static void* checkedCover(Unk_Npc* n,const char* func,I32 line,I32 line2) {
    auto controllers=at<void*>(n,0x610);
    RECON_ASSERT(controllers,"pAnimControllers",COVER_FILE,func,line);
    if (!controllers) return nullptr;
    auto c=cover(n);
    RECON_ASSERT(c,"pCoverController",COVER_FILE,func,line2);
    return c;
}
static void* config(Unk_Npc* n) {
    return sub_0bc4c30(at<U32>(n,0x1054));
}
static bool combatFlags(Unk_Npc* n) {
    return at<U8>((void*)GetCombatParams((Character*)n),0x15) || at<U8>((void*)GetCombatParams((Character*)n),0x16);
}
static float targetOffset(Unk_AiEntity* e) {
    auto pos=sub_020cc60(e);
    auto obj=Unk_ProcessFromHandle(e->field_10.m_pRec,e->field_10.m_id);
    auto d=pos.m-at<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos.m;
    auto sq=d*d;
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq)));
}
static void failHide(BehaviorCover* b,Unk_Npc* n) {
    Locator loc=at<BoundFrame>(n,0xd0).GetLocatorWs();
    auto pos=loc.m_pos;
    sub_06d1f90(n,&pos,4);
    b->sub_010dd90(0xbeeadf0d);
}
static void extendShare(void* c) {
    Unk_ProcessFrames frames;
    frames.m_value=150;
    sub_01992b0(c,&frames);
}
static const Unk_FsmStateDesc* state(BehaviorCover* b) {
    auto s=(Unk_BehaviorFsmState*)b->m_fsm.m_pState;
    return s ? s->m_pDesc : nullptr;
}
static bool stateId(BehaviorCover* b,U32 id) {
    auto desc=state(b);
    return desc && at<U32>((void*)desc,0x10)==id;
}
class BehaviorCover::Idle : public Unk_BehaviorFsmState {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;
        I32 ready=0;
        void sub_0114580(Unk_Npc*);
    };
class BehaviorCover::Hide : public Unk_BehaviorFsmState {
    public:
        Hide(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~Hide() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;
        I32 ready=0;
        void sub_0114950(Unk_Npc*);
    };
class BehaviorCover::BlindFire : public Unk_BehaviorFsmState {
    public:
        BlindFire(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~BlindFire() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
class BehaviorCover::Aim : public Unk_BehaviorFsmState {
    public:
        Aim(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~Aim() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;
        I32 started=0,delay=0;
    };
class BehaviorCover::Reload : public Unk_BehaviorFsmState {
    public:
        Reload(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~Reload() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
class BehaviorCover::PickUp : public Unk_BehaviorFsmState {
    public:
        PickUp(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~PickUp() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
class BehaviorCover::Share : public Unk_BehaviorFsmState {
    public:
        Share(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr
        ~Share() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
static_assert(sizeof(BehaviorCover)==0xf0,"registered size");
Unk_FsmStateDesc g_1577390;
Unk_FsmStateDesc g_15773a8;
Unk_FsmStateDesc g_15773d8;
Unk_FsmStateDesc g_15773c0;
Unk_FsmStateDesc g_15773f0;
Unk_FsmStateDesc g_1577408;
Unk_FsmStateDesc g_1577420;


// @func 0x00112dc0 sym=_ZN13BehaviorCover6ParamsC2Ev
BehaviorCover::Params::Params()
    : m_typeId(0xde451acd)
{
    *(U32*)field_04=0x01000101;   // one dword store [V 0x112dc6]
    field_08=0;
}

// @func 0x00112de0
void* BehaviorCover::TypeFactory(void* raw,void* mem) {
    if (!mem) mem=operator new(sizeof(BehaviorCover));
    return new(mem) BehaviorCover(raw);
}

// @func 0x00112fd0 sym=_ZN13BehaviorCoverC2EPKv
BehaviorCover::BehaviorCover(const void* raw)
    : BehaviorFsm(0xde451acd),timerA(0xc0000000),timerB(0xc0000000),field_b4(0),
      start(0),nextShare(0),forced(false) {
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) params=*p;
}

// @func 0x001130f0
void BehaviorCover::vf_50(Unk_Npc* n) {
    Behavior::vf_50(n);
    start=frame(n);
    nextShare=0xc0000000;
    sub_00c19f0((Character*)n,1);
    auto data=config(n);
    auto current=frame(n);
    stop=false;
    timerA=current+I32(sub_0104c60(at<const float*>(data,0x20))*300);
    timerB=0xc0000000;
    {
        Unk_LookAimMode_1494eb0 mode;
        sub_00ac0f0((Character*)n,"",0,"",&mode,1,-1);
    }
    field_c4=0;
    auto c=checkedCover(n,"Start",0x55,0x57);
    auto mode=sub_0197c20(c);
    if (mode==7) sub_01132d0();
    else if (ShouldHide(n)) sub_0113550();
    else if (mode==3) sub_0113570();
    else sub_0113590();
}

// @func 0x001132d0
void BehaviorCover::sub_01132d0() { m_fsm.SetupNextState(&g_1577420,nullptr,0); }

// @func 0x001132f0
bool BehaviorCover::ShouldHide(Unk_Npc* n) {
    auto hints=at<U16>(n,0xbc0);
    RECON_ASSERTF((hints&0x18)!=0x18,
                 "!pNpc->m_scriptHints.m_disallowCoverHide || !pNpc->m_scriptHints.m_hideAlways",
                 COVER_FILE,"ShouldHide",0x19c,
                 "CoverSkill: setting 'disallow-cover-hide' and 'hide-always' together is nonsense");
    if ((hints&8) || (params.field_04[2] && forced)) return false;
    if (hints&16) return true;
    if (!(at<U8>(n,0x494)&2)) {
        auto target=sub_009c740((Character*)n);
        if (target && sub_020c9f0(target,sub_020b3c0(target,-1)).m_value<3000) return true;
    }
    if (combatFlags(n)) {
        auto target=sub_009c740((Character*)n);
        if (!target) return false;
        if (targetOffset(target)>8) return true;
    }
    return !slot<bool>(n,0x740);
}

// @func 0x00113550
void BehaviorCover::sub_0113550() { m_fsm.SetupNextState(&g_15773a8,nullptr,0); }

// @func 0x00113570
void BehaviorCover::sub_0113570() { m_fsm.SetupNextState(&g_15773c0,nullptr,0); }

// @func 0x00113590
void BehaviorCover::sub_0113590() { m_fsm.SetupNextState(&g_1577390,nullptr,0); }

// @func 0x001135b0
void BehaviorCover::vf_58(Unk_Npc* n) { sub_00c0d00((Character*)n,"",0,"",1); }

// @func 0x001135d0
void BehaviorCover::vf_60(Unk_Npc* n) {
    if (!slot<void*>(n,0x850)) {
        // The state's descriptor is not tested for NULL here [V 0x1135f7].
        auto s=(Unk_BehaviorFsmState*)m_fsm.m_pState;
        if (!s || at<U32>((void*)s->m_pDesc,0x10)!=0x1668ca81) {
            if (!slot<bool>(n,0x9b0,0)) sub_010dd90(0x281a29c5);
            return;
        }
        stop=true;
    }
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
}

// @func 0x00113650
void sub_0113650() {}

// @func 0x00113660
void BehaviorCover::vf_30(Unk_BehaviorRunner* runner,void* event) {
    auto n=(Unk_Npc*)runner;
    auto evt=(Unk_Event*)event;
    auto& response=evt->m_response;
    switch (evt->m_message) {
    case 0xbf4b0345:
        if (state(this)==&g_1577390 && at<void*>(n,0x610) && cover(n)) {
            nextShare=frame(n)+1500;
            sub_0197840(cover(n));
        }
        break;
    case 0x693a259d: stop=true; break;
    case 0x6fc6cdee:
        at<I32>(&response,0)=field_c4;
        response.m_type=2;
        break;
    case 0x9d792b5d: {
        response.m_type=1;
        at<bool>(&response,0)=false;
        if (!m_fsm.m_pState || evt->m_numParams<3 || !stateId(this,0xd32f15e7)) break;
        Unk_Vec4 pos=*(Unk_Vec4*)evt->m_params[0].m_value;
        U32 id=evt->m_params[1].m_value;
        U32 kind=evt->m_params[2].m_value;
        auto obj=slot<void*>(n,0x718);
        if (!obj) break;
        auto loc=slot<Locator>(obj,0x728);
        alignas(16) U8 args[0xa0]={};
        at<__m128>(args,0x10)=pos.m-loc.m_pos.m;
        at<void*>(args,0x20)=at<void*>(n,0x78);
        at<U32>(args,0x28)=at<U32>(n,0x8c);
        at<U32>(args,0x40)=at<U32>(args,0x44)=id;
        _mm_storeu_ps(&at<float>(args,0x48),_mm_setr_ps(0,1,100,1));
        at<U16>(args,0x58)=kind==2 ? 0x2024 : 0x24;
        at<__m128>(args,0x70)=_mm_setr_ps(0,0,0,1);
        slot<void>(obj,0x6d0,0,args);
        if (at<void*>(n,0x610) && cover(n)) {
            sub_0198330(cover(n));
            at<bool>(&response,0)=true;
            response.m_type=1;
        }
        break;
    }
    case 0xb1a4f8e7:
        at<float>(&response,0)=sub_010e580(n).m_value/300.f;
        response.m_type=6;
        break;
    case 0x0539335e:
        if (state(this)==&g_15773a8) failHide(this,n);
        break;
    }
}

// @func 0x001139c0
void BehaviorCover::vf_48() {}

// @func 0x001139d0
bool BehaviorCover::sub_01139d0(Unk_Npc* n) { return (at<U64>(n,0xcd0)>>50)&1; }

// @func 0x001139f0
bool BehaviorCover::sub_01139f0(Unk_Npc* n) { return (at<U64>(n,0xcd0)>>51)&1; }

// @func 0x00113a10
void BehaviorCover::sub_0113a10(Unk_Npc* n) {
    auto data=config(n);
    auto current=frame(n);
    timerA=current+I32(sub_0104c60(at<const float*>(data,0x20))*300);
}

// @func 0x00113a60
bool BehaviorCover::sub_0113a60(Unk_Npc* n) { return timerA!=I32(0xc0000000) && frame(n)>timerA; }

// @func 0x00113a80
bool BehaviorCover::sub_0113a80() { return state(this)==&g_15773c0; }

// @func 0x00113aa0
void BehaviorCover::sub_0113aa0(Unk_Npc* n) {
    auto data=config(n);
    auto current=frame(n);
    timerB=current+I32(sub_0104c60(at<const float*>(data,0x10))*300);
}

// @func 0x00113af0
bool BehaviorCover::sub_0113af0(Unk_Npc* n) { return !slot<bool>(n,0x740) || ShouldHide(n); }

// @func 0x00113b30
Process* sub_0113b30(Unk_Npc* n) {
    auto item=slot<Process*>(ctrl(n,0x98),0xe8);
    return item ? item : sub_01188d0(n);
}

// @func 0x00113b70
bool BehaviorCover::sub_0113b70(Unk_Npc* n) {
    return slot<void*>(n,0x850) && (at<U8>(n,0xbc0)&2) && sub_01188d0(n);
}

// @func 0x00113bb0
bool BehaviorCover::sub_0113bb0(Unk_Npc* n) { return params.field_08 && frame(n)>nextShare; }

// @func 0x00113bd0
bool BehaviorCover::sub_0113bd0(Unk_Npc* n) {
    if (!slot<void*>(n,0x718) || !slot<bool>(slot<void*>(n,0x718),0x6c8) || slot<bool>(n,0x9b0,0))
        return false;
    sub_0113c60();
    return true;
}

// @func 0x00113c60
void BehaviorCover::sub_0113c60() { m_fsm.SetupNextState(&g_15773f0,nullptr,0); }

// @func 0x00113c80
bool BehaviorCover::sub_0113c80(Unk_Npc* n) {
    if (slot<bool>(slot<void*>(at<void*>(n,0x610),0x68),0x60)) return false;
    Character* p=(Character*)n;
    if (combatFlags(n)) {
        if (sub_00ade70(n)) return false;
        auto target=sub_009c740(p);
        if (!target || targetOffset(target)>12) return false;
    }
    if (!slot<I32>(n,0xd40)) return false;
    auto obj=slot<void*>(n,0x718);
    if (!obj || !sub_06c13d0(obj)) return false;
    if (params.field_04[2]) return forced;
    if (!at<void*>(n,0xf60) || !(at<U64>(n,0xcd0)&0xc000000000000ULL)) return false;
    auto e=sub_009c740(p);
    if (!e) return false;
    auto group=at<Coordinator*>(n,0xec0);
    if (group && group->sub_01e2480(p,0)) return true;
    if (auto ctx=at<void**>(n,0xf78))
        if (*ctx) return sub_01b3c00(*ctx,p);
    if (sub_00a1120((Unk_Npc*)p) && (!sub_00ba380(p) || (group && sub_01df0c0(group,p)))) return false;
    return sub_020d100(e);
}

// @func 0x00113f30
bool sub_0113f30() { return true; }

// @func 0x00113f40
bool BehaviorCover::SetCoverMode(Unk_Npc* n,I32 requested,bool force) {
    auto c=checkedCover(n,"SetCoverMode",0x229,0x22d);
    if (!c) return false;
    I32 current=sub_0197c20(c);
    if (sub_086b7d0((Unk_NavCharacter*)n) && current!=1) return false;
    if (current==0 || current==8) return false;
    if (current==requested) {
        if (requested==6) extendShare(c);
        return true;
    }
    if ((!force && slot<bool>(c,0x60)) || !slot<void*>(n,0x850)) return false;
    if (requested==6 && (current==3 || current==4)) requested=5;
    switch (requested) {
    case 2: sub_0198020(c); break;
    case 3: sub_0198130(c); break;
    case 5: sub_01984c0(c); break;
    case 6: extendShare(c); break;
    default: return false;
    }
    return true;
}

// @func 0x00114190
void BehaviorCover::sub_0114190() { m_fsm.SetupNextState(&g_15773d8,nullptr,0); }

// @func 0x00114280
void BehaviorCover::sub_0114280() { m_fsm.SetupNextState(&g_1577408,nullptr,0); }

// @func 0x001142e0 sym=_ZN13BehaviorCoverD2Ev
BehaviorCover::~BehaviorCover() {}

// @func 0x00114310 sym=_ZN13BehaviorCoverD0Ev
// Compiler-generated deleting destructor

// @func 0x00114350
U32 BehaviorCover::vf_80() { return 0xa0; }

// @func 0x00114360
void BehaviorCover::vf_90() { forced=true; }

// @func 0x00114370
void BehaviorCover::vf_98() { forced=false; }


// @func 0x001143a0
void BehaviorCover::Idle::OnEnter() { sub_0114580(m_pSelf->m_pNpc); }

// @func 0x001143b0
void BehaviorCover::Idle::OnExit() { ((BehaviorCover*)m_pSelf)->nextShare=0xc0000000; }

// @func 0x001143c0
bool BehaviorCover::Idle::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (b->stop) { b->sub_010dae0(); return true; }
    auto n=b->m_pNpc;
    config(n);
    if (sub_0197c20(cover(n))==7) { b->sub_01132d0(); return true; }
    b->SetCoverMode(n,b->sub_0113bb0(n) ? 6 : 2,false);
    if (b->ShouldHide(n) || !slot<bool>(n,0x740)) {
        b->sub_0113550();
        return true;
    }
    if (!b->sub_0113c80(n)) sub_0114580(n);
    if (b->params.field_04[0] && slot<bool>(n,0x740)) {
        if (!b->sub_0113bd0(n) && b->sub_0113c80(n) && frame(n)>ready) b->sub_0113570();
    } else b->sub_0113b70(n);
    return true;
}

// @func 0x00114580
void BehaviorCover::Idle::sub_0114580(Unk_Npc* n) {
    I32 current=frame(n);
    ready=current+I32((sub_0c6f700()*.5f+0.f)*300);
    Unk_NpcManagerAccess2 access;
    I32 index=sub_00cb010(access.m_pMgr,(Character*)n);
    ready=frame(n)+I32((index*13%8)*.1f*300);
}

// @func 0x00114690
void BehaviorCover::Hide::OnEnter() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    sub_0114950(n);
    b->SetCoverMode(n,b->sub_0113bb0(n) ? 6 : 5,true);
    b->sub_0113aa0(n);
}

// @func 0x00114720
bool BehaviorCover::Hide::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (b->stop) { b->sub_010dae0(); return true; }
    auto n=b->m_pNpc;
    if (sub_0197c20(cover(n))==7) { b->sub_01132d0(); return true; }
    if (combatFlags(n) && b->params.field_04[0] && slot<bool>(n,0x740) && b->sub_0113bd0(n))
        return true;
    b->SetCoverMode(n,b->sub_0113bb0(n) ? 6 : 5,false);
    I32 current=frame(n);
    auto group=at<Coordinator*>(n,0xec0);
    if (!b->sub_0113c80(n)) sub_0114950(n);
    auto p=(Character*)n;
    if (current-b->start>900 && sub_00a1120((Unk_Npc*)p) && (!sub_00ba380(p) || (group && sub_01df0c0(group,p))))
        failHide(b,n);
    else if (b->sub_0113c80(n) && frame(n)>ready) b->sub_0113570();
    else if (!b->sub_0113af0(n)) b->sub_0113590();
    return true;
}

// @func 0x00114950
void BehaviorCover::Hide::sub_0114950(Unk_Npc* n) {
    I32 current=frame(n);
    ready=current+I32((sub_0c6f700()*.5f+0.f)*300);
    I32 index;
    {
        Unk_NpcManagerAccess2 access;
        index=sub_00cb010(access.m_pMgr,(Character*)n);
    }
    ready=frame(n)+I32((index*13%8)*.1f*300);
}

// @func 0x00114a70
void BehaviorCover::BlindFire::OnEnter() {
    auto c=cover(m_pSelf->m_pNpc);
    RECON_ASSERT(c,"pCoverController",COVER_FILE,"OnEnter",0x341);
    if (c) sub_01986c0(c);
}

// @func 0x00114ad0
bool BehaviorCover::BlindFire::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (!slot<bool>(b->m_pNpc,0x9b0,0)) {
        if (b->stop) b->sub_010dae0();
        else b->sub_0113550();
    }
    return true;
}

// @func 0x00114b50
void BehaviorCover::Aim::OnEnter() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    auto p=(Character*)n;
    b->point=sub_086b5d0(p);
    started=frame(n);
    auto c=checkedCover(n,"OnEnter",0x373,0x375);
    auto flags=at<U64>(n,0xcd0);
    delay=I32(sub_0c6f700()*2*300);
    I32 age=0xc0000000;
    auto group=at<Coordinator*>(n,0xec0);
    if (group && group->vf_70(p,11,&age)) {
        group->sub_01e3080(p,11);
        delay=I32((sub_0c6f700()*10+5)*300);
    }
    U64 mask=0xc000000000000ULL;
    bool side=(at<U64>(n,0xcd0)&mask)==mask ? sub_0104d50() : (flags>>50)&1;
    sub_019be60(c,side);
}

// @func 0x00114cf0
void BehaviorCover::Aim::OnExit() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    b->DestroyChildBehavior(n);
    if (auto group=at<Coordinator*>(n,0xec0)) group->sub_01e3100((Character*)n,11);
}

// @func 0x00114d30
bool BehaviorCover::Aim::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (b->stop) { b->sub_010dae0(); return true; }
    auto n=b->m_pNpc;
    if (sub_0197c20(cover(n))==7) { b->sub_01132d0(); return true; }
    if (!b->SetCoverMode(n,3,false)) return true;
    auto e=sub_009c740((Character*)n);
    if (!e && !b->forced) { b->sub_0113590(); return true; }
    bool timedOut=true;
    if (e && at<I32>(n,0x5b0)<=started && sub_020d100(e) && !combatFlags(n))
        timedOut=(at<U8>(n,0x494)&2) && frame(n)-started>900;
    if (!(at<U8>(n,0x494)&2)) timedOut&=frame(n)-started>delay;
    if (!b->sub_0113c80(n) && timedOut) {
        if (b->ShouldHide(n)) b->sub_0113550();
        else b->sub_0113590();
        return true;
    }
    if (auto target=sub_009c740((Character*)n)) sub_020fce0(target);
    if (!b->m_pChildBehavior) {
        BehaviorShoot::Params p;
        b->sub_010df00(n);
        b->ChangeChildBehavior(n,new BehaviorShoot(&p));
    }
    at<U8>(n,0x5f1)|=16;
    return true;
}

// @func 0x00114f60
void BehaviorCover::Reload::OnEnter() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    b->sub_010df00(n);
    auto child=(BehaviorCoverReload*)operator new(sizeof(BehaviorCoverReload));
    sub_01107b0(child);
    b->ChangeChildBehavior(n,child);
}

// @func 0x00114fb0
void BehaviorCover::Reload::OnExit() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    if (b->m_pChildBehavior) b->DestroyChildBehavior(n);
    b->sub_0113a10(n);
}

// Status of a child behavior: 3 with status bit 1 set, else 1 [V 0x115031].
static inline I32 childState(const Behavior* p) { return (p->m_status&2) ? 3 : 1; }

// @func 0x00115010
bool BehaviorCover::Reload::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (b->stop) b->sub_010dae0();
    else if (!b->m_pChildBehavior || childState(b->m_pChildBehavior)==3) b->sub_0113590();
    return true;
}

// @func 0x00115080
void BehaviorCover::PickUp::OnEnter() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    auto item=sub_01188d0(n);
    if (!item) return b->sub_0113590();
    I32 frames=300;
    Unk_Vec4 color(_mm_set1_ps(1));
    sub_0037890(n,"Picking up...",&frames,&color);
    at<U8>(n,0xbc0)&=~2;
    BehaviorPickUp::Params p;
    p.m_hObjRec=item->m_pHandle;
    p.m_hObjId=item->field_8c;
    p.m_heldItem=false;
    b->sub_010df00(n);
    b->ChangeChildBehavior(n,new BehaviorPickUp(&p));
}

// @func 0x00115170
void BehaviorCover::PickUp::OnExit() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    if (b->m_pChildBehavior) b->DestroyChildBehavior(n);
    b->sub_0113a10(n);
}

// @func 0x001151d0
bool BehaviorCover::PickUp::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    if (!b->m_pChildBehavior || childState(b->m_pChildBehavior)==3) {
        if (b->stop) b->sub_010dae0();
        else b->sub_0113590();
    }
    return true;
}

// @func 0x00115240
void BehaviorCover::Share::OnEnter() {}

// @func 0x00115250
void BehaviorCover::Share::OnExit() {}

// @func 0x00115260
bool BehaviorCover::Share::vf_30() {
    auto b=(BehaviorCover*)m_pSelf;
    auto n=b->m_pNpc;
    auto c=cover(n);
    I32 mode=sub_0197c20(c);
    extendShare(c);
    bool far=true;
    if (auto player=GetPlayer(0)) {
        auto pos=sub_07dcbe0(player);
        auto d=sub_07dcbe0((Character*)n).m-pos.m;
        far=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d)))>1;
    }
    if (mode!=7 && far) b->sub_0113550();
    return true;
}



// @func 0x001140d0
Unk_BehaviorFsmState* BehaviorCover::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new Idle(d);
}

// @func 0x00114380 sym=_ZN13BehaviorCover4IdleD2Ev
BehaviorCover::Idle::~Idle() {}

// @func 0x00114390 sym=_ZN13BehaviorCover4IdleD0Ev
// Compiler-generated deleting destructor


// @func 0x00114110
Unk_BehaviorFsmState* BehaviorCover::Hide::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new Hide(d);
}

// @func 0x00114670 sym=_ZN13BehaviorCover4HideD2Ev
BehaviorCover::Hide::~Hide() {}

// @func 0x00114680 sym=_ZN13BehaviorCover4HideD0Ev
// Compiler-generated deleting destructor


// @func 0x00114150
Unk_BehaviorFsmState* BehaviorCover::BlindFire::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new BlindFire(d);
}

// @func 0x00114a50 sym=_ZN13BehaviorCover9BlindFireD2Ev
BehaviorCover::BlindFire::~BlindFire() {}

// @func 0x00114a60 sym=_ZN13BehaviorCover9BlindFireD0Ev
// Compiler-generated deleting destructor


// @func 0x001141b0
Unk_BehaviorFsmState* BehaviorCover::Aim::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new Aim(d);
}

// @func 0x00114b30 sym=_ZN13BehaviorCover3AimD2Ev
BehaviorCover::Aim::~Aim() {}

// @func 0x00114b40 sym=_ZN13BehaviorCover3AimD0Ev
// Compiler-generated deleting destructor


// @func 0x00114200
Unk_BehaviorFsmState* BehaviorCover::Reload::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new Reload(d);
}

// @func 0x00114f40 sym=_ZN13BehaviorCover6ReloadD2Ev
BehaviorCover::Reload::~Reload() {}

// @func 0x00114f50 sym=_ZN13BehaviorCover6ReloadD0Ev
// Compiler-generated deleting destructor


// @func 0x00114240
Unk_BehaviorFsmState* BehaviorCover::PickUp::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new PickUp(d);
}

// @func 0x00115060 sym=_ZN13BehaviorCover6PickUpD2Ev
BehaviorCover::PickUp::~PickUp() {}

// @func 0x00115070 sym=_ZN13BehaviorCover6PickUpD0Ev
// Compiler-generated deleting destructor


// @func 0x001142a0
Unk_BehaviorFsmState* BehaviorCover::Share::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    return new Share(d);
}

// @func 0x00115220 sym=_ZN13BehaviorCover5ShareD2Ev
BehaviorCover::Share::~Share() {}

// @func 0x00115230 sym=_ZN13BehaviorCover5ShareD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_1577300;
static Unk_StaticWord g_15772f0(0);
static Unk_StaticWord g_15772f4(150);
static Unk_StaticWord g_15772f8(300);
static Unk_StaticWord g_15772fc(300);

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00115380 sym=_GLOBAL__sub_I_behavior_cover.cpp
struct Unk_Init143 {
    Unk_Init143() {
        const char* name="BehaviorCover";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1577300,(void*)name,type,(Unk_TypeCreateFn)BehaviorCover::TypeFactory,
                    sizeof(BehaviorCover),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1577300,g_1520448);
        sub_00e9700(&g_1577390,BehaviorCover::Idle::StateFactory,"Idle",3);
        sub_00e9700(&g_15773a8,BehaviorCover::Hide::StateFactory,"Hide",3);
        sub_00e9700(&g_15773d8,BehaviorCover::BlindFire::StateFactory,"BlindFire",3);
        sub_00e9700(&g_15773c0,BehaviorCover::Aim::StateFactory,"Aim",3);
        sub_00e9700(&g_15773f0,BehaviorCover::Reload::StateFactory,"Reload",3);
        sub_00e9700(&g_1577408,BehaviorCover::PickUp::StateFactory,"PickUp",3);
        sub_00e9700(&g_1577420,BehaviorCover::Share::StateFactory,"Share",3);
    }
} s_init143;
}  // namespace
