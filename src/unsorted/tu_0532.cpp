// TU 532, 0x51fb60..0x5202b8, 7 functions. No source path.
// Between bow-aim-control.cpp and player-move-scripted.cpp. Object at
// controller +0x210 (0x4d3034), fields match the view in game-player.h.
#include "unk/player-tracker.h"
#include <math.h>

namespace {
template<typename T> T& at(void* p,int offset) {return *(T*)((U8*)p+offset);}
template<typename R> R slot(void* p,int offset) {return ((R(*)(void*))(*(void***)p)[offset/8])(p);}
int frame() {return at<I32>(GetContextProcess()->field_b0,0x10);}
float maximum(float a,float b) {return a>b?a:b;}
float minimum(float a,float b) {return a<b?a:b;}
float dot(__m128 v) {return v[2]+(v[0]+v[1]);}
float rsqrt(float x)
{
    float r=_mm_rsqrt_ss(_mm_set_ss(x))[0];
    return r+(.5f*r)*(1-x*(r*r));
}
__m128 horizontal(__m128 dir)
{
    dir[1]=dir[3]=0;
    float len2=dot(dir*dir);
    return len2>1.e-30f?dir*_mm_set1_ps(rsqrt(len2)):_mm_setzero_ps();
}
}

// @func 0x0051fb60
void sub_051fb60(Unk_051fb80* p) {p->m_20=at<I32>(sub_0a74fc0(),0x10);}

// @func 0x0051fb80
void sub_051fb80(Unk_051fb80* p)
{
    __builtin_memset((U8*)p+0x10,0,0x64);
    p->m_20=I32(0xc0000000);
}

// @func 0x005201d0
float sub_05201d0(const Unk_PlayerCurves532* cfg,float speed,float turn,float elapsed)
{
    if(!cfg) return 0;
    float a=maximum(0,sub_0866810(cfg->speed,speed));
    float b=maximum(0,sub_0866810(cfg->turn,turn));
    float c=maximum(0,sub_0866810(cfg->elapsed,elapsed));
    return maximum(maximum(a,b),c);
}

// @func 0x0051fbb0
void sub_051fbb0(Unk_051fb80* p,Character* player)
{
    float dt=GetProcessDeltaTime();
    auto motion=at<Unk_Vec4>(player,0x230).m;
    auto q=sub_074a020(at<I32>(player,0x27d4)).m_rot.m;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    auto v=_mm_setr_ps(x*z+w*y,y*z-w*x,-(x*x+y*y),y*z-w*x);
    auto dir=v+v+_mm_setr_ps(0,0,1,0);
    int now=frame();
    auto* ctrl=at<void*>(player,0x1098);
    Unk_ProcessFrames last;
    ((void(*)(Unk_ProcessFrames*,void*))(*(void***)ctrl)[0x48/8])(&last,ctrl);
    auto old=p->m_00.m;
    float d=(now-last.m_value)/300.f<.3f?dot(horizontal(dir)*horizontal(old)):dot(dir*old);
    float angle=acosf(d<=1.f?maximum(d,-1.f):1.f);
    p->m_00.m=dir;
    auto* config=(const Unk_CameraConfig*)g_158a9b0;
    auto* camera=sub_028c7d0(0,&config);
    if(camera && slot<bool>(at<void*>(player,0x1088),0x208)) {
        if(slot<bool>(camera,0x1f0)) {
            p->m_14=p->m_18=0;
            return;
        }
    } else p->m_20=frame();
    int stamp=at<I32>(player->field_b0,0x10);
    auto* item=slot<void*>(player,0x720);
    auto* data=item?sub_06c1070(item):nullptr;
    auto* cfg=data?at<const Unk_PlayerCurves532*>(data,0x150):nullptr;
    if(cfg) {
        float speed2=motion[0]*motion[0]+motion[2]*motion[2];
        float speed=speed2>=1.17549435e-38f?speed2*rsqrt(speed2):0;
        float value=sub_05201d0(cfg,speed,angle*57.29578f/dt,(stamp-p->m_20)/300.f);
        if(value>p->m_10) p->m_10=value;
        else {
            auto* curve=(const U8*)cfg->elapsed;
            auto* points=(const float*)(curve+4);
            float slope=*(const I32*)curve<2?1.f:(points[1]-points[3])/(points[0]-points[2]);
            float step=maximum(__builtin_fabsf(slope)*GetProcessDeltaTime(),0);
            float diff=value-p->m_10;
            p->m_10+=diff<0?maximum(diff,-step):minimum(diff,step);
        }
    } else p->m_10=0;

    float extra=0;
    auto* current=slot<ProcessWeaponBase*>(player,0x718);
    if(current) {
        U32 type=sub_06c11b0(current);
        if(type<=11 && (0x81e&(1u<<type)) && cfg) {
            int clock=frame();
            for(int i=0;i<20;++i) {
                float age=(clock-p->m_24[i])/300.f;
                if(age>cfg->duration) break;
                extra+=(1-age/cfg->duration)*cfg->weight;
            }
            extra=minimum(maximum(extra,0),1);
        }
    }
    float target=minimum(extra+p->m_10,1);
    if(target>p->m_14) {
        float rate=cfg?cfg->rate:10.f;
        float t=dt*rate;
        float decay=1/(1+t+t*(t*.48f)+t*(t*(t*.235f)));
        float diff=p->m_14-target;
        float accel=rate*(p->m_1c+dt*diff);
        p->m_1c=(p->m_1c-dt*accel)*decay;
        p->m_14=target+decay*(diff+accel);
    } else {
        p->m_14=target;
        p->m_1c=0;
    }
    float multiplier=current?current->sub_06c57d0():0;
    p->m_18=maximum(p->m_14,0)*multiplier;
}

// @func 0x00520250
float sub_0520250(const Unk_051fb80* p) {return p->m_14;}

// @func 0x00520260
float sub_0520260(const Unk_051fb80* p) {return p->m_18;}

// @func 0x00520270
void sub_0520270(Unk_051fb80* p)
{
    for(int i=19;i>0;--i) p->m_24[i]=p->m_24[i-1];
    p->m_24[0]=frame();
}
