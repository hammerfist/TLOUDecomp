// t1ps4/src/game/player strafe and sprint states, TU 520.
// NOT an original header. Owner player7. [V] tables from constructors.
// [I] The move stick type is private to player-move-stick.cpp.
#pragma once
#include "unk/player-carry-strafe.h"
#include "unk/behavior.h"
#include "unk/ndlib-util.h"


extern void *vt_014bc0d0[], *vt_014bc100[], *vt_014bc180[], *vt_014bc200[], *vt_014bc280[];
extern void *vt_014bc450[], *vt_014bc5b8[], *vt_014bc660[];
void sub_05355a0(void*) __asm__("_ZN11Unk_14bd870C1Ev");
void sub_0537430(void*, Character*, const Unk_Vec4&, float)
    __asm__("_ZN11Unk_14bd8704InitEP9CharacterRK8Unk_Vec4f");
bool sub_0539720(Character*);

#include "unk/player-knocked-down.h"
#include "unk/game-cover.h"
#include "unk/game-ai.h"
extern void* vt_014bc300[];
void sub_049a530(void*, intptr_t, uintptr_t, uintptr_t);

#include "unk/ndlib-io.h"
#include "unk/msg.h"
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad*, U32);

extern uint32_t g_158a9a4[];
extern void *vt_014bc4d0[], *vt_014bc4f8[];
void sub_0445c60(void*, Character*) __asm__("_ZN11Unk_0445c5011sub_0445c60EP9Character");
uint64_t sub_0446050(void*, Character*) __asm__("_ZN11Unk_0445c5011sub_0446050EP9Character");
void sub_02982a0(Process*, const void*, bool, float);
class Unk_14bda88;
class Unk_14bdb10;
class Unk_0539780;
Unk_14bda88* sub_0539660(Unk_14bdb10*, Unk_0539780*);
void sub_0936f40(void*) __asm__("_ZN16Unk_958SphereJob5vf_00Ev");
void sub_05034b0(MoveActionController*);
void sub_0503570(void*, Character*, void*);


#include <math.h>
extern Unk_CameraConfig g_1588b80;
void sub_0445f60(void*, Character*, const Unk_Event*)
    __asm__("_ZN11Unk_0445c5011sub_0445f60EP9CharacterPK9Unk_Event");
bool sub_04b14c0(Character*);
bool sub_04b0ab0(Character*);
bool sub_04b0b10(Character*, bool, float);
bool sub_04b0bf0(Character*);
bool sub_04b0dc0(Character*, const Unk_Vec4&, float);
bool sub_04453f0(Character*);
bool sub_04b0eb0(Character*);
bool sub_04b0e60(Character*, const Unk_Vec4&, float);
bool sub_050d120(Unk_PlayerStateBase*);

class Unk_PlayerMoveMode;
U32 sub_0472b50(Unk_PlayerMoveMode*);
bool sub_0472f10(Unk_PlayerMoveMode*);
void sub_0472bc0(Unk_PlayerMoveMode*, bool);
void sub_0537550(void*, Character*, const Unk_Vec4*, float);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*, StringId32);
Locator sub_0795d20(const EntitySpawner*);
void sub_04fd590(void*, Character*);
bool sub_04fda40(Character*, Unk_Vec4*);

float sub_0bf7940(float*, float, float, float, float);
extern uint8_t g_152027c;
extern void* const g_1512c00;
extern void* const g_1512c10;
bool sub_09c6e60(const AnimLayer*);

bool sub_0473030(Unk_PlayerMoveMode*);
bool sub_04a5c90_result(Character*, bool) __asm__("_Z11sub_04a5c90P9Characterb");
#include "unk/player-heal-state.h"
bool sub_0445f50(void*, Character*) __asm__("_ZN11Unk_0445c5011sub_0445f50EP9Character");
bool sub_04feab0(Unk_PlayerStateBase*);
void sub_04aea40(Character*, const Unk_Vec4*, const Unk_Vec4*, const float*);
void sub_04a6750(Character*, U32);
bool sub_04a5810(Character*);
bool sub_04458c0(Character*);
bool sub_04b0a50(Character*, const Unk_Vec4&, float);
bool sub_04b0d60(Character*, float);
bool sub_0459bc0(Character*, bool);
extern float g_152026c;
const uint8_t* sub_0472930(void*, U32) __asm__("_ZN18Unk_PlayerMoveMode19GetMovementSettingsEj");
#include "unk/assert.h"
extern uint8_t g_15f3cf8;
// 0xd5a50, another copy of the scoped access constructor [V].
// The upstream Unk_NpcManagerAccess2 class is absent on this baseline.
void sub_00d5a50(void*) __asm__("_ZN21Unk_NpcManagerAccess2C1Ev");
Unk_ProcessHandle sub_00d3210(Unk_NpcManager*, Unk_ProcessHandle, float);
void sub_0573e80(void*);
void sub_049a500(void*, Character*);
bool sub_0566910(void*, Character*);
float sub_0566470(void*, Character*, int, float, float, float);
extern const float g_10efbb8;
float sub_050aca0(void*, U32, const Unk_9f99e0_Entry*, const Unk_Vec4*, const Locator*, Unk_Vec4*);
Unk_AnimTrack sub_0588dc0(Character*, U32, Unk_AnimTrack*, void**);
void sub_049a4b0(void*, Character*);
bool sub_0508f50(void*, Character*, const Unk_Vec4*, const float*, float);
const char* sub_09f9990(void*, uint32_t);
bool CheckForCoverShareMove(void*, Character*);
bool CheckForCoverShareEntrance(void*, Character*);
U32 sub_050b180(void*, Character*, const Locator*, const Unk_Vec4*, const Unk_Vec4*, const Unk_Vec4*,
                Process*, bool, U32*, bool*, bool*, Unk_9f99e0_Entry**, bool);
void sub_02323a0(void*, const Unk_Vec4*, const U32*, float, const char*, ...);
bool sub_0506810(void*, Character*);
U32 sub_0471a10(Character*, U32);
struct Unk_DoubleApBlend;
void sub_06fa920(Unk_DoubleApBlend*, Character*);
void sub_06fa6c0(void*, uint32_t, uint32_t, const BoundFrame&, float, float, float, float,
                 uint32_t, uint32_t) __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");
float GetCoverAngle(void*, Character*, BoundFrame*, const uint8_t*, const uint8_t*, bool);
bool sub_0507c40(void*, Character*, const uint8_t*);
void sub_0777390(Unk_SsManager*, StringId32, const Unk_BoxedValue*, const Unk_BoxedValue*,
                 const Unk_BoxedValue*, const Unk_BoxedValue*);
BoundFrame sub_0796fb0(const EntitySpawner*);
void sub_0198a80(void*, Character*, U32, U32, U32, float);
bool sub_050c350(void*, const Unk_Vec4*);
void sub_0509600(void*, Character*, Unk_AnimStateLayer*, void*, void*, const float*, const uint8_t*, float);
void sub_0505880(void*, Character*, Unk_AnimStateLayer*);
void sub_0505ac0(Character*);
void sub_0505ca0(void*, Character*, const float*);
void sub_0508e50(void*, Character*);
void sub_050a910(void*, Character*);
Unk_Vec4 sub_051f0b0(Character*, const Unk_Vec4*);
bool sub_0566740(void*, Character*);
bool sub_04ad6a0(Character*);
void sub_05667c0(void*, Character*, float);
#include "unk/spline.h"
extern void *vt_014bc520[], *vt_014bc590[];
void sub_050c730(MoveActionController*);
bool sub_050c890(MoveActionController*, U32);
void sub_050ca70(MoveActionController*, U32);
Unk_Vec4 sub_0473370(Unk_PlayerMoveMode*, const Unk_Vec4*, const Unk_Vec4*, U32*, bool, bool*, float, float);
bool sub_0c6fcd0(const Unk_Vec4&);
Unk_MoveAction* sub_0534ec0(Character*, const Unk_Vec4*);
void sub_0573fd0(void*, Character*, bool, bool, bool);
