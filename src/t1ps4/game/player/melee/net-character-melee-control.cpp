// t1ps4/src/game/player/melee/net-character-melee-control.cpp (TU 596, 0x5faa20..0x5fbd71,
// 27 functions; partially reconstructed).  Reconstruction by o55-gmel-1.  Path from the assert
// __FILE__ string (Init, Start, UpdateMovement).
//
// The melee control of a net character: class Unk_14c7450 (vtable 0x14c7460, 0x150 bytes),
// derived from the melee control base of TU 577 (Unk_14c4430, declared in unk/game-player.h).
// It holds a handle to the character (+0x128), the animation id it plays (+0x13c), that
// animation's length * 30 (+0x140) and the anim state instance it started (+0x138).  The
// accessors resolve the handle (Unk_ProcessFromHandle) and go to the character's anim control
// (sub_07dcc00) and its state layer (sub_09fad80).  Roles [I].
//
// Not reconstructed (left for a later batch): 0x5fabd0 (Start, 1136 bytes: anim fade parameter
// block with bit fields) and 0x5fb790 (843 bytes, AP reference update of move modes 0..2).
//
// Names with evidence: Init, Start, UpdateMovement (__FUNCTION__ strings of their asserts).
// Class names have no evidence (placeholders by vtable).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame
#include "unk/process.h"         // Process, Unk_ProcessFromHandle
#include "unk/game-object.h"     // sub_07dcc00
#include "unk/anim-layer.h"      // anim control / state layer entries
#include "unk/game-net.h"        // sub_03aa4f0, sub_03adbb0
#include "unk/game-player.h"     // Unk_14c4430, Unk_14c7450, sub_05d4110, sub_05d57b0, sub_05d2320

#define NET_CHARACTER_MELEE_CONTROL_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/net-character-melee-control.cpp"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// The record of sub_05d4110 has two objects (+0x20 when flag is set, +0x28 otherwise) with a
// byte at +0x28; true when the selected object exists and that byte is set.  Inlined at
// 0x5fbb80 and 0x5fb831 [V].  INFERRED helper.
static inline bool Unk_MeleeActionFlag28(const uint8_t* pRec, bool flag)
{
    if (pRec && flag && UNK_AT(const U8*, pRec, 0x20))
        return UNK_AT(U8, UNK_AT(const U8*, pRec, 0x20), 0x28) != 0;
    if (pRec && !flag && UNK_AT(const U8*, pRec, 0x28))
        return UNK_AT(U8, UNK_AT(const U8*, pRec, 0x28), 0x28) != 0;
    return false;
}

inline Unk_14c7450::Unk_14c7450()
{
    field_138 = g_1156a40;
}

// @func 0x005faa20
// Factory.
Unk_14c7450* sub_05faa20()
{
    return new Unk_14c7450;
}

// @func 0x005faa80 sym=_ZN11Unk_14c7450D1Ev
// @func 0x005faaa0 sym=_ZN11Unk_14c7450D0Ev
// Only the inlined base destructor (base vtable, then the +0x20 member's destructor).
Unk_14c7450::~Unk_14c7450()
{
}

// @func 0x005faad0
// Init: remember the melee action and the character, the animation id and its length.
void Unk_14c7450::Init(uint32_t animId, bool flag, Process* pChar, Process* pAction)
{
    RECON_ASSERT(pChar && pChar->field_30 == 0xf2c86c22u, "pChar && pChar->IsType(StringId(0xf2c86c22U))",
                 NET_CHARACTER_MELEE_CONTROL_FILE, "Init", 0x1d);
    m_pAction = pAction;
    Unk_ProcessHandle h = Unk_NetHandleOf(pChar);
    m_hChar.m_pRec = h.m_pRec;
    m_hChar.m_id = h.m_id;
    field_13c = animId;
    field_140 = 0.0f;
    field_104 = flag;
    Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00((NdGameObject*)pChar), field_13c);
    if (pAnim)
        field_140 = sub_09dc500(pAnim) * 30.0f;
    sub_03adbb0(pChar, pAction);
}

// @func 0x005fb040
// UpdateMovement: modes 0..2 and 3 have their own update; then the character's update.
void Unk_14c7450::UpdateMovement()
{
    switch (sub_05b3650()) {
    case 0:
    case 1:
    case 2:
        sub_05fb790();
        break;
    case 3:
        sub_05fbae0();
        break;
    default:
        RECON_ASSERT(false, "false && \"Unimplemented melee move mode\"", NET_CHARACTER_MELEE_CONTROL_FILE,
                     "UpdateMovement", 0x97);
        return;
    }
    if (NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id))
        sub_03aa4f0(pChar);
}

// @func 0x005fb140
void Unk_14c7450::vf_38()
{
    field_20.sub_05c76d0();
}

// @func 0x005fb150
// Current state's phase (scaled by vf_50, through sub_05d2320) while the started instance is
// in status 0x10; -1 without a character or in another status, -2 without a current instance.
float Unk_14c7450::vf_48()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (!pChar)
        return -1.0f;
    if (!sub_05fbcb0())
        return -1.0f;
    Unk_AnimStateInstance* pInst = sub_09fbd50(sub_09fad80(sub_07dcc00(pChar)));
    if (!pInst)
        return -2.0f;
    float phase = pInst->sub_09e2e50();
    return sub_05d2320(vf_50() * phase);
}

// @func 0x005fb250
float Unk_14c7450::vf_50()
{
    return sub_05d2320(field_140);
}

// @func 0x005fb260
Unk_ProcessHandle Unk_14c7450::vf_58()
{
    Unk_ProcessHandle h;
    h.m_pRec = m_hChar.m_pRec;
    h.m_id = m_hChar.m_id;
    return h;
}

// @func 0x005fb270
Process* Unk_14c7450::vf_60()
{
    return Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
}

// @func 0x005fb300
// The anim control is asked even without a character (sub_07dcc00(NULL)).
void Unk_14c7450::vf_70(const BoundFrame& apRef)
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    SetApRefOnCurrentState(sub_09fad80(sub_07dcc00(pChar)), apRef);
}

// @func 0x005fb3b0
void Unk_14c7450::vf_78()
{
}

// @func 0x005fb3c0
void Unk_14c7450::vf_80(float f)
{
    if (NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id))
        UNK_AT(float, sub_09fa7b0(sub_07dcc00(pChar)), 0x48) = f;
}

// @func 0x005fb460
float Unk_14c7450::vf_88()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (!pChar)
        return 1.0f;
    return UNK_AT(float, sub_09fa7b0(sub_07dcc00(pChar)), 0x48);
}

// @func 0x005fb500
bool Unk_14c7450::vf_90()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (!pChar)
        return false;
    return UNK_AT(U32, sub_09fa7a0(sub_07dcc00(pChar)), 0x4) != 0;
}

// @func 0x005fb5b0
void Unk_14c7450::vf_a0()
{
}

// @func 0x005fb5c0
// UNRESOLVED: the result width (xor eax, eax) does not show whether it is a bool or an int.
bool Unk_14c7450::vf_a8()
{
    return false;
}

// @func 0x005fb5d0
void Unk_14c7450::vf_d0()
{
    vf_f8(false);
}

// @func 0x005fb5e0
void Unk_14c7450::vf_d8()
{
    vf_f8(true);
}

// @func 0x005fb600
void Unk_14c7450::vf_e0()
{
    sub_05b3860();
    vf_f8(true);
}

// @func 0x005fb630
void Unk_14c7450::vf_e8()
{
    vf_f8(true);
}

// @func 0x005fb650
// Like vf_48 with the second time value of the current instance (sub_09e2e70): 0 when it equals
// the phase, -1 without a character / instance or in another status.
float Unk_14c7450::vf_f0()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (!pChar)
        return -1.0f;
    if (!sub_05fbcb0())
        return -1.0f;
    Unk_AnimStateInstance* pInst = sub_09fbd50(sub_09fad80(sub_07dcc00(pChar)));
    if (!pInst)
        return -1.0f;
    float phase = pInst->sub_09e2e50();
    float t = sub_09e2e70(pInst);
    if (phase == t)
        return 0.0f;
    return sub_05d2320(vf_50() * t);
}

// @func 0x005fb780
// The flag argument is not read (the +0x20 member's 0x5c76d0 takes only the object).
void Unk_14c7450::vf_f8(bool flag)
{
    field_20.sub_05c76d0();
}

// @func 0x005fbae0
// Move mode 3: unless the melee action's +0x28 flag is set, move the character's AP reference
// onto the melee action's frame (+0x100) position.
void Unk_14c7450::sub_05fbae0()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    bool skip = false;
    if (m_pAction)
        skip = Unk_MeleeActionFlag28(sub_05d4110(m_pAction), field_104);

    BoundFrame apRef;
    sub_09ce530(sub_09fad80(sub_07dcc00(pChar)), &apRef);
    if (!skip && sub_05d57b0(m_pAction)) {
        Unk_Vec4 actionPos = UNK_AT(BoundFrame, m_pAction, 0x100).GetLocatorWs().m_pos;
        Unk_Vec4 delta = _mm_sub_ps(actionPos.m, apRef.GetLocatorWs().m_pos.m);
        apRef.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta.m, apRef.GetLocatorWs().m_pos.m)));
        SetApRefOnCurrentState(sub_09fad80(sub_07dcc00(pChar)), apRef);
    }
}

// @func 0x005fbcb0
// The anim state instance started by this control (+0x138) is in status 0x10.
bool Unk_14c7450::sub_05fbcb0()
{
    NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandle(m_hChar.m_pRec, m_hChar.m_id);
    if (!pChar)
        return false;
    return sub_09cdde0(sub_09fad80(sub_07dcc00(pChar)), field_138) == 0x10;
}
