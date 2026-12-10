// Player game-code declarations used across TUs in t1ps4/src/game/player/.
// NOT an original header. Owner: codex-third.
// Evidence tags: [V] offsets and call flow from disassembly; [I] role descriptions.
#ifndef UNK_GAME_PLAYER_H
#define UNK_GAME_PLAYER_H

#include <stdint.h>

// TU 516 player-stat-manager.cpp. The common/audio TU 10 setup tail-calls this function with the
// state object at 0x15eed78. It reads through offset +0x1610 [V 0x4f9690].
extern uint8_t g_0015eed78[];
void sub_04f9690(void *pState); // 0x4f9690

// ---------------------------------------------------------------------------
// Appended by o55-gply-1 for player/bow-aim-control.cpp (TU 527).
// ---------------------------------------------------------------------------
#include "unk/process-handle.h"   // Unk_ProcessHandle

// throw-arc.cpp (TU 521, not reconstructed): the throw arc object embedded at +0x10 of the bow
// aim control (0x270 bytes: the control's next member is at +0x280).  Members [V] from
// bow-aim-control.cpp only; offsets relative to the arc.
struct Unk_ThrowArcResult   // 0x58 bytes, copied as a whole [V 0x51dbbf..0x51dbf0]
{
    uint8_t           pad_00[0x28];
    float             m_28;   // +0x28 [V 0x51dbfa] < 0: no valid arc [I]
    uint8_t           pad_2c[0x14];
    Unk_ProcessHandle m_40;   // +0x40 [V 0x51dbb2] refreshed from Unk_ThrowArc::m_230 before the copy
    uint8_t           pad_50[8];
};
struct Unk_ThrowArc
{
    Unk_ThrowArc();       // 0x50d560
    void sub_050d6f0();   // 0x50d6f0 reset [I]

    uint8_t            pad_000[0x1d0];
    Unk_ThrowArcResult m_1d0;   // +0x1d0 [V]
    uint8_t            pad_228[8];
    Unk_ProcessHandle  m_230;   // +0x230 [V 0x51db1b]
    uint8_t            pad_240[0x30];
};

// weapon.cpp area (TU 684, not reconstructed): upgrade multiplier 'draw-speed-mult' of a
// weapon (string in the function), 1.0 when not upgraded [I].  [V 0x6c5a20]
float sub_06c5a20(void* pWeapon);   // 0x6c5a20
// TU 394: in network games, byte +0x34cc of *g_156a488, else false.  [V 0x37cd90]
bool  sub_037cd90();                // 0x37cd90

// Player-game globals of unknown owner.  g_15f5110: byte +0x39 [V 0x51d1bc], byte +0x154
// [V 0x51c9b3] (selects the joypad command path), handle +0x218 / attach id +0x228 [V 0x51d4fb].
extern uint8_t g_15f5110[];
// g_160f960: +0x10 and +0x30 vectors written by 0x51d470 and summed by 0x51d0fc.  [V]
struct Unk_160f960
{
    Unk_Vec4 m_00;
    Unk_Vec4 m_10;   // +0x10 [V]
    Unk_Vec4 m_20;
    Unk_Vec4 m_30;   // +0x30 [V]
};
extern Unk_160f960 g_160f960;

// TU 457 cover-ap-tracker.cpp (not reconstructed).  Appended by o55-gagt-3 for npc-follow.cpp
// (TU 112).  A tracked cover record, 0x50 bytes (stride of the NPC's cover list, Npc +0x3e18 [V
// 0xde984]).  Copies move the four vectors, then 12 bytes at +0x40 [V 0xde793..0xde7d8].
#include "unk/simd-vec.h"
struct Unk_ProcessHandleRec;
struct Unk_CoverApRef
{
    Unk_Vec4              field_00;   // +0x00 [V]
    Unk_Vec4              field_10;   // +0x10 [V]
    Unk_Vec4              field_20;   // +0x20
    Unk_Vec4              field_30;   // +0x30 [V] dotted with the other record's +0x30 by sub_043bc60
    Unk_ProcessHandleRec* field_40;   // +0x40 [V] handle record (resolved by sub_043bc60)
    uint32_t              field_48;   // +0x48 [V] process id
};
// Same record as b (dot of +0x30 above a, then more tests); third argument a bool. [V abi]
bool           sub_043bc60(const Unk_CoverApRef* a, const Unk_CoverApRef* b, bool c, float f0, float f1);
// Merge of b into a towards pPos (sret). [V abi]
Unk_CoverApRef sub_043d560(const Unk_CoverApRef* a, const Unk_CoverApRef* b, const Unk_Vec4* pPos, bool c,
                           float f0, float f1);

// t1-player-strafe-state.cpp (TU 520, not reconstructed): two 32-bit ids in, 32-bit result
// tested for zero by cover-environment.cpp 0x6086ee [V].  Appended by o55-gply-2.
uint32_t sub_04ff5c0(uint32_t a, uint32_t b);   // 0x4ff5c0

// ---------------------------------------------------------------------------
// Appended by o55-gply-3 for player/flashlight.cpp (TU 518).
// ---------------------------------------------------------------------------
// Flashlight slots, 13 x 0x70 bytes at 0x15f3600, constructed by the TU 518 static
// initialiser (0x4fc050: handle {NULL, 0}, +0x64 = 1.0).  Read by 0x575250, 0x695c30, ...
// Slot 0 is the one 0x4fa0a0 updates from the final camera; slot 2 is the hand-held torch
// (0x4faad0 sets its +0x53).  Roles [I].
struct Unk_FlashlightSlot
{
    Unk_Vec4          field_00;      // +0x00 [V 0x4fa0e4]
    Unk_Vec4          field_10;      // +0x10 [V 0x4fa0d7] camera vector of the last update
    uint8_t           pad_20[0x20];
    Unk_ProcessHandle m_hFlashlight; // +0x40 [V 0x4fae12] Flashlight process holding the slot
    uint8_t           field_50;      // +0x50 [V 0x4fae42]
    uint8_t           field_51;      // +0x51 [V 0x4fae04] slot in use
    uint8_t           field_52;      // +0x52 [V 0x4fa7c8] light switched on [I]
    uint8_t           field_53;      // +0x53 [V 0x4fab5d]
    uint8_t           field_54;      // +0x54 [V 0x4fa0b4]
    uint8_t           pad_55[0xf];
    float             field_64;      // +0x64 [V 0x4fc093] 1.0
    uint8_t           pad_68[8];

    Unk_FlashlightSlot() { m_hFlashlight.m_pRec = 0; m_hFlashlight.m_id = 0; field_64 = 1.0f; }
};
extern Unk_FlashlightSlot g_15f3600[13];

class Process;
class NdGameObject;
// flashlight.cpp functions called from other TUs (argument roles [I]).
void      sub_04fa0a0();                                                    // per-frame camera update of slot 0
void      sub_04fa0f0(Process* pOwner, Unk_Vec4 pos, uint32_t slot, bool b38, bool b39, bool b40,
                      float f, const char* pEffect, Unk_Vec4 color);       // spawn a Flashlight
Process*  sub_04fa250(void* pAttachData, Unk_Vec4 pos, uint32_t slot, bool b38, bool b40);
void      sub_04fa340(Process* pOwner, float fov);                          // light fov of the owner's flashlight
void      sub_04fa4a0(Process* pOwner, bool on, NdGameObject* pSoundObj);   // switch on / off
void      sub_04fa7e0(Process* pOwner);                                     // kill the owner's flashlight
void      FlashlightFaceForward(Process* pProc, bool faceForward);          // 0x4fa950
void      sub_04fa9b0(Process* pOwner, Unk_Vec4 pos);                       // spawn the hand-held torch light
Process*  sub_04faad0(void* pAttachData, Unk_Vec4 pos);

// process-melee-action.cpp (TU 588, not reconstructed): slot +0x60 of the objects at +0x230 /
// +0x238 of a melee action (NULL without one); compared with GetPlayer(0) by character-util.cpp
// [V 0x5d51c0, 0x5d51e0].  Appended by o55-gply-3.
Character* sub_05d51c0(void* pMeleeAction);   // 0x5d51c0
Character* sub_05d51e0(void* pMeleeAction);   // 0x5d51e0

// ---------------------------------------------------------------------------
// Appended by o55-gply-4 for player/player-event-handler.cpp (TU 560).
// ---------------------------------------------------------------------------
class Character;
class Process;

struct Unk_NetAttack;   // unk/game-net.h: the attack record (also handed to the player's handlers)

// TU 592 (no path, not reconstructed): player predicates.  [V abi]
bool sub_05eda70(Character* pPlayer, Unk_NetAttack* pAttack);        // 0x5eda70
// (0x5ed970 is declared in unk/game-net.h.)
bool sub_05edc10(Character* pPlayer);                                 // 0x5edc10
// TU 442 (no path): LookupPointer of the id at p +0x44, NULL when the id is 0.  [V 0x4147f0]
const void* sub_04147f0(const void* p);
// player.cpp (TU 482).  [V abi]
bool sub_04ad670(Character* pPlayer);                  // 0x4ad670
void sub_04b2ac0(Character* pPlayer, const int32_t* p);   // 0x4b2ac0 (tail-calls 0xa75080)
// melee/process-melee-action.cpp (TU 588).  [V abi]
const uint8_t* sub_05d4110(Process* pMelee);              // 0x5d4110 record; byte +0x18 bit 0x20 read
void*          sub_05d5290(Process* pMelee, Character* pPlayer);   // 0x5d5290 object with vtable slot 0x38
// player-stat-manager.cpp (TU 516): called on g_0015eed78 with an amount, a stat id and 0.
// Result not used by TU 560.  [V abi: rdi, esi, edx read]
int32_t sub_04f4bd0(void* pStats, int32_t amount, uint32_t statId, int32_t c);   // 0x4f4bd0
// Byte flag of unknown owner tested by ApplyAttackDamage.  [V 0x57b124]
extern uint8_t g_15f7720[];

// Appended by o55-gply-4 for player/player-pickup.cpp (TU 460).  [V abi]
bool  sub_04e6af0(Process* p);                         // 0x4e6af0 (nearby-object-searcher.cpp, TU 510)
float sub_04b3490(Process* pPickup, Character* pPlayer);   // 0x4b3490 (player.cpp, TU 482)

// Appended by o55-gply-4 for player/player-move-stick.cpp (TU 540): player.cpp (TU 482) settings
// record LookupPointer(0xacb550ac); floats +0x10 and +0x14 read by 0x537a40.  [V 0x4b0530]
const void* sub_04b0530();

// ---------------------------------------------------------------------------
// Appended by o55-gply-5 for player/player-flame.cpp (TU 561).
// ---------------------------------------------------------------------------
#include "unk/bound-frame.h"      // BoundFrame

// player.cpp (TU 482): string id of name, continued from the seed 0x634ee4de
// (sub_0be8610(0x634ee4de, name, true)).  [V 0x4b0050]
uint32_t sub_04b0050(const char* name);   // 0x4b0050
// player.cpp (TU 482): (anim control's sub_09fa7a0 record)+0x20 == 1.  [V 0x4a0d30]
bool sub_04a0d30(Character* pPlayer);     // 0x4a0d30
// weapon/process-weapon-base.cpp (TU 684): weapon definition of the weapon's id (+0x6e4) has a
// kind (+8) of 1 or 2.  The weapon is the player's slot +0x718 result.  [V 0x6c1510]
bool sub_06c1510(void* pWeapon);          // 0x6c1510

// TU 54 (no path, not reconstructed): a static list of 0x90-byte records at 0x1569520 (count
// at +0, records at +8; guarded static of 0x4abc0).  A record starts with a BoundFrame and holds
// a radius at +0x60 [V 0x4aab0, 0x49df0, 0x49db0].  Roles [I].
struct Unk_1569520Rec
{
    BoundFrame m_frame;     // +0x00 [V 0x49df0]
    float      m_radius;    // +0x60 [V 0x49db0]
    uint8_t    pad_64[0x2c];
};
struct Unk_1569520
{
    uint32_t        m_count;     // +0x00 [V 0x4aacb]
    uint32_t        pad_04;
    Unk_1569520Rec* m_pRecs;     // +0x08 [V 0x4aaf0]
};
Unk_1569520*    sub_004abc0();                                        // 0x4abc0 the list
Unk_1569520Rec* sub_004aab0(Unk_1569520* pList, const Unk_Vec4* pPos);   // 0x4aab0 nearest record (or NULL)
Unk_Vec4        sub_0049df0(const Unk_1569520Rec* pRec);             // 0x49df0 world position
Unk_Vec4        sub_0049db0(const Unk_1569520Rec* pRec);             // 0x49db0 position, radius in w

// Appended by o55-gply-5 for player/grenade-magnet.cpp (TU 501).
// TU 78 (no path): value of a difficulty-scaled DC float record (+8), 0 for NULL; called with
// &g_15198f8 (unk/game-interactable.h) in rdi, which it does not read.  [V 0x72880]
float sub_0072880(const void* pDifficulty, const void* pValue);   // 0x72880
// grenade-hint-mgr.cpp (TU 463): the hint manager g_15df3f0.  Same layout as the class in
// grenade-hint-mgr.cpp (file-local there; proposal: use this declaration).  [V]
struct Unk_GrenadeHint;
class Unk_GrenadeHintMgr
{
public:
    enum { kMaxHints = 256 };

    void Init();
    bool Register(Unk_GrenadeHint* pHint);
    bool Unregister(Unk_GrenadeHint* pHint);
    void UnregisterOwner(const void* pOwner);
    uint32_t FindGrenadeHintsInRadius(Unk_Vec4* pOutHintPoints, uint32_t maxPoints,
                                      const Unk_Vec4& sphere);   // 0x459840 [N]

    Unk_GrenadeHint* m_hints[kMaxHints];   // +0x000 [V]
    int32_t          m_count;              // +0x800 [V]
    uint32_t         pad_804;
};
extern Unk_GrenadeHintMgr g_15df3f0;   // [V 0x4d53f4]

// player-stat-manager.cpp (TU 516) as called by interactable.cpp (TU 359) on g_0015eed78
// (o55-gint-2).  0x4f5690 is a 3-byte stub (six argument registers set by the caller).  Roles [I].
void    sub_04f5690(void* pStats, StringId32 eventId, const void* pObj, U32 id, U64 a4, U64 a5);   // 0x4f5690
void    sub_04f4990(void* pStats, int32_t* pOut, StringId32 statId);                               // 0x4f4990 read a stat
void    sub_04f49d0(void* pStats, int32_t value, StringId32 statId, bool c);                       // 0x4f49d0 set a stat

#endif // UNK_GAME_PLAYER_H
