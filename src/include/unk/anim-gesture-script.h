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

#include "unk/gamelib-script.h"
#include "unk/state-script.h"
#include "unk/ndlib-io.h"
extern int g_1647b98;
void wait326(const char*) asm("_Z11sub_07748e0v");
void sub_0bbd5a0(Unk_ScriptValue*);
