// TU 333, 0x0287450..0x0289bd5, 17 functions. No source path string.
// game/camera inferred from neighbouring units. Reconstructed by gplead.
#include "unk/camera.h"


#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"
#include "unk/ndlib-util.h"
#include "unk/ndlib-io.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include <math.h>

inline void* operator new(size_t,void* p) noexcept { return p; }
Character* sub_0042de0(ScriptArgIterator*,int,int);
Process* sub_049c950(Process*);
void* sub_0bc4c30(U32);
float sub_1085fb0(float,I32,I32);
extern U32 g_1588a78,g_1588a7c[2];
extern Unk_TypeRecord g_1588a88;

namespace Unk_MeleeCamera {
using V=Unk_Vec4;
using Vec=__m128;
template<class T> inline T& at(const void* p,int n) { return *(T*)((U8*)p+n); }
template<class R> inline R slot(void* p,int n) { return at<R(*)(void*)>(*(void**)p,n)(p); }
inline Process* resolve(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h.m_pRec,h.m_id); }
// Q14: resolve through the handle overload; the call sites that use it read the handle as one value.
inline Process* resolveH(const Unk_ProcessHandle& h) { return Unk_ProcessFromHandle(h); }
inline void bind(Unk_ProcessHandle& h,Process* p) {
    h.m_pRec=p ? p->m_pHandle : nullptr;
    h.m_id=p ? p->field_8c : 0;
}
inline Locator world(Process* p) { return at<BoundFrame>(p,0xd0).GetLocatorWs(); }
inline Vec up() { return _mm_setr_ps(0,1,0,0); }
inline Vec unit(Vec v) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,0,1,0)); }
inline Vec flat(Vec v) { return _mm_blend_ps(v,_mm_setzero_ps(),10); }
inline float dot(Vec a,Vec b) { return UnkV_Dot3(a,b)[0]; }
inline float wrap(float x) {
    x=fmodf(x,360);
    return x<-180 ? x+360 : x>180 ? x-360 : x;
}
inline float heading(Vec v) { return wrap(atan2f(v[0],v[2])*57.29578f); }
inline bool anchor(Process* p,V& out) {
    U8 index=255;
    auto obj=(NdGameObject*)p;
    if (!sub_0a053b0(sub_07e3df0(obj),&index,0x4f62cd9d)) return false;
    out=GetLocator(sub_07e3df0(obj),index).m_pos;
    return true;
}
inline Process* action(Process* p) {
    auto player=sub_049c950(p);
    return player ? slot<Process*>(player,0x7f8) : nullptr;
}
inline bool alternate(Process* a) { return at<I16>(sub_05d4110(a),24)<0; }
inline float decay(float x) { return 1/(1+x+.48f*x*x+.235f*x*x*x); }
struct Spring {
    V velocity;
    float limit;
    void reset(float n) { velocity=_mm_setzero_ps(); limit=n; }
    Vec update(Vec current,Vec goal,float speed,float dt) {
        auto d=goal-current;
        float len=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        auto start=current;
        if (len>0) start+=d*_mm_set1_ps((len<limit ? len : limit)/len);
        auto diff=start-goal,k=_mm_set1_ps(speed),gain=_mm_set1_ps(decay(speed*dt));
        auto step=_mm_set1_ps(dt)*(velocity.m+diff*k);
        velocity=gain*(velocity.m-k*step);
        return current+((goal+gain*(diff+step))-start);
    }
};
}
using namespace Unk_MeleeCamera;

class T1CameraControlMelee : public CameraControl {
public:
    V aim,eye,focus,desired;
    bool first;
    Spring eyeSpring,aimSpring;
    V direction;
    float angle,angularVelocity;
    Unk_CameraHandle partner;
    Unk_Camera1f4 additives;
    I32 start;
    float field_290;
    alignas(16) U8 jobData[0xd0];
    U8 pad_370[16];
    Unk_CastJob* job() { return (Unk_CastJob*)jobData; }
    T1CameraControlMelee() : angularVelocity(0),start(0) {
        eyeSpring.reset(0);
        aimSpring.reset(0);
        sub_0936f00(job());
    }
    ~T1CameraControlMelee() override;
    Unk_CameraBlend vf_188(const Unk_CameraStartInfo&) override;
    bool vf_190(const Unk_CameraStartInfo&) override;
    void vf_1a8(const Unk_CameraLocation&) override;
    Unk_CameraLocation vf_1b8(const Unk_CameraLocation&) override;
    void vf_78(Unk_Event*) override;
    virtual bool vf_258();
    void sub_0287c10();
    void sub_0287fd0(V&,V&);
    void* sub_0288e90();
};
static_assert(sizeof(T1CameraControlMelee)==0x380,"allocation");
static_assert(__builtin_offsetof(T1CameraControlMelee,partner)==0x278,"partner");
static_assert(__builtin_offsetof(T1CameraControlMelee,start)==0x28c,"start");
static_assert(__builtin_offsetof(T1CameraControlMelee,jobData)==0x2a0,"cast");


// @func 0x00287450
void* T1CameraControlMelee_TypeFactory(void*,void* p) {
    if (!p) p=::operator new(0x380);
    return new(p) T1CameraControlMelee;
}

// @func 0x00287530
Unk_ScriptValue sub_0287530(int argc,Unk_ScriptValue* argv,const void* self) {
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811a90(0,g_1520714);
    if (auto player=sub_0042de0(&it,g_1520710,g_1520714)) {
        auto screen=at<U32>(player,0x27d4);
        int duration=30;
        sub_0bca830(screen ? 0x5a6917b6 : 0x5ea80a01,&g_1588a7c[screen],&id,100,&duration,1);
    }
    return Unk_SV(0);
}

// @func 0x002875f0
Unk_CameraBlend T1CameraControlMelee::vf_188(const Unk_CameraStartInfo& info) {
    auto blend=sub_0742b10(info);
    U32 id=0x2b1c9b62;
    sub_0bcbce0(&g_1588a7c[m_screenIndex],&id);
    bind(field_d0,resolve(info.m_hTarget));
    if (!resolve(info.m_hTarget)) return blend;
    auto target=resolve(field_d0);
    if (!target) return blend;
    first=true;
    field_e4=sub_028d5d0(g_1588a7c[m_screenIndex],sub_049c950(resolveH(field_d0)));
    auto config=(V*)sub_0bc4c30(field_e4);
    sub_0287c10();
    eyeSpring.reset(.1f);
    aimSpring.reset(.15f);
    start=at<int>(g_156a480,0x1c0);
    field_290=1;
    auto frame=world(resolveH(info.m_hTarget));
    eye=frame.m_pos.m+UnkQ_Rotate(frame.m_rot.m,config[0].m);
    frame=world(target);
    V a,b;
    sub_0287fd0(a,b);
    frame.m_rot=sub_0c6e230(unit(flat(b.m-a.m)),up(),true);
    direction=unit(flat(sub_074a020(m_screenIndex).m_pos.m-frame.m_pos.m));
    angle=heading(direction.m);
    angularVelocity=0;
    blend.m_time.m_value=150;
    blend.m_curve=2;
    return blend;
}

// @func 0x00287c10
void T1CameraControlMelee::sub_0287c10() {
    auto target=resolve(field_d0);
    if (!target) return;
    auto a=slot<Process*>(at<void*>(target,0x1170),0x1a0);
    if (!a || (sub_05d4110(a)[0x1b]&0x20)) return;
    auto& h=at<Unk_ProcessHandle>(a,0x248);
    if ((Process*)sub_05d51c0(a)==target && resolve(h)) {
        auto old=resolveH(partner);
        if (old!=resolveH(h)) bind(partner,resolveH(h));
    } else if ((Process*)sub_05d51c0(a)!=target) {
        auto old=resolveH(partner);
        if (old!=(Process*)sub_05d51c0(a)) bind(partner,(Process*)sub_05d51c0(a));
    }
}

// @func 0x00287fd0
void T1CameraControlMelee::sub_0287fd0(V& a,V& b) {
    auto lift=_mm_setr_ps(0,.3f,0,.3f);
    float weight=.5f;
    if (auto target=resolve(field_d0)) {
        // The original retains the incoming second vector if the attachment lookup fails.
        anchor(target,b);
        b=b.m+lift;
        a=_mm_blend_ps(b.m,world(target).m_pos.m,13);
        if (auto act=action(target)) weight=alternate(act) ? .8f : .5f;
    }
    b=a;
    V other;
    auto obj=resolve(partner);
    if (obj && anchor(obj,other)) {
        other=other.m+lift;
        other=_mm_blend_ps(other.m,world(resolve(partner)).m_pos.m,1);
        other=_mm_blend_ps(other.m,world(resolve(partner)).m_pos.m,4);
    } else other=a.m+lift;
    b=other.m+_mm_set1_ps(weight)*(a.m-other.m);
}

// @func 0x002883a0
bool T1CameraControlMelee::vf_190(const Unk_CameraStartInfo& info) {
    auto target=resolveH(info.m_hTarget);
    return field_e4==g_1588a7c[m_screenIndex] && target==resolveH(field_d0) && CameraControl::vf_190(info);
}

// @func 0x002884f0
void sub_02884f0() {}

// @func 0x00288500
void T1CameraControlMelee::vf_1a8(const Unk_CameraLocation&) {
    auto target=resolve(field_d0);
    if (!target) return;
    auto config=(V*)sub_0bc4c30(field_e4);
    field_290=20;
    auto frame=world(target);
    V a,b;
    sub_0287fd0(a,b);
    auto q=sub_0c6e230(unit(flat(b.m-a.m)),up(),true);
    auto nearPoint=_mm_blend_ps(frame.m_pos.m+UnkQ_Rotate(q.m,config[0].m),a.m,2);
    auto farPoint=UnkQ_Rotate(q.m,config[1].m);
    V unused;
    anchor(target,unused);
    farPoint+=b.m;
    sub_0287c10();

    float dt=at<float>(g_156a480,0x1c8);
    auto d=flat(nearPoint-frame.m_pos.m);
    float radius=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
    float goal=heading(unit(d));
    float other=heading(unit(flat(farPoint-frame.m_pos.m)));
    while (angle<0) angle+=360;
    while (angle>360) angle-=360;
    while (other<angle) other+=360;
    while (goal<angle) goal+=360;
    if (goal>other) angle+=360;
    float t=((at<I32>(field_b0,16)-start)/300.f-.5f)*2;
    t=t<0 ? 0 : t>1 ? 1 : t;
    float speed=(1-t)*3+t*10;
    float gain=decay(dt*speed);
    float diff=angle-goal;
    float step=dt*(angularVelocity+diff*speed);
    angularVelocity=(angularVelocity-speed*step)*gain;
    angle=goal+(diff+step)*gain;
    if (angle>360) angle-=360;
    float rad=wrap(angle)*.01745329252f;
    float x=sub_1085fb0(rad,0,0),z=sub_1085fb0(rad,1,0);
    direction=_mm_setr_ps(x,0,z,0);
    desired=_mm_blend_ps(frame.m_pos.m+direction.m*_mm_set1_ps(radius),a.m,2);
    auto line=farPoint-nearPoint;
    float sq=dot(line,line);
    focus=b;
    if (sq>=__FLT_MIN__) {
        auto relative=frame.m_pos.m-nearPoint;
        focus=frame.m_pos.m-(relative-line*_mm_set1_ps(dot(line,relative)/sq));
    }
    auto origin=world(target).m_pos;
    V from=origin.m+UnkQ_Rotate(world(target).m_rot.m,config[2].m);
    sub_0936fc0(job(),1,1,0,0,nullptr,0);
    sub_0937240(job(),0,&from,&desired);
    sub_09372b0(job(),0,.2f);
    Unk_ProbeFilter28 filter={0x17aa1e,0x2000,nullptr,0,0,0};
    sub_09374a0(job(),&filter);
    sub_09370e0(job(),"",0,"",1);
}

// @func 0x00288e90
void* T1CameraControlMelee::sub_0288e90() { return sub_0bc4c30(field_e4); }

// @func 0x00288ea0
Unk_CameraLocation T1CameraControlMelee::vf_1b8(const Unk_CameraLocation& input) {
    if (!resolve(field_d0)) return input;
    sub_0927f80(job());
    auto target=resolve(field_d0);
    if (!target) return input;
    if (!sub_0937210(job())) vf_1a8(input);
    auto hit=desired;
    if (sub_0937810(job(),0,0)) hit=sub_0937a60(job(),0,0);
    V goal=desired.m+_mm_set1_ps(2)*unit(focus.m-desired.m);
    if (first) {
        first=false;
        aim=goal;
        eye=hit;
    }
    auto act=action(target);
    bool fast=act && alternate(act);
    float dt=at<float>(g_156a480,0x1c8);
    aim=aimSpring.update(aim.m,goal.m,fast ? 15 : 10,dt);
    eye=eyeSpring.update(eye.m,hit.m,fast ? 25 : 15,dt);
    Locator loc;
    loc.m_pos=eye;
    loc.m_rot=sub_0c6e230(unit(aim.m-eye.m),up(),true);
    Unk_CameraLocation view(loc);
    auto finalLoc=additives.sub_0750310(m_screenIndex,view.m_loc,1,false);
    return Unk_CameraLocation(finalLoc,view.GetFov());
}

// @func 0x00289570
Process* sub_0289570(Process* p,void* fallback) {
    // The flagged case returns the caller's second argument [V 0x28957a, 0x28972e].
    auto candidate=(Process*)fallback;
    auto player=sub_049c950(p);
    if (!player) return nullptr;
    auto a=slot<Process*>(player,0x7f8);
    if (!a) return nullptr;
    if (sub_05d4110(a)[0x1b]&0x20) return candidate;
    auto available=[&](Process* obj) {
        return obj && obj!=player && !slot<bool>(obj,0x6c0);
    };
    candidate=(Process*)sub_05d51c0(a);
    if (available(candidate)) return candidate;
    candidate=(Process*)sub_05d51e0(a);
    if (available(candidate)) return candidate;
    candidate=resolve(at<Unk_ProcessHandle>(a,0x248));
    if (available(candidate)) return candidate;
    candidate=resolve(at<Unk_ProcessHandle>(a,0x258));
    return available(candidate) ? candidate : nullptr;
}

// @func 0x00289740
bool sub_0289740(Process* p) { return sub_0289570(p,nullptr)!=nullptr; }

// @func 0x00289760
bool T1CameraControlMelee::vf_258() {
    if (!resolveH(field_d0) || !resolveH(partner)) return true;
    auto p=partner.m_pRec->m_pProcess;
    if (g_177157b || g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    _mm_lfence();
    p->field_46=1;
    _mm_sfence();
    return slot<bool>(p,0x6c0);
}

// @func 0x002898d0
void T1CameraControlMelee::vf_78(Unk_Event* event) {
    if (event->m_message!=0xf29e6405) return Process::vf_78(event);
    auto param=event->m_numParams>0 ? event->m_params : &g_17697c0;
    if (auto obj=Unk_AsBoxed(param)->GetPointer()) {
        *(bool*)&event->m_response.m_value=obj!=resolveH(partner);
        event->m_response.m_type=1;
    }
}

// @func 0x002899e0 sym=_ZN20T1CameraControlMeleeD2Ev
// @func 0x00289a20 sym=_ZN20T1CameraControlMeleeD0Ev
T1CameraControlMelee::~T1CameraControlMelee() { sub_0927c10(job()); }

static const char kMelee[]="T1CameraControlMelee";

// @func 0x00289a60 sym=_GLOBAL__sub_I_tu_0333.cpp
static struct Unk_Init333 {
    Unk_Init333() {
        g_1588a78=0;
        auto id=StringToStringId(kMelee,true);
        sub_0beb8e0(&g_1588a88,(void*)kMelee,id,T1CameraControlMelee_TypeFactory,
                    0x10000,StringToStringId("CameraControl",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1588a88,g_1520448);
    }
} s_init333;
Unk_CameraStartInfo g_1588b20;
Unk_CameraConfig g_1588b80("kCameraT1Melee",kMelee,&g_1588b20,0x60,Unk_CameraKind(2,0),Unk_CameraPriority(2));
Unk_ScriptNativeRecord g_1588ba8;
static struct Unk_Native333 {
    Unk_Native333() {
        g_1588a7c[0]=g_1588a7c[1]=0x2b1c9b62;
        RECON_REGISTER_NATIVE(g_1588ba8,"camera-set-melee",sub_0287530);
    }
} s_native333;
