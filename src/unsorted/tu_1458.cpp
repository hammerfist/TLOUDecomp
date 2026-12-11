// Reconstruction of TU 1458 (0xc50a60..0xc50e15, 5 functions) by render-44.
// No source-path string (only the two per-TU helper copies have strings).  It sits between TU 1457
// (sceJpegEnc wrapper) and TU 1459; tu_modules.csv labels it ndlib/render/particle by neighbour
// interpolation, but the only caller in the image is ndlib/water/water-mgr.cpp (sub_0c193e0 calls
// sub_0c50d10).  Three component-wise blends of fifteen floats (Unk_FloatBlock15, unk/render.h).
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00c50a60 sym=_ZL11sub_0c50a60PcmPKcz
// @func 0x00c50b20 sym=_ZL11sub_0c50b20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c50a60, sub_0c50b20)

// @func 0x00c50c40
// out = (1 - t) * a + t * b.  Only sub_0c50d00 reaches it (tail call).
void sub_0c50c40(Unk_FloatBlock15* pOut, const Unk_FloatBlock15* pA, const Unk_FloatBlock15* pB, float t)
{
    const float s = 1.0f - t;
    for (int i = 0; i < 15; ++i)
        pOut->m_0c[i] = s * pA->m_0c[i] + t * pB->m_0c[i];
}

// @func 0x00c50d00
// Midpoint (t = 0.5 from .rodata 0x11945fc).  No caller found.
void sub_0c50d00(Unk_FloatBlock15* pOut, const Unk_FloatBlock15* pA, const Unk_FloatBlock15* pB)
{
    sub_0c50c40(pOut, pA, pB, 0.5f);
}

// @func 0x00c50d10
// out = wa * a + wb * b + wc * c (added left to right).
void sub_0c50d10(Unk_FloatBlock15* pOut, const Unk_FloatBlock15* pA, const Unk_FloatBlock15* pB,
                 const Unk_FloatBlock15* pC, float wa, float wb, float wc)
{
    for (int i = 0; i < 15; ++i)
        pOut->m_0c[i] = wa * pA->m_0c[i] + wb * pB->m_0c[i] + wc * pC->m_0c[i];
}
