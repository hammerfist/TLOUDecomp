#pragma once

// TU 985, inferred from the MoveLegIkNew jobs. [V] offsets from 0x964820 through 0x964d50.
#include "unk/leg-ik.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"
#include "unk/job.h"

struct Unk_14e9008
{
    void** table;
    Unk_LegIkChain* leg[2];
    float blend;
    U32 pad_1c;
    Unk_JobHandle* job;
    bool planted[2];
    U8 pad_2a[2];
    float height[2];             // +0x2c [I] negative when inactive
    float countdown[2];          // +0x34 [V 0x9634e1, 0x963561]
    U8 pad_3c[4];
    BoundFrame frame[2];         // +0x40
    BoundFrame previous[2];      // +0x100
    Unk_IkGroundModel ground[2]; // +0x1c0
    Locator local[2];            // +0xac0
    Locator secondary[2];        // +0xb00
    Unk_Vec4 point[2];           // +0xb40
    bool valid[2];               // +0xb60
    U8 pad_b62[14];
    Unk_Vec4 input[2];           // +0xb70
    I32 selected;                // +0xb90

    Unk_Vec4 target[2];          // +0xba0 [V 0x962030]

    Unk_14e9008();
};
static_assert(offsetof(Unk_14e9008, selected) == 0xb90, "foot index");

extern void* vt_014e9008[];
extern U32 g_16e3280[2], g_16e3288[2], g_16e3290[2];
extern Unk_JobNameRecord g_16e3298, g_16e32b0;

void sub_0966c20(Unk_IkGroundModel*, const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
void sub_09631f0(Unk_14e9008*, void*, bool, Locator&, Locator&);
void MoveLegIkNewFindGroundJob(uint64_t);
void MoveLegIkNewUpdateFeetPlantedJob(uint64_t);

#include "unk/game-object.h"
#include "unk/ndphys.h"
void sub_0929fd0(Unk_CastJob*, const Unk_CastProbe90*, U32, const Unk_ProbeFilter28*, U32, I32);
U32 sub_092a090(Unk_CastJob*, Unk_CastProbe90*, U32);


void sub_0962030(Unk_14e9008*, void*, Unk_14e36d0*, Unk_Vec4&, U32, const Unk_Vec4&, float);
Unk_Vec4 sub_0962950(Unk_14e9008*, const Unk_Vec4&, const Unk_Vec4&);
I32 sub_07e00e0(Process*, StringId32);


#include "unk/anim-layer.h"
#include "unk/msg.h"
void* operator new[](size_t);
extern U8 g_1520abc;
void sub_0963e60(Unk_14e9008*, Unk_AnimStateSnapshot*, const Locator&, const BoundFrame&,
                 const void*, Unk_AnimEvalKey*, const void*, const Unk_Binding&, float, float);


#include "unk/cutscene.h"

void* sub_0a0ccd0(void*, U32);
U32 sub_0a0c410(void*);
float sub_0a0c2b0(const void*);
const void* sub_0a0c330(const void*, U32);
