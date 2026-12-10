// t1ps4/src/game/player/player-aim-recoil.cpp (TU 535, 0x521c00..0x522eb1, 24 functions; 22 here).
// Reconstruction by o55-gply-6.  Path from the assert __FILE__ string in 0x522620.
//
// The player's aim recoil: three classes on the 7-slot interface Unk_AimRecoilBase
// (unk/game-player.h).
//   Unk_14bd680 (0x50 bytes, vtable 0x14bd680): a recoil model whose update (0x521c40) samples
//               curves of the current weapon's recoil data (+0x48); out-of-line constructor
//               0x521c10.
//   Unk_14bd710 (0x38 bytes, vtable 0x14bd710): a kickback recoil model whose update
//               (0x522620) prints 'm_curKickback', 'm_totalKickback', ... debug lines.
//   Unk_14bd6c8 (0x90 bytes, vtable 0x14bd6c8, factory 0x522450): holds one of each (+0x08 the
//               kickback model, +0x40 the other), updates both, and answers the queries from the
//               kickback model when g_15f5480 is set, else from the other one.
// Class and member names are placeholders; roles [I].
//
// Not reconstructed (claims released, UNRESOLVED): the two update functions 0x521c40 (1980
// bytes) and 0x522620 (2106 bytes), too large for this batch.  0x521c00 (a lone `ret` with no
// caller or table reference) is written as an empty function; its role is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // U8, U32
#include "unk/game-player.h"   // Unk_AimRecoilBase, g_15f5480, sub_0522450

void* operator new(size_t size);

class Unk_14bd680 : public Unk_AimRecoilBase
{
public:
    Unk_14bd680();
    virtual void  Update(Character* pPlayer, float dt);   // 0x521c40 (not reconstructed)
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    float m_08;    // +0x08 [V] Reset: m_10 (+ 0)
    float m_0c;
    float m_10;    // +0x10 [V]
    float m_14;    // +0x14 [V] slot +0x10
    float m_18;    // +0x18 [V] Reset: m_20 (+ 0)
    float m_1c;
    float m_20;    // +0x20 [V]
    float m_24;    // +0x24 [V] slot +0x18
    float m_28;    // +0x28 [V] 0x521edd stores a frame counter here
    float m_2c;    // +0x2c [V] Reset: 0
    float m_30;    // +0x30 [V] Reset: 0
    float m_34;    // +0x34 [V]
    float m_38;    // +0x38 [V]
    float m_3c;    // +0x3c [V]
    float m_40;    // +0x40 [V]
    U32   pad_44;
    void* m_48;    // +0x48 [V] recoil data of the current weapon (0x6c4670), set by Update
};                 // sizeof 0x50 [V 0x522450]

class Unk_14bd710 : public Unk_AimRecoilBase
{
public:
    // +0x08..+0x33 cleared as one block (two overlapping 32-byte stores [V 0x522495]).  INFERRED
    // source shape.
    Unk_14bd710() { __builtin_memset(&m_08, 0, 0x2c); }
    virtual void  Update(Character* pPlayer, float dt);   // 0x522620 (not reconstructed)
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    float m_08;    // +0x08 [V] zeroed by the constructor
    float m_0c;
    float m_10;    // +0x10 [V] slot +0x20
    float m_14;    // +0x14 [V] slot +0x10
    float m_18;
    float m_1c;
    float m_20;    // +0x20 [V] slot +0x28
    float m_24;    // +0x24 [V] slot +0x18
    float m_28;
    float m_2c;
    float m_30;
    U32   pad_34;
};                 // sizeof 0x38 [V 0x522450: the other model follows at +0x40]

class Unk_14bd6c8 : public Unk_AimRecoilBase
{
public:
    virtual void  Update(Character* pPlayer, float dt);
    virtual void  Reset();
    virtual float vf_10();
    virtual float vf_18();
    virtual float vf_20();
    virtual float vf_28();
    virtual void  vf_30();

    // The model that answers the queries.
    Unk_AimRecoilBase* Active() { return g_15f5480 ? (Unk_AimRecoilBase*)&m_kick : &m_curve; }

    Unk_14bd710 m_kick;    // +0x08 [V]
    Unk_14bd680 m_curve;   // +0x40 [V]
};                         // sizeof 0x90 [V 0x522454]

bool g_15f5480;

// @func 0x00521c00
// A lone `ret` at the start of the TU with no caller or table reference.  UNRESOLVED role.
void sub_0521c00()
{
}

// @func 0x00521c10
// +0x08..+0x43 cleared as one block (two overlapping 32-byte stores [V 0x521c2a]), +0x48 NULL.
// INFERRED source shape.
Unk_14bd680::Unk_14bd680() : m_48(NULL)
{
    __builtin_memset(&m_08, 0, 0x3c);
}

// @func 0x00522400
void Unk_14bd680::Reset()
{
    m_2c = 0.0f;
    m_18 = 0.0f + m_20;
    m_30 = 0.0f;
    m_08 = 0.0f + m_10;
}

// @func 0x00522430
float Unk_14bd680::vf_20()
{
    return m_10 + m_30;
}

// @func 0x00522440
float Unk_14bd680::vf_28()
{
    return m_20 + m_2c;
}

// @func 0x00522450
Unk_AimRecoilBase* sub_0522450()
{
    return new Unk_14bd6c8;
}

// @func 0x005224c0
float Unk_14bd680::vf_10()
{
    return m_14;
}

// @func 0x005224d0
float Unk_14bd680::vf_18()
{
    return m_24;
}

// @func 0x005224e0
void Unk_14bd680::vf_30()
{
}

// @func 0x005224f0
// Updates both models; the active one first.
void Unk_14bd6c8::Update(Character* pPlayer, float dt)
{
    if (g_15f5480) {
        m_kick.Update(pPlayer, dt);
        m_curve.Update(pPlayer, dt);
    } else {
        m_curve.Update(pPlayer, dt);
        m_kick.Update(pPlayer, dt);
    }
}

// @func 0x00522560
void Unk_14bd6c8::Reset()
{
    m_kick.Reset();
    m_curve.Reset();
}

// @func 0x00522590
float Unk_14bd6c8::vf_10()
{
    return Active()->vf_10();
}

// @func 0x005225b0
float Unk_14bd6c8::vf_18()
{
    return Active()->vf_18();
}

// @func 0x005225d0
float Unk_14bd6c8::vf_20()
{
    return Active()->vf_20();
}

// @func 0x005225f0
float Unk_14bd6c8::vf_28()
{
    return Active()->vf_28();
}

// @func 0x00522610
void Unk_14bd6c8::vf_30()
{
}

// @func 0x00522e60
void Unk_14bd710::Reset()
{
}

// @func 0x00522e70
float Unk_14bd710::vf_10()
{
    return m_14;
}

// @func 0x00522e80
float Unk_14bd710::vf_18()
{
    return m_24;
}

// @func 0x00522e90
float Unk_14bd710::vf_20()
{
    return m_10;
}

// @func 0x00522ea0
float Unk_14bd710::vf_28()
{
    return m_20;
}

// @func 0x00522eb0
void Unk_14bd710::vf_30()
{
}
