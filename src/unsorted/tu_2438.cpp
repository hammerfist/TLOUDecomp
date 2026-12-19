// State script natives. Names from the registration table at 0x103a0a0.
#include "unk/gamelib-script.h"
inline void* operator new(size_t,void* p) noexcept { return p; }
using Args=ScriptArgIterator;
using SV=Unk_ScriptValue;
using Vec=Unk_Vec4;
static U32 id2438(Args& it) { return it.NextStringId(g_1520710,g_1520714); }
static SsInstance* target2438(Args& it) { return it.sub_0813070(g_1520710,g_1520714); }
template<class T> static T& at2438(void* p,int offset) { return *(T*)((U8*)p+offset); }
// fmt: the native's own "<name>: Couldn't find variable '%s'\n" message, or NULL for the shared
// "%s: ..." one with the iterator's native name.
template<class Fn> static bool variable2438(Args& it,SsInstance* inst,const char* fmt,Fn tryValue) {
    if (!inst) return false;
    if (tryValue(inst)) return true;
    auto script=sub_0763bc0(inst);
    if (script && script->m_pOptions) {
        U32 owner=at2438<U32>(script->m_pOptions,16);
        if (owner) {
            auto other=sub_0764c10(sub_0a7a3d0(&g_1769bb0,owner));
            if (other && tryValue(other)) return true;
        }
    }
    if (fmt)
        it.sub_08118f0(fmt,"");
    else
        it.sub_08118f0("%s: Couldn't find variable '%s'\n",it.sub_0811900(),"");
    return false;
}
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
// The allocator context is a temporary of the caller (its slot lies below the caller's locals).
// Copies value to a new script allocation; sub_0811990 reports a NULL result.
template<class T> static T* box2438(Args& it,const T& value,const Unk_AllocContext& ctx) {
    auto p=(T*)sub_0c81270(sizeof(T),&ctx,16);
    new (p) T(value);
    it.sub_0811990(p);
    return p;
}
bool sub_0764f70(U32,U32);
bool sub_0765c20(U32,U32,Vec*);
bool sub_0766a30(SsInstance*,U32,Vec*);
bool sub_0766b30(SsInstance*,U32,const Vec*);
bool sub_0766c30(SsInstance*,U32,BoundFrame*);
bool sub_0766d20(SsInstance*,U32,const BoundFrame*);

// @func 0x010378a0
Vec* sub_10378a0(Args& it) {
    U32 key=id2438(it);
    Vec value;
    if (sub_0765c20(id2438(it),key,&value)) {
        Unk_AllocContext ctx={11};
        auto p=(Vec*)sub_0c81270(sizeof(Vec),&ctx,16);
        new (p) Vec(value);
        if (it.sub_0811990(p))
            return p;
    } else {
        // The format has three %s but only two arguments are passed [V].
        sub_0776450(&g_1642b90,1,"%s: Couldn't find tag %s on script/spawner %s","","");
    }
    return nullptr;
}

// @func 0x010384c0
Vec* sub_10384c0(Args& it) {
    U32 key=id2438(it);
    Vec value;
    if (!variable2438(it,target2438(it),nullptr,[&](SsInstance* p){return sub_0766a30(p,key,&value);}))
        return nullptr;
    return box2438(it,value,Unk_AllocContext{11});
}

// @func 0x01038630
bool sub_1038630(Args& it) {
    U32 key=id2438(it);
    auto value=(Vec*)it.sub_0811b90(g_1520710,g_1520714);
    auto inst=target2438(it);
    return value && variable2438(it,inst,nullptr,[&](SsInstance* p){return sub_0766b30(p,key,value);});
}
bool sub_0765210(U32,U32,U32*);
bool sub_0765d80(SsInstance*,U32,U32*);
bool sub_0765e70(SsInstance*,U32,U32);
bool sub_0765340(U32,U32,const char**);
bool sub_0765590(U32,U32,float*);
bool sub_0765f50(SsInstance*,U32,float*);
bool sub_0766040(float,SsInstance*,U32);
bool sub_0765780(U32,U32,I32*);
bool sub_0766130(SsInstance*,U32,I32*);
bool sub_0766220(SsInstance*,U32,I32);
bool sub_07658f0(U32,U32,bool*);
bool sub_0766750(SsInstance*,U32,bool*);
bool sub_0766840(SsInstance*,U32,bool);
bool sub_0766580(SsInstance*,U32,U64*);
bool sub_0766670(SsInstance*,U32,U64);

// tag-specified?

// @func 0x01037400
SV sub_1037400(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    return Unk_SV(sub_0764f70(id2438(it),key));
}

// tag-symbol

struct Unk_SymbolResult2438 {
    U32 value;
    U32 unused;   // UNRESOLVED: never accessed
};

// @func 0x01037490
SV sub_1037490(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=id2438(it);
    Unk_SymbolResult2438 result;
    result.value=0;
    if (!sub_0765210(name,key,&result.value))
        sub_0776450(&g_1642b90,1,"tag-symbol: Couldn't find tag %s on script/spawner %s","","");
    return Unk_SV(result.value);
}

// tag-string

// @func 0x01037550
SV sub_1037550(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=id2438(it);
    const char* value={};
    if (!sub_0765340(name,key,&value))
        sub_0776450(&g_1642b90,1,"tag-string: Couldn't find tag %s on script/spawner %s","","");
    return Unk_SVPtr(value);
}

// tag-float

// @func 0x01037610
SV sub_1037610(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=id2438(it);
    float value={};
    if (!sub_0765590(name,key,&value))
        sub_0776450(&g_1642b90,1,"tag-float: Couldn't find tag %s on script/spawner %s","","");
    return Unk_SVFloat(value);
}

// tag-int32

// @func 0x010376d0
SV sub_10376d0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=id2438(it);
    I32 value={};
    if (!sub_0765780(name,key,&value))
        sub_0776450(&g_1642b90,1,"tag-int32: Couldn't find tag %s on script/spawner %s","","");
    return Unk_SV(value);
}

// tag-boolean

// @func 0x01037790
SV sub_1037790(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=id2438(it);
    bool value={};
    if (!sub_07658f0(name,key,&value))
        sub_0776450(&g_1642b90,1,"tag-boolean: Couldn't find tag %s on script/spawner %s","","");
    return Unk_SV(value);
}

// tag-vector

// @func 0x01037850
SV sub_1037850(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SVPtr(sub_10378a0(it));
}

// tag-point

// @func 0x01037960
SV sub_1037960(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SVPtr(sub_10378a0(it));
}

// get-symbol

// INFERRED: the result sits in an 8-byte slot at rbp-0x28 (get-float's at rbp-0x24), so it is a
// small object, not a bare U32 [V 0x10379d1]; only its first word is touched.
// @func 0x010379b0
SV sub_10379b0(int argc,SV* argv,const void* self) {
    Unk_SymbolResult2438 result;
    result.value=0;
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    variable2438(it,target2438(it),"get-symbol: Couldn't find variable '%s'\n",[&](SsInstance* p){return sub_0765d80(p,key,&result.value);});
    return Unk_SV(result.value);
}

// set-symbol

// @func 0x01037ab0
SV sub_1037ab0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.NextStringId(g_1647b94,g_1520714);
    return Unk_SV(variable2438(it,target2438(it),"set-symbol: Couldn't find variable '%s'\n",[&](SsInstance* p){
        return sub_0765e70(p,key,value);
    }));
}

// get-float

// @func 0x01037be0
SV sub_1037be0(int argc,SV* argv,const void* self) {
    float value={};
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    variable2438(it,target2438(it),"get-float: Couldn't find variable '%s'\n",[&](SsInstance* p){return sub_0765f50(p,key,&value);});
    return Unk_SVFloat(value);
}

// set-float

// @func 0x01037ce0
SV sub_1037ce0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.NextFloat(0,g_1520714);
    return Unk_SV(variable2438(it,target2438(it),"set-float: Couldn't find variable '%s'\n",[&](SsInstance* p){
        return sub_0766040(value,p,key);
    }));
}

// get-int32

// @func 0x01037e00
SV sub_1037e00(int argc,SV* argv,const void* self) {
    I32 value={};
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    variable2438(it,target2438(it),"get-int32: Couldn't find variable '%s'\n",[&](SsInstance* p){return sub_0766130(p,key,&value);});
    return Unk_SV(value);
}

// set-int32

// @func 0x01037f00
SV sub_1037f00(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.sub_08119f0(0,g_1520714);
    return Unk_SV(variable2438(it,target2438(it),"set-int32: Couldn't find variable '%s'\n",[&](SsInstance* p){
        return sub_0766220(p,key,value);
    }));
}

// get-int64

// @func 0x01038020
SV sub_1038020(int argc,SV* argv,const void* self) {
    U64 value={};
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    variable2438(it,target2438(it),"get-int64: Couldn't find variable '%s'\n",[&](SsInstance* p){return sub_0766580(p,key,&value);});
    return Unk_SV(value);
}

// set-int64

// @func 0x01038120
SV sub_1038120(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.sub_0811a30(0,g_1520714);
    return Unk_SV(variable2438(it,target2438(it),"set-int64: Couldn't find variable '%s'\n",[&](SsInstance* p){
        return sub_0766670(p,key,value);
    }));
}

// get-boolean

// @func 0x01038240
SV sub_1038240(int argc,SV* argv,const void* self) {
    bool value={};
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    variable2438(it,target2438(it),"get-boolean: Couldn't find variable '%s'\n",[&](SsInstance* p){return sub_0766750(p,key,&value);});
    return Unk_SV(value);
}

// set-boolean

// @func 0x01038340
SV sub_1038340(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.sub_08119d0(false,g_1520714);
    return Unk_SV(variable2438(it,target2438(it),"set-boolean: Couldn't find variable '%s'\n",[&](SsInstance* p){
        return sub_0766840(p,key,value);
    }));
}

// get-vector

// @func 0x01038470
SV sub_1038470(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SVPtr(sub_10384c0(it));
}

// set-vector

// @func 0x010385e0
SV sub_10385e0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    return Unk_SV(sub_1038630(it));
}

// get-point

// @func 0x01038730
SV sub_1038730(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SVPtr(sub_10384c0(it));
}

// set-point

// @func 0x01038780
SV sub_1038780(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    return Unk_SV(sub_1038630(it));
}

// get-quat

// @func 0x010387d0
SV sub_10387d0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SVPtr(sub_10384c0(it));
}

// set-quat

// @func 0x01038820
SV sub_1038820(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    return Unk_SV(sub_1038630(it));
}

// get-bound-frame

// @func 0x01038870
SV sub_1038870(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto inst=target2438(it);
    if (!inst) return Unk_SV(0);
    BoundFrame value;
    if (!variable2438(it,inst,nullptr,[&](SsInstance* p){return sub_0766c30(p,key,&value);}))
        return Unk_SV(0);
    return Unk_SVPtr(box2438(it,value,Unk_AllocContext{11}));
}

// set-bound-frame

// @func 0x010389e0
SV sub_10389e0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    auto inst=target2438(it);
    return Unk_SV(value && variable2438(it,inst,nullptr,[&](SsInstance* p){return sub_0766d20(p,key,value);}));
}

extern int g_1647b98;
void sub_0764670(SsInstance*);
bool sub_0764980(SsInstance*,U32,bool);
float sub_0764cd0(SsInstance*);
Clock* sub_0763b90(const SsInstance*);
void sub_0769700(SsInstance*,U32);
void sub_0769750(SsInstance*,U32,bool,bool);
void sub_07697b0(SsInstance*);
void sub_0bbd5a0(SV*);
void sub_0bbd5b0(SV*);
struct Unk_SsSpawnRequest {
    // Clears everything but the script id (the natives' stores [V 0x1036eb5]).
    Unk_SsSpawnRequest():field_08(),field_10(),m_typeId(),field_20(),m_pParent(),field_30() {}
    U32 m_scriptId,pad_04;
    void *field_08,*field_10;
    U8 field_18,pad_19[3];
    U32 m_typeId;
    void* field_20;
    Process* m_pParent;
    U32 field_30;
};
SsProcess* sub_07763a0(Unk_SsManager*,const Unk_SsSpawnRequest*);
static SsInstance* current2438() {return sub_07624b0(sub_0761c10(),-1);}
// The owner record and id are read as one handle: the id is loaded after the record test and
// each exit materialises its own NULL (0x1037090).
static Process* owner2438(SsInstance* inst) {
    return inst?Unk_ProcessFromHandle(*reinterpret_cast<const Unk_ProcessHandle*>(&inst->m_pOwnerRec)):nullptr;
}

// @func 0x01036e80
U32 sub_1036e80(Args& it,U32 key,const char* text,bool multiple,Process* parent) {
    if (!key) return 0;
    Unk_SsSpawnRequest req;
    req.m_scriptId=key;
    req.field_08=nullptr;
    req.field_10=text && *text?(void*)text:nullptr;
    req.field_18=multiple;
    req.m_typeId=0;
    req.field_20=nullptr;
    req.m_pParent=parent;
    if (!parent) {
        if (Process* owner=owner2438(current2438())) req.m_pParent=owner;
    }
    if (auto proc=sub_07763a0(&g_1642b90,&req)) return at2438<U32>(proc,0xa8);
    it.sub_08118f0("%s: Unable to spawn script '%s'\n",it.sub_0811900(),"");
    return 0;
}
static Process* parent2438(Args& it) {
    U32 key=it.sub_0811a90(0,g_1647b98);
    Process* parent=it.sub_0812670(g_1647b94,g_1520714);
    return key==0x93137830?g_1769bb0.field_f0:parent;
}

// spawn-script

// @func 0x01036da0
SV sub_1036da0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto name=(const char*)it.sub_0811b70(nullptr,g_1520714);
    return Unk_SV(sub_1036e80(it,key,name,false,parent2438(it)));
}

// spawn-script-multiple

// @func 0x01036fd0
SV sub_1036fd0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    return Unk_SV(sub_1036e80(it,key,nullptr,true,parent2438(it)));
}

// terminate

// @func 0x01037090
SV sub_1037090(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,0);
    if (auto inst=current2438()) sub_0a7f5b0(owner2438(inst));
    return Unk_SV(0);
}

// go

// @func 0x01037160
SV sub_1037160(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto state=id2438(it);
    auto inst=state?it.sub_0813110(g_1520710):nullptr;
    if (!inst) return Unk_SV(0);
    sub_0764980(inst,state,false);
    sub_0bbd5b0(argv);
    return Unk_SV(1);
}

// force-state-change

// @func 0x01037200
SV sub_1037200(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    U32 user=id2438(it);
    U32 state=id2438(it);
    auto p=state?sub_0a7a3d0(&g_1769bb0,user):nullptr;
    auto inst=p?sub_0764c10(p):nullptr;
    if (inst) sub_0764980(inst,state,false);
    return Unk_SV(inst!=nullptr);
}

// end-script

// @func 0x010372c0
SV sub_10372c0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,0);
    if (auto inst=it.sub_0813110(g_1520710)) sub_0764670(inst);
    return Unk_SV(0);
}

// get-script-state

// @func 0x01037320
SV sub_1037320(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=target2438(it);
    return Unk_SV(inst?inst->m_stateId:0);
}

// has-state-script?

// @func 0x01037390
SV sub_1037390(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    return Unk_SV(it.sub_0813070(g_1647b94,g_1520714)!=nullptr);
}

// get-state-time

// @func 0x01038e00
SV sub_1038e00(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=target2438(it);
    if (!inst) return Unk_SV(0);
    I32 ticks=at2438<U32>(sub_0763b90(inst),16)-inst->field_44;
    return Unk_SVFloat(ticks/300.f);
}

// get-current-time

// @func 0x01038e90
SV sub_1038e90(int argc,SV* argv,const void* self) {
    float seconds;
    {
        // Q14: the argument iterator is scoped so that it is destroyed before the value is
        // boxed (the original keeps the float across the destructor call, 0x1038f98).
        Args it(argc,argv,self,1);
        auto inst=it.sub_0813070(g_1647b94,g_1647b98);
        Process* p=it.sub_0812670(g_1647b94,g_1520714);
        void* clock=at2438<U8*>(&g_1524a70,0x18)+0x48;
        if (inst) p=owner2438(inst);
        if (p && at2438<void*>(p,0xb0)) clock=at2438<void*>(p,0xb0);
        seconds=at2438<I32>(clock,16)/300.f;
    }
    return Unk_SVFloat(seconds);
}

// get-current-timeframe

// @func 0x01038fc0
SV sub_1038fc0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=it.sub_0813070(g_1647b94,g_1647b98);
    Process* p=it.sub_0812670(g_1647b94,g_1520714);
    void* clock=at2438<U8*>(&g_1524a70,0x18)+0x48;
    if (inst) p=owner2438(inst);
    if (p && at2438<void*>(p,0xb0)) clock=at2438<void*>(p,0xb0);
    return Unk_SV(at2438<I32>(clock,16));
}

// offer-contextual-entity

// @func 0x01039d50
SV sub_1039d50(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 id=it.sub_0811a90(0,g_1520714);
    auto inst=id?it.sub_0813110(g_1520710):nullptr;
    if (inst) sub_0769700(inst,id);
    return Unk_SV(inst!=nullptr);
}

// offer-contextual-process

// @func 0x01039de0
SV sub_1039de0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 id=it.sub_0811a90(0,g_1520714);
    bool a=it.sub_08119d0(false,g_1520714);
    bool b=it.sub_08119d0(false,g_1520714);
    auto inst=id?it.sub_0813110(g_1520710):nullptr;
    if (inst) sub_0769750(inst,id,a,b);
    return Unk_SV(inst!=nullptr);
}

// remove-contextual-entity

// @func 0x01039ea0
SV sub_1039ea0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,0);
    auto inst=it.sub_0813110(g_1520710);
    if (!inst) return Unk_SV(0);
    sub_07697b0(inst);
    return Unk_SV(1);
}

// force-contextual-entity

// @func 0x01039f10
SV sub_1039f10(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 id=it.sub_0811a90(0,g_1520714);
    it.sub_08119d0(false,g_1520714);
    auto inst=id?it.sub_0813110(g_1520710):nullptr;
    if (inst) sub_0769750(inst,id,true,true);
    return Unk_SV(inst!=nullptr);
}

// frame-range

// @func 0x01039fc0
SV sub_1039fc0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    I32 start=it.sub_08119f0(0,g_1520714);
    I32 end=it.sub_08119f0(0,g_1520714);
    auto inst=current2438();
    if (!inst) return Unk_SV(0);
    float frame=__builtin_floorf(sub_0764cd0(inst)*30);
    return Unk_SV((!start && !end && frame==0) || (frame>=start && frame<end-.0001f));
}

using Group2438=Unk_SsGroupInstance;
using Track2438=Unk_SsTrackInstance;
static Group2438* group2438() {return sub_0762560(sub_0761c10(),-1);}
static Track2438* track2438() {return (Track2438*)sub_0762610(sub_0761c10(),-1);}

// @func 0x01039510
// Float first: the prologue saves argv (rdi) before the float (xmm0), which 3.8.1 does only
// with the parameters in this order [V 0x1039521].
U64 sub_1039510(float delay,SV* argv) {
    auto inst=current2438();
    auto g=group2438();
    auto track=track2438();
    if (!(delay>0) || !inst || !g || !track) return 0;
    float time=sub_07745f0(g)+delay;
    auto signal=sub_076dd10(&g->m_signals);
    sub_076d9e0(&g->m_signals,1,time,signal);
    sub_0770200(track,g,signal);
    sub_0bbd5a0(argv);
    return 1;
}

// @func 0x010398a0
void sub_10398a0(int argc,SV* argv,const void* self,float time) {
    Args it(argc,argv,self,0);
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    auto track=track2438();
    if (!inst || !g || !track) return;
    float now=sub_07745f0(g);
    if (time>now) {
        auto signal=sub_076dd10(&g->m_signals);
        sub_076d9e0(&g->m_signals,1,time,signal);
        sub_0770200(track,g,signal);
        sub_0bbd5a0(argv);
    } else
        sub_0776650(&g_1642b90,1,g,track,"%s: Time %0.4f has already passed (we're at %0.4f now)\n",
                    it.sub_0811900(),time,now);
}

// wait-for-event

// @func 0x01038b20
SV sub_1038b20(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=U32(uintptr_t(it.sub_0811b90(g_1647b94,g_1520714)));
    auto inst=target2438(it);
    auto g=group2438();
    auto track=track2438();
    if (key && inst && g && track && sub_0770440(track,key,value,inst,g)) sub_0bbd5a0(argv);
    return Unk_SV(0);
}

// wait-int32

// @func 0x01038c20
SV sub_1038c20(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.sub_08119f0(0,g_1520714);
    auto inst=target2438(it);
    auto g=group2438();
    auto track=track2438();
    if (key && inst && g && track && sub_07704a0(track,key,value,inst,g)) sub_0bbd5a0(argv);
    return Unk_SV(0);
}

// wait-boolean

// @func 0x01038d10
SV sub_1038d10(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto key=id2438(it);
    auto value=it.sub_08119d0(false,g_1520714);
    auto inst=target2438(it);
    auto g=group2438();
    auto track=track2438();
    if (key && inst && g && track && sub_0770540(track,key,value,inst,g)) sub_0bbd5a0(argv);
    return Unk_SV(0);
}

// signal

// @func 0x010390e0
SV sub_10390e0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 key=id2438(it);
    int kind=it.sub_08119f0(0,g_1520714);
    if (!key) return Unk_SV(0);
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    if (!inst || !g) return Unk_SV(0);
    sub_076d9e0(&g->m_signals,kind,sub_07745f0(g),Unk_SsSignalId("<unknown>",key));
    return Unk_SV(1);
}

// signal-remote

// Q14: the signal id lives in this helper so that, once inlined, its slot lies above the iterator
// as in the original frame.
static void raise2438(Group2438* g,int kind,U32 key) {
    sub_076d9e0(&g->m_signals,kind,sub_07745f0(g),Unk_SsSignalId("<unknown>",key));
}

// @func 0x010391e0
SV sub_10391e0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,2);
    auto proc=it.sub_0812890(g_1520710,g_1520714);
    auto key=id2438(it);
    int kind=it.sub_08119f0(0,g_1520714);
    if (proc && key && at2438<void*>(proc,0x198)) {
        for (auto child=sub_0a7dd00(proc);child;child=sub_0a7dd20(child)) {
            auto tg=sub_0774ca0(child);
            if (!tg) continue;
            auto g=&tg->m_group;
            auto handler=sub_07749a0(g);
            if (handler && !*(const U32*)handler)
                raise2438(g,kind,key);
        }
    }
    return Unk_SV(0);
}

// signal-raised?

// @func 0x01039320
SV sub_1039320(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 key=id2438(it);
    bool strict=it.sub_08119d0(false,g_1520714);
    if (!key) {
        it.sub_08118f0("signal-raised?: Empty or missing signal name.\n");
        return Unk_SV(0);
    }
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    if (!inst || !g) return Unk_SV(0);
    return Unk_SV(sub_076dec0(&g->m_signals,key) || (!strict && sub_076de00(&g->m_signals,key)));
}

// forget-signal

// @func 0x01039420
SV sub_1039420(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    U32 key=id2438(it);
    if (!key) {
        it.sub_08118f0("forget-signal: Empty or missing signal name.\n");
        return Unk_SV(0);
    }
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    if (!inst || !g) return Unk_SV(0);
    sub_076df80(&g->m_signals,Unk_SsSignalId("<unknown>",key));
    return Unk_SV(1);
}

// wait

// @func 0x01039610
SV sub_1039610(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    float delay=it.NextFloat(0,g_1520714);
    it.sub_0813110(g_1520710);
    return Unk_SV(sub_1039510(delay,argv));
}

// wait-frames

// @func 0x01039690
SV sub_1039690(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    auto track=track2438();
    if (!inst || !g || !track) return Unk_SV(0);
    float delay=it.sub_08119f0(0,g_1520714)*(1.f/30);
    if (!(delay>0)) return Unk_SV(0);
    float time=sub_07745f0(g)+delay;
    auto signal=sub_076dd10(&g->m_signals);
    sub_076d9e0(&g->m_signals,1,time,signal);
    sub_0770200(track,g,signal);
    sub_0bbd5a0(argv);
    return Unk_SV(1);
}

// wait-until

// @func 0x010397f0
SV sub_10397f0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=it.sub_0813110(g_1520710);
    if (!inst) return Unk_SV(0);
    if ((inst->m_flags&16))
        it.sub_08118f0("wait-until: You must NOT specify is-net-timer in the options block if you want to use this function\n");
    sub_10398a0(argc,argv,self,it.NextFloat(0,g_1520714));
    return Unk_SV(1);
}

// wait-until-frame

// @func 0x01039a00
SV sub_1039a00(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=it.sub_0813110(g_1520710);
    if (!inst) return Unk_SV(0);
    if ((inst->m_flags&16))
        it.sub_08118f0("wait-until-frame: You must NOT specify is-net-timer in the options block if you want to use this function\n");
    sub_10398a0(argc,argv,self,it.sub_08119f0(0,g_1520714)*(1.f/30));
    return Unk_SV(1);
}

// wait-until-net-time

// @func 0x01039ac0
SV sub_1039ac0(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto inst=it.sub_0813110(g_1520710);
    if (!inst) return Unk_SV(0);
    if (!(inst->m_flags&16))
        it.sub_08118f0("wait-until-net-time: You must specify is-net-timer in the options block if you want to use this function\n");
    sub_10398a0(argc,argv,self,it.NextFloat(0,g_1520714));
    return Unk_SV(1);
}

// wait-for

// @func 0x01039b70
SV sub_1039b70(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,1);
    auto key=id2438(it);
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    auto track=track2438();
    if (!key || !inst || !g || !track) return Unk_SV(0);
    sub_0770200(track,g,Unk_SsSignalId("<unknown>",key));
    sub_0bbd5a0(argv);
    return Unk_SV(1);
}

// wait-one-frame

// @func 0x01039c70
SV sub_1039c70(int argc,SV* argv,const void* self) {
    Args it(argc,argv,self,0);
    auto inst=it.sub_0813110(g_1520710);
    auto g=group2438();
    auto track=track2438();
    if (!inst || !g || !track) return Unk_SV(0);
    if (sub_07745b0(g) || sub_0774510(g)!=inst) {
        sub_0bbd5b0(argv);
        return Unk_SV(0);
    }
    sub_07703b0(track,g);
    sub_0bbd5a0(argv);
    return Unk_SV(1);
}

static Unk_ScriptNativeRecord records2438[56];

// @func 0x0103a0a0
void sub_103a0a0() {
    RECON_REGISTER_NATIVE(records2438[0], "spawn-script", sub_1036da0);
    RECON_REGISTER_NATIVE(records2438[1], "spawn-script-multiple", sub_1036fd0);
    RECON_REGISTER_NATIVE(records2438[2], "terminate", sub_1037090);
    RECON_REGISTER_NATIVE(records2438[3], "go", sub_1037160);
    RECON_REGISTER_NATIVE(records2438[4], "force-state-change", sub_1037200);
    RECON_REGISTER_NATIVE(records2438[5], "end-script", sub_10372c0);
    RECON_REGISTER_NATIVE(records2438[6], "get-script-state", sub_1037320);
    RECON_REGISTER_NATIVE(records2438[7], "has-state-script?", sub_1037390);
    RECON_REGISTER_NATIVE(records2438[8], "tag-specified?", sub_1037400);
    RECON_REGISTER_NATIVE(records2438[9], "tag-symbol", sub_1037490);
    RECON_REGISTER_NATIVE(records2438[10], "tag-string", sub_1037550);
    RECON_REGISTER_NATIVE(records2438[11], "tag-float", sub_1037610);
    RECON_REGISTER_NATIVE(records2438[12], "tag-int32", sub_10376d0);
    RECON_REGISTER_NATIVE(records2438[13], "tag-boolean", sub_1037790);
    RECON_REGISTER_NATIVE(records2438[14], "tag-vector", sub_1037850);
    RECON_REGISTER_NATIVE(records2438[15], "tag-point", sub_1037960);
    RECON_REGISTER_NATIVE(records2438[16], "get-symbol", sub_10379b0);
    RECON_REGISTER_NATIVE(records2438[17], "set-symbol", sub_1037ab0);
    RECON_REGISTER_NATIVE(records2438[18], "get-float", sub_1037be0);
    RECON_REGISTER_NATIVE(records2438[19], "set-float", sub_1037ce0);
    RECON_REGISTER_NATIVE(records2438[20], "get-int32", sub_1037e00);
    RECON_REGISTER_NATIVE(records2438[21], "set-int32", sub_1037f00);
    RECON_REGISTER_NATIVE(records2438[22], "get-int64", sub_1038020);
    RECON_REGISTER_NATIVE(records2438[23], "set-int64", sub_1038120);
    RECON_REGISTER_NATIVE(records2438[24], "get-boolean", sub_1038240);
    RECON_REGISTER_NATIVE(records2438[25], "set-boolean", sub_1038340);
    RECON_REGISTER_NATIVE(records2438[26], "get-vector", sub_1038470);
    RECON_REGISTER_NATIVE(records2438[27], "set-vector", sub_10385e0);
    RECON_REGISTER_NATIVE(records2438[28], "get-point", sub_1038730);
    RECON_REGISTER_NATIVE(records2438[29], "set-point", sub_1038780);
    RECON_REGISTER_NATIVE(records2438[30], "get-quat", sub_10387d0);
    RECON_REGISTER_NATIVE(records2438[31], "set-quat", sub_1038820);
    RECON_REGISTER_NATIVE(records2438[32], "get-bound-frame", sub_1038870);
    RECON_REGISTER_NATIVE(records2438[33], "set-bound-frame", sub_10389e0);
    RECON_REGISTER_NATIVE(records2438[34], "wait-for-event", sub_1038b20);
    RECON_REGISTER_NATIVE(records2438[35], "wait-int32", sub_1038c20);
    RECON_REGISTER_NATIVE(records2438[36], "wait-boolean", sub_1038d10);
    RECON_REGISTER_NATIVE(records2438[37], "get-state-time", sub_1038e00);
    RECON_REGISTER_NATIVE(records2438[38], "get-current-time", sub_1038e90);
    RECON_REGISTER_NATIVE(records2438[39], "get-current-timeframe", sub_1038fc0);
    RECON_REGISTER_NATIVE(records2438[40], "signal", sub_10390e0);
    RECON_REGISTER_NATIVE(records2438[41], "signal-remote", sub_10391e0);
    RECON_REGISTER_NATIVE(records2438[42], "signal-raised?", sub_1039320);
    RECON_REGISTER_NATIVE(records2438[43], "forget-signal", sub_1039420);
    RECON_REGISTER_NATIVE(records2438[44], "wait", sub_1039610);
    RECON_REGISTER_NATIVE(records2438[45], "wait-frames", sub_1039690);
    RECON_REGISTER_NATIVE(records2438[46], "wait-until", sub_10397f0);
    RECON_REGISTER_NATIVE(records2438[47], "wait-until-frame", sub_1039a00);
    RECON_REGISTER_NATIVE(records2438[48], "wait-until-net-time", sub_1039ac0);
    RECON_REGISTER_NATIVE(records2438[49], "wait-for", sub_1039b70);
    RECON_REGISTER_NATIVE(records2438[50], "wait-one-frame", sub_1039c70);
    RECON_REGISTER_NATIVE(records2438[51], "offer-contextual-entity", sub_1039d50);
    RECON_REGISTER_NATIVE(records2438[52], "offer-contextual-process", sub_1039de0);
    RECON_REGISTER_NATIVE(records2438[53], "remove-contextual-entity", sub_1039ea0);
    RECON_REGISTER_NATIVE(records2438[54], "force-contextual-entity", sub_1039f10);
    RECON_REGISTER_NATIVE(records2438[55], "frame-range", sub_1039fc0);
}
