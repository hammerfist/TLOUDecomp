// Reconstructed interface for TUs 578, 594 and 597. NOT an original header.
// Owner player10. [V] Layouts at 0x5b3ce0, 0x5fbf40 and 0x5fc390. [I] Field roles.
#pragma once
#include "unk/process.h"
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"

struct Unk_PackResult594
{
    BoundFrame frame;
    Locator location;
    RigidBodyHandle handle;
    Process* owner;
    const void* pack;
    Unk_PackResult594() : owner(nullptr), pack(nullptr) {}
};
static_assert(sizeof(Unk_PackResult594) == 0xa0, "pack stride");

namespace player_pack {
struct Segment {
    Unk_Vec4 center, a, b;
    RigidBodyHandle handle;
};
struct Edge : Segment {
    uint32_t count;
    uint8_t pad44[12];
    struct Entry {
        Unk_Vec4 offset;
        const uint8_t* record;
        uint64_t pad18;
    } entries[4];
};
struct Inputs {
    Unk_Vec4 center;
    uint32_t count;
    uint8_t pad14[12];
    Edge edges[48];
    uint32_t numPoints;
    uint8_t pad2724[12];
    Locator points[64];
    uint32_t ids[64];
};
struct Results {
    uint32_t field00, count;
    uint8_t pad08[8];
    Unk_PackResult594 targets[16];
};
static_assert(sizeof(Edge) == 0xd0 && sizeof(Inputs) == 0x3030, "spline table");
static_assert(sizeof(Results) == 0xa10, "results");
}

uint32_t FindMeleeImprovWeaponHints(Unk_Vec4 sphere, Unk_PackResult594* out, uint32_t max);
void sub_05fc390(void* input, void* output);
