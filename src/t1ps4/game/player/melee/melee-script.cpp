// TU 593. [V] addresses from the supplied ELF. Helpers inferred by player9.
#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"
#include "unk/melee-script.h"

namespace {
Unk_05edfa0* lookup(U32 id)
{
    auto& table = g_15f8ba0.table;
    auto* node = table.Find(id).node;
    return node != table.EndNode() ? &node->value : nullptr;
}

Unk_05edfa0* lookup(const U32* id)
{
    return id ? lookup(*id) : nullptr;
}

void notify(void* target)
{
    if (target) {
        auto** methods = *reinterpret_cast<void***>(target);
        reinterpret_cast<void (*)(void*)>(methods[4])(target);
    }
}
}

#define MELEE_SCRIPT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-script.cpp"

namespace {
template<class Visit>
void visitLinks(const Unk_05f0b40* links, Visit visit)
{
    if (!links)
        return;
    Unk_011c3f0 it;
    it.depth = 0;
    it.field_c8 = nullptr;
    // Q14: Test the ID count before filling the initial traversal frame.
    const auto count = links->ids->count;
    auto& root = it.frames[0];
    root = {links, links->ids->data, links->children->data};
    if (!count && links->children->count)
        sub_011c3f0(&it, false);
    while (root.id != root.node->ids->data + root.node->ids->count ||
           root.child != root.node->children->data + root.node->children->count) {
        visit(it.frames[it.depth].id);
        sub_011c3f0(&it, true);
    }
}
}

// @func 0x005ede80
void sub_05ede80(void*)
{
    // [V] Empty complete destructor, paired with deleting slot 0x5f1bf0.
}

// @func 0x005ede90
void sub_05ede90(void*)
{
    // [V] Empty complete destructor, paired with deleting slot 0x5f1d50.
}

// @func 0x005edea0
Unk_ScriptValue sub_05edea0(int argc, Unk_ScriptValue* argv, const void* self)
{
    struct Category { U32 id; U8 pad[0x1c]; };
    struct List { I32 count; const Category* data; };
    ScriptArgIterator args(argc, argv, self, 1);
    const U32 id = args.NextStringId(g_1520710, g_1520714);
    auto* list = static_cast<const List*>(LookupPointer(0x4a3f21bb));
    for (I32 i = 0; i < list->count; ++i) {
        if (list->data[i].id == id) {
            const U32 index = U32(i) + 0x79c;
            auto* values = static_cast<const I32*>(sub_03a6f50(g_15c1f80)) + 2;
            return Unk_SV(values[index]);
        }
    }
    return Unk_SV(0);
}

// @func 0x005edf60
void sub_05edf60()
{
    sub_0bba720(reinterpret_cast<Unk_ScriptObserver*>(&g_15f8ba0.observer));
    sub_0bba720(reinterpret_cast<Unk_ScriptObserver*>(&g_15f8b70));
}

// @func 0x005edfa0
bool sub_05edfa0(U32 id)
{
    auto* entry = lookup(id);
    return entry && entry->state != 1;
}

// @func 0x005ee010
bool sub_05ee010(const U32* id)
{
    auto* entry = lookup(id);
    return entry && entry->state != 1;
}

// @func 0x005ee090
bool sub_05ee090(U32 id)
{
    auto* entry = lookup(id);
    return entry && entry->state == 2;
}

// @func 0x005ee100
bool sub_05ee100(const U32* id)
{
    auto* entry = lookup(id);
    return entry && entry->state == 2;
}

// @func 0x005ee180
U32 sub_05ee180(U32 id)
{
    auto* entry = lookup(id);
    return entry ? entry->count : 0;
}

// @func 0x005ee200
U32 sub_05ee200(const U32* id)
{
    auto* entry = lookup(id);
    return entry ? entry->count : 0;
}

// @func 0x005ee280
void sub_05ee280(U32 id)
{
    auto* entry = lookup(id);
    if (entry) {
        ++entry->count;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee2f0
void sub_05ee2f0(const U32* id)
{
    auto* entry = lookup(id);
    if (entry) {
        ++entry->count;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee370
I32 sub_05ee370(U32 id)
{
    auto* entry = lookup(id);
    return entry ? entry->field_0c : -1;
}

// @func 0x005ee3e0
I32 sub_05ee3e0(const U32* id)
{
    if (!id)
        return 0;
    auto* entry = lookup(id);
    return entry ? entry->field_0c : -1;
}

// @func 0x005ee460
void sub_05ee460(U32 id, I32 value)
{
    auto* entry = lookup(id);
    if (entry) {
        entry->field_0c = value;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee4d0
void sub_05ee4d0(const U32* id, I32 value)
{
    auto* entry = lookup(id);
    if (entry) {
        entry->field_0c = value;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee550
Unk_ProcessFrames sub_05ee550(U32 id)
{
    auto* entry = lookup(id);
    Unk_ProcessFrames time;
    time.m_value = entry ? entry->stamp : -300;
    return time;
}

// @func 0x005ee5d0
Unk_ProcessFrames sub_05ee5d0(const U32* id)
{
    auto* entry = lookup(id);
    Unk_ProcessFrames time;
    time.m_value = entry ? entry->stamp : -300;
    return time;
}

// @func 0x005ee660
void sub_05ee660(U32 id)
{
    auto* entry = lookup(id);
    if (entry) {
        entry->stamp = g_156a480->field_58;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee6e0
void sub_05ee6e0(const U32* id)
{
    auto* entry = lookup(id);
    if (entry) {
        entry->stamp = g_156a480->field_58;
        notify(g_15f8ba0.field_78);
    }
}

// @func 0x005ee770
U32 sub_05ee770(U32* out, U32 capacity)
{
    U32 count = 0;
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); count < capacity && it.node != table.EndNode(); Unk_05ee770::Advance(it)) {
        auto& entry = it.node->value;
        if (entry.state == 2)
            out[count++] = entry.id;
    }
    return count;
}

// @func 0x005ee7f0
bool sub_05ee7f0(const U32* record, U32 id)
{
    struct List { U32 count; const U32* data; };
    const U32 key = record[-1];
    auto* map = static_cast<const Unk_DcMap*>(LookupPointer(0xa362de76));
    auto* list = reinterpret_cast<const List*>(sub_0bc4820(map, key));
    if (list) {
        for (U32 i = 0; i < list->count; ++i)
            if (list->data[i] == id)
                return true;
    }
    return false;
}

// @func 0x005ee850
void sub_05ee850(Unk_05ef670* list)
{
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it)) {
        auto& entry = it.node->value;
        if (!entry.definition)
            continue;
        for (auto* clip : entry.definition->clips) {
            if (!clip)
                continue;
            U32 i = 0;
            while (i < list->m_size && list->data[i] != clip->id)
                ++i;
            if (i != list->m_size)
                continue;
            RECON_ASSERTF(list->m_size < list->m_allocSize, "m_size < m_allocSize",
                          "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                          "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list->m_size, list->m_allocSize);
            list->data[list->m_size++] = clip->id;
        }
    }
}

// @func 0x005eeb40
U32 sub_05eeb40()
{
    U32 count = 0;
    const bool all = g_0015eed78[3] != 0;
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it)) {
        auto& entry = it.node->value;
        if (all || entry.count != entry.previous)
            ++count;
    }
    return count;
}

// @func 0x005eebe0
void sub_05eebe0(Unk_BitStream* stream)
{
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it)) {
        auto& entry = it.node->value;
        if (g_0015eed78[3] || entry.count != entry.previous)
            sub_04f8ca0(stream, entry.definition->field_08, I32(entry.count) - entry.previous);
    }
}

// @func 0x005eeca0
void sub_05eeca0()
{
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it)) {
        auto& entry = it.node->value;
        entry.previous = entry.count;
    }
}

// @func 0x005eed10
Unk_05eed10 sub_05eed10(U32 id)
{
    const U32 skeletons[] = {0x02eb44c0, 0x485f103b};
    for (U32 key : skeletons) {
        if (auto* skel = sub_09d14d0(key)) {
            auto* anim = sub_09d7100(skel->field_50, skel->m_pRsxSkel->m_hierarchyId, id, true);
            if (anim)
                return {anim, skel};
        }
    }
    return {nullptr, nullptr};
}

// @func 0x005eed90
bool sub_05eed90(const Unk_05eed90* p)
{
    return !p || sub_05eed10(p->field_08).anim;
}

// @func 0x005ef300
void sub_05ef300(const Unk_05eed90* a, const Unk_05eed90* b, bool swap, Unk_05ef350* list)
{
    sub_05eee10(a->clips[0], b->clips[swap ? 1 : 0], list);
    sub_05eee10(a->clips[1], b->clips[swap ? 0 : 1], list);
}

// @func 0x005ef350
void sub_05ef350(const Unk_05eed90* def, Unk_05ef350* list)
{
    ScopedTempAllocator scope("", 0, "");
    auto** visited = new const Unk_05eed90*[64];
    U32 count = 0;
    if (!def->edges)
        return;
    for (U32 i = 0; i < def->edges->count; ++i) {
        auto* edge = def->edges->data[i];
        if (!sub_05ee7f0(reinterpret_cast<const U32*>(edge), 0x811ec3e6))
            continue;
        visitLinks(edge->links, [&](const U32* id) {
            auto* next = static_cast<const Unk_05eed90*>(LookupPointerOrDefault(*id, nullptr));
            if (!next)
                return;
            for (U32 j = 0; j < count; ++j)
                if (visited[j] == next)
                    return;
            sub_05ef300(def, next, (edge->flags & 4) != 0, list);
            RECON_ASSERTF(count < 64, "m_size < m_allocSize",
                          "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                          "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", count, 64u);
            visited[count++] = next;
        });
    }
}

// @func 0x005ef670
void sub_05ef670(U32 id, Unk_05ef670* list)
{
    for (U32 i = 0; i < list->m_size; ++i)
        if (list->data[i] == id)
            return;

    auto* control = sub_07dcc00(reinterpret_cast<Process*>(GetPlayer(0)));
    auto* anim = sub_09f99e0(control, id);
    if (!anim)
        return;
    if (sub_09f2960(anim, 0x47882ff8)) {
        sub_09f2960(anim, 0x8342dfda);
        return;
    }
    RECON_ASSERTF(list->m_size < list->m_allocSize, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list->m_size, list->m_allocSize);
    list->data[list->m_size++] = id;
}

// @func 0x005ef780
void sub_05ef780(const Unk_05eed90* record, Unk_05ef670* list)
{
    for (auto* clip : record->clips)
        if (clip)
            sub_05ef670(clip->id, list);
}

// @func 0x005ef7e0
bool sub_05ef7e0(void*, U32 command)
{
    if (command != 4)
        return false;
    ScopedTempAllocator scope("", 0, "");
    auto& table = g_15f8ba0.table;
    Unk_05ef350 pairs = {0, 512, new U64[512]};
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it))
        sub_05ef350(it.node->value.definition, &pairs);
    Unk_05ef670 ids = {0, 512, new U32[512]};
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it))
        sub_05ef780(it.node->value.definition, &ids);
    return true;
}

// @func 0x005f0b40
void sub_05f0b40(const Unk_05f0b40* links, Unk_05f2970* names, Unk_05f27e0* visited)
{
    visitLinks(links, [&](const U32* id) {
        auto* def = static_cast<const Unk_05eed90*>(LookupPointerOrDefault(*id, nullptr));
        if (def)
            sub_05f2360(def, names, visited);
    });
}

// @func 0x005f0c30
bool sub_05f0c30(void*, U32 command)
{
    if (command != 4)
        return false;
    // The object passed as `self` occupies an 8-byte slot at rbp-8 [V 0x5f0c44]; its contents
    // are never written here.  UNRESOLVED: its type.
    struct { U64 unk; } writer;
    sub_05f0c60(&writer, &g_15f8ba0.table);
    return true;
}

// @func 0x005f0c60
void sub_05f0c60(void* self, Unk_05ee770* table)
{
    const Unk_AllocContext context = {8};
    PushAllocator(&context, "", 0, "");
    U32 ids[1190];
    Unk_05ef670 list = {0, 1190, ids};
    char path[1024];
    const char* dir = reinterpret_cast<const char*>(g_1524a70.field_00) + 0x918;
    snprintf(path, 1023, "%s/melee-graph.txt", dir);
    path[1023] = 0;
    if (FILE* file = fopen(path, "w")) {
        fwrite("digraph melee {  rankdir=\"LR\";\n", 31, 1, file);
        for (auto it = table->Begin(); it.node != table->EndNode(); Unk_05ee770::Advance(it))
            sub_05f2af0(self, file, &it.node->value, &list);
        sub_05f2bf0(self, file);
        fwrite("}\n", 2, 1, file);
        fclose(file);
    }
    PopAllocator();
}

// @func 0x005f0df0
void sub_05f0df0()
{
    // 8-byte slot at rbp-8 [V 0x5f0dff], never written here.  UNRESOLVED: its type.
    struct { U64 unk; } report;
    sub_05f0e20(&report, &g_15f8ba0.table);
}

// @func 0x005f18e0
void sub_05f18e0(const Unk_05f18e0* data, Unk_05ef670* list)
{
    if (!data)
        return;
    const auto* end = data->start + data->size;
    for (auto* p = data->current; p < end; p += 8) {
        const U32 id = *reinterpret_cast<const U32*>(p);
        auto* entry = static_cast<const U32*>(LookupPointerOrDefault(id, nullptr));
        if (!entry)
            continue;
        if (entry[-1] == 0x9ed499e1) {
            sub_05f18e0(reinterpret_cast<const Unk_05f18e0*>(entry), list);
            continue;
        }
        U32 i = 0;
        while (i < list->m_size && list->data[i] != id)
            ++i;
        if (i != list->m_size)
            continue;
        RECON_ASSERTF(list->m_size < list->m_allocSize, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list->m_size, list->m_allocSize);
        list->data[list->m_size++] = id;
    }
}

// @func 0x005f1a10
void sub_05f1a10()
{
    struct Record { U64 field_00; const Unk_05f18e0* data; U8 pad[0x40]; };
    struct Records { I32 count; const Record* items; };
    ScopedTempAllocator scope("", 0, "");
    Unk_05ef670 list = {0, 128, new U32[128]};
    const U32 keys[] = {0xb64cb457, 0x8c0748e6, 0xdde81b1e, 0x61688eeb, 0xc51c28ad, 0x65a10ef8};
    for (U32 key : keys) {
        auto* records = static_cast<const Records*>(LookupPointerOrDefault(key, nullptr));
        if (records)
            for (I32 i = 0; i < records->count; ++i)
                sub_05f18e0(records->items[i].data, &list);
    }
}

// @func 0x005f1bf0
void sub_05f1bf0(void* self)
{
    ::operator delete(self);
}

// @func 0x005f1c00
void sub_05f1c00(Unk_15f8b70*, U32, U32, U32, void*, U64, Unk_ScriptObserverArg)
{
    Unk_NpcManagerAccess access;
    const U32 count = access.m_pMgr->m_numNpc;
    for (U32 i = 0; i < count; ++i) {
        auto* npc = sub_00c9250(access.m_pMgr, i);
        Unk_BoxedValue result, args[4] = {};
        sub_0a71ca0(&result, nullptr, 0, 0x17d413a1, npc ? npc->m_pHandle : nullptr,
                    npc ? npc->field_8c : 0, &args[0], &args[1], &args[2], &args[3]);
    }
}

// @func 0x005f1d50
void sub_05f1d50(void* self)
{
    ::operator delete(self);
}

// @func 0x005f1d60
void sub_05f1d60(Unk_15f8ba0* self, U32, U32 id, U32, void* symbol, U64 definition, Unk_ScriptObserverArg)
{
    if (!self->table.m_initialized)
        sub_05f20a0(self);
    Unk_05edfa0 entry = {};
    entry.id = id;
    entry.field_0c = -1;
    entry.stamp = -3000000;
    entry.definition = reinterpret_cast<const Unk_05eed90*>(definition);
    auto& table = self->table;
    auto it = table.Find(id);
    if (it.node != table.EndNode()) {
        entry.state = it.node->value.state;
        table.Erase(it);
    }
    table.Insert(id, entry, 0);
    notify(self->field_80);
    notify(self->field_78);
}

// @func 0x005f1ea0
void sub_05f1ea0(Unk_15f8ba0* self, U32 event, U32 id, U32, U64 definition, U64 delta, U64 lo, U64 hi, Unk_ScriptObserverArg)
{
    auto& table = self->table;
    auto* node = table.Find(id).node;
    if (node != table.EndNode()) {
        node->value.definition = reinterpret_cast<const Unk_05eed90*>(definition);
        Unk_05ee770::RelocatePtr(node->value.definition, delta, lo, hi);
        notify(self->field_78);
    }
    if (event == 0x4070d421)
        notify(self->field_80);
}

// @func 0x005f1f70
void sub_05f1f70(Unk_15f8ba0* self, U32, U32 id, U32, void*, Unk_ScriptObserverArg)
{
    auto& table = self->table;
    auto it = table.Find(id);
    if (it.node != table.EndNode()) {
        table.Erase(it);
        notify(self->field_80);
        notify(self->field_78);
    }
}

// @func 0x005f2040
void sub_05f2040(Unk_15f8ba0* self, U32 key, Unk_ScriptObserverArg)
{
    if (!self->table.m_initialized)
        sub_05f20a0(self);
    if (self->field_80 && (key == 0xbffc9108 || key == 0x17bb64a5 || key == 0xd01ed387)) {
        notify(self->field_80);
        notify(self->field_78);
    }
}

// @func 0x005f20a0
void sub_05f20a0(Unk_15f8ba0* self)
{
    Unk_AllocContext context = {0x3d};
    PushAllocator(&context, "", 0, "");
    self->table.Init(1190, "", 0, "");
    PopAllocator();
}

// @func 0x005f21d0 sym=_ZN13Unk_HashTableIj11Unk_05edfa0E6InsertEjRKS0_i
template Unk_05ee770::Iter Unk_05ee770::Insert(U32 key, const Unk_05edfa0& value, I32 mode);

// @func 0x005f2360
void sub_05f2360(const Unk_05eed90* def, Unk_05f2970* names, Unk_05f27e0* visited)
{
    if (!def || visited->Find(def).node != visited->EndNode())
        return;
    visited->Insert(def, def->field_00, 0);
    auto record = [names](U32 id) {
        if (id && names->Find(id).node == names->EndNode())
            names->Insert(id, "", 0);
    };
    for (auto* clip : def->clips) {
        if (clip) {
            record(clip->id);
            record(clip->field_2c);
        }
    }
    record(def->field_70);
    if (def->edges) {
        for (U32 i = 0; i < def->edges->count; ++i) {
            const auto* edge = def->edges->data[i];
            if (sub_05ee7f0(reinterpret_cast<const U32*>(edge), 0x811ec3e6))
                sub_05f0b40(edge->links, names, visited);
        }
    }
}

// @func 0x005f27e0 sym=_ZN13Unk_HashTableIPK11Unk_05eed90jE6InsertES2_RKji
template Unk_05f27e0::Iter Unk_05f27e0::Insert(const Unk_05eed90* key, const U32& value, I32 mode);

// @func 0x005f2970 sym=_ZN13Unk_HashTableIjPKcE6InsertEjRKS1_i
template Unk_05f2970::Iter Unk_05f2970::Insert(U32 key, const char* const& value, I32 mode);

// @func 0x005f2af0
void sub_05f2af0(void* self, FILE* file, const Unk_05edfa0* entry, Unk_05ef670* list)
{
    const auto* edges = entry->definition->edges;
    if (!edges)
        return;
    for (auto* it = edges->data; it != edges->data + edges->count; ++it) {
        if (!sub_05ee7f0(reinterpret_cast<const U32*>(*it), 0x811ec3e6))
            continue;
        const auto* edge = *it;
        const char* style = sub_05f2db0(self, edge);
        if (edge->links)
            sub_05f2ed0(self, file, "", entry->definition, edge->links, style ? style : "", list);
    }
}

// @func 0x005f2bf0
void sub_05f2bf0(void*, FILE* file)
{
    struct Graph { I32 count; U8 pad[12]; const Unk_05f0b40** nodes; };
    const auto* graph = static_cast<const Graph*>(LookupPointerOrDefault(0x8d5064db, nullptr));
    if (!graph)
        return;
    fwrite("{\n", 2, 1, file);
    for (I32 i = 0; i < graph->count; ++i)
        fprintf(file, "\"%s\" [shape=\"box\" ];\n", "");
    fwrite("}\n", 2, 1, file);
    for (I32 i = 0; i < graph->count; ++i) {
        visitLinks(graph->nodes[i], [file](const U32*) {
            fprintf(file, "\"%s\" -> \"%s\" %s [color=blue];\n", "", "", "");
        });
    }
}

// @func 0x005f2db0
const char* sub_05f2db0(void*, const Unk_05f2db0* edge)
{
    if (edge->style)
        return edge->style;
    auto* record = reinterpret_cast<const U32*>(edge);
    if (!sub_05ee7f0(record, 0x9a6c91db))
        return sub_05ee7f0(record, 0xb2a07891) ? "[style=bold]" : nullptr;
    switch (edge->kind) {
    case 0x10: return "[color=cyan]";
    case 0x2b: return "[color=red]";
    case 0x2f:
    case 0x30:
    case 0x3a: return "[color=green]";
    case 0x34: return "[color=magenta]";
    default:   return "";
    }
}

// Q14: stand-in for the edge printer, which emits nothing in this build; sub_05f2af0 still passes it
// every argument [V 0x5f2b77..0x5f2bb3].
inline void printEdge593(void*, FILE*, const Unk_05eed90*, const void*, const char*, Unk_05ef670*) {}

// @func 0x005f2ed0
void sub_05f2ed0(void* self, FILE* file, const char* text, const Unk_05eed90* def, const Unk_05f0b40* links,
                 const char* style, Unk_05ef670* list)
{
    // [V] The retail path scans the string for resolved IDs but emits no edge.
    visitLinks(links, [&](const U32* id) {
        if (const void* target = LookupPointerOrDefault(*id, nullptr)) {
            const char* p = text;
            while (*p)
                ++p;
            printEdge593(self, file, def, target, style, list);
        }
    });
}

// Q14: inline with the owner as first argument, as the members they stand for: the callers still
// pass their owner on [V 0x5f3088].
inline void addObject593(void*, Unk_05f2fe0* table, const void* key, U32 type, U32 bytes)
{
    if (key && table->Find(key).node == table->EndNode()) {
        Unk_05f3a30 entry = {type, bytes};
        table->Insert(key, entry, 0);
    }
}
inline void addLinks593(void*, Unk_05f2fe0* table, const Unk_05f0b40* links)
{
    if (links && table->Find(links).node == table->EndNode()) {
        Unk_05f3a30 entry = {0x072c408f, 64 + links->ids->count * 4 + links->children->count * 8};
        table->Insert(links, entry, 0);
    }
}

// @func 0x005f2fe0
void sub_05f2fe0(void* self, Unk_05f2fe0* table, const Unk_05eed90* def)
{
    if (!def || table->Find(def).node != table->EndNode())
        return;
    Unk_05f3a30 entry = {0xce09f833, 0xa0};
    table->Insert(def, entry, 0);
    for (auto* clip : def->clips)
        sub_05f3250(self, table, clip);
    auto* data = def->field_38;
    if (data && table->Find(data).node == table->EndNode()) {
        Unk_05f3a30 dataEntry = {0x2854db14, U32(data->size)};
        table->Insert(data, dataEntry, 0);
    }
    sub_05f3370(self, table, def->edges);
    auto* extra = def->field_90;
    if (extra && table->Find(extra).node == table->EndNode()) {
        Unk_05f3a30 extraEntry = {0xce09f833, *extra * 12 + 0x18};
        table->Insert(extra, extraEntry, 0);
    }
}

// @func 0x005f31e0
I32 CompareSizeNodes(const Unk_05f31e0* a, const Unk_05f31e0* b)
{
    RECON_ASSERT(a && b, "a && b", MELEE_SCRIPT_FILE, "CompareSizeNodes", 0x76b);
    return a->size > b->size ? -1 : a->size < b->size ? 1 : 0;
}

// @func 0x005f3250
void sub_05f3250(void* self, Unk_05f2fe0* table, const Unk_05f3250* clip)
{
    if (!clip || table->Find(clip).node != table->EndNode())
        return;
    Unk_05f3a30 entry = {0x3d386b6f, 0x30};
    table->Insert(clip, entry, 0);
    addObject593(self, table, clip->field_10, 0xa680bd10, 8);
}

// @func 0x005f3a30 sym=_ZN13Unk_HashTableIPKv11Unk_05f3a30E6InsertES1_RKS2_i
template Unk_05f2fe0::Iter Unk_05f2fe0::Insert(const void* key, const Unk_05f3a30& value, I32 mode);

// @func 0x005f3ed0 sym=_ZN13Unk_HashTableIj11Unk_05f3a30E6InsertEjRKS0_i
template Unk_05f3ed0::Iter Unk_05f3ed0::Insert(U32 key, const Unk_05f3a30& value, I32 mode);

// @func 0x005f4430
void sub_05f4430()
{
    g_15f8b68 = 0;
    auto init = [](Unk_15f8b70& observer, U32 key, void** methods) {
        observer.next = observer.prev = nullptr;
        observer.key = key;
        observer.name = "";
        observer.field_28 = 0;
        observer.table = methods;
    };
    init(g_15f8b70, 0x8b883d9b, vt_014c5648 + 2);
    init(g_15f8ba0.observer, 0x187bb094, vt_014c5698 + 2);
    auto& table = g_15f8ba0.table;
    table.m_numBuckets = 0;
    table.m_initialized = false;
    table.m_buckets = nullptr;
    table.m_pDeadList = nullptr;
    g_15f8ba0.field_78 = g_15f8ba0.field_80 = nullptr;
    RECON_REGISTER_NATIVE(g_15f8c28, "get-execution-catagory-value", sub_05edea0);
}


// TU 593 additions by player10. [V] Observer methods 0x5edf80 and 0x5edf90.
// @func 0x005edf80
void sub_05edf80(void*) {} // single ret

// @func 0x005edf90
const char* sub_05edf90(void*) { return ""; }

U8 sub_05ec7c0(U32);
bool sub_09de240(Unk_AnimSkelInfo*, const Unk_9f99e0_Entry*, const Unk_9f99e0_Entry*, float, float);
void* sub_08131f0(U32);
U32 sub_0be85e0(const char*, bool);

namespace {
template<class T> const T& read593(const void* p, I32 offset)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p) + offset);
}
template<class T> void append593(T* entries, U32& count, U32 capacity, T value)
{
    RECON_ASSERTF(count < capacity, "m_size < m_allocSize",
                  "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", count, capacity);
    entries[count++] = value;
}
bool contains593(Unk_05ef350* list, U64 pair)
{
    for (U32 i = 0; i < list->size; ++i) if (list->data[i] == pair) return true;
    return false;
}
void checkClip593(const Unk_05f3250* clip, Unk_05ef350* list)
{
    if (!clip) return;
    U64 pair = clip->id | (U64(clip->id) << 32);
    if (!contains593(list, pair) && !sub_05eed10(clip->id).anim)
        append593(list->data, list->size, list->capacity, pair);
}
}

// @func 0x005eee10
bool sub_05eee10(const Unk_05f3250* a, const Unk_05f3250* b, Unk_05ef350* list)
{
    checkClip593(a, list);
    checkClip593(b, list);
    if (!b || !a || !(read593<U8>(b, 4) & sub_05ec7c0(read593<U8>(a, 5))) ||
        read593<float>(b, 0x1c) != 0) return true;
    ScopedTempAllocator scope("", 0, "");
    auto first = sub_05eed10(a->id), second = sub_05eed10(b->id);
    if (!first.anim || !second.anim || first.skel != second.skel ||
        ((first.anim->field_24 | second.anim->field_24) & 4)) return true;
    U64 pair = a->id | (U64(b->id) << 32);
    if (contains593(list, pair)) return true;
    float last = read593<U16>(first.anim->field_28, 0x22) - 1;
    if (sub_09de240((Unk_AnimSkelInfo*)first.skel, first.anim, second.anim, last, 0)) return true;
    append593(list->data, list->size, list->capacity, pair);
    return false;
}

// @func 0x005f3bc0
void sub_05f3bc0(void* self, Unk_05f2fe0* table, const Unk_05f2db0* edge)
{
    if (!edge || table->Find(edge).node != table->EndNode()) return;
    struct Names { I32 pad, count; const U32* keys; const char** values; };
    U32 type = 0xfa6c3b52;
    if (auto* names = (Names*)sub_08131f0(0x367f5ef9)) {
        for (I32 i = 0; i < names->count; ++i) {
            if (names->keys[i] != edge->kind) continue;
            type = sub_0be85e0(names->values[i], true);
            break;
        }
    }
    Unk_05f3a30 entry = {type, 0x4c};
    table->Insert(edge, entry, 0);
    addObject593(self, table, read593<const void*>(edge, 0x28), 0xa680bd10, 8);
    addObject593(self, table, read593<const void*>(edge, 0x30), 0xa680bd10, 8);
    addObject593(self, table, read593<const void*>(edge, 0), 0xa680bd10, 8);
    addLinks593(self, table, edge->links);
}

// @func 0x005f3370
void sub_05f3370(void* self, Unk_05f2fe0* table, const Unk_05f3370* list)
{
    if (!list || table->Find(list).node != table->EndNode()) return;
    table->Insert(list, {0x2ba38e79, 16 + list->count * 8}, 0);
    for (U32 i = 0; i < list->count; ++i) {
        auto edge = list->data[i];
        U32 type = read593<U32>(edge, -4);
        switch (type) {
        case 0x9a6c91db:
            sub_05f3bc0(self, table, edge);
            break;
        case 0xf73e7692: {
            table->Insert(edge, {type, 0x34}, 0);
            auto ids = read593<const Unk_05f0b40::Ids*>(edge, 0x10);
            if (ids) addObject593(self, table, ids, 0x072c408f, 32 + 4 * ids->count);
            auto bytes = read593<const Unk_05f18e0*>(edge, 0x20);
            if (bytes) addObject593(self, table, bytes, 0x98ee9683, bytes->size);
            break;
        }
        case 0x303de816: case 0x74bb012d: case 0xb2a07891: case 0xa5029a97:
            table->Insert(edge, {type, type == 0x303de816 || type == 0xb2a07891 ? 0x2cu : 0x34u}, 0);
            addObject593(self, table, read593<const void*>(edge, 0), 0xa680bd10, 8);
            if (type == 0xb2a07891 || type == 0xa5029a97) addLinks593(self, table, edge->links);
            if (type == 0xa5029a97) {
                auto bytes = read593<const Unk_05f18e0*>(edge, 0x28);
                if (bytes) addObject593(self, table, bytes, 0x98ee9683, bytes->size);
            }
            break;
        default: RECON_ASSERT(false, "false", MELEE_SCRIPT_FILE, "AddMeleeEventList", 0x73d);
        }
    }
}

using Node593 = const Unk_05f31e0*;

template<class T> static inline void sort593(T* data, I32 count, I32 (*cmp)(T, T), I32* stack, U32 capacity)
{
    I32 left = 0, right = count - 1, top = 0;
    auto exchange = [&](I32 i, I32 j) {
        auto temp = data[i]; data[i] = data[j]; data[j] = temp;
    };
    for (;;) {
        if (right - left < 7) {
            for (int i = left + 1; i <= right; ++i) {
                auto item = data[i];
                int j = i;
                while (j > 0 && cmp(data[j-1], item) > 0) {
                    data[j] = data[j-1];
                    --j;
                }
                data[j] = item;
            }
            if (!top) return;
            right = stack[top--];
            left = stack[top--];
            continue;
        }
        exchange((left + right) / 2, left + 1);
        if (cmp(data[left], data[right]) > 0) exchange(left, right);
        if (cmp(data[left+1], data[right]) > 0) exchange(left+1, right);
        if (cmp(data[left], data[left+1]) > 0) exchange(left, left+1);
        auto pivot = data[left+1];
        int i = left+1, j = right;
        for (;;) {
            do { ++i; } while (i <= j && cmp(data[i], pivot) < 0);
            do { --j; } while (j >= i && cmp(data[j], pivot) > 0);
            if (j < i) break;
            exchange(i, j);
        }
        data[left+1] = data[j];
        data[j] = pivot;
        RECON_ASSERT(top + 2 <= I32(capacity), "jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h", "QuickSort", 79);
        if (right - i + 1 >= j - left) {
            stack[++top] = i;
            stack[++top] = right;
            right = j - 1;
        } else {
            stack[++top] = left;
            stack[++top] = j - 1;
            left = i;
        }
    }
}

// @func 0x005f4050
void sub_05f4050(Node593* data, I32 count, I32 (*cmp)(Node593, Node593), I32* stack, U32 capacity)
{
    sort593(data, count, cmp, stack, capacity);
}

// @func 0x005f0e20
void sub_05f0e20(void* self, Unk_05ee770* table)
{
    ScopedTempAllocator scope("", 0, "");
    Unk_05f2fe0 objects = {};
    objects.Init(10000, "", 0, "");
    for (auto it = table->Begin(); it.node != table->EndNode(); Unk_05ee770::Advance(it))
        sub_05f2fe0(self, &objects, it.node->value.definition);
    Unk_05f3ed0 totals = {};
    totals.Init(64, "", 0, "");
    for (auto it = objects.Begin(); it.node != objects.EndNode(); Unk_05f2fe0::Advance(it)) {
        auto value = it.node->value;
        auto found = totals.Find(value.type);
        if (found.node == totals.EndNode()) totals.Insert(value.type, {value.size, 1}, 0);
        else {
            found.node->value.type += value.size;
            ++found.node->value.size;
        }
    }
    auto nodes = new Node593[64];
    U32 count = 0;
    for (auto it = totals.Begin(); it.node != totals.EndNode(); Unk_05f3ed0::Advance(it))
        append593(nodes, count, 64, reinterpret_cast<Node593>(it.node));
    if (count > 1) {
        ScopedTempAllocator work("", 0, "");
        sub_05f4050(nodes, count, CompareSizeNodes, new I32[count*2], count*8);
    }
}


#include <string.h>
bool sub_005c800(U32 id, const void* list);

static Unk_9f99e0_Entry* find593(const char* name)
{
    U32 id = sub_0be85e0(name, true);
    for (U32 i = 0; i < g_1721400; ++i) {
        auto skel = g_171fc00[i].m_pSkel;
        auto anim = sub_09d7100(skel->field_50, skel->m_pRsxSkel->m_hierarchyId, id, true);
        if (anim && skel->field_50 == anim->m_skelId) return anim;
    }
    return nullptr;
}

// @func 0x005ef980
bool sub_05ef980(void*, U32 command)
{
    if (command != 4) return false;
    ScopedTempAllocator scope("", 0, "");
    Unk_05f27e0 visited = {};
    Unk_05f2970 names = {};
    visited.Init(1190, "", 0, "");
    names.Init(2380, "", 0, "");
    struct Roots { I32 count; U8 pad[12]; const Unk_05f0b40** data; };
    auto roots = (const Roots*)LookupPointerOrDefault(0x8d5064db, nullptr);
    for (int i = 0; i < roots->count; ++i)
        sub_05f0b40(roots->data[i], &names, &visited);

    struct Alias { U32 pad, id; U8 reserved[24]; bool skip; U8 tail[7]; };
    struct Aliases { Alias* entries; I32 count; U8 pad[20]; const U32* keys; };
    if (auto aliases = (const Aliases*)LookupPointer(0xd6418272)) {
        for (int i = 0; i < aliases->count; ++i) {
            auto& item = aliases->entries[i];
            if (item.skip || names.Find(aliases->keys[i]).node == names.EndNode()) continue;
            if (item.id && names.Find(item.id).node == names.EndNode())
                names.Insert(item.id, "", 0);
        }
    }

    auto sorted = new const char*[1536];
    U32 count = 0;
    for (auto it = names.Begin(); it.node != names.EndNode(); Unk_05f2970::Advance(it))
        append593(sorted, count, 1536, it.node->value);
    if (count > 1) {
        ScopedTempAllocator work("", 0, "");
        sort593(sorted, count, strcmp, new I32[count*2], count*8);
    }

    // [V] The release binary still performs the lookups, but drops their results.
    auto& table = g_15f8ba0.table;
    for (auto it = table.Begin(); it.node != table.EndNode(); Unk_05ee770::Advance(it))
        visited.Find(it.node->value.definition);
    if (auto def = LookupPointerOrDefault(0x96b4151e, nullptr))
        visited.Find((const Unk_05eed90*)def);

    ScopedTempAllocator work("", 0, "");
    if (!count) return true;
    const char** missing[3];
    for (auto& group : missing) group = new const char*[count];
    U32 sizes[3] = {};
    U32 unresolved = 0;
    for (U32 i = 0; i < count; ++i) {
        auto anim = find593(sorted[i]);
        if (!anim) {
            RECON_ASSERT(unresolved < count, "m_size < m_allocSize",
                         "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4);
            ++unresolved;
            continue;
        }
        bool found[3] = {};
        auto events = read593<const U8*>(anim, 0x48);
        if (events) {
            for (U32 j = 0; j < read593<U32>(events, 4); ++j) {
                auto record = read593<const U8*>(events, 8) + 24*j;
                if (sub_005c800(0, record)) found[1] = true;
                else {
                    U32 type = sub_0a0c2a0(record);
                    found[type == 0x9f893922 || type == 0x64e30aa2 ? 2 : 0] = true;
                }
            }
        }
        for (int j = 0; j < 3; ++j)
            if (!found[j]) append593(missing[j], sizes[j], count, sorted[i]);
    }
    const int order[] = {0, 2, 1};
    for (int group : order)
        for (U32 j = 0; j < sizes[group]; ++j) find593(missing[group][j]);
    return true;
}
