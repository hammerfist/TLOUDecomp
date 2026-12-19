// clock.cpp
//
// TU 1211, 22 functions, 0x00a74980 .. 0x00a751fa.
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/clock.cpp
//
// What it is: the per-process Clock (Process+0xb0).  Time is kept as an integer
// count of 1/300 s ticks (m_frame) plus a fractional remainder; the frame delta
// comes from the global frame-timing block g_1524a70.field_18, scaled by
// m_timeScale and limited to 1/field_0c.  A pause count stops the clock.
// The I32 "time stamps" taken by the helpers at the end are absolute tick values
// (seconds * 300 + now).  Layout: src/include/unk/process.h (struct Clock).
//
// Names from strings: GetProcessDeltaTime (assert function name), pContextProcess,
// pContextClock.  Everything else is INFERRED.
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"

// @func 0x00a74980 sym=_ZL11sub_0a74980PcmPKcz
// @func 0x00a74a40 sym=_ZL11sub_0a74a40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a74980, sub_0a74a40)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/clock.cpp";

// settings.cpp (TU 1377): registers a float variable with a default value.
void sub_0bcbaa0(float* pVar, const float* pDefault);   // 0xbcbaa0

static const float kTicksPerSecond = 300.0f;

// @func 0x00a74b60
// INFERRED: clears +0x08 .. +0x47 (two 32-byte stores).
void Clock::sub_0a74b60()
{
    field_08 = 0;
    field_0c = 0.0f;
    m_frame = 0;
    field_14 = 0;
    m_deltaTime = 0.0f;
    field_1c = 0;
    field_20 = 0;
    pad_22 = 0;
    field_24 = 0.0f;
    field_28 = 0.0f;
    field_2c = 0;
    field_30 = 0;
    pad_34 = 0;
    field_38 = NULL;
    field_40 = 0;
    pad_44 = 0;
}

// @func 0x00a74b70 sym=_ZN5ClockC2ERKib
// INFERRED: constructor starting at a given tick.  With noSetting false the time
// scale is registered with the settings system (default 1.0) instead of being set.
Clock::Clock(const I32& startFrame, bool noSetting)
{
    field_08 = 0;
    m_timeScale = 1.0f;
    field_0c = g_1524a70.field_18->field_20;
    m_deltaTime = 1.0f / 60.0f;   // 0x3c888889
    field_20 = 0;
    field_24 = 0.0f;
    field_28 = 0.0f;
    m_frame = field_2c = startFrame;
    field_1c = 0;
    field_30 = 0;
    field_14 = 0;
    if (noSetting) {
        m_timeScale = 1.0f;
    } else {
        float def = 1.0f;
        sub_0bcbaa0(&m_timeScale, &def);
    }
    field_38 = NULL;
    field_40 = 0;
}

// @func 0x00a74c00 sym=_ZN5ClockC2Eb
// INFERRED: constructor starting at tick 0.
Clock::Clock(bool noSetting)
{
    field_08 = 0;
    m_timeScale = 1.0f;
    field_0c = g_1524a70.field_18->field_20;
    m_deltaTime = 1.0f / 60.0f;
    field_20 = 0;
    m_frame = 0;
    field_1c = 0;
    field_14 = 0;
    field_24 = 0.0f;
    field_28 = 0.0f;
    field_2c = 0;
    field_30 = 0;
    if (noSetting) {
        m_timeScale = 1.0f;
    } else {
        float def = 1.0f;
        sub_0bcbaa0(&m_timeScale, &def);
    }
    field_38 = NULL;
    field_40 = 0;
}

// @func 0x00a74c90 sym=_ZN5ClockC2Ev
// INFERRED: default constructor; always registers the time-scale setting.
Clock::Clock()
{
    field_08 = 0;
    m_timeScale = 1.0f;
    field_0c = g_1524a70.field_18->field_20;
    m_deltaTime = 1.0f / 60.0f;
    field_20 = 0;
    m_frame = 0;
    field_1c = 0;
    field_14 = 0;
    field_24 = 0.0f;
    field_28 = 0.0f;
    field_2c = 0;
    field_30 = 0;
    float def = 1.0f;
    sub_0bcbaa0(&m_timeScale, &def);
    field_38 = NULL;
    field_40 = 0;
}

// @func 0x00a74d10 sym=_ZN5ClockC2EPvj
// INFERRED: like Clock() plus the two members at +0x38 / +0x40 (roles UNRESOLVED).
Clock::Clock(void* p38, U32 a40)
{
    field_08 = 0;
    m_timeScale = 1.0f;
    field_0c = g_1524a70.field_18->field_20;
    m_deltaTime = 1.0f / 60.0f;
    field_20 = 0;
    m_frame = 0;
    field_1c = 0;
    field_14 = 0;
    field_24 = 0.0f;
    field_28 = 0.0f;
    field_2c = 0;
    field_30 = 0;
    float def = 1.0f;
    sub_0bcbaa0(&m_timeScale, &def);
    field_38 = p38;
    field_40 = a40;
}

// @func 0x00a74d90
// INFERRED: pause.
void Clock::sub_0a74d90()
{
    ++field_20;
}

// @func 0x00a74da0
// INFERRED: unpause; never goes below 0.
void Clock::sub_0a74da0()
{
    const I32 v = field_20 - 1;
    field_20 = (I16)(v < 0 ? 0 : v);
}

// @func 0x00a74dc0
// Empty member (role UNRESOLVED).
void Clock::sub_0a74dc0()
{
}

// @func 0x00a74dd0
// INFERRED: per-frame update.  Advances m_frame by the whole ticks of this frame and
// keeps the remainder in field_24; field_14 counts whole periods of
// g_1524a70.field_18->field_14 (in ticks).
// UNRESOLVED: the tick count is converted with a 64-bit cvttss2si (an unsigned
// 32-bit conversion in source) but converted back as a signed 32-bit value.
void Clock::sub_0a74dd0()
{
    if (field_20 == 0 && (!g_1524a70.field_20->field_17 || (field_08 & 1))) {
        const Unk_1524a70_18* pTiming = g_1524a70.field_18;
        float dt = pTiming->field_0c * m_timeScale;
        const float maxDt = 1.0f / field_0c;
        dt = dt < maxDt ? dt : maxDt;
        m_deltaTime = dt;
        const float ticks = dt * kTicksPerSecond;

        I32 n = field_14;
        field_30 = n;
        float acc = ticks + field_28;
        field_28 = acc;
        const float period = pTiming->field_14;
        if (acc >= period) {
            do {
                acc -= period;
                ++n;
            } while (acc >= period);
            field_14 = n;
            field_28 = acc;
        }

        const float t = ticks + field_24;
        const U32 whole = (U32)t;
        field_2c = m_frame;
        field_24 = t - (float)(I32)whole;
        m_frame += whole;
        field_1c = whole;
    } else {
        m_deltaTime = 0.0f;
        field_1c = 0;
    }
}

// @func 0x00a74ea0
// INFERRED: formats a tick count as "hh:mm:ss.cc".  Values above 99:59:59.99 print
// the fixed fields 99, 59, 59, 100 (as in the image).
void sub_0a74ea0(char* buf, size_t size, const I32* pTicks)
{
    I64 hours = 99, minutes = 59, seconds = 59, hundredths = 100;
    const I32 cs = (I32)((float)*pTicks / kTicksPerSecond * 100.0f);
    if (cs <= 35999999) {
        const I64 v = cs;
        hours = v / 360000;
        // Q14: the two quotients are named before the remainders (the original computes v/100
        // before v/6000, then minutes before seconds).
        const I64 totalSeconds = v / 100;
        const I64 totalMinutes = v / 6000;
        minutes = totalMinutes % 60;
        seconds = totalSeconds % 60;
        hundredths = v % 100;
    }
    snprintf(buf, size, "%02lld:%02lld:%02lld.%02lld", hours, minutes, seconds, hundredths);
}

// @func 0x00a74fc0
// INFERRED: the clock of the context process (no NULL check).
Clock* sub_0a74fc0()
{
    return GetContextProcess()->field_b0;
}

// @func 0x00a74fe0
// Name: assert function name 'GetProcessDeltaTime' (lines 0xc1 / 0xc3).
float GetProcessDeltaTime()
{
    Process* pContextProcess = GetContextProcess();
    RECON_ASSERT(pContextProcess, "pContextProcess", s_file, "GetProcessDeltaTime", 0xc1);
    Clock* pContextClock = pContextProcess->field_b0;
    RECON_ASSERT(pContextClock, "pContextClock", s_file, "GetProcessDeltaTime", 0xc3);
    return pContextClock->m_deltaTime;
}

// @func 0x00a75080
// INFERRED: time stamp `seconds` from now on the context process clock.
void sub_0a75080(I32* pOut, float seconds)
{
    Process* p = GetContextProcess();
    *pOut = (I32)(seconds * kTicksPerSecond) + p->field_b0->m_frame;
}

// @func 0x00a750c0
// INFERRED: time stamp `seconds` from now on the global clock at timing+0x120.
void sub_0a750c0(I32* pOut, float seconds)
{
    *pOut = g_1524a70.field_18->field_120.m_frame + (I32)(seconds * kTicksPerSecond);
}

// @func 0x00a750e0
// INFERRED: has the context process clock reached the stamp.
bool sub_0a750e0(const I32* pStamp)
{
    return GetContextProcess()->field_b0->m_frame >= *pStamp;
}

// @func 0x00a75110
// INFERRED: has the global clock at timing+0x120 reached the stamp.
bool sub_0a75110(const I32* pStamp)
{
    return g_1524a70.field_18->field_120.m_frame >= *pStamp;
}

// @func 0x00a75130
// INFERRED: seconds left until the stamp on the context process clock; 0 when the
// stamp itself is not positive.
float sub_0a75130(const I32* pStamp)
{
    const float f = (float)*pStamp / kTicksPerSecond;
    if (f > 0.0f) {
        Process* p = GetContextProcess();
        return (float)(*pStamp - p->field_b0->m_frame) / kTicksPerSecond;
    }
    return 0.0f;
}

// @func 0x00a75180
// INFERRED: time stamp `seconds` from now on the global clock at timing+0x240.
void sub_0a75180(I32* pOut, float seconds)
{
    *pOut = g_1524a70.field_18->field_240.m_frame + (I32)(seconds * kTicksPerSecond);
}

// @func 0x00a751a0
// INFERRED: has the global clock at timing+0x240 reached the stamp.
bool sub_0a751a0(const I32* pStamp)
{
    return g_1524a70.field_18->field_240.m_frame >= *pStamp;
}

// @func 0x00a751c0
// INFERRED: seconds left until the stamp on the clock at timing+0x240 (computed as
// stamp/300 + now/-300, as in the image); 0 when the stamp is not positive.
float sub_0a751c0(const I32* pStamp)
{
    const float f = (float)*pStamp / kTicksPerSecond;
    if (f > 0.0f)
        return f + (float)g_1524a70.field_18->field_240.m_frame / -300.0f;
    return 0.0f;
}
