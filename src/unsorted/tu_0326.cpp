// Original path absent. game/anim from neighbour-interpolation
// TU 326, 0x0280120..0x0280b02, 8 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-gesture-script.h"

extern bool g_151a210;
static Unk_ScriptNativeRecord natives326[6];
struct Args326 {
    Unk_SsGroupInstance* group;
    I32 index;
    U32 field0c;
    U64 field10;
    U32 mode;
    bool flags[2];
    float range[5];
    U8* status;
};
static bool send326(ScriptArgIterator& it,Process* obj,U32 id,Process* target,void* point,Args326& params,const char* error) {
    U8 status=0;
    params.status=&status;
    Unk_BoxedValue args[4]={},response;
    args[0]={id,0,3};
    if (target) sub_0becb20(Unk_AsBoxed(args+1),{target->m_pHandle,target->field_8c});
    else {
        args[1].m_type=10;
        sub_0becb40((void**)&args[1].m_value,point);
    }
    args[2].m_type=9;
    sub_0becb40((void**)&args[2].m_value,&params);
    sub_0a71ca0(&response,nullptr,0,target?0x3afef5ef:0x1f300d49,obj->m_pHandle,obj->field_8c,args,args+1,args+2,args+3);
    if (!response.m_type) return false;
    if (U8(response.m_value)) return true;
    if (!(status&6)) it.sub_08118f0(error,"");
    return false;
}

// @func 0x00280250
bool sub_0280250(ScriptArgIterator it,Process* obj,U32 id,U32 kind,Process* target,bool wait,U32 mode,Unk_ScriptValue* argv) {
    Args326 args={nullptr,0,0,0,mode,{false,false},{-1,0,-1,-1,-1},nullptr};
    if (wait) {
        args.group=sub_0762560(sub_0761c10(),-1);
        auto track=sub_0762610(sub_0761c10(),-1);
        args.index=at<I16>(at<void*>(track,24),4);
    }
    if (!obj || (!target && kind)) return false;
    alignas(16) float origin[4]={};
    if (!send326(it,obj,id,target,origin,args,"gesture with gesture '%s' failed\n")) return false;
    if (wait) {
        sub_0762560(sub_0761c10(),-1);
        wait326("wait-gesture");
        sub_0bbd5a0(argv);
    }
    return true;
}
// Q14: Specialize on the constant argument to inline the helper.
template<bool wait>
static Unk_ScriptValue gesture326(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc,argv,self,4);
    auto obj=it.sub_0812670(g_1520710,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    U32 kind=it.sub_0811a90(0,g_1647b98);
    auto target=(Process*)it.sub_0812720(g_1647b94,g_1520714);
    U32 mode=it.sub_0811a10(3,g_1520714);
    return {id && sub_0280250(it,obj,id,kind,target,wait,mode,argv)};
}

// @func 0x00280120
// Q14: Specialize the helper on the constant argument for inlining.
Unk_ScriptValue sub_0280120(int argc,Unk_ScriptValue* argv,const void* self) {return gesture326<false>(argc, argv, self);}

// @func 0x00280540
// Q14: Specialize the helper on the constant argument for inlining.
Unk_ScriptValue sub_0280540(int argc,Unk_ScriptValue* argv,const void* self) {return gesture326<true>(argc, argv, self);}

// @func 0x00280670
Unk_ScriptValue sub_0280670(int argc,Unk_ScriptValue* argv,const void* self) {
    ScriptArgIterator it(argc,argv,self,4);
    auto obj=it.sub_0812670(g_1520710,g_1520714);
    U32 id=it.NextStringId(g_1520710,g_1520714);
    auto point=it.sub_0811b90(g_1520710,g_1520714);
    U32 mode=it.sub_0811a10(3,g_1520714);
    if (!id) return {};
    if (!point) {
        it.sub_08118f0("gesture-to-point failed because it was given a point that does not exist.\n");
        return {};
    }
    Args326 args={nullptr,0,0,0,mode,{false,false},{-1,0,-1,-1,-1},nullptr};
    return {obj && send326(it,obj,id,nullptr,point,args,"gesture-to-point with gesture '%s' failed\n")};
}

// @func 0x00280880
Unk_ScriptValue sub_0280880(int argc,Unk_ScriptValue* argv,const void* self) {
    ScriptArgIterator it(argc,argv,self,1);
    auto obj=it.sub_0812670(g_1520710,g_1520714);
    if (!obj) return {};
    Unk_BoxedValue args[4]={},response;
    sub_0a71ca0(&response,nullptr,0,0x9f2d0a3e,obj->m_pHandle,obj->field_8c,args,args+1,args+2,args+3);
    return {(response.m_type|1)==3?U32(response.m_value):0};
}

// @func 0x00280980
Unk_ScriptValue sub_0280980(int,Unk_ScriptValue*,const void*) {return {g_151a210};}

// @func 0x00280990
Unk_ScriptValue sub_0280990(int,Unk_ScriptValue*,const void*) {
    U8 disabled=0;
    I32 time=0;
    sub_0bca420(0x1f69bbc1,(U8*)&g_151a210,&disabled,160,&time,1);
    return {};
}

// @func 0x002809e0
void sub_02809e0() {
    auto add=[](int i,const char* name,Unk_ScriptNativeFn fn) {
        sub_0bc3b70(natives326+i,&fn,StringToStringId(name,true));
    };
    add(0,"gesture",sub_0280120);
    add(1,"wait-gesture",sub_0280540);
    add(2,"gesture-to-point",sub_0280670);
    add(3,"get-currently-playing-gesture",sub_0280880);
    add(4,"allow-idle-gestures?",sub_0280980);
    add(5,"disallow-idle-gestures",sub_0280990);
}
