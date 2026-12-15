// Reconstruction of TU 1262 (0xacacc0..0xacb155, 7 functions) by render-44.
// No source-path string: apart from the two per-TU helper copies the TU holds no strings.  It sits
// between TU 1261 (path unknown) and TU 1266 (ndlib/render/draw-control.cpp); tu_modules.csv
// labels it ndlib/render by neighbour interpolation.  A module label is not a path, so the file
// lives in src/unsorted/.
//
// One global, g_180ca80 (Unk_Obj180ca80, unk/render.h): up to five timed entries added by
// process-explosion.cpp and aged/copied each frame by common-drawscript.cpp.  Names stay
// placeholders.
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"            // Clock
#include "unk/joint-modifiers.h"    // sub_0a74fc0
#include "unk/render.h"

// @func 0x00acacc0 sym=_ZL11sub_0acacc0PcmPKcz
// @func 0x00acad80 sym=_ZL11sub_0acad80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0acacc0, sub_0acad80)

// @func 0x00acaea0
// [V] count = 0 and the start/duration arrays (+0xb0..+0xd8) zeroed; positions left as they are.
Unk_Obj180ca80::Unk_Obj180ca80()
{
    m_count = 0;
    for (int i = 0; i < 5; i++)
    {
        m_start[i] = 0;
        m_duration[i] = 0;
    }
}

// @func 0x00acaec0
// Bare `ret`; no caller or pointer slot found.  INFERRED: an empty member of the same object.
void sub_0acaec0(void)
{
}

// @func 0x00acaed0
// [V] Adds one entry when fewer than five are in use; otherwise does nothing.
void sub_0acaed0(Unk_Obj180ca80* p, float a, float b, const Unk_Vec4f* pos, const int32_t* durationTicks)
{
    uint32_t i = p->m_count;
    if (i > 4)
        return;

    __m128 v = _mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps(pos->m), 7);   // w = 0
    _mm_storeu_ps(p->m_pos[i].m, v);
    _mm_storeu_ps(p->m_param[i].m, _mm_setr_ps(1.0f / (a * a), b, b, a));

    p->m_start[i] = sub_0a74fc0()->m_frame;
    p->m_duration[p->m_count] = *durationTicks;
    p->m_count++;
}

// @func 0x00acaf60
// [V] Ages every entry: an entry whose age exceeds its duration is removed by shifting the later
// entries down; otherwise pos.w = 3 * age / duration.  Then copies the surviving entries into the
// draw-script record `out`: count to +0x860, positions transformed by the matrix at
// *(out + 0xd8) + 0x40 (w kept) to +0x930[], parameters to +0x980[].
void sub_0acaf60(Unk_Obj180ca80* p, uint8_t* out)
{
    if (p->m_count == 0)
    {
        *(uint64_t*)(out + 0x860) = 0;
        return;
    }

    for (uint32_t i = 0; i < p->m_count; i++)
    {
        float age = (float)(sub_0a74fc0()->m_frame - p->m_start[i]) / 300.0f;
        float duration = (float)p->m_duration[i] / 300.0f;
        if (age > duration)
        {
            uint32_t n = p->m_count - 1;
            for (uint32_t j = i; j < n; j++)
            {
                p->m_pos[j] = p->m_pos[j + 1];
                p->m_param[j] = p->m_param[j + 1];
                p->m_start[j] = p->m_start[j + 1];
                p->m_duration[j] = p->m_duration[j + 1];
            }
            p->m_count = n;
            // BUG (original): i is still incremented, so the entry moved into slot i is not aged
            // this frame.
        }
        else
        {
            p->m_pos[i].m[3] = age / duration * 3.0f;
        }
    }

    uint32_t count = p->m_count;
    *(uint64_t*)(out + 0x860) = count;
    if (count == 0)
        return;

    for (uint64_t k = 0; k < p->m_count; k++)
    {
        __m128 v = _mm_loadu_ps(p->m_pos[k].m);
        const uint8_t* m = *(const uint8_t* const*)(out + 0xd8);
        __m128 r = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_permute_ps(v, 0xaa), _mm_loadu_ps((const float*)(m + 0x60))),
                                         _mm_add_ps(_mm_mul_ps(_mm_permute_ps(v, 0x00), _mm_loadu_ps((const float*)(m + 0x40))),
                                                    _mm_mul_ps(_mm_permute_ps(v, 0x55), _mm_loadu_ps((const float*)(m + 0x50))))),
                              _mm_loadu_ps((const float*)(m + 0x70)));
        _mm_storeu_ps((float*)(out + 0x930 + k * 0x10), _mm_blend_ps(r, v, 8));
        _mm_storeu_ps((float*)(out + 0x980 + k * 0x10), _mm_loadu_ps(p->m_param[k].m));
    }
}

// @func 0x00acb130 sym=_GLOBAL__sub_I_tu_1262.cpp
// Static initialiser: Unk_Obj180ca80::Unk_Obj180ca80() inlined on g_180ca80 [V].
Unk_Obj180ca80 g_180ca80;

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Initacb130
{
    Unk_Initacb130() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;
