// TU 330. Camera obstruction sweep. The state starts at +0x760 in TU 345.
#include "unk/camera.h"
#include "unk/ndphys.h"
#include "unk/bound-frame.h"
void sub_0929d40(const char*,I32,const char*);
void sub_092a4f0(Unk_CastJob*,const Unk_CastProbe90*,U32,const Unk_ProbeFilter28*,U32,I32);

struct Unk_CameraSweep {
    Locator desired;
    Unk_Vec4 pivot,eye;
    float velocity,fraction;
    bool extended;
    U8 pad[7];

    Unk_CastJob* job() { return reinterpret_cast<Unk_CastJob*>(this+1); }
    __m128 displacement() const {
        auto yzx=[](__m128 v) { return _mm_shuffle_ps(v,v,9); };
        auto q=desired.m_rot.m;
        auto v=_mm_setr_ps(0,0,*reinterpret_cast<float*>(g_181a770+0x20),0);
        auto c=q*yzx(v)-yzx(q)*v;
        auto d=yzx(c)*_mm_shuffle_ps(q,q,255)+yzx(q*yzx(yzx(c))-yzx(q*c));
        return desired.m_pos.m+(v+(d+d))-pivot.m;
    }
};
static_assert(sizeof(Unk_CameraSweep)==0x50,"job offset");

// @func 0x00286010
void sub_0286010(void* state,Process* ignore)
{
    auto& s=*static_cast<Unk_CameraSweep*>(state);
    Unk_CastProbe90 probes[10]={};
    __builtin_memset(probes,0,sizeof(probes));
    for (auto& p:probes) {
        p.field_30=-1;
        p.m_radius=.125f;
    }
    probes[0].m_start=s.pivot;
    probes[0].m_dir=s.displacement();
    for (int i=0;i<9;++i) {
        probes[i+1].m_start=s.eye;
        probes[i+1].m_dir=s.pivot.m+probes[0].m_dir.m*_mm_set1_ps(i/9.f)-s.eye.m;
    }
    Unk_ProbeFilter28 filter={};
    filter.m_layers=s.extended?0x17aade:0x17aa1e;
    filter.field_08=0x2000;
    if (ignore) {
        filter.field_10=ignore->m_pHandle;
        filter.field_18=ignore->field_8c;
    }
    sub_0929d40("",0,"");
    sub_092a4f0(s.job(),probes,10,&filter,0,1);
}

// @func 0x002863e0
Locator sub_02863e0(void* state)
{
    auto& s=*static_cast<Unk_CameraSweep*>(state);
    Unk_CastProbe90 probes[10]={};
    __builtin_memset(probes,0,sizeof(probes));
    for (auto& p:probes) p.field_30=-1;
    sub_092a5c0(s.job(),probes,10);
    float target=probes[0].field_30;
    if (target<0) target=1;
    for (int i=9;i>0;--i) {
        if (probes[i].field_30<0) {
            target=(i-1)*.125f;
            break;
        }
    }
    if (s.fraction>target) s.velocity=0;
    else {
        float dt=GetProcessDeltaTime(),x=dt+dt;
        float decay=1.f/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
        float delta=s.fraction-target;
        float step=dt*(s.velocity+(delta+delta));
        s.velocity=decay*(s.velocity-(step+step));
        target+=decay*(delta+step);
    }
    s.fraction=target;
    Locator out;
    out.m_pos=s.pivot.m+_mm_set1_ps(target)*s.displacement();
    out.m_rot=s.desired.m_rot;
    return out;
}

// @func 0x00285fe0
Locator sub_0285fe0(void* state,Process* ignore)
{
    sub_0286010(state,ignore);
    return sub_02863e0(state);
}
