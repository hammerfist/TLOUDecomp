// t1ps4/src/game/vehicle/vehicle-spline-tracker.cpp (TU 646, 0x665980..0x666a71, 29 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/
// vehicle-spline-tracker.cpp' (VehicleSplineTracker, SetSpline, SetCurrentVirtualDistance_m).
// Reconstruction by o55-gspl-3.
//
// What it is: VehicleSplineTracker (unk/game-vehicle.h), two spline trackers of
// spline-tracker.cpp (TU 806, Unk_SplineTracker in unk/spline.h) kept a wheelbase apart on one
// spline.  The vehicle point m_pos lies m_wheelOffsetRear_m ahead of the rear tracker's point
// along the rear -> front direction m_dir, moved back by field_32c and sideways by field_328.
// "mode" arguments select the front tracker (0), the rear tracker (1) or the vehicle point (2).
//
// sub_0665c20 (update of m_pos / m_dir) and sub_0666400 (distance of a mode) are inlined by the
// original compiler into the constructor, SetSpline, SetCurrentVirtualDistance_m and sub_06668e0.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/spline.h"
#include "unk/game-vehicle.h"

#define VEHICLE_SPLINE_TRACKER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/vehicle-spline-tracker.cpp"

// @func 0x00665980 sym=_ZN20VehicleSplineTrackerC2Ev
VehicleSplineTracker::VehicleSplineTracker()
{
    m_pos = _mm_setzero_ps();
    m_dir = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m_wheelOffsetFront_m = 0.0f;
    m_wheelOffsetRear_m = 0.0f;
    field_328 = 0.0f;
    field_32c = 0.0f;
}

// @func 0x006659d0 sym=_ZN20VehicleSplineTrackerC2EPK14Unk_CatmullRomff
// Name: __FUNCTION__ 'VehicleSplineTracker' [string-evidence].  Both trackers start at distance 0.
VehicleSplineTracker::VehicleSplineTracker(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                                           float wheelOffsetRear_m)
    : m_front(pSpline, 0.0f), m_rear(pSpline, 0.0f)
{
    m_wheelOffsetFront_m = wheelOffsetFront_m;
    m_wheelOffsetRear_m = wheelOffsetRear_m;
    field_328 = 0.0f;
    field_32c = 0.0f;
    RECON_ASSERT(m_wheelOffsetFront_m >= 0.0f && m_wheelOffsetRear_m >= 0.0f,
                 "m_wheelOffsetFront_m >= 0.0f && m_wheelOffsetRear_m >= 0.0f", VEHICLE_SPLINE_TRACKER_FILE,
                 "VehicleSplineTracker", 0x35);
    sub_0665c20();
}

// @func 0x00665c20
// Vehicle direction from the rear point to the front point (the front tracker's tangent when
// they are closer than 1e-3 m), and the vehicle point from the rear point.
void VehicleSplineTracker::sub_0665c20()
{
    if (m_front.sub_07c6560()) {
        const __m128 front = m_front.GetCurrentPoint().m;
        const __m128 rear = m_rear.GetCurrentPoint().m;
        const __m128 d = _mm_sub_ps(front, rear);
        // Q14: Dot3P reproduces the original's add operand order.
        const __m128 n = UnkV_Dot3P(d, d);
        __m128 dir;
        if (_mm_movemask_ps(_mm_add_ps(n, _mm_set1_ps(-1e-6f))) != 0)   // n < 1e-6
            dir = m_front.GetCurrentTangent().m;
        else
            dir = _mm_mul_ps(d, UnkV_RsqrtNR(n));
        m_dir = dir;
        const __m128 base = _mm_sub_ps(_mm_add_ps(rear, _mm_mul_ps(dir, _mm_set1_ps(m_wheelOffsetRear_m))),
                                       _mm_mul_ps(dir, _mm_set1_ps(field_32c)));
        // cross((0,1,0,0), dir), normalised (zero when shorter than 1e-15).
        const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        __m128 side = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(dir, 9), up), _mm_mul_ps(dir, _mm_permute_ps(up, 9)));
        side = _mm_permute_ps(side, 9);
        // Q14: Dot3P reproduces the original's add operand order.
        side = UnkV_NormalizeOr(side, UnkV_Dot3P(side, side), _mm_setzero_ps());
        m_pos = _mm_add_ps(base, _mm_mul_ps(side, _mm_set1_ps(field_328)));
    }
}

// @func 0x00665dc0
void VehicleSplineTracker::sub_0665dc0(I64 delta, uintptr_t lo, uintptr_t hi)
{
    m_front.sub_07c4dd0(delta, lo, hi);
    m_rear.sub_07c4dd0(delta, lo, hi);
}

// @func 0x00665e00 sym=_ZN20VehicleSplineTracker11sub_0665e00Ei
// INFERRED: of the two identical accessors 0x665e00 / 0x665e10, which one is the const overload
// is UNRESOLVED.
Unk_SplineTracker* VehicleSplineTracker::sub_0665e00(I32 which)
{
    return which == 1 ? &m_rear : &m_front;
}

// @func 0x00665e10 sym=_ZNK20VehicleSplineTracker11sub_0665e10Ei
const Unk_SplineTracker* VehicleSplineTracker::sub_0665e10(I32 which) const
{
    return which == 1 ? &m_rear : &m_front;
}

// @func 0x00665e20
// Name: __FUNCTION__ 'SetSpline' [string-evidence].
void VehicleSplineTracker::SetSpline(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                                     float wheelOffsetRear_m)
{
    RECON_ASSERT(wheelOffsetFront_m >= 0.0f && wheelOffsetRear_m >= 0.0f,
                 "wheelOffsetFront_m >= 0.0f && wheelOffsetRear_m >= 0.0f", VEHICLE_SPLINE_TRACKER_FILE,
                 "SetSpline", 0x5c);
    m_front.vf_08(pSpline, false);
    m_rear.vf_08(pSpline, false);
    m_wheelOffsetFront_m = wheelOffsetFront_m;
    m_wheelOffsetRear_m = wheelOffsetRear_m;
    field_328 = 0.0f;
    field_32c = 0.0f;
    SetCurrentVirtualDistance_m(0.0f, 2);
    sub_0665c20();
}

// @func 0x00666080
// Name: __FUNCTION__ 'SetCurrentVirtualDistance_m' [string-evidence].  Places the tracker of
// `mode` at `distance` and the other one a wheelbase away; mode 2 places the vehicle point
// (m_wheelOffsetFront_m behind the front tracker).
void VehicleSplineTracker::SetCurrentVirtualDistance_m(float distance, I32 mode)
{
    RECON_ASSERT(m_wheelOffsetFront_m >= 0.0f && m_wheelOffsetRear_m >= 0.0f,
                 "m_wheelOffsetFront_m >= 0.0f && m_wheelOffsetRear_m >= 0.0f", VEHICLE_SPLINE_TRACKER_FILE,
                 "SetCurrentVirtualDistance_m", 0xda);
    const float wheelbase = m_wheelOffsetFront_m + m_wheelOffsetRear_m;
    switch (mode) {
    case 0:
        m_front.sub_07c4da0(distance);
        m_rear.sub_07c4da0(distance - wheelbase);
        break;
    case 1:
        m_rear.sub_07c4da0(distance);
        m_front.sub_07c4da0(distance + wheelbase);
        break;
    case 2: {
        float t, s;
        if (wheelbase > 0.0f) {
            t = m_wheelOffsetRear_m / wheelbase;
            s = 1.0f - t;
        } else {
            s = 1.0f;
            t = 0.0f;
        }
        m_front.sub_07c4da0(wheelbase * s + distance);
        m_rear.sub_07c4da0(distance - wheelbase * t);
        break;
    }
    }
    sub_0665c20();
}

// @func 0x00666360
Unk_CatmullRom* VehicleSplineTracker::sub_0666360()
{
    return m_front.sub_07c6500();
}

// @func 0x00666370
const Unk_CatmullRom* VehicleSplineTracker::sub_0666370() const
{
    return m_front.sub_07c6560();
}

// @func 0x00666380
StringId32 VehicleSplineTracker::sub_0666380() const
{
    return m_front.sub_07c65c0();
}

// @func 0x00666390
float VehicleSplineTracker::sub_0666390() const
{
    return m_wheelOffsetFront_m + m_wheelOffsetRear_m;
}

// @func 0x006663b0
float VehicleSplineTracker::sub_06663b0() const
{
    return m_front.sub_07c4e30();
}

// @func 0x006663c0
// Spline length less 0.51 wheelbases.
float VehicleSplineTracker::sub_06663c0() const
{
    return m_front.sub_07c4e30() + (m_wheelOffsetFront_m + m_wheelOffsetRear_m) * -0.51f;
}

// @func 0x00666400
// Distance of a mode; mode 2 interpolates the two trackers' distances (0 for other modes).
float VehicleSplineTracker::sub_0666400(I32 mode) const
{
    // Q14: the tracker is chosen first and called once; the image tests 0, 2, then 1 and shares
    // the call for modes 0 and 1.
    const Unk_SplineTracker* p = &m_front;
    switch (mode) {
    case 0:
        break;
    case 1:
        p = &m_rear;
        break;
    case 2: {
        const float wheelbase = m_wheelOffsetRear_m + m_wheelOffsetFront_m;
        float t, s;
        if (wheelbase > 0.0f) {
            t = m_wheelOffsetRear_m / wheelbase;
            s = 1.0f - t;
        } else {
            s = 1.0f;
            t = 0.0f;
        }
        return m_front.sub_07c61c0() * t + m_rear.sub_07c61c0() * s;
    }
    default:
        return 0.0f;
    }
    return p->sub_07c61c0();
}

// @func 0x006664b0
// As sub_0666400 through Unk_SplineTracker::sub_07c6370(b).
float VehicleSplineTracker::sub_06664b0(I32 mode, bool b)
{
    // Q14: the tracker is chosen first and called once; the image tests 0, 2, then 1 and shares
    // the call for modes 0 and 1.
    Unk_SplineTracker* p = &m_front;
    switch (mode) {
    case 0:
        break;
    case 1:
        p = &m_rear;
        break;
    case 2: {
        const float wheelbase = m_wheelOffsetRear_m + m_wheelOffsetFront_m;
        float t, s;
        if (wheelbase > 0.0f) {
            t = m_wheelOffsetRear_m / wheelbase;
            s = 1.0f - t;
        } else {
            s = 1.0f;
            t = 0.0f;
        }
        return m_front.sub_07c6370(b) * t + m_rear.sub_07c6370(b) * s;
    }
    default:
        return 0.0f;
    }
    return p->sub_07c6370(b);
}

// @func 0x00666570
void VehicleSplineTracker::sub_0666570()
{
    m_rear.sub_07c6180();
    m_front.sub_07c6180();
}

// @func 0x006665a0
// False without a spline, on a looped spline or while either tracker has a transfer queued;
// otherwise whether the front tracker's distance has reached the spline length.
bool VehicleSplineTracker::sub_06665a0()
{
    if (const Unk_CatmullRom* pSpline = m_front.sub_07c6500()) {
        if (sub_0785810(pSpline))
            return false;
    } else {
        return false;
    }
    if (m_front.sub_07c5ba0())
        return false;
    if (m_rear.sub_07c5ba0())
        return false;
    return m_front.sub_07c6370(false) >= m_front.sub_07c4e30();
}

// @func 0x00666620
bool VehicleSplineTracker::sub_0666620() const
{
    return m_front.sub_07c5ba0() || m_rear.sub_07c5ba0();
}

// @func 0x00666650
float VehicleSplineTracker::sub_0666650() const
{
    return field_328;
}

// @func 0x00666660
float VehicleSplineTracker::sub_0666660() const
{
    return field_32c;
}

// @func 0x00666670
void VehicleSplineTracker::sub_0666670(float a, float b)
{
    field_328 = a;
    field_32c = b;
}

// @func 0x00666690
Unk_Vec4 VehicleSplineTracker::sub_0666690(I32 mode)
{
    switch (mode) {
    case 0:
        return m_front.GetCurrentPoint();
    case 1:
        return m_rear.GetCurrentPoint();
    case 2:
        return m_pos;
    }
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x006666e0
Unk_Vec4 VehicleSplineTracker::sub_06666e0(I32 mode)
{
    switch (mode) {
    case 0:
        return m_front.GetCurrentTangent();
    case 1:
        return m_rear.GetCurrentTangent();
    case 2:
        return m_dir;
    }
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x00666730
// The two tracker points, the point m_wheelOffsetRear_m ahead of the rear one and the direction
// (also stored in m_dir; no side / back offsets here).
void VehicleSplineTracker::sub_0666730(Unk_Vec4* pFront, Unk_Vec4* pRear, Unk_Vec4* pPos, Unk_Vec4* pDir)
{
    *pFront = m_front.GetCurrentPoint();
    *pRear = m_rear.GetCurrentPoint();
    *pDir = _mm_sub_ps(pFront->m, pRear->m);
    const __m128 n = UnkV_Dot3(pDir->m, pDir->m);
    if (_mm_movemask_ps(_mm_add_ps(n, _mm_set1_ps(-1e-6f))) != 0)   // n < 1e-6
        *pDir = m_front.GetCurrentTangent();
    else
        *pDir = _mm_mul_ps(pDir->m, UnkV_RsqrtNR(n));
    m_dir = *pDir;
    *pPos = _mm_add_ps(pRear->m, _mm_mul_ps(_mm_set1_ps(m_wheelOffsetRear_m), pDir->m));
}

// @func 0x00666840
// Both trackers are always called (non-short-circuit &).
bool VehicleSplineTracker::sub_0666840(const Unk_CatmullRom* pSpline, I32 mode)
{
    return m_front.sub_07c5660(pSpline, mode) & m_rear.sub_07c5660(pSpline, mode);
}

// @func 0x00666880
bool VehicleSplineTracker::sub_0666880()
{
    return m_front.sub_07c5bb0() || m_rear.sub_07c5bb0() || m_front.sub_07c6500() != m_rear.sub_07c6500();
}

// @func 0x006668e0
// Moves both trackers onto pSpline keeping their spacing so that the vehicle point is at
// `distance` (a negative distance keeps the current one); the rear tracker is clamped at 0 and
// the front one shifted by the same amount.  Always true.
bool VehicleSplineTracker::sub_06668e0(const Unk_CatmullRom* pSpline, float distance)
{
    if (distance < 0.0f)
        distance = sub_0666400(2);
    const float delta = distance - sub_0666400(2);
    float front = m_front.sub_07c61c0() + delta;
    float rear = m_rear.sub_07c61c0() + delta;
    if (rear < 0.0f) {
        front = front - rear;
        rear = 0.0f;
    }
    m_front.sub_07c6070(pSpline, front);
    m_rear.sub_07c6070(pSpline, rear);
    return true;
}

// @func 0x00666a70
// Empty in the image (a single `ret`); called by RailVehicle::DebugDraw.
void VehicleSplineTracker::sub_0666a70() const
{
}
