#pragma once
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/gamelib-player.h"
#include "unk/player-climb-jumps.h"
#include <math.h>

void* operator new(size_t);
void* operator new(size_t, void*);
void operator delete(void*) noexcept;
void sub_049a220(void*, void*) __asm__("_ZN16Unk_CommonAction5vf_10EPv");
void sub_049a4b0(void*, Character*) __asm__("_ZN16Unk_CommonAction5vf_38EPv");
void sub_05005b0(const void*, Character*, bool);
extern const uintptr_t vt_14bd7c8[];
