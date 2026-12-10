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

#endif // UNK_GAME_PLAYER_H
