// TU 542, 0x537d60..0x5395e3, 21 functions. No source path string.
// Between player-move-stick.cpp and ground-move-update-for-strafe-move.cpp.
// Player push actions and scripted approach [I calls from TU 490].
#include "unk/player-push-object.h"

namespace {
using Vec = Unk_Vec4;
template<class T> T& at(void* p,size_t offset) { return *(T*)((U8*)p+offset); }
inline void* part(void* p,size_t offset) { return at<void*>(p,offset); }
template<class R,class... A> R slot(void* p,size_t offset,A... args)
{
    return ((R(*)(void*,A...))(*(void***)p)[offset/8])(p,args...);
}
inline float wrap(float angle)
{
    float a = __builtin_fmodf(angle,360);
    return a < -180 ? a+360 : a>180 ? a-360 : a;
}
inline __m128 forward(__m128 q)
{
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float yz = y*z-w*x;
    __m128 v = _mm_setr_ps(x*z+w*y,yz,-(x*x+y*y),yz);
    return v+v+_mm_setr_ps(0,0,1,0);
}
inline __m128 right(__m128 q)
{
    float x=q[0], y=q[1], z=q[2], w=q[3];
    float xy = x*y+w*z;
    __m128 v = _mm_setr_ps(-(y*y+z*z),xy,x*z-w*y,xy);
    return v+v+_mm_set_ss(1);
}
inline float angle(__m128 v) { return wrap(__builtin_atan2f(v[0],v[2])*57.29578f); }
inline Unk_AnimStateInstance* current(Character* p)
{
    return sub_09fbd50(sub_09fad80(sub_07dcc00(p)));
}
inline void makeAction(void* mem,const BoundFrame* frame,float blend,bool weigh)
{
    U32 id = weigh ? 0x9966256d : 0xcb5fc8e6;
    auto* update = operator new(0x90);
    initPushUpdate(update,id,frame,weigh?2:5,blend,blend);
    auto* move = new Unk_14b9008;
    void* finish = NULL;
    if (weigh) {
        finish = operator new(0x20);
        sub_0497ae0(finish,id,0.9f);
    }
    auto* action = new(mem) Unk_14b9260(move);
    action->m_pFinishCondition = finish;
    action->m_pUpdate = update;
    action->ValidatePointers();
    *(void***)mem = (weigh ? vt_014bd950 : vt_014bd8e0)+2;
}
}

// @func 0x00537d60
void sub_0537d60(void* mem,const BoundFrame* frame,float blend)
{
    makeAction(mem,frame,blend,false);
    __builtin_memset((U8*)mem+0x48,0,32);
}

// @func 0x005383f0
U32 sub_05383f0(Character* p)
{
    switch (current(p)->sub_09e2b40()) {
    case 0x0e6033a2: case 0x2927d98f: return 1;
    case 0x358b5ee4: case 0x3651d84c: return 2;
    case 0x7ddc5a04: case 0xd9014416: return 3;
    default: return 0;
    }
}

// @func 0x00537e30
void sub_0537e30(void* self,Character* p)
{
    sub_049a3e0(self,p);
    float tick = at<int>(part(p,0xb0),0x10);
    U32 mode = sub_05383f0(p);
    auto& amount = at<float>(self,0x48);
    auto& previous = at<float>(self,0x4c);
    auto& dir = at<Vec>(self,0x50);
    float turn = at<float>(self,0x60);
    if (amount<=0.01f && sub_04c5360(__builtin_fabsf(turn)) && mode!=3 &&
        tick/300-at<float>(self,0x64)>0.5f) {
        amount = __builtin_fabsf(turn);
        auto side = right(p->m_boundFrame.GetLocatorWs().m_rot.m);
        dir = turn>0 ? _mm_setzero_ps()-side : side;
    }
    at<float>(sub_09f9630(sub_07dcc00(p)),0x78) = amount;
    auto facing = forward(p->m_boundFrame.GetLocatorWs().m_rot.m);
    auto horizontal = _mm_blend_ps(_mm_setzero_ps(),dir.m,5);
    float target = angle(UnkV_NormalizeOr(horizontal,UnkV_Dot3(horizontal,horizontal),facing));
    float diff = wrap(target-angle(facing));
    if (previous==0 && amount>0)
        sub_05667c0((U8*)p+0x1e20,p,diff);
    if (amount>0) {
        sub_09fa7b0(sub_07dcc00(p));
        sub_0566470((U8*)p+0x1e20,p,0,diff,5,36000);
        if (g_15f5110[0x25b]) {
            // Debug display: locator reads survive, drawing calls absent.
            p->m_boundFrame.GetLocatorWs();
            p->m_boundFrame.GetLocatorWs();
            p->m_boundFrame.GetLocatorWs();
        }
    }
    previous = amount;
}

// @func 0x00538460
void sub_0538460(Unk_MoveAction* action,const Vec& dir,float amount,float turn,float now)
{
    at<float>(action,0x48) = amount;
    at<Vec>(action,0x50) = dir;
    at<float>(action,0x60) = turn;
    if (sub_04c5300(amount))
        at<float>(action,0x64) = now;
}

// @func 0x005384a0
void sub_05384a0(void* mem,const BoundFrame* frame,PushObject* obj)
{
    makeAction(mem,frame,0.2f,true);
    at<Unk_ProcessHandleRec*>(mem,0x48) = obj ? obj->m_pHandle : NULL;
    at<U32>(mem,0x50) = obj ? obj->field_8c : 0;
    at<bool>(mem,0x58) = false;
}

// @func 0x005385c0
void sub_05385c0(void* self,Character* p)
{
    sub_049a4b0(self,p);
    if (at<bool>(self,0x58))
        return;
    current(p)->sub_09e2e50();
    auto& frame = current(p)->sub_09e2d40();
    auto* target = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(self,0x48),at<U32>(self,0x50));
    if (auto* obj = sub_02da010(target)) {
        float dt = GetProcessDeltaTime();
        Vec pos = const_cast<BoundFrame&>(frame).GetLocatorWs().m_pos;
        Vec down = _mm_setr_ps(0,-1,0,-1);
        obj->sub_02e7a00(&pos,&down,0.7f,dt);
    }
}

struct Unk_PushApproach : Unk_14bae70 {
    Unk_PushApproach(Character*,const Locator&,Process*);
    ~Unk_PushApproach() override;
    void Relocate(int64_t,uintptr_t,uintptr_t) override;
    bool vf_20(Character*) override;
    bool vf_28() override;
    void vf_40(Character*) override;
    void vf_48(Character*) override;
};

// @func 0x00538700 sym=_ZN16Unk_PushApproachC2EP9CharacterRK7LocatorP7Process
Unk_PushApproach::Unk_PushApproach(Character* p,const Locator& target,Process* obj)
    : Unk_14bae70(p,target,obj)
{
    m_hObj = obj ? Unk_ProcessHandle{obj->m_pHandle,obj->field_8c,0} : Unk_ProcessHandle{};
    m_target = target;
    m_40 = false;
    at<I32>(this,0x44) = 0xc0000000;
    at<U8>(p,0x1401) |= 1;
}

// @func 0x005387b0
void Unk_PushApproach::Relocate(int64_t delta,uintptr_t lo,uintptr_t hi)
{
    Unk_14bae70::Relocate(delta,lo,hi);
}

// @func 0x005387c0
bool Unk_PushApproach::vf_20(Character* p)
{
    if (slot<bool>(part(p,0x1138),0x68))
        return true;
    auto q = m_target.m_rot.m;
    float up = 1-2*(q[0]*q[0]+q[2]*q[2]);
    auto diff = m_target.m_pos.m-p->m_boundFrame.GetLocatorWs().m_pos.m;
    diff = _mm_blend_ps(diff,_mm_setzero_ps(),10);
    auto f = forward(p->m_boundFrame.GetLocatorWs().m_rot.m);
    bool aligned = UnkV_Dot3(f,forward(q))[0]>0.8f;
    bool nearTarget = UnkV_SafeSqrt(UnkV_Dot3(diff,diff))[0]<=(up<0.9f ? 0.5f : 0.2f);
    I32 stamp = at<I32>(this,0x44);
    if (stamp>0 && at<I32>(part(GetContextProcess(),0xb0),0x10)-stamp>600 &&
        sub_07be490(&at<Unk_PlayerJoypad>(p,0x1cb0),0)>0) {
        if (!nearTarget)
            m_40 = true;
        return true;
    }
    return nearTarget && aligned;
}

// @func 0x00538ae0
void Unk_PushApproach::vf_40(Character* p)
{
    Unk_14bae70::vf_40(p);
    at<I32>(this,0x44) = at<I32>(part(p,0xb0),0x10);
}

// @func 0x00538b10
void Unk_PushApproach::vf_48(Character* p)
{
    auto* obj = Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(this,8),at<U32>(this,0x10));
    if (obj && !m_40) {
        auto* c = at<Unk_PushCtrl*>(p,0x11a8);
        c->vf_30(sub_07dbfd0(obj));
        slot<void>(p,0xae8);
    } else
        sub_04b1590(p);
    at<U8>(p,0x1401) &= ~1;
}

// @func 0x00538be0
bool Unk_PushCtrl::vf_a8(void* raw)
{
    if (!raw || !m_pOwner)
        return false;
    auto* target = (Process*)raw;
    auto* obj = sub_02da010(target);
    if (!obj)
        return false;
    Locator goal = sub_02dae70(obj,m_pOwner);
    slot<void>(part(m_pOwner,0x1088),0x68,-1,1);
    auto& moves = at<Unk_ScriptedMoveSlot>(m_pOwner,0x28d0);
    moves.sub_0520330();
    auto* approach = new Unk_PushApproach(m_pOwner,goal,target);
    moves.sub_05203c0();
    if (approach->vf_20(m_pOwner)) {
        approach->vf_48(m_pOwner);
        moves.sub_0520390();
    } else {
        moves.SetMove(approach);
        slot<void>(m_pOwner,0x9e8);
    }
    return true;
}

// @func 0x00539580
void sub_0539580(void*) {} // ret
// @func 0x00539590
void sub_0539590(void* p) { operator delete(p); }
// @func 0x005395a0
void sub_05395a0(void*) {} // ret
// @func 0x005395b0
void sub_05395b0(void* p) { operator delete(p); }
// @func 0x005395c0 sym=_ZN16Unk_PushApproachD2Ev
// @func 0x005395d0 sym=_ZN16Unk_PushApproachD0Ev
Unk_PushApproach::~Unk_PushApproach() {}
// @func 0x005395e0
bool Unk_PushApproach::vf_28() { return false; }


namespace {
inline float projectedAngle(__m128 v,int lane)
{
    auto unit = UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
    return __builtin_acosf(__builtin_fmaxf(-1,__builtin_fminf(1,unit[lane])))*57.29578f;
}
}

// @func 0x00538d80
void sub_0538d80(Unk_PushCtrl* c,PushObject* obj,BoundFrame*)
{
    auto* p=c->m_pOwner;
    auto frame=obj->sub_02db0f0(p->m_boundFrame.GetLocatorWs().m_pos);
    auto loc=frame.GetLocatorWs();
    auto inverse=loc.m_rot.m;
    inverse[3]=-inverse[3];
    auto up=rotate490(_mm_setr_ps(0,1,0,0),inverse);
    float z=sub_04c63c0(projectedAngle(_mm_blend_ps(up,_mm_setzero_ps(),1),2));
    float x=sub_04c63e0(projectedAngle(_mm_blend_ps(up,_mm_setzero_ps(),4),0));
    loc.m_pos=loc.m_pos.m+rotate490(_mm_setr_ps(x,0,z,0),loc.m_rot.m);
    BoundFrame out(loc,frame);
    SetApRefOnCurrentState(sub_09fad80(sub_07dcc00(p)),out);
}

// @func 0x005390e0
void sub_05390e0(Unk_PushCtrl* c,PushObject* obj)
{
    float dt=GetProcessDeltaTime();
    auto& timer=at<float>(c,0x648);
    auto& target=at<float>(c,0x64c);
    auto& pos=at<float>(c,0x650);
    auto& vel=at<float>(c,0x654);
    timer-=dt;
    if(timer<0) {
        float r=sub_0c6f700();
        target=target<0?r*0.2f+0.0f:-0.1f-r*0.0f;
        timer=sub_0c6f700()+0.7f;
    }
    auto* p=c->m_pOwner;
    float goal=target;
    bool active=slot<bool>(part(p,0x1138),0x128);
    if(active) {
        float x=slot<float>(part(p,0x1138),0x130);
        if(x>0.1f && x<0.4f) goal+=x;
    }
    float k=dt*3;
    float decay=1/(1+k+k*(k*0.48f)+k*(k*(k*0.235f)));
    float diff=pos-goal;
    float change=dt*(vel+3*diff);
    vel=decay*(vel-3*change);
    pos=goal+decay*(diff+change);
    auto frame=obj->sub_02db0f0(p->m_boundFrame.GetLocatorWs().m_pos);
    auto loc=frame.GetLocatorWs();
    loc.m_pos=loc.m_pos.m+rotate490(_mm_setr_ps(0,pos,0,pos),loc.m_rot.m);
    if(active) {
        if(auto* anim=current(p)->sub_09b6a30()) {
            Locator sample;
            sample.m_pos=_mm_setzero_ps();
            sample.m_rot=_mm_setr_ps(0,0,0,1);
            if(sub_09dc800(slot<U32>(p,0x2c0),anim,&loc,0xeb87513f,&sample,false,0)) {
                Vec ref=slot<Vec>(part(p,0x1138),0x138);
                float y=ref.m[1];
                float height=sample.m_pos.m[1];
                if(height>y+0.01f || height<y-0.2f) {
                    sample.m_pos.m[1]=height>y+0.01f?y+0.01f:y-0.2f;
                    Locator dest;
                    dest.m_pos=_mm_setzero_ps();
                    dest.m_rot=_mm_setr_ps(0,0,0,1);
                    if(sub_09dce40(slot<U32>(p,0x2c0),anim,&sample,&dest,false,0)) loc=dest;
                }
            }
        }
    }
    BoundFrame out(loc,frame);
    SetApRefOnCurrentState(sub_09fad80(sub_07dcc00(p)),out);
}
