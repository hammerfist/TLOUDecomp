#pragma once
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/anim-layer.h"

void* operator new(size_t);
struct Unk_14e87b8;
struct Unk_CompositeBodyData;
class Clock;
Clock* sub_0a74fc0();
float GetProcessDeltaTime();
void sub_09406c0(Unk_14e87b8*, Unk_CompositeBodyData*);
void* sub_09fa230(void*, StringId32);

extern bool g_15f5450[];
extern float g_15202b8;
extern U32 g_15202bc;

// Controller vtable 0x14bddc0. [V] slots +0x10, +0x20, +0x28 inherited.
struct Unk_14bddc0 : MoveActionController {
    ~Unk_14bddc0() override;
    void vf_18(intptr_t, uintptr_t, uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();
    virtual bool vf_48();
    virtual bool vf_50();
    virtual void vf_58();

    U32 start;
    bool pending;
    bool requested;
    U32 fadeStart;
    U8 pad134[12];
};
static_assert(sizeof(Unk_14bddc0) == 0x140, "factory size");
