// TU 47. JointToGridActor and parent from type record at 0x41730. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_15692a8;
Unk_StateRecord g_1569338;
#include "unk/ndlib-water.h"
void* sub_07dea90(Process*);
void* sub_0c81090(size_t,U32);
struct Unk_41450Data {
    void* unused;
    void* joint;
    Unk_WaterCell16* cell;
    Unk_WaterMgrPair* pair;
};
struct Unk_41450Entry {
    U32 id,pad;
    Unk_41450Data* data;
    U32 size,flags;
    U64 end;
};
class JointToGridActor : public NdSimpleObject {
public:
    ~JointToGridActor() override;
    class Active : public NdSimpleObject::Active {
    public:
        ~Active() override;
        static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord*,void*);
        void OnEvent(Unk_Event*) override;
        void Update() override;
    };
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_348() override;
    I32 cell;
};
static_assert(sizeof(JointToGridActor)==0x420,"factory allocation");

// @func 0x000413c0
void* sub_00413c0(void*,void* mem)
{
    if (!mem) mem=operator new(0x420);
    return new(mem) JointToGridActor;
}

// @func 0x00041420 sym=_ZN16JointToGridActorD2Ev


// @func 0x00041430 sym=_ZN16JointToGridActorD0Ev
JointToGridActor::~JointToGridActor() {}


// @func 0x000416a0
Unk_ProcessStateObj* JointToGridActor::Active::StateFactory(const Unk_StateRecord* record,void*)
{
    auto s=new Active;
    s->m_pRecord=record;
    return s;
}

// @func 0x000416e0 sym=_ZN16JointToGridActor6ActiveD2Ev


// @func 0x000416f0 sym=_ZN16JointToGridActor6ActiveD0Ev
JointToGridActor::Active::~Active() {}


// @func 0x000416d0
void JointToGridActor::vf_58() { sub_0a802a0(this,&g_1569338); }

// @func 0x00041450
I32 JointToGridActor::vf_60(Unk_ProcessSpawnInfo* info)
{
    auto get=[info](U32 key) {
        I32 fallback=0;
        using Read=I32(*)(Unk_ProcessSpawnInfo*,U32,I32*);
        return (*(Read**)info)[2](info,key,&fallback);
    };
    get(0x3f4a0877);
    field_3fd=1;
    field_3f0=nullptr;
    auto result=NdSimpleObject::vf_60(info);
    if (result>0) return result;
    auto anim=(U8*)sub_07dea90(this);
    field_40c=get(0x6233dff0);
    cell=get(0xbe977732);
    Unk_WaterCell16* c;
    Unk_WaterMgrPair* pair;
    I32 unused;
    sub_0c1a6d0(&g_waterMgr,field_40c,cell,&c,&pair,&unused);
    auto data=(Unk_41450Data*)sub_0c81090(0x20,4);
    data->joint=anim+0xb0;
    data->cell=c;
    data->pair=pair;
    auto entry=(Unk_41450Entry*)sub_0c810b0(0x30,4);
    *(Unk_41450Entry**)(anim+0x148)=entry;
    *entry={0x4537b5a8,0,data,0x20,3,0};
    auto layer=sub_09f9d20(sub_07dcc00(this),0x7339d08c);
    Unk_AnimSimplePlayParams params;
    sub_09e1050(layer,0x2c970947,&params);
    return result;
}

// @func 0x00041640
void JointToGridActor::vf_348()
{
    auto pose=*(Unk_Vec4**)((U8*)sub_07dea90(this)+0xf0);
    if (pose) sub_0c1a710(&g_waterMgr,field_40c,pose[0],pose[1]);
}

// @func 0x00041710
void JointToGridActor::Active::OnEvent(Unk_Event* event) { Unk_ProcessStateObj::OnEvent(event); }

// @func 0x00041720
void JointToGridActor::Active::Update() { NdDrawableObject::Active::Update(); }

// @func 0x00041730
void sub_0041730()
{
    const char* name="JointToGridActor";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_15692a8,(void*)name,id,sub_00413c0,0x20000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15692a8,g_1520448);
    sub_001b9a0(&g_1569338,name,"Active",JointToGridActor::Active::StateFactory,StringToStringId("Active",true),6);
}
