// TU 62. TripWire and parent from type record at 0x57810. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156a490;


void* sub_07e05f0(Process*);
void* sub_07e0050(Process*);
void* sub_07e3df0(NdGameObject*);
I32 sub_07e00e0(Process*,StringId32);
void sub_07e27a0(NdGameObject*,void*);
U8 FindAttachPoint(NdGameObject*,StringId32);
class TripWire : public NdSimpleObject {
public:
    U8 tail[16];
    ~TripWire() override;

    I32 vf_60(Unk_ProcessSpawnInfo*) override;

};
static_assert(sizeof(TripWire)==0x420,"factory allocation");

// @func 0x000575e0
void* sub_00575e0(void*,void* mem)
{
    if (!mem) mem=operator new(0x420);
    return new(mem) TripWire;
}

// @func 0x000577e0 sym=_ZN8TripWireD2Ev


// @func 0x000577f0 sym=_ZN8TripWireD0Ev
TripWire::~TripWire() {}



// @func 0x00057640
I32 TripWire::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result=NdSimpleObject::vf_60(info);
    if (result) return result;
    float fallback=0;
    using Read=float(*)(void*,U32,float*);
    float z=(*(Read**)info)[3](info,0x733913c2,&fallback);
    sub_0a04e30((Unk_AttachSystem*)sub_07e05f0(this),1);
    auto system=(Unk_AttachSystem*)sub_07e05f0(this);
    int joint=sub_07e00e0(this,0x19d64d2a);
    Locator offset(_mm_setr_ps(0,0,z,0),_mm_setr_ps(0,0,0,1));
    Unk_AttachPointSpec point(0x132df48f,joint,offset);
    sub_0a05200(system,&point);
    auto target=new Unk_Targetable(this);
    Unk_TargetSpot spot;
    spot.m_attachIdx=FindAttachPoint(this,0x132df48f);
    target->AddSpot(0,spot);
    sub_07e27a0(this,target);
    vf_3b8(g_1645f10.sub_07ce710(0x5d5ceca3));
    if (auto draw=sub_07e0050(this)) sub_0ad0930(draw,0xc000);
    return 0;
}

// @func 0x000577b0
Locator sub_00577b0(NdGameObject* p)
{
    return GetLocator(sub_07e3df0(p),0);
}

// @func 0x00057810
void sub_0057810()
{
    const char* name="TripWire";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdSimpleObject",true);
    sub_0beb8e0(&g_156a490,(void*)name,id,sub_00575e0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156a490,g_1520448);

}
