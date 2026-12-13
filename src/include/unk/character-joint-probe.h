#pragma once
#include "unk/game-object.h"
#include "unk/ndphys.h"
#include "unk/anim-layer.h"

struct Unk_JointProbe
{
    Unk_Vec4 previous;
    I32 index;
    float radius;
    float strength;
};

struct Unk_JointProbeSet
{
    U32 count;
    Unk_JointProbe joints[12];   // +0x10 [V] stride 0x20, capacity checked by AddJoint
    float strength[12];          // +0x190 [V] indexed by submitted probe
    U8 storage[0xd0];            // +0x1c0 [V] sphere cast job
    Unk_CastJob* Job() { return (Unk_CastJob*)storage; }
};
static_assert(sizeof(Unk_JointProbeSet) == 0x290, "Character +0x470 allocation");
