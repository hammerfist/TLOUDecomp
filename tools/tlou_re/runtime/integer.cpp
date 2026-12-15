// C locale, target LP64. Use the existing per-thread errno import.
extern "C" int* __error();

namespace {
int digit(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    return 36;
}
}

static unsigned long parse(const char* text, char** end, int base, bool as_unsigned) {
    static_assert(sizeof(long) == 8, "LP64 required");
    if (end) *end = const_cast<char*>(text);
    if (base != 0 && (base < 2 || base > 36)) {
        *__error() = 22; // EINVAL
        return 0;
    }
    const char* p = text;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) ++p;
    const bool negative = *p == '-';
    if (negative || *p == '+') ++p;
    if ((base == 0 || base == 16) && *p == '0' &&
        (p[1] == 'x' || p[1] == 'X') && digit(p[2]) < 16) {
        p += 2;
        base = 16;
    }
    if (!base) base = *p == '0' ? 8 : 10;

    const unsigned long limit = as_unsigned ? ~0UL : 0x7fffffffffffffffUL + negative;
    const unsigned long cutoff = limit / base;
    const unsigned long last = limit % base;
    const char* first = p;
    unsigned long value = 0;
    bool overflow = false;
    for (; ; ++p) {
        int d = digit(*p);
        if (d >= base) break;
        // Continue scanning all valid digits on overflow for the end pointer.
        if (value > cutoff || (value == cutoff && static_cast<unsigned long>(d) > last))
            overflow = true;
        else
            value = value * base + d;
    }
    if (end && p != first) *end = const_cast<char*>(p);
    if (overflow) {
        *__error() = 34; // ERANGE, FreeBSD target convention
        return negative && !as_unsigned ? 1UL << 63 : limit;
    }
    return negative ? 0UL - value : value;
}

extern "C" long strtol(const char* text, char** end, int base) {
    unsigned long bits = parse(text, end, base, false);
    return bits >> 63 ? -static_cast<long>(~bits) - 1 : static_cast<long>(bits);
}

extern "C" unsigned long _Stoul(const char* text, char** end, int base) {
    return parse(text, end, base, true);
}

extern "C" unsigned long long _Stoull(const char* text, char** end, int base) {
    return parse(text, end, base, true);
}
