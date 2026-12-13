#pragma once
#include "unk/state-script.h"
void sub_04ba4c0(Unk_AimSettings*);
void sub_04ba5a0(Unk_AimSettings*);
U32 sub_04b0070(const char*, const void*);
void sub_02a5cb0(void*, U32, const BoundFrame*, void*);
float sub_0c6f700();
float sub_1085fb0(float angle, I32 cosine, I32 mode);
#include "unk/game-interactable.h"
#include "unk/ndlib-io.h"
void sub_09ce640(Unk_AnimStateLayer*, const BoundFrame*);
void sub_02f4080(U8*, const Unk_Vec4&);
struct Unk_Float4;
void OverideHorizontalAngularConstraints(Unk_AimSettings*, float, const Unk_Float4&, float);
void OverideVerticalAngularConstraints(Unk_AimSettings*, float, float);
void* sub_07e05f0(Process*);
void sub_04a62c0(Character*);
Unk_Vec4 sub_0573ef0(Character*);
#include <math.h>
