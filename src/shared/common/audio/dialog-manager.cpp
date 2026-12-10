// Original path: shared/src/common/audio/dialog-manager.cpp (__FILE__ string).
// TU 10, 0x0014710..0x00184ce, 91 functions; reconstructed by codex-third.

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/level.h"
#include "unk/simd-vec.h"

namespace Unk_0014750 {
// @func 0x00014750
void OnSymbolImported(uint64_t, uint64_t, uint32_t nid, uint64_t, uint64_t symbol) {
    g_001565d98.field_104 = 1;

    const int32_t count = g_001565d98.field_100;
    auto *slots = reinterpret_cast<uint64_t *>(g_001512a40 + 0x80);
    for (int64_t i = 0; i < count; ++i) {
        const uint64_t entry = slots[i];
        if (entry != 0 && *reinterpret_cast<const uint32_t *>(entry) == nid) {
            slots[i] = symbol;
            return;
        }
    }

    if (count > 0xf) {
        RECON_ASSERTF(false,
                      "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/dialog-manager.cpp",
                      "OnSymbolImported", 0x9f,
                      "Too many vox-dialog-modules loaded simultaneoulsy (max %d) -- ask the programmers to increase kMaxDialogModules.\n",
                      0x10);
        return;
    }

    slots[count] = symbol;
    ++g_001565d98.field_100;
}
} // namespace Unk_0014750

// @func 0x00014820
void sub_0014820(uint64_t, uint64_t, uint32_t nid) {
    g_001565d98.field_104 = 1;

    const int32_t count = g_001565d98.field_100;
    auto *slots = reinterpret_cast<uint64_t *>(g_001512a40 + 0x80);
    for (int32_t i = 0; i < count; ++i) {
        const uint64_t entry = slots[i];
        if (entry != 0 && *reinterpret_cast<const uint32_t *>(entry) == nid) {
            --g_001565d98.field_100;
            slots[i] = slots[count - 1];
            return;
        }
    }
}

// @func 0x00014880
void sub_0014880(uint64_t, uint64_t, uint64_t, intptr_t delta,
                 char *low, char *high) {
    const int32_t count = g_001565d98.field_100;
    auto *slots = reinterpret_cast<char **>(g_001565d98.field_80);
    for (int32_t i = 0; i < count; ++i) {
        char *q = slots[i];
        if (q < high && q >= low && q)
            slots[i] = q + delta;
    }
}

// @func 0x00014d30
int32_t sub_0014d30(void) {
    return 0x30;
}

// @func 0x00014f80
void sub_0014f80(void) {
    g_001565d98.field_106 = 0;
}

// @func 0x00018000
void sub_0018000(void *) {}

// @func 0x00018010
int32_t sub_0018010(const uint8_t *self) {
    return *reinterpret_cast<const int32_t *>(self + 0xa8);
}

// @func 0x00018020
bool sub_0018020(void *) {
    return true;
}

// @func 0x00018030
void sub_0018030(void *) {}

// @func 0x00018040
int32_t sub_0018040(void *) {
    return 0;
}

// @func 0x00018050
int32_t sub_0018050(void *) {
    return 0;
}

// @func 0x00018060
int32_t sub_0018060(void *) {
    return 0;
}

// @func 0x00018070
int32_t sub_0018070(void *) {
    return 0;
}

// @func 0x00018080
int32_t sub_0018080(void *) {
    return 0;
}

// @func 0x00018090
void sub_0018090(void *) {}

// @func 0x000180a0
void sub_00180a0(void *) {}

// @func 0x000180b0
void sub_00180b0(void *) {}

// @func 0x00018200
Unk_Vec4 sub_0018200(const uint8_t *self, StringId32 key, const Unk_Vec4 *def) {
    const uint8_t *owner = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (owner != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(owner + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079ec10(value, def);
    }
    return *def;
}

// @func 0x00018250
uint32_t sub_0018250(const uint8_t *self, StringId32 key) {
    const uint8_t *owner = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    uint32_t count = 0;
    if (owner != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(owner + 0x68);
        Unk_EntityDbRecord *record = sub_079eae0(table, key);
        while (record != sub_079eb30(table) && record->m_key == key) {
            ++count;
            record = reinterpret_cast<Unk_EntityDbRecord *>(
                reinterpret_cast<uint8_t *>(record) + sizeof(Unk_EntityDbRecord));
        }
    }
    return count;
}

// @func 0x000182c0
int32_t sub_00182c0(const uint8_t *self, StringId32 key, StringId32 *out,
                    int32_t maxCount, const StringId32 *def) {
    const uint8_t *owner = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    int32_t count = 0;
    if (owner != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(owner + 0x68);
        Unk_EntityDbRecord *record = sub_079eae0(table, key);
        if (record != sub_079eb30(table)) {
            do {
                if (record->m_key != key)
                    break;
                if (record->m_pValue != nullptr) {
                    const StringId32 value = sub_079eba0(record->m_pValue, def);
                    if (count < maxCount && *def != value)
                        out[count++] = value;
                }
                record = reinterpret_cast<Unk_EntityDbRecord *>(
                    reinterpret_cast<uint8_t *>(record) + sizeof(Unk_EntityDbRecord));
            } while (record != sub_079eb30(table));
        }
    }
    return count;
}
