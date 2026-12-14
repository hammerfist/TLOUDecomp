// TU 87. SimpleVoxActor and parent from type record at 0x775d0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156cba8;
Unk_StateRecord g_156cc38;
#include "unk/simple-vox.h"
class SimpleVoxActor : public NdSimpleObject {
public:
    ~SimpleVoxActor() override;
    class Active : public NdSimpleObject::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void OnEvent(Unk_Event*) override;
        void Update() override;
    };
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U64 vf_370() override;
    void vf_10(I64,uintptr_t,uintptr_t) override;
    void vf_158() override;
    Unk_SimpleVox vox;
};
static_assert(sizeof(SimpleVoxActor)==0x740,"factory allocation");

// @func 0x00077070
void* sub_0077070(void*,void* mem)
{
    if (!mem) mem=operator new(0x740);
    return new(mem) SimpleVoxActor;
}

// @func 0x000772d0 sym=_ZN14SimpleVoxActorD2Ev


// @func 0x00077310 sym=_ZN14SimpleVoxActorD0Ev
SimpleVoxActor::~SimpleVoxActor() {}


// @func 0x00077360
Unk_ProcessStateObj* SimpleVoxActor::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x000773a0 sym=_ZN14SimpleVoxActor6ActiveD2Ev


// @func 0x000773b0 sym=_ZN14SimpleVoxActor6ActiveD0Ev
SimpleVoxActor::Active::~Active() {}


// @func 0x00077390
void SimpleVoxActor::vf_58() { sub_0a802a0(this,&g_156cc38); }
static_assert(offsetof(SimpleVoxActor,vox)==0x410,"voice offset");

// @func 0x00077100
Process* sub_0077100(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_156cba8)?p:nullptr;
}

// @func 0x00077140
Process* sub_0077140(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,&g_156cba8)?p:nullptr;
}

// @func 0x00077180
I32 SimpleVoxActor::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=NdSimpleObject::vf_60(info);
    if (result<=0) {
        U32 fallback=0;
        using Read=U32(*)(Unk_ProcessSpawnInfo*,U32,U32*);
        auto id=(*(Read**)info)[4](info,0x2be2f3bd,&fallback);
        vox.bind(this,id);
        vox.call<void>(0x58,0);
        auto set=(void(*)(void*,bool))vox.table[0x70/8];
        fallback=0;
        set(&vox,(*(Read**)info)[2](info,0xc21c5b90,&fallback)!=0);
    }
    field_400&=0xff00;
    return result;
}

// @func 0x00077250
void SimpleVoxActor::vf_10(I64 delta,uintptr_t lo,uintptr_t hi)
{
    vox.call<void>(0x30,delta,lo,hi);
    NdSimpleObject::vf_10(delta,lo,hi);
}

// @func 0x000772a0
void SimpleVoxActor::vf_158() { vox.call<void>(0x10); NdGameObject::vf_158(); }

// @func 0x00077350
U64 SimpleVoxActor::vf_370() { return (U64)&vox; }

// @func 0x000773d0
void SimpleVoxActor::Active::OnEvent(Unk_Event* event)
{
    if (!((SimpleVoxActor*)m_pOwner)->vox.handle(event))
        Unk_ProcessStateObj::OnEvent(event);
}

// @func 0x000775a0
void SimpleVoxActor::Active::Update()
{
    NdDrawableObject::Active::Update();
    ((Unk_SimpleVox*)((SimpleVoxActor*)m_pOwner)->vf_370())->call<void>(0x20);
}

// @func 0x000775d0
void sub_00775d0()
{
    const char* name="SimpleVoxActor";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_156cba8,(void*)name,id,sub_0077070,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156cba8,g_1520448);
    sub_001b9a0(&g_156cc38,name,"Active",SimpleVoxActor::Active::StateFactory,StringToStringId("Active",true),6);
}
