// Reconstruction of TU 642 (0x6640b0..0x6642a1, 10 functions).  Reconstruction by o55-gunk-5.
// No source-path string (no asserts); the TU sits between the vehicle TUs
// game/vehicle/hug-ground-controller.cpp (TU 639) and game/vehicle/vehicle-spline-tracker.cpp
// (TU 646) among the path-less TUs 640-645, so its file name is unknown.
//
// One NPC animation-action controller (Unk_AnimActionController subclass, vtable vt_14ca540,
// 0x20 bytes) and its factory; the factory's callers (0x9f2b0, 0x12fb20) register it beside the
// turret controller (TU 177).  Class name and roles INFERRED.  Declarations in unk/ai-controller.h.
#include <stdint.h>

#include "unk/ai-controller.h"   // Unk_AnimActionController, Unk_14ca540, NdGameObject, BoundFrame
#include "unk/anim-layer.h"      // Unk_AnimFadeParams, sub_09fad80, sub_09cd0d0
#include "unk/level.h"           // sub_07e5540

// @func 0x006640b0
// Factory: a new controller (0x20 bytes).  Callers 0x9f2b0, 0x12fb20.
Unk_14ca540* sub_06640b0()
{
    return new Unk_14ca540;
}

// @func 0x006640e0 sym=_ZN11Unk_14ca540D2Ev
// @func 0x006640f0 sym=_ZN11Unk_14ca540D0Ev
Unk_14ca540::~Unk_14ca540()
{
}

// @func 0x00664100
void Unk_14ca540::UpdateStatus()
{
}

// @func 0x00664110
bool Unk_14ca540::CtrlVf60() const
{
    return m_active;
}

// @func 0x00664120
U32 Unk_14ca540::CtrlVf80()
{
    return 0x80000;
}

// @func 0x00664130
// Plays state 0x4f2b2893 on the character's base state layer, anchored at pObj's frame rebound to
// pObj's attach point 0.
// UNRESOLVED: whether the slot returns sub_09cd0d0's instance id (rax is left holding it; no
// caller is known, the slot is only reached through the vtable).
void Unk_14ca540::vf_90(NdGameObject* pObj)
{
    m_active = true;
    BoundFrame frame(pObj->m_boundFrame);
    frame.sub_0a7c150(sub_07e5540(pObj, 0));
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00((NdGameObject*)(void*)GetCharacter()));
    Unk_AnimFadeParams params;
    params.m_a0 = 0.0f;
    params.m_a4 = 0.2f;
    params.m_a8 = 0.2f;
    params.m_c8 = 1;
    params.m_apRef = frame;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, 0x4f2b2893, &params);
}

// @func 0x00664280
void Unk_14ca540::vf_98()
{
    m_active = false;
}

// @func 0x00664290
void Unk_14ca540::vf_a0()
{
}

// @func 0x006642a0
void Unk_14ca540::vf_a8()
{
}
