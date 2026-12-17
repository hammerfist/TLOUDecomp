// tu_1186.cpp
//
// TU 1186, 5 functions, 0x00a5a770 .. 0x00a5ab25.  Reconstructed by recon-io.
// No source path in the image (no assert in the TU).  Placed next to the
// ndlib/io TUs by address (between streaming-state.cpp 1185 and package.cpp
// 1187); INFERRED: the PS4 mouse back end used by joypad.cpp (sub_0a47310).
//
// What it is: libSceMouse for the initial user: open (GameInitInternal), close
// (GameCloseInternal) and a per-frame read that sums the movement of all
// buffered records and keeps the buttons of the newest one.
// Errors go to message channel 6 (sub_0c84610 / sub_0c84a70, msg.cpp).
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"
#include "unk/sce-pad.h"
#include "unk/startup.h"   // sub_0c84610 (MsgSetThreadChannel [inferred]), sub_0c84a70

// @func 0x00a5a770 sym=_ZL11sub_0a5a770PcmPKcz
// @func 0x00a5a830 sym=_ZL11sub_0a5a830PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5a770, sub_0a5a830)

static int32_t g_1525bd8 = -1;   // .data: mouse handle (or the last error code), < 0 = not open

// @func 0x00a5a950
// Opens the mouse of the initial user; on success sets state->m_open = 1.
// On failure the error code is logged and stored in the handle variable.
bool sub_0a5a950(Unk_MouseState *state)
{
    int32_t user;
    int ret = sceUserServiceGetInitialUser(&user);
    if (ret < 0) {
        sub_0c84610(6);
        sub_0c84a70("sceUserServiceGetInitialUser returned 0x%08X!", ret);
        g_1525bd8 = ret;
        return false;
    }
    ret = sceMouseInit();
    if (ret < 0) {
        sub_0c84610(6);
        sub_0c84a70("sceMouseInit returned 0x%08X!", ret);
        g_1525bd8 = ret;
        return false;
    }
    Unk_MouseOpenParam param;
    param.field_00 = 0;
    int handle = sceMouseOpen(user, 0, 0, &param);
    if (handle < 0) {
        sub_0c84610(6);
        sub_0c84a70("sceMouseOpen returned 0x%08X!", handle);
        g_1525bd8 = handle;
        return false;
    }
    g_1525bd8 = handle;
    state->m_open = 1;
    return true;
}

// @func 0x00a5aa20
void sub_0a5aa20(void)
{
    sceMouseClose(g_1525bd8);
}

// @func 0x00a5aa30
// Reads up to 64 records: movement and wheel summed with 16-bit wrap-around,
// buttons 0..2 from the newest record.  Nothing changes when no record is read
// except the cleared sums.
void sub_0a5aa30(Unk_MouseState *state)
{
    if (g_1525bd8 < 0)
        return;
    Unk_MouseData data[0x40];
    int n = sceMouseRead(g_1525bd8, data, 0x40);
    if (n < 0) {
        sub_0c84610(6);
        sub_0c84a70("sceMouseRead returned 0x%08X!", n);
        return;
    }
    state->m_dx = 0;
    state->m_dy = 0;
    state->m_wheel = 0;
    if (n <= 0)
        return;
    uint16_t dx = 0, dy = 0, wheel = 0;
    int i;
    for (i = 0; i < n; i++) {
        dx = (uint16_t)(dx + data[i].field_10);
        dy = (uint16_t)(dy + data[i].field_14);
        wheel = (uint16_t)(wheel + data[i].field_18);
    }
    uint8_t buttons = (uint8_t)data[i - 1].field_0c;
    state->m_dx = (int16_t)dx;
    state->m_dy = (int16_t)dy;
    state->m_wheel = (int16_t)wheel;
    state->m_button[0] = buttons & 1;
    state->m_button[1] = (buttons >> 1) & 1;
    state->m_button[2] = (buttons >> 2) & 1;
}
