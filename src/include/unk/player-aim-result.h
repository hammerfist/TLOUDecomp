#pragma once
#include "unk/process-handle.h"
#include "unk/simd-vec.h"
// TU 523, virtual slot +0xb8 writes two handles following the point (0x5128e6, 0x512a80).
struct Unk_PlayerAimResult {
    Unk_Vec4 point;
    Unk_ProcessHandle object;
    Unk_ProcessHandle target;
};
static_assert(sizeof(Unk_PlayerAimResult) == 0x30, "aim result size");
