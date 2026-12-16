// Optional, host-only UTC policy. Ticks are unsigned Unix microseconds.
// The source establishes microsecond differences, not an absolute device epoch.
// Never mix these timestamps with device or network timestamps.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Requires Linux x86-64 LP64
#endif

namespace {
using Tick = __UINT64_TYPE__;
using Seconds = __INT64_TYPE__;
constexpr Tick million = 1000000;
constexpr Tick day_us = million * 86400;
constexpr Tick limit = 253402300800ULL * million; // 10000-01-01, exclusive
constexpr int invalid = -22, range_error = -75;
constexpr char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
constexpr char weekdays[] = "SunMonTueWedThuFriSat";

int year_start(int year) {
    int y = year - 1;
    return y * 365 + y / 4 - y / 100 + y / 400 - 719162;
}

int month_length(int year, int month) {
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return days[month] + (month == 1 && year_start(year + 1) - year_start(year) == 366);
}

void digits(char* out, int value) {
    out[0] = char('0' + value / 10);
    out[1] = char('0' + value % 10);
}

int read_pair(const char* p) {
    if (p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9') return -1;
    return 10 * (p[0] - '0') + (p[1] - '0');
}

int lookup(const char* names, const char* text) {
    for (int i = 0; names[3*i]; ++i) {
        const char* p = names + 3*i;
        if (p[0] == text[0] && p[1] == text[1] && p[2] == text[2]) return i;
    }
    return -1;
}
}

extern "C" int sceRtcGetCurrentTick(Tick* out) {
    if (!out) return invalid;
    struct Stamp { long sec, ns; } stamp;
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc) : "a"(228L), "D"(0L), "S"(&stamp)
                      : "rcx", "r11", "memory", "cc");
    if (rc) return int(rc);
    if (Tick(stamp.sec) >= limit / million || Tick(stamp.ns) >= 1000000000) return range_error;
    *out = Tick(stamp.sec) * million + stamp.ns / 1000;
    return 0;
}

extern "C" int sceRtcTickAddSeconds(Tick* out, const Tick* input, Seconds delta) {
    if (!out || !input) return invalid;
    Tick t = *input;
    if (t >= limit) return range_error;
    if (delta < 0) {
        Tick magnitude = Tick(0) - Tick(delta);
        if (magnitude > t / million) return range_error;
        *out = t - magnitude * million;
    } else {
        if (Tick(delta) > (limit - 1 - t) / million) return range_error;
        *out = t + Tick(delta) * million;
    }
    return 0;
}

// Only the observed zero offset. Caller provides at least 32 bytes.
extern "C" int sceRtcFormatRFC2822(char* out, const Tick* input, int offset) {
    if (!out || !input || offset) return invalid;
    Tick t = *input;
    if (t >= limit) return range_error;
    int days = int(t / day_us);
    int weekday = (days + 4) % 7;
    int clock = int(t % day_us / million);
    int year = 1970, upper = 10000;
    while (upper - year > 1) {
        int mid = (year + upper) / 2;
        if (year_start(mid) <= days) year = mid;
        else upper = mid;
    }
    days -= year_start(year);
    int month = 0;
    while (days >= month_length(year, month)) {
        days -= month_length(year, month);
        ++month;
    }
    char text[] = "Thu, 01 Jan 1970 00:00:00 +0000";
    for (int i = 0; i < 3; ++i) {
        text[i] = weekdays[weekday*3+i];
        text[8+i] = months[month*3+i];
    }
    digits(text+5, days+1);
    digits(text+12, year/100);
    digits(text+14, year%100);
    digits(text+17, clock/3600);
    digits(text+20, clock/60%60);
    digits(text+23, clock%60);
    __builtin_memcpy(out, text, sizeof(text));
    return 0;
}

// Strict IMF-fixdate and our own numeric UTC form. Reject trailing text,
// conflicting weekdays, leap seconds, non-UTC zones and obsolete spellings.
extern "C" int sceRtcParseDateTime(Tick* out, const char* p) {
    if (!out || !p) return invalid;
    unsigned n = 0;
    while (n <= 31 && p[n]) ++n;
    if (n == 29) {
        if (p[26] != 'G' || p[27] != 'M' || p[28] != 'T') return invalid;
    } else if (n == 31) {
        if (p[26] != '+' || read_pair(p+27) || read_pair(p+29)) return invalid;
    } else return invalid;
    if (p[3] != ',' || p[4] != ' ' || p[7] != ' ' || p[11] != ' ' ||
        p[16] != ' ' || p[19] != ':' || p[22] != ':' || p[25] != ' ') return invalid;
    int high = read_pair(p+12), low = read_pair(p+14);
    if (high < 0 || low < 0) return invalid;
    int year = high*100 + low;
    if (year < 1970) return range_error;
    int month = lookup(months, p+8), day = read_pair(p+5);
    if (month < 0 || day < 1 || day > month_length(year, month)) return invalid;
    int days = year_start(year) + day - 1;
    for (int i = 0; i < month; ++i) days += month_length(year, i);
    if ((days + 4) % 7 != lookup(weekdays, p)) return invalid;
    int hour = read_pair(p+17), minute = read_pair(p+20), second = read_pair(p+23);
    if (unsigned(hour) >= 24 || unsigned(minute) >= 60 || unsigned(second) >= 60)
        return invalid;
    *out = days * day_us + (hour * 3600 + minute * 60 + second) * million;
    return 0;
}
