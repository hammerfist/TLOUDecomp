// TU 339, 0x29ba90..0x29bf1c, 3 functions. No source path string.
// Camera module inferred from callers in camera-zoom2.cpp.
#include "unk/camera-probes339.h"

using namespace Unk_Camera339;

// @func 0x0029ba90
void sub_029ba90(Probes* p,const Unk_Vec4& end,const Unk_Vec4& start,
                 const Unk_Vec4& via,const Unk_Vec4& axis,float nearOffset,float farOffset)
{
    __m128 a=start.m+axis.m*_mm_set1_ps(nearOffset);
    __m128 b=end.m+axis.m*_mm_set1_ps(farOffset);
    __m128 delta=b-a;
    __m128 lead=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setzero_ps())*_mm_set1_ps(0.25f);
    auto* q=p->probes;
    q[0].m_start=a-lead;
    q[0].m_dir=lead;
    q[0].m_radius=0.06f;
    q[1].m_start=a;
    q[1].m_dir=delta;
    q[1].m_radius=0.17f;
    q[2].m_start=a;
    q[2].m_dir=via.m-a;
    q[2].m_radius=0.06f;
    q[3].m_start=via;
    q[3].m_dir=b-via.m;
    q[3].m_radius=0.06f;
    p->count=4;
    if (sub_0937210(p->job())) sub_0937230(p->job());
    sub_0923e20(p->job(),q,p->count,1,0x800,4);
    U64 mask=((U8*)&g_1525030)[0x36] ? 0x10201a : 0x10205a;
    auto* player=GetPlayer(0);
    if (!player || (!test(player,0xb50) && !test(player,0xb78))) mask|=4;
    sub_0923d00("",0,"");
    U64 filter[]={mask,0x2000,0,0,0};
    sub_0924100(p->job(),q,filter,p->count);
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
