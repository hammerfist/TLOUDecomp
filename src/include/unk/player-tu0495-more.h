#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
void sub_04ccd00(Character* player);
void sub_04ccdd0(Character* player, const Unk_Vec4& direction, float scale);
void sub_04ccf20(Unk_Vec4 pos, Character* player, const Unk_Vec4* direction);
void sub_04cd0e0(Process* p, Unk_Vec4 pos, const Unk_Vec4* dir, float strength);
