// TU 89, t1ps4/src/game/script-funcs.cpp. Player and inventory natives.
#include "unk/game-player-natives.h"
U32 g_156cc80,g_156cc84;

using namespace Unk_PlayerNatives;

// File-local overlay: some 4-byte locals whose address is passed on sit in 8-aligned slots
// (0x846ca rbp-0x58; 0x820f0 id/default/duration), the stack placement of a class object, not of
// a scalar.  INFERRED: a 4-byte wrapper; UNRESOLVED: the original types.
struct Unk_ScriptWord { U32 m_value; };

// $script::player-disable-meat-shield-struggle
// @func 0x00077af0
Unk_ScriptValue sub_0077af0(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(g_15f5110+0x54,0x92a2fbdc,0,1,30);
    return Unk_SV(0);
}

// $script::player-force-meat-shield-struggle
// @func 0x00077b50
Unk_ScriptValue sub_0077b50(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(g_15f5110+0x55,0x4038b641,0,1,30);
    return Unk_SV(0);
}

// $script::player-force-flinch
// @func 0x00077bb0
Unk_ScriptValue sub_0077bb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    if (auto* p=GetPlayer(0)) {
        struct Hit {
            U64 field00;
            U32 field08;
            U32 pad;
            U64 field10;
            U32 field18;
            U32 pad2;
            Unk_Vec4 source, position;
        } hit;
        hit.field00=hit.field08=hit.field10=hit.field18=0;
        auto& f=frame(p);
        hit.position=f.GetLocatorWs().m_pos;
        __m128 pos=f.GetLocatorWs().m_pos.m;
        __m128 q=f.GetLocatorWs().m_rot.m;
        __m128 x=UnkV_Splat0(q), y=UnkV_Splat1(q);
        __m128 z=UnkV_Splat2(q), w=UnkV_Splat3(q);
        __m128 a=x*z+w*y, b=y*z-w*x;
        __m128 c=_mm_setzero_ps()-(x*x+y*y);
        __m128 v=_mm_unpackhi_ps(_mm_unpackhi_ps(a,c),b);
        hit.source=pos-((v+v)+_mm_setr_ps(0,0,1,0));
        slot<void>(at<void*>(p,0x1100),0x40,&hit);
    }
    return Unk_SV(0);
}

// $script::e3-hack-force-camera-side-left
// @func 0x00077d40
Unk_ScriptValue sub_0077d40(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto* p=GetPlayer(0);
    if (p && (at<U8>(p,0x578)&1)) timed(g_15f5110+0x56,0x7d89a82c,0,1,30);
    return Unk_SV(0);
}

// $script::disable-flashlight-layer
// @func 0x00078280
Unk_ScriptValue sub_0078280(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(&g_157dc29,0x49d850aa,0,1,30);
    return Unk_SV(0);
}

// $script::camera-dont-reset-on-player-spawn
// @func 0x00078f50
Unk_ScriptValue sub_0078f50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    g_15e19d5=1;
    return Unk_SV(0);
}

// $script::player-hide-arrow
// @func 0x00079740
Unk_ScriptValue sub_0079740(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(&g_160fa14,0x92df02e8,0,1,0);
    return Unk_SV(0);
}

// $script::get-player-down-health
// @func 0x00079df0
Unk_ScriptValue sub_0079df0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=sub_046ef40(it.sub_0812670(g_1520710,g_1520714));
    if (p && slot<void*>(p,0x9d8))
        return Unk_SV(slot<I32>(slot<void*>(p,0x9d8),0xb0));
    return Unk_SV(0);
}

// $script::kill-player-flashlight
// @func 0x0007a3a0
Unk_ScriptValue sub_007a3a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U32 index=it.sub_0811a10(0,g_1520714);
    auto& h=at<Unk_ProcessHandle>(g_15f5110,8);
    if (Process* p=Unk_ProcessFromHandle(h)) {
        alignas(16) U8 info[0x228];
        sub_0703250(info,g_156cc84,frame(p).GetLocatorWs().m_pos,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    }
    auto& light=g_15f3600[0].m_hFlashlight;
    Process* active=light.m_pRec && light.m_id ? light.m_pRec->m_pProcess : nullptr;
    if (active && active->field_8c==light.m_id) {
        auto* p=(Process*)GetPlayer(index);
        Unk_BoxedValue ret,args[4];
        for (auto& arg:args) { arg.m_value=0; arg.m_type=0; }
        sub_0a71ca0(&ret,nullptr,0,0x8654a18a,p ? p->m_pHandle : nullptr,
                    p ? p->field_8c : 0,args,args+1,args+2,args+3);
    }
    return Unk_SV(0);
}

// $script::attach-flashlight
// @func 0x0007a890
Unk_ScriptValue sub_007a890(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    U32 joint=it.NextStringId(g_1520710,g_1520714);
    I32 index=it.sub_08119f0(0,g_1520714);
    float r=it.NextFloat(0.6f,g_1520714);
    float g=it.NextFloat(0.56f,g_1520714);
    float b=it.NextFloat(0.444f,g_1520714);
    Locator loc;
    if (!p || !joint || it.sub_0812dd0(&loc,p,joint,g_1520710)<0) return Unk_SV(0);
    sub_04fa0f0(p,_mm_setzero_ps(),index,false,true,false,0.1f,"",_mm_setr_ps(r,g,b,1));
    return Unk_SV(1);
}

// $script::turn-flashlight-on
// @func 0x0007aa40
Unk_ScriptValue sub_007aa40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    bool on=it.sub_08119d0(true,g_1520714);
    if (p) message(p,on ? 0xf94e2f06 : 0xd935c371);
    return Unk_SV(p!=nullptr);
}

// $script::flashlight-drain-battery
// @func 0x0007ac00
Unk_ScriptValue sub_007ac00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    if (p) message(p,0x4269ddbc);
    return Unk_SV(p!=nullptr);
}

// $script::flashlight-reset
// @func 0x0007acf0
Unk_ScriptValue sub_007acf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    if (p) message(p,0x81465454);
    return Unk_SV(p!=nullptr);
}

// $script::is-flashlight-on?
// @func 0x0007ade0
Unk_ScriptValue sub_007ade0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812890(g_1647b94,g_1520714);
    if (!p) return Unk_SV(0);
    auto result=message(p,0xb1e5fa22);
    return Unk_SV(result.m_type && sub_0becf20((BoxedValue*)&result,false));
}

// $script::kill-flashlight
// @func 0x0007aef0
Unk_ScriptValue sub_007aef0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    bool found=false;   // set after the call [V 0x7af44]
    if (p) {
        sub_04fa7e0(p);
        found=true;
    }
    return Unk_SV(found);
}

// $script::are-melee-prompts-enabled?
// @func 0x0007c620
Unk_ScriptValue sub_007c620(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(slot<U8>(g_156a488,0x128));
}

// $script::player-set-good-position
// @func 0x0007d0f0
Unk_ScriptValue sub_007d0f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    if (GetPlayer(0)) sub_04a4940(GetPlayer(0));
    return Unk_SV(0);
}

// $script::deactivate-blur
// @func 0x0007e300
Unk_ScriptValue sub_007e300(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U32 index=it.sub_0811a10(0,g_1520714);
    if (GetPlayer(index)) sub_04aa790(GetPlayer(index));
    return Unk_SV(0);
}

// $script::restore-blur
// @func 0x0007e370
Unk_ScriptValue sub_007e370(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U32 index=it.sub_0811a10(0,g_1520714);
    if (GetPlayer(index)) sub_04aa990(GetPlayer(index));
    return Unk_SV(0);
}

// $script::set-light-fov
// @func 0x0007e8e0
Unk_ScriptValue sub_007e8e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    Process* p=it.sub_0812670(g_1520710,g_1520714);
    float fov=it.NextFloat(0,g_1520714);
    if (p) sub_04fa340(p,fov,0);
    return Unk_SV(0);
}

// $script::dont-collide-against-allies
// @func 0x00080370
Unk_ScriptValue sub_0080370(int argc,Unk_ScriptValue* argv,const void* self)
{
    U8 value=1;
    I32 duration=30;
    sub_0bca420(0x3f336bec,g_15f5110+0x61,&value,100,&duration,1.0f);
    return Unk_SV(0);
}

// $script::has-treasure?
// @func 0x000803c0
Unk_ScriptValue sub_00803c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    void* manager=g_156abe0;
    return Unk_SV(sub_0069250(manager,it.NextStringId(g_1520710,g_1520714)));
}

// $script::give-treasure
// @func 0x00080440
Unk_ScriptValue sub_0080440(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    bool a=it.sub_08119d0(false,g_1520714);
    bool b=it.sub_08119d0(false,g_1520714);
    sub_0069020(g_156abe0,id,true,a,b);
    return Unk_SV(0);
}

// $script::remove-treasure
// @func 0x000804f0
Unk_ScriptValue sub_00804f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    sub_0069bc0(g_156abe0,id);
    return Unk_SV(0);
}

// $script::give-ellie-comics
// @func 0x00080560
Unk_ScriptValue sub_0080560(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_006a060(g_156abe0);
    return Unk_SV(0);
}

// $script::give-joel-all-treasures
// @func 0x00080580
Unk_ScriptValue sub_0080580(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_006a120(g_156abe0);
    return Unk_SV(0);
}

// $script::give-ellie-default-treasures
// @func 0x000805a0
Unk_ScriptValue sub_00805a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    sub_0068470(g_156abe0,id);
    return Unk_SV(0);
}

// $script::remove-ellie-treasure
// @func 0x00080610
Unk_ScriptValue sub_0080610(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    sub_0069a00(g_156abe0,id);
    return Unk_SV(0);
}

// $script::give-profile-treasure
// @func 0x00080680
Unk_ScriptValue sub_0080680(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    U32 profile=it.sub_0811a90(0,g_1520714);
    sub_0069bf0(g_156abe0,id,true,profile);
    return Unk_SV(0);
}

// $script::get-joypad
// @func 0x00080710
Unk_ScriptValue sub_0080710(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto* p=sub_0042de0(&it,g_1520710,g_1520714);
    return Unk_SV(p ? sub_08147f0(at<I32>(p,0x27d4)) : 2);
}

// $script::set-player-current-dir-by-spawner
// @func 0x00080e70
Unk_ScriptValue sub_0080e70(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    it.sub_08118f0("set-player-current-dir-by-spawner doesn't work anymore!\n");
    return Unk_SV(0);
}

// $script::calc-new-phase-from-speed-tree
// @func 0x000819c0
Unk_ScriptValue sub_00819c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,6);
    auto* player=GetPlayer(it.sub_08119f0(0,g_1520714));
    float phase=it.NextFloat(0,g_1520714);
    float speed=it.NextFloat(4,g_1520714);
    auto* tree=(Unk_AnimStateSnapshot*)it.sub_0811b90(g_1520710,g_1520714);
    float scale=it.NextFloat(1,g_1520714);
    scale/=slot<float>(player,0x1a0);
    float step=it.NextFloat(0,g_1520714);
    slot<float>(player,0x1a0);
    // Q14: as sub_0081bf0, the float goes straight into the result [V 0x81ad0].
    Unk_ScriptValue result;
    result.m_float=sub_0081af0(tree,at<U32>(tree,0x98),phase,scale*speed,step,scale);
    return result;
}

// Recursive phase interpolation across blend nodes.
// @func 0x00081af0
float sub_0081af0(Unk_AnimStateSnapshot* tree,U32 index,float phase,float distance,float step,float end)
{
    auto* node=tree->GetNodeByIndex(index);
    U32 kind=at<U32>(node,0xc);
    if (kind==0xef949d7d) {
        auto* anim=at<Unk_9f99e0_Entry*>(sub_09d96f0(node),0x38);
        return ComputePhaseToTravelDistance(anim,true,phase,distance,step,end);
    }
    if (kind!=0xb249ac72) return 0;
    auto* blend=sub_09c9b40(node);
    U8 flags=at<U8>(blend,0x30);
    float a=sub_0081af0(tree,at<U32>(blend,0x28),phase,distance,step,end);
    if (flags&4) return a;
    float b=sub_0081af0(tree,at<U32>(blend,0x2c),phase,distance,step,end);
    float t=at<float>(blend,0x48);
    return (1-t)*a+b*t;
}

// $script::calc-start-phase
// @func 0x00081bf0
Unk_ScriptValue sub_0081bf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    I32 player=it.sub_08119f0(0,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    // Q14: the float is stored straight into the result (upper half not cleared): it stays in a
    // float register across the iterator's destructor and is moved to eax after it [V 0x81c75].
    Unk_ScriptValue result;
    result.m_float=sub_04d1110(player,id,-1,0,1);
    return result;
}

// $script::calc-start-phase-max-frames
// @func 0x00081c90
Unk_ScriptValue sub_0081c90(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    I32 player=it.sub_08119f0(0,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    I32 limit=it.sub_08119f0(0,g_1520714);
    // Q14: the float is stored straight into the result (upper half not cleared): it stays in a
    // float register across the iterator's destructor and is moved to eax after it [V 0x81c75].
    Unk_ScriptValue result;
    result.m_float=sub_04d1110(player,id,limit,0,1);
    return result;
}

// $script::calc-start-phase-range
// @func 0x00081d40
Unk_ScriptValue sub_0081d40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    I32 player=it.sub_08119f0(0,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    float lo=it.NextFloat(0,g_1520714);
    float hi=it.NextFloat(0,g_1520714);
    // Q14: the float is stored straight into the result (upper half not cleared): it stays in a
    // float register across the iterator's destructor and is moved to eax after it [V 0x81c75].
    Unk_ScriptValue result;
    result.m_float=sub_04d1110(player,id,-1,lo,hi);
    return result;
}

// $script::calc-start-phase-max-frames-tree
// @func 0x00081e00
Unk_ScriptValue sub_0081e00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    I32 player=it.sub_08119f0(0,g_1520714);
    auto* context=(U8*)it.sub_0811b70(nullptr,g_1520714);
    auto* desc=(const Unk_AnimStateDesc*)it.sub_0811b70(nullptr,g_1520714);
    I32 limit=it.sub_08119f0(0,g_1520714);
    // Q14: the float is stored straight into the result (upper half not cleared): it stays in a
    // float register across the iterator's destructor and is moved to eax after it [V 0x81c75].
    Unk_ScriptValue result;
    result.m_float=sub_04d1390(player,at<Unk_AnimStateSnapshot*>(context,0x10),desc,limit,0,1);
    return result;
}

// $script::player-disable-wall-touch
// @func 0x00082330
Unk_ScriptValue sub_0082330(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(g_15f5110+0x52,0x87bb73eb,1,0,30);
    return Unk_SV(0);
}

// $script::player-check-for-got-hit
// @func 0x00082390
Unk_ScriptValue sub_0082390(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    I32 index=it.sub_08119f0(0,g_1520714);
    if (GetPlayer(index)) sub_04ad2c0(GetPlayer(index));
    return Unk_SV(0);
}

// $script::spawn-entity-facing-away-from-player
// @func 0x00082b60
Unk_ScriptValue sub_0082b60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    return spawn(it,false);
}

// $script::wait-spawn-entity-facing-away-from-player
// @func 0x00082d50
Unk_ScriptValue sub_0082d50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    return spawn(it,true);
}

// $script::is-wearing-backpack?
// @func 0x00083010
Unk_ScriptValue sub_0083010(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Process* p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    auto result=message(p,0x993613bc);
    if (result.m_type) return Unk_SV(sub_0becf20((BoxedValue*)&result,false));
    auto* props=sub_0041280(p);
    return Unk_SV(props && sub_07a96d0_index(props,2)>=0);
}

// $script::get-player-buff-level
// @func 0x000841b0
Unk_ScriptValue sub_00841b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto* p=GetPlayer(it.sub_08119f0(0,g_1520714));
    return Unk_SV(p ? slot<signed char>(at<void*>(p,0x11c0),0x1d8,id) : -1);
}

// $script::give-player-buff-level
// @func 0x00084250
Unk_ScriptValue sub_0084250(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    I32 level=it.sub_08119f0(-1,g_1520714);
    if (auto* p=GetPlayer(it.sub_08119f0(0,g_1520714)))
        slot<void>(at<void*>(p,0x11c0),0x1c8,id,(signed char)level);
    return Unk_SV(0);
}

// $script::get-buff-amount
// @func 0x00084300
Unk_ScriptValue sub_0084300(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto* p=(Process*)GetPlayer(it.sub_08119f0(0,g_1520714));
    Unk_ProcessHandle h={p ? p->m_pHandle : nullptr,p ? p->field_8c : 0};
    // Q14: the float is stored straight into the result (upper half not cleared): it stays in a
    // float register across the iterator's destructor and is moved to eax after it [V 0x81c75].
    Unk_ScriptValue result;
    result.m_float=g_151dbf8.sub_038d490(id,h,0.0f,nullptr);
    return result;
}

// $script::set-recieves-light-from-player-flashlight
// @func 0x00084510
Unk_ScriptValue sub_0084510(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    drawFlag(it,0x20);
    return Unk_SV(0);
}

// $script::set-cast-shadows-in-player-flashlight
// @func 0x000845c0
Unk_ScriptValue sub_00845c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    drawFlag(it,0x800);
    return Unk_SV(0);
}

// $script::make-listen-mode-noise-at-position
// @func 0x00084670
Unk_ScriptValue sub_0084670(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    Unk_ScriptWord id;
    id.m_value=it.NextStringId(g_1520710,g_1520714);
    auto* v=(float*)it.sub_0811b90(g_1520710,g_1520714);
    if (v && id.m_value) {
        Unk_Vec4 pos=_mm_setr_ps(v[0],v[1],v[2],v[1]);
        Unk_Vec4 rot=_mm_setr_ps(0,0,0,1);
        ((Unk_ListenMode*)g_178c858)->sub_0a9d6a0(pos,rot,&id.m_value);
    }
    return Unk_SV(0);
}

// $script::player-playing-injured-partials?
// @func 0x00084740
Unk_ScriptValue sub_0084740(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto* p=GetPlayer(0);
    return Unk_SV(p ? slot<bool>(at<void*>(p,0x11c8),0x38) : false);
}

// $script::is-listen-mode-enabled?
// @func 0x00084a80
Unk_ScriptValue sub_0084a80(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(at<U32>(g_156a488,0x2ebc) && g_15198f8.sub_00727f0()<4);
}

// $script::heard-ellie-joke-section
// @func 0x00084b00
Unk_ScriptValue sub_0084b00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    sub_04f4bd0(g_15eed78,1,id,0);
    const U32 keys[]={0x99785cf0,0x943b7a29,0x90fa679e,0x8ebd379b,0x8a7c2a2c};
    I32 count=0;
    for (U32 key:keys) {
        I32 value=0;
        sub_04f4990(g_15eed78,&value,key);
        if (value>0) ++count;
    }
    g_15686f0.sub_0030ea0(0x331ab5d6,count);
    return Unk_SV(0);
}

#include "unk/camera.h"
extern U32 g_158a9a4[];
extern U8 g_15f7721,g_15790c8,g_1575558[],g_1590220;
alignas(8) U8 g_156e3a8[0x984];
void sub_0bca190(float*,const float*,U32,void*,float);
void* sub_074df10(Unk_CameraManager*,U32);
void sub_074ec20(Unk_CameraManager*);
void sub_0a7a870(Unk_ProcessMgr*,U32);
void sub_0022050(U32);
void sub_0022350();
void sub_0022430();
void sub_0310140(void*,U32);
void sub_049c6d0(I32);
void sub_06490e0(I32);
bool sub_07077d0(Unk_1622210*);
void sub_070a5f0(void*,I32);
bool sub_0056a20(void*,U32);
bool sub_0056c10(void*);
I32 sub_00727f0(void*) asm("_ZN11Unk_15198f811sub_00727f0Ev");
I32 sub_0072e80(const Unk_15198f8*);
void clearBodies(void*) asm("_ZN15Unk_BodyManager5ClearEv");
void stopMovie(void*) asm("_ZN15Unk_MoviePlayer11sub_083caf0Ev");
struct Unk_GameHud;
void sub_06107b0(Unk_GameHud*);
struct Unk_181dc20;
extern Unk_181dc20 g_181dc20;
void sub_0af1c30(Unk_181dc20*,bool);
bool sub_00829a0(Process*,void*);
bool sub_00829f0(Process*,void*);
#include "unk/render.h"
#include "unk/text.h"
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
extern U8 g_15e1a91,g_158a9af;
extern U32 g_1519abc;
struct Unk_7ca90 {
    Unk_ProcessHandle handles[8];
    I32 ids[8];
};
Unk_7ca90 g_156d498;
class Process3dText : public NdLocatableObject {
public:
    ~Process3dText() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 text;
    float scale,color[4];
    Process3dText() : color{0,0,0,1} {}
};
struct Unk_7ccd0 : Unk_SpawnInfo_14ed1f0 {
    U32 text;
    float scale,color[4];
    Unk_7ccd0() : Unk_SpawnInfo_14ed1f0(0xe2c33485) {}
};
inline void* operator new(size_t,void* p) noexcept {return p;}
static_assert(sizeof(Process3dText)==0x160,"allocation");
void sub_007cae0(Unk_7ca90*);
I32 sub_007ccd0(Unk_7ca90*,U32,BoundFrame*,float,const float*);
Process3dText* sub_0084df0(Unk_ProcessHandle*);
void sub_0084e70(Process3dText*);
static_assert(__builtin_offsetof(Process3dText,text)==0x13c,"native text");
static_assert(__builtin_offsetof(Unk_7ccd0,text)==0x90,"spawn text");
void sub_028c910(U32);
void sub_028c960(U32);
void sub_028cbe0(U32);
void EnableCameraCutCompensate(U32);
void setBodyPriority(void*,U8) asm("_ZN15Unk_BodyManager11SetPriorityEh");
bool sub_0bce8e0(U32,U32);
void sub_0a69300(I32);
void sub_0610cd0(Unk_GameHud*);
bool sub_01ad4b0(StringId32);
void sub_007cfe0(Unk_7ca90*,I32);
extern U8 g_158a9ac,g_1556125;
extern float g_1556128,g_158a684;
extern Unk_CameraConfig g_1637a40,g_163a2a0,g_163a3c0;
extern Unk_CameraConfig* const g_1512b00,*const g_1512b08,*const g_1512b10,
    *const g_1512b18,*const g_1512b28,*const g_1512b40;
struct Unk_LevelMgr;
struct SsContext;
struct SsInstance;
extern Unk_1524a70 g_1524a70;
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,StringId32);
SsContext* sub_0761c10();
SsInstance* sub_07624b0(SsContext*,int);
StringId32 sub_0763650(SsInstance*);
void sub_02982a0(Process*,const void*,bool,float);
extern "C" char* strncpy(char*,const char*,size_t);
bool sub_0079850(Process*,void*);
NdGameObject* sub_07dbfd0(Process*);
Process* sub_0a6c2d0(const RigidBody*);
void sub_07cb4d0(ProcessPhysRope*);
void SetTempLayerMask(float,ProcessPhysRope*,U64);
float GetProcessDeltaTime();
#include "unk/game-weapon.h"
void* sub_07be670(Process*);
Character* sub_00ed3e0(Process*);
Process* sub_00f85d0(Character*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_007b400(ScriptArgIterator*,Process*,const Unk_Vec4*,Process*,U32,I32,I32,bool);
extern int g_1647b98;
Locator sub_0795d20(const EntitySpawner*);
U8 sub_0062b70(U32);
I32 sub_0062b90(U8);
#include "unk/game-ai.h"
#include "unk/level.h"
#include "unk/spline.h"
#include "unk/simd-vec.h"
#include "unk/msg.h"
struct Unk_RegionEntry;
struct Unk_RegionControl;
Unk_RegionEntry* sub_0799d90(const Level*,U32,U64);
Process* sub_0805250(Unk_RegionControl*);
Locator sub_0796a00(const EntitySpawner*);
bool sub_03fd980(void*,const float*,float);
extern U8 g_172e520[];
void sub_0a35cc0(U8*,I32,float);
// id-group.cpp keeps its ID group class private. Use the same stack ABI as 0x7bdf0.
struct Unk_7bdf0 { U64 data[6]; };
void initGroup(Unk_7bdf0*,U32) asm("_ZN14Unk_IdGroupRefC2Ej");
bool validGroup(const Unk_7bdf0*) asm("_ZNK14Unk_IdGroupRef7IsValidEv");
U32 countGroup(Unk_7bdf0*) asm("_ZN14Unk_IdGroupRef5CountEv");
U64 groupItem(Unk_7bdf0*,U32) asm("_ZN14Unk_IdGroupRef3GetEj");
static float distance89(const Unk_Vec4& a,const Unk_Vec4& b)
{
    auto d=_mm_sub_ps(a.m,b.m);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d)));
}
#include "unk/assert.h"
extern float g_151a42c;
bool startMovie(void*,U32) asm("_ZN15Unk_MoviePlayer11sub_083c9e0Ej");
void sub_0af1550(Unk_181dc20*,U32,float,bool,bool);
void sub_00556f0(void*,float,float,float,U32,U32,Unk_ProcessHandle);
void sub_0723990(void*,I32);
U32 sub_007d620(U32,Process*,U32,U32,const Unk_Vec4*,float,float);
static void soundValue89(Process* p,U32 id,float value)
{
    Unk_BoxedValue out,args[4]{};
    args[0].m_type=6;
    __builtin_memcpy(&args[0].m_value,&value,4);
    sub_0a71ca0(&out,nullptr,0,id,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
}
Process* LookupProcessByPid(Process*,U32);
void sub_0c84640(const char*,...);
void sub_0c84610(U32);
void sub_0bd4360(I32,const void*,const void*,U32,void*,float);
void sub_0bd2f10(U32,void*,U32,void*,float);
void sub_0bc7a70(U32,bool,float,float,float);
void sub_0bc7e80(U32,bool,float,float,float);
void sub_0bc8020(U32,float,float,float);
static void renderLog89(const char* text)
{
    if (g_181a770[0x474]) {
        sub_0c84610(2);
        sub_0c84640(text);
    }
}
#include "unk/game-explosion.h"
void SendNetEventSpawnProjectileThrowable(Process*);
static void optionalHandle89(ScriptArgIterator& it,Unk_ProcessHandle& h)
{
    auto p=it.sub_0812890(g_1647b94,g_1520714);
    h.m_pRec=p?p->m_pHandle:nullptr;
    h.m_id=p?p->field_8c:0;
}
static BoundFrame point89(const float* v)
{
    return BoundFrame(Unk_Vec4(_mm_setr_ps(v[0],v[1],v[2],v[1])),Unk_Binding());
}
#include "unk/ndlib-fx.h"
class CarryObject;
CarryObject* sub_02c1ad0(Process*);
void sub_02d1c10(CarryObject*,bool,float);
void* sub_07e0050(Process*);
static CarryObject* ladder89(Process* p)
{
    if (!p || at<U32>(p,0x30)!=0x310f465e) return nullptr;
    auto c=sub_02c1ad0(p);
    return slot<bool>(c,0x3e0) || slot<bool>(c,0x3e8)?c:nullptr;
}
static bool light89(void* p)
{
    return p && sub_0bebb00(at<Unk_TypeRecord*>(p,0x38),0x18ae0208);
}
extern float g_1520a00;
void sub_0612880(Unk_GameHud*,const I32*);
void sub_06128d0(Unk_GameHud*,I32,I32);
bool startMovieSound(void*,U32,bool) asm("_ZN15Unk_MoviePlayer10StartSoundEjb");
void music89(void*,U32) asm("_ZN14NdMusicManager11sub_072adc0Ej");
void sub_0705bd0(void*,const char*,I32,const char*,I32,I32);
bool sub_0022f90(I32);
extern "C" int snprintf(char*,size_t,const char*,...);
static void hud89(int offset,U8 value)
{
    I32 duration=30;
    sub_0bca420(0x44a7360e,g_15ff120+offset,&value,100,&duration,1);
}
U32 musicStatus89(void*) asm("_ZN14NdMusicManager11sub_072b440Ev");
void prefetch89(void*,U32) asm("_ZN14NdMusicManager11sub_072ae40Ej");
void suppress89(void*,I32) asm("_ZN14NdMusicManager11sub_0727c90Ei");
void sub_0723b60(Unk_1622210*,U32);
void sub_070d390(Unk_1622210*,I32,int8_t);
void sub_071aeb0(void*,I32*,I32);
void sub_0722420(void*,I32*,I32,I32);
void sub_0722480(void*,I32*,I32);
float sub_0718dc0(Unk_1622210*,const char*,float);
bool UnlockTutorialMessage(Unk_GameHud*,U32);
bool ShowTutorialMessage(Unk_GameHud*,U32,bool,U8);
void sub_0610d90(Unk_GameHud*,void*,void*,bool);
struct Unk_9f99e0_Clip;
Unk_9f99e0_Entry* sub_09d7100(U32,U32,U32,bool);
float sub_09dc0a0(const Unk_9f99e0_Clip*,float);
struct Unk_Region;
struct Unk_82290 { Unk_Region** region; U32* type; U32* count; };
bool sub_0082290(Process*,void*);
const void* itemEntry89(void*) asm("_ZNK10ItemPickup11sub_02c0c90Ev");
bool sub_0807b90(Unk_Region*,const Unk_Vec4*,bool*,bool,bool,Unk_Vec4*,float);
void* sub_07a0120(const Unk_LevelMgr*,U32);
Process* sub_07d3b70(void*);
extern U8 g_16477d0[];
#include "unk/save.h"

bool sub_003fea0(EntitySpawner*);
bool sub_003fcb0(EntitySpawner*);
void sub_0a723e0(Unk_Event*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
void sub_0becb40(void**,void*);
static void send89(Process* p,U32 key,Unk_BoxedValue* args)
{
    Unk_BoxedValue out;
    sub_0a71ca0(&out,nullptr,0,key,p?p->m_pHandle:nullptr,p?p->field_8c:0,args,args+1,args+2,args+3);
}
struct Unk_83a90 {
    U32 id,a,kindA,b,kindB;
    I32 stamp;
    char text[128];
};
static_assert(sizeof(Unk_83a90)==0x98,"annotation stride");
int sub_0083a90(U8*,U32,const char*);
void sub_0083c90(U8*,U32);
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
U32 sub_0389580(Unk_NetPlayerTracker*,U32,Unk_NetBuffSource*);
void sub_0610e20(Unk_GameHud*,I32,float,float,float);
bool sub_0becf20(const BoxedValue*,bool);
Unk_TypeRecord g_156d408;
static Unk_ScriptNativeRecord g_156cc88;
static Unk_ScriptNativeRecord g_156cca0;
static Unk_ScriptNativeRecord g_156ccb8;
static Unk_ScriptNativeRecord g_156ccd0;
static Unk_ScriptNativeRecord g_156cce8;
static Unk_ScriptNativeRecord g_156cd00;
static Unk_ScriptNativeRecord g_156cd18;
static Unk_ScriptNativeRecord g_156cd30;
static Unk_ScriptNativeRecord g_156cd48;
static Unk_ScriptNativeRecord g_156cd60;
static Unk_ScriptNativeRecord g_156cd78;
static Unk_ScriptNativeRecord g_156cd90;
static Unk_ScriptNativeRecord g_156cda8;
static Unk_ScriptNativeRecord g_156cdc0;
static Unk_ScriptNativeRecord g_156cdd8;
static Unk_ScriptNativeRecord g_156cdf0;
static Unk_ScriptNativeRecord g_156ce08;
static Unk_ScriptNativeRecord g_156ce20;
static Unk_ScriptNativeRecord g_156ce38;
static Unk_ScriptNativeRecord g_156ce50;
static Unk_ScriptNativeRecord g_156ce68;
static Unk_ScriptNativeRecord g_156ce80;
static Unk_ScriptNativeRecord g_156ce98;
static Unk_ScriptNativeRecord g_156ceb0;
static Unk_ScriptNativeRecord g_156cec8;
static Unk_ScriptNativeRecord g_156cee0;
static Unk_ScriptNativeRecord g_156cef8;
static Unk_ScriptNativeRecord g_156cf10;
static Unk_ScriptNativeRecord g_156cf28;
static Unk_ScriptNativeRecord g_156cf40;
static Unk_ScriptNativeRecord g_156cf58;
static Unk_ScriptNativeRecord g_156cf70;
static Unk_ScriptNativeRecord g_156cf88;
static Unk_ScriptNativeRecord g_156cfa0;
static Unk_ScriptNativeRecord g_156cfb8;
static Unk_ScriptNativeRecord g_156cfd0;
static Unk_ScriptNativeRecord g_156cfe8;
static Unk_ScriptNativeRecord g_156d000;
static Unk_ScriptNativeRecord g_156d018;
static Unk_ScriptNativeRecord g_156d030;
static Unk_ScriptNativeRecord g_156d048;
static Unk_ScriptNativeRecord g_156d060;
static Unk_ScriptNativeRecord g_156d078;
static Unk_ScriptNativeRecord g_156d090;
static Unk_ScriptNativeRecord g_156d0a8;
static Unk_ScriptNativeRecord g_156d0c0;
static Unk_ScriptNativeRecord g_156d0d8;
static Unk_ScriptNativeRecord g_156d0f0;
static Unk_ScriptNativeRecord g_156d108;
static Unk_ScriptNativeRecord g_156d120;
static Unk_ScriptNativeRecord g_156d138;
static Unk_ScriptNativeRecord g_156d150;
static Unk_ScriptNativeRecord g_156d168;
static Unk_ScriptNativeRecord g_156d180;
static Unk_ScriptNativeRecord g_156d198;
static Unk_ScriptNativeRecord g_156d1b0;
static Unk_ScriptNativeRecord g_156d1c8;
static Unk_ScriptNativeRecord g_156d1e0;
static Unk_ScriptNativeRecord g_156d1f8;
static Unk_ScriptNativeRecord g_156d210;
static Unk_ScriptNativeRecord g_156d228;
static Unk_ScriptNativeRecord g_156d240;
static Unk_ScriptNativeRecord g_156d258;
static Unk_ScriptNativeRecord g_156d270;
static Unk_ScriptNativeRecord g_156d288;
static Unk_ScriptNativeRecord g_156d2a0;
static Unk_ScriptNativeRecord g_156d2b8;
static Unk_ScriptNativeRecord g_156d2d0;
static Unk_ScriptNativeRecord g_156d2e8;
static Unk_ScriptNativeRecord g_156d300;
static Unk_ScriptNativeRecord g_156d318;
static Unk_ScriptNativeRecord g_156d330;
static Unk_ScriptNativeRecord g_156d348;
static Unk_ScriptNativeRecord g_156d360;
static Unk_ScriptNativeRecord g_156d378;
static Unk_ScriptNativeRecord g_156d390;
static Unk_ScriptNativeRecord g_156d3a8;
static Unk_ScriptNativeRecord g_156d3c0;
static Unk_ScriptNativeRecord g_156d3d8;
static Unk_ScriptNativeRecord g_156d3f0;
static Unk_ScriptNativeRecord g_156d538;
static Unk_ScriptNativeRecord g_156d550;
static Unk_ScriptNativeRecord g_156d568;
static Unk_ScriptNativeRecord g_156d580;
static Unk_ScriptNativeRecord g_156d598;
static Unk_ScriptNativeRecord g_156d5b0;
static Unk_ScriptNativeRecord g_156d5c8;
static Unk_ScriptNativeRecord g_156d5e0;
static Unk_ScriptNativeRecord g_156d5f8;
static Unk_ScriptNativeRecord g_156d610;
static Unk_ScriptNativeRecord g_156d628;
static Unk_ScriptNativeRecord g_156d640;
static Unk_ScriptNativeRecord g_156d658;
static Unk_ScriptNativeRecord g_156d670;
static Unk_ScriptNativeRecord g_156d688;
static Unk_ScriptNativeRecord g_156d6a0;
static Unk_ScriptNativeRecord g_156d6b8;
static Unk_ScriptNativeRecord g_156d6d0;
static Unk_ScriptNativeRecord g_156d6e8;
static Unk_ScriptNativeRecord g_156d700;
static Unk_ScriptNativeRecord g_156d718;
static Unk_ScriptNativeRecord g_156d730;
static Unk_ScriptNativeRecord g_156d748;
static Unk_ScriptNativeRecord g_156d760;
static Unk_ScriptNativeRecord g_156d778;
static Unk_ScriptNativeRecord g_156d790;
static Unk_ScriptNativeRecord g_156d7a8;
static Unk_ScriptNativeRecord g_156d7c0;
static Unk_ScriptNativeRecord g_156d7d8;
static Unk_ScriptNativeRecord g_156d7f0;
static Unk_ScriptNativeRecord g_156d808;
static Unk_ScriptNativeRecord g_156d820;
static Unk_ScriptNativeRecord g_156d838;
static Unk_ScriptNativeRecord g_156d850;
static Unk_ScriptNativeRecord g_156d868;
static Unk_ScriptNativeRecord g_156d880;
static Unk_ScriptNativeRecord g_156d898;
static Unk_ScriptNativeRecord g_156d8b0;
static Unk_ScriptNativeRecord g_156d8c8;
static Unk_ScriptNativeRecord g_156d8e0;
static Unk_ScriptNativeRecord g_156d8f8;
static Unk_ScriptNativeRecord g_156d910;
static Unk_ScriptNativeRecord g_156d928;
static Unk_ScriptNativeRecord g_156d940;
static Unk_ScriptNativeRecord g_156d958;
static Unk_ScriptNativeRecord g_156d970;
static Unk_ScriptNativeRecord g_156d988;
static Unk_ScriptNativeRecord g_156d9a0;
static Unk_ScriptNativeRecord g_156d9b8;
static Unk_ScriptNativeRecord g_156d9d0;
static Unk_ScriptNativeRecord g_156d9e8;
static Unk_ScriptNativeRecord g_156da00;
static Unk_ScriptNativeRecord g_156da18;
static Unk_ScriptNativeRecord g_156da30;
static Unk_ScriptNativeRecord g_156da48;
static Unk_ScriptNativeRecord g_156da60;
static Unk_ScriptNativeRecord g_156da78;
static Unk_ScriptNativeRecord g_156da90;
static Unk_ScriptNativeRecord g_156daa8;
static Unk_ScriptNativeRecord g_156dac0;
static Unk_ScriptNativeRecord g_156dad8;
static Unk_ScriptNativeRecord g_156daf0;
static Unk_ScriptNativeRecord g_156db08;
static Unk_ScriptNativeRecord g_156db20;
static Unk_ScriptNativeRecord g_156db38;
static Unk_ScriptNativeRecord g_156db50;
static Unk_ScriptNativeRecord g_156db68;
static Unk_ScriptNativeRecord g_156db80;
static Unk_ScriptNativeRecord g_156db98;
static Unk_ScriptNativeRecord g_156dbb0;
static Unk_ScriptNativeRecord g_156dbc8;
static Unk_ScriptNativeRecord g_156dbe0;
static Unk_ScriptNativeRecord g_156dbf8;
static Unk_ScriptNativeRecord g_156dc10;
static Unk_ScriptNativeRecord g_156dc28;
static Unk_ScriptNativeRecord g_156dc40;
static Unk_ScriptNativeRecord g_156dc58;
static Unk_ScriptNativeRecord g_156dc70;
static Unk_ScriptNativeRecord g_156dc88;
static Unk_ScriptNativeRecord g_156dca0;
static Unk_ScriptNativeRecord g_156dcb8;
static Unk_ScriptNativeRecord g_156dcd0;
static Unk_ScriptNativeRecord g_156dce8;
static Unk_ScriptNativeRecord g_156dd00;
static Unk_ScriptNativeRecord g_156dd18;
static Unk_ScriptNativeRecord g_156dd30;
static Unk_ScriptNativeRecord g_156dd48;
static Unk_ScriptNativeRecord g_156dd60;
static Unk_ScriptNativeRecord g_156dd78;
static Unk_ScriptNativeRecord g_156dd90;
static Unk_ScriptNativeRecord g_156dda8;
static Unk_ScriptNativeRecord g_156ddc0;
static Unk_ScriptNativeRecord g_156ddd8;
static Unk_ScriptNativeRecord g_156ddf0;
static Unk_ScriptNativeRecord g_156de08;
static Unk_ScriptNativeRecord g_156de20;
static Unk_ScriptNativeRecord g_156de38;
static Unk_ScriptNativeRecord g_156de50;
static Unk_ScriptNativeRecord g_156de68;
static Unk_ScriptNativeRecord g_156de80;
static Unk_ScriptNativeRecord g_156de98;
static Unk_ScriptNativeRecord g_156deb0;
static Unk_ScriptNativeRecord g_156dec8;
static Unk_ScriptNativeRecord g_156dee0;
static Unk_ScriptNativeRecord g_156def8;
static Unk_ScriptNativeRecord g_156df10;
static Unk_ScriptNativeRecord g_156df28;
static Unk_ScriptNativeRecord g_156df40;
static Unk_ScriptNativeRecord g_156df58;
static Unk_ScriptNativeRecord g_156df70;
static Unk_ScriptNativeRecord g_156df88;
static Unk_ScriptNativeRecord g_156dfa0;
static Unk_ScriptNativeRecord g_156dfb8;
static Unk_ScriptNativeRecord g_156dfd0;
static Unk_ScriptNativeRecord g_156dfe8;
static Unk_ScriptNativeRecord g_156e000;
static Unk_ScriptNativeRecord g_156e018;
static Unk_ScriptNativeRecord g_156e030;
static Unk_ScriptNativeRecord g_156e048;
static Unk_ScriptNativeRecord g_156e060;
static Unk_ScriptNativeRecord g_156e078;
static Unk_ScriptNativeRecord g_156e090;
static Unk_ScriptNativeRecord g_156e0a8;
static Unk_ScriptNativeRecord g_156e0c0;
static Unk_ScriptNativeRecord g_156e0d8;
static Unk_ScriptNativeRecord g_156e0f0;
static Unk_ScriptNativeRecord g_156e108;
static Unk_ScriptNativeRecord g_156e120;
static Unk_ScriptNativeRecord g_156e138;
static Unk_ScriptNativeRecord g_156e150;
static Unk_ScriptNativeRecord g_156e168;
static Unk_ScriptNativeRecord g_156e180;
static Unk_ScriptNativeRecord g_156e198;
static Unk_ScriptNativeRecord g_156e1b0;
static Unk_ScriptNativeRecord g_156e1c8;
static Unk_ScriptNativeRecord g_156e1e0;
static Unk_ScriptNativeRecord g_156e1f8;
static Unk_ScriptNativeRecord g_156e210;
static Unk_ScriptNativeRecord g_156e228;
static Unk_ScriptNativeRecord g_156e240;
static Unk_ScriptNativeRecord g_156e258;
static Unk_ScriptNativeRecord g_156e270;
static Unk_ScriptNativeRecord g_156e288;
static Unk_ScriptNativeRecord g_156e2a0;
static Unk_ScriptNativeRecord g_156e2b8;
static Unk_ScriptNativeRecord g_156e2d0;
static Unk_ScriptNativeRecord g_156e2e8;
static Unk_ScriptNativeRecord g_156e300;
static Unk_ScriptNativeRecord g_156e318;
static Unk_ScriptNativeRecord g_156e330;
static Unk_ScriptNativeRecord g_156e348;
static Unk_ScriptNativeRecord g_156e360;
static Unk_ScriptNativeRecord g_156e378;
static Unk_ScriptNativeRecord g_156e390;
static Unk_ScriptNativeRecord g_156ed30;
static Unk_ScriptNativeRecord g_156ed48;
static Unk_ScriptNativeRecord g_156ed60;
static Unk_ScriptNativeRecord g_156ed78;
static Unk_ScriptNativeRecord g_156ed90;
static Unk_ScriptNativeRecord g_156eda8;
static Unk_ScriptNativeRecord g_156edc0;
static Unk_ScriptNativeRecord g_156edd8;
static Unk_ScriptNativeRecord g_156edf0;
static Unk_ScriptNativeRecord g_156ee08;
static Unk_ScriptNativeRecord g_156ee20;
static Unk_ScriptNativeRecord g_156ee38;
static Unk_ScriptNativeRecord g_156ee50;
static Unk_ScriptNativeRecord g_156ee68;
static Unk_ScriptNativeRecord g_156ee80;
static Unk_ScriptNativeRecord g_156ee98;
static Unk_ScriptNativeRecord g_156eeb0;
static Unk_ScriptNativeRecord g_156eec8;
static Unk_ScriptNativeRecord g_156eee0;
static Unk_ScriptNativeRecord g_156eef8;
static Unk_ScriptNativeRecord g_156ef10;
static Unk_ScriptNativeRecord g_156ef28;
static Unk_ScriptNativeRecord g_156ef40;
static Unk_ScriptNativeRecord g_156ef58;
static Unk_ScriptNativeRecord g_156ef70;
static Unk_ScriptNativeRecord g_156ef88;

// $script::set-clock-multiplier

// @func 0x000779c0
Unk_ScriptValue sub_00779c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    sub_0bca190(&at<float>(g_156a480,0x90),&a,230,GetContextProcess(),1);
    sub_0bca190(&at<float>(g_156a480,0x48),&b,230,GetContextProcess(),1);
    return Unk_SV(1);
}

// $script::force-infected-update-splashers

// @func 0x00077a90
Unk_ScriptValue sub_0077a90(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(&g_15790c8,0x7716bd68,0,1,30);
    return Unk_SV(0);
}

// $script::force-gun-side-left

// @func 0x00077cc0
Unk_ScriptValue sub_0077cc0(int argc,Unk_ScriptValue* argv,const void* self)
{
    g_158a9a4[0]=1;
    return Unk_SV(0);
}

// $script::force-gun-side-right

// @func 0x00077cd0
Unk_ScriptValue sub_0077cd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    g_158a9a4[0]=1;
    return Unk_SV(0);
}

// $script::set-gas-can-is-full

// @func 0x00077ce0
Unk_ScriptValue sub_0077ce0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    g_15f7721=it.sub_08119d0(false,g_1520714);
    return Unk_SV(0);
}

// $script::camera-dont-collide-aim-cam-versus-npcs

// @func 0x00077db0
Unk_ScriptValue sub_0077db0(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto dst=(U8*)&g_1525030+0x36;
    timed(dst,0x8d788dba,0,1,0);
    *dst=1;
    return Unk_SV(0);
}

// $script::camera-get-animated-index

// @func 0x00077e20
Unk_ScriptValue sub_0077e20(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto p=sub_074df10(sub_0748060(0),0x19d7b399);
    return Unk_SV(p?at<I32>(p,0x2c4):-1);
}

// $script::camera-set-default-follow

// @func 0x00077e50
Unk_ScriptValue sub_0077e50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.sub_0811a90(0,g_1520714);
    I32 priority=it.sub_08119f0(0,g_1520714);
    if (id) sub_028c6f0(0,id,priority);
    return Unk_SV(0);
}

// $script::camera-force-strafe-look-at

// @func 0x00077ed0
Unk_ScriptValue sub_0077ed0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto point=(Unk_Vec4*)it.sub_0811b90(g_1520710,g_1520714);
    float seconds=it.NextFloat(0,g_1520714);
    if (!point) return Unk_SV(0);
    const Unk_CameraConfig* config=&g_158a780;
    auto camera=sub_028c7d0(0,&config);
    if (!camera or at<U32>(camera,0x30)!=0x32b86952) return Unk_SV(0);
    auto origin=sub_074a020(0).m_pos;
    Unk_Vec4 dir(_mm_blend_ps(_mm_sub_ps(point->m,origin.m),_mm_setzero_ps(),10));
    float len=_mm_cvtss_f32(_mm_dp_ps(dir.m,dir.m,0x71));
    if (!(len>1.e-30f)) return Unk_SV(0);
    float inv=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(len)));
    inv+=.5f*inv*(1-inv*inv*len);
    dir.m=_mm_mul_ps(dir.m,_mm_set1_ps(inv));
    if (_mm_cvtss_f32(_mm_dp_ps(dir.m,dir.m,0x71))>0) sub_02982a0((Process*)camera,&dir,false,seconds);
    return Unk_SV(0);
}

// $script::camera-set-slow-controls

// @func 0x00078050
Unk_ScriptValue sub_0078050(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed((U8*)&g_1525030+0x35,0x97f64dc0,0,1,30);
    return Unk_SV(0);
}

// $script::camera-local-space

// @func 0x000780b0
Unk_ScriptValue sub_00780b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    float value=100000000.f;
    I32 duration=30;
    sub_0bca690(0xbd729fa7,(float*)(g_15f5110+0x40),&value,100,&duration,1);
    U8 on=1;
    I32 onDuration=30;   // separate local per call [V 0x78116]
    sub_0bca420(0x06f08ee3,g_15f5110+0x135,&on,100,&onDuration,1);
    // Q14: timed(g_15f5110+0x44,0x42b39af3,1,0,30) written out; its locals sit below this
    // function's own [V 0x78126..0x78157].
    U8 initial=1;
    sub_0bcb980(g_15f5110+0x44,&initial);
    U8 v=0;
    I32 d=30;
    sub_0bca420(0x42b39af3,g_15f5110+0x44,&v,100,&d,1.0f);
    return Unk_SV(0);
}

// $script::camera-shake-in-zoom-camera

// @func 0x00078170
Unk_ScriptValue sub_0078170(int argc,Unk_ScriptValue* argv,const void* self)
{
    U8 on=1;
    I32 duration=0;
    sub_0bca420(0x92950534,g_15f5110+0x175,&on,100,&duration,1);
    return Unk_SV(0);
}

// $script::camera-store-locator

// @func 0x000781c0
Unk_ScriptValue sub_00781c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    sub_028c910(it.sub_0811a10(0,g_1520714));
    return Unk_SV(0);
}

// $script::camera-restore-locator

// @func 0x00078220
Unk_ScriptValue sub_0078220(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    sub_028c960(it.sub_0811a10(0,g_1520714));
    return Unk_SV(0);
}

// $script::camera-force-is-crouched

// @func 0x000782e0
Unk_ScriptValue sub_00782e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(&g_15e1a91,0xe0a2bcab,0,1,30);
    return Unk_SV(0);
}

// $script::camera-enable-relative-rotation

// @func 0x00078340
Unk_ScriptValue sub_0078340(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float value=it.NextFloat(1,g_1520714),zero=0;
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x783c2].
    struct { I32 value; U32 unk; } duration;
    sub_0bcbaa0(&g_158a684,&zero);
    duration.value=30;
    sub_0bca690(0x96b50a91,&g_158a684,&value,100,&duration.value,1);
    return Unk_SV(0);
}


// @func 0x000783f0
bool sub_00783f0(ScriptArgIterator* it,U32 id,U32 type,float seconds,I32 priority,
                  float speed,float distance,U32 index,bool dissolve,I32 screen,bool noFocus)
{
    auto spawn=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),id);
    U32 owner;
    switch (type) {
    case 0x9cbea779: case 0xd5714303: case 0xa2ee499d: case 0x41a4733e: {
        auto script=sub_07624b0(sub_0761c10(),-1);
        if (!script) {
            it->sub_08118f0("camera-enable: animated camera started without state-script!\n");
            return false;
        }
        owner=id=sub_0763650(script);
        break;
    }
    case 0x9b26584e: case 0xa5cb0b0b: case 0xb45dc01c: case 0xab040cdb: case 0xec5e3b7f:
        spawn=nullptr;
        owner=at<U32>(GetContextProcess(),0xa8);
        break;
    default:
        if (!spawn) {
            it->sub_08118f0("camera-enable: unknown spawner/script '%s'.\n","");
            return false;
        }
        owner=at<U32>(GetContextProcess(),0xa8);
    }

    struct Extra : Unk_CameraStartInfo { U32 target=0,mode=0; float speed=1,distance; } extra;
    Unk_CameraStartInfo normal,other;
    Unk_CameraFixedStartInfo fixed;
    Unk_CameraAnimatedStartInfo animated;
    Unk_CameraFollowStartInfo follow;
    const Unk_CameraConfig* config;
    switch (type) {
    case 0x857fd497: config=(Unk_CameraConfig*)g_158ad80; break;
    case 0x86364ee3: config=&g_158a780; break;
    case 0xe3b546df: config=&g_163a3c0; break;
    case 0x3224c57a: config=&g_163a2a0; break;
    case 0xbe348d4d: config=&g_162d1a0; break;
    case 0xec5e3b7f: config=&g_1637a40; break;
    case 0xab040cdb: config=&g_1637a40; extra.mode=1; break;
    case 0x9b26584e: config=&g_1637a40; extra.mode=2; break;
    case 0xb45dc01c: config=&g_1637a40; extra.mode=3; break;
    case 0x9cbea779: config=&g_162d360; break;
    case 0xa2ee499d: config=&g_162d360; animated.field_5d=true; break;
    case 0x41a4733e: case 0xd5714303:
        config=&g_162d360;
        animated.field_5c=true;
        animated.field_65=type==0x41a4733e;
        animated.field_60=speed;
        break;
    default:
        it->sub_08118f0("camera-enable: unknown camera type '%s'.\n","");
        return false;
    }
    Unk_CameraStartInfo* start=&normal;
    if (config==g_1512b08) {
        extra.target=id;
        extra.speed=speed;
        extra.distance=distance;
        start=&extra;
    } else if (config==g_1512b00) {
        animated.field_54=index;
        animated.field_58=owner;
        start=&animated;
    } else if (config!=g_1512b10) {
        if (config==g_1512b18) start=&other;
        else if (config==g_1512b28) start=&fixed;
        else if (config==g_1512b40) start=&follow;
    }
    start->m_spawnerId=spawn?at<U32>(spawn,0x28):0;
    if (priority>0xfffffff) {
        it->sub_08118f0("camera-enable: Priority is too high (max = %u)\n",0xfffffff);
        priority=0xfffffff;
    }
    start->m_kind=priority<0?0x57ffffff:0x30000000+priority;
    start->field_19=noFocus;
    Unk_CameraBlend blend;
    blend.m_time.m_value=I32(seconds*300);
    blend.m_curve=dissolve?1:2;
    if (!sub_074e7d0(sub_0748060(screen),config,id,&blend,start)) {
        it->sub_08118f0("camera-enable: Request failed inside CameraManager - please ask an engineer to debug this.\n");
        return false;
    }
    return true;
}

// $script::camera-enable-cross-dissolve

// @func 0x00078b60
Unk_ScriptValue sub_0078b60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811d50(it.NextStringId(g_1520710,g_1520714));
    U32 type=it.NextStringId(g_1520710,g_1520714);
    float seconds=it.NextFloat(.5f,g_1520714);
    I32 priority=it.sub_08119f0(1000,g_1520714);
    float speed=it.NextFloat(1,g_1520714);
    float distance=it.NextFloat(10,g_1520714);
    I32 screen=it.sub_08119f0(0,g_1520714);
    int index=it.sub_08119f0(1,g_1520714);
    return Unk_SV(sub_00783f0(&it,id,type,seconds,priority,speed,distance,index>0?index-1:0,true,screen,false));
}

// $script::camera-enable

// @func 0x00078cb0
Unk_ScriptValue sub_0078cb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811d50(it.NextStringId(g_1520710,g_1520714));
    U32 type=it.NextStringId(g_1520710,g_1520714);
    float seconds=it.NextFloat(.5f,g_1520714);
    I32 priority=it.sub_08119f0(1000,g_1520714);
    float speed=it.NextFloat(1,g_1520714);
    float distance=it.NextFloat(10,g_1520714);
    I32 screen=it.sub_08119f0(0,g_1520714);
    int index=it.sub_08119f0(1,g_1520714);
    return Unk_SV(sub_00783f0(&it,id,type,seconds,priority,speed,distance,index>0?index-1:0,false,screen,false));
}

// $script::camera-enable-no-focus

// @func 0x00078e00
Unk_ScriptValue sub_0078e00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811d50(it.NextStringId(g_1520710,g_1520714));
    U32 type=it.NextStringId(g_1520710,g_1520714);
    float seconds=it.NextFloat(.5f,g_1520714);
    I32 priority=it.sub_08119f0(1000,g_1520714);
    float speed=it.NextFloat(1,g_1520714);
    float distance=it.NextFloat(10,g_1520714);
    I32 screen=it.sub_08119f0(0,g_1520714);
    int index=it.sub_08119f0(1,g_1520714);
    return Unk_SV(sub_00783f0(&it,id,type,seconds,priority,speed,distance,index>0?index-1:0,false,screen,true));
}

// $script::camera-abandon

// @func 0x00078fa0
Unk_ScriptValue sub_0078fa0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.sub_0811e00(g_1520710,g_1520714);
    int screen=it.sub_08119f0(0,g_1520714);
    if (id) sub_028c820(screen,id);
    return Unk_SV(0);
}

// $script::camera-disable

// @func 0x00079020
Unk_ScriptValue sub_0079020(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.sub_0811e00(g_1520710,g_1520714);
    int screen=it.sub_08119f0(0,g_1520714);
    if (id) sub_028c840(screen,id);
    return Unk_SV(0);
}

// $script::camera-fade-out

// @func 0x000790a0
Unk_ScriptValue sub_00790a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.sub_0811e00(g_1520710,g_1520714);
    float time=it.NextFloat(.5f,g_1520714);
    int screen=it.sub_08119f0(0,g_1520714);
    if (id) sub_028c870(screen,id,time);
    return Unk_SV(0);
}

// $script::camera-moved-backwards?

// @func 0x00079140
Unk_ScriptValue sub_0079140(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float threshold=it.NextFloat(1,g_1520714);
    auto p=sub_028c6b0(0);
    float speed=p && at<U32>(p,0x30)==0x58d01cce?at<float>(p,0x1130):0;
    return Unk_SV(speed>threshold);
}

// $script::camera-disable-all

// @func 0x000791d0
Unk_ScriptValue sub_00791d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_074ec90(sub_0748060(0),Unk_CameraBlend());
    return Unk_SV(0);
}

// $script::camera-abandon-all

// @func 0x00079200
Unk_ScriptValue sub_0079200(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_074ec20(sub_0748060(0));
    return Unk_SV(0);
}

// $script::camera-aim-override-point

// The world position is read through an inlined helper: its Locator temporary sits above the
// argument iterator in the frame [V 0x7926c rbp-0x30, iterator rbp-0x60] (0x79220, 0x7db10, 0x80ec0,
// 0x836e0).  INFERRED: file-local stand-in for that helper.
static inline Unk_Vec4 PositionWs89(BoundFrame& f) { return f.GetLocatorWs().m_pos; }

// @func 0x00079220
Unk_ScriptValue sub_0079220(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    Unk_Vec4 pos=PositionWs89(*p);
    sub_028ca10(0,&pos);
    return Unk_SV(1);
}

// $script::camera-aim-override-direction

// @func 0x000792b0
Unk_ScriptValue sub_00792b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    sub_028ca40(0,a,b);
    return Unk_SV(1);
}

// $script::camera-cancel-aim-override

// @func 0x00079330
Unk_ScriptValue sub_0079330(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    sub_028cbe0(it.sub_0811a10(0,g_1520714));
    return Unk_SV(1);
}

// $script::allow-camera-cut-compensate

// @func 0x00079390
Unk_ScriptValue sub_0079390(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    EnableCameraCutCompensate(it.sub_08119f0(0,g_1520714));
    return Unk_SV(0);
}

// $script::camera-animation-enable

// @func 0x000793f0
Unk_ScriptValue sub_00793f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto anim=it.NextStringId(g_1520710,g_1520714);
    float fade=it.NextFloat(.5f,g_1520714);
    float target=it.NextFloat(1,g_1520714);
    float hold=it.NextFloat(.1f,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    Unk_ProcessFrames a,b;
    a.m_value=I32(300*fade);
    b.m_value=I32(300*hold);
    sub_074f8c0(0,id,id,anim,a,b,target,0,1,!flag,true,false);
    return Unk_SV(0);
}

// $script::camera-animation-disable

// @func 0x00079520
Unk_ScriptValue sub_0079520(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    Unk_ProcessFrames a;
    a.m_value=I32(300*it.NextFloat(0,g_1520714));
    sub_074fa70(0,id,a);
    return Unk_SV(0);
}

// $script::force-aiming-camera-ultra-tight

// @func 0x000795b0
Unk_ScriptValue sub_00795b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    U8 on=1;
    sub_0bc9f30(g_15f5110+0xdd,&on,150,GetContextProcess(),1);
    return Unk_SV(0);
}

// $script::force-no-shift-camera-zoom-mode

// @func 0x000795f0
Unk_ScriptValue sub_00795f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    U8 on=1;
    sub_0bc9f30(&g_158a9ac,&on,150,GetContextProcess(),1);
    return Unk_SV(0);
}

// $script::override-move-rotate-targets

// @func 0x00079630
Unk_ScriptValue sub_0079630(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto a=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    auto b=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    timed((U8*)&g_1525030+0x44,0x4d95edb1,0,1,30);
    at<Unk_Vec4>(&g_1525030,0x50)=a->GetLocatorWs().m_pos;
    at<Unk_Vec4>(&g_1525030,0x60)=b->GetLocatorWs().m_pos;
    return Unk_SV(0);
}


// @func 0x000797a0
Unk_ScriptValue sub_00797a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto center=(Unk_Vec4*)it.sub_0811b90(g_1520710,g_1520714);
    float radius=it.NextFloat(0,g_1520714);
    if (!center or !(radius>0)) return Unk_SV(0);
    Unk_Vec4 sphere(_mm_blend_ps(center->m,_mm_set1_ps(radius),8));
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xf8),sub_0079850,&sphere);
    return Unk_SV(0);
}


// @func 0x00079850
bool sub_0079850(Process* p,void* data)
{
    if (data && at<U32>(p,0x30)==0x9df97f47 &&
        (sub_0a7f180(p,0xff44a856) || sub_0a7f180(p,0x1a3fd7c7))) {
        auto pos=frame(sub_07dbfd0(p)).GetLocatorWs().m_pos;
        auto sphere=((Unk_Vec4*)data)->m;
        auto d=_mm_sub_ps(pos.m,sphere);
        auto r=_mm_shuffle_ps(sphere,sphere,255);
        if (_mm_movemask_ps(_mm_cmplt_ps(_mm_dp_ps(d,d,0x7f),_mm_mul_ps(r,r)))==15)
            sub_0a7f5b0(p);
    }
    return true;
}

// $script::translate-y-loop

// @func 0x00079910
Unk_ScriptValue sub_0079910(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=(NdLocatableObject*)it.sub_0812890(g_1520710,g_1520714);
    float rate=it.NextFloat(0,g_1520714);
    float lo=it.NextFloat(0,g_1520714);
    float hi=it.NextFloat(0,g_1520714);
    float span=it.NextFloat(0,g_1520714);
    if (!p) return Unk_SV(0);
    auto loc=frame(p).GetLocatorWs();
    auto& y=at<float>(&loc,4);
    y+=GetProcessDeltaTime()*rate;
    if (y<lo) y+=span;
    if (hi<y) y-=span;
    p->sub_07cdd90(loc);
    return Unk_SV(0);
}

// $script::object-on-object?

// @func 0x00079a60
Unk_ScriptValue sub_0079a60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=(NdLocatableObject*)it.sub_0812890(g_1520710,g_1520714);
    auto other=it.sub_0812670(g_1520710,g_1520714);
    if (!p or !other) return Unk_SV(0);
    auto body=p->sub_07cdf20();
    if (!body && Unk_TypeRecordIsA(p->field_38,&g_156feb0)) body=at<RigidBodyHandle>(p,0xea0).ToBody();
    if (at<U32>(p,0x30)==0xa5a63e9b && (sub_0a7f180(p,0x5ec9a3e7) or sub_0a7f180(p,0x48c615d8))) return Unk_SV(0);
    return Unk_SV(body && sub_0a6c2d0(body)==other);
}

// $script::get-object-health

// @func 0x00079b80
Unk_ScriptValue sub_0079b80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    if (!Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
        it.sub_08118f0("get-object-health: Object '%s' was not of type Character or RailController\n",slot<const char*>(p,0x30));
        return Unk_SV(0);
    }
    auto stats=at<void*>(p,0x3e8);
    return Unk_SV(slot<I32>(stats,0xb0));
}

// $script::get-object-health-pct

// @func 0x00079c40
Unk_ScriptValue sub_0079c40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    if (!Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
        it.sub_08118f0("get-object-health: Object '%s' was not of type Character or RailController\n",slot<const char*>(p,0x30));
        return Unk_SV(0);
    }
    auto stats=at<void*>(p,0x3e8);
    return Unk_SVFloat(slot<float>(stats,0x108));
}

// $script::set-object-health

// @func 0x00079d00
Unk_ScriptValue sub_0079d00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    float fraction=it.NextFloat(0,g_1520714);
    if (!p) return Unk_SV(0);
    if (!Unk_TypeRecordIsA(p->field_38,&g_1645530)) {
        it.sub_08118f0("set-object-health: Object '%s' was not of type Character\n",slot<const char*>(p,0x30));
        return Unk_SV(0);
    }
    int maximum=slot<I32>(at<void*>(p,0x3e8),0xb8);
    slot<void>(at<void*>(p,0x3e8),0x50,I32(maximum*fraction));
    return Unk_SV(0);
}

// $script::grab-rope

// @func 0x00079e90
Unk_ScriptValue sub_0079e90(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    auto rope=(ProcessPhysRope*)it.sub_0812af0(0xe35da4e7,g_1520710,g_1520714);
    if (!p or !rope) return Unk_SV(0);
    Unk_BoxedValue out,args[4]{};
    sub_0becb20((BoxedValue*)args,{rope->m_pHandle,rope->field_8c});
    sub_0a71ca0(&out,nullptr,0,0x37ddf093,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    return Unk_SV(1);
}

// $script::drop-rope

// @func 0x00079fd0
Unk_ScriptValue sub_0079fd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    message(p,0x7107d57e);
    return Unk_SV(1);
}

// $script::detach-rope

// @func 0x0007a0c0
Unk_ScriptValue sub_007a0c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto rope=(ProcessPhysRope*)it.sub_0812af0(0xe35da4e7,g_1520710,g_1520714);
    if (!rope) return Unk_SV(0);
    at<U8>(rope,0x5a0)=0;
    return Unk_SV(1);
}

// $script::rope-disable-character-collision

// @func 0x0007a130
Unk_ScriptValue sub_007a130(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto rope=(ProcessPhysRope*)it.sub_0812af0(0xe35da4e7,g_1520710,g_1520714);
    float duration=it.NextFloat(-1,g_1520714);
    if (!rope) return Unk_SV(0);
    SetTempLayerMask(duration,rope,~U64(0xe0));
    return Unk_SV(1);
}

// $script::rope-enable-character-collision

// @func 0x0007a1d0
Unk_ScriptValue sub_007a1d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto rope=(ProcessPhysRope*)it.sub_0812af0(0xe35da4e7,g_1520710,g_1520714);
    if (!rope) return Unk_SV(0);
    sub_07cb4d0(rope);
    return Unk_SV(1);
}

// $script::give-sullivan-flashlight

// @func 0x0007a250
Unk_ScriptValue sub_007a250(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto p=sub_0a7a3d0(&g_1769bb0,0x6ce7e451);
    if (!p) return Unk_SV(0);
    message(p,0x1491b079);
    message(p,0x7a149b4c);
    return Unk_SV(0);
}

// $script::kill-sullivan-flashlight

// @func 0x0007a5d0
Unk_ScriptValue sub_007a5d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto& h=at<Unk_ProcessHandle>(g_15f5110,0x28);
    if (auto p=Unk_ProcessFromHandle(h)) {
        alignas(16) U8 info[0x228];
        sub_0703250(info,g_156cc84,frame(p).GetLocatorWs().m_pos,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
        sub_0a7f5c0(h.m_pRec,h.m_id);
    }
    auto& light=at<Unk_ProcessHandle>(g_15f3600,0xb0);
    if (Unk_ProcessFromHandleNoMark(light.m_pRec,light.m_id)) sub_0a7f5c0(light.m_pRec,light.m_id);
    return Unk_SV(0);
}

// $script::sullivan-flashlight-to-hand

// @func 0x0007a710
Unk_ScriptValue sub_007a710(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto h=at<Unk_ProcessHandle>(g_15f5110,0x28);
    auto p=(NdAttachableObject*)Unk_ProcessFromHandle(h);
    if (!p) return Unk_SV(0);
    p->sub_07d5010(0xc6c787fb);
    at<Locator>(p,0x3f0)=Locator(_mm_setr_ps(-.058f,.05f,-.07f,.05f),
                                 _mm_setr_ps(.761123f,.631393f,-.106956f,-.102883f));
    return Unk_SV(0);
}

// $script::sullivan-flashlight-to-waist

// @func 0x0007a7d0
Unk_ScriptValue sub_007a7d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    auto h=at<Unk_ProcessHandle>(g_15f5110,0x28);
    auto p=(NdAttachableObject*)Unk_ProcessFromHandle(h);
    if (!p) return Unk_SV(0);
    p->sub_07d5010(0x1ec37151);
    at<Locator>(p,0x3f0)=Locator(_mm_setr_ps(.122f,-.15f,.14f,-.15f),
                                 _mm_setr_ps(.0547262f,.705076f,-.703862f,-.0666769f));
    return Unk_SV(0);
}

// $script::get-aim-at-point

// @func 0x0007af60
Unk_ScriptValue sub_007af60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto loc=slot<Locator>(p,0x258,0x3664cf97u);
    Unk_AllocContext alloc{11};
    auto result=new(&alloc,16) BoundFrame(loc,Unk_Binding());
    return Unk_SVPtr(result);
}

// $script::fire-bullet-without-shooter

// @func 0x0007b020
Unk_ScriptValue sub_007b020(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto from=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    auto to=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    U32 amount=it.sub_0811a10(0,g_1520714);
    U32 id=it.sub_0811a90(0,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    auto def=(void*)sub_06be9d0(id);
    auto end=to->GetLocatorWs().m_pos;
    Unk_Vec4 delta(_mm_sub_ps(end.m,from->GetLocatorWs().m_pos.m));
    auto start=from->GetLocatorWs().m_pos;
    Unk_BulletSpawn data(nullptr,&start,&delta,at<U32>(at<void*>(def,0x78),0x120));
    data.m_muzzle=from->GetLocatorWs().m_pos;
    data.m_damageA=data.m_damageB=amount;
    data.m_48=0;
    data.m_length=10000;
    data.m_weaponId=id;
    data.m_flags=(data.m_flags&0x8420)+0x3a41+(flag?0x4000:0);
    Unk_SpawnInfo_14ed1f0 info(0xe1a7c9ab);
    at<void*>(&info,0x28)=&data;
    sub_0a80bb0(&info,nullptr);
    U32 sound=at<U32>(at<void*>(def,0x78),0xc0);
    alignas(16) U8 effect[0x228];
    sub_0703250(effect,sound,from->GetLocatorWs().m_pos,0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)effect,nullptr);
    sub_08cffe0(g_16970f0,from,at<U32>(at<void*>(def,0x78),0x7c),nullptr,0,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp",1310);
    return Unk_SV(0);
}

// $script::disable-weapon-anim-override-for-one-frame

// @func 0x0007b2b0
Unk_ScriptValue sub_007b2b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=sub_06be870(it.sub_0812670(g_1520710,g_1520714));
    if (p) at<U8>(p,0x734)=1;
    else it.sub_08118f0("disable-weapon-anim-override-for-one-frame: bad process passed in! Must be a weapon!");
    return Unk_SV(0);
}

// $script::fire-weapon

// @func 0x0007b330
Unk_ScriptValue sub_007b330(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto shooter=it.sub_0812a20(&g_1645530,g_1520710,g_1520714);
    int amount=it.sub_08119f0(0,g_1520714);
    int mode=it.sub_08119f0(0,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    if (shooter) sub_007b400(&it,shooter,nullptr,nullptr,0,amount,mode,flag);
    return Unk_SV(0);
}


// @func 0x0007b400
void sub_007b400(ScriptArgIterator* it,Process* actor,const Unk_Vec4* point,
                  Process* target,U32 id,I32 amount,I32 mode,bool flag)
{
    auto player=sub_07be670(actor);
    auto npc=sub_00ed3e0(actor);
    if (!player && !npc) return;
    auto item=player?slot<Process*>(player,0x718):sub_00f85d0(npc);
    if (!item) {
        auto name=it->sub_0811900();
        it->sub_08118f0("%s: %s has no weapon\n",name,slot<const char*>(actor,0x30));
        return;
    }
    alignas(16) U8 args[0xa0];
    __builtin_memset(args,0,32);
    at<Unk_ProcessHandleRec*>(args,0x20)=actor?actor->m_pHandle:nullptr;
    at<U32>(args,0x28)=actor?actor->field_8c:0;
    at<Unk_ProcessHandleRec*>(args,0x30)=target?target->m_pHandle:nullptr;
    at<U32>(args,0x38)=target?target->field_8c:0;
    at<I32>(args,0x40)=at<I32>(args,0x44)=amount;
    _mm_storeu_ps((float*)(args+0x48),_mm_setr_ps(0,1,0,1));
    at<Unk_Vec4>(args,0x60).m=_mm_setzero_ps();
    at<Unk_Vec4>(args,0x70).m=_mm_setr_ps(0,0,0,1);
    at<U32>(args,0x80)=0;
    args[0x90]=0;
    auto& bits=at<U16>(args,0x58);
    bits=amount?0x420:0x8420;
    if (point) {
        bits|=2;
        at<Unk_Vec4>(args,0)=*point;
    }
    if (flag) bits|=0x4000;
    if (mode==1 || mode==2) {
        if (id==0xcde4b742) bits|=0x100;
        bits|=mode==1?0x40:0x2040;
    } else if (mode==3) {
        bits|=0x80;
        if (target) {
            auto& pos=at<Unk_Vec4>(args,0);
            pos.m=_mm_add_ps(pos.m,_mm_setr_ps(.25f,.5f,.25f,.5f));
        }
    }
    if (sub_0bebb00((Unk_TypeRecord*)actor->field_38,0xa5a63e9b)) {
        slot<void>(at<void*>(actor,0x1098),0x88);
        bits|=8;
    }
    slot<void>(item,0x6d0,0,args);
    if (player) {
        at<U32>(player,0x5b0)=at<U32>(at<void*>(player,0xb0),0x10);
        ++at<U32>(player,0x5ac);
    }
}

// $script::fire-weapon-at-target

// @func 0x0007b6b0
Unk_ScriptValue sub_007b6b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto shooter=it.sub_0812a20(&g_1645530,g_1520710,g_1520714);
    auto target=it.sub_0812890(g_1647b94,g_1647b98);
    auto spawn=it.sub_0812490(g_1647b94,g_1647b98);
    auto id=it.NextStringId(g_1520710,g_1520714);
    int amount=it.sub_08119f0(0,g_1520714);
    int mode=it.sub_08119f0(0,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    if (!shooter) return Unk_SV(0);
    if (!target && !spawn) {
        it.sub_08118f0("fire-weapon-at-target: Cannot shoot %s, it does not exist\n","");
        return Unk_SV(0);
    }
    auto loc=target?slot<Locator>(target,0x258,0x3664cf97u):sub_0795d20(spawn);
    sub_007b400(&it,shooter,&loc.m_pos,target,id,amount,mode,flag);
    return Unk_SV(0);
}

// $script::emit-bullet-from-spawner

// @func 0x0007b860
Unk_ScriptValue sub_007b860(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto spawn=it.sub_0812490(g_1520710,g_1520714);
    auto target=it.sub_0812890(g_1520710,g_1520714);
    int amount=it.sub_08119f0(0,g_1520714);
    bool flag=it.sub_08119d0(false,g_1520714);
    if (!spawn) return Unk_SV(0);
    auto loc=sub_0795d20(spawn);
    float* q=(float*)&loc.m_rot;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    Unk_Vec4 dir(_mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x)));
    if (target) {
        auto end=slot<Locator>(target,0x258,0x3664cf97u).m_pos;
        auto d=_mm_sub_ps(end.m,loc.m_pos.m);
        float len=_mm_cvtss_f32(_mm_dp_ps(d,d,0x71));
        if (len>1e-30f) {
            float inv=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(len)));
            inv+=.5f*inv*(1-inv*inv*len);
            dir.m=_mm_mul_ps(d,_mm_set1_ps(inv));
        }
    }
    Unk_BulletSpawn data(nullptr,&loc.m_pos,&dir,0x9e2e0076);
    data.m_muzzle=loc.m_pos;
    data.m_damageA=data.m_damageB=amount;
    data.m_length=10000;
    data.m_flags=(data.m_flags&0xef18)+0x41+(flag?32:0);
    Unk_SpawnInfo_14ed1f0 info(0xe1a7c9ab,g_1769bb0.field_c0);
    at<void*>(&info,0x28)=&data;
    sub_0a80bb0(&info,nullptr);
    return Unk_SV(0);
}

// $script::simple-npc-fire-weapon

// @func 0x0007bb10
Unk_ScriptValue sub_007bb10(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812a20(&g_1575760,g_1520710,g_1520714);
    auto f=(BoundFrame*)it.sub_0811b90(g_1647b94,g_1520714);
    U32 id=it.sub_0811a90(0,g_1520714);
    int a=it.sub_08119f0(0,g_1520714);
    int b=it.sub_08119f0(0,g_1520714);
    if (!p) return Unk_SV(0);
    if (f) {
        Unk_Vec4 pos=PositionWs89(*f);
        sub_007b400(&it,p,&pos,nullptr,0,a,b,true);
    } else if (id) {
        auto target=sub_07eaa10(id);
        if (!target) {
            it.sub_08118f0("%s: Cannot shoot %s, it does not exist\n",it.sub_0811900(),"");
            return Unk_SV(0);
        }
        slot<Locator>(target,0x258,0x3664cf97u);
        sub_007b400(&it,p,nullptr,target,id,a,b,true);
    } else sub_007b400(&it,p,nullptr,nullptr,0,a,b,true);
    return Unk_SV(0);
}

// $script::set-object-faction

// @func 0x0007bcb0
Unk_ScriptValue sub_007bcb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    auto value=it.sub_0811a10(0,g_1520714);
    U8 faction=sub_0062b70(value);
    if (g_1645f10.sub_07ce750(faction)) p->vf_3b8(faction);
    else it.sub_08118f0("set-object-faction: Invalid faction type %d specified\n",value);
    return Unk_SV(0);
}

// $script::get-object-faction

// @func 0x0007bd70
Unk_ScriptValue sub_007bd70(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    return Unk_SV(p?sub_0062b90(at<U8>(p,0x178)):-1);
}


// @func 0x0007bdf0
Unk_ScriptValue sub_007bdf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,5);
    auto object=it.sub_0812560(g_1520710,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    if (auto v=sub_079ea80(at<Unk_EntityDbTable*>(object,0x68),0x3630891e))
        id=sub_079eba0(v,&id);
    Unk_7bdf0 group;
    initGroup(&group,id);
    if (!validGroup(&group)) return Unk_SV(0xf114b39d);
    float offset=it.NextFloat(0,g_1520714);
    auto eye=sub_074a020(0).m_pos;
    auto path=(Unk_CatmullRom*)it.sub_0812d60(0,g_1647b94,g_1520714);
    float length=path?sub_0785ea0(path):0;
    bool offscreen=it.sub_08119d0(false,g_1520714);
    ScopedTempAllocator temp("",0,"");
    U32 count=countGroup(&group);
    U32* order=new U32[count];
    for (U32 i=0;i<count;++i) order[i]=i;
    float distances[8];
    int n=0;
    if (path && Unk_NetIsNetGame()) {
        for (int i=0;i<8;++i) {
            auto t=sub_03ec900(g_15d5d40,i);
            if (t && !sub_0384e30(t) && slot<bool>(t,0x20,0) && !at<U32>(t,0x214))
                distances[n++]=sub_0788d20(path,(U8*)t+0x20,nullptr);
        }
    } else distances[n++]=path?sub_0788d20(path,&eye,nullptr):0;
    int best=-1,score=0;
    for (U32 i=0;i<count;++i) {
        auto spawn=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),U32(groupItem(&group,order[i])));
        if (!spawn) continue;
        auto pos=sub_0796a00(spawn).m_pos;
        if (offscreen) {
            auto cam=(Unk_RenderCamera*)sub_0aa82a0(0);
            Unk_Vec4 elevated(_mm_add_ps(pos.m,_mm_setr_ps(0,1.5f,0,1.5f)));
            float x,y;
            if (sub_0aad640(cam,&x,&y,(Unk_Vec4f*)&elevated) &&
                !(x<0 || x>at<U32>(&g_179f820,8) || y<0 || y>at<U32>(&g_179f820,12))) continue;
        }
        {
            Unk_NpcManagerAccess access;
            I32 size=access.m_pMgr->m_numNpc;
            bool blocked=false;
            for (int j=0;j<size;++j) {
                auto p=sub_00c9250(access.m_pMgr,j);
                if (p && !slot<bool>(p,0x6c0) && distance89(frame(p).GetLocatorWs().m_pos,pos)<=2.5f) {
                    blocked=true;
                    break;
                }
            }
            if (blocked || (Unk_NetIsNetGame() && sub_03fd980(g_15d5d40,(float*)&pos,2.5f))) continue;
        }
        if (!path) {
            if (distance89(eye,pos)>offset) { best=order[i]; break; }
            continue;
        }
        float nearest=__FLT_MAX__;
        for (int j=0;j<n;++j) {
            float arc=sub_0788d20(path,&pos,nullptr);
            float want=distances[j]+offset;
            if (!(want>0)) want=0;
            if (!(want<length)) want=length;
            float diff=__builtin_fabsf(arc-want);
            if (diff>0 && diff<nearest) nearest=diff;
        }
        int rank=nearest==__FLT_MAX__?0:int(nearest/10.f);
        if (best==-1 || rank<score) { best=order[i]; score=rank; }
    }
    return Unk_SV(best<0?0:U32(groupItem(&group,best)));
}


// @func 0x0007c640
Unk_ScriptValue sub_007c640(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto spawn=it.sub_0812490(g_1520710,g_1520714);
    int index=it.sub_08119f0(0,g_1520714);
    if (!spawn) return Unk_SV(0);
    auto db=at<Unk_EntityDbTable*>(spawn,0x68);
    U32 key=0x618b73b8;
    if (Unk_NetIsNetGame()) {
        int mode=sub_03f8dc0(g_15d5d40);
        if ((mode==4 || mode==5) && sub_079ea80(db,0x931a2c11)) key=0x931a2c11;
        else if (mode==1 && sub_079ea80(db,0x24e14477)) key=0x24e14477;
        else if ((mode==3 || mode==4 || mode==5) && sub_079ea80(db,0xd25696b0)) key=0xd25696b0;
    }
    EntitySpawner* choices[64];
    int count=0;
    for (auto r=sub_079eae0(db,key);r!=sub_079eb30(db) && r->m_key==key;++r) {
        U32 fallback=0xf114b39d;
        auto mgr=at<Unk_LevelMgr*>(&g_1524a70,0x48);
        if (auto p=sub_07a0730(mgr,sub_079eba0(r->m_pValue,&fallback))) choices[count++]=p;
    }
    return Unk_SVPtr(count?choices[index%count]:nullptr);
}

// $script::get-entity-region-process-id

// @func 0x0007c800
Unk_ScriptValue sub_007c800(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto spawn=it.sub_0812490(g_1520710,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    if (!spawn or !id) return Unk_SV(0);
    auto level=at<Level*>(spawn,0x58);
    auto entry=level?sub_0799d90(level,id,U64(spawn)):nullptr;
    auto region=entry?at<Unk_RegionControl*>(entry,0x10):nullptr;
    auto p=region?sub_0805250(region):nullptr;
    return Unk_SV(p?at<U32>(p,0xa8):0);
}

// $script::make-active-character-more-wet

// @func 0x0007c8c0
Unk_ScriptValue sub_007c8c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float amount=it.NextFloat(0,g_1520714);
    if (Unk_TypeRecordIsA(GetContextProcess()->field_38,&g_1645530)) sub_0a35cc0(g_172e520,at<I32>(GetContextProcess(),0x3e0),amount);
    return Unk_SV(argc>0);
}

// $script::kill-all-projectiles

// @func 0x0007c970
Unk_ScriptValue sub_007c970(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0a7a870(&g_1769bb0,0xaf4e64ba);
    return Unk_SV(0);
}

// $script::set-scope-sway-multiplier

// @func 0x0007c990
Unk_ScriptValue sub_007c990(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float scale=it.NextFloat(1,g_1520714),initial=1;
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x7ca12].
    struct { I32 value; U32 unk; } duration;
    sub_0bcbaa0(&g_151a42c,&initial);
    duration.value=30;
    sub_0bca690(0xd8ad7497,&g_151a42c,&scale,100,&duration.value,1);
    return Unk_SV(0);
}


// @func 0x0007ca40
void* sub_007ca40(void*,void* mem)
{
    if (!mem) mem=operator new(0x160);
    return new(mem) Process3dText;
}


// @func 0x0007ca90
void sub_007ca90() { for (int i=0;i<8;++i) g_156d498.ids[i]=-1; }


// @func 0x0007cad0
void sub_007cad0() { sub_007cae0(&g_156d498); }


// @func 0x0007cae0
void sub_007cae0(Unk_7ca90* p)
{
    for (int i=0;i<8;++i)
        if (p->ids[i]!=-1)
            if (auto text=sub_0084df0(&p->handles[i])) sub_0084e70(text);
}

// $script::spawn-3d-text

// @func 0x0007cbf0
Unk_ScriptValue sub_007cbf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto frame=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float scale=it.NextFloat(1,g_1520714);
    auto color=(float*)it.sub_0811b90(g_1647b94,g_1520714);
    I32 slotId=sub_007ccd0(&g_156d498,id,frame,scale,color);
    if (slotId==-1) it.sub_08118f0("spawn-3d-text: Too many 3dText objects, ran out of slots\n");
    return Unk_SV(slotId);
}


// @func 0x0007ccd0
I32 sub_007ccd0(Unk_7ca90* p,U32 id,BoundFrame* frame,float scale,const float* color)
{
    int i=0;
    while (i<8 && p->ids[i]!=-1) ++i;
    if (i==8) return -1;
    p->ids[i]=g_1519abc++;
    auto loc=frame->GetLocatorWs();
    Unk_7ccd0 info;
    at<Process*>(&info,0x10)=g_1769bb0.field_c0;
    info.field_20=&loc;
    info.text=id;
    info.scale=scale;
    for (int j=0;j<4;++j) info.color[j]=color?color[j]:1.f;
    auto obj=sub_0a80bb0(&info,nullptr);
    p->handles[i].m_pRec=obj?obj->m_pHandle:nullptr;
    p->handles[i].m_id=obj?obj->field_8c:0;
    return p->ids[i];
}

// $script::kill-3d-text

// @func 0x0007cf80
Unk_ScriptValue sub_007cf80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    sub_007cfe0(&g_156d498,it.sub_08119f0(0,g_1520714));
    return Unk_SV(0);
}


// @func 0x0007cfe0
void sub_007cfe0(Unk_7ca90* p,I32 id)
{
    for (int i=0;i<8;++i)
        if (p->ids[i]==id) {
            sub_0a7f5c0(p->handles[i].m_pRec,p->handles[i].m_id);
            p->ids[i]=-1;
        }
}

// $script::set-harvesting-enabled

// @func 0x0007d120
Unk_ScriptValue sub_007d120(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (argc>0) g_1575558[9]=it.sub_0811a10(0,g_1520714)!=0;
    return Unk_SV(0);
}

// $script::harvesting-enabled?

// @func 0x0007d180
Unk_ScriptValue sub_007d180(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(g_1575558[9]);
}

// $script::reset-harvesting-priority

// @func 0x0007d190
Unk_ScriptValue sub_007d190(int argc,Unk_ScriptValue* argv,const void* self)
{
    g_1575558[8]=10;
    return Unk_SV(0);
}

// $script::set-harvesting-priority

// @func 0x0007d1a0
Unk_ScriptValue sub_007d1a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (argc>0) setBodyPriority(g_1575558,U8(it.sub_0811a10(0,g_1520714)));
    return Unk_SV(0);
}

// $script::get-harvesting-priority

// @func 0x0007d210
Unk_ScriptValue sub_007d210(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(g_1575558[8]);
}

// $script::clear-harvested-bodies

// @func 0x0007d220
Unk_ScriptValue sub_007d220(int argc,Unk_ScriptValue* argv,const void* self)
{
    clearBodies(g_1575558);
    return Unk_SV(0);
}

// $script::start-subtitle-sequence

// @func 0x0007d240
Unk_ScriptValue sub_007d240(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto movie=g_1520720;
    return Unk_SV(startMovie(movie,it.NextStringId(g_1520710,g_1520714)));
}

// $script::stop-subtitle-sequence

// @func 0x0007d2c0
Unk_ScriptValue sub_007d2c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    stopMovie(g_1520720);
    return Unk_SV(0);
}

// $script::display-subtitle-text

// @func 0x0007d2e0
Unk_ScriptValue sub_007d2e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float duration=it.NextFloat(0,g_1520714);
    bool a=it.sub_08119d0(false,g_1520714);
    bool b=it.sub_08119d0(false,g_1520714);
    bool check=it.sub_08119d0(false,g_1520714);
    if (!check or at<U32>(&g_1a89630,8+64*at<U32>(&g_1a89630,0x6b4))) sub_0af1550(&g_181dc20,id,duration,a,b);
    return Unk_SV(0);
}

// $script::clear-subtitle-text

// @func 0x0007d3c0
Unk_ScriptValue sub_007d3c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0af1c30(&g_181dc20,false);
    return Unk_SV(0);
}

// $script::slow-mo-effect

// @func 0x0007d3e0
Unk_ScriptValue sub_007d3e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,5);
    auto clock=g_156a480;
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    float c=it.NextFloat(0,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto second=it.NextStringId(g_1520710,g_1520714);
    auto p=GetContextProcess();
    sub_00556f0(clock,a,b,c,id,second,{p?p->m_pHandle:nullptr,p?p->field_8c:0});
    return Unk_SV(0);
}

// $script::stop-sound

// @func 0x0007d4e0
Unk_ScriptValue sub_007d4e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    I32 pid=it.sub_08119f0(0,g_1520714);
    if (pid) sub_0a7f5b0(LookupProcessByPid(at<Process*>(&g_1769bb0,0x118),pid));
    else it.sub_08118f0("stop-sound: Invalid sound-id\n");
    return Unk_SV(0);
}

// $script::play-sound

// @func 0x0007d570
Unk_ScriptValue sub_007d570(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float level=it.NextFloat(1,g_1520714);
    float pan=it.NextFloat(0,g_1520714);
    return Unk_SV(id?sub_007d620(id,nullptr,0,0,nullptr,level,pan):0);
}


// @func 0x0007d620
U32 sub_007d620(U32 id,Process* parent,U32 joint,U32 mode,const Unk_Vec4* pos,float level,float pan)
{
    alignas(16) U8 info[0x228];
    if (parent) sub_0702e10((Unk_SfxSpawnInfo*)info,id,{parent->m_pHandle,parent->field_8c},0,joint,mode);
    else if (pos) sub_0703250(info,id,*pos,0);
    else sub_07033f0(info,id,0);
    Process* p=sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    if (!p) return 0;
    soundValue89(p,0x019fe6d8,level);
    soundValue89(p,0x98d1427e,pan);
    return p->field_8c;
}

// $script::play-sound-attached

// @func 0x0007d840
Unk_ScriptValue sub_007d840(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto joint=it.NextStringId(g_1520710,g_1520714);
    float level=it.NextFloat(1,g_1520714);
    float pan=it.NextFloat(0,g_1520714);
    return Unk_SV(id && p?sub_007d620(id,p,joint,2,nullptr,level,pan):0);
}

// $script::play-sound-at-joint

// @func 0x0007d930
Unk_ScriptValue sub_007d930(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto joint=it.NextStringId(g_1520710,g_1520714);
    float level=it.NextFloat(1,g_1520714);
    float pan=it.NextFloat(0,g_1520714);
    return Unk_SV(id && p?sub_007d620(id,p,joint,3,nullptr,level,pan):0);
}

// $script::play-sound-at-position

// @func 0x0007da20
Unk_ScriptValue sub_007da20(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto v=(float*)it.sub_0811b90(g_1520710,g_1520714);
    float level=it.NextFloat(1,g_1520714);
    float pan=it.NextFloat(0,g_1520714);
    if (!id or !v) return Unk_SV(0);
    Unk_Vec4 pos(_mm_setr_ps(v[0],v[1],v[2],v[1]));
    return Unk_SV(sub_007d620(id,nullptr,0,0,&pos,level,pan));
}

// $script::play-sound-at-bound-frame

// @func 0x0007db10
Unk_ScriptValue sub_007db10(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float level=it.NextFloat(1,g_1520714);
    float pan=it.NextFloat(0,g_1520714);
    if (!id or !f) return Unk_SV(0);
    Unk_Vec4 pos=PositionWs89(*f);
    return Unk_SV(sub_007d620(id,nullptr,0,0,&pos,level,pan));
}

// $script::pre-roll-sound

// @func 0x0007dc00
Unk_ScriptValue sub_007dc00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float time=it.NextFloat(5,g_1520714);
    if (!id) return Unk_SV(0);
    alignas(16) U8 info[0x228];
    sub_07033f0(info,id,8);
    auto p=sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
    if (!p) return Unk_SV(0);
    slot<void>(p,0x1a0,time);
    return Unk_SV(p->field_8c);
}

// $script::use-audio-rain-level

// @func 0x0007dce0
Unk_ScriptValue sub_007dce0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (argc<=0) return Unk_SV(0);
    sub_0723990(&g_1622210,it.sub_08119f0(0,g_1520714));
    return Unk_SV(1);
}

// $script::fma-reset-part-modules

// @func 0x0007dd50
Unk_ScriptValue sub_007dd50(int argc,Unk_ScriptValue* argv,const void* self)
{
    RECON_ASSERTF(false,nullptr,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp","DcFmaResetPartModules",2242,"fma-reset-part-modules is no longer supported!");
    return Unk_SV(0);
}

// $script::fma-request-part-module

// @func 0x0007ddc0
Unk_ScriptValue sub_007ddc0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    it.NextStringId(g_1520710,g_1520714);
    RECON_ASSERTF(false,nullptr,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp","DcFmaRequestPartModule",2253,"fma-request-part-module is no longer supported!");
    return Unk_SV(0);
}


// @func 0x0007de70
Unk_ScriptValue sub_007de70(int argc,Unk_ScriptValue* argv,const void* self)
{
    renderLog89("set-render-settings: ");
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto second=it.sub_0811a90(0,g_1520714);
    auto a=sub_0bc4d50(id,0x9ec73b22,nullptr);
    if (second) {
        auto b=sub_0bc4d50(second,0x9ec73b22,nullptr);
        if (g_181a770[0x474]) {
            sub_0c84610(2);
            sub_0c84640("'%s to\n                     '%s ","","");
        }
        if (!a || !b) {
            renderLog89("not found\n");
            return Unk_SV(0);
        }
        float blend=it.NextFloat(0,g_1520714);
        if (g_181a770[0x474]) {
            sub_0c84610(2);
            sub_0c84640("blend %f\n",blend);
        }
        sub_0bd4360(0,a,b,140,GetContextProcess(),blend);
    } else {
        if (g_181a770[0x474]) {
            sub_0c84610(2);
            sub_0c84640("'%s ","");
        }
        if (!a) {
            renderLog89("not found\n");
            return Unk_SV(0);
        }
        renderLog89("applied\n");
        sub_0bd2f10(0,(void*)a,140,GetContextProcess(),1);
    }
    return Unk_SV(1);
}


// @func 0x0007e0a0
Unk_ScriptValue sub_007e0a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    renderLog89("set-render-variant: ");
    ScriptArgIterator it(argc,argv,self,1);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto v=sub_0bc4d50(id,0xfcdeaa5a,nullptr);
    if (!v) v=sub_0bc4d50(id,0x4bd6aa97,nullptr);
    if (g_181a770[0x474]) {
        sub_0c84610(2);
        sub_0c84640("'%s ","");
    }
    if (!v) {
        renderLog89("not found\n");
        return Unk_SV(0);
    }
    if (g_181a770[0x474]) {
        sub_0c84610(2);
        sub_0c84640("applied\nbase: %s ","");
    }
    auto base=LookupPointerOrDefault(*(const U32*)v,nullptr);
    sub_0c84610(2);
    if (base) {
        sub_0c84640("found\n");
        alignas(16) U8 settings[0x1110];
        __builtin_memcpy(settings,base,sizeof(settings));
        auto arg=Unk_SVPtr(settings);
        if (auto fn=at<Unk_ScriptLambda*>((void*)v,8)) EvalEx(fn,1,&arg);
        sub_0bd2f10(0,settings,140,GetContextProcess(),1);
    } else sub_0c84640("not found\n");
    return Unk_SV(1);
}

// $script::set-render-settings-defaults

// @func 0x0007e290
Unk_ScriptValue sub_007e290(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    sub_0bce8e0(0,it.NextStringId(g_1520710,g_1520714));
    return Unk_SV(1);
}

// $script::letterbox-on

// @func 0x0007e3e0
Unk_ScriptValue sub_007e3e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    float duration=it.NextFloat(0,g_1520714);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    U8 on=1;
    sub_0bc9f30((U8*)&g_1a7b940+16,&on,100,p,1);
    sub_0ba1770(&g_1a7b940,duration);
    return Unk_SV(0);
}

// $script::letterbox-off

// @func 0x0007e490
Unk_ScriptValue sub_007e490(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    sub_0bca9e0((U8*)&g_1a7b940+16,p);
    sub_0ba17b0(&g_1a7b940);
    return Unk_SV(0);
}

// $script::fade-to-black

// @func 0x0007e510
Unk_ScriptValue sub_007e510(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    float c=it.NextFloat(0,g_1520714);
    sub_0bc7a70(160,it.sub_08119d0(false,g_1520714),a,b,c);
    return Unk_SV(0);
}

// $script::fade-to-white

// @func 0x0007e5c0
Unk_ScriptValue sub_007e5c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    float c=it.NextFloat(0,g_1520714);
    sub_0bc7e80(160,it.sub_08119d0(false,g_1520714),a,b,c);
    return Unk_SV(0);
}

// $script::fade-to-black-pers

// @func 0x0007e670
Unk_ScriptValue sub_007e670(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    float value=it.NextFloat(1,g_1520714);
    I32 ticks=I32(it.NextFloat(0,g_1520714)*300);
    sub_0bc8410(0,160,&ticks,it.sub_08119d0(true,g_1520714),value);
    return Unk_SV(0);
}

// $script::set-black-fade

// @func 0x0007e720
Unk_ScriptValue sub_007e720(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    float value=it.NextFloat(0,g_1520714);
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x7e786].
    struct { I32 value; U32 unk; } ticks;
    bool flag=it.sub_08119d0(false,g_1520714);
    ticks.value=15;
    sub_0bc8410(0,160,&ticks.value,flag,value);
    return Unk_SV(0);
}

// $script::set-white-fade

// @func 0x0007e7b0
Unk_ScriptValue sub_007e7b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    float value=it.NextFloat(0,g_1520714);
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x7e816].
    struct { I32 value; U32 unk; } ticks;
    bool flag=it.sub_08119d0(false,g_1520714);
    ticks.value=15;
    sub_0bc8880(0,150,&ticks.value,flag,value);
    return Unk_SV(0);
}

// $script::fade-audio

// @func 0x0007e840
Unk_ScriptValue sub_007e840(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    float a=it.NextFloat(0,g_1520714);
    float b=it.NextFloat(0,g_1520714);
    float c=it.NextFloat(0,g_1520714);
    sub_0bc8020(160,a,b,c);
    return Unk_SV(0);
}

// $script::spawn-explosion

// @func 0x0007e970
Unk_ScriptValue sub_007e970(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto v=(float*)it.sub_0811b90(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (!v or !id) return Unk_SV(0);
    Unk_ExplosionParams data;
    data.field_00=id;
    data.field_10=point89(v);
    data.field_e0=3;
    optionalHandle89(it,data.field_e8);
    optionalHandle89(it,data.field_118);
    float value=it.NextFloat(-1,g_1520714);
    data.field_04=it.sub_0811a90(0,g_1520714);
    optionalHandle89(it,data.field_108);
    auto where=point89(v);
    if (auto p=sub_00508d0(&data,&where,false)) soundValue89(p,0x36048cf8,value);
    return Unk_SV(0);
}

// $script::spawn-explosion-npc-only

// @func 0x0007ed60
Unk_ScriptValue sub_007ed60(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto v=(float*)it.sub_0811b90(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (!v or !id) return Unk_SV(0);
    Unk_ExplosionParams data;
    data.field_00=id;
    data.field_10=point89(v);
    data.field_e0=3;
    data.field_128_1=1;
    optionalHandle89(it,data.field_e8);
    optionalHandle89(it,data.field_118);
    auto where=point89(v);
    sub_00508d0(&data,&where,false);
    return Unk_SV(0);
}


// @func 0x0007f040
Unk_ScriptValue sub_007f040(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    if (!f) return Unk_SV(0);
    alignas(16) U8 args[0x1b0];
    args[0]=0;
    auto first=new(args+0x10) BoundFrame(Unk_Vec4(_mm_setzero_ps()),Unk_Binding());
    __builtin_memset(args+0x70,0,0x20);
    at<U32>(args,0x90)=0;
    args[0x98]=0;
    new(args+0xa0) BoundFrame;
    __builtin_memset(args+0x100,0,16);
    new(args+0x110) BoundFrame;
    __builtin_memset(args+0x170,0,19);
    __builtin_memset(args+0x184,0,16);
    at<float>(args,0x194)=1;
    at<I32>(args,0x198)=-1;
    at<U32>(args,0x19c)=0;
    args[0x1a0]=0;
    *first=*f;
    __builtin_memset(args+0x70,0,16);
    at<U32>(args,0x100)=0;
    at<float>(args,0x104)=at<I32>(at<void*>(&g_1524a70,0x18),0x58)/300.f;
    at<U32>(args,0x174)=0x18a76844;
    auto def=(void*)sub_06bf230(0x18a76844);
    RECON_ASSERT(def && at<void*>(def,16) && at<U32>(at<void*>(def,16),12),
                 "pDef && pDef->m_grenadeGameplayDef && pDef->m_grenadeGameplayDef->m_droppedBulletSettings",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp","DcSpawnProximityMine",2619);
    auto settings=at<U32>(at<void*>(def,16),12);
    at<U32>(args,0x170)=settings;
    auto data=(const U8*)LookupPointer(settings);
    RECON_ASSERT(data,"pBulletSet","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp","DcSpawnProximityMine",2622);
    at<float>(args,0x194)=*(const float*)(data+0xa4);
    Unk_SpawnInfo_14ed1f0 info(0xc7730e56);
    auto loc=f->GetLocatorWs();
    at<Process*>(&info,0x10)=g_1769bb0.field_c0;
    info.field_20=&loc;
    at<void*>(&info,0x28)=args;
    auto p=sub_0a80bb0(&info,nullptr);
    if (p) {
        Unk_Vec4 zero(_mm_setzero_ps());
        slot<void>(p,0x6b8,&zero,0,1.f);
        if (Unk_NetIsNetGame()) SendNetEventSpawnProjectileThrowable(p);
    }
    return Unk_SVPtr(p);
}


// @func 0x0007f330
void sub_007f330()
{
    U8 on=1;
    I32 duration=0;
    sub_0bca420(0x70b2732a,g_15f5110+0xb7,&on,100,&duration,1);
}

// $script::disable-proximity-mines

// @func 0x0007f380
Unk_ScriptValue sub_007f380(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    sub_007f330();
    return Unk_SV(0);
}

// $script::add-dynamic-light

// @func 0x0007f3f0
Unk_ScriptValue sub_007f3f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float power=it.NextFloat(0,g_1520714);
    if (!f) return Unk_SV(0);
    float angle=it.NextFloat(0,g_1520714);
    bool shadows=it.sub_08119d0(true,g_1520714);
    Unk_Vec4f color{{1,1,1,1}};
    sub_0a699a0(at<U64>(g_156a480,0x28),id,f,&color,shadows,power,angle);
    return Unk_SV(0);
}

// $script::add-dynamic-light-joint

// @func 0x0007f4f0
Unk_ScriptValue sub_007f4f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto joint=it.NextStringId(g_1520710,g_1520714);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float power=it.NextFloat(0,g_1520714);
    float angle=it.NextFloat(0,g_1520714);
    bool shadows=it.sub_08119d0(true,g_1520714);
    Unk_Vec4f color{{1,1,1,1}};
    bool flag=it.sub_08119d0(false,g_1520714);
    if (!id or !p or !joint or !f) return Unk_SV(0);
    Locator loc;
    int index=it.sub_0812dd0(&loc,p,joint,g_1520710);
    if (index>=0) sub_0a69af0(at<U64>(g_156a480,0x28),id,p,index,f,&color,power,angle,shadows,flag);
    return Unk_SV(0);
}

// $script::update-dynamic-light

// @func 0x0007f6a0
Unk_ScriptValue sub_007f6a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float power=it.NextFloat(0,g_1520714);
    float angle=it.NextFloat(0,g_1520714);
    it.sub_08119d0(true,g_1520714);
    Unk_Vec4f color{{1,1,1,1}};
    if (f) sub_0a69db0(id,f,&color,power,angle);
    return Unk_SV(0);
}

// $script::set-dynamic-light-color

// @func 0x0007f780
Unk_ScriptValue sub_007f780(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto id=it.NextStringId(g_1520710,g_1520714);
    Unk_Vec4f color{{it.NextFloat(0,g_1520714),it.NextFloat(0,g_1520714),it.NextFloat(0,g_1520714),1}};
    return Unk_SV(sub_0a69e80(id,&color,it.NextFloat(1,g_1520714)));
}

// $script::remove-dynamic-light

// @func 0x0007f870
Unk_ScriptValue sub_007f870(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (auto id=it.NextStringId(g_1520710,g_1520714)) sub_0a69300(id);
    return Unk_SV(0);
}

// $script::attach-light-to-object

// @func 0x0007f8e0
Unk_ScriptValue sub_007f8e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto key=it.NextStringId(g_1520710,g_1520714);
    U32 name=it.sub_0811a90(0,g_1520714);
    Locator loc;
    int joint=it.sub_0812dd0(&loc,p,id,g_1520710);
    if (!p or joint<0) return Unk_SV(0);
    Unk_SpawnInfo_14ed1f0 info(0x18ae0208,p);
    at<void*>(&info,0x28)=LookupPointerOrDefault(key,nullptr);
    at<Process*>(&info,0x10)=p;
    auto obj=(NdLocatableObject*)sub_0a80bb0(&info,nullptr);
    if (!obj) return Unk_SV(0);
    if (name) sub_0a802f0(obj,name);
    obj->sub_07cdd90(loc);
    if (auto bind=slot<void*>(p,0x418,id)) slot<void>(obj,0x1a8,bind);
    return Unk_SV(0);
}

// $script::set-light-process-intensity

// @func 0x0007fa50
Unk_ScriptValue sub_007fa50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto light=it.sub_0812720(g_1520710,g_1520714);
    float power=it.NextFloat(0,g_1520714);
    if (light89(light)) at<float>(light,0x414)=power;
    return Unk_SV(0);
}

// $script::get-light-process-intensity

// @func 0x0007faf0
Unk_ScriptValue sub_007faf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto light=it.sub_0812720(g_1520710,g_1520714);
    return Unk_SV(light89(light)?at<U32>(light,0x414):0);
}

// $script::set-light-process-color

// @func 0x0007fb80
Unk_ScriptValue sub_007fb80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto light=it.sub_0812720(g_1520710,g_1520714);
    auto v=(float*)it.sub_0811b90(g_1520710,g_1520714);
    if (v && light89(light)) at<Unk_Vec4>(light,0x420).m=_mm_setr_ps(v[0],v[1],v[2],v[1]);
    return Unk_SV(0);
}

// $script::get-light-process-color

// @func 0x0007fc40
Unk_ScriptValue sub_007fc40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto light=it.sub_0812720(g_1520710,g_1520714);
    if (!light89(light)) return Unk_SV(0);
    auto color=at<Unk_Vec4>(light,0x420);
    Unk_AllocContext alloc{11};
    void* result=sub_0c81190(12,&alloc);
    __builtin_memcpy(result,&color,12);
    return Unk_SVPtr(result);
}

// $script::set-object-probe-tree-weight

// @func 0x0007fd00
Unk_ScriptValue sub_007fd00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    float weight=it.NextFloat(1,g_1520714);
    float time=it.NextFloat(1,g_1520714);
    if (p && id) slot<void>(p,0x580,id,weight,time==0?0.f:1.f/time);
    return Unk_SV(0);
}

// $script::lean-and-set-ladder-tap

// @func 0x0007fde0
Unk_ScriptValue sub_007fde0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    float amount=it.NextFloat(0,g_1520714);
    auto c=ladder89(p);
    if (!c) return Unk_SV(0);
    sub_02d1c10(c,false,amount);
    slot<void>(c,0x678);
    return Unk_SV(0);
}

// $script::set-ladder-wall-detection-probe-length

// @func 0x0007feb0
Unk_ScriptValue sub_007feb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    float amount=it.NextFloat(0,g_1520714);
    if (auto c=ladder89(p)) sub_02d1c10(c,it.sub_08119d0(false,g_1520714),amount);
    return Unk_SV(0);
}

// $script::set-ladder-probe-lean-delay

// @func 0x0007ff80
Unk_ScriptValue sub_007ff80(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    int delay=it.sub_08119f0(5,g_1520714);
    if (auto c=ladder89(p)) at<I32>(c,0xdbc)=delay;
    return Unk_SV(0);
}

// $script::set-ladder-fake-tap-registered

// @func 0x00080040
Unk_ScriptValue sub_0080040(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (auto c=ladder89(p)) message((Process*)c,0xb56a6af6);
    return Unk_SV(0);
}

// $script::set-no-projection-flag

// @func 0x00080180
Unk_ScriptValue sub_0080180(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    it.sub_08119d0(false,g_1520714);
    if (p) sub_0ad0930(sub_07e0050(p),0x8000);
    return Unk_SV(0);
}

// $script::allow-leg-ik-by-others

// @func 0x00080210
Unk_ScriptValue sub_0080210(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    sub_0ad09c0(sub_07e0050(p),0x200);
    sub_0ad0930(sub_07e0050(p),0x40000);
    return Unk_SV(0);
}

// $script::disallow-leg-ik-by-others

// @func 0x000802a0
Unk_ScriptValue sub_00802a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (p) sub_0ad0930(sub_07e0050(p),0x200);
    return Unk_SV(0);
}

// $script::set-ice-cave-stupid-gears-hack

// @func 0x00080320
Unk_ScriptValue sub_0080320(int argc,Unk_ScriptValue* argv,const void* self)
{
    U8 on=1;
    I32 duration=30;
    sub_0bca420(0x9b74789b,g_15f5110+0x4f,&on,100,&duration,1);
    return Unk_SV(0);
}

// $script::hide-hud-but-not-super-soaker

// @func 0x00080780
Unk_ScriptValue sub_0080780(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U8 flag=it.sub_08119d0(true,g_1520714);
    hud89(0x11,1);
    hud89(0x12,flag);
    if (at<U8>(g_156a488,0x2ea1)) return Unk_SV(0);
    hud89(0x601,1);
    hud89(0x602,flag);
    return Unk_SV(0);
}

// $script::hide-hud

// @func 0x000808b0
Unk_ScriptValue sub_00808b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    U8 flag=it.sub_08119d0(true,g_1520714);
    hud89(0x10,1);
    hud89(0x12,flag);
    if (at<U8>(g_156a488,0x2ea1)) return Unk_SV(0);
    hud89(0x600,1);
    hud89(0x602,flag);
    return Unk_SV(0);
}

// $script::hide-hud-show-buttons-fanfare

// @func 0x000809e0
Unk_ScriptValue sub_00809e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    // Q14: the six hud89() calls written out with a value and a duration slot each; the original
    // keeps every pair in its own slot [V 0x80a2a, 0x80a58, 0x80aa0].
    U8 v0=1;
    I32 d0=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x10,&v0,100,&d0,1);
    U8 v1=0;
    I32 d1=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x12,&v1,100,&d1,1);
    U8 v2=0;
    I32 d2=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x13,&v2,100,&d2,1);
    if (at<U8>(g_156a488,0x2ea1)) return Unk_SV(0);
    U8 v3=1;
    I32 d3=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x600,&v3,100,&d3,1);
    U8 v4=0;
    I32 d4=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x602,&v4,100,&d4,1);
    U8 v5=0;
    I32 d5=30;
    sub_0bca420(0x44a7360e,g_15ff120+0x603,&v5,100,&d5,1);
    return Unk_SV(0);
}

// $script::set-ragdoll-flow

// @func 0x00080b30
Unk_ScriptValue sub_0080b30(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float value=it.NextFloat(0,g_1520714),initial=6;
    I32 duration=30;
    sub_0bcbaa0(&g_1520a00,&initial);
    sub_0bca690(0x4d95edb1,&g_1520a00,&value,100,&duration,1);
    return Unk_SV(0);
}

// $script::set-e3-loading-screen

// @func 0x00080bd0
Unk_ScriptValue sub_0080bd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(0);
}

// $script::hud-set-timer

// @func 0x00080be0
Unk_ScriptValue sub_0080be0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x80c37].
    struct { I32 value; U32 unk; } ticks;
    ticks.value=I32(it.NextFloat(0,g_1520714)*300);
    sub_0612880((Unk_GameHud*)g_15ff120,&ticks.value);
    return Unk_SV(0);
}

// $script::hud-set-counter

// @func 0x00080c50
Unk_ScriptValue sub_0080c50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    sub_06128d0((Unk_GameHud*)g_15ff120,id,it.sub_08119f0(0,g_1520714));
    return Unk_SV(0);
}

// $script::hud-hide-weapon

// @func 0x00080cd0
Unk_ScriptValue sub_0080cd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_06107b0((Unk_GameHud*)g_15ff120);
    return Unk_SV(0);
}

// $script::hud-hide-reticle

// @func 0x00080cf0
Unk_ScriptValue sub_0080cf0(int argc,Unk_ScriptValue* argv,const void* self)
{
    timed(&g_158a9af,0xbbb9b6e1,0,1,30);
    return Unk_SV(0);
}

// $script::play-movie

// @func 0x00080d50
Unk_ScriptValue sub_0080d50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    if (slot<bool>(g_1520720,0x38)) return Unk_SV(0);
    auto movie=g_1520720;
    slot<void>(movie,0x10,it.NextStringId(g_1520710,g_1520714),0,0);
    return Unk_SV(0);
}

// $script::start-movie-audio

// @func 0x00080de0
Unk_ScriptValue sub_0080de0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto movie=g_1520720;
    startMovieSound(movie,it.NextStringId(g_1520710,g_1520714),false);
    return Unk_SV(0);
}

// $script::reset-actors

// @func 0x00080e50
Unk_ScriptValue sub_0080e50(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_049c6d0(0);
    sub_06490e0(2);
    return Unk_SV(0);
}

// $script::make-noise

// @func 0x00080ec0
Unk_ScriptValue sub_0080ec0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (!id or !p) return Unk_SV(0);
    Unk_Vec4 pos=PositionWs89(frame(p));
    sub_01d0bb0(id,&pos,p,0,1);
    return Unk_SV(0);
}

// $script::sync-audio-meta-data

// @func 0x00080f80
Unk_ScriptValue sub_0080f80(int argc,Unk_ScriptValue* argv,const void* self)
{
    if (sub_07077d0(&g_1622210)) sub_070a5f0(&g_1622210,0);
    return Unk_SV(0);
}

// $script::cache-sound-bank

// @func 0x00080fb0
Unk_ScriptValue sub_0080fb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto key=(const char*)it.sub_0811b90(g_1520710,g_1520714);
    sub_0705bd0(&g_1622210,key,1,0,it.sub_08119f0(1,g_1520714),0);
    return Unk_SV(0);
}

// $script::cache-sound-stream

// @func 0x00081040
Unk_ScriptValue sub_0081040(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto key=(const char*)it.sub_0811b90(g_1520710,g_1520714);
    sub_0705bd0(&g_1622210,key,2,0,it.sub_08119f0(3,g_1520714),0);
    return Unk_SV(0);
}

// $script::cache-speech-stream-key

// @func 0x000810d0
Unk_ScriptValue sub_00810d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    int id=it.sub_08119f0(0,g_1520714);
    if (sub_0022f90(id)) return Unk_SV(0);
    char key[9];
    snprintf(key,9,"%X",U32(id));
    key[8]=0;
    sub_0705bd0(&g_1622210,key,4,0,it.sub_08119f0(3,g_1520714),0);
    return Unk_SV(0);
}

// $script::cache-music-playlist

// @func 0x00081190
Unk_ScriptValue sub_0081190(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    U32 module=at<U32>(at<void*>(&g_1524a70,0),0x2f8c);
    auto db=(void*)sub_0bc4d50(id,module,nullptr);
    int priority=it.sub_08119f0(1,g_1520714);
    if (!db) return Unk_SV(0);
    for (U32 i=0;i<at<U32>(db,0x50);++i)
        sub_0705bd0(&g_1622210,at<const char*>(at<void*>(db,0x58),i*24),3,0,priority,0);
    return Unk_SV(0);
}

// $script::sync-vox-meta-data

// @func 0x00081270
Unk_ScriptValue sub_0081270(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0022050(0);
    return Unk_SV(0);
}

// $script::sync-vox-igc-meta-data

// @func 0x00081280
Unk_ScriptValue sub_0081280(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0022350();
    return Unk_SV(0);
}

// $script::sync-vox-mp-meta-data

// @func 0x00081290
Unk_ScriptValue sub_0081290(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0022430();
    return Unk_SV(0);
}

// $script::is-on-screen

// @func 0x000812a0
Unk_ScriptValue sub_00812a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto pos=(float*)it.sub_0811b90(g_1520710,g_1520714);
    if (!pos) return Unk_SV(0);
    Unk_Vec4f sphere{{pos[0],pos[1],pos[2],it.NextFloat(0,g_1520714)}};
    return Unk_SV(sub_0aaa8a0((Unk_RenderCamera*)sub_0aa82a0(0),&sphere));
}

// $script::play-music-stinger

// @func 0x00081360
Unk_ScriptValue sub_0081360(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (id) music89(at<void*>(&g_1524a70,0x90),id);
    return Unk_SV(0);
}

// $script::get-current-music-playlist

// @func 0x000813d0
Unk_ScriptValue sub_00813d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(musicStatus89(at<void*>(&g_1524a70,0x90)));
}

// $script::prefetch-music-stinger

// @func 0x000813f0
Unk_ScriptValue sub_00813f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (id) prefetch89(at<void*>(&g_1524a70,0x90),id);
    return Unk_SV(0);
}

// $script::suppress-music

// @func 0x00081460
Unk_ScriptValue sub_0081460(int argc,Unk_ScriptValue* argv,const void* self)
{
    suppress89(at<void*>(&g_1524a70,0x90),1);
    return Unk_SV(0);
}

// $script::set-mixer-override

// @func 0x00081480
Unk_ScriptValue sub_0081480(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (id) sub_0723b60(&g_1622210,id);
    return Unk_SV(0);
}

// $script::set-global-sound-register

// @func 0x000814f0
Unk_ScriptValue sub_00814f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    I32 key=it.sub_08119f0(0,g_1520714);
    sub_070d390(&g_1622210,key,it.sub_08119f0(0,g_1520714));
    return Unk_SV(0);
}

// $script::get-global-sound-register

// @func 0x00081570
Unk_ScriptValue sub_0081570(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    I32 value=0;
    sub_071aeb0(&g_1622210,&value,it.sub_08119f0(0,g_1520714));
    return Unk_SV(value);
}

// $script::get-and-set-global-sound-register

// @func 0x000815f0
Unk_ScriptValue sub_00815f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    I32 value=0;
    I32 key=it.sub_08119f0(0,g_1520714);
    sub_0722420(&g_1622210,&value,key,it.sub_08119f0(0,g_1520714));
    return Unk_SV(value);
}

// $script::inc-global-sound-register

// @func 0x00081680
Unk_ScriptValue sub_0081680(int argc,Unk_ScriptValue* argv,const void* self)
{
    I32 value=0;   // stored before the iterator is built [V 0x8169d]
    ScriptArgIterator it(argc,argv,self,1);
    sub_0722480(&g_1622210,&value,it.sub_08119f0(0,g_1520714));
    return Unk_SV(value);
}

// $script::set-global-sound-variable

// @func 0x00081700
Unk_ScriptValue sub_0081700(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto key=(const char*)it.sub_0811b70("",g_1520714);
    sub_0718dc0(&g_1622210,key,it.NextFloat(0,g_1520714));
    return Unk_SV(0);
}

// $script::get-global-sound-variable

// @func 0x00081780
Unk_ScriptValue sub_0081780(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    it.sub_0811b70("",g_1520714);
    return Unk_SV(0);
}

// $script::unlock-tutorial-message

// @func 0x000817e0
Unk_ScriptValue sub_00817e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    return Unk_SV(UnlockTutorialMessage((Unk_GameHud*)g_15ff120,it.NextStringId(g_1520710,g_1520714)));
}

// $script::show-tutorial-message

// @func 0x00081850
Unk_ScriptValue sub_0081850(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    bool force=it.sub_08119d0(false,g_1520714);
    return Unk_SV(ShowTutorialMessage((Unk_GameHud*)g_15ff120,id,force,it.sub_08119d0(false,g_1520714)));
}

// $script::hide-tutorial-message

// @func 0x000818f0
Unk_ScriptValue sub_00818f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    sub_0610cd0((Unk_GameHud*)g_15ff120);
    return Unk_SV(0);
}

// $script::show-post-death-tutorial-message

// @func 0x00081940
Unk_ScriptValue sub_0081940(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 a=it.sub_08119f0(0,g_1520714);
    U32 b=it.sub_08119f0(1,g_1520714);
    sub_0610d90((Unk_GameHud*)g_15ff120,(void*)U64(a),(void*)U64(b),false);
    return Unk_SV(0);
}

// $script::get-num-frames-in-anim

// @func 0x00081ec0
Unk_ScriptValue sub_0081ec0(int argc,Unk_ScriptValue* argv,const void* self)
{
    if (argc<3) return Unk_SV(0);
    auto e=sub_09d7100(argv[1].m_u64,argv[2].m_u64,argv[0].m_u64,true);
    if (!e) return Unk_SV(0);
    return Unk_SVFloat(sub_09dc0a0(at<Unk_9f99e0_Clip*>(e,0x28),1));
}

// $script::is-gore-allowed?

// @func 0x00081f00
Unk_ScriptValue sub_0081f00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    return Unk_SV(sub_01ad4b0(it.NextStringId(g_1520710,g_1520714)));
}

// $script::is-difficulty-very-easy

// @func 0x00081f70
Unk_ScriptValue sub_0081f70(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_00727f0(&g_15198f8)==0);
}

// $script::e3-fake-pause

// @func 0x00081f90
Unk_ScriptValue sub_0081f90(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0310140(g_158d680,0x4f8b2d08);
    return Unk_SV(0);
}

// $script::is-e3-judges-mode?

// @func 0x00081fb0
Unk_ScriptValue sub_0081fb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0056a20(g_156a488,4));
}

// $script::is-e3-stage-mode?

// @func 0x00081fd0
Unk_ScriptValue sub_0081fd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0056a20(g_156a488,16));
}

// $script::is-fallon-mode?

// @func 0x00081ff0
Unk_ScriptValue sub_0081ff0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0056a20(g_156a488,32));
}

// $script::is-outskirts-demo?

// @func 0x00082010
Unk_ScriptValue sub_0082010(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0056a20(g_156a488,1024));
}

// $script::is-focus-test?

// @func 0x00082030
Unk_ScriptValue sub_0082030(int argc,Unk_ScriptValue* argv,const void* self)
{
    // Both bytes come from one 16-bit load [V 0x82037]: byte 0 set and byte 1 clear.
    U16 flags=*(const U16*)g_15eed78;
    return Unk_SV((U8)flags!=0 && (flags>>8)==0);
}

// $script::is-test-task?

// @func 0x00082050
Unk_ScriptValue sub_0082050(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0056c10(g_156a488));
}

// $script::is-demo-part-2?

// @func 0x00082070
Unk_ScriptValue sub_0082070(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(g_1590220);
}

// $script::is-t2?

// @func 0x00082080
Unk_ScriptValue sub_0082080(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(at<U8>(g_156a488,0x331e));
}

// $script::get-difficulty

// @func 0x000820a0
Unk_ScriptValue sub_00820a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_00727f0(&g_15198f8));
}

// $script::get-dda

// @func 0x000820c0
Unk_ScriptValue sub_00820c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(0);
}

// $script::get-trap-door-index

// @func 0x000820d0
Unk_ScriptValue sub_00820d0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(sub_0072e80((Unk_15198f8*)&g_15198f8));
}

// $script::override-fire-flash

// @func 0x000820f0
Unk_ScriptValue sub_00820f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    Unk_ScriptWord id;
    id.m_value=it.NextStringId(g_1520710,g_1520714);
    auto dst=(U32*)(g_15f5110+0xc4);
    Unk_ScriptWord zero;
    zero.m_value=0;
    sub_0bcbce0(dst,&zero.m_value);
    Unk_ScriptWord duration;
    duration.m_value=30;
    sub_0bca830(0x4d95edb1,dst,&id.m_value,100,(const I32*)&duration.m_value,1);
    return Unk_SV(0);
}

// $script::count-ammo-pickups-within-region

// @func 0x000821a0
Unk_ScriptValue sub_00821a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U32 id=it.sub_0811bf0(g_1520710,g_1520714);
    U32 type=it.NextStringId(g_1520710,g_1520714);
    if (!id or !type) return Unk_SV(0);
    auto region=(Unk_Region*)sub_07a0120(at<Unk_LevelMgr*>(&g_1524a70,0x48),id);
    if (!region) return Unk_SV(0);
    U32 count=0;
    Unk_82290 data{&region,&type,&count};
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xa0),sub_0082290,&data);
    return Unk_SV(count);
}


// @func 0x00082290
bool sub_0082290(Process* p,void* context)
{
    auto data=*(Unk_82290*)context;
    auto region=*data.region;
    if (!sub_0bebb00((Unk_TypeRecord*)p->field_38,0x5904944a)) return true;
    auto entry=(void*)itemEntry89(p);
    if (!entry || at<U32>(entry,16)!=*data.type) return true;
    auto pos=frame(p).GetLocatorWs().m_pos;
    if (sub_0807b90(region,&pos,nullptr,false,false,nullptr,.5f) && at<I32>(p,0x508)>=0)
        *data.count+=at<I32>(p,0x508);
    return true;
}

// $script::spawn-attachable

// @func 0x00082400
Unk_ScriptValue sub_0082400(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    if (argc<3) return Unk_SV(0);
    alignas(16) U8 info[0x80];
    auto identity=Locator(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    at<Locator>(info,0)=at<Locator>(info,32)=identity;
    at<U64>(info,0x40)=0;
    at<U32>(info,0x48)=0;
    __builtin_memset(info+0x50,0,21);
    info[0x65]=255;
    __builtin_memset(info+0x68,0,13);
    at<U32>(info,0x50)=StringToStringId((const char*)it.sub_0811b90(g_1520710,g_1520714),true);
    info[0x60]=1;
    auto p=it.sub_0812890(g_1520710,g_1520714);
    at<Unk_ProcessHandleRec*>(info,0x40)=p?p->m_pHandle:nullptr;
    at<U32>(info,0x48)=p?p->field_8c:0;
    at<U32>(info,0x58)=StringToStringId((const char*)it.sub_0811b90(g_1520710,g_1520714),true);
    at<U32>(info,0x5c)=0x19d64d2a;
    auto obj=sub_07d3b70(info);
    if (!obj) it.sub_08118f0("spawn-attachable: Failed to spawn NdAttachableObject - CreateAttachable returned NULL\n");
    return Unk_SV(obj?at<U32>(obj,0xa8):0);
}

// $script::attach

// @func 0x00082590
Unk_ScriptValue sub_0082590(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    if (argc<3) return Unk_SV(0);
    auto obj=(NdAttachableObject*)it.sub_0812af0(0x5969341b,g_1520710,g_1520714);
    auto parent=(NdGameObject*)it.sub_0812890(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (!obj or !parent) return Unk_SV(0);
    obj->sub_07d4d20(parent,id);
    Unk_BoxedValue out,args[4]{};
    args[0].m_type=1;
    args[0].m_value=1;
    sub_0a71ca0(&out,nullptr,0,0xa9635231,obj->m_pHandle,obj->field_8c,args,args+1,args+2,args+3);
    return Unk_SV(0);
}

// $script::detach

// @func 0x000826f0
Unk_ScriptValue sub_00826f0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto obj=(NdAttachableObject*)it.sub_0812af0(0x5969341b,g_1520710,g_1520714);
    Unk_Vec4 a(_mm_setzero_ps()),b(_mm_setzero_ps());
    if (obj) obj->sub_07d6dc0(&a,&b,false,false,0);
    return Unk_SV(0);
}

// $script::tutorial-hints-on?

// @func 0x00082780
Unk_ScriptValue sub_0082780(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(at<I32>(g_156a488,0x2ec4));
}

// $script::does-auto-save-exist?

// @func 0x000827a0
Unk_ScriptValue sub_00827a0(int argc,Unk_ScriptValue* argv,const void* self)
{
    Unk_SaveStoryId story=sub_0810ac0();
    return Unk_SV(((SaveManager*)g_16477d0)->sub_080b1e0(1u<<(story.m_value&31))!=0);
}

// $script::set-focusable-ignore

// @func 0x000827e0
Unk_ScriptValue sub_00827e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    bool ignore=it.sub_08119d0(false,g_1520714);
    if (!p) return Unk_SV(0);
    auto& flags=at<U32>(p,0x144);
    flags=(flags&~2)+2*ignore;
    sub_0095ba0(p);
    return Unk_SV(0);
}

// $script::set-focusable-grappled

// @func 0x00082880
Unk_ScriptValue sub_0082880(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.sub_0811a90(0,g_1647b98);
    auto p=(Process*)it.sub_0812940(g_1520710,g_1520714);
    bool state=it.sub_08119d0(true,g_1520714);
    if (!p) return Unk_SV(0);
    auto& flags=at<U8>(p,0x480);
    flags=(flags&~4)+4*state;
    if (id==0xcde4b742 && Unk_NetIsNetGame())
        if (auto t=sub_03f42e0(g_15d5d40,p)) at<U32>(t,0x278)=at<U32>(g_156a480,0x250);
    return Unk_SV(0);
}

// $script::kill-all-breakables

// @func 0x00082970
Unk_ScriptValue sub_0082970(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xc0),sub_00829a0,nullptr);
    return Unk_SV(0);
}


// @func 0x000829a0
bool sub_00829a0(Process* p,void*)
{
    if (at<U32>(p,0x30)==0x8b7d6f1a) sub_0a7f5b0(p);
    return true;
}

// $script::kill-all-dropped-weapons

// @func 0x000829c0
Unk_ScriptValue sub_00829c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0a7a750(&g_1769bb0,at<Process*>(&g_1769bb0,0xf8),sub_00829f0,nullptr);
    return Unk_SV(0);
}


// @func 0x000829f0
bool sub_00829f0(Process* p,void*)
{
    U32 bit=at<U32>(&g_16103b0,0x14);
    U64 word=at<U64>(at<void*>(p,0x38),0x20+8*(bit>>6));
    if (((word>>(bit&63))&1) && sub_0a7f180(p,0xff44a856)) sub_0a7f5b0(p);
    return true;
}

// $script::add-lensflare

// @func 0x00082a50
Unk_ScriptValue sub_0082a50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    if (argc<3) return Unk_SV(0);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float duration=it.NextFloat(__FLT_MAX__,g_1520714);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto mgr=g_173f590;
    auto pos=f->GetLocatorWs().m_pos;
    Unk_Vec4 color(_mm_set1_ps(1));
    slot<void>(mgr,8,&pos,&color,id,3,0,duration);
    return Unk_SV(1);
}

// $script::spawn-low-health-entity

// @func 0x00082f40
Unk_ScriptValue sub_0082f40(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    bool clear=it.sub_08119d0(false,g_1520714);
    if (!id) return Unk_SV(0);
    auto obj=sub_07a0730(at<Unk_LevelMgr*>(&g_1524a70,0x48),id);
    if (!obj or !sub_003fea0(obj) or !sub_003fcb0(obj)) return Unk_SV(0);
    return Unk_SV(U32(sub_0817b80(&it,id,nullptr,false,clear)));
}

// $script::look-at

// @func 0x00083150
Unk_ScriptValue sub_0083150(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    auto point=(Unk_Vec4*)it.sub_0811b90(g_1520710,g_1520714);
    float time=it.NextFloat(-1,g_1520714);
    if (!point) return Unk_SV(0);
    if (auto npc=sub_0095ba0(p)) {
        Unk_LookAimStorage storage;
        storage=Unk_LookAimAtPoint(*point,false);
        sub_00ac0f0(npc,"",0,"",storage.Get(),3,time);
    } else if (p) {
        Unk_BoxedValue args[4]{};
        args[0].m_type=9;
        sub_0becb40((void**)&args[0],point);
        args[1].m_type=3;
        args[1].m_value=1;
        args[2].m_type=6;
        __builtin_memcpy(&args[2],&time,4);
        send89(p,0x58b2d6fd,args);
    };
    return Unk_SV(0);
}


// @func 0x00083330
Unk_ScriptValue sub_0083330(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    auto npc=sub_0095ba0(p);
    auto target=(Process*)it.sub_0812720(g_1520710,g_1520714);
    auto id=it.NextStringId(g_1647b94,g_1520714);
    float time=it.NextFloat(-1,g_1520714);
    if (!target) return Unk_SV(0);
    if (npc) {
        slot<const char*>(target,0x30);
        Unk_LookAimMode_1494d00 mode(target,id);
        sub_00ac0f0(npc,"",0,"",&mode,3,time);
    } else if (p) {
        auto obj=sub_07dbfd0(target);
        struct { U8 index; I32 joint; } atPoint;
        atPoint.index=0xff;
        if (!obj || !it.sub_0812ee0(&atPoint,obj,id,g_1520710)) return Unk_SV(0);
        Unk_BoxedValue args[4]{};
        sub_0becb20((BoxedValue*)args,{obj->m_pHandle,obj->field_8c});
        args[1].m_type=3;
        args[1].m_value=atPoint.index;
        args[2].m_type=2;
        args[2].m_value=atPoint.joint;
        args[3].m_type=3;
        args[3].m_value=1;
        Unk_Event event;
        sub_0084f80(&event,0xea4f3c96,nullptr,0,args,args+1,args+2,args+3);
        RECON_ASSERT(event.m_numParams<64,"m_numParams < kMaxFixedParams",
                     "../../shared/src\\ndlib/process/event.h","PushParam",184);
        auto& param=event.m_params[event.m_numParams++];
        __builtin_memcpy(&param,&time,4);
        param.m_type=6;
        sub_0a72050(&event,p,false);
        sub_0a72680(&event);
    }
    return Unk_SV(0);
}

// $script::clear-look-at

// @func 0x000835c0
Unk_ScriptValue sub_00835c0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    if (auto npc=sub_0095ba0(p)) sub_00c0d00(npc,"",0,"",3);
    else {
        Unk_BoxedValue args[4]{};
        args[0].m_value=1;
        args[0].m_type=3;
        send89(p,0x583d42f2,args);
    };
    return Unk_SV(0);
}

// $script::spawn-distraction-audio-event

// @func 0x000836e0
Unk_ScriptValue sub_00836e0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto f=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    if (!f) return Unk_SV(0);
    Unk_Vec4 pos=PositionWs89(*f);
    sub_01d0bb0(0xc6fe7863,&pos,nullptr,0,1);
    return Unk_SV(0);
}

// $script::draw-splash-screen

// @func 0x00083770
Unk_ScriptValue sub_0083770(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    U8 zero=0,on=1;
    I32 duration=10;
    sub_0bcb980(&g_1556125,&zero);
    sub_0bca420(0xf0d2d639,&g_1556125,&on,160,&duration,1);
    float initial=0;
    sub_0bcbaa0(&g_1556128,&initial);
    float value=it.NextFloat(0,g_1520714);
    sub_0bca690(0x5fb257ad,&g_1556128,&value,160,&duration,1);
    char* dst=at<char*>(g_15ff120,0x568)+0x12d8;
    strncpy(dst,(const char*)it.sub_0811b90(g_1520710,g_1520714),127);
    return Unk_SV(0);
}

// $script::get-weapon-process-id

// @func 0x00083890
Unk_ScriptValue sub_0083890(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812670(g_1520710,g_1520714);
    auto player=sub_07be670(p);
    Process* item=nullptr;
    if (player) item=slot<Process*>(player,0x720);
    else if (auto npc=sub_00ed3e0(p)) item=sub_00f85d0(npc);
    return Unk_SV(item?at<U32>(item,0xa8):0);
}

// $script::is-line-in-smoke

// @func 0x00083930
Unk_ScriptValue sub_0083930(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto a=(Unk_Vec4*)it.sub_0811b90(g_1520710,g_1520714);
    auto b=(Unk_Vec4*)it.sub_0811b90(g_1520710,g_1520714);
    return Unk_SV(a && b && sub_07c4000()->sub_07c4330(*a,*b));
}


// @func 0x000839d0
void sub_00839d0() {}


// @func 0x000839e0
void sub_00839e0() { __builtin_memset(g_156e3a8,0,0x984); }

// $script::annotate

// @func 0x00083a00
Unk_ScriptValue sub_0083a00(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto text=(const char*)it.sub_0811b70(nullptr,g_1520714);
    if (id && text) sub_0083a90(g_156e3a8,id,text);
    return Unk_SV(0);
}


// @func 0x00083a90
int sub_0083a90(U8* data,U32 id,const char* text)
{
    auto entries=(Unk_83a90*)data;
    auto& count=at<U32>(data,0x980);
    U32 i=0;
    while (i<count && entries[i].id!=id) ++i;
    if (i==count) {
        if (count<16) ++count;
        else {
            i=0;
            for (U32 j=1;j<count;++j) if (entries[j].stamp<entries[i].stamp) i=j;
            RECON_ASSERT(i<16,"iOldest >= 0 && iOldest < kMaxAnnotations","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/script-funcs.cpp","FindOldest",4223);
        }
    }
    auto& entry=entries[i];
    // The original assigns a default-constructed entry here: the fields below, stamp 0xc0000000
    // (overwritten next) and an empty text; text[1..127] come from the uninitialised temporary.
    entry.a=entry.b=0;
    entry.kindA=entry.kindB=~0u;
    entry.text[0]=0;
    entry.id=id;
    entry.stamp=at<I32>(g_156a480,0xa0);
    snprintf(entry.text,sizeof(entry.text),"%s",text);
    return i;
}

// $script::clear-annotate

// @func 0x00083c20
Unk_ScriptValue sub_0083c20(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.NextStringId(g_1520710,g_1520714);
    if (id) sub_0083c90(g_156e3a8,id);
    return Unk_SV(0);
}


// @func 0x00083c90
void sub_0083c90(U8* data,U32 id)
{
    auto entries=(Unk_83a90*)data;
    auto& count=at<U32>(data,0x980);
    for (U32 i=0;i<count;++i) {
        if (entries[i].id!=id) continue;
        // The source index uses the old count (0x83cc8), even at capacity.
        U32 source=count--;
        entries[i]=entries[source];
        auto& tail=entries[count];
        tail.id=tail.a=tail.b=0;
        tail.kindA=tail.kindB=~0u;
        tail.stamp=I32(0xc0000000);
        tail.text[0]=0;
        break;
    }
}

// $script::annotate-object

// @func 0x00083db0
Unk_ScriptValue sub_0083db0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto text=(const char*)it.sub_0811b70(nullptr,g_1520714);
    auto a=it.sub_0811a90(0,g_1520714);
    auto b=it.sub_0811a90(0,g_1520714);
    if (!id or !text) return Unk_SV(0);
    auto& entry=((Unk_83a90*)g_156e3a8)[sub_0083a90(g_156e3a8,id,text)];
    entry.a=a;
    entry.kindA=0;
    entry.b=b;
    entry.kindB=0;
    return Unk_SV(0);
}

// $script::annotate-var

// @func 0x00083e90
Unk_ScriptValue sub_0083e90(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto text=(const char*)it.sub_0811b70(nullptr,g_1520714);
    auto a=it.sub_0811a90(0,g_1520714);
    auto b=it.sub_0811a90(0,g_1520714);
    if (!id or !text) return Unk_SV(0);
    auto& entry=((Unk_83a90*)g_156e3a8)[sub_0083a90(g_156e3a8,id,text)];
    entry.a=a;
    entry.kindA=1;
    entry.b=b;
    entry.kindB=1;
    return Unk_SV(0);
}

// $script::annotate-region

// @func 0x00083f70
Unk_ScriptValue sub_0083f70(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto text=(const char*)it.sub_0811b70(nullptr,g_1520714);
    auto a=it.sub_0811a90(0,g_1520714);
    auto b=it.sub_0811a90(0,g_1520714);
    if (!id or !text) return Unk_SV(0);
    auto& entry=((Unk_83a90*)g_156e3a8)[sub_0083a90(g_156e3a8,id,text)];
    entry.a=a;
    entry.kindA=2;
    entry.b=b;
    entry.kindB=2;
    return Unk_SV(0);
}

// $script::start-playback-on-material-texture

// @func 0x00084050
Unk_ScriptValue sub_0084050(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,6);
    auto name=(const char*)it.sub_0811b70(nullptr,g_1520714);
    U32 w=it.sub_0811a10(0,g_1520714);
    U32 h=it.sub_0811a10(0,g_1520714);
    U32 frames=it.sub_0811a10(0,g_1520714);
    float fps=it.NextFloat(1,g_1520714);
    auto id=it.sub_0811a90(0,g_1520714);
    sub_0b0f370(name,w,h,frames,id,it.sub_0811a10(0,g_1520714),fps);
    return Unk_SV(0);
}

// $script::stop-playback-on-material-texture

// @func 0x00084140
Unk_ScriptValue sub_0084140(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto id=it.sub_0811a90(0,g_1520714);
    sub_0b0f4b0(id,it.sub_0811a10(0,g_1520714));
    return Unk_SV(0);
}

// $script::get-buff-symbol-value

// @func 0x000843b0
Unk_ScriptValue sub_00843b0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,2);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto t=sub_03ecb60(g_15d5d40,it.sub_08119f0(0,g_1520714));
    return Unk_SV(t?sub_0389580(t,id,nullptr):0);
}

// $script::set-hud-button-location

// @func 0x00084450
Unk_ScriptValue sub_0084450(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,3);
    auto id=it.NextStringId(g_1520710,g_1520714);
    auto point=it.sub_0811b90(g_1520710,g_1520714);
    it.sub_08119f0(0,g_1520714);
    if (!point) return Unk_SV(0);
    auto screen=it.sub_08119f0(0,g_1520714);
    slot<void>(g_15ff120+0x5f0*screen,0x48,id,point);
    return Unk_SV(0);
}

// $script::openable-is-locked?

// @func 0x00084770
Unk_ScriptValue sub_0084770(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    auto result=message(p,0x5dae7c94);
    return Unk_SV(result.m_type && sub_0becf20((BoxedValue*)&result,false));
}

// $script::openable-is-open?

// @func 0x00084880
Unk_ScriptValue sub_0084880(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    auto p=it.sub_0812890(g_1520710,g_1520714);
    if (!p) return Unk_SV(0);
    auto result=message(p,0x19d965c3);
    return Unk_SV(result.m_type && sub_0becf20((BoxedValue*)&result,false));
}

// $script::show-low-health-tutorial

// @func 0x00084990
Unk_ScriptValue sub_0084990(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    float seconds=it.NextFloat(10,g_1520714);
    at<U8>(&g_15198f8,0x5c)=1;
    auto clock=at<void*>(GetContextProcess(),0xb0);
    at<I32>(&g_15198f8,0x30)=at<I32>(clock,0x10)+I32(seconds*300);
    return Unk_SV(0);
}

// $script::disable-low-health-tutorial

// @func 0x00084a20
Unk_ScriptValue sub_0084a20(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    at<U8>(&g_15198f8,0x5d)=it.sub_08119d0(false,g_1520714);
    return Unk_SV(0);
}

// $script::hud-scope-reticle-display

// @func 0x00084ac0
Unk_ScriptValue sub_0084ac0(int argc,Unk_ScriptValue* argv,const void* self)
{
    sub_0610e20((Unk_GameHud*)g_15ff120,0,1,1,1);
    ((Unk_NdHud*)g_15ff120)->sub_0af4740(32);
    return Unk_SV(0);
}

// $script::is-spdlc?

// @func 0x00084c50
Unk_ScriptValue sub_0084c50(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,0);
    return Unk_SV(slot<bool>(g_156a488,0x50));
}

// $script::is-current-language-english?

// @func 0x00084cb0
Unk_ScriptValue sub_0084cb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    return Unk_SV(g_1a89630.m_languages[g_1a89630.m_current[1]].m_id==0);
}

// $script::force-bloom-radius

// @func 0x00084cd0
Unk_ScriptValue sub_0084cd0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,1);
    int radius=it.sub_08119f0(-1,g_1520714);
    if (radius==-1) return Unk_SV(0);
    I32 duration=5;
    auto dst=(I32*)(g_181a770+0x1d8);
    *dst=radius;
    sub_0bca4f0(0xb247928f,dst,&radius,150,&duration,1);
    return Unk_SV(0);
}


// @func 0x00084d70 sym=_ZN13Process3dTextD2Ev


// @func 0x00084d80 sym=_ZN13Process3dTextD0Ev
Process3dText::~Process3dText() {}


// @func 0x00084da0
I32 Process3dText::vf_60(Unk_ProcessSpawnInfo* base)
{
    I32 status=NdLocatableObject::vf_60(base);
    auto info=(Unk_7ccd0*)base;
    text=info->text;
    scale=info->scale;
    __builtin_memcpy(color,info->color,16);
    return status;
}


// @func 0x00084df0
Process3dText* sub_0084df0(Unk_ProcessHandle* h)
{
    return (Process3dText*)Unk_ProcessFromHandle(*h);
}


// @func 0x00084e70
void sub_0084e70(Process3dText* p)
{
    auto pos=frame(p).GetLocatorWs().m_pos;
    Unk_NdHudScreenMarker marker;
    sub_0af7260(&marker,0,(Unk_Vec4f*)&pos,true,32,32);
    Unk_NdHudTextBox box;
    box.m_x=marker.m_00.m[0]-400;
    box.m_y=marker.m_00.m[1];
    box.m_w=800;
    box.m_h=50;
    box.m_align=1;
    box.m_scale=p->scale;
    box.m_18=1;
    __builtin_memcpy(box.m_color,p->color,16);
    box.m_2d=false;
    Unk_HudVec2 offset{};
    sub_0af5c70(&box,&offset,1,"%s",sub_0be50f0(&g_1a89460,p->text));
}


// @func 0x00084f80
void sub_0084f80(Unk_Event* ev,U32 id,Unk_ProcessHandleRec* rec,U32 pid,
                  const Unk_BoxedValue* a,const Unk_BoxedValue* b,
                  const Unk_BoxedValue* c,const Unk_BoxedValue* d)
{
    ev->m_message=id;
    ev->m_senderRec=rec;
    ev->m_senderPid=pid;
    sub_0becd80((BoxedValue*)&ev->m_response,(const BoxedValue*)&g_17697c0);
    for (auto& arg:ev->m_params) {
        arg.m_value=0;
        arg.m_type=0;
    }
    ev->m_numParams=0;
    ev->m_flags=0;
    sub_0a723e0(ev,a,b,c,d);
}


// @func 0x00085510
void sub_0085510()
{
    g_156cc80=0;
    g_156cc84=0xa7d6089a;
    RECON_REGISTER_NATIVE(g_156cc88,"set-clock-multiplier",sub_00779c0);
    RECON_REGISTER_NATIVE(g_156cca0,"force-infected-update-splashers",sub_0077a90);
    RECON_REGISTER_NATIVE(g_156ccb8,"player-disable-meat-shield-struggle",sub_0077af0);
    RECON_REGISTER_NATIVE(g_156ccd0,"player-force-meat-shield-struggle",sub_0077b50);
    RECON_REGISTER_NATIVE(g_156cce8,"player-force-flinch",sub_0077bb0);
    RECON_REGISTER_NATIVE(g_156cd00,"force-gun-side-left",sub_0077cc0);
    RECON_REGISTER_NATIVE(g_156cd18,"force-gun-side-right",sub_0077cd0);
    RECON_REGISTER_NATIVE(g_156cd30,"set-gas-can-is-full",sub_0077ce0);
    RECON_REGISTER_NATIVE(g_156cd48,"e3-hack-force-camera-side-left",sub_0077d40);
    RECON_REGISTER_NATIVE(g_156cd60,"camera-dont-collide-aim-cam-versus-npcs",sub_0077db0);
    RECON_REGISTER_NATIVE(g_156cd78,"camera-get-animated-index",sub_0077e20);
    RECON_REGISTER_NATIVE(g_156cd90,"camera-set-default-follow",sub_0077e50);
    RECON_REGISTER_NATIVE(g_156cda8,"camera-force-strafe-look-at",sub_0077ed0);
    RECON_REGISTER_NATIVE(g_156cdc0,"camera-set-slow-controls",sub_0078050);
    RECON_REGISTER_NATIVE(g_156cdd8,"camera-local-space",sub_00780b0);
    RECON_REGISTER_NATIVE(g_156cdf0,"camera-shake-in-zoom-camera",sub_0078170);
    RECON_REGISTER_NATIVE(g_156ce08,"camera-store-locator",sub_00781c0);
    RECON_REGISTER_NATIVE(g_156ce20,"camera-restore-locator",sub_0078220);
    RECON_REGISTER_NATIVE(g_156ce38,"disable-flashlight-layer",sub_0078280);
    RECON_REGISTER_NATIVE(g_156ce50,"camera-force-is-crouched",sub_00782e0);
    RECON_REGISTER_NATIVE(g_156ce68,"camera-enable-relative-rotation",sub_0078340);
    RECON_REGISTER_NATIVE(g_156ce80,"camera-enable-cross-dissolve",sub_0078b60);
    RECON_REGISTER_NATIVE(g_156ce98,"camera-enable",sub_0078cb0);
    RECON_REGISTER_NATIVE(g_156ceb0,"camera-enable-no-focus",sub_0078e00);
    RECON_REGISTER_NATIVE(g_156cec8,"camera-dont-reset-on-player-spawn",sub_0078f50);
    RECON_REGISTER_NATIVE(g_156cee0,"camera-abandon",sub_0078fa0);
    RECON_REGISTER_NATIVE(g_156cef8,"camera-disable",sub_0079020);
    RECON_REGISTER_NATIVE(g_156cf10,"camera-fade-out",sub_00790a0);
    RECON_REGISTER_NATIVE(g_156cf28,"camera-moved-backwards?",sub_0079140);
    RECON_REGISTER_NATIVE(g_156cf40,"camera-disable-all",sub_00791d0);
    RECON_REGISTER_NATIVE(g_156cf58,"camera-abandon-all",sub_0079200);
    RECON_REGISTER_NATIVE(g_156cf70,"camera-aim-override-point",sub_0079220);
    RECON_REGISTER_NATIVE(g_156cf88,"camera-aim-override-direction",sub_00792b0);
    RECON_REGISTER_NATIVE(g_156cfa0,"camera-cancel-aim-override",sub_0079330);
    RECON_REGISTER_NATIVE(g_156cfb8,"allow-camera-cut-compensate",sub_0079390);
    RECON_REGISTER_NATIVE(g_156cfd0,"camera-animation-enable",sub_00793f0);
    RECON_REGISTER_NATIVE(g_156cfe8,"camera-animation-disable",sub_0079520);
    RECON_REGISTER_NATIVE(g_156d000,"force-aiming-camera-ultra-tight",sub_00795b0);
    RECON_REGISTER_NATIVE(g_156d018,"force-no-shift-camera-zoom-mode",sub_00795f0);
    RECON_REGISTER_NATIVE(g_156d030,"override-move-rotate-targets",sub_0079630);
    RECON_REGISTER_NATIVE(g_156d048,"player-hide-arrow",sub_0079740);
    RECON_REGISTER_NATIVE(g_156d060,"kill-dropped-weapons-in-sphere",sub_00797a0);
    RECON_REGISTER_NATIVE(g_156d078,"translate-y-loop",sub_0079910);
    RECON_REGISTER_NATIVE(g_156d090,"object-on-object?",sub_0079a60);
    RECON_REGISTER_NATIVE(g_156d0a8,"get-object-health",sub_0079b80);
    RECON_REGISTER_NATIVE(g_156d0c0,"get-object-health-pct",sub_0079c40);
    RECON_REGISTER_NATIVE(g_156d0d8,"set-object-health",sub_0079d00);
    RECON_REGISTER_NATIVE(g_156d0f0,"get-player-down-health",sub_0079df0);
    RECON_REGISTER_NATIVE(g_156d108,"grab-rope",sub_0079e90);
    RECON_REGISTER_NATIVE(g_156d120,"drop-rope",sub_0079fd0);
    RECON_REGISTER_NATIVE(g_156d138,"detach-rope",sub_007a0c0);
    RECON_REGISTER_NATIVE(g_156d150,"rope-disable-character-collision",sub_007a130);
    RECON_REGISTER_NATIVE(g_156d168,"rope-enable-character-collision",sub_007a1d0);
    RECON_REGISTER_NATIVE(g_156d180,"give-sullivan-flashlight",sub_007a250);
    RECON_REGISTER_NATIVE(g_156d198,"kill-player-flashlight",sub_007a3a0);
    RECON_REGISTER_NATIVE(g_156d1b0,"kill-sullivan-flashlight",sub_007a5d0);
    RECON_REGISTER_NATIVE(g_156d1c8,"sullivan-flashlight-to-hand",sub_007a710);
    RECON_REGISTER_NATIVE(g_156d1e0,"sullivan-flashlight-to-waist",sub_007a7d0);
    RECON_REGISTER_NATIVE(g_156d1f8,"attach-flashlight",sub_007a890);
    RECON_REGISTER_NATIVE(g_156d210,"turn-flashlight-on",sub_007aa40);
    RECON_REGISTER_NATIVE(g_156d228,"flashlight-drain-battery",sub_007ac00);
    RECON_REGISTER_NATIVE(g_156d240,"flashlight-reset",sub_007acf0);
    RECON_REGISTER_NATIVE(g_156d258,"is-flashlight-on?",sub_007ade0);
    RECON_REGISTER_NATIVE(g_156d270,"kill-flashlight",sub_007aef0);
    RECON_REGISTER_NATIVE(g_156d288,"get-aim-at-point",sub_007af60);
    RECON_REGISTER_NATIVE(g_156d2a0,"fire-bullet-without-shooter",sub_007b020);
    RECON_REGISTER_NATIVE(g_156d2b8,"disable-weapon-anim-override-for-one-frame",sub_007b2b0);
    RECON_REGISTER_NATIVE(g_156d2d0,"fire-weapon",sub_007b330);
    RECON_REGISTER_NATIVE(g_156d2e8,"fire-weapon-at-target",sub_007b6b0);
    RECON_REGISTER_NATIVE(g_156d300,"emit-bullet-from-spawner",sub_007b860);
    RECON_REGISTER_NATIVE(g_156d318,"simple-npc-fire-weapon",sub_007bb10);
    RECON_REGISTER_NATIVE(g_156d330,"set-object-faction",sub_007bcb0);
    RECON_REGISTER_NATIVE(g_156d348,"get-object-faction",sub_007bd70);
    RECON_REGISTER_NATIVE(g_156d360,"battle-select-best-spawner-from-group",sub_007bdf0);
    RECON_REGISTER_NATIVE(g_156d378,"are-melee-prompts-enabled?",sub_007c620);
    RECON_REGISTER_NATIVE(g_156d390,"select-best-schema-spawner",sub_007c640);
    RECON_REGISTER_NATIVE(g_156d3a8,"get-entity-region-process-id",sub_007c800);
    RECON_REGISTER_NATIVE(g_156d3c0,"make-active-character-more-wet",sub_007c8c0);
    RECON_REGISTER_NATIVE(g_156d3d8,"kill-all-projectiles",sub_007c970);
    RECON_REGISTER_NATIVE(g_156d3f0,"set-scope-sway-multiplier",sub_007c990);
    const char* type="Process3dText";
    auto typeId=StringToStringId(type,true);
    auto parent=StringToStringId("NdLocatableObject",true);
    sub_0beb8e0(&g_156d408,(void*)type,typeId,sub_007ca40,65536,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_156d408,g_1520448);
    for (auto& h:g_156d498.handles) {
        h.m_pRec=nullptr;
        h.m_id=0;
    }
    sub_007ca90();
    RECON_REGISTER_NATIVE(g_156d538,"spawn-3d-text",sub_007cbf0);
    RECON_REGISTER_NATIVE(g_156d550,"kill-3d-text",sub_007cf80);
    RECON_REGISTER_NATIVE(g_156d568,"player-set-good-position",sub_007d0f0);
    RECON_REGISTER_NATIVE(g_156d580,"set-harvesting-enabled",sub_007d120);
    RECON_REGISTER_NATIVE(g_156d598,"harvesting-enabled?",sub_007d180);
    RECON_REGISTER_NATIVE(g_156d5b0,"reset-harvesting-priority",sub_007d190);
    RECON_REGISTER_NATIVE(g_156d5c8,"set-harvesting-priority",sub_007d1a0);
    RECON_REGISTER_NATIVE(g_156d5e0,"get-harvesting-priority",sub_007d210);
    RECON_REGISTER_NATIVE(g_156d5f8,"clear-harvested-bodies",sub_007d220);
    RECON_REGISTER_NATIVE(g_156d610,"start-subtitle-sequence",sub_007d240);
    RECON_REGISTER_NATIVE(g_156d628,"stop-subtitle-sequence",sub_007d2c0);
    RECON_REGISTER_NATIVE(g_156d640,"display-subtitle-text",sub_007d2e0);
    RECON_REGISTER_NATIVE(g_156d658,"clear-subtitle-text",sub_007d3c0);
    RECON_REGISTER_NATIVE(g_156d670,"slow-mo-effect",sub_007d3e0);
    RECON_REGISTER_NATIVE(g_156d688,"stop-sound",sub_007d4e0);
    RECON_REGISTER_NATIVE(g_156d6a0,"play-sound",sub_007d570);
    RECON_REGISTER_NATIVE(g_156d6b8,"play-sound-attached",sub_007d840);
    RECON_REGISTER_NATIVE(g_156d6d0,"play-sound-at-joint",sub_007d930);
    RECON_REGISTER_NATIVE(g_156d6e8,"play-sound-at-position",sub_007da20);
    RECON_REGISTER_NATIVE(g_156d700,"play-sound-at-bound-frame",sub_007db10);
    RECON_REGISTER_NATIVE(g_156d718,"pre-roll-sound",sub_007dc00);
    RECON_REGISTER_NATIVE(g_156d730,"use-audio-rain-level",sub_007dce0);
    RECON_REGISTER_NATIVE(g_156d748,"fma-reset-part-modules",sub_007dd50);
    RECON_REGISTER_NATIVE(g_156d760,"fma-request-part-module",sub_007ddc0);
    RECON_REGISTER_NATIVE(g_156d778,"set-render-settings",sub_007de70);
    RECON_REGISTER_NATIVE(g_156d790,"set-render-variant",sub_007e0a0);
    RECON_REGISTER_NATIVE(g_156d7a8,"set-render-settings-defaults",sub_007e290);
    RECON_REGISTER_NATIVE(g_156d7c0,"deactivate-blur",sub_007e300);
    RECON_REGISTER_NATIVE(g_156d7d8,"restore-blur",sub_007e370);
    RECON_REGISTER_NATIVE(g_156d7f0,"letterbox-on",sub_007e3e0);
    RECON_REGISTER_NATIVE(g_156d808,"letterbox-off",sub_007e490);
    RECON_REGISTER_NATIVE(g_156d820,"fade-to-black",sub_007e510);
    RECON_REGISTER_NATIVE(g_156d838,"fade-to-white",sub_007e5c0);
    RECON_REGISTER_NATIVE(g_156d850,"fade-to-black-pers",sub_007e670);
    RECON_REGISTER_NATIVE(g_156d868,"set-black-fade",sub_007e720);
    RECON_REGISTER_NATIVE(g_156d880,"set-white-fade",sub_007e7b0);
    RECON_REGISTER_NATIVE(g_156d898,"fade-audio",sub_007e840);
    RECON_REGISTER_NATIVE(g_156d8b0,"set-light-fov",sub_007e8e0);
    RECON_REGISTER_NATIVE(g_156d8c8,"spawn-explosion",sub_007e970);
    RECON_REGISTER_NATIVE(g_156d8e0,"spawn-explosion-npc-only",sub_007ed60);
    RECON_REGISTER_NATIVE(g_156d8f8,"spawn-proximity-mine",sub_007f040);
    RECON_REGISTER_NATIVE(g_156d910,"disable-proximity-mines",sub_007f380);
    RECON_REGISTER_NATIVE(g_156d928,"add-dynamic-light",sub_007f3f0);
    RECON_REGISTER_NATIVE(g_156d940,"add-dynamic-light-joint",sub_007f4f0);
    RECON_REGISTER_NATIVE(g_156d958,"update-dynamic-light",sub_007f6a0);
    RECON_REGISTER_NATIVE(g_156d970,"set-dynamic-light-color",sub_007f780);
    RECON_REGISTER_NATIVE(g_156d988,"remove-dynamic-light",sub_007f870);
    RECON_REGISTER_NATIVE(g_156d9a0,"attach-light-to-object",sub_007f8e0);
    RECON_REGISTER_NATIVE(g_156d9b8,"set-light-process-intensity",sub_007fa50);
    RECON_REGISTER_NATIVE(g_156d9d0,"get-light-process-intensity",sub_007faf0);
    RECON_REGISTER_NATIVE(g_156d9e8,"set-light-process-color",sub_007fb80);
    RECON_REGISTER_NATIVE(g_156da00,"get-light-process-color",sub_007fc40);
    RECON_REGISTER_NATIVE(g_156da18,"set-object-probe-tree-weight",sub_007fd00);
    RECON_REGISTER_NATIVE(g_156da30,"lean-and-set-ladder-tap",sub_007fde0);
    RECON_REGISTER_NATIVE(g_156da48,"set-ladder-wall-detection-probe-length",sub_007feb0);
    RECON_REGISTER_NATIVE(g_156da60,"set-ladder-probe-lean-delay",sub_007ff80);
    RECON_REGISTER_NATIVE(g_156da78,"set-ladder-fake-tap-registered",sub_0080040);
    RECON_REGISTER_NATIVE(g_156da90,"set-no-projection-flag",sub_0080180);
    RECON_REGISTER_NATIVE(g_156daa8,"allow-leg-ik-by-others",sub_0080210);
    RECON_REGISTER_NATIVE(g_156dac0,"disallow-leg-ik-by-others",sub_00802a0);
    RECON_REGISTER_NATIVE(g_156dad8,"set-ice-cave-stupid-gears-hack",sub_0080320);
    RECON_REGISTER_NATIVE(g_156daf0,"dont-collide-against-allies",sub_0080370);
    RECON_REGISTER_NATIVE(g_156db08,"has-treasure?",sub_00803c0);
    RECON_REGISTER_NATIVE(g_156db20,"give-treasure",sub_0080440);
    RECON_REGISTER_NATIVE(g_156db38,"remove-treasure",sub_00804f0);
    RECON_REGISTER_NATIVE(g_156db50,"give-ellie-comics",sub_0080560);
    RECON_REGISTER_NATIVE(g_156db68,"give-joel-all-treasures",sub_0080580);
    RECON_REGISTER_NATIVE(g_156db80,"give-ellie-default-treasures",sub_00805a0);
    RECON_REGISTER_NATIVE(g_156db98,"remove-ellie-treasure",sub_0080610);
    RECON_REGISTER_NATIVE(g_156dbb0,"give-profile-treasure",sub_0080680);
    RECON_REGISTER_NATIVE(g_156dbc8,"get-joypad",sub_0080710);
    RECON_REGISTER_NATIVE(g_156dbe0,"hide-hud-but-not-super-soaker",sub_0080780);
    RECON_REGISTER_NATIVE(g_156dbf8,"hide-hud",sub_00808b0);
    RECON_REGISTER_NATIVE(g_156dc10,"hide-hud-show-buttons-fanfare",sub_00809e0);
    RECON_REGISTER_NATIVE(g_156dc28,"set-ragdoll-flow",sub_0080b30);
    RECON_REGISTER_NATIVE(g_156dc40,"set-e3-loading-screen",sub_0080bd0);
    RECON_REGISTER_NATIVE(g_156dc58,"hud-set-timer",sub_0080be0);
    RECON_REGISTER_NATIVE(g_156dc70,"hud-set-counter",sub_0080c50);
    RECON_REGISTER_NATIVE(g_156dc88,"hud-hide-weapon",sub_0080cd0);
    RECON_REGISTER_NATIVE(g_156dca0,"hud-hide-reticle",sub_0080cf0);
    RECON_REGISTER_NATIVE(g_156dcb8,"play-movie",sub_0080d50);
    RECON_REGISTER_NATIVE(g_156dcd0,"start-movie-audio",sub_0080de0);
    RECON_REGISTER_NATIVE(g_156dce8,"reset-actors",sub_0080e50);
    RECON_REGISTER_NATIVE(g_156dd00,"set-player-current-dir-by-spawner",sub_0080e70);
    RECON_REGISTER_NATIVE(g_156dd18,"make-noise",sub_0080ec0);
    RECON_REGISTER_NATIVE(g_156dd30,"sync-audio-meta-data",sub_0080f80);
    RECON_REGISTER_NATIVE(g_156dd48,"cache-sound-bank",sub_0080fb0);
    RECON_REGISTER_NATIVE(g_156dd60,"cache-sound-stream",sub_0081040);
    RECON_REGISTER_NATIVE(g_156dd78,"cache-speech-stream-key",sub_00810d0);
    RECON_REGISTER_NATIVE(g_156dd90,"cache-music-playlist",sub_0081190);
    RECON_REGISTER_NATIVE(g_156dda8,"sync-vox-meta-data",sub_0081270);
    RECON_REGISTER_NATIVE(g_156ddc0,"sync-vox-igc-meta-data",sub_0081280);
    RECON_REGISTER_NATIVE(g_156ddd8,"sync-vox-mp-meta-data",sub_0081290);
    RECON_REGISTER_NATIVE(g_156ddf0,"is-on-screen",sub_00812a0);
    RECON_REGISTER_NATIVE(g_156de08,"play-music-stinger",sub_0081360);
    RECON_REGISTER_NATIVE(g_156de20,"get-current-music-playlist",sub_00813d0);
    RECON_REGISTER_NATIVE(g_156de38,"prefetch-music-stinger",sub_00813f0);
    RECON_REGISTER_NATIVE(g_156de50,"suppress-music",sub_0081460);
    RECON_REGISTER_NATIVE(g_156de68,"set-mixer-override",sub_0081480);
    RECON_REGISTER_NATIVE(g_156de80,"set-global-sound-register",sub_00814f0);
    RECON_REGISTER_NATIVE(g_156de98,"get-global-sound-register",sub_0081570);
    RECON_REGISTER_NATIVE(g_156deb0,"get-and-set-global-sound-register",sub_00815f0);
    RECON_REGISTER_NATIVE(g_156dec8,"inc-global-sound-register",sub_0081680);
    RECON_REGISTER_NATIVE(g_156dee0,"set-global-sound-variable",sub_0081700);
    RECON_REGISTER_NATIVE(g_156def8,"get-global-sound-variable",sub_0081780);
    RECON_REGISTER_NATIVE(g_156df10,"unlock-tutorial-message",sub_00817e0);
    RECON_REGISTER_NATIVE(g_156df28,"show-tutorial-message",sub_0081850);
    RECON_REGISTER_NATIVE(g_156df40,"hide-tutorial-message",sub_00818f0);
    RECON_REGISTER_NATIVE(g_156df58,"show-post-death-tutorial-message",sub_0081940);
    RECON_REGISTER_NATIVE(g_156df70,"calc-new-phase-from-speed-tree",sub_00819c0);
    RECON_REGISTER_NATIVE(g_156df88,"calc-start-phase",sub_0081bf0);
    RECON_REGISTER_NATIVE(g_156dfa0,"calc-start-phase-max-frames",sub_0081c90);
    RECON_REGISTER_NATIVE(g_156dfb8,"calc-start-phase-range",sub_0081d40);
    RECON_REGISTER_NATIVE(g_156dfd0,"calc-start-phase-max-frames-tree",sub_0081e00);
    RECON_REGISTER_NATIVE(g_156dfe8,"get-num-frames-in-anim",sub_0081ec0);
    RECON_REGISTER_NATIVE(g_156e000,"is-gore-allowed?",sub_0081f00);
    RECON_REGISTER_NATIVE(g_156e018,"is-difficulty-very-easy",sub_0081f70);
    RECON_REGISTER_NATIVE(g_156e030,"e3-fake-pause",sub_0081f90);
    RECON_REGISTER_NATIVE(g_156e048,"is-e3-judges-mode?",sub_0081fb0);
    RECON_REGISTER_NATIVE(g_156e060,"is-e3-stage-mode?",sub_0081fd0);
    RECON_REGISTER_NATIVE(g_156e078,"is-fallon-mode?",sub_0081ff0);
    RECON_REGISTER_NATIVE(g_156e090,"is-outskirts-demo?",sub_0082010);
    RECON_REGISTER_NATIVE(g_156e0a8,"is-focus-test?",sub_0082030);
    RECON_REGISTER_NATIVE(g_156e0c0,"is-test-task?",sub_0082050);
    RECON_REGISTER_NATIVE(g_156e0d8,"is-demo-part-2?",sub_0082070);
    RECON_REGISTER_NATIVE(g_156e0f0,"is-t2?",sub_0082080);
    RECON_REGISTER_NATIVE(g_156e108,"get-difficulty",sub_00820a0);
    RECON_REGISTER_NATIVE(g_156e120,"get-dda",sub_00820c0);
    RECON_REGISTER_NATIVE(g_156e138,"get-trap-door-index",sub_00820d0);
    RECON_REGISTER_NATIVE(g_156e150,"override-fire-flash",sub_00820f0);
    RECON_REGISTER_NATIVE(g_156e168,"count-ammo-pickups-within-region",sub_00821a0);
    RECON_REGISTER_NATIVE(g_156e180,"player-disable-wall-touch",sub_0082330);
    RECON_REGISTER_NATIVE(g_156e198,"player-check-for-got-hit",sub_0082390);
    RECON_REGISTER_NATIVE(g_156e1b0,"spawn-attachable",sub_0082400);
    RECON_REGISTER_NATIVE(g_156e1c8,"attach",sub_0082590);
    RECON_REGISTER_NATIVE(g_156e1e0,"detach",sub_00826f0);
    RECON_REGISTER_NATIVE(g_156e1f8,"tutorial-hints-on?",sub_0082780);
    RECON_REGISTER_NATIVE(g_156e210,"does-auto-save-exist?",sub_00827a0);
    RECON_REGISTER_NATIVE(g_156e228,"set-focusable-ignore",sub_00827e0);
    RECON_REGISTER_NATIVE(g_156e240,"set-focusable-grappled",sub_0082880);
    RECON_REGISTER_NATIVE(g_156e258,"kill-all-breakables",sub_0082970);
    RECON_REGISTER_NATIVE(g_156e270,"kill-all-dropped-weapons",sub_00829c0);
    RECON_REGISTER_NATIVE(g_156e288,"add-lensflare",sub_0082a50);
    RECON_REGISTER_NATIVE(g_156e2a0,"spawn-entity-facing-away-from-player",sub_0082b60);
    RECON_REGISTER_NATIVE(g_156e2b8,"wait-spawn-entity-facing-away-from-player",sub_0082d50);
    RECON_REGISTER_NATIVE(g_156e2d0,"spawn-low-health-entity",sub_0082f40);
    RECON_REGISTER_NATIVE(g_156e2e8,"is-wearing-backpack?",sub_0083010);
    RECON_REGISTER_NATIVE(g_156e300,"look-at",sub_0083150);
    RECON_REGISTER_NATIVE(g_156e318,"look-at-object",sub_0083330);
    RECON_REGISTER_NATIVE(g_156e330,"clear-look-at",sub_00835c0);
    RECON_REGISTER_NATIVE(g_156e348,"spawn-distraction-audio-event",sub_00836e0);
    RECON_REGISTER_NATIVE(g_156e360,"draw-splash-screen",sub_0083770);
    RECON_REGISTER_NATIVE(g_156e378,"get-weapon-process-id",sub_0083890);
    RECON_REGISTER_NATIVE(g_156e390,"is-line-in-smoke",sub_0083930);
    sub_00839e0();
    RECON_REGISTER_NATIVE(g_156ed30,"annotate",sub_0083a00);
    RECON_REGISTER_NATIVE(g_156ed48,"clear-annotate",sub_0083c20);
    RECON_REGISTER_NATIVE(g_156ed60,"annotate-object",sub_0083db0);
    RECON_REGISTER_NATIVE(g_156ed78,"annotate-var",sub_0083e90);
    RECON_REGISTER_NATIVE(g_156ed90,"annotate-region",sub_0083f70);
    RECON_REGISTER_NATIVE(g_156eda8,"start-playback-on-material-texture",sub_0084050);
    RECON_REGISTER_NATIVE(g_156edc0,"stop-playback-on-material-texture",sub_0084140);
    RECON_REGISTER_NATIVE(g_156edd8,"get-player-buff-level",sub_00841b0);
    RECON_REGISTER_NATIVE(g_156edf0,"give-player-buff-level",sub_0084250);
    RECON_REGISTER_NATIVE(g_156ee08,"get-buff-amount",sub_0084300);
    RECON_REGISTER_NATIVE(g_156ee20,"get-buff-symbol-value",sub_00843b0);
    RECON_REGISTER_NATIVE(g_156ee38,"set-hud-button-location",sub_0084450);
    RECON_REGISTER_NATIVE(g_156ee50,"set-recieves-light-from-player-flashlight",sub_0084510);
    RECON_REGISTER_NATIVE(g_156ee68,"set-cast-shadows-in-player-flashlight",sub_00845c0);
    RECON_REGISTER_NATIVE(g_156ee80,"make-listen-mode-noise-at-position",sub_0084670);
    RECON_REGISTER_NATIVE(g_156ee98,"player-playing-injured-partials?",sub_0084740);
    RECON_REGISTER_NATIVE(g_156eeb0,"openable-is-locked?",sub_0084770);
    RECON_REGISTER_NATIVE(g_156eec8,"openable-is-open?",sub_0084880);
    RECON_REGISTER_NATIVE(g_156eee0,"show-low-health-tutorial",sub_0084990);
    RECON_REGISTER_NATIVE(g_156eef8,"disable-low-health-tutorial",sub_0084a20);
    RECON_REGISTER_NATIVE(g_156ef10,"is-listen-mode-enabled?",sub_0084a80);
    RECON_REGISTER_NATIVE(g_156ef28,"hud-scope-reticle-display",sub_0084ac0);
    RECON_REGISTER_NATIVE(g_156ef40,"heard-ellie-joke-section",sub_0084b00);
    RECON_REGISTER_NATIVE(g_156ef58,"is-spdlc?",sub_0084c50);
    RECON_REGISTER_NATIVE(g_156ef70,"is-current-language-english?",sub_0084cb0);
    RECON_REGISTER_NATIVE(g_156ef88,"force-bloom-radius",sub_0084cd0);
}
