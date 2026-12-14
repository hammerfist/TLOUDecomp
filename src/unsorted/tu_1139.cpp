// TU 1139, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1e0b0 sym=_ZL11sub_0a1e0b0PcmPKcz


// @func 0x00a1e170 sym=_ZL11sub_0a1e170PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1e0b0, sub_0a1e170)

#include "unk/anim-layer.h"

namespace {
struct Params {
    const Unk_Mat44* parent;
    const void* pad;
    const Unk_Mat44* matrices;
    Locator* out;
};
__m128 unitAxis(__m128 v,__m128 fallback)
{
    auto n = UnkV_Dot3(v,v);
    auto dir = _mm_cvtss_f32(n)>1e-30f ? v*UnkV_RsqrtNR(n) : fallback;
    return _mm_blend_ps(dir,_mm_setzero_ps(),8);
}
}

// @func 0x00a1e290
Unk_AnimPluginStatus sub_0a1e290(void*,void*,Unk_AnimPluginRoot* root,const void* params)
{
    auto* p = (const Params*)params;
    uint16_t count = *(uint16_t*)(root->m_30->pad_02+8);
    for (unsigned i=0; i<count; ++i) {
        auto* src = p->matrices[i].row;
        auto* m = p->parent->row;
        auto w = _mm_set_ps(1,0,0,0);
        auto scale = _mm_blend_ps(src[3].m,w,8);
        auto a = src[0].m*scale, b = src[1].m*scale, c = src[2].m*scale;
        auto d = _mm_setzero_ps();
        _MM_TRANSPOSE4_PS(a,b,c,d);
        auto transform = [&](const __m128& v) {
            return UnkV_Splat0(v)*m[0].m + UnkV_Splat1(v)*m[1].m + UnkV_Splat2(v)*m[2].m;
        };
        Unk_Mat44 local;
        local.row[0] = unitAxis(transform(a),_mm_set_ps(0,0,0,1));
        local.row[1] = unitAxis(transform(b),_mm_set_ps(0,0,1,0));
        local.row[2] = unitAxis(transform(c),_mm_set_ps(0,1,0,0));
        local.row[3] = _mm_blend_ps(transform(d)+m[3].m,w,8);
        auto& dest = p->out[root->m_30->m_00+i];
        sub_0cd1060(&dest.m_rot,local);
        dest.m_pos = local.row[3];
    }
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
