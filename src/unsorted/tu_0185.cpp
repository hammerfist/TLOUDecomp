// Reconstruction of TU 185 (0x16bbc0..0x16bd15, 6 functions) by opus-night.
// No source-path string; TUs 184 and 186 have none either.  It sits among the
// t1ps4/src/game/ai/controller TUs (evade-controller.cpp TU 181, traversal-controller.cpp TU 182)
// and its class derives from the NPC controller base, so it is a game/ai/controller TU of unknown
// name.
//
// An NPC animation controller (vtable 0x1492980, 19 slots, 0x18 bytes: the base only; base
// Unk_AnimActionController): UpdateStatus does nothing, CtrlVf60 ("running") is always false, and
// its own slot +0x90 fades the character's base state layer (0x7339d08c, as in TU 177) out and then
// plays the given state name on it.  Factory 0x16bbc0 (caller npc.cpp 0x9f354).  The class name is
// a placeholder and the class a file-local overlay (no other TU touches it).
//
// UNRESOLVED: whether vf_90 returns the instance id of sub_09cd0d0 (rax is left holding it; the
// slot's callers are not known).
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"    // Unk_AnimActionController
#include "unk/anim-layer.h"       // Unk_AnimFadeParams, sub_09fa100, sub_09ce110, sub_09cd0d0
#include "unk/gamelib-script.h"   // sub_07dcc00

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

class Unk_AnimController_1492980 : public Unk_AnimActionController
{
public:
    virtual ~Unk_AnimController_1492980() {}
    virtual void UpdateStatus() {}
    virtual bool CtrlVf60() const { return false; }
    virtual void vf_90(uint32_t name);
};   // 0x18 [V 0x16bbc4]

static inline void* Unk_CtrlAnimControl(const Unk_AnimActionController* p)
{
    return sub_07dcc00(Unk_NavCharProcess(p->GetCharacter()));
}

// @func 0x0016bbc0
// Factory: a new controller (0x18 bytes).
Unk_AnimActionController* sub_016bbc0()
{
    return new Unk_AnimController_1492980;
}

// @func 0x0016bc30 sym=_ZN26Unk_AnimController_14929805vf_90Ej
void Unk_AnimController_1492980::vf_90(uint32_t name)
{
    sub_09ce110(sub_09fa100(Unk_CtrlAnimControl(this), 0x7339d08c), 2);
    Unk_AnimStateLayer* pLayer = sub_09fa100(Unk_CtrlAnimControl(this), 0x7339d08c);
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = 0.0f;
    params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, name, &params);
}

// The inline virtuals, emitted here (vtable 0x1492980 slots 0, 1, 8, 12).
// @func 0x0016bbf0 sym=_ZN26Unk_AnimController_1492980D1Ev
// @func 0x0016bc00 sym=_ZN26Unk_AnimController_1492980D0Ev
// @func 0x0016bc10 sym=_ZN26Unk_AnimController_149298012UpdateStatusEv
// @func 0x0016bc20 sym=_ZNK26Unk_AnimController_14929808CtrlVf60Ev
