// TU 652, 0x066e470..0x066ecdd, 4 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern U32 g_16017f0[6];
void* sub_0669480(Process*);

// @func 0x0066e470
U32 sub_066e470(bool fast,float speed)
{
    if (!fast) {
        if (speed<0.1f) return 0;
        if (speed<1.5f) return 1;
        if (speed<3.5f) return 2;
        if (speed<6.5f) return 3;
    }
    return speed<8.5f ? 4 : 5;
}

// @func 0x0066e4f0
float sub_066e4f0(int from,int to,float phase)
{
    static const float offset[]={0,0,-0.15f,-0.2f,0.2f,0.2f};
    static const float length[]={1,1,1,1,1,1};
    return fmodf(1+((offset[to]-offset[from])+phase*length[from])/length[to],1);
}

// @func 0x0066e530
U32 sub_066e530(Process* p)
{
    auto motion=at<Unk_Vec4>(at<void*>(p,0x698),0x110).m;
    auto length=UnkV_Dot3(motion,motion);
    auto q=at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m;
    if (at<U32>(p,0x3e8)>1 || !(_mm_cvtss_f32(length)>.01f)) return 0;
    auto dir=motion*UnkV_RsqrtNR(length);
    if (!(_mm_cvtss_f32(UnkV_Dot3(forward(q),dir))<.5f)) return 0;
    auto right=UnkQ_Rotate(q,_mm_setr_ps(1,0,0,0));
    return _mm_cvtss_f32(UnkV_Dot3(right,motion))>0 ? 0xda081651 : 0xaa976d2b;
}

// @func 0x0066e700
void sub_066e700(Process* p)
{
    if (at<int>(p,0x3e4)) return;
    auto ac=sub_07dcc00((NdGameObject*)p);
    if (!ac) return;
    auto data=sub_09fa7b0(ac);
    if (!data) return;
    float speed=at<float>(at<void*>(p,0x698),0x130);
    U32 turn=speed<4.5f ? sub_066e530(p) : 0;
    float dt=at<float>(at<void*>(p,0xb0),0x18);
    float t=20*dt;
    float decay=1/(1+t+.48f*t*t+.235f*t*t*t);
    auto& vel=at<float>(p,0x568);
    auto& weight=at<float>(p,0x56c);
    float goal=turn ? 1 : 0;
    float delta=weight-goal;
    float step=(vel+20*delta)*dt;
    vel=(vel-20*step)*decay;
    weight=goal+(delta+step)*decay;
    U32 next=turn ? 0 : sub_066e470(false,speed);
    auto layer=sub_09fad80(ac);
    if (!layer) return;
    auto current=sub_09fbd50(layer);
    if (!current) return;
    auto& gait=at<U32>(p,0x3e8);
    U32 name=turn ? turn : g_16017f0[next];
    U32 old=g_16017f0[gait];
    if (current->sub_09e2b40()==name) return;
    auto source=sub_0669480(p);
    sub_09ce110(layer,255);
    auto& phase=at<float>(data,0x94);
    phase=0;
    if (sub_09ccfd0(layer,name) && (next<4 || gait)) {
        if (!sub_09cd010(layer,name)) return;
        sub_09cd8e0(layer,name,nullptr,-1);
    } else {
        if (!source || turn || !at<U32>(source,0xc)) return;
        if (current->sub_09e2b40()==old)
            phase=sub_066e4f0(gait,next,current->sub_09e2e50());
        Unk_AnimFadeParams params;
        params.m_a0=0;
        params.m_a4=params.m_a8=.4f;
        params.m_c8=1;
        sub_09cd0d0(layer,name,&params);
    }
    gait=next;
}
