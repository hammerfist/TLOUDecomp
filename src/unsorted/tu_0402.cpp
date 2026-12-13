// TU402, 0x38dd00-0x38ed5e, 12 functions. No source path string.
// The registration at 0x38ece0 identifies RespawnFinder and its base Process.
#include "unk/tu_0402.h"
using namespace Unk_Respawn;

// @func 0x0038dd00
void* sub_038dd00(void*,void* p)
{
    if (!p) p=::operator new(0x3c60);
    sub_0a7d550(p);
    at<void**>(p,0)=vt_14b0088+2;
    new (&nav(p)) Unk_NavControl();
    new (&map(p)) NavMap();
    sub_0935bc0(job(p));
    at<U64>(p,0x3c48)=0;
    return p;
}

// @func 0x0038dd70
void sub_038dd70(Process* p)
{
    at<void**>(p,0)=vt_14b0088+2;
    sub_0927c10(job(p));
    map(p).sub_0886c00();
    p->Process::~Process();
}

// @func 0x0038ddb0
void sub_038ddb0(Process* p)
{
    sub_038dd70(p);
    sub_0c81050(p);
}

// @func 0x0038de00
void sub_038de00(Process* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    nav(p).sub_089e040(delta,lo,hi);
    p->Process::vf_10(delta,lo,hi);
}

static void nearest(Unk_FindNavMeshParams& q,const Unk_Vec4& pos,U32 binding)
{
    q.m_pos=pos;
    q.m_radius=15;
    q.m_yThreshold=5;
    q.m_bindSpawnerId=binding;
    q.field_1c=0;
    q.m_pPoly=nullptr;
    q.m_pMesh=nullptr;
    sub_089a6e0(g_1520860,&q);
}

static void findMesh(void* p,Tracker* buddy)
{
    flags(p)&=~1;
    Unk_FindNavMeshParams q;
    nearest(q,at<Unk_Vec4>(buddy,0x20),g_1133080);
    if (!q.m_pMesh) return;
    nav(p).sub_089e1d0(q.m_pMesh);
    nav(p).sub_089e500(0.375f);
    nav(p).sub_089f1f0(&q.m_nearestPos);
    flags(p)|=1;
}

// @func 0x0038de40
I32 sub_038de40(Process* p,Unk_ProcessSpawnInfo* args)
{
    I32 result=p->Process::vf_60(args);
    if (result>0) return result;
    flags(p)&=0xf4;
    at<U32>(p,0x3c40)=at<U32>(args,0x3c);
    at<I32>(p,0x3c48)=(I32)(at<float>(args,0x38)*300.0f);
    at<I32>(p,0x3c4c)=ticks();
    nav(p).sub_089e1c0(&map(p));
    auto t=owner(p);
    if (!t) return 0xcf10000;
    auto mode=sub_03ee260(g_15d5d40);
    flags(p)=(flags(p)&~4) | (mode?at<U8>(mode,0x60)<<2:0);
    if (enabled(p,t)) {
        auto buddy=sub_0388fc0(t);
        if (buddy && !sub_0384e30(buddy)) findMesh(p,buddy);
    }
    return 0;
}

// @func 0x0038e000
void sub_038e000(Process* p,Unk_Event* event)
{
    switch (at<U32>(event,0)) {
    case 0x6ede4585:
        if (g_151f734[0xd5]) at<U32>(event,0x18)=0x7f7fffff;
        else at<float>(event,0x18)=remaining(p);
        at<U32>(event,0x24)=6;
        return;
    case 0xc2ab5582:
        at<U8>(event,0x18)=(flags(p)>>3)&1;
        at<U32>(event,0x24)=1;
        return;
    default:
        p->Process::vf_78(event);
    }
}

// The complete function returns zero.
// @func 0x0038e0a0
I32 sub_038e0a0(void*) { return 0; }

// @func 0x0038e7a0
bool sub_038e7a0(void* p)
{
    auto cast=job(p);
    if (!sub_0935fa0(cast)) return false;
    sub_0927f80(cast);
    bool found=false;
    for (I32 i=0;i<3;i++) {
        if (sub_09367e0(cast,i)) {
            at<Unk_Vec4>(p,0x3c30)=sub_0936a50(cast,i,0);
            found=true;
            break;
        }
    }
    sub_0935fc0(cast);
    return found;
}

static __m128 forward(const Locator& loc)
{
    const float* q=(const float*)&loc.m_rot;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x));
}

// @func 0x0038e9c0
Unk_Vec4 sub_038e9c0(void* p)
{
    __m128 fallback=_mm_setr_ps(0,0,1,0);
    auto t=owner(p);
    if (!t) return fallback;
    __m128 dir=fallback;
    auto rec=at<Unk_ProcessHandleRec*>(t,0x258);
    U32 id=at<U32>(t,0x260);
    if (rec && id && at<void*>(rec,8) && at<U32>(at<void*>(rec,8),0x8c)==id) {
        dir=forward(sub_074a020(at<I32>(t,0x1e4)));
    } else {
        auto buddy=sub_0388fc0(t);
        Process* target=buddy?player(buddy):nullptr;
        if (target) {
            dir=forward(frame(target).GetLocatorWs());
            auto source=sub_03aded0(target);
            if (source) {
                BoundFrame f;
                float value;
                if (sub_03919c0((U8*)source+0x1030,&f,&value)) dir=forward(f.GetLocatorWs());
            }
        }
    }
    dir=_mm_blend_ps(dir,_mm_setzero_ps(),2);
    __m128 squares=_mm_mul_ps(dir,dir);
    __m128 length=_mm_add_ps(squares,_mm_permute_ps(squares,0x39));
    length=_mm_add_ps(_mm_permute_ps(squares,0x4e),length);
    length=_mm_permute_ps(length,0);
    __m128 r=_mm_rsqrt_ps(length);
    __m128 error=_mm_sub_ps(_mm_set1_ps(1),_mm_mul_ps(length,_mm_mul_ps(r,r)));
    r=_mm_add_ps(r,_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(0.5f),r),error));
    return _mm_blendv_ps(fallback,_mm_mul_ps(dir,r),_mm_cmplt_ps(_mm_set1_ps(1.e-30f),length));
}

// @func 0x0038e850
void sub_038e850(void* p)
{
    if (g_151f734[0xd5] || (flags(p)&8)) return;
    auto t=owner(p);
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    auto rotation=sub_0c6e230(sub_038e9c0(p),up,true);
    Unk_Binding binding;
    BoundFrame target(at<Unk_Vec4>(p,0x3c30),rotation,binding);
    auto buddy=sub_0388fc0(t);
    if (buddy) {
        auto other=player(buddy);
        if (other) target.sub_0a7c150(frame(other));
    }
    sub_04343a0(t,&target);
    flags(p)|=8;
}

static void probe(void* p,Tracker* buddy)
{
    map(p).sub_0886c60();
    Unk_Vec4 dir=sub_038e9c0(p);
    Unk_Vec4 offset(_mm_mul_ps(dir.m,_mm_set1_ps(3)));
    Unk_Vec4 start(_mm_sub_ps(at<Unk_Vec4>(buddy,0x20).m,offset.m));
    Unk_Vec4 point;
    if (!nav(p).sub_089f9c0(start,&point,10)) return;
    Unk_FindNavMeshParams q;
    nearest(q,point,0);
    if (q.m_pPoly) point.m=_mm_blend_ps(point.m,q.m_nearestPos.m,2);
    auto other=player(buddy);
    if (!other) return;
    __m128 d=_mm_sub_ps(point.m,frame(other).GetLocatorWs().m_pos.m);
    __m128 sq=_mm_mul_ps(d,d);
    __m128 xz=_mm_add_ps(_mm_permute_ps(sq,0),_mm_permute_ps(sq,0xaa));
    if (_mm_movemask_ps(_mm_sub_ps(xz,_mm_set1_ps(1)))) return;
    auto cast=job(p);
    sub_0935c70(cast,3,1,0,0,nullptr,0);
    Unk_ProcessHandle ignore={other->m_pHandle,other->field_8c};
    sub_0936160(cast,0x10001a,0,&ignore);
    const float lengths[]={3,6,10};
    for (int i=0;i<3;i++) {
        float h=lengths[i]*0.5f;
        Unk_Vec4 from(_mm_add_ps(point.m,_mm_setr_ps(0,h,0,h)));
        Unk_Vec4 down(_mm_setr_ps(0,-1,0,-1));
        sub_0936090(cast,i,&from,&down,lengths[i]);
    }
    sub_0935e50(cast,"",0,"",3);
}

static bool noActiveTeammate(Tracker* t)
{
    if (!sub_03fca10(g_15d5d40) || sub_03f6d80(g_15d5d40,t->field_214)) return false;
    for (U32 i=0;i<8;i++) {
        auto member=sub_03ec900(g_15d5d40,i);
        if (member && member->vf_20(false) && member->field_214==t->field_214 &&
            !sub_0384e30(member)) return false;
    }
    return true;
}

// @func 0x0038e0b0
void sub_038e0b0(Process* p)
{
    auto t=owner(p);
    if (!t) {
        sub_0a7f5b0(p);
        return;
    }
    flags(p)&=~2;
    auto buddy=sub_0388fc0(t);
    if (enabled(p,t) && buddy) {
        if (buddy->vf_00()==at<U32>(p,0x3c44)) {
            bool found=sub_038e7a0(p);
            flags(p)=(flags(p)&~2)|(found?2:0);
            if (flags(p)&1) probe(p,buddy);
        }
        at<U32>(p,0x3c44)=buddy->vf_00();
        findMesh(p,buddy);
    }
    float seconds=remaining(p);
    I32 countdown=seconds>0 ? (I32)seconds : 0;
    I32 screen=at<I32>(t,0x1e4);
    auto hud=(Unk_GameHud*)(g_15ff120+screen*0x5f0LL);
    void* rules=enabled(p,t)?sub_03f2950(g_15d5d40):nullptr;
    U32 reason=0;
    bool prompt=false;
    if (rules && at<I32>(rules,0x2c)>=seconds) {
        if (!buddy) reason=0x77d8d6fa;
        else if (sub_0384e30(buddy)) reason=0xf32cbf7f;
        else if (sub_0389020(buddy) || sub_0388d70(buddy)) reason=0x31d22029;
        else if (!(flags(p)&2)) reason=0xa66206a8;
        else prompt=true;
    }
    if (prompt) {
        sub_06127f0(hud,countdown);
        auto pad=(Unk_Joypad*)((U8*)g_156a480+0x830+0x310LL*sub_08147f0(screen));
        if (sub_0a44b40(pad,0x49265f8d,false)) {
            sub_038e850(p);
            return;
        }
    } else sub_0612820(hud,countdown,reason);
    bool early=noActiveTeammate(t);
    if (seconds>0 && (!early || ticks()-at<I32>(p,0x3c4c)<301)) return;
    if (!g_151f734[0xd5] && !(flags(p)&8)) {
        sub_04343a0(owner(p),nullptr);
        flags(p)|=8;
    }
}

// @func 0x0038ece0
void sub_038ece0()
{
    g_159a130=0;
    const char* name="RespawnFinder";
    U32 id=StringToStringId(name,true);
    U32 parent=StringToStringId("Process",true);
    sub_0beb8e0(&g_159a138,(void*)name,id,sub_038dd00,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_159a138,g_1520448);
}
