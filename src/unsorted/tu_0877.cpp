// TU 877, 0x8744b0..0x8745b9, 2 functions. No source path string.
// Between nav-character.cpp and animaction-controller.cpp.
#include "unk/player-nav-records.h"
#include <string.h>

namespace {
template<class T> void store877(Unk_NavSettings877* p, unsigned offset, T value)
{
    memcpy(p->bytes + offset, &value, sizeof(value));
}
}

// @func 0x008744b0
// The whole record is cleared, then each field is written, zeros included (the original repeats
// the zero stores after the clear).  Field widths from the store sizes [V]; roles unknown.
// Q14: statements in the original's store order.
void sub_08744b0(Unk_NavSettings877* p)
{
    memset(p, 0, sizeof(*p));
    auto* b = p->bytes;
    b[0x1c] = 1;
    b[0x14] = 0;
    store877(p, 0x08, 0);
    store877(p, 0x04, 0);
    store877(p, 0x18, 1);
    b[0x75] = 1;
    b[0x76] = 1;
    b[0x21] = 1;
    store877(p, 0x24, 0x1af);
    b[0x29] = 0;
    store877(p, 0x10, 1.0f);
    b[0x77] = 1;
    memset(b + 0xa4, 0, 0x14);
    b[0x35] = 1;
    b[0x39] = 1;
    b[0x3a] = 1;
    b[0x3b] = 1;
    b[0x36] = 1;
    store877(p, 0x64, -1);
    b[0x20] = 1;
    store877(p, 0x54, 0.5f);
    b[0x84] = 0;
    store877(p, 0x88, 0);
    b[0x8c] = 0;
    store877(p, 0x90, 3.0f);
    b[0x94] = 0;
    store877(p, 0x98, 0.25f);
    b[0x3f] = 0;
    b[0x40] = 0;
    b[0x41] = 0;
    store877(p, 0x44, (uint64_t)69 << 32 | 44);   // one 8-byte store: 44 at +0x44, 69 at +0x48 [V 0x87459b]
    store877(p, 0xbc, 0);
}

// @func 0x008745b0
void sub_08745b0(void* p) { memset(p, 0, 16); }
