// t1ps4/src/game/weapon/prop-flashlight.cpp. TU 663. Reconstruction by gp5.
// [V] type and parent from 0x687a30, slots from 0x14cd228, offsets from vf_348.
// [I] fields of the AI light settings and dynamic light.
#include "unk/static-init.h"
#include "unk/game-weapon-pickups.h"
using namespace Unk_Pickup;
extern U8 g_156feb0[],g_1a85e50[],g_1a75f30[];
struct Unk_CameraFinalView;
extern Unk_CameraFinalView g_172db10[];
static Unk_StaticWord g_160e738(0);
extern Unk_TypeRecord g_160e740;
Character* sub_0095ba0(Process*);
void sub_0776d40(Unk_SsManager*,const char*,...);
float sub_0a74fe0();
struct Clock;
Clock* sub_0a74fc0();
V sub_0cd19b0(const V&,const V&,const V&);
void sub_07e4080(Process*,I32,I32,float);
void* sub_07e05f0(Process*);
struct DynamicGameLight;
DynamicGameLight* sub_0a68f90(U64);
class PropFlashlight : public NdAttachableObject {
public:
    // Reuse +0x694..69f, explicit padding of the reconstructed parent.
    bool& enabled() { return at<bool>(this,0x694); }
    Unk_ParticleRef& effect() { return at<Unk_ParticleRef>(this,0x698); }
    U64 field_6a0;
    float distance;
    alignas(16) U8 storage[0xd0];
    float weight,velocity;
    U8 pad[24];
    Unk_CastJob* job() { return (Unk_CastJob*)storage; }
    PropFlashlight() {
        effect()=Unk_ParticleRef();
        sub_0935bc0(job());
        velocity=0;
    }
    ~PropFlashlight() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_158() override;
    void vf_78(Unk_Event*) override;
    bool sub_0685f40();
    void* sub_0686030();
    void sub_0686140(BoundFrame&);
    void sub_0686440();
    void sub_0686560();
    V sub_0686710(const V&,NdGameObject*);
    void vf_348() override;
};
static_assert(sizeof(PropFlashlight)==0x7a0,"factory allocation");

// @func 0x00685cd0
I32 PropFlashlight::vf_60(Unk_ProcessSpawnInfo* info) {
    auto status=NdAttachableObject::vf_60(info);
    if (status>0) return status;
    distance=15;
    enabled()=false;
    effect()=Unk_ParticleRef();
    weight=0;
    return 0;
}

// @func 0x00685d20
void PropFlashlight::vf_158() {
    sub_08ce0a0(g_16970f0,&effect(),false);
    effect()=Unk_ParticleRef();
    NdAttachableObject::vf_158();
}

// @func 0x00685d70
void PropFlashlight::vf_78(Unk_Event* event) {
    bool result;
    switch (event->m_message) {
    case 0xd935c371: enabled()=false; return;
    case 0xf94e2f06: enabled()=true; return;
    case 0xb1e5fa22: result=enabled(); break;
    case 0xfc5ef2e6: {
        if (event->m_numParams!=1) return;
        auto id=at<U32>(event->m_params);
        result=sub_07d5010(id);
        if (!result) sub_0776d40(&g_1642b90,"Failed to set flashlight attachment to: %s\n","");
        else if (auto anim=sub_07dcc00(this))
            if (auto layer=sub_09f9d20(anim,0x7339d08c)) {
                Unk_AnimSimplePlayParams params;
                sub_09e1050(layer,id==0xe446a2ce ? 0xc751982 : 0x9502c681,&params);
            }
        break;
    }
    default: return NdAttachableObject::vf_78(event);
    }
    at<bool>(&event->m_response)=result;
    event->m_response.m_type=1;
}
static NdGameObject* Holder(PropFlashlight* light) {
    auto p=resolve(light,0x3e0);
    return p && Unk_TypeRecordIsA(p->field_38,(Unk_TypeRecord*)g_156feb0) ? (NdGameObject*)p : nullptr;
}

// @func 0x00685f40
bool PropFlashlight::sub_0685f40() {
    auto who=Holder(this);
    if (!who) return false;
    return !slot<void*>(who,0x850) || at<U32>(slot<void*>(who,0x850),8)!=0xac710200;
}

// @func 0x00686030
void* PropFlashlight::sub_0686030() {
    auto who=Holder(this);
    if (!who) return nullptr;
    auto& info=at<void*>(who,0x1040);
    RECON_ASSERT(info,"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",36);
    return at<void*>(info,0xd8);
}

// @func 0x00686140
void PropFlashlight::sub_0686140(BoundFrame& frame) {
    if (!enabled()) return;
    sub_0935c70(job(),4,1,0,0,nullptr,0);
    V from=frame.GetLocatorWs().m_pos;
    auto z=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,axisZ());
    auto x=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(1,0,0,0));
    auto y=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,1,0,0));
    V end=from.m+z*_mm_set1_ps(50.f);
    sub_0935fd0(job(),0,&from,&end);
    V up=end.m+y+y;
    sub_0935fd0(job(),1,&from,&up);
    V right=end.m-y*_mm_set1_ps(1.5f)+x*_mm_set1_ps(1.5f);
    sub_0935fd0(job(),2,&from,&right);
    V left=end.m-y*_mm_set1_ps(1.5f)-x*_mm_set1_ps(1.5f);
    sub_0935fd0(job(),3,&from,&left);
    Unk_Raw16 ignore={};
    sub_0936160(job(),0x10001a,0,&ignore);
    sub_0935e50(job(),"",0,"",4);
}

// @func 0x00686440
void PropFlashlight::sub_0686440() {
    sub_0927f80(job());
    if (!sub_0935fa0(job())) return;
    float fraction=1;
    for (int i=0;i<4;i++) {
        float f=sub_0936870(job(),i,0).m[0];
        fraction=fraction<f ? fraction : f;
    }
    if (fraction>=0) {
        float t=sub_0a74fe0()*3;
        distance=distance*(1-t)+fraction*50*t;
    }
}

// @func 0x00686560
void PropFlashlight::sub_0686560() {
    float target=0;
    if (auto npc=sub_0095ba0(resolve(this,0x3e0))) {
        if (auto control=at<void*>(npc,0x610)) {
            auto state=at<void*>(at<void*>(control,8),0xb8);
            if (state && !slot<bool>(state,0x98))
                if (auto action=slot<void*>(control,0x38))
                    if (slot<U32>(action,0x108)-1<2) target=1;
        }
    }
    float dt=at<float>(sub_0a74fc0(),0x18);
    float t=dt*10;
    float decay=1/(1+t+.48f*t*t+.235f*t*t*t);
    float d=weight-target;
    float step=(velocity+d*10)*dt;
    velocity=(velocity-step*10)*decay;
    weight=target+(d+step)*decay;
}

// @func 0x00686710
V PropFlashlight::sub_0686710(const V& current,NdGameObject* who) {
    auto rot=who->m_boundFrame.GetLocatorWs().m_rot.m;
    V delta=sub_0cd1ad0(UnkQ_Rotate(rot,axisZ()),UnkQ_Rotate(current.m,axisZ()));
    auto len2=UnkV_Dot3(delta.m,delta.m);
    float t=2*atan2f(UnkV_SafeSqrt(len2)[0],delta.m[3])/1.57079633f;
    auto axis=UnkV_NormalizeOr(delta.m,len2,_mm_setr_ps(1,0,0,0));
    float ramp=t<0 ? (3+2*t)*t*t : t>1 ? 1 : (3-2*t)*t*t;
    float angle=ramp*.523598776f*.5f;
    auto offset=_mm_blend_ps(axis*_mm_set1_ps(sinf(angle)),_mm_set1_ps(cosf(angle)),8);
    offset*=UnkV_RsqrtNR(UnkV_Dot4(offset,offset));
    return sub_0cd19b0(current,UnkQ_Mul(offset,rot),_mm_set1_ps(weight));
}
static Locator Offset(Locator loc,const V& offset) {
    loc.m_pos.m+=UnkQ_Rotate(loc.m_rot.m,offset.m);
    return loc;
}
static DynamicGameLight* NextLight() {
    return sub_0a68f90(at<U64>(g_1524a70.field_18,0x28));
}
static BoundFrame& LightFrame(DynamicGameLight* l) { return at<BoundFrame>(l,0x10); }
static void SetLight(DynamicGameLight* l,PropFlashlight* p,const void* settings,bool primary) {
    auto& frame=LightFrame(l);
    V color=settings ? at<V>(settings,0x80) : V(_mm_setr_ps(50,50,50,1));
    memcpy((U8*)l+0xc8,&color,12);
    at<float>(l,0xd4)=1;
    at<float>(l,0xe8)=1;
    at<float>(l,0xf8)=1;
    if (primary) at<bool>(l,0x131)=true;
    at<I32>(l,4)=0;
    frame=p->m_boundFrame;
    if (settings) {
        frame.SetLocatorWs(Offset(p->m_boundFrame.GetLocatorWs(),at<V>(settings,0x10)));
        at<void*>(l,0x128)=at<void*>(g_1a75f30,0x7f0);
        if (primary) memcpy((U8*)l+0x100,(U8*)settings+0x90,12);
        else memset((U8*)l+0x100,0,12);
    } else {
        auto pos=frame.GetLocatorWs().m_pos.m;
        pos+=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,1,0,0))*_mm_set1_ps(.2f);
        pos+=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,axisZ())*_mm_set1_ps(.3f);
        frame.sub_0a7c000(pos);
        at<float>(l,0x100)=1;
        at<float>(l,0x104)=1;
        at<float>(l,0x108)=.1f;
    }
    at<bool>(l,0x130)=true;
    at<bool>(l,0x10e)=primary;
    at<I32>(l)=1;
    constexpr float rad=.01745329252f;
    at<float>(l,0xf0)=(settings ? at<float>(settings,0x5c) : 30)*rad;
    at<float>(l,0xf4)=(settings ? at<float>(settings,0x60) : 30)*at<float>(g_1a85e50,0x3dc)*rad;
    at<U32>(l,8)=p->field_8c;
    float range=p->distance+(primary ? 5 : 1);
    at<float>(l,0xc4)=range>50 ? 50 : range;
}
static bool AimLight(PropFlashlight* p,BoundFrame& frame,const void* settings) {
    auto who=Holder(p);
    if (!who) return false;
    auto control=slot<void*>(at<void*>(who,0x610),0x40);
    bool active=slot<bool>(who,0x750);
    if (control && active && slot<bool>(control,0x120)) {
        auto held=slot<void*>(who,0x718);
        auto offset=at<V>(settings,held && !at<U32>(sub_06bfbf0(held),8) ? 0x30 : 0x40);
        auto attach=sub_07e05f0(who);
        auto loc=GetLocator(attach,FindAttachPoint(who,0x61a48e01));
        frame=BoundFrame(loc,Unk_Binding());
        frame=BoundFrame(Offset(frame.GetLocatorWs(),offset),Unk_Binding());
    } else if (settings && at<bool>(settings,0x64)) {
        frame.sub_0a7c0a0(who->m_boundFrame.GetLocatorWs().m_rot);
    } else if (p->weight>.01f) {
        frame.sub_0a7c0a0(p->sub_0686710(frame.GetLocatorWs().m_rot,who));
    } else return false;
    return true;
}

// @func 0x00686a90
void PropFlashlight::vf_348() {
    NdAttachableObject::vf_348();
    auto settings=sub_0686030();
    BoundFrame probe;
    if (settings) probe=BoundFrame(Offset(m_boundFrame.GetLocatorWs(),at<V>(settings,0x10)),Unk_Binding());
    sub_0686440();
    sub_0686560();
    sub_07e4080(this,3,2,enabled() ? 1.f : .01f);
    if (!enabled() || !sub_0685f40()) {
        sub_08ce0a0(g_16970f0,&effect(),false);
        effect()=Unk_ParticleRef();
    } else {
        auto main=NextLight();
        if (main) SetLight(main,this,settings,true);
        auto second=NextLight();
        if (settings && second) SetLight(second,this,settings,false);
        if (main) {
            auto& frame=LightFrame(main);
            if (AimLight(this,frame,settings)) {
                if (second) LightFrame(second)=frame;
                probe=frame;
            }
            if (effect().m_p && effect().m_gen) {
                auto p=at<void*>(effect().m_p);
                if (!p || at<U32>(p)!=effect().m_gen) effect()=Unk_ParticleRef();
                else {
                    auto back=-UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,axisZ());
                    float facing=UnkV_Dot3(back,at<V>(g_172db10,0x260).m)[0];
                    V pos=frame.GetLocatorWs().m_pos;
                    V rot=frame.GetLocatorWs().m_rot;
                    sub_08cf040(g_16970f0,&effect(),pos,rot);
                    sub_08ce1a0(g_16970f0,&effect(),0x67379a61,facing<0 ? 0 : facing>1 ? 1 : facing);
                }
            } else if (U32 fx=at<U32>(settings,0x50)) {
                effect()=sub_08cffe0(g_16970f0,&frame,fx,nullptr,0,
                    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/prop-flashlight.cpp",409);
            }
        }
    }
    BoundFrame copy(probe);
    sub_0686140(copy);
}

// @func 0x00687940
void* PropFlashlight_Factory(void*,void* p) {
    if (!p) p=::operator new(sizeof(PropFlashlight));
    return new(p) PropFlashlight;
}

// @func 0x006879b0 sym=_ZN14PropFlashlightD2Ev
// @func 0x006879f0 sym=_ZN14PropFlashlightD0Ev
PropFlashlight::~PropFlashlight() { sub_0927c10(job()); }

// @func 0x00687a30 sym=_GLOBAL__sub_I_prop_flashlight.cpp
static struct Unk_Init663 {
    Unk_Init663() {
        static const char name[]="PropFlashlight";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160e740,(void*)name,id,PropFlashlight_Factory,0x10000,StringToStringId("NdAttachableObject",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160e740,g_1520448);
    }
} s_init663;
