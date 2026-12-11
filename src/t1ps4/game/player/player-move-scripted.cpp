// t1ps4/src/game/player/player-move-scripted.cpp (TU 533, 0x5202c0..0x521533, 32 functions; 26 here).
// Reconstruction by o55-gply-11.  Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-scripted.cpp' (SetMove).
//
// The player's scripted moves: a 0x100-byte buffer with its own allocator at player +0x28d0
// (Unk_ScriptedMoveSlot, unk/game-player.h) holding one scripted move object
// (Unk_ScriptedMoveBase; this TU's own move to a BoundFrame is Unk_14bd5b8, 0x70 bytes), and the
// Player state "ScriptMove" (record g_15f5460 registered as 'Player' / 'ScriptMove', priority 0;
// state object Unk_PlayerScriptMove, 0xf0 bytes, vtable 0x14bd4d0) that runs it.  The state embeds
// at +0x20 an object with its own vtable 0x14bd578 (6 slots, no destructor; offset-to-top 0, so a
// member, not a base) that the state passes to the player's move action controller (+0x1190,
// slot +0xf8 in the Update).
//
// State vtable 0x14bd4d0 (19 slots): D1 0x520810, D0 0x520820, OnEvent 0x54e610 (player-active.cpp),
// Enter 0x520840, Exit 0x520940, Update 0x5209b0, Relocate 0xa7d4d0, +0x38 0x439c20, +0x40 0x520d50,
// +0x48 0x444480 and +0x50 0x54e5f0 (other TUs: the state may derive from an intermediate Player
// state class [I]; declared here on Unk_PlayerStateBase), then the shared Player state slots.
// Member vtable 0x14bd578: 0x520d70, 0x520e20, 0x520e30, 0x520e40, 0x520e50, 0x520e60.
// Move vtable 0x14bd5b8: 0x521460, 0x521470, 0x521480, 0x521490, 0x5214b0, 0x441550, 0x4416a0,
// 0x4416b0 (TU 458), 0x5214c0, 0x5214d0, 0x5214e0.
//
// Not reconstructed (claims released, UNRESOLVED):
//   0x520590 (637 bytes): the variant of 0x520490 that also turns the move's frame to face from
//            the player to the target (needs a view of the player's frame helpers).
//   0x520840 (state Enter), 0x5209b0 (state Update, 927 bytes), 0x520d70 (member slot 0),
//            0x520e70 (1216 bytes) and 0x521330 (300 bytes): they drive the player's move action
//            controller (+0x1190, class file-local to moveactioncontroller.cpp) and
//            player-move-mode.cpp (+0x2528, TU 468) whose interfaces are not declared yet.
//
// Names with evidence: Player / ScriptMove (state registration strings; DB names of 0x5202c0,
// 0x520810, 0x520820), SetMove and m_buffer (assert).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, sub_0a7f2c0
#include "unk/game-object.h"      // Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0, sub_0a802a0
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/startup.h"          // PushAllocator, PopAllocator
#include "unk/state-script.h"     // sub_076ec60
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/game-player.h"      // Unk_PlayerStateBase, Unk_ScriptedMoveSlot, Unk_ScriptedMoveBase

void* operator new(size_t size);

#define PLAYER_MOVE_SCRIPTED_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-scripted.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// In-range pointer relocation (src/AGENTS.md idiom).
template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// This TU's scripted move: hold the player at a frame (vtable 0x14bd5b8, 0x70 bytes [V 0x5204f5]).
class Unk_14bd5b8 : public Unk_ScriptedMoveBase
{
public:
    explicit Unk_14bd5b8(const BoundFrame& frame) : m_frame(frame) {}
    virtual ~Unk_14bd5b8();
    virtual void    Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 0x521480
    virtual Locator vf_18();                                               // +0x18 0x521490
    virtual bool    vf_20(Character* pPlayer);                             // +0x20 0x5214b0
    virtual void    vf_40(Character* pPlayer);                             // +0x40 0x5214c0
    virtual void    vf_48(Character* pPlayer);                             // +0x48 0x5214d0
    virtual bool    vf_50(Character* pPlayer);                             // +0x50 0x5214e0

    U64        pad_08;
    BoundFrame m_frame;   // +0x10 [V]
};

// Object embedded at +0x20 of the state (vtable 0x14bd578, 6 slots).  File-local view; offsets
// relative to the object (the state's next member is at +0x80 [V 0x5202fb]).  Roles [I].
class Unk_14bd578
{
public:
    virtual void     vf_00(Character* pPlayer);   // 0x520d70 (not reconstructed)
    virtual Unk_Vec4 vf_08();                     // 0x520e20 field_10
    virtual Unk_Vec4 vf_10();                     // 0x520e30 field_20
    virtual bool     vf_18();                     // 0x520e40 false
    virtual Unk_Vec4 vf_20();                     // 0x520e50 (0, 0, 1, 0)
    virtual bool     vf_28();                     // 0x520e60 false

    U64      pad_08;
    Unk_Vec4 field_10;   // +0x10 [V 0x520e20]
    Unk_Vec4 field_20;   // +0x20 [V 0x520e30]
    Unk_Vec4 field_30;   // +0x30 [V 0x520840] the move's locator position
    Unk_Vec4 field_40;   // +0x40 [V 0x520840] the move's locator rotation
    bool     field_50;   // +0x50 [V 0x520840]
    bool     field_51;   // +0x51 [V 0x520840] the move's vf_28
    U8       pad_52[2];
    float    field_54;   // +0x54 [V 0x520840] the move's vf_30
};

// State "ScriptMove" (0xf0 bytes [V 0x5202ca]).  File-local view.
class Unk_PlayerScriptMove : public Unk_PlayerStateBase
{
public:
    Unk_PlayerScriptMove() : field_80(0), field_84(0) {}
    virtual ~Unk_PlayerScriptMove();
    virtual void Enter();    // +0x18 0x520840 (not reconstructed)
    virtual void Exit();     // +0x20 0x520940
    virtual void Update();   // +0x28 0x5209b0 (not reconstructed)
    virtual void vf_40();    // +0x40 0x520d50
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U64         pad_18;
    Unk_14bd578 m_20;         // +0x20 [V] (0x58 bytes used, sizeof 0x60 with its alignment)
    U32         field_80;     // +0x80 [V] clock frame at the end of Enter [I]
    U32         field_84;     // +0x84 [V] clock frame at the start of Enter / of the last move [I]
    U8          pad_88[8];
    BoundFrame  m_frame90;    // +0x90 [V] the player's frame at Enter
};

Unk_StateRecord g_15f5460;

// @func 0x005202c0 sym=_ZN20Unk_PlayerScriptMove12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerScriptMove::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerScriptMove* s = new Unk_PlayerScriptMove;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00520320
bool sub_0520320(Process* p)
{
    return sub_0a802a0(p, &g_15f5460);
}

// @func 0x00520330
// Destroys the current move (destructor only: its memory is the buffer), binds the allocator to
// the buffer again and makes it current.
void Unk_ScriptedMoveSlot::sub_0520330()
{
    sub_0520390();
    m_heap.sub_0c7ec20(m_buffer, 0x100);
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
}

// @func 0x00520390
void Unk_ScriptedMoveSlot::sub_0520390()
{
    if (m_pMove != NULL) {
        m_pMove->~Unk_ScriptedMoveBase();
        m_pMove = NULL;
    }
}

// @func 0x005203c0
void Unk_ScriptedMoveSlot::sub_05203c0()
{
    PopAllocator();
}

// @func 0x005203d0
void Unk_ScriptedMoveSlot::SetMove(Unk_ScriptedMoveBase* pScriptedMove)
{
    RECON_ASSERT(reinterpret_cast<U8*>(pScriptedMove) >= m_buffer &&
                     reinterpret_cast<U8*>(pScriptedMove) < (m_buffer + sizeof(m_buffer)),
                 "reinterpret_cast<U8*>(pScriptedMove) >= m_buffer && reinterpret_cast<U8*>(pScriptedMove) < (m_buffer + sizeof(m_buffer))",
                 PLAYER_MOVE_SCRIPTED_FILE, "SetMove", 0x152);
    m_pMove = pScriptedMove;
}

// @func 0x00520430
void Unk_ScriptedMoveSlot::sub_0520430(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pMove != NULL) {
        m_pMove->Relocate(delta, lo, hi);
        Unk_RelocPtr(m_pMove, delta, lo, hi);
    }
}

// @func 0x00520490
// Builds an Unk_14bd5b8 at frame in the player's scripted-move buffer, calls player-move-mode
// sub_0473160(+0x2528, false, false) and stores b at player +0x1030 (role UNRESOLVED).
void sub_0520490(Character* pPlayer, const BoundFrame& frame, bool b)
{
    Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
    slot.sub_0520330();
    Unk_14bd5b8* pMove = new Unk_14bd5b8(frame);
    sub_0473160((U8*)pPlayer + 0x2528, false, false);
    slot.SetMove(pMove);
    slot.sub_05203c0();
    UNK_AT(bool, pPlayer, 0x1030) = b;
}

// @func 0x00520810 sym=_ZN20Unk_PlayerScriptMoveD1Ev
Unk_PlayerScriptMove::~Unk_PlayerScriptMove()
{
}

// @func 0x00520820 sym=_ZN20Unk_PlayerScriptMoveD0Ev

// @func 0x00520940
// Calls slot +0xe0 of the player's move action controller (+0x1190); unless the pending state is
// 0x8772b249, ends the scripted move (its vf_48) and destroys it.
void Unk_PlayerScriptMove::Exit()
{
    Process* pPlayer = m_pOwner;
    void* pCtrl = UNK_AT(void*, pPlayer, 0x1190);
    UNK_VCALL(void, pCtrl, 0xe0)(pCtrl);
    if (sub_0a7f2c0(pPlayer) != 0x8772b249) {
        Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
        if (slot.m_pMove != NULL) {
            slot.m_pMove->vf_48((Character*)pPlayer);
            slot.sub_0520390();
        }
    }
}

// @func 0x00520d50
// Slot +0xf0 of the player's move action controller (+0x1190).
void Unk_PlayerScriptMove::vf_40()
{
    void* pCtrl = UNK_AT(void*, m_pOwner, 0x1190);
    UNK_VCALL(void, pCtrl, 0xf0)(pCtrl);
}

// @func 0x00520e20
Unk_Vec4 Unk_14bd578::vf_08()
{
    return field_10;
}

// @func 0x00520e30
Unk_Vec4 Unk_14bd578::vf_10()
{
    return field_20;
}

// @func 0x00520e40
bool Unk_14bd578::vf_18()
{
    return false;
}

// @func 0x00520e50
Unk_Vec4 Unk_14bd578::vf_20()
{
    return _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
}

// @func 0x00520e60
bool Unk_14bd578::vf_28()
{
    return false;
}

// @func 0x00521460 sym=_ZN11Unk_14bd5b8D1Ev
Unk_14bd5b8::~Unk_14bd5b8()
{
}

// @func 0x00521470 sym=_ZN11Unk_14bd5b8D0Ev

// @func 0x00521480
// The frame is not relocated (as in the image).
void Unk_14bd5b8::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    (void)delta;
    (void)lo;
    (void)hi;
}

// @func 0x00521490
Locator Unk_14bd5b8::vf_18()
{
    return m_frame.GetLocatorWs();
}

// @func 0x005214b0
bool Unk_14bd5b8::vf_20(Character* pPlayer)
{
    (void)pPlayer;
    return false;
}

// @func 0x005214c0
void Unk_14bd5b8::vf_40(Character* pPlayer)
{
    (void)pPlayer;
}

// @func 0x005214d0
// Cancels the player's state-script action at +0x1038.
void Unk_14bd5b8::vf_48(Character* pPlayer)
{
    sub_076ec60((Unk_SsAction*)((U8*)pPlayer + 0x1038));
}

// @func 0x005214e0
bool Unk_14bd5b8::vf_50(Character* pPlayer)
{
    (void)pPlayer;
    return false;
}

// @func 0x005214f0 sym=_GLOBAL__sub_I_player_move_scripted.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15f5460, "Player", "ScriptMove", Unk_PlayerScriptMove::StateFactory,
                StringToStringId("ScriptMove", true), 0);
}
static struct Unk_Init533 { Unk_Init533() { RegisterStates(); } } s_init533;
