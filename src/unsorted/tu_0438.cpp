// TU 438 (0x411da0..0x411f1f, 11 functions), source path unknown.
// Reconstruction by claude-opus.
//
// A network-game helper object with one virtual function (vtable 0x14b2980) and a global
// instance g_1520050.  Its Init registers a menu control-clicked handler (control
// 0x908b3894) that resets the object and, when it is active (network game and either the
// flag g_151f734+0xb4 or state 3), calls sub_03e71a0.  Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U8..U64
#include "unk/startup.h"   // g_156a480

// menuhost.cpp (TU 380): the menu host and its control-clicked handlers.
extern uint8_t g_158d680[];
typedef void (*Unk_ControlClickedFn)();
void AddControlClickedHandler(void* pHost, U32 controlId, Unk_ControlClickedFn fn, void* pUser);

extern uint8_t g_15dee08[];   // net game state; byte +0x32 set in network games
extern uint8_t g_151f734[];
extern void*   g_15c1f80;
void sub_03e71a0();
void sub_03a5c20(void* p, void* pData);

class Unk_NetHelper_14b2980
{
public:
    virtual bool IsActive();   // +0x00

    void Reset();
    void Init();
    void sub_0411e70();
    void sub_0411e80();
    void sub_0411e90();
    void sub_0411ea0();
    void sub_0411eb0();
    void sub_0411ed0();
    void* sub_0411ee0();

    U8   m_data[0x24];   // +0x08
    bool m_flag;         // +0x2c
    U8   pad_2d[3];
    I32  m_state;        // +0x30
};

extern Unk_NetHelper_14b2980 g_1520050;

// @func 0x00411da0
// Control-clicked handler (registered by Init).
static void sub_0411da0()
{
    g_1520050.Reset();
}

// @func 0x00411de0
void Unk_NetHelper_14b2980::Reset()
{
    const bool active = IsActive();
    m_state = 0;
    m_flag = false;
    if (active)
        sub_03e71a0();
}

// @func 0x00411e10
void Unk_NetHelper_14b2980::Init()
{
    m_state = 0;
    m_flag = false;
    AddControlClickedHandler(g_158d680, 0x908b3894, sub_0411da0, NULL);
}

// @func 0x00411e40
bool Unk_NetHelper_14b2980::IsActive()
{
    if (!g_15dee08[0x32])
        return false;
    return g_151f734[0xb4] || m_state == 3;
}

// @func 0x00411e70
void Unk_NetHelper_14b2980::sub_0411e70() {}

// @func 0x00411e80
void Unk_NetHelper_14b2980::sub_0411e80() {}

// @func 0x00411e90
void Unk_NetHelper_14b2980::sub_0411e90() {}

// @func 0x00411ea0
void Unk_NetHelper_14b2980::sub_0411ea0() {}

// @func 0x00411eb0
void Unk_NetHelper_14b2980::sub_0411eb0()
{
    m_flag = (*((const U8*)g_156a480 + 0x1b28) >> 1) & 1;
}

// @func 0x00411ed0
void Unk_NetHelper_14b2980::sub_0411ed0() {}

// @func 0x00411ee0
void* Unk_NetHelper_14b2980::sub_0411ee0()
{
    if (g_151f734[0xb4])
        sub_03a5c20(g_15c1f80, m_data);
    return m_data;
}
