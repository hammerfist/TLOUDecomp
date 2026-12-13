// TU 341, 0x2a6ee0..0x2a82bc, 9 functions. No source path string.
// CameraControlExplosionDeath is registered by the static initializer at 0x2a8190.
#include "unk/camera-death341.h"

// @func 0x002a6ee0
void* CameraControlExplosionDeath_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x2c0);
    return new (mem) CameraControlExplosionDeath;
}

// @func 0x002a6f40
Unk_CameraBlend CameraControlExplosionDeath::vf_188(const Unk_CameraStartInfo& info)
{
    sub_0742b10(info);
    auto* p=Unk_ProcessFromHandle(info.m_hTarget.m_pRec,info.m_hTarget.m_id);
    height=radius=1.0f;
    follow=!g_15f5110[0x172];
    locked=false;
    field_d0.m_pRec=p ? p->m_pHandle : nullptr;
    field_d0.m_id=p ? p->field_8c : 0;
    field_e8.m_all|=8;
    adjust=false;
    // The following frame copy assumes a valid process in the original.
    initial=target=*(BoundFrame*)((U8*)p+0xd0);
    velocity=_mm_setzero_ps();
    void* attachments=sub_07e05f0(p);
    Unk_AttachIndex point(255);
    if (sub_0a053b0(attachments,&point,0x8e1d5eef))
        target.SetLocatorWs(GetLocator(attachments,point));
    else target.sub_0a7c000(sub_07dcbe0((NdGameObject*)p));
    if (*(float*)(g_15f5110+0x40)>10000.f && g_158ac88) {
        if (g_158ac89) {
            auto& view=g_172db10[m_screenIndex];
            auto pos=view.m_loc.m_pos.m+((Unk_Vec4*)((U8*)&view+0x260))->m*_mm_set1_ps(5);
            target.sub_0a7c000(pos+target.sub_0a7c430().m_pos.m);
        }
        locked=true;
    }
    checkRegion(p);
    Unk_CameraBlend blend;
    Unk_Vec4 end=g_172db10[0].m_loc.m_pos;
    blend.m_time.m_value=sub_02a72d0(end) ? 0 : 300;
    blend.m_curve=2;
    return blend;
}

// @func 0x002a72d0
bool CameraControlExplosionDeath::sub_02a72d0(const Unk_Vec4& end)
{
    auto* p=subject();
    auto fn=*(Locator(**)(Process*,U32))(*(U8**)p+0x258);
    Unk_Vec4 center=fn(p,0xfb430ff).m_pos;
    Unk_DeathFilter filter={0x10209e,0x2000,0,0,0};
    sub_0923d00("",0,"");
    Unk_Vec4 d=end.m-center.m;
    if (!(_SimpleProbe(&center,&d,nullptr,&filter,0.35f,false,0,0)>=0)) return false;
    locked=true;
    Unk_Vec4 pos=initial.GetLocatorWs().m_pos;
    if (!sub_02a7c40(pos,center,filter)) return false;
    initial.sub_0a7c000(pos);
    adjust=true;
    return true;
}

// @func 0x002a74a0
Unk_CameraLocation CameraControlExplosionDeath::vf_198(const Unk_CameraLocation& loc)
{
    return loc;
}

// @func 0x002a74e0
Unk_CameraLocation CameraControlExplosionDeath::vf_1b8(const Unk_CameraLocation& loc)
{
    Process* p=subject();
    if (!p) return loc;
    Unk_Vec4 pos=loc.m_loc.m_pos;
    if (adjust) {
        pos=initial.GetLocatorWs().m_pos;
        adjust=false;
    }
    bool moving=*(float*)(g_15f5110+0x40)>10000.f && follow;
    if (follow && !(moving && g_158ac88)) {
        void* attachments=sub_07e05f0(p);
        Unk_AttachIndex point(255);
        if (sub_0a053b0(attachments,&point,0x8e1d5eef)) {
            auto aim=GetLocator(attachments,point).m_pos.m;
            auto delta=target.GetLocatorWs().m_pos.m-aim;
            float dt=*(float*)((U8*)g_156a480+0x1c8);
            float x=dt*20.0f;
            float decay=1.0f/(1+x+x*(0.48f*x)+x*(x*(0.235f*x)));
            auto step=(_mm_set1_ps(20)*delta+velocity.m)*_mm_set1_ps(dt);
            velocity=(velocity.m-step*_mm_set1_ps(20))*_mm_set1_ps(decay);
            target.sub_0a7c000(aim+(delta+step)*_mm_set1_ps(decay));
        } else target.sub_0a7c000(sub_07dcbe0((NdGameObject*)p));
    }
    if (!follow) target.sub_0a7c150(Unk_Binding());
    if (!locked) {
        if (sub_0a7f240(p)==0x6a3a8c4c) locked=true;
        else if (!locked) checkRegion(p);
    }
    if (!locked) {
        auto delta=_mm_blend_ps(target.GetLocatorWs().m_pos.m-pos.m,_mm_setzero_ps(),2);
        auto sq=delta*delta;
        float len=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq)));
        float weight=_mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss((len-2)/5),_mm_setzero_ps()),_mm_set_ss(1)));
        auto candidate=pos.m+delta*_mm_set1_ps(GetProcessDeltaTime()*(3*weight+(1-weight)*0));
        Unk_DeathFilter filter={0x10209e,0x2000,0,0,0};
        sub_0923d00("",0,"");
        Unk_Vec4 d=candidate-pos.m;
        if (_SimpleProbe(&pos,&d,nullptr,&filter,0.35f,false,0,0)>=0) locked=true;
        else pos=candidate;
    }
    if (moving) pos.m+=target.sub_0a7c430().m_pos.m;
    auto q=loc.m_loc.m_rot.m;
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto a=x*y-w*z,b=y*z+w*x,c=_mm_setzero_ps()-(x*x+z*z);
    auto v=_mm_unpackhi_ps(_mm_unpackhi_ps(a,b),c);
    Unk_Vec4 up=v+v+_mm_setr_ps(0,1,0,0);
    auto d=target.GetLocatorWs().m_pos.m-pos.m;
    Unk_Vec4 dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0));
    return Unk_CameraLocation(Locator(pos.m,sub_0c6e230(dir,up,true).m));
}

// @func 0x002a7c40
bool CameraControlExplosionDeath::sub_02a7c40(Unk_Vec4& result,const Unk_Vec4& center,Unk_DeathFilter filter)
{
    Unk_SimpleProbe probes[12];
    for (auto& probe:probes) {
        auto& hit=probe.m_result;
        hit.m_normal=_mm_setzero_ps();
        hit.m_surface=0;
        hit.m_t=-1;
        hit.m_hBody={};
        hit.m_hRec=nullptr;
        hit.m_hPid=0;
        *(U32*)probe.pad_80=0;
    }
    for (U32 i=0;i<12;++i) {
        float angle=i*0.5235987756f;
        float x=center.m[0]+radius*cosf(angle);
        float y=center.m[1]+height;
        float z=center.m[2]+radius*sinf(angle);
        probes[i].m_start=center;
        probes[i].m_dir=_mm_setr_ps(x,y,z,0)-center.m;
        probes[i].m_radius=0.35f;
    }
    sub_0923d00("",0,"");
    _SimpleProbeBatched(probes,&filter,12,0,7);
    for (auto& probe:probes) {
        if (probe.m_fraction<0) {
            result=probe.m_start.m+probe.m_dir.m;
            return true;
        }
    }
    return false;
}

// @func 0x002a8160 sym=_ZN27CameraControlExplosionDeathD2Ev
// @func 0x002a8170 sym=_ZN27CameraControlExplosionDeathD0Ev
CameraControlExplosionDeath::~CameraControlExplosionDeath() {}

Unk_TypeRecord g_158ab70;
static const char kExplosionDeath[]="CameraControlExplosionDeath";

// @func 0x002a8190 sym=_GLOBAL__sub_I_tu_0341.cpp
static struct Unk_Init341 {
    Unk_Init341() {
        auto id=StringToStringId(kExplosionDeath,true);
        sub_0beb8e0(&g_158ab70,(void*)kExplosionDeath,id,CameraControlExplosionDeath_TypeFactory,
                    0x10000,StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158ab70,g_1520448);
    }
} s_init341;
Unk_CameraStartInfo g_158ac00;
Unk_CameraConfig g_158ac60("kCameraExplosionDeath",kExplosionDeath,&g_158ac00,0x60,
                            Unk_CameraKind(5,0),Unk_CameraPriority(2));
