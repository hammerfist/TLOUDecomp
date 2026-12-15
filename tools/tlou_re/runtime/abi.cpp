// Freestanding Itanium C++ ABI support for x86-64.
// The compiler reads byte zero directly. Byte one is a per-object spinlock
// held through construction. Recursive initialization is undefined in C++.
extern "C" int __cxa_guard_acquire(unsigned long long* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);
    if (__atomic_load_n(bytes, __ATOMIC_ACQUIRE)) return 0;
    while (__atomic_test_and_set(bytes + 1, __ATOMIC_ACQUIRE)) {
        while (__atomic_load_n(bytes + 1, __ATOMIC_RELAXED))
            __asm__ volatile("pause");
    }
    if (!__atomic_load_n(bytes, __ATOMIC_RELAXED)) return 1;
    __atomic_clear(bytes + 1, __ATOMIC_RELEASE);
    return 0;
}

extern "C" void __cxa_guard_release(unsigned long long* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);
    __atomic_store_n(bytes, 1, __ATOMIC_RELEASE);
    __atomic_clear(bytes + 1, __ATOMIC_RELEASE);
}

extern "C" void __cxa_guard_abort(unsigned long long* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);
    __atomic_clear(bytes + 1, __ATOMIC_RELEASE);
}

extern "C" [[noreturn]] void __cxa_pure_virtual() {
    __builtin_trap();
}

namespace std {
using new_handler = void (*)();
static new_handler current_handler = nullptr;

new_handler set_new_handler(new_handler next) noexcept {
    return __atomic_exchange_n(&current_handler, next, __ATOMIC_SEQ_CST);
}

new_handler get_new_handler() noexcept {
    return __atomic_load_n(&current_handler, __ATOMIC_SEQ_CST);
}
}
