// Original path: shared/src/common/audio/dialog-manager.cpp (__FILE__ string).
// TU 10, 0x0014710..0x00184ce, 91 functions; reconstructed by codex-third.

#include "unk/assert.h"
#include "unk/common-audio.h"
#include "unk/corelib-memory.h"
#include "unk/game-faction.h"
#include "unk/game-ai.h"
#include "unk/level.h"
#include "unk/simd-vec.h"
#include "unk/sfx-process.h"
#include "unk/script.h"
#include "unk/ndlib-io.h"
#include <string.h>

void *operator new(size_t size);
inline void *operator new(size_t, void *p) noexcept { return p; }
void *sub_0017420(void);
void RequestNextDialog(void *, const ConversationHandle *, void *, const void *, uint32_t, void *);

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

// @func 0x00015160
bool sub_0015160(Process *process, void *) {
    Character *character = sub_0095ba0(process);
    if (character != nullptr)
        sub_009c830(character);
    return true;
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
