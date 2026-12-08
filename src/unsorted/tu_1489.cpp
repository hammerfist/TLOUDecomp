// TU 1489 (0xc6f650..0xc6f6f1, 1 function): position + rotation pair from a matrix.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred): initialises a 32-byte {position, quaternion} object (the
// layout read by 0xc6f390 in TU 1488) from a 4x4 matrix.
// Probably a constructor: rdi is written but rax is not returned.
// Names UNRESOLVED.  Constants 0x11982a0..0x11982d0.
//
// FLOAT CAVEAT: vrsqrtps is vendor-specific (see unk/simd-vec.h).

#include "unk/simd-vec.h"

struct Unk_PosRot {
    Unk_Vec4 pos; // +0x00
    Unk_Vec4 rot; // +0x10  quaternion (x, y, z, w)
};

// @func 0x00c6f650
// rot = normalize4(quaternion of m's rotation part) with fallback identity (0,0,0,1)
// when the squared length is <= 1e-30; pos = m.row[3].  rot is stored first.
void sub_0c6f650(Unk_PosRot *self, const Unk_Mat44 &m)
{
    Unk_Vec4 q;
    sub_0cd1060(&q, m);
    __m128 v = q.m;
    self->rot.m = UnkV_NormalizeOr(v, UnkV_Dot4(v, v), _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
    self->pos = m.row[3];
}
