// Reconstruction of TU 196 (0x190a80..0x190cc5, 10 functions) by o55-weap-1.
// No source-path string; the TU sits between ai/controller/animation-controllers.cpp (TU 195) and
// ai/controller/sync-action-controller.cpp (TU 197).  Module: game/ai/controller.
//
// An NPC animation controller (vtable 0x1493f28, 21 slots, 0x40 bytes; base
// Unk_AnimActionController): one AnimAction at +0x18 and a flag at +0x38.  Slot +0x90 plays
// state 0x12eed9 (flag set); slot +0x98 clears the flag and requests 0xfa5eb96e when the base
// state layer has it, else plays 0x5e6a1a20; slot +0xa0 returns the flag.  Update, reset and
// "running" (action +0x1c == 1) as in the other controllers.  The class name is a placeholder and
// the class a file-local overlay (the factory 0x190c60 has no recorded callers).
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"    // Unk_AnimActionController
#include "unk/anim-layer.h"       // AnimAction, sub_09fad80, sub_09ccfd0
#include "unk/gamelib-script.h"   // sub_07dcc00

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

class Unk_AnimController_1493f28 : public Unk_AnimActionController
{
public:
    Unk_AnimController_1493f28();
    virtual ~Unk_AnimController_1493f28();
    virtual void CtrlVf20();
    virtual void UpdateStatus();
    virtual bool CtrlVf60() const;
    virtual void vf_90();
    virtual void vf_98();
    virtual bool vf_a0() const;

    AnimAction m_action;   // +0x18 [V]
    bool       field_38;   // +0x38 [V] set by vf_90, cleared by vf_98 / CtrlVf20
};   // 0x40 [V 0x190c66]

static inline void* Unk_CtrlAnimControl(const Unk_AnimActionController* p)
{
    return sub_07dcc00(Unk_NavCharProcess(p->GetCharacter()));
}

// @func 0x00190a80 sym=_ZN26Unk_AnimController_1493f28C2Ev
Unk_AnimController_1493f28::Unk_AnimController_1493f28()
{
    field_38 = false;
}

// @func 0x00190ac0 sym=_ZN26Unk_AnimController_1493f2812UpdateStatusEv
void Unk_AnimController_1493f28::UpdateStatus()
{
    void* pAc = Unk_CtrlAnimControl(this);
    m_action.Update(pAc);
}

// @func 0x00190af0 sym=_ZNK26Unk_AnimController_1493f288CtrlVf60Ev
bool Unk_AnimController_1493f28::CtrlVf60() const
{
    return m_action.m_1c == 1;
}

// @func 0x00190b00 sym=_ZN26Unk_AnimController_1493f288CtrlVf20Ev
void Unk_AnimController_1493f28::CtrlVf20()
{
    m_action.Reset();
    field_38 = false;
}

// @func 0x00190b20 sym=_ZN26Unk_AnimController_1493f285vf_90Ev
void Unk_AnimController_1493f28::vf_90()
{
    field_38 = true;
    void* pAc = Unk_CtrlAnimControl(this);
    m_action.sub_09c80f0(pAc, 0x12eed9, 0.0f, NULL, false, false, 0.3f, 0.3f, 1, 2, 0);
}

// @func 0x00190b90 sym=_ZN26Unk_AnimController_1493f285vf_98Ev
void Unk_AnimController_1493f28::vf_98()
{
    field_38 = false;
    void* pAc = Unk_CtrlAnimControl(this);
    if (sub_09ccfd0(sub_09fad80(pAc), 0xfa5eb96e))
        m_action.Request(pAc, 0xfa5eb96e, 1, NULL, -1.0f);
    else
        m_action.sub_09c80f0(pAc, 0x5e6a1a20, 0.0f, NULL, false, false, 0.3f, 0.3f, 1, 2, 0);
}

// @func 0x00190c50 sym=_ZNK26Unk_AnimController_1493f285vf_a0Ev
bool Unk_AnimController_1493f28::vf_a0() const
{
    return field_38;
}

// @func 0x00190c60
// Factory: a new controller (0x40 bytes).
Unk_AnimController_1493f28* sub_0190c60()
{
    return new Unk_AnimController_1493f28;
}

// @func 0x00190cb0 sym=_ZN26Unk_AnimController_1493f28D2Ev
Unk_AnimController_1493f28::~Unk_AnimController_1493f28()
{
}

// @func 0x00190cc0 sym=_ZN26Unk_AnimController_1493f28D0Ev
// (deleting destructor)
