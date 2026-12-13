#pragma once
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#include "unk/common-audio.h"
#include "unk/ndphys.h"
#include "unk/state-script.h"
#include "unk/ndlib-util.h"
#include "unk/text.h"
#include "unk/game-interactable.h"

extern U8* const g_1512a10;
const char* sub_038ae20(Unk_NetPlayerTracker*, Unk_NetPlayerTracker*);
bool sub_0612d50(struct Unk_GameHud*, I32, void*, void*, I32, const I32*);
void sub_03eca40(void*, U32);
U32 sub_091c710(const struct Composite939*, I32);

U32 sub_06c0f30(const void*);
U32 sub_008aa00(const void*, U32);
bool sub_038a780(Unk_NetPlayerTracker*);
void sub_038a7e0(Unk_NetPlayerTracker*, bool);
U64 sub_038a010(Unk_NetPlayerTracker*);
void sub_0422ae0(Character*, Unk_NetPlayerTracker*, U32, I32);
