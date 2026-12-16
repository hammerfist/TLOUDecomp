#include "../../src/shared/corelib/system/platform/sce-kernel-pilot.h"
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
extern "C" int probe() {
    ScePthreadMutex m = nullptr;
    ScePthreadMutexattr a = nullptr;
    ScePthreadCond c = nullptr;
    ScePthreadCondattr ca = nullptr;
    CHECK(!scePthreadMutexattrInit(&a));
    CHECK(scePthreadMutexattrSettype(&a,7) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(scePthreadMutexattrSetprotocol(&a,9) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(!scePthreadMutexattrSettype(&a,2));
    CHECK(!scePthreadMutexattrSetprotocol(&a,2));
    CHECK(!scePthreadMutexInit(&m,&a,"recursive"));
    CHECK(!scePthreadMutexattrDestroy(&a));
    CHECK(!scePthreadMutexLock(&m) && !scePthreadMutexTrylock(&m));
    CHECK(scePthreadMutexDestroy(&m) == SCE_KERNEL_ERROR_EBUSY);
    CHECK(!scePthreadMutexUnlock(&m));
    __asm__ volatile ("int $0x7f" ::: "memory");
    CHECK(scePthreadMutexTrylock(&m) == SCE_KERNEL_ERROR_EBUSY);
    CHECK(scePthreadMutexUnlock(&m) != 0);
    CHECK(scePthreadMutexTimedlock(&m,5) == SCE_KERNEL_ERROR_ETIMEDOUT);
    __asm__ volatile ("int $0x7f" ::: "memory");
    CHECK(!scePthreadMutexUnlock(&m) && !scePthreadMutexDestroy(&m));
    CHECK(scePthreadMutexDestroy(&m) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(!scePthreadMutexInit(&m,nullptr,"checked"));
    CHECK(!scePthreadCondattrInit(&ca));
    CHECK(!scePthreadCondInit(&c,&ca,"changed"));
    CHECK(!scePthreadCondattrDestroy(&ca));
    CHECK(scePthreadCondWait(&c,&m) != 0);
    CHECK(!scePthreadMutexTimedlock(&m,1));
    CHECK(scePthreadMutexLock(&m) == SCE_KERNEL_ERROR_EDEADLK);
    CHECK(scePthreadCondTimedwait(&c,&m,0) == SCE_KERNEL_ERROR_ETIMEDOUT);
    CHECK(scePthreadCondTimedwait(&c,&m,250) == SCE_KERNEL_ERROR_ETIMEDOUT);
    CHECK(scePthreadMutexTrylock(&m) == SCE_KERNEL_ERROR_EBUSY);
    CHECK(!scePthreadMutexUnlock(&m));
    CHECK(!scePthreadCondSignal(&c) && !scePthreadCondBroadcast(&c));
    CHECK(!scePthreadCondDestroy(&c) && !scePthreadMutexDestroy(&m));
    return 0;
}
