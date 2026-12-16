// TU 186 (0x16bd20..0x16bed6, 14 functions), source path unknown.
// Reconstruction by claude-opus.
//
// An abstract owner of a finite state machine (vtable 0x1492a28; slots +0x40 and +0x48
// pure): the machine (finite-state-machine.cpp) at +0x08 is set up with this object as its
// owner and a state size of at least 0x20 (vf_60); the owner pointer at +0x68 is
// relocated with the machine.  The layout matches the AI skill base (skill.cpp) but the
// vtable is shorter.  All names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/ndlib-util.h"   // Unk_Fsm_14f2948, Unk_FsmState

// States of this machine have two more slots [V].
class Unk_FsmState_1492a28 : public Unk_FsmState
{
public:
    virtual void vf_30();   // +0x30
    virtual void vf_38();   // +0x38
};

struct Unk_FsmOwnerTarget
{
    uint8_t pad_00[0xb0];
    void*   field_b0;       // +0xb0
};

class Unk_FsmOwner_1492a28
{
public:
    virtual ~Unk_FsmOwner_1492a28();                                // +0x00 / +0x08
    virtual void Init(Unk_FsmOwnerTarget* pOwner);                  // +0x10
    virtual void ClearOwner();                                      // +0x18
    virtual void vf_20();                                           // +0x20
    virtual void vf_28();                                           // +0x28
    virtual void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi);   // +0x30
    virtual void UpdateState();                                     // +0x38
    virtual void vf_40() = 0;
    virtual void vf_48() = 0;
    virtual void vf_50();
    virtual void vf_58();
    virtual uint32_t GetMaxStateSize();                             // +0x60

    void UpdateState2();
    Unk_FsmOwnerTarget* GetOwner() const;
    void* sub_016bea0() const;

    Unk_Fsm_14f2948     m_fsm;      // +0x08
    Unk_FsmOwnerTarget* m_pOwner;   // +0x68
};

static inline Unk_FsmState_1492a28* Unk_CurState(const Unk_Fsm_14f2948& fsm)
{
    return (Unk_FsmState_1492a28*)fsm.m_pState;
}

// @func 0x0016bd40 sym=_ZN20Unk_FsmOwner_1492a28D0Ev

// @func 0x0016bd20 sym=_ZN20Unk_FsmOwner_1492a28D1Ev
Unk_FsmOwner_1492a28::~Unk_FsmOwner_1492a28()
{
}

// @func 0x0016bd70
void Unk_FsmOwner_1492a28::Init(Unk_FsmOwnerTarget* pOwner)
{
    m_pOwner = pOwner;
    const uint32_t size = GetMaxStateSize();
    m_fsm.InitRaw(this, size < 0x20 ? 0x20 : size, 0);
}

// @func 0x0016bdb0
void Unk_FsmOwner_1492a28::ClearOwner()
{
    m_pOwner = NULL;
}

// @func 0x0016bdc0
void Unk_FsmOwner_1492a28::vf_20()
{
}

// @func 0x0016bdd0
void Unk_FsmOwner_1492a28::vf_28()
{
    vf_20();
}

// @func 0x0016bde0
// The machine's relocate (slot +0x10) is called through its vtable [V 0x16bdff].
void Unk_FsmOwner_1492a28::Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Fsm_14f2948* pFsm = &m_fsm;
    pFsm->sub_0c028a0(delta, (const void*)lo, (const void*)hi);
    char* p = (char*)m_pOwner;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pOwner = (Unk_FsmOwnerTarget*)(p + delta);
}

// @func 0x0016be30
void Unk_FsmOwner_1492a28::UpdateState()
{
    if (Unk_FsmState_1492a28* pState = Unk_CurState(m_fsm))
        pState->vf_30();
    m_fsm.sub_0c02960();
}

// @func 0x0016be60
void Unk_FsmOwner_1492a28::UpdateState2()
{
    if (Unk_FsmState_1492a28* pState = Unk_CurState(m_fsm))
        pState->vf_38();
    m_fsm.sub_0c02960();
}

// @func 0x0016be90
Unk_FsmOwnerTarget* Unk_FsmOwner_1492a28::GetOwner() const
{
    return m_pOwner;
}

// @func 0x0016bea0
void* Unk_FsmOwner_1492a28::sub_016bea0() const
{
    return m_pOwner->field_b0;
}

// @func 0x0016beb0
void Unk_FsmOwner_1492a28::vf_50()
{
}

// @func 0x0016bec0
void Unk_FsmOwner_1492a28::vf_58()
{
}

// @func 0x0016bed0
uint32_t Unk_FsmOwner_1492a28::GetMaxStateSize()
{
    return 0x20;
}
