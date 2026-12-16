#include "unk/net-tu1036.h"
#include <string.h>

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
extern "C" int probe() {
    constexpr uint64_t limit = 253402300800000000ULL;
    uint64_t t = 42;
    CHECK(sceRtcGetCurrentTick(nullptr) == -22);
    CHECK(sceRtcGetCurrentTick(&t) == -5 && t == 42);
    CHECK(sceRtcGetCurrentTick(&t) == -75 && t == 42);
    CHECK(sceRtcGetCurrentTick(&t) == -75 && t == 42);
    CHECK(sceRtcGetCurrentTick(&t) == -75 && t == 42);
    CHECK(!sceRtcGetCurrentTick(&t) && t == 4294967296123456ULL);
    CHECK(!sceRtcTickAddSeconds(&t, &t, -4294967296LL) && t == 123456);
    CHECK(sceRtcTickAddSeconds(&t, &t, -1) == -75 && t == 123456);
    CHECK(sceRtcTickAddSeconds(&t, &t, -__LONG_MAX__-1) == -75 && t == 123456);
    CHECK(sceRtcTickAddSeconds(&t, &t, __LONG_MAX__) == -75 && t == 123456);
    CHECK(sceRtcTickAddSeconds(&t, nullptr, 0) == -22 && t == 123456);
    t = limit - 1;
    CHECK(sceRtcTickAddSeconds(&t, &t, 1) == -75 && t == limit-1);
    CHECK(!sceRtcTickAddSeconds(&t, &t, -1) && t == limit-1000001);
    CHECK(!sceRtcTickAddSeconds(&t, &t, 1) && t == limit-1);

    char buf[33] = "unmodified";
    CHECK(sceRtcFormatRFC2822(buf, &t, 1) == -22 && !strcmp(buf,"unmodified"));
    CHECK(sceRtcFormatRFC2822(buf, nullptr, 0) == -22 && !strcmp(buf,"unmodified"));
    t = limit;
    CHECK(sceRtcFormatRFC2822(buf, &t, 0) == -75 && !strcmp(buf,"unmodified"));
    CHECK(sceRtcTickAddSeconds(&t, &t, -1) == -75 && t == limit);
    const char* invalid[] = {
        "", nullptr, "Thu, 01 Jan 1970", "Fri, 01 Jan 1970 00:00:00 GMT",
        "Wed, 31 Dec 1969 23:59:59 GMT", "Mon, 29 Feb 2100 00:00:00 GMT",
        "Thu, 01 Jan 1970 00:00:00 -0000", "Thu, 01 Jan 1970 00:00:00 +0100",
        "Thu, 01 Jan 1970 00:00:00 GMT ", "Thu, 01 Jan 1970 00:00:00 +00000",
        "Thu, 01 Jan 1970 00:00:60 GMT", "Thu, 01 Jan 1970 24:00:00 GMT",
        "Thu, 01 Jan 1970 00:60:00 GMT", "Thu, 01 Jan 1970 00:x0:00 GMT",
        "Thu, 01 Jax 1970 00:00:00 GMT", "Thu, 01 Jan 1970 00:00:00 +0x00"
    };
    for (auto s : invalid) CHECK(sceRtcParseDateTime(&t, s) != 0 && t == limit);

    struct Vector { uint64_t tick; char numeric[32], gmt[30]; } v;
    for (;;) {
        __asm__ volatile ("int $0x7f" :: "D"(&v) : "memory");
        if (!v.numeric[0]) break;
        buf[32] = '!';
        CHECK(!sceRtcFormatRFC2822(buf, &v.tick, 0));
        CHECK(buf[32]=='!' && !memcmp(buf, v.numeric, 32));
        uint64_t whole = v.tick - v.tick % 1000000;
        CHECK(!sceRtcParseDateTime(&t, buf) && t == whole);
        CHECK(!sceRtcParseDateTime(&t, v.gmt) && t == whole);
    }
    return 0;
}
