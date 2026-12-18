// TU 1068, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009b5ce0 sym=_ZL11sub_09b5ce0PcmPKcz


// @func 0x009b5da0 sym=_ZL11sub_09b5da0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b5ce0, sub_09b5da0)
#include "unk/anim-layer.h"

using Layer=Unk_AnimSimpleLayer;
using Simple=Unk_AnimSimpleInstance;
void sub_09e03e0(Simple*,float);
void sub_0a0cac0(void*,bool,bool,bool,bool,void*,float,float,float);

// @func 0x009b5ec0
bool Unk_AnimSimpleLayer::vf_20() const { return m_numActive && m_active[0]; }

// @func 0x009b5ee0
const Simple* sub_09b5ee0(const Layer* p) { return p->m_numActive ? p->m_active[0] : nullptr; }

// @func 0x009b5ef0
Simple* sub_09b5ef0(Layer* p) { return p->m_numActive ? p->m_active[0] : nullptr; }

static inline void trim(Layer* p)
{
    bool full=false;
    uint32_t n=p->m_numActive;
    for (uint32_t i=0;i<n;++i) {
        if (!full) {
            if (sub_09e0370(p->m_active[i])==1) {
                p->m_numActive=i+1;
                full=true;
            }
        } else {
            uint32_t j=0;
            while (j<p->m_numInstances && p->m_pInstances+j!=p->m_active[i]) ++j;
            p->m_used[j>>6]&=~(1ull<<(j&63));
        }
    }
}

// @func 0x009b5f00
void sub_09b5f00(Layer* p) {trim(p);}

// @func 0x009b5fd0
void sub_09b5fd0() {} // original ret

// @func 0x009b5fe0
void sub_09b5fe0(Layer* p,float dt)
{
    for (uint32_t i=0;i<p->m_numActive;++i) sub_09e03e0(p->m_active[i],dt);
}

// @func 0x009b6030
void sub_09b6030(Layer* p) {p->m_used[0]=0; p->m_numActive=0;}

// @func 0x009b6050
void sub_09b6050(AnimLayer* layer,void* control,float dt)
{
    auto* p=(Layer*)layer;
    for (uint32_t i=0;i<p->m_numActive;++i) __builtin_prefetch(p->m_active[i]);
    trim(p);
    sub_09b5fe0(p,dt);
    if (p->m_b5 && p->m_numActive) {
        auto* current=p->m_active[0];
        if (current && !sub_09e03a0(current) && sub_09e0140(current)==1) {
            sub_09f5120(layer, 0, p->m_b0, p->m_b4);
            p->m_b5=0;
        }
    }
    trim(p);
    p->AnimLayer::vf_30(nullptr,dt);
    if (p->m_fade==0 && p->m_2c==0) {
        sub_09b6030(p);
        return;
    }
    for (uint32_t i=0;i<p->m_numActive;++i) {
        auto* instance=p->m_active[i];
        auto* anim=instance->m_pAnim;
        if (!anim) continue;
        auto* track=*(void**)((uint8_t*)anim+0x48);
        if (!track) continue;
        float last=(float(sub_09e01d0(instance))-1)*(30*anim->field_28->field_2c);
        float start=sub_09e0150(instance)*last;
        float end=sub_09e0140(instance)*last;
        sub_0a0cac0(track,instance->m_88>=0,sub_09e03a0(instance),false,i==0,control,start,end,last);
    }
}
