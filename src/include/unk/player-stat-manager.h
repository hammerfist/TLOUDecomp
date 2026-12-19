// t1ps4/src/game/player stat manager (TU 516).
// NOT an original header. Owner player9. [V] disassembly, [N] assert, [I] inferred.
#pragma once
#include "unk/process.h"

// [N] m_pStat, m_flags (0x4f65ee). [V] Definition stride 0x20 (0x4f5620).
struct Unk_04f5620 {
    StringId32 id;
    U32 pad_04;
    U32 m_flags;
    U32 pad_0c;
    U64 field_10;
    U64 pad_18;
};

// [V] Live records have stride 16 and a 32-bit value at +8 (0x4f4990).
struct Unk_04f4630 {
    const Unk_04f5620* m_pStat;
    I32 value;
    U32 pad_0c;
};

// [V] Compare last valid index 349 at 0x4f46d2. This is a partial layout.
struct Unk_PlayerStatManager {
    U8 field_00;
    U8 pad_01[6];
    U8 field_07;
    U8 field_08;
    U8 pad_09[0x27];
    Unk_04f4630 entries[350];
    U32 count;
};
static_assert(__builtin_offsetof(Unk_PlayerStatManager, count) == 0x1610, "stat count");
extern uint8_t g_0015eed78[];
bool sub_04f49d0(void*, I32, StringId32, bool);
bool sub_04f4990(void*, I32*, StringId32); // [V] 0x4f49c9 sets AL after storing
bool sub_04f6120(void*, U32);

// [V] Counter blocks cleared at 0x4f6990. g_15eed2c is also declared
// as its first U32 by the death state, so use a separate array view.
extern U32 g_15eed2c_block[9] __asm__("g_15eed2c");
extern U32 g_15eed50[9];
extern U32 g_15eed74;
int sub_0be85d0(); // [V] 0x4f8cb3, TU 1381

struct Unk_PublishStats {
    U32 field_00, field_04;
    I32 count;                         // +0x08 [V] 0x4f7a00
    struct Entry { U32 id; I32 value; } entries[1170];
    U32 pad_249c;
    U64 mask[19];                     // +0x24a0 [V] 0x4f7a00
};
static_assert(__builtin_offsetof(Unk_PublishStats, mask) == 0x24a0, "publish mask");

// [V] Serialized fields at 0x4f8ce0. Remaining layout unknown.
struct Unk_04f8ce0 {
    U32 field_00;
    I32 field_04;
    U64 field_08;
    U32 field_10, field_14, field_18, pad_1c;
    float field_20[4];
    float field_30;
};

// [I] Opaque 16-byte calendar on the stack at 0x4f45fa.
struct Unk_04f45d0 { U32 storage[4]; };
extern "C" int sceRtcGetCurrentClockLocalTime(Unk_04f45d0*);
extern "C" int sceRtcGetTime_t(const Unk_04f45d0*, I64*);

void GetPublishStats(void*, Unk_PublishStats*, U32, U32);
void sub_05eeca0();

// [V] Chapter collector view from task.cpp 0x648b50. That TU uses the
// non-trivial story ID wrapper, so the story is passed by value through a pointer.
struct Unk_TaskNode;
struct Unk_StoryId {
    explicit Unk_StoryId(StringId32 id) : m_id(id) {}
    Unk_StoryId(const Unk_StoryId& o) : m_id(o.m_id) {}
    StringId32 m_id;
};
struct Unk_ChapterGroup {
    Unk_TaskNode* m_pFirst;
    Unk_TaskNode* m_pLast;
    I32 m_minChapter;
    I32 m_minValidChapter;
    bool m_unlocked;
    bool m_hasData;
    U8 pad_1a[6];
};
struct Unk_ChapterCollector {
    // [V] Callers store -1 at +0x40c themselves, before the call that yields the story (0x321406).
    Unk_ChapterCollector() : m_storyId(StringId32(-1)) {}
    // INFERRED: constructs and collects at once; the callers do both steps separately [V 0x4f82f9].
    Unk_ChapterCollector(const Unk_StoryId& story) : m_storyId(StringId32(-1)) { sub_0648b50(story); }
    void sub_0648b50(Unk_StoryId story);
    bool Visit(void* a, U32 b);
    U32 m_count;
    U32 pad_004;
    Unk_ChapterGroup m_groups[32];
    I32 m_stopChapter;
    Unk_StoryId m_storyId;
};
struct Unk_156a488_target;
void sub_00571f0(Unk_156a488_target*, U8, bool, const Unk_StoryId&);
extern U8 g_1518510[];
void* sub_0033c20(void*, U32);
bool sub_00342c0(void*, void*);
