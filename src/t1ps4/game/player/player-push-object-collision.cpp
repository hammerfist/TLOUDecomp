// TU 525, 0x516a80..0x518104, 10 functions. Path [V 0x10e7f0a].
#include "unk/player-push-object.h"
#include "unk/msg.h"

namespace {
using Vec=Unk_Vec4;
template<class T> T& at(void* p,size_t offset) { return *(T*)((U8*)p+offset); }
inline void begin(Unk_CastJob* job,bool pending,int count)
{
    if(pending && sub_0937210(job)) sub_0937230(job);
    sub_0936fc0(job,count,1,0,8,nullptr,0);
}
}

// @func 0x00516a80
void sub_0516a80(Unk_PushCtrl* c,Character* p,const Vec& direction,float dist,float radius)
{
    auto* job=(Unk_CastJob*)c->job0.data;
    if(at<bool>(c,0x150) && sub_0937210(job)) sub_0937230(job);
    auto origin=p->m_boundFrame.GetLocatorWs().m_pos.m;
    auto* obj=c->vf_80();
    if(obj && (at<U8>(obj,0x4a1)&2)) origin+=_mm_setr_ps(0,-1,0,-1);
    auto dir=UnkV_NormalizeOr(direction.m,UnkV_Dot3(direction.m,direction.m),_mm_setzero_ps());
    sub_0936fc0(job,2,1,0,8,nullptr,0);
    at<Vec>(c,0x270)=dir;
    at<float>(c,0x280)=radius;
    auto start=origin+_mm_setr_ps(0,.5f,0,.5f);
    for(int i=0;i<2;++i) {
        auto& a=at<Vec>(c,0x230+16*i);
        auto& b=at<Vec>(c,0x250+16*i);
        a=start;
        b=start+dir*_mm_set1_ps(dist);
        sub_09372b0(job,i,radius);
        sub_0937240(job,i,&a,&b);
        Unk_ProcessHandle ignore;
        at<void*>(&ignore,0)=obj?obj->m_pHandle:nullptr;
        at<U32>(&ignore,8)=obj?obj->field_8c:0;
        sub_09373f0(job,i,0x1010da,0,&ignore);
        start+=_mm_setr_ps(0,.7f,0,.7f);
    }
    sub_09370e0(job,"",0,"",0);
    at<bool>(c,0x150)=true;
}

// @func 0x00517400
void sub_0517400(Unk_PushCtrl* c)
{
    at<bool>(c,0x151)=false;
    if(at<bool>(c,0x150)) {
        for(int i=0;i<2;++i)
            if(sub_0937810((Unk_CastJob*)c->job0.data,i,0)) at<bool>(c,0x151)=true;
        at<bool>(c,0x150)=false;
    }
    if(at<bool>(c,0x290))
        for(int i=0;i<8;++i)
            at<bool>(c,0x291+i)=sub_0937810((Unk_CastJob*)c->job1.data,i,0);
}



namespace {
inline __m128 side(Character* p)
{
    auto q=p->m_boundFrame.GetLocatorWs().m_rot.m;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float xy=x*y+w*z;
    auto v=_mm_setr_ps(-(y*y+z*z),xy,x*z-w*y,xy);
    return v+v+_mm_set_ss(1);
}
inline void center(Unk_PushCtrl* c,PushObject* obj)
{
    Locator loc;
    Vec size;
    obj->sub_02e3a20(&loc,&size);
    at<Vec>(c,0x370)=loc.m_pos;
}
inline void castEdges(Unk_PushCtrl* c,PushObject* obj,const __m128* directions,float dist,float radius,bool rotating)
{
    auto* job=(Unk_CastJob*)c->job1.data;
    at<bool>(c,0x290)=true;
    auto* v=&at<Vec>(c,0x380);
    obj->sub_02e3b40(v,nullptr);
    auto half=_mm_set1_ps(.5f);
    v[4]=(v[3].m+v[0].m)*half;
    v[5]=(v[2].m+v[1].m)*half;
    v[6]=(v[1].m+v[0].m)*half;
    v[7]=(v[3].m+v[2].m)*half;
    at<float>(c,0x500)=radius;
    for(int i=0;i<8;i++) {
        float reach=rotating && i>=6?dist/3:dist;
        v[i+16]=directions[rotating?i:0];
        v[i+8]=v[i].m+v[i+16].m*_mm_set1_ps(reach);
        sub_09372b0(job,i,radius);
        sub_0937240(job,i,v+i,v+i+8);
        Unk_ProcessHandle ignore={};
        sub_09373f0(job,i,0xc0,0,&ignore);
    }
    sub_09370e0(job,"",0,"",0);
}
}

// @func 0x00516de0
void sub_0516de0(Unk_PushCtrl* c,PushObject* obj,const Vec& v,float dist,float radius)
{
    auto dir=UnkV_NormalizeOr(v.m,UnkV_Dot3(v.m,v.m),_mm_setzero_ps());
    begin((Unk_CastJob*)c->job1.data,at<bool>(c,0x290),8);
    center(c,obj);
    castEdges(c,obj,&dir,dist,radius,false);
}

// @func 0x00517070
void sub_0517070(Unk_PushCtrl* c,PushObject* obj,float angle,float dist,float radius)
{
    auto* job=(Unk_CastJob*)c->job1.data;
    if(at<bool>(c,0x290) && sub_0937210(job)) sub_0937230(job);
    if(obj->vf_550()) {
        at<bool>(c,0x290)=false;
        return;
    }
    center(c,obj);
    auto right=side(c->m_pOwner);
    auto left=_mm_setzero_ps()-right;
    auto a=angle<0?right:left;
    auto b=angle<0?left:right;
    __m128 dirs[]={a,a,b,b,right,left,a,b};
    sub_0936fc0(job,8,1,0,8,nullptr,0);
    castEdges(c,obj,dirs,dist,radius,true);
}

// @func 0x00517520
void sub_0517520(Unk_PushCtrl* c,Character* p,PushObject* obj,const Vec& dir)
{
    sub_0517400(c);
    U32 dist=0,radius=0;
    obj->sub_02de2e0(&dist,&radius);
    sub_0516a80(c,p,dir,at<float>(&dist,0),at<float>(&radius,0));
    sub_0516de0(c,obj,dir,.2f,.35f);
}

// @func 0x00517630
void sub_0517630(Unk_PushCtrl* c,Character* p,PushObject* obj,float angle)
{
    sub_0517400(c);
    U32 dist=0,radius=0;
    obj->sub_02de310(&dist,&radius);
    Vec dir;
    dir=side(p);
    if(!(angle<0)) dir=_mm_setzero_ps()-dir.m;
    sub_0516a80(c,p,dir,at<float>(&dist,0),at<float>(&radius,0));
    sub_0517070(c,obj,angle,.2f,.5f);
}



// @func 0x005177d0
bool sub_05177d0(Unk_PushCtrl* c,float* weight)
{
    auto state=[&](){return sub_09fbd50(sub_09fad80(sub_07dcc00(c->m_pOwner)));};
    switch(state()->sub_09e2b40()) {
    case 0x3651d84c: case 0x7ddc5a04: case 0x56907cd9: case 0xd9014416:
    case 0x2927d98f: case 0x358b5ee4: case 0x0e6033a2:
        *weight=1;
        break;
    case 0xcb5fc8e6: {
        float phase=state()->sub_09e2e50();
        *weight=phase*phase;
        break;
    }
    case 0xebd19ead:
        *weight=1-state()->sub_09e2e50();
        break;
    default:
        return false;
    }
    return true;
}

// @func 0x005178e0
void sub_05178e0(Unk_PushCtrl*,U32,Unk_JointChain* chain,const Vec& goal,float blend)
{
    Unk_ArmIkRequest req;
    req.m_pChain=chain;
    req.m_target=goal;
    req.m_blend=blend;
    req.m_34=false;
    SolveArmIk(&req);
}

// @func 0x00517980
bool sub_0517980(Unk_PushCtrl* c,U32 id,void*,Locator* out)
{
    struct Sample { Vec unused,rotation,position; };
    Sample ref,hand;
    auto layer=[&](){return sub_09fad80(sub_07dcc00(c->m_pOwner));};
    if(!sub_09df520(layer(),0xeb87513f,&ref,(void*)1,nullptr,0,true) ||
       !sub_09df520(layer(),id,&hand,(void*)1,nullptr,0,true))
        return false;
    auto inv=_mm_xor_ps(ref.rotation.m,_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
    out->m_pos=rotate490(hand.position.m-ref.position.m,inv);
    out->m_rot=compose490(inv,hand.rotation.m);
    return true;
}

// @func 0x00517b30
void Unk_PushCtrl::vf_58()
{
    float blend=1;
    if(!sub_05177d0(this,&blend)) return;
    auto* process=Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(&object,0),at<U32>(&object,8));
    if(!process) return;
    auto* obj=sub_02da010(process);
    if(at<U32>(obj,0x4a8)!=1 || !g_15f5110[0x265]) return;
    auto frame=obj->sub_02db0f0(m_pOwner->m_boundFrame.GetLocatorWs().m_pos);
    auto world=frame.GetLocatorWs();
    Locator root;
    sub_04c6920(this,&root);
    for(int i=0;i<2;++i) {
        Locator relative;
        U32 id=i?0x7f9f0b1b:0x0f007061;
        if(!sub_0517980(this,id,&root,&relative)) continue;
        ScopedTempAllocator temp("",0,"");
        auto* chain=(Unk_JointChain*)&arms[i];
        sub_0a17d80(chain);
        Vec goal;
        goal=rotate490(relative.m_pos.m,world.m_rot.m)+world.m_pos.m;
        sub_05178e0(this,id,chain,goal,blend);
        sub_0a180d0(chain,true);
    }
}
