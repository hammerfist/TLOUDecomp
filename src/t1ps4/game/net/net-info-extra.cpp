// net-info.cpp, TU445. Additional virtuals. Data references remain symbolic.
#include "unk/net-info-extra.h"

// @func 0x00418820
Unk_NetController_14aff40* sub_0418820(void*)
{
    auto controller=(Unk_NetController_14aff40*)::operator new(0x70);
    sub_037e400(controller);
    return controller;
}

// @func 0x00418920
const char* sub_0418920(void*) { return g_10d7f18; }

// @func 0x00418930
const char* sub_0418930(void*) { return g_10d7f2d; }
