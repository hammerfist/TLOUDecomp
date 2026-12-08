// Reconstruction of TU 1476 (0xc68570, 1 function).
// No source-path string; file name UNRESOLVED.
//
// Wrapper around sub_0cdf100 (TU 1592, in the statically linked SDK range,
// docs/toolchain.md section 6).  The callers (sub_098e060, sub_098e7b0) pass a
// string, its strlen and a 16-byte output buffer that they then read as two
// qwords; sub_0cdf100 returns 0x80480100 for a NULL input or output.  A 16-byte
// digest from a linked SDK archive suggests MD5 (libSceMd5 is listed in
// SCE_LIBVERSION) - INFERRED, not proven.

#include <stdint.h>

// TU 1592, SDK code (not reconstructed).  Returns 0 on success.
int32_t sub_0cdf100(const void *data, uint32_t size, uint8_t *digest);

// @func 0x00c68570
// Returns true when the SDK digest call succeeds.  Name UNRESOLVED.
bool sub_0c68570(const void *data, uint32_t size, uint8_t *digest)
{
    return sub_0cdf100(data, size, digest) == 0;
}
