// TU 339, 0x29ba90..0x29bf1c, 3 functions. No source path string.
// Camera module inferred from callers in camera-zoom2.cpp.
#include "unk/camera-probes339.h"

using namespace Unk_Camera339;

// INFERRED: each probe is filled through a setter (the original evaluates the start and
// direction before storing either).
static inline void setProbe(Unk_SimpleProbe& q,__m128 start,__m128 dir,float radius)
{
    q.m_start=start;
    q.m_dir=dir;
    q.m_radius=radius;
}

// @func 0x0029ba90
void sub_029ba90(Probes* p,const Unk_Vec4& end,const Unk_Vec4& start,
                 const Unk_Vec4& via,const Unk_Vec4& axis,float nearOffset,float farOffset)
{
    __m128 a=start.m+axis.m*_mm_set1_ps(nearOffset);
    __m128 b=end.m+axis.m*_mm_set1_ps(farOffset);
    __m128 delta=b-a;
    // Q14: the original adds the swapped pair as `vaddps x, swapped, t`.
    __m128 lead=UnkV_NormalizeOr(delta,UnkV_Dot3P(delta,delta),_mm_setzero_ps())*_mm_set1_ps(0.25f);
    setProbe(p->probes[0],a-lead,lead,0.06f);
    setProbe(p->probes[1],a,delta,0.17f);
    setProbe(p->probes[2],a,via.m-a,0.06f);
    setProbe(p->probes[3],via.m,b-via.m,0.06f);
    p->count=4;
    if (sub_0937210(p->job())) sub_0937230(p->job());
    sub_0923e20(p->job(),p->probes,p->count,1,0x800,4);
    U64 mask=!((U8*)&g_1525030)[0x36] ? 0x10205a : 0x10201a;
    auto* player=GetPlayer(0);
    if (!player || (!test(player,0xb50) && !test(player,0xb78))) mask|=4;
    sub_0923d00("",0,"");
    Unk_ProbeFilter28 filter;
    filter.m_layers=mask;
    filter.field_08=0x2000;
    filter.field_10=NULL;
    filter.field_18=0;
    filter.field_20=0;
    sub_0924100(p->job(),p->probes,&filter,p->count);
}

// @func 0x0029bca0
void* sub_029bca0(void* p) { return p; }

// @func 0x0029bcb0
Result sub_029bcb0(Probes* p,Unk_Vec4& eye,const Unk_Vec4& origin,Unk_Vec4& via)
{
    Result result={eye,1.0f};
    if (!sub_0937210(p->job())) return result;
    sub_0923d00("",0,"");
    U64 filter[]={0x10201a,0,0,0,0};
    auto* q=p->probes;
    sub_09241b0(p->job(),q,filter,p->count);
    if (q[0].m_fraction>=0) {
        result.pos=origin;
        result.fraction=1.0f;
        return result;
    }
    __m128 delta=eye.m-origin.m;
    float original=length(delta);
    if (q[1].m_fraction>=0) {
        __m128 scale=_mm_set1_ps(q[1].m_fraction);
        eye=origin.m+delta*scale;
        via=origin.m+(via.m-origin.m)*scale;
    }
    for (int j=2;j<=3;++j) {
        if (q[j].m_fraction>=0)
            eye=origin.m+(eye.m-origin.m)*_mm_set1_ps(q[j].m_fraction);
    }
    float clipped=1.0f-length(eye.m-origin.m)/original;
    result.fraction=_mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(clipped),_mm_setzero_ps()),_mm_set_ss(1)));
    result.pos=eye;
    return result;
}
