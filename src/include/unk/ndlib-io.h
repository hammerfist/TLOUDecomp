// Provisional declarations shared by the ndlib/io translation units
// (shared/src/ndlib/io, TUs 1169-1187).  NOT an original header.
// Owner: recon-io (and its helpers).  Each section belongs to one group of TUs;
// edit only your own section, keep declarations identical everywhere.
// Tags: [V] access verified in the machine code, [I] inferred role,
// [N] name evidenced by assert/__FUNCTION__ text in the image.
#ifndef UNK_NDLIB_IO_H
#define UNK_NDLIB_IO_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

// ===========================================================================
// Section A: joypad.cpp (TU 1170), joypad-ps4.cpp (TU 1176), TU 1186 (mouse)
// ===========================================================================
// All type names are placeholders; field names are field_<offset> unless the
// role is unambiguous from the code (then m_<role>, still not an original name).

// Per-port raw pad state (0x530 bytes), filled by sub_0a4d360 (joypad-ps4.cpp)
// and consumed by sub_0a46570 (joypad.cpp).  Array of 2 at 0x17152b0 (the pointer
// at 0x1512ab8; sub_09b38d0(port) returns &array[port] for port < 2).       [V]
struct Unk_PadState {
    float    m_stick[4];          // +0x000 [V] left x, left y, right x, right y in [-1, 1]
    float    m_stick2[4];         // +0x010 [V] same four values again
    float    field_20[3];         // +0x020 [V] pad record +0x1c..+0x24
    float    field_2c;            // +0x02c [V] pad record +0x2c (quirk: also stored at +0x34)
    float    field_30[3];         // +0x030 [V] pad record +0x28, +0x2c, +0x30
    uint32_t pad_3c;
    float    field_40[4];         // +0x040 [V] pad record +0x0c (16 bytes)
    uint8_t  m_touchCount;        // +0x050 [V] 0..2
    uint8_t  m_touchId[2];        // +0x051 [V]
    uint8_t  pad_53;
    float    m_touchX[2];         // +0x054 [V] (x - 960) / 960
    float    m_touchY[2];         // +0x05c [V] (y - 377) / 377
    uint8_t  field_64;            // +0x064 [V] copy of the flag byte 0x1754405 (remaps L2/R2/L3/R3)
    uint8_t  pad_65[3];
    float    m_histX[2][64];      // +0x068 [V] touch x history, oldest first
    float    m_histY[2][64];      // +0x268 [V] touch y history
    uint8_t  m_histId[2][64];     // +0x468 [V] touch id history (0 = no touch)
    float    field_4e8[2];        // +0x4e8 [V] 0/1 from button bits 0x400 / 0x800
    float    field_4f0[2];        // +0x4f0 [V] analog bytes /255 (or bits 2 / 4 when field_64)
    float    field_4f8[4];        // +0x4f8 [V] 0/1 from button bits 0x1000..0x8000
    uint8_t  pad_508[0x10];
    uint64_t m_buttons;           // +0x518 [V] engine button bits (bit 63 always set)
    uint8_t  pad_520[0x10];
};
static_assert(sizeof(Unk_PadState) == 0x530, "Unk_PadState size");

// Keyboard object (Init 0xa4dd40, update 0xa4ddf0; the frame block holds one at
// g_1524a70.field_18 + 0x1aa0).  Key bit sets are 256 bits; bits 128..136 are
// modifier keys written by the IME handler 0xa4df20.                       [V]
struct Unk_Keyboard {
    void    sub_0a47c20();                                // clear (joypad.cpp)
    bool    sub_0a474c0(int32_t key) const;               // key down (joypad.cpp)
    int32_t sub_0a47aa0(int32_t key, uint64_t *bits) const;   // key -> bit(s) (joypad.cpp)
    bool    sub_0a47b30(int32_t key) const;               // key pressed (joypad.cpp)
    bool    sub_0a4dd10() const;                          // alt held (joypad-ps4.cpp)
    bool    sub_0a4dd30() const;                          // ctrl held (joypad-ps4.cpp)
    void    Init();                                       // 0x0a4dd40 [N 'Init']
    void    sub_0a4ddf0();                                // update (joypad-ps4.cpp)

    uint8_t  m_connected;         // +0x00 [V]
    uint8_t  pad_01[7];
    uint64_t m_pressed[4];        // +0x08 [V]
    uint64_t m_released[4];       // +0x28 [V]
    uint64_t m_down[4];           // +0x48 [V]
    uint64_t m_prevDown[4];       // +0x68 [V]
    uint32_t field_88;            // +0x88 [V] cleared by 0xa47c20
    int32_t  m_userId;            // +0x8c [V] sceUserServiceGetInitialUser
    uint8_t  m_opened;            // +0x90 [V]
};

// Mouse device state (frame block + 0x348): opened by sub_0a5a950, read by
// sub_0a5aa30 (TU 1186).                                                     [V]
struct Unk_MouseState {
    int32_t  m_open;              // +0x00 [V] 1 once sceMouseOpen succeeded
    uint8_t  m_button[3];         // +0x04 [V] buttons 0..2 of the last record
    uint8_t  pad_07;
    int16_t  m_dx;                // +0x08 [V] summed movement (16-bit wrap)
    int16_t  m_dy;                // +0x0a [V]
    int16_t  m_wheel;             // +0x0c [V]
};

// Mouse cursor object (init 0xa472e0, update 0xa47310).                     [V]
struct Unk_Mouse {
    float    m_x;                 // +0x00 [V] clamped to [0, 1280]
    float    m_y;                 // +0x04 [V] clamped to [0, 720]
    float    m_dx;                // +0x08 [V]
    float    m_dy;                // +0x0c [V]
    uint32_t m_pressed;           // +0x10 [V] (6 bits)
    uint32_t m_released;          // +0x14 [V]
    uint32_t m_buttons;           // +0x18 [V] init 0x80000000
    uint32_t m_prevButtons;       // +0x1c [V]
    uint32_t m_baseButtons;       // +0x20 [V] copied to m_buttons every update
    int32_t  m_wheel;             // +0x24 [V]
    uint8_t  m_moved;             // +0x28 [V] x movement != 0
};

// Jog/shuttle device object (update 0xa476c0; frame block +0x1b30 / +0x1b38). [V]
struct Unk_JogShuttle {
    uint32_t m_pressed;           // +0x00 [V] 15 button bits
    uint32_t m_released;          // +0x04 [V]
    uint32_t m_buttons;           // +0x08 [V]
    uint32_t m_prevButtons;       // +0x0c [V]
    int32_t  field_10;            // +0x10 [V] low 16 bits of the jog word (sign-extended)
    int32_t  field_14;            // +0x14 [V] high 16 bits (shuttle position)
    int32_t  field_18;            // +0x18 [V] steps this frame (signed)
    uint8_t  field_1c;            // +0x1c [V] shuttle just left 0
    uint8_t  pad_1d[3];
    int32_t  m_clockIndex;        // +0x20 [V] clock used for time stamps
    float    m_pressTime[15];     // +0x24 [V]
    float    field_60;            // +0x60 [V] time of the last step
};

// Joypad command definition (value of a DC map keyed by command id).        [V]
struct Unk_JoypadButtonReq {      // 0x10 bytes
    uint64_t m_mask;              // +0x00 [V] engine button bits
    int32_t  m_type;              // +0x08 [V] 1 not held, 2 held, 4 pressed, 8 released
    float    m_time;              // +0x0c [V] seconds (hold time / press buffer / tap)
};
struct Unk_JoypadButtonReqList {
    int32_t              m_count; // +0x00 [V]
    uint32_t             pad_04;
    Unk_JoypadButtonReq *m_items; // +0x08 [V]
};
struct Unk_JoypadIdList {
    int32_t   m_count;            // +0x00 [V]
    uint32_t  pad_04;
    uint32_t *m_ids;              // +0x08 [V] command ids
};
struct Unk_JoypadCommand {
    const Unk_JoypadButtonReqList *m_buttons;  // +0x00 [V]
    uint8_t  m_allButtons;        // +0x08 [V] buttons: all (1) or any (0)
    uint8_t  m_all;               // +0x09 [V] every configured test must pass
    uint8_t  pad_0a[2];
    int32_t  m_stick;             // +0x0c [V] stick index 0/1, -1 = none
    float    m_stickThreshold;    // +0x10 [V]
    uint32_t m_attachmentId;      // +0x14 [V] 0 = none
    float    m_attachmentTime;    // +0x18 [V]
    uint8_t  pad_1c[0x0c];
    const Unk_JoypadIdList *field_28;   // +0x28 [V] commands that disable this one when active
    const Unk_JoypadIdList *m_sub;      // +0x30 [V] sub-commands
    uint8_t  m_allSub;            // +0x38 [V] sub-commands: all (1) or any (0)
};

// Command disable list (0x5c bytes, two in the joypad at +0x184 / +0x1e0).   [V]
struct Unk_JoypadDisableList {
    int32_t  m_mode;              // +0x00 [V] 1: everything but m_ids; 2: only m_ids (a setting)
    uint32_t m_ids[22];           // +0x04 [V]
};
struct Unk_JoypadTimedDisable {   // 8 bytes, 22 at +0x23c
    uint32_t m_id;                // +0x00 [V]
    int32_t  m_until;             // +0x04 [V] clock stamp (sub_0a75080 / sub_0a750e0)
};

// Object attached to a joypad (array at +0x178).  Only slots +0x10..+0x20 used.
struct Unk_Joypad;
class Unk_JoypadAttachment {
public:
    virtual ~Unk_JoypadAttachment();                                       // +0x00/+0x08 INFERRED
    virtual void     vf_10(Unk_Joypad *pad, int a3, float now) = 0;            // +0x10 [V] per-update
    virtual float    vf_18() = 0;                                              // +0x18 [V] time stamp (seconds)
    virtual uint32_t vf_20() = 0;                                              // +0x20 [V] id
    virtual void     vf_28();   // +0x28 [V] reset, default ret at 0x2ef840
};

// Engine joypad (one per port).  Size >= 0x301.  Class name UNRESOLVED.      [V]
struct Unk_Joypad {
    float    m_raw[8];            // +0x000 [V] Unk_PadState sticks (x negated when inverted)
    float    m_accel[3];          // +0x020 [V]
    float    m_accelSmooth[3];    // +0x02c [V] critically damped follow of m_accel
    float    m_accelVel[3];       // +0x038 [V]
    float    field_44;            // +0x044 [V]
    float    m_left[2];           // +0x048 [V] (sticks swapped when the option is set)
    float    m_right[2];          // +0x050 [V]
    float    field_58[3];         // +0x058 [V]
    uint8_t  pad_64[0x0c];
    float    field_70[4];         // +0x070 [V]
    uint8_t  m_touchCount;        // +0x080 [V]
    uint8_t  m_touchId[2];        // +0x081 [V]
    uint8_t  pad_83;
    float    m_touchX[2];         // +0x084 [V]
    float    m_touchY[2];         // +0x08c [V]
    float    field_94[4];         // +0x094 [V] normalised m_accelSmooth (x, y, z, y)
    float    field_a4;            // +0x0a4 [V] acos(x) - pi/2
    float    field_a8;            // +0x0a8 [V] signed acos(z)
    float    field_ac;            // +0x0ac [V] decaying sum of field_a8 changes
    float    m_analog[8];         // +0x0b0 [V] Unk_PadState +0x4e8..+0x504
    uint64_t m_pressed;           // +0x0d0 [V]
    uint64_t m_released;          // +0x0d8 [V]
    uint64_t m_buttons;           // +0x0e0 [V]
    uint64_t m_prevButtons;       // +0x0e8 [V]
    uint8_t  m_port;              // +0x0f0 [V]
    uint8_t  pad_f1[7];
    uint64_t m_blocked;           // +0x0f8 [V] buttons ignored until released
    int32_t  m_clockIndex;        // +0x100 [V]
    uint8_t  pad_104[8];
    float    m_pressTime[22];     // +0x10c [V] seconds, per button bit 0..21
    uint32_t pad_164;
    uint64_t m_disabled;          // +0x168 [V] buttons ignored by commands until released
    uint32_t m_numAttachments;    // +0x170 [V]
    uint32_t pad_174;
    Unk_JoypadAttachment **m_attachments;   // +0x178 [V]
    uint32_t m_mapId;             // +0x180 [V] command map symbol (default 0x75b553ff)
    Unk_JoypadDisableList  m_disable[2];    // +0x184 [V] 0: script, 1: code (DisableCommands)
    Unk_JoypadTimedDisable m_timed[22];     // +0x23c [V]
    uint32_t pad_2ec;
    void   **m_map;               // +0x2f0 [V] LookupPointerOrDefault(m_mapId, NULL)
    void   **m_defaultMap;        // +0x2f8 [V] default map when m_mapId is not the default
    uint8_t  m_suspended;         // +0x300 [V] a setting (id 0x35b0e776); update resets the pad
};

// --- joypad.cpp (TU 1170) ---
void  sub_0a44170(Unk_Joypad *pad);                                        // reset incl. maps
void  sub_0a44230(Unk_Joypad *pad);                                        // reset
void  sub_0a442e0(Unk_Joypad *pad, uint8_t port, int32_t clockIndex);      // init
void  sub_0a444d0(Unk_JoypadDisableList *list);
void  sub_0a44510(Unk_Joypad *pad, uint32_t mapId);
void  sub_0a44570(Unk_Joypad *pad);
void  sub_0a445b0(Unk_Joypad *pad);
void  sub_0a44600(Unk_Joypad *pad, uint32_t mapId);
float sub_0a44670(const Unk_Joypad *pad, uint32_t axis);
struct Unk_StickCalib {                                                     // 12 bytes [V]
    float m_center, m_deadZone, m_scale;
    Unk_StickCalib() : m_center(0.0f), m_deadZone(0.0f), m_scale(1.0f) {}  // INFERRED (static initialiser 0xa47c50)
};
void  sub_0a446e0(Unk_StickCalib *out, const float *raw, float deadZone);
void  sub_0a447e0(const Unk_Joypad *pad, float deadZone);
bool  sub_0a44910(const Unk_Joypad *pad);
void  sub_0a44aa0(Unk_Joypad *pad, bool value, uint32_t priority);
bool  sub_0a44b40(Unk_Joypad *pad, uint32_t cmdId, bool ignoreDisable);
const Unk_JoypadCommand *sub_0a44e30(Unk_Joypad *pad, uint32_t cmdId);
bool  sub_0a44f20(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd);
bool  sub_0a44fe0(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd);
bool  sub_0a455d0(const Unk_Joypad *pad, const Unk_JoypadCommand *cmd);
bool  sub_0a456c0(Unk_Joypad *pad, uint32_t cmdId);
struct Unk_JoypadVec2 { float x, y; };
void  sub_0a457c0(const Unk_Joypad *pad, Unk_JoypadVec2 *out, int32_t stick, float deadZone, float maxValue);
Unk_JoypadAttachment *sub_0a458a0(const Unk_Joypad *pad, uint32_t id);
void  sub_0a45930(Unk_Joypad *pad, uint32_t cmdId);
void  sub_0a45be0(Unk_Joypad *pad, uint32_t cmdId);
float sub_0a45cb0(const Unk_Joypad *pad);
void  sub_0a45ce0(Unk_Joypad *pad, uint64_t mask, float time);
void  sub_0a45d10(Unk_Joypad *pad, uint32_t cmdId);
void  sub_0a45da0(Unk_Joypad *pad, Unk_JoypadVec2 v);
void  DisableCommands(Unk_Joypad *pad, int32_t port, int32_t mode, int32_t priority,
                      const uint32_t *ids, int32_t count);                 // 0x0a45db0 [N]
void  sub_0a45fb0(Unk_JoypadDisableList *list, uint32_t nameId, int32_t mode,
                  const uint32_t *ids, int32_t count);
void  sub_0a46110(Unk_Joypad *pad, float seconds, int32_t unused, const uint32_t *ids, int32_t count);
bool  sub_0a461f0(const Unk_JoypadDisableList *list, uint32_t cmdId);
void  sub_0a46340(void);
void  sub_0a46350(const float *v, float *x, float *y, float *z, float *w);
void  sub_0a46430(float *value, float add);
void  sub_0a46470(const float *v, float *a, float *b);
void  sub_0a464e0(uint64_t *bits);
bool  sub_0a464f0(const uint8_t *ids, const float *pos, int32_t sign);
void  sub_0a46570(Unk_Joypad *pad, const Unk_PadState *state, int32_t a3);  // update
void  sub_0a46ff0(Unk_Joypad *pad, float time);
float sub_0a47030(const Unk_Joypad *pad);
float sub_0a47040(const Unk_Joypad *pad, uint64_t mask);
bool  sub_0a47160(const Unk_Joypad *pad, uint64_t mask, float delay, float period);
float sub_0a47260(float value, float deadZone, float maxValue);
void  sub_0a47290(Unk_Joypad *pad);   // empty
void  sub_0a472a0(void);
void  sub_0a472b0(void);
float sub_0a472c0(const Unk_Joypad *pad);
void  sub_0a472e0(Unk_Mouse *mouse);
void  sub_0a47310(Unk_Mouse *mouse);
void  sub_0a475b0(Unk_JogShuttle *jog, int32_t clockIndex);
void  sub_0a475d0(Unk_JogShuttle *jog);
void  sub_0a475f0(Unk_JogShuttle *jog, uint64_t mask);
void  sub_0a476c0(Unk_JogShuttle *jog);
void  sub_0a47810(Unk_JogShuttle *jog, float now);
float sub_0a478b0(const Unk_JogShuttle *jog, uint64_t mask);
bool  sub_0a47960(const Unk_JogShuttle *jog, uint64_t mask, float delay, float period);

// --- joypad-ps4.cpp (TU 1176) ---
int   sub_0a4d0e0(void);                                                   // user service + pad init
int   sub_0a4d100(void);
void  sub_0a4d110(int32_t port, float a, float b);                         // rumble
void  sub_0a4d160(int32_t port, uint8_t r, uint8_t g, uint8_t b, int32_t priority);  // light bar request
void  UpdatePadLightBar(void);                                             // 0x0a4d190 [N]
void  sub_0a4d280(int32_t port, bool flag);
float sub_0a4d2f0(uint32_t value);                                         // stick byte -> [-1, 1]
struct Unk_PadData;
void  sub_0a4d360(Unk_PadState *out, const Unk_PadData *state, const Unk_PadData *history,
                  int32_t count, uint8_t *pFlag);
int32_t sub_0a4db80(int32_t port);   // read pad 0; callers pass 0 in edi and use eax unextended [V 0x9b4305, 0x9b4322]
void  sub_0a4dcc0(bool close);

// --- TU 1186 (mouse) ---
bool  sub_0a5a950(Unk_MouseState *state);
void  sub_0a5aa20(void);
void  sub_0a5aa30(Unk_MouseState *state);

// --- callees outside ndlib/io (provisional, declared here only) ---
void  sub_02ef510(Unk_JoypadAttachment ***pArray, uint32_t *pCount);       // 0x02ef510 TU 369: creates the attachments
Unk_PadState *sub_09b38d0(uint32_t port);                                  // 0x09b38d0 nd-frame-state.cpp (TU 1064)
bool  sub_0c0e7e0(void *dialog);                                           // 0x0c0e7e0 TU 1411: open message dialog
void  sub_0c0e8e0(void *dialog);                                           // 0x0c0e8e0 TU 1411: sceMsgDialogTerminate thunk
extern uint8_t g_1a926a8[];                                                // TU 1411 .bss: dialog object passed to both
// settings.cpp (TU 1377); the 4-byte and 1-byte copies of one template.
void  sub_0bcba40(int32_t *addr, const int32_t *defaultValue);             // 0x0bcba40 register default (4 bytes)
void  sub_0bcb980(uint8_t *addr, const uint8_t *defaultValue);             // 0x0bcb980 register default (1 byte)
void  sub_0bca5c0(uint32_t nameId, int32_t *addr, const int32_t *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca5c0 timed setting (4 bytes) ['AddTimedSetting' assert]
void  sub_0bca420(uint32_t nameId, uint8_t *addr, const uint8_t *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca420 timed setting (1 byte) ['AddTimedSetting' assert]
// Two more 4-byte copies of the same template (render-1, screen-shot.cpp 0xba41c0): the
// first is called for an int setting, the second for float settings.  Value types [I].
void  sub_0bca4f0(uint32_t nameId, int32_t *addr, const int32_t *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca4f0 ['AddTimedSetting' assert]
void  sub_0bca690(uint32_t nameId, float *addr, const float *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca690 ['AddTimedSetting' assert]
void  sub_0bcb200(uint32_t nameId, void *addr);                            // 0x0bcb200 remove setting
// clock.cpp (TU 1211, recon-proc); not declared in a shared header yet.
void  sub_0a75080(int32_t *pOut, float seconds);                           // 0x0a75080 stamp = now + seconds
bool  sub_0a750e0(const int32_t *pStamp);                                  // 0x0a750e0 stamp reached (expired)
// script-manager.h getter (TU 115 copy): returns the cached symbol value.
struct Unk_ScriptPointer;                                                  // unk/state-script.h
void *sub_00fad40(Unk_ScriptPointer *p);                                   // 0x00fad40 ['get' assert, script-manager.h]

// ===========================================================================
// Section B: file-system-fios2.cpp (TU 1171), TUs 1172, 1173, 1175
// ===========================================================================
// FIOS2 placeholder types (Unk_FiosOpAttr, Unk_FiosStat, ...) live in
// unk/sce-fios2.h; only the engine-side types are declared here.

struct Unk_FiosStat;

// Engine stat record written by sub_0a488c0 / sub_0a48b00 from an Unk_FiosStat.
struct Unk_FileStat {
    int64_t  field_00;   // +0x00 [V] FIOS +0x00 (INFERRED: size)
    uint64_t field_08;   // +0x08 [V] FIOS +0x08 / 1e9 (INFERRED: time stamp in seconds)
    uint64_t field_10;   // +0x10 [V] FIOS +0x10 / 1e9
    uint64_t field_18;   // +0x18 [V] FIOS +0x18 / 1e9
    uint64_t field_20;   // +0x20 not written
    uint64_t field_28;   // +0x28 [V] FIOS +0x28
    uint64_t field_30;   // +0x30 [V] FIOS +0x30
    uint64_t field_38;   // +0x38 not written
    uint64_t field_40;   // +0x40 not written
    uint64_t field_48;   // +0x48 [V] FIOS +0x48
};

// Engine directory entry written by sub_0a484d0 (from an Unk_FiosDirEntry).
struct Unk_DirEntry {
    uint64_t field_00;      // +0x00 [V]
    uint16_t field_08;      // +0x08 [V] FIOS +0x0c
    uint16_t field_0a;      // +0x0a [V] FIOS +0x0e
    uint16_t field_0c;      // +0x0c [V] FIOS +0x10
    char     name[0x100];   // +0x0e [V] strlcpy of the FIOS name
};

// Archive mount record (sub_0a486f0 mount / sub_0a48830 unmount).
struct Unk_ArchiveMount {
    int32_t field_00;       // +0x00 [V] FIOS archive handle
    void   *field_08;       // +0x08 [V] mount buffer (allocated in context 0x42, align 0x80)
    int64_t field_10;       // +0x10 [V] mount buffer size
};

// Completion function stored in the op attribute by PrefetchAsync; called with
// the op handle by the FIOS callback sub_0a49890 [V].
typedef void (*Unk_PrefetchDoneFn)(int32_t op);

// The file-system object.  One instance, g_1743038 (.bss of TU 1171, 0x338 bytes
// up to s_dirBuffer at 0x1743370); also reachable as the qword at g_1524a70+0x28
// (RequestOpen 0x9bab40).  Every TU 1171 entry point takes it in rdi.
// Return convention of the int-returning calls: 0 = success, otherwise an engine
// error code from ErrFromFios (2, 9, 0xd, 0xe, 0x16, 0x1c, 0x1e, 0x3c, 0x55,
// 0x410, 0x8cf10000; INFERRED errno-like values).  Async calls store the FIOS op
// handle in *pOp and return 0; ops are polled with sub_0a495b0 and freed with
// ReleaseOp.  Class name UNRESOLVED.
class Unk_FileSystem {
public:
    // --- TU 1171 (file-system-fios2.cpp) ---
    int  sub_0a47fe0(uint32_t a1);                                         // returns 0 [V]
    bool sub_0a48010(const char *path);                                    // exists (sync)
    int  sub_0a48070(const char *path);                                    // delete file (sync)
    int  OpenDirectorySync(const char *path, int32_t *pDh);                // [N]
    int  sub_0a48470(int32_t dh);                                          // close directory
    int  sub_0a484d0(int32_t dh, Unk_DirEntry *pEntry);                    // read directory entry
    int  sub_0a485b0(const char *path);                                    // create directory
    int  sub_0a48620(const char *path);                                    // delete directory
    bool sub_0a48690(const char *path);                                    // directory exists
    int  sub_0a486f0(const char *archivePath, const char *mountPoint,
                     Unk_ArchiveMount *pMount, bool flag);                 // mount archive
    int  sub_0a48830(Unk_ArchiveMount *pMount);                            // unmount archive
    int  sub_0a488c0(const char *path, Unk_FileStat *pStat);               // stat (sync)
    int  sub_0a489b0(const char *path, int32_t *pFh, uint32_t flags,
                     uint8_t priority);                                       // open (sync); flags O_* style
    int  sub_0a48ab0(int32_t fh);                                          // close (sync)
    int  sub_0a48b00(int32_t fh, Unk_FileStat *pStat);                     // fstat (sync)
    int  sub_0a48c00(int32_t fh, void *buf, int64_t size, int64_t *pRead,
                     uint64_t unused, uint8_t priority);                      // read (sync)
    int  sub_0a48c90(int32_t fh, void *buf, int64_t offset, int64_t size,
                     int64_t *pRead, uint32_t unused, uint8_t priority);      // pread (sync)
    int  sub_0a48d30(int32_t fh, const void *buf, int64_t size, uint8_t priority);   // write (sync)
    int  sub_0a48d90(int32_t fh, const void *buf, int64_t offset, int64_t size,
                     uint8_t priority);                                       // pwrite (sync)
    int  ExistsAsync(const char *path, bool *pExists, int32_t *pOp);      // [N]
    int  StatAsync(const char *path, Unk_FiosStat *pStat, int32_t *pOp);  // [N]
    int  OpenAsync(const char *path, int32_t *pFh, int32_t *pOp, uint32_t flags,
                   uint8_t priority);                                      // [N] (rsi, rdx, rcx=pOp, r8d=flags, r9b)
    int  CloseAsync(int32_t fh, int32_t *pOp);                             // [N]
    int  FstatAsync(int32_t fh, Unk_FiosStat *pStat, int32_t *pOp);        // [N]
    int  ReadAsync(int32_t fh, void *buf, int64_t size, int32_t *pOp,
                   uint64_t unused, uint8_t priority);                        // [N]
    int  PreadAsync(int32_t fh, void *buf, int64_t offset, int64_t size,
                    int32_t *pOp, uint32_t unused, uint8_t priority);         // [N]
    int  WriteAsync(int32_t fh, const void *buf, int64_t size, int32_t *pOp,
                    uint8_t priority);                                        // [N]
    int  PwriteAsync(int32_t fh, const void *buf, int64_t offset, int64_t size,
                     int32_t *pOp, uint8_t priority);                         // [N]
    void sub_0a49580(int32_t op);                                          // cancel op
    int  sub_0a49590(int32_t op);                                          // wait for op, engine error
    bool sub_0a495b0(int32_t op, int *pErr, int64_t *pCount);              // poll op
    void ReleaseOp(int32_t op);                                            // [N]
    int  sub_0a49690(int32_t fh, int64_t offset, int whence, int64_t *pPos);   // seek
    int  sub_0a496d0(int32_t fh, int64_t *pPos);                           // tell
    int  sub_0a49700(int32_t fh, int64_t *pSize);                          // get size
    int  sub_0a49740(int32_t fh, const char **pPath);                      // get path
    int  PrefetchAsync(const char *path, int64_t offset, int64_t size, uint8_t priority,
                       Unk_PrefetchDoneFn fn);                             // [N]
    bool sub_0a498d0(const char *path, int64_t size);                      // on-HDD query (DiscMap)

    // --- TU 1184 (file-system-ps4.cpp, Section C owner) ---
    // Called by TU 1171 with NULL or a pointer to the handle just used.
    // UNRESOLVED: role (it calls a function pointer at +0x08 once, guarded by
    // sub_09b32f0() and two .bss flags).  Section C may refine this prototype.
    void sub_0a5a480(const int32_t *pHandle);

    // --- data ---
    uint8_t  pad_000[0x318];   // UNRESOLVED; TU 1184 init (0xa59e90) writes +0x08 (via r13?), +0x318, +0x320
    int64_t  field_318;        // +0x318 [V] PrefetchAsync: maximum read length (scratch buffer size)
    void    *field_320;        // +0x320 [V] PrefetchAsync: scratch read buffer
    uint8_t  pad_328[0x10];    // to 0x338 (next .bss object at 0x1743370)
};

extern Unk_FileSystem g_1743038;   // TU 1171 .bss: the file system object

// Free functions of TU 1171.
void        ResolvePath(const char *originalPath, char *resolvedPath, size_t maxPathLen);   // 0x0a47e60 [N]
int         ErrFromFios(int fiosErr);                                          // 0x0a480e0 [N]
const char *sub_0a499b0(int err);                                              // 0x0a499b0 error-code text

// TU 1175: small text-file writer on top of Unk_FileSystem (sync open/write/close).
// Class name UNRESOLVED.
class Unk_FileWriter_a4cd20 {
public:
    explicit Unk_FileWriter_a4cd20(Unk_FileSystem *pFs);   // C2 0x0a4cd20 / C1 0x0a4cd30
    void sub_0a4cd40(Unk_FileSystem *pFs, const char *path);   // bind + open (O_WRONLY|O_CREAT|O_TRUNC)
    void sub_0a4cd80(const char *path);                       // close if open, then open
    void sub_0a4cde0();                                       // close
    void sub_0a4ce10(const char *fmt, ...);                   // formatted write (0x1000-byte buffer)

    Unk_FileSystem *m_pFs;   // +0x00 [V]
    int32_t         m_fh;    // +0x08 [V] 0 when closed
};

// TU 1172: JSON parser.  The code matches the structure, error codes and buffer
// sizes of the BSD-licensed "JSON_parser.c" (JSON_checker derivative by
// Jean Gressmann); names are library-match.  Placeholder struct names.
struct Unk_JsonValue {            // [V] 16 bytes, filled by TU 1172 before the callback
    union {
        long long integer_value;            // type 5 (sscanf "%lld")
        double    float_value;              // type 6 (strtod), unless floats handled manually
        struct {
            const char *value;              // types 6 (manual), 10 (string), 11 (key)
            size_t      length;
        } str;
    } vu;
};
typedef int (*Unk_JsonCallback)(void *ctx, int type, const Unk_JsonValue *value);
struct Unk_JsonConfig {           // 0x20 bytes, init_JSON_config fills it
    Unk_JsonCallback callback;              // +0x00
    void            *callback_ctx;          // +0x08
    int32_t          depth;                 // +0x10 default 0x7f; <= 0 means unlimited
    int32_t          allow_comments;        // +0x14
    int32_t          handle_floats_manually;// +0x18
    int32_t          pad_1c;
};
struct Unk_JsonParser;
void            init_JSON_config(Unk_JsonConfig *config);                       // 0x0a4a0a0
Unk_JsonParser *new_JSON_parser(const Unk_JsonConfig *config);                  // 0x0a49ea0
void            delete_JSON_parser(Unk_JsonParser *jc);                         // 0x0a49e50
int             JSON_parser_char(Unk_JsonParser *jc, int next_char);            // 0x0a4a0c0
int             JSON_parser_done(Unk_JsonParser *jc);                           // 0x0a4b080
int             JSON_parser_is_legal_white_space_string(const char *s);         // 0x0a4b0c0
int             JSON_parser_get_last_error(Unk_JsonParser *jc);                 // 0x0a4b110

// TU 1173: compiled-out tools connection.  g_1754370 (0x84 bytes of .bss before
// the TU 1173 command registrars) is passed as rdi to the empty sub_0a4b350 by 9
// callers with (text, "cmdfromgametotools" or NULL).  INFERRED: object + method.
struct Unk_1754370 {
    void sub_0a4b350(const char *text, const char *channel);   // 0x0a4b350, empty body
    uint8_t pad_00[0x84];
};
extern Unk_1754370 g_1754370;

// Console command registration (TU 1052, no source path; provisional).  Fills one
// 0x38-byte entry of the table at 0x16fe960: name[32] at +8, handler +0x28,
// handler argument +0x30, flag +0x38.  The first argument (a 1-byte registrar
// object) is not read.  Most callers pass (handler, NULL); script-manager.cpp
// (0xbc3730) passes (NULL, fn), so +0x28 and +0x30 are two alternative pointers.
typedef void (*Unk_CmdHandler)(void);
void sub_09ada40(void *rec, const char *name, Unk_CmdHandler handler, void *arg, bool flag);   // 0x09ada40

// gamelib/level/game-loading.cpp (TU 770; provisional, owner recon-level): true when
// two 16-byte .bss values (0x1644000 / 0x1644010, low 36 bits of the second qword)
// differ.  Gate of the DiscMap query sub_0a498d0.
bool sub_0791870(void);   // 0x0791870

// ===========================================================================
// Section C: snd-streaming.cpp (TU 1169), prefetch.cpp (TU 1174),
//            file-system-ps4.cpp (TU 1184), TUs 1177, 1178
// ===========================================================================

// --- C.0 Engine file-system object (class Unk_FileSystem, Section B) --------
// TU 1184 (file-system-ps4.cpp) touches two members that Section B keeps inside
// pad_000; these accessors name them without changing Section B's layout.
typedef void (*Unk_FsHookFn)(void);   // [V] called through +0x08 with no arguments
static inline uint8_t &Unk_FsInitFlag(Unk_FileSystem *fs)     // +0x01 [V] set by Init 0xa59e90, cleared by 0xa5a400
{
    return fs->pad_000[0x01];
}
static inline Unk_FsHookFn &Unk_FsHook(Unk_FileSystem *fs)    // +0x08 [V] Init's 7th argument, called by 0xa5a480
{
    return *reinterpret_cast<Unk_FsHookFn *>(&fs->pad_000[0x08]);
}

// --- C.1 Other external callees (provisional) -------------------------------
// Object at g_1520720 (pointer in .data, used by ~50 functions); only slot
// +0x38 (returns bool) is used here.  Type and role UNRESOLVED.
struct Unk_1520720;
struct Unk_1520720_vtbl {
    void *slot_00[6];                                  // +0x00 .. +0x28
    int (*slot_30)(Unk_1520720 *self, void *pOut, int *pStatus); // +0x30 [V] movie-rendering.cpp: next movie frame (0 = ok) [I]
    bool (*slot_38)(Unk_1520720 *self);                // +0x38 [V]
};
struct Unk_1520720 {
    const Unk_1520720_vtbl *vtbl;
};
extern Unk_1520720 *g_1520720;
// Scream audio library (prebuilt, above 0xcd1d8c): not reconstructed.
void  sub_0d37d40(void);                   // [I] library lock (paired with sub_0d37d50)
void  sub_0d37d50(void);
void *sub_0d66390(int id);                 // [I] stream lookup by id; NULL when gone
struct Unk_SndStreamFileFuncs;
void  sub_0db0420(const Unk_SndStreamFileFuncs *funcs);  // [I] register file callbacks (NULL: unregister)

// --- C.2 snd-streaming.cpp (TU 1169) ----------------------------------------
// 48 stream contexts of 0x28 bytes at g_173f690, guarded by g_173f670.
struct Unk_SndStreamContext {
    int32_t  field_00;   // +0x00 [V] key (0 = free)
    int32_t  field_04;   // +0x04 [V] 2 on acquire
    void    *field_08;   // +0x08 [V] array, delete[]d under memory context 0x27
    int32_t  field_10;   // +0x10 [V]
    int32_t  pad_14;
    void    *field_18;   // +0x18 [V] array, delete[]d under memory context 0x27
    int32_t  field_20;   // +0x20 [V]
    int32_t  pad_24;
};
// 48 bitstream records of 0x108 bytes at g_173fe20 (async file handles).
struct Unk_SndBitstream {
    int32_t  field_000;           // +0x000 [V] file handle (0 = not open)
    int32_t  field_004;           // +0x004 [V] pending open op
    int32_t  m_apReadOps[64];     // +0x008 [N] pending read op per buffer id (assert text)
};
// Callback table passed to sub_0db0420 (12 pointer slots, slot +0x08 NULL).
struct Unk_SndStreamFileFuncs {
    void *slot[12];
};
typedef void (*Unk_SndContextReleaseFn)(int key);
extern Unk_SndContextReleaseFn g_173f640;   // [V] read by 0x707790
void                  sub_0a42c40(void);
void                  sub_0a42cc0(void);
void                  sub_0a42d70(void);
void                  sub_0a42da0(void);
int                   sub_0a42dd0(void);
Unk_SndStreamContext *sub_0a42e90(int key);
Unk_SndStreamContext *sub_0a42f10(int key);
void                  sub_0a43050(int key);
void                  sub_0a43130(void);
void                  sub_0a43220(void);

// --- C.3 prefetch.cpp (TU 1174) ---------------------------------------------
struct Unk_PackageMgr;   // unk/ndlib-memory.h (g_1754d68)
struct Unk_PrefetchPriority {   // enumerator names from the name table at 0x14ec420 [N]
    enum { kVeryLow = 0, kLow = 1, kMedium = 2, kHigh = 3, kCritical = 4, kNow = 5 };
};
struct Unk_PrefetchEntry {          // 0x10 bytes
    uint32_t    field_00;           // +0x00 [V] bytes read so far
    uint8_t     field_04;           // +0x04 [V] read size 0x7fffffff instead of 0x80000
    int8_t      field_05;           // +0x05 [V] priority (kVeryLow..kNow)
    uint8_t     field_06;           // +0x06 [V] PrefetchFile argument 4
    uint8_t     field_07;           // +0x07 [V] folder index
    const char *field_08;           // +0x08 [V] file name (in the filename buffer)
};
struct Unk_Prefetcher {             // g_1525260, 0x790 bytes [V]
    int32_t            field_000;   // +0x000 [V] entry being read, -1 none
    int32_t            field_004;   // +0x004 [V] its priority
    uint64_t           field_008;   // +0x008 [V] rdtsc when its first read started
    uint8_t            field_010;   // +0x010 [V] abort request (higher priority queued)
    uint8_t            pad_011[7];
    Unk_PrefetchEntry *field_018;   // +0x018 [V]
    uint32_t          *field_020;   // +0x020 [V] string id per entry
    uint64_t           field_028[94];  // +0x028 [V] used-entry bits
    uint32_t           field_318;   // +0x318 [V] entry capacity
    uint32_t           pad_31c;
    Unk_FileSystem    *field_320;   // +0x320 [V]
    Unk_PackageMgr    *field_328;   // +0x328 [V] stored only
    uint32_t           field_330;   // +0x330 [V] cleared only
    char               field_334[0x400];  // +0x334 [V] path prefix
    int32_t            field_734;   // +0x734 [V] strlen(prefix)
    uint8_t            field_738;   // +0x738 [V] Init argument 5
    bool               m_prefetchMutexInitialized;  // +0x739 [N]
    uint8_t            pad_73a[6];
    uint64_t           field_740[4];  // +0x740 [V] Unk_Mutex (corelib mutex-ps4.h); 16-byte alignment checked at run time [V 0xa4b62d]
    uint32_t           m_numFolders;      // +0x760 [N]
    uint32_t           m_maxFolders;      // +0x764 [N]
    char             (*field_768)[128];   // +0x768 [V] folder names
    char              *field_770;         // +0x770 [V] file-name buffer
    uint32_t           m_maxFilenames;    // +0x778 [N]
    uint32_t           m_offsetFilenames; // +0x77c [N]
    uint32_t           field_780;         // +0x780 [V] high-water of m_offsetFilenames
    uint8_t            pad_784[0xc];
};
extern Unk_Prefetcher g_1525260;    // defined outside TU 1174 (in .data)
extern bool           g_15259f0;    // [V] 1 in .data: skip the prefix check
extern uint32_t       g_17543f8;    // [V] high-water of queued entries
extern bool           g_17543fc;    // [V] print prefetch statistics
void        sub_0a4b5e0(Unk_Prefetcher *self);
void        sub_0a4b690(Unk_Prefetcher *self, Unk_FileSystem *fs, Unk_PackageMgr *pkgMgr,
                        const char *prefix, bool flag);
void        sub_0a4ba50(Unk_Prefetcher *self);
int         PrefetchFile(Unk_Prefetcher *self, const char *path, int priority, uint8_t a4, bool a5);
bool        sub_0a4bf50(Unk_Prefetcher *self, const char *path, int index, uint32_t bytes);
int         sub_0a4c0d0(const Unk_Prefetcher *self);
void        sub_0a4c3b0(Unk_Prefetcher *self, int minPriority);
int         sub_0a4ca30(Unk_Prefetcher *self, const char *path);

// --- C.4 file-system-ps4.cpp (TU 1184) --------------------------------------
extern uint8_t *g_1757b18;          // [V] RAM-cache memory past the sound cache (read by 0x83ec90)
void sub_0a59e90(Unk_FileSystem *self, bool a1, bool a2, uint32_t a3, uint32_t a4, uint64_t a5,
                 Unk_FsHookFn hook);
void sub_0a5a400(Unk_FileSystem *self);
void sub_0a5a410(Unk_FileSystem *self);
// sub_0a5a480 is declared as a member of Unk_FileSystem in Section B.

// --- C.5 TU 1177 / TU 1178 ----------------------------------------------------
void sub_0a4e2e0(char *path, char sep);
int  sub_0a4e7f0(const char *dst, const char *src, int chunkSize, void *buffer, bool keepTime);
int  sub_0a4ea40(const char *dir);
int  sub_0a4eae0(void);
int  sub_0a4eb00(const char *path);

// ===========================================================================
// Section D: loadingheap.cpp (1181), loadingheap-util.cpp (1179),
//            package-util.cpp (1180), TU 1182, package-mgr.cpp (1183),
//            streaming-state.cpp (1185), package.cpp (1187)
// ===========================================================================
// Names with [N] come from assert / message texts of these TUs: LoadingHeap,
// s_PageSize, g_loadingHeap, Package, PakPageHdr, m_maskAlloc,
// m_owningPackageIndex, kInvalidPackageIndex, m_pageSize, m_pageCt,
// m_currentPage, m_loadingHeapNumPages, m_status, kPackageStatus*,
// m_numStreamingSystems, kMaxStreamingSystems, g_packageMgr.  The type names
// keep the project placeholders (Unk_LoadingHeap, Unk_Package) because other
// TUs already use them; the original class names are noted beside them.

#include "../../shared/corelib/containers/fixedsizeheap.h"   // FixedSizeHeap (TU 1474)
#include "unk/memory.h"                                       // Unk_SpinLock (Unk_PackageLock)

struct Unk_AllocContext;    // unk/startup.h
struct Unk_Package;
struct Unk_PackageMgr;

// --- D.1 Loading heap (loadingheap.cpp, TU 1181) ------------------------------
// Original class 'LoadingHeap' [N] ("LoadingHeap::Alloc() - ..." messages).
// Three fixed-size heaps of s_PageSize (1 MiB) pages, page-aligned (0x1000):
// the standard heap (standard + extra pages, see sub_0a4fc00), the overflow
// heap and the debug page heap.  All three are constructed by the static
// initialiser; only the standard heap is Init'ed in this TU.  Every allocation
// entry point takes the mutex g_1754d30 (loadingheap.cpp).  0x108 bytes.
struct Unk_LoadingHeap
{
    FixedSizeHeap m_mainHeap;       // +0x000 [V] [I name] standard pages ("standard level loading heap")
    FixedSizeHeap m_overflowHeap;   // +0x050 [V] [I name] used when g_1525a40 > 0 ("overflow heap")
    FixedSizeHeap m_debugHeap;      // +0x0a0 [V] [I name] AllocDebug ("debug page heap")
    bool          field_f0;         // +0x0f0 [V] last Alloc went past the standard pages / used the overflow heap
    uint8_t       pad_f1[3];
    uint32_t      field_f4;         // +0x0f4 [V] peak standard pages in use (sub_0a50190)
    uint32_t      field_f8;         // +0x0f8 [V] peak overflow pages in use (sub_0a501b0; reset by sub_0a501e0)
    int32_t       field_fc;         // +0x0fc [V] peak debug pages in use (sub_0a501a0)
    uint32_t      field_100;        // +0x100 [V] peak total minus sub_0a58e70() (sub_0a501c0)
    uint32_t      pad_104;
};

extern Unk_LoadingHeap g_1754c10;   // g_loadingHeap [N] ('g_loadingHeap.s_PageSize')
extern int32_t g_1754d18;           // LoadingHeap::s_PageSize [N]; 0x100000 after sub_0a4fc00
extern int32_t g_1754d1c;           // [V] standard pages (size1 / 1 MiB) [I]
extern int32_t g_1754d20;           // [V] extra pages in the standard heap (size2 / 1 MiB) [I]
extern int32_t g_1754d24;           // [V] debug pages (size4 / 1 MiB) [I]
extern int32_t g_1525a40;           // [V] overflow pages (size3 / 1 MiB); .data, initially 10

// Visitor of the heaps (FixedSizeHeap::sub_0c64d70).  The visitors of this
// subsystem test only the low byte of the third argument (`test dil/sil`), so
// they are written with a bool and cast to Unk_FixedSizeHeapVisitFn.
typedef void (*Unk_LoadingHeapPageFn)(void *pPage, void *pUserData, bool isFree);

void     sub_0a4fc00(Unk_LoadingHeap *self, uint32_t size0, uint32_t size1, const Unk_AllocContext *ctx0,
                     uint32_t size2, uint32_t size3, const Unk_AllocContext *ctx2);   // Init [I]
void    *sub_0a4fd40(Unk_LoadingHeap *self);                     // Alloc [N] one page
int32_t  sub_0a4fed0(const Unk_LoadingHeap *self);               // standard pages in use
int32_t  sub_0a4fef0(const Unk_LoadingHeap *self);               // overflow pages in use
void    *sub_0a4ff20(Unk_LoadingHeap *self);                     // AllocDebug [N] one debug page
int32_t  sub_0a50000(const Unk_LoadingHeap *self);               // debug pages in use
void     sub_0a50020(Unk_LoadingHeap *self, void *p);           // free a page (any of the three heaps)
void    *sub_0a500b0(Unk_LoadingHeap *self, const void *p);     // page containing p
uint64_t sub_0a50110(const Unk_LoadingHeap *self, const void *p);   // standard page index of p
int32_t  sub_0a50130(const Unk_LoadingHeap *self);
int32_t  sub_0a50140(const Unk_LoadingHeap *self);
int32_t  sub_0a50160(const Unk_LoadingHeap *self);
int32_t  sub_0a50180(const Unk_LoadingHeap *self);               // debug page count
uint32_t sub_0a50190(const Unk_LoadingHeap *self);               // field_f4
int32_t  sub_0a501a0(const Unk_LoadingHeap *self);               // field_fc
uint32_t sub_0a501b0(const Unk_LoadingHeap *self);               // field_f8
uint32_t sub_0a501c0(const Unk_LoadingHeap *self);               // field_100
bool     sub_0a501d0(const Unk_LoadingHeap *self);               // overflow pages were ever used
void     sub_0a501e0(Unk_LoadingHeap *self);                     // field_f8 = 0
bool     sub_0a501f0(Unk_LoadingHeap *self, const void *p);     // p inside one of the heaps
bool     sub_0a50260(const Unk_LoadingHeap *self, int32_t numPages);   // more than numPages free
void     sub_0a50280(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData);   // visit standard
void     sub_0a50290(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData);   // visit overflow
void     sub_0a502b0(Unk_LoadingHeap *self, Unk_FixedSizeHeapVisitFn fn, void *pUserData);   // visit debug
struct Unk_WindowContext;
void     sub_0a502c0(Unk_LoadingHeap *self, Unk_WindowContext *ctx);   // draw the standard-heap bar

// --- D.2 loadingheap-util.cpp (TU 1179) ---------------------------------------
void sub_0a4ed60(uint32_t channel);   // print every page of the three heaps on a message channel
void LoadingHeapPageDisplayFunctor(void *pPage, void *pUserData, bool isFree);   // [N] (user data = channel)
void sub_0a4efa0(void);               // empty; called before the out-of-memory asserts

// --- D.3 Package page / pak file formats (package.cpp, package-util.cpp) ------
// A loaded page is 1 MiB (one loading-heap page) cut into 64 sub-pages of
// 16 KiB (kSubpageSize, 'kSubpageSizeMask' [N] = 0x3fff).  Every used range of
// sub-pages starts with a PakPageHdr [N]; bit i of its m_maskAlloc [N] covers
// sub-page i of the page, so a header's range is the first run of set bits.
// The headers of one page tile it: the OR of their masks is all ones and no
// two masks overlap ('andMask.AreAllBitsClear()', 'mask.AreAllBitsSet()').
// A free range has m_owningPackageIndex == kInvalidPackageIndex (-1) [N].

struct Unk_PakPageMask                  // 64-bit bit array [I] (original type UNRESOLVED)
{
    uint64_t m_bits;                    // +0x00 [V]
    static uint32_t GetMaxBitCount() { return 64; }   // [N] method name (assert text)
    bool AreAllBitsSet() const { return m_bits == ~(uint64_t)0; }   // [N] method name
    bool AreAllBitsClear() const { return m_bits == 0; }            // [N] method name
};

#pragma pack(push, 4)
struct Unk_PakItemRef                   // 16 bytes, 4-byte aligned inside the header [V]
{
    uint64_t field_00;                  // +0x00 [V] relocated by sub_0a4f610 (+= page header)
    int32_t  m_offset;                  // +0x08 [V] [I name] item = (U8*)pageHdr + m_offset
    int32_t  pad_0c;
};
struct Unk_PakPageHdr                   // original 'PakPageHdr' [N]; 0x24 bytes
{
    enum { kInvalidPackageIndex = -1 }; // [N]
    Unk_PakPageMask m_maskAlloc;        // +0x00 [V] [N]
    int32_t  m_owningPackageIndex;      // +0x08 [V] [N] Unk_Package::field_038 of the owner
    int32_t  m_pageSize;                // +0x0c [V] [N] bytes used from the header on
    uint8_t  field_10;                  // +0x10 [V] page type: 0 MAIN, 1 DEBUG, 2 VRAM, 3 OTHER,
                                        //       4 TEMP (name table at 0x14ec450)
    uint8_t  pad_11;
    uint16_t field_12;                  // +0x12 [V] number of item refs
    Unk_PakItemRef field_14[1];         // +0x14 [V] item refs (field_12 of them)
};
#pragma pack(pop)

// Resource item inside a page (data-loading.cpp: Unk_ResItem).
struct Unk_ResItem
{
    uint64_t field_00;                  // +0x00 [V] name string, relocated
    uint64_t field_08;                  // +0x08 [V] type string, relocated
    uint64_t field_10;
    uint32_t field_18;                  // +0x18 [V] StringToStringId(name)
    uint32_t field_1c;                  // +0x1c [V] StringToStringId(type); 0 = none
};

// Item table of a pak (location: Unk_PakHdr field_08/0c, Unk_Package field_228).
struct Unk_PakItemLoc { int32_t m_page; int32_t m_offset; };   // [V] page index, offset in that page
struct Unk_PakItemTable
{
    uint8_t        pad_00[0x20];
    int32_t        field_20;            // +0x20 [V] item count
    int32_t        pad_24;
    Unk_PakItemLoc field_28[1];         // +0x28 [V]
};

// Pak file header (start of the first page of a pak file).  Accepted by
// sub_0a4f710 when the file is >= 0x2c bytes, field_00 == 0xa79 and
// m_pageCt <= 100.
struct Unk_PakHdr
{
    uint16_t field_00;                  // +0x00 [V] magic 0xa79
    uint16_t pad_02;
    int32_t  field_04;                  // +0x04 [V] byte size covered by the pages
    int32_t  field_08;                  // +0x08 [V] item table: page-entry index
    int32_t  field_0c;                  // +0x0c [V] item table: offset in that page
    int32_t  m_pageCt;                  // +0x10 [V] [N] number of pages
    int32_t  field_14;                  // +0x14 [V] offset of the page entries (from page 0)
    int32_t  field_18;                  // +0x18 [V] number of pointer-fixup lists (8 accepted)
    int32_t  field_1c;                  // +0x1c [V] offset of the fixup-list table (from page 0)
    int32_t  field_20;                  // +0x20 [V] VRAM bytes that follow the pages (package-mgr.cpp)
    int32_t  field_24;                  // +0x24 [V] VRAM table: page-entry index (package-mgr.cpp)
    int32_t  field_28;                  // +0x28 [V] VRAM table: offset in that page (package-mgr.cpp)
};
struct Unk_PakPageEntry                 // 12 bytes [V]
{
    int32_t field_00;                   // +0x00 [V] offset of the page's PakPageHdr from the pak header
                                        //       (= its file offset when the pak is streamed)
    int32_t field_04;                   // +0x04 [V] 'pageEntry.m_pageSize' [N] (package-mgr.cpp asserts)
    int32_t field_08;                   // +0x08 [V] low byte: page type (1 DEBUG, 4 TEMP; package-mgr.cpp)
};
struct Unk_PakFixupList { int32_t m_page; int32_t m_offset; int32_t m_count; };   // 12 bytes [V]
struct Unk_PakFixup { int16_t m_srcPage; int16_t m_dstPage; int32_t m_offset; };  // 8 bytes [V]

// --- D.4 package-util.cpp (TU 1180) ----------------------------------------------
Unk_PakPageEntry *GetPakHdrPageEntry(const Unk_PakHdr *pPakHdr, uint8_t *const *pages, uint32_t index);   // [N]
void FreePage(Unk_PakPageHdr *subPage);      // [N]
void ValidatePage(Unk_PakPageHdr *page);     // [N]
void sub_0a4f610(Unk_PakPageHdr *pageHdr);   // relocate the item refs / items of one page
bool sub_0a4f680(const Unk_PakHdr *pPakHdr, uint8_t *const *pages, Unk_PakPageHdr *const *pageHdrs);
bool sub_0a4f710(Unk_PakHdr *pPakHdr, uint64_t size);   // validate + relocate a pak held in one block
bool sub_0a4f970(Unk_PakHdr *pPakHdr, uint64_t size, Unk_ResItem **pItems, int64_t maxItems,
                 int64_t *pNumItems);

// --- D.5 Package (package.cpp, TU 1187) -------------------------------------------
// Original class 'Package' [N].  0x2a8 bytes (records of package-mgr.cpp).
enum Unk_PackageStatus                  // names from the table at 0x14ec500 [N]
{
    kPackageStatusEmpty = 0, kPackageStatusInvalid, kPackageStatusWanted,
    kPackageStatusDoesFileExists, kPackageStatusOpenFile, kPackageStatusLoadingPakHeader,
    kPackageStatusLoadingHeader, kPackageStatusLoadingPages, kPackageStatusLoadingVram,
    kPackageStatusDataIsLoaded, kPackageStatusDoingLogin, kPackageStatusLoaded,
    kPackageStatusStalledByReplay, kPackageStatusDoingLogout, kPackageStatusWaitingForUnload,
    kPackageStatusCount                 // [N] 15
};

struct Unk_PkgHashEntry { uint32_t m_key; uint32_t pad_04; void *m_value; };   // [V] key 0 = empty
struct Unk_PkgHashTable
{
    uint8_t           pad_00[0x2c];
    int32_t           field_2c;         // +0x2c [V] bucket count
    Unk_PkgHashEntry *field_30;         // +0x30 [V] buckets (open addressing, linear probe)
};

typedef void *(*Unk_PkgItemFn)(void *, void *);   // same type as in data-loading.cpp

struct Unk_PackageField30               // [V] object at Unk_Package+0x30, cleared on reset
{
    uint64_t field_00;
    uint16_t field_08;
};

struct Unk_PackageOwner;                 // D.8: the object passed to RequestPackage

struct Unk_Package
{
    uint32_t          m_currentPage;    // +0x000 [V] [N] entries of field_008 in use
    uint32_t          field_004;        // +0x004 [V] page AllocateLoginData used last
    Unk_PakPageHdr  **field_008;        // +0x008 [V] page headers ('m_pageHdrs' [N], m_loadingHeapNumPages entries)
    int32_t           field_010;        // +0x010 [V] bytes of the pak consumed when the pages were done (package-mgr.cpp)
    int32_t           m_loadingHeapNumPages;   // +0x014 [V] [N] capacity of field_008
    Unk_PkgHashTable *field_018;        // +0x018 [V]
    int32_t           m_status;         // +0x020 [V] [N] Unk_PackageStatus
    uint8_t           field_024;        // +0x024 [V] flags: bit 0 loaded through the blocking load
                                        //       (sub_0a580e0), bit 2 'actor' package (RequestPackage),
                                        //       bit 3 prefetch issued (IsLoadQueuePrefetched), bit 4 cleared on reset
    uint8_t           pad_025[3];
    const Unk_PackageOwner *field_028;  // +0x028 [V] owner passed to RequestPackage (kind == 2: actor)
    Unk_PackageField30 *field_030;      // +0x030 [V] kept across resets (its fields are cleared)
    int32_t           field_038;        // +0x038 [V] package index (PakPageHdr::m_owningPackageIndex)
    uint32_t          field_03c;        // +0x03c generation id (level.cpp; per-slot counter of package-mgr.cpp)
    char              field_040[0x80];  // +0x040 'm_nickName' [N] (the requested name; < 128 chars)
    uint32_t          field_0c0;        // +0x0c0 [V] StringToStringId(field_040)
    char              field_0c4[0x80];  // +0x0c4 [V] pak file name (Package::kMaxPakFileNameLength [N] = 128)
    uint32_t          field_144;        // +0x144 [V] StringToStringId(field_0c4)
    bool              field_148[4];     // +0x148 [V] ExistsAsync results: dir B .pak, dir A .pak,
                                        //       dir B -tstrm.pak, dir A -tstrm.pak (package-mgr.cpp)
    bool              field_14c;        // +0x14c [V] open from dir A (game config +0x1998) instead of dir B (+0x1598)
    bool              field_14d;        // +0x14d [V] open the -tstrm.pak variant
    uint8_t           field_14e;        // +0x14e [V] has TEMP pages; cleared on reset
    uint8_t           pad_14f;
    int32_t           field_150[4];     // +0x150 [V] pending ExistsAsync ops (same order as field_148)
    int32_t           field_160;        // +0x160 [V] 'm_openfileOp' [N] pending OpenAsync op
    uint32_t          field_164;        // +0x164 [V] pending reads in field_168
    int32_t           field_168[32];    // +0x168 [V] pending PreadAsync ops, oldest first
    int32_t           field_1e8;        // +0x1e8 [V] 'm_fileHandle' [N]; cleared by Unload
    int32_t           field_1ec;        // +0x1ec [V] 'm_framesUntilUnload' [N]
    int32_t           field_1f0;        // +0x1f0 [V] header pages in field_250
    int32_t           field_1f4;        // +0x1f4 [V] header pages, then pages read so far
    int32_t           field_1f8;        // +0x1f8 [V] VRAM bytes still to stream (TU 1182: subtracted from field_240)
    uint32_t          pad_1fc;
    uint64_t          field_200;        // +0x200 [V] rdtsc when the file lookup started
    uint64_t          field_208;        // +0x208 [V] rdtsc when the file was closed
    uint64_t          field_210;        // +0x210 [V] rdtsc when the login started
    int32_t           field_218;        // +0x218 [V] 'm_loadedPageCt' [N] (TU 1182)
    int32_t           field_21c;        // +0x21c [V] login items done (DoLogin)
    // +0x220: copy of the 0x2c-byte pak header (Unk_PakHdr) read by the
    // LoadingPakHeader step; the members keep their names from before.
    uint16_t          field_220;        // +0x220 [V] Unk_PakHdr::field_00 (magic 0xa79)
    uint8_t           field_222;        // +0x222 [V] Unk_PakHdr::pad_02 low byte: bit 0 = no VRAM part
    uint8_t           pad_223;
    int32_t           field_224;        // +0x224 [V] Unk_PakHdr::field_04
    Unk_PakItemLoc    field_228;        // +0x228 [V] item table location (Unk_PakHdr::field_08/0c)
    int32_t           field_230;        // +0x230 [V] pak pages (Unk_PakHdr::m_pageCt)
    int32_t           field_234;        // +0x234 [V] Unk_PakHdr::field_14
    int32_t           field_238;        // +0x238 [V] Unk_PakHdr::field_18 (8 fixup lists expected)
    int32_t           field_23c;        // +0x23c [V] Unk_PakHdr::field_1c
    int32_t           field_240;        // +0x240 [V] VRAM bytes (Unk_PakHdr::field_20; TU 1182)
    Unk_PakItemLoc    field_244;        // +0x244 [V] VRAM table location (Unk_PakHdr::field_24/28)
    uint32_t          pad_24c;
    void             *field_250[8];     // +0x250 [V] whole loading-heap pages (header pages) freed by Unload
    int32_t           field_290;        // +0x290 [V] request count (RequestPackage ++, LogoutPackage --)
    uint32_t          pad_294;
    void             *field_298;        // +0x298 [V] argument of the unload callback g_1757b20 (the VRAM table)
    int32_t           field_2a0;        // +0x2a0 [V] header bytes still to read
    uint32_t          pad_2a4;

    // package.cpp (TU 1187)
    static Unk_PakPageHdr *sub_0a5ad10(Unk_PakPageHdr *subPage);   // next sub-page header
    static uint32_t        PageMaxSize(const Unk_PakPageHdr *subPage);   // [N] 0xa5adf0
    static int32_t         GetSubPages(Unk_PakPageHdr *page, Unk_PakPageHdr **pSubPages);   // [N]
    static uint8_t        *sub_0a5b070(Unk_PakPageHdr *subPage);   // data after the header
    static void            InitializePageAsFree(Unk_PakPageHdr *page);   // [N]
    static Unk_PakPageHdr *AllocateFromSubPage(Unk_PakPageHdr *subPage, uint32_t size,
                                               Unk_Package *pPackage);   // [N]
    static void            PageMask(Unk_PakPageHdr *pageHdr);   // [N]
    void   sub_0a5b5f0();
    void   sub_0a5b610(int32_t numPages, Unk_PackageField30 *p30);   // allocate the page table
    void   sub_0a5b660();                                       // reset
    void   Unload();                                            // [N]
    void  *AllocateLoginData(uint32_t numBytes, uint32_t align);   // [N]
    void  *sub_0a5c3a0(uint32_t key) const;
    Unk_ResItem *sub_0a5c430(uint32_t typeId, const Unk_ResItem *pPrev) const;
    Unk_ResItem *sub_0a5c4f0(uint32_t typeId) const;            // only when kPackageStatusLoaded
    Unk_ResItem *sub_0a5c560(uint32_t typeId) const;
    void   sub_0a5c5d0();                                       // free the TEMP pages
    static const char *GetStatusString(int32_t status);         // [N]
};

void sub_0a5b5c0(void);   // empty
void sub_0a5b5d0(Unk_PkgItemFn fn0, Unk_PkgItemFn fn1, Unk_PkgItemFn fn2);   // set the three callbacks

// package.cpp .bss, shared with package-mgr.cpp (TU 1183).
extern Unk_PkgItemFn g_1757b20;   // called by Unload with (package, field_298)
extern Unk_PkgItemFn g_1757b28;   // login item callback (package, item, page header), DoLogin
extern Unk_PkgItemFn g_1757b30;   // logout item callback (package, item), DoLogout / LogoutPackage
// Spin lock of AllocateLoginData; package-mgr.cpp takes it around the page
// allocation of UpdatePackage_Status_LoadingHeader / _LoadingPages and of
// PackageMgr::AllocateLoginData.  Constructed like the other spin locks.
struct Unk_PackageLock
{
    Unk_SpinLock m;
    Unk_PackageLock()
    {
        __sync_lock_test_and_set(&m.m_word, (int64_t)0);
        m.field_10 = 0;
    }
};
extern Unk_PackageLock g_1757b40;

// --- D.6 TU 1182 (no path): package memory bar ------------------------------------
// Render-side helpers used here (TUs 1257 window-context.cpp, 1285 and 717 are
// not reconstructed; provisional declarations).
struct Unk_WindowContext;                         // [I] window-context.cpp
void sub_0ac50e0(Unk_WindowContext *ctx, uint32_t color, float x0, float y0, float x1, float y1);   // filled rect [I]
struct Unk_179f820                                // [V] screen layout values read here
{
    uint8_t  pad_00[8];
    uint32_t field_08;                            // +0x08 [V] movie-rendering.cpp: width in pixels [I]
    uint32_t field_0c;                            // +0x0c [V] height in pixels [I]
    uint8_t  pad_10[0x24];
    int32_t field_34;                             // +0x34 [V]
    int32_t pad_38;
    int32_t field_3c;                             // +0x3c [V]
    int32_t field_40;                             // +0x40 [V]
    int32_t field_44;
    int32_t field_48;
    uint8_t  pad_4c[0x14];                        // (appended by o55-rnd-4)
    uint32_t field_60;                            // +0x60 [V 0xb26987] compared unsigned with 1 (ambient-shadows.cpp)
    uint32_t field_64;                            // +0x64 [V 0xad4284] render-target creation argument (render-69, tu_1270.cpp)
};
extern Unk_179f820 g_179f820;

// Rectangle object, vtable vt_14d7f10 (+0x10).  Edge order from sub_0aef970.
class Unk_Rect_14d7f10
{
public:
    // render-55: constructor and the two slots of vt_14d7f10 [V vtable words 0x14d7f20..0x14d7f2f;
    // 0x14d7f30 starts the next vtable].  They are the rect get / set slots of Unk_Widget_717.
    Unk_Rect_14d7f10();                                   // 0xaef940 (TU 1285): edges = g_179f820 +0x40/+0x48/+0x3c/+0x44
    virtual Unk_Rect_14d7f10 vf_00() const;               // +0x00 0x6f6680 (was `void vf_00()`, slots unanalysed)
    virtual void vf_08(const Unk_Rect_14d7f10 &rect);     // +0x08 0x6f66a0
    uint32_t field_08;          // +0x08 [V] top    [I]
    uint32_t field_0c;          // +0x0c [V] bottom [I]
    uint32_t field_10;          // +0x10 [V] left   [I]
    uint32_t field_14;          // +0x14 [V] right  [I]
};
// Cut `amount` from side `side` (0..3) of *pSrc; returns the cut-off strip.
Unk_Rect_14d7f10 sub_0aef970(Unk_Rect_14d7f10 *pSrc, int32_t side, int32_t amount);
// Filled rectangle in rect-relative coordinates.
void sub_0aefa80(const Unk_Rect_14d7f10 *pRect, Unk_WindowContext *ctx, uint32_t color,
                 float x0, float y0, float x1, float y1);

// Base widget (slots 0, 1, 4, 7, 8 implemented in TUs 717 / 753).  0x18 bytes.
class Unk_Widget_717
{
public:
    // Abstract view [I]. The package bar supplies the six other slots at 0x14ec488.
    virtual Unk_Rect_14d7f10 vf_00() const;               // +0x00 0x6f6680: rect from field_08..14
    virtual void vf_08(const Unk_Rect_14d7f10 &rect);     // +0x08 0x6f66a0: set field_08..14
    virtual bool vf_10() = 0;                             // +0x10
    virtual void vf_18() = 0;                             // +0x18
    virtual void vf_20();                                 // +0x20 0x6f66c0 (empty)
    virtual void vf_28() = 0;                             // +0x28
    virtual void vf_30() = 0;                             // +0x30
    virtual void vf_38();                                 // +0x38 0x75cd30 (empty)
    virtual void vf_40();                                 // +0x40 0x6f66d0 (empty)
    virtual void vf_48(Unk_WindowContext *ctx) = 0;       // +0x48 draw
    virtual void vf_50(Unk_Rect_14d7f10 *pParent) = 0;    // +0x50 layout
    uint32_t field_08, field_0c, field_10, field_14;      // +0x08 [V] rect edges
};
void sub_0aefef0(Unk_Widget_717 *self, Unk_WindowContext *ctx, int32_t a, uint32_t b, uint32_t c);
// ---- render-55: the other TU 1285 rect helpers (src/unsorted/tu_1285.cpp).  Coordinates are relative
// to the rect: x plus its +0x10 edge, y plus its +0x08 edge (sub_0aefbe0 / sub_0aefc20 / sub_0aefc60
// use the other corners).  The callees are the window-context draw functions in unk/render.h. ----
void sub_0aefab0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color);                // -> sub_0ac55d0
void sub_0aefaf0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color, float x0,
                 float y0, float x1, float y1, float yTip);                // -> sub_0ac5250
void sub_0aefb20(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t yTip, uint32_t color); // -> sub_0ac57c0
void sub_0aefb60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t x0, uint32_t y0,
                 uint32_t x1, uint32_t y1, uint32_t color);                // -> sub_0ac4e40
void sub_0aefba0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color);   // top-left;     -> sub_0ac4e40
void sub_0aefbe0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color);   // top-right
void sub_0aefc20(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color);   // bottom-left
void sub_0aefc60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t unused, uint32_t x0,
                 uint32_t y0, uint32_t x1, uint32_t y1, uint32_t color);   // bottom-right
void sub_0aefca0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 const char* fmt, float x, float y, ...);                  // -> sub_0badd50
void sub_0aefd40(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color, uint32_t font,
                 const char* fmt, float x, float y, ...);                  // -> sub_0badc90
void sub_0aefdd0(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t color,
                 const char* fmt, float x, float y, float scaleX, float scaleY, ...);   // -> sub_0bade20
void sub_0aefe60(const Unk_Rect_14d7f10* pRect, Unk_WindowContext* ctx, uint32_t a, uint32_t b,
                 const char* fmt, float x, float y, float c, float d, ...); // -> sub_0bad000
// ---- end render-55 ----

// Bar of the memory used by the loaded packages (vtable 0x14ec488).  The
// package manager callback sub_07a5170 feeds it through sub_0a50990.
class Unk_PackageBar_14ec488 : public Unk_Widget_717
{
public:
    virtual bool vf_10();                                 // +0x10 0xa50a10
    virtual void vf_18();                                 // +0x18 0xa50a20 (empty)
    virtual void vf_28();                                 // +0x28 0xa50a30 (empty)
    virtual void vf_30();                                 // +0x30 0xa50a40 (empty)
    virtual void vf_48(Unk_WindowContext *ctx);           // +0x48 0xa50710
    virtual void vf_50(Unk_Rect_14d7f10 *pParent);        // +0x50 0xa509c0

    void sub_0a506b0();                                   // begin collecting (nesting count)
    void sub_0a506d0();                                   // stop collecting
    void sub_0a506e0(Unk_WindowContext *ctx, Unk_Rect_14d7f10 rect, uint32_t color,
                     float start, float end) const;       // one segment of the bar
    void sub_0a50990(Unk_Package *pPackage);              // add a package

    enum { kMaxPackages = 350 };                          // [V] (cmp 0x15d)
    Unk_Package *field_018[kMaxPackages];                 // +0x018 [V]
    uint32_t     field_b08;                               // +0xb08 [V] packages collected
    uint32_t     field_b0c;                               // +0xb0c [V] collecting while non-zero
};

// --- D.7 streaming-state.cpp (TU 1185) -------------------------------------------
struct Unk_StreamingStateFlags          // returned in memory (sret) by sub_0a5a750 [V]
{
    uint32_t m_value;                   // 0x70000000 when no system is registered, else 0
    ~Unk_StreamingStateFlags() {}       // INFERRED: non-trivial (the 4-byte result goes through memory)
};
struct Unk_StreamingState               // 0x44 bytes [V]
{
    enum { kMaxStreamingSystems = 8 };  // [N]
    struct Entry { int32_t field_00; int32_t field_04; };   // [V] system id, value cleared by Reset
    Entry   field_00[kMaxStreamingSystems];   // +0x00
    int32_t m_numStreamingSystems;      // +0x40 [V] [N]

    void sub_0a5a6a0();                 // reset
    void RegisterStreamingSystem(int32_t id);   // [N]
    Unk_StreamingStateFlags sub_0a5a750() const;
};

// --- D.8 package-mgr.cpp (TU 1183) ----------------------------------------------
// Original class 'PackageMgr' [N] ('PackageMgr::AllocateLoginData() - Out of
// memory ...'); the one instance g_1754d68 = g_packageMgr [N].  0x2d88 bytes
// (.bss 0x1754d68 .. 0x1757af0).  Member names with [N] come from assert texts
// of package-mgr.cpp; all others are placeholders.
// Package records move through the kPackageStatus* states (D.5):
//   Wanted (RequestPackage / PreparePackageForLoading, queued in m_loadQueue)
//   -> DoesFileExists (four ExistsAsync probes, only when the game config asks
//   for them) -> OpenFile (OpenAsync) -> LoadingPakHeader (first 0x2c bytes)
//   -> LoadingHeader (header pages) -> LoadingPages (pages into sub-pages of
//   loading-heap pages) -> LoadingVram (VRAM part handed to the texture
//   manager) -> DataIsLoaded -> DoingLogin (items logged in a few per frame)
//   -> Loaded; LogoutPackage -> DoingLogout -> WaitingForUnload (3 frames)
//   -> Unload.  One package streams at a time (m_loadingPackage) through a
// ring buffer filled by PreadAsync requests of g_dataRequestSize bytes.

// Object passed to RequestPackage and kept in Unk_Package::field_028 (the
// level / actor definition of the caller; type UNRESOLVED).
struct Unk_PackageOwner
{
    uint16_t field_00;                  // +0x00 [V] 2 = actor package (PreparePackageForLoading flag)
    uint8_t  field_02;                  // +0x02 [V] bit 7: cutscene package (pak path cutscene%i/...)
};

// Configuration copied by Init (0x28 bytes; data-loading.cpp fills it).
struct Unk_PackageMgrConfig
{
    uint32_t  m_allocationGlobalPackageMgrRingBufferSize;   // +0x00 [V] [N] ring buffer bytes
    uint32_t  pad_04;
    uint32_t (*field_08)(void);         // +0x08 [V] called (result unused) by the statistics code
    uint32_t (*field_10)(void);         // +0x10 [V] replaced by sub_0a510f0 (milliseconds) in the copy
    const uint64_t *field_18;           // +0x18 [V] frame / swap counter read by UnloadPackages
    void     (*field_20)(Unk_Package *pPackage);   // +0x20 [V] called by RequestPackage
};

// Login listener: intrusive list node with one virtual slot, called by DoLogin
// with the package that finished logging in.  The manager's sentinel uses the
// base vtable 0x14ec4e0 (slot 0 = the empty 0xa59420).  Names UNRESOLVED.
class Unk_PackageMgrListener
{
public:
    virtual void vf_00(Unk_Package *pPackage);   // +0x00 0xa59420 (empty in the base)
    Unk_PackageMgrListener *m_next;     // +0x08 [V]
    Unk_PackageMgrListener *m_prev;     // +0x10 [V]
};

// Page-usage counts returned by sub_0a589e0 (16 bytes in rax:rdx).
struct Unk_PkgMemStats
{
    uint32_t m_packagePages;            // +0x00 [V] heap pages used by packages (heap visitor)
    uint32_t m_vramPages;               // +0x04 [V] heap pages held for VRAM loading
    int32_t  m_mainBytes;               // +0x08 [V] sub-page bytes of non-DEBUG pages
    int32_t  m_debugBytes;              // +0x0c [V] sub-page bytes of DEBUG pages
};

// Packages of the manager sorted for display (sub_0a59430).
struct Unk_PkgSortedList
{
    uint32_t     m_total;               // +0x00 [V] packages with an owner
    uint32_t     m_numBackground;       // +0x04 [V] owner kind != 2 (first group)
    uint32_t     m_numForeground;       // +0x08 [V] actor packages (last group)
    uint32_t     m_numAnimation;        // +0x0c [V] actor packages with only animations (middle group)
    Unk_Package *m_packages[350];       // +0x10 [V] the three groups, each sorted by name
};

struct Unk_JobHandle;                   // unk/startup.h

struct Unk_PackageMgr                   // g_1754d68 = g_packageMgr [N] ('g_packageMgr.GetContainingPage')
{
    enum { kMaxPackageSlots = 350 };            // [N] (assert 'm_loadQueueCt < kMaxPackageSlots')
    enum { kMaxNumPackagesAwaitingUnload = 16 };// [N]
    enum { kMaxVramPages = 32 };                // [V] slots of m_vramPages

    Unk_PackageMgr();                           // 0x0a50ca0

    Unk_PackageMgrConfig m_config;              // +0x0000 [V] copy of Init's argument
    Unk_Package   *m_packages;                  // +0x0028 [V] new[] kMaxPackageSlots records
    int32_t        field_0030[kMaxPackageSlots];// +0x0030 [V] generation counter per slot (-> Package::field_03c)
    Unk_Package   *field_05a8[kMaxPackageSlots];// +0x05a8 [V] load queue (FIFO, field_2678 entries)
    Unk_Package   *field_1098[kMaxPackageSlots];// +0x1098 [V] login queue (FIFO, field_267c entries)
    Unk_Package   *field_1b88[kMaxPackageSlots];// +0x1b88 [V] logout requests (slots, NULL = free)
    int32_t        field_2678;                  // +0x2678 [V] 'm_loadQueueCt' [N]
    int32_t        field_267c;                  // +0x267c [V] login queue count
    Unk_Package   *field_2680;                  // +0x2680 [V] 'm_loadingPackage' [N]
    Unk_Package   *field_2688;                  // +0x2688 [V] 'm_loginPackage' [N]
    bool           field_2690;                  // +0x2690 [V] blocking load (sub_0a580e0) in progress
    uint8_t        pad_2691[3];
    uint8_t        field_2694[0x100];           // +0x2694 [V] zeroed by the constructor only
    uint32_t       pad_2794;
    void          *field_2798[kMaxVramPages];   // +0x2798 [V] heap pages handed to the texture manager
    void          *field_2898[kMaxVramPages];   // +0x2898 [V] counted with field_2798, never filled here
    void          *field_2998[kMaxVramPages];   // +0x2998 [V] counted with field_2798, never filled here
    uint32_t       field_2a98;                  // +0x2a98 [V] cleared when the VRAM part starts
    bool           field_2a9c;                  // +0x2a9c [V] cleared by Init
    uint8_t        pad_2a9d[3];
    int32_t        field_2aa0;                  // +0x2aa0 [V] high-water of reads completed per update
    int32_t        field_2aa4[32];              // +0x2aa4 [V] cancelled read ops awaiting release
    int32_t        field_2b24[32];              // +0x2b24 [V] close ops awaiting release
    uint32_t       field_2ba4;                  // +0x2ba4 [V] file offset of the next read request
    uint32_t       field_2ba8;                  // +0x2ba8 [V] bytes received from the file
    uint32_t       field_2bac;                  // +0x2bac [V] 'm_dataAvailable' [N] bytes in the ring
    uint32_t       field_2bb0;                  // +0x2bb0 [V] VRAM bytes handed on so far
    uint32_t       field_2bb4;                  // +0x2bb4 [V] 'm_bufferReadPos' [N]
    uint32_t       field_2bb8;                  // +0x2bb8 [V] ring write position
    int32_t        field_2bbc;                  // +0x2bbc [V] packages holding TEMP pages
    int32_t        field_2bc0;                  // +0x2bc0 [V] TEMP pages in use
    uint32_t       pad_2bc4;
    uint8_t       *field_2bc8;                  // +0x2bc8 [V] ring buffer (memory context 5)
    uint32_t       field_2bd0;                  // +0x2bd0 [V] 'm_numPackagesAwaitingUnload' [N]
    uint32_t       pad_2bd4;
    Unk_Package   *field_2bd8[kMaxNumPackagesAwaitingUnload];   // +0x2bd8 [V]
    int32_t        field_2c58;                  // +0x2c58 [V] 1 after Init; 0 during a blocking load
    uint32_t       pad_2c5c;
    uint8_t        field_2c60[0x100];           // +0x2c60 [V] zeroed by the constructor only
    int32_t        field_2d60;                  // +0x2d60 [V] zeroed by the constructor only
    uint32_t       pad_2d64;
    Unk_PackageMgrListener m_listeners;         // +0x2d68 [V] list sentinel
    Unk_JobHandle *field_2d80;                  // +0x2d80 [V] job counter (VRAM work pending while non-zero)
};

extern Unk_PackageMgr g_1754d68;   // g_packageMgr [N]

// Free functions of package-mgr.cpp (rdi = the manager where there is one).
uint32_t     sub_0a510f0(void);                                        // ms since start (config field_10)
void         sub_0a50e30(Unk_PackageMgr *mgr, const Unk_PackageMgrConfig *pConfig);   // Init [N]
void         sub_0a511a0(Unk_PackageMgr *mgr, Unk_PackageMgrListener *pNode);        // add listener
void         sub_0a511d0(Unk_PackageMgr *mgr, Unk_PackageMgrListener *pNode);        // remove listener
void         sub_0a511f0(Unk_PackageMgr *mgr);                         // release finished cancel / close ops
int32_t      sub_0a512b0(const Unk_PackageMgr *mgr);                   // cancelled reads still pending
void         sub_0a51400(Unk_PackageMgr *mgr, Unk_Package *pPackage);  // remove from the three lists
bool         sub_0a51690(const Unk_PackageMgr *mgr, const Unk_Package *pPackage);   // in load queue
bool         sub_0a516c0(const Unk_PackageMgr *mgr, const Unk_Package *pPackage);   // in login queue
Unk_PakPageHdr *sub_0a516f0(Unk_PackageMgr *mgr, uint32_t size, uint32_t align, bool withHeader);
void        *sub_0a519c0(const void *p);   // GetContainingPage [N] (= g_loadingHeap page of p)
Unk_PakPageHdr *sub_0a519e0(Unk_PackageMgr *mgr, uint32_t size, uint32_t align, bool withHeader);
void         ConsumeData(Unk_PackageMgr *mgr, void *pDest, uint32_t maxDestSize, uint32_t size);   // 0x0a51bc0 [N]
void         sub_0a51c80(Unk_PackageMgr *mgr, uint32_t size);          // skip ring data
void         CancelLoadOfPackage(Unk_PackageMgr *mgr, const char *fmt, ...);   // 0x0a52370 [N]
char        *sub_0a524c0(char *buf, const char *fmt, ...);             // vsnprintf into 0x400 bytes
void         UpdatePackage_Status_OpenFile(Unk_PackageMgr *mgr);       // 0x0a52570 [N]
void         UpdatePackage_Status_LoadingHeader(Unk_PackageMgr *mgr);  // 0x0a527e0 [N]
void         sub_0a52c40(Unk_PackageMgr *mgr, uint32_t channel);       // print package memory
void         UpdatePackage_Status_LoadingPages(Unk_PackageMgr *mgr);   // 0x0a53170 [N]
void         FreeLoginPages(Unk_PackageMgr *mgr);                      // 0x0a53730 [N]
void         ShutdownFileStreaming(Unk_PackageMgr *mgr, Unk_Package *pPackage);   // 0x0a538b0 [N]
bool         sub_0a54110(Unk_PackageMgr *mgr);                         // start the VRAM part
void         UpdatePackage_Status_LoadingVram(Unk_PackageMgr *mgr);    // 0x0a54190 [N]
void         UpdatePackage_Status_DoingLogin(Unk_PackageMgr *mgr);     // 0x0a55670 [N]
void         DoLogin(Unk_PackageMgr *mgr, Unk_Package *pPackage);      // 0x0a55800 [N]
uint32_t     sub_0a55900(Unk_PackageMgr *mgr);                         // statistics (prints compiled out)
void         DoLogout(Unk_PackageMgr *mgr, Unk_Package *pPackage);     // 0x0a55a00 [N]
void         UpdateFileStreaming(Unk_PackageMgr *mgr);                 // 0x0a55ae0 [N]
void         ReleaseLoadedVramPages(Unk_PackageMgr *mgr, void *const *pPages, uint32_t count);   // 0x0a55dc0 [N]
void         sub_0a56200(Unk_PackageMgr *mgr);                         // advance the loading package
void         UpdateLoginPackage(Unk_PackageMgr *mgr);                  // 0x0a563d0 [N] advance the login package
void         sub_0a56480(Unk_PackageMgr *mgr);                         // process logout requests
void         LogoutPackage(Unk_PackageMgr *mgr, Unk_Package *pPackage);   // 0x0a564d0 [N]
void         UnloadPackages(Unk_PackageMgr *mgr);                      // 0x0a568f0 [N]
Unk_Package *sub_0a56a20(Unk_PackageMgr *mgr);                         // pop load queue
Unk_Package *sub_0a56b60(Unk_PackageMgr *mgr);                         // pop login queue
bool         IsLoadQueuePrefetched(Unk_PackageMgr *mgr);               // 0x0a56ca0 [N]
void         sub_0a56dd0(Unk_PackageMgr *mgr, float seconds);          // per-frame update with a time budget (Tick)
void         Tick(Unk_PackageMgr *mgr, float seconds);                 // 0x0a57520 [N]
float        sub_0a57630(const Unk_PackageMgr *mgr);                   // average KiB used per whole page
Unk_Package *sub_0a57760(Unk_PackageMgr *mgr, uint32_t nameId);        // package by name id
Unk_Package *sub_0a577b0(Unk_PackageMgr *mgr, const char *name);       // package by name
Unk_Package *RequestPackage(Unk_PackageMgr *mgr, const char *name,
                            const Unk_PackageOwner *pOwner);           // 0x0a57e40 [N]
Unk_Package *sub_0a580e0(Unk_PackageMgr *mgr, const char *name,
                         const Unk_PackageOwner *pOwner);              // blocking load
void         sub_0a57820(Unk_PackageMgr *mgr);                         // shutdown: wait for every op
Unk_Package *sub_0a57a50(Unk_PackageMgr *mgr, int32_t index, bool loadedOnly);   // package by index
Unk_Package *PreparePackageForLoading(Unk_PackageMgr *mgr, const char *name, bool isActor,
                                      bool isCutscene);                // 0x0a57a80 [N]
char        *sub_0a57d20(Unk_PackageMgr *mgr, char *buf, size_t size, const char *name,
                         bool isActor, bool isCutscene);               // pak file name
void         sub_0a57fd0(Unk_PackageMgr *mgr, Unk_Package *pPackage);  // request logout
bool         ReloadPackage(Unk_PackageMgr *mgr, Unk_Package *pPackage);   // 0x0a58000 [N]
bool         sub_0a582a0(const Unk_PackageMgr *mgr);                   // idle
bool         sub_0a582e0(const Unk_PackageMgr *mgr);                   // loading
struct Unk_StreamingState;
void         sub_0a582f0(const Unk_PackageMgr *mgr, Unk_StreamingState *pState);
int32_t      sub_0a58310(Unk_PackageMgr *mgr, const char *name);       // status by name (1 when unknown)
Unk_Package *sub_0a58390(const Unk_PackageMgr *mgr);                   // m_loginPackage
Unk_Package *sub_0a583a0(const Unk_PackageMgr *mgr);                   // m_loadingPackage
Unk_Package *sub_0a583b0(Unk_PackageMgr *mgr, const void *p);          // package owning p, or NULL
void        *sub_0a583f0(Unk_PackageMgr *mgr, uint32_t key, const Unk_Package *pPreferred);   // item by key
void        *AllocateSubPage(Unk_PackageMgr *mgr, Unk_Package *pPackage, uint32_t size, uint32_t align);   // 0x0a58460 [N]
void        *sub_0a58530(Unk_PackageMgr *mgr, Unk_Package *pPackage, uint32_t size, uint32_t align,
                         const char *file, int line, const char *func);   // PackageMgr::AllocateLoginData [N]
int          sub_0a58750(const void *a, const void *b);                // qsort: VRAM entries by key
void         sub_0a58770(void);
void         sub_0a58780(void);
void         sub_0a58790(void);
void         GetLoadedPackagesJson(Unk_PackageMgr *mgr, char *out);    // 0x0a587a0 [N]
char        *sub_0a58920(char *out, const char *fmt, ...);             // append to a 0x5000-byte JsonBuilder buffer
Unk_PkgMemStats sub_0a589e0(Unk_PackageMgr *mgr);
void         sub_0a58b10(void);
bool         sub_0a58b20(Unk_PackageMgr *mgr, const void *page);       // page used by a package's page table
bool         sub_0a58bd0(Unk_PackageMgr *mgr, const void *page);       // page is a package's header page
bool         sub_0a58d30(Unk_PackageMgr *mgr, const void *page);       // page is a VRAM page
void         sub_0a58d70(void *pPage, void *pUserData, bool isFree);   // heap visitor (Unk_LoadingHeapPageFn)
uint32_t     sub_0a58e70(Unk_PackageMgr *mgr);                         // VRAM pages held
bool         sub_0a593f0(void);
void         sub_0a59430(Unk_PkgSortedList *pOut, Unk_Package *pPackages, uint32_t count);
int          sub_0a596c0(const Unk_Package *a, const Unk_Package *b);  // by name
typedef int (*Unk_PkgCompareFn)(const Unk_Package *a, const Unk_Package *b);
void         sub_0a596d0(Unk_Package **arr, uint32_t n, Unk_PkgCompareFn cmp, int32_t *istack,
                         uint32_t bufferSize);                         // bigsort.h QuickSort instance

// --- D.8 additions (recon-io2, upper half of package-mgr.cpp) ---
void         sub_0a50c30(void);                                        // $cmd::getLoadedPackages (console command)
void         sub_0a51ca0(Unk_PackageMgr *mgr);                         // Wanted step of the loading package
void         sub_0a51f70(Unk_PackageMgr *mgr);                         // DoesFileExists step of the loading package
void         sub_0a561f0(void);                                        // empty
void         sub_0a57620(void);                                        // empty
// package-mgr.cpp .data (owner: lower half, recon-io) and .bss (upper half, recon-io2).
extern uint32_t g_1525a58;   // 'g_dataRequestSize' [N]; 0x100000 (size of one PreadAsync request)
extern uint32_t g_1525a5c;   // [V] 0x20: maximum pending reads of the loading package
extern bool     g_1525a60;   // [V] true: stream again after each state step (sub_0a56200)
extern bool     g_1757af0;   // [V] Tick: check the Wanted packages (debug option) [I]
extern bool     g_1757af1;   // [V] print the manager state every update (debug option) [I]
extern bool     g_1757af2;   // [V] LogoutPackage: run the statistics sub_0a55900 (debug option) [I]
extern uint64_t g_1757b08;   // [V] 'lastSwapCount' [N] (UnloadPackages)
// corelib/job/job-system.cpp (same declaration as job-system.h).
void sub_0c6a740(Unk_JobHandle *counter);                                // 0x0c6a740 wait for a job counter

// --- D.8 lower half (recon-io): .bss used only by 0xa50a50..0xa557ff, defined there ---
extern bool     g_1757af4;   // [V] load DEBUG pages (UpdatePackage_Status_LoadingHeader / _LoadingPages)
extern float    g_1757b04;   // [V] ms when the VRAM step started waiting for the texture manager
extern int32_t  g_1757b10;   // [V] high-water of TEMP pages

// --- D.8 callees outside ndlib/io (provisional) ---
// level/game-loading.cpp (TU 770, recon-level): current loading state.
uint64_t sub_0791770();                                                  // 0x0791770
// ndlib/memory/allocator-levelmem.cpp: C view of the 0x78-byte scoped level
// allocator (Unk_ScopedLevelMemAlloc there); same declaration as level.cpp.
void sub_0986f20(void* pScope, void* pPkg, const char* file, int line, const char* func);  // 0x0986f20
void sub_0986fb0(void* pScope);                                                            // 0x0986fb0
// texture-mgr.cpp (TU ~1298; not reconstructed): the texture manager g_1820740.
extern uint8_t g_1820740[];                                              // texture manager object
bool     sub_0b04830(void *pTexMgr);                                     // 0x0b04830 VRAM work outstanding [I]
uint32_t sub_0b048a0(void **pOut, uint32_t max);                         // 0x0b048a0 VRAM pages done
bool     sub_0b04980(Unk_Package *pPackage, void *pVramTable);           // 0x0b04980 begin VRAM part [I]
void     sub_0b04a90(void *pPage, uint32_t size, uint32_t offset);       // 0x0b04a90 VRAM data page
void     sub_0b04f60(void);                                              // 0x0b04f60 VRAM part complete [I]
void     sub_0b07070(void* pTexMgr, const Unk_StreamingState* pState);   // 0x0b07070 (render-9: rsi passed on as a pointer)
// TU 1094 (no path): byte read by sub_0a593f0.
extern uint8_t g_181a770[];
// TU 725: snprintf into a 0x400-byte buffer (same as script-manager.cpp's local declaration).
int  sub_037d320(char *buf, const char *fmt, ...);                       // 0x037d320

// The per-port raw pad states (Section A, Unk_PadState); nd-frame-state.cpp (TU 1064,
// o55-ndcore-1) reaches it through the GOT (sub_09b38d0) and by address (pad update).
extern Unk_PadState g_17152b0[2];                                        // .bss 0x17152b0

// TU 1188 (ndlib, unsorted; appended by o55-gcam-2): item `id` of a package table [I]; the
// callers pass an art group's +0x30 -> +0x10 and read +0x28 / +0x50 of the result (0x7514c2).
void* sub_0a5c8c0(const void* pTable, uint32_t id);   // 0xa5c8c0

// settings.cpp (TU 1377), callers in task-graph-mgr.cpp (o55-gspl-2).  Argument roles INFERRED from
// the register use; sub_0bc9f30 / sub_0bca9e0 are the 1-byte copies (addr = a bool setting).
void  sub_0bc8410(uint32_t a, uint32_t b, const int32_t *pFrames, uint32_t c, float f);   // 0x0bc8410
void  sub_0bc8880(uint32_t a, uint32_t b, const int32_t *pFrames, uint32_t c, float f);   // 0x0bc8880 (TU 1375; same argument shape, movie-player.cpp, o55-gmov-1)
void  sub_0bccc20(bool flag);                                                             // 0x0bccc20 settings.cpp (movie-player.cpp, o55-gmov-1)
void  sub_0bc9f30(uint8_t *addr, const uint8_t *value, uint32_t priority, void *pOwner,
                  float blend);                                          // 0x0bc9f30 set (owner-keyed)
void  sub_0bca9e0(uint8_t *addr, void *pOwner);                          // 0x0bca9e0 remove the owner's value

// TU 1375 (ndlib settings, path-less), called by task-subnode.cpp (o55-gtask-1).  Roles [I]:
// sub_0bc8aa0 forwards to sub_0bc8410(0, b, &frames, c, f) or to sub_0bc8880 (rdi 0) depending
// on two bss floats; sub_0bc8260 takes a process handle by value (rsi, edx) and two floats.
struct Unk_ProcessHandle;   // unk/process-handle.h
void  sub_0bc8aa0(uint32_t b, const int32_t *pFrames, bool c, float f);              // 0x0bc8aa0
void  sub_0bc8260(uint32_t a, Unk_ProcessHandle hProcess, uint32_t c, float f0, float f1);   // 0x0bc8260

// settings.cpp (TU 1377) 0xbcb9e0: 4-byte setting through sub_0bcdb10 (key 0x309861e2, then flag 0x08
// on the returned record); used by cutscene-capture.cpp (o55-gcut-1).  Roles [I].
void  sub_0bcb9e0(int32_t *addr, const int32_t *value);

// TU 1433 (no path): whole-file read into a heap buffer (operator new[] under the context-5
// allocator check [V 0xc1ed74..0xc1ed90]) and its release.  Declared by o55-rnd-8 for
// ngen/json-dom.cpp; roles [I].
// The 16-byte file buffer (Unk_FileData), sub_0c1ed20 and sub_0c1ecf0 are declared in unk/render.h.

// Appended by render-47 (gamelib/render/dev/dmenu-render.cpp).  netbridge/simple_sql_proxy_client.cpp:
// sends a query to the SQL proxy; the result object (0x818 bytes) is file-local there.
struct Unk_SqlProxyResult;
int sub_09af9b0(const char* query, Unk_SqlProxyResult* pResult);   // 0x9af9b0

// ---- render-49: settings.cpp (TU 1377) callee of PrepareFastFloatRenderSettings ----
// One entry of the table passed to sub_0bcd310: a DC definition and the field it applies to
// (third word always 0 at the call site) [V 0xbe3bdd..0xbe40bf].  Roles INFERRED.
struct Unk_FastFloatEntry
{
    const void* m_def;
    void*       m_dst;
    uint64_t    m_10;
};
// Builds the fast-float list of 'count' entries into pBuf; the entry count goes to *pCount.
// rax is set; the caller does not read it [abi].  Roles INFERRED.
uint32_t sub_0bcd310(const Unk_FastFloatEntry* pTable, uint32_t count, void* pOwner, void* pBuf,
                     uint32_t* pCount);   // 0xbcd310
// Owner-keyed removals of a setting value (as sub_0bca9e0 above, for other setting kinds; the kinds
// are not known, so the address is untyped).  Called by render-settings.cpp 0xbdec70 with the
// RenderSettingProcess as owner.  sub_0bcac50 is used for the fields of the DC float groups.
void  sub_0bcaab0(void* addr, void* pOwner);   // 0xbcaab0
void  sub_0bcab80(void* addr, void* pOwner);   // 0xbcab80
void  sub_0bcac50(void* addr, void* pOwner);   // 0xbcac50
void  sub_0bcb060(void* addr, void* pOwner);   // 0xbcb060
// Copies of one setting value from `src` (the same field of another block); kinds as in the
// removal list of render-settings.cpp 0xbdec70 (0xbcbe60 for the DC float groups).  Roles INFERRED
// from render-settings.cpp 0xbce930.
void  sub_0bcbd40(void* dst, const void* src);   // 0xbcbd40
void  sub_0bcbda0(void* dst, const void* src);   // 0xbcbda0
void  sub_0bcbe00(void* dst, const void* src);   // 0xbcbe00
void  sub_0bcbe60(void* dst, const void* src);   // 0xbcbe60
void  sub_0bcbec0(void* dst, const void* src);   // 0xbcbec0
// settings.cpp (TU 1377), called by render-settings.cpp 0xbd1af0 with a table of 36 groups whose
// m_10 is the source pointer of each group; false when it could not apply them (the caller then sets
// each float itself).  Roles INFERRED.
bool  FastApplyFloatRenderSettings(const Unk_FastFloatEntry* pTable, int32_t count, void* pBuf, uint32_t n,
                                   uint32_t priority, void* pOwner, float blend);   // 0xbcd8b0
// Owner-keyed sets of one setting value (same argument shape as sub_0bc9f30); kinds not known.
void  sub_0bc9ff0(void* addr, const void* value, uint32_t priority, void* pOwner, float blend);   // 0xbc9ff0
void  sub_0bca260(void* addr, const void* value, uint32_t priority, void* pOwner, float blend);   // 0xbca260
// settings.cpp (TU 1377): as FastApplyFloatRenderSettings without a cache; called by
// render-settings.cpp 0xbd2f10.  Roles INFERRED.
bool  sub_0bcd5f0(const Unk_FastFloatEntry* pTable, int32_t count, uint32_t priority, void* pOwner,
                  float blend);   // 0xbcd5f0
// ---- end render-49 ----
// Appended by o55-gply-12 (player/player-move-mode.cpp, TU 468): three more copies of the
// settings.cpp (TU 1377) templates, used on 4-byte string-id settings.  [V call sites 0x471dca,
// 0x472351, 0x474220]  Value type [I].
void  sub_0bcb8c0(uint32_t nameId, uint32_t *addr);                       // 0x0bcb8c0 (pattern of sub_0bcb200)
void  sub_0bcbce0(uint32_t *addr, const uint32_t *defaultValue);          // 0x0bcbce0 register default
void  sub_0bca830(uint32_t nameId, uint32_t *addr, const uint32_t *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca830 timed setting

// Appended by o55-gbeh-8: clock.cpp (TU 1215 area), defined in src/shared/ndlib/process/clock.cpp.
float sub_0a75130(const int32_t *pStamp);                                  // 0x0a75130 seconds left until the stamp

// TU 1188 (no path): typed entry `id` of a package item's table (level.cpp declares it the same
// way).  Declared for empty-magazine.cpp (o55-weap-1).  [V abi]
void* sub_0a5c9e0(void* pTable, uint32_t type, uint32_t id);   // 0xa5c9e0

// Appended by render-95: settings.cpp (TU 1377), one more copy of the timed-setting template, for a
// 16-byte value (Unk_RsBlendRef of render-settings.cpp, 0xbdb799).
void  sub_0bca760(uint32_t nameId, void *addr, const void *value, uint32_t priority,
                  const int32_t *duration, float blend);                   // 0x0bca760 ['AddTimedSetting' assert]

#endif // UNK_NDLIB_IO_H
