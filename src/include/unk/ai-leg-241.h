#pragma once
#include "unk/ai-search-coord-235.h"
#include "unk/joint-modifiers.h"
#include "unk/leg-ik.h"
#include "unk/anim-layer.h"

#define LEG_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/leg-modifier.cpp"
extern U8 g_14955c0[],g_1495690[],g_1495760[];
void sub_07bb040(Unk_LegRaycaster*);
void sub_07bb1f0(Unk_LegRaycaster*);
void sub_07bb3c0(Unk_LegRaycaster*);
void sub_07bb580(Unk_LegRaycaster*);
void sub_07bb740(Unk_LegRaycaster*,const Unk_Vec4*,const Unk_Vec4*);
void sub_07bb760(const Unk_LegRaycaster*,Unk_Vec4*,Unk_Vec4*);
void sub_07bb8b0(Unk_LegRaycaster*,bool);
void sub_07bc360(Unk_LegRaycaster*,Character*,bool);
bool sub_07c0330(Character*);
void ctor241(void*,Unk_JointModRecord*) __asm__("_ZN21Unk_JointModifierBaseC2EP18Unk_JointModRecord");
void setCharacter241(Unk_LegRaycaster*,Process*) __asm__("_ZN16Unk_LegRaycaster12SetCharacterEP7Process");

namespace Leg241 {
using namespace Search235;
using Base=Unk_JointModifierBase;
using Inst=Unk_AnimStateInstance;
using Layer=Unk_AnimStateLayer;
using Ray=Unk_LegRaycaster;
struct Feet { U16 flags; V left,right; };
inline Vec transform(const V* m,Vec v){
    return m[0].m*_mm_set1_ps(v[0])+m[1].m*_mm_set1_ps(v[1])+m[2].m*_mm_set1_ps(v[2]);
}
inline Base* make(Process* n,Unk_JointModRecord* record,U8* table,U32 size){
    auto p=(Base*)::operator new(size);
    ctor241(p,record);
    at<U8*>(p,0)=g_14955c0+16;
    at<I32>(p,0x10)=0;
    at<Unk_ProcessHandleRec*>(p,0x30)=n?n->m_pHandle:nullptr;
    at<U32>(p,0x38)=n?n->field_8c:0;
    sub_07bb040((Ray*)((U8*)p+0x40));
    at<I32>(p,0x480)=0;
    at<I32>(p,0x4d0)=0;
    at<U8*>(p,0)=table+16;
    return p;
}
inline void destroy(Base* p){
    at<U8*>(p,0)=g_14955c0+16;
    at<ICollCastJob>(p,0x150).ICollCastJob::~ICollCastJob();
    at<ICollCastJob>(p,0x80).ICollCastJob::~ICollCastJob();
}
inline void relocate(void* obj,int offset,intptr_t delta,uintptr_t lo,uintptr_t hi){
    auto& address=at<uintptr_t>(obj,offset);
    if(address&&address>=lo&&address<hi)address+=delta;
}
inline bool evaluate(Inst* inst,U32 key,void* out){
    return inst->sub_09b6a50(&key,1,(Unk_AnimEvalResult*)out,false,nullptr,true)==1;
}
}
using namespace Leg241;

extern U8 g_1495830[],g_1495868[],g_14958a0[];
float GetProcessDeltaTime();
void* sub_0c81090(size_t,U32);
bool sub_0870fc0(Process*);
bool sub_0867170(Unk_NavCharacter*);
bool sub_0869260(const Unk_NavCharacter*);
namespace Leg241 {
struct Blender {
    U8* table;
    Unk_ProcessHandle owner;
    Blender(U8* vt,Process* p):table(vt+16),owner{p?p->m_pHandle:nullptr,p?p->field_8c:0}{}
};
template<class T> inline T blend(void* blender,const Layer* layer,T init){
    if(!layer)return init;
    auto mix=(T(*)(void*,const T&,const T&,float,float,float))at<void**>(blender,0)[4];
    U32 count=at<U32>(layer,0x4c0);
    for(U32 i=count;i>0;--i){
        auto track=at<Unk_AnimStateInstanceTrack**>(layer,0x4b8)[i-1];
        if(!track)continue;
        T result=init;
        U32 len=at<U16>(track,0x12);
        for(U32 j=len;j>0;--j){
            auto inst=track->sub_09b7380(j-1);
            T value{};
            if(!inst||!slot<bool>(blender,0x18,inst,&value))continue;
            float a=j==len?1.f:at<float>(inst,0x148);
            float b=j==len?1.f:at<float>(inst,0x154);
            result=mix(blender,result,value,b<a?b:a,a,b);
        }
        float x=1,y=1,z=1;
        if(i!=count){
            x=track->sub_09b7760();
            y=track->sub_09b7790();
            z=track->sub_09b77c0();
        }
        init=mix(blender,init,result,x,y,z);
    }
    return init;
}
inline void* legData(Base* p){
    auto n=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(p,0x30));
    return at<void*>(slot<void*>(n,0x308),0x40);
}
struct Heights { float heights[5];bool valid; };
struct Probe {
    U32 flags;
    V pos,normal;
};
struct CachedProbe {
    U8 count;
    V pos,normal,probe;
    I32 frame;
    U32 flags;
    bool fresh;
};
static_assert(sizeof(Probe)==0x30&&sizeof(CachedProbe)==0x50,"probe record sizes");
inline Vec forward241(Vec q){
    return _mm_setr_ps(2*(q[0]*q[2]+q[1]*q[3]),2*(q[1]*q[2]-q[0]*q[3]),1-2*(q[0]*q[0]+q[1]*q[1]),0);
}
inline V local241(const Locator* parent,V world){
    return V(UnkQ_InvRotate(parent->m_rot.m,world.m-parent->m_pos.m));
}
}

I32 sub_07e00e0(Process*,StringId32);

void* sub_09f9630(void*);
