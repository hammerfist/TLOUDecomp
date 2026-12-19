// Story and chapter queries used by game menus (game/tasks, TUs 624 and 626).
// NOT an original header. Owner: menu1. [V] Mirrors task.cpp's file-local declarations.
// UNRESOLVED: consolidate those declarations here when TU 626 is next claimed.
#pragma once
#include "unk/gamelib-tasks.h"

struct Unk_StoryId
{
    explicit Unk_StoryId(StringId32 id) : m_id(id) {}
    Unk_StoryId(const Unk_StoryId& o) : m_id(o.m_id) {}
    StringId32 m_id;
};

Unk_TaskNode* sub_0646f50(Unk_StoryId story); // [V] 0x3222db

// One group of consecutive chapter nodes (0x20 bytes).
struct Unk_ChapterGroup
{
    Unk_TaskNode* m_pFirst;          // +0x00
    Unk_TaskNode* m_pLast;           // +0x08
    I32           m_minChapter;      // +0x10
    I32           m_minValidChapter; // +0x14 5 when the first node has none
    bool          m_unlocked;        // +0x18
    bool          m_hasData;         // +0x19 a node with a chapter and a default target (+0x98)
    U8            pad_1a[6];
};

// Chapter groups of a story (0x410 bytes; built on the stack by sub_06489a0).
struct Unk_ChapterCollector
{
    // [V] Callers store -1 at +0x40c themselves, before the call that yields the story (0x321406).
    Unk_ChapterCollector() : m_storyId(StringId32(-1)) {}
    void sub_0648b50(Unk_StoryId story);
    bool Visit(void* a, U32 b);

    U32              m_count;          // +0x000
    U32              pad_004;
    Unk_ChapterGroup m_groups[32];     // +0x008
    I32              m_stopChapter;    // +0x408 -1
    Unk_StoryId      m_storyId;        // +0x40c
};

// [V] Collection used by 0x322320. Same layout as TU 850.
struct GameTaskSubnodeCollection
{
    enum { kMaxSubnodes = 0x280 };

    U32           m_numTaskSubnodes;           // +0x00
    U32           m_id;                        // +0x04
    bool          m_flag;                      // +0x08
    U8            pad_09[7];
    Unk_TaskNode* m_subnodes[kMaxSubnodes];    // +0x10
};

void sub_0837fb0(GameTaskSubnodeCollection* self, const U32* pId, bool flag);
Unk_TaskNode* sub_08380a0(const GameTaskSubnodeCollection* self, U32 id);
Unk_TaskNode* sub_03222b0(const Unk_StoryId& story);

// [V] treasuremanager.cpp, called by the chapter menu at 0x321569..0x321606.
uint32_t sub_00691f0(void* manager);
void* sub_0069210(void* manager, int index);
bool sub_0069250(void* manager, uint32_t id);
extern bool g_1569428, g_1569429;

Unk_TaskNode* sub_0646f90();
void sub_06489a0(int mode, Unk_StoryId story, int index);

// ---- opus-night: TU 624 (tu_0624.cpp) ----
// Fraction (0..1) of the counted task subnodes of a story that are complete (sub_0837ad0).
float sub_0646ff0(Unk_StoryId story);                           // 0x646ff0
// Sum of the DC value +0x24 over the complete subnodes of a task node (visitor sub_0647140).
float sub_06470f0(Unk_TaskNode* pNode);                         // 0x6470f0
bool  sub_0647140(void* a, U32 b, void* pUser);                 // 0x647140 Unk_TaskVisitFn
