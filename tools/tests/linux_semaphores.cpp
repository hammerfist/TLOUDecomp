#include "../../src/shared/corelib/system/platform/sce-kernel-pilot.h"

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
constexpr int bad = SCE_KERNEL_ERROR_EINVAL, busy = SCE_KERNEL_ERROR_EBUSY;
constexpr int expired = SCE_KERNEL_ERROR_ETIMEDOUT;

static int signaler(SceKernelSema sema, int expected) {
    CHECK(sceKernelDeleteSema(sema) == busy);
    CHECK(sceKernelSignalSema(sema, 1) == expected);
    return 0;
}

extern "C" int probe() {
    SceKernelSema s = nullptr;
    CHECK(sceKernelCreateSema(nullptr, "a", 1, 0, 3, nullptr) == bad);
    CHECK(sceKernelCreateSema(&s, "a", 0, 0, 3, nullptr) == bad);
    CHECK(sceKernelCreateSema(&s, "a", 1, 0, 3, &s) == bad);
    CHECK(sceKernelCreateSema(&s, "a", 1, -1, 3, nullptr) == bad);
    CHECK(sceKernelCreateSema(&s, "a", 1, 4, 3, nullptr) == bad);
    CHECK(sceKernelCreateSema(&s, "a", 1, 0, 0, nullptr) == bad);
    CHECK(!s && sceKernelPollSema(s, 1) == bad);
    CHECK(!sceKernelCreateSema(&s, "a", 1, 1, 3, nullptr));
    CHECK(sceKernelPollSema(s, 2) == busy);
    CHECK(sceKernelPollSema(s, 4) == bad);
    CHECK(sceKernelPollSema(s, 0) == bad);
    CHECK(sceKernelWaitSema(s, -1, nullptr) == bad);
    CHECK(sceKernelWaitSema(s, 4, nullptr) == bad);
    CHECK(sceKernelSignalSema(s, 0) == bad);
    CHECK(sceKernelSignalSema(s, __INT_MAX__) == bad);
    CHECK(!sceKernelSignalSema(s, 2));
    unsigned us = 7;
    CHECK(!sceKernelWaitSema(s, 3, &us) && us == 7);
    us = 0;
    CHECK(sceKernelWaitSema(s, 1, &us) == expired);
    CHECK(!sceKernelDeleteSema(s) && sceKernelDeleteSema(s) == bad);
    SceKernelSema old = s;
    CHECK(!sceKernelCreateSema(&s, "b", 1, 0, 2, nullptr));
    CHECK(old != s && sceKernelSignalSema(old, 1) == bad);
    CHECK(sceKernelWaitSema(old, 1, nullptr) == bad);

    // Hand the fixture hook an entry point and handle for the second CPU.
    __asm__ volatile ("int $0x7f" :: "D"(&signaler), "S"(s) : "memory");
    us = 2500000;
    CHECK(!sceKernelWaitSema(s, 2, &us) && us == 1000001);
    CHECK(sceKernelPollSema(s, 1) == busy);
    us = 10000;
    CHECK(sceKernelWaitSema(s, 1, &us) == expired && us == 0);
    CHECK(!sceKernelWaitSema(s, 1, nullptr));
    CHECK(sceKernelPollSema(s, 1) == busy);
    us = 100;
    CHECK(sceKernelWaitSema(s, 1, &us) == bad && us == 100);
    CHECK(sceKernelWaitSema(s, 1, nullptr) == bad);
    CHECK(!sceKernelDeleteSema(s));

    SceKernelSema handles[256];
    for (auto& h : handles) CHECK(!sceKernelCreateSema(&h, "x", 1, 0, 1, nullptr));
    CHECK(sceKernelCreateSema(&s, "full", 1, 0, 1, nullptr) == int(0x8002000cu));
    for (auto h : handles) CHECK(!sceKernelDeleteSema(h));
    return 0;
}
