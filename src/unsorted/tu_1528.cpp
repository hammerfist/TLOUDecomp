// Reconstruction of TU 1528 (0xc86aa0..0xc86b4b, 9 functions - complete).
// No source-path string is attributed to this TU.
//
// Accessors for the three assertion-related hooks and the assertion recursion
// counter.  Original names UNRESOLVED for all nine.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// TU-owned (.bss): no other TU accesses these, and every access is a direct rip-relative one.
static volatile int32_t  g_1b76780;     // assert recursion depth
static Unk_FormatHook    g_1b76788;
static Unk_AssertHandler g_1b76790;
static void             *g_1b76798;

// @func 0x00c86aa0
// SystemInit passes &sub_083a600.
void sub_0c86aa0(Unk_FormatHook hook)
{
    g_1b76788 = hook;
}

// @func 0x00c86ab0
// SystemInit passes &sub_083a780.
void sub_0c86ab0(Unk_AssertHandler handler)
{
    g_1b76790 = handler;
}

// @func 0x00c86ac0
// No callers found.  UNRESOLVED: type of the stored value.
void sub_0c86ac0(void *value)
{
    g_1b76798 = value;
}

// @func 0x00c86ad0
// 846 callers.
Unk_FormatHook sub_0c86ad0(void)
{
    return g_1b76788;
}

// @func 0x00c86ae0
// 4666 callers: every assert site fetches the handler through this function.
Unk_AssertHandler sub_0c86ae0(void)
{
    return g_1b76790;
}

// @func 0x00c86af0
// No callers found.
void *sub_0c86af0(void)
{
    return g_1b76798;
}

// @func 0x00c86b00
// Atomic post-increment of g_1b76780; returns the value before the increment.
// The original is a compare-exchange loop that loads the counter twice per
// iteration (once for the expected value, once to compute the new value).
int32_t sub_0c86b00(void)
{
    for (;;) {
        int32_t expected = g_1b76780;
        int32_t desired  = g_1b76780 + 1;
        if (__sync_bool_compare_and_swap(&g_1b76780, expected, desired))
            return expected;
    }
}

// @func 0x00c86b20
// Atomic decrement of g_1b76780 (same double-load compare-exchange loop).
// INFERRED: returns void - unlike sub_0c86b00 there is no explicit move of the
// old value into eax before 'ret', and no caller reads a result.
void sub_0c86b20(void)
{
    for (;;) {
        int32_t expected = g_1b76780;
        int32_t desired  = g_1b76780 - 1;
        if (__sync_bool_compare_and_swap(&g_1b76780, expected, desired))
            return;
    }
}

// @func 0x00c86b40
// No callers found.
void sub_0c86b40(void)
{
    g_1b76780 = 0;
}
