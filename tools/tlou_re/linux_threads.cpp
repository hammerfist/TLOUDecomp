// Optional Linux x86-64 component adapter. The caller owns thread creation,
// lifetime and static TLS setup. Only handles from this module are valid.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Requires Linux x86-64 LP64
#endif

using Size = __SIZE_TYPE__;
extern "C" void* malloc(Size);
extern "C" void free(void*);

namespace {
constexpr int invalid = int(0x80020016u), nomem = int(0x8002000cu);
struct Attr {
    int detached;
    int inherit;
    int policy;
    int priority;
    Size stack;
    unsigned long affinity;
};
struct Thread { Attr settings; };
// Zero-initialized policy and stack size mean host defaults. Caller may
// publish a different configuration before sharing this thread's identity.
__thread Thread current;
__thread bool published;
}

extern "C" {
Thread* scePthreadSelf() noexcept {
    published = true;
    return &current;
}

int scePthreadEqual(Thread* a, Thread* b) { return a == b; }

int scePthreadYield() {
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc) : "a"(24L) : "rcx", "r11", "memory", "cc");
    return int(rc);
}

int scePthreadAttrInit(Attr** dest) {
    if (!dest) return invalid;
    auto attr = static_cast<Attr*>(malloc(sizeof(Attr)));
    if (!attr) return nomem;
    *attr = {};
    *dest = attr;
    return 0;
}
int scePthreadAttrDestroy(Attr** dest) {
    if (!dest || !*dest) return invalid;
    free(*dest);
    *dest = nullptr;
    return 0;
}
int scePthreadAttrGet(Thread* handle, Attr** dest) {
    if (!handle || !dest || !*dest) return invalid;
    **dest = handle->settings;
    return 0;
}
int scePthreadAttrGetdetachstate(Attr* const* src, int* value) {
    if (!src || !*src || !value) return invalid;
    *value = (*src)->detached;
    return 0;
}
int scePthreadAttrSetdetachstate(Attr** dest, int value) {
    if (!dest || !*dest || unsigned(value) > 1) return invalid;
    (*dest)->detached = value;
    return 0;
}
int scePthreadAttrSetstacksize(Attr** dest, Size bytes) {
    if (!dest || !*dest || bytes < 16384 || bytes > __PTRDIFF_MAX__) return invalid;
    (*dest)->stack = bytes;
    return 0;
}
int scePthreadAttrSetinheritsched(Attr** dest, int value) {
    if (!dest || !*dest || unsigned(value) > 1) return invalid;
    (*dest)->inherit = value;
    return 0;
}
int scePthreadAttrSetschedpolicy(Attr** dest, int value) {
    if (!dest || !*dest || unsigned(value) > 3) return invalid;
    (*dest)->policy = value;
    return 0;
}
int scePthreadAttrSetschedparam(Attr** dest, const int* priority) {
    if (!dest || !*dest || !priority) return invalid;
    (*dest)->priority = *priority;
    return 0;
}
int scePthreadAttrSetaffinity(Attr** dest, unsigned long mask) {
    if (!dest || !*dest || !mask) return invalid;
    (*dest)->affinity = mask;
    return 0;
}

// Host-only entry point to describe an externally created thread. Attributes
// describe the embedding's choices and do not change the OS scheduler.
int host_register_current_thread(Attr* const* attr) {
    if (published || !attr || !*attr) return invalid;
    current.settings = **attr;
    published = true;
    return 0;
}
}
