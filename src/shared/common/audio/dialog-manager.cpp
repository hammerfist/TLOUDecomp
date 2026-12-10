// Original path: shared/src/common/audio/dialog-manager.cpp (__FILE__ string).
// TU 10, 0x0014710..0x00184ce, 91 functions; reconstructed by codex-third.

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/corelib-memory.h"
#include "unk/game-faction.h"
#include "unk/game-ai.h"
#include "unk/game-player.h"
#include "unk/job.h"
#include "unk/facts.h"
#include "unk/gamelib-script.h"
#include "unk/level.h"
#include "unk/state-script.h"
#include "unk/simd-vec.h"
#include "unk/sfx-process.h"
#include "unk/script.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"
#include "unk/msg.h"
#include "unk/region.h"
#include <string.h>

void *operator new(size_t size);
inline void *operator new(size_t, void *p) noexcept { return p; }
void *sub_0017420(void);
void *AllocRequest(void);
void RequestNextDialog(void *, const ConversationHandle *, void *, const void *, uint32_t, void *);
uint32_t sub_0015240(void *, const Unk_Conversation *, const uint32_t *, uint32_t, uint32_t *);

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

// INFERRED: 0x18-byte fact-map header and field widths from accesses at 0x148e0.
struct Unk_00148e0 {
    void *field_00;
    uint32_t field_08;
    uint32_t pad_0c;
    uint64_t field_10;
};
// @func 0x000148e0
int32_t sub_00148e0(DelayedDialogRequest *self, Unk_ProcessSpawnInfo *spawnInfo) {
    self->field_108 = nullptr;
    auto *info = reinterpret_cast<uint8_t *>(spawnInfo);
    auto *object = reinterpret_cast<uint8_t *>(self);
    if (*reinterpret_cast<void **>(info + 0xa0) == nullptr)
        return 0xcf10002;

    const int32_t baseResult = self->Process::vf_60(spawnInfo);
    if (baseResult > 0)
        return baseResult;

    self->m_flags = (self->m_flags & 0xff4fffff) | 0x100000;
    auto *frameInfo = reinterpret_cast<uint8_t *>(g_1524a70.field_18);
    self->field_b0 = reinterpret_cast<Clock *>(frameInfo + 0x90);
    const uint8_t *conversationData = *reinterpret_cast<const uint8_t *const *>(info + 0xa0);
    const float seconds = *reinterpret_cast<const float *>(conversationData + 0x10);
    self->field_100 = static_cast<int32_t>(seconds * g_00108aed0) +
                       *reinterpret_cast<int32_t *>(frameInfo + 0xa0);

    auto *conversation = reinterpret_cast<const ConversationHandle *>(info + 0x90);
    *reinterpret_cast<ConversationHandle *>(object + 0xc8) = *conversation;
    memcpy(object + 0xd8, conversationData, 0x20);
    self->field_f8 = nullptr;

    const auto *source = *reinterpret_cast<const Unk_00148e0 *const *>(info + 0xa8);
    if (source != nullptr && source->field_10 != 0) {
        const uint32_t capacity = static_cast<uint32_t>(source->field_08);
        auto *copy = reinterpret_cast<Unk_00148e0 *>(::operator new(0x18));
        memset(copy, 0, 0x18);
        self->field_f8 = copy;

        void *data = ::operator new[](static_cast<size_t>(capacity) * 0x18);
        for (uint32_t i = 0; i < capacity; ++i) {
            uint8_t *entry = reinterpret_cast<uint8_t *>(data) + 8 + static_cast<size_t>(i) * 0x18;
            *reinterpret_cast<uint64_t *>(entry) = 0;
            *reinterpret_cast<uint32_t *>(entry + 0xc) = 0;
        }
        copy->field_00 = data;
        copy->field_08 = capacity;
        copy->field_10 = 0;

        if (copy != source) {
            if (copy->field_08 < source->field_10)
                RECON_ASSERT_FAIL("m_capacity >= other.m_count",
                                  "../../shared/src\\corelib/containers/map-array.h",
                                  "Copy", "", 0xaa);
            const uint64_t count = copy->field_08 < source->field_10
                                      ? copy->field_08 : source->field_10;
            copy->field_10 = count;
            memcpy(copy->field_00, source->field_00, static_cast<size_t>(count) * 0x18);
        }
    }

    self->field_108 = *reinterpret_cast<void **>(info + 0xb0);
    return 0;
}
// @func 0x00014710
void sub_0014710(uint8_t *self) {
    memset(self + 8, 0, 0x10);
    *reinterpret_cast<uint32_t *>(self + 0x18) = 0x58749ac4;
    *reinterpret_cast<const char **>(self + 0x20) = g_00108afa0;
    *reinterpret_cast<uint32_t *>(self + 0x28) = 0;
    *reinterpret_cast<void **>(self) = vt_01474148 + 2;
}
// @func 0x00014b10
void sub_0014b10(Process *self, intptr_t delta, uintptr_t lo, uintptr_t hi) {
    char **member = reinterpret_cast<char **>(reinterpret_cast<uint8_t *>(self) + 0xf8);
    char *low = reinterpret_cast<char *>(lo);
    char *high = reinterpret_cast<char *>(hi);
    if (*member != nullptr) {
        char **nested = reinterpret_cast<char **>(*member);
        char *p = *nested;
        if (p < high && p >= low && p)
            *nested = p + delta;
    }

    char *p = *member;
    if (p < high && p >= low && p)
        *member = p + delta;

    self->Process::vf_10(delta, lo, hi);
}

// @func 0x00014b60
void sub_0014b60(const uint8_t *self) {
    const uint8_t *clock = *reinterpret_cast<const uint8_t *const *>(self + 0xb0);
    const int32_t frame = *reinterpret_cast<const int32_t *>(clock + 0x10);
    const int32_t limit = *reinterpret_cast<const int32_t *>(self + 0x100);
    if (frame >= limit)
        sub_0a7f5b0(reinterpret_cast<Process *>(const_cast<uint8_t *>(self)));
}
// @func 0x00014b80
void sub_0014b80(Process *self) {
    self->Process::vf_158();
    uint8_t *bytes = reinterpret_cast<uint8_t *>(self);
    if ((bytes[0x40] & 0x80) == 0)
        return;
    RequestNextDialog(nullptr,
                      reinterpret_cast<const ConversationHandle *>(bytes + 0xc8),
                      bytes + 0xd8,
                      *reinterpret_cast<const void *const *>(bytes + 0xf8), 0,
                      *reinterpret_cast<void **>(bytes + 0x108));
}

// @func 0x00014bd0
void RequestNextDialog(void *, const ConversationHandle *conversation, void *arg2,
                       const void *facts, uint32_t flags, void *context) {
    if (*reinterpret_cast<const uint8_t *>(g_001566e08 + 0xa0c) != 0) {
        RECON_ASSERTF(false, "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/dialog-manager.cpp",
                      "RequestNextDialog", 0x5d3, "ah ha! reentrant requests!");
        return;
    }

    uint8_t *request = reinterpret_cast<uint8_t *>(sub_0017420());
    *reinterpret_cast<uint32_t *>(request) = 4;
    *reinterpret_cast<void **>(request + 8) =
        *reinterpret_cast<void **>(g_001622008 + 0x38);
    *reinterpret_cast<ConversationHandle *>(request + 0x10) = *conversation;
    *reinterpret_cast<void **>(request + 0x20) = arg2;
    *reinterpret_cast<void **>(request + 0x30) = context;
    *reinterpret_cast<uint8_t *>(request + 0x38) = static_cast<uint8_t>(flags);
    sub_0024380(request, facts);
    sub_0024560(g_001566e08, request);
}

// @func 0x00017bd0
uint32_t sub_0017bd0(void) {
    return *reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(&g_001565d98) + 0x10c);
}

// @func 0x00017be0
uint32_t sub_0017be0(void) {
    return *reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(&g_001565d98) + 0x110);
}

// @func 0x00017bf0
void sub_0017bf0(void *, uint32_t key) {
    const int32_t count = g_001565d98.field_100;
    if (count <= 0)
        return;

    const uint32_t frame = *reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(g_1524a70.field_18) + 0x58);
    for (int32_t i = 0; i < count; ++i) {
        const uintptr_t tableAddress = static_cast<uintptr_t>(g_001565d98.field_80[i]) + 8;
        auto *entry = static_cast<uint8_t *>(sub_0bbdbf0(
            reinterpret_cast<const Unk_DcHashTable *>(tableAddress), key));
        if (entry != nullptr) {
            *reinterpret_cast<uint32_t *>(entry + 0x24) = *reinterpret_cast<const uint32_t *>(
                reinterpret_cast<const uint8_t *>(g_1524a70.field_00) + 0x2eac);
            *reinterpret_cast<uint32_t *>(entry + 0x20) = frame;
        }
    }
}

// @func 0x00017b70
void sub_0017b70(void *, Unk_BoxedValue *out, Unk_VoxRemap *const *remaps, int32_t count) {
    int32_t result = static_cast<int32_t>(0xc0000000u);
    if (count > 0) {
        const uint32_t frame = *reinterpret_cast<const uint32_t *>(
            reinterpret_cast<const uint8_t *>(g_1524a70.field_00) + 0x2eac);
        for (int32_t i = 0; i < count; ++i) {
            const uint64_t packed = *reinterpret_cast<const uint64_t *>(
                reinterpret_cast<const uint8_t *>(remaps[i]) + 0x20);
            if (static_cast<uint32_t>(packed >> 32) == frame) {
                const int32_t candidate = static_cast<int32_t>(packed);
                if (result < candidate)
                    result = candidate;
            }
        }
    }
    *reinterpret_cast<uint32_t *>(&out->m_value) = static_cast<uint32_t>(result);
    out->m_type = 2;
}

// @func 0x00017ee0
void sub_0017ee0(void *) {}

// @func 0x00017ef0
void sub_0017ef0(void *self) {
    ::operator delete(self);
}

// @func 0x00017f00
void sub_0017f00(void *) {}

// @func 0x00017f10
void sub_0017f10(void *) {}

// @func 0x00017f20
void sub_0017f20(void *) {}

// @func 0x00017fb0
void sub_0017fb0(void *) {}

// @func 0x00017fc0
bool sub_0017fc0(const uint8_t *self) {
    return (self[0x42] & 8) == 0;
}

// @func 0x00017fd0
uint32_t sub_0017fd0(void *) {
    return 0;
}

// @func 0x00017fe0
void *sub_0017fe0(const uint8_t *self) {
    return *reinterpret_cast<void *const *>(self + 0x78);
}

// @func 0x00017ff0
uint32_t sub_0017ff0(void *) {
    return 0;
}

// @func 0x000180c0
bool sub_00180c0(const uint8_t *self, uint32_t key, const bool *defaultValue) {
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (object != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(object + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079eb50(value, defaultValue);
    }
    return *defaultValue != false;
}

// @func 0x00018100
int32_t sub_0018100(const uint8_t *self, uint32_t key, const int32_t *defaultValue) {
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (object != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(object + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079eb40(value, defaultValue);
    }
    return *defaultValue;
}

// @func 0x00018140
float sub_0018140(const uint8_t *self, uint32_t key, const float *defaultValue) {
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (object != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(object + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079ebe0(value, defaultValue);
    }
    return *defaultValue;
}

// @func 0x00018180
uint32_t sub_0018180(const uint8_t *self, uint32_t key, const uint32_t *defaultValue) {
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (object != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(object + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079eba0(value, defaultValue);
    }
    return *defaultValue;
}

// @func 0x000181c0
const char *sub_00181c0(const uint8_t *self, uint32_t key, const char *const *defaultValue) {
    const uint8_t *object = *reinterpret_cast<const uint8_t *const *>(self + 0x58);
    if (object != nullptr) {
        const auto *table = *reinterpret_cast<const Unk_EntityDbTable *const *>(object + 0x68);
        const Unk_EntityDbValue *value = sub_079ea80(table, key);
        if (value != nullptr)
            return sub_079ebd0(value, defaultValue);
    }
    return *defaultValue;
}

bool sub_0015160(Process *, void *);

// @func 0x00014d40
void sub_0014d40(void) {
    uint8_t *manager = reinterpret_cast<uint8_t *>(&g_001565d98);
    *reinterpret_cast<int32_t *>(manager + 0x100) = 0;
    manager[0x104] = 1;
    manager[0x105] = 0;
    *reinterpret_cast<int32_t *>(manager + 0x110) = 0;
    *reinterpret_cast<uint64_t *>(manager + 0x108) = 0;

    if (sub_0c7d010(0x2c) != 0) {
        uint8_t *observer = reinterpret_cast<uint8_t *>(::operator new(0x30));
        *reinterpret_cast<void **>(manager + 0x78) = observer;
        memset(observer + 8, 0, 0x10);
        *reinterpret_cast<uint32_t *>(observer + 0x18) = 0x58749ac4;
        *reinterpret_cast<const char **>(observer + 0x20) = g_00108afa0;
        *reinterpret_cast<uint32_t *>(observer + 0x28) = 0;
        *reinterpret_cast<void **>(observer) = vt_01474148 + 2;
        sub_0bba720(reinterpret_cast<Unk_ScriptObserver *>(observer));
    }

    int32_t defaultValue = 0;
    sub_0bcba40(reinterpret_cast<int32_t *>(manager + 0x114), &defaultValue);
    sub_06fb9e0(reinterpret_cast<Unk_SsAudioPrefetch *>(manager));

    const uint64_t allocationSize = sub_0c7d010(0x32);
    if (allocationSize != 0) {
        Unk_AllocContext context;
        context.field_00 = 5;
        void *memory = sub_0c812c0(allocationSize, &context, 8);
        // INFERRED: stack-local allocator object size from its surrounding locals.
        uint8_t allocatorStorage[0x108];
        Unk_Allocator *allocator = reinterpret_cast<Unk_Allocator *>(allocatorStorage);
        sub_0c7e9d0(allocator, nullptr);
        sub_0c7ec20(allocator, memory, allocationSize);
        PushAllocator(allocator, g_00108afa0, 0, g_00108afa0);

        // INFERRED: 0x400-byte error buffer spans to the allocator local; no bound is passed.
        char errorBuffer[0x400];
        errorBuffer[0] = 0;
        if (!sub_06fb9f0(reinterpret_cast<Unk_SsAudioPrefetch *>(manager),
                         "rulebook-audio-precache.txt", 0x7f, errorBuffer)) {
            sub_0c84610(6);
            sub_0c84a70("Unable to read %s - audio prefetching disabled\n", errorBuffer);
        }

        PopAllocator();
        sub_0c7ea10(allocator);
    }

    sub_06fdfe0();
    sub_0063360(0);
    memcpy(manager + 0x118, g_00108aee0, 0x10);
    memcpy(manager + 0x128, g_00108aef0, 0x10);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_c8, sub_0015160, nullptr);
    manager[0x106] = 1;
}
// @func 0x00014f30
void sub_0014f30(void) {
    memcpy(g_001565d98.field_118, g_00108af00, 0x10);
    memcpy(g_001565d98.field_118 + 0x10, g_00108af10, 0x10);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_c8, sub_0015160, nullptr);
}

// @func 0x00014f90
bool sub_0014f90(void) {
    return g_001565d98.field_106;
}

// @func 0x00014fa0
void sub_0014fa0(void) {}

// @func 0x00014fb0
bool sub_0014fb0(void *, uint32_t settingId) {
    if (g_001565d98.field_114 != 0 && g_001565d98.field_114 != static_cast<int32_t>(settingId))
        return false;

    const int32_t value = static_cast<int32_t>(settingId);
    const int32_t duration = 0x1e;
    g_001565d98.field_114 = value;
    sub_0bca5c0(0xf2bc9716, &g_001565d98.field_114, &value, 0x64, &duration, g_00108aed4);
    return true;
}

// @func 0x00015020
bool sub_0015020(void *, uint8_t slot) {
    if (slot > 0xf)
        return true;
    return reinterpret_cast<const uint8_t *>(&g_001565d98)[0x119 + static_cast<size_t>(slot) * 2] == 0;
}

// @func 0x00015040
void sub_0015040(void *, uint8_t slot, bool enabled) {
    if (slot <= 0xf)
        reinterpret_cast<uint8_t *>(&g_001565d98)[0x119 + static_cast<size_t>(slot) * 2] =
            static_cast<uint8_t>(enabled) ^ 1;
}

// @func 0x00015060
void sub_0015060(void) {
    FactDictionary *dictionary = GetDictionary(g_1643645, 0x27e5a0d9);
    if (dictionary != nullptr)
        *reinterpret_cast<uint64_t *>(reinterpret_cast<uint8_t *>(dictionary) + 0x10) = 0;

    sub_0063360(0);
    memcpy(g_001565d98.field_118, g_00108af20, 0x10);
    memcpy(g_001565d98.field_118 + 0x10, g_00108af30, 0x10);
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_c8, sub_0015160, nullptr);
    sub_04f9690(g_0015eed78);
}

// @func 0x000150e0
void sub_00150e0(void *, uint32_t mode) {
    if (mode < 3) {
        sub_0063360(1);
        memcpy(g_001565d98.field_118, g_00108af40, 0x10);
        memcpy(g_001565d98.field_118 + 0x10, g_00108af50, 0x10);
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_c8, sub_0015160, nullptr);
        return;
    }
    if (mode == 3) {
        sub_0063360(3);
        return;
    }
    if (mode == 4)
        sub_0063360(2);
}

// @func 0x00015160
bool sub_0015160(Process *process, void *) {
    Character *character = sub_0095ba0(process);
    if (character != nullptr)
        sub_009c830(character);
    return true;
}

// @func 0x00015180
bool sub_0015180(void *, uint32_t id) {
    const auto *ids = reinterpret_cast<const uint32_t *>(g_001565d50);
    return (ids[0] == id) | (ids[1] == id) | (ids[2] == id) | (ids[3] == id);
}

// @func 0x000151b0
bool sub_00151b0(void *, uint32_t id) {
    const auto *ids = reinterpret_cast<const uint32_t *>(g_001565d50);
    return (ids[1] == id) | (ids[2] == id) | (ids[3] == id);
}

// @func 0x000151d0
uint32_t sub_00151d0(void *self, const ConversationHandle *handle) {
    const uint32_t defaultResult = 1;
    if (handle == nullptr || handle->m_id == 0)
        return defaultResult;

    const auto *record = reinterpret_cast<const uint8_t *>(handle->m_pRecord);
    if (*reinterpret_cast<const uint32_t *>(record + 4) != handle->m_id)
        return defaultResult;

    const Unk_Conversation *params = sub_06fdd60(handle);
    uint32_t speakerIds[16] = {};
    speakerIds[0] = *reinterpret_cast<const uint32_t *>(record + 8);
    return sub_0015240(self, params, g_00108b5c0, 0, speakerIds);
}

// INFERRED: local overlays for values returned by the imported dialogue-module hash tables.
// The touched offsets and the 0x10-byte array stride are from 0x15240.
struct Unk_0015240Data {
    uint8_t pad_00[4];
    int32_t field_04;
    void *field_08;
    uint8_t pad_10[8];
    void *field_18;
};
struct Unk_0015240ArrayEntry {
    uint64_t field_00;
    void *field_08;
};

// @func 0x00015240
uint32_t sub_0015240(void *self, const Unk_Conversation *params, const uint32_t *table,
                     uint32_t depth, uint32_t *speakerIds) {
    const uint32_t initialBit = 1u << (table[0] & 0x1f);
    const uint32_t key = params->field_0c.m_value;
    if (key == 0)
        return 1;

    const auto *knownIds = reinterpret_cast<const uint32_t *>(g_001565d50);
    const uint32_t candidateId = params->field_04.m_value;
    uint32_t matchedSlot = 0;
    while (matchedSlot < 4 && knownIds[matchedSlot] != candidateId)
        ++matchedSlot;
    if (matchedSlot == 4)
        return initialBit;

    const uint32_t *row = reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(g_00108b5c0) + static_cast<size_t>(matchedSlot) * 0x10);
    uint32_t bits = initialBit | (1u << (table[matchedSlot] & 0x1f));
    if (g_001565d98.field_100 <= 0)
        return bits;

    int32_t moduleIndex = 0;
    while (moduleIndex < g_001565d98.field_100) {
        const uintptr_t tableAddress = static_cast<uintptr_t>(g_001565d98.field_80[moduleIndex]) + 8;
        const auto *moduleTable = reinterpret_cast<const Unk_DcHashTable *>(tableAddress);
        const auto *entry = reinterpret_cast<const Unk_0015240Data *>(sub_0bbdbf0(moduleTable, key));
        if (entry == nullptr) {
            ++moduleIndex;
            continue;
        }

        const auto *special = reinterpret_cast<const uint8_t *>(entry->field_18);
        const uint32_t *overrideIds = nullptr;
        if (special != nullptr)
            overrideIds = *reinterpret_cast<const uint32_t *const *>(special + 8);
        if (overrideIds != nullptr) {
            const auto *overrideArray = reinterpret_cast<const uint8_t *>(overrideIds);
            const int32_t overrideCount = *reinterpret_cast<const int32_t *>(overrideArray);
            if (overrideCount <= 0)
                return bits;

            const uint32_t *values = *reinterpret_cast<const uint32_t *const *>(overrideArray + 8);
            for (int32_t i = 0; i < overrideCount; ++i) {
                int32_t idIndex = -1;
                for (int32_t j = 0; j < 4; ++j) {
                    if (knownIds[j] == values[i]) {
                        idIndex = j;
                        break;
                    }
                }

                // UNRESOLVED: the original indexes table[-1] when the override ID is unmatched.
                const uintptr_t shiftAddress = reinterpret_cast<uintptr_t>(table) +
                                               static_cast<intptr_t>(idIndex) * 4;
                const uint8_t shift = *reinterpret_cast<const uint8_t *>(shiftAddress);
                bits |= 1u << (shift & 0x1f);
            }
            return bits;
        }

        const int32_t childCount = entry->field_04;
        const auto *entries = reinterpret_cast<const Unk_0015240ArrayEntry *>(entry->field_08);
        for (int32_t i = 0; i < childCount; ++i) {
            const auto *child = reinterpret_cast<const Unk_Conversation *>(entries[i].field_08);
            if (child == nullptr)
                continue;

            ++depth;
            if (depth > 0xf)
                continue;

            uint32_t derivedTable[4];
            for (uint32_t j = 0; j < 4; ++j) {
                const int32_t sourceIndex = static_cast<int32_t>(row[j]);
                const uintptr_t sourceAddress = reinterpret_cast<uintptr_t>(table) +
                                                static_cast<intptr_t>(sourceIndex) * 4;
                derivedTable[j] = *reinterpret_cast<const uint32_t *>(sourceAddress);
            }
            speakerIds[depth] = key;
            bits |= sub_0015240(self, child, derivedTable, depth, speakerIds);
        }

        ++moduleIndex;
    }
    return bits;
}

// INFERRED: local views of the sorted 0x18-byte entries and the pointer/count container at 0x158b0.
struct Unk_00158b0Entry {
    uint32_t field_00;
    uint32_t pad_04;
    uint8_t field_08[0x10];
};
struct Unk_00158b0Array {
    Unk_00158b0Entry *field_00;
    uint8_t pad_08[8];
    uint64_t field_10;
};

// @func 0x000158b0
bool sub_00158b0(Unk_00158b0Array *array, const uint32_t *key) {
    const uint32_t value = *key;
    uint64_t remaining = array->field_10;
    int32_t first = 0;

    while (static_cast<int32_t>(remaining) > 0) {
        const int32_t half = static_cast<int32_t>(remaining) / 2;
        const int32_t middle = first + half;
        if (array->field_00[middle].field_00 >= value) {
            remaining = static_cast<uint32_t>(half);
        } else {
            first = middle + 1;
            remaining = static_cast<uint32_t>(static_cast<int32_t>(remaining) - half - 1);
        }
    }

    const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(first));
    if (index >= array->field_10 || array->field_00[first].field_00 != value)
        return false;

    if (first < 0)
        return true;
    for (uint64_t source = index + 1; source < array->field_10; ++source) {
        array->field_00[source - 1].field_00 = array->field_00[source].field_00;
        memcpy(array->field_00[source - 1].field_08, array->field_00[source].field_08, 0x10);
    }
    --array->field_10;
    return true;
}

// @func 0x00015af0
int32_t sub_0015af0(const uint8_t *entry, const uint8_t *array) {
    const uint64_t count = *reinterpret_cast<const uint64_t *>(array + 0x10);
    const auto *entries = *reinterpret_cast<const uint8_t *const *>(array);
    const uintptr_t end = reinterpret_cast<uintptr_t>(entries) + count * 0x18;
    if (reinterpret_cast<uintptr_t>(entry) == end)
        return 0;
    return sub_0bed100(reinterpret_cast<const BoxedValue *>(entry + 8), 0);
}

// @func 0x00015b20
Process *sub_0015b20(const uint8_t *entry, const uint8_t *array) {
    const uint64_t count = *reinterpret_cast<const uint64_t *>(array + 0x10);
    const auto *entries = *reinterpret_cast<const uint8_t *const *>(array);
    const uintptr_t end = reinterpret_cast<uintptr_t>(entries) + count * 0x18;
    if (reinterpret_cast<uintptr_t>(entry) == end)
        return nullptr;

    const int32_t id = sub_0bed100(reinterpret_cast<const BoxedValue *>(entry + 8), 0);
    if (id == 0)
        return nullptr;
    return sub_07eaa10(static_cast<StringId32>(id));
}

// @func 0x00015b60
Process *sub_0015b60(uint32_t key, const Unk_00158b0Array *array) {
    const uint64_t count = array->field_10;
    int32_t remaining = static_cast<int32_t>(count);
    int32_t first = 0;
    while (remaining > 0) {
        const int32_t half = remaining / 2;
        const int32_t middle = first + half;
        if (array->field_00[middle].field_00 >= key) {
            remaining = half;
        } else {
            first = middle + 1;
            remaining = remaining - half - 1;
        }
    }

    const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(first));
    if (index >= count || array->field_00[first].field_00 != key)
        return nullptr;
    if (index == count)
        return nullptr;

    const int32_t id = sub_0bed100(
        reinterpret_cast<const BoxedValue *>(array->field_00[first].field_08), 0);
    if (id == 0)
        return nullptr;
    return sub_07eaa10(static_cast<StringId32>(id));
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

// @func 0x00016480
void sub_0016480(void *, bool enabled, const uint8_t *context) {
    if (!enabled)
        return;

    const auto *lambda = *reinterpret_cast<const Unk_ScriptLambda *const *>(context + 0x30);
    if (lambda != nullptr)
        (void)sub_0bbd9e0(lambda, 0, nullptr);
}

// @func 0x00016820
void sub_0016820(void *, bool enabled, const uint8_t *context) {
    if (!enabled)
        return;

    const int32_t count = g_001565d98.field_100;
    if (count <= 0)
        return;

    const uint32_t key = *reinterpret_cast<const uint32_t *>(context + 0x30);
    const uint32_t frame = *reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(g_1524a70.field_18) + 0x58);
    for (int32_t i = 0; i < count; ++i) {
        const uintptr_t tableAddress = static_cast<uintptr_t>(g_001565d98.field_80[i]) + 8;
        auto *entry = static_cast<uint8_t *>(sub_0bbdbf0(
            reinterpret_cast<const Unk_DcHashTable *>(tableAddress), key));
        if (entry != nullptr) {
            *reinterpret_cast<uint32_t *>(entry + 0x24) = *reinterpret_cast<const uint32_t *>(
                reinterpret_cast<const uint8_t *>(g_1524a70.field_00) + 0x2eac);
            *reinterpret_cast<uint32_t *>(entry + 0x20) = frame;
        }
    }
}

// @func 0x000169b0
void *AllocRequest(void) {
    const uint8_t *requestConfig = g_001622008;
    const uint64_t threadOwnerTag = 0x4000000000000000ull;
    auto *lock = reinterpret_cast<volatile uint8_t *>(g_001567820);

    if (requestConfig[0x13] == 0) {
        int64_t owner = GetActiveJobId();
        if (owner < 0) {
            Unk_Thread thread = GetCurrent();
            owner = static_cast<int64_t>(reinterpret_cast<uintptr_t>(sub_0c823a0(&thread)) |
                                         threadOwnerTag);
        }

        auto *ownerWord = reinterpret_cast<volatile uint64_t *>(lock);
        for (;;) {
            const uint64_t current = *ownerWord;
            if (current == static_cast<uint64_t>(owner))
                break;
            uint64_t expected = 0;
            if (!__atomic_compare_exchange_n(ownerWord, &expected, static_cast<uint64_t>(owner),
                                             false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
                continue;
            break;
        }
        ++*reinterpret_cast<volatile uint32_t *>(lock + 0x10);
        __builtin_ia32_lfence();
    }

    Unk_AllocContext allocContext = {0x41};
    auto *request = static_cast<uint8_t *>(sub_0c81190(0x38, &allocContext));
    sub_0024170(request);
    if (request == nullptr) {
        RECON_ASSERTF(request != nullptr, "pRequest", "../../shared/src\\common/audio/vox.h",
                      "AllocRequest", 0xfa,
                      "Out of single-game-frame memory allocating a VoxRequestQueue::Request!");
    }

    if (*reinterpret_cast<volatile uint64_t *>(lock) != 0) {
        __builtin_ia32_sfence();
        int64_t owner = GetActiveJobId();
        if (owner < 0) {
            Unk_Thread thread = GetCurrent();
            owner = static_cast<int64_t>(reinterpret_cast<uintptr_t>(sub_0c823a0(&thread)) |
                                         threadOwnerTag);
        }
        if (*reinterpret_cast<volatile uint64_t *>(lock) == static_cast<uint64_t>(owner)) {
            auto *depth = reinterpret_cast<volatile uint32_t *>(lock + 0x10);
            --*depth;
            if (*depth == 0)
                __atomic_exchange_n(reinterpret_cast<volatile uint64_t *>(lock), 0,
                                    __ATOMIC_SEQ_CST);
        }
    }
    return request;
}

// @func 0x000168b0
void RequestDialogInternal(void *, uint32_t flags, const FactDictionary *facts,
                           const ConversationHandle *conversation, void *context) {
    if (*reinterpret_cast<const uint8_t *>(g_001566e08 + 0xa0c) != 0) {
        RECON_ASSERTF(false, "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/dialog-manager.cpp",
                      "RequestDialogInternal", 0x4f7, "ah ha! reentrant requests!");
        return;
    }

    auto *request = static_cast<uint8_t *>(AllocRequest());
    *reinterpret_cast<uint32_t *>(request) = 3;
    *reinterpret_cast<void **>(request + 8) =
        *reinterpret_cast<void **>(g_001622008 + 0x38);
    *reinterpret_cast<ConversationHandle *>(request + 0x10) = *conversation;
    sub_00241a0(request, facts);
    *reinterpret_cast<void **>(request + 0x28) = context;
    *reinterpret_cast<uint32_t *>(request + 0x30) = flags;
    sub_0024560(g_001566e08, request);
}

// @func 0x000170b0
void RequestDialog(void *manager, uint32_t flags, int32_t numSpeakers,
                   const uint32_t *speakerIds, const FactDictionary *initialFacts,
                   const ConversationHandle *conversation, void *context) {
    void *releaseContext = const_cast<FactDictionary *>(initialFacts);
    {
        ScopedTempAllocator temp(g_00108afa0, 0, g_00108afa0);

        RECON_ASSERTF(numSpeakers > 0, "numSpeakers > 0",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/dialog-manager.cpp",
                      "RequestDialog", 0x573,
                      "DialogManager::RequestDialog(): You must supply at least one speaker.");

        if (numSpeakers >= 5)
            numSpeakers = 4;

        FactDictionary *contextFacts = sub_077c0f0(g_1643645, initialFacts, 4);
        if (contextFacts == nullptr) {
            RECON_ASSERTF(contextFacts != nullptr, "pContextFacts",
                          "c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/dialog-manager.cpp",
                          "RequestDialog", 0x578,
                          "DialogManager::RequestDialog(): Out of memory growing fact dictionary");
        } else {
            for (int32_t i = 0; i < numSpeakers; ++i) {
                FactEntry entry;
                Unk_BoxedValue speakerValue;
                entry.m_key = *reinterpret_cast<const uint32_t *>(g_001565d50 + i * sizeof(uint32_t));
                *reinterpret_cast<uint32_t *>(&speakerValue) = speakerIds[i];
                speakerValue.m_type = 3;
                sub_0becd80(Unk_AsBoxed(&entry.m_value), Unk_AsBoxed(&speakerValue));
                sub_0007480(contextFacts, &entry);
            }

            RequestDialogInternal(manager, flags, contextFacts, conversation, context);
            releaseContext = nullptr;
        }
    }

    if (releaseContext != nullptr)
        sub_0735fb0(releaseContext, flags, false);
}

// @func 0x00016fc0
void sub_0016fc0(void *, uint32_t flags, const FactDictionary *facts,
                  const ConversationHandle *conversation, void *context) {
    void *releaseContext = context;
    {
        ScopedTempAllocator temp(g_00108afa0, 0, g_00108afa0);
        const auto *firstSpeaker = sub_077c4c0(g_1643645, *reinterpret_cast<const uint32_t *>(g_001565d50),
                                               facts);
        if (firstSpeaker == nullptr) {
            sub_0776d40(&g_1642b90,
                        "Dialog request '%s': no 'speaker found in context facts dict\n",
                        g_00108afa0);
        } else {
            if (sub_077c4c0(g_1643645,
                            *reinterpret_cast<const uint32_t *>(g_001565d50 + 4), facts) != nullptr &&
                sub_077c4c0(g_1643645,
                            *reinterpret_cast<const uint32_t *>(g_001565d50 + 8), facts) != nullptr) {
                (void)sub_077c4c0(g_1643645,
                                  *reinterpret_cast<const uint32_t *>(g_001565d50 + 12), facts);
            }
            RequestDialogInternal(nullptr, flags, facts, conversation, context);
            releaseContext = nullptr;
        }
    }

    if (releaseContext != nullptr)
        sub_0735fb0(releaseContext, flags, false);
}

// @func 0x00017270
void sub_0017270(void *, uint32_t flags, const uint8_t *speaker,
                 const FactDictionary *facts, const ConversationHandle *conversation,
                 void *context) {
    const uint32_t speakerId = *reinterpret_cast<const uint32_t *>(speaker + 0xa8);
    RequestDialog(const_cast<FactDictionary *>(facts), flags, 1, &speakerId, facts,
                  conversation, context);
}

// @func 0x000172b0
void sub_00172b0(void *manager, uint32_t flags, const Process *firstSpeaker,
                 const Process *secondSpeaker, const FactDictionary *facts,
                 const ConversationHandle *conversation, void *context) {
    const uint32_t speakerIds[2] = {
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(firstSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(secondSpeaker) + 0xa8),
    };
    RequestDialog(manager, flags, 2, speakerIds, facts, conversation, context);
}

// @func 0x000172f0
void sub_00172f0(void *manager, uint32_t flags, const Process *firstSpeaker,
                 const Process *secondSpeaker, const Process *thirdSpeaker,
                 const FactDictionary *facts, const ConversationHandle *conversation,
                 void *context) {
    const uint32_t speakerIds[3] = {
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(firstSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(secondSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(thirdSpeaker) + 0xa8),
    };
    RequestDialog(manager, flags, 3, speakerIds, facts, conversation, context);
}

// @func 0x00017340
void sub_0017340(void *manager, uint32_t flags, const Process *firstSpeaker,
                 const Process *secondSpeaker, const Process *thirdSpeaker,
                 const Process *fourthSpeaker, const FactDictionary *facts,
                 const ConversationHandle *conversation, void *context) {
    const uint32_t speakerIds[4] = {
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(firstSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(secondSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(thirdSpeaker) + 0xa8),
        *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(fourthSpeaker) + 0xa8),
    };
    RequestDialog(manager, flags, 4, speakerIds, facts, conversation, context);
}

// @func 0x000173a0
void sub_00173a0(void *manager, uint32_t flags, Unk_SpeakerSelector *selector,
                 const FactDictionary *facts, void *context) {
    const uint32_t count = selector->m_numSpeakers;
    if (count != 0) {
        selector->vf_08();
        RequestDialog(manager, flags, count, selector->m_speakers, facts,
                      &g_16207d0, context);
    } else if (context != nullptr) {
        sub_0735fb0(context, flags, false);
    }
}

// @func 0x00017420
void *sub_0017420(void) {
    const uint8_t *requestConfig = g_001622008;
    const uint64_t threadOwnerTag = 0x4000000000000000ull;
    auto *lock = reinterpret_cast<volatile uint8_t *>(g_001567820);

    if (requestConfig[0x13] == 0) {
        int64_t owner = GetActiveJobId();
        if (owner < 0) {
            Unk_Thread thread = GetCurrent();
            owner = static_cast<int64_t>(reinterpret_cast<uintptr_t>(sub_0c823a0(&thread)) |
                                         threadOwnerTag);
        }

        auto *ownerWord = reinterpret_cast<volatile uint64_t *>(lock);
        for (;;) {
            const uint64_t current = *ownerWord;
            if (current == static_cast<uint64_t>(owner))
                break;
            uint64_t expected = 0;
            if (!__atomic_compare_exchange_n(ownerWord, &expected, static_cast<uint64_t>(owner),
                                             false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
                continue;
            break;
        }
        ++*reinterpret_cast<volatile uint32_t *>(lock + 0x10);
        __builtin_ia32_lfence();
    }

    Unk_AllocContext allocContext = {0x41};
    auto *request = sub_0c81190(0x40, &allocContext);
    // Preserve the observed call order: the request initializer runs before the null assert.
    sub_0024350(request);
    if (request == nullptr) {
        RECON_ASSERTF(request != nullptr, "pRequest", "../../shared/src\\common/audio/vox.h",
                      "AllocRequest", 0xfa,
                      "Out of single-game-frame memory allocating a VoxRequestQueue::Request!");
    }

    if (*reinterpret_cast<volatile uint64_t *>(lock) != 0) {
        __builtin_ia32_sfence();
        int64_t owner = GetActiveJobId();
        if (owner < 0) {
            Unk_Thread thread = GetCurrent();
            owner = static_cast<int64_t>(reinterpret_cast<uintptr_t>(sub_0c823a0(&thread)) |
                                         threadOwnerTag);
        }
        if (*reinterpret_cast<volatile uint64_t *>(lock) == static_cast<uint64_t>(owner)) {
            auto *depth = reinterpret_cast<volatile uint32_t *>(lock + 0x10);
            --*depth;
            if (*depth == 0)
                __atomic_exchange_n(reinterpret_cast<volatile uint64_t *>(lock), 0,
                                    __ATOMIC_SEQ_CST);
        }
    }
    return request;
}

// INFERRED: local callback accumulator passed only from TU 10's region-tag traversal.
struct Unk_0017920_Context {
    Unk_Region *field_00[8];
    uint32_t field_40[8];
    Unk_Region *field_60[8];
    uint32_t field_a0[8];
    uint32_t field_c0;
    uint32_t field_c4;
};

// @func 0x00017920
bool sub_0017920(Unk_Region *region, void *, Unk_0017920_Context *context) {
    if (region != nullptr && context != nullptr) {
        uint32_t value = 0;
        if (sub_0805ff0(region, 0xcc2cd4bc, &value) && value != 0 &&
            context->field_c4 <= 7) {
            context->field_60[context->field_c4] = region;
            context->field_a0[context->field_c4] = value;
            ++context->field_c4;
        }

        value = 0;
        if (sub_0805ff0(region, 0xb03dbac2, &value) && value != 0 &&
            context->field_c0 <= 7) {
            context->field_00[context->field_c0] = region;
            context->field_40[context->field_c0] = value;
            ++context->field_c0;
        }
    }
    return true;
}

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

// @func 0x00014cd0 sym=_ZN20DelayedDialogRequest12$TypeFactoryEPvS0_
void *DelayedDialogRequest::$TypeFactory(void *, void *existing) {
    void *memory = existing;
    if (memory == nullptr)
        memory = ::operator new(0x120);

    new (memory) Process();
    auto *request = reinterpret_cast<DelayedDialogRequest *>(memory);
    *reinterpret_cast<void **>(memory) = vt_01474198 + 2;
    request->field_c8 = 0;
    request->field_d0 = 0;
    request->field_100 = 0;
    return request;
}

// @func 0x00018370
int sub_0018370(void) {
    g_001565d40 = 0;
    memcpy(g_001565d50, g_00108af60, 0x10);
    memcpy(g_001565d60, g_00108af70, 0x10);
    memcpy(g_001565d70, g_00108af80, 0x10);
    memcpy(g_001565d80, g_00108af90, 0x10);

    g_001565d98.field_3c = 0;
    g_001565d98.field_40 = 0;
    memset(&g_001565d98, 0, 0x10);
    memset(reinterpret_cast<uint8_t *>(&g_001565d98) + 0x58, 0, 0x30);
    g_001565d98.field_118[0] = 0xff;
    g_001565d98.field_118[2] = 0xff;
    g_001565d98.field_118[4] = 0xff;
    g_001565d98.field_118[6] = 0xff;
    g_001565d98.field_118[8] = 0xff;
    g_001565d98.field_118[10] = 0xff;
    g_001565d98.field_118[12] = 0xff;
    g_001565d98.field_118[14] = 0xff;
    g_001565d98.field_118[16] = 0xff;
    g_001565d98.field_118[18] = 0xff;
    g_001565d98.field_118[20] = 0xff;
    g_001565d98.field_118[22] = 0xff;
    g_001565d98.field_118[24] = 0xff;
    g_001565d98.field_118[26] = 0xff;
    g_001565d98.field_118[28] = 0xff;
    g_001565d98.field_118[30] = 0xff;

    const uint32_t requestId = StringToStringId("DelayedDialogRequest", true);
    const uint32_t parentId = StringToStringId("Process", true);
    sub_0beb8e0(&g_001565ed0, const_cast<char *>("DelayedDialogRequest"), requestId,
                &DelayedDialogRequest::$TypeFactory, 0x320, parentId);
    return __cxa_atexit(reinterpret_cast<void (*)(void *)>(sub_0bebaa0),
                        &g_001565ed0, g_1520448);
}
