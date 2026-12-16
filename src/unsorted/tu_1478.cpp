// Reconstruction of TU 1478 (0xc68740..0xc687ec, 3 functions): CRC-32.
//
// No source-path string is attributed to this TU; file name UNRESOLVED.
// Tables (verified byte-for-byte against generated tables, recon-f):
//   g_11967f0  standard reflected CRC-32 table, polynomial 0xEDB88320 (zlib/IEEE)
//   g_1196bf0  MSB-first CRC-32 table, polynomial 0x04C11DB7
// The tables are standard constants and are not reproduced here.
// sub_0c687b0 is the StringId32 hash (docs/structures/type-system.md section 3).

#include <stdint.h>

#include "unk/hash.h"

extern const uint32_t g_11967f0[256];   // reflected CRC-32 table (.rodata)
extern const uint32_t g_1196bf0[256];   // MSB-first CRC-32 table (.rodata)

// @func 0x00c68740
// Reflected CRC-32 over len bytes, continuing from `seed` (complemented on entry
// and exit, so seed 0 = standard CRC-32 of the buffer).  len <= 0 returns seed.
// Original name UNRESOLVED.
uint32_t sub_0c68740(const void *data, int32_t len, uint32_t seed)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = ~seed;
    for (int32_t i = len; i > 0; --i)
        crc = (crc >> 8) ^ g_11967f0[(uint8_t)(crc ^ *p++)];
    return ~crc;
}

// @func 0x00c68770
// Reflected CRC-32 over a NUL-terminated string, same seed convention.
// Original name UNRESOLVED.
uint32_t sub_0c68770(const char *str, uint32_t seed)
{
    uint32_t crc = ~seed;
    for (uint8_t c = (uint8_t)*str; c != 0; c = (uint8_t)*++str)
        crc = (crc >> 8) ^ g_11967f0[(uint8_t)(crc ^ c)];
    return ~crc;
}

// @func 0x00c687b0
// MSB-first CRC-32, no complement: h = (h << 8) ^ T[(h >> 24) ^ c].  NULL or
// empty str returns seed.  Called with seed 0 by the string-id hook sub_0be8620.
// Original name UNRESOLVED (role: StringId32 hash).
uint32_t sub_0c687b0(uint32_t seed, const char *str)
{
    uint32_t h = seed;
    if (str) {
        for (; *str; ++str)
            h = g_1196bf0[(h >> 24) ^ (uint8_t)*str] ^ (h << 8);   // Q14: table term first (operand order)
    }
    return h;
}
