// game/photo-mode declarations. Owner pending9. INFERRED types from call sites.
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

#include "unk/camera.h"
#include "unk/gamelib-script.h"
#include "unk/ndlib-io.h"
#include "unk/assert.h"
#include <string.h>
#include <math.h>
extern void* vt_14a5578[],*vt_14a55c0[],*vt_14a55e8[],*vt_14a5638[],*vt_14a5688[],*vt_14a56d8[],*vt_14a5728[],*vt_14a5778[],*vt_14a57c8[],*vt_14a5818[],*vt_14a5868[];
void sub_00e9700(Unk_FsmStateDesc*,decltype(Unk_FsmStateDesc::create),const char*,I32) __asm__("_Z11sub_00e9700P16Unk_FsmStateDescPFP20Unk_BehaviorFsmStatePKS_PvEPKci");
Character* GetPlayer(I32);

#include "unk/gamelib-tasks.h"
#include "unk/text.h"
#include "unk/nd-frame-state.h"
#include "unk/render.h"
#include "../../shared/corelib/memory/allocator-heap.h"
#include <stdio.h>
void sub_07534c0(void*,Unk_Joypad*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0c7dc10();
extern U8 g_164a780[];

#include "../../shared/corelib/system/platform/thread-ps4.h"
struct ProcessRagdoll;
struct CarryObject;
struct IDrawControl;
Character* sub_0095ba0(Process*);
Character* sub_00ed3e0(Process*);
ProcessRagdoll* sub_0044f60(Process*);
CarryObject* sub_02c1ad0(Process*);
Process* sub_049c950(Process*);
U8 sub_0062b50(I32);
bool sub_0037ca0(Character*,void*,U32,U32);
bool sub_00f3f50(Character*,bool);
void sub_0ad0180(IDrawControl*);
void sub_0ad0260(IDrawControl*);
void sub_0ad0680(IDrawControl*,const IDrawControl*);
extern U8 g_1518510[];
void sub_0036090(void*);
void sub_00360c0(void*);

extern U8 g_15ff120[],g_15dee08[],g_158d680[],g_1a85e50[];
extern const Unk_CameraConfig* const g_1512d68;
bool sub_0610d30(void*);
bool sub_03145e0(const void*);
bool sub_0314600(const void*);
struct Unk_51d420_Obj;
void sub_051d420(Unk_51d420_Obj*);
void sub_07033f0(void*,U32,U32);
struct Unk_RsBlendRef {U8 m_00,pad_01[3]; U32 m_04, m_08; float m_0c; };
void sub_0bdfe50(Unk_RsBlendRef*, const Unk_RsBlendRef*,const Unk_RsBlendRef*,float);
void sub_0bdeb60(I32,void*);
void sub_0bdb7d0(U32,U32,void*,U32,U32*,float);
