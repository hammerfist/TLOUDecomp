// Freestanding utility routines. Case folding follows the POSIX C locale.
namespace {
using Size = __SIZE_TYPE__;
using Byte = unsigned char;
using Compare = int (*)(const void*, const void*);

int lower(Byte c) {
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

void exchange(Byte* a, Byte* b, Size width) {
    for (Size i = 0; i < width; ++i) {
        Byte temp = a[i];
        a[i] = b[i];
        b[i] = temp;
    }
}

// Call the comparator only with addresses inside the original array.
void sift(Byte* base, Size root, Size count, Size width, Compare cmp) {
    while (root < count / 2) {
        Size child = 2 * root + 1;
        if (child + 1 < count &&
            cmp(base + child * width, base + (child + 1) * width) < 0)
            ++child;
        if (cmp(base + root * width, base + child * width) >= 0)
            break;
        exchange(base + root * width, base + child * width, width);
        root = child;
    }
}
} // namespace

extern "C" {

void qsort(void* array, Size count, Size width, Compare cmp) {
    Byte* base = static_cast<Byte*>(array);
    for (Size i = count / 2; i > 0; --i)
        sift(base, i - 1, count, width, cmp);
    while (count > 1) {
        --count;
        exchange(base, base + count * width, width);
        sift(base, 0, count, width, cmp);
    }
}

// The target uses signed 64-bit time_t in seconds. Subtract unsigned values
// before conversion to avoid signed overflow and preserve small differences.
double difftime(__INT64_TYPE__ end, __INT64_TYPE__ start) {
    __UINT64_TYPE__ a = end, b = start;
    return end < start ? -static_cast<double>(b - a) : static_cast<double>(a - b);
}

int strncasecmp(const char* a, const char* b, Size count) {
    for (Size i = 0; i < count; ++i) {
        int left = lower(a[i]), right = lower(b[i]);
        if (left != right || !left)
            return left - right;
    }
    return 0;
}

int strcasecmp(const char* a, const char* b) {
    return strncasecmp(a, b, static_cast<Size>(-1));
}

} // extern "C"
