// libSceNpTrophy imports used by trophymanager.cpp (TU 23, t1ps4/src/game/).
// NOT an original header (project-written; no Sony headers).  Owner: o55-gmisc-2.
// Names nid-hash verified (nid_names: sceNpTrophyDestroyHandle GNcF4oidY0Y,
// sceNpTrophyDestroyContext E1Wrwd07Lr8, sceNpTrophyGetTrophyUnlockState LHuSmO3SLd8).
// Prototypes INFERRED from the call sites: context / handle are dwords (+0x50 / +0x4c of the
// trophy manager), the flag array is 16 bytes on the stack and tested with bt [V 0x31c3c..0x31c92].
#pragma once

#include <stdint.h>

struct Unk_NpTrophyFlagArray
{
    uint32_t m_bits[4];   // 128 flags, bit (i & 31) of word i >> 5 [V]
};

extern "C" {
int sceNpTrophyDestroyHandle(int32_t handle);
int sceNpTrophyDestroyContext(int32_t context);
int sceNpTrophyGetTrophyUnlockState(int32_t context, int32_t handle, Unk_NpTrophyFlagArray *flags,
                                    uint32_t *count);
}
