// Reconstruction of TU 497 (0x4cfeb0..0x4d0125, 4 functions) by play-9.
// No source-path string; the TU lies between game/player/player-ride-horse.cpp's neighbours
// (TUs 494..496) and player-fire.cpp (TU 500).  Module: game/player (tu_modules.csv, neighbour
// interpolation, medium).
//
// The player's align evaluator: a subclass (placeholder Unk_14bb260, vtable 0x14bb260) of the
// state-layer align evaluator of TU 1102 (Unk_14eb280).  It overrides only slot +0x18: for the
// align modes 7..9 of the state's move settings (1-based: values 7, 8, 9 of
// Unk_PlayerMoveSettings::m_alignMode) the rotation is replaced by the instance's align rotation
// taken relative to its frame.  sub_04cfeb0 runs the evaluator over a state layer and returns the
// result as a delta in the space of the start locator.
// Both classes are declared in unk/anim-layer.h.  All names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/game-object.h"
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"     // Unk_14bb260, sub_00e8b30, sub_09e6500
#include "unk/game-player.h"    // sub_05395f0

// @func 0x004cfeb0
// Align delta of a state layer from *pLoc, in the space of *pLoc.  Caller: player.cpp 0x49eb01.
void sub_04cfeb0(void* pSelf, Character* pPlayer, const Unk_AnimStateLayer* pLayer, const Locator* pLoc,
                 Locator* pDelta, float scale)
{
    Unk_14bb260 eval(pPlayer, scale, *pLoc);
    const Locator res = sub_00e8b30(&eval, pLayer, *pLoc);
    const __m128 inv = UnkQ_Conj(pLoc->m_rot.m);
    const __m128 d = _mm_sub_ps(res.m_pos.m, pLoc->m_pos.m);
    pDelta->m_pos.m = _mm_add_ps(UnkQ_Rotate(inv, d), _mm_setzero_ps());
    pDelta->m_rot.m = UnkQ_Mul(inv, res.m_rot.m);
}

// @func 0x004d0000 sym=_ZN11Unk_14bb260D1Ev
// @func 0x004d0120 sym=_ZN11Unk_14bb260D0Ev
Unk_14bb260::~Unk_14bb260()
{
}

// @func 0x004d0010
bool Unk_14bb260::vf_18(Unk_AnimStateInstance* pInst, Locator* pOut)
{
    const Unk_PlayerMoveSettings* pSettings = sub_05395f0(pInst);
    Locator loc;
    const bool ok = Unk_14eb280::vf_18(pInst, &loc);
    if (ok && pSettings->m_alignMode >= 7 && pSettings->m_alignMode <= 9) {
        const Locator align = sub_09e6500(pInst);
        BoundFrame& frame = const_cast<BoundFrame&>(pInst->sub_09e2d40());
        const Locator cur = frame.GetLocatorWs();
        loc.m_rot.m = UnkQ_Mul(UnkQ_Conj(cur.m_rot.m), align.m_rot.m);
    }
    *pOut = loc;   // written even when the base found no align [V 0x4d00f2]
    return ok;
}
