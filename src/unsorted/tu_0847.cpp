// TU 847, 0x833650 to 0x833fde, 10 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-847.h"

using Def = Unk_TaskNodeDef;
using Node = Unk_TaskNode;
using Ref = Unk_TaskLevelRef;

static Edges* local(Def* d) { return *(Edges**)d->pad_28; }
static Edges* graph(Def* d) { return *(Edges**)((U8*)d->m_pGraph->m_pSymbol + 8); }
static U32 boundary(bool reverse) { return reverse ? 0xb02f292d : 0x9cab8bc3; }

// @func 0x00833650
Node* sub_0833650(void* owner, U32 id)
{
    return (Node*)sub_0bc4820((const Unk_DcMap*)((Def*)owner)->field_20, id);
}

// @func 0x00833660
void sub_0833660(Def* d, U32 id, Unk_TaskDefVisitFn fn, void* context, bool reverse)
{
    Edges* links = graph(d);
    for (I32 i = 0; i < links->count; ++i) {
        Edge edge = links->items[i];
        if (edge.id[reverse] != id)
            continue;
        U32 next = edge.id[!reverse];
        if (Def* target = sub_0832ba0(d->m_pGraph, next)) {
            if (!fn(target, context))
                return;
        } else {
            // An unresolved task redirects the walk to the new key.
            id = next;
            links = graph(d);
            i = -1;
        }
    }
}

struct Walk { Unk_TaskNodeVisitFn fn; void* context; bool reverse; };
static bool crossTask(Def* d, void* user)
{
    Walk& w = *(Walk*)user;
    sub_0833780(d, boundary(w.reverse), w.fn, w.context, w.reverse);
    return true;
}

// @func 0x00833780
void sub_0833780(Def* d, U32 id, Unk_TaskNodeVisitFn fn, void* context, bool reverse)
{
    Edges* links = local(d);
    for (I32 i = 0; i < links->count; ++i) {
        Edge edge = links->items[i];
        if (edge.id[reverse] != id)
            continue;
        U32 next = edge.id[!reverse];
        if (next == boundary(false) || next == boundary(true)) {
            Walk w = {fn, context, reverse};
            sub_0833660(d, d->m_id, crossTask, &w, reverse);
        } else if (Node* n = sub_0833650(d, next)) {
            if (!fn(n, context))
                return;
        }
    }
}

// @func 0x00833a00
void sub_0833a00(Def* d, Unk_TaskNodeVisitFn fn, void* context, bool reverse)
{
    sub_0833780(d, boundary(reverse), fn, context, reverse);
}

// @func 0x00833a30
U32 sub_0833a30(Def* d, U32 id, Unk_TaskVisitFn fn, void* context, bool reverse)
{
    return sub_0833a50(d, local(d), id, fn, context, reverse);
}
// TaskGraphTraverse [assert string]. Stack holds pending keys, visited holds popped keys.

// @func 0x00833a50
U32 sub_0833a50(void* owner, Edges* links, U32 id, Unk_TaskVisitFn fn, void* context, bool reverse)
{
    U32 stack[64], visited[1024];
    I32 depth = 1, count = 0;
    U32 start = StringToStringId("%start", true);
    U32 end = StringToStringId("%end", true);
    stack[0] = id;
    while (depth) {
        U32 current = stack[--depth];
        if (current == (reverse ? start : end))
            continue;
        if (count < 1024)
            visited[count++] = current;
        if (current != start && current != end && !fn(owner, current, context))
            return current;
        for (I32 i = links->count - 1; i >= 0; --i) {
            Edge edge = links->items[i];
            if (edge.id[reverse] != current)
                continue;
            U32 next = edge.id[!reverse];
            I32 j = 0;
            while (j < count && visited[j] != next)
                ++j;
            if (j != count)
                continue;
            RECON_ASSERT(depth < 64, "curStackDepth < kMaxStackDepth",
                         ".\\gamelib/tasks/graph-traversal.inl", "TaskGraphTraverse", 0x44);
            stack[depth++] = next;
        }
    }
    return StringToStringId("%none", true);
}

// @func 0x00833d40
void sub_0833d40(Def* d)
{
    sub_0834390(d->m_pGraph->m_pMgr, 2);
    if (Node* n = sub_0833650(d, 0x9cab8bc3))
        sub_0836be0(n, sub_0836450(n));
}

static Ref level(Def* d)
{
    return d ? Ref{d->field_10, d->field_18, d->pad_1c} : Ref{};
}

// @func 0x00833d90
Ref sub_0833d90(Def* d)
{
    return level(sub_0833e40(d));
}

// @func 0x00833e40
Def* sub_0833e40(Def* d)
{
    U32 id = d->m_id;
    Edges* links = graph(d);
    for (I32 i = 0; i < links->count; ++i) {
        Edge edge = links->items[i];
        if (edge.id[0] == id) {
            id = edge.id[1];
            if (Def* next = sub_0832ba0(d->m_pGraph, id))
                return next;
            links = graph(d);
            i = -1;
        }
    }
    return nullptr;
}

// @func 0x00833ec0
Ref sub_0833ec0(Def* d)
{
    Def* next = sub_0833e40(d);
    return next ? level(sub_0833e40(next)) : Ref{};
}
