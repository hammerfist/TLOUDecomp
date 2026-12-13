// TU 508, 0x4e0a70..0x4e11c6, 8 functions. No source path.
// Between player-weapon-gets.cpp and procedural-cover-spline.cpp.
// Used by the knockdown state to tilt the animation root [I].
#include "unk/player-root-tilt.h"

namespace {
using Vec=Unk_Vec4;
struct Tilt {
    Vec rotation,velocity;
    float weight,rate;
    bool enabled;
};
static_assert(offsetof(Tilt,enabled)==0x28,"blend flag");
__m128 identity() {return _mm_setr_ps(0,0,0,1);}
__m128 cross(__m128 a,__m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
__m128 conjugate(__m128 q)
{
    return _mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
}
__m128 product(__m128 a,__m128 b)
{
    auto neg=_mm_setzero_ps()-a;
    auto x=_mm_shuffle_ps(a,neg,0x1b);
    auto y=_mm_permute_ps(_mm_blend_ps(neg,a,9),0x4e);
    auto z=_mm_permute_ps(_mm_blend_ps(neg,a,10),0xb1);
    return ((a*UnkV_Splat3(b)+x*UnkV_Splat0(b))+y*UnkV_Splat1(b))+z*UnkV_Splat2(b);
}
__m128 rotate(__m128 q,__m128 v)
{
    auto c=cross(q,v);
    auto delta=c*UnkV_Splat3(q)+cross(q,c);
    return v+(delta+delta);
}
void reset(void* p)
{
    ((Tilt*)p)->rotation=identity();
    __builtin_memset((U8*)p+0x10,0,0x19);
}
}

// @func 0x004e0a70
void sub_04e0a70(void* p) {reset(p);}

// @func 0x004e0a90
void sub_04e0a90(void* p) {reset(p);}

// @func 0x004e0de0
bool sub_04e0de0(void* p)
{
    auto& t=*(Tilt*)p;
    return t.weight>0 || t.enabled;
}

// @func 0x004e0e00
void sub_04e0e00(void* p)
{
    auto& t=*(Tilt*)p;
    float goal=t.enabled?1.f:0.f;
    float step=__builtin_fmaxf(t.rate*GetProcessDeltaTime(),0);
    float d=goal-t.weight;
    t.weight+=d<0?__builtin_fmaxf(-step,d):__builtin_fminf(step,d);
}

// @func 0x004e0ab0
void sub_04e0ab0(void* p,Character* player,const Vec* normal,float dt)
{
    if(!sub_04e0de0(p)) return;
    sub_04e0e00(p);
    auto& t=*(Tilt*)p;
    auto q=player->m_boundFrame.GetLocatorWs().m_rot.m;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    auto v=_mm_setr_ps(x*y-w*z,-(x*x+z*z),y*z+w*x,-(x*x+z*z));
    auto up=v+v+_mm_setr_ps(0,1,0,0);
    Vec turn=identity();
    float d=UnkV_Dot3(up,normal->m)[0];
    if(d<.999999f) {
        auto axis=cross(up,normal->m);
        float len=UnkV_SafeSqrt(UnkV_Dot3(axis,axis))[0];
        if(len>1.e-5f) {
            float c=.5f+.5f*d;
            float s=.5f-.5f*d;
            turn=axis*_mm_set1_ps((s>0?__builtin_sqrtf(s):0)/len);
            turn.m[3]=c>0?__builtin_sqrtf(c):0;
        } else if(d<0) turn=_mm_setr_ps(0,1,0,0);
    }
    Vec blended=sub_0cd19b0(identity(),turn,_mm_set1_ps(t.weight));
    t.rotation=sub_0bf7c90(&t.velocity,t.rotation,blended,dt,10.f);
    auto r=t.rotation.m;
    float height=.5f/(1-2*(r[0]*r[0]+r[2]*r[2]))-.5f;
    sub_04e0e80(player,&t.rotation,-(height<.5f?height:.5f));
}

// @func 0x004e0e80
void sub_04e0e80(Character* player,const Vec* rotation,float offset)
{
    Locator base=player->m_boundFrame.GetLocatorWs();
    auto target=product(rotation->m,base.m_rot.m);
    auto position=base.m_pos.m+_mm_setr_ps(0,offset,0,offset);
    auto* joints=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(player));
    const auto& root=*(const Locator*)sub_09f6a80(joints,0);
    auto oldRotation=root.m_rot.m;
    auto inv=conjugate(base.m_rot.m);
    auto local=rotate(inv,root.m_pos.m-base.m_pos.m);
    auto relative=product(inv,oldRotation);
    auto next=product(target,relative);
    Vec delta=rotate(target,local)+position-root.m_pos.m;
    sub_09f8120(joints,&delta,&base);
    Vec change=product(next,conjugate(oldRotation));
    sub_09f81d0(joints,&change,&base);
}

// @func 0x004e1190
void sub_04e1190(void* p,float seconds)
{
    auto& t=*(Tilt*)p;
    t.enabled=false;
    t.rate=1.f/seconds;
}

// @func 0x004e11b0
void sub_04e11b0(void* p,float seconds)
{
    auto& t=*(Tilt*)p;
    t.enabled=true;
    t.rate=1.f/seconds;
}
