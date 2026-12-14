// TU 1142, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1ea60 sym=_ZL11sub_0a1ea60PcmPKcz


// @func 0x00a1eb20 sym=_ZL11sub_0a1eb20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1ea60, sub_0a1eb20)

#include "unk/anim-layer.h"

namespace Anim1142 {
struct Overrides {
    int16_t joint[16];
    uint8_t mask[16];
    Unk_Vec4 translation[16], rotation[16];
    float scale[16];
};
struct Params {
    Unk_AnimJointXform* joints;
    const Overrides* data;
};
}
using namespace Anim1142;

// @func 0x00a1ec40
void sub_0a1ec40(Unk_AnimJointXform* joints, const Overrides* p)
{
    for (int i=0; i!=16; ++i) {
        if (p->joint[i]==-1) continue;
        auto& dst = joints[p->joint[i]];
        unsigned mask = p->mask[i];
        if (mask&1) dst.m_trans = p->translation[i];
        if (mask&2) dst.m_rot = p->rotation[i];
        if (mask&4) dst.m_scale = _mm_set1_ps(p->scale[i]);
    }
}

// @func 0x00a1ecd0
Unk_AnimPluginStatus sub_0a1ecd0(void*,void*,Unk_AnimPluginRoot*,const void* params)
{
    auto* p = (const Params*)params;
    sub_0a1ec40(p->joints,p->data);
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
