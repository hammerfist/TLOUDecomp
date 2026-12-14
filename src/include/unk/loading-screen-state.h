#pragma once
#include <stdint.h>

class Unk_LoadingScreen
{
public:
    Unk_LoadingScreen();
    void sub_0074730();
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
