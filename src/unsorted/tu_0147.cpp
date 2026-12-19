// TU 147, 0x01189e0..0x0119e09, 41 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorSearchRegroup [N], vt 0x14828d8 [V]. Field roles inferred.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
#include "unk/behavior-params.h"
extern U32 g_151a1c8;
struct Unk_SearchCoordGroup;
bool sub_01f5ad0(Unk_SearchCoordGroup*,Character*);
bool sub_01f5ba0(Unk_SearchCoordGroup*,Character*);
void sub_01d8230(Unk_SearchCoordGroup*,Character*);
void sub_01d8240(Unk_SearchCoordGroup*,Character*);
U32 sub_01f5cf0(Unk_SearchCoordGroup*,Character*,Character**,bool*,U32);
bool sub_00a4b70(Character*);
bool sub_022ab60(void*,Character*);
static Unk_AiFrame now() {
    Unk_AiFrame f;
    f.m_value=GetContextProcess()->field_b0->m_frame;
    return f;
}
static Unk_SearchKnowledge* searchKnowledge(Unk_Npc* n) {
    return at<Unk_SearchKnowledge*>(at<void*>(n,0xf40),0x118);
}
static Unk_Vec4 localPoint(Unk_Npc* n,const Unk_Vec4& pos) {
    auto p=at<BoundFrame>(n,0xd0).GetParentSpace();
    return UnkQ_InvRotate(p->m_rot.m,pos.m-p->m_pos.m);
}
class BehaviorSearchRegroup : public BehaviorFsm {
public:
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class MoveToRegroup : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~MoveToRegroup() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class SearchAroundRegroup : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~SearchAroundRegroup() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class RegroupDone : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~RegroupDone() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorSearchRegroup() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params();
        Unk_BehaviorId m_typeId,field_04;
        Unk_Vec4 center;
        U32 graph;
    };
    explicit BehaviorSearchRegroup(const void*);
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    void sub_0118de0();
    bool sub_0118f30(Unk_Npc*,const Unk_Vec4&,Character**);
    void sub_0119280();
    void sub_01192a0(Process*);
    void sub_01192e0();
    void sub_0119490();
    void search(Unk_Npc*);
    bool state(const Unk_FsmStateDesc* desc) { return m_fsm.m_pState && at<const Unk_FsmStateDesc*>(m_fsm.m_pState,0x10)==desc; }
    Params params;
    U8 flags;
    Unk_ProcessHandle target;
    I32 started,finished;
};
static_assert(sizeof(BehaviorSearchRegroup)==0xf0,"registered size");
Unk_FsmStateDesc g_1577770;
Unk_FsmStateDesc g_1577788;
Unk_FsmStateDesc g_15777b8;
Unk_FsmStateDesc g_15777a0;


// @func 0x001189e0 sym=_ZN21BehaviorSearchRegroup6ParamsC2Ev
BehaviorSearchRegroup::Params::Params()
    : m_typeId(0xa9bb42dd),field_04(0),center(_mm_setzero_ps()),graph(g_151a1c8) {
    graph=g_151a1c8;
}

// @func 0x00118a10
void* BehaviorSearchRegroup::TypeFactory(void* raw,void* mem) {
    if (!mem) mem=operator new(sizeof(BehaviorSearchRegroup));
    return new(mem) BehaviorSearchRegroup(raw);
}

// @func 0x00118be0 sym=_ZN21BehaviorSearchRegroupC2EPKv
BehaviorSearchRegroup::BehaviorSearchRegroup(const void* raw)
    : BehaviorFsm(0xa9bb42dd) {
    flags&=0xf0;
    target.m_pRec=nullptr;
    target.m_id=0;
    started=0xc0000000;
    finished=0;
    params=*BehaviorPunOptional<Params>(raw,m_typeId);
}

// @func 0x00118d10 sym=_ZN21BehaviorSearchRegroupD2Ev
BehaviorSearchRegroup::~BehaviorSearchRegroup() {}

// @func 0x00118d40 sym=_ZN21BehaviorSearchRegroupD0Ev
// Compiler-generated deleting destructor

// @func 0x00118d80
void BehaviorSearchRegroup::vf_50(Unk_Npc* n) {
    Behavior::vf_50(n);
    flags&=0xf0;
    started=0xc0000000;
    target.m_pRec=nullptr;
    target.m_id=0;
    sub_0118de0();
}

// @func 0x00118de0
void BehaviorSearchRegroup::sub_0118de0() { m_fsm.SetupNextState(&g_1577770,nullptr,0); }

// @func 0x00118e00
void BehaviorSearchRegroup::vf_58(Unk_Npc* n) { Behavior::vf_58(n); }

// @func 0x00118e10
void BehaviorSearchRegroup::vf_60(Unk_Npc* n) {
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
    auto group=at<Unk_SearchCoordGroup*>(n,0xeb8);
    if (!state(&g_1577770) && !state(&g_1577788)) return;
    Character* other=nullptr;
    if (!group || sub_01f5ad0(group,(Character*)n) || !sub_0118f30(n,params.center,&other)) return;
    bool around=sub_01f5ba0(group,(Character*)n);
    sub_01d8230(group,(Character*)n);
    if (!(flags&4) && around) sub_0119280();
    else sub_01192a0(other);
}

// @func 0x00118f30
bool BehaviorSearchRegroup::sub_0118f30(Unk_Npc* n,const Unk_Vec4& center,Character** out) {
    *out=nullptr;
    if (state(&g_1577788) && m_pChildBehavior && (m_pChildBehavior->m_status&2)) return true;
    auto group=at<Unk_SearchCoordGroup*>(n,0xeb8);
    if (!group) return false;
    auto& frame=at<BoundFrame>(n,0xd0);
    auto diff=center.m-frame.GetLocatorWs().m_pos.m;
    if (!(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(diff,diff)))<64)) return false;
    auto knowledge=searchKnowledge(n);
    Character* members[8];
    bool marked[8]={};
    U32 count=sub_01f5cf0(group,(Character*)n,members,marked,8);
    bool preferMarked=false;
    for (U32 i=0;i<count;++i)
        if (members[i] && sub_00a4b70(members[i]) && marked[i]) { preferMarked=true; break; }
    for (U32 i=0;i<count;++i) {
        auto other=members[i];
        if (!other || other==(Character*)n || (preferMarked && !marked[i])) continue;
        auto pos=frame.GetLocatorWs().m_pos;
        auto d=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos.m-pos.m;
        if (_mm_cvtss_f32(UnkV_Dot3(d,d))>100) continue;
        if (sub_022ab60((U8*)knowledge+0x50,other)) {
            *out=other;
            return true;
        }
    }
    return false;
}

// @func 0x00119280
void BehaviorSearchRegroup::sub_0119280() { m_fsm.SetupNextState(&g_15777b8,nullptr,0); }

// @func 0x001192a0
void BehaviorSearchRegroup::sub_01192a0(Process* other) {
    // Q14: both handle words are chosen first and stored once [V 0x1192a0: xor eax; mov ecx, 0].
    decltype(target.m_pRec) rec=nullptr;
    U32 id=0;
    if (other) {
        rec=other->m_pHandle;
        id=other->field_8c;
    }
    target.m_pRec=rec;
    target.m_id=id;
    sub_01192e0();
}

// @func 0x001192e0
void BehaviorSearchRegroup::sub_01192e0() { m_fsm.SetupNextState(&g_15777a0,nullptr,0); }

// @func 0x00119300
void BehaviorSearchRegroup::vf_30(Unk_BehaviorRunner*,void* event) {
    if (at<U32>(event,0)!=0x3a42de3f || state(&g_15777a0)) return;
    auto& h=at<I16>(event,0x428)>0 ? at<Unk_ProcessHandle>(event,0x28) : at<Unk_ProcessHandle>(&g_17697c0,0);
    sub_01192a0(Unk_ProcessFromHandle(h.m_pRec,h.m_id));
}

// @func 0x00119400
void BehaviorSearchRegroup::vf_48() {}

// @func 0x00119490
void BehaviorSearchRegroup::sub_0119490() { m_fsm.SetupNextState(&g_1577788,nullptr,0); }

// @func 0x00119550
void BehaviorSearchRegroup::Idle::OnEnter() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    b->flags|=1;
    b->started=now().m_value;
    // Q14: Reload the behavior after reading the current time.
    auto n=((BehaviorSearchRegroup*)m_pSelf)->m_pNpc;
    sub_0869fc0((Character*)n,-1);
    sub_0229e70(searchKnowledge(n),6,now());
}

// @func 0x001195e0
void BehaviorSearchRegroup::Idle::OnExit() { ((BehaviorSearchRegroup*)m_pSelf)->flags&=~1; }

// @func 0x001195f0
bool BehaviorSearchRegroup::Idle::vf_30() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    if (now().m_value-b->started>150) b->sub_0119490();
    return true;
}

// @func 0x00119660
void BehaviorSearchRegroup::MoveToRegroup::OnEnter() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    b->flags|=2;
    BehaviorSearch::Params p;
    p.m_lookAim=Unk_SearchLookAimMode();
    auto& req=p.field_80;
    req.field_10=localPoint(n,b->params.center);
    req.field_30=1;
    req.field_00_0=0;
    req.field_04=0xbf800000;
    b->sub_010df00(n);
    b->ChangeChildBehavior(n,new BehaviorSearch(&p));
}

// @func 0x001197a0
void BehaviorSearchRegroup::MoveToRegroup::OnExit() { ((BehaviorSearchRegroup*)m_pSelf)->flags&=~2; }

// @func 0x001197b0
bool BehaviorSearchRegroup::MoveToRegroup::vf_30() { return true; }
inline void BehaviorSearchRegroup::search(Unk_Npc* n) {
    BehaviorSearch::Params p;
    p.m_lookAim=Unk_SearchLookAimMode();
    p.field_60=params.center;
    p.field_70=10;
    p.field_58=params.graph;
    p.field_04_0=p.field_04_2=0;
    p.field_04_3=1;
    sub_010df00(n);
    ChangeChildBehavior(n,new BehaviorSearch(&p));
}

// @func 0x001197e0
void BehaviorSearchRegroup::SearchAroundRegroup::OnEnter() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    b->flags|=4;
    b->search(n);
}

// @func 0x001198c0
void BehaviorSearchRegroup::SearchAroundRegroup::OnExit() { ((BehaviorSearchRegroup*)m_pSelf)->flags&=~4; }

// @func 0x001198d0
bool BehaviorSearchRegroup::SearchAroundRegroup::vf_30() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    // The child's state is (status & 3), done when 2 or 3 [V 0x1198fb: and 2, or 1, cmp 3].
    if (!b->m_pChildBehavior) b->search(n);
    else {
        const U32 state=b->m_pChildBehavior->m_status&3;
        if (state==2 || state==3) b->search(n);
    }
    return true;
}

// @func 0x001199f0
void BehaviorSearchRegroup::RegroupDone::OnEnter() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    b->flags=(b->flags&~16)|8;
    b->finished=0xc0000000;
    Unk_Vec4 point;
    if (auto other=Unk_ProcessFromHandleNoMark(b->target.m_pRec,b->target.m_id))
        point=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
    else {
        auto& frame=at<BoundFrame>(n,0xd0);
        auto pos=frame.GetLocatorWs().m_pos;
        point=pos.m+UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    }
    b->sub_010df00(n);
    BehaviorTurnToFace::Params p;
    p.field_04=1;
    p.field_10=localPoint(n,point);
    b->ChangeChildBehavior(n,new BehaviorTurnToFace(&p));
    sub_0229e70(searchKnowledge(n),6,now());
}

// @func 0x00119c40
void BehaviorSearchRegroup::RegroupDone::OnExit() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    b->flags&=~8;
    sub_086a760((Unk_NavCharacter*)n);
}

// @func 0x00119c60
bool BehaviorSearchRegroup::RegroupDone::vf_30() {
    auto b=(BehaviorSearchRegroup*)m_pSelf;
    auto n=b->m_pNpc;
    // 2-bit child status: 2 and 3 are the finished values (as finished() in skill-fsm.h) [V 0x119c7e].
    if (b->m_pChildBehavior) {
        U32 status=b->m_pChildBehavior->m_status&3;
        if (!(status==2 || status==3)) return true;
    }
    if (b->finished<0) b->finished=now().m_value;
    if (!(b->flags&16) && now().m_value-b->finished>150) {
        if (auto group=at<Unk_SearchCoordGroup*>(n,0xeb8)) {
            sub_01d8240(group,(Character*)n);
            b->flags|=16;
        }
    }
    return true;
}



// @func 0x00119410
Unk_BehaviorFsmState* BehaviorSearchRegroup::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Idle* s = new Idle;
    s->m_pDesc = d;
    return s;
}

// @func 0x00119530 sym=_ZN21BehaviorSearchRegroup4IdleD2Ev
BehaviorSearchRegroup::Idle::~Idle() {}

// @func 0x00119540 sym=_ZN21BehaviorSearchRegroup4IdleD0Ev
// Compiler-generated deleting destructor


// @func 0x00119450
Unk_BehaviorFsmState* BehaviorSearchRegroup::MoveToRegroup::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    MoveToRegroup* s = new MoveToRegroup;
    s->m_pDesc = d;
    return s;
}

// @func 0x00119640 sym=_ZN21BehaviorSearchRegroup13MoveToRegroupD2Ev
BehaviorSearchRegroup::MoveToRegroup::~MoveToRegroup() {}

// @func 0x00119650 sym=_ZN21BehaviorSearchRegroup13MoveToRegroupD0Ev
// Compiler-generated deleting destructor


// @func 0x001194b0
Unk_BehaviorFsmState* BehaviorSearchRegroup::SearchAroundRegroup::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    SearchAroundRegroup* s = new SearchAroundRegroup;
    s->m_pDesc = d;
    return s;
}

// @func 0x001197c0 sym=_ZN21BehaviorSearchRegroup19SearchAroundRegroupD2Ev
BehaviorSearchRegroup::SearchAroundRegroup::~SearchAroundRegroup() {}

// @func 0x001197d0 sym=_ZN21BehaviorSearchRegroup19SearchAroundRegroupD0Ev
// Compiler-generated deleting destructor


// @func 0x001194f0
Unk_BehaviorFsmState* BehaviorSearchRegroup::RegroupDone::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    RegroupDone* s = new RegroupDone;
    s->m_pDesc = d;
    return s;
}

// @func 0x001199d0 sym=_ZN21BehaviorSearchRegroup11RegroupDoneD2Ev
BehaviorSearchRegroup::RegroupDone::~RegroupDone() {}

// @func 0x001199e0 sym=_ZN21BehaviorSearchRegroup11RegroupDoneD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_15776e0;
static Unk_StaticWord g_15776d0(0);
static Unk_StaticWord g_15776d4(150);
static Unk_StaticWord g_15776d8(300);
static Unk_StaticWord g_15776dc(300);

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00119cf0 sym=_GLOBAL__sub_I_tu_0147.cpp
struct Unk_Init147 {
    Unk_Init147() {
        const char* name="BehaviorSearchRegroup";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_15776e0,(void*)name,type,(Unk_TypeCreateFn)BehaviorSearchRegroup::TypeFactory,
                    sizeof(BehaviorSearchRegroup),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15776e0,g_1520448);
        sub_00e9700(&g_1577770,BehaviorSearchRegroup::Idle::StateFactory,"Idle",3);
        sub_00e9700(&g_1577788,BehaviorSearchRegroup::MoveToRegroup::StateFactory,"MoveToRegroup",3);
        sub_00e9700(&g_15777b8,BehaviorSearchRegroup::SearchAroundRegroup::StateFactory,"SearchAroundRegroup",3);
        sub_00e9700(&g_15777a0,BehaviorSearchRegroup::RegroupDone::StateFactory,"RegroupDone",2);
    }
} s_init147;
}  // namespace
