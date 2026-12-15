// Independent x86-64 freestanding math for the audit link.
// Requires masked FP exceptions and the default rounding environment.
// No libc errno handling. These functions never alter the control words.
namespace {
double angle(double y, double x) {
    // FPATAN handles quadrant selection, infinities and signed zero.
    double result;
    __asm__("fldl %1\n\tfldl %2\n\tfpatan\n\tfstpl %0"
            : "=m"(result) : "m"(y), "m"(x) : "st", "st(1)");
    return result;
}

double other_leg(float x) {
    // A binary32 product fits in binary64, even at the ends of [-1,1].
    double leg = 1.0 - static_cast<double>(x)*x;
    __asm__("vsqrtsd %0, %0, %0" : "+x"(leg));
    return leg;
}

double modulus(double x, double y) {
    // Handle invalid operands before the partial-reduction loop, where
    // x87 C2 would be undefined on an invalid operation.
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    if (__builtin_isinf(x) || y == 0) return __builtin_nan("");
    if (__builtin_isinf(y)) return x;
    double result;
    __asm__("fldl %2\n\tfldl %1\n\t"
            "1: fprem\n\tfnstsw %%ax\n\ttestw $0x400, %%ax\n\tjnz 1b\n\t"
            "fstpl %0\n\tfstp %%st(0)"
            : "=m"(result) : "m"(x), "m"(y) : "ax", "cc", "st", "st(1)");
    return result;
}
}

extern "C" {
double atan2(double y, double x) { return angle(y, x); }
float atan2f(float y, float x) { return angle(y, x); }
float atanf(float x) { return angle(x, 1); }
float asinf(float x) { return angle(x, other_leg(x)); }
float acosf(float x) { return angle(other_leg(x), x); }
double fmod(double x, double y) { return modulus(x, y); }
float fmodf(float x, float y) { return modulus(x, y); }
int __isinff(float x) { return __builtin_isinf(x) ? 1 : 0; }

long lroundf(float x) {
    // All floats outside this interval are integral. The hardware conversion
    // yields the integer indefinite value for out-of-range operands and NaNs.
    double d = x;
    if (d > -8388608.0 && d < 8388608.0) d += d < 0 ? -0.5 : 0.5;
    long long value;
    __asm__("vcvttsd2si %1, %0" : "=r"(value) : "x"(d));
    return static_cast<long>(value);
}
}
