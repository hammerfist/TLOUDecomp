// Freestanding support for libcalls emitted by Clang 3.8 on x86-64.
// Keep these out of the recovered translation units and the marker inventory.
// Scalar operations follow the project's btver2 target. The rounding immediate
// selects down/up with precision exceptions suppressed, independent of MXCSR.
extern "C" {
float _FSin(float, unsigned);
float sinf(float x) { return _FSin(x, 0); }
float cosf(float x) { return _FSin(x, 1); }

float sqrtf(float x) {
    __asm__("vsqrtss %0, %0, %0" : "+x"(x));
    return x;
}

double sqrt(double x) {
    __asm__("vsqrtsd %0, %0, %0" : "+x"(x));
    return x;
}

float floorf(float x) {
    __asm__("vroundss $9, %0, %0, %0" : "+x"(x));
    return x;
}

float ceilf(float x) {
    __asm__("vroundss $10, %0, %0, %0" : "+x"(x));
    return x;
}

// A lone NaN yields the numeric operand. Prefer -0 for min and +0 for max.
float fminf(float x, float y) {
    if (y != y) return x;
    if (x == y) return __builtin_signbit(x) ? x : y;
    return x < y ? x : y;
}

float fmaxf(float x, float y) {
    if (y != y) return x;
    if (x == y) return __builtin_signbit(x) ? y : x;
    return x > y ? x : y;
}
}
