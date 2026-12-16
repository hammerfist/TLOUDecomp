#include <string.h>
#include <time.h>
extern "C" int* __error();
extern "C" tm* localtime(const time_t*);
extern "C" int rand();
extern "C" void srand(unsigned);

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

// The test hook toggles between two independent static TLS areas.
static void swap_thread() { __asm__ volatile ("int $0x7f" ::: "memory"); }

extern "C" int probe() {
    *__error() = 13;
    CHECK(!strcmp(strerror(0), "Success"));
    CHECK(!strcmp(strerror(2), "No such file or directory"));
    CHECK(!strcmp(strerror(22), "Invalid argument"));
    CHECK(!strcmp(strerror(75), "Value too large for defined data type"));
    CHECK(!strcmp(strerror(116), "Stale file handle"));
    CHECK(!strcmp(strerror(133), "Memory page has hardware error"));
    CHECK(!strcmp(strerror(41), "Unknown error 41"));
    CHECK(!strcmp(strerror(58), "Unknown error 58"));
    CHECK(!strcmp(strerror(134), "Unknown error 134"));
    char* first = strerror(-2147483647 - 1);
    CHECK(!strcmp(first, "Unknown error -2147483648"));
    CHECK(*__error() == 13);
    swap_thread();
    char* second = strerror(2147483647);
    CHECK(!strcmp(second, "Unknown error 2147483647"));
    CHECK(!strcmp(first, "Unknown error -2147483648"));
    CHECK(*__error() == 0);
    swap_thread();
    CHECK(*__error() == 13);

    time_t stamp = -1;
    tm* t = localtime(&stamp);
    CHECK(t && t->tm_year == 69 && t->tm_mon == 11 && t->tm_mday == 31);
    CHECK(t->tm_hour == 23 && t->tm_min == 59 && t->tm_sec == 59);
    CHECK(t->tm_wday == 3 && t->tm_yday == 364 && !t->tm_isdst);
    stamp = 951782400;
    t = localtime(&stamp);
    CHECK(t && t->tm_year == 100 && t->tm_mon == 1 && t->tm_mday == 29);
    stamp = 2147483648L;
    t = localtime(&stamp);
    CHECK(t && t->tm_year == 138 && t->tm_mon == 0 && t->tm_mday == 19);
    CHECK(*__error() == 13);
    stamp = __LONG_MAX__;
    CHECK(!localtime(&stamp) && *__error() == 75);
    stamp = -__LONG_MAX__ - 1;
    CHECK(!localtime(&stamp) && *__error() == 75);
    CHECK(!localtime(nullptr) && *__error() == 22);

    CHECK(rand() == 1804289383 && rand() == 846930886);
    struct Sequence { unsigned seed; int first, second, thousandth; };
    const Sequence examples[] = {
        {0, 1804289383, 846930886, 1143565421},
        {42, 71876166, 708592740, 896784309},
        {0x80000000u, 1336741213, 1210407648, 193932953},
        {0xffffffffu, 254925627, 1205188300, 1892540048},
    };
    for (const auto& test : examples) {
        srand(test.seed);
        CHECK(rand() == test.first && rand() == test.second);
        for (int i = 3; i < 1000; ++i) CHECK(rand() >= 0);
        CHECK(rand() == test.thousandth);
    }
    CHECK(*__error() == 22);
    return 0;
}
