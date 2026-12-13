// t1ps4/src/game/player/jumps: vault movement and animation (TU 573).
// NOT an original header. Owner player10. [V] addresses, [I] inferred roles.
#pragma once
#include "unk/player-jump.h"
#include "unk/player-ladder-jumps.h"
#include "unk/anim-layer.h"

extern const uintptr_t vt_14c3ae8[], vt_14c3cd0[], vt_14c41c8[];
extern const uintptr_t vt_14c3eb8[], vt_14c3f28[], vt_14c3f98[], vt_14c4008[], vt_14c4078[];
extern const uintptr_t vt_14c40e8[], vt_14c4158[];
extern Unk_PlayerJump *g_15f7c40, *g_15f7c48;
extern uint32_t g_15f7c38;

// [V 0x5a1820] two anim entries, end frame of first vs frame zero of second.
bool sub_09de240(Unk_AnimSkelInfo*, const Unk_9f99e0_Entry*, const Unk_9f99e0_Entry*, float, float);
void sub_04f9e30(Unk_PlayerAnimRequest*, uint32_t, uint32_t);
void sub_0498070(void*, uint32_t, const BoundFrame*)
    __asm__("_ZN34PlayerUpdateRequestAliasUntilTakenC2EjPK10BoundFrame");
