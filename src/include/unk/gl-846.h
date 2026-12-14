// gamelib TU 846. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/gamelib-tasks.h"
#include "unk/assert.h"
struct Unk_DcMap;
U64 sub_0bc4820(const Unk_DcMap*, U32);
U32 StringToStringId(const char*, bool);
struct Edge { U32 id[2]; };
struct Edges { I32 count; Edge* items; };
struct Definitions { I32 count; U8 pad[12]; Unk_TaskNodeDef** items; };
struct GraphSymbol { Definitions* defs; Edges* edges; };
struct Traversal {
    Unk_TaskVisitFn fn;
    U32 defId, nodeId;
    void* context;
    bool reverse;
};
using TaskIndex = Unk_HashTable<U32, Unk_TaskNode*>;
void sub_08329b0(TaskIndex*, I32, const char*, U32, const char*);
TaskIndex::Iter sub_08334d0(TaskIndex*, U32, Unk_TaskNode* const*, I32);
U32 sub_0832c50(void*, Edges*, U32, Unk_TaskVisitFn, void*, bool);
bool sub_0833010(void*, U32, void*);
