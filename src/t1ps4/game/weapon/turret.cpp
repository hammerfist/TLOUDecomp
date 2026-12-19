// t1ps4/src/game/weapon/turret.cpp (TU 679, 0x6ae790..0x6b3af1, 58 functions).
// Evidence: GatherTurrets and UpdateAiming assertion paths, type registration at 0x6b3a30.
// Reconstructed by gp8. INFERRED: registry, interaction, animation channels and field roles.
#include "unk/static-init.h"
#include "unk/game-turret.h"
using namespace Unk_Turret;
#define TURRET_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/turret.cpp"

alignas(Unk_TurretList) U8 g_160fe48[sizeof(Unk_TurretList)];
static Unk_StaticWord g_160fe38(0);
float g_160fe3c,g_160fe40;
Unk_TypeRecord g_1610050;
Unk_StateRecord g_16100e0;


// @func 0x006ae790
void sub_06ae790(Unk_TurretList* list)
{
    for (auto& h:list->field_00) set(&h,0,nullptr);
    list->m_numTurrets=0;
    // Q14: index the second clear so the initial pass unrolls and the reset stays a loop.
    for (size_t index = 0; index < sizeof(list->field_00) / sizeof(*list->field_00); ++index) {
        auto& h = list->field_00[index];
        set(&h,0,nullptr);
    }
}

// @func 0x006aea30
void sub_06aea30(Unk_TurretList* list,Process* p)
{
    RECON_ASSERT(list->m_numTurrets<32,"m_numTurrets < kMaxTurrets",TURRET_FILE,"AddTurret",0x3d);
    set(&list->field_00[list->m_numTurrets],0,p);
    ++list->m_numTurrets;
}
static bool valid(const Unk_ProcessHandle& h) {
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}

// @func 0x006aeac0
void sub_06aeac0(Unk_TurretList* list)
{
    // The original advances even after replacing an expired entry with the last one.
    for (U32 i=0;i<list->m_numTurrets;i++) {
        auto& h=list->field_00[i];
        if (!valid(h)) {
            auto& tail=list->field_00[list->m_numTurrets-1];
            h.m_pRec=tail.m_pRec;
            h.m_id=tail.m_id;
            --list->m_numTurrets;
        }
    }
}

// @func 0x006aeef0
U32 GatherTurrets(Unk_TurretList* list,const Unk_Vec4* pos,Turret** out,U32 maxResults,float radius)
{
    RECON_ASSERT(maxResults,"maxResults > 0",TURRET_FILE,"GatherTurrets",0x69);
    U32 n=0;
    for (U32 i=0;i<list->m_numTurrets;i++) {
        auto turret=(Turret*)object(&list->field_00[i],0);
        if (!turret || !turret->vf_138()) continue;
        auto spawner=(const EntitySpawner*)turret->vf_138();
        auto d=pos->m-sub_0795d20(spawner).m_pos.m;
        if (dot(d,d)<radius*radius) {
            out[n++]=turret;
            if (n==maxResults) break;
        }
    }
    return n;
}

// @func 0x006af0b0
Unk_Vec4 sub_06af0b0(void*,Turret* t,const Unk_Vec4* p,const Unk_Vec4* d)
{
    if (t->vf_7c0()) {
        auto q=t->m_boundFrame.GetLocatorWs().m_rot;
        auto delta=t->m_boundFrame.GetLocatorWs().m_pos.m-p->m;
        auto dir=forward(q.m);
        if (dot(delta,d->m)>=0 && dot(d->m,dir)>=-0.2f && dot(delta,dir)>=0) {
            auto diff=p->m-t->m_boundFrame.GetLocatorWs().m_pos.m;
            return UnkV_Dot3(diff,diff);
        }
    }
    return _mm_set1_ps(100000);
}

// @func 0x006aeb40
void* sub_06aeb40(void* ctx,const Unk_Vec4* p,const Unk_Vec4* d,float radius)
{
    Turret* list[8];
    U32 n=GatherTurrets((Unk_TurretList*)g_160fe48,p,list,8,radius);
    float best=100000;
    Turret* found=nullptr;
    for (U32 i=0;i<n;i++) {
        auto score=sub_06af0b0(ctx,list[i],p,d);
        if (score.m[0]<best) {
            found=list[i];
            best=score.m[0];
        }
    }
    return best<100000 ? found : nullptr;
}

// @func 0x006af240
void* sub_06af240(void*,void* mem)
{
    if (!mem) mem=operator new(sizeof(Turret));
    return new(mem) Turret;
}

// @func 0x006af270
Turret* sub_06af270(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_1610050) ? (Turret*)p : nullptr;
}

// @func 0x006af2b0
const Turret* sub_06af2b0(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_1610050) ? (const Turret*)p : nullptr;
}

// @func 0x006af2f0 sym=_ZN6TurretC2Ev
Turret::Turret()
{
    set(this,0x9c0,nullptr);
    set(this,0x9d8,nullptr);
    field_9f4=field_9f8=0;
    sub_0898520(&field_a04,nullptr);
    m_targetPos.m=_mm_setzero_ps();
    field_a28=field_a2c=m_desiredPitch=m_desiredYaw=0;
    field_a94=2;
    field_a98=3.5f;
    field_a9c=0.25f;
    field_aa0=field_aa4=1000;
    set(this,0xad0,nullptr);
    set(this,0xac0,nullptr);
    field_ab0=field_ab4=field_ab8=field_abc=0;
    field_9f8|=0x20;
}

// @func 0x006af5b0
RigidBody* Turret::vf_418(U32 id)
{
    return id==0xc8bef1a3 || id==0x3e97b124 || id==0x2ae7d6db ? NdGameObject::vf_418(id) : NULL;
}
static bool finite3(Unk_Vec4 v) {
    return __builtin_isfinite(v.m[0]) && __builtin_isfinite(v.m[1]) && __builtin_isfinite(v.m[2]);
}

// @func 0x006b01b0
void sub_06b01b0(Turret* t,const Unk_Vec4* p,const Unk_Vec4* v)
{
    t->m_targetPos=*p;
    t->m_targetVel=*v;
    RECON_ASSERT(finite3(t->m_targetPos),"IsFinite(m_targetPos)",TURRET_FILE,"SetTargetPos",0x359);
    RECON_ASSERT(finite3(t->m_targetVel),"IsFinite(m_targetVel)",TURRET_FILE,"SetTargetPos",0x35a);
}

// @func 0x006b0290
Unk_Binding Turret::vf_768() { return m_boundFrame; }

// @func 0x006b04f0
void Turret::vf_70() { vf_58(); }
static void stopSound(Unk_ProcessHandle& h)
{
    if (valid(h)) {
        sub_0a7f5c0(h.m_pRec,h.m_id);
        set(&h,0,nullptr);
    }
}

// @func 0x006b0500 sym=_ZN6TurretD1Ev


// @func 0x006b05d0 sym=_ZN6TurretD0Ev
Turret::~Turret()
{
    if (auto pack=sub_0898540(&field_a04)) slot<void>(pack,0x50);
    stopSound(field_ac0);
    stopSound(field_ad0);
}

// @func 0x006b0a30
U32 Turret::vf_260() { return field_a00; }

// @func 0x006b0a40
void Turret::vf_7a0(const Unk_Vec4* pos,const Unk_Vec4* vel,bool flag)
{
    sub_06b01b0(this,pos,vel);
    field_9f8=(field_9f8&~0x30u)|(U32(flag)<<4)|0x20;
}

// @func 0x006b0b30
void Turret::vf_7a8(float pitch,float yaw)
{
    auto& flags = *reinterpret_cast<U8*>(&field_9f8);
    if (flags & 4) {
        m_desiredPitch = pitch;
        m_desiredYaw = yaw;
        flags &= ~0x10;
    }
}

// @func 0x006b1160
Unk_Vec4 sub_06b1160(const Turret* t) { return t->m_targetPos; }

// @func 0x006b1d00
Locator Turret::vf_798()
{
    Unk_AttachIndex i(0xff);
    sub_0a053b0(sub_07e05f0(this),&i,0x70864d81);
    return GetLocator(sub_07e05f0(this),i);
}

// @func 0x006b2c90
void sub_06b2c90(Process* p)
{
    auto t=(Turret*)p;
    t->field_a40=t->field_aa8;
    t->field_a44=t->field_aac;
}

// @func 0x006b2e40 sym=_ZN6Turret6ActiveC2Ev
Turret::Active::Active() : field_18(false) {}

// @func 0x006b3030
void Turret::Active::Exit() { sub_06aeac0((Unk_TurretList*)g_160fe48); }

// @func 0x006b3650
Unk_ProcessStateObj* Turret::Active::StateFactory(const Unk_StateRecord* rec,void*)
{
    auto state=new Active;
    state->m_pRecord=rec;
    return state;
}

// @func 0x006b3680
void Turret::vf_58() { sub_0a802a0(this,&g_16100e0); }

// @func 0x006b3690
I32 Unk_14d3368::vf_08(const void*,Unk_ProcessHandleRec*,U32) { return -1; }

// @func 0x006b3900 sym=_ZN11Unk_14d3368D1Ev


// @func 0x006b3910 sym=_ZN11Unk_14d3368D0Ev
Unk_14d3368::~Unk_14d3368() {}

// @func 0x006b3930
bool Turret::vf_498() { return 1; }

// @func 0x006b3940
I32 Turret::vf_6c0() { return field_9fc; }

// @func 0x006b3950
NdInteractControl* Turret::vf_760() { return new Unk_14d3368; }

// @func 0x006b3990
BoundFrame Turret::vf_7b0() { return m_boundFrame; }

// @func 0x006b39b0
BoundFrame Turret::vf_7b8() { return m_boundFrame; }

// @func 0x006b39d0
bool Turret::vf_7c0() { return !(field_9f8&1); }

// @func 0x006b39e0
bool Turret::vf_7c8() { return !(field_9f8&2); }

// @func 0x006b39f0
bool Turret::vf_7d0() { return true; }

// @func 0x006b3a00 sym=_ZN6Turret6ActiveD1Ev


// @func 0x006b3a10 sym=_ZN6Turret6ActiveD0Ev
Turret::Active::~Active() {}

// @func 0x006b3a30 sym=_GLOBAL__sub_I_turret.cpp
static struct Unk_Init679 {
    Unk_Init679() {
        sub_06ae790((Unk_TurretList*)g_160fe48);
        static const char name[]="Turret";
        auto id=StringToStringId(name,true);
        sub_0beb8e0(&g_1610050,(void*)name,id,sub_06af240,0x10000,StringToStringId("ProcessWeapon",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1610050,g_1520448);
        sub_001b9a0(&g_16100e0,name,"Active",Turret::Active::StateFactory,StringToStringId("Active",true),6);
    }
} s_init679;


// @func 0x006b02d0
void Turret::vf_378(U64)
{
    auto sys=[&](){return (Unk_AttachSystem*)sub_07e05f0(this);};
    sub_0a04e30(sys(),5);
    Unk_AttachPointSpec a(0x70864d81,sub_07e00e0(this,0x3e97b124));
    sub_0a05200(sys(),&a);
    auto j=sub_07e00e0(this,0xc8bef1a3);
    if (j==-1) j=sub_07e00e0(this,0xf47e83c6);
    Unk_AttachPointSpec b(0xcbdbf00c,j);
    sub_0a05200(sys(),&b);
    auto side=[&](U32 id,float x) {
        Locator offset(_mm_setr_ps(x,-.0438f,-.339f,-.0438f),axis(3));
        Unk_AttachPointSpec p(id,sub_07e00e0(this,0x3e97b124),offset);
        sub_0a05200(sys(),&p);
    };
    side(0x2b4b863b,-.1794f);
    side(0x5b9ec3a8,.1594f);
    if (auto art=sub_06c0f40(this)) {
        m_gripJoint=sub_07e00e0(this,at<U32>(art,0x78));
        auto cache=sub_09f88d0(sub_07dcc00(this));
        if (m_gripJoint>at<U16>(*(void**)cache,0xc)) m_gripJoint=0;
        Unk_AttachPointSpec p(0x38bcbb1f,m_gripJoint,sub_067bad0());
        sub_0a05200(sys(),&p);
    }
}

// @func 0x006b05f0
void Turret::vf_78(Unk_Event* event)
{
    auto& first=event->m_numParams>0 ? event->m_params[0] : g_17697c0;
    auto read=[&](float& speed,float& up,float& down){
        speed=at<float>(&first,0);
        if (event->m_numParams>1) {
            up=at<float>(&event->m_params[1],0);
            down=event->m_numParams>2 ? at<float>(&event->m_params[2],0) : up;
        }
    };
    switch(event->m_message) {
    case 0xa4a7e503: read(field_a40,field_a50,field_a58); break;
    case 0xc2876dce: read(field_a44,field_a54,field_a5c); break;
    case 0xb2f05c1d: field_9f8&=~5; break;
    case 0x8c89e304: sub_06b0740(this,nullptr); break;
    case 0x8932683e: SetAmmo((I32)first.m_value,vf_6c0()); break;
    default: ProcessWeapon::vf_78(event); break;
    }
}
static void notifyUser(Process* from,Process* to,U32 id,Unk_BoxedValue arg={})
{
    Unk_BoxedValue out,blank={};
    sub_0a71ca0(&out,from?from->m_pHandle:nullptr,from?from->field_8c:0,id,
                to?to->m_pHandle:nullptr,to?to->field_8c:0,&arg,&blank,&blank,&blank);
}

// @func 0x006b0740
void sub_06b0740(Process* p,Process* user)
{
    if (user && user!=p) notifyUser(nullptr,p,0x57fbb94f,{user->field_a8,0,3});
    else if (!user && valid(((Turret*)p)->field_9c0) && object(p,0x9c0)!=p) {
        auto old=touch(at<Unk_ProcessHandleRec*>(p,0x9c0));
        notifyUser(nullptr,p,0xe724658,{old->field_a8,0,3});
    }
    set(p,0x9c0,user);
    if (!user && Unk_NetIsNetGame()) {
        auto t=(Turret*)p;
        t->field_9f8&=~1;
        sub_041df00(nullptr,p->field_a8,t->vf_6b8());
    }
}

// @func 0x006b2cb0
void Turret::vf_2f8(U64 a)
{
    if (sub_0a0c2a0(at<void*>((void*)a,8))==0xc7fd990c) {
        auto loc=vf_728();
        Unk_WeaponFireInfo info;
        info.m_58=0x424;
        info.m_dir=forward(loc.m_rot.m);
        auto start=loc.m_pos;
        ProjectileEmission(0,&info,&start,&loc.m_pos,true);
    } else NdDrawableObject::vf_2f8(a);
}

// @func 0x006b2e60
void Turret::Active::Enter()
{
    sub_06aea30((Unk_TurretList*)g_160fe48,m_pOwner);
    auto t=(Turret*)m_pOwner;
    auto data=at<Unk_AnimData*>(sub_07dcc00(t),0x18);
    auto j=t->field_a08;
    j[0]=data->FindJointIndex(0xc8bef1a3);
    if (j[0]==-1) j[0]=data->FindJointIndex(0xf47e83c6);
    j[1]=data->FindJointIndex(0x3e97b124);
    j[2]=data->FindJointIndex(0x824a0c3);
    j[3]=data->FindJointIndex(0xa28884eb);
    j[4]=data->FindJointIndex(0x48c49027);
    j[5]=data->FindJointIndex(0x61f91a51);
    j[6]=data->FindJointIndex(0xc1793183);
    j[7]=data->FindJointIndex(0xcc3a175a);
    if (j[0]<0) sub_0776d40(&g_1642b90,"Turret %s does not have joint named 'gunmount' or'rotate'\n",t->vf_30());
    if (j[1]<0) sub_0776d40(&g_1642b90,"Turret %s does not have joint named 'gun'\n",t->vf_30());
}

// @func 0x006b30b0
void Turret::Active::Update()
{
    auto t=(Turret*)m_pOwner;
    auto loc=t->m_boundFrame.GetLocatorWs();
    t->Turret::vf_798();
    if (auto p=object(t,0x9d8)) {
        auto parent=sub_07dbfd0(p);
        loc=parent->m_boundFrame.GetLocatorWs();
        if (auto control=sub_07dcc00(parent)) {
            auto data=at<Unk_AnimData*>(control,0x18);
            I32 i=data->FindJointIndex(t->field_9e8);
            if (i>=0) loc=*sub_09f6a80((void*)((U8*)data+0x28),i);
        }
    }
    auto q=loc.m_rot.m;
    loc.m_rot.m=UnkV_NormalizeOr(q,UnkV_Dot4(q,q),axis(3));
    t->sub_07cdd90(loc);
    ProcessWeapon::Active::Update();
    if (t->field_9f8&8) slot<I32>(t,0x6a8,1000,1.f);
    if (!t->vf_6b8() && sub_0898540(&t->field_a04) && sub_0877980((Unk_ActionPack*)sub_0898540(&t->field_a04)))
        slot<void>(sub_0898540(&t->field_a04),0x50);
    if (field_18 && fabsf(t->m_desiredPitch-t->field_a28)<=.008726646f &&
                    fabsf(t->m_desiredYaw-t->field_a2c)<=.008726646f) {
        field_18=false;
        sub_06b0740(t,nullptr);
    }
}

// @func 0x006b3360
void Turret::Active::OnEvent(Unk_Event* ev)
{
    if (ev->m_message!=0xca3f8211) return NdAttachableObject::Active::OnEvent(ev);
    auto t=(Turret*)m_pOwner;
    if (t->vf_7d0() || (object(t,0x9c0) && object(t,0x9c0)!=t)) {
        sub_0776d40(&g_1642b90,"force-aim-at %s: Cannot aim at when a character is using me.\n",t->vf_30());
        return;
    }
    if (ev->m_numParams<=0) return;
    auto e=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),(U32)ev->m_params[0].m_value);
    if (!e) {
        sub_0776d40(&g_1642b90,"force-aim-at %s: spawner lookup failed.\n",t->vf_30());
        return;
    }
    auto pos=sub_0795d20(e).m_pos;
    float duration=ev->m_numParams>=2 ? at<float>(&ev->m_params[1],0) : 0;
    Unk_Vec4 zero=_mm_setzero_ps();
    t->vf_7a0(&pos,&zero,false);
    t->UpdateAiming();
    t->field_a40=duration ? fabsf(t->m_desiredPitch-t->field_a28)/duration : 1000;
    t->field_a44=duration ? fabsf(t->m_desiredYaw-t->field_a2c)/duration : 1000;
    t->vf_7a0(&pos,&zero,false);
    t->UpdateAiming();
    sub_06b0740(t,t);
    field_18=true;
}

// @func 0x006b36a0
void Unk_14d3368::vf_30(Process* self,Process* who,U32)
{
    auto t=sub_06af270(self);
    RECON_ASSERT(t,"pSelf",TURRET_FILE,"RequestNetInteract",0x4d4);
    t->field_9f8&=~4;
    notifyUser(self,who,0x1cf6c3d6,{t->field_a8,0,3});
    sub_041da90(who,t->field_a8,-1);
}

// @func 0x006b37f0
void Unk_14d3368::vf_38(Process* self,U32 member,float)
{
    auto t=sub_06af270(self);
    RECON_ASSERT(t,"pSelf",TURRET_FILE,"OnNetInteract",0x4df);
    if (auto tracker=sub_03f1850(g_15d5d40,member)) {
        sub_06b0740(t,object(tracker,8));
        t->field_9f8|=5;
    }
}

static __m128 localVector(Turret* t,__m128 pos,__m128 origin)
{
    return UnkQ_Rotate(UnkQ_Conj(t->m_boundFrame.GetLocatorWs().m_rot.m),pos-origin);
}
static __m128 horizontal(__m128 v) { return v*_mm_setr_ps(1,0,1,0); }

// @func 0x006b0b60
void Turret::UpdateAiming()
{
    auto gun=Turret::vf_798();
    Unk_AttachIndex i(0xff);
    sub_0a053b0(sub_07e05f0(this),&i,0xcbdbf00c);
    auto mount=GetLocator(sub_07e05f0(this),i);
    m_boundFrame.GetLocatorWs();
    m_boundFrame.GetLocatorWs();
    auto p=unit(localVector(this,m_targetPos.m,gun.m_pos.m));
    auto y=unit(horizontal(localVector(this,m_targetPos.m,mount.m_pos.m)));
    float yaw=__builtin_fminf(acosf(clamp(y[2],-1,1)),field_a80);
    m_desiredPitch=clamp(asinf(clamp(p[1],-1,1)),field_a88,field_a84);
    m_desiredYaw=y[0]>0 ? -yaw : yaw;
    RECON_ASSERT(__builtin_isfinite(m_desiredYaw),"IsFinite(m_desiredYaw)",TURRET_FILE,"UpdateAiming",0x21b);
    RECON_ASSERT(__builtin_isfinite(m_desiredPitch),"IsFinite(m_desiredPitch)",TURRET_FILE,"UpdateAiming",0x21c);
    constexpr float pi=3.14159265f;
    if (field_a80>=pi) {
        float delta=m_desiredYaw-field_a2c;
        if (delta>pi) m_desiredYaw-=2*pi;
        else if (delta<-pi) m_desiredYaw+=2*pi;
    }
    auto rate=[&](__m128 tangent,__m128 origin,float limit) {
        float r=dot(tangent,m_targetVel.m)/__builtin_fmaxf(.1f,length(origin-m_targetPos.m));
        if (fabsf(r)>limit) r*=limit/r;
        return r;
    };
    field_a3c=rate(_mm_setr_ps(-y[2],0,y[0],0),mount.m_pos.m,field_a44);
    field_a38=rate(_mm_setr_ps(p[1]*y[0],-dot(p,y),p[1]*y[2],0),gun.m_pos.m,field_a40);
}

// @func 0x006b1170
void sub_06b1170(float* pos,float* vel,float dt,float goal,float end,float maximum,float accel,float decel)
{
    auto sign=[](float x){ return x<0 ? -1.f : x==0 ? 0.f : 1.f; };
    float delta=goal-*pos,v=*vel;
    if (delta*end<=0) end=0;
    if (fabsf(end)>maximum) end*=maximum/end;
    float stopping=(maximum*maximum-end*end)*.5f/decel;
    auto braking=[&](float d){ return sign(d)*(goal-sign(d)*stopping-*pos)<0; };
    bool slow=braking(delta) && fabsf(v)>fabsf(end) && end*v>=0;
    *pos+=v*dt;
    if (slow) {
        float t=__builtin_fminf(fabsf(*vel)/decel,dt);
        *pos+=sign(*vel)*(-.5f*decel*(t*t));
    }
    float d=goal-*pos;
    float desired=sign(d)*(braking(d) ? sqrtf(end*end+2*decel*fabsf(d)) : maximum);
    bool speeding=desired*(*vel)>0 && fabsf(desired)>fabsf(*vel);
    float step=__builtin_fmaxf(0,dt*(speeding ? accel : decel));
    *vel+=clamp(desired-*vel,-step,step);
    if (delta*d<=0 && v*(*vel)<=0) {
        *pos=goal;
        *vel=0;
    }
}

// @func 0x006b1370
void sub_06b1370(Turret* t,float dt)
{
    bool used=object(t,0x9c0)!=nullptr;
    float dp=t->m_desiredPitch-t->field_a28,dy=t->m_desiredYaw-t->field_a2c;
    sub_06b1170(&t->field_a28,&t->field_a48,dt,t->m_desiredPitch,t->field_a38,
                used?t->field_a40:3,used?t->field_a50:3,used?t->field_a58:3);
    sub_06b1170(&t->field_a2c,&t->field_a4c,dt,t->m_desiredYaw,t->field_a3c,
                used?t->field_a44:3,used?t->field_a54:3,used?t->field_a5c:3);
    t->field_a28=clamp(t->field_a28,t->field_a88,t->field_a84);
    t->field_a2c=clamp(t->field_a2c,-t->field_a80,t->field_a80);
    if ((t->field_9f8&0x10) && (t->m_desiredYaw-t->field_a2c)*dy<=0 && (t->m_desiredPitch-t->field_a28)*dp<=0) {
        if (auto owner=object(t,0x9c0)) notifyUser(nullptr,owner,0xd0fd75b5);
        t->field_9f8&=~0x10;
    }
}

// @func 0x006b1690
void Turret::vf_7d8(float a,float b)
{
    float dt=GetProcessDeltaTime();
    if (dt<=0) return;
    if (!field_ab0) stopSound(field_ac0);
    if (!field_ab8) stopSound(field_ad0);
    if (!field_ab0 && !field_ab8) return;
    a*=1/dt;
    b*=1/dt;
    if (a>g_160fe3c) g_160fe3c=a;
    if (b>g_160fe40) g_160fe40=b;
    auto update=[&](Unk_ProcessHandle& h,float speed,U32 id,U32 attach,bool active) {
        if (speed<(active?.05f:.15f)) stopSound(h);
        else if (id && !active) {
            alignas(16) U8 buf[0x220];
            auto spawn=(Unk_SfxSpawnInfo*)buf;
            Unk_ProcessHandle parent={};
            set(&parent,0,this);
            sub_0702e10(spawn,id,parent,0,attach,3);
            set(&h,0,sub_0a80bb0(spawn,nullptr));
        }
    };
    bool second=valid(field_ad0);
    update(field_ac0,a,field_ab0,field_ab4,valid(field_ac0));
    update(field_ad0,b,field_ab8,field_abc,second);
}

// @func 0x006b1a00
bool sub_06b1a00(Process* obj,const Unk_Vec4& pos)
{
    auto t=(Turret*)obj;
    Unk_AttachIndex i(0xff);
    sub_0a053b0(sub_07e3df0(t),&i,0x70864d81);
    auto loc=GetLocator(sub_07e3df0(t),i);
    auto p=unit(localVector(t,pos.m,loc.m_pos.m));
    if (acosf(unit(horizontal(p))[2])>t->field_a80) return false;
    float pitch=asinf(p[1]);
    if (p[1]<=0) pitch=-pitch;
    return !(pitch>t->field_a84 || pitch<t->field_a88);
}

// @func 0x006b1be0
void sub_06b1be0(Turret* t)
{
    t->Turret::vf_798();
    t->m_boundFrame.GetLocatorWs();
    // Only the trigonometric evaluations survive in this build.
    auto half=[](float a) { (void)sinf(a*.5f); (void)cosf(a*.5f); };
    half(-t->field_a80);
    half(t->field_a80);
    half(-t->field_a84);
    half(-t->field_a88);
}

// @func 0x006b1d50
void sub_06b1d50(Turret* t,float* first,float* second)
{
    auto cache=&at<Unk_AnimDataSub28>(at<void*>(sub_07dcc00(t),0x18),0x28);
    auto angle=[&](int i) {
        if (i<0) return 0.f;
        auto base=sub_09f6900(cache);
        auto active=sub_09f6c50(cache,i);
        Unk_Vec4 q=UnkQ_Mul(UnkQ_Conj(base[i].m_rot.m),active->m_rot.m);
        Unk_Vec4 angles;
        sub_0c6eb80(&angles,q);
        return angles.m[0];
    };
    *first=angle(t->field_a08[0]);
    *second=angle(t->field_a08[1]);
}

void* sub_0bc4cb0(U32,bool);

// @func 0x006af5d0
I32 Turret::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto spawn=(Unk_SpawnInfo_14ed1f0*)info;
    field_9f8=0;
    field_a00=spawn->sub_0a6ecf0();
    if (!field_a00) return 0xcf60003;
    Unk_SpawnInfo_14ed1f0 copy=*spawn;
    Unk_WeaponSpawnData data;
    auto sid=[&](U32 key,U32 fallback=0){return slot<U32>(info,0x20,key,&fallback);};
    auto val=[&](U32 key,float def){return slot<float>(info,0x18,key,&def);};
    auto flag=[&](U32 key,U32 bit) {
        bool initial=(field_9f8&bit)!=0;
        bool value=slot<bool>(info,8,key,&initial);
        field_9f8=(field_9f8&~bit)|(value?bit:0);
    };
    data.m_78=sid(0x8463e5a1);
    data.m_7c=1;
    flag(0xcff2c860,1);
    flag(0x8c9a8234,2);
    if (auto extra=info->field_28) {
        memcpy(&field_9d8,extra,12);
        memcpy(&field_9e8,(U8*)extra+0x10,16);
        auto& flags=at<U16>(this,0x8e0);
        flags=(flags&~32)|(at<U8>(extra,0x14)<<5);
        at<U32>(this,0x884)=field_9f0;
        if (field_9f4) data.m_78=field_9f4;
    }
    copy.field_28=&data;
    I32 result=ProcessWeapon::vf_60(&copy);
    if (result>0) return result;
    if (auto anim=sub_07dea90(this)) at<U32>(anim,0x178)=1;
    if (at<void*>(this,0x510)) sub_091dd60(at<void*>(this,0x210),3);
    vf_3b8(sub_0062a30());
    auto pos=m_boundFrame.GetLocatorWs().m_pos;
    pos.m+=forward(m_boundFrame.GetLocatorWs().m_rot.m)*_mm_set1_ps(100);
    Unk_Vec4 zero=_mm_setzero_ps();
    sub_06b01b0(this,&pos,&zero);
    ChangeParentProcess(object(this,0x9d8)?g_1769bb0.field_c8:g_1769bb0.field_c0);
    constexpr float rad=.01745329252f;
    field_a80=rad*val(0x461a3819,360);
    field_a84=rad*val(0x49ed6e30,45);
    field_a88=rad*val(0xd665f0f1,-45);
    field_aa0=val(0x5f0baf68,field_aa0);
    field_aa4=val(0xab55d72d,field_aa4);
    field_a9c=val(0xc1aceaf4,field_a9c);
    field_aa8=val(0x594d8e03,3);
    field_aac=val(0x966f233e,1);
    sub_06b2c90(this);
    field_a48=field_a4c=0;
    field_a50=val(0xfd3dd672,3);
    field_a54=val(0x321f7b4f,3);
    field_a58=val(0x542b56a0,3);
    field_a5c=val(0x9b09fb9d,3);
    field_a8c=rad*val(0xe0dfea8,45);
    field_a90=rad*val(0x91856069,-45);
    field_a98=val(0xf0007ed3,field_a98);
    field_a94=val(0x6f0c4976,field_a94);
    I32 count=0;
    count=slot<I32>(info,0x10,0x4aac05f7,&count);
    if (count<0) {
        field_9f8|=8;
        count=1000;
    }
    field_9fc=count;
    slot<I32>(this,0x6a8,count,1.f);
    field_9d0=sid(0x9e4ca2b8,0x4cbe7361);
    if (!sub_0bc4cb0(field_9d0,false)) field_9d0=0x4cbe7361;
    auto desc=at<void*>(spawn->field_58,0);
    auto pack=desc?at<Unk_TurretActionPack*>(desc,0x70):nullptr;
    if (pack) {
        BoundFrame frame=m_boundFrame;
        int i=((Unk_AnimData*)sub_07dea90(this))->FindJointIndex(0xf09849b6);
        if (i>=0) {
            auto x=sub_09f6900(&at<Unk_AnimDataSub28>(sub_07dea90(this),0x28))[i];
            auto f=frame.GetLocatorWs();
            f.m_pos.m+=UnkQ_Rotate(f.m_rot.m,x.m_trans.m);
            f.m_rot.m=UnkQ_Mul(f.m_rot.m,x.m_rot.m);
            frame.SetLocatorWs(f);
        }
        pack->m_frame=frame;
        Unk_ApRegisterParams params;
        params.pLevel=(Level*)spawn->sub_0a6ed30();
        params.m_bindSpawnerId=at<U32>(this,0x138);
        params.m_offset=pack->m_offset;
        pack->TryRegisterSelf(params);
        sub_008f3c0(pack,this);
        if (sub_07e64f0(this)) {
            Unk_Vec4 off=_mm_setr_ps(0,0,.25f,0);
            sub_07e6650(this,&off,.75f,.25f);
        }
    }
    sub_0898520(&field_a04,pack);
    at<Unk_AnimData*>(sub_07dcc00(this),0x18)->SetStateA(1,2);
    if (auto draw=sub_07e0050(this)) sub_0ad09c0(draw,0x48200);
    field_ab0=sid(0x695c0543);
    field_ab4=sid(0x3bdc636c);
    field_ab8=sid(0xc5376cf2);
    field_abc=sid(0x98840a8);
    set(this,0xac0,nullptr);
    set(this,0xad0,nullptr);
    if (Unk_NetIsNetGame()) {
        I32 arg=0;
        g_15deb40.AddNetInteractable(this,&arg);
    }
    if (auto e=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),sid(0xe3e97686)))
        sub_0796530(e,nullptr,nullptr,0,0,~0u);
    return 0;
}


// @func 0x006b1f30 sym=_ZN6Turret6vf_348Ev
void Turret::vf_348()
{
    ProcessWeapon::vf_348();
    auto art=sub_06c0f40(this);
    auto instance=[&](){return sub_09b5ef0(sub_09f9d20(sub_07dcc00(this),0x7339d08c));};
    U32 animId=0;
    if (instance()) {
        auto anim=at<void*>(instance(),0x60);
        if (anim) animId=StringToStringId(at<const char*>(anim,0),true);
    }
    U32 artId=art?at<U32>(art,0xc):0;
    float yaw=0,pitch=0;
    bool layered=animId && animId!=0x41c84248 && animId!=artId;
    bool integrate=true;
    if (layered) {
        sub_06b1d50(this,&yaw,&pitch);
        if (!field_9c0.m_pRec) integrate=false;
        else if (valid(field_9c0) && !(field_9f8&4)) UpdateAiming();
    } else if (field_9f8&4) {
        if (!valid(field_9c0)) field_9f8&=~5;
    } else if (valid(field_9c0)) {
        UpdateAiming();
    } else {
        m_desiredPitch=vf_7d0()?field_a84*57.29578f*.017453293f:field_a28;
        m_desiredYaw=field_a2c;
        field_a38=field_a3c=0;
    }
    float oldPitch=field_a28,oldYaw=field_a2c;
    constexpr float pi=3.14159265f;
    if (integrate) {
        sub_06b1370(this,GetProcessDeltaTime());
        if (field_a2c>pi) {
            field_a2c-=2*pi;
            m_desiredYaw-=2*pi;
        }
        if (field_a2c<-pi) {
            field_a2c+=2*pi;
            m_desiredYaw+=2*pi;
        }
        yaw+=field_a2c;
        pitch+=field_a28;
    } else {
        field_a2c=yaw;
        field_a28=pitch;
    }
    auto change=[](float d){ return fabsf(__builtin_fmodf(d-pi,2*pi)+pi); };
    vf_7d8(change(yaw-oldYaw),change(pitch-oldPitch));
    float cy=cosf(-yaw),sy=sinf(-yaw),cp=cosf(-pitch),sp=sinf(-pitch);
    Unk_Mat44 ymat={{_mm_setr_ps(cy,0,-sy,0),axis(1),_mm_setr_ps(sy,0,cy,0),axis(3)}};
    Unk_Mat44 pmat={{axis(0),_mm_setr_ps(0,cp,sp,0),_mm_setr_ps(0,-sp,cp,0),axis(3)}};
    Unk_Vec4 yq,pq;
    sub_0cd1060(&yq,ymat);
    sub_0cd1060(&pq,pmat);
    auto joints=&at<Unk_AnimDataSub28>(at<void*>(sub_07dcc00(this),0x18),0x28);
    auto apply=[&](I32 index,Unk_Vec4 delta,Unk_Vec4 offset,I32 line) {
        if (index<0) return;
        auto loc=*sub_09f6a80((void*)joints,index);
        auto q=loc.m_rot.m,p=loc.m_pos.m;
        auto inv=UnkQ_Conj(q);
        auto relative=UnkQ_Rotate(inv,_mm_setzero_ps()-p);
        auto rotation=UnkQ_Mul(q,UnkQ_Mul(delta.m,inv));
        auto translation=p+UnkQ_Rotate(q,UnkQ_Rotate(delta.m,relative)+offset.m);
        Locator adjusted(UnkQ_Rotate(rotation,p)+translation,UnkQ_Mul(rotation,q));
        auto root=m_boundFrame.GetLocatorWs();
        Unk_AnimJointSqt params;
        sub_09dd2d0(joints,&params,index,&adjusted,&root);
        auto& quat=params.m_rot;
        RECON_ASSERT(finite3(quat) && __builtin_isfinite(quat.m[3]),"IsFinite(params.m_quat)",
                     TURRET_FILE,"PostAnimBlending_Async",line);
        if (!sub_0c6e5d0(quat)) quat.m=UnkV_NormalizeOr(quat.m,UnkV_Dot4(quat.m,quat.m),axis(3));
        sub_09f7160(joints,index,(Unk_AnimJointXform*)&params);
    };
    if (GetProcessDeltaTime()>0) {
        apply(field_a08[1],pq,pmat.row[3],0x3f1);
        apply(field_a08[0],yq,ymat.row[3],0x401);
    }
    at<Unk_AnimData*>(sub_07dcc00(this),0x18)->SetMode(3);
}
