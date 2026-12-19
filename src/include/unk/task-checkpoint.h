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

#include "unk/game-tasks.h"
#include "unk/gamelib-tasks.h"
#include "unk/game-chapters.h"
#include "unk/nd-frame-state.h"
#include "unk/save.h"
#include "unk/level.h"
#include "unk/script.h"
#include "unk/assert.h"
#include <string.h>
extern U8 g_15eed78[],g_1566198[],g_158bf10[],g_15dee08[],*g_156abe0;
struct Unk_ActionPackMgr;
extern Unk_ActionPackMgr g_167b580;
struct Unk_1622210;
extern Unk_1622210 g_1622210;
void sub_0c823f0(U32);
U32 sub_04f6c00(void*,bool);
void sub_04f6e10(void*,bool,U32,U32*,I32*);
void ResetStats(void*,I32,U32);
U32 sub_04f4940(void*,U32);
bool sub_04f49d0(void*,I32,U32,bool);
bool sub_031e110(void*);
void sub_0895b80(Unk_ActionPackMgr*,const U32*);
void sub_070d450(Unk_1622210*,U32);
void sub_0021ce0(U32);
void sub_0bcd1a0(const I32*);
void sub_02f40c0(void*,const I32*);
void sub_0403a30(void*);
const void* sub_06bedd0(U32);
const void* sub_0459fc0();
const void* sub_0459fe0();
const void* LookupPointer(U32);
U8 sub_0062b40();
void zone631(void*) __asm__("_ZN8Unk_ZoneC2Ev");
void frame631(void*) __asm__("_ZN10BoundFrameC2Ev");

#include "../../shared/corelib/memory/allocator-heap.h"
struct Unk_BodyManager;
extern Unk_BodyManager g_1575558;
bool sub_0062a30();
void sub_04f9930();
void sub_00d8a60(Unk_BodyManager*);
Character* GetPlayer(I32);
U32 sub_04ab7a0(U32); // 0x4ab7a0 returns 0/1 in eax (callers use the full register)
void sub_0becb40(void**,void*);
Unk_TaskNodeDef* sub_0832f40(Unk_TaskGraph*,Unk_TaskVisitFn,void*,bool);
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
extern void* vt_14c98e8[],*vt_14c9b00[],*vt_14c9b48[],*vt_14c9b90[];
void sub_0a7d550(void*) __asm__("_ZN7ProcessC2Ev");
void sub_0a7d4a0(void*) __asm__("_ZN19Unk_ProcessStateObjD2Ev");
I32 sub_0838190(Process*,void*);
void sub_08383b0(void*);
void sub_0838600(Process*);
void sub_08388c0(Process*);
void sub_08389e0(Process*);
void sub_08389f0(Process*);
void sub_0838cb0(Unk_ProcessStateObj*);
void sub_0839030(Unk_ProcessStateObj*);
void sub_0a7ddc0(Process*);
Unk_ProcessHandle sub_04aac00(I32);
float sub_0a74fe0();
extern float g_1526220;
extern U8 g_15eed2c[],g_15198f8[],g_15ffd10[],g_1565b20,g_158d680[];
I32 sub_04f4bd0(void*,I32,U32,I32);
I32 sub_00727f0(void*) __asm__("_ZN11Unk_15198f811sub_00727f0Ev");
bool sub_0841560(void*,U32);
void sub_0072dd0(void*,float) __asm__("_Z11sub_0072dd0P11Unk_15198f8f");
void sub_0072db0(void*,float) __asm__("_Z11sub_0072db0P11Unk_15198f8f");
bool sub_04ad080(I32);
void sub_031be40(void*,const char*,bool,U32,U32,float,float,float,float);
void sub_031bfc0(void*);

struct Unk_SfxSpawnInfo;
void sub_0702e10(Unk_SfxSpawnInfo*,U32,Unk_ProcessHandle,U32,U32,U32);
void sub_07033f0(void*,U32,U32);
bool sub_0a7ddf0(Process*,I32*);
#include "unk/facts.h"
#include "unk/state-script.h"
extern U8 g_15ff120[],g_15761d0[],g_1643645[];
void sub_0072f20(void*,U32) __asm__("_Z11sub_0072f20P11Unk_15198f8j");
void sub_0610ce0(void*);
void sub_0072ad0(void*) __asm__("_Z11sub_0072ad0P11Unk_15198f8");
void sub_0072890(void*) __asm__("_Z11sub_0072890P11Unk_15198f8");
void sub_0020ba0();
void sub_070bc10(Unk_1622210*);
void sub_0838460(Process*);
void sub_0310140(void*,U32);
void sub_0838d20(Unk_ProcessStateObj*);
FactDictionary* sub_077c310(void*,U32);
void sub_0838c00(Unk_ProcessStateObj*,Unk_Event*);
void sub_0838ff0(Unk_ProcessStateObj*);
void sub_00732c0(void*) __asm__("_Z11sub_00732c0P11Unk_15198f8");
void sub_08390d0(Unk_ProcessStateObj*);
extern void* vt_1476240[];
void sub_003c350(void*,I32) __asm__("_Z11sub_003c350P13Unk_NetAttacki");
void sub_003c800(void*,Unk_ProcessHandleRec*,U32) __asm__("_Z11sub_003c800P13Unk_NetAttackP20Unk_ProcessHandleRecj");
void sub_003c7e0(void*) __asm__("_Z11sub_003c7e0P13Unk_NetAttack");

#include "unk/game-ai.h"
void sub_00c9b30(Unk_NpcManager*,void*);
void sub_00c9c70(Unk_NpcManager*,void*);
void sub_00d50b0(Unk_NpcManager*,void*);
void sub_00d5610(Unk_NpcManager*,void*);
void sub_00d4210(Unk_NpcManager*);
void sub_00d4250(Unk_NpcManager*);
void sub_00da590(Unk_BodyManager*,void*);
void sub_00da730(Unk_BodyManager*,void*) __asm__("_ZN15Unk_BodyManager11sub_00da730EPKh");
void sub_0068450(void*);
void sub_0068510(void*,U32,bool,bool,bool);
void sub_0068810(void*,U32,bool,bool,bool);
bool sub_00692d0(void*,U32);
bool sub_0069310(void*,U32);

U32 sub_04ab770(EntitySpawner*);
Unk_ProcessHandle sub_04ab7e0(I32,Unk_TaskNodeLink*,void*);
Process* sub_00d2690(Unk_NpcManager*,U32);
Character* sub_00fd210(void*,U32);
struct ResolvedLook;
void sub_0bee270(ResolvedLook*);
void setupNpc631(void*,Unk_SpawnInfo_14ed1f0*) __asm__("_ZN12NpcSpawnInfo5SetupEP21Unk_SpawnInfo_14ed1f0");
