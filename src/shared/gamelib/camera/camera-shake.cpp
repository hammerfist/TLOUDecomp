// shared/src/gamelib/camera/camera-shake.cpp (TU 742, 0x74f560..0x751f2f, 40 functions).
// Reconstruction by o55-gcam-2.  Path from the assert strings (__FILE__ in GetArrayOfNameIds
// and Unk_14d9da0::Init).
//
// Camera additives, per screen (2 screens): two lists of at most 5 procedural shakes
// (Unk_14d9d60: sinusoidal yaw/pitch/roll noise; g_1637be0 / g_1637d80) and one list of at
// most 50 animated additives (Unk_14d9da0: the locator of channel 0x306c3455 of an animation
// of art group 0xb6fe5bb2, relative to its phase-0 pose; g_1637f10), plus one TU 735 object per
// screen (g_1639e60).  sub_074f570 updates and removes expired entries; Unk_Camera1f4 applies
// them to a camera locator.  Debug menu: "Show Camera Additives", "Disable Camera Additives",
// "Allow Manual Camera Shake" and one item per animation of the art group.
// Declarations: unk/camera.h (section "camera-shake.cpp").
//
// Names with image evidence: GetArrayOfNameIds and Unk_14d9da0::Init (assert function names).
// Strings printed with %s are "" in this build (string-id lookups compiled out).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/startup.h"       // g_1524a70, g_1524d10, PushAllocator, sub_0c84610, sub_0c84a70
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/process.h"       // GetProcessDeltaTime, StringToStringId, Clock
#include "unk/level.h"         // debug-menu items
#include "unk/dmenu.h"         // Unk_DMenuNode
#include "unk/ndlib-io.h"      // sub_0a583f0, sub_0a5c8c0
#include "unk/ndlib-util.h"    // sub_0bedd70
#include "unk/memory.h"        // sub_0c6f700 (random)
#include "unk/anim-layer.h"    // sub_09d7100, sub_09f3640
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_* helpers
#include "unk/camera.h"

void* operator new(size_t size);

#define CAMERA_SHAKE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/camera/camera-shake.cpp"

// ---------------------------------------------------------------------------
// Data (bss 0x1637be0..0x163a1b0).
// ---------------------------------------------------------------------------

// @func 0x00751ca0 sym=_GLOBAL__sub_I_camera_shake.cpp
// Static initialiser: constructs the additive arrays and the two TU 735 objects; the two
// rumble ids are stored dynamically in the image [V 0x751cb9, 0x751f13] (the original
// initialiser expressions, probably string ids, are UNRESOLVED).
static Unk_14d9d60 g_1637be0[2][5];
struct Unk_RumbleId
{
    StringId32 m_id;
    Unk_RumbleId(StringId32 id) : m_id(id) {}
};
static Unk_RumbleId g_1637d70(0x1673844e);
static Unk_14d9d60 g_1637d80[2][5];
static Unk_14d9da0 g_1637f10[2][50];
static Unk_RumbleId g_1639e50(0xb6f7f708);
static Unk_1639e60 g_1639e60[2];
static I32         g_163a198[2];
static I32         g_163a1a0[2];
static I32         g_163a1a8[2];

// Current tick of the game clock (g_1524a70.field_18 +0xa0).  [V]
static inline I32 Unk_Now()
{
    return g_1524a70.field_18->field_90.m_frame;
}

static inline Unk_ProcessFrames Unk_Ticks(I32 v)
{
    Unk_ProcessFrames t;
    t.m_value = v;
    return t;
}

static inline float Unk_Clamp01(float t)
{
    t = t > 0.0f ? t : 0.0f;
    return t < 1.0f ? t : 1.0f;
}

// q * rsqrt(dot4(q, q)) (no zero guard).  Same inlined helper as nd-script-funcs.cpp.
static inline __m128 Unk_QuatNormalize(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// (axis * sin(half), cos(half)) normalised.  Same inlined helper as nd-script-funcs.cpp.
static inline __m128 Unk_QuatFromAxisHalfAngle(__m128 axis, float half)
{
    __m128 xyz = _mm_mul_ps(axis, _mm_set1_ps(_FSin(half, 0)));
    __m128 q = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), xyz, 7);
    return Unk_QuatNormalize(q);
}

// Byte +0x33 of the camera settings block g_1525030 (Unk_1525030 keeps it as padding): when
// clear, the additives are computed but the unmodified input is returned. [V 0x7505f7]
static inline bool Unk_ApplyCameraAdditives()
{
    return ((const U8*)&g_1525030)[0x33] != 0;
}

// Package manager at g_1524a70 +0x38 (as in level.cpp).
static inline Unk_PackageMgr* Unk_PackageMgrPtr()
{
    return *(Unk_PackageMgr* const*)((const U8*)&g_1524a70 + 0x38);
}


static inline bool Unk_ContainsId(const StringId32* pIds, I32 count, const Unk_CameraShakeU32& id)
{
    bool found = false;
    for (I32 j = 0; j < count; j++) {
        if (pIds[j] == id)
            found = true;
    }
    return found;
}

// Item 0x827a8e14 of art group 0xb6fe5bb2's table (+0x30 -> +0x10). [V 0x7514af]
static inline const U8* Unk_ArtGroupItem(const void* pArtGroup)
{
    const U8* p = *(const U8* const*)((const U8*)pArtGroup + 0x30);
    return (const U8*)sub_0a5c8c0(*(void* const*)(p + 0x10), 0x827a8e14);
}

// @func 0x0074f560
void sub_074f560()
{
}

// @func 0x0074f570
// Per-frame update of a screen's additives: update all, then remove the finished ones by moving
// the last entry into their slot; finally update the TU 735 object.
void sub_074f570(I32 screen)
{
    for (I32 i = 0; i < g_163a198[screen]; i++)
        g_1637d80[screen][i].vf_18();
    for (I32 i = 0; i < g_163a1a0[screen]; i++)
        g_1637be0[screen][i].vf_18();
    for (I32 i = 0; i < g_163a1a8[screen]; i++)
        g_1637f10[screen][i].vf_18();

    for (I32 i = 0; i < g_163a198[screen]; i++) {
        if (g_1637d80[screen][i].vf_10()) {
            g_1637d80[screen][i] = g_1637d80[screen][--g_163a198[screen]];
            i--;
        }
    }
    for (I32 i = 0; i < g_163a1a0[screen]; i++) {
        if (g_1637be0[screen][i].vf_10()) {
            g_1637be0[screen][i] = g_1637be0[screen][--g_163a1a0[screen]];
            i--;
        }
    }
    for (I32 i = 0; i < g_163a1a8[screen]; i++) {
        if (g_1637f10[screen][i].vf_10()) {
            g_1637f10[screen][i] = g_1637f10[screen][--g_163a1a8[screen]];
            i--;
        }
    }
    g_1639e60[screen].sub_0738850();
}

// @func 0x0074f850
void sub_074f850(I32 screen)
{
    g_163a1a0[screen] = 0;
    g_163a198[screen] = 0;
    g_163a1a8[screen] = 0;
    g_1639e60[screen].sub_0738840();
}

// @func 0x0074f8a0
void sub_074f8a0(I32 pad)
{
    sub_084b110(pad, g_1637d70.m_id, false, 1.0f, -1.0f);
}

// @func 0x0074f8c0
// Starts an animated additive.  An entry with the same non-zero id is restarted (only when
// `restart`); otherwise a new entry is initialised while fewer than 50 exist.
void sub_074f8c0(I32 screen, StringId32 id, StringId32 nameId, StringId32 animId, Unk_ProcessFrames fade,
                 Unk_ProcessFrames hold, float target, float f48, float speed, bool b4c, bool restart,
                 bool b28)
{
    I32 count = g_163a1a8[screen];
    if (count > 0) {
        I32 i;
        for (i = 0; i < count; i++) {
            if (id != 0 && g_1637f10[screen][i].m_id == id)
                break;
        }
        if (i < count) {
            if (restart) {
                Unk_14d9da0& e = g_1637f10[screen][i];
                const I32 holdTicks = hold.m_value;
                Unk_9f99e0_Entry* pAnim = sub_09d7100(e.field_14, e.field_18, e.m_animId, 1);
                if (pAnim != NULL && Unk_AnimEntryLoops(pAnim)) {
                    e.m_endTime = holdTicks + Unk_Now() + e.m_fadeOut;
                } else {
                    e.m_endTime = Unk_Now() + e.m_fadeOut + 3000000;
                    e.m_phase = 0.0f;
                }
                e.m_speed = speed;
                e.m_target = target;
            }
            return;
        }
        if (count >= 50)
            return;
    }
    g_1637f10[screen][count].Init(id, nameId, animId, fade, hold, target, f48, speed, b4c, b28);
    g_163a1a8[screen]++;
}

// @func 0x0074fa70
void sub_074fa70(I32 screen, StringId32 id, Unk_ProcessFrames fade)
{
    for (I32 i = 0; i < g_163a1a8[screen]; i++) {
        if (g_1637f10[screen][i].m_id == id)
            g_1637f10[screen][i].vf_38(fade);
    }
}

// @func 0x0074fb00
// Name: assert function name 'GetArrayOfNameIds' [string-evidence].  Screen 0 only.
void GetArrayOfNameIds(StringId32* pOut, I32 maxNameIds, I32* pCount)
{
    *pCount = 0;
    for (I32 i = 0; i < g_163a1a8[0]; i++) {
        if (g_1637f10[0][i].m_id != 0) {
            StringId32 nameId = g_1637f10[0][i].m_nameId;
            RECON_ASSERT(*pCount < maxNameIds, "nameIdArraySize < maxNameIds", CAMERA_SHAKE_FILE,
                         "GetArrayOfNameIds", 0x226);
            pOut[*pCount] = nameId;
            (*pCount)++;
        }
    }
}

// @func 0x0074fbc0
// Clears the id (stops) of every removable (field_28) animated additive whose id is not in pIds.
void sub_074fbc0(I32 screen, const StringId32* pIds, I32 count)
{
    for (I32 i = 0; i < g_163a1a8[screen]; i++) {
        Unk_14d9da0& e = g_1637f10[screen][i];
        if (!Unk_ContainsId(pIds, count, e.m_id) && e.field_28)
            e.m_id = 0;
    }
}

// @func 0x0074fc80
void sub_074fc80(I32 screen)
{
    I32 n = g_163a198[screen];
    if (n < 5) {
        g_1637d80[screen][n].vf_28(Unk_Ticks(75), 2.0f, 0.375f);
        g_163a198[screen]++;
    }
}

// @func 0x0074fcf0
void sub_074fcf0()
{
}

// @func 0x0074fd00
void sub_074fd00(I32 screen, float target)
{
    sub_074f8c0(screen, 0x7994c152, 0x7994c152, 0x7f36e1fe, Unk_Ticks(0), Unk_Ticks(3000), target, 0.0f,
                1.0f, true, true, false);
}

// @func 0x0074fd60
void sub_074fd60(I32 screen, Unk_ProcessFrames duration, float freq, float amplitude)
{
    I32 n = g_163a1a0[screen];
    if (n < 5) {
        g_1637be0[screen][n].vf_28(duration, freq, amplitude);
        g_163a1a0[screen]++;
    }
}

// @func 0x0074fdc0
// Maps x from [field_10, field_08] onto [field_0c, field_04] (clamped), starts the additive
// p->m_id with that target and rumbles g_1639e50 with the same value.
void sub_074fdc0(I32 screen, const Unk_074fdc0Params* p, float x)
{
    if (p == NULL || x > p->field_08)
        return;
    float t = (x - p->field_10) / (p->field_08 - p->field_10);
    t = Unk_Clamp01(t);
    float v = p->field_04 * t + p->field_0c * (1.0f - t);
    float lo = p->field_0c < p->field_04 ? p->field_0c : p->field_04;
    v = v > lo ? v : lo;
    float hi = p->field_0c > p->field_04 ? p->field_0c : p->field_04;
    v = v < hi ? v : hi;
    sub_074f8c0(screen, 0, p->m_id, p->m_id, Unk_Ticks(0), Unk_Ticks(3000), v, 0.0f, 1.0f, true, true,
                false);
    sub_084b110(screen, g_1639e50.m_id, false, v, -1.0f);
}

// @func 0x0074fea0
void sub_074fea0(I32 screen, float target, float seconds)
{
    sub_074f8c0(screen, 0x7994c152, 0x7994c152, 0x7f36e1fe, Unk_Ticks(0),
                Unk_Ticks((I32)(seconds * 10.0f * 300.0f)), target, 0.0f, 1.0f, true, true, false);
}

// @func 0x0074ff10
// Debug-menu callback of the per-animation items: on activate (4) fades out the screen-0 entries
// started from this item, or starts one.  Returns whether it is running.
bool sub_074ff10(Unk_DMenuItem* pItem, I32 msg)
{
    // +0x28: item name (as in gesture-menu.cpp's view of the item). [V]
    StringId32 id = StringToStringId(*(const char* const*)((const U8*)pItem + 0x28), true);
    bool active = false;
    for (I32 i = 0; i < g_163a1a8[0]; i++) {
        if (g_1637f10[0][i].m_id == id)
            active = true;
    }
    bool found = active;   // Q14: own variable, so the loop's flag is widened once after the loop
    if (msg == 4) {
        if (found) {
            for (I32 i = 0; i < g_163a1a8[0]; i++) {
                if (g_1637f10[0][i].m_id == id)
                    g_1637f10[0][i].vf_38(Unk_Ticks(150));
            }
        } else {
            sub_074f8c0(0, id, id, id, Unk_Ticks(150), Unk_Ticks(300000), 1.0f, 0.0f, 1.0f, true, true,
                        false);
            found = false;
        }
    }
    return found;
}

static void sub_0750060(Unk_DMenu* pMenu);

// @func 0x00750040
// Installs sub_0750060 as the menu's populate callback (+0x68) and calls node slot +0x20.
// No callers or references were found.  INFERRED: called through a table.
void sub_0750040(Unk_DMenuNode* pMenu)
{
    *(void (**)(Unk_DMenu*))((U8*)pMenu + 0x68) = sub_0750060;
    pMenu->vf_20();
}

// @func 0x00750060 sym=_ZL11sub_0750060P9Unk_DMenu
// Populates the camera-additive debug menu.
static void sub_0750060(Unk_DMenu* pMenu)
{
    Unk_AllocContext ctx = { 0xa };
    PushAllocator(&ctx, "", 0, "");
    Unk_DMenuItem* it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Show Camera Additives", sub_0a298a0, (U64)&g_1524d10[0x18], 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Disable Camera Additives", sub_0a31880, (U64)&g_1524d10[0x19], 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0xa0);
    sub_0a29930(it, "Allow Manual Camera Shake", sub_0a31880, (U64)&g_162d0aa, 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    void* pArtGroup = sub_0a583f0(Unk_PackageMgrPtr(), 0xb6fe5bb2, NULL);
    if (pArtGroup != NULL) {
        U32 table = *(const U32*)(Unk_ArtGroupItem(pArtGroup) + 0x50);
        I32 n = sub_09d7600(table);
        for (I32 i = 0; i < n; i++) {
            // UNRESOLVED: the anim id is only used by a name lookup compiled to "" in this build.
            U32 animId = sub_09d7640(table, i);
            (void)animId;
            it = (Unk_DMenuItem*)operator new(0xa0);
            sub_0a29930(it, "", sub_074ff10, 0, 0);
            sub_0a2dcc0(pMenu, it);
        }
    }
    PopAllocator();
}

// @func 0x00750200
void sub_0750200(I32 screen, StringId32 id, float phase)
{
    for (I32 i = 0; i < g_163a1a8[screen]; i++) {
        if (g_1637f10[screen][i].m_id == id)
            g_1637f10[screen][i].vf_30(phase);
    }
}

// @func 0x00750280
// Builds a locator at pos looking at target (up vector `up`) and applies the additives.
Locator Unk_Camera1f4::sub_0750280(I32 screen, const Unk_Vec4& pos, const Unk_Vec4& target, const Unk_Vec4& up,
                                   float blend, bool all)
{
    __m128 p = pos.m;
    Unk_Vec4 rot = sub_0c6e230(Unk_Vec4(_mm_sub_ps(target.m, p)), up, true);   // dir = target - pos
    return sub_0750310(screen, Locator(p, rot.m), blend, all);
}

// @func 0x00750310
// Applies a screen's additives to loc.  Returns loc unchanged when "Disable Camera Additives"
// is set, and also (after computing them) when g_1525030 +0x33 is clear.  Animated additives
// whose vf_20 is set are skipped unless `all`.
Locator Unk_Camera1f4::sub_0750310(I32 screen, Locator loc, float blend, bool all)
{
    if (g_1524d10[0x19])
        return loc;
    if (g_1524d10[0x18]) {
        sub_0c84610(4);
        sub_0c84640("---------------------------------------------------\n");
    }
    Locator orig = loc;
    for (I32 i = 0; i < g_163a198[screen]; i++)
        loc = g_1637d80[screen][i].vf_00(loc, blend);
    for (I32 i = 0; i < g_163a1a0[screen]; i++)
        loc = g_1637be0[screen][i].vf_00(loc, blend);
    for (I32 i = 0; i < g_163a1a8[screen]; i++) {
        if (all || !g_1637f10[screen][i].vf_20())
            loc = g_1637f10[screen][i].vf_00(loc, blend);
    }
    loc = g_1639e60[screen].sub_0738aa0(loc, blend, all);
    if (Unk_ApplyCameraAdditives())
        return loc;
    return orig;
}

// @func 0x00750650
float Unk_Camera1f4::sub_0750650(I32 screen, float value, float x)
{
    float v = value;
    for (I32 i = 0; i < g_163a198[screen]; i++)
        v = g_1637d80[screen][i].vf_08(v, x);
    for (I32 i = 0; i < g_163a1a0[screen]; i++)
        v = g_1637be0[screen][i].vf_08(v, x);
    for (I32 i = 0; i < g_163a1a8[screen]; i++)
        v = g_1637f10[screen][i].vf_08(v, x);
    return Unk_ApplyCameraAdditives() ? v : value;
}

// @func 0x007507a0
void sub_07507a0(I32 screen, Unk_Vec2f v, float a, float b)
{
    g_1639e60[screen].sub_0738e60(v, a, b);
}

// ---------------------------------------------------------------------------
// Unk_14d9d60: procedural shake.
// ---------------------------------------------------------------------------

// @func 0x007507c0
// Rotation noise: three sines of the elapsed time (random phases) scaled by amplitude times
// the decay curve g_153be28 of the normalised time, applied as yaw (Y), pitch (X) and roll (Z)
// in degrees; the result is slerped in by `blend`.
Locator Unk_14d9d60::vf_00(const Locator& loc, float blend)
{
    float elapsed = (float)(Unk_Now() - m_startTime) / 300.0f;
    float t = elapsed / ((float)m_duration / 300.0f);
    float theta = elapsed * m_freq * 3.14159265f;
    float curve = t * t * t * g_153be28[0] + t * t * g_153be28[1] + t * g_153be28[2] + g_153be28[3];
    float amp = curve * m_amplitude;
    __m128 rot = loc.m_rot.m;
    float s1 = _FSin(theta * 3.75f + 4.71238898f + m_phase[0], 0) * amp;
    float s2 = _FSin(theta * 3.75f + 0.392699093f + m_phase[1], 0) * amp;
    float s3 = _FSin(theta * 2.0f + 3.14159265f + m_phase[2], 0) * amp;

    const float kDegToRad = 0.0174532924f;
    __m128 q = UnkQ_Mul(rot, Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                                                        s3 * 0.5f * kDegToRad * 0.5f));
    q = UnkQ_Mul(q, Unk_QuatFromAxisHalfAngle(_mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f),
                                              0.5f * s2 * kDegToRad * 0.5f));
    q = UnkQ_Mul(q, Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f),
                                              s1 * 0.25f * kDegToRad * 0.5f));
    q = UnkV_NormalizeOr(q, UnkV_Dot4(q, q), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));

    __m128 b = _mm_set1_ps(blend);
    __m128 pos = loc.m_pos.m;
    Locator out;
    out.m_pos = Unk_Vec4(_mm_add_ps(pos, _mm_mul_ps(b, _mm_sub_ps(pos, pos))));   // lerp of pos to itself [V]
    out.m_rot = sub_0cd19b0(loc.m_rot, Unk_Vec4(q), Unk_Vec4(b));
    return out;
}

// @func 0x00750d10
float Unk_14d9d60::vf_08(const float& value, float x)
{
    (void)x;
    return value;
}

// @func 0x00750d20
bool Unk_14d9d60::vf_10()
{
    const I32 duration = m_duration;   // Q14: loaded first (keeps the two dword loads separate)
    return Unk_Now() - m_startTime >= duration;
}

// @func 0x00750d40
void Unk_14d9d60::vf_18()
{
}

// @func 0x00750d50
bool Unk_14d9d60::vf_20()
{
    return false;
}

// @func 0x00750d60
void Unk_14d9d60::vf_28(Unk_ProcessFrames duration, float freq, float amplitude)
{
    m_freq = freq;
    m_amplitude = amplitude;
    m_duration = duration.m_value;
    m_startTime = Unk_Now();
    m_phase[0] = sub_0c6f700() * 6.28318548f + 0.0f;
    m_phase[1] = sub_0c6f700() * 6.28318548f + 0.0f;
    m_phase[2] = sub_0c6f700() * 6.28318548f + 0.0f;
}

// ---------------------------------------------------------------------------
// Unk_14d9da0: animated additive.
// ---------------------------------------------------------------------------

// @func 0x00750df0
// Target = loc * (pose at the current phase relative to the phase-0 pose).  m_value follows
// m_target with a critically damped spring (omega 100); the blend moves toward
// value * fade-in * fade-out * max(field_48, blend) at m_target per fade-in time.
Locator Unk_14d9da0::vf_00(const Locator& loc, float blend)
{
    Locator a = sub_07515d0();
    Locator b = sub_07518f0();
    __m128 relPos = UnkQ_InvRotate(b.m_rot.m, _mm_sub_ps(a.m_pos.m, b.m_pos.m));
    __m128 relRot = UnkQ_Mul(UnkQ_Conj(b.m_rot.m), a.m_rot.m);
    __m128 lpos = loc.m_pos.m;
    __m128 lrot = loc.m_rot.m;
    __m128 tgtPos = _mm_add_ps(lpos, UnkQ_Rotate(lrot, relPos));
    __m128 tgtRot = UnkQ_Mul(lrot, relRot);

    float dt = GetProcessDeltaTime();
    float target = m_target;
    float x = dt * 100.0f;
    float k = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    float change = m_value - target;
    float temp = (m_vel + change * 100.0f) * dt;
    m_vel = (m_vel - temp * 100.0f) * k;
    float value = target + (change + temp) * k;
    m_value = value;

    float fadeOut = 1.0f;
    if (m_fadeOut > 0)
        fadeOut = ((float)(m_endTime - Unk_Now()) / 300.0f) / ((float)m_fadeOut / 300.0f);
    float fadeIn = 1.0f;
    if (m_fadeIn > 0)
        fadeIn = ((float)(Unk_Now() - m_startTime) / 300.0f) / ((float)m_fadeIn / 300.0f);
    float fade = Unk_Clamp01(fadeOut) * Unk_Clamp01(fadeIn);
    float scale = field_48 > blend ? field_48 : blend;
    float desired = scale * (value * fade);

    if (m_fadeIn > 0) {
        float rate = target / ((float)m_fadeIn / 300.0f);
        float step = GetProcessDeltaTime() * rate;
        step = step > 0.0f ? step : 0.0f;
        float cur = m_blend;
        float diff = desired - cur;
        if (diff < 0.0f)
            diff = diff > -step ? diff : -step;
        else
            diff = diff < step ? diff : step;
        desired = cur + diff;
    }
    m_blend = desired;

    if (g_1524d10[0x18]) {
        sub_0c84610(4);
        sub_0c84640("CameraAdditive: %s anim: %s  phase: %1.2f blend: %1.2f target: %1.2f\n", "", "",
                    (double)m_phase, (double)m_blend, (double)m_target);
    }

    __m128 w = _mm_set1_ps(m_blend);
    Locator out;
    out.m_pos = Unk_Vec4(_mm_add_ps(lpos, _mm_mul_ps(w, _mm_sub_ps(tgtPos, lpos))));
    Unk_Vec4 r = sub_0cd19b0(loc.m_rot, Unk_Vec4(tgtRot), Unk_Vec4(w));
    out.m_rot = Unk_Vec4(Unk_QuatNormalize(r.m));
    return out;
}

// @func 0x00751340
float Unk_14d9da0::vf_08(const float& value, float x)
{
    (void)x;
    return value;
}

// @func 0x00751350
// Finished: animation missing, end time passed, or a non-looping animation at phase 1.
bool Unk_14d9da0::vf_10()
{
    if (sub_09d7100(field_14, field_18, m_animId, 1) == NULL) {
        sub_0bedd70("CameraShake: Missing animation '%s'\n", "");
        return true;
    }
    if (Unk_Now() > m_endTime)
        return true;
    Unk_9f99e0_Entry* pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    if (pAnim != NULL && Unk_AnimEntryLoops(pAnim))
        return false;
    return m_phase == 1.0f;
}

// @func 0x007513e0
void Unk_14d9da0::vf_18()
{
    sub_0751c00();
}

// @func 0x007513f0
bool Unk_14d9da0::vf_20()
{
    return field_4c;
}

// @func 0x00751400
// Name: assert function name 'Init' [string-evidence].  The animation comes from art group
// 0xb6fe5bb2; a non-looping animation ends 3000000 ticks after the fade.
void Unk_14d9da0::Init(StringId32 id, StringId32 nameId, StringId32 animId, Unk_ProcessFrames fade,
                       Unk_ProcessFrames hold, float target, float f48, float speed, bool b4c, bool b28)
{
    field_4c = b4c;
    field_48 = f48;
    m_id = id;
    m_animId = animId;
    field_28 = b28;
    m_nameId = nameId;
    m_fadeIn = fade.m_value;
    m_startTime = Unk_Now();
    m_phase = 0.0f;
    m_speed = speed;
    m_fadeOut = fade.m_value;
    void* pArtGroup = sub_0a583f0(Unk_PackageMgrPtr(), 0xb6fe5bb2, NULL);
    RECON_ASSERT(pArtGroup, "artGroup", CAMERA_SHAKE_FILE, "Init", 0x10d);
    const U8* pItem = Unk_ArtGroupItem(pArtGroup);
    field_14 = *(const U32*)(pItem + 0x50);
    field_18 = *(const U32*)(*(const U8* const*)(pItem + 0x28) + 4);
    m_blend = 0.0f;
    Unk_9f99e0_Entry* pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    if (pAnim != NULL && Unk_AnimEntryLoops(pAnim))
        m_endTime = fade.m_value + Unk_Now() + hold.m_value;
    else
        m_endTime = Unk_Now() + fade.m_value + 3000000;
    m_target = target;
    m_vel = 0.0f;
    if (sub_09d7100(field_14, field_18, m_animId, 1) == NULL) {
        sub_0c84610(6);
        sub_0c84a70("Missing additive camera animation %s\n", "");
    }
}

// @func 0x00751590
void Unk_14d9da0::vf_30(float phase)
{
    m_phase = phase;
}

// @func 0x007515a0
// Fades out within `fade` ticks unless the entry already ends earlier.
void Unk_14d9da0::vf_38(Unk_ProcessFrames fade)
{
    I32 end = Unk_Now() + fade.m_value;
    if (end < m_endTime) {
        m_fadeOut = fade.m_value;
        m_endTime = end;
    }
}

// @func 0x007515d0
// Locator of channel 0x306c3455 at m_phase, composed with channel 0x76655cc5 when present,
// negated and turned half a turn about Y.  Identity when the animation is missing or the
// channel cannot be evaluated.
Locator Unk_14d9da0::sub_07515d0() const
{
    Locator out(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    float phase = m_phase;
    Unk_9f99e0_Entry* pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    Unk_AnimJointSqt sqt;
    if (pAnim == NULL) {
        // Dead stores kept by the compiler: identity joint. [V 0x751790]
        sqt.m_scale = Unk_Vec4(_mm_set1_ps(1.0f));
        sqt.m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sqt.m_trans = Unk_Vec4(_mm_setzero_ps());
        return out;
    }
    Unk_AnimChannelRequest req;
    req.m_pAnim = pAnim;
    req.m_channel = 0x306c3455;
    req.m_phase = phase;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 1;
    if (!sub_09f3640(0, &req, &sqt))
        return out;
    req.m_channel = 0x76655cc5;
    Unk_AnimJointSqt parent;
    if (sub_09f3640(0, &req, &parent)) {
        __m128 q = parent.m_rot.m;
        sqt.m_trans = Unk_Vec4(_mm_add_ps(UnkQ_Rotate(q, sqt.m_trans.m), parent.m_trans.m));
        sqt.m_rot = Unk_Vec4(Unk_QuatNormalize(UnkQ_Mul(q, sqt.m_rot.m)));
    }
    out.m_pos = Unk_Vec4(_mm_sub_ps(_mm_setzero_ps(), sqt.m_trans.m));
    out.m_rot = Unk_Vec4(UnkQ_Mul(sqt.m_rot.m, Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                                                                       -1.57079637f)));
    return out;
}

// @func 0x007518f0
// Same as sub_07515d0 at phase 0.
Locator Unk_14d9da0::sub_07518f0() const
{
    Locator out(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    Unk_9f99e0_Entry* pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    Unk_AnimJointSqt sqt;
    if (pAnim == NULL) {
        // Dead stores kept by the compiler: identity joint. [V 0x751aa8]
        sqt.m_scale = Unk_Vec4(_mm_set1_ps(1.0f));
        sqt.m_rot = Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sqt.m_trans = Unk_Vec4(_mm_setzero_ps());
        return out;
    }
    Unk_AnimChannelRequest req;
    req.m_pAnim = pAnim;
    req.m_channel = 0x306c3455;
    req.m_phase = 0.0f;
    req.field_18 = 0;
    req.field_20 = 0;
    req.field_21 = 1;
    if (!sub_09f3640(0, &req, &sqt))
        return out;
    req.m_channel = 0x76655cc5;
    Unk_AnimJointSqt parent;
    if (sub_09f3640(0, &req, &parent)) {
        __m128 q = parent.m_rot.m;
        sqt.m_trans = Unk_Vec4(_mm_add_ps(UnkQ_Rotate(q, sqt.m_trans.m), parent.m_trans.m));
        sqt.m_rot = Unk_Vec4(Unk_QuatNormalize(UnkQ_Mul(q, sqt.m_rot.m)));
    }
    out.m_pos = Unk_Vec4(_mm_sub_ps(_mm_setzero_ps(), sqt.m_trans.m));
    out.m_rot = Unk_Vec4(UnkQ_Mul(sqt.m_rot.m, Unk_QuatFromAxisHalfAngle(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
                                                                       -1.57079637f)));
    return out;
}

// @func 0x00751c00
// Advances the phase by dt * clip rate (clip +0x1c * +0x24) * m_speed; wraps looping
// animations, clamps the others to 1.
void Unk_14d9da0::sub_0751c00()
{
    Unk_9f99e0_Entry* pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    if (pAnim == NULL)
        return;
    float rate = pAnim->field_28->field_1c * pAnim->field_28->field_24 * m_speed;
    m_phase = GetProcessDeltaTime() * rate + m_phase;
    pAnim = sub_09d7100(field_14, field_18, m_animId, 1);
    const bool loops = pAnim != NULL && Unk_AnimEntryLoops(pAnim);
    const float phase = m_phase;
    m_phase = loops ? fmodf(phase, 1.0f) : (1.0f < phase ? 1.0f : phase);
}
