#pragma once
#include "unk/player-main.h"
#include "unk/game-weapon.h"
#include "unk/camera.h"
class Unk_FgDrawMgr;
extern Unk_FgDrawMgr g_17a8d00;
void InitForSetModel(Character*);
void sub_046a640(Character*, void*, U64);
#include "unk/msg.h"
#include "unk/gamelib-tasks.h"
#include "unk/game-net.h"
extern U8 g_15e19d5;
void sub_0056c10(Unk_156a488_target*);
void sub_0be03b0();
I32 sub_038ad30(I32, U32*, I32);
void sub_0650350(void*);
void sub_06503d0(void*);
void sub_06508b0(void*, I32);
void sub_0650970(void*, I32);
#include "unk/nd-message-manager.h"
extern U8 g_15eed78[];
extern U8* const g_1512a10;
void sub_06127e0(Unk_GameHud*, void*, void*, float);
void sub_0610dc0(Unk_GameHud*, bool);
void* sub_0541b90(I32);
void* sub_0459a50();
struct Unk_PlayerHands;
Unk_PlayerHands* sub_04c7b70();
void* sub_054ed60();
struct Unk_14bf1c8;
Unk_14bf1c8* sub_057be70();
void* sub_0510da0();
void* sub_04d2e30();
void* sub_0566990();
MoveActionController* sub_044c820();
struct Unk_14ba508;
Unk_14ba508* sub_04ba080();
struct Unk_JumpController;
Unk_JumpController* sub_059e3f0();
struct Unk_14e36d0;
Unk_14e36d0* sub_07eef50();
struct Unk_147b9b8;
Unk_147b9b8* sub_0066cb0();
struct Unk_147b138;
Unk_147b138* sub_005e810();
void* sub_05fc550();
struct Unk_14c4d70;
Unk_14c4d70* sub_05bc210();
struct Unk_FallController;
Unk_FallController* sub_04c1320();
struct Unk_DeathCtrl;
Unk_DeathCtrl* sub_04d8380();
struct Unk_HitCtrl;
Unk_HitCtrl* sub_053f5f0();
struct Unk_14b7bf0;
Unk_14b7bf0* sub_0479070();
struct Unk_14b54b0;
Unk_14b54b0* sub_04486e0();
struct Unk_LedgeDropCtrl;
Unk_LedgeDropCtrl* sub_046f190();
struct Unk_PlayerFace;
Unk_PlayerFace* sub_0521580();
struct Unk_ShimmyCtrl;
Unk_ShimmyCtrl* sub_0455860();
struct Unk_14bde30;
Unk_14bde30* sub_05424b0();
struct Unk_14b8740;
Unk_14b8740* sub_0489fe0();
struct Unk_14bb070;
Unk_14bb070* sub_04c98f0();
struct Unk_CarryController;
Unk_CarryController* sub_043d980();
struct Unk_PushCtrl;
Unk_PushCtrl* sub_04c6d60();
struct Unk_14ba6f0;
Unk_14ba6f0* sub_04ba6b0();
struct Unk_14bb4a0;
Unk_14bb4a0* sub_04d7360();
void* sub_051fb30();
struct Unk_14b52e0;
Unk_14b52e0* sub_0444e80();
struct Unk_14baf48;
Unk_14baf48* sub_04c8870();
void* sub_04d0130();
struct Unk_14bdf58;
Unk_14bdf58* sub_0544630();
void* sub_0514bb0();
MoveActionController* sub_04399a0();
MoveActionController* sub_04db7b0();
MoveActionController* sub_04db8b0();
#include "unk/sfx-process.h"
struct Unk_1568970;
extern Unk_1568970 g_1568970;
// [V] game-player.h declares void, but the jump and strafe-state callers use AL.
bool sub_04a5c90_result(Character*, bool) __asm__("_Z11sub_04a5c90P9Characterb");
void sub_04a62c0(Character*);
extern U8 g_1524d10[];
extern Unk_ProcessHandle g_1579d40;
void ValidateJointCache(void*);
void sub_07ccb40(ProcessPhysRope*, Process*, const Unk_Vec4*, const Unk_Vec4*, bool);
void sub_051fb50();
#include "unk/sce-net.h"
void* operator new(size_t, void*);
// Constructor references for types that are abstract or local to other source files.
void sub_04677c0(Character*) __asm__("_ZN10PlayerBaseC2Ev");
void sub_07edb40(void*) __asm__("_ZN17Unk_LipSyncWeightC1Ev");
void sub_04d4e60(void*) __asm__("_ZN11Unk_04d4e60C1Ev");
void sub_0471aa0(void*) __asm__("_ZN18Unk_PlayerMoveModeC1Ev");
void sub_05a7d50(void*);
void sub_051eaa0(void*);
void sub_0566440(void*);
void sub_057eb70(void*);
void sub_00325d0(void*);
U32 sub_0a0c2a0(const void*);
const void* sub_0a0c330(const void*, U32);
I32 sub_09d4610(const void*);
U32 sub_09d4640(const void*);
bool sub_0057d20(U32);
void sub_00179e0(void*, Process*, void*);
#include "unk/nav.h"
struct Unk_NavQuad906;
void sub_08a8c70(Unk_NavQuad906*, U32, const Unk_NavMesh*);
void sub_08a8d20(Unk_NavQuad906*, const Unk_Vec4*);
float sub_07c2650(float);
I32 sub_00fd1b0(void*);
bool sub_06dfbe0(void*, Character*, U32, float, float);
void sub_0999990(Unk_NetPredictor*, const Locator*, const U32*);
void sub_0477840(Process*);
void sub_07760c0(Unk_SsManager*, const Unk_Vec4*);
void sub_04e0540(Character*);
extern U8 g_15e19cf;
void sub_07e83e0();
extern void* vt_14ba1b8[];
extern I32 g_158a9a4[];
void sub_074dc40(Unk_CameraManager*, bool);
void sub_07c1f20(Character*, I32);
void* sub_02794f0(Character*);
void* sub_07dea90(Process*);
void* sub_09fa7c0(void*);
#include "unk/memory.h"
#include "unk/ndlib-fx.h"
bool sub_04d4ed0(void*) __asm__("_ZN11Unk_04d4e6011sub_04d4ed0Ev");
void sub_07e27c0(NdGameObject*, bool);
namespace PlayerProbe { struct State; }
void sub_04ee370(PlayerProbe::State*, Process*, U32);
void sub_0566820(void*, Character*);
void sub_05a7dc0(void*, float);
void sub_02995d0(U32);
void sub_07dea80(NdGameObject*, void*);
