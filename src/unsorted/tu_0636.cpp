// TU 636, 0x0659b40..0x0659e8c, 3 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/gamelib-script.h"
extern float g_1600ea8;
extern Unk_ScriptNativeRecord g_1600eb0;
Character* GetPlayer(I32);
bool sub_066cda0(void*,Unk_Vec4*);


// @func 0x00659b40
bool sub_0659b40(Unk_Vec4* out)
{
    if (!(g_1600ea8>0.01f)) return false;
    auto* player=GetPlayer(0);
    if (!player) return false;
    auto* mount=at<void*>(player,0x1180);
    if (!mount) return false;
    auto* horse=slot<void*>(mount,0x88);
    if (!horse) return false;
    auto* ctrl=at<void*>(horse,0x698);
    Unk_Vec4 target;
    if (!ctrl || !sub_066cda0(ctrl,&target)) return false;
    float t=g_1600ea8;
    t=!(t<=1) ? 1 : t<0 ? 0 : t;
    auto q=sub_0cd19b0(_mm_setr_ps(0,0,0,1),target,_mm_set1_ps(t)).m;
    float limit=at<float>(at<void*>(horse,0xb0),0x18)*0.5235987756f;
    if (!(limit<0.05235987756f)) limit=0.05235987756f;
    auto n=UnkV_Dot3(q,q);
    auto axis=UnkV_NormalizeOr(q,n,_mm_setr_ps(1,0,0,0));
    float angle=2*atan2f(_mm_cvtss_f32(UnkV_SafeSqrt(n)),_mm_cvtss_f32(UnkV_Splat3(q)));
    if (angle < -limit) angle=-limit;
    if (!(angle<=limit)) angle=limit;
    auto v=_mm_blend_ps(axis*_mm_set1_ps(sinf(angle*0.5f)),_mm_set1_ps(cosf(angle*0.5f)),8);
    *out=v*UnkV_RsqrtNR(UnkV_Dot4(v,v));
    return true;
}


// @func 0x00659df0
Unk_ScriptValue sub_0659df0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    g_1600ea8=it.NextFloat(0,g_1520714);
    return Unk_SV(0);
}


// @func 0x00659e50
void sub_0659e50()
{
    RECON_REGISTER_NATIVE(g_1600eb0,"horse-set-spline-camera-assist",sub_0659df0);
}
