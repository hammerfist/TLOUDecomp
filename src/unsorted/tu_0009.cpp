// TU 9, 0x0013dc0..0x0014705, 18 functions.
// Original path unknown: no source-path string; the `common` module label is
// low-confidence neighbour interpolation. Reconstructed by codex-third.

#include <stdint.h>

struct Unk_0013dc0 {
    uint8_t m_00[0x50];
    uint32_t m_50;
    float m_54;
    float m_58;
};

static int32_t &entry_int(Unk_0013dc0 *self, uint32_t index, uint32_t offset) {
    uint64_t *slot = reinterpret_cast<uint64_t *>(self) + index * 5;
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(slot) + offset);
}

static float &entry_float(Unk_0013dc0 *self, uint32_t index, uint32_t offset) {
    uint64_t *slot = reinterpret_cast<uint64_t *>(self) + index * 5;
    return *reinterpret_cast<float *>(reinterpret_cast<uint8_t *>(slot) + offset);
}

// @func 0x00014610
int32_t sub_0014610(Unk_0013dc0 *self) {
    return entry_int(self, self->m_50, 0x10);
}

// @func 0x00014620
int32_t sub_0014620(Unk_0013dc0 *self) {
    return entry_int(self, 1u - self->m_50, 0x10);
}

// @func 0x00014680
void sub_0014680(Unk_0013dc0 *self, float value) {
    entry_float(self, self->m_50, 0x1c) = value;
}

// @func 0x00014690
float sub_0014690(Unk_0013dc0 *self) {
    return entry_float(self, self->m_50, 0x1c);
}

// @func 0x000146a0
void sub_00146a0(Unk_0013dc0 *self, float value) {
    entry_float(self, self->m_50, 0x20) = value;
}

// @func 0x000146b0
float sub_00146b0(Unk_0013dc0 *self) {
    return entry_float(self, self->m_50, 0x20);
}

// @func 0x000146c0
void sub_00146c0(Unk_0013dc0 *self, float value) {
    self->m_54 = value;
}

// @func 0x000146d0
float sub_00146d0(Unk_0013dc0 *self) {
    return self->m_54;
}

// @func 0x000146e0
void sub_00146e0(Unk_0013dc0 *self, float value) {
    self->m_58 = value;
}

// @func 0x000146f0
float sub_00146f0(Unk_0013dc0 *self) {
    return self->m_58;
}

