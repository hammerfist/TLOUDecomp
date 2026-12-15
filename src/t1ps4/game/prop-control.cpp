// t1ps4/src/game/prop-control.cpp (TU 90, 0x88510..0x88a1c, 7 functions; 7 reconstructed).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The game's prop control, derived from the gamelib prop control declared in
// gamelib/gameplay/nd-prop-control.h (base destructor 0x7a80d0).  Vtable 0x147d3a0;
// a second vtable 0x1495090 (another derived class) shares slots 2, 4 and 5.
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
struct Unk_PropDef
{
    Locator     m_loc;       // +0x00 [V] copied into the spawn arguments (+0x20)
    const char* field_20;    // +0x20 [V] second name, compared with name ids by sub_07a9710
    U32         m_type;      // +0x28 [V] copied into the entry (+0x18); 1 = ragdoll-ignored kind [I]
    U32         pad_2c;
    const char* m_name;      // +0x30 [V] StringToStringId(m_name, true) compared with name ids
    U8          pad_38[0x14];
    U32         field_4c;    // +0x4c [V] spawn argument +0x5c
    U32         m_attachId;  // +0x50 [V] attach point on the owner; spawn argument +0x58
    U32         field_54;    // +0x54 [V] spawn argument +0x70
    U32         m_animId;
    U32         m_flags;     // +0x5c [V] bit 2: not spawned by sub_07a8840; bit 1: tint (sub_0acf9a0)
    U32         field_60;    // [V 0x7a92c0] type 1, argument +0x78
    U32         pad_64;
    U64         field_68;    // +0x68 [V] spawn argument +0x68
    U32         field_70;    // [V 0x7a92c0] type 1, argument +0x7c
    float       m_blend[2];  // +0x74 [V] passed to NdAttachableObject::sub_07d4ba0
    I32         m_blendA;    // +0x7c [V]
    I32         m_blendB;    // +0x80 [V]
};
struct Unk_PropSpawnArgs;
class Unk_PropControl
{
public:
    virtual ~Unk_PropControl();                            // 0x7a80d0
    virtual uint32_t vf_10(uint32_t value);
    virtual void     vf_18();
    virtual bool     vf_20(uint32_t type);                 // 0x7aa1a0
    virtual Process* vf_28(const Unk_PropDef* pDef, const Unk_PropSpawnArgs* pArgs);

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

    U32 vf_10(U32) override;
    Process* vf_28(const Unk_PropDef*,const Unk_PropSpawnArgs*) override;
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
    return !sub_0ad0560(sub_07e0050(pProp), -1);
}

#include "unk/game-weapon.h"
#include "unk/save.h"
#include "unk/ndlib-util.h"
Process* sub_07d3b10(void*,U32);
Process* sub_07d3b70(void*);
Process* sub_0a6f4d0(Process*);
Process* sub_049c950(Process*);
bool sub_049e590(Process*);
const void* LookupPointer(U32);

// @func 0x00088530
Process* Unk_GamePropControl::vf_28(const Unk_PropDef* def,const Unk_PropSpawnArgs* args)
{
    RECON_ASSERT(def,"pProp","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/prop-control.cpp",
                 "SpawnPropInternal",33);
    Process* result=nullptr;
    if(def->m_type==4) {
        Unk_WeaponSpawnData spawn={};
        spawn.m_10.m[3]=spawn.m_30.m[3]=1;
        spawn.m_65=spawn.m_a2=0xff;
        spawn.m_7c=-1;
        spawn.m_a4[0]=spawn.m_a4[1]=~0u;
        U32 name=StringToStringId(def->m_name,true);
        U32 overrideId=*(const U32*)((const U8*)def+0x48);
        spawn.m_78=overrideId?overrideId:name;
        spawn.m_48=m_ownerId;
        spawn.m_40=(U64)m_pOwnerRec;
        spawn.m_5c=0x19d64d2a;
        if(name!=StringToStringId(def->field_20,true)) spawn.m_50=name;
        spawn.m_58=def->m_attachId;
        result=sub_06be8f0(&spawn);
    } else if(def->m_type==5) result=sub_07d3b70((void*)args);
    else if(def->m_type==7) result=sub_07d3b10((void*)args,0x1e0a6a8d);
    if(!result) return Unk_PropControl::vf_28(def,args);
    if(auto owner=sub_0088740(this)) {
        auto callback=*(void**)((U8*)owner+0x160);
        using Notify=void(*)(void*,Process*,const Unk_PropDef*);
        if(callback) ((Notify)(*(void***)callback)[5])(callback,result,def);
    }
    return result;
}

// @func 0x00088850
U32 Unk_GamePropControl::vf_10(U32 id)
{
    auto owner=sub_0088740(this);
    if(!owner) return id;
    auto player=sub_049c950(sub_0a6f4d0(owner));
    bool first=player && !sub_049e590(player);
    bool second=player && sub_049e590(player);
    auto replace=[&](I32 index,U32 key) {
        if(index<0 || sub_0810ac0().m_value==g_1647ac4.m_value) return;
        struct Names {I32 n; const U32* data;};
        struct Entry {const char* name; U32 id;};
        struct Values {I32 n; const Entry* data;};
        auto table=(const U8*)LookupPointer(key);
        auto names=*(const Names* const*)(table+0x30);
        auto values=*(const Values* const*)(table+0x38);
        for(I32 i=0;i<names->n;i++) {
            if(names->data[i]==id && index<values->n) {
                id=values->data[index].id;
                break;
            }
        }
    };
    if(first || owner->field_30==0xbd6255e7) replace(g_156aad0.m_0c,0x9cb6ad64);
    if(second || owner->field_30==0x179bf7e7 || owner->field_30==0x14b9c02)
        replace(g_156aad0.m_14,0xecf46f98);
    return id;
}

// @func 0x000889f0 sym=_ZN19Unk_GamePropControlD2Ev
Unk_GamePropControl::~Unk_GamePropControl()
{
}

// @func 0x00088a00 sym=_ZN19Unk_GamePropControlD0Ev
