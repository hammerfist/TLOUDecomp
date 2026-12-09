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
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t  U8;
typedef uint32_t U32;

#define TASK_SUBNODE_COLLECTION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/tasks/task-subnode-collection.cpp"

struct Unk_TaskNode
{
    U8  pad_00[8];
    U32 m_kind;        // +0x08 compared with 0xc2e35247 / 0x0bac7532
    U8  pad_0c[0x20];
    U32 m_id;          // +0x2c
};

typedef bool (*Unk_TaskVisitFn)(void* a, void* b, void* pUser);

extern U8  g_164a780[];   // task graph manager
extern U32 g_1647ac4;     // current id (INFERRED)
Unk_TaskNode* sub_0834ea0(void* pMgr, U32 nameHash);                        // node by name hash
void          sub_0832c30(Unk_TaskNode* pNode, U32 hash, Unk_TaskVisitFn fn, void* pUser, bool b);
void          sub_0833a30(Unk_TaskNode* pNode, U32 hash, Unk_TaskVisitFn fn, void* pUser, bool b);
Unk_TaskNode* sub_0832ba0(void* a, void* b);
Unk_TaskNode* sub_0833650(void* a, void* b);

struct GameTaskSubnodeCollection
{
    enum { kMaxSubnodes = 0x280 };

    U32           m_numTaskSubnodes;           // +0x00
    U32           m_id;                        // +0x04
    bool          m_flag;                      // +0x08
    U8            pad_09[7];
    Unk_TaskNode* m_subnodes[kMaxSubnodes];    // +0x10
};

static bool sub_0838040(void* a, void* b, void* pUser);
static bool cbCollectTaskNode(void* a, void* b, void* pUser);

// @func 0x00837fb0
// INFERRED: initialise the collection for an id and collect its subnodes.
void sub_0837fb0(GameTaskSubnodeCollection* self, const U32* pId, bool flag)
{
    self->m_numTaskSubnodes = 0;
    self->m_id = *pId;
    self->m_flag = flag;
    Unk_TaskNode* pNode;
    U32 hash;
    if (*pId == g_1647ac4) {
        pNode = sub_0834ea0(g_164a780, 0xd45f3154);
        hash = 0x9cab8bc3;
        if (self->m_flag)
            hash = 0x194ee0d9;
    } else {
        pNode = sub_0834ea0(g_164a780, 0x6e51b48f);
        hash = 0x9cab8bc3;
        if (self->m_flag)
            hash = 0xa4576adb;
    }
    sub_0832c30(pNode, hash, sub_0838040, self, false);
}

// @func 0x00838040 sym=_ZL11sub_0838040PvS_S_
// INFERRED: visitor: descend into a node unless (flag set and) it is the stop node for the
// collection's id.
static bool sub_0838040(void* a, void* b, void* pUser)
{
    GameTaskSubnodeCollection* pCollection = (GameTaskSubnodeCollection*)pUser;
    Unk_TaskNode* pNode = sub_0832ba0(a, b);
    if (pNode) {
        if (pCollection->m_flag) {
            U32 stop = pCollection->m_id == g_1647ac4 ? 0xc2e35247 : 0x0bac7532;
            if (pNode->m_kind == stop)
                return true;
        }
        sub_0833a30(pNode, 0x9cab8bc3, cbCollectTaskNode, pCollection, false);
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

// @func 0x008380d0 sym=_ZL17cbCollectTaskNodePvS_S_
// Name: DB 'cbCollectTaskNode' [string-evidence: assert function name, expression
// 'pCollection->m_numTaskSubnodes < GameTaskSubnodeCollection::kMaxSubnodes'].
static bool cbCollectTaskNode(void* a, void* b, void* pUser)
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
