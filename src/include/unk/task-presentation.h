// game/tasks declarations. Owner pending9. INFERRED types from call sites.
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

#include "unk/gamelib-tasks.h"
#include "unk/level.h"
#include "unk/ndlib-io.h"
#include "unk/save.h"
#include "unk/movie.h"
#include "unk/script.h"
#include "unk/render.h"
#include "unk/loading-screen-state.h"
#include <stdio.h>
extern U8 g_1565b20,g_1a89184[],g_1647990[],g_15eed78[],g_15eed2c[],g_181a770[];
extern Unk_LoadingScreen g_1519a60;
extern Unk_ProcessHandle g_164a9d8,g_164a9e8;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
class SsProcess;
struct Unk_Joypad;
extern void* vt_14c8cd8[],*vt_14c8f10[],*vt_14c9258[],*vt_14c9470[],*vt_14c9688[];
extern U8 g_1820740[];
void sub_0a7d550(void*) __asm__("_ZN7ProcessC2Ev");
void sub_08383b0(void*);
I32 sub_0654080(Process*,void*);
void sub_0655b80(Process*);
void sub_0655e00(Process*);
void sub_0838a40(Process*,Unk_Event*);
void sub_001fbe0();
void sub_049c6d0(I32);
I32 sub_04f4bd0(void*,I32,U32,I32);
void sub_07033f0(void*,U32,U32);
SsProcess* sub_07762f0(Unk_SsManager*,U32,void*,void*,bool,U32,void*);
bool sub_0791870();
void sub_0794650(Unk_LoadRegistry*,const WantLoadInfo*);
bool sub_079bb70(const Level*);
void sub_07a2da0(Unk_LevelMgr*,U32);
Unk_ScriptValue sub_0816a00(int,Unk_ScriptValue*,const void*);
void sub_0833d40(Unk_TaskNodeDef*);
void sub_0a44aa0(Unk_Joypad*,bool,U32);
void sub_0be03b0();
const void* sub_0bc4d50(U32,U32,const void*);
void* LookupPointerOrDefault(U32,void*);
void* product629(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
bool sub_0a7ddf0(const Process*,const I32*);
