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

// TU 1488 (tu_1488.cpp, not reconstructed by its owner in a header): 3x4 affine matrix (rotation
// in columns 0-2, translation in column 3) and the 12-byte float vector its functions return in
// xmm0/xmm1.  Same definitions as tu_1488.cpp's file-local ones (that file does not include this
// header); appended by o55-gfeat-1 for gamelib/feature/feature-db.cpp.
struct Unk_Mat34 {
    float m[3][4];
};
struct Unk_Vec3 {
    float x, y, z;
};
Unk_Vec3 sub_0c6f4d0(const Unk_Mat34 &m, const Unk_Vec3 &v);   // rotate v (no translation)
Unk_Vec3 sub_0c6f540(const Unk_Mat34 &m, const Unk_Vec3 &v);   // transform point v
Unk_Vec3 sub_0c6f5c0(const Unk_Mat34 &m, const Unk_Vec3 &v);   // transform point v (second copy)

#endif // UNK_MAT33_H
