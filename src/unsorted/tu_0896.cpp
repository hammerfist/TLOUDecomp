// TU 896. Module gamelib/gameplay/nav inferred from adjacent TUs and call targets.

// Reconstruction by player8.
#include "unk/player-tu0896-extra.h"

using namespace NavPackDetail;

// @func 0x000898590
void sub_0898590(Unk_Vec4* out, const float* angles, U32 kind)
{
    float left = 0, right = 0, pitch = 0, center = 0;
    switch (kind) {
    case 0:
    case 2:
        left = angles[0];
        right = angles[1];
        center = (left+right)*.5f;
        pitch = angles[kind==0 ? 2 : 3];
        break;
    case 1:
    case 3:
        left = -angles[1];
        right = -angles[0];
        center = (left+right)*.5f;
        pitch = angles[kind==1 ? 2 : 3];
        break;
    case 4:
        left = angles[0];
        right = -left;
        pitch = angles[3];
        break;
    }
    constexpr float radians = .01745329252f;
    auto direction = [](__m128 axis, float angle) {
        float half = angle*.5f;
        auto xyz = axis*_mm_set1_ps(sinf(half));
        auto q = _mm_blend_ps(xyz,_mm_set1_ps(cosf(half)),8);
        q *= UnkV_RsqrtNR(UnkV_Dot4(q,q));
        // The forward column stores a copy of Y in its fourth lane.
        auto x=UnkV_Splat0(q), y=UnkV_Splat1(q), z=UnkV_Splat2(q), w=UnkV_Splat3(q);
        auto xz = _mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y));
        auto v = _mm_unpackhi_ps(xz,y*z-w*x);
        return v+v+_mm_setr_ps(0,0,1,0);
    };
    auto yaw = _mm_setr_ps(0,1,0,0);
    auto tilt = _mm_setr_ps(1,0,0,0);
    out[2] = direction(yaw,(right-90)*radians);
    out[3] = direction(yaw,(90+left)*radians);
    out[0] = direction(tilt,(90-pitch)*radians);
    out[1] = direction(tilt,(-90-angles[4])*radians);
    out[4] = direction(yaw,center*radians);
}

// @func 0x000898bc0
void sub_0898bc0(const Unk_CoverActionPack* pack, Unk_Vec4* out, const float* angles)
{
    sub_0898590(out,angles,pack->m_kind);
}

// @func 0x000898be0
Unk_Vec4 sub_0898be0(const Unk_ActionPack* pack)
{
    return forward(const_cast<BoundFrame&>(pack->m_frame).GetLocatorWs().m_rot.m);
}

// @func 0x000898c70
Unk_Vec4 sub_0898c70(const Unk_CoverActionPack* pack)
{
    auto loc = const_cast<BoundFrame&>(pack->m_frame).GetLocatorWs();
    float y = .8f*pack->field_c0;
    auto offset = UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,y,-1,y));
    auto pos = _mm_add_ps(loc.m_pos.m,offset);
    if (pack->m_kind>3) return pos;
    return _mm_add_ps(pos,mul(sub_0898e60(pack).m,.5f));
}

// @func 0x000898e60
Unk_Vec4 sub_0898e60(const Unk_ActionPack* pack)
{
    auto kind = static_cast<const Unk_CoverActionPack*>(pack)->m_kind;
    if (kind>3) return _mm_setzero_ps();
    auto loc = const_cast<BoundFrame&>(pack->m_frame).GetLocatorWs();
    auto axis = right(loc.m_rot.m);
    return kind&1 ? axis : neg(axis);
}

// @func 0x000898fa0
Unk_Vec4 sub_0898fa0(const Unk_CoverActionPack* pack)
{
    float x = pack->m_kind>3 ? 0 : (pack->m_kind&1 ? .25f : -.25f);
    return _mm_set_ss(x);
}

// @func 0x000898fe0
Unk_Vec4 sub_0898fe0(const Unk_CoverActionPack* pack)
{
    const auto& loc = pack->m_frame.m_loc;
    int kind = pack->m_kind;
    float sign = (kind|2)==2 ? 1.f : (kind|2)==3 ? -1.f : 0;
    const auto q = loc.m_rot.m;
    const auto x = _mm_shuffle_ps(q,q,0);
    const auto y = _mm_shuffle_ps(q,q,0x55);
    const auto z = _mm_shuffle_ps(q,q,0xaa);
    const auto w = _mm_shuffle_ps(q,q,0xff);
    // The original unpack duplicates the Y component into W.
    auto axis = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_setzero_ps()-(y*y+z*z),x*z-w*y),x*y+w*z);
    axis = (axis+axis)+_mm_set_ss(1.f);
    auto pos = mul(mul(axis,sign),.25f)+loc.m_pos.m;
    const float height = kind>1 ? 1.1f : 1.5f;
    return _mm_add_ps(_mm_setr_ps(0,height,0,height),pos);
}
