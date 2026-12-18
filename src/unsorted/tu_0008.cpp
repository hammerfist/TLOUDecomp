// TU 8, 0x11cf0..0x13db8, 24 functions. No path. Vox script native names from init 0x13a40.
// pending6. Argument names and roles inferred. Time defaults verified against literal pool.
#include "unk/audio-8.h"
#include <stdio.h>
#include <string.h>

template<class T> static T& at8(const void* p,U32 off){return *(T*)((U8*)p+off);}

// @func 0x000134e0
void sub_00134e0(Unk_Event* ev,U32 msg,Unk_ProcessHandleRec* rec,U32 pid)
{
    ev->m_message=msg;
    ev->m_senderRec=rec;
    ev->m_senderPid=pid;
    sub_0becd80(Unk_AsBoxed(&ev->m_response),Unk_AsBoxed(&g_17697c0));
    for (auto& v:ev->m_params) {
        // Q14: Reset each event parameter by clearing its type before its value.
        v.m_value = v.m_type = 0;
    }
    ev->m_numParams=0;
    ev->m_flags=0;
}
static Unk_BoxedValue& push8(Unk_Event& ev,U32 type)
{
    RECON_ASSERT(ev.m_numParams<64,"m_numParams < kMaxFixedParams","../../shared/src\\ndlib/process/event.h","PushParam",184);
    auto& v=ev.m_params[ev.m_numParams++];
    v.m_type=type;
    return v;
}

// @func 0x00011da0
U64 sub_0011da0(ScriptArgIterator* it,void* context,Process* target,U32 id,I32 track)
{
    float a=it->NextFloat(__FLT_MAX__,g_1520714);
    float b=it->NextFloat(__FLT_MAX__,g_1520714);
    U32 hi=it->sub_0811a10(~0u,g_1520714);
    U32 lo=it->sub_0811a10(~0u,g_1520714);
    U32 key=it->sub_0811a10(~0u,g_1520714);
    bool flag=it->sub_08119d0(false,g_1520714);
    auto* debug=it->sub_0811b70(nullptr,g_1520714);
    if (!(a>0)||!__builtin_isfinite(a)) a=__FLT_MAX__;
    if (!__builtin_isfinite(b)) b=__FLT_MAX__;
    if (!target) return 0;
    if (sub_04ad150(0)&&g_1645f10.sub_07ce520(at8<U8>(target,0x178),sub_0062b50(0))) return 0;
    Process* from=GetContextProcess();
    Unk_Event ev;
    sub_00134e0(&ev,0x13011b9c,from?from->m_pHandle:nullptr,from?from->field_8c:0);
    push8(ev,3).m_value=id;
    memcpy(&push8(ev,6).m_value,&a,4);
    memcpy(&push8(ev,6).m_value,&b,4);
    push8(ev,3).m_value=U32(track);
    push8(ev,5).m_value=(U64(hi)<<32)|lo;
    push8(ev,3).m_value=key;
    push8(ev,1).m_value=flag;
    sub_0becb40((void**)&push8(ev,9).m_value,context);
    sub_0a72050(&ev,target,false);
    Unk_BoxedValue reply;
    sub_0becd80(Unk_AsBoxed(&reply),Unk_AsBoxed(&ev.m_response));
    if (debug) {
        auto* obj=(NdGameObject*)target;
        auto* owner=(void*)sub_07e3dd0(obj);
        auto joint=((U32(*)(void*))(*(void***)owner)[12])(owner);
        auto* anim=at8<Unk_AnimData*>(sub_07dcc00(obj),24);
        U16 count=at8<U16>(at8<void*>(anim,40),12);
        I16 i=anim->FindJointIndex(joint);
        at8<BoundFrame>(target,0xd0).GetLocatorWs();
        if (i>=0&&i<count) sub_09f6a80((Unk_AnimDataSub28*)((U8*)anim+40),U32(i));
        for (int j=0;j<3;j++) sub_0c6f700();
    }
    U8 ret=U8(reply.m_value);
    sub_0a72680(&ev);
    return ret;
}

// @func 0x00012450
U64 sub_0012450(ScriptArgIterator* it,void* ctx,Process* speaker,U32 id)
{
    auto* instance=sub_07624b0(sub_0761c10(),-1);
    auto* group=sub_0762560(sub_0761c10(),-1);
    auto* track=(Unk_SsTrackInstance*)sub_0762610(sub_0761c10(),-1);
    if (!instance||!group||!track) return 0;
    I16 index=at8<I16>(at8<void*>(track,24),4);
    auto ok=sub_0011da0(it,ctx,speaker,id,index);
    if (ok&&index!=-1) sub_07748e0();
    else {
        if (ok) it->sub_08118f0("WARNING: Vox '%s' played, but had an invalid track index -- waiting one frame to simulate time passing...\n",id?"":"<unspecified>");
        float when=sub_07745f0(group)+1.f/30.f;
        auto* queue=&at8<Unk_SsSignals>(group,0x70);
        auto signal=sub_076dd10(queue);
        sub_076d9e0(queue,1,when,signal);
        sub_0770200(track,group,signal);
    }
    sub_0bbd5a0(it->m_argv);
    return ok;
}

// @func 0x00012900
U64 sub_0012900(I32 key,float time)
{
    Unk_SoundParams params;
    if (key<=0||!sub_0706c10(&params,0xca8f811c)) return 0;
    char name[9];
    snprintf(name,9,"%X",key);
    name[8]=0;
    at8<U32>(&params,0x98)|=0x1000401;
    strncpy((char*)&params,name,128);
    at8<U8>(&params,127)=0;
    at8<U32>(&params,128)=0;
    at8<U8>(&params,0xb4)=100;
    alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
    auto* spawn=(Unk_SfxSpawnInfo*)info;
    sub_07041d0(spawn,&params,8);
    auto* proc=sub_0a80bb0(spawn,nullptr);
    if (!proc) return 0;
    ((void(*)(Process*,float))(*(void***)proc)[52])(proc,time);
    return proc->field_8c;
}
// Q14: the script iterator precedes the reply and four argument slots
// in each query. Empty arguments only write type and payload.
template<U32 Message>
static inline Unk_ScriptValue query8(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    auto* p = it.sub_0812670(g_1520710, g_1520714);
    if (!p)
        return Unk_SV(0);

    auto* receiver = p->m_pHandle;
    const U32 receiverId = p->field_8c;
    Unk_BoxedValue reply, param0, param1, param2, param3;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&reply, nullptr, 0, Message, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    if (reply.m_type == 1)
        return Unk_SV(U8(reply.m_value));
    auto* name = it.sub_0811900();
    it.sub_08118f0("%s: Type mismatch from process; expected bool from object %s\n", name, p->vf_30());
    return Unk_SV(0);
}

// Q14: notifications consume the arguments first and discard the reply.
// Keep the four individual boxes between the iterator and the reply.
template<U32 Message, bool HasValue = false>
static inline Unk_ScriptValue notify8(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, HasValue ? 2 : 1);
    auto* p = it.sub_0812670(g_1520710, g_1520714);
    const float value = HasValue ? it.NextFloat(.1f, g_1520714) : 0.0f;
    if (!p)
        return Unk_SV(0);

    auto* receiver = p->m_pHandle;
    const U32 receiverId = p->field_8c;
    Unk_BoxedValue param0, param1, param2, param3, reply;
    if (HasValue) {
        param0.m_type = 6;
        memcpy(&param0.m_value, &value, sizeof(float));
    } else {
        param0.m_type = 0;
        param0.m_value = 0;
    }
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&reply, nullptr, 0, Message, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    return Unk_SV(1);
}

// @func 0x00011cf0
Unk_ScriptValue sub_0011cf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    void* ctx=nullptr;
    it.sub_0811a90(0,g_1647b98);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(sub_0011da0(&it,ctx,p,it.NextStringId(g_1520710,g_1520714),-1));
}

// @func 0x000123b0
Unk_ScriptValue sub_00123b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    void* ctx=nullptr;
    it.sub_0811a90(0,g_1647b98);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(sub_0012450(&it,ctx,p,it.NextStringId(g_1520710,g_1520714)));
}

// @func 0x00012660
Unk_ScriptValue sub_0012660(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    void* ctx=it.sub_0811b90(g_1520710,g_1520714);
    it.sub_0811a90(0,g_1647b98);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(sub_0011da0(&it,ctx,p,it.NextStringId(g_1520710,g_1520714),-1));
}

// @func 0x00012720
Unk_ScriptValue sub_0012720(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    void* ctx=it.sub_0811b90(g_1520710,g_1520714);
    it.sub_0811a90(0,g_1647b98);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(sub_0012450(&it,ctx,p,it.NextStringId(g_1520710,g_1520714)));
}

// @func 0x000127e0
Unk_ScriptValue sub_00127e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 first=it.NextStringId(g_1520710,g_1520714);
    sub_0021fe0(first,it.NextStringId(g_1520710,g_1520714));
    return Unk_SV(1);
}

// @func 0x00012870
Unk_ScriptValue sub_0012870(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float time=it.NextFloat(5,g_1520714);
    return Unk_SV(sub_0012900(sub_0022ec0(id),time));
}

// @func 0x00012a00
Unk_ScriptValue sub_0012a00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto key=it.sub_08119f0(0,g_1520714);
    return Unk_SV(sub_0012900(key,it.NextFloat(5,g_1520714)));
}

// @func 0x00012a80
Unk_ScriptValue sub_0012a80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    auto* from=GetContextProcess();
    // Q14: read sender and receiver before initializing four distinct empty arguments.
    auto* sender = from ? from->m_pHandle : nullptr;
    const U32 senderId = from ? from->field_8c : 0;
    auto* receiver = p->m_pHandle;
    const U32 receiverId = p->field_8c;
    Unk_BoxedValue param0, param1, param2, param3;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a72150(sender, senderId, &g_176fe00, 0x6f437411, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    return Unk_SV(1);
}

// @func 0x00012b90
Unk_ScriptValue sub_0012b90(int argc,Unk_ScriptValue* argv,const void* self)
{
    return query8<0x2fd9036a>(argc, argv, self);
}

// @func 0x00012ce0
Unk_ScriptValue sub_0012ce0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return query8<0x71580f30>(argc, argv, self);
}

// @func 0x00012e30
Unk_ScriptValue sub_0012e30(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    sub_0021f90(it.NextFloat(0,g_1520714));
    return Unk_SV(0);
}

// @func 0x00012e90
Unk_ScriptValue sub_0012e90(int argc,Unk_ScriptValue* argv,const void* self)
{
    return notify8<0x60683ccb, true>(argc, argv, self);
}

// @func 0x00012fb0
Unk_ScriptValue sub_0012fb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return notify8<0xf5dbfaa7>(argc, argv, self);
}

// @func 0x000130a0
Unk_ScriptValue sub_00130a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return notify8<0x32be7c35>(argc, argv, self);
}

// @func 0x00013190
Unk_ScriptValue sub_0013190(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    U32 speakers[4];
    speakers[0]=it.NextStringId(g_1520710,g_1520714);
    if (!speakers[0]) it.sub_08118f0("%s: You must specify at least one speaker\n",it.sub_0811900());
    else {
        U32 n=1;
        for (int j=0;j<3;j++) {
            speakers[n]=it.sub_0811a90(0,g_1520714);
            if (speakers[n]) ++n;
        }
        void* context=it.sub_0811b90(g_1647b94,g_1520714);
        if (id) RequestDialog(g_1565d90,id,n,speakers,(FactDictionary*)context,&g_16207d0,nullptr);
    }
    return Unk_SV(0);
}

// @func 0x000132e0
Unk_ScriptValue sub_00132e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.sub_0811a90(0,g_1520714);
    if (!id) return Unk_SV(true);
    return Unk_SV(sub_0014fb0(g_1565d90,id));
}

// @func 0x00013350
Unk_ScriptValue sub_0013350(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto* item=id?sub_0021800(id):nullptr;
    return Unk_SV(item&&at8<U16>(item,24)==at8<U16>(at8<void*>(&g_1524a70,0),0x2eac));
}

// @func 0x000133e0
Unk_ScriptValue sub_00133e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto* item=id?sub_0021800(id):nullptr;
    return Unk_SV(item&&at8<U16>(item,26)==at8<U16>(at8<void*>(&g_1524a70,0),0x2eac));
}

// @func 0x00013470
Unk_ScriptValue sub_0013470(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    it.sub_08119f0(0,g_1520714);
    it.sub_08119f0(20,g_1520714);
    return Unk_SV(0);
}

static Unk_ScriptNativeRecord g_1565b78[19];

// @func 0x00013a40
void sub_0013a40()
{
    RECON_REGISTER_NATIVE(g_1565b78[0],"say",sub_0011cf0);
    RECON_REGISTER_NATIVE(g_1565b78[1],"wait-say",sub_00123b0);
    RECON_REGISTER_NATIVE(g_1565b78[2],"say-with-context",sub_0012660);
    RECON_REGISTER_NATIVE(g_1565b78[3],"wait-say-with-context",sub_0012720);
    RECON_REGISTER_NATIVE(g_1565b78[4],"say-pre-roll",sub_00127e0);
    RECON_REGISTER_NATIVE(g_1565b78[5],"pre-roll-vox-event",sub_0012870);
    RECON_REGISTER_NATIVE(g_1565b78[6],"pre-roll-vox-line-key",sub_0012a00);
    RECON_REGISTER_NATIVE(g_1565b78[7],"stop-speaking",sub_0012a80);
    RECON_REGISTER_NATIVE(g_1565b78[8],"is-vox-busy?",sub_0012b90);
    RECON_REGISTER_NATIVE(g_1565b78[9],"is-speaking?",sub_0012ce0);
    RECON_REGISTER_NATIVE(g_1565b78[10],"suppress-idle-speech",sub_0012e30);
    RECON_REGISTER_NATIVE(g_1565b78[11],"shut-up",sub_0012e90);
    RECON_REGISTER_NATIVE(g_1565b78[12],"voice-disable",sub_0012fb0);
    RECON_REGISTER_NATIVE(g_1565b78[13],"voice-enable",sub_00130a0);
    RECON_REGISTER_NATIVE(g_1565b78[14],"request-dialog",sub_0013190);
    RECON_REGISTER_NATIVE(g_1565b78[15],"dialog-acquire-exclusive-lock",sub_00132e0);
    RECON_REGISTER_NATIVE(g_1565b78[16],"vox-played?",sub_0013350);
    RECON_REGISTER_NATIVE(g_1565b78[17],"vox-completed?",sub_00133e0);
    RECON_REGISTER_NATIVE(g_1565b78[18],"run-dialog-performance-test",sub_0013470);
}
