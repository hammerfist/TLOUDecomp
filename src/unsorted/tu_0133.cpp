// TU 133, 0x010f220..0x011076a, 33 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorSolveTrafficJam [N], vt 0x1481ba8 [V]. Field roles inferred.
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
#include "unk/behavior-params.h"
#include "unk/nav.h"
struct Unk_SearchCoordGroup;
void sub_01e7360(Unk_SearchCoordGroup*,Character*,Character*);
static Unk_AiFrame now() {
    Unk_AiFrame f;
    f.m_value=GetContextProcess()->field_b0->m_frame;
    return f;
}
static Unk_SearchKnowledge* knowledge(Unk_Npc* n) { return Unk_NpcSearchKnowledge((Character*)n); }
static float dot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
static __m128 unit(__m128 v) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps()); }
static __m128 cross(__m128 a,__m128 b) {
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
class BehaviorSolveTrafficJam::Idle : public Unk_BehaviorFsmState {
    public:
        // Descriptor stored after the vptr [V 0x10f9c8].
        explicit Idle(const Unk_FsmStateDesc* d) { m_pDesc=d; }
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
class BehaviorSolveTrafficJam::FindAvoidDirection : public Unk_BehaviorFsmState {
    public:
        // Descriptor stored after the vptr [V 0x10f9c8].
        explicit FindAvoidDirection(const Unk_FsmStateDesc* d) { m_pDesc=d; }
        ~FindAvoidDirection() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
class BehaviorSolveTrafficJam::Move : public Unk_BehaviorFsmState {
    public:
        // Descriptor stored after the vptr [V 0x10f9c8].
        explicit Move(const Unk_FsmStateDesc* d) { m_pDesc=d; }
        ~Move() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
static_assert(sizeof(BehaviorSolveTrafficJam)==0x150,"registered size");
Unk_FsmStateDesc g_1576d58;
Unk_FsmStateDesc g_1576d70;
Unk_FsmStateDesc g_1576d88;


// @func 0x0010f220 sym=_ZN23BehaviorSolveTrafficJam6ParamsC2Ev
BehaviorSolveTrafficJam::Params::Params() : m_typeId(0xaaf21323) {
    m_hObj.m_pRec=nullptr;
    m_hObj.m_id=0;
    m_lookAim=Unk_LookAimMode_1494ef8();
}

// @func 0x0010f290
void* BehaviorSolveTrafficJam::TypeFactory(void* raw,void* mem) {
    if (!mem) mem=operator new(sizeof(BehaviorSolveTrafficJam));
    return new(mem) BehaviorSolveTrafficJam(raw);
}

// @func 0x0010f2d0 sym=_ZN23BehaviorSolveTrafficJamC2EPKv
BehaviorSolveTrafficJam::BehaviorSolveTrafficJam(const void* raw)
    : BehaviorFsm(0xaaf21323),started(0xc0000000),stopped(0),deadline(0) {
    flags&=~7;
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}

// @func 0x0010f430 sym=_ZN23BehaviorSolveTrafficJamD2Ev
BehaviorSolveTrafficJam::~BehaviorSolveTrafficJam() {}

// @func 0x0010f480 sym=_ZN23BehaviorSolveTrafficJamD0Ev
// Compiler-generated deleting destructor

// @func 0x0010f4d0
void BehaviorSolveTrafficJam::vf_50(Unk_Npc* n) {
    Behavior::vf_50(n);
    flags&=~31;
    first=second=origin=goal=Unk_Vec4(_mm_setzero_ps());
    started=stopped=0xc0000000;
    at<U8>(n,0xcd5)|=32;
    at<float>(n,0x12e0)=2;
    if (auto sk=knowledge(n)) at<U8>(sk,4)|=8;
    sub_010f560();
}

// @func 0x0010f560
void BehaviorSolveTrafficJam::sub_010f560() { m_fsm.SetupNextState(&g_1576d58,nullptr,0); }

// @func 0x0010f580
void BehaviorSolveTrafficJam::vf_58(Unk_Npc* n) {
    Behavior::vf_58(n);
    if (auto sk=knowledge(n)) at<U8>(sk,4)&=~8;
    at<U8>(n,0xcd5)&=~32;
    at<float>(n,0x12e0)=4;
}

// @func 0x0010f5c0
void BehaviorSolveTrafficJam::vf_60(Unk_Npc*) {
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
}

// @func 0x0010f5f0
void BehaviorSolveTrafficJam::vf_30(Unk_BehaviorRunner*,void* evt) {
    if (at<U32>(evt,0)!=0xc01b31af) return;
    auto& arg=at<I16>(evt,0x428)>0 ? at<BoxedValue>(evt,0x28) : at<BoxedValue>(&g_17697c0,0);
    sub_010f7d0((const Unk_PathWaypoints*)arg.GetPointer());
}
static bool valid(const Unk_PathWaypoints& path) {
    return path.m_count>0 && path.m_count<=Unk_PathWaypoints::kMaxCount;
}
static __m128 direction(const Unk_PathWaypoints& path) {
    auto v=path.m_points[1].m-path.m_points[0].m;
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,1,0,0));
}

// @func 0x0010f7d0
void BehaviorSolveTrafficJam::sub_010f7d0(const Unk_PathWaypoints* path) {
    if (!path || !(flags&2) || !valid(*path)) return;
    auto n=m_pNpc;
    at<BoundFrame>(n,0xd0).GetParentSpace();
    if (!valid(*path)) return;
    auto& saved=at<Unk_PathWaypoints>(knowledge(n),0xd30);
    if (valid(saved) && dot(direction(saved),direction(*path))<0) reversed=true;
    else saved=*path;
}

// @func 0x0010f990
void BehaviorSolveTrafficJam::vf_48() {}

// @func 0x0010fa20
void BehaviorSolveTrafficJam::sub_010fa20() { m_fsm.SetupNextState(&g_1576d70,nullptr,0); }

// @func 0x0010fa80
void BehaviorSolveTrafficJam::sub_010fa80() { m_fsm.SetupNextState(&g_1576d88,nullptr,0); }

// @func 0x0010fac0
void BehaviorSolveTrafficJam::Idle::OnEnter() {
    auto b=(BehaviorSolveTrafficJam*)m_pSelf;
    b->flags|=1;
    b->started=now().m_value;
    auto n=((BehaviorSolveTrafficJam*)m_pSelf)->m_pNpc;   // [V] m_pSelf reloaded (0x10faf6)
    sub_0869fc0((Character*)n,-1);
    sub_0229e70(knowledge(n),2,now());
}

// @func 0x0010fb50
void BehaviorSolveTrafficJam::Idle::OnExit() { ((BehaviorSolveTrafficJam*)m_pSelf)->flags&=~1; }

// @func 0x0010fb60
bool BehaviorSolveTrafficJam::Idle::vf_30() {
    auto b=(BehaviorSolveTrafficJam*)m_pSelf;
    if (now().m_value-b->started>150) b->sub_010fa20();
    return true;
}

// @func 0x0010fbd0
void BehaviorSolveTrafficJam::FindAvoidDirection::OnEnter() { ((BehaviorSolveTrafficJam*)m_pSelf)->flags|=4; }

// @func 0x0010fbe0
void BehaviorSolveTrafficJam::FindAvoidDirection::OnExit() { ((BehaviorSolveTrafficJam*)m_pSelf)->flags&=~4; }
static Process* blocker(BehaviorSolveTrafficJam* b) {
    auto& h=b->params.m_hObj;
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
static Unk_Vec4 local(BoundFrame& f,__m128 pos) {
    auto parent=f.GetParentSpace();
    return UnkQ_InvRotate(parent->m_rot.m,pos-parent->m_pos.m);
}
static bool chooseSide(BehaviorSolveTrafficJam* b) {
    auto n=b->m_pNpc;
    auto other=blocker(b);
    if (!other) return false;
    auto& path=at<Unk_PathWaypoints>(at<void*>(other,0x600),0x440);
    if (!valid(path) || path.m_count<2) return false;
    b->first=path.m_points[0];
    b->second=path.m_points[1];
    auto& frame=at<BoundFrame>(n,0xd0);
    auto radial=unit(frame.GetLocatorWs().m_pos.m-b->first.m);
    auto dir=unit(b->second.m-b->first.m);
    auto side=cross(radial,_mm_setr_ps(0,1,0,0));
    auto opposite=_mm_setzero_ps()-side;
    bool reverse=dot(dir,opposite)>dot(dir,side);
    auto a=(reverse ? side : opposite)+frame.GetLocatorWs().m_pos.m;
    auto c=(reverse ? opposite : side)+frame.GetLocatorWs().m_pos.m;
    auto goal=local(frame,a);
    auto alternate=local(frame,c);
    auto nav=sub_08681a0((Character*)n);
    Unk_Vec4 origin=at<Unk_Vec4>(n,0x110);
    if (!nav->sub_089f670(origin,goal)) {
        origin=at<Unk_Vec4>(n,0x110);
        if (!nav->sub_089f670(origin,alternate)) return false;
        goal=alternate;
    }
    b->origin=at<Unk_Vec4>(n,0x110);
    b->goal=goal;
    return true;
}

// @func 0x0010fbf0
bool BehaviorSolveTrafficJam::FindAvoidDirection::vf_30() {
    auto b=(BehaviorSolveTrafficJam*)m_pSelf;
    if (chooseSide(b)) {
        b->flags|=8;
        b->sub_010fa80();
    } else {
        b->flags&=~8;
        b->sub_010dae0();
    }
    return true;
}

// @func 0x001100b0
void BehaviorSolveTrafficJam::Move::OnEnter() {
    auto b=(BehaviorSolveTrafficJam*)m_pSelf;
    b->flags=(b->flags&~16)|2;
    b->stopped=0xc0000000;
    auto n=b->m_pNpc;
    BehaviorMoveTo::Params p(0);
    p.m_pos=b->goal;
    p.field_4c=0;
    p.field_44=p.field_48=-1;
    p.field_94=0;
    p.m_lookAim=Unk_LookAimMode_1494ef8();
    p.field_98=0;
    p.field_9c=.5f;
    b->sub_010df00(n);
    b->ChangeChildBehavior(n,new BehaviorMoveTo(&p));
    b->deadline=now().m_value+3000;
    b->reversed=false;
    at<Unk_PathWaypoints>(knowledge(n),0xd30).m_count=0;
    auto other=blocker(b);
    if (!other) return;
    auto group=at<Unk_SearchCoordGroup*>(n,0xeb8);
    if (!group || !slot<bool>(n,0x218) || !slot<bool>(other,0x218)) return;
    I32 x=at<I32>(group,0x51b8),y=at<I32>(group,0x51bc),z=at<I32>(group,0x51c0);
    I32 frame=now().m_value;
    if (frame-z>9000 && frame-x>9000 && frame-y>9000)
        sub_01e7360(group,(Character*)other,(Character*)n);
}

// @func 0x00110330
void BehaviorSolveTrafficJam::Move::OnExit() { ((BehaviorSolveTrafficJam*)m_pSelf)->flags&=~2; }
static bool finished(BehaviorSolveTrafficJam* b) {
    if (b->reversed) return true;
    auto n=b->m_pNpc;
    if (now().m_value>b->deadline) return true;
    if (!(b->flags&16) && b->m_pChildBehavior && (b->m_pChildBehavior->m_status&2)) {
        b->flags|=16;
        b->stopped=now().m_value;
    }
    if (!(b->flags&16)) return false;
    if (now().m_value-b->stopped>900) return true;
    auto other=blocker(b);
    if (!other) return true;
    auto start=unit(b->first.m-b->origin.m);
    auto current=unit(at<Unk_Vec4>(other,0x110).m-b->origin.m);
    auto move=unit(b->goal.m-b->origin.m);
    if (dot(cross(start,move),cross(current,move))<0) return true;
    auto pos=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
    auto d=at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-pos.m;
    return dot(d,d)>16;
}

// @func 0x00110340
bool BehaviorSolveTrafficJam::Move::vf_30() {
    auto b=(BehaviorSolveTrafficJam*)m_pSelf;
    if (finished(b)) b->sub_010dae0();
    return true;
}



// @func 0x0010f9a0
Unk_BehaviorFsmState* BehaviorSolveTrafficJam::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Idle* s = new Idle;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010faa0 sym=_ZN23BehaviorSolveTrafficJam4IdleD2Ev
BehaviorSolveTrafficJam::Idle::~Idle() {}

// @func 0x0010fab0 sym=_ZN23BehaviorSolveTrafficJam4IdleD0Ev
// Compiler-generated deleting destructor


// @func 0x0010f9e0
Unk_BehaviorFsmState* BehaviorSolveTrafficJam::FindAvoidDirection::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    FindAvoidDirection* s = new FindAvoidDirection;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010fbb0 sym=_ZN23BehaviorSolveTrafficJam18FindAvoidDirectionD2Ev
BehaviorSolveTrafficJam::FindAvoidDirection::~FindAvoidDirection() {}

// @func 0x0010fbc0 sym=_ZN23BehaviorSolveTrafficJam18FindAvoidDirectionD0Ev
// Compiler-generated deleting destructor


// @func 0x0010fa40
Unk_BehaviorFsmState* BehaviorSolveTrafficJam::Move::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Move* s = new Move;
    s->m_pDesc = d;
    return s;
}

// @func 0x00110090 sym=_ZN23BehaviorSolveTrafficJam4MoveD2Ev
BehaviorSolveTrafficJam::Move::~Move() {}

// @func 0x001100a0 sym=_ZN23BehaviorSolveTrafficJam4MoveD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_1576cc8;
U32 g_1576cb8[4];

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00110670 sym=_GLOBAL__sub_I_tu_0133.cpp
struct Unk_Init133 {
    Unk_Init133() {
        g_1576cb8[0]=0;
        g_1576cb8[1]=150;
        g_1576cb8[2]=g_1576cb8[3]=300;
        const char* name="BehaviorSolveTrafficJam";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576cc8,(void*)name,type,(Unk_TypeCreateFn)BehaviorSolveTrafficJam::TypeFactory,
                    sizeof(BehaviorSolveTrafficJam),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576cc8,g_1520448);
        sub_00e9700(&g_1576d58,BehaviorSolveTrafficJam::Idle::StateFactory,"Idle",3);
        sub_00e9700(&g_1576d70,BehaviorSolveTrafficJam::FindAvoidDirection::StateFactory,"FindAvoidDirection",3);
        sub_00e9700(&g_1576d88,BehaviorSolveTrafficJam::Move::StateFactory,"Move",3);
    }
} s_init133;
}  // namespace
