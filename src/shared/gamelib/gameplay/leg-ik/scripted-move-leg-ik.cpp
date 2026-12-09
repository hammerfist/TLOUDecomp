// shared/src/gamelib/gameplay/leg-ik/scripted-move-leg-ik.cpp (TU 987, 0x965ec0..0x966585, 7 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// ScriptedMoveLegIk: an ILegIk implementation (leg-ik.cpp, TU 984) with the same vtable
// shape as GlobeHandIk (globe-hand-ik.cpp): its two joint chains sit at +0x40 / +0x48.
// Slot 5 (0x965ff0, the per-frame solve: two anim-channel lookups and an arm IK solve per
// chain) is not reconstructed yet.
//
// Names with image evidence: ScriptedMoveLegIk, ILegIk, InitLegIk (assert message 'This
// variant of ILegIk::InitLegIk() is not intended to be used on ScriptedMoveLegIk', function
// 'InitLegIk').  Vtable vt_14e9140 (address point 0x14e9150).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // U8, U32

#define SCRIPTED_MOVE_LEG_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/scripted-move-leg-ik.cpp"

struct Unk_JointChain;

// Base class (leg-ik.cpp, TU 984).
struct Unk_LegIkBase;
void sub_095ff60(Unk_LegIkBase* self, void* a, void* b);
void sub_095ff70(Unk_LegIkBase* self, ptrdiff_t delta, uintptr_t lo, uintptr_t hi);
void sub_095ffb0(Unk_LegIkBase* self);   // base slot 4

class ScriptedMoveLegIk
{
public:
    virtual ~ScriptedMoveLegIk();                                        // 0, 1
    virtual void InitLegIk(void* a, void* b);                            // 2
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);  // 3
    virtual void vf_20();                                                // 4
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag);           // 5 (0x965ff0, not reconstructed)
    virtual void vf_30(); virtual void vf_38(); virtual void vf_40(); virtual void vf_48();
    virtual void vf_50(); virtual void vf_58(); virtual void vf_60(); virtual void vf_68();
    virtual void vf_70(); virtual void vf_78(); virtual void vf_80(); virtual void vf_88();
    virtual void vf_90(); virtual void vf_98();
    virtual void InitLegIk(void* a, void* b, Unk_JointChain* pChains);   // 20

    U8              pad_08[0x38];   // base fields (sub_095ff60)
    Unk_JointChain* m_pLeft;        // +0x40
    Unk_JointChain* m_pRight;       // +0x48
};

// @func 0x00966570 sym=_ZN17ScriptedMoveLegIkD2Ev
ScriptedMoveLegIk::~ScriptedMoveLegIk()
{
}

// @func 0x00966580 sym=_ZN17ScriptedMoveLegIkD0Ev

// @func 0x00965ec0 sym=_ZN17ScriptedMoveLegIk9InitLegIkEPvS0_
// Name: InitLegIk [string-evidence: assert function name and message].
void ScriptedMoveLegIk::InitLegIk(void* a, void* b)
{
    RECON_ASSERTF(false, "false", SCRIPTED_MOVE_LEG_IK_FILE, "InitLegIk", 0x14,
                  "This variant of ILegIk::InitLegIk() is not intended to be used on ScriptedMoveLegIk");
    InitLegIk(a, b, NULL);
}

// @func 0x00965f50 sym=_ZN17ScriptedMoveLegIk9InitLegIkEPvS0_P14Unk_JointChain
// The two chains are consecutive 0x50-byte records.  Caller sub_07ef1c0.
void ScriptedMoveLegIk::InitLegIk(void* a, void* b, Unk_JointChain* pChains)
{
    sub_095ff60((Unk_LegIkBase*)this, a, b);
    m_pLeft = pChains;
    m_pRight = (Unk_JointChain*)((U8*)pChains + 0x50);
}

// @func 0x00965f80
// Caller sub_07ef3a0.
void ScriptedMoveLegIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    sub_095ff70((Unk_LegIkBase*)this, delta, lo, hi);
    char* q = (char*)m_pLeft;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pLeft = (Unk_JointChain*)(q + delta);
    q = (char*)m_pRight;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pRight = (Unk_JointChain*)(q + delta);
}

// @func 0x00965fe0
// Forwards to the base implementation.
void ScriptedMoveLegIk::vf_20()
{
    sub_095ffb0((Unk_LegIkBase*)this);
}
