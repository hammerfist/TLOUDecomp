// Reconstruction of TU 187 (0x16bee0..0x16c0d4, 22 functions) by opus-night.
// No source-path string; TUs 186 and 188 have none either.  It sits among the
// t1ps4/src/game/ai/controller TUs (as TU 185) and its class derives from the NPC controller base, so
// it is a game/ai/controller TU of unknown name.
//
// An NPC controller that owns an item store (vtable 0x1492aa0, 0x210 bytes [V 0x16bee7]): an
// AnimAction at +0x18 and an Unk_InvStore (game-inventory.cpp, TU 92) at +0x38, initialised with the
// network or single-player item table and no owner.  UpdateStatus updates the action; CtrlVf60 is
// always false; its own slots +0x90..+0x100 forward to the store functions and +0x108 / +0x110
// return the store.  Factory 0x16bee0 (caller 0x12fb20).  The class name is a placeholder and the
// class a file-local overlay (no other TU touches it).
//
// UNRESOLVED: which of the two store accessors (+0x108 0x16c0c0, +0x110 0x16c0d0, same body) is the
// const one; the order below is a guess.
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"    // Unk_AnimActionController
#include "unk/anim-layer.h"       // AnimAction
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/game-net.h"         // Unk_NetIsNetGame
#include "unk/game-player.h"      // Unk_InvStore and the TU 92 functions

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

class Unk_InvController_1492aa0 : public Unk_AnimActionController
{
public:
    Unk_InvController_1492aa0()
    {
        sub_0088d00(&m_store, Unk_NetIsNetGame() ? 0x8085ccc0 : 0xa4e73537, NULL, NULL, NULL);
    }
    virtual ~Unk_InvController_1492aa0() {}
    virtual void UpdateStatus();
    virtual bool CtrlVf60() const { return false; }

    virtual int32_t vf_90(uint32_t id, int32_t count);                                   // +0x90
    virtual int32_t vf_98(uint32_t kind, int32_t count, const Unk_InvItem** ppOut);      // +0x98
    virtual int32_t vf_a0(uint32_t id, int32_t count, int32_t* pRemoved);                // +0xa0
    virtual int32_t vf_a8(uint32_t id) const;                                            // +0xa8
    virtual const Unk_InvItem* vf_b0(uint32_t id) const;                                 // +0xb0
    virtual int32_t vf_b8(uint32_t id) const;                                            // +0xb8
    virtual uint32_t vf_c0(int32_t slot) const;                                          // +0xc0
    virtual uint32_t vf_c8(int32_t slot) const;                                          // +0xc8
    virtual const uint16_t* vf_d0() const;                                               // +0xd0
    virtual bool vf_d8(uint32_t id) const;                                               // +0xd8
    virtual bool vf_e0(uint32_t kind) const;                                             // +0xe0
    virtual bool vf_e8(uint32_t id) const;                                               // +0xe8
    virtual const Unk_InvItem* vf_f0(uint32_t id) const;                                 // +0xf0
    virtual const Unk_InvItem* vf_f8(uint32_t id) const;                                 // +0xf8
    virtual int32_t vf_100() const;                                                      // +0x100
    virtual Unk_InvStore* vf_108();                                                      // +0x108
    virtual const Unk_InvStore* vf_110() const;                                          // +0x110

    AnimAction   m_action;   // +0x18 [V 0x16bf10]
    Unk_InvStore m_store;    // +0x38 [V 0x16bf1c]
};   // 0x210 [V 0x16bee7]

// @func 0x0016bee0
// Factory: a new controller (0x210 bytes).
Unk_AnimActionController* sub_016bee0()
{
    return new Unk_InvController_1492aa0;
}

// @func 0x0016bf80 sym=_ZN25Unk_InvController_1492aa012UpdateStatusEv
void Unk_InvController_1492aa0::UpdateStatus()
{
    if (Unk_NavCharacter* pChar = GetCharacter())
        m_action.Update(sub_07dcc00(Unk_NavCharProcess(pChar)));
}

// @func 0x0016bfd0 sym=_ZN25Unk_InvController_1492aa05vf_90Eji
int32_t Unk_InvController_1492aa0::vf_90(uint32_t id, int32_t count)
{
    return sub_0088f30(&m_store, id, count);
}

// @func 0x0016bfe0 sym=_ZN25Unk_InvController_1492aa05vf_98EjiPPK11Unk_InvItem
int32_t Unk_InvController_1492aa0::vf_98(uint32_t kind, int32_t count, const Unk_InvItem** ppOut)
{
    return sub_00892a0(&m_store, kind, count, ppOut);
}

// @func 0x0016bff0 sym=_ZN25Unk_InvController_1492aa05vf_a0EjiPi
int32_t Unk_InvController_1492aa0::vf_a0(uint32_t id, int32_t count, int32_t* pRemoved)
{
    return sub_0089490(&m_store, id, count, pRemoved);
}

// @func 0x0016c000 sym=_ZNK25Unk_InvController_1492aa05vf_a8Ej
int32_t Unk_InvController_1492aa0::vf_a8(uint32_t id) const
{
    return sub_0088ea0(&m_store, id);
}

// @func 0x0016c010 sym=_ZNK25Unk_InvController_1492aa05vf_b0Ej
const Unk_InvItem* Unk_InvController_1492aa0::vf_b0(uint32_t id) const
{
    return sub_0088ed0(&m_store, id);
}

// @func 0x0016c020 sym=_ZNK25Unk_InvController_1492aa05vf_b8Ej
int32_t Unk_InvController_1492aa0::vf_b8(uint32_t id) const
{
    return sub_0089540(&m_store, id);
}

// @func 0x0016c030 sym=_ZNK25Unk_InvController_1492aa05vf_c0Ei
uint32_t Unk_InvController_1492aa0::vf_c0(int32_t slot) const
{
    return sub_0089580(&m_store, slot);
}

// @func 0x0016c040 sym=_ZNK25Unk_InvController_1492aa05vf_c8Ei
uint32_t Unk_InvController_1492aa0::vf_c8(int32_t slot) const
{
    return sub_0089590(&m_store, slot);
}

// @func 0x0016c050 sym=_ZNK25Unk_InvController_1492aa05vf_d0Ev
const uint16_t* Unk_InvController_1492aa0::vf_d0() const
{
    return sub_0089b60(&m_store);
}

// @func 0x0016c060 sym=_ZNK25Unk_InvController_1492aa05vf_d8Ej
bool Unk_InvController_1492aa0::vf_d8(uint32_t id) const
{
    return sub_00895a0(&m_store, id);
}

// @func 0x0016c070 sym=_ZNK25Unk_InvController_1492aa05vf_e0Ej
bool Unk_InvController_1492aa0::vf_e0(uint32_t kind) const
{
    return sub_00897a0(&m_store, kind);
}

// @func 0x0016c080 sym=_ZNK25Unk_InvController_1492aa05vf_e8Ej
bool Unk_InvController_1492aa0::vf_e8(uint32_t id) const
{
    return sub_0089850(&m_store, id);
}

// @func 0x0016c090 sym=_ZNK25Unk_InvController_1492aa05vf_f0Ej
const Unk_InvItem* Unk_InvController_1492aa0::vf_f0(uint32_t id) const
{
    return sub_0089b70(&m_store, id);
}

// @func 0x0016c0a0 sym=_ZNK25Unk_InvController_1492aa05vf_f8Ej
const Unk_InvItem* Unk_InvController_1492aa0::vf_f8(uint32_t id) const
{
    return sub_0089bd0(&m_store, id);
}

// @func 0x0016c0b0 sym=_ZNK25Unk_InvController_1492aa06vf_100Ev
int32_t Unk_InvController_1492aa0::vf_100() const
{
    return sub_0089c30(&m_store);
}

// @func 0x0016c0c0 sym=_ZN25Unk_InvController_1492aa06vf_108Ev
Unk_InvStore* Unk_InvController_1492aa0::vf_108()
{
    return &m_store;
}

// @func 0x0016c0d0 sym=_ZNK25Unk_InvController_1492aa06vf_110Ev
const Unk_InvStore* Unk_InvController_1492aa0::vf_110() const
{
    return &m_store;
}

// The inline virtuals, emitted here (vtable 0x1492aa0 slots 0, 1, 8, 12).
// @func 0x0016bf60 sym=_ZN25Unk_InvController_1492aa0D1Ev
// @func 0x0016bf70 sym=_ZN25Unk_InvController_1492aa0D0Ev
// @func 0x0016bfc0 sym=_ZNK25Unk_InvController_1492aa08CtrlVf60Ev
