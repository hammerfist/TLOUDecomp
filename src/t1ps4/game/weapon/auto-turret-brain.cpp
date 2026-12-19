// t1ps4/src/game/weapon/auto-turret-brain.cpp (TU 670, 0x69a2b0..0x69d238, 39 functions).
// Evidence: assert path in Fire and type registration in 0x69d100. Reconstructed by gp8.
// INFERRED: script-driven controller, alternate target process or bound frame,
// an asynchronous collision query and an update timer. See unk/game-turret.h.
#include "unk/static-init.h"
#include "unk/game-turret.h"
using namespace Unk_Turret;

Unk_TypeRecord g_160f7d0;
static Unk_StaticWord g_160f7c0(0);
static AutoTurretBrain* g_160f7c8;
Unk_ScriptNativeRecord g_160f860,g_160f878,g_160f890,g_160f8a8;
static Unk_CastJob* casts(AutoTurretBrain* b) { return (Unk_CastJob*)b->field_2a0; }


// @func 0x0069a2b0
void* sub_069a2b0(void*,void* p)
{
    if (!p) p=operator new(sizeof(AutoTurretBrain));
    return new(p) AutoTurretBrain;
}

// @func 0x0069a390 sym=_ZN15AutoTurretBrainC2Ev
AutoTurretBrain::AutoTurretBrain()
{
    at<bool>(this,0x290)=false;
    at<U32>(this,0x294)=0;
    sub_0935bc0(casts(this));
    set(this,0x388,nullptr);
    field_370.m=_mm_setzero_ps();
    field_380=0;
    field_400=false;
    set(this,0x408,nullptr);
    memset(&field_420,0,0x3f);
}

// @func 0x0069a460 sym=_ZN15AutoTurretBrainD1Ev


// @func 0x0069a4b0 sym=_ZN15AutoTurretBrainD0Ev
AutoTurretBrain::~AutoTurretBrain() { sub_0927c10(casts(this)); }


// @func 0x0069c320
Locator sub_069c320(AutoTurretBrain* b)
{
    return pose(object(b,0x408));
}

// @func 0x0069a870
Unk_Vec4 sub_069a870(AutoTurretBrain* b)
{
    if (auto t=object(b,0x388)) {
        if (!Unk_TypeRecordIsA(t->field_38,&g_1645530)) return pose(t).m_pos;
        if (at<U32>(t,0x30)==0xa5a63e9b) {
            auto pos=sub_069c320(b).m_pos;
            return sub_04ad590(t,&pos);
        }
        return slot<Locator>(t,0x258,0x3664cf97).m_pos;   // slot +0x258 returns a Locator
    }
    if (b->field_400) return b->field_3a0.GetLocatorWs().m_pos;
    auto loc=sub_069c320(b);
    return loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,5,0));
}

// @func 0x0069a510
I32 AutoTurretBrain::vf_60(Unk_ProcessSpawnInfo* info)
{
    sub_0a802f0(this,info->GetNameId(field_a8));
    I32 result=SsProcess::vf_60(info);
    if (result>0) {
        sub_0a7f2f0(this,"Base class Init failed (%s)!",sub_0c86840(&result));
        return result;
    }
    auto& skill=at<U32>(this,0x294);
    if (auto data=info->field_28) {
        skill=at<U32>(data,0x10);
        field_458=at<float>(data,0x14);
        memcpy(&field_408,data,12);
        at<bool>(this,0x290)=at<bool>(data,0x18);
    }
    U32 def=0;
    U32 id=slot<U32>(info,0x20,0xab3bafeb,&def);
    if (!id) {
        sub_0a7f2f0(this,"Invalid turret!");
        return 0xcf10002;
    }
    auto byId=sub_07eaa10(id);
    if (byId && sub_0bebb00(byId->field_38,0xc3792632)) set(this,0x408,byId);
    auto turret=object(this,0x408);
    if (!turret) {
        sub_0a7f2f0(this,"Unable to find turret %s!","");
        return 0xcf10000;
    }
    def=0;
    if (auto owner=sub_0a7a3d0(&g_1769bb0,slot<U32>(info,0x20,0x370f8913,&def)))
        sub_06b0740(turret,owner);
    if (!object(turret,0x9c0)) sub_06b0740(turret,this);
    skill=slot<U32>(info,0x20,0xe3db0e62,&skill);
    if (!skill) {
        sub_0a7f2f0(this,"Invalid weapon skill!");
        return 0xcf10002;
    }
    float fallback=-1;
    float requested=slot<float>(info,0x18,0x690a864a,&fallback);
    float base=slot<float>(turret,0x720,0);
    field_454=base>requested ? base : requested;
    fallback=-1;
    float scale=slot<float>(info,0x18,0x40281b6f,&fallback);
    if (scale>=0) field_458=scale;
    field_420=sub_069a870(this);
    field_430.m=_mm_setzero_ps();
    at<U8>(this,0x42)|=0x10;
    return 0;
}

// @func 0x0069b010
bool sub_069b010(AutoTurretBrain* b) { return object(b,0x388) || b->field_400; }

// @func 0x0069b310
Process* sub_069b310(AutoTurretBrain* b) { return object(b,0x388); }
static float step(float value,float target,float amount)
{
    if (amount<0) amount=0;
    return value+clamp(target-value,-amount,amount);
}

// @func 0x0069b3a0
void sub_069b3a0(AutoTurretBrain* b)
{
    b->field_448=step(b->field_448,0,2*GetProcessDeltaTime());
    if (b->field_448<0.01f && b->field_45c) {
        b->field_45c=false;
        b->field_44c=0;
    }
}

// @func 0x0069b420
void sub_069b420(AutoTurretBrain* b,float duration)
{
    b->field_448=step(b->field_448,1,(1/b->field_450)*GetProcessDeltaTime());
    if (!b->field_45c) {
        if (!(b->field_448>0.99f)) return;
        b->field_45c=true;
        b->field_44c=1;
    }
    b->field_44c=step(b->field_44c,0,(1/duration)*GetProcessDeltaTime());
    if (b->field_44c<0.01f) {
        b->field_45c=false;
        b->field_448=0;
        b->field_450=sub_0c6f700()+0.5f;
    }
}

// @func 0x0069be70
void sub_069be70(AutoTurretBrain* b,Process* target)
{
    Unk_ProcessHandle h;
    h.m_pRec=target ? target->m_pHandle : nullptr;
    h.m_id=target ? target->field_8c : 0;
    at<Unk_ProcessHandle>(b,0x388)=h;
    b->field_380=1;
    b->field_400=false;
}

// @func 0x0069beb0
void sub_069beb0(AutoTurretBrain* b,const BoundFrame& frame)
{
    set(b,0x388,nullptr);
    b->field_380=1;
    b->field_3a0=frame;
    b->field_400=true;
}

// @func 0x0069bf00
void sub_069bf00(AutoTurretBrain* b)
{
    set(b,0x388,nullptr);
    b->field_400=false;
}

// @func 0x0069bf20
void sub_069bf20(AutoTurretBrain* b,bool v)
{
    if (v!=b->field_45e) b->field_45e=v;
}

// @func 0x0069c1d0
Process* sub_069c1d0(AutoTurretBrain* b)
{
    auto t=object(b,0x408);
    return t ? object(t,0x9c0) : nullptr;
}

// @func 0x0069c810
const Process* sub_069c810(const AutoTurretBrain* b)
{
    auto t=object((void*)b,0x408);
    return t ? object(t,0x9c0) : nullptr;
}

// @func 0x0069c2e0
const void* sub_069c2e0(AutoTurretBrain* b)
{
    auto dc=LookupPointerOrDefault(0x5bfca00e,nullptr);
    return dc ? sub_0bc4d50(at<U32>(b,0x294),at<U32>(dc,4),nullptr) : nullptr;
}

// @func 0x0069b0a0
float sub_069b0a0(AutoTurretBrain* b)
{
    if (!sub_0935fa0(casts(b))) {
        b->field_45d=false;
        return 10000;
    }
    Unk_ProbeResult hit={};
    hit.m_t=-1;
    sub_0923d00("",0,"");
    float f=sub_09247e0(casts(b),b->field_370,&hit);
    float distance=(f<0 ? 0 : 1-f)*length(b->field_370.m);
    if (f>=0) {
        auto owner=sub_07dbfd0(sub_069c1d0(b));
        if (owner && Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec,hit.m_hPid)==owner) distance=100;
    }
    b->field_45d=f<0;
    return distance;
}

// @func 0x0069bbf0
void sub_069bbf0(AutoTurretBrain* b)
{
    auto job=casts(b);
    if (sub_0935fa0(job)) sub_0935fc0(job);
    auto loc=slot<Locator>(object(b,0x408),0x728);
    Unk_Vec4 start=loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,0.1f,0));
    auto end=sub_069a870(b);
    sub_0935c70(job,1,1,0,0,nullptr,0);
    b->field_370.m=end.m-start.m;
    sub_0923d00("",0,"");
    Unk_Vec4 dir=end.m-start.m;
    struct { U64 mask,layers; Unk_ProcessHandle ignore; U64 extra; } filter={};
    filter.mask=0x1000fa;
    set(&filter,0x10,object(b,0x388));
    sub_09245a0(job,&start,&dir,&filter);
}


// @func 0x0069c3d0
float sub_069c3d0(AutoTurretBrain* b)
{
    if (b->field_400) return b->field_380;
    auto turret=object(b,0x408);
    auto p=((NdLocatableObject*)turret)->m_boundFrame.GetLocatorWs().m_pos;
    auto target=sub_069a870(b);
    auto smoothed=b->field_420;
    auto t=object(b,0x388);
    bool blocked=!b->field_45d;
    if (t && Unk_TypeRecordIsA(t->field_38,&g_1645530)) {
        if (((at<U8>(t,0x578)&1) && slot<bool>(t,0x7d0,&p)) || !at<U32>(t,0x5a0)) blocked=true;
    } else t=nullptr;
    auto owner=sub_07dc010(object(turret,0x9c0));
    float scale=b->field_458;
    auto dc=LookupPointerOrDefault(0x5bfca00e,nullptr);
    auto skill=sub_0bc4d50(at<U32>(b,0x294),at<U32>(dc,4),nullptr);
    float base=sub_00b8c70(owner,t,at<const void*>(skill,0x38),&p,0);
    if (blocked) return 0;
    auto offset=smoothed.m-target.m;
    auto path=target.m-p.m;
    float alignment=dot(unit(path),unit(offset));
    float weight=clamp((length(offset)*(1-alignment*alignment)-0.1f)/0.9f,0,1);
    float mult=(1-weight)*scale+0.02f*weight;
    return base*clamp(mult,scale<0.02f ? scale : 0.02f,scale>0.02f ? scale : 0.02f)*b->field_380;
}

// INFERRED: stack argument of ProcessWeapon slot 0x6d0. Helpers keep the
// different initial values for the frame and process driven calls.
struct alignas(16) Unk_BrainEvent {
    Unk_Vec4 point,other;
    Unk_ProcessHandle owner,target;
    U32 field_40,field_44;
    float field_48[4];
    U16 flags;
    U8 pad_5a[6];
    Locator frame;
    U64 field_80;
    U8 field_88[8],field_90;
    Unk_BrainEvent(Process* from,bool frameMode)
        : field_40(0),field_44(0),field_48{0,1,0,1},flags(0x422),field_80(0),field_90(0)
    {
        point.m=other.m=_mm_setzero_ps();
        set(this,0x20,from);
        set(this,0x30,nullptr);
        frame.m_pos.m=frameMode ? _mm_setr_ps(0,1,0,1) : _mm_setzero_ps();
        frame.m_rot.m=axis(3);
    }
};
static_assert(offsetof(Unk_BrainEvent,flags)==0x58,"event flag offset");

// @func 0x0069bf40
void sub_069bf40(AutoTurretBrain* b,const Locator& loc)
{
    if (Unk_NetIsNetGame() && sub_03f3780(g_15d5d40)) return;
    auto target=object(b,0x388);
    Unk_BrainEvent event(sub_07dbfd0(sub_069c1d0(b)),true);
    event.point.m=loc.m_pos.m+forward(loc.m_rot.m)*_mm_set1_ps(100);
    set(&event,0x30,target);
    if (auto t=object(b,0x408)) slot<void>(t,0x6d0,0,&event);
}

// @func 0x0069b540
void AutoTurretBrain::Fire()
{
    auto skill=sub_069c2e0(this);
    RECON_ASSERT(skill,"pWeaponSkill && \"Tank could not find weapon skill!\"",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/auto-turret-brain.cpp","Fire",0x1bc);
    auto turret=object(this,0x408);
    auto t=object(this,0x388);
    if (t && !Unk_TypeRecordIsA(t->field_38,&g_1645530)) t=nullptr;
    auto pos=sub_069a870(this);
    float x=sub_0c6f700()*2-1;
    float y=sub_0c6f700()*2-1;
    float z=sub_0c6f700()*2-1;
    auto offset=_mm_setzero_ps();
    if (!field_45e) offset=_mm_setr_ps(x,y,z,y)/_mm_set1_ps(field_380>1 ? field_380 : 1);
    auto spread=field_420.m+offset;
    auto flat=_mm_blend_ps(spread,pos.m,2);
    Unk_BrainEvent event(sub_07dbfd0(object(turret,0x9c0)),false);
    event.point.m=!field_45e && sub_0c6f700()>0.5f ? spread : flat;
    bool same=false;
    if (t) {
        auto id=at<U32>(t,0x30);
        if (id==0xa5a63e9b) {
            auto actor=(NdLocatableObject*)t;
            if (actor->sub_07cdf20()) {
                auto parent=sub_0a6c2d0(actor->sub_07cdf20());
                same=parent==object(turret,0x9c0);
            }
        } else if (id!=0xf2c86c22) event.point=field_420;
        id=at<U32>(t,0x30);
        if (id==0xa5a63e9b || id==0xf2c86c22) {
            float roll=sub_0c6f700();
            float chance=sub_069c3d0(this);
            if (same || chance>roll) {
                set(&event,0x30,t);
                event.flags|=0x140;
            }
        }
    }
    event.field_40=at<U32>(skill,0x10);
    event.field_44=at<U32>(skill,0x1c);
    if (field_45e) {
        event.field_40=1;
        event.flags|=0x40;
    }
    if (t && at<U32>(t,0x30)!=0xa5a63e9b && at<U32>(t,0x30)!=0xf2c86c22 && !field_45e) {
        float roll=sub_0c6f700();
        if (roll>sub_069c3d0(this)) {
            event.field_40=0;
            event.point.m=sub_0c6f700()>0.5f ? spread : flat;
        }
    }
    if (same) event.field_40*=10;
    if (field_400) event.point=field_420;
    if (!Unk_NetIsNetGame() || sub_03f3780(g_15d5d40))
        slot<void>(object(this,0x408),0x6d0,0,&event);
    field_440=field_440>field_454 ? 0 : field_440-field_454;
}

// @func 0x0069abc0
void sub_069abc0(AutoTurretBrain* b)
{
    if (!sub_069b010(b) || !object(b,0x408)) {
        b->field_420=sub_069a870(b);
        b->field_430.m=_mm_setzero_ps();
        return;
    }
    float gap=sub_069b0a0(b);
    auto goal=sub_069a870(b);
    float dt=GetProcessDeltaTime();
    float t=5*dt;
    auto decay=_mm_set1_ps(1/(1+t+0.48f*t*t+0.235f*t*t*t));
    auto delta=b->field_420.m-goal.m;
    auto inc=(b->field_430.m+_mm_set1_ps(5)*delta)*_mm_set1_ps(dt);
    b->field_430.m=(b->field_430.m-_mm_set1_ps(5)*inc)*decay;
    b->field_420.m=goal.m+(delta+inc)*decay;
    if (b->field_45e || b->field_380>50) b->field_420=sub_069a870(b);
    auto turret=touch(b->field_408.m_pRec);
    Unk_Vec4 zero=_mm_setzero_ps();
    slot<void>(turret,0x7a0,&b->field_420,&zero,0);
    float duration=sub_0c6f700()*2.5f+0.5f;
    b->field_440+=GetProcessDeltaTime();
    auto target=object(b,0x388);
    bool pause=target && at<U32>(target,0x30)==0xa5a63e9b &&
               slot<bool>(target,0x6c0) && !Unk_NetIsNetGame();
    if (!pause && gap<1.5f) sub_069b420(b,duration);
    else sub_069b3a0(b);
    if (b->field_45c && b->field_440+GetProcessDeltaTime()>b->field_454) b->Fire();
    sub_069bbf0(b);
}

// @func 0x0069ab90
void AutoTurretBrain::ProcessUpdate()
{
    Process::ProcessUpdate();
    if (!at<U8>(this,0x290)) sub_069abc0(this);
}

static AutoTurretBrain* brain(U32 id)
{
    auto p=sub_0a7a3d0(&g_1769bb0,id);
    return p && Unk_TypeRecordIsA(p->field_38,&g_160f7d0) ? (AutoTurretBrain*)p : nullptr;
}

// @func 0x0069c920
Unk_ScriptValue sub_069c920(int n,Unk_ScriptValue* args,const void*)
{
    U32 id=n>0 ? args[0].m_u32 : StringToStringId(nullptr,true);
    U32 target=n<=1 ? StringToStringId(nullptr,true) : args[1].m_u32;
    if (!id) sub_0776d40(&g_1642b90,"auto-turret-fire-at-target: no turret name specified\n");
    else if (!target) sub_0776d40(&g_1642b90,"auto-turret-fire-at-target: no target name specified\n");
    else if (auto b=brain(id)) {
        if (auto p=sub_07eaa10(target)) {
            sub_069be70(b,p);
            return Unk_SV(1);
        }
        sub_0776d40(&g_1642b90,"auto-turret-fire-at-target: can't find target named '%s'\n","");
    } else sub_0776d40(&g_1642b90,"auto-turret-fire-at-target: can't find turret named '%s'\n","");
    return Unk_SV(0);
}

// @func 0x0069ca40
Unk_ScriptValue sub_069ca40(int n,Unk_ScriptValue* args,const void*)
{
    // Both loads at 0x69ca4e and 0x69ca50 use the first argument, including the frame.
    U32 id=n>0 ? args[0].m_u32 : StringToStringId(nullptr,true);
    auto frame=n>0 ? (BoundFrame*)args[0].m_ptr : nullptr;
    if (!id) sub_0776d40(&g_1642b90,"auto-turret-fire-at-bound-frame: no turret name specified\n");
    else if (!frame) sub_0776d40(&g_1642b90,"auto-turret-fire-at-bound-frame: no bound frame specified\n");
    else if (auto b=brain(id)) {
        sub_069beb0(b,*frame);
        return Unk_SV(1);
    } else sub_0776d40(&g_1642b90,"auto-turret-fire-at-bound-frame: can't find turret named '%s'\n","");
    return Unk_SV(0);
}

// @func 0x0069cb50
Unk_ScriptValue sub_069cb50(int n,Unk_ScriptValue* args,const void*)
{
    U32 id=n>0 ? args[0].m_u32 : StringToStringId(nullptr,true);
    if (!id) sub_0776d40(&g_1642b90,"auto-turret-cease-fire: no turret name specified\n");
    else if (auto b=brain(id)) {
        sub_069bf00(b);
        return Unk_SV(1);
    } else sub_0776d40(&g_1642b90,"auto-turret-cease-fire: can't find turret named '%s'\n","");
    return Unk_SV(0);
}

// @func 0x0069cc10
Unk_ScriptValue sub_069cc10(int n,Unk_ScriptValue* args,const void*)
{
    U32 id=n>0 ? args[0].m_u32 : StringToStringId(nullptr,true);
    float minDist=n>1 ? args[1].m_float : 0;
    float maxDist=n>2 ? args[2].m_float : 100;
    if (!Unk_NetIsNetGame()) return Unk_SV(0);
    if (!id) {
        sub_0776d40(&g_1642b90,"auto-turret-find-best-target: no turret name specified\n");
        return Unk_SV(0);
    }
    auto b=brain(id);
    if (!b) {
        sub_0776d40(&g_1642b90,"auto-turret-find-best-target: can't find turret named '%s'\n","");
        return Unk_SV(0);
    }
    auto pos=sub_069c320(b).m_pos;
    float best=10000;
    Unk_NetPlayerTracker* winner=nullptr;
    for (U32 i=0;i<8;i++) {
        auto tracker=sub_03ec900(g_15d5d40,i);
        if (!tracker) continue;
        auto p=object(tracker,8);
        if (sub_0384e30(tracker) || !p) continue;
        float dist=length(pose(p).m_pos.m-pos.m);
        if (dist>=minDist && dist<=maxDist && dist<best) {
            winner=tracker;
            best=dist;
        }
    }
    return Unk_SV(winner ? touch(at<Unk_ProcessHandleRec*>(winner,8))->field_a8 : 0);
}

// @func 0x0069d040
bool sub_069d040(Process* p,void* context)
{
    if (at<U32>(p,0x30)!=0x134a05c2 || sub_069c1d0((AutoTurretBrain*)p)!=context) return true;
    g_160f7c8=(AutoTurretBrain*)p;
    return false;
}

// @func 0x0069d000
AutoTurretBrain* sub_069d000(Process* p)
{
    g_160f7c8=nullptr;
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_f0,sub_069d040,p);
    return g_160f7c8;
}

// @func 0x0069d090
U32 AutoTurretBrain::vf_80() { return 0; }

// INFERRED: slots 0xf0..0x110 tail-call SsInstance tag readers. The current Process
// prototype has no key or output parameters. Keep typed entry points separate.

// @func 0x0069d0a0
bool sub_069d0a0(AutoTurretBrain* b,U32 key,U32* out) { return sub_07650d0(&b->m_inst,key,out); }

// @func 0x0069d0b0
bool sub_069d0b0(AutoTurretBrain* b,U32 key,const char** out) { return sub_07652b0(&b->m_inst,key,out); }

// @func 0x0069d0c0
bool sub_069d0c0(AutoTurretBrain* b,U32 key,float* out) { return sub_0765430(&b->m_inst,key,out); }

// @func 0x0069d0d0
bool sub_069d0d0(AutoTurretBrain* b,U32 key,I32* out) { return sub_0765640(&b->m_inst,key,out); }

// @func 0x0069d0e0
bool sub_069d0e0(AutoTurretBrain* b,U32 key,bool* out) { return sub_0765820(&b->m_inst,key,out); }

// @func 0x0069d0f0
bool AutoTurretBrain::vf_180(U32 key,Unk_Vec4* out) { return sub_0765af0(&m_inst,key,out); }


// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0069d100 sym=_GLOBAL__sub_I_auto_turret_brain.cpp
struct Unk_Init670 {
    Unk_Init670() {
        static const char name[]="AutoTurretBrain";
        U32 id=StringToStringId(name,true);
        sub_0beb8e0(&g_160f7d0,(void*)name,id,sub_069a2b0,0x10000,StringToStringId("SsProcess",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_160f7d0,g_1520448);
        RECON_REGISTER_NATIVE(g_160f860,"auto-turret-fire-at-target",sub_069c920);
        RECON_REGISTER_NATIVE(g_160f878,"auto-turret-fire-at-bound-frame",sub_069ca40);
        RECON_REGISTER_NATIVE(g_160f890,"auto-turret-cease-fire",sub_069cb50);
        RECON_REGISTER_NATIVE(g_160f8a8,"auto-turret-find-best-target",sub_069cc10);
    }
} s_init670;
}  // namespace
