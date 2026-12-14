// TU 1132, ndlib/anim/ik. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a16170 sym=_ZL11sub_0a16170PcmPKcz


// @func 0x00a16230 sym=_ZL11sub_0a16230PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a16170, sub_0a16230)

#include "unk/anim-layer.h"
#include "unk/msg.h"

struct Unk_IkSolveResult { uint32_t stopped,steps; float error; };
Unk_IkSolveResult sub_0a0e740(void*,void*);
namespace {
struct Goal {
    uint32_t key;
    Unk_Vec4 a,b;
    uint64_t value;
};
struct Solver {
    uint64_t header[3];
    Goal goals[16];
    uint8_t settings[32];
};
}

// @func 0x00a16350
Unk_AnimPluginStatus sub_0a16350(const void* cmd,void* root48,const Unk_AnimPluginRootSub30* group)
{
    auto* p = (const uint8_t*)cmd;
    ScopedTempAllocator temp("",0,"");
    auto* chain = *(Unk_JointChainBase* const*)(p+8);
    auto* joints = (Unk_AnimJointXform*)root48;
    auto& count = *(const uint16_t*)(group->pad_02+8);
    sub_0a17910(chain,joints,group->m_00,count,*(const float*)(p+0x468));
    Solver solver = *(const Solver*)(p+0x20);
    sub_0a0e740(&solver,nullptr);
    sub_0a17c00(chain,joints,group->m_00,count,true,*(const float*)(p+0x464));
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
