// TU 559, 0x573e80..0x575245. [V] Called from t1-player-strafe-state.cpp.
// [I] Chooses an attachment or point of interest, subject to camera, gesture
// and target history. Unresolved data are accessed by observed byte offset.
#include "unk/player-strafe-state.h"
#include "unk/anim-layer.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/ndlib-io.h"
#include "unk/simd-vec.h"

struct Unk_NavCharacter;
struct Unk_Tracked559 { U8 valid; Unk_Vec4 point,other; U32 fields[2]; };
static_assert(sizeof(Unk_Tracked559)==0x40,"tracked point sret");
struct Unk_Point559 { U32 valid; Unk_Vec4 point; };
struct Unk_Result559 { U32 type; Process* owner; U8 index; Unk_Vec4 point; };

void sub_01ab070(void*,const I32*);
void sub_01ab550(void*);
void sub_01ab560(void*,float);
void sub_01ab380(void*,Character*);
Unk_Tracked559 sub_01ab3e0(void*,Character*);
void sub_054de30(void*,Unk_NavCharacter*);
Locator sub_074a020(I32);
U8 FindAttachPoint(NdGameObject*,StringId32);
float sub_1085fb0(float,I32,I32);
const void* LookupPointer(U32);
extern U8* const g_1512a18;

namespace {
using Vec = __m128;
template<class T> T& at(void* p,int off) { return *(T*)((U8*)p+off); }
template<class R,class... T> R invoke(void* p,int off,T... args)
{
    return at<R(*)(void*,T...)>(at<void*>(p,0),off)(p,args...);
}
Vec forward(Vec q)
{
    float y = 2*(q[1]*q[2]-q[3]*q[0]);
    return Vec{2*(q[0]*q[2]+q[3]*q[1]),y,1-2*(q[0]*q[0]+q[1]*q[1]),y};
}
Vec right(Vec q)
{
    float y = 2*(q[0]*q[1]+q[3]*q[2]);
    return Vec{1-2*(q[1]*q[1]+q[2]*q[2]),y,2*(q[0]*q[2]-q[3]*q[1]),y};
}
Vec direction(Vec v, Vec fallback)
{
    v[1] = v[3] = 0;
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}
float dot(Vec a, Vec b) { return UnkV_Dot3(a,b)[0]; }
I32 screen(Character* p) { return at<I32>(p,0x27d4); }
I32 stamp(Character* p) { return at<I32>(at<void*>(p,0xb0),0x10); }
Vec origin(Character* p)
{
    auto obj = (NdGameObject*)p;
    U8 index = FindAttachPoint(obj,0x9c4fb3b0);
    return GetLocator(sub_07e3df0(obj),index).m_pos.m;
}
void assign(void* dest,Process* obj)
{
    at<Unk_ProcessHandleRec*>(dest,0) = obj ? obj->m_pHandle : nullptr;
    at<U32>(dest,8) = obj ? obj->field_8c : 0;
}
Process* resolve(void* h)
{
    return Unk_ProcessFromHandleNoMark(at<Unk_ProcessHandleRec*>(h,0),at<U32>(h,8));
}
Unk_Result559 pointResult(Vec v) { return {1,nullptr,g_115ae20.m_value,v}; }
Unk_Result559 emptyResult() { return {0,nullptr,g_115ae20.m_value,_mm_setzero_ps()}; }
}

// @func 0x00575230
void sub_0575230(void* state)
{
    assign(state,nullptr);
    at<U32>(state,0x10) = 0xc0000000;
}

// @func 0x00573e80
void sub_0573e80(void* state)
{
    sub_0575230(state);
    assign((U8*)state+0x18,nullptr);
    at<I32>(state,0x28) = 0;
    // Q14: The frame counter starts at an eight-byte stack boundary.
    alignas(8) I32 delay = 2400;
    void* tracker = (U8*)state+0x30;
    sub_01ab070(tracker,&delay);
    sub_01ab550(tracker);
    sub_01ab560(tracker,.25f);
}

// @func 0x00573ef0
Unk_Vec4 sub_0573ef0(Character* player)
{
    Vec dir = forward(sub_074a020(screen(player)).m_rot.m);
    return origin(player)+dir*_mm_set1_ps(5);
}

// @func 0x005747c0
Unk_Vec4 sub_05747c0(Unk_ProcessHandle* h)
{
    auto obj = h->m_pRec->m_pProcess;
    if (g_177157b | g_177157c) CheckProcessAccessConflict(obj);
    if (g_177157d) RecordProcessAccess(obj,"",0,"");
    return invoke<Locator>(obj,0x258,0xb7483642u).m_pos;
}

// @func 0x005744d0
Unk_Targetable* sub_05744d0(void* state,Character* p)
{
    auto pos = origin(p);
    auto manager = (Unk_TargetManager*)g_1512a18+screen(p);
    Unk_Targetable* candidates[255];
    U32 count = manager->sub_04b7a70(candidates,255,false,true);
    Unk_Targetable* best = nullptr;
    float distance = 0;
    for (U32 i=0;i<count;++i) {
        auto owner = candidates[i]->sub_07b0b00();
        auto delta = at<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m-pos;
        float d = dot(delta,delta);
        if (!best || d<distance) {
            best = candidates[i];
            distance = d;
        }
    }
    if (!best) {
        assign(state,nullptr);
        return nullptr;
    }
    auto& since = at<I32>(state,0x10);
    I32 elapsed = I32(U32(stamp(p))-U32(since));
    if (best->sub_07b0b90()==resolve(state) && elapsed>I32(*(const float*)LookupPointer(0xaa349578)*300)) {
        if (elapsed<=I32(*(const float*)LookupPointer(0x9c1fac55)*300)) return nullptr;
        since = stamp(p);
    }
    if (best->sub_07b0b90()!=resolve(state)) {
        assign(state,best->sub_07b0b90());
        since = stamp(p);
    }
    return best;
}

// @func 0x00574e10
Unk_Point559 sub_0574e10(Character* p,const Unk_Vec4& candidate,bool enabled,bool left,bool rightSide)
{
    auto layer = sub_09fad80(sub_07dcc00(p));
    auto control = sub_07dcc00(p);
    if (!enabled) return {0,_mm_setzero_ps()};
    auto overlays = at<Unk_AnimOverlays*>(control,0x48);
    bool mode = sub_0473060((U8*)p+0x2528);
    if ((left || rightSide) && !mode) return {0,_mm_setzero_ps()};
    U32 set = overlays->sub_09ee550(0xd9bbf692);
    BoundFrame ref;
    sub_09ce530(layer,&ref);
    auto front = forward(ref.GetLocatorWs().m_rot.m);
    auto side = right(ref.GetLocatorWs().m_rot.m);
    Vec origin = ref.GetLocatorWs().m_pos.m;
    Vec delta = candidate.m-origin;
    bool ahead = dot(front,direction(delta,front))>0;
    U32 base = sub_04b0050("gesture-state-default");
    bool facingRight = dot(forward(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m),side)>0;
    bool peekL = set==sub_04b0050("gesture-state-cover-peek-l") && !left;
    bool peekR = set==sub_04b0050("gesture-state-cover-peek-r") && !rightSide;
    if (!ahead || (set!=base && !peekL && !peekR)) return {0,_mm_setzero_ps()};
    bool plus = (set==base && facingRight) || peekL;
    Vec pos = ref.GetLocatorWs().m_pos.m+side*_mm_set1_ps(plus ? 5.f : -5.f);
    pos[1] = candidate.m[1];
    return {1,pos};
}

// @func 0x00574840
Unk_Result559 sub_0574840(Character* p,bool enabled,bool left,bool rightSide,Unk_Targetable* target)
{
    U32 index = target->IsSpotValid(1) ? 1 : sub_07b1050(target,0);
    if (!target->IsSpotValid(index)) return emptyResult();
    auto spot = target->m_spots[index];
    auto adjusted = sub_0574e10(p,spot.m_pos,enabled,left,rightSide);
    if (adjusted.valid==1) return pointResult(adjusted.point.m);
    return {2,target->sub_07b0b90(),spot.m_attachIdx,_mm_setzero_ps()};
}

// @func 0x00574950
Unk_Result559 sub_0574950(Character* p,bool enabled,bool left,bool rightSide)
{
    auto camera = sub_074a020(screen(p));
    float threshold = invoke<bool>(p,0x950) ? 0 : sub_1085fb0(1.91986215f,1,0);
    auto point = sub_0573ef0(p);
    if (!enabled) {
        auto anim = sub_07dcc00(p);
        auto layer = anim ? (Unk_AnimStateLayer*)sub_09fade0(anim) : nullptr;
        if (layer && sub_09cd890(layer)==0x41c84248 && sub_09fbc70(layer)==1) {
            Vec view = direction(forward(camera.m_rot.m),Vec{0,0,1,0});
            if (dot(forward(at<BoundFrame>(p,0xd0).GetLocatorWs().m_rot.m),view)<threshold)
                return emptyResult();
        }
    }
    auto adjusted = sub_0574e10(p,point,enabled,left,rightSide);
    return pointResult(adjusted.valid ? adjusted.point.m : point.m);
}

// @func 0x00574d00
void sub_0574d00(const Unk_Result559* result,void* dest,Character* p)
{
    if (result->type>2) return;
    auto handle = (U8*)dest+0x28;
    assign(handle,nullptr);
    at<U8>(dest,0x38) = g_115ae20.m_value;
    at<I32>(dest,0x3c) = -1;
    __builtin_memset((U8*)dest+0x48,0,16);
    if (result->type==1) at<Unk_Vec4>(dest,0x10) = result->point;
    at<bool>(dest,0x20) = false;
    if (result->type==1) {
        invoke<void>(dest,0,p,&result->point);
    } else if (result->type==2 && result->owner) {
        assign(handle,result->owner);
        at<U8>(dest,0x38) = result->index;
        sub_054de30(dest,(Unk_NavCharacter*)p);
    } else {
        invoke<void>(dest,8,p);
    }
}

// @func 0x00573fd0 sym=_Z11sub_0573fd0PvP9Characterbbb
void sub_0573fd0(void* state,Character* p,bool enabled,bool left,bool rightSide)
{
    auto target = sub_05744d0(state,p);
    auto tracker = (U8*)state+0x30;
    sub_01ab380(tracker,p);
    auto dest = (U8*)p+0x1240;
    auto apply = [&](const Unk_Result559& result) { sub_0574d00(&result,dest,p); };
    if (sub_04ad6a0(p) || invoke<bool>(at<void*>(p,0x1100),0x78))
        return apply(emptyResult());
    if (at<U16>(p,0x1400)&16) return apply(pointResult(sub_0573ef0(p).m));
    auto h = &at<Unk_ProcessHandle>(state,0x18);
    if (h->m_pRec && h->m_id && h->m_pRec->m_pProcess &&
        h->m_pRec->m_pProcess->field_8c==h->m_id && !sub_0a750e0(&at<I32>(state,0x28)))
        return apply(pointResult(sub_05747c0(h).m));
    if (at<U16>(p,0x1400)&8) {
        auto tracked = sub_01ab3e0(tracker,p);
        if (tracked.valid) return apply(pointResult(tracked.point.m));
    }
    if (target) apply(sub_0574840(p,enabled,left,rightSide,target));
    else apply(sub_0574950(p,enabled,left,rightSide));
}
