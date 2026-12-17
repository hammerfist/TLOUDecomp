// Reconstruction of TU 1521 (0xc84080..0xc840ff, 2 functions).
// No source-path string is attributed to this TU; it sits between
// socket-ps4.cpp (1520) and msg.cpp (1523). Content: a bounded string copy
// that always terminates the destination, and a variant into a static buffer.
// File name UNRESOLVED.

#include <string.h>

#include <stddef.h>

static char g_1b764b0[0x80];   // static result buffer of sub_0c840c0

// @func 0x00c84080
// Copies at most n bytes of src into dst and forces dst[n-1] = 0; a NULL src
// yields an empty string. Returns dst. Original name UNRESOLVED.
char *sub_0c84080(const char *src, char *dst, size_t n)
{
    if (src) {
        strncpy(dst, src, n);
        dst[n - 1] = 0;
    } else {
        dst[0] = 0;
    }
    return dst;
}

// @func 0x00c840c0
// sub_0c84080(src, g_1b764b0, 0x80), inlined. Original name UNRESOLVED.
char *sub_0c840c0(const char *src)
{
    return sub_0c84080(src, g_1b764b0, sizeof(g_1b764b0));
}
