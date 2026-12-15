// Independent x86-64 math for the audit link. Assumes default FP control
// (nearest-even, extended precision x87, masked exceptions). No errno support.
namespace {
double power(double x, double y) {
    if (y == 0 || x == 1) return 1;
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    const double mag = __builtin_fabs(x);
    const double inf = __builtin_inf();
    if (__builtin_isinf(y)) {
        if (mag == 1) return 1;
        return ((mag > 1) == (y > 0)) ? inf : 0;
    }
    // Binary64 values at and beyond 2^53 are all even integers.
    bool odd = false;
    if (__builtin_signbit(x) && __builtin_fabs(y) < 9007199254740992.0) {
        const long long i = static_cast<long long>(y);
        if (static_cast<double>(i) == y)
            odd = (i & 1) != 0;
        else if (mag != 0 && !__builtin_isinf(mag))
            return __builtin_nan("");
    }
    double result;
    if (mag == 0 || __builtin_isinf(mag)) {
        result = ((mag == 0) == (y < 0)) ? inf : 0;
    } else {
        // Retain the extended-precision product through range reduction.
        // Set t = y log2(|x|), n = round(t), then scale 2^(t-n) by 2^n.
        __asm__("fldl %1\n\tfldl %2\n\tfyl2x\n\t"
                "fld %%st(0)\n\tfrndint\n\tfxch %%st(1)\n\t"
                "fsub %%st(1), %%st(0)\n\tf2xm1\n\tfld1\n\tfaddp\n\t"
                "fscale\n\tfstpl %0\n\tfstp %%st(0)"
                : "=m"(result) : "m"(y), "m"(mag) : "st", "st(1)", "st(2)");
    }
    return odd ? -result : result;
}

double tangent(double r) {
    double t;
    __asm__("fldl %1\n\tfptan\n\tfstp %%st(0)\n\tfstpl %0"
            : "=m"(t) : "m"(r) : "st", "st(1)");
    return t;
}
}

extern "C" {
double pow(double x, double y) { return power(x, y); }
float powf(float x, float y) { return power(x, y); }
float exp2f(float x) { return power(2, x); }
float expf(float x) { return power(2, 1.44269504088896340736 * x); }

float tanf(float x) {
    if (__builtin_isnan(x) || __builtin_isinf(x)) return x - x;
    if (__builtin_fabsf(x) <= .75f) return tangent(x);

    // Payne-Hanek reduction. Multiply the 24-bit significand by
    // floor(2^256 * 2/pi) in little-endian 32-bit limbs.
    static const unsigned inverse[] = {
        0xdebbc561, 0xfe5163ab, 0x3c439041, 0xdb629599,
        0xf534ddc0, 0xfc2757d1, 0x4e441529, 0xa2f9836e
    };
    unsigned bits;
    __builtin_memcpy(&bits, &x, sizeof(bits));
    unsigned sig = (bits & 0x7fffff) | 0x800000;
    int point = 256 + 23 + 127 - ((bits >> 23) & 255);
    unsigned product[9];
    unsigned long long carry = 0;
    for (int i = 0; i < 8; ++i) {
        carry += static_cast<unsigned long long>(inverse[i]) * sig;
        product[i] = static_cast<unsigned>(carry);
        carry >>= 32;
    }
    product[8] = static_cast<unsigned>(carry);

    // Round to the nearest multiple of pi/2 and keep a signed fraction.
    auto bit = [&](int pos) { return (product[pos/32] >> (pos%32)) & 1; };
    const unsigned up = bit(point-1);
    const unsigned odd = bit(point) ^ up;
    double fraction = 0;
    for (int i = point-96; i < point; ++i)
        fraction = (fraction + (static_cast<int>(bit(i)) - static_cast<int>(up))) * .5;
    const double t = tangent(fraction * 1.57079632679489661923);
    const double result = odd ? -1.0 / t : t;
    return __builtin_signbit(x) ? -result : result;
}
}
