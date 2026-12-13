#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/game-player.h"
// Unk_PlayerMoveMode is private to player-move-mode.cpp.
void sub_04728b0(void*, int64_t, uintptr_t, uintptr_t)
    __asm__("_ZN18Unk_PlayerMoveMode8RelocateElmm");
void sub_04fc2a0(PlayerBase*, I64, uintptr_t, uintptr_t);
