// Optional synchronization for Linux x86-64 component tests. This uses
// module-owned handles, static TLS and private futexes. No process sharing.
// The host policy treats type 2 as recursive, 3 as checked and 4 as normal.
// Protocol requests are stored as hints. No priority scheduling is emulated.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Requires Linux x86-64 LP64
#endif

extern "C" void* malloc(__SIZE_TYPE__) noexcept;
extern "C" void free(void*) noexcept;
extern "C" void* scePthreadSelf() noexcept;

namespace {
constexpr int invalid = int(0x80020016u), nomem = int(0x8002000cu);
constexpr int busy = int(0x80020010u), deadlock = int(0x8002000bu);
constexpr int timeout = int(0x8002003cu), denied = int(0x80020001u);
struct Stamp { long sec, ns; };

bool now(Stamp& value) {
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc) : "a"(228L), "D"(1L), "S"(&value)
                      : "rcx", "r11", "memory", "cc");
    return rc == 0;
}
struct Deadline {
    bool timed;
    Stamp end;
    bool start(bool use_time, unsigned usec) {
        timed = use_time;
        if (!timed) return true;
        if (!now(end)) return false;
        end.ns += long(usec) * 1000;
        end.sec += end.ns / 1000000000;
        end.ns %= 1000000000;
        return true;
    }
    int remaining(Stamp& t) const {
        if (!timed) return 0;
        if (!now(t)) return invalid;
        t.sec = end.sec - t.sec;
        t.ns = end.ns - t.ns;
        if (t.ns < 0) { --t.sec; t.ns += 1000000000; }
        return t.sec < 0 || (!t.sec && !t.ns) ? timeout : 0;
    }
};
long futex(unsigned* word, int op, unsigned val, const Stamp* duration) {
    long rc;
    register const Stamp* arg4 __asm__("r10") = duration;
    __asm__ volatile ("syscall" : "=a"(rc)
                      : "a"(202L), "D"(word), "S"(long(op)), "d"(long(val)), "r"(arg4)
                      : "rcx", "r11", "memory", "cc");
    return rc;
}

// Protect state transitions and waiter lifetimes. No waiting thread sleeps
// while holding this lock. The private word prevents lost wakeups when a
// notification arrives between unlocking and the kernel's comparison.
unsigned char gate;
void enter() {
    while (__atomic_test_and_set(&gate, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
}
void leave() { __atomic_clear(&gate, __ATOMIC_RELEASE); }
struct Guard {
    Guard() { enter(); }
    ~Guard() { leave(); }
};
struct Waiter { unsigned ready; Waiter* next; };
struct Queue {
    Waiter* head;
    Waiter* tail;
    void append(Waiter* w) {
        if (tail) tail->next = w;
        else head = w;
        tail = w;
    }
    void erase(Waiter* w) {
        Waiter* prev = nullptr;
        for (auto p = head; p; p = p->next) {
            if (p == w) {
                if (prev) prev->next = p->next;
                else head = p->next;
                if (tail == p) tail = prev;
                return;
            }
            prev = p;
        }
    }
    void wake() {
        Waiter* w = head;
        if (!w) return;
        erase(w);
        __atomic_store_n(&w->ready, 1u, __ATOMIC_RELEASE);
        futex(&w->ready, 129, 1, nullptr);
    }
    int wait(const Deadline& deadline) {
        Waiter w = {};
        append(&w);
        for (;;) {
            Stamp duration;
            int rc = deadline.remaining(duration);
            if (rc) { erase(&w); return rc; }
            leave();
            long status = futex(&w.ready, 128, 0, deadline.timed ? &duration : nullptr);
            enter();
            if (__atomic_load_n(&w.ready, __ATOMIC_ACQUIRE)) return 0;
            if (status == -110 && deadline.timed) { erase(&w); return timeout; }
            if (status && status != -4 && status != -11) { erase(&w); return invalid; }
        }
    }
};
struct Attributes { int type, protocol; };
struct Mutex {
    Attributes attr;
    void* owner;
    unsigned depth, waiting;
    Queue locks;
};
struct Condition { Queue waiting; };
struct CondAttr { unsigned reserved; };

template<class T> int create(T** dst) {
    if (!dst) return invalid;
    auto p = static_cast<T*>(malloc(sizeof(T)));
    if (!p) return nomem;
    *p = {};
    *dst = p;
    return 0;
}
template<class T> int dispose(T** dst) {
    if (!dst || !*dst) return invalid;
    free(*dst);
    *dst = nullptr;
    return 0;
}
int acquire(Mutex* m, void* self, const Deadline& limit, bool attempt) {
    if (m->owner == self) {
        if (m->attr.type == 2) {
            if (m->depth == ~0u) return busy;
            ++m->depth;
            return 0;
        }
        return attempt ? busy : deadlock;
    }
    if (attempt && m->owner) return busy;
    while (m->owner) {
        ++m->waiting;
        int rc = m->locks.wait(limit);
        --m->waiting;
        if (rc) return rc;
    }
    m->owner = self;
    m->depth = 1;
    return 0;
}
int lock(Mutex** p, bool timed, unsigned usec, bool attempt) {
    Deadline limit;
    if (!limit.start(timed, usec)) return invalid;
    Guard guard;
    if (!p || !*p) return invalid;
    return acquire(*p, scePthreadSelf(), limit, attempt);
}
void release(Mutex* m) {
    if (--m->depth == 0) {
        m->owner = nullptr;
        m->locks.wake();
    }
}
int wait(Condition** cp, Mutex** mp, bool timed, unsigned usec) {
    Deadline limit;
    if (!limit.start(timed, usec)) return invalid;
    Guard guard;
    if (!cp || !*cp || !mp || !*mp) return invalid;
    void* self = scePthreadSelf();
    Mutex* m = *mp;
    if (m->owner != self) return denied;
    if (m->depth != 1) return invalid;
    ++m->waiting;
    release(m);
    int rc = (*cp)->waiting.wait(limit);
    Deadline forever = {};
    int locked = acquire(m, self, forever, false);
    --m->waiting;
    return locked ? locked : rc;
}
}

extern "C" {
int scePthreadMutexattrInit(Attributes** a) {
    int rc = create(a);
    if (!rc) (*a)->type = 3;
    return rc;
}
int scePthreadMutexattrDestroy(Attributes** a) { return dispose(a); }
int scePthreadMutexattrSettype(Attributes** a, int type) {
    if (!a || !*a || type < 2 || type > 4) return invalid;
    (*a)->type = type;
    return 0;
}
int scePthreadMutexattrSetprotocol(Attributes** a, int protocol) {
    if (!a || !*a || (protocol != 0 && protocol != 2)) return invalid;
    (*a)->protocol = protocol;
    return 0;
}
int scePthreadMutexInit(Mutex** m, Attributes* const* a, const char*) {
    if (a && !*a) return invalid;
    int rc = create(m);
    if (!rc) (*m)->attr = a ? **a : Attributes{3, 0};
    return rc;
}
int scePthreadMutexDestroy(Mutex** m) {
    Guard guard;
    if (!m || !*m) return invalid;
    if ((*m)->owner || (*m)->waiting) return busy;
    return dispose(m);
}
int scePthreadMutexLock(Mutex** m) { return lock(m, false, 0, false); }
int scePthreadMutexTrylock(Mutex** m) { return lock(m, false, 0, true); }
int scePthreadMutexTimedlock(Mutex** m, unsigned us) { return lock(m, true, us, false); }
int scePthreadMutexUnlock(Mutex** m) {
    Guard guard;
    if (!m || !*m) return invalid;
    if ((*m)->owner != scePthreadSelf()) return denied;
    release(*m);
    return 0;
}
int scePthreadCondattrInit(CondAttr** a) { return create(a); }
int scePthreadCondattrDestroy(CondAttr** a) { return dispose(a); }
int scePthreadCondInit(Condition** c, CondAttr* const* a, const char*) {
    return a && !*a ? invalid : create(c);
}
int scePthreadCondDestroy(Condition** c) {
    Guard guard;
    if (!c || !*c) return invalid;
    return (*c)->waiting.head ? busy : dispose(c);
}
int scePthreadCondWait(Condition** c, Mutex** m) { return wait(c, m, false, 0); }
int scePthreadCondTimedwait(Condition** c, Mutex** m, unsigned us) { return wait(c, m, true, us); }
int scePthreadCondSignal(Condition** c) {
    Guard guard;
    if (!c || !*c) return invalid;
    (*c)->waiting.wake();
    return 0;
}
int scePthreadCondBroadcast(Condition** c) {
    Guard guard;
    if (!c || !*c) return invalid;
    while ((*c)->waiting.head) (*c)->waiting.wake();
    return 0;
}
}
