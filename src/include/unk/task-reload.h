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

#include "unk/game-ai.h"
#include "unk/game-interactable.h"
#include "unk/movie.h"
#include "unk/ndlib-water.h"
void sub_0a79cd0(Unk_ProcessMgr*);
#include "unk/level.h"
#include "unk/camera.h"
extern U8 g_158bf10[],g_158d680[],g_15ff120[],g_1622050[],g_15dee08[],g_15d5d40[],g_16970f0[],g_1a999a0[],g_172e520[],g_15f8988[],g_1622008[],g_164a780[];
struct Unk_HudMessage;
extern Unk_HudMessage g_181dd64;
struct Unk_1622210;
extern Unk_1622210 g_1622210;
extern Unk_MoviePlayer* g_1520720;
SmokeBombList* sub_07c4000();
extern Unk_15198f8 g_15198f8;
struct Unk_NdMessageManager;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
struct Unk_FxWaterMgr;
struct Unk_RippleMgr;
extern Unk_RippleMgr g_1a93220;
struct Unk_1569520;
struct Unk_SerialSaveData;
extern Unk_SerialSaveData g_16107e8;
struct Unk_BodyManager;
extern Unk_BodyManager g_1575558;
struct Unk_NavMeshMgr;
extern Unk_NavMeshMgr* g_1520860;
extern Unk_AnimAlignCache g_1721c50;
struct Unk_1568970;
struct Unk_TaskNode;
void sub_02f4140(void*,I32);
void sub_07b4430();
void sub_0af3300(Unk_HudMessage*);
void ResetFactionStatusMatrix();
void sub_0649ac0();
void sub_0736440();
void sub_070bb00(Unk_1622210*,U32);
void sub_030ff20(void*);
void sub_031bfc0(void*);
void sub_09b9fb0();
void sub_00216a0();
void sub_06ed440();
void sub_007ca90();
void sub_0842020(Unk_NdMessageManager*,bool);
void sub_0831870();
void sub_0775950(Unk_SsManager*);
void sub_03f8340(void*);
void sub_084b400();
void sub_07a2d20(Unk_LevelMgr*,U32,const I32*);
void sub_08cd610(void*,bool);
void sub_0c187e0(Unk_FxWaterMgr*);
void sub_0a345e0(U8*);
void sub_0c12240(Unk_RippleMgr*);
Unk_1569520* sub_004abc0();
void sub_004ac30(Unk_1569520*);
void sub_074da30(decltype(sub_0748060(0)));
void sub_0be03b0();
void sub_008ab50();
void sub_0015060();
void sub_074f850(I32);
void sub_00839e0();
void sub_06d06b0(Unk_SerialSaveData*);
void sub_00d8a60(Unk_BodyManager*);
void sub_06fdfe0();
void sub_089adf0(Unk_NavMeshMgr*);
void sub_0a307a0(Unk_1568970*,U8*);
void sub_0a30870(Unk_1568970*,U32);
Character* GetPlayer(I32);
Unk_TaskNode* sub_0835960(void*,bool);
void sub_049c6d0(I32);
void sub_0bc9f30(U8*,const U8*,U32,void*,float);
void sub_0834390(void*,U32);
void sub_0794cd0(Unk_LoadRegistry*);
void sub_07a2da0(Unk_LevelMgr*,U32);
bool sub_0794e60(Unk_LoadRegistry*,bool);
bool sub_0bc0080();
void sub_0836bb0(Unk_TaskNode*,U32,const I32*);
StringId32 sub_0836450(Unk_TaskNode*);
Unk_ProcessHandle sub_049c760(I32);
