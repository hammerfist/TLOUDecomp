// TU 1413, 0xc0fc70..0xc108bc (15 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00c0fc70 sym=_ZL11sub_0c0fc70PcmPKcz
// @func 0x00c0fd30 sym=_ZL11sub_0c0fd30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c0fc70, sub_0c0fd30)

#include "unk/water-anim.h"
#include <math.h>
struct WaterTrack {
    U8 active;  // Occupied for any nonzero byte.
    I32 index,arg;
    U32 anim,channel;
    float phase;
    U32 anchor;
    U32 pad;
    float scale[4];
    U32 unknown;
    U8 flags;
    Unk_SsAction action;
};
static_assert(sizeof(WaterTrack)==0x60,"water track stride");
struct WaterTracks { WaterTrack tracks[30]; U32 count,skel,group; };
static inline void initTrack(WaterTrack* t,U32 anim,U32 channel,I32 index,I32 arg) {
    t->anim=anim;
    t->channel=channel;
    t->index=index;
    t->arg=arg;
    t->phase=0;
}

static inline void initAnchoredTrack(WaterTrack* t,U32 anim,U32 channel,U32 anchor,const Unk_Vec4* scale) {
    t->anim=anim;
    t->channel=channel;
    t->anchor=anchor;
    t->index=0;
    t->arg=0;
    t->phase=0;
    _mm_storeu_ps(t->scale,scale->m);
    t->flags=(t->flags&~7)|6;
    t->active=true;
}

static void releaseTrack(WaterTrack& t) {
    t.active=false;
    sub_076ed10(&t.action,0x6f86970a);
}

// @func 0x00c10410
void sub_0c10410(WaterTracks* mgr) {
    mgr->count=0;
    for (auto& t:mgr->tracks) t.active=false;
}

// @func 0x00c0fe50
void sub_0c0fe50(WaterTracks* mgr) {
    for (auto& t:mgr->tracks) sub_076e9c0(&t.action);
    sub_0c10410(mgr);
}
// Original body is a single ret.

// @func 0x00c100a0
void sub_0c100a0(WaterTracks*) {}

// @func 0x00c100b0
void sub_0c100b0(void* base,U32 anim,U32 channel,I32 index,I32 arg,bool flag) {
    auto mgr=(WaterTracks*)base;
    // Q14: Search by index and set the active byte after the track fields.
    for (U32 i=0;i<30;++i) {
        WaterTrack* t=&mgr->tracks[i];
        if (t->active) continue;
        initTrack(t,anim,channel,index,arg);
        t->flags=(t->flags&~7)|flag;
        t->active=true;
        ++mgr->count;
        break;
    }
}

// @func 0x00c10110
void sub_0c10110(void* base,U32 anim,U32 channel) {
    auto mgr=(WaterTracks*)base;
    // Q14: Search by index and set the active byte after the track fields.
    for (U32 i=0;i<30;++i) {
        WaterTrack* t=&mgr->tracks[i];
        if (t->active) continue;
        initTrack(t,anim,channel,0,0);
        t->flags=(t->flags&~7)|2;
        t->active=true;
        ++mgr->count;
        break;
    }
}

// @func 0x00c10170
void sub_0c10170(void* base,U32 anim,U32 channel,U32 anchor,const Unk_Vec4* scale) {
    auto mgr=(WaterTracks*)base;
    // Q14: Search by index and set the active byte after the track fields.
    for (U32 i=0;i<30;++i) {
        WaterTrack* t=&mgr->tracks[i];
        if (t->active) continue;
        initAnchoredTrack(t,anim,channel,anchor,scale);
        ++mgr->count;
        break;
    }
}

// @func 0x00c101e0
void sub_0c101e0(void* base,U32 anim,U32 channel,U32 anchor,const Unk_Vec4* scale,
                         const Unk_ProcessHandle* owner,int arg) {
    auto mgr=(WaterTracks*)base;
    // Q14: Search by index and set the active byte after the track fields.
    for (U32 i=0;i<30;++i) {
        WaterTrack* t=&mgr->tracks[i];
        if (t->active) continue;
        initAnchoredTrack(t,anim,channel,anchor,scale);
        sub_076ea40(&t->action,owner->m_pRec,owner->m_id,arg);
        // Q14: Test the handle ID before loading the process from the record.
        auto p=owner->m_pRec && owner->m_id ? owner->m_pRec->m_pProcess : nullptr;
        sub_076ea00(&t->action,p && p->field_8c==owner->m_id);
        ++mgr->count;
        break;
    }
}

// @func 0x00c102c0
void sub_0c102c0(void* base,U32 anim) {
    auto mgr=(WaterTracks*)base;
    // Q14: Keep the matching index for the action release while scanning active tracks.
    for (U32 i=0;i<30;++i) {
        auto& t=mgr->tracks[i];
        if (t.active && t.anim==anim) {
            releaseTrack(t);
            --mgr->count;
            break;
        }
    }
}

// @func 0x00c10310
void sub_0c10310(void* base,U32 channel) {
    auto mgr=(WaterTracks*)base;
    // Q14: Keep the matching index for the action release while scanning active tracks.
    for (U32 i=0;i<30;++i) {
        auto& t=mgr->tracks[i];
        if (t.active && t.channel==channel) {
            releaseTrack(t);
            --mgr->count;
            break;
        }
    }
}

// @func 0x00c10360
void sub_0c10360(void* base,I32 index) {
    auto mgr=(WaterTracks*)base;
    for (U32 i=0;i<sizeof mgr->tracks/sizeof mgr->tracks[0];++i) {
        WaterTrack& t=mgr->tracks[i];
        if (t.active && t.index==index) { releaseTrack(t); --mgr->count; }
    }
}

// @func 0x00c103d0
void sub_0c103d0(WaterTracks* mgr,bool keep) {
    if (!keep) {
        // Q14: A signed index matches the original addressing of the 30 track slots.
        for (int i = 0; i < mgr->count; ++i)
            mgr->tracks[i].active = false;
    }
}
template<class T> static T readAt(const void* p,size_t offset) { return *(const T*)((const U8*)p+offset); }
static __m128 yzx(__m128 v) { return _mm_shuffle_ps(v,v,9); }
static __m128 xyzY(__m128 v) { return _mm_shuffle_ps(v,v,0x64); }
static __m128 waterCross(__m128 a,__m128 b) {
    return yzx(_mm_sub_ps(_mm_mul_ps(a,yzx(b)),_mm_mul_ps(b,yzx(a))));
}

// @func 0x00c104f0
void sub_0c104f0(U8* base) {
    auto mgr=(WaterTracks*)base;
    if (!mgr->count) return;
    void* pkg=sub_0a583f0(readAt<Unk_PackageMgr*>(&g_1524a70,0x38),0xb6fe5bb2,nullptr);
    if (!pkg) return;
    void* table=readAt<void*>(readAt<void*>(pkg,0x30),0x10);
    void* resource=sub_0a5c8c0(table,0x827a8e14);
    if (!resource) return;
    mgr->skel=readAt<U32>(resource,0x50);
    mgr->group=readAt<U32>(readAt<void*>(resource,0x28),4);
    for (U32 i=0;i<mgr->count;++i) {
        auto& t=mgr->tracks[i];
        if (!t.active) continue;
        auto anim=sub_09d7100(mgr->skel,mgr->group,t.anim,true);
        if (!anim) {
            sub_0bedd70("WaterAnim: Missing animation '%s'\n","");
            t.active=false;
            continue;
        }
        auto timing=readAt<void*>(anim,0x28);
        t.phase+=readAt<float>(timing,0x1c)*readAt<float>(timing,0x24)*readAt<float>(g_1524a70.field_18,0xa8);
        if (readAt<U8>(anim,0x24)&1) t.phase=fmodf(t.phase,1);
        else if (t.phase>=1) { t.phase=1; releaseTrack(t); }
        Unk_AnimChannelRequest req={};
        req.m_pAnim=anim;
        req.m_channel=t.channel;
        req.m_phase=t.phase;
        req.field_21=1;
        Unk_AnimJointSqt pose;
        sub_09f3640(0,&req,&pose);
        float x,y,z;
        sub_0cd17e0(&pose.m_rot,&x,&y,&z,0);
        if (!(t.flags&2)) continue;
        Unk_Vec4 pos(_mm_blend_ps(pose.m_trans.m,_mm_setzero_ps(),10)),scale(xyzY(pose.m_scale.m));
        if (t.flags&4) {
            auto spawner=sub_07a0730(g_1524a70.field_48,t.anchor);
            if (!spawner) { t.active=false; continue; }
            __m128 offset=readAt<__m128>(spawner,0),q=readAt<__m128>(spawner,16);
            scale.m=_mm_mul_ps(scale.m,_mm_loadu_ps(t.scale));
            sub_0cd17e0(&q,&x,&y,&z,0);
            __m128 cross=waterCross(q,pos.m);
            __m128 delta=_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(q,q,255),cross),waterCross(q,cross));
            pos.m=xyzY(_mm_add_ps(offset,_mm_add_ps(pos.m,_mm_add_ps(delta,delta))));
        }
        sub_0c1a4e0(&g_waterMgr,t.index,y,pos,scale);
    }
}

// @func 0x00c108b0
void sub_0c108b0() { sub_0c0fe50((WaterTracks*)g_1a926b0); }
