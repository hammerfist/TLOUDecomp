// Called from three independent emulator contexts sharing a single address space.
#include "../../src/shared/corelib/system/platform/sce-kernel-pilot.h"

static ScePthreadMutex mutex;
static ScePthreadCond condition;
static ScePthread selves[3];

extern "C" int dispatch(int op, unsigned id) {
    if (id >= 3) return -1;
    ScePthread self = scePthreadSelf();
    if (!self || (selves[id] && selves[id] != self)) return -2;
    for (unsigned i = 0; i != 3; ++i)
        if (i != id && selves[i] && scePthreadEqual(selves[i], self)) return -3;
    selves[id] = self;
    switch (op) {
    case 'M': return scePthreadMutexInit(&mutex, nullptr, nullptr);
    case 'C': return scePthreadCondInit(&condition, nullptr, nullptr);
    case 'm': return scePthreadMutexDestroy(&mutex);
    case 'c': return scePthreadCondDestroy(&condition);
    case 'L': return scePthreadMutexLock(&mutex);
    case 'T': return scePthreadMutexTimedlock(&mutex, 100);
    case 'A': return scePthreadMutexTrylock(&mutex);
    case 'U': return scePthreadMutexUnlock(&mutex);
    case 'W': return scePthreadCondWait(&condition, &mutex);
    case 'D': return scePthreadCondTimedwait(&condition, &mutex, 100);
    case 'S': return scePthreadCondSignal(&condition);
    case 'B': return scePthreadCondBroadcast(&condition);
    default: return -4;
    }
}

extern "C" int probe() {
    // Hand the fixture address to the scheduler without depending on ELF symbol names.
    __asm__ volatile ("int $0x7f" :: "a"(&dispatch) : "memory");
    return -1;
}
