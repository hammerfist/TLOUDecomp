// memory-map.cpp
//
// TU 1505, 3 functions, 0x00c7a680 .. 0x00c7aa65.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-map.cpp'
// (assertions in ValidateContext and ValidateMemoryMapEntries).
//
// Memory-map tables are arrays of 0x20-byte Unk_MemoryMapEntry (unk/startup.h),
// terminated by an entry whose id (field_00) is 0:
//   +0x00 uint32 allocation id (< 0x9c)       +0x04 uint32 allocator context
//   +0x08 uint64 size in bytes                +0x10 uint32 alignment (low dword)
//   +0x18 const char* description ('Desc: %s' in the messages)
// Field roles are from the messages printed below ("size/alignment for alloc
// ID %d", "Desc: %s") and from the memory.cpp users.
//
// The startup path declares these functions as sub_0c7a680 / sub_0c7a6c0
// (unk/startup.h); the identifiers are kept so that its callers still compile.
#include <string.h>

#include "unk/memory.h"
#include "unk/startup.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-map.cpp";

// Number of allocation ids checked by both validators.
enum { kNumMemoryMapIds = 0x9c };   // INFERRED name

// @func 0x00c7a680
// Size (field_08) of the first entry with allocation id `id`, or 0.
uint64_t sub_0c7a680(Unk_MemoryMapEntry* map, uint32_t id)
{
    uint64_t size = 0;
    if (map == NULL)
        return size;
    for (Unk_MemoryMapEntry* e = map; e->field_00 != 0; ++e) {
        if (e->field_00 == id) {
            size = e->field_08;
            break;
        }
    }
    return size;
}

// @func 0x00c7a6c0
// Name evidence: assert function string 'ValidateContext' (lines 0x45, 0x5d).
// 1) The sizes of all entries of `context` plus `padding` per entry must add up
//    to `expectedSize`; context 6 also counts contexts 0x29 and 0x2c (bit mask
//    0x120000000040).  On mismatch the per-entry sizes are listed.
// 2) Entries of `context` that share an allocation id must agree in size and
//    alignment.
void sub_0c7a6c0(Unk_MemoryMapEntry* map, const Unk_AllocContext* context, uint64_t expectedSize,
                 uint64_t padding)
{
    const uint32_t ctxId = context->field_00;
    uint64_t total = 0;

    if (map != NULL) {
        if (ctxId == 6) {
            for (Unk_MemoryMapEntry* e = map; e->field_00 != 0; ++e) {
                const uint32_t c = e->field_04;
                if (c <= 0x2c && ((0x120000000040ull >> c) & 1))
                    total += padding + e->field_08;
            }
        } else {
            for (Unk_MemoryMapEntry* e = map; e->field_00 != 0; ++e) {
                if (e->field_04 == ctxId)
                    total += padding + e->field_08;
            }
        }
    }

    if (total != expectedSize) {
        Unk_AllocContext tmp;
        tmp.field_00 = ctxId;
        sub_0c85180("Context(%s) Size Does Not Add Up! Expected Size: %u KB, Actual Size: %u KB, "
                    "Padding Per Entry: %u KB\n",
                    sub_0c80b50(&tmp), (uint32_t)expectedSize >> 10, (uint32_t)total >> 10,
                    (uint32_t)padding >> 10);
        if (map != NULL) {
            for (Unk_MemoryMapEntry* e = map; e->field_00 != 0; ++e) {
                if (e->field_04 == context->field_00)
                    sub_0c85180("Size %llu KB - Desc: %s\n", (unsigned long long)(e->field_08 >> 10),
                                (const char*)e->field_18);
            }
        }
        RECON_ASSERT_FAIL("false", s_file, "ValidateContext", "", 0x45);
    }

    if (map == NULL)
        return;

    for (uint32_t id = 0; id != kNumMemoryMapIds; ++id) {
        Unk_MemoryMapEntry* first = NULL;
        for (Unk_MemoryMapEntry* e = map; e->field_00 != 0; ++e) {
            if (e->field_00 != id || e->field_04 != context->field_00)
                continue;
            if (first == NULL) {
                first = e;
                continue;
            }
            if (first->field_08 == e->field_08 && (uint32_t)first->field_10 == (uint32_t)e->field_10)
                continue;

            sub_0c84610(6);                          // MsgSetThreadChannel
            Unk_AllocContext tmp;
            tmp.field_00 = context->field_00;
            sub_0c84a70("Context(%s) Inconsistent size/alignment for alloc ID %d: first specified as "
                        "%llu KB/%d (Desc: %s), now specified as %llu KB/%d (Desc: %s)!\n",
                        sub_0c80b50(&tmp), id,
                        (unsigned long long)(first->field_08 >> 10), (uint32_t)first->field_10,
                        (const char*)first->field_18,
                        (unsigned long long)(e->field_08 >> 10), (uint32_t)e->field_10,
                        (const char*)e->field_18);
            sub_0c84610(6);
            sub_0c84a70("All entries with the same allocation ID *must* match in size and alignment!\n");
            RECON_ASSERT_FAIL("false", s_file, "ValidateContext", "", 0x5d);
        }
    }
}

// @func 0x00c7a9a0
// Name evidence: assert function string 'ValidateMemoryMapEntries' (line 0x7e).
// Every allocation id below 0x9c must appear in the map.  The terminator marks
// id 0 as present (it is recorded before the end test).
void ValidateMemoryMapEntries(Unk_MemoryMapEntry* map)
{
    uint8_t seen[kNumMemoryMapIds];
    memset(seen, 0, sizeof(seen));

    if (map != NULL) {
        Unk_MemoryMapEntry* e = map;
        for (;;) {
            seen[e->field_00] = 1;
            if (e->field_00 == 0)
                break;
            ++e;
        }
    }

    for (uint64_t id = 0; id != kNumMemoryMapIds; ++id) {
        if (!seen[id])
            RECON_ASSERTF(false, "false", s_file, "ValidateMemoryMapEntries", 0x7e,
                          "Missing context in memory map %d", (int)id);
    }
}
