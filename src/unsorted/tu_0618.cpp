// tu_0618.cpp
//
// TU 618 (0x6259f0..0x6261a1, 6 functions; 5 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 617 and TU 619, HUD element TUs used by hud.cpp, TU 606).
//
// One HUD element, Unk_Hud14c7f90 (unk/render.h), and a colour-curve lookup with no callers in
// the image (probably the out-of-line copy of a helper inlined in the draw).  Names are
// placeholders; roles INFERRED.
//
// Not reconstructed (claim released): 0x625ad0 (1699 bytes), the draw slot.  It reads the layout
// record at LookupPointer(0x9353ed16) +0x90 (no layout yet), HudGameState +0x118c..+0x11c4, and
// builds per-segment offsets from the loop index with the integer-to-float bit idiom (constants
// 0x10fd380..0x10fd3a0), which would need that record laid out first.
#include <stddef.h>
#include <stdint.h>

#include "unk/render.h"     // Unk_Hud14c7f90
#include "unk/simd-vec.h"   // Unk_Vec4

// INFERRED: key of a descending colour curve (key, rgba, next), 0x20 bytes [V 0x625a03..0x625a45].
struct Unk_HudCurveKey
{
    float            m_key;      // +0x00
    float            m_value[4]; // +0x04 (unaligned)
    uint8_t          pad_14[4];
    Unk_HudCurveKey* m_next;     // +0x18
};

// @func 0x006259f0
// Walks forward while the next key is greater than t, then interpolates linearly towards the next
// key (or returns the last value).  An empty curve gives (1, 1, 1, 1) (0x10fd350).  [V]
Unk_Vec4 sub_06259f0(const Unk_HudCurveKey* pKey, float t)
{
    if (pKey == NULL)
        return Unk_Vec4(_mm_set1_ps(1.0f));
    const Unk_HudCurveKey* pNext;
    while ((pNext = pKey->m_next) != NULL && pNext->m_key > t)
        pKey = pNext;
    const __m128 v = _mm_setr_ps(pKey->m_value[0], pKey->m_value[1], pKey->m_value[2], pKey->m_value[3]);
    if (pNext == NULL)
        return Unk_Vec4(v);
    const float f = (pKey->m_key - t) / (pKey->m_key - pNext->m_key);
    const __m128 d = _mm_sub_ps(_mm_loadu_ps(pNext->m_value), v);
    return Unk_Vec4(_mm_add_ps(v, _mm_mul_ps(_mm_set1_ps(f), d)));
}

// @func 0x00625a90
// Element bit 0x100; the base members are written here.  [V]
Unk_Hud14c7f90::Unk_Hud14c7f90()
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x100u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_40 = 1.0f;
}

// @func 0x00626190 sym=_ZN14Unk_Hud14c7f90D0Ev
// @func 0x00626180 sym=_ZN14Unk_Hud14c7f90D2Ev
Unk_Hud14c7f90::~Unk_Hud14c7f90()
{
}

// @func 0x006261a0
void Unk_Hud14c7f90::vf_10()
{
}
