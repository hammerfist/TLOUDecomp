// TU 59. ProcessExplosion and parent from type record at 0x551a0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156a3d0;
Unk_StateRecord g_156a460;
#include "unk/game-explosion.h"
#include "unk/game-net.h"
#include "unk/ndphys.h"
#include "unk/script.h"
#include <math.h>
#include <string.h>
template<typename T> static T& at59(const void* p,U32 off) {return *(T*)((U8*)p+off);}
struct Target59 {
    Unk_ProcessHandle handle;
    U8 data[64];
};
static Unk_ProcessHandle handle59(Process* p) {return {p?p->m_pHandle:nullptr,p?p->field_8c:0};}
static Process* resolve59(Unk_ProcessHandle h) {return Unk_ProcessFromHandle(h.m_pRec,h.m_id);}
extern void* const g_147a168[];
void sub_0032b70(void*,const void*);
void sub_003c350(Unk_NetAttack*,I32);
void sub_003c7e0(Unk_NetAttack*);
void sub_003c800(Unk_NetAttack*,Unk_ProcessHandleRec*,U32);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
Character* GetPlayer(I32);
U32 sub_0903a50();
I32 sub_04f4bd0(void*,I32,U32,I32);
bool sub_04f4990(void*,I32*,U32);
bool sub_04f49d0(void*,I32,U32,bool);
extern U8 g_15eed78[];
U32 g_156a1c0,g_156a390,g_156a394,g_156a3a0[12];
U8 g_156a1c4[0x20];
alignas(16) U8 g_156a1f0[2][0xd0];
void initRay59(void*) asm("_ZN13Unk_958RayJobC1Ev");
void destroyRay59(void*) asm("_ZN12ICollCastJobD2Ev");
bool sub_0935fa0(Unk_CastJob*);

// @func 0x0004ea50
void sub_004ea50(void*)
{
    destroyRay59(g_156a1f0[1]);
    destroyRay59(g_156a1f0[0]);
}

// @func 0x00051a40
void sub_0051a40()
{
    U32 next=(~g_156a390)&1;
    auto* job=(ICollCastJob*)g_156a1f0[next];
    if (sub_0935fa0((Unk_CastJob*)job)) {
        job->sub_0927f80();
        job->vf_20();
    }
    auto* other=(ICollCastJob*)g_156a1f0[g_156a390];
    if (g_156a394) other->vf_18("",0,"",g_156a394);
    else other->vf_20();
    g_156a394=0;
    g_156a390=next;
}

// @func 0x0004ea80
Unk_Vec4 sub_004ea80(const Unk_Vec4* pos,const Unk_Vec4* direction,const BoundFrame*)
{
    auto d=direction->m;
    return UnkV_NormalizeOr(d,UnkV_Dot3P(d,d),_mm_setzero_ps())*_mm_set1_ps(.1f)+pos->m;
}

// @func 0x0004f2f0
const float* sub_004f2f0(const void* cfg,Process*,const void* prop,bool alternate)
{
    U32 key=at59<U32>(prop,8);
    if (alternate) {
        if (key==0xcde4b742) return at59<const float*>(cfg,0x50);
        if (key==0x977a1f3d) return at59<const float*>(cfg,0x40);
        if (key==0x2d591c30) return at59<const float*>(cfg,0x48);
        return at59<const float*>(cfg,0x58);
    }
    if (key==0xcde4b742) return at59<const float*>(cfg,0x30);
    if (key==0x977a1f3d) return at59<const float*>(cfg,0x20);
    if (key==0x2d591c30) return at59<const float*>(cfg,0x28);
    return at59<const float*>(cfg,0x38);
}

// @func 0x00050410
float sub_0050410(const float* radii,float scale)
{
    float radius=radii[0]*scale;
    for (int i=1;i<5;i++) if (radii[i]>0) {
        float r=radii[i]*scale;
        radius=radius>r?radius:r;
    }
    return radius;
}

// @func 0x00050470
void sub_0050470(Unk_NetAttack* a) { sub_003c7e0(a); }

// @func 0x00054e80
void sub_0054e80(Unk_NetAttack* a) { sub_003c7e0(a); operator delete(a); }

// @func 0x00054ea0
void* sub_0054ea0(const void* source)
{
    auto* dst=(U8*)operator new(0x910);
    sub_0032b70(dst,source);
    at59<void* const*>(dst,0)=g_147a168+2;
    // Member-wise copy: a 4-byte member at +0x87c, then 16 bytes at +0x880.
    memcpy(dst+0x87c,(const U8*)source+0x87c,4);
    memcpy(dst+0x880,(const U8*)source+0x880,16);
    new(dst+0x890) BoundFrame(at59<BoundFrame>(source,0x890));
    memcpy(dst+0x8f0,(const U8*)source+0x8f0,24);
    return dst;
}

// @func 0x00050600
Unk_ProcessHandle sub_0050600(void* args)
{
    Unk_SpawnInfo_14ed1f0 spawn(0x778f40f1);
    spawn.field_28=args;
    at59<Process*>(&spawn,16)=g_1769bb0.field_c0;
    return handle59(sub_0a80bb0(&spawn,nullptr));
}
class ProcessExplosion;
void sub_0054f30(ProcessExplosion*);

class ProcessExplosion : public Process {
public:
    ~ProcessExplosion() override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void Enter() override;
        void Update() override;
    };
    void vf_58() override;
    ProcessExplosion();
    void vf_10(I64,uintptr_t,uintptr_t) override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_78(Unk_Event*) override;
    alignas(16) Unk_ExplosionParams params;
    U32 count;
    alignas(16) Target59 targets[128];
    float phase;
    float scale;
    bool field2a18;
    U32 total;
    float field2a20,height;
    U8 stateData[16];
    bool field2a38,field2a39,field2a3a;
    U32 bodyCount;
    const void* config;
    alignas(16) U8 attack[0x910];
    Target59* current;
    U32 frame;
    alignas(16) U8 scratch[0x400];
    U16 indices[500][2];
};
static_assert(sizeof(ProcessExplosion)==0x3f40,"factory allocation");

// @func 0x0004eb00
void* sub_004eb00(void*,void* mem)
{
    if (!mem) mem=operator new(0x3f40);
    return new(mem) ProcessExplosion;
}

// @func 0x00051af0 sym=_ZN16ProcessExplosionD2Ev


// @func 0x00051b00 sym=_ZN16ProcessExplosionD0Ev
ProcessExplosion::~ProcessExplosion() { sub_0054f30(this); }


// @func 0x0004ed30
Unk_ProcessStateObj* ProcessExplosion::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x000522e0 sym=_ZN16ProcessExplosion6ActiveD2Ev


// @func 0x000522f0 sym=_ZN16ProcessExplosion6ActiveD0Ev
ProcessExplosion::Active::~Active() {}


// @func 0x0004ed60
void ProcessExplosion::vf_58() { sub_0a802a0(this,&g_156a460); }

// @func 0x0004eb30 sym=_ZN16ProcessExplosionC2Ev
ProcessExplosion::ProcessExplosion()
{
    for (auto& t:targets) t.handle={};
    sub_003c350((Unk_NetAttack*)attack,2);
    at59<void* const*>(attack,0)=g_147a168+2;
    memset(attack+0x87c,0,20);
    sub_0a7b8e0((BoundFrame*)(attack+0x890)); // the original calls the second constructor here
    at59<U32>(attack,0x8f0)=1;
    at59<U32>(attack,0x8f4)=0;
    at59<float>(attack,0x8f8)=1;
    at59<I32>(attack,0x8fc)=-1;
    at59<U64>(attack,0x900)=0;
    memset(scratch,0,sizeof(scratch));
    for (auto& pair:indices) pair[0]=0xffff;
}


// @func 0x00051b20
void ProcessExplosion::vf_10(I64 delta,uintptr_t lo,uintptr_t hi)
{
    uintptr_t p=(uintptr_t)current;
    if (p&&p>=lo&&p<hi) current=(Target59*)(p+delta);
    Process::vf_10(delta,lo,hi);
}

// @func 0x00052280
void ProcessExplosion::vf_70() { vf_58(); }

// @func 0x00052290
void ProcessExplosion::vf_78(Unk_Event* event)
{
    if (*(U32*)event==0x36048cf8) {
        if (at59<I16>(event,0x428)>0) {
            field2a20=at59<float>(event,0x28);
            if (field2a20<0) field2a20=1.75f;
        }
    } else if (*(U32*)event==0x68a37889) field2a38=true;
    else Process::vf_78(event);
}
void DetermineHeight(ProcessExplosion*);

// @func 0x00052310
void ProcessExplosion::Active::Enter()
{
    auto* p=(ProcessExplosion*)m_pOwner;
    p->phase=0;
    p->count=0;
    p->field2a18=false;
    p->total=0;
    memset(p->stateData,0,16);
    if (p->field2a38) DetermineHeight(p);
    p->frame=sub_0903a50();
}

// @func 0x00050480
Target59* sub_0050480(ProcessExplosion* s,Process* target)
{
    for (U32 i=0;i<s->count;i++) if (Unk_ProcessFromHandle(s->targets[i].handle)==target) return &s->targets[i];
    if (s->count<=127) {
        auto* item=&s->targets[s->count];
        s->count++;
        item->handle=handle59(target);
        memset(item->data,0,0x33);
        return item;
    }
    sub_0c84610(6);
    sub_0c84a70("Overflow - too many objects damaged in explosion\n");
    return nullptr;
}


// @func 0x000551a0
void sub_00551a0()
{
    g_156a1c0=0;
    memset(g_156a1c4,0,5);
    memset(g_156a1c4+6,0,3);
    memset(g_156a1c4+10,0,5);
    memset(g_156a1c4+16,0,10);
    g_156a1c4[27]=0;
    for (auto& job:g_156a1f0) initRay59(job);
    __cxa_atexit(sub_004ea50,nullptr,g_1520448);
    U32 ids[]={0xc41df4de,0x879756d8,0x3411880a,0xf23d57ff,0xc7ccd918,0xf336091c,
               0xc6c787fb,0x1ec37151,0xce0d66d3,0xbed82340,0x56b68bd7,0x63470530};
    memcpy(g_156a3a0,ids,sizeof(ids));
    const char* name="ProcessExplosion";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_156a3d0,(void*)name,id,sub_004eb00,0x4340,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156a3d0,g_1520448);
    sub_001b9a0(&g_156a460,name,"Active",ProcessExplosion::Active::StateFactory,StringToStringId("Active",true),6);
}

static_assert(__builtin_offsetof(ProcessExplosion,params)==0xd0,"spawn params");
static_assert(__builtin_offsetof(ProcessExplosion,current)==0x3360,"current target");

// @func 0x00051790
float sub_0051790(const void* cfg,bool alternate,float scale)
{
    float radius=scale*at59<float>(cfg,0x12c);
    U32 base=alternate?0x40:0x20;
    for (U32 i=0;i<4;i++) {
        const auto* table=at59<const float*>(cfg,base+i*8);
        radius=__builtin_fmaxf(radius,sub_0050410(table,scale));
    }
    return radius;
}
void CalculateDamageToApply(ProcessExplosion*,Target59*);

// @func 0x0004edd0
void sub_004edd0(ProcessExplosion* s,Unk_NetAttack* a,Target59* target,bool calculate)
{
    auto* p=resolve59(target->handle);
    if (calculate) {
        CalculateDamageToApply(s,target);
        a->m_damage=at59<U32>(target,0x34);
        at59<U8>(target,0x42)=1;
    }
    auto& args=s->params;
    a->m_attackerRec=args.field_108.m_pRec;
    a->m_attackerId=args.field_108.m_id;
    at59<U32>(a,0x87c)=args.field_00;
    a->m_sourceWeaponId=args.field_04;
    at59<BoundFrame>(a,0x890)=args.field_10;
    at59<U32>(a,0x8f0)=args.field_e0;
    at59<U32>(a,0x86c)=at59<U32>(s->config,0x124);
    at59<U64>(a,0x900)=at59<U64>(s->config,0x128);
    at59<U32>(a,0x8f8)=at59<U32>(s->config,0x12c);
    at59<U32>(a,0x8f4)=at59<U32>(target,0x20);
    at59<U32>(a,0x8fc)=at59<U32>(target,0x38);
    a->field_878=(a->field_878&~1)|args.field_128_5;
    at59<U32>(a,0x850)=args.field_08;
    auto h=handle59(p);
    if (!args.field_128_2) sub_003c800(a,h.m_pRec,h.m_id);
    else {
        Unk_BoxedValue out,values[4]={};
        values[0].m_type=9;
        sub_0becb40((void**)&values[0].m_value,a);
        sub_0a71ca0(&out,nullptr,0,0xeab9d7d9,h.m_pRec,h.m_id,values,values+1,values+2,values+3);
    }
}

// @func 0x0004ed70
void sub_004ed70(ProcessExplosion* s)
{
    if (at59<U32>(s->attack,0xb4))
        sub_004edd0(s,(Unk_NetAttack*)s->attack,s->current,at59<U32>(s->current,0x3c)>1||s->field2a39);
    s->current=nullptr;
    at59<U64>(s->attack,0xb0)=0;
}


// @func 0x00054f30
void sub_0054f30(ProcessExplosion* s)
{
    auto* player=GetPlayer(0);
    Process* owner=resolve59(s->params.field_108);
    if (player&&player==owner) {
        auto* cfg=LookupPointer(s->params.field_00);
        if (s->total>=3) {
            U8* tracker=at59<U8*>(player,0x1080)+0x128;
            U64 mask=s->params.field_e0==2?0x800000000000ULL:0;
            ((void(*)(void*,U32,U32,U64,U32))(*(void***)tracker)[22])(tracker,0x5c4f0270,1,mask,0);
        }
        I32 threshold=at59<I32>(cfg,0x138);
        if (!at59<U8>(cfg,0x130)&&threshold>0&&s->total>=U32(threshold))
            sub_04f4bd0(g_15eed78,1,0xa962baae,0);
        if (s->total) {
            auto* service=at59<void*>(&g_1524a70,0x90);
            ((void(*)(void*,U32))(*(void***)service)[2])(service,0x54b4d6f4);
            if (!at59<U8>(cfg,0x130)) {
                U32 stat=at59<U32>(cfg,0x134);
                sub_04f4bd0(g_15eed78,s->total,stat,0);
                sub_04f4bd0(g_15eed78,s->total,0xd0e4f1de,0);
                if (sub_0a7f240(player)==0xd69dcc37&&stat==0x0b8bd6d6)
                    sub_04f4bd0(g_15eed78,s->total,0x7c49a608,0);
                I32 high=0;
                if (sub_04f4990(g_15eed78,&high,0xd587bf23)&&s->total>U32(high))
                    sub_04f49d0(g_15eed78,s->total,0xd587bf23,false);
                if (s->params.field_128_0) sub_04f4bd0(g_15eed78,s->total,0x656df9cc,0);
            }
        }
    }
    sub_003c7e0((Unk_NetAttack*)s->attack);
}

#include "unk/assert.h"
#include <stdio.h>
extern U8 g_156feb0[],g_15f5110[];
bool sub_03acf50(Process*);
float sub_0c6f700();
void sub_0a6dec0(RigidBodyHandle*,const RigidBody*);
static const char file59[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/process-explosion.cpp";

struct Damage59 { float amount; I32 value; U32 kind; };
static float lengthSq59(__m128 v)
{
    auto sq=v*v;
    return sq[0]+sq[1]+sq[2];
}

// @func 0x0004f370
void ComputeDamage(Damage59* out,Process* p,const void* cfg,const float* radii,
                          const void* props,float distance,float scale)
{
    float damage=at59<float>(props,4);
    I32 base=at59<I32>(radii,0x20);
    if (g_15dee08[0x32]&&at59<I32>(radii,0x24)>=0) base=at59<I32>(radii,0x24);
    auto* ch=(Character*)sub_07be670(p);
    bool inner=!ch||((bool(*)(Character*,const void*))(*(void***)ch)[0x8a8/8])(ch,cfg);
    if (inner&&scale*radii[0]>distance) {
        RECON_ASSERT(radii[4]==0,"pDcDamage->m_stunRadius == 0.0f",file59,"ComputeDamage",1358);
        *out={damage,base,4};
    } else if (radii[1]>0&&scale*radii[1]>=distance) {
        RECON_ASSERT(radii[4]==0,"pDcDamage->m_stunRadius == 0.0f",file59,"ComputeDamage",1365);
        *out={damage*radii[5],base<0?-1:I32(base*radii[5]),3};
    } else if (radii[2]>0&&scale*radii[2]>=distance) {
        RECON_ASSERT(radii[4]==0,"pDcDamage->m_stunRadius == 0.0f",file59,"ComputeDamage",1372);
        *out={damage*radii[6],base<0?-1:I32(base*radii[6]),2};
    } else {
        U32 kind=radii[4]>0&&scale*radii[4]>=distance?5:radii[3]>0&&scale*radii[3]>=distance?1:0;
        *out={0,-1,kind};
    }
    if (ch) {
        if (auto* component=at59<void*>(ch,0x3e8)) {
            I32 limit=((I32(*)(void*))(*(void***)component)[32])(component);
            if (limit>=0&&out->amount>limit) out->amount=float(limit);
        }
    }
}


// @func 0x0004f610
void sub_004f610(ProcessExplosion* s,Target59* target,const Unk_Vec4& point,RigidBody* body,U32 amount)
{
    auto& count=at59<U32>(s->attack,0xb4);
    if (s->current!=target) sub_004ed70(s);
    else if (count==24) {
        sub_004edd0(s,(Unk_NetAttack*)s->attack,target,false);
        at59<U64>(s->attack,0xb0)=0;
    }
    s->current=target;
    auto origin=s->params.field_10.GetLocatorWs().m_pos.m;
    auto dir=point.m-origin;
    float sq=lengthSq59(dir);
    U8* hit=s->attack+0xc0;
    U32 i=0;
    for (;i<count;i++,hit+=0x50)
        if (at59<RigidBodyHandle>(hit,0x30).ToBody()==body) break;
    bool add=i==count;
    if (add) {
        sub_0a6dec0(&at59<RigidBodyHandle>(hit,0x30),body);
        at59<void*>(hit,0x40)=at59<void*>(body,0x40);
        at59<U32>(hit,0x48)=amount;
        ++count;
    } else if (!(sq<lengthSq59(origin-at59<Unk_Vec4>(hit,0).m))) return;
    if (add&&sq<=1.e-30f) dir=_mm_setr_ps(0,1,0,0);
    else dir*=_mm_set1_ps(1/sqrtf(sq));
    at59<Unk_Vec4>(hit,0)=point;
    at59<Unk_Vec4>(hit,16)=dir;
    at59<Unk_Vec4>(hit,32)=_mm_setzero_ps()-dir;
}

// @func 0x0004f030
void sub_004f030(ProcessExplosion* s,Target59* t,const Unk_Vec4& pos,RigidBody* body)
{
    auto* p=(NdGameObject*)resolve59(t->handle);
    U32 props[4];
    p->vf_470((U64)props);
    auto* radii=sub_004f2f0(s->config,p,props,s->params.field_128_3);
    auto d=pos.m-s->params.field_10.GetLocatorWs().m_pos.m;
    Damage59 value;
    ComputeDamage(&value,p,s->config,radii,props,sqrtf(lengthSq59(d)),s->scale);
    if (value.amount>at59<float>(t,0x24)||value.kind>at59<U32>(t,0x20)) {
        at59<float>(t,0x24)=value.amount;
        at59<U32>(t,0x20)=value.kind;
        at59<Unk_Vec4>(t,16)=pos;
        at59<I32>(t,0x38)=value.value;
    }
    ++at59<U16>(t,0x28);
    if (!body) {
        at59<U8>(t,0x41)=1;
        return;
    }
    auto* rigid=sub_0a6c270(body);
    bool special=rigid&&sub_0947730((Unk_RigidBodyData*)rigid);
    if (!special&&(at59<U8>(at59<void*>(body,0x40),0x15c)|1)==5) return;
    if (g_15f5110[0x251]&&s->bodyCount&&special) return;
    sub_004f610(s,t,pos,body,U32(value.amount));
    if (special) ++s->bodyCount;
}

// @func 0x0004f8e0
void CalculateDamageToApply(ProcessExplosion* s,Target59* t)
{
    RECON_ASSERT(t,"pDamageObject",file59,"CalculateDamageToApply",1447);
    auto* p=resolve59(t->handle);
    U16 hits=at59<U16>(t,0x28),misses=at59<U16>(t,0x2a);
    U8 count=U8(hits+misses);
    bool inner=at59<U32>(t,0x20)==4;
    float pct=1;
    if (count) pct=inner?__builtin_fminf(1,2.f*hits/count):float(hits)/count;
    float threshold=.0001f;
    if (p) {
        U32 type=at59<U32>(p,0x30);
        if (type==0xf2c86c22) threshold=sub_03acf50(p)?.6f:.25f;
        else if (type==0xa5a63e9b) threshold=.25f;
        if (threshold>pct&& (type==0xf2c86c22||type==0xa5a63e9b)) return;
    }
    float amount=threshold>pct?0:at59<float>(t,0x24)*(inner?1:pct);
    if (g_156a1c4[0]) {
        resolve59(t->handle);
        char text[256];
        sprintf(text,"dmg = %.2f (%d hits, %d misses = %.2f pct)",amount,hits,misses,pct);
        for (int i=0;i<3;i++) sub_0c6f700();
        s->params.field_10.GetLocatorWs();
    }
    at59<U32>(t,0x34)=U32(__builtin_floorf(amount));
    p=resolve59(t->handle);
    if (!p) return;
    U32 type=at59<U32>(p,0x30);
    if (type==0xa5a63e9b) {
        if (auto* tracker=sub_03f42e0(g_15d5d40,p)) at59<U32>(t,0x2c)=tracker->vf_00();
    } else if (type==0xf2c86c22) at59<U32>(t,0x2c)=at59<U32>(p,0x1024);
    else if (Unk_TypeRecordIsA(p->field_38,g_156feb0)) at59<U32>(t,0x30)=at59<U32>(p,0xa8);
}

#include "unk/sfx-process.h"

// @func 0x00050690
void sub_0050690(BoundFrame* frame,U32 id,Process* target)
{
    if (!id) return;
    RigidBody* body=at59<RigidBodyHandle>(frame,8).ToBody();
    bool relative=body&&!target;
    if (relative) target=sub_0a6c2d0(body);
    Unk_Vec4 pos=frame->GetLocatorWs().m_pos;
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto* spawn=(Unk_SfxSpawnInfo*)storage;
    if (!target) {
        sub_0703250(spawn,id,pos,32);
        sub_0a80bb0(spawn,nullptr);
        return;
    }
    if (relative) {
        auto loc=at59<BoundFrame>(target,0xd0).GetLocatorWs();
        pos=UnkQ_InvRotate(loc.m_rot.m,pos.m-loc.m_pos.m);
    }
    sub_0702e10(spawn,id,handle59(target),32,0,3);
    auto h=handle59(sub_0a80bb0(spawn,nullptr));
    Unk_BoxedValue out,args[4]={};
    args[0].m_type=10;
    sub_0becb40((void**)&args[0].m_value,&pos);
    sub_0a71ca0(&out,nullptr,0,relative?0xa75e1fee:0xf4e74c83,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}

// @func 0x000508d0
Process* sub_00508d0(const Unk_ExplosionParams* p,const BoundFrame* b,bool flag)
{
    auto* cfg=LookupPointer(p->field_00);
    if (!cfg) {
        sub_0c84610(6);
        sub_0c84a70("SpawnExplosion - can't find explosion settings %s\n","");
        return nullptr;
    }
    Unk_ProcessHandle h=flag?Unk_ProcessHandle{}:sub_0050600((void*)p);
    BoundFrame f=p->field_128_6?p->field_70:p->field_10;
    auto hit=resolve59(p->field_e8);
    auto owner=resolve59(p->field_108);
    if (h.m_pRec&&h.m_id) resolve59(h);
    sub_0050cb0(cfg,p->field_04,&f,b,hit,owner,nullptr,p->field_128_3,p->field_128_4,p->field_08);
    return resolve59(h);
}

#include "unk/render.h"
#include "unk/ndlib-fx.h"
#include "unk/region.h"
extern Unk_ProcessHandle g_162cde0;
extern U8 g_15195e4;
struct Unk_SsManager;
class SsProcess;
class SsInstance;
extern Unk_SsManager g_1642b90;
extern Unk_156a480_target* g_156a480;
bool sub_04acfe0(U32);
void sub_07362f0(float,float);
void sub_01d0bb0(U32,const Unk_Vec4*,Process*,I32,float);
void* sub_0aa82a0(U32);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
SsProcess* sub_07762f0(Unk_SsManager*,U32,void*,void*,bool,U32,void*);
bool sub_0766220(SsInstance*,U32,I32);
bool sub_0766d20(SsInstance*,U32,const BoundFrame*);
bool sub_0765e70(SsInstance*,U32,U32);
NdGameObject* sub_04ab0c0(I32);
void sub_074fdc0(I32,const struct Unk_074fdc0Params*,float);


// @func 0x00050cb0
void sub_0050cb0(const void* cfg,U32 weapon,const BoundFrame* a,const BoundFrame* b,
                        Process* hit,Process* owner,Process*,U32 alternate,U32 character,U32 value)
{
    if (!cfg) {
        sub_0c84610(6);
        sub_0c84a70("SpawnExplosionEffects - no explosion settings\n");
        return;
    }
    auto id=[&](U32 off){return at59<U32>(cfg,off);};
    auto scalar=[&](U32 off){return at59<float>(cfg,off);};
    auto* frame=const_cast<BoundFrame*>(a);
    if (!alternate) sub_0050690(frame,id(0xdc),hit);
    sub_0050690(frame,id(alternate?0xe4:0xe0),hit);
    if (auto* listener=resolve59(g_162cde0)) {
        const Unk_ParamEntry* tag;
        auto pos=at59<Unk_Vec4>(listener,0xd0);
        if (!sub_07ff760(g_1647396,&tag,1,&pos,0xcde4b742,0x366907cc,.1f)&&at59<U8>(cfg,0xf4)) {
            auto delta=pos.m-frame->GetLocatorWs().m_pos.m;
            if (lengthSq59(delta)<scalar(0xf0)*scalar(0xf0)&&!sub_04acfe0(0))
                sub_07362f0(2.f,5.f);
        }
    }
    auto pos=frame->GetLocatorWs().m_pos;
    sub_01d0bb0(id(0),&pos,owner,0,1.f);
    if (id(0x94)) {
        pos=frame->GetLocatorWs().m_pos;
        Unk_Vec4 forward=_mm_setzero_ps()-at59<Unk_Vec4>(sub_0aa82a0(0),0x220).m;
        Unk_Vec4 up=_mm_setr_ps(0,1,0,0);
        auto rot=sub_0c6e230(forward,up,true);
        auto ref=((Unk_ListenMode*)g_178c858)->sub_0a9d6a0(pos,rot,&at59<U32>(cfg,0x94));
        for (int off=0x98;off<=0xa0;off+=8)
            if (id(off)) sub_08ce1a0(g_16970f0,&ref,id(off),scalar(off+4));
    }
    I32 kind;
    auto select=[&](U32 off) {
        if (alternate) {kind=4;return id(off+16);}
        if (character&&id(off+12)) {kind=3;return id(off+12);}
        auto q=frame->GetLocatorWs().m_rot.m;
        float y=UnkQ_Rotate(q,_mm_setr_ps(0,1,0,0))[1];
        if (id(off+4)&&fabsf(y)<=.4f) {kind=1;return id(off+4);}
        if (id(off+8)&&y<-.8f) {kind=2;return id(off+8);}
        kind=0;
        return id(off);
    };
    U32 effect=select(0x80);
    U32 script=select(0xa8);
    auto h=handle59(owner);
    if (effect) {
        auto ref=sub_08cffe0(g_16970f0,a,effect,nullptr,0,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/process-explosion.cpp",1946);
        sub_08ce1a0(g_16970f0,&ref,0xf7572478,alternate?1.f:0.f);
        auto* def=sub_06be9d0(weapon);
        if (def&&at59<U32>(def,16)==0x18a76844) {
            I32 level=g_151dbf8.sub_038d710(0x886b7437,h,0,nullptr);
            sub_08ce1a0(g_16970f0,&ref,0xa5fe6e5e,level<=0?1.f:level==1?1.5f:2.f);
        }
    }
    if (script) {
        if (auto* p=sub_07762f0(&g_1642b90,script,nullptr,nullptr,true,0,nullptr)) {
            auto* inst=(SsInstance*)((U8*)p+0xc8);
            sub_0766220(inst,0xad104d29,kind);
            sub_0766d20(inst,0xffc617ff,a);
            sub_0766d20(inst,0xed0d42ac,b);
            sub_0766220(inst,0xdd9491cf,g_151dbf8.sub_038d710(0x4e366c76,h,0,nullptr));
            sub_0766220(inst,0x94fe0bb9,value);
            sub_0765e70(inst,0xa3ef0793,owner?at59<U32>(owner,0xa8):0);
            auto dst=handle59((Process*)p);
            Unk_BoxedValue out,args[4]={};
            sub_0a71ca0(&out,nullptr,0,0x83366cf2,dst.m_pRec,dst.m_id,args,args+1,args+2,args+3);
        }
    }
    if (!at59<U8>(cfg,0x121)) {
        U64 key=at59<U64>(g_156a480,0x28);
        pos=frame->GetLocatorWs().m_pos;
        float rgb[4]={scalar(0xc4),scalar(0xc8),scalar(0xcc),1};
        I32 ticks=I32(scalar(0xbc)*300),zero=0;
        sub_0a69530(key,(Unk_Vec4f*)&pos,(Unk_Vec4f*)rgb,id(0xd8),&ticks,&zero,scalar(0xc0),scalar(0xd0),scalar(0xd4));
    }
    pos=frame->GetLocatorWs().m_pos;
    I32 ticks=I32(scalar(0xbc)*300)*15;
    sub_0acaed0(&g_180ca80,scalar(0xc0),.5f,(Unk_Vec4f*)&pos,&ticks);
    for (int i=0;i<2&&g_15195e4;i++) {
        if (!sub_04ab0c0(i)) continue;
        pos=frame->GetLocatorWs().m_pos;
        auto other=at59<BoundFrame>(sub_04ab0c0(i),0xd0).GetLocatorWs().m_pos;
        sub_074fdc0(i,at59<Unk_074fdc0Params*>(cfg,0x140),sqrtf(lengthSq59(pos.m-other.m)));
    }
}

#include "unk/assert.h"
Process* sub_049c630(int);
bool sub_04f6120(void*,U32);

// @func 0x00051b50
I32 ProcessExplosion::vf_60(Unk_ProcessSpawnInfo* spawn)
{
    auto* p=at59<Unk_ExplosionParams*>(spawn,0x28);
    if (!p) {
        sub_0c84610(6);
        sub_0c84a70("Explosion Missing Parameters");
        vf_50();
    }
    params=*p;
    field2a20=1.75f;
    field2a38=field2a39=false;
    bodyCount=0;
    scale=1;
    if (auto* owner=resolve59(p->field_108)) {
        if (auto* def=sub_06be9d0(p->field_04)) {
            U32 type=at59<U32>(def,16);
            auto h=handle59(owner);
            if (type==0xb2a7bceb||type==0x105e4415) {
                bool first=type==0xb2a7bceb;
                int level=g_151dbf8.sub_038d710(first?0x4e366c76:0x886b7437,h,0,nullptr);
                U32 id=g_15dee08[0x32]?(first?0xde531ac2:0xb58cdd92):(first?0x54fb873e:0x2843b954);
                auto* table=LookupPointer(id);
                if (table&&level<at59<I32>(table,0)) scale*=at59<float*>(table,8)[level];
            } else scale=g_151dbf8.sub_038d490(0xc761b894,h,1,nullptr);
        }
    }
    auto* cfg=LookupPointer(params.field_00);
    height=sub_0051790(cfg,params.field_128_3,scale);
    memset(scratch,0,sizeof scratch);
    current=nullptr;
    ChangeParentProcess(g_1769bb0.field_110);
    if (at59<U32>(cfg,0x64)&&at59<U32>(cfg,0x68)) {
        alignas(16) U8 data[0x190]={};
        auto& frame=*new(data) BoundFrame(Unk_Vec4(_mm_setzero_ps()),Unk_Binding());
        frame=params.field_10;
        new(data+0x90) BoundFrame;
        new(data+0x100) BoundFrame;
        at59<Unk_ProcessHandle>(data,0x70)=params.field_108;
        data[0x80]=params.field_128_0;
        data[0x81]=1;
        data[0x86]=params.field_128_5;
        at59<float>(data,0xf4)=at59<I32>(g_156a480,g_15dee08[0x32]?0x250:0xa0)/300.f;
        at59<U32>(data,0x160)=at59<U32>(cfg,0x64);
        at59<U32>(data,0x164)=params.field_04;
        auto loc=frame.GetLocatorWs();
        auto valid=[](__m128 v,int mask) {
            __m128 inf=_mm_set1_ps(__builtin_inff());
            return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,inf),inf))&mask);
        };
        RECON_ASSERT(valid(loc.m_pos.m,7)&&valid(loc.m_rot.m,15),"IsFinite(transform)",file59,"Init",191);
        Unk_SpawnInfo_14ed1f0 info(0x5db3d1a5);
        at59<Process*>(&info,16)=g_1769bb0.field_f8;
        at59<void*>(&info,32)=data;
        at59<void*>(&info,40)=data;
        float step=6.28318548f/at59<U32>(cfg,0x68);
        float phase0=sub_0c6f700();
        for (U32 j=0;j<at59<U32>(cfg,0x68);++j) {
            auto rot=sub_0cd1360(0,(j+phase0)*step,0,0);
            at59<Unk_Vec4>(data,0x60)=UnkQ_Rotate(rot.m,at59<Unk_Vec4>(cfg,0x6c).m);
            sub_0a80bb0(&info,nullptr);
        }
    }
    auto* player=sub_049c630(0);
    if (resolve59(params.field_108)==player&&player) {
        if (params.field_04==0x18a76844) sub_04f6120(g_15eed78,0x23037bd1);
        else if (params.field_04==0xb2a7bceb) sub_04f6120(g_15eed78,0x431bb9d8);
    }
    field2a3a=p->field_d0.m[1]>.9f&&at59<U8>(cfg,0x149);
    return Process::vf_60(spawn);
}
#include "unk/msg.h"
Unk_Vec4 sub_09379b0(Unk_CastJob*,I32,I32);
void sphere59(void*) asm("_ZN16Unk_958SphereJobC1Ev");

// @func 0x00054a10
void DetermineHeight(ProcessExplosion* s)
{
    auto* cfg=LookupPointer(s->params.field_00);
    float h=s->height=sub_0051790(cfg,s->params.field_128_3,s->scale);
    alignas(16) U8 storage[0xd0];
    sphere59(storage);
    auto* job=(Unk_CastJob*)storage;
    auto bytes=sub_0936f90(job,1,16,0x82);
    RECON_ASSERT(bytes,"bytes != 0u",file59,"DetermineHeight",339);
    {
        ScopedTempAllocator temp("",0,"");
        void* mem=sub_0c810b0(bytes,16);
        RECON_ASSERT(mem,"pMemory && \"Out of scoped temp memory for ProcessExplosion:DetermineHeight\"",file59,"DetermineHeight",343);
        sub_0936fc0(job,1,16,0x82,1,mem,bytes);
        Unk_Vec4 start=s->params.field_10.GetLocatorWs().m_pos.m+_mm_setr_ps(0,.05f,0,.05f);
        Unk_Vec4 end=start.m+_mm_setr_ps(0,h,0,h);
        Unk_ProcessHandle ignore={};
        sub_0937240(job,0,&start,&end);
        sub_09372b0(job,0,.05f);
        sub_09372e0(job,2,0x4000200,&ignore);
        sub_09370e0(job,"",0,"",1);
        ((ICollCastJob*)job)->sub_0927f80();
        for (U32 i=0;i<sub_09377f0(job,0);++i) {
            Unk_Vec4 v[3];
            if (!sub_0937810(job,0,i)||!sub_0937d70(job,0,i,v)) continue;
            auto a=v[1].m-v[0].m,b=v[2].m-v[0].m;
            auto perm=[](__m128 x){return _mm_shuffle_ps(x,x,9);};
            auto normal=perm(a*perm(b)-b*perm(a));
            float sq=lengthSq59(normal);
            if (g_156a1c4[3]) sub_0937a60(job,0,i);
            if (sq>1.e-30f&&fabsf(normal[1])/sqrtf(sq)>.707f) {
                h=sub_09379b0(job,0,i).m[0];
                break;
            }
        }
        sub_0937230(job);
        s->field2a20=s->field2a20<h?s->field2a20:h;
        s->height=h-.1f;
        if (g_156a1c4[3]) {
            // The text is formatted and then dropped: the debug print that consumed it is compiled out.
            // The original also builds start+(0,height,0,height) on the stack for it, unused.
            char text[32];   // INFERRED: size (stack slot at rbp-0x1c0)
            sprintf(text,"Height: %1.2f\n",s->field2a20);
            sprintf(text,"Ceiling: %1.2f\n",s->height);
        }
    }
    destroyRay59(storage);
}


// @func 0x0004fcb0
void ApplyDamageToObject(ProcessExplosion* s,Target59* target)
{
    auto* p=(NdGameObject*)resolve59(target->handle);
    if (!p) {at59<U8>(target,0x42)=1;return;}
    auto& args=s->params;
    if (g_15dee08[0x32]) {
        auto* src=args.field_08?sub_03f1850(g_15d5d40,args.field_08):
            sub_03f42e0(g_15d5d40,resolve59(args.field_108));
        auto* dst=sub_03f4800(g_15d5d40,p);
        auto team=[](void* t){return ((U32(*)(void*))(*(void***)t)[6])(t);};
        if (src&&dst&&src!=dst&&team(src)==team(dst)) return;
    }
    CalculateDamageToApply(s,target);
    auto point=at59<Unk_Vec4>(target,16);
    U32 amount=at59<U32>(target,0x34);
    __m128 inf=_mm_set1_ps(__builtin_inff());
    RECON_ASSERT(!(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(point.m,inf),inf))&7),"IsFinite(position)",file59,"ApplyDamageToObject",1573);
    alignas(16) U8 attack[0x910];
    auto* a=(Unk_NetAttack*)attack;
    sub_003c350(a,2);
    at59<void* const*>(attack,0)=g_147a168+2;
    memset(attack+0x87c,0,20);
    sub_0a7b8e0((BoundFrame*)(attack+0x890)); // the original calls the second constructor here
    a->m_attackerRec=args.field_108.m_pRec;
    a->m_attackerId=args.field_108.m_id;
    at59<U32>(a,0x87c)=args.field_00;
    a->m_sourceWeaponId=args.field_04;
    at59<BoundFrame>(a,0x890)=args.field_10;
    at59<U32>(a,0x8f0)=args.field_e0;
    at59<U32>(a,0x86c)=at59<U32>(s->config,0x124);
    at59<U64>(a,0x900)=at59<U64>(s->config,0x128);
    at59<U32>(a,0x8f8)=at59<U32>(s->config,0x12c);
    at59<U32>(a,0x8f4)=at59<U32>(target,0x20);
    at59<U32>(a,0x8fc)=at59<U32>(target,0x38);
    a->field_878=(a->field_878&~1)|args.field_128_5;
    at59<U32>(a,0x850)=args.field_08;
    a->m_damage=amount;
    at59<U32>(a,0xb4)=1;
    at59<Unk_Vec4>(a,0xc0)=point;
    U32 props[4];
    p->vf_470((U64)props);
    at59<float>(a,0x8f8)=sub_0050410(sub_004f2f0(s->config,p,props,args.field_128_3),s->scale);
    resolve59(target->handle);
    auto changed=[&](){return Unk_TypeRecordIsA(p->field_38,&g_1645530)&&((Character*)p)->vf_6c0();};
    bool before=changed();
    auto h=handle59(p);
    if (!args.field_128_2) {
        if (amount||at59<U32>(a,0x8f4)||!sub_07be670(p)) sub_003c800(a,h.m_pRec,h.m_id);
    } else {
        Unk_BoxedValue out,values[4]={};
        values[0].m_type=9;
        sub_0becb40((void**)&values[0].m_value,a);
        sub_0a71ca0(&out,nullptr,0,0xeab9d7d9,h.m_pRec,h.m_id,values,values+1,values+2,values+3);
    }
    if (before!=changed()) {
        auto hOwner=at59<Unk_ProcessHandle>(a,8);
        auto* owner=resolve59(hOwner);
        if (owner&&at59<U32>(owner,0x30)==0xa5a63e9b&&
            g_1645f10.sub_07ce550(at59<U8>(resolve59(hOwner),0x178),at59<U8>(p,0x178))) ++s->total;
    }
    at59<U8>(target,0x42)=1;
    sub_003c7e0(a);
}

struct Unk_GoBodyIter {
    NdGameObject* m_pObj;
    U32 m_body,m_sub,m_elem;
};
void* sub_07ea040(Unk_GoBodyIter*,NdGameObject*);
void* sub_07ea140(Unk_GoBodyIter*);
bool sub_0929740(const Unk_HkRigidBody*,const Unk_Vec4*,Unk_950Contact*,float);
void sub_0a7f5a0(Process*);
bool sub_0c743f0(const Unk_Vec4&,const Unk_Vec4&);
extern U8 g_15f5110[];
void sub_08e4320();
void sub_08e43c0();
bool sub_0a053b0(void*,void*,U32);
void* sub_07e05f0(Process*);
void* sub_07dea90(Process*);
I32 sub_0907c10(const RigidBody*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void SendNetEventSpawnExplosion(struct Unk_BlastAttack*,const void*,U32,const void*);

// @func 0x00052370
void ProcessExplosion::Active::Update()
{
    auto* s=(ProcessExplosion*)m_pOwner;
    auto& args=s->params;
    bool network=g_15dee08[0x32];
    s->config=LookupPointer(args.field_00);
    if (g_15dee08[0x32]) s->phase=1;
    auto* skip=resolve59(args.field_f8);
    auto* second=resolve59(args.field_118);
    U32 bank=g_156a390,previous=1&~bank;
    auto* job=(Unk_CastJob*)g_156a1f0[bank];
    U32 base=g_156a394,n=0;
    auto& offsets=at59<U32[2]>(s->stateData,0);
    auto& totals=at59<U32[2]>(s->stateData,8);
    if (!s->field2a18&&base<250) {
        if (!sub_0935fa0(job))
            ((ICollCastJob*)job)->Open(250,1,0,3,nullptr,0);
        float radius=sub_0051790(s->config,args.field_128_3,s->scale)*s->phase;
        Unk_Vec4 sphere=args.field_10.GetLocatorWs().m_pos;
        sphere.m[3]=radius;
        NdGameObject* objects[1024];
        int size=sub_07d9200(&sphere,objects,1024);
        for (int i=0;i<size;i++) {
            auto* p=objects[i];
            if (!p||p==skip) continue;
            if (args.field_128_1&&!Unk_TypeRecordIsA(p->field_38,g_156feb0)) continue;
            U32 id=at59<U32>(p,0x30);
            if (id==0xc3792632||id==0xe35da4e7||id==0x1e0a6a8d) continue;
            auto* type=(Unk_TypeRecord*)p->field_38;
            if (g_15f5110[0x251]&&s->bodyCount&&
                (sub_0bebb00(type,0x775bef07)||sub_0bebb00(type,0x8b7d6f1a))) continue;
            auto* t=sub_0050480(s,p);
            if (!t) {
                sub_0c84610(6);
                sub_0c84a70("Too many objects in explosion\n");
                break;
            }
            resolve59(t->handle);
        }
        sub_08e4320();
        sub_08e43c0();
        s->field2a18=true;
        float lift=s->field2a38?s->field2a20:0.f;
        U32 capacity=250-base;
        for (U32 i=0;i<s->count;i++) {
            auto* t=&s->targets[i];
            auto& age=at59<U32>(t,0x3c);
            if (age) {++age;continue;}
            auto* p=(NdGameObject*)resolve59(t->handle);
            if (!p) continue;
            auto pos=args.field_10.GetLocatorWs().m_pos;
            U32 props[4];
            p->vf_470((U64)props);
            at59<U8>(t,0x40)=at59<U8>(props,0);
            float nearDist=sub_004f2f0(s->config,p,props,args.field_128_3)[7];
            auto ray=[&](Unk_Vec4 start,Unk_Vec4 end,U16 body) {
                auto& pair=s->indices[250*bank+n];
                pair[0]=i;
                pair[1]=body;
                U32 j=base+n++;
                ++g_156a394;
                sub_0935fd0(job,j,&start,&end);
                auto ignored=handle59(second?second:skip);
                sub_0936310(job,j,0x10101a,0x4000200,&ignored);
            };
            auto raise=[&](float h){return pos.m+_mm_setr_ps(0,h,0,0);};
            if (!at59<U8>(t,0x40)) {
                age=1;
                float r=at59<float>(s->config,0x12c);
                Unk_GoBodyIter iter={};
                for (auto* body=(RigidBody*)sub_07ea040(&iter,p);body;body=(RigidBody*)sub_07ea140(&iter)) {
                    auto* entity=at59<Unk_HkRigidBody*>(body,0x40);
                    if (!entity) continue;
                    auto* data=sub_0a6c270(body);
                    bool special=data&&sub_0947730((Unk_RigidBodyData*)data);
                    if (g_15f5110[0x251]&&s->bodyCount&&!special) continue;
                    U16 idx=at59<U16>(body,0x54);
                    auto& bits=at59<U64>(s->scratch,8*(idx/64));
                    U64 bit=U64(1)<<(idx%64);
                    if (bits&bit) continue;
                    if (at59<U32>(body,0x50)>s->frame) {bits|=bit;continue;}
                    auto center=at59<Unk_Vec4>(body,0);
                    if (!sub_0c743f0(sphere,center)) {age=0;continue;}
                    int probes=special&&s->field2a38?6:1;
                    if (n+probes>capacity) {s->field2a18=false;age=0;break;}
                    bits|=bit;
                    for (int k=0;k<probes;k++) {
                        Unk_Vec4 from=raise(lift*(.1f+.18f*k));
                        Unk_Vec4 end=center;
                        float dist;
                        if (!special&&(at59<U8>(entity,0x15c)|1)==5) {
                            if (data) {
                                auto* anim=(U8*)sub_07dea90(p);
                                int j=sub_0907c10(data);
                                if (j>=0) end=*sub_09f6a80((Unk_AnimDataSub28*)(anim+0x28),U32(j));
                            }
                            dist=sqrtf(lengthSq59(end.m-from.m));
                        } else {
                            Unk_950Contact c;
                            if (!sub_0929740(entity,&from,&c,r)) continue;
                            end=c.point;
                            dist=r+c.normal[3];
                        }
                        if (dist<=nearDist) {
                            if (dist<=.001f) end=center;
                            sub_004f030(s,t,end,body);
                            break;
                        }
                        if (s->field2a38&&end.m[1]-pos.m[1]>s->height) continue;
                        ray(from,end,idx);
                    }
                }
            } else if (!Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
                age=1;
                auto* anim=(U8*)sub_07dea90(p)+0x28;
                U32 joints=at59<U16>(at59<void*>(anim,0),12);
                if (joints>capacity-n) {
                    if (joints<=250) {age=0;s->field2a18=false;continue;}
                    sub_0c84610(6);
                    sub_0c84a70("Explosion joint count %u exceeds capacity\n",joints);
                }
                for (U32 j=0;j<joints&&n<capacity;j++) {
                    auto end=*sub_09f6a80((Unk_AnimDataSub28*)anim,j);
                    if (sqrtf(lengthSq59(end.m-pos.m))<=nearDist) sub_004f030(s,t,end,nullptr);
                    else ray(raise(lift*j/joints),end,0);
                }
            } else {
                auto* attach=sub_07e05f0(p);
                if (!attach) {
                    sub_0c84610(6);
                    sub_0c84a70("Missing attach system\n");
                    continue;
                }
                if (capacity-n<12) {s->field2a18=false;continue;}
                age=1;
                Unk_AttachIndex idx(255);
                sub_0a053b0(attach,&idx,g_156a3a0[0]);
                auto first=GetLocator(attach,idx).m_pos;
                sub_0a053b0(attach,&idx,g_156a3a0[11]);
                auto last=GetLocator(attach,idx).m_pos;
                float top=__builtin_fabsf(first.m[1]-last.m[1]);
                if (s->field2a38&&lift<top) top=lift;
                auto delta=pos.m-at59<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
                delta[1]=0;
                bool clamp=s->field2a3a&&pos.m[1]-at59<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m[1]<=1.6f;
                float sq=lengthSq59(delta);
                auto dir=sq>1.e-30f?delta/_mm_set1_ps(sqrtf(sq)):_mm_setr_ps(0,0,1,0);
                auto side=_mm_setr_ps(dir[2]*.5f,0,-dir[0]*.5f,0);
                for (int j=0;j<12&&n<capacity;j++) {
                    if (!sub_0a053b0(attach,&idx,g_156a3a0[j])) continue;
                    auto end=GetLocator(attach,idx).m_pos;
                    if (sqrtf(lengthSq59(end.m-pos.m))<nearDist) sub_004f030(s,t,end,nullptr);
                    else {
                        if (clamp&&end.m[1]<pos.m[1]) end.m[1]=pos.m[1];
                        float f=j/12.f;
                        Unk_Vec4 start=raise(top*(1.f-f))+side*_mm_set1_ps((2*sub_0c6f700()-1)*f);
                        ray(start,end,0);
                    }
                }
            }
        }
        offsets[bank]=base;
        totals[bank]=n;
    }
    s->field2a39=s->phase>=1&&s->field2a18&&!n;

    job=(Unk_CastJob*)g_156a1f0[previous];
    if (sub_0935fa0(job)) {
        ((ICollCastJob*)job)->sub_0927f80();
        __m128 rot=_mm_setr_ps(0,0,0,1),shift=_mm_setzero_ps();
        auto vec=[](const void* p,U32 off){return at59<Unk_Vec4>(p,off).m;};
        if (auto* parent=at59<RigidBodyHandle>(&args.field_10,8).ToBody()) {
            auto now=args.field_10.GetLocatorWs();
            auto old=vec(parent,0x20)+UnkQ_Rotate(vec(parent,0x30),vec(&args.field_10,0x40));
            auto oldRot=UnkQ_Mul(vec(parent,0x30),vec(&args.field_10,0x50));
            rot=UnkQ_Mul(now.m_rot.m,UnkQ_Conj(oldRot));
            shift=now.m_pos.m-UnkQ_Rotate(rot,old);
        }
        auto moved=[&](Unk_Vec4 v){return Unk_Vec4(shift+UnkQ_Rotate(rot,v.m));};
        for (U32 j=0;j<totals[previous];j++) {
            U32 probe=offsets[previous]+j;
            auto start=sub_09366b0(job,probe);
            auto end=sub_09366d0(job,probe);
            auto result=sub_0936bc0(job,probe,0);
            auto* obstacle=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)result.m_rec,result.m_pid);
            auto& pair=s->indices[250*previous+j];
            RECON_ASSERT(pair[0]<128,"rayCast.m_targetIndex < kMaxDamagedEntities",file59,"Update",968);
            auto* t=s->targets+pair[0];
            auto* p=(NdGameObject*)resolve59(t->handle);
            if (!p) continue;
            auto& blocked=at59<U16>(t,0x2a);
            if (at59<U8>(t,0x40)) {
                if (!sub_0936800(job,probe,0)) {
                    sub_004f030(s,t,moved(end),nullptr);
                    continue;
                }
                auto hit=sub_0936a50(job,probe,0);
                if (s->field2a38&&hit.m[1]-start.m[1]>s->height) {++blocked;continue;}
                U32 props[4];
                p->vf_470((U64)props);
                float r=sub_0050410(sub_004f2f0(s->config,p,props,args.field_128_3),s->scale);
                if (lengthSq59(hit.m-start.m)<=r*r&&p==obstacle) sub_004f030(s,t,moved(hit),nullptr);
                else ++blocked;
            } else {
                RigidBodyHandle handle;
                sub_0a6df60(&handle,pair[1]);
                auto* body=handle.ToBody();
                if (!body||at59<U32>(body,0x50)>s->frame) continue;
                auto convert=[&](Unk_Vec4 point) {
                    auto local=UnkQ_InvRotate(vec(body,0x30),point.m-vec(body,0x20));
                    return Unk_Vec4(vec(body,0)+UnkQ_Rotate(vec(body,16),local));
                };
                if (!sub_0936800(job,probe,0)||
                    (obstacle&&at59<U8>(s->config,0x60)&&at59<U32>(obstacle,0x30)==0xc3792632)||
                    at59<void*>(&result,0x18)==at59<void*>(body,0x40))
                    sub_004f030(s,t,convert(end),body);
                else if (p==obstacle) {
                    sub_004f030(s,t,convert(sub_0936a50(job,probe,0)),nullptr);
                    if (g_156a1c4[2]) sub_0936a50(job,probe,0);
                } else {
                    ++blocked;
                    if (g_156a1c4[2]) sub_0936a50(job,probe,0);
                }
            }
        }
    }
    sub_004ed70(s);
    for (U32 j=0;j<s->count;j++) {
        auto* t=&s->targets[j];
        if (at59<U8>(t,0x40)) {
            if (at59<U8>(t,0x41)) {
                ApplyDamageToObject(s,t);
                at59<U8>(t,0x41)=0;
            }
        } else if (!at59<U8>(t,0x42)&&(at59<float>(t,0x24)>0||at59<I32>(t,0x20)>0)&&
                   (at59<U32>(t,0x3c)>1||s->field2a39)) ApplyDamageToObject(s,t);
    }
    if (s->field2a39) {
        if (network) {
            alignas(16) U8 info[0x910];
            auto* a=(Unk_NetAttack*)info;
            sub_003c350(a,2);
            at59<void* const*>(info,0)=g_147a168+2;
            memset(info+0x87c,0,20);
            sub_0a7b8e0((BoundFrame*)(info+0x890)); // the original calls the second constructor here
            at59<U32>(info,0x8f0)=1;
            at59<U32>(info,0x8f4)=0;
            at59<float>(info,0x8f8)=1;
            at59<I32>(info,0x8fc)=-1;
            at59<U64>(info,0x900)=0;
            a->m_attackerRec=args.field_108.m_pRec;
            a->m_attackerId=args.field_108.m_id;
            at59<U32>(a,0x87c)=args.field_00;
            a->m_sourceWeaponId=args.field_04;
            at59<BoundFrame>(a,0x890)=args.field_10;
            if (a->m_sourceWeaponId!=0x8be7587)
                SendNetEventSpawnExplosion((Unk_BlastAttack*)info,&args,s->count,s->targets);
            sub_003c7e0(a);
        }
        sub_0a7f5a0(s);
    } else {
        float next=s->phase+GetProcessDeltaTime()/at59<float>(s->config,8);
        s->phase=next>0?(next<1?next:1):0;
        s->field2a18=false;
    }
}
