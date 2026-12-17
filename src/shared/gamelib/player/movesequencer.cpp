// shared/src/gamelib/player/movesequencer.cpp (TU 828, 0x7f34f0..0x7f4ace, 24 functions).
// Path from the assert file strings of the TU.
//
// PlayerMoveSequencer [N 'PlayerMoveSequencer::AllocAction()']: a fixed number of channels,
// each a circular list of move actions (unk/gamelib-player.h).  Actions are allocated from
// m_actionHeap (AllocAction) by MoveActionController (moveactioncontroller.cpp, TU 829) and
// game code, appended to a channel, then started / updated / removed once per frame by
// sub_07f3f20.  A channel normally runs only its first action; channels flagged ProcessAll run
// every action.  A second FixedSizeHeap (0x80-byte blocks) holds blocks registered by id in a
// hash table (corelib/containers/hashtable.h, unk/hashtable.h).
//
// Names with image evidence: ClearAllActions, RemovePlayerMoveAction (assert __FUNCTION__),
// AllocAction (message text), s_inActionUpdate, s_currentChannelUpdating, m_pChannelFlags,
// GetFlagProcessAll, m_actionHeap (assert / message text).  Everything else is a placeholder.
//
// Out-of-line header code in this TU: Unk_HashTable<int32_t, void*>::Init (0x7f3680),
// ::Relocate (0x7f3a20), ::Insert (0x7f4950).
//
// Reconstructed by o55-gspl-2.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"          // sub_0c84610 (MsgSetThreadChannel), sub_0c84a70 (print)
#include "unk/corelib-memory.h"   // operator new[] (0xc81030)
#include "unk/process.h"          // sub_0a74940 (two-pointer relocate, TU 1210)
#include "unk/gamelib-player.h"

#define MOVESEQUENCER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/player/movesequencer.cpp"

typedef Unk_HashTable<int32_t, void*> Unk_MoveBlockTable;

// Action being updated, and its channel (assert names [N]).  Direct rip-relative accesses:
// internal globals at 0x1647388 (bss) and 0x15206ec (data, initialised to -1).
static Unk_MoveAction* s_inActionUpdate;
static int32_t         s_currentChannelUpdating = -1;

// In-range pointer relocation (char* compare idiom, src/AGENTS.md).
template <typename T>
static inline void Unk_MoveRelocate(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

static inline bool Unk_IsDone(const Unk_MoveAction* pAction)
{
    return pAction->m_state == kMoveActionFailed || pAction->m_state == kMoveActionComplete;
}

static inline void Unk_UpdateAction(Unk_MoveAction* pAction, int mode, void* pOwner)
{
    switch (mode) {
    case 0:
        pAction->vf_28(pOwner);
        break;
    case 1:
        pAction->vf_30(pOwner);
        break;
    case 2:
        pAction->vf_38(pOwner);
        break;
    default:
        pAction->vf_40(pOwner);
        break;
    }
}

// State names (switch lowered to the lookup table 0x14e3a60).
static inline const char* Unk_MoveActionStateName(int32_t state)
{
    switch (state) {
    case kMoveActionCreated:
        return "created";
    case kMoveActionStarted:
        return "started";
    case kMoveActionFailed:
        return "failed";
    case kMoveActionComplete:
        return "complete";
    default:
        return "unknown";
    }
}

// @func 0x007f34f0
// Initialiser (no vtable store; called from 0x4a2350 with 5 channels, 0x10 actions of 0x500
// bytes, 0x10 blocks).  FixedSizeHeap::Init is passed three more arguments ("", 0, ""), which
// the reconstructed declaration (fixedsizeheap.h) does not have and the callee does not read.
void PlayerMoveSequencer::sub_07f34f0(void* pOwner, int32_t numChannels, int32_t maxActions,
                                      int32_t actionSize, int32_t numBlocks)
{
    m_actionSize = actionSize;
    m_peakActions = 0;
    field_08 = 0;
    field_10 = 0;
    m_numChannels = numChannels;
    m_pChannels = new Unk_MoveActionLink[numChannels];
    m_pChannelFlags = new Unk_MoveChannelFlags[numChannels];
    // Both this loop and the element constructor loop are memset calls in the original; the
    // project build (-ffreestanding) keeps them as loops.
    for (int32_t i = 0; i < numChannels; ++i)
        m_pChannelFlags[i].m_flags = 0;
    m_blockHeap.Init(numBlocks, 0x80, 0x10);
    m_blockTable.Init(numBlocks, "", 0, "");
    // mov edx (zero-extended) of the int field: the original parameter is 32-bit.
    m_actionHeap.Init(maxActions, (uint32_t)m_actionSize, 0x10);
    m_pOwner = pOwner;
}

// @func 0x007f3680 sym=_ZN13Unk_HashTableIiPvE4InitEiPKcjS3_
template void Unk_MoveBlockTable::Init(int32_t numNodes, const char* file, uint32_t line, const char* func);

// Links of the actions (walked through the old pointers), then the head's own links.  The end
// test uses a cast of `this` (no NULL check) [V 0x7f385f].
inline void Unk_MoveActionLink::RelocateLinks(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_MoveAction* p = m_pNext;
    if (p != NULL) {
        while (p != static_cast<Unk_MoveAction*>(this)) {
            Unk_MoveAction* pNext = p->m_pNext;
            Unk_MoveRelocate(p->m_pNext, delta, lo, hi);
            Unk_MoveRelocate(p->m_pPrev, delta, lo, hi);
            p = pNext;
        }
        Unk_MoveRelocate(m_pNext, delta, lo, hi);
    }
    Unk_MoveRelocate(m_pPrev, delta, lo, hi);
}

// @func 0x007f37c0
// Relocate (vtable 0x14e3a40 slot 0): each action (virtual +0x50), the channel links (walked
// through the old pointers), the arrays, both heaps, the table and m_pOwner.
void PlayerMoveSequencer::sub_07f37c0(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    for (int64_t i = 0; i < m_numChannels; ++i) {
        Unk_MoveActionLink* pList = &m_pChannels[i];
        Unk_MoveAction* pEnd = Unk_MoveListEnd(pList);
        for (Unk_MoveAction* p = pList->m_pNext; p != pEnd; p = p->m_pNext)
            p->sub_07f4930(delta, lo, hi);
        pList->RelocateLinks(delta, lo, hi);
    }
    Unk_MoveRelocate(m_pChannels, delta, lo, hi);
    Unk_MoveRelocate(m_pChannelFlags, delta, lo, hi);
    sub_0a74940((Unk_PtrPair_1210*)&m_actionHeap, delta, lo, hi);

    Unk_MoveBlockTable::Node** pBucket = m_blockTable.m_buckets;
    while (pBucket != m_blockTable.m_pBucketsEnd && *pBucket == NULL)
        ++pBucket;
    Unk_MoveBlockTable::Iter it = { pBucket, *pBucket };
    for (; it.node != m_blockTable.EndNode(); Unk_MoveBlockTable::Advance(it))
        Unk_MoveRelocate(it.node->value, delta, lo, hi);
    m_blockTable.Relocate(delta, lo, hi);

    sub_0a74940((Unk_PtrPair_1210*)&m_blockHeap, delta, lo, hi);
    Unk_MoveRelocate(m_pOwner, delta, lo, hi);
}

// @func 0x007f3a20 sym=_ZN13Unk_HashTableIiPvE8RelocateElmm
template void Unk_MoveBlockTable::Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi);

// @func 0x007f3b40
Unk_MoveAction* PlayerMoveSequencer::sub_07f3b40(int channel)
{
    return m_pChannels[channel].m_pNext;
}

// @func 0x007f3b60
Unk_MoveAction* PlayerMoveSequencer::sub_07f3b60(int channel)
{
    Unk_MoveAction* p = m_pChannels[channel].m_pNext;
    return p != Unk_MoveListEnd(&m_pChannels[channel]) ? p : NULL;
}

// @func 0x007f3b90
Unk_MoveAction* PlayerMoveSequencer::sub_07f3b90(int channel)
{
    return Unk_MoveListEnd(&m_pChannels[channel]);
}

// @func 0x007f3bb0
int32_t PlayerMoveSequencer::sub_07f3bb0(int channel)
{
    int32_t n = 0;
    Unk_MoveAction* pEnd = sub_07f3b90(channel);   // Q14: end taken first (loop-invariant)
    for (Unk_MoveAction* p = sub_07f3b40(channel); p != pEnd; p = p->m_pNext)
        ++n;
    return n;
}

// @func 0x007f3bf0
Unk_MoveAction* PlayerMoveSequencer::sub_07f3bf0(int channel)
{
    Unk_MoveAction* p = m_pChannels[channel].m_pNext;
    Unk_MoveAction* pEnd = Unk_MoveListEnd(&m_pChannels[channel]);
    if (p == pEnd)
        return NULL;
    p = p->m_pNext;
    return p != pEnd ? p : NULL;
}

// @func 0x007f3c30
Unk_MoveAction* PlayerMoveSequencer::sub_07f3c30(int channel)
{
    Unk_MoveAction* p = m_pChannels[channel].m_pPrev;
    return p != Unk_MoveListEnd(&m_pChannels[channel]) ? p : NULL;
}

// @func 0x007f3c60
void PlayerMoveSequencer::ClearAllActions(int channelIndex)
{
    RECON_ASSERTF(s_inActionUpdate == NULL || s_currentChannelUpdating != channelIndex,
                  "s_inActionUpdate == NULL || s_currentChannelUpdating != channelIndex",
                  MOVESEQUENCER_FILE, "ClearAllActions", 0x77,
                  "Attempt to clear all player actions while an action is running");
    Unk_MoveAction* p = sub_07f3b40(channelIndex);
    while (p != sub_07f3b90(channelIndex)) {
        Unk_MoveAction* pNext = p->m_pNext;
        RemovePlayerMoveAction(p, channelIndex);
        p = pNext;
    }
}

// @func 0x007f3d50
// Stops a started action (state -> failed), unlinks it, destroys it and returns its block.
void PlayerMoveSequencer::RemovePlayerMoveAction(Unk_MoveAction* pAction, int channelIndex)
{
    RECON_ASSERTF(s_inActionUpdate != pAction || s_currentChannelUpdating != channelIndex,
                  "s_inActionUpdate != pAction || s_currentChannelUpdating != channelIndex",
                  MOVESEQUENCER_FILE, "RemovePlayerMoveAction", 0x93,
                  "Attempt to remove a player action while it is running");
    RECON_ASSERTF(s_currentChannelUpdating == -1 ||
                      m_pChannelFlags[s_currentChannelUpdating].GetFlagProcessAll() == false,
                  "s_currentChannelUpdating == -1 || m_pChannelFlags[s_currentChannelUpdating]."
                  "GetFlagProcessAll() == false",
                  MOVESEQUENCER_FILE, "RemovePlayerMoveAction", 0x94,
                  "Attempting to remove actions from an executing channel marked as ProcessAll");
    if (pAction->m_state != kMoveActionCreated) {
        if (pAction->m_state == kMoveActionStarted)
            pAction->m_state = kMoveActionFailed;
        pAction->vf_18(m_pOwner);
    }
    Unk_MoveAction* pNext = pAction->m_pNext;
    pNext->m_pPrev = pAction->m_pPrev;
    pAction->m_pPrev->m_pNext = pNext;
    pAction->m_pNext = NULL;
    pAction->m_pPrev = NULL;
    void* pBlock = m_actionHeap.GetHeapBlockPointer(pAction);
    pAction->~Unk_MoveAction();
    m_actionHeap.Free(pBlock);
}

// @func 0x007f3ec0
void PlayerMoveSequencer::sub_07f3ec0(Unk_MoveAction* pAction)
{
    sub_07f3ef0(0, pAction);
}

// @func 0x007f3ef0
// Links pAction after the last action of the channel.
void PlayerMoveSequencer::sub_07f3ef0(int channel, Unk_MoveAction* pAction)
{
    Unk_MoveAction* pLast = m_pChannels[channel].m_pPrev;
    pAction->m_pNext = pLast->m_pNext;
    pAction->m_pPrev = pLast;
    pAction->m_pNext->m_pPrev = pAction;
    pAction->m_pPrev->m_pNext = pAction;
}

// @func 0x007f3f20
// Per-frame update of every channel.  Created actions are started first (state -> started,
// vf_10).  A normal channel updates only its first action and removes it once it is done
// (failed or complete) when another action follows or the action has m_flags bit 1, then
// continues with the new first action.  A ProcessAll channel updates every action and removes
// those with m_flags bit 0 and the finished ones (with channel flag bit 1, only finished ones
// that have m_flags bit 1).  Failed actions are not updated.
void PlayerMoveSequencer::sub_07f3f20(int mode)
{
    void* pOwner = m_pOwner;
    for (int64_t i = 0; i < m_numChannels; ++i) {
        s_currentChannelUpdating = (int32_t)i;
        const uint16_t flags = m_pChannelFlags[i].m_flags;
        Unk_MoveAction* pAction = m_pChannels[i].m_pNext;
        Unk_MoveAction* pEnd = Unk_MoveListEnd(&m_pChannels[i]);
        if (!(flags & 1)) {
            while (pAction != pEnd) {
                Unk_MoveAction* pNext = pAction->m_pNext;
                s_inActionUpdate = pAction;
                if (pAction->m_state == kMoveActionCreated) {
                    pAction->m_state = kMoveActionStarted;
                    pAction->vf_10(pOwner);
                }
                if (pNext == pEnd || !Unk_IsDone(pAction)) {
                    if (pAction->m_state != kMoveActionFailed)
                        Unk_UpdateAction(pAction, mode, pOwner);
                    if (!Unk_IsDone(pAction))
                        break;
                    if (pAction->m_pNext == Unk_MoveListEnd(&m_pChannels[i]) && !(pAction->m_flags & 2))
                        break;
                }
                s_inActionUpdate = NULL;
                RemovePlayerMoveAction(pAction, (int)i);
                s_inActionUpdate = pAction;
                pAction = m_pChannels[i].m_pNext;
                pEnd = Unk_MoveListEnd(&m_pChannels[i]);
            }
        } else {
            for (; pAction != Unk_MoveListEnd(&m_pChannels[i]);) {
                Unk_MoveAction* pNext = pAction->m_pNext;
                s_inActionUpdate = pAction;
                if (pAction->m_state == kMoveActionCreated) {
                    pAction->m_state = kMoveActionStarted;
                    pAction->vf_10(pOwner);
                }
                if (!(pAction->m_flags & 1) &&
                    !(Unk_IsDone(pAction) && (!(flags & 2) || (pAction->m_flags & 2)))) {
                    if (pAction->m_state != kMoveActionFailed)
                        Unk_UpdateAction(pAction, mode, pOwner);
                    if (!(pAction->m_flags & 1) &&
                        !(Unk_IsDone(pAction) && (!(flags & 2) || (pAction->m_flags & 2)))) {
                        pAction = pNext;
                        continue;
                    }
                }
                s_inActionUpdate = NULL;
                s_currentChannelUpdating = -1;
                RemovePlayerMoveAction(pAction, (int)i);
                s_currentChannelUpdating = (int32_t)i;
                s_inActionUpdate = pAction;
                pAction = pNext;
            }
        }
    }
    s_inActionUpdate = NULL;
    s_currentChannelUpdating = -1;
}

// @func 0x007f4470
// Empty (called from 0x4a67d0).  UNRESOLVED: parameters (none are read).
void PlayerMoveSequencer::sub_07f4470()
{
}

// @func 0x007f4480
void PlayerMoveSequencer::sub_07f4480(int channel, uint16_t flags)
{
    m_pChannelFlags[channel].m_flags = flags;
}

// @func 0x007f4490
void* PlayerMoveSequencer::sub_07f4490(int32_t id)
{
    Unk_MoveBlockTable::Iter it = m_blockTable.Find(id);
    return it.node != m_blockTable.EndNode() ? it.node->value : NULL;
}

// @func 0x007f4500
// Frees the block registered for id (if any), then stores pBlock in its entry, or removes the
// entry when pBlock is NULL; a non-NULL pBlock is then (re)inserted.
void PlayerMoveSequencer::sub_07f4500(int32_t id, void* pBlock)
{
    Unk_MoveBlockTable::Iter it = m_blockTable.Find(id);
    if (it.node != m_blockTable.EndNode()) {
        if (it.node->value != NULL) {
            void* p = m_blockHeap.GetHeapBlockPointer(it.node->value);
            if (p != NULL)
                m_blockHeap.Free(p);
            it.node->value = NULL;
        }
        if (pBlock != NULL)
            it.node->value = pBlock;
        else
            m_blockTable.Erase(it);
    }
    if (pBlock != NULL)
        m_blockTable.Insert(id, pBlock, 0);
}

// @func 0x007f4640
void PlayerMoveSequencer::sub_07f4640(void* pBlock)
{
    if (pBlock != NULL) {
        void* p = m_blockHeap.GetHeapBlockPointer(pBlock);
        if (p != NULL)
            m_blockHeap.Free(p);
    }
}

// @func 0x007f4680
void PlayerMoveSequencer::sub_07f4680(int32_t id)
{
    Unk_MoveBlockTable::Iter it = m_blockTable.Find(id);
    if (it.node != m_blockTable.EndNode()) {
        if (it.node->value != NULL) {
            void* p = m_blockHeap.GetHeapBlockPointer(it.node->value);
            if (p != NULL)
                m_blockHeap.Free(p);
            it.node->value = NULL;
        }
        m_blockTable.Erase(it);
    }
}

// @func 0x007f4770
// On failure prints every channel's actions (name and state) and an out-of-memory message on
// message channel 6, and returns NULL.
void* PlayerMoveSequencer::AllocAction()
{
    void* p = m_actionHeap.sub_0c648e0();
    const int64_t used = m_actionHeap.field_38;
    m_peakActions = (m_peakActions > used) ? m_peakActions : used;
    if (p == NULL) {
        for (int64_t i = 0; i < m_numChannels; ++i) {
            if (m_pChannels[i].m_pNext == Unk_MoveListEnd(&m_pChannels[i]))
                continue;
            sub_0c84610(6);
            sub_0c84a70("Channel %d:\n", i);
            for (Unk_MoveAction* a = m_pChannels[i].m_pNext; a != Unk_MoveListEnd(&m_pChannels[i]);
                 a = a->m_pNext) {
                const char* name = a->vf_48();
                sub_0c84610(6);
                if (name != NULL)
                    sub_0c84a70(" Action (%s): ", name);
                else
                    sub_0c84a70(" Action: ");
                const char* state = Unk_MoveActionStateName(a->m_state);
                sub_0c84610(6);
                sub_0c84a70("%s\n", state);
            }
        }
        sub_0c84610(6);
        sub_0c84a70("PlayerMoveSequencer::AllocAction() - Out of memory in m_actionHeap.\n");
    }
    return p;
}

// @func 0x007f4930
// Base relocate of an action: only m_pOwner (called directly by the derived classes).
void Unk_MoveAction::sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_MoveRelocate(m_pOwner, delta, lo, hi);
}

// @func 0x007f4950 sym=_ZN13Unk_HashTableIiPvE6InsertEiRKS0_i
template Unk_MoveBlockTable::Iter Unk_MoveBlockTable::Insert(int32_t key, void* const& value, int mode);
