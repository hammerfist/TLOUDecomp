// TU 96, game/ai, 0x8c340..0x8e680, 39 functions. pending4.

#include "unk/ai-phantom.h"
using namespace Phantom96;

void sub_008c400(ProcessPhantomShooter*);
I32 sub_008c720(ProcessPhantomShooter*);
Unk_Vec4 sub_008ca20(ProcessPhantomShooter*);

// Q14: from() through the handle overload; the call sites that use it read the handle as one value.
static inline Process* fromH(void* p,int offset) {return Unk_ProcessFromHandle(at<Unk_ProcessHandle>(p,offset));}

// @func 0x0008c340
void* sub_008c340(void*,void* memory)
{
    auto p=(ProcessPhantomShooter*)(memory?memory: ::operator new(0x740));
    sub_008c400(p);
    return p;
}

// @func 0x0008c400
void sub_008c400(ProcessPhantomShooter* p)
{
    sub_07dc050(p);
    at<void**>(p,0)=vt_147dc18+2;
    at<U32>(p,0x3b8)=0;
    at<Unk_ProcessHandle>(p,0x3c0).m_pRec = nullptr;
    at<Unk_ProcessHandle>(p,0x3c0).m_id = 0;
    at<void*>(p,0x3d0)=nullptr;
    at<U32>(p,0x3d8)=0;
    at<Unk_Vec4>(p,0x3e0).m=at<Unk_Vec4>(p,0x3f0).m=_mm_setzero_ps();
    sub_01b0d50((Unk_01b0d50*)((U8*)p+0x400));
    auto& flags=at<U8>(p,0x4a0);
    flags=(flags&~7)|3;
    at<Unk_ProcessHandle>(p,0x4f8).m_pRec = nullptr;
    at<Unk_ProcessHandle>(p,0x4f8).m_id = 0;
    sub_020a550(target(p));
}

// @func 0x0008c4b0
I32 sub_008c4b0(ProcessPhantomShooter* p,Unk_ProcessSpawnInfo* info)
{
    auto obj=(NdGameObject*)p;
    I32 result=obj->NdGameObject::vf_60(info);
    if (result<=0) {
        if (sub_07dcc00(obj)) DisableAsyncUpdate(sub_07dcc00(obj),0x38);
        bool enabled=true;
        bool value=slot<bool>(info,8,0xd699f90du,&enabled);
        auto& flags=at<U8>(p,0x4a0);
        flags=(flags&~2)|(value?2:0);
        U32 fallback=0;
        auto& id=at<U32>(p,0x3b8);
        id=slot<U32>(info,0x20,0xe3db0e62u,&fallback);
        if (!sub_01a8f30(id)) id=0;
        result=sub_008c720(p);
    }
    if (result>0) {
        sub_0a7f2f0((Process*)p,sub_0c86840(&result));
        return result;
    }
    at<Unk_Vec4>(p,0x3f0)=sub_008ca20(p);
    if (!fromH(p,0x3c0)) __builtin_trap();
    return 0;
}

// @func 0x0008c720
I32 sub_008c720(ProcessPhantomShooter* p)
{
    auto skill=(void*)sub_01a8ea0(at<U32>(p,0x3b8));
    if (!skill) {
        sub_0776d40(&g_1642b90,"Weapon skill \"%s\" not found for phantom shooter \"%s.\"\n","",slot<const char*>(p,0x30));
        return 0xcf10002;
    }
    Unk_WeaponSpawnData data;
    auto loc=at<BoundFrame>(p,0xd0).GetLocatorWs();
    at<Unk_Vec4>(&data,0)=loc.m_pos;
    at<Unk_Vec4>(&data,0x10)=loc.m_rot;
    data.m_40=(U64)((Process*)p)->m_pHandle;
    data.m_48=((Process*)p)->field_8c;
    data.m_5c=0x19d64d2a;
    data.m_62=1;
    data.m_78=at<U32>(skill,0);
    data.m_7c=-1;
    data.m_80=at<U64>(skill,0x28);
    data.m_8a=1;
    if (auto def=sub_06bf260(data.m_78)) data.m_7c=at<I32>(def,0x74);
    auto spawned=sub_06be8f0(&data);
    auto& h=at<Unk_ProcessHandle>(p,0x3c0);
    if (spawned) h={spawned->m_pHandle,spawned->field_8c};
    else h={};
    if (!h.m_pRec || !h.m_id || !h.m_pRec->m_pProcess || h.m_pRec->m_pProcess->field_8c!=h.m_id) {
        sub_0776d40(&g_1642b90,"Unable to spawn weapon \"%s\" for phantom shooter \"%s.\"\n","",slot<const char*>(p,0x30));
        return 0xcf10002;
    }
    auto logic=::operator new(0x60);
    sub_01d26f0(logic);
    at<void**>(logic,0)=vt_1494b70+2;
    at<U32>(logic,0x30)=at<U32>(logic,0x40)=0;
    at<U32>(logic,0x54)=0;
    at<void*>(p,0x3d0)=logic;
    slot<void>(logic,8,p);
    return 0;
}

// @func 0x0008c990
void sub_008c990(ProcessPhantomShooter* p,const Unk_Vec4* pos,bool update)
{
    if (update) at<Unk_Vec4>(p,0x3f0)=*pos;
    if (!from(p,0x3c0)) __builtin_trap();
}

// @func 0x0008ca20
Unk_Vec4 sub_008ca20(ProcessPhantomShooter* p)
{
    auto obj=from(p,0x3c0);
    if (!obj) return Unk_Vec4(_mm_setzero_ps());
    auto loc=slot<Locator>(obj,0x728);
    return Unk_Vec4(loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,1,0)));
}

// @func 0x0008cb40
void sub_008cb40(ProcessPhantomShooter* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    ((NdGameObject*)p)->NdGameObject::vf_10(delta,lo,hi);
    // Q14: tested as an integer, so the reloaded pointer keeps its register [V 0x8cb78].
    if (at<uintptr_t>(p,0x3d0)) slot<void>(at<void*>(p,0x3d0),0x18,delta,lo,hi);
    char* q=at<char*>(p,0x3d0);
    if (q<(char*)hi && q>=(char*)lo && q) at<char*>(p,0x3d0)=q+delta;
}

U8 g_156f7b8;
void sub_008d1b0(ProcessPhantomShooter*);

// @func 0x0008cbb0
void sub_008cbb0(ProcessPhantomShooter* p)
{
    if (!(at<U8>(p,0x4a0)&1)) return;
    at<U8>(p,0x50a)&=~2;
    sub_008d1b0(p);
    auto focus=fromH(p,0x548);
    Unk_Vec4 point;
    if (focus) point=slot<Locator>(focus,0x258,0x3664cf97u).m_pos;
    else point=sub_008ca20(p);
    sub_008d360(p,&point);
    if (focus && (at<U8>(p,0x4a0)&2)) {
        at<BoundFrame>(p,0xd0).GetParentSpace();
        if (!from(p,0x3c0)) __builtin_trap();
    }
    auto& logic=at<void*>(p,0x3d0);
    slot<void>(logic,0x10);
    if ((slot<U32>(logic,0x28,15)|1)==7) {
        point=sub_008ca20(p);
        sub_008d360(p,&point);
    }
    slot<U32>(logic,0x28,15);
    if (focus && Unk_TypeRecordIsA(at<void*>(focus,0x38),&g_1645530) && slot<bool>(focus,0x6c0)) {
        if (!from(p,0x3c0)) __builtin_trap();
        from(p,0x548);
    }
}

// @func 0x0008d1b0
void sub_008d1b0(ProcessPhantomShooter* p)
{
    if (g_156f7b8) {
        GetPlayer(0);
        fromH(p,0x548);
    }
    from(p,0x548);
}

// @func 0x0008d2d0
Process* sub_008d2d0(ProcessPhantomShooter* p) {return fromH(p,0x548);}

// @func 0x0008d360
void sub_008d360(ProcessPhantomShooter* p,const Unk_Vec4* pos)
{
    auto parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    at<Unk_Vec4>(p,0x3e0).m=UnkQ_InvRotate(parent->m_rot.m,pos->m-parent->m_pos.m);
}

// @func 0x0008d3f0
Unk_Vec4 sub_008d3f0(ProcessPhantomShooter* p)
{
    auto parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    return Unk_Vec4(parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,at<Unk_Vec4>(p,0x3e0).m));
}

// @func 0x0008d480
void sub_008d480(ProcessPhantomShooter* p) {from(p,0x548);}

// @func 0x0008d500
void sub_008d500(ProcessPhantomShooter* p,Unk_Event* event)
{
    U32 id=at<U32>(event,0);
    if (id!=0xcdf3b6d1 && id!=0x1f92e10e) {
        ((NdGameObject*)p)->NdGameObject::vf_78(event);
        return;
    }
    if (auto obj=from(p,0x3c0)) {
        if (auto draw=sub_07e0050(obj)) {
            if (id==0xcdf3b6d1) sub_0acfc90(draw,-1);
            else sub_0acf840(draw,-1);
        }
    }
}

// @func 0x0008d670
Process* sub_008d670(ProcessPhantomShooter* p) {return fromH(p,0x3c0);}
// Single ret.

// @func 0x0008d700
void sub_008d700() {}

// @func 0x0008d710
Unk_Vec4 sub_008d710(ProcessPhantomShooter* p)
{
    if (!from(p,0x3c0)) return Unk_Vec4(_mm_setzero_ps());
    return slot<Locator>(from(p,0x3c0),0x728).m_pos;
}

// @func 0x0008d830
void sub_008d830(ProcessPhantomShooter* p,const Unk_Vec4* pos) {at<Unk_Vec4>(p,0x3e0)=*pos;}

// @func 0x0008d840
Unk_Vec4 sub_008d840(ProcessPhantomShooter* p) {return at<Unk_Vec4>(p,0x3e0);}

// @func 0x0008d850
Unk_Vec4 sub_008d850(ProcessPhantomShooter* p) {return sub_008d3f0(p);}

// @func 0x0008d8e0
const Unk_AiWeaponSkill* sub_008d8e0(ProcessPhantomShooter* p) {return sub_01a8ea0(at<U32>(p,0x3b8));}

// @func 0x0008d8f0
void* sub_008d8f0(ProcessPhantomShooter* p) {return target(p);}

// @func 0x0008d900
Unk_Vec4 sub_008d900(ProcessPhantomShooter* p)
{
    auto parent=at<BoundFrame>(p,0xd0).GetParentSpace();
    auto e=target(p);
    auto pos=sub_020b6c0(e,sub_020cc60(e));
    return Unk_Vec4(UnkQ_InvRotate(parent->m_rot.m,pos.m-parent->m_pos.m));
}

static Unk_ProcessHandle handle96(Process* p)
{
    Unk_ProcessHandle result={};
    if (p) result={p->m_pHandle,p->field_8c};
    return result;
}

// @func 0x0008d9c0
void sub_008d9c0(ProcessPhantomShooter* p,void* arg)
{
    auto skill=(void*)sub_008d8e0(p);
    auto obj=from(p,0x3c0);
    if (!obj || !skill) return;
    auto focus=arg?(Process*)arg:from(p,0x548);
    if (!focus) {
        sub_008dcc0(p,at<U32>(skill,0x10),true);
        return;
    }
    Unk_WeaponFireInfo info;
    info.m_hShooter=handle96((Process*)p);
    info.m_pos=sub_008d3f0(p);
    info.m_hShooter=handle96((Process*)p);
    info.m_hTarget=handle96(focus);
    info.m_40=at<U32>(skill,0x10);
    info.m_44=at<U32>(skill,0x1c);
    info.m_4c=at<float>(skill,0x4c);
    info.m_50=10;
    info.m_58=0x32;
    auto& flags=at<U8>(p,0x4a0);
    if (flags&4) {
        flags&=~4;
        info.m_40=info.m_44=10000;
        info.m_58=0x72;
    }
    slot<void>(obj,0x6d0,0,&info);
    at<I32>(p,0x3d8)=((Process*)p)->field_b0->m_frame;
}

// @func 0x0008dcc0
void sub_008dcc0(ProcessPhantomShooter* p,U32 amount,bool applySkill)
{
    auto obj=from(p,0x3c0);
    if (!obj) return;
    auto skill=(void*)sub_008d8e0(p);
    if (!skill) return;
    Unk_WeaponFireInfo info;
    info.m_hShooter=handle96((Process*)p);
    info.m_40=info.m_44=(U32)(I64)(amount*at<float>(p,0x42c));
    info.m_4c=applySkill?at<float>(skill,0x4c):1;
    info.m_50=10;
    info.m_58=0x24;
    auto point=sub_008ca20(p);
    info.m_dir.m=point.m-slot<Locator>(obj,0x728).m_pos.m;
    slot<void>(obj,0x6d0,0,&info);
    at<I32>(p,0x3d8)=((Process*)p)->field_b0->m_frame;
}


// @func 0x0008dfb0
U32 sub_008dfb0(ProcessPhantomShooter* p,Process* obj,bool,float)
{
    auto skill=(void*)sub_008d8e0(p);
    if (!skill) return 0;
    // The type is read before the NULL test [V 0x8dfd5].
    Process* pCharacter=Unk_TypeRecordIsA(at<void*>(obj,0x38),&g_1645530)?obj:nullptr;
    return pCharacter?at<U32>(skill,0x10):at<U32>(skill,0x1c);
}

// @func 0x0008e010
const void* sub_008e010(ProcessPhantomShooter* p) {return (U8*)p+0x400;}

// @func 0x0008e020
Unk_Vec4 sub_008e020(ProcessPhantomShooter* p) {return sub_008d3f0(p);}

// @func 0x0008e0b0
Unk_Ray* sub_008e0b0(ProcessPhantomShooter* p,U32)
{
    auto ray=(Unk_Ray*)((U8*)p+0x4b0);
    auto& flags=at<U8>(p,0x50a);
    if ((flags&3)==1) {
        flags|=6;
        auto delta=at<Unk_Vec4>(p,0x4b0).m-at<Unk_Vec4>(p,0x4c0).m;
        // Q14: swapped-pair dot form (vaddps operand order, 0x8e106).
        at<float>(p,0x4f0)=UnkV_SafeSqrt(UnkV_Dot3P(delta,delta))[0];
        setHitBody96(ray,nullptr);
    }
    return ray;
}

static ProcessPhantomShooter* next96(ScriptArgIterator& it)
{
    return (ProcessPhantomShooter*)it.sub_0812af0(0xf3bf499f,g_1520710,g_1520714);
}

// @func 0x0008e170
Unk_ScriptValue sub_008e170(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    return {it.sub_0812af0(0xf3bf499f,g_1647b94,g_1520714)!=nullptr};
}

// @func 0x0008e1e0
Unk_ScriptValue sub_008e1e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=next96(it);
    bool enable=it.sub_08119d0(true,g_1520714);
    if (p) at<U8>(p,0x4a0)=(at<U8>(p,0x4a0)&~1)|enable;
    return {1};
}

// @func 0x0008e280
Unk_ScriptValue sub_008e280(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=next96(it);
    auto obj=it.sub_0812890(g_1520710,g_1520714);
    // The target setter in this build resolves the existing handle only.
    if (p && obj) from(p,0x548);
    return {1};
}

// @func 0x0008e380
Unk_ScriptValue sub_008e380(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=next96(it);
    auto frame=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    if (p && frame) {
        auto loc=frame->GetLocatorWs();
        sub_008c990(p,&loc.m_pos,true);
    }
    return {1};
}

// @func 0x0008e4a0
Unk_ScriptValue sub_008e4a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=next96(it);
    bool tracking=it.sub_08119d0(true,g_1520714);
    if (p) at<U8>(p,0x4a0)=(tracking?2:0)|(at<U8>(p,0x4a0)&~2);
    return {1};
}

// @func 0x0008e540
Unk_ScriptValue sub_008e540(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=next96(it);
    auto obj=it.sub_0812890(g_1520710,g_1520714);
    if (p && obj) {
        from(p,0x548);
        at<U8>(p,0x4a0)|=4;
    }
    return {1};
}

// @func 0x0008e640
void sub_008e640(NdGameObject* p) {p->NdGameObject::~NdGameObject();}

// @func 0x0008e650
void sub_008e650(NdGameObject* p) {sub_008e640(p); ::operator delete(p);}

// @func 0x0008e670
U32 sub_008e670(ProcessPhantomShooter*) {return 0;}

U32 g_156f718,g_156f71c,g_156f720,g_156f724;
Unk_TypeRecord g_156f728;
Unk_ScriptNativeRecord g_156f7c0[6];

// @func 0x0008e680
void sub_008e680()
{
    g_156f718=0;
    g_156f71c=150;
    g_156f720=g_156f724=300;
    static const char type[]="ProcessPhantomShooter";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_156f728,(void*)type,id,sub_008c340,0x800,StringToStringId("NdGameObject",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156f728,g_1520448);
    auto bind=[](U32 index,const char* name,Unk_ScriptNativeFn fn) {
        sub_0bc3b70(g_156f7c0+index,&fn,StringToStringId(name,true));
    };
    bind(0,"is-phantom-shooter?",sub_008e170);
    bind(1,"phantom-shooter-enable",sub_008e1e0);
    bind(2,"phantom-shooter-set-target-process",sub_008e280);
    bind(3,"phantom-shooter-set-facing-bound-frame",sub_008e380);
    bind(4,"phantom-shooter-enable-target-tracking",sub_008e4a0);
    bind(5,"phantom-shooter-shoot-and-kill-target",sub_008e540);
}
static struct Init96 {Init96(){sub_008e680();}} init96;
