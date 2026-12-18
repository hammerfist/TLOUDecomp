// Reconstruction of TU 1493 (0xc722b0..0xc72c1f, 6 functions).
// No source-path string is attributed to this TU; file name UNRESOLVED.
//
// What it is: two small 2D noise generators.
//
// (A) 0xc722b0 / 0xc72540 / 0xc72650: the widely copied "Perlin noise" of Hugo
//     Elias's tutorial (value noise, not Ken Perlin's gradient noise).
//     library-match on the algorithm: the integer hash
//         n = (n << 13) ^ n;
//         1 - ((n * (n*n*15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824
//     (0x3d73, 0xc0ae5, 0x5208dd0d, 2^-30), lattice index x + y*57, the 1/16, 1/8,
//     1/4 smoothing weights and the octave loop.  Engine changes: lattice
//     coordinates are wrapped by an integer period stored at offset 0 of the
//     object, everything is float, and the vertical interpolation weights are
//     swapped (see sub_0c72540).
//
// (B) 0xc727d0 / 0xc72940 / 0xc72a80: classic 2D gradient noise over a 64-entry
//     permutation table and 64 random unit gradients, cubic fade 3t^2 - 2t^3,
//     plus an fBm octave sum.  $script::perlin-noise (0x822100) calls 0xc72a80.
//
// All names UNRESOLVED; roles INFERRED.

#include <stdint.h>
#include <stdlib.h>
#include "unk/simd-vec.h"

float sub_0c6f700(void);   // TU 1490: global generator, uniform float in [0,1)

// (A) object: only the wrap period at +0 is used here.  INFERRED layout.
struct Unk_ValueNoise2D {
    int32_t period;   // +0x00  lattice coordinates are taken modulo this
};

// (B) object: 0x500 bytes.
struct Unk_GradientNoise2D {
    int32_t perm[64];       // +0x000  permutation of 0..63
    Unk_Vec4 grad[64];      // +0x100  unit gradients (x, y, 0, y) - see sub_0c727d0
};

static inline float IntNoise(uint32_t n)
{
    n = (n << 13) ^ n;
    uint32_t h = (n * (n * n * 15731u + 789221u) + 1376312589u) & 0x7fffffffu;
    return 1.0f - (float)(int32_t)h * (1.0f / 1073741824.0f);
}

// @func 0x00c722b0
// Smoothed lattice noise at (x, y): corners/16 + sides/8 + centre/4 of the hash
// at the 3x3 neighbourhood.  Coordinates are truncated to int and wrapped
// (C '%', so negative values stay negative).
float sub_0c722b0(const Unk_ValueNoise2D *self, float x, float y)
{
    int p = self->period;
    int xm = (int)(x + -1.0f) % p;
    int ym = (int)(y + -1.0f) % p * 57;
    int xp = (int)(x + 1.0f) % p;
    int yp = (int)(y + 1.0f) % p * 57;
    int y0 = (int)y % p * 57;
    int x0 = (int)x % p;

    float corners = IntNoise(xm + ym) + IntNoise(xp + ym) + IntNoise(xm + yp) +
                    IntNoise(xp + yp);
    float sides = IntNoise(xm + y0) + IntNoise(xp + y0) + IntNoise(x0 + ym) +
                  IntNoise(x0 + yp);
    float centre = IntNoise(x0 + y0);
    return corners / 16.0f + sides / 8.0f + centre / 4.0f;
}

// Bilinear interpolation of the smoothed noise as the machine code does it: the
// horizontal pass weights (1-fx, fx), the vertical pass weights (fy, 1-fy), i.e.
// the vertical weights are swapped relative to the tutorial.  Kept as found.
static inline float InterpolatedNoise(const Unk_ValueNoise2D *self, float x, float y)
{
    float ix = (float)(int)x;
    float fx = x - ix;
    float iy = (float)(int)y;
    float fy = y - iy;
    float v1 = sub_0c722b0(self, ix, iy);
    float v2 = sub_0c722b0(self, ix + 1.0f, iy);
    float v3 = sub_0c722b0(self, ix, iy + 1.0f);
    float v4 = sub_0c722b0(self, ix + 1.0f, iy + 1.0f);
    float i1 = (1.0f - fx) * v1 + fx * v2;
    float i2 = (1.0f - fx) * v3 + fx * v4;
    return fy * i1 + (1.0f - fy) * i2;
}

// @func 0x00c72540
// Interpolated value noise at (x, y).  No callers (inlined into sub_0c72650).
float sub_0c72540(const Unk_ValueNoise2D *self, float x, float y)
{
    return InterpolatedNoise(self, x, y);
}

// @func 0x00c72650
// Octave sum: frequency starts at 1 and doubles, amplitude starts at 1 and is
// multiplied by 'persistence' after each octave.  Returns 0 for 0 octaves.
float sub_0c72650(const Unk_ValueNoise2D *self, float x, float y, float persistence,
                  unsigned int octaves)
{
    float total = 0.0f;
    float freq = 1.0f;
    float amp = 1.0f;
    for (; octaves != 0; octaves--) {
        float n = InterpolatedNoise(self, freq * x, freq * y);
        freq = freq + freq;
        total = total + amp * n;
        amp = amp * persistence;
    }
    return total;
}

// @func 0x00c727d0
// Initialises the gradient-noise tables: perm = 0..63 shuffled with rand() & 63
// (swap with a random slot, 64 passes), then 64 gradients built from two uniforms
// mapped to [-1,1) and normalised over xyz (no zero-length guard).  The w lane is
// left equal to y by the machine code (INFERRED: the source left w unspecified,
// e.g. a 3-float constructor); it is reproduced here.  Called once by
// GameInitInternal.
void sub_0c727d0(Unk_GradientNoise2D *self)
{
    for (int i = 0; i < 64; i++)
        self->perm[i] = i;
    for (int i = 0; i < 64; i++) {
        int j = rand() & 63;
        int t = self->perm[i];
        self->perm[i] = self->perm[j];
        self->perm[j] = t;
    }
    for (int i = 0; i < 64; i++) {
        float gx = sub_0c6f700();
        gx = gx + gx + -1.0f;
        float gy = sub_0c6f700();
        gy = gy + gy + -1.0f;
        __m128 g = _mm_setr_ps(gx, gy, 0.0f, gy);
        // Q14: the dot product adds the swapped pair second (vaddps x, t, swapped).
        self->grad[i] = Unk_Vec4(_mm_mul_ps(g, UnkV_RsqrtNR(UnkV_Dot3P(g, g))));
    }
}

static inline float Fade(float t)
{
    return t * (t * 3.0f) + t * (t * (t * -2.0f));
}

static inline float GradientNoise(const Unk_GradientNoise2D *self, float x, float y)
{
    int iy = (int)y;
    int ix = (int)x;
    float fx = x - (float)ix;
    float fy = y - (float)iy;
    int a = self->perm[iy & 63];
    int b = self->perm[(iy + 1) & 63];
    const float *g00 = (const float *)&self->grad[self->perm[(a + ix) & 63]];
    const float *g10 = (const float *)&self->grad[self->perm[(a + ix + 1) & 63]];
    const float *g01 = (const float *)&self->grad[self->perm[(b + ix) & 63]];
    const float *g11 = (const float *)&self->grad[self->perm[(b + ix + 1) & 63]];
    // UNRESOLVED intent: the far-corner offsets are (1 - f), not (f - 1).
    float gx = 1.0f - fx;
    float gy = 1.0f - fy;
    float n00 = fx * g00[0] + fy * g00[1];
    float n10 = gx * g10[0] + fy * g10[1];
    float n01 = fx * g01[0] + gy * g01[1];
    float n11 = gx * g11[0] + gy * g11[1];
    float sx = Fade(fx);
    float a0 = n00 + sx * (n10 - n00);
    float a1 = n01 + sx * (n11 - n01);
    return a0 + Fade(fy) * (a1 - a0);
}

// @func 0x00c72940
// 2D gradient noise at (x, y).  No direct callers (inlined into sub_0c72a80).
float sub_0c72940(const Unk_GradientNoise2D *self, float x, float y)
{
    return GradientNoise(self, x, y);
}

// @func 0x00c72a80
// fBm: sum over 'octaves' of amp * noise(freq*x, freq*y); freq and amp start at 1,
// freq doubles and amp is multiplied by 'persistence' each octave.
float sub_0c72a80(const Unk_GradientNoise2D *self, float x, float y, float persistence,
                  unsigned int octaves)
{
    float total = 0.0f;
    float amp = 1.0f;
    float freq = 1.0f;
    for (; octaves != 0; octaves--) {
        float n = GradientNoise(self, freq * x, freq * y);
        freq = freq + freq;
        total = total + amp * n;
        amp = amp * persistence;
    }
    return total;
}
