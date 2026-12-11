// TU 85 (no source path; 0x75980..0x75da2, 1 function).  Reconstruction by o55-gunk-2.
//
// Why the path is unknown: no __FILE__ or other path string in the TU.  Its only caller is the
// turret controller of TU 177 (0x158740, slot +0x120), which passes its float at +0x194 as the
// state, the character process, the z axis of the turret's locator and whether the base layer is
// in state 0x23e8fa77.
//
// The function turns the character's current anim state (its apReference frame) towards the
// turret's direction: the yaw of the direction in the frame's local space (atan2 of x, z) is
// approached by *pState at most 60 degrees per second (no target beyond a dead zone of 5 degrees,
// or 0.1 degree when b is false), the frame is rotated about Y by the remaining half-angle
// quaternion and set as the apReference of the current state, and one of three anim states (on
// target / turn one way / turn the other way) is requested when the layer can take it.  Roles [I];
// the state names (string ids) are UNRESOLVED.
//
// UNRESOLVED: both _FSin call sites also zero esi (as noted in tu_0177.cpp): the libc helper
// may take a third integer argument that compat/math.h does not declare.
#include <stddef.h>
#include <stdint.h>

#include "compat/math.h"          // sinf, cosf (_FSin), atan2f
#include "unk/anim-layer.h"       // Unk_AnimStateLayer, sub_09fad80, sub_09ce530, SetApRefOnCurrentState, ...
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_InvRotate, UnkQ_Mul
#include "unk/game-ai.h"          // sub_0075980
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/joint-modifiers.h"  // sub_0a74fc0
#include "unk/process.h"          // Process, Clock, GetProcessDeltaTime
#include "unk/simd-vec.h"         // UnkV_*

// @func 0x00075980
float sub_0075980(float* pState, Process* pChar, const Unk_Vec4& dir, bool b)
{
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pChar));
    BoundFrame frame;
    sub_09ce530(pLayer, &frame);

    // Yaw of the direction in the frame's local space (XZ, normalised; +Z when degenerate).
    const Locator loc = frame.GetLocatorWs();
    __m128 v = UnkQ_InvRotate(loc.m_rot.m, dir.m);
    v = _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
    v = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const float angle = atan2f(_mm_cvtss_f32(v), _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))));

    const float deadZone = b ? 0.0872664601f : 0.00174532924f;   // 5 / 0.1 degrees
    const float absAngle = fabsf(angle);
    const float target = deadZone < absAngle ? 0.0f : angle;

    // Move *pState towards the target by at most 60 degrees per second.
    float step = GetProcessDeltaTime() * 1.04719758f;
    step = step > 0.0f ? step : 0.0f;
    const float cur = *pState;
    const float diff = target - cur;
    float delta;
    if (0.0f > diff)
        delta = diff > -step ? diff : -step;
    else
        delta = diff < step ? diff : step;
    *pState = cur + delta;

    // Rotate the frame about Y by the remaining angle and make it the current state's apReference.
    const float half = (angle - *pState) * 0.5f;
    __m128 q = _mm_mul_ps(_mm_set1_ps(sinf(half)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    q = _mm_blend_ps(_mm_set1_ps(cosf(half)), q, 7);
    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    __m128 rot = UnkQ_Mul(frame.GetLocatorWs().m_rot.m, q);
    rot = _mm_mul_ps(rot, UnkV_RsqrtNR(UnkV_Dot4(rot, rot)));
    frame.sub_0a7c0a0(Unk_Vec4(rot));
    SetApRefOnCurrentState(pLayer, frame);

    // Rate of the remaining turn: (|angle - state| / dt) / (3 pi / 4).
    const float remain = fabsf(angle - *pState);
    float rate = remain / sub_0a74fc0()->m_deltaTime;
    uint32_t state = 0xbd9527e5;
    if (!(deadZone >= absAngle)) {
        state = 0x913c4fa9;
        if (!(0.0f > angle))
            state = 0xc50c20e1;
    }
    rate = rate / 2.35607362f;

    if (sub_09cd010(pLayer, state)) {
        sub_09ce110(pLayer, 2);
        sub_09cd8e0(pLayer, state, &frame, -1.0f);
    }
    return rate;
}
