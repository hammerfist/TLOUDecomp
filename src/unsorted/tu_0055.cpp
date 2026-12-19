// TU 55. SimpleAttachable and parent from type record at 0x4be30. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1569f68;
Unk_StateRecord g_1569ff8;
#include "unk/game-net.h"
#include "unk/nd-simple-init.h"
#include "unk/state-script.h"
extern void* const g_14ed1f0[];
void* sub_07e05f0(Process*);
bool sub_07e65a0(NdGameObject*,U32,U64);
U8 sub_0062a50();
U32 sub_09fb8b0(void*);
Unk_TypeRecord g_1569ed8;
U32 g_1569ed0;
namespace {
template<class T> T& at(void* p,int n) {return *(T*)((U8*)p+n);}
template<class T> T option(Unk_ProcessSpawnInfo* info,int slot,U32 id,T def)
{
    using Get=T(*)(Unk_ProcessSpawnInfo*,U32,const T*);
    return ((Get)(*(void***)info)[slot/8])(info,id,&def);
}
template<class T> T optionRef(Unk_ProcessSpawnInfo* info,int slot,U32 id,const T* def)
{
    using Get=T(*)(Unk_ProcessSpawnInfo*,U32,const T*);
    return ((Get)(*(void***)info)[slot/8])(info,id,def);
}
}
struct Unk_4b980 {
    virtual ~Unk_4b980();
    virtual bool vf_10(RigidBody*,I32);
    virtual void vf_18();
    virtual void vf_20();
    virtual void vf_28();
    virtual bool vf_30();
    virtual void vf_38();
};

// @func 0x0004bd20 sym=_ZN9Unk_4b980D2Ev


// @func 0x0004bd30 sym=_ZN9Unk_4b980D0Ev
Unk_4b980::~Unk_4b980() {}

// @func 0x0004b980
bool Unk_4b980::vf_10(RigidBody* body,I32 mode)
{
    if(Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(body,0x88),at<U32>(body,0x90))
       && mode==3 && (at<U32>(body,0xac)&0xe000)!=0x6000)
        sub_0909670(body,9);
    return true;
}
// The remaining listener callbacks are bare returns or mov al,1; ret.

// @func 0x0004bd40
void Unk_4b980::vf_18() {}

// @func 0x0004bd50
void Unk_4b980::vf_20() {}

// @func 0x0004bd60
void Unk_4b980::vf_28() {}

// @func 0x0004bd70
bool Unk_4b980::vf_30() {return true;}

// @func 0x0004bd80
void Unk_4b980::vf_38() {}
class SimpleAttachable : public NdAttachableObject {
public:
    ~SimpleAttachable() override;
    class Active : public NdAttachableObject::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);

    };
    void vf_58() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    I32 vf_68(Unk_ProcessSpawnInfo*) override;
    void vf_78(Unk_Event*) override;
    void vf_378(U64) override;
    virtual bool vf_698();
    // The listener occupies the final eight bytes of NdAttachableObject's
    // modeled padding. Both factories install its vptr at +0x698.
    SimpleAttachable() {new((U8*)this+0x698) Unk_4b980;}
    float scale;
    U8 pad[0x1c];
};
static_assert(sizeof(SimpleAttachable)==0x6c0,"factory allocation");

// @func 0x0004b280
void* sub_004b280(void*,void* mem)
{
    if (!mem) mem=operator new(0x6c0);
    return new(mem) SimpleAttachable;
}

// @func 0x0004bd90 sym=_ZN16SimpleAttachableD2Ev


// @func 0x0004bda0 sym=_ZN16SimpleAttachableD0Ev
SimpleAttachable::~SimpleAttachable() {}


// @func 0x0004bce0
Unk_ProcessStateObj* SimpleAttachable::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x0004be00 sym=_ZN16SimpleAttachable6ActiveD2Ev


// @func 0x0004be10 sym=_ZN16SimpleAttachable6ActiveD0Ev
SimpleAttachable::Active::~Active() {}


// @func 0x0004bd10
void SimpleAttachable::vf_58() { sub_0a802a0(this,&g_1569ff8); }
class SimpleAttachableLarge : public SimpleAttachable {
public:
    ~SimpleAttachableLarge() override;
};

// @func 0x0004bdd0 sym=_ZN21SimpleAttachableLargeD2Ev


// @func 0x0004bde0 sym=_ZN21SimpleAttachableLargeD0Ev
SimpleAttachableLarge::~SimpleAttachableLarge() {}

// @func 0x0004b230
void* sub_004b230(void*,void* mem)
{
    if(!mem) mem=operator new(0x6c0);
    return new(mem) SimpleAttachableLarge;
}

// @func 0x0004bcb0
void SimpleAttachable::vf_10(I64 dt,uintptr_t lo,uintptr_t hi)
{
    NdAttachableObject::vf_10(dt,lo,hi);
}

// @func 0x0004bdc0
bool SimpleAttachable::vf_698() {return true;}

// @func 0x0004bc40
void SimpleAttachable::vf_78(Unk_Event* event)
{
    if(at<U32>(event,0)==0x539335e && scale>0.001f) {
        auto attack=sub_003dd90(event);
        at<float>(attack,0x86c)*=attack->m_kind==2?scale*0.125f:scale;
    }
    NdAttachableObject::vf_78(event);
}

// @func 0x0004bcc0
void sub_004bcc0(void* state)
{
    auto ctrl=at<Unk_SsAnimateSimple**>(at<void*>(state,8),0x3b8);
    if(ctrl) (*ctrl)->sub_0772d50();
}

// @func 0x0004ba40
I32 SimpleAttachable::vf_68(Unk_ProcessSpawnInfo* info)
{
    auto idle=StringToStringId("idle",true);
    (*m_pSsAnimateCtrl)->sub_0772d50();
    auto ctrl=sub_07dcc00(this);
    if(ctrl && sub_09f99e0(ctrl,idle)) {
        auto layer=sub_09f9d20(ctrl,0x7339d08c);
        if(layer) {
            Unk_AnimSimplePlayParams params;
            sub_09e1050(layer,idle,&params);
        }
    }
    return NdGameObject::vf_68(info);
}

// @func 0x0004bb40
void SimpleAttachable::vf_378(U64 arg)
{
    auto info=(Unk_ProcessSpawnInfo*)arg;
    // The defaults are function-scope locals: each keeps its own stack slot in the image.
    // File-local: the default sits in an 8-byte slot of which only the low word is written.
    struct { U32 value; U32 unk; /* UNRESOLVED: never written */ } defaultValue;
    defaultValue.value=0;
    optionRef<U32>(info,0x20,0xffa721c5,&defaultValue.value);
    const char* defaultName=nullptr;
    auto name=optionRef<const char*>(info,0x28,0xe9af7b4d,&defaultName);
    if(!name || !sub_07dcc00(this)) return;
    auto n=sub_09fb8b0(sub_07dcc00(this));
    if(!n) return;
    auto id=StringToStringId(name,true);
    I32 joint=at<Unk_AnimData*>(sub_07dcc00(this),0x18)->FindJointIndex(id);
    if(U32(joint)>=n) return;
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this),1);
    auto sys=(Unk_AttachSystem*)sub_07e05f0(this);
    Unk_AttachPointSpec spec(id,joint);
    sub_0a05200(sys,&spec);
}

// @func 0x0004b2d0
I32 SimpleAttachable::vf_60(Unk_ProcessSpawnInfo* info)
{
    alignas(8) U8 copy[0x90];
    __builtin_memcpy(copy,info,sizeof(copy));
    at<void* const*>(copy,0)=g_14ed1f0+2;
    at<U8>(this,0x43)|=2;
    alignas(16) U8 params[0x80]={};
    at<float>(params,0x3c)=1;
    at<U8>(params,0x65)=0xff;
    auto loc=at<BoundFrame>(this,0xd0).GetLocatorWs();
    __builtin_memcpy(params,&loc,32);
    at<U32>(params,0x50)=at<U32>(copy,0x60);
    at<U32>(params,0x5c)=0x19d64d2a;
    params[0x60]=params[0x63]=1;
    at<void*>(copy,0x28)=params;
    I32 result=NdAttachableObject::vf_60((Unk_ProcessSpawnInfo*)copy);
    if(result>0) return result;
    int parent=0;
    switch(option<U32>(info,0x20,0xe07cb817,0x9d67a0bf)) {
    case 0x32f2d823: parent=0xc8;break;
    case 0xe14112af: parent=0xc0;break;
    case 0xf19ce9f0: parent=0xb8;break;
    case 0x087a1587: parent=0xf8;break;
    case 0xdc46ba2a: parent=0x108;break;
    }
    if(parent) ChangeParentProcess(at<Process*>(&g_1769bb0,parent));
    scale=0;
    if(sub_07dcc00(this) && vf_698() &&
       StringToStringId(option<const char*>(info,0x28,0x4312cee3,""),true)!=0x541e5d5d) {
        auto flag=[info](U32 key,bool def=false) {return info->vf_08(key,&def);};
        alignas(16) U8 config[0x80]={};
        at<float>(config,0x50)=1;
        at<float>(config,0x54)=-1;
        config[0x59]=config[0x5b]=config[0x70]=1;
        at<U32>(config,0x10)=flag(0x5e61ec3a)?0:2;
        if(flag(0x3a878a4b)) at<U32>(config,0x10)=1;
        else if(flag(0xaa3c24e3)) at<U32>(config,0x10)=3;
        vf_380((U64)config);
        auto composite=at<Unk_CompositeBodyData*>(this,0x210);
        if(composite) {
            sub_091dc00(composite,(U8*)this+0x698);
            auto idx=sub_091e340(composite,0x19d64d2a);
            auto body=[composite](U32 i) {return (RigidBody*)(at<U8*>(composite,0x48)+i*0x120);};
            at<RigidBody*>(this,0x510)=body(idx==~0u?0:idx);
            if(sub_07e64f0(this)) {
                U32 id=option<U32>(info,0x20,0x188f087a,0);
                I32 joint=id?at<Unk_AnimData*>(sub_07dcc00(this),0x18)->FindJointIndex(id):-1;
                sub_07e65a0(this,joint,0);
            }
            if(!flag(0xa8754e16)) sub_07e7520(this);
            if(flag(0xaa3c24e3)) {
                for(U32 i=0;i<at<U32>(composite,0x10);i++) {
                    auto b=body(i);
                    if(b && (sub_0909540(b)==3 || sub_0909540(b)==7)) {
                        Unk_Vec4 velocity(_mm_setr_ps(0,-0.1f,0,-0.1f)), spin(_mm_setzero_ps());
                        sub_0909b90(b,&velocity,&spin);
                    }
                }
            }
            if(flag(0xc6cc3582)) sub_091dd60(composite,9);
            if(flag(0xa35aa4e4)) {
                sub_091dd60(composite,4);
                sub_07e27c0(this,true);
            }
            if(!flag(0xb7ac754,1)) sub_0921780(composite,false);
            if(flag(0x7af6cf05))
                for(U32 i=0;i<at<U32>(composite,0x2c);i++)
                    at<U8>(at<void**>(composite,0x78)[i],0xb6)=1;
            if(flag(0xd3a1882c)) {
                auto entries=at<void**>(composite,0x78);
                if(entries && at<U32>(composite,0x2c)) at<U16>(*entries,0xb4)=0;
            }
            scale=option<float>(info,0x18,0xe124b9e,0.f);
        }
        if(sub_08a0420((EntitySpawner*)vf_138())) InitPlatformControl(this,false,false,0);
    }
    if(option<U32>(info,0x20,0x38b89420,0xfa6c3b52)==0xcde4b742) vf_3b8(sub_0062a50());
    return result;
}

// @func 0x0004be30
void sub_004be30()
{
    g_1569ed0=0;
    const char* large="SimpleAttachableLarge";
    U32 largeId=StringToStringId(large,true);
    sub_0beb8e0(&g_1569ed8,(void*)large,largeId,sub_004b230,0x20000,StringToStringId("SimpleAttachable",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1569ed8,g_1520448);
    const char* name="SimpleAttachable";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdAttachableObject",true);
    sub_0beb8e0(&g_1569f68,(void*)name,id,sub_004b280,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1569f68,g_1520448);
    sub_001b9a0(&g_1569ff8,name,"Active",SimpleAttachable::Active::StateFactory,StringToStringId("Active",true),6);
}
