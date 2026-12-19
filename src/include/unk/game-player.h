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

    // Constructors (cover-ap-tracker.cpp, o55-gply-7): the default one only clears the handle
    // [V 0x43a340, 0x43ba60]; the other orders the end points by the normal, stores the point of
    // the segment closest to pPos in the XZ plane at +0x20 and the handle of pProcess. [V 0x43d420]
    Unk_CoverApRef() : field_40(0), field_48(0) {}
    Unk_CoverApRef(const Unk_Vec4& p0, const Unk_Vec4& p1, const Unk_Vec4& normal, const Unk_Vec4& pos,
                   class Process* pProcess);   // 0x43d420
};
// Same record as b (dot of +0x30 above a, then more tests); third argument a bool. [V abi]
bool           sub_043bc60(const Unk_CoverApRef* a, const Unk_CoverApRef* b, bool c, float f0, float f1);
// Merge of b into a towards pPos (sret). [V abi]
Unk_CoverApRef sub_043d560(const Unk_CoverApRef* a, const Unk_CoverApRef* b, const Unk_Vec4* pPos, bool c,
                           float f0, float f1);


// ---------------------------------------------------------------------------
// Appended by o55-gply-1 for player/bow-aim-control.cpp (TU 527).
// ---------------------------------------------------------------------------
#include "unk/process-handle.h"   // Unk_ProcessHandle

// throw-arc.cpp (TU 521, not reconstructed): the throw arc object embedded at +0x10 of the bow
// aim control (0x270 bytes: the control's next member is at +0x280).  Members [V] from
// bow-aim-control.cpp only; offsets relative to the arc.
// Fields +0x00..+0x38 and +0x50 added by o55-gply-9 from throw-arc.cpp (TU 521); plain types
// keep the struct trivially copyable with alignment 8 as before.
struct Unk_ThrowArcResult   // 0x58 bytes, copied as a whole [V 0x51dbbf..0x51dbf0]
{
    float             m_00[4];   // +0x00 [V 0x50e57c] hit normal (cast job)
    float             m_10[4];   // +0x10 [V 0x50e55f] hit point
    uint64_t          m_20;      // +0x20 [V 0x50e5a9] hit surface bits
    float             m_28;   // +0x28 [V 0x51dbfa] < 0: no valid arc [I]; hit fraction [V 0x50e58d]
    uint32_t          pad_2c;
    uint64_t          m_30;      // +0x30 [V 0x50e5d3] hit object +0x10 (16-byte copy with m_38)
    void*             m_38;      // +0x38 [V 0x50e879] read as a pointer for sub_0a6c400
    Unk_ProcessHandle m_40;   // +0x40 [V 0x51dbb2] refreshed from Unk_ThrowArc::m_230 before the copy
    uint32_t          m_50;      // +0x50 [V 0x50d5c8] 0
    uint8_t           pad_54[4];
};
struct Unk_ThrowArcFx;   // throw-arc.cpp: effect parameters passed by the callers (fields [V] there)
class Character;
class NdGameObject;
class BoundFrame;
struct Unk_AnimTrack;    // unk/anim-layer.h
struct Unk_ThrowArc
{
    Unk_ThrowArc();       // 0x50d560
    void sub_050d630();   // 0x50d630 reset + release of both cast jobs (called by state destructors)
    void sub_050d6f0();   // 0x50d6f0 reset [I]
    bool sub_050d7a0(Character* pChar, uint32_t animId, uint32_t settingsId, const Unk_Vec4* pDir,
                     Unk_Vec4* pOut, Unk_AnimTrack* pTrack, float phase);   // 0x50d7a0 (this unused)
    bool sub_050d990(Character* pChar, uint32_t animId, uint32_t settingsId, Unk_Vec4* pOut,
                     Unk_AnimTrack* pTrack, float phase);                   // 0x50d990 (this unused)
    void sub_050dac0(Character* pChar, bool b, uint32_t settingsId, const Unk_ThrowArcFx* pFx, bool b2,
                     BoundFrame* pFrame);                                   // 0x50dac0
    void sub_050e0d0(NdGameObject* pObj, bool b, const Unk_ThrowArcFx* pFx, bool b2,
                     BoundFrame* pFrame);                                   // 0x50e0d0
    void sub_050e9c0(uint64_t layers, uint64_t a2, float radius, float step, float maxDist);   // 0x50e9c0
    void sub_050ed20(NdGameObject* pObj, const Unk_Vec4* pVel, const Unk_Vec4* pPos, const float* pNormal,
                     uint32_t effectId);                                    // 0x50ed20
    bool sub_050ef70() const;   // 0x50ef70 m_1c4 != 0
    void sub_050ef80();         // 0x50ef80 m_1c4 = frame counter

    void*              m_000;      // +0x000 [V] particle {pointer,
    uint32_t           m_008;      // +0x008 [V]  generation} (Unk_ParticleRef layout, unk/game-object.h)
    uint32_t           pad_00c;
    uint32_t           m_010;      // +0x010 [V 0x50ef51] effect id of the particle
    uint8_t            pad_014[0xc];
    uint8_t            m_020[0xd0];   // +0x020 [V] sphere cast job (ctor sub_0936f00, dtor sub_0927c10)
    uint8_t            m_0f0[0xd0];   // +0x0f0 [V] ray cast job (ctor sub_0935bc0, dtor sub_0927c10)
    float              m_1c0;      // +0x1c0 [V] 1.0
    uint32_t           m_1c4;      // +0x1c4 [V 0x50ef8d] frame counter stamp, 0: none
    float              m_1c8;      // +0x1c8 [V 0x50e9e9] time step of the probes
    uint32_t           pad_1cc;
    Unk_ThrowArcResult m_1d0;   // +0x1d0 [V]
    uint8_t            pad_228[8];
    Unk_ProcessHandle  m_230;   // +0x230 [V 0x51db1b]
    uint8_t            m_240[0x20];   // +0x240 [V 0x50d5f7] Unk_AnimTrack (unk/anim-layer.h)
    void*              m_260;      // +0x260 [V 0x50d611] anim lookup cache of sub_0588dc0
    uint8_t            pad_268[8];
};

// weapon.cpp area (TU 684, not reconstructed): upgrade multiplier 'draw-speed-mult' of a
// weapon (string in the function), 1.0 when not upgraded [I].  [V 0x6c5a20]
float sub_06c5a20(void* pWeapon);   // 0x6c5a20
// TU 394: in network games, byte +0x34cc of *g_156a488, else false.  [V 0x37cd90]
bool  sub_037cd90();                // 0x37cd90

// Player-game globals of unknown owner.  g_15f5110: byte +0x39 [V 0x51d1bc], byte +0x154
// [V 0x51c9b3] (selects the joypad command path), handle +0x218 / attach id +0x228 [V 0x51d4fb].
extern uint8_t g_15f5110[];
// 32-bit player tunable loaded from script symbol 0x71e35585 by tu_0536.cpp [V 0x523018] (o55-weap-1).
extern uint32_t g_15e19d0;
// g_160f960: +0x10 and +0x30 vectors written by 0x51d470 and summed by 0x51d0fc.  [V]
struct Unk_160f960
{
    Unk_Vec4 m_00;
    Unk_Vec4 m_10;   // +0x10 [V]
    Unk_Vec4 m_20;
    Unk_Vec4 m_30;   // +0x30 [V]
    // +0x40.. added by o55-gply-9 from throw-arc.cpp (TU 521): +0x00/+0x20/+0x40/+0x60 keep the
    // previous +0x10/+0x30/+0x50/+0x70 [V 0x50e1cd]; +0x50 time of the hit, splatted [V 0x50e7b9].
    Unk_Vec4    m_40;
    Unk_Vec4    m_50;
    Unk_Vec4    m_60;
    Unk_Vec4    m_70;
    uint8_t     m_80;    // +0x80 [V 0x50e7e4]
    uint8_t     pad_81[7];
    const char* m_88;    // +0x88 [V 0x50e7f6] effect name, g_1520400 when NULL or empty
    float       m_90;    // +0x90 [V 0x50e81c]
    float       m_94;    // +0x94 [V 0x50e826]
    float       m_98;    // +0x98 [V 0x50e85e]
    uint8_t     m_9c;    // +0x9c [V 0x50e7ea] selects the gravity 10.0 / 9.8
};
extern Unk_160f960 g_160f960;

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
void      sub_04fa340(Process* pOwner, float fov, float unused);                          // light fov of the owner's flashlight
void      sub_04fa4a0(Process* pOwner, bool on, NdGameObject* pSoundObj);   // switch on / off
void      sub_04fa7e0(Process* pOwner);                                     // kill the owner's flashlight
void      FlashlightFaceForward(Process* pProc, bool faceForward);          // 0x4fa950
void      sub_04fa9b0(Process* pOwner, Unk_Vec4 pos);                       // spawn the hand-held torch light
Process*  sub_04faad0(void* pAttachData, Unk_Vec4 pos);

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

// process-melee-action.cpp (TU 588, not reconstructed): slot +0x60 of the objects at +0x230 /
// +0x238 of a melee action (NULL without one); compared with GetPlayer(0) by character-util.cpp
// [V 0x5d51c0, 0x5d51e0].  Appended by o55-gply-3.
Character* sub_05d51c0(void* pMeleeAction);   // 0x5d51c0
Character* sub_05d51e0(void* pMeleeAction);   // 0x5d51e0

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
bool    sub_04f4990(void* pStats, int32_t* pOut, StringId32 statId);                               // 0x4f4990 read a stat; AL = success [V 0x4f49c9, 0x320ccc]
void    sub_04f49d0(void* pStats, int32_t value, StringId32 statId, bool c);                       // 0x4f49d0 set a stat

// player.cpp (TU 482, not reconstructed); appended by o55-gply-6.  One of four floats of the
// record LookupPointer(0x8b0111c2): +0x00 / +0x08 when a is false, +0x04 / +0x0c when a is true,
// the second of each pair when b is true.  [V 0x4a5ad0]  Roles [I].
float   sub_04a5ad0(bool a, bool b);   // 0x4a5ad0


// ---------------------------------------------------------------------------
// Appended by o55-gmel-1 for player/melee/melee-probes.cpp (TU 575).
// ---------------------------------------------------------------------------
class NdGameObject;
class Process;

// player-edge.cpp (TU 461): the BoundFrame at +0x140 of the object at p +0x10a0. [V 0x44cfb0]
BoundFrame* sub_044cfb0(Process* p);

// Tunables in .data read by sub_05aab50 (initial values not decoded here). [V 0x5aabeb, 0x5aac86]
extern float g_15202f8;
extern float g_15202fc;

// TU 586 (tu_0586.cpp): .data byte; when zero the timer check sub_05d20a0 always passes. [V 0x5d20a9] (o55-weap-1)
extern uint8_t g_1520301;
// TU 586 timer: tick count stored from g_156a480->field_38 (unk/startup.h).
struct Unk_TickStamp { int64_t m_tick; };
void    sub_05d2090(Unk_TickStamp* p);         // clear
bool    sub_05d20a0(const Unk_TickStamp* p);   // !g_1520301 || now - tick > 7
int64_t sub_05d20d0(const Unk_TickStamp* p);   // now - 8 - tick
void    sub_05d20f0(Unk_TickStamp* p);         // tick = now

// Element of the target array handed to the probe set (stride 0xa0). [V 0x5ab850..0x5ababc]
struct Unk_MeleeProbeTarget
{
    BoundFrame     m_frame;       // +0x00 [V] GetLocatorWs(element)
    uint8_t        pad_60[0x38];
    const uint8_t* field_98;      // +0x98 [V] record; byte +0x18 <= 1 selects the element [I]
};

// Process handle member of the probe records: {NULL, 0} on construction, copied field by field
// (12 bytes, id first) [V 0x5aa192..0x5aa1c1].
struct Unk_MeleeHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    uint32_t              m_id;     // +0x08
    uint32_t              pad_0c;
    Unk_MeleeHandle() : m_pRec(NULL), m_id(0) {}
    Unk_MeleeHandle& operator=(const Unk_MeleeHandle& o) { m_id = o.m_id; m_pRec = o.m_pRec; return *this; }
};

// Melee probe result (0x3a0 bytes).  Constructor 0x11bf20 is emitted in
// behavior-melee-approach.cpp (TU 148, 29 callers); copied member-wise by sub_05aa060. [V]
struct Unk_MeleeProbeResult
{
    Unk_Vec4          field_00;        // +0x000 [V] copied, not initialised by the constructor
    Unk_MeleeHandle   field_10;        // +0x010 [V] {NULL, 0}
    BoundFrame        field_20;        // +0x020 [V]
    BoundFrame        field_80;        // +0x080 [V]
    BoundFrame        field_e0;        // +0x0e0 [V]
    BoundFrame        field_140;       // +0x140 [V]
    Unk_Vec4          field_1a0[4];    // +0x1a0 [V] copied as four vectors, not initialised
    uint8_t           field_1e0[0x1b4];   // +0x1e0 [V] trivially copied block (memcpy 0x1b4); the
                                          //        constructor zeroes +0x200..+0x390 field by field
    Unk_MeleeProbeResult();            // 0x11bf20
};

// Sphere cast job member (TU 958): constructed by sub_0936f00, destroyed by sub_0927c10. [V]
struct Unk_MeleeCastJob
{
    alignas(16) uint8_t m_job[0xd0];
    Unk_MeleeCastJob();
    ~Unk_MeleeCastJob();
};

// Probe set of melee-probes.cpp: vtable 0x14c4400 (6 slots, header 0x14c43f0), 0x2ca0 bytes
// (operator new in sub_05a97b0).  Class name UNRESOLVED; member names m_numProbes /
// kMaxMeleeProbes from the assert text in AddProbe [N].
class Unk_14c43f0
{
public:
    enum { kMaxMeleeProbes = 8 };   // [N assert text] value [V 0x5aa5c0]

    // One cast job per probe pair (0x100 bytes). [V 0x5aa670]
    struct Probe
    {
        Unk_MeleeHandle   m_hTarget;   // +0x00 [V] process the probe points at [I]
        Unk_MeleeHandle   m_hSource;   // +0x10 [V] process the probe starts from [I]
        Unk_Vec4          m_pos;       // +0x20 [V] source position
        Unk_MeleeCastJob  m_job;       // +0x30 [V] 14 sphere probes

        void Init(NdGameObject* pSource, NdGameObject* pTarget, const Unk_Vec4* pPos,
                  Unk_MeleeProbeTarget* pTargets, uint32_t numTargets);            // 0x5aa670
        void sub_05aa910(NdGameObject* pSource, NdGameObject* pTarget);             // 0x5aa910
        void sub_05aab50(NdGameObject* pSource, NdGameObject* pTarget, Unk_Vec4 dir);   // 0x5aab50
        void sub_05aad60(const Unk_Vec4& pos, Unk_Vec4 targetPos, Unk_MeleeProbeTarget* pTargets,
                         uint32_t numTargets);                                      // 0x5aad60
        void sub_05ab380(Unk_Vec4 targetPos, Unk_Vec4 sourcePos, NdGameObject* pSource);   // 0x5ab380
        void sub_05ab530(int32_t i, const Unk_Vec4& from, const Unk_Vec4& to, bool targetValid);   // 0x5ab530
        void sub_05ab770(const Unk_Vec4& pos, Unk_Vec4 dir, int32_t i0, int32_t i1,
                         Unk_MeleeProbeTarget* pTargets, uint32_t numTargets);      // 0x5ab770
        Unk_MeleeProbeResult sub_05ac130(uint32_t a, uint32_t b);                   // 0x5ac130
    };

    // Result of one probe pair (0x490 bytes). [V 0x5aa060]
    struct Result
    {
        Unk_MeleeHandle      m_hTarget;   // +0x000 [V] copied from Probe::m_hTarget
        Unk_MeleeHandle      m_hSource;   // +0x010 [V] copied from Probe::m_hSource
        Unk_MeleeProbeResult m_result;    // +0x020 [V]
        Unk_MeleeCastJob     m_job;       // +0x3c0 [V]

        void sub_05abbd0();                                        // 0x5abbd0
        void sub_05ad690(Unk_MeleeProbeResult* pOut, bool flag);   // 0x5ad690
    };

    Unk_14c43f0();                                                 // 0x5a97e0
    virtual ~Unk_14c43f0();                                        // D2 0x5aa480, D1 0x5a9bc0, D0 0x5a9bd0
    virtual void vf_10(NdGameObject* pSelf, Unk_MeleeProbeTarget* pTargets, uint32_t numTargets,
                       float maxDist);                             // 0x5a9bf0
    virtual void vf_18();                                          // 0x5aa060
    virtual int32_t vf_20(Unk_MeleeProbeResult* pOut, int32_t max);   // 0x5aa220
    virtual Unk_MeleeProbeResult vf_28(NdGameObject* pSource, NdGameObject* pTarget, uint64_t unused,
                                       bool flag);                 // 0x5aa2b0
    void AddProbe(NdGameObject* pSelf, NdGameObject* pTarget, const Unk_Vec4* pPos,
                  Unk_MeleeProbeTarget* pTargets, uint32_t numTargets);   // 0x5aa560 [N string]

    uint64_t pad_08;
    Probe    m_probes[kMaxMeleeProbes];    // +0x010 [V]
    Result   m_results[kMaxMeleeProbes];   // +0x810 [V]
    uint32_t m_numProbes;                  // +0x2c90 [N assert text]
};
Unk_14c43f0* sub_05a97b0();   // 0x5a97b0 new Unk_14c43f0 (caller sub_05fc8d0, TU 598)


// ---------------------------------------------------------------------------
// Appended by o55-gmel-1 for player/melee/net-character-melee-control.cpp (TU 596).
// ---------------------------------------------------------------------------
// process-melee-action.cpp (TU 588, not reconstructed).  [V abi]
float sub_05d2320(float f);          // 0x5d2320 float in, float out
bool  sub_05d57b0(Process* pAction); // 0x5d57b0 8-bit result

// TU 583 (no path, not reconstructed): object at +0x20 of the melee control base (holds a cast
// job: 0x5c6da0 ends in sub_0927c10, 0x5c76d0 tail-calls sub_0937230).  Size INFERRED: the
// base's next touched field is +0x104.
// o55-gunk-3 (src/unsorted/tu_0583.cpp): layout from TU 583 itself: +0x00 vector written by
// 0x5c73f0 [V 0x5c7654], +0x10 the sphere cast job every member works on (constructed by
// sub_0936f00 at base +0x30 [V 0x5b301b], destroyed by sub_0927c10 [V 0x5c6dbe]).  Size 0xe0 [I].
struct Unk_CastJob;          // unk/ndphys.h
struct Unk_5c6da0
{
    Unk_Vec4 m_dir;          // +0x00 [V] half the local z axis of the last 0x5c73f0 locator
    alignas(16) uint8_t m_job[0xd0];   // +0x10 [V] sphere cast job (4 probes)
    ~Unk_5c6da0();          // 0x5c6da0 [I destructor: called from the inlined base destructor]
    void sub_05c76d0();     // 0x5c76d0
    void sub_05c73f0(Locator loc);   // 0x5c73f0 (by value: the caller 0x5b3b70 copies it) [V abi] (o55-gunk-2)
    // o55-gunk-3.  [V abi]
    bool sub_05c6dd0(int32_t i, Locator* pLoc, Process** ppHit);   // 0x5c6dd0 result of probe i (caller 0x5d98ef)
    void sub_05c7670(int32_t i, const Unk_Vec4* pStart, const Unk_Vec4* pDelta, const void* pFilter);   // 0x5c7670 (no callers)
    Unk_CastJob* Job() { return (Unk_CastJob*)m_job; }   // INFERRED accessor
};
// TU 592 (no path, not reconstructed): test on a hit process (NULL gives true; vf_110 query
// 0x3dd315c).  Role UNRESOLVED.  [V abi 0x5ec6e0: rdi in, al out]
bool sub_05ec6e0(Process* p);   // 0x5ec6e0

// o55-gunk-2 (TU 577): 0x5b3510 returns three floats in xmm0 (x, y) and xmm1 (z).  [V]
struct Unk_Float3;         // unk/game-object.h
struct Unk_9f99e0_Entry;   // unk/anim-layer.h

// Melee control base (TU 577, no path, not reconstructed): vtable 0x14c4440 (31 slots, header
// 0x14c4430; 20 slots __cxa_pure_virtual), constructor 0x5b2ff0.  Its destructor is inlined into
// the derived destructors (0x5faa80: base vtable, then 0x5c6da0 on +0x20).  Slot roles [I]; the
// arguments of the base-defined slots are UNRESOLVED (not called from TU 596).
class Unk_14c4430
{
public:
    Unk_14c4430();                                  // 0x5b2ff0
    virtual ~Unk_14c4430() {}                       // D1 0x5b3ac0, D0 0x5b3ae0
    virtual void  Init(uint32_t animId, bool flag, Process* pChar, Process* pAction) = 0;   // slot 0x10 [N from the derived assert]
    virtual void  vf_18();                          // 0x5b3b10
    virtual void  Start(void* a, uint8_t b, void* c, uint32_t d, float f) = 0;   // slot 0x20 [N from the derived assert]
    virtual void  UpdateMovement() = 0;
    virtual void  vf_30();                          // 0x5b3b20
    virtual void  vf_38() = 0;
    virtual bool  vf_40();                          // 0x5b3b30 (o55-gunk-2: bool, the TU 579 override 0x5b8b40 returns setne)
    virtual float vf_48() = 0;
    virtual float vf_50() = 0;
    virtual Unk_ProcessHandle vf_58() = 0;
    virtual Process* vf_60() = 0;
    virtual bool  vf_68();                          // 0x5b3b40 (o55-gunk-2: bool, the TU 582 override 0x5c4000 returns a byte)
    virtual void  vf_70(const BoundFrame& apRef) = 0;
    virtual void  vf_78() = 0;
    virtual void  vf_80(float f) = 0;
    virtual float vf_88() = 0;
    virtual bool  vf_90() = 0;
    virtual void  vf_98(int64_t delta, uintptr_t lo, uintptr_t hi);   // 0x5b3140 relocate m_pAction (o55-gunk-2)
    virtual void  vf_a0() = 0;
    virtual bool  vf_a8() = 0;
    virtual bool  vf_b0();                          // 0x5b32d0 (o55-gunk-2: setb result)
    virtual void  vf_b8();                          // 0x5b3b50
    virtual uint32_t vf_c0();                       // 0x5b3b60 g_1156a40 (o55-gunk-2; TU 579 0x5b9780 returns +0x140)
    virtual void  vf_c8(const Locator& loc);        // 0x5b3b70 field_20.sub_05c73f0(loc) (o55-gunk-2)
    virtual void  vf_d0() = 0;
    virtual void  vf_d8() = 0;
    virtual void  vf_e0() = 0;
    virtual void  vf_e8() = 0;
    virtual float vf_f0() = 0;

    uint8_t sub_05b3650();   // 0x5b3650 melee move mode (0..3) [N assert 'Unimplemented melee move mode']
    void    sub_05b3860();   // 0x5b3860
    // o55-gunk-2 (src/unsorted/tu_0577.cpp).  [V abi]
    const uint8_t* sub_05b3160();                  // 0x5b3160 the +0x20 / +0x28 object of the action record
    void    sub_05b3190(Process* p);               // 0x5b3190 field_10 = handle of p
    void    sub_05b31b0();                         // 0x5b31b0 event 0xdd6fcd47 to field_10
    void    sub_05b3240();                         // 0x5b3240 event 0x98d727ce to field_10
    bool    sub_05b33e0(float dt);                 // 0x5b33e0
    float   sub_05b3490();                         // 0x5b3490 vf_50 clamped by the record object
    Unk_Float3 sub_05b3510();                      // 0x5b3510 (xmm0 = x, y; xmm1 = z)
    void    sub_05b3690(const Unk_9f99e0_Entry* pEntry, bool flag, float f0, float f1);   // 0x5b3690
    void    sub_05b36e0(Process* pChar, uint32_t animId, bool flag, bool b, float f);     // 0x5b36e0
    void    sub_05b3820();                         // 0x5b3820
    void    sub_05b3870();                         // 0x5b3870

    Process*    m_pAction;       // +0x008 [V] melee action process (sub_05d4110, sub_05d57b0, SetAp)
    Unk_MeleeHandle field_10;    // +0x010 [V] process handle: set by 0x5b3190, event target of 0x5b31b0 (o55-gunk-2)
    Unk_5c6da0  field_20;        // +0x020 [V]
    uint8_t     pad_100[4];
    uint8_t     field_104;       // +0x104 [V] selects the +0x20 / +0x28 record of sub_05d4110 [I]
    uint8_t     field_105;       // +0x105 [V] 0 in the ctor; set: move mode 3 (0x5b3650) (o55-gunk-2)
    uint8_t     pad_106[2];
    uint8_t     field_108[0xc];  // +0x108 [V] TU 1126 object (ctor 0xa0cbe0, init 0xa0cbf0(this, 0x10)); passed
                                 //        to sub_0a0cac0 and sub_07e2eb0 (o55-gunk-2)
    uint32_t    field_114;       // +0x114 [V] its count [I] (+0x0c), cleared by 0x5b3820
    uint8_t     pad_118[8];
    uint8_t     field_120;       // +0x120 [V] 0 in the ctor, 1 by 0x5b3860
    uint8_t     pad_121[7];
};

// Derived melee control of net-character-melee-control.cpp (TU 596): vtable 0x14c7460 (32 slots,
// header 0x14c7450), 0x150 bytes (operator new in sub_05faa20).  Class name UNRESOLVED.
class Unk_14c7450 : public Unk_14c4430
{
public:
    Unk_14c7450();                                  // inlined into sub_05faa20
    virtual ~Unk_14c7450();                         // D1 0x5faa80, D0 0x5faaa0
    virtual void  Init(uint32_t animId, bool flag, Process* pChar, Process* pAction);   // 0x5faad0 [N]
    virtual void  Start(void* a, uint8_t b, void* c, uint32_t d, float f);   // 0x5fabd0 [N] (not reconstructed)
    virtual void  UpdateMovement();                 // 0x5fb040 [N]
    virtual void  vf_38();                          // 0x5fb140
    virtual float vf_48();                          // 0x5fb150
    virtual float vf_50();                          // 0x5fb250
    virtual Unk_ProcessHandle vf_58();              // 0x5fb260
    virtual Process* vf_60();                       // 0x5fb270
    virtual void  vf_70(const BoundFrame& apRef);   // 0x5fb300
    virtual void  vf_78();                          // 0x5fb3b0
    virtual void  vf_80(float f);                   // 0x5fb3c0
    virtual float vf_88();                          // 0x5fb460
    virtual bool  vf_90();                          // 0x5fb500
    virtual void  vf_a0();                          // 0x5fb5b0
    virtual bool  vf_a8();                          // 0x5fb5c0
    virtual void  vf_d0();                          // 0x5fb5d0
    virtual void  vf_d8();                          // 0x5fb5e0
    virtual void  vf_e0();                          // 0x5fb600
    virtual void  vf_e8();                          // 0x5fb630
    virtual float vf_f0();                          // 0x5fb650
    virtual void  vf_f8(bool flag);                 // 0x5fb780 (flag not read)

    void sub_05fb790();   // 0x5fb790 (not reconstructed)
    void sub_05fbae0();   // 0x5fbae0
    bool sub_05fbcb0();   // 0x5fbcb0

    Unk_MeleeHandle m_hChar;   // +0x128 [V] handle of the net character (Init 'pChar')
    uint32_t        field_138; // +0x138 [V] anim state instance id (sub_09cdde0); g_1156a40 initially
    uint32_t        field_13c; // +0x13c [V] animation id (Init's first argument)
    float           field_140; // +0x140 [V] animation duration * 30 [I]
    uint8_t         pad_144[0xc];
};
// g_1156a40 (.rodata 0x00ffffff, initial field_138) is declared in unk/anim-layer.h.
// o55-gunk-2 (src/unsorted/tu_0577.cpp, TU 577): the melee control for a character (by its type)
// and its Init.  Factories of the derived controls (TUs 579 player-melee-control.cpp and 582
// npc-melee-control.cpp, not reconstructed; 0x5faa20 above).  [V abi]
Unk_14c4430* sub_05b3050(uint32_t animId, bool flag, Process* pChar, Process* pAction);   // 0x5b3050
Unk_14c4430* sub_05b30f0(Process* pChar);   // 0x5b30f0
Unk_14c4430* sub_05b6470();                 // 0x5b6470 (TU 579)
Unk_14c4430* sub_05c1ef0();                 // 0x5c1ef0 (TU 582)
// process-melee-action.cpp (TU 588, not reconstructed): float of the record object +0x10 for f.
float sub_05d23c0(void* p, float f);        // 0x5d23c0 [V abi: rdi, xmm0 in, xmm0 out]
// TU 1126 (no path, not reconstructed): called with an anim entry's +0x48 and the melee control's
// +0x108 object; argument roles UNRESOLVED.  [V abi: 6 integer, 3 float]
void sub_0a0cac0(void* p, bool a, bool b, bool c, bool d, void* pList, float f0, float f1, float f2);   // 0xa0cac0
Unk_14c4430* sub_05faa20();        // 0x5faa20 factory (returns the base pointer [V 0x5b3131 tail call])

// ---------------------------------------------------------------------------
// Appended by o55-gply-6 for player/player-prone.cpp (TU 546).
// ---------------------------------------------------------------------------
#include "unk/game-object.h"   // Unk_ProcessStateObj, NdGameObject

// Player state base (view).  The Player states' vtables (e.g. Player::Prone 0x14bdeb0, 19 slots)
// share OnEvent 0x54e610 (player-active.cpp, TU 548; in 17 vtables) and the slots 0x58..0x68
// (0x54e6f0, 0x54e700, 0x54e7f0, player-active.cpp), 0x38 / 0x70 / 0x78 / 0x80 / 0x90 (0x439c20,
// 0x439c60, 0x439c70, 0x439c80, 0x439c90, TU 456) and 0x88 (0x549480).  Class name UNRESOLVED; the
// signatures of slots not used by a reconstructed TU are UNRESOLVED (declared void()).
class Unk_PlayerStateBase : public Unk_ProcessStateObj
{
public:
    virtual void     OnEvent(Unk_Event* pEvent);   // +0x10 0x54e610
    virtual void     vf_38();                      // +0x38
    virtual void     vf_40();                      // +0x40
    virtual void     vf_48();                      // +0x48
    virtual Unk_Vec4 vf_50();                      // +0x50 (sret)
    virtual void     vf_58();
    virtual void     vf_60();
    virtual void     vf_68();
    virtual void     vf_70();
    virtual void     vf_78();
    virtual void     vf_80();
    virtual void     vf_88();
    virtual bool     vf_90();                      // +0x90 last slot of 0x14bdeb0; bool: base 0x439c90 is
                                                   // `xor eax,eax; ret`, Player::Melee 0x5eb950 returns al (o55-gunk-3)
};

// player-prone.cpp (TU 546): frame of the player aligned to its animation's channel 0x306c3455
// (identity when the channel is missing), turned to face along -Z with the frame's Y as up.
// Callers in camera code (0x29fe60, 0x2a2860, ...) and in this TU.  [V 0x5421e0]
BoundFrame sub_05421e0(NdGameObject* pObj);
// player-prone.cpp: request the Player::Prone state (record g_15f7638) on p.  [V 0x542540]
bool       sub_0542540(Process* p);
extern Unk_StateRecord g_15f7638;   // state record 'Player' / 'Prone' [N registration 0x5445e1]

// player-aim.cpp (TU 523, not reconstructed): aim target of the player's aim object (player
// +0x1090), sret; *pOut receives the result of 0x7b0890 on a local.  [V 0x510ec0]  Roles [I].
Unk_Vec4   sub_0510ec0(void* pAim, uint64_t* pOut);

// ---------------------------------------------------------------------------
// Appended by o55-gply-6 for player/player-aim-recoil.cpp (TU 535).
// ---------------------------------------------------------------------------
// Aim recoil interface: 7 virtual slots, no destructor [V vtables 0x14bd680, 0x14bd6c8,
// 0x14bd710].  Its own vtable is not in the image (INFERRED abstract).  Update's float is read by
// 0x522620 only (0x521c40 ignores it, so callers leave xmm0 undefined [V 0x522514]).  Slots
// 0x10..0x28 return floats read from the recoil state (roles UNRESOLVED).
class Character;
class Unk_AimRecoilBase
{
public:
    virtual void  Update(Character* pPlayer, float dt) = 0;   // +0x00 [N 'Update' assert in 0x522620]
    virtual void  Reset() = 0;                                // +0x08 [I]
    virtual float vf_10() = 0;
    virtual float vf_18() = 0;
    virtual float vf_20() = 0;
    virtual float vf_28() = 0;
    virtual void  vf_30() = 0;
};
// player-aim-recoil.cpp: factory of the player's aim recoil (0x90 bytes: two recoil models, the
// flag g_15f5480 picks which one answers).  Caller 0x56b390 stores it at +0x20.  [V 0x522450]
Unk_AimRecoilBase* sub_0522450();
extern bool g_15f5480;   // [V] only read, in player-aim-recoil.cpp (no writer found)

// ---- render-61: callees of TU 607 (src/unsorted/tu_0607.cpp, the game's message manager) ----
class Unk_PlayerJoypad;   // unk/gamelib-player.h
// player.cpp (TU 482, not reconstructed).  Output record of sub_04a4fb0 (0x30 bytes): cleared
// with one 32-byte store, then +0x20 = 0, +0x28 = -1, +0x2c = 0 [V 0x4a4fc4..0x4a4fdd].  Roles
// UNRESOLVED; +0x00 / +0x08 / +0x10 / +0x18 / +0x20 receive lookup results.
struct Unk_04a4fb0Out
{
    void*   m_00;   // +0x00 [V 0x4a503c]
    void*   m_08;   // +0x08 [V 0x4a5002]
    void*   m_10;   // +0x10 [V 0x4a505e]
    void*   m_18;   // +0x18 [V 0x4a507c]
    void*   m_20;   // +0x20 [V 0x4a509c]
    int32_t m_28;   // +0x28 [V] -1
    uint8_t m_2c;   // +0x2c [V]
    uint8_t pad_2d[3];
};
// Fills *pOut; bool result.  The caller passes the player's position as a second pointer
// [V 0x6140b7] that sub_04a4fb0 does not read [V abi: only rdi].
bool sub_04a4fb0(Unk_04a4fb0Out* pOut, const Unk_Vec4* pPos);   // 0x4a4fb0
// sub_07be4e0(player +0x1cb0, 0xa399fa92, false) [V 0x4a4f90].
bool sub_04a4f90(Character* pPlayer);   // 0x4a4f90
// The same joypad test, else the answer of the process g_15f5110 +0x198 to event 0x6a5be17f, ...
// [V 0x4a4e70] (not reconstructed).
bool sub_04a4e70(Character* pPlayer);   // 0x4a4e70
// player-inventory.cpp (TU 464, not reconstructed): false when the inventory (+0x11c0) slot
// +0x218, sub_04a5810, the +0x1138 object's slot +0x118 or a g_15f5110 +0x2e4 lookup says so
// [V 0x459b30].
bool sub_0459b30(Character* pPlayer);   // 0x459b30
// t1-player-strafe-state.cpp (TU 520, not reconstructed); called with the message manager's
// joypad (+0xd0) [V 0x61438c].
bool sub_04fdc60(Unk_PlayerJoypad* pPad);   // 0x4fdc60
// ---- end render-61 ----
// Appended by o55-gply-7 (cover-ap-tracker.cpp): player.cpp (TU 482), not reconstructed.  The
// player's vf_1a0 value, adjusted by a DC record looked up by id (+0x27d0, default 0x234be76d);
// float in xmm0.  Role [I]: a cover search scale. [V 0x4a4c20]
float sub_04a4c20(Character* pPlayer);

// ---------------------------------------------------------------------------
// Appended by o55-gply-8 for player/ground-move-update-for-strafe-move.cpp (TU 543).
// ---------------------------------------------------------------------------
// Player move settings record (DC; class name UNRESOLVED): +0x68 of the player state info of the
// current anim state (snapshot m_58), or of LookupPointer(0x3534aa56) when that is NULL.  Only
// the members TU 543 reads; roles [I].
struct Unk_PlayerMoveSettings
{
    uint8_t  pad_00[8];
    int32_t  m_08;            // +0x08 [V 0x539733] non-zero: always the ground move
    uint8_t  pad_0c[8];
    float    m_14;            // +0x14 [V 0x53cf82] phase passed to sub_09dc800
    uint8_t  pad_18[0x10];
    int32_t  m_alignMode;     // +0x28 [V 0x53aceb] 1-based align mode
    int32_t  m_alignModeAlt;  // +0x2c [V 0x53acf5] used instead when non-zero and the state's flag is set
    uint8_t  pad_30;
    uint8_t  m_31;            // +0x31 [V 0x53d912] keep the instance's horizontal position
    uint8_t  m_32;            // +0x32 [V 0x53d027] take the height from sub_09ce590
    uint8_t  pad_33;
    uint8_t  m_34;            // +0x34 [V 0x53cb2e] run the ground probe
};
// Holder of the settings pointer (snapshot m_58 / LookupPointer(0x3534aa56)).  [V 0x5395f0]
struct Unk_PlayerStateInfo
{
    uint8_t                       pad_00[0x68];
    const Unk_PlayerMoveSettings* m_68;   // +0x68 [V]
};
// player.cpp (TU 482), not reconstructed.  [V abi]
const Unk_PlayerStateInfo*    sub_04a0d80();                    // 0x4a0d80 LookupPointer(0x3534aa56)
const Unk_PlayerMoveSettings* sub_04a0890(Character* pPlayer);   // 0x4a0890 settings of the current state
void                          sub_04a4940(Character* pPlayer);   // 0x4a4940 copies the world locator to +0x2e10
// Ground probe of player.cpp (vtable 0x14ba1a0, slot 0 = 0x4b25e0; 0xf0 bytes), built and
// destroyed inline by its users [V 0x53cb27..0x53cb6e, 0x53ce60..0x53ce6e].  Roles [I].
class Unk_14ba1a0   // sub_0935bc0 / sub_0927c10: unk/game-object.h (included above)
{
public:
    Unk_14ba1a0()   // the fields are stored after the job constructor [V 0x53cb49..0x53cb6e]
    {
        sub_0935bc0((Unk_CastJob*)m_job);
        m_count = 0x10;
        m_e4 = 0.5f;
        m_e8 = 1.0f;
        m_ec = 0.6f;
    }
    ~Unk_14ba1a0() { sub_0927c10((Unk_CastJob*)m_job); }
    virtual bool sub_04b25e0(bool a);                 // +0x00 0x4b25e0 (result tested) [V abi]
    void         sub_04b2380(const Unk_Vec4& pos);    // 0x4b2380 start the probes around pos [I]

    uint8_t  pad_08[8];
    alignas(16) uint8_t m_job[0xd0];   // +0x10 [V] cast job (ctor sub_0935bc0, dtor sub_0927c10)
    int32_t  m_count;                  // +0xe0 [V] 0x10 probes [I]
    float    m_e4;                     // +0xe4 [V] 0.5
    float    m_e8;                     // +0xe8 [V] 1.0
    float    m_ec;                     // +0xec [V] 0.6
};
// player-collision.cpp (TU 473), not reconstructed; called on the player's collision (+0x1e30).
struct Unk_NdPlayerCollision;
NdGameObject* sub_0485ee0(Unk_NdPlayerCollision* pColl, Unk_Vec4 pos, float radius);   // 0x485ee0 [V abi] object near pos (BoundFrame +0xd0 read) [I]
float    sub_0483a20(Unk_NdPlayerCollision* pColl);   // 0x483a20 float +0x470
float    sub_0483a30(Unk_NdPlayerCollision* pColl);   // 0x483a30 float +0x474
// player-script.cpp (TU 478): true for a fixed set of state ids (switch).  [V 0x492bb0]
bool     sub_0492bb0(uint32_t id);
// TU 531 (thunk to TU 539 0x534fe0) and TU 539 (no path): player floats from the current anim
// state; sub_051ed50 below 1 selects the blend-in move.  [V 0x539720]
float    sub_051ed50(Character* pPlayer);   // 0x51ed50
float    sub_0534f90(Character* pPlayer);   // 0x534f90
// Debug switches of unknown owner (bytes; prints of TU 543).  [V 0x539dcf, 0x53cf0f]
extern uint8_t g_15f70f8;
extern uint8_t g_15f70f9;

// ---------------------------------------------------------------------------
// Appended by o55-gply-9 for player/throw-arc.cpp (TU 521).
// ---------------------------------------------------------------------------
// Debug switch of unknown owner (byte): draws the throw-arc cast jobs.  [V 0x50e241]
extern uint8_t g_15f3d20;
// photo-mode-manager.cpp (TU 370, not reconstructed): +0x74 != 0 or byte +0x68 [V 0x2f0ba0];
// g_158bf10 is the object throw-arc.cpp passes, its byte +0xd8 read there [V 0x50e7c3].
extern uint8_t g_158bf10[];
bool sub_02f0ba0(const void* pMgr);        // 0x2f0ba0
// Default effect name (a pointer in .data) used when the caller's name is NULL or "". [V 0x50e807]
extern const char* g_1520400;
// weapon/process-weapon-base.cpp (TU 684): +0x10 of the lookup of the weapon's id (+0x6e4) in
// the weapon's table, NULL when either is missing; float +0x18 read by 0x50dcd2.  [V 0x6c10f0]
const uint8_t* sub_06c10f0(void* pWeapon);   // 0x6c10f0
// player-move-mode.cpp (TU 468): record of the player's move mode (player +0x2528); byte +0x88
// read by 0x50ddf3.  [V 0x472b10]
const uint8_t* sub_0472b10(void* pMoveMode); // 0x472b10

// Appended by o55-gply-7 (player-climb-action.cpp): player.cpp (TU 482), not reconstructed.
// The player's move sequencer (+0x1e28) [V 0x49dc80]; the current state instance of the anim
// layer 0x7339d08c (or NULL) whose +0x0c is its state id [V 0x4a0f70, 0x573942].
class PlayerMoveSequencer;   // unk/gamelib-player.h
PlayerMoveSequencer* sub_049dc80(Character* pPlayer);   // 0x49dc80
void*                sub_04a0f70(Character* pPlayer);   // 0x4a0f70

// ---------------------------------------------------------------------------
// Appended by o55-gply-10 for player/process-character-sync.cpp (TU 562).
// ---------------------------------------------------------------------------
// ProcessCharacterSync [N: type registration 0x57eac0, parent NdGameObject, 0x400 bytes];
// vtable vt_14bf240 (206 slots: NdGameObject's 201 + 5 new).  It holds up to kMaxSyncChar (2)
// characters [N assert 'm_numChars < kMaxSyncChar'] and runs their per-bucket updates (vf_340 /
// vf_348 / vf_350) from its own (Process slot +0xa8, sub_057de20).  ProcessPlayerGrapple
// (vt_14c6d50, 0x420 bytes) derives from it.
class ProcessCharacterSync : public NdGameObject
{
public:
    ProcessCharacterSync()   // factory 0x57e840 clears only the handles [V]
    {
        m_hChars[0].m_pRec = 0;
        m_hChars[0].m_id = 0;
        m_hChars[1].m_pRec = 0;
        m_hChars[1].m_id = 0;
    }
    virtual ~ProcessCharacterSync();                             // +0x000 D1 0x57ea40, +0x008 D0 0x57ea50
    virtual void vf_58();                                        // +0x058 0x57ea30 request "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x57ddb0 Init
    virtual void vf_158();                                       // +0x158 0x57e300
    virtual void vf_340();                                       // +0x340 0x57ddf0 empty
    virtual void vf_348();                                       // +0x348 0x57de00 empty
    virtual void vf_350();                                       // +0x350 0x57de10 empty
    // --- slots introduced by ProcessCharacterSync ---
    virtual void vf_648();                                       // +0x648 0x57e470 characters' vf_340 + anim locator
    virtual void vf_650();                                       // +0x650 0x57e5e0 characters' vf_348
    virtual void vf_658();                                       // +0x658 0x57e710 characters' vf_350
    virtual void vf_660(Process* pChar);                         // +0x660 0x57ea70 empty; after RemoveCharacter(notify)
    virtual void vf_668(Process* pChar);                         // +0x668 0x57ea80 empty; after AddCharacter

    void AddCharacter(NdGameObject* pChar);                      // 0x57de50 [N assert function name]
    void RemoveCharacter(NdGameObject* pProcess, bool notify);   // 0x57dff0 [N assert function name]

    class Active;                                                // state "Active" (record g_15f77d8, priority 4) [N]

    enum { kMaxSyncChar = 2 };                                   // [N assert text; value V cmp 2]
    Unk_ProcessHandle m_hChars[kMaxSyncChar];   // +0x3b8 [V] handle {record, id} of each character
    U16               field_3d8[kMaxSyncChar];  // +0x3d8 [V] character's anim-data flag byte before AddCharacter
    U16               field_3dc[kMaxSyncChar];  // +0x3dc [V] character's anim-data +0x178 (low 16 bits) before AddCharacter
    U32               m_numChars;               // +0x3e0 [N assert text]
    U8                pad_3e4[0x1c];            // to 0x400 (factory size) UNRESOLVED
};
class ProcessCharacterSync::Active : public Unk_ProcessStateObj   // vtable 0x14bf8d0; Enter 0x7e9990 (NdGameObject's)
{
public:
    virtual ~Active();                                                // 0x57ea90 / 0x57eaa0
    virtual void Update();                                            // 0x57e8b0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x57ea00
};
extern Unk_TypeRecord  g_15f7748;   // type record "ProcessCharacterSync"
extern Unk_StateRecord g_15f77d8;   // ProcessCharacterSync "Active"
void sub_057de20(ProcessCharacterSync* self, U64 a1, U32 bucket);   // 0x57de20 Process slot +0xa8 body
void sub_057e290(ProcessCharacterSync* self, NdGameObject* pProcess); // 0x57e290 RemoveCharacter(p, true)
// process-character-sync-new.cpp (TU 484, not reconstructed): registers / unregisters pProcess in
// the anim manager's lists (pMgr: g_172ad80, unk/anim-layer.h); flags 0x1c here.  [V 0x4b9670 abi]
void sub_04b9670(void* pMgr, Process* pProcess, U32 flags);
// Previous/current pair copied before each process update (TU 1205's g_17697a0; same declaration
// as the private one in process.cpp).  [V 0x57e546]
extern U64 g_17697a0[2];

// ---------------------------------------------------------------------------
// Appended by o55-gply-10 for player/player-weapon-gets.cpp (TU 506).
// ---------------------------------------------------------------------------
class Unk_AnimStateLayer;   // unk/anim-layer.h
// weapon/process-weapon-base.cpp (TU 684, not reconstructed): the weapon's definition record.
// Only the members TU 506 reads.  [V 0x6bfbf0 abi; 0x4dfbea, 0x4dffbf]
struct Unk_WeaponDef
{
    uint8_t  pad_00[0xc];
    uint32_t m_kind;      // +0x0c [V] 0..14: selects the base / draw-holster overlays (names in TU 506)
    uint32_t m_subType;   // +0x10 [V] key of the sub-type overlay map 0x15b04faa
};
const Unk_WeaponDef* sub_06bfbf0(void* pWeapon);   // 0x6bfbf0
// player.cpp (TU 482, not reconstructed).  [V abi]
void*          sub_04a0d90(Character* pPlayer);   // 0x4a0d90 +0x58 of the snapshot of layer 0x7339d08c, else LookupPointer(0x3534aa56)
const uint8_t* sub_04a0f10(Character* pPlayer);   // 0x4a0f10 +0x58 of that record (fallback the same); floats +0x14 / +0x18 read in TU 506
uint32_t       sub_04a12f0(Character* pPlayer);   // 0x4a12f0 sub_06c11b0 of the player's slot +0x718 result, 0 without one
// .data float of unknown owner compared in 0x4df380.  [V 0x4df3d9]
extern float   g_1520268;
// player-weapon-gets.cpp (TU 506): byte switch read by 0x4df380 (defined there).  [V 0x4df3cd]
extern uint8_t g_15eac20;
bool    sub_04df030(Character* pPlayer);                          // 0x4df030
bool    sub_04df090(Unk_AnimStateLayer* pLayer);                  // 0x4df090
void    sub_04df120(Unk_AnimStateLayer* pLayer);                  // 0x4df120
void    sub_04df150(Unk_AnimStateLayer* pLayer, uint8_t value);   // 0x4df150
void    sub_04df180(Character* pPlayer, float f);                 // 0x4df180
void    sub_04df1b0(Character* pPlayer, float f);                 // 0x4df1b0
void    sub_04df1e0(Character* pPlayer, bool b);                  // 0x4df1e0
bool    sub_04df210(Character* pPlayer);                          // 0x4df210
void    sub_04df230(Character* pPlayer, bool b);                  // 0x4df230
bool    sub_04df260(Character* pPlayer);                          // 0x4df260
float   sub_04df280(Character* pPlayer);                          // 0x4df280
void    sub_04df380(Character* pPlayer);                          // 0x4df380
void    sub_04df420(Character* pPlayer);                          // 0x4df420
// The callers pass the player first; the three bodies ignore it [V 0x5586a3 0x5610dd 0x48761b].
void    sub_04df440(Character* pPlayer, float f);                 // 0x4df440
float   sub_04df450(Character* pPlayer);                          // 0x4df450
void    sub_04df460(Character* pPlayer, float f);                 // 0x4df460
float   sub_04df470(Character* pPlayer);                          // 0x4df470
void    sub_04df490(Character* pPlayer);                          // 0x4df490
float   sub_04df6c0(Unk_ProcessHandleRec* pWeaponRec, uint32_t weaponId, Character* pPlayer);   // 0x4df6c0 handle {rec, id} [V esi 32-bit]
float   sub_04df7f0();                                                             // 0x4df7f0
uint32_t sub_04df800(Unk_ProcessHandleRec* pWeaponRec, uint32_t weaponId, Character* pPlayer, uint32_t a); // 0x4df800
void    sub_04dfa60(Character* pPlayer, void* pWeapon, uint32_t holster);          // 0x4dfa60
void    sub_04dfae0(Character* pPlayer, const Unk_WeaponDef* pDef);                // 0x4dfae0
void    WeaponSetWeaponOverlayBase(Character* pPlayer, void* pWeapon);             // 0x4dfb70
void    WeaponSetWeaponOverlayDrawHolster(Character* pPlayer, const Unk_WeaponDef* pDef, uint32_t holster); // 0x4e0320
void    sub_04e0470(Character* pPlayer);                          // 0x4e0470
void    sub_04e04b0(Character* pPlayer);                          // 0x4e04b0
void    sub_04e04f0(Character* pPlayer, uint32_t v);              // 0x4e04f0
uint32_t sub_04e0520(Character* pPlayer);                         // 0x4e0520

// ---------------------------------------------------------------------------
// Appended by o55-gply-11 for player/player-move-scripted.cpp (TU 533).
// ---------------------------------------------------------------------------
#include "../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

// Scripted move object ('pScriptedMove' [N assert in SetMove]; class name UNRESOLVED).  Built in
// the player's scripted-move buffer (Unk_ScriptedMoveSlot).  Slots +0x28..+0x38 are inline
// bodies emitted in player-carry-strafe.cpp (TU 458: 0x441550, 0x4416a0, 0x4416b0), so the base
// is declared in a header there [I].  Signatures from the call sites in TU 533 [V]; roles [I].
class Unk_ScriptedMoveBase
{
public:
    virtual ~Unk_ScriptedMoveBase() {}                              // +0x00/+0x08 (D1 is a bare ret [V 0x521460])
    virtual void    Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 [V 0x520430]
    virtual Locator vf_18();                                        // +0x18 sret [V 0x5208b2]
    virtual bool    vf_20(Character* pPlayer);                      // +0x20 [V 0x520caa] true: finished [I]
    virtual bool    vf_28();                                        // +0x28 0x441550 [V 0x5208bb]
    virtual float   vf_30();                                        // +0x30 0x4416a0 [V 0x5208c7]
    virtual void    vf_38();                                        // +0x38 0x4416b0 (signature UNRESOLVED)
    virtual void    vf_40(Character* pPlayer);                      // +0x40 [V 0x5208a5]
    virtual void    vf_48(Character* pPlayer);                      // +0x48 [V 0x52097b]
    virtual bool    vf_50(Character* pPlayer);                      // +0x50 [V 0x520e8f]
};

// The player's scripted-move storage at player +0x28d0 [V 0x520490]: the move is built in
// m_buffer through m_heap.  Name UNRESOLVED; 'm_buffer' and 'SetMove' [N assert].
struct Unk_ScriptedMoveSlot
{
    uint8_t               m_buffer[0x100];   // +0x000 [N]
    AllocatorHeap         m_heap;            // +0x100 [V] bound to m_buffer (0x100 bytes)
    Unk_ScriptedMoveBase* m_pMove;           // +0x200 [V]

    void sub_0520330();                                            // destroy the move, rebind and push m_heap
    void sub_0520390();                                            // destroy the move
    void sub_05203c0();                                            // PopAllocator
    void SetMove(Unk_ScriptedMoveBase* pScriptedMove);             // 0x5203d0 [N assert]
    void sub_0520430(int64_t delta, uintptr_t lo, uintptr_t hi);   // relocate
};

// player-move-scripted.cpp (TU 533).
extern Unk_StateRecord g_15f5460;   // state record 'Player' / 'ScriptMove' [N registration 0x5214f0]
bool sub_0520320(Process* p);                                                  // request the ScriptMove state
void sub_0520490(Character* pPlayer, const BoundFrame& frame, bool b);          // start a scripted move at frame [I]

// player-move-mode.cpp (TU 468, not reconstructed): called on player +0x2528 with two byte
// arguments (0, 0) [V abi 0x473160]; return value unused.  Role UNRESOLVED.
void sub_0473160(void* pMoveMode, bool a, bool b);

// Appended by o55-gunk-1 for TU 539 (src/unsorted/tu_0539.cpp, no path).  Progress (0..1) of the
// current state's phase between its settings' start and end phases (sub_0534fe0, 8 callers),
// and the same for a given instance (sub_05350d0, inlined there).  [V 0x534fe0, 0x5350d0]
float    sub_0534fe0(Character* pPlayer);                       // 0x534fe0
float    sub_05350d0(const class Unk_AnimStateInstance* pInst);  // 0x5350d0

// Appended by o55-gunk-1 for TU 531 (src/unsorted/tu_0531.cpp, no path).  [V abi]
// player-move-mode.cpp (TU 468, not reconstructed), called on player +0x2528: an index for an
// overlay set id (sub_0472b10 passes it to 0x472930), and a float for (index, state id) read from
// a table of 12-byte entries (+0x148), a default when none matches.  Roles [I].
uint32_t sub_0472a20(void* pMoveMode, uint32_t setId);                    // 0x472a20
float    sub_0473fb0(void* pMoveMode, uint32_t index, uint32_t stateId);  // 0x473fb0
// t1-player-strafe-state.cpp (TU 520, not reconstructed): factory of the player's move action
// controller (operator new(0x1630); stored at player +0x1190 by 0x49db40).  Class UNRESOLVED.
void*    sub_0500180();                                                   // 0x500180
// TU 531 functions with callers outside the TU.  Roles [I]; the empty sub_051fb40 / sub_051fb50
// get rdi from their callers (0x518110, 0x4a74dd), never read: parameters UNRESOLVED.
void     sub_051ecf0();                                       // 0x51ecf0
bool     sub_051ed10(Character* pPlayer);                     // 0x51ed10 settings +0x20 == 1
bool     sub_051ed30(Character* pPlayer);                     // 0x51ed30 settings +0x24 == 1
void     sub_051ed60(Character* pPlayer, bool b);             // 0x51ed60 anim data +0x74
void     sub_051ed80(Character* pPlayer, float f);            // 0x51ed80 anim data +0x34c
float    sub_051edb0(Character* pPlayer);                     // 0x51edb0 anim data +0x34c
void     sub_051edd0(Character* pPlayer);                     // 0x51edd0
void*    sub_051fb30();                                       // 0x51fb30 -> sub_0500180
void     sub_051fb40();                                       // 0x51fb40 empty
void     sub_051fb50();                                       // 0x51fb50 empty

// Appended by o55-gmac-1 for player/player-move-scripted.cpp (TU 533).  [V abi]  Roles [I].
// player-move-scripted.cpp: start a scripted move at target, placed at the player and turned to
// face the target (callers: script natives player-turn-to, wait-player-turn-to).
void sub_0520590(Character* pPlayer, BoundFrame& target);   // 0x520590
// player-move-mode.cpp (TU 468, not reconstructed), called on player +0x2528:
void sub_04740f0(void* pMoveMode, bool b);   // 0x4740f0 stores b at +0x167 (stamps +0x160 when it turns on)
uint32_t sub_0472860(void* pMoveMode);       // 0x472860 (scripted move far from its target); o55-gply-12: returns a move mode id (tail call of slot +0x20 / sub_0472a20), was void
uint32_t sub_0472ec0(void* pMoveMode);       // 0x472ec0 (scripted move within its radius); o55-gply-12: returns a move mode id (slot +0x28 / sub_0472a20), was void
// player.cpp (TU 482, not reconstructed).
void sub_04b1590(Character* pPlayer);         // 0x4b1590 tail-calls the player's slot +0xac0
void sub_04a5c90(Character* pPlayer, bool b); // 0x4a5c90 (b tested with xor 1 [V 0x4a5eb5])
// player-active.cpp (TU 548, not reconstructed): common per-frame update of a Player state
// (rdi = the state; reads its m_pOwner) [V 0x54ca84].
void sub_054ca70(Unk_PlayerStateBase* pState);   // 0x54ca70

// Appended by o55-gply-12 for player/player-move-mode.cpp (TU 468).  [V abi]
// player.cpp (TU 482, not reconstructed): true when the clock stamp at +0x2dc8 is unset (<= 0
// after conversion) or reached (sub_0a750e0).  [V 0x4b2a90]
bool  sub_04b2a90(Character* pPlayer);                 // 0x4b2a90
// TU 553 (no path, not reconstructed): float +4 of sub_09fa7b0(anim control of pPlayer); the
// first argument (player +0x1e20 at the call) is never read.  [V 0x566450]
float sub_0566450(void* pUnused, Character* pPlayer);  // 0x566450

// Appended by o55-gunk-3 for TU 591 (src/unsorted/tu_0591.cpp, the Player::Melee state).  [V abi]
// player-move-mode.cpp (TU 468, not reconstructed here), called on player +0x2528: set the move
// mode (id from sub_0472860) [V 0x4724d4], and a bool setter (tested with test r14b [V 0x4730c0]).
void sub_04724c0(void* pMoveMode, uint32_t moveModeId);   // 0x4724c0
void sub_04730b0(void* pMoveMode, bool b);                // 0x4730b0
// Unidentified bss record (users in TUs 3, 73, 148, 408, 482, 513, 537, 548, 588, 589, 591):
// TU 591 reads byte +0x2d [V 0x5eb793].  Owner and type UNRESOLVED.
extern uint8_t g_15f8988[];
extern Unk_StateRecord g_15f8b48;   // state record 'Player' / 'Melee' [N registration 0x5eb9db]
bool sub_05eb200(Process* p);       // 0x5eb200 request the Player::Melee state

// Appended by o55-gply-13 for player/player-door.cpp (TU 547).  [V abi]
// player-move-mode.cpp (TU 468), called on player +0x2528 (same convention as the void* declarations
// above; the definitions take Unk_PlayerMoveMode*).
bool sub_0473060(void* pMoveMode);   // 0x473060
bool sub_0474040(void* pMoveMode);   // 0x474040
// player-interact.cpp (TU 492): scripted move towards an object (0x50 bytes,
// vtable 0x14bae70, 11 slots: D1 0x4c8930, D0 0x4c8940, Relocate 0x4c81f0 (empty, out of line),
// 0x4c8200, 0x4c8230, 0x4c8950, 0x4416a0, 0x4416b0, 0x4c8220, 0x4c8360, 0x441690).  Constructor
// 0x4c8010 [V]: handle of pObj at +0x08 (NULL pObj: empty handle), the target locator copied to
// +0x20 and its rotation then replaced (+0x30), +0x40 word cleared, +0x42 = 1.  Users 0x4c8a10,
// 0x538700, 0x538be0 and player-door.cpp 0x544af0 (all `operator new(0x50)`).  Name UNRESOLVED.
class Unk_14bae70 : public Unk_ScriptedMoveBase
{
public:
    Unk_14bae70(Character* pPlayer, const Locator& target, Process* pObj);   // 0x4c8010
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);       // +0x10 0x4c81f0
    // Slots defined in player-interact.cpp (o55-gply-16) [V vtable 0x14bae70]:
    virtual Locator vf_18();                       // +0x18 0x4c8200 the target locator
    virtual bool    vf_20(Character* pPlayer);     // +0x20 0x4c8230 within 0.25 m (XZ) [I]
    virtual bool    vf_28();                       // +0x28 0x4c8950 true
    virtual void    vf_40(Character* pPlayer);     // +0x40 0x4c8220 clears m_40 / m_41
    virtual void    vf_48(Character* pPlayer);     // +0x48 0x4c8360 'End' [N assert function name]

    Unk_ProcessHandle m_hObj;     // +0x08 [V 0x4c803b]
    U64               pad_18;
    Locator           m_target;   // +0x20 [V 0x4c8073]
    bool              m_40;       // +0x40 [V 0x4c81d5; tested by player-door.cpp 0x545c55]
    bool              m_41;       // +0x41 [V 0x4c81d5 word store]
    bool              m_42;       // +0x42 [V 0x4c81db]
};
static_assert(sizeof(Unk_14bae70) == 0x50, "Unk_14bae70 size");
#include "unk/gamelib-player.h"   // Unk_MoveAction
#include "unk/anim-layer.h"       // Unk_ArmIkChain, Unk_ArmIkRequest (o55-gply-16)
// player-interact.cpp (TU 492): a move action of 0x110 bytes (vtable
// 0x14baed8), constructor 0x4c8490 [V abi: rdi, rsi, rdx, ecx, r8d, r9].  Argument roles from
// player-door.cpp 0x54656c [I]: the player, the door, an animation id and a DC id of the door
// settings, and a pointer to a vector.  Fields used by player-door.cpp only.  Name UNRESOLVED.
class Unk_14baed8 : public Unk_MoveAction
{
public:
    Unk_14baed8(Character* pPlayer, Process* pObj, U32 a, U32 b, const Unk_Vec4* pVec);   // 0x4c8490

    // Layout and slots completed by o55-gply-16 from player-interact.cpp [V 0x4c8490, 0x4c8640]:
    // an arm IK chain on the player (arm index from b: 1 when b == 0x5a329348), solved each update
    // towards joint `a` of pObj moved by *pVec in the joint's frame.  vtable 0x14baed8, 12 slots:
    // D1 0x4c8960, D0 0x4c8980, 0x4c85a0, 0x4c85b0, 0x442160, 0x48f260, 0x48f270, 0x48f280,
    // 0x4c8640, 0x442340, 0x4c8600, 0x442350 (the last slot is new in this class; owner of the
    // empty 0x442350 in TU 458 UNRESOLVED).
    virtual ~Unk_14baed8();                                                // 0x4c8960 / 0x4c8980
    virtual void vf_10(void* pOwner);                                      // +0x10 0x4c85a0 (empty)
    virtual void vf_18(void* pOwner);                                      // +0x18 0x4c85b0 (empty)
    virtual void vf_40(void* pOwner);                                      // +0x40 0x4c8640 update
    virtual void sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi);  // +0x50 0x4c8600 relocate
    virtual void vf_58();                                                  // +0x58 0x442350 (TU 458)
    void sub_04c85c0();   // 0x4c85c0 first user: chain update (sub_0a17d80)
    void sub_04c85e0();   // 0x4c85e0 last user: chain write-back (sub_0a180d0)

    Unk_ArmIkChain    m_chain;       // +0x30 [V 0x4c84ef]
    float m_80;          // +0x80 [V player-door.cpp 0x5464ec] ramps from 0 to 1 (IK blend [V 0x4c8829])
    U8    pad_84[0xc];
    Unk_ArmIkRequest  m_ik;          // +0x90 [V 0x4c84fb]
    I32               m_d0;          // +0xd0 [V 0x4c85c0] user count of m_chain [I]
    U32               pad_d4;
    Unk_ProcessHandle m_hObj;        // +0xd8 [V 0x4c8522]
    U32               m_animId;      // +0xe8 [V 0x4c8542] joint name id of pObj (sub_07e00e0) [V 0x4c8757]
    U32               pad_ec;
    Unk_Vec4          m_offset;      // +0xf0 [V 0x4c856b]
    bool  m_100;         // +0x100 [V player-door.cpp 0x544abf] set to stop it [I]; ctor: a == 0
    U8    pad_101[3];
    union {
        U32   m_104;     // +0x104 [V player-door.cpp 0x54658d]
        float m_104f;    // +0x104 the same word as a float [V 0x4c8573 5.0f; 0x4c865f fade-out rate]
    };
    U8    pad_108[8];
};
static_assert(sizeof(Unk_14baed8) == 0x110, "Unk_14baed8 size");

// Appended by o55-gunk-4 for TU 592 (src/unsorted/tu_0592.cpp, melee utilities).  [V abi]
// process-melee-action.cpp (TU 588, not reconstructed).
float sub_05d2340(void* p, float f);                    // 0x5d2340 (the record object of sub_05d23c0)
bool  sub_05e3010(const uint32_t* a, const uint32_t* b);   // 0x5e3010 a[0] != 0 && a[0] == b[0] && a[1] == b[1]
const void* sub_05e3330();                              // 0x5e3330 &g_15f8aa8: type record class of the
                                                        //   melee action's snapshot (index +0x14) [V 0x5ed7b6]
Character*  sub_05d51a0(void* pMeleeAction);            // 0x5d51a0 slot +0x60 of the +0x240 object, NULL without
Unk_14c4430* sub_05e17c0(void* pMeleeAction, Process* p);   // 0x5e17c0 the +0x230 / +0x238 / +0x240 control of p
bool  sub_05e2ec0(void* pMeleeAction, Process* p);      // 0x5e2ec0
// player.cpp (TU 482, not reconstructed): slots +0x80 / +0x88 of the player's +0x1180 object.
bool  sub_04a0870(Process* pPlayer);                    // 0x4a0870 (false without the object)
void* sub_04af130(Process* pPlayer);                    // 0x4af130
// vehicle/horse.cpp (TU 648, not reconstructed): checked downcast (type test at 0x66835a). [V]
Process* sub_06682d0(void* p, uint32_t b);              // 0x6682d0
// TU 78 (no path, not reconstructed): an index (> 0, >= 2, >= 3 tested) of the difficulty
// settings; rdi = &g_15198f8 is not read.  [V 0x72e80]
struct Unk_15198f8;
int32_t sub_0072e80(const Unk_15198f8* pDifficulty);    // 0x72e80
// TU 592 functions not reconstructed, called from it: the melee status of p written to *pOut
// (+0 .. +0xc zeroed / written [V 0x5ed1e4, 0x5ed299]).  Field roles UNRESOLVED.
struct Unk_MeleeStatus
{
    uint32_t field_00;   // +0x00 [V] compared with Process::field_a8 by 0x5edbe0
    uint32_t field_04;   // +0x04 [V]
    uint32_t field_08;   // +0x08 [V]
    uint32_t field_0c;   // +0x0c [V]
};
void sub_05ed1d0(Process* p, Unk_MeleeStatus* pOut);    // 0x5ed1d0
// TU 592 (src/unsorted/tu_0592.cpp), called from other TUs.
bool sub_05ebde0(NdGameObject* pObj);                   // 0x5ebde0
bool sub_05ec140(bool def, const uint8_t* pRec, NdGameObject* pObj);   // 0x5ec140
float sub_05ec300(const uint8_t* pRec, float a, float b);              // 0x5ec300
float sub_05ec380(NdGameObject* pObj, uint32_t animId, float f);       // 0x5ec380
const void* sub_05ec450(StringId32 id, Process* a, Process* b);        // 0x5ec450
uint8_t sub_05ec7f0(Process* p);                         // 0x5ec7f0
bool sub_05ec880(Character* p);                          // 0x5ec880
void sub_05ecfe0(Character* p);                          // 0x5ecfe0
int32_t sub_05ed060(Character* p, Process* pOther);      // 0x5ed060
Character* sub_05ed0d0(Process* pExclude, Process* p);   // 0x5ed0d0
Unk_ProcessHandle sub_05ed730(Process* p);               // 0x5ed730
Unk_ProcessHandle sub_05ed840(Process* p);               // 0x5ed840
bool sub_05edb80(Process* p);                            // 0x5edb80
bool sub_05edbe0(Process* p);                            // 0x5edbe0
int32_t sub_05edc80(Process* p, int32_t damage);         // 0x5edc80

// Appended by o55-gply-14 (player-collision.cpp, TU 473).
// player.cpp (TU 482, not reconstructed): the polymorphic object at player +0x1180 (vtable
// UNRESOLVED).  sub_04a0870 / sub_04af130 call its slots +0x80 / +0x88; player-collision.cpp
// calls slot +0x98 (bool) [V 0x4839a1, 0x485e17].  Other slots UNRESOLVED.
class Unk_Player1180
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual void vf_48();
    virtual void vf_50();
    virtual void vf_58();
    virtual void vf_60();
    virtual void vf_68();
    virtual void vf_70();
    virtual void vf_78();
    virtual void vf_80();
    virtual void vf_88();
    virtual void vf_90();
    virtual bool vf_98();
};
static inline Unk_Player1180* Unk_PlayerObj1180(Process* pPlayer)   // INFERRED accessor
{
    return *(Unk_Player1180**)((uint8_t*)pPlayer + 0x1180);
}

// player-collision.cpp (TU 473): the player's collision object (player +0x1e30, built by
// Player::Player 0x49ce70 through the constructor 0x4864d0), derived from the nd-player-collision
// base (unk/gamelib-player.h).  Placeholder named after its vtable 0x14b8110 (33 slots: the 32
// base slots, then +0x100 0x483800).  sizeof 0x4a0 [V: the next player member is at +0x22d0].
// Overrides of base slots keep the base slot names.  Roles [I].
class Unk_CastJob;   // unk/ndphys.h
class Unk_14b8110 : public Unk_NdPlayerCollision
{
public:
    Unk_14b8110();                                                     // 0x4864d0
    virtual ~Unk_14b8110();                                            // +0x00 / +0x08 0x486660 / 0x486670
    virtual bool  vf_18();                                             // 0x4838e0
    virtual void  vf_20(NdLocatableObject* pObj);                      // 0x4858b0
    virtual void  vf_30(Unk_ProbeFilter28* pFilter, const Unk_Vec4& pos); // 0x486610
    virtual void  vf_58();                                             // 0x485c50
    virtual void  vf_60();                                             // 0x485c80
    virtual void  vf_68();                                             // 0x485c60
    virtual float vf_70() const;                                       // 0x483a40
    virtual float vf_78(int a) const;                                  // 0x483ab0
    virtual float vf_80() const;                                       // 0x483a20
    virtual float vf_88() const;                                       // 0x483a30
    virtual void  vf_98();                                             // 0x4862d0
    virtual float vf_b8() const;                                       // 0x4864c0
    virtual float vf_c0() const;                                       // 0x486640
    virtual float vf_c8() const;                                       // 0x486650
    virtual bool  vf_d8(Unk_ProcessHandle hTarget);                    // 0x485b70
    virtual Unk_ProcessHandle vf_e0(const Unk_Vec4& pos) const;        // 0x485c40
    virtual void  vf_e8();                                             // 0x483b10 (not reconstructed; signature UNRESOLVED)
    virtual void  vf_f0(Unk_ProbeFilter28* pFilter);                   // 0x4858c0
    virtual void  vf_100(Process* pOwner);                             // +0x100 0x483800 init

    Process* sub_0483850() const;                                      // 0x483850 the owner process (no callers)
    void     sub_04838f0();                                            // 0x4838f0
    bool     sub_0485800(Unk_CastJob* job, int32_t i, int32_t j);      // 0x485800 (no callers)
    void     sub_04858f0(Unk_ProbeFilter28* pFilter);                  // 0x4858f0
    void     sub_0485b80(Process* p);                                  // 0x485b80

    uint64_t pad_448;      // INFERRED: the base's tail (the first member of this class is at +0x450)
    uint64_t m_450;        // +0x450 [V ctor]
    Unk_Vec4 m_460;        // +0x460 [V 0x483835]
    float    m_470;        // +0x470 [V 0x48383d]
    float    m_474;        // +0x474 [V ctor]
    float    m_478;        // +0x478 [V 0x483828]
    bool     m_47c;        // +0x47c [V 0x48382e]
    uint8_t  pad_47d[0xb];
    float    m_488;        // +0x488 [V ctor] 0.5
    float    m_48c;        // +0x48c [V ctor] 0.5
    float    m_490;        // +0x490 [V ctor] 1.8
    float    m_494;        // +0x494 [V ctor] 1.05
    float    m_498;        // +0x498 [V ctor] 0
};
static_assert(offsetof(Unk_14b8110, m_450) == 0x450, "Unk_14b8110 layout");
static_assert(sizeof(Unk_14b8110) == 0x4a0, "Unk_14b8110 size");

// Appended by o55-gbeh-8 for ai/behavior/behavior-melee-approach.cpp (TU 148).  [V abi]; roles [I].
// player/melee/melee-magnet.cpp: the melee magnet of a process (NULL without one), and an update
// of a magnet with a settings id and the NPC (rdx dereferenced).
struct Process;
void* sub_05b1b60(Process* pProcess);                          // 0x5b1b60
void  sub_05b2d60(void* pMagnet, uint32_t id, Process* pNpc);   // 0x5b2d60

// Appended by o55-gply-16 for player/player-interact.cpp (TU 492).  Bss byte read (lea form [V
// 0x4c8dac]) only by 0x4c8a10, never written by code: when set, the interact controller walks the
// player to the object with a scripted move instead of interacting at once.  Defined in TU 492.
extern bool g_15ea968;

// Appended by o55-gply-16 for player/player-weapon-anim-control.cpp (TU 481).  The player's weapon
// anim control (player +0x10d0 [V 0x4a2ecd]): player.cpp 0x4a2350 builds the full one (factory
// 0x49aef0) or the empty one (0x49af60) on a flag, then calls slot 0 with the anim control, the
// player and a bool [V 0x4a2f12].  Unk_14b94e0 (8 bytes) has empty slots returning 0 / true
// (0x49c3b0..0x49c520); Unk_14b9410 (0x50 bytes) overrides all 24.  Making the empty class the
// base is INFERRED (no third vtable exists).  Names: FadeToState, SetHolstered from assert
// function strings [N]; Init, Relocate [I]; the rest placeholders by slot offset.
class Unk_14b94e0
{
public:
    virtual void     Init(void* pAnimControl, Process* pOwner, bool b);        // +0x00
    virtual void     FadeToState(uint32_t state, float blend, float addBlend); // +0x08
    virtual void     vf_10(uint32_t state, float blend, float addBlend);
    virtual bool     vf_18();
    virtual void     vf_20(float target, float time);
    virtual float    vf_28(bool b);
    virtual float    vf_30();
    virtual float    vf_38();
    virtual float    vf_40();
    virtual void     vf_48(float time);
    virtual void     vf_50(float time);
    virtual void     vf_58();
    virtual void     vf_60(bool b);
    virtual void     vf_68(uint32_t a, uint32_t b, bool c);
    virtual uint32_t vf_70();
    virtual uint32_t vf_78();
    virtual bool     vf_80();
    virtual void     Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);    // +0x88
    virtual uint32_t vf_90();
    virtual void     vf_98(float time);
    virtual void     vf_a0();
    virtual void     SetHolstered(uint32_t a);                                // +0xa8
    virtual void     vf_b0(uint32_t a);
    virtual void     vf_b8(bool b);
};

class Unk_14b9410 : public Unk_14b94e0
{
public:
    virtual void     Init(void* pAnimControl, Process* pOwner, bool b);
    virtual void     FadeToState(uint32_t state, float blend, float addBlend);
    virtual void     vf_10(uint32_t state, float blend, float addBlend);
    virtual bool     vf_18();
    virtual void     vf_20(float target, float time);
    virtual float    vf_28(bool b);
    virtual float    vf_30();
    virtual float    vf_38();
    virtual float    vf_40();
    virtual void     vf_48(float time);
    virtual void     vf_50(float time);
    virtual void     vf_58();
    virtual void     vf_60(bool b);
    virtual void     vf_68(uint32_t a, uint32_t b, bool c);
    virtual uint32_t vf_70();
    virtual uint32_t vf_78();
    virtual bool     vf_80();
    virtual void     Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual uint32_t vf_90();
    virtual void     vf_98(float time);
    virtual void     vf_a0();
    virtual void     SetHolstered(uint32_t a);
    virtual void     vf_b0(uint32_t a);
    virtual void     vf_b8(bool b);

    void*         m_pAnimControl;              // +0x08 [V 0x49af8a]
    Process*      m_pOwner;                    // +0x10 [V 0x49af8e] the player
    uint32_t      m_state;                     // +0x18 [V 0x49afd8] last FadeToState state
    uint32_t      m_layerId;                   // +0x1c [V 0x49b378] layer of the current state
    uint32_t      m_instanceId = g_1156a40;    // +0x20 [V 0x49af30, 0x49b0de]
    Unk_AnimTrack m_track;                     // +0x28 [V 0x49b5d6]
    bool          m_48;                        // +0x48 [V 0x49af92] Init argument
    bool          m_49;                        // +0x49 [V 0x49afb9] blocks FadeToState
};
static_assert(sizeof(Unk_14b9410) == 0x50, "Unk_14b9410 size");
Unk_14b94e0* sub_049aef0();   // 0x49aef0 new Unk_14b9410
Unk_14b94e0* sub_049af60();   // 0x49af60 new Unk_14b94e0

// ---------------------------------------------------------------------------
// Appended by o55-gply-17 for player/player-script.cpp (TU 478).  Class names are placeholders
// (no type registration); roles [I].
// ---------------------------------------------------------------------------
#include "unk/state-script.h"   // SsAnimate, Unk_SsAnimateController, Unk_SsAnimatePlayback

// The player's script animates (state-script animate, unk/state-script.h): the player's array at
// +0x1110 holds five of them, one per layer (constructed by player.cpp 0x4a2350 [V]).
// Gesture layers: vtable 0x14b8960 (17 slots), 0x170 bytes [V new 0x4a372a]; constructor 0x492740.
class Unk_14b8960 : public SsAnimate
{
public:
    Unk_14b8960(Process* pOwner, StringId32 layer);   // 0x492740
    virtual ~Unk_14b8960();                            // D1 0x494150, D0 0x494160 (TU 478)
    virtual Unk_SsAnimatePlayback* vf_38();           // +0x38 0x492890 GetPlayerScriptInfo
    virtual const void* vf_40(bool b);                // +0x40 0x4928a0 [N assert 'GetLookatScriptInfo']
    virtual bool vf_80();                             // +0x80 0x492920

    Process*               sub_0492770();             // 0x492770 the owner (no callers)
    Unk_SsAnimatePlayback* GetPlayerScriptInfo();     // 0x492780 [N assert]

    U64 field_168;   // +0x168 UNRESOLVED: not touched by TU 478; the size is 0x170 [V new 0x4a372a]
                     // and the full-body subclass's MoveActionController base is at +0x170 [V 0x49297a]
};

// Full-body layer ("base", 0x7339d08c): vtable 0x14b89f8 (19 primary slots) with the
// MoveActionController secondary base at +0x170 (vtable 0x14b8aa0, offset-to-top -0x170).
// 0x2a0 bytes [V new 0x4a36f0]; constructor 0x492960.
class Unk_14b89f8 : public Unk_14b8960, public MoveActionController
{
public:
    explicit Unk_14b89f8(Process* pOwner);           // 0x492960
    virtual ~Unk_14b89f8() {}                        // D1 0x494180, D0 0x4941c0; thunks 0x494220, 0x494260
    virtual bool vf_10();                            // +0x10 0x493f20
    virtual StringId32 HookGetPluggableStateId(const Unk_SsAnimateRequest& req, bool looping); // +0x48 0x4929c0
    virtual void vf_50(bool b);                      // +0x50 0x493f50
    virtual void vf_58();                            // +0x58 0x492a90 enter script state
    virtual void vf_60();                            // +0x60 0x492d20 [N log 'HookExitScriptState'] (not reconstructed)
    virtual bool HookFadeToState(const Unk_SsAnimateRequest& req, StringId32 stateId, bool additive,
                                 const BoundFrame* pApRef, U32* pFadeHandle);   // +0x68 0x4938d0 (not reconstructed)
    virtual bool vf_70();                            // +0x70 0x493f10 (body is a bare `ret`: not reconstructed)
    virtual U32  vf_78();                            // +0x78 0x494200
    virtual void Update();                           // +0x88 0x493f70 [N assert 'Update'] new slot
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x90 0x494210 (MoveActionController slot +0x18; thunk 0x4942a0)

    bool                  sub_0492c90();             // 0x492c90 (no callers)
    Unk_SsAnimateRequest* sub_04938c0();             // 0x4938c0 (no callers)
    void                  sub_0493fb0();             // 0x493fb0 (called by the Script state's Update)

    bool m_298;   // +0x298 [V 0x4929a8] cleared by the constructor and by vf_60
};
static_assert(sizeof(Unk_14b8960) == 0x170, "Unk_14b8960 size");
static_assert(sizeof(Unk_14b89f8) == 0x2a0, "Unk_14b89f8 size");

// The player's script animate controller (Unk_SsAnimateController, unk/state-script.h): a
// two-word object {vtable 0x14b8ae0, player} built on the stack by player-event-handler.cpp
// (0x57642d ...) for the animate events.  Slots 0/1 are the destructor pair (0x494120 `ret`,
// 0x494130 operator delete); the base declares them as plain pure slots, so they are left
// undefined here (UNRESOLVED: proposal to declare a virtual destructor in Unk_SsAnimateController).
class Unk_14b8ae0 : public Unk_SsAnimateController
{
public:
    explicit Unk_14b8ae0(Process* pPlayer) : m_pPlayer(pPlayer) {}   // [V 0x57642d]
    virtual void      vf_00();                                       // 0x494120 (D1)
    virtual void      vf_08();                                       // 0x494130 (D0)
    virtual Process*  GetOwner();                                    // +0x10 0x4926b0
    virtual void      GetIndices(Unk_SsAnimateIndices* pOut);        // +0x18 0x4926c0
    virtual SsAnimate* GetAnimate(I32 index);                        // +0x20 0x4926e0 [N assert 'GetController']
    virtual Unk_SsAnimateSimple* GetSimple(I32 index);               // +0x28 0x494140

    Process* m_pPlayer;   // +0x08 [N assert 'm_pPlayer']
};

// player-script.cpp: the locator of joint jointId of pObj's anim control (joint cache).  Callers
// 0x492d20 and the script native 0x526ab0.  [V 0x492ae0]
Locator GetPlayerJointLocator(NdGameObject* pObj, StringId32 jointId);   // 0x492ae0 [N assert]

// player.cpp (TU 482), not reconstructed; called by player-script.cpp.  [V abi]  Roles [I].
class Character;
void     sub_04b0550(Character* pPlayer);           // 0x4b0550
void     sub_04a0d50(Character* pPlayer, bool b);   // 0x4a0d50 (pPlayer goes to sub_07dcc00)
bool     sub_04a56a0(Character* pPlayer);           // 0x4a56a0 (8-bit result)
Process* sub_04a7500(Character* pPlayer);           // 0x4a7500 process of the handle at +0x1840/+0x1848, or NULL

// nearby-object-searcher.cpp (TU 510), not reconstructed: request block passed by pointer to
// 0x4e8b80 (which reads +0x00 and hands the block to 0x4e7530).  Members as the Script state's
// Update fills them [V 0x494ab0..0x494b5e]; roles UNRESOLVED.
struct Unk_NearbySearchRequest
{
    uint32_t       m_00;   // +0x00 player index (+0x27d4)
    uint32_t       pad_04;
    const Locator* m_08;   // +0x08 the player's world locator
    bool           m_10;   // +0x10 joypad command 0x42f684d3
    bool           m_11;   // +0x11 joypad command 0xf942d520
    bool           m_12;   // +0x12 joypad command 0xcace5954
    bool           m_13;   // +0x13 joypad command 0x4c92a407
    bool           m_14;   // +0x14 true
    uint8_t        pad_15[3];
    uint64_t       m_18;   // +0x18 0
    uint32_t       m_20;   // +0x20 0
    uint32_t       pad_24;
    float          m_28;   // +0x28 1.0
    uint32_t       m_2c;   // +0x2c 0
    uint16_t       m_30;   // +0x30 0
};
void sub_04e8b80(Unk_NearbySearchRequest* pReq);   // 0x4e8b80

// Appended by o55-gply-19 for player/player-throw-object.cpp (TU 487).
// TU 469 (no source path, not reconstructed): object embedded at +0x3a0 of the throw-object
// controller.  Constructor 0x476f30 [V]: two BoundFrames, 32-byte clear of +0xd0, +0xf0 = 0,
// +0xf1 = 0xff, handle +0x100 cleared, +0x114 = 0xc0000000.  Size INFERRED 0x120 (the
// controller's own bytes start at +0x4c0 = 0x3a0 + 0x120).  Roles UNRESOLVED.
struct Unk_476f30
{
    Unk_476f30();          // 0x476f30
    void sub_0477110();    // 0x477110 [V abi: rdi]; return value unused by TU 487 (type UNRESOLVED)

    BoundFrame        m_000;        // +0x000 [V 0x476f39; GetLocatorWs at 0x4bbf57]
    BoundFrame        m_060;        // +0x060 [V 0x476f42]
    uint8_t           pad_0c0[0x10];
    uint8_t           m_0d0[0x20];  // +0x0d0 [V 0x476f4b] cleared
    uint8_t           m_0f0;        // +0x0f0 [V] 0
    uint8_t           m_0f1;        // +0x0f1 [V] 0xff
    uint8_t           pad_0f2[0xe];
    Unk_ProcessHandle m_100;        // +0x100 [V 0x476f61; resolved by TU 487 0x4bbfc6]
    bool              m_110;        // +0x110 [V 0x4bbf80] returned by a TU 487 slot
    uint8_t           pad_111[3];
    uint32_t          m_114;        // +0x114 [V] 0xc0000000
    uint8_t           pad_118[8];
};

// player-throw-object.cpp (TU 487): state record 'Player' / 'ThrowObject' [N registration
// 0x4c0344] and its request (no callers or references found).
extern Unk_StateRecord g_15ea8c0;
bool sub_04ba7a0(Process* p);   // 0x4ba7a0

// player.cpp (TU 482) 0x49dc90, not reconstructed: the player's character settings record
// (LookupPointerInModule of Process +0x27d0 or 0x234be76d; asserts 'pSettings', message
// 'Could not find PlayerCharacterSettings with ID %s').  Only the field camera-interface.cpp
// reads.  Appended by o55-gply-21.
struct Unk_PlayerCharacterSettings
{
    uint8_t  pad_00[0x20];
    uint32_t field_20;   // +0x20 [V 0x28d5ee] id of a DC map (camera id remapping) [I]
};
const Unk_PlayerCharacterSettings* sub_049dc90(const Process* pPlayer);   // 0x49dc90

// Appended by o55-gply-22 for camera/camera-follow.cpp (TU 342).  [V abi]
// player-move-mode.cpp (TU 468), called on player +0x2528 (same void* convention as above; the
// definition takes Unk_PlayerMoveMode*): the move mode's slot +0x18 returns 4.  [V 0x472f90]
bool     sub_0472f90(void* pMoveMode);   // 0x472f90
// player-aim.cpp (TU 523, not reconstructed): slot +0xb8 of the aim object (player +0x1090)
// with 0x1000000, first vector of the result (sret).  [V 0x510f10]  Role [I]: aim point.
Unk_Vec4 sub_0510f10(void* pAim);        // 0x510f10
// player.cpp (TU 482, not reconstructed): screen index (<= 1, unsigned) -> bool.  [V 0x4ab1d0]
bool     sub_04ab1d0(uint32_t screen);      // 0x4ab1d0

// Appended by o55-gply-25 for player/player-heal.cpp (TU 459).  [V abi]
// player-targeting.cpp (TU 483, not reconstructed): record of a targetable in the per-player
// targeting table (g_1512a18 + player +0x27d4 * 0x43a0, unk/game-net.h), or NULL; player-heal.cpp
// reads its bytes +0x8b and +0x8c (bit 4).  [V 0x444e50]  Roles UNRESOLVED.
const U8*  sub_04b4140(U8* pTable, void* pTargetable, bool b);   // 0x4b4140
// weapon/process-weapon-base.cpp (TU 684, not reconstructed): the pointer at +0x18 of the DC
// record of `id` (sub_06bee50 map, sub_0bc4820), NULL when missing.  [V 0x6bf320]
const I32* sub_06bf320(StringId32 id);                          // 0x6bf320

// Appended by o55-weap-1 for weapon/shell-casing.cpp (TU 669).
// player.cpp (TU 482): same code as GetPlayer (0x49c630) and 0x4ab020 (one code hash): the process in
// slot `index` (0 or 1) of g_15e19a0 when its handle is live, else NULL; marks the access (+0x46).
// Return type [I]: shell-casing.cpp reads its BoundFrame (+0xd0).  [V abi: edi in, rax out]
NdGameObject* sub_04ab0c0(I32 index);   // 0x4ab0c0

// ---- render-74: nearby-object-searcher.cpp (TU 510) callees of the interaction-icon draw (TU 611
// 0x61a980), not reconstructed.  Prototypes from abi [V]; roles UNRESOLVED.
bool     sub_04e6dc0(Process* p, uint32_t screen);   // 0x4e6dc0 (al)
uint32_t sub_04e6ba0(Process* p);                    // 0x4e6ba0 (eax)
uint32_t sub_04e6c70(uint32_t id);                   // 0x4e6c70 (eax)
// ---- end render-74 ----

// ---- render-72 (TU 617) ----
// player-aim.cpp (TU 523) 0x510f50, not reconstructed: calls the aim object's slot +0xb8 with
// (b | 0x1000000), stores the 16-byte result's first vector in *pOut and returns the process of
// the handle that follows it (access-checked), or NULL [V].  Roles [I].
Process* sub_0510f50(void* pAim, Unk_Vec4* pOut, bool b);
// player-base.cpp (TU 465) 0x46ef40, not reconstructed: p when its type bit (g_15dfea8 +0x14) is
// set in its type table (+0x38), else NULL; NULL for NULL [V].  Checked downcast [I].
Character* sub_046ef40(Process* p);
// player-inventory.cpp (TU 464) 0x45a160, not reconstructed: item record of id (edi), or NULL; TU 617
// reads +0x10 (text id) and +0x18 (icon cell) [V 0x623abf..0x623ce1].
void*      sub_045a160(uint32_t id);
// player-inventory.cpp (TU 464) 0x45a0d0, not reconstructed: takes an id (edi) and returns a value
// in rax that TU 617 0x624375 ignores [abi].
void*      sub_045a0d0(uint32_t id);
// treasuremanager.cpp 0x69180, not reconstructed: record of id (esi); rdi is passed (TU 617 passes
// *g_156abe0) but never read [abi].  TU 617 reads +0x04, +0x2c (kind 2 / 4), +0x40.
void*      sub_0069180(void* p, uint32_t id);
// ---- end render-72 ----

// ---- render-78: player-base.cpp (TU 465) 0x4695b0, not reconstructed: float result in xmm0
// (rdi = character, rsi = net player tracker) [V abi, 0x469689].  TU 623 compares it with 1.0.
struct Unk_NetPlayerTracker;
float sub_04695b0(Character* p, Unk_NetPlayerTracker* t);
// ---- end render-78 ----

// ---- render-79: player-targeting.cpp (TU 483), called by TU 616 0x61e200 [V abi] ----
const void* sub_04b4140(const U8* pTable, void* pTargetable, bool b);   // 0x4b4140 record (+0x8c flags) or NULL
// ---- end render-79 ----

// ---- render-93: runtime-lights-collector.cpp (TU 24) ----
// Light fields of a flashlight slot.  Same 0x70-byte object as Unk_FlashlightSlot above (to be
// merged by its owner), read through the pointer at frame block +0x1b0 (sub_09b1f00) [V 0x31d8d].
// Roles [I].
struct Unk_FlashlightSlotLight
{
    float   m_00[4];     // +0x00 position (xyz used)
    float   m_10[4];     // +0x10 direction (xyz used)
    float   m_20[4];     // +0x20 colour
    float   m_30;        // +0x30 near distance
    float   m_34;        // +0x34 cone angle, degrees
    float   m_38;        // +0x38 inner cone angle, degrees
    float   m_3c;        // +0x3c radius
    uint8_t pad_40[0x10];
    uint8_t m_50;        // +0x50 also lights the particles (sub_08cfc70)
    uint8_t pad_51;
    uint8_t m_52;        // +0x52 light on
    uint8_t m_53;        // +0x53 torch: point light with the 'flashlightInfo' [N] record
    uint8_t pad_54[4];
    float   m_58;        // +0x58
    float   m_5c;        // +0x5c
    float   m_60;        // +0x60
    float   m_64;        // +0x64 intensity
    uint8_t pad_68[8];
};
// ---- end render-93 ----

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// player.cpp (TU 482), not reconstructed.
// The object at +0x11a0 answers one of several slots with true.  [V 0x4a5810]
bool sub_04a5810(Character* pPlayer);   // 0x4a5810
// TU 497 (src/unsorted/tu_0497.cpp).  pSelf is not read.
class Unk_AnimStateLayer;
struct Locator;
void sub_04cfeb0(void* pSelf, Character* pPlayer, const Unk_AnimStateLayer* pLayer, const Locator* pLoc,
                 Locator* pDelta, float scale);   // 0x4cfeb0
// ground-move-update-for-strafe-move.cpp (TU 543, defined there): move settings of an instance's state.
class Unk_AnimStateInstance;
const Unk_PlayerMoveSettings* sub_05395f0(const Unk_AnimStateInstance* pInst);   // 0x5395f0
// player.cpp (TU 482), not reconstructed.
void* sub_04a1310(Character* pPlayer);   // 0x4a1310 [V] sub_06c1070 of the slot +0x718 weapon, NULL without
bool  sub_04a5320(int32_t screen);       // 0x4a5320 [V] a camera of type g_158a9b0 is active on the screen
// player-stat-manager.cpp (TU 516), called on g_0015eed78.  Roles [I].
bool  sub_04f4e00(void* pStats, int32_t amount, uint32_t statId, uint32_t weaponId);   // 0x4f4e00 [V 4 args] return [I]
void  sub_04f5930(void* pStats, uint32_t weaponId);   // 0x4f5930 [V] count a shot of a weapon
bool  sub_04f6120(void* pStats, uint32_t statId);     // 0x4f6120 [V] clear a stat; false when unknown
// TU 532 (not reconstructed): recoil / movement tracker embedded at +0x210 of the fire controller.
// 0x74 bytes of state; role [I].
struct Unk_051fb80
{
    Unk_Vec4 m_00;       // +0x00 [V 0x51fdcc] previous camera direction
    float    m_10;       // +0x10 [V]
    float    m_14;       // +0x14 [V 0x520250]
    float    m_18;       // +0x18 [V 0x520260]
    float    m_1c;       // +0x1c [V]
    int32_t  m_20;       // +0x20 [V] frame stamp
    int32_t  m_24[20];   // +0x24 [V 0x520270] frame stamps of the last shots, newest first
};
void  sub_051fb80(Unk_051fb80* p);                       // 0x51fb80 reset
void  sub_051fbb0(Unk_051fb80* p, Character* pPlayer);   // 0x51fbb0 per-frame update
float sub_0520250(const Unk_051fb80* p);                 // 0x520250 m_14
float sub_0520260(const Unk_051fb80* p);                 // 0x520260 m_18
void  sub_0520270(Unk_051fb80* p);                       // 0x520270 record a shot
// .data pointer to g_15f5110.  [V 0x1512af0]
extern uint8_t* const g_1512af0;
// player-fire.cpp (TU 500): debug switches [V]; names by address.
extern bool g_15eaaa8;   // prints the fire anim speed
extern bool g_15eaaa9;   // disables PushFireAnim
// player-targeting.cpp (TU 483): per-screen target manager, table of two at 0x15e1f70 (stride
// 0x43a0 [V 0x4b9420]).  Assert names m_inited, m_numRayTargets, kMaxRays, m_spots.  Other members
// by offset, roles [I].
struct Unk_Targetable;   // unk/game-object.h
struct Unk_AimProfile;   // player-targeting.cpp (0x168 bytes)
struct Unk_TargetRecord   // 0x90 bytes [V]
{
    Unk_Vec4          m_lastPos;        // +0x00 [V]
    Unk_Vec4          m_10;             // +0x10 [V]
    int32_t           m_20;             // +0x20 [V] frame stamp
    uint32_t          pad_24;
    Unk_ProcessHandle m_hTarget;        // +0x28 [V]
    int32_t           m_state;          // +0x38 [V] 0, 1, 2
    int32_t           m_rayIndex;       // +0x3c [V]
    int32_t           m_spotRay[15];    // +0x40 [V]
    uint8_t           m_spots[15];      // +0x7c [N 'pCurrent->m_spots[ k ]']
    uint8_t           m_numSpots;       // +0x8b [V]
    uint8_t           m_flags;          // +0x8c [V] bit 0 on screen, 1 valid, 2 has a position, 3 no visible spot, 4 only blocked rays
    uint8_t           pad_8d[3];

    void sub_04b4010(Unk_Targetable* pTarget);   // 0x4b4010 start a record for a target (NULL: none)
};
// Limits of the target search 0x4b5ee0 (five floats, fifth argument or the weapon's values).
struct Unk_TargetSearchLimits
{
    float m_00;   // +0x00 [V] horizontal angle from the view direction, degrees
    float m_04;   // +0x04 [V] vertical angle, degrees
    float m_08;   // +0x08 [V] distance
    float m_0c;   // +0x0c [V] close distance
    float m_10;   // +0x10 [V] angle from the player's facing for close targets, degrees
};
// Settings of 0x4b8700 / 0x4b8930.  Roles [I] from the arithmetic.
struct Unk_TargetWeightSettings
{
    float    m_00, m_04;   // +0x00 [V] screen distance range (weight 1 to 0)
    uint32_t pad_08[2];
    float    m_10, m_14;   // +0x10 [V] world distance range
    float    m_18, m_1c;   // +0x18 [V] weights at its ends
    float    m_20;         // +0x20 [V] fall-off per second
    float    m_24;         // +0x24 [V] seconds until a target that is not visible counts 0
};
// Result of 0x4b7420 (sret).
struct Unk_TargetCrossing
{
    bool            m_00;        // +0x00 [V] found
    float           m_04;        // +0x04 [V] screen distance
    Unk_Targetable* m_pTarget;   // +0x08 [V]
    float           m_10;        // +0x10 [V] parameter on the reticle's movement
    float           m_14;        // +0x14 [V] parameter on the target's segment
    Unk_TargetCrossing() : m_00(false), m_04(3.40282347e+38f), m_pTarget(nullptr), m_10(0.0f), m_14(0.0f) {}
    Unk_TargetCrossing(const Unk_TargetCrossing& o)
        : m_00(o.m_00), m_04(o.m_04), m_pTarget(o.m_pTarget), m_10(o.m_10), m_14(o.m_14) {}
};
struct Unk_TargetManager
{
    Unk_TargetRecord* m_pRecords;       // +0x0000 [V] 0x80 records
    int32_t*          m_pWait;          // +0x0008 [V] 0x80 updates until a record's rays are cast again
    int32_t           m_count;          // +0x0010 [V]
    uint32_t          pad_14;
    Unk_ProcessHandle m_18;             // +0x0018 [V]
    int32_t           m_28;             // +0x0028 [V]
    uint32_t          pad_2c;
    Unk_ProcessHandle m_30;             // +0x0030 [V]
    Unk_Vec4*         m_pRayTargets;    // +0x0040 [V] kMaxRays
    uint32_t          m_numRayTargets;  // +0x0048 [N]
    uint32_t          pad_4c;
    alignas(16) uint8_t m_job[0xd0];    // +0x0050 [V] Unk_CastJob
    bool              m_inited;         // +0x0120 [N]
    uint8_t           pad_121[3];
    int32_t           m_player;         // +0x0124 [V] player / screen index
    bool              m_128;            // +0x0128 [V]
    bool              m_129;            // +0x0129 [V] read by the fire controller (spread forced to 0)
    uint8_t           pad_12a[6];
    void*             m_pFilter;        // +0x0130 [V] filter object (vtable 0x14ba2d8)
    uint64_t          pad_138;
    Unk_Vec4          m_points[0x200];  // +0x0140 [V]
    uint8_t           m_pointSpot[0x200];        // +0x2140 [V]
    Unk_ProcessHandle m_pointTarget[0x200];      // +0x2340 [V]
    uint32_t          m_numPoints;      // +0x4340 [V]
    float             m_4344;           // +0x4344 [V]
    float             m_4348;           // +0x4348 [V]
    uint32_t          m_434c;           // +0x434c [V]
    uint32_t          m_4350;           // +0x4350 [V] flags
    uint32_t          m_4354;           // +0x4354 [V] flags
    bool              m_4358;           // +0x4358 [V]
    uint8_t           pad_4359[7];
    Unk_ProcessHandle m_4360;           // +0x4360 [V]
    bool              m_4370;           // +0x4370 [V]
    bool              m_4371;           // +0x4371 [V]
    uint8_t           pad_4372[2];
    float             m_4374;           // +0x4374 [V] distance
    Unk_ProcessHandle m_4378;           // +0x4378 [V]
    int32_t           m_4388;           // +0x4388 [V] frame stamp
    int32_t           m_438c;           // +0x438c [V] frame stamp
    bool              m_4390;           // +0x4390 [V]
    bool              m_4391;           // +0x4391 [V]
    bool              m_4392;           // +0x4392 [V]
    uint8_t           pad_4393;
    int32_t           m_4394;           // +0x4394 [V] frame stamp
    int32_t           m_4398;           // +0x4398 [V] frame stamp

    Unk_TargetManager();    // inlined in 0x4b9420
    ~Unk_TargetManager();   // inlined in 0x4b4080
    void    Init(int32_t player);                                       // 0x4b4210 [N]
    void    sub_04b3f60();                                              // 0x4b3f60 default filter
    int32_t sub_04b40b0(const Unk_Targetable* pTarget) const;           // 0x4b40b0 its m_state, 0 without
    void    sub_04b4350();                                              // 0x4b4350 reset
    void    sub_04b4470();                                              // 0x4b4470 per-frame update
    void    sub_04b44b0();                                              // 0x4b44b0 read the ray results
    bool    sub_04b4dd0(int32_t ray, Unk_Targetable* pTarget);          // 0x4b4dd0 nothing but the target hit
    bool    sub_04b4ef0(const Process* p) const;                        // 0x4b4ef0 enemy of the player
    void    sub_04b4f40();                                              // 0x4b4f40 choose the next records
    void    sub_04b50e0(Character* pPlayer);                            // 0x4b50e0 add / remove records
    uint32_t GetOnScreenTargetPoints(Unk_Vec4* pPoints, Unk_ProcessHandle* pTargets, uint32_t maxPoints,
                                     uint8_t* pSpotKinds) const;        // 0x4b5480 [N]
    void    SetupRay(const Unk_Vec4& target, int32_t* pIndex);          // 0x4b5870 [N]
    void    sub_04b58f0();                                              // 0x4b58f0 set up and fire the rays
    void    sub_04b5b70(const Unk_Vec4& from);                          // 0x4b5b70 fire them
    void    sub_04b5c50(const Unk_Vec4& from);                          // 0x4b5c50 write the ray segments
    bool    sub_04b5e10(const Unk_Targetable* pTarget) const;           // 0x4b5e10 on screen
    void    sub_04b5e90(Unk_Targetable* pTarget);                       // 0x4b5e90 set m_18
    Unk_Targetable* sub_04b5ee0(bool a, bool b, bool facing, Unk_Targetable* pCurrent,
                                const Unk_TargetSearchLimits* pLimits, bool allowBlocked,
                                bool (*pAccept)(NdGameObject*)) const;  // 0x4b5ee0 best target
    bool    sub_04b6df0(const void* pCam, const Unk_Targetable* pTarget) const;   // 0x4b6df0 near the screen
    bool    sub_04b6f10(const void* pCam) const;                        // 0x4b6f10 only badly placed enemies near
    Unk_TargetCrossing sub_04b7420(const void* pCam, const Unk_Vec4& from, const Unk_Vec4& to);   // 0x4b7420
    uint32_t GetAllTargets(Unk_Targetable** ppTargets, uint32_t maxResults, bool offScreen) const;   // 0x4b78c0 [N]
    uint32_t sub_04b7a70(Unk_Targetable** ppTargets, uint32_t maxResults, bool offScreen,
                         bool skipBlocked) const;                       // 0x4b7a70 visible targets
    Unk_Targetable* sub_04b7c90(const void* pCam, const Unk_Vec4& a, const Unk_Vec4& b, Unk_Vec4* pScreen,
                                Unk_Vec4* pWorld, float maxDist) const;   // 0x4b7c90 body nearest to a screen segment
    void    sub_04b8070(const Unk_Vec4* pPos, float* pX, float* pY) const;   // 0x4b8070
    void    sub_04b80f0(const void* pCam) const;                        // 0x4b80f0 no effect (debug draw [I])
    void    sub_04b8170();                                              // 0x4b8170 target under the reticle
    float   sub_04b86f0() const;                                        // 0x4b86f0 m_4348
    void    sub_04b8700(const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                        const Unk_Vec4& b);                             // 0x4b8700 update m_4348
    float   sub_04b8930(const Unk_TargetRecord* pRecord, const Unk_Targetable* pTarget,
                        const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                        const Unk_Vec4& b) const;                       // 0x4b8930
    Unk_Vec4 sub_04b8b20(const Unk_TargetRecord* pRecord, const Unk_Targetable* pTarget,
                         const Unk_TargetWeightSettings* pSettings, const void* pCam, const Unk_Vec4& a,
                         const Unk_Vec4& b) const;                      // 0x4b8b20 always 0
    void    sub_04b8ca0();                                              // 0x4b8ca0
    void    sub_04b8cc0(bool on);                                       // 0x4b8cc0 flag 8
    void    sub_04b8ce0(bool on);                                       // 0x4b8ce0 flag 0x10
    void    sub_04b8d00(bool on);                                       // 0x4b8d00 flag 0x20
    void    sub_04b8d20(int32_t screen, float a, float b, float c);     // 0x4b8d20 reticle values to the HUD
    bool    sub_04b9020() const;                                        // 0x4b9020 last hit: m_4392, recent
    bool    sub_04b90f0() const;                                        // 0x4b90f0 last hit: m_4391, recent
    bool    sub_04b91c0() const;                                        // 0x4b91c0 last hit recent
    bool    sub_04b9380(const Unk_ProcessFrames& time) const;           // 0x4b9380 m_438c less than `time` ago
};
static_assert(sizeof(Unk_TargetRecord) == 0x90 && sizeof(Unk_TargetManager) == 0x43a0, "layout");
extern Unk_TargetManager g_15e1f70[2];   // 0x15e1f70
extern Unk_AimProfile* g_1520240[2];     // [V] current aiming profile of each player
extern bool g_1520250;                   // [V] records wait between ray casts
const Unk_AimProfile* sub_04b3b10(StringId32 id);          // 0x4b3b10 entry of the aiming profile list
bool    sub_04b3c40(int32_t screen);                       // 0x4b3c40 slot 0x1f0 of the screen's aim camera
void    sub_04b3c80(uint32_t player);                      // 0x4b3c80 choose the player's aiming profile
void    sub_04b3ec0(uint32_t player);                      // 0x4b3ec0 same
int32_t sub_04b3ed0(NdGameObject** ppOut, int32_t max);    // 0x4b3ed0 game objects with a targetable
bool    sub_04b6d70(const Process* p);                     // 0x4b6d70 dead Character / SimpleNpc [I]
struct  Unk_FeatureSeg;   // unk/feature.h
struct  Unk_Vec3;         // unk/mat33.h
bool    sub_04b71f0(const Unk_FeatureSeg* pA, const Unk_FeatureSeg* pB, float* pS, float* pT);   // 0x4b71f0
float   sub_04b7320(const Unk_FeatureSeg* pSeg, Unk_Vec3 p, float* pT);                          // 0x4b7320
bool    sub_04b93b0(const Process* p);                     // 0x4b93b0 Character or SimpleNpc
// Callees of TU 483 in other player files.
struct Unk_AimSettings;   // in-game-player-aim-settings.cpp (TU 486, file-local layout, 0x50 bytes)
extern uint8_t g_15ea780[];                                             // its Unk_AimSettings[2]
void sub_04ba5c0(Unk_AimSettings* pSettings, float angle, float angle2);   // 0x4ba5c0
void UpdateAiming4Settings(Character* pPlayer, Unk_AimProfile* pProfile, float a, float scale);   // 0x56b0b0 [N] (TU 556)
// TU 494 (src/unsorted/tu_0494.cpp, same prototypes as the definitions).
struct Unk_04ccb60_Rec;
uint8_t* sub_04ccb30(uint8_t* pProcess);                // 0x4ccb30 grenade magnet of a player / net character, or NULL
bool     sub_04ccb60(const Unk_04ccb60_Rec* pRay);      // 0x4ccb60 the ray of a ray caster is blocked [I]
// ---- end play-9 ----

// ---- play-10: player/commonactions.cpp (TU 480) and its header commonactions.h ----
// Common move actions: an action (Unk_CommonAction) owns up to three components, a move component,
// a finish condition and an update component [N 'ValidCommonActionComponent(this, m_pMove)',
// '... m_pFinishCondition)', '... m_pUpdate)'].  The four base names below are INFERRED from those
// member names; a component class is named after its vtable (address of slot 0).  The base slots
// are empty inline virtuals emitted in other TUs (addresses given) [V].
// Same classes as the partial views of unk/gamelib-player.h (kept for their users; merge proposed):
// Unk_14b9260 = Unk_CommonAction, Unk_14b93d0 = Unk_14b93e0, Unk_14b9008 = Unk_14b9018,
// Unk_14b8d98 = Unk_14b8da8, Unk_14b8cd8 = Unk_14b8ce8, the vtable 0x14b91d0 = Unk_14b91e0.
class Character;

// Move component: 6 slots.  The empty slot 0 has several bodies (one per class family), so it is
// INFERRED to be redeclared by them.
class Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer) = 0;                          // +0x00 start
    virtual void vf_08(Character*) {}                                    // +0x08 0x4582a0 (TU 462) update
    virtual void vf_10(Character*) {}                                    // +0x10 0x4582b0 (TU 462) update, mode 0
    virtual void vf_18(Character* pPlayer) = 0;                          // +0x18 move, mode 2
    virtual void vf_20(Character*) {}                                    // +0x20 0x4582d0 (TU 462) stop
    virtual void vf_28(intptr_t, uintptr_t, uintptr_t) {}                // +0x28 0x47acd0 (TU 471) relocate
};
// Finish condition: 3 slots; m_state is the action state it asks for.
class Unk_CommonFinishCondition
{
public:
    Unk_CommonFinishCondition() : m_state(0) {}
    virtual void vf_00(Character*) {}                                    // +0x00 0x455520 (TU 461) start
    virtual void vf_08(Character* pPlayer) = 0;                          // +0x08 check
    virtual void vf_10(intptr_t, uintptr_t, uintptr_t) {}                // +0x10 0x4423c0 (TU 458) relocate

    int32_t m_state;   // +0x08 [V] 0 running, 1 complete, 2 failed [V 0x49a40d..0x49a429]
};
// Update component: 7 slots.
class Unk_CommonUpdate
{
public:
    virtual void vf_00(Character* pPlayer) = 0;                          // +0x00 start
    virtual void vf_08(Character*) {}                                    // +0x08 0x458270 (TU 462) update
    virtual void vf_10(Character*) {}                                    // +0x10 0x4554d0 (TU 461) update, mode 0
    virtual void vf_18(Character*) {}                                    // +0x18 0x4554e0 (TU 461) update, mode 2
    virtual void vf_20(Character*) {}                                    // +0x20 0x4554f0 (TU 461)
    virtual void vf_28(Character*) {}                                    // +0x28 0x455500 (TU 461) stop
    virtual void vf_30(intptr_t, uintptr_t, uintptr_t) {}                // +0x30 0x455510 (TU 461) relocate
};
// commonactions.h: a component lies within 0x500 bytes of its action (same heap block) or is NULL.
bool ValidCommonActionComponent(const void* pAction, const void* pComponent);   // 0x49a600 [N assert text]

// The action: vtable 0x14b9270 (12 slots), 0x48 bytes.
class Unk_CommonAction : public Unk_MoveAction
{
public:
    Unk_CommonAction(Unk_CommonMove* pMove, Unk_CommonFinishCondition* pFinish, Unk_CommonUpdate* pUpdate)
        : Unk_MoveAction(kLinkLast), m_pMove(pMove), m_pFinishCondition(pFinish), m_pUpdate(pUpdate)   // inline at every user
    {
        ValidatePointers();
    }
    virtual ~Unk_CommonAction() {}                                        // 0x49a690 / 0x49a6a0; inline [V 0x447b50]
    virtual void vf_10(void* pOwner);                                     // 0x49a220
    virtual void vf_18(void* pOwner);                                     // 0x49a390
    virtual void vf_28(void* pOwner);                                     // 0x49a3e0
    virtual void vf_30(void* pOwner);                                     // 0x49a460
    virtual void vf_38(void* pOwner);                                     // 0x49a4b0
    virtual void vf_40(void* pOwner);                                     // 0x49a500
    virtual void sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi); // 0x49a530
    virtual void vf_58() {}                                               // +0x58 0x442350 (TU 458)
    void ValidatePointers();                                              // 0x49a280 [N]

    Unk_CommonMove*            m_pMove;              // +0x30 [N]
    Unk_CommonFinishCondition* m_pFinishCondition;   // +0x38 [N]
    Unk_CommonUpdate*          m_pUpdate;            // +0x40 [N]
};
static_assert(sizeof(Unk_CommonAction) == 0x48, "Unk_CommonAction size");

// Abstract action (slot +0x50 pure) that also requests a state: vtable 0x14b8d38.  No users of the
// constructor 0x497b70 found.
class Unk_14b8d38 : public Unk_MoveAction
{
public:
    Unk_14b8d38();                                // 0x497b70
    virtual ~Unk_14b8d38();                       // 0x49a8f0 / 0x49a900
    virtual void vf_10(void* pOwner);             // 0x49a910
    virtual void vf_18(void* pOwner);             // 0x49aaf0
    virtual void vf_28(void* pOwner);             // 0x49ab40
    virtual void vf_30(void* pOwner);             // 0x49abd0
    virtual void vf_38(void* pOwner);             // 0x49ac20
    virtual void vf_40(void* pOwner);             // 0x49ac70
    virtual void sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi) = 0;
    virtual void vf_58() {}                       // 0x442350 (TU 458)

    BoundFrame m_apRef;                           // +0x30
    uint32_t   m_stateId;                         // +0x90 [V 0x49a9b0] state to fade to
    uint32_t   m_finalStateId;                    // +0x94 [V 0x49aaac] else: final state to reach
    uint32_t   m_layerId;                         // +0x98 [V] 0x7339d08c
    Unk_CommonMove*            m_pMove;           // +0xa0 [V]
    Unk_CommonFinishCondition* m_pFinishCondition;// +0xa8 [V]
    Unk_CommonUpdate*          m_pUpdate;         // +0xb0 [V]
};
static_assert(sizeof(Unk_14b8d38) == 0xc0, "Unk_14b8d38 size");

// ---- finish conditions ----
// The layer reached the state found in the sequencer block 0x66be5a20.
class Unk_14b8c18 : public Unk_CommonFinishCondition
{
public:
    Unk_14b8c18();                          // 0x497810
    virtual void vf_08(Character* pPlayer); // 0x497830
    uint32_t m_layerId;                     // +0x0c
};
// The layer is in m_stateId.
class Unk_14b8c98 : public Unk_CommonFinishCondition
{
public:
    explicit Unk_14b8c98(uint32_t stateId); // 0x497990
    virtual void vf_08(Character* pPlayer); // 0x49a8b0
    uint32_t m_layerId;                     // +0x0c
    uint32_t m_stateId;                     // +0x10
};
// The layer was in m_stateId and left it.
class Unk_14b8cc0 : public Unk_CommonFinishCondition
{
public:
    explicit Unk_14b8cc0(uint32_t stateId); // 0x4979b0
    virtual void vf_08(Character* pPlayer); // 0x4979e0
    uint32_t m_stateId;                     // +0x0c
    uint32_t m_10;                          // +0x10 [V] 0; not read in this TU
    uint32_t m_layerId;                     // +0x14
    uint16_t m_wasInState;                  // +0x18 [V] 16-bit stores of 0 / 1
};
// Same without the +0x10 word.
class Unk_14b8ce8 : public Unk_CommonFinishCondition
{
public:
    explicit Unk_14b8ce8(uint32_t stateId);          // 0x497a30 (layer 0x7339d08c)
    Unk_14b8ce8(uint32_t stateId, uint32_t layerId); // 0x497a60
    virtual void vf_08(Character* pPlayer);          // 0x497a90
    uint32_t m_stateId;                              // +0x0c
    uint32_t m_layerId;                              // +0x10
    uint16_t m_wasInState;                           // +0x14
};
static_assert(sizeof(Unk_14b8ce8) == 0x18, "Unk_14b8ce8 size");
// The layer is in m_stateId with a phase of at least m_phase.
class Unk_14b8d10 : public Unk_CommonFinishCondition
{
public:
    Unk_14b8d10(uint32_t stateId, float phase);      // 0x497ae0
    virtual void vf_08(Character* pPlayer);          // 0x497b10
    uint32_t m_stateId;                              // +0x0c
    uint32_t m_layerId;                              // +0x10
    float    m_phase;                                // +0x14
    uint16_t m_18;                                   // +0x18 [V] 0; not read in this TU
};
class Unk_14b8f30 : public Unk_CommonFinishCondition
{
public:
    explicit Unk_14b8f30(uint32_t stateId);          // 0x498630
    virtual void vf_08(Character* pPlayer);          // 0x49ae00
    uint32_t m_stateId;                              // +0x0c
    uint32_t m_layerId;                              // +0x10
};

// ---- update components ----
// Fade a layer to a state on start.  The frame is used as ap-reference when one was given.
class Unk_14b8da8 : public Unk_CommonUpdate
{
public:
    Unk_14b8da8(uint32_t stateId, const BoundFrame* pApRef, float fadeIn, float f14, float f18,
                bool b1c, bool b1d);                                             // 0x497bf0
    Unk_14b8da8(uint32_t stateId, uint32_t layerId, const BoundFrame* pApRef, float fadeIn, float f14,
                float f18, bool b1c, bool b1d);                                  // 0x497c80
    virtual void vf_00(Character* pPlayer);                                      // 0x497d10

    uint32_t   m_stateId;      // +0x08
    uint32_t   m_layerId;      // +0x0c
    float      m_10;           // +0x10 fade time [I] (fade parameter +0xa4)
    float      m_14;           // +0x14 (fade parameter +0xa8)
    float      m_18;           // +0x18 (fade parameter +0xa0)
    bool       m_1c;           // +0x1c (fade parameter +0xc9 bit 2)
    bool       m_1d;           // +0x1d (fade parameter +0xc9 bit 3)
    uint32_t   m_instanceId;   // +0x20 [V] g_1156a40, then the started instance
    BoundFrame m_apRef;        // +0x30
    bool       m_hasApRef;     // +0x90
    uint8_t    m_mode;         // +0x91 [V] fade mode, low two bits used
};
static_assert(sizeof(Unk_14b8da8) == 0xa0, "Unk_14b8da8 size");
// The same after fading the layer itself in to m_94; constructed inline by its users.
class Unk_14b91e0 : public Unk_14b8da8
{
public:
    Unk_14b91e0(uint32_t stateId, uint32_t layerId, const BoundFrame* pApRef, float fadeIn, float f14,
                float f18, bool b1c, bool b1d, float f94)
        : Unk_14b8da8(stateId, layerId, pApRef, fadeIn, f14, f18, b1c, b1d), m_94(f94) {}
    virtual void vf_00(Character* pPlayer);          // 0x497e90
    float m_94;                                      // +0x94 [V] layer fade target
};
// The same, taking a transition of the current state when it has one.  Constructor not seen.
class Unk_14b9228 : public Unk_14b8da8
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x497f20
};
// commonactions.h: keep requesting a final state until the layer reaches it.  The constructor with
// the assert is inlined in 0x4978a0 and 0x497fb0 and names the class [N __FUNCTION__
// 'PlayerUpdateRequestAliasUntilTaken', line 0x14d].  vtable 0x14b8e48, 9 slots.
class PlayerUpdateRequestAliasUntilTaken : public Unk_CommonUpdate
{
public:
    PlayerUpdateRequestAliasUntilTaken(uint32_t desiredState, const BoundFrame* pApRef);   // 0x498070
    virtual void  vf_00(Character* pPlayer);                 // 0x49a630
    virtual void  vf_08(Character* pPlayer);                 // 0x49a640
    virtual void  vf_10(Character* pPlayer);                 // 0x4980f0
    virtual void  RequestDesiredState(Character* pPlayer);   // +0x38 0x498350 [N]
    virtual void* vf_40();                                   // +0x40 0x49a680 NULL: transition argument

    uint32_t   m_desiredState;   // +0x08 [N 'm_desiredState != INVALID_STRING_ID']
    uint32_t   m_layerId;        // +0x0c
    bool       m_taken;          // +0x10 [V] set once the layer is in the state (name INFERRED)
    BoundFrame m_apRef;          // +0x20
    bool       m_hasApRef;       // +0x80
    uint32_t   m_instanceId;     // +0x84
    uint32_t   m_88;             // +0x88 [V] +0x164 of the instance current at the last request
protected:
    // INFERRED tag: the second, asserting constructor (same arguments) used by the derived classes.
    struct Checked {};
    inline PlayerUpdateRequestAliasUntilTaken(uint32_t desiredState, const BoundFrame* pApRef, Checked);
};
// Overrides nothing; vtable 0x14b8df0.
class Unk_14b8df0 : public PlayerUpdateRequestAliasUntilTaken
{
public:
    Unk_14b8df0(uint32_t desiredState, const BoundFrame* pApRef);   // 0x497fb0
};
// First fades to m_stateId; the request is repeated only while that state is still current.
class Unk_14b8c40 : public PlayerUpdateRequestAliasUntilTaken
{
public:
    Unk_14b8c40(uint32_t stateId, uint32_t desiredState, const BoundFrame* pApRef, float f90, float f94);   // 0x4978a0
    virtual void vf_00(Character* pPlayer);          // 0x49a6e0
    virtual void vf_08(Character* pPlayer);          // 0x49a840
    uint32_t m_stateId;                              // +0x8c
    float    m_90;                                   // +0x90 (fade parameter +0xa4)
    float    m_94;                                   // +0x94 (fade parameter +0xa8)
};
static_assert(offsetof(Unk_14b8c40, m_stateId) == 0x8c, "Unk_14b8c40 layout");
// Request one named transition on start.
class Unk_14b8ea0 : public Unk_CommonUpdate
{
public:
    Unk_14b8ea0(uint32_t transitionName, const BoundFrame* pApRef);   // 0x4984d0
    virtual void vf_00(Character* pPlayer);          // 0x49ac80
    virtual void vf_08(Character* pPlayer);          // 0x49ac90
    void RequestDesiredState(Character* pPlayer);    // 0x49ae40 [N]
    uint32_t   m_transitionName;   // +0x08 [N 'm_transitionName != INVALID_STRING_ID']
    uint32_t   m_layerId;          // +0x0c
    BoundFrame m_apRef;            // +0x10
    bool       m_hasApRef;         // +0x70
};
// vtable 0x14b7fe0; slot 0 (0x482810) belongs to player-swim.cpp (TU 471).
class Unk_14b7fe0 : public Unk_CommonUpdate
{
public:
    Unk_14b7fe0(uint32_t stateId, const BoundFrame* pApRef, int b81, float f10, float f14);   // 0x498530
    virtual void vf_00(Character* pPlayer);          // 0x482810 (TU 471)
    uint32_t   m_stateId;       // +0x08
    uint32_t   m_layerId;       // +0x0c
    float      m_10;            // +0x10
    float      m_14;            // +0x14
    uint32_t   m_instanceId;    // +0x18
    BoundFrame m_apRef;         // +0x20
    bool       m_hasApRef;      // +0x80
    uint8_t    m_81;            // +0x81 [V] low byte of mode, e.g. 2 at 0x452f4c
};
class Unk_14b8ee8 : public Unk_CommonUpdate
{
public:
    Unk_14b8ee8(uint32_t stateId, const BoundFrame* pApRef, float f18, float f10, float f14);   // 0x4985b0
    virtual void vf_00(Character* pPlayer);          // 0x49aca0
    uint32_t   m_stateId;       // +0x08
    uint32_t   m_layerId;       // +0x0c
    float      m_10;            // +0x10 (fade parameter +0xa4)
    float      m_14;            // +0x14 (fade parameter +0xa8)
    float      m_18;            // +0x18 (fade parameter +0xa0)
    uint32_t   m_instanceId;    // +0x1c
    BoundFrame m_apRef;         // +0x20
    bool       m_hasApRef;      // +0x80
};
// Request the final state held by the sequencer block 0x66be5a20 on update.  vtable 0x14b9198;
// slot 0 (0x455430) belongs to player-edge.cpp (TU 461).  Constructor not seen.
class Unk_14b9198 : public Unk_CommonUpdate
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x455430 (TU 461)
    virtual void vf_08(Character* pPlayer);          // 0x497770
    BoundFrame m_apRef;         // +0x10
    bool       m_hasApRef;      // +0x70
};

// ---- move components ----
// Yaw the player to its own facing and move at the collision's velocity (empty slot 0x49a620).
class Unk_CommonMoveA : public Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x49a620
};
class Unk_14b8f58 : public Unk_CommonMoveA
{
public:
    Unk_14b8f58();                                   // 0x499d40 (0.6)
    explicit Unk_14b8f58(float f);                   // 0x499d60
    virtual void vf_18(Character* pPlayer);          // 0x499d80
    float m_08;                                      // +0x08 [V] ground probe +0xec
};
class Unk_14b8f98 : public Unk_CommonMoveA
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x498650
    bool m_08;                                       // +0x08 [V] move on the ground
};
class Unk_14b8fd8 : public Unk_CommonMoveA
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x498730
    bool  m_08;                                      // +0x08
    float m_0c;                                      // +0x0c [V] accumulated gravity speed
};
// Move by the animation delta (empty slot 0x458290, TU 462).
class Unk_CommonMoveB : public Unk_CommonMove
{
public:
    virtual void vf_00(Character*) {}                // 0x458290 (TU 462)
};
class Unk_14b9018 : public Unk_CommonMoveB
{
public:
    Unk_14b9018() : m_08(false) {}
    virtual void vf_18(Character* pPlayer);          // 0x498870
    bool m_08;                                       // +0x08
};
class Unk_14b9058 : public Unk_CommonMoveB
{
public:
    Unk_14b9058() : m_08(false), m_09(false) {}      // [V inline 0x5a4b86..0x5a4b98]
    virtual void vf_18(Character* pPlayer);          // 0x498dd0
    bool m_08;                                       // +0x08
    bool m_09;                                       // +0x09
};
class Unk_14b9098 : public Unk_CommonMoveB
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x499090
};
class Unk_14b90d8 : public Unk_CommonMoveB
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x4993a0
    bool m_08;                                       // +0x08
};
class Unk_14b9118 : public Unk_CommonMoveB
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x4995e0
    bool     m_08;                                   // +0x08
    Unk_Vec4 m_rot;                                  // +0x10 [V] rotation the delta is expressed in
};
class Unk_14b9158 : public Unk_CommonMoveB
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x499810
    bool     m_08;                                   // +0x08
    Unk_Vec4 m_rot;                                  // +0x10
};
// The family whose empty slot 0 is emitted in player-script.cpp (0x4942b0).
class Unk_CommonMoveC : public Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x4942b0 (TU 478)
};
class Unk_14b92e0 : public Unk_CommonMoveC
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x4989b0
};
class Unk_14b9360 : public Unk_CommonMoveC
{
public:
    virtual void vf_18(Character* pPlayer);          // 0x498c70
};
class Unk_14b9320 : public Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x49a6b0
    virtual void vf_18(Character* pPlayer);          // 0x498af0
};
class Unk_14b93a0 : public Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x49a6c0
    virtual void vf_18(Character* pPlayer);          // 0x499a40
};
class Unk_14b93e0 : public Unk_CommonMove
{
public:
    virtual void vf_00(Character* pPlayer);          // 0x49a6d0
    virtual void vf_18(Character* pPlayer);          // 0x499b30
};
// ---- end play-10: commonactions ----

// ---- play-1: player.cpp (TU 482) functions called by weapon/process-weapon-base.cpp, not reconstructed ----
// +0x1088 object's slot +0x118 (weaponId): a weapon whose sub_06c1220 is not 2 [V 0x4a1330].
bool sub_04a1330(Process* pPlayer, U32 weaponId, U32 a2);                    // 0x4a1330 (a2 not read)
// Result inverted from slot +0xe8 of the +0x11c0 object for the weapon's ammo id [V 0x4a1360].
bool sub_04a1360(Process* pPlayer, U32 weaponId);                            // 0x4a1360
// true unless the event 0x5c514121 to the net manager answers non-zero [V 0x4a1410]; pDef not read.
bool sub_04a1410(Process* pPlayer, const void* pDef, U32 weaponId);          // 0x4a1410
// ---- end play-1 ----

// ---- play-7: PlayerBase (player-base.cpp, TU 465) ----
// PlayerBase [N type record g_15dfea8 "PlayerBase", parent "Character"]: vtable 0x14b6888, 317 slots
// (0x000..0x9e0), abstract (the factory returns NULL).  Subclasses: NetCharacter (vtable 0x14b04a8)
// and Player (vtable 0x14b95b0, 376 slots, size 0x2e40).  Offsets [V] from the constructor 0x4677c0
// and Init 0x467a80 unless noted; names [N] only where an assert text names the member.
#include "unk/facts.h"          // FactDictionary
#include "unk/nav.h"            // Unk_NavId, Unk_NavMeshHandle
struct Unk_Bitmap2d128;             // unk/ndlib-util.h
struct Unk_ExposureMapObserver;     // unk/search-map.h
struct Unk_PositionHistory;         // unk/game-ai.h
class  Unk_PlayerDismemberment;     // unk/game-ai.h
class  Unk_14eb448;                 // unk/anim-layer.h
struct Unk_NetArmorDef;             // unk/game-net.h
struct Unk_NetAttack;               // unk/game-net.h
struct Unk_CustomPart;              // unk/game-net.h

// Prop control: gamelib/gameplay/nd-prop-control.cpp (TU 784, vtable 0x14dc160) and the game's
// subclass (game/prop-control.cpp, TU 90, vtable 0x147d3a0).  Both classes are private to their files
// (and copied in npc-stand-in.cpp); here under other names, with the members the player code calls.
// Proposal: one shared declaration in unk/game-object.h.
class Unk_PropCtrlBase
{
public:
    Unk_PropCtrlBase();                                            // 0x7a80a0
    virtual ~Unk_PropCtrlBase();
    virtual U32        vf_10(U32 value);
    virtual StringId32 vf_18(const Unk_SpawnInfo_14ed1f0* pInfo);
    virtual bool       vf_20(U32 type);
    virtual Process*   vf_28(const void* pDef, const void* pArgs);

    void       sub_07a8100(const void* pResolvedLook);             // 0x7a8100 append the look's prop sets
    bool       sub_07a8120(Process* pOwner, const Unk_SpawnInfo_14ed1f0* pInfo, I32 extraCapacity);   // 0x7a8120 'Init' [N]
    void       sub_07a8670(I64 delta, uintptr_t lo, uintptr_t hi); // 0x7a8670 relocate
    void       sub_07a8840();                                      // 0x7a8840 spawn the props
    void       sub_07a8c90();                                      // 0x7a8c90 kill the props
    I32        sub_07a96d0(U32 type) const;                        // 0x7a96d0 index of a type, -1
    Process*   sub_07a9990(I32 index) const;                       // 0x7a9990 prop process
    const U8*  sub_07a9a80(I32 index) const;                       // 0x7a9a80 prop definition
    void       sub_07aa040(Process* pProp);                        // 0x7aa040 forget a prop
    StringId32 sub_07aa7a0(U32 type) const;                        // 0x7aa7a0
    void       sub_07aaa10(U32 type);                              // 0x7aaa10

    U8  pad_08[0x30];
    U32 m_size;        // +0x38 [N 'm_storedProps' size in TU 784]
    U8  pad_3c[0x1c];
};
class Unk_GamePropCtrl : public Unk_PropCtrlBase   // vtable 0x147d3a0, 0x58 bytes
{
public:
    Unk_GamePropCtrl() {}                                          // inlined at 0x467ea8
    virtual ~Unk_GamePropCtrl();
    virtual U32        vf_10(U32 value);                           // 0x88850
    virtual bool       vf_20(U32 type);                            // 0x88510
    virtual Process*   vf_28(const void* pDef, const void* pArgs); // 0x88530
    bool sub_00887f0();                                            // 0x887f0
};

// TU 514 (no path): helper object of PlayerBase +0x5e8 (vtable 0x14bbd98, 0x48 bytes, created by
// sub_04f0820).  Slot roles [V] from the calls in player-base.cpp.
class Unk_14bbd98
{
public:
    virtual void vf_00();                                          // +0x00 0x4f0af0 init
    virtual void vf_08(class PlayerBase* pPlayer);                 // +0x08 0x4f0b60 destroy
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);     // +0x10 0x4f0ba0 relocate
    virtual void vf_18();                                          // +0x18 0x4f0bc0
    virtual void vf_20(class PlayerBase* pPlayer);                 // +0x20 0x4f0c20 update
};
Unk_14bbd98* sub_04f0820();                                        // 0x4f0820

// Frame stamps and 8-byte ids whose default constructor clears them [V 0x467805..0x46784e].
struct Unk_PlayerStamp
{
    I32 m_frame;
    Unk_PlayerStamp() : m_frame(0) {}
};
struct Unk_PlayerNavId : public Unk_NavId
{
    Unk_PlayerNavId() { m_index = 0; m_iPoly = 0; m_unique = 0; }
};

// Net armor state (PlayerBase +0x6d0: two of them in network games), 0x18 bytes.
struct Unk_PlayerArmor
{
    const Unk_NetArmorDef* m_pDef;     // +0x00 [V]
    I32                    m_hits;     // +0x08 [V] hits left (unsigned compare, set from the definition's +0x24)
    I32                    field_0c;   // +0x0c [V] -1
    I32                    m_numMeshes;// +0x10 [V] (I32)ceil(sub_003bc50 / definition +0x18)
    U8                     field_14;   // +0x14 [V] armor equipped with a definition
    U8                     pad_15[3];

    Unk_PlayerArmor() : m_pDef(NULL), m_hits(0), field_0c(-1), m_numMeshes(0), field_14(0) {}
    void Set(const Unk_NetArmorDef* pDef, I32 hits, I32 n, bool b)   // INFERRED helper
    {
        m_pDef = pDef; m_hits = hits; field_0c = -1; field_14 = b; m_numMeshes = n;
    }
};

// Customisation chosen for a network character, copied from the spawn argument (0x28 bytes) [V 0x467e8a].
struct Unk_PlayerCustomConfig
{
    U8  m_type;          // +0x00 [N 'type' in InitCustomLook]
    U8  field_01;        // +0x01 [V] second index argument of GetPart
    U8  m_parts[5];      // +0x02; the part index of a slot is the byte at +0x00 + sub_03e72e0(slot)
    U8  m_voice;         // +0x07 [N 'voiceSelection']
    I32 m_colors[8];     // +0x08 + sub_03e72e0(slot) * 4: tint index

    I32 PartIndex(I32 category) const { return ((const U8*)this)[category]; }
};
// Spawn argument (Unk_ProcessSpawnInfo +0x28) of a PlayerBase.
struct Unk_PlayerSpawnArgs
{
    Unk_PlayerCustomConfig m_custom;   // +0x00 [V]
    U32                    field_28;   // +0x28 [V]
    U32                    field_2c;   // +0x2c [V]
    U8                     field_30;   // +0x30 [V] bit 0 custom player, bit 1 menu look
};

// Custom look, PlayerBase +0x728: 13 slots of up to 5 meshes.
struct Unk_PlayerCustomMesh   // 0x10 bytes, copied from the part's mesh list
{
    U64 field_00;
    U32 m_meshId;    // +0x08
    U32 field_0c;
};
struct Unk_PlayerCustomLook
{
    U32                  m_voiceId;        // +0x728
    U32                  pad_72c;
    Unk_PlayerCustomMesh m_mesh[13][5];    // +0x730
    U32                  m_b40[13][5];     // +0xb40 part list +0x10 (look mesh +0x28)
    U32                  m_c44[13][5];     // +0xc44 part list +0x18 (look mesh +0x2c)
    U8                   m_hidden[13][5];  // +0xd48 part list +0x20 (look mesh +0x24)
    U32                  m_tintId[13];     // +0xd8c
    I32                  m_tintIndex[13];  // +0xdc0
    bool                 m_hasTint[13];    // +0xdf4
    U32                  m_e04[13];        // +0xe04
    U32                  m_propSetId[13];  // +0xe38

    void Clear();         // inlined everywhere; defined in player-base.cpp
};
static_assert(offsetof(Unk_PlayerCustomLook, m_tintId) == 0xd8c - 0x728, "custom look layout");
static_assert(offsetof(Unk_PlayerCustomLook, m_propSetId) == 0xe38 - 0x728, "custom look layout");

class PlayerBase : public Character
{
public:
    PlayerBase();                                                // 0x4677c0 [N: DB name]
    virtual ~PlayerBase();                                       // +0x000 D1 0x468de0, +0x008 D0 0x468ec0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x469350
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x467a80 'Init' [N]
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x4690b0
    virtual void vf_158();                                       // +0x158 0x46a570
    virtual U64  vf_208();                                       // +0x208 0x3ae0f0 (TU 408) &m_facts
    virtual U32  vf_210();                                       // +0x210 0x46ca80 refresh m_facts
    virtual U64  vf_258(U64 a1, U64 a2);                         // +0x258 0x46cf40 (Locator sret, see body)
    virtual U32  vf_260();                                       // +0x260 0x46ac80 look id
    // +0x268 0x46ace0: overrides vf_268, whose U32 placeholder result cannot carry the pointer (proposal).
    struct Unk_Look* CreateCustomLook();                         // +0x268 0x46ace0 [N assert function name]
    virtual void vf_288();                                       // +0x288 0x46c6e0
    virtual void vf_298(U64 a1, U32 a2);                         // +0x298 0x46ee70
    virtual void vf_2f8(U64 a1);                                 // +0x2f8 0x46a760
    virtual void vf_340();                                       // +0x340 0x469750
    virtual void vf_378(U64 a1);                                 // +0x378 0x46abe0 'SetupAttachSystem' [N]
    virtual U32  vf_380(U64 a1);                                 // +0x380 0x46ac40
    virtual U32  vf_460();                                       // +0x460 0x46a6b0
    virtual U32  vf_4e8();                                       // +0x4e8 0x46ef20
    virtual U32  vf_4f0();                                       // +0x4f0 0x3ae120 (TU 408) 3
    virtual U32  vf_4f8(U64 a1);                                 // +0x4f8 0x46bab0
    virtual void vf_500();                                       // +0x500 0x46cf10
    virtual U64  vf_5c0(U64 a1);                                 // +0x5c0 0x46c720
    virtual U32  vf_5e0(U64 a1, U64 a2);                         // +0x5e0 0x468ee0 'InitializeDrawControl' [N]
    virtual void vf_610(U32 a1);                                 // +0x610 0x468fd0
    virtual U32  vf_668() = 0;                                   // +0x668 pure again
    // +0x6c0 0x46a710: overrides vf_6c0, declared void in Character; the real result is a bool (proposal).
    bool sub_046a710();                                          // +0x6c0 0x46a710 dead [I]
    virtual bool vf_6c8();                                       // +0x6c8 0x46a6c0
    virtual U32  vf_708();                                       // +0x708 0x46a6a0
    virtual U64  vf_780();                                       // +0x780 0x3ae170 (TU 408) m_pDismemberment
    virtual U64  vf_788();                                       // +0x788 0x3ae180 (TU 408) m_pDismemberment
    virtual void vf_8e0(U64 a1, U64 a2);                         // +0x8e0 0x46d040
    virtual U32  vf_8e8();                                       // +0x8e8 0x3ae280 (TU 408) m_numArmor
    virtual U64  vf_8f0();                                       // +0x8f0 0x3ae290 (TU 408) m_pArmor
    // --- slots introduced by PlayerBase (0x928..0x9e0); pure ones from the NetCharacter / Player bodies ---
    virtual U32  vf_928();                                       // +0x928 0x469010 spawn the props
    virtual U32  vf_930() = 0;                                   // +0x930 create the composite body [I] (NetCharacter 0x3ab430)
    virtual float vf_938() = 0;                                  // +0x938 noise scale factor [V 0x46a89a]
    virtual float vf_940();                                      // +0x940 0x46c8a0 noise scale [V]
    virtual bool vf_948() = 0;                                   // +0x948
    virtual bool vf_950() = 0;                                   // +0x950 stamps field_5fc [V 0x46977a]
    virtual bool vf_958() = 0;                                   // +0x958
    virtual bool vf_960() = 0;                                   // +0x960
    virtual U32  vf_968();                                       // +0x968 0x3ae2b0 (TU 408) 0
    virtual bool vf_970() = 0;                                   // +0x970
    virtual bool vf_978();                                       // +0x978 0x3ae2c0 (TU 408) false
    virtual void vf_980(Unk_ExposureMapObserver* pOut, Unk_NavMeshHandle hMesh);   // +0x980 0x46a640
    virtual void vf_988(U32 lookId);                             // +0x988 0x46c330 queue a model swap to another look
    virtual void vf_990();                                       // +0x990 0x46bd60 'InitForSetModel' [N]
    virtual Process* vf_998(I32 index) = 0;                      // +0x998 object 0..6 (weapons [I])
    virtual void vf_9a0(U64 a1, U32 a2) = 0;                     // +0x9a0 tail call of vf_298
    virtual Process* vf_9a8() = 0;                               // +0x9a8
    virtual Process* vf_9b0() = 0;                               // +0x9b0
    virtual bool vf_9b8(I32 part);                               // +0x9b8 0x46dbf0 equip armor part 0 / 1
    virtual bool vf_9c0(I32 part);                               // +0x9c0 0x46dd60 remove armor part 0 / 1
    virtual float vf_9c8(I32 part);                              // +0x9c8 0x46ddd0 armor left, 0..1
    virtual const void* vf_9d0() = 0;                            // +0x9d0 DC list of limb joints (see Unk_PlayerLimbList)
    virtual Unk_HealthIface* vf_9d8();                           // +0x9d8 0x3ae2d0 (TU 408) m_pDownHealth
    virtual Unk_HealthIface* vf_9e0();                           // +0x9e0 0x3ae2e0 (TU 408) m_pDownHealth

    // Non-virtual members, in address order.
    void sub_0468270();                                          // 0x468270 clear the custom look
    void sub_04682f0();                                          // 0x4682f0 allocate the armor records
    void InitCustomLook();                                       // 0x468380 [N]
    void sub_0468af0();                                          // 0x468af0 apply the part colours
    void SetAnimOverlayForCustomCharacter();                     // 0x468ca0 [N]
    void sub_04696a0(float mult);                                // 0x4696a0 LOD distance multiplier of every mesh
    void sub_0469c00();                                          // 0x469c00 position history
    void sub_0469eb0();                                          // 0x469eb0 exposure-map requests
    void sub_046a560();                                          // 0x46a560 empty
    const Unk_CustomPart* sub_046ba30(I32 armor);                // 0x46ba30 part of an equipped armor piece
    void RemoveModel(bool clearLook);                            // 0x46bb20 [N]
    void CleanupForSetModel();                                   // 0x46bc90 [N]
    void sub_046c030();                                          // 0x46c030 rebuild the custom model
    void sub_046c120();                                          // 0x46c120 perform a deferred swap
    void sub_046c460();                                          // 0x46c460 queue a model swap ('QueueForModelSwap' [N], inlined)
    bool sub_046c580() const;                                    // 0x46c580 a swap is queued
    bool sub_046c600(U32 slot) const;                            // 0x46c600 the slot is covered by another one
    bool sub_046c6b0(U32 slot) const;                            // 0x46c6b0 armor of slot 0 / 1 equipped
    U32  sub_046c8f0();                                          // 0x46c8f0 create m_facts
    void sub_046ce20();                                          // 0x46ce20 update the last-moved position
    bool sub_046cef0() const;                                    // 0x46cef0 not moved for 8 s
    Process* sub_046d4b0(const Unk_NetAttack* pAttack, I32 armor);              // 0x46d4b0 armor hit effect
    Process* sub_046d570(const Locator* pLoc, U32 effectId);                    // 0x46d570 spawn an effect process
    void sub_046d650(const Unk_Vec4* pDir, I32 armor);                          // 0x46d650 armor breaks: drop pieces
    I32  sub_046dbd0(I32 armor) const;                           // 0x46dbd0 slot of an armor piece
    I32  sub_046dd40(U32 slot) const;                            // 0x46dd40 armor piece of a slot
    void sub_046de50(const Locator* pLoc);                       // 0x46de50 drop the backpack-like prop (type 2 [I])
    void sub_046e3d0();                                          // 0x46e3d0 kill it
    bool sub_046e430(const Unk_NetAttack* pAttack);              // 0x46e430 limb hits through sub_01ad100
    bool sub_046e630(const Unk_NetAttack* pAttack);              // 0x46e630 limb hits through sub_01adc90
    void sub_046e830(I32 view);                                  // 0x46e830 show the meshes in a view
    void sub_046eb70();                                          // 0x46eb70 show the meshes in the main view
    U16  sub_046eef0();                                          // 0x46eef0

    // --- data ---
    Unk_14bbd98*       field_5e8;        // +0x5e8 [V]
    U8                 m_isCustomPlayer : 1;   // +0x5f0 bit 0 [N 'm_isCustomPlayer' 0x468f0a]
    U8                 m_menuLook : 1;   // +0x5f0 bit 1 [V] '...-menu-...' overlay names [I name]
    U8                 m_5f0_2 : 1;      // +0x5f0 bit 2 [V] set by Init
    U8                 m_female : 1;     // +0x5f0 bit 3 [V] custom character entry +0x68 == 1 ('custom-character-female')
    U8                 m_5f0_4 : 4;
    U8                 pad_5f1[3];
    Unk_PlayerStamp    field_5f4;        // +0x5f4 [V] 0xc0000000 after Init
    Unk_PlayerStamp    field_5f8;        // +0x5f8 [V]
    Unk_PlayerStamp    field_5fc;        // +0x5fc [V] last frame vf_950 held
    Unk_PlayerStamp    field_600;        // +0x600 [V] last frame with vf_950 false for 0xe2 ticks
    Unk_PlayerStamp    field_604[3];     // +0x604 [V] frame of the last result of each exposure map
    U32                field_610[3];     // +0x610 [V] exposure-map request ids (sub_0851f80)
    U32                pad_61c;
    Unk_Vec4           field_620;        // +0x620 [V] grid origin of map 0
    Unk_Vec4           field_630;        // +0x630 [V] grid origin of the position history
    Unk_Vec4           field_640;        // +0x640 [V] grid origin of map 1
    Unk_Vec4           field_650;        // +0x650 [V] grid origin of map 2
    float              field_660;        // +0x660 [V] 0.5; cell size of map 0 [I]
    float              field_664;        // +0x664 [V] 0.5; of the position history
    float              field_668;        // +0x668 [V] 0.5; of map 1
    float              field_66c;        // +0x66c [V] 0.5; of map 2
    Unk_Bitmap2d128*   field_670[4];     // +0x670 [V] 0..2: results of the three maps; 3 only cleared
    Unk_Bitmap2d128*   field_690;        // +0x690 [V] position history bitmap
    Unk_PositionHistory* field_698;      // +0x698 [V]
    U8                 pad_6a0;
    bool               field_6a1;        // +0x6a1 [V] LOD distance multiplier differs from 1
    U8                 pad_6a2[0x16];
    Unk_PlayerNavId    field_6b8;        // +0x6b8 [V] nav poly id
    Unk_PlayerNavId    field_6c0;        // +0x6c0 [V] last valid nav poly id (sub_08991b0)
    Unk_PlayerStamp    field_6c8;        // +0x6c8 [V]
    U32                m_numArmor;       // +0x6cc [V] 2 in network games, else 0
    Unk_PlayerArmor*   m_pArmor;         // +0x6d0 [V]
    U64                field_6d8;        // +0x6d8 [V] 0
    bool               field_6e0;        // +0x6e0 [V] mesh 0x4be86cbb replaces mesh field_6e8
    U32                m_pendingLookId;  // +0x6e4 [V]
    U32                field_6e8;        // +0x6e8 [V] id of the first mesh of a fixed set of five
    Unk_14eb448*       field_6f0;        // +0x6f0 [V]
    U32                m_lookId;         // +0x6f8 [V]
    U32                pad_6fc;
    Unk_PlayerCustomConfig m_custom;     // +0x700 [V]
    Unk_PlayerCustomLook   m_customLook; // +0x728 [V]
    void*              m_pHeapMem;       // +0xe70 [V] 0x30000 bytes in network games, else 0x20000
    U64                pad_e78;
    AllocatorHeap      m_heap;           // +0xe80 [V] over m_pHeapMem; pushed around the model set-up
    FactDictionary     m_facts;          // +0xf80 [V] 16 entries
    I32                field_f98;        // +0xf98 [V] frame of the last refresh
    U32                pad_f9c;
    Unk_Vec4           field_fa0;        // +0xfa0 [V] position of locator 0xb7483642 / 0xfb430ff
    Unk_Vec4           field_fb0;        // +0xfb0 [V] position of locator 0x3664cf97
    Unk_Vec4           field_fc0;        // +0xfc0 [V] last-moved position
    Unk_PlayerStamp    field_fd0;        // +0xfd0 [V] last-moved frame
    U32                field_fd4;        // +0xfd4 [V] spawn argument +0x28
    U32                field_fd8;        // +0xfd8 [V] spawn argument +0x2c
    U32                pad_fdc;
    Unk_GamePropCtrl*  field_fe0;        // +0xfe0 [V] prop control
    bool               m_hasArmor[2];    // +0xfe8 [V]
    U8                 pad_fea[6];
    U64                m_hiddenMeshes[1];// +0xff0 [V] ResolvedLook::bits_620; indexed by mesh >> 6 without a bound
    Unk_ProcessHandle  field_ff8;        // +0xff8 [V] prop dropped by sub_046de50
    Unk_PlayerDismemberment* m_pDismemberment;   // +0x1008 [V] network games only
    Unk_HealthIface*   m_pDownHealth;    // +0x1010 [N] network games only
    // Data size 0x1018.  Both subclasses have a U16 at +0x1018 read by sub_046eef0.
};
static_assert(offsetof(PlayerBase, field_5e8) == 0x5e8, "PlayerBase layout");
static_assert(offsetof(PlayerBase, field_610) == 0x610, "PlayerBase layout");
static_assert(offsetof(PlayerBase, field_698) == 0x698, "PlayerBase layout");
static_assert(offsetof(PlayerBase, field_6f0) == 0x6f0, "PlayerBase layout");
static_assert(offsetof(PlayerBase, m_heap) == 0xe80, "PlayerBase layout");
static_assert(offsetof(PlayerBase, m_facts) == 0xf80, "PlayerBase layout");
static_assert(offsetof(PlayerBase, m_pDownHealth) == 0x1010, "PlayerBase layout");

// Checked downcasts by the type bit of g_15dfea8 (sub_046ef40 above is the non-const one [I]).
const PlayerBase* sub_046ef80(const Process* p);                 // 0x46ef80
void sub_046c240();                                              // 0x46c240 perform the deferred model swaps
U32  sub_0467890(U32 lookId);                                    // 0x467890 replacement look id (single player)
// ---- end play-7 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
bool sub_04add40(const Process* pPlayer);   // 0x4add40 player.cpp: tests the current state
// player-lean-helper.cpp (TU 515): probe helper objects of the carried ladder / plank.
class  Unk_CarryProbe;      // unk/game-interactable.h
void sub_04f3fb0(Unk_CarryProbe* pProbe, const Locator* pLoc);   // 0x4f3fb0 kick one downward probe
void sub_04f4190(void* pHelper, const char* name);               // 0x4f4190 empty (debug draw [I])
bool sub_04f41a0(Unk_CarryProbe* pProbe, const Locator* pLoc, const Locator* pTop, float* pOut);   // 0x4f41a0 gather it
void SetupGapDetectionProbes(Unk_CarryProbe* pProbe, const Unk_Vec4* pPos, const Unk_Vec4* pDir, float length);   // 0x4f1ec0 [N]
int32_t CheckGapDetectionResult(Unk_CarryProbe* pProbe, const Unk_Vec4* pPos, const Unk_Vec4* pDir, uint32_t a3,
                             Locator* pOut0, Locator* pOut1, Locator* pOut2, float length);   // 0x4f21f0 [N]
// ---- end play-5 ----

// ---- play-3: player-targeting.cpp (TU 483): time queries of a player's record (g_1512a18 +
// index * 0x43a0); results through sret [V 0x4b9290, 0x4b92b0] ----
Unk_ProcessFrames sub_04b9290(const void* pRec);   // 0x4b9290 frames since the stamp +0x4398
Unk_ProcessFrames sub_04b92b0(const void* pRec);   // 0x4b92b0 min(0, +0x4398 - +0x4394)
// ---- end play-3 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callees and data of TU 464 in other player / treasure files, and the DC tables it reads.
// Prototypes from abi and the call sites in TU 464 [V]; roles [I].
//
// TU 92 (0x88ca0..0x8a8d4, source path unknown): the item store embedded in the inventory
// controller at +0x208 (0x1d8 bytes [I, up to the next field]).  56 item ids at +0x14 and 56 U16
// counts at +0xf4 [V 0x88ea0, 0x89540].
struct Unk_InvStore
{
    Unk_InvStore();                  // 0x88ca0
    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x00 [V 0x88e84] owner process handle record (+0x78), resolved by 0x890a0
    uint32_t m_ownerId;              // +0x08 [V 0x88e87] owner process id (+0x8c)
    uint32_t pad_0c;
    uint32_t m_tableId;              // +0x10 [V 0x88d18] DC id of the item table (Unk_InvItemTable)
    uint32_t m_ids[0x38];            // +0x14 [V 0x88eb0]
    uint16_t m_counts[0x38];         // +0xf4 [V 0x8956d]
    uint16_t m_164[0x38];            // +0x164 [V 0x89044] running total of amounts added (TU 92) [I role]
    uint8_t  pad_1d4[0x1d8 - 0x1d4];
};
// Random amount of an item (TU 92, 0x89060): m_base + rand * m_range [V 0x89068..0x89095].
struct Unk_InvAmountRange
{
    int32_t m_base;    // +0x00
    int32_t m_range;   // +0x04
};
// Item table (DC 0x8085ccc0 in network games, else 0xa4e73537): entries of 0x58 bytes.
struct Unk_InvItem
{
    uint32_t m_id;           // +0x00 [V 0x45a0b0]
    uint32_t pad_04;
    uint32_t m_08;           // +0x08 [V 0x8aa00] id used instead of m_id when nonzero [I]
    uint32_t m_0c;           // +0x0c [V 0x8aa20] id, 0 = use the caller's default [I]
    uint32_t m_kind;         // +0x10 [V 0x4605b0] 0, 2, 3 compared (2: recipe / melee item [I])
    uint32_t m_14;           // +0x14 [V 0x45a040] second id
    uint8_t  pad_18[4];
    int32_t  m_1c;           // +0x1c [V 0x45a7b8] capacity used without a player [I]
    int32_t  m_20;           // +0x20 [V 0x898d9] count limit tested by 0x89850
    int32_t  m_24;           // +0x24 [V 0x460bc9] amount of one crafted pack [I]
    Unk_InvAmountRange m_amount;   // +0x28 [V 0x89068] random amount, read as one 8-byte value
    uint32_t m_category;     // +0x30 [V 0x45a280] 0 = not counted by the 16-bit masks
    uint32_t m_34;           // +0x34 [V 0x4606a1] sound id (sub_06c3ac0)
    uint8_t  pad_38[0x18];
    uint32_t m_50;           // +0x50 [V 0x460660] net xp event (sub_0438130)
    uint8_t  pad_54[4];
};
struct Unk_InvItemTable
{
    int32_t            m_count;      // +0x00 (some readers compare unsigned)
    uint32_t           pad_04;
    const Unk_InvItem* m_pItems;     // +0x08
};
// Recipe table (DC 0xf7331ce5 in network games, else 0xd173c974): entries of 0x30 bytes.
struct Unk_InvIngredient
{
    uint32_t m_id;
    int32_t  m_count;
};
struct Unk_InvIngredientList
{
    const Unk_InvIngredient* m_pItems;   // +0x00 [V 0x4615f0]
    uint32_t                 m_count;    // +0x08 [V]
};
struct Unk_InvRecipe
{
    uint32_t                     m_id;             // +0x00 [V] id of the crafted item
    uint32_t                     pad_04;
    const Unk_InvIngredientList* m_pIngredients;   // +0x08 [V]
    uint8_t                      pad_10[0xc];
    uint32_t                     m_1c;             // +0x1c [V 0x45e9a5 region] craft sound [I]
    uint32_t                     m_kind;           // +0x20 [V 0x460880] 0 item, 1 weapon slot 7, 2 melee weapon, 3 attachment [I]
    uint8_t                      pad_24[0xc];
};
struct Unk_InvRecipeTable
{
    uint32_t             m_count;    // +0x00
    uint32_t             pad_04;
    const Unk_InvRecipe* m_pItems;   // +0x08
};
// Upgrade table (script symbol 0x1d2671be, cached in g_15dfc00): entries of 0x28 bytes.
struct Unk_InvUpgradeLevel
{
    float    m_value;    // +0x00 [V 0x45b3bb]
    int32_t  m_cost;     // +0x04 [V]
    uint32_t m_tier;     // +0x08 [V]
};
struct Unk_InvUpgrade
{
    uint32_t                   m_id;         // +0x00 [V]
    uint8_t                    pad_04[0xc];
    int32_t                    m_numLevels;  // +0x10 [V]
    uint32_t                   pad_14;
    const Unk_InvUpgradeLevel* m_pLevels;    // +0x18 [V]
    uint32_t                   m_kind;       // +0x20 [V] 0 paid with item 0xeb88bb5e, 1 with 0xdcfb0bb2, 2 other
    uint32_t                   pad_24;
};
struct Unk_InvUpgradeTable
{
    uint32_t              m_count;
    uint32_t              pad_04;
    const Unk_InvUpgrade* m_pItems;
};
static_assert(sizeof(Unk_InvStore) == 0x1d8, "Unk_InvStore size");
static_assert(sizeof(Unk_InvItem) == 0x58, "Unk_InvItem size");
static_assert(sizeof(Unk_InvRecipe) == 0x30, "Unk_InvRecipe size");
static_assert(sizeof(Unk_InvUpgrade) == 0x28, "Unk_InvUpgrade size");

void        sub_0088d00(Unk_InvStore* self, uint32_t tableId, const void* pSave, const void* pSave2, Character* pPlayer);   // 0x88d00
int32_t     sub_0088ea0(const Unk_InvStore* self, uint32_t id);               // 0x88ea0 slot of an item id or -1
const Unk_InvItem* sub_0088ed0(const Unk_InvStore* self, uint32_t id);        // 0x88ed0 table entry of an item id or NULL
int32_t     sub_0088f30(Unk_InvStore* self, uint32_t id, int32_t count);      // 0x88f30 add, returns the amount added [I]
int32_t     sub_00892a0(Unk_InvStore* self, uint32_t category, int32_t count, const Unk_InvItem** ppOut);   // 0x892a0
int32_t     sub_0089490(Unk_InvStore* self, uint32_t id, int32_t count, int32_t* pRemoved);   // 0x89490 remove; count left or -1
void        sub_0089500(Unk_InvStore* self, uint32_t id, uint16_t count);     // 0x89500 set the count
int32_t     sub_0089540(const Unk_InvStore* self, uint32_t id);               // 0x89540 count (0x14 for 0x5db3ac42)
uint32_t    sub_0089580(const Unk_InvStore* self, int32_t slot);              // 0x89580 count of a slot
uint32_t    sub_0089590(const Unk_InvStore* self, int32_t slot);              // 0x89590 id of a slot
bool        sub_00895a0(const Unk_InvStore* self, uint32_t id);               // 0x895a0
int32_t     sub_0089660(const Unk_InvStore* self, uint32_t id);               // 0x89660
bool        sub_00897a0(const Unk_InvStore* self, uint32_t kind);             // 0x897a0
bool        sub_0089850(const Unk_InvStore* self, uint32_t id);               // 0x89850
int32_t     sub_00898f0(const Unk_InvStore* self);                            // 0x898f0
uint32_t    sub_0089950(const Unk_InvStore* self, uint32_t id);               // 0x89950 next item id
uint32_t    sub_0089a10(const Unk_InvStore* self, uint32_t id);               // 0x89a10 previous item id
void        sub_0089ad0(const Unk_InvStore* self, void* pSave);               // 0x89ad0
const uint16_t* sub_0089b60(const Unk_InvStore* self);                            // 0x89b60 &m_counts
int32_t     sub_0089d40(const Unk_InvStore* self, uint32_t id);               // 0x89d40 capacity [I]
void        sub_008a8b0(Unk_InvStore* self);                                  // 0x8a8b0 clear the counts
// ---- opus-night: the rest of game-inventory.cpp (TU 92) [V abi + bodies]; roles [I] ----
struct Unk_InvTransfer { uint32_t m_id; int32_t m_amount; };   // 0x89d70 output pair [V 0x89e49]
int32_t     sub_0089060(const Unk_InvItem* pItem);                            // 0x89060 random amount m_28 + rand * m_2c
int32_t     sub_00890a0(const Unk_InvStore* self, uint32_t slot, const Unk_InvItem* pItem);   // 0x890a0 capacity of a slot (pItem NULL: table entry)
const Unk_InvItem* sub_0089b70(const Unk_InvStore* self, uint32_t id);        // 0x89b70 table entry whose m_14 is id
const Unk_InvItem* sub_0089bd0(const Unk_InvStore* self, uint32_t id);        // 0x89bd0 same body as 0x88ed0
int32_t     sub_0089c30(const Unk_InvStore* self);                            // 0x89c30 number of nonzero counts
uint32_t    sub_0089d70(Unk_InvStore* self, Unk_InvStore* pDst, Unk_InvTransfer* pOut, uint32_t maxOut);   // 0x89d70 move items into pDst
bool        sub_0089eb0(const Unk_InvStore* self, const Unk_InvStore* pOther);   // 0x89eb0 pOther has room for an item self holds
int32_t     sub_008a890(const Unk_InvStore* self, int32_t slot);              // 0x8a890 m_164[slot], -1 out of range
void        sub_008a8e0(Unk_InvStore* self, const Unk_InvStore* pOther);      // 0x8a8e0 copy (returns nothing [V])
uint32_t    sub_008aa20(const Unk_InvItem* pItem, uint32_t def);              // 0x8aa20 m_0c, else def
// ---- end opus-night ----

// This TU's functions called from other files.
bool        sub_0459bc0(Character* pPlayer, bool force);                      // 0x459bc0
const Unk_InvItem*   sub_045a000(uint32_t id);                                // 0x45a000
int32_t     sub_045a070(uint32_t id);                                         // 0x45a070
int32_t     sub_045a1d0(uint16_t mask, uint32_t* pOut, int32_t maxCount);     // 0x45a1d0
int32_t     sub_045a3d0(Process* p, uint32_t id, int32_t count);              // 0x45a3d0
int32_t     sub_045a460(Process* p, uint32_t id, int32_t count, bool c);      // 0x45a460
uint16_t    sub_045a500(const uint32_t* pId);                                 // 0x45a500
const Unk_InvRecipe* sub_045b580(uint32_t id);                                // 0x45b580
bool        sub_0459f80(Process* p);                                          // 0x459f80 request Player::Inventory
bool        sub_045a5b0(Process* p);                                          // 0x45a5b0 request Player::InventoryFail

// weapon upgrade / attachment lists (TU 576), not reconstructed.
struct Unk_54efc0Entry
{
    uint32_t m_id;           // +0x00
    uint32_t m_ammo;         // +0x04 [I]
    uint8_t  pad_08[0x24];
    int32_t  m_slot;         // +0x2c [V 0x459e7c] negative: not owned [I]
};
int32_t sub_054efc0(const void* pList, int32_t kind, Unk_54efc0Entry* pOut, int32_t maxCount);   // 0x54efc0 entry count
bool    sub_054f350(uint32_t a, int32_t ammo, int32_t capacity, uint32_t weaponId, int32_t* pCost, int32_t* pAmount);   // 0x54f350 ammo price; false: nothing to buy [I]
int32_t sub_054f530(uint32_t id);   // 0x54f530
// player-stats (TU 503): counter of an event per item id.
bool    sub_04f5070(void* pStats, int32_t amount, uint32_t statId, uint32_t itemId);   // 0x4f5070
// treasuremanager.cpp (TU 72), on *g_156abe0.
bool    sub_0069250(void* p, uint32_t id);                                    // 0x69250 id is collected [I]
void    sub_0068af0(void* p);                                                 // 0x68af0
void    sub_0068c60(void* p, uint32_t id);                                    // 0x68c60
void    sub_0068d20(void* p);                                                 // 0x68d20
void    AddPickedUpProfile(void* p, uint32_t a, uint32_t b, uint32_t c);      // 0x69bf0 [N]
// player.cpp / player-move-mode.cpp
Unk_Vec4 GetDefaultCameraLookAtPoint(Character* pPlayer);                     // 0x49edc0 [N]
void    sub_0472bc0(void* pMoveMode, bool force);                             // 0x472bc0 (defined with Unk_PlayerMoveMode*)
// ---- end play-8 ----


// ---- play-10: TU 475 (Player::Taunt) and its neighbours ----
// Move controller of the taunt state (object at player +0x1168).  vtable 0x14b8740 (12 slots);
// 0x130 bytes [V operator new 0x489fe4].  Slot roles [I].
class Unk_14b8740 : public MoveActionController
{
public:
    Unk_14b8740() {}                                                      // inlined in 0x489fe0
    virtual ~Unk_14b8740();                                               // 0x48a220 / 0x48a240
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // 0x48a270
    virtual bool vf_30(float f);                                          // 0x48a280 may start
    virtual void vf_38();                                                 // 0x48a330 start the move
    virtual void vf_40();                                                 // 0x48a4a0 clears m_128
    virtual void vf_48();                                                 // 0x48a4b0 empty
    virtual bool vf_50();                                                 // 0x48a4c0 the move still runs
    virtual void vf_58(uint32_t id);                                      // 0x48a4f0 sets m_128
    uint32_t m_128;   // +0x128 [V 0x48a39b] id that replaces the player's own one when not 0
};
static_assert(sizeof(Unk_14b8740) == 0x130, "Unk_14b8740 size");
bool         sub_0489fd0(Process* pPlayer);   // 0x489fd0 (player slot, vtable word 0x14ba048) request Player::Taunt
Unk_14b8740* sub_0489fe0();                   // 0x489fe0 new controller
extern Unk_StateRecord g_15e1848;             // state record 'Player' / 'Taunt' [N registration 0x48a500]
// player.cpp (TU 482) 0x4b0540: slot +0xf0 of the object at player +0x1170; a passed through.
bool sub_04b0540(Character* pPlayer, int a);
// ---- end play-10: TU 475 ----


// ---- play-10: TU 479 (edge searches) and the functions of player-edge.cpp (TU 461) it calls ----
// player-edge.cpp: edge present and flag 0x20 set.  [V 0x44c7a0]
bool sub_044c7a0(const Unk_FeatureEdgeRef* pEdge);
// player-edge.cpp: the edge at +0x128 of the object at player +0x10a0 (sret).  [V 0x44cfd0]
Unk_FeatureEdgeRef sub_044cfd0(Character* pPlayer);
// player-edge.cpp: slot +0x198 of that object with copies of the edge and the locator.  The original
// passes both by value (hidden copies); declared as references here.  [V 0x44d000]
void sub_044d000(Character* pPlayer, const Unk_FeatureEdgeRef& edge, const Locator& loc);

struct Unk_FeatureEdgeHit;
struct Unk_FeatureSeg;
struct Unk_SegSegResult;
struct Unk_FeatureSphere;   // unk/ndphys.h
// TU 479; also sub_0495670 and sub_0496b10 in unk/player-jumps.h.  Roles [I].
Unk_Vec4 sub_0494ee0(const Unk_FeatureEdgeRef* pEdge, uint32_t side, const Unk_Vec4* pMax);   // 0x494ee0
Unk_Vec4 sub_0495300(const Unk_Vec4* pPos, const Unk_FeatureEdgeRef* pEdge, bool ignoreFlag20);   // 0x495300
void sub_04956c0(Unk_SegSegResult* pOut, const Unk_FeatureEdgeRef* pEdge, const Unk_FeatureSeg* pSeg);   // 0x4956c0
void sub_0495960(const Unk_Vec4* pCenter, const Unk_FeatureEdgeRef* pEdge, const Unk_Vec4* pDir,
                 const Unk_Vec4* pRadius, Unk_Vec4* pPoint, Unk_Vec4* pDist);                  // 0x495960
struct Unk_495da0_Out;      // tu_0479.cpp
bool sub_0495da0(Character* pPlayer, void* a2, const Unk_Vec4* pPos, const Unk_Vec4* pDelta,
                 const Unk_Vec4* pFacing, Unk_495da0_Out* pOut, float radius);                // 0x495da0
bool sub_0496240(Character* pPlayer);                                                        // 0x496240
bool sub_0496300(Unk_FeatureEdgeRef* pOut, const Locator* pLoc, void* a3);                    // 0x496300
bool sub_0496650(void* a1, const Unk_Vec4* pPos, BoundFrame* pFrame, Unk_FeatureEdgeHit* pOut,
                 const Unk_Vec4* pDir, void* a6, float radius);                               // 0x496650
bool sub_0496a40(void* a1, const Locator* pLoc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pOut, float radius,
                 float angle);                                                                // 0x496a40
bool sub_0496e60(void* pEdges, const Locator& loc, BoundFrame* pFrame, Unk_FeatureEdgeRef* pEdge, float maxDistSq);   // 0x496e60
int  sub_04971a0(const void* pEdges, void* pOut, const Unk_FeatureSphere* pCapsule);          // 0x4971a0
int  sub_0497390(const void* pEdges, void* pOut, const Unk_FeatureSphere* pCapsule, const Unk_Vec4* pDir,
                 const Unk_Vec4* pMinDot);                                                    // 0x497390
// ---- end play-10: TU 479 ----

// ---- play-7: TUs 467, 469, 470 (no source path; between player-base.cpp and player-move-mode.cpp) ----
// TU 467 (tu_0467.cpp).  Roles [I].
uint32_t sub_0471a10(NdGameObject* p, uint32_t key);    // 0x471a10 +0x20 of the animation tree record with this key, or 0
void     sub_0471a50(NdGameObject* p, int32_t value);   // 0x471a50 +0x1c of the anim control's record; -1 = random [0, 100)

// TU 469 (tu_0469.cpp): the other constructors of Unk_476f30 (a tracked frame with a velocity) and the getter of
// its vector +0xc0.  Kept in a derived struct without own data so that the declaration above is untouched;
// proposal: merge into Unk_476f30, whose bytes +0xd0..+0xff are an Unk_TargetSpot [V 0x4771f8].
struct Unk_TargetSpot;
struct Unk_476f30Ex : public Unk_476f30
{
    Unk_476f30Ex(const BoundFrame& frame, bool b);                       // 0x476f90
    Unk_476f30Ex(const Unk_TargetSpot& spot, const Process* p, bool b);  // 0x477020
    Unk_Vec4 sub_04772f0() const;                                        // 0x4772f0 velocity (+0xc0) [I]
};

// TU 470 (tu_0470.cpp): movement input of a player state (vtable 0x14b7a18, 7 slots, no destructor slot;
// 0x340 bytes [V operator new 0x4c7166 in player-push-object.cpp]).  Roles [I].
class Unk_14b7a18
{
public:
    Unk_14b7a18();                                                    // 0x477300
    virtual uint32_t vf_00() const;                                   // +0x00 0x4777d0 id 0x56907cd9
    virtual Unk_Vec4 vf_08() const;                                   // +0x08 0x477600 stick direction * magnitude
    virtual Unk_Vec4 vf_10() const;                                   // +0x10 0x477630 facing m_320
    virtual int32_t  vf_18() const;                                   // +0x18 0x4777e0 0; return type UNRESOLVED
    virtual Unk_Vec4 vf_20() const;                                   // +0x20 0x4777f0 zero
    virtual int32_t  vf_28() const;                                   // +0x28 0x477800 0; return type UNRESOLVED
    virtual void     vf_30(Character* pPlayer, Unk_Vec4 dir, float f);   // +0x30 0x477640 update m_320

    void  sub_0477350(Character* pPlayer, const Unk_Vec4& dir, float f);   // 0x477350 start
    void  sub_04773b0(Character* pPlayer, Unk_PlayerJoypad* pJoypad);      // 0x4773b0 per-frame update
    void  sub_04775f0(float f);                                            // 0x4775f0 m_330 = f
    float sub_0477620() const;                                             // 0x477620 stick magnitude
    float sub_04777c0() const;                                             // 0x4777c0 m_330

    uint8_t             pad_08[8];
    alignas(16) uint8_t m_stick[0x310];   // +0x010 [V] move stick (Unk_14bd870 of player-move-stick.cpp, vtable 0x14b7a60)
    Unk_Vec4            m_320;            // +0x320 [V] (0, 0, 1, 0) initially
    float               m_330;            // +0x330 [V] turn angle of this frame in radians [I]
    uint8_t             pad_334[0xc];
};
static_assert(sizeof(Unk_14b7a18) == 0x340, "Unk_14b7a18 size");
// Turn rate: dot of the world X axis of p with dir, times 45 degrees per second and the frame time, in radians.
float sub_0477520(Unk_Vec4 dir, const Process* p);   // 0x477520
// ---- end play-7: TUs 467, 469, 470 ----


bool sub_0069250(void* manager, uint32_t id); // treasuremanager.cpp [V] 0x31022d

struct Unk_ProcessHandle;
struct Locator;
// [I] 0x372d29, preview character creation.
Unk_ProcessHandle sub_04abe20(const Locator*, const void*, uint32_t, uint32_t, uint32_t);

#endif // UNK_GAME_PLAYER_H
