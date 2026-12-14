// Task graph declarations (shared/src/gamelib/tasks/): the task graph manager
// (task-graph-mgr.cpp, TU 848), the task graph objects it owns and the task nodes, as seen from
// TU 848 and its callers.  NOT an original header.
//
// Owner: o55-gspl-2 (first author, for task-graph-mgr.cpp).  Others may append; do not reorder
// existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
//
// The manager object is g_164a780.  Older files declare it `extern U8 g_164a780[]` (unk/level.h,
// task.cpp, nd-script-funcs.cpp, ...) and pass it as `void*`; the free functions below keep that
// `void* pMgr` first parameter so every existing declaration stays valid.  The typed object is
// reachable as g_164a780_obj (same symbol, asm label; precedent unk/nav.h g_NavPathNodeMgr).
#ifndef UNK_GAMELIB_TASKS_H
#define UNK_GAMELIB_TASKS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"     // U8..U64, I32, StringId32
#include "unk/hashtable.h"   // Unk_HashTable
#include "unk/process-handle.h"   // Unk_ProcessHandle (TU 849 subnode fields)
#include "../../shared/corelib/job/job-system.h"   // GetActiveJobId, GetCurrent, sub_0c823a0

// ---------------------------------------------------------------------------
// Task node (task-node.cpp / task-subnode.cpp; layout from TU 848 and TU 850).
// ---------------------------------------------------------------------------

// Node definition reached through Unk_TaskNode::m_pDef. [V 0x8359e0, 0x8356f0]
// TU 849 (o55-gtask-1): it is the task that owns the subnode; the walkers of TU 847 take it with
// its id, and +0x30 is the graph (Unk_TaskGraph::field_70 / m_pMgr reached through it).
struct Unk_TaskGraph;
struct Unk_TaskNode;
struct Unk_TaskSubnodeList                 // [V 0x837870] subnodes of a task
{
    I32            m_count;     // +0x00 [V]
    U8             pad_04[0x0c];
    Unk_TaskNode** m_ppNodes;   // +0x10 [V]
};
struct Unk_TaskNodeDef
{
    U8          pad_00[8];
    StringId32  m_id;          // +0x08 [V] compared with a node id (0x8359e0); AddCommand id 1
    U32         pad_0c;
    const char* field_10;      // +0x10 [V] level name added to the want-load set (0x8356f0)
    StringId32  field_18;      // +0x18 [V] level id (0x835f70, 0x836820, 0x836e50) [I role]
    U32         pad_1c;
    Unk_TaskSubnodeList* field_20;   // +0x20 [V 0x837870]
    U8          pad_28[8];
    Unk_TaskGraph* m_pGraph;   // +0x30 [V] (0x836140, 0x836340, ...)
};

// TU 849 (o55-gtask-1): continue target of a subnode (+0x98 default, or the record of the
// continue table matching the continue id).  +0x00/+0x18/+0x1c are spawner ids tried in the
// order +0x1c, +0x18, +0x00 (0x835e00); +0x3c flag bits 1|2, 3, 4 are tested. [V]
struct Unk_TaskNodeLink
{
    StringId32 field_00;   // +0x00 [V]
    U8         pad_04[0x14];
    StringId32 field_18;   // +0x18 [V]
    StringId32 field_1c;   // +0x1c [V]
    U8         pad_20[0x1c];
    U8         field_3c;   // +0x3c [V] bits 0x02|0x04, 0x08, 0x10
};
struct Unk_TaskContinueEntry   // 0x18 bytes [V 0x836460]
{
    U8                pad_00[8];
    StringId32        m_id;        // +0x08 [V] continue id
    U32               pad_0c;
    Unk_TaskNodeLink* m_pTarget;   // +0x10 [V]
};
struct Unk_TaskContinueTable
{
    Unk_TaskContinueEntry* m_pEntries;   // +0x00 [V]
    I32                    m_count;      // +0x08 [V] signed (movsxd; jle)
};
struct Unk_TaskNodeInfo        // [V 0x837100, 0x837300]
{
    U32        field_00;
    StringId32 m_kind;     // +0x04 [V] 0x195341cf (switch level), 0xf114b39d (no completion process); else process type id
    U32        field_08;   // +0x08 [V 0x648d90] bit 1: skipped by the chapter collector (task.cpp, TU 626)
    StringId32 field_0c;   // +0x0c [V 0x64716a] DC record id looked up in module +0x2f94 (TU 624)
    U32        field_10;   // +0x10 [V] non-zero: second level name (0x837100)
};
struct Unk_ScriptLambda;
struct Unk_TaskIds             // per-task ids, selected by kind in 0x648fa0 (task.cpp, TU 626) [V]
{
    StringId32 m_ids[10];
};

// TU 849 (o55-gtask-1) adds the offsets task-subnode.cpp touches; the pads that were here are
// split, no offset moved.  Names: m_kind / m_id were given from TU 848/850; in TU 849 +0x08 is
// the key the walkers look the subnode up by.  m_state values [V]: 0 initial, 1 (0x837920),
// 2 started (0x837100), 3 completed (0x837300), 4 (0x837680).
struct Unk_TaskNode
{
    U8               pad_00[8];
    U32              m_kind;       // +0x08 [V] compared with 0xc2e35247 / 0x0bac7532 (TU 850); AddCommand id 2
    U8               pad_0c[0x18 - 0x0c];
    const char*      field_18;     // +0x18 [V] name added to the want-load set when field_20 != 0
    I32              field_20;     // +0x20 [V] level id (TU 849: sub_07a0370 / sub_079f680)
    U8               pad_24[0x2c - 0x24];
    U32              m_id;         // +0x2c [V] (TU 850, 0x835a50); 0x96414b8e tested by 0x8368f0
    Unk_ProcessHandle m_hProcess30;   // +0x30 [V] completion process (0x837300)
    Unk_ProcessHandle m_hProcess40;   // +0x40 [V] state-script process (0x837300)
    Unk_ProcessHandle m_hProcess50;   // +0x50 [V] PreResetter / start process (0x8368f0, 0x837100)
    U32              m_state;      // +0x60 [V]
    U16              field_64;     // +0x64 [V] bit 1 script loaded, bit 2 set by 0x8368f0
    U16              field_66;     // +0x66 [V] incremented by 0x837300
    U16              field_68;     // +0x68 [V]
    I16              field_6a;     // +0x6a [V] raised to a game value by 0x837650
    U32              field_6c;     // +0x6c [V] frame value stored at completion
    U8               pad_70[0x7c - 0x70];
    StringId32       m_continueId; // +0x7c [V]
    U8               pad_80[8];
    union {
        U64          m_flags88;    // +0x88 [V] masks 0x1, 0x2, 0x4, 0x10, 0x40, 0x80, 0x800001, 0x1000002, 0x2000000
        struct {
            U8       pad_88[2];
            U8       field_8a;     // +0x8a [V] bit 2 tested by 0x835960
        };
    };
    U8               pad_90[8];
    Unk_TaskNodeLink*      m_pDefault;     // +0x98 [V]
    Unk_TaskContinueTable* m_pContinues;   // +0xa0 [V]
    const Unk_TaskIds* field_a8;   // +0xa8 [V 0x648fa0] NULL: none
    StringId32       m_scriptId;   // +0xb0 [V] script module loaded / unloaded (sub_0bbf0b0 / sub_0bbf160)
    U32              pad_b4;
    const Unk_ScriptLambda* field_b8;   // +0xb8 [V] EvalEx(1 arg) when played (0x8368f0)
    const Unk_ScriptLambda* field_c0;   // +0xc0 [V] EvalEx(1 arg) at completion (0x837300)
    const Unk_ScriptLambda* field_c8;   // +0xc8 [V] EvalEx(2 args) in 0x837680
    Unk_TaskNodeInfo* m_pInfo;     // +0xd0 [V]
    U8               pad_d8[0xe8 - 0xd8];
    Unk_TaskNodeDef* m_pDef;       // +0xe8 [V]
    U8               pad_f0[0x100 - 0xf0];
    U32              field_100;    // +0x100 [V 0x837b90]
};

// ---------------------------------------------------------------------------
// Task graph object: one per imported DC symbol, 0x78 bytes (operator new 0x78 in 0x834170).
// Constructor inlined at both creation sites. [V 0x834170, 0x8342a0]
// ---------------------------------------------------------------------------
struct Unk_TaskGraphMgr;
struct Unk_TaskGraph
{
    U32               m_id;          // +0x00 [V] hash-table key
    U32               pad_04;
    void*             m_pSymbol;     // +0x08 [V] DC symbol
    U64               field_10;      // +0x10 [V] 0
    U64               field_18;      // +0x18 [V] 0
    U8                pad_20[0x4c - 0x20];
    U32               field_4c;      // +0x4c [V] 0
    U8                field_50;      // +0x50 [V] 0
    U8                pad_51[7];
    Unk_TaskGraphMgr* m_pMgr;        // +0x58 [V]
    U32               field_60;      // +0x60 [V] 0
    U32               pad_64;
    void*             field_68;      // +0x68 [V] NULL
    U8                field_70;      // +0x70 [V] set to 1 when a subnode changes state (TU 849)
    U8                pad_71[7];

    Unk_TaskGraph(U32 id, void* pSymbol, Unk_TaskGraphMgr* pMgr)
        : m_id(id), m_pSymbol(pSymbol), field_10(0), field_18(0), field_4c(0), field_50(0),
          m_pMgr(pMgr), field_60(0), field_68(NULL) {}
};

// task-graph.cpp / task-node.cpp / task-subnode.cpp callees (TUs 847-849, not reconstructed).
void          sub_0832880(Unk_TaskGraph* pGraph);                                // 0x832880 set up a new graph [I]
Unk_TaskNode* sub_0832af0(Unk_TaskGraph* pGraph, StringId32 id);                 // 0x832af0 node by one id [I]
Unk_TaskNode* sub_0832b60(Unk_TaskGraph* pGraph, StringId32 id1, StringId32 id2); // 0x832b60 node by two ids [I]
void          sub_0833070(Unk_TaskGraph* pGraph, U32 mode);                      // 0x833070 [V args]
bool          sub_0833130(Unk_TaskGraph* pGraph);                                // 0x833130 [V al tested]
// sub_0833d90 (0x833d90) is declared below with Unk_TaskLevelRef (TU 847 block).
bool          sub_0836630(Unk_TaskNode* pNode);                                  // 0x836630 [V al tested]
Unk_TaskNode* sub_08364f0(Unk_TaskNode* pNode, bool b);                          // 0x8364f0 [V tail call]
void          sub_08368f0(Unk_TaskNode* pNode, U32 a, U32 b, const I32* pFrames, U32 c);   // 0x8368f0 (same as task.cpp)
void          sub_0836c40(Unk_TaskNode* pNode);                                  // 0x836c40
void          sub_08378e0(Unk_TaskNode* pNode, int a);                           // 0x8378e0 (same as nd-script-funcs.cpp)
extern void*  g_164a9f8;      // TU 849 global cleared by task command 2 [V 0x834c3d]
extern U8     g_164a910;      // bool setting (settings.cpp registered default 0) [V 0x834879]
extern U8     g_164a911[];    // console command record of 'switch-to-task' [V 0x835db2]

// ---------------------------------------------------------------------------
// Task graph manager (g_164a780), 0x158 bytes.  Layout from the static initialiser 0x835c60
// and Init 0x834530.
// ---------------------------------------------------------------------------

// Intrusive link and pooled list node. [V 0x8352f0]
struct Unk_TaskLink
{
    Unk_TaskLink* m_pNext;   // +0x00
    Unk_TaskLink* m_pPrev;   // +0x08

    void Unlink()
    {
        m_pNext->m_pPrev = m_pPrev;
        m_pPrev->m_pNext = m_pNext;
        m_pNext = NULL;
        m_pPrev = NULL;
    }
    void InsertBefore(Unk_TaskLink* pWhere)
    {
        m_pPrev = pWhere->m_pPrev;
        m_pNext = pWhere;
        pWhere->m_pPrev = this;
        m_pPrev->m_pNext = this;
    }
};
struct Unk_TaskListNode : Unk_TaskLink
{
    Unk_TaskNode* m_pInfo;   // +0x10 [V] ('pInfo' assert text names the node)
    Unk_TaskListNode() { m_pNext = NULL; m_pPrev = NULL; }
};

// A list of task nodes with a fixed pool of 16 list nodes, 0x30 bytes. [V 0x834530, 0x833fe0]
struct Unk_TaskList
{
    Unk_TaskLink      m_head;    // +0x00 self-linked when empty
    Unk_TaskListNode* m_pPool;   // +0x10 new[]
    U32               m_count;   // +0x18
    U32               pad_1c;
    Unk_TaskLink      m_free;    // +0x20 free nodes

    Unk_TaskList()
    {
        m_head.m_pNext = &m_head;
        m_head.m_pPrev = &m_head;
        m_pPool = NULL;
        m_count = 0;
        m_free.m_pNext = NULL;
        m_free.m_pPrev = NULL;
    }
    ~Unk_TaskList()
    {
        if (m_pPool) {
            delete[] m_pPool;
            m_pPool = NULL;
        }
    }
    void Init(U32 count)
    {
        m_count = count;
        m_pPool = new Unk_TaskListNode[count];
        for (I32 i = 0; (U32)i < m_count; ++i) {
            m_pPool[i].m_pNext = &m_pPool[i + 1];
            m_pPool[i].m_pPrev = &m_pPool[i - 1];
        }
        m_pPool[0].m_pPrev = &m_free;
        m_pPool[m_count - 1].m_pNext = &m_free;
        m_free.m_pPrev = &m_pPool[m_count - 1];
        m_free.m_pNext = &m_pPool[0];
        m_head.m_pNext = &m_head;
        m_head.m_pPrev = &m_head;
    }
    static Unk_TaskListNode* NodeOf(Unk_TaskLink* p) { return (Unk_TaskListNode*)p; }

    void AddToList(Unk_TaskNode* pNode);     // 0x8352f0 [N assert function name]
    void sub_0835690(Unk_TaskNode* pNode);   // 0x835690 remove (back to the free list) [I]
};

// Queued command, 0x18 bytes; constructor values from the static initialiser. [V 0x835c60]
struct Unk_TaskCommand
{
    I32 m_type;     // +0x00 [V] 1 play, 2, 3 complete (0x834ab0)
    U32 m_id1;      // +0x04 [V] node def id
    U32 m_id2;      // +0x08 [V] node kind
    I32 m_mode;     // +0x0c [V]
    I32 m_frames;   // +0x10 [V]
    U8  m_flag;     // +0x14 [V]
    U8  pad_15[3];

    Unk_TaskCommand() : m_type(0), m_id1(0), m_id2(0), m_mode(2), m_frames(0), m_flag(1) {}
};

// Recursive job lock (owner: active job id, or native thread handle | bit 62); same scheme as
// unk/game-ai.h Unk_NpcMgrLock and process-tree.cpp. [V 0x834390]
struct Unk_TaskMgrLock
{
    volatile I64 m_owner;   // +0x00 [V] cmpxchg / xchg
    U64          field_08;
    U32          m_count;   // +0x10 [V] recursion count
    U32          pad_14;

    Unk_TaskMgrLock()
    {
        __sync_lock_test_and_set(&m_owner, (I64)0);
        m_count = 0;
    }
    static I64 OwnerId()
    {
        I64 id = GetActiveJobId();
        if (id < 0) {
            Unk_Thread t = GetCurrent();
            id = (I64)(uintptr_t)sub_0c823a0(&t) | 0x4000000000000000LL;
        }
        return id;
    }
    void Lock()
    {
        I64 id = OwnerId();
        while (m_owner != id && !__sync_bool_compare_and_swap(&m_owner, (I64)0, id))
            ;
        ++m_count;
        __builtin_ia32_lfence();
    }
    void Unlock()
    {
        __builtin_ia32_sfence();
        I64 id = OwnerId();
        if (m_owner == id && --m_count == 0)
            __sync_lock_test_and_set(&m_owner, (I64)0);
    }
};

// Object at manager +0xa8 (never set in TU 848). [V 0x834390 slot +8, 0x834d51 slot +0]
class Unk_TaskMgrListener
{
public:
    virtual void vf_00();
    virtual void vf_08(U32 mode);
    // Slots called from task-subnode.cpp (TU 849, o55-gtask-1) [V]; roles [I].
    virtual void vf_10(Unk_TaskNode* pNode, U32 mode);              // 0x836b56 subnode played
    virtual void vf_18(Unk_TaskNode* pNode);                        // 0x8371e0 subnode started
    virtual void vf_20(Unk_TaskNode* pNode, bool b);                // 0x83735d subnode completed
    virtual void vf_28(Unk_TaskNode* pNode, U32 mode);              // 0x837794 (0x837680)
    virtual void vf_30(Unk_TaskNode* pNode, StringId32 continueId, bool a, bool b);   // 0x836443 continue set
};

typedef Unk_HashTable<U32, Unk_TaskGraph*> Unk_TaskGraphTable;

struct Unk_TaskGraphMgr
{
    enum { kMaxQueuedTaskCommands = 5 };   // [N assert text, AddCommand line 0x74]

    Unk_TaskGraphTable   m_graphs;                    // +0x000 [V] key: graph id
    Unk_TaskList         m_list48;                    // +0x048 [V] active nodes (INFERRED)
    Unk_TaskList         m_list78;                    // +0x078 [V]
    Unk_TaskMgrListener* m_pListener;                 // +0x0a8 [V]
    const char*          field_b0;                    // +0x0b0 [V] last level name (0x8356f0)
    const char*          field_b8;                    // +0x0b8 [V] last second level name
    Unk_TaskCommand      m_commands[kMaxQueuedTaskCommands];   // +0x0c0 [V]
    U32                  m_numQueuedTaskCommands;     // +0x138 [N assert text]
    U32                  m_changeId;                  // +0x13c [V] incremented, skipping 0
    Unk_TaskMgrLock      m_lock;                      // +0x140 [V]

    Unk_TaskGraphMgr()
    {
        m_graphs.m_numBuckets = 0;
        m_graphs.m_initialized = false;
        m_graphs.m_buckets = NULL;
        m_graphs.m_pDeadList = NULL;
    }

    void BumpChangeId()
    {
        U32 id = m_changeId + 1;
        if (id == 0)
            id = m_changeId + 2;
        m_changeId = id;
    }
    // Graph walks (inlined at several sites): first non-NULL node of any graph.
    Unk_TaskNode* FindNode(StringId32 id)
    {
        for (Unk_TaskGraphTable::Iter it = m_graphs.Begin(); it.node != m_graphs.EndNode();
             Unk_TaskGraphTable::Advance(it))
            if (Unk_TaskNode* p = sub_0832af0(it.node->value, id))
                return p;
        return NULL;
    }
    Unk_TaskNode* FindNode(StringId32 id1, StringId32 id2)
    {
        for (Unk_TaskGraphTable::Iter it = m_graphs.Begin(); it.node != m_graphs.EndNode();
             Unk_TaskGraphTable::Advance(it))
            if (Unk_TaskNode* p = sub_0832b60(it.node->value, id1, id2))
                return p;
        return NULL;
    }

    void AddCommand(const Unk_TaskCommand* pCmd);   // 0x8348c0 [N assert function name]
};
extern Unk_TaskGraphMgr g_164a780_obj __asm__("g_164a780");

// task-graph-mgr.cpp entry points (all take the manager as void*, see the top comment).
struct Unk_NameSet;   // level/load-registry.cpp
struct Unk_ScriptObserverArg;
void            sub_0834390(void* pMgr, U32 mode);
void            sub_0834530(void* pMgr);
bool            sub_0834ab0(void* pMgr);
Unk_TaskNode*   sub_0834370(void* pMgr);
void            sub_08349d0(void* pMgr, Unk_TaskNode* pNode, const I32* pFrames, int mode, int flag);
void            sub_0834a10(void* pMgr, Unk_TaskNode* pNode);
void            sub_0834a60(void* pMgr, Unk_TaskNode* pNode);
Unk_TaskNode*   sub_0834db0(void* pMgr, StringId32 a, StringId32 b);
void            sub_0834e80(void* pMgr);
Unk_TaskGraph*  sub_0834ea0(void* pMgr, U32 graphId);
Unk_TaskGraph*  sub_0834f10(void* pMgr);
Unk_TaskNode*   sub_0834f80(void* pMgr, U32 graphId, StringId32 id1, StringId32 id2);
Unk_TaskNode*   sub_0835010(void* pMgr, StringId32 id);
void            sub_08350c0(void* pMgr, Unk_TaskNode* pNode);
void            sub_08353a0(void* pMgr, Unk_TaskNode* pNode);
void            sub_0835510(void* pMgr, Unk_TaskNode* pNode);
void            sub_08356f0(void* pMgr, Unk_NameSet* pOut, bool b);
Unk_TaskNode*   sub_0835930(void* pMgr, Unk_TaskNode* pNode);
Unk_TaskNode*   sub_0835960(void* pMgr, bool b);
bool            sub_08359e0(void* pMgr, StringId32 nodeId);
bool            sub_0835a10(void* pMgr, StringId32 nodeId, StringId32 value);
bool            sub_0835a50(void* pMgr, U32 id);
void            sub_0835a80(void* pMgr, bool b, void* pOwner);

// ---------------------------------------------------------------------------
// TU 847 (tasks, path-less, not reconstructed): walkers over a task's subnodes, called from
// task-subnode.cpp (TU 849).  Appended by o55-gtask-1.  Argument roles [V] from the call sites;
// return values are never read there, so they are declared void [I].
// ---------------------------------------------------------------------------
// o55-gtask-2: b is 32-bit: the walker calls the visitor with esi = a 32-bit id (0x833b80) and
// 0x833650 / 0x832ba0 pass it on as the key of sub_0bc4820 (esi). [V]
typedef bool (*Unk_TaskVisitFn)(void* a, U32 b, void* pUser);           // (a, b) -> sub_0833650
typedef bool (*Unk_TaskNodeVisitFn)(Unk_TaskNode* pNode, void* pUser);  // sub_0833780
typedef bool (*Unk_TaskDefVisitFn)(Unk_TaskNodeDef* pDef, void* pUser); // sub_0833660
// {name, id} pair returned in rax:rdx by 0x833d90 (+0x10/+0x18/+0x1c of the found task) and
// 0x833ec0 (+0x10/+0x18). [V]
struct Unk_TaskLevelRef
{
    const char* m_string;   // +0x00
    StringId32  m_id;       // +0x08
    U32         field_0c;   // +0x0c
};
// 0x833d90 returns the pair in rax:rdx (rdx is read by 0x835f70; o55-gtask-2 merged the former
// const char* declaration and its sub_0833d90_ref alias into this one).
Unk_TaskLevelRef sub_0833d90(Unk_TaskNodeDef* pDef);
Unk_TaskLevelRef sub_0833ec0(Unk_TaskNodeDef* pDef);                       // 0x833ec0 [V rax:rdx]
Unk_TaskNodeDef* sub_0832fb0(Unk_TaskGraph* pGraph, StringId32 defId, StringId32 nodeId,
                          Unk_TaskVisitFn fn, void* pUser, bool b);        // 0x832fb0 (TU 846)
Unk_TaskNode* sub_0833650(void* a, U32 b);                                // 0x833650 visitor args -> subnode
// TU 846, appended by o55-gtask-2 for task-subnode-collection.cpp (TU 850). [V 0x832c30, 0x832ba0]
// 0x832c30 walks from the graph's DC symbol (+0x08, then +0x08) like 0x832fb0; 0x832ba0 looks
// the visitor's (a, b) up in a->+0x08->+0x00 and yields the task (its +0x08 id is compared in
// 0x838040; 0x833d90 calls it with (graph, id) and reads +0x10/+0x18/+0x1c).
U32              sub_0832c30(Unk_TaskGraph* pGraph, StringId32 nodeId, Unk_TaskVisitFn fn, void* pUser, bool b);
Unk_TaskNodeDef* sub_0832ba0(void* a, U32 b);
void          sub_0833660(Unk_TaskNodeDef* pDef, StringId32 id, Unk_TaskDefVisitFn fn, void* pUser, bool b);
void          sub_0833780(Unk_TaskNodeDef* pDef, StringId32 nodeId, Unk_TaskNodeVisitFn fn, void* pUser, bool b);
U32           sub_0833a30(Unk_TaskNodeDef* pDef, StringId32 nodeId, Unk_TaskVisitFn fn, void* pUser, bool b);

// ---------------------------------------------------------------------------
// task-subnode.cpp (TU 849, o55-gtask-1).  Roles [I]; see the file header.
// ---------------------------------------------------------------------------
struct Unk_Mat44;
struct Unk_Vec4;
class Level;
bool              sub_0835e00(Unk_Mat44* pOut, const Unk_TaskNodeLink* pLink, Level* pLevel);
bool              sub_0835f70(Unk_TaskNode* pNode);
bool              sub_0835fd0(Unk_TaskNode* pNode, Unk_Vec4* pPosOut);
Unk_TaskNodeLink* sub_08360e0(Unk_TaskNode* pNode);
I32               sub_0836140(Unk_TaskNode* pNode);
StringId32        sub_0836190(Unk_TaskNode* pNode);
Unk_TaskNode*     sub_08361d0(Unk_TaskNode* pNode, bool b);
void              sub_0836250(Unk_TaskNode* pNode, Unk_TaskNodeVisitFn fn, void* pUser, bool b);
void              sub_0836270(Unk_TaskNode* pNode);
void              sub_08362b0(Unk_TaskNode* pNode);
bool              sub_08362e0(Unk_TaskNode* pNode, U32 mode);
void              sub_0836310(Unk_TaskNode* pNode, U32 mode);
void              sub_0836340(Unk_TaskNode* pNode, U32 mode);
void              sub_08363f0(Unk_TaskNode* pNode, U32 state);
void              sub_0836410(Unk_TaskNode* pNode, StringId32 continueId, bool quiet, bool a, bool b);
StringId32        sub_0836450(Unk_TaskNode* pNode);
Unk_TaskNodeLink* sub_0836460(Unk_TaskNode* pNode, StringId32 continueId);
I32               sub_08364b0(Unk_TaskNode* pNode);
Unk_TaskContinueEntry* sub_08364d0(Unk_TaskNode* pNode, I32 i);
bool              sub_08366f0(Unk_TaskNode* pNode);
bool              sub_0836730(Unk_TaskNode* pNode);
StringId32        sub_0836820(Unk_TaskNode* pNode);
void              sub_0836bb0(Unk_TaskNode* pNode, U32 continueId, const I32* pFrames);
void              sub_0836be0(Unk_TaskNode* pNode, U32 continueId);
void              sub_0836c10(Unk_TaskNode* pNode);
bool              sub_0836c70(Unk_TaskNode* pNode);
bool              sub_0836e50(Unk_TaskNode* pNode);
void              sub_0837100(Unk_TaskNode* pNode);
void              sub_0837300(Unk_TaskNode* pNode, bool b);
bool              sub_08375f0();
void              sub_0837650(Unk_TaskNode* pNode, U32 mode);
bool              sub_0837680(Unk_TaskNode* pNode, U32 mode, bool walk);
void              sub_0837920(Unk_TaskNode* pNode);
bool              sub_08379a0(Unk_TaskNode* pNode);
bool              sub_0837a00(Unk_TaskNode* pNode);
bool              sub_0837a50(Unk_TaskNode* pNode);
bool              sub_0837a60(Unk_TaskNode* pNode);
bool              sub_0837ac0(Unk_TaskNode* pNode);
bool              sub_0837ad0(Unk_TaskNode* pNode);
bool              sub_0837ae0(Unk_TaskNode* pNode);
bool              sub_0837af0(Unk_TaskNode* pNode);
bool              sub_0837b10(Unk_TaskNode* pNode);
float             sub_0837b50();
void              sub_0837b80(bool b);
U32               sub_0837b90(Unk_TaskNode* pNode);

// Appended by o55-gunk-4 (tu_0592.cpp): the task graph's process handle (same declaration as
// task.cpp; nd-script-funcs.cpp reaches it as g_164a780 + 0x248).  [V 0x5edd20]
extern Unk_ProcessHandle g_164a9c8;

#endif // UNK_GAMELIB_TASKS_H
