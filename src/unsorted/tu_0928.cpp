// TU 928, 0x8eb290..0x8eb872, 5 functions. Reconstruction by phys4.
// No source path string. Between ragdoll-table.cpp and cloth-body.cpp in gamelib/ndphys.
// INFERRED: surface flags and surface name lookup. See particle.cpp (0x8c8630)
// for the low byte vs. bits 8..47, and region.cpp for the -1 sentinel.
#include <stdio.h>
#include "unk/assert.h"
#include "unk/game-ai.h"        // g_1519620
#include "unk/ndlib-util.h"     // StringToStringId
#include "unk/ndphys.h"
#include "unk/particle-ngen.h"  // sub_08eb290

// TU-local MapArray instance. The capacity and count are 64-bit, but the
// binary search and insertion shift both use signed 32-bit indices.
struct Unk_928Entry {
    uint32_t key;
    int32_t index;
};

struct Unk_928Map {
    Unk_928Entry* entries;
    uint64_t capacity;
    uint64_t count;

    int32_t LowerBound(uint32_t key) const
    {
        int32_t lo = 0;
        int32_t n = (int32_t)count;
        while (n > 0) {
            int32_t half = n / 2;
            int32_t mid = lo + half;
            if (entries[mid].key < key) {
                lo = mid + 1;
                n -= half + 1;
            } else {
                n = half;
            }
        }
        return lo;
    }
};

struct Unk_928SetResult {
    Unk_928Entry* entry;
    bool success; // true for both overwrite and insertion
};

static Unk_928Entry g_16b9410[0x49];
static Unk_928Map g_16b9658;

// The callers pass a nonzero capacity. As in the original, size - 1
// underflows for a zero capacity.
// @func 0x008eb290
void sub_08eb290(const uint64_t* pBits, char* pBuf, uint32_t size)
{
    char* last = pBuf + (size - 1);
    *pBuf = 0;
    bool first = true;
    for (size_t i = 8; i < 64; ++i) {
        if (i > 47 || !(*pBits & (uint64_t(1) << i)))
            continue;
        ptrdiff_t available = last + 1 - pBuf;
        int written = snprintf(pBuf, available, "%s%s", first ? "" : ",", g_14e7890[i]);
        if (written < 0 || written >= available - 1)
            break;
        pBuf += written;
        first = false;
    }
    *last = 0;
}

// Set, from the assertion at 0x8eb536 in map-array.h.
// @func 0x008eb440
Unk_928SetResult sub_08eb440(Unk_928Map* map, const Unk_928Entry* value)
{
    int32_t pos = map->LowerBound(value->key);
    Unk_928Entry* entries = map->entries;
    if ((uint64_t)pos < map->count && entries[pos].key == value->key) {
        entries[pos].index = value->index;
        return {entries + pos, true};
    }
    if (map->count >= map->capacity) {
        RECON_ASSERTF(false, "kEnableCapacityAsserts == 0", ".\\corelib/containers/map-array.h",
                      "Set", 249, "exceeded MapArray capacity of %u", map->capacity);
        return {map->entries + map->count, false};
    }
    for (int32_t i = (int32_t)map->count; i > pos; --i) {
        entries[i].key = entries[i-1].key;
        entries[i].index = entries[i-1].index;
    }
    entries[pos].key = value->key;
    entries[pos].index = value->index;
    ++map->count;
    return {entries + pos, true};
}

// @func 0x008eb340
void sub_08eb340()
{
    g_16b9658.entries = g_16b9410;
    g_16b9658.capacity = 0x49;
    g_16b9658.count = 0;
    for (int32_t i = 0; i < 0x49; ++i) {
        Unk_928Entry entry = {StringToStringId(g_1519620[i], true), i};
        sub_08eb440(&g_16b9658, &entry);
    }
}

// @func 0x008eb3d0
int32_t sub_08eb3d0(uint32_t id)
{
    uint64_t pos = g_16b9658.LowerBound(id);
    // INFERRED: a find step yielding the count when absent, then tested against the count.
    uint64_t found = (pos < g_16b9658.count && g_16b9658.entries[pos].key == id) ? pos : g_16b9658.count;
    if (found != g_16b9658.count)
        return g_16b9658.entries[found].index;
    return -1;
}

// Static initialiser (slot 0x1555110). Only the index member is cleared.
// @func 0x008eb580
void sub_08eb580()
{
    for (auto& entry : g_16b9410)
        entry.index = 0;
    g_16b9658 = {};
}
