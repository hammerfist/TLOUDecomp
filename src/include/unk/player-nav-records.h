// Gameplay navigation record layouts [I] from TUs 877 and 906.
#pragma once
#include "unk/nav.h"
#include "unk/simd-vec.h"

struct Unk_NavSettings877 {
    uint8_t bytes[0xc0];
};
void sub_08744b0(Unk_NavSettings877*);
void sub_08745b0(void*);

struct Unk_NavQuad906 {
    uint64_t field_00;
    uint32_t field_08, field_0c;
    Unk_NavMeshHandle mesh;
    uint64_t field_18;
    uint8_t field_20[3], flags[4], field_27;
    struct Point { float x, z; } points[4];
};
static_assert(sizeof(Unk_NavQuad906) == 0x48, "nav quad");
static_assert(__builtin_offsetof(Unk_NavQuad906, points) == 0x28, "nav points");
void sub_08a8bc0(Unk_NavQuad906*, uint32_t, const Unk_NavMesh*);
void sub_08a8c70(Unk_NavQuad906*, uint32_t, const Unk_NavMesh*);
void sub_08a8d20(Unk_NavQuad906*, const Unk_Vec4*);
void sub_08a8d70(Unk_NavQuad906*, const Unk_Mat44*);
void sub_08a8e50(Unk_NavQuad906*);
