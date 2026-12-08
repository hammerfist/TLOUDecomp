// Reconstruction of TU 1393 (0xbeff50..0xbf0184, 3 functions).
// No source-path string; ndlib/util by neighbour interpolation.
//
// Cubic Hermite polynomial set-up: from (p0, m0, p1, m1) it computes the coefficients
// of a t^3 + b t^2 + c t + d with p(0) = p0, p'(0) = m0, p(1) = p1, p'(1) = m1.
// (Constants 3.0 at 0x118c1c8 and -2.0 at 0x118c1cc.)  No callers.

#include <stdint.h>
#include <stddef.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

// @func 0x00beff50 sym=_ZL11sub_0beff50PcmPKcz

// @func 0x00bf0010 sym=_ZL11sub_0bf0010PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0beff50, sub_0bf0010)

// @func 0x00bf0130
// out = {a, b, c, d}; in = {p0, m0, p1, m1}.  INFERRED: the Hermite reading of the
// four inputs; the arithmetic is exact to the image (operation order kept).
void sub_0bf0130(float *out, const float *in)
{
    float p0 = in[0];
    float m0 = in[1];
    out[3] = p0;
    out[2] = m0;
    float b = (3.0f * in[2] + m0 * -2.0f) - p0 * 3.0f - in[3];
    out[1] = b;
    out[0] = ((in[2] - b) - m0) - p0;
}
