// t1ps4/src/game/player/throw-arc.cpp (TU 521, 0x50d560..0x50ef94, 11 functions).
// Reconstruction by o55-gply-9.  Path from the unique source path string of the TU (passed to the
// particle spawn at 0x50ef28).
//
// The throw arc (placeholder Unk_ThrowArc, unk/game-player.h; 0x270 bytes): embedded in the
// bow aim control (+0x10) and in the player gun-move / carry-strafe states, whose constructors
// and destructors call 0x50d560 / 0x50d630.  Each update (0x50dac0) works out a launch velocity
// from the camera and the player's settings record, simulates the parabola with a sphere cast
// job (or a ray cast job for a radius <= 0.01) one time step per probe (0x50e9c0), and on the next
// update reads the first hit (0x50e0d0) into the result at +0x1d0 and places an impact particle
// (0x50ed20).  The arc's start / velocity / hit time live in the global g_160f960, which the
// projectile renderer (TU 673) draws.
//
// Names: none with evidence; every function keeps its sub_ placeholder.  The class and the
// settings / effect records below are placeholders; roles are [I].
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/simd-vec.h"
#include "unk/process.h"          // U8 / U32 / StringId32, Unk_ProcessHandleRec
#include "unk/bound-frame.h"      // BoundFrame, Locator, Unk_Binding, UnkQ_Rotate
#include "unk/game-object.h"      // Character, NdGameObject, Unk_ParticleRef, g_16970f0, sub_08c*, cast-job helpers
#include "unk/ndphys.h"           // Unk_CastJob, sphere / ray job functions, sub_0a6c400
#include "unk/anim-layer.h"       // Unk_AnimTrack, Unk_9f99e0_Entry, sub_09dc5f0
#include "unk/camera.h"           // sub_074a020
#include "unk/script.h"           // LookupPointer
#include "unk/startup.h"          // g_156a480
#include "unk/player-jumps.h"     // sub_0588dc0
#include "unk/game-player.h"      // Unk_ThrowArc, g_160f960, g_15f5110, g_15f3d20, g_158bf10, ...

#define THROW_ARC_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/throw-arc.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Effect parameters passed by the callers (pointer in rcx of 0x50e0d0).  Only the fields read
// here; roles [I].
struct Unk_ThrowArcFx
{
    StringId32  m_00;   // +0x00 [V 0x50e97f] particle effect id (0x50ed20)
    U32         pad_04;
    const char* m_08;   // +0x08 [V 0x50e7f2] name copied to g_160f960.m_88
    float       m_10;   // +0x10 [V 0x50e818] copied to g_160f960.m_90 (one 8-byte load with m_14)
    float       m_14;   // +0x14
    float       m_18;   // +0x18 [V 0x50e82c] copied to g_160f960.m_98
};

// Settings record looked up by id (LookupPointer).  File-local view: only the fields this TU reads;
// roles [I].
struct Unk_ThrowArcSettings
{
    U8    pad_00[0x1c];
    float m_1c;         // +0x1c [V 0x50d88f] default start offset x
    float m_20;         // +0x20 [V] y (also stored in w)
    float m_24;         // +0x24 [V] z
    U8    pad_28[0x10];
    U8    m_38;         // +0x38 [V 0x50e045] no downward launch
    U8    pad_39[0xf];
    U8    m_48;         // +0x48 [V 0x50dd23] pitch-driven launch
    U8    pad_49[3];
    float m_4c;         // +0x4c [V 0x50dd7d] pitch (degrees) at t = 0
    float m_50;         // +0x50 [V 0x50dd77] pitch at t = 1
    float m_54;         // +0x54 [V] horizontal speed at t = 0
    float m_58;         // +0x58 [V] horizontal speed at t = 1
    float m_5c;         // +0x5c [V] vertical speed at t = 0
    float m_60;         // +0x60 [V] vertical speed at t = 1
};

// Z and X axes of a rotation quaternion (same sequences as player-prone.cpp / player-flame.cpp).
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
static inline __m128 Unk_QuatAxisX(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    __m128 b = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_set_ss(1.0f));
}

static inline float Unk_Clamp01(float t)
{
    t = t > 0.0f ? t : 0.0f;
    return t < 1.0f ? t : 1.0f;
}

// (0, -g, 0, -g): gravity scalar negated into lane 0, then shuffled (0x11).
static inline __m128 Unk_GravityDir(float g)
{
    __m128 v = _mm_xor_ps(_mm_set_ss(g), _mm_set1_ps(-0.0f));
    v = _mm_blend_ps(_mm_setzero_ps(), v, 1);
    return _mm_permute_ps(v, 0x11);
}

// Result reset, inlined by the constructor, 0x50d630, 0x50d6f0 and 0x50e0d0.
static inline void Unk_InitResult(Unk_ThrowArcResult* r)
{
    _mm_storeu_ps(r->m_00, _mm_setzero_ps());
    r->m_20 = 0;
    r->m_28 = -1.0f;
    r->m_30 = 0;
    r->m_38 = NULL;
    r->m_40.m_pRec = NULL;
    r->m_40.m_id = 0;
    r->m_50 = 0;
}
// The resets assign a fresh result: the original copies a stack temporary (32-byte copy of
// +0x2c..+0x4b, the hit point left untouched) [V 0x50d6ac]; written as direct stores here.
static inline void Unk_ResetResult(Unk_ThrowArcResult* r)
{
    Unk_InitResult(r);
}

// @func 0x0050d560
Unk_ThrowArc::Unk_ThrowArc()
{
    m_000 = NULL;
    m_008 = 0;
    sub_0936f00((Unk_CastJob*)m_020);
    sub_0935bc0((Unk_CastJob*)m_0f0);
    m_1c0 = 1.0f;
    m_1c4 = 0;
    Unk_InitResult(&m_1d0);
    m_230.m_pRec = NULL;
    m_230.m_id = 0;
    Unk_AnimTrack* pTrack = (Unk_AnimTrack*)m_240;   // inline Unk_AnimTrack constructor
    pTrack->c = 0;
    pTrack->a = 0;
    pTrack->b = 0;
    pTrack->Clear();
    m_260 = NULL;
}

// Reset, then release of both cast jobs.  Called by the destructors of the owning states; kept as
// a named method (not a C++ destructor) so that the owners' declarations are unchanged.  [I]
// @func 0x0050d630
void Unk_ThrowArc::sub_050d630()
{
    g_160f960.m_80 = 0;
    sub_08ce0a0(g_16970f0, (const Unk_ParticleRef*)&m_000, false);
    m_000 = NULL;
    m_008 = 0;
    m_010 = 0;
    m_1c4 = 0;
    Unk_ResetResult(&m_1d0);
    m_230.m_pRec = NULL;
    m_230.m_id = 0;
    sub_0927c10((Unk_CastJob*)m_0f0);
    sub_0927c10((Unk_CastJob*)m_020);
}

// @func 0x0050d6f0
void Unk_ThrowArc::sub_050d6f0()
{
    g_160f960.m_80 = 0;
    sub_08ce0a0(g_16970f0, (const Unk_ParticleRef*)&m_000, false);
    m_000 = NULL;
    m_008 = 0;
    m_010 = 0;
    m_1c4 = 0;
    Unk_ResetResult(&m_1d0);
    m_230.m_pRec = NULL;
    m_230.m_id = 0;
}

// Start point of the throw: channel 0x7f9f0b1b of animId at phase (x mirrored when slot +0x2a0
// of the player's +0x1088 object returns 0), else the settings' default offset; then rotated by
// the yaw of pDir and moved to the player's position.  Returns whether the anim gave the point.
// `this` is not used.
// @func 0x0050d7a0
bool Unk_ThrowArc::sub_050d7a0(Character* pChar, U32 animId, U32 settingsId, const Unk_Vec4* pDir,
                               Unk_Vec4* pOut, Unk_AnimTrack* pTrack, float phase)
{
    const Unk_ThrowArcSettings* pSettings = (const Unk_ThrowArcSettings*)LookupPointer(settingsId);
    // INFERRED: the anim lookup cache follows the track (pTrack + 0x20 = Unk_ThrowArc::m_260).
    Unk_AnimTrack track = sub_0588dc0(pChar, animId, pTrack, (void**)((U8*)pTrack + 0x20));
    *pTrack = track;

    bool fromAnim;
    const Unk_9f99e0_Entry* pAnim = (const Unk_9f99e0_Entry*)track.m_10;
    Locator loc;
    if (pAnim != NULL
        && sub_09dc5f0(UNK_VCALL(U32, pChar, 0x2c0, U64)(pChar, 0), pAnim, 0x7f9f0b1b, &loc, false, false, 0,
                       phase)) {
        __m128 p = loc.m_pos.m;
        void* p1088 = UNK_AT(void*, pChar, 0x1088);
        if (UNK_VCALL(I32, p1088, 0x2a0)(p1088) == 0)
            p = _mm_blend_ps(p, _mm_sub_ps(_mm_setzero_ps(), UnkV_Splat0(p)), 1);
        *pOut = p;
        fromAnim = true;
    } else {
        *pOut = _mm_setr_ps(pSettings->m_1c, pSettings->m_20, pSettings->m_24, pSettings->m_20);
        fromAnim = false;
    }

    Locator locWs = pChar->m_boundFrame.GetLocatorWs();
    Unk_Vec4 rot = sub_0c6e0b0(*pDir);
    *pOut = _mm_add_ps(UnkQ_Rotate(rot.m, pOut->m), locWs.m_pos.m);
    return fromAnim;
}

// Same as 0x50d7a0 without the rotation and translation (the anim-space point).  No direct callers.
// @func 0x0050d990
bool Unk_ThrowArc::sub_050d990(Character* pChar, U32 animId, U32 settingsId, Unk_Vec4* pOut,
                               Unk_AnimTrack* pTrack, float phase)
{
    const Unk_ThrowArcSettings* pSettings = (const Unk_ThrowArcSettings*)LookupPointer(settingsId);
    Unk_AnimTrack track = sub_0588dc0(pChar, animId, pTrack, (void**)((U8*)pTrack + 0x20));
    *pTrack = track;

    const Unk_9f99e0_Entry* pAnim = (const Unk_9f99e0_Entry*)track.m_10;
    Locator loc;
    if (pAnim != NULL
        && sub_09dc5f0(UNK_VCALL(U32, pChar, 0x2c0, U64)(pChar, 0), pAnim, 0x7f9f0b1b, &loc, false, false, 0,
                       phase)) {
        __m128 p = loc.m_pos.m;
        void* p1088 = UNK_AT(void*, pChar, 0x1088);
        if (UNK_VCALL(I32, p1088, 0x2a0)(p1088) == 0)
            p = _mm_blend_ps(p, _mm_sub_ps(_mm_setzero_ps(), UnkV_Splat0(p)), 1);
        *pOut = p;
        return true;
    }
    *pOut = _mm_setr_ps(pSettings->m_1c, pSettings->m_20, pSettings->m_24, pSettings->m_20);
    return false;
}

// Per-frame update: start point (0x50d7a0), launch velocity from the camera (pitch-driven speeds
// when the settings ask for it, else the camera direction scaled by the weapon's factor), damped
// over the time since 0x50ef80 by the g_15f5110 curve; then read the last casts (0x50e0d0) and
// start the next ones (0x50e9c0).
// @func 0x0050dac0
void Unk_ThrowArc::sub_050dac0(Character* pChar, bool b, U32 settingsId, const Unk_ThrowArcFx* pFx, bool b2,
                               BoundFrame* pFrame)
{
    Locator cam = sub_074a020(UNK_AT(I32, pChar, 0x27d4));
    __m128 flat = _mm_blend_ps(Unk_QuatAxisZ(cam.m_rot.m), _mm_setzero_ps(), 0xa);
    Locator loc = pChar->m_boundFrame.GetLocatorWs();
    __m128 charZ = Unk_QuatAxisZ(loc.m_rot.m);
    Unk_Vec4 dir = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), charZ);
    sub_050d7a0(pChar, b ? 0x6a08d7f8 : 0x26208d56, settingsId, &dir, &g_160f960.m_10, (Unk_AnimTrack*)m_240,
                0.1f);

    const Unk_ThrowArcSettings* pSettings = (const Unk_ThrowArcSettings*)LookupPointer(settingsId);
    void* pWeapon = UNK_VCALL(void*, pChar, 0x718)(pChar);
    __m128 scale = _mm_setr_ps(13.0f, 4.5f, 0.0f, 4.5f);
    if (pWeapon != NULL && sub_06c10f0(pWeapon) != NULL)
        scale = _mm_mul_ps(_mm_set1_ps(UNK_AT(float, sub_06c10f0(pWeapon), 0x18)), _mm_setr_ps(13.0f, 4.5f, 0.0f, 4.5f));

    Locator cam2 = sub_074a020(UNK_AT(I32, pChar, 0x27d4));
    __m128 camZ = Unk_QuatAxisZ(cam2.m_rot.m);
    float pitch = _mm_cvtss_f32(_mm_movehdup_ps(camZ)) * 57.29578f;
    float speedH;
    float speedV;
    if (pSettings->m_48) {
        float t = Unk_Clamp01((pitch - pSettings->m_4c) / (pSettings->m_50 - pSettings->m_4c));
        speedH = t * pSettings->m_58 + (1.0f - t) * pSettings->m_54;
        speedV = t * pSettings->m_60 + (1.0f - t) * pSettings->m_5c;
    } else {
        const U8* pMode = sub_0472b10((U8*)pChar + 0x2528);
        float t = Unk_Clamp01((pitch + -10.0f) / 50.0f);
        speedV = 1.0f;
        if (pMode[0x88])
            speedV = 0.85f;
        speedH = t * 0.5f + (1.0f - t);
    }
    m_1c0 = speedH;

    float elapsed = 0.0f;
    if (m_1c4 != 0)
        elapsed = (float)(I32)(g_156a480->field_58 - m_1c4) / 300.0f;
    float s = Unk_Clamp01((elapsed - UNK_AT(float, g_15f5110, 0x158))
                          / (UNK_AT(float, g_15f5110, 0x15c) - UNK_AT(float, g_15f5110, 0x158)));
    float h = speedH * (s * UNK_AT(float, g_15f5110, 0x160) + (1.0f - s));
    m_1c0 = h;
    float v = speedV * (s * UNK_AT(float, g_15f5110, 0x164) + (1.0f - s));

    if (pSettings->m_48) {
        __m128 f = _mm_blend_ps(camZ, _mm_setzero_ps(), 0xa);
        __m128 n = UnkV_NormalizeOr(f, UnkV_Dot3(f, f), _mm_set_ss(1.0f));
        g_160f960.m_30 = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(v), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                    _mm_mul_ps(_mm_set1_ps(h), n));
    } else {
        Locator cam3 = sub_074a020(UNK_AT(I32, pChar, 0x27d4));
        __m128 z = Unk_QuatAxisZ(cam3.m_rot.m);
        __m128 vel = _mm_mul_ps(_mm_set1_ps(m_1c0), _mm_mul_ps(UnkV_Splat0(scale), z));
        vel = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(scale, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f)), _mm_set1_ps(v)), vel);
        g_160f960.m_30 = vel;
        if (pSettings->m_38 && _mm_cvtss_f32(_mm_movehdup_ps(vel)) < 0.0f)
            g_160f960.m_30 = _mm_blend_ps(vel, _mm_setzero_ps(), 2);
    }

    sub_050e0d0(pChar, b, pFx, b2, pFrame);
    sub_050e9c0(0x17cada, 0x4000000, 0.05f, 0.1f, 45.0f);
}

// Reads the casts started by the last 0x50e9c0: moves pFrame along the arc to the last probe
// without a hit (or to the hit point), fills the result from the first hit, publishes the arc in
// g_160f960 and spawns / moves / kills the impact particle.
// @func 0x0050e0d0
void Unk_ThrowArc::sub_050e0d0(NdGameObject* pObj, bool b, const Unk_ThrowArcFx* pFx, bool b2, BoundFrame* pFrame)
{
    Unk_CastJob* pSphere = (Unk_CastJob*)m_020;
    Unk_CastJob* pRay = (Unk_CastJob*)m_0f0;
    Unk_160f960& g = g_160f960;

    g.m_80 = 0;
    sub_0927f80(pSphere);
    sub_0927f80(pRay);
    bool sphereValid = sub_0937210(pSphere);
    bool rayValid = sub_0935fa0(pRay);
    _mm_storeu_ps(m_1d0.m_00, _mm_setzero_ps());   // inline result reset (as Unk_ResetResult, no m_230)
    m_1d0.m_20 = 0;
    m_1d0.m_28 = -1.0f;
    m_1d0.m_30 = 0;
    m_1d0.m_38 = NULL;
    m_1d0.m_40.m_pRec = NULL;
    m_1d0.m_40.m_id = 0;
    m_1d0.m_50 = 0;

    if (sphereValid || rayValid) {
        Unk_Binding binding = pObj->sub_07cdf80();
        pFrame->sub_0a7c150(binding);
        __m128 prev = g.m_10.m;
        g.m_00 = prev;
        g.m_60 = g.m_70;
        g.m_20 = g.m_30;
        g.m_40 = g.m_50;
        g.m_70 = _mm_setzero_ps();
        float grav = g.m_9c ? 10.0f : 9.8f;
        bool debugDraw = g_15f3d20 != 0;
        float t;

        if (sphereValid) {
            if (debugDraw) {
                Unk_Vec4 colA = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.33f);
                Unk_Vec4 colB = _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.33f);
                sub_0938050(pSphere, 0x12c0001, -1, 0x7fffffff, &colA, &colB);
            }
            t = 0.0f;
            if (pSphere->m_numProbes != 0) {
                __m128 halfG = _mm_mul_ps(Unk_GravityDir(grav), _mm_set1_ps(0.5f));
                for (U32 i = 0; i < pSphere->m_numProbes; ++i) {
                    t += m_1c8;
                    __m128 tv = _mm_set1_ps(t);
                    Unk_Vec4 p = _mm_add_ps(_mm_add_ps(_mm_mul_ps(tv, g.m_30.m), g.m_00.m),
                                            _mm_mul_ps(tv, _mm_mul_ps(tv, halfG)));
                    if (sub_0937810(pSphere, i, 0)) {
                        Unk_Vec4 frac = sub_0937970(pSphere, i, 0);
                        t += _mm_cvtss_f32(frac.m) * m_1c8 - m_1c8;
                        Unk_Vec4 point = sub_0937a60(pSphere, i, 0);
                        _mm_storeu_ps(m_1d0.m_10, point.m);
                        Unk_Vec4 normal = sub_0937ab0(pSphere, i, 0);
                        _mm_storeu_ps(m_1d0.m_00, normal.m);
                        m_1d0.m_28 = _mm_cvtss_f32(frac.m);
                        m_1d0.m_20 = sub_0937ba0(pSphere, i, 0);
                        Unk_ProbeHitObject hit = sub_0937b40(pSphere, i, 0);
                        memcpy(&m_1d0.m_30, &hit.m_hBody, 16);
                        m_1d0.m_40.m_id = hit.m_pid;
                        m_1d0.m_40.m_pRec = (Unk_ProcessHandleRec*)hit.m_rec;
                        Unk_Vec4 pos = _mm_add_ps(prev, _mm_mul_ps(UnkV_Splat0(frac.m), _mm_sub_ps(p.m, prev)));
                        pFrame->sub_0a7c000(pos);
                        break;
                    }
                    Unk_Binding b0;
                    BoundFrame frame(p, b0);
                    *pFrame = frame;
                    prev = p.m;
                }
            }
            sub_0937230(pSphere);
        } else {
            if (debugDraw) {
                Unk_Vec4 colA = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.33f);
                Unk_Vec4 colB = _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.33f);
                // UNRESOLVED: the original leaves esi unset at this call [V 0x50e3dd] (the callee is
                // empty); an uninitialised value is passed to keep the register unwritten.
                U32 unset;
                sub_0936ed0(pRay, unset, -1, 0x7fffffff, &colA, &colB);
            }
            t = 0.0f;
            if (pRay->m_numProbes != 0) {
                __m128 halfG = _mm_mul_ps(Unk_GravityDir(grav), _mm_set1_ps(0.5f));
                for (U32 i = 0; i < pRay->m_numProbes; ++i) {
                    t += m_1c8;
                    __m128 tv = _mm_set1_ps(t);
                    Unk_Vec4 p = _mm_add_ps(_mm_add_ps(_mm_mul_ps(tv, g.m_30.m), g.m_00.m),
                                            _mm_mul_ps(tv, _mm_mul_ps(tv, halfG)));
                    if (sub_0936800(pRay, i, 0)) {
                        Unk_Vec4 frac = sub_0936870(pRay, i, 0);
                        t += _mm_cvtss_f32(frac.m) * m_1c8 - m_1c8;
                        Unk_Vec4 point = sub_0936a50(pRay, i, 0);
                        _mm_storeu_ps(m_1d0.m_10, point.m);
                        Unk_Vec4 normal = sub_0936ab0(pRay, i, 0);
                        _mm_storeu_ps(m_1d0.m_00, normal.m);
                        m_1d0.m_28 = _mm_cvtss_f32(frac.m);
                        m_1d0.m_20 = sub_0936970(pRay, i, 0);
                        Unk_ProbeHitObject hit = sub_0936bc0(pRay, i, 0);
                        memcpy(&m_1d0.m_30, &hit.m_hBody, 16);
                        m_1d0.m_40.m_id = hit.m_pid;
                        m_1d0.m_40.m_pRec = (Unk_ProcessHandleRec*)hit.m_rec;
                        Unk_Vec4 pos = _mm_add_ps(prev, _mm_mul_ps(UnkV_Splat0(frac.m), _mm_sub_ps(p.m, prev)));
                        pFrame->sub_0a7c000(pos);
                        break;
                    }
                    Unk_Binding b0;
                    BoundFrame frame(p, b0);
                    *pFrame = frame;
                    prev = p.m;
                }
            }
            sub_0935fc0(pRay);
        }

        __m128 ts = _mm_set1_ps(t);
        g.m_50 = ts;
        bool photo = sub_02f0ba0(g_158bf10);
        g.m_80 = !(photo && g_158bf10[0xd8]);
        g.m_9c = b;
        if (pFx != NULL) {
            g.m_88 = pFx->m_08;
            if (g.m_88 == NULL || *g.m_88 == '\0')
                g.m_88 = g_1520400;
            g.m_90 = pFx->m_10;
            g.m_94 = pFx->m_14;
            g.m_98 = pFx->m_18;
        } else {
            g.m_88 = g_1520400;
            g.m_90 = 1.0f;
            g.m_94 = 0.04f;
            g.m_98 = 100000.0f;
        }

        if (m_1d0.m_28 >= 0.0f && m_1d0.m_38 != NULL) {
            Unk_Binding bodyBinding(sub_0a6c400(m_1d0.m_38));
            pFrame->sub_0a7c150(bodyBinding);
        }
        if (m_1d0.m_28 >= 0.0f && b2 && !(sub_02f0ba0(g_158bf10) && g_158bf10[0xd8])) {
            Unk_Vec4 vel = _mm_add_ps(_mm_mul_ps(Unk_GravityDir(grav), ts), g.m_30.m);
            Locator locWs = pFrame->GetLocatorWs();
            Unk_Vec4 pos = locWs.m_pos;
            // pFx is dereferenced without the NULL test made above (original code).
            sub_050ed20(pObj, &vel, &pos, m_1d0.m_00, pFx->m_00);
        } else {
            sub_08ce0a0(g_16970f0, (const Unk_ParticleRef*)&m_000, false);
            m_000 = NULL;
            m_008 = 0;
        }
    }
    m_230 = m_1d0.m_40;
}

// Starts the casts of the next frame: from g_160f960 (+0x10 start, +0x30 velocity) one probe per
// time step `step` over the flight time (capped by maxDist), a sphere cast of `radius` when the
// radius is above 0.01, else a ray cast.
// @func 0x0050e9c0
void Unk_ThrowArc::sub_050e9c0(uint64_t layers, uint64_t a2, float radius, float step, float maxDist)
{
    Unk_160f960& g = g_160f960;
    m_1c8 = step;
    float grav = g.m_9c ? 10.0f : 9.8f;
    __m128 vel = g.m_30.m;
    // Lane 2 of the velocity is used as the vertical speed and lanes 0, 1 as the horizontal ones
    // [V 0x50ea24, 0x50ea46] (the arc itself falls along y).  Kept as in the original.
    float up = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(vel), 1)));
    float tFlight = (up + __builtin_sqrtf(up * up + (grav + grav) * maxDist)) / grav;
    __m128 sq = _mm_mul_ps(vel, vel);
    float horiz = _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq))));
    float tDist = maxDist / horiz;
    U32 count = (U32)__builtin_ceilf((tFlight < tDist ? tFlight : tDist) / step);
    Unk_Vec4 prev = g.m_10;

    if (radius > 0.01f) {
        Unk_CastJob* pJob = (Unk_CastJob*)m_020;
        sub_0936fc0(pJob, count, 1, 0, 0x11, NULL, 0);
        Unk_ProcessHandle ignore;
        ignore.m_pRec = NULL;
        ignore.m_id = 0;
        sub_09372e0(pJob, layers, a2, &ignore);
        if (count != 0) {
            __m128 halfG = _mm_mul_ps(Unk_GravityDir(grav), _mm_set1_ps(0.5f));
            float t = 0.0f;
            for (U32 i = 0; i != count; ++i) {
                t += step;
                __m128 tv = _mm_set1_ps(t);
                Unk_Vec4 p = _mm_add_ps(_mm_mul_ps(tv, _mm_mul_ps(tv, halfG)),
                                        _mm_add_ps(_mm_mul_ps(tv, g.m_30.m), g.m_10.m));
                sub_0937240(pJob, i, &prev, &p);
                sub_09372b0(pJob, i, radius);
                prev = p;
            }
        }
        sub_09370e0(pJob, "", 0, "", count);
    } else {
        Unk_CastJob* pJob = (Unk_CastJob*)m_0f0;
        sub_0935c70(pJob, count, 1, 0, 0x11, 0, 0);
        Unk_ProcessHandle ignore;
        ignore.m_pRec = NULL;
        ignore.m_id = 0;
        sub_0936160(pJob, (U32)layers, (I32)a2, &ignore);
        if (count != 0) {
            __m128 halfG = _mm_mul_ps(Unk_GravityDir(grav), _mm_set1_ps(0.5f));
            float t = 0.0f;
            for (U32 i = 0; i != count; ++i) {
                t += step;
                __m128 tv = _mm_set1_ps(t);
                Unk_Vec4 p = _mm_add_ps(_mm_mul_ps(tv, _mm_mul_ps(tv, halfG)),
                                        _mm_add_ps(_mm_mul_ps(tv, g.m_30.m), g.m_10.m));
                sub_0935fd0(pJob, i, &prev, &p);
                prev = p;
            }
        }
        sub_0935e50(pJob, "", 0, "", count);
    }
}

// Impact particle: at pPos pulled back by 0.3 along the velocity, oriented by the hit normal and the
// player's x axis; moved when the particle of effectId is still alive, else (re)spawned.
// @func 0x0050ed20
void Unk_ThrowArc::sub_050ed20(NdGameObject* pObj, const Unk_Vec4* pVel, const Unk_Vec4* pPos, const float* pNormal,
                               U32 effectId)
{
    __m128 v = pVel->m;
    __m128 dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
    Unk_Vec4 pos = _mm_sub_ps(pPos->m, _mm_mul_ps(dir, _mm_set1_ps(0.3f)));
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    __m128 ax = Unk_QuatAxisX(loc.m_rot.m);
    __m128 n = _mm_loadu_ps(pNormal);
    Unk_Vec4 side = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(_mm_permute_ps(n, 9), ax),
                                              _mm_mul_ps(n, _mm_permute_ps(ax, 9))), 9);
    const Unk_Vec4& normal = *(const Unk_Vec4*)pNormal;

    void** pp = (void**)m_000;
    if (pp != NULL && m_008 != 0 && *pp != NULL && *(U32*)*pp == m_008 && m_010 == effectId) {
        Unk_Vec4 rot = sub_0c6e230(side, normal, true);
        sub_08cf040(g_16970f0, (const Unk_ParticleRef*)&m_000, pos, rot);
    } else {
        sub_08ce0a0(g_16970f0, (const Unk_ParticleRef*)&m_000, false);
        Unk_Vec4 rot = sub_0c6e230(side, normal, true);
        Locator locWs(pos.m, rot.m);
        Unk_Binding binding;
        BoundFrame frame(locWs, binding);
        Unk_ParticleRef ref = sub_08cffe0(g_16970f0, &frame, effectId, NULL, 0, THROW_ARC_FILE, 0x124);
        m_000 = ref.m_p;
        m_008 = ref.m_gen;
        m_010 = effectId;
    }
}

// @func 0x0050ef70
bool Unk_ThrowArc::sub_050ef70() const
{
    return m_1c4 != 0;
}

// @func 0x0050ef80
void Unk_ThrowArc::sub_050ef80()
{
    m_1c4 = g_156a480->field_58;
}
