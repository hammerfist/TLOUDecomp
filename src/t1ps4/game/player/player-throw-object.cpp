// t1ps4/src/game/player/player-throw-object.cpp (TU 487, 0x4ba6b0..0x4c0349, 40 functions).
// Reconstruction by o55-gply-19.  Path from the unique source path string of the TU (also the
// __FILE__ of the assert in SpawnThrowObject 0x4bd4d0).
//
// The player throwing an object (brick, bottle, grenade [I]): a move action controller
// (placeholder Unk_14ba6f0, named after its vtable; 0x750 bytes, factory 0x4ba6b0, one caller in
// player.cpp 0x49d6b0) derived from MoveActionController (gamelib moveactioncontroller.cpp, TU 829;
// unk/gamelib-player.h), and the Player state "ThrowObject" (record g_15ea8c0 registered as
// 'Player' / 'ThrowObject', priority 6; state object Unk_PlayerThrowObject, 0x20 bytes, vtable
// 0x14ba7c0) on the Player state base of unk/game-player.h.  The controller embeds a throw arc
// (throw-arc.cpp, Unk_ThrowArc) at +0x130 and the TU 469 object Unk_476f30 at +0x3a0, keeps the
// thrown process in a handle at +0x550 and two cast jobs at +0x580 / +0x650.
//
// The controller layout is file-local (only this TU touches its fields).
//
// Controller vtable 0x14ba6f0 (24 slots): D1 0x4ba7b0, D0 0x4ba810, +0x10 0x4ba870, +0x18 0x4ba8a0
// (relocate), +0x20 0x7f4b30 (base), +0x28 0x439ac0 (empty, other TU), then 0x4ba8b0 .. 0x4bc370
// (+0x30 .. +0xb8).
// State vtable 0x14ba7c0 (19 slots): D1 0x4c0030, D0 0x4c0040, OnEvent 0x54e610 (base), Enter
// 0x4c0060, Exit 0x4c0110, Update 0x4c0170, Relocate 0xa7d4d0, +0x38 0x439c20, +0x40 0x439c30,
// +0x48 0x4c0240, +0x50..+0x88 the Player state base slots, +0x90 0x4c0260.
//
// The remaining 11 functions were reconstructed from the same TU. Virtual slots 0x40
// and 0x48 return a success flag in AL. Helper names and parameter roles are inferred.
//
// Names with evidence: Player / ThrowObject (state registration strings; the DB names of
// 0x4ba770, 0x4c0030 and 0x4c0040 come from them).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, sub_0a7f240, sub_0a7f280, sub_0a7f5c0
#include "unk/game-object.h"      // Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0, sub_07dcc00, g_16970f0
#include "unk/bound-frame.h"      // BoundFrame
#include "unk/anim-layer.h"       // sub_09fad80, sub_09fbd50, sub_09cd890, Unk_AnimTrack
#include "unk/camera.h"           // sub_028c7d0, g_158a780, CameraControl
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/game-ai.h"          // sub_06c0f30, sub_06c1220
#include "unk/game-player.h"      // Unk_PlayerStateBase, Unk_ThrowArc, Unk_476f30, g_15ea8c0, sub_0534fe0
#include "unk/gamelib-player.h"   // MoveActionController, sub_07be4e0
#include "unk/ndphys.h"           // sub_0936f00

#include "unk/player-throw-update.h"

void* operator new(size_t size);

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Cast-job members: constructed by the controller's implicit constructor, destroyed by its
// destructor body (sub_0927c10) [V 0x4ba728, 0x4ba734, 0x4ba7ce, 0x4ba7da].  File-local.
struct Unk_SphereCastJobMember
{
    Unk_SphereCastJobMember() { sub_0936f00((Unk_CastJob*)m_job); }
    U8 m_job[0xd0];
};
struct Unk_RayCastJobMember
{
    Unk_RayCastJobMember() { sub_0935bc0((Unk_CastJob*)m_job); }
    U8 m_job[0xd0];
};

// ---------------------------------------------------------------------------
// The throw-object move action controller (0x750 bytes [V 0x4ba6b6]).  No user constructor: the
// factory value-initialises it (memset, then the implicit constructor) [V 0x4ba6cd].
// ---------------------------------------------------------------------------
class Unk_14ba6f0 : public MoveActionController
{
public:
    virtual ~Unk_14ba6f0();
    virtual void     vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer);   // +0x10
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);          // +0x18
    virtual bool     vf_30();      // +0x30
    virtual bool     vf_38();      // +0x38
    virtual bool     vf_40();      // +0x40 returns AL at 0x4bb219
    virtual bool     vf_48();      // +0x48 returns AL at 0x4bbb5a
    virtual void     vf_50();      // +0x50
    virtual void     vf_58();      // +0x58 0x4bbcc0
    virtual Unk_Vec4 vf_60();      // +0x60
    virtual bool     vf_68();      // +0x68
    virtual bool     vf_70();      // +0x70
    virtual bool     vf_78();      // +0x78
    virtual bool     vf_80();      // +0x80
    virtual bool     vf_88();      // +0x88
    virtual void     vf_90();      // +0x90
    virtual void     vf_98();      // +0x98
    virtual void     vf_a0();      // +0xa0 0x4bc130
    virtual void     vf_a8();      // +0xa8
    virtual void     vf_b0();      // +0xb0
    virtual void     vf_b8();      // +0xb8

    U64                     pad_128;
    Unk_ThrowArc            m_arc;       // +0x130 [V 0x4ba6ef]
    Unk_476f30              m_3a0;       // +0x3a0 [V 0x4ba6fb]
    bool                    m_4c0;       // +0x4c0 [V 0x4bbf90]
    bool                    m_4c1;       // +0x4c1 [V] set by slot +0xa8, cleared by +0x10 / +0xb0
    bool                    m_4c2;       // +0x4c2 [V 0x4bbcda] (slot +0x58)
    bool                    m_4c3;       // +0x4c3 [V] cleared by +0x10 / +0x90 / +0x98
    bool                    m_4c4;       // +0x4c4 [V 0x4bbd4d] (slot +0x58)
    bool                    m_4c5;       // +0x4c5 [V] cleared by +0x10 / +0xb0
    U8                      pad_4c6[0x2a];
    BoundFrame              m_4f0;       // +0x4f0 [V 0x4ba707]
    Unk_ProcessHandleRec*   m_550 = NULL;   // +0x550 [V 0x4ba713] handle of the thrown process [I]
    U32                     m_558 = 0;      // +0x558 [V 0x4ba71e]
    U32                     pad_55c;
    U8                      m_560[0x20]; // +0x560 [V 0x4bbf09] locator (slot +0x58)
    Unk_SphereCastJobMember m_580;       // +0x580 [V 0x4ba728]
    Unk_RayCastJobMember    m_650;       // +0x650 [V 0x4ba734]
    Unk_AnimTrack           m_720;       // +0x720 [V 0x4ba740..0x4ba755]
    U64                     m_740 = 0;   // +0x740 [V 0x4ba75a]
    U64                     pad_748;
};
static_assert(offsetof(Unk_14ba6f0, m_arc) == 0x130, "Unk_14ba6f0 layout");
static_assert(offsetof(Unk_14ba6f0, m_4c0) == 0x4c0, "Unk_14ba6f0 layout");
static_assert(offsetof(Unk_14ba6f0, m_550) == 0x550, "Unk_14ba6f0 layout");
static_assert(offsetof(Unk_14ba6f0, m_720) == 0x720, "Unk_14ba6f0 layout");
static_assert(sizeof(Unk_14ba6f0) == 0x750, "Unk_14ba6f0 size");

// ---------------------------------------------------------------------------
// The Player state "ThrowObject" (0x20 bytes [V 0x4ba779]).
// ---------------------------------------------------------------------------
class Unk_PlayerThrowObject : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerThrowObject();
    virtual void Enter();    // +0x18
    virtual void Exit();     // +0x20
    virtual void Update();   // +0x28
    virtual void vf_48();    // +0x48
    virtual bool vf_90();    // +0x90

    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U32 m_18;   // +0x18 [V 0x4c0079] sub_0a7f280 of the player on Enter
    U32 pad_1c;
};

// Statics of this TU written by the static initialiser before the registration [V 0x4c0289..
// 0x4c0311].  g_15ea820 has no other reference; g_15ea828 is passed by 0x4bc3c0 [V 0x4bd01d].  INFERRED: objects with constructors (the stores are dynamic
// initialisation, `mov [rip]` stores: internal); their types are UNRESOLVED.  g_15ea840 is a list of 8 process handles whose
// count is g_15ea830 (filled by 0x4bd900 and scanned by 0x4be400).
static struct Unk_15ea820
{
    U32 m_00;
    Unk_15ea820() : m_00(0) {}
} g_15ea820;
static struct Unk_15ea828
{
    U64 m_00;
    Unk_15ea828() : m_00(0x4000000) {}
} g_15ea828;
Unk_ProcessHandle g_15ea840[8];

Unk_StateRecord g_15ea8c0;   // state record 'Player' / 'ThrowObject' [N registration 0x4c0344]

// @func 0x004ba6b0
// Factory of the controller (called by player.cpp 0x49d6b0).
Unk_14ba6f0* sub_04ba6b0()
{
    return new Unk_14ba6f0();
}

// @func 0x004ba770 sym=_ZN21Unk_PlayerThrowObject12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerThrowObject::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerThrowObject* s = new Unk_PlayerThrowObject;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x004ba7a0
// Request the ThrowObject state on p (no callers or references found).
bool sub_04ba7a0(Process* p)
{
    return sub_0a802a0(p, &g_15ea8c0);
}

// @func 0x004ba7b0 sym=_ZN11Unk_14ba6f0D1Ev
// The cast jobs and the arc are released here in member order (the members have no destructors
// of their own in this reconstruction; sub_050d630 is the arc's release).
Unk_14ba6f0::~Unk_14ba6f0()
{
    sub_0927c10((Unk_CastJob*)m_650.m_job);
    sub_0927c10((Unk_CastJob*)m_580.m_job);
    m_arc.sub_050d630();
}

// @func 0x004ba810 sym=_ZN11Unk_14ba6f0D0Ev

// @func 0x004ba870
void Unk_14ba6f0::vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer)
{
    MoveActionController::vf_10(pOwner, pSequencer);
    m_4c1 = false;
    m_4c3 = false;
    m_4c5 = false;
}

// @func 0x004ba8a0
void Unk_14ba6f0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004ba8b0
// True when a move action is running while m_4c1 / m_4c5 is set; else by the current state of
// the base anim layer: always for four states, below phase 0.5 for two others.  Roles [I].
bool Unk_14ba6f0::vf_30()
{
    if (m_4c1 || m_4c5) {
        if (sub_07f4f20(0, false) != NULL)
            return true;
    }
    const float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner)))->sub_09e2e50();
    switch ((I32)sub_09cd890(sub_09fad80(sub_07dcc00(m_pOwner)))) {
    case (I32)0x80db408f:
    case (I32)0xcf32c9c7:
    case 0x086192f1:
    case 0x7794ca53:
        return true;
    case 0x26208d56:
    case 0x439f09b0:
        return 0.5f > phase;
    default:
        return false;
    }
}

// @func 0x004ba990
// Joypad command 0xe83a8507 held, with a current weapon whose sub_06c1220 kind is 3 and for which
// the player's +0x11c0 object (slot +0xa8, weapon id) answers non-zero.  Roles [I].
bool Unk_14ba6f0::vf_38()
{
    if (!sub_07be4e0((Unk_PlayerJoypad*)((U8*)m_pOwner + 0x1cb0), 0xe83a8507, false))
        return false;
    void* pWeapon = UNK_VCALL(void*, m_pOwner, 0x718)(m_pOwner);
    if (pWeapon != NULL && sub_06c1220(pWeapon) == 3) {
        void* p11c0 = UNK_AT(void*, m_pOwner, 0x11c0);
        if (UNK_VCALL(I32, p11c0, 0xa8, U32)(p11c0, sub_06c0f30(pWeapon)) != 0)
            return true;
    }
    return false;
}

// @func 0x004bbc40
// While a move action runs and neither m_4c1 nor m_4c5 is set: fade the base anim layer to state
// 0xe83a8507 (slot +0x38 true) or 0x41c84248.
void Unk_14ba6f0::vf_50()
{
    if (sub_07f4f20(0, false) == NULL || m_4c1 || m_4c5)
        return;
    const bool b = vf_38();
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(m_pOwner));
    if (b)
        sub_09cd8e0(pLayer, 0xe83a8507, NULL, -1.0f);
    else
        sub_09cd8e0(pLayer, 0x41c84248, NULL, -1.0f);
}

// @func 0x004bbf30
// Position of the +0x3a0 object's frame after its update sub_0477110.
Unk_Vec4 Unk_14ba6f0::vf_60()
{
    m_3a0.sub_0477110();
    return m_3a0.m_000.GetLocatorWs().m_pos;
}

// @func 0x004bbf80
bool Unk_14ba6f0::vf_68()
{
    return m_3a0.m_110;
}

// @func 0x004bbf90
bool Unk_14ba6f0::vf_70()
{
    return m_4c0;
}

// @func 0x004bbfa0
bool Unk_14ba6f0::vf_78()
{
    return m_4c3 || vf_30();
}

// @func 0x004bbfc0
// The process of the +0x3a0 object's handle is alive (access-checked).
bool Unk_14ba6f0::vf_80()
{
    return Unk_ProcessFromHandle(m_3a0.m_100) != NULL;
}

// @func 0x004bc050
// The player's +0x1088 object agrees (slot +0x2d0) and the player is in state 0x48c615d8, or in
// 0xf60bc7de / 0x12d842c0 with anim state 0xeb7a491a or the state phase at 1.  Roles [I].
bool Unk_14ba6f0::vf_88()
{
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (!UNK_VCALL(bool, p1088, 0x2d0)(p1088))
        return false;
    const U32 state = sub_0a7f240(m_pOwner);
    if (state != 0xf60bc7de && state != 0x12d842c0)
        return state == 0x48c615d8;
    bool b = sub_09cd010(sub_09fad80(sub_07dcc00(m_pOwner)), 0xeb7a491a);
    b |= sub_0534fe0(m_pOwner) == 1.0f;
    return b;
}

// @func 0x004bc0f0
void Unk_14ba6f0::vf_90()
{
    m_4c3 = false;
}

// @func 0x004bc100
void Unk_14ba6f0::vf_98()
{
    m_arc.sub_050d6f0();
    m_4c3 = false;
}

// @func 0x004bc2d0
void Unk_14ba6f0::vf_a8()
{
    m_4c1 = true;
}

// @func 0x004bc2e0
// With m_4c5 the handle is dropped; else a live thrown process is killed (and the handle
// dropped) - otherwise slot +0xa0 runs.  Then m_4c1 / m_4c5 are cleared.
void Unk_14ba6f0::vf_b0()
{
    Unk_ProcessHandleRec* pRec;
    if (m_4c5) {
        m_550 = NULL;
        m_558 = 0;
        vf_a0();
    } else if ((pRec = m_550) != NULL && m_558 != 0 && pRec->m_pProcess != NULL &&
               pRec->m_pProcess->field_8c == m_558) {
        sub_0a7f5c0(pRec, m_558);
        m_550 = NULL;
        m_558 = 0;
    } else {
        vf_a0();
    }
    m_4c1 = false;
    m_4c5 = false;
}

// @func 0x004bc370
// Kills the arc's particle when it is still alive (same sequence as bow-aim-control.cpp 0x51d420).
void Unk_14ba6f0::vf_b8()
{
    void* const p   = m_arc.m_000;
    const U32   gen = m_arc.m_008;
    Unk_ParticleRef ref;
    ref.m_p   = p;
    ref.m_gen = gen;
    if (p && gen) {
        const U32* pSlot = *(const U32**)ref.m_p;
        if (pSlot && *pSlot == ref.m_gen)
            sub_08ce0a0(g_16970f0, &ref, false);
    }
}

// @func 0x004c0030 sym=_ZN21Unk_PlayerThrowObjectD1Ev
Unk_PlayerThrowObject::~Unk_PlayerThrowObject()
{
}

// @func 0x004c0040 sym=_ZN21Unk_PlayerThrowObjectD0Ev

// @func 0x004c0060
// Remembers sub_0a7f280 of the player, calls slot +0xa8 of its +0x11b0 object, sets the float
// +0x208 of the camera of configuration g_158a780 (when its +0x30 is 0x32b86952) to 20 or 10000
// by slot +0x30 of the +0x11b0 object, and passes 0.2 to slot +0x58 of the +0x1100 object.
void Unk_PlayerThrowObject::Enter()
{
    Process* pPlayer = m_pOwner;
    m_18 = sub_0a7f280(pPlayer);
    void* p11b0 = UNK_AT(void*, pPlayer, 0x11b0);
    UNK_VCALL(void, p11b0, 0xa8)(p11b0);

    Process* pOwner = m_pOwner;
    const I32 cameraId = UNK_AT(I32, pOwner, 0x27d4);
    const Unk_CameraConfig* pConfig = &g_158a780;
    CameraControl* pCamera = sub_028c7d0(cameraId, &pConfig);
    if (pCamera != NULL && pCamera->field_30 == 0x32b86952) {
        void* p = UNK_AT(void*, pOwner, 0x11b0);
        UNK_AT(float, pCamera, 0x208) = UNK_VCALL(bool, p, 0x30)(p) ? 20.0f : 10000.0f;
    }
    void* p1100 = UNK_AT(void*, pPlayer, 0x1100);
    UNK_VCALL(void, p1100, 0x58, float)(p1100, 0.2f);
}

// @func 0x004c0110
// Slot +0xb0 of the player's +0x11b0 object; the camera float +0x208 back to 10000.
void Unk_PlayerThrowObject::Exit()
{
    Process* pPlayer = m_pOwner;
    void* p11b0 = UNK_AT(void*, pPlayer, 0x11b0);
    UNK_VCALL(void, p11b0, 0xb0)(p11b0);
    const I32 cameraId = UNK_AT(I32, pPlayer, 0x27d4);
    const Unk_CameraConfig* pConfig = &g_158a780;
    CameraControl* pCamera = sub_028c7d0(cameraId, &pConfig);
    if (pCamera != NULL && pCamera->field_30 == 0x32b86952)
        UNK_AT(float, pCamera, 0x208) = 10000.0f;
}

// @func 0x004c0170
// Slot +0x50 of the player's +0x11b0 object, the camera float as in Enter; unless slot +0x30 of
// that object holds, player slot +0xa18 (its slot +0x38 true) or +0xac0; then sub_054ca70.
void Unk_PlayerThrowObject::Update()
{
    Process* pPlayer = m_pOwner;
    void* p11b0 = UNK_AT(void*, pPlayer, 0x11b0);
    UNK_VCALL(void, p11b0, 0x50)(p11b0);

    Process* pOwner = m_pOwner;
    const I32 cameraId = UNK_AT(I32, pOwner, 0x27d4);
    const Unk_CameraConfig* pConfig = &g_158a780;
    CameraControl* pCamera = sub_028c7d0(cameraId, &pConfig);
    if (pCamera != NULL && pCamera->field_30 == 0x32b86952) {
        void* p = UNK_AT(void*, pOwner, 0x11b0);
        UNK_AT(float, pCamera, 0x208) = UNK_VCALL(bool, p, 0x30)(p) ? 20.0f : 10000.0f;
    }

    p11b0 = UNK_AT(void*, pPlayer, 0x11b0);
    if (!UNK_VCALL(bool, p11b0, 0x30)(p11b0)) {
        p11b0 = UNK_AT(void*, pPlayer, 0x11b0);
        if (UNK_VCALL(bool, p11b0, 0x38)(p11b0))
            UNK_VCALL(void, pPlayer, 0xa18)(pPlayer);
        else
            UNK_VCALL(void, pPlayer, 0xac0)(pPlayer);
    }
    sub_054ca70(this);
}

// @func 0x004c0240
// Slot +0x58 of the player's +0x11b0 object (tail call).
void Unk_PlayerThrowObject::vf_48()
{
    void* p11b0 = UNK_AT(void*, m_pOwner, 0x11b0);
    UNK_VCALL(void, p11b0, 0x58)(p11b0);
}

// @func 0x004c0260
bool Unk_PlayerThrowObject::vf_90()
{
    return true;
}

// @func 0x004c0270 sym=_GLOBAL__sub_I_player_throw_object.cpp
// The two statics above are constructed first (their constructors are inlined here); INFERRED:
// the handle list's clears written out; then the registration.
static void RegisterStates()
{
    for (int i = 0; i < 8; i++) {
        g_15ea840[i].m_pRec = NULL;
        g_15ea840[i].m_id   = 0;
    }
    sub_001b9a0(&g_15ea8c0, "Player", "ThrowObject", Unk_PlayerThrowObject::StateFactory,
                StringToStringId("ThrowObject", true), 6);
}
static struct Unk_Init487 { Unk_Init487() { RegisterStates(); } } s_init487;


static U32 g_15ea830;

static void SendThrowEvent(Unk_ProcessHandleRec* rec, U32 id, U32 event)
{
    Unk_BoxedValue p0, p1, p2, p3, result;
    p3.m_type = p2.m_type = p1.m_type = p0.m_type = 0;
    p3.m_value = p2.m_value = p1.m_value = p0.m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, event, rec, id, &p0, &p1, &p2, &p3);
}

// @func 0x004bfe40
void sub_04bfe40(Unk_14ba6f0* self)
{
    Process* target = Unk_ProcessFromHandle(self->m_550, self->m_558);
    if (!target)
        return;
    Unk_ProcessHandleRec* targetRec = self->m_550;
    const U32 targetId = self->m_558;
    Unk_BoxedValue p0, p1, p2, p3, result;
    p3.m_type = p2.m_type = p1.m_type = p0.m_type = 0;
    p3.m_value = p2.m_value = p1.m_value = p0.m_value = 0;
    sub_0a71ca0(&result, nullptr, 0, 0x271af020, targetRec, targetId, &p0, &p1, &p2, &p3);
    if (g_15dee08[0x32])
        sub_042b110(target);
    Process* owner = self->m_pOwner;
    Process* item = UNK_VCALL(Process*, owner, 0x718)(owner);
    if (item) {
        Unk_ProcessHandleRec* itemRec = item->m_pHandle;
        const U32 itemId = item->field_8c;
        Unk_BoxedValue q0, q1, q2, q3;
        q3.m_type = q2.m_type = q1.m_type = q0.m_type = 0;
        q3.m_value = q2.m_value = q1.m_value = q0.m_value = 0;
        sub_0a71ca0(&result, nullptr, 0, 0xf57ba7ff, itemRec, itemId, &q0, &q1, &q2, &q3);
        UNK_AT(U8, item, 0x748) |= 0x80;
    }
}

static bool ThrowTypeTest(Process* p)
{
    U32 bit = UNK_AT(U32, g_156a490, 0x14);
    return (UNK_AT(U64*, p, 0x38)[4 + (bit >> 6)] >> (bit & 63)) & 1;
}

// @func 0x004be400
bool sub_04be400(Process* p)
{
    for (U32 i = 0; i < g_15ea830; ++i) {
        if (Unk_ProcessFromHandle(g_15ea840[i]) != p)
            continue;
        if (!UNK_VCALL(bool, p, 0x1d0)(p))
            return false;
        if (sub_04b93b0(p) || ThrowTypeTest(p))
            return true;
        return UNK_VCALL(bool, g_156a488, 0x50)(g_156a488)
            && sub_07e3df0((NdGameObject*)p) != nullptr;
    }
    return false;
}

// @func 0x004bc130
void Unk_14ba6f0::vf_a0()
{
    if (m_4c0)
        return;
    Process* item = UNK_VCALL(Process*, m_pOwner, 0x718)(m_pOwner);
    if (!item)
        return;
    if (g_15f5110[0x39] && !sub_037cd90() && sub_06c1220(item) == 6) {
        SendThrowEvent(item->m_pHandle, item->field_8c, 0x271af020);
        UNK_AT(U8, item, 0x748) &= 0x7f;
        return;
    }
    U32 id = sub_06c0f30(item);
    void* inv = UNK_AT(void*, m_pOwner, 0x1088);
    UNK_VCALL(void, inv, 0x220, Process*, int)(inv, item, 0);
    if (sub_06c1220(item) != 6 && (!g_15f5110[0x39] || sub_037cd90())) {
        void* counts = UNK_AT(void*, m_pOwner, 0x11c0);
        UNK_VCALL(void, counts, 0x98, U32, int)(counts, id, 1);
    }
    if (id) {
        inv = UNK_AT(void*, m_pOwner, 0x1088);
        UNK_VCALL(void, inv, 0x3e0, U32, int, int)(inv, id, 0, 0);
    }
}



// @func 0x004bbcc0
void Unk_14ba6f0::vf_58()
{
    if (m_4c1) {
        sub_04bc3c0(this, m_4c2);
        auto* layer = sub_09fad80(sub_07dcc00(m_pOwner));
        float phase = sub_09fbd30(layer)->sub_09e2e50();
        U32 state = sub_09cd890(layer);
        bool release;
        if (state == 0x26208d56) {
            release = phase >= 0.1f;
        } else {
            const bool isSecondState = state == 0x439f09b0;
            release = phase >= 0.1f && isSecondState;
        }
        if (release) {
            sub_04be560(this, (phase - 0.1f) * sub_09fbd30(layer)->sub_09b6c90());
            m_4c1 = false;
            return;
        }
        auto* system = (Unk_AttachSystem*)sub_07e05f0(m_pOwner);
        void* inv = UNK_AT(void*, m_pOwner, 0x1088);
        U32 point = UNK_VCALL(int, inv, 0x2a0)(inv) == 1 ? 0x61a48e01 : 0xe446a2ce;
        U8 index = FindPointIndexById(system, point);
        Locator loc = GetLocator(sub_07e05f0(m_pOwner), index);
        if (!m_4c4) {
            switch (state) {
            case 0x26208d56:
            case 0x439f09b0:
            case 0x80db408f:
            case 0x7794ca53:
                if (!sub_04bf4f0(this, &loc, false)) {
                    m_4c1 = false;
                    return;
                }
                break;
            }
        }
        if (Process* p = Unk_ProcessFromHandle(m_550, m_558))
            ((NdLocatableObject*)p)->sub_07cdd90(loc);
        *(Locator*)m_560 = loc;
    } else if (m_4c5 && !m_4c4) {
        Locator unused;
        sub_04bf4f0(this, &unused, true);
        m_550 = nullptr;
        m_558 = 0;
        m_4c5 = false;
    }
}



// Inferred from spawn parameter stores at 0x4bd5e0..0x4bd7b9.
struct ThrowSpawnArgs {
    U8 flag, pad[15];
    BoundFrame initial;
    U8 params[0x30];
    BoundFrame frame;
    U8 extra[16];
    BoundFrame other;
    U32 setId, itemId, data[2];
    U16 flags;
    U8 enabled, pad183;
    U32 values[4];
    float scale;
    I32 tracker;
    U32 region;
    U8 tail;

    ThrowSpawnArgs() : flag(0), initial(Unk_Vec4(_mm_setzero_ps()), Unk_Binding()),
        extra{}, setId(0), itemId(0), data{}, flags(0), enabled(0),
        values{}, scale(1.f), tracker(-1), region(0), tail(0)
    {
        __builtin_memset(params, 0, 0x1c);
        __builtin_memset(params + 0x20, 0, 9);
    }
};
static_assert(offsetof(ThrowSpawnArgs, setId) == 0x170, "spawn set id");
static_assert(offsetof(ThrowSpawnArgs, region) == 0x19c, "region");

// @func 0x004bd4d0
void SpawnThrowObject(Unk_14ba6f0* self, Locator* loc, bool alt)
{
    auto* owner = self->m_pOwner;
    void* item = UNK_VCALL(void*, owner, 0x718)(owner);
    if (!item || Unk_ProcessFromHandle(self->m_550, self->m_558) || sub_06c11b0(item) != 5)
        return;
    owner = self->m_pOwner;
    U32 region = 0;
    if (void* data = UNK_AT(void*, owner, 0xa0))
        region = UNK_AT(U32, data, 0x74);
    else if (auto* mesh = sub_08991b0((const NavPolyHandle*)((U8*)owner + 0x6b8)))
        region = UNK_AT(U32, mesh, 0x30);

    ThrowSpawnArgs args;
    args.initial = BoundFrame(*loc, self->m_pOwner->sub_07cdf80());
    owner = self->m_pOwner;
    UNK_AT(Unk_ProcessHandleRec*, args.params, 0x10) = owner ? owner->m_pHandle : nullptr;
    UNK_AT(U32, args.params, 0x18) = owner ? owner->field_8c : 0;
    args.itemId = sub_06c0f30(item);
    args.region = region;
    if (const U8* sets = sub_06c10f0(item)) {
        U32 alternate = alt ? UNK_AT(const U32, sets, 12) : 0;
        args.setId = alternate ? alternate : UNK_AT(const U32, sets, 0);
    }
    if (g_15dee08[0x32]) {
        if (auto* t = sub_03f4800(g_15d5d40, self->m_pOwner)) {
            args.tracker = UNK_VCALL(I32, t, 0)(t);
            args.params[0x26] = UNK_AT(U8, t, 0xabe);
        }
    }
    const void* set = LookupPointer(args.setId);
    RECON_ASSERT(set, "pBulletSet", "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-throw-object.cpp",
                 "SpawnThrowObject", 486);
    bool special = UNK_AT(const U32, set, 0) == 13;
    if (special)
        args.scale = UNK_AT(const float, set, 0xa4);
    Unk_SpawnInfo_14ed1f0 info(U32(special ? 0xc7730e56 : 0x7d517dd5));
    info.field_20 = loc;
    info.field_28 = &args;
    info.field_10 = g_1769bb0.field_f8;
    Process* p = sub_0a80bb0(&info, nullptr);
    self->m_550 = p ? p->m_pHandle : nullptr;
    self->m_558 = p ? p->field_8c : 0;
    SendThrowEvent(self->m_550, self->m_558, 0xf57ba7ff);
}



static void QueueThrowMoves(Unk_14ba6f0* c, bool alt, bool flip)
{
    Locator to = (alt ? c->m_4f0 : c->m_3a0.m_000).GetLocatorWs();
    Locator from = c->m_pOwner->m_boundFrame.GetLocatorWs();
    __m128 d = _mm_blend_ps(to.m_pos.m - from.m_pos.m, _mm_setzero_ps(), 10);
    __m128 fallback = _mm_setr_ps(0,0,1,0);
    if (!alt) {
        Locator current = c->m_pOwner->m_boundFrame.GetLocatorWs();
        const float* q = (const float*)&current.m_rot;
        float x = q[0]*q[2] + q[3]*q[1], y = q[1]*q[2] - q[3]*q[0];
        float z = q[0]*q[0] + q[1]*q[1];
        fallback = _mm_setr_ps(x+x, y+y, 1-(z+z), y+y);
    }
    Unk_Vec4 dir(UnkV_NormalizeOr(d, UnkV_Dot3(d,d), fallback));
    BoundFrame ref(c->m_pOwner->m_boundFrame);
    ref.sub_0a7c0a0(sub_0c6e0b0(dir));
    U32 id = 0x7794ca53;
    if (!alt) {
        void* item = UNK_VCALL(void*, c->m_pOwner, 0x718)(c->m_pOwner);
        id = item && UNK_AT(const U32, sub_06bfbf0(item), 0x10) != 0x105e4415 ? 0x086192f1 : 0x80db408f;
    }
    auto track = sub_0588dc0(c->m_pOwner, id, nullptr, nullptr);
    if (auto* clip = UNK_AT(const Unk_9f99e0_Entry*, &track, 16)) {
        U32 skel = UNK_VCALL(U32, c->m_pOwner, 0x2c0, int)(c->m_pOwner, 0);
        Locator start = ref.GetLocatorWs(), out;
        if (sub_09dce40(skel, clip, &start, &out, flip, 0.f))
            ref.SetLocatorWs(out);
    }
    Unk_476f30* motion = nullptr;
    if (alt)
        c->sub_07f4e80(0, true);
    else if (!Unk_ProcessFromHandle(c->m_3a0.m_100) || !c->m_3a0.m_110)
        motion = &c->m_3a0;
    c->CreateAction(0);
    void* mem = operator new(0x48);
    auto* update = new Unk_14b8da8(id, &ref, .2f, .2f, 0, false, false);
    *(void***)update = vt_014b9218 + 2;
    auto* move = (Unk_CommonMove*)operator new(0x18);
    sub_0499d40(move);
    *(void***)move = vt_014bd8a0 + 2;
    UNK_AT(Unk_476f30*, move, 16) = motion;
    auto* action = new (mem) Unk_CommonAction(move, new Unk_14b8ce8(id), update);
    *(void***)action = vt_014b4f38 + 2;
    c->sub_07f4cd0(0, action);
    if (alt)
        c->m_4c2 = true;
    c->CreateAction(1);
    mem = operator new(0x48);
    move = (Unk_CommonMove*)operator new(0x10);
    sub_0499d40(move);
    auto* finish = new Unk_14b8d10(alt ? 0x26208d56 : 0x439f09b0, .6f);
    action = new (mem) Unk_CommonAction(move, finish, nullptr);
    *(void***)action = vt_014b4fa8 + 2;
    c->sub_07f4cd0(0, action);
    if (!alt)
        c->m_4c2 = false;
    c->m_4c5 = false;
}

static void NotifyThrowTarget(Unk_14ba6f0* c)
{
    auto& src = UNK_AT(Unk_ProcessHandle, c, 0x360);
    auto& dst = UNK_AT(Unk_ProcessHandle, c, 0x340);
    auto refresh = [&]() {
        auto* p = Unk_ProcessFromHandle(src);
        dst.m_pRec = p ? p->m_pHandle : nullptr;
        dst.m_id = p ? p->field_8c : 0;
    };
    refresh();
    Process* p;
    if (!dst.m_pRec || !dst.m_id || !(p = dst.m_pRec->m_pProcess) || p->field_8c != dst.m_id)
        return;
    refresh();
    p = Unk_ProcessFromHandle(dst);
    Unk_BoxedValue result, args[4] = {};
    args[0].m_type = 10;
    sub_0becb40((void**)&args[0].m_value, (U8*)c + 0x4d0);
    sub_0a71ca0(&result, nullptr, 0, 0x85a2b0cf, p ? p->m_pHandle : nullptr,
                p ? p->field_8c : 0, args, args+1, args+2, args+3);
}

// Q14: `alt` is a template argument so that each caller gets its own copy of the body, as the
// originals do (0x4baa20 and 0x4bb360 each hold the full body).
template<bool alt>
static bool StartThrow(Unk_14ba6f0* c)
{
    if (alt)
        g_15f3d20 = 0;
    sub_04bc3c0(c, alt);
    if (alt)
        g_15f3d20 = 0;
    if (!c->m_4c3 || (!alt && c->m_4c0))
        return false;
    auto* pad = (Unk_PlayerJoypad*)((U8*)c->m_pOwner + 0x1cb0);
    if (!sub_07be4e0(pad, g_15f5110[0x154] ? 0xb511b85 : 0xd11e5c06, false))
        return false;
    auto inventory = [&]() { return UNK_AT(void*, c->m_pOwner, 0x1088); };
    auto held = [&]() { return UNK_VCALL(void*, c->m_pOwner, 0x718)(c->m_pOwner); };
    void* item = alt ? nullptr : held();
    if ((alt || (item && UNK_AT(const U32, sub_06bfbf0(item), 16) != 0x105e4415))
        && sub_0473060((U8*)c->m_pOwner + 0x2528)
        && UNK_AT(float, c->m_pOwner, 0x28b4) < (alt ? 1.35f : 1.f))
        return false;
    bool flip = false;
    void* inv = inventory();
    if (alt)
        UNK_VCALL(void, inv, 0x460)(inv);
    else {
        UNK_VCALL(void, inv, 0x388, float)(inv, 0.f);
        inv = inventory();
        auto select = UNK_VCALL(void, inv, 0x178, U32);
        select(inv, UNK_VCALL(U32, inv, 0x98)(inv));
        inv = inventory();
        flip = UNK_VCALL(int, inv, 0x2a8)(inv) == 0;
        void* obj = UNK_AT(void*, c->m_pOwner, 0x10a8);
        UNK_VCALL(void, obj, 0x40, bool)(obj, flip);
        c->m_3a0.sub_0477110();
    }
    QueueThrowMoves(c, alt, flip);
    auto* sys = (Unk_AttachSystem*)sub_07e05f0(c->m_pOwner);
    inv = inventory();
    U32 point = UNK_VCALL(int, inv, 0x2a0)(inv) == 1 ? 0x61a48e01 : 0xe446a2ce;
    U8 idx = FindPointIndexById(sys, point);
    Locator loc = GetLocator(sub_07e05f0(c->m_pOwner), idx);
    __builtin_memcpy(c->m_560, &loc, sizeof(loc));
    sub_0937230((Unk_CastJob*)&c->m_580);
    SpawnThrowObject(c, (Locator*)c->m_560, !alt);
    UNK_VCALL(void, c->m_pOwner, 0xb00)(c->m_pOwner);
    if (void* current = held())
        sub_04f4e00(g_15eed78, 1, alt ? 0xb0c9b88c : 0x34bfb6d4, sub_06c0f30(current));
    if (alt)
        NotifyThrowTarget(c);
    if (auto* p = Unk_ProcessFromHandle(c->m_550, c->m_558)) {
        Unk_BoxedValue a = {UNK_AT(U32,p,0xa8),0,3};
        Unk_BoxedValue b = {UNK_AT(U32,c->m_pOwner,0x27d4),0,3}, d = {}, e = {};
        sub_0777390(&g_1642b90, 0x9b2d36c3, &a, &b, &d, &e);
    }
    return true;
}

// @func 0x004baa20
bool Unk_14ba6f0::vf_40() { return StartThrow<false>(this); }

// @func 0x004bb360
bool Unk_14ba6f0::vf_48() { return StartThrow<true>(this); }



static __m128 ThrowForward(const Unk_Vec4& rot)
{
    const float* q = (const float*)&rot;
    float x = q[0]*q[2] + q[3]*q[1], y = q[1]*q[2] - q[3]*q[0];
    float z = q[0]*q[0] + q[1]*q[1];
    return _mm_setr_ps(x+x, y+y, 1-(z+z), y+y);
}

static bool SameThrowTarget(Unk_14ba6f0* c)
{
    auto& h = c->m_3a0.m_100;
    if (!Unk_ProcessFromHandle(h))
        return false;
    auto& src = UNK_AT(Unk_ProcessHandle, c, 0x360);
    auto& dst = UNK_AT(Unk_ProcessHandle, c, 0x340);
    Process* p = Unk_ProcessFromHandle(src);
    dst.m_pRec = p ? p->m_pHandle : nullptr;
    dst.m_id = p ? p->field_8c : 0;
    Process* target = Unk_ProcessFromHandle(dst);
    return target == Unk_ProcessFromHandle(h);
}

static void CastThrowSegment(Unk_14ba6f0* c, Unk_Vec4 dir, Unk_Vec4 start, const Unk_Vec4& end)
{
    __m128 plane = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m - dir.m * _mm_set1_ps(.3f);
    __m128 limit = UnkV_Dot3(plane, dir.m);
    __m128 farD = UnkV_Dot3(end.m, dir.m);
    if (UnkV_AllTrue(_mm_cmple_ps(farD, limit)))
        return;
    __m128 nearD = UnkV_Dot3(start.m, dir.m);
    if (!UnkV_AllTrue(_mm_cmple_ps(limit, nearD)))
        start.m += (end.m - start.m) * ((limit-nearD) * UnkV_RecipNR(farD-nearD));
    auto* job = (Unk_CastJob*)&c->m_580;
    sub_0936fc0(job, 1, 1, 0, 7, nullptr, 0);
    sub_0937240(job, 0, &start, &end);
    sub_09372b0(job, 0, .05f);
    Unk_ProcessHandle ignore = {};
    sub_09373f0(job, 0, 0x10001a, 0x4000000, &ignore);
    sub_09370e0(job, "", 0, "", 0);
}

static void QueueThrowProbe(Unk_14ba6f0* c, Unk_Vec4 dir, U32 anim, U32 settings)
{
    Unk_Vec4 start;
    c->m_arc.sub_050d7a0(c->m_pOwner, anim, settings, &dir, &start, &c->m_720, 0.f);
    CastThrowSegment(c, dir, start, UNK_AT(Unk_Vec4, c, 0x4d0));
}

static void SetThrowParticle(Unk_14ba6f0* c)
{
    Unk_ParticleRef ref = UNK_AT(Unk_ParticleRef, c, 0x130);
    if (!ref.m_p || !ref.m_gen || !UNK_AT(void*,ref.m_p,0)
        || UNK_AT(U32,UNK_AT(void*,ref.m_p,0),0) != ref.m_gen)
        return;
    Unk_ProcessHandle h = {};
    if (auto* p = c->m_pOwner) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    int level = g_151dbf8.sub_038d710(0x4e366c76, h, 0, nullptr);
    const void* table = LookupPointer(g_15dee08[0x32] ? 0xde531ac2 : 0x54fb873e);
    Unk_PartEffectParam param;
    param.m_type = 2;
    param.m_id = 0xa5fe6e5e;
    param.m_value = table && level < UNK_AT(const int, table, 0)
                    ? UNK_AT(const float*, table, 8)[level] : 1.f;
    sub_08ce360(g_16970f0, &ref, &param, 1);
}

// @func 0x004bc3c0
void sub_04bc3c0(Unk_14ba6f0* c, bool alt)
{
    auto& arc = c->m_arc;
    void* item = UNK_VCALL(void*, c->m_pOwner, 0x718)(c->m_pOwner);
    bool allowed = false;
    if (item && ((ProcessWeaponBase*)item)->sub_06c14d0()) {
        auto* inv = UNK_AT(void*, c->m_pOwner, 0x1088);
        allowed = UNK_VCALL(bool, inv, 0x1c8)(inv);
    }
    if (!item || (!allowed && !c->m_4c1)) {
        arc.sub_050d6f0();
        c->m_4c3 = false;
        return;
    }
    auto* fx = UNK_AT(const Unk_ThrowArcFx*, sub_06bfbf0(item), 0x38);
    const U8* config = sub_06c10f0(item);
    auto& cache = g_160f960;
    auto& end = UNK_AT(Unk_Vec4, c, 0x4d0);
    auto copy = [&]() {
        end = cache.m_00;
        UNK_AT(Unk_Vec4, c, 0x4e0) = cache.m_20;
        c->m_4c3 = cache.m_80;
    };
    auto* job = (Unk_CastJob*)&c->m_580;
    auto hit = [&]() {
        ((ICollCastJob*)job)->sub_0927f80();
        return sub_0937210(job) && sub_0937810(job, 0, 0);
    };
    if (alt) {
        if (!c->vf_88() || c->m_4c1)
            return;
        arc.sub_050dac0(c->m_pOwner, false, UNK_AT(const U32, config, 0x24), fx, true, &c->m_4f0);
        if (UNK_AT(const U32, sub_06bfbf0(item), 0x10) == 0xb2a7bceb)
            SetThrowParticle(c);
        c->m_4c2 = true;
        copy();
        c->m_4c0 = false;
        c->m_4c4 = true;
        if (hit()) {
            cache.m_80 = 0;
            auto* p = c->m_pOwner;
            auto v = sub_0937730(job, 0);
            auto pos = sub_0937a60(job, 0, 0);
            auto norm = sub_0937ab0(job, 0, 0);
            arc.sub_050ed20(p, &v, &pos, (float*)&norm, UNK_AT(const U32,fx,0));
            c->m_4c4 = false;
        }
        Locator cam = sub_074a020(UNK_AT(I32, c->m_pOwner, 0x27d4));
        __m128 flat = _mm_blend_ps(ThrowForward(cam.m_rot), _mm_setzero_ps(), 10);
        __m128 fallback = ThrowForward(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot);
        QueueThrowProbe(c, UnkV_NormalizeOr(flat, UnkV_Dot3(flat,flat), fallback),
                        0x26208d56, UNK_AT(const U32,config,0x24));
        return;
    }
    auto& motion = c->m_3a0;
    if (!c->m_4c1 || !Unk_ProcessFromHandle(motion.m_100))
        sub_04bd900(c);
    c->m_4c2 = false;
    c->m_4c3 = true;
    c->m_4c0 = false;
    const float dist = UNK_AT(const float, config, 0x28);
    if (!(dist > 0)) {
        c->m_4c4 = false;
        return;
    }
    arc.sub_050e0d0(c->m_pOwner, false, fx, false, &c->m_4f0);
    copy();
    if (!SameThrowTarget(c)) {
        __m128 delta = end.m - c->m_4f0.GetLocatorWs().m_pos.m;
        c->m_4c0 = dist > _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(delta,delta)));
    }
    cache.m_80 = 0;
    motion.sub_0477110();
    __m128 diff = motion.m_000.GetLocatorWs().m_pos.m;
    diff -= c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m;
    diff = _mm_blend_ps(diff, _mm_setzero_ps(), 10);
    auto fallback = ThrowForward(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot);
    Unk_Vec4 dir(UnkV_NormalizeOr(diff,UnkV_Dot3(diff,diff),fallback)), start;
    Unk_Vec4 probeDir = dir;
    arc.sub_050d7a0(c->m_pOwner, 0x439f09b0, UNK_AT(const U32,config,0x24), &dir, &start, &c->m_720, .1f);
    if (!UNK_VCALL(bool,c->m_pOwner,0x668)(c->m_pOwner))
        start.m += dir.m * _mm_set1_ps(.5f);
    cache.m_10 = start;
    motion.sub_0477110();
    auto target = motion.m_000.GetLocatorWs().m_pos;
    Unk_Vec4 zero(_mm_setzero_ps());
    cache.m_30 = sub_02c1b50(&cache.m_10, &target, &zero, 0, 12.f);
    cache.m_9c = 0;
    arc.sub_050e9c0(0x17cada, g_15ea828.m_00, .05f, .1f, UNK_AT(const float,config,0x28) + 1.f);
    if (!c->m_4c1) {
        if (hit())
            c->m_4c0 = !SameThrowTarget(c);
        QueueThrowProbe(c, probeDir, 0x439f09b0, UNK_AT(const U32,config,0x24));
    }
    c->m_4c4 = true;
}



static Unk_Vec4 ThrowBodyCenter(const RigidBody* body, const Locator& parent, const Locator& local)
{
    Locator world(UnkQ_Rotate(parent.m_rot.m, local.m_pos.m) + parent.m_pos.m,
                  UnkQ_Mul(parent.m_rot.m, local.m_rot.m));
    return sub_0a6cc90(body, world);
}

// @func 0x004bf4f0
bool sub_04bf4f0(Unk_14ba6f0* c, Locator* next, bool pending)
{
    auto* job = (Unk_CastJob*)&c->m_580;
    ((ICollCastJob*)job)->sub_0927f80();
    auto* p = (ProjectileThrowable*)Unk_ProcessFromHandle(c->m_550,c->m_558);
    const auto& prev = UNK_AT(Locator, c, 0x560);
    auto bodyFor = [&]() -> const RigidBody* {
        auto* data = UNK_AT(void*,p,0x210);
        return data && UNK_AT(U32,data,0x10) ? UNK_AT(const RigidBody*,data,0x48) : nullptr;
    };
    Locator identity(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    if (sub_0937210(job) && sub_0937810(job,0,0)) {
        if (p) {
            auto pos = sub_0937a60(job,0,0);
            auto origin = sub_09376d0(job,0);
            auto velocity = sub_0937730(job,0);
            if (auto* body = bodyFor()) {
                auto local = sub_0907f10(body,identity);
                __m128 shift = prev.m_pos.m - ThrowBodyCenter(body,prev,local).m;
                pos.m += shift;
                origin.m += shift;
            }
            p->sub_07cdd90(Locator(origin.m,prev.m_rot.m));
            I32 time[2] = {};
            Unk_Vec4 offset(_mm_setzero_ps());
            p->sub_06bb6b0(nullptr,0,time,&offset);
            auto apply = UNK_VCALL(void,p,0x6b8,const Unk_Vec4*,int,float);
            void* item = UNK_VCALL(void*,c->m_pOwner,0x718)(c->m_pOwner);
            float scale = item && UNK_AT(const U32,sub_06bfbf0(item),0x10) != 0x105e4415 ? .1f : 2.f;
            velocity.m *= _mm_set1_ps(scale);
            apply(p,&velocity,0,0.f);
            if (!c->m_4c5)
                sub_04bfe40(c);
            auto normal = sub_0937ab0(job,0,0);
            U64 surface = sub_0937ba0(job,0,0);
            p->sub_06bb540(&pos,&normal,surface,sub_0937ae0(job,0,0));
            c->m_550 = nullptr;
            c->m_558 = 0;
            c->m_4c5 = false;
        }
        sub_0937230(job);
        return false;
    }
    if (p && !pending) {
        if (auto* body = bodyFor()) {
            auto local = sub_0907f10(body,identity);
            auto start = ThrowBodyCenter(body,prev,local);
            auto end = ThrowBodyCenter(body,*next,local);
            Locator cam = sub_074a020(UNK_AT(I32,c->m_pOwner,0x27d4));
            __m128 flat = _mm_blend_ps(ThrowForward(cam.m_rot),_mm_setzero_ps(),10);
            __m128 fallback = ThrowForward(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot);
            CastThrowSegment(c,UnkV_NormalizeOr(flat,UnkV_Dot3(flat,flat),fallback),start,end);
        }
    }
    return true;
}


// @func 0x004bd900 sym=_Z11sub_04bd900P11Unk_14ba6f0
bool sub_04bd900(Unk_14ba6f0* c)
{
    // Query limits duplicate the first float in the horizontal and vertical
    // angle fields. The job still contains the previous update's rays.
    const float* config = (const float*)LookupPointer(0x9f863ed1);
    Unk_TargetSearchLimits limits = {config[0], config[0], config[1], config[2], config[3]};
    auto* job = (Unk_CastJob*)c->m_650.m_job;
    auto manager = [c]() {
        return (Unk_TargetManager*)(g_1512a18 + UNK_AT(U32, c->m_pOwner, 0x27d4) * 0x43a0);
    };
    auto eligible = [](Process* p) {
        return p && UNK_VCALL(bool, p, 0x1d0)(p) &&
            (sub_04b93b0(p) || ThrowTypeTest(p) ||
             (UNK_VCALL(bool, g_156a488, 0x50)(g_156a488) && sub_07e3df0((NdGameObject*)p)));
    };
    auto distant = [c, &limits](const Unk_Vec4& pos) {
        __m128 d = c->m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m - pos.m;
        return UnkV_SafeSqrt(UnkV_Dot3(d, d))[0] > limits.m_08;
    };
    auto assign = [c](const Unk_476f30& src) {
        auto& dst = c->m_3a0;
        dst.m_000 = src.m_000;
        dst.m_060 = src.m_060;
        __builtin_memcpy(dst.pad_0c0, src.pad_0c0, 0x32);
        dst.m_110 = src.m_110;
        dst.m_100 = src.m_100;
        dst.m_114 = src.m_114;
    };

    Unk_Targetable* target = nullptr;
    if (sub_0935fa0(job)) {
        g_15ea830 = 0;
        sub_0927f80(job);
        for (U32 i = 0; i < job->m_numProbes; ++i) {
            if (!sub_0936800(job, i, 0))
                continue;
            auto hit = sub_0936bc0(job, i, 0);
            auto* p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid);
            if (p && manager()->sub_04b4ef0(p) && eligible(p)) {
                auto& h = g_15ea840[g_15ea830++];
                h.m_pRec = p->m_pHandle;
                h.m_id = p->field_8c;
            }
        }
        auto* mgr = manager();
        auto& h = c->m_3a0.m_100;
        Unk_Targetable* current = nullptr;
        if (Unk_ProcessFromHandle(h))
            current = (Unk_Targetable*)sub_07e27b0((NdGameObject*)Unk_ProcessFromHandle(h));
        target = mgr->sub_04b5ee0(false, false, true, current, &limits, false,
                                   [](NdGameObject* p) { return sub_04be400(p); });
    }
    if (target) {
        bool far = distant(target->m_spots[0].m_pos);
        assign(Unk_476f30Ex(target->m_spots[0], target->sub_07b0b00(), far));
    } else {
        U64 raw = 0;
        Unk_Vec4 pos = sub_0510ec0(UNK_AT(void*, c->m_pOwner, 0x1090), &raw);
        auto* point = reinterpret_cast<Unk_Targetable*>(raw);
        bool enemy = false;
        if (point && !sub_04b6d70(point->sub_07b0b00())) {
            auto* other = point->sub_07b0b00();
            enemy = g_1645f10.sub_07ce550(UNK_AT(U8, other, 0x178), UNK_AT(U8, c->m_pOwner, 0x178));
        }
        Locator loc(pos.m, _mm_setr_ps(0, 0, 0, 1));
        BoundFrame fixed(loc, c->m_pOwner->sub_07cdf80());
        assign(Unk_476f30Ex(fixed, distant(pos) || enemy));
    }

    auto* item = UNK_VCALL(Process*, c->m_pOwner, 0x718)(c->m_pOwner);
    if (!item || UNK_AT(const U32, sub_06bfbf0(item), 0x10) == 0x105e4415)
        return true;
    Unk_Targetable* candidates[32];
    U32 count = manager()->sub_04b7a70(candidates, 32, true, true);
    if (!count)
        return true;
    item = UNK_VCALL(Process*, c->m_pOwner, 0x718)(c->m_pOwner);
    auto* settings = sub_06c10f0(item);
    sub_0935c70(job, count < 8 ? count : 8, 1, 0, 7, nullptr, 0);
    Unk_ProcessHandle ignore{};
    if (c->m_pOwner) {
        ignore.m_pRec = c->m_pOwner->m_pHandle;
        ignore.m_id = c->m_pOwner->field_8c;
    }
    sub_0936160(job, 0x178afa, 0x4000000, &ignore);
    U32 n = 0;
    for (U32 i = 0; i < count && n < 8; ++i) {
        Process* p = candidates[i]->sub_07b0b00();
        if (!eligible(p))
            continue;
        // +0x258 returns a full Locator by hidden pointer. Only its position is used.
        Locator joint = UNK_VCALL(Locator, p, 0x258, U32)(p, 0x3664cf97);
        auto* player = c->m_pOwner;
        __m128 d = joint.m_pos.m - player->m_boundFrame.GetLocatorWs().m_pos.m;
        d = _mm_blend_ps(d, _mm_setzero_ps(), 10);
        __m128 q = player->m_boundFrame.GetLocatorWs().m_rot.m;
        float y = 2.f * (q[1] * q[2] - q[3] * q[0]);
        __m128 forward = _mm_setr_ps(2.f * (q[0] * q[2] + q[3] * q[1]), y,
                                    1.f - 2.f * (q[0] * q[0] + q[1] * q[1]), y);
        Unk_Vec4 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), forward);
        Unk_Vec4 start;
        c->m_arc.sub_050d7a0(c->m_pOwner, 0x439f09b0, UNK_AT(const U32, settings, 0x24),
                             &dir, &start, &c->m_720, .1f);
        if (!UNK_VCALL(bool, c->m_pOwner, 0x668)(c->m_pOwner))
            start.m += dir.m * _mm_set1_ps(.5f);
        sub_0935fd0(job, n++, &start, &joint.m_pos);
    }
    if (n)
        sub_0935e50(job, "", 0, "", n);
    else
        sub_0935fc0(job);
    return true; // AL = 1 on every exit (0x4be3e9).
}


static __m128 RandomThrowRotation(__m128 axis)
{
    float angle = (sub_0c6f700() * 6.f - 3.f) * 0.01745329252f * .5f;
    __m128 xyz = axis * _mm_set1_ps(sub_1085fb0(angle,0,0));
    __m128 q = _mm_blend_ps(xyz,_mm_set1_ps(sub_1085fb0(angle,1,0)),8);
    return q * UnkV_RsqrtNR(UnkV_Dot4(q,q));
}

static __m128 PerturbThrow(__m128 v)
{
    auto unitCross = [](__m128 a, __m128 b) {
        __m128 cross = _mm_permute_ps(a * _mm_permute_ps(b,9) - b * _mm_permute_ps(a,9),9);
        return cross * UnkV_RsqrtNR(UnkV_Dot3(cross,cross));
    };
    __m128 side = unitCross(_mm_setr_ps(0,1,0,0),v);
    __m128 up = unitCross(v,side);
    auto first = RandomThrowRotation(up);
    return UnkQ_Rotate(UnkQ_Mul(first,RandomThrowRotation(side)),v);
}

static void BindThrowTarget(Unk_14ba6f0* c, ProjectileThrowable* p)
{
    auto& motion = c->m_3a0;
    auto target = [&]() {
        return Unk_ProcessFromHandle(motion.m_100);
    };
    if (sub_0095ba0(target()))
        SendThrowEvent(g_164a9c8.m_pRec,g_164a9c8.m_id,0x1d6b5be4);
    if (!target())
        return;
    Unk_Vec4 offset(_mm_setzero_ps());
    I32 time[2] = {};
    Process* actor;
    if (UNK_VCALL(bool,g_156a488,0x50)(g_156a488)
            && !Unk_TypeRecordIsA(UNK_AT(void*,target(),0x38), &g_1645530)) {
        actor = target();
        auto base = ((NdLocatableObject*)target())->m_boundFrame.GetLocatorWs();
        motion.sub_0477110();
        offset.m = UnkQ_InvRotate(base.m_rot.m,motion.m_000.GetLocatorWs().m_pos.m - base.m_pos.m);
    } else {
        actor = target();
    }
    p->sub_06bb6b0(actor,0x3664cf97,time,&offset);
}

// @func 0x004be560
void sub_04be560(Unk_14ba6f0* c, float elapsed)
{
    auto held = [&]() { return UNK_VCALL(void*,c->m_pOwner,0x718)(c->m_pOwner); };
    void* item = held();
    if (!item)
        return;
    auto* p = (ProjectileThrowable*)Unk_ProcessFromHandle(c->m_550,c->m_558);
    if (!p)
        return;
    if (c->m_4c0) {
        sub_0a7f5b0(p);
    } else {
        FactEntry entries[16];
        FactDictionary facts = {entries,16,0};
        Unk_BoxedValue id = {sub_06c0f30(item),0,3};
        FactEntry entry(0x5b75de8f,id);
        sub_0007480(&facts,&entry);
        sub_0017270(g_1565d90,0xcb335755,c->m_pOwner,&facts,&g_16207d0,nullptr);

        BoundFrame frame;
        auto* sys = (Unk_AttachSystem*)sub_07e05f0(c->m_pOwner);
        void* inv = UNK_AT(void*,c->m_pOwner,0x1088);
        U32 point = UNK_VCALL(int,inv,0x2a0)(inv) == 1 ? 0x61a48e01 : 0xe446a2ce;
        U8 index = FindPointIndexById(sys,point);
        Locator next = GetLocator(sub_07e05f0(c->m_pOwner),index);
        const Locator& prev = UNK_AT(Locator,c,0x560);
        auto weight = [elapsed]() {
            float t = GetProcessDeltaTime() - elapsed;
            return _mm_set1_ps(t / GetProcessDeltaTime());
        };
        Unk_Vec4 pos(prev.m_pos.m + (next.m_pos.m - prev.m_pos.m) * weight());
        Unk_Vec4 rot = sub_0cd19b0(prev.m_rot,next.m_rot,Unk_Vec4(weight()));
        Unk_Vec4 velocity;
        if (c->m_4c2) {
            frame = c->m_4f0;
            velocity = UNK_AT(Unk_Vec4,c,0x4e0);
            pos = UNK_AT(Unk_Vec4,c,0x4d0);
        } else {
            void* current = held();
            if (!current || UNK_AT(const U32,sub_06bfbf0(current),16) == 0x105e4415) {
                auto dir = ThrowForward(c->m_pOwner->m_boundFrame.GetLocatorWs().m_rot);
                float scale = UNK_VCALL(bool,c->m_pOwner,0x668)(c->m_pOwner) ? .75f : 1.5f;
                velocity.m = dir * _mm_set1_ps(scale);
                void* data = UNK_AT(void*,p,0x210);
                if (data && UNK_AT(U32,data,16))
                    sub_0909570(UNK_AT(RigidBody*,data,0x48),1.f,2.5f);
            } else {
                if (c->m_4c4)
                    pos = UNK_AT(Unk_Vec4,c,0x4d0);
                auto& motion = c->m_3a0;
                motion.sub_0477110();
                frame = motion.m_000;
                motion.sub_0477110();
                auto dest = motion.m_000.GetLocatorWs().m_pos;
                Unk_Vec4 zero(_mm_setzero_ps());
                velocity = sub_02c1b50(&pos,&dest,&zero,0,12.f);
                if (motion.m_110)
                    velocity.m = PerturbThrow(velocity.m);
                BindThrowTarget(c,p);
            }
        }
        if (!c->m_4c4) {
            Locator predicted(pos.m,rot.m);
            if (!sub_04bf4f0(c,&predicted,false))
                return;
            c->m_4c5 = true;
        }
        auto offset = p->sub_06798b0(rot);
        p->sub_07cdd90(Locator(pos.m-offset.m,rot.m));
        UNK_VCALL(void,p,0x6b8,const Unk_Vec4*,int,float)(p,&velocity,0,elapsed);
        sub_04bfe40(c);
        if (c->m_4c5) {
            c->m_4c3 = false;
            return;
        }
        sub_0937230((Unk_CastJob*)&c->m_580);
    }
    c->m_550 = nullptr;
    c->m_558 = 0;
    c->m_4c3 = false;
}
