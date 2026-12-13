#pragma once
#include "unk/player-stat-manager.h"
#include "unk/script.h"

struct Unk_StatTimeName {
    U32 id;
    const char* name;
    const char* shortName;
};

struct Unk_DcHashTable;
struct Unk_InvRecipe;
struct Unk_InvStore;
const Unk_DcHashTable* sub_06bee00();
const Unk_InvRecipe* sub_045b580(U32);
U32 sub_0089580(const Unk_InvStore*, I32);
U32 sub_0089590(const Unk_InvStore*, I32);
void* sub_045a0d0(U32);
void* sub_045a160(U32);
