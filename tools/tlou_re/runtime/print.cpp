// Narrow, C-locale formatted output for the freestanding x86-64 build.
// Keep all counts independent of the destination size, including a null
// destination with zero capacity. No heap, platform format engine or I/O.
#include <stdio.h>
#include <string.h>

namespace {
using U64 = unsigned long long;
using Count = __SIZE_TYPE__;
constexpr int Max = __INT_MAX__;

struct Sink {
    char* out;
    Count capacity, total;

    Count writable(Count n) const {
        if (total >= capacity) return 0;
        Count free = capacity - total - 1;
        return n < free ? n : free;
    }
    void bytes(const char* p, Count n) {
        Count used = writable(n);
        if (used) memcpy(out + total, p, used);
        total += n;
    }
    void fill(char c, Count n) {
        Count used = writable(n);
        if (used) memset(out + total, c, used);
        total += n;
    }
    int finish(bool ok) {
        if (capacity) out[total < capacity ? total : capacity-1] = 0;
        return ok && total <= Max ? int(total) : -1;
    }
};

struct Field {
    bool left, zero, plus, space, alternate;
    int width, precision;
    char sign(bool negative) const {
        return negative ? '-' : plus ? '+' : space ? ' ' : 0;
    }
    // Padding belongs before the sign, but digit zeroes go after the prefix.
    Count begin(Sink& sink, Count length, const char* prefix, int count,
                bool numeric = false) const {
        length += count;
        Count pad = Count(width) > length ? width-length : 0;
        bool zeros = numeric && zero && !left;
        if (!left && !zeros) sink.fill(' ', pad);
        sink.bytes(prefix, count);
        if (zeros) sink.fill('0', pad);
        return left ? pad : 0;
    }
};

int decimal(const char*& p) {
    int n = 0;
    while (*p >= '0' && *p <= '9') {
        int d = *p++ - '0';
        if (n > (Max-d)/10) return -1;
        n = n*10 + d;
    }
    return n;
}

const char* alphabet(bool upper) {
    return upper ? "0123456789ABCDEF" : "0123456789abcdef";
}

void integer(Sink& out, const Field& f, U64 value, bool neg, char mode) {
    bool pointer = mode == 'p';
    unsigned radix = mode == 'o' ? 8 : mode == 'x' || mode == 'X' || pointer ? 16 : 10;
    char digits[24], prefix[3];
    int n = 0, k = 0;
    if (mode == 'd' || mode == 'i') {
        char sign = f.sign(neg);
        if (sign) prefix[k++] = sign;
    }
    if (pointer || (f.alternate && value && radix == 16)) {
        prefix[k++] = '0';
        prefix[k++] = mode == 'X' ? 'X' : 'x';
    }
    if (value || f.precision != 0 || pointer) {
        do {
            digits[23 - n++] = alphabet(mode == 'X')[value % radix];
            value /= radix;
        } while (value);
    }
    int length = f.precision > n ? f.precision : n;
    if (f.alternate && radix == 8 && length == n && (!n || digits[24-n] != '0')) ++length;
    Count pad = f.begin(out, length, prefix, k, f.precision < 0);
    out.fill('0', length-n);
    out.bytes(digits+24-n, n);
    out.fill(' ', pad);
}

// Convert m * 2^e to decimal exactly. For negative exponents multiply by
// 5^-e and move the decimal point. Even the smallest binary64 subnormal
// needs at most 767 significant decimal digits (86 base-10^9 limbs).
struct Decimal {
    char digits[800];
    int n, exponent;

    Decimal(U64 mantissa, int power) {
        if (!mantissa) {
            digits[0] = '0';
            n = 1;
            exponent = 0;
            return;
        }
        while (power < 0 && !(mantissa & 1)) {
            mantissa >>= 1;
            ++power;
        }
        const unsigned base = 1000000000;
        unsigned limbs[90];
        int used = 0;
        do {
            limbs[used++] = unsigned(mantissa % base);
            mantissa /= base;
        } while (mantissa);
        int steps = power < 0 ? -power : power;
        while (steps) {
            unsigned factor = 1;
            int chunk = power < 0 ? 12 : 29;
            if (steps < chunk) chunk = steps;
            steps -= chunk;
            if (power < 0) while (chunk--) factor *= 5;
            else factor <<= chunk;
            unsigned carry = 0;
            for (int i = 0; i < used; ++i) {
                U64 p = U64(limbs[i])*factor + carry;
                limbs[i] = unsigned(p % base);
                carry = unsigned(p / base);
            }
            if (carry) limbs[used++] = carry;
        }
        n = 0;
        while (used) {
            unsigned v = limbs[--used];
            for (unsigned scale = 100000000; scale; scale /= 10) {
                if (v >= scale || n || scale == 1) digits[n++] = char('0' + v / scale);
                v %= scale;
            }
        }
        exponent = n-1 + (power < 0 ? power : 0);
    }

    void round_to(long long keep) {
        if (keep >= n) return;
        bool up = false;
        if (keep >= 0) {
            up = digits[keep] > '5';
            if (digits[keep] == '5') {
                up = keep && ((digits[keep-1]-'0') & 1);
                for (int i = int(keep)+1; i < n; ++i) up |= digits[i] != '0';
            }
        }
        if (keep <= 0) {
            n = 1;
            digits[0] = up ? '1' : '0';
            exponent = up ? exponent+1 : 0;
            return;
        }
        n = int(keep);
        if (up) {
            int i = n;
            while (i && digits[i-1] == '9') digits[--i] = '0';
            if (i) ++digits[i-1];
            else {
                digits[0] = '1';
                ++exponent;
            }
        }
    }

    // Negative indices are zeroes to the left of the first significant digit.
    void emit(Sink& out, int start, Count length) const {
        if (start < 0) {
            Count zeros = length < Count(-start) ? length : Count(-start);
            out.fill('0', zeros);
            start += int(zeros);
            length -= zeros;
        }
        if (length && start < n) {
            Count available = n-start;
            Count used = available < length ? available : length;
            out.bytes(digits+start, used);
            length -= used;
        }
        out.fill('0', length);
    }
};

int suffix(char* buf, char marker, int value, int minimum) {
    buf[0] = marker;
    buf[1] = value < 0 ? '-' : '+';
    if (value < 0) value = -value;
    int n = 0;
    do {
        buf[2+n++] = char('0' + value % 10);
        value /= 10;
    } while (value || n < minimum);
    for (int i = 0; i < n/2; ++i) {
        char tmp = buf[i+2];
        buf[i+2] = buf[1+n-i];
        buf[1+n-i] = tmp;
    }
    return n+2;
}

void floating(Sink& out, const Field& f, double x, char mode) {
    U64 bits;
    __builtin_memcpy(&bits, &x, sizeof(bits));
    const bool upper = mode >= 'A' && mode <= 'Z';
    if (upper) mode += 'a'-'A';
    char prefix[3], tail[8];
    char sign = f.sign(bits >> 63);
    int k = 0;
    if (sign) prefix[k++] = sign;
    int encoded = (bits >> 52) & 2047;
    U64 mantissa = bits & ((1ULL << 52)-1);
    if (encoded == 2047) {
        const char* text = mantissa ? (upper ? "NAN" : "nan") : (upper ? "INF" : "inf");
        Count pad = f.begin(out, 3, prefix, k);
        out.bytes(text, 3);
        out.fill(' ', pad);
        return;
    }
    int power = encoded ? encoded-1023 : -1022;
    if (encoded) mantissa |= 1ULL << 52;

    if (mode == 'a') {
        prefix[k++] = '0';
        prefix[k++] = upper ? 'X' : 'x';
        int places = f.precision;
        if (places >= 0 && places < 13) {
            int shift = 52-places*4;
            U64 half = 1ULL << (shift-1);
            U64 rem = mantissa & (2*half-1);
            U64 q = mantissa >> shift;
            if (rem > half || (rem == half && (q & 1))) ++q;
            mantissa = q << shift;
        }
        char hex[14];
        for (int i = 0; i < 14; ++i)
            hex[i] = alphabet(upper)[(mantissa >> (52-4*i)) & 15];
        if (places < 0) {
            places = 13;
            while (places && hex[places] == '0') --places;
        }
        int end = suffix(tail, upper ? 'P' : 'p', (bits << 1) ? power : 0, 1);
        bool point = places || f.alternate;
        Count pad = f.begin(out, Count(places)+1+point+end, prefix, k, true);
        out.bytes(hex, 1);
        if (point) out.fill('.', 1);
        out.bytes(hex+1, places < 13 ? places : 13);
        if (places > 13) out.fill('0', places-13);
        out.bytes(tail, end);
        out.fill(' ', pad);
        return;
    }

    Decimal dec(mantissa, power-52);
    int precision = f.precision < 0 ? 6 : f.precision;
    bool scientific = mode == 'e';
    Count places = precision;
    if (mode == 'g') {
        if (!precision) precision = 1;
        dec.round_to(precision);
        scientific = dec.exponent < -4 || dec.exponent >= precision;
        if (!f.alternate) {
            while (dec.n > 1 && dec.digits[dec.n-1] == '0') --dec.n;
            precision = dec.n;
        }
        long long count = static_cast<long long>(precision)-1-(scientific ? 0 : dec.exponent);
        places = count > 0 ? Count(count) : 0;
    } else {
        dec.round_to(1LL + precision + (scientific ? 0 : dec.exponent));
    }
    int end = scientific ? suffix(tail, upper ? 'E' : 'e', dec.exponent, 2) : 0;
    int whole = scientific ? 1 : dec.exponent+1;
    int before = whole < 1 ? 1 : whole;
    bool point = places || f.alternate;
    Count pad = f.begin(out, places+before+point+end, prefix, k, true);
    if (whole < 1) out.fill('0', 1);
    else dec.emit(out, 0, whole);
    if (point) out.fill('.', 1);
    dec.emit(out, whole, places);
    out.bytes(tail, end);
    out.fill(' ', pad);
}

enum Length { Normal, Byte, Short, Long, LongLong, Size, Difference, Maximum };

int format(Sink& sink, const char* fmt, va_list args) {
    while (*fmt && sink.total <= Max) {
        const char* start = fmt;
        while (*fmt && *fmt != '%') ++fmt;
        sink.bytes(start, fmt-start);
        if (!*fmt) break;
        ++fmt;
        Field f = {};
        f.precision = -1;
        for (;; ++fmt) {
            if (*fmt == '-') f.left = true;
            else if (*fmt == '+') f.plus = true;
            else if (*fmt == ' ') f.space = true;
            else if (*fmt == '#') f.alternate = true;
            else if (*fmt == '0') f.zero = true;
            else break;
        }
        if (*fmt == '*') {
            ++fmt;
            f.width = va_arg(args, int);
            if (f.width == -Max-1) return sink.finish(false);
            if (f.width < 0) { f.width = -f.width; f.left = true; }
        } else {
            f.width = decimal(fmt);
            if (f.width < 0) return sink.finish(false);
        }
        if (*fmt == '.') {
            ++fmt;
            if (*fmt == '*') {
                ++fmt;
                int prec = va_arg(args, int);
                f.precision = prec < 0 ? -1 : prec;
            } else {
                f.precision = decimal(fmt);
                if (f.precision < 0) return sink.finish(false);
            }
        }
        Length length = Normal;
        if (*fmt == 'h') {
            length = Short;
            if (*++fmt == 'h') { ++fmt; length = Byte; }
        } else if (*fmt == 'l') {
            length = Long;
            if (*++fmt == 'l') { ++fmt; length = LongLong; }
        } else if (*fmt == 'z') { ++fmt; length = Size; }
        else if (*fmt == 't') { ++fmt; length = Difference; }
        else if (*fmt == 'j') { ++fmt; length = Maximum; }

        const char type = *fmt++;
        switch (type) {
        case 'd': case 'i': {
            long long value;
            switch (length) {
            case Byte: value = static_cast<signed char>(va_arg(args, int)); break;
            case Short: value = static_cast<short>(va_arg(args, int)); break;
            case Long: value = va_arg(args, long); break;
            case LongLong: value = va_arg(args, long long); break;
            case Size: case Difference: value = va_arg(args, __PTRDIFF_TYPE__); break;
            case Maximum: value = va_arg(args, __INTMAX_TYPE__); break;
            default: value = va_arg(args, int);
            }
            integer(sink, f, value < 0 ? 0-U64(value) : U64(value), value < 0, type);
            break;
        }
        case 'u': case 'x': case 'X': case 'o': {
            U64 value;
            switch (length) {
            case Byte: value = static_cast<unsigned char>(va_arg(args, int)); break;
            case Short: value = static_cast<unsigned short>(va_arg(args, int)); break;
            case Long: value = va_arg(args, unsigned long); break;
            case LongLong: value = va_arg(args, U64); break;
            case Size: case Difference: value = va_arg(args, Count); break;
            case Maximum: value = va_arg(args, __UINTMAX_TYPE__); break;
            default: value = va_arg(args, unsigned);
            }
            integer(sink, f, value, false, type);
            break;
        }
        case 'p':
            integer(sink, f, reinterpret_cast<__UINTPTR_TYPE__>(va_arg(args, void*)), false, type);
            break;
        case 'c': case 's': case '%': {
            if (length != Normal) return sink.finish(false);
            char c;
            const char* p;
            Count n;
            if (type == 's') {
                p = va_arg(args, const char*);
                if (!p) p = "(null)";
                n = 0;
                while ((f.precision < 0 || n < Count(f.precision)) && p[n]) ++n;
            } else {
                c = type == '%' ? '%' : char(va_arg(args, int));
                p = &c;
                n = 1;
            }
            Count pad = f.begin(sink, n, nullptr, 0);
            sink.bytes(p, n);
            sink.fill(' ', pad);
            break;
        }
        case 'a': case 'A': case 'e': case 'E': case 'f': case 'F': case 'g': case 'G':
            if (length != Normal && length != Long) return sink.finish(false);
            floating(sink, f, va_arg(args, double), type);
            break;
        default: return sink.finish(false);
        }
    }
    return sink.finish(true);
}
}

extern "C" int vsnprintf(char* dst, size_t count, const char* fmt, va_list args) {
    Sink sink = {dst, count, 0};
    return format(sink, fmt, args);
}

extern "C" int vsprintf(char* dst, const char* fmt, va_list args) {
    return vsnprintf(dst, Count(-1), fmt, args);
}
