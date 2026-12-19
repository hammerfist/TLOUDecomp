// TU 51. SimpleVoxActorAttachable and parent from type record at 0x442a0. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_1569378;
Unk_StateRecord g_1569408;
#include "unk/simple-vox.h"
class SimpleVoxActorAttachable : public NdAttachableObject {
public:
    ~SimpleVoxActorAttachable() override;
    class Active : public NdAttachableObject::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void OnEvent(Unk_Event*) override;
        void Update() override;
    };
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    bool vf_338() override;
    U32 vf_508() override;
    // The original reuses eight bytes of base tail padding (+0x698).
    U8 storage[0x320];
    Unk_SimpleVox& vox() { return *(Unk_SimpleVox*)((U8*)this+0x698); }
    SimpleVoxActorAttachable() { new((U8*)this+0x698) Unk_SimpleVox; }
};
static_assert(sizeof(SimpleVoxActorAttachable)==0x9c0,"factory allocation");

// @func 0x00043dc0
void* sub_0043dc0(void*,void* mem)
{
    if (!mem) mem=operator new(0x9c0);
    return new(mem) SimpleVoxActorAttachable;
}

// @func 0x00043e70 sym=_ZN24SimpleVoxActorAttachableD2Ev


// @func 0x00043eb0 sym=_ZN24SimpleVoxActorAttachableD0Ev
SimpleVoxActorAttachable::~SimpleVoxActorAttachable() { vox().~Unk_SimpleVox(); }


// @func 0x00043e30
Unk_ProcessStateObj* SimpleVoxActorAttachable::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x00044090 sym=_ZN24SimpleVoxActorAttachable6ActiveD2Ev


// @func 0x000440a0 sym=_ZN24SimpleVoxActorAttachable6ActiveD0Ev
SimpleVoxActorAttachable::Active::~Active() {}


// @func 0x00043e60
void SimpleVoxActorAttachable::vf_58() { sub_0a802a0(this,&g_1569408); }
static_assert(offsetof(SimpleVoxActorAttachable,storage)==0x6a0,"voice offset");

// @func 0x00043ef0
I32 SimpleVoxActorAttachable::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto result=NdAttachableObject::vf_60(info);
    if (result<=0) vox().bind(this,0);
    return result;
}

// @func 0x00043f40
bool SimpleVoxActorAttachable::vf_338() { return 0; }

// @func 0x00043f50
bool NdAttachableObject::vf_488(U64) { return true; }

// @func 0x00043f60
bool NdAttachableObject::vf_4c0() { return true; }

// @func 0x00043f70
U32 SimpleVoxActorAttachable::vf_508() { return 0; }

// @func 0x00043f80
U64 NdAttachableObject::vf_658() { return (U64)field_510; }

// @func 0x00043f90
bool NdAttachableObject::vf_660() { return true; }

// @func 0x00043fa0
void NdAttachableObject::vf_690(U64 p,U64) { *(U8*)p=0; }

// @func 0x00043fb0
void sub_0043fb0(void* vox) { sub_0026b40(vox); }

// @func 0x00043fc0
void sub_0043fc0(void* vox) { sub_0026b40(vox); operator delete(vox); }

// @func 0x00043fe0
U32 sub_0043fe0(void*) { return 0; }

// @func 0x00043ff0
void sub_0043ff0(void*) {}

// @func 0x00044000
const char* sub_0044000(Unk_SimpleVox* vox)
{
    auto h=vox->call<Unk_ProcessHandle>(0x38);
    auto owner=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    return owner ? owner->vf_30() : "unnamed simple actor";
}

// @func 0x000440c0
void SimpleVoxActorAttachable::Active::OnEvent(Unk_Event* event)
{
    if (!((SimpleVoxActorAttachable*)m_pOwner)->vox().handle(event))
        NdAttachableObject::Active::OnEvent(event);
}

// @func 0x00044290
void SimpleVoxActorAttachable::Active::Update() { sub_07d7030(this); }

// @func 0x000442a0
void sub_00442a0()
{
    const char* name="SimpleVoxActorAttachable";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdAttachableObject",true);
    sub_0beb8e0(&g_1569378,(void*)name,id,sub_0043dc0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1569378,g_1520448);
    sub_001b9a0(&g_1569408,name,"Active",SimpleVoxActorAttachable::Active::StateFactory,StringToStringId("Active",true),6);
}
