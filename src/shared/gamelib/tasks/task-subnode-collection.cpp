// shared/src/gamelib/tasks/task-subnode-collection.cpp (TU 850, 0x837fb0..0x838138, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// GameTaskSubnodeCollection (name from the assert text): collects up to kMaxSubnodes (0x280)
// task-graph subnodes by walking the task graph (manager g_164a780, task-graph-mgr.cpp) with
// visitor callbacks.  The walk starts at one of four nodes chosen by whether the collection's
// id is the current one (g_1647ac4) and by the flag at +8.
//
// Names with image evidence: GameTaskSubnodeCollection, m_numTaskSubnodes, kMaxSubnodes and
// cbCollectTaskNode (assert text / function name).
//
// o55-gtask-2: the file-local task node type was replaced by unk/gamelib-tasks.h.  The visitor
// 0x838040 receives the task (Unk_TaskNodeDef, +0x08 m_id compared) from 0x832ba0 and
// cbCollectTaskNode the subnode (Unk_TaskNode, +0x2c m_id) from 0x833650; the walk of 0x837fb0
// starts at a task graph (Unk_TaskGraph from 0x834ea0, passed to 0x832c30).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/gamelib-tasks.h"   // Unk_TaskNode, Unk_TaskNodeDef, Unk_TaskGraph, the TU 846/847/848 walkers

#define TASK_SUBNODE_COLLECTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/tasks/task-subnode-collection.cpp"

extern U32 g_1647ac4;     // current id (INFERRED)

struct GameTaskSubnodeCollection
{
    enum { kMaxSubnodes = 0x280 };

    U32           m_numTaskSubnodes;           // +0x00
    U32           m_id;                        // +0x04
    bool          m_flag;                      // +0x08
    U8            pad_09[7];
    Unk_TaskNode* m_subnodes[kMaxSubnodes];    // +0x10
};

static bool sub_0838040(void* a, U32 b, void* pUser);
static bool cbCollectTaskNode(void* a, U32 b, void* pUser);

// @func 0x00837fb0
// INFERRED: initialise the collection for an id and collect its subnodes.
void sub_0837fb0(GameTaskSubnodeCollection* self, const U32* pId, bool flag)
{
    self->m_numTaskSubnodes = 0;
    self->m_id = *pId;
    self->m_flag = flag;
    Unk_TaskGraph* pGraph;
    U32 hash;
    if (*pId == g_1647ac4) {
        pGraph = sub_0834ea0(&g_164a780_obj, 0xd45f3154);
        hash = 0x9cab8bc3;
        if (self->m_flag)
            hash = 0x194ee0d9;
    } else {
        pGraph = sub_0834ea0(&g_164a780_obj, 0x6e51b48f);
        hash = 0x9cab8bc3;
        if (self->m_flag)
            hash = 0xa4576adb;
    }
    sub_0832c30(pGraph, hash, sub_0838040, self, false);
}

// @func 0x00838040 sym=_ZL11sub_0838040PvjS_
// INFERRED: visitor: descend into a node unless (flag set and) it is the stop node for the
// collection's id.
static bool sub_0838040(void* a, U32 b, void* pUser)
{
    GameTaskSubnodeCollection* pCollection = (GameTaskSubnodeCollection*)pUser;
    Unk_TaskNodeDef* pTask = sub_0832ba0(a, b);
    if (pTask) {
        if (pCollection->m_flag) {
            U32 stop = pCollection->m_id == g_1647ac4 ? 0xc2e35247 : 0x0bac7532;
            if (pTask->m_id == stop)
                return true;
        }
        sub_0833a30(pTask, 0x9cab8bc3, cbCollectTaskNode, pCollection, false);
    }
    return true;
}

// @func 0x008380a0
// INFERRED: find a collected subnode by id.
Unk_TaskNode* sub_08380a0(const GameTaskSubnodeCollection* self, U32 id)
{
    for (U32 i = 0; i < self->m_numTaskSubnodes; i++) {
        if (self->m_subnodes[i]->m_id == id)
            return self->m_subnodes[i];
    }
    return NULL;
}

// @func 0x008380d0 sym=_ZL17cbCollectTaskNodePvjS_
// Name: DB 'cbCollectTaskNode' [string-evidence: assert function name, expression
// 'pCollection->m_numTaskSubnodes < GameTaskSubnodeCollection::kMaxSubnodes'].
static bool cbCollectTaskNode(void* a, U32 b, void* pUser)
{
    GameTaskSubnodeCollection* pCollection = (GameTaskSubnodeCollection*)pUser;
    Unk_TaskNode* pNode = sub_0833650(a, b);
    if (pNode) {
        RECON_ASSERT(pCollection->m_numTaskSubnodes < GameTaskSubnodeCollection::kMaxSubnodes,
                     "pCollection->m_numTaskSubnodes < GameTaskSubnodeCollection::kMaxSubnodes",
                     TASK_SUBNODE_COLLECTION_FILE, "cbCollectTaskNode", 0x18);
        pCollection->m_subnodes[pCollection->m_numTaskSubnodes++] = pNode;
    }
    return true;
}
