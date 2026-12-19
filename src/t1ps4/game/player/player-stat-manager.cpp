// t1ps4/src/game/player/player-stat-manager.cpp (TU 516, 0x4f43a0..0x4f9e0b, 78 functions).
// Path evidence: assert at 0x4f47c9. Reconstruction by player9.
// INFERRED: bit 0x20000 mirrors a value into the fact dictionary. The stat
// table uses a linear scan shared by the getters, bit operations and reset.
// A missing record and an index with bit 31 set both fail the signed checks.
#include "unk/player-stat-posting.h"
#include "unk/gamelib-script.h"
#include "unk/game-trophy.h"
#include "unk/game-net.h"
#include "unk/gamelib-tasks.h"
#include "unk/facts.h"
#include "unk/save.h"
#include <math.h>
#include "unk/sce-pad.h"
#include "unk/game-ai.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static U32 g_15eed28;

#define STAT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-stat-manager.cpp"

namespace {
inline bool suppressStatAssert()
{
    return reinterpret_cast<const U8*>(g_156a488)[0x2e3d] != 0;
}

// [V] The script lookup returns count +0, table +8 and a word at +0x10.
struct StatTable {
    U32 count;
    U32 pad_04;
    const Unk_04f5620* data;
    U32 field_10;
};

// [V 0x4f7b70] Count at +8, then 8-byte records keyed by their first dword.
struct BitRecord {
    U32 id;
    U32 field_04;
};
struct BitList {
    U32 field_00;
    U32 field_04;
    I32 count;
    BitRecord records[1];
};

inline Unk_PlayerStatManager* manager(void* stats)
{
    return static_cast<Unk_PlayerStatManager*>(stats);
}

// [V 0x4f4911] The type is stored before the value, and only the low dword of the value is written.
struct IntValue : Unk_BoxedValue {
    explicit IntValue(I32 v) { m_type = 2; *reinterpret_cast<I32*>(&m_value) = v; }
};
} // namespace

I32 sub_04f4820(void*, StringId32);
void sub_04f48b0(void*, I32);

namespace {
struct StatVisit {
    Unk_TaskNode* node;
    U32 count;
    bool found;
};

bool skipNode(U32 id)
{
    return id == 0x9cab8bc3 || id == 0xb02f292d || id == 0x0e54a145;
}
}
bool sub_04f9970(void*, U32, void*);

bool sub_04f6d80(const Unk_04f4630*, bool);
bool sub_04f8ed0(void*, U32, void*);

I64 sub_04f45d0();
void sub_04f4630(void*, const Unk_04f4630*);
void sub_04f6990();

U32* sub_04f5450(void*, U32);

namespace {
I32 findPublished(const Unk_PublishStats* stats, U32 id)
{
    for (I32 i = 0; i < stats->count; ++i)
        if (stats->entries[i].id == id)
            return i;
    return -1;
}

bool perDeathBit(const Unk_PublishStats* stats, I32 i)
{
    return (stats->mask[i >> 6] >> (i & 63)) & 1;
}

void appendDiff(Unk_PublishStats* output, U32 id, I32 value, bool perDeath)
{
    const I32 i = output->count;
    output->entries[i].id = id;
    output->entries[i].value = value;
    const U64 mask = U64(1) << (i & 63);
    if (perDeath)
        output->mask[i >> 6] |= mask;
    else
        output->mask[i >> 6] &= ~mask;
    ++output->count;
}
}

I32 sub_04f4bd0(void* stats, I32 amount, U32 id, I32);
namespace {
I32 minimumChapter(const Unk_SaveStoryId& story)
{
    const Unk_StoryId id(*reinterpret_cast<const Unk_StoryId*>(&story));
    Unk_ChapterCollector chapters(id);
    I32 value = chapters.m_stopChapter;
    for (U32 i = 0; i < chapters.m_count; ++i) {
        const I32 chapter = chapters.m_groups[i].m_minValidChapter;
        if (chapter < value)
            value = chapter;
    }
    return value;
}

void requestFinishSaves()
{
    if (sub_08375f0()) {
        const auto current = sub_0810ac0();
        g_saveMgr.Request(1, current, g_saveMgr.m_autoSaveDataId, 0, 0, -1, true);
    }
    g_saveMgr.Request(1, g_1647ac0, 10, 0, 4, -1, false);
}
}

// @func 0x004f43a0
void sub_04f43a0(void* stats)
{
    auto* bytes = static_cast<U8*>(stats);
    __builtin_memset(bytes, 0, 9);
    __builtin_memset(bytes + 0x14, 0, 7);
    *reinterpret_cast<float*>(bytes + 0xc) = 1.0f;
    *reinterpret_cast<float*>(bytes + 0x10) = 1.0f;
    *reinterpret_cast<I64*>(bytes + 0x47b0) = sub_04f45d0();
    bytes[0x47b8] = 0;
    *reinterpret_cast<U32*>(bytes + 0x47ac) = 0;
    *reinterpret_cast<U32*>(bytes + 0x1c) = 0;
    *reinterpret_cast<U32*>(bytes + 0x47a8) = 0;
    *reinterpret_cast<U32*>(bytes + 0x1f48) = 0;
    __builtin_memset(bytes + 0x1610, 0, 20);

    const auto* list = static_cast<const StatTable*>(LookupPointer(0x1b46fb74));
    auto* indices = reinterpret_cast<I32*>(bytes + 0x20);
    indices[0] = indices[1] = indices[2] = -1;
    if (list) {
        for (U32 i = 0; i < list->count; ++i) {
            const auto& def = list->data[i];
            if ((def.m_flags & 0x400) || def.field_10)
                continue;
            Unk_04f4630 entry;
            entry.m_pStat = &def;
            entry.value = 0;
            sub_04f4630(stats, &entry);
        }
    }
    indices[0] = sub_04f4820(stats, 0xacdf51eb);
    indices[1] = sub_04f4820(stats, 0xabd1d0c8);
    indices[2] = sub_04f4820(stats, 0xc15fff75);
}

// @func 0x004f45d0
I64 sub_04f45d0()
{
    I64 result = 0;
    I32 user;
    Unk_NpId npId;
    sceUserServiceGetInitialUser(&user);
    if (sceNpGetNpId(user, &npId)) {
        Unk_04f45d0 local;
        sceRtcGetCurrentClockLocalTime(&local);
        sceRtcGetTime_t(&local, &result);
    } else {
        result = sub_09a27e0(0);
    }
    return result;
}

// @func 0x004f4630
void sub_04f4630(void* stats, const Unk_04f4630* entry)
{
    auto* self = manager(stats);
    if (self->count && sub_04f4820(stats, entry->m_pStat->id) >= 0) {
        RECON_ASSERTF(suppressStatAssert(), "STAT_ASSERT_COND(false)", STAT_FILE,
                      "InsertStatInstance", 217, "stat '%s' already exists\n", "");
        return;
    }
    if (self->count >= 350) {
        RECON_ASSERTF(suppressStatAssert(), "STAT_ASSERT_COND(false)", STAT_FILE,
                      "InsertStatInstance", 212, "PlayerStatManager - too many stats\n");
        return;
    }
    const U32 index = self->count;
    self->entries[index] = *entry;
    ++self->count;
    sub_04f48b0(stats, I32(index));
}

// @func 0x004f4820
I32 sub_04f4820(void* stats, StringId32 id)
{
    const auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        if (self->entries[i].m_pStat->id == id)
            return I32(i);
    }
    return -1;
}

// @func 0x004f4860
bool sub_04f4860(void* stats)
{
    return manager(stats)->field_07 == 0;
}

// @func 0x004f4870
bool sub_04f4870(void* stats)
{
    return manager(stats)->field_08 == 0;
}

// @func 0x004f4880
void sub_04f4880(void*)
{
    // Bare return in this build. Argument types inferred from callers.
}

// @func 0x004f4890
U32 sub_04f4890()
{
    const auto* list = static_cast<const StatTable*>(LookupPointer(0x1b46fb74));
    return list ? list->field_10 : 0;
}

// @func 0x004f48b0
void sub_04f48b0(void* stats, I32 index)
{
    auto* self = manager(stats);
    if (index < 0 || U32(index) >= self->count)
        return;
    const auto& entry = self->entries[index];
    if (!entry.m_pStat || !(entry.m_pStat->m_flags & 0x20000))
        return;
    if (auto* dict = GetDictionary(g_1643645, 0x27e5a0d9)) {
        FactEntry fact(entry.m_pStat->id, IntValue(entry.value));
        sub_0007480(dict, &fact);
    }
}

// @func 0x004f4940
U32 sub_04f4940(void* stats, StringId32 id)
{
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return 0;
    const auto* def = manager(stats)->entries[index].m_pStat;
    return def ? def->m_flags : 0;
}

// @func 0x004f4990
bool sub_04f4990(void* stats, I32* out, StringId32 id)
{
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return false;
    *out = manager(stats)->entries[index].value;
    return true;
}

// @func 0x004f4af0
bool sub_04f4af0(void* stats, I32 value, StringId32 id)
{
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return false;
    auto& entry = manager(stats)->entries[index];
    if (!(entry.m_pStat->m_flags & 0x40000))
        return false;
    entry.value = value;
    sub_04f48b0(stats, index);
    return true;
}

// @func 0x004f4bd0
I32 sub_04f4bd0(void* stats, I32 amount, U32 id, I32)
{
    if (!manager(stats)->field_00 && g_15dee08[0x32])
        return 0;
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return 0;
    auto& entry = manager(stats)->entries[index];
    entry.value = I32(U32(entry.value) + U32(amount));
    if (!(entry.m_pStat->m_flags & 0x8000))
        g_15686f0.sub_0030ea0(id, entry.value);
    sub_04f48b0(stats, index);
    // Only AL is defined on success. Signature retained for existing callers.
    return 1;
}

// @func 0x004f4cf0
I32 sub_04f4cf0(void* stats, I32 amount, U32 id, U32 otherId)
{
    if (!manager(stats)->field_00 && g_15dee08[0x32])
        return 0;
    if (sub_04f4820(stats, id) < 0)
        return 0;
    sub_04f4bd0(stats, amount, id, 0);
    // The comparison reads both counters from the global manager, even when
    // the increment used a different receiver.
    I32 value = 0;
    I32 other = 0;
    sub_04f4990(g_0015eed78, &value, id);
    sub_04f4990(g_0015eed78, &other, otherId);
    if (U32(value) > U32(other))
        sub_04f49d0(g_0015eed78, value, otherId, false);
    return 0;
}

// @func 0x004f5070
bool sub_04f5070(void* stats, I32 amount, U32 statId, U32 itemId)
{
    U32* usage = sub_04f5450(stats, itemId);
    if (!usage)
        return true;
    switch (statId) {
    case 0x0888f6b5:
        usage[1] += U32(amount);
        return true;
    case 0x77d2ab38:
        usage[2] += U32(amount);
        return true;
    case 0x1c9bef45:
        usage[3] += U32(amount);
        break;
    default:
        return true;
    }

    const struct { U32 item, counter; } counters[] = {
        {0xad62aa44, 0x47a694ef}, {0x2ce414c0, 0x0a62424a}, {0x21056c8b, 0xab0727fb},
        {0xb2a7bceb, 0x022a4692}, {0x18a76844, 0x3e213ece}, {0x11a8d025, 0x9baa9b55}
    };
    for (const auto& pair : counters) {
        if (itemId != pair.item)
            continue;
        I32 previous = 0;
        sub_04f4990(stats, &previous, pair.counter);
        sub_04f4bd0(stats, 1, pair.counter, 0);
        if (previous)
            return true;
        for (const auto& other : counters) {
            I32 value;
            if (!sub_04f4990(stats, &value, other.counter) || !value)
                return true;
        }
        sub_04f49d0(stats, 1, 0x5b320b18, false);
        break;
    }
    // All paths, including a full table, return true.
    return true;
}

// @func 0x004f5450
U32* sub_04f5450(void* stats, U32 id)
{
    auto* base = static_cast<U8*>(stats);
    auto& count = *reinterpret_cast<U32*>(base + 0x1f48);
    auto* entries = reinterpret_cast<U32*>(base + 0x1f4c);
    for (U32 i = 0; i < count; ++i) {
        if (entries[i * 4] == id)
            return entries + i * 4;
    }
    if (count >= 50) {
        RECON_ASSERT(suppressStatAssert(),
                     "STAT_ASSERT_COND(m_numInventoryUsageStats < kMaxInventoryUsageStats)",
                     STAT_FILE, "FindInventoryUsageStat", 1192);
        if (count >= 50)
            return nullptr;
    }
    U32* record = entries + 4 * count++;
    // Despite the 16-byte stride, the original clears 52 bytes with two
    // overlapping 32-byte stores (+0 and +0x14), including subsequent records.
    __builtin_memset(record, 0, 52);
    record[0] = id;
    return record;
}

// @func 0x004f5530
float sub_04f5530(const float* rotation)
{
    const __m128 q = _mm_loadu_ps(rotation);
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 square = _mm_mul_ps(q, q);
    const __m128 xxYY = _mm_add_ps(UnkV_Splat0(square), UnkV_Splat1(square));
    const __m128 xzWY = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yzWX = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 zero = _mm_setzero_ps();
    const __m128 forward = _mm_setr_ps(0, 0, 1, 0);
    __m128 direction = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWY, _mm_sub_ps(zero, xxYY)), yzWX);
    direction = _mm_add_ps(_mm_add_ps(direction, direction), forward);
    direction = _mm_blend_ps(direction, zero, 2);
    direction = UnkV_NormalizeOr(direction, UnkV_Dot3(direction, direction), forward);
    return atan2f(_mm_cvtss_f32(direction), _mm_cvtss_f32(UnkV_Splat2(direction))) * 57.29578f;
}

// @func 0x004f5620
const Unk_04f5620* sub_04f5620(void*, U32 id)
{
    const auto* list = static_cast<const StatTable*>(LookupPointer(0x1b46fb74));
    if (list) {
        for (U32 i = 0; i < list->count; ++i) {
            if (list->data[i].id == id)
                return list->data + i;
        }
    }
    return nullptr;
}

// @func 0x004f56a0
bool sub_04f56a0(void*, Process* target, Process* source, bool filter)
{
    if (!target || !Unk_TypeRecordIsA(target->field_38, g_156feb0))
        return false;
    using Check = bool (*)(Process*);
    auto* vtable = *reinterpret_cast<Check**>(target);
    if (vtable[0x6c0 / sizeof(Check)](target) && filter)
        return false;
    auto* player = reinterpret_cast<NdGameObject*>(sub_049c950(source));
    auto* object = reinterpret_cast<NdGameObject*>(target);
    if (!player || !g_1645f10.sub_07ce550(player->field_178, object->field_178))
        return false;
    // Q14: reserve the return slot before four independently cleared boxes.
    auto* receiver = target->m_pHandle;
    const U32 receiverId = target->field_8c;
    Unk_BoxedValue response, param0, param1, param2, param3;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&response, nullptr, 0, 0x160ec91c, receiver, receiverId,
                &param0, &param1, &param2, &param3);
    // Q14: both the invalid-type and true-payload tests run unconditionally.
    const bool unanswered = !response.m_type;
    const bool accepted = U8(response.m_value) != 0;
    return unanswered || accepted;
}

// @func 0x004f6120
bool sub_04f6120(void* stats, U32 id)
{
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return false;
    manager(stats)->entries[index].value = 0;
    sub_04f48b0(stats, index);
    return true;
}

// @func 0x004f61f0
void sub_04f61f0(void* stats)
{
    sub_04f4bd0(stats, 1, 0x1fef4a96, 0);
    auto* interval = static_cast<float*>(LookupPointerOrDefault(0x6049c39b, nullptr));
    const I32 index = sub_04f4820(stats, 0x93439c09);
    if (!interval || index < 0)
        return;
    auto& entry = manager(stats)->entries[index];
    const I32 now = g_156a480->field_58;
    if (I32(U32(now) - U32(entry.value)) < I32(*interval * 300.0f))
        sub_04f4bd0(stats, 1, 0x27a170ae, 0);
    entry.value = now;
    sub_04f48b0(stats, index);
}

// @func 0x004f6340
void sub_04f6340(void* stats, I32 next)
{
    const I32 index = sub_04f4820(stats, 0x9c1251bb);
    if (index < 0)
        return;
    auto& entry = manager(stats)->entries[index];
    if ((next == 2 && entry.value == 1) || (next == 1 && entry.value == 2))
        sub_04f4bd0(stats, 1, 0x1f885378, 0);
    else if (next == 1 || next == 2)
        sub_04f49d0(stats, 1, 0x1f885378, false);
    else
        sub_04f6120(stats, 0x1f885378);
    entry.value = next;
    sub_04f48b0(stats, index);
}

// @func 0x004f6490
void sub_04f6490(void* stats, bool increment)
{
    const U32 ids[] = {0x29f3879b, 0xebece0a8, 0x3f858ce5, 0x2db09fc1, 0xb365be83,
                       0x8efaae47, 0x37a410bc, 0xd0cfeb42, 0xd40dd3fd};
    for (U32 id : ids)
        sub_04f6120(stats, id);
    if (increment) {
        sub_04f4bd0(stats, 1, 0x879c21a0, 0);
        sub_04f4bd0(stats, 1, 0xb34e1f94, 0);
        ++g_15eed2c_block[1];
    }
}

// @func 0x004f6550
void SetStatBit(void* stats, U32 bit, StringId32 id)
{
    if (!manager(stats)->field_00 && g_15dee08[0x32])
        return;
    const U32 mask = 1u << (bit & 31);
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return;
    auto& entry = manager(stats)->entries[index];
    RECON_ASSERT((entry.m_pStat->m_flags & 0x2000) || suppressStatAssert(),
                 "STAT_ASSERT_COND((stat.m_pStat->m_flags & DC::kPlayerStatFlagBitField))",
                 STAT_FILE, "SetStatBit", 997);
    entry.value = I32(U32(entry.value) | mask);
    g_15686f0.sub_0030ea0(id, entry.value);
}

// @func 0x004f6650
bool GetStatBit(void* stats, U8 bit, StringId32 id)
{
    const U32 mask = 1u << (bit & 31);
    const I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return false;
    auto& entry = manager(stats)->entries[index];
    RECON_ASSERT((entry.m_pStat->m_flags & 0x2000) || suppressStatAssert(),
                 "STAT_ASSERT_COND((stat.m_pStat->m_flags & DC::kPlayerStatFlagBitField))",
                 STAT_FILE, "GetStatBit", 1010);
    return (U32(entry.value) & mask) != 0;
}

// @func 0x004f6710
void ResetStats(void* stats, I32 which, U32 reason)
{
    const U32 mode = U32(which);
    if (mode != 3 || reason != 1)
        sub_04f6990();
    auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        const U32 flags = self->entries[i].m_pStat->m_flags;
        // The story is queried twice, including when its value is discarded.
        const auto first = sub_0810ac0();
        if ((flags & 0x80000) && first.m_value != g_1647ac4.m_value)
            continue;
        const auto second = sub_0810ac0();
        if (!(flags & 0x80000) && second.m_value == g_1647ac4.m_value)
            continue;

        const bool reset = (mode == 0 && !(flags & 1)) ||
                           (mode <= 1 && (flags & 2)) ||
                           (mode <= 2 && (flags & 0x4004)) ||
                           ((reason == 3 || reason == 4) && (flags & 8)) ||
                           (reason == 5 && (flags & 0x10));
        if (!reset) {
            if (reason != 1 || !(flags & 0x20))
                continue;
            RECON_ASSERTF(!(flags & 0x100) || suppressStatAssert(),
                          "STAT_ASSERT_COND(!(flags & DC::kPlayerStatFlagPublishPerDeath))",
                          STAT_FILE, "ResetStats", 1098,
                          "you cannot use reset-death with publish-per-death!");
        }
        self->entries[i].value = 0;
        sub_04f48b0(stats, I32(i));
    }
}

// @func 0x004f6990
void sub_04f6990()
{
    __builtin_memset(g_15eed2c_block, 0, 36);
    __builtin_memset(g_15eed50, 0, 36);
    g_15eed74 = 0;
}

// @func 0x004f69d0
void sub_04f69d0(void* stats)
{
    const auto* list = static_cast<const StatTable*>(LookupPointer(0xe9270c1d));
    if (list) {
        for (I32 i = 0; i < I32(list->count); ++i) {
            Unk_04f4630 entry;
            entry.m_pStat = &list->data[i];
            entry.value = 0;
            sub_04f4630(stats, &entry);
        }
    }
}

// @func 0x004f6a50
void sub_04f6a50(void* stats)
{
    auto* self = manager(stats);
    U32 i = 0;
    while (i < self->count) {
        if (!(self->entries[i].m_pStat->m_flags & 0x8000)) {
            ++i;
            continue;
        }
        // Only the pointer and value move. The four padding bytes stay in place.
        for (U32 j = i; j < self->count - 1; ++j) {
            self->entries[j].m_pStat = self->entries[j + 1].m_pStat;
            self->entries[j].value = self->entries[j + 1].value;
        }
        --self->count;
    }
}

// @func 0x004f6ae0
void sub_04f6ae0(void* stats)
{
    const auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        if (self->entries[i].m_pStat->m_flags & 0x8000)
            sub_04f48b0(stats, I32(i));
    }
}

// @func 0x004f6bc0
void sub_04f6bc0(uint8_t*, Unk_WindowContext*)
{
    // Bare return in this build.
}

// @func 0x004f6bd0
void sub_04f6bd0(uint8_t*, Unk_WindowContext*)
{
    // Bare return in this build.
}

// @func 0x004f6be0
void sub_04f6be0(uint8_t*, Unk_WindowContext*)
{
    // Bare return in this build.
}

// @func 0x004f6bf0
void sub_04f6bf0(uint8_t*, Unk_WindowContext*)
{
    // Bare return in this build.
}

// @func 0x004f6c00
U32 sub_04f6c00(void* stats, bool selected)
{
    const auto* self = manager(stats);
    U32 count = 0;
    for (U32 i = 0; i < self->count; ++i)
        count += sub_04f6d80(&self->entries[i], selected);
    return count;
}

// @func 0x004f6d80
bool sub_04f6d80(const Unk_04f4630* entry, bool selected)
{
    // The original reads the flags before checking m_pStat.
    const auto* def = entry->m_pStat;
    U32 flags = def->m_flags;
    if (bool(flags & 0x40000) != selected)
        return false;
    if (!def && !suppressStatAssert()) {
        RECON_ASSERT_FAIL("STAT_ASSERT_COND(m_pStat)", STAT_FILE, "ShouldSave", "", 1578);
        flags = entry->m_pStat->m_flags;
    }
    return !(flags & 0x8000);
}

// @func 0x004f6e10
void sub_04f6e10(void* stats, bool selected, U32 index, U32* id, I32* value)
{
    const auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        const auto& entry = self->entries[i];
        if (!sub_04f6d80(&entry, selected))
            continue;
        if (!index) {
            *id = entry.m_pStat->id;
            *value = entry.value;
            return;
        }
        --index;
    }
    *id = 0;
    *value = 0;
}

// @func 0x004f7a00
void UpdatePerDeathPublishStats(void*, Unk_PublishStats* dest, const Unk_PublishStats* src)
{
    __builtin_memset(dest->mask, 0, sizeof(dest->mask));
    for (I32 i = 0; i < src->count; ++i) {
        if (!(src->mask[i >> 6] & (U64(1) << (i & 63))))
            continue;
        const auto& entry = src->entries[i];
        I32 j = 0;
        while (j < dest->count && dest->entries[j].id != entry.id)
            ++j;
        if (j >= dest->count) {
            if (dest->count >= 1170) {
                RECON_ASSERT(suppressStatAssert(),
                             "STAT_ASSERT_COND(dest.m_numStats < PlayerStatManager::PublishStats::kMaxPublishStats)",
                             STAT_FILE, "UpdatePerDeathPublishStats", 1779);
                if (dest->count >= 1170)
                    continue;
            }
            j = dest->count++;
            dest->entries[j].id = entry.id;
        }
        dest->entries[j].value = entry.value;
        dest->mask[U64(j) >> 6] |= U64(1) << (j & 63);
    }
}

// @func 0x004f7b70
U32* sub_04f7b70(U32* table, U32 id)
{
    auto* list = reinterpret_cast<BitList*>(table);
    BitRecord* record = list->records;
    for (I64 i = 0; i < list->count; ++i, ++record) {
        if (record->id == id)
            return &record->id;
    }
    return nullptr;
}

// @func 0x004f7bb0
void sub_04f7bb0(void* stats, U32 a, U32 b, U32 perDeath)
{
    auto* current = reinterpret_cast<Unk_PublishStats*>(static_cast<U8*>(stats) + 0x2270);
    if (perDeath) {
        Unk_PublishStats next;
        next.field_00 = 0;
        next.count = 0;
        __builtin_memset(next.mask, 0, sizeof(next.mask));
        GetPublishStats(stats, &next, a, b);
        UpdatePerDeathPublishStats(stats, current, &next);
    } else if (current->field_00 != a || current->field_04 != b) {
        GetPublishStats(stats, current, a, b);
        sub_05eeca0();
    }
}

// @func 0x004f7c70
void MakeDiff(Unk_PublishStats* out, const Unk_PublishStats* left, const Unk_PublishStats* right, bool onlyPerDeath)
{
    out->count = 0;
    __builtin_memset(out->mask, 0, sizeof(out->mask));
    if (left->field_00 != right->field_00)
        return;
    bool ratioPerDeath = true;
    for (I32 i = 0; i < left->count; ++i) {
        const auto& entry = left->entries[i];
        const bool perDeath = perDeathBit(left, i);
        if (entry.id == 0xfdd1d062) {
            ratioPerDeath = perDeath;
            continue;
        }
        if (onlyPerDeath && !perDeath)
            continue;
        const I32 j = findPublished(right, entry.id);
        I32 previous = 0;
        if (j >= 0) {
            RECON_ASSERT(perDeath == perDeathBit(right, j) || suppressStatAssert(),
                         "STAT_ASSERT_COND(!rightStat || isPerDeath == right.m_statIsPerDeath.IsBitSet(right.GetStatIndex(rightStat)))",
                         STAT_FILE, "MakeDiff", 1848);
            previous = right->entries[j].value;
        }
        const I32 value = entry.value;
        RECON_ASSERT(out->count < 1170 || suppressStatAssert(),
                     "STAT_ASSERT_COND(m_numStats < kMaxPublishStats)", STAT_FILE, "MakeDiff", 1852);
        if (out->count < 1170)
            appendDiff(out, entry.id, I32(U32(value) - U32(previous)), perDeath);
    }
    if (out->count <= 0)
        return;
    const I32 denominator = findPublished(out, 0xabd1d0c8);
    const I32 numerator = findPublished(out, 0xacdf51eb);
    if (numerator >= 0 && denominator >= 0 && (ratioPerDeath || !onlyPerDeath)) {
        RECON_ASSERT(out->count < 1170 || suppressStatAssert(),
                     "STAT_ASSERT_COND(m_numStats < kMaxPublishStats)", STAT_FILE, "MakeDiff", 1866);
        const I32 divisor = out->entries[denominator].value;
        if (divisor > 0 && out->count < 1170) {
            const float ratio = float(out->entries[numerator].value) / float(divisor);
            appendDiff(out, 0xfdd1d062, I32(ratio * 100.0f), ratioPerDeath);
        }
    }
    RECON_ASSERT(out->count <= 1170 || suppressStatAssert(),
                 "STAT_ASSERT_COND(m_numStats <= kMaxPublishStats)", STAT_FILE, "MakeDiff", 1878);
}

// $script::post-locator-stat
namespace {
void locatorWs(BoundFrame* frame)
{
    frame->GetLocatorWs();
}
}

// @func 0x004f80b0
Unk_ScriptValue sub_04f80b0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    auto* frame = static_cast<BoundFrame*>(args.sub_0811b90(g_1647b94, g_1520714));
    args.sub_0811a90(0, g_1520714);
    args.sub_0811a90(0, g_1520714);
    if (id && frame) {
        // Both calls are present although neither result is consumed.
        // INFERRED: an inlined helper per call (its temporary sits above the iterator).
        locatorWs(frame);
        locatorWs(frame);
    }
    return Unk_SV(0);
}

// $script::stat-value?
// @func 0x004f8170
Unk_ScriptValue sub_04f8170(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (argc != 1) {
        sub_0c84610(6);
        sub_0c84a70("wrong number of arguments for stat-value?");
        return Unk_SV(0);
    }
    I32 value = 0;
    sub_04f4990(g_0015eed78, &value, argv[0].m_u32);
    return Unk_SV(value);
}

// $script::increment-stat
// @func 0x004f81f0
Unk_ScriptValue sub_04f81f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (argc != 2) {
        sub_0c84610(6);
        sub_0c84a70("wrong number of arguments for increment-stat");
        return Unk_SV(0);
    }
    return Unk_SV(U8(sub_04f4bd0(g_0015eed78, argv[1].m_i32, argv[0].m_u32, 0)));
}

// $script::flag-stat
// @func 0x004f8240
Unk_ScriptValue sub_04f8240(int argc, Unk_ScriptValue* argv, const void* self)
{
    // The original reports increment-stat and returns one even on error.
    if (argc != 2) {
        sub_0c84610(6);
        sub_0c84a70("wrong number of arguments for increment-stat");
        return Unk_SV(1);
    }
    SetStatBit(g_0015eed78, argv[1].m_u32, argv[0].m_u32);
    return Unk_SV(1);
}

// $script::reset-stat
// @func 0x004f8280
Unk_ScriptValue sub_04f8280(int argc, Unk_ScriptValue* argv, const void* self)
{
    if (argc != 1) {
        sub_0c84610(6);
        sub_0c84a70("wrong number of arguments for reset-stat");
        return Unk_SV(0);
    }
    return Unk_SV(sub_04f6120(g_0015eed78, argv[0].m_u32));
}

// $script::log-finish-game
// @func 0x004f82d0
Unk_ScriptValue sub_04f82d0(int, Unk_ScriptValue*, const void*)
{
    const I32 minimum = minimumChapter(g_1647ac0);
    if (minimum >= 0) {
        const Unk_StoryId id(*reinterpret_cast<const Unk_StoryId*>(&g_1647ac0));
        sub_00571f0(g_156a488, U8(minimum), true, id);
        const U32 counters[] = {0x794fb59f, 0x55471167, 0x16632611, 0xa3f0c3a0, 0x55c744b8, 0x06546b91};
        for (I32 i = minimum; i >= 0; --i) {
            sub_04f4bd0(g_0015eed78, 1, i <= 5 ? counters[i] : 0, 1);
            if (*reinterpret_cast<I32*>(reinterpret_cast<U8*>(g_156a488) + 0x34d0)) {
                const U32 extra[] = {0xc374a313, 0x3f4363f4, 0x2da9747f, 0x66957bca, 0x41367b3a};
                sub_04f4bd0(g_0015eed78, 1, U32(i - 1) <= 4 ? extra[i - 1] : 0, 1);
            }
        }
    }
    requestFinishSaves();
    return Unk_SV(0);
}

// $script::log-finish-dlc
// @func 0x004f8790
Unk_ScriptValue sub_04f8790(int, Unk_ScriptValue*, const void*)
{
    const I32 minimum = minimumChapter(g_1647ac4);
    if (minimum >= 0) {
        const Unk_StoryId id(*reinterpret_cast<const Unk_StoryId*>(&g_1647ac4));
        sub_00571f0(g_156a488, U8(minimum), true, id);
        const U32 counters[] = {0x7560850d, 0x16e49f8c, 0x57496559, 0xe0534d4b, 0x4ffb4ddc, 0x477e28d9};
        for (I32 i = minimum; i >= 0; --i) {
            sub_04f4bd0(g_0015eed78, 1, i <= 5 ? counters[i] : 0, 1);
        }
    }
    sub_00342c0(g_1518510, sub_0033c20(g_1518510, 0xbe3b6a87));
    requestFinishSaves();
    return Unk_SV(0);
}

// $script::set-stat-bit
// @func 0x004f8c20
Unk_ScriptValue sub_04f8c20(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator args(argc, argv, self, 2);
    const StringId32 id = args.NextStringId(g_1520710, g_1520714);
    SetStatBit(g_0015eed78, args.sub_0811a10(0, g_1520714), id);
    return Unk_SV(0);
}

// @func 0x004f8ca0
void sub_04f8ca0(Unk_BitStream* stream, U32 id, I32 value)
{
    sub_0be85d0();
    stream->sub_0c00d40(id);
    stream->sub_0bfedb0(value);
    ++g_15eed28;
}

// @func 0x004f8ce0
void sub_04f8ce0(Unk_BitStream* stream, const Unk_04f8ce0* data)
{
    stream->sub_0c00d40(data->field_00);
    const float scaled = (float(data->field_04) / 300.0f) * 1000.0f;
    stream->sub_0bfeb40(U32(I64(scaled)));
    stream->sub_0bff440(data->field_08);
    stream->sub_0bfeb40(data->field_10);
    stream->sub_0c00d40(data->field_14);
    stream->sub_0c00d40(data->field_18);
    const I32 x = I32(data->field_20[0] * 100.0f);
    const I32 y = I32(data->field_20[1] * 100.0f);
    const I32 z = I32(data->field_20[2] * 100.0f);
    const I32 last = I32(data->field_30);
    stream->sub_0bfedb0(x);
    stream->sub_0bfedb0(y);
    stream->sub_0bfedb0(z);
    stream->sub_0bfedb0(last);
}

// @func 0x004f8dc0
void sub_04f8dc0(void*)
{
    // Bare return in this build. Argument types inferred from callers.
}

// @func 0x004f8de0
StringId32 sub_04f8de0(Unk_TaskNode* node)
{
    auto* link = sub_08360e0(node);
    if (!node->m_pContinues || node->m_pContinues->m_count == 0)
        return 0;
    return link == node->m_pDefault ? 0xf19e22dc : sub_0836450(node);
}

// @func 0x004f8e30
U32 sub_04f8e30(Unk_TaskNode* node)
{
    StatVisit visit = {node, 0, false};
    const bool alternate = sub_0810ac0().m_value == g_1647ac4.m_value;
    auto* graph = sub_0834ea0(g_164a780, alternate ? 0xd45f3154 : 0x6e51b48f);
    sub_0832c30(graph, alternate ? 0x194ee0d9 : 0x9cab8bc3, sub_04f8ed0, &visit, false);
    return visit.found ? visit.count : 10000;
}

// @func 0x004f8ed0
bool sub_04f8ed0(void* object, U32 id, void* context)
{
    if (skipNode(id))
        return true;
    auto* def = sub_0832ba0(object, id);
    sub_0833a30(def, 0x9cab8bc3, sub_04f9970, context, false);
    return !static_cast<StatVisit*>(context)->found;
}

// @func 0x004f9690
void sub_04f9690(void* stats)
{
    const auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        if (self->entries[i].m_pStat->m_flags & 0x20000)
            sub_04f48b0(stats, I32(i));
    }
}

// @func 0x004f9770
bool sub_04f9770(void* stats)
{
    return sub_04f6120(stats, 0xb34e1f94);
}

// @func 0x004f9930
void sub_04f9930()
{
    // Bare return in this build. Argument types inferred from callers.
}

// @func 0x004f9950
void sub_04f9950(void*, void*, bool)
{
    // Bare return in this build. Argument types inferred from callers.
}

// @func 0x004f9960
void sub_04f9960(void*, U32)
{
    // Bare return in this build. Argument types inferred from callers.
}

// @func 0x004f9970
bool sub_04f9970(void* object, U32 id, void* context)
{
    if (skipNode(id))
        return true;
    auto* visit = static_cast<StatVisit*>(context);
    ++visit->count;
    if (static_cast<decltype(visit->node->m_pDef)>(object) != visit->node->m_pDef || id != visit->node->m_kind)
        return true;
    visit->found = true;
    return false;
}

// @func 0x004f99b0
bool sub_04f99b0(U32 id, U32* ids, U32* count)
{
    const U32 n = *count;
    // The capacity assert alone does not prevent the append.
    RECON_ASSERTF(n < 128 || suppressStatAssert(),
                  "STAT_ASSERT_COND(numUsedIds < kMaxUsedIds)", STAT_FILE,
                  "AddToUsedIds", 2797, "too many unique inventory stat ids");
    for (U32 i = 0; i < n; ++i) {
        if (ids[i] == id) {
            RECON_ASSERTF(suppressStatAssert(), "STAT_ASSERT_COND(false)", STAT_FILE,
                          "AddToUsedIds", 2803, "duplicate inventory stat id '%s' -- ignored", "");
            return false;
        }
    }
    ids[n] = id;
    *count = n + 1;
    return true;
}

// [V] The global manager is referenced as both g_0015eed78 and g_15eed78.
U8 g_15eed78[0x47c0];
extern U8 g_0015eed78[0x47c0] __attribute__((alias("g_15eed78")));
U32 g_15eec70, g_15eed2c_block[9], g_15eed50[9], g_15eed74;
Unk_StatTimeName g_15eec80[7];
Unk_ScriptNativeRecord g_15f3538[8];
U32* sub_04f4f90(void*, U32);

static inline const U32* StatIds(const void* def, U32 offset)
{
    return def ? *(const U32* const*)((const U8*)def + offset) : nullptr;
}

template<class Result, class... Args>
static inline Result StatComponentCall(void* obj, U32 offset, Args... args)
{
    using Method = Result (*)(void*, Args...);
    return (*(Method*)(*(U8**)obj + offset))(obj, args...);
}

// [V] AL reports success. Some callers declare void and ignore this result.
// @func 0x004f49d0
bool sub_04f49d0(void* stats, I32 value, StringId32 id, bool silent)
{
    auto* self = manager(stats);
    if (!self->field_00 && g_15dee08[0x32])
        return false;
    I32 index = sub_04f4820(stats, id);
    if (index < 0)
        return false;
    auto& entry = self->entries[index];
    entry.value = value;
    if (!(entry.m_pStat->m_flags & 0x8000) && !silent)
        g_15686f0.sub_0030ea0(id, value);
    sub_04f48b0(stats, index);
    return true;
}

// @func 0x004f4e00
bool sub_04f4e00(void* stats, I32 amount, U32 type, U32 id)
{
    if (auto* entry = sub_04f4f90(stats, id)) {
        switch (type) {
        case 0x4ce2573c: entry[2] += amount; break;
        case 0xd55d7233: entry[6] += amount; break;
        case 0x751de911: entry[7] += amount; break;
        case 0x1e80cdf3: entry[8] += amount; break;
        case 0x975350cf: entry[9] += amount; break;
        case 0x26ae62b3: entry[10] += amount; break;
        case 0xb0c9b88c: entry[11] += amount; break;
        case 0x34bfb6d4: entry[12] += amount; break;
        }
    }
    return true;
}

// @func 0x004f4f90
U32* sub_04f4f90(void* stats, U32 id)
{
    auto* base = (U8*)stats;
    auto& count = *(U32*)(base + 0x1620);
    auto* records = (U32*)(base + 0x1624);
    for (U32 i = 0; i < count; ++i) {
        if (records[13*i] == id)
            return records + 13*i;
    }
    if (count >= 45) {
        RECON_ASSERT(suppressStatAssert(),
                     "STAT_ASSERT_COND(m_numWeaponUsageStats < kMaxWeaponUsageStats)",
                     STAT_FILE, "FindWeaponUsageStat", 1173);
        if (count >= 45)
            return nullptr;
    }
    U32* entry = records + 13*count++;
    __builtin_memset(entry, 0, 0x34);
    entry[0] = id;
    return entry;
}

static inline void RecalculateRatio(void* stats)
{
    auto* base = (U8*)stats;
    auto* entries = manager(stats)->entries;
    I32 count = entries[*(I32*)(base + 0x24)].value;
    I32 ratio = 0x7fffffff;
    if (count > 0) {
        I32 hits = entries[*(I32*)(base + 0x20)].value;
        ratio = I32(float(hits) / float(count) * 100);
    }
    sub_04f49d0(stats, ratio, 0xfdd1d062, false);
}

// [V] The complete body is mov al, 1 followed by ret. Callers discard the result.
// @func 0x004f5690
bool sub_04f5690(void*, StringId32, const void*, U32, U64, U64)
{
    return true;
}

// @func 0x004f57e0
void sub_04f57e0(void* stats, StringId32 id, U32 extra)
{
    I32 index = *(I32*)((U8*)stats + 0x20);
    if (index >= 0)
        ++manager(stats)->entries[index].value;
    if (auto* entry = sub_04f4f90(stats, id)) {
        ++entry[4];
        if (U8(extra))
            ++entry[5];
    }
    RecalculateRatio(stats);
}

// @func 0x004f5930
void sub_04f5930(void* stats, U32 id)
{
    I32 index = *(I32*)((U8*)stats + 0x24);
    if (index >= 0)
        ++manager(stats)->entries[index].value;
    if (auto* entry = sub_04f4f90(stats, id))
        ++entry[3];
    RecalculateRatio(stats);
}

// @func 0x004f5a70
void sub_04f5a70(void* stats, U32 id)
{
    if (auto* entry = sub_04f4f90(stats, id))
        ++entry[1];
}

// @func 0x004f5b50
void IncrementKill(void* stats, Process* victim, Process* killer, U32 id, bool special)
{
    RECON_ASSERT(killer->field_30 == 0xa5a63e9b, "killer.IsType(StringId(0xa5a63e9bU))",
                 STAT_FILE, "IncrementKill", 737);
    auto* p = sub_049c950(killer);
    if (p && killer != victim) {
        auto* hp = *(void**)((U8*)p + 0x3e8);
        using Health = I32 (*)(void*);
        I32 value = (*(Health*)(*(U8**)hp + 0xb0))(hp);
        if (value <= g_151dbf8.sub_038d710(0xb88cb7cb, Unk_NetHandleOf(p), -100000, nullptr)) {
            if (auto* tracker = sub_03f42e0(g_15d5d40, p)) {
                Unk_ProcessFrames frames;
                frames.m_value = *(I32*)((U8*)p->field_b0 + 0x10);
                IncrementDcNetStat(g_15c3b60 + 0x68, tracker, nullptr, 0xb360abfb, 1, &frames, 0);
            }
        }
    }
    auto increment = [stats](U32 key) { sub_04f4bd0(stats, 1, key, 0); };
    auto reset = [stats](U32 key) { sub_04f6120(stats, key); };
    if (!id)
        id = 0x49d93e76;
    increment(0xd76261f5);
    sub_04f4cf0(stats, 1, 0x8efaae47, 0x4a9f5c36);
    increment(0x94a0c68e);
    if (id == 0x4d95edb1)
        return;
    auto* def = sub_06be9d0(id);
    bool close = !def || def->m_slotKind == 2;
    if (id != 0x49d93e76)
        sub_04f5a70(stats, id);
    if (close && id != 0x49d93e76) {
        increment(0xd7e34a53);
        increment(0xd40dd3fd);
        U8* item = nullptr;
        if (killer->field_30 == 0xa5a63e9b) {
            void* slots = *(void**)((U8*)killer + 0x1088);
            using Query = U8* (*)(void*, I32);
            item = (*(Query*)(*(U8**)slots + 0x108))(slots, 4);
        }
        if (item && *(U16*)(item + 0x710)) {
            increment(0xb7d943c9);
            increment(0x37a410bc);
        } else {
            reset(0x37a410bc);
        }
    } else {
        switch (id) {
        case 0xd5078efe:
            sub_04f4bd0(g_15eed78, 1, 0xac177e4c, 0);
            break;
        case 0xb2a7bceb:
            sub_04f4bd0(g_15eed78, 1, 0x34bb26fc, 0);
            sub_04f4bd0(g_15eed78, 1, 0x431bb9d8, 0);
            break;
        case 0x18a76844:
            sub_04f4bd0(g_15eed78, 1, 0x9a0bc6db, 0);
            sub_04f4bd0(g_15eed78, 1, 0x23037bd1, 0);
            break;
        case 0xb7bfac29:
            if (special)
                increment(0xc34b32d4);
            break;
        case 0x2be27d25:
            increment(0x640cffa5);
            break;
        case 0x2ce414c0: {
            increment(0xbf1eb08e);
            auto* type = (Unk_TypeRecord*)victim->field_38;
            U32 bit = g_15790d0.m_index;
            using Test = bool (*)(Process*);
            if ((type->m_parents[bit >> 6] & (1ull << (bit & 63))) &&
                (*(Test*)(*(U8**)victim + 0xce0))(victim))
                increment(0x5c715380);
            break;
        }
        }
        reset(0xd40dd3fd);
        reset(0x37a410bc);
    }
    if (close) {
        increment(0x6d06c24f);
        sub_04f4cf0(stats, 1, 0x2db09fc1, 0x8cd948f7);
        reset(0x60e2a376);
    } else {
        if (id != 0x2ce414c0)
            increment(0x5b956698);
        reset(0x2db09fc1);
    }
    reset(0xb365be83);
    if (sub_0a7f180(killer, 0xb713a9fd))
        increment(0x5623bbc5);
    if (close || !special) {
        reset(0x29f3879b);
        return;
    }
    increment(0x366fc94c);
    increment(0x29f3879b);
    I32 best, current;
    if (sub_04f4990(stats, &best, 0x875ed5e2) && sub_04f4990(stats, &current, 0x29f3879b)
        && current > best)
        sub_04f49d0(stats, current, 0x875ed5e2, false);
}

// @func 0x004f6fc0
void GetPublishStats(void* stats, Unk_PublishStats* out, U32 a, U32 b)
{
    out->count = 0;
    __builtin_memset(out->mask, 0, sizeof out->mask);
    out->field_00 = a;
    out->field_04 = b;
    auto* self = manager(stats);
    for (U32 i = 0; i < self->count; ++i) {
        if (out->count >= 1170)
            return;
        auto& entry = self->entries[i];
        U32 flags = entry.m_pStat->m_flags;
        if (!(flags & 0x180))
            continue;
        I32 index = out->count++;
        out->entries[index] = {entry.m_pStat->id, entry.value};
        U64 bit = 1ull << (index & 63);
        if (flags & 0x100)
            out->mask[index >> 6] |= bit;
        else
            out->mask[index >> 6] &= ~bit;
    }
    auto append = [out](const U32* ids, U32 which, const I32* values, I32 line) {
        RECON_ASSERT(out->count < 1170 || suppressStatAssert(),
                     "STAT_ASSERT_COND(publishStats.m_numStats<PublishStats::kMaxPublishStats)",
                     STAT_FILE, "GetPublishStats", line);
        if (out->count < 1170) {
            I32 index = out->count++;
            out->entries[index] = {ids[which], *values};
            out->mask[index >> 6] |= 1ull << (index & 63);
        }
    };
    auto* base = (U8*)stats;
    const U32& usageCount = *(const U32*)(base + 0x1620);
    for (U32 i = 0; i < usageCount && out->count < 1170; ++i) {
        auto* entry = (const I32*)(base + 0x1624 + i * 0x34);
        auto* ids = StatIds(sub_06be9d0(entry[0]), 0x48);
        if (!ids)
            continue;
        // [V] Field +0x24 of the definition precedes +0x1c and +0x20 in the output.
        static const U8 order[] = {1, 2, 3, 4, 5, 6, 9, 7, 8, 10, 11, 12};
        for (U32 j = 0; j < 12; ++j)
            append(ids, order[j], entry + j + 1, 1615 + 8*j + (j >= 10));
    }
    const U32& inventoryCount = *(const U32*)(base + 0x1f48);
    for (U32 i = 0; i < inventoryCount && out->count < 1170; ++i) {
        auto* entry = (const I32*)(base + 0x1f4c + i * 0x10);
        auto* ids = StatIds(sub_045a0d0(entry[0]), 0x48);
        if (!ids)
            ids = StatIds(sub_045a160(entry[0]), 0x28);
        if (ids) {
            for (U32 j = 1; j <= 3; ++j)
                append(ids, j, entry + j, 1723 + 8*j);
        }
    }
}

// @func 0x004f8f30
void sub_04f8f30(void*)
{
    U32 used[128], count = 0;
    U8 network = g_15dee08[0x32];
    auto* player = (U8*)GetPlayer(0);
    if (!player)
        return;
    U8 mask = network + 1;
    auto inventory = [player]() { return *(void**)(player + 0x11c0); };
    auto slots = [player]() { return *(void**)(player + 0x1088); };
    auto add = [&](U32 id) { return sub_04f99b0(id, used, &count); };
    auto active = [mask](const U32* ids) { return ids && (*(const U8*)ids & mask); };
    auto* store = StatComponentCall<const Unk_InvStore*>(inventory(), 0x1a0);
    // [V] Read the counters even though the results are discarded in this build.
    for (I32 i = 0; i < 56; ++i) {
        U32 id = sub_0089590(store, i);
        auto* ids = StatIds(sub_045a0d0(id), 0x48);
        if (!active(ids) || !add(ids[4]))
            continue;
        sub_0089580(store, i);
        for (I32 j = 0; j < 9; ++j) {
            void* item = StatComponentCall<void*>(slots(), 0x108, j);
            if (item && StatComponentCall<U32>(item, 0x6b0) == id) {
                StatComponentCall<U32>(item, 0x6b8);
                break;
            }
        }
    }
    auto* table = (const U8*)sub_06bee00();
    if (table) {
        for (I32 i = 0; i < *(const I32*)table; ++i) {
            U32 id = (*(const U32* const*)(table + 8))[i];
            auto* def = sub_06be9d0(id);
            if (!def)
                continue;
            auto* ids = StatIds(def, 0x48);
            if (active(ids) && add(ids[13])) {
                for (I32 j = 0; j < 9; ++j) {
                    void* item = StatComponentCall<void*>(slots(), 0x108, j);
                    if (item && sub_06c0f30(item) == id)
                        break;
                }
            }
            if (!active(StatIds(def, 0x50)))
                continue;
            auto* levels = (const I32*)sub_06c2540(id);
            if (!levels)
                continue;
            StatComponentCall<void*>(slots(), 0x420, id);
            for (U32 j = 0; j < 11; ++j) {
                if (levels[j * 4] > 0 && j < 10) {
                    U32 stat = StatIds(def, 0x50)[j + 1];
                    if (stat)
                        add(stat);
                }
            }
        }
    }
    if (auto* recipes = (const U8*)sub_0459fe0()) {
        for (U32 i = 0; i < *(const U32*)recipes; ++i) {
            U32 id = *(const U32*)(*(const U8* const*)(recipes + 8) + i * 0x30);
            auto* ids = StatIds(sub_045b580(id), 0x28);
            if (active(ids) && add(ids[4]))
                StatComponentCall<I32>(inventory(), 0x180, id);
        }
    }
    if (network)
        return;
    if (auto* list = (const U8*)LookupPointer(0x1d2671be)) {
        for (U32 i = 0; i < *(const U32*)list; ++i) {
            auto* buff = *(const U8* const*)(list + 8) + i * 40;
            U32 id = *(const U32*)(buff + 0x24);
            if (*(const U32*)(buff + 0x20) == 1 && id && add(id))
                StatComponentCall<int8_t>(inventory(), 0x1e0, i);
        }
    }
}

// [V] RDI and RDX are publish records, [rbp+0x28] is totalPlayTimeValue.
// [I] Unused argument positions model the SysV stack layout. No callers found.
// @func 0x004f9780
void OnStatsPosted(const Unk_PublishStats* current, U64, const Unk_PublishStats* diff, U64, U64, U64, U64, U64, U64, I32 totalPlayTimeValue)
{
    if (((const U8*)g_156a488)[0x32dc]) {
        I32 time = 0;
        for (I32 i = 0; i < current->count; ++i) {
            if (current->entries[i].id == 0xc15fff75) {
                time = current->entries[i].value;
                break;
            }
        }
        RECON_ASSERT(!totalPlayTimeValue || time == totalPlayTimeValue || suppressStatAssert(),
                     "STAT_ASSERT_COND(totalPlayTimeValue == 0 || curTimePlaying_ms == totalPlayTimeValue)",
                     STAT_FILE, "OnStatsPosted", 3138);
        for (const auto& timer : g_15eec80) {
            for (I32 i = 0; i < diff->count; ++i) {
                auto& entry = diff->entries[i];
                if (entry.id == timer.id) {
                    RECON_ASSERTF(entry.value >= 0 || suppressStatAssert(),
                                  "STAT_ASSERT_COND(pTime->m_value >= 0)", STAT_FILE, "OnStatsPosted", 3150,
                                  "time stat diff.%s is NEGATIVE!", timer.name);
                    break;
                }
            }
        }
    }
    // Both paths publish the snapshot, including when stat checks are disabled.
    __builtin_memcpy(g_15eed50, g_15eed2c_block, 36);
}

// @func 0x004f9af0
void sub_04f9af0()
{
    g_15eec70 = 0;
    __builtin_memset(g_15eed78 + 0x4710, 0, 0x98);
    *(U32*)(g_15eed78 + 0x2270) = 0;
    *(U32*)(g_15eed78 + 0x2278) = 0;
    *(U32*)(g_15eed78 + 0x47ac) = 0;
    g_15eec80[0] = {0x197e2110, "'time-standing-still", "tIdl"};
    g_15eec80[1] = {0x5017ad41, "'time-moving", "tMov"};
    g_15eec80[2] = {0xd1ee184f, "'time-sprinting", "tSpr"};
    g_15eec80[3] = {0xca6bf2fc, "'time-crouched-still", "tIdlC"};
    g_15eec80[4] = {0x33f9c8f1, "'time-crouched-moving", "tMovC"};
    g_15eec80[5] = {0x192e8f1c, "'time-crouched-sprinting", "tSprC"};
    g_15eec80[6] = {0x35b2c66f, "'time-other-states", "tOthr"};
    Unk_ScriptNativeFn fn;
    fn = sub_04f80b0;
    sub_0bc3b70(&g_15f3538[0], &fn, StringToStringId("post-locator-stat", true));
    fn = sub_04f8170;
    sub_0bc3b70(&g_15f3538[1], &fn, StringToStringId("stat-value?", true));
    fn = sub_04f81f0;
    sub_0bc3b70(&g_15f3538[2], &fn, StringToStringId("increment-stat", true));
    fn = sub_04f8240;
    sub_0bc3b70(&g_15f3538[3], &fn, StringToStringId("flag-stat", true));
    fn = sub_04f8280;
    sub_0bc3b70(&g_15f3538[4], &fn, StringToStringId("reset-stat", true));
    fn = sub_04f82d0;
    sub_0bc3b70(&g_15f3538[5], &fn, StringToStringId("log-finish-game", true));
    fn = sub_04f8790;
    sub_0bc3b70(&g_15f3538[6], &fn, StringToStringId("log-finish-dlc", true));
    fn = sub_04f8c20;
    sub_0bc3b70(&g_15f3538[7], &fn, StringToStringId("set-stat-bit", true));
}

// Unreferenced leaves (player8).
// Each has a separate .eh_frame range in this TU, no incoming code xref
// or relocated pointer, and no register or stack parameter reads. The
// empty argument lists model the observed ABI only. Original parameters,
// class membership and source-level types cannot be established.

// @func 0x0004f5680
bool sub_04f5680()
{
    return true;  // [V] AL = 1. Boolean interpretation inferred.
}

// @func 0x0004f8dd0
U32 sub_04f8dd0()
{
    return 0;     // [V] EAX = 0. Signedness and width unresolved.
}

// @func 0x0004f8f20
void sub_04f8f20()
{
    // [V] Single ret, with no side effects.
}

// @func 0x0004f9940
void sub_04f9940()
{
    // [V] Single ret, with no side effects.
}
