// TU 641, 0x662cf0..0x6640b0, 22 functions. No source path string.
// game/vehicle by neighbour interpolation. Horse script natives
// reconstructed by p7, p10 and gplead. The names come from script registration records.
#include "unk/horse-control.h"

using namespace Unk_HorseControl;
extern U8 g_15f5110[];

// @func 0x00662cf0
Unk_ScriptValue sub_0662cf0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    Process* horse = it.sub_0812890(g_1520710, g_1520714);
    Character* player = sub_0042ee0(&it, 0, g_1520714);
    if (!horse || !isHorse(horse))
        it.sub_08118f0("set-player-horse: Horse not found\n");
    else if (player)
        slot<void>(controller(player), 0xe8, horse);
    return Unk_SV(0);
}

// @func 0x00662dc0
Unk_ScriptValue sub_0662dc0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    it.sub_0811a90(0, g_1647b98); // peek without advancing
    Process* horse = it.sub_0812890(g_1520710, g_1520714);
    bool flag = it.sub_08119d0(false, g_1520714);
    Character* player = sub_0042ee0(&it, 0, g_1520714);
    if (horse && player && isHorse(horse) &&
        slot<bool>(controller(player), 0x50, horse, flag) &&
        sub_0a7f240((Process*)player) != 0x2fd87916)
        slot<void>(player, 0xab0);
    return Unk_SV(0);
}

// @func 0x00662ec0
Unk_ScriptValue sub_0662ec0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* spawner=it.sub_0812490(g_1520710,g_1520714);
    if (!spawner) return Unk_SV(0);
    Unk_SpawnInfo_14ed1f0 info(0x728ba795);
    at<Process*>(&info,0x10)=g_1769bb0.field_c0;
    info.field_58=spawner;
    auto* horse=sub_0a80bb0(&info,nullptr);
    ((NdLocatableObject*)horse)->sub_07cdd90(sub_0795d20(spawner));
    auto* control=at<void*>(horse,0x698);
    auto q=at<BoundFrame>(at<void*>(control,0xb8),0xd0).GetLocatorWs().m_rot.m;
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto v=_mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y)),y*z-w*x);
    at<Unk_Vec4>(control,0x120)=(v+v)+_mm_setr_ps(0,0,1,0);
    return Unk_SVPtr(horse);
}

// @func 0x00663040
Unk_ScriptValue sub_0663040(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* p=sub_00431f0(&it,g_1520710,g_1520714,true);
    auto* h=sub_0666fd0(it.sub_0812670(g_1520710,g_1520714));
    if (!p || !h) return Unk_SV(0);
    const Unk_ProcessHandle target={h->m_pHandle,h->field_8c};
    Unk_ProcessHandleRec* rec=((Process*)p)->m_pHandle;
    const U32 pid=((Process*)p)->field_8c;
    Unk_BoxedValue value,none,third,fourth,out;
    sub_0becb20((BoxedValue*)&value,target);
    none.m_type=3;
    at<U32>(&none,0)=0;   // [V] second argument: 32-bit 0, type 3 (0x663101)
    send(rec,pid,0xdba74b43,value,none,third,fourth,out);
    return Unk_SV(1);
}

// @func 0x00663180
Unk_ScriptValue sub_0663180(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto* p=sub_00431f0(&it,g_1520710,g_1520714,true);
    auto* h=sub_0666fd0(it.sub_0812670(g_1520710,g_1520714));
    U32 side=it.NextStringId(g_1520710,g_1520714);
    if (p && h && (side==0x5a329348 || side==0x82e223e7)) {
        const Unk_ProcessHandle target={h->m_pHandle,h->field_8c};
        Unk_ProcessHandleRec* rec=((Process*)p)->m_pHandle;
        const U32 pid=((Process*)p)->field_8c;
        Unk_BoxedValue value,none,third,fourth,out;
        sub_0becb20((BoxedValue*)&value,target);
        none.m_type=3;
        at<U32>(&none,0)=0;   // [V] second argument: 32-bit 0, type 3 (0x663272)
        send(rec,pid,0xdba74b43,value,none,third,fourth,out);
        if (at<void*>(p,0x610))
            if (auto* c=riding(p)) slot<void>(c,0xa8,side==0x82e223e7);
    }
    return Unk_SV(0);
}

// @func 0x00663320
Unk_ScriptValue sub_0663320(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=sub_00431f0(&it,g_1520710,g_1520714,true);
    auto* c=p ? riding(p) : nullptr;
    if (c) slot<void>(c,0xb0,true);
    return Unk_SV(c!=nullptr);
}

// @func 0x006633b0
Unk_ScriptValue sub_06633b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto* h=sub_0666fd0(it.sub_0812670(g_1520710,g_1520714));
    void* a=it.sub_0811b90(g_1520710,g_1520714);
    void* b=it.sub_0811b90(g_1520710,g_1520714);
    if (!h || !a || !b) return Unk_SV(0);
    Unk_ProcessHandleRec* rec=h->m_pHandle;
    const U32 pid=h->field_8c;
    Unk_BoxedValue x,y,third,fourth,out;
    x.m_type=10;
    sub_0becb40((void**)&x,a);
    y.m_type=9;
    sub_0becb40((void**)&y,b);
    send(rec,pid,0x21354d29,x,y,third,fourth,out);
    return Unk_SV(1);
}

// @func 0x00663520
Unk_ScriptValue sub_0663520(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto* h=sub_0666fd0(it.sub_0812670(g_1520710,g_1520714));
    U32 id=it.NextStringId(g_1520710,g_1520714);
    void* data=it.sub_0811b90(g_1520710,g_1520714);
    if (h && id && data) {
        Unk_ProcessHandleRec* rec=h->m_pHandle;
        const U32 pid=h->field_8c;
        Unk_BoxedValue x,y,third,fourth,out;
        x.m_type=3;
        at<U32>(&x,0)=id;
        y.m_type=9;
        sub_0becb40((void**)&y,data);
        send(rec,pid,0x66cfa72c,x,y,third,fourth,out);
    }
    return Unk_SV(0);
}

// @func 0x00663670
Unk_ScriptValue sub_0663670(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811a90(0,g_1520714);
    bool enable=it.sub_08119d0(false,g_1520714);
    auto* spline=sub_07824a0(&g_1643670,id,1);
    I32 def;   // Q14: tagged() default slot owned here (frame order); flag bit 2 = !enable
    if (spline && tagged(spline,def))
        at<U8>(spline,0)=(U8(!enable)<<2)|(at<U8>(spline,0)&~4);
    return Unk_SV(0);
}

// @func 0x00663740
Unk_ScriptValue sub_0663740(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0782020(&g_1643670,sub_0663770,nullptr,1);
    return Unk_SV(0);
}

// @func 0x00663770
void sub_0663770(Unk_CatmullRom* spline,void*)
{
    if (tagged(spline)) at<U8>(spline,0)&=~4;
}

// @func 0x006637c0
Unk_ScriptValue sub_06637c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* horse = sub_0666fd0(it.sub_0812670(g_1520710, g_1520714));
    if (!horse)
        return Unk_SV(0);
    // Q14: four separate empty values (not an array) and type-before-value clears, as in the
    // original frame (0x66383d..0x663871); the handle is read first.
    Unk_ProcessHandleRec* rec = horse->m_pHandle;
    const U32 pid = horse->field_8c;
    Unk_BoxedValue first, second, third, fourth, result;
    first.m_type = 0;
    first.m_value = 0;
    second.m_type = 0;
    second.m_value = 0;
    third.m_type = 0;
    third.m_value = 0;
    fourth.m_type = 0;
    fourth.m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, 0xe5ba6c56, rec, pid,
                &first, &second, &third, &fourth);
    return Unk_SV(1);
}

// @func 0x006638c0
Unk_ScriptValue sub_06638c0(int, Unk_ScriptValue*, const void*)
{
    Process* player = (Process*)GetPlayer(0);
    if (!player || !sub_04a0870(player))
        return Unk_SVFloat(-1.0f);
    // Unlike the setter, the original speed query assumes the mount is valid.
    return Unk_SVFloat(sub_066a090(sub_04af130(player)));
}

// @func 0x00663910
Unk_ScriptValue sub_0663910(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* player = (Process*)GetPlayer(0);
    if (player && sub_04a0870(player)) {
        if (void* horse = sub_04af130(player))
            sub_0667950(horse, it.NextStringId(g_1520710, g_1647b98));
    }
    return Unk_SV(0);
}

// @func 0x006639a0
Unk_ScriptValue sub_06639a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto* h=sub_0666fd0(it.sub_0812670(g_1520710,g_1520714));
    U32 id=it.NextStringId(g_1520710,g_1520714);
    if (h && id) sub_066a0e0(h,id);
    return Unk_SV(0);
}

// @func 0x00663a40
Unk_ScriptValue sub_0663a40(int, Unk_ScriptValue*, const void*)
{
    U8* address = g_15f5110 + 0x1f8;
    U8 initial = 1;
    sub_0bcb980(address, &initial);
    U8 value = 0;
    I32 duration = 0;
    sub_0bca420(0xd23d731f, address, &value, 100, &duration, 1.0f);
    return Unk_SV(0);
}

// @func 0x00663aa0
Unk_ScriptValue sub_0663aa0(int argc, Unk_ScriptValue* argv, const void* self)
{
    // Despite the native's name this build only resolves its first argument.
    ScriptArgIterator it(argc, argv, self, 2);
    it.sub_0812890(g_1520710, g_1520714);
    return Unk_SV(0);
}

// @func 0x00663b00
Unk_ScriptValue sub_0663b00(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    if (Character* player = GetPlayer(0)) {
        if (void* ride = controller(player))
            slot<void>(ride, 0x78);
    }
    return Unk_SV(0);
}

// @func 0x00663b60
Unk_ScriptValue sub_0663b60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (auto* p=sub_00431f0(&it,g_1520710,g_1520714,true))
        if (auto* c=riding(p)) slot<void>(c,0x98,0,0);
    return Unk_SV(0);
}

// @func 0x00663bf0
Unk_ScriptValue sub_0663bf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=sub_00431f0(&it,g_1520710,g_1520714,true);
    auto* c=p && at<void*>(p,0x610) ? riding(p) : nullptr;
    return Unk_SV(c ? slot<U8>(c,0xb8) : 0);
}

// @func 0x00663c80
Unk_ScriptValue sub_0663c80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=it.sub_0812890(g_1520710,g_1520714);
    if (p && sub_0bebb00(p->field_38,0x728ba795)) sub_066a0e0(p,0x36db9ed0);
    return Unk_SV(0);
}

// @func 0x00663d00
void sub_0663d00()
{
    g_1601330=0;
    RECON_REGISTER_NATIVE(g_1601338[0],"set-player-horse",sub_0662cf0);
    RECON_REGISTER_NATIVE(g_1601338[1],"set-player-ride-horse",sub_0662dc0);
    RECON_REGISTER_NATIVE(g_1601338[2],"spawn-horse",sub_0662ec0);
    RECON_REGISTER_NATIVE(g_1601338[3],"put-npc-on-horse",sub_0663040);
    RECON_REGISTER_NATIVE(g_1601338[4],"npc-mount-horse",sub_0663180);
    RECON_REGISTER_NATIVE(g_1601338[5],"force-npc-to-back-of-horse",sub_0663320);
    RECON_REGISTER_NATIVE(g_1601338[6],"horse-move-to--internal",sub_06633b0);
    RECON_REGISTER_NATIVE(g_1601338[7],"horse-move-along-spline--internal",sub_0663520);
    RECON_REGISTER_NATIVE(g_1601338[8],"horse-set-spline-enabled",sub_0663670);
    RECON_REGISTER_NATIVE(g_1601338[9],"horse-reset-splines",sub_0663740);
    RECON_REGISTER_NATIVE(g_1601338[10],"horse-resume-player-control",sub_06637c0);
    RECON_REGISTER_NATIVE(g_1601338[11],"horse-get-speed",sub_06638c0);
    RECON_REGISTER_NATIVE(g_1601338[12],"horse-set-move-settings",sub_0663910);
    RECON_REGISTER_NATIVE(g_1601338[13],"horse-request-move-settings",sub_06639a0);
    RECON_REGISTER_NATIVE(g_1601338[14],"prevent-player-jumping-from-horse",sub_0663a40);
    RECON_REGISTER_NATIVE(g_1601338[15],"horse-player-aim-target",sub_0663aa0);
    RECON_REGISTER_NATIVE(g_1601338[16],"player-dismount-horse",sub_0663b00);
    RECON_REGISTER_NATIVE(g_1601338[17],"npc-dismount-horse",sub_0663b60);
    RECON_REGISTER_NATIVE(g_1601338[18],"npc-mounted-on-horse?",sub_0663bf0);
    RECON_REGISTER_NATIVE(g_1601338[19],"horse-force-slow-walk",sub_0663c80);
}
