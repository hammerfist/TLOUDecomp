// shared/src/ndlib/nd-frame-state.cpp (TU 1064, 0x9b36f0..0x9b47fd, 27 functions).
// Reconstruction by o55-ndcore-1.  Path from the file string of the TU.
//
// The engine frame-state object (vtable 0x14ea7d8, 7 slots, sizeof >= 0x1b50): frame
// timing, the ten engine clocks (names "kGameplayClock".."kTimer1Clock" [N]), the mouse,
// two jog/shuttle devices, six joypads and the keyboard.  The game derives from it
// (TU 61: constructor caller sub_0055300, vtable 0x147a1c8) and the object is the one
// g_1524a70.field_18 points to: it is the same object as Unk_1524a70_18 in unk/process.h
// (clock.cpp reads +0x0c, +0x14, +0x20 and the clocks at +0x90/+0x120/+0x240), declared
// here separately because that declaration has no vtable or constructor.  UNRESOLVED:
// merge the two when the owner of unk/process.h agrees.
//
// Class names are not in the image; Unk_NdFrameState is a placeholder (file name).
//
// Left out (held by the lead, not part of this batch): KeyboardJob 0x9b4250,
// MouseJob 0x9b4270, JogShuttleJob 0x9b4290, PadJob 0x9b42f0, KickInputDevices 0x9b44f0.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/process.h"    // U8..U64, Clock
#include "unk/startup.h"    // g_1524a70, Unk_JobHandle, sub_0c6b090, g_1524a48
#include "unk/ndlib-io.h"   // Unk_Joypad, Unk_Mouse, Unk_MouseState, Unk_JogShuttle, Unk_Keyboard, g_17152b0
#include "unk/job.h"        // Unk_JobNameRecord, sub_0002570

#include <stddef.h>
#include <stdint.h>

inline void* operator new(size_t, void* p) noexcept { return p; }

// tu_1490.cpp (random); not in a shared header because nd-particle-tracker.cpp declares
// it locally with a void return and includes the candidate headers.
float sub_0c6f700(void);   // 0x0c6f700 random float in [0, 1) [I]

// Job entry points of this TU (named by the lead from the registration strings).
void KeyboardJob(uint64_t arg);     // 0x09b4250
void MouseJob(uint64_t arg);        // 0x09b4270
void JogShuttleJob(uint64_t arg);   // 0x09b4290
void PadJob(uint64_t arg);          // 0x09b42f0

// @func 0x009b36f0 sym=_ZL11sub_09b36f0PcmPKcz
// @func 0x009b37b0 sym=_ZL11sub_09b37b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b36f0, sub_09b37b0)


// Object behind g_1524a70 +0x08 (only slot +0x00 is called here, returns bool).
class Unk_1524a70_08
{
public:
    virtual bool vf_00();
};

// Storage of one engine clock (0x48 bytes, the size of Clock).  The frame-state
// constructor only clears the five integer members (+0x10, +0x14, +0x1c, +0x2c, +0x30);
// the Clock itself is constructed in place by vf_10 with Clock(name, index) 0xa74d10.
// INFERRED representation.
union Unk_FrameClock
{
    Clock m_clock;
    struct {
        U8  pad_00[0x10];
        I32 field_10;
        I32 field_14;
        U32 pad_18;
        I32 field_1c;
        U8  pad_20[0x0c];
        I32 field_2c;
        I32 field_30;
        U8  pad_34[0x14];
    } m_init;

    Unk_FrameClock()
    {
        m_init.field_10 = 0;
        m_init.field_14 = 0;
        m_init.field_1c = 0;
        m_init.field_2c = 0;
        m_init.field_30 = 0;
    }
};

// One engine joypad (stride 0x310); the constructor resets it with sub_0a44170.
struct Unk_FramePad : Unk_Joypad
{
    U8 pad_308[8];
    Unk_FramePad() { sub_0a44170(this); }
};

// Keyboard; the constructor clears the four 256-bit key sets (+0x08..+0x87).
struct Unk_FrameKeyboard : Unk_Keyboard
{
    Unk_FrameKeyboard() { __builtin_memset(m_pressed, 0, 0x80); }
};

class Unk_NdFrameState
{
public:
    Unk_NdFrameState();
    void sub_09b3e70(bool value);
    I32  sub_09b3ec0() const;
    I32  sub_09b3ed0(I32 index) const;
    void sub_09b3ee0(bool pause, const I32* pClocks, I32 count);
    void sub_09b3f50(bool pause);
    void sub_09b43c0();
    void sub_09b4420();
    void sub_09b4670();
    void sub_09b4700(U32 mapId);
    void sub_09b4770();

    virtual ~Unk_NdFrameState();                         // +0x00 / +0x08
    virtual bool vf_10();                                // +0x10 init (returns 0)
    virtual void vf_18(float dt);                        // +0x18 per-frame timing update
    virtual void vf_20();                                // +0x20
    virtual void vf_28(const Unk_PadState* pState, Unk_Joypad* pPad, I32 index, float dt);   // +0x28 pad update
    virtual bool vf_30();                                // +0x30 (true: 30/60 Hz timing, false: 50 Hz)

    U8                field_08;       // +0x008 [V] 0; sub_09b3e70; pad commands forced while set
    float             field_0c;       // +0x00c [V] 1.0; frame delta (seconds)
    float             field_10;       // +0x010 [V] raw delta passed to vf_18
    float             field_14;       // +0x014 [V] 5 or 6 (vf_10)
    float             field_18;       // +0x018 [V] 30 or 50 (vf_10)
    float             field_1c;       // +0x01c [V] 1 / field_18
    float             field_20;       // +0x020 [V] 10.0; delta limit 1 / field_20
    float             field_24;       // +0x024 [V] 1.0; delta scale
    U8                field_28[0x18]; // +0x028 [V] cleared by vf_10
    U8                field_40;       // +0x040 [V] 0
    U8                field_41;       // +0x041 [V] 0; random delta jitter when set
    U8                pad_42[6];
    Unk_FrameClock    m_clocks[10];   // +0x048 [V]
    U8                field_318;      // +0x318 [V] 0
    U8                pad_319[3];
    Unk_Mouse         m_mouse;        // +0x31c [V] sub_0a472e0
    Unk_MouseState    field_348;      // +0x348 (per ndlib-io.h)
    U8                pad_358[0x768 - 0x358];
    Unk_JogShuttle    m_jog[2];       // +0x768 [V]
    Unk_FramePad      m_pads[6];      // +0x830 [V]
    Unk_FrameKeyboard m_keyboard;     // +0x1a90 [V]
    I32               field_1b28;     // +0x1b28 [V] -1; sub_0a4db80() result
    U8                field_1b2c;     // +0x1b2c [V] 0
    U8                field_1b2d;     // +0x1b2d [V] 1
    U8                pad_1b2e[2];
    void*             field_1b30[2];  // +0x1b30 [V] cleared by vf_10
    Unk_JobHandle*    field_1b40;     // +0x1b40 [V] waited for and cleared by sub_09b4670 / destructor
    const U8*         field_1b48;     // +0x1b48 [V] when set, vf_18 takes the delta from its +0x18 and clears it
};

static_assert(offsetof(Unk_NdFrameState, m_mouse) == 0x31c, "m_mouse");
static_assert(offsetof(Unk_NdFrameState, m_jog) == 0x768, "m_jog");
static_assert(offsetof(Unk_NdFrameState, m_pads) == 0x830, "m_pads");
static_assert(offsetof(Unk_NdFrameState, m_keyboard) == 0x1a90, "m_keyboard");
static_assert(offsetof(Unk_NdFrameState, field_1b28) == 0x1b28, "field_1b28");
static_assert(offsetof(Unk_NdFrameState, field_1b48) == 0x1b48, "field_1b48");

// Pausable clock lists (indices into m_clocks): 5 entries normally, 4 when the object at
// g_1524a70 +0x08 says so.  .data, defined in this TU.
I32 g_1524b60[5] = { 1, 0, 5, 6, 2 };
I32 g_1524b80[4] = { 1, 0, 6, 2 };

static Unk_JobNameRecord s_keyboardJobRec;     // .bss 0x1715d10
static Unk_JobNameRecord s_mouseJobRec;        // .bss 0x1715d28
static Unk_JobNameRecord s_jogShuttleJobRec;   // .bss 0x1715d40
static Unk_JobNameRecord s_padJobRec;          // .bss 0x1715d58

// Bytes of the game-info object (Unk_NdGameInfo, nd-game-info.cpp) at g_1524a70.field_00.
static inline const U8* GameInfoBytes()
{
    return (const U8*)g_1524a70.field_00;
}

// @func 0x009b38d0
Unk_PadState* sub_09b38d0(uint32_t port)
{
    return port < 2 ? &g_17152b0[port] : NULL;
}

// @func 0x009b38f0
Unk_NdFrameState::Unk_NdFrameState()
    : field_08(0)
    , field_0c(1.0f)
    , field_20(10.0f)
    , field_24(1.0f)
    , field_40(0)
    , field_41(0)
    , field_318(0)
    , field_1b28(-1)
    , field_1b2c(0)
    , field_1b2d(1)
    , field_1b40(NULL)
    , field_1b48(NULL)
{
}

// @func 0x009b3bf0 sym=_ZN16Unk_NdFrameStateD0Ev

// @func 0x009b3bb0 sym=_ZN16Unk_NdFrameStateD1Ev
Unk_NdFrameState::~Unk_NdFrameState()
{
    sub_09b4670();
}

// @func 0x009b3c30
bool Unk_NdFrameState::vf_10()
{
    sub_0a472e0(&m_mouse);
    field_1b30[0] = NULL;
    field_1b30[1] = NULL;
    sub_0a475b0(&m_jog[0], 3);
    sub_0a475b0(&m_jog[1], 0);
    m_keyboard.Init();

    bool b = vf_30();
    float f14 = b ? 5.0f : 6.0f;
    float rate = b ? 30.0f : 50.0f;
    field_14 = f14;
    field_18 = rate;
    field_1c = 1.0f / rate;

    // UNRESOLVED: Clock(void*, U32) is declared with a void* first parameter (unk/process.h);
    // here it receives the clock's name.
    new (&m_clocks[0].m_clock) Clock((void*)"kGameplayClock", 0);
    new (&m_clocks[1].m_clock) Clock((void*)"kGameClock", 1);
    new (&m_clocks[2].m_clock) Clock((void*)"kRefGameClock", 2);
    new (&m_clocks[3].m_clock) Clock((void*)"kRealClock", 3);
    new (&m_clocks[4].m_clock) Clock((void*)"kRealClock30", 4);
    new (&m_clocks[5].m_clock) Clock((void*)"kCameraClock", 5);
    new (&m_clocks[6].m_clock) Clock((void*)"kCutsceneParticleClock", 6);
    new (&m_clocks[7].m_clock) Clock((void*)"kNetworkClock", 7);
    new (&m_clocks[8].m_clock) Clock((void*)"kTimer0Clock", 8);
    new (&m_clocks[9].m_clock) Clock((void*)"kTimer1Clock", 9);
    m_clocks[3].m_clock.field_08 |= 1;
    m_clocks[4].m_clock.field_08 |= 1;
    m_clocks[4].m_clock.field_0c = 30.0f;
    m_clocks[7].m_clock.field_08 |= 1;

    // UNRESOLVED: the original passes &g_17152b0 in rdi to this empty function
    // (declared without parameters in unk/ndlib-io.h).
    sub_0a46340();

    sub_0a442e0(&m_pads[0], 0, 3);
    sub_0a442e0(&m_pads[1], 1, 3);
    sub_0a442e0(&m_pads[2], 0, 0);
    sub_0a442e0(&m_pads[3], 1, 0);
    sub_0a442e0(&m_pads[4], 0, 0);
    sub_0a442e0(&m_pads[5], 1, 0);

    __builtin_memset(field_28, 0, sizeof(field_28));
    return false;
}

// @func 0x009b3e70
// INFERRED: when the flag is cleared, every pad blocks its buttons until released.
void Unk_NdFrameState::sub_09b3e70(bool value)
{
    if (value != field_08) {
        field_08 = value;
        if (!value) {
            for (int i = 0; i < 6; i++)
                m_pads[i].m_blocked = 0xffffffff;
        }
    }
}

// @func 0x009b3ec0
I32 Unk_NdFrameState::sub_09b3ec0() const
{
    return 5;
}

// @func 0x009b3ed0
I32 Unk_NdFrameState::sub_09b3ed0(I32 index) const
{
    return g_1524b60[index];
}

// @func 0x009b3ee0
// Pause (or unpause) the listed clocks.  The original has the loop unswitched on `pause`
// (count test first); stock clang 3.8.1 keeps one loop.
void Unk_NdFrameState::sub_09b3ee0(bool pause, const I32* pClocks, I32 count)
{
    for (I32 i = 0; i < count; i++) {
        if (pause)
            m_clocks[pClocks[i]].m_clock.sub_0a74d90();
        else
            m_clocks[pClocks[i]].m_clock.sub_0a74da0();
    }
}

// @func 0x009b3f50
void Unk_NdFrameState::sub_09b3f50(bool pause)
{
    Unk_1524a70_08* p = *(Unk_1524a70_08**)g_1524a70.pad_08;
    if (p->vf_00())
        sub_09b3ee0(pause, g_1524b80, 4);
    else
        sub_09b3ee0(pause, g_1524b60, 5);
}

// @func 0x009b40d0
void Unk_NdFrameState::vf_18(float dt)
{
    field_10 = dt;
    if (((const U8*)g_1524a70.field_20)[0x1a])
        dt = field_1c;
    float limit = 1.0f / field_20;
    field_0c = limit < dt ? limit : dt;

    const U8* gi = GameInfoBytes();
    float rate = *(const float*)(gi + 0x2ed8);
    float fps = rate > 0.0f ? rate : (gi[0x2edc] ? *(const float*)(gi + 0x2ee0) : -1.0);
    if (fps > 0.0f)
        field_0c = 1.0f / fps;
    field_0c = field_0c * field_24;
    if (gi[0x2ee4])
        field_0c = 1.0f / (float)*(const I32*)(gi + 0x2ee8);
    if (field_41)
        field_0c = (sub_0c6f700() * 0.375f + 0.625f) * field_0c;
    if (field_1b48)
        field_0c = *(const float*)(field_1b48 + 0x18);
    field_1b48 = NULL;

    for (int i = 0; i < 10; i++)
        m_clocks[i].m_clock.sub_0a74dd0();
}

// @func 0x009b43c0
// Same body as JogShuttleJob (inlined there on g_1524a70.field_18).
void Unk_NdFrameState::sub_09b43c0()
{
    sub_0a476c0(&m_jog[0]);
    if (m_clocks[0].m_clock.m_deltaTime != 0.0f) {
        sub_0a476c0(&m_jog[1]);
    } else {
        m_jog[1].field_10 = 0;
        m_jog[1].field_14 = 0;
        m_jog[1].field_18 = 0;
    }
}

// @func 0x009b4420
// Same body as PadJob (inlined there on g_1524a70.field_18).
void Unk_NdFrameState::sub_09b4420()
{
    // UNRESOLVED: the original passes 0 in edi (sub_0a4db80 is declared without
    // parameters in unk/ndlib-io.h; the callee ignores the register).
    field_1b28 = sub_0a4db80();
    for (int i = 0; i < 6; i++) {
        Unk_Joypad* pPad = &m_pads[i];
        pPad->m_pressed = 0;
        pPad->m_released = 0;
        if (field_08 || GameInfoBytes()[0x2e3d])
            sub_0a44aa0(pPad, field_08 != 0, 6);
        vf_28(&g_17152b0[pPad->m_port], pPad, i, field_0c);
    }
}

// @func 0x009b4670
void Unk_NdFrameState::sub_09b4670()
{
    if (field_1b40) {
        sub_0c6b090(field_1b40, 0, 0);
        field_1b40 = NULL;
    }
}

// @func 0x009b46a0
void Unk_NdFrameState::vf_20()
{
    if (g_1524a48[0] && GameInfoBytes()[0x2e9a])
        sub_0a4dcc0(field_1b28 & 1);
}

// @func 0x009b46d0
void Unk_NdFrameState::vf_28(const Unk_PadState* pState, Unk_Joypad* pPad, I32 index, float dt)
{
    sub_0a46570(pPad, pState, index);
    if (field_08)
        sub_0a44230(pPad);
}

// @func 0x009b4700
void Unk_NdFrameState::sub_09b4700(U32 mapId)
{
    for (int i = 0; i < 6; i++)
        sub_0a44600(&m_pads[i], mapId);
}

// @func 0x009b4770
void Unk_NdFrameState::sub_09b4770()
{
}

// @func 0x009b4780
bool Unk_NdFrameState::vf_30()
{
    return true;
}

// @func 0x009b4790
// Static initialiser of the TU: registers the four input jobs by name.
void sub_09b4790(void)
{
    sub_0002570(&s_keyboardJobRec, "KeyboardJob", KeyboardJob);
    sub_0002570(&s_mouseJobRec, "MouseJob", MouseJob);
    sub_0002570(&s_jogShuttleJobRec, "JogShuttleJob", JogShuttleJob);
    sub_0002570(&s_padJobRec, "PadJob", PadJob);
}
