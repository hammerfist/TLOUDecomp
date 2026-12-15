// Independent x86-64 implementation for the numeric helper interfaces used
// by compat/math.h, audio pitch/gain calculations and spherical distance.
namespace {
struct Reduced {
    double angle;
    unsigned quadrant;
};

Reduced reduce(double x) {
    if (__builtin_fabs(x) <= .75) return {x, 0};

    // Payne-Hanek reduction for the entire binary64 range. The limbs are
    // floor(2^1280 * 2/pi), least significant first. Reproducible with
    // pi = 16 atan(1/5) - 4 atan(1/239) at 450 decimal digits.
    static const unsigned inverse[] = {
        0x9af4361d, 0xf0cfbc20, 0xfc7b6bab, 0x56033046,
        0x1f8d5d08, 0x6bfb5fb1, 0x8a5292ea, 0x3d0739f7,
        0xebe5f17b, 0x7527bac7, 0x9e5fea2d, 0x4f463f66,
        0x27cb09b7, 0x6d367ecf, 0x5a0a6d1f, 0xef2f118b,
        0xde05980f, 0x1ff897ff, 0xbdf9283b, 0x9c845f8b,
        0x835339f4, 0x3991d639, 0xb45f7e41, 0xe99c7026,
        0x2ebb4484, 0xe88235f5, 0xb129a73e, 0xfe1deb1c,
        0x09d1921c, 0x06492eea, 0x424dd2e0, 0xb7246e3a,
        0xdebbc561, 0xfe5163ab, 0x3c439041, 0xdb629599,
        0xf534ddc0, 0xfc2757d1, 0x4e441529, 0xa2f9836e
    };
    using U64 = unsigned long long;
    U64 bits;
    __builtin_memcpy(&bits, &x, sizeof(bits));
    const U64 sig = (bits & ((1ULL << 52)-1)) | (1ULL << 52);
    int point = 1280 + 52 + 1023 - int((bits >> 52) & 2047);
    unsigned product[42] = {};
    for (int j = 0; j < 2; ++j) {
        unsigned limb = unsigned(sig >> (32*j));
        U64 carry = 0;
        for (int i = 0; i < 40; ++i) {
            carry += U64(inverse[i])*limb + product[i+j];
            product[i+j] = unsigned(carry);
            carry >>= 32;
        }
        product[40+j] = unsigned(carry);
    }
    auto bit = [&](int pos) { return (product[pos/32] >> (pos%32)) & 1; };
    unsigned up = bit(point-1);
    unsigned q = (bit(point) + 2*bit(point+1) + up) & 3;
    double fraction = 0;
    for (int i = point-160; i < point; ++i)
        fraction = (fraction + (int(bit(i)) - int(up))) * .5;
    double angle = fraction * 1.57079632679489661923;
    return bits >> 63 ? Reduced{-angle, (4-q)&3} : Reduced{angle, q};
}

double sine(double x, unsigned phase) {
    if (!__builtin_isfinite(x)) return x-x;
    Reduced r = reduce(x);
    unsigned q = r.quadrant + phase;
    double y;
    if (q & 1)
        __asm__("fldl %1\n\tfcos\n\tfstpl %0" : "=m"(y) : "m"(r.angle) : "st");
    else
        __asm__("fldl %1\n\tfsin\n\tfstpl %0" : "=m"(y) : "m"(r.angle) : "st");
    return (q & 2) ? -y : y;
}
}

extern "C" float _FSin(float x, unsigned phase) {
    return sine(x, phase);
}

// The project's double-precision callers pass zero for the third argument.
extern "C" double _Sin(double x, unsigned phase, int) {
    return sine(x, phase);
}

extern "C" float _FLog(float x, int base) {
    // Negative selects octaves, positive selects decades, zero is natural log.
    double scale = base < 0 ? 1.0 : base ? 0.30102999566398119521 : 0.69314718055994530942;
    float result;
    __asm__("fldl %1\n\tflds %2\n\tfyl2x\n\tfstps %0"
            : "=m"(result) : "m"(scale), "m"(x) : "st", "st(1)");
    return result;
}
