// AI behaviour base shared by the reconstructed t1ps4/src/game/ai/behavior TUs
// (behavior-pick-up.cpp; BehaviorTree in src/unsorted/tu_0122.cpp).  Behavior itself is behavior.cpp (TU 131,
// constructor 0x10d9c0, destructor 0x10dcf0), not reconstructed.  Offsets [V], slot roles
// [I] unless noted.
#pragma once

#include <stddef.h>
#include <stdint.h>

typedef uint8_t  U8;
typedef uint32_t U32;

struct Unk_Npc;

// Object passed to vf_28; its slot +0xc0 is called with (arg, 0) by BehaviorTree [V].
class Unk_BehaviorRunner
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual void v60(); virtual void v68(); virtual void v70(); virtual void v78();
    virtual void v80(); virtual void v88(); virtual void v90(); virtual void v98();
    virtual void va0(); virtual void va8(); virtual void vb0(); virtual void vb8();
    virtual void vc0(void* arg, U32 a);   // +0xc0
};

class Behavior
{
public:
    Behavior(U32 typeId);
    virtual ~Behavior();                                    // +0x00 / +0x08
    virtual void vf_10();
    virtual void vf_18();                                   // 0x10dd10
    virtual void vf_20();                                   // 0x10e3c0
    virtual void vf_28(Unk_BehaviorRunner* pRunner, void* arg);   // BehaviorTree: 0x1090c0
    virtual void vf_30();
    virtual void vf_38();                                   // 0x10e290
    virtual void vf_40();                                   // 0x10e570
    virtual void vf_48();
    virtual bool vf_50(Unk_Npc* pNpc);                      // 0x10db70: start
    virtual void vf_58();                                   // 0x10dc20
    virtual void vf_60(Unk_Npc* pNpc);                      // update
    virtual const char* vf_68();                            // name (BehaviorTree: "")
    virtual void vf_70();                                   // 0x10da10
    virtual void vf_78();                                   // 0x10da30

    void sub_010dae0();              // succeed
    void sub_010dd80(U32 a);         // BehaviorTree constructor calls it with 0
    void sub_010dd90(U32 reason);    // fail with a reason id

    U32 m_status : 2;   // +0x08 [V] BehaviorTree sets 1
    U32 m_bits08 : 30;
    U32 pad_0c;
    U32 m_typeId;       // +0x10 [V]
    U8  pad_14[0x24];
};   // size 0x38 [V] (BehaviorTree factory)
