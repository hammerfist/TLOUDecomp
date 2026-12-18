// TU 176, t1ps4/src/game/ai/controller/npc-script-funcs.cpp, 347 functions.
// Reconstructed by pending2, including 14 player bindings by p6. Path from assert 0x141d23.
// Script names from the 0x153a70 registrations. Private offsets, signatures and roles inferred.
#include "unk/npc-script-funcs.h"
#include <float.h>
using namespace Unk_NpcPlayerScript;
using Unk_Ctrl::slot;
using Unk_Ctrl::anim;
using Unk_Ctrl::now;
#define NPC_SCRIPT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/npc-script-funcs.cpp"
I32 g_157ba80,g_157ba84,g_157ba88,g_157ba8c;
Unk_Vec4 g_157ba90;

static Unk_ScriptValue sub_0142590(ScriptArgIterator*,bool);
static Unk_ScriptValue sub_0149030(int,Unk_ScriptValue*,const void*,bool,bool);
static Unk_ScriptValue sub_0149590(ScriptArgIterator*,bool);
static Unk_ScriptValue sub_0149c20(ScriptArgIterator*,bool);
static Unk_ScriptValue sub_014e950(ScriptArgIterator*,bool);
static void sub_014fa00(ScriptArgIterator*,Unk_ScriptValue*,bool);
static void sub_014ff70(ScriptArgIterator*,Unk_ScriptValue*,bool);
static void sub_0150280(ScriptArgIterator*,Unk_ScriptValue*,bool);
static void sub_0150580(ScriptArgIterator*,Unk_ScriptValue*,bool);

static void* npcConfig(Character* npc)
{
    RECON_ASSERT(field<void*>(npc,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x303);
    return field<void*>(npc,0xf30);
}

struct Unk_MoveRequest {
    BoundFrame *dest,*plane;
    I32 speed,end;
    U32 dynamic;
    Unk_ProcessHandle follower;
    float threshold;
    U8 flags;
    // Fields are set in layout order; the handle's padding word is left unset.
    Unk_MoveRequest() {
        dest=nullptr; plane=nullptr;
        speed=1; end=0;
        dynamic=0;
        follower.m_pRec=nullptr; follower.m_id=0;
        threshold=-1;
        flags=0;
    }
};
static_assert(offsetof(Unk_MoveRequest,flags)==0x34,"request flags");
static Unk_ScriptValue sub_0147ae0(ScriptArgIterator*,Character*,Unk_MoveRequest*);

static Unk_ScriptValue sub_014f0a0(void*,ScriptArgIterator*);
static void stampRequest(Character* npc,int offset)
{
    auto holder=field<void*>(npc,offset);
    field<U64>(holder,8)=sub_0763290();
}

static void issueRequest(Character* npc,int offset,AiRequest* request)
{
    slot<void>(field<void*>(npc,offset),0,request);
    stampRequest(npc,offset);
}

static void* followRequest(Character* npc,ScriptArgIterator& args)
{
    auto holder=field<void*>(npc,0xf88);
    if (!holder) args.sub_08118f0("%s: Unable to get follow request slot.",args.sub_0811900());
    else if (auto request=sub_02387d0(holder)) return (void*)request;
    else args.sub_08118f0("%s: NPC not currently in a follow request.",args.sub_0811900());
    return nullptr;
}

static void waitForRequest(Character* npc,Unk_ScriptValue* out,const char* label)
{
    auto track=sub_0762610(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    if (!group) return;
    auto owner=sub_0773eb0(group);
    if (!track || !owner) return;
    U32 index=trackIndex(track);
    auto holder=field<void*>(npc,0xf88);
    auto request=(AiRequest*)(((uintptr_t)holder+0x2f)&~uintptr_t(15));
    if (!request->sub_0238000() || field<U8>(holder,0x94) || (field<U8>(holder,0xbc)&2)) return;
    field<Unk_ProcessHandleRec*>(holder,0x98)=npc->m_pHandle;
    field<U32>(holder,0xa0)=npc->field_8c;
    sub_076ea40(&field<Unk_SsAction>(holder,0x98),owner->m_pHandle,owner->field_8c,index);
    waitForSignal(label);
    sub_0bbd5a0(out);
}
static U32* buddyFlags(Character* npc)
{
    if (!npc) return nullptr;
    auto buddy=field<void*>(npc,0xf78);
    return buddy ? field<U32*>(buddy,0) : nullptr;
}
static Unk_ProcessHandle npcHandle(Process* p)
{
    return p ? Unk_ProcessHandle{p->m_pHandle,p->field_8c} : Unk_ProcessHandle{};
}

static Unk_BoxedValue boxedPointer(void* ptr,U32 type)
{
    Unk_BoxedValue v={0,0,type};
    sub_0becb40((void**)&v.m_value,ptr);
    return v;
}

static Unk_BoxedValue npcMessage(Process* npc,U32 id,Unk_BoxedValue a={},Unk_BoxedValue b={},Unk_BoxedValue c={})
{
    Unk_BoxedValue result,empty={};
    sub_0a71ca0(&result,nullptr,0,id,npc->m_pHandle,npc->field_8c,&a,&b,&c,&empty);
    return result;
}

static void npcTimedSetting(U8* dst,U32 key)
{
    U8 on=1;
    I32 duration=30;
    sub_0bca420(key,dst,&on,100,&duration,1.0f);
}

static Process* npcProp(Character* npc,U32 id)
{
    if (!npc) return nullptr;
    auto props=field<void*>(npc,0xf28);
    if (!props) return nullptr;
    I32 index=npcPropIndex(props,id);
    return index<0 ? nullptr : npcPropAt(props,index);
}
static bool canSpawn(EntitySpawner* p)
{
    if (!p || (field<U8>(p,0x50)&8)) return false;
    auto h=field<Unk_ProcessHandle>(p,0x30);
    return (field<U8>(p,0x51)&0x10) || !Unk_ProcessFromHandle(h);
}

static bool npcHasType(Process* obj,U8* type)
{
    U32 bit=field<U32>(type,0x14);
    return (field<U64>(field<void*>(obj,0x38),0x20+(bit>>6)*8)>>(bit&63))&1;
}

extern void npcSpawnFrame(void*) __asm__("_ZN10BoundFrameC2Ev");
// Local storage for TU 207's NpcSpawnInfo. Only inlined defaults visible in the callers.
struct alignas(16) NpcScriptSpawnInfo {
    U8 bytes[0x9e0];
    NpcScriptSpawnInfo()
    {
        sub_0bee270((ResolvedLook*)(bytes+0x98));
        field<U32>(bytes,0x770)=0;
        field<U32>(bytes,0x774)=0;
        field<I32>(bytes,0x778)=-1;
        bytes[0x77c]=sub_0062b40();
        field<U64>(bytes,0x780)=0;
        field<Unk_Vec4>(bytes,0x790).m=_mm_setzero_ps();
        field<Unk_Vec4>(bytes,0x7a0).m=_mm_setr_ps(0,0,0,1);
        field<U64>(bytes,0x7b0)=0;
        sub_085ffe0((Unk_Zone*)(bytes+0x7c0));
        field<U64>(bytes,0x858)=field<U64>(bytes,0x860)=0;
        npcSpawnFrame(bytes+0x870);
        field<U64>(bytes,0x8d0)=field<U64>(bytes,0x8d8)=0;
        for (int i=0;i<4;i++) bytes[0x910+0x40*i]&=~1u;
    }
};
static Unk_Vec4* allocScriptPoint()
{
    Unk_AllocContext ctx={11};
    return (Unk_Vec4*)sub_0c81270(16,&ctx,16);
}

// @func 0x0013fbe0
const char* sub_013fbe0(bool value) { return value?"#t":"#f"; }

// @func 0x0013fc00
Process* sub_013fc00(U32 id)
{
    Unk_NpcManagerAccess access;
    return sub_00d24c0(access.m_pMgr,id);
}

// @func 0x0013fc80
void sub_013fc80(void* p)
{
    if (!p) return;
    field<float>(p,0)=5;
    field<U8>(p,4)=0;
    field<I32>(p,8)=-1;
    field<I32>(p,12)=-1;
    field<U8>(p,16)=0;
    field<float>(p,20)=-1;
}

// @func 0x0013fcb0
Unk_ScriptValue sub_013fcb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    args.sub_0811a90(0,g_1647b98);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto other=args.sub_0812490(g_1647b94,g_1520714);
    bool clear=args.sub_08119d0(false,g_1520714);
    bool extra=args.sub_08119d0(false,g_1520714);
    if (!canSpawn(spawner)) {
        args.sub_08118f0("spawn-npc: Failed to spawn \"%s\"\n","");
        return {};
    }
    Unk_SpawnInfo_14ed1f0 spawn(spawner);
    NpcScriptSpawnInfo info;
    npcSpawnSetup(&info,&spawn,id);
    if (extra) field<U16>(&info,0x88)|=0x10;
    if (clear) field<U32>(&info,0x14)=0;
    sub_0776450(&g_1642b90,1,"spawn-npc: Spawning npc '%s'",field<const char*>(spawner,0x20));
    if (other) {
        auto loc=sub_0795d20(other);
        return Unk_SVPtr(sub_0796530(spawner,&info,&loc,0,0,-1));
    }
    return Unk_SVPtr(sub_0796530(spawner,&info,nullptr,0,0,-1));
}

// @func 0x0013ffc0
Unk_ScriptValue sub_013ffc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 name=args.sub_0811a90(0,g_1647b98);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto other=args.sub_0812490(g_1647b94,g_1520714);
    if (!canSpawn(spawner)) {
        args.sub_08118f0("restore-npc: Failed to restore '%s'\n","");
        return {};
    }
    auto loc=sub_0795d20(other ? other : spawner);
    Process* obj=nullptr;
    bool restored;
    {
        Unk_NpcManagerAccessB access;
        restored=sub_00d4d10(access.m_pMgr,name,other ? &loc : nullptr,&obj);
    }
    if (restored) {
        if (obj && npcHasType(obj,g_156feb0)) {
            sub_0776450(&g_1642b90,1,"restore-npc: Restored NPC '%s' from limbo","");
            return Unk_SV(field<U32>(obj,0xa8));
        }
        if (obj && npcHasType(obj,g_1569448))
            sub_0776450(&g_1642b90,1,"restore-npc: Restored NPC '%s' from limbo as ragdoll","");
        else sub_0776450(&g_1642b90,1,"restore-npc: NPC '%s' is dead and won't be restored from limbo","");
        return {};
    }
    Unk_SpawnInfo_14ed1f0 spawn(spawner);
    NpcScriptSpawnInfo info;
    npcSpawnSetup(&info,&spawn,id);
    obj=sub_0796530(spawner,&info,&loc,0,0,-1);
    if (obj && npcHasType(obj,g_156feb0)) {
        sub_0776450(&g_1642b90,1,"restore-npc: Spawned NPC '%s'","");
        return Unk_SV(field<U32>(obj,0xa8));
    }
    sub_0776450(&g_1642b90,1,"restore-npc: Failed to spawn '%s'","");
    return {};
}

// @func 0x00140440
Unk_ScriptValue sub_0140440(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0,g_1520714);
    if (!id) {
        args.sub_08118f0("restore-npc-from-limbo: Error: invalid npc name.\n");
        return {};
    }
    Process* obj=nullptr;
    bool restored;
    {
        Unk_NpcManagerAccessB access;
        restored=sub_00d4bd0(access.m_pMgr,id,&obj);
    }
    if (restored) {
        sub_0776450(&g_1642b90,1,"restore-npc-from-limbo: Restored '%s' from limbo","");
        return Unk_SV(field<U32>(obj,0xa8));
    }
    sub_0776450(&g_1642b90,1,"restore-npc-from-limbo: Couldn't restore '%s' from limbo","");
    return {};
}

// @func 0x00140570
Unk_ScriptValue sub_0140570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    args.sub_0811a90(0,g_1647b98);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    args.sub_0811a90(0,g_1647b98);
    auto other=args.sub_0812490(g_1647b94,g_1520714);
    if (!canSpawn(spawner)) {
        args.sub_08118f0("spawn-npc-limbo: Failed to spawn \"%s\"\n","");
        return {};
    }
    sub_0776450(&g_1642b90,1,"spawn-npc-limbo: Spawning npc '%s'",field<const char*>(spawner,0x20));
    auto loc=sub_0795d20(other ? other : spawner);
    auto instance=sub_07624b0(sub_0761c10(),-1);
    Process* owner=nullptr;
    if (instance) {
        auto h=field<Unk_ProcessHandle>(instance,0x28);
        owner=Unk_ProcessFromHandle(h);
    }
    Unk_NpcManagerAccessB access;
    return Unk_SV(sub_00d43f0(access.m_pMgr,spawner,&loc,owner));
}

// @func 0x00140860
Unk_ScriptValue sub_0140860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    args.sub_0811a90(0,g_1647b98);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto other=args.sub_0812490(g_1647b94,g_1520714);
    auto data=args.sub_0811b70(nullptr,g_1520714);
    if (!canSpawn(spawner)) {
        args.sub_08118f0("spawn-npc: Failed to spawn \"%s\"\n","");
        return {};
    }
    Unk_SpawnInfo_14ed1f0 spawn(spawner);
    NpcScriptSpawnInfo info;
    npcSpawnData(&info,&spawn,id,(void*)data);
    sub_0776450(&g_1642b90,1,"spawn-npc: Spawning npc '%s'",field<const char*>(spawner,0x20));
    if (other) {
        auto loc=sub_0795d20(other);
        return Unk_SVPtr(sub_0796530(spawner,&info,&loc,0,0,-1));
    }
    return Unk_SVPtr(sub_0796530(spawner,&info,nullptr,0,0,-1));
}

// @func 0x00140b20
Unk_ScriptValue sub_0140b20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    I32 requested=args.sub_08119f0(1,g_1647b98);
    Unk_NpcManagerAccess access;
    I32 count=field<I32>(access.m_pMgr,0);
    if (count<=10) return {};
    auto camera=(Unk_RenderCamera*)sub_0aa82a0(0);
    auto origin=field<Unk_Vec4>(camera,0x230);
    if (auto player=slot<NdGameObject*>(g_1524a70.field_00,0x60,0))
        origin=player->m_boundFrame.GetLocatorWs().m_pos;
    auto distance=[origin](Character* npc) {
        auto delta=npc->m_boundFrame.GetLocatorWs().m_pos.m-origin.m;
        auto sq=delta*delta;
        float d2=sq[0]+sq[1]+sq[2];
        if (!(d2>=FLT_MIN)) return 0.0f;
        float r=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(d2)));
        return d2*(r-0.5f*r*(r*r*d2-1));
    };
    Character* candidates[8];
    float scores[8];
    I32 n=0;
    for (I32 i=0;i<count && n<8;i++) {
        auto npc=(Character*)sub_00c9250(access.m_pMgr,i);
        if (!(field<U64>(npc,0xcd0)&0x80000) || !(distance(npc)>=2)) continue;
        candidates[n]=npc;
        float score=distance(npc);
        auto sphere=sub_07dcbe0(npc);
        if (!sub_0aaa8a0(camera,(const Unk_Vec4f*)&sphere)) score+=100;
        scores[n++]=score;
    }
    if (requested>n) requested=n;
    if (requested>count-10) requested=count-10;
    for (I32 pass=0;pass<requested;pass++) {
        I32 best=-1;
        float high=0;
        for (I32 j=0;j<n;j++) {
            if (scores[j]>high) {
                best=j;
                high=scores[j];
            }
        }
        if (best>=0) {
            sub_0a7f5b0(candidates[best]);
            candidates[best]=nullptr;
            scores[best]=0;
        }
    }
    return {};
}

// @func 0x00140ed0
Unk_ScriptValue sub_0140ed0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) field<I32>(npc,0xce4)=now(npc);
    return {};
}

// @func 0x00140f50
Unk_ScriptValue sub_0140f50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) field<U8>(npc,0xcd2)|=8;
    return {};
}

// @func 0x00140fc0
Unk_ScriptValue sub_0140fc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        bool search=args.sub_08119d0(true,g_1520714);
        auto& flags=field<U64>(npc,0xcd0);
        flags=(flags&~(U64(1)<<58))|(U64(search)<<58);
    }
    return {};
}

// @func 0x00141070
Unk_ScriptValue sub_0141070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto mgr=Unk_ProcessFromHandle(field<Unk_ProcessHandle>(npc,0xe90))) return Unk_SV(field<U32>(mgr,0xe8));
    }
    return {};
}

// @func 0x00141160
Unk_ScriptValue sub_0141160(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    if (auto obj=args.sub_0812890(g_1520710,g_1520714)) {
        auto caption=args.sub_0811b90(g_1520710,g_1520714);
        float seconds=args.NextFloat(-1,g_1520714);
        I32 ticks=seconds<0 ? 1500 : I32(seconds*300);
        Unk_Vec4 color(_mm_set1_ps(1));
        sub_0037890(obj,caption,&ticks,&color);
    }
    return Unk_SV(1);
}

// @func 0x00141260
Unk_ScriptValue sub_0141260(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    Unk_NpcManagerAccessC access;
    sub_00d42c0(access.m_pMgr,id);
    return {};
}

// @func 0x00141320
Unk_ScriptValue sub_0141320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    Unk_NpcManagerAccessB access;
    return Unk_SV(sub_00d4320(access.m_pMgr,npc,id));
}

// @func 0x00141410
Unk_ScriptValue sub_0141410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    Unk_NpcManagerAccessB access;
    return Unk_SV(sub_0108c70(sub_00d4380(access.m_pMgr,npc,id)));
}

// @func 0x00141500
Unk_ScriptValue sub_0141500(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (npc) sub_00bb4d0(npc,id);
    return Unk_SV(1);
}

// @func 0x00141590
Unk_ScriptValue sub_0141590(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_0095ba0(args.sub_0812670(g_1520710,g_1520714));
    if (npc) {
        auto buddy=field<void*>(npc,0xf78);
        if (buddy && field<void*>(buddy,8)) {
            Unk_BuddyLookAimMode mode;
            sub_00ac0f0(npc,"",0,"",&mode,3,-1);
        } else sub_00c0d00(npc,"",0,"",3);
    }
    return Unk_SV(1);
}

// @func 0x00141670
Unk_ScriptValue sub_0141670(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto obj=args.sub_0812670(g_1520710,g_1520714);
    auto ptr=args.sub_0811b90(g_1520710,g_1520714);
    U32 priority=args.sub_0811a10(1,g_1520714);
    if (obj && ptr) npcMessage(obj,0xc4823c39,boxedPointer((void*)ptr,9),{priority,0,3});
    return Unk_SV(1);
}

// @func 0x001417c0
Unk_ScriptValue sub_01417c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto obj=args.sub_0812670(g_1520710,g_1520714);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    U32 priority=args.sub_0811a10(1,g_1520714);
    struct { U8 index; U32 value; } point={255,0};
    if (obj && target && args.sub_0812ee0(&point,target,id,g_1520710)) {
        Unk_BoxedValue handle,result;
        sub_0becb20((BoxedValue*)&handle,npcHandle(target));
        Unk_BoxedValue a={point.index,0,3},b={point.value,0,2},c={priority,0,3};
        sub_0a71ca0(&result,nullptr,0,0x65838dd8,obj->m_pHandle,obj->field_8c,&handle,&a,&b,&c);
    }
    return Unk_SV(1);
}

// @func 0x00141940
Unk_ScriptValue sub_0141940(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto obj=args.sub_0812670(g_1520710,g_1520714);
    U32 priority=args.sub_0811a10(1,g_1520714);
    if (obj) npcMessage(obj,0x4b163339,{priority,0,3});
    return Unk_SV(1);
}

// @func 0x00141a50
Unk_ScriptValue sub_0141a50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool noRagdoll=args.sub_08119d0(false,g_1520714);
    bool credit=args.sub_08119d0(false,g_1520714);
    if (npc) {
        sub_0776450(&g_1642b90,1,"npc-die '%s' %s",slot<const char*>(npc,0x30),noRagdoll ? "(dont-ragdoll)" : "");
        if (noRagdoll) {
            sub_0870530((Unk_NavCharacter*)npc);
            sub_0871e20((Unk_NavCharacter*)npc,0);
        }
        if (!slot<bool>(npc,0x6c0) && credit && sub_049c630(0))
            sub_04f5b50(g_15eed78,npc,sub_049c630(0),0x4d95edb1,false);
        if (!credit) field<U8>(npc,0xcd9)&=~4u;
        slot<void>(npc,0xa98,slot<U32>(field<void*>(npc,0x3e8),0xb8),0);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00141bc0
Unk_ScriptValue sub_0141bc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto c=(Unk_NavCharacter*)npc;
        sub_0870530(c);
        sub_0871e20(c,0);
    }
    return {};
}

// @func 0x00141c40
Unk_ScriptValue sub_0141c40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    sub_0776450(&g_1642b90,1,"all-enemy-npcs-die");
    Unk_NpcManagerAccessC access;
    sub_00d2770(access.m_pMgr);
    return Unk_SV(1);
}

// @func 0x00141cf0
Unk_ScriptValue DcNpcsGetPlayerPosition(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false, "false",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/npc-script-funcs.cpp",
                 "DcNpcsGetPlayerPosition", 0x337);
    return {};
}

// @func 0x00141d30
Unk_ScriptValue sub_0141d30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc) sub_009a0c0(npc,id);
    return {};
}

// @func 0x00141dc0
Unk_ScriptValue DcNpcSetTargetingParams(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"false",NPC_SCRIPT_FILE,"DcNpcSetTargetingParams",0x34d);
    return {};
}

// @func 0x00141e00
Unk_ScriptValue sub_0141e00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        float frustum[4];
        memcpy(frustum,&field<float>(npc,0x3bc),sizeof(frustum));
        float angle=args.NextFloat(frustum[1],g_1520714);
        float outer=angle<60.f ? angle : 60.f;
        frustum[1]=outer>frustum[0] ? outer : frustum[0];
        slot<void>(npc,0x770,frustum);
    }
    return {};
}

// @func 0x00141eb0
Unk_ScriptValue sub_0141eb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        float frustum[4];
        memcpy(frustum,&field<float>(npc,0x3bc),sizeof(frustum));
        float angle=args.NextFloat(frustum[0],g_1520714);
        float inner=angle>-60.f ? angle : -60.f;
        frustum[0]=inner<frustum[1] ? inner : frustum[1];
        slot<void>(npc,0x770,frustum);
    }
    return {};
}

// @func 0x00141f60
Unk_ScriptValue sub_0141f60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float radius=args.NextFloat(-1,g_1520714);
    if (!npc || radius<0) return {};
    field<float>(npcConfig(npc),0x68)=radius;
    return Unk_SV(1);
}

// @func 0x00142050
Unk_ScriptValue sub_0142050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pack=args.sub_0811b90(g_1520710,g_1520714);
    auto mode=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    if (npc && pack) {
        auto group=sub_0762560(sub_0761c10(),-1);
        sub_00dae70(npc,pack,0xac710200,mode,id,group,0,false);
    }
    return Unk_SV(1);
}

// @func 0x00142140
Unk_ScriptValue sub_0142140(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pack=args.sub_0811b90(g_1520710,g_1520714);
    auto mode=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    if (npc && pack) {
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        waitForSignal("wait-npc-use-closest-cover");
        sub_00dae70(npc,pack,0xac710200,mode,id,group,field<I16>(field<void*>(track,0x18),4),true);
        sub_0bbd5a0(args.m_argv);
    }
    return {};
}

// @func 0x00142270
Unk_ScriptValue sub_0142270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pack=args.sub_0811b90(g_1520710,g_1520714);
    auto mode=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    if (npc && pack) {
        auto group=sub_0762560(sub_0761c10(),-1);
        sub_00dae70(npc,pack,0xac710204,mode,id,group,0,false);
    }
    return Unk_SV(1);
}

// @func 0x00142360
Unk_ScriptValue sub_0142360(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pack=args.sub_0811b90(g_1520710,g_1520714);
    auto mode=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    auto id=args.sub_0811a90(0,g_1520714);
    if (npc && pack) {
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        waitForSignal("wait-npc-use-closest-perch");
        sub_00dae70(npc,pack,0xac710204,mode,id,group,field<I16>(field<void*>(track,0x18),4),true);
        sub_0bbd5a0(args.m_argv);
    }
    return {};
}

// @func 0x00142490
Unk_ScriptValue sub_0142490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc && slot<void*>(npc,0x850)) {
        auto controller=field<void*>(npc,0x610);
        sub_019db10(field<void*>(field<void*>(controller,8),8));
    }
    return {};
}

// @func 0x00142520
Unk_ScriptValue sub_0142520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1647b94,g_1647b98,false);
    return sub_0142590(&args,false);
}

// @func 0x00142590
static Unk_ScriptValue sub_0142590(ScriptArgIterator* args,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto id=args->sub_0811a90(0,g_1520714);
    auto mode=sub_0866ec0(args->sub_08119f0(1,g_1520714));
    if (!npc) {
        args->sub_08118f0("[wait-]npc-use-cinematic-action-pack can't find NPC!\n");
        return {};
    }
    slot<const char*>(npc,0x30);
    sub_0874c40(mode,false);
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (wait && (!instance || !group || !track)) {
        args->sub_08118f0("called wait-npc-use-cinematic-action-pack on npc (%s) but npc has no cap skill\n",slot<const char*>(npc,0x30));
        return {};
    }
    sub_00db900(npc,id,mode,group,track?trackIndex(track):-1,wait);
    if (wait && instance && group && track) {
        waitForSignal("npc-use-cinematic-action-pack");
        sub_0bbd5a0(args->m_argv);
    }
    return {};
}

// @func 0x00142710
Unk_ScriptValue sub_0142710(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1647b94,g_1647b98,false);
    return sub_0142590(&args,true);
}

// @func 0x00142780
Unk_ScriptValue sub_0142780(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto value=args.sub_08119d0(true,g_1520714);
        auto& flags=field<U32>(npcConfig(npc),0);
        flags=(flags&~0x40000u)|(U32(value)<<18);
    }
    return {};
}

// @func 0x00142860
Unk_ScriptValue sub_0142860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1647b98,true);
    auto spawner=args.sub_0812490(g_1647b94,g_1520714);
    if (npc) return Unk_SV(slot<bool>(npc,0x6c0));
    return Unk_SV(spawner && (field<U16>(spawner,0x50)&4));
}

// @func 0x00142910
Unk_ScriptValue sub_0142910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,true);
    return Unk_SV(npc!=nullptr);
}

// @func 0x00142980
Unk_ScriptValue sub_0142980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto handle=sub_0042f50(&args,g_1647b94,g_1520714,false);
    auto p=Unk_ProcessFromHandleUnchecked(handle);
    if (!p) return {};
    auto snap=field<ProcessSnapshot*>(p,0x80);
    if (!snap || !sub_0a73a90(snap)) return Unk_SV(1);
    auto type=sub_00c6a30();
    snap=field<ProcessSnapshot*>(p,0x80);
    if (!snap || !Unk_TypeRecordIsA(field<void*>(snap,8),type)) return Unk_SV(1);
    return Unk_SV(!(field<U8>(snap,0x129)&2));
}

// @func 0x00142a80
Unk_ScriptValue sub_0142a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_00a0820(npc);
    return Unk_SV(result);
}

// @func 0x00142af0
Unk_ScriptValue sub_0142af0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_00ad9b0(npc);
    return Unk_SV(result);
}

// @func 0x00142b60
Unk_ScriptValue sub_0142b60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    U32 skill=args.sub_08119f0(0,g_1520714);
    if (skill>40) args.sub_08118f0("npc-enable-skill takes a skill, not a SID");
    else {
        sub_0276690(field<void*>(npc,0xf10),skill);
        sub_009a520(npc,skill);
    }
    return {};
}

// @func 0x00142c10
Unk_ScriptValue sub_0142c10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    U32 skill=args.sub_08119f0(0,g_1520714);
    if (skill>40) args.sub_08118f0("npc-disable-skill takes a skill, not a SID");
    else {
        sub_0276690(field<void*>(npc,0xf10),skill);
        sub_00a1500(npc,skill);
    }
    return {};
}

// @func 0x00142cc0
Unk_ScriptValue sub_0142cc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    U32 index=args.sub_08119f0(0,g_1520714);
    auto skill=sub_00ac0e0(npc);
    return Unk_SV(skill==sub_0276670(field<void*>(npc,0xf10),index));
}

// @func 0x00142d70
Unk_ScriptValue sub_0142d70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool option=args.sub_08119d0(false,g_1520714);
    if (npc) {
        auto script=sub_00ac0e0(npc);
        if (script && field<U32>(script,0x78)==0xde65c4dd) {
            sub_025d410(script,npc,option);
            return {};
        }
        auto& command=field<Unk_NpcScriptCommand>(npc,0x1120);
        sub_076ec60((Unk_SsAction*)command.m_action);
        BoundFrame target;
        alignas(8) U8 emptyHandle[24];
        sub_00959d0(emptyHandle,nullptr);
        BoundFrame second;
        Unk_SsAction action;
        sub_076e9c0(&action);
        command.m_frame=target;
        command.m_hTarget={};
        command.m_type=command.m_startTick=command.field_1198=command.field_119c=0;
        field<float>(npc,0x11a0)=5;
        command.field_11a4=command.field_11a8=0;
        command.field_11ac=command.field_11b0=command.field_11bc=0;
        command.field_11c0=0;
        field<U64>(npc,0x11d0)=field<U64>(emptyHandle,8);
        field<U32>(npc,0x11d8)=field<U32>(emptyHandle,16);
        field<U64>(npc,0x11e0)=0;
        field<U32>(npc,0x11e8)=0;
        command.field_11f0=command.field_11f4=command.field_11f8=0;
        field<U8>(npc,0x11fc)&=0xa0;
        command.field_1200=command.field_1208=command.field_1210=0;
        command.field_1220=second;
        command.field_1280=0;
        command.field_1284=0;
        field<U8>(npc,0x1290)&=0xe0;
        __builtin_memcpy(command.m_action,&action,sizeof(action));
    }
    return {};
}

// @func 0x00143070
Unk_ScriptValue sub_0143070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto motion=sub_0866ed0(sub_08671d0((Unk_NavCharacter*)npc));
    return Unk_SV(motion==args.sub_08119f0(-1,g_1520714));
}

// @func 0x00143110
Unk_ScriptValue sub_0143110(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_0869360((Unk_NavCharacter*)npc,args.sub_08119f0(0,g_1520714));
    return {};
}

// @func 0x001431a0
Unk_ScriptValue sub_01431a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_0869380((Unk_NavCharacter*)npc,args.sub_08119f0(0,g_1520714));
    return {};
}

// @func 0x00143230
Unk_ScriptValue sub_0143230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    if (Unk_TypeRecordIsA(npc->field_38,&g_15790d0)) {
        auto id=args.sub_0811a90(0,g_1520714);
        sub_00a12e0(npc,id,args.sub_08119f0(-1,g_1520714));
    } else args.sub_08118f0("npc-infected-set-patrol-route: Error npc %s is not an infected",slot<const char*>(npc,0x30));
    return {};
}

// @func 0x00143320
Unk_ScriptValue sub_0143320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_00a1430(npc,args.sub_08119d0(true,g_1520714));
    return {};
}

// @func 0x001433b0
Unk_ScriptValue sub_01433b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (!npc || !id) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    waitForSignal("wait-npc-patrol");
    sub_00dafe0(npc,id,group,track?trackIndex(track):-1,group!=nullptr);
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x001434b0
Unk_ScriptValue sub_01434b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (!npc || !id) return {};
    if (!g_15dee08[0x32]) {
        args.sub_08118f0("net-npc-patrol called on %s, when net is not active!",slot<const char*>(npc,0x30));
        return {};
    }
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    sub_00dafe0(npc,id,group,field<I16>(field<void*>(track,0x18),4),false);
    return {};
}

// @func 0x001435b0
Unk_ScriptValue sub_01435b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (!npc || !id) return {};
    sub_00a1430(npc,true);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    waitForSignal("wait-npc-patrol-search");
    sub_00dafe0(npc,id,group,field<I16>(field<void*>(track,0x18),4),true);
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x001436b0
Unk_ScriptValue sub_01436b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_00a14a0(npc);
    return Unk_SV(result);
}

// @func 0x00143720
Unk_ScriptValue sub_0143720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto dest=args.sub_0811b90(g_1520710,g_1520714);
    auto mode=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    float delay=args.NextFloat(0,g_1520714);
    if (!npc) args.sub_08118f0("wait-npc-scavenge failed - NPC not found!\n");
    else if (!dest) args.sub_08118f0("wait-npc-scavenge failed - No dest bound frame\n");
    else {
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        if (group) waitForSignal("wait-npc-scavenge");
        sub_00db010(npc,dest,mode,group,track?trackIndex(track):-1,group!=nullptr,delay);
        if (group) sub_0bbd5a0(argv);
    }
    return {};
}

// @func 0x00143880
Unk_ScriptValue sub_0143880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        I32 emotion=args.sub_08119f0(1,g_1520714);
        sub_009aee0(npc,emotion,args.NextFloat(0,g_1520714));
    }
    return {};
}

// @func 0x00143930
Unk_ScriptValue sub_0143930(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        bool flag=args.sub_08119d0(false,g_1520714);
        auto& word=field<U32>(npc,0x144);
        word=(word&~2u)|(U32(flag)<<1);
    }
    return {};
}

// @func 0x001439c0
Unk_ScriptValue sub_01439c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        bool flag=args.sub_08119d0(true,g_1520714);
        auto& word=field<U16>(npc,0x5f0);
        word=(word&~8u)|(U16(flag)<<3);
    }
    return {};
}

// @func 0x00143a60
Unk_ScriptValue sub_0143a60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        float distance=args.NextFloat(2,g_1520714);
        sub_089e340(sub_08681a0(npc),distance);
    }
    return {};
}

// @func 0x00143b00
Unk_ScriptValue sub_0143b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) slot<void>(npc,0xde0);
    return {};
}

// @func 0x00143b70
Unk_ScriptValue sub_0143b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) slot<void>(npc,0xde8);
    return {};
}

// @func 0x00143be0
Unk_ScriptValue sub_0143be0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    if (auto p=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714))
        if (auto mesh=sub_089a690(g_1520860,*p,g_1133080)) sub_0884290(mesh);
    return {};
}

// @func 0x00143c70
Unk_ScriptValue sub_0143c70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_08721b0(npc,args.sub_08119d0(true,g_1520714)?2:-1,2);
    return {};
}

// @func 0x00143d10
Unk_ScriptValue sub_0143d10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_08721b0(npc,args.sub_08119d0(true,g_1520714)?0:-1,2);
    return {};
}

// @func 0x00143db0
Unk_ScriptValue sub_0143db0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_086a100(npc,args.sub_08119d0(true,g_1520714));
    return {};
}

// @func 0x00143e40
Unk_ScriptValue sub_0143e40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto region=args.sub_0811bf0(g_1520710,g_1520714);
    if (!region) return {};
    Unk_NpcManagerAccessB access;
    sub_00cff90(access.m_pMgr,npc,id,region);
    return {};
}

// @func 0x00143f50
Unk_ScriptValue sub_0143f50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto marker=args.sub_0812490(g_1520710,g_1520714);
    float radius=args.NextFloat(1,g_1520714);
    if (!marker) return {};
    Unk_NpcManagerAccessB access;
    sub_00d0030(access.m_pMgr,npc,id,marker,radius);
    return {};
}

// @func 0x00144080
Unk_ScriptValue sub_0144080(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    Unk_NpcManagerAccessB access;
    sub_00d0950(access.m_pMgr,npc,id,true);
    return {};
}

// @func 0x00144170
Unk_ScriptValue sub_0144170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    Unk_NpcManagerAccessB access;
    sub_00d0300(access.m_pMgr,npc,id);
    return {};
}

// @func 0x00144260
Unk_ScriptValue sub_0144260(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto marker=args.sub_0812490(g_1520710,g_1520714);
    float radius=args.NextFloat(1,g_1520714);
    if (!marker) return {};
    Unk_NpcManagerAccessB access;
    sub_00d00e0(access.m_pMgr,npc,id,sub_0796fb0(marker),radius);
    return {};
}

// @func 0x001443b0
Unk_ScriptValue sub_01443b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    if (npc) {
        auto pos=sub_0860320(sub_00b8630(npc)).GetLocatorWs().m_pos;
        auto p=allocScriptPoint();
        *p=pos;
        if (args.sub_0811990(p)) return Unk_SVPtr(p);
    }
    return Unk_SVPtr(&g_157ba90);
}

// @func 0x00144490
Unk_ScriptValue sub_0144490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    if (npc) {
        Unk_Vec4 pos(_mm_setzero_ps());
        bool found=sub_009c780(npc,&pos);
        auto p=allocScriptPoint();
        *p=found ? pos : npc->m_boundFrame.GetLocatorWs().m_pos;
        if (args.sub_0811990(p)) return Unk_SVPtr(p);
    }
    return Unk_SVPtr(&g_157ba90);
}

// @func 0x00144580
Unk_ScriptValue sub_0144580(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    U32 id=args.sub_0811a90(0,g_1520714);
    if (npc && id) {
        auto search=field<void*>(npc,0xeb8);
        if (search) {
            if (auto body=sub_01f6860(search,id)) {
                auto p=allocScriptPoint();
                *p=field<Unk_Vec4>(body,0x10);
                if (args.sub_0811990(p)) return Unk_SVPtr(p);
            }
        }
    }
    return Unk_SVPtr(&g_157ba90);
}

// @func 0x00144660
Unk_ScriptValue sub_0144660(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,6);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto speaker=sub_00431f0(&args,g_1647b94,g_1520714,false);
    U32 a=args.NextStringId(g_1520710,g_1520714);
    U32 b=args.NextStringId(g_1520710,g_1520714);
    U32 c=args.NextStringId(g_1520710,g_1520714);
    U32 d=args.NextStringId(g_1520710,g_1520714);
    if (npc && speaker && a && b && c && d) {
        auto basis=npc->m_boundFrame.GetLocatorWs();
        auto pos=speaker->m_boundFrame.GetLocatorWs().m_pos;
        auto delta=UnkQ_InvRotate(basis.m_rot.m,pos.m-basis.m_pos.m);
        auto def=sub_06be9d0(sub_00bf460((Process*)npc));
        U32 kind=def ? field<U32>((void*)def,0xc)-2 : U32(-2);
        bool alternate=kind<10 && (0x207u>>kind & 1);
        if (_mm_cvtss_f32(delta)>0) return Unk_SV(alternate ? c : a);
        return Unk_SV(alternate ? d : b);
    }
    return {};
}

// World position of a bound frame.  Its Locator temporary sits above the caller's locals in
// 0x14a3d0 (an inlined helper's slot) [V rbp-0x40].
static inline Unk_Vec4 Unk_FramePosWs(BoundFrame* pFrame)
{
    return pFrame->GetLocatorWs().m_pos;
}

// Age of the entity's latest stamp.  Its stamp temporary sits above the caller's locals in
// 0x1448a0 (an inlined helper's slot) [V rbp-0x30].
static inline Unk_AiFrame Unk_EntityLatestAge(const Unk_AiEntity* pEntity)
{
    return sub_020c9f0(pEntity, sub_020b3c0(pEntity, -1));
}

// @func 0x001448a0
Unk_ScriptValue sub_01448a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc) {
        if (auto entity=sub_021cc50(field<void*>(npc,0xf40),id))
            return Unk_SVFloat(Unk_EntityLatestAge(entity).m_value/300.0f);
    }
    return Unk_SVFloat(-1);
}

// @func 0x00144980
Unk_ScriptValue sub_0144980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto zone=sub_00b8630(npc);
        float radius=sub_0860940(zone);
        auto center=sub_0860320(zone).GetLocatorWs().m_pos;
        auto delta=center.m-center.m;
        auto sq=delta*delta;
        float diameter=radius+radius;
        if (diameter*diameter>=sq[0]+sq[1]+sq[2]) {
            float distance=sub_0104ae0(0,radius);
            float angle=sub_0104ae0(-3.14159265f,3.14159265f);
            float x=sub_1085fb0(angle,0,0)*distance;
            float z=sub_1085fb0(angle,1,0)*distance;
            auto p=allocScriptPoint();
            p->m=center.m+_mm_setr_ps(x,0,z,0);
            if (args.sub_0811990(p)) return Unk_SVPtr(p);
        }
    }
    return Unk_SVPtr(&g_157ba90);
}

// @func 0x00144b50
Unk_ScriptValue sub_0144b50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    sub_00ac0e0(npc);
    return {};
}

// @func 0x00144bc0
Unk_ScriptValue sub_0144bc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    sub_00ac0e0(npc);
    return {};
}

// @func 0x00144c30
Unk_ScriptValue sub_0144c30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=1;   // Q14: the result is defaulted before the tests, as the original sets it first
    if (npc && !slot<bool>(npc,0x6c0)) result=sub_009cde0(npc);
    return Unk_SV(result);
}

// @func 0x00144cd0
Unk_ScriptValue sub_0144cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    NpcIdGroup friends(args),present(args);
    auto findNpc=[](U32 id) -> Character* {
        Process* obj;
        if (auto spawner=sub_07a0730(g_1524a70.field_48,id)) {
            auto h=field<Unk_ProcessHandle>(spawner,0x30);
            obj=Unk_ProcessFromHandle(h);
        } else obj=sub_0a7a3d0(&g_1769bb0,id);
        return obj && npcHasType(obj,g_156feb0) ? (Character*)obj : nullptr;
    };
    Character *missing[8],*shared[8];
    I32 missingCount=0,sharedCount=0;
    for (U32 i=0;i<npcGroupCount(&friends);i++) {
        auto candidate=findNpc(npcGroupGet(&friends,i));
        if (candidate) missing[missingCount++]=candidate;
        for (U32 j=0;j<npcGroupCount(&present);j++) {
            if (npcGroupGet(&friends,i)!=npcGroupGet(&present,j)) continue;
            if (auto common=findNpc(npcGroupGet(&present,j))) shared[sharedCount++]=common;
            if (candidate) --missingCount;
            break;
        }
    }
    if (!sharedCount || U32(sharedCount)==npcGroupCount(&friends) || missingCount<=0) return {};
    float best=FLT_MAX;
    Character* nearest=nullptr;
    for (I32 i=0;i<missingCount;i++) {
        for (I32 j=0;j<sharedCount;j++) {
            auto pos=missing[i]->m_boundFrame.GetLocatorWs().m_pos;
            auto delta=pos.m-shared[j]->m_boundFrame.GetLocatorWs().m_pos.m;
            auto sq=delta*delta;
            float d2=sq[0]+sq[1]+sq[2];
            if (d2<best) {
                nearest=shared[j];
                best=d2;
            }
        }
    }
    if (nearest) {
        for (I32 i=0;i<missingCount;i++) sub_00a4880(missing[i],nearest);
    }
    return {};
}

// @func 0x001451e0
Unk_ScriptValue sub_01451e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=slot<bool>(npc,0xd20);
    return Unk_SV(result);
}

// @func 0x00145260
Unk_ScriptValue sub_0145260(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_009c740(npc)!=nullptr;
    return Unk_SV(result);
}

// @func 0x001452e0
Unk_ScriptValue sub_01452e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    I32 ticks;
    sub_00b1660(&ticks,npc);
    return Unk_SVFloat(ticks/300.f);
}

// @func 0x00145370
Unk_ScriptValue sub_0145370(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto info=sub_09f9630(anim(npc));
        field<float>(info,0xa4)=args.NextFloat(1,g_1520714);
    }
    return {};
}

// @func 0x00145410
Unk_ScriptValue sub_0145410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto method=args.sub_08119f0(0,g_1520714);
    if (!sub_00d01b0(Unk_NpcManagerAccessB().m_pMgr,npc,id,method))
        args.sub_08118f0("Failed to set non-static zone update method because zone is region.");
    return {};
}

// @func 0x00145520
Unk_ScriptValue sub_0145520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    float radius=args.NextFloat(5,g_1520714);
    if (!obj) return {};
    Unk_NpcManagerAccessB access;
    sub_00d0240(access.m_pMgr,npc,id,{obj->m_pHandle,obj->field_8c},radius);
    return {};
}

// @func 0x00145660
Unk_ScriptValue sub_0145660(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    if (npc && spawner) {
        auto handle=field<Unk_ProcessHandle>(spawner,0x30);
        auto obj=Unk_ProcessFromHandle(handle);
        Unk_BoxedValue target;
        sub_0becb20((BoxedValue*)&target,npcHandle(obj));
        npcMessage(npc,0xb53b97e0,target);
    }
    return {};
}

// @func 0x00145810
Unk_ScriptValue sub_0145810(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) npcMessage(npc,0x0a57d935);
    return {};
}

// @func 0x00145900
Unk_ScriptValue sub_0145900(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) npcMessage(npc,0x4fd2ff53);
    return {};
}

// @func 0x001459f0
Unk_ScriptValue sub_01459f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool value=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U32>(npcConfig(npc),0);
        flags=(flags&~0x80u)|(U32(value)<<7);
    }
    return {};
}

// @func 0x00145ad0
Unk_ScriptValue sub_0145ad0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc)
        npc->vf_3b8(sub_0062a50());
    return {};
}

// @func 0x00145b50
Unk_ScriptValue DcNpcMakeOthersAwareOf(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"false",NPC_SCRIPT_FILE,"DcNpcMakeOthersAwareOf",0x8d8);
    return {};
}

// @func 0x00145b90
Unk_ScriptValue sub_0145b90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool flag=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U8>(npcConfig(npc),0x28);
        flags=(flags&~2u)|(!flag<<1);
    }
    return {};
}

// @func 0x00145c70
Unk_ScriptValue sub_0145c70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float scale=args.NextFloat(1,g_1520714);
    if (npc) field<float>(npcConfig(npc),0x2c)=scale;
    return {};
}

// @func 0x00145d50
bool sub_0145d50(const Unk_Vec4* from,const Unk_Vec4* target,U32 id,U32 type)
{
    auto entry=sub_06be9d0(id);
    if (!entry) return false;
    auto config=field<void*>((void*)entry,0x80);
    U32 settings=config?field<U32>(config,0x10):id;
    Locator pose;
    pose.m_pos=*from;
    pose.m_rot.m=_mm_setr_ps(0,0,0,1);
    auto delta=from->m-target->m;
    auto d2=UnkV_Dot3(delta,delta);
    auto dist=_mm_and_ps(_mm_cmple_ps(_mm_set1_ps(FLT_MIN),d2),d2*UnkV_RsqrtNR(d2));
    float value=_mm_cvtss_f32(dist)*.125f*6.f;
    float speed=!(value<=16)?16:value<8?8:value;
    Unk_Vec4 zero=_mm_setzero_ps();
    sub_067afe0(type,nullptr,&pose,target,&zero,settings,id,speed);
    return true;
}

// @func 0x00145e80
Unk_ScriptValue sub_0145e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto from=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    auto target=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (from && target) sub_0145d50(from,target,id,0x7d517dd5);
    return {};
}

// @func 0x00146030
Unk_ScriptValue sub_0146030(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc) {
        Process* player = g_1524a70.field_00->vf_60(0);
        if (player) {
            BoundFrame& frame = field<BoundFrame>(player, 0xd0);
            __m128 pos = frame.GetLocatorWs().m_pos.m;
            __m128 from = npc->m_boundFrame.GetLocatorWs().m_pos.m;
            // A second frame read and an unguarded normalization in the image.
            __m128 delta = _mm_sub_ps(from, frame.GetLocatorWs().m_pos.m);
            __m128 inv = UnkV_RsqrtNR(UnkV_Dot3(delta, delta));
            Unk_Vec4 target(_mm_add_ps(_mm_mul_ps(delta, inv), pos));
            sub_00a3fb0(npc, &target, false);
        }
    }
    return {};
}

// @func 0x00146190
Unk_ScriptValue sub_0146190(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc) return {};
    if (obj && sub_0bebb00(obj->field_38,0xdc984a89)) {
        field<Unk_ProcessHandle>(npc,0x1090)=Unk_ProcessHandle{obj->m_pHandle,obj->field_8c};
    }
    return {};
}

// @func 0x00146240
Unk_ScriptValue sub_0146240(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc) return {};
    if (obj && sub_0bebb00(obj->field_38,0xc3792632)) {
        field<Unk_ProcessHandle>(npc,0x1070)=Unk_ProcessHandle{obj->m_pHandle,obj->field_8c};
    } else {
        field<Unk_ProcessHandleRec*>(npc,0x1070)=nullptr;
        field<U32>(npc,0x1078)=0;
        auto ctrl=field<void*>(field<void*>(npc,0x610),8);
        slot<void>(field<void*>(ctrl,0x48),0x20);
    }
    return {};
}

// @func 0x00146320
Unk_ScriptValue sub_0146320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc) return {};
    if (obj && sub_0bebb00(obj->field_38,0xac6f8fdd)) {
        field<Unk_ProcessHandle>(npc,0x1080)=Unk_ProcessHandle{obj->m_pHandle,obj->field_8c};
    }
    return {};
}

// @func 0x001463d0
Unk_ScriptValue sub_01463d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto point=args.sub_0811b90(g_1520710,g_1520714);
    if (!point) return {};
    Unk_NpcManagerAccessB access;
    sub_00d09e0(access.m_pMgr,npc,id,point);
    return {};
}

// @func 0x001464e0
Unk_ScriptValue sub_01464e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    Unk_NpcManagerAccessB access;
    sub_00d0af0(access.m_pMgr,npc,id);
    return {};
}

// @func 0x001465d0
Unk_ScriptValue sub_01465d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) field<U32>(npc,0xfa0)=args.sub_0811a90(0,g_1520714);
    return {};
}

// @func 0x00146650
Unk_ScriptValue sub_0146650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return npc?Unk_SVFloat((now(npc)-field<I32>(npc,0xf9c))/300.f):Unk_SV(0);
}

// @func 0x001466e0
Unk_ScriptValue sub_01466e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1647b98,true);
    auto obj=args.sub_0812890(g_1520710,g_1647b98);
    if (npc && obj) {
        auto threats=sub_021de90(field<void*>(npc,0xf40));
        for (I32 i=0;i<threats->sub_01ffbd0();i++) {
            auto entity=threats->GetThreat(i);
            if (!entity) continue;
            auto& handle=entity->field_38;
            if (Unk_ProcessFromHandle(handle) &&
                Unk_ProcessFromHandle(handle)==obj) return Unk_SV(1);
        }
    }
    return {};
}

// @func 0x001468f0
Unk_ScriptValue sub_01468f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    auto option=args.sub_0811b70(nullptr,g_1520714);
    if (target) {
        Unk_NpcManagerAccessB access;
        sub_00d10e0(access.m_pMgr,npc,id,target,nullptr,true,true,option);
    }
    return {};
}

// @func 0x00146a30
Unk_ScriptValue sub_0146a30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    auto option=args.sub_0811b70(nullptr,g_1520714);
    if (target) {
        Unk_NpcManagerAccessB access;
        sub_00d10e0(access.m_pMgr,npc,id,target,nullptr,true,false,option);
    }
    return {};
}

// @func 0x00146b70
Unk_ScriptValue sub_0146b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    auto point=args.sub_0811b90(g_1520710,g_1520714);
    auto option=args.sub_0811b70(nullptr,g_1520714);
    if (target && point) {
        Unk_NpcManagerAccessB access;
        sub_00d10e0(access.m_pMgr,npc,id,target,(const Unk_Vec4*)point,1,true,option);
    }
    return {};
}

// @func 0x00146cd0
Unk_ScriptValue sub_0146cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto knowledge=field<void*>(npc,0xf40);
        if (auto target=sub_021ce40(knowledge)) sub_021d450(knowledge,field<U32>(target,0x20));
    }
    return {};
}

// @func 0x00146d50
Unk_ScriptValue sub_0146d50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_08127e0(0xcde4b742,g_1520710,g_1520714);
    auto option=args.sub_0811b70(nullptr,g_1520714);
    if (npc && target) {
        Unk_NpcManagerAccessB access;
        sub_00d10e0(access.m_pMgr,npc,0,target,nullptr,false,true,option);
    }
    return {};
}

// @func 0x00146e70
Unk_ScriptValue sub_0146e70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto point=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    args.NextFloat(5,g_1520714);
    auto target=args.sub_08127e0(0xcde4b742,g_1520710,g_1520714);
    bool option=args.sub_08119d0(false,g_1520714);
    float duration=args.NextFloat(15,g_1520714);
    auto supplied=(const NpcSearchParams*)args.sub_0811b70(nullptr,g_1520714);
    NpcSearchParams params;
    if (supplied) params=*supplied;
    params.mode=0;
    params.option=option;
    params.duration=duration;
    if (point && npc && target) {
        Unk_NpcManagerAccessB access;
        sub_00d10e0(access.m_pMgr,npc,0,target,point,0,1,&params);
    }
    return {};
}

// @func 0x00147070
Unk_ScriptValue sub_0147070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 zoneId=args.sub_0811bf0(g_1520710,g_1520714);
    Unk_NpcManagerAccessB access;
    if (zoneId && zoneId!=0xcde4b742) {
        if (!sub_07a0120(g_1524a70.field_48,zoneId)) return {};
        sub_00cff90(access.m_pMgr,npc,id,zoneId);
    }
    auto player=slot<Process*>(g_1524a70.field_00,0x60,0);
    if (npc && player) {
        auto zone=sub_00b8630(npc);
        auto center=sub_0860320(zone).GetLocatorWs().m_pos;
        if (((Unk_RegionHandle*)zone)->sub_0808340()) {
            NpcSearchParams params;
            params.radius=sub_0860940(zone);
            params.mode=1;
            sub_00d10e0(access.m_pMgr,npc,0,player,&center,0,1,&params);
        } else sub_0776d40(&g_1642b90,"%s call 'npc-search-zone', but he is not assigned to any zone/region, it won't work\n",slot<const char*>(npc,0x30));
    }
    return {};
}

// @func 0x00147290
Unk_ScriptValue sub_0147290(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool flag=args.sub_08119d0(true,g_1520714);
    if (npc) if (auto info=field<void*>(field<void*>(npc,0xf40),0x118)) {
        auto& flags=field<U8>(info,6);
        flags=(flags&~2u)|(U32(flag)<<1);
    }
    return {};
}

// @func 0x00147350
Unk_ScriptValue sub_0147350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc || !obj) return {};
    auto knowledge=field<void*>(npc,0xf40);
    if (!knowledge) return {};
    auto entity=sub_021cab0(knowledge,{obj->m_pHandle,obj->field_8c});
    if (!entity) return {};
    Unk_AiFrame limit;
    limit.m_value=g_157ba88;
    return Unk_SV(sub_020d0c0(entity,2,limit));
}

// @func 0x00147420
Unk_ScriptValue sub_0147420(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto knowledge=field<void*>(npc,0xf40);
    if (!knowledge) return {};
    auto entity=sub_021ce40(knowledge);
    if (!entity) return {};
    Unk_AiFrame limit;
    limit.m_value=g_157ba88;
    return Unk_SV(sub_020d0c0(entity,2,limit));
}

// @func 0x001474c0
Unk_ScriptValue sub_01474c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    args.sub_0812890(g_1647b94,g_1520714);
    args.sub_08118f0("(npc-has-confirmed-status?) is DEPRECATED for the new T1 perception system\n");
    return {};
}

// @func 0x00147550
Unk_ScriptValue sub_0147550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    int index=args.sub_08119f0(0,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    auto resolved=sub_008edf0(index);
    if (npc) {
        auto c=(Unk_NavCharacter*)npc;
        sub_08684c0(c,resolved);
        if (flag) sub_086a250(c,resolved,-1);
        else sub_086a1d0(npc,resolved,-1);
        sub_00c22e0(npc,resolved);
    } else sub_00d08f0(Unk_NpcManagerAccessB().m_pMgr,id,resolved,flag);
    return {};
}

// @func 0x001476b0
Unk_ScriptValue sub_01476b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc?sub_008ee00(sub_08682a0((Unk_NavCharacter*)npc)):0);
}

// @func 0x00147730
Unk_ScriptValue sub_0147730(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto entry=sub_00cfee0(Unk_NpcManagerAccessB().m_pMgr,id);
    return Unk_SV(entry && !(field<U8>(entry,0x44)&1));
}

// @func 0x00147800
Unk_ScriptValue sub_0147800(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=args.sub_0811b90(g_1520710,g_1520714);
    if (npc && frame) {
        slot<void>(npc,0x9f0,frame);
        auto pos=npc->m_boundFrame.GetLocatorWs().m_pos;
        auto dir=forward(npc->m_boundFrame.GetLocatorWs().m_rot.m);
        pos.m+=dir*_mm_set1_ps(100);
        sub_086b4c0(npc,"",0,"",&pos,0);
    }
    return Unk_SV(1);
}

// @func 0x00147970
Unk_ScriptValue sub_0147970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=0;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("npc-move-to-dynamic-speed: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("npc-move-to-dynamic-speed: Called with invalid motion type settings\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x00147ae0
static Unk_ScriptValue sub_0147ae0(ScriptArgIterator* args,Character* npc,Unk_MoveRequest* p)
{
    if (!npc || !p->dest) return Unk_SV(1);
    auto speed=sub_0866ec0(p->speed);
    auto end=sub_0866ee0(p->end);
    bool keep=p->end==1;
    auto pos=p->dest->GetLocatorWs().m_pos;
    sub_0776450(&g_1642b90,1,"npc-move-to (%g,%g,%g) [%s, %s]",pos.m[0],pos.m[1],pos.m[2],
                sub_0866f00(speed),end==0?"stop":end==1?"continue":"unknown");
    sub_0866f00(speed);
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if ((p->flags&1) && (!instance || !group || !track))
        args->sub_08118f0("wait-npc-move-to: Called outside script context -- will not wait\n");
    if (!sub_08727e0((Unk_NavCharacter*)npc,&pos,-1)) {
        args->sub_08118f0("wait-npc-move-to: Npc '%s' told to move off the nav mesh/map! (%g,%g,%g)\n",
                          slot<const char*>(npc,0x30),pos.m[0],pos.m[1],pos.m[2]);
        return {};
    }
    auto info=sub_0869610(npc);
    float threshold=p->threshold>=0?p->threshold:field<float>(info,0x50);
    if (p->dynamic) {
        RECON_ASSERTF(!(p->flags&2),"!params.m_bInSearch",NPC_SCRIPT_FILE,"DcNpcMoveToInternal",0xb9b,
                      "No idea how you got here, but move to in search with dynamic motion type hasn't been implemented");
        sub_00db090(npc,p->dest,p->plane,p->flags&4,p->dynamic,end,p->follower,keep,
                    group,trackIndex(track),p->flags&1,threshold);
    } else if (p->flags&2) {
        sub_00db480(npc,p->dest,speed,speed,end,keep,group,trackIndex(track),p->flags&1,threshold);
    } else {
        sub_00db1c0(npc,p->dest,speed,speed,end,keep,0,group,trackIndex(track),p->flags&1,threshold,0);
    }
    if (track && group && instance && (p->flags&1)) {
        waitForSignal("npc-move-to");
        sub_0bbd5a0(args->m_argv);
    }
    return Unk_SV(1);
}

// @func 0x00147ec0
Unk_ScriptValue sub_0147ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=1;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("wait-npc-move-to-dynamic-speed: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("wait-npc-move-to-dynamic-speed: Called with invalid motion type settings\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x00148030
Unk_ScriptValue sub_0148030(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.plane=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=0;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("npc-move-to-dynamic-speed-plane: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("npc-move-to-dynamic-speed-plane: Called with invalid motion type settings\n");
    else if (!p.plane)
        args.sub_08118f0("npc-move-to-dynamic-speed-plane: Called with invalid plane orient bound frame\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x001481d0
Unk_ScriptValue sub_01481d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.plane=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=1;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("wait-npc-move-to-dynamic-speed-plane: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("wait-npc-move-to-dynamic-speed-plane: Called with invalid motion type settings\n");
    else if (!p.plane)
        args.sub_08118f0("wait-npc-move-to-dynamic-speed-plane: Called with invalid plane orient bound frame\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x00148370
Unk_ScriptValue sub_0148370(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=4;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("npc-move-to-dynamic-speed-goal: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("npc-move-to-dynamic-speed-goal: Called with invalid motion type settings\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x001484e0
Unk_ScriptValue sub_01484e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.dynamic=args.sub_0811a90(0,g_1520714);
    auto follower=(Process*)args.sub_0812940(g_1520710,g_1520714);
    if (follower) {
        // Q14: both handle fields are read before either is stored, as in the original
        auto rec=follower->m_pHandle;
        U32 id=follower->field_8c;
        p.follower.m_pRec=rec; p.follower.m_id=id;
    } else { p.follower.m_pRec=nullptr; p.follower.m_id=0; }
    p.flags=5;
    if (!Unk_ProcessFromHandleUnchecked(p.follower))
        args.sub_08118f0("wait-npc-move-to-dynamic-speed-goal: Called with invalid follower\n");
    else if (!p.dynamic)
        args.sub_08118f0("wait-npc-move-to-dynamic-speed-goal: Called with invalid motion type settings\n");
    else return sub_0147ae0(&args,npc,&p);
    return {};
}

// @func 0x00148650
Unk_ScriptValue sub_0148650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.speed=args.sub_08119f0(1,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.flags=0;
    p.threshold=args.NextFloat(-1,g_1520714);
    return sub_0147ae0(&args,npc,&p);
}

// @func 0x00148750
Unk_ScriptValue sub_0148750(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    field<U32>(g_15761d0,0x28c)=args.NextStringId(g_1520710,g_1520714);
    return {};
}

// @func 0x001487c0
Unk_ScriptValue sub_01487c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float timeout=args.NextFloat(100000,g_1520714);
    if (!npc) return {};
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    sub_00db170(npc,group,trackIndex(track),true,timeout);
    if (instance && group && track) {
        waitForSignal("wait-npc");
        sub_0bbd5a0(args.m_argv);
    }
    return {};
}

// @func 0x001488e0
Unk_ScriptValue sub_01488e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.speed=args.sub_08119f0(1,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.flags=1;
    p.threshold=args.NextFloat(-1,g_1520714);
    return sub_0147ae0(&args,npc,&p);
}

// @func 0x001489e0
Unk_ScriptValue sub_01489e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.speed=args.sub_08119f0(1,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.flags=2;
    return sub_0147ae0(&args,npc,&p);
}

// @func 0x00148ad0
Unk_ScriptValue sub_0148ad0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_MoveRequest p;
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    p.dest=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    p.speed=args.sub_08119f0(1,g_1520714);
    p.end=args.sub_08119f0(0,g_1520714);
    p.flags=3;
    return sub_0147ae0(&args,npc,&p);
}

// @func 0x00148bc0
Unk_ScriptValue sub_0148bc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc) {
        auto* group = sub_0762560(sub_0761c10(), -1);
        void* track = sub_0762610(sub_0761c10(), -1);
        sub_00db6c0(npc, group, trackIndex(track), false);
    }
    return {};
}

// @func 0x00148c70
Unk_ScriptValue sub_0148c70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (npc) {
        auto* group = sub_0762560(sub_0761c10(), -1);
        void* track = sub_0762610(sub_0761c10(), -1);
        auto* instance = sub_07624b0(sub_0761c10(), -1);
        sub_00db6c0(npc, group, trackIndex(track), true);
        if (track && group && instance) {
            waitForSignal("npc-move-to-player");
            sub_0bbd5a0(args.m_argv);
        }
    }
    return {};
}

// @func 0x00148d70
Unk_ScriptValue sub_0148d70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    U32 id = args.sub_0811a90(0, g_1520714);
    if (npc && id) {
        U32 count = args.sub_0811a10(1, g_1520714);
        bool flag = args.sub_08119d0(false, g_1520714);
        auto* group = sub_0762560(sub_0761c10(), -1);
        void* track = sub_0762610(sub_0761c10(), -1);
        sub_00db660(npc, id, count, flag, group, trackIndex(track), false);
    }
    return {};
}

// @func 0x00148e80
Unk_ScriptValue sub_0148e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    U32 id = args.sub_0811a90(0, g_1520714);
    if (npc && id) {
        U32 count = args.sub_0811a10(1, g_1520714);
        bool flag = args.sub_08119d0(false, g_1520714);
        auto* group = sub_0762560(sub_0761c10(), -1);
        void* track = sub_0762610(sub_0761c10(), -1);
        auto* instance = sub_07624b0(sub_0761c10(), -1);
        sub_00db660(npc, id, count, flag, group, trackIndex(track), true);
        if (track && group && instance) {
            waitForSignal("npc-give-player");
            sub_0bbd5a0(args.m_argv);
        }
    }
    return {};
}

// @func 0x00148fd0
Unk_ScriptValue sub_0148fd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    return sub_0149030(argc,argv,self,false,false);
}

// @func 0x00149030
static Unk_ScriptValue sub_0149030(int argc,Unk_ScriptValue* argv,const void* self,bool wait,bool search)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto spawner=args.sub_0812490(g_1520710,g_1520714);
    int raw=args.sub_08119f0(1,g_1520714);
    int mode=args.sub_08119f0(0,g_1520714);
    auto speed=sub_0866ec0(raw);
    auto end=sub_0866ee0(mode);
    if (!npc || !spawner) return Unk_SV(1);
    sub_0776450(&g_1642b90,1,"npc-move-to-spawner '%s' [%s, %s]",field<const char*>(spawner,0x20),
                sub_0866f00(speed),end==0?"stop":end==1?"continue":"unknown");
    sub_0866f00(speed);
    float threshold=0;
    auto attr=sub_079ea80(field<Unk_EntityDbTable*>(spawner,0x68),0xa28a0aec);
    float value=attr?sub_079ebe0(attr,&threshold):0;
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (wait && (!instance || !group || !track))
        args.sub_08118f0("wait-npc-move-to-spawner: Called outside script context -- will not wait\n");
    auto pos=sub_0795d20(spawner).m_pos;
    if (!sub_08727e0((Unk_NavCharacter*)npc,&pos,-1)) {
        args.sub_08118f0("wait-npc-move-to-spawner: Npc '%s' told to move to spawner off the nav mesh/map! (%s)\n",
                         slot<const char*>(npc,0x30),field<const char*>(spawner,0x20));
        return {};
    }
    if (search) sub_00db520(npc,id,speed,end,mode==1,group,trackIndex(track),wait,value);
    else sub_00db280(npc,id,speed,end,mode==1,group,trackIndex(track),wait,value);
    if (wait && instance && group && track) {
        waitForSignal("npc-move-to-spawner");
        sub_0bbd5a0(argv);
    }
    return Unk_SV(1);
}

// @func 0x001493a0
Unk_ScriptValue sub_01493a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    return sub_0149030(argc,argv,self,true,false);
}

// @func 0x00149410
Unk_ScriptValue sub_0149410(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149030(argc,argv,self,false,true);
}

// @func 0x00149490
Unk_ScriptValue sub_0149490(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149030(argc,argv,self,true,true);
}

// @func 0x00149520
Unk_ScriptValue sub_0149520(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149590(&args,false);
}

// @func 0x00149590
static Unk_ScriptValue sub_0149590(ScriptArgIterator* args,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    U32 animId=args->NextStringId(g_1520710,g_1520714);
    U32 objectId=args->NextStringId(g_1520710,g_1520714);
    I32 motion=args->sub_08119f0(1,g_1520714);
    I32 end=args->sub_08119f0(0,g_1520714);
    bool option=args->sub_08119d0(false,g_1520714);
    if (!npc || !animId) return {};
    BoundFrame reference;
    if (auto obj=sub_07cd6c0(sub_0a7a3d0(&g_1769bb0,objectId))) reference=obj->m_boundFrame;
    else if (auto spawner=sub_07a0730(g_1524a70.field_48,objectId)) reference=sub_0796fb0(spawner);
    else {
        args->sub_08118f0("move-to-entry: Unable to find locatable object or spawner '%s' for ap reference \n","");
        return {};
    }
    auto controller=sub_07dcc00(npc);
    auto loc=reference.GetLocatorWs();
    Locator entry;
    if (!sub_09dcc40(controller,animId,&loc,&entry,option)) {
        args->sub_08118f0("move-to-entry: Unable to find entry location from animation '%s' for object '%s'\n","",slot<const char*>(npc,0x30));
        return {};
    }
    BoundFrame frame(entry,reference);
    auto position=frame.GetLocatorWs().m_pos;
    auto type=sub_0866ec0(motion);
    U32 finalType=~0u;
    if (end) {
        auto delta=npc->m_boundFrame.GetLocatorWs().m_pos.m-position.m;
        auto sq=delta*delta;
        float range=field<float>(sub_0869610(npc),0x50);
        if (!(range*range>sq[0]+sq[1]+sq[2])) finalType=U32(end)-1;
    }
    bool keepGoing=finalType<3;
    sub_0776450(&g_1642b90,1,"npc-move-to-entry (%g,%g,%g) [%s, %s]",double(position.m[0]),double(position.m[1]),double(position.m[2]),
                sub_0866f00(type),keepGoing ? "continue" : "stop");
    sub_0866f00(type);
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (wait && (!instance || !group || !track))
        args->sub_08118f0("wait-npc-move-to-entry: Called outside script context -- will not wait\n");
    if (!sub_08727e0((Unk_NavCharacter*)npc,&position,-1)) return {};
    float arrival=field<float>(sub_0869610(npc),0x50);
    sub_00db1c0(npc,&frame,type,keepGoing ? finalType : type,keepGoing,!keepGoing,animId,group,trackIndex(track),wait,arrival,0);
    if (instance && wait && group && track) {
        waitForSignal("npc-move-to-entry");
        sub_0bbd5a0(args->m_argv);
    }
    return Unk_SV(1);
}

// @func 0x00149a60
Unk_ScriptValue sub_0149a60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149590(&args,true);
}

// @func 0x00149ad0
Unk_ScriptValue sub_0149ad0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        sub_0776450(&g_1642b90,1,"npc-stand-and-shoot");
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        sub_00daf50(npc,group,field<I16>(field<void*>(track,0x18),4),false);
        sub_0869fc0(npc,-1);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00149bb0
Unk_ScriptValue sub_0149bb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149c20(&args,false);
}

// @func 0x00149c20
static Unk_ScriptValue sub_0149c20(ScriptArgIterator* args,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto tap=(TraversalActionPack*)args->sub_0812c40(g_1520710,g_1520714);
    auto motion=args->sub_08119f0(1,g_1520714);
    if (!npc || !tap) return {};
    if (field<U32>(tap,8)!=0xac710201) {
        args->sub_08118f0("npc-move-through-tap: %s is not a traversal action pack\n",slot<const char*>(tap,0x30));
        return {};
    }
    auto type=sub_0866ec0(motion);
    if (auto other=slot<TraversalActionPack*>(tap,0x40)) {
        auto distanceSq=[npc](TraversalActionPack* pack) {
            auto pos=npc->m_boundFrame.GetLocatorWs().m_pos;
            auto origin=sub_0878790((Unk_ActionPack*)pack,Unk_Vec4(_mm_setzero_ps()));
            auto delta=origin.GetLocatorWs().m_pos.m-pos.m;
            auto sq=delta*delta;
            return sq[0]+sq[1]+sq[2];
        };
        float otherDist=distanceSq(other);
        if (otherDist<distanceSq(tap)) tap=other;
    }
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (wait && (!instance || !group || !track))
        args->sub_08118f0("wait-npc-move-through-tap: Called outside script context -- will not wait\n");
    BoundFrame frame(field<BoundFrame>(tap,0xd0));
    frame.sub_0a7c000(tap->sub_0891040());
    auto name=slot<const char*>(tap,0x30);
    double x=frame.GetLocatorWs().m_pos.m[0];
    double y=frame.GetLocatorWs().m_pos.m[1];
    double z=frame.GetLocatorWs().m_pos.m[2];
    sub_0776450(&g_1642b90,1,"npc-move-through-tap %s (%g,%g,%g) [%s]",name,x,y,z,sub_0866f00(type));
    sub_00db1c0(npc,&frame,type,type,0,false,0,group,trackIndex(track),wait,0.5f,0);
    if (instance && wait && group && track) {
        waitForSignal("npc-move-to-action-pack");
        sub_0bbd5a0(args->m_argv);
    }
    return Unk_SV(1);
}

// @func 0x0014a030
Unk_ScriptValue sub_014a030(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_0149c20(&args,true);
}

// @func 0x0014a0a0
Unk_ScriptValue sub_014a0a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pack=args.sub_0812c40(g_1520710,g_1520714);
    auto index=args.sub_08119f0(0,g_1520714);
    auto flag=args.sub_08119d0(true,g_1520714);
    if (!npc || !pack) return {};
    sub_00ad680(npc,pack,index,flag,false);
    return Unk_SV(1);
}

// @func 0x0014a170
Unk_ScriptValue sub_014a170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    sub_0776450(&g_1642b90,1,"npc-stop");
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    sub_00daf70(npc,group,track?trackIndex(track):-1,false);
    sub_0869fc0(npc,-1);
    return Unk_SV(1);
}

// @func 0x0014a260
Unk_ScriptValue sub_014a260(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    sub_0776450(&g_1642b90,1,"npc-fire-weapon");
    slot<void>(npc,0xa18,0,0);
    return Unk_SV(1);
}

// @func 0x0014a300
Unk_ScriptValue sub_014a300(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto ctrl=slot<void*>(field<void*>(npc,0x610),0x40);
    if (slot<bool>(ctrl,0x60)) {
        args.sub_08118f0("npc-reload-weapon: Weapon controller is busy, cannot reload\n");
        return {};
    }
    sub_0776450(&g_1642b90,1,"npc-reload-weapon");
    slot<void>(ctrl,0xb0);
    return Unk_SV(1);
}

// @func 0x0014a3d0
Unk_ScriptValue sub_014a3d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    float duration=args.NextFloat(15,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    auto pos=Unk_FramePosWs(target);
    sub_086b4c0(npc,"",0,"",&pos,2);
    return {};
}

// @func 0x0014a4d0
Unk_ScriptValue sub_014a4d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    float duration=args.NextFloat(15,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    I32 ticks=(I32)(delay*300);
    sub_00db710(npc,group,field<I16>(field<void*>(track,0x18),4),true,target,nullptr,&ticks,duration);
    waitForSignal("wait-npc-aim-at");
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014a610
Unk_ScriptValue sub_014a610(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    float duration=args.NextFloat(15,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    auto pos=slot<Locator>(target,0x258,U32(0x3664cf97)).m_pos;
    sub_086b4c0(npc,"",0,"",&pos,2);
    return {};
}

// @func 0x0014a720
Unk_ScriptValue sub_014a720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    float duration=args.NextFloat(15,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    I32 ticks=(I32)(delay*300);
    sub_00db710(npc,group,trackIndex(track),true,nullptr,target,&ticks,duration);
    waitForSignal("wait-npc-aim-at");
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014a860
Unk_ScriptValue sub_014a860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    I32 ticks=(I32)(delay*300);
    sub_00daf00(npc,group,trackIndex(track),target,true,&ticks);
    waitForSignal("wait-npc-surprise");
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014a980
Unk_ScriptValue sub_014a980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    float delay=args.NextFloat(0,g_1520714);
    if (!npc || !target) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    I32 ticks=(I32)(delay*300);
    sub_00daf00(npc,group,trackIndex(track),target,false,&ticks);
    return {};
}

// @func 0x0014aa80
Unk_ScriptValue sub_014aa80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    sub_086b570((Unk_NavCharacter*)npc,2);
    if (field<U32>(npc,0x1190)==16) sub_00db8d0(npc,group,trackIndex(track),false);
    return {};
}

// @func 0x0014ab50
Unk_ScriptValue DcNpcLowerWeapon(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"!\"npc-lower-weapon is deprecated!  Talk to a programmer!\"",NPC_SCRIPT_FILE,"DcNpcLowerWeapon",0x1108);
    return {};
}

// @func 0x0014ab90
Unk_ScriptValue sub_014ab90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float factor=args.NextFloat(1,g_1520714);
    if (npc) sub_00a11e0(npc,factor);
    return {};
}

// @func 0x0014ac20
Unk_ScriptValue sub_014ac20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float factor=args.NextFloat(1,g_1520714);
    if (npc) sub_00a11f0(npc,factor);
    return {};
}

// @func 0x0014acb0
Unk_ScriptValue sub_014acb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto point=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    float radius=args.NextFloat(0,g_1520714);
    if (npc && point) {
        Unk_Vec4 area=_mm_blend_ps(point->m,_mm_set1_ps(radius),8);
        sub_00b15c0(npc,&area);
    }
    return {};
}

// @func 0x0014ad70
Unk_ScriptValue sub_014ad70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    args.sub_0811b90(g_1520710,g_1520714);
    if (npc) sub_00b1560(npc);
    return {};
}

// @func 0x0014ae00
Unk_ScriptValue sub_014ae00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (npc && frame) {
        auto pos=frame->GetLocatorWs().m_pos;
        auto parent=npc->m_boundFrame.GetParentSpace();
        auto delta=pos.m-parent->m_pos.m;
        auto rot=parent->m_rot.m;
        auto nav=sub_08681a0(npc);
        if (!nav) return Unk_SV(1);
        Unk_Vec4 local(UnkQ_InvRotate(rot,delta));
        return Unk_SV(nav->sub_089f900(local));
    }
    return {};
}

// @func 0x0014af70
Unk_ScriptValue sub_014af70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    NpcIdGroup group(args);
    Unk_NpcManagerAccess2 access;
    I32 alive=0;
    if (npcValidGroup(&group)) {
        U32 count=npcGroupCount(&group);
        for (U32 i=0;i<count;i++) {
            U32 id=npcGroupGet(&group,i);
            auto h=sub_00d2090(access.m_pMgr,id);
            auto p=h.m_pRec && h.m_id ? field<Process*>(h.m_pRec,8) : nullptr;
            if (p && p->field_8c==h.m_id) {
                sub_0a73a90(field<ProcessSnapshot*>(p,0x80));
                auto type=(void*)sub_00c6a30();
                auto snapshot=field<void*>(p,0x80);
                U32 bit=field<U32>(type,0x14);
                if (!(field<U64>(field<void*>(snapshot,8),0x20+8*(bit>>6))&(U64(1)<<(bit&63)))) snapshot=nullptr;
                if (!(field<U8>(snapshot,0x129)&2)) {
                    ++alive;
                    continue;
                }
            }
            alive+=sub_00d4e50(access.m_pMgr,id,false);
        }
    }
    return Unk_SV(alive);
}

// @func 0x0014b130
Unk_ScriptValue sub_014b130(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    NpcIdGroup group(args);
    Unk_NpcManagerAccess access;
    I32 spawned=0;
    if (npcValidGroup(&group)) {
        U32 count=npcGroupCount(&group);
        for (U32 i=0;i<count;i++) spawned+=sub_00d24c0(access.m_pMgr,npcGroupGet(&group,i))!=nullptr;
    }
    return Unk_SV(spawned);
}

// @func 0x0014b260
Unk_ScriptValue DcNpcGroupDeadCount(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"!\"DEPRECATED!  DON'T CALL THIS FUNCTION\"",NPC_SCRIPT_FILE,"DcNpcGroupDeadCount",0x11cc);
    return {};
}

// @func 0x0014b2a0
Unk_ScriptValue sub_014b2a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    NpcIdGroup group(args);
    if (npcValidGroup(&group)) {
        U32 count=npcGroupCount(&group);
        for (U32 i=0;i<count;i++) {
            U32 id=npcGroupGet(&group,i);
            auto spawner=sub_07a0730(g_1524a70.field_48,id);
            if (!spawner) continue;
            auto h=field<Unk_ProcessHandle>(spawner,0x30);
            auto p=Unk_ProcessFromHandle(h);
            if (p && npcHasType(p,(U8*)&g_1645530) && !slot<bool>(p,0x6c0)) return Unk_SV(id);
        }
    }
    return {};
}

// @func 0x0014b460
Unk_ScriptValue sub_014b460(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_0812890(g_1647b94,g_1520714);
    if (npc) if (auto appraiser=field<void*>(npc,0xf48)) npcPreferOn(appraiser,target);
    return {};
}

// @func 0x0014b500
Unk_ScriptValue sub_014b500(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_0812890(g_1647b94,g_1520714);
    if (npc) if (auto appraiser=field<void*>(npc,0xf48)) npcPreferOff(appraiser,target);
    return {};
}

// @func 0x0014b5a0
Unk_ScriptValue sub_014b5a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_00cc250(Unk_NpcManagerAccessB().m_pMgr,npc);
    return {};
}

// @func 0x0014b670
Unk_ScriptValue sub_014b670(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    float timeout=args.NextFloat(-1,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    sub_00c9ef0(Unk_NpcManagerAccessB().m_pMgr,flag,timeout);
    return {};
}

// @func 0x0014b740
Unk_ScriptValue sub_014b740(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (auto region=sub_07a0120(g_1524a70.field_48,id)) {
        auto sphere=sub_0807480((Unk_Region*)region);
        NdGameObject* objects[16];
        I32 count=sub_07d9200(&sphere,objects,16);
        for (I32 i=0;i<count;i++) {
            auto obj=objects[i];
            if (!npcHasType(obj,g_1569448)) continue;
            field<U8>(obj,0x609)=1;
            sub_00d9ec0(g_1575558,obj);
            sub_0a7f5b0(obj);
        }
    }
    return {};
}

// @func 0x0014b860
Unk_ScriptValue sub_014b860(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    g_15761d0[0xe4]=args.sub_08119d0(true,g_1520714);
    return {};
}

// @func 0x0014b8c0
Unk_ScriptValue sub_014b8c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    float value=args.NextFloat(5,g_1520714);
    value=value>1.f ? value : 1.f;
    field<float>(g_1520754,12)=value<9.f ? value : 9.f;
    return {};
}

// @func 0x0014b940
Unk_ScriptValue sub_014b940(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto prop=slot<NdAttachableObject*>(npc,0x718);
    if (prop) {
        auto v=slot<Unk_Vec4>(npc,0x660);
        Unk_Vec4 zero=_mm_setzero_ps();
        prop->sub_07d6dc0(&v,&zero,false,false,0);
        if (auto inv=field<void*>(npc,0xf28)) npcForget(inv,prop);
    }
    return {};
}

// @func 0x0014ba10
Unk_ScriptValue sub_014ba10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc || !target) return {};
    if (!slot<void*>(target,0x718)) {
        args.sub_08118f0("npc-take-weapon: Target NPC '%s' has no weapon! Aborting.\n",slot<const char*>(target,0x30));
        return {};
    }
    auto inv=field<void*>(npc,0xf28);
    if (!inv) {
        args.sub_08118f0("npc-take-weapon: NPC '%s' has no prop inventory! Aborting.\n",slot<const char*>(npc,0x30));
        return {};
    }
    auto other=field<void*>(target,0xf28);
    if (!other) {
        args.sub_08118f0("npc-take-weapon: Target NPC '%s' has no prop inventory! Aborting.\n",slot<const char*>(target,0x30));
        return {};
    }
    if (slot<void*>(npc,0x718)) {
        args.sub_08118f0("npc-take-weapon: NPC '%s' already has a weapon, killing process.\n",slot<const char*>(npc,0x30));
        npcForget(inv,slot<Process*>(npc,0x718));
        sub_0a7f5b0(slot<Process*>(npc,0x718));
    }
    auto prop=slot<NdAttachableObject*>(target,0x718);
    npcForget(other,prop);
    prop->sub_07d47f0(npc,g_115ae20.m_value);
    npcGive(inv,prop,4);
    return {};
}

// @func 0x0014bbd0
Unk_ScriptValue sub_014bbd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.sub_0811a90(0,g_1520714);
    auto count=args.sub_08119f0(0,g_1520714);
    bool flag=false;
    if (npc) sub_00bfa40(npc,id,count,&flag);
    return {};
}

// @func 0x0014bc80
Unk_ScriptValue sub_014bc80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto value=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (!npc) return {};
    auto skill=sub_0276670(field<void*>(npc,0xf10),30);
    if (skill) {
        auto point=value->GetLocatorWs().m_pos;
        slot<void>(skill,0xd0,&point);
    } else args.sub_08118f0("npc-drive-vehicle-to-point: Npc %s, is not the driver of a vehicle!",slot<const char*>(npc,0x30));
    return {};
}

// @func 0x0014bd70
Unk_ScriptValue sub_014bd70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto value=args.NextFloat(8,g_1520714);
    if (!npc) return {};
    auto skill=sub_0276670(field<void*>(npc,0xf10),30);
    if (skill) {
        auto point=(I32)(value*300);
        slot<void>(skill,0xe8,&point);
    } else args.sub_08118f0("npc-drive-vehicle-to-point: Npc %s, is not the driver of a vehicle!",slot<const char*>(npc,0x30));
    return {};
}

// @func 0x0014be60
Unk_ScriptValue sub_014be60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    if (obj) slot<void>(obj,0x2b0,flag);
    return {};
}

// @func 0x0014bef0
Unk_ScriptValue sub_014bef0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    if (obj) slot<void>(obj,0x2b8,flag);
    return {};
}

// @func 0x0014bf80
Unk_ScriptValue sub_014bf80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool flag=args.sub_08119d0(false,g_1520714);
    if (npc) field<U8>(npc,0x43a9)=flag;
    return {};
}

// @func 0x0014c000
Unk_ScriptValue sub_014c000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    bool visible=args.sub_08119d0(true,g_1520714);
    auto full=sub_0095ba0(obj);
    auto simple=sub_00ed3e0(obj);
    auto prop=full?slot<Process*>(full,0x718):simple?sub_00f85d0(simple):nullptr;
    if (prop && sub_07e0050(prop)) {
        sub_0776450(&g_1642b90,1,"npc-set-weapon-visible: Making npc %s's weapon visible",slot<const char*>(obj,0x30));
        auto draw=sub_07e0050(prop);
        if (visible) sub_0acfc90(draw,-1);
        else sub_0acf840(draw,-1);
    }
    return {};
}

// @func 0x0014c110
Unk_ScriptValue sub_014c110(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    if (field<U8>(sub_009e150(npc),0x17)) return Unk_SV(1);
    auto prop=slot<void*>(npc,0x718);
    return Unk_SV((prop && sub_06c13d0(prop)) || sub_00b74e0(npc));
}

// @func 0x0014c1d0
Unk_ScriptValue sub_014c1d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_00b74e0(npc);
    return Unk_SV(result);
}

// @func 0x0014c240
Unk_ScriptValue sub_014c240(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto c=args.sub_0812940(g_1520710,g_1520714);
    float a=args.NextFloat(-1,g_1520714);
    float b=args.NextFloat(-1,g_1520714);
    auto x=args.sub_0811a10(0,g_1520714);
    auto y=args.sub_0811a10(0,g_1520714);
    if (!c) return {};
    auto health=field<void*>(c,0x3e8);
    if (slot<bool>(c,0x6c0)) args.sub_08118f0("set-health-parameters: '%s' is already dead\n",slot<const char*>(c,0x30));
    else if (!health) args.sub_08118f0("set-health-parameters: '%s' has no health system\n",slot<const char*>(c,0x30));
    else {
        if (a>=0) slot<void>(health,0x70,a);
        if (b>=0) slot<void>(health,0x68,b);
        slot<void>(health,0x58,x);
        slot<void>(health,0x50,y);
    }
    return {};
}

// @func 0x0014c3b0
Unk_ScriptValue sub_014c3b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.sub_0811a90(0,g_1520714);
    if (!npc) return {};
    auto vision=field<void*>(npc,0xf18);
    return Unk_SV(vision && sub_01a75b0(vision,id));
}

// @func 0x0014c450
Unk_ScriptValue sub_014c450(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto manager=args.sub_0812670(g_1520710,g_1520714);
    if (npc && manager && !slot<bool>(npc,0x6c0)) {
        field<Unk_ProcessHandleRec*>(npc,0xe90)=manager->m_pHandle;
        field<U32>(npc,0xe98)=manager->field_8c;
        Unk_BoxedValue result,empty={};
        sub_0a71ca0(&result,npc->m_pHandle,npc->field_8c,0xe0ffc489,manager->m_pHandle,manager->field_8c,
                     &empty,&empty,&empty,&empty);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x0014c5b0
Unk_ScriptValue sub_014c5b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (npc && frame) {
        auto point=Unk_FramePosWs(frame);
        sub_0869620(npc,&point);
    }
    return {};
}

// @func 0x0014c660
Unk_ScriptValue sub_014c660(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float value=args.NextFloat(1,g_1520714);
    if (!npc) return {};
    sub_00a4830(npc,value);
    return Unk_SV(1);
}

// @func 0x0014c6f0
Unk_ScriptValue sub_014c6f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto h = sub_0042f50(&args, g_1647b94, g_1520714, false);
    if (!h.m_pRec || !h.m_id)
        return {};
    Process* p = h.m_pRec->m_pProcess;
    if (!p || p->field_8c != h.m_id || !p->field_80 ||
        !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return {};
    const U8* type = static_cast<const U8*>(sub_00c6a30());
    U32 bit = *reinterpret_cast<const U32*>(type + 0x14);
    void* snapshot = p->field_80;
    if (!snapshot)
        return {};
    void* table = field<void*>(snapshot, 8);
    if (!(field<U64>(table, 0x20 + (bit >> 6) * 8) & (U64(1) << (bit & 63))))
        return {};
    return {field<U8>(snapshot, 0x7c5) != 0};
}

// @func 0x0014c7c0
Unk_ScriptValue sub_014c7c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=slot<void*>(npc,0x850)!=nullptr;
    return Unk_SV(result);
}

// File-local: the duration sits in an 8-byte slot [V rbp-0x40 at 0x14c896].
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_DurationSlot
{
    I32 m_value;
};

// @func 0x0014c840
Unk_ScriptValue sub_014c840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    if (auto obj=args.sub_0812890(g_1520710,g_1520714)) {
        Unk_DurationSlot duration;
        duration.m_value=450;
        sub_0070120(0x9f92a95e,obj,&duration.m_value);
    }
    return {};
}

// @func 0x0014c8c0
Unk_ScriptValue sub_014c8c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allow=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U16>(npc,0xcd8);
        flags=(flags&0xbfff)|(!allow<<14);
    }
    return {};
}

// @func 0x0014c970
Unk_ScriptValue sub_014c970(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allow=args.sub_08119d0(false,g_1520714);
    if (npc) {
        auto& flags=field<U64>(npc,0xcd0);
        flags=(flags&~(U64(1)<<57))|(U64(allow)<<57);
    }
    return {};
}

// @func 0x0014ca20
Unk_ScriptValue sub_014ca20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto p=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    if (!npc || !p) return {};
    auto pos=*p;
    sub_00db5b0(npc,&pos,flag,nullptr,0,false);
    return {};
}

// @func 0x0014cae0
Unk_ScriptValue sub_014cae0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto p=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    bool flag=args.sub_08119d0(false,g_1520714);
    if (!npc || !p) return {};
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (!instance || !group || !track)
        args.sub_08118f0("wait-npc-turn-to: Called outside script context -- will not wait\n");
    auto pos=*p;
    waitForSignal("wait-npc-turn-to");
    sub_00db5b0(npc,&pos,flag,group,trackIndex(track),true);
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014cc30
Unk_ScriptValue sub_014cc30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto instance=sub_07624b0(sub_0761c10(),-1);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (!instance || !group || !track)
        args.sub_08118f0("wait-for-npc-not-busy: Called outside script context -- will not wait\n");
    waitForSignal("wait-for-npc-not-busy");
    sub_00db6f0(npc,group,trackIndex(track));
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014cd40
Unk_ScriptValue sub_014cd40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto first=sub_021a990(field<void*>(npc,0xf40));
    return Unk_SV(first!=sub_021a9a0(field<void*>(npc,0xf40)));
}

// @func 0x0014cdd0
Unk_ScriptValue sub_014cdd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_08990d0((Unk_NavMeshHandle*)sub_08681a0(npc))!=nullptr;
    return Unk_SV(result);
}

// @func 0x0014ce50
Unk_ScriptValue sub_014ce50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    if (!npc)
        return {};
    Process* player = g_1524a70.field_00->vf_60(0);
    if (!player)
        return {};

    __m128 pos = npc->m_boundFrame.GetLocatorWs().m_pos.m;
    __m128 target = field<BoundFrame>(player, 0xd0).GetLocatorWs().m_pos.m;
    __m128 delta = _mm_sub_ps(target, pos);
    __m128 n = UnkV_Dot3(delta, delta);
    __m128 inv = UnkV_RsqrtNR(n);
    __m128 distance = _mm_and_ps(_mm_mul_ps(n, inv), _mm_cmple_ps(_mm_set1_ps(FLT_MIN), n));
    if (_mm_cvtss_f32(distance) >= 2.0f)
        return {};

    __m128 axis = forward(npc->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 dir = _mm_blendv_ps(_mm_setzero_ps(), _mm_mul_ps(inv, delta),
                              _mm_cmplt_ps(_mm_set1_ps(1.0e-30f), n));
    // The branch at 0x14d04c also accepts unordered dot products.
    return {!(_mm_cvtss_f32(UnkV_Dot3(dir, axis)) < 0.5f)};
}

// @func 0x0014d070
Unk_ScriptValue sub_014d070(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto name=args.NextStringId(g_1520710,g_1520714);
    if (!npc) return {};
    auto ac=anim(npc);
    if (sub_09f99e0(ac,name)) {
        auto layer=sub_09f9d20(ac,0x5a3d445e);
        Unk_AnimSimplePlayParams params;
        if (sub_09e1050(layer,name,&params)) return Unk_SV(1);
        args.sub_08118f0("npc-play-facial-anim: npc '%s' failed to play anim: '%s'\n",slot<const char*>(npc,0x30),"");
    } else args.sub_08118f0("npc-play-facial-anim: npc '%s' doesn't have anim: '%s'\n",slot<const char*>(npc,0x30),"");
    return {};
}

// @func 0x0014d1e0
Unk_ScriptValue sub_014d1e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_NpcManagerAccess2 access;
    return Unk_SV(field<I32>(access.m_pMgr,0));
}

// @func 0x0014d250
Unk_ScriptValue sub_014d250(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(8);
}

// @func 0x0014d260
Unk_ScriptValue sub_014d260(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_NpcManagerAccessB access;
    return Unk_SV(field<I32>(access.m_pMgr,0x5350));
}

// @func 0x0014d2e0
Unk_ScriptValue sub_014d2e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    Unk_ProcessHandle handle={};
    if (obj) handle={obj->m_pHandle,obj->field_8c};
    sub_00daf90(npc,handle,group,trackIndex(track),false);
    return {};
}

// @func 0x0014d3c0
Unk_ScriptValue sub_014d3c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (!npc) return {};
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (!group || !track) return {};
    waitForSignal("wait-npc-throw");
    Unk_ProcessHandle handle={};
    if (obj) handle={obj->m_pHandle,obj->field_8c};
    sub_00daf90(npc,handle,group,trackIndex(track),true);
    sub_0bbd5a0(args.m_argv);
    return {};
}

// @func 0x0014d4c0
Unk_ScriptValue sub_014d4c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    return Unk_SV(31);
}

// @func 0x0014d4d0
Unk_ScriptValue sub_014d4d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    Unk_NpcManagerAccessB access;
    field<I32>(access.m_pMgr,0x5350)=0;
    return {};
}

// @func 0x0014d550
Unk_ScriptValue sub_014d550(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.NextStringId(g_1520710,g_1647b98);
    sub_00d3d70(Unk_NpcManagerAccessB().m_pMgr,id);
    return {};
}

// @func 0x0014d610
Unk_ScriptValue sub_014d610(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_0870fc0(npc);
    return Unk_SV(result);
}

// @func 0x0014d680
Unk_ScriptValue sub_014d680(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=now(npc)-field<I32>(npc,0x5b0)<75;
    return Unk_SV(result);
}

// @func 0x0014d700
Unk_ScriptValue sub_014d700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_0870fc0(npc);
    return Unk_SV(result);
}

// @func 0x0014d770
Unk_ScriptValue sub_014d770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto key=args.NextStringId(g_1520710,g_1520714);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (!npc) return {};
    if (!key) {
        args.sub_08118f0("npc-set-remap: Invalid anim set entry name for npc \"%s\"\n",slot<const char*>(npc,0x30));
        return {};
    }
    if (id && !LookupPointerOrDefault(id,nullptr)) {
        args.sub_08118f0("npc-set-remap: Can't find anim set \"%s\" for npc \"%s\"\n","",slot<const char*>(npc,0x30));
        return {};
    }
    auto table=(Unk_AnimTable*)sub_09f9640(anim(npc));
    if (!id) sub_09d7e70(table,key);
    else if (sub_09d80e0(table,key)) sub_09d7fd0(table,key,id);
    else PushRemap(table,key,id);
    return Unk_SV(1);
}

// @func 0x0014d8d0
Unk_ScriptValue sub_014d8d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto c=args.sub_0812940(g_1520710,g_1520714);
    bool enable=args.sub_08119d0(true,g_1520714);
    if (c) slot<void>(c,0x840,enable);
    return {};
}

// @func 0x0014d960
Unk_ScriptValue sub_014d960(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=args.sub_0812890(g_1520710,g_1520714);
    if (!npc || !target) return {};
    auto appraiser=field<void*>(npc,0xf48);
    if (!appraiser) args.sub_08118f0("npc-shoot-and-kill-target: Can't find target appraiser for npc: \"%s\"\n",slot<const char*>(npc,0x30));
    else if (!sub_00d10e0(Unk_NpcManagerAccessB().m_pMgr,npc,0,target,nullptr,true,true,nullptr))
        args.sub_08118f0("npc-shoot-and-kill-target: Can't create entity for npc: \"%s\"\n",slot<const char*>(npc,0x30));
    else {
        npcPreferTarget(appraiser,target);
        field<U32>(appraiser,0x24)=0;
        field<U8>(npc,0xcd3)|=0x40;
        return Unk_SV(1);
    }
    return {};
}

// @func 0x0014db00
Unk_ScriptValue sub_014db00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    bool enable = args.sub_08119d0(true, g_1520714);
    if (npc) {
        U16& flags = field<U16>(npc, 0x5f0);
        // Q14: or operands in this order give the original `or ecx, eax` [V 0x14db7a].
        flags = ((U16(enable) << 13) | (flags & 0xdfff)) ^ 0x2000;
    }
    return {};
}

// @func 0x0014dba0
Unk_ScriptValue sub_014dba0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    RECON_ASSERT(field<void*>(npc,0xec8),"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",0x300);
    return Unk_SV(field<U32>(field<void*>(npc,0xec8),0x60));
}

// @func 0x0014dc60
Unk_ScriptValue sub_014dc60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto table=field<void*>(field<void*>(npc,0x610),8);
    auto melee=field<void*>(table,0x18);
    return Unk_SV(melee?slot<U64>(melee,0xc8):0);
}

// @func 0x0014dcf0
Unk_ScriptValue sub_014dcf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc?sub_0866ed0(sub_08671d0((Unk_NavCharacter*)npc)):1);
}

// @func 0x0014dd70
Unk_ScriptValue sub_014dd70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto ctrl=field<void*>(npc,0x610);
        if (auto action=slot<void*>(ctrl,0x40)) slot<void>(action,0x110);
    }
    return {};
}

// @func 0x0014ddf0
Unk_ScriptValue sub_014ddf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto ctrl=field<void*>(npc,0x610);
        if (auto action=slot<void*>(ctrl,0x40)) slot<void>(action,0x108);
    }
    return {};
}

// @func 0x0014de70
Unk_ScriptValue sub_014de70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    I32 mode=args.sub_08119f0(1,g_1520714);
    bool state=args.sub_08119d0(true,g_1520714);
    if (!npc) return {};
    auto ctrl=slot<void*>(field<void*>(npc,0x610),0x40);
    if (!ctrl) return {};
    if (mode==1 || mode==2) sub_086a330(npc,!state);
    else if (!mode) slot<void>(ctrl,0xa8,!state,0,0);
    return {};
}

// @func 0x0014df50
Unk_ScriptValue sub_014df50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    I32 mode=args.sub_08119f0(1,g_1520714);
    bool state=args.sub_08119d0(true,g_1520714);
    if (!npc) return {};
    auto ctrl=slot<void*>(field<void*>(npc,0x610),0x40);
    if (!ctrl) return {};
    if (mode==1 || mode==2) sub_086a330(npc,!state);
    else if (!mode) slot<void>(ctrl,0xa8,!state,0,0);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    waitForSignal("wait-npc-holster-weapon");
    sub_00db6f0(npc,group,field<I16>(field<void*>(track,0x18),4));
    sub_0bbd5a0(argv);
    return {};
}

// @func 0x0014e080
Unk_ScriptValue sub_014e080(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto id=args.sub_0811a90(0,g_1647b98);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,false);
    sub_00d0390(Unk_NpcManagerAccessB().m_pMgr,npc,id);
    return {};
}

// @func 0x0014e170
Unk_ScriptValue sub_014e170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 1);
    auto id = args.NextStringId(g_1520710, g_1520714);
    auto* pos = static_cast<const Unk_Vec4*>(args.sub_0811b90(g_1520710, g_1520714));
    Process* source = args.sub_0812890(g_1520710, g_1520714);
    if (id && pos && source)
        sub_01d0bb0(id, pos, source, I32(0), 1.0f);
    return {};
}

// @func 0x0014e230
Unk_ScriptValue sub_014e230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc && id) field<U32>(npc,0x1054)=id;
    return {};
}

// @func 0x0014e2c0
Unk_ScriptValue sub_014e2c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc && id) field<U32>(npc,0x1058)=id;
    return {};
}

// @func 0x0014e350
Unk_ScriptValue sub_014e350(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc && id) field<U32>(npc,0x1060)=id;
    return {};
}

// @func 0x0014e3e0
Unk_ScriptValue sub_014e3e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool flag=args.sub_08119d0(true,g_1520714);
    if (npc) slot<void>(npc,0xe78,flag);
    return {};
}

// @func 0x0014e470
Unk_ScriptValue sub_014e470(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_0136bf0(npc);
    return Unk_SV(result);
}

// @func 0x0014e4e0
Unk_ScriptValue sub_014e4e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=(field<U16>(npc,0x452c)&64)!=0;
    return Unk_SV(result);
}

// @func 0x0014e560
Unk_ScriptValue sub_014e560(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_0136b50(npc);
    return Unk_SV(result);
}

// @func 0x0014e5d0
Unk_ScriptValue sub_014e5d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto from=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    auto target=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
    U32 id=0xa0c4f366;
    if (from && target) sub_0145d50(from,target,id,0x13adc5ef);
    return {};
}

// @func 0x0014e770
Unk_ScriptValue sub_014e770(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return Unk_SVFloat(FLT_MAX);
    I32 stamp=field<I32>(npc,0xc94);
    if (stamp==(I32)0xc0000000) return Unk_SVFloat(FLT_MAX);
    return Unk_SVFloat((now(GetContextProcess())-stamp)/300.f);
}

// @func 0x0014e820
Unk_ScriptValue sub_014e820(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto point=args.sub_0811b90(g_1520710,g_1520714);
    if (npc && point) {
        auto player=GetPlayer(0);
        Unk_ProcessHandle handle={};
        if (player) handle={player->m_pHandle,player->field_8c};
        sub_0135f30(npc,handle,point,true);
    }
    return {};
}

// @func 0x0014e8e0
Unk_ScriptValue sub_014e8e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_014e950(&args,false);
}

// @func 0x0014e950
static Unk_ScriptValue sub_014e950(ScriptArgIterator* args,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    U32 id=args->NextStringId(g_1520710,g_1520714);
    auto params=args->sub_0811b90(g_1647b94,g_1520714);
    if (!npc || !id) return {};
    auto rec=sub_0bebb70(&g_1a89ce8,id);
    if (!rec && id!=0xaec18d85) {
        args->sub_08118f0("%snpc-change-behavior: %s is not a valid behavior.\n",wait ? "wait-" : "","");
        return {};
    }
    auto owner=(Unk_Npc*)npc;
    field<Behavior*>(npc,0xf00)->sub_010df00(owner);
    auto child=rec ? (Behavior*)sub_0bebbc0(rec,(void*)params,nullptr) : nullptr;
    if (rec) args->sub_0811990(child);
    field<Behavior*>(npc,0xf00)->ChangeChildBehavior(owner,child);
    if (child) {
        bool suspend=wait && (field<U32>(child,8)&3)==1;
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        sub_00dab80(npc,group,field<I16>(field<void*>(track,0x18),4),suspend);
        if (suspend) {
            waitForSignal("wait-npc-do-behavior");
            sub_0bbd5a0(args->m_argv);
        }
    }
    return Unk_SV(1);
}

// @func 0x0014eb20
Unk_ScriptValue sub_014eb20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    return sub_014e950(&args,true);
}

// @func 0x0014eb90
Unk_ScriptValue sub_014eb90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) sub_010dfa0(field<void*>(npc,0xf00),npc);
    return {};
}

// @func 0x0014ec00
Unk_ScriptValue sub_014ec00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    Unk_AllocContext ctx={11};
    auto p=new(&ctx) BehaviorInfectedCanvass::Params();
    if (args.sub_0811990(p)) {
        auto& flags=field<U8>(p,0x38);
        bool active=args.sub_08119d0(flags&4,g_1520714);
        auto point=(Unk_Vec4*)args.sub_0811b90(g_1520710,g_1520714);
        flags=((point!=nullptr)<<1)|(flags&~2u);
        if (point) field<Unk_Vec4>(p,0x20)=*point;
        flags=(U8(active)<<2)|(flags&~4u);
    }
    return Unk_SVPtr(p);
}

// @func 0x0014ece0
Unk_ScriptValue sub_014ece0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    auto npc=sub_00431f0(&args,g_1647b94,g_1520714,true);
    Unk_AllocContext ctx={11};
    auto p=new(&ctx) BehaviorTurnToFace::Params();
    if (args.sub_0811990(p)) {
        field<I32>(p,4)=args.sub_08119f0(field<I32>(p,4),g_1520714);
        auto pos=(Unk_Vec4*)args.sub_0811b90(g_1647b94,g_1520714);
        if (npc && pos) {
            auto parent=npc->m_boundFrame.GetParentSpace();
            field<Unk_Vec4>(p,0x10).m=UnkQ_InvRotate(parent->m_rot.m,pos->m-parent->m_pos.m);
        }
        field<I32>(p,0x20)=args.sub_08119f0(field<I32>(p,0x20),g_1520714);
    }
    return Unk_SVPtr(p);
}

// @func 0x0014ee40
Unk_ScriptValue sub_014ee40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    Unk_AllocContext ctx={11};
    auto p=sub_0c81190(16,&ctx);
    npcStationaryParams(p,1,1,-1,false);
    if (args.sub_0811990(p)) {
        field<I32>(p,8)=args.sub_08119f0(field<I32>(p,8),g_1520714);
        field<I32>(p,4)=sub_008edf0(args.sub_08119f0(sub_008ee00(field<U32>(p,4)),g_1520714));
    }
    return Unk_SVPtr(p);
}

// @func 0x0014ef00
Unk_ScriptValue sub_014ef00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,0);
    Unk_AllocContext ctx={11};
    auto p=sub_0c81190(8,&ctx);
    npcCoverShootParams(p);
    if (args.sub_0811990(p)) {
        field<U8>(p,4)=args.sub_08119d0(field<U8>(p,4),g_1520714);
        field<U8>(p,5)=args.sub_08119d0(field<U8>(p,5),g_1520714);
    }
    return Unk_SVPtr(p);
}

// @func 0x0014efb0
Unk_ScriptValue sub_014efb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    Unk_AllocContext ctx={11};
    auto p=new(&ctx) BehaviorCover::Params();
    args.sub_0811990(p);
    return Unk_SVPtr(p);
}

// @func 0x0014f020
Unk_ScriptValue sub_014f020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_AllocContext ctx={11};
    auto p=new(&ctx) BehaviorMoveTo::Params(0);
    return sub_014f0a0(p,&args);
}

// @func 0x0014f0a0
static Unk_ScriptValue sub_014f0a0(void* p,ScriptArgIterator* args)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto pos=(Unk_Vec4*)args->sub_0811b90(g_1520710,g_1520714);
    if (npc && pos && args->sub_0811990(p)) {
        auto parent=npc->m_boundFrame.GetParentSpace();
        field<Unk_Vec4>(p,0x10).m=UnkQ_InvRotate(parent->m_rot.m,pos->m-parent->m_pos.m);
        field<float>(p,0x44)=args->NextFloat(field<float>(p,0x44),g_1520714);
        field<I32>(p,0x4c)=args->sub_08119f0(field<I32>(p,0x4c),g_1520714);
        field<I32>(p,0x94)=args->sub_08119f0(field<I32>(p,0x94),g_1520714);
        field<float>(p,0x48)=args->NextFloat(field<float>(p,0x48),g_1520714);
    }
    return Unk_SVPtr(p);
}

// @func 0x0014f200
Unk_ScriptValue sub_014f200(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    Unk_AllocContext ctx={11};
    auto p=(U8*)sub_0c81190(0xf0,&ctx);
    npcMovingParams(p);
    return sub_014f0a0(p+0x10,&args);
}

// @func 0x0014f270
Unk_ScriptValue sub_014f270(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    I32 mode=args.sub_08119f0(1,g_1520714);
    I32 option=args.sub_08119f0(0,g_1520714);
    if (npc) {
        auto group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        if (mode==0) sub_00dacf0(npc,option==1,false,group,trackIndex(track));
        else if (mode==1 || mode==2) sub_00dadb0(npc,option==1,mode==2,group,trackIndex(track));
        else args.sub_08118f0("npc-set-script-mode invalid script mode (%d) passed to npc '%s'\n",mode,slot<const char*>(npc,0x30));
        GetDcEnumName(0xb1070ca,mode);
        GetDcEnumName(0x4605702e,option);
    }
    return {};
}

// @func 0x0014f3e0
Unk_ScriptValue sub_014f3e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc?field<U32>(npc,0x1038):0);
}

// @func 0x0014f450
Unk_ScriptValue sub_014f450(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        RECON_ASSERT(field<void*>(npc,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
        return Unk_SVPtr(field<void*>(npc,0x1040));
    }
    return {};
}

// @func 0x0014f510
Unk_ScriptValue sub_014f510(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto id=args.NextStringId(g_1520710,g_1520714);
    if (npc) sub_00c2350(npc,id);
    return {};
}

// @func 0x0014f5a0
Unk_ScriptValue DcWaitNpcEnterZone(int, Unk_ScriptValue*, const void*)
{
    RECON_ASSERT(false,"false",NPC_SCRIPT_FILE,"DcWaitNpcEnterZone",0x192e);
    return {};
}

// @func 0x0014f5e0
Unk_ScriptValue sub_014f5e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto holder=field<void*>(npc,0xf88);
        auto request=(AiRequest*)(((uintptr_t)holder+47)&~uintptr_t(15));
        if (request->sub_0238000()) {
            RECON_ASSERT(request->sub_0238000(),"HasRequest()",".\\game/ai/requests/requests.h","OnRequestInterrupted",0xcb);
            if (field<U8>(holder,0xbc)&2) sub_076ec60(&field<Unk_SsAction>(holder,0x98));
            field<U8>(holder,0x94)=0;
            field<U64>(holder,8)=0;
            __builtin_memset((U8*)holder+0x20,0,0x70);
        }
        stampRequest(npc,0xf88);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x0014f720
Unk_ScriptValue sub_014f720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float duration=args.NextFloat(0,g_1520714);
    if (npc) {
        Unk_0238030 request(duration);
        issueRequest(npc,0xf88,&request);
    }
    return {};
}

// @func 0x0014f7d0
Unk_ScriptValue sub_014f7d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.sub_0811a90(0,g_1520714);
    if (npc && id) {
        if (auto req=followRequest(npc,args)) {
            field<U32>(req,0xc)=id;
            return Unk_SV(1);
        }
    }
    return {};
}

// @func 0x0014f8c0
Unk_ScriptValue sub_014f8c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto req=followRequest(npc,args)) {
            field<U32>(req,0xc)=0;
            return Unk_SV(1);
        }
    }
    return {};
}

// @func 0x0014f990
Unk_ScriptValue sub_014f990(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_014fa00(&args,argv,false);
    return {};
}

// @func 0x0014fa00
static void sub_014fa00(ScriptArgIterator* args,Unk_ScriptValue* out,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    U32 first=args->sub_0811a90(0,g_1520714);
    U32 second=args->sub_0811a90(0,g_1520714);
    U32 settings=args->sub_0811a90(0,g_1520714);
    if (!npc) return;
    AiExploreRequest request(first,second,settings,wait);
    issueRequest(npc,0xf88,&request);
    if (wait) waitForRequest(npc,out,"wait-npc-request-explore");
}

// @func 0x0014fb90
Unk_ScriptValue sub_014fb90(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_014fa00(&args,argv,true);
    return {};
}

// @func 0x0014fc00
Unk_ScriptValue sub_014fc00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,4);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto leader=args.sub_0812890(g_1520710,g_1520714);
    if (npc && leader) {
        bool option=args.sub_08119d0(false,g_1520714);
        U32 settings=args.sub_0811a90(0,g_1520714);
        U32 region=args.sub_0811a90(0,g_1520714);
        Unk_02380e0 request({leader->m_pHandle,leader->field_8c},option,settings,region);
        issueRequest(npc,0xf88,&request);
    }
    return {};
}

// @func 0x0014fd40
Unk_ScriptValue sub_014fd40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto req=followRequest(npc,args)) {
            field<U8>(req,0x50)|=2;
            return Unk_SV(1);
        }
    }
    return {};
}

// @func 0x0014fe10
Unk_ScriptValue sub_014fe10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool loose=args.sub_08119d0(true,g_1520714);
    if (npc) {
        if (auto req=followRequest(npc,args)) {
            auto& flags=field<U8>(req,0x50);
            // Q14: shifted flag written first, as in the original `or cl, r14b` [V 0x14fea3].
            flags=(U8(loose)<<2)|(flags&~4u);
            return Unk_SV(1);
        }
    }
    return {};
}

// @func 0x0014ff00
Unk_ScriptValue sub_014ff00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,6);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_014ff70(&args,argv,false);
    return {};
}

// @func 0x0014ff70
static void sub_014ff70(ScriptArgIterator* args,Unk_ScriptValue* out,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args->sub_0811b90(g_1520710,g_1520714);
    auto leader=(Process*)args->sub_0812940(g_1520710,g_1520714);
    if (!frame || !npc || !leader) return;
    bool option=args->sub_08119d0(false,g_1520714);
    U32 settings=args->sub_0811a90(0,g_1520714);
    U32 region=args->sub_0811a90(0,g_1520714);
    Unk_ProcessHandle handle={leader->m_pHandle,leader->field_8c};
    Unk_02380e0 request(handle,frame->GetLocatorWs().m_pos,option,settings,region);
    issueRequest(npc,0xf88,&request);
    if (wait) waitForRequest(npc,out,"wait-npc-request-lead");
}

// @func 0x001501a0
Unk_ScriptValue sub_01501a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,6);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_014ff70(&args,argv,true);
    return {};
}

// @func 0x00150210
Unk_ScriptValue sub_0150210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_0150280(&args,argv,false);
    return {};
}

// @func 0x00150280
static void sub_0150280(ScriptArgIterator* args,Unk_ScriptValue* out,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto spawner=args->sub_0812490(g_1520710,g_1520714);
    if (!npc || !spawner || !(field<U8>(npc,0x494)&2)) return;
    auto pos=sub_0796fb0(spawner).GetLocatorWs().m_pos;
    auto cover=sub_03759a0(npc,0xac710200,&pos,true);
    if (!cover) {
        args->sub_08118f0("%s: Unable to find closest cover to spawner %s.",args->sub_0811900(),field<const char*>(spawner,0x20));
        return;
    }
    Unk_02384b0 request(cover);
    issueRequest(npc,0xf88,&request);
    if (wait) waitForRequest(npc,out,"wait-npc-request-buddy-cover-post");
}

// @func 0x001504a0
Unk_ScriptValue sub_01504a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_0150280(&args,argv,true);
    return {};
}

// @func 0x00150510
Unk_ScriptValue sub_0150510(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_0150580(&args,argv,false);
    return {};
}

// @func 0x00150580
static void sub_0150580(ScriptArgIterator* args,Unk_ScriptValue* out,bool wait)
{
    auto npc=sub_00431f0(args,g_1520710,g_1520714,true);
    auto spawner=args->sub_0812490(g_1520710,g_1520714);
    bool face=args->sub_08119d0(false,g_1520714);
    if (!npc || !spawner || !(field<U8>(npc,0x494)&2)) return;
    auto loc=sub_0796fb0(spawner).GetLocatorWs();
    Unk_Vec4 dir(face ? forward(loc.m_rot.m) : _mm_setzero_ps());
    Unk_02383e0 request(loc.m_pos,dir);
    issueRequest(npc,0xf88,&request);
    if (wait) waitForRequest(npc,out,"wait-npc-request-buddy-open-post");
}

// @func 0x001507d0
Unk_ScriptValue sub_01507d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    sub_00431f0(&args,g_1520710,g_1647b98,true);
    sub_0150580(&args,argv,true);
    return {};
}

// @func 0x00150840
Unk_ScriptValue sub_0150840(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        Unk_0238850 request;
        issueRequest(npc,0xf90,&request);
    }
    return {};
}

// @func 0x001508f0
Unk_ScriptValue sub_01508f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        Unk_0238860 request;
        issueRequest(npc,0xf90,&request);
    }
    return {};
}

// @func 0x001509a0
Unk_ScriptValue sub_01509a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        Unk_0238870 request;
        issueRequest(npc,0xf90,&request);
    }
    return {};
}

// @func 0x00150a50
Unk_ScriptValue sub_0150a50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto holder=field<void*>(npc,0xf90);
        auto request=(AiRequest*)(((uintptr_t)holder+35)&~uintptr_t(3));
        if (request->sub_0238000()) {
            RECON_ASSERT(request->sub_0238000(),"HasRequest()",".\\game/ai/requests/requests.h","OnRequestInterrupted",0xcb);
            if (field<U8>(holder,0x5c)&2) sub_076ec60(&field<Unk_SsAction>(holder,0x38));
            field<U8>(holder,0x30)=0;
            field<U64>(holder,8)=0;
            __builtin_memset((U8*)holder+0x20,0,0x10);
        }
        stampRequest(npc,0xf90);
    }
    return {};
}

// @func 0x00150b70
Unk_ScriptValue sub_0150b70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    U32 a=args.sub_0811a10(0,g_1520714);
    U32 b=args.sub_0811a10(0,g_1520714);
    if (npc && frame) {
        auto pos=frame->GetLocatorWs().m_pos;
        npcMessage(npc,0x9d792b5d,boxedPointer(&pos,10),{a,0,3},{b,0,3});
    }
    return {};
}

// @func 0x00150d00
Unk_ScriptValue sub_0150d00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_0105ee0(npc);
    return Unk_SV(result);
}

// @func 0x00150d70
Unk_ScriptValue sub_0150d70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~2u)|(U32(allowed)<<1);
    return {};
}

// @func 0x00150e10
Unk_ScriptValue sub_0150e10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~16u)|(U32(allowed)<<4);
    return {};
}

// @func 0x00150ec0
Unk_ScriptValue sub_0150ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~32u)|(U32(allowed)<<5);
    return {};
}

// @func 0x00150f70
Unk_ScriptValue sub_0150f70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool enabled=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U64>(npc,0xcd0);
        flags=(flags&~U64(1))|(U64(enabled)<<0);
    }
    return {};
}

// @func 0x00151020
Unk_ScriptValue sub_0151020(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~64u)|(U32(allowed)<<6);
    return {};
}

// @func 0x001510d0
Unk_ScriptValue sub_01510d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~1u)|(U32(allowed)<<0);
    return {};
}

// @func 0x00151170
Unk_ScriptValue sub_0151170(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~4u)|(U32(allowed)<<2);
    return {};
}

// @func 0x00151210
Unk_ScriptValue sub_0151210(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (auto flags=buddyFlags(npc)) return Unk_SV((*flags>>2)&1);
    return {};
}

// @func 0x001512a0
Unk_ScriptValue sub_01512a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool allowed=args.sub_08119d0(true,g_1520714);
    if (auto flags=buddyFlags(npc)) *flags=(*flags&~8u)|(U32(allowed)<<3);
    return {};
}

// @func 0x00151340
Unk_ScriptValue sub_0151340(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool enabled=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U16>(npc,0xcd8);
        flags=(flags&~U64(512))|(U64(!enabled)<<9);
    }
    return {};
}

// @func 0x001513f0
Unk_ScriptValue sub_01513f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    U32 index=args.sub_0811a10(0,g_1520714);
    bool allowed=args.sub_08119d0(true,g_1520714);
    U8 faction=sub_0062b70(index);
    if (g_1645f10.sub_07ce750(faction)) sub_0015040(g_1565d90,faction,allowed);
    else args.sub_08118f0("npc-faction-allow-combat-remarks: Invalid faction %d (%s) -- did you pass a SID by accident?\n",index,"");
    return {};
}

// @func 0x001514b0
Unk_ScriptValue sub_01514b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0,g_1520714);
    if (id) {
        Unk_NpcManagerAccessB access;
        sub_00d30b0(access.m_pMgr,id);
    }
    return {};
}

// @func 0x00151570
Unk_ScriptValue sub_0151570(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    sub_00431f0(&args,g_1520710,g_1520714,true);
    args.sub_08119d0(true,g_1520714);
    return {};
}

// @func 0x001515e0
Unk_ScriptValue sub_01515e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    auto speaking=[](void* who) {
        auto speech=slot<void*>(who,0x370);
        return slot<bool>(speech,0xd8) && slot<I32>(speech,0x90)>5;
    };
    auto player=slot<void*>(g_1524a70.field_00,0x60,0);
    if (!player) return {};
    if (speaking(player)) return Unk_SV(1);
    Unk_NpcManagerAccess access;
    U32 count=field<U32>(access.m_pMgr,0);
    for (U32 i=0;i<count;i++) {
        auto other=sub_00c9250(access.m_pMgr,i);
        if ((field<U8>(other,0x494)&2) && speaking(other)) return Unk_SV(1);
    }
    return {};
}

// @func 0x00151720
Unk_ScriptValue sub_0151720(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    sub_00431f0(&args,g_1520710,g_1520714,true);
    args.NextFloat(0,g_1520714);
    return {};
}

// @func 0x00151790
Unk_ScriptValue sub_0151790(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (!npc) args.sub_08118f0("npc-override-hit-reaction-dir: npc not found\n");
    else if (!frame) args.sub_08118f0("npc-override-hit-reaction-dir: no target point supplied");
    else if (auto control=slot<void*>(field<void*>(npc,0x610),0x60)) {
        auto pos=frame->GetLocatorWs().m_pos;
        slot<void>(control,0x140,&pos);
    }
    return {};
}

// @func 0x00151880
Unk_ScriptValue sub_0151880(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc && !sub_086b7d0((Unk_NavCharacter*)npc)) {
        if (auto ap=slot<void*>(npc,0x850)) return Unk_SV(field<U32>(ap,8)==0xac710200);
    }
    return {};
}

// @func 0x00151920
Unk_ScriptValue sub_0151920(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto frame=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (npc && frame) {
        auto pos=frame->GetLocatorWs().m_pos;
        sub_00a3fb0(npc,&pos,false);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x001519d0
Unk_ScriptValue sub_01519d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    // One result merged before the destructor; the final and 1 at 0x151a6c applies to every path.
    bool result=false;
    if (auto npc=sub_0095ba0(obj)) {
        if (slot<bool>(npc,0x6c0)) result=!((field<U64>(npc,0xcd0)>>52)&1);
    } else if (auto ragdoll=sub_0044f60(obj)) result=!field<bool>(ragdoll,0x6f0);
    return Unk_SV(result);
}

// @func 0x00151a80
Unk_ScriptValue sub_0151a80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (auto npc=sub_0095ba0(obj)) {
        if (slot<bool>(npc,0x6c0)) return Unk_SV(((field<U64>(npc,0xcd0)>>52)&1));
    } else if (auto ragdoll=sub_0044f60(obj)) return Unk_SV(field<bool>(ragdoll,0x6f0));
    return {};
}

// @func 0x00151b30
Unk_ScriptValue sub_0151b30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto who=args.sub_0812890(g_1520710,g_1520714);
    if (who) {
        void* targets[255];
        U32 count=npcVisible(g_15e1f70,targets,255,false,true);
        for (U32 i=0;i<count;i++) if (npcTarget(targets[i])==who) return Unk_SV(1);
    }
    return {};
}

// @func 0x00151bf0
Unk_ScriptValue sub_0151bf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float radius=args.NextFloat(0,g_1520714);
    if (npc) {
        auto pos=sub_086bdf0(npc).m_pos;
        return Unk_SV(sub_0748160(0,&pos,radius));
    }
    return {};
}

// @func 0x00151cb0
Unk_ScriptValue sub_0151cb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto target=(BoundFrame*)args.sub_0811b90(g_1520710,g_1520714);
    if (npc && target) return Unk_SV(sub_00c2f30(npc,target));
    return {};
}

// @func 0x00151d50
Unk_ScriptValue sub_0151d50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float maxTime=0;
    if (npc) {
        for (int i=0;i<8;i++) {
            float t=field<I32>(npc,0x4288+i*4)/300.0f;
            if (t>maxTime) maxTime=t;
        }
    }
    return Unk_SVFloat(maxTime);
}

// @func 0x00151e50
Unk_ScriptValue sub_0151e50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float duration=args.NextFloat(-1,g_1520714);
    if (npc) {
        auto pos=npc->m_boundFrame.GetLocatorWs().m_pos;
        pos.m+=_mm_setr_ps(0,1.5f,0,1.5f);
        npcHudWarning(g_15ff120,&pos,duration);
    }
    return {};
}

// @func 0x00151f20
Unk_ScriptValue sub_0151f20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=args.sub_0812940(g_1520710,g_1520714);
    U32 id=args.sub_0811a90(0,g_1520714);
    if (npc && id) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            return Unk_SV(npcLimb890(limbs,&hit));
        }
    }
    return {};
}

// @func 0x00151ff0
Unk_ScriptValue sub_0151ff0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (npc) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            return Unk_SV(npcLimb8d0(limbs,&hit));
        }
    }
    return {};
}

// @func 0x001520c0
Unk_ScriptValue sub_01520c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    auto impulse=(Unk_Vec4*)args.sub_0811b90(g_1647b94,g_1520714);
    U32 kind=args.NextStringId(g_1647b94,g_1520714);
    if (npc) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            if (impulse) {
                hit.m_impulse=*impulse;
                hit.m_kind=kind;
                hit.field_20=0;
            }
            return Unk_SV(limbs->sub_01adc90(&hit));
        }
    }
    return {};
}

// @func 0x001521e0
Unk_ScriptValue sub_01521e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (npc) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            return Unk_SV(npcLimb0a0(limbs,&hit));
        }
    }
    return {};
}

// @func 0x001522b0
Unk_ScriptValue sub_01522b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (npc) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            return Unk_SV(limbs->sub_01ad100(&hit));
        }
    }
    return {};
}

// @func 0x00152380
Unk_ScriptValue sub_0152380(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=0x9c4fb3b0;
    if (npc) {
        if (auto limbs=slot<Dismemberment*>(npc,0x780)) {
            Unk_DismembermentHit hit={id,0,{},Unk_Vec4(_mm_setzero_ps()),1,1,0};
            return Unk_SV(npcLimb890(limbs,&hit));
        }
    }
    return {};
}

// @func 0x00152430
Unk_ScriptValue sub_0152430(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return Unk_SV(0x6e972d2a);
    if (sub_00c2c70(npc)) return Unk_SV(0x6299e3f0);
    return Unk_SV(slot<bool>(npc,0xc48) ? 0x465123bf : 0x41c84248);
}

// @func 0x001524d0
Unk_ScriptValue sub_01524d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        auto entries=field<U8*>(npc,0xcb0);
        U64 count=field<U64>(npc,0xcc0),first=0;
        for (I32 remaining=count;remaining>0;) {
            I32 delta=remaining/2;
            if (field<U32>(entries,(first+delta)*24)<0xa92f733b) {
                first+=delta+1;
                remaining-=delta+1;
            } else remaining=delta;
        }
        if (first==count || field<U32>(entries,first*24)!=0xa92f733b) first=count;
        float value=sub_0bed080((BoxedValue*)(entries+first*24+8),-1);
        return Unk_SV(value>=0 && value<1);
    }
    return {};
}

// @func 0x001525e0
Unk_ScriptValue sub_01525e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto ctrl=field<void*>(npc,0x610)) {
            if (auto light=field<void*>(field<void*>(ctrl,8),0xb8)) return Unk_SV(slot<bool>(light,0xa8));
        }
    }
    return {};
}

// @func 0x00152670
Unk_ScriptValue sub_0152670(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto ctrl=field<void*>(npc,0x610)) {
            if (auto light=field<void*>(field<void*>(ctrl,8),0xb8)) return Unk_SV(slot<bool>(light,0x98));
        }
    }
    return {};
}

// @func 0x00152700
Unk_ScriptValue sub_0152700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 type=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    if (npc) {
        if (field<U32>(npc,0x11ac)!=type) {
            sub_0874c40(type,false);
            field<U32>(npc,0x11ac)=type;
            field<U32>(npc,0x11b0)=type;
            field<U32>(npc,0x668)=type;
        }
        return Unk_SV(1);
    }
    return {};
}

// @func 0x001527c0
Unk_ScriptValue sub_01527c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 type=sub_0866ec0(args.sub_08119f0(1,g_1520714));
    if (npc) {
        if (field<U32>(npc,0x11b0)!=type) {
            field<U32>(npc,0x11b0)=type;
            sub_0874c40(type,false);
        }
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00152870
Unk_ScriptValue sub_0152870(int argc, Unk_ScriptValue* argv, const void* self)
{
    U8 initial=0;
    sub_0bcb980(g_15761d0+0x1c,&initial);
    npcTimedSetting(g_15761d0+0x1c,0xc4f880f5);
    return {};
}

// @func 0x001528d0
Unk_ScriptValue sub_01528d0(int argc, Unk_ScriptValue* argv, const void* self)
{
    U8 initial=0;
    sub_0bcb980(g_1512c18+0xc2,&initial);
    sub_0bcb980(&g_15f769c,&initial);
    npcTimedSetting(g_1512c18+0xc2,0xed79cd20);
    npcTimedSetting(&g_15f769c,0xed79cd20);
    return {};
}

// @func 0x00152980
Unk_ScriptValue sub_0152980(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    float distance=args.NextFloat(5,g_1520714);
    if (npc) {
        if (field<float>(npc,0x11a0)!=distance) field<float>(npc,0x11a0)=distance;
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00152a30
Unk_ScriptValue sub_0152a30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc?field<U32>(npc,0x11a0):0xbf800000);
}

// @func 0x00152aa0
Unk_ScriptValue sub_0152aa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    bool force = args.sub_08119d0(false, g_1520714);
    if (npc)
        sub_00a1b10(npc, force, "", 0, "");
    return {};
}

// @func 0x00152b40
Unk_ScriptValue sub_0152b40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    bool evade = args.sub_08119d0(false, g_1520714);
    if (npc)
        sub_00a1ae0(npc, evade);
    return {};
}

// @func 0x00152bd0
Unk_ScriptValue sub_0152bd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    Character* npc = sub_00431f0(&args, g_1520710, g_1520714, true);
    bool gesture = args.sub_08119d0(false, g_1520714);
    if (npc) {
        void* components = field<void*>(field<void*>(npc, 0x610), 8);
        void* p = field<void*>(components, 0xa8);
        if (p) {
            using Method = void (*)(void*, bool);
            field<Method>(field<void*>(p, 0), 0x90)(p, gesture);
        }
    }
    return {};
}

// @func 0x00152c70
Unk_ScriptValue sub_0152c70(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U64 result=0;   // Q14: the result is defaulted before the test, as the original zeroes it first
    if (npc) result=sub_086b7d0((Unk_NavCharacter*)npc);
    return Unk_SV(result);
}

// @func 0x00152ce0
Unk_ScriptValue sub_0152ce0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (!npc) return {};
    auto ap=slot<void*>(npc,0x850);
    if (!ap) return {};
    switch (field<U32>(ap,8)) {
    case 0xac710200: {
        static const U32 ids[]={0x26e3c909,0x567cb273,0x97ffec56,0xe760972c,0x3733e90b};
        U32 i=field<U32>(ap,0xc4);
        return Unk_SV(i<5 ? ids[i] : 0);
    }
    case 0xac710201: return Unk_SV(0x1ffbb3f7);
    case 0xac710202: return Unk_SV(0x9d4cb1fc);
    case 0xac710203: return Unk_SV(0x1130be8d);
    case 0xac710204: return Unk_SV(0x2e888c65);
    case 0xac710205: return Unk_SV(0x75b0f5f4);
    case 0xac710206: return Unk_SV(0xf01fbfc8);
    }
    return {};
}

// @func 0x00152dd0
Unk_ScriptValue sub_0152dd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1647b94,g_1647b98,true);
    if (npc) {
        auto result=npcMessage(npc,0xe03a32);
        return Unk_SV(result.m_type && U8(result.m_value));
    }
    return {};
}

// @func 0x00152ee0
static Unk_ScriptValue sub_0152ee0(Character* npc,U32 id)
{
    if (!npc) return {};
    auto props=field<void*>(npc,0xf28);
    if (!props) return {};
    auto prop=npcPropAt(props,npcPropIndex(props,id));
    if (prop==slot<Process*>(npc,0x718)) return Unk_SV(1);
    auto control=slot<void*>(field<void*>(npc,0x610),0x40);
    I32 previous=slot<I32>(control,0xa0);
    slot<void>(control,0xa8,0,0,0);
    bool ok=sub_01be290(props,id);
    slot<void>(control,0x150);
    if (previous==1) slot<void>(control,0xa8,1,0,0);
    return Unk_SV(ok);
}

// @func 0x00152fc0
Unk_ScriptValue sub_0152fc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return sub_0152ee0(npc,args.NextStringId(g_1520710,g_1520714));
}

// @func 0x00153050
Unk_ScriptValue sub_0153050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto skill=slot<U32*>(npc,0xd30)) return sub_0152ee0(npc,*skill);
        sub_0776d40(&g_1642b90,"npc-reset-primary-weapon: npc has no weapon-skill: %s\n",slot<const char*>(npc,0x30));
    }
    return {};
}

// @func 0x00153110
Unk_ScriptValue sub_0153110(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto pos=args.sub_0811b90(g_1520710,g_1520714);
    auto rot=args.sub_0811b90(g_1520710,g_1520714);
    auto group=sub_0762560(sub_0761c10(),-1);
    auto track=sub_0762610(sub_0761c10(),-1);
    if (pos && rot && group && track) {
        auto sender=npcHandle(GetContextProcess());
        auto target=npcHandle(npc);
        auto a=boxedPointer((void*)pos,10);
        auto b=boxedPointer((void*)rot,11);
        Unk_BoxedValue c={trackIndex(track),0,3},empty={},result;
        sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0xd394ceba,target.m_pRec,target.m_id,&a,&b,&c,&empty);
        waitForSignal("wait-npc-turret-aim-point");
        sub_0bbd5a0(argv);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00153320
Unk_ScriptValue sub_0153320(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (auto prop=npcProp(npc,id)) return Unk_SV(field<U32>(prop,0xa8));
    return {};
}

// @func 0x001533e0
Unk_ScriptValue sub_01533e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto obj=args.sub_0812890(g_1520710,g_1520714);
    if (npc && obj) {
        if (auto entity=GetEntityAssociatedWithGameObject(field<void*>(npc,0xf40),npcHandle(obj)))
            return Unk_SVFloat(sub_020f2a0(entity).m_value/300.0f);
    }
    return Unk_SVFloat(FLT_MAX);
}

// @func 0x001534b0
Unk_ScriptValue sub_01534b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) {
        if (auto ap=slot<void*>(npc,0x850)) return Unk_SV(field<U32>(ap,8)==0xac710200);
    }
    return {};
}

// @func 0x00153540
Unk_ScriptValue sub_0153540(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    bool enabled=args.sub_08119d0(true,g_1520714);
    if (npc) {
        auto& flags=field<U64>(npc,0xcd0);
        flags=(flags&~U64(32))|(U64(enabled)<<5);
        return Unk_SV(1);
    }
    return {};
}

// @func 0x00153600
Unk_ScriptValue sub_0153600(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,3);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    U32 parent=args.NextStringId(g_1520710,g_1520714);
    if (auto prop=npcProp(npc,id)) ((NdAttachableObject*)prop)->sub_07d5010(parent);
    return {};
}

// @func 0x001536e0
Unk_ScriptValue sub_01536e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    U32 id=args.NextStringId(g_1520710,g_1520714);
    if (!npc || !id) return {};
    auto props=field<void*>(npc,0xf28);
    if (!props) return {};
    if (npcPropIndex(props,id)>=0) return Unk_SV(1);
    auto map=(Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f,nullptr);
    auto entry=map ? (void**)sub_0bc4820(map,id) : nullptr;
    if (entry && *entry) {
        if (auto prop=npcSpawnProp(props,*entry)) {
            npcGiveDefinition(props,prop,*entry);
            return Unk_SV(1);
        }
        sub_0776d40(&g_1642b90,"npc-spawn-prop: Npc '%s' failed to create prop '%s' process!\n",slot<const char*>(npc,0x30),"");
    } else sub_0776d40(&g_1642b90,"npc-spawn-prop: Npc '%s' couldn't find prop id '%s' in prop map!\n",slot<const char*>(npc,0x30),"");
    return {};
}

// @func 0x00153830
Unk_ScriptValue sub_0153830(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    if (npc) field<U8>(npc,0x10e8)=1;
    return {};
}

// @func 0x001538a0
Unk_ScriptValue sub_01538a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    return Unk_SV(npc!=nullptr);
}

// @func 0x00153910
Unk_ScriptValue sub_0153910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,1);
    U32 id=args.sub_0811a90(0xac115605,g_1520714);
    if (auto npc=sub_0095ba0(sub_0a75a60(sub_0a73e90()))) {
        alignas(16) U8 selector[32];
        npcSpeaker(selector,npc,0,0,0);
        sub_00173a0(g_1565d90,id,(Unk_SpeakerSelector*)selector,nullptr,nullptr);
    }
    return {};
}

// @func 0x001539c0
Unk_ScriptValue sub_01539c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc,argv,self,2);
    auto npc=sub_00431f0(&args,g_1520710,g_1520714,true);
    auto format=(const char*)args.sub_0811b90(g_1520710,g_1520714);
    if (npc && format) {
        char text[0x800];
        sub_08284f0(text,sizeof(text),format,&args);
    }
    return {};
}

static Unk_ScriptNativeRecord npcBindings[330];
// @func 0x00153a70 sym=_GLOBAL__sub_I_npc_script_funcs.cpp
static struct Unk_NpcBindings {
    Unk_NpcBindings()
    {
        g_157ba80=0;
        g_157ba84=150;
        g_157ba88=g_157ba8c=300;

        RECON_REGISTER_NATIVE(npcBindings[0],"c-spawn-npc",sub_013fcb0);

        RECON_REGISTER_NATIVE(npcBindings[1],"restore-npc",sub_013ffc0);

        RECON_REGISTER_NATIVE(npcBindings[2],"restore-npc-from-limbo",sub_0140440);

        RECON_REGISTER_NATIVE(npcBindings[3],"c-spawn-npc-limbo",sub_0140570);

        RECON_REGISTER_NATIVE(npcBindings[4],"c-spawn-npc*",sub_0140860);

        RECON_REGISTER_NATIVE(npcBindings[5],"remove-defunct-npcs",sub_0140b20);

        RECON_REGISTER_NATIVE(npcBindings[6],"npc-allow-camera-clip-during-igc",sub_0140ed0);

        RECON_REGISTER_NATIVE(npcBindings[7],"npc-mark-as-defunct",sub_0140f50);

        RECON_REGISTER_NATIVE(npcBindings[8],"npc-set-default-to-search",sub_0140fc0);

        RECON_REGISTER_NATIVE(npcBindings[9],"npc-my-battle-manager-id",sub_0141070);

        RECON_REGISTER_NATIVE(npcBindings[10],"debug-caption",sub_0141160);

        RECON_REGISTER_NATIVE(npcBindings[11],"npc-send-to-limbo",sub_0141260);

        RECON_REGISTER_NATIVE(npcBindings[12],"npc-is-initial-spawn",sub_0141320);

        RECON_REGISTER_NATIVE(npcBindings[13],"npc-get-limbo-restore-state",sub_0141410);

        RECON_REGISTER_NATIVE(npcBindings[14],"npc-set-combat-params",sub_0141500);

        RECON_REGISTER_NATIVE(npcBindings[15],"npc-smart-look-around",sub_0141590);

        RECON_REGISTER_NATIVE(npcBindings[16],"point-at",sub_0141670);

        RECON_REGISTER_NATIVE(npcBindings[17],"point-at-object",sub_01417c0);

        RECON_REGISTER_NATIVE(npcBindings[18],"clear-point-at",sub_0141940);

        RECON_REGISTER_NATIVE(npcBindings[19],"npc-die",sub_0141a50);

        RECON_REGISTER_NATIVE(npcBindings[20],"npc-disable-ragdoll",sub_0141bc0);

        RECON_REGISTER_NATIVE(npcBindings[21],"all-enemy-npcs-die",sub_0141c40);

        RECON_REGISTER_NATIVE(npcBindings[22],"npcs-get-player-position",DcNpcsGetPlayerPosition);

        RECON_REGISTER_NATIVE(npcBindings[23],"npc-set-combat-behavior",sub_0141d30);

        RECON_REGISTER_NATIVE(npcBindings[24],"npc-set-targeting-params",DcNpcSetTargetingParams);

        RECON_REGISTER_NATIVE(npcBindings[25],"npc-set-outer-cover-frustum-angle",sub_0141e00);

        RECON_REGISTER_NATIVE(npcBindings[26],"npc-set-inner-cover-frustum-angle",sub_0141eb0);

        RECON_REGISTER_NATIVE(npcBindings[27],"npc-set-friend-in-line-of-fire-radius",sub_0141f60);

        RECON_REGISTER_NATIVE(npcBindings[28],"npc-use-closest-cover",sub_0142050);

        RECON_REGISTER_NATIVE(npcBindings[29],"wait-npc-use-closest-cover",sub_0142140);

        RECON_REGISTER_NATIVE(npcBindings[30],"npc-use-closest-perch",sub_0142270);

        RECON_REGISTER_NATIVE(npcBindings[31],"wait-npc-use-closest-perch",sub_0142360);

        RECON_REGISTER_NATIVE(npcBindings[32],"npc-cover-throw-grenade-anim",sub_0142490);

        RECON_REGISTER_NATIVE(npcBindings[33],"npc-use-cinematic-action-pack",sub_0142520);

        RECON_REGISTER_NATIVE(npcBindings[34],"wait-npc-use-cinematic-action-pack",sub_0142710);

        RECON_REGISTER_NATIVE(npcBindings[35],"npc-enable-grenade-friend-check",sub_0142780);

        RECON_REGISTER_NATIVE(npcBindings[36],"npc-killed?",sub_0142860);

        RECON_REGISTER_NATIVE(npcBindings[37],"npc-spawned?",sub_0142910);

        RECON_REGISTER_NATIVE(npcBindings[38],"npc-alive?",sub_0142980);

        RECON_REGISTER_NATIVE(npcBindings[39],"npc-infected-threat?",sub_0142a80);

        RECON_REGISTER_NATIVE(npcBindings[40],"npc-lobotomised?",sub_0142af0);

        RECON_REGISTER_NATIVE(npcBindings[41],"npc-enable-skill",sub_0142b60);

        RECON_REGISTER_NATIVE(npcBindings[42],"npc-disable-skill",sub_0142c10);

        RECON_REGISTER_NATIVE(npcBindings[43],"npc-using-skill?",sub_0142cc0);

        RECON_REGISTER_NATIVE(npcBindings[44],"npc-stop-script",sub_0142d70);

        RECON_REGISTER_NATIVE(npcBindings[45],"npc-using-motion-type?",sub_0143070);

        RECON_REGISTER_NATIVE(npcBindings[46],"npc-add-traversal-skill",sub_0143110);

        RECON_REGISTER_NATIVE(npcBindings[47],"npc-remove-traversal-skill",sub_01431a0);

        RECON_REGISTER_NATIVE(npcBindings[48],"npc-infected-set-patrol-route",sub_0143230);

        RECON_REGISTER_NATIVE(npcBindings[49],"npc-set-patrol-search",sub_0143320);

        RECON_REGISTER_NATIVE(npcBindings[50],"wait-npc-patrol",sub_01433b0);

        RECON_REGISTER_NATIVE(npcBindings[51],"net-npc-patrol",sub_01434b0);

        RECON_REGISTER_NATIVE(npcBindings[52],"wait-npc-patrol-search",sub_01435b0);

        RECON_REGISTER_NATIVE(npcBindings[53],"npc-patrol-search?",sub_01436b0);

        RECON_REGISTER_NATIVE(npcBindings[54],"wait-npc-scavenge",sub_0143720);

        RECON_REGISTER_NATIVE(npcBindings[55],"npc-set-emotion",sub_0143880);

        RECON_REGISTER_NATIVE(npcBindings[56],"npc-set-ignore",sub_0143930);

        RECON_REGISTER_NATIVE(npcBindings[57],"npc-set-allow-adjust-head-to-nav-map",sub_01439c0);

        RECON_REGISTER_NATIVE(npcBindings[58],"npc-set-find-nav-mesh-y-threshold",sub_0143a60);

        RECON_REGISTER_NATIVE(npcBindings[59],"npc-enable-character-collider",sub_0143b00);

        RECON_REGISTER_NATIVE(npcBindings[60],"npc-disable-character-collider",sub_0143b70);

        RECON_REGISTER_NATIVE(npcBindings[61],"remove-nav-mesh-crouch-constraint",sub_0143be0);

        RECON_REGISTER_NATIVE(npcBindings[62],"npc-force-strafe",sub_0143c70);

        RECON_REGISTER_NATIVE(npcBindings[63],"npc-disallow-strafe",sub_0143d10);

        RECON_REGISTER_NATIVE(npcBindings[64],"npc-enable-block-first-tap-delay",sub_0143db0);

        RECON_REGISTER_NATIVE(npcBindings[65],"npc-set-zone-region",sub_0143e40);

        RECON_REGISTER_NATIVE(npcBindings[66],"npc-set-zone-marker",sub_0143f50);

        RECON_REGISTER_NATIVE(npcBindings[67],"npc-lock-to-zone",sub_0144080);

        RECON_REGISTER_NATIVE(npcBindings[68],"npc-clear-zone",sub_0144170);

        RECON_REGISTER_NATIVE(npcBindings[69],"npc-set-zone-center-and-radius",sub_0144260);

        g_157ba90.m=_mm_setzero_ps();

        RECON_REGISTER_NATIVE(npcBindings[70],"npc-get-zone-center",sub_01443b0);

        RECON_REGISTER_NATIVE(npcBindings[71],"get-npc-search-target-point",sub_0144490);

        RECON_REGISTER_NATIVE(npcBindings[72],"get-search-dead-body-point",sub_0144580);

        RECON_REGISTER_NATIVE(npcBindings[73],"get-gesture-name-from-speaker-direction-and-weapon-type",sub_0144660);

        RECON_REGISTER_NATIVE(npcBindings[74],"npc-get-time-since-saw-entity",sub_01448a0);

        RECON_REGISTER_NATIVE(npcBindings[75],"npc-get-random-point-in-zone",sub_0144980);

        RECON_REGISTER_NATIVE(npcBindings[76],"npc-reject-request-to-investigate",sub_0144b50);

        RECON_REGISTER_NATIVE(npcBindings[77],"npc-reject-request-to-return-from-investigate",sub_0144bc0);

        RECON_REGISTER_NATIVE(npcBindings[78],"npc-is-missing?",sub_0144c30);

        RECON_REGISTER_NATIVE(npcBindings[79],"npc-check-for-missing-friends",sub_0144cd0);

        RECON_REGISTER_NATIVE(npcBindings[80],"npc-target-in-zone?",sub_01451e0);

        RECON_REGISTER_NATIVE(npcBindings[81],"npc-in-combat?",sub_0145260);

        RECON_REGISTER_NATIVE(npcBindings[82],"npc-combat-behavior-time",sub_01452e0);

        RECON_REGISTER_NATIVE(npcBindings[83],"npc-set-movement-speed-scale",sub_0145370);

        RECON_REGISTER_NATIVE(npcBindings[84],"npc-set-zone-update-method",sub_0145410);

        RECON_REGISTER_NATIVE(npcBindings[85],"npc-set-zone-center-object",sub_0145520);

        RECON_REGISTER_NATIVE(npcBindings[86],"npc-grab-object",sub_0145660);

        RECON_REGISTER_NATIVE(npcBindings[87],"npc-drop-object",sub_0145810);

        RECON_REGISTER_NATIVE(npcBindings[88],"npc-destroy-held-object",sub_0145900);

        RECON_REGISTER_NATIVE(npcBindings[89],"npc-set-perfect-aim",sub_01459f0);

        RECON_REGISTER_NATIVE(npcBindings[90],"npc-set-to-player-faction",sub_0145ad0);

        RECON_REGISTER_NATIVE(npcBindings[91],"npc-make-others-aware-of",DcNpcMakeOthersAwareOf);

        RECON_REGISTER_NATIVE(npcBindings[92],"npc-enable-shooting",sub_0145b90);

        RECON_REGISTER_NATIVE(npcBindings[93],"npc-set-shot-damage-multiplier",sub_0145c70);

        RECON_REGISTER_NATIVE(npcBindings[94],"throw-grenade",sub_0145e80);

        RECON_REGISTER_NATIVE(npcBindings[95],"npc-throw-grenade-at-player",sub_0146030);

        RECON_REGISTER_NATIVE(npcBindings[96],"npc-set-vehicle",sub_0146190);

        RECON_REGISTER_NATIVE(npcBindings[97],"npc-set-turret",sub_0146240);

        RECON_REGISTER_NATIVE(npcBindings[98],"npc-set-gunner",sub_0146320);

        RECON_REGISTER_NATIVE(npcBindings[99],"npc-set-defend-point",sub_01463d0);

        RECON_REGISTER_NATIVE(npcBindings[100],"npc-clear-defend-point",sub_01464e0);

        RECON_REGISTER_NATIVE(npcBindings[101],"npc-set-com-group-id",sub_01465d0);

        RECON_REGISTER_NATIVE(npcBindings[102],"npc-get-time-since-in-investigate",sub_0146650);

        RECON_REGISTER_NATIVE(npcBindings[103],"npc-is-aware-of?",sub_01466e0);

        RECON_REGISTER_NATIVE(npcBindings[104],"npc-make-aware-of",sub_01468f0);

        RECON_REGISTER_NATIVE(npcBindings[105],"npc-combat-investigate",sub_0146a30);

        RECON_REGISTER_NATIVE(npcBindings[106],"npc-make-aware-of-at",sub_0146b70);

        RECON_REGISTER_NATIVE(npcBindings[107],"npc-forget-target",sub_0146cd0);

        RECON_REGISTER_NATIVE(npcBindings[108],"npc-start-search",sub_0146d50);

        RECON_REGISTER_NATIVE(npcBindings[109],"npc-search",sub_0146e70);

        RECON_REGISTER_NATIVE(npcBindings[110],"npc-search-zone",sub_0147070);

        RECON_REGISTER_NATIVE(npcBindings[111],"enable-npc-search-update-dialog",sub_0147290);

        RECON_REGISTER_NATIVE(npcBindings[112],"npc-can-see?",sub_0147350);

        RECON_REGISTER_NATIVE(npcBindings[113],"npc-can-see-target?",sub_0147420);

        RECON_REGISTER_NATIVE(npcBindings[114],"npc-has-confirmed-status?",sub_01474c0);

        RECON_REGISTER_NATIVE(npcBindings[115],"npc-set-demeanor",sub_0147550);

        RECON_REGISTER_NATIVE(npcBindings[116],"npc-get-demeanor",sub_01476b0);

        RECON_REGISTER_NATIVE(npcBindings[117],"npc-in-limbo?",sub_0147730);

        RECON_REGISTER_NATIVE(npcBindings[118],"npc-teleport-to",sub_0147800);

        RECON_REGISTER_NATIVE(npcBindings[119],"npc-move-to-dynamic-speed",sub_0147970);

        RECON_REGISTER_NATIVE(npcBindings[120],"wait-npc-move-to-dynamic-speed",sub_0147ec0);

        RECON_REGISTER_NATIVE(npcBindings[121],"npc-move-to-dynamic-speed-plane",sub_0148030);

        RECON_REGISTER_NATIVE(npcBindings[122],"wait-npc-move-to-dynamic-speed-plane",sub_01481d0);

        RECON_REGISTER_NATIVE(npcBindings[123],"npc-move-to-dynamic-speed-goal",sub_0148370);

        RECON_REGISTER_NATIVE(npcBindings[124],"wait-npc-move-to-dynamic-speed-goal",sub_01484e0);

        RECON_REGISTER_NATIVE(npcBindings[125],"npc-move-to",sub_0148650);

        RECON_REGISTER_NATIVE(npcBindings[126],"set-global-fight-params",sub_0148750);

        RECON_REGISTER_NATIVE(npcBindings[127],"wait-npc",sub_01487c0);

        RECON_REGISTER_NATIVE(npcBindings[128],"wait-npc-move-to",sub_01488e0);

        RECON_REGISTER_NATIVE(npcBindings[129],"npc-move-to-in-search",sub_01489e0);

        RECON_REGISTER_NATIVE(npcBindings[130],"wait-npc-move-to-in-search",sub_0148ad0);

        RECON_REGISTER_NATIVE(npcBindings[131],"npc-move-to-player",sub_0148bc0);

        RECON_REGISTER_NATIVE(npcBindings[132],"wait-npc-move-to-player",sub_0148c70);

        RECON_REGISTER_NATIVE(npcBindings[133],"npc-give-player",sub_0148d70);

        RECON_REGISTER_NATIVE(npcBindings[134],"wait-npc-give-player",sub_0148e80);

        RECON_REGISTER_NATIVE(npcBindings[135],"npc-move-to-spawner",sub_0148fd0);

        RECON_REGISTER_NATIVE(npcBindings[136],"wait-npc-move-to-spawner",sub_01493a0);

        RECON_REGISTER_NATIVE(npcBindings[137],"npc-move-to-spawner-in-search",sub_0149410);

        RECON_REGISTER_NATIVE(npcBindings[138],"wait-npc-move-to-spawner-in-search",sub_0149490);

        RECON_REGISTER_NATIVE(npcBindings[139],"npc-move-to-entry",sub_0149520);

        RECON_REGISTER_NATIVE(npcBindings[140],"wait-npc-move-to-entry",sub_0149a60);

        RECON_REGISTER_NATIVE(npcBindings[141],"npc-stand-and-shoot",sub_0149ad0);

        RECON_REGISTER_NATIVE(npcBindings[142],"npc-move-through-tap",sub_0149bb0);

        RECON_REGISTER_NATIVE(npcBindings[143],"wait-npc-move-through-tap",sub_014a030);

        RECON_REGISTER_NATIVE(npcBindings[144],"npc-teleport-to-ap",sub_014a0a0);

        RECON_REGISTER_NATIVE(npcBindings[145],"npc-stop",sub_014a170);

        RECON_REGISTER_NATIVE(npcBindings[146],"npc-fire-weapon",sub_014a260);

        RECON_REGISTER_NATIVE(npcBindings[147],"npc-reload-weapon",sub_014a300);

        RECON_REGISTER_NATIVE(npcBindings[148],"npc-aim-at-point",sub_014a3d0);

        RECON_REGISTER_NATIVE(npcBindings[149],"wait-npc-aim-at-point",sub_014a4d0);

        RECON_REGISTER_NATIVE(npcBindings[150],"npc-aim-at-object",sub_014a610);

        RECON_REGISTER_NATIVE(npcBindings[151],"wait-npc-aim-at-object",sub_014a720);

        RECON_REGISTER_NATIVE(npcBindings[152],"wait-npc-surprise",sub_014a860);

        RECON_REGISTER_NATIVE(npcBindings[153],"npc-surprise",sub_014a980);

        RECON_REGISTER_NATIVE(npcBindings[154],"npc-stop-aiming",sub_014aa80);

        RECON_REGISTER_NATIVE(npcBindings[155],"npc-lower-weapon",DcNpcLowerWeapon);

        RECON_REGISTER_NATIVE(npcBindings[156],"npc-set-hearing-multiplier",sub_014ab90);

        RECON_REGISTER_NATIVE(npcBindings[157],"npc-set-distraction-hearing-multiplier",sub_014ac20);

        RECON_REGISTER_NATIVE(npcBindings[158],"npc-sniper-set-watch-area",sub_014acb0);

        RECON_REGISTER_NATIVE(npcBindings[159],"npc-sniper-disable-watch-area",sub_014ad70);

        RECON_REGISTER_NATIVE(npcBindings[160],"npc-is-nav-map-position-blocked?",sub_014ae00);

        RECON_REGISTER_NATIVE(npcBindings[161],"npc-group-alive-count",sub_014af70);

        RECON_REGISTER_NATIVE(npcBindings[162],"npc-group-spawned-count",sub_014b130);

        RECON_REGISTER_NATIVE(npcBindings[163],"npc-group-dead-count",DcNpcGroupDeadCount);

        RECON_REGISTER_NATIVE(npcBindings[164],"npc-group-find-first-alive",sub_014b2a0);

        RECON_REGISTER_NATIVE(npcBindings[165],"npc-prefer-target",sub_014b460);

        RECON_REGISTER_NATIVE(npcBindings[166],"npc-nonprefer-target",sub_014b500);

        RECON_REGISTER_NATIVE(npcBindings[167],"npc-swap-with-ragdoll",sub_014b5a0);

        RECON_REGISTER_NATIVE(npcBindings[168],"npc-set-corpse-timeout",sub_014b670);

        RECON_REGISTER_NATIVE(npcBindings[169],"kill-all-ragdolls-in-region",sub_014b740);

        RECON_REGISTER_NATIVE(npcBindings[170],"npc-disable-ragdoll-corpses",sub_014b860);

        RECON_REGISTER_NATIVE(npcBindings[171],"set-searchmap-diffusion-speed",sub_014b8c0);

        RECON_REGISTER_NATIVE(npcBindings[172],"npc-drop-weapon",sub_014b940);

        RECON_REGISTER_NATIVE(npcBindings[173],"npc-take-weapon",sub_014ba10);

        RECON_REGISTER_NATIVE(npcBindings[174],"npc-give-weapon",sub_014bbd0);

        RECON_REGISTER_NATIVE(npcBindings[175],"npc-drive-vehicle-to-point",sub_014bc80);

        RECON_REGISTER_NATIVE(npcBindings[176],"npc-drive-return-to-patrol-timeout",sub_014bd70);

        RECON_REGISTER_NATIVE(npcBindings[177],"npc-make-listen-mode-noise",sub_014be60);

        RECON_REGISTER_NATIVE(npcBindings[178],"npc-make-loud-listen-mode-noise",sub_014bef0);

        RECON_REGISTER_NATIVE(npcBindings[179],"npc-set-show-listen-mode-ally-icon",sub_014bf80);

        RECON_REGISTER_NATIVE(npcBindings[180],"npc-set-weapon-visible",sub_014c000);

        RECON_REGISTER_NATIVE(npcBindings[181],"npc-has-firearm?",sub_014c110);

        RECON_REGISTER_NATIVE(npcBindings[182],"npc-has-grenades?",sub_014c1d0);

        RECON_REGISTER_NATIVE(npcBindings[183],"set-health-parameters",sub_014c240);

        RECON_REGISTER_NATIVE(npcBindings[184],"npc-change-vision-settings",sub_014c3b0);

        RECON_REGISTER_NATIVE(npcBindings[185],"npc-attach-to-battle-manager",sub_014c450);

        RECON_REGISTER_NATIVE(npcBindings[186],"npc-update-move-dest",sub_014c5b0);

        RECON_REGISTER_NATIVE(npcBindings[187],"npc-set-accuracy-multiplier",sub_014c660);

        RECON_REGISTER_NATIVE(npcBindings[188],"npc-in-melee-with-player?",sub_014c6f0);

        RECON_REGISTER_NATIVE(npcBindings[189],"npc-entered-action-pack?",sub_014c7c0);

        RECON_REGISTER_NATIVE(npcBindings[190],"spawn-dynamic-contextual-look-hint",sub_014c840);

        RECON_REGISTER_NATIVE(npcBindings[191],"npc-allow-weapon-drop",sub_014c8c0);

        RECON_REGISTER_NATIVE(npcBindings[192],"npc-set-allow-lose-target-out-of-zone",sub_014c970);

        RECON_REGISTER_NATIVE(npcBindings[193],"npc-turn-to",sub_014ca20);

        RECON_REGISTER_NATIVE(npcBindings[194],"wait-npc-turn-to",sub_014cae0);

        RECON_REGISTER_NATIVE(npcBindings[195],"wait-for-npc-not-busy",sub_014cc30);

        RECON_REGISTER_NATIVE(npcBindings[196],"npc-has-entities?",sub_014cd40);

        RECON_REGISTER_NATIVE(npcBindings[197],"npc-is-on-nav-mesh?",sub_014cdd0);

        RECON_REGISTER_NATIVE(npcBindings[198],"npc-is-player-in-front?",sub_014ce50);

        RECON_REGISTER_NATIVE(npcBindings[199],"npc-play-facial-anim",sub_014d070);

        RECON_REGISTER_NATIVE(npcBindings[200],"npc-alive-count",sub_014d1e0);

        RECON_REGISTER_NATIVE(npcBindings[201],"npc-max-count",sub_014d250);

        RECON_REGISTER_NATIVE(npcBindings[202],"npc-limbo-count",sub_014d260);

        RECON_REGISTER_NATIVE(npcBindings[203],"npc-throw",sub_014d2e0);

        RECON_REGISTER_NATIVE(npcBindings[204],"wait-npc-throw",sub_014d3c0);

        RECON_REGISTER_NATIVE(npcBindings[205],"npc-max-limbo-count",sub_014d4c0);

        RECON_REGISTER_NATIVE(npcBindings[206],"npc-clear-limbo-records",sub_014d4d0);

        RECON_REGISTER_NATIVE(npcBindings[207],"npc-clear-limbo-records-for-npc",sub_014d550);

        RECON_REGISTER_NATIVE(npcBindings[208],"npc-is-in-scripted-anim?",sub_014d610);

        RECON_REGISTER_NATIVE(npcBindings[209],"npc-fired-recently?",sub_014d680);

        RECON_REGISTER_NATIVE(npcBindings[210],"npc-playing-scripted-animation?",sub_014d700);

        RECON_REGISTER_NATIVE(npcBindings[211],"npc-set-remap",sub_014d770);

        RECON_REGISTER_NATIVE(npcBindings[212],"enable-melee-target",sub_014d8d0);

        RECON_REGISTER_NATIVE(npcBindings[213],"npc-shoot-and-kill-target",sub_014d960);

        RECON_REGISTER_NATIVE(npcBindings[214],"npc-enable-player-shoving",sub_014db00);

        RECON_REGISTER_NATIVE(npcBindings[215],"npc-get-look-id",sub_014dba0);

        RECON_REGISTER_NATIVE(npcBindings[216],"npc-get-melee-type",sub_014dc60);

        RECON_REGISTER_NATIVE(npcBindings[217],"npc-get-motion-type",sub_014dcf0);

        RECON_REGISTER_NATIVE(npcBindings[218],"npc-weapon-down",sub_014dd70);

        RECON_REGISTER_NATIVE(npcBindings[219],"npc-weapon-up",sub_014ddf0);

        RECON_REGISTER_NATIVE(npcBindings[220],"npc-holster-weapon",sub_014de70);

        RECON_REGISTER_NATIVE(npcBindings[221],"wait-npc-holster-weapon",sub_014df50);

        RECON_REGISTER_NATIVE(npcBindings[222],"npc-kill",sub_014e080);

        RECON_REGISTER_NATIVE(npcBindings[223],"npc-audio-gameplay-event",sub_014e170);

        RECON_REGISTER_NATIVE(npcBindings[224],"npc-set-cover-params",sub_014e230);

        RECON_REGISTER_NATIVE(npcBindings[225],"npc-set-surprise-params",sub_014e2c0);

        RECON_REGISTER_NATIVE(npcBindings[226],"npc-set-infected-params",sub_014e350);

        RECON_REGISTER_NATIVE(npcBindings[227],"infected-allow-sleep",sub_014e3e0);

        RECON_REGISTER_NATIVE(npcBindings[228],"infected-is-asleep?",sub_014e470);

        RECON_REGISTER_NATIVE(npcBindings[229],"infected-is-distracted?",sub_014e4e0);

        RECON_REGISTER_NATIVE(npcBindings[230],"infected-is-sniffing?",sub_014e560);

        RECON_REGISTER_NATIVE(npcBindings[231],"throw-infected-pustule",sub_014e5d0);

        RECON_REGISTER_NATIVE(npcBindings[232],"infected-get-time-since-armor-pustule-burst",sub_014e770);

        RECON_REGISTER_NATIVE(npcBindings[233],"infected-make-distraction",sub_014e820);

        RECON_REGISTER_NATIVE(npcBindings[234],"npc-do-behavior",sub_014e8e0);

        RECON_REGISTER_NATIVE(npcBindings[235],"wait-npc-do-behavior",sub_014eb20);

        RECON_REGISTER_NATIVE(npcBindings[236],"npc-stop-behavior",sub_014eb90);

        RECON_REGISTER_NATIVE(npcBindings[237],"behavior-infected-canvass-params",sub_014ec00);

        RECON_REGISTER_NATIVE(npcBindings[238],"behavior-turn-to-face-params",sub_014ece0);

        RECON_REGISTER_NATIVE(npcBindings[239],"behavior-shoot-stationary-params",sub_014ee40);

        RECON_REGISTER_NATIVE(npcBindings[240],"behavior-cover-shoot-params",sub_014ef00);

        RECON_REGISTER_NATIVE(npcBindings[241],"behavior-cover-params",sub_014efb0);

        RECON_REGISTER_NATIVE(npcBindings[242],"behavior-move-to-params",sub_014f020);

        RECON_REGISTER_NATIVE(npcBindings[243],"behavior-shoot-moving-params",sub_014f200);

        RECON_REGISTER_NATIVE(npcBindings[244],"npc-set-script-mode",sub_014f270);

        RECON_REGISTER_NATIVE(npcBindings[245],"get-npc-archetype-id",sub_014f3e0);

        RECON_REGISTER_NATIVE(npcBindings[246],"get-npc-archetype",sub_014f450);

        RECON_REGISTER_NATIVE(npcBindings[247],"npc-set-melee-skill-settings",sub_014f510);

        RECON_REGISTER_NATIVE(npcBindings[248],"wait-npc-enter-zone",DcWaitNpcEnterZone);

        RECON_REGISTER_NATIVE(npcBindings[249],"npc-clear-request-movement",sub_014f5e0);

        RECON_REGISTER_NATIVE(npcBindings[250],"npc-request-hold",sub_014f720);

        RECON_REGISTER_NATIVE(npcBindings[251],"npc-set-combat-follow-group",sub_014f7d0);

        RECON_REGISTER_NATIVE(npcBindings[252],"npc-clear-combat-follow-group",sub_014f8c0);

        RECON_REGISTER_NATIVE(npcBindings[253],"npc-request-explore",sub_014f990);

        RECON_REGISTER_NATIVE(npcBindings[254],"wait-npc-request-explore",sub_014fb90);

        RECON_REGISTER_NATIVE(npcBindings[255],"npc-request-follow",sub_014fc00);

        RECON_REGISTER_NATIVE(npcBindings[256],"npc-allow-follow-flee",sub_014fd40);

        RECON_REGISTER_NATIVE(npcBindings[257],"npc-buddy-combat-loose",sub_014fe10);

        RECON_REGISTER_NATIVE(npcBindings[258],"npc-request-lead",sub_014ff00);

        RECON_REGISTER_NATIVE(npcBindings[259],"wait-npc-request-lead",sub_01501a0);

        RECON_REGISTER_NATIVE(npcBindings[260],"npc-request-buddy-cover-post",sub_0150210);

        RECON_REGISTER_NATIVE(npcBindings[261],"wait-npc-request-buddy-cover-post",sub_01504a0);

        RECON_REGISTER_NATIVE(npcBindings[262],"npc-request-buddy-open-post",sub_0150510);

        RECON_REGISTER_NATIVE(npcBindings[263],"wait-npc-request-buddy-open-post",sub_01507d0);

        RECON_REGISTER_NATIVE(npcBindings[264],"npc-request-dont-attack",sub_0150840);

        RECON_REGISTER_NATIVE(npcBindings[265],"npc-request-always-attack",sub_01508f0);

        RECON_REGISTER_NATIVE(npcBindings[266],"npc-request-tommy-attack",sub_01509a0);

        RECON_REGISTER_NATIVE(npcBindings[267],"npc-request-default-attack",sub_0150a50);

        RECON_REGISTER_NATIVE(npcBindings[268],"npc-fire-once-at-position",sub_0150b70);

        RECON_REGISTER_NATIVE(npcBindings[269],"npc-holding-pick-up-item?",sub_0150d00);

        RECON_REGISTER_NATIVE(npcBindings[270],"npc-buddy-allow-warn",sub_0150d70);

        RECON_REGISTER_NATIVE(npcBindings[271],"npc-buddy-allow-gifting-combat",sub_0150e10);

        RECON_REGISTER_NATIVE(npcBindings[272],"npc-buddy-allow-gifting-explore",sub_0150ec0);

        RECON_REGISTER_NATIVE(npcBindings[273],"npc-disable-flat-vision-cone",sub_0150f70);

        RECON_REGISTER_NATIVE(npcBindings[274],"npc-buddy-allow-gifting-follow",sub_0151020);

        RECON_REGISTER_NATIVE(npcBindings[275],"npc-buddy-enable-corpse-inspect",sub_01510d0);

        RECON_REGISTER_NATIVE(npcBindings[276],"npc-buddy-allow-end-combat-warn",sub_0151170);

        RECON_REGISTER_NATIVE(npcBindings[277],"npc-buddy-end-combat-warn-allowed?",sub_0151210);

        RECON_REGISTER_NATIVE(npcBindings[278],"npc-buddy-allow-ambient-vox",sub_01512a0);

        RECON_REGISTER_NATIVE(npcBindings[279],"npc-allow-combat-remarks",sub_0151340);

        RECON_REGISTER_NATIVE(npcBindings[280],"npc-faction-allow-combat-remarks",sub_01513f0);

        RECON_REGISTER_NATIVE(npcBindings[281],"npc-set-buddy-remarks-mode",sub_01514b0);

        RECON_REGISTER_NATIVE(npcBindings[282],"npc-buddy-allow-item-remarks",sub_0151570);

        RECON_REGISTER_NATIVE(npcBindings[283],"is-any-buddy-speaking?",sub_01515e0);

        RECON_REGISTER_NATIVE(npcBindings[284],"npc-nearest-ally",sub_0151720);

        RECON_REGISTER_NATIVE(npcBindings[285],"npc-override-hit-reaction-dir",sub_0151790);

        RECON_REGISTER_NATIVE(npcBindings[286],"npc-in-cover?",sub_0151880);

        RECON_REGISTER_NATIVE(npcBindings[287],"npc-set-throwable-target",sub_0151920);

        RECON_REGISTER_NATIVE(npcBindings[288],"npc-dead-and-not-charred?",sub_01519d0);

        RECON_REGISTER_NATIVE(npcBindings[289],"npc-charred?",sub_0151a80);

        RECON_REGISTER_NATIVE(npcBindings[290],"npc-on-screen-and-visible?",sub_0151b30);

        RECON_REGISTER_NATIVE(npcBindings[291],"npc-on-screen?",sub_0151bf0);

        RECON_REGISTER_NATIVE(npcBindings[292],"npc-e3-demo-shotgun-finale",sub_0151cb0);

        RECON_REGISTER_NATIVE(npcBindings[293],"npc-get-on-screen-time",sub_0151d50);

        RECON_REGISTER_NATIVE(npcBindings[294],"npc-set-hud-warning",sub_0151e50);

        RECON_REGISTER_NATIVE(npcBindings[295],"npc-limb-is-dismembered?",sub_0151f20);

        RECON_REGISTER_NATIVE(npcBindings[296],"npc-can-dismember-limb?",sub_0151ff0);

        RECON_REGISTER_NATIVE(npcBindings[297],"npc-dismember-limb",sub_01520c0);

        RECON_REGISTER_NATIVE(npcBindings[298],"npc-can-damage-limb?",sub_01521e0);

        RECON_REGISTER_NATIVE(npcBindings[299],"npc-damage-limb",sub_01522b0);

        RECON_REGISTER_NATIVE(npcBindings[300],"npc-is-decapitated?",sub_0152380);

        RECON_REGISTER_NATIVE(npcBindings[301],"npc-get-state-desc",sub_0152430);

        RECON_REGISTER_NATIVE(npcBindings[302],"npc-can-see-flashlight?",sub_01524d0);

        RECON_REGISTER_NATIVE(npcBindings[303],"npc-flashlight-controller-is-stable--internal",sub_01525e0);

        RECON_REGISTER_NATIVE(npcBindings[304],"npc-is-flashlight-drawn?",sub_0152670);

        RECON_REGISTER_NATIVE(npcBindings[305],"npc-set-requested-motion-type",sub_0152700);

        RECON_REGISTER_NATIVE(npcBindings[306],"npc-set-arrival-motion-type",sub_01527c0);

        RECON_REGISTER_NATIVE(npcBindings[307],"dark-npcs-see-flashlight",sub_0152870);

        RECON_REGISTER_NATIVE(npcBindings[308],"force-disable-all-ai-weapon-ik",sub_01528d0);

        RECON_REGISTER_NATIVE(npcBindings[309],"npc-set-arrival-distance",sub_0152980);

        RECON_REGISTER_NATIVE(npcBindings[310],"npc-get-arrival-distance",sub_0152a30);

        RECON_REGISTER_NATIVE(npcBindings[311],"npc-set-force-player-push",sub_0152aa0);

        RECON_REGISTER_NATIVE(npcBindings[312],"npc-set-player-evade",sub_0152b40);

        RECON_REGISTER_NATIVE(npcBindings[313],"npc-set-player-collide-gesture",sub_0152bd0);

        RECON_REGISTER_NATIVE(npcBindings[314],"npc-navigation-in-progress?",sub_0152c70);

        RECON_REGISTER_NATIVE(npcBindings[315],"npc-get-entered-ap-type",sub_0152ce0);

        RECON_REGISTER_NATIVE(npcBindings[316],"npc-in-frenzy?",sub_0152dd0);

        RECON_REGISTER_NATIVE(npcBindings[317],"npc-set-primary-weapon",sub_0152fc0);

        RECON_REGISTER_NATIVE(npcBindings[318],"npc-reset-primary-weapon",sub_0153050);

        RECON_REGISTER_NATIVE(npcBindings[319],"wait-npc-turret-aim-point",sub_0153110);

        RECON_REGISTER_NATIVE(npcBindings[320],"npc-get-prop",sub_0153320);

        RECON_REGISTER_NATIVE(npcBindings[321],"npc-get-time-since-targetted",sub_01533e0);

        RECON_REGISTER_NATIVE(npcBindings[322],"npc-is-in-cover?",sub_01534b0);

        RECON_REGISTER_NATIVE(npcBindings[323],"npc-enable-hit-reactions",sub_0153540);

        RECON_REGISTER_NATIVE(npcBindings[324],"npc-change-prop-parent",sub_0153600);

        RECON_REGISTER_NATIVE(npcBindings[325],"npc-spawn-prop",sub_01536e0);

        RECON_REGISTER_NATIVE(npcBindings[326],"npc-hide-from-listen-mode-for-one-frame",sub_0153830);

        RECON_REGISTER_NATIVE(npcBindings[327],"is-npc?",sub_01538a0);

        RECON_REGISTER_NATIVE(npcBindings[328],"npc-test-dialog",sub_0153910);

        RECON_REGISTER_NATIVE(npcBindings[329],"npc-log",sub_01539c0);

    }
} npcBindingsInit;
