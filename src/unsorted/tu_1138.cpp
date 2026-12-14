// TU 1138, ndlib/anim/ik. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1dc70 sym=_ZL11sub_0a1dc70PcmPKcz


// @func 0x00a1dd30 sym=_ZL11sub_0a1dd30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1dc70, sub_0a1dd30)

#include "unk/anim-layer.h"
#include "unk/assert.h"

void sub_0a1da40(void*,const int32_t*,const Unk_AnimJointXform*);
namespace {
struct Chain {
    const int32_t* setup;
    Unk_AnimJointXform local[16];
    Locator world[16];
};
struct Result { bool valid; Locator loc; };
struct Query { void* pad; const void* setup; Result* out; };
struct Params { const Unk_AnimJointXform* joints; const uint64_t* mask; Query* request; };
}

// @func 0x00a1de50
Unk_AnimPluginStatus sub_0a1de50(const void* params)
{
    auto* p = (const Params*)params;
    Unk_AnimPluginStatus result;
    result.m_status = 0x800a0004;
    auto* req = p->request;
    auto* out = req->out;
    out->valid = false;
    if (!p->joints || !req || !req->setup) return result;
    auto* setup = (const int32_t*)((const uint8_t*)req->setup+16);
    for (unsigned j=0; j<(unsigned)setup[0]; ++j)
        if (!(p->mask[j>>6] & (0x8000000000000000ull>>(j&63)))) return result;
    Chain chain;
    sub_0a1da40(&chain,setup,p->joints);
    for (int j=chain.setup[0]-1; j>=0; --j) {
        auto& local = chain.local[j];
        Locator loc(local.m_trans.m,local.m_rot.m);
        if (j != chain.setup[0]-1) {
            auto& parent = chain.world[j+1];
            loc.m_pos = parent.m_pos.m+UnkQ_Rotate(parent.m_rot.m,loc.m_pos.m);
            loc.m_rot = UnkQ_Mul(parent.m_rot.m,loc.m_rot.m);
        }
        chain.world[j] = loc;
    }
    RECON_ASSERT(chain.setup[0]>0,"jointIndex < m_pChainSetup->m_numIndices",
                 ".\\ndlib/anim/ik/ik-chain.h","GetObjectSpaceLocator",0xa9);
    out->valid = true;
    out->loc = chain.world[0];
    result.m_status = 0;
    return result;
}
