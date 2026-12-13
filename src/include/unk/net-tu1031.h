#pragma once
#include "unk/sce-net.h"
#include "unk/bound-frame.h"
#include <math.h>

namespace Unk_PredictMotion {
using Predictor=Unk_NetPredictor;
inline float elapsed(const Predictor* p,const uint32_t* frame) {
    return int32_t(*frame-p->field_20)/300.f;
}
inline float angle(__m128 dot) {
    return acosf(_mm_cvtss_f32(_mm_min_ss(_mm_max_ss(dot,_mm_set_ss(-1)),_mm_set_ss(1))));
}
inline float decay(float x) {
    return 1.f/(1.f+x+x*(x*0.48f)+x*(x*(x*0.235f)));
}
inline void spring(float& value,float& slope,float target,float stiffness,float dt,float attenuation) {
    float diff=value-target;
    float step=dt*(slope+stiffness*diff);
    slope=attenuation*(slope-stiffness*step);
    value=target+attenuation*(diff+step);
}
inline __m128 axisX(__m128 q) {
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),2*(x*y+w*z));
}
inline __m128 axisZ(__m128 q) {
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x));
}
inline __m128 lateral(__m128 v) {
    __m128 yzxx=_mm_permute_ps(v,9);
    return _mm_permute_ps(yzxx*_mm_setr_ps(0,1,0,0)-v*_mm_setr_ps(1,0,0,0),9);
}
inline __m128 rotation(const Predictor* p,const uint32_t* frame) {
    if (!p->field_24) return _mm_setr_ps(0,0,0,1);
    float half=elapsed(p,frame)*p->field_2c*0.5f;
    float s=_FSin(half,0),c=_FSin(half,1);
    __m128 delta=_mm_setr_ps(0,s,0,c);
    delta*=UnkV_RsqrtNR(UnkV_Dot4(delta,delta));
    __m128 q=p->field_10,neg=_mm_setzero_ps()-q;
    __m128 i=_mm_shuffle_ps(q,neg,0x1b);
    __m128 j=_mm_permute_ps(_mm_blend_ps(neg,q,9),0x4e);
    __m128 k=_mm_permute_ps(_mm_blend_ps(neg,q,10),0xb1);
    return ((q*UnkV_Splat3(delta)+i*UnkV_Splat0(delta))+j*UnkV_Splat1(delta))+k*UnkV_Splat2(delta);
}
inline __m128 position(const Predictor* p,const uint32_t* frame,bool curved) {
    if (!p->field_24) return _mm_setzero_ps();
    float dt=elapsed(p,frame);
    float turn=fabsf(p->field_34);
    if (!curved || turn<0.001f) return p->field_00+_mm_set1_ps(dt)*p->m_velocity;
    __m128 horizontal=p->m_velocity*_mm_setr_ps(1,0,1,0);
    __m128 len2=UnkV_Dot3(horizontal,horizontal);
    float inverse=1.f/turn;
    float radius=inverse*_mm_cvtss_f32(UnkV_SafeSqrt(len2));
    float sweep=dt/inverse;
    float forward=radius*_FSin(sweep,0);
    float side=(1.f-_FSin(sweep,1))*radius;
    side*=p->field_34<0?-1.f:p->field_34==0?0.f:1.f;
    __m128 dir=UnkV_NormalizeOr(horizontal,len2,axisZ(p->field_10));
    float dy=dt*p->m_velocity[1];
    return _mm_setr_ps(0,dy,0,dy)+(p->field_00+(dir*_mm_set1_ps(forward)+lateral(dir)*_mm_set1_ps(side)));
}
}
