// Per-object copies of two header helpers (provisional; original names UNRESOLVED).
//
// 492 translation units (every ndlib object and the other objects that carry the
// literal "An assertion fired in: %s @ line: %d\n") start with the same two
// functions, byte-identical in every copy (code_hash 067a7c8b..., 191 bytes, and
// 0f68aaf4..., 285 bytes). Each object has its own copy, so they have internal
// linkage in the original header. They have no callers in their own object, but
// the compiler still emitted them: reproduced here with __attribute__((used)).
// One more copy (0x0704d30, TU 725, DB name SafeSnprintf [inferred]) is the
// one every second helper calls, so the call is to an external function.
//
// Usage (one line per TU, preceded by one function marker per helper; the markers need
// sym= because the names are generated):
//   marker for 0x0XXXXXXX with sym=_ZL11sub_0XXXXXXXPcmPKcz
//   marker for 0x0YYYYYYY with sym=_ZL11sub_0YYYYYYYPKcibS0_z
//   ND_TU_STATIC_HELPERS(sub_0XXXXXXX, sub_0YYYYYYY)
// The checker reports W-MARKER-DANGLING for these markers (no function definition
// follows them textually); the build maps them through sym=.
//
// Evidence (sub_0bc3960 / sub_0bc3a20, TU 1373; identical everywhere):
//  * first:  returns false when size, buf or fmt is null; vsnprintf; a negative
//            result or one >= (int)size terminates buf[size-1] and returns false.
//            Q14: the size test is its own `if`, ahead of `if (!buf || !fmt)`: the
//            original tests size first, and one `!size || !buf || !fmt` condition is
//            reordered by argument rank (buf first) in clang 3.8.
//  * second: (file, line, result, fmt, ...): SafeSnprintf into a 0x200 stack buffer
//            with the "An assertion fired in" format, printf("%s"); then, if fmt,
//            vsnprintf into the same buffer and terminates at 0x1ff when the result
//            is >= 0x200 (unsigned compare); printf("%s") again (also when fmt is
//            null, printing the first text twice); returns `result`.
#pragma once

#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

bool SafeSnprintf(char *buf, size_t size, const char *fmt, ...);   // 0x0704d30

#define ND_TU_STATIC_HELPERS(snprintfName, assertMsgName)                               \
    __attribute__((used)) static bool snprintfName(char *buf, size_t size,             \
                                                   const char *fmt, ...)               \
    {                                                                                   \
        if (!size)                                                                      \
            return false;                                                               \
        if (!buf || !fmt)                                                               \
            return false;                                                               \
        va_list args;                                                                   \
        va_start(args, fmt);                                                            \
        int n = vsnprintf(buf, size, fmt, args);                                        \
        if (n >= 0 && n < (int)size)                                                    \
            return true;                                                                \
        buf[size - 1] = 0;                                                              \
        return false;                                                                   \
    }                                                                                   \
    __attribute__((used)) static bool assertMsgName(const char *file, int line,        \
                                                    bool result, const char *fmt, ...) \
    {                                                                                   \
        char buf[0x200];                                                                \
        SafeSnprintf(buf, sizeof(buf), "An assertion fired in: %s @ line: %d\n",        \
                     file, line);                                                       \
        printf("%s", buf);                                                              \
        va_list args;                                                                   \
        va_start(args, fmt);                                                            \
        if (fmt) {                                                                      \
            if ((unsigned)vsnprintf(buf, sizeof(buf), fmt, args) >= sizeof(buf))        \
                buf[sizeof(buf) - 1] = 0;                                               \
        }                                                                               \
        printf("%s", buf);                                                              \
        return result;                                                                  \
    }
