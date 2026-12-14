// TU 1145, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a20640 sym=_ZL11sub_0a20640PcmPKcz


// @func 0x00a20700 sym=_ZL11sub_0a20700PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a20640, sub_0a20700)

#include "unk/anim-layer.h"

Unk_Vec4 sub_0c6e910(const Unk_Vec4&, const Unk_Vec4&, float);

struct Unk_Pose1145 {
    uint8_t pad[0x300];
    Unk_Vec4 target[5];
    float degrees[5];
    uint8_t joint[5];
    uint8_t pad369[3];
    uint32_t count;
};


// @func 0x00a20820
void sub_0a20820(Unk_JointChainBase* chain,const void*,const void* data)
{
    auto* p = (const Unk_Pose1145*)data;
    for (unsigned i=0; i<p->count; ++i) {
        Locator loc = *sub_0a17660(chain,p->joint[i]);
        loc.m_rot = sub_0c6e910(p->target[i],loc.m_rot,p->degrees[i]);
        sub_0a19430(chain,p->joint[i],loc,true);
    }
}
