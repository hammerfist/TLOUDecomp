// Reconstruction of TU 1048 (0x9ac690..0x9ac97c, 7 functions) by o55-weap-1.
// No source-path string; module ndlib/net (tu_modules.csv, neighbour interpolation).  The ndlib
// per-TU helper pair and the 16-byte keyed state on top of TU 1049's transform (sub_09acbb0) and
// absorb (sub_09ace20), unk/sce-net.h: init to zero, digest (each word the xor of the other
// three), a 32-bit checksum of a buffer, init from a key, and init from a key mixed with a
// sequence number (used by TU 1041).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/sce-net.h"   // sub_09ac890, sub_09ac940, sub_09acbb0, sub_09ace20

// File-local overlay: the state / key is copied as one 16-byte value.  [V 0x9ac920]
struct Unk_Key16
{
    uint32_t w[4];
};

// @func 0x009ac690 sym=_ZL11sub_09ac690PcmPKcz
// @func 0x009ac750 sym=_ZL11sub_09ac750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ac690, sub_09ac750)

// @func 0x009ac870
// No recorded callers (inlined into sub_09ac8c0).
void sub_09ac870(uint32_t *state)
{
    state[0] = 0;
    state[1] = 0;
    state[2] = 0;
    state[3] = 0;
    sub_09acbb0(state, state, 16);
}

// @func 0x009ac890
void sub_09ac890(const uint32_t *state, void *digest)
{
    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t *out = (uint32_t *)digest;
    out[0] = b ^ c ^ d;
    out[1] = a ^ c ^ d;
    out[2] = a ^ b ^ d;
    out[3] = a ^ b ^ c;
}

// @func 0x009ac8c0
// No recorded callers.
uint32_t sub_09ac8c0(const void *buf, int32_t len)
{
    Unk_Key16 state;
    sub_09ac870(state.w);
    sub_09ace20(state.w, buf, len);
    return state.w[0] + state.w[1] + state.w[2] + state.w[3];
}

// @func 0x009ac920
// No recorded callers.
void sub_09ac920(const uint32_t *key, uint32_t *state)
{
    *(Unk_Key16 *)state = *(const Unk_Key16 *)key;
    sub_09acbb0(state, state, 16);
}

// @func 0x009ac940
void sub_09ac940(const uint32_t *key, uint32_t seq, uint32_t *state)
{
    *(Unk_Key16 *)state = *(const Unk_Key16 *)key;
    uint32_t s = seq;
    sub_09ace20(state, &s, 4);
    sub_09acbb0(state, state, 16);
}
