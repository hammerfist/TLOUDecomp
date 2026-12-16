// TU 1111, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009f4e70 sym=_ZL11sub_09f4e70PcmPKcz


// @func 0x009f4f30 sym=_ZL11sub_09f4f30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f4e70, sub_09f4f30)
#include "unk/anim-layer.h"
#include "unk/startup.h"

float sub_09dbeb0(uint32_t type,float t);
static inline float clampFade(float t) { return !(t<=1) ? 1 : (t>=0 ? t : 0); }

// @func 0x009f5050
void AnimLayer::vf_30(void*,float dt)
{
    float w=1;
    if (m_30>0) {
        m_30-=dt;
        w=sub_09dbeb0(m_3c,clampFade((m_34-m_30)/m_34));
    }
    if (g_1524d10[0x2f]) {
        m_fade=1;
        return;
    }
    if (!(w>0)) w=0;
    if (w>1) w=1;
    m_fade=w*m_2c+(1-w)*m_38;
}

// @func 0x009f5110
void AnimLayer::vf_38() {}

// @func 0x009f5120
void sub_09f5120(AnimLayer* p,uint8_t mode,float target,float time)
{
    if (target>0 && p->m_3d) return;
    if (target==p->m_2c && time==p->m_34) return;
    p->m_2c=clampFade(target);
    const float t=time<0 ? 0 : time;   // Q14: stores in the original order (+0x34, +0x3c, +0x30)
    p->m_34=t;
    p->m_3c=mode;
    p->m_30=t;
    p->m_38=p->m_fade;
}

// @func 0x009f5190
void sub_09f5190(AnimLayer* p,float value)
{
    const float v=clampFade(value);
    p->m_2c=v;   // Q14: +0x2c stored before +0x28, as the original
    p->m_fade=v;
    p->m_30=0;
    p->m_34=0;  // The store at +0x30 clears both fade timers.
}
