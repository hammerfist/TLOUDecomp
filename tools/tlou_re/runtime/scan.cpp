// Freestanding C-locale input for the project's literal scan formats.
// No platform locale tables or floating-point library are required.
#include <stdarg.h>
#include <stdlib.h>

extern "C" int* __error();

namespace {
using U64 = unsigned long long;
bool space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
char lower(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    c = lower(c);
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : 16;
}

bool starts(const char* p, const char* keyword) {
    while (*keyword)
        if (lower(*p++) != *keyword++) return false;
    return true;
}

// The largest denominator here is 10^1124. Intermediate values need
// fewer than 3800 bits including normalization and the rounding bit.
struct Natural {
    unsigned word[128];
    int used;
    explicit Natural(unsigned value) : used(1) { word[0] = value; }

    void scale(unsigned factor, unsigned carry = 0) {
        for (int i = 0; i < used; ++i) {
            U64 product = U64(word[i]) * factor + carry;
            word[i] = unsigned(product);
            carry = unsigned(product >> 32);
        }
        if (carry) word[used++] = carry;
    }

    int bits() const { return used * 32 - __builtin_clz(word[used-1]); }

    void shift(int count) {
        while (count >= 31) {
            scale(1u << 31);
            count -= 31;
        }
        if (count) scale(1u << count);
    }

    int compare(const Natural& other) const {
        if (used != other.used) return used - other.used;
        for (int i = used-1; i >= 0; --i)
            if (word[i] != other.word[i]) return word[i] > other.word[i] ? 1 : -1;
        return 0;
    }

    void subtract(const Natural& other) {
        U64 borrow = 0;
        for (int i = 0; i < used; ++i) {
            U64 diff = U64(word[i]) - borrow - (i < other.used ? other.word[i] : 0);
            word[i] = unsigned(diff);
            borrow = diff >> 63;
        }
        while (used > 1 && !word[used-1]) --used;
    }
};

// Return the magnitude bits, rounding directly to the destination precision.
// A decimal halfway point for binary64 has at most 768 significant digits.
// Past the retained prefix only the distinction between zero and nonzero matters.
template<int Fraction, int Bias>
U64 rounded(Natural& num, bool hex, long long power, int digits, bool sticky) {
    constexpr U64 infinity = U64(2 * Bias + 1) << Fraction;
    if (!digits) return 0;
    long long order = power + (hex ? num.bits()-1 : digits-1);
    if (order > (hex ? 1023 : 308)) return infinity;
    if (order < (hex ? -1075 : -324)) return 0;

    Natural den(1);
    Natural& scaled = power >= 0 ? num : den;
    int count = int(power >= 0 ? power : -power);
    if (hex) scaled.shift(count);
    else {
        while (count >= 9) {
            scaled.scale(1000000000);
            count -= 9;
        }
        while (count--) scaled.scale(10);
    }

    int exponent = num.bits() - den.bits();
    if (exponent >= 0) den.shift(exponent);
    else num.shift(-exponent);
    if (num.compare(den) < 0) {
        num.scale(2);
        --exponent;
    }
    if (exponent > Bias) return infinity;
    if (exponent < -Bias-Fraction) return 0;
    int width = Fraction + 1;
    if (exponent < 1-Bias) width -= 1-Bias-exponent;
    U64 sig = 0;
    for (int i = 0; i < width; ++i) {
        sig <<= 1;
        if (num.compare(den) >= 0) {
            num.subtract(den);
            ++sig;
        }
        num.scale(2);
    }
    int midpoint = num.compare(den);
    if (midpoint > 0 || (midpoint == 0 && (sticky || (sig & 1)))) ++sig;
    // The carry naturally increments the exponent or produces infinity.
    return sig + (exponent >= 1-Bias ? U64(exponent+Bias-1) << Fraction : 0);
}

template<class Float, class UInt, int Fraction, int Bias>
Float number(const char*& input, bool scanning) {
    constexpr UInt infinity = UInt(2*Bias+1) << Fraction;
    const char* p = input;
    while (space(*p)) ++p;
    const bool negative = *p == '-';
    if (negative || *p == '+') ++p;
    UInt bits;
    if (starts(p, "inf")) {
        p += 3;
        if (starts(p, "inity")) p += 5;
        bits = infinity;
    } else if (starts(p, "nan")) {
        p += 3;
        if (*p == '(') {
            const char* q = p+1;
            while (*q == '_' || (lower(*q) >= 'a' && lower(*q) <= 'z') || digit(*q) < 10) ++q;
            if (*q == ')') p = q+1;
        }
        bits = infinity | (UInt(1) << (Fraction-1));
    } else {
        bool hex = p[0] == '0' && lower(p[1]) == 'x' &&
                   (digit(p[2]) < 16 || (p[2] == '.' && digit(p[3]) < 16));
        if (hex) p += 2;
        const int base = hex ? 16 : 10;
        const int limit = hex ? 256 : 800;
        Natural value(0);
        int digits = 0;
        long long power = 0;
        bool point = false, any = false, sticky = false;
        for (;; ++p) {
            if (*p == '.' && !point) {
                point = true;
                continue;
            }
            int d = digit(*p);
            if (d >= base) break;
            any = true;
            if (point) power -= hex ? 4 : 1;
            if (!digits && !d) continue;
            if (digits < limit) {
                value.scale(base, d);
                ++digits;
            } else {
                power += hex ? 4 : 1;
                sticky |= d != 0;
            }
        }
        if (!any) return 0;
        if (lower(*p) == (hex ? 'p' : 'e')) {
            const char* q = p+1;
            bool minus = *q == '-';
            if (minus || *q == '+') ++q;
            if (digit(*q) < 10) {
                long long exponent = 0;
                do {
                    if (exponent < (1LL << 55)) exponent = exponent*10 + digit(*q);
                    ++q;
                } while (digit(*q) < 10);
                power += minus ? -exponent : exponent;
                p = q;
            } else if (scanning) {
                return 0; // Incomplete exponent is a failed scan conversion.
            }
        }
        bits = UInt(rounded<Fraction, Bias>(value, hex, power, digits, sticky));
        if (digits && (bits == infinity || bits == 0)) *__error() = 34;
    }
    input = p;
    if (negative) bits |= UInt(1) << (sizeof(UInt)*8-1);
    Float result;
    __builtin_memcpy(&result, &bits, sizeof(result));
    return result;
}

int scan(const char* p, const char* fmt, va_list args) {
    int count = 0;
    while (*fmt) {
        if (space(*fmt)) {
            ++fmt;
            while (space(*p)) ++p;
            continue;
        }
        if (!*p) return count ? count : -1;
        if (*fmt != '%') {
            if (*fmt++ != *p++) break;
            continue;
        }
        ++fmt;
        if (*fmt == '%') {
            ++fmt;
            if (*p++ != '%') break;
            continue;
        }
        while (space(*p)) ++p;
        if (!*p) return count ? count : -1;
        int length = 0;
        while (*fmt == 'l') { ++length; ++fmt; }
        const char mode = *fmt++;
        if (mode == 's' && !length) {
            char* dst = va_arg(args, char*);
            while (*p && !space(*p)) *dst++ = *p++;
            *dst = 0;
        } else if (mode == 'f' && length <= 1) {
            const char* start = p;
            if (length) {
                double d = number<double, U64, 52, 1023>(p, true);
                if (start == p) break;
                *va_arg(args, double*) = d;
            } else {
                float f = number<float, unsigned, 23, 127>(p, true);
                if (start == p) break;
                *va_arg(args, float*) = f;
            }
        } else if ((mode == 'd' && (length == 0 || length == 2)) ||
                   (!length && (mode == 'x' || mode == 'i'))) {
            char* end;
            long value = strtol(p, &end, mode == 'd' ? 10 : mode == 'x' ? 16 : 0);
            if (end == p) break;
            p = end;
            if (mode == 'x') *va_arg(args, unsigned*) = unsigned(value);
            else if (length == 2) *va_arg(args, long long*) = value;
            else *va_arg(args, int*) = int(value);
        } else {
            // Other directives are outside this source tree's scan contract.
            break;
        }
        ++count;
    }
    return count;
}
}

extern "C" double strtod(const char* text, char** end) {
    double value = number<double, U64, 52, 1023>(text, false);
    if (end) *end = const_cast<char*>(text);
    return value;
}

extern "C" int sscanf(const char* text, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = scan(text, fmt, args);
    va_end(args);
    return result;
}
