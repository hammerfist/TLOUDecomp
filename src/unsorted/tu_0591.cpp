// TU 591 (no source path; 0x5eb1d0..0x5eb9df, 12 functions).  Reconstruction by o55-gunk-3.
//
// Why the path is unknown: no __FILE__ string of its own (the only path string is the inlined
// '../../shared/src\ndlib/process/event.h' of SetResponse).  It sits between the path-less TUs 590
// and 592, after t1ps4/src/game/player/melee/melee-attack-rater.cpp (TU 589), in the
// player/melee directory run (TUs 575..596) [I].
//
// Contents: the Player state "Melee" (record g_15f8b48 registered as 'Player' / 'Melee',
// priority 4; state object Unk_PlayerMelee, 0x18 bytes, vtable 0x14c55a0) on the Player state
// base of unk/game-player.h.  Vtable (19 slots): D1 0x5eb210, D0 0x5eb220, OnEvent 0x5eb240,
// Enter 0x5eb410, Exit 0x5eb680, Update 0x5eb750, Relocate 0xa7d4d0, +0x38 0x439c20, +0x40
// 0x5eb900, +0x48 0x5eb920, +0x50..+0x88 the base's, +0x90 0x5eb950.  The player's objects at
// +0x1170 (melee [I]), +0x1088, +0x10e8, +0x1190 and +0x2528 (move mode, player-move-mode.cpp)
// are reached through their vtables; slot roles UNRESOLVED.
//
// Names with evidence: Player / Melee (state registration strings; the DB names of 0x5eb1d0,
// 0x5eb210 and 0x5eb220 come from them), SetResponse (inlined event.h assert).  Everything else
// keeps placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_BoxedValue, Unk_ProcessFromHandle, sub_0a71ca0, ...
#include "unk/game-object.h"      // NdGameObject, Character, Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0
#include "unk/bound-frame.h"      // BoundFrame
#include "unk/script.h"           // LookupPointer
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/startup.h"          // sub_0c84610 (MsgSetThreadChannel)
#include "unk/game-net.h"         // g_15dee08, g_15d5d40, sub_03f4800, sub_05ed970, sub_05ed9f0, sub_041c2f0
#include "unk/game-player.h"      // Unk_PlayerStateBase, sub_05d51c0, sub_05d51e0, move mode, g_15f8988

void* operator new(size_t size);

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

#define EVENT_H_FILE "../../shared/src\\ndlib/process/event.h"

class Unk_PlayerMelee : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerMelee();
    virtual void OnEvent(Unk_Event* pEvent);   // +0x10
    virtual void Enter();                      // +0x18
    virtual void Exit();                       // +0x20
    virtual void Update();                     // +0x28
    virtual void vf_40();                      // +0x40
    virtual void vf_48();                      // +0x48
    virtual bool vf_90();                      // +0x90
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Written 0 by the registration before the record (mov to an internal address [V 0x5eb9a2]); no
// other reference in the image.  Type and role UNRESOLVED.
static struct Unk_15f8b40 { U32 m_value; Unk_15f8b40() : m_value(0) {} } g_15f8b40;

Unk_StateRecord g_15f8b48;

// @func 0x005eb1d0 sym=_ZN15Unk_PlayerMelee12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerMelee::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerMelee* s = new Unk_PlayerMelee;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x005eb200
bool sub_05eb200(Process* p)
{
    return sub_0a802a0(p, &g_15f8b48);
}

// @func 0x005eb210 sym=_ZN15Unk_PlayerMeleeD1Ev
Unk_PlayerMelee::~Unk_PlayerMelee()
{
}

// @func 0x005eb220 sym=_ZN15Unk_PlayerMeleeD0Ev

// @func 0x005eb240
// 0x1614c3fb: responds true.  0xf781b021: responds with the negated bool +0xce of the move mode's
// sub_0472b10 record.  0xb56f7ee9: looks up the melee action's opponent (result unused), then
// sets a Point response, which SetResponse rejects with an assert.  Everything else goes to the
// Player state base.  Roles [I].
void Unk_PlayerMelee::OnEvent(Unk_Event* pEvent)
{
    Process* pPlayer = m_pOwner;
    switch (pEvent->m_message) {
    case 0xb56f7ee9: {
        void* pAction = UNK_VCALL(void*, pPlayer, 0x7f8)(pPlayer);
        if (pAction == NULL)
            break;
        if ((Process*)sub_05d51c0(pAction) == pPlayer) {
            // UNRESOLVED: the opponent (second character, else the action's handle at +0x248) is
            // looked up and not used [V 0x5eb2b1..0x5eb389].
            Process* pOpponent = sub_05d51e0(pAction)
                                     ? (Process*)sub_05d51e0(pAction)
                                     : Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandleRec*, pAction, 0x248),
                                                             UNK_AT(U32, pAction, 0x250));
            (void)pOpponent;
        }
        Unk_Vec4 point = UNK_VCALL(Locator, pPlayer, 0x258, StringId32)(pPlayer, 0x3664cf97).m_pos;
        (void)point;
        // Inlined Event::SetResponse for a Point: always fails (the response is not written).
        RECON_ASSERTF(false, "false", EVENT_H_FILE, "SetResponse", 0xe2,
                      "rvalues of Points are not valid for event return values");
        return;
    }
    case 0xf781b021: {
        const uint8_t* pRec = sub_0472b10((U8*)pPlayer + 0x2528);
        // Only the low byte and the type are meaningful; bytes 1..11 are copied from an
        // uninitialised temporary in the original [V].
        *(U8*)&pEvent->m_response.m_value = !*(const bool*)(pRec + 0xce);
        pEvent->m_response.m_type = 1;
        return;
    }
    case 0x1614c3fb:
        *(U8*)&pEvent->m_response.m_value = true;
        pEvent->m_response.m_type = 1;
        return;
    }
    Unk_PlayerStateBase::OnEvent(pEvent);
}

// @func 0x005eb410
// Move mode: sub_0473160(false, false), mode from sub_0472860; when the player's melee action
// (slot +0x7f8) is its own and has no second character, event 0xeba93db to the process of the
// action's handle (+0x248); then the move mode's two setters off and five player fields reset.
void Unk_PlayerMelee::Enter()
{
    Process* pPlayer = m_pOwner;
    void* pMoveMode = (U8*)pPlayer + 0x2528;
    sub_0473160(pMoveMode, false, false);
    sub_04724c0(pMoveMode, sub_0472860((U8*)m_pOwner + 0x2528));

    void* pAction = UNK_VCALL(void*, pPlayer, 0x7f8)(pPlayer);
    if (pAction != NULL && (Process*)sub_05d51c0(pAction) == pPlayer && sub_05d51e0(pAction) == NULL) {
        if (Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandleRec*, pAction, 0x248), UNK_AT(U32, pAction, 0x250))) {
            Process* pTarget = Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandleRec*, pAction, 0x248),
                                                     UNK_AT(U32, pAction, 0x250));
            Unk_ProcessHandleRec* targetRec = NULL;
            U32 targetPid = 0;
            if (pTarget) {
                targetRec = pTarget->m_pHandle;
                targetPid = pTarget->field_8c;
            }
            Unk_BoxedValue ret, p0, p1, p2, p3;
            p0.m_value = 0;
            p0.m_type = 0;
            p1.m_value = 0;
            p1.m_type = 0;
            p2.m_value = 0;
            p2.m_type = 0;
            p3.m_value = 0;
            p3.m_type = 0;
            sub_0a71ca0(&ret, NULL, 0, 0xeba93db, targetRec, targetPid, &p0, &p1, &p2, &p3);
        }
    }

    sub_04730b0(pMoveMode, false);
    sub_04740f0(pMoveMode, false);
    UNK_AT(U32, pPlayer, 0x2790) = 0;
    UNK_AT(I32, pPlayer, 0x27a4) = -3;
    UNK_AT(I32, pPlayer, 0x2798) = -3;
    UNK_AT(U32, pPlayer, 0x27a8) = 0;
    UNK_AT(U32, pPlayer, 0x279c) = 0;
}

// @func 0x005eb680
// Nothing when the pending state is 0xbc9990a7.  Unless the pending state is 0x4f875693 and one
// of +0x10e8 slot +0xf0, sub_05ed970 or sub_05ed9f0 holds: slots +0xe0 / +0x220 of +0x1170 and
// +0x3c0 of +0x1088.  In network games, the player's tracker gets sub_041c2f0(0) when its +0x6c0
// is set.
void Unk_PlayerMelee::Exit()
{
    Process* pPlayer = m_pOwner;
    if (sub_0a7f1e0(pPlayer, 0xbc9990a7))
        return;
    if (!sub_0a7f1e0(pPlayer, 0x4f875693) ||
        !(UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x10e8), 0xf0)(UNK_AT(void*, pPlayer, 0x10e8)) ||
          sub_05ed970(pPlayer) || sub_05ed9f0(pPlayer))) {
        UNK_VCALL(void, UNK_AT(void*, pPlayer, 0x1170), 0xe0)(UNK_AT(void*, pPlayer, 0x1170));
        UNK_VCALL(void, UNK_AT(void*, pPlayer, 0x1088), 0x3c0)(UNK_AT(void*, pPlayer, 0x1088));
        UNK_VCALL(void, UNK_AT(void*, pPlayer, 0x1170), 0x220)(UNK_AT(void*, pPlayer, 0x1170));
    }
    if (Unk_NetIsNetGame()) {
        Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, pPlayer);
        if (pTracker != NULL && UNK_AT(U32, pTracker, 0x6c0) != 0) {
            // Q14: Align the local to match its stack slot.
            alignas(8) int32_t zero = 0;
            sub_041c2f0(pTracker, &zero);
        }
    }
}

// @func 0x005eb750
// Character mode 8, player +0x1018 = 0x80; then by the +0x1170 object's slots: +0xe8 -> player
// slot +0xa60; (+0x240 and +0x68(0x8c55e11f)) or (+0xa0 and +0xf0) -> player slot +0xa90;
// otherwise +0x1190 slot +0xc0(1), a "Buddy Assist" message when +0x238 holds, and player slot
// +0xac0 without a melee action or pending state.  Each path ends in the common update
// sub_054ca70.  Roles [I].
void Unk_PlayerMelee::Update()
{
    Process* pPlayer = m_pOwner;
    sub_07bec40((Character*)pPlayer, 8);
    UNK_AT(U16, pPlayer, 0x1018) = 0x80;
    bool b = UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0x118)(UNK_AT(void*, pPlayer, 0x1170));
    if (g_15f8988[0x2d] && b)
        ((NdGameObject*)pPlayer)->m_boundFrame.GetLocatorWs();   // result unused [V 0x5eb7a8]

    if (UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0xe8)(UNK_AT(void*, pPlayer, 0x1170))) {
        sub_054ca70(this);
        UNK_VCALL(void, pPlayer, 0xa60)(pPlayer);
        return;
    }
    if (UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0x178)(UNK_AT(void*, pPlayer, 0x1170))) {
        void* p1170 = UNK_AT(void*, pPlayer, 0x1170);
        UNK_VCALL(void, p1170, 0x1f0, float)(p1170, *(const float*)LookupPointer(0xa084d0d1));
    }
    if ((UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0x240)(UNK_AT(void*, pPlayer, 0x1170)) &&
         UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0x68, StringId32)(UNK_AT(void*, pPlayer, 0x1170),
                                                                          0x8c55e11f)) ||
        (UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0xa0)(UNK_AT(void*, pPlayer, 0x1170)) &&
         UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0xf0)(UNK_AT(void*, pPlayer, 0x1170)))) {
        sub_054ca70(this);
        UNK_VCALL(void, pPlayer, 0xa90)(pPlayer);
        return;
    }
    UNK_VCALL(void, UNK_AT(void*, pPlayer, 0x1190), 0xc0, int32_t)(UNK_AT(void*, pPlayer, 0x1190), 1);
    if (UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1170), 0x238)(UNK_AT(void*, pPlayer, 0x1170))) {
        sub_0c84610(2);
        sub_0c84640("Buddy Assist active\n");
    }
    if (UNK_VCALL(void*, pPlayer, 0x7f8)(pPlayer) == NULL && !sub_0a7de90(pPlayer))
        UNK_VCALL(void, pPlayer, 0xac0)(pPlayer);
    sub_054ca70(this);
}

// @func 0x005eb900
// Slot +0x88 of the player's +0x1170 object.
void Unk_PlayerMelee::vf_40()
{
    void* p1170 = UNK_AT(void*, m_pOwner, 0x1170);
    UNK_VCALL(void, p1170, 0x88)(p1170);
}

// @func 0x005eb920
// With a pending state change, whether it is 0xbc9990a7 (result unused).
void Unk_PlayerMelee::vf_48()
{
    Process* pPlayer = m_pOwner;
    if (sub_0a7de90(pPlayer))
        sub_0a7f1e0(pPlayer, 0xbc9990a7);
}

// @func 0x005eb950
// Neither player slot +0x6c0 nor +0x6c8 holds.
bool Unk_PlayerMelee::vf_90()
{
    if (UNK_VCALL(bool, m_pOwner, 0x6c0)(m_pOwner))
        return false;
    return !UNK_VCALL(bool, m_pOwner, 0x6c8)(m_pOwner);
}

// @func 0x005eb990 sym=_GLOBAL__sub_I_tu_0591.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15f8b48, "Player", "Melee", Unk_PlayerMelee::StateFactory, StringToStringId("Melee", true), 4);
}
static struct Unk_Init591 { Unk_Init591() { RegisterStates(); } } s_init591;
