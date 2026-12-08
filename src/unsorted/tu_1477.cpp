// Reconstruction of TU 1477 (0xc68580..0xc6873b, 8 functions): FNV hashes.
//
// No source-path string is attributed to this TU (it lies between
// fixedsizeheap.cpp, TU 1474/1475, and job-system.cpp, TU 1480), so the file
// name is UNRESOLVED.  Identification (verified from the constants):
//   * prime 0x01000193 = 32-bit FNV prime, 0x100000001b3 = 64-bit FNV prime;
//   * "multiply then xor" = FNV-1, "xor then multiply" = FNV-1a.
// The offset basis is a parameter (callers pass 0x811c9dc5), see
// docs/structures/type-system.md section 3.
//
// Emission order in the image: for each width, FNV-1 buffer, FNV-1 string,
// FNV-1a buffer, FNV-1a string.  Buffer lengths are compared signed
// (`test rsi,rsi ; jle`), hence int64_t.  Bytes are zero-extended (movzx).

#include <stdint.h>

#include "unk/hash.h"

// @func 0x00c68580
// FNV-1, 32-bit, over len bytes.  Original name UNRESOLVED.
uint32_t sub_0c68580(const void *data, int64_t len, uint32_t seed)
{
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + len;
    uint32_t h = seed;
    if (len > 0) {
        do {
            h = (h * 0x01000193u) ^ *p++;
        } while (p < end);
    }
    return h;
}

// @func 0x00c685b0
// FNV-1, 32-bit, over a NUL-terminated string.  Original name UNRESOLVED.
uint32_t sub_0c685b0(const char *str, uint32_t seed)
{
    uint32_t h = seed;
    for (uint8_t c = (uint8_t)*str; c != 0; c = (uint8_t)*++str)
        h = (h * 0x01000193u) ^ c;
    return h;
}

// @func 0x00c685e0
// FNV-1a, 32-bit, over len bytes.  321 call sites (hash-table bucketing).
// Original name UNRESOLVED.
uint32_t sub_0c685e0(const void *data, int64_t len, uint32_t seed)
{
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + len;
    uint32_t h = seed;
    if (len > 0) {
        do {
            h = (h ^ *p++) * 0x01000193u;
        } while (p < end);
    }
    return h;
}

// @func 0x00c68610
// FNV-1a, 32-bit, over a NUL-terminated string.  Original name UNRESOLVED.
uint32_t sub_0c68610(const char *str, uint32_t seed)
{
    uint32_t h = seed;
    for (uint8_t c = (uint8_t)*str; c != 0; c = (uint8_t)*++str)
        h = (h ^ c) * 0x01000193u;
    return h;
}

// @func 0x00c68640
// FNV-1, 64-bit, over len bytes.  No callers in the image.  Original name UNRESOLVED.
uint64_t sub_0c68640(const void *data, int64_t len, uint64_t seed)
{
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + len;
    uint64_t h = seed;
    if (len > 0) {
        do {
            h = (h * 0x100000001b3ull) ^ *p++;
        } while (p < end);
    }
    return h;
}

// @func 0x00c68680
// FNV-1, 64-bit, over a NUL-terminated string.  No callers.  Original name UNRESOLVED.
uint64_t sub_0c68680(const char *str, uint64_t seed)
{
    uint64_t h = seed;
    for (uint8_t c = (uint8_t)*str; c != 0; c = (uint8_t)*++str)
        h = (h * 0x100000001b3ull) ^ c;
    return h;
}

// @func 0x00c686c0
// FNV-1a, 64-bit, over len bytes.  No callers.  Original name UNRESOLVED.
uint64_t sub_0c686c0(const void *data, int64_t len, uint64_t seed)
{
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + len;
    uint64_t h = seed;
    if (len > 0) {
        do {
            h = (h ^ *p++) * 0x100000001b3ull;
        } while (p < end);
    }
    return h;
}

// @func 0x00c68700
// FNV-1a, 64-bit, over a NUL-terminated string.  No callers.  Original name UNRESOLVED.
uint64_t sub_0c68700(const char *str, uint64_t seed)
{
    uint64_t h = seed;
    for (uint8_t c = (uint8_t)*str; c != 0; c = (uint8_t)*++str)
        h = (h ^ c) * 0x100000001b3ull;
    return h;
}
