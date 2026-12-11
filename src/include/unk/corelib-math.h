// unk/corelib-math.h: scalar curve helpers of TU 1486 (src/unsorted/tu_1486.cpp, module label
// corelib/math, no source path).
//
// NOT an original header.  Created independently by render-41 and o55-ghud-2 (merged).  Only
// functions called from other TUs are declared; the definitions and their evidence are in
// tu_1486.cpp.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_CORELIB_MATH_H
#define UNK_CORELIB_MATH_H

// 0xc6ee00: smoothstep, 0 below lo, 1 above hi, else 3t^2 - 2t^3 of the clamped fraction [V].
float sub_0c6ee00(float x, float lo, float hi);
// Cosine ramp: 0 below lo, 1 above hi, else (1 - cos(pi t)) / 2.  [V tu_1486.cpp]
float sub_0c6ee60(float x, float lo, float hi);   // 0xc6ee60

#endif // UNK_CORELIB_MATH_H
