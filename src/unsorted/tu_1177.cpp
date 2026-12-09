// TU 1177 (0xa4e070..0xa4e60c, 8 functions): path and short-name string helpers.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// It sits between prefetch.cpp (TU 1174) and the file-copy helpers (TU 1178)
// in the ndlib/io link range.  No function name is evidenced.
//
// Contents:
//  * the two per-object header helpers (unk/nd-tu-statics.h);
//  * 0xa4e250  file-name part of a path (after the last '/' or '\\');
//  * 0xa4e2a0  bounded string equality (n characters or up to a common NUL);
//  * 0xa4e2e0  replace both kinds of path separator by a given one;
//  * 0xa4e320  lower-case copy into a static buffer (Dinkumware _Getptolower);
//  * 0xa4e390 / 0xa4e4a0  base-42 encoding of a 32-bit value as exactly six
//    characters of '0123456789abcdefghijklmnopqrstuvwxyz#+-@~_' and its decoder.
//    The alphabet literal is 43 bytes with its NUL; the decoder's memchr scans all
//    43, but a NUL character never reaches it (each byte is tested first).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"

// @func 0x00a4e070 sym=_ZL11sub_0a4e070PcmPKcz
// @func 0x00a4e130 sym=_ZL11sub_0a4e130PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4e070, sub_0a4e130)

static const char s_alphabet[] = "0123456789abcdefghijklmnopqrstuvwxyz#+-@~_";   // 0x11627e1

// Static result buffer of sub_0a4e320 (0x1754410).
// UNRESOLVED: size; at most 0x800 bytes (the next referenced .bss object is 0x1754c10).
static char g_1754410[0x800];

// @func 0x00a4e250
// Returns the part of `path` after the last '/' or '\\' (the whole string when
// there is none).  No callers recorded.
const char *sub_0a4e250(const char *path)
{
    const char *name = path;
    for (const char *p = path;;) {
        char c = *p++;
        if (c == '\\' || c == '/')
            name = p;
        else if (c == 0)
            return name;
    }
}

// @func 0x00a4e2a0
// True when the first n characters of a and b are equal, or when both strings
// end (common NUL) before that.  n == 0 gives true.  No callers recorded.
bool sub_0a4e2a0(const char *a, const char *b, int n)
{
    for (; n != 0; --n, ++a, ++b) {
        if (*a != *b)
            return false;
        if (*a == 0)
            return true;
    }
    return true;
}

// @func 0x00a4e2e0
// Replaces every '/' and '\\' in `path` by `sep` (separators equal to `sep` are
// left alone).
void sub_0a4e2e0(char *path, char sep)
{
    for (char *p = path; *p != 0; ++p) {
        if ((*p == '/' || *p == '\\') && *p != sep)
            *p = sep;
    }
}

// @func 0x00a4e320
// Copies `str` lower-cased (Dinkumware tolower table) into the static buffer and
// returns it.  No length check.  No callers recorded.
const char *sub_0a4e320(const char *str)
{
    for (size_t i = 0;; ++i) {
        unsigned char c = (unsigned char)str[i];
        if (c == 0xff) {
            // INFERRED: the image stores 0xff without a table lookup (inlined
            // tolower macro treating 0xff as EOF).
            g_1754410[i] = (char)0xff;
            continue;
        }
        g_1754410[i] = (char)_Getptolower()[c];
        if (c == 0)
            break;
    }
    return g_1754410;
}

// @func 0x00a4e390
// Encodes `value` as six base-42 digits, most significant first.  `out` gets
// out[0] = 0 first; nothing else is written when value == 0, out is NULL or
// size < 7.  The image never writes a terminator at out[6].
void sub_0a4e390(uint32_t value, char *out, int size)
{
    if (out == NULL)
        return;
    out[0] = 0;
    if (value == 0 || size < 7)
        return;
    out[5] = s_alphabet[value % 42];
    out[4] = s_alphabet[(value / 42) % 42];
    out[3] = s_alphabet[(value / (42 * 42)) % 42];
    out[2] = s_alphabet[(value / (42 * 42 * 42)) % 42];
    out[1] = s_alphabet[(value / (42 * 42 * 42 * 42)) % 42];
    out[0] = s_alphabet[(value / (42u * 42 * 42 * 42 * 42)) % 42];
}

// @func 0x00a4e4a0
// Decodes six base-42 digits followed by a NUL; 0 for NULL, a character outside
// the alphabet, or a wrong length.
uint32_t sub_0a4e4a0(const char *str)
{
    if (str == NULL)
        return 0;
    const char *d[6];
    for (int i = 0; i < 6; ++i) {
        if (str[i] == 0)
            return 0;
        d[i] = (const char *)memchr(s_alphabet, str[i], sizeof(s_alphabet));
        if (d[i] == NULL)
            return 0;
    }
    if (str[6] != 0)
        return 0;
    uint32_t v = (uint32_t)(d[0] - s_alphabet);
    for (int i = 1; i < 6; ++i)
        v = v * 42 + (uint32_t)(d[i] - s_alphabet);
    return v;
}
