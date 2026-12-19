// TU 905. Module gamelib/gameplay/nav inferred from adjacent TUs and call targets.
// INFERRED: virtual signatures and private field views. See player-nav-packs.h.
#include "unk/player-nav-packs.h"

using namespace NavPackDetail;

// Forward basis column. The unpack sequence also copies Y into the
// fourth lane, which a generic rotation of (0,0,1,0) does not preserve.
static inline __m128 coverForward(__m128 q)
{
    const __m128 x = _mm_shuffle_ps(q,q,0x00);
    const __m128 y = _mm_shuffle_ps(q,q,0x55);
    const __m128 z = _mm_shuffle_ps(q,q,0xaa);
    const __m128 w = _mm_shuffle_ps(q,q,0xff);
    const __m128 dx = x*z + w*y;
    const __m128 dy = y*z - w*x;
    const __m128 dz = _mm_setzero_ps() - (x*x + y*y);
    const __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(dx,dz),dy);
    return (v+v) + _mm_setr_ps(0,0,1,0);
}

// Vertical limits rotate about X. Horizontal limits rotate about Y.
static inline __m128 coverDirection(float radians, bool pitch = false)
{
    const float half = radians*0.5f;
    const __m128 unit = pitch ? _mm_setr_ps(1,0,0,0) : _mm_setr_ps(0,1,0,0);
    const __m128 axis = _mm_set1_ps(sinf(half))*unit;
    const __m128 q = _mm_blend_ps(axis,_mm_set1_ps(cosf(half)),8);
    return coverForward(q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
}

// @func 0x0008a2db0
void sub_08a2db0(NavPackDetail::CoverLimits* out, const float* angles)
{
    const float radians = 0.0174532924f, halfPi = 1.57079637f;
    float a = angles[0]*radians, b = angles[1]*radians;
    out->plane[2].m = coverDirection(-halfPi-a);
    out->plane[3].m = coverDirection(b-halfPi);
    out->plane[4].m = coverDirection(halfPi+a);
    out->plane[5].m = coverDirection(halfPi-b);
    out->plane[0].m = coverDirection(halfPi-angles[2]*radians,true);
    out->plane[1].m = coverDirection(-halfPi-angles[3]*radians,true);
}

// @func 0x0008a3420 sym=_ZN19Unk_CoverActionPackC2ERK10BoundFrameP5LevelRK15Unk_CoverApInfoj
Unk_CoverActionPack::Unk_CoverActionPack(const BoundFrame& frame, Level* level, const Unk_CoverApInfo& info, uint32_t id)
    : Unk_ActionPack(kCoverActionPack, _mm_setr_ps(0,0,-0.3f,0), frame, level, 0),
      field_b8(info.field_00), field_bc(info.field_04), field_c0(info.field_08), m_kind(info.m_kind),
      field_c8(~uint64_t(0)), field_d0(id), field_100(0), field_160(0), field_168(0), field_170(0)
{

}

// @func 0x0008a34d0 sym=_ZN19Unk_CoverActionPackC2ERK10BoundFrameP5LevelRK15Unk_CoverApInfojf
Unk_CoverActionPack::Unk_CoverActionPack(const BoundFrame& frame, Level* level, const Unk_CoverApInfo& info, uint32_t id, float f)
    : Unk_ActionPack(kCoverActionPack, _mm_setr_ps(0,0,-f,0), frame, level, 0),
      field_b8(info.field_00), field_bc(info.field_04), field_c0(info.field_08), m_kind(info.m_kind),
      field_c8(~uint64_t(0)), field_d0(id), field_100(0), field_160(0), field_168(0), field_170(0)
{

}

// @func 0x0008a3590
void sub_08a3590(Unk_CoverActionPack* pack)
{
    pack->field_b8 = 0;
    pack->Unk_ActionPack::vf_18();
}

// @func 0x0008a35a0
Unk_Vec4 sub_08a35a0(const Unk_CoverActionPack* pack)
{
    return sub_0898fa0(pack);
}

// @func 0x0008a35c0
U32 sub_08a35c0(const Unk_CoverActionPack* pack, Unk_Vec4* out, U32 capacity)
{
    if (capacity < 3) return 0;
    U32 kind = pack->m_kind;
    float a = kind == 1 || kind == 3 || kind == 4 ? 0.5f : 0.25f;
    float b = kind == 0 || kind == 2 || kind == 4 ? 0.5f : 0.25f;
    out[0].m = _mm_setr_ps(0,0,-0.85f,0);
    out[1].m = _mm_setr_ps(a,0,0,0);
    out[2].m = _mm_setr_ps(-b,0,0,0);
    return 3;
}

// @func 0x0008a3650
Unk_NavPoly* sub_08a3650(const Unk_ActionPack* pack, const Unk_ApRegisterParams& params, Unk_Vec4* pos, Unk_NavMesh** mesh, Unk_NavPoly** poly)
{
    Unk_FindNavMeshParams query{};
    query.m_pos = sub_0899d50(pack);
    query.m_bindSpawnerId = params.m_bindSpawnerId;
    query.m_yThreshold = params.m_yThreshold;
    if (params.pLevel) sub_0799390(params.pLevel,&query);
    else sub_089a6e0(g_1520860,&query);
    if (!query.m_pPoly) return nullptr;

    auto& loc = query.m_pMesh->m_locator;
    Unk_NavMeshMove move{};
    move.m_start.m = UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(query.m_nearestPos.m,loc.m_pos.m));
    move.m_pStartPoly = query.m_pPoly;
    Unk_Vec4 offsets[3];
    sub_08a35c0(static_cast<const Unk_CoverActionPack*>(pack),offsets,3);
    for (auto& offset : offsets) {
        move.m_move.m = UnkQ_Rotate(pack->m_frame.m_loc.m_rot.m,offset.m);
        sub_089d550(query.m_pMesh,&move);
        if (move.m_hit) break;
    }
    if (pos) *pos = query.m_nearestPos;
    if (mesh) *mesh = query.m_pMesh;
    if (poly) *poly = query.m_pPoly;
    return move.m_hit ? nullptr : query.m_pPoly;
}

// @func 0x0008a3940
bool sub_08a3940(Unk_CoverActionPack* pack, const Unk_ApRegisterParams& params)
{
    auto* poly = sub_08a3650(pack,params,nullptr,nullptr,nullptr);
    if (!poly) return false;
    pack->RegisterSelfToNavPoly(poly);
    sub_08a3bb0(pack,poly);
    if (!pack->field_100) sub_08a3fa0(pack,params.pLevel);
    return true;
}

// @func 0x0008a3bb0
void sub_08a3bb0(Unk_CoverActionPack* pack, Unk_NavPoly* poly)
{
    auto loc = pack->m_frame.m_loc;
    Unk_NavMeshHandle handle{poly->m_meshId};
    Unk_ApSearchParams query{};
    sub_08990b0(&query.m_hMesh,sub_08990d0(&handle));
    query.m_pos = loc.m_pos;
    query.m_radius = 1.1f;
    query.m_yThreshold = 2.f;
    query.field_18 = 1000.f;
    query.field_28 = NavPolyHandle(poly).m_id;
    query.field_30 = at<U32>(sub_08990d0(&query.m_hMesh),0x34);
    query.field_38 = ~0u;
    query.field_3c = 1;
    query.field_44 = 0xffbbbbbb;
    query.m_typeMask = 1u << (pack->m_type & 31);
    Unk_ActionPack* nearby[100];
    auto count = sub_0885ef0(nearby,100,&query);
    Unk_CoverActionPack* best[2]{};
    float distance[2] = {__FLT_MAX__, __FLT_MAX__};
    auto q = loc.m_rot.m;
    for (U32 i = 0; i < count; ++i) {
        auto* other = static_cast<Unk_CoverActionPack*>(nearby[i]);
        if (other == pack) continue;
        auto& next = other->m_frame.m_loc;
        if (dot(forward(q),forward(next.m_rot.m)) < 0.996195f) continue;
        auto delta = UnkQ_InvRotate(q,_mm_sub_ps(next.m_pos.m,loc.m_pos.m));
        float dx = __builtin_fabsf(delta[0]);
        if (__builtin_fabsf(delta[1]) + __builtin_fabsf(delta[2]) >= dx*0.176327f) continue;
        int side = delta[0] < 0;
        if (dx < distance[side]) {
            distance[side] = dx;
            best[side] = other;
        }
    }
    for (int i = 0; i != 2; ++i) {
        auto* next = best[i];
        if (!next || sub_08a68e0(next,1-i)) continue;
        sub_0898520(&at<U32>(pack,0xc8 + 4*i),next);
        sub_0898520(&at<U32>(next,0xcc - 4*i),pack);
    }
}

// @func 0x0008a3fa0
void sub_08a3fa0(Unk_CoverActionPack* pack, Level* level)
{
    if (!sub_08a4a10(pack,level) && !sub_08a5b30(pack,level)) {
        pack->field_100 = 0;
        return;
    }
    pack->field_100 = 1;
    auto loc = pack->m_frame.GetLocatorWs();
    auto local = [&](const Unk_Vec4& v) { return UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(v.m,loc.m_pos.m)); };
    auto a = local(pack->field_e0), b = local(pack->field_f0);
    if (a[0] < b[0]) { auto tmp = b; b = a; a = tmp; }
    auto clamp = [&](__m128 v) {
        v[0] = __builtin_fminf(2.5f,__builtin_fmaxf(v[0],-2.5f));
        return _mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,v));
    };
    pack->field_e0.m = clamp(a);
    pack->field_f0.m = clamp(b);
    sub_08a4560(pack);
}

// @func 0x0008a41c0
void sub_08a41c0(Unk_CoverActionPack* pack)
{
    pack->Unk_ActionPack::vf_50();
    if (pack->field_b4_2) pack->~Unk_CoverActionPack();
}

// @func 0x0008a41f0
bool sub_08a41f0(Unk_Vec4* a, Unk_Vec4* b, const Unk_Vec4* point)
{
    auto dir = _mm_sub_ps(b->m,a->m);
    auto delta = _mm_sub_ps(point->m,a->m);
    float t = dot(delta,dir) / dot(dir,dir);
    auto projection = _mm_sub_ps(point->m,_mm_sub_ps(delta,mul(dir,t)));
    if (t < 0.f) a->m = projection;
    else if (t > 1.f) b->m = projection;
    else return false;
    return true;
}

// @func 0x0008a42a0
bool sub_08a42a0(Level* level, U32 skipId, const Unk_Vec4* pos, const Unk_Vec4* dir, Unk_FeatureCoverRef* out)
{
    ScopedTempAllocator temp("",0,"");
    auto hits = collectCover(level,*pos,0.3f,false);
    bool found = false;
    float threshold = g_152089c;
    for (U32 i = 0; i < hits.m_size; ++i) {
        auto hit = hits.m_pData[i];
        if (!hit.m_pCover || coverId(hit) == U16(skipId)) continue;
        if (dot(sub_00e2590(&hit).m,dir->m) > threshold) {
            *out = hit;
            found = true;
        }
    }
    return found;
}

// @func 0x0008a4530
void sub_08a4530(Unk_CoverActionPack* pack, const Unk_Vec4& a, const Unk_Vec4& b)
{
    pack->field_e0 = a;
    pack->field_f0 = b;
    pack->field_100 = 1;
    sub_08a4560(pack);
}

// @func 0x0008a4560
void sub_08a4560(Unk_CoverActionPack* pack)
{
    CoverHull hull(pack);
    pack->m_frame.GetLocatorWs();
    for (int i = 0; i != 4; ++i) at<Unk_Vec4>(pack,0x110 + i*16) = hull.plane[i];
}

// @func 0x0008a4a10
bool sub_08a4a10(Unk_CoverActionPack* pack, Level* level)
{
    if (!level) return false;
    BoundFrame frame(pack->m_frame);
    auto pos = frame.GetLocatorWs().m_pos;
    auto vertical = up(frame.GetLocatorWs().m_rot.m);
    Unk_Vec4 dir(neg(forward(frame.GetLocatorWs().m_rot.m)));
    auto& a = pack->field_e0;
    auto& b = pack->field_f0;
    a = b = pos;
    ScopedTempAllocator temp("",0,"");
    auto hits = collectCover(level,pos,g_15208a0,true);
    U16 id = 0xffff;
    float best = g_152089c;
    for (U32 i = 0; i < hits.m_size; ++i) {
        auto hit = hits.m_pData[i];
        float align = dot(dir.m,sub_00e2590(&hit).m);
        if (align < g_152089c) continue;
        // The cached-point edge helper operates on the same initial fields and two vertices.
        auto& ref = *reinterpret_cast<Unk_FeatureEdgePoint*>(&hit);
        auto nearest = ref.sub_06ed0d0(pos);
        float score = align / (length(_mm_sub_ps(pos.m,nearest.m)) + __FLT_MIN__);
        if (!(score > best)) continue;
        ref.sub_06ed370(pos);
        a = endpoint(hit,false);
        b = endpoint(hit,true);
        best = score;
        id = coverId(hit);
    }
    if (id == 0xffff) return false;
    Unk_FeatureCoverRef next{};
    for (int i = 0; i != 2; ++i) {
        auto* end = i ? &b : &a;
        if (!sub_08a42a0(level,id,end,&dir,&next)) continue;
        for (int step = 0; step < 200; ++step) {
            auto first = endpoint(next,false);
            bool extended = sub_08a41f0(&a,&b,&first);
            auto last = endpoint(next,true);
            if (!sub_08a41f0(&a,&b,&last) && !extended) break;
            if (!sub_08a42a0(level,coverId(next),end,&dir,&next)) break;
        }
    }
    sub_08a41f0(&a,&b,&pos);
    auto line = _mm_sub_ps(b.m,a.m);
    auto delta = _mm_sub_ps(pos.m,a.m);
    float sq = dot(line,line);
    if (sq >= __FLT_EPSILON__) {
        auto correction = _mm_sub_ps(delta,mul(line,dot(delta,line)/sq));
        if (length(correction) > __FLT_EPSILON__) {
            a.m = _mm_add_ps(a.m,correction);
            b.m = _mm_add_ps(b.m,correction);
        }
    }
    auto height = mul(vertical,pack->field_c0);
    a.m = _mm_add_ps(a.m,height);
    b.m = _mm_add_ps(b.m,height);
    return true;
}

// @func 0x0008a5b30
bool sub_08a5b30(Unk_CoverActionPack* pack, Level* level)
{
    if (!level) return false;
    BoundFrame frame(pack->m_frame);
    auto pos = frame.GetLocatorWs().m_pos;
    Unk_Vec4 vertical(up(frame.GetLocatorWs().m_rot.m));
    auto rotation = frame.GetLocatorWs().m_rot.m;
    auto nextRotation = frame.GetLocatorWs().m_rot.m;
    auto center = _mm_add_ps(pos.m,mul(vertical.m,pack->field_c0));
    Unk_Vec4 sphere(_mm_blend_ps(center,_mm_set1_ps(0.25f),8));
    ScopedTempAllocator temp("",0,"");
    auto list = tempList<const Unk_FeatureEdge*>();
    auto hits = tempList<EdgeHit>();
    bool flag = false;
    int count = at<int>(level,0x2c8);
    for (int i = 0; i < count; ++i) {
        auto* db = at<Unk_FeatureDb*>(level,0x2d0 + i*8);
        if (!db) continue;
        list.m_size = 0;
        Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        float minDot = 0.707f;
        sub_06e9170(db,&list,&sphere,&identity,&vertical,&minDot);
        auto copy = sphere;
        sub_06e3050(&list,nullptr,&hits,&copy,&flag);
    }
    Edge best(nullptr,nullptr);
    auto dir = neg(forward(rotation));
    float score = -__FLT_MAX__;
    for (U32 i = 0; i < hits.m_size; ++i) {
        auto hit = hits.m_pData[i];
        float value = dot(dir,hit.edge.GetWallNormal(vertical).m);
        if (value > score) {
            best.sub_06eba20(hit.edge.m_handle.ToBody(), hit.edge.m_pSrcEdge);
            score = value;
        }
    }
    if (!best.m_pSrcEdge) return false;
    auto& a = pack->field_e0;
    auto& b = pack->field_f0;
    a = best.GetVert0();
    b = best.GetVert1();
    auto adjacent = [](const Edge& edge, int side) {
        auto* body = edge.m_handle.ToBody();
        auto* src = edge.m_pSrcEdge;
        U16 index = side ? src->field_3a : src->field_38;
        Edge next(body, index == 0xffff ? nullptr : src + (int(index) - src->field_3e));
        if (!next.sub_06ecd90(_mm_setr_ps(0,1,0,0), _mm_set1_ps(0.707f))) return Edge(nullptr,nullptr);
        return next;
    };
    auto facing = neg(forward(nextRotation));
    for (int side = 0; side != 2; ++side) {
        auto edge = adjacent(best,side);
        if (!edge.m_pSrcEdge) continue;
        U16 first = edge.m_pSrcEdge->field_3e;
        do {
            if (dot(facing,edge.GetWallNormal(vertical).m) < g_152089c) break;
            auto p0 = edge.GetVert0();
            sub_08a41f0(&a,&b,&p0);
            auto p1 = edge.GetVert1();
            sub_08a41f0(&a,&b,&p1);
            auto next = adjacent(edge,side);
            edge.sub_06eba20(next.m_handle.ToBody(), next.m_pSrcEdge);
        } while (edge.m_pSrcEdge && edge.m_pSrcEdge->field_3e != first);
    }
    return true;
}

// @func 0x0008a68e0
void* sub_08a68e0(Unk_CoverActionPack* pack, U32 index)
{
    return sub_0898540((U32*)((U8*)pack+0xc8)+(U64)index);   // index scaled in 64 bits
}

// @func 0x0008a68f0
void sub_08a68f0(Unk_CoverPlanes* planes, const void* def, U32 kind)
{
    auto* angles = static_cast<const float*>(def);
    float a = angles[0], b = angles[1];
    float left = 0, rightAngle = 0, center = 0;
    switch (kind) {
    case 0: left = a; rightAngle = b; center = (a+b)*0.5f; break;
    case 1: left = -b; rightAngle = -a; center = -(a+b)*0.5f; break;
    case 2: left = -b; rightAngle = b; center = (a+b)*0.5f; break;
    case 3: left = -b; rightAngle = b; center = -(a+b)*0.5f; break;
    case 4: left = -b; rightAngle = b; break;
    }
    const float radians = 0.0174532924f;
    planes->m_planes[2].m = coverDirection((rightAngle-90.f)*radians);
    planes->m_planes[3].m = coverDirection((left+90.f)*radians);
    planes->m_planes[0].m = coverDirection((90.f-angles[2])*radians,true);
    planes->m_planes[1].m = coverDirection((-90.f-angles[3])*radians,true);
    planes->field_40.m = coverDirection(center*radians);
}

// @func 0x0008a6f10
void sub_08a6f10(const Unk_CoverActionPack* pack, Unk_CoverPlanes* planes, const void* def)
{
    sub_08a68f0(planes,def,pack->m_kind);
}

// @func 0x0008a6f30
Unk_Vec4 sub_08a6f30(const Unk_CoverActionPack* pack)
{
    return coverForward(pack->m_frame.m_loc.m_rot.m);
}

// @func 0x0008a6fa0
bool sub_08a6fa0(Unk_CoverActionPack* pack, const NavPackDetail::CoverLimits* limits, const Unk_Vec4* point)
{
    auto loc = pack->m_frame.GetLocatorWs();
    if (pack->m_kind > 4) return false;
    auto local = UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(point->m,loc.m_pos.m));
    auto inside = [&](int i) { return dot(local,limits->plane[i].m) > 0; };
    return inside(0) && inside(1) && inside(pack->m_kind == 1 ? 2 : 3) && inside(pack->m_kind == 0 ? 4 : 5);
}

// @func 0x0008a7240
void sub_08a7240(Unk_CoverActionPack* pack, float value)
{
    at<float>(pack,0xbc) = value;
    pack->field_b8 = frame(GetContextProcess());
}

// @func 0x0008a7270
void sub_08a7270(void*)
{

}

// @func 0x0008a7280
void sub_08a7280(void*)
{

}

// @func 0x0008a7290
void sub_08a7290(void*)
{

}

// @func 0x0008a72a0
void sub_08a72a0(void*)
{

}

// @func 0x0008a72b0
void sub_08a72b0(Unk_CoverActionPack* pack, const U32* delta)
{
    pack->field_170 += *delta;
    pack->field_b8 += *delta;
}

// @func 0x0008a72d0
Unk_Vec4 sub_08a72d0(const Unk_CoverActionPack* pack)
{
    auto& loc = pack->m_frame.m_loc;
    auto q = loc.m_rot.m;
    auto pos = _mm_sub_ps(loc.m_pos.m,mul(sub_08a7490(pack).m,0.3f));
    pos = _mm_add_ps(pos,mul(up(q),pack->field_c0*0.75f));
    return _mm_add_ps(pos,mul(forward(q),-0.25f));
}

// @func 0x0008a7490
Unk_Vec4 sub_08a7490(const Unk_CoverActionPack* pack)
{
    auto q = pack->m_frame.m_loc.m_rot.m;
    switch (pack->m_kind) {
    case 0: case 2: return neg(right(q));
    case 1: case 3: return right(q);
    case 4: return forward(q);
    default: return _mm_setzero_ps();
    }
}

// @func 0x0008a7610
Unk_Vec4 sub_08a7610(const Unk_CoverActionPack* pack)
{
    auto& loc = pack->m_frame.m_loc;
    auto q = loc.m_rot.m;
    auto pos = _mm_sub_ps(loc.m_pos.m,mul(sub_08a7490(pack).m,-0.3f));
    pos = _mm_add_ps(pos,mul(up(q),pack->field_c0+0.35f));
    return _mm_add_ps(pos,mul(forward(q),-0.25f));
}

// @func 0x0008a77d0
Unk_Vec4 sub_08a77d0(const Unk_CoverActionPack* pack)
{
    I32 kind = pack->m_kind;
    float y = kind > 1 ? 0.7f : 1.3f;
    float x = (kind|2) == 2 ? -0.5f : (kind|2) == 3 ? 0.5f : 0.f;
    auto& loc = pack->m_frame.m_loc;
    auto offset = _mm_add_ps(pack->m_offset.m,_mm_setr_ps(x,y,-0.025f,y));
    return _mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,offset));
}

// @func 0x0008a7890
bool sub_08a7890(const Locator* loc, const Unk_FeatureCorner* corner, Unk_CoverApInfo* info, Locator* out)
{
    auto transform = [&](const Unk_Vec3& p) {
        return _mm_add_ps(loc->m_pos.m,UnkQ_Rotate(loc->m_rot.m,xyz(p)));
    };
    auto start = transform(corner->m_vert0), end = transform(corner->m_vert1);
    auto dir = UnkQ_Rotate(loc->m_rot.m,neg(xyz(corner->m_dir18)));
    dir = _mm_blend_ps(dir,_mm_setzero_ps(),2);
    out->m_pos.m = start;
    out->m_rot = sub_0c6e0b0(_mm_mul_ps(dir,UnkV_RsqrtNR(UnkV_Dot3(dir,dir))));
    info->field_08 = end[1] - start[1];
    info->field_00 = info->field_04 = 0;
    bool low = info->field_08 < 1.3f;
    if (corner->m_flags & 8) info->m_kind = low ? 2 : 0;
    else if (corner->m_flags & 16) info->m_kind = low ? 3 : 1;
    else if (corner->m_flags & 32) info->m_kind = 4;
    else return false;
    return true;
}

// @func 0x0008a7b30
Unk_ActionPack* sub_08a7b30(Level* level, const Unk_Corner* src, void* memory)
{
    auto* corner = reinterpret_cast<const Unk_FeatureCorner*>(src);
    auto normal = xyz(corner->m_dir18);
    auto* name = &at<char>(level,0x34);
    char message[128];
    Unk_Vec4 pos(xyz(corner->m_vert0));
    if (length(_mm_blend_ps(normal,_mm_setzero_ps(),2)) < 0.1f) {
        sprintf(message,"feature corner in level %s has bad wall normal (%5.3f %5.3f %5.3f)",
                name,normal[0],normal[1],normal[2]);
        sub_0a76fa0(&pos,level,message,0.f);
        return nullptr;
    }
    Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)), loc;
    Unk_CoverApInfo info;
    if (!sub_08a7890(&identity,corner,&info,&loc)) {
        if (corner->m_flags & 1) {
            sprintf(message,"hand placed feature corner in level %s unable to create cover definition",name);
            sub_0a76fa0(&pos,level,message,0.f);
        }
        return nullptr;
    }
    BoundFrame world(loc,Unk_Binding());
    return new(memory) Unk_CoverActionPack(world,level,info,~0u);
}

// @func 0x0008a8000
U32 sub_08a8000(Unk_CoverActionPack* pack, Unk_CoverActionPack** out, U32 count, float radius)
{
    if (!count) return 0;
    U32 found = 0;
    for (U32 i = 0; i != 2; ++i) {
        auto* current = pack;
        while ((current = static_cast<Unk_CoverActionPack*>(sub_08a68e0(current,i)))) {
            auto pos = current->m_frame.GetLocatorWs().m_pos;
            auto delta = _mm_sub_ps(pos.m,pack->m_frame.GetLocatorWs().m_pos.m);
            // Both stores (0x8a80c2, 0x8a8177) use a preincremented index.
            if (dot(delta,delta) < radius*radius) out[++found] = current;
        }
    }
    return found;
}

// @func 0x0008a81b0
Unk_Vec4 sub_08a81b0(Unk_CoverActionPack* pack, const Unk_Vec4* point)
{
    if (!pack->field_100) return _mm_set1_ps(-1.f);
    CoverHull hull(pack);
    auto delta = unit(_mm_sub_ps(point->m,hull.origin.m));
    float result = -dot(delta,hull.plane[2].m);
    result = __builtin_fmaxf(result,-dot(delta,hull.plane[3].m));
    result = __builtin_fmaxf(result,-dot(delta,hull.plane[0].m));
    result = __builtin_fmaxf(result,-dot(delta,hull.plane[1].m));
    return _mm_set1_ps(result);
}

// @func 0x0008a8740
bool sub_08a8740(Unk_CoverActionPack* pack, Unk_Vec4* a, Unk_Vec4* b)
{
    if (!pack->field_100) {
        a->m = b->m = _mm_setzero_ps();
        return false;
    }
    auto loc = pack->m_frame.GetLocatorWs();
    auto x = [&](const Unk_Vec4& v) {
        return UnkV_Splat0(UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(v.m,loc.m_pos.m)));
    };
    a->m = x(pack->field_e0);
    b->m = x(pack->field_f0);
    if (b->m[0] < a->m[0]) { auto tmp = *b; *b = *a; *a = tmp; }
    return true;
}

// @func 0x0008a8880
bool sub_08a8880(const Unk_CoverActionPack* pack, Unk_Vec4* a, Unk_Vec4* b)
{
    if (pack->field_100) {
        *a = pack->field_e0;
        *b = pack->field_f0;
        return true;
    }
    *a = *b = const_cast<BoundFrame&>(pack->m_frame).GetLocatorWs().m_pos;
    return false;
}

// @func 0x0008a88f0
bool sub_08a88f0(Unk_CoverActionPack* pack, Process* p)
{
    auto* owner = sub_08a8a80(pack);
    if (p && owner && owner != p) return false;
    if (pack->Unk_ActionPack::vf_a0(p)) return true;
    if (pack->m_disabled) return false;
    Unk_BoxedValue result, args[4]{};
    args[0].m_type = 9;
    sub_0becb40(reinterpret_cast<void**>(&args[0]),pack);
    sub_0a71ca0(&result,nullptr,0,0x9810ab7a,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0,
                args,args+1,args+2,args+3);
    return sub_0becf20(reinterpret_cast<BoxedValue*>(&result),false);
}

// @func 0x0008a8a80
Process* sub_08a8a80(Unk_ActionPack* base)
{
    auto* pack = static_cast<Unk_CoverActionPack*>(base);
    auto* rec = reinterpret_cast<Unk_ProcessHandleRec*>(pack->field_160);
    if (!rec || !pack->field_168) return nullptr;
    auto* p = rec->m_pProcess;
    if (!p || p->field_8c != pack->field_168) return nullptr;
    if (g_177157b | g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    return I32(frame(p) - pack->field_170) > 74 ? nullptr : p;
}

// @func 0x0008a8b20
bool sub_08a8b20(Unk_CoverActionPack* pack, Process* p)
{
    // Q14: Bind the record slot before copying the two handle words and reading the frame.
    if (p) {
        auto& record = pack->field_160;
        Unk_ProcessHandle handle{p->m_pHandle, p->field_8c};
        record = reinterpret_cast<U64>(handle.m_pRec);
        pack->field_168 = handle.m_id;
        pack->field_170 = frame(p);
    } else {
        pack->field_160 = 0;
        pack->field_168 = 0;
        pack->field_170 = 0xc0000000;
    }
    return true;
}

// @func 0x0008a8b70
void sub_08a8b70(Unk_CoverActionPack* pack)
{
    pack->Unk_ActionPack::~Unk_ActionPack();
}

// @func 0x0008a8b80
void sub_08a8b80(Unk_CoverActionPack* pack)
{
    pack->Unk_ActionPack::~Unk_ActionPack();
    ::operator delete(pack);
}

// @func 0x0008a8ba0
Unk_Vec4 sub_08a8ba0(const Unk_CoverActionPack* pack)
{
    return sub_0898fe0(pack);
}
