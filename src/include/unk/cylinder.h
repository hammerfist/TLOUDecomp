// Y-axis-aligned cylinder of corelib math (TU 1487, src/unsorted/tu_1487.cpp, 0xc6efb0..).
// NOT an original header.  Owner: o55-gaico-1 (created for npc-group.cpp, TU 234, which
// returns one by value).  Others may append; do not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
//
// tu_1487.cpp predates this header and keeps a file-local definition of the same struct with
// the same layout (proposal: include this header there and drop the local copy).
#ifndef UNK_CYLINDER_H
#define UNK_CYLINDER_H

#include "unk/simd-vec.h"   // Unk_Vec4

// 0x20 bytes.  Class name UNRESOLVED.
struct Unk_Cylinder
{
    Unk_Vec4 center;       // +0x00 [V 0xc6efe6]
    float    radius;       // +0x10 [V 0xc6efbf] stored as |radius|
    float    halfHeight;   // +0x14 [V 0xc6efc8] stored as |halfHeight|
};

// 0xc6efb0: init from a point; anchor 1: p is the bottom, 2: p is the top, else the centre
// (anchor meanings [I], see tu_1487.cpp).
void sub_0c6efb0(Unk_Cylinder* self, const Unk_Vec4& p, int anchor, float radius, float halfHeight);

#endif // UNK_CYLINDER_H
