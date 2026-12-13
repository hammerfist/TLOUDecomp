// Net events (t1ps4/src/game/net/net-event/ and net-event.cpp, TUs 418, 448..455): event
// classes and their senders.  Started for net-event-player.cpp (TU 455); calls into other net
// files are declared in unk/game-net.h.
// NOT an original header.  Owner: ov-net-1.  Others may append; do not reorder.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"      // Process, Unk_ProcessHandle, U8..U64
#include "unk/bound-frame.h"  // BoundFrame, Locator
#include "unk/ndlib-util.h"   // Unk_BitStream
#include "unk/simd-vec.h"     // Unk_Vec4
#include "unk/game-net.h"     // Unk_NetPlayerTracker, Unk_NetEventConnection, Unk_NetPlRecord28

class Character;
class PlayerBase;

// ---------------------------------------------------------------------------
// Event base (net-event.cpp, TU 418).  A layout-identical view of Unk_NetEvent
// (unk/sce-net.h), declared separately because that class declares an out-of-line
// destructor while the destructors of this file are empty ('ret', 0x439750 ...).  Slots
// +0x28 / +0x30 / +0x38 / +0x40 are the base implementations 0x996c50 / 0x996d60 / 0x3dd9b0
// / 0x3dd9c0 shared by every vtable of this file (0x14b43b0 .. 0x14b4988), declared but not
// defined here.  Constructor bytes +0x09..+0x0d: see Unk_NetEvent.
// ---------------------------------------------------------------------------
class Unk_NetEventPlBase
{
public:
    Unk_NetEventPlBase(U8 type, U8 delivery, bool b0b, bool b0c)
    {
        field_09 = delivery;
        m_type = type;
        m_refCount = 1;
        field_0b = b0b;
        field_0c = b0c;
        m_sendToObjectOwner = false;
    }
    virtual ~Unk_NetEventPlBase() {}
    virtual void vf_10(Unk_BitStream* bs) = 0;                 // +0x10 read
    virtual void vf_18(Unk_BitStream* bs) = 0;                 // +0x18 write
    virtual void vf_20(Unk_NetEventConnection* conn) = 0;      // +0x20 execute
    virtual void vf_28(Unk_NetEventConnection* conn, U32 count, const U16* data);   // +0x28 0x996c50
    virtual void vf_30(Unk_NetEventConnection* conn, U64 arg); // +0x30 0x996d60
    virtual bool vf_38();                                      // +0x38 0x3dd9b0
    virtual bool vf_40();                                      // +0x40 0x3dd9c0

    U8    m_type;              // +0x08
    U8    field_09;            // +0x09 delivery
    U8    m_refCount;          // +0x0a
    bool  field_0b;            // +0x0b
    bool  field_0c;            // +0x0c
    bool  m_sendToObjectOwner; // +0x0d
    U8    pad_0e[2];
    U32   field_10;            // +0x10
};

// ---------------------------------------------------------------------------
// Type 0x1d (vtable 0x14b43b0, 0xb0 bytes, align 16): player spawn.  'Fill' and 'HostFill'
// are assert function names, 'm_spawnerId' assert text [N].  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
class Unk_NetEventPl1d : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl1d();                                        // 0x433a30
    virtual ~Unk_NetEventPl1d();                               // 0x439750, 0x439760
    virtual void vf_10(Unk_BitStream* bs);                     // 0x433ae0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x433cc0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x433ea0
    bool HostFill(Unk_NetPlayerTracker* t);                    // 0x434100 [N]
    void Fill(Unk_NetPlayerTracker* t, const BoundFrame* pFrame);   // 0x434260 [N]

    U32   field_14;            // +0x14 [V] member id (13 bits)
    bool  field_18;            // +0x18 [V] field_20 valid
    U8    pad_19[7];
    alignas(16) U8 m_frame[0x60];   // +0x20 [V] BoundFrame (raw: built by sub_0a7b8e0)
    int8_t    field_80[11];        // +0x80 [V] per slot (11)
    U8    field_8b[11];        // +0x8b [V] per slot
    U8    pad_96[2];
    I32   field_98;            // +0x98 [V] frame stamp (g_156a480 +0x250)
    U8    field_9c;            // +0x9c [V] tracker +0x2fc
    U8    pad_9d[3];
    U32   m_spawnerId;         // +0xa0 [V][N assert text]
    I32   field_a4;            // +0xa4 [V] respawn pool - 1
    I32   field_a8;            // +0xa8 [V] -1 unless set by HostFill
};
void sub_04343a0(Unk_NetPlayerTracker* t, const BoundFrame* pFrame);   // 0x4343a0 send type 0x1d

// ---------------------------------------------------------------------------
// Type 0x1e (vtable 0x14b4408, 0x20 bytes).
// ---------------------------------------------------------------------------
class Unk_NetEventPl1e : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl1e();                                        // 0x434570
    Unk_NetEventPl1e(U32 memberId, bool b, const I32* p);      // 0x4345a0
    virtual ~Unk_NetEventPl1e();                               // 0x439770, 0x439780
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4345e0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x434620
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x434660

    U32   field_14;            // +0x14 [V] member id (13 bits)
    bool  field_18;            // +0x18 [V]
    U8    pad_19[3];
    I32   field_1c;            // +0x1c [V] frames (/ 300 = seconds) [I]
};
void sub_0434850(Unk_NetPlayerTracker* t, bool b, const I32* p);   // 0x434850 send type 0x1e

// ---------------------------------------------------------------------------
// Type 0x2c (vtable 0x14b4460, 0xd0 bytes).  'Fill' and 'Execute' are assert function names;
// 'm_roomId' assert text [N].
// ---------------------------------------------------------------------------
class Unk_NetEventPl2c : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl2c();                                        // 0x434990
    virtual ~Unk_NetEventPl2c();                               // 0x439790, 0x4397a0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4349c0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x434cb0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x434f90 [N 'Execute']
    void Fill(I32 index, const Unk_NetSessionMember* pMember); // 0x4355f0 [N]

    U32   field_14;            // +0x14 [V] (index << 12) + member id
    int8_t    field_18[11];        // +0x18 [V] per slot (11)
    int8_t    field_23[11];        // +0x23 [V] per slot
    U8    pad_2e[2];
    U32   field_30;            // +0x30 [V] g_15dee08 +0x13c
    U32   field_34;            // +0x34 [V]
    U32   field_38;            // +0x38 [V]
    U32   field_3c;            // +0x3c [V]
    U8    field_40;            // +0x40 [V]
    U8    pad_41[3];
    U8    field_44[0x20];      // +0x44 [V] 0x100 bits
    float field_64;            // +0x64 [V]
    U64   m_roomId;            // +0x68 [V][N assert text]
    U64   field_70;            // +0x70 [V] room id of g_151c030
    U8    field_78;            // +0x78 [V]
    U8    field_79;            // +0x79 [V]
    U8    pad_7a[6];
    Unk_NetPlRecord28 field_80;   // +0x80 [V]
    Unk_NetPlRecord28 field_a8;   // +0xa8 [V]
};
void sub_04351f0(I32 loadout);    // 0x4351f0 reset invalid weapon pairs of a loadout
void sub_0435490(I32 index);      // 0x435490

// ---------------------------------------------------------------------------
// Type 0x36 (vtable 0x14b44b8, 0x50 bytes, align 16): a player killed (sender 0x435f50,
// declared in unk/player-death.h, called by the player-death code) [I].
// ---------------------------------------------------------------------------
class Unk_NetEventPl36 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl36();                                        // 0x435a70
    virtual ~Unk_NetEventPl36();                               // 0x4397b0, 0x4397c0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x435ac0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x435b40
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x435bd0
    void Fill(Character* c, U32 memberId);                     // 0x435e50

    U32   field_14;            // +0x14 [V] member id of the character (13 bits)
    U32   field_18;            // +0x18 [V] (13 bits)
    U32   field_1c;            // +0x1c [V] member id of the other player (13 bits)
    U32   field_20;            // +0x20 [V]
    U32   field_24;            // +0x24 [V]
    U8    pad_28[8];
    Unk_Vec4 field_30;         // +0x30 [V] position (GetLocatorWs)
    Unk_ProcessFrames field_40;   // +0x40 [V] frame stamp
    bool  field_44;            // +0x44 [V]
};
// ---------------------------------------------------------------------------
// Type 0x39 (vtable 0x14b4510, 0x38 bytes): health / armor state of a player, sent by
// sub_0436630 (declared in unk/game-net.h).
// ---------------------------------------------------------------------------
class Unk_NetEventPl39 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl39();                                        // 0x436060
    Unk_NetEventPl39(PlayerBase* pPlayer, Unk_NetPlayerTracker* t, U32 b,
                     Unk_NetPlayerTracker* pOther);            // 0x436090
    virtual ~Unk_NetEventPl39();                               // 0x4397d0, 0x4397e0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4362a0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x436380
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x436460

    U32     field_14;          // +0x14 [V] member id (13 bits)
    int16_t field_18;          // +0x18 [V] health (Character +0x3e8 vf_b0)
    int16_t field_1a;          // +0x1a [V] health of PlayerBase vf_9e0
    float   field_1c;          // +0x1c [V] seconds (frame / 300)
    U32     field_20;          // +0x20 [V]
    U32     field_24;          // +0x24 [V] member id of pOther, 0 without
    int16_t field_28;          // +0x28 [V] armor +0x08
    int16_t field_2a;          // +0x2a [V] armor +0x20
    U8      field_2c[8];       // +0x2c [V] per tracker index: tracker +0x638 [player +0x27d4]
};

// ---------------------------------------------------------------------------
// Type 0x3a (vtable 0x14b4568, 0x28 bytes): sent by sub_0436b10 (unk/game-net.h).
// ---------------------------------------------------------------------------
class Unk_NetEventPl3a : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl3a();                                        // 0x436800
    Unk_NetEventPl3a(Unk_NetPlayerTracker* a, Unk_NetPlayerTracker* b, I32 amount,
                     const Unk_ProcessFrames* pTime);          // 0x436830
    virtual ~Unk_NetEventPl3a();                               // 0x4397f0, 0x439800
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4368a0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x4368f0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x436950

    U32   field_14;            // +0x14 [V] member id of a (13 bits)
    U32   field_18;            // +0x18 [V] member id of b (13 bits)
    I32   field_1c;            // +0x1c [V]
    Unk_ProcessFrames field_20;   // +0x20 [V]
};

// ---------------------------------------------------------------------------
// Types 0x41 (vtable 0x14b45c0, 0x20 bytes) and 0x42 (vtable 0x14b4618, 0x18 bytes): sent
// together by sub_0436e50; their payloads go through the net stats g_15c3b60 + 0x68.
// ---------------------------------------------------------------------------
class Unk_NetEventPl41 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl41();                                        // 0x436c50
    Unk_NetEventPl41(I32 a, I32 b);                            // 0x436c80
    virtual ~Unk_NetEventPl41();                               // 0x439810, 0x439820
    virtual void vf_10(Unk_BitStream* bs);                     // 0x436cb0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x436cf0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x436d30

    I32   field_14;            // +0x14 [V]
    I32   field_18;            // +0x18 [V]
    U8    pad_1c[4];
};
class Unk_NetEventPl42 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl42();                                        // 0x436d70
    explicit Unk_NetEventPl42(I32 index);                      // 0x436da0
    virtual ~Unk_NetEventPl42();                               // 0x439830, 0x439840
    virtual void vf_10(Unk_BitStream* bs);                     // 0x436dd0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x436e10
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x439850 empty

    I32   field_14;            // +0x14 [V] index into the net stats list
};
void sub_0436e50(U32 memberId);   // 0x436e50 send types 0x41 and 0x42 to a member

// ---------------------------------------------------------------------------
// Type 0x47 (vtable 0x14b4670, 0x3b0 bytes, align 16): respawn state of up to 8 players.
// ---------------------------------------------------------------------------
struct Unk_NetPl47Entry
{
    BoundFrame m_frame;        // +0x00 [V] (BoundFrame() 0xa7b8a0)
    I32   field_60;            // +0x60 [V] member id
    bool  field_64;            // +0x64 [V] has frame / respawn
    U8    field_65;            // +0x65 [V] tracker +0x2fc
};
class Unk_NetEventPl47 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl47();                                        // 0x437020
    virtual ~Unk_NetEventPl47();                               // 0x439860, 0x439870
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4370c0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x437180
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x437250
    void sub_04373d0();                                        // 0x4373d0 fill

    U32   field_14;            // +0x14 [V] entry count (5 bits)
    U8    pad_18[8];
    Unk_NetPl47Entry field_20[8];   // +0x20 [V]
    I32   field_3a0;           // +0x3a0 [V] respawn pool 0
    I32   field_3a4;           // +0x3a4 [V] respawn pool 1
    U8    pad_3a8[8];
};
void sub_0437590(I32 memberId);   // 0x437590 send type 0x47 (-1: also run locally)

// ---------------------------------------------------------------------------
// Type 0x4c (vtable 0x14b46c8, 0x20 bytes): booster update (g_15dd368 sub_0404fe0).
// ---------------------------------------------------------------------------
class Unk_NetEventPl4c : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl4c();                                        // 0x4376f0
    Unk_NetEventPl4c(U32 memberId, int16_t a, int8_t b, U32 c);   // 0x437720
    virtual ~Unk_NetEventPl4c();                               // 0x439880, 0x439890
    virtual void vf_10(Unk_BitStream* bs);                     // 0x437760
    virtual void vf_18(Unk_BitStream* bs);                     // 0x4377b0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x437810

    U32     field_14;          // +0x14 [V] member id (13 bits)
    int16_t field_18;          // +0x18 [V]
    int8_t  field_1a;          // +0x1a [V]
    U8      pad_1b;
    U32     field_1c;          // +0x1c [V] (4 bits)
};
void sub_04379a0(U32 memberId, int16_t a, int8_t b, U32 c);   // 0x4379a0 send type 0x4c

// ---------------------------------------------------------------------------
// Type 0x5c (vtable 0x14b4720, 0x40 bytes): tracker +0x2fc of up to 8 players.
// ---------------------------------------------------------------------------
class Unk_NetEventPl5c : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl5c();                                        // 0x437a70
    virtual ~Unk_NetEventPl5c();                               // 0x4398a0, 0x4398b0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x437aa0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x437b80
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x437c50
    void sub_0437d50();                                        // 0x437d50 fill

    I32   field_14[8];         // +0x14 [V] member ids, -1 unused
    U8    field_34[8];         // +0x34 [V] tracker +0x2fc
    U8    pad_3c[4];
};
void sub_0437dd0();               // 0x437dd0 send type 0x5c to the others

// ---------------------------------------------------------------------------
// Type 0x66 (vtable 0x14b4778, 0x30 bytes): DC net stat event of a player (sub_0438130,
// declared in unk/game-net.h), executed on the host through IncrementDcNetStat.
// ---------------------------------------------------------------------------
class Unk_NetEventPl66 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl66();                                        // 0x437f00
    virtual ~Unk_NetEventPl66();                               // 0x4398c0, 0x4398d0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x437f40
    virtual void vf_18(Unk_BitStream* bs);                     // 0x437fb0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x438040
    void sub_0438020();                                        // 0x438020 field_24 = clock frame
    void sub_0438110(U32 memberId, U32 otherId, U32 statId, I32 amount, bool flag);   // 0x438110

    U32   field_14;            // +0x14 [V] member id (13 bits)
    U32   field_18;            // +0x18 [V] member id of the second tracker, 0 without (13 bits)
    U32   field_1c;            // +0x1c [V] stat id
    I32   field_20;            // +0x20 [V] amount
    Unk_ProcessFrames field_24;   // +0x24 [V] clock frame (g_15c2aa0 +0x10)
    bool  field_28;            // +0x28 [V] tracker +0xabe
    U8    pad_29[7];
};

// ---------------------------------------------------------------------------
// Type 0x67 (vtable 0x14b47d0, 0x20 bytes): score increment of a player or a team.
// ---------------------------------------------------------------------------
class Unk_NetEventPl67 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl67();                                        // 0x438270
    virtual ~Unk_NetEventPl67();                               // 0x4398e0, 0x4398f0
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4382b0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x4382f0
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x438330
    void sub_0438390(Unk_NetPlayerTracker* t, I32 amount);     // 0x438390
    void sub_04383c0(I32 team, I32 amount);                    // 0x4383c0

    U32   field_14;            // +0x14 [V] member id (13 bits), 0 for a team score
    I32   field_18;            // +0x18 [V] team, -1 for a player score
    I32   field_1c;            // +0x1c [V] amount
};
// SendNetEventIncrementScore overloads [N: assert function name at 0x438424 / 0x438565].
void sub_04383d0(Unk_NetPlayerTracker* t, I32 amount);      // 0x4383d0 player
void sub_0438520(U32 team, I32 amount);                     // 0x438520 team

// ---------------------------------------------------------------------------
// Type 0x68 (vtable 0x14b4828, 0x20 bytes): tracker +0xabe ('exposed' [I] from the sender's
// assert function name SendNetEventSetPlayerExposed).
// ---------------------------------------------------------------------------
class Unk_NetEventPl68 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl68();                                        // 0x438680
    virtual ~Unk_NetEventPl68();                               // 0x439900, 0x439910
    virtual void vf_10(Unk_BitStream* bs);                     // 0x4386c0
    virtual void vf_18(Unk_BitStream* bs);                     // 0x438700
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x438740
    void sub_0438770(U32 memberId, bool exposed, const Unk_ProcessFrames* pTime);   // 0x438770

    U32   field_14;            // +0x14 [V] member id (13 bits)
    Unk_ProcessFrames field_18;   // +0x18 [V]
    bool  field_1c;            // +0x1c [V] stored to tracker +0xabe
    U8    pad_1d[3];
};
void SendNetEventSetPlayerExposed(Unk_NetPlayerTracker* t, bool exposed,
                                  const Unk_ProcessFrames* pTime);   // 0x438780 [N assert function name]

// ---------------------------------------------------------------------------
// Type 0x69 (vtable 0x14b4880, 0x20 bytes): sent by sub_0438ab0 (also declared in
// unk/player-active.h).
// ---------------------------------------------------------------------------
class Unk_NetEventPl69 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl69();                                        // 0x4388c0
    virtual ~Unk_NetEventPl69();                               // 0x439920, 0x439930
    virtual void vf_10(Unk_BitStream* bs);                     // 0x438900
    virtual void vf_18(Unk_BitStream* bs);                     // 0x438940
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x438980
    void sub_0438a20(U32 memberId, Unk_ProcessHandle h, const Unk_ProcessFrames* pTime);   // 0x438a20

    U32   field_14;            // +0x14 [V] member id (13 bits)
    U32   field_18;            // +0x18 [V] snapshot +0x20 of the process of h (user id [I])
    Unk_ProcessFrames field_1c;   // +0x1c [V] *pTime + g_156a480 +0x250
};
void sub_0438ab0(Unk_ProcessHandle hA, Unk_ProcessHandle hB, Unk_ProcessFrames time);   // 0x438ab0

// ---------------------------------------------------------------------------
// Type 0x6a (vtable 0x14b48d8, 0x18 bytes).
// ---------------------------------------------------------------------------
class Unk_NetEventPl6a : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl6a();                                        // 0x438cb0
    explicit Unk_NetEventPl6a(U32 memberId);                   // 0x438ce0
    virtual ~Unk_NetEventPl6a();                               // 0x439940, 0x439950
    virtual void vf_10(Unk_BitStream* bs);                     // 0x438d10
    virtual void vf_18(Unk_BitStream* bs);                     // 0x438d40
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x438d60

    U32   field_14;            // +0x14 [V] member id (13 bits); +0x1000 is looked up too
};
void sub_0438e00(U32 memberId);   // 0x438e00 send type 0x6a to the local player's member

// ---------------------------------------------------------------------------
// Type 0x71 (vtable 0x14b4930, 0x40 bytes): customisation record (0x28 bytes, the layout of
// Unk_PlayerCustomConfig in unk/game-player.h) of a player.
// ---------------------------------------------------------------------------
class Unk_NetEventPl71 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl71();                                        // 0x439140
    virtual ~Unk_NetEventPl71();                               // 0x439960, 0x439970
    virtual void vf_10(Unk_BitStream* bs);                     // 0x439180
    virtual void vf_18(Unk_BitStream* bs);                     // 0x439220
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x4392c0
    void sub_04393d0(U32 memberId, const Unk_NetPlRecord28* pConfig);   // 0x4393d0

    U32   field_14;            // +0x14 [V] member id (13 bits)
    Unk_NetPlRecord28 field_18;   // +0x18 [V]
};
// 0x438ed0: request the level packages of every part of a customisation record [I].
void sub_0438ed0(const Unk_NetPlRecord28* pConfig);
void sub_04393f0(U32 memberId, const Unk_NetPlRecord28* pConfig);   // 0x4393f0 send type 0x71

// ---------------------------------------------------------------------------
// Type 0x73 (vtable 0x14b4988, 0x40 bytes): armor break (PlayerBase sub_046d650).
// ---------------------------------------------------------------------------
class Unk_NetEventPl73 : public Unk_NetEventPlBase
{
public:
    Unk_NetEventPl73();                                        // 0x4394c0
    virtual ~Unk_NetEventPl73();                               // 0x439980, 0x439990
    virtual void vf_10(Unk_BitStream* bs);                     // 0x439500
    virtual void vf_18(Unk_BitStream* bs);                     // 0x439540
    virtual void vf_20(Unk_NetEventConnection* conn);          // 0x439580
    void sub_0439640(U32 memberId, const Unk_Vec4* pDir, I32 armor);   // 0x439640

    U32   field_14;            // +0x14 [V] member id (13 bits)
    U8    pad_18[8];
    Unk_Vec4 field_20;         // +0x20 [V] direction
    I32   field_30;            // +0x30 [V] armor, -1 by default
    U8    pad_34[0xc];
};
// 0x439650: send type 0x73 for the local player.  void* as in unk/player-main.h (points to a Unk_Vec4).
void sub_0439650(void* pDir, I32 armor);

static_assert(sizeof(Unk_NetEventPl1d) == 0xb0, "Unk_NetEventPl1d size");
static_assert(sizeof(Unk_NetEventPl1e) == 0x20, "Unk_NetEventPl1e size");
static_assert(sizeof(Unk_NetEventPl2c) == 0xd0, "Unk_NetEventPl2c size");
static_assert(sizeof(Unk_NetEventPl36) == 0x50, "Unk_NetEventPl36 size");
static_assert(sizeof(Unk_NetEventPl39) == 0x38, "Unk_NetEventPl39 size");
static_assert(sizeof(Unk_NetEventPl3a) == 0x28, "Unk_NetEventPl3a size");
static_assert(sizeof(Unk_NetEventPl41) == 0x20, "Unk_NetEventPl41 size");
static_assert(sizeof(Unk_NetEventPl42) == 0x18, "Unk_NetEventPl42 size");
static_assert(sizeof(Unk_NetEventPl47) == 0x3b0, "Unk_NetEventPl47 size");
static_assert(sizeof(Unk_NetEventPl4c) == 0x20, "Unk_NetEventPl4c size");
static_assert(sizeof(Unk_NetEventPl5c) == 0x40, "Unk_NetEventPl5c size");
static_assert(sizeof(Unk_NetEventPl66) == 0x30, "Unk_NetEventPl66 size");
static_assert(sizeof(Unk_NetEventPl67) == 0x20, "Unk_NetEventPl67 size");
static_assert(sizeof(Unk_NetEventPl68) == 0x20, "Unk_NetEventPl68 size");
static_assert(sizeof(Unk_NetEventPl69) == 0x20, "Unk_NetEventPl69 size");
static_assert(sizeof(Unk_NetEventPl6a) == 0x18, "Unk_NetEventPl6a size");
static_assert(sizeof(Unk_NetEventPl71) == 0x40, "Unk_NetEventPl71 size");
static_assert(sizeof(Unk_NetEventPl73) == 0x40, "Unk_NetEventPl73 size");
