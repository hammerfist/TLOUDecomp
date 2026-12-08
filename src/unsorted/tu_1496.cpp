// TU 1496 (0xc73930..0xc73aaf, 2 functions): next representable float up / down.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): two mutually recursive functions that step a
// float by one unit in the last place by decomposing it into exponent and
// mantissa.  Denormals are skipped (0 steps to +/-FLT_MIN, and the smallest normal
// steps to 0); the sign is handled by recursion on the negated value.  Original
// names UNRESOLVED.
//
// The compiler inlined each function once into the other; the inlined copy keeps
// a dead recursive branch (x < 0 after negation), which is why each function still
// calls sub_0c73930.

#include <stdint.h>
#include <string.h>

static inline uint32_t FloatBits(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

static inline float BitsFloat(uint32_t u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}

float sub_0c73a30(float x);

// @func 0x00c73930
// Next float towards +infinity.  For x == 0 returns FLT_MIN (0x00800000), not the
// smallest denormal.  At the largest finite magnitude the exponent is not
// incremented, so the mantissa wraps to 0 (INFERRED to be an overflow guard).
// NaN inputs take the bit-manipulation path.
float sub_0c73930(float x)
{
    if (x < 0.0f)
        return -sub_0c73a30(-x);
    if (x == 0.0f)
        return BitsFloat(0x00800000u);

    const uint32_t bits = FloatBits(x);
    int32_t exp = (int32_t)((bits >> 23) & 0xff) - 127;
    const uint32_t mant = bits & 0x7fffff;
    if (mant == 0x7fffff && exp < 127)
        ++exp;
    return BitsFloat((((uint32_t)(exp + 127)) << 23 & 0x7f800000u) | ((mant + 1) & 0x7fffff));
}

// @func 0x00c73a30
// Next float towards -infinity.  For x == 0 returns -FLT_MIN (0x80800000).  The
// smallest normal (mantissa 0, exponent -126) steps to +0.
float sub_0c73a30(float x)
{
    if (x < 0.0f)
        return -sub_0c73930(-x);
    if (x == 0.0f)
        return BitsFloat(0x80800000u);

    const uint32_t bits = FloatBits(x);
    int32_t exp = (int32_t)((bits >> 23) & 0xff) - 127;
    uint32_t mant = bits & 0x7fffff;
    if (mant == 0) {
        mant = (exp == -126) ? 0 : 0x7fffff;
        --exp;
    } else {
        --mant;
    }
    return BitsFloat((((uint32_t)(exp + 127)) << 23 & 0x7f800000u) | (mant & 0x7fffff));
}
