// TU 1140, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1e550 sym=_ZL11sub_0a1e550PcmPKcz


// @func 0x00a1e610 sym=_ZL11sub_0a1e610PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1e550, sub_0a1e610)

#include "unk/anim-layer.h"

struct Unk_WeaponModData;
struct Unk_WeaponIkData;
struct Unk_JointSet;
void SolveWeaponMod(Unk_JointSet*, const Unk_Mat44*, const Unk_WeaponModData*);
void SolveWeaponIk(Unk_JointChainBase*, const void*, const Unk_WeaponIkData*);
void sub_0a1f410(Unk_JointChainBase*,const void*,const void*);
void sub_0a225b0(Unk_JointChainBase*,const void*,const void*);
void sub_0a20820(Unk_JointChainBase*,const void*,const void*);


// @func 0x00a1e730
Unk_AnimPluginStatus sub_0a1e730(void*,void* data,void* parent,uint16_t mode,void* target)
{
    auto* chain = (Unk_JointChainBase*)target;
    switch (mode) {
    case 0: sub_0a1f410(chain,parent,data); break;
    case 2:
        if (*(uint8_t*)data&2) SolveWeaponIk(chain,parent,(Unk_WeaponIkData*)data);
        break;
    case 4: sub_0a225b0(chain,parent,data); break;
    case 5: SolveWeaponMod((Unk_JointSet*)target,(Unk_Mat44*)parent,(Unk_WeaponModData*)data); break;
    case 6: sub_0a20820(chain,parent,data); break;
    }
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
