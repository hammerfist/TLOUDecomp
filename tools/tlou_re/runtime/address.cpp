// Network-order presentation parser. Stage the entire result before writing
// the destination so malformed addresses leave it untouched.
extern "C" int* __error();

namespace {
using Byte = unsigned char;

bool ipv4(const char* p, Byte* out) {
    for (int i = 0; i < 4; ++i) {
        if (i && *p++ != '.') return false;
        if (*p < '0' || *p > '9') return false;
        if (*p == '0' && p[1] >= '0' && p[1] <= '9') return false;
        unsigned n = 0;
        do {
            n = 10*n + (*p++ - '0');
            if (n > 255) return false;
        } while (*p >= '0' && *p <= '9');
        out[i] = Byte(n);
    }
    return !*p;
}

bool ipv6(const char* p, Byte* out) {
    int pos = 0, gap = -1;
    if (*p == ':') {
        if (p[1] != ':') return false;
        p += 2;
        gap = 0;
    }
    while (*p) {
        if (pos >= 16) return false;
        const char* first = p;
        int n = 0;
        while (*p && *p != ':' && *p != '.') {
            char c = *p++;
            if (p-first > 4) return false;
            n *= 16;
            if (c >= '0' && c <= '9') n += c-'0';
            else if (c >= 'a' && c <= 'f') n += c-'a'+10;
            else if (c >= 'A' && c <= 'F') n += c-'A'+10;
            else return false;
        }
        if (p == first) return false;
        if (*p == '.') {
            if (pos > 12 || !ipv4(first, out+pos)) return false;
            pos += 4;
            break;
        }
        out[pos++] = Byte(n >> 8);
        out[pos++] = Byte(n);
        if (!*p) break;
        ++p;
        if (!*p) return false;
        if (*p == ':') {
            if (gap != -1) return false;
            gap = pos;
            ++p;
        }
    }
    if (gap < 0) return pos == 16;
    if (pos == 16) return false;
    const int padding = 16-pos;
    for (int i = pos-1; i >= gap; --i) out[i+padding] = out[i];
    for (int i = 0; i < padding; ++i) out[gap+i] = 0;
    return true;
}
}

extern "C" int inet_pton(int family, const char* text, void* destination) {
    Byte bytes[16];
    // Both project call sites pass 2. Other values follow FreeBSD numbering.
    if (family == 2) {
        if (!ipv4(text, bytes)) return 0;
    } else if (family == 28) {
        if (!ipv6(text, bytes)) return 0;
    } else {
        *__error() = 47; // EAFNOSUPPORT
        return -1;
    }
    for (int i = 0; i < (family == 2 ? 4 : 16); ++i)
        static_cast<Byte*>(destination)[i] = bytes[i];
    return 1;
}
