// t1ps4/src/game/tasks/task.cpp (TU 626, 0x648840..0x6490c3, 13 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// Game-side helpers over the task graph (manager g_164a780, task-graph-mgr.cpp): init and
// per-frame update forwarders, starting play from the start menu, restarting a story at a
// chapter (with a collector that groups the story's chapter nodes, up to 32 groups), and a
// lookup of per-task ids by kind.
//
// Names with image evidence: TaskPlayStartMenu (assert function name; expression
// 'pSubnode', message 'Missing menu task node!'), ResetStats (DB name).  Everything else is
// a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"     // g_1524a70
#include "unk/process.h"     // Unk_ProcessFromHandle, Unk_ProcessHandle

#define TASK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/tasks/task.cpp"

// Task graph node.  Only the fields used here [V].
struct Unk_TaskNodeInfo
{
    U32 field_00;
    U32 m_kind;        // +0x04 0x195341cf: groups never extend over it
    U32 m_flags;       // +0x08 bit 1: skipped by the chapter collector
};
struct Unk_TaskNodeOwner
{
    U8  pad_00[8];
    U32 m_id;          // +0x08
};
struct Unk_TaskIds    // per-task ids, selected by kind in sub_0648fa0
{
    StringId32 m_ids[10];
};
struct Unk_TaskNode
{
    U8                 pad_00[8];
    U32                m_id;          // +0x08
    U8                 pad_0c[0x20];
    StringId32         m_type;        // +0x2c
    U8                 pad_30[0x34];
    U32                field_64;      // +0x64
    U8                 pad_68[2];
    I16                m_chapter;     // +0x6a -1: none
    U8                 pad_6c[0x2c];
    void*              field_98;      // +0x98
    U8                 pad_a0[8];
    const Unk_TaskIds* m_pIds;        // +0xa8
    U8                 pad_b0[0x20];
    Unk_TaskNodeInfo*  m_pInfo;       // +0xd0
    U8                 pad_d8[0x10];
    Unk_TaskNodeOwner* m_pOwner;      // +0xe8
};

// Story id passed by value; its copy constructor is not trivial (callers copy it into a
// temporary and pass the address) [V].
struct Unk_StoryId
{
    Unk_StoryId(const Unk_StoryId& o) : m_id(o.m_id) {}
    StringId32 m_id;
};

typedef bool (*Unk_TaskVisitFn)(void* a, U32 b, uintptr_t user);

// ---- task graph manager (task-graph-mgr.cpp, TUs 848/849) ----
extern U8  g_164a780[];
extern U32 g_1647ac4;     // current story id (INFERRED)
void          sub_0834530(void* pMgr);                        // init
void          sub_0834ab0(void* pMgr);                        // post-render update
void          sub_0834390(void* pMgr, U32 a);
Unk_TaskNode* sub_0834370(void* pMgr);                        // first node
Unk_TaskNode* sub_0835930(void* pMgr, Unk_TaskNode* pNode);   // next node
Unk_TaskNode* sub_0834f10(void* pMgr);                        // root
Unk_TaskNode* sub_0834ea0(void* pMgr, U32 nameHash);          // node by name hash
Unk_TaskNode* sub_0834db0(void* pMgr, StringId32 a, StringId32 b);
Unk_TaskNode* sub_0835960(void* pMgr, U32 a);
bool          sub_08359e0(void* pMgr, StringId32 id);
void          sub_0832fb0(Unk_TaskNode* pNode, StringId32 a, StringId32 b, Unk_TaskVisitFn fn,
                          uintptr_t user, U32 a5);            // walk with a visitor
Unk_TaskNode* sub_0833650(void* a, U32 b);                    // visitor argument -> node
void          sub_0836410(Unk_TaskNode* pNode, U32 a, U32 b, U32 c, U32 d);
U32           sub_0836450(Unk_TaskNode* pNode);
void          sub_08368f0(Unk_TaskNode* pNode, U32 a, U32 b, const I32* pFrames, U32 c);
void          sub_0836bb0(Unk_TaskNode* pNode, U32 a, const I32* pFrames);
bool          sub_0837ae0(const Unk_TaskNode* pNode);         // starts a chapter group [I]
// ---- other game code ----
Unk_TaskNode* sub_0646f90();                                  // menu task node
Unk_TaskNode* sub_0646f50(Unk_StoryId story);                 // first node of a story
void          sub_0794cd0(void* pRegistry);
void          sub_0021670();
void          sub_0775bf0(void* p);
extern U8     g_1642b90[];
void          sub_0068450(void* p);
extern void*  g_156abe0;
void          sub_06517a0();
void          sub_06512e0();
void          sub_08441f0(void* p, bool a);
void          ResetStats(void* pStats, int mode, U32 a);      // 0x4f6710 [DB name]
void          sub_04f6490(void* pStats, U32 a);
extern U8     g_15eed78[];                                     // stats
void          sub_0bc8410(U32 a, U32 b, const I32* pFrames, U32 c, float f);
extern Unk_ProcessHandle g_164a9c8;
U32           sub_0a7f240(Process* p);
struct Unk_15dee08 { U8 pad_00[0x32]; U8 field_32; };
extern Unk_15dee08 g_15dee08;
struct Unk_15d5d40 { U8 pad_00[0x57a8]; U32 field_57a8; };
extern Unk_15d5d40 g_15d5d40;
StringId32    sub_03f9720(Unk_15d5d40* p, int kind);

static inline void* Unk_GameField(U32 offset) { return *(void**)((U8*)&g_1524a70 + offset); }

// One group of consecutive chapter nodes (0x20 bytes).
struct Unk_ChapterGroup
{
    Unk_TaskNode* m_pFirst;          // +0x00
    Unk_TaskNode* m_pLast;           // +0x08
    I32           m_minChapter;      // +0x10
    I32           m_minValidChapter; // +0x14 5 when the first node has none
    bool          m_unlocked;        // +0x18
    bool          m_hasData;         // +0x19 a node with a chapter and field_98
    U8            pad_1a[6];
};

// Chapter groups of a story (0x410 bytes; built on the stack by sub_06489a0).
struct Unk_ChapterCollector
{
    Unk_ChapterCollector(const Unk_StoryId& story);
    bool Visit(void* a, U32 b);

    U32              m_count;          // +0x000
    U32              pad_004;
    Unk_ChapterGroup m_groups[32];     // +0x008
    I32              m_stopChapter;    // +0x408 -1
    StringId32       m_storyId;        // +0x40c
};

// @func 0x00648840
void sub_0648840()
{
    sub_0834530(g_164a780);
}

// @func 0x00648850
void sub_0648850()
{
    sub_0834ab0(g_164a780);
}

// @func 0x00648860
// Name: TaskPlayStartMenu [string-evidence: assert function name].
void TaskPlayStartMenu(float seconds)
{
    sub_0834390(g_164a780, 2);
    sub_0794cd0(g_1524a70.field_40);
    Unk_TaskNode* pSubnode = sub_0646f90();
    RECON_ASSERTF(pSubnode, "pSubnode", TASK_FILE, "TaskPlayStartMenu", 0x49, "Missing menu task node!");
    const I32 frames = (I32)(seconds * 300.0f);
    sub_0836bb0(pSubnode, 0, &frames);
}

// @func 0x00648930
void sub_0648930()
{
    TaskPlayStartMenu(0.0f);
}

static bool sub_0648970(void* a, U32 b, uintptr_t user);

// @func 0x00648940
void sub_0648940()
{
    sub_0832fb0(sub_0834f10(g_164a780), 0x9cab8bc3, 0x9cab8bc3, sub_0648970, 0, 0);
}

// @func 0x00648970 sym=_ZL11sub_0648970Pvjm
// Visitor: copies a game value into every node's chapter.
static bool sub_0648970(void* a, U32 b, uintptr_t user)
{
    (void)user;
    Unk_TaskNode* pNode = sub_0833650(a, b);
    if (pNode)
        pNode->m_chapter = *(I16*)((U8*)Unk_GameField(0) + 0x2f30);
    return true;
}

static bool sub_0648d70(void* a, U32 b, uintptr_t user);
static bool sub_0648bf0(void* a, U32 b, uintptr_t user);

// @func 0x006489a0
// INFERRED: restart: mode 0 new game, 1 continue, 2 chapter `index` of the story.
void sub_06489a0(int mode, Unk_StoryId story, int index)
{
    sub_0021670();
    sub_0775bf0(g_1642b90);
    if (mode == 0) {
        sub_0068450(g_156abe0);
        sub_06517a0();
    }
    sub_08441f0(Unk_GameField(0x78), mode == 0 || mode == 1);
    ResetStats(g_15eed78, mode, 0);
    Unk_TaskNode* pNode = sub_0646f50(story);
    if (mode == 2) {
        Unk_ChapterCollector chapters(story);
        if (index >= 0 && (U32)index < chapters.m_count)
            pNode = chapters.m_groups[index].m_pFirst;
        sub_06517a0();
    }
    if (pNode)
        sub_0832fb0(sub_0834f10(g_164a780), pNode->m_pOwner->m_id, pNode->m_id, sub_0648bf0, mode, 0);
}

// @func 0x00648b50
Unk_ChapterCollector::Unk_ChapterCollector(const Unk_StoryId& story)
{
    m_count = 0;
    memset(m_groups, 0, sizeof(m_groups));
    m_stopChapter = -1;
    m_storyId = story.m_id;
    if (story.m_id == g_1647ac4)
        sub_0832fb0(sub_0834ea0(g_164a780, 0xd45f3154), 0x194ee0d9, 0x25f35019, sub_0648d70, (uintptr_t)this, 0);
    else
        sub_0832fb0(sub_0834f10(g_164a780), 0xa4576adb, 0x8bd6e756, sub_0648d70, (uintptr_t)this, 0);
}

// @func 0x00648bf0 sym=_ZL11sub_0648bf0Pvjm
// Visitor: clears field_64, and the chapter unless mode 2.
static bool sub_0648bf0(void* a, U32 b, uintptr_t user)
{
    Unk_TaskNode* pNode = sub_0833650(a, b);
    if (pNode) {
        pNode->field_64 = 0;
        if ((int)user != 2)
            pNode->m_chapter = -1;
    }
    return true;
}

// @func 0x00648c20
// INFERRED: leave the current task through node sub_0835960(1).
bool sub_0648c20(bool immediate)
{
    sub_06512e0();
    Unk_TaskNode* pNode = sub_0835960(g_164a780, 1);
    if (!pNode)
        return false;
    sub_0836410(pNode, 0, 1, 0, 0);
    Process* p = Unk_ProcessFromHandle(g_164a9c8.m_pRec, g_164a9c8.m_id);
    I32 frames;
    U32 a;
    if ((p && sub_0a7f240(p) == 0xfd076c39) || immediate) {
        a = sub_0836450(pNode);
        frames = 0;
    } else {
        a = sub_0836450(pNode);
        frames = 150;
    }
    sub_08368f0(pNode, a, 5, &frames, 1);
    sub_04f6490(g_15eed78, 0);
    const I32 fadeFrames = 30;
    sub_0bc8410(0, 150, &fadeFrames, 1, 1.0f);
    return true;
}

// @func 0x00648d70 sym=_ZL11sub_0648d70Pvjm
static bool sub_0648d70(void* a, U32 b, uintptr_t user)
{
    return ((Unk_ChapterCollector*)user)->Visit(a, b);
}

// @func 0x00648d90
bool Unk_ChapterCollector::Visit(void* a, U32 b)
{
    Unk_TaskNode* pNode = sub_0833650(a, b);
    if (!pNode)
        return true;
    if (m_count > 31)
        return false;
    const StringId32 stopType = m_storyId == g_1647ac4 ? 0xec40ba0c : 0x083281e2;
    if (pNode->m_type == stopType) {
        m_stopChapter = pNode->m_chapter;
        return false;
    }
    const I32 chapter = pNode->m_chapter;
    if (pNode->m_pInfo && (pNode->m_pInfo->m_flags & 2))
        return true;

    if (sub_0837ae0(pNode)) {
        const U32 i = m_count++;
        Unk_ChapterGroup& g = m_groups[i];
        g.m_pFirst = pNode;
        g.m_pLast = pNode;
        g.m_minChapter = chapter;
        g.m_minValidChapter = chapter >= 0 ? chapter : 5;
        if (chapter >= 0 && pNode->field_98)
            g.m_hasData = true;
        if (m_count < 2) {
            Unk_TaskNode* pFirst = m_storyId == g_1647ac4
                ? sub_0834db0(g_164a780, 0x194ee0d9, 0x643be9cb)
                : sub_0834db0(g_164a780, 0x43108892, 0x28b1d227);
            g.m_unlocked |= pFirst ? pFirst->m_chapter >= 0 : false;
        } else {
            g.m_unlocked |= !(m_groups[i - 1].m_minChapter < 0);
        }
        return true;
    }

    if (m_count == 0)
        return true;
    Unk_ChapterGroup& g = m_groups[m_count - 1];
    g.m_pLast = pNode;
    if (chapter >= 0 && pNode->field_98)
        g.m_hasData = true;
    if (pNode->m_pInfo->m_kind == 0x195341cf || !pNode->field_98)
        return true;
    g.m_minChapter = g.m_minChapter > chapter ? chapter : g.m_minChapter;
    if (chapter >= 0)
        g.m_minValidChapter = g.m_minValidChapter <= chapter ? g.m_minValidChapter : chapter;
    return true;
}

// @func 0x00648fa0
// INFERRED: id of kind `kind` (0..8) for pNode, or for the first node with ids; 0 when unset
// (0xf114b39d).
StringId32 sub_0648fa0(int kind, Unk_TaskNode* pNode)
{
    if (g_15dee08.field_32) {
        if (sub_08359e0(g_164a780, 0xf26a97ed))
            return 0x91bd865a;
        if (g_15d5d40.field_57a8 < 3)
            return 0;
        return sub_03f9720(&g_15d5d40, kind);
    }
    const Unk_TaskIds* pIds;
    if (pNode) {
        pIds = pNode->m_pIds;
        if (!pIds)
            return 0;
    } else {
        pNode = sub_0834370(g_164a780);
        if (!pNode)
            return 0;
        while (!(pIds = pNode->m_pIds)) {
            pNode = sub_0835930(g_164a780, pNode);
            if (!pNode)
                return 0;
        }
    }
    StringId32 id;
    switch (kind) {
    case 0: id = pIds->m_ids[0]; break;
    case 1: id = pIds->m_ids[1]; break;
    case 2: id = pIds->m_ids[2]; break;
    case 7: id = pIds->m_ids[3]; break;
    case 3: id = pIds->m_ids[4]; break;
    case 4: id = pIds->m_ids[5]; break;
    case 5: id = pIds->m_ids[6]; break;
    case 6: id = pIds->m_ids[8]; break;
    case 8: id = pIds->m_ids[9]; break;
    default: return 0;
    }
    return id == 0xf114b39d ? 0 : id;
}
