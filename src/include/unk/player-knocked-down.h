// t1ps4/src/game/player knockdown and revive states, TU 505.
// NOT an original header. Owner player7. [V] vtable stores at factories
// and destructor entries. [I] event and timer signatures from tail calls.
#pragma once
#include "unk/player-carry-strafe.h"
#include "unk/game-net.h"

extern void *vt_014bb8f8[], *vt_014bb9a0[], *vt_014bba48[], *vt_014bbb38[];
extern void *vt_014e3a80[], *vt_014bbbe0[];
bool sub_04e0de0(void*);
inline void sub_054e610(void* state,void* event)
{
    static_cast<Unk_PlayerStateBase*>(state)->Unk_PlayerStateBase::OnEvent(static_cast<Unk_Event*>(event));
}

void* sub_03f2950(void*);
void* sub_03f2a10(void*, void*);
void sub_0414650(void*, uint32_t);
void sub_0414680(void*);
void sub_0414810(void*);
void sub_0415820(void*, uint32_t, bool);   // [V] low byte stored as is, 0x415893
void sub_04e0ab0(void*, Character*, const Unk_Vec4*, float);

#include "unk/ndphys.h"
#include "unk/camera.h"
#include "unk/game-ai.h"
#include "unk/common-audio.h"
extern void* vt_014bba88[];
void sub_04e0a70(void*);
void sub_053d9b0(void*, NetCharacter*, Unk_NetAttack*, bool);
const U32* sub_053f170(void*, Unk_NetAttack*, U32);
void sub_0936f00(void*) __asm__("_ZN16Unk_958SphereJobC1Ev");
#include "unk/player-fall.h"

#include "unk/nd-message-manager.h"
#include <string.h>
struct Unk_JoypadCommand;
const Unk_JoypadCommand* sub_07be4b0(Unk_PlayerJoypad*, uint32_t);
void sub_04dec30(void*);
Unk_SimpleProbe* sub_04deb00(Unk_SimpleProbe*, const Unk_ProcessHandle*, Character*);

namespace player_down {
// [V] 0x4dc040 and 0x50ce10 each copy the boolean, eleven indeterminate
// bytes from the stack and the 32-bit discriminator. Preserve that padding.
inline void reply(void* event, bool value)
{
    struct Result { bool value; unsigned char padding[11]; uint32_t type; } result;
    result.value = value;
    result.type = 1;
    memcpy((uint8_t*)event + 0x18, &result, sizeof(result));
}
}


void sub_0438130(Unk_NetPlayerTracker*, const void*, U32, I32);
float sub_04151c0(void*);
float sub_0414df0(void*);
bool sub_0414dd0(void*);
bool sub_0415070(void*);
bool sub_0415140(void*);
void sub_0414900(void*, Character*);
float sub_0389520(float, float);
float sub_0414cb0(void*, uint32_t, float (*)(float, float), float);
void sub_04de750(MoveActionController*);
