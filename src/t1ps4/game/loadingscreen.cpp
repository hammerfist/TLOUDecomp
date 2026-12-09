// t1ps4/src/game/loadingscreen.cpp (TU 80, 0x746a0..0x74a21, 6 functions; 5 reconstructed).
// Reconstruction by opus55-nav-1.  Path from the source-file string passed by 0x74730.
//
// Loading-screen state: an enable flag and a small state machine (0..5) updated every
// frame by 0x74730 (UNRESOLVED: not reconstructed; a jump table over states 0..4 that
// spawns and fades an effect via 0x16970f0 using settings looked up by id 0x299caa9c).
// Names are placeholders.
#include <stddef.h>
#include <stdint.h>

class Unk_LoadingScreen
{
public:
    Unk_LoadingScreen();
    void SetEnabled(bool enabled);

    bool     m_enabled;    // +0x00
    bool     field_01;
    int32_t  field_04;
    uint64_t field_08;
    int32_t  m_state;      // +0x10 0..5
    float    m_time;       // +0x14 state end time
    int32_t  m_frame;      // +0x18 frame of the last change (0xc0000000 = none)
    int32_t  field_1c;
    bool     m_spawned;    // +0x20
    uint64_t m_hEffect;    // +0x28
    int32_t  field_30;
};

// @func 0x000746a0
int32_t sub_00746a0()
{
    return 0;
}

// @func 0x000746b0
Unk_LoadingScreen::Unk_LoadingScreen()
{
    m_enabled = false;
    field_01 = false;
    field_04 = 0;
    field_08 = 0;
    m_state = 5;
    m_frame = (int32_t)0xc0000000;
    field_1c = 0;
    m_spawned = false;
    m_hEffect = 0;
    field_30 = 0;
}

// @func 0x000746f0
// Callers sub_0377930, sub_06474d0, sub_0647740, sub_0648290, sub_064e2d0.
void Unk_LoadingScreen::SetEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    int32_t state = 0;
    if (!enabled)
        state = m_state ? 3 : 4;
    m_state = state;
    m_frame = (int32_t)0xc0000000;
}

// @func 0x00074720
void sub_0074720()
{
}

// @func 0x00074a20
void sub_0074a20()
{
}
