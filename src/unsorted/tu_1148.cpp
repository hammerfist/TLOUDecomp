// TU 1148, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a22140 sym=_ZL11sub_0a22140PcmPKcz


// @func 0x00a22200 sym=_ZL11sub_0a22200PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a22140, sub_0a22200)

#include "unk/anim-layer.h"
#include "unk/ndphys.h"

namespace {
struct RetargetCmd {
    const Unk_RetargetSkelInfo* info;
    const void* table;
    const Unk_JointParams* src;
    uint32_t count;
    const void* srcData;
    const void* dstData;
    const Unk_JointParams* defaults;
    Unk_JointParams* dst;
};
}

// @func 0x00a22320
Unk_AnimPluginStatus sub_0a22320(void*,void*,Unk_AnimPluginRoot* root,const void* params)
{
    auto* p = (const RetargetCmd*)params;
    Unk_JointRetargetArgs args = {p->info,p->table,p->srcData,0,p->src,p->dstData,p->defaults,
                                  0,p->dst,0,p->count,root->m_30->m_00,root->m_30->m_10};
    ApplyJointRetargets(&args);
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
