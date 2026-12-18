// TU 846, 0x832880 to 0x83364e, 18 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-846.h"

using Graph = Unk_TaskGraph;
using Def = Unk_TaskNodeDef;
using Node = Unk_TaskNode;
using Index = Unk_HashTable<U32, Node*>;

static GraphSymbol* symbol(Graph* g) { return (GraphSymbol*)g->m_pSymbol; }
static Index* indexOf(Graph* g) { return (Index*)&g->field_10; }
static U32 boundary(bool reverse) { return reverse ? 0xb02f292d : 0x9cab8bc3; }

// @func 0x00832880
void sub_0832880(Graph* g)
{
    g->field_70 = 1;
    I32 count = 0;
    Definitions* defs = symbol(g)->defs;
    for (I32 i = 0; i < defs->count; ++i)
        count += defs->items[i]->field_20->m_count;
    g->field_68 = new Node*[count];
    g->field_60 = 0;
    sub_08329b0(indexOf(g), count * 3, "", 0, "");
    for (I32 i = 0; i < defs->count; ++i) {
        Def* d = defs->items[i];
        d->m_pGraph = g;
        for (I32 j = 0; j < d->field_20->m_count; ++j) {
            Node* n = d->field_20->m_ppNodes[j];
            sub_08334d0(indexOf(g), n->m_id, &n, 0);
            n->m_pDef = d;
        }
    }
}

// @func 0x008329b0
void sub_08329b0(Index* table, I32 count, const char* file, U32 line, const char* func)
{
    table->Init(count, file, line, func);
}

// Local lookup key for this TU. The table stores the numerical ID.
struct Unk_TaskIndexKey
{
    uint32_t id;
    Unk_TaskIndexKey(uint32_t value) : id(value) {}
};

// Q14: Hash the lookup key itself and compare its ID during the bucket walk.
static inline Index::Iter FindTaskIndex(const Index& table, Unk_TaskIndexKey key)
{
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    auto bucket = &table.m_buckets[(int32_t)(hash % table.m_numBuckets)];
    for (auto node = *bucket; node; node = node->next) {
        if (node->key == key.id)
            return {bucket, node};
    }
    return table.End();
}

// @func 0x00832af0
Node* sub_0832af0(Graph* g, U32 id)
{
    Index* table = indexOf(g);
    auto it = FindTaskIndex(*table, id);
    return it.node == table->EndNode() ? nullptr : it.node->value;
}

// @func 0x00832b60
Node* sub_0832b60(Graph* g, U32 defId, U32 nodeId)
{
    Def* d = sub_0832ba0(g, defId);
    return d ? sub_0833650(d, nodeId) : nullptr;
}

// @func 0x00832ba0
Def* sub_0832ba0(void* owner, U32 id)
{
    return (Def*)sub_0bc4820((const Unk_DcMap*)symbol((Graph*)owner)->defs, id);
}

// @func 0x00832bb0
Node* sub_0832bb0(Graph* g, const char* name)
{
    return sub_0832af0(g, StringToStringId(name, true));
}

// @func 0x00832c30
U32 sub_0832c30(Graph* g, U32 id, Unk_TaskVisitFn fn, void* context, bool reverse)
{
    return sub_0832c50(g, symbol(g)->edges, id, fn, context, reverse);
}
// TaskGraphTraverse [assert string]. Stack holds pending keys, visited holds popped keys.

// @func 0x00832c50
U32 sub_0832c50(void* owner, Edges* links, U32 id, Unk_TaskVisitFn fn, void* context, bool reverse)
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

// @func 0x00832f40
Def* sub_0832f40(Graph* g, Unk_TaskVisitFn fn, void* context, bool reverse)
{
    U32 id = boundary(reverse);
    return sub_0832fb0(g, id, id, fn, context, reverse);
}

// @func 0x00832fb0
Def* sub_0832fb0(Graph* g, U32 defId, U32 nodeId, Unk_TaskVisitFn fn, void* context, bool reverse)
{
    Traversal walk = {fn, defId, nodeId, context, reverse};
    U32 found = sub_0832c30(g, defId, sub_0833010, &walk, reverse);
    return sub_0832ba0(g, found);
}

// @func 0x00833010
bool sub_0833010(void* owner, U32 id, void* user)
{
    Traversal* walk = (Traversal*)user;
    U32 first = walk->defId == id ? walk->nodeId : boundary(walk->reverse);
    Def* d = sub_0832ba0(owner, id);
    return !d || sub_0833a30(d, first, walk->fn, walk->context, walk->reverse) == 0x9b88563c;
}

// @func 0x00833070
void sub_0833070(Graph* g, U32 mode)
{
    Definitions* defs = symbol(g)->defs;
    for (I32 i = 0; i < defs->count; ++i) {
        Def* d = defs->items[i];
        for (I32 j = 0; j < d->field_20->m_count; ++j)
            sub_0836310(d->field_20->m_ppNodes[j], mode);
    }
}

// @func 0x00833100
bool sub_0833100(void* owner, U32 id, void* user)
{
    Graph* g = (Graph*)user;
    if (Node* n = sub_0833650(owner, id))
        ((Node**)g->field_68)[g->field_60++] = n;
    return true;
}

// @func 0x00833130
bool sub_0833130(Graph* g)
{
    if (!g->field_70)
        return false;
    bool started = false;
    if (!g->field_60)
        sub_0832f40(g, sub_0833100, g, false);
    for (U32 i = 0; i < g->field_60; ++i) {
        Node* n = ((Node**)g->field_68)[i];
        if (sub_0837a00(n)) {
            sub_0837100(n);
            started = true;
        }
    }
    g->field_70 = 0;
    return started;
}

// @func 0x00833210
void sub_0833210(Graph* g, const char* name)
{
    // Q14: Keep the four argument slots alive across the node lookup.
    Unk_BoxedValue a, b, c, d;
    Node* n = sub_0832bb0(g, name);
    if (!n)
        return;
    if (Process* p = Unk_ProcessFromHandle(n->m_hProcess30)) {
        Unk_BoxedValue reply;
        auto* record = p->m_pHandle;
        auto id = p->field_8c;
        // Q14: Clear the type tags before the values, leaving m_extra untouched.
        a.m_type = 0;
        b.m_type = 0;
        c.m_type = 0;
        d.m_type = 0;
        a.m_value = 0;
        b.m_value = 0;
        c.m_value = 0;
        d.m_value = 0;
        sub_0a71ca0(&reply, nullptr, 0, 0x2061c32f, record, id, &a, &b, &c, &d);
    } else {
        sub_08378e0(n, 1);
    }
}

// @func 0x008333b0
bool sub_08333b0(Graph* g, const char* name)
{
    Node* n = sub_0832bb0(g, name);
    return n && sub_0837ad0(n);
}

// @func 0x00833440
bool sub_0833440(Graph* g, const char* name)
{
    Node* n = sub_0832bb0(g, name);
    return n && sub_0837a60(n);
}

// @func 0x008334d0
Index::Iter sub_08334d0(Index* table, U32 key, Node* const* value, I32 mode)
{
    return table->Insert(key, *value, mode);
}
