// Exercise a reconstructed parser entry point with synthetic inputs and no platform libraries.
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

extern "C" int inet_pton(int, const char*, void*);
extern "C" size_t strftime(char*, size_t, const char*, const tm*);
bool sub_0be7b00(const char*, double*);
extern "C" unsigned long _Stoul(const char*, char**, int);
extern "C" unsigned long long _Stoull(const char*, char**, int);
extern "C" int strcpy_s(char*, size_t, const char*);
extern "C" int strcat_s(char*, size_t, const char*);
extern "C" const short* _Getptoupper();
extern "C" const short* _Getptolower();
static int error_code;
extern "C" int* __error() { return &error_code; }

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

extern "C" int probe() {
    char* end;
    CHECK(_Stoul(" -1!", &end, 10) == ~0UL && *end == '!');
    CHECK(_Stoull("18446744073709551615", &end, 10) == ~0ULL && !*end);
    error_code = 0;
    CHECK(_Stoull("-18446744073709551616x", &end, 10) == ~0ULL && *end == 'x' && error_code == 34);
    CHECK(_Stoul("0xffff", nullptr, 0) == 65535);
    CHECK(_Stoul("010", nullptr, 0) == 8);
    CHECK(_Stoul("z", nullptr, 36) == 35);
    CHECK(_Stoull("  +", &end, 10) == 0 && *end == ' ');
    CHECK(strtol("-9223372036854775809", nullptr, 10) == -__LONG_MAX__-1);
    CHECK(strtol("9223372036854775808", nullptr, 10) == __LONG_MAX__);
    char target[6] = {'x', 'x', 'x', 'x', 'x', '!'};
    CHECK(!strcpy_s(target, 5, "abc") && !strcat_s(target, 5, "d") && !strcmp(target, "abcd"));
    CHECK(strcat_s(target, 5, "e") == 34 && !*target && target[5] == '!');
    CHECK(strcpy_s(target, 5, "abcde") == 34 && !*target && target[5] == '!');
    CHECK(!strcpy_s(target, 5, "abc") && strcpy_s(target, 5, target+1) == 22 && !*target);
    CHECK(strcpy_s(target, 0, "x") == 22 && strcpy_s(target, 5, nullptr) == 22);
    CHECK(_Getptoupper()['z'] == 'Z' && _Getptolower()['A'] == 'a');
    CHECK(_Getptoupper()[-1] == -1 && _Getptolower()[-128] == 128 && _Getptolower()[255] == 255);
    const char* text = "  -12.25e+1tail";
    CHECK(strtod(text, &end) == -122.5 && !strcmp(end, "tail"));
    CHECK(strtod("0x1.8p+2", nullptr) == 6);
    CHECK(strtod("2e-", &end) == 2 && *end == 'e');
    CHECK(strtod("1.00000000000000011102230246251565404236316680908203125", nullptr) == 1);
    CHECK(strtod("1.00000000000000011102230246251565404236316680908203126", nullptr) > 1);
    CHECK(strtod("5e-324", nullptr) == __DBL_DENORM_MIN__);
    CHECK(strtod("0x1p-1075", nullptr) == 0);
    CHECK(__builtin_isinf(strtod("-1e999", nullptr)) && error_code == 34);
    CHECK(__builtin_isnan(strtod("nan(payload)", &end)) && !*end);
    text = "  .e";
    CHECK(strtod(text, &end) == 0 && end == text);

    char buf[40];
    float f[7] = {};
    long long value = 0;
    int a, b;
    unsigned u;
    double d;
    CHECK(sub_0be7b00("-2.75e2", &d) && d == -275);
    CHECK(!sub_0be7b00("4.1.2", &d));
    CHECK(!sub_0be7b00("+", &d));
    CHECK(sscanf(" item abc 017,0xF", " item %s %i,%i", buf, &a, &b) == 3);
    CHECK(!strcmp(buf, "abc") && a == 15 && b == 15);
    CHECK(sscanf("42 ff -9223372036854775808", "%d %x %lld", &a, &u, &value) == 3);
    CHECK(a == 42 && u == 255 && value == -9223372036854775807LL-1);
    CHECK(sscanf("1 2 3 4 5 6 7 8", "%i %f %f %f %f %f %f %f",
                 &a, f, f+1, f+2, f+3, f+4, f+5, f+6) == 8);
    CHECK(a == 1 && f[0] == 2 && f[6] == 8);
    CHECK(sscanf("1.0000000596046447753906250001 -1.5", "%f %lf", f, &d) == 2);
    CHECK(f[0] > 1 && d == -1.5);
    CHECK(sscanf("  ", "%i", &a) == -1);
    CHECK(sscanf("12,invalid", "%d,%f", &b, f) == 1 && b == 12);
    CHECK(sscanf("1e+", "%f", f) == 0);

    time_t t = -1;
    tm* utc = gmtime(&t);
    CHECK(utc && utc->tm_wday == 3 && utc->tm_yday == 364);
    CHECK(strftime(buf, 16, "%Y%m%d-%H%M%S", utc) == 15);
    CHECK(!strcmp(buf, "19691231-235959"));
    CHECK(!strftime(buf, 15, "%Y%m%d-%H%M%S", utc));
    t = 951782400;
    utc = gmtime(&t);
    CHECK(utc->tm_year == 100 && utc->tm_mon == 1 && utc->tm_mday == 29);
    t = 4107542400L;
    utc = gmtime(&t);
    CHECK(utc->tm_year == 200 && utc->tm_mon == 2 && utc->tm_mday == 1);
    t = 9223372036854775807L;
    CHECK(!gmtime(&t) && error_code == 84);

    unsigned char ip[16];
    CHECK(inet_pton(2, "192.0.2.1", ip) == 1 && ip[0] == 192 && ip[3] == 1);
    CHECK(!inet_pton(2, "1.2.03.4", ip) && ip[0] == 192);
    CHECK(!inet_pton(2, "1.2.3.256", ip));
    CHECK(inet_pton(28, "::ffff:192.0.2.1", ip) == 1 && ip[10] == 255 && ip[12] == 192);
    CHECK(inet_pton(28, "2001:db8::1", ip) == 1 && ip[0] == 32 && ip[15] == 1);
    CHECK(!inet_pton(28, "2001::db8::1", ip));
    CHECK(inet_pton(0, "invalid", ip) == -1 && error_code == 47);
    return 0;
}
