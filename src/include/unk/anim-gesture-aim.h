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
#include "unk/anim-angle-bounds.h"
#include <math.h>
extern U8 g_15761d0[];
Unk_Vec2 sub_02779a0(const Bounds312&,const Unk_Vec2&);
Unk_Vec2 sub_0277b30(const Bounds312&,const Unk_Vec2&,const Unk_Vec2&);
bool sub_0277e70(const Bounds312&,const Unk_Vec2&);
Unk_Vec4 sub_0cd19b0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
Unk_Vec4 sub_0cd1ad0(const Unk_Vec4&,const Unk_Vec4&);
