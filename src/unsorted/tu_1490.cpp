// Reconstruction of TU 1490 (0xc6f700..0xc6fccd, 16 functions).
// No source-path string is attributed to this TU; file name UNRESOLVED.
//
// What it is: a random-number module built on the "Mother-of-All" multiply-with-
// carry generator (George Marsaglia; the form used here is Agner Fog's
// CRandomMother from the public "randomc" library):
//
//   seeding : s = s * 29943829 - 1, five times          (0x1c8e815 = 29943829)
//   step    : sum = 2111111111*x3 + 1492*x2 + 1776*x1 + 5115*x0 + x4   (64-bit)
//             x3=x2, x2=x1, x1=x0, x4=sum>>32, x0=(uint32)sum
//             (0x7dd4ffc7 = 2111111111, 0x5d4 = 1492, 0x6f0 = 1776, 0x13fb = 5115)
//
// The engine version differs from the library: no 19-step warm-up after seeding,
// a float result in [0,1) instead of double, a polar-method Gaussian pair, and a
// global "observer" hook (g_153d918) called with the seed on every (re)seed and
// with the new value after every step.  The default hook is the empty function
// sub_0c6fc60; SystemInit installs another empty function (sub_00108b0).
//
// There is one global generator (state g_1aa4910) and free functions that take an
// explicit state object; both variants are present for most operations.
//
// Evidence for the algorithm is the set of constants (library-match on the
// algorithm only).  None of the function names are known.

#include "unk/startup.h"
#include <math.h>
#include <x86intrin.h>

// Five-word generator state (20 bytes: copy functions move exactly five dwords).
// INFERRED type; original name UNRESOLVED.
struct Unk_RandomMother {
    uint32_t x[5];
};

// The hook is called with one 32-bit argument (rdi = seed in the seeding functions,
// rdi = the 64-bit sum whose low half is the new x0 after a step, 0 in the
// constant-folded default seeding).  Type Unk_RandomHook is declared in unk/startup.h.
#define RANDOM_HOOK(v) (g_153d918((uint32_t)(v)))

// 0x11982e0 / 0x11982e4 / 0x11982e8: 0x4f800001 = 4294967808.0f, the float just
// above 2^32, so that x / K < 1.0f for every 32-bit x.
static const float kRandomDivisor = 4294967808.0f;

extern __m128 g_1aa4930;  // 16 bytes set to {0,0,0,0} by the static initialiser
extern __m128 g_1aa4940;  // 16 bytes set to {1,1,1,1} by the static initialiser

static inline void RandomSeed(uint32_t *x, uint32_t seed)
{
    RANDOM_HOOK(seed);
    uint32_t s = seed;
    for (int i = 0; i < 5; i++) {
        s = s * 29943829u - 1;
        x[i] = s;
    }
}

static inline uint32_t RandomStep(uint32_t *x)
{
    // Q14: the carry x[4] is written first (the original adds it to the first product).
    uint64_t sum = (uint64_t)x[4] + (uint64_t)2111111111u * x[3] + (uint64_t)1492 * x[2] +
                   (uint64_t)1776 * x[1] + (uint64_t)5115 * x[0];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    x[4] = (uint32_t)(sum >> 32);
    x[0] = (uint32_t)sum;
    RANDOM_HOOK(sum);
    return x[0];
}

// @func 0x00c6f700
// Global generator: one step, returned as a float in [0,1).
float sub_0c6f700(void)
{
    return (float)RandomStep(g_1aa4910) / kRandomDivisor;
}

// @func 0x00c6f780
// Explicit state: one step, returned as a float in [0,1).
float sub_0c6f780(Unk_RandomMother *state)
{
    return (float)RandomStep(state->x) / kRandomDivisor;
}

// @func 0x00c6f800
// Global generator: one step, 32-bit result.
uint32_t sub_0c6f800(void)
{
    return RandomStep(g_1aa4910);
}

// @func 0x00c6f870
// Explicit state: one step, 32-bit result.
uint32_t sub_0c6f870(Unk_RandomMother *state)
{
    return RandomStep(state->x);
}

// @func 0x00c6f8e0
// Seeds the global generator.  SystemInit calls this with 0x22bf865.
// (recon-a's reconstruction; recon-f changed the hook call to pass the seed, which
// the machine code does: rdi still holds the seed at the indirect call.)
void sub_0c6f8e0(uint32_t seed)
{
    RandomSeed(g_1aa4910, seed);
}

// @func 0x00c6f940
// Seeds an explicit state.
void sub_0c6f940(Unk_RandomMother *state, uint32_t seed)
{
    RandomSeed(state->x, seed);
}

// @func 0x00c6f9a0
// Copies the global state out.
void sub_0c6f9a0(Unk_RandomMother *out)
{
    for (int i = 0; i < 5; i++)
        out->x[i] = g_1aa4910[i];
}

// @func 0x00c6f9d0
// Copies 'state' to 'out' (source first).
void sub_0c6f9d0(const Unk_RandomMother *state, Unk_RandomMother *out)
{
    for (int i = 0; i < 5; i++)
        out->x[i] = state->x[i];
}

// @func 0x00c6f9f0
// Replaces the global state.
void sub_0c6f9f0(const Unk_RandomMother *in)
{
    for (int i = 0; i < 5; i++)
        g_1aa4910[i] = in->x[i];
}

// @func 0x00c6fa20
// Copies 'in' to 'state' (destination first).
void sub_0c6fa20(Unk_RandomMother *state, const Unk_RandomMother *in)
{
    for (int i = 0; i < 5; i++)
        state->x[i] = in->x[i];
}

// @func 0x00c6fa40
// Global generator: a pair of standard normal deviates by Marsaglia's polar method.
// Draws two uniforms in [-1,1) until their squared radius s is below 1, then scales
// both by sqrt(-2 ln s / s).  s == 0 is not excluded (would give inf/NaN).
void sub_0c6fa40(float out[2])
{
    float u, v, s;
    do {
        uint32_t a = RandomStep(g_1aa4910);
        uint32_t b = RandomStep(g_1aa4910);
        u = 2.0f * ((float)a / kRandomDivisor) - 1.0f;
        v = 2.0f * ((float)b / kRandomDivisor) - 1.0f;
        s = u * u + v * v;
    } while (s >= 1.0f);
    float f = sqrtf(logf(s) * -2.0f / s);
    out[0] = u * f;
    out[1] = v * f;
}

// @func 0x00c6fbd0
// Explicit state: seeds with 0 (the compiler folded the five seed values into a
// 16-byte constant plus 0x84b3d253).  INFERRED: a default constructor.
void sub_0c6fbd0(Unk_RandomMother *state)
{
    RandomSeed(state->x, 0);
}

// @func 0x00c6fc00
// Byte-identical twin of sub_0c6f940 (seed an explicit state); no callers.
// INFERRED: a constructor taking a seed, next to the Init-style function.
void sub_0c6fc00(Unk_RandomMother *state, uint32_t seed)
{
    RandomSeed(state->x, seed);
}

// @func 0x00c6fc60
// Default value of the hook g_153d918 (static data initialiser).
void sub_0c6fc60(uint32_t)
{
}

// @func 0x00c6fc70
// Stores the hook called by every seed and step.  Original name UNRESOLVED.
void sub_0c6fc70(Unk_RandomHook fn)
{
    g_153d918 = fn;
}

// @func 0x00c6fc80
// Static initialiser of the TU (.ctors slot 0x1555680): seeds the global generator
// with 0 and constructs two 16-byte globals {0,0,0,0} and {1,1,1,1} that other TUs
// read (CastRayInternalEx 0xc86db0, 0xb5ce60, 0x931200...).  INFERRED: they are
// vector constants (zero / one) of the math library; names UNRESOLVED.
void sub_0c6fc80(void)
{
    RandomSeed(g_1aa4910, 0);
    g_1aa4930 = _mm_setzero_ps();
    g_1aa4940 = _mm_set1_ps(1.0f);
}
