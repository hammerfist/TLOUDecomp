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

#include "unk/level.h"
#include "unk/gamelib-tasks.h"
#include "unk/ndlib-io.h"
#include "unk/camera.h"
#include "unk/loading-screen-state.h"
#include <stdio.h>
extern Unk_LoadingScreen g_1519a60;
extern U8 g_181a770[],g_1a89184[],g_1637a78[],g_158d680[],g_1820740[],g_1525f88[];
extern U32 g_180ca80;
extern Unk_Prefetcher g_1525260;
struct Unk_GameHud;
extern Unk_GameHud g_15ff120;
struct Unk_NameSet {
    const char* m_names[128];
    I32 m_count;
    U32 pad_404;
    U64 m_bits[2];
};
const char* sub_0a7f210(const Process*);
void sub_0bc8a70(U32,Unk_ProcessHandleRec*,U32,bool,float,float);
bool sub_030e8b0(void*,U32,U32,U32);
void sub_030ff20(void*);
bool sub_031e110(void*);
int sub_037d320(char*,const char*,...);
bool sub_0610d70(Unk_GameHud*);
void sub_0736d50();
bool sub_078e240();
void sub_078ed70(float*,float*);
void sub_0790f00();
void sub_0791080();
U64 sub_0791770();
void sub_0791780(U32*,U32*);
void sub_0793270(Unk_LoadRegistry*,Unk_NameSet*,bool);
void sub_0793f50(Unk_LoadRegistry*,const Unk_LoadRegionQuery*);
void sub_0794210(Unk_LoadRegistry*,const Unk_WantLoadList*);
bool sub_079a090(const Level*);
const char* sub_07a3600(const Unk_LevelMgr*);
Clock* sub_0a74fc0();
bool sub_0b0a0b0(const void*);
I32 sub_0b0a110(const void*);
bool sub_0bbf1b0(U32);
bool sub_0bc0080();
LevelDef* GetLevelDef(Unk_LevelMgr*,const char*,StringId32);
