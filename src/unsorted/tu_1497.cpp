// TU 1497 (0xc73ab0..0xc73f28, 2 functions): Euler angles <-> quaternion.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): Ken Shoemake's "Euler Angle Conversion"
// (Graphics Gems IV, 1994) Eul_ToQuat, and a quaternion-to-Euler wrapper that goes
// through the 3x3 matrix helpers of TU 1495.  The order code is Shoemake's packed
// form (bit 0 frame, bit 1 repetition, bit 2 parity, bits 3-4 inner axis).
// Function and class names are UNRESOLVED.
//
// Vectors are 16-byte objects passed by hidden reference and returned through
// sret (`mov rax, rdi`-style), so Unk_Vec4 (non-trivial copy) is used.

#include <stdint.h>
#include <math.h>

#include "unk/mat33.h"

// @func 0x00c73ab0
// Shoemake Eul_ToQuat: angles (x, y, z) in lanes 0..2 of `angles`, result
// quaternion (x, y, z, w).  Float arithmetic throughout; sin/cos via _FSin.
// The result starts as identity (0, 0, 0, 1) (0x1198c50) and the lanes i, j, k, w
// are overwritten.  The parity fix-up is `0 - a[j]` (vsubps from zero), not a sign
// flip, so +0 stays +0.
Unk_Vec4 sub_0c73ab0(const Unk_Vec4 &angles, uint32_t order)
{
    float in[4];
    _mm_storeu_ps(in, angles.m);

    const uint32_t f = order & 1;
    const uint32_t s = (order >> 1) & 1;
    const uint32_t n = (order >> 2) & 1;
    const uint32_t i = ((order >> 3) & 3) % 3;  // EulSafe[]
    const uint32_t j = (i + n + 1) % 3;         // EulNext[i + n]
    const uint32_t k = (i + 2 - n) % 3;         // EulNext[i + 1 - n]

    float ax = in[0], ay = in[1], az = in[2];
    if (f) {
        const float t = ax;
        ax = az;
        az = t;
    }
    if (n)
        ay = -ay;

    const float ti = ax * 0.5f, tj = ay * 0.5f, th = az * 0.5f;
    const float ci = cosf(ti), cj = cosf(tj), ch = cosf(th);
    const float si = sinf(ti), sj = sinf(tj), sh = sinf(th);
    const float cc = ci * ch, cs = ci * sh, sc = si * ch, ss = si * sh;

    float q[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (s) {
        q[i] = cj * (cs + sc);
        q[j] = sj * (cc + ss);
        q[k] = sj * (cs - sc);
        q[3] = cj * (cc - ss);
    } else {
        q[i] = cj * sc - sj * cs;
        q[j] = cj * ss + sj * cc;
        q[k] = cj * cs - sj * sc;
        q[3] = cj * cc + sj * ss;
    }
    if (n)
        q[j] = 0.0f - q[j];  // INFERRED: vector negate implemented as zero minus value
    return Unk_Vec4(_mm_loadu_ps(q));
}

// @func 0x00c73ed0
// Quaternion -> Euler angles for `order`: builds the 3x3 matrix (sub_0c73850) and
// extracts the angles (sub_0c735d0).  Result lanes 0..2 = angles; the w lane is
// not defined by the source (the original leaves a copy of y there).
Unk_Vec4 sub_0c73ed0(const Unk_Vec4 &q, uint32_t order)
{
    Unk_Mat33 m;
    sub_0c73850(&m, q);
    Unk_Euler3 e = sub_0c735d0(m, order);
    // UNRESOLVED: w lane content (don't-care in the original).
    __m128 r = _mm_setr_ps(e.x, e.y, e.z, e.y);
    return Unk_Vec4(r);
}
