// shared/src/gamelib/tasks/task-graph-mgr.cpp (TU 848, 0x833fe0..0x835dfa, 37 functions).
// Path from the assert file string (AddToList / AddCommand).  Reconstructed by o55-gspl-2.
//
// The task graph manager g_164a780 (Unk_TaskGraphMgr, unk/gamelib-tasks.h): a hash table of task
// graphs keyed by id (one graph per imported DC symbol, created by the script observer g_164a8e0
// with key 0x832a49d8), two pooled lists of task nodes, a queue of at most five task commands
// (play / 2 / complete) run by 0x834ab0, and a recursive job lock.  A console command
// 'switch-to-task' queues a play command for the named node.
//
// Names with image evidence: AddToList, AddCommand (assert function names), pInfo,
// m_numQueuedTaskCommands, kMaxQueuedTaskCommands (assert text), $cmd::switch-to-task
// (registration string).  Everything else is INFERRED or a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/gamelib-tasks.h"
#include "unk/level.h"        // Level, Unk_LevelMgr, sub_0797000, sub_07935f0
#include "unk/startup.h"      // g_1524a70, PushAllocator, PopAllocator
#include "unk/script.h"       // sub_0bba720 (RegisterObserver)
#include "unk/ndlib-io.h"     // sub_09ada40, settings sub_0bcb980 / sub_0bc8410 / sub_0bc9f30 / sub_0bca9e0
#include "unk/ndlib-util.h"   // StringToStringId

#define TASK_GRAPH_MGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/tasks/task-graph-mgr.cpp"

// Script observer base (script-manager.cpp, TU 1372).  File-local copy of the class that
// vox-action.cpp / vox-remap.cpp also declare locally (no shared header defines it yet).
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

// The task-graph observer g_164a8e0: vtable vt_14e3d78 (8 slots: 0x834030, 0x835ad0, 0x834170,
// 0x17f00, 0x834340, 0x17f10, 0x56680, 0x17f20), 0x30 bytes, key 0x832a49d8.  Slots 3, 5 and 7
// are the base defaults.  Class name UNRESOLVED.
class Unk_TaskGraphObserver : public Unk_ScriptObserver
{
public:
    Unk_TaskGraphObserver();
    virtual ~Unk_TaskGraphObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, Unk_ScriptObserverArg arg);
    // UNRESOLVED: slot 6 is 0x56680, an empty function emitted in TU 60 rather than the base
    // default 0x17f20; written as an inline empty override.
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi) {}
};

extern Unk_TaskGraphMgr g_164a780_obj __asm__("g_164a780");
Unk_TaskGraphMgr g_164a780_obj __asm__("g_164a780");
extern Unk_TaskGraphObserver g_164a8e0;
Unk_TaskGraphObserver g_164a8e0;

// @func 0x00833fe0 sym=_ZN16Unk_TaskGraphMgrD1Ev
// Destructor of g_164a780 (registered with __cxa_atexit by the static initialiser): the list
// destructors free both node pools (+0x78 first).  Implicit destructor.

// @func 0x00834030 sym=_ZN21Unk_TaskGraphObserverD2Ev
Unk_TaskGraphObserver::~Unk_TaskGraphObserver()
{
}

// @func 0x00834040 sym=_ZL18cmd_switch_to_taskiPPc
// Name: DB '$cmd::switch-to-task' [string-evidence: command 'switch-to-task', 0x835db9].
// switch-to-task <node>: queue a play command (mode 2, 0 frames, flag 1) for the first node of
// any graph with that id.
static void cmd_switch_to_task(int argc, char** argv)
{
    if (argc != 2)
        return;
    StringId32 id = StringToStringId(argv[1], true);
    Unk_TaskNode* pNode = g_164a780_obj.FindNode(id);
    if (!pNode)
        return;
    Unk_TaskCommand cmd;
    cmd.m_type = 1;
    cmd.m_id1 = pNode->m_pDef->m_id;
    cmd.m_id2 = pNode->m_kind;
    cmd.m_mode = 2;
    cmd.m_frames = 0;
    cmd.m_flag = 1;
    g_164a780_obj.AddCommand(&cmd);
}

// @func 0x00834130
Unk_TaskGraphObserver::Unk_TaskGraphObserver()
    : Unk_ScriptObserver("", 0, "", 0x832a49d8)
{
}

// @func 0x00834170 sym=_ZN21Unk_TaskGraphObserver5vf_10EjjjPvm21Unk_ScriptObserverArg
// INFERRED: a task-graph symbol was imported: create its graph (allocator context from arg) and
// add it to the table, then let every spawner of every level re-resolve its task node.
void Unk_TaskGraphObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, void* pSymbol, uint64_t e,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)key; (void)e;
    Unk_AllocContext ctx = { arg.m_value };
    PushAllocator(&ctx, "", 0, "");
    Unk_TaskGraph* pGraph = new Unk_TaskGraph(b, pSymbol, &g_164a780_obj);
    sub_0832880(pGraph);
    g_164a780_obj.m_graphs.Insert(b, pGraph, 0);
    PopAllocator();

    Unk_LevelMgr* pLevelMgr = g_1524a70.field_48;
    for (Level** ppLevel = pLevelMgr->m_ppLevels;
         ppLevel != pLevelMgr->m_ppLevels + pLevelMgr->m_numLevels; ++ppLevel) {
        Unk_EntitySpawnerGroup* pGroup = (*ppLevel)->m_pSpawners;
        if (pGroup) {
            for (EntitySpawner** pp = pGroup->m_ppSpawners; pp != pGroup->m_ppSpawners + pGroup->m_count; ++pp)
                sub_0797000(*pp);
        }
    }
}

// @func 0x008342a0
// INFERRED: same graph creation as vf_10 for an explicit manager (no spawner pass).
void sub_08342a0(void* pMgr, U32 a, U32 graphId, void* pSymbol, Unk_ScriptObserverArg arg)
{
    (void)a;
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_AllocContext ctx = { arg.m_value };
    PushAllocator(&ctx, "", 0, "");
    Unk_TaskGraph* pGraph = new Unk_TaskGraph(graphId, pSymbol, m);
    sub_0832880(pGraph);
    m->m_graphs.Insert(graphId, pGraph, 0);
    PopAllocator();
}

// @func 0x00834340 sym=_ZN21Unk_TaskGraphObserver5vf_20EjjjPv21Unk_ScriptObserverArg
// INFERRED: a task-graph symbol is unloaded: when the first list holds a node, run
// sub_0834390(mode 2) on the manager.
void Unk_TaskGraphObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, void* pSymbol,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)pSymbol; (void)arg;
    if (sub_0834370(&g_164a780_obj))
        sub_0834390(&g_164a780_obj, 2);
}

// @func 0x00834370
// INFERRED: task node of the first entry of the first list, or NULL.
Unk_TaskNode* sub_0834370(void* pMgr)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* l = m->m_list48.m_head.m_pNext;
    if (l == &m->m_list48.m_head)
        return NULL;
    return Unk_TaskList::NodeOf(l)->m_pInfo;
}

// @func 0x00834390
// INFERRED: under the lock, notify the listener (+0xa8 slot 1) and every graph (sub_0833070)
// with mode; bump the change id; mode 4 also calls settings sub_0bc8410(0, 150, 30 frames, 1, 1.0).
void sub_0834390(void* pMgr, U32 mode)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    m->m_pListener->vf_08(mode);
    for (Unk_TaskGraphTable::Iter it = m->m_graphs.Begin(); it.node != m->m_graphs.EndNode();
         Unk_TaskGraphTable::Advance(it))
        sub_0833070(it.node->value, mode);
    m->BumpChangeId();
    if (mode == 4) {
        I32 frames = 0x1e;
        sub_0bc8410(0, 0x96, &frames, 1, 1.0f);
    }
    m->m_lock.Unlock();
}

// @func 0x00834530
// INFERRED: Init: under allocator context 0x13, the graph table (8 nodes), both list pools
// (16 nodes each), the default of the setting g_164a910 (0), and the observer registration.
void sub_0834530(void* pMgr)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_AllocContext ctx = { 0x13 };
    PushAllocator(&ctx, "", 0, "");
    m->m_graphs.Init(8, "", 0, "");
    m->m_list48.Init(16);
    m->m_list78.Init(16);
    U8 def = 0;
    sub_0bcb980(&g_164a910, &def);
    m->field_b0 = NULL;
    m->field_b8 = NULL;
    m->m_changeId = 1;
    sub_0bba720(&g_164a8e0);
    PopAllocator();
}

// @func 0x008348b0
// INFERRED: empty (called by GameCloseInternal with the manager).
void sub_08348b0(void* pMgr)
{
    (void)pMgr;
}

// @func 0x008348c0
// Name: DB 'AddCommand' [string-evidence: assert function name, expression
// 'm_numQueuedTaskCommands < kMaxQueuedTaskCommands', line 0x74].  Queue a command unless an
// identical one is already queued.
void Unk_TaskGraphMgr::AddCommand(const Unk_TaskCommand* pCmd)
{
    for (U32 i = 0; i < m_numQueuedTaskCommands; ++i) {
        const Unk_TaskCommand& c = m_commands[i];
        if (c.m_type == pCmd->m_type && c.m_id1 == pCmd->m_id1 && c.m_id2 == pCmd->m_id2 &&
            c.m_mode == pCmd->m_mode && c.m_frames == pCmd->m_frames && c.m_flag == pCmd->m_flag)
            return;
    }
    RECON_ASSERT(m_numQueuedTaskCommands < kMaxQueuedTaskCommands,
                 "m_numQueuedTaskCommands < kMaxQueuedTaskCommands", TASK_GRAPH_MGR_FILE,
                 "AddCommand", 0x74);
    Unk_TaskCommand& d = m_commands[m_numQueuedTaskCommands];
    d.m_type = pCmd->m_type;
    d.m_id1 = pCmd->m_id1;
    d.m_id2 = pCmd->m_id2;
    d.m_mode = pCmd->m_mode;
    d.m_frames = pCmd->m_frames;
    d.m_flag = pCmd->m_flag;
    ++m_numQueuedTaskCommands;
}

// @func 0x008349d0
// INFERRED: queue a play command (type 1) for a node ($script::task-subnode-play).
void sub_08349d0(void* pMgr, Unk_TaskNode* pNode, const I32* pFrames, int mode, int flag)
{
    const I32 frames = *pFrames;   // read first [V 0x8349d8]
    Unk_TaskCommand cmd;
    cmd.m_type = 1;
    cmd.m_id1 = pNode->m_pDef->m_id;
    cmd.m_id2 = pNode->m_kind;
    cmd.m_mode = mode;
    cmd.m_frames = frames;
    cmd.m_flag = (U8)flag;
    ((Unk_TaskGraphMgr*)pMgr)->AddCommand(&cmd);
}

// @func 0x00834a10
// INFERRED: queue a type-2 command for a node.
void sub_0834a10(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskCommand cmd;
    cmd.m_type = 2;
    cmd.m_id1 = pNode->m_pDef->m_id;
    cmd.m_id2 = pNode->m_kind;
    cmd.m_mode = 0;
    cmd.m_frames = 0;
    cmd.m_flag = 0;
    ((Unk_TaskGraphMgr*)pMgr)->AddCommand(&cmd);
}

// @func 0x00834a60
// INFERRED: queue a type-3 (complete) command for a node.
void sub_0834a60(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskCommand cmd;
    cmd.m_type = 3;
    cmd.m_id1 = pNode->m_pDef->m_id;
    cmd.m_id2 = pNode->m_kind;
    cmd.m_mode = 0;
    cmd.m_frames = 0;
    cmd.m_flag = 0;
    ((Unk_TaskGraphMgr*)pMgr)->AddCommand(&cmd);
}

// @func 0x00834ab0
// INFERRED: per-frame update (tail-called by 0x648850): under the lock run the queued commands
// (1: sub_08368f0 play, 2: sub_0836c40 and clear g_164a9f8, 3: sub_08378e0(node, 1)), bump the
// change id if any ran; unless the setting g_164a910 is set, update every graph (sub_0833130)
// and, when one reports true, call the listener's slot 0.  Returns that result.
bool sub_0834ab0(void* pMgr)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    bool ran = false;
    for (U32 i = 0; i < m->m_numQueuedTaskCommands; ++i) {
        Unk_TaskCommand& c = m->m_commands[i];
        Unk_TaskNode* pNode = m->FindNode(c.m_id1, c.m_id2);
        if (!pNode)
            continue;
        switch (c.m_type) {
        case 1: {
            I32 frames = c.m_frames;
            sub_08368f0(pNode, 0, c.m_mode, &frames, c.m_flag);
            break;
        }
        case 2:
            sub_0836c40(pNode);
            g_164a9f8 = NULL;
            break;
        case 3:
            sub_08378e0(pNode, 1);
            break;
        default:
            continue;
        }
        ran = true;
    }
    m->m_numQueuedTaskCommands = 0;
    if (ran)
        m->BumpChangeId();

    bool result = false;
    if (!g_164a910) {
        bool any = false;
        for (Unk_TaskGraphTable::Iter it = m->m_graphs.Begin(); it.node != m->m_graphs.EndNode();
             Unk_TaskGraphTable::Advance(it))
            if (sub_0833130(it.node->value))
                any = true;
        if (any) {
            result = true;
            if (m->m_pListener)
                m->m_pListener->vf_00();
        }
    }
    m->m_lock.Unlock();
    return result;
}

// @func 0x00834db0
// INFERRED: first node with (id1, id2) in any graph.
Unk_TaskNode* sub_0834db0(void* pMgr, StringId32 a, StringId32 b)
{
    return ((Unk_TaskGraphMgr*)pMgr)->FindNode(a, b);
}

// @func 0x00834e80
// INFERRED: bump the change id (out-of-line copy; inlined everywhere in this TU).
void sub_0834e80(void* pMgr)
{
    ((Unk_TaskGraphMgr*)pMgr)->BumpChangeId();
}

// This TU's lookup key holds the same integer ID used by the table nodes.
struct Unk_GraphEntryId
{
    uint32_t id;
    Unk_GraphEntryId(uint32_t value) : id(value) {}
};

// Q14: Hash the lookup key itself and compare its ID in the bucket walk.
static inline Unk_TaskGraphTable::Iter FindGraphEntry(Unk_TaskGraphTable& table, Unk_GraphEntryId key)
{
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    auto bucket = &table.m_buckets[(int32_t)(hash % table.m_numBuckets)];
    for (auto node = *bucket; node; node = node->next) {
        if (node->key == key.id)
            return {bucket, node};
    }
    return table.End();
}

// @func 0x00834ea0
// INFERRED: graph by id, or NULL.  (Callers in TU 850 / task.cpp declare the result as a node.)
Unk_TaskGraph* sub_0834ea0(void* pMgr, U32 graphId)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskGraphTable::Iter it = FindGraphEntry(m->m_graphs, graphId);
    if (it.node == m->m_graphs.EndNode())
        return NULL;
    return it.node->value;
}

// @func 0x00834f10
// INFERRED: graph 0x6e51b48f (task.cpp: root).
Unk_TaskGraph* sub_0834f10(void* pMgr)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskGraphTable::Iter it = FindGraphEntry(m->m_graphs, 0x6e51b48f);
    if (it.node == m->m_graphs.EndNode())
        return NULL;
    return it.node->value;
}

// @func 0x00834f80
// INFERRED: node (id1, id2) of one graph.
Unk_TaskNode* sub_0834f80(void* pMgr, U32 graphId, StringId32 id1, StringId32 id2)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskGraphTable::Iter it = FindGraphEntry(m->m_graphs, graphId);
    if (it.node == m->m_graphs.EndNode())
        return NULL;
    Unk_TaskGraph* pGraph = it.node->value;
    if (!pGraph)
        return NULL;
    return sub_0832b60(pGraph, id1, id2);
}

// @func 0x00835010
// INFERRED: first node with id in any graph.
Unk_TaskNode* sub_0835010(void* pMgr, StringId32 id)
{
    return ((Unk_TaskGraphMgr*)pMgr)->FindNode(id);
}

// @func 0x008350c0
// INFERRED: under the lock add a node to both lists and bump the change id.
void sub_08350c0(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    m->m_list48.AddToList(pNode);
    m->m_list78.AddToList(pNode);
    m->BumpChangeId();
    m->m_lock.Unlock();
}

// @func 0x008352f0
// Name: DB 'AddToList' [string-evidence: assert function name, expression 'pInfo', line 0x1f3].
// Add a node at the front unless present; the list node comes from the free list.
void Unk_TaskList::AddToList(Unk_TaskNode* pNode)
{
    for (Unk_TaskLink* l = m_head.m_pNext; l != &m_head; l = l->m_pNext)
        if (NodeOf(l)->m_pInfo == pNode)
            return;
    Unk_TaskListNode* pInfo = NULL;
    if (m_free.m_pNext != &m_free) {
        Unk_TaskLink* l = m_free.m_pNext;
        l->Unlink();
        pInfo = NodeOf(l);
    }
    RECON_ASSERT(pInfo, "pInfo", TASK_GRAPH_MGR_FILE, "AddToList", 0x1f3);
    pInfo->m_pInfo = pNode;
    pInfo->InsertBefore(m_head.m_pNext);
}

// @func 0x008353a0
// INFERRED: under the lock add a node to the second list (no change-id bump).
void sub_08353a0(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    m->m_list78.AddToList(pNode);
    m->m_lock.Unlock();
}

// @func 0x00835510
// INFERRED: under the lock remove a node from both lists and bump the change id.
void sub_0835510(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    m->m_list48.sub_0835690(pNode);
    m->m_list78.sub_0835690(pNode);
    m->BumpChangeId();
    m->m_lock.Unlock();
}

// @func 0x00835690
// INFERRED: remove a node: its list node goes to the back of the free list.
void Unk_TaskList::sub_0835690(Unk_TaskNode* pNode)
{
    for (Unk_TaskLink* l = m_head.m_pNext; l != &m_head; l = l->m_pNext) {
        if (NodeOf(l)->m_pInfo == pNode) {
            l->Unlink();
            l->InsertBefore(&m_free);
            return;
        }
    }
}

// @func 0x008356f0
// INFERRED: want-load names of the task graph (load-registry.cpp 0x793270): under the lock, the
// level name of every node of the second list (and with b its second name), remembered in
// +0xb0 / +0xb8; when there is none and the byte +0x32 of g_1524a70's +0x10 object is clear, the
// remembered names; then the +0x18 name of every node whose +0x20 is non-zero.
void sub_08356f0(void* pMgr, Unk_NameSet* pOut, bool b)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    m->m_lock.Lock();
    Unk_TaskList& list = m->m_list78;
    bool found = false;
    for (Unk_TaskLink* l = list.m_head.m_pNext; l != &list.m_head; l = l->m_pNext) {
        const char* name = Unk_TaskList::NodeOf(l)->m_pInfo->m_pDef->field_10;
        if (name) {
            sub_07935f0(pOut, name, true);
            m->field_b0 = name;
            if (b) {
                const char* name2 = sub_0833d90(Unk_TaskList::NodeOf(l)->m_pInfo->m_pDef).m_string;
                if (name2) {
                    sub_07935f0(pOut, name2, true);
                    m->field_b8 = name2;
                }
            }
            found = true;
        }
    }
    // UNRESOLVED: g_1524a70 +0x10 is padding in unk/startup.h; byte +0x32 of the object it
    // points to is read here (task.cpp reads the same byte of g_15dee08).
    const U8* pObj10 = *(const U8* const*)((const U8*)&g_1524a70 + 0x10);
    if (!found && pObj10[0x32] == 0 && m->field_b0) {
        sub_07935f0(pOut, m->field_b0, true);
        if (b && m->field_b8)
            sub_07935f0(pOut, m->field_b8, true);
    }
    for (Unk_TaskLink* l = list.m_head.m_pNext; l != &list.m_head; l = l->m_pNext) {
        Unk_TaskNode* pNode = Unk_TaskList::NodeOf(l)->m_pInfo;
        if (pNode->field_20 != 0)
            sub_07935f0(pOut, pNode->field_18, true);
    }
    m->m_lock.Unlock();
}

// @func 0x00835930
// INFERRED: node after pNode in the first list, or NULL.
Unk_TaskNode* sub_0835930(void* pMgr, Unk_TaskNode* pNode)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* head = &m->m_list48.m_head;
    // The successor is loaded before the compare [V 0x835945].
    for (Unk_TaskLink* l = head->m_pNext; l != head;) {
        Unk_TaskLink* cur = l;
        l = l->m_pNext;
        if (Unk_TaskList::NodeOf(cur)->m_pInfo == pNode)
            return l == head ? NULL : Unk_TaskList::NodeOf(l)->m_pInfo;
    }
    return NULL;
}

// @func 0x00835960
// INFERRED: current node: the first node of the first list with flag 0x4 at +0x8a, else the
// sub_08364f0 result for the first node accepted by sub_0836630.  The parameter is used as a
// byte (movzx) and passed on: bool (nd-effect-control.cpp / task.cpp declare U32,
// nd-script-funcs.cpp int).
Unk_TaskNode* sub_0835960(void* pMgr, bool b)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* head = &m->m_list48.m_head;
    for (Unk_TaskLink* l = head->m_pNext; l != head; l = l->m_pNext) {
        Unk_TaskNode* pNode = Unk_TaskList::NodeOf(l)->m_pInfo;
        if (pNode->field_8a & 4)
            return pNode;
    }
    for (Unk_TaskLink* l = head->m_pNext; l != head; l = l->m_pNext) {
        if (sub_0836630(Unk_TaskList::NodeOf(l)->m_pInfo))
            return sub_08364f0(Unk_TaskList::NodeOf(l)->m_pInfo, b);
    }
    return NULL;
}

// @func 0x008359e0
// INFERRED: a node of the first list has definition id nodeId.
bool sub_08359e0(void* pMgr, StringId32 nodeId)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* head = &m->m_list48.m_head;
    // Q14: read the first link before checking the sentinel and advance at the end of the search loop.
    Unk_TaskLink* link = head->m_pNext;
    if (link == head)
        return false;
    do {
        Unk_TaskNode* pNode = Unk_TaskList::NodeOf(link)->m_pInfo;
        if (pNode->m_pDef->m_id == nodeId)
            return true;
        link = link->m_pNext;
    } while (link != head);
    return false;
}

// @func 0x00835a10
// INFERRED: a node of the first list has kind value and definition id nodeId.
bool sub_0835a10(void* pMgr, StringId32 nodeId, StringId32 value)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* head = &m->m_list48.m_head;
    for (Unk_TaskLink* l = head->m_pNext; l != head; l = l->m_pNext) {
        Unk_TaskNode* pNode = Unk_TaskList::NodeOf(l)->m_pInfo;
        if (pNode->m_kind == value && pNode->m_pDef->m_id == nodeId)
            return true;
    }
    return false;
}

// @func 0x00835a50
// INFERRED: a node of the first list has m_id (+0x2c) id.
bool sub_0835a50(void* pMgr, U32 id)
{
    Unk_TaskGraphMgr* m = (Unk_TaskGraphMgr*)pMgr;
    Unk_TaskLink* head = &m->m_list48.m_head;
    // Q14: read the first link before checking the sentinel and advance at the end of the search loop.
    Unk_TaskLink* link = head->m_pNext;
    if (link == head)
        return false;
    do {
        Unk_TaskNode* pNode = Unk_TaskList::NodeOf(link)->m_pInfo;
        if (pNode->m_id == id)
            return true;
        link = link->m_pNext;
    } while (link != head);
    return false;
}

// @func 0x00835a80
// INFERRED: set (b: value 1, priority 1, blend 1.0) or remove the owner's value of the
// setting g_164a910.  The manager argument is unused.
void sub_0835a80(void* pMgr, bool b, void* pOwner)
{
    (void)pMgr;
    if (b) {
        U8 value = 1;
        sub_0bc9f30(&g_164a910, &value, 1, pOwner, 1.0f);
    } else {
        sub_0bca9e0(&g_164a910, pOwner);
    }
}

// @func 0x00835ad0 sym=_ZN21Unk_TaskGraphObserverD0Ev
// Deleting destructor (vtable slot 1): tail call to operator delete.

// @func 0x00835ae0 sym=_ZN13Unk_HashTableIjP13Unk_TaskGraphE6InsertEjRKS1_i
// Out-of-line Insert of the graph table (unk/hashtable.h).
template Unk_HashTable<U32, Unk_TaskGraph*>::Iter
Unk_HashTable<U32, Unk_TaskGraph*>::Insert(U32 key, Unk_TaskGraph* const& value, int mode);

// @func 0x00835c60 sym=_GLOBAL__sub_I_task_graph_mgr.cpp
// Static initialiser: the manager (destructor registered), the observer, and the console
// command 'switch-to-task'.
static void RegisterCommands()
{
    sub_09ada40(g_164a911, "switch-to-task", (Unk_CmdHandler)cmd_switch_to_task, NULL, true);
}
static struct Unk_Init848 { Unk_Init848() { RegisterCommands(); } } s_init848;
