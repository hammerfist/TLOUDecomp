// TU 852 private coredump interfaces. Types and field roles inferred.
#pragma once
#include "unk/gamelib-tasks.h"
#include "unk/ndlib-io.h"
#include "../../shared/corelib/job/job-system.h"

void sub_0b4f020(const uint32_t*, uint32_t);
void sub_0be85b0();
I32 sub_0007af0(char*, const char*, ...);

// libSceCoredump PLT 0x1086660, Dbbkj6YHWdo. The handler ignores the result.
extern "C" int sceCoredumpWriteUserData(const void*, size_t);

// startup.h describes only the prefix through +0x15. Here both bytes are set.
extern uint8_t crashFlags852[] __asm__("g_153d930");

// Message ring in corelib/util/msg-mem.cpp has a TU-local declaration.
void openRing852(void*, const char*, uint8_t*, uint32_t)
    __asm__("_ZN22Unk_MsgMemRing_14f5020C2EPKcPhj");
void closeRing852(void*) __asm__("_ZN22Unk_MsgMemRing_14f5020D2Ev");
uint32_t readRing852(void*, char*, uint32_t, bool, uint32_t)
    __asm__("_ZN22Unk_MsgMemRing_14f50205vf_70EPcjbj");
