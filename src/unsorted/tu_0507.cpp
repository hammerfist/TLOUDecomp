// TU 507, 0x4e0540..0x4e0a62, one function. No path string.
// Between player-weapon-gets.cpp and procedural-cover-spline.cpp.
// Called from 0x4a932e after AddProbeQuery. Cast directions use the first light.
#include "unk/player-probes.h"

namespace {
struct PlayerLightJob {
    alignas(16) U8 bytes[0xd0];
    Unk_CastJob* get() {return (Unk_CastJob*)bytes;}
    PlayerLightJob() {sub_0935bc0(get());}
    ~PlayerLightJob() {sub_0037240(get());}
};

struct PlayerLightProbes {
    Unk_CastProbe90 ray[8];
    PlayerLightProbes() {
        for(auto& r:ray) {
            r.m_start=r.m_dir=_mm_setzero_ps();
            r.m_radius=0;
            r.field_30=-1;
            r.field_40=r.field_50=r.field_60=r.field_70=_mm_setzero_ps();
            r.field_80=0;
        }
    }
};
}

// @func 0x004e0540
void sub_04e0540(Character* player)
{
    if(!((U8*)g_156a488)[0x3530]) return;
    auto* sys=(Unk_AttachSystem*)sub_07e05f0(player);
    if(!sys) return;
    const U32 names[]={0x9c4fb3b0,0x4f62cd9d,0x8e1d5eef,0x1ec37151};
    Unk_AttachIndex index[4]={0,0,0,0};
    Unk_Vec4 points[4];
    for(int i=0;i<4;i++) index[i]=FindPointIndexById(sys,names[i]);
    for(int i=0;i<4;i++) points[i]=GetAttachPosition(sys,index[i]);
    auto* light=sub_0a607c0((const Unk_LightSet*)(g_1512e98+0x650));
    if(!light || !(light[0x30]&8)) return;
    auto* v=(const float*)(light+0x18);
    auto dir=_mm_setr_ps(v[0],v[1],v[2],v[1]);
    static PlayerLightJob job;
    static PlayerLightProbes probes;
    if(sub_0935fa0(job.get())) sub_092a090(job.get(),probes.ray,8);
    for(int i=0;i<8;i++) {
        auto& ray=probes.ray[i];
        ray.m_start=points[i/2];
        ray.m_radius=.001f;
        ray.m_dir=dir*_mm_set1_ps((i&1)?500.f:-500.f);
    }
    sub_0929d40("",0,"");
    Unk_ProbeFilter28 filter={};
    filter.m_layers=0xffffde;
    sub_0929fd0(job.get(),probes.ray,8,&filter,0,1);
}
