// TU 743, 0x0751f30..0x0752a9c, 13 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-recon.h"
using namespace Unk_Cam;
struct Unk_SemiSettings : Unk_CameraSettings {
    I32 mode;
    U8 pad[12];
    const char* axes;
};
class CameraControlSemiFixed : public CameraControl {
public:
    ~CameraControlSemiFixed();
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    EntitySpawner* sub_0752080(Unk_SemiSettings*,U32,U32);
    void sub_0752210(Process*,U32,const Locator&);
    void sub_0752320(int,bool);
    void sub_0752330(Unk_SemiSettings*,const EntitySpawner*);
    void sub_07523d0(Unk_Vec4*);
    void sub_07523e0(Unk_Vec4*);
    void sub_07523f0();
    Locator base,from,to,aim;
    Unk_SemiSettings settings;
    Unk_Vec4 target,pos;
    bool axis[3];
};
static_assert(sizeof(CameraControlSemiFixed)==0x300,"factory size");

// @func 0x00751f30 sym=_ZL34CameraControlSemiFixed_TypeFactoryPvS_
__attribute__((used)) static void* CameraControlSemiFixed_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x300);
    return new(mem) CameraControlSemiFixed;
}

// @func 0x00751f70
Unk_CameraBlend CameraControlSemiFixed::vf_188(const Unk_CameraStartInfo& info)
{
    auto result=sub_0742b10(info);
    sub_0752080(&settings,info.m_dcSettingsId?info.m_dcSettingsId:0xac2be7c6,info.m_spawnerId);
    Locator loc=info.field_50?info.m_loc:settings.m_loc;
    sub_0752210(Unk_ProcessFromHandle(info.m_hTarget),info.m_spawnerId,loc);
    return result;
}

// @func 0x00752080
EntitySpawner* CameraControlSemiFixed::sub_0752080(Unk_SemiSettings* out,U32 key,U32 id)
{
    *out=*(const Unk_SemiSettings*)dc(key);
    auto* spawner=sub_07a0730(g_1524a70.field_48,id);
    sub_0752330(out,spawner);
    return spawner;
}

// @func 0x00752210
void CameraControlSemiFixed::sub_0752210(Process* target,U32 id,const Locator& loc)
{
    assign(field_d0,target);
    field_e8.m_all|=0x28;
    const char* text=id && settings.axes ? settings.axes : "";
    axis[0]=strchr(text,'x')||strchr(text,'X');
    axis[1]=strchr(text,'y')||strchr(text,'Y');
    axis[2]=strchr(text,'z')||strchr(text,'Z');
    base=loc;
}

// @func 0x00752320
void CameraControlSemiFixed::sub_0752320(int index,bool on) { axis[index]=on; }

// @func 0x00752330
void CameraControlSemiFixed::sub_0752330(Unk_SemiSettings* out,const EntitySpawner* s)
{
    sub_07429b0(out,s);
    if (!s || !s->m_pProps) return;
    auto* props=s->m_pProps;
    auto* a=sub_079ea80(props,0x065e47dc);
    if (a) out->mode=sub_079eb40(a,&out->mode);
    const char* none=nullptr;
    auto* b=sub_079ea80(props,0xc912c842);
    out->axes=b ? sub_079ebd0(b,&none) : nullptr;
}

// @func 0x007523d0
void CameraControlSemiFixed::sub_07523d0(Unk_Vec4* out) { *out=settings.field_30; }

// @func 0x007523e0
void CameraControlSemiFixed::sub_07523e0(Unk_Vec4* out) { *out=settings.field_20; }

// @func 0x007523f0
void CameraControlSemiFixed::sub_07523f0()
{
    if (field_c8) from=settings.m_loc;
    if (auto* p=resolve(field_d0)) {
        to.m_pos=targetPoint(p);
        to.m_rot=at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot;
        aim.m_pos=from.m_pos;
        aim.m_rot=sub_0c6e230(to.m_pos.m-from.m_pos.m,Y(),true);
    } else aim=from;
    target=to.m_pos.m+UnkQ_Rotate(from.m_rot.m,settings.field_30.m);
    pos=from.m_pos.m+UnkQ_Rotate(from.m_rot.m,settings.field_20.m);
}

// @func 0x00752630
Unk_CameraLocation CameraControlSemiFixed::vf_1b8(const Unk_CameraLocation&)
{
    sub_07523f0();
    int count=axis[0]+axis[1]+axis[2];
    if (count==1 || count==2) {
        bool enabled=count==1;
        __m128 a=_mm_setr_ps(axis[0]==enabled,axis[1]==enabled,axis[2]==enabled,axis[1]==enabled);
        a=UnkQ_Rotate(base.m_rot.m,a);
        if (enabled) a*=UnkV_RsqrtNR(UnkV_Dot3(a,a));
        __m128 projection=a*UnkV_Dot3(target.m-base.m_pos.m,a);
        pos=enabled ? base.m_pos.m+projection : target.m-projection;
    } else pos=base.m_pos;
    pos=pos.m+UnkQ_Rotate(base.m_rot.m,settings.field_20.m);
    return Unk_CameraLocation(pos,target.m-pos.m,settings.m_fov);
}

// @func 0x00752940 sym=_ZN22CameraControlSemiFixedD2Ev
// @func 0x00752950 sym=_ZN22CameraControlSemiFixedD0Ev
CameraControlSemiFixed::~CameraControlSemiFixed() {}

static const char kName[]="CameraControlSemiFixed";
extern Unk_TypeRecord g_163a1b0;

// @func 0x00752970 sym=_GLOBAL__sub_I_tu_0743.cpp
static void registerType()
{
    auto id=StringToStringId(kName,true);
    auto parent=StringToStringId("CameraControl",true);
    sub_0beb8e0(&g_163a1b0,(void*)kName,id,CameraControlSemiFixed_TypeFactory,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_163a1b0,g_1520448);
}
static struct Unk_Init743 { Unk_Init743() { registerType(); } } s_init743;
Unk_CameraStartInfo g_163a240;
Unk_CameraConfig g_163a2a0("kCameraSemiFixed",kName,&g_163a240,0x60,Unk_CameraKind(2,0),Unk_CameraPriority(2));
