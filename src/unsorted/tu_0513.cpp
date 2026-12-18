// TU 513. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0513-more.h"
#include "unk/player-nav-packs.h"
#include "unk/interaction-math.h"   // Unk_Interaction::axisZ
#include <stdio.h>
#include <string.h>
using namespace PlayerProbe;
using namespace NavPackDetail;
extern const void* g_14bbd38[];
extern const void* g_14966e0[];
extern bool g_15eec6a, g_15eec6b, g_15eec6c;
void sub_006a340(void*,Process*,U32);
const void* sub_04a0dd0(Character*, U32);
static I32 ownerFrame(State* s)
{
    Process* p = s->owner.m_pRec->m_pProcess;
    if (g_177157b | g_177157c) CheckProcessAccessConflict(p);
    if (g_177157d) RecordProcessAccess(p,"",0,"");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return frame(p);
}

Process* sub_05d53b0(Process*);
namespace PlayerProbe {
struct Sample { Unk_9f99e0_Entry* clip; float phase; };
struct Segment { Unk_Vec4 point, start; };
struct Cast {
    alignas(16) U8 raw[0xd0];
    I32 ends[10];
    Unk_CastJob* get() { return reinterpret_cast<Unk_CastJob*>(raw); }
    Cast() { sub_0936f00(get()); }
    ~Cast() { sub_0927c10(get()); }
};
}

// @func 0x0004ee370
void sub_04ee370(PlayerProbe::State* s, Process* owner, U32 id)
{
    sub_006a340(s,owner,id);
    s->table = g_14bbd38+2;
    // The list is cleared as a whole, then given its inline storage: the original's 8-byte zero
    // store at +0x1b0 overlapped by the m_allocSize store is the trimmed 16-byte clear.
    memset(&s->entries,0,sizeof(s->entries));
    s->entries.m_allocSize = 8;
    s->entries.m_pData = s->storage;
    s->index = ~0u;
    s->lastFrame = 0;
}

// @func 0x0004ee3d0
void sub_04ee3d0(PlayerProbe::State* s, I64 delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = uintptr_t(s->entries.m_pData);
    if (p && p>=lo && p<hi) s->entries.m_pData = reinterpret_cast<Entry*>(p+delta);
}

// @func 0x0004ee400
PlayerProbe::Check sub_04ee400(PlayerProbe::State* s)
{
    return sub_04ee410;
}

// @func 0x0004ee410
bool sub_04ee410(void* ctx, void* unused, U32 id)
{
    return sub_04a0dd0(at<Character*>(ctx,0x50),id) != nullptr;
}

// @func 0x0004ee430
PlayerProbe::Mode sub_04ee430(PlayerProbe::State* s)
{
    return sub_04ee440;
}

// @func 0x0004ee440
U32 sub_04ee440(void* ctx, U32 id)
{
    const void* info = sub_04a0dd0(at<Character*>(ctx,0x50),id);
    return info ? at<U32>(info,8) : 2;
}

// @func 0x0004ee460
float sub_04ee460(PlayerProbe::State* s)
{
    auto* actor = static_cast<Character*>(Unk_ProcessFromHandle(s->owner));
    const void* info = sub_04a0dd0(actor,0);
    return info ? at<float>(info,0) : 0.f;
}

// @func 0x0004ee500
void sub_04ee500(Unk_CoverList<U32>* out, const PlayerProbe::Query* query)
{
    Cast cast;
    auto* actor = query->actor;
    Filter* filter = query->filter;
    if (!actor || !filter) return;
    auto table = at<void*>(actor,0);
    U32 skeleton = at<U32 (*)(Character*,int)>(table,0x2c0)(actor,0);
    const auto& clips = query->clips;
    if (!clips.m_pData[0] || !sub_09f2960(clips.m_pData[0],0x306c3455)) return;
    U32 count = 0;
    {
        ScopedTempAllocator temp("",0,"");
        U32 capacity = 0;
        for (U32 i=0; i<clips.m_size; ++i)
            capacity += at<U16>(at<void*>(clips.m_pData[i],0x28),0x22);
        Unk_CoverList<Sample> samples;
        Unk_CoverList<Locator> poses;
        samples.Alloc(capacity);
        poses.Alloc(capacity);
        samples.PushBack({clips.m_pData[0],query->phase});
        if (capacity>1) {
            for (U32 i=0; i<clips.m_size; ++i) {
                auto* clip = clips.m_pData[i];
                float step = at<float>(at<void*>(clip,0x28),0x24);
                float start = i ? 0.f : floorf(query->phase*capacity)/capacity+step;
                for (float t=start; t<1.f; t+=step) samples.PushBack({clip,t});
            }
        }
        auto read = [&](const Sample& s, U32 channel, Unk_AnimJointSqt& value, U8 mode=0) {
            Unk_AnimChannelRequest req = {};
            req.m_pAnim = s.clip;
            req.m_channel = channel;
            req.m_phase = s.phase;
            req.field_20 = query->flag;
            req.field_21 = mode;
            return sub_09f3640(skeleton,&req,&value);
        };
        // Build the root transform either from an anchored channel or successive samples.
        for (U32 i=0; i<samples.m_size; ++i) {
            auto& s = samples.m_pData[i];
            Unk_AnimJointSqt curr,prev;
            if (query->reference && read(s,0xeb87513f,curr)) {
                const auto& ref = *query->reference;
                auto q = UnkQ_Conj(curr.m_rot.m);
                auto offset = UnkQ_Rotate(q,neg(curr.m_trans.m));
                poses.PushBack(Locator(_mm_add_ps(ref.m_pos.m,UnkQ_Rotate(ref.m_rot.m,offset)),
                                       UnkQ_Mul(ref.m_rot.m,q)));
            } else {
                const auto& base = i ? poses.m_pData[i-1] : query->pose;
                float t = i ? (samples.m_pData[i-1].clip==s.clip ? samples.m_pData[i-1].phase : 0.f) : query->phase;
                read(s,0x76655cc5,curr);
                read({s.clip,t},0x76655cc5,prev);
                auto delta = UnkQ_InvRotate(prev.m_rot.m,_mm_sub_ps(curr.m_trans.m,prev.m_trans.m));
                auto q = UnkQ_Mul(UnkQ_Conj(prev.m_rot.m),curr.m_rot.m);
                poses.PushBack(Locator(_mm_add_ps(base.m_pos.m,UnkQ_Rotate(base.m_rot.m,delta)),
                                       UnkQ_Mul(base.m_rot.m,q)));
            }
        }
        Unk_CoverList<Segment> groups[10] = {};
        for (int group=0; group<10; ++group) {
            U32 channel = sub_0be8750(0x47ca5e64,group+1,true);
            U32 weight = sub_0be8750(0x7954bd4d,group+1,true);
            if (!at<bool (*)(Filter*,int)>(filter->table,0)(filter,group) ||
                !sub_09f2960(clips.m_pData[0],channel)) continue;
            auto& list = groups[group];
            list.Alloc(samples.m_size);
            for (U32 i=0; i<samples.m_size; ++i) {
                auto& s = samples.m_pData[i];
                auto& root = poses.m_pData[i];
                Unk_AnimJointSqt joint,mask;
                read(s,channel,joint);
                if (read(s,weight,mask,1) && fabsf(mask.m_trans.m[0])<.5f) {
                    if (list.m_size) break;
                    continue;
                }
                Locator loc(_mm_add_ps(root.m_pos.m,UnkQ_Rotate(root.m_rot.m,joint.m_trans.m)),
                            UnkQ_Mul(root.m_rot.m,joint.m_rot.m));
                if (g_15eec6a) {
                    Label label;
                    sub_04f0590(&label,Unk_Vec4(_mm_add_ps(loc.m_pos.m,_mm_setr_ps(0,.05f*group,0,.05f*group))),"%d",group);
                }
                Unk_Vec4 start(_mm_add_ps(root.m_pos.m,_mm_setr_ps(0,1.4f,0,1.4f)));
                if (list.m_size) {
                    const Segment& last = list.m_pData[list.m_size-1];
                    if (length(_mm_sub_ps(loc.m_pos.m,last.point.m))<.15f &&
                        length(_mm_sub_ps(start.m,last.start.m))<.25f) continue;
                } else if (!sub_04f0100(filter,&loc)) break;
                list.PushBack({loc.m_pos,start});
            }
            count += list.m_size;
        }
        if (!count) return;
        auto job = cast.get();
        sub_0936fc0(job,count,1,0x42,7,nullptr,0);
        auto action = at<Process* (*)(Character*)>(table,0x7f8)(actor);
        Process* ignore = action ? sub_05d53b0(action) : nullptr;
        Unk_ProbeFilter28 params = {0x17aade,0x2000,ignore ? ignore->m_pHandle : nullptr,
                                    ignore ? ignore->field_8c : 0,0,0};
        U32 index = 0;
        for (int group=0; group<10; ++group) {
            auto& list = groups[group];
            cast.ends[group] = index+list.m_size;
            for (U32 i=0; i<list.m_size; ++i,++index) {
                Segment& s = list.m_pData[i];
                Unk_Vec4 start = s.start;
                if (query->shortProbe) {
                    auto dir = unit(_mm_sub_ps(start.m,s.point.m),_mm_setr_ps(0,1,0,0));
                    start.m = _mm_add_ps(s.point.m,mul(dir,.1f));
                }
                sub_0937240(job,index,&start,&s.point);
                sub_09375a0(job,index,&params);
                sub_09372b0(job,index,.1f);
            }
        }
    }
    sub_09370e0(cast.get(),"",0,"",count);
    sub_04efaa0(cast.get(),out);
}

// @func 0x0004efaa0
void sub_04efaa0(Unk_CastJob* job, Unk_CoverList<U32>* out)
{
    if (!sub_0937210(job)) return;
    sub_0927f80(job);
    auto* ends = &at<I32>(job,0xd0);
    for (U32 group=0; group<10; ++group) {
        I32 first = group ? ends[group-1] : 0;
        bool accepted = first!=ends[group];
        for (I32 i=first; i<ends[group]; ++i) {
            sub_09376d0(job,i);
            sub_09376f0(job,i);
            sub_0937710(job,i);
            bool hit = sub_0937810(job,i,0);
            if (hit) {
                sub_0937a60(job,i,0);
                auto obj = sub_0937b40(job,i,0);
                Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(obj.m_rec),obj.m_pid);
            }
            if (g_15eec6b || (hit && g_15eec6a)) {
                char text[128];
                sprintf(text,"%d",group);
            }
            if (hit) accepted &= g_15eec6c;
        }
        if (accepted) out->PushBack(group);
    }
}

// @func 0x0004efd20
void sub_04efd20(PlayerProbe::State* s, bool force)
{
    s->entries.m_size = 0;
    s->index = ~0u;
    I32 now = ownerFrame(s);
    if (now-s->lastFrame>=480 || force) s->lastFrame = now;
}

// @func 0x0004efdd0
void sub_04efdd0(PlayerProbe::State* s)
{
    s->lastFrame = 0;
}

// @func 0x0004efde0
void sub_04efde0(PlayerProbe::State* s, U32 id, bool reset, U8 a, U8 b)
{
    auto& list = s->entries;
    if (ownerFrame(s)-s->lastFrame>=480) {
        if (reset && s->index!=~0u) {
            s->index = 9;
            return;
        }
    } else {
        list.m_size = 0;
        s->index = 9;
        return;
    }
    if (list.m_size==list.m_allocSize) {
        Entry keep = list.m_pData[s->index];
        list.m_size = 0;
        list.PushBack(keep);
        s->index = 1;
    }
    list.PushBack({id,a,b,0});
}

// @func 0x0004f0030
void sub_04f0030(PlayerProbe::State* s)
{
    Unk_ProcessFromHandle(s->owner);
    U32 mode = at<U32>(g_15f8988,0x58);
    s->mode = mode==~0u ? 255 : mode;
    s->entries.m_size = 0;
    s->index = ~0u;
}

// @func 0x0004f00e0
void sub_04f00e0(PlayerProbe::State* s)
{

}

// @func 0x0004f00f0
bool sub_04f00f0(PlayerProbe::State* s)
{
    return true;
}

// @func 0x0004f0100
bool sub_04f0100(const PlayerProbe::Filter* test, const Locator* loc)
{
    bool plane = sub_04f02e0(test,loc);
    bool axis = sub_04f0320(test,loc);
    return (plane || !test->checkPlane) && (!axis || !test->checkAxis);
}

// @func 0x0004f02e0
bool sub_04f02e0(const PlayerProbe::Filter* test, const Locator* loc)
{
    // Q14: swapped-pair dot form (vaddps operand order).
    return UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(),UnkV_Dot3P(_mm_sub_ps(loc->m_pos.m,test->point.m),test->normal.m)));
}

// @func 0x0004f0320
bool sub_04f0320(const PlayerProbe::Filter* test, const Locator* loc)
{
    auto d = sub_04f04b0(test,test->origin,test->axis,loc->m_pos);
    if (!UnkV_AllTrue(_mm_cmplt_ps(d.m,test->radius.m))) return false;
    auto angle = UnkV_Dot3(test->axis.m,neg(Unk_Interaction::axisZ(loc->m_rot.m)));
    return UnkV_AllTrue(_mm_cmplt_ps(test->threshold.m,angle));
}

// @func 0x0004f04b0
Unk_Vec4 sub_04f04b0(const PlayerProbe::Filter* test, const Unk_Vec4& origin, const Unk_Vec4& axis, const Unk_Vec4& point)
{
    // Q14: swapped-pair dot forms (vaddps operand order, 0x4f04db/0x4f0516/0x4f0548).
    auto lenSq = UnkV_Dot3P(axis.m,axis.m);
    auto diff = _mm_sub_ps(point.m,origin.m);
    auto t = _mm_mul_ps(UnkV_Dot3P(diff,axis.m),UnkV_RecipNR(lenSq));
    auto off = _mm_sub_ps(point.m,_mm_add_ps(origin.m,_mm_mul_ps(axis.m,t)));
    return Unk_Vec4(UnkV_SafeSqrt(UnkV_Dot3P(off,off)));
}

// @func 0x0004f0590
void sub_04f0590(PlayerProbe::Label* label, const Unk_Vec4& pos, const char* fmt, ...)
{
    label->pos = pos;
    label->color = ~0u;
    label->scale = 1.f;
    label->flag = false;
    // Q14: the table pointer is stored after the fields, as in the original's store order
    // (otherwise the flag and text[0] byte stores merge into one word store).
    label->table = g_14966e0+2;
    label->text[0] = 0;
    if (fmt) {
        va_list args;
        va_start(args,fmt);
        vsnprintf(label->text,255,fmt,args);
        va_end(args);
        label->text[255] = 0;
    }
}
