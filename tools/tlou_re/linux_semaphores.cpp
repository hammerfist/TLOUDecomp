// Optional Linux x86-64 counting semaphores for isolated host components.
// Handles belong to this process and are opaque integer tokens, never dereferenced.
// No console scheduler emulation. See the provisional sce-kernel-pilot.h ABI.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Requires Linux x86-64 LP64
#endif

struct Unk_SceKernelSemaOpaque;
using Handle = Unk_SceKernelSemaOpaque*;

namespace {
constexpr int invalid = int(0x80020016u), busy = int(0x80020010u);
constexpr int timeout = int(0x8002003cu), exhausted = int(0x8002000cu);
constexpr unsigned slots = 256;
struct Semaphore {
    unsigned long generation;
    unsigned waiters;
    int count, maximum;  // zero maximum marks a free slot
};
Semaphore pool[slots];
unsigned char held;
void lock() {
    while (__atomic_test_and_set(&held, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
}
void unlock() { __atomic_clear(&held, __ATOMIC_RELEASE); }
struct Guard {
    Guard() { lock(); }
    ~Guard() { unlock(); }
};

Semaphore* lookup(Handle handle) {
    auto token = reinterpret_cast<unsigned long>(handle);
    Semaphore& s = pool[token % slots];
    return s.maximum && s.generation == token / slots ? &s : nullptr;
}

struct Stamp { long sec, ns; };

bool now(Stamp& value) {
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc)
                      : "a"(228L), "D"(1L), "S"(&value)
                      : "rcx", "r11", "memory", "cc");
    return rc == 0;
}

// FUTEX_WAIT_BITSET_PRIVATE uses an absolute monotonic deadline. Waiting
// on the actual count closes the gap between unlocking and entering Linux.
long futex(int* word, int op, int value, const Stamp* until) {
    register const Stamp* deadline __asm__("r10") = until;
    register long unused __asm__("r8") = 0;
    register long mask __asm__("r9") = 0xffffffffL;
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc)
                      : "a"(202L), "D"(word), "S"(long(op)), "d"(long(value)),
                        "r"(deadline), "r"(unused), "r"(mask)
                      : "rcx", "r11", "memory", "cc");
    return rc;
}
}

extern "C" int sceKernelCreateSema(Handle* dest, const char*, unsigned attr,
                                    int initial, int maximum, const void* options) {
    if (!dest || attr != 1 || options || initial < 0 || !maximum || initial > maximum)
        return invalid;
    Guard guard;
    for (unsigned i = 0; i < slots; ++i) {
        Semaphore& s = pool[i];
        if (s.maximum || s.generation == ~0UL / slots) continue;
        ++s.generation;
        s.count = initial;
        s.maximum = maximum;
        *dest = reinterpret_cast<Handle>(s.generation * slots + i);
        return 0;
    }
    return exhausted;
}

extern "C" int sceKernelDeleteSema(Handle handle) {
    Guard guard;
    auto s = lookup(handle);
    if (!s) return invalid;
    if (s->waiters) return busy;
    s->maximum = 0;
    return 0;
}

extern "C" int sceKernelSignalSema(Handle handle, int count) {
    Guard guard;
    auto s = lookup(handle);
    if (!s || count < 1 || count > s->maximum - s->count) return invalid;
    s->count += count;
    // Requests can have different sizes. Let every waiter recheck its predicate.
    if (s->waiters && futex(&s->count, 129, __INT_MAX__, nullptr) < 0) {
        s->count -= count;
        return invalid;
    }
    return 0;
}

extern "C" int sceKernelPollSema(Handle handle, int need) {
    Guard guard;
    auto s = lookup(handle);
    if (!s || need < 1 || need > s->maximum) return invalid;
    if (s->count < need) return busy;
    s->count -= need;
    return 0;
}

extern "C" int sceKernelWaitSema(Handle handle, int need, unsigned* usec) {
    Guard guard;
    auto s = lookup(handle);
    if (!s || need < 1 || need > s->maximum) return invalid;
    if (s->count >= need) {
        s->count -= need;
        return 0;
    }
    Stamp end;
    if (usec) {
        if (!*usec) return timeout;
        if (!now(end)) return invalid;
        end.ns += long(*usec % 1000000) * 1000;
        end.sec += *usec / 1000000 + end.ns / 1000000000;
        end.ns %= 1000000000;
    }
    for (;;) {
        int expected = s->count;
        ++s->waiters;
        unlock();
        long rc = futex(&s->count, 137, expected, usec ? &end : nullptr);
        lock();
        --s->waiters;
        if (rc == -110 && usec) {
            *usec = 0;
            return timeout;
        }
        if (rc < 0 && rc != -4 && rc != -11) return invalid;
        if (usec) {
            Stamp current;
            if (!now(current)) return invalid;
            if (current.sec > end.sec ||
                (current.sec == end.sec && current.ns >= end.ns)) {
                *usec = 0;
                return timeout;
            }
            long ns = (end.sec - current.sec) * 1000000000 + end.ns - current.ns;
            *usec = unsigned((ns + 999) / 1000);
        }
        if (s->count >= need) {
            s->count -= need;
            return 0;
        }
    }
}
