// TU 38. AttackInfo and event script native registrations at 0x3f320.
#include "unk/static-init.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include "unk/game-net.h"
#include "unk/game-ai.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include <string.h>
void* sub_0043430(ScriptArgIterator*,Unk_Event*,int);
void sub_03d88a0(Unk_Event*,U32,U32);
void sub_0a70930(Unk_Event*,ScriptArgIterator*,bool);
U64 sub_0a70e10(StringId32,StringId32,ScriptArgIterator*);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
struct AttackInfo {
    U32 type,source,damage;
    U32 pad_0c;
    const Unk_Vec4* position;
    U32 field_18,field_1c;
    BoundFrame* frame;
    U32 weapon,bodyId;
};
static_assert(sizeof(AttackInfo)==0x30,"AttackInfo factory allocation");
template<class T> static T& field38(void* p,int off) { return *(T*)((U8*)p+off); }
static void* current38(ScriptArgIterator& it)
{
    auto event=it.sub_0813170(g_1520710);
    return event?sub_0043430(&it,event,g_1520710):nullptr;
}
static Process* source38(void* data)
{
    auto& h=field38<Unk_ProcessHandle>(data,8);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}

// @func 0x0003ea50
void* sub_003ea50(void*,void* storage) { return storage?storage : ::operator new(sizeof(AttackInfo)); }

// @func 0x0003ea70
Unk_ScriptValue sub_003ea70(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    auto event=it.sub_0813170(g_1520710);
    if (!event) {
        it.sub_08118f0("get-event: No event available, this function can only be called inside an on event block\n");
        return Unk_SV(0);
    }
    return Unk_SVPtr(event);
}

// @func 0x0003eae0
Unk_ScriptValue sub_003eae0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto event=(Unk_Event*)it.sub_0811b90(g_1520710,g_1520714);
    if (!event) return Unk_SV(0);
    auto data=sub_0043430(&it,event,g_1520710);
    if (!data) return Unk_SV(0);
    Unk_AllocContext ctx={11};
    PushAllocator(&ctx,"",0,"");
    auto info=(AttackInfo*)sub_0bec020(&g_1a89ce8,0x2c7f8d72,nullptr,nullptr);
    if (info) {
        memset(info,0,sizeof(*info));
        Process* source=source38(data);
        info->type=field38<U32>(data,0xa4);
        info->source=source?source->field_a8:0;
        info->damage=field38<U32>(data,0xb0);
        info->weapon=field38<U32>(data,0xa0);
        auto frame=(BoundFrame*)::operator new(0x60);
        sub_0a7b8e0(frame);
        info->frame=frame;
        if (source) frame->sub_0a7c150(((NdLocatableObject*)source)->sub_07cdf80());
        if (field38<U32>(data,0xa4)==2) info->field_1c=field38<U32>(data,0x8f0);
        else if (!field38<U32>(data,0xa4)) {
            info->position=&field38<Unk_Vec4>(data,0xc0);
            info->field_18=field38<U32>(data,0x8e0);
            frame->sub_0a7c000(*info->position);
            Unk_Vec4 up=_mm_setr_ps(0,1,0,0);
            frame->sub_0a7c0a0(sub_0c6e230(field38<Unk_Vec4>(data,0xe0),up,true));
            if (auto body=field38<RigidBodyHandle>(data,0xf0).ToBody())
                if (auto resolved=sub_0a6c290(body)) info->bodyId=sub_0907650(resolved);
        }
    }
    PopAllocator();
    return Unk_SVPtr(info);
}

// @func 0x0003ed80
Unk_ScriptValue sub_003ed80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    I32 type=it.sub_08119f0(-1,g_1520714);
    auto data=current38(it);
    if (!data) return Unk_SV(0);
    if (U32(type)<=8) return Unk_SV(field38<I32>(data,0xa4)==type);
    it.sub_08118f0("event-attack-type?: Invalid attack type %d\n",type);
    return Unk_SV(0);
}

// @func 0x0003ee40
Unk_ScriptValue sub_003ee40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 weapon=it.sub_0811a90(0,g_1520714);
    auto data=current38(it);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (data) result=field38<U32>(data,0xa0)==weapon;
    return Unk_SV(result);
}

// @func 0x0003eee0
Unk_ScriptValue sub_003eee0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* expected=it.sub_0812670(g_1520710,g_1520714);
    auto data=current38(it);
    return Unk_SV(expected && data && source38(data)==expected);
}

// @func 0x0003eff0
Unk_ScriptValue sub_003eff0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    auto data=current38(it);
    return Unk_SV(data?field38<U32>(data,0xb0):0);
}

// @func 0x0003f070
Unk_ScriptValue sub_003f070(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 msg=it.NextStringId(g_1520710,g_1520714);
    U32 receiver=it.NextStringId(g_1520710,g_1520714);
    bool flag=it.sub_08119d0(true,g_1520714);
    if (msg && receiver) {
        if (receiver==0xffb75566) {
            if (auto instance=sub_07624b0(sub_0761c10(),-1)) {
                auto h=field38<Unk_ProcessHandle>(instance,0x28);
                if (auto p=Unk_ProcessFromHandle(h.m_pRec,h.m_id)) receiver=p->field_a8;
            }
        }
        auto p=GetContextProcess();
        Unk_Event event;
        sub_00134e0(&event,msg,p?p->m_pHandle:nullptr,p?p->field_8c:0);
        sub_0a70930(&event,&it,true);
        sub_03d88a0(&event,receiver,flag);
        sub_0a72680(&event);
    }
    return Unk_SV(0);
}

// @func 0x0003f210
Unk_ScriptValue sub_003f210(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 msg=it.NextStringId(g_1520710,g_1520714);
    if (msg) {
        Unk_NpcManagerAccess access;
        U32 count=field38<U32>(access.m_pMgr,0);
        for (U32 i=0;i<count;++i)
            if (auto npc=sub_00c9250(access.m_pMgr,i)) sub_0a70e10(msg,npc->field_a8,&it);
    }
    return Unk_SV(0);
}
static Unk_StaticWord g_1568ee0(0);
Unk_TypeRecord g_1568ee8;
static Unk_ScriptNativeRecord natives38[8];

// @func 0x0003f320 sym=_GLOBAL__sub_I_tu_0038.cpp
static void RegisterTypes()
{
    static const char name[]="AttackInfo";
    sub_0beb8e0(&g_1568ee8,(void*)name,StringToStringId(name,true),sub_003ea50,0x30,0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0,&g_1568ee8,g_1520448);
    RECON_REGISTER_NATIVE(natives38[0],"get-event",sub_003ea70);
    RECON_REGISTER_NATIVE(natives38[1],"event::get-attack-info",sub_003eae0);
    RECON_REGISTER_NATIVE(natives38[2],"event-attack-type?",sub_003ed80);
    RECON_REGISTER_NATIVE(natives38[3],"event-attack-weapon?",sub_003ee40);
    RECON_REGISTER_NATIVE(natives38[4],"event-attack-source?",sub_003eee0);
    RECON_REGISTER_NATIVE(natives38[5],"event-object-damage",sub_003eff0);
    RECON_REGISTER_NATIVE(natives38[6],"net-send-event",sub_003f070);
    RECON_REGISTER_NATIVE(natives38[7],"broadcast-event-to-npcs",sub_003f210);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Init38 { Init38() { RegisterTypes(); } } init38;
}  // namespace
