#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/camera.h"
#include "unk/game-weapon.h"
#include "unk/game-interactable.h"
#include "unk/render.h"
#include "unk/memory.h"
#include "unk/assert.h"
#include "unk/msg.h"
struct Clock;
Clock* sub_0a74fc0();
float sub_04b1c80(Character*);
float sub_0bf8320(float*, float, float, float, float, float);
extern U8 g_15f5481;

// [V] 0x56b778 passes packed x/y from +0xb8. 0x522620 reads both lanes.
// The shared game-player.h interface still names a scalar, so preserve the
// existing factory return type and use this view within TU 535 only.
class Unk_535Recoil {
public:
    virtual void Update(Character*, Unk_Vec2f) = 0;
    virtual void Reset() = 0;
    virtual float vf_10() = 0;
    virtual float vf_18() = 0;
    virtual float vf_20() = 0;
    virtual float vf_28() = 0;
    virtual void vf_30() = 0;
};
