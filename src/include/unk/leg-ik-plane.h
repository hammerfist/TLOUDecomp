#pragma once
#include "unk/leg-ik.h"
#include "unk/bound-frame.h"

// TU 986 [I] animated support plane. Local Y axis and signed offset from 0x965070.
struct Unk_965070 {
    Unk_Vec4 normal;
    float offset;

    Unk_965070() : normal(_mm_setr_ps(0, 1, 0, 0)), offset(0) {}
};

// [V] vtable slots +0x18 and +0x20 used by 0x9655c0, result at +0x10 from 0x965850.
struct Unk_14e90b8 {
    virtual ~Unk_14e90b8();
    virtual Unk_965070 vf_10();
    virtual bool vf_18(Unk_AnimStateInstance*, Unk_965070*);
    virtual Unk_965070 vf_20(const Unk_965070&, const Unk_965070&, float, float, float);
};

struct Unk_14e9120 {
    virtual ~Unk_14e9120();
    Unk_965070 value;
};

// [V] snapshot node visitor (see Unk_AnimSnapshotNodeCombiner).
struct Unk_14e90f0 {
    virtual ~Unk_14e90f0();
    virtual Unk_14e9120* vf_10(const Unk_9f99e0_Entry*, const Unk_AnimStateSnapshot*, float);
    virtual Unk_14e9120* vf_18(Unk_14e9120*, Unk_14e9120*, float);
};

Unk_965070 sub_09655c0(Unk_14e90b8*, const Unk_AnimStateLayer*, const Unk_965070&);
