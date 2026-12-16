// TU 135, 0x0110960..0x0110d33, 26 functions. No source path, between BehaviorCoverReload and BehaviorAllocator.
// Reconstructed by pending3. Unregistered behavior, 31 vtable slots at 0x1481db0.
// [I] Override parameters inferred from dispatch, unused signatures unresolved.
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
class Unk_1481db0 : public Behavior {
public:
    explicit Unk_1481db0(U32);
    ~Unk_1481db0() override;
    const char* vf_68() override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    virtual void vf_80(Unk_Npc*);
    virtual void vf_88(Unk_Npc*);
    virtual bool vf_90(Unk_Npc*);
    virtual void vf_98(Unk_Npc*);
    virtual void vf_a0(Unk_Npc*);
    virtual void vf_a8(Unk_Npc*);
    virtual void vf_b0(Unk_Npc*);
    virtual const char* vf_b8();
    virtual void vf_c0(Unk_Npc*);
    virtual void vf_c8(Unk_Npc*);
    virtual bool vf_d0(Unk_Npc*);
    virtual bool vf_d8(Unk_Npc*);
    virtual bool vf_e0();   // no argument: vf_e8 forwards none (the slot load folds into its tail jump) [V 0x1109a3]
    virtual bool vf_e8(Unk_Npc*);
    virtual Unk_Vec4 vf_f0(Unk_Npc*);
    bool sub_0110ac0(Unk_Npc*);
    void sub_0110c10(U32);
    void sub_0110c20(U32);
    U8 flags : 3;
    U32 index,mode;
};
static_assert(offsetof(Unk_1481db0,index)==0x38,"index");

// @func 0x00110960 sym=_ZN11Unk_1481db0C2Ej
Unk_1481db0::Unk_1481db0(U32 id) : Behavior(id),flags(0),index(0) {}

// @func 0x00110990
const char* Unk_1481db0::vf_68() { return vf_b8(); }

// @func 0x001109a0
bool Unk_1481db0::vf_e8(Unk_Npc*) { return vf_e0(); }

// @func 0x001109b0
Unk_Vec4 Unk_1481db0::vf_f0(Unk_Npc* n)
{
    bool useObject=vf_e8(n);
    auto obj=slot<void*>(n,0x718);
    if (useObject && obj) return slot<Locator>(obj,0x728).m_pos;
    return sub_086bef0((Unk_NavCharacter*)n);
}

// @func 0x00110a20
void Unk_1481db0::vf_50(Unk_Npc* n) { Behavior::vf_50(n); vf_80(n); }

// @func 0x00110a50
void Unk_1481db0::vf_58(Unk_Npc* n) { vf_a0(n); Behavior::vf_58(n); }

// @func 0x00110a80
void Unk_1481db0::vf_60(Unk_Npc* n)
{
    if (!sub_0110ac0(n)) {
        flags|=4;
        vf_90(n);
        flags&=~4;
    }
}

// @func 0x00110ac0
bool Unk_1481db0::sub_0110ac0(Unk_Npc* n)
{
    auto c=slot<void*>(at<void*>(n,0x610),0x40);
    U8 start=flags&3;   // read once: both tests use the same value [V 0x110ae1]
    if (!(start&3)) return false;
    auto nav=(Unk_NavCharacter*)n;
    auto current=sub_08682a0(nav);
    if (!(start&1)) index=current;
    else if (current!=index || slot<bool>(slot<void*>(at<void*>(n,0x610),0x60),0x60)) {
        if (sub_086a2e0(nav)!=index) sub_086a1d0((Character*)n,index,-1);
    } else {
        sub_08684c0(nav,index);
        flags&=~1;
    }
    U32 before=flags;
    U32 active=sub_086a380((Character*)n);
    if (!(before&2)) mode=active;
    else if (active==mode) {
        sub_0874ca0(active,false);
        flags&=~2;
    } else {
        sub_086a330((Process*)n,mode);
        sub_0869fc0((Character*)n,-1.f);
    }
    if (flags&3) {
        if (c && slot<bool>(c,0xb8)) slot<void>(c,0xc0);
        return true;
    }
    sub_08684c0(nav,index);
    sub_0874ca0(mode,false);
    vf_88(n);
    return false;
}

// @func 0x00110c10
void Unk_1481db0::sub_0110c10(U32 v) { flags|=1; index=v; }

// @func 0x00110c20
void Unk_1481db0::sub_0110c20(U32 v) { flags|=2; mode=v; }

// @func 0x00110c30 sym=_ZN11Unk_1481db0D2Ev
Unk_1481db0::~Unk_1481db0() {}

// @func 0x00110c40 sym=_ZN11Unk_1481db0D0Ev
// Compiler-generated deleting destructor

// @func 0x00110c60
void Unk_1481db0::vf_30(Unk_BehaviorRunner*,void*) {}

// @func 0x00110c70
void Unk_1481db0::vf_80(Unk_Npc*) {}

// @func 0x00110c80
void Unk_1481db0::vf_88(Unk_Npc*) {}

// @func 0x00110c90
bool Unk_1481db0::vf_90(Unk_Npc*) { return true; }

// @func 0x00110ca0
void Unk_1481db0::vf_98(Unk_Npc*) {}

// @func 0x00110cb0
void Unk_1481db0::vf_a0(Unk_Npc*) {}

// @func 0x00110cc0
void Unk_1481db0::vf_a8(Unk_Npc*) {}

// @func 0x00110cd0
void Unk_1481db0::vf_b0(Unk_Npc*) {}

// @func 0x00110ce0
const char* Unk_1481db0::vf_b8() { return ""; }

// @func 0x00110cf0
void Unk_1481db0::vf_c0(Unk_Npc*) {}

// @func 0x00110d00
void Unk_1481db0::vf_c8(Unk_Npc*) {}

// @func 0x00110d10
bool Unk_1481db0::vf_d0(Unk_Npc*) { return false; }

// @func 0x00110d20
bool Unk_1481db0::vf_d8(Unk_Npc*) { return false; }

// @func 0x00110d30
bool Unk_1481db0::vf_e0() { return false; }
