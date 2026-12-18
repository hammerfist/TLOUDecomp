// TU 633, 0x06573f0..0x0657ea8, 11 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/region.h"
#include "unk/startup.h"
#include "unk/state-script.h"
extern void* vt_014c9bd8[];
extern U32 g_1156a40;
void sub_084b110(I32,U32,bool,float,float);
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);


// @func 0x006573f0
void* sub_06573f0()
{
    auto* p=::operator new(0x100);
    at<void**>(p,0)=vt_014c9bd8+2;
    at<bool>(p,12)=false;
    at<U32>(p,8)=0;
    at<float>(p,16)=-1;
    sub_0936f00(job(p,0x20));
    at<U32>(p,0xf0)=g_1156a40;
    at<float>(p,0xf4)=0;
    return p;
}


// @func 0x00657450
void sub_0657450(void* p)
{
    at<void**>(p,0)=vt_014c9bd8+2;
    sub_0927c10(job(p,0x20));
}


// @func 0x00657470
void sub_0657470(void* p)
{
    sub_0657450(p);
    ::operator delete(p);
}


// @func 0x006574a0
void sub_06574a0(void*) {}


// @func 0x006574b0
bool sub_06574b0(void*,const Unk_AnimStateLayer* layer)
{
    return sub_09cd890(layer)==0x7859d802 || sub_09cd890(layer)==0x9f874995;
}


// @func 0x006574f0
void sub_06574f0(void* p,bool flag) { at<bool>(p,12)=flag; }


// @func 0x00657500
void sub_0657500(void* p,const Locator& loc)
{
    at<bool>(p,8)=at<bool>(p,10)=false;
    float& nearest=at<float>(p,16);
    nearest=-1;
    int count=at<I32>(g_1524a70.field_48,0x68);
    auto dir=forward(loc.m_rot.m);
    for (int i=0;i<count;++i) {
        auto* level=at<void**>(g_1524a70.field_48,0x70)[i];
        auto** list=at<Unk_Region**>(level,0x1a0);
        if (!list) continue;
        // The image preloads +8 and uses the same offset for its first reload.
        int next=1;
        for (auto* r=list[1];r;r=at<Unk_Region**>(level,0x1a0)[next++]) {
            if (!sub_0806410(r,0x3de433b4)) continue;
            Unk_Vec4 a=loc.m_pos.m+dir;
            Unk_Vec4 b=loc.m_pos.m+dir*_mm_set1_ps(3);
            Unk_Vec4 c=loc.m_pos.m+dir*_mm_set1_ps(5);
            if (DoesSegmentIntersect(r,&b,&c,false)) at<bool>(p,8)=true;
            if (DoesSegmentIntersect(r,&a,&b,false)) at<bool>(p,10)=true;
            auto delta=sub_0807480(r).m-loc.m_pos.m;
            float distance=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
            if (nearest<0 || nearest>distance) nearest=distance;
        }
    }
}


// @func 0x00657790
void sub_0657790(void* p,const Locator& loc)
{
    auto* j=job(p,0x20);
    begin(j,3);
    auto a=_mm_setr_ps(0,2.15f,3,2.15f);
    auto b=_mm_setr_ps(0,1.4f,8.5f,1.4f);
    sphere(j,0,point(loc,a),point(loc,b),0.75f,0x80002);
    static const Unk_Vec4 offset(_mm_setr_ps(0,0,-2,0));
    sphere(j,1,point(loc,a+offset.m),point(loc,b+offset.m),0.75f,0x80002);
    sphere(j,2,point(loc,_mm_setr_ps(0,2.15f,1,2.15f)),point(loc,a),0.75f,0x80002);
    sub_09370e0(j,"",0,"",3);
}


// @func 0x00657b80
void sub_0657b80(void* p)
{
    auto* j=job(p,0x20);
    if (!sub_0937210(j)) return;
    sub_0927f80(j);
    at<bool>(p,9)=sub_0937810(j,0,0) || sub_0937810(j,2,0);
    at<bool>(p,11)=sub_0937810(j,1,0);
}


// @func 0x00657bf0
float sub_0657bf0(void* p)
{
    float d=at<float>(p,16);
    if (d<0) return 1;
    float t=(d-5)/10;
    t=t>0 ? t : 0;
    return (t<1 ? t : 1)*0.4f+0.6f;
}


// @func 0x00657c40
void sub_0657c40(void* p,Unk_AnimStateLayer* layer,void* side,bool force,bool track)
{
    auto& instance=at<U32>(p,0xf0);
    auto& strength=at<float>(p,0xf4);
    if (sub_09cdfa0(layer,instance)) {
        instance=g_1156a40;
        sub_084b110(0,0xe7c8e688,false,1,strength);
        Unk_BoxedValue a={},b={},c={},d={};
        sub_0777390(&g_1642b90,strength>1 ? 0x966a4373 : 0x38e14482,&a,&b,&c,&d);
    }
    bool far=at<bool>(p,8),near=at<bool>(p,10);
    if (force ? far || near : !at<bool>(p,9) && far) {
        U32 id=at<bool>(p,12) ? 0x28cd9269 : 0x7859d802;
        if (sub_09ccfd0(layer,id)) {
            sub_09ce110(layer,255);
            U32 handle=sub_09cd8e0(layer,id,nullptr,-1);
            if (track) { instance=handle; strength=0.9f; }
            return;
        }
    }
    if (near && !at<bool>(p,11) && (at<bool>(side,17) || at<bool>(side,16) || at<bool>(p,12))
        && sub_09ccfd0(layer,0x9f874995)) {
        sub_09ce110(layer,255);
        U32 handle=sub_09cd8e0(layer,0x9f874995,nullptr,-1);
        if (track) { instance=handle; strength=1.8f; }
    }
}
