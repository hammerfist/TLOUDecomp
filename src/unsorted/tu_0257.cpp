// TU 257, game/ai, 0x22b0c0..0x22b510, 3 functions. pending4.

#include "unk/process.h"
#include "unk/bound-frame.h"

struct Unk_CriterionReg;
typedef void (*Unk_CriterionEvaluateFn)(void*,void*,void*,void*,int,void*,bool);
extern Unk_CriterionReg g_1586aa8;
void sub_06dae40(Unk_CriterionReg*,Unk_CriterionEvaluateFn,U32);
bool sub_06d4490(void*,void*,U32);

namespace {
template<class T> T& field257(void* base,int offset) {return *(T*)((U8*)base+offset);}
float length257(__m128 v)
{
    auto sq=UnkV_Dot3(v,v);
    return sq[0]>=1.17549435e-38f?(sq*UnkV_RsqrtNR(sq))[0]:0;
}
float saturate257(float x) {return x>0?(x<1?x:1):0;}
}


// @func 0x0022b0c0
void sub_022b0c0(void* criterion,void* results,void*,void* posts,int,void* context,bool)
{
    auto scores=(float*)((U8*)results+0x100);
    if (!(field257<U8>(context,0x250)&1)) {
        for (U32 i=0;i<field257<U32>(results,0xa0);i++) scores[i]=field257<float>(context,0x658);
        return;
    }
    auto target=field257<Unk_Vec4>(context,0x260).m;
    U32 count=field257<U8>(posts,0x1040);
    auto& frame=field257<BoundFrame>(context,0x60);
    auto delta=target-frame.GetLocatorWs().m_pos.m;
    auto fallback=_mm_setr_ps(0,0,1,0);
    float distance=length257(delta);
    auto forward=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),fallback);
    auto side=_mm_setr_ps(-forward[2],0,forward[0],forward[0]);
    side=UnkV_NormalizeOr(side,UnkV_Dot3(side,side),fallback);
    for (U32 i=0;i<count;i++) {
        if (!sub_06d4490(posts,results,i)) {
            scores[i]=field257<float>(context,0x658);
            continue;
        }
        auto point=field257<Unk_Vec4>(posts,0x500+i*16).m;
        auto origin=frame.GetLocatorWs().m_pos.m;
        float base=field257<float>(context,0x658);
        if (!(distance>length257(point-target)+1)) {
            scores[i]=base;
            continue;
        }
        auto offset=point-origin;
        float along=UnkV_Dot3(offset,forward)[0];
        float across=__builtin_fabsf(UnkV_Dot3(offset,side)[0]);
        float limit=field257<float>(criterion,0x10);
        float span=limit<distance?limit:distance;
        float rise=saturate257(along/span);
        float fall=saturate257((along-span)/span);
        float lateral=saturate257(across/field257<float>(criterion,0x14));
        float score=(rise+(1-rise)*base)*((1-fall)+.5f*fall);
        scores[i]=score*((1-lateral)+lateral*field257<float>(criterion,0x18));
    }
}
// Single ret.

// @func 0x0022b500
void sub_022b500() {}

// @func 0x0022b510
void sub_022b510()
{
    sub_06dae40(&g_1586aa8,sub_022b0c0,StringToStringId("ai-criterion-cover-in-front-region",true));
}
