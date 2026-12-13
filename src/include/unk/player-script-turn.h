#pragma once
#include "unk/game-player.h"

// 0x4939b0 allocates 16 bytes, installs vtable 0x14b8b20 and copies request +0x5c.
struct Unk_ScriptTurn : Unk_14b92e0 {
    explicit Unk_ScriptTurn(float value) : velocity(0), frequency(value) {}
    void vf_18(Character*) override;
    Unk_Vec4 turn(Character*, Unk_Vec4&);
    float velocity;
    float frequency;
};
static_assert(sizeof(Unk_ScriptTurn) == 0x10, "script turn layout");

// Both calls in SsAnimate ignore the return register. This override leaves AL
// untouched, unlike the bool-returning base. Bind the void body to its slot.
void sub_0493f10(Unk_14b89f8*) __asm__("_ZN11Unk_14b89f85vf_70Ev");


#include "unk/gamelib-anim.h"
void sub_04a4120(Character*);
void sub_04a4b50(Character*, I32);
void sub_06fa920(Unk_DoubleApBlend*, Character*);
void sub_06fa6c0(void*, U32, U32, const BoundFrame&, float, float, float, float, U32, U32)
    __asm__("_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb");

#include "unk/feature.h"
class Unk_PlayerMoveMode;
void sub_04724c0(Unk_PlayerMoveMode*, U32);
void sub_0472bc0(Unk_PlayerMoveMode*, bool);
bool sub_0449be0(Character*, const Locator*, float);
void sub_04b0b80(Character*);
bool sub_04b0b90(Character*, bool);
