// Vehicle declarations (t1ps4/src/game/vehicle/): vehicle-spline-tracker.cpp (TU 646), used by
// rail-vehicle.cpp (TU 638, not reconstructed).
// NOT an original header.  Owner: o55-gspl-3.  Others may append; keep edits small.
// Evidence tags: [V] offset / role read from the machine code (address given), [N] name from
// image text (assert / __FUNCTION__ strings), [I] inferred.
#ifndef UNK_GAME_VEHICLE_H
#define UNK_GAME_VEHICLE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // U8..U64, I32, I64, StringId32
#include "unk/simd-vec.h"   // Unk_Vec4
#include "unk/spline.h"     // Unk_SplineTracker, Unk_CatmullRom

// ---------------------------------------------------------------------------
// VehicleSplineTracker (vehicle-spline-tracker.cpp, TU 646).  Name [N]: __FUNCTION__
// 'VehicleSplineTracker' of the constructor's assert (0x665a76).  Not polymorphic; 0x330 bytes
// (the default constructor 0x665980 initialises up to +0x330), embedded in RailVehicle.
// Two spline trackers held a wheelbase apart (m_wheelOffsetFront_m + m_wheelOffsetRear_m) on
// the same spline; the vehicle position and direction are derived from their two points.
// "mode" arguments: 0 front tracker, 1 rear tracker, 2 the vehicle point between them [V].
// ---------------------------------------------------------------------------
class VehicleSplineTracker
{
public:
    VehicleSplineTracker();                                                     // 0x665980
    VehicleSplineTracker(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                         float wheelOffsetRear_m);                              // 0x6659d0 [N]
    void sub_0665c20();                                                         // position + direction from the two points
    void sub_0665dc0(I64 delta, uintptr_t lo, uintptr_t hi);                    // relocate both trackers
    Unk_SplineTracker*       sub_0665e00(I32 which);                            // 1: rear, else front
    const Unk_SplineTracker* sub_0665e10(I32 which) const;                      // same code as 0x665e00
    void  SetSpline(const Unk_CatmullRom* pSpline, float wheelOffsetFront_m,
                    float wheelOffsetRear_m);                                   // 0x665e20 [N]
    void  SetCurrentVirtualDistance_m(float distance, I32 mode);                // 0x666080 [N]
    Unk_CatmullRom*       sub_0666360();                                        // front tracker's spline
    const Unk_CatmullRom* sub_0666370() const;                                  // front tracker's spline
    StringId32 sub_0666380() const;                                             // front tracker's spline name id
    float sub_0666390() const;                                                  // wheelbase
    float sub_06663b0() const;                                                  // front tracker's spline length
    float sub_06663c0() const;
    float sub_0666400(I32 mode) const;                                          // distance of a mode
    float sub_06664b0(I32 mode, bool b);                                        // same through sub_07c6370
    void  sub_0666570();
    bool  sub_06665a0();                                                        // reached the end of an open spline [I]
    bool  sub_0666620() const;                                                  // a transfer is queued
    float sub_0666650() const;                                                  // field_328
    float sub_0666660() const;                                                  // field_32c
    void  sub_0666670(float a, float b);                                        // field_328, field_32c
    Unk_Vec4 sub_0666690(I32 mode);                                             // point of a mode
    Unk_Vec4 sub_06666e0(I32 mode);                                             // direction of a mode
    void  sub_0666730(Unk_Vec4* pFront, Unk_Vec4* pRear, Unk_Vec4* pPos, Unk_Vec4* pDir);
    bool  sub_0666840(const Unk_CatmullRom* pSpline, I32 mode);                 // both trackers' sub_07c5660
    bool  sub_0666880();
    bool  sub_06668e0(const Unk_CatmullRom* pSpline, float distance);           // both trackers' sub_07c6070
    void  sub_0666a70() const;                                                  // empty (called by RailVehicle::DebugDraw)

    Unk_SplineTracker m_front;                // +0x000 [V] ahead by the wheelbase (front/rear [I])
    Unk_SplineTracker m_rear;                 // +0x180 [V]
    Unk_Vec4          m_pos;                  // +0x300 [V 0x665c20] vehicle point
    Unk_Vec4          m_dir;                  // +0x310 [V 0x665c20] unit rear -> front direction
    float             m_wheelOffsetFront_m;   // +0x320 [N assert 0x665a51]
    float             m_wheelOffsetRear_m;    // +0x324 [N]
    float             field_328;              // +0x328 [V] sideways offset of m_pos (along cross(up, m_dir))
    float             field_32c;              // +0x32c [V] backwards offset of m_pos (along -m_dir)
};

#endif // UNK_GAME_VEHICLE_H
