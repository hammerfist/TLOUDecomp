// Partial reconstruction of TU 1529 (0xc86b50..0xc86c2b, 2 functions).
// No source-path string is attributed to this TU.
//
// Status: compiles (tlou.py build); see the DB for per-function status.

#include <string.h>

#include "unk/startup.h"

// @func 0x00c86b50
// Copies 'path' into 'out', dropping everything up to and including the first
// "src" plus one following character (so ".../shared/src/common/x.cpp" becomes
// "common/x.cpp").  Used by the assertion handler to shorten __FILE__.
// Original name UNRESOLVED.
char *sub_0c86b50(const char *path, char *out, size_t outSize)
{
    out[0] = 0;
    if (path) {
        const char *start = strstr(path, "src");
        if (start) {
            start += 4;
            if (!(start < path + strlen(path)))
                start = path;
        } else {
            start = path;
        }
        strncpy(out, start, outSize);
        out[outSize - 1] = 0;
    }
    return out;
}

char g_1b767a0[0x104];   // static result buffer of sub_0c86bc0

// @func 0x00c86bc0
// sub_0c86b50(path, g_1b767a0, 0x104), inlined: the shortened path in a static
// buffer. Used for the file name in allocation-failure messages (memory.cpp,
// allocator-pool.cpp). Original name UNRESOLVED.
const char *sub_0c86bc0(const char *path)
{
    return sub_0c86b50(path, g_1b767a0, sizeof(g_1b767a0));
}
