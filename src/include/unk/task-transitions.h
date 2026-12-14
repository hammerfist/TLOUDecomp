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
#include "unk/sfx-process.h"
#include "unk/save.h"
#include "unk/movie.h"
struct Unk_GameHud;
struct Unk_HudMessage;
struct Unk_1568970;
extern Unk_GameHud g_15ff120;
extern Unk_HudMessage g_181dd64;
extern U8 g_1520398[],g_15eed78[];
void sub_0831870();
void sub_049c6d0(I32);
void sub_06490e0(int);
void sub_0652f00(I32);
void sub_0610d20(Unk_GameHud*);
void sub_0a307a0(Unk_1568970*,U8*);
void sub_0a30870(Unk_1568970*,U32);
void sub_0651970(bool);
void sub_04f6490(void*,bool);
void sub_04f9950(void*,void*,bool);
void sub_04f7bb0(void*,U32,U32,U32);
bool sub_04f9770(void*);
void sub_06517a0();
bool sub_04acea0(U32);
const void* sub_0bc4d50(U32,U32,const void*);
void sub_0705bd0(void*,const char*,I32,const char*,I32,I32);
void sub_0649d20(U32,bool);
void sub_0af3270(Unk_HudMessage*,U32,I32);
U32 sub_0648fa0(int,Unk_TaskNode*);
void sub_0652400(bool,U32,bool);
