#pragma once
#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"

extern U8 g_16472e8;
extern Unk_TypeRecord g_16472f0;
void sub_07e0830(NdGameObject*, U32);
void EnableAsyncUpdate(void*, U32);
I32 sub_07e00e0(Process*, StringId32);
U32 sub_09fb8b0(void*);
const void* sub_09fb8c0(void*, U32);
U32 sub_09fb8e0(void*, U32);
void sub_09f6c30(Unk_AnimDataSub28*, U32, const Locator*);
void sub_09f71b0(Unk_AnimDataSub28*, I32);

bool sub_07ee710(NdMultiAttachable*, Process*, const char*);
void sub_07ee9d0(NdMultiAttachable*);
