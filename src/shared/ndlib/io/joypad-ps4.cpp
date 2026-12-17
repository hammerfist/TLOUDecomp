// joypad-ps4.cpp
//
// TU 1176, 17 functions, 0x00a4cf00 .. 0x00a4e067.  Reconstructed by recon-io.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/joypad-ps4.cpp
//
// What it is: the PS4 back end of the joypad / keyboard input.
//  * pad 0 only: one scePad handle (g_1525a08) for the initial user, read every
//    frame by sub_0a4db80 (all buffered records + the current state), converted
//    by sub_0a4d360 into the per-port Unk_PadState consumed by joypad.cpp;
//  * rumble (sub_0a4d110) and a prioritised light bar request (sub_0a4d160,
//    sub_0a4d280) applied once per frame by UpdatePadLightBar;
//  * a USB/BT keyboard through libSceIme (Unk_Keyboard Init / update and the
//    IME event handler sub_0a4df20 that keeps a 256-bit key-down set);
//  * a system message dialog toggle (sub_0a4dcc0, dialog code in TU 1411).
//
// Names from strings: UpdatePadLightBar, Init.  Everything else sub_/g_.
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"
#include "unk/sce-pad.h"
#include "unk/startup.h"   // g_1524a70
#include <math.h>

// @func 0x00a4cf00 sym=_ZL11sub_0a4cf00PcmPKcz
// @func 0x00a4cfc0 sym=_ZL11sub_0a4cfc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4cf00, sub_0a4cfc0)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/io/joypad-ps4.cpp";

// .data
static int32_t g_1525a08 = -1;                                    // pad handle (scePadOpen), -1 = closed
static int32_t g_1525a0c = -1;                                    // light bar request priority, -1 = none
static Unk_PadLightBarParam g_1525a10 = { 0xff, 0xff, 0xff, 0 };  // requested light bar colour
static int32_t g_1525a14 = -1;                                    // last seen connection counter (pad record +0x68)

// .bss
static Unk_PadLightBarParam g_17543fd;   // colour used for priority 0 / 1001 (written every time)
static Unk_PadLightBarParam g_1754401;   // colour used for the other requests
static uint8_t g_1754405;                // controller information +0x0a == 1 (remaps L2/R2/L3/R3)
static uint8_t g_1754406;                // pad 0 connected (last read)
static uint8_t g_1754407;                // message dialog open (sub_0a4dcc0)

// Key code -> key bit table (0x11625e0, codes 0x28..0x62).  [V]
static const uint64_t s_keyBits[0x3b] = {
    139, 152, 167, 138, 137, 0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164,
    0,   0,   165, 0,   171, 169, 166, 172, 170, 174, 173, 176, 175, 0,   0,
    0,   0,   0,   0,   143, 144, 145, 146, 147, 148, 149, 150, 151, 142,
};

// @func 0x00a4d0e0
// Called by GameInitInternal.  The results of both calls are ignored.
int sub_0a4d0e0(void)
{
    sceUserServiceInitialize(NULL);
    scePadInit();
    return 0;
}

// @func 0x00a4d100
// Called by GameCloseInternal.
int sub_0a4d100(void)
{
    return 0;
}

// @func 0x00a4d110
// Rumble for port 0: both motor values in [0, 1] scaled to bytes (truncated).
void sub_0a4d110(int32_t port, float a, float b)
{
    if (port != 0 || g_1525a08 < 0)
        return;
    Unk_PadVibrationParam param;
    param.field_01 = (uint8_t)(int)(a * 255.0f);
    param.field_00 = (uint8_t)(int)(b * 255.0f);
    scePadSetVibration(g_1525a08, &param);
}

// @func 0x00a4d160
// Light bar request for port 0; kept when its priority is >= the pending one.
void sub_0a4d160(int32_t port, uint8_t r, uint8_t g, uint8_t b, int32_t priority)
{
    if (port == 0 && g_1525a0c <= priority) {
        g_1525a0c = priority;
        g_1525a10.field_00 = r;
        g_1525a10.field_01 = g;
        g_1525a10.field_02 = b;
    }
}

// @func 0x00a4d190
// Name: assert function name 'UpdatePadLightBar' (line 0x69).  Applies the
// pending request once and clears it.  Priority 0 and 1001 select a fixed colour.
void UpdatePadLightBar(void)
{
    int32_t handle = g_1525a08;     // Q14: declared before priority, matching the register order
    int32_t priority = g_1525a0c;
    if ((priority | handle) >= 0) {
        if (priority == 1001 || priority == 0) {
            g_17543fd.field_00 = 0x00;
            g_17543fd.field_01 = 0x20;
            g_17543fd.field_02 = 0x00;
            scePadSetLightBar(handle, &g_17543fd);
        } else {
            g_1754401.field_00 = g_1525a10.field_00;
            g_1754401.field_01 = g_1525a10.field_01;
            g_1754401.field_02 = g_1525a10.field_02;
            int ret = scePadSetLightBar(handle, &g_1754401);
            RECON_ASSERTF(ret != (int)0x80920006, "ret != SCE_PAD_ERROR_INVALID_LIGHTBAR_SETTING",
                          s_file, "UpdatePadLightBar", 0x69,
                          "The light bar is too dim!  One value needs to be above 13\n");
        }
    }
    g_1525a0c = -1;
}

// @func 0x00a4d280
// Opens the pad if needed, then requests white at priority 1001 (flag) or 0.
// The first argument is not read.
void sub_0a4d280(int32_t port, bool flag)
{
    (void)port;
    int32_t user;
    sceUserServiceGetInitialUser(&user);
    int32_t handle = g_1525a08;
    if (handle < 0) {
        handle = scePadOpen(user, 0, 0, NULL);
        g_1525a08 = handle;
    }
    int32_t priority = flag ? 1001 : 0;
    if (handle >= 0 && priority > g_1525a0c) {
        g_1525a0c = priority;
        g_1525a10.field_00 = 0xff;
        g_1525a10.field_01 = 0xff;
        g_1525a10.field_02 = 0xff;
    }
}

// @func 0x00a4d2f0
// Stick byte -> [-1, 1] with a 0.08 dead zone rescaled by 1/0.84.  No callers:
// the same code is inlined six times in sub_0a4d360.
float sub_0a4d2f0(uint32_t value)
{
    float x = (float)value / 127.0f + -1.0f;
    float sign = (0.0f < x) ? 1.0f : -1.0f;
    float m = fabsf(x) + -0.08f;
    if (!(m > 0.0f))
        m = 0.0f;
    float r = sign * m / 0.8400000333786011f;  // Exact divisor loaded at 0xa4d2f0.
    r = (r < 1.0f) ? r : 1.0f;      // INFERRED: a vector min/max clamp in the original
    r = (r > -1.0f) ? r : -1.0f;
    return r;
}

static inline float Unk_TouchX(uint16_t x) { return (float)((int)x - 960) / 960.0f; }
static inline float Unk_TouchY(uint16_t y) { return (float)((int)y - 377) / 377.0f; }

// @func 0x00a4d360
// Converts the current pad record plus `count` buffered records (oldest first)
// into the engine pad state: sticks, motion, touch points, a 64-entry touch
// history per finger (shifted left by `count`), button bits and analog floats.
void sub_0a4d360(Unk_PadState *out, const Unk_PadData *state, const Unk_PadData *history,
                 int32_t count, uint8_t *pFlag)
{
    // The compiled code converts the four bytes once from a dword (for +0x10)
    // and once more byte by byte (for +0x00); the values are identical.
    for (int i = 0; i < 4; i++)
        out->m_stick2[i] = sub_0a4d2f0(state->field_04[i]);
    for (int i = 0; i < 4; i++)
        out->m_stick[i] = sub_0a4d2f0(state->field_04[i]);

    out->field_20[0] = state->field_1c[0];
    out->field_20[1] = state->field_1c[1];
    out->field_20[2] = state->field_1c[2];
    out->field_2c = state->field_28[1];    // quirk kept: +0x2c of the record twice
    out->field_30[0] = state->field_28[0];
    out->field_30[1] = state->field_28[1];
    out->field_30[2] = state->field_28[2];
    for (int i = 0; i < 4; i++)
        out->field_40[i] = state->field_0c[i];

    uint8_t touches = state->field_34;
    out->m_touchCount = (touches <= 2) ? touches : 2;
    for (int i = 0; i < (int)out->m_touchCount; i++) {
        out->m_touchId[i] = state->field_3c[i].field_04;
        out->m_touchX[i] = Unk_TouchX(state->field_3c[i].field_00);
        out->m_touchY[i] = Unk_TouchY(state->field_3c[i].field_02);
    }

    out->field_64 = g_1754405;
    if (pFlag)
        *pFlag = g_1754405;

    // Touch history: keep the newest 64 - count entries, append the new records.
    int32_t keep = 64 - count;
    if (keep < 0)
        keep = 0;
    for (int t = 0; t < 2; t++) {
        for (int i = 0; i < keep; i++) {
            out->m_histX[t][i] = out->m_histX[t][i + count];
            out->m_histY[t][i] = out->m_histY[t][i + count];
            out->m_histId[t][i] = out->m_histId[t][i + count];
        }
        const Unk_PadData *rec = history;
        for (uint32_t j = (uint32_t)(64 - count); j < 64; j++, rec++) {
            out->m_histX[t][j] = Unk_TouchX(rec->field_3c[t].field_00);
            out->m_histY[t][j] = Unk_TouchY(rec->field_3c[t].field_02);
            out->m_histId[t][j] = (rec->field_34 > t) ? rec->field_3c[t].field_04 : 0;
        }
    }

    // Button bits.
    uint32_t b = state->field_00;
    uint64_t m = 0;
    m |= (b >> 4) & 1;                              // 0x00000010 -> bit 0
    m |= (b & 0x40) >> 5;                           // 0x00000040 -> bit 1
    m |= (uint64_t)((b & 0x80) != 0) << 2;          // 0x00000080 -> bit 2
    m |= (b & 0x20) >> 2;                           // 0x00000020 -> bit 3
    m |= (b & 0x1000) >> 8;                         // 0x00001000 -> bit 4
    m |= (b & 0x4000) >> 9;                         // 0x00004000 -> bit 5
    m |= (uint64_t)((b & 0x8000) != 0) << 6;        // 0x00008000 -> bit 6
    m |= (b & 0x2000) >> 6;                         // 0x00002000 -> bit 7
    m |= (b & 0x400) >> 2;                          // 0x00000400 -> bit 8
    m |= (b & 0x800) >> 1;                          // 0x00000800 -> bit 10
    m |= (uint64_t)(b & 8) << 9;                    // 0x00000008 -> bit 12
    m |= (uint64_t)(b & 0x100000) << 2;             // 0x00100000 -> bit 22
    m |= 0x8000000000000000ull;
    out->m_buttons = m;
    if (out->field_64) {
        m |= (uint64_t)(b & 0x100) << 6;            // -> bit 14
        m |= (uint64_t)(b & 0x2) << 8;              // -> bit 9
        m |= (uint64_t)(b & 0x200) << 6;            // -> bit 15
        m |= (uint64_t)(b & 0x4) << 9;              // -> bit 11
    } else {
        m |= (uint64_t)(b & 0x100) << 1;            // -> bit 9
        m |= (uint64_t)(b & 0x2) << 13;             // -> bit 14
        m |= (uint64_t)(b & 0x200) << 2;            // -> bit 11
        m |= (uint64_t)(b & 0x4) << 13;             // -> bit 15
    }
    out->m_buttons = m;

    out->field_4e8[0] = (b & 0x400) ? 1.0f : 0.0f;
    out->field_4e8[1] = (b & 0x800) ? 1.0f : 0.0f;
    if (out->field_64) {
        out->field_4f0[0] = (b & 0x2) ? 1.0f : 0.0f;
        out->field_4f0[1] = (b & 0x4) ? 1.0f : 0.0f;
    } else {
        out->field_4f0[0] = (float)state->field_08[0] / 255.0f;
        out->field_4f0[1] = (float)state->field_08[1] / 255.0f;
    }
    b = state->field_00;
    out->field_4f8[0] = (b & 0x1000) ? 1.0f : 0.0f;
    out->field_4f8[1] = (b & 0x2000) ? 1.0f : 0.0f;
    out->field_4f8[2] = (b & 0x4000) ? 1.0f : 0.0f;
    out->field_4f8[3] = (b & 0x8000) ? 1.0f : 0.0f;
}

// @func 0x00a4db80
// Reads pad 0 (called by PadJob): opens it when closed, reads up to 64 buffered
// records and the current state into the port-0 Unk_PadState.  Returns connected.
// The port argument (0 at both call sites) is never read: the body always uses port 0
// and clears edi itself before sub_09b38d0 [V 0xa4dbb4].
int32_t sub_0a4db80(int32_t /*port*/)
{
    Unk_PadControllerInfo info;
    Unk_PadData records[64];
    Unk_PadData state;
    int32_t user;

    sceUserServiceGetInitialUser(&user);
    if (g_1525a08 < 0)
        g_1525a08 = scePadOpen(user, 0, 0, NULL);
    Unk_PadState *out = sub_09b38d0(0);
    if (g_1525a08 < 0)
        return g_1754406;

    int n = scePadRead(g_1525a08, records, 64);
    if (scePadReadState(g_1525a08, &state) != 0) {
        g_1525a08 = -1;
        g_1754406 = 0;
        g_1754405 = 0;
        return false;
    }
    sub_0a4d360(out, &state, records, n >= 0 ? n : 0,
                reinterpret_cast<uint8_t *>(g_1524a70.field_00) + 0x31b8);
    uint8_t connected = state.field_4c;
    if (connected) {
        if (state.field_68 != g_1525a14) {
            if (scePadGetControllerInformation(g_1525a08, &info) == 0)
                g_1754405 = info.field_0a == 1;
            g_1754406 = connected;
            g_1525a14 = state.field_68;
            return connected;
        }
    } else {
        g_1754405 = 0;
    }
    g_1754406 = connected;
    return connected;
}

// @func 0x00a4dcc0
// Message dialog toggle: close (true) terminates it, false opens it once.
void sub_0a4dcc0(bool close)
{
    if (close) {
        if (g_1754407) {
            sub_0c0e8e0(g_1a926a8);
            g_1754407 = 0;
        }
    } else if (!g_1754407) {
        g_1754407 = sub_0c0e7e0(g_1a926a8);
    }
}

// @func 0x00a4dd10
// INFERRED role: an alt key held (modifier bits 134 / 135).
bool Unk_Keyboard::sub_0a4dd10() const
{
    uint64_t m = m_down[2];
    return ((m & 0x40) >> 6) | ((m & 0x80) != 0);
}

// @func 0x00a4dd30
// INFERRED role: a ctrl key held (modifier bits 131 / 132).
bool Unk_Keyboard::sub_0a4dd30() const
{
    return (m_down[2] & 0x18) != 0;
}

// @func 0x00a4dd40
// Name: assert function name 'Init' (lines 0x23f, 0x242).
void Unk_Keyboard::Init()
{
    sub_0a47c20();
    int ret = sceUserServiceInitialize(NULL);
    RECON_ASSERT(ret == 0 || ret == (int)0x80960003,
                 "ret == SCE_OK || ret == SCE_USER_SERVICE_ERROR_ALREADY_INITIALIZED",
                 s_file, "Init", 0x23f);
    ret = sceUserServiceGetInitialUser(&m_userId);
    RECON_ASSERT(ret == 0, "ret == SCE_OK", s_file, "Init", 0x242);
    m_opened = 0;
    m_connected = 0;
}

void sub_0a4df20(void *arg, const Unk_ImeEvent *e);

// @func 0x00a4ddf0
// Keyboard update (tail-called by KeyboardJob): opens the IME keyboard once,
// pumps IME events, then derives pressed / released sets from the down set.
void Unk_Keyboard::sub_0a4ddf0()
{
    if (!m_opened) {
        Unk_ImeKeyboardParam param = {};
        param.field_08 = this;
        param.field_10 = sub_0a4df20;
        param.field_00 = 0;
        sceImeKeyboardClose(m_userId);
        if (sceImeKeyboardOpen(m_userId, &param) != 0)
            return;
        Unk_ImeKeyboardResourceIds ids;
        if (sceImeKeyboardGetResourceId(m_userId, &ids) != 0) {
            sceImeKeyboardClose(m_userId);
            return;
        }
        m_connected = ids.field_04 != 0;
        m_opened = 1;
    }
    sceImeUpdate(sub_0a4df20);
    for (int i = 0; i < 4; i++) {
        m_released[i] = 0;
        m_pressed[i] = 0;
    }
    if (!m_connected)
        return;
    for (uint64_t k = 0; k < 0x100; k++) {
        uint64_t bit = 1ull << (k & 63);
        uint64_t prev = m_prevDown[k >> 6] & bit;
        if ((m_down[k >> 6] >> (k & 63)) & 1) {
            if (!prev)
                m_pressed[k >> 6] |= bit;
        } else if (prev) {
            m_released[k >> 6] |= bit;
        }
    }
    for (int i = 0; i < 4; i++)
        m_prevDown[i] = m_down[i];
}

// @func 0x00a4df20
// IME event handler (arg = the Unk_Keyboard).  Key down/up events set or clear
// the key bit (key code via s_keyBits, or the character when status bit 1 is
// set, backspace -> 0xa7) and refresh the modifier bits 128..136.  NOTE: the
// character path can index past m_down[3] (kept as compiled).
void sub_0a4df20(void *arg, const Unk_ImeEvent *e)
{
    Unk_Keyboard *kb = static_cast<Unk_Keyboard *>(arg);
    uint32_t id = e->field_00;
    if (id - 0x101 < 2) {
        uint32_t status = e->field_0c;
        uint64_t key;
        if (!(status & 2)) {
            uint32_t idx = (uint32_t)e->field_08 - 0x28;
            key = (idx <= 0x3a) ? s_keyBits[idx] : 0;
        } else {
            uint64_t ch = e->field_0a;
            key = (ch == 8) ? 0xa7 : ch;
        }
        uint64_t bit = 1ull << (key & 63);
        if (id == 0x101)
            kb->m_down[key >> 6] |= bit;
        else
            kb->m_down[key >> 6] &= ~bit;

        uint64_t m = kb->m_down[2];
        m = (status & 0x0200) ? (m | 0x001) : (m & ~0x001ull);
        m = (status & 0x2000) ? (m | 0x002) : (m & ~0x002ull);
        m = (status & 0x2200) ? (m | 0x004) : (m & ~0x004ull);
        m = (status & 0x0100) ? (m | 0x008) : (m & ~0x008ull);
        m = (status & 0x1000) ? (m | 0x010) : (m & ~0x010ull);
        m = (status & 0x1100) ? (m | 0x020) : (m & ~0x020ull);
        m = (status & 0x0400) ? (m | 0x040) : (m & ~0x040ull);
        m = (status & 0x4000) ? (m | 0x080) : (m & ~0x080ull);
        m = (status & 0x4400) ? (m | 0x100) : (m & ~0x100ull);
        kb->m_down[2] = m;
    } else if (id == 0x105 || id == 0x106) {
        kb->m_connected = 0;
        kb->m_opened = 0;
    }
}
