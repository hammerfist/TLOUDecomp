// TU 1031, seven remaining sample and motion routines from net-predictor.cpp.
// Signed turns are measured around Y. Frame units are 1/300 s.
#include "unk/net-tu1031.h"
using namespace Unk_PredictMotion;

// @func 0x00999c70
void sub_0999c70(Predictor* p,const Unk_Vec4* sample,const uint32_t* frame)
{
    __m128 q=sample->m;
    __m128 prev=p->field_24?p->field_10:q;
    float delta=angle(UnkV_Dot4(prev,q));
    float dt=elapsed(p,frame);
    if (dt>0.001f) {
        if (_mm_cvtss_f32(UnkV_Dot3(axisX(prev),axisZ(q)))<0) delta=-delta;
        spring(p->field_2c,p->field_28,delta/dt,5,dt,decay(dt*5));
    }
}

// @func 0x00999e70
void sub_0999e70(Predictor* p,const Unk_Vec4* sample,const uint32_t* frame)
{
    __m128 delta=sample->m-(p->field_24?p->field_00:sample->m);
    __m128 velocity=p->m_velocity;
    __m128 a=delta*UnkV_RsqrtNR(UnkV_Dot3(delta,delta));
    __m128 b=velocity*UnkV_RsqrtNR(UnkV_Dot3(velocity,velocity));
    float turn=angle(UnkV_Dot3(a,b));
    float dt=elapsed(p,frame);
    if (dt>0.001f) {
        if (_mm_cvtss_f32(UnkV_Dot3(delta,lateral(velocity)))<0) turn=-turn;
        __m128 time=_mm_set1_ps(dt);
        __m128 target=delta*UnkV_RecipNR(time);
        float attenuation=decay(dt*20);
        __m128 diff=velocity-target;
        __m128 rate=_mm_set1_ps(20);
        __m128 step=time*(p->field_40+rate*diff);
        p->field_40=_mm_set1_ps(attenuation)*(p->field_40-rate*step);
        p->m_velocity=target+_mm_set1_ps(attenuation)*(diff+step);
        spring(p->field_34,p->field_30,turn,20,dt,attenuation);
    }
}

// @func 0x00999990
void sub_0999990(Predictor* p,const Locator* loc,const uint32_t* frame)
{
    if (*frame==uint32_t(p->field_20)) return;
    uint32_t stamp=*frame;
    Unk_Vec4 q=loc->m_rot;
    sub_0999c70(p,&q,&stamp);
    Unk_Vec4 pos=loc->m_pos;
    stamp=*frame;
    sub_0999e70(p,&pos,&stamp);
    p->field_00=pos.m;
    p->field_10=loc->m_rot.m;
    p->field_20=stamp;
    p->field_24=true;
}

// @func 0x0099a110
Unk_Vec4 sub_099a110(const Predictor* p,const uint32_t* frame)
{
    return rotation(p,frame);
}

// @func 0x0099a2a0
Unk_Vec4 sub_099a2a0(const Predictor* p,const uint32_t* frame)
{
    return position(p,frame,true);
}

// @func 0x0099a630
Locator sub_099a630(const Predictor* p,const uint32_t* frame)
{
    __m128 pos=position(p,frame,true);
    return Locator(pos,rotation(p,frame));
}

// @func 0x0099a9f0
Locator sub_099a9f0(const Predictor* p,const uint32_t* frame)
{
    __m128 pos=position(p,frame,false);
    return Locator(pos,rotation(p,frame));
}
