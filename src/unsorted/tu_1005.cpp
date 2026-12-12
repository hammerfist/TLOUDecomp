// gamelib/ndphys [I] TU 1005, 0x97c1e0..0x97c724, one function, no path string.
// [V] callback installed at 0x97ac83 in TU 1003. Agent phys8.
#include "unk/ndphys.h"
#include "unk/simd-vec.h"

struct Unk_1005Planes {
    const __m128* planes;
    int32_t count;
};
const Unk_1005Planes* sub_0f44560(const Unk_HkShape*);

namespace {
struct Unk_1005Contact {
    __m128 point, normal;
    uint8_t pad_20[0x10];
    const Unk_HkCdBody* a;
    const Unk_HkCdBody* b;
};

inline float Distance(__m128 v)
{
    __m128 n = _mm_dp_ps(v,v,0x7f);
    __m128 r = _mm_rsqrt_ps(n);
    __m128 factor = _mm_sub_ps(_mm_set1_ps(3),_mm_mul_ps(r,_mm_mul_ps(n,r)));
    r = _mm_mul_ps(_mm_mul_ps(r,_mm_set1_ps(0.5f)),factor);
    return _mm_cvtss_f32(_mm_andnot_ps(_mm_cmple_ps(n,_mm_setzero_ps()),_mm_mul_ps(n,r)));
}

inline __m128 LocalPoint(const Unk_HkCdBody* body, __m128 point)
{
    auto t = (const Unk_HkTransform*)body->m_motion;
    __m128 p = _mm_sub_ps(point,t->m_translation);
    return _mm_or_ps(_mm_or_ps(_mm_dp_ps(p,t->m_col[0],0x71),_mm_dp_ps(p,t->m_col[1],0x72)),
                     _mm_dp_ps(p,t->m_col[2],0x74));
}

inline bool RejectContact(const Unk_1005Contact& hit, const Unk_1003Collector& c)
{
    const auto body = hit.b;
    auto root = (const Unk_HkShape*)body->GetRoot()->m_shape;
    auto leaf = (const Unk_HkShape*)body->m_shape;
    uint64_t data;
    bool inside = false;
    if (root->m_type == 0x11) {
        data = root->field_2e ? root->m_pKeyUserData[sub_0fa5500(root,body->m_shapeKey)]
                              : root->m_userData;
    } else if (root->m_type == 5) {
        data = leaf->m_userData;
        if ((data & 0x40000) && sub_0f44560(root)->count > 0) {
            __m128 local = LocalPoint(body,c.to);
            const __m128* planes = sub_0f44560(root)->planes;
            if (sub_0f44560(root)->count <= 0) return false;
            inside = true;
            for (int32_t i = 0; ; ) {
                float d = planes[i][3] + _mm_cvtss_f32(_mm_dp_ps(planes[i],local,0x7f));
                if (d > c.radius) {
                    inside = false;
                    break;
                }
                if (++i >= sub_0f44560(root)->count) break;
            }
        }
    } else {
        if ((root->m_type == 3 || root->m_type == 4) && (leaf->m_userData & 0x40000)) {
            auto v = (const __m128*)((const uint8_t*)root+0x20);
            if (root->m_type == 4) {
                __m128 local = LocalPoint(body,c.to);
                __m128 axis = _mm_sub_ps(v[1],v[0]);
                __m128 n = _mm_dp_ps(axis,axis,0x7f);
                __m128 r = _mm_rcp_ps(n);
                r = _mm_mul_ps(r,_mm_sub_ps(_mm_set1_ps(2),_mm_mul_ps(n,r)));
                __m128 t = _mm_mul_ps(_mm_dp_ps(axis,_mm_sub_ps(local,v[0]),0x7f),r);
                t = _mm_max_ps(_mm_setzero_ps(),_mm_min_ps(_mm_set1_ps(1),t));
                __m128 closest = _mm_add_ps(v[0],_mm_mul_ps(axis,t));
                float radius;
                __builtin_memcpy(&radius,root->pad_18,4);
                inside = c.radius + radius > Distance(_mm_sub_ps(closest,local));
            }
            // [V] Type 4 also takes the component test at 0x97c390.
            __m128 d = _mm_sub_ps(_mm_sub_ps(UnkV_Abs(LocalPoint(body,c.to)),_mm_set1_ps(c.radius)),v[0]);
            inside |= d[0] < 0 && d[1] < 0 && d[2] < 0;
        }
        data = root->m_userData ? root->m_userData : leaf->m_userData;
    }
    float tolerance;
    __builtin_memcpy(&tolerance,&c.field_40,4);
    return (data & 0x40000) && !inside && Distance(_mm_sub_ps(hit.point,c.to)) > tolerance;
}
}

// @func 0x0097c1e0
void sub_097c1e0(const void* input, Unk_1003Collector* c)
{
    const auto& hit = *(const Unk_1005Contact*)input;
    if (c->field_48 && RejectContact(hit,*c)) return;

    float fraction = hit.normal[3];
    if (c->field_4a) {
        if (fraction > c->fraction) return;
        float limit = fraction > 0.0001f ? fraction : 0.0001f;
        if (c->fraction > limit) {
            c->count = 0;
            c->fraction = limit;
        }
    }

    int32_t count = c->count, capacity = c->capacity, pos = 0;
    __m128 d = _mm_sub_ps(hit.point,c->from);
    float distance2 = _mm_cvtss_f32(_mm_dp_ps(d,d,0x7f));
    for (; pos < count; ++pos) {
        const auto& old = c->hits[pos];
        if (old.normal[3] > fraction) break;
        if (old.normal[3] == fraction) {
            __m128 v = _mm_sub_ps(old.point,c->from);
            if (_mm_cvtss_f32(_mm_dp_ps(v,v,0x7f)) > distance2) break;
        }
    }
    if (pos >= capacity) return;
    for (int32_t j = count < capacity ? count : count-1; j > pos; --j) {
        auto dst = c->hits+j;
        __builtin_memcpy(dst,dst-1,0x3c);
        __builtin_memcpy((uint8_t*)dst+0x40,(uint8_t*)(dst-1)+0x40,4);
    }
    auto& out = c->hits[pos];
    out.point = hit.point;
    out.normal = hit.normal;
    const auto a = hit.a->GetRoot();
    __builtin_memcpy(out.pad_20,&a,8);
    __builtin_memcpy(out.pad_20+8,&hit.a->m_shapeKey,4);
    out.collidable = c->collidable ? c->collidable : (const Unk_HkCollidable*)hit.b->GetRoot();
    out.key = hit.b->m_shapeKey;
    c->count = count < capacity ? count+1 : capacity;
    if (!c->field_4a && (int32_t)c->count == capacity) {
        float last = c->hits[capacity-1].normal[3];
        c->fraction = last > 0.0001f ? last : 0.0001f;
    }
}
