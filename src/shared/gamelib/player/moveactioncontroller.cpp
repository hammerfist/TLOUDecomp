// shared/src/gamelib/player/moveactioncontroller.cpp (TU 829, 0x7f4ad0..0x7f502d, 15 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// A controller that owns an AllocatorHeap ('Player Move Action Controller') and works on the
// per-channel action lists of a move sequencer (movesequencer.cpp, TU 828).  CreateAction
// takes a block from the sequencer, points the heap at it and pushes the heap as the current
// allocator; the action is then built by the caller and handed back (sub_07f4c10 /
// sub_07f4cd0), which tags it with this controller and pops the allocator again.
//
// Names with image evidence: CreateAction (assert function name, expression 'pAction != NULL').
// The class name follows the file name and heap name (INFERRED); everything else is a
// placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // PushAllocator, PopAllocator
#include "unk/assert.h"
#include "../../corelib/memory/allocator-heap.h"

#define MOVEACTIONCONTROLLER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/player/moveactioncontroller.cpp"

// An entry in one of the sequencer's circular, doubly linked action lists.
struct Unk_MoveAction
{
    void*           vptr;        // +0x00 INFERRED
    Unk_MoveAction* m_pNext;     // +0x08
    Unk_MoveAction* m_pPrev;     // +0x10
    uint32_t        field_18;
    int32_t         m_id;        // +0x1c set from the controller's pending id when negative
    uint64_t        field_20;
    void*           m_pOwner;    // +0x28 controller that created the action
};

// movesequencer.cpp (TU 828).  Only what this TU touches.
class Unk_MoveSequencer
{
public:
    Unk_MoveAction* sub_07f3b40(int channel);                          // first action of a channel
    Unk_MoveAction* sub_07f3b60(int channel);                          // UNRESOLVED (an action or NULL)
    Unk_MoveAction* sub_07f3b90(int channel);                          // list end (sentinel) of a channel
    void            sub_07f3d50(Unk_MoveAction* pAction, int channel); // remove / release an action
    void            sub_07f3ef0(int channel, Unk_MoveAction* pAction); // append an action to a channel
    void*           sub_07f4770();                                     // block for a new action, or NULL

    uint8_t pad_00[0x128];
    int32_t m_actionSize;        // +0x128 size of the block returned by sub_07f4770
};

class MoveActionController
{
public:
    MoveActionController();
    virtual ~MoveActionController();                                            // +0x00 / +0x08
    virtual void sub_07f4b10(void* a1, Unk_MoveSequencer* pSequencer);          // +0x10
    virtual void sub_07f4f90(intptr_t delta, uintptr_t lo, uintptr_t hi);       // +0x18 relocate
    virtual void sub_07f4b30();                                                 // +0x20
    virtual void vf_28();   // +0x28 0x439ac0, a bare `ret` outside this TU (UNRESOLVED owner)

    void            CreateAction(int id);
    void            sub_07f4be0();
    void            sub_07f4c10(int channel, Unk_MoveAction* pAction);
    void            sub_07f4cd0(int channel, Unk_MoveAction* pAction);
    Unk_MoveAction* sub_07f4d20(int channel, int id, bool anyOwner);
    void            sub_07f4dd0(int channel, bool anyOwner);
    void            sub_07f4e80(int channel, bool anyOwner);
    Unk_MoveAction* sub_07f4f20(int channel, bool anyOwner);
    int             sub_07f4f50(int channel, bool anyOwner);

    uint64_t           field_08;
    AllocatorHeap      m_heap;          // +0x010 (0xf8 bytes as reconstructed)
    uint64_t           pad_108;         // UNRESOLVED: tail of the heap or a field of this class
    int32_t            m_pendingId;     // +0x110 -2: no allocator pushed
    uint32_t           pad_114;
    void*              field_118;       // +0x118
    Unk_MoveSequencer* m_pSequencer;    // +0x120
};

static const int kNoPendingAction = -2;

// @func 0x007f4ad0
MoveActionController::MoveActionController()
    : m_heap("Player Move Action Controller"), field_118(NULL), m_pSequencer(NULL)
{
}

// @func 0x007f4b10
void MoveActionController::sub_07f4b10(void* a1, Unk_MoveSequencer* pSequencer)
{
    field_118 = a1;
    m_pendingId = kNoPendingAction;
    m_pSequencer = pSequencer;
}

// @func 0x007f4b30
void MoveActionController::sub_07f4b30()
{
}

// @func 0x007f4b40
void MoveActionController::CreateAction(int id)
{
    Unk_MoveSequencer* pSequencer = m_pSequencer;
    void* pAction = pSequencer->sub_07f4770();
    RECON_ASSERT(pAction != NULL, "pAction != NULL", MOVEACTIONCONTROLLER_FILE, "CreateAction", 0x23);
    m_pendingId = id;
    m_heap.sub_0c7ec20(pAction, pSequencer->m_actionSize);
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
}

// @func 0x007f4be0
void MoveActionController::sub_07f4be0()
{
    if (m_pendingId != kNoPendingAction) {
        PopAllocator();
        m_pendingId = kNoPendingAction;
    }
}

// @func 0x007f4c10
// Releases every action of the channel, then appends pAction (tagged with this controller).
void MoveActionController::sub_07f4c10(int channel, Unk_MoveAction* pAction)
{
    Unk_MoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        pSequencer->sub_07f3d50(pCur, channel);
        pCur = pNext;
    }
    sub_07f4cd0(channel, pAction);
}

// @func 0x007f4cd0
// Tags pAction with this controller and the pending id, appends it and pops the allocator.
void MoveActionController::sub_07f4cd0(int channel, Unk_MoveAction* pAction)
{
    if (m_pendingId != kNoPendingAction) {
        pAction->m_pOwner = this;
        if (pAction->m_id < 0)
            pAction->m_id = m_pendingId;
    }
    m_pSequencer->sub_07f3ef0(channel, pAction);
    sub_07f4be0();
}

// @func 0x007f4d20
// UNRESOLVED: the original loop is unswitched on anyOwner (two copies of the loop); stock
// clang 3.8.1 keeps one loop.  Same for sub_07f4dd0 and sub_07f4e80.
Unk_MoveAction* MoveActionController::sub_07f4d20(int channel, int id, bool anyOwner)
{
    Unk_MoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    for (; pCur != pEnd; pCur = pCur->m_pNext) {
        if ((anyOwner || pCur->m_pOwner == this) && pCur->m_id == id)
            return pCur;
    }
    return NULL;
}

// @func 0x007f4dd0
// Releases every action of the channel after the first (only this controller's unless
// anyOwner).
void MoveActionController::sub_07f4dd0(int channel, bool anyOwner)
{
    Unk_MoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    if (pCur != pEnd)
        pCur = pCur->m_pNext;
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        if (anyOwner || pCur->m_pOwner == this)
            pSequencer->sub_07f3d50(pCur, channel);
        pCur = pNext;
    }
}

// @func 0x007f4e80
// Releases every action of the channel (only this controller's unless anyOwner).
void MoveActionController::sub_07f4e80(int channel, bool anyOwner)
{
    Unk_MoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        if (anyOwner || pCur->m_pOwner == this)
            pSequencer->sub_07f3d50(pCur, channel);
        pCur = pNext;
    }
}

// @func 0x007f4f20
Unk_MoveAction* MoveActionController::sub_07f4f20(int channel, bool anyOwner)
{
    Unk_MoveAction* pAction = m_pSequencer->sub_07f3b60(channel);
    if (pAction && (anyOwner || pAction->m_pOwner == this))
        return pAction;
    return NULL;
}

// @func 0x007f4f50
int MoveActionController::sub_07f4f50(int channel, bool anyOwner)
{
    Unk_MoveAction* pAction = m_pSequencer->sub_07f3b60(channel);
    if (pAction && (anyOwner || pAction->m_pOwner == this))
        return pAction->m_id;
    return -1;
}

// @func 0x007f4f90
void MoveActionController::sub_07f4f90(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)field_118;
    if (p < (char*)hi && p >= (char*)lo && p)
        field_118 = p + delta;
    p = (char*)m_pSequencer;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pSequencer = (Unk_MoveSequencer*)(p + delta);
}

// @func 0x007f5000 sym=_ZN20MoveActionControllerD0Ev

// @func 0x007f4fe0 sym=_ZN20MoveActionControllerD2Ev
MoveActionController::~MoveActionController()
{
}
