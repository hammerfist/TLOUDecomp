// Independent freestanding C memory primitives for the standalone link.
// Both toolchains compile this file with -ffreestanding. Keep it independent
// of the platform headers and runtime, including compiler-generated libcalls.
using Size = __SIZE_TYPE__;
using Byte = unsigned char;

extern "C" {

void* memset(void* dst, int value, Size count) {
    Byte* out = static_cast<Byte*>(dst);
    for (Size i = 0; i < count; ++i)
        out[i] = static_cast<Byte>(value);
    return dst;
}

void* memcpy(void* dst, const void* src, Size count) {
    Byte* out = static_cast<Byte*>(dst);
    const Byte* in = static_cast<const Byte*>(src);
    for (Size i = 0; i < count; ++i)
        out[i] = in[i];
    return dst;
}

void* memmove(void* dst, const void* src, Size count) {
    if (dst == src || count == 0)
        return dst;
    Byte* out = static_cast<Byte*>(dst);
    const Byte* in = static_cast<const Byte*>(src);
    // Flat x86-64 addresses. Avoid relational comparisons of unrelated pointers.
    if (reinterpret_cast<__UINTPTR_TYPE__>(out) < reinterpret_cast<__UINTPTR_TYPE__>(in)) {
        for (Size i = 0; i < count; ++i)
            out[i] = in[i];
    } else {
        for (Size i = count; i != 0; --i)
            out[i - 1] = in[i - 1];
    }
    return dst;
}

int memcmp(const void* lhs, const void* rhs, Size count) {
    const Byte* left = static_cast<const Byte*>(lhs);
    const Byte* right = static_cast<const Byte*>(rhs);
    for (Size i = 0; i < count; ++i)
        if (left[i] != right[i])
            return left[i] - right[i];
    return 0;
}

void* memchr(const void* src, int value, Size count) {
    const Byte* in = static_cast<const Byte*>(src);
    for (Size i = 0; i < count; ++i)
        if (in[i] == static_cast<Byte>(value))
            return const_cast<Byte*>(in + i);
    return nullptr;
}

}
