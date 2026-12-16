// Reconstruction of TU 215 (0x1b0d50..0x1b0db0, 1 function) by o55-weap-1.
// No source-path string.  Module: game/ai/component (tu_modules.csv, neighbour interpolation,
// medium).  sub_01b0d50 initialises a 0xa0-byte record held by several AI objects (callers
// ProcessPhantomShooter::$TypeFactory 0x8c340, 0x8c400, 0x969d0).  Field roles are
// UNRESOLVED; names are placeholders.
#include <stdint.h>
#include <string.h>

// File-local overlay (0xa0 bytes, cleared as a whole).  [V 0x1b0d58..0x1b0da5]
struct Unk_01b0d50
{
    uint32_t m_00;        // +0x00 [V] 0x61000 (flag bits, UNRESOLVED)
    uint8_t  pad_04[0x24];
    bool     m_28;        // +0x28 [V] false
    uint8_t  pad_29[3];
    float    m_2c;        // +0x2c [V] 1.0
    uint8_t  pad_30[0x34];
    float    m_64;        // +0x64 [V] 1.0
    float    m_68;        // +0x68 [V] 0.2
    uint8_t  pad_6c[0x10];
    int32_t  m_7c[4];     // +0x7c [V] 1, 1, 0, -1 (16-byte constant 0x10aca90)
    int32_t  m_8c;        // +0x8c [V] 0
    uint8_t  pad_90[4];
    int32_t  m_94;        // +0x94 [V] 0
    uint8_t  pad_98[8];
};

// @func 0x001b0d50
void sub_01b0d50(Unk_01b0d50* p)
{
    // The original inlined this memset as five stores.
    memset(p, 0, sizeof(*p));
    p->m_64 = 1.0f;
    p->m_2c = 1.0f;
    p->m_28 = false;
    p->m_68 = 0.2f;
    p->m_8c = 0;
    p->m_00 = 0x61000;
    p->m_7c[0] = 1;
    p->m_7c[1] = 1;
    p->m_7c[2] = 0;
    p->m_7c[3] = -1;
    p->m_94 = 0;
}
