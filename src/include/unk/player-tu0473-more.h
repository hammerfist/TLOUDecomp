#pragma once

#include "unk/game-player.h"
#include "unk/ndphys.h"
float DoMoveProbe(Unk_14b8110* c, Unk_Vec4& pos, Unk_Vec4& delta, Unk_ProbeResult& hit, Unk_ProbeFilter28& filter, Unk_Vec4& corrected, int);
NdGameObject* sub_0485ee0(Unk_NdPlayerCollision* pColl, Unk_Vec4 pos, float radius);
