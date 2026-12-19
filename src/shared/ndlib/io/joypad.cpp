// joypad.cpp
//
// TU 1170, 63 functions, 0x00a43f90 .. 0x00a47c7d.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/joypad.cpp
//
// What it is: the platform-independent joypad (Unk_Joypad, one per port) plus
// small mouse, keyboard and jog/shuttle helpers.
//  * Update (sub_0a46570) turns the Unk_PadState written by joypad-ps4.cpp into
//    engine button bits (with derived stick/trigger/touch-swipe bits),
//    pressed / released masks, per-button press times (clock seconds) and a
//    smoothed gravity vector from the accelerometer.
//  * Commands: a DC map (symbol m_mapId, default 0x75b553ff, plus a global map
//    0x28bf528a) gives Unk_JoypadCommand records; sub_0a44b40 tests one
//    (stick, buttons, attachment, sub-commands) and honours disable lists
//    (DisableCommands, priority 0 = script, 1 = code), timed disables and
//    commands that disable others.
//  * Settings (TU 1377) back the disable list modes and the suspend flag.
//
// Names from strings: DisableCommands (lead).  Everything else sub_/g_.
#include <math.h>
#include <stdio.h>
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"
#include "unk/process.h"        // Clock, GetProcessDeltaTime
#include "unk/script.h"         // LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/startup.h"        // g_1524a70, g_17152a4, g_17152a5
#include "unk/state-script.h"   // Unk_ScriptPointer, sub_002e8f0
#include "unk/ndlib-util.h"     // StringToStringId

// @func 0x00a43f90 sym=_ZL11sub_0a43f90PcmPKcz
// @func 0x00a44050 sym=_ZL11sub_0a44050PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a43f90, sub_0a44050)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/joypad.cpp";

static_assert(offsetof(Unk_Joypad, m_pressed) == 0xd0, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_pressTime) == 0x10c, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_attachments) == 0x178, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_disable) == 0x184, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_timed) == 0x23c, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_map) == 0x2f0, "Unk_Joypad layout");
static_assert(offsetof(Unk_Joypad, m_suspended) == 0x300, "Unk_Joypad layout");
static_assert(sizeof(Unk_JoypadDisableList) == 0x5c, "Unk_JoypadDisableList size");
static_assert(offsetof(Unk_JoypadCommand, m_sub) == 0x30, "Unk_JoypadCommand layout");
static_assert(offsetof(Unk_JogShuttle, field_60) == 0x60, "Unk_JogShuttle layout");
static_assert(offsetof(Unk_Mouse, m_moved) == 0x28, "Unk_Mouse layout");
static_assert(offsetof(Unk_Keyboard, m_opened) == 0x90, "Unk_Keyboard layout");

enum {
    kDefaultCommandMap = 0x75b553ff,   // symbol id (string UNRESOLVED)
    kGlobalCommandMap  = 0x28bf528a,   // symbol id (string UNRESOLVED)
    kSuspendSetting    = 0x35b0e776,   // setting name id (string UNRESOLVED)
    kNumTimedButtons   = 22,
};

// .data / .bss
float          g_1525230 = 1.0f;        // .data: mouse cursor speed (pixels per count)
uint8_t        g_1742fa0;               // .bss: when set, Update skips the attachments (INFERRED debug switch)
// @func 0x00a47c50 sym=_GLOBAL__sub_I_joypad.cpp
// The TU's static initialiser: runs the Unk_StickCalib constructor ({0, 0, 1}) for
// every element of g_1742fb0 (three 32-byte copies from .rodata 0x1161060 in the
// original).
Unk_StickCalib g_1742fb0[2][4];         // .bss: per port, per raw axis 0..3; built by 0xa47c50

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Inita47c50
{
    Unk_Inita47c50() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;
// UNRESOLVED: sub_0a44670 reads g_1742fb0 through the pointer at 0x1513008
// (.data.rel.ro); sub_0a447e0 writes it directly.  Read directly here.

// Clock idx of the frame block: Clock array at +0x48 (idx 1 = field_90).
static inline const Clock *Unk_GetClock(int32_t idx)
{
    return reinterpret_cast<const Clock *>(reinterpret_cast<const uint8_t *>(g_1524a70.field_18) + 0x48) + idx;
}
static inline float Unk_ClockNow(int32_t idx)      { return (float)Unk_GetClock(idx)->m_frame / 300.0f; }
// INFERRED: file-local view of the same block as a Clock array at +0x48 (Unk_1524a70_18 lays the
// clocks out as separate fields).  Q14: the auto-repeat tests (0xa47160, 0xa47960) index the array
// through this view, which keeps the +0x48 in the load displacement [V 0xa471d6, 0xa47a5b].
struct Unk_ClockArrayView { U8 pad_00[0x48]; Clock m_clocks[1]; };
static inline float Unk_ClockPrevNow(int32_t idx)
{
    return (float)reinterpret_cast<const Unk_ClockArrayView *>(g_1524a70.field_18)->m_clocks[idx].field_2c / 300.0f;
}
static inline const uint8_t *Unk_Game()            { return reinterpret_cast<const uint8_t *>(g_1524a70.field_00); }

// Index of a single-bit mask (bits 0..21), or -1.  Inlined in the original.
static inline int Unk_ExactButtonIndex(uint64_t mask)
{
    for (int i = 0; i < kNumTimedButtons; i++)
        if (mask == (1ull << i))
            return i;
    return -1;
}

// SafeNormalize of a 4-vector, (0, -1, 0, -1) when too short.  INFERRED: the
// original uses rsqrtps with two Newton steps and an FLT_MIN / 1e-5 test.
static inline void Unk_SafeNormalize4(float v[4])
{
    float l2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
    float r = 1.0f / sqrtf(l2);
    float n[4] = { v[0] * r, v[1] * r, v[2] * r, v[3] * r };
    float len = l2 * r;
    if (!(l2 >= 1.17549435e-38f))
        len = 0.0f;
    if (len < 1e-5f) {
        n[0] = 0.0f; n[1] = -1.0f; n[2] = 0.0f; n[3] = -1.0f;
    }
    v[0] = n[0]; v[1] = n[1]; v[2] = n[2]; v[3] = n[3];
}

static inline void Unk_RefreshMaps(Unk_Joypad *pad)
{
    pad->m_map = static_cast<void **>(LookupPointerOrDefault(pad->m_mapId, NULL));
    void **def = NULL;
    if (pad->m_mapId != kDefaultCommandMap)
        def = static_cast<void **>(LookupPointerOrDefault(kDefaultCommandMap, NULL));
    pad->m_defaultMap = def;
}

// @func 0x00a44170
// Reset (sub_0a44230) plus the cached command maps.
void sub_0a44170(Unk_Joypad *pad)
{
    sub_0a44230(pad);
    pad->m_map = NULL;
    pad->m_defaultMap = NULL;
}

// @func 0x00a44230
// Clears inputs, press times, timed disables; gravity back to (0, -1, 0).
void sub_0a44230(Unk_Joypad *pad)
{
    for (int i = 0; i < kNumTimedButtons; i++)
        pad->m_pressTime[i] = 0.0f;
    pad->m_disabled = 0;
    pad->m_left[0] = pad->m_left[1] = 0.0f;
    pad->m_right[0] = pad->m_right[1] = 0.0f;
    pad->m_pressed = pad->m_released = pad->m_buttons = pad->m_prevButtons = 0;
    pad->field_94[0] = 1.0f; pad->field_94[1] = 0.0f; pad->field_94[2] = 1.0f; pad->field_94[3] = 0.0f;
    pad->field_a4 = 0.0f;
    pad->field_a8 = 0.0f;
    pad->m_accel[0] = 0.0f; pad->m_accel[1] = -1.0f; pad->m_accel[2] = 0.0f;
    pad->m_accelSmooth[0] = 0.0f; pad->m_accelSmooth[1] = -1.0f; pad->m_accelSmooth[2] = 0.0f;
    pad->field_ac = 0.0f;
    for (int i = 0; i < kNumTimedButtons; i++) {
        pad->m_timed[i].m_id = 0;
        pad->m_timed[i].m_until = 0;
    }
    pad->m_accelVel[0] = pad->m_accelVel[1] = pad->m_accelVel[2] = 0.0f;
    // The final vector store ends at +0x43. field_44 is preserved.
}

// @func 0x00a442e0
// Init: port, clock, attachments (TU 369), disable list settings, maps, the
// suspend setting.
void sub_0a442e0(Unk_Joypad *pad, uint8_t port, int32_t clockIndex)
{
    pad->m_port = port;
    pad->m_clockIndex = clockIndex;
    sub_02ef510(&pad->m_attachments, &pad->m_numAttachments);
    pad->m_blocked = 0;
    sub_0a44230(pad);
    for (int d = 0; d < 2; d++) {
        int32_t zero = 0;
        sub_0bcba40(&pad->m_disable[d].m_mode, &zero);
        pad->m_disable[d].m_mode = 0;
        for (int i = 0; i < kNumTimedButtons; i++)
            pad->m_disable[d].m_ids[i] = 0;
    }
    pad->m_mapId = kDefaultCommandMap;
    Unk_RefreshMaps(pad);
    pad->m_suspended = 0;
    uint8_t no = 0;
    sub_0bcb980(&pad->m_suspended, &no);
    for (int i = 0; i < kNumTimedButtons; i++) {
        pad->m_timed[i].m_id = 0;
        pad->m_timed[i].m_until = 0;
    }
}

// @func 0x00a444d0
void sub_0a444d0(Unk_JoypadDisableList *list)
{
    int32_t zero = 0;
    sub_0bcba40(&list->m_mode, &zero);
    list->m_mode = 0;
    for (int i = 0; i < kNumTimedButtons; i++)
        list->m_ids[i] = 0;
}

// @func 0x00a44510
// Selects the command map symbol.
void sub_0a44510(Unk_Joypad *pad, uint32_t mapId)
{
    if (pad->m_mapId != mapId) {
        pad->m_mapId = mapId;
        Unk_RefreshMaps(pad);
    }
}

// @func 0x00a44570
void sub_0a44570(Unk_Joypad *pad)
{
    for (int i = 0; i < kNumTimedButtons; i++) {
        pad->m_timed[i].m_id = 0;
        pad->m_timed[i].m_until = 0;
    }
}

// @func 0x00a445b0
void sub_0a445b0(Unk_Joypad *pad)
{
    Unk_RefreshMaps(pad);
}

// @func 0x00a44600
// Re-selects mapId when it is the current map (forces a fresh lookup).
void sub_0a44600(Unk_Joypad *pad, uint32_t mapId)
{
    if (pad->m_mapId == mapId) {
        pad->m_mapId = 0;
        if (mapId != 0) {
            pad->m_mapId = mapId;
            Unk_RefreshMaps(pad);
        }
    }
}

// @func 0x00a44670
// Calibrated raw axis 0..3 in [-1, 1].
float sub_0a44670(const Unk_Joypad *pad, uint32_t axis)
{
    const Unk_StickCalib &c = g_1742fb0[pad->m_port][axis];
    float v = pad->m_raw[axis] - c.m_center;
    float deadZone = c.m_deadZone;
    float scale = c.m_scale;
    if (v > 0.0f) {
        float m = v - deadZone;
        m = (0.0f > m) ? 0.0f : m;
        float r = scale * m;
        return (1.0f < r) ? 1.0f : r;
    }
    float m = v + deadZone;
    m = (0.0f < m) ? 0.0f : m;
    float r = scale * m;
    return (-1.0f > r) ? -1.0f : r;
}

static inline void Unk_CalibrateAxis(Unk_StickCalib *out, const float *raw, float deadZone)
{
    out->m_center = *raw;
    out->m_deadZone = deadZone;
    float range = 0.95f - fabsf(out->m_center) - out->m_deadZone;
    if (range <= 0.0f) {    // a NaN range keeps the centre (jb at 0xa44716)
        range = 0.95f - out->m_deadZone;
        out->m_center = 0.0f;
    }
    out->m_scale = 1.0f / range;
}

static inline void Unk_Calibrate(Unk_StickCalib *out, const float *raw, float deadZone)
{
    float dz = (deadZone > 0.0f) ? deadZone : 0.0f;
    dz = (dz < 0.75f) ? dz : 0.75f;
    Unk_CalibrateAxis(&out[0], &raw[0], dz);
    Unk_CalibrateAxis(&out[1], &raw[1], dz);
    Unk_CalibrateAxis(&out[2], &raw[2], dz);
    Unk_CalibrateAxis(&out[3], &raw[3], dz);
}

// @func 0x00a446e0
// Builds 4 axis calibrations from rest values (no callers).
void sub_0a446e0(Unk_StickCalib *out, const float *raw, float deadZone)
{
    Unk_Calibrate(out, raw, deadZone);
}

// @func 0x00a447e0
// Calibrates this port from the current raw axes (no callers).
void sub_0a447e0(const Unk_Joypad *pad, float deadZone)
{
    Unk_Calibrate(g_1742fb0[pad->m_port], pad->m_raw, deadZone);
}

// @func 0x00a44910
// Any input: buttons, any non-zero analog value, or a stick beyond 0.2.
// Quirk kept: the first four 0.2 tests read m_analog[0..3] again (already 0 there).
bool sub_0a44910(const Unk_Joypad *pad)
{
    if (pad->m_buttons != 0)
        return true;
    for (int i = 0; i < 8; i++)
        if (pad->m_analog[i] != 0.0f)
            return true;
    for (int i = 0; i < 4; i++)
        if (fabsf(pad->m_analog[i]) > 0.2f)
            return true;
    if (fabsf(pad->m_left[0]) > 0.2f || fabsf(pad->m_left[1]) > 0.2f || fabsf(pad->m_right[0]) > 0.2f)
        return true;
    return fabsf(pad->m_right[1]) > 0.2f;
}

// @func 0x00a44aa0
// Suspend flag: priority 0 sets the default; otherwise a 30-frame timed setting,
// or the setting is removed when the pad clock is not 1 and field_90 is paused.
void sub_0a44aa0(Unk_Joypad *pad, bool value, uint32_t priority)
{
    if (priority == 0) {
        sub_0bcb980(&pad->m_suspended, (const uint8_t *)&value);
        return;
    }
    if (pad->m_clockIndex != 1 && g_1524a70.field_18->field_90.m_deltaTime == 0.0f) {
        sub_0bcb200(kSuspendSetting, &pad->m_suspended);
        return;
    }
    int32_t duration = 0x1e;
    sub_0bca420(kSuspendSetting, &pad->m_suspended, (const uint8_t *)&value, priority, &duration, 1.0f);
}

// Body of sub_0a457c0; the original inlines it in both stick tests with the range [0.2, 1].
static inline void Unk_ScaledStick(const Unk_Joypad *pad, Unk_JoypadVec2 *out, int32_t stick, float deadZone, float maxValue)
{
    const float *sticks[2] = { pad->m_left, pad->m_right };
    const Unk_JoypadVec2 *v = (const Unk_JoypadVec2 *)sticks[stick];
    float len = sqrtf(v->x * v->x + v->y * v->y);
    *out = *v;
    float thr = (0.1f > deadZone) ? 0.1f : deadZone;
    if (len > thr) {
        float r = 1.0f / sqrtf(out->x * out->x + out->y * out->y);
        out->x = out->x * r;
        out->y = out->y * r;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
    }
    float t = (len - deadZone) / (maxValue - deadZone);
    t = (t > 0.0f) ? t : 0.0f;
    t = (t < 1.0f) ? t : 1.0f;
    t = t + (1.0f - t) * 0.0f;    // INFERRED: an inlined lerp with a zero start
    out->x = t * out->x;
    out->y = t * out->y;
}

static inline bool Unk_StickTest(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd)
{
    Unk_JoypadVec2 o;
    Unk_ScaledStick(pad, &o, cmd->m_stick, 0.2f, 1.0f);
    float xx = o.x * o.x;
    return o.y * o.y + xx > cmd->m_stickThreshold * cmd->m_stickThreshold;
}

static inline Unk_JoypadAttachment *Unk_FindAttachment(const Unk_Joypad *pad, uint32_t id)
{
    if (pad->m_attachments == NULL)
        return NULL;
    for (uint32_t i = 0; i < pad->m_numAttachments; i++) {
        Unk_JoypadAttachment *a = pad->m_attachments[i];
        if (a && a->vf_20() == id)
            return pad->m_attachments[i];
    }
    return NULL;
}

static inline bool Unk_AttachmentTest(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd)
{
    Unk_JoypadAttachment *a = Unk_FindAttachment(pad, cmd->m_attachmentId);
    if (a == NULL)
        return false;
    float now = Unk_ClockNow(pad->m_clockIndex);
    float elapsed = now - a->vf_18();
    return cmd->m_attachmentTime > elapsed;
}

// @func 0x00a44b40
// Command active (also $script::joypad-command-active?).  Every configured
// test (stick, buttons, attachment) must pass when m_all; else any of them, or
// the sub-commands (all / any).  Unless ignoreDisable, a disabled command is
// reported inactive.
bool sub_0a44b40(Unk_Joypad *pad, uint32_t cmdId, bool ignoreDisable)
{
    const Unk_JoypadCommand *cmd = sub_0a44e30(pad, cmdId);
    if (cmd == NULL)
        return false;

    bool stickOk = false;
    if (cmd->m_stick != -1) {
        stickOk = Unk_StickTest(pad, cmd);
        if (!stickOk && cmd->m_all)
            return false;
    }
    bool buttonsOk = false;
    if (cmd->m_buttons) {
        buttonsOk = sub_0a44fe0(pad, cmd);
        if (!buttonsOk && cmd->m_all)
            return false;
    }
    bool attachOk = false;
    if (cmd->m_attachmentId != 0) {
        attachOk = Unk_AttachmentTest(pad, cmd);
        if (!attachOk && cmd->m_all)
            return false;
    }

    const Unk_JoypadIdList *sub = cmd->m_sub;
    bool active = false;
    if (sub) {
        if (cmd->m_allSub) {
            for (int i = 0; i < cmd->m_sub->m_count; i++)
                if (!sub_0a44b40(pad, cmd->m_sub->m_ids[i], false))
                    return false;
            active = true;
        } else {
            for (int i = 0; i < cmd->m_sub->m_count; i++) {
                if (sub_0a44b40(pad, cmd->m_sub->m_ids[i], false)) {
                    active = true;
                    break;
                }
            }
        }
    }
    if (!active && !(stickOk | buttonsOk | attachOk))
        return false;
    if (ignoreDisable)
        return true;
    return !sub_0a456c0(pad, cmdId);
}

// The global command map pointer: a ScriptPointer constructed in place (the
// constructor calls reset).  INFERRED helper type.
struct Unk_JoypadGlobalMapPtr : Unk_ScriptPointer {
    explicit Unk_JoypadGlobalMapPtr(StringId32 id)
    {
        m_ptr = NULL;
        m_loadCount = -1;
        m_id = id;
        m_pInfo = NULL;
        sub_002e8f0(this);
    }
};

// @func 0x00a44e30
// Command lookup: the global map (only while game field +0x2f48 is 0), then the
// selected map, then the default map.
const Unk_JoypadCommand *sub_0a44e30(Unk_Joypad *pad, uint32_t cmdId)
{
    uint64_t found;
    if (*reinterpret_cast<const int32_t *>(Unk_Game() + 0x2f48) == 0) {
        static Unk_JoypadGlobalMapPtr s_globalMap(kGlobalCommandMap);   // 0x1743010, guard 0x1743028
        found = sub_0bc4820(*static_cast<const Unk_DcMap *const *>(sub_00fad40(&s_globalMap)), cmdId);
        if (found)
            return reinterpret_cast<const Unk_JoypadCommand *>(found);
    }
    if (pad->m_map && *pad->m_map) {
        found = sub_0bc4820(static_cast<const Unk_DcMap *>(*pad->m_map), cmdId);
        if (found)
            return reinterpret_cast<const Unk_JoypadCommand *>(found);
    }
    if (pad->m_defaultMap && *pad->m_defaultMap) {
        found = sub_0bc4820(static_cast<const Unk_DcMap *>(*pad->m_defaultMap), cmdId);
        if (found)
            return reinterpret_cast<const Unk_JoypadCommand *>(found);
    }
    return NULL;
}

// @func 0x00a44f20
// Stick test of a command (no callers; inlined in sub_0a44b40).
bool sub_0a44f20(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd)
{
    return Unk_StickTest(pad, cmd);
}

// @func 0x00a44fe0
// Button test of a command.  Button sets are cut to 32 bits and exclude
// m_disabled; with game option (field_20 +0x1a) one button is masked out.
bool sub_0a44fe0(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd)
{
    uint64_t disabled = pad->m_disabled;
    uint32_t pressed = (uint32_t)(pad->m_pressed & ~disabled);
    uint32_t released = (uint32_t)(pad->m_released & ~disabled);
    uint32_t current = (uint32_t)(pad->m_buttons & ~disabled);
    if (reinterpret_cast<const uint8_t *>(g_1524a70.field_20)[0x1a]) {
        uint64_t m;
        if (Unk_Game()[0x2e83])
            m = ~8ull;
        else if (Unk_Game()[0x2e84])
            m = ~0x200ull;
        else
            m = ~0x800ull;
        pressed &= (uint32_t)m;
        released &= (uint32_t)m;
        current &= (uint32_t)m;
    }

    const Unk_JoypadButtonReqList *list = cmd->m_buttons;
    if (list->m_count <= 0)
        return cmd->m_allButtons != 0;
    float now = Unk_ClockNow(pad->m_clockIndex);
    for (int i = 0; i < list->m_count; i++) {
        const Unk_JoypadButtonReq &r = list->m_items[i];
        uint64_t mask = r.m_mask;
        bool ok;
        switch (r.m_type) {
        case 1:   // not held
            ok = (mask & current) == 0;
            break;
        case 2: { // held (for at least m_time)
            if (!(current & mask)) { ok = false; break; }
            if (!(r.m_time > 0.0f)) { ok = true; break; }
            int idx = Unk_ExactButtonIndex(mask);
            ok = (idx < 0) ? true : (r.m_time <= now - pad->m_pressTime[idx]);
            break;
        }
        case 4: { // pressed (or pressed within m_time)
            if (pressed & mask) { ok = true; break; }
            ok = false;
            if (r.m_time > 0.0f && !(disabled & mask)) {
                int idx = Unk_ExactButtonIndex(mask);
                if (idx >= 0 && !(r.m_time < now - pad->m_pressTime[idx]))
                    ok = true;
            }
            break;
        }
        case 8: { // released (after at most m_time)
            if (!(released & mask)) { ok = false; break; }
            if (!(r.m_time > 0.0f)) { ok = true; break; }
            int idx = Unk_ExactButtonIndex(mask);
            ok = (idx < 0) ? true : (now - pad->m_pressTime[idx] <= r.m_time);
            break;
        }
        default:
            ok = false;
            break;
        }
        if (ok) {
            if (!cmd->m_allButtons)
                return true;
        } else if (cmd->m_allButtons) {
            return false;
        }
    }
    return cmd->m_allButtons != 0;
}

// @func 0x00a455d0
// Attachment test of a command (no callers; inlined in sub_0a44b40).
bool sub_0a455d0(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd)
{
    return Unk_AttachmentTest(pad, cmd);
}

// @func 0x00a456c0
// Command disabled: by either disable list, by an unexpired timed disable, or
// because one of its field_28 commands is active.
bool sub_0a456c0(Unk_Joypad *pad, uint32_t cmdId)
{
    if (sub_0a461f0(&pad->m_disable[0], cmdId))
        return true;
    if (sub_0a461f0(&pad->m_disable[1], cmdId))
        return true;
    for (int i = 0; i < kNumTimedButtons; i++)
        if (pad->m_timed[i].m_id == cmdId && !sub_0a750e0(&pad->m_timed[i].m_until))
            return true;
    const Unk_JoypadCommand *cmd = sub_0a44e30(pad, cmdId);
    if (cmd == NULL || cmd->field_28 == NULL)
        return false;
    for (int i = 0; i < cmd->field_28->m_count; i++)
        if (sub_0a44b40(pad, cmd->field_28->m_ids[i], false))
            return true;
    return false;
}

// @func 0x00a457c0
// Stick `stick` scaled from [deadZone, maxValue] to [0, 1] along its direction
// (zero below max(0.1, deadZone)).  Used by joypad-stick-pressed-towards?.
void sub_0a457c0(const Unk_Joypad *pad, Unk_JoypadVec2 *out, int32_t stick, float deadZone, float maxValue)
{
    Unk_ScaledStick(pad, out, stick, deadZone, maxValue);
}

// @func 0x00a458a0
Unk_JoypadAttachment *sub_0a458a0(const Unk_Joypad *pad, uint32_t id)
{
    return Unk_FindAttachment(pad, id);
}

// @func 0x00a45930
// joypad-command-clear: the command's buttons are ignored until released.
void sub_0a45930(Unk_Joypad *pad, uint32_t cmdId)
{
    const Unk_JoypadCommand *cmd = sub_0a44e30(pad, cmdId);
    if (cmd == NULL || cmd->m_buttons == NULL)
        return;
    const Unk_JoypadButtonReqList *list = cmd->m_buttons;
    if (list->m_count <= 0)
        return;
    uint64_t m = pad->m_disabled;
    for (int i = 0; i < list->m_count; i++)
        m |= list->m_items[i].m_mask;
    pad->m_disabled = m;
}

// @func 0x00a45be0
// Undo sub_0a45930: held buttons of the command get a fresh press time.
void sub_0a45be0(Unk_Joypad *pad, uint32_t cmdId)
{
    float frame = (float)Unk_GetClock(pad->m_clockIndex)->m_frame;
    const Unk_JoypadCommand *cmd = sub_0a44e30(pad, cmdId);
    if (cmd == NULL || cmd->m_buttons == NULL)
        return;
    const Unk_JoypadButtonReqList *list = cmd->m_buttons;
    float now = frame / 300.0f;
    for (int i = 0; i < list->m_count; i++) {
        uint64_t m = list->m_items[i].m_mask;
        if ((pad->m_buttons & m) && (pad->m_disabled & m)) {
            uint64_t bit = 1;
            for (int b = 0; b < kNumTimedButtons; b++, bit <<= 1)
                if (bit & m)
                    pad->m_pressTime[b] = now;
        }
        pad->m_disabled &= ~m;
    }
}

// @func 0x00a45cb0
// Clock time of this pad in seconds.
float sub_0a45cb0(const Unk_Joypad *pad)
{
    return Unk_ClockNow(pad->m_clockIndex);
}

// @func 0x00a45ce0
void sub_0a45ce0(Unk_Joypad *pad, uint64_t mask, float time)
{
    uint64_t bit = 1;
    for (int b = 0; b < kNumTimedButtons; b++, bit <<= 1)
        if (mask & bit)
            pad->m_pressTime[b] = time;
}

// @func 0x00a45d10
// Simulates the command: held (2), pressed (4), released (8) bits are set.
void sub_0a45d10(Unk_Joypad *pad, uint32_t cmdId)
{
    const Unk_JoypadCommand *cmd = sub_0a44e30(pad, cmdId);
    if (cmd == NULL || cmd->m_buttons == NULL)
        return;
    const Unk_JoypadButtonReqList *list = cmd->m_buttons;
    for (int i = 0; i < list->m_count; i++) {
        const auto &item = list->m_items[i];
        switch (item.m_type) {
        case 2:
            pad->m_buttons |= item.m_mask;
            // fall through
        case 4:
            pad->m_pressed |= item.m_mask;
            // fall through
        case 8:
            pad->m_released |= item.m_mask;
            break;
        default:
            break;
        }
    }
}

// @func 0x00a45da0
void sub_0a45da0(Unk_Joypad *pad, Unk_JoypadVec2 v)
{
    memcpy(pad->m_left, &v, sizeof(v));   // one 8-byte store [V 0xa45da0]
}

// @func 0x00a45db0
// Name: DisableCommands (lead; assert function name, line 0x1db).  mode 1:
// disable every command but ids; mode 2: disable ids.  A timed setting named
// disable-joypad-<port>-commands-script|code carries the mode.
void DisableCommands(Unk_Joypad *pad, int32_t port, int32_t mode, int32_t priority,
                     const uint32_t *ids, int32_t count)
{
    RECON_ASSERT(priority < 2, "priority < kDisablePriorityCount", s_file, "DisableCommands", 0x1db);
    char name[0x40];   // INFERRED size
    sprintf(name, priority == 0 ? "disable-joypad-%i-commands-script" : "disable-joypad-%i-commands-code", port);
    Unk_JoypadDisableList &list = pad->m_disable[priority];
    int32_t value = mode;
    int32_t duration = 0;
    sub_0bca5c0(StringToStringId(name, true), &list.m_mode, &value, 0x96, &duration, 1.0f);
    for (int i = 0; i < kNumTimedButtons; i++)
        list.m_ids[i] = 0;
    for (int i = 0; i < kNumTimedButtons && i < count; i++)   // bound tested first [V]
        list.m_ids[i] = ids[i];
}

// @func 0x00a45fb0
// DisableCommands for a free-standing list with a given setting name id.
void sub_0a45fb0(Unk_JoypadDisableList *list, uint32_t nameId, int32_t mode,
                 const uint32_t *ids, int32_t count)
{
    int32_t value = mode;
    int32_t duration = 0;
    sub_0bca5c0(nameId, &list->m_mode, &value, 0x96, &duration, 1.0f);
    for (int i = 0; i < kNumTimedButtons; i++)
        list->m_ids[i] = 0;
    for (int i = 0; i < kNumTimedButtons && i < count; i++)   // bound tested first [V]
        list->m_ids[i] = ids[i];
}

// @func 0x00a46110
// joypad-disable-commands-timed: each id gets a slot (its live slot, else the
// last expired one) disabled for `seconds`.
void sub_0a46110(Unk_Joypad *pad, float seconds, int32_t unused, const uint32_t *ids, int32_t count)
{
    (void)unused;
    for (int n = 0; n < count; n++) {
        int slot = -1;
        for (int i = 0; i < kNumTimedButtons; i++) {
            if (pad->m_timed[i].m_id == ids[n] && !sub_0a750e0(&pad->m_timed[i].m_until)) {
                slot = i;
                break;
            }
            if (sub_0a750e0(&pad->m_timed[i].m_until))
                slot = i;
        }
        if (slot >= 0) {
            auto *pTimed = &pad->m_timed[slot];
            pTimed->m_id = ids[n];
            sub_0a75080(&pTimed->m_until, seconds);
        }
    }
}

// @func 0x00a461f0
bool sub_0a461f0(const Unk_JoypadDisableList *list, uint32_t cmdId)
{
    if (list->m_mode == 1) {
        for (int i = 0; i < kNumTimedButtons; i++)
            if (list->m_ids[i] == cmdId)
                return false;
        return true;
    }
    if (list->m_mode == 2) {
        for (int i = 0; i < kNumTimedButtons; i++)
            if (list->m_ids[i] == cmdId)
                return true;
        return false;
    }
    return false;
}

// @func 0x00a46340
void sub_0a46340(void)
{
}

// @func 0x00a46350
// Normalised vector, split into components (w gets y, as in field_94).
void sub_0a46350(const float *v, float *x, float *y, float *z, float *w)
{
    float n[4] = { v[0], v[1], v[2], v[3] };
    Unk_SafeNormalize4(n);
    *x = n[0];
    *y = n[1];
    *z = n[2];
    *w = n[1];
}

// @func 0x00a46430
// value = value * 2^-dt + add (half-life 1 s).
void sub_0a46430(float *value, float add)
{
    *value = expf(GetProcessDeltaTime() * -0.6931472f) * *value + add;
}

// @func 0x00a46470
// (0, y, z, w) normalised with one Newton step: a = z, b = -y.
void sub_0a46470(const float *v, float *a, float *b)
{
    float y = v[1], z = v[2], w = v[3];
    float r = 1.0f / sqrtf(y * y + z * z + w * w);   // INFERRED: rsqrtps + one Newton step
    *a = z * r;
    *b = 0.0f - y * r;
}

// @func 0x00a464e0
void sub_0a464e0(uint64_t *bits)
{
    for (int i = 0; i < 8; i++)
        bits[i] = 0;
}

// @func 0x00a464f0
// Touch swipe: over the newest run of one touch id, sum sign * (pos[j] - pos[last]);
// true when above 10.  (Inlined four times in Update.)
bool sub_0a464f0(const uint8_t *ids, const float *pos, int32_t sign)
{
    int last;
    for (last = 63; last >= 0; last--)
        if (ids[last] != 0)
            break;
    if (last < 0)
        return false;
    float s = (float)sign;
    float ref = pos[last];
    float sum = 0.0f;
    long j = last;
    for (;;) {
        sum += s * (pos[j] - ref);
        if (j <= 0 || ids[j - 1] != ids[last])
            break;
        j--;
    }
    return sum > 10.0f;
}

// @func 0x00a46570
// Update from the platform pad state (PadJob path).  a3 is passed to the
// attachments.
void sub_0a46570(Unk_Joypad *pad, const Unk_PadState *src, int32_t a3)
{
    if (pad->m_suspended) {
        sub_0a44230(pad);
        return;
    }
    const uint8_t *game = Unk_Game();
    float s = game[0x2ece] ? -1.0f : 1.0f;   // INFERRED: an invert-x option
    // x components (even indices) take the sign.
    pad->m_raw[0] = s * src->m_stick[0];
    pad->m_raw[1] = src->m_stick[1];
    pad->m_raw[2] = s * src->m_stick[2];
    pad->m_raw[3] = src->m_stick[3];
    pad->m_raw[4] = s * src->m_stick2[0];
    pad->m_raw[5] = src->m_stick2[1];
    pad->m_raw[6] = s * src->m_stick2[2];
    pad->m_raw[7] = src->m_stick2[3];
    pad->m_accel[0] = s * src->field_20[0];
    pad->m_accel[1] = src->field_20[1];
    pad->m_accel[2] = src->field_20[2];
    pad->field_44 = s * src->field_2c;
    pad->field_58[0] = s * src->field_30[0];
    pad->field_58[1] = s * src->field_30[1];
    pad->field_58[2] = s * src->field_30[2];
    for (int i = 0; i < 4; i++)
        pad->field_70[i] = src->field_40[i];
    pad->m_touchCount = src->m_touchCount;
    pad->m_touchId[0] = src->m_touchId[0];
    pad->m_touchX[0] = src->m_touchX[0];
    pad->m_touchY[0] = src->m_touchY[0];
    pad->m_touchId[1] = src->m_touchId[1];
    pad->m_touchX[1] = src->m_touchX[1];
    pad->m_touchY[1] = src->m_touchY[1];
    pad->m_analog[0] = src->field_4e8[0];
    pad->m_analog[1] = src->field_4e8[1];
    pad->m_analog[2] = src->field_4f0[0];
    pad->m_analog[3] = src->field_4f0[1];
    for (int i = 0; i < 4; i++)
        pad->m_analog[4 + i] = src->field_4f8[i];

    float lx, ly;
    if (*reinterpret_cast<const int32_t *>(game + 0x2f4c) != 0) {   // INFERRED: swap sticks option
        pad->m_right[0] = s * src->m_stick[0];
        pad->m_right[1] = src->m_stick[1];
        pad->m_left[0] = lx = s * src->m_stick[2];
        pad->m_left[1] = ly = src->m_stick[3];
    } else {
        pad->m_left[0] = lx = s * src->m_stick[0];
        pad->m_left[1] = ly = src->m_stick[1];
        pad->m_right[0] = s * src->m_stick[2];
        pad->m_right[1] = src->m_stick[3];
    }

    uint64_t prev = pad->m_buttons;
    pad->m_prevButtons = prev;
    uint64_t raw = src->m_buttons;
    if (game[0x31d0]) {
        if (raw & 0x80) raw |= 0x800000;
        if (raw & 0x20) raw |= 0x1000000;
    } else {
        if (raw & 0x20) raw |= 0x800000;
        if (raw & 0x80) raw |= 0x1000000;
    }
    if (lx < -0.5f)      raw |= 0x40000;
    else if (lx > 0.5f)  raw |= 0x80000;
    if (ly < -0.5f)      raw |= 0x10000;
    else if (ly > 0.5f)  raw |= 0x20000;
    if (src->field_4f0[0] > 0.1f) raw |= 0x100000;
    if (src->field_4f0[1] > 0.1f) raw |= 0x200000;
    if (src->field_4e8[0] > 0.1f) raw |= 0x80000000ull;
    if (src->field_4e8[1] > 0.1f) raw |= 0x100000000ull;
    if (sub_0a464f0(src->m_histId[0], src->m_histY[0], 1))  raw |= 0x2000000;
    if (sub_0a464f0(src->m_histId[0], src->m_histY[0], -1)) raw |= 0x4000000;
    if (sub_0a464f0(src->m_histId[0], src->m_histX[0], 1))  raw |= 0x8000000;
    if (sub_0a464f0(src->m_histId[0], src->m_histX[0], -1)) raw |= 0x10000000;
    if (src->m_touchCount) {
        if (src->m_touchX[0] < 0.0f)      raw |= 0x20000000;
        else if (src->m_touchX[0] > 0.0f) raw |= 0x40000000;
    }

    uint64_t blocked = pad->m_blocked;
    uint64_t cur = raw & ~blocked;
    pad->m_buttons = cur;
    pad->m_blocked = blocked & raw;
    uint64_t pressed = cur & ~prev;
    pad->m_pressed = pressed;
    pad->m_released = (cur ^ prev) & (~raw | blocked);
    pad->m_disabled &= ~raw | blocked | prev;

    float now = Unk_ClockNow(pad->m_clockIndex);
    for (int b = 0; b < kNumTimedButtons; b++)
        if (pressed & (1ull << b))
            pad->m_pressTime[b] = now;

    // Critically damped follow of the accelerometer (omega 35).
    float dt = Unk_GetClock(pad->m_clockIndex)->m_deltaTime;
    if (dt > 0.0f) {
        const float omega = 35.0f;
        float x = dt * omega;
        float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
        for (int i = 0; i < 3; i++) {
            float target = pad->m_accel[i];
            float change = pad->m_accelSmooth[i] - target;
            float temp = (pad->m_accelVel[i] + omega * change) * dt;
            pad->m_accelVel[i] = (pad->m_accelVel[i] - omega * temp) * e;
            pad->m_accelSmooth[i] = target + (change + temp) * e;
        }
    }
    float g[4] = { pad->m_accelSmooth[0], pad->m_accelSmooth[1], pad->m_accelSmooth[2], pad->m_accelSmooth[1] };
    Unk_SafeNormalize4(g);
    pad->field_94[0] = g[0];
    pad->field_94[1] = g[1];
    pad->field_94[2] = g[2];
    pad->field_94[3] = g[1];
    pad->field_a4 = acosf(g[0]) + -1.5707964f;
    float sign = (g[1] == 0.0f) ? 0.0f : ((g[1] < 0.0f) ? -1.0f : 1.0f);
    float ang = acosf(g[2]) * sign;
    float delta = ang - pad->field_a8;
    pad->field_ac = expf(GetProcessDeltaTime() * -0.6931472f) * pad->field_ac + delta;
    pad->field_a8 = ang;

    if (pad->m_attachments && !g_1742fa0) {
        for (uint32_t i = 0; i < pad->m_numAttachments; i++) {
            Unk_JoypadAttachment *a = pad->m_attachments[i];
            if (a)
                a->vf_10(pad, a3, now);
        }
    }
    Unk_RefreshMaps(pad);
}

// @func 0x00a46ff0
// Consumes this frame's presses: clears them from m_disabled, press time = time.
void sub_0a46ff0(Unk_Joypad *pad, float time)
{
    uint64_t pressed = pad->m_pressed;
    pad->m_disabled &= ~pressed;
    uint64_t mask = 1;
    for (uint64_t b = 0; b < kNumTimedButtons; b++, mask <<= 1)
        if (pressed & mask)
            pad->m_pressTime[b] = time;
}

// @func 0x00a47030
float sub_0a47030(const Unk_Joypad *pad)
{
    return pad->field_94[0];
}

// @func 0x00a47040
// Press time of the lowest button of mask (bits 0..21), or -1.
float sub_0a47040(const Unk_Joypad *pad, uint64_t mask)
{
    for (int b = 0; b < kNumTimedButtons; b++)
        if (mask & (1ull << b))
            return pad->m_pressTime[b];
    return -1.0f;
}

// @func 0x00a47160
// Auto-repeat: true on the press, then after `delay` every `period` seconds
// (period halved after 2 s and again after 4 s held).
bool sub_0a47160(const Unk_Joypad *pad, uint64_t mask, float delay, float period)
{
    if (pad->m_pressed & mask)
        return true;
    if (!(pad->m_buttons & mask))
        return false;
    float pt = sub_0a47040(pad, mask);
    float held = Unk_ClockNow(pad->m_clockIndex) - pt;
    if (delay > held)
        return false;
    float prevHeld = Unk_ClockPrevNow(pad->m_clockIndex) - pt;
    if (delay > prevHeld)
        return true;
    float p = (2.0f < held) ? period * 0.5f : period;
    p = (4.0f < held) ? p * 0.5f : p;
    return (int)((held - delay) / p) != (int)((prevHeld - delay) / p);
}

// @func 0x00a47260
// Dead-zone rescale: 0 inside deadZone, else value * (clamp(|v|) - dz) / (max - dz).
float sub_0a47260(float value, float deadZone, float maxValue)
{
    float a = fabsf(value);
    if (deadZone > a)
        return 0.0f;
    float m = (a > deadZone) ? a : deadZone;
    m = (m < maxValue) ? m : maxValue;
    return (m - deadZone) * value / (maxValue - deadZone);
}

// @func 0x00a47290
void sub_0a47290(Unk_Joypad *pad)
{
}

// @func 0x00a472a0
void sub_0a472a0(void)
{
}

// @func 0x00a472b0
void sub_0a472b0(void)
{
}

// @func 0x00a472c0
float sub_0a472c0(const Unk_Joypad *pad)
{
    return sqrtf(1.0f - pad->field_94[0] * pad->field_94[0]);
}

// @func 0x00a472e0
void sub_0a472e0(Unk_Mouse *mouse)
{
    mouse->m_x = mouse->m_y = mouse->m_dx = mouse->m_dy = 0.0f;
    mouse->m_pressed = 0;
    mouse->m_released = 0;
    mouse->m_buttons = 0x80000000u;
    mouse->m_prevButtons = 0;
    mouse->m_baseButtons = 0;
    mouse->m_moved = 0;
}

// @func 0x00a47310
// Mouse update (MouseJob): reads the device (TU 1186), moves the cursor in a
// 1280x720 space, buttons left 1 / middle 2 / right 4, keyboard modifiers
// 8 / 0x10 / 0x20.  Needs both g_17152a4 and g_17152a5.
void sub_0a47310(Unk_Mouse *mouse)
{
    if (!g_17152a4 || !g_17152a5)
        return;
    float oldX = mouse->m_x;
    float oldY = mouse->m_y;
    mouse->m_prevButtons = mouse->m_buttons;
    uint8_t *frame = reinterpret_cast<uint8_t *>(g_1524a70.field_18);
    Unk_MouseState *st = reinterpret_cast<Unk_MouseState *>(frame + 0x348);
    sub_0a5aa30(st);
    uint32_t b;
    if (st->m_open) {
        mouse->m_moved = st->m_dx != 0;
        float x = (float)st->m_dx * g_1525230 + mouse->m_x;
        x = (x > 0.0f) ? x : 0.0f;
        mouse->m_x = (x < 1280.0f) ? x : 1280.0f;
        float y = (float)st->m_dy * g_1525230 + mouse->m_y;
        y = (y > 0.0f) ? y : 0.0f;
        mouse->m_y = (y < 720.0f) ? y : 720.0f;
        b = mouse->m_baseButtons;
        mouse->m_buttons = b;
        // UNRESOLVED: frame +0x1ae8 is read as the keyboard modifier word
        // (Unk_Keyboard::m_down[2] if the keyboard object is at +0x1a90).
        uint64_t mods = *reinterpret_cast<const uint64_t *>(frame + 0x1ae8);
        if (mods & 0x18) b |= 8;
        if (mods & 0x03) b |= 0x10;
        if (mods & 0xc0) b |= 0x20;
        if ((mods & 0x1b) || (mods & 0xc0))
            mouse->m_buttons = b;
        b |= st->m_button[0] != 0;
        if (st->m_button[1]) b |= 4;
        if (st->m_button[2]) b |= 2;
        if (st->m_button[0] || st->m_button[1] || st->m_button[2])
            mouse->m_buttons = b;
        mouse->m_wheel = st->m_wheel;
    } else {
        b = mouse->m_baseButtons;
        mouse->m_buttons = b;
    }
    mouse->m_dx = mouse->m_x - oldX;
    mouse->m_dy = mouse->m_y - oldY;
    b &= 0x3f;
    uint32_t prev = mouse->m_prevButtons;
    mouse->m_pressed = (prev ^ 0x3f) & b;
    mouse->m_released = (b ^ 0x3f) & prev;
}

static inline bool Unk_KeyTest(const uint64_t *set, int32_t key)
{
    uint64_t bits[4] = { 0, 0, 0, 0 };
    switch (key) {
    case 0x82: bits[2] = 0x3;    break;   // INFERRED: either shift
    case 0x85: bits[2] = 0x18;   break;   // INFERRED: either ctrl
    case 0x88: bits[2] = 0xc0;   break;   // INFERRED: either alt
    case 0x8d: bits[2] = 0x1800; break;
    default: {
        const uint64_t bit = key;   // 64-bit index: movsxd, then shr
        bits[bit >> 6] |= 1ull << (bit & 63);
        break;
    }
    }
    uint64_t n = __builtin_popcountll(bits[0] & set[0]) + __builtin_popcountll(bits[1] & set[1])
               + __builtin_popcountll(bits[2] & set[2]) + __builtin_popcountll(bits[3] & set[3]);
    return n != 0;
}

// @func 0x00a474c0
// Key held (combined modifier keys test either side).
bool Unk_Keyboard::sub_0a474c0(int32_t key) const
{
    return Unk_KeyTest(m_down, key);
}

// @func 0x00a475b0
void sub_0a475b0(Unk_JogShuttle *jog, int32_t clockIndex)
{
    jog->m_clockIndex = clockIndex;
    sub_0a475d0(jog);
}

// @func 0x00a475d0
void sub_0a475d0(Unk_JogShuttle *jog)
{
    jog->m_pressed = jog->m_released = jog->m_buttons = jog->m_prevButtons = 0;
    jog->field_10 = jog->field_14 = jog->field_18 = 0;
    jog->field_1c = 0;
    for (int i = 0; i < 15; i++)
        jog->m_pressTime[i] = 0.0f;
    jog->field_60 = 0.0f;
}

// @func 0x00a475f0
// Keeps only the buttons of mask; the others lose their press time.
void sub_0a475f0(Unk_JogShuttle *jog, uint64_t mask)
{
    uint32_t m = (uint32_t)mask;
    jog->m_pressed &= m;
    jog->m_released &= m;
    jog->m_buttons &= m;
    jog->m_prevButtons &= m;
    for (int b = 0; b < 15; b++)
        if (!(m & (1u << b)))
            jog->m_pressTime[b] = 0.0f;
    jog->field_60 = 0.0f;
}

// Seconds per step by shuttle position 1..7 (0x11612c0).
static const float s_shuttleStep[7] = { 0.4f, 0.2f, 0.1f, 0.05f, 0.0375f, 0.025f, 0.01667f };

// @func 0x00a476c0
// Jog/shuttle update (JogShuttleJob): buttons from frame +0x1b30, jog/shuttle
// word from +0x1b38; field_18 = steps this frame (at most 4), faster with the
// shuttle further out.
void sub_0a476c0(Unk_JogShuttle *jog)
{
    const uint8_t *frame = reinterpret_cast<const uint8_t *>(g_1524a70.field_18);
    uint32_t prev = jog->m_buttons;
    jog->m_prevButtons = prev;
    uint32_t raw = *reinterpret_cast<const uint32_t *>(frame + 0x1b30);
    jog->m_buttons = raw;
    jog->m_pressed = raw & ~prev & 0x7fff;
    jog->m_released = prev & ~raw & 0x7fff;
    uint32_t v = *reinterpret_cast<const uint32_t *>(frame + 0x1b38);
    jog->field_10 = (int16_t)v;
    jog->field_1c = (v >= 0x10000) ? (jog->field_14 == 0) : 0;
    jog->field_14 = (int32_t)v >> 16;
    float now = Unk_ClockNow(jog->m_clockIndex);
    sub_0a47810(jog, now);
    int32_t pos = jog->field_14;
    jog->field_18 = 0;
    int32_t steps;
    if (jog->field_1c) {
        jog->field_60 = now;
        steps = 1;
    } else {
        if (pos == 0)
            return;
        int32_t a = (pos < 0) ? -pos : pos;
        float step = (uint32_t)(a - 1) <= 6 ? s_shuttleStep[a - 1] : 0.05f;
        float t = step + jog->field_60;
        if (!(now > t))
            return;
        jog->field_60 = t;
        steps = 1;
        t = step + t;
        if (now > t) {
            jog->field_60 = t;
            steps = 2;
            t = step + t;
            if (now > t) {
                jog->field_60 = t;
                steps = 3;
                if (now > step + t) {
                    jog->field_60 = now;
                    steps = 4;
                }
            }
        }
    }
    jog->field_18 = (pos < 0) ? -steps : steps;
}

// @func 0x00a47810
void sub_0a47810(Unk_JogShuttle *jog, float now)
{
    uint32_t p = jog->m_pressed;
    for (int b = 0; b < 15; b++)
        if (p & (1u << b))
            jog->m_pressTime[b] = now;
}

// @func 0x00a478b0
float sub_0a478b0(const Unk_JogShuttle *jog, uint64_t mask)
{
    for (int b = 0; b < 15; b++)
        if (mask & (1ull << b))
            return jog->m_pressTime[b];
    return -1.0f;
}

// @func 0x00a47960
// Jog/shuttle auto-repeat (as sub_0a47160 without the period halving).
bool sub_0a47960(const Unk_JogShuttle *jog, uint64_t mask, float delay, float period)
{
    if ((uint64_t)jog->m_pressed & mask)
        return true;
    if (!((uint64_t)jog->m_buttons & mask))
        return false;
    float pt = sub_0a478b0(jog, mask);
    float held = Unk_ClockNow(jog->m_clockIndex) - pt;
    if (delay > held)
        return false;
    float prevHeld = Unk_ClockPrevNow(jog->m_clockIndex) - pt;
    if (delay > prevHeld)
        return true;
    return (int)((held - delay) / period) != (int)((prevHeld - delay) / period);
}

// @func 0x00a47aa0
// Key -> representative key; ORs its bit(s) into bits[4] when given.
int32_t Unk_Keyboard::sub_0a47aa0(int32_t key, uint64_t *bits) const
{
    switch (key) {
    case 0x82:
        if (bits) bits[2] |= 0x3;
        return 0x80;
    case 0x85:
        if (bits) bits[2] |= 0x18;
        return 0x83;
    case 0x88:
        if (bits) bits[2] |= 0xc0;
        return 0x86;
    case 0x8d:
        if (bits) bits[2] |= 0x1800;
        return 0x8c;
    default:
        if (bits) {
            const uint64_t bit = (uint64_t)(int64_t)key;   // INFERRED: bit index widened to 64 bits
            bits[bit >> 6] |= 1ull << (bit & 63);
        }
        return key;
    }
}

// @func 0x00a47b30
// Key pressed this frame.
bool Unk_Keyboard::sub_0a47b30(int32_t key) const
{
    return Unk_KeyTest(m_pressed, key);
}

// @func 0x00a47c20
void Unk_Keyboard::sub_0a47c20()
{
    for (int i = 0; i < 4; i++) {
        m_pressed[i] = 0;
        m_released[i] = 0;
        m_down[i] = 0;
        m_prevDown[i] = 0;
    }
    field_88 = 0;
}

// 0x00a47c50 (_GLOBAL__sub_I for this TU): see the marker on g_1742fb0 near the top.
