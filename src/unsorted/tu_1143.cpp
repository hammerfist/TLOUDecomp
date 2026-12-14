// TU 1143, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1ed60 sym=_ZL11sub_0a1ed60PcmPKcz


// @func 0x00a1ee20 sym=_ZL11sub_0a1ee20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1ed60, sub_0a1ee20)

#include "unk/anim-layer.h"
#include <math.h>

float sub_1085fb0(float,int,int);
struct Unk_Aim1143 {
    uint8_t pad00[0x10];
    uint32_t count;
    uint8_t pad14[0x1c];
    Unk_Vec4 target;
    uint16_t joints[2], parents[2];
    Locator offset[2];
    float limits[4];
};

static float limitAxis(float v,const float* limits)
{
    float angle = asinf(v>1 ? 1 : (v>-1 ? v : -1))*57.29578f;
    if (angle<limits[0]) angle = limits[0];
    if (angle>limits[1]) angle = limits[1];
    return sub_1085fb0(angle*0.017453292f,0,0);
}


// @func 0x00a1ef40
Locator sub_0a1ef40(const Locator* target,Unk_JointChainBase* chain,const Unk_Aim1143* p,unsigned i)
{
    Locator parent = *(const Locator*)sub_0a176b0(chain,p->parents[i]);
    Locator local = p->offset[i];
    auto rot = UnkQ_Mul(parent.m_rot.m,local.m_rot.m);
    auto delta = UnkQ_Mul(UnkQ_Conj(rot),target->m_rot.m);
    auto dir = UnkQ_Rotate(delta,_mm_set_ps(0,1,0,0));
    float x = limitAxis(_mm_cvtss_f32(dir),p->limits);
    float y = limitAxis(_mm_cvtss_f32(UnkV_Splat1(dir)),p->limits+2);
    auto v = _mm_set_ps(y,1,y,x);
    v *= UnkV_RsqrtNR(UnkV_Dot3(v,v));
    auto q = sub_0c6e230(v,_mm_set_ps(0,0,1,0),true);
    return Locator(parent.m_pos.m+UnkQ_Rotate(parent.m_rot.m,local.m_pos.m),UnkQ_Mul(rot,q.m));
}

// @func 0x00a1f410
void sub_0a1f410(Unk_JointChainBase* chain,const void*,const void* data)
{
    auto* p = (const Unk_Aim1143*)data;
    for (unsigned i=0; i<2; ++i) {
        if (p->joints[i]>=p->count) continue;
        Locator aim = *(const Locator*)sub_0a176b0(chain,p->joints[i]);
        auto dir = p->target.m - aim.m_pos.m;
        auto sq = UnkV_Dot3(dir,dir);
        auto forward = UnkQ_Rotate(aim.m_rot.m,_mm_set_ps(0,1,0,0));
        dir = _mm_cvtss_f32(sq)>1e-30f ? dir*UnkV_RsqrtNR(sq) : forward;
        aim.m_rot = sub_0c6e230(dir,_mm_set_ps(0,0,1,0),true);
        Locator loc = sub_0a1ef40(&aim,chain,p,i);
        sub_0a192b0(chain,p->joints[i],loc,true);
    }
}
