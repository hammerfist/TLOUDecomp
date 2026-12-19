// TU 668, 0x695c30..0x699915, 32 functions. gp7.
// t1ps4/src/game/weapon/process-weapon-flashlight.cpp [V: assert at 0x698b81].
// ProcessWeaponFlashlight registers a slot in the player flashlight array.
// Its PostJointUpdate_Async applies the weighted pose and animated light.
// 0x699250 is the visitor destructor, outside the flashlight vtable.
#include <stddef.h>
#include "unk/static-init.h"
#include "unk/game-weapon-pose.h"
#include "unk/assert.h"

void* operator new(size_t);
inline void* operator new(size_t, void* p) noexcept { return p; }
using namespace Unk_WeaponPose;

#define FLASHLIGHT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/process-weapon-flashlight.cpp"

Unk_TypeRecord g_160f660;
Unk_StateRecord g_160f6f0;
static Unk_StaticWord g_160f5f0(0);
I32 g_15203ec=1;
using Flash=ProcessWeaponFlashlight;
using Segment=Unk_696210_Segment;

// @func 0x00696210
Unk_696210_Config* sub_0696210(Flash* w)
{
    auto game=w->sub_06c1040();
    return game ? (Unk_696210_Config*)game->pad_20[1] : nullptr;
}
// @func 0x00696230
Locator sub_0696230(Flash* w)
{
    auto art=(void*)w->sub_06c0fc0();
    return Locator(at<Unk_Vec4>(art,g_15f5110[0x2fc] && (w->m_748&1) ? 0x20 : 0x10).m,
                   _mm_setr_ps(0,0,0,1));
}
// @func 0x00696290
float sub_0696290(Flash* w)
{
    auto c=sub_0696210(w);
    if (!c) return 0;
    auto& phase=c->phases->list[w->field_7d8];
    if (!(phase.seg[w->field_7dc].m_minDuration>=0)) return 0;
    float t=w->field_7d4;
    for (U32 j=w->field_7dc+1;j<(U32)phase.count;j++)
        if (phase.seg[j].m_minDuration>=0) t+=phase.seg[j].m_minDuration;
    return t;
}
// @func 0x00696340
void ProcessWeaponFlashlight::vf_158()
{
    sub_08ce0a0(g_16970f0,&field_780,false);
    field_780.m_p=nullptr;
    field_780.m_gen=0;
    auto& s=g_15f3600[field_760];
    s.field_51 = 0;
    s.field_52 = 0;
    ProcessWeaponBase::vf_158();
}
// @func 0x00696aa0
Process* sub_0696aa0(Flash* w,bool* indirect)
{
    if (indirect) *indirect=false;
    auto p=holder(w);
    if (!p || p->field_30!=0x5b589fc6) return p;
    if (indirect) *indirect=true;
    Unk_BoxedValue out,blank={};
    sub_0a71ca0(&out,nullptr,0,0x6526a549,p->m_pHandle,p->field_8c,&blank,&blank,&blank,&blank);
    auto h=(Unk_ProcessHandle*)&out;
    if (Unk_ProcessFromHandle(h->m_pRec,h->m_id)) p=Unk_ProcessFromHandle(h->m_pRec,h->m_id);
    return p;
}
// @func 0x00696cc0
void sub_0696cc0(Flash* w)
{
    auto c=sub_0696210(w);
    if (!c || !c->phases || w->field_7d8>=c->phases->count) return;
    w->field_7d8=2;
    auto& phase=c->phases->list[2];
    w->field_7dc=phase.count-13;
    w->field_7d4=phase.seg[w->field_7dc].m_minDuration;
}
// @func 0x006990b0
Segment* sub_06990b0(Flash* w,bool loop)
{
    auto c=sub_0696210(w);
    if (!c || !c->phases) return nullptr;
    if (loop && (w->field_7d8>=c->phases->count ||
                 w->field_7dc>=c->phases->list[w->field_7d8].count-1)) {
        auto list=c->loop->data;
        return w->field_7e0<list->count ? &list->seg[w->field_7e0] : nullptr;
    }
    if (w->field_7d8>=c->phases->count) return nullptr;
    auto& phase=c->phases->list[w->field_7d8];
    return w->field_7dc<phase.count ? &phase.seg[w->field_7dc] : nullptr;
}
void sub_0699260(Flash*);
// @func 0x00699170
void sub_0699170(Flash* w)
{
    auto c=sub_0696210(w);
    if (!c || !c->phases || w->field_7d8>=c->phases->count) return;
    auto& phase=c->phases->list[w->field_7d8];
    if (w->field_7dc<phase.count-1) {
        if (++w->field_7dc<phase.count-1) {
            w->field_7d4=phase.seg[w->field_7dc].m_minDuration;
            return;
        }
    } else sub_0699260(w);
    w->field_7d4=c->loop->data->seg[w->field_7e0].m_minDuration;
}
// @func 0x00699260
void sub_0699260(Flash* w)
{
    auto c=sub_0696210(w);
    if (c && c->loop) w->field_7e0=w->field_7e0<c->loop->data->count-1 ? w->field_7e0+1 : 0;
}
// @func 0x006992b0
void sub_06992b0(Flash* w)
{
    auto c=sub_0696210(w);
    if (!c || !c->phases) return;
    if (w->field_7d8<c->phases->count-1) w->field_7d8++;
    if (w->field_7d8>=c->phases->count) return;
    w->field_7dc=0;
    w->field_7d4=c->phases->list[w->field_7d8].seg[0].m_minDuration;
    auto pos=w->m_boundFrame.GetLocatorWs().m_pos;
    alignas(16) U8 info[0x220];
    sub_0703250(info,0x6a804c42,pos,0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}
// @func 0x00699380
U8* sub_0699380(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_160f660) ? (U8*)p : nullptr;
}
// @func 0x006993c0
const Flash* sub_06993c0(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_160f660) ? (const Flash*)p : nullptr;
}
// @func 0x00699400
void* ProcessWeaponFlashlight_Factory(void*,void* p)
{
    if (!p) p=::operator new(sizeof(Flash));
    return new(p) Flash;
}
// @func 0x006994d0
Unk_ProcessStateObj* ProcessWeaponFlashlight::Active::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto obj=new(::operator new(sizeof(Active))) Active;
    obj->m_pRecord=rec;
    return obj;
}
// @func 0x00699500
void ProcessWeaponFlashlight::vf_58() { sub_0a802a0(this,&g_160f6f0); }
// @func 0x00699510
void ProcessWeaponFlashlight::vf_768(bool* on,float* intensity,float* fraction)
{
    // Q14: Copy the stored on/off flag directly as a bool.
    *on=at<bool>(this,0x758);
    *intensity=field_7e4;
    *fraction=field_7e8>0 ? sub_0696290(this)/field_7e8 : 0;
}
// @func 0x00699600 sym=_ZN23ProcessWeaponFlashlightD1Ev
// @func 0x00699610 sym=_ZN23ProcessWeaponFlashlightD0Ev
ProcessWeaponFlashlight::~ProcessWeaponFlashlight() {}
// @func 0x00699630
I32 ProcessWeaponFlashlight::vf_6b8() { return 0; }
// @func 0x00699640
bool ProcessWeaponFlashlight::vf_708() { return false; }

struct Unk_14cf2c0 : Unk_AnimLayerLocatorVisitor {
    U32 field_08;
    Locator world;
    virtual ~Unk_14cf2c0();
    Locator vf_10() override;
    bool vf_18(const Unk_AnimStateInstance*,Locator*) override;
    Locator vf_20(const Locator&,const Locator&,float,float) override;
};
// @func 0x00699250 sym=_ZN11Unk_14cf2c0D1Ev
// @func 0x00699650 sym=_ZN11Unk_14cf2c0D0Ev
Unk_14cf2c0::~Unk_14cf2c0() {}
// @func 0x00699660
Locator Unk_14cf2c0::vf_10()
{
    return Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
}
// @func 0x00699680
bool Unk_14cf2c0::vf_18(const Unk_AnimStateInstance* inst,Locator* out)
{
    U32 id=0x297d9733;
    Unk_AnimJointSqt value;
    if (!sub_09b6a50(inst,&id,1,&value,false,nullptr,false)) return false;
    out->m_pos.m=world.m_pos.m+UnkQ_Rotate(world.m_rot.m,value.m_trans.m);
    out->m_rot.m=UnkQ_Mul(world.m_rot.m,value.m_rot.m);
    return true;
}
// @func 0x006997b0
Locator Unk_14cf2c0::vf_20(const Locator& a,const Locator& b,float x,float y)
{
    Unk_Vec4 t=_mm_set1_ps(x*y);
    return Locator(a.m_pos.m+t.m*(b.m_pos.m-a.m_pos.m),sub_0cd19b0(a.m_rot,b.m_rot,t).m);
}
// @func 0x00699820 sym=_ZN23ProcessWeaponFlashlight6ActiveD1Ev
// @func 0x00699830 sym=_ZN23ProcessWeaponFlashlight6ActiveD0Ev
ProcessWeaponFlashlight::Active::~Active() {}
// @func 0x00699850
void ProcessWeaponFlashlight::Active::Update() { ProcessWeaponBase::Active::Update(); }
// @func 0x00699860 sym=_GLOBAL__sub_I_process_weapon_flashlight.cpp
static struct Unk_Init668 {
    Unk_Init668() {
        static const char name[]="ProcessWeaponFlashlight";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160f660,(void*)name,id,ProcessWeaponFlashlight_Factory,0x10000,StringToStringId("ProcessWeaponBase",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160f660,g_1520448);
        sub_001b9a0(&g_160f6f0,name,"Active",ProcessWeaponFlashlight::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init668;

static Unk_Vec4 FlashForward(const Locator& l)
{
    return l.m_pos.m+forward(l.m_rot.m).m*_mm_set1_ps(10);
}
static Unk_Vec4 FlashJoint(Flash* w)
{
    auto root=*sub_09f6a80((void*)((U8*)sub_07dea90(w)+0x28),0);
    auto offset=sub_0696230(w);
    root.m_pos.m+=UnkQ_Rotate(root.m_rot.m,offset.m_pos.m);
    root.m_rot.m=UnkQ_Mul(root.m_rot.m,offset.m_rot.m);
    return FlashForward(root);
}
// @func 0x00695c30
I32 ProcessWeaponFlashlight::vf_60(Unk_ProcessSpawnInfo* info)
{
    at<float>(this,0x75c)=0;
    field_760=-1;
    field_770.m=_mm_setzero_ps();
    field_780.m_p=nullptr;
    field_780.m_gen=0;
    field_790.m=field_7a0.m=_mm_setzero_ps();
    field_7b0=0xc0000000;
    field_7ec = 0;
    field_7ed = 0;
    I32 result=ProcessWeaponBase::vf_60(info);
    if (result>0) return result;
    auto error=[](const char* msg) {
        sub_0c84610(6);
        sub_0c84a70(msg,"");
        return 0xcf10002;
    };
    auto art=(void*)sub_06c0fc0();
    if (!art) return error("ProcessWeaponFlashlight - can't find flashlight art def %s\n");
    auto config=sub_0696210(this);
    if (!config) return error("ProcessWeaponFlashlight - can't find flashlight gameplay def %s\n");
    field_760=at<I32>(art,0);
    auto owner=holder(this);
    if (owner && owner->field_30==0xf2c86c22) {
        field_760=-1;
        for (U32 i=0;i<8;i++) {
            auto tracker=sub_03ec900(g_15d5d40,i);
            if (tracker && Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(tracker,8),at<U32>(tracker,0x10))==owner) {
                field_760=i+3;
                break;
            }
        }
    }
    if (field_760==-1) return error("ProcessWeaponFlashlight - invalid slot for %s\n");
    at<U8>(this,0x758)=0;
    auto old=g_15f3600[field_760].m_hFlashlight;
    if (old.m_pRec && old.m_id && old.m_pRec->m_pProcess && old.m_pRec->m_pProcess->field_8c==old.m_id)
        sub_0a7f5c0(old.m_pRec,old.m_id);
    auto& s=g_15f3600[field_760];
    s.field_51=1;
    s.m_hFlashlight.m_pRec=m_pHandle;
    s.m_hFlashlight.m_id=field_8c;
    s.field_52=0;
    s.field_53=field_760==2;
    s.field_54=1;
    s.field_50=owner && owner->field_30==0xa5a63e9b;
    at<float>(&s,0x30)=0;
    field_790=FlashJoint(this);
    field_7d4=0;
    field_7d8=field_7dc=field_7e0=0;
    if (config->phases) field_7d4=config->phases->list[0].seg[0].m_minDuration;
    field_7e8=sub_0696290(this);
    sub_0a802f0(this,sub_0be8750(0x6cc50261,g_15203ec++,true));
    return 0;
}
static void FlashSound(Flash* w,U32 id)
{
    alignas(16) U8 info[0x230];
    Unk_ProcessHandle h={w->m_pHandle,w->field_8c};
    sub_0702e10((Unk_SfxSpawnInfo*)info,id,h,0,0x19d64d2a,3);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}
static bool FlashCamera(Process* p,void* art)
{
    const auto config=(const Unk_CameraConfig*)g_158a9b0;
    return sub_028c7d0(0,&config) || at<U8>(art,0x54) || slot<I32>(at<void*>(p,0x1088),0x88)==7;
}
static Unk_Vec4 FlashPlayerView(Process* p)
{
    auto pos=sub_074a020(at<I32>(p,0x27d4)).m_pos;
    auto q=sub_074a020(at<I32>(p,0x27d4)).m_rot;
    return pos.m+forward(q.m).m*_mm_set1_ps(10);
}
static Unk_Vec4 FlashNetView(BoundFrame& frame)
{
    auto pos=frame.GetLocatorWs().m_pos;
    auto q=frame.GetLocatorWs().m_rot;
    return pos.m+forward(q.m).m*_mm_set1_ps(10);
}
// @func 0x006963a0
void ProcessWeaponFlashlight::vf_78(Unk_Event* event)
{
    auto& on=at<U8>(this,0x758);
    switch (event->m_message) {
    case 0xa1639d95:
        at<float>(this,0x75c)=1;
        return;
    case 0xd935c371:
        if (on) FlashSound(this,0xa7d6089a);
        on=0;
        g_15f3600[field_760].field_52=0;
        return;
    case 0xa84cd62c:
    case 0x81465454:
        if (field_7d8>0 || field_7dc>0) {
            field_7d4=0;
            field_7d8=field_7dc=field_7e0=0;
            FlashSound(this,0x6a804c42);
            auto config=sub_0696210(this);
            if (config && config->phases) {
                field_7ec=0;
                field_7d4=config->phases->list[0].seg[0].m_minDuration;
            }
        }
        return;
    case 0x4269ddbc:
        sub_0696cc0(this);
        return;
    case 0xb1e5fa22:
        event->m_response={on,0,1};
        return;
    case 0xa4161fbe:
        field_7ed=1;
        return;
    case 0xf94e2f06: {
        if (!on) FlashSound(this,0x7e47877d);
        on=1;
        g_15f3600[field_760].field_52=1;
        auto owner=sub_0696aa0(this,nullptr);
        auto art=(void*)sub_06c0fc0();
        if (owner && art && (owner->field_30==0xf2c86c22 || owner->field_30==0xa5a63e9b)) {
            field_770=FlashJoint(this);
            if (owner->field_30==0xf2c86c22) {
                auto p=sub_03aded0(owner);
                BoundFrame frame;
                float fov=75;
                sub_03919c0((U8*)p+0x1030,&frame,&fov);
                if (at<U8>(art,0x54)) field_770=FlashNetView(frame);
                field_790=field_770;
            } else if (owner->field_30==0xa5a63e9b) {
                auto p=sub_049c950(owner);
                if (FlashCamera(p,art)) {
                    field_770=FlashPlayerView(p);
                    field_7c0.m=_mm_setr_ps(0,0,1,0);
                    field_7d0=0xc0000000;
                }
                field_790=field_770;
            }
        }
        field_7b0=0xc0000000;
        field_7a0.m=_mm_setzero_ps();
        return;
    }
    default:
        ProcessWeaponBase::vf_78(event);
    }
}

#include <math.h>
static float flashClamp(float x)
{
    return x<0 ? 0 : x>1 ? 1 : x;
}
static __m128 flashUnit(__m128 v)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,0,1,0));
}
static float flashDot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
static __m128 flashSlerp(__m128 a,__m128 b,float t)
{
    float dot=flashDot(a,b);
    float angle=acosf(dot<-1 ? -1 : dot>1 ? 1 : dot);
    float sine=sinf(angle);
    if (sine<__FLT_MIN__) {
        auto mixed=a+(b-a)*_mm_set1_ps(t);
        return UnkV_NormalizeOr(mixed,UnkV_Dot3(mixed,mixed),b);
    }
    return (a*_mm_set1_ps(sinf((1-t)*angle))+b*_mm_set1_ps(sinf(t*angle)))/_mm_set1_ps(sine);
}
static void flashSmooth(Flash* w,Unk_Vec4 target,float rate)
{
    float dt=w->field_b0->m_deltaTime;
    float t=rate*dt;
    auto decay=_mm_set1_ps(1/(1+t+0.48f*t*t+0.235f*t*t*t));
    auto delta=w->field_790.m-target.m;
    auto step=(w->field_7a0.m+delta*_mm_set1_ps(rate))*_mm_set1_ps(dt);
    w->field_7a0.m=(w->field_7a0.m-step*_mm_set1_ps(rate))*decay;
    w->field_790.m=target.m+(delta+step)*decay;
}
static void flashSequence(Flash* w,float& intensity,float& range,float& cone)
{
    Segment* s=sub_06990b0(w,true);
    if (!s) return;
    if (s->m_minDuration>=0) {
        w->field_7d4-=w->field_b0->m_deltaTime;
        if (w->field_7ed || (w->field_7d4<0 && s->m_minDuration>0 && !g_15f5110[0x57])) {
            w->field_7ed=0;
            sub_0699170(w);
            s=sub_06990b0(w,true);
            if (!s) return;
        } else {
            RECON_ASSERT(s->m_minDuration>0,"pSegment->m_minDuration > 0.0f",
                         FLASHLIGHT_FILE,"PostJointUpdate_Async",0x18d);
            float t=s->m_minDuration>0 ? w->field_7d4/s->m_minDuration : w->field_7d4;
            t=g_15f5110[0x57] ? 0 : flashClamp(1-t);
            intensity=(1-t)*s->field_08+t*s->field_0c;
            range=(1-t)*s->field_10+t*s->field_14;
            cone=(1-t)*s->field_18+t*s->field_1c;
            if (intensity<0.5f && !w->field_7ec && s->field_0c>0.5f) {
                Unk_BoxedValue blank={};
                w->field_7ec=1;
                sub_0777390(&g_1642b90,0x690ac4db,&blank,&blank,&blank,&blank);
            }
            return;
        }
    }
    intensity=s->field_08;
    range=s->field_10;
    cone=s->field_18;
    if (intensity<0.5f && !w->field_7ec && s->field_0c>0.5f) {
        Unk_BoxedValue blank={};
        w->field_7ec=1;
        sub_0777390(&g_1642b90,0x690ac4db,&blank,&blank,&blank,&blank);
    }
}
static void flashPlayerPose(Flash* w,Process* player,void* art,Unk_FlashlightSlot& s,Locator loc,bool indirect)
{
    bool attached=false;
    auto target=FlashForward(loc);
    if (FlashCamera(player,art)) target=FlashPlayerView(player);
    auto frame=w->field_b0->m_frame;
    float t=flashClamp((I32)(frame-(U32)w->field_7b0)/150.f);
    float speed=(1-t)*0.1f+t*15;
    Unk_BoxedValue out,blank={};
    sub_0a71ca0(&out,nullptr,0,0x76aa9deb,player->m_pHandle,player->field_8c,&blank,&blank,&blank,&blank);
    if (out.m_type) {
        if (auto obj=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)out.m_value,out.m_extra)) {
            U8 index=0xff;
            if (sub_0a053b0(sub_07e05f0(obj),&index,0x4f62cd9d)) {
                target=GetAttachPosition((Unk_AttachSystem*)sub_07e05f0(obj),index);
                target=sub_0748de0(at<I32>(player,0x27d4),&target,0.3f);
                attached=true;
            }
        }
    }
    flashSmooth(w,target,speed);
    auto pos=loc.m_pos.m;
    auto q=loc.m_rot.m;
    auto dir=flashUnit(w->field_790.m-pos);
    bool writeLocal=true;
    if (sub_0a7f180(player,0x25d76468)) {
        auto& frameWs=at<BoundFrame>(player,0xd0);
        Unk_14cf2c0 visitor;
        visitor.field_08=0x297d9733;
        visitor.world=frameWs.GetLocatorWs();
        auto layer=[player]() { return sub_09fad80(sub_07dcc00(player)); };
        Locator initial(w->field_790.m,_mm_setr_ps(0,0,0,1));
        auto sample=sub_00e8b30(&visitor,layer(),&initial);
        auto stamp=[w]() { w->field_7a0.m=_mm_setzero_ps(); w->field_7b0=w->field_b0->m_frame; };
        w->field_790=sample.m_pos;
        if (sub_09fbd50(layer())->m_148>=0.99f) stamp();
        if (g_15f5110[0x2f0]) frameWs.GetLocatorWs();
        auto instance=sub_09fbd50(layer());
        U32 id=0x4318ee72;
        Unk_AnimJointSqt value;
        if (sub_09b6a50(instance,&id,1,&value,false,nullptr,false)==1) {
            auto owner=frameWs.GetLocatorWs();
            auto joint=owner.m_pos.m+UnkQ_Rotate(owner.m_rot.m,value.m_trans.m);
            auto orient=UnkQ_Mul(owner.m_rot.m,value.m_rot.m);
            auto blend=_mm_set1_ps(instance->m_148);
            pos+=(joint-pos)*blend;
            dir=flashUnit(w->field_790.m-pos);
            w->field_790.m+=(joint-w->field_790.m)*blend;
            if (instance->m_148>=0.99f) stamp();
            dir=flashUnit(dir+(forward(orient).m-dir)*blend);
            if (g_15f5110[0x2f0]) frameWs.GetLocatorWs();
        } else dir=flashUnit(w->field_790.m-pos);
    } else if (!attached && !indirect) {
        auto f=forward(q).m;
        auto dot=flashDot(f,dir);
        bool debug=g_15f5110[0x2f0]!=0;
        if (debug) {
            sub_0c84610(2);
            sub_0c84640("Flashlight dot forward: %f\n",dot);
        }
        auto prev=UnkQ_Rotate(q,w->field_7c0.m);
        if (dot<-0.5f) {
            dir=prev;
            w->field_7d0=w->field_b0->m_frame;
            writeLocal=false;
        } else {
            if (dot<0.2f) {
                float angle=acosf(dot);
                if (debug) {
                    sub_0c84610(2);
                    sub_0c84640("maxAngle: %f\n",1.369438);
                    sub_0c84610(2);
                    sub_0c84640("curAngle: %f\n",angle);
                }
                dir=flashSlerp(f,dir,1.369438f/angle);
            }
            float blend=flashClamp((I32)(w->field_b0->m_frame-(U32)w->field_7d0)/300.f);
            if (debug && dot>=0.2f) {
                sub_0c84610(2);
                sub_0c84640("slerp blend: %f\n",blend);
            }
            dir=flashSlerp(prev,dir,blend);
        }
    }
    if (writeLocal) w->field_7c0.m=UnkQ_InvRotate(q,dir);
    s.field_10.m=dir;
    s.field_00.m=pos;
    bool active=at<U8>(g_160f600,at<I32>(player,0x27d4)*0x30+0x24)!=0;
    float dt=5*GetProcessDeltaTime();
    float limit=dt>0 ? dt : 0;
    auto& fade=at<float>(w,0x75c);
    float step=(active ? 1.f : 0.f)-fade;
    fade+=step<-limit ? -limit : step>limit ? limit : step;
    s.field_64=flashClamp(1-fade);
}

// @func 0x00696d30
void ProcessWeaponFlashlight::vf_350()
{
    ProcessWeaponBase::vf_350();
    auto art=(void*)sub_06c0fc0();
    if (!art) return;
    auto p=Unk_ProcessFromHandle(g_164a9c8.m_pRec,g_164a9c8.m_id);
    void* state=p ? at<void*>(p,0xc8) : nullptr;
    U8 setting=state && ((at<U64>(state,0x88)>>33)&1);
    auto& on=at<U8>(this,0x758);
    if (g_181a770[0x749]!=setting) {
        g_181a770[0x749]=setting;
        if (on) sub_0696cc0(this);
    }
    sub_07e4080(this,3,2,on ? 1.f : 0.01f);
    bool indirect=false;
    auto owner=sub_0696aa0(this,&indirect);
    auto clear=[this]() { field_780.m_p=nullptr; field_780.m_gen=0; };
    if (!on) {
        sub_08ce0a0(g_16970f0,&field_780,false);
        clear();
        return;
    }
    auto config=sub_0696210(this);
    // 0x696ee5 takes the phase pointer before checking the config pointer.
    auto phases=config->phases;
    if (phases && owner && config && field_7dc>=phases->list[field_7d8].count-1 &&
        sub_0bebb00(owner->field_38,0xa5a63e9b)) {
        auto hud=g_15ff120+at<U32>(owner,0x27d4)*0x5f0;
        slot<void>(hud,0x38,0x91f90815u,1.f);
        sub_0842020(at<Unk_NdMessageManager*>(&g_1524a70,0x78),true);
        sub_0841560(at<Unk_NdMessageManager*>(&g_1524a70,0x78),0x8b57378a);
    }
    float intensity=1,range=1,cone=1;
    if (owner && owner->field_30==0xa5a63e9b) flashSequence(this,intensity,range,cone);
    field_7e4=intensity;
    auto& s=g_15f3600[field_760];
    auto color=at<Unk_Vec4>(art,0x80).m;
    color[3]=0;
    at<Unk_Vec4>(&s,0x20).m=color*_mm_set1_ps(intensity);
    at<float>(&s,0x34)=cone*at<float>(art,0x5c);
    at<float>(&s,0x38)=cone*at<float>(art,0x60);
    at<float>(&s,0x3c)=range*at<float>(art,0x58);
    at<float>(&s,0x60)=intensity*at<float>(art,0x98);
    at<float>(&s,0x5c)=cone*at<float>(art,0x94);
    at<float>(&s,0x58)=range*at<float>(art,0x90);
    if (!g_181a770[0x728]) __builtin_memcpy(g_181a770+0x710,(U8*)art+0x68,0x18);

    auto cache=(Unk_AnimDataSub28*)((U8*)sub_07dea90(this)+0x28);
    auto joint=sub_09f6c50(cache,0);
    auto loc=m_boundFrame.GetLocatorWs();
    loc.m_pos.m+=UnkQ_Rotate(loc.m_rot.m,joint->m_trans.m);
    loc.m_rot.m=UnkQ_Mul(loc.m_rot.m,joint->m_rot.m);
    auto offset=sub_0696230(this);
    loc.m_pos.m+=UnkQ_Rotate(loc.m_rot.m,offset.m_pos.m);
    loc.m_rot.m=UnkQ_Mul(loc.m_rot.m,offset.m_rot.m);
    field_770=loc.m_pos;
    auto z=_mm_setr_ps(0,0,1,0);
    if (field_760==0) {
        if (owner && owner->field_30==0xa5a63e9b) flashPlayerPose(this,owner,art,s,loc,indirect);
        else s.field_00.m=s.field_10.m=z;
    } else if ((U32)(field_760-3)<=9) {
        auto net=sub_03aded0(owner);
        if (!net) s.field_00.m=s.field_10.m=z;
        else {
            BoundFrame frame;
            float fov=75;
            sub_03919c0((U8*)net+0x1030,&frame,&fov);
            auto target=at<U8>(art,0x54) ? FlashNetView(frame) : FlashForward(loc);
            flashSmooth(this,target,15);
            s.field_10.m=flashUnit(field_790.m-loc.m_pos.m);
            s.field_00=loc.m_pos;
        }
    } else {
        auto sum=UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(1,1,1,0));
        s.field_10.m=sum*UnkV_RsqrtNR(UnkV_Dot3(sum,sum));
        s.field_00=loc.m_pos;
    }
    s.field_52=field_7e4>0;
    bool live=field_780.m_p && field_780.m_gen;
    if (field_7e4>0) {
        if (!live) {
            U32 id=at<U32>(art,0x50);
            if (id) {
                Unk_Binding binding;
                BoundFrame f(loc,binding);
                field_780=sub_08cffe0(g_16970f0,&f,id,nullptr,0,FLASHLIGHT_FILE,0x2b3);
            }
        } else if (*(U32**)field_780.m_p && **(U32**)field_780.m_p==field_780.m_gen) {
            float strength=flashClamp(flashDot(-forward(loc.m_rot.m).m,at<Unk_Vec4>(g_172db10,0x260).m));
            sub_08cf040(g_16970f0,&field_780,loc.m_pos,loc.m_rot);
            sub_08ce1a0(g_16970f0,&field_780,0x67379a61,strength);
        } else clear();
    } else if (live) {
        sub_08ce0a0(g_16970f0,&field_780,false);
        clear();
    }
}
