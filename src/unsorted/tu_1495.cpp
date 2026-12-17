// TU 1495 (0xc73470..0xc73921, 4 functions): 3x3 matrix helpers and Euler-angle
// extraction.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): a 36-byte 3x3 float matrix (nine floats, row
// major, rows at +0x00/+0x0c/+0x18) with identity, inverse and from-quaternion,
// plus Ken Shoemake's "Euler Angle Conversion" (Graphics Gems IV, 1994)
// Eul_FromHMatrix adapted to this matrix.  The order code is Shoemake's packed
// form: bit 0 frame (rotating), bit 1 repetition, bit 2 parity, bits 3-4 inner
// axis; EulSafe/EulNext are computed as "% 3" (the 0xaaaaaaab reciprocal
// multiplies).  The matrix indices are transposed relative to Shoemake's code
// (row-vector convention): every M[a][b] of the original algorithm appears as
// m[b][a] here.  TU 1497 holds the matching Euler-to-quaternion function.
//
// Class and function names are UNRESOLVED; all names are placeholders.
//
// ABI evidence: sub_0c735d0 returns its three angles in xmm0 (x, y) and xmm1 (z),
// i.e. a trivially copyable 12-byte struct returned in SSE registers (confirms the
// SysV small-struct rule noted as unverified in docs/toolchain.md section 5).

#include <stdint.h>
#include <math.h>

#include "unk/mat33.h"   // Unk_Mat33, Unk_Euler3 (shared with TU 1497)

// @func 0x00c73470
// Sets the matrix to identity (32-byte zero store, then the three diagonal ones).
void sub_0c73470(Unk_Mat33 *self)
{
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            self->m[r][c] = 0.0f;
    // Q14: Set the diagonal from the last row back to the first.
    self->m[2][2] = 1.0f;
    self->m[1][1] = 1.0f;
    self->m[0][0] = 1.0f;
}

// @func 0x00c73490
// Inverse by cofactors divided by the determinant.  There is no singularity test:
// a zero determinant yields inf/NaN.  The determinant is formed as
// m6*c2 + (m0*c0 - m3*(m1*m8 - m7*m2)), with the second cofactor recomputed
// (negated) rather than reused, exactly as in the machine code.
Unk_Mat33 sub_0c73490(const Unk_Mat33 &a)
{
    const float m0 = a.m[0][0], m1 = a.m[0][1], m2 = a.m[0][2];
    const float m3 = a.m[1][0], m4 = a.m[1][1], m5 = a.m[1][2];
    const float m6 = a.m[2][0], m7 = a.m[2][1], m8 = a.m[2][2];

    const float c0 = m8 * m4 - m5 * m7;
    const float c1 = m7 * m2 - m1 * m8;
    const float c2 = m5 * m1 - m2 * m4;
    const float c3 = m6 * m5 - m3 * m8;
    const float c4 = m8 * m0 - m6 * m2;
    const float c5 = m3 * m2 - m5 * m0;
    const float c6 = m7 * m3 - m6 * m4;
    const float c7 = m6 * m1 - m7 * m0;
    const float c8 = m4 * m0 - m3 * m1;

    const float det = m6 * c2 + (c0 * m0 - m3 * (m1 * m8 - m7 * m2));

    Unk_Mat33 r;
    r.m[0][0] = c0 / det;
    r.m[0][1] = c1 / det;
    r.m[0][2] = c2 / det;
    r.m[1][0] = c3 / det;
    r.m[1][1] = c4 / det;
    r.m[1][2] = c5 / det;
    r.m[2][0] = c6 / det;
    r.m[2][1] = c7 / det;
    r.m[2][2] = c8 / det;
    return r;
}

// @func 0x00c735d0
// Shoemake Eul_FromHMatrix on the (transposed) 3x3 matrix.  Differences from the
// published code: float arithmetic, sqrt in single precision, and the gimbal
// threshold is the double constant 1.6e-5 (0x1198be0) compared after promoting
// the float to double (published: 16*FLT_EPSILON).  The order code is not stored.
Unk_Euler3 sub_0c735d0(const Unk_Mat33 &m, uint32_t order)
{
    const uint32_t f = order & 1;
    const uint32_t s = (order >> 1) & 1;
    const uint32_t n = (order >> 2) & 1;
    const uint32_t i = ((order >> 3) & 3) % 3;  // EulSafe[]
    const uint32_t j = (i + n + 1) % 3;         // EulNext[i + n]
    const uint32_t k = (i + 2 - n) % 3;         // EulNext[i + 1 - n]

    float ex, ey, ez;
    if (s) {
        const float sy = sqrtf(m.m[j][i] * m.m[j][i] + m.m[k][i] * m.m[k][i]);
        if ((double)sy > 1.6e-5) {
            ex = atan2f(m.m[j][i], m.m[k][i]);
            ey = atan2f(sy, m.m[i][i]);
            ez = atan2f(m.m[i][j], -m.m[i][k]);
        } else {
            ex = atan2f(-m.m[k][j], m.m[j][j]);
            ey = atan2f(sy, m.m[i][i]);
            ez = 0.0f;
        }
    } else {
        const float cy = sqrtf(m.m[i][i] * m.m[i][i] + m.m[i][j] * m.m[i][j]);
        if ((double)cy > 1.6e-5) {
            ex = atan2f(m.m[j][k], m.m[k][k]);
            ey = atan2f(-m.m[i][k], cy);
            ez = atan2f(m.m[i][j], m.m[i][i]);
        } else {
            ex = atan2f(-m.m[k][j], m.m[j][j]);
            ey = atan2f(-m.m[i][k], cy);
            ez = 0.0f;
        }
    }
    if (n) {
        ex = -ex;
        ey = -ey;
        ez = -ez;
    }
    if (f) {
        const float t = ex;
        ex = ez;
        ez = t;
    }
    Unk_Euler3 r = { ex, ey, ez };
    return r;
}

// @func 0x00c73850
// Rotation matrix from a unit quaternion (x, y, z, w) in lanes 0..3, row-vector
// convention.  No normalisation.  Diagonal terms are 1 - 2*(a^2 + b^2); the
// machine code forms the first as (y^2 + z^2) * -2 + 1, which is bit-identical.
void sub_0c73850(Unk_Mat33 *out, const Unk_Vec4 &q)
{
    float v[4];
    _mm_storeu_ps(v, q.m);
    const float x = v[0], y = v[1], z = v[2], w = v[3];
    const float xx = x * x, yy = y * y, zz = z * z;
    const float xy = x * y, xz = x * z, yz = y * z;
    const float wx = w * x, wy = w * y, wz = w * z;

    out->m[0][0] = (yy + zz) * -2.0f + 1.0f;
    out->m[0][1] = (xy + wz) + (xy + wz);
    out->m[0][2] = (xz - wy) + (xz - wy);
    out->m[1][0] = (xy - wz) + (xy - wz);
    out->m[1][1] = 1.0f - ((xx + zz) + (xx + zz));
    out->m[1][2] = (yz + wx) + (yz + wx);
    out->m[2][0] = (xz + wy) + (xz + wy);
    out->m[2][1] = (yz - wx) + (yz - wx);
    out->m[2][2] = 1.0f - ((xx + yy) + (xx + yy));
}
