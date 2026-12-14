// Private declarations and opaque object views, TU 96.
#pragma once
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/game-weapon.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/state-script.h"
#include "unk/render.h"

extern void* vt_147dc18[],*vt_1494b70[];
struct Unk_01b0d50;
void sub_01b0d50(Unk_01b0d50*);
void sub_020a550(Unk_AiEntity*);
void sub_01d26f0(void*) __asm__("_ZN17Unk_ShootingLogicC2Ev");
void sub_07dc050(void*) __asm__("_ZN12NdGameObjectC2Ev");
const Unk_AiWeaponSkill* sub_01a8ea0(U32);
bool sub_01a8f30(U32);
void DisableAsyncUpdate(void*,U32);
const char* sub_0c86840(const I32*);
void sub_0776d40(Unk_SsManager*,const char*,...);

namespace Phantom96 {
template<class T> inline T& at(void* p,int offset) {return *(T*)((U8*)p+offset);}
template<class R,class... Args> inline R slot(void* p,int offset,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[offset/8])(p,args...);
}
inline Unk_AiEntity* target(ProcessPhantomShooter* p) {return &at<Unk_AiEntity>(p,0x510);}
inline Process* from(void* p,int offset) {
    auto& h=at<Unk_ProcessHandle>(p,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
}

#include "unk/gamelib-script.h"
void setHitBody96(Unk_Ray*,const RigidBody*) __asm__("_ZN7Unk_Ray10SetHitBodyEPK9RigidBody");
