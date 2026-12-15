// Independent narrow-string support for the freestanding x86-64 link.
// Byte comparisons use unsigned values. No locale or platform error state.
using Size = __SIZE_TYPE__;

static bool delimiter(char value, const char* set) {
    for (; *set; ++set)
        if (*set == value)
            return true;
    return false;
}

extern "C" {

Size strlen(const char* s) {
    Size i = 0;
    while (s[i])
        ++i;
    return i;
}

char* strcpy(char* dst, const char* src) {
    char* out = dst;
    while ((*out++ = *src++) != 0) {}
    return dst;
}

char* strncpy(char* dst, const char* src, Size n) {
    Size i = 0;
    for (; i < n && src[i]; ++i)
        dst[i] = src[i];
    for (; i < n; ++i)
        dst[i] = 0;
    return dst;
}

char* strcat(char* dst, const char* src) {
    strcpy(dst + strlen(dst), src);
    return dst;
}

char* strncat(char* dst, const char* src, Size n) {
    char* out = dst + strlen(dst);
    while (n && *src) {
        *out++ = *src++;
        --n;
    }
    *out = 0;
    return dst;
}

// BSD bounded copies report the full length they tried to produce.
Size strlcpy(char* dst, const char* src, Size capacity) {
    Size i = 0;
    if (capacity) {
        while (i < capacity - 1 && src[i]) {
            dst[i] = src[i];
            ++i;
        }
        dst[i] = 0;
    }
    return i + strlen(src + i);
}

Size strlcat(char* dst, const char* src, Size capacity) {
    Size used = 0;
    while (used < capacity && dst[used])
        ++used;
    if (used == capacity)
        return capacity + strlen(src);
    return used + strlcpy(dst + used, src, capacity - used);
}

int strcmp(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return static_cast<unsigned char>(*a) - static_cast<unsigned char>(*b);
}

int strncmp(const char* a, const char* b, Size n) {
    for (Size i = 0; i < n; ++i) {
        if (a[i] != b[i])
            return static_cast<unsigned char>(a[i]) - static_cast<unsigned char>(b[i]);
        if (!a[i])
            break;
    }
    return 0;
}

char* strchr(const char* s, int c) {
    for (;; ++s) {
        if (*s == static_cast<char>(c))
            return const_cast<char*>(s);
        if (!*s)
            return nullptr;
    }
}

char* strrchr(const char* s, int c) {
    const char* last = nullptr;
    do {
        if (*s == static_cast<char>(c))
            last = s;
    } while (*s++);
    return const_cast<char*>(last);
}

char* strstr(const char* s, const char* needle) {
    if (!*needle)
        return const_cast<char*>(s);
    for (; *s; ++s) {
        Size i = 0;
        while (needle[i] && s[i] == needle[i])
            ++i;
        if (!needle[i])
            return const_cast<char*>(s);
    }
    return nullptr;
}

char* strtok_r(char* s, const char* separators, char** cursor) {
    if (!s)
        s = *cursor;
    if (!s)
        return nullptr;
    while (*s && delimiter(*s, separators))
        ++s;
    char* token = s;
    while (*s && !delimiter(*s, separators))
        ++s;
    if (*s)
        *s++ = 0;
    *cursor = s;
    return *token ? token : nullptr;
}

char* strtok(char* s, const char* separators) {
    static char* cursor;
    return strtok_r(s, separators, &cursor);
}

} // extern "C"

// C-locale short tables. Support both unsigned bytes and sign-extended
// narrow chars, with the negative index -1 reserved for EOF.
namespace {
template<int... N> struct Indices {};
// Expand four entries per level to stay below Clang 3.8's recursion limit.
template<int Count, int... N>
struct Range : Range<Count-4, Count-4, Count-3, Count-2, Count-1, N...> {};
template<int... N> struct Range<0, N...> { using Type = Indices<N...>; };

constexpr int byte_value(int c) {
    return c < -1 ? c + 256 : c;
}

constexpr short convert(int c, bool upper) {
    return upper && c >= 'a' && c <= 'z' ? c - 32 :
           !upper && c >= 'A' && c <= 'Z' ? c + 32 : c;
}

template<bool Upper, int... N> const short* letter_table(Indices<N...>) {
    static const short table[] = {convert(byte_value(N - 128), Upper)...};
    return table + 128;
}

// For the recovered narrow-string callers, use errno-style return values
// and clear the destination on constraint failure when its size is valid.
int bounded(char* dst, Size size, const char* src, bool append) {
    if (!dst || !size || size > __PTRDIFF_MAX__) return 22;
    if (!src) {
        dst[0] = 0;
        return 22;
    }
    Size used = 0;
    if (append) while (used < size && dst[used]) ++used;
    Size len = 0;
    while (len < size-used && src[len]) ++len;
    if (len == size-used) {
        dst[0] = 0;
        return 34;
    }
    auto d = reinterpret_cast<__UINTPTR_TYPE__>(dst);
    auto s = reinterpret_cast<__UINTPTR_TYPE__>(src);
    if (d <= s ? s-d <= used+len : d-s <= len) {
        dst[0] = 0;
        return 22;
    }
    for (Size i = 0; i <= len; ++i) dst[used+i] = src[i];
    return 0;
}
}

extern "C" const short* _Getptoupper() { return letter_table<true>(Range<384>::Type{}); }
extern "C" const short* _Getptolower() { return letter_table<false>(Range<384>::Type{}); }

extern "C" int strcpy_s(char* dst, Size size, const char* src) {
    return bounded(dst, size, src, false);
}

extern "C" int strcat_s(char* dst, Size size, const char* src) {
    return bounded(dst, size, src, true);
}
