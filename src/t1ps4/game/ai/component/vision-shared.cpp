// vision-shared.cpp
//
// TU 221 (0x1be920..0x1bf1fa, 3 functions; 3 reconstructed).  Reconstruction by o55-weap-1 and pending2.
// Original path (assert file string of VisionSphereCheck, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/vision-shared.cpp
//
// Sphere tests shared by the NPC vision code: VisionSphereCheck [N assert function name] tests up
// to four spheres of each vision unit against the unit's capsule (sub_01bed50, inlined there) and
// its two cones (sub_01be920) and writes a pair of bit masks per unit.  Layouts in unk/ai-vision.h.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"   // UnkV_HSum3, UnkV_Dot3, UnkV_SafeSqrt, UnkV_AllTrue
#include "unk/ai-vision.h"

#define VISION_SHARED_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/vision-shared.cpp"

// @func 0x001bed50
// Capsule test: the sphere's centre projects onto [0, m_length] along pDir from m_start, and its
// distance to the closest point of the segment is below the sphere radius plus m_radius.
bool sub_01bed50(const Unk_VisionSeg* pSeg, const Unk_Vec4* pDir, const Unk_Vec4* pSphere)
{
    const __m128 c = pSphere->m;
    const __m128 s = pSeg->m_start.m;
    const __m128 d = pDir->m;
    const __m128 t = UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(c, s), d));
    if (0.0f > _mm_cvtss_f32(t))
        return false;
    const __m128 len = _mm_set1_ps(pSeg->m_length);
    const __m128 tv = UnkV_Splat0(t);
    if (UnkV_AllTrue(_mm_cmplt_ps(len, tv)))
        return false;
    const __m128 k = _mm_max_ps(_mm_min_ps(tv, len), _mm_setzero_ps());
    const __m128 p = _mm_sub_ps(_mm_add_ps(s, _mm_mul_ps(k, d)), c);
    const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(p, p));
    const __m128 r = _mm_add_ps(UnkV_Splat3(c), _mm_set1_ps(pSeg->m_radius));
    return UnkV_AllTrue(_mm_cmplt_ps(dist, r));
}

// @func 0x001bee40
// VisionSphereCheck [N]: for each unit (asserted valid), clear its result pair and test its first
// min(m_count, 4) spheres: capsule or cone A sets the sphere's bit in both masks, else cone B sets
// it in m_bitsB.  The cone scale is 1, field_30 with flag 1, times field_34 with flag 2.
void VisionSphereCheck(const Unk_VisionUnits* pUnits, Unk_VisionResult* pOut, bool flag)
{
    const U32 n = pUnits->m_count;
    for (U32 k = 0; k < n; k++) {
        const Unk_VisionUnit* pUnit = &pUnits->m_units[k];
        if (!(pUnit->m_magic == 0xbeefbeef && pUnit->m_count < 5))
            RECON_ASSERT_FAIL("unitHeader.Valid()", VISION_SHARED_FILE, "VisionSphereCheck", "", 0xa4);
        U32 count = pUnit->m_count;
        if (count >= 4)
            count = 4;
        pOut->m_units[k].m_bitsA = 0;
        pOut->m_units[k].m_bitsB = 0;
        for (U64 i = 0; i < count; i++) {
            Unk_Vec4 sphere = pUnit->m_spheres[i];
            float scale = 1.0f;
            const U32 flags = pUnit->m_flags[i];
            if (flags & 1)
                scale = pUnit->field_30;
            if (flags & 2)
                scale *= pUnit->field_34;
            if (sub_01bed50(&pUnit->m_seg, &pUnit->m_dir, &sphere)
                || sub_01be920(pUnit, &sphere, &pUnit->m_coneA, flag, scale)) {
                pOut->m_units[k].m_bitsA |= (U32)(1ull << i);
                pOut->m_units[k].m_bitsB |= (U32)(1ull << i);
            } else if (sub_01be920(pUnit, &sphere, &pUnit->m_coneB, flag, scale)) {
                pOut->m_units[k].m_bitsB |= (U32)(1ull << i);
            }
        }
    }
}


#include "unk/bound-frame.h"
float sub_1085fb0(float,I32,I32);


// @func 0x001be920
bool sub_01be920(const Unk_VisionUnit* u,const Unk_Vec4* sphere,const Unk_VisionCone* c,
                 bool flag,float scale)
{
    auto offset=UnkQ_InvRotate(u->field_10.m,sphere->m-u->field_00.m);
    float z=_mm_cvtss_f32(UnkV_Splat2(offset));
    float t=z/c->field_10;
    t=t>0?t:0;
    if (t>1) t=1;
    constexpr float deg=.01745329252f;
    float yaw=(t*c->field_04+(1-t)*c->field_00)*deg*.5f*scale*.5f;
    float pitch=(t*c->field_0c+(1-t)*c->field_08)*deg*.5f;
    float sy=sub_1085fb0(yaw,0,0);
    float cy=sub_1085fb0(yaw,1,0);
    float distance2=_mm_cvtss_f32(UnkV_Dot3(offset,offset));
    float radius=_mm_cvtss_f32(UnkV_Splat3(sphere->m));
    float sp=sub_1085fb0(pitch,0,0);
    float cp=sub_1085fb0(pitch,1,0);
    if (flag) {
        // Both calls survive, but the result is unused.
        sub_1085fb0(pitch*-.5f,0,0);
        sub_1085fb0(pitch*-.5f,1,0);
    }
    if (distance2>c->field_14*c->field_14) return false;
    if (distance2<radius*radius) return true;
    auto q=_mm_setr_ps(0,sy,0,cy);
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    auto right=UnkQ_Rotate(q,_mm_setr_ps(1,0,0,0));
    auto left=_mm_move_ss(right,_mm_sub_ps(_mm_setzero_ps(),right));
    auto r=_mm_set1_ps(radius);
    auto sq=offset*offset;
    float horizontal=_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq)));
    float limit=(radius+horizontal*sp)*_mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(cp)));
    return z>0 && limit>=_mm_cvtss_f32(UnkV_Abs(UnkV_Splat1(offset))) &&
        UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(offset,right),r)) &&
        UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(offset,left),r));
}
