// t1ps4/src/game/player/player-lean-helper.cpp (TU 515, 0x4f16c0..0x4f4391, 16 functions).  Initial reconstruction by o55-gply-4.  Path from the assert __FILE__ strings.
//
// Collision probe setup for the player's lean / wall-top / gap / put-down checks.  A probe is
// the 0x90-byte record of the batch cast helpers (Unk_CastProbe90, unk/ndphys.h): start
// ('m_pos' in the asserts), direction ('m_vec') and radius.  Tuning floats come from the
// player-game settings block g_15f5110 (+0x284, +0x29c).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator
#include "unk/game-object.h"   // NdGameObject, sub_07dcc00
#include "unk/anim-layer.h"    // sub_09dcbd0
#include "unk/ndphys.h"        // Unk_CastProbe90
#include "unk/game-player.h"   // g_15f5110

#define PLAYER_LEAN_HELPER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-lean-helper.cpp"

// Lanes x, y, z are finite (w ignored); same test as ik-ground-model.cpp's IsFinite3.
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// @func 0x004f19d0
// Two horizontal probes from the ground position raised by h0 / h1 along upWs, both along
// probeDirWs scaled by g_15f5110 +0x29c, radius 0.1.  Caller 0x564120.
void SetupTwoLeanProbes(Unk_CastProbe90* probe0, Unk_CastProbe90* probe1, const Unk_Vec4& groundPosWs,
                        const Unk_Vec4& probeDirWs, const Unk_Vec4& upWs, float h0, float h1)
{
    RECON_ASSERT(IsFinite3(groundPosWs.m), "IsFinite(groundPosWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x34);
    RECON_ASSERT(IsFinite3(probeDirWs.m), "IsFinite(probeDirWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x35);
    RECON_ASSERT(IsFinite3(upWs.m), "IsFinite(upWs)", PLAYER_LEAN_HELPER_FILE, "SetupTwoLeanProbes", 0x36);

    probe0->m_start.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h0), upWs.m), groundPosWs.m);
    float dist = *(const float*)(g_15f5110 + 0x29c);
    probe0->m_dir.m = _mm_mul_ps(_mm_set1_ps(dist), probeDirWs.m);
    probe0->m_radius = 0.1f;
    probe1->m_start.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h1), upWs.m), groundPosWs.m);
    probe1->m_dir.m = _mm_mul_ps(_mm_set1_ps(dist), probeDirWs.m);
    probe1->m_radius = 0.1f;

    RECON_ASSERT(IsFinite3(probe0->m_start.m), "IsFinite(probe0.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x40);
    RECON_ASSERT(IsFinite3(probe0->m_dir.m), "IsFinite(probe0.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x41);
    RECON_ASSERT(IsFinite3(probe1->m_start.m), "IsFinite(probe1.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x42);
    RECON_ASSERT(IsFinite3(probe1->m_dir.m), "IsFinite(probe1.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupTwoLeanProbes", 0x43);
}

// @func 0x004f1cc0
// One probe from 5 units above the ground position down 3.5 units along upWs, radius 0.1.
// Caller 0x564120.
void SetupWallTopProbes(Unk_CastProbe90* kickProbe, const Unk_Vec4& groundPosWs, const Unk_Vec4& upWs)
{
    RECON_ASSERT(IsFinite3(groundPosWs.m), "IsFinite(groundPosWs)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x49);
    RECON_ASSERT(IsFinite3(upWs.m), "IsFinite(upWs)", PLAYER_LEAN_HELPER_FILE, "SetupWallTopProbes", 0x4a);

    // Q14: Read the up vector once before either probe field is written.
    const __m128 up = upWs.m;
    kickProbe->m_start.m = _mm_add_ps(_mm_mul_ps(up, _mm_set1_ps(5.0f)), groundPosWs.m);
    kickProbe->m_dir.m = _mm_mul_ps(up, _mm_set1_ps(-3.5f));
    kickProbe->m_radius = 0.1f;

    RECON_ASSERT(IsFinite3(kickProbe->m_start.m), "IsFinite(kickProbe.m_pos)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x50);
    RECON_ASSERT(IsFinite3(kickProbe->m_dir.m), "IsFinite(kickProbe.m_vec)", PLAYER_LEAN_HELPER_FILE,
                 "SetupWallTopProbes", 0x51);
}

// @func 0x004f1e60
// Height of a probe's contact above pRef (y of contact - ref, splatted) when the probe hit
// (+0x30 >= 0) a surface whose normal (+0x50) has y > 0.8; zero otherwise.  Caller 0x564120.
Unk_Vec4 sub_04f1e60(const Unk_CastProbe90* pProbe, const Unk_Vec4& ref)
{
    Unk_Vec4 r(_mm_setzero_ps());
    if (pProbe->field_30 >= 0.0f) {
        __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        // Q14: swapped-pair add order of the dot product.
        if (_mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(pProbe->field_50.m, up))) > 0.8f)
            r.m = UnkV_Splat1(_mm_sub_ps(pProbe->field_40.m, ref.m));
    }
    return r;
}

// @func 0x004f3f70
// Locator of animation animId (channel 0xeb87513f, phase 0) placed relative to pApRef, from
// the object's anim control.  Caller MoveToWallPlacement 0x442ac0.
bool sub_04f3f70(NdGameObject* pObj, const Locator* pApRef, U32 animId, Locator* pOut)
{
    return sub_09dcbd0(sub_07dcc00(pObj), animId, pApRef, pOut, false, 0.0f);
}

// @func 0x004f4190
// Empty in this build; callers 0x2cc190 / 0x2cc8a0 pass a probe helper and the name
// "TapFacing" (debug hook [I]).
void sub_04f4190(void* pHelper, const char* name)
{
}

// @func 0x004f4390
// Empty; no caller or table reference (UNRESOLVED how it is reached).
void sub_04f4390()
{
}

// Additional reconstruction by player8.
#include "unk/player-tu0515-more.h"
#include "unk/player-nav-packs.h"
using namespace NavPackDetail;
namespace {
using Vec = Unk_Vec4;
using Probe = Unk_CastProbe90;
inline float leanSetting(int off) { return at<float>(g_15f5110,off); }
inline Unk_CastJob* castJob(Unk_CarryProbe* h) { return reinterpret_cast<Unk_CastJob*>(h->m_job); }
inline Probe* collect(Unk_CarryProbe* h)
{
    sub_092a5c0(castJob(h),static_cast<Probe*>(h->m_pResults),h->m_count);
    return static_cast<Probe*>(h->m_pResults);
}
inline void kick(Unk_CarryProbe* h)
{
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = h->field_e4 ? 0x10001a : 2;
    if (h->field_e5) filter.m_layers |= 0xc0;
    sub_0929d40("",0,"");
    sub_092a4f0(castJob(h),static_cast<Probe*>(h->m_pProbes),h->m_count,&filter,0,1);
}
inline __m128 arc(int i, int count, float span)
{
    float angle = i*(6.28318548f/count);
    return mul(_mm_setr_ps(cosf(angle),0,sinf(angle),0),.5f*(span+.5f));
}
}

// @func 0x0004f16c0
void AdjustLeanApPosForPlankLength(NdGameObject* obj, const Unk_Vec4& plank, const Unk_Vec4& pos, Unk_Vec4* outWallPosWs, const Unk_Vec4& rot, const Unk_Vec4& height)
{
    RECON_ASSERT(outWallPosWs,"outWallPosWs",PLAYER_LEAN_HELPER_FILE,"AdjustLeanApPosForPlankLength",0x12);
    Locator base(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1)), loc;
    if (!sub_09dcbd0(sub_07dcc00(obj),0xc21f9393,&base,&loc,false,0.f)) {
        if (UnkV_AllTrue(_mm_cmplt_ps(height.m,plank.m)))
            outWallPosWs->m = _mm_add_ps(pos.m,_mm_mul_ps(mul(plank.m,-.03f),forward(rot.m)));
        return;
    }
    auto axis = up(loc.m_rot.m);
    auto len = plank.m;
    auto vertical = UnkV_Splat1(axis);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1),height.m)) &&
        UnkV_AllTrue(_mm_cmplt_ps(height.m,_mm_mul_ps(len,vertical))) && vertical[0]>.5f)
        len = _mm_mul_ps(height.m,UnkV_RecipNR(vertical));
    auto distance = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(leanSetting(0x298)),len),UnkV_Splat2(axis));
    outWallPosWs->m = _mm_add_ps(pos.m,_mm_mul_ps(distance,forward(rot.m)));
}

// @func 0x0004f1ec0
void SetupGapDetectionProbes(Unk_CarryProbe* h, const Unk_Vec4* pos, const Unk_Vec4* dir, float span)
{
    auto* probes = static_cast<Probe*>(h->m_pProbes);
    for (int i=0; i<h->m_count; ++i) {
        auto& p = probes[i];
        float offset = leanSetting(0x284)+float(i)/h->m_count*(span+.6f);
        p.m_start.m = _mm_add_ps(_mm_add_ps(pos->m,_mm_setr_ps(0,1.8f,0,0)),mul(dir->m,offset));
        p.m_dir.m = _mm_setr_ps(0,-2.5f,0,0);
        p.m_radius = .3f;
        RECON_ASSERT(IsFinite3(p.m_start.m),"IsFinite(kickProbe.m_pos)",PLAYER_LEAN_HELPER_FILE,"SetupGapDetectionProbes",0x70);
        RECON_ASSERT(IsFinite3(p.m_dir.m),"IsFinite(kickProbe.m_vec)",PLAYER_LEAN_HELPER_FILE,"SetupGapDetectionProbes",0x71);
    }
    kick(h);
}

// @func 0x0004f20d0
void sub_04f20d0(const Locator* base, Locator* near, Locator* far, float span)
{
    // Rotate each local offset at its own length, before adding the translation.
    auto pos = base->m_pos.m;
    auto rot = base->m_rot.m;
    auto nearOffset = UnkQ_Rotate(rot,_mm_setr_ps(0,0,.2f,0));
    auto farOffset = UnkQ_Rotate(rot,_mm_setr_ps(0,0,span+.2f,0));
    *near = Locator(_mm_add_ps(pos,nearOffset),rot);
    *far = Locator(_mm_add_ps(pos,farOffset),UnkQ_Mul(rot,_mm_setr_ps(0,1,0,0)));
}

// @func 0x0004f21f0
I32 CheckGapDetectionResult(Unk_CarryProbe* h, const Unk_Vec4* pos, const Unk_Vec4* ledge, U32 useLedge, Locator* base, Locator* near, Locator* far, float span)
{
    Probe* p = collect(h);
    if (p[0].field_30<=0.f) return 0;
    int first = 0, last = h->m_count/2;
    for (int i=1; i<last; ++i)
        if (p[i].field_30>0.f && p[i].field_30<=p[first].field_30) first = i;
    while (last<h->m_count && !(fabsf(p[last].field_30-p[first].field_30)<.1f)) ++last;
    if (last<2 || last==h->m_count) return 0;
    bool gap = false;
    for (int i=1; i<last; ++i) gap |= p[i].field_30==-1.f;
    if (!gap) return 0;
    auto offset = _mm_blend_ps(_mm_sub_ps(p[last].field_40.m,pos->m),_mm_setzero_ps(),2);
    Vec direction(_mm_mul_ps(offset,UnkV_RsqrtNR(UnkV_Dot3(offset,offset))));
    auto rot = sub_0c6e230(direction,Vec(_mm_setr_ps(0,1,0,1)),true);
    Vec start = *pos;
    if (U8(useLedge)) {
        RECON_ASSERT(dot(ledge->m,ledge->m)>.01f,"DistSqr(ledgeContact, kOrigin) > 0.01f",PLAYER_LEAN_HELPER_FILE,"CheckGapDetectionResult",0xce);
        start.m = _mm_sub_ps(_mm_blend_ps(ledge->m,pos->m,2),mul(direction.m,.5f));
    }
    bool high = p[first].field_40.m[1]>pos->m[1]+.3f;
    *base = Locator(start.m,rot.m);
    sub_04f20d0(base,near,far,span);
    return high ? 2 : 1;
}

// @func 0x0004f2670
void SetupPutdownDetectionProbes(Unk_CarryProbe* a, Unk_CarryProbe* b, const Unk_Vec4* pos, float span)
{
    for (int i=0; i<a->m_count; ++i) {
        Probe& p = static_cast<Probe*>(a->m_pProbes)[i];
        Probe& q = static_cast<Probe*>(b->m_pProbes)[i];
        p.m_start.m = _mm_add_ps(pos->m,_mm_setr_ps(0,leanSetting(0x294),0,0));
        p.m_dir.m = arc(i,a->m_count,span);
        q.m_start.m = _mm_add_ps(_mm_add_ps(p.m_start.m,p.m_dir.m),_mm_setr_ps(0,.3f,0,.3f));
        q.m_dir.m = _mm_setr_ps(0,-1.3f,0,-1.3f);
        p.m_radius = .3f;
        q.m_radius = .1f;
        RECON_ASSERT(IsFinite3(p.m_start.m),"IsFinite(kickProbe0.m_pos)",PLAYER_LEAN_HELPER_FILE,"SetupPutdownDetectionProbes",0x119);
        RECON_ASSERT(IsFinite3(p.m_dir.m),"IsFinite(kickProbe0.m_vec)",PLAYER_LEAN_HELPER_FILE,"SetupPutdownDetectionProbes",0x11a);
        RECON_ASSERT(IsFinite3(q.m_start.m),"IsFinite(kickProbe1.m_pos)",PLAYER_LEAN_HELPER_FILE,"SetupPutdownDetectionProbes",0x11b);
        RECON_ASSERT(IsFinite3(q.m_dir.m),"IsFinite(kickProbe1.m_vec)",PLAYER_LEAN_HELPER_FILE,"SetupPutdownDetectionProbes",0x11c);
    }
    a->field_e5 = 1;
    kick(a);
    kick(b);
}

// @func 0x0004f2a30
bool FindAdjacentPutdownProbes(Unk_CarryProbe* a, Unk_CarryProbe* b, const Locator* loc, Unk_Vec4* axis, Unk_Vec4* midpoint, Unk_Vec4* normalOut, float span)
{
    Probe* sides = collect(a);
    Probe* floor = collect(b);
    int n = a->m_count;
    RECON_ASSERT(n==b->m_count,"helper0.GetNumProbes() == helper1.GetNumProbes()",PLAYER_LEAN_HELPER_FILE,"FindAdjacentPutdownProbes",0x131);
    float best = -1.f;
    int chosen = -1;
    __m128 tangent = _mm_setzero_ps(), center = tangent, facing = tangent;
    for (int i=0; i<n; ++i) {
        int j = (i+n/2)%n;
        if (sides[i].field_30>=0 || sides[(i+1)%n].field_30>=0 || sides[(i+n-1)%n].field_30>=0 ||
            floor[i].field_30<0 || sides[j].field_30>=0 || sides[(j+1)%n].field_30>=0 || floor[j].field_30<0) continue;
        auto origin = _mm_add_ps(loc->m_pos.m,_mm_setr_ps(0,leanSetting(0x294),0,0));
        auto start = _mm_add_ps(origin,arc(i,n,span));
        auto delta = _mm_sub_ps(_mm_add_ps(origin,arc(j,n,span)),start);
        auto dir = unit(delta);
        auto face = _mm_setr_ps(-dir[2],0,dir[0],0);
        bool blocked = false;
        for (int k=0; k<n; ++k)
            if (dot(face,sides[k].m_dir.m)>.5f && sides[k].field_30>=0 && sides[k].field_30<.35f) blocked = true;
        float score = dot(face,forward(loc->m_rot.m));
        if (!blocked && score>best) {
            best = score;
            chosen = i;
            tangent = dir;
            center = _mm_add_ps(start,mul(delta,.5f));
            facing = face;
        }
    }
    axis->m = tangent;
    midpoint->m = center;
    normalOut->m = facing;
    return chosen>=0;
}

// @func 0x0004f3020
void sub_04f3020(Unk_CarryProbe* h, const Locator* loc, float depth)
{
    Probe* probes = static_cast<Probe*>(h->m_pProbes);
    // Seven bearings: center, then alternating angles on either side.
    for (int i=0; i<7; ++i) {
        auto origin = loc->m_pos.m;
        auto q = loc->m_rot.m;
        auto x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
        auto axis = _mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y)),y*z-w*x);
        auto front = axis+axis+_mm_setr_ps(0,0,1,0);
        float degrees = ((i+1)/2)*(i==0 || (i&1) ? 20.f : -20.f);
        float angle = degrees*.017453292f;
        auto rot = _mm_setr_ps(0,sinf(angle*.5f),0,cosf(angle*.5f));
        // Normalize each nonzero yaw quaternion before rotating the forward axis.
        auto dir = front;
        if (i != 0) {
            rot *= UnkV_RsqrtNR(UnkV_Dot4(rot,rot));
            dir = UnkQ_Rotate(rot,front);
        }
        Probe& floor = probes[2*i];
        Probe& side = probes[2*i+1];
        floor.m_start.m = _mm_add_ps(_mm_add_ps(origin,_mm_setr_ps(0,1.5f,0,0)),mul(dir,leanSetting(0x2b0)));
        floor.m_dir.m = mul(_mm_setr_ps(0,1,0,0),-(depth+1.5f));
        auto offset = _mm_sub_ps(origin,floor.m_start.m);
        side.m_start.m = _mm_add_ps(_mm_add_ps(origin,mul(dir,leanSetting(0x2b4))),
                                     _mm_setr_ps(0,leanSetting(0x2b8),0,0));
        side.m_dir.m = mul(unit(_mm_blend_ps(offset,_mm_setzero_ps(),2)),1.5f);
        floor.m_radius = side.m_radius = .1f;
    }
    h->field_e4 = 1;
    kick(h);
}

// @func 0x0004f37b0
bool sub_04f37b0(Unk_CarryProbe* h, const Unk_Vec4& pos, Locator* out, Unk_Vec4* ground, bool* found, Unk_Vec4* normalOut, Unk_Vec4* wall)
{
    Probe* probes = collect(h);
    auto zero = _mm_setzero_ps();
    *out = Locator(zero,_mm_setr_ps(0,0,0,1));
    ground->m = normalOut->m = wall->m = zero;
    *found = false;
    bool side[7] = {}, both[7] = {};
    float distance[7] = {};
    for (int i=0; i<7; ++i) {
        Probe& floor = probes[2*i];
        side[i] = probes[2*i+1].field_30>0.f;
        both[i] = side[i] && floor.field_30>0.f;
        if (both[i]) distance[i] = floor.field_30*length(floor.m_dir.m);
    }
    float lo = leanSetting(0x2bc), hi = leanSetting(0x2c0);
    // Candidate neighbors are one angular step to either side in the interleaved array.
    const int left[] = {1,0,0,1,2};
    for (int i=0; i<5; ++i) {
        if (distance[i]<lo || distance[i]>hi || !both[i] || !both[left[i]] || !both[i+2] ||
            !(fabsf(distance[i]-distance[left[i]])<.1f && fabsf(distance[i]-distance[i+2])<.1f)) continue;
        Probe& p = probes[2*i+1];
        if (fabsf(p.field_50.m[1])>.707f) return false;
        Vec n(unit(_mm_blend_ps(p.field_50.m,zero,2)));
        out->m_pos.m = _mm_blend_ps(p.field_40.m,pos.m,2);
        out->m_rot = sub_0c6e230(n,Vec(_mm_setr_ps(0,1,0,0)),true);
        *ground = probes[2*i].field_40;
        *normalOut = n;
        *wall = p.field_40;
        *found = true;
        return true;
    }
    // A wall without a usable ground location is reported separately.
    int candidate = -1;
    for (int i=0; i<5; ++i) {
        if (side[i] && side[left[i]] && side[i+2] && (!both[i] || distance[i]>lo)) {
            candidate = i;
            break;
        }
    }
    if (candidate<0 && g_15f5110[0x2d3])
        for (int i=0; i<7; ++i)
            if (side[i]) { candidate = i; break; }
    if (candidate>=0) {
        *wall = probes[2*candidate+1].field_40;
        *normalOut = probes[2*candidate+1].field_50;
        *found = true;
    }
    return false;
}

// @func 0x0004f3fb0
void sub_04f3fb0(Unk_CarryProbe* h, const Locator* loc)
{
    Probe p = {};
    h->field_e4 = h->field_e5 = 0;
    h->m_count = 1;
    h->m_pResults = nullptr;
    h->m_pProbes = &p;
    auto vertical = mul(up(loc->m_rot.m),5.f);
    p.m_start.m = _mm_add_ps(_mm_add_ps(loc->m_pos.m,mul(forward(loc->m_rot.m),.5f)),vertical);
    p.m_dir.m = neg(vertical);
    p.m_radius = .1f;
    kick(h);
}

// @func 0x0004f41a0
bool sub_04f41a0(Unk_CarryProbe* h, const Locator* loc, const Locator* top, float* out)
{
    Probe p = {};
    *out = 0.f;
    h->field_e4 = h->field_e5 = 0;
    h->m_count = 1;
    h->m_pProbes = nullptr;
    h->m_pResults = &p;
    if (!sub_0937210(castJob(h)) || !(collect(h)->field_30>=0.f)) return false;
    if (p.field_40.m[1]<top->m_pos.m[1]) {
        auto axis = up(loc->m_rot.m);
        axis = _mm_mul_ps(axis,UnkV_RsqrtNR(UnkV_Dot3(axis,axis)));
        *out = dot(p.field_40.m,axis)-dot(loc->m_pos.m,axis);
    } else {
        *out = p.field_40.m[1]-loc->m_pos.m[1];
    }
    return true;
}
