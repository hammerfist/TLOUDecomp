// TU 99 (no source path; 0x8f360..0x8f67c, 15 functions).  Reconstruction by o55-gunk-2.
//
// Why the path is unknown: no __FILE__ or other path string in the TU.  It sits between
// t1ps4/src/game/ai/npc-speech-controller.cpp (TU 98) and
// t1ps4/src/game/ai/action-pack/cinematic-action-pack.cpp (TU 101): probably another action pack
// of that directory [I].
//
// Contents (class in unk/nav.h):
//   * Unk_TurretActionPack (vtable 0x147e3f8, 31 slots): the action pack constructed with
//     Unk_ActionPack::kTurretActionPack, with a process handle at +0xb8 / +0xc0 (the turret).
//     Constructor, handle setter, two identical handle getters, and its overrides.
//   * The inline default bodies of Unk_ActionPack's vf_40, vf_48, vf_68, vf_90 and vf_f0,
//     emitted once here; the base vtable (vt_14e5548) and other pack vtables point at them.
//
// Byte matching (clang 3.8.1): the remaining differences are vmovaps vs vmovups, lea vs GOTPCREL
// for the vtable / globals, one redundant `xor eax, eax` in the handle getters, and vf_c0's kept rsi.
//
// UNRESOLVED: the role of vf_70 (+ (0, 2, 0, 2): two units up, and w also gets 2 from the constant
// vector at 0x1095b40) and the object size.
#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/game-ai.h"       // sub_008f3f0, sub_008f480, sub_06b0740
#include "unk/nav.h"           // Unk_ActionPack, Unk_TurretActionPack
#include "unk/process.h"       // Process, Unk_ProcessFromHandle
#include "unk/simd-vec.h"

static_assert(offsetof(Unk_TurretActionPack, m_hTurret) == 0xb8, "m_hTurret offset");

// @func 0x0008f360 sym=_ZN20Unk_TurretActionPackC2ERK10BoundFrameP5Level
// The registration offset (0, 0, -0.35, 0) is the constant at 0x1095b20; spawner id 0.
Unk_TurretActionPack::Unk_TurretActionPack(const BoundFrame& frame, Level* pLevel)
    : Unk_ActionPack(kTurretActionPack, Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, -0.35f, 0.0f)), frame, pLevel, 0)
{
    m_hTurret.m_pRec = NULL;
    m_hTurret.m_id = 0;
}

// @func 0x0008f3c0
void sub_008f3c0(Unk_TurretActionPack* pAp, Process* pTurret)
{
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (pTurret) {
        pRec = pTurret->m_pHandle;
        id = pTurret->field_8c;
    }
    pAp->m_hTurret.m_pRec = pRec;
    pAp->m_hTurret.m_id = id;
}

// @func 0x0008f3f0
// Same body as sub_008f480.
Process* sub_008f3f0(Unk_ActionPack* pAp)
{
    Unk_TurretActionPack* pTap = static_cast<Unk_TurretActionPack*>(pAp);
    return Unk_ProcessFromHandle(pTap->m_hTurret.m_pRec, pTap->m_hTurret.m_id);
}

// @func 0x0008f480
Process* sub_008f480(const Unk_ActionPack* pAp)
{
    const Unk_TurretActionPack* pTap = static_cast<const Unk_TurretActionPack*>(pAp);
    return Unk_ProcessFromHandle(pTap->m_hTurret.m_pRec, pTap->m_hTurret.m_id);
}

// @func 0x0008f510
void Unk_TurretActionPack::vf_20()
{
}

// @func 0x0008f520
// The turret process (when still alive) releases its user, then the base clears the reserver.
// m_hTurret itself is not cleared.
// UNRESOLVED: as in TraversalActionPack::vf_c0 (0x894a00), the image keeps rsi in r14 and passes it
// on to the base slot (0x878550 ignores it): the slot may take an argument the base declaration
// (unk/nav.h) does not have.
void Unk_TurretActionPack::vf_c0()
{
    if (Process* pTurret = Unk_ProcessFromHandle(m_hTurret.m_pRec, m_hTurret.m_id))
        sub_06b0740(pTurret, NULL);
    Unk_ActionPack::vf_c0();
}

// @func 0x0008f5c0 sym=_ZN20Unk_TurretActionPackD2Ev
// @func 0x0008f5d0 sym=_ZN20Unk_TurretActionPackD0Ev
Unk_TurretActionPack::~Unk_TurretActionPack()
{
}

// @func 0x0008f5f0
void* Unk_ActionPack::vf_40() const
{
    return NULL;
}

// @func 0x0008f600
void Unk_ActionPack::vf_48(void* p)
{
}

// @func 0x0008f610
// Identity locator: position (0, 0, 0, 0), rotation (0, 0, 0, 1) (constant at 0x1095b30).
Locator Unk_ActionPack::vf_68()
{
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x0008f630
Unk_Vec4 Unk_TurretActionPack::vf_70() const
{
    return _mm_add_ps(m_frame.m_loc.m_pos.m, _mm_setr_ps(0.0f, 2.0f, 0.0f, 2.0f));
}

// @func 0x0008f650
float Unk_ActionPack::vf_90()
{
    return 0.0f;
}

// @func 0x0008f660
void Unk_TurretActionPack::vf_e0(const uint32_t* p)
{
}

// @func 0x0008f670
Unk_Vec4 Unk_ActionPack::vf_f0() const
{
    return _mm_setzero_ps();
}
