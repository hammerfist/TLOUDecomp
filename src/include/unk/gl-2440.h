// gamelib TU 2440. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include <string.h>
struct Unk_DrawReplayState { uint8_t data[0xdda0]; };
struct DrawState {
    U32 context[1024], shader[768];
    U64 changed[16], unchanged[16], written[12];
    U32 buffer[8192];
    struct Record { const U32* original; U32* copy; } items[1024];
    U64 used;
    I64 count;
    U32 kind, pad;
    U64 label;
    bool flag3, flag4;
    unsigned char newBatch; // Any nonzero byte triggers the reset.
};
static_assert(offsetof(DrawState, items) == 0x9d60, "command snapshots");
static_assert(offsetof(DrawState, newBatch) == 0xdd82, "batch reset");
bool sub_0b4fda0(const U32*);
