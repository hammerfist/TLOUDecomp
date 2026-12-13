// TU 876. Module gamelib/gameplay/ai/agent inferred from adjacent TUs and call targets.

// Reconstruction by player8.
#include "unk/player-tu0876-extra.h"
#include <string.h>

#include "unk/player-nav-map.h"
bool sub_0bf6b30(const Unk_Bitmap2d*, const Unk_Vec4&, const Unk_Vec4&, Unk_Vec4*);

static __m128 MapUnit(__m128 v)
{
    auto n = UnkV_Dot3(v,v);
    return n[0] > 1e-30f ? _mm_mul_ps(v,UnkV_RsqrtNR(n)) : _mm_setzero_ps();
}
static __m128 MapLength(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v,v));
}

// @func 0x000873d30
bool sub_0873d30(Unk_Vec4* out, NavMap* map, void* bits, const Unk_Vec4* from, const Unk_Vec4* to, const Unk_Vec4* limit)
{
    auto grid = static_cast<Unk_Bitmap2d*>(bits);
    auto local = [map](__m128 v) {
        return _mm_mul_ps(_mm_sub_ps(v,map->m_origin.m),_mm_set1_ps(map->m_invCellSize));
    };
    auto world = [map](__m128 v) {
        return _mm_add_ps(_mm_mul_ps(v,_mm_set1_ps(map->m_cellSize)),map->m_origin.m);
    };
    auto flat = [](__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),10); };
    auto start = local(from->m);
    __m128 point;
    bool changed;
    if (sub_0bf3250(grid,reinterpret_cast<float*>(&start))) {
        Unk_Vec4 freeCell;
        auto mapGrid = reinterpret_cast<Unk_Bitmap2d*>(map->pad_0000+0xe20);
        if (sub_0bf6b30(mapGrid,local(to->m),_mm_set1_ps(8.f/map->m_cellSize),&freeCell)) {
            point = world(freeCell.m);
            auto delta = flat(_mm_sub_ps(point,to->m));
            if (_mm_movemask_ps(_mm_cmple_ps(MapLength(delta),limit->m))!=15) {
                auto dir = MapUnit(flat(_mm_sub_ps(point,from->m)));
                point = _mm_add_ps(from->m,_mm_mul_ps(limit->m,dir));
            }
        } else point = from->m;
        changed = (_mm_movemask_ps(_mm_cmpeq_ps(point,to->m)) & 7) != 7;
    } else {
        alignas(16) Unk_Bitmap2dRay ray;
        auto target = local(to->m);
        __m128 d = _mm_sub_ps(target,start);
        __m128 hit;
        for (int pass=0; pass<2; ++pass) {
            _mm_store_ps(ray.origin,start);
            _mm_store_ps(ray.dir,d);
            sub_0bf34e0(grid,&ray,false);
            hit = _mm_load_ps(ray.hitPos);
            int kind = ray.result & 127;
            if (kind==2 || kind==4) {
                Unk_Vec4 q;
                if (sub_0bf6b30(grid,hit,_mm_set1_ps(1.f),&q)) hit = q.m;
            }
            if (kind!=2) break;
            start = hit;
            auto normal = _mm_load_ps(ray.hitNormal);
            d = _mm_sub_ps(target,hit);
            d = _mm_sub_ps(d,_mm_mul_ps(normal,UnkV_Dot3(d,normal)));
        }
        changed = MapLength(flat(_mm_sub_ps(target,hit)))[0] > 0.001f;
        point = world(hit);
    }
    out->m = _mm_blend_ps(point,to->m,2);
    return changed;
}

// @func 0x000874130
Unk_Vec4 sub_0874130(Character* character, Unk_NavMesh* mesh, Unk_NavPoly* poly, const Unk_Vec4* point, float limit)
{
    if (!character || !mesh) return *point;
    float radius = sub_0870f40(character,true);
    auto q = character->m_boundFrame.m_loc.m_rot.m;
    auto forward = UnkQ_Rotate(q,_mm_setr_ps(0,0,radius,0));
    auto right = UnkQ_Rotate(q,_mm_setr_ps(radius,0,0,0));
    __m128 offsets[] = {forward,_mm_sub_ps(_mm_setzero_ps(),right),
                       _mm_sub_ps(_mm_setzero_ps(),forward),right};
    __m128 adjust = _mm_setzero_ps();
    Unk_NavMeshMove probe;
    probe.m_start = *point;
    probe.m_pStartPoly = poly;
    for (auto offset : offsets) {
        probe.m_move = offset;
        sub_089d550(mesh,&probe);
        if (probe.m_hit) {
            auto dist = MapLength(_mm_sub_ps(point->m,probe.m_end.m));
            float overlap = radius-dist[0];
            adjust = _mm_sub_ps(adjust,_mm_mul_ps(MapUnit(probe.m_move.m),_mm_set1_ps(overlap)));
        }
    }
    auto amount = _mm_min_ps(MapLength(adjust),_mm_set1_ps(limit));
    return _mm_add_ps(point->m,_mm_mul_ps(amount,MapUnit(adjust)));
}
