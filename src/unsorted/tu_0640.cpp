// TU 640, 0x06629f0..0x0662ced, 6 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014ca508[];
void sub_09f7a40(void*,int,const Unk_Vec4*);


// @func 0x006629f0
void* sub_06629f0()
{
    auto* p=::operator new(0x30);
    at<void**>(p,0)=vt_014ca508+2;
    at<bool>(p,8)=false;
    return p;
}


// @func 0x00662a20
void sub_0662a20(void*) {}


// @func 0x00662a30
void sub_0662a30(void* p) { ::operator delete(p); }


// @func 0x00662a40
void sub_0662a40(void*) {}


// @func 0x00662a50
void sub_0662a50(void* p,const Locator& loc)
{
    at<bool>(p,8)=true;
    at<Locator>(p,0x10)=loc;
}


// @func 0x00662a70
void sub_0662a70(void* p,Unk_AnimData* anim)
{
    if (!at<U8>(p,8)) return;
    int a=anim->FindJointIndex(0xc9f91dde);
    if (a<0) return;
    int b=anim->FindJointIndex(0x5c11c590);
    if (b<0) return;
    for (int i=0;i<2;++i) {
        auto q=at<Unk_Vec4>(p,0x20).m;
        float cross=_mm_cvtss_f32(UnkV_Splat1(q)*UnkV_Splat2(q)-UnkV_Splat3(q)*UnkV_Splat0(q));
        float half=(cross+cross+0.f)*0.5f;
        auto axis=i ? _mm_setr_ps(1,0,0,0) : _mm_setr_ps(0,0,1,0);
        auto xyz=axis*_mm_set1_ps(sinf(half));
        auto v=_mm_blend_ps(xyz,_mm_set1_ps(cosf(half)),8);
        Unk_Vec4 rot=v*UnkV_RsqrtNR(UnkV_Dot4(v,v));
        sub_09f7a40((U8*)anim+0x28,i ? b : a,&rot);
    }
}
