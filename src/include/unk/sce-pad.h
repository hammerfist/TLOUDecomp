// Provisional declarations for the libScePad / libSceIme / libSceUserService /
// libSceMouse imports used by ndlib/io (joypad-ps4.cpp TU 1176, TU 1186).
// Project-written, NOT a Sony header.
//
// Import names are NID-hash verified (nid_names table).  The prototypes are
// INFERRED from register usage at the call sites in TUs 1176 / 1186; parameter
// names and struct layouts are only what those call sites dictate.  Struct type
// names are placeholders (Unk_*), field names are field_<offset> with the role
// observed in the reading code in a comment.
#pragma once

#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// libScePad
// ---------------------------------------------------------------------------

// 0x78-byte record filled by scePadRead (array, stride 0x78 in 0xa4d360) and
// scePadReadState (single record on the stack of 0xa4db80).
struct Unk_PadTouch {
    uint16_t field_00;      // +0x00 touch x (0xa4d360: (x - 960) / 960)
    uint16_t field_02;      // +0x02 touch y (0xa4d360: (y - 377) / 377)
    uint8_t  field_04;      // +0x04 touch id
    uint8_t  pad_05[3];
};
struct Unk_PadData {
    uint32_t     field_00;      // +0x00 button bits (remapped bit by bit in 0xa4d360)
    uint8_t      field_04[4];   // +0x04 stick bytes: left x, left y, right x, right y
    uint8_t      field_08[2];   // +0x08 analog bytes (/255 in 0xa4d360)
    uint8_t      pad_0a[2];
    float        field_0c[4];   // +0x0c copied as 16 bytes to state +0x40
    float        field_1c[3];   // +0x1c copied to state +0x20..+0x28
    float        field_28[3];   // +0x28 copied to state +0x2c..+0x38 (see 0xa4d360)
    uint8_t      field_34;      // +0x34 touch count (clamped to 2)
    uint8_t      pad_35[7];
    Unk_PadTouch field_3c[2];   // +0x3c
    uint8_t      field_4c;      // +0x4c connected (0xa4db80 returns it)
    uint8_t      pad_4d[0x1b];
    uint8_t      field_68;      // +0x68 connection counter (compared with g_1525a14)
    uint8_t      pad_69[0xf];
};
static_assert(sizeof(Unk_PadData) == 0x78, "Unk_PadData size");

// Stack buffer of 0xa4db80 (0x20 bytes reserved); only +0x0a is read.
struct Unk_PadControllerInfo {
    uint8_t pad_00[0x0a];
    uint8_t field_0a;       // +0x0a value 1 sets the flag byte 0x1754405
    uint8_t pad_0b[0x15];
};

// 4-byte colour record passed to scePadSetLightBar (bytes +0..+2 written).
struct Unk_PadLightBarParam {
    uint8_t field_00;
    uint8_t field_01;
    uint8_t field_02;
    uint8_t field_03;
};

// 2-byte record passed to scePadSetVibration (0xa4d110).
struct Unk_PadVibrationParam {
    uint8_t field_00;       // second float argument * 255
    uint8_t field_01;       // first float argument * 255
};

struct Unk_PadOpenParam;    // always NULL here

extern "C" {
int scePadInit(void);
int scePadOpen(int32_t userId, int32_t type, int32_t index, const Unk_PadOpenParam *param);
int scePadRead(int32_t handle, Unk_PadData *data, int32_t num);
int scePadReadState(int32_t handle, Unk_PadData *data);
int scePadGetControllerInformation(int32_t handle, Unk_PadControllerInfo *info);
int scePadSetLightBar(int32_t handle, const Unk_PadLightBarParam *param);
int scePadSetVibration(int32_t handle, const Unk_PadVibrationParam *param);
}

// ---------------------------------------------------------------------------
// libSceUserService
// ---------------------------------------------------------------------------
struct Unk_UserServiceInitParam;   // always NULL here

extern "C" {
int sceUserServiceInitialize(const Unk_UserServiceInitParam *param);
int sceUserServiceGetInitialUser(int32_t *userId);
}

// ---------------------------------------------------------------------------
// libSceIme (keyboard)
// ---------------------------------------------------------------------------

// Event record passed to the handler registered with sceImeKeyboardOpen /
// sceImeUpdate (0xa4df20 reads these fields only).
struct Unk_ImeEvent {
    uint32_t field_00;      // +0x00 event id: 0x101 key down, 0x102 key up, 0x105/0x106 close
    uint32_t pad_04;
    uint16_t field_08;      // +0x08 key code (table 0x11625e0 for 0x28..0x62)
    uint16_t field_0a;      // +0x0a character (used when field_0c bit 1 is set)
    uint32_t field_0c;      // +0x0c status / modifier bits
};
typedef void (*Unk_ImeEventHandler)(void *arg, const Unk_ImeEvent *e);

// 0x20-byte keyboard open parameter built on the stack of 0xa4ddf0.
struct Unk_ImeKeyboardParam {
    uint32_t            field_00;   // +0x00 0
    uint32_t            pad_04;
    void               *field_08;   // +0x08 handler argument (the keyboard object)
    Unk_ImeEventHandler field_10;   // +0x10 event handler
    uint64_t            field_18;   // +0x18 0
};

// 0x18-byte output of sceImeKeyboardGetResourceId; only +0x04 is read.
struct Unk_ImeKeyboardResourceIds {
    uint32_t field_00;
    uint32_t field_04;      // != 0: a keyboard is present
    uint32_t pad_08[4];
};

extern "C" {
int sceImeKeyboardOpen(int32_t userId, const Unk_ImeKeyboardParam *param);
int sceImeKeyboardClose(int32_t userId);
int sceImeKeyboardGetResourceId(int32_t userId, Unk_ImeKeyboardResourceIds *out);
int sceImeUpdate(Unk_ImeEventHandler handler);
}

// ---------------------------------------------------------------------------
// libSceMouse
// ---------------------------------------------------------------------------

// 0x28-byte record filled by sceMouseRead (array of 0x40 on the stack of 0xa5aa30).
struct Unk_MouseData {
    uint8_t  pad_00[0x0c];
    uint32_t field_0c;      // +0x0c button bits (bits 0..2 read)
    int32_t  field_10;      // +0x10 x movement
    int32_t  field_14;      // +0x14 y movement
    int32_t  field_18;      // +0x18 wheel
    uint8_t  pad_1c[0x0c];
};
static_assert(sizeof(Unk_MouseData) == 0x28, "Unk_MouseData size");

// 8-byte open parameter; 0xa5a950 passes a zeroed stack copy.
struct Unk_MouseOpenParam {
    uint64_t field_00;
};

extern "C" {
int sceMouseInit(void);
int sceMouseOpen(int32_t userId, int32_t type, int32_t index, const Unk_MouseOpenParam *param);
int sceMouseRead(int32_t handle, Unk_MouseData *data, int32_t num);
int sceMouseClose(int32_t handle);
}
