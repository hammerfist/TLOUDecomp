// Reconstruction of TU 539 (0x534f90..0x535319, 11 functions): player blend values read from the
// move settings of the current anim state, and setters of the anim control's data record.
// No source-path string; the TU sits between the pathless TU 538 and
// t1ps4/src/game/player/player-move-stick.cpp (TU 540), two TUs before
// player/ground-move-update-for-strafe-move.cpp (TU 543), its main caller.  It is a t1ps4
// game/player TU of unknown name.  TU 531 (also pathless) has a thunk (0x51ed50) to 0x534fe0.
// Reconstruction by o55-gunk-1.  Declarations: unk/game-player.h, unk/anim-layer.h.
//
// The move settings of an anim state instance are found as in TU 543 (sub_05395f0): the player
// state info at the instance snapshot's m_58, or the default info (sub_04a0d80) when the
// snapshot, its info or the info's settings pointer is NULL.  This TU's inline copy also tests the
// snapshot pointer, which TU 543's does not.
//
// Unk_14bd838 (vtable 0x14bd838, 5 slots from 0x14bd848: D1 0x534fd0, D0 0x535280, 0x535290,
// 0x5352a0, 0x535300) is a float blender with the slot shape of Unk_14eb030 (unk/anim-layer.h): it
// is passed to the state-layer walk sub_02045d0 (leg-modifier.cpp, TU 241), which calls slots
// +0x18 and +0x20 [V 0x204680, 0x2046c0].  Built on the stack by 0x534f90 only (vtable store, no
// members), so the type is local to this file.
//
// Settings members read here are not yet in Unk_PlayerMoveSettings (they sit inside its pad):
// +0x00 float, +0x04 S32, +0x18 S32, +0x35 byte.  Data-record members +0x40..+0x4c likewise
// (Unk_9fa7b0_Data pad).  Roles UNRESOLVED; read with UNK_AT as the neighbouring player files do.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/game-object.h"   // Character, sub_07dcc00
#include "unk/anim-layer.h"    // Unk_AnimStateLayer, Unk_AnimStateInstance, sub_09fad80, sub_09fbd50, ...
#include "unk/game-player.h"   // Unk_PlayerMoveSettings, Unk_PlayerStateInfo, sub_04a0d80, sub_04a0890

void operator delete(void* p);

#define UNK_AT(T, p, off) (*(T*)((uint8_t*)(p) + (off)))

// File-local: only 0x534f90 builds it (no other TU touches the type).
class Unk_14bd838
{
public:
    Unk_14bd838() {}
    virtual ~Unk_14bd838();                                                           // 0x534fd0 / D0 0x535280
    virtual float vf_10() const;                                                      // 0x535290
    virtual bool  vf_18(const Unk_AnimStateInstance* pInst, float* pOut) const;       // 0x5352a0
    virtual float vf_20(const float& a, const float& b, float f0, float f1, float f2) const;   // 0x535300

    // INFERRED: the stack object spans 0x18 bytes (rbp-0x18, frame 0x20 [V 0x534f94]); nothing
    // here reads or writes past the vtable pointer.
    uint8_t pad_08[0x10];
};

// Settings of an instance's state (inline in every user here).  [V 0x535004..0x535025]
static inline const Unk_PlayerMoveSettings* StateSettings(const Unk_AnimStateInstance* pInst)
{
    const Unk_AnimStateSnapshot* pSnap = sub_09e2cf0(pInst);
    if (pSnap != NULL) {
        const Unk_PlayerStateInfo* pInfo = (const Unk_PlayerStateInfo*)pSnap->m_58;
        if (pInfo != NULL && pInfo->m_68 != NULL)
            return pInfo->m_68;
    }
    return sub_04a0d80()->m_68;
}

// (1 - t) * a + t * b (inlined; same operation order in 0x535300 and 0x5351f0).
static inline float LerpF(float a, float b, float t)
{
    return (1.0f - t) * a + t * b;
}

// Progress of the instance's phase between the settings' start (+0x00) and end (+0x14) phases,
// clamped to 0..1.  1 when settings +0x18 is 1 or the start phase is 0; 0 when settings +0x04 is
// 0.  A start equal to the end is moved 0.0001 below it.  Roles of the members [I].  Inlined in
// 0x534fe0 and 0x5350d0 (each has its own copy of the constants).
static inline float PhaseProgress(const Unk_AnimStateInstance* pInst)
{
    const Unk_PlayerMoveSettings* pSettings = StateSettings(pInst);
    if (UNK_AT(int32_t, pSettings, 0x18) == 1)
        return 1.0f;
    if (UNK_AT(int32_t, pSettings, 0x04) == 0)
        return 0.0f;
    const float start = UNK_AT(float, pSettings, 0x00);
    if (start == 0.0f)
        return 1.0f;
    const float end = pSettings->m_14;
    const float from = start == end ? end - 0.0001f : start;
    float t = (pInst->sub_09e2e50() - from) / (end - from);
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return LerpF(0.0f, 1.0f, t);
}

// @func 0x00534f90
// Walks the player's state layer with Unk_14bd838 from 1.0.  Read by TU 543's move-mode test.
float sub_0534f90(Character* pPlayer)
{
    Unk_14bd838 blender;
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    // sub_02045d0 is the walk instantiated for this slot shape; its declaration names Unk_14eb030.
    return sub_02045d0((const Unk_14eb030*)&blender, pLayer, 1.0f);
}

// @func 0x00535280 sym=_ZN11Unk_14bd838D0Ev
// @func 0x00534fd0
Unk_14bd838::~Unk_14bd838()
{
}

// @func 0x00534fe0
// sub_05350d0's body (inlined) for the current instance of the player's state layer.  Also
// reached through the TU 531 thunk sub_051ed50.
float sub_0534fe0(Character* pPlayer)
{
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pPlayer));
    return PhaseProgress(sub_09fbd50(pLayer));
}

// @func 0x005350d0
// No callers in the image.
float sub_05350d0(const Unk_AnimStateInstance* pInst)
{
    return PhaseProgress(pInst);
}

// @func 0x005351a0
// Settings +0x18 of the player's current state is 1.  No callers in the image.
bool sub_05351a0(Character* pPlayer)
{
    return UNK_AT(int32_t, sub_04a0890(pPlayer), 0x18) == 1;
}

// @func 0x005351c0
// Stores f at +0x40 of the anim control's data record.  No callers in the image.
void sub_05351c0(Character* pPlayer, float f)
{
    UNK_AT(float, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x40) = f;
}

// @func 0x005351f0
// Splits f into its negative part (+0x4c, as a positive value) and positive part (+0x48), and
// stores at +0x44 a lerp from 1 to 0.7 by clamp((|f| - 0.4) / 0.6, 0, 1).  No callers in the image.
void sub_05351f0(Character* pPlayer, float f)
{
    Unk_9fa7b0_Data* pData = sub_09fa7b0(sub_07dcc00(pPlayer));
    const float neg = f > 0.0f ? 0.0f : -f;
    const float pos = f > 0.0f ? f : 0.0f;
    UNK_AT(float, pData, 0x4c) = neg;
    UNK_AT(float, pData, 0x48) = pos;
    float t = (fabsf(f) - 0.4f) / 0.6f;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    UNK_AT(float, pData, 0x44) = LerpF(1.0f, 0.7f, t);
}

// @func 0x00535290
float Unk_14bd838::vf_10() const
{
    return 1.0f;
}

// 1 when the instance's settings byte +0x35 is set, else 0; always true.
// @func 0x005352a0
bool Unk_14bd838::vf_18(const Unk_AnimStateInstance* pInst, float* pOut) const
{
    *pOut = UNK_AT(uint8_t, StateSettings(pInst), 0x35) != 0 ? 1.0f : 0.0f;
    return true;
}

// Lerp from a to b by f0 (f1 and f2 unused).
// @func 0x00535300
float Unk_14bd838::vf_20(const float& a, const float& b, float f0, float f1, float f2) const
{
    return LerpF(a, b, f0);
}
