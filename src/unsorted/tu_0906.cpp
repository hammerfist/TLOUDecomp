// TU 906, 0x8a8bc0..0x8a8e51, 5 functions. No source path string.
// Between platform-control.cpp and nav-path-node-mgr.cpp.
#include "unk/player-nav-records.h"

namespace {
inline void initQuad(Unk_NavQuad906* q, uint32_t mode, const Unk_NavMesh* mesh)
{
    *q = {};
    q->flags[1] = 1;
    Unk_NavMeshHandle handle;
    sub_08990b0(&handle, mesh);
    q->mesh = handle;
    q->field_08 = 0xffffffff;
    // Unaligned flag word at +0x23. Both jump tables select the same masks.
    uint32_t bits = 0x38000;
    switch (mode) {
    case 0: bits |= 0x600; break;
    case 1: bits |= 0xa00; break;
    case 2: bits |= 0x1200; break;
    case 3: bits |= 0x400; break;
    case 4: bits |= 0x800; break;
    case 5: bits |= 0x1000; break;
    }
    q->flags[1] |= bits >> 8;
    q->flags[2] |= bits >> 16;
}
}

// @func 0x008a8bc0
void sub_08a8bc0(Unk_NavQuad906* q, uint32_t mode, const Unk_NavMesh* mesh)
{
    initQuad(q, mode, mesh);
}

// @func 0x008a8c70
void sub_08a8c70(Unk_NavQuad906* q, uint32_t mode, const Unk_NavMesh* mesh)
{
    initQuad(q, mode, mesh);
}

// @func 0x008a8d20
void sub_08a8d20(Unk_NavQuad906* q, const Unk_Vec4* points)
{
    for (unsigned i = 0; i < 4; ++i)
        q->points[i] = {points[i].m[0], points[i].m[2]};
}

// @func 0x008a8d70
void sub_08a8d70(Unk_NavQuad906* q, const Unk_Mat44* m)
{
    if (q->flags[1] & 2)
        return;
    for (auto& pt : q->points) {
        __m128 v = _mm_mul_ps(_mm_setzero_ps(), m->row[1].m);
        v = _mm_add_ps(v, _mm_mul_ps(m->row[0].m, _mm_set1_ps(pt.x)));
        v = _mm_add_ps(v, _mm_mul_ps(m->row[2].m, _mm_set1_ps(pt.z)));
        v = _mm_add_ps(v, _mm_setr_ps(0,0,0,1));
        pt = {v[0], v[2]};
    }
}

// @func 0x008a8e50
void sub_08a8e50(Unk_NavQuad906*) {} // Single ret.
