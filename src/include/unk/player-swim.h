// t1ps4/src/game/player/player-swim.cpp TU471. NOT an original header.
// Owner player5. [V] offsets and constants from code. [I] provisional types.
#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/player-jump.h"
#include "unk/script.h"
#include "unk/camera.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"

// [V 0x479070] allocation, [V 0x47baf0] base init, [V 0x47b9f0] cleanup.
// Keep the controller tail opaque pending identification of embedded job variants.
struct alignas(16) Unk_14b7bf0 {
    MoveActionController move;
    uint8_t pad_128[0xc70-0x128];
};
static_assert(sizeof(Unk_14b7bf0) == 0xc70, "swim controller");
Unk_14b7bf0* sub_0479070();

// [V 0x478a20] Swim state factory, [V 0x47b7b0] relocation.
struct Unk_14b7ad0 : Unk_PlayerStateBase {
    bool m_18;
    uint8_t pad_19[7];
    void* m_20;
    ~Unk_14b7ad0() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    void Relocate(I64 delta, uintptr_t lo, uintptr_t hi) override;
    void vf_58() override;
};

// [I 0x47f900] filter result and excluded process.
struct Unk_SwimFilter {
    uint64_t flags, mask;
    Unk_ProcessHandle handle;
    uint64_t end;
};

void* operator new(size_t);
void* operator new(size_t, void*);
extern void* vt_014b7bf0[], *vt_014b7a90[];
extern uint8_t g_15dee08[];
extern uint32_t g_15e0100;
extern Unk_StateRecord g_15e0f58;
const uint8_t* sub_04a0fd0(Character*);
Unk_Vec4 GetIdealAlignFromHeels(Character*);
bool sub_0bebb00(const Unk_TypeRecord*, uint32_t);

#include "unk/player-ladder-jumps.h"
#include "unk/spline.h"

// [V 0x47df00] component constructor in commonactions.cpp
void sub_0498530(void*, uint32_t, float, float, const BoundFrame*, int);
void sub_003c7e0(void*) __asm__("_Z11sub_003c7e0P13Unk_NetAttack"); // [V 0x483540] base teardown


#include "unk/nd-interactable.h"
// [V 0x47b130, 0x47b370] Swim input container, animation control and search.
extern void* vt_014b7b78[], *vt_014b7bc0[], *vt_014b7fd0[], *vt_014b8018[];
void sub_05355a0(void*);
void sub_0537430(void*, Character*, const Unk_Vec4*, float);
void sub_0537550(void*, Character*, const Unk_Vec4*, float);
Process* sub_04e8c10(int32_t);
void sub_04a62c0(Character*);
int32_t sub_07e00e0(Process*, StringId32);


#include "unk/state-script.h"
#include "unk/facts.h"
// [V 0x482440] dialogue and [V 0x47f110] carry animation.
extern float g_1520228;
struct ConversationHandle;
extern ConversationHandle g_16207d0;
extern uint8_t g_1565d90[];
void sub_0016fc0(void*, U32, const FactDictionary*, const ConversationHandle*, void*);
void* sub_07e05f0(Process*);
void sub_0becb40(void**, void*);

extern void* vt_014b9008[], *vt_014b7f60[];
void sub_0c84610(uint32_t);
void sub_0c84640(const char*, ...);
void sub_04811d0(Unk_14b7bf0*);

// [I 0x482980] Turn control at player +0x1e20.
Unk_AnimCtrlInfo00* sub_09f9630(void*);
float sub_0566470(void*, Character*, int, float, float, float);
void sub_05667c0(void*, Character*, float);

// [V 0x480850] breath effect render settings, per-screen blocks of 0x1110.
class RenderSettingProcess;
extern uint8_t g_1a85e50[];
extern void* vt_014b8088[];
void sub_0bdec70(U32, RenderSettingProcess*);
void sub_0bd4360(int32_t, const void*, const void*, uint32_t, void*, float);
U32 sub_0be0080(int32_t);
U32 sub_0be0120(int32_t);
bool sub_0be1350(int);
void sub_003c350(void*, int) __asm__("_Z11sub_003c350P13Unk_NetAttacki");
void sub_003c800(void*, Unk_ProcessHandleRec*, uint32_t) __asm__("_Z11sub_003c800P13Unk_NetAttackP20Unk_ProcessHandleRecj");
void sub_0c84a70(const char*, ...);

#include "unk/ndlib-fx.h"
// [V 0x4789c0] wetness descriptors, same signature as fxmgr.cpp
extern Unk_WetRectLink g_15200f0[11];
void sub_0a35dd0(U8*, const void*, U32, const void*, U32, const void*, U32,
                 const void*, U32, const void*, const void*, U32, const void*,
                 bool, bool, bool, bool, bool);

// [I 0x47a901] SwimMoveAtCurrentVelocity called on the player collision controller.
void SwimMoveAtCurrentVelocity(Unk_NdPlayerCollision*);
extern bool g_1520224;
