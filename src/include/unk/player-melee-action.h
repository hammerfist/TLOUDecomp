// Reconstructed interface for TUs 588, 589 and 598. NOT an original header.
// Owner player10. [V] at 0x5decb0, 0x601720 and 0x5d27d0. [I] field roles.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"

struct Unk_Request598
{
    Character* player;
    Process* target;
    Character* other;
    bool useOther;
    uint8_t pad_19[7];
    Unk_MeleeProbeResult probe;
    uint64_t field_3c0;
    uint8_t pad_3c8[8];
    Unk_Vec4 dir;
    bool flag;
    uint8_t pad_3e1[7];
    void* extra;
    Unk_Request598() : player(nullptr), target(nullptr), other(nullptr), useOther(false), field_3c0(0),
                       dir(_mm_setzero_ps()), flag(true), extra(nullptr) {}
};
struct Unk_Action598
{
    alignas(16) uint8_t pad_00[0xd0];
    Process* target;
    uint64_t pad_d8;
    uint32_t* record;
    uint8_t pad_e8[0x4d0 - 0xe8];
};
static_assert(offsetof(Unk_Request598, dir) == 0x3d0, "direction");
static_assert(sizeof(Unk_Action598) == 0x4d0, "rated action");
void sub_05e98b0(Unk_Action598*, Unk_Request598*, const void*);
void sub_05dfc70(Unk_Action598*);

// ---- night-a sync-action-controller.cpp ----
// [V] Called by sync-action-controller.cpp (TU 197).  0x5d41a0 / 0x5d5200 are TU 588
// (process-melee-action.cpp); 0x4b9c70 is TU 484 (process-character-sync-new.cpp, class
// file-local there), same prototype as the private copy in process-melee-action.cpp.
class ProcessCharacterSyncNew;
Process* sub_05d41a0(Process* p);
void     sub_05d5200(Process* p, Process* other);
void     sub_04b9c70(ProcessCharacterSyncNew* self, Process* pProcess);
// ---- end night-a sync-action-controller.cpp ----
