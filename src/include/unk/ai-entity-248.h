#pragma once
#include "unk/nav.h"
#include "unk/region.h"
#include "unk/script.h"

namespace Knowledge248 {
using E=Unk_AiEntity;
using V=Unk_Vec4;
using Vec=__m128;
using H=Unk_ProcessHandle;
using Frame=Unk_AiFrame;
template<class T> inline T& at(const void* p,I32 off){return *(T*)((U8*)p+off);}
template<class R,class... Args> inline R slot(const void* p,I32 off,Args... args){
    return ((R(*)(const void*,Args...))at<void**>(p,0)[off/8])(p,args...);
}
inline Frame stamp(I32 time){Frame f;f.m_value=time;return f;}
inline Process* read(const void* e,I32 offset){
    auto h=at<H>(e,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline Character* owner(const E* e){return (Character*)read(e,16);}
inline Process* target(const E* e){return read(e,0x38);}
inline void assign(H& h,Process* p){
    h.m_pRec=p?p->m_pHandle:nullptr;
    h.m_id=p?p->field_8c:0;
}
inline I32 recent(const E* e){
    return Unk_FrameMax(at<I32>(e,0x60),Unk_FrameMax(kFrameNever,at<I32>(e,0x64)));
}
inline I32 latest(const E* e){return Unk_FrameMax(recent(e),at<I32>(e,0x54));}
inline I32 now(){return g_156a480->field_58;}
inline const Locator* parent(Process* p){return at<BoundFrame>(p,0xd0).GetParentSpace();}
inline V world(const E* e,V pos,bool point=true){
    if(auto p=owner(e)){
        auto loc=parent(p);
        pos.m=UnkQ_Rotate(loc->m_rot.m,pos.m);
        if(point)pos.m+=loc->m_pos.m;
    }
    return pos;
}
inline V local(const E* e,V pos,bool point=true){
    if(auto p=owner(e)){
        auto loc=parent(p);
        if(point)pos.m-=loc->m_pos.m;
        pos.m=UnkQ_InvRotate(loc->m_rot.m,pos.m);
    }
    return pos;
}
inline V joint(const E* e,U32 id){
    if(now()-recent(e)<=g_1586a28.m_value){
        if(auto obj=sub_07be670(target(e)))return slot<Locator>(obj,0x258,id).m_pos;
    }
    V pos=world(e,sub_020cc60(e));
    pos.m[1]+=1.4f;
    return pos;
}
}
using namespace Knowledge248;
bool sub_01de670(Coordinator*,E*);
const Process* sub_07be6b0(const Process*);
Unk_Zone* sub_00b8630(Character*);
StringId32 sub_01062e0(I32);
V sub_0871ac0(Unk_NavCharacter*,const V*,const V*,const V*,bool*,bool);
I32 sub_020f360(E*,void*,const V*,const V*,Frame,bool);
void* LookupPointerOrDefault(U32,void*);

#include "unk/game-interactable.h"
#include "unk/state-script.h"
struct Unk_Vec4f;
struct Unk_05afd30;
struct Unk_05b12c0 { float distance; U32 valid; };
struct BoxedValue;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
extern U8* const g_1512a18;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
void sub_0becb20(BoxedValue*,H);
void sub_0c823f0(U32);
void* sub_00fad40(Unk_ScriptPointer*);
Character* sub_0095ba0(Process*);
void* sub_00a0930(Character*);
Process* sub_049c950(Process*);
bool sub_04ae4f0(Character*);
bool sub_04ae530(Character*,NdGameObject*);
const U8* sub_04b4140(U8*,void*,bool);
bool sub_05afd30(const Unk_05afd30*);
Unk_05b12c0 sub_05b12c0(Unk_05afd30*,Process*);
V sub_0749040(I32,const Unk_Vec4f*);
void* sub_07e27b0(NdGameObject*);
namespace Knowledge248 {
inline V pos(Process* p){return at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;}
inline bool hasType(const void* p,const void* type){
    U32 bit=at<U32>(type,20);
    return (at<U64>(at<void*>(p,0x38),32+8*(bit>>6))>>(bit&63))&1;
}
inline float dot(Vec a,Vec b){return UnkV_Dot3(a,b)[0];}
inline float length(Vec v){return __builtin_sqrtf(dot(v,v));}
inline Vec norm(Vec v,Vec fallback){return dot(v,v)>1.e-30f?v/_mm_set1_ps(length(v)):fallback;}
inline float clamp(float x){return x<0?0:x>1?1:x;}
inline void signal(Character* n,U32 event,U32 id){
    Unk_BoxedValue out{},args[4]{};
    args[0].m_type=3;
    args[0].m_value=id;
    sub_0a71ca0(&out,nullptr,0,event,n?n->m_pHandle:nullptr,n?n->field_8c:0,args,args+1,args+2,args+3);
}
}

bool sub_021d1f0(void*,E*);

void* sub_00ac0e0(Process*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
I32 sub_01061e0(NdGameObject*);
U32 sub_0106270(void*);
U32 sub_0106300(U32);
const char* sub_0106320(U32);
const char* sub_0106340(I32);
const char* sub_0106750(I32);
I32 sub_0649970();
bool sub_00bae10(Character*,Frame);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
extern "C" int snprintf(char*,size_t,const char*,...);
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
namespace Knowledge248 {
inline void setVelocity(E* e,Vec input){
    float speed=length(input);
    Vec direction=norm(input,_mm_setzero_ps());
    direction[1]=direction[1]<-.1f?-.1f:direction[1]>.1f?.1f:direction[1];
    Vec value=direction*_mm_set1_ps(speed<6?speed:6);
    Vec difference=at<Vec>(e,0xb0)-value;
    if(dot(difference,difference)>=g_1586a40.m[0])at<U32>(e,0x1f8)|=4;
    at<Vec>(e,0xb0)=value;
}
inline void setLikely(E* e,const V& point){
    auto& flags=at<U32>(e,0x1fc);
    auto& old=at<V>(e,0x90);
    if((flags&256)&&sub_06e0110(point,old,V(_mm_set1_ps(.5f))))return;
    Vec diff=old.m-point.m;
    if(!(flags&256)||dot(diff,diff)>=g_1586a30.m[0])at<U32>(e,0x1f8)|=2;
    flags|=256;
    at<I32>(e,0x168)=now();
    old=at<V>(e,0xa0)=point;
}
inline void mark(E* e,bool enabled){
    auto& flags=at<U32>(e,0x1fc);
    if(bool(flags&0x200000)!=enabled){
        flags^=0x200000;
        at<I32>(e,0x158)=now();
        at<U32>(e,0x1f8)|=128;
    }
}
inline void setKind(E* e,U32 value){
    auto& kind=at<U32>(e,0x50);
    if(!value||kind==3||value==kind)return;
    kind=value;
    at<U32>(e,0x1f8)|=16;
    at<I32>(e,0x74)=now();
    if(kind==3)mark(e,true);
}
inline U32 kind(Process* p){
    auto obj=sub_07be670(p);
    return obj?sub_0106270(slot<void*>(obj,0x720)):1;
}
inline void clearLost(E* e){
    at<float>(e,0x4c)=0;
    auto& flags=at<U32>(e,0x1fc);
    if(flags&0x4000){
        flags|=0x8000;
        at<I32>(e,0x164)=now();
    }
    flags&=0xfffebfff;
}
}
