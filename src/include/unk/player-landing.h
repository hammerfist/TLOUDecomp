// TU 570. Landing choices registered through sub_059d400.
// Tables below refer to their headers, address points start 16 bytes later.
#pragma once
#include "unk/player-jump-base.h"
#include "unk/player-jump.h"

extern void* vt_014c1cc8[];
struct Unk_LandingProbe
{
    void** table;
    uint8_t pad_08[8];
    Unk_FeatureEdgeRef edge;
    uint8_t pad_28[8];
    Unk_Vec4 normal;
    BoundFrame frame;
    bool valid;
    uint8_t pad_a1[15];

    // The base table is in place while the members are built, then the probe's own [V 0x593f39, 0x593f86].
    explicit Unk_LandingProbe(void** v) : table(vt_014c1cc8 + 2), edge(NULL, NULL) { table = v; }
};
static_assert(offsetof(Unk_LandingProbe, frame) == 0x40, "probe frame");
static_assert(sizeof(Unk_LandingProbe) == 0xb0, "probe size");

struct Unk_Landing
{
    void** table;
    uint32_t kind, pad_0c;
    const char* name;
    bool enabled;
    uint8_t pad_19[7];

    // Q14: assigned in the original's store order: name, flag, kind, table last [V 0x593d8c].
    Unk_Landing(void** v, uint32_t k, const char* n) { name = n; enabled = true; kind = k; table = v; }
};
struct Unk_LandingEdge : Unk_Landing
{
    Unk_LandingProbe test;
    Unk_LandingEdge(void** v, uint32_t k, const char* n, void** probe)
        : Unk_Landing(v, k, n), test(probe) {}
};
struct Unk_LandingChest : Unk_Landing
{
    Unk_LandingProbe* selected;
    uint8_t pad_28[8];
    Unk_LandingProbe test;
    bool m_e0;
    uint8_t pad_e1[15];

    Unk_LandingChest(void** v, void** probe) : Unk_Landing(v, 5, "ChestLanding"), test(probe)
    {
        selected = NULL;
    }
};
static_assert(sizeof(Unk_LandingEdge) == 0xd0, "knee / waist size");
static_assert(sizeof(Unk_LandingChest) == 0xf0, "chest size");
extern void *vt_014c1b78[], *vt_014c1bf0[], *vt_014c1c68[], *vt_014c1d28[], *vt_014c1da0[];
extern void *vt_014c1e00[], *vt_014c1e78[], *vt_014c1ed8[];
void* operator new(size_t);
void* operator new(size_t, void*);

bool sub_044c7a0(const Unk_FeatureEdgeRef* edge);
bool sub_044cee0(const Unk_FeatureEdgeRef* edge);
float sub_06e50f0(const Unk_FeatureEdgeRef* edge, float scale);

// Shared jump and melee rating records.
#include "unk/player-melee-action.h"
