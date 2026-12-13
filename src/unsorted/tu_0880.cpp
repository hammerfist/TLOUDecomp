// TU 880. Module gamelib/gameplay/ai inferred from adjacent TUs and call targets.

// Reconstruction by player8.
#include "unk/player-tu0880-extra.h"

#include <math.h>
#include "unk/assert.h"
#include "unk/corelib-math.h"
#include "unk/game-object.h"
#include "unk/ndlib-util.h"

uint32_t sub_0866ed0(uint32_t value);
void* sub_086a4d0(Character*);
Unk_Vec4 sub_086a770(const Unk_NavCharacter*);
bool sub_07d3010(Character*, U32, const Unk_9f99e0_Entry*, const BoundFrame*, const BoundFrame*,
                 const Unk_AnimActionBlend*, float, float, U32);

namespace {
template<class T> const T& exitAt(const void* p, unsigned off)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p)+off);
}
unsigned exitCount(const Unk_PathWaypoints* path)
{
    RECON_ASSERT((unsigned)path->m_count<=64,"m_count >= 0 && m_count <= kMaxCount",
                 ".\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    return (unsigned)path->m_count<=64 ? path->m_count : 0;
}
float exitDot(__m128 a, __m128 b) { return UnkV_Dot3(a,b)[0]; }
float exitLength(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
__m128 exitFlat(__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),10); }
__m128 exitUnit(__m128 v)
{
    auto n = UnkV_Dot3(v,v);
    return n[0]>1.e-30f ? _mm_mul_ps(v,UnkV_RsqrtNR(n)) : _mm_setzero_ps();
}
__m128 exitForward(__m128 q)
{
    return UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0));
}
float exitAngle(__m128 a,__m128 b)
{
    float dot = exitDot(a,b);
    return acosf(dot < -1 ? -1 : dot > 1 ? 1 : dot);
}
// Rotation about the vertical axis that takes the first direction to
// the second. The image constructs a shortest-arc quaternion before
// extracting and clamping its angle.
__m128 exitTurn(__m128 a, __m128 b, float limit)
{
    float dot = exitDot(a,b);
    float cross = a[2]*b[0]-a[0]*b[2];
    float angle = dot >= 0.999999f ? 0.f : atan2f(cross,dot);
    if (angle>limit) angle = limit;
    if (angle<-limit) angle = -limit;
    return _mm_setr_ps(0,sinf(angle*.5f),0,cosf(angle*.5f));
}
float exitPhase(float phase,float fallback)
{
    return phase < 0.f ? fallback : phase > 1.f ? 1.f : phase;
}
}

// @func 0x000874f90
int sub_0874f90(const Unk_PathWaypoints* path, const Unk_Vec4& center, Unk_Vec4* out, float radius)
{
    int best = -1;
    if (!path || radius < __FLT_MIN__) return best;
    float error = __FLT_MAX__;
    auto count = exitCount(path);
    for (unsigned i=1; i<count; ++i) {
        Unk_Vec4 t[2];
        auto& a = path->m_points[i-1];
        auto& b = path->m_points[i];
        if (!sub_0c75380(center,_mm_set1_ps(radius),a,b,&t[0],&t[1])) continue;
        for (auto& root : t) {
            float u = root.m[0];
            float d = u<0 ? -u : u>1 ? u-1 : 0;
            if (d>=error) continue;
            best = i-1;
            error = d;
            *out = _mm_add_ps(a.m,_mm_mul_ps(_mm_sub_ps(b.m,a.m),root.m));
        }
    }
    return best;
}

// @func 0x0008751d0
const Unk_TapExitAnim* sub_08751d0(Unk_AnimActionController* ctrl, void* p1, const BoundFrame* ref, const Unk_TapExitList* list, BoundFrame* out, U32 channel, bool probe)
{
    // Select a moving exit first, then an idle exit if none passes the
    // path tests. The debug printer allocated per iteration is inactive.
    constexpr float radians = 0.01745329252f;
    constexpr U32 defaultChannel = 0xeb87513f;
    auto nav = ctrl->GetCharacter();
    auto who = reinterpret_cast<Character*>(nav);
    auto ac = sub_07dcc00(who);
    U32 skel = who->vf_2c0(nullptr);
    typedef U32 (*Kind)(Character*);
    U32 mask = 1u << ((*(Kind**)who)[0x990/8](who)&31);
    if (!list) return nullptr;
    if (!channel) channel = defaultChannel;
    if (out) *out = *ref;
    auto path = static_cast<Unk_PathWaypoints*>(p1);
    auto& base = ref->m_loc;
    Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    const Unk_TapExitAnim* best = nullptr;
    if (path && exitCount(path)>=2) {
        U32 state = 1u << sub_0866ed0(Unk_NavCharField668(nav));
        U32 tag = exitAt<U32>(exitAt<void*>(nav,0x600),0x12c);
        auto info = sub_086a4d0(who);
        int mode = exitAt<int>(info,0x8c);
        if (mode==-1) mode = exitAt<int>(info,0x88);
        if (mode==-1) mode = exitAt<int>(info,0x84);
        float score = __FLT_MAX__;
        bool specific = false;
        for (int i=0; i<list->m_count; ++i) {
            auto& e = list->m_pData[i];
            if (!e.field_04) continue;
            who->m_boundFrame.GetParentSpace();
            U32 types = exitAt<U32>(&e,0xc), required = exitAt<U32>(&e,8);
            if ((types && !(types&mask)) || !(state&e.field_04) ||
                (required && required!=tag) || (mode==2 && !exitAt<U8>(&e,0x38))) continue;
            auto anim = sub_09f99e0(ac,e.m_animId);
            if (!anim) continue;
            Locator sample, end, earlier;
            if (!sub_09dc800(skel,anim,&identity,channel,&sample,false,e.field_24) ||
                !sub_09dc800(skel,anim,&identity,channel,&end,false,1.f) ||
                !sub_09dc800(skel,anim,&identity,channel,&earlier,false,
                             exitPhase(1.f-3.f*anim->field_28->field_24,0))) continue;
            auto predict = _mm_add_ps(base.m_pos.m,UnkQ_Rotate(base.m_rot.m,sample.m_pos.m));
            Unk_Vec4 center = _mm_blend_ps(base.m_pos.m,path->m_points[0].m,2);
            float radius = exitLength(exitFlat(_mm_sub_ps(predict,center.m)));
            Unk_Vec4 hit;
            int segment = sub_0874f90(path,center,&hit,radius);
            if (segment<0) continue;
            float maxAngle = exitAt<float>(&e,0x20);
            auto first = exitUnit(exitFlat(_mm_sub_ps(predict,base.m_pos.m)));
            auto desired = exitUnit(exitFlat(_mm_sub_ps(hit.m,base.m_pos.m)));
            auto turn = exitTurn(first,desired,radians*maxAngle);
            BoundFrame candidate(*ref);
            auto rotated = UnkQ_Mul(base.m_rot.m,turn);
            auto tangent = exitUnit(exitFlat(_mm_sub_ps(path->m_points[segment+1].m,path->m_points[segment].m)));
            auto motion = exitUnit(exitFlat(_mm_sub_ps(end.m_pos.m,earlier.m_pos.m)));
            auto correction = exitTurn(UnkQ_Rotate(rotated,motion),tangent,3.14159265f);
            Unk_Vec4 point = _mm_add_ps(base.m_pos.m,UnkQ_Rotate(rotated,sample.m_pos.m));
            auto facing = UnkQ_Mul(UnkQ_Mul(rotated,sample.m_rot.m),correction);
            auto q = UnkQ_Conj(sample.m_rot.m);
            auto offset = UnkQ_Rotate(q,_mm_sub_ps(_mm_setzero_ps(),sample.m_pos.m));
            candidate.m_loc.m_pos = _mm_add_ps(point.m,UnkQ_Rotate(facing,offset));
            candidate.m_loc.m_rot = UnkQ_Mul(facing,q);
            float along;
            int index;
            auto nearest = path->sub_0898160(point,&along,&index);
            float deviation = exitLength(exitFlat(_mm_sub_ps(point.m,nearest.m)));
            auto original = UnkQ_Mul(base.m_rot.m,sample.m_rot.m);
            float delta = exitAngle(exitForward(original),exitForward(facing))/radians;
            float residual = exitAngle(UnkQ_Rotate(candidate.m_loc.m_rot.m,motion),tangent)/radians;
            if (deviation>exitAt<float>(&e,0x18) || residual>exitAt<float>(&e,0x1c) || delta>maxAngle) continue;
            if (!sub_07d3010(who,skel,anim,ref,&candidate,e.m_pBlend,exitPhase(e.field_28,0),
                            exitPhase(e.field_24,1),0)) continue;
            if (required && !specific) {
                specific = true;
                score = __FLT_MAX__;
            }
            if (delta<score) {
                best = &e;
                if (out) {
                    score = delta;
                    *out = candidate;
                }
            }
        }
        if (best) return best;
    }
    auto control = ctrl->GetNavControl();
    auto target = sub_086a770(nav);
    float score = -1.f;
    for (int i=0; i<list->m_count; ++i) {
        auto& e = list->m_pData[i];
        if (e.field_04) continue;
        U32 types = exitAt<U32>(&e,0xc);
        if (types && !(types&mask)) continue;
        auto anim = sub_09f99e0(ac,e.m_animId);
        Locator sample;
        if (!anim || !sub_09dc800(skel,anim,&identity,defaultChannel,&sample,false,1.f)) continue;
        auto pos = _mm_add_ps(UnkQ_Rotate(base.m_rot.m,sample.m_pos.m),base.m_pos.m);
        auto forward = exitForward(UnkQ_Mul(base.m_rot.m,sample.m_rot.m));
        auto dir = exitUnit(exitFlat(_mm_sub_ps(target.m,pos)));
        float dot = exitDot(dir,forward);
        auto turn = exitTurn(forward,dir,exitAt<float>(&e,0x20)*radians);
        BoundFrame candidate(*ref);
        candidate.m_loc.m_rot = UnkQ_Mul(base.m_rot.m,turn);
        if (probe) {
            Unk_Vec4 result;
            auto adjusted = _mm_add_ps(UnkQ_Rotate(candidate.m_loc.m_rot.m,sample.m_pos.m),base.m_pos.m);
            if (!control->sub_089f9c0(adjusted,&result,.25f)) {
                if (!control->sub_089f9c0(pos,&result,.25f)) continue;
                candidate = *ref;
            }
        }
        if (dot>score) {
            best = &e;
            if (out) {
                *out = candidate;
                score = dot;
            }
        }
    }
    return best;
}

// @func 0x000876fe0
bool sub_0876fe0(Unk_AnimActionController* ctrl, const void* data, U32 mode, U32 kind)
{
    auto nav = ctrl->GetCharacter();
    auto control = sub_08693c0(nav);
    auto who = reinterpret_cast<Character*>(nav);
    auto ac = sub_07dcc00(who);
    if (!nav || !control || !ac || !exitAt<void*>(data,0xe8)) return false;
    auto pos = Unk_NavCharPos110(nav);
    Unk_Mat44 m = exitAt<Unk_Mat44>(data,0x80);
    for (int i=0; i<4; ++i) m.row[i].m[3] = i==3 ? 1.f : 0.f;
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation,m);
    auto anim = sub_09f99e0(ac,exitAt<U32>(data,0xc0));
    bool flip = (exitAt<U32>(exitAt<void*>(data,0xe8),0x1c)&32)!=0;
    auto d = _mm_sub_ps(pos,m.row[3].m);
    float length = exitLength(d);
    alignas(16) Unk_Bitmap2dRay ray;
    _mm_store_ps(ray.origin,m.row[3].m);
    _mm_store_ps(ray.dir,_mm_mul_ps(exitUnit(d),_mm_set1_ps(length<1 ? length : 1)));
    control->sub_089fa60(&ray);
    if ((ray.result&127)!=4) return false;
    auto current = who->m_boundFrame.GetLocatorWs();
    auto parent = who->m_boundFrame.GetParentSpace();
    Locator start(_mm_add_ps(parent->m_pos.m,UnkQ_Rotate(parent->m_rot.m,m.row[3].m)),
                  UnkQ_Mul(parent->m_rot.m,rotation.m));
    Locator aligned;
    sub_09dce40(who->vf_2c0(nullptr),anim,&start,&aligned,flip,exitAt<float>(data,0xe4));
    float angle = exitAngle(exitForward(start.m_rot.m),exitForward(current.m_rot.m));
    Unk_Vec4 delta = exitFlat(_mm_sub_ps(m.row[3].m,pos));
    typedef void* (*Get)(void*);
    typedef float (*Limit)(void*,const Unk_Vec4&,U32);
    void* agent = exitAt<void*>(nav,0x610);
    void* obj = (*(Get**)agent)[7](agent);
    float maxDist = (*(Limit**)obj)[kind==1 ? 0x1a0/8 : 0x1a8/8](obj,delta,mode);
    return angle < 1.57079633f && exitLength(delta.m) < (maxDist<1.2f ? maxDist : 1.2f);
}
