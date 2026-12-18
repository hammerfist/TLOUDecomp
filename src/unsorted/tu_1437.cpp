// Reconstruction of TU 1437 (0xc22b40..0xc22e91, 8 functions) by render-44.
// No source-path string: the TU has no assert or file string of its own (only the two per-TU
// helper copies).  It sits between TU 1436 (ndlib, path unknown) and TU 1438 (path unknown, the
// light probe query evaluator sub_0c23080 called from lighting/lightenv-mgr.cpp), just before
// lighting/foreground-light-env.cpp (TU 1439).  Module ndlib/render/lighting is a low-confidence
// label (neighbour interpolation + call graph): the only caller of any function here is
// sub_0b23b50 in lightenv-mgr.cpp, which uses the counter of g_1aa0110.
//
// One object type (Unk_Obj1aa0110, unk/render.h): a dword counter at +0x00 and a vector at +0x10
// built from four floats as (1/a, 1/b, -c/a, -d/b) with refined reciprocals.  sub_0c22d20 resets
// both (with the four floats (2, -2, -1, 1) folded in: INFERRED from the folded products);
// sub_0c22d20, sub_0c22dc0 and sub_0c22e90 have no caller in the image.  Names stay placeholders.
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

// @func 0x00c22b40 sym=_ZL11sub_0c22b40PcmPKcz
// @func 0x00c22c00 sym=_ZL11sub_0c22c00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c22b40, sub_0c22c00)

// @func 0x00c22d20
// Counter = 0 and m_10 = (1/2, 1/-2, 1/2, 1/2) with refined reciprocals.  INFERRED: the body of
// sub_0c22dc0 inlined with the constant input (2, -2, -1, 1): the image keeps the two rcpps
// refinements and folds the products by -(-1) and -(1) [V 0xc22d20..0xc22d9e].
void sub_0c22d20(Unk_Obj1aa0110* p)
{
    static const float kInit[4] = { 2.0f, -2.0f, -1.0f, 1.0f };
    p->m_00 = 0;
    sub_0c22dc0(p, kInit);
}

// @func 0x00c22db0
void sub_0c22db0(Unk_Obj1aa0110* p)
{
    p->m_00 = 0;
}

// @func 0x00c22dc0
// m_10 = (1/in[0], 1/in[1], -in[2]/in[0], -in[3]/in[1]), one component at a time; every step
// stores the whole vector (four stores [V 0xc22df6, 0xc22e25, 0xc22e42, 0xc22e5f]).
void sub_0c22dc0(Unk_Obj1aa0110* p, const float* pIn)
{
    __m128 v = UnkR_Load(p->m_10);
    const __m128 a = UnkV_RecipNR(_mm_set1_ps(pIn[0]));
    v = _mm_blend_ps(a, v, 0xe);
    UnkR_Store(p->m_10, v);
    const __m128 b = UnkV_RecipNR(_mm_set1_ps(pIn[1]));
    v = _mm_blend_ps(v, b, 2);
    UnkR_Store(p->m_10, v);
    // Lanes 2 and 3 are set with the two-shufps lane insert (shufps 0xf6/0x84, 0xe7/0x24 [V]).
    const __m128 c = _mm_mul_ps(UnkV_Splat0(a), _mm_sub_ps(_mm_setzero_ps(), _mm_set1_ps(pIn[2])));
    v = _mm_shuffle_ps(v, _mm_shuffle_ps(c, v, 0xf6), 0x84);
    UnkR_Store(p->m_10, v);
    const __m128 d = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), _mm_set1_ps(pIn[3])), UnkV_Splat1(b));
    v = _mm_shuffle_ps(v, _mm_shuffle_ps(d, v, 0xe7), 0x24);
    UnkR_Store(p->m_10, v);
}

// @func 0x00c22e70
void sub_0c22e70(Unk_Obj1aa0110* p)
{
    p->m_00++;
}

// @func 0x00c22e80
uint32_t sub_0c22e80(const Unk_Obj1aa0110* p)
{
    return p->m_00;
}

// @func 0x00c22e90
// Empty (a single ret); no caller and no pointer slot found.  Arguments UNRESOLVED.
void sub_0c22e90(void)
{
}
