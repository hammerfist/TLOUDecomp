// TU 485, inferred player speech controller. Secondary vox interface at +0x128.
#pragma once
#include "unk/gamelib-player.h"

struct Unk_14ba508
{
    MoveActionController move;
    struct Vox { void** vtable; uint8_t data[0x320]; } vox;
};
static_assert(offsetof(Unk_14ba508, vox) == 0x128, "vox subobject");
static_assert(sizeof(Unk_14ba508) == 0x450, "allocation size");
extern void* vt_014ba508[];
void sub_0026640(void* vox); // 0x4ba080
void sub_0026b40(void* vox); // 0x4ba0d0
Unk_14ba508* sub_04ba080();
