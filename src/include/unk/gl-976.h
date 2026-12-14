// gamelib TU 976. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/level.h"
#define LOADER_PATH "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/cutscene/nd-cutscene-loader.cpp"
struct ActorOverrides {
    I32 count;
    struct Entry { U32 actor; const char* name; U32 id; } *entries;
};
struct ActorDependencyTable {
    struct Row { U32 id; U8** data; U32 count; } *rows;
    U32 count;
};
void* sub_0bee120(U32);
const void* LookupPointer(U32);
const WantLoadInfo* sub_0794840(const Unk_LoadRegistry*, U32);
