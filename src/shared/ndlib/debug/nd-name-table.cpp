// nd-name-table.cpp
//
// TU 1159 (0xa323c0..0xa32887, 10 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/nd-name-table.cpp
//
// Debug name tables: each table has a name and `count` values followed by `count` value
// names; registered tables form a doubly linked list (m_prev / m_next [N]) between two
// sentinel links g_1525118 (head) and g_1525140 (tail).  RegisterTable [N] and
// RemoveTable [N] assert the table's link state.  Lookup by table name, by table and
// value name, and an iterator over every (table, value) pair.  Names other than the
// two [N] functions and links are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT

#include <stdint.h>
#include <string.h>

typedef uint32_t U32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/debug/nd-name-table.cpp";

struct Unk_NameTableLink
{
    Unk_NameTableLink* m_prev;   // +0x00 [N]
    Unk_NameTableLink* m_next;   // +0x08 [N]
};

struct Unk_NameTable : Unk_NameTableLink
{
    U64         field_10;   // +0x10
    const char* m_name;     // +0x18 [V]
    U32         m_count;    // +0x20 [V]
    U32         pad_24;
    U64         m_values[1];   // +0x28 [V] m_count values, then m_count name pointers
    const char* GetValueName(U64 i) const { return (const char*)m_values[m_count + i]; }
};

// The two sentinels (head 0x1525118, tail 0x1525140), accessed directly (rip-relative),
// so internal to this TU.  INFERRED: kept in one object so that each can point at the
// other in its initialiser.
static struct Unk_NameTableList
{
    Unk_NameTableLink m_head;
    uint8_t pad_10[0x18];  // Sentinel links at 0x1525118 and 0x1525140.
    Unk_NameTableLink m_tail;
} s_tables = { { NULL, &s_tables.m_tail }, {}, { &s_tables.m_head, NULL } };
static_assert(__builtin_offsetof(Unk_NameTableList, m_tail) == 0x28, "name table sentinels");


// @func 0x00a323c0 sym=_ZL11sub_0a323c0PcmPKcz
// @func 0x00a32480 sym=_ZL11sub_0a32480PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a323c0, sub_0a32480)

// @func 0x00a325a0
// Links the table in front of the tail sentinel.
void RegisterTable(Unk_NameTable* table)
{
    RECON_ASSERT(table->m_prev == 0, "table->m_prev == 0", s_file, "RegisterTable", 0x24);
    RECON_ASSERT(table->m_next == 0, "table->m_next == 0", s_file, "RegisterTable", 0x25);
    Unk_NameTableLink* pLast = s_tables.m_tail.m_prev;
    table->m_prev = pLast;
    table->m_next = &s_tables.m_tail;
    pLast->m_next = table;
    table->m_next->m_prev = table;
}

// @func 0x00a32650
void RemoveTable(Unk_NameTable* table)
{
    RECON_ASSERT(table->m_prev != 0, "table->m_prev != 0", s_file, "RemoveTable", 0x2f);
    RECON_ASSERT(table->m_next != 0, "table->m_next != 0", s_file, "RemoveTable", 0x30);
    Unk_NameTableLink* pPrev = table->m_prev;
    pPrev->m_next = table->m_next;
    table->m_next->m_prev = pPrev;
    table->m_prev = NULL;
    table->m_next = NULL;
}

// @func 0x00a326f0
// Walks the list and returns 0 (a count whose result was dropped).  No callers found.
// UNRESOLVED: original purpose.
U32 sub_0a326f0()
{
    U32 count = 0;
    for (Unk_NameTableLink* p = s_tables.m_head.m_next; p != &s_tables.m_tail; p = p->m_next)
        ;
    return count;
}

// @func 0x00a32710
// INFERRED: value named `valueName` in the table named `tableName`, 0 when not found.
U64 sub_0a32710(const char* tableName, const char* valueName)
{
    U64 result = 0;
    for (Unk_NameTableLink* p = s_tables.m_head.m_next; p != &s_tables.m_tail; p = p->m_next) {
        Unk_NameTable* pTable = (Unk_NameTable*)p;
        if (strcmp(tableName, pTable->m_name) != 0)
            continue;
        const U64 count = pTable->m_count;
        for (U64 i = 0; i < count; i++) {
            const char* name = pTable->GetValueName(i);
            if (name && strcmp(name, valueName) == 0)
                return pTable->m_values[i];
        }
    }
    return result;
}

// @func 0x00a327d0
// INFERRED: table by name.
Unk_NameTable* sub_0a327d0(const char* tableName)
{
    for (Unk_NameTableLink* p = s_tables.m_head.m_next; p != &s_tables.m_tail; p = p->m_next) {
        if (strcmp(tableName, ((Unk_NameTable*)p)->m_name) == 0)
            return (Unk_NameTable*)p;
    }
    return NULL;
}

// Iterator over every (table, value index) pair.
struct Unk_NameTableIter
{
    Unk_NameTableLink* m_pTable;
    U64                m_index;
};

// @func 0x00a32830
Unk_NameTableIter sub_0a32830()
{
    Unk_NameTableIter it = { s_tables.m_head.m_next, 0 };
    return it;
}

// @func 0x00a32840
Unk_NameTableIter sub_0a32840()
{
    Unk_NameTableIter it = { &s_tables.m_tail, 0 };
    return it;
}

// @func 0x00a32850
void sub_0a32850(Unk_NameTableIter* it)
{
    Unk_NameTable* pTable = (Unk_NameTable*)it->m_pTable;
    if (pTable == &s_tables.m_tail)
        return;
    U64 index = it->m_index;
    const U64 count = pTable->m_count;
    if (index >= count)
        return;
    it->m_index = ++index;
    if (index == count) {
        it->m_index = 0;
        it->m_pTable = pTable->m_next;
    }
}
