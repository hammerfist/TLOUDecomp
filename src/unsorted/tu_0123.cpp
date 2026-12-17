// TU 123, 0x01091e0..0x010a03a, 44 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorInfectedListen [N], vt 0x1481200 [V]. Field roles inferred.
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
#include "unk/behavior-params.h"

static_assert(sizeof(BehaviorInfectedListen)==0x100,"registered size");
Unk_FsmStateDesc g_1576598;
Unk_FsmStateDesc g_15765b0;
Unk_FsmStateDesc g_15765c8;

// @func 0x001091e0 sym=_ZN22BehaviorInfectedListen6ParamsC2Ev
BehaviorInfectedListen::Params::Params()
    : m_typeId(0x21aed58)
{
    // Q14: the zero stores run in address order, so +0x10..+0x29 merge into one 26-byte clear
    // (two overlapping vmovups at 0x1091ea / 0x1091ef).
    m_pos.v[0]=0.0f;
    m_pos.v[1]=0.0f;
    m_pos.v[2]=0.0f;
    m_pos.v[3]=0.0f;
    field_20=0;
    field_24=0;
    field_28=false;
    field_29=false;
}

// @func 0x00109200
void* BehaviorInfectedListen::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorInfectedListen));
    return new(mem) BehaviorInfectedListen(raw);
}

// @func 0x00109240 sym=_ZN22BehaviorInfectedListenC2EPKv
BehaviorInfectedListen::BehaviorInfectedListen(const void* raw) : BehaviorFsm(0x21aed58),wait(0),pos(_mm_setzero_ps()),flags(0)
{
    auto p=BehaviorPunRequired<Params>(raw,m_typeId);
    params.m_typeId=p->m_typeId;
    params.m_pos=p->m_pos;
    params.field_20=p->field_20;
    params.field_24=p->field_24;
    params.field_28=p->field_28;
    params.field_29=p->field_29;
}

// @func 0x00109380
void BehaviorInfectedListen::vf_50(Unk_Npc* n)
{
    auto self=m_pNpc;
    Behavior::vf_50(self);
    flags&=~3;
    auto& frame=at<BoundFrame>(self,0xd0);
    auto origin=frame.GetLocatorWs().m_pos;
    auto q=frame.GetLocatorWs().m_rot.m;
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto xz=_mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y));
    auto forward=_mm_unpackhi_ps(xz,y*z-w*x);
    pos.m=origin.m+((forward+forward)+_mm_setr_ps(0,0,1,0));
    if (auto target=sub_0136ea0(self,true)) {
        flags|=2;
        pos=sub_020b6c0(target,sub_020cc60(target));
        if (sub_01371d0(target)) {
            Unk_BoxedValue who={at<U32>(n,0xa8),0,3},empty[3]={};
            sub_0777390(&g_1642b90,0xaa65cb63,&who,&empty[0],&empty[1],&empty[2]);
        }
    } else if (at<U8>(&params,0x29)) pos.m=_mm_loadu_ps(params.m_pos.v);
    m_fsm.SetupNextState(&g_1576598,nullptr,0);
}

// @func 0x00109570
void BehaviorInfectedListen::sub_0109570() { m_fsm.SetupNextState(&g_1576598,nullptr,0); }

// @func 0x00109590
void BehaviorInfectedListen::vf_60(Unk_Npc*)
{
    if (flags&1) sub_010dae0();
    else {
        m_fsm.sub_0c02960();
        if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
    }
}

// @func 0x001095e0
void BehaviorInfectedListen::vf_30(Unk_BehaviorRunner*,void* e)
{
    if (*(U32*)e==0x693a259d) flags|=1;
}

// @func 0x001095f0
void BehaviorInfectedListen::vf_58(Unk_Npc* n) { Behavior::vf_58(n); }

// @func 0x00109600
void BehaviorInfectedListen::vf_48() {}

// @func 0x00109690
void BehaviorInfectedListen::sub_0109690() { m_fsm.SetupNextState(&g_15765b0,nullptr,0); }

// @func 0x001096f0
void BehaviorInfectedListen::sub_01096f0() { m_fsm.SetupNextState(&g_15765c8,nullptr,0); }

// @func 0x00109710 sym=_ZN22BehaviorInfectedListenD2Ev
BehaviorInfectedListen::~BehaviorInfectedListen() {}

// @func 0x00109740 sym=_ZN22BehaviorInfectedListenD0Ev
// Compiler-generated deleting destructor

// @func 0x00109780
void BehaviorFsm::vf_10()
{
    U32 s=vf_80();
    m_fsm.InitRaw(this,s<0x20?0x20:s,0);
}

// @func 0x001097c0
void BehaviorFsm::vf_18(I64 delta,char* lo,char* hi)
{
    m_fsm.sub_0c028a0(delta,lo,hi);
    auto npc=(char*)m_pNpc;
    if (npc && npc>=lo && npc<hi) m_pNpc=(Unk_Npc*)(npc+delta);
    Behavior::vf_18(delta,lo,hi);
}

// @func 0x00109820
void BehaviorFsm::vf_40() {}

// @func 0x00109830
void BehaviorFsm::vf_70(Unk_Npc* n) { m_pNpc=n; vf_50(n); }

// @func 0x00109840
void BehaviorFsm::vf_78(Unk_Npc* n)
{
    vf_58(n);
    if (m_fsm.m_pState) {
        m_fsm.sub_0c026f0();
        m_fsm.m_pNextState=nullptr;
    }
}

// @func 0x00109870
U32 BehaviorFsm::vf_80() { return 0x20; }

// @func 0x00109880
void BehaviorFsm::vf_88() {}

// @func 0x00109890 sym=_ZN11BehaviorFsmD1Ev
// Inline in unk/behavior.h (emitted here with the vtable).

// @func 0x001098c0 sym=_ZN11BehaviorFsmD0Ev
// Compiler-generated deleting destructor

// @func 0x00109900 sym=_ZN22Unk_BehaviorFsmMachineD1Ev
// Inline in unk/behavior.h (emitted here with the vtable).

// @func 0x00109910 sym=_ZN22Unk_BehaviorFsmMachineD0Ev
// Compiler-generated deleting destructor

// @func 0x00109950
void BehaviorInfectedListen::Listen::OnEnter()
{
    auto p=(BehaviorInfectedListen*)m_pSelf;
    auto n=p->m_pNpc;
    sub_0869fc0((Character*)n,-1.f);
    sub_0135bc0(n,"listen");
    sub_086aa70((Unk_NavCharacter*)n,&p->pos,0);
    at<U8>(n,0x452c)|=0x80;
    BehaviorSurprise::Params args;
    args.point=p->pos;
    args.mode=0;
    args.field_24=p->params.field_24;
    args.field_28=p->params.field_28;
    p->sub_010df00(n);
    p->ChangeChildBehavior(n,new BehaviorSurprise(&args));
}

// @func 0x00109a20
void BehaviorInfectedListen::Listen::OnExit()
{
    auto self=m_pSelf;   // read once: not reloaded after the call (0x109a4a)
    auto n=self->m_pNpc;
    at<U16>(n,0x452c)&=0xff7f;
    sub_0135bc0(n,"no-change");
    self->DestroyChildBehavior(n);
}

// @func 0x00109a60
void Unk_BehaviorFsmState::LatchStartTime()
{
    const char* file="../../shared/src\\ndlib/util/finite-state-machine.h";
    auto p=m_pSelf;
    RECON_ASSERT(p,"pSelf",file,"LatchStartTime",0x61);
    auto clock=at<void*>(p->m_pNpc,0xb0);
    RECON_ASSERT(clock,"pClock",file,"LatchStartTime",0x63);
    m_startTime=at<I32>(clock,0x10);
}

// @func 0x00109b00
bool BehaviorInfectedListen::Listen::vf_30()
{
    auto p=(BehaviorInfectedListen*)m_pSelf;
    auto child=p->m_pChildBehavior;
    // No child counts as complete (3); failed (2) or complete (3) ends the state (0x109b18-0x109b21).
    const U32 status=child ? child->m_status : 3;
    if (status==3 || status==2) {
        if (p->flags&2) p->sub_0109690();
        else p->sub_010dae0();
    } else {
        auto n=p->m_pNpc;
        if (at<U32>(n,0x44fc)==0xc0000000) {
            Unk_ProcessFrames frames;
            frames.m_value=I32(at<float>((void*)sub_0133640((Character*)n),0x3c)*300.f);
            if (p->sub_010e5a0(n,&frames)) {
                at<U8>(n,0x452c)&=0x7f;
                sub_0137310(n,true);
            }
        }
    }
    return true;
}

// @func 0x00109be0
void BehaviorInfectedListen::Move::OnEnter()
{
    auto p=(BehaviorInfectedListen*)m_pSelf;
    auto n=p->m_pNpc;
    if (!slot<bool>(slot<void*>(n,0x370),0xd8)) sub_0132e00(0xd38de7e6,(Character*)n,0x9dd0f896);
    p->flags&=~2;
    BehaviorMoveTo::Params args(0);
    auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
    args.m_pos.m=UnkQ_InvRotate(loc->m_rot.m,p->pos.m-loc->m_pos.m);
    args.field_44=args.field_48=-1.f;
    args.field_4c=p->params.field_20;
    args.m_lookAim=Unk_LookAimMode_1494ef8();
    p->sub_010df00(n);
    p->ChangeChildBehavior(n,new BehaviorMoveTo(&args));
}

// @func 0x00109d70
void BehaviorInfectedListen::Move::OnExit() { m_pSelf->DestroyChildBehavior(m_pSelf->m_pNpc); }

// @func 0x00109d80
bool BehaviorInfectedListen::Move::vf_30()
{
    auto p=(BehaviorInfectedListen*)m_pSelf;
    auto n=p->m_pNpc;
    auto child=p->m_pChildBehavior;
    if (at<I32>(at<void*>(n,0xb0),0x10)-m_startTime>=p->wait &&
        !slot<bool>(slot<void*>(at<void*>(n,0x610),0x38),0x1f0)) {
        auto settings=(void*)sub_0133640((Character*)n);
        p->wait=I32(sub_0104ae0(at<float>(settings,0x58),at<float>(settings,0x5c))*300.f);
        p->sub_01096f0();
    } else {
        // No child counts as complete (3); failed (2) or complete (3) (0x109dd0-0x109dda).
        const U32 status=child ? child->m_status : 3;
        if (status==3 || status==2) p->sub_0109570();
    }
    return true;
}

// @func 0x00109e60
void BehaviorInfectedListen::Pause::OnEnter()
{
    auto p=m_pSelf;
    auto n=p->m_pNpc;
    BehaviorInfectedCanvass::Params args;
    args.other=sub_086a310((Unk_NavCharacter*)n);
    args.duration=1.f;
    args.flags=(args.flags&1)|2;
    p->sub_010df00(n);
    p->ChangeChildBehavior(n,new BehaviorInfectedCanvass(&args));
}

// @func 0x00109ef0
void BehaviorInfectedListen::Pause::OnExit() { m_pSelf->DestroyChildBehavior(m_pSelf->m_pNpc); }

// @func 0x00109f00
bool BehaviorInfectedListen::Pause::vf_30()
{
    auto child=m_pSelf->m_pChildBehavior;
    // No child counts as complete (3); the status is then tested for failed (2) or complete (3):
    // 0x109f0d-0x109f19 computes (status & 2) | 1 == 3.
    const U32 status=child ? child->m_status : 3;
    if (status==3 || status==2) m_pSelf->m_fsm.SetupNextState(&g_15765b0,nullptr,0);
    return true;
}


// @func 0x00109610
Unk_BehaviorFsmState* BehaviorInfectedListen::Listen::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Listen* s = new Listen;
    s->m_pDesc = d;
    return s;
}

// @func 0x00109930 sym=_ZN22BehaviorInfectedListen6ListenD2Ev
BehaviorInfectedListen::Listen::~Listen() {}

// @func 0x00109940 sym=_ZN22BehaviorInfectedListen6ListenD0Ev
// Compiler-generated deleting destructor


// @func 0x00109650
Unk_BehaviorFsmState* BehaviorInfectedListen::Move::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Move* s = new Move;
    s->m_pDesc = d;
    return s;
}

// @func 0x00109bc0 sym=_ZN22BehaviorInfectedListen4MoveD2Ev
BehaviorInfectedListen::Move::~Move() {}

// @func 0x00109bd0 sym=_ZN22BehaviorInfectedListen4MoveD0Ev
// Compiler-generated deleting destructor


// @func 0x001096b0
Unk_BehaviorFsmState* BehaviorInfectedListen::Pause::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Pause* s = new Pause;
    s->m_pDesc = d;
    return s;
}

// @func 0x00109e40 sym=_ZN22BehaviorInfectedListen5PauseD2Ev
BehaviorInfectedListen::Pause::~Pause() {}

// @func 0x00109e50 sym=_ZN22BehaviorInfectedListen5PauseD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_1576508;
U32 g_15764f8[4];

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00109f40 sym=_GLOBAL__sub_I_tu_0123.cpp
struct Unk_Init123 {
    Unk_Init123() {
        g_15764f8[0]=0;
        g_15764f8[1]=150;
        g_15764f8[2]=g_15764f8[3]=300;
        const char* name="BehaviorInfectedListen";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576508,(void*)name,type,(Unk_TypeCreateFn)BehaviorInfectedListen::TypeFactory,
                    sizeof(BehaviorInfectedListen),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576508,g_1520448);
        sub_00e9700(&g_1576598,BehaviorInfectedListen::Listen::StateFactory,"Listen",3);
        sub_00e9700(&g_15765b0,BehaviorInfectedListen::Move::StateFactory,"Move",3);
        sub_00e9700(&g_15765c8,BehaviorInfectedListen::Pause::StateFactory,"Pause",3);
    }
} s_init123;
}  // namespace
