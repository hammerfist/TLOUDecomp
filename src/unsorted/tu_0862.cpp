// Reconstruction of TU 862 (0x84bbb0..0x84bc3a, 2 functions) by o55-weap-1.
// No source-path string.  Module: gamelib (tu_modules.csv, neighbour interpolation, low).
//
// sub_084bbb0 (no callers, no table references) fills a settings record with defaults;
// sub_084bc10 (declared in unk/nav.h) gates building the search grid at login.  Field roles are
// UNRESOLVED; all names are placeholders.
#include <stdint.h>

#include "unk/startup.h"      // g_1524a70
#include "unk/search-map.h"   // g_1520754
#include "unk/nav.h"          // sub_084bc10

// Settings record (at least 0x44 bytes; byte +0x00 is not written).  [V 0x84bbc0..0x84bc06]
// File-local overlay: no other reconstructed TU touches it.
struct Unk_084bbb0
{
    uint8_t m_00;          // +0x00 (not written)
    bool    m_flags1[7];   // +0x01..+0x07 [V] cleared
    int32_t m_08;          // +0x08 [V] -1
    float   m_0c[4];       // +0x0c [V] 5, 0.9, 20, 7
    float   m_1c;          // +0x1c [V] 3.5
    float   m_20;          // +0x20 [V] 7
    int32_t m_24;          // +0x24 [V] 40
    float   m_28[4];       // +0x28 [V] 800, 6000, 3, 8
    bool    m_flags2[6];   // +0x38..+0x3d [V] cleared
    uint8_t pad_3e[2];
    int32_t m_40;          // +0x40 [V] 0
};

// @func 0x0084bbb0
void sub_084bbb0(Unk_084bbb0* p)
{
    // Statement order follows the image's store order [V 0x84bbc0..0x84bc06].
    for (int i = 0; i < 7; ++i)
        p->m_flags1[i] = false;
    p->m_08 = -1;
    p->m_flags2[0] = false;   // stored ahead of the other flags [V 0x84bbd8]
    p->m_0c[0] = 5.0f;
    p->m_0c[1] = 0.9f;
    p->m_0c[2] = 20.0f;
    p->m_0c[3] = 7.0f;
    p->m_20 = 7.0f;
    p->m_1c = 3.5f;
    p->m_24 = 40;
    for (int i = 1; i < 6; ++i)
        p->m_flags2[i] = false;
    p->m_28[0] = 800.0f;
    p->m_28[1] = 6000.0f;
    p->m_28[2] = 3.0f;
    p->m_28[3] = 8.0f;
    p->m_40 = 0;
}

// @func 0x0084bc10
// True when byte g_1520754+2 is set; otherwise byte +0x32 of g_1524a70.field_10 (false when that
// pointer is null).
bool sub_084bc10()
{
    if (g_1520754[2])
        return true;
    uint8_t* p = g_1524a70.field_10;
    if (!p)
        return false;
    return p[0x32] != 0;
}
