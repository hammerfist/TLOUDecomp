// TU 503. FrontEnd registration, action components referenced in the controller.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"

struct Unk_14b8e38
{
    Unk_14b8e38(uint32_t state, const BoundFrame* frame); // 0x497fb0
    alignas(16) uint8_t bytes[0x90];
};
struct Unk_14b8f20
{
    explicit Unk_14b8f20(uint32_t state); // 0x498630
    uint8_t bytes[0x18];
};
void* operator new(size_t);
void* operator new(size_t, void*);
Character* GetPlayer(int32_t index);
extern uint8_t g_15dee08[], g_158d680[];
bool sub_0314600(const void* host); // 0x4d79d0
extern Unk_StateRecord g_15eab48;
bool sub_04d73d0(Process*);
