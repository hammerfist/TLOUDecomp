// game/anim declarations. Owner pending9. INFERRED types from call sites.
#pragma once
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
namespace {
template<class T> T& at(void* p,int off) {return *(T*)((U8*)p+off);}
template<class R,class... Args> R vf(void* p,int off,Args... args) {
    return (*(R(***)(void*,Args...))p)[off/8](p,args...);
}
}

#include "unk/game-anim.h"
#include "unk/state-script.h"
#include "unk/anim-angle-bounds.h"
extern void* vt_149b310[];
extern void* const g_1512c00;
extern void* const g_1512c10;
void sub_027d3e0(void*,const Unk_Vec4&);
void sub_027d420(void*,Process*);
void sub_027d4f0(void*,Process*);
void sub_027d790(void*,Process*);
void sub_027da30(void*);
void sub_027da60(void*);
Unk_Vec2 sub_027da90(void*,const Unk_Vec4*,const Unk_Vec4*,const Unk_GestureAngleLimits*,const Locator*,const Locator*,bool,float,float,float,float,float);
U32 sub_0be8610(U32,const char*,bool);
void sub_09f8b50(void*,U32,const Unk_AnimStateLayerParams*);
AnimLayer* sub_09f9f40(void*,U32);
void sub_09e2e60(Unk_AnimStateInstance*,float);
