// Opt-in Linux x86-64 host services for isolated component experiments.
// SysV LP64 only. These are independent implementations, separate from
// the console runtime. No host libc, target startup or image data needed.
// Requires static ELF TLS and an initialized x86-64 Linux thread pointer.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Compile this provider for Linux x86-64 LP64 only.
#endif

namespace {
__thread int host_error;
}

extern "C" int* __error() {
    return &host_error;
}

using Size = __SIZE_TYPE__;
using Args = __builtin_va_list;

extern "C" int vsnprintf(char*, Size, const char*, Args);

namespace {
char* allocate(Size size) {
    long result;
    register long flags __asm__("r10") = 0x22;  // MAP_PRIVATE | MAP_ANONYMOUS
    register long fd __asm__("r8") = -1;
    register long offset __asm__("r9") = 0;
    __asm__ volatile ("syscall" : "=a"(result)
                      : "a"(9L), "D"(0L), "S"(size), "d"(3L), "r"(flags), "r"(fd), "r"(offset)
                      : "rcx", "r11", "memory", "cc");
    if (result < 0) host_error = -result;
    return result <= 0 ? nullptr : reinterpret_cast<char*>(result);
}

bool release(char* buf, Size size) {
    long result;
    __asm__ volatile ("syscall" : "=a"(result)
                      : "a"(11L), "D"(buf), "S"(size)
                      : "rcx", "r11", "memory", "cc");
    return result == 0;
}

bool write_all(const char* buf, Size size) {
    while (size) {
        long written;
        __asm__ volatile ("syscall" : "=a"(written)
                          : "a"(1L), "D"(1L), "S"(buf), "d"(size)
                          : "rcx", "r11", "memory", "cc");
        if (written == -4) continue;  // EINTR
        if (written <= 0 || Size(written) > size) {
            host_error = written < 0 ? -written : 5;
            return false;
        }
        size -= written;
        buf += written;
    }
    return true;
}
}

extern "C" int puts(const char* text) {
    Size n = 0;
    while (text[n]) ++n;
    return write_all(text, n) && write_all("\n", 1) ? 0 : -1;
}

extern "C" int vprintf(const char* fmt, Args args) {
    char small[2048];
    Args copy;
    __builtin_va_copy(copy, args);
    int n = vsnprintf(small, sizeof(small), fmt, copy);
    __builtin_va_end(copy);
    if (n < 0) return -1;
    if (Size(n) < sizeof(small)) return write_all(small, n) ? n : -1;
    Size size = Size(n) + 1;
    char* buf = allocate(size);
    if (!buf) return -1;
    bool ok = vsnprintf(buf, size, fmt, args) == n && write_all(buf, n);
    return release(buf, size) && ok ? n : -1;
}

// Return a negative Linux error on failure, including interruption.
extern "C" int sceKernelUsleep(unsigned microseconds) {
    struct Duration { long seconds, nanoseconds; };
    const Duration delay = { microseconds / 1000000u, (microseconds % 1000000u) * 1000u };
    long status;
    const long nanosleep = 35;
    __asm__ volatile ("syscall" : "=a"(status)
                      : "a"(nanosleep), "D"(&delay), "S"(0L)
                      : "rcx", "r11", "memory", "cc");
    return static_cast<int>(status);
}

// Host time in UTC seconds. Pass a local timespec so failures cannot
// overwrite the caller's result.
extern "C" long time(long* seconds) {
    struct Stamp { long seconds, nanoseconds; } stamp;
    long result;
    __asm__ volatile ("syscall" : "=a"(result)
                      : "a"(228L), "D"(0L), "S"(&stamp)
                      : "rcx", "r11", "memory", "cc");
    if (result != 0) {
        host_error = -result;
        return -1;
    }
    if (seconds) *seconds = stamp.seconds;
    return stamp.seconds;
}

extern "C" int usleep(unsigned usec) {
    int result = sceKernelUsleep(usec);
    if (!result) return 0;
    host_error = -result;
    return -1;
}

// Independent host allocations for small component probes. One mapping
// per live allocation. Never pass memory from a different heap to free.
namespace {
struct alignas(16) Header { Size length; };
}

extern "C" void* malloc(Size size) {
    if (size > __PTRDIFF_MAX__ - sizeof(Header)) {
        host_error = 12;
        return nullptr;
    }
    Size length = sizeof(Header) + (size ? size : 1);
    char* base = allocate(length);
    if (!base) return nullptr;
    reinterpret_cast<Header*>(base)->length = length;
    return base + sizeof(Header);
}

extern "C" void free(void* ptr) {
    if (!ptr) return;
    char* base = static_cast<char*>(ptr) - sizeof(Header);
    release(base, reinterpret_cast<Header*>(base)->length);
}

// Host-only termination registry. Remove the entry before invoking it so
// a destructor may register new work or finalize another DSO recursively.
namespace {
struct Handler {
    void (*destructor)(void*);
    void (*callback)();
    void* argument;
    void* owner;
    Handler* next;
};

Handler* head;
unsigned char registry_lock;

struct Guard {
    Guard() {
        while (__atomic_test_and_set(&registry_lock, __ATOMIC_ACQUIRE))
            __asm__ volatile ("pause");
    }
    ~Guard() { __atomic_clear(&registry_lock, __ATOMIC_RELEASE); }
};

int add_handler(Handler item) {
    auto entry = static_cast<Handler*>(malloc(sizeof(Handler)));
    if (!entry) return -1;
    Guard lock;
    item.next = head;
    *entry = item;
    head = entry;
    return 0;
}

Handler* take_handler(void* owner) {
    Guard lock;
    Handler** slot = &head;
    while (*slot && owner && (*slot)->owner != owner)
        slot = &(*slot)->next;
    Handler* entry = *slot;
    if (entry) *slot = entry->next;
    return entry;
}
}

extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* owner) {
    return func ? add_handler({func, nullptr, arg, owner, nullptr}) : -1;
}

extern "C" int atexit(void (*func)()) {
    return func ? add_handler({nullptr, func, nullptr, nullptr, nullptr}) : -1;
}

extern "C" void __cxa_finalize(void* owner) {
    while (Handler* entry = take_handler(owner)) {
        Handler item = *entry;
        free(entry);
        if (item.callback) item.callback();
        else item.destructor(item.argument);
    }
}

extern "C" [[noreturn]] void exit(int status) {
    __cxa_finalize(nullptr);
    long result;
    __asm__ volatile ("syscall" : "=a"(result) : "a"(231L), "D"(long(status))
                      : "rcx", "r11", "memory", "cc");
    __builtin_trap();  // exit_group cannot return normally
}
