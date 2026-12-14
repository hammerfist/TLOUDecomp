#pragma once
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/job.h"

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
