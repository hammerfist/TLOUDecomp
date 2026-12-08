// Reconstruction of TU 1401 (0xc00f50..0xc0129c, 7 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/pid-controller.cpp
//
// A PID controller over floats (Unk_PidController in unk/ndlib-util.h).  Callers:
// CameraControlSpline::$TypeFactory (0x743be0) and other camera code (0x744080,
// 0x745f80), 0x955b60 / 0x955b90.  Only `Update` is named (assert function name).

#include <stdint.h>
#include <stddef.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/pid-controller.cpp";

#define FLT_MAX_ 3.40282347e+38f

// @func 0x00c00f50 sym=_ZL11sub_0c00f50PcmPKcz

// @func 0x00c01010 sym=_ZL11sub_0c01010PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c00f50, sub_0c01010)

// @func 0x00c01130 sym=_ZN17Unk_PidControllerC2Ev
// Default constructor: no previous error, zero integral, unlimited integral, zero
// gains (one 16-byte constant store plus a zeroed qword in the image).
Unk_PidController::Unk_PidController()
{
    m_prevError = FLT_MAX_;
    m_integral = 0.0f;
    m_integralLimit = FLT_MAX_;
    m_kp = 0.0f;
    m_ki = 0.0f;
    m_kd = 0.0f;
}

// @func 0x00c01150
// Reset: forget the previous error and the integral (one 64-bit store).
void Unk_PidController::sub_0c01150()
{
    m_prevError = FLT_MAX_;
    m_integral = 0.0f;
}

// @func 0x00c01160
// Sets the gains and the integral limit.
void Unk_PidController::sub_0c01160(float kp, float ki, float kd, float integralLimit)
{
    m_integralLimit = integralLimit;
    m_kp = kp;
    m_ki = ki;
    m_kd = kd;
}

// @func 0x00c01180 sym=_ZN17Unk_PidControllerC2Effff
// Constructor with gains (no callers).
Unk_PidController::Unk_PidController(float kp, float ki, float kd, float integralLimit)
{
    m_prevError = FLT_MAX_;
    m_integral = 0.0f;
    m_integralLimit = integralLimit;
    m_kp = kp;
    m_ki = ki;
    m_kd = kd;
}

// @func 0x00c011b0
// Update(error, dt): asserts dt > 0 (execution continues after the trap).  On the
// first update (previous error FLT_MAX) the previous error is the current one and
// the integral restarts at 0.  The integral is clamped to +-limit.
// Returns kp * (error + ki * integral + kd * (error - prev) / dt).
float Unk_PidController::Update(float error, float dt)
{
    RECON_ASSERT(dt > 0.0f, "dt > 0.0f", kThisFile, "Update", 0x20);
    if (m_prevError == FLT_MAX_) {
        m_prevError = error;
        m_integral = 0.0f;
    }
    float prev = m_prevError;
    float integral = error * dt + m_integral;
    m_integral = integral;
    if (integral > m_integralLimit) {
        integral = m_integralLimit;
        m_integral = integral;
    }
    if (-m_integralLimit > integral) {
        integral = -m_integralLimit;
        m_integral = integral;
    }
    float derivative = (error - prev) / dt;
    m_prevError = error;
    return (integral * m_ki + error + derivative * m_kd) * m_kp;
}
