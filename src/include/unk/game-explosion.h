// Explosions (t1ps4/src/game/): process-explosion.cpp (TU 59, not reconstructed yet) and its
// users, starting with simple-explosive.cpp (TU 56).
// NOT an original header.  Owner: o55-gmisc-2 (built from the call site 0x4c260 in
// simple-explosive.cpp).  Others may append.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"          // Process, Unk_ProcessHandleRec
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"      // BoundFrame, Unk_Binding

// ---------------------------------------------------------------------------
// Explosion spawn parameters taken by sub_00508d0 (process-explosion.cpp, 13 callers).  Layout
// [V] from the inlined constructor at simple-explosive.cpp 0x4c403..0x4c4fa (stores to the
// frame slot rbp-0x2a0); size >= 0x129 [I] (the last byte touched is +0x128).  Roles [I].
// ---------------------------------------------------------------------------
struct Unk_ExplosionParams
{
    U32               field_00;    // +0x00 [V] 0; SimpleExplosive: its vf_680 value
    U32               field_04;    // +0x04 [V] 0; SimpleExplosive: 0x8be7587
    U32               field_08;    // +0x08 [V] 0
    U32               pad_0c;
    BoundFrame        field_10;    // +0x10 [V] BoundFrame(zero, Unk_Binding()); location [I]
    BoundFrame        field_70;    // +0x70 [V] BoundFrame(zero, Unk_Binding())
    Unk_Vec4          field_d0;    // +0xd0 [V] zero (one 16-byte store)
    U32               field_e0;    // +0xe0 [V] 1
    U32               pad_e4;
    Unk_ProcessHandle field_e8;    // +0xe8 [V] zero
    Unk_ProcessHandle field_f8;    // +0xf8 [V] zero
    Unk_ProcessHandle field_108;   // +0x108 [V] zero
    Unk_ProcessHandle field_118;   // +0x118 [V] zero
    U8                field_128_0 : 1;   // +0x128 bits 0..6 [V] cleared (and 0x80)
    U8                field_128_1 : 1;
    U8                field_128_2 : 1;
    U8                field_128_3 : 1;   // bit 3 [V] cleared again by SimpleExplosive
    U8                field_128_4 : 1;
    U8                field_128_5 : 1;
    U8                field_128_6 : 1;
    U8                field_128_7 : 1;   // [V] kept by the constructor

    Unk_ExplosionParams()
        : field_00(0), field_04(0), field_08(0),
          field_10(Unk_Vec4(_mm_setzero_ps()), Unk_Binding()),
          field_70(Unk_Vec4(_mm_setzero_ps()), Unk_Binding()),
          field_d0(_mm_setzero_ps()), field_e0(1)
    {
        field_e8.m_pRec = NULL;  field_e8.m_id = 0;
        field_f8.m_pRec = NULL;  field_f8.m_id = 0;
        field_108.m_pRec = NULL; field_108.m_id = 0;
        field_118.m_pRec = NULL; field_118.m_id = 0;
        field_128_0 = 0; field_128_1 = 0; field_128_2 = 0; field_128_3 = 0;
        field_128_4 = 0; field_128_5 = 0; field_128_6 = 0;
    }
};

// process-explosion.cpp (TU 59): spawn an explosion from the parameters and the frame; returns
// the explosion process (NULL when none) [V 0x4c590].  Third argument: a bool [V movzx at the
// call 0x4c586].  Roles [I].
Process* sub_00508d0(const Unk_ExplosionParams* pParams, const BoundFrame* pFrame, bool flag);

// ---------------------------------------------------------------------------
// simple-explosive.cpp (TU 56): payload of the events 0xd44c5d73 (parameter 1) and 0x313722e2
// (parameter 2), read through BoxedValue::GetPointer.  0x80 bytes [V 0x4c8c1..0x4c9f5 local
// copy at rbp-0xb0..-0x34].  Roles [I]; SimpleExplosive does not read the copy.
// ---------------------------------------------------------------------------
struct Unk_SimpleExplosiveInfo
{
    U32        field_00;      // +0x00 [V] 0
    U32        pad_04[3];
    BoundFrame field_10;      // +0x10 [V] BoundFrame()
    U32        field_70;      // +0x70 [V] 0
    U8         field_74[4];   // +0x74 [V] 0
    U8         field_78[4];   // +0x78 [V] 0
    U8         field_7c_0 : 1;   // +0x7c bit 0 [V] 0
    U8         field_7c_1 : 1;   // +0x7c bit 1 [V] 0
    U8         field_7c_hi : 6;
    U8         pad_7d[3];

    Unk_SimpleExplosiveInfo() : field_00(0), field_70(0)
    {
        field_7c_0 = 0;
        field_7c_1 = 0;
        for (int i = 0; i < 4; i++) {
            field_74[i] = 0;
            field_78[i] = 0;
        }
    }
    // Field-by-field copy in the image's order (frame through BoundFrame::operator=; the
    // 0x74/0x78 bytes interleaved) [V 0x4c994..0x4c9f5].
    void Assign(const Unk_SimpleExplosiveInfo& o)
    {
        field_00 = o.field_00;
        field_10 = o.field_10;
        field_70 = o.field_70;
        field_7c_0 = o.field_7c_0;
        field_7c_1 = o.field_7c_1;
        for (int i = 0; i < 4; i++) {
            field_74[i] = o.field_74[i];
            field_78[i] = o.field_78[i];
        }
    }
};

// ---- play-3: process-explosion.cpp (TU 59), called by weapon/projectile-base.cpp 0x6b6ec0 [V abi] ----
Unk_Vec4 sub_004ea80(const Unk_Vec4* pPos, const Unk_Vec4* pDir, const BoundFrame* pUnused);   // 0x4ea80 position moved along the unit direction
float    sub_0050410(const float* pRadii, float scale);                                         // 0x50410 outer radius [I]
// Explosion caused by a net character: settings, weapon id, two frames, process hit, owner (twice),
// 0, the process hit is a Character, owner +0x1024.
void     sub_0050cb0(const void* pSettings, U32 weaponId, const BoundFrame* pA, const BoundFrame* pB,
                     Process* pHit, Process* pOwner, Process* pOwner2, U32 a8, U32 hitCharacter, U32 a10);   // 0x50cb0
// ---- end play-3 ----
