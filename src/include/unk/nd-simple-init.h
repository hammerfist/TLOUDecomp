#pragma once
#include "unk/level.h"
#include "unk/ndphys.h"
#include "unk/assert.h"

struct Unk_NdGameObject;
void sub_0bee180(Unk_NdGameObject*);
void InitPlatformControl(NdGameObject*, bool, bool, U32);
void sub_07e7520(NdGameObject*);
void sub_07e27c0(NdGameObject*, bool);
void sub_09133b0(void*);
void sub_091deb0(Unk_CompositeBodyData*, U32);
void sub_0921780(Unk_CompositeBodyData*, bool);
void sub_0921840(Unk_CompositeBodyData*, bool);
void sub_0922520(Unk_CompositeBodyData*, bool, I32);
void sub_0922620(Unk_CompositeBodyData*, bool, I32);
void sub_091dc00(Unk_CompositeBodyData*, void*);
void sub_0909880(RigidBody*);
void sub_0904800(RigidBody*, bool);
void sub_08e1c00(const RigidBody*);
bool sub_08a0420(const EntitySpawner*);
void* operator new[](size_t);
