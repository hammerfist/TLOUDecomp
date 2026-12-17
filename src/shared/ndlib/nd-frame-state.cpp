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
static void KeyboardJob(uint64_t arg);     // 0x09b4250
static void MouseJob(uint64_t arg);        // 0x09b4270
static void JogShuttleJob(uint64_t arg);   // 0x09b4290
static void PadJob(uint64_t arg);          // 0x09b42f0

// @func 0x009b36f0 sym=_ZL11sub_09b36f0PcmPKcz
// @func 0x009b37b0 sym=_ZL11sub_09b37b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b36f0, sub_09b37b0)


// Object behind g_1524a70 +0x08 (only slot +0x00 is called here, returns bool).
class Unk_1524a70_08
{
public:
    virtual bool vf_00();
};

#include "unk/nd-frame-state.h"

static_assert(offsetof(Unk_NdFrameState, m_mouse) == 0x31c, "m_mouse");
static_assert(offsetof(Unk_NdFrameState, m_jog) == 0x768, "m_jog");
static_assert(offsetof(Unk_NdFrameState, m_pads) == 0x830, "m_pads");
static_assert(offsetof(Unk_NdFrameState, m_keyboard) == 0x1a90, "m_keyboard");
static_assert(offsetof(Unk_NdFrameState, field_1b28) == 0x1b28, "field_1b28");
static_assert(offsetof(Unk_NdFrameState, field_1b48) == 0x1b48, "field_1b48");

// Pausable clock lists (indices into m_clocks): 5 entries normally, 4 when the object at
// g_1524a70 +0x08 says so.  .data, defined in this TU.
static I32 g_1524b60[5] = { 1, 0, 5, 6, 2 };
static I32 g_1524b80[4] = { 1, 0, 6, 2 };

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
// (count test first).
void Unk_NdFrameState::sub_09b3ee0(bool pause, const I32* pClocks, I32 count)
{
    // Q14: written as the two loops of the unswitched original (count test first).
    if (count <= 0)
        return;
    if (pause) {
        for (I32 i = 0; i < count; i++)
            m_clocks[pClocks[i]].m_clock.sub_0a74d90();
    } else {
        for (I32 i = 0; i < count; i++)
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
    field_1b28 = sub_0a4db80(0);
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


#include "../corelib/job/job-system.h"

static Unk_NdFrameState* inputFrame() { return (Unk_NdFrameState*)g_1524a70.field_18; }

// @func 0x009b4250
void KeyboardJob(uint64_t) { inputFrame()->m_keyboard.sub_0a4ddf0(); }

// @func 0x009b4270
void MouseJob(uint64_t) { sub_0a47310(&inputFrame()->m_mouse); }

// @func 0x009b4290
void JogShuttleJob(uint64_t) {
    auto f=inputFrame();
    sub_0a476c0(&f->m_jog[0]);
    // The second device is read only while the clock runs; otherwise its jog / shuttle words
    // are cleared [V 0x9b42ba: equal -> 0x9b42d3 clears +0x10..+0x1b].
    if (f->m_clocks[0].m_clock.m_deltaTime!=0)
        sub_0a476c0(&f->m_jog[1]);
    else {
        f->m_jog[1].field_10=0;
        f->m_jog[1].field_14=0;
        f->m_jog[1].field_18=0;
    }
}

// @func 0x009b42f0
void PadJob(uint64_t) {
    auto f=inputFrame();
    f->field_1b28=sub_0a4db80(0);
    for (int i=0;i<6;++i) {
        auto& pad=f->m_pads[i];
        pad.m_pressed=pad.m_released=0;
        if (f->field_08 || ((U8*)g_1524a70.field_00)[0x2e3d])
            sub_0a44aa0(&pad,f->field_08!=0,6);
        f->vf_28(&g_17152b0[pad.m_port],&pad,i,f->field_0c);
    }
}

// The entry point, then every other word cleared (one memset of +0x08..+0x3f [V 0x9b4595]).
static inline void SetJobDesc(Unk_JobDesc& desc, void (*entry)(uint64_t))
{
    desc.field_00=entry;
    desc.field_08=0;
    for (int i=0;i<5;++i)
        desc.field_10[i]=0;
    desc.field_38=0;
}

// @func 0x009b44f0
void sub_09b44f0(Unk_NdFrameState* f) {
    RECON_ASSERT(!f->field_1b40,"!m_pInputDevicesCounter",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/nd-frame-state.cpp",
                 "KickInputDevices",364);
    f->field_1b40=sub_0c6a5e0("",0,"",0);
    auto jobs=sub_0c6aa30(4,2,63);
    // One descriptor per job, each in its own stack slot [V 0x9b4580, 0x9b45d6, 0x9b4612].
    Unk_JobDesc pad;
    SetJobDesc(pad,PadJob);
    pad.field_10[0]=U64(f->field_1b40);
    U32 count=U32(sub_0c6abd0(jobs,&pad,1));
    if (f->field_318) {
        Unk_JobDesc mouse;
        SetJobDesc(mouse,MouseJob);
        mouse.field_10[0]=U64(f->field_1b40);
        count+=U32(sub_0c6abd0(jobs,&mouse,1));
        Unk_JobDesc keyboard;
        SetJobDesc(keyboard,KeyboardJob);
        keyboard.field_10[0]=U64(f->field_1b40);
        count+=U32(sub_0c6abd0(jobs,&keyboard,1));
    }
    __atomic_exchange_n(&f->field_1b40->field_20,count,__ATOMIC_SEQ_CST);
    sub_0c6a820(f->field_1b40,count);
    sub_0c6ab40(jobs);
}
