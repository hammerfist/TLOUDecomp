// TU 1500 (0xc754c0..0xc758cb, 6 functions): yaw/pitch angle pairs <-> directions.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): a two-float angle pair (yaw, pitch) in
// degrees, with conversion to a unit direction (yaw about +y measured from +z, the
// x component negated), back from a direction, and the angle between two such
// directions.  Constants: 57.29578 (180/pi), 0.017453292 (pi/180).  Type and
// function names are UNRESOLVED.
//
// FLOAT CAVEAT: sub_0c754e0, sub_0c756c0 and sub_0c756a0 use vrsqrtps / vrcpps
// (see unk/simd-vec.h); sin/cos are libc _FSin calls, atan2f/asinf libc imports.

#include <math.h>

#include "unk/simd-vec.h"

// Two floats returned by value in the low half of xmm0.
struct Unk_Vec2 {
    float x, y;
};

// @func 0x00c754c0
// Builds the pair {a, b}.
Unk_Vec2 sub_0c754c0(float a, float b)
{
    Unk_Vec2 r = { a, b };
    return r;
}

// @func 0x00c754d0
// Builds {a, b} converted from radians to degrees (x 57.29578, 0x1198f00).
Unk_Vec2 sub_0c754d0(float a, float b)
{
    Unk_Vec2 r = { a * 57.2957802f, b * 57.2957802f };
    return r;
}

// @func 0x00c754e0
// Direction -> {yaw, pitch} in degrees: yaw = -deg(atan2(x, z)),
// pitch = deg(asin(clamp(y / |xyz|, -1, 1))).  |xyz| is the rsqrt-refined length
// (0 when the squared length is below FLT_MIN) and 1/|xyz| one rcp Newton step, so
// a zero vector gives y * inf.  A NaN quotient clamps to +1.
Unk_Vec2 sub_0c754e0(const Unk_Vec4 &dir)
{
    const __m128 v = dir.m;
    const float yaw = atan2f(_mm_cvtss_f32(v), _mm_cvtss_f32(_mm_movehl_ps(v, v)));

    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(v, v));
    const float inv = _mm_cvtss_f32(UnkV_RecipNR(len));
    float s = _mm_cvtss_f32(UnkV_Splat1(v)) * inv;
    s = (s <= 1.0f) ? (s > -1.0f ? s : -1.0f) : 1.0f;
    const float pitch = asinf(s);

    Unk_Vec2 r = { yaw * -57.2957802f, pitch * 57.2957802f };
    return r;
}

// Unit direction for yaw/pitch in radians, as inlined in this TU.  The five libc
// calls happen in this order: sin(yaw), cos(pitch), sin(pitch), cos(yaw),
// cos(pitch) (cos(pitch) is evaluated twice).  w is left to the caller.
static inline void DirFromRadians(float yaw, float pitch, float out[3])
{
    const float sy = sinf(yaw);
    const float cp0 = cosf(pitch);
    out[0] = -(cp0 * sy);
    out[1] = sinf(pitch);
    const float cy = cosf(yaw);
    const float cp1 = cosf(pitch);
    out[2] = cp1 * cy;
}

// @func 0x00c755d0
// {yaw, pitch} in degrees -> unit direction (x, y, z).  The w lane is not set by the
// source; the original stores a copy of y there, reproduced here.
Unk_Vec4 sub_0c755d0(const Unk_Vec2 &angles)
{
    float d[3];
    DirFromRadians(0.0174532924f * angles.x, 0.0174532924f * angles.y, d);
    return Unk_Vec4(_mm_setr_ps(d[0], d[1], d[2], d[1]));
}

// @func 0x00c756c0
// Angle (radians) between the directions of two {yaw, pitch} pairs in degrees:
// both directions are built with w = 0, the shortest-arc quaternion between them is
// taken (sub_0cd1ad0), and the result is 2 * atan2(|q.xyz|, q.w).
float sub_0c756c0(const Unk_Vec2 &a, const Unk_Vec2 &b)
{
    float da[3], db[3];
    DirFromRadians(0.0174532924f * a.x, 0.0174532924f * a.y, da);
    const Unk_Vec4 va(_mm_setr_ps(da[0], da[1], da[2], 0.0f));
    DirFromRadians(0.0174532924f * b.x, 0.0174532924f * b.y, db);
    const Unk_Vec4 vb(_mm_setr_ps(db[0], db[1], db[2], 0.0f));

    const Unk_Vec4 q = sub_0cd1ad0(va, vb);
    const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(q.m, q.m)));
    const float angle = atan2f(len, _mm_cvtss_f32(UnkV_Splat3(q.m)));
    return angle + angle;
}

// @func 0x00c756a0
// Same as sub_0c756c0, converted to degrees.
float sub_0c756a0(const Unk_Vec2 &a, const Unk_Vec2 &b)
{
    return sub_0c756c0(a, b) * 57.2957802f;
}
