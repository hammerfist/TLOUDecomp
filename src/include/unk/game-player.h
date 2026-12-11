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
#include "unk/simd-vec.h"          // Unk_Vec4 (used by the structs below)
class Character;                   // unk/game-object.h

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
struct Unk_5c6da0
{
    uint8_t m_data[0xe0];
    ~Unk_5c6da0();          // 0x5c6da0 [I destructor: called from the inlined base destructor]
    void sub_05c76d0();     // 0x5c76d0
};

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
    virtual void  vf_40();                          // 0x5b3b30
    virtual float vf_48() = 0;
    virtual float vf_50() = 0;
    virtual Unk_ProcessHandle vf_58() = 0;
    virtual Process* vf_60() = 0;
    virtual void  vf_68();                          // 0x5b3b40
    virtual void  vf_70(const BoundFrame& apRef) = 0;
    virtual void  vf_78() = 0;
    virtual void  vf_80(float f) = 0;
    virtual float vf_88() = 0;
    virtual bool  vf_90() = 0;
    virtual void  vf_98();                          // 0x5b3140
    virtual void  vf_a0() = 0;
    virtual bool  vf_a8() = 0;
    virtual void  vf_b0();                          // 0x5b32d0
    virtual void  vf_b8();                          // 0x5b3b50
    virtual void  vf_c0();                          // 0x5b3b60
    virtual void  vf_c8();                          // 0x5b3b70
    virtual void  vf_d0() = 0;
    virtual void  vf_d8() = 0;
    virtual void  vf_e0() = 0;
    virtual void  vf_e8() = 0;
    virtual float vf_f0() = 0;

    uint8_t sub_05b3650();   // 0x5b3650 melee move mode (0..3) [N assert 'Unimplemented melee move mode']
    void    sub_05b3860();   // 0x5b3860

    Process*    m_pAction;       // +0x008 [V] melee action process (sub_05d4110, sub_05d57b0, SetAp)
    uint8_t     pad_10[0x10];
    Unk_5c6da0  field_20;        // +0x020 [V]
    uint8_t     pad_100[4];
    uint8_t     field_104;       // +0x104 [V] selects the +0x20 / +0x28 record of sub_05d4110 [I]
    uint8_t     pad_105[0x23];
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
Unk_14c7450* sub_05faa20();        // 0x5faa20 factory

// player.cpp (TU 482, not reconstructed); appended by o55-gply-6.  One of four floats of the
// record LookupPointer(0x8b0111c2): +0x00 / +0x08 when a is false, +0x04 / +0x0c when a is true,
// the second of each pair when b is true.  [V 0x4a5ad0]  Roles [I].
float   sub_04a5ad0(bool a, bool b);   // 0x4a5ad0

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
    virtual void     vf_90();                      // +0x90 last slot of 0x14bdeb0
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

#endif // UNK_GAME_PLAYER_H
