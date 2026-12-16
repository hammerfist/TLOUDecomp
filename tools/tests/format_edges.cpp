// Isolated narrow format contracts. No project data or original executable.
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

// Retry after truncation with the same arguments, as both stream adapters do.
static bool retry(size_t first, const char* expected, size_t length, const char* fmt, ...) {
    char small[2050], full[2052];
    va_list ap, copy;
    va_start(ap, fmt);
    va_copy(copy, ap);
    small[first] = '!';
    int a = vsnprintf(small, first, fmt, copy);
    va_end(copy);
    full[length + 1] = '!';
    int b = vsnprintf(full, length + 1, fmt, ap);
    va_end(ap);
    size_t kept = length < first ? length : first - 1;
    return a == int(length) && b == a && !memcmp(small, expected, kept) &&
           !small[kept] && small[first] == '!' && !memcmp(full, expected, length) &&
           !full[length] && full[length + 1] == '!';
}

extern "C" int probe() {
    char expected[2050];
    memset(expected, '0', sizeof(expected));
    expected[0] = '-';
    const int capacities[] = {512, 2048};
    for (int cap : capacities) {
        for (int n = cap - 1; n <= cap + 1; ++n) {
            expected[n-1] = '7';
            CHECK(retry(cap, expected, n, "%0*d", n, -7));
            expected[n-1] = '0';
        }
    }
    CHECK(retry(1, "X\0Y", 3, "X%cY", 0));
    CHECK(retry(2, "X\0Y", 3, "X%cY", 0));
    CHECK(retry(3, "X\0Y", 3, "X%cY", 0));
    CHECK(retry(4, "X\0Y", 3, "X%cY", 0));
    CHECK(retry(2, "abcdefg", 7, "%.*s", -2, "abcdefg"));
    const char raw[3] = {'x','y','z'};
    CHECK(retry(1, "xyz  ", 5, "%*.*s", -5, 3, raw));
    CHECK(retry(3, "   +", 4, "%+4.0d", 0));
    CHECK(retry(3, "0//", 3, "%#.0o/%#.0x/%.0u", 0u, 0u, 0u));
    CHECK(retry(6, "  0X00AF", 8, "%#08.4X", 175u));
    CHECK(retry(3, "001", 3, "%#.3o", 1u));
    CHECK(retry(3, "1   ", 4, "%0*d", -4, 1));
    CHECK(retry(1, "", 0, "%.0s", raw));
    CHECK(retry(3, "18446744073709551615", 20, "%llu", ~0ULL));
    CHECK(retry(3, "-9223372036854775808", 20, "%td", -__LONG_MAX__-1));
    CHECK(retry(4, "0x2p+0", 6, "%.0a", 1.5));
    CHECK(retry(4, "0x1.2p+0", 8, "%.1a", 1.15625));
    CHECK(retry(4, "-0X0.P+0", 8, "%#.0A", -0.0));
    CHECK(retry(2, "    +INF", 8, "%+08F", __builtin_inf()));
    CHECK(retry(2, "nan", 3, "%g", __builtin_nan("")));
    CHECK(retry(5, "1/2/3/4/5/6/7/8/9", 17, "%d/%d/%d/%d/%d/%d/%d/%d/%d",
                1, 2, 3, 4, 5, 6, 7, 8, 9));
    CHECK(retry(5, "123456789", 9, "%.0f%.0f%.0f%.0f%.0f%.0f%.0f%.0f%.0f",
                1., 2., 3., 4., 5., 6., 7., 8., 9.));
    CHECK(snprintf(nullptr, 0, "%.*e", __INT_MAX__-6, 1.) == __INT_MAX__);
    CHECK(snprintf(nullptr, 0, "%.*e", __INT_MAX__-5, 1.) < 0);
    CHECK(snprintf(nullptr, 0, "%.*d", __INT_MAX__, 1) == __INT_MAX__);
    CHECK(snprintf(nullptr, 0, "%.*d", __INT_MAX__, -1) < 0);
    CHECK(snprintf(nullptr, 0, "%*u", -__INT_MAX__-1, 0u) < 0);

    // Independent decimal expectations come from Python in the test hook.
    struct Input { double number; char fmt[32], reference[512]; } input;
    for (;;) {
        __asm__ volatile ("int $0x7f" :: "D"(&input) : "memory");
        if (!input.fmt[0]) break;
        char result[512];
        CHECK(snprintf(result, sizeof(result), input.fmt, input.number)
              == int(strlen(input.reference)));
        CHECK(!strcmp(result, input.reference));
    }
    return 0;
}
