// Reconstruction of TU 75 (0x6edc0..0x6ef76, 5 functions) by opus-night.
// No source-path string; it follows t1ps4/src/game/devmenu.cpp (TU 74) and TU 76 has none either,
// so it is a game TU of unknown name.
//
// A 64-bit flag set of installed add-on content, one instance g_156aed8 (cleared by GameInitInternal,
// read by trophymanager.cpp and the menus).  The DC table 0xd2a75673 lists the add-ons:
// {count, entries}, each entry {label, bit} (0x10 bytes); sub_006ee60 sets the bit of every
// entry (or of the entries whose bit is `id`) whose label the entitlements object g_16f7c68 knows
// (sce-net.h).  Names of the table and its fields are INFERRED.
//
// UNRESOLVED:
//   * sub_006edc0 returns 0 (xor eax, eax) beside the clear; GameInitInternal ignores it.  The return
//     type is a placeholder.
//   * sub_006ef60 sets bit 3 of the first byte before every test (0x6ef63): kept as in the image;
//     its meaning is unknown.
//   * sub_006ee00 never reads its first argument.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-trophy.h"   // sub_006ef60, g_156aed8, the TU 75 declarations
#include "unk/script.h"        // LookupPointer
#include "unk/sce-net.h"       // Unk_Entitlements g_16f7c68

// DC table 0xd2a75673 (layout [V 0x6ee17, 0x6ee1f, 0x6ee30]).
struct Unk_AddonEntry
{
    const char* m_label;   // +0x00 [V 0x6eeba] passed to Unk_Entitlements::sub_09abcd0
    I32         m_bit;     // +0x08 [V]
    U8          pad_0c[4];
};
struct Unk_AddonTable
{
    I32                   m_count;     // +0x00 [V]
    U8                    pad_04[4];
    const Unk_AddonEntry* m_entries;   // +0x08 [V]
};

// @func 0x0006edc0
I32 sub_006edc0(void* p)
{
    *(uint64_t*)p = 0;
    return 0;
}

// @func 0x0006edd0
void sub_006edd0(void* p, I32 bit, bool value)
{
    if (bit < 64) {
        uint64_t* pBits = (uint64_t*)p;
        uint64_t word = (uint64_t)(int64_t)bit;
        uint64_t mask = (uint64_t)1 << bit;
        if (value)
            pBits[word >> 6] |= mask;
        else
            pBits[word >> 6] &= ~mask;
    }
}

// @func 0x0006ee00
const void* sub_006ee00(void* p, I32 bit)
{
    const Unk_AddonTable* pTable = (const Unk_AddonTable*)LookupPointer(0xd2a75673);
    for (int64_t i = 0; i < pTable->m_count; i++) {
        if (pTable->m_entries[i].m_bit == bit)
            return &pTable->m_entries[i];
    }
    return NULL;
}

// @func 0x0006ee60
// Refreshes the entitlements, then sets the bit of each add-on whose label is known; with id != 0
// only the entries whose bit is id.
void sub_006ee60(void* p, I32 id)
{
    uint64_t* pBits = (uint64_t*)p;
    g_16f7c68.sub_09ab730();
    const Unk_AddonTable* pTable = (const Unk_AddonTable*)LookupPointer(0xd2a75673);
    for (int64_t i = 0; i < pTable->m_count; i++) {
        if ((id == 0 || pTable->m_entries[i].m_bit == id) &&
            g_16f7c68.sub_09abcd0(pTable->m_entries[i].m_label)) {
            int64_t bit = pTable->m_entries[i].m_bit;
            pBits[(uint64_t)bit >> 6] |= (uint64_t)1 << bit;
        }
    }
}

// @func 0x0006ef60
bool sub_006ef60(void* p, I32 bit)
{
    *(U8*)p |= 8;
    const uint64_t* pBits = (const uint64_t*)p;
    return (pBits[(uint64_t)(int64_t)bit >> 6] >> (bit & 63)) & 1;
}
