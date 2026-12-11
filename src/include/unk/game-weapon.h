// Shared provisional declarations for the game weapon processes (t1ps4/src/game/weapon/:
// process-weapon-base.cpp TU 684, processweapon.cpp TU 662).  NOT an original header.
// Owner: o55-ghud-2 (created for the callers in src/unsorted/tu_0377.cpp).  Others may append; do
// not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_GAME_WEAPON_H
#define UNK_GAME_WEAPON_H

#include <stdint.h>

#include "unk/process.h"   // Process, U8..U64
#include "unk/render.h"    // Unk_Vec4f

// Spawn data handed to sub_06be8f0, which stores its address as the spawn info's user data
// (+0x28 of the Unk_ProcessSpawnInfo it builds) and reads +0x50 and +0x78 itself [V 0x6be913,
// 0x6be9ae].  Field offsets are the ones tu_0377.cpp writes (0x30379b..0x30384e); the field
// widths inside 0x50..0x8c are [I] (the image writes them with merged, partly overlapping
// stores).  Roles UNRESOLVED.  Size >= 0xb5.
struct Unk_WeaponSpawnData
{
    Unk_Vec4f m_00;     // +0x00 [V] 0
    Unk_Vec4f m_10;     // +0x10 [V] {0,0,0,1}
    Unk_Vec4f m_20;     // +0x20 [V] 0
    Unk_Vec4f m_30;     // +0x30 [V] {0,0,0,1}
    U64       m_40;     // +0x40 [V] 0
    U32       m_48;     // +0x48 [V] 0
    U32       pad_4c;
    U64       m_50;     // +0x50 [V] 0 (read by sub_06be8f0 as a dword)
    U32       m_58;     // +0x58 [V] 0
    U32       m_5c;     // +0x5c [V] string id [I]
    U32       m_60;     // +0x60 [V] 0
    U8        m_64;     // +0x64 [V] 0
    U8        m_65;     // +0x65 [V] attach slot, g_115ae20 (0xff) [I]
    U8        pad_66[2];
    U64       m_68;     // +0x68 [V] 0
    U32       m_70;     // +0x70 [V] 0
    U8        m_74;     // +0x74 [V] 0
    U8        pad_75[3];
    U32       m_78;     // +0x78 [V] weapon id [I] (read by sub_06be8f0, looked up by sub_0bbdbf0)
    I32       m_7c;     // +0x7c [V] -1
    U64       m_80;     // +0x80 [V] 0
    U32       m_88;     // +0x88 [V] 0
    U8        m_8c;     // +0x8c [V] 0
    U8        pad_8d[3];
    Unk_Vec4f m_90;     // +0x90 [V] 0
    U16       m_a0;     // +0xa0 [V] 0
    U8        m_a2;     // +0xa2 [V] 0xff
    U8        pad_a3;
    U32       m_a4[4];  // +0xa4 [V] {0xffffffff, 0xffffffff, 0, 0}
    U8        m_b4;     // +0xb4 [V] 0
};

// process-weapon-base.cpp (TU 684)
Process* sub_06be8f0(Unk_WeaponSpawnData* pData);   // 0x6be8f0 spawn a weapon process (SpawnProcess result) [V]
void     sub_06c2310(Process* pWeapon, U8 v);         // 0x6c2310 byte +0x712 = v unless v == 0xff [V]

// processweapon.cpp (TU 662)
void     sub_067d220(Process* pWeapon);               // 0x67d220 UNRESOLVED (reads +0x712, LookupPointerOrDefault)

// process-mine.cpp (TU 675) and melee-weapon.cpp (TU 686), not reconstructed; appended by
// o55-gmisc-3 for serial-save-data.cpp (TU 688).  Class names [N type records: ProcessMine
// vt 0x14d0560 size 0xf60, MeleeWeapon vt 0x14d5db8 size 0x880]; free-function form until the
// classes are declared.  Prototypes from the TU 688 call sites [V 0x6d07bf..0x6d07f4,
// 0x6d0b0a..0x6d0b2d]; roles [I].
class ProcessMine;
class MeleeWeapon;
ProcessMine* sub_06a1fb0(Process* p);                         // checked downcast (type record g_160fad0)
bool         sub_06a2550(ProcessMine* p, bool b);              // write the serial-save record (TU 688 passes false)
void         sub_06a29d0(StringId32 levelId, const U8* pData);   // restore from a record (asserts pData)
MeleeWeapon* sub_06c93e0(Process* p);                         // checked downcast (type record g_16106d0)
bool         sub_06ca1c0(MeleeWeapon* p, bool b);              // write the serial-save record
void         sub_06cb7a0(StringId32 levelId, const U8* pData);   // restore from a record (asserts pData)

#endif // UNK_GAME_WEAPON_H
