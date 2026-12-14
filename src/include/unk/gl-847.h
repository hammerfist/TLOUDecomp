// gamelib TU 847. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/gamelib-tasks.h"
#include "unk/assert.h"
struct Unk_DcMap;
U64 sub_0bc4820(const Unk_DcMap*, U32);
U32 StringToStringId(const char*, bool);
struct Edge { U32 id[2]; };
struct Edges { I32 count; Edge* items; };
U32 sub_0833a50(void*, Edges*, U32, Unk_TaskVisitFn, void*, bool);
Unk_TaskNodeDef* sub_0833e40(Unk_TaskNodeDef*);
