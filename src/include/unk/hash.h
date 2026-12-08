// Provisional declarations of the corelib hash functions (TU 1477 FNV, TU 1478 CRC-32).
// NOT an original header: names UNRESOLVED.  Owner: recon-f.  See
// docs/structures/type-system.md section 3 for the identification.
#ifndef UNK_HASH_H
#define UNK_HASH_H

#include <stdint.h>

// TU 1477: FNV hashes, prime 0x01000193 (32-bit) / 0x100000001b3 (64-bit).
// The offset basis is NOT built in: every variant takes it as `seed`
// (callers pass 0x811c9dc5 for the 32-bit forms).  Buffer variants return
// `seed` unchanged for len <= 0 (signed compare in the image).
uint32_t sub_0c68580(const void *data, int64_t len, uint32_t seed);   // FNV-1   32, buffer
uint32_t sub_0c685b0(const char *str, uint32_t seed);                 // FNV-1   32, C string
uint32_t sub_0c685e0(const void *data, int64_t len, uint32_t seed);   // FNV-1a  32, buffer
uint32_t sub_0c68610(const char *str, uint32_t seed);                 // FNV-1a  32, C string
uint64_t sub_0c68640(const void *data, int64_t len, uint64_t seed);   // FNV-1   64, buffer
uint64_t sub_0c68680(const char *str, uint64_t seed);                 // FNV-1   64, C string
uint64_t sub_0c686c0(const void *data, int64_t len, uint64_t seed);   // FNV-1a  64, buffer
uint64_t sub_0c68700(const char *str, uint64_t seed);                 // FNV-1a  64, C string

// TU 1478: CRC-32.
// Reflected CRC-32 (poly 0xEDB88320, table g_11967f0); the running value is
// complemented on entry and exit, so seed 0 gives the standard zlib CRC-32.
uint32_t sub_0c68740(const void *data, int32_t len, uint32_t seed);   // buffer
uint32_t sub_0c68770(const char *str, uint32_t seed);                 // C string
// MSB-first CRC-32 (poly 0x04C11DB7, table g_1196bf0), no complement: the
// StringId32 hash (type-system.md section 3).  NULL str returns seed.
uint32_t sub_0c687b0(uint32_t seed, const char *str);

#endif // UNK_HASH_H
