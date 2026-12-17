// TU 2440, 0x103af20 to 0x103b533, 8 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-2440.h"


// @func 0x0103af20 sym=_ZL11sub_103af20PcmPKcz


// @func 0x0103afe0 sym=_ZL11sub_103afe0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_103af20, sub_103afe0)

static DrawState& state(Unk_DrawReplayState* p) { return *(DrawState*)p->data; }

// @func 0x0103b100
void sub_103b100(Unk_DrawReplayState* p)
{
    DrawState& s = state(p);
    s.label = 0;
    s.flag3 = false;
    s.used = s.count = 0;
    s.kind = 0;
    memset(p->data, 0, 0x1d60);
    s.newBatch = true;
}

// @func 0x0103b150
void sub_103b150(Unk_DrawReplayState* p)
{
    DrawState& s = state(p);
    s.label = 0;
    s.flag3 = false;
    memset(p->data, 0, 0x1d60);
    s.used = s.count = 0;
    s.kind = 0;
    s.newBatch = true;
}

static bool draw(U32 op) { return op <= 0x36 && ((U64(0x616ab000000000) >> op) & 1); }
static bool dispatch(U32 op) { return op == 0x15 || op == 0x16; }
static void mark(U64* bits, U32 index)
{
    bits[index / 64] |= U64(1) << (index % 64);
}

// @func 0x0103b1a0
void sub_103b1a0(Unk_DrawReplayState* p, void* item)
{
    DrawState& s = state(p);
    if (s.newBatch) {
        memset(p->data + 0x1c00, 0, 0x160);
        s.used = s.count = 0;
        s.flag3 = s.flag4 = s.newBatch = false;
        s.label = 0;
    }
    const U32* words = (const U32*)item;
    U32 op = (words[0] >> 8) & 255;
    U32 length = (words[0] >> 16) & 0x3fff;
    if (draw(op) || dispatch(op)) {
        s.kind = dispatch(op) ? 1 : 0;
        s.newBatch = true;
    } else if (op == 0x10 && sub_0b4fda0(words)) {
        switch (words[2]) {
        case 2: s.label = words[3] | (U64(words[4]) << 32); break;
        case 3: s.flag3 = true; break;
        case 4: s.flag4 = true; break;
        }
    } else if (op >= 0x69 && op <= 0x88) {
        if ((0x95000000u >> (op - 0x69)) & 1)
            return;
        if (op == 0x69 || op == 0x76) {
            for (U32 i = 0; i < length; ++i) {
                U32 reg = words[1] + i;
                U32 value = words[2 + i];
                if (op == 0x76) {
                    s.shader[reg] = value;
                    mark(s.written, reg);
                } else if (s.context[reg] == value) {
                    mark(s.unchanged, reg);
                } else {
                    s.context[reg] = value;
                    mark(s.changed, reg);
                }
            }
        }
    }
    // The admission check scales the incoming packet by four, even
    // though the copy advances used in individual words.
    if (s.count < 1024 && s.used + 4 * (length + 2) < 8192) {
        U32* copy = s.buffer + s.used;
        for (U32 i = 0; i < length + 2; ++i)
            s.buffer[s.used++] = words[i];
        s.items[s.count++] = {words, copy};
    }
}

// @func 0x0103b4b0
void sub_103b4b0(void*, const U32* item, U64* counts)
{
    U32 op = (*item >> 8) & 255;
    // One switch over the draw() and dispatch() sets (two bit-test masks, 0x616ab000000000 and
    // 0x600000) [V 0x103b4bf, 0x103b4d3].
    switch (op) {
    case 0x24: case 0x25: case 0x27: case 0x29: case 0x2b:
    case 0x2d: case 0x2e: case 0x30: case 0x35: case 0x36:
        ++counts[0];
        break;
    case 0x15: case 0x16:
        ++counts[1];
        break;
    }
}

// @func 0x0103b4f0
void sub_103b4f0(void* item, void* user)
{
    sub_103b1a0((Unk_DrawReplayState*)user, item);
}

// @func 0x0103b500
void sub_103b500(void* item, void* user)
{
    sub_103b4b0(nullptr, (const U32*)item, (U64*)user);
}
