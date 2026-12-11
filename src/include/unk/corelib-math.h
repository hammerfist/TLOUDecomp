// unk/corelib-math.h: scalar curve helpers of TU 1486 (src/unsorted/tu_1486.cpp, module label
// corelib/math, no source path).
//
// NOT an original header.  Owner: render-41 (first caller-side declaration).  Only functions
// called from other TUs are declared; the definitions and their evidence are in tu_1486.cpp.
#ifndef UNK_CORELIB_MATH_H
#define UNK_CORELIB_MATH_H

// Cosine ramp: 0 below lo, 1 above hi, else (1 - cos(pi t)) / 2.  [V tu_1486.cpp]
float sub_0c6ee60(float x, float lo, float hi);   // 0xc6ee60

#endif // UNK_CORELIB_MATH_H
