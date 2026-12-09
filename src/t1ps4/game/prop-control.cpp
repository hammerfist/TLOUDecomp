// t1ps4/src/game/prop-control.cpp (TU 90, 0x88510..0x88a1c, 7 functions; 5 reconstructed).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The game's prop control, derived from the gamelib prop control declared in
// gamelib/gameplay/nd-prop-control.h (base destructor 0x7a80d0).  Vtable 0x147d3a0;
// a second vtable 0x1495090 (another derived class) shares slots 2, 4 and 5.
//
// Not reconstructed (UNRESOLVED, notes in the DB): slot 5 0x88530 SpawnPropInternal
// (string-evidence; builds a spawn-info record for prop kinds 4/5/7) and slot 2 0x88850
// (remaps a prop id through two LookupPointer tables 0x9cb6ad64 / 0xecf46f98).
//
// Names with image evidence: Self, pSelf (assert in nd-prop-control.h).  Class names
// are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/process.h"

// Base prop control (shared/src/gamelib/gameplay/nd-prop-control.cpp; same placeholder
// name and the members used here).
class Unk_PropControl
{
public:
    virtual ~Unk_PropControl();                            // 0x7a80d0
    virtual uint32_t vf_10(uint32_t value);
    virtual void     vf_18();
    virtual bool     vf_20(uint32_t type);                 // 0x7aa1a0
    virtual Process* vf_28(const void* pDef, const void* pArgs);

    int32_t  sub_07a96d0(uint32_t type) const;
    Process* sub_07a9990(int32_t index) const;

    uint8_t               pad_08[0x40];
    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x48
    uint32_t              m_ownerId;     // +0x50
};

void* sub_07e0050(Process* pObj);
bool  sub_0ad0560(void* p, int32_t index);

class Unk_GamePropControl : public Unk_PropControl
{
public:
    virtual ~Unk_GamePropControl();
    virtual bool vf_20(uint32_t type);

    bool sub_00887f0();
};

// @func 0x00088510
// Slot 4: types 5 and 7 are always accepted.
bool Unk_GamePropControl::vf_20(uint32_t type)
{
    if ((type | 2) == 7)
        return true;
    return Unk_PropControl::vf_20(type);
}

// @func 0x00088740
// Name: Self [string-evidence: assert function name, expression 'pSelf' (0x77 in
// nd-prop-control.h)].  The owning game object; 16 callers.  Kept as the free function
// nd-prop-control.cpp already declares.
NdGameObject* sub_0088740(const Unk_PropControl* pCtrl)
{
    Process* pSelf = Unk_ProcessFromHandle(pCtrl->m_pOwnerRec, pCtrl->m_ownerId);
    RECON_ASSERT(pSelf, "pSelf", "../../shared/src\\gamelib/gameplay/nd-prop-control.h", "Self", 0x77);
    return (NdGameObject*)pSelf;
}

// @func 0x000887f0
// Callers sub_00a86c0, sub_04690b0.
bool Unk_GamePropControl::sub_00887f0()
{
    int32_t index = sub_07a96d0(9);
    if (index < 0)
        return false;
    Process* pProp = sub_07a9990(index);
    if (!pProp || !sub_07e0050(pProp))
        return false;
    return sub_0ad0560(sub_07e0050(pProp), -1);
}

// @func 0x000889f0 sym=_ZN19Unk_GamePropControlD2Ev
Unk_GamePropControl::~Unk_GamePropControl()
{
}

// @func 0x00088a00 sym=_ZN19Unk_GamePropControlD0Ev
