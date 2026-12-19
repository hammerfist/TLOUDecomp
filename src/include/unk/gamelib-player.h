// unk/gamelib-player.h: gamelib/player (shared/src/gamelib/player/): movesequencer.cpp (TU 828)
// and moveactioncontroller.cpp (TU 829).
//
// NOT an original header.  Provisional declarations for the player move sequencer: per-channel
// circular lists of move actions allocated from a fixed-size heap, plus a small id -> block
// table.  Owner: o55-gspl-2.  Others may append; keep edits small.
// Evidence tags: [V] offset read/written as described (address given), [N] name from image
// text (assert / __FUNCTION__ / message strings), [I] inferred.
#ifndef UNK_GAMELIB_PLAYER_H
#define UNK_GAMELIB_PLAYER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/hashtable.h"                                   // Unk_HashTable
#include "../../shared/corelib/containers/fixedsizeheap.h"   // FixedSizeHeap (TU 1474)

class Unk_MoveAction;

// Constructor tag: the action links itself after its own fields are stored.  Name INFERRED.
enum Unk_LinkLast { kLinkLast };

// Link part of a move action (non-polymorphic base at +0x08 of the action).  A channel's list
// head is one of these (allocated with new[] and an array cookie, so the type has a non-trivial
// destructor [V 0x7f3574]); the end of the list is static_cast<Unk_MoveAction*>(&head), which is
// why every end computation carries a NULL check (lea -8 / cmove) [V 0x7f3b90].  The
// constructor links the object to itself with a cast of `this` (no NULL check) [V 0x7f3590].
struct Unk_MoveActionLink
{
    Unk_MoveAction* m_pNext;   // +0x00 [V]
    Unk_MoveAction* m_pPrev;   // +0x08 [V]

    inline Unk_MoveActionLink();
    explicit Unk_MoveActionLink(Unk_LinkLast) {}
    ~Unk_MoveActionLink() {}

    // Inlined into PlayerMoveSequencer::sub_07f37c0 (defined in movesequencer.cpp): relocate the
    // links of a list head and of its actions.  Name INFERRED.
    void RelocateLinks(intptr_t delta, uintptr_t lo, uintptr_t hi);
};

// Action states; names [N] from the state-name lookup table 0x14e3a60 used by AllocAction.
enum
{
    kMoveActionCreated  = 0,
    kMoveActionStarted  = 1,
    kMoveActionFailed   = 2,
    kMoveActionComplete = 3,
};

// A move action (0x30 bytes of base; derived classes live in t1ps4 game code).  Class name
// UNRESOLVED ('RemovePlayerMoveAction' / 'pAction' [N] suggest a PlayerMoveAction).
// Virtual slots [V] from the calls in movesequencer.cpp; roles [I].
class Unk_MoveAction : public Unk_MoveActionLink
{
public:
    // [I] No base cleanup. Derived destructors return immediately [V 0x49a690, 0x571d90, 0x5732a0].
    Unk_MoveAction() = default;
    // The common action stores +0x18..+0x28 first and the links after them [V 0x5952b0..0x5952d1].
    inline explicit Unk_MoveAction(Unk_LinkLast);
    virtual ~Unk_MoveAction() = default;                              // +0x00 / +0x08 [V 0x7f3ea1 slot 0]
    virtual void        vf_10(void* pOwner);                          // +0x10 start (state 0 -> 1) [V 0x7f3fe6]
    virtual void        vf_18(void* pOwner);                          // +0x18 stop (on removal of a started action) [V 0x7f3e60]
    virtual void        vf_20();                                      // +0x20 not called here (UNRESOLVED)
    virtual void        vf_28(void* pOwner);                          // +0x28 update, sequencer mode 0 [V]
    virtual void        vf_30(void* pOwner);                          // +0x30 update, mode 1 [V]
    virtual void        vf_38(void* pOwner);                          // +0x38 update, mode 2 [V]
    virtual void        vf_40(void* pOwner);                          // +0x40 update, other modes [V]
    virtual const char* vf_48();                                      // +0x48 name or NULL [V 0x7f4872]
    virtual void        sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x50 relocate [V 0x7f383f]

    // Link fields are inherited at +0x08 / +0x10.
    int32_t m_state;    // +0x18 [V] kMoveAction*
    int32_t m_id;       // +0x1c [V 0x7f4cd0] set from the controller's pending id when negative
    uint32_t m_flags;   // +0x20 [V 0x7f41fa] bit 0: remove now; bit 1: remove when done even if last [I]
    uint32_t pad_24;
    void*   m_pOwner;   // +0x28 [V] controller that created the action (relocated by sub_07f4930)
};

inline Unk_MoveAction::Unk_MoveAction(Unk_LinkLast)
    : Unk_MoveActionLink(kLinkLast), m_state(0), m_id(-1), m_flags(0), m_pOwner(NULL)
{
    m_pNext = this;
    m_pPrev = this;
}

inline Unk_MoveActionLink::Unk_MoveActionLink()
{
    m_pNext = static_cast<Unk_MoveAction*>(this);
    m_pPrev = static_cast<Unk_MoveAction*>(this);
}

// End (sentinel) of a channel list.
inline Unk_MoveAction* Unk_MoveListEnd(Unk_MoveActionLink* pHead)
{
    return static_cast<Unk_MoveAction*>(pHead);
}

// Per-channel flags (U16).  Bit 0 is GetFlagProcessAll [N 'm_pChannelFlags[...].GetFlagProcessAll()'];
// bit 1 keeps finished actions of a process-all channel unless the action has m_flags bit 1 [V 0x7f41bf].
struct Unk_MoveChannelFlags
{
    uint16_t m_flags;   // +0x00 [V 0x7f4480]

    Unk_MoveChannelFlags() : m_flags(0) {}   // [V 0x7f35cb] element loop (lowered to memset)
    bool GetFlagProcessAll() const { return (m_flags & 1) != 0; }
};

// PlayerMoveSequencer [N 'PlayerMoveSequencer::AllocAction()'].  Size >= 0x12c.  The vtable
// 0x14e3a40 has one slot (relocate, 0x7f37c0); no constructor is in TU 828 (sub_07f34f0 is the
// initialiser, called from 0x4a2350).
class PlayerMoveSequencer
{
public:
    virtual void sub_07f37c0(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x00 relocate

    void            sub_07f34f0(void* pOwner, int32_t numChannels, int32_t maxActions,
                                int32_t actionSize, int32_t numBlocks);        // initialise [I]
    Unk_MoveAction* sub_07f3b40(int channel);                          // first action (or the end)
    Unk_MoveAction* sub_07f3b60(int channel);                          // first action or NULL
    Unk_MoveAction* sub_07f3b90(int channel);                          // list end (sentinel)
    int32_t         sub_07f3bb0(int channel);                          // action count
    Unk_MoveAction* sub_07f3bf0(int channel);                          // second action or NULL
    Unk_MoveAction* sub_07f3c30(int channel);                          // last action or NULL
    void            ClearAllActions(int channelIndex);                 // 0x7f3c60 [N]
    void            RemovePlayerMoveAction(Unk_MoveAction* pAction, int channelIndex);   // 0x7f3d50 [N]
    void            sub_07f3ec0(Unk_MoveAction* pAction);              // append to channel 0
    void            sub_07f3ef0(int channel, Unk_MoveAction* pAction); // append to a channel
    void            sub_07f3f20(int mode);                             // update all channels
    void            sub_07f4470();                                     // empty
    void            sub_07f4480(int channel, uint16_t flags);          // set channel flags
    void*           sub_07f4490(int32_t id);                           // block of an id, or NULL
    void            sub_07f4500(int32_t id, void* pBlock);             // replace (or, NULL, drop) the block of an id
    void            sub_07f4640(void* pBlock);                         // free a block of m_blockHeap
    void            sub_07f4680(int32_t id);                           // drop the block of an id
    void*           AllocAction();                                     // 0x7f4770 [N]

    int32_t                    field_08;          // +0x008 [V 0x7f3546] 0
    uint32_t                   pad_0c;
    uint64_t                   field_10;          // +0x010 [V 0x7f354d] 0
    void*                      m_pOwner;          // +0x018 [V] passed to the action virtuals [I name]
    Unk_HashTable<int32_t, void*> m_blockTable;   // +0x020 [V] id -> block of m_blockHeap [I name]
    FixedSizeHeap              m_blockHeap;       // +0x068 [V] 0x80-byte blocks [I name]
    int32_t                    m_numChannels;     // +0x0b8 [V]
    uint32_t                   pad_bc;
    Unk_MoveChannelFlags*      m_pChannelFlags;   // +0x0c0 [N]
    Unk_MoveActionLink*        m_pChannels;       // +0x0c8 [V] list heads, one per channel
    FixedSizeHeap              m_actionHeap;      // +0x0d0 [N 'm_actionHeap']
    int64_t                    m_peakActions;     // +0x120 [V 0x7f47a1] high-water mark of m_actionHeap [I]
    int32_t                    m_actionSize;      // +0x128 [V] element size of m_actionHeap
};

// Appended by o55-gply-1 (bow-aim-control.cpp): nd-player-joypad.cpp (TU 800) functions on the
// player's joypad object (player +0x1cb0); the class is file-local to that file.
class Unk_PlayerJoypad;
bool sub_07be4e0(Unk_PlayerJoypad* self, uint32_t cmdId, bool ignoreDisable);   // 0x7be4e0
void sub_07be5c0(Unk_PlayerJoypad* self, uint32_t cmdId);                       // 0x7be5c0

// Appended by o55-gply-4: nd-player-collision.cpp (TU 830) object embedded at player +0x1e30;
// 0x7f9950 returns its byte +0x43c.  [V]
struct Unk_NdPlayerCollision;
bool sub_07f9950(const Unk_NdPlayerCollision* self);   // 0x7f9950

// Appended by o55-gply-5 (player-flame.cpp): t1ps4 player/commonactions.cpp (TU 480, not
// reconstructed), declared here because it derives from Unk_MoveAction.  A move action of 0x48 bytes (vtable
// 0x14b9260, 11 slots, built inline by its users) with three component pointers; the field
// names are [N] from ValidatePointers' asserts 'ValidCommonActionComponent(this, m_pMove)',
// '... m_pFinishCondition)', '... m_pUpdate)'.  Class name UNRESOLVED.
class Unk_14b9260 : public Unk_MoveAction
{
public:
    // [V 0x57c240..0x57c2a3]: the base fields are stored by the inlined constructors.
    Unk_14b9260(void* pMove) : Unk_MoveAction(kLinkLast), m_pMove(pMove), m_pFinishCondition(NULL), m_pUpdate(NULL) {}
    virtual ~Unk_14b9260();       // 0x49a690 / 0x49a6a0
    void ValidatePointers();      // 0x49a280 [N]

    void* m_pMove;                // +0x30 [N]
    void* m_pFinishCondition;     // +0x38 [N]
    void* m_pUpdate;              // +0x40 [N]
};
// A move component of 8 bytes (vtable 0x14b93d0, 5 slots: 0x49a6d0, 0x4582a0, 0x4582b0,
// 0x499b30, 0x4582d0; roles UNRESOLVED), used as m_pMove by player-flame.cpp.
class Unk_14b93d0
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
};

// nd-player-joypad.cpp (TU 800): stick value i of the player's joypad (same prototype as the
// definition).  Appended by o55-gply-5 (player-flame.cpp).
float sub_07be490(Unk_PlayerJoypad* self, uint32_t i);   // 0x7be490

// Appended by o55-gply-6 (player-climb-jumps.cpp).  nd-player-joypad.cpp (TU 800): stick i as a
// vector (same prototype as the definition).
#include "unk/simd-vec.h"
Unk_Vec4 sub_07be3d0(Unk_PlayerJoypad* self, uint32_t i);   // 0x7be3d0

// commonactions.cpp (TU 480, not reconstructed); appended by o55-gply-6.  Move component of
// 0x10 bytes (vtable 0x14b9008, 6 slots: 0x458290, 0x4582a0, 0x4582b0, 0x498870, 0x4582d0,
// 0x47acd0; roles UNRESOLVED), built inline with +0x08 = false [V 0x5801f5..0x58024f].
class Unk_14b9008
{
public:
    Unk_14b9008() : m_08(false) {}
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
    virtual void vf_28();

    bool m_08;   // +0x08 [V]
};
// Update component of 0xa0 bytes (vtable 0x14b8d98), constructor 0x497bf0: +0x08 the state id,
// +0x0c 0x7339d08c, +0x10/+0x14/+0x18 the floats, +0x1c/+0x1d the bools, +0x30 a BoundFrame
// copied from pFrame when it is not NULL (+0x90 = pFrame != NULL).  [V 0x497bf0]  Roles [I].
class BoundFrame;
class Unk_14b8d98
{
public:
    // The floats come before the flags: every direct caller sets xmm2 before ecx / r8d
    // [V 0x59527d..0x595283, 0x59a5e0, 0x4416c0].
    Unk_14b8d98(uint32_t stateId, const BoundFrame* pFrame, float f0, float f1, float f2, bool b0, bool b1);   // 0x497bf0

    alignas(16) uint8_t m_data[0xa0];   // [V operator new(0xa0) 0x5801bc]
};

// nd-player-collision.cpp (gamelib TU, not reconstructed), appended by o55-gmel-1 for
// melee-probes.cpp: vector (sret) of the player collision object at player +0x1e30. [V abi 0x7f9960] Role [I]: up axis.
Unk_Vec4 sub_07f9960(const void* pCollision);

// ---- render-43 (gamelib/render/gui/nd-message-manager.cpp, TU 856) ----
// nd-player-joypad.cpp (TU 800): bind to engine joypad padIndex (same prototype as the definition).
void sub_07be240(float deadZone, float maxValue, Unk_PlayerJoypad* self, I32 padIndex, U32 screenIndex);   // 0x7be240
// nd-player-collision.cpp (TU 830, not reconstructed); appended by o55-gply-8 for
// ground-move-update-for-strafe-move.cpp.  [V abi]  Roles [I] (names of 0x7f52a0 / 0x7f5430 are DB names).
void SetVelocityFromDelta(Unk_NdPlayerCollision* self, const Unk_Vec4& delta);   // 0x7f52a0
void SetVelocity(Unk_NdPlayerCollision* self, const Unk_Vec4& vel);              // 0x7f5430
void sub_07f8210(Unk_NdPlayerCollision* self);                                  // 0x7f8210 move (ground)
void sub_07f8990(Unk_NdPlayerCollision* self);                                  // 0x7f8990 move (air)
void sub_07f7130(Unk_NdPlayerCollision* self);                                  // 0x7f7130 move (blend in)
void sub_07f75e0(Unk_NdPlayerCollision* self, const Unk_Vec4& delta, const Unk_Vec4& rot);   // 0x7f75e0

// ---------------------------------------------------------------------------
// moveactioncontroller.cpp (TU 829); appended by o55-gmac-1, moved here from the .cpp so that the
// player controllers deriving from it (player-flame, player-pickup, player-prone, player-hands,
// player-face, player-move-scripted) share one declaration.  Class name INFERRED from the file
// name and the heap name 'Player Move Action Controller'.
//   vtable 0x14e3a80, 6 slots [V]: D1 0x7f4fe0, D0 0x7f5000, +0x10 0x7f4b10, +0x18 0x7f4f90,
//   +0x20 0x7f4b30, +0x28 0x439ac0 (a bare `ret` outside this TU, owner UNRESOLVED).
//   Constructor 0x7f4ad0 (out of line): vtable, heap at +0x10, 16-byte clear of +0x118/+0x120.
//   Destructor inline: the vtable's key function is vf_10, so TU 829 emits it once (0x7f4fe0)
//   and the derived destructors inline it (store this vtable, destroy the heap) [V 0x542550,
//   0x4488d0, 0x57bee3].
//   Data: 0x128 bytes [V derived members start at +0x128: 0x4c7b70, 0x521580].
// ---------------------------------------------------------------------------
#include "../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

class Character;

class MoveActionController
{
public:
    MoveActionController();                                                // 0x7f4ad0
    virtual ~MoveActionController() {}                                     // +0x00 / +0x08 0x7f4fe0 / 0x7f5000
    virtual void vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer); // +0x10 0x7f4b10 initialise
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // +0x18 0x7f4f90 relocate
    virtual void vf_20();                                                  // +0x20 0x7f4b30 (empty)
    virtual void vf_28();                                                  // +0x28 0x439ac0 (empty, other TU)

    void            CreateAction(int id);                                  // 0x7f4b40 [N]
    void            sub_07f4be0();                                         // pop the pending allocator
    void            sub_07f4c10(int channel, Unk_MoveAction* pAction);     // replace the channel's actions
    void            sub_07f4cd0(int channel, Unk_MoveAction* pAction);     // append
    Unk_MoveAction* sub_07f4d20(int channel, int id, bool anyOwner);       // find by id
    void            sub_07f4dd0(int channel, bool anyOwner);               // remove all but the first
    void            sub_07f4e80(int channel, bool anyOwner);               // remove all
    Unk_MoveAction* sub_07f4f20(int channel, bool anyOwner);               // first action
    int             sub_07f4f50(int channel, bool anyOwner);               // id of the first action, or -1

    uint64_t             field_08;      // +0x008 UNRESOLVED: not touched by TU 829
    AllocatorHeap        m_heap;        // +0x010 [V 0x7f4ad0] (0x100 bytes)
    int32_t              m_pendingId;   // +0x110 [V 0x7f4b40] -2: no allocator pushed [I name]
    uint32_t             pad_114;
    Character*           m_pOwner;      // +0x118 [V 0x7f4b10] the player (type [I] from the users)
    PlayerMoveSequencer* m_pSequencer;  // +0x120 [V 0x7f4b10]
};
static_assert(offsetof(MoveActionController, m_pOwner) == 0x118, "MoveActionController layout");
static_assert(sizeof(MoveActionController) == 0x128, "MoveActionController size");

// nd-player-joypad.cpp (TU 800) 0x7be600.  Its callers in player-move-mode.cpp pass a command id
// in esi; the body (a tail jump to sub_07be2c0, which reads only rdi) never reads it.
// [V 0x7be600, 0x473339, 0x473353, 0x4740d5]
void sub_07be600(Unk_PlayerJoypad* self, U32 cmdId);   // 0x7be600

// ---------------------------------------------------------------------------
// Appended by o55-gply-14 (t1ps4 player/player-collision.cpp, TU 473): the interface of the
// player collision base of nd-player-collision.cpp (TU 830, not reconstructed), as far as TU 473
// uses it.  Class name INFERRED from the file name (no type record); the object is embedded in
// the player at +0x1e30 as the TU 473 subclass (unk/game-player.h, Unk_14b8110).
//   vtable 0x14e3ac0, 32 slots [V relptrs]; slots +0x58, +0x60, +0x68 and +0xe8 are
//   __cxa_pure_virtual.  Slots +0x28, +0x50, +0x90, +0xa8 and +0xd0 point into TU 473 (inline
//   virtuals of the base emitted there; both vtables use them).
//   Constructor inline (inlined into 0x4864d0): handles cleared, three sphere-cast jobs built
//   (sub_0936f00 at +0x1c0, +0x290, +0x360), +0x440 cleared with xchg.
//   Data 0x448 bytes, sizeof 0x450 (the subclass's first member is at +0x450) [V 0x4865d7].
//   Slot signatures: abi lower bounds and the callers in TU 473 [V]; roles [I].
// ---------------------------------------------------------------------------
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"      // RigidBodyHandle, Locator

class Process;
class NdLocatableObject;
struct Unk_ProbeFilter28;   // unk/ndphys.h

// Appended by o55-gply-15: record of the Unk_NdPlayerCollision +0x430 array (0x90 bytes, 16
// entries; filled by 0x7fdba0 / 0x7fdc40).  Field roles UNRESOLVED.  [V]
struct Unk_NdPlayerCollisionRec
{
    Unk_Vec4 m_00;   // +0x00
    Unk_Vec4 m_10;   // +0x10
    Unk_Vec4 m_20;   // +0x20
    float    m_30;   // +0x30
    float    m_34;   // +0x34
    uint8_t  pad_38[8];
    Unk_Vec4 m_40;   // +0x40
    Unk_Vec4 m_50;   // +0x50
    Unk_Vec4 m_60;   // +0x60
    Unk_Vec4 m_70;   // +0x70
    int32_t  m_80;   // +0x80
    uint8_t  pad_84[0xc];
};
static_assert(sizeof(Unk_NdPlayerCollisionRec) == 0x90, "Unk_NdPlayerCollisionRec size");

// Byte read only by 0x7fd740 / 0x7fd770 (TU 830); writer and owner UNRESOLVED.  [V lea_bss]
extern bool g_1647394;
// Byte read only by 0x7fda00 (TU 830): print the centre of mass.  Owner UNRESOLVED.  [V lea_bss]
extern bool g_1647392;
struct Unk_CastJob;   // unk/ndphys.h

struct Unk_NdPlayerCollision
{
    Unk_NdPlayerCollision();                                           // inline (in 0x4864d0)
    virtual ~Unk_NdPlayerCollision();                                  // +0x00 / +0x08 0x7f51d0 / 0x7f5230
    virtual void  vf_10(Process* pOwner, float f, bool b);             // +0x10 0x7f5030 init: owner handle +0x100, +0x160 = b
    virtual bool  vf_18();                                             // +0x18 0x7fddb0 UNRESOLVED return type (32-bit write)
    virtual void  vf_20(NdLocatableObject* pObj);                      // +0x20 0x7fb500 passes the binding of +0x180 to pObj's slot +0x1b0
    virtual bool  vf_28() const;                                       // +0x28 0x486690 (TU 473) returns +0x169
    virtual void  vf_30(Unk_ProbeFilter28* pFilter, const Unk_Vec4& pos); // +0x30 0x7fccc0 probe filter: layers 0x10001a, ignore vf_e0(pos)
    virtual void  vf_38();                                             // +0x38 0x7fb550 UNRESOLVED signature
    virtual void  vf_40();                                             // +0x40 0x7fb580 (only `this` read)
    virtual void  vf_48();                                             // +0x48 0x7fb910 UNRESOLVED signature
    virtual bool  vf_50() const;                                       // +0x50 0x4866a0 (TU 473) returns true
    virtual void  vf_58() = 0;                                         // +0x58 pure
    virtual void  vf_60() = 0;                                         // +0x60 pure
    virtual void  vf_68() = 0;                                         // +0x68 pure
    virtual float vf_70() const;                                       // +0x70 0x7fddc0 constant
    virtual float vf_78(int a) const;                                  // +0x78 0x7fddd0 constant; a never read (TU 473 passes 0) [type I]
    virtual float vf_80() const;                                       // +0x80 0x7fdde0 0.0
    virtual float vf_88() const;                                       // +0x88 0x7fddf0 0.0
    virtual void  vf_90();                                             // +0x90 0x4866b0 (TU 473) empty; arguments UNRESOLVED
    virtual void  vf_98();                                             // +0x98 0x7fd780 per-frame update [I]
    virtual void  vf_a0();                                             // +0xa0 0x7fda00
    virtual Unk_Vec4 vf_a8() const;                                    // +0xa8 0x4866c0 (TU 473) (0, 1, 0, 0)
    virtual void  vf_b0(float* pA, float* pB) const;                   // +0xb0 0x7fdb70 *pA = 0.3, *pB = 0.7
    virtual float vf_b8() const;                                       // +0xb8 0x7fdb80 constant
    virtual float vf_c0() const;                                       // +0xc0 0x7fdb90 0.0
    virtual float vf_c8() const;                                       // +0xc8 0x7f9ef0 constant
    virtual float vf_d0() const;                                       // +0xd0 0x4866d0 (TU 473) 1.0
    virtual bool  vf_d8(Unk_ProcessHandle hTarget);                    // +0xd8 0x7fd560 sends event 0x4dca7d1c to hTarget; true
    virtual Unk_ProcessHandle vf_e0(const Unk_Vec4& pos) const;        // +0xe0 0x7fd490 returns +0x120 (pos not read)
    virtual void  vf_e8() = 0;                                         // +0xe8 pure (TU 473: 0x483b10); signature UNRESOLVED
    virtual void  vf_f0(Unk_ProbeFilter28* pFilter);                   // +0xf0 0x7fd4a0
    virtual void  vf_f8();                                             // +0xf8 0x7faa10 UNRESOLVED signature

    Locator sub_07faff0() const;   // 0x7faff0 (sret 0x20 bytes) locator from the owner's bound frame [I]

    // Appended by o55-gply-15 (nd-player-collision.cpp, TU 830): non-virtual members defined there.
    // [V abi]; roles [I] unless a name string is quoted.
    void     sub_07f5580(const Unk_Vec4& pos, const Unk_Vec4& rot);    // 0x7f5580 (not reconstructed)
    void     sub_07f5a10(RigidBodyHandle h);                           // 0x7f5a10 m_180 = h
    void     sub_07f5a20(const Unk_Vec4& pos, const Unk_Vec4& dir);    // 0x7f5a20 sub_07f5580 with a yaw rotation
    Unk_Vec4 sub_07f5a90() const;                                      // 0x7f5a90 owner's world rotation
    void     sub_07f57c0(const Unk_Vec4& pos);                         // 0x7f57c0 owner position from pos
    void     sub_07f5900(const Unk_Vec4& rot);                         // 0x7f5900 owner rotation (normalised)
    Unk_Vec4 sub_07f5b40() const;                                      // 0x7f5b40 owner position + offsets
    void     sub_07f5e70(const Unk_Vec4& delta, const Unk_Vec4& rot);  // 0x7f5e70
    Unk_Vec4 sub_07f8d60(const Unk_Vec4& delta);                       // 0x7f8d60 (not reconstructed)
    Locator  sub_07fb320(bool b) const;                                // 0x7fb320
    static Unk_Vec4 sub_07fcd00(Unk_CastJob* job, int32_t i, int32_t j);   // 0x7fcd00 hit triangle normal
    void     sub_07f8200();                                            // 0x7f8200 empty
    void     sub_07f8270(const Unk_Vec4& delta, const Unk_Vec4& rot);  // 0x7f8270 (not reconstructed)
    void     sub_07f85d0();                                            // 0x7f85d0 move at m_60
    void     sub_07f8630(const Unk_Vec4& delta, const Unk_Vec4& rot);  // 0x7f8630 (not reconstructed)
    void     sub_07f89f0(const Unk_Vec4& delta, const Unk_Vec4& rot);  // 0x7f89f0 (not reconstructed)
    Unk_Vec4 GetGroundPos(const Unk_Vec4& fallback) const;             // 0x7f98c0 [N]
    Unk_Vec4 GetGroundNormalRaw() const;                               // 0x7f99f0 [N]
    float    sub_07fb2e0() const;                                      // 0x7fb2e0 max(0, m_154 - dt / m_158)
    float    sub_07fb470();                                            // 0x7fb470 m_178 while fresh (60 ticks)
    Process* sub_07fbf60() const;                                      // 0x7fbf60 process of the owner's bound body
    void     sub_07fce20(uint64_t v);                                  // 0x7fce20 m_170 = v
    bool     sub_07fd740() const;                                      // 0x7fd740 m_168 && !g_1647394
    void     sub_07fd760();                                            // 0x7fd760 m_168 = false
    bool     sub_07fd770() const;                                      // 0x7fd770 g_1647394
    void     sub_07fdba0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c, const Unk_Vec4& d,
                         int i, float f0, float f1, const Unk_Vec4& e, const Unk_Vec4& f);   // 0x7fdba0
    void     sub_07fdc40(const Unk_Vec4& v0, const Unk_Vec4& v1, const Unk_Vec4& v2, float f0, float f1,
                         const Unk_Vec4& v3, const Unk_Vec4& v4, int i, const Unk_Vec4& v5,
                         const Unk_Vec4& v6);                          // 0x7fdc40
    void     sub_07fdd90();                                            // 0x7fdd90 empty
    void     sub_07fdda0();                                            // 0x7fdda0 empty

    uint8_t                pad_08[8];
    Locator           m_10;        // +0x10 [V 0x7f517b] owner's world locator, set by vf_10
    Unk_Vec4          m_groundPos;      // +0x30 [N 'IsFinite(m_groundPos)' 0x7f9904]
    Unk_Vec4          m_groundNormal;   // +0x40 [N 'IsFinite(m_groundNormal)' 0x7f9a2c]
    uint8_t                pad_50[0x10];
    Unk_Vec4          m_velocity;  // +0x60 [N 'IsFinite(m_velocity)' 0x7f54e3]
    Unk_Vec4          m_70;        // +0x70 [V 0x7f50c7] 0
    Unk_Vec4          m_80;        // +0x80 [V 0x7f50d4] (0, 0, 0, 1)
    Unk_Vec4          m_90;        // +0x90 [V 0x7f50cc, 0x7f5627] 0
    Unk_Vec4          m_a0;        // +0xa0 [V 0x7f50cc, 0x7f5640] 0
    Unk_Vec4          m_b0;        // +0xb0 [V 0x4839d9, 0x485db0]
    Unk_Vec4          m_c0;        // +0xc0 [V 0x485dbe]
    Unk_Vec4          m_d0;        // +0xd0 [V 0x485dc7]
    Unk_Vec4          m_e0;        // +0xe0 [V 0x7f50b9, 0x7fdaea] centre of mass ('Player CoM position' [N] printf)
    Unk_Vec4          m_f0;        // +0xf0 [V 0x7f50b9, 0x7fdae2] its velocity ('Player CoM velocity')
    Unk_ProcessHandle m_hOwner;    // +0x100 [V 0x7f507b] the player process
    RigidBodyHandle   m_110;       // +0x110 [V 0x4839c9]
    Unk_ProcessHandle m_h120;      // +0x120 [V 0x485c19] returned by vf_e0
    Unk_ProcessHandle m_h130;      // +0x130 [V ctor] kind UNRESOLVED
    Unk_ProcessHandle m_h140;      // +0x140 [V ctor] kind UNRESOLVED
    float             m_150;       // +0x150 [V 0x4839e2] type [I]
    float             m_154;       // +0x154 [V 0x4839e9]
    float             m_158;       // +0x158 [V 0x4839fa] [N 'IsFinite(m_blendFromFormerAttachedObjectSpeed)' 0x7f5138]
    float             m_15c;       // +0x15c [V 0x4862f6]
    bool              m_160;       // +0x160 [V 0x4862ed]
    bool              m_161;       // +0x161 [V 0x7f5109]
    bool              m_162;       // +0x162 [V 0x7f821c]
    bool              m_163;       // +0x163 [V 0x7f50fb]
    bool              m_164;       // +0x164 [V 0x7f5102]
    uint8_t                pad_165[2];
    bool              m_167;       // +0x167 [V 0x7f50e6]
    bool              m_168;       // +0x168 [V 0x7fd74d]
    bool              m_169;       // +0x169 [V 0x486690]
    bool              m_16a;       // +0x16a [V 0x7f50ed]
    uint8_t                pad_16b[5];
    uint64_t          m_170;       // +0x170 [V 0x7fce20]; low byte indexes the name table g_1519620 (0x7fdd0e) [I]
    float             m_178;       // +0x178 [V 0x7fb4e5]
    int32_t                m_17c;       // +0x17c [V ctor] frame stamp, signed compare (jle 0x7fb4dc)
    RigidBodyHandle   m_180;       // +0x180 [V 0x7fb510]
    Unk_ProcessHandle m_h190;      // +0x190 [V ctor] kind UNRESOLVED
    Unk_ProcessHandle m_h1a0;      // +0x1a0 [V ctor]
    Unk_ProcessHandle m_h1b0;      // +0x1b0 [V ctor]
    alignas(16) uint8_t    m_job1c0[0xd0];   // +0x1c0 [V] sphere cast job (ctor sub_0936f00)
    alignas(16) uint8_t    m_job290[0xd0];   // +0x290 [V]
    alignas(16) uint8_t    m_job360[0xd0];   // +0x360 [V]
    Unk_NdPlayerCollisionRec* m_430;   // +0x430 [V 0x7f51e7] 16 records, delete[] in the destructor
    int32_t           m_438;       // +0x438 [V 0x7fdbb1] records used (signed)
    bool              m_43c;       // +0x43c [V 0x7f5090, sub_07f9950] ground valid (GetGroundPos) [I]
    uint8_t                pad_43d[3];
    uint64_t               m_440;       // +0x440 [V 0x4865c9] cleared with xchg; type UNRESOLVED
};
static_assert(offsetof(Unk_NdPlayerCollision, m_hOwner) == 0x100, "Unk_NdPlayerCollision layout");
static_assert(offsetof(Unk_NdPlayerCollision, m_job1c0) == 0x1c0, "Unk_NdPlayerCollision layout");
static_assert(sizeof(Unk_NdPlayerCollision) == 0x450, "Unk_NdPlayerCollision size");

// Appended by o55-gply-16 (player-interact.cpp): commonactions.cpp (TU 480, not reconstructed)
// finish-condition component of 0x18 bytes (vtable 0x14b8cd8), constructor 0x497a30 [V]: +0x08 = 0,
// +0x0c = the state id, +0x10 = 0x7339d08c, +0x14 word cleared.  vtable 0x14b8cd8, 3 slots [V
// relptrs]: 0x455520, 0x497a90, 0x4423c0; signatures UNRESOLVED.  Roles [I].
class Unk_14b8cd8
{
public:
    explicit Unk_14b8cd8(uint32_t stateId);   // 0x497a30
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();

    uint8_t m_data[0x10];   // +0x08 (vtable at +0x00) [V operator new(0x18) 0x4c90cd]
};

// Appended by o55-gply-25 (player-heal.cpp): commonactions.cpp (TU 480, not reconstructed) update
// component of 0xa0 bytes, vtable 0x14b91d0 (7 slots: 0x497e90, 0x458270, 0x4554d0, 0x4554e0,
// 0x4554f0, 0x455500, 0x455510), built by the base constructor 0x497c80 (which stores the
// Unk_14b8d98 vtable) followed by an inline vtable store and +0x94 = 1.0f [V 0x446809].
// Slot 0 (0x497e90) is the only slot the class overrides itself: player-heal.cpp calls it directly
// and the inherited slots through the vtable [V 0x4480f0].  Class UNRESOLVED, so slot 0 is
// declared here as a free function on the component.  [V abi: rdi, rsi]
void sub_0497e90(void* pComponent, void* pArg);   // 0x497e90

// ---- render-84 (nd-message-manager.cpp, TU 856) ----
// The Unk_PlayerJoypad constructor (nd-player-joypad.cpp, TU 800, 0x7bd720), run on the joypad
// embedded at +0xd0 of the message manager [V call 0x84109a].  The class is still file-local to
// nd-player-joypad.cpp, so the constructor is reached by its symbol (same pattern as sub_0a3d960
// in unk/ndlib-fx.h).  UNRESOLVED: move Unk_PlayerJoypad to this header (owner of TU 800) and
// construct the member as a Unk_PlayerJoypad.
void sub_07bd720(void* pThis) __asm__("_ZN16Unk_PlayerJoypadC1Ev");
// ---- end render-84 ----

// ---- play-10 (commonactions.cpp, TU 480): nd-player-collision.cpp (TU 830), not reconstructed ----
// [V abi] argument counts; roles [I] except the DB name of 0x7f5c80.
void     MoveAtCurrentVelocity(Unk_NdPlayerCollision* self);                             // 0x7f5c80
// Collide the move from `from` to `to` and return the position reached (sret).
class Process;
Unk_Vec4 sub_07fce40(Unk_NdPlayerCollision* self, const Unk_Vec4* pFrom, const Unk_Vec4* pTo, bool a, bool b,
                     Process* pIgnore, bool c);                                            // 0x7fce40
Unk_Vec4 sub_07fd1a0(Unk_NdPlayerCollision* self, const Unk_Vec4* pFrom, const Unk_Vec4* pTo, bool a,
                     Process* pIgnore);                                                    // 0x7fd1a0
// ---- end play-10 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callee of player-inventory.cpp (defined in nd-player-joypad.cpp).
bool sub_07be550(Unk_PlayerJoypad* self, U32 cmdId);      // 0x7be550
// ---- end play-8 ----

#endif // UNK_GAMELIB_PLAYER_H
