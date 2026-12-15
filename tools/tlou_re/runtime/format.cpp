// Buffer formatting uses the freestanding engine. Stream output still
// delegates to the provider of vprintf.
#include <stdio.h>

extern "C" {

int printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vprintf(fmt, args);
    va_end(args);
    return result;
}

int sprintf(char* dst, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsprintf(dst, fmt, args);
    va_end(args);
    return result;
}

int snprintf(char* dst, size_t count, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsnprintf(dst, count, fmt, args);
    va_end(args);
    return result;
}

}
