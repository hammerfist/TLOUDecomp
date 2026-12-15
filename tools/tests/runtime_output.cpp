// Isolated format tests plus a reconstructed address formatting call path.
#include <stdio.h>
#include <string.h>
#include "unk/startup.h"
#include "unk/sce-net.h"

void sub_0c82ff0(Unk_NetAddress*, int, int, int, int, uint16_t);
const char* sub_0c83020(const Unk_NetAddress*);
extern "C" float _FSin(float, unsigned);
extern "C" double _Sin(double, unsigned, int);
extern "C" float _FLog(float, int);

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)
extern "C" int probe() {
    Unk_NetAddress addr;
    sub_0c82ff0(&addr, 192, 0, 2, 255, 123);
    CHECK(!strcmp(sub_0c83020(&addr), "192.0.2.255") && addr.port == 123);
    char b[512];
    CHECK(snprintf(nullptr, 0, "x%*.*s", -7, 3, "abcdef") == 8);
    memset(b, '!', sizeof(b));
    CHECK(snprintf(b, 5, "abcd:%d", 12) == 7 && !strcmp(b, "abcd") && b[5] == '!');
    CHECK(snprintf(b, 1, "%d", 100) == 3 && !b[0]);
    CHECK(sprintf(b, "%% %#08x %+5d %.0u %#.0o", 42u, 3, 0u, 0u) > 0);
    CHECK(!strcmp(b, "% 0x00002a    +3  0"));
    CHECK(snprintf(b, sizeof(b), "%lld %zu %hd %hhu", -9223372036854775807LL-1,
                   size_t(123), 65535, 257) > 0);
    CHECK(!strcmp(b, "-9223372036854775808 123 -1 1"));
    CHECK(snprintf(b, sizeof(b), "%c%c%c", 'x', 0, 'y') == 3);
    CHECK(b[0] == 'x' && !b[1] && b[2] == 'y' && !b[3]);
    CHECK(snprintf(b, sizeof(b), "%.0f %.0f %.0f %.0f", .5, 1.5, 2.5, 3.5) == 7);
    CHECK(!strcmp(b, "0 2 2 4"));
    CHECK(snprintf(b, sizeof(b), "%.3g %.3g %#.3g %.1e", 999.5, .00009999, 2., 9.99) > 0);
    CHECK(!strcmp(b, "1e+03 0.0001 2.00 1.0e+01"));
    CHECK(snprintf(b, sizeof(b), "%a %.2a %020.2f", 0.125, 1.5, -0.0) > 0);
    CHECK(!strcmp(b, "0x1p-3 0x1.80p+0 -0000000000000000.00"));
    CHECK(snprintf(b, sizeof(b), "%.17g", __DBL_DENORM_MIN__) == 23);
    CHECK(!strcmp(b, "4.9406564584124654e-324"));
    CHECK(snprintf(b, 4, "%*d", 2147483647, 0) == 2147483647);
    CHECK(snprintf(b, 4, "%*d!", 2147483647, 0) < 0);
    CHECK(snprintf(b, 4, "%.*f", 2147483647, 0.) < 0);
    CHECK(snprintf(b, 4, "%") < 0);
    CHECK(_FSin(0.f, 1) == 1 && _FSin(0.f, 0) == 0);
    CHECK(_Sin(1.5707963267948966, 0, 0) > .99999999999);
    CHECK(_FLog(8, -1) == 3 && _FLog(100, 1) == 2 && _FLog(1, 0) == 0);
    return 0;
}
