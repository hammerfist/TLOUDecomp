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
#include <string.h>
extern void* vt_149b6f8[];
extern void* const g_1512c00;
extern void* const g_1512c10;
Character* sub_0095ba0(Process*);
Unk_SsAnimateSimple* simple325(void*,U32) asm("_ZN24Unk_AnimationControllers25GetScriptControllerSimpleEj");
