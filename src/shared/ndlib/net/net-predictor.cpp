// net-predictor.cpp
//
// TU 1031 (0x999770..0x99ab55, 14 functions).  Reconstruction by o55-ndnet-1
// (partial: 5 of the 12 non-helper functions).
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-predictor.cpp
//
// Extrapolates a networked object's position (and rotation) from its last sample.
// Class name UNRESOLVED (Unk_NetPredictor in unk/sce-net.h).  Frame stamps count
// 1/300 s.
//
// NOT reconstructed (dense inlined vector / quaternion math, left for a dedicated
// pass): 0x999990 (new sample: smoothing of velocity and angular rate with a
// critically-damped spring, acosf of the rotation delta), 0x999c70, 0x999e70,
// 0x99a110 (extrapolated rotation: _FSin pair, quaternion product), 0x99a2a0,
// 0x99a630, 0x99a9f0.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"     // RECON_ASSERT
#include "unk/simd-vec.h"   // Unk_Vec4, UnkV_Dot3, UnkV_SafeSqrt
#include "unk/sce-net.h"    // Unk_NetPredictor

#include <stdint.h>

typedef int32_t I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-predictor.cpp";

static const float kFramesPerSecond = 300.0f;

// Length of the xyz part (lane 0).
// Q14: the original adds the swapped high pair first (UnkV_Dot3P).
static inline float Unk_Length(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(v, v)));
}

// @func 0x00999770 sym=_ZL11sub_0999770PcmPKcz
// @func 0x00999830 sym=_ZL11sub_0999830PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0999770, sub_0999830)

// @func 0x00999950
// Reset (caller Player::Player).
void Unk_NetPredictor::sub_0999950()
{
    field_20 = 0;
    field_24 = false;
    field_28 = 0.0f;
    field_2c = 0.0f;
    field_30 = 0.0f;
    field_34 = 0.0f;
    field_40 = _mm_setzero_ps();
    m_velocity = _mm_setzero_ps();
}

// @func 0x00999970
// Reset without clearing the frame stamp.
void Unk_NetPredictor::sub_0999970()
{
    field_24 = false;
    field_28 = 0.0f;
    field_2c = 0.0f;
    field_30 = 0.0f;
    field_34 = 0.0f;
    field_40 = _mm_setzero_ps();
    m_velocity = _mm_setzero_ps();
}

// @func 0x0099a0e0
// field_2c times the seconds since the last sample; 0 before the first sample.
float Unk_NetPredictor::sub_099a0e0(const I32* pFrame) const
{
    if (!field_24)
        return 0.0f;
    return (float)(*pFrame - field_20) / kFramesPerSecond * field_2c;
}

// @func 0x0099a260
// Position extrapolated with m_velocity to *pFrame; zero before the first sample.
Unk_Vec4 Unk_NetPredictor::sub_099a260(const I32* pFrame) const
{
    __m128 pos = _mm_setzero_ps();
    if (field_24) {
        const float dt = (float)(*pFrame - field_20) / kFramesPerSecond;
        pos = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(_mm_set_ss(dt)), m_velocity), field_00);
    }
    return Unk_Vec4(pos);
}

// @func 0x0099a510
float Unk_NetPredictor::GetSpeed() const
{
    RECON_ASSERT(Unk_Length(m_velocity) < 1000.0f, "Length(m_velocity) < 1000.0f", s_file,
                 "GetSpeed", 0x6f);
    return Unk_Length(m_velocity);
}
