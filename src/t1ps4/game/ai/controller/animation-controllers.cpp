// t1ps4/src/game/ai/controller/animation-controllers.cpp (TU 195, 0x1906a0..0x190a73, 21 functions).
// Reconstruction by opus55-speech-1.  Path and the names GetScriptController /
// GetScriptControllerSimple from the assert strings.
//
// The NPC's set of animation controllers (vtable 0x1493ea8): a base class from gamelib
// (TU 878, vtable 0x14e5218; destructor 0x874600 frees the array) holds an array of
// controller pointers at +8 and its length at +0x10.  This class adds typed getters for
// fixed slots and the script controllers (type indices 0x18..0x1c, the assert's
// kBeginScriptControllers..kEndScriptControllers).
//
// Class names are INFERRED (from the file name); the slot meanings are UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

#define ANIM_CONTROLLERS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/animation-controllers.cpp"

enum
{
    kBeginScriptControllers = 0x18,   // [V] from the assert text and the range check
    kEndScriptControllers   = 0x1d,
};

// A controller as seen through the array (slot 0x68 is a bool query [I]).
class Unk_AnimCtrl
{
public:
    virtual ~Unk_AnimCtrl();
    virtual void vf_10(); virtual void vf_18(); virtual void vf_20(); virtual void vf_28();
    virtual void vf_30(); virtual void vf_38(); virtual void vf_40(); virtual void vf_48();
    virtual void vf_50(); virtual void vf_58(); virtual void vf_60();
    virtual bool vf_68();
};

// Controllers reached by GetScriptController: the array holds a base at +0x168.
class Unk_ScriptCtrlHead
{
public:
    virtual ~Unk_ScriptCtrlHead();
    uint8_t m_data[0x160];
};
class Unk_ScriptCtrl : public Unk_ScriptCtrlHead, public Unk_AnimCtrl
{
};

// Controllers reached by GetScriptControllerSimple: base at +0xb0.
class Unk_SimpleCtrlHead
{
public:
    virtual ~Unk_SimpleCtrlHead();
    uint8_t m_data[0xa8];
};
class Unk_SimpleScriptCtrl : public Unk_SimpleCtrlHead, public Unk_AnimCtrl
{
};

// gamelib base (TU 878).
class Unk_AnimCtrlSet
{
public:
    virtual ~Unk_AnimCtrlSet();                                       // 0x874600
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0x874800 relocate

    Unk_AnimCtrl** m_ppControllers;   // +0x08 [V]
    uint32_t       m_count;           // +0x10 [V]
};

class Unk_AnimationControllers : public Unk_AnimCtrlSet
{
public:
    virtual ~Unk_AnimationControllers();
    virtual Unk_AnimCtrl* vf_18(uint32_t type);   // the switch below, through vf_58
    virtual Unk_AnimCtrl* vf_20(uint32_t type);   // the same, through vf_50
    virtual Unk_AnimCtrl* vf_28();
    virtual Unk_AnimCtrl* vf_30();
    virtual Unk_AnimCtrl* vf_38();
    virtual Unk_AnimCtrl* vf_40();
    virtual Unk_AnimCtrl* vf_48();
    virtual Unk_AnimCtrl* vf_50();
    virtual Unk_AnimCtrl* vf_58();
    virtual Unk_AnimCtrl* vf_60();
    virtual Unk_AnimCtrl* vf_68();
    virtual Unk_AnimCtrl* vf_70();
    virtual Unk_AnimCtrl* vf_78();

    Unk_ScriptCtrl*       GetScriptController(uint32_t typeIndex);
    Unk_ScriptCtrl*       GetScriptController(uint32_t typeIndex) const;
    Unk_SimpleScriptCtrl* GetScriptControllerSimple(uint32_t typeIndex);
    Unk_SimpleScriptCtrl* GetScriptControllerSimple(uint32_t typeIndex) const;
    bool                  sub_0190940();
};

// Type ids accepted by the vf_18 / vf_20 switch (contiguous values [V]; meaning UNRESOLVED).
enum
{
    kUnkCtrlType0 = 0xac710200u,
    kUnkCtrlType1,
    kUnkCtrlType2,
    kUnkCtrlType3,
    kUnkCtrlType4,
};

// Tuning block constructed inside Npc::Npc (at npc +0xc50; 0x40 bytes [V]).
struct Unk_NpcAnimTuning
{
    Unk_NpcAnimTuning();

    uint32_t field_00[5];   // +0x00 [V] 0
    float    field_14;      // +0x14 [V] 1.0
    float    field_18;      // +0x18 [V] 5.0
    float    field_1c;      // +0x1c [V] 25.0
    uint32_t m_id20;        // +0x20 [V] 0x25866f12 (string id [I])
    uint32_t field_24[5];   // +0x24 [V] 0
    uint32_t m_id38;        // +0x38 [V] 0x11a1ebd6 (string id [I])
    uint32_t field_3c;      // +0x3c [V] 0
};

// @func 0x001906a0
Unk_NpcAnimTuning::Unk_NpcAnimTuning()
{
    __builtin_memset(this, 0, sizeof(*this));
    field_14 = 1.0f;
    field_18 = 5.0f;
    field_1c = 25.0f;
    m_id20   = 0x25866f12;
    m_id38   = 0x11a1ebd6;
}

// @func 0x001906e0 sym=_ZN24Unk_AnimationControllers19GetScriptControllerEj
Unk_ScriptCtrl* Unk_AnimationControllers::GetScriptController(uint32_t typeIndex)
{
    RECON_ASSERT(typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers,
                 "typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers",
                 ANIM_CONTROLLERS_FILE, "GetScriptController", 0x19);
    if (typeIndex == kBeginScriptControllers)
        return static_cast<Unk_ScriptCtrl*>(m_ppControllers[kBeginScriptControllers]);
    return NULL;
}

// @func 0x00190750 sym=_ZNK24Unk_AnimationControllers19GetScriptControllerEj
Unk_ScriptCtrl* Unk_AnimationControllers::GetScriptController(uint32_t typeIndex) const
{
    RECON_ASSERT(typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers,
                 "typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers",
                 ANIM_CONTROLLERS_FILE, "GetScriptController", 0x24);
    if (typeIndex == kBeginScriptControllers)
        return static_cast<Unk_ScriptCtrl*>(m_ppControllers[kBeginScriptControllers]);
    return NULL;
}

// @func 0x001907c0 sym=_ZN24Unk_AnimationControllers25GetScriptControllerSimpleEj
Unk_SimpleScriptCtrl* Unk_AnimationControllers::GetScriptControllerSimple(uint32_t typeIndex)
{
    RECON_ASSERT(typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers,
                 "typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers",
                 ANIM_CONTROLLERS_FILE, "GetScriptControllerSimple", 0x2f);
    if (typeIndex >= kBeginScriptControllers + 1 && typeIndex <= kBeginScriptControllers + 4)
        return static_cast<Unk_SimpleScriptCtrl*>(m_ppControllers[typeIndex]);
    return NULL;
}

// @func 0x00190830 sym=_ZNK24Unk_AnimationControllers25GetScriptControllerSimpleEj
Unk_SimpleScriptCtrl* Unk_AnimationControllers::GetScriptControllerSimple(uint32_t typeIndex) const
{
    RECON_ASSERT(typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers,
                 "typeIndex >= kBeginScriptControllers && typeIndex < kEndScriptControllers",
                 ANIM_CONTROLLERS_FILE, "GetScriptControllerSimple", 0x3a);
    if (typeIndex >= kBeginScriptControllers + 1 && typeIndex <= kBeginScriptControllers + 4)
        return static_cast<Unk_SimpleScriptCtrl*>(m_ppControllers[typeIndex]);
    return NULL;
}

// @func 0x001908a0
Unk_AnimCtrl* Unk_AnimationControllers::vf_20(uint32_t type)
{
    switch (type) {
    case kUnkCtrlType0: return m_ppControllers[1];
    case kUnkCtrlType1: return vf_50();
    case kUnkCtrlType2: return m_ppControllers[6];
    case kUnkCtrlType3: return m_ppControllers[9];
    case kUnkCtrlType4: return m_ppControllers[10];
    }
    return NULL;
}

// @func 0x001908f0
Unk_AnimCtrl* Unk_AnimationControllers::vf_18(uint32_t type)
{
    switch (type) {
    case kUnkCtrlType0: return m_ppControllers[1];
    case kUnkCtrlType1: return vf_58();
    case kUnkCtrlType2: return m_ppControllers[6];
    case kUnkCtrlType3: return m_ppControllers[9];
    case kUnkCtrlType4: return m_ppControllers[10];
    }
    return NULL;
}

// @func 0x00190940
// True when any controller's slot-0x68 query is true (all are asked).  No callers found.
bool Unk_AnimationControllers::sub_0190940()
{
    bool any = false;
    for (uint32_t i = 0; i < m_count; i++) {
        if (Unk_AnimCtrl* pCtrl = m_ppControllers[i])
            any = pCtrl->vf_68() | any;
    }
    return any;
}

// @func 0x001909a0 sym=_ZN24Unk_AnimationControllersD2Ev
Unk_AnimationControllers::~Unk_AnimationControllers()
{
}

// @func 0x001909b0 sym=_ZN24Unk_AnimationControllersD0Ev

// @func 0x001909d0
Unk_AnimCtrl* Unk_AnimationControllers::vf_28()
{
    return NULL;
}

// @func 0x001909e0
Unk_AnimCtrl* Unk_AnimationControllers::vf_30()
{
    return m_ppControllers[0];
}

// @func 0x001909f0
Unk_AnimCtrl* Unk_AnimationControllers::vf_38()
{
    return m_ppControllers[0];
}

// @func 0x00190a00
Unk_AnimCtrl* Unk_AnimationControllers::vf_40()
{
    return m_ppControllers[5];
}

// @func 0x00190a10
Unk_AnimCtrl* Unk_AnimationControllers::vf_48()
{
    return m_ppControllers[5];
}

// @func 0x00190a20
Unk_AnimCtrl* Unk_AnimationControllers::vf_50()
{
    return m_ppControllers[11];
}

// @func 0x00190a30
Unk_AnimCtrl* Unk_AnimationControllers::vf_58()
{
    return m_ppControllers[11];
}

// @func 0x00190a40
Unk_AnimCtrl* Unk_AnimationControllers::vf_60()
{
    return m_ppControllers[2];
}

// @func 0x00190a50
Unk_AnimCtrl* Unk_AnimationControllers::vf_68()
{
    return m_ppControllers[2];
}

// @func 0x00190a60
Unk_AnimCtrl* Unk_AnimationControllers::vf_70()
{
    return NULL;
}

// @func 0x00190a70
Unk_AnimCtrl* Unk_AnimationControllers::vf_78()
{
    return NULL;
}
