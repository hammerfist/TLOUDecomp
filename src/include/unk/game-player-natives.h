#pragma once
// Player-facing natives in game/script-funcs.cpp (TU 89).
// Reconstructed declarations, owner pnext. Field roles inferred from call sites.
#include "unk/gamelib-script.h"
#include "unk/game-player.h"
#include "unk/game-net.h"
#include "unk/ndlib-io.h"
#include "unk/sfx-process.h"

extern U8 g_15e19d5, g_160fa14;
extern U8* g_156abe0;
Character* GetPlayer(I32 index);
void sub_04ad2c0(Character*);
Character* sub_0042de0(ScriptArgIterator*,int,int);
int sub_08147f0(int);
I32 sub_0817b80(ScriptArgIterator*,StringId32,const BoundFrame*,bool,bool);
void sub_0069020(void*,U32,bool,bool,bool);
void sub_0069bc0(void*,U32);
void sub_006a060(void*);
void sub_006a120(void*);
void sub_0068470(void*,U32);
void sub_0069a00(void*,U32);
void sub_0069bf0(void*,U32,bool,U32);

namespace Unk_PlayerNatives {
template<typename T> inline T& at(void* p,int offset) {
    return *(T*)((U8*)p+offset);
}
template<typename R,typename... A> inline R slot(void* p,int offset,A... args) {
    auto fn=at<R(*)(void*,A...)>(*(void**)p,offset);
    return fn(p,args...);
}
inline BoundFrame& frame(void* p) { return at<BoundFrame>(p,0xd0); }
inline void timed(U8* dst,U32 key,U8 initial,U8 value,I32 duration) {
    sub_0bcb980(dst,&initial);
    // Q14: value and duration are stored after the first call, as in the image (0x77aca).
    U8 v=value;
    I32 d=duration;
    sub_0bca420(key,dst,&v,100,&d,1.0f);
}
inline Unk_ScriptValue spawn(ScriptArgIterator& it,bool wait) {
    U32 id=it.NextStringId(g_1520710,g_1520714);
    bool clear=it.sub_08119d0(false,g_1520714);
    EntitySpawner* spawner=id ? sub_07a0730(g_1524a70.field_48,id) : nullptr;
    alignas(16) U8 storage[sizeof(BoundFrame)];
    auto* f=(BoundFrame*)storage;
    sub_0a7b8e0(f);
    if (spawner) *f=sub_0796fb0(spawner);
    if (auto* p=GetPlayer(0)) {
        auto pos=f->GetLocatorWs().m_pos;
        __m128 d=_mm_sub_ps(pos.m,frame(p).GetLocatorWs().m_pos.m);
        Unk_Vec4 dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0));
        Unk_Vec4 up=_mm_setr_ps(0,1,0,0);
        f->sub_0a7c0a0(sub_0c6e230(dir,up,true));
    }
    return Unk_SV((U32)sub_0817b80(&it,id,f,wait,clear));
}
inline void drawFlag(ScriptArgIterator& it,U32 mask) {
    Process* p=it.sub_0812890(g_1520710,g_1520714);
    bool enabled=it.sub_08119d0(true,g_1520714);
    if (p && sub_07e0050(p)) {
        void* draw=sub_07e0050(p);
        if (enabled) sub_0ad09c0(draw,mask);
        else sub_0ad0930(draw,mask);
    }
}
}

#include "unk/game-trophy.h"
#include "unk/game-interactable.h"
#include "unk/render.h"
#include "unk/ndlib-util.h"

extern U8 g_157dc29;
void sub_04aa790(Character*);
void sub_04aa990(Character*);
void* sub_0041280(Process*);
float sub_04d1110(I32,U32,I32,float,float);
float sub_04d1390(I32,Unk_AnimStateSnapshot*,const Unk_AnimStateDesc*,I32,float,float);
float sub_0081af0(Unk_AnimStateSnapshot*,U32,float,float,float,float);

namespace Unk_PlayerNatives {
inline Unk_BoxedValue message(Process* p,U32 id) {
    Unk_BoxedValue result, args[4];
    for (auto& arg:args) { arg.m_value=0; arg.m_type=0; }
    sub_0a71ca0(&result,nullptr,0,id,p->m_pHandle,p->field_8c,args,args+1,args+2,args+3);
    return result;
}
}
// nd-prop-control.cpp defines its class privately. Use its const member ABI.
I32 sub_07a96d0_index(const void*,U32) __asm__("_ZNK15Unk_PropControl11sub_07a96d0Ej");
