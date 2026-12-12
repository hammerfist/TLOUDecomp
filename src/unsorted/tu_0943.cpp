// TU 943, 0x0926860..0x0926a2e, two functions. No source path string.
// Between composite-keyframe-controller.cpp and havok-alloc.cpp in gamelib/ndphys.
// INFERRED: select a value by surface name. The two tables have different strides.
#include "unk/game-ai.h"     // g_1519620
#include "unk/memory.h"
#include "unk/ndlib-util.h"

struct Unk_943Value {
    const char* text; // 0x67ddc7 tests the first byte
    uint32_t field_08;
    uint32_t field_0c;
};

template<class T>
struct Unk_943Table {
    struct Entry {
        uint32_t key;
        T value;
    };
    const Entry* entries;
    int32_t count;
};

static_assert(sizeof(Unk_943Table<uint32_t>::Entry) == 8, "short entry");
static_assert(sizeof(Unk_943Table<Unk_943Value>::Entry) == 24, "long entry");

template<class T>
static inline T SelectSurfaceValue(int32_t surface, const Unk_943Table<T>* table, bool fallback)
{
    // Signed upper bound only. The table index is zero-extended.
    const char* name = surface <= 0x48 ? g_1519620[uint32_t(surface)] : "invalid-data";
    const uint32_t id = StringToStringId(name, true);
    // UNRESOLVED: both stack buffers hold 256 matches, with no capacity check.
    T matches[256];
    int32_t n = 0;
    for (int32_t i = 0; i < table->count; ++i) {
        const auto& entry = table->entries[i];
        // An unconditional entry takes priority even over earlier matches.
        if (entry.key == 0xd80aac2d)
            return entry.value;
        if (entry.key == id)
            matches[n++] = entry.value;
    }
    if (n)
        return matches[sub_0c6f800() % n];
    if (table->count > 0 && fallback)
        return table->entries[0].value;
    return T{};
}

// @func 0x00926860
uint32_t sub_0926860(int32_t surface, const Unk_943Table<uint32_t>* table, bool fallback)
{
    return SelectSurfaceValue(surface, table, fallback);
}

// @func 0x00926920
Unk_943Value sub_0926920(int32_t surface, const Unk_943Table<Unk_943Value>* table, bool fallback)
{
    return SelectSurfaceValue(surface, table, fallback);
}
