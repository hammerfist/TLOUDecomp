// shared/src/gamelib/gameplay/nd-player-joypad.cpp (TU 800, 0x7bd720..0x7be651, 27 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// A per-player view of one engine joypad (Unk_Joypad at g_1524a70.field_18 + 0x830 +
// index * 0x310): it refreshes once per frame (sub_07be2c0) the two stick vectors of
// the move / camera commands, camera-relative directions and an orientation, and
// forwards command queries to the joypad.  Two settings per screen request camera-cut
// compensation (EnableCameraCutCompensate / ForceCameraCutCompensate).
//
// Names with image evidence: EnableCameraCutCompensate, ForceCameraCutCompensate (DB,
// assert function strings; 'screenIndex < kMaxPlayers').  The class name is UNRESOLVED
// (Unk_PlayerJoypad, vtable 0x14debb0 with two empty slots called around the update).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/ndlib-io.h"     // Unk_Joypad and joypad.cpp functions, settings
#include "unk/startup.h"      // g_1524a70

#define ND_PLAYER_JOYPAD_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-player-joypad.cpp"

// ---------------------------------------------------------------------------
// External functions / data (roles [I]).
// ---------------------------------------------------------------------------
I32   sub_0844610(void* p);         // non-zero while the game runs [I]
void* sub_0a74fc0();                // current clock (+0x10 frame)
float GetProcessDeltaTime();
extern U8 g_1645528[2];             // camera-cut compensation enabled, per screen
extern U8 g_164552a[2];             // camera-cut compensation forced, per screen
extern U8 g_172db10[];              // per-screen camera records (0x2e0 bytes; +0x10 rotation)

// The player joypad (0xd4 bytes at least). [V offsets, roles I]
class Unk_PlayerJoypad
{
public:
    virtual void vf_00();       // 0x7be640 empty: before the update
    virtual void vf_08();       // 0x7be650 empty: after the update

    U8             field_08;        // +0x08 initialised
    U8             pad_09[3];
    U32            m_screenIndex;   // +0x0c index of the settings g_1645528 / g_164552a
    I32            m_padIndex;      // +0x10 engine joypad index
    U32            m_frame;         // +0x14 frame of the last update
    Unk_JoypadVec2 m_stick[2];      // +0x18 commands 0xb7ad9b2 / 0x89335b6e
    U8             pad_28[8];
    Unk_Vec4       field_30;        // +0x30
    Unk_Vec4       field_40;        // +0x40 rotation (0,0,0,1)
    I32            field_50;        // +0x50 frame stamp of the kept camera (sub_07bdbe0)
    float          field_54;        // +0x54 normalised stick 0 direction when the camera was kept
    float          field_58;        // +0x58
    U8             field_5c;        // +0x5c camera kept at least once
    U8             pad_5d[3];
    float          m_deadZone;      // +0x60 0
    float          m_maxValue;      // +0x64 1
    float          field_68[2];     // +0x68
    Unk_Vec4       field_70[2];     // +0x70
    Unk_Vec4       field_90[2];     // +0x90
    Unk_Vec4       field_b0[2];     // +0xb0 unit direction on camera X and world Y
    float          field_d0;        // +0xd0 joypad +0xac

    Unk_PlayerJoypad();
    Unk_Joypad* Pad() const
    {
        return (Unk_Joypad*)((U8*)g_1524a70.field_18 + 0x830 + (I64)m_padIndex * 0x310);
    }
};

// ===========================================================================

// @func 0x007bd720
Unk_PlayerJoypad::Unk_PlayerJoypad()
{
    field_50 = 0;
    field_08 = 0;
    memset(&field_30, 0, 16);
    memset(&m_stick, 0, 16);
    memset(&m_screenIndex, 0, 16);
    field_40 = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    field_54 = 0.0f;
    field_58 = 0.0f;
    field_5c = 0;
    m_deadZone = 0.0f;
    m_maxValue = 1.0f;
    memset((U8*)this + 0xb4, 0, 0x20);
    memset((U8*)this + 0xa8, 0, 0x20);
    memset((U8*)this + 0x88, 0, 0x20);
    memset((U8*)this + 0x68, 0, 0x20);
}

// @func 0x007bd7a0
// INFERRED: read the two sticks.  When command 0xe92e6b62 is held and the game
// interface allows it (+0x2e81 set, +0x2e82 clear) the disable state is ignored.
void sub_07bd7a0(Unk_PlayerJoypad* self)
{
    Unk_Joypad* pad = self->Pad();
    memset(self->m_stick, 0, sizeof(self->m_stick));
    U8* gi = (U8*)g_1524a70.field_00;
    bool force = sub_0a44b40(pad, 0xe92e6b62, true) && gi[0x2e81] && !gi[0x2e82];
    if (force || !sub_0a456c0(pad, 0x0b7ad9b2)) {
        if (const Unk_JoypadCommand* c = sub_0a44e30(pad, 0x0b7ad9b2))
            sub_0a457c0(pad, &self->m_stick[0], *(const I32*)((const U8*)c + 0xc), self->m_deadZone,
                        self->m_maxValue);
    }
    if (force || !sub_0a456c0(pad, 0x89335b6e)) {
        if (const Unk_JoypadCommand* c = sub_0a44e30(pad, 0x89335b6e))
            sub_0a457c0(pad, &self->m_stick[1], *(const I32*)((const U8*)c + 0xc), self->m_deadZone,
                        self->m_maxValue);
    }
}

// @func 0x007bd8a0
// INFERRED: false only when the game interface has +0x2e81 set and +0x2e82 clear.
bool sub_07bd8a0()
{
    U8* gi = (U8*)g_1524a70.field_00;
    if (gi[0x2e81] == 0)
        return true;
    return gi[0x2e82] != 0;
}

// @func 0x007bd8c0
// Name: DB 'EnableCameraCutCompensate' [string-evidence].
void EnableCameraCutCompensate(U32 screenIndex)
{
    RECON_ASSERT(screenIndex < 2, "screenIndex < kMaxPlayers", ND_PLAYER_JOYPAD_FILE, "EnableCameraCutCompensate",
                 0x56);
    // Q14: Select the ID before the call to match the condition order.
    StringId32 id = screenIndex == 0 ? 0x7a14f8b5 : 0x7757de6c;
    U8* pSetting = &g_1645528[screenIndex];
    U8 def = 0;
    sub_0bcb980(pSetting, &def);
    U8 on = 1;
    I32 duration = 0;
    sub_0bca420(id, pSetting, &on, 100, &duration, 1.0f);
    *pSetting = 1;
}

// @func 0x007bd980
// Name: DB 'ForceCameraCutCompensate' [string-evidence].
void ForceCameraCutCompensate(U32 screenIndex)
{
    RECON_ASSERT(screenIndex < 2, "screenIndex < kMaxPlayers", ND_PLAYER_JOYPAD_FILE, "ForceCameraCutCompensate",
                 0x61);
    // Q14: Select the ID before the call to match the condition order.
    StringId32 id = screenIndex == 0 ? 0x553bd2c2 : 0x5878f41b;
    U8* pSetting = &g_164552a[screenIndex];
    U8 def = 0;
    sub_0bcb980(pSetting, &def);
    U8 on = 1;
    I32 duration = 0;
    sub_0bca420(id, pSetting, &on, 100, &duration, 1.0f);
    *pSetting = 1;
}

// @func 0x007bda40
// INFERRED: more than 900 frames since field_50.
bool sub_07bda40(Unk_PlayerJoypad* self)
{
    return *(I32*)((U8*)sub_0a74fc0() + 0x10) - self->field_50 > 900;
}

// Forward (z) axis of a quaternion: 2 * (xz + wy, yz - wx, -(x^2 + y^2)) + (0, 0, 1, 0).
static inline __m128 Unk_QuatForward(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 sq = _mm_mul_ps(q, q);
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 f = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    return _mm_add_ps(_mm_add_ps(f, f), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x007bda70
// INFERRED: the camera of this screen turned slower than 500 degrees per second
// relative to field_40 (true when the frame time is tiny).
bool sub_07bda70(Unk_PlayerJoypad* self)
{
    __m128 qCam = _mm_loadu_ps((const float*)(g_172db10 + (U64)self->m_screenIndex * 0x2e0 + 0x10));
    __m128 qPad = self->field_40.m;
    if (GetProcessDeltaTime() < 0.0001f)
        return true;
    __m128 d = UnkV_Dot3P(Unk_QuatForward(qCam), Unk_QuatForward(qPad)); // Q14: swapped-pair add order
    float c = _mm_cvtss_f32(d);
    c = c > -1.0f ? c : -1.0f;
    c = c < 1.0f ? c : 1.0f;
    float deg = acosf(c) * 57.29578f;
    return deg / GetProcessDeltaTime() < 500.0f;
}

// @func 0x007bdbe0
// INFERRED: camera-cut compensation.  The camera orientation of this screen is copied to
// field_30/field_40 unless compensation is on, a camera was kept before, the camera just
// turned faster than 500 deg/s (skipped when forced), less than 900 frames went by, and the
// left stick is still held (>= 0.5) in about the same direction (dot >= 0.8).
void sub_07bdbe0(Unk_PlayerJoypad* self)
{
    const U32 s = self->m_screenIndex;
    const float x = self->m_stick[0].x;
    const float y = self->m_stick[0].y;
    const float inv = 1.0f / sqrtf(x * x + y * y);
    const float dx = x * inv;
    const float dy = y * inv;
    if ((g_1645528[s] || g_164552a[s]) && self->field_5c) {
        if (g_164552a[s] || !sub_07bda70(self)) {
            const I32 frame = *(const I32*)((const U8*)sub_0a74fc0() + 0x10);
            if (frame - self->field_50 <= 900) {
                const float sx = self->m_stick[0].x;
                const float sy = self->m_stick[0].y;
                if (!(sqrtf(sx * sx + sy * sy) < 0.5f) &&
                    !(self->field_54 * dx + self->field_58 * dy < 0.8f))
                    return;
            }
        }
    }
    self->field_30.m = _mm_loadu_ps((const float*)(g_172db10 + (U64)s * 0x2e0));
    self->field_40.m = _mm_loadu_ps((const float*)(g_172db10 + (U64)s * 0x2e0 + 0x10));
    self->field_5c = 1;
    self->field_50 = *(const I32*)((const U8*)sub_0a74fc0() + 0x10);
    self->field_54 = dx;
    self->field_58 = dy;
}


// @func 0x007be240
// INFERRED: bind to engine joypad padIndex for screen screenIndex.
void sub_07be240(float deadZone, float maxValue, Unk_PlayerJoypad* self, I32 padIndex, U32 screenIndex)
{
    self->field_08 = 1;
    self->m_screenIndex = screenIndex;
    self->m_padIndex = padIndex;
    self->m_deadZone = deadZone;
    self->m_maxValue = maxValue;
    self->m_frame = 0;
    sub_0a44570(self->Pad());
}

// @func 0x007bde70
void sub_07bde70(Unk_PlayerJoypad* self)
{
    // Both directions share the stick angle. Their yaw comes from the camera and player respectively.
    auto direction = [](__m128 q, float angle, float magnitude) {
        float x = q[0], y = q[1], z = q[2], w = q[3];
        float fx = 2.f * (x*z + w*y);
        float fz = 1.f - 2.f * (x*x + y*y);
        float yaw = atan2f(fz, fx) + angle;
        return _mm_setr_ps(cosf(yaw), 0.f, sinf(yaw), 0.f) * _mm_set1_ps(magnitude);
    };
    Unk_JoypadVec2 sticks[2] = {self->m_stick[0], self->m_stick[1]};
    for (int i = 0; i < 2; ++i) {
        float sx = sticks[i].x, sy = sticks[i].y;
        float len = sqrtf(sx*sx + sy*sy);
        if (!(len > 0.f)) {
            self->field_b0[i].m = _mm_setzero_ps();
            self->field_68[i] = 0.f;
            self->field_90[i].m = self->field_70[i].m = _mm_setzero_ps();
            continue;
        }
        float inv = 1.f / len;
        float u = -(sx * inv), v = -(sy * inv);
        float magnitude = len < 1.f ? len : 1.f;
        float angle = atan2f(v, u) - 1.57079637f;
        self->field_68[i] = magnitude;
        self->field_70[i].m = direction(self->field_40.m, angle, magnitude);

        auto q = self->field_40.m;
        float x = q[0], y = q[1], z = q[2], w = q[3];
        float xy = 2.f * (x*y + w*z);
        auto right = _mm_setr_ps(1 - 2*(y*y + z*z), xy, 2*(x*z - w*y), xy);
        auto d = _mm_setr_ps(0.f, v, 0.f, v) + right * _mm_set1_ps(u);
        self->field_b0[i].m = d * UnkV_RsqrtNR(UnkV_Dot3(d, d));

        auto* player = ((Unk_GameIface*)g_1524a70.field_00)->vf_60(self->m_screenIndex);
        if (player) {
            auto loc = ((NdLocatableObject*)player)->m_boundFrame.GetLocatorWs();
            self->field_90[i].m = direction(loc.m_rot.m, angle, magnitude);
        } else {
            self->field_90[i].m = _mm_setzero_ps();
        }
    }
}

// @func 0x007be2c0
// INFERRED: update once per frame (unless the game is paused and the pad not active).
void sub_07be2c0(Unk_PlayerJoypad* self)
{
    U32 frame = *(U32*)((U8*)g_1524a70.field_18 + 0x30);
    I32 running = sub_0844610(*(void**)((U8*)&g_1524a70 + 0x78));
    if (*(float*)((U8*)g_1524a70.field_18 + 0x60) == 0.0f && running == 0 &&
        *((U8*)g_1524a70.field_20 + 0x1a) == 0)
        return;
    if (self->m_frame == frame)
        return;
    self->vf_00();
    self->m_frame = frame;
    sub_07bd7a0(self);
    sub_07bdbe0(self);
    sub_07bde70(self);
    self->field_d0 = *(float*)((U8*)self->Pad() + 0xac);
    self->vf_08();
}

// @func 0x007be280
// INFERRED: the orientation pair (field_30, field_40) after an update (sret).
Locator* sub_07be280(Locator* pOut, Unk_PlayerJoypad* self)
{
    sub_07be2c0(self);
    pOut->m_pos = self->field_30;
    pOut->m_rot = self->field_40;
    return pOut;
}

// @func 0x007be370
float sub_07be370(Unk_PlayerJoypad* self)
{
    sub_07be2c0(self);
    return *(float*)((U8*)self->Pad() + 0xa8);
}

// @func 0x007be3b0
float sub_07be3b0(Unk_PlayerJoypad* self)
{
    sub_07be2c0(self);
    return self->field_d0;
}

// @func 0x007be3d0
Unk_Vec4 sub_07be3d0(Unk_PlayerJoypad* self, U32 i)
{
    sub_07be2c0(self);
    return self->field_70[i];
}

// @func 0x007be410
Unk_Vec4 sub_07be410(Unk_PlayerJoypad* self, U32 i)
{
    sub_07be2c0(self);
    return self->field_90[i];
}

// @func 0x007be450
// INFERRED: stick i (0: command 0xb7ad9b2, 1: 0x89335b6e).
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad* self, U32 i)
{
    sub_07be2c0(self);
    Unk_JoypadVec2 s[2];
    memcpy(s, self->m_stick, sizeof(s));
    return s[i];
}

// @func 0x007be490
float sub_07be490(Unk_PlayerJoypad* self, U32 i)
{
    sub_07be2c0(self);
    return self->field_68[i];
}

// @func 0x007be4b0
const Unk_JoypadCommand* sub_07be4b0(Unk_PlayerJoypad* self, U32 cmdId)
{
    return sub_0a44e30(self->Pad(), cmdId);
}

// @func 0x007be4e0
// INFERRED: command held, unless sub_0bc8b20(0) reports 1 (input blocked).
bool sub_07be4e0(Unk_PlayerJoypad* self, U32 cmdId, bool ignoreDisable)
{
    if (sub_0bc8b20(0) == 1.0f)   // index 0 (xor edi,edi) [V 0x7be4ee]; float sub_0bc8b20(int32_t) from unk/ndlib-util.h
        return false;
    sub_07be2c0(self);
    return sub_0a44b40(self->Pad(), cmdId, ignoreDisable);
}

// @func 0x007be550
bool sub_07be550(Unk_PlayerJoypad* self, U32 cmdId)
{
    return sub_0a456c0(self->Pad(), cmdId);
}

// @func 0x007be580
void sub_07be580(Unk_PlayerJoypad* self, U32 cmdId)
{
    sub_07be2c0(self);
    sub_0a45d10(self->Pad(), cmdId);
}

// @func 0x007be5c0
void sub_07be5c0(Unk_PlayerJoypad* self, U32 cmdId)
{
    sub_07be2c0(self);
    sub_0a45930(self->Pad(), cmdId);
}

// @func 0x007be600
// The callers pass a command id (as to sub_07be5c0); this body does not read it.
void sub_07be600(Unk_PlayerJoypad* self, U32 /*cmdId*/)
{
    sub_07be2c0(self);
}

// @func 0x007be610
Unk_JoypadAttachment* sub_07be610(Unk_PlayerJoypad* self, U32 id)
{
    const U64 offset = (U64)(U32)self->m_padIndex * 0x310;   // Q14: computed first, matching the register order
    return sub_0a458a0((Unk_Joypad*)((U8*)g_1524a70.field_18 + 0x830 + offset), id);
}

// @func 0x007be640
void Unk_PlayerJoypad::vf_00()
{
}

// @func 0x007be650
void Unk_PlayerJoypad::vf_08()
{
}
