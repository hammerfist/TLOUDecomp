// Optional in-process user events. This private queue does not generate
// display, GPU or filesystem events. Only its own event records are accepted.
#if !defined(__linux__) || !defined(__x86_64__) || !defined(__LP64__)
#error Requires Linux x86-64 LP64
#endif

extern "C" {
void* malloc(__SIZE_TYPE__);
void free(void*);
int scePthreadMutexInit(void**, void* const*, const char*);
int scePthreadMutexDestroy(void**);
int scePthreadMutexLock(void**);
int scePthreadMutexUnlock(void**);
int scePthreadCondInit(void**, void* const*, const char*);
int scePthreadCondDestroy(void**);
int scePthreadCondSignal(void**);
int scePthreadCondWait(void**, void**);
int scePthreadCondTimedwait(void**, void**, unsigned);
}

namespace {
constexpr int invalid = int(0x80020016u), nomem = int(0x8002000cu);
constexpr int busy = int(0x80020010u), missing = int(0x80020002u);
constexpr int timeout = int(0x8002003cu), exists = int(0x80020011u);
struct Record {
    unsigned long id;
    int filter;
    unsigned reserved;
    unsigned long data;
    void* user;
};
static_assert(sizeof(Record) == 32, "event stride");
struct Entry {
    Entry* next;
    Entry* pending;
    int id;
    bool ready;
    void* user;
};
struct Queue {
    Queue* next;
    void* token;
    unsigned users;
    void* mutex;
    void* cond;
    Entry* all;
    Entry* first;
    Entry* last;

    Entry** locate(int id) {
        Entry** at = &all;
        while (*at && (*at)->id != id) at = &(*at)->next;
        return at;
    }
    void dequeue(Entry* item) {
        Entry* prev = nullptr;
        Entry* p = first;
        while (p && p != item) { prev = p; p = p->pending; }
        if (!p) return;
        if (prev) prev->pending = p->pending;
        else first = p->pending;
        if (last == p) last = prev;
        item->ready = false;
        item->pending = nullptr;
    }
};
Queue* queues;
unsigned long serial;
unsigned char registry;
struct Lock {
    Lock() {
        while (__atomic_test_and_set(&registry, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
    }
    ~Lock() { __atomic_clear(&registry, __ATOMIC_RELEASE); }
};
Queue** find(void* token) {
    Queue** at = &queues;
    while (*at && (*at)->token != token) at = &(*at)->next;
    return at;
}
struct Access {
    Queue* q;
    int status;
    explicit Access(void* token) {
        {
            Lock lock;
            q = *find(token);
            if (q) ++q->users;
        }
        status = q ? scePthreadMutexLock(&q->mutex) : invalid;
    }
    ~Access() {
        if (!q) return;
        if (!status) scePthreadMutexUnlock(&q->mutex);
        Lock lock;
        --q->users;
    }
};
bool clock_us(unsigned long& t) {
    struct Stamp { long sec, ns; } stamp;
    long rc;
    __asm__ volatile ("syscall" : "=a"(rc) : "a"(228L), "D"(1L), "S"(&stamp)
                      : "rcx", "r11", "memory", "cc");
    if (rc) return false;
    t = static_cast<unsigned long>(stamp.sec) * 1000000 + stamp.ns / 1000;
    return true;
}
Record decode(const void* p) {
    Record r = {};
    if (p) __builtin_memcpy(&r, p, sizeof(r));
    return r;
}
}

extern "C" {
int sceKernelCreateEqueue(void** out, const char* name) {
    if (!out) return invalid;
    auto q = static_cast<Queue*>(malloc(sizeof(Queue)));
    if (!q) return nomem;
    *q = {};
    int rc = scePthreadMutexInit(&q->mutex, nullptr, name);
    if (!rc) rc = scePthreadCondInit(&q->cond, nullptr, name);
    if (rc) {
        if (q->mutex) scePthreadMutexDestroy(&q->mutex);
        free(q);
        return rc;
    }
    Lock lock;
    do { q->token = reinterpret_cast<void*>(++serial); } while (!q->token || *find(q->token));
    q->next = queues;
    queues = q;
    *out = q->token;
    return 0;
}
int sceKernelDeleteEqueue(void* token) {
    Queue* q;
    {
        Lock lock;
        Queue** at = find(token);
        q = *at;
        if (!q) return invalid;
        if (q->users) return busy;
        *at = q->next;
    }
    while (q->all) {
        auto p = q->all;
        q->all = p->next;
        free(p);
    }
    scePthreadCondDestroy(&q->cond);
    scePthreadMutexDestroy(&q->mutex);
    free(q);
    return 0;
}
int sceKernelAddUserEvent(void* token, int id) {
    Access a(token);
    if (a.status) return a.status;
    if (*a.q->locate(id)) return exists;
    auto item = static_cast<Entry*>(malloc(sizeof(Entry)));
    if (!item) return nomem;
    *item = {a.q->all, nullptr, id, false, nullptr};
    a.q->all = item;
    return 0;
}
int sceKernelDeleteUserEvent(void* token, int id) {
    Access a(token);
    if (a.status) return a.status;
    Entry** at = a.q->locate(id);
    if (!*at) return missing;
    Entry* item = *at;
    if (item->ready) a.q->dequeue(item);
    *at = item->next;
    free(item);
    return 0;
}
int sceKernelTriggerUserEvent(void* token, int id, void* data) {
    Access a(token);
    if (a.status) return a.status;
    Queue* q = a.q;
    Entry* item = *q->locate(id);
    if (!item) return missing;
    item->user = data;
    if (item->ready) return 0;
    item->ready = true;
    if (q->last) q->last->pending = item;
    else q->first = item;
    q->last = item;
    return scePthreadCondSignal(&q->cond);
}
int sceKernelWaitEqueue(void* token, void* buffer, int capacity, int* received, unsigned* us) {
    if (!buffer || capacity < 1 || !received) return invalid;
    *received = 0;
    Access a(token);
    if (a.status) return a.status;
    Queue* q = a.q;
    unsigned long started = 0;
    if (us && *us && !q->first && !clock_us(started)) return invalid;
    while (!q->first) {
        int rc;
        if (!us) rc = scePthreadCondWait(&q->cond, &q->mutex);
        else {
            if (!*us) return timeout;
            unsigned long now;
            if (!clock_us(now)) return invalid;
            unsigned long elapsed = now - started;
            if (elapsed >= *us) return timeout;
            rc = scePthreadCondTimedwait(&q->cond, &q->mutex, unsigned(*us - elapsed));
        }
        if (rc && !(rc == timeout && q->first)) return rc;
    }
    while (q->first && *received < capacity) {
        Entry* item = q->first;
        Record r = {unsigned(item->id), -11, 0, 0, item->user};
        __builtin_memcpy(static_cast<char*>(buffer) + sizeof(r) * *received, &r, sizeof(r));
        ++*received;
        q->dequeue(item);
    }
    return 0;
}
unsigned long sceKernelGetEventId(const void* r) { return decode(r).id; }
int sceKernelGetEventFilter(const void* r) { return decode(r).filter; }
unsigned long sceKernelGetEventData(const void* r) { return decode(r).data; }
void* sceKernelGetEventUserData(const void* r) { return decode(r).user; }
}
