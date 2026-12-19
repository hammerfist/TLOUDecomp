// TU 336, 0x0289f10..0x028ba9a, 11 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/game-player.h"
#include "unk/ndphys.h"
#include "unk/ndlib-io.h"
#include "unk/render.h"
#include "unk/startup.h"
#include "unk/level.h"
#include <math.h>
#include <string.h>

inline void* operator new(size_t,void* p) noexcept { return p; }
Character* GetPlayer(I32);
bool sub_04a5130(Character*);
bool sub_04a5160(Character*);
Unk_Vec4 sub_04a52d0(Character*);
struct Unk_NdMessageManager;
float sub_0842a90(const Unk_NdMessageManager*);
void* sub_0bc4c30(U32);
float sub_0753620(const void*,U32);
float sub_07536a0(const void*,U32);
float GetProcessDeltaTime();
void sub_0c6eb80(Unk_Vec4*,const Unk_Vec4&);
Unk_Vec4 sub_0cd1360(float,float,float,int);
float sub_1085fb0(float,I32,I32);
void sub_092a240(Unk_CastJob*,const Unk_Vec4*,const Unk_Vec4*,float,const Unk_ProbeFilter28*,U32,I32);
extern U8 g_156feb0[];
extern const Unk_CameraConfig* const g_1512d20;
extern Unk_TypeRecord g_158a0a8;
extern U8 g_158a2a0[];

namespace Unk_CameraLook {
using V=Unk_Vec4;
template<typename T> inline T& at(const void* p,int n) { return *(T*)((U8*)p+n); }
inline Process* resolve(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec,h.m_id); }
inline Locator pivot(Process* p) {
    return (*(Locator(***)(Process*,U32))p)[0x258/8](p,0xb7483642);
}
inline float wrap(float x) {
    x=fmodf(x,360);
    return x<-180 ? x+360 : x>180 ? x-360 : x;
}
inline float blendAngle(float a,float b,float t) {
    if (a-b>=180) b+=360;
    else if (a-b<=-180) b-=360;
    return wrap(a*(1-t)+b*t);
}
inline __m128 unit(__m128 v) { return v*UnkV_RsqrtNR(UnkV_Dot3(v,v)); }
inline void updateObject(void* p) {
    if (!p) return;
    U32 bit=at<U32>(g_156feb0,0x14);
    if (!(at<U64>(at<void*>(p,0x38),32+8*(bit>>6))&(U64(1)<<(bit&63))) ||
        (at<U8>(p,0x494)&2)) return;
    V ones=_mm_set1_ps(1);
    (*(void(***)(void*,V*,int))p)[0x298/8](p,&ones,1);
}
struct StartInfo : Unk_CameraStartInfo { V focus; bool enabled=false; };
static_assert(__builtin_offsetof(StartInfo,focus)==0x60,"focus");
}
using namespace Unk_CameraLook;

class CameraLookAround : public CameraControl {
public:
    V focus;
    bool tracking,field_1e1,initialized;
    U32 messageId,overrideId;
    V velocity;
    float speed;
    alignas(16) U8 settings[0xb0];
    float fov;
    U32 spawner;
    U8 pad_2c8[24];
    CameraLookAround() : velocity(_mm_setzero_ps()) {}
    ~CameraLookAround() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    void vf_1c0() override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    bool vf_208() override;
    void sub_028b850(U32);
    bool sub_028b860();
};
static_assert(sizeof(CameraLookAround)==0x2e0,"factory size");
static_assert(__builtin_offsetof(CameraLookAround,settings)==0x210,"settings");
static_assert(__builtin_offsetof(CameraLookAround,fov)==0x2c0,"fov");

// @func 0x00289f10
void* CameraLookAround_TypeFactory(void*,void* p) {
    if (!p) p=::operator new(0x2e0);
    return new(p) CameraLookAround;
}

// @func 0x00289f60
Unk_CameraBlend CameraLookAround::vf_188(const Unk_CameraStartInfo& info) {
    auto blend=sub_0742b10(info);
    if (!resolve(info.m_hTarget)) return blend;
    auto player=GetPlayer(m_screenIndex);
    blend.m_time.m_value=90;
    blend.m_curve=2;
    auto& start=static_cast<const StartInfo&>(info);
    tracking=start.enabled;
    if (tracking) focus=start.focus;
    if (field_118==g_1512d20) {
        tracking=false;
        if (player) {
            Unk_04a4fb0Out found;
            auto pos=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
            if (sub_04a4fb0(&found,&pos)) {
                auto point=sub_04a52d0(player);
                float duration=at<float>(at<void*>(&g_1524a70,0x78),0xc0);
                if (duration<0) {
                    auto& view=g_172db10[m_screenIndex];
                    auto dir=unit(point.m-view.m_loc.m_pos.m);
                    float alignment=UnkV_Dot3(dir,at<V>(&view,0x260).m)[0];
                    if (alignment<.8f) {
                        float t=(alignment+.3f)/1.1f;
                        t=t<0 ? 0 : t>1 ? 1 : t;
                        duration=(1-t)*1.6f+t*.3f;
                    }
                }
                if (duration>=0) blend.m_time.m_value=(I32)(duration*300);
                focus=point;
                tracking=true;
            }
        }
    }
    auto target=resolve(info.m_hTarget);
    field_d0.m_pRec=target ? target->m_pHandle : nullptr;
    field_d0.m_id=target ? target->field_8c : 0;
    field_e8.b3=1;
    field_1e1=initialized=false;
    overrideId=messageId=0;
    velocity=_mm_setzero_ps();
    speed=1;
    auto mgr=at<Unk_NdMessageManager*>(&g_1524a70,0x78);
    spawner=at<U32>(mgr,0xbc);
    fov=sub_0842a90(mgr);
    if (auto receiver=resolve(at<Unk_ProcessHandle>(g_15f5110,0x198))) {
        Unk_BoxedValue out,blank={};
        sub_0a71ca0(&out,nullptr,0,0x7cf197f4,receiver->m_pHandle,receiver->field_8c,
                    &blank,&blank,&blank,&blank);
        if (out.m_type && (U32)out.m_value) messageId=(U32)out.m_value;
    }
    field_e4=overrideId ? overrideId : messageId ? messageId : field_1e1 ? 0x4b42bca7 : 0x95ba9c77;
    return blend;
}

// @func 0x0028a450
bool CameraLookAround::vf_190(const Unk_CameraStartInfo& info) { return CameraControl::vf_190(info); }

// @func 0x0028a460
void CameraLookAround::vf_1c0() {
    CameraControl::vf_1c0();
    sub_0bca9e0(&g_1a7b950,this);
}

// @func 0x0028a490
Unk_CameraLocation CameraLookAround::vf_1b8(const Unk_CameraLocation& input) {
    if (g_158a2a0[0xb0]) memcpy(settings,g_158a2a0,sizeof settings);
    else {
        memcpy(settings,sub_0bc4c30(field_e4),sizeof settings);
        memcpy(g_158a2a0,settings,sizeof settings);
    }
    auto player=GetPlayer(m_screenIndex);
    if (player && field_118==g_1512d20 && sub_04a5130(player)) {
        auto pos=at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos;
        Unk_04a4fb0Out found;
        if (sub_04a4fb0(&found,&pos)) {
            updateObject(found.m_10);
            updateObject(found.m_18);
            updateObject(found.m_20);
            updateObject(found.m_08);
        }
    }
    if (!initialized) {
        if (!settings[0x8c] && !settings[0x8d] &&
            !at<bool>(at<void*>(&g_1524a70,0x78),0x9a) &&
            !at<bool>(at<void*>(&g_1524a70,0x10),0x32)) {
            U8 on=1;
            g_1a7b950=1;
            sub_0bc9f30(&g_1a7b950,&on,100,this,1);
            if (!at<bool>(&g_1a7b940,12)) sub_0ba1770(&g_1a7b940,100000);
        }
        initialized=true;
    }
    if (settings[0x8d]) tracking=false;
    auto target=resolve(field_d0);
    auto controls=(const U8*)&input+0x54;
    float x=sub_0753620(controls,m_screenIndex),y=sub_07536a0(controls,m_screenIndex);
    V angles;
    sub_0c6eb80(&angles,input.m_loc.m_rot);
    const float degrees=57.29578f,radians=.01745329252f;
    float pitch=wrap(angles.m[0]*degrees),yaw=wrap(angles.m[1]*degrees);
    auto cfg=[&](int n){ return at<float>(settings,n); };
    if (tracking) {
        if (sub_04a5160(player)) focus=sub_04a52d0(player);
        auto dir=unit(focus.m-pivot(target).m_pos.m);
        float t=at<float>(&input,0x78);
        yaw=blendAngle(yaw,wrap(atan2f(dir[0],dir[2])*degrees),t);
        auto flat=_mm_blend_ps(dir,_mm_setzero_ps(),2);
        float horizontal=UnkV_SafeSqrt(UnkV_Dot3(flat,flat))[0];
        pitch=blendAngle(pitch,wrap(-atan2f(dir[1],horizontal)*degrees),t);
    } else {
        yaw=wrap(yaw-cfg(0x84)*speed*GetProcessDeltaTime()*x);
        pitch=wrap(pitch+cfg(0x88)*speed*GetProcessDeltaTime()*y);
    }
    float lo=wrap(cfg(0x80)),hi=wrap(cfg(0x7c));
    pitch=wrap(_mm_min_ss(_mm_max_ss(_mm_set_ss(pitch),_mm_set_ss(lo)),_mm_set_ss(hi))[0]);
    float yawRad=yaw*radians;
    float cy=sub_1085fb0(yawRad,1,0),sy=sub_1085fb0(yawRad,0,0);
    auto aroundY=[&](float a,float b,float c) {
        return _mm_setr_ps(cy*a+sy*c,b,-sy*a+cy*c,0);
    };
    auto shoulder=aroundY(cfg(0x60),cfg(0x64),cfg(0x68));
    float orbit=wrap(pitch+5)*radians;
    float cp=sub_1085fb0(orbit,1,0),sp=sub_1085fb0(orbit,0,0);
    auto offset=aroundY(0,sp*cfg(0x78),-cp*cfg(0x78))+shoulder;
    Locator loc;
    loc.m_pos=pivot(target).m_pos.m+offset;
    loc.m_rot=sub_0cd1360(pitch*radians,yawRad,0,0);
    Unk_CameraLocation result(loc);

    auto local=field_1e1 ? _mm_setzero_ps() : _mm_setr_ps(cfg(0x6c),cfg(0x70),cfg(0x74),cfg(0x70));
    auto frame=pivot(target);
    V start=frame.m_pos.m+UnkQ_Rotate(frame.m_rot.m,local);
    V delta=loc.m_pos.m-start.m;
    alignas(16) U8 storage[0xd0];
    auto job=(Unk_CastJob*)storage;
    sub_0936f00(job);
    Unk_ProbeFilter28 filter={0x1000da,0x2000,target->m_pHandle,target->field_8c,0,0};
    sub_0929d40("",0,"");
    sub_092a240(job,&start,&delta,.3f,&filter,0,1);
    float hit=sub_092a3a0(job,nullptr);
    float len=UnkV_SafeSqrt(UnkV_Dot3(delta.m,delta.m))[0];
    float fraction=_mm_max_ss(_mm_set_ss(hit<0 ? 1 : hit),_mm_set_ss(0.f/len))[0];
    auto desired=start.m+delta.m*_mm_set1_ps(fraction);

    // Critically damp the displacement between the incoming camera and the cast endpoint.
    float dt=GetProcessDeltaTime(),k=dt*5000;
    auto decay=_mm_set1_ps(1/(1+k+.48f*k*k+.235f*k*k*k));
    auto diff=input.m_loc.m_pos.m-desired;
    auto rate=_mm_set1_ps(5000);
    auto step=_mm_set1_ps(dt)*(velocity.m+diff*rate);
    velocity=(velocity.m-step*rate)*decay;
    loc.m_pos=desired+(diff+step)*decay;
    loc.m_rot=result.m_loc.m_rot;
    auto entity=sub_07a0730(g_1524a70.field_48,spawner);
    if (entity && spawner) {
        loc=sub_0795d20(entity);
        int def=0;
        auto entry=sub_079ea80(at<Unk_EntityDbTable*>(entity,0x68),0x9bb8717f);
        if (entry && sub_079eb40(entry,&def)==1) {
            auto d=focus.m-loc.m_pos.m;
            auto facing=UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,1,0));
            V direction=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),facing);
            loc.m_rot=sub_0c6e230(direction,_mm_setr_ps(0,1,0,0),true);
        }
    }
    result=Unk_CameraLocation(loc);
    result.m_fov=fov>0 ? fov : cfg(0x48);
    sub_0927c10(job);
    return result;
}

// @func 0x0028b840
bool CameraLookAround::vf_208() { return tracking; }

// @func 0x0028b850
void CameraLookAround::sub_028b850(U32 id) { overrideId=id; }

// @func 0x0028b860
bool CameraLookAround::sub_028b860() { return true; }

// @func 0x0028b870 sym=_ZN16CameraLookAroundD2Ev
// @func 0x0028b880 sym=_ZN16CameraLookAroundD0Ev
CameraLookAround::~CameraLookAround() {}

extern U32 g_158a0a0;
static const char kLook[]="CameraLookAround";

// @func 0x0028b8a0 sym=_GLOBAL__sub_I_tu_0336.cpp
static struct Unk_Init336 {
    Unk_Init336() {
        g_158a0a0=0;
        auto id=StringToStringId(kLook,true);
        sub_0beb8e0(&g_158a0a8,(void*)kLook,id,CameraLookAround_TypeFactory,0x10000,
                    StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158a0a8,g_1520448);
    }
} s_init336;
StartInfo g_158a140;
Unk_CameraConfig g_158a1c0("kCameraLookAround",kLook,&g_158a140,0x80,Unk_CameraKind(2,0),Unk_CameraPriority(2));
StartInfo g_158a1f0;
Unk_CameraConfig g_158a270("kCameraContextualLook",kLook,&g_158a1f0,0x80,Unk_CameraKind(2,0),Unk_CameraPriority(2));
static struct Unk_Reset336 { Unk_Reset336() { g_158a2a0[0xb0]=0; } } s_reset336;
