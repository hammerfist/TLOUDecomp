// TU 1128, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a0d480 sym=_ZL11sub_0a0d480PcmPKcz


// @func 0x00a0d540 sym=_ZL11sub_0a0d540PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0d480, sub_0a0d540)
#include "unk/joint-modifiers.h"

// @func 0x00a0d660 sym=_ZN21Unk_JointModifierBaseC2EP18Unk_JointModRecord
Unk_JointModifierBase::Unk_JointModifierBase(Unk_JointModRecord* p) : m_pRecord(p) {}

// @func 0x00a0d680
void Unk_JointModifierBase::Init() { vf_40(); }

// @func 0x00a0d690
void Unk_JointModifierBase::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p=(uintptr_t)m_pRecord;
    if (p && p>=lo && p<hi) m_pRecord=(Unk_JointModRecord*)(p+delta);
}

// @func 0x00a0d6b0
void Unk_JointModifierBase::vf_20() {}

// @func 0x00a0d6c0
void Unk_JointModifierBase::vf_28() {}

// @func 0x00a0d6d0
void Unk_JointModifierBase::vf_40() { m_pRecord->m_flags|=1; }

// @func 0x00a0d6e0
void Unk_JointModifierBase::vf_48() { m_pRecord->m_flags&=~1; }

// @func 0x00a0d6f0
bool Unk_JointModifierBase::vf_50() { return m_pRecord->m_flags&1; }
// Inline destructor pair emitted with the base vtable.

// @func 0x00a0d700 sym=_ZN21Unk_JointModifierBaseD2Ev


// @func 0x00a0d710 sym=_ZN21Unk_JointModifierBaseD0Ev
