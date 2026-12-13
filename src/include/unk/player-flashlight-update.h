#pragma once
#include "unk/anim-layer.h"
#include "unk/game-ai.h"
#include "unk/gamelib-script.h"
#include "unk/script.h"
float sub_0bf7870(Unk_SpringTracker*,float,float,float);
extern I32 g_158a9a4[];
// Script records 0xaaa75656 and 0x626c47d3, fields consumed by 0x4faf40.
struct Unk_LightDefaults {
    float radius, fov, ratio;
    U32 pad;
    const float* rgb;
    U8 pad18[0x18];
    float field_30, field_34, field_38;
};
struct Unk_LightOffset {
    const float* xy;
    float fov;
};
