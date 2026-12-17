// TU 64. ShootableHandhold and parent from type record at 0x5e790. Private layout inferred. Owner lead.
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/anim-layer.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
Unk_TypeRecord g_156a618;

#include "unk/process-handle.h"
#include "unk/feature.h"
void DisableAsyncUpdate(void*,U32);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
struct Unk_5dc00 {
    Unk_ProcessHandle slots[64];
    I32 first,next,count;
    Unk_ProcessHandle* entries;
    I32 capacity;
    Unk_5dc00();
};

// @func 0x0005dc00 sym=_ZN9Unk_5dc00C2Ev
Unk_5dc00::Unk_5dc00()
{
    for (auto& slot : slots) {
        slot.m_pRec = nullptr;
        slot.m_id = 0;  // +0xc padding is preserved.
    }
    first=0;
    next=0;
    count=0;
    entries=slots;
    capacity=64;
}

// @func 0x0005e140
Unk_5dc00* sub_005e140()
{
    static Unk_5dc00 queue;
    return &queue;
}

// @func 0x0005e180
bool sub_005e180() {return true;}

// @func 0x0005e190
void sub_005e190(Unk_5dc00* queue,const Locator* loc)
{
    if(queue->count==queue->capacity) {
        auto old=queue->entries+queue->first;
        queue->count--;
        if(++queue->first>=queue->capacity) queue->first-=queue->capacity;
        if(old)
            if(auto p=Unk_ProcessFromHandle(old->m_pRec,old->m_id)) sub_0a7f5b0(p);
    }
    const float* q=(const float*)&loc->m_rot;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float sum=x*x+z*z;
    Unk_Vec4 normal(_mm_setr_ps(2*(x*y-w*z),1-2*sum,2*(y*z+w*x),-2*sum));
    Unk_Vec4 axis(1-2*sum>0.99f?_mm_setr_ps(0,0,1,0):_mm_setr_ps(0,1,0,0));
    Locator spawn;
    spawn.m_pos=loc->m_pos;
    spawn.m_rot=sub_0c6e230(normal,axis,true);
    Unk_SpawnInfo_14ed1f0 info(0x2e6ad712,g_1769bb0.field_c0,&spawn);
    info.field_60=0x3751da29;
    auto p=sub_0a80bb0(&info,nullptr);
    if(!p) return;
    Unk_BoxedValue result,args[4]={};
    sub_0a71ca0(&result,nullptr,0,0xf57ba7ff,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    auto& entry=queue->entries[queue->next];
    queue->count++;
    if(++queue->next==queue->capacity) queue->next=0;
    entry.m_pRec=p->m_pHandle;
    entry.m_id=p->field_8c;
}

// @func 0x0005e4b0
void sub_005e4b0(Unk_5dc00* queue)
{
    if(queue->first<0) return;
    while(queue->count>0) {
        auto& h=queue->entries[queue->first%queue->capacity];
        if(auto p=Unk_ProcessFromHandle(h.m_pRec,h.m_id)) sub_0a7f5b0(p);
        if(++queue->first>=queue->capacity) queue->first-=queue->capacity;
        queue->count--;
    }
}

// @func 0x0005e5e0
bool sub_005e5e0(const Unk_FeatureEdgeRef* edge)
{
    auto p=edge->sub_06ecd70();
    return p && p->field_30==0x2e6ad712;
}

// @func 0x0005e600
void sub_005e600() {sub_005e4b0(sub_005e140());}
class ShootableHandhold : public NdGameObject {
public:
    ~ShootableHandhold() override;

    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    void vf_158() override;
    U32 vf_260() override;

};
static_assert(sizeof(ShootableHandhold)==0x3c0,"factory allocation");

// @func 0x0005dbc0
void* sub_005dbc0(void*,void* mem)
{
    if (!mem) mem=operator new(0x3c0);
    return new(mem) ShootableHandhold;
}

// @func 0x0005e650 sym=_ZN17ShootableHandholdD2Ev


// @func 0x0005e660 sym=_ZN17ShootableHandholdD0Ev
ShootableHandhold::~ShootableHandhold() {}



// @func 0x0005e680
I32 ShootableHandhold::vf_60(Unk_ProcessSpawnInfo* info)
{
    I32 result=NdGameObject::vf_60(info);
    if(result<=0) {
        alignas(32) U8 cfg[0x80]={};
        cfg[0x10]=1;
        *(float*)(cfg+0x50)=1;
        *(float*)(cfg+0x54)=-1;
        cfg[0x59]=cfg[0x5b]=cfg[0x70]=1;
        vf_380((U64)cfg);
        if(sub_07e0050(this)) sub_0acf840(sub_07e0050(this),-1);
        ((U8*)this)[0x42]&=0x4f;
        if(sub_07dcc00(this)) DisableAsyncUpdate(sub_07dcc00(this),0x38);
    }
    return result;
}

// @func 0x0005e770
void ShootableHandhold::vf_158() {NdGameObject::vf_158();}

// @func 0x0005e780
U32 ShootableHandhold::vf_260() {return 0x3751da29;}

// @func 0x0005e790
void sub_005e790()
{
    const char* name="ShootableHandhold";
    auto id=StringToStringId(name,true);
    auto parent=StringToStringId("NdGameObject",true);
    sub_0beb8e0(&g_156a618,(void*)name,id,sub_005dbc0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156a618,g_1520448);

}
