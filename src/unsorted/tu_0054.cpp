// TU 54. FlameManager [N capacity diagnostic], 16 inline entries and
// 16 associated nav blockers [V 0x49f80, 0x4a530].
#include "unk/gamelib-script.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/nav.h"
#include "unk/nd-game-object-update.h"
#include "unk/state-script.h"
#include "unk/simd-vec.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"

inline void* operator new(size_t,void* p) noexcept {return p;}

extern U8 g_15195dc;
extern bool (*g_1677148)(const Unk_Vec4*);
U8 sub_0062a50();
void sub_0776d40(Unk_SsManager*,const char*,...);
Unk_NavMesh* sub_089a690(Unk_NavMeshMgr*,const Unk_Vec4&,U32);
void sub_089da70(const Unk_NavMesh*,Unk_NavMeshProbe*);
struct Unk_326e0List { U32 count,capacity; void** entries; };
using Flame54=Unk_1569520Rec;
using List54=Unk_1569520;
using Block54=Unk_NavBlocker;
template<class T> static T& at(void* p,int n) { return *(T*)((U8*)p+n); }
static I32 tick54() { return at<I32>(at<void*>(&g_1524a70,0x18),0x58); }
static __m128 yzx54(__m128 v) { return _mm_shuffle_ps(v,v,9); }
static __m128 inverse54(__m128 v,__m128 q)
{
    auto t=yzx54(v*yzx54(q)-q*yzx54(v));
    auto u=yzx54(q*yzx54(t)-t*yzx54(q))+t*_mm_shuffle_ps(q,q,255);
    return v+(u+u);
}
static U16 pack54(float f)
{
    U32 bits;
    __builtin_memcpy(&bits,&f,4);
    U32 exp=(bits>>23)&255;
    U32 mag=exp<=112?0:exp>142?0x7c00:((exp-112)<<10)+((bits>>13)&1023);
    return ((bits>>16)&0x8000)|mag;
}
static void check54(U32 count,U32 limit)
{
    RECON_ASSERTF(count<limit,"m_size < m_allocSize","../../shared/src\\corelib/containers/list-array.h",
                  "PushBack",196,"ListArray: m_size(%u) met or exceeded m_allocSize(%u)",count,limit);
}

// @func 0x00049d10
void sub_0049d10(Flame54* r,const Unk_Vec4* sphere,const Unk_Vec4* rotation,
                   const I32* end,Process* owner,U32 id,const Unk_Binding* binding)
{
    new(&r->m_frame) BoundFrame(*sphere,*rotation,*binding);
    r->m_radius=_mm_cvtss_f32(_mm_shuffle_ps(sphere->m,sphere->m,255));
    at<I32>(r,0x64)=*end;
    at<U32>(r,0x68)=0;
    at<Unk_ProcessHandleRec*>(r,0x70)=owner?owner->m_pHandle:nullptr;
    at<U32>(r,0x78)=owner?owner->field_8c:0;
    at<U32>(r,0x80)=id;
}

// @func 0x00049db0
Unk_Vec4 sub_0049db0(const Flame54* p)
{
    auto pos=const_cast<Flame54*>(p)->m_frame.GetLocatorWs().m_pos;
    return Unk_Vec4(_mm_blend_ps(pos.m,_mm_set1_ps(p->m_radius),8));
}

// @func 0x00049df0
Unk_Vec4 sub_0049df0(const Flame54* p)
{
    return const_cast<Flame54*>(p)->m_frame.GetLocatorWs().m_pos;
}

// @func 0x00049e20
Unk_Vec4 sub_0049e20(Flame54* p)
{
    auto rot=p->m_frame.GetLocatorWs().m_rot;
    const float* q=(const float*)&rot;
    float x=q[0],y=q[1],z=q[2],w=q[3];
    const float d=0.f-(x*x+z*z);
    __m128 axis=_mm_setr_ps(x*y-w*z,d,y*z+w*x,d);
    return Unk_Vec4(_mm_add_ps(_mm_add_ps(axis,axis),_mm_setr_ps(0,1,0,0)));
}

// @func 0x00049eb0
bool sub_0049eb0(void* item,const Unk_Vec4* point)
{
    auto p=(Flame54*)item;
    if (!sub_0c743f0(*point,sub_0049db0(p))) return false;
    auto loc=p->m_frame.GetLocatorWs();
    auto local=inverse54(point->m-loc.m_pos.m,loc.m_rot.m);
    return _mm_cvtss_f32(_mm_shuffle_ps(local,local,85))>0;
}

// @func 0x00049f80
void sub_0049f80(List54* list)
{
    list->m_count=0;
    list->pad_04=16;
    list->m_pRecs=(Flame54*)((U8*)list+16);
    for (U32 i=0;i<16;++i) {
        auto r=new(list->m_pRecs+i) Flame54;
        at<I32>(r,0x64)=0;
        at<Unk_ProcessHandleRec*>(r,0x70)=nullptr;
        at<U32>(r,0x78)=0;
    }
    __builtin_memset((U8*)list+0x910,0,128);
}

// @func 0x0004a270
void sub_004a270(List54* list,Flame54* entry,U32 group)
{
    if (list->m_count==list->pad_04) {
        sub_0776d40(&g_1642b90,"FlameManager: Too many flames added this frame!!\n");
        return;
    }
    at<U32>(entry,0x68)=group;
    check54(list->m_count,list->pad_04);
    __builtin_memcpy(list->m_pRecs+list->m_count,entry,sizeof(*entry));
    ++list->m_count;
}
static void erase54(List54* list,U32 i)
{
    auto dst=list->m_pRecs+i;
    auto src=list->m_pRecs+list->m_count-1;
    dst->m_frame=src->m_frame;
    dst->m_radius=src->m_radius;
    at<I32>(dst,0x64)=at<I32>(src,0x64);
    at<U32>(dst,0x68)=at<U32>(src,0x68);
    at<Unk_ProcessHandle>(dst,0x70)=at<Unk_ProcessHandle>(src,0x70);
    at<U32>(dst,0x80)=at<U32>(src,0x80);
    --list->m_count;
}

// @func 0x0004a380
void sub_004a380(List54* list,U32 group)
{
    for (int i=list->m_count-1;i>=0;--i)
        if (at<U32>(list->m_pRecs+i,0x68)==group) erase54(list,i);
}
void sub_004a530(Block54**);

// @func 0x0004a440
void sub_004a440(List54* list)
{
    if (list->m_count) {
        I32 now=tick54();
        for (int i=list->m_count-1;i>=0;--i)
            if (at<I32>(list->m_pRecs+i,0x64)<now) erase54(list,i);
    }
    sub_004a530((Block54**)((U8*)list+0x910));
}
static void release54(Block54** slots,int first)
{
    for (int i=first;i<16;++i) {
        if (!slots[i]) continue;
        ((NavBlockerMgr*)&g_167b450)->sub_0887c50(nullptr,slots[i]);
        slots[i]=nullptr;
    }
}

// @func 0x0004a530
void sub_004a530(Block54** slots)
{
    int used=0;
    if (g_15195dc) {
        auto mgr=g_1520860;
        for (U32 i=0;i<sub_004abc0()->m_count;++i) {
            auto pos=sub_0049db0(sub_004abc0()->m_pRecs+i);
            auto mesh=sub_089a690(mgr,pos,0);
            if (!mesh) continue;
            auto& block=slots[used];
            if (!block) block=((NavBlockerMgr*)&g_167b450)->Allocate(nullptr,1,nullptr);
            if (!block) continue;
            ++used;
            Unk_NavMeshHandle handle;
            sub_08990b0(&handle,mesh);
            at<Unk_NavMeshHandle>(block,0x10)=handle;
            float radius=at<float>(&pos,12);
            at<float>(block,0x28)=radius;
            auto& loc=at<Locator>(mesh,0x80);
            Unk_Vec4 local(inverse54(pos.m-loc.m_pos.m,loc.m_rot.m));
            Unk_NavMeshProbe probe;
            probe.m_pos=local;
            probe.m_radius=radius+5;
            sub_089da70(mesh,&probe);
            if (probe.m_pPoly) local.m=_mm_blend_ps(local.m,probe.m_nearest.m,2);
            for (int j=0;j<3;++j) at<U16>(block,j*2)=pack54(at<float>(&local,j*4));
            at<U8>(block,0x20)=sub_0062a50();
            auto& flags=at<U32>(block,0x23);
            flags=(flags&0xfffe7fff)|0x10000;
        }
    }
    release54(slots,used);
}

// @func 0x0004a960
void sub_004a960() {}

// @func 0x0004a970
void sub_004a970(List54* list,const Unk_Vec4* pos,Unk_326e0List* hits)
{
    for (U32 i=0;hits->count!=hits->capacity && i<list->m_count;++i) {
        auto r=list->m_pRecs+i;
        if (!sub_0c743f0(*pos,sub_0049db0(r))) continue;
        check54(hits->count,hits->capacity);
        hits->entries[hits->count++]=r;
    }
}

// @func 0x0004aab0
Flame54* sub_004aab0(List54* list,const Unk_Vec4* pos)
{
    // The best distance is kept as a splatted vector and compared on all lanes
    // (vcmpltps + vmovmskps == 0xf) [V 0x4ab79].
    Flame54* best=nullptr;
    __m128 distance=_mm_set1_ps(__FLT_MAX__);
    for (U64 i=0;i<list->m_count;++i) {
        auto r=list->m_pRecs+i;
        auto at=sub_0049df0(r);   // *pos is read after the call [V 0x4ab10]
        auto d=pos->m-at.m;
        // Q14: swapped-pair dot form (vaddps operand order, 0x4ab2d).
        __m128 value=UnkV_SafeSqrt(UnkV_Dot3P(d,d));
        if (UnkV_AllTrue(_mm_cmplt_ps(value,distance))) { best=r; distance=value; }
    }
    return best;
}
void sub_004ac20(List54*);

// @func 0x0004abc0 sym=_Z11sub_004abc0v
List54* sub_004abc0()
{
    struct Singleton {
        alignas(16) U8 storage[0x990];
        Singleton() { sub_0049f80((List54*)storage); }
        ~Singleton() { sub_004ac20((List54*)storage); }
    };
    static Singleton manager;
    return (List54*)manager.storage;
}

// @func 0x0004ac20
void sub_004ac20(List54* list) { list->m_count=0; }

// @func 0x0004ac30
void sub_004ac30(List54* list)
{
    list->m_count=0;
    release54((Block54**)((U8*)list+0x910),0);
}

// @func 0x0004ac90
void sub_004ac90(Block54** slots) { release54(slots,0); }

// @func 0x0004ace0
bool sub_004ace0(const Unk_Vec4* pos)
{
    auto r=sub_004aab0(sub_004abc0(),pos);
    return r && sub_0c743f0(sub_0049db0(r),*pos);
}

// @func 0x0004ae90
void sub_004ae90() { g_1677148=sub_004ace0; }

// @func 0x0004aeb0
Unk_ScriptValue sub_004aeb0(int argc,Unk_ScriptValue* argv,const void* self)
{
    ScriptArgIterator it(argc,argv,self,5);
    auto frame=(BoundFrame*)it.sub_0811b90(g_1520710,g_1520714);
    float radius=it.NextFloat(1,g_1520714);
    float time=it.NextFloat(0,g_1520714);
    auto owner=it.sub_08127e0(0,g_1520710,g_1520714);
    int id=it.sub_08119f0(0,g_1520714);
    if (frame) {
        frame->GetLocatorWs();
        I32 end=tick54()+I32(time*300);
        auto list=sub_004abc0();
        auto pos=frame->GetLocatorWs().m_pos;
        pos.m=_mm_blend_ps(pos.m,_mm_set1_ps(radius),8);
        auto rot=frame->GetLocatorWs().m_rot;
        Unk_Binding binding;
        alignas(16) U8 raw[sizeof(Flame54)];
        auto entry=(Flame54*)raw;
        sub_0049d10(entry,&pos,&rot,&end,owner,id,&binding);
        sub_004a270(list,entry,0);
    }
    return Unk_SV(0);
}

// @func 0x0004b1d0
void sub_004b1d0(Block54** slots) { __builtin_memset(slots,0,128); }
Unk_ScriptNativeRecord g_1569eb8;

// @func 0x0004b1f0
void sub_004b1f0() { RECON_REGISTER_NATIVE(g_1569eb8,"add-flame",sub_004aeb0); }
