// TU 658, 0x672800..0x6749a2, 9 functions. gp7.
// t1ps4/src/game/weapon/bullet-frame-delay-compensation.cpp [V: assert at 0x672fbe].
// Six shots per local player. The render readback selects a previous collision
// query. Hits are stored relative to the body and resolved against its new pose.
#include <stddef.h>
#include "unk/game-weapon-pose.h"
#include "unk/assert.h"

using namespace Unk_WeaponPose;
Character* GetPlayer(I32);
void sub_0689380(Unk_CastJob*,const Unk_Vec4*,const Unk_Vec4*,const NdGameObject*,U32);
U32 sub_06896a0(Unk_CastJob*,bool,bool,Unk_CastHit*,U32,Unk_HitBody*,U32);
extern U8 g_179f5d0[];
int32_t sub_0aaef10(U8*,int64_t*);
int64_t GetCurrentFrameNumber();

// Fields of the opaque records in game-weapon.h [I]. The final three
// dwords after the body list are copied with it at 0x67332b.
struct Unk_ProbeHit {
    Unk_Vec4 normal,point;
    U64 surface;
    float fraction;
    U32 pad_2c;
    RigidBodyHandle body;
    Unk_ProcessHandleRec* rec;
    U32 pid,pad_4c,field_50;
};
struct Unk_ProbeShot {
    Unk_ProbeHit hits[16];
    U32 count;
    int64_t frame;
    I32 state;
    Unk_CameraRay ray;
    Unk_HitBody bodies[16];
    U64 field_6c0;
    I32 field_6c8;
};
struct Unk_ProbeHistory {
    Unk_ProbeShot buffer[6];
    I32 first,next,count;
    Unk_ProbeShot* shots;
    I32 capacity;
    int64_t selectedFrame;
    I32 screen;
    alignas(16) U8 jobData[0xd0];
    Unk_CameraRay ray;
    int64_t kickFrame;

    Unk_CastJob* job() { return (Unk_CastJob*)jobData; }
    Unk_ProbeShot& get(I32 i) { return shots[(first+i)%capacity]; }
};
static_assert(sizeof(Unk_ProbeHit)==sizeof(Unk_DelayedHit),"probe hit");
static_assert(sizeof(Unk_ProbeShot)==sizeof(Unk_DelayedShot),"probe shot");
static_assert(offsetof(Unk_ProbeHistory,jobData)==0x2910 && sizeof(Unk_ProbeHistory)==0x2a10,"probe history");
Unk_ProbeHistory g_1608c60[2];
U8* const g_1512ec8=(U8*)g_1608c60;

// @func 0x00672800
void sub_0672800()
{
    sub_0927c10(g_1608c60[1].job());
    sub_0927c10(g_1608c60[0].job());
}

// @func 0x00672830
void sub_0672830(Unk_ProbeHistory* history,I32 screen)
{
    history->selectedFrame=0;
    if (__builtin_expect(history->shots==nullptr,1)) {
        history->shots=history->buffer;
        history->capacity=6;
    }
    history->screen=screen;
}

// @func 0x00672860
void sub_0672860(Unk_ProbeHistory* history)
{
    auto player=GetPlayer(history->screen);
    auto ray=sub_028cdd0(history->screen);
    if (player)
        ray.m_dir=ComputeAccuracy(ray.m_dir,slot<float>(at<void*>(player,0x1098),0xd0));
    Unk_Vec4 delta=_mm_mul_ps(ray.m_dir.m,_mm_set1_ps(1000));
    sub_0689380(history->job(),&ray.m_pos,&delta,player,4);
    history->kickFrame=at<int64_t>(g_156a480,0x28);
    history->ray=ray;
}

static inline void saveHit(Unk_ProbeHit& out,const Unk_CastHit& hit)
{
    out.surface=hit.m_surface;
    out.fraction=hit.m_fraction;
    out.body={};
    out.rec=hit.m_rec;
    out.pid=hit.m_pid;
    __builtin_memcpy(&out.pad_4c,&hit.pad_4c,4);
    out.field_50=hit.m_54;
    auto body=hit.m_38 ? sub_0a6c400((void*)hit.m_38) : nullptr;
    sub_0a6dec0(&out.body,body);
    if (body) {
        auto& transform=body->m_loc;
        out.point=UnkQ_InvRotate(transform.m_rot.m,_mm_sub_ps(hit.m_point.m,transform.m_pos.m));
        out.normal=UnkQ_InvRotate(transform.m_rot.m,hit.m_normal.m);
    } else {
        out.point=hit.m_point;
        out.normal=hit.m_normal;
    }
}

static inline void clearShot(Unk_ProbeShot& shot)
{
    for (auto& hit:shot.hits) {
        hit.body={};
        hit.rec=nullptr;
        hit.pid=hit.pad_4c=0;
    }
    shot.count=0;
    shot.frame=0;
    shot.state=0;
    shot.field_6c8=0;
}

// @func 0x00672930
void GatherBulletProbe(Unk_ProbeHistory* history)
{
    int64_t frame=at<int64_t>(g_156a480,0x28)-1;
    Unk_ProbeShot shot;
    clearShot(shot);
    Unk_CastHit hits[16];
    U32 count=0;
    __builtin_memset(shot.bodies,0,sizeof(shot.bodies));
    shot.field_6c0=0;
    if (sub_0935fa0(history->job())) {
        RECON_ASSERT(frame==history->kickFrame,"collisionProbeFrame == m_bulletProbe.m_rayJobKickFrame",
            "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/bullet-frame-delay-compensation.cpp",
            "GatherBulletProbe",86);
        count=sub_06896a0(history->job(),true,true,hits,16,shot.bodies,16);
    }
    shot.frame=frame;
    shot.ray=history->ray;
    for (U32 i=0;i<count;++i) saveHit(shot.hits[i],hits[i]);
    shot.count=count;

    if (history->count==history->capacity && history->count>0) {
        --history->count;
        if (++history->first>=history->capacity) history->first-=history->capacity;
    }
    I32 next=history->next;
    ++history->count;
    if (++history->next==history->capacity) history->next=0;
    auto& dst=history->shots[next];
    for (int i=0;i<16;++i)
        __builtin_memcpy(&dst.hits[i],&shot.hits[i],0x54);
    dst.count=shot.count;
    dst.frame=shot.frame;
    dst.state=shot.state;
    dst.ray=shot.ray;
    __builtin_memcpy(dst.bodies,shot.bodies,sizeof(shot.bodies));
    dst.field_6c0=shot.field_6c0;
    dst.field_6c8=shot.field_6c8;

    int64_t selected=0;
    auto result=sub_0aaef10(g_179f5d0,&selected);
    if (selected>0) {
        history->selectedFrame=selected;
        GetCurrentFrameNumber();
        for (I32 i=history->count-1;i>=0;--i) {
            auto& candidate=history->get(i);
            if (candidate.frame==selected) candidate.state=result ? 1 : 2;
        }
    }
}

static inline Unk_DelayedShot* findShot(Unk_ProbeHistory* history)
{
    for (I32 i=0;i<history->count;++i) {
        auto& shot=history->get(i);
        if (shot.frame==history->selectedFrame && shot.count && shot.state==1)
            return (Unk_DelayedShot*)&shot;
    }
    return nullptr;
}

// @func 0x00673410
bool sub_0673410(Unk_ProbeHistory* history)
{
    return findShot(history)!=nullptr;
}

// @func 0x00673490
Unk_DelayedShot* sub_0673490(void* history)
{
    return findShot((Unk_ProbeHistory*)history);
}

// @func 0x00673510
void sub_0673510(Unk_DelayedHit* dst,const Unk_CastHit* hit)
{
    saveHit(*(Unk_ProbeHit*)dst,*hit);
}

// @func 0x00673660
Unk_DelayedHitResult sub_0673660(const Unk_DelayedHit* p)
{
    const auto& src=*(const Unk_ProbeHit*)p;
    auto body=src.body.ToBody();
    Unk_DelayedHitResult out;
    out.m_valid=body!=nullptr;
    if (body) {
        auto& hit=out.m_hit;
        hit.m_surface=src.surface;
        hit.m_fraction=src.fraction;
        hit.m_pBody=sub_0a6c270(body);
        auto process=Unk_ProcessFromHandle(src.rec,src.pid);
        auto& transform=body->m_loc;
        hit.m_normal=UnkQ_Rotate(transform.m_rot.m,src.normal.m);
        hit.m_point=_mm_add_ps(UnkQ_Rotate(transform.m_rot.m,src.point.m),transform.m_pos.m);
        hit.m_38=at<U64>(body,0x40);
        hit.m_rec=process ? process->m_pHandle : nullptr;
        hit.m_pid=process ? process->field_8c : 0;
        hit.m_50=0;
        hit.m_54=src.field_50;
    }
    return out;
}

// @func 0x00673870
void sub_0673870()
{
    for (auto& history:g_1608c60) {
        for (auto& shot:history.buffer) clearShot(shot);
        history.first=history.next=history.count=0;
        history.shots=nullptr;
        history.capacity=0;
        sub_0935bc0(history.job());
    }
    __cxa_atexit((void(*)(void*))sub_0672800,nullptr,g_1520448);
}
