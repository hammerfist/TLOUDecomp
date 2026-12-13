// t1ps4/src/game/player/jumps, edge filters and target queries (TUs 566, 569).
// NOT an original header. Owner player10. [V] stores at 0x591620..0x592210.
#pragma once
#include "unk/player-jump.h"

extern const uintptr_t vt_14c19b0[], vt_14c19e8[], vt_14c1a20[], vt_14c1a60[];
extern const uintptr_t vt_14c1a98[], vt_14c1ad0[], vt_14c1b08[], vt_14c1b38[];
struct Unk_RenderCamera;
Unk_RenderCamera sub_04af780(int32_t screen, bool adjust); // [V] player.cpp, used by 0x590770
