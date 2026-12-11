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
#include "unk/gamelib-player.h"   // MoveActionController, PlayerMoveSequencer, Unk_MoveAction (TU 828)

#define MOVEACTIONCONTROLLER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/player/moveactioncontroller.cpp"

// MoveActionController is declared in unk/gamelib-player.h (moved there by o55-gmac-1).

static const int kNoPendingAction = -2;

// @func 0x007f4ad0
MoveActionController::MoveActionController()
    : m_heap("Player Move Action Controller"), m_pOwner(NULL), m_pSequencer(NULL)
{
}

// @func 0x007f4b10
void MoveActionController::vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer)
{
    m_pOwner = pOwner;
    m_pendingId = kNoPendingAction;
    m_pSequencer = pSequencer;
}

// @func 0x007f4b30
void MoveActionController::vf_20()
{
}

// @func 0x007f4b40
void MoveActionController::CreateAction(int id)
{
    PlayerMoveSequencer* pSequencer = m_pSequencer;
    void* pAction = pSequencer->AllocAction();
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
    PlayerMoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        pSequencer->RemovePlayerMoveAction(pCur, channel);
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
    PlayerMoveSequencer* pSequencer = m_pSequencer;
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
    PlayerMoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    if (pCur != pEnd)
        pCur = pCur->m_pNext;
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        if (anyOwner || pCur->m_pOwner == this)
            pSequencer->RemovePlayerMoveAction(pCur, channel);
        pCur = pNext;
    }
}

// @func 0x007f4e80
// Releases every action of the channel (only this controller's unless anyOwner).
void MoveActionController::sub_07f4e80(int channel, bool anyOwner)
{
    PlayerMoveSequencer* pSequencer = m_pSequencer;
    Unk_MoveAction* pCur = pSequencer->sub_07f3b40(channel);
    Unk_MoveAction* pEnd = pSequencer->sub_07f3b90(channel);
    while (pCur != pEnd) {
        Unk_MoveAction* pNext = pCur->m_pNext;
        if (anyOwner || pCur->m_pOwner == this)
            pSequencer->RemovePlayerMoveAction(pCur, channel);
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
void MoveActionController::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)m_pOwner;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pOwner = (Character*)(p + delta);
    p = (char*)m_pSequencer;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pSequencer = (PlayerMoveSequencer*)(p + delta);
}

// Destructor: inline in unk/gamelib-player.h (empty body; the heap member is destroyed), emitted
// here with the vtable, whose key function is vf_10.
// @func 0x007f5000 sym=_ZN20MoveActionControllerD0Ev
// @func 0x007f4fe0 sym=_ZN20MoveActionControllerD2Ev
