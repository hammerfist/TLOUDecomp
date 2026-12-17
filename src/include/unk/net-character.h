// NOT an original header. Owner net3, game/net/net-character.cpp (TU 408).
// [V] offsets and constants from disassembly. [N] registration names. [I] signatures.
#pragma once

#include "unk/game-net.h"
#include "unk/game-player.h"
#include "unk/joint-modifiers.h"
#include "unk/state-script.h"
#include "unk/script.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include "unk/nd-interactable.h"
#include "unk/game-weapon.h"
#include "unk/ndphys.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"

extern Unk_TypeRecord g_15c21e8;
extern U8 g_15c2338[];
extern U8 g_1520548[];
bool sub_05e18c0(Process*);
void sub_00375a0(Character*);
class ProcessCharacterSyncNew;
void sub_04b9c70(ProcessCharacterSyncNew*, Process*);
Process* sub_0391f40(void*, float*, float*);
void sub_03af610(NetCharacter*);

void sub_03a8300(Character*);
extern void* vt_14b04a8[];
extern void* vt_14b0218[];
extern void* vt_14a26e8[];
extern void* vt_1480540[];
extern void* vt_14b0f28[];
void sub_0468de0(Character*);
void sub_046a570(Character*);
void sub_02d3410(void*) __asm__("_ZN24Unk_MeleeInteractControl11sub_02d3410Ev");
void* sub_04aeeb0(Character*);
const void* sub_0933eb0(U32);
void* sub_07bf280(Character*);
void sub_04677c0(Character*) __asm__("_ZN10PlayerBaseC2Ev");
void sub_07edb40(void*) __asm__("_ZN17Unk_LipSyncWeightC1Ev");
void sub_04d4e60(void*) __asm__("_ZN11Unk_04d4e60C1Ev");
void sub_0407800(void*);
void sub_00954f0(void*);
void sub_038ed60(void*);
void sub_09c7ec0(void*);
void sub_0936f00(Unk_CastJob*);
struct Unk_05afd30;
void sub_05af170(Unk_05afd30*);
void sub_04e0a70(void*);

// Base of the NetCharacter states: Update 0x3ad260 is the slot +0x38 of Active and Script (vtables
// 0x14b0ee0, 0x14b0fe0); NetMove, NetMelee, FrontEnd and net-character-death.cpp's Dead and Ragdoll
// call it from their own Update.  [I] name.
struct Unk_NetCharacterState : Unk_ProcessStateObj
{
    void Update() override;   // 0x3ad260
};

struct NetCharacter_Active : Unk_NetCharacterState
{
    ~NetCharacter_Active() override;
    void Enter() override { sub_07e9990(this); }
};
extern Unk_StateRecord g_15c2278;

struct NetCharacter_Idle : Unk_ProcessStateObj
{
    ~NetCharacter_Idle() override;
    void Enter() override;
    void Update() override;
    I32 field_18;
    bool sent;
};
extern Unk_StateRecord g_15c2298;

struct NetCharacter_NetMove : Unk_NetCharacterState
{
    ~NetCharacter_NetMove() override;
    void Enter() override;
    void Update() override;
};
extern Unk_StateRecord g_15c22b8;

struct NetCharacter_Script : Unk_NetCharacterState
{
    ~NetCharacter_Script() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
};
extern Unk_StateRecord g_15c22d8;

struct NetCharacter_NetMelee : Unk_NetCharacterState
{
    ~NetCharacter_NetMelee() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    U8 field_18[8];
};
extern Unk_StateRecord g_15c22f8;

struct NetCharacter_FrontEnd : Unk_NetCharacterState
{
    ~NetCharacter_FrontEnd() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    U8 field_18[8];
};
extern Unk_StateRecord g_15c2318;

inline void* operator new(size_t, void* p) noexcept { return p; }
void sub_07ada70(void*) __asm__("_ZN17NdInteractControlC2Ev");
void sub_03ace20(Process*);

AnimLayer* sub_09fa650(void*, U32);
void sub_0390650(void*, I32*, float*);
void sub_03d9990(U32);
Character* GetPlayer(I32);
void sub_03aecc0(Unk_ProcessStateObj*);

extern U8 g_1524d10[];
void sub_09de680(void*);
void sub_04e0ab0(void*, Character*, const Unk_Vec4*, float);
U32 sub_0389890(Unk_NetPlayerTracker*);
bool sub_0391c90(void*, Unk_Vec4*);
void sub_03a9a90(Character*);
void* sub_03adf80(void*, Process*);
Locator sub_046cf40(PlayerBase*, U32) __asm__("_ZN10PlayerBase6vf_258Emm");

void sub_05afe30(Unk_05afd30*, Process*);
void sub_05b0310(Unk_05afd30*, Process*);
bool sub_0418770(void*);
bool sub_05d4840(Process*, Character*);

bool sub_03919c0(void*, BoundFrame*, float*);
bool sub_0c74440(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
void sub_038f370(void*, I64, uintptr_t, uintptr_t);
void sub_05afd50(Unk_05afd30*, I64, uintptr_t, uintptr_t);
void sub_09e67b0(Unk_AnimStateLayer*, const Locator*, float, Locator*);
extern U8 g_181a770[];

U32 sub_09f8fa0(void*, U32);
void sub_09f8b50(void*, U32, const Unk_AnimStateLayerParams*);
void sub_09f8f30(void*);
U32 sub_09f9160(void*, U32);
void sub_09f8c60(void*, U32, U32, U32);
void sub_09f8d80(void*, U32, U32, U32);
void sub_09f8ea0(void*, U32, U32, U32);
AnimLayer* sub_09fa580(void*, U32, void*);
void sub_091dc40(Unk_CompositeBodyData*, U32);
void sub_091e040(Unk_CompositeBodyData*, U32);
void sub_091e0f0(Unk_CompositeBodyData*, bool);
void sub_07deaa0(NdGameObject*, const Unk_Vec4*);

void sub_0c6f8e0(U32);
void sub_0095410(void*, const char*, U32, U32, U32, U32, Process*, U32);
void* sub_03a8f10(void*, const void*);
void sub_03a92d0(NdGameObject*);
extern void* g_167b450;
void sub_07e27c0(NdGameObject*, bool);
void sub_07fde00(Unk_07fde00*, U32, bool);
bool sub_04d4ed0(void*) __asm__("_ZN11Unk_04d4e6011sub_04d4ed0Ev");
class Unk_NetCharacterReaction;
class Unk_NetFireAnimationBase;
class Unk_NetDeathAnimationBase;
class Unk_NetProbes;
Unk_NetCharacterReaction* sub_0394530();
SsAnimate* sub_0411f50(Process*);
Unk_NetFireAnimationBase* sub_038b010();
Unk_NetDeathAnimationBase* sub_0402520();
Unk_NetProbes* sub_04058c0();
void sub_0c84ff0(U32, int);
class Unk_WeaponGripModifier;
Unk_WeaponGripModifier* sub_0209a80(Process*, Unk_JointModRecord*);
void* sub_0204eb0(Process*, Unk_JointModRecord*);
void sub_05af3d0(Unk_05afd30*, Process*);
void sub_05c1c90(void*) __asm__("_ZN16Unk_MeleeHistory4InitEv");
void* sub_03f2950(void*);
void* sub_03f2a10(void*, void*);
void sub_0414650(void*, U32);
U32 sub_02d3780(void*, Process*) __asm__("_ZN25Unk_MeleeInteractControl26vf_108EP7Process");

void* sub_07e05f0(Process*);
bool sub_0a053b0(void*, void*, U32);
class IDrawControl;
void sub_0ad0180(IDrawControl*);
void sub_0ad0260(IDrawControl*);
bool sub_0037ca0(Character*, void*, U32, U32);
bool sub_0391d60(void*, U8*, U32*, U32*, U32*, U32*);

void sub_0392ca0(void*, Character*);
bool sub_0391e70(void*, void*);
void sub_04d5030(void*, Character*) __asm__("_ZN11Unk_04d4e606UpdateEP9Character");
void sub_04d5930(void*, Character*) __asm__("_ZN11Unk_04d4e6011sub_04d5930EP9Character");
void sub_07fe1f0(Unk_07fde00*, const float*, void*, U32, float);
float sub_0c6fd60(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
void sub_05c1ee0();
extern float g_1526220;

struct Unk_GoParamRequest;
void sub_07e4700(Unk_GoParamRequest*, NdGameObject*);
bool sub_0391700(void*, BoundFrame*, bool);
bool sub_07c0240(Character*);
void sub_07c0960(Character*, Unk_Vec4*, Unk_Vec4*, U64*, float*);
void sub_09e6720(Unk_AnimStateLayer*, const Locator*, Locator*, float);
void sub_03aa6e0(Process*);
void sub_03aa890(Process*);

struct Unk_LevelMgr;
EntitySpawner* sub_07a0730(const Unk_LevelMgr*, StringId32);
U32 sub_03eb320(void*, U32);
U32 sub_06c0f30(const void*);
bool sub_0bebb00(const Unk_TypeRecord*, U32);
