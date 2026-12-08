// Provisional 3x3 matrix / Euler-angle declarations shared by TUs 1495 and 1497.
// NOT an original header: class and function names are UNRESOLVED.  Owner: recon-f.
#ifndef UNK_MAT33_H
#define UNK_MAT33_H

#include <stdint.h>

#include "unk/simd-vec.h"

// 36-byte 3x3 float matrix, row major (rows at +0x00/+0x0c/+0x18).  INFERRED layout.
struct Unk_Mat33 {
    float m[3][3];
};

// Three Euler angles, returned by value in xmm0 (x, y) and xmm1 (z).
struct Unk_Euler3 {
    float x, y, z;
};

// TU 1495
void       sub_0c73470(Unk_Mat33 *self);                          // set identity
Unk_Mat33  sub_0c73490(const Unk_Mat33 &a);                       // inverse
Unk_Euler3 sub_0c735d0(const Unk_Mat33 &m, uint32_t order);       // Shoemake Eul_FromHMatrix
void       sub_0c73850(Unk_Mat33 *out, const Unk_Vec4 &q);        // matrix from quaternion

#endif // UNK_MAT33_H
