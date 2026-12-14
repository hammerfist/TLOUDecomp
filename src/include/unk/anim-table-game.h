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

#include "unk/anim-layer.h"
#include <string.h>
extern U8 g_1565d90[];
void sub_0017b10(void*,U32);
void sub_0021a90(U32,U32,U32);
float sub_0a0c2b0(const void*);
const void* sub_0a0c330(const void*,U32);
U32 sub_0a0c410(void*);
void sub_0bedc00(const char*,...);
