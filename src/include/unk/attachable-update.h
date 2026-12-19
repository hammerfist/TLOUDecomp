#pragma once
#include "unk/attach-index.h"   // g_115ae20
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"
#include "unk/gamelib-script.h"
#include "unk/anim-layer.h"
#include "unk/ndphys.h"
#include "unk/state-script.h"
#include "unk/script.h"

bool IsAsyncUpdateEnabled(void*, U32);
U32 sub_07e1ad0(NdGameObject*, bool);
void sub_09d0710(float, void*);

#include "unk/assert.h"
const U8* sub_0a74fc0();
I32 sub_07e00e0(Process*, StringId32);
bool sub_0c6e5d0(const Unk_Vec4&);
struct Unk_CollisionRes* sub_07e4900(NdGameObject*);
struct Composite939;
void sub_091dc00(Composite939*, void*);
U32 sub_091e340(const Composite939*, U32);
void sub_091e140(Composite939*, I32);
void sub_091dd60(void*, U32);
void sub_0ad0350(void*, I32);
float GetProcessDeltaTime();

struct IDrawControl;
void sub_0ad0590(IDrawControl*, const IDrawControl*);
void sub_0ad0680(IDrawControl*, const IDrawControl*);
void sub_0ad0830(IDrawControl*, const IDrawControl*);
void sub_07deaa0(NdGameObject*, const Unk_Vec4*);
void sub_0a7f2f0(Process*, const char*, ...);
Unk_Vec4 sub_07e5a40(NdGameObject*);
U32 sub_092a090(Unk_CastJob*, Unk_CastProbe90*, U32);
void sub_0929e30(Unk_CastJob*, const Unk_Vec4*, const Unk_Vec4*, const Unk_ProbeFilter28*, U32, I32);
