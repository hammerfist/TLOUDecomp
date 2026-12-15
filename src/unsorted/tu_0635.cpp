// TU 635, 0x0658630..0x0659b37, 11 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014c9c88[];
extern U8 g_1647396[];
I32 sub_07ff8a0(void*,const U32**,I32,const Unk_Vec4*,U32,float);
bool sub_0669ef0(Process*);

namespace Unk_HorseProbe {
using V=Unk_Vec4;
struct Probe {
    V start,delta;
    float radius;
    U8 pad24[12];
    V normal,point;
    U8 field50[0x40];
    float fraction;
    U8 pad94[12];
};
static_assert(sizeof(Probe)==0xa0,"probe stride");
inline Probe& probe(void* p,int i) { return at<Probe>(p,0x10+0xa0*i); }
inline Process* horse(void* p) { return at<Process*>(p,8); }
inline Locator world(void* p) { return at<BoundFrame>(horse(p),0xd0).GetLocatorWs(); }
inline __m128 unit(__m128 v) { return v*UnkV_RsqrtNR(UnkV_Dot3(v,v)); }
inline float dot(__m128 a,__m128 b) { return UnkV_Dot3(a,b)[0]; }
inline float clamp(float x) { return x>0 ? (x<1 ? x : 1) : 0; }
inline float depth(Probe& hit,__m128& n) {
    if (!(hit.fraction>=0) || hit.normal.m[1]>.7071f) return -1;
    n=unit(_mm_blend_ps(hit.normal.m,_mm_setzero_ps(),10));
    auto inf=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(n,inf),inf))) return -1;
    return hit.fraction*dot(_mm_setzero_ps()-n,hit.delta.m);
}
inline V constrain(void* p,V input,bool sharp) {
    bool extended=at<bool>(p,0x720);
    auto v=input.m;
    for (int i=0;i<10;++i) {
        if (extended && (i==0 || i==5)) continue;
        auto& hit=probe(p,i);
        __m128 n;
        if (!(depth(hit,n)>=0)) continue;
        auto axis=extended ? unit(hit.delta.m) : _mm_setzero_ps()-n;
        float projection=dot(v,axis);
        if (!(projection>0)) continue;
        float t=hit.fraction,weight;
        if (!extended) weight=clamp(2*(1-t));
        else if (sharp) weight=t<.5f ? 1 : t>=.6f ? 0 : 1+(t-.5f)/-.1f;
        else if (t>.4f) weight=clamp(.05f*(1-(t-.4f)/.6f));
        else weight=clamp(.05f*(t/.4f)+(1-t/.4f));
        v-=axis*_mm_set1_ps(projection*weight);
    }
    return v;
}
}
using namespace Unk_HorseProbe;


// @func 0x00658630
void* sub_0658630() {
    auto p=::operator new(0x730);
    at<void**>(p,0)=vt_014c9c88+2;
    for (int i=0;i<10;++i) {
        auto& hit=probe(p,i);
        hit.normal=_mm_setzero_ps();
        at<U64>(&hit,0x50)=0;
        at<float>(&hit,0x58)=-1;
        memset(&hit.field50[0x10],0,28);
        at<int>(&hit,0x80)=0;
    }
    sub_0936f00(job(p,0x650));
    return p;
}

// @func 0x00658890
void sub_0658890(void* p) {
    at<void**>(p,0)=vt_014c9c88+2;
    sub_0927c10(job(p,0x650));
}

// @func 0x006588b0
void sub_06588b0(void* p) { sub_0658890(p); ::operator delete(p); }

// @func 0x006588f0
void sub_06588f0(void* p,Process* h,bool extended) {
    at<Process*>(p,8)=h;
    at<bool>(p,0x720)=extended;
}

// @func 0x00658900
void sub_0658900(void* p,I64 delta,uintptr_t lo,uintptr_t hi) {
    relocate(at<void*>(p,8),delta,lo,hi);
}

// @func 0x00658920
void sub_0658920(void*) {}

// @func 0x00658930
void sub_0658930(void* p) {
    for (int i=0;i<10;++i) probe(p,i).fraction=-1;
    auto j=job(p,0x650);
    if (!sub_0937210(j)) return;
    sub_0927f80(j);
    for (int i=0;i<10;++i) {
        if (!sub_0937810(j,i,0)) continue;
        auto& hit=probe(p,i);
        hit.fraction=sub_0937970(j,i,0).m[0];
        hit.point=sub_0937a60(j,i,0);
        hit.normal=sub_0937ab0(j,i,0);
    }
}

// @func 0x00658a60
void sub_0658a60(void* p) {
    auto q=world(p).m_rot.m;
    auto origin=world(p).m_pos.m;
    auto f=forward(q);
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto zero=_mm_setzero_ps();
    auto u=_mm_unpackhi_ps(_mm_unpackhi_ps(x*y-w*z,y*z+w*x),zero-(x*x+z*z));
    auto r=_mm_unpackhi_ps(_mm_unpackhi_ps(zero-(y*y+z*z),x*z-w*y),x*y+w*z);
    auto up=u+u+_mm_setr_ps(0,1,0,0);
    auto side=r+r+_mm_setr_ps(1,0,0,0);
    const U32* tags[32];
    auto pos=world(p).m_pos;
    int count=sub_07ff8a0(g_1647396,tags,32,&pos,0xcde4b742,1);
    bool narrow=false;
    for (int i=0;i<count;++i) if (*tags[i]==0x6daaaee6) { narrow=true; break; }
    bool extended=at<U8>(p,0x720)!=0;
    float nearWidth=narrow ? .25f : .5f;
    float farWidth=narrow ? .2f : .7f;
    auto a=side*_mm_set1_ps(nearWidth);
    auto opposite=side*_mm_set1_ps(-nearWidth);
    auto c=f*_mm_set1_ps(extended ? 1.2f : .8f);
    auto half=f*_mm_set1_ps(.5f);
    auto high=origin+f+up*_mm_set1_ps(1.75f)-f;
    auto low=origin+half+up*_mm_set1_ps(.5f);
    auto left=side*_mm_set1_ps(farWidth)+c;
    auto right=side*_mm_set1_ps(-farWidth)+c;
    auto back=f*_mm_set1_ps(-.5f);
    __m128 offsets[]={f*_mm_set1_ps(1.5f),back+a,back+opposite,left,right,
                      f+f,a,opposite,left,right};
    for (int i=0;i<10;++i) {
        auto& hit=probe(p,i);
        hit.start=i<5 ? high : low;
        auto direction=i<5 ? f+(up*zero+offsets[i]) : offsets[i];
        if (extended && i%5!=0) direction*=_mm_set1_ps(5);
        hit.delta=direction;
        hit.radius=i<5 ? .5f : .2f;
    }
    auto j=job(p,0x650);
    begin(j,10);
    for (int i=0;i<10;++i) {
        auto& hit=probe(p,i);
        U32 mask=i<5 ? 0x18005a : 0x1800da;
        if (sub_0669ef0(horse(p)) || i<5) mask&=0x18009a;
        sub_09372b0(j,i,hit.radius);
        V end=hit.start.m+hit.delta.m;
        sub_0937240(j,i,&hit.start,&end);
        auto h=horse(p);
        Unk_ProcessHandle skip={h ? h->m_pHandle : nullptr,h ? h->field_8c : 0,0};
        sub_09373f0(j,i,mask,0,&skip);
    }
    sub_09370e0(j,"",0,"",10);
}

// @func 0x00659080
V sub_0659080(void* p,const V* from,const V* to) {
    auto v=to->m-from->m;
    for (int i=0;i<10;++i) {
        if (sub_0669ef0(horse(p)) && i%5==0) continue;
        auto& hit=probe(p,i);
        __m128 n;
        float d=depth(hit,n);
        if (!(d>=0)) continue;
        float limit=i<5 ? .4f : .1f;
        if (!sub_0669ef0(horse(p)) && d<=limit) {
            auto axis=unit(hit.delta.m);
            float proj=dot(v,axis);
            if (proj>0) {
                float extra=d<=.1f ? (limit-d)*1.1f : 0;
                v-=axis*_mm_set1_ps(proj)+axis*_mm_set1_ps(extra);
            }
        } else if (!sub_0669ef0(horse(p)) && d<=(i<5 ? 1.4f : .4f)) {
            float proj=dot(v,_mm_setzero_ps()-n);
            if (proj>0) v+=n*_mm_set1_ps(proj);
        }
    }
    return v+from->m;
}

// @func 0x006593c0
V sub_06593c0(void* p,const V* input) { return constrain(p,*input,false); }

// @func 0x00659790
V sub_0659790(void* p,const V* input) { return constrain(p,*input,true); }
