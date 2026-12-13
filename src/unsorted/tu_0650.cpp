// TU 650, 0x066d660..0x066ddf9, 1 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

bool sub_0669ef0(Process*);
Unk_Vec4 sub_0669fe0(Process*);
struct Unk_HorseHistory {
    struct Frame { float dt,value; };
    int head,tail,count,pad;
    Frame* frames;
    int capacity;
    void append(float dt,float value) {
        if (count==capacity) {
            --count;
            if (++head==capacity) head=0;
        }
        frames[tail]={dt,value};
        if (++tail==capacity) tail=0;
        ++count;
    }
    float sample(float age) const {
        if (count<=0) return 0;
        float elapsed=0;
        for (int i=count-1;i>=0;i--) {
            auto f=frames[(head+i)%capacity];
            if (elapsed+f.dt>=age) {
                if (!i) return f.value;
                auto prev=frames[(head+i-1)%capacity];
                float t=(age-elapsed)/f.dt;
                return (1-t)*f.value+t*prev.value;
            }
            elapsed+=f.dt;
        }
        return frames[head].value;
    }
};
static float horseClamp(float x,float low=0,float high=1) {
    return x<low ? low : x>high ? high : x;
}
static void horseFilter(float& x,float& v,float goal,float rate,float dt) {
    float t=rate*dt;
    float decay=1/(1+t+.48f*t*t+.235f*t*t*t);
    float d=x-goal,step=dt*(v+d*rate);
    v=(v-rate*step)*decay;
    x=goal+(d+step)*decay;
}

// @func 0x0066d660
void sub_066d660(Process* p)
{
    auto ac=sub_07dcc00((NdGameObject*)p);
    if (!ac) return;
    auto data=sub_09fa7b0(ac);
    if (!data) return;
    auto layer=sub_09fad80(ac);
    if (!layer) return;
    float dt=GetProcessDeltaTime();
    auto state=sub_09fbd30(layer);
    bool relative=state && !(at<U8>((void*)state,0xfc)&4);
    auto& frame=at<BoundFrame>(p,0xd0);
    auto f=forward(frame.GetLocatorWs().m_rot.m);
    auto& last=at<float>(p,0x580);
    float yaw=atan2f(f[0],f[2]);
    float delta=wrap((yaw-last)*57.29578f);
    last=yaw;
    auto motion=sub_0669fe0(p).m;
    float speed=_mm_cvtss_f32(UnkV_Dot3(f,motion));
    float side=powf(f[2]*motion[0]-f[0]*motion[2],3);
    if (speed<-.2f) side=horseClamp(side*10,-1,1);
    float turn=0;
    if (relative) {
        auto loc=frame.GetLocatorWs();
        auto v=motion;
        if (_mm_cvtss_f32(UnkV_Dot3(v,v))>.01f) {
            v=UnkQ_InvRotate(loc.m_rot.m,v);
            turn=wrap(atan2f(v[0],v[2])*57.29578f)/180;
        }
    } else turn=delta/(dt>1e-5f ? dt : 1e-5f)/140;
    auto& blend=at<float>(p,0x3f0);
    blend+=horseClamp(turn-blend,-2.5f*dt,2.5f*dt);
    auto& smoothed=at<float>(p,0x3f8);
    horseFilter(smoothed,at<float>(p,0x3f4),speed,5,dt);
    bool useTurn=sub_0669ef0(p);
    auto& value=at<float>(p,0x400);
    horseFilter(value,at<float>(p,0x3fc),useTurn ? turn : side,sub_0669ef0(p) ? 10 : 5,dt);
    auto& history=at<Unk_HorseHistory>(p,0x408);
    if (dt>0) history.append(dt,value);
    at<float>(data,0x84)=horseClamp(blend);
    at<float>(data,0x88)=horseClamp(-blend);
    at<float>(data,0x8c)=horseClamp(.5f-.5f*smoothed);
    float age=sub_0669ef0(p) ? .2f : .4f*(1-at<float>(p,0x56c));
    float delayed=history.sample(age);
    float weight=powf(fabsf(delayed),1.f/3)*(delayed>=0 ? 1 : -1);
    at<float>(data,0x90)=horseClamp(.5f-.425f*weight);
}
