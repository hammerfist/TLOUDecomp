// shared/src/ndlib/render/particle/particle-eval.cpp (TU 1332, 0xb7af30..0xb7f595, 16 functions).
// Path from the TU's source_path (unique-cpp-path-string in the database).  Reconstruction by render-4.
//
// Particle curve and parameter evaluation.  Only 4 of the 16 functions are here: the helper pair
// and the two three-component wrappers of sub_0b7b4e0.  Not reconstructed:
// 0xb7b110, 0xb7b480, 0xb7b4e0, 0xb7b840, 0xb7ba70 (they read float constants from .rodata
// (0x1180594, 0x1180598, 0x1180610..0x1180630) that the database does not hold), 0xb7bd50 (its
// switch table at 0x1180920 is not decoded), 0xb7be10, 0xb7c580, 0xb7d9b0 RunParticleScript,
// 0xb7e9f0, 0xb7eec0 (large), and the static initialiser 0xb7f580, which stores 2^63 (0x5f000000)
// and 2^64 (0x5f800000) in the curve range limits g_1a75a70 / g_1a75a74 at run time: written as
// plain initialisers those fold to constant data, and the original expression is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/particle-ngen.h"
#include "unk/render.h"

// @func 0x00b7af30 sym=_ZL11sub_0b7af30PcmPKcz
// @func 0x00b7aff0 sym=_ZL11sub_0b7aff0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b7af30, sub_0b7aff0)

// @func 0x00b7b750
// Evaluates x, y and z of v with sub_0b7b4e0; w = 0.
Unk_Vec4 sub_0b7b750(Unk_Vec4 v, Unk_PartEvalCtx* pCtx)
{
    const float x = sub_0b7b4e0(pCtx, _mm_cvtss_f32(v.m));
    const float y = sub_0b7b4e0(pCtx, _mm_cvtss_f32(UnkV_Splat1(v.m)));
    const float z = sub_0b7b4e0(pCtx, _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v.m), 1))));
    return Unk_Vec4(_mm_set_ps(0.0f, z, y, x));
}

// @func 0x00b7b7d0
// Evaluates x, y and z of v and returns the rotation for those Euler angles (order 0).  No
// callers; same argument registers as 0xb7b750.
Unk_Vec4 sub_0b7b7d0(Unk_Vec4 v, Unk_PartEvalCtx* pCtx)
{
    const float x = sub_0b7b4e0(pCtx, _mm_cvtss_f32(v.m));
    const float y = sub_0b7b4e0(pCtx, _mm_cvtss_f32(UnkV_Splat1(v.m)));
    const float z = sub_0b7b4e0(pCtx, _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v.m), 1))));
    return sub_0cd1360(x, y, z, 0);
}
