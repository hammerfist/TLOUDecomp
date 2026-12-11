// shared/src/ndlib/camera/camera-final.cpp (TU 1153, 0xa24dc0..0xa25484, 8 functions).
// Reconstructions by opus55-nav-1 and codex-third.  Path from the assert strings.
//
// The final camera of a screen: a locator, a velocity [I], a field of view in degrees and
// the render camera it drives (m_finalCamera, +0x40).  Two of them live in g_172db10
// (0x2e0 bytes each, one per screen [I]; nd-player-joypad.cpp indexes them).
//
// Not reconstructed yet: Set (0xa25050, quaternion -> matrix, projection and
// GetCameraScaleOffset).
//
// Names with image evidence: Set, m_finalCamera, IsValid (assert 'm_finalCamera.IsValid()'
// in function 'Set').  The class name is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/camera.h"
#include "unk/simd-vec.h"

// @func 0x00a24dc0 sym=_ZL11sub_0a24dc0PcmPKcz
// @func 0x00a24e80 sym=_ZL11sub_0a24e80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a24dc0, sub_0a24e80)

extern "C" float fmodf(float x, float y);

// Render camera (other TU: init 0xaad5b0, update 0xaa8850, IsValid 0xaaafd0).  Only the
// fields this TU reads are named. [V]
struct Unk_RenderCamera
{
    __m128  m_axisX;          // +0x000 (CameraFinal +0x40) screen x axis [I]
    __m128  m_axisY;          // +0x010 screen y axis [I]
    __m128  m_forward;        // +0x020 [I]
    uint8_t pad_030[0x210];
    float   m_aspect;         // +0x240 (CameraFinal +0x280) [I]
    float   m_invTanHalfFov;  // +0x244 1 / tan(fov / 2)
    uint8_t pad_248[0x48];
};
void sub_0aad5b0(Unk_RenderCamera* pCamera);   // init

class Unk_CameraFinal
{
public:
    void Init();
    void SetForceFlag(bool b);
    void SetVelocity(const __m128* pVelocity);

    __m128           m_pos;           // +0x000
    __m128           m_rot;           // +0x010 quaternion
    __m128           m_velocity;      // +0x020 [I]
    float            m_fov;           // +0x030 degrees, (-180, 180]
    uint8_t          pad_034[0xc];
    Unk_RenderCamera m_finalCamera;   // +0x040
    bool             m_2d0;           // +0x2d0
    uint8_t          pad_2d1[0xf];
};

// Wraps an angle in degrees into [-180, 180].  INFERRED helper (inlined twice).
static inline float Unk_WrapDegrees(float deg)
{
    deg = fmodf(deg, 360.0f);
    if (deg < -180.0f)
        deg += 360.0f;
    else if (deg > 180.0f)
        deg += -360.0f;
    return deg;
}

// @func 0x00a24fa0
// Identity locator, zero velocity, default field of view.  Caller sub_0747670.
void Unk_CameraFinal::Init()
{
    m_pos = _mm_setzero_ps();
    m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_velocity = _mm_setzero_ps();
    m_fov = g_1525030.m_defaultFov;
    m_fov = Unk_WrapDegrees(m_fov);
    sub_0aad5b0(&m_finalCamera);
    m_2d0 = false;
}

// @func 0x00a25030
// Caller RunCameras.  Role INFERRED.
void Unk_CameraFinal::SetForceFlag(bool b)
{
    m_2d0 = b;
}

// @func 0x00a25040
// Caller RunCameras.
void Unk_CameraFinal::SetVelocity(const __m128* pVelocity)
{
    m_velocity = _mm_loadu_ps((const float*)pVelocity);
}

// @func 0x00a253d0
void sub_0a253d0(void)
{
    uint8_t* cameras = reinterpret_cast<uint8_t*>(g_172db10);
    const __m128 range = _mm_setr_ps(-1.0f, -1.0f, 1.0f, 1.0f);
    const __m128 direction = _mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f);

    uint8_t* camera = cameras;
    *reinterpret_cast<uint32_t*>(camera + 0x290) = 0x7f7fffff;
    *reinterpret_cast<uint32_t*>(camera + 0x294) = 0;
    camera[0x2b0] = 0;
    camera[0x2b1] = 0;
    camera[0x2b3] = 0;
    camera[0x2b4] = 0;
    camera[0x2b5] = 1;
    camera[0x2b6] = 0;
    _mm_storeu_ps(reinterpret_cast<float*>(camera + 0x2a0), range);
    _mm_storeu_ps(reinterpret_cast<float*>(camera + 0x2b8), direction);

    camera = cameras + 0x2e0;
    *reinterpret_cast<uint32_t*>(camera + 0x290) = 0x7f7fffff;
    *reinterpret_cast<uint32_t*>(camera + 0x294) = 0;
    camera[0x2b0] = 0;
    camera[0x2b1] = 0;
    camera[0x2b3] = 0;
    camera[0x2b4] = 0;
    camera[0x2b5] = 1;
    camera[0x2b6] = 0;
    _mm_storeu_ps(reinterpret_cast<float*>(camera + 0x2a0), range);
    _mm_storeu_ps(reinterpret_cast<float*>(camera + 0x2b8), direction);
}

// @func 0x00a25330
// World direction through a screen point in [-1, 1]^2: forward - x * tan * axisX +
// y * tan * aspect * axisY, normalised (3-component length).  Returned by hidden sret
// pointer; whether it is a member is UNRESOLVED.
Unk_Vec4 sub_0a25330(const Unk_CameraFinal* pCam, const float* pScreen)
{
    const Unk_RenderCamera& c = pCam->m_finalCamera;
    float t = 1.0f / c.m_invTanHalfFov;
    __m128 dir = _mm_add_ps(_mm_sub_ps(c.m_forward, _mm_mul_ps(UnkV_Splat0(_mm_set_ss(t * pScreen[0])), c.m_axisX)),
                            _mm_mul_ps(UnkV_Splat0(_mm_set_ss(t * c.m_aspect * pScreen[1])), c.m_axisY));
    return Unk_Vec4(_mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir))));
}
