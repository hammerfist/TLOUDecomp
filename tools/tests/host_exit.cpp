using Size = __SIZE_TYPE__;
extern "C" int __cxa_atexit(void (*)(void*), void*, void*);
extern "C" void __cxa_finalize(void*);
extern "C" int atexit(void (*)());
extern "C" [[noreturn]] void exit(int);
extern "C" int* __error();
extern "C" int usleep(unsigned);

namespace {
int owner_a, owner_b;
int events;
void last() { events = events*10+4; }
void simple() { events = events*10+2; }
void finish(void* arg) {
    events = events*10+int(reinterpret_cast<Size>(arg));
    if (events == 3 && atexit(last)) events = -1;
}
void check() {
    // The test observes the final callback via the syscall hook.
    if (events == 3142) usleep(300);
}
}

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)
extern "C" int probe() {
    *__error() = 25;
    CHECK(usleep(100) == 0 && *__error() == 0);
    *__error() = 77;
    CHECK(usleep(200) == 0 && *__error() == 25);
    CHECK(atexit(simple) != 0);  // synthetic first allocation failure
    CHECK(atexit(check) == 0);
    CHECK(__cxa_atexit(finish, reinterpret_cast<void*>(1), &owner_a) == 0);
    CHECK(atexit(simple) == 0);
    CHECK(__cxa_atexit(finish, reinterpret_cast<void*>(3), &owner_a) == 0);
    __cxa_finalize(&owner_b);
    CHECK(events == 0);
    __cxa_finalize(&owner_a);
    CHECK(events == 31);
    __cxa_finalize(&owner_a);
    CHECK(events == 31);
    exit(37);
}
