// TU 736, 0x0738f90..0x073abad, 11 functions.
// No source path string. Module inferred from neighbouring camera TUs.
#include "unk/camera-pose-recon.h"
using namespace Unk_Cam;
extern U8 g_162d0a8,g_162d0a9,g_162d0aa,g_1520550,g_1520551,g_1524a48[];
I32 sub_0749b10(Unk_CameraManager*);
Process* sub_07496b0(Unk_CameraManager*);
Clock* sub_0a74fc0();
void sub_0a44aa0(Unk_Joypad*,bool,U32);
struct ManualStart:Unk_CameraStartInfo {
    Unk_Vec4 target;
    bool useTarget=false,orbit=false;
};
class CameraControlManual:public CameraControl {
public:
    CameraControlManual();
    ~CameraControlManual() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    bool vf_218() override;
    bool vf_238() override;
    bool vf_250() override;
    Locator parentPose(Process*);
    U8 data[0x2a0-0x1cc];
};
static_assert(sizeof(CameraControlManual)==0x2a0,"Manual camera");

// @func 0x00738f90 sym=_ZL31CameraControlManual_TypeFactoryPvS_
__attribute__((used)) static void* CameraControlManual_TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(0x2a0);
    return new(mem) CameraControlManual;
}

// @func 0x00739000
CameraControlManual::CameraControlManual()
{
    at<U32>(this,0x1f0)=0;
    at<U32>(this,0x1f8)=0;
    at<Unk_ProcessHandle>(this,0x280).m_pRec = nullptr;
    at<Unk_ProcessHandle>(this,0x280).m_id = 0;
    vec(this,0x200)=_mm_setzero_ps();
}

// @func 0x00739060
Unk_CameraBlend CameraControlManual::vf_188(const Unk_CameraStartInfo& info)
{
    const auto& s=(const ManualStart&)info;
    at<U32>(this,0x1cc)=s.orbit;
    fl(this,0x1ec)=0;
    field_e8.b1=1;
    auto& view=g_172db10[m_screenIndex];
    if (s.field_50 && s.useTarget) {
        __m128 d=vec(&s,0x20)-vec(&s,0x60);
        store3(this,0x1dc,_mm_setzero_ps()-d*UnkV_RsqrtNR(UnkV_Dot3(d,d)));
        fl(this,0x1e8)=length3(d);
        store3(this,0x1d0,vec(&s,0x60));
        at<Locator>(this,0x240)=Unk_CameraLocation(Unk_Vec4(vec(&s,0x20)),Unk_CamPoint(vec(&s,0x60))).m_loc;
    } else {
        store3(this,0x1dc,_mm_setzero_ps()-vec(&view,0x260));
        fl(this,0x1e8)=0;
        store3(this,0x1d0,vec(&view,0));
        at<Locator>(this,0x240)=view.m_loc;
    }
    at<Locator>(this,0x260)=at<Locator>(this,0x240);
    memset((U8*)this+0x200,0,32);
    sub_074f560();
    at<U32>(this,0x1fc)=at<U32>(this,0x1f8)=0;
    at<Locator>(this,0x220)=identity();
    return sub_0742b10(s);
}

// @func 0x00739320
Locator CameraControlManual::parentPose(Process* p)
{
    Locator pose=identity();
    if (p) {
        for (;;) {
            auto* next=at<Process*(*)(Process*)>(*(void**)p,0x438)(p);
            if (!next || next==p) break;
            p=next;
        }
        auto& frame=at<BoundFrame>(p,0xd0);
        if (at<U8>(&g_1525030,0x26)) pose=frame.GetLocatorWs();
        else {
            pose=*frame.GetParentSpace();
            if (auto* body=getBody(p)) pose=at<Locator>(body,0);
        }
        if (at<U8>(&g_1525030,0x27)) vec(&pose,16)=W();
    }
    auto& h=at<Unk_ProcessHandle>(this,0x280);
    if (resolve(h)!=p) {
        at<Locator>(this,0x240)=relative(at<Locator>(this,0x260),pose);
        assign(h,p);
        at<Locator>(this,0x220)=pose;
    }
    return pose;
}

// @func 0x007395f0
Unk_CameraLocation CameraControlManual::vf_1b8(const Unk_CameraLocation& input)
{
    auto& worldLoc=at<Locator>(this,0x260);
    if (g_162d0a8) return Unk_CameraLocation(worldLoc);
    int index=sub_0749b10(sub_0748060(m_screenIndex));
    bool top=at<U8>(&input,0x50);
    if (!top && field_120==1) return input;
    auto* clocks=(U8*)g_1524a70.field_18;
    if (!sub_0aebb90(g_181a770)) sub_0a44aa0((Unk_Joypad*)(clocks+0x1780),false,2);
    if (top && field_120==1) {
        if (index==2 || index==3) index-=2;
    } else if (index==3) index=5;
    else if (index==2) index=clocks[0x1150] || sub_0aebb90(g_181a770)?4:5;
    alignas(16) U8 pad[0x310];
    memcpy(pad,clocks+0x830+index*0x310,sizeof(pad));
    U32 buttons=at<U32>(pad,0xe0);
    alignas(16) U8 data[32];
    sub_07534c0(data,(Unk_Joypad*)pad);
    if (g_1520551) fl(data,12)=-fl(data,12);
    auto* context=at<U8*>(&g_1524a70,0x20);
    if (context[0x17] && (buttons&0x20)) at<U64>(data,0)=0;
    float dt=fl(clocks,0x138);
    if (g_1524a48[3]) dt/=fl(clocks,0x24);
    auto* settings=&g_1525030;
    __m128 sticks=vec(data,0);
    if (at<U8>(settings,0x31)) {
        float t=10*dt;
        __m128 decay=_mm_set1_ps(1/(1+t+0.48f*t*t+0.235f*t*t*t));
        auto& velocity=vec(this,0x200);
        __m128 delta=_mm_permute_ps(vec(this,0x210)-sticks,0x4e);
        __m128 step=(velocity+delta*_mm_set1_ps(10))*_mm_set1_ps(dt);
        velocity=(velocity-step*_mm_set1_ps(10))*decay;
        sticks+=_mm_permute_ps(delta+step,0x4e)*decay;
    }
    vec(this,0x210)=sticks;
    auto* previous=resolve(at<Unk_ProcessHandle>(this,0x280));
    Process* target=nullptr;
    if (at<U8>(settings,0x25)) {
        auto* player=(NdGameObject*)sub_07496b0(sub_0748060(0));
        if (!player) target=previous;
        else if (auto* body=player->sub_07cdf20()) target=sub_0a6c2d0(body);
    }
    if (at<U8>(settings,0x24)) target=sub_0a75a60(sub_0a73e90());
    else if (at<U8>(settings,0x30)) target=nullptr;
    Locator pose=parentPose(target);
    auto& local=at<Locator>(this,0x240);
    __m128 q=vec(&local,16);
    Unk_Vec4 angles;
    sub_0c6eb80(&angles,Unk_Vec4(q));
    float speed=1,turn=1;
    if (buttons&0x200) { speed=buttons&0x800?25:5; turn=1.5f; }
    else {
        if (buttons&0x800) speed=0.25f;
        at<U32>(this,0x1f0)=at<U32>(sub_0a74fc0(),0x10);
    }
    bool locked=at<U8>(at<void*>(context,0x30),0xa8) && !g_1520550;
    if (locked || g_162d0a9) speed=turn=0;
    float scale=dt*speed*fl(settings,8);
    float rise=locked?0:((buttons&0x400?1:0)-(buttons&0x100?1:0))*4*scale*fl(settings,12);
    __m128 motion=rotate3(q,Y())*_mm_set1_ps(rise)-rotate3(q,X())*_mm_set1_ps(6*scale*fl(this,0x210));
    float forward=6*scale*fl(this,0x214);
    if (at<U32>(this,0x1cc)) {
        float d=fl(this,0x1e8)+forward;
        fl(this,0x1e8)=d>0.5f?d:0.5f;
    } else motion-=rotate3(q,Z())*_mm_set1_ps(forward);
    constexpr float rad=0.017453293f;
    float yaw=fl(&angles,4)*57.29578f-180*dt*turn*fl(this,0x218);
    float pitch=clamp(fl(&angles,0)*57.29578f+90*dt*turn*fl(this,0x21c),-85,85);
    __m128 direction=rotate3(halfAngle(Y(),yaw*rad*0.5f),rotate3(halfAngle(X(),pitch*rad*0.5f),Z()));
    if (at<U8>(settings,0x28)) {
        auto& last=at<Locator>(this,0x220);
        __m128 t=_mm_set1_ps(fl(settings,0x2c));
        vec(&pose,0)=vec(&last,0)+(vec(&pose,0)-vec(&last,0))*t;
        at<Unk_Vec4>(&pose,16)=sub_0cd19b0(at<Unk_Vec4>(&last,16),at<Unk_Vec4>(&pose,16),Unk_Vec4(t));
        last=pose;
    }
    __m128 parentQ=vec(&pose,16);
    Unk_CameraLocation result(Unk_Vec4(vec(&pose,0)+rotate3(parentQ,motion+vec(&local,0))),
                              Unk_Vec4(rotate3(parentQ,direction)),Unk_Vec4(rotate3(parentQ,Y())));
    if (at<U8>(settings,0x32)) {
        float& roll=fl(this,0x1ec);
        if (!at<U32>(context,0x20) && fl(&input,0x78)==1) {
            if (buttons&0x80) roll+=90*fl(clocks,0x1c8);
            else if (buttons&0x40) roll-=90*fl(clocks,0x1c8);
            else if (buttons&0x30) roll=0;
        }
        Locator loc=result.m_loc;
        __m128 axis=rotate3(vec(&loc,16),Z());
        vec(&loc,16)=multiply(halfAngle(axis,roll*rad*0.5f),vec(&loc,16));
        result=Unk_CameraLocation(loc);
    }
    worldLoc=result.m_loc;
    local=relative(worldLoc,pose);
    if (g_162d0aa)
        result=Unk_CameraLocation(at<Unk_Camera1f4>(this,0x1f4).sub_0750310(m_screenIndex,worldLoc,1,true));
    fl(&result,0x40)=fl(settings,0x40);
    return result;
}

// @func 0x0073a990
bool CameraControlManual::vf_218() { return false; }
// @func 0x0073a9a0
bool CameraControlManual::vf_238() { return false; }
// @func 0x0073a9b0
bool CameraControlManual::vf_250() { return true; }
// @func 0x0073a960 sym=_ZN19CameraControlManualD2Ev
// @func 0x0073a970 sym=_ZN19CameraControlManualD0Ev
CameraControlManual::~CameraControlManual() {}

static const char kName[]="CameraControlManual";
extern Unk_TypeRecord g_162ceb8;

// @func 0x0073a9c0 sym=_GLOBAL__sub_I_tu_0736.cpp
static void registerType()
{
    auto id=StringToStringId(kName,true);
    auto parent=StringToStringId("CameraControl",true);
    sub_0beb8e0(&g_162ceb8,(void*)kName,id,CameraControlManual_TypeFactory,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_162ceb8,g_1520448);
}
static struct Unk_Init736 { Unk_Init736() { registerType(); } } s_init736;
ManualStart g_162cf50;
Unk_CameraConfig g_162cfd0("kCameraManual",kName,&g_162cf50,0x80,Unk_CameraKind(5,0xffffffe),Unk_CameraPriority(4));
ManualStart g_162d000;
Unk_CameraConfig g_162d080("kCameraManualBase",kName,&g_162d000,0x80,Unk_CameraKind(5,0),Unk_CameraPriority(1));
