// TU445. Use the constructor symbol in TU395. Its local class view covers
// 0x60 bytes but the factory at 0x418826 explicitly requests 0x70.
#pragma once
#include <stddef.h>

class Unk_NetController_14aff40;
void* operator new(size_t);
void sub_037e400(Unk_NetController_14aff40*) __asm__("_ZN25Unk_NetController_14aff40C2Ev");
extern const char g_10d7f18[],g_10d7f2d[];
