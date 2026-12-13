// TU 877, 0x8744b0..0x8745b9, 2 functions. No source path string.
// Between nav-character.cpp and animaction-controller.cpp.
#include "unk/player-nav-records.h"

namespace {
template<class T> void store877(Unk_NavSettings877* p, unsigned offset, T value)
{
    __builtin_memcpy(p->bytes + offset, &value, sizeof(value));
}
}

// @func 0x008744b0
void sub_08744b0(Unk_NavSettings877* p)
{
    *p = {};
    auto* b = p->bytes;
    b[0x1c] = b[0x20] = b[0x21] = 1;
    b[0x35] = b[0x36] = b[0x39] = b[0x3a] = b[0x3b] = 1;
    b[0x75] = b[0x76] = b[0x77] = 1;
    store877(p, 0x10, 1.0f);
    store877(p, 0x18, 1);
    store877(p, 0x24, 0x1af);
    store877(p, 0x44, 44);
    store877(p, 0x48, 69);
    store877(p, 0x54, 0.5f);
    store877(p, 0x64, -1);
    store877(p, 0x90, 3.0f);
    store877(p, 0x98, 0.25f);
}

// @func 0x008745b0
void sub_08745b0(void* p) { __builtin_memset(p, 0, 16); }
