// gamelib/ndphys [I] TU 1008, 0x982440..0x982ef0, 5 functions. Agent phys8.
// No path string. [V] Rope2 owns the receiver at +0x120 (0x94a56e) and passes
// it into the AABB cast between 0x94dd93 and 0x94ddd8. Middleware calls external.
#include "unk/ndphys.h"

void sub_0e249e0(__m128* out, const Unk_HkTransform* t, const __m128* v);
void sub_0e212d0(const void*, Unk_HkTransform*);
void sub_09826f0(Unk_1008Receiver*, const Unk_HkShape*, const Unk_HkTransform*,
                 const __m128*, const __m128*, RigidBodyHandle*);

namespace {
template<class T> inline T Read(const void* ptr, unsigned offset)
{
    T result;
    __builtin_memcpy(&result, (const uint8_t*)ptr + offset, sizeof(T));
    return result;
}

inline __m128 Cross(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a,0xc9),_mm_permute_ps(b,0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a,0xd2),_mm_permute_ps(b,0xc9)));
}

inline __m128 Rotate(const __m128* col, __m128 v)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(col[0],_mm_permute_ps(v,0)),
                           _mm_mul_ps(col[1],_mm_permute_ps(v,0x55)));
    return _mm_add_ps(_mm_mul_ps(col[2],_mm_permute_ps(v,0xaa)),xy);
}

// [V 0x9828fd] Convert the extracted rotation back to game-space columns.
inline void Columns(__m128* out, __m128 q)
{
    __m128 twice = _mm_add_ps(q,q);
    __m128 square = _mm_mul_ps(q,twice);
    __m128 yzx = _mm_permute_ps(q,9), zxy = _mm_permute_ps(q,0x12);
    __m128 w = _mm_permute_ps(twice,0xff);
    __m128 diagonal = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1),_mm_permute_ps(square,9)),
                                 _mm_permute_ps(square,0x12));
    __m128 plus = _mm_add_ps(_mm_mul_ps(zxy,twice),_mm_mul_ps(yzx,w));
    __m128 minus = _mm_sub_ps(_mm_mul_ps(yzx,twice),_mm_mul_ps(zxy,w));
    __m128 zero = _mm_setzero_ps();
    plus = _mm_blend_ps(plus,zero,8);
    minus = _mm_blend_ps(minus,zero,8);
    diagonal = _mm_blend_ps(diagonal,zero,8);
    out[0] = _mm_blend_ps(_mm_blend_ps(plus,diagonal,1),minus,4);
    out[1] = _mm_blend_ps(_mm_blend_ps(diagonal,minus,1),plus,4);
    out[2] = _mm_blend_ps(_mm_blend_ps(minus,plus,1),diagonal,4);
}

inline const Unk_HkShapeContainer* Container(const Unk_HkShape* shape)
{
    using Get = const Unk_HkShapeContainer* (*)(const Unk_HkShape*);
    return Read<Get>(Read<void*>(shape,0),0x78)(shape);
}

struct Unk_Keys {
    uint32_t* data;
    int32_t count, capacity;
    uint32_t local[128];
};
}

// @func 0x00982440 sym=_ZN16Unk_1008ReceiverC2Ev
Unk_1008Receiver::Unk_1008Receiver()
{
    rope = nullptr;
    bounds.m_min = _mm_set1_ps(__FLT_MAX__);
    bounds.m_max = _mm_set1_ps(-__FLT_MAX__);
}

// @func 0x00982480
void sub_0982480(Unk_1008Receiver* self, Unk_Rope2* rope, const Unk_HkAabb* bounds)
{
    self->rope = rope;
    _mm_storeu_ps((float*)&self->bounds.m_min, _mm_loadu_ps((const float*)&bounds->m_min));
    _mm_storeu_ps((float*)&self->bounds.m_max, _mm_loadu_ps((const float*)&bounds->m_max));
}

// @func 0x009824a0
void sub_09824a0(Unk_1008Receiver* self)
{
    self->rope = nullptr;
}

// @func 0x009824b0 sym=_ZN16Unk_1008Receiver5vf_00EP15Unk_HkRigidBody
void Unk_1008Receiver::vf_00(Unk_HkRigidBody* entity)
{
    if (!rope) return;
    RigidBody* body = sub_0a6c460(entity);
    if (sub_094f1e0(rope,body)) return;

    const auto shape = (const Unk_HkShape*)entity->m_collidable.m_shape;
    Unk_HkTransform t;
    sub_0e20300(t.m_col,(const __m128*)((const uint8_t*)entity+0x1e0));
    t.m_translation = _mm_sub_ps(entity->field_1c0,Rotate(t.m_col,Read<__m128>(entity,0x1f0)));
    __m128 angular = Read<__m128>(entity,0x240);
    __m128 linear = _mm_add_ps(Cross(angular,_mm_sub_ps(entity->field_1a0,entity->field_1c0)),
                               Read<__m128>(entity,0x230));

    auto& ws = g_16982c0.m_ws;
    Unk_HkTransform world;
    world.m_translation = ws.m_qTrans.m_translation;
    const auto q = &ws.m_qTrans.m_rotation;
    sub_0e20300(world.m_col,q);
    t.sub_0e20990(world,t);
    sub_0e24c70(&linear,q,&linear);
    linear = _mm_add_ps(linear,ws.field_60);
    __m128 offset;
    sub_0e24c70(&offset,q,&t.m_translation);
    linear = _mm_add_ps(Cross(ws.field_70,offset),linear);
    sub_0e24c70(&angular,q,&angular);
    angular = _mm_add_ps(angular,ws.field_70);
    RigidBodyHandle handle;
    sub_0a6dec0(&handle,body);
    sub_09826f0(this,shape,&t,&linear,&angular,&handle);
}

// @func 0x009826f0
void sub_09826f0(Unk_1008Receiver* self, const Unk_HkShape* shape, const Unk_HkTransform* t,
                 const __m128* linear, const __m128* angular, RigidBodyHandle* handle)
{
    // [V] Jump table 0x114e0b0 indexed by type minus three, plus 0 and 0x16 outside.
    switch (shape->m_type) {
    case 0: {
        __m128 sphere = _mm_blend_ps(_mm_set1_ps(Read<float>(shape,0x18)),t->m_translation,7);
        __m128 v = *linear, w = *angular;
        sub_0950e70(self->rope,&sphere,&v,&w,handle);
        break;
    }
    case 3: {
        __m128 extents = Read<__m128>(shape,0x20);
        __m128 q, p = t->m_translation;
        sub_0e22970(&q,t);
        Locator loc(p,q);
        __m128 v = *linear, w = *angular;
        sub_0951290(self->rope,&loc,&extents,&v,&w,handle);
        break;
    }
    case 4: {
        __m128 q, p = t->m_translation;
        sub_0e22970(&q,t);
        __m128 radius = _mm_set1_ps(Read<float>(shape,0x18));
        __m128 a = _mm_add_ps(p,UnkQ_Rotate(q,Read<__m128>(shape,0x20)));
        __m128 b = _mm_add_ps(p,UnkQ_Rotate(q,Read<__m128>(shape,0x30)));
        __m128 one = _mm_set1_ps(1);
        __m128 center = _mm_mul_ps(_mm_add_ps(_mm_blend_ps(a,one,8),_mm_blend_ps(b,one,8)),_mm_set1_ps(0.5f));
        __m128 w = *angular;
        __m128 v = _mm_add_ps(*linear,Cross(w,_mm_sub_ps(center,p)));
        sub_0951e90(self->rope,&a,&b,&radius,&v,&w,handle);
        break;
    }
    case 8: {
        using Count = uint32_t (*)(const Unk_HkShape*);
        uint32_t count = Read<Count>(Read<void*>(shape,0),0xb8)(shape);
        for (uint32_t i = 0; i < count; ++i) {
            if (!self->filter->sub_0a6bb90(*shape,*Container(shape),i)) continue;
            const auto children = Read<void*>(shape,0x28);
            auto child = Read<const Unk_HkShape*>(children,i*0x20);
            sub_09826f0(self,child,t,linear,angular,handle);
        }
        break;
    }
    case 10:
    case 11: {
        Unk_HkTransform child;
        __m128 offset;
        const auto extra = (const uint8_t*)shape + 0x40;
        if (shape->m_type == 10) {
            child = *t;
            sub_0e249e0(&offset,t,(const __m128*)extra);
            child.m_translation = _mm_add_ps(offset,t->m_translation);
        } else {
            sub_0e212d0(extra,&child);
            child.sub_0e20990(*t,child);
            offset = _mm_sub_ps(child.m_translation,t->m_translation);
        }
        __m128 v = _mm_add_ps(Cross(*angular,offset),*linear);
        sub_09826f0(self,Read<const Unk_HkShape*>(shape,0x28),&child,&v,angular,handle);
        break;
    }
    case 0x11:
    case 0x16: {
        __m128 q, p = t->m_translation;
        sub_0e22970(&q,t);
        Unk_Keys keys;
        keys.data = keys.local;
        keys.count = 0;
        keys.capacity = (int32_t)0x80000080;
        Unk_HkAabb bounds = {_mm_sub_ps(self->bounds.m_min,p),_mm_sub_ps(self->bounds.m_max,p)};
        using Query = void (*)(const Unk_HkShape*,const Unk_HkAabb*,Unk_Keys*);
        Read<Query>(Read<void*>(shape,0),0x90)(shape,&bounds,&keys);
        auto container = Container(shape);
        int32_t count = keys.count;
        if (count) {
            __m128 col[3];
            Columns(col,q);
            p = _mm_blend_ps(p,_mm_set1_ps(1),8);
            for (int32_t i = 0; i < count; ++i) {
                uint32_t key = keys.data[i];
                if (!self->filter->sub_0a6bb90(*shape,*Container(shape),key)) continue;
                alignas(16) uint8_t buffer[0x200];
                auto tri = (const Unk_HkTriangleShape*)container->vf_30(key,buffer);
                __m128 a = _mm_add_ps(p,Rotate(col,tri->m_vertices[0]));
                __m128 b = _mm_add_ps(p,Rotate(col,tri->m_vertices[1]));
                __m128 c = _mm_add_ps(p,Rotate(col,tri->m_vertices[2]));
                sub_0952640(self->rope,&a,&b,&c,handle);
            }
        }
        keys.count = 0;
        if (keys.capacity >= 0)
            g_1c06680.m_vptr->vf_28(&g_1c06680,keys.data,keys.capacity*4);
        break;
    }
    }
}
