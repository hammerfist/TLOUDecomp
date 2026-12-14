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

#include "unk/game-ai.h"
extern void* vt_149b5f8[],*vt_149b610[],*vt_149b628[],*vt_149b640[],*vt_149b658[];
Character* sub_0095be0(Process*);
Character* sub_00ed420(Process*);
float sub_00c1270(Character*);
const Process* sub_07be6b0(const Process*);
Unk_Vec4 sub_086b5d0(Character*);
