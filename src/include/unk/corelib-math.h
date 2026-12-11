// Shared provisional declarations for the scalar curve helpers of TU 1486 (src/unsorted/tu_1486.cpp,
// module corelib/math, no source path).  NOT an original header.  Owner: o55-ghud-2 (declarations
// only; the definitions belong to the TU 1486 file).  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_CORELIB_MATH_H
#define UNK_CORELIB_MATH_H

// 0xc6ee00: smoothstep, 0 below lo, 1 above hi, else 3t^2 - 2t^3 of the clamped fraction [V].
float sub_0c6ee00(float x, float lo, float hi);

#endif // UNK_CORELIB_MATH_H
