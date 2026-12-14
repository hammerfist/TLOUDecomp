#pragma once
#include "unk/ailib.h"
#include "unk/bound-frame.h"

// INFERRED: criterion parameters, score storage and source context from TU 697.
// Only fields read by the two player-specific callbacks are represented.
struct Unk_6d5500Params {
    U8 pad00[0x10];
    U8 field_10;
    U8 pad11[3];
    float field_14, field_18, field_1c;
};
struct Unk_6d5500Scores {
    Unk_PostScoreSet set;
    float values[40];
};
struct Unk_6d5500Context {
    U8 pad00[0x60];
    BoundFrame frame;
    U8 padc0[0x250 - 0xc0];
    U32 flags;
    U8 pad254[12];
    float field_260[4];
    U8 pad270[0x30];
    float field_2a0[4];
    U8 pad2b0[0x658 - 0x2b0];
    float field_658;
};
static_assert(offsetof(Unk_6d5500Context, field_658) == 0x658, "TU697 score value");
static_assert(offsetof(Unk_6d5500Scores, values) == 0x100, "TU697 temporary scores");

// INFERRED: rdx and r8 are not read by either registered callback.
using Unk_6d5500Callback = void(const Unk_6d5500Params*, Unk_6d5500Scores*, void*,
                               const Unk_AiPostSet*, void*, Unk_6d5500Context*);
Unk_6d5500Callback sub_06d5500;
Unk_6d5500Callback sub_06d55c0;
