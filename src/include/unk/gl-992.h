// gamelib TU 992. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/gamelib-script.h"
#include "unk/ndlib-util.h"
#include <string.h>
inline void* operator new(size_t, void* p) noexcept { return p; }
extern U8 g_14e9310[];
struct PlotSetup {
    const char* label;
    I32 x, y, width, height, count;
    U32 field1c, type;
    bool flag;
    float rgba[4];
    bool fixed;
    float range[2], scale[2];
};
static_assert(offsetof(PlotSetup, scale) == 0x44, "plot parameter offsets");
void sub_0bf7400(Unk_0bf7400*, const char*, I32, const Unk_0bf7400_Desc*, float, float, float, float);
void sub_0bf7510(Unk_0bf7400*, intptr_t, uintptr_t, uintptr_t);
void sub_0bf7570(Unk_0bf7400*);
void sub_0c84e70(U32, const char*, ...);
