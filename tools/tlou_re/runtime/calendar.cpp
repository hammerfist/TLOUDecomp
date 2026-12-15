// UTC breakdown and the numeric timestamp fields used by the capture tools.
#include <time.h>
extern "C" int* __error();

namespace {
bool leap(long year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

bool append(char*& out, size_t& remaining, char c) {
    if (remaining <= 1) return false;
    *out++ = c;
    --remaining;
    return true;
}

bool decimal(char*& out, size_t& remaining, long n, int width) {
    if (n < 0) {
        if (!append(out, remaining, '-')) return false;
        n = -n;
    }
    char buf[24];
    int i = 0;
    do {
        buf[i++] = char('0' + n % 10);
        n /= 10;
    } while (n || i < width);
    while (i) if (!append(out, remaining, buf[--i])) return false;
    return true;
}
}

extern "C" tm* gmtime(const time_t* seconds) {
    static_assert(sizeof(time_t) == 8, "64-bit time required");
    static tm result;
    long days = *seconds / 86400;
    int clock = int(*seconds % 86400);
    if (clock < 0) {
        clock += 86400;
        --days;
    }
    const int weekday = int(((days % 7) + 11) % 7);

    // Divide into complete Gregorian cycles starting on Jan 1, 2000.
    days -= 10957;
    long year = 2000 + 400 * (days / 146097);
    days %= 146097;
    if (days < 0) {
        days += 146097;
        year -= 400;
    }
    while (days >= 365 + leap(year)) {
        days -= 365 + leap(year);
        ++year;
    }
    if (year - 1900 < -2147483648L || year - 1900 > 2147483647L) {
        *__error() = 84; // EOVERFLOW on the FreeBSD target.
        return nullptr;
    }
    result.tm_year = int(year - 1900);
    result.tm_yday = int(days);
    result.tm_wday = weekday;
    result.tm_isdst = 0;
    result.tm_hour = clock / 3600;
    result.tm_min = (clock / 60) % 60;
    result.tm_sec = clock % 60;
    const int lengths[] = {31, 28 + leap(year), 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int month = 0;
    while (days >= lengths[month]) days -= lengths[month++];
    result.tm_mon = month;
    result.tm_mday = int(days) + 1;
    return &result;
}

extern "C" size_t strftime(char* dst, size_t size, const char* fmt, const tm* value) {
    if (!size) return 0;
    char* out = dst;
    while (*fmt) {
        if (*fmt != '%') {
            if (!append(out, size, *fmt++)) return 0;
            continue;
        }
        ++fmt;
        int width = 2;
        long number;
        switch (*fmt++) {
        case '%':
            if (!append(out, size, '%')) return 0;
            continue;
        case 'Y': number = 1900L + value->tm_year; width = 4; break;
        case 'm': number = 1L + value->tm_mon; break;
        case 'd': number = value->tm_mday; break;
        case 'H': number = value->tm_hour; break;
        case 'M': number = value->tm_min; break;
        case 'S': number = value->tm_sec; break;
        case 'j': number = 1L + value->tm_yday; width = 3; break;
        case 'w': number = value->tm_wday; width = 1; break;
        default: return 0;
        }
        if (!decimal(out, size, number, width)) return 0;
    }
    *out = 0;
    return size_t(out - dst);
}
