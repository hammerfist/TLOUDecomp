// TU 564. Delegating jump descriptions, vtable header 0x14bf908.
// Field roles inferred from selection at 0x57edd0 and edge visitation at 0x57f0d0.
#pragma once
#include "unk/player-jumps.h"

struct Unk_14bf908;
struct Unk_JumpProbe564
{
    Unk_Vec4 origin, position;
    uint8_t input[0x28];
    Unk_14bf908* jump;
};
static_assert(offsetof(Unk_JumpProbe564, jump) == 0x48, "probe layout");

struct Unk_JumpChoice564
{
    virtual void vf_00() = 0;
    virtual void vf_08() = 0;
    virtual bool vf_10(Unk_JumpController*, Unk_JumpProbe564*) = 0;
    virtual void vf_18() = 0;
    virtual void vf_20(Unk_JumpController*, float) = 0;
    virtual void vf_28() = 0;
    virtual int32_t vf_30() = 0;
    virtual void vf_38(Unk_FeatureEdgeRef&, Locator&) = 0;
    virtual bool vf_40() = 0;
    virtual void vf_48() = 0;
    virtual void vf_50() = 0;
    virtual bool vf_58() = 0;
};

struct Unk_14bf908 : Unk_PlayerJump
{
    Unk_14bf908(int32_t kind, const char* name);
    Unk_14bf908(int32_t kind, int32_t flags, const char* name);
    ~Unk_14bf908() override;
    void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi) override;
    void vf_40(Unk_JumpController*) override;
    bool vf_48() override;
    bool vf_50() override;
    bool vf_60() override;
    int32_t vf_68() override;
    void GetEdgeData(Unk_FeatureEdgeRef&, Locator&) override;

    Unk_JumpChoice564* choice; // +0x20
};
static_assert(offsetof(Unk_14bf908, choice) == 0x20, "selected jump");

Unk_JumpChoice564* sub_057ece0(Unk_14bf908*, Unk_JumpController*, const Unk_Vec4*, bool);
bool sub_057edd0(Unk_14bf908*, Unk_JumpController*, const Unk_Vec4*, bool, float);

// Common part of the edge-search visitors (+0x08 player index, +0x0c edge collection enabled).
// [V 0x57ecef, 0x57edea] the original stores 'enabled' before the visitor's own vtable pointer,
// so it is set by a base-class constructor.  [I] whether that base has its own virtuals.
struct Unk_JumpVisitorBase564
{
    uint32_t playerIndex;
    bool enabled;

    Unk_JumpVisitorBase564() : enabled(true) {}
};

// Stack visitor at 0x14bfa80. First slot shared with TU 572.
struct Selector564 : Unk_JumpVisitorBase564
{
    virtual float vf_00();
    virtual void visit(Character*, const Unk_Vec4*, const Unk_Vec4*, const void*);
    virtual bool accepts(Unk_JumpChoice564*);

    Unk_JumpController* controller;
    Unk_14bf908* jump;
    bool flag;
    Unk_JumpChoice564* result;

    Selector564(Unk_JumpController* c, Unk_14bf908* j, bool f)
        : controller(c), jump(j), flag(f), result(NULL) {}
};
static_assert(offsetof(Selector564, result) == 0x28, "visitor result");
static_assert(offsetof(Selector564, enabled) == 0x0c, "visitor enabled flag");
