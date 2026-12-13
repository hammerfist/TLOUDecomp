// shared/src/gamelib/gameplay/leg-ik/scripted-move-leg-ik.cpp (TU 987, 0x965ec0..0x966585, 7 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// ScriptedMoveLegIk: an ILegIk implementation (leg-ik.cpp, TU 984) with the same vtable
// shape as GlobeHandIk (globe-hand-ik.cpp): its two joint chains sit at +0x40 / +0x48.
// Slot 5 calls the moving solver at 0x7f31f0 after applying both hand channels (player9).
//
// Names with image evidence: ScriptedMoveLegIk, ILegIk, InitLegIk (assert message 'This
// variant of ILegIk::InitLegIk() is not intended to be used on ScriptedMoveLegIk', function
// 'InitLegIk').  Vtable vt_14e9140 (address point 0x14e9150).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // U8, U32
#include "unk/scripted-leg-ik.h"
#include "unk/anim-layer.h"    // Unk_ArmIkChain

#define SCRIPTED_MOVE_LEG_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/scripted-move-leg-ik.cpp"

// Derived from ILegIk (unk/leg-ik.h).  Adds two arm IK chains (consecutive Unk_ArmIkChain
// records, 0x50 bytes each, unk/anim-layer.h) at +0x40 / +0x48 and a second InitLegIk (slot 20).
class ScriptedMoveLegIk : public Unk_14e3990
{
public:
    virtual ~ScriptedMoveLegIk();                                              // 0, 1
    virtual void InitLegIk(void* a, Unk_LegIkChain* pLegs);                    // 2
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);        // 3
    virtual void vf_20();                                                      // 4
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag);                 // 5 (0x965ff0)
    virtual void InitLegIk(void* a, Unk_LegIkChain* pLegs, Unk_ArmIkChain* pArms);   // 20

    Unk_ArmIkChain* m_40;           // +0x40 [V 0x965f62] first arm chain
    Unk_ArmIkChain* m_48;           // +0x48 [V 0x965f6a] second arm chain (= m_40 + 1)
};

// @func 0x00966570 sym=_ZN17ScriptedMoveLegIkD2Ev
ScriptedMoveLegIk::~ScriptedMoveLegIk()
{
}

// @func 0x00966580 sym=_ZN17ScriptedMoveLegIkD0Ev

// @func 0x00965ec0 sym=_ZN17ScriptedMoveLegIk9InitLegIkEPvP14Unk_LegIkChain
// Name: InitLegIk [string-evidence: assert function name and message].
void ScriptedMoveLegIk::InitLegIk(void* a, Unk_LegIkChain* b)
{
    RECON_ASSERTF(false, "false", SCRIPTED_MOVE_LEG_IK_FILE, "InitLegIk", 0x14,
                  "This variant of ILegIk::InitLegIk() is not intended to be used on ScriptedMoveLegIk");
    InitLegIk(a, b, NULL);
}

// @func 0x00965f50 sym=_ZN17ScriptedMoveLegIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain
// The two chains are consecutive 0x50-byte records.  Caller sub_07ef1c0.
void ScriptedMoveLegIk::InitLegIk(void* a, Unk_LegIkChain* pLegs, Unk_ArmIkChain* pArms)
{
    ILegIk::InitLegIk(a, pLegs);
    m_40 = pArms;
    m_48 = pArms + 1;
}

// @func 0x00965f80
// Caller sub_07ef3a0.
void ScriptedMoveLegIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    ILegIk::Relocate(delta, lo, hi);
    char* q = (char*)m_40;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_40 = (Unk_ArmIkChain*)(q + delta);
    q = (char*)m_48;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_48 = (Unk_ArmIkChain*)(q + delta);
}

// @func 0x00965fe0
// Forwards to the base implementation.
void ScriptedMoveLegIk::vf_20()
{
    ILegIk::vf_20();
}

// @func 0x00965ff0
void ScriptedMoveLegIk::vf_28(U8* pCharacter, void* pArg, bool flag)
{
    auto parent = reinterpret_cast<BoundFrame*>(pCharacter + 0xd0)->GetLocatorWs();
    const float blend = vf_48(static_cast<Unk_LegIkScaleSource*>(pArg));
    Unk_ScriptedIk::solveArms(pCharacter, parent, blend, m_40, m_48, true);
    Unk_14e3990::vf_28(pCharacter, pArg, flag);
}
