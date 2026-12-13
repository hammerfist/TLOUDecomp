// Player script bindings (t1ps4/src/game/player, TU 537).
// NOT an original header. Owner player9. [V] access or call site, [I] inferred role.
#pragma once
#include "unk/gamelib-script.h"

// [V] Single-byte settings registered at 0x5278e0 and 0x52b600.
extern uint8_t g_15f7800;
extern uint8_t g_16006b2;

// [V] Swim notifications called by 0x525d60..0x525d90 (player-swim.cpp).
void sub_0478be0();
void sub_0478a60();
void sub_0478ee0();
void sub_0478d60();
float sub_0649a80(); // [V] returned in xmm0 at 0x52d780

#include "unk/game-object.h"

// [V] Argument readers (TU 49), by index at 0x523040 and by ID at 0x52a140.
Character* sub_0042ee0(ScriptArgIterator*, int32_t, int);
Character* sub_0042de0(ScriptArgIterator*, int, int);
void sub_0649d20(uint32_t, bool); // [V] 0x523370, low byte stored at 0x649d3f
void sub_04a4120(Character*);
void sub_04a4b50(Character*, I32);
bool sub_04af020(Character*);
void sub_04b2b90(Character*, bool);

// [V] Direct member targets supplied to ScriptSetMoveModeCommon.
class Unk_PlayerMoveMode;
void sub_04724c0(Unk_PlayerMoveMode*, U32);
void sub_0474230(Unk_PlayerMoveMode*, U32);
void sub_0474190(Unk_PlayerMoveMode*, U32);
void sub_04742d0(Unk_PlayerMoveMode*, U32);
void sub_0474730(Unk_PlayerMoveMode*, U32);
void sub_04747d0(Unk_PlayerMoveMode*, U32);
void sub_04744b0(Unk_PlayerMoveMode*, U32);
void sub_0474550(Unk_PlayerMoveMode*, U32);
void sub_0474870(Unk_PlayerMoveMode*, U32);
void sub_0474910(Unk_PlayerMoveMode*, U32);

Unk_ScriptValue ScriptSetMoveModeCommon(StringId32, Character*, uintptr_t);
void sub_04745f0(Unk_PlayerMoveMode*, U32);
void sub_0474410(Unk_PlayerMoveMode*, U32);
void sub_0474370(Unk_PlayerMoveMode*, U32);
void sub_0474690(Unk_PlayerMoveMode*, U32);
void sub_04ad6b0(Character*, float, float);
void sub_04b2bc0(Character*, U32, U32);
void sub_04a6620(Character*, void*);

class Unk_GameHud;
class Unk_AnimStateInstance;
void sub_09e2e60(Unk_AnimStateInstance*, float); // [V] writes phase at +0x158
void sub_0611be0(Unk_GameHud*, I32, I32, I32, I32, I32, const void*, I32, I32, bool);
void sub_07ab9f0(BoundFrame*, const BoundFrame*, Process*, Process*);

struct Unk_9f99e0_Entry;
float sub_09dfb20(const Unk_9f99e0_Entry*, U32, float);

void sub_0bbd5a0(Unk_ScriptValue* argv);
void sub_0317e80(U8*);

struct Unk_FeatureEdgeHit;
bool sub_0496650(void*, const Unk_Vec4*, BoundFrame*, Unk_FeatureEdgeHit*,
                 const Unk_Vec4*, void*, float);


extern U8 g_15f54b8;
Process* sub_07d3b10(void*, StringId32);
void sub_0becb20(BoxedValue*, Unk_ProcessHandle);
