#pragma once
#include "unk/player-main.h"
#include "unk/game-weapon.h"
#include "unk/camera.h"
U32 sub_06c11b0(void*);
struct Unk_PlayerCurves532 {
    const Unk_PointCurve *elapsed,*speed,*turn;
    float weight,duration,rate;
};
void sub_051fb60(Unk_051fb80*);
float sub_05201d0(const Unk_PlayerCurves532*,float,float,float);
