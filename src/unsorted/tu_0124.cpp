// TU 124, 0x010a040..0x010aabb, 28 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorShootStationary [N], vt 0x1481440 [V]. Field roles inferred.
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;

class BehaviorShootStationary : public BehaviorFsm {
public:
    class TurnToFace : public Unk_BehaviorFsmState {
    public:
        TurnToFace(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor after the vptr [V 0x10a655]
        ~TurnToFace() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class Idle : public Unk_BehaviorFsmState {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor after the vptr [V 0x10a6b5]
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
static_assert(sizeof(BehaviorShootStationary)==0xb8,"registered size");
Unk_FsmStateDesc g_1576680;
Unk_FsmStateDesc g_1576698;

// @func 0x0010a040 sym=_ZN23BehaviorShootStationary6ParamsC2Eiiib
BehaviorShootStationary::Params::Params(I32 m,I32,I32 l,bool flag)
    : m_typeId(0xf2228b02),mode(m),limit(l),field_0c(flag),field_0d(false),a(0),c(12) {}

// @func 0x0010a070
void* BehaviorShootStationary::TypeFactory(void* raw,void* mem)
{
    // Q14: one construction per branch; the original inlines the constructor twice [V 0x10a089, 0x10a143].
    if (mem) return new(mem) BehaviorShootStationary(raw);
    return new BehaviorShootStationary(raw);
}

// @func 0x0010a250 sym=_ZN23BehaviorShootStationaryC2EPKv
BehaviorShootStationary::BehaviorShootStationary(const void* raw) : BehaviorFsm(0xf2228b02),params(1,0,-1,false),initial(0),last(0)
{
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) params=*p;
}

// @func 0x0010a360
void BehaviorShootStationary::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    initial=at<U32>(n,0x5ac);
    if (auto entity=sub_009c740((Character*)n)) sub_086a680((Unk_NavCharacter*)n,sub_020cc60(entity));
    {
        Unk_LookAimMode_1494eb0 mode;
        sub_00ac0f0((Character*)n,"",0,"",&mode,1,-1.f);
    }
    sub_086a1d0((Character*)n,params.mode,-1);
    last=0xc0000000;
    sub_0869fc0((Character*)n,0.f);
    m_fsm.SetupNextState(&g_1576698,nullptr,0);
}

// @func 0x0010a450
void BehaviorShootStationary::sub_010a450() { m_fsm.SetupNextState(&g_1576698,nullptr,0); }

// @func 0x0010a470
void BehaviorShootStationary::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    slot<void>(at<void*>(n,0xf60),0x60);
    sub_00c0d00((Character*)n,"",0,"",1);
}

// @func 0x0010a4b0
void BehaviorShootStationary::sub_010a4b0(Unk_Npc* n)
{
    auto c=(Character*)n;
    if (auto entity=sub_009c740(c)) {
        // Q14: the two intermediate results are named so they take the upper stack slots, as in the original [V 0x10a4d7].
        auto ref=sub_020cc60(entity);
        auto loc=sub_020b6c0(entity,ref);
        auto pos=sub_02118a0(entity,loc);
        sub_086b4c0(c,"",0,"",&pos,0);
        if (sub_00b1200(c,pos)) last=at<I32>(at<void*>(n,0xb0),0x10);
    }
}

// @func 0x0010a560
bool BehaviorShootStationary::sub_010a560(Unk_Npc* n)
{
    auto c=slot<void*>(at<void*>(n,0x610),0x48);
    return slot<bool>(c,0xb8) || at<I32>(at<void*>(n,0xb0),0x10)<=last;
}

// @func 0x0010a5b0
void BehaviorShootStationary::vf_60(Unk_Npc* n)
{
    sub_010a4b0(n);
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
}

// @func 0x0010a5f0
void BehaviorShootStationary::vf_30(Unk_BehaviorRunner* n,void* e)
{
    if (*(U32*)e==0xb4c8b7ad) {
        at<U32>(e,0x18)=at<U32>(n,0x5ac)-initial;
        at<U32>(e,0x24)=3;
    }
}

// @func 0x0010a610
U32 BehaviorShootStationary::sub_010a610(Unk_Npc* n) { return at<U32>(n,0x5ac)-initial; }

// @func 0x0010a620
void BehaviorShootStationary::vf_48() {}

// @func 0x0010a670
void BehaviorShootStationary::sub_010a670() { m_fsm.SetupNextState(&g_1576680,nullptr,0); }

// @func 0x0010a6d0 sym=_ZN23BehaviorShootStationaryD2Ev
BehaviorShootStationary::~BehaviorShootStationary() {}

// @func 0x0010a700 sym=_ZN23BehaviorShootStationaryD0Ev
// Compiler-generated deleting destructor

// @func 0x0010a760
void BehaviorShootStationary::TurnToFace::OnEnter()
{
    auto p=m_pSelf;
    auto n=p->m_pNpc;
    p->sub_010df00(n);
    BehaviorTurnToFace::Params args;
    args.field_04=1;
    args.field_10=sub_086b590((Character*)n);
    p->ChangeChildBehavior(n,new BehaviorTurnToFace(&args));
}

// @func 0x0010a7f0
void Unk_BehaviorFsmState::OnExit() {}

// @func 0x0010a800
bool BehaviorShootStationary::TurnToFace::vf_30()
{
    // Q14: child failed (2) or completed (3); for the 2-bit field this equals m_status&2, written
    // in the original's ((s&2)|1)==3 form [V 0x10a808].
    if ((m_pSelf->m_pChildBehavior->m_status|1)==3) m_pSelf->m_fsm.SetupNextState(&g_1576698,nullptr,0);
    return true;
}

// @func 0x0010a860
void BehaviorShootStationary::Idle::OnEnter()
{
    auto p=(BehaviorShootStationary*)m_pSelf;
    auto n=p->m_pNpc;
    BehaviorShoot::Params args;
    args.field_06=p->params.field_0d;
    p->sub_010df00(n);
    p->ChangeChildBehavior(n,new BehaviorShoot(&args));
}

// @func 0x0010a8d0
void BehaviorShootStationary::Idle::OnExit() { m_pSelf->DestroyChildBehavior(m_pSelf->m_pNpc); }

// @func 0x0010a8e0
bool BehaviorShootStationary::Idle::vf_30()
{
    auto p=(BehaviorShootStationary*)m_pSelf;
    auto n=p->m_pNpc;
    if (p->params.limit>=0 && p->sub_010a610(n)>=U32(p->params.limit)) {
        p->sub_010dae0();
        return true;
    }
    auto info=at<void*>(at<void*>(n,0x600),0x10);
    if (info && (at<U64>(info,0x10)==g_1512b58 || at<U64>(info,0x10)==g_1512b60))
        sub_0869fc0((Character*)n,-1.f);
    else if (!sub_086b7d0((Unk_NavCharacter*)n) && !slot<bool>(n,0x9b0,0) &&
             sub_009c740((Character*)n) && !p->sub_010a560(n))
        p->sub_010a670();
    return true;
}


// @func 0x0010a630
Unk_BehaviorFsmState* BehaviorShootStationary::TurnToFace::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    TurnToFace* s = new TurnToFace;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010a740 sym=_ZN23BehaviorShootStationary10TurnToFaceD2Ev
BehaviorShootStationary::TurnToFace::~TurnToFace() {}

// @func 0x0010a750 sym=_ZN23BehaviorShootStationary10TurnToFaceD0Ev
// Compiler-generated deleting destructor


// @func 0x0010a690
Unk_BehaviorFsmState* BehaviorShootStationary::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Idle* s = new Idle;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010a840 sym=_ZN23BehaviorShootStationary4IdleD2Ev
BehaviorShootStationary::Idle::~Idle() {}

// @func 0x0010a850 sym=_ZN23BehaviorShootStationary4IdleD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_15765f0;
U32 g_15765e0[4];

// @func 0x0010a9e0 sym=_GLOBAL__sub_I_tu_0124.cpp
static struct Unk_Init124 {
    Unk_Init124() {
        g_15765e0[0]=0;
        g_15765e0[1]=150;
        g_15765e0[2]=g_15765e0[3]=300;
        const char* name="BehaviorShootStationary";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_15765f0,(void*)name,type,(Unk_TypeCreateFn)BehaviorShootStationary::TypeFactory,
                    sizeof(BehaviorShootStationary),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15765f0,g_1520448);
        sub_00e9700(&g_1576680,BehaviorShootStationary::TurnToFace::StateFactory,"TurnToFace",3);
        sub_00e9700(&g_1576698,BehaviorShootStationary::Idle::StateFactory,"Idle",3);
    }
} s_init124;
