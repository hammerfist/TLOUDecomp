// Reconstruction of TU 853 (0x83a600..0x83a988, 3 functions).
// No source-path string is attributed to this TU (it sits directly after
// gamelib/util/exception-handling-ps4.cpp, TU 852).
//
// These are the assertion callbacks that SystemInit installs with
// sub_0c86aa0 / sub_0c86ab0.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <stdarg.h>
#include <stdio.h>

#include "unk/startup.h"

// The image contains exactly one copy of each literal below; the code compares
// POINTERS to them, so they are kept as shared objects here.
static const char kHalt[]         = "HALT";                      // 0x112b355
static const char kMaxRecursion[] = "MAX RECURSION EXCEEDED";    // 0x112b33e
static const char kUnknown[]      = "<unknown>";                 // 0x112b331

static const char kHaltFormat[] =                                // 0x112b11f
    "\n******************************************************************************\n"
    "***      HALT: %s\n"
    "***\n"
    "***  Function: %s\n"
    "***      File: %s\n"
    "***      Line: %d\n"
    "***     Built: %s\n"
    "******************************************************************************\n";

static const char kAssertFormat[] =                              // 0x112b22f
    "\n******************************************************************************\n"
    "*** ASSERTION: %s%s%s\n"
    "***\n"
    "***  Function: %s\n"
    "***      File: %s\n"
    "***      Line: %d\n"
    "***     Built: %s\n"
    "******************************************************************************\n";

// @func 0x0083a600
// Message-formatting hook (installed into g_1b76788).  Formats into one of two
// static 0x400-byte buffers selected by the assertion recursion depth, which
// it increments (sub_0c86b00); sub_083a780 decrements it again.
// Original name UNRESOLVED.
const char *sub_083a600(const char *fmt, ...)
{
    int32_t depth = sub_0c86b00();           // value before the increment
    if (depth > 1)
        return kMaxRecursion;

    char *buf = g_164ab40[depth];            // g_164ab40 + depth * 0x400
    buf[0] = 0;
    if (fmt) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, 0x3ff, fmt, args);
        buf[0x3ff] = 0;
        // (no va_end code is emitted)
    }
    return buf;
}

// @func 0x0083a6f0
// Formats the HALT / ASSERTION banner into a caller-supplied buffer.  The same
// logic is inlined in sub_083a780; this out-of-line copy has two other callers.
// UNRESOLVED: return type (eax is left as returned by snprintf).
void sub_083a6f0(char *buf, int size, const char *expr, const char *msg, const char *func,
                 const char *file, int line, const char *built)
{
    if (expr == kHalt) {                     // pointer comparison
        snprintf(buf, (size_t)(int64_t)size, kHaltFormat, msg, func, file, line, built);
    } else {
        const char *sep = (msg[0] != 0) ? "\n***   Message: " : "";
        snprintf(buf, (size_t)(int64_t)size, kAssertFormat, expr, sep, msg, func, file, line, built);
    }
}

// @func 0x0083a780
// Assertion handler (installed into g_1b76790; fetched by every assert site
// through sub_0c86ae0).  Always returns 0.  Original name UNRESOLVED.
int sub_083a780(const char *expr, const char *file, const char *func, const char *built,
                int line, const char *msg)
{
    char banner[0x800];                      // [rbp-0x930]
    char shortFile[0x100];                   // [rbp-0x130]

    if (!msg)
        msg = sub_083a600(0);

    if (!expr)
        expr = kHalt;
    if (!file)
        file = kUnknown;
    if (!func)
        func = kUnknown;
    if (!built)
        built = kUnknown;

    sub_0c86b50(file, shortFile, 0x100);

    if (msg != kMaxRecursion) {              // pointer comparison
        // NOTE: the caller-supplied texts are passed as the FORMAT argument.
        snprintf(g_164b340, 0xff, expr);
        snprintf(g_164b440, 0xff, msg);
        snprintf(g_164b540, 0xff, func);
        snprintf(g_164b640, 0xff, shortFile);
        g_164b740 = g_164b340;
        g_164b748 = g_164b440;
        g_164b750 = g_164b540;
        g_164b758 = g_164b640;
        g_164b760 = line;

        if (expr == kHalt) {                 // pointer comparison
            snprintf(banner, 0x7ff, kHaltFormat, msg, func, shortFile, line, built);
        } else {
            const char *sep = (msg[0] != 0) ? "\n***   Message: " : "";
            snprintf(banner, 0x7ff, kAssertFormat, expr, sep, msg, func, shortFile, line, built);
        }

        printf("%s", banner);
        sub_0c84610(6);
        sub_0c84a70("%s", banner);
    }

    sub_0c86b20();
    return 0;
}
