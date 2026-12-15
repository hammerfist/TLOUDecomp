// Original path absent. game/anim from neighbour-interpolation
// TU 321, 0x027d3d0..0x027d93c, 11 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-look-targets.h"

struct Result321 { Unk_Vec4 point; float scale; };

// @func 0x0027d3d0
void sub_027d3d0(Result321* result) {
    result->point.m=_mm_setzero_ps();
    result->scale=5;
}

// @func 0x0027d3e0
void sub_027d3e0(void* p,const Unk_Vec4& pos) {
    at<void**>(p,0)=vt_149b5f8+2;
    at<Unk_Vec4>(p,16)=pos;
}

// @func 0x0027d400
Result321* sub_027d400(Result321* result,void* p) {
    result->scale=5;
    result->point=at<Unk_Vec4>(p,16);
    return result;
}
static Process* resolve321(void* p) {
    auto h=at<Unk_ProcessHandle>(p,8);
    return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
}

// @func 0x0027d420
void sub_027d420(void* p,Process* obj) {
    at<void**>(p,0)=vt_149b610+2;
    auto& h=at<Unk_ProcessHandle>(p,8);
    h.m_pRec=obj->m_pHandle;
    h.m_id=obj->field_8c;
}

// @func 0x0027d4f0
void sub_027d4f0(void* p,Process* obj) {
    at<void**>(p,0)=vt_149b628+2;
    auto& h=at<Unk_ProcessHandle>(p,8);
    h.m_pRec=obj->m_pHandle;
    h.m_id=obj->field_8c;
}

// @func 0x0027d690
void sub_027d690(void* p,Process* obj) {
    at<void**>(p,0)=vt_149b640+2;
    auto& h=at<Unk_ProcessHandle>(p,8);
    h.m_pRec=obj->m_pHandle;
    h.m_id=obj->field_8c;
}

// @func 0x0027d790
void sub_027d790(void* p,Process* obj) {
    at<void**>(p,0)=vt_149b658+2;
    auto& h=at<Unk_ProcessHandle>(p,8);
    h.m_pRec=obj->m_pHandle;
    h.m_id=obj->field_8c;
}

// @func 0x0027d440
Result321* sub_027d440(Result321* result,void* p) {
    if (auto obj=resolve321(p)) {
        result->point=at<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos;
        result->scale=5;
    } else sub_027d3d0(result);
    return result;
}
static __m128 cycleXYZ321(__m128 v) { return _mm_shuffle_ps(v,v,9); }
static __m128 rotate321(__m128 q,__m128 v) {
    __m128 a=cycleXYZ321(v)*q-v*cycleXYZ321(q);
    __m128 b=cycleXYZ321(a);
    __m128 c=cycleXYZ321(cycleXYZ321(b)*q-cycleXYZ321(q*a));
    __m128 d=_mm_shuffle_ps(q,q,255)*b+c;
    return v+(d+d);
}

// @func 0x0027d510
Result321* sub_027d510(Result321* result,void* p) {
    auto obj=resolve321(p);
    if (!obj) {
        sub_027d3d0(result);
        return result;
    }
    Unk_Vec4 local;
    if (auto source=sub_07be6b0(obj)) local=vf<Unk_Vec4>((void*)source,0x768);
    else if (auto character=sub_00ed420(obj)) local=at<Unk_Vec4>(character,0x840);
    else local.m=_mm_setzero_ps();
    auto parent=at<BoundFrame>(obj,0xd0).GetParentSpace();
    __m128 point=parent->m_pos.m+rotate321(_mm_loadu_ps((const float*)&parent->m_rot),local.m);
    auto npc=sub_0095be0(obj);
    result->point.m=point;
    result->scale=npc?sub_00c1270(npc)*5:5;
    return result;
}

// @func 0x0027d6b0
Result321* sub_027d6b0(Result321* result,void* p) {
    if (auto npc=sub_0095be0(resolve321(p))) {
        auto point=sub_086b5d0(npc);
        float scale=sub_00c1270(npc)*10;
        result->point=point;
        result->scale=scale;
    } else sub_027d3d0(result);
    return result;
}

// @func 0x0027d7b0
Result321* sub_027d7b0(Result321* result,void* p) {
    auto npc=sub_0095be0(resolve321(p));
    if (!npc) {
        sub_027d3d0(result);
        return result;
    }
    auto mode=at<const Unk_LookAimStorage>(npc,0xbd0).Get();
    auto aim=const_cast<Unk_LookAimMode*>(mode)->Evaluate((Process*)npc);
    if (at<U8>(&aim,0)) result->point=at<Unk_Vec4>(&aim,16);
    else {
        auto& frame=at<BoundFrame>(npc,0xd0);
        auto pos=frame.GetLocatorWs().m_pos;
        auto rot=frame.GetLocatorWs().m_rot;
        auto q=(float*)&rot;
        float y=2*(q[1]*q[2]-q[3]*q[0]);
        __m128 axis=_mm_setr_ps(2*(q[0]*q[2]+q[3]*q[1]),y,1-2*(q[0]*q[0]+q[1]*q[1]),y);
        result->point.m=pos.m+_mm_set1_ps(100)*axis;
    }
    result->scale=5;
    return result;
}
