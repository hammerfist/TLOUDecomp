#include "../../src/shared/corelib/system/platform/sce-kernel-pilot.h"
extern "C" int host_register_current_thread(const ScePthreadAttr*);
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

extern "C" int probe() {
    ScePthreadAttr attr = nullptr;
    CHECK(scePthreadAttrInit(nullptr) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(scePthreadAttrInit(&attr) == 0 && attr);
    int val = -1;
    CHECK(!scePthreadAttrGetdetachstate(&attr,&val) && !val);
    CHECK(scePthreadAttrSetdetachstate(&attr,2) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(!scePthreadAttrSetdetachstate(&attr,1));
    CHECK(scePthreadAttrSetstacksize(&attr,4096) == SCE_KERNEL_ERROR_EINVAL);
    CHECK(!scePthreadAttrSetstacksize(&attr,65536));
    CHECK(!scePthreadAttrSetinheritsched(&attr,0));
    CHECK(!scePthreadAttrSetschedpolicy(&attr,3));
    SceKernelSchedParam priority = {700};
    CHECK(!scePthreadAttrSetschedparam(&attr,&priority));
    CHECK(!scePthreadAttrSetaffinity(&attr,3));
    CHECK(!host_register_current_thread(&attr));
    CHECK(host_register_current_thread(&attr) == SCE_KERNEL_ERROR_EINVAL);
    ScePthread first = scePthreadSelf();
    CHECK(first && scePthreadEqual(first,scePthreadSelf()));
    CHECK(!scePthreadYield());
    __asm__ volatile ("int $0x7f" ::: "memory");
    ScePthread other = scePthreadSelf();
    CHECK(other && !scePthreadEqual(first,other));
    CHECK(!scePthreadAttrGet(other,&attr));
    CHECK(!scePthreadAttrGetdetachstate(&attr,&val) && !val);
    CHECK(!scePthreadAttrGet(first,&attr));
    CHECK(!scePthreadAttrGetdetachstate(&attr,&val) && val == 1);
    __asm__ volatile ("int $0x7f" ::: "memory");
    CHECK(scePthreadEqual(first,scePthreadSelf()));
    CHECK(!scePthreadAttrDestroy(&attr) && !attr);
    CHECK(scePthreadAttrDestroy(&attr) == SCE_KERNEL_ERROR_EINVAL);
    return 0;
}
