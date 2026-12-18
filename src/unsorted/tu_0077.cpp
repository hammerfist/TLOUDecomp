// TU 77. Hint state transitions. Spawn defaults and keys taken from
// 0x704f0. Field and event meanings are inferred from the four states.
#include "unk/game-object.h"
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/gamelib-tasks.h"
#include "unk/gamelib-script.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include "unk/render.h"
#include "unk/level.h"
#include <stdio.h>
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156c338;
U32 g_156c32c;
Unk_ScriptNativeRecord g_156c448;
extern U32 g_1567860;
extern U8 g_156feb0[];
void sub_0a75080(I32*,float);
bool sub_0a750e0(const I32*);
Character* GetPlayer(I32);
bool sub_04a4e70(Character*);
bool sub_04a4f90(Character*);
I32 sub_0649970();
bool sub_07e29d0(NdGameObject*,U32);

NdLocatableObject* sub_07cd6c0(Process*);
Process* sub_00d2690(Unk_NpcManager*,U32);
struct Unk_NdMessageManager;
bool sub_0841b80(Unk_NdMessageManager*,Unk_ProcessHandle,U32,U32,U32);
void sub_0841e00(Unk_NdMessageManager*,Unk_ProcessHandle);
namespace {
template<class T> T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class R,class... A> R call77(void* p,int n,A... args) {
    return ((R(*)(void*,A...))(*(void***)p)[n/8])(p,args...);
}
Unk_ProcessHandle handle(Process* p) {
    Unk_ProcessHandle h={};
    if(p) {h.m_pRec=p->m_pHandle; h.m_id=p->field_8c;}
    return h;
}
void send77(Unk_ProcessHandle to,U32 id,Process* sender=nullptr)
{
    auto from=handle(sender);
    Unk_BoxedValue ret,args[4]={};
    sub_0a71ca0(&ret,from.m_pRec,from.m_id,id,to.m_pRec,to.m_id,args,args+1,args+2,args+3);
}
Unk_NdMessageManager* manager77(int i) {return at<Unk_NdMessageManager*>(&g_1524a70,0x80+8*i);}
void clear77(Process* p) {
    for(int i=0;i<2;i++) sub_0841e00(manager77(i),handle(p));
}
Process* target77(U32 id) {return sub_0a7a3d0(&g_1769bb0,id);}
void value77(Unk_Event* ev,U32 v,U32 type=3) {
    at<U32>(ev,0x18)=v;
    at<U32>(ev,0x24)=type;
}
void setTime77(I32* t,float duration) {
    if(duration!=0) sub_0a75080(t,duration);
    else *t=0;
}
}
class Hint : public Process {
public:
    ~Hint() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_78(Unk_Event*) override;
    void vf_158() override;
    class Initial : public Unk_ProcessStateObj {
    public:
        ~Initial() override;
        void OnEvent(Unk_Event*) override;
        void Enter() override;
        void Exit() override;
        void Update() override;
    };
    virtual void toInitial();
    class WaitInitial : public Unk_ProcessStateObj {
    public:
        ~WaitInitial() override;
        void OnEvent(Unk_Event*) override;
        void Enter() override;

        void Update() override;
    };
    virtual void toWaitInitial();
    class On : public Unk_ProcessStateObj {
    public:
        ~On() override;
        void OnEvent(Unk_Event*) override;
        void Enter() override;
        I32 stamp=0;
        void Update() override;
    };
    virtual void toOn();
    class Off : public Unk_ProcessStateObj {
    public:
        ~Off() override;
        void OnEvent(Unk_Event*) override;
        void Enter() override;

        void Update() override;
    };
    virtual void toOff();
    virtual void check();
    EntitySpawner* source;
    U32 padD0,taskStart,taskEnd,enterRegion,exitRegion,npc,argA,argB;
    U32 spawnerId,objectId,highlight[3],cue,message,actor;
    float delay,duration,lifetime,repeat,interval;
    U32 limit;
    bool requireRegion,fallback;
    U8 pad12a[2];
    I32 timer=0;
    U32 plays;
    bool notified,acknowledged,enabled,visible;
    U32 mode;
    float distance;
    U32 focus,dependency,listener;
    bool stop,showing,marker,forced;
    float radius;
    bool useFocus,excludeState;
    U8 pad156[2];
    U32 field158,markerId;
    I32 expiration=0;
    U8 pad164[0x1c];
};
static_assert(sizeof(Hint)==0x180,"Hint factory");

// @func 0x000702b0
void* sub_00702b0(void*,void* mem)
{
    return new(mem?mem:operator new(0x180)) Hint;
}

// @func 0x000704c0 sym=_ZN4HintD2Ev


// @func 0x000704d0 sym=_ZN4HintD0Ev
Hint::~Hint() {}
Unk_StateRecord g_156c3c8;

// @func 0x00070300
Unk_ProcessStateObj* sub_0070300(const Unk_StateRecord* rec,void*)
{
    auto state=new Hint::Initial;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00070330
void Hint::toInitial() {sub_0a802a0(this,&g_156c3c8);}

// @func 0x00071720 sym=_ZN4Hint7InitialD2Ev


// @func 0x00071730 sym=_ZN4Hint7InitialD0Ev
Hint::Initial::~Initial() {}
Unk_StateRecord g_156c3e8;

// @func 0x00070340
Unk_ProcessStateObj* sub_0070340(const Unk_StateRecord* rec,void*)
{
    auto state=new Hint::WaitInitial;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00070370
void Hint::toWaitInitial() {sub_0a802a0(this,&g_156c3e8);}

// @func 0x000719d0 sym=_ZN4Hint11WaitInitialD2Ev


// @func 0x000719e0 sym=_ZN4Hint11WaitInitialD0Ev
Hint::WaitInitial::~WaitInitial() {}
Unk_StateRecord g_156c408;

// @func 0x00070380
Unk_ProcessStateObj* sub_0070380(const Unk_StateRecord* rec,void*)
{
    auto state=new Hint::On;
    state->m_pRecord=rec;
    return state;
}

// @func 0x000703c0
void Hint::toOn() {sub_0a802a0(this,&g_156c408);}

// @func 0x00071b80 sym=_ZN4Hint2OnD2Ev


// @func 0x00071b90 sym=_ZN4Hint2OnD0Ev
Hint::On::~On() {}
Unk_StateRecord g_156c428;

// @func 0x000703d0
Unk_ProcessStateObj* sub_00703d0(const Unk_StateRecord* rec,void*)
{
    auto state=new Hint::Off;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00070400
void Hint::toOff() {sub_0a802a0(this,&g_156c428);}

// @func 0x000723f0 sym=_ZN4Hint3OffD2Ev


// @func 0x00072400 sym=_ZN4Hint3OffD0Ev
Hint::Off::~Off() {}

// @func 0x00070120
void sub_0070120(U32 id,Process* p,const I32* frames)
{
    U32 data[]={id,0x251e7b48,U32(*frames),at<U32>(p,0xa8),1800,0};
    Unk_SpawnInfo_14ed1f0 info(0x9711bc65,g_1769bb0.field_c0);
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    loc.m_rot=Unk_Vec4(_mm_setr_ps(0,0,0,1));
    info.field_20=&loc;
    at<void*>(&info,0x28)=data;
    send77(handle(sub_0a80bb0(&info,nullptr)),0x93f72b34);
}

// @func 0x00070410
Unk_ScriptValue sub_0070410(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto h=(Hint*)it.sub_0812670(g_1520710,g_1520714);
    int index=it.sub_08119f0(0,g_1520714);
    auto obj=it.sub_0812670(g_1520710,g_1520714);
    if(h && index<=2 && obj) h->highlight[index]=at<U32>(obj,0xa8);
    return {};
}

// @func 0x00072550
void sub_0072550()
{
    g_156c32c=0;
    U32 id=StringToStringId("Hint",true);
    sub_0beb8e0(&g_156c338,(void*)"Hint",id,sub_00702b0,0x10000,StringToStringId("Process",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156c338,g_1520448);
    sub_001b9a0(&g_156c3c8,"Hint","Initial",sub_0070300,StringToStringId("Initial",true),6);
    sub_001b9a0(&g_156c3e8,"Hint","WaitInitial",sub_0070340,StringToStringId("WaitInitial",true),6);
    sub_001b9a0(&g_156c408,"Hint","On",sub_0070380,StringToStringId("On",true),3);
    sub_001b9a0(&g_156c428,"Hint","Off",sub_00703d0,StringToStringId("Off",true),3);
    Unk_ScriptNativeFn fn=sub_0070410;
    sub_0bc3b70(&g_156c448,&fn,StringToStringId("hint-set-contextual-highlight-object",true));
}

// @func 0x000704f0
I32 Hint::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=Process::vf_60(info);
    if(result>0) return result;
    sub_0a7f3f0(this,((Unk_SpawnInfo_14ed1f0*)info)->sub_0a6ed30());
    source=at<EntitySpawner*>(info,0x58);
    if(!source) {
        auto data=at<I32*>(info,0x28);
        if(!data) return 0xcf60006;
        taskStart=taskEnd=enterRegion=exitRegion=npc=argA=0;
        argB=data[0];
        message=0xc0fb07f5;
        spawnerId=0;
        objectId=data[3];
        highlight[0]=highlight[1]=highlight[2]=cue=0;
        actor=0xcde4b742;
        dependency=0;
        forced=false;
        limit=~0u;
        requireRegion=useFocus=excludeState=false;
        delay=0;
        duration=data[2]/300.f;
        repeat=interval=0;
        mode=focus=0;
        distance=radius=-1;
        lifetime=data[4]/300.f;
        fallback=false;
        listener=field158=0;
        markerId=data[5];
        enabled=true;
    } else {
        auto db=[this](U32 key) {return sub_079ea80(at<Unk_EntityDbTable*>(source,0x68),key);};
        auto id=[&](U32 key,U32 def=0) {auto v=db(key);return v?sub_079eba0(v,&def):def;};
        auto num=[&](U32 key,I32 def=0) {auto v=db(key);return v?sub_079eb40(v,&def):def;};
        auto real=[&](U32 key,float def=0) {auto v=db(key);return v?sub_079ebe0(v,&def):def;};
        auto text=[&](U32 key) {auto v=db(key);const char* def="";return v?sub_079ebd0(v,&def):def;};
        auto task=[](const char* a,const char* b) {
            char buf[256];
            sprintf(buf,"%s-%s",a,b);
            return StringToStringId(buf,true);
        };
        bool start=id(0xafbe7005)!=0;
        auto name=text(0xafbe7005);
        auto suffix=text(0x3782d32a);
        taskStart=start?task(name,suffix):0;
        name=text(0xf92828ae);
        taskEnd=task(name,text(0x255e4380));
        enterRegion=id(0x50006b06);
        exitRegion=id(0x83f155d3);
        npc=id(0x66e2ade0);
        argA=id(0xc64e7e79);
        argB=id(0x2cf218ba);
        spawnerId=id(0x3a45c6e1);
        objectId=id(0x3b1b0b2d);
        for(auto& obj:highlight) obj=id(0xee4a07f);
        cue=id(g_1567860);
        actor=id(0xca1c701a,0xcde4b742);
        enabled=num(0x2988bd1e,1)>0;
        dependency=id(0xdc045a7c);
        limit=num(0x58edb68e,-1);
        requireRegion=num(0xd335cbd)>0;
        useFocus=num(0x8c3ff918)>0;
        excludeState=num(0xd35a066f)>0;
        forced=num(0xa41c93c)>0;
        delay=real(0x1fceeb9e);
        duration=real(0x42ea63cb);
        lifetime=0;
        repeat=real(0x4d476446);
        interval=real(0x8de67c1);
        mode=id(0xa0849f73);
        distance=real(0x6cf4fccd,-1);
        focus=id(0xf385556);
        radius=real(0x7093af83,-1);
        fallback=num(0xa044fd86)>0;
        listener=id(0x82f7d6a2);
        message=id(0x624a7b75,0xc0fb07f5);
        field158=id(0x6e0e10c1);
        markerId=id(0xa2bc7fc7);
        sub_0a802f0(this,StringToStringId(at<const char*>(source,0x20),true));
    }
    plays=0;
    notified=acknowledged=visible=stop=showing=marker=false;
    ChangeParentProcess(g_1769bb0.field_a8);
    return 0;
}

// @func 0x00071170
void Hint::vf_70() {toInitial();}

// @func 0x00072310
bool sub_0072310(Hint* h)
{
    if(!GetPlayer(0)) return true;
    bool special=sub_0a7f180(GetPlayer(0),0xd69dcc37) || sub_0a7f180(GetPlayer(0),0x5ec9a3e7) ||
                 sub_0a7f180(GetPlayer(0),0xc82cc954) || sub_0a7f180(GetPlayer(0),0x6a3a8c4c);
    if(!special) return true;
    if(h->excludeState) return false;
    if(!h->objectId && !h->spawnerId) return true;
    return h->useFocus && h->focus;
}

// @func 0x000718c0
void sub_00718c0(Hint* h)
{
    // Q14: resolve the listener before reserving four invalid argument slots and a reply.
    auto receiver = handle(target77(h->listener));
    Unk_BoxedValue param0, param1, param2, param3, ret;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&ret, nullptr, 0, 0x6caa9903, receiver.m_pRec, receiver.m_id,
                &param0, &param1, &param2, &param3);
    h->plays=0;
    setTime77(&h->expiration,h->lifetime);
    if(h->delay==0) h->toOn();
    else h->toWaitInitial();
}

// @func 0x00071180
void Hint::vf_78(Unk_Event* ev)
{
    switch(at<U32>(ev,0)) {
    case 0x7d6abd3c: toOff();break;
    case 0x93f72b34: sub_00718c0(this);break;
    case 0x947ae1a6: {
        U32 i=at<I16>(ev,0x428)>0?sub_0becfa0((BoxedValue*)((U8*)ev+0x28),0):~0u;
        value77(ev,i<=2?highlight[i]:0);
        break;
    }
    case 0x348e8105: value77(ev,argB);break;
    case 0xe39a4540: value77(ev,sub_0072310(this) && visible,1);break;
    case 0x688a7ac7: value77(ev,focus);break;
    case 0xd8b09e0c: clear77(this);toInitial();break;
    case 0x42c86b3f: if(sub_0649970()==3) value77(ev,0x95bfc57d);break;
    case 0x12946e7: at<float>(ev,0x18)=distance;at<U32>(ev,0x24)=6;break;
    case 0x73ec8209: value77(ev,acknowledged,1);break;
    case 0x7cf197f4: value77(ev,field158);break;
    case 0x591da43: at<float>(ev,0x18)=radius;at<U32>(ev,0x24)=6;break;
    case 0xe31ee130: stop=true;break;
    case 0x55524f1a: acknowledged=true;break;
    case 0xafc2fd1c: if(!forced) value77(ev,!showing,1);break;
    case 0x3760119c: value77(ev,enabled,1);break;
    case 0xf30177d8: value77(ev,objectId?objectId:spawnerId?spawnerId:fallback?0x1be6c80c:0);break;
    default: Process::vf_78(ev);
    }
}

// @func 0x00071500
void Hint::vf_158() {clear77(this);Process::vf_158();}

// @func 0x00071570
void Hint::check()
{
    {
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto p=GetPlayer(0);
        if(!p) return;
        if(call77<bool>(p,0x6c0)) toOff();
        if(exitRegion && sub_07e29d0(p,exitRegion)) stop=true;
    }
    if(expiration>0 && sub_0a750e0(&expiration)) {sub_0a7f5b0(this);return;}
    if(npc) {
        Process* target;
        {
            Unk_NpcManagerAccess access;
            target=sub_00d2690(access.m_pMgr,npc);
        }
        if(target) {
            if(call77<bool>(target,0x6c0)) stop=true;
        } else {
            auto spawner=sub_07a0730(Unk_GetLevelMgr(),npc);
            if(spawner && (at<U16>(spawner,0x50)&4)) stop=true;
        }
    }
    if(taskEnd) {
        auto task=sub_0835010(&g_164a780_obj,taskEnd);
        if(task && sub_0837ad0(task)) stop=true;
    }
}

// @func 0x00071750
void Hint::Initial::OnEvent(Unk_Event* ev)
{
    if(at<U32>(ev,0)==0x93f72b34) sub_00718c0((Hint*)m_pOwner);
    else Unk_ProcessStateObj::OnEvent(ev);
}

// @func 0x00071a00
void Hint::WaitInitial::OnEvent(Unk_Event* ev)
{
    if(at<U32>(ev,0)==0x93f72b34) sub_00718c0((Hint*)m_pOwner);
    else Unk_ProcessStateObj::OnEvent(ev);
}

// @func 0x00072420
void Hint::Off::OnEvent(Unk_Event* ev)
{
    if(at<U32>(ev,0)==0x93f72b34) sub_00718c0((Hint*)m_pOwner);
    else Unk_ProcessStateObj::OnEvent(ev);
}

// @func 0x00071770
void Hint::Initial::Enter() {((Hint*)m_pOwner)->stop=false;}

// @func 0x00071780
void Hint::Initial::Exit() {} // ret

// @func 0x00071790
void Hint::Initial::Update()
{
    auto h=(Hint*)m_pOwner;
    U32 start=h->taskStart,region=h->enterRegion;
    h->check();
    if(h->stop) {h->toOff();return;}
    bool ready=true;
    if(h->dependency) {
        auto dep=target77(h->dependency);
        if(dep && sub_0a7f240(dep)!=0x4ff56c84) ready=false;
    }
    if(ready && start) {
        auto node=sub_0835010(&g_164a780_obj,h->taskStart);
        ready=node && sub_0837a60(node);
        if(ready && !region) sub_00718c0(h);
    }
    if(ready && region) {
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto p=GetPlayer(0);
        if(p && sub_07e29d0(p,h->enterRegion)) sub_00718c0(h);
    }
    if(h->stop) h->toOff();
}

// @func 0x00071a20
void Hint::WaitInitial::Enter()
{
    auto h=(Hint*)m_pOwner;
    sub_0a75080(&h->timer,h->delay);
}
static bool taskFinished77(Hint* h)
{
    if(!h->taskEnd) return false;
    auto node=sub_0835010(&g_164a780_obj,h->taskStart);
    return node && sub_0837ad0(node);
}
static void region77(Hint* h,Character* p)
{
    if(h->requireRegion && !sub_07e29d0(p,h->enterRegion)) {
        clear77(h);
        h->toInitial();
    }
}

// @func 0x00071a40
void Hint::WaitInitial::Update()
{
    auto h=(Hint*)m_pOwner;
    if(auto p=GetPlayer(0)) {
        auto& skip=at<U8>(at<void*>(&g_1524a70,0x78),0x1c4);
        if(skip) {skip=0;h->toOn();return;}
        if(h->timer>0 && sub_0a750e0(&h->timer)) {h->toOn();return;}
        if(taskFinished77(h)) h->toOff();
        region77(h,p);
    }
    h->check();
    if(h->stop) h->toOff();
}

// @func 0x00071bb0
void Hint::On::OnEvent(Unk_Event* ev)
{
    if(at<U32>(ev,0)!=0x6a5be17f) {Unk_ProcessStateObj::OnEvent(ev);return;}
    auto h=(Hint*)m_pOwner;
    value77(ev,h->forced || (h->showing && stamp>0 && !sub_0a750e0(&stamp)),1);
}

// @func 0x00071c70
void Hint::On::Enter()
{
    auto h=(Hint*)m_pOwner;
    h->stop=false;
    if(h->plays>h->limit) {h->toOff();return;}
    for(int i=0;i<2;i++) sub_0841b80(manager77(i),handle(h),h->message,h->argA,h->argB);
    setTime77(&h->timer,h->duration);
    if(h->delay>20) send77(g_164a9c8,0x52c29022);
    h->visible=true;
    h->plays++;
    h->showing=false;
    stamp=0;
}

// @func 0x00071e20
void Hint::On::Update()
{
    auto h=(Hint*)m_pOwner;
    if(auto p=GetPlayer(0)) {
        if(h->timer>0 && sub_0a750e0(&h->timer)) {
            if(h->visible) {
                if(!sub_04a4e70(p) && sub_0a750e0(&stamp)) {
                    h->visible=false;
                    sub_0a75080(&h->timer,h->interval);
                    if(h->plays>=h->limit) h->stop=true;
                }
            } else {
                h->showing=false;
                h->visible=true;
                h->plays++;
                setTime77(&h->timer,h->repeat);
            }
        }
        if(taskFinished77(h)) h->stop=true;
        region77(h,p);
        if(h->mode==0xde9929b1 && h->showing && !sub_04a4e70(p)) h->stop=true;
        auto ctrl=call77<void*>(p,0x370);
        if(h->actor!=0xcde4b742) {
            if(auto obj=sub_07eaa10(h->actor)) {
                U32 bit=at<U32>(g_156feb0,0x14);
                if(at<U64>(at<void*>(obj,0x38),0x20+8*(bit/64))&(1ull<<(bit%64)))
                    ctrl=call77<void*>(obj,0x370);
            }
        }
        if((call77<bool>(g_15ff120,0x40,0xd38744bdu) || call77<bool>(g_15ff120,0x40,0x9f92a95eu)) &&
           sub_04a4f90(p) && sub_0072310(h)) {
            sub_0a75080(&stamp,3);
            h->showing=h->marker=true;
        }
        if(!h->notified && sub_04a4f90(p) && sub_0072310(h)) {
            h->notified=true;
            auto to=target77(h->listener);
            send77(handle(to),0x38375bec,GetContextProcess());
            if(h->cue) call77<void>(ctrl,0xb0,h->cue,0,~0ull,0);
        } else if(!sub_0a750e0(&stamp) && (__builtin_fabsf(at<float>(g_156a480,0xea0))>0.2f ||
                  __builtin_fabsf(at<float>(g_156a480,0xea4))>0.2f)) sub_0a75080(&stamp,0);
    }
    h->check();
    if(sub_0a750e0(&stamp) && h->stop) h->toOff();
    if(h->marker && h->markerId) {
        auto data=at<void*>(g_15ff120,0x568);
        at<U32>(data,0x26b0)=h->markerId;
        at<float>(data,0x26b4)=1;
        auto& frame=at<BoundFrame>(data,0x2650);
        if(auto spawner=sub_07a0730(Unk_GetLevelMgr(),h->spawnerId)) frame=sub_0796fb0(spawner);
        else {
            auto obj=sub_07cd6c0(target77(h->objectId));
            if(!obj) return;
            frame=at<BoundFrame>(obj,0xd0);
        }
        ((Unk_NdHud*)g_15ff120)->sub_0af4740(0x10000000);
    }
}

// @func 0x00072440
void Hint::Off::Enter()
{
    auto h=(Hint*)m_pOwner;
    h->stop=false;
    send77(handle(target77(h->listener)),0xf5b9684);
    clear77(h);
    h->marker=false;
}

// @func 0x00072540
void Hint::Off::Update() {((Hint*)m_pOwner)->check();}
