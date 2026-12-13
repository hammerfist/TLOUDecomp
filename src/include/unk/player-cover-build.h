#pragma once
// Shared construction sequence inferred from 0x4909c0 and 0x4e1b30.
#include "unk/game-cover.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include "../../shared/corelib/memory/allocator-heap.h"

void sub_077f6b0(const Unk_Vec4* in, Unk_Vec4* out);  // TU 768 Bezier to Catmull-Rom
Unk_CatmullRom* sub_078b8d0(const Unk_CoverList<Unk_Vec4>* points); // TU 769 [I]

static inline float CoverInset(__m128 v, float limit)
{
    float half = UnkV_SafeSqrt(UnkV_Dot3(v, v))[0] * .5f;
    return limit < half ? limit : half;
}

static inline __m128 CoverStep(__m128 v, float inset)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps()) * _mm_set1_ps(inset);
}

template<class Edge, class Wrapper, class Join, class Ends, class Normal>
static void BuildCoverChain(FixedSizeHeap& heap, Unk_CoverList<Edge>& edges,
                            Unk_CoverList<Wrapper>& wrappers, bool closed,
                            Join join, Ends ends, Normal normal, const char* file, int line)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_CoverList<Unk_Vec4> points;
    points.Alloc(4);
    Unk_CoverList<Unk_ProcCoverJoint> joints = {};
    if (edges.m_size) joints.Alloc(edges.m_size);
    AllocatorHeap arena;
    for (uint32_t i = 0; i < edges.m_size; ++i) {
        if (!closed && i + 1 == edges.m_size) break;
        joints.PushBack(join(edges.m_pData + i, edges.m_pData + ((i + 1) % edges.m_size), true));
    }
    auto build = [&](int sourceLine) {
        void* pMem = heap.sub_0c648e0();
        RECON_ASSERT(pMem != NULL, "pMem != NULL", file, "CreateSplinesFromCovers", sourceLine);
        arena.sub_0c7ec20(pMem, heap.field_30);
        PushAllocator((Unk_Allocator*)&arena, "", 0, "");
        return sub_078b8d0(&points);
    };
    for (uint32_t i = 0; i < edges.m_size; ++i) {
        Edge* current = edges.m_pData + i;
        const Unk_Vec4* first = (i || closed) ?
            &joints.m_pData[i ? i - 1 : edges.m_size - 1].m_p[3] : nullptr;
        const Unk_Vec4* last = i < joints.m_size ? &joints.m_pData[i].m_p[0] : nullptr;
        points.m_size = 0;
        ends(current, first, last, points);
        Wrapper w;
        w.m_pSpline = build(line);
        w.field_10 = w.field_20 = normal(current);
        w.m_pEdge0 = w.m_pEdge1 = current;
        wrappers.PushBack(w);
        PopAllocator();
        if (i >= joints.m_size) continue;

        Unk_Vec4 curve[4];
        sub_077f6b0(joints.m_pData[i].m_p, curve);
        points.m_size = 0;
        for (auto& p : curve) points.PushBack(p);
        w.m_pSpline = build(line + 29);
        PopAllocator();
        w.m_pEdge0 = edges.m_pData + i;
        w.m_pEdge1 = edges.m_pData + ((i + 1) % edges.m_size);
        w.field_10 = normal(w.m_pEdge0);
        w.field_20 = normal(w.m_pEdge1);
        wrappers.PushBack(w);
    }
}
