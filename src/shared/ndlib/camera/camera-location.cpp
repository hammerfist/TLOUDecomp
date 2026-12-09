// shared/src/ndlib/camera/camera-location.cpp (TU 1154, 0xa25490..0xa26a9a, 24 functions).
// Reconstruction by o55-ndmisc-1.  Path from the assert strings.
//
// Camera locations (Unk_CameraLocation, unk/camera.h): a locator plus an optional look-at
// target, field of view and two per-location values with defaults in g_181a770.  Constructors
// normalise the rotation quaternion; three blends between two locations are used by
// BlendLocation (0x74a8e0): linear position + slerp (CameraLocationBlend), separate
// horizontal / vertical easing (CameraLocationBlendCircular) and a blend about the look-at
// targets (CameraLocationBlendPivot).
//
// Names with image evidence: CameraLocationBlend, CameraLocationBlendCircular,
// CameraLocationBlendPivot (assert function strings); the asserted expressions
// 'IsFinite(locator)' / 'IsFinite(loc)'.  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_Dot4, UnkV_RsqrtNR, sub_0c6e230, sub_0cd19b0
#include "unk/camera.h"     // Unk_CameraLocation, g_1525030
#include "unk/level.h"      // g_181a770

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/camera/camera-location.cpp";

// @func 0x00a25490 sym=_ZL11sub_0a25490PcmPKcz
// @func 0x00a25550 sym=_ZL11sub_0a25550PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a25490, sub_0a25550)

// Defaults of the two optional per-location values (g_181a770 +0x6b4 / +0x6bc).  [V]
static inline float Unk_Default44() { return *(const float*)(g_181a770 + 0x6b4); }
static inline float Unk_Default48() { return *(const float*)(g_181a770 + 0x6bc); }

// q / |q| with one Newton step on rsqrt (four-component dot).  INFERRED helper (inlined).
static inline __m128 Unk_NormalizeQuat(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

static inline __m128 Unk_Lerp(__m128 a, __m128 b, __m128 t)
{
    return _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), t));
}

// Cross product of the xyz parts (yzx shuffles).  INFERRED helper.
static inline __m128 Unk_Cross(__m128 a, __m128 b)
{
    __m128 c = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 0x09)), _mm_mul_ps(b, _mm_permute_ps(a, 0x09)));
    return _mm_permute_ps(c, 0x09);
}

// v rotated by quaternion q: v + 2 (w (q x v) + q x (q x v)).  INFERRED helper.
static inline __m128 Unk_Rotate(__m128 q, __m128 v)
{
    __m128 t = Unk_Cross(q, v);
    __m128 u = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), t), Unk_Cross(q, t));
    return _mm_add_ps(v, _mm_add_ps(u, u));
}

// v rotated by the conjugate of q.  INFERRED helper.
static inline __m128 Unk_Unrotate(__m128 q, __m128 v)
{
    __m128 t = Unk_Cross(v, q);
    __m128 u = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(q, 0xff), t), Unk_Cross(t, q));
    return _mm_add_ps(v, _mm_add_ps(u, u));
}

// No infinite or NaN component in the position (xyz) or the rotation (xyzw).
static inline bool IsFinite(const Locator& loc)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 pos = _mm_permute_ps(loc.m_pos.m, 0xa4);
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(pos, inf), inf)) != 0)
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(loc.m_rot.m, inf), inf)) == 0;
}

// @func 0x00a25670
float sub_0a25670(float v)
{
    float def = Unk_Default44();
    return v < 0.0f ? def : v;
}

// @func 0x00a25690
float sub_0a25690(float v)
{
    float def = Unk_Default48();
    return v < 0.0f ? def : v;
}

// @func 0x00a256b0 sym=_ZN18Unk_CameraLocationC2Ev
// Identity locator at the origin.
Unk_CameraLocation::Unk_CameraLocation()
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    m_loc.m_pos = _mm_setzero_ps();
    m_loc.m_rot = Unk_NormalizeQuat(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00a25710 sym=_ZN18Unk_CameraLocationC2ERK7Locator
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a257a0 sym=_ZN18Unk_CameraLocationC2ERK8Unk_Vec4S2_
// Rotation looking along `dir` with +Y up.
Unk_CameraLocation::Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    Unk_Vec4 rot = sub_0c6e230(dir, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    m_loc.m_pos = pos;
    m_loc.m_rot = Unk_NormalizeQuat(rot.m);
}

// @func 0x00a25870
// Sets the locator only (rotation not normalised); the other fields are kept.
void Unk_CameraLocation::SetLocator(const Unk_Vec4& pos, const Unk_Vec4& dir, const Unk_Vec4& up)
{
    Unk_Vec4 rot = sub_0c6e230(dir, up, true);
    m_loc.m_pos = pos;
    m_loc.m_rot = rot;
}

// @func 0x00a258c0 sym=_ZN18Unk_CameraLocationC2ERK8Unk_Vec4S2_S2_
Unk_CameraLocation::Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, const Unk_Vec4& up)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    Unk_Vec4 rot = sub_0c6e230(dir, up, true);
    m_loc.m_pos = pos;
    m_loc.m_rot = Unk_NormalizeQuat(rot.m);
}

// @func 0x00a25980 sym=_ZN18Unk_CameraLocationC2ERK8Unk_Vec4RK12Unk_CamPoint
// Looks from `pos` at `target` (+Y up) and keeps the target.
Unk_CameraLocation::Unk_CameraLocation(const Unk_Vec4& pos, const Unk_CamPoint& target)
    : m_target(target), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(true), m_has30(false)
{
    Unk_Vec4 rot = sub_0c6e230(Unk_Vec4(_mm_sub_ps(target.m, pos.m)),
                               Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    m_loc.m_pos = pos;
    m_loc.m_rot = Unk_NormalizeQuat(rot.m);
}

// @func 0x00a25a60 sym=_ZN18Unk_CameraLocationC2ERK8Unk_Vec4S2_fff
Unk_CameraLocation::Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, float fov, float f44,
                                       float f48)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(fov), m_44(f44), m_48(f48),
      m_hasTarget(false), m_has30(false)
{
    Unk_Vec4 rot = sub_0c6e230(dir, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    m_loc.m_pos = pos;
    m_loc.m_rot = Unk_NormalizeQuat(rot.m);
}

// @func 0x00a25b20 sym=_ZN18Unk_CameraLocationC2ERK8Unk_Vec4S2_f
Unk_CameraLocation::Unk_CameraLocation(const Unk_Vec4& pos, const Unk_Vec4& dir, float fov)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(fov), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    Unk_Vec4 rot = sub_0c6e230(dir, Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true);
    m_loc.m_pos = pos;
    m_loc.m_rot = Unk_NormalizeQuat(rot.m);
}

// @func 0x00a25be0 sym=_ZN18Unk_CameraLocationC2ERK7Locatorf
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc, float fov)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(fov), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(false), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a25c70 sym=_ZN18Unk_CameraLocationC2ERK7Locatorfff
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc, float fov, float f44, float f48)
    : m_target(_mm_setzero_ps()), m_30(_mm_setzero_ps()), m_fov(fov), m_44(f44), m_48(f48),
      m_hasTarget(false), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a25cf0 sym=_ZN18Unk_CameraLocationC2ERK7LocatorRK8Unk_Vec4fff
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target, float fov, float f44,
                                       float f48)
    : m_target(target), m_30(_mm_setzero_ps()), m_fov(fov), m_44(f44), m_48(f48),
      m_hasTarget(true), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a25d80 sym=_ZN18Unk_CameraLocationC2ERK7LocatorRK8Unk_Vec4f
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target, float fov)
    : m_target(target), m_30(_mm_setzero_ps()), m_fov(fov), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(true), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a25e10 sym=_ZN18Unk_CameraLocationC2ERK7LocatorRK8Unk_Vec4
Unk_CameraLocation::Unk_CameraLocation(const Locator& loc, const Unk_Vec4& target)
    : m_target(target), m_30(_mm_setzero_ps()), m_fov(75.0f), m_44(-1.0f), m_48(-1.0f),
      m_hasTarget(true), m_has30(false)
{
    m_loc.m_pos = loc.m_pos;
    m_loc.m_rot = Unk_NormalizeQuat(loc.m_rot.m);
}

// @func 0x00a25ea0
// The location's field of view mixed with g_1525030.field_10 by weight g_1525030.field_38.
float Unk_CameraLocation::GetFov() const
{
    float w = g_1525030.field_38;
    return w * g_1525030.field_10 + (1.0f - w) * m_fov;
}

// @func 0x00a25ed0
float Unk_CameraLocation::Get44() const
{
    float def = Unk_Default44();
    return m_44 < 0.0f ? def : m_44;
}

// @func 0x00a25f00
float Unk_CameraLocation::Get48() const
{
    float def = Unk_Default48();
    return m_48 < 0.0f ? def : m_48;
}

// @func 0x00a25f30
// A vector whose x, y and z are all FLT_MAX clears the value.
void Unk_CameraLocation::Set30(const Unk_Vec4& v)
{
    __m128 x = v.m;
    if ((_mm_movemask_ps(_mm_cmpeq_ps(x, _mm_set1_ps(3.40282347e+38f))) & 7) == 7)
    {
        m_30 = _mm_setzero_ps();
        m_has30 = false;
    }
    else
    {
        m_30 = x;
        m_has30 = true;
    }
}

// @func 0x00a25f70
// Linear position, slerped rotation, linear fov and values; the target is kept when both
// locations have one (only the nearer location's flag counts below t 0.001 / above t 0.999).
Unk_CameraLocation CameraLocationBlend(const Unk_CameraLocation& a, const Unk_CameraLocation& b, float t)
{
    Unk_Vec4 tt(_mm_set1_ps(t));
    Unk_Vec4 rotA = a.m_loc.m_rot;
    Unk_Vec4 rotB = b.m_loc.m_rot;
    Unk_Vec4 rot = sub_0cd19b0(rotA, rotB, tt);
    __m128 pos = Unk_Lerp(a.m_loc.m_pos.m, b.m_loc.m_pos.m, tt.m);

    bool hasTarget = a.m_hasTarget && b.m_hasTarget;
    if (t < 0.001f)
        hasTarget = a.m_hasTarget;
    if (t > 0.999f)
        hasTarget = b.m_hasTarget;

    float fov = b.GetFov() * t + (1.0f - t) * a.GetFov();
    float f44 = (1.0f - t) * a.Get44() + b.Get44() * t;
    float f48 = (1.0f - t) * a.Get48() + b.Get48() * t;

    Locator locator(pos, rot.m);
    RECON_ASSERT(IsFinite(locator), "IsFinite(locator)", s_file, "CameraLocationBlend", 0xfc);

    if (hasTarget)
        return Unk_CameraLocation(locator, Unk_Vec4(Unk_Lerp(a.m_target.m, b.m_target.m, tt.m)), fov, f44,
                                  f48);
    return Unk_CameraLocation(locator, fov, f44, f48);
}

// x and z (and w) blended with factor txz, y with factor ty.  INFERRED helper (inlined twice).
static inline __m128 Unk_BlendCircular(__m128 a, __m128 b, __m128 txz, float ty)
{
    __m128 r = Unk_Lerp(a, b, txz);
    float y = (1.0f - ty) * a[1] + ty * b[1];
    return _mm_blend_ps(r, _mm_set1_ps(y), 2);
}

// @func 0x00a26320
// Eased blend: horizontally with 1-(1-t)^2 and vertically with t^2, or the other way round
// when `flag` is false; the rotation is lerped (normalised by the constructor).
Unk_CameraLocation CameraLocationBlendCircular(const Unk_CameraLocation& a, const Unk_CameraLocation& b,
                                               float t, bool flag)
{
    float easeIn = t * t;
    float omt = 1.0f - t;
    float easeOut = 1.0f - omt * omt;
    float ty, txz;
    if (flag)
    {
        ty = easeIn;
        txz = easeOut;
    }
    else
    {
        ty = easeOut;
        txz = easeIn;
    }
    __m128 txzv = _mm_set1_ps(txz);
    __m128 pos = Unk_BlendCircular(a.m_loc.m_pos.m, b.m_loc.m_pos.m, txzv, ty);
    __m128 rot = Unk_Lerp(a.m_loc.m_rot.m, b.m_loc.m_rot.m, _mm_set1_ps(t));

    bool hasTarget = a.m_hasTarget && b.m_hasTarget;
    if (t < 0.001f)
        hasTarget = a.m_hasTarget;
    if (t > 0.999f)
        hasTarget = b.m_hasTarget;

    float fov = b.GetFov() * t + omt * a.GetFov();
    float f44 = omt * a.Get44() + b.Get44() * t;
    float f48 = omt * a.Get48() + b.Get48() * t;

    Locator locator(pos, rot);
    RECON_ASSERT(IsFinite(locator), "IsFinite(locator)", s_file, "CameraLocationBlendCircular", 0x129);

    if (hasTarget)
        return Unk_CameraLocation(locator, Unk_Vec4(Unk_BlendCircular(a.m_target.m, b.m_target.m, txzv, ty)),
                                  fov, f44, f48);
    return Unk_CameraLocation(locator, fov, f44, f48);
}

// @func 0x00a266f0
// Blends the targets linearly and the rotations by slerp, and keeps the camera at the
// blended target-relative offset (offsets taken in each location's own rotation space).
// UNRESOLVED: the first float argument (xmm0, a constant at the only call 0x74b071) is not read.
Unk_CameraLocation CameraLocationBlendPivot(const Unk_CameraLocation& a, const Unk_CameraLocation& b,
                                            float unused, float t)
{
    Unk_Vec4 rotA = a.m_loc.m_rot;
    Unk_Vec4 rotB = b.m_loc.m_rot;
    __m128 offA = Unk_Unrotate(rotA.m, _mm_sub_ps(a.m_target.m, a.m_loc.m_pos.m));
    __m128 offB = Unk_Unrotate(rotB.m, _mm_sub_ps(b.m_target.m, b.m_loc.m_pos.m));
    Unk_Vec4 tt(_mm_set1_ps(t));
    __m128 off = Unk_Lerp(offA, offB, tt.m);
    __m128 target = Unk_Lerp(a.m_target.m, b.m_target.m, tt.m);
    Unk_Vec4 rot = sub_0cd19b0(rotA, rotB, tt);
    __m128 pos = _mm_add_ps(Unk_Rotate(rot.m, _mm_sub_ps(_mm_setzero_ps(), off)), target);

    float fov = b.GetFov() * t + (1.0f - t) * a.GetFov();
    float f44 = (1.0f - t) * a.Get44() + b.Get44() * t;
    float f48 = (1.0f - t) * a.Get48() + b.Get48() * t;

    Locator loc(pos, rot.m);
    RECON_ASSERT(IsFinite(loc), "IsFinite(loc)", s_file, "CameraLocationBlendPivot", 0x154);

    return Unk_CameraLocation(loc, Unk_Vec4(target), fov, f44, f48);
}
