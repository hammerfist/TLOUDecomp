// Optional unbuffered streams for isolated, in-process component tests.
// Names are opaque byte strings. No host files, directories or console FILEs.
#include <stddef.h>
#include <stdarg.h>
#include <time.h>
#include "unk/sce-kernel-io.h"

extern "C" {
void* malloc(size_t);
void free(void*);
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);
int strcmp(const char*, const char*);
size_t strlen(const char*);
int* __error();
int vsnprintf(char*, size_t, const char*, va_list);
}

namespace {
struct File {
    File* next;
    char* name;
    unsigned char* data;
    size_t length, capacity, refs;
    Unk_KernelTimespec mtime;
};
File* head;
unsigned char busy;
struct Guard {
    Guard() {
        while (__atomic_test_and_set(&busy, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
    }
    ~Guard() { __atomic_clear(&busy, __ATOMIC_RELEASE); }
};
int error(int n) { *__error() = n; return -1; }
File** locate(const char* name) {
    File** at = &head;
    while (*at && strcmp((*at)->name, name)) at = &(*at)->next;
    return at;
}
void dispose(File* f) {
    if (f->refs || f->name) return;
    free(f->data);
    free(f);
}
constexpr size_t limit = __PTRDIFF_MAX__;
}

struct __sFILE {
    File* file;
    size_t pos;
    bool readable, writable, append, failed, eof;
};
using Stream = __sFILE;

extern "C" Stream* fopen(const char* path, const char* mode) {
    if (!path || !mode || (*mode != 'r' && *mode != 'w' && *mode != 'a')) {
        error(22);
        return nullptr;
    }
    if (!*path) { error(2); return nullptr; }
    bool update = false, binary = false, exclusive = false;
    for (const char* p = mode + 1; *p; ++p) {
        if (*p == '+' && !update) update = true;
        else if (*p == 'b' && !binary) binary = true;
        else if (*p == 'x' && !exclusive && *mode == 'w') exclusive = true;
        else { error(22); return nullptr; }
    }
    Guard lock;
    File* f = *locate(path);
    if (!f && *mode == 'r') { error(2); return nullptr; }
    if (f && exclusive) { error(17); return nullptr; }
    auto s = static_cast<Stream*>(malloc(sizeof(Stream)));
    if (!s) { error(12); return nullptr; }
    bool created = !f;
    if (!f) {
        f = static_cast<File*>(malloc(sizeof(File)));
        size_t n = strlen(path) + 1;
        char* key = static_cast<char*>(malloc(n));
        if (!f || !key) {
            free(key); free(f); free(s); error(12);
            return nullptr;
        }
        memcpy(key, path, n);
        *f = {head, key, nullptr, 0, 0, 0, {0, 0}};
        head = f;
    }
    if (*mode == 'w') {
        free(f->data);
        f->data = nullptr;
        f->length = f->capacity = 0;
    }
    if (created || *mode == 'w') f->mtime = {time(nullptr), 0};
    ++f->refs;
    *s = {f, (*mode == 'a' && !update) ? f->length : 0, update || *mode == 'r',
          update || *mode != 'r', *mode == 'a', false, false};
    return s;
}

extern "C" int remove(const char* path) {
    if (!path) return error(22);
    Guard lock;
    File** at = locate(path);
    if (!*at) return error(2);
    File* f = *at;
    *at = f->next;
    free(f->name);
    f->name = nullptr;
    dispose(f);  // existing descriptors retain their original file
    return 0;
}

extern "C" int fclose(Stream* s) {
    if (!s) return error(9);
    Guard lock;
    --s->file->refs;
    dispose(s->file);
    free(s);
    return 0;
}

extern "C" int fflush(Stream*) {
    // All writes commit directly to shared memory before unlocking.
    Guard lock;
    return 0;
}

extern "C" int fseek(Stream* s, long offset, int origin) {
    if (!s) return error(9);
    Guard lock;
    if (origin < 0 || origin > 2) return error(22);
    size_t base = origin == 0 ? 0 : origin == 1 ? s->pos : s->file->length;
    if (offset < 0 && (size_t(0) - size_t(offset)) > base) return error(22);
    if (offset >= 0 && size_t(offset) > limit - base) return error(75);
    s->pos = base + size_t(offset);
    s->eof = false;
    return 0;
}

extern "C" long ftell(Stream* s) {
    if (!s) return error(9);
    Guard lock;
    return long(s->pos);
}
extern "C" int feof(Stream* s) { Guard lock; return s->eof; }
extern "C" int ferror(Stream* s) { Guard lock; return s->failed; }
extern "C" void clearerr(Stream* s) { Guard lock; s->failed = s->eof = false; }

namespace {
size_t failure(Stream* s, int e) {
    s->failed = true;
    error(e);
    return 0;
}
}

extern "C" size_t fread(void* dst, size_t size, size_t count, Stream* s) {
    if (!size || !count) return 0;
    if (!s) { error(9); return 0; }
    Guard lock;
    if (!s->readable) return failure(s, 9);
    if (s->eof) return 0;
    if (count > limit / size) return failure(s, 75);
    File* f = s->file;
    size_t left = s->pos < f->length ? f->length - s->pos : 0;
    size_t bytes = size * count;
    if (left < bytes) { bytes = left; s->eof = true; }
    if (bytes) memcpy(dst, f->data + s->pos, bytes);
    s->pos += bytes;
    return bytes / size;
}

extern "C" size_t fwrite(const void* data, size_t size, size_t count, Stream* s) {
    if (!size || !count) return 0;
    if (!s) { error(9); return 0; }
    Guard lock;
    if (!s->writable) return failure(s, 9);
    File* f = s->file;
    size_t at = s->append ? f->length : s->pos;
    if (count > (limit - at) / size) return failure(s, 75);
    size_t end = at + size * count;
    if (end > f->capacity) {
        size_t capacity = f->capacity && f->capacity <= limit / 2 ? f->capacity * 2 : 256;
        if (capacity < end) capacity = end;
        auto grown = static_cast<unsigned char*>(malloc(capacity));
        if (!grown) return failure(s, 12);
        if (f->length) memcpy(grown, f->data, f->length);
        free(f->data);
        f->data = grown;
        f->capacity = capacity;
    }
    if (at > f->length) memset(f->data + f->length, 0, at - f->length);
    memcpy(f->data + at, data, size * count);
    f->mtime = {time(nullptr), 0};
    s->pos = end;
    if (end > f->length) f->length = end;
    return count;
}

extern "C" int vfprintf(Stream* s, const char* fmt, va_list args) {
    if (!s) return error(9);
    char small[512];
    va_list copy;
    va_copy(copy, args);
    int n = vsnprintf(small, sizeof(small), fmt, copy);
    va_end(copy);
    if (n < 0) { Guard lock; s->failed = true; return -1; }
    char* buffer = small;
    if (size_t(n) >= sizeof(small)) {
        buffer = static_cast<char*>(malloc(size_t(n) + 1));
        if (!buffer) { Guard lock; failure(s, 12); return -1; }
        if (vsnprintf(buffer, size_t(n) + 1, fmt, args) != n) {
            free(buffer);
            Guard lock;
            s->failed = true;
            return -1;
        }
    }
    size_t written = fwrite(buffer, 1, size_t(n), s);
    if (buffer != small) free(buffer);
    return written == size_t(n) ? n : -1;
}

extern "C" int fprintf(Stream* s, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vfprintf(s, fmt, args);
    va_end(args);
    return result;
}

// Private descriptor table. Lock order is descriptor table before stream
// store. Host file descriptors (including stdin/out/err) are never accessed.
namespace {
unsigned char descriptor_gate;
Stream* descriptors[256];
struct TableGuard {
    TableGuard() {
        while (__atomic_test_and_set(&descriptor_gate, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
    }
    ~TableGuard() { __atomic_clear(&descriptor_gate, __ATOMIC_RELEASE); }
};
Stream* lookup(int fd) {
    return fd >= 3 && fd < 259 ? descriptors[fd - 3] : nullptr;
}
int status(int e) {
    *__error() = e;
    return int(0x80020000u | unsigned(e));
}
}

extern "C" {
int sceKernelOpen(const char* path, int flags, int) {
    if (flags != 0 && flags != 0x601) return status(22);
    TableGuard guard;
    for (int i = 0; i < 256; ++i) {
        if (descriptors[i]) continue;
        Stream* stream = fopen(path, flags ? "wb" : "rb");
        if (!stream) return status(*__error());
        descriptors[i] = stream;
        return i + 3;
    }
    return status(24);
}
int sceKernelClose(int fd) {
    TableGuard guard;
    Stream* s = lookup(fd);
    if (!s) return status(9);
    descriptors[fd - 3] = nullptr;
    return fclose(s) ? status(*__error()) : 0;
}
int64_t sceKernelRead(int fd, void* dst, size_t count) {
    TableGuard guard;
    Stream* s = lookup(fd);
    if (!s || !s->readable) return status(9);
    if (count && !dst) return status(14);
    clearerr(s); // Descriptor EOF does not persist across reads.
    size_t n = fread(dst, 1, count, s);
    return ferror(s) ? int64_t(status(*__error())) : int64_t(n);
}
int64_t sceKernelWrite(int fd, const void* src, size_t count) {
    TableGuard guard;
    Stream* s = lookup(fd);
    if (!s || !s->writable) return status(9);
    if (count && !src) return status(14);
    clearerr(s);
    size_t n = fwrite(src, 1, count, s);
    return ferror(s) ? int64_t(status(*__error())) : int64_t(n);
}
int64_t sceKernelLseek(int fd, int64_t offset, int origin) {
    TableGuard guard;
    Stream* s = lookup(fd);
    if (!s) return status(9);
    if (origin != 0) return status(22);
    return fseek(s, offset, origin) ? status(*__error()) : ftell(s);
}
int sceKernelUnlink(const char* path) {
    return remove(path) ? status(*__error()) : 0;
}
int sceKernelRename(const char* src, const char* dst) {
    if (!src || !dst || !*dst) return status(22);
    Guard guard;
    File* file = *locate(src);
    if (!file) return status(2);
    if (!strcmp(src, dst)) return 0;
    size_t n = strlen(dst) + 1;
    auto key = static_cast<char*>(malloc(n));
    if (!key) return status(12);
    memcpy(key, dst, n);
    File** at = locate(dst);
    if (*at) {
        File* previous = *at;
        *at = previous->next;
        free(previous->name);
        previous->name = nullptr;
        dispose(previous);
    }
    free(file->name);
    file->name = key;
    return 0;
}
int sceKernelStat(const char* path, Unk_KernelStat* out) {
    static_assert(sizeof(*out) == 0x78 && offsetof(Unk_KernelStat, size) == 0x48 &&
                  offsetof(Unk_KernelStat, mtime) == 0x28, "project stat layout");
    if (!path || !out) return status(22);
    Guard guard;
    File* f = *locate(path);
    if (!f) return status(2);
    *out = {};
    out->mtime = f->mtime;
    out->size = f->length;
    return 0;
}
int sceKernelUtimes(const char* path, const Unk_KernelTimeval* times) {
    if (!path || !times || times[1].tv_usec < 0 || times[1].tv_usec >= 1000000)
        return status(22);
    Guard guard;
    File* f = *locate(path);
    if (!f) return status(2);
    f->mtime = {times[1].tv_sec, times[1].tv_usec * 1000};
    return 0;
}
}
