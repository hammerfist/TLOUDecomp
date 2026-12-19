// TU 34. Type and state names from 0x108dca0, registered at 0x3a9a0.
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/level.h"
#include "unk/startup.h"
#include "unk/ndphys.h"
#include "unk/game-object.h"
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/state-script.h"
#include "unk/sfx-process.h"
#include "unk/corelib-memory.h"
#include <string.h>
inline void* operator new(size_t,void* p) noexcept { return p; }
extern U8* g_156abe0;
void sub_0069020(void*,U32,bool,bool,bool);
void* sub_0069180(void*,U32);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void sub_07e8f60(NdGameObject*);
bool sub_0418770(void*);
void sub_091dd60(void*,U32);
struct Composite939;
bool sub_091c500(Composite939*,U32);
class RigidBody;
void sub_090bda0(RigidBody*,Unk_Vec4,Unk_Vec4);
Process* sub_049c950(Process*);
BoundFrame sub_0796fb0(const EntitySpawner*);
Unk_TypeRecord g_1568ca8;
Unk_StateRecord g_1568d38,g_1568d58,g_1568d78;
template<class T> static T& at34(void* p,int off) { return *(T*)((U8*)p+off); }
template<class T> static T prop34(void* p,U32 off,U32 key,T def)
{
    return ((T(*)(void*,U32,const T*))(*(void***)p)[off/8])(p,key,&def);
}
// Base state as declared in process-pickup.cpp.
class ProcessPickup::PickedUp : public NdSimpleObject::Active
{
public:
    PickedUp() : m_enterFrame(0) {}   // the store precedes the derived vtable store [V 0x3a5fa]
    virtual ~PickedUp() {}   // inline, as in process-pickup.cpp
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
    bool sub_02d8890();
    I32 m_enterFrame;
};
class HiddenTreasure : public ProcessPickup
{
public:
    class Active;
    class PickedUp;
    class Frozen;
    ~HiddenTreasure() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_70() override;
    void vf_158() override;
    U64 vf_1e8() override;
    U32 vf_468() override;
    bool vf_498() override;
    U32 vf_638() override;
    void vf_680() override;
    Unk_PickupInteractControl* vf_6a0() override;
    virtual bool vf_6a8();
    virtual void vf_6b0();
    U32 treasure;
    bool frozen;
    bool falling;
    float threshold;
    I32 startTick=0;
    U8 pad_510[16];
};
static_assert(sizeof(ProcessPickup)==0x500,"pickup base");
static_assert(sizeof(HiddenTreasure)==0x520,"HiddenTreasure factory");
class TreasureControl : public Unk_PickupInteractControl
{
public:
    ~TreasureControl() override;
    void vf_10(Process*,Process*,const Unk_InteractAnimArgs*) override;
    void vf_50(Unk_InteractRadii*,const void*,const void*,bool) override;
    U32 vf_98(const void*,Process*) override;
};

// @func 0x00039c10
I32 HiddenTreasure::vf_60(Unk_ProcessSpawnInfo* info)
{
    at34<U8>(this,0x43)|=2;
    I32 result=ProcessPickup::vf_60(info);
    if (result>0) return result;
    at34<U8>(this,0x425)&=~1;
    U32 name=at34<U32>(info,0x3c);
    if (!name && !at34<void*>(info,0x58)) {
        sub_0c84610(6);
        sub_0c84a70("HiddenTreasure::Init: missing spawner");
        return 0xcf10002;
    }
    treasure=name?name:prop34(info,0x20,0xb45c9beb,U32(0));
    threshold=prop34(info,0x18,0x368df570,2.0f);
    sub_07cdd90(*(Locator*)info->field_20);
    if (!treasure) {
        sub_0a7f2f0(this,"Treasure does not have a name\n");
        return 0xcf10002;
    }
    if (auto row=sub_0069180(g_156abe0,treasure)) {
        static const U32 icons[]={0xa86dd932,0x624419ec,0x1bc1c916,0xeef3e8c4,0x4e5fafd7};
        U32 custom=at34<U32>(row,0x54),kind=at34<U32>(row,0x2c);
        if (custom) field_420=custom;
        else if (kind<5) field_420=icons[kind];
    }
    frozen=prop34(info,0x10,0x93d0935e,0)==1;
    if (g_15dee08[0x32]) startTick=at34<I32>(g_156a480,0x250);
    falling=false;
    return 0;
}

// @func 0x00039dc0
void HiddenTreasure::vf_70() { if (frozen) vf_6b0(); else vf_58(); }

// @func 0x00039de0
void HiddenTreasure::vf_10(I64 d,uintptr_t lo,uintptr_t hi) { ProcessPickup::vf_10(d,lo,hi); }

// @func 0x00039df0
void HiddenTreasure::vf_158() { ProcessPickup::vf_158(); }

// @func 0x0003a800 sym=_ZN14HiddenTreasureD2Ev


// @func 0x0003a840 sym=_ZN14HiddenTreasureD0Ev
HiddenTreasure::~HiddenTreasure() {}

// @func 0x0003a880
U64 HiddenTreasure::vf_1e8() { return U64(m_pInteractCtrl); }

// @func 0x0003a890
U32 HiddenTreasure::vf_468() { return 0; }

// @func 0x0003a8a0
bool HiddenTreasure::vf_498() { return field_424_2; }

// @func 0x0003a8b0
U32 HiddenTreasure::vf_638() { return 0; }

// @func 0x0003a8c0
Unk_PickupInteractControl* HiddenTreasure::vf_6a0() { return new TreasureControl; }

// @func 0x0003a900
bool HiddenTreasure::vf_6a8() { return false; }

// @func 0x0003a510
void* sub_003a510(void*,void* mem) { return mem?new(mem) HiddenTreasure:new HiddenTreasure; }

// @func 0x0003a030
const HiddenTreasure* sub_003a030(const Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_1568ca8)?(const HiddenTreasure*)p:nullptr;
}

// @func 0x0003a5a0
HiddenTreasure* sub_003a5a0(Process* p)
{
    HiddenTreasure* result=nullptr;
    if (p && Unk_TypeRecordIsA(p->field_38,&g_1568ca8))
        result=(HiddenTreasure*)p;
    return result;
}
#define TREASURE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/hiddentreasure.cpp"

// @func 0x00039f80
U32 TreasureControl::vf_98(const void* obj,Process* who)
{
    auto self=sub_003a030((const Process*)obj);
    RECON_ASSERT(self,"pSelf",TREASURE_FILE,"GetHudIcon",179);
    return sub_0a7f180(self,0xc82fa912)?self->field_420:Unk_PickupInteractControl::vf_98(obj,who);
}

// @func 0x0003a070
void TreasureControl::vf_50(Unk_InteractRadii* out,const void* obj,const void* other,bool alt)
{
    auto self=sub_003a030((const Process*)obj);
    RECON_ASSERT(self,"pSelf",TREASURE_FILE,"GetInteractThresholds",193);
    NdInteractControl::vf_50(out,obj,other,alt);
    if (sub_0a7f180(self,0xc82fa912) && out) {
        at34<float>(out,0)=alt?-1.0f:-0.5f;
        at34<float>(out,4)=self->threshold;
    }
}

// @func 0x0003a3f0
void TreasureControl::vf_10(Process* obj,Process* who,const Unk_InteractAnimArgs* pArgs)
{
    auto self=sub_003a5a0(obj);
    RECON_ASSERT(self,"pSelf",TREASURE_FILE,"OnInteract",269);
    Unk_PickupInteractControl::vf_10(obj,who,pArgs);
    if (sub_02d8fe0(self)) return;
    auto player=sub_049c950(who);
    auto row=sub_0069180(g_156abe0,self->treasure);
    if (!player || !row || !at34<U32>(row,0x40)) return;
    void*& inv=at34<void*>(player,0x11c0);
    U8 n=((U8(*)(void*,U32))(*(void***)inv)[0x1d8/8])(inv,at34<U32>(row,0x40));
    ((void(*)(void*,U32,I32))(*(void***)inv)[0x1c8/8])(inv,at34<U32>(row,0x40),I32((signed char)(n+1)));
}

// @func 0x0003a7d0 sym=_ZN15TreasureControlD2Ev


// @func 0x0003a7e0 sym=_ZN15TreasureControlD0Ev
TreasureControl::~TreasureControl() {}

// @func 0x0003a6b0
Unk_InteractDef* NdInteractControl::vf_d0() { return (Unk_InteractDef*)::operator new(0xd4); }
// +0xd8 omits padding at +0x7b and +0x8a..0x8b.

// @func 0x0003a6c0
void NdInteractControl::vf_d8(Unk_InteractDef* dst,const Unk_InteractDef* src)
{
    memcpy(dst,src,0x7b);
    memcpy((U8*)dst+0x7c,(const U8*)src+0x7c,0xe);
    memcpy((U8*)dst+0x8c,(const U8*)src+0x8c,0x48);
}
class HiddenTreasure::Active : public ProcessPickup::Active
{
public:
    ~Active() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void OnEvent(Unk_Event*) override;
    static Unk_ProcessStateObj* Make(const Unk_StateRecord*,void*);
};

// @func 0x0003a910 sym=_ZN14HiddenTreasure6ActiveD2Ev


// @func 0x0003a920 sym=_ZN14HiddenTreasure6ActiveD0Ev
HiddenTreasure::Active::~Active() {}

// @func 0x0003a630
Unk_ProcessStateObj* HiddenTreasure::Active::Make(const Unk_StateRecord* rec,void*)
{
    auto s=new Active;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0003a660
void HiddenTreasure::vf_58() { sub_0a802a0(this,&g_1568d58); }
class HiddenTreasure::PickedUp : public ProcessPickup::PickedUp
{
public:
    ~PickedUp() override;
    void Enter() override;
    static Unk_ProcessStateObj* Make(const Unk_StateRecord*,void*);
};

// @func 0x0003a940 sym=_ZN14HiddenTreasure8PickedUpD2Ev


// @func 0x0003a950 sym=_ZN14HiddenTreasure8PickedUpD0Ev
HiddenTreasure::PickedUp::~PickedUp() {}

// @func 0x0003a5e0
Unk_ProcessStateObj* HiddenTreasure::PickedUp::Make(const Unk_StateRecord* rec,void*)
{
    auto s=new PickedUp;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0003a620
void HiddenTreasure::vf_680() { sub_0a802a0(this,&g_1568d38); }
class HiddenTreasure::Frozen : public NdSimpleObject::Active
{
public:
    ~Frozen() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void OnEvent(Unk_Event*) override;
    static Unk_ProcessStateObj* Make(const Unk_StateRecord*,void*);
};

// @func 0x0003a970 sym=_ZN14HiddenTreasure6FrozenD2Ev


// @func 0x0003a980 sym=_ZN14HiddenTreasure6FrozenD0Ev
HiddenTreasure::Frozen::~Frozen() {}

// @func 0x0003a670
Unk_ProcessStateObj* HiddenTreasure::Frozen::Make(const Unk_StateRecord* rec,void*)
{
    auto s=new Frozen;
    s->m_pRecord=rec;
    return s;
}

// @func 0x0003a6a0
void HiddenTreasure::vf_6b0() { sub_0a802a0(this,&g_1568d78); }

// @func 0x00039e00
void HiddenTreasure::Active::Enter() {}

// @func 0x00039f60
void HiddenTreasure::Active::Exit() {}

// @func 0x00039f70
void HiddenTreasure::Active::OnEvent(Unk_Event* event) { ProcessPickup::Active::OnEvent(event); }

// @func 0x00039e10
void HiddenTreasure::Active::Update()
{
    auto self=(HiddenTreasure*)m_pOwner;
    if (g_15dee08[0x32] && sub_0418770(g_15dee08) &&
        I32(at34<U32>(g_156a480,0x250)-U32(self->startTick))/300.0f>60.0f) {
        sub_041da90((Process*)GetPlayer(0),self->field_a8,-1.0f);
        g_15deb40.RemoveNetInteractable(self->field_a8,true);
    }
    sub_07e8f60(self);
    if (!self->falling || !at34<void*>(self,0x210)) return;
    float y=at34<BoundFrame>(self,0xd0).GetLocatorWs().m_pos.m[1];
    auto frame=sub_0796fb0((EntitySpawner*)self->vf_138());
    if (y-frame.GetLocatorWs().m_pos.m[1]<-0.2f) {
        sub_091dd60(at34<void*>(m_pOwner,0x210),9);
        self->falling=false;
    }
}

// @func 0x0003a160
void HiddenTreasure::PickedUp::Enter()
{
    if (!g_15dee08[0x32]) {
        sub_0069020(g_156abe0,((HiddenTreasure*)m_pOwner)->treasure,true,false,false);
        if (auto row=sub_0069180(g_156abe0,((HiddenTreasure*)m_pOwner)->treasure)) {
            U32 sound=at34<U32>(row,0x4c);
            auto loc=at34<BoundFrame>(m_pOwner,0xd0).GetLocatorWs();
            alignas(16) U8 info[0x220];
            sub_0703250(info,sound,loc.m_pos,0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        }
    }
    ProcessPickup::PickedUp::Enter();
}

// @func 0x0003a220
void HiddenTreasure::Frozen::Enter()
{
    Unk_SsAnimateParams anim;
    anim.m_animId=0x73bce895;
    auto sender=GetContextProcess();
    Unk_BoxedValue result,param,empty[3]={};
    param.m_type=15;
    sub_0becb40((void**)&param,&anim);
    sub_0a71ca0(&result,sender?sender->m_pHandle:nullptr,sender?sender->field_8c:0,
                0x9a3f435,m_pOwner->m_pHandle,m_pOwner->field_8c,&param,empty,empty+1,empty+2);
}

// @func 0x0003a330
void HiddenTreasure::Frozen::OnEvent(Unk_Event* event)
{
    if (at34<U32>(event,0)==0x539335e) m_pOwner->vf_58();
    else Unk_ProcessStateObj::OnEvent(event);
}

// @func 0x0003a350
void HiddenTreasure::Frozen::Update() { sub_07e8f60((NdGameObject*)m_pOwner); }

// @func 0x0003a360
void HiddenTreasure::Frozen::Exit()
{
    // The owner and its physics pointer are re-read for every use.
    auto physics=[this]() { return at34<Composite939*>(m_pOwner,0x210); };
    if (!physics() || !at34<U32>(physics(),0x10)) return;
    sub_091dd60(physics(),8);
    sub_091c500(physics(),3);
    sub_090bda0(at34<RigidBody*>(physics(),0x48),Unk_Vec4(_mm_setr_ps(0,-0.1f,0,-0.1f)),
                Unk_Vec4(_mm_setzero_ps()));
    ((HiddenTreasure*)m_pOwner)->falling=true;
}

// @func 0x0003a9a0 sym=_GLOBAL__sub_I_hiddentreasure.cpp
static void RegisterTypes()
{
    static const char name[]="HiddenTreasure";
    U32 id=StringToStringId(name,true);
    sub_0beb8e0(&g_1568ca8,(void*)name,id,sub_003a510,0x10000,StringToStringId("ProcessPickup",true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_1568ca8,g_1520448);
    sub_001b9a0(&g_1568d38,name,"PickedUp",HiddenTreasure::PickedUp::Make,StringToStringId("PickedUp",true),6);
    sub_001b9a0(&g_1568d58,name,"Active",HiddenTreasure::Active::Make,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1568d78,name,"Frozen",HiddenTreasure::Frozen::Make,StringToStringId("Frozen",true),6);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Init34 { Init34() { RegisterTypes(); } } init34;
}  // namespace
