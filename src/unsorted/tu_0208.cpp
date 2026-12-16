// Reconstruction of TU 208 (0x1a9020..0x1a9090, 3 functions) by o55-weap-1.
// No source-path string.  Module: game/ai/component (tu_modules.csv, neighbour interpolation,
// medium).
//
// A two-byte record: a byte value and a byte of flag bits.  sub_01a9040 packs it from a source
// record of bytes.  Bit meanings are UNRESOLVED; bit 0x40 is set by both initialisers, bit 0x80 is
// kept by sub_01a9030.  All names are placeholders.
#include <stdint.h>

// Packed record (2 bytes).  [V 0x1a9020..0x1a908c]
struct Unk_1a9020
{
    uint8_t m_value;        // +0x00 [V]
    uint8_t m_bit0   : 1;   // +0x01 bit 0 [V] from src +0x04
    uint8_t m_bit1   : 1;   //       bit 1 [V] set by sub_01a9040
    uint8_t m_bit2   : 1;   //       bit 2 [V] from src +0x06
    uint8_t m_bit3   : 1;   //       bit 3 [V] from src +0x08
    uint8_t m_bit4   : 1;   //       bit 4 [V] from src +0x07
    uint8_t m_bits56 : 2;   //       bits 5-6 [V] bit 5 from src +0x09, bit 6 then forced on
    uint8_t m_bit7   : 1;   //       bit 7 [V] kept by sub_01a9030
};

// Source of sub_01a9040 (bytes read at the offsets below).  [V]
struct Unk_1a9040_src
{
    uint8_t m_value;   // +0x00
    uint8_t pad_01[3];
    bool    m_b4;      // +0x04
    uint8_t pad_05;
    bool    m_b6;      // +0x06
    bool    m_b7;      // +0x07
    bool    m_b8;      // +0x08
    bool    m_b9;      // +0x09 (unmasked shift: a bool) [V 0x1a9082]
};

// @func 0x001a9020
void sub_01a9020(Unk_1a9020* p)
{
    *(uint16_t*)p = 0;
}

// @func 0x001a9030
void sub_01a9030(Unk_1a9020* p)
{
    p->m_value = 0;
    uint8_t* pFlags = (uint8_t*)p + 1;
    *pFlags = (*pFlags & 0x80) | 0x40;
}

// @func 0x001a9040
void sub_01a9040(Unk_1a9020* p, const Unk_1a9040_src* pSrc)
{
    if (!pSrc)
        return;
    p->m_value = pSrc->m_value;
    p->m_bit1 = 1;
    p->m_bit0 = pSrc->m_b4;
    p->m_bit2 = pSrc->m_b6;
    p->m_bit3 = pSrc->m_b8;
    p->m_bit4 = pSrc->m_b7;
    p->m_bits56 = pSrc->m_b9 | 2;   // Q14: one store (bit 5 from m_b9, bit 6 set); same value as assigning then OR-ing 2
}
