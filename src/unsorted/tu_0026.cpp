// TU 26, object response handlers. Class names inferred from vtables.
// Event fields from the two paths at 0x32fc0. Owner lead.
#include "unk/ailib.h"
#include "unk/assert.h"
#include "unk/game-net.h"
#include "unk/ndphys.h"
#include "unk/msg.h"
#include "unk/bound-frame.h"
extern U8 g_15761d0[];
bool sub_0bebb00(const Unk_TypeRecord*,U32);
extern float g_151850c;
void sub_0929c00(Unk_HkRigidBody*,Unk_ImpulseRequest*,const Unk_Vec4*);
template<class T> static T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class R,class... A> static R slot(void* p,int index,A... args)
{
    return at<R(*)(void*,A...)>(*(void**)p,index)(p,args...);
}
class Unk_Tu817Obj {
public:
    Unk_Tu817Obj();
    virtual ~Unk_Tu817Obj();
};
struct Unk_32f40Info { bool enabled; float value; U32 id; };
class Unk_1474d20 : public Unk_Tu817Obj {
public:
    Unk_1474d20();
    ~Unk_1474d20() override;
    virtual int Init(Process*,Unk_ProcessSpawnInfo*);
    virtual void vf_18();
    virtual void OnEvent(Process*,Unk_Event*);
    virtual void Remove(Process*);
    virtual void Describe(Process*,Unk_32f40Info*);
    virtual U32 vf_38();
    virtual void Apply(Process*,Unk_NetAttack*,const Unk_ImpulseRequest*);
    bool registered;
};
class Unk_1474d78 : public Unk_1474d20 {
public:
    Unk_1474d78();
    ~Unk_1474d78() override;
    int Init(Process*,Unk_ProcessSpawnInfo*) override;
    void OnEvent(Process*,Unk_Event*) override;
    float factor,alternate,scale;
};
class Unk_1474dd0 : public Unk_1474d20 {
public:
    Unk_1474dd0();
    ~Unk_1474dd0() override;
    void Describe(Process*,Unk_32f40Info*) override;
    void Apply(Process*,Unk_NetAttack*,const Unk_ImpulseRequest*) override;
};
static_assert(sizeof(Unk_1474d78)==24 && sizeof(Unk_1474dd0)==16,"TU61 allocations");
static Unk_PotentialTargets* targets()
{
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",23);
    return g_161f5c0;
}

// @func 0x00032dc0 sym=_ZN11Unk_1474d20C2Ev
Unk_1474d20::Unk_1474d20() : registered(false) {}

// @func 0x00032df0 sym=_ZN11Unk_1474d20D2Ev


// @func 0x00032e00 sym=_ZN11Unk_1474d20D0Ev
Unk_1474d20::~Unk_1474d20() {}

// @func 0x00032e20
int Unk_1474d20::Init(Process* p,Unk_ProcessSpawnInfo* info)
{
    registered=false;
    bool fallback=false;
    if (info->vf_08(0x6008befa,&fallback)) {
        targets()->sub_06e0a90(p);
        registered=true;
    }
    return 0;
}

// @func 0x00032eb0
void Unk_1474d20::vf_18() {}

// @func 0x00032ec0
void Unk_1474d20::Remove(Process* p)
{
    if (registered) {
        targets()->sub_06e0c20(p);
        registered=false;
    }
}

// @func 0x00032f40
void Unk_1474d20::Describe(Process*,Unk_32f40Info* out)
{
    out->enabled=false;
    out->value=100;
    out->id=0x62dab966;
}

// @func 0x00032f60
U32 Unk_1474d20::vf_38() { return 0x62dab966; }

// @func 0x00032f70
void Unk_1474d20::OnEvent(Process* p,Unk_Event* event)
{
    if (event->m_message==0x539335e) Apply(p,sub_003dd90(event),nullptr);
}

// @func 0x00032fc0
void Unk_1474d20::Apply(Process*,Unk_NetAttack* a,const Unk_ImpulseRequest* base)
{
    if (!a || at<float>(a,0x86c)<=0) return;
    Unk_ImpulseRequest req;
    if (base) req=*base;
    else {
        req.field_40.m=req.field_50.m=req.field_60.m=_mm_setzero_ps();
        req.field_70=req.pad_74=0;
        req.field_78=nullptr;
    }
    req.field_70|=0x20;
    auto length=[](__m128 v){ return UnkV_SafeSqrt(UnkV_Dot3(v,v)); };
    if (a->m_kind==2) {
        for (U32 i=0;i<at<U32>(a,0xb4);i++) {
            auto hit=(U8*)a+0xc0+0x50*i;
            if (!at<Unk_HkRigidBody*>(hit,0x40)) continue;
            auto origin=at<BoundFrame>(a,0x890).GetLocatorWs().m_pos;
            auto point=at<Unk_Vec4>(hit,0);
            float distance=_mm_cvtss_f32(length(point.m-origin.m));
            float inner=at<float>(a,0x900),outer=at<float>(a,0x904);
            float remaining=__builtin_fmaxf(0,outer-distance);
            float magnitude=at<float>(a,0x86c);
            if (distance>inner) magnitude=magnitude*remaining/(outer-inner);
            req.m_point=point;
            req.field_10=at<Unk_Vec4>(hit,16);
            req.field_20.m=req.field_30.m=_mm_set1_ps(magnitude);
            req.field_40.m=_mm_set1_ps(remaining);
            req.field_50.m=_mm_set1_ps(.5f);
            Unk_Vec4 scale=_mm_set1_ps(at<float>(a,0x870));
            sub_0929c00(at<Unk_HkRigidBody*>(hit,0x40),&req,&scale);
        }
        return;
    }
    struct Group { Unk_HkRigidBody* body; Unk_Vec4 direction,low,high; U32 count; };
    Group grouped[24];
    U32 used=0;
    for (U32 i=0,n=at<U32>(a,0xb4);i<n;i++) {
        auto hit=(U8*)a+0xc0+0x50*i;
        auto body=at<Unk_HkRigidBody*>(hit,0x40);
        if (!body) continue;
        U32 j=0;
        while (j<used && grouped[j].body!=body) ++j;
        auto& g=grouped[j];
        auto pos=at<Unk_Vec4>(hit,0);
        if (j==used) {
            ++used;
            g.body=body;
            g.direction=at<Unk_Vec4>(hit,16);
            g.low=g.high=pos;
            g.count=1;
        } else {
            // Original max uses the newly computed minimum, not the previous maximum.
            g.low.m=_mm_min_ps(g.low.m,pos.m);
            g.high.m=_mm_max_ps(g.low.m,pos.m);
            ++g.count;
        }
    }
    for (U32 j=0;j<used;j++) {
        auto& g=grouped[j];
        auto body=sub_0a6c400(g.body);
        if (body && at<void*>(body,0x48)) {
            auto data=at<void*>(body,0x48);
            auto proc=Unk_ProcessFromHandle(a->m_attackerRec,a->m_attackerId);
            bool player=false;
            if (proc) {
                proc=a->m_attackerRec->m_pProcess;
                if (g_177157b || g_177157c) CheckProcessAccessConflict(proc);
                if (g_177157d) RecordProcessAccess(proc,"",0,"");
                __builtin_ia32_lfence();
                proc->field_46=1;
                __builtin_ia32_sfence();
                player=Unk_TypeRecordIsA(proc->field_38,g_15e19e0);
            }
            auto& bits=at<U16>(data,0x3a);
            bits=(bits&0xf9ff)|(player?0x600:0);
        }
        auto delta=g.high.m-g.low.m;
        req.m_point.m=g.low.m+delta*_mm_set1_ps(.5f);
        req.field_10=g.direction;
        req.field_20.m=req.field_30.m=_mm_set1_ps(g.count*at<float>(a,0x86c));
        req.field_40.m=_mm_set1_ps(at<float>(a,0x874))+length(delta)*_mm_set1_ps(.25f);
        req.field_50.m=_mm_set1_ps(.1f);
        req.field_70|=(g.count/3>15?15:g.count/3)<<28;
        Unk_Vec4 scale=_mm_set1_ps(at<float>(a,0x870));
        sub_0929c00(g.body,&req,&scale);
    }
}

// @func 0x00033590 sym=_ZN11Unk_1474d78C2Ev
Unk_1474d78::Unk_1474d78() : factor(0),alternate(0),scale(1) {}

// @func 0x000335d0
int Unk_1474d78::Init(Process* p,Unk_ProcessSpawnInfo* info)
{
    factor=alternate=0;
    scale=1;
    Unk_1474d20::Init(p,info);
    float zero=0,one=1;
    factor=slot<float>(info,0x18,0xe124b9eu,&zero);
    alternate=slot<float>(info,0x18,0xbee83650u,&factor);
    scale=slot<float>(info,0x18,0x27b69bbdu,&one);
    return 0;
}

// @func 0x000336e0
void Unk_1474d78::OnEvent(Process* p,Unk_Event* event)
{
    if (event->m_message!=0x539335e) return;
    auto a=sub_003dd90(event);
    // Q14: one multiply per branch, as the image loads the factor in each arm
    if (a->m_kind==2) at<float>(a,0x86c)*=alternate;
    else at<float>(a,0x86c)*=factor;
    at<float>(a,0x870)=scale;
    Unk_1474d20::OnEvent(p,event);
}

// @func 0x00033770 sym=_ZN11Unk_1474dd0C2Ev
Unk_1474dd0::Unk_1474dd0() {}

// @func 0x000337a0
void Unk_1474dd0::Describe(Process* p,Unk_32f40Info* out)
{
    if (sub_0bebb00((Unk_TypeRecord*)p->field_38,0x32f2d823) &&
        (!slot<bool>(p,0x6c0) || sub_0a7f180(p,0x8934fe7e) || sub_0a7f180(p,0x9aa003f4))) {
        out->enabled=true;
        out->value=float(slot<int>(at<void*>(p,0x3e8),0x100));
        out->id=0xcde4b742;
    } else Unk_1474d20::Describe(p,out);
}

// @func 0x00033830
void Unk_1474dd0::Apply(Process* p,Unk_NetAttack* a,const Unk_ImpulseRequest* req)
{
    ScopedTempAllocator temp("",0,"");
    auto copy=slot<Unk_NetAttack*>(a,0x10);
    if (!g_15761d0[0xf1]) at<float>(copy,0x86c)=0;
    else if (a->m_kind==2) at<float>(copy,0x86c)*=g_151850c;
    Unk_1474d20::Apply(p,copy,req);
}

// @func 0x000338c0 sym=_ZN11Unk_1474d78D2Ev


// @func 0x000338d0 sym=_ZN11Unk_1474d78D0Ev
Unk_1474d78::~Unk_1474d78() {}

// @func 0x000338f0 sym=_ZN11Unk_1474dd0D2Ev


// @func 0x00033900 sym=_ZN11Unk_1474dd0D0Ev
Unk_1474dd0::~Unk_1474dd0() {}
