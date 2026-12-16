// TU 983, ScriptedLegIk. [N] InitLegIk assertion. [V] vtable 0x14e8eb0.
// Reconstructed by player9.
#include "unk/scripted-leg-ik.h"
#include "unk/assert.h"

#define SCRIPTED_LEG_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/scripted-leg-ik.cpp"

class ScriptedLegIk : public ILegIk {
public:
    ~ScriptedLegIk() override;
    void InitLegIk(void*, Unk_LegIkChain*) override;
    void Relocate(ptrdiff_t, uintptr_t, uintptr_t) override;
    void vf_20() override;
    void vf_28(U8*, void*, bool) override;
    virtual void InitLegIk(void*, Unk_LegIkChain*, Unk_ArmIkChain*);

    Unk_ArmIkChain* left;
    Unk_ArmIkChain* right;
};

// @func 0x0095f4a0 sym=_ZN13ScriptedLegIk9InitLegIkEPvP14Unk_LegIkChain
void ScriptedLegIk::InitLegIk(void* arg, Unk_LegIkChain* legs)
{
    RECON_ASSERTF(false, "false", SCRIPTED_LEG_IK_FILE, "InitLegIk", 0x15,
                  "This variant of ILegIk::InitLegIk() is not intended to be used on ScriptedLegIk");
    InitLegIk(arg, legs, nullptr);
}

// @func 0x0095f530 sym=_ZN13ScriptedLegIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain
void ScriptedLegIk::InitLegIk(void* arg, Unk_LegIkChain* legs, Unk_ArmIkChain* arms)
{
    ILegIk::InitLegIk(arg, legs);
    left = arms;
    right = arms + 1;
}

// @func 0x0095f560
void ScriptedLegIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    ILegIk::Relocate(delta, lo, hi);
    char* q = reinterpret_cast<char*>(left);
    if (q < reinterpret_cast<char*>(hi) && q >= reinterpret_cast<char*>(lo) && q)
        left = reinterpret_cast<Unk_ArmIkChain*>(q + delta);
    q = reinterpret_cast<char*>(right);
    if (q < reinterpret_cast<char*>(hi) && q >= reinterpret_cast<char*>(lo) && q)
        right = reinterpret_cast<Unk_ArmIkChain*>(q + delta);
}

// @func 0x0095f5c0
void ScriptedLegIk::vf_20()
{
    ILegIk::vf_20();
}

// @func 0x0095f5d0
void ScriptedLegIk::vf_28(U8* character, void* arg, bool)
{
    using namespace Unk_ScriptedIk;
    static_cast<Unk_14e36d0*>(arg)->sub_07ef510();
    auto parent = reinterpret_cast<BoundFrame*>(character + 0xd0)->GetLocatorWs();
    auto oldLeft = rotation(m_pLeft);
    auto oldRight = rotation(m_pRight);
    bool validL, validR;
    auto l = sub_09ce820(layer(character), 0xbe502de9, &validL, nullptr, nullptr);
    auto r = sub_09ce820(layer(character), 0xcecf5693, &validR, nullptr, nullptr);
    if (validL && validR) {
        auto leftFoot = world(parent, l);
        auto rightFoot = world(parent, r);
        ILegIk::DoLegIk(character, static_cast<Unk_LegIkState*>(arg), leftFoot.m_pos, rightFoot.m_pos);
        applyRotation(m_pLeft, oldLeft, leftFoot.m_rot);
        applyRotation(m_pRight, oldRight, rightFoot.m_rot);
    }
    const float blend = vf_48(static_cast<Unk_LegIkScaleSource*>(arg));
    solveArms(character, parent, blend, left, right, false);
}

// @func 0x0095ff40 sym=_ZN13ScriptedLegIkD1Ev
// @func 0x0095ff50 sym=_ZN13ScriptedLegIkD0Ev
ScriptedLegIk::~ScriptedLegIk()
{
    // [V] No owned chains to destroy.
}
